"""Build Tideline's SDL_GPU pipelines from the same shader pairs as the compatibility renderer.

The source dump includes the generated unit rig and the *assembled* field shaders.
Resolve its compile-time feature switches first, then assign the native vertex ABI,
stage interfaces and SDL_GPU binding sets. Reflection is on final SPIR-V, so
inactive samplers never require dummy textures in a depth-only pass.
"""
import argparse
import json
import re
import subprocess
from pathlib import Path


# The fixed draws cover ink, sprites, the masked shadow mesh and the depth
# inspection helper. Keep the keys in sync with device.hpp.
INK = """#version 120
varying vec4 tone;
void main(){gl_Position=gl_ModelViewProjectionMatrix*gl_Vertex;tone=gl_Color;}
"""
FIXED = [
    (1, "ink", INK, """#version 120
varying vec4 tone;
void main(){gl_FragColor=tone;}
"""),
    (2, "sprite", """#version 120
varying vec4 tone;
varying vec2 uv;
void main(){gl_Position=gl_ModelViewProjectionMatrix*gl_Vertex;tone=gl_Color;uv=tidelineUV;}
""", """#version 120
varying vec4 tone;
varying vec2 uv;
uniform sampler2D _texture;
void main(){gl_FragColor=tone*texture2D(_texture,uv);}
"""),
    (3, "mask", INK, """#version 120
varying vec4 tone;
uniform float _alphaRef;
void main(){if(tone.a<=_alphaRef)discard;gl_FragColor=tone;}
"""),
    (4, "readDepth", """#version 120
void main(){gl_Position=vec4(gl_Vertex.xy,0.,1.);}
""", """#version 120
uniform sampler2D depthMap;
void main(){gl_FragColor=vec4(texelFetch(depthMap,ivec2(gl_FragCoord.xy),0).r,0.,0.,1.);}
"""),
]

# A Packed vertex in aurora.inc occupies exactly five little-endian words.
# Decode non-normalized signed positions/pivots and SNORM8 normals in the
# shader. This retains the compact fleet VBO on all three APIs.
ART_INPUT = """
layout(location=0) in uvec4 packed0;
layout(location=1) in uint packed1;
vec3 info, axle, tidelineNormal;
vec4 tidelineVertex;
void decodeRig(){
    ivec4 a=ivec4(packed0);
    tidelineVertex=vec4((a.x<<16)>>16, a.x>>16, (a.y<<16)>>16, 1.);
    tidelineNormal=max(vec3(-1.),vec3((a.y<<8)>>24, a.y>>24, (a.z<<24)>>24)/127.);
    info=vec3((packed0.z>>8)&255u, (packed0.z>>16)&255u, packed0.z>>24);
    axle=vec3((a.w<<16)>>16, a.w>>16, (int(packed1)<<16)>>16);
}
"""


def key(vert, frag):
    value = 14695981039346656037
    for byte in (vert + frag).replace("\r", "").encode("utf-8"):
        value = ((value ^ byte) * 1099511628211) & 0xffffffffffffffff
    return value


def native_composite(source):
    # post::finish uses this pass only at High/Ultra, before painting the
    # interface. Keep the source hash and the compatibility MSAA pass intact.
    coverage = (Path(__file__).parent / "shaders" / "coverage.glsl").read_text(encoding="utf-8")
    start = "void main()"
    resolve = "resolveDetail(stabilize(c,z))"
    if source.count(start) != 1 or source.count(resolve) != 1:
        raise ValueError("Update the native coverage pass for the new post.inc composite")
    return source.replace(start, coverage + "\n" + start).replace(resolve, f"edgeResolve({resolve},z)")


def run(*args):
    command = [str(arg) for arg in args]
    output = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if output.returncode:
        message = (output.stdout + output.stderr).decode(errors="replace")
        raise RuntimeError(f"{' '.join(command)}\n{message}")
    return output.stdout


DECLARATION = re.compile(r"\b(uniform|varying|attribute)\s+(\w+)\s+([^;]+);")


class Stage:
    def __init__(self, tools, path, source, depth_only=False):
        self.tools = tools
        self.depth_only = depth_only
        self.path = path
        self.vertex = path.suffix == ".vert"
        raw = path.with_suffix(".source" + path.suffix)
        raw.write_text(source, encoding="utf-8")
        code = run(tools.glslang, "-E", raw).decode("utf-8")
        code = re.sub(r"^\s*#.*$", "", code, flags=re.MULTILINE)
        self.varyings = {}
        self.uniforms = {}
        self.textures = {}
        self.art = False

        def collect(match):
            mode, dtype, fields = match.groups()
            for field in fields.split(","):
                part = re.fullmatch(r"\s*(\w+)\s*(?:\[\s*(\d+)\s*\])?\s*", field)
                if not part:
                    raise ValueError(f"{path}: invalid shader declaration {field}")
                name, count = part.groups()
                if mode == "attribute":
                    if name not in ("info", "axle") or dtype != "vec3":
                        raise ValueError(f"{path}: unknown asset attribute {name}")
                    self.art = True
                elif mode == "varying":
                    self.varyings[name] = dtype
                elif dtype.startswith("sampler"):
                    self.textures[name] = dtype
                else:
                    self.uniforms[name] = (dtype, count)
            return ""

        code = DECLARATION.sub(collect, code)
        if "gl_ModelViewProjectionMatrix" in code:
            self.uniforms["_mvp"] = ("mat4", None)
        # texture() on a comparison sampler returns a scalar in modern GLSL.
        code = re.sub(r"\bshadow2D\s*\(([^()]*)\)\s*\.\s*r\b", r"texture(\1)", code)
        if "gl_ClipVertex" in code:
            code, n = re.subn(r"gl_ClipVertex\s*=\s*([^;]+);",
                              r"vec4 planes=\1;gl_ClipDistance[0]=planes.x;gl_ClipDistance[1]=planes.y;", code)
            assert n == 1
        replace = {
            "gl_Vertex": "tidelineVertex", "gl_Normal": "tidelineNormal", "gl_Color": "tidelineColor",
            "gl_ModelViewProjectionMatrix": "_mvp", "gl_InstanceIDARB": "gl_InstanceIndex",
            "gl_FragColor": "tidelineOut", "texture2D": "texture",
            "patch": "tidePatch",  # tessellation qualifier since GLSL 4.00
        }
        self.code = re.sub(r"\b\w+\b", lambda m: replace.get(m[0], m[0]), code)

    def translate(self, interface, texture_order):
        declarations = ["#version 450"]
        code = self.code
        if self.vertex:
            if self.art:
                declarations.append(ART_INPUT)
            else:
                for slot, (name, kind) in enumerate([("tidelineVertex", "vec4"), ("tidelineColor", "vec4"),
                                                     ("tidelineUV", "vec2")]):
                    if name in code:
                        declarations.append(f"layout(location={slot}) in {kind} {name};")
            # All intermediate and final targets use the same row order.
            # The window blit flips at presentation. Run this epilogue even
            # on early returns in weather shaders.
            code, n = re.subn(r"\bvoid\s+main\s*\(\s*\)", "void shadeVertex()", code)
            if n != 1:
                raise ValueError(f"{self.path}: missing vertex entry point")
            code += "\nvoid main(){\n" + ("decodeRig();\n" if self.art else "") + """
    shadeVertex();
    gl_Position.y=-gl_Position.y;
    gl_Position.z=.5*(gl_Position.z+gl_Position.w);
}
"""
        else:
            # A private rather than exported color in the depth-only variants
            # leaves a fragment function with discard and no color attachment.
            qualifier = "" if self.depth_only else "layout(location=0) out "
            declarations.append(qualifier + "vec4 tidelineOut;")
        for name, dtype in self.varyings.items():
            # Some rig outputs are only consumed in the detailed material pass.
            qualifier = ""
            if name in interface:
                qualifier = f"layout(location={interface[name]}) " + ("out " if self.vertex else "in ")
            declarations.append(f"{qualifier}{dtype} {name};")
        base = 0 if self.vertex else 2
        if self.uniforms:
            declarations.append(f"layout(std140,set={base + 1},binding=0) uniform TideParams {{")
            for name, (dtype, count) in self.uniforms.items():
                array = f"[{count}]" if count else ""
                declarations.append(f"    {dtype} {name}{array};")
            declarations.append("};")
        for i, name in enumerate(texture_order):
            declarations.append(f"layout(set={base},binding={i}) uniform {self.textures[name]} {name};")
        return "\n".join(declarations) + "\n" + code

    def compile(self, interface):
        order = list(self.textures)
        spirv = self.path.with_suffix(self.path.suffix + ".spv")
        for attempt in range(2):
            self.path.write_text(self.translate(interface, order), encoding="utf-8")
            run(self.tools.glslang, "-V", "-Os", "-o", spirv, self.path)
            info = json.loads(run(self.tools.cross, spirv, "--reflect"))
            images = sorted(info.get("textures", []), key=lambda item: item["binding"])
            names = [image["name"] for image in images]
            if [image["binding"] for image in images] == list(range(len(names))):
                break
            # Keep declarations for otherwise valid but unreachable functions.
            # Unused samplers are removed by the compiler, leaving dense slots.
            order = names + [name for name in order if name not in names]
        else:
            raise ValueError(f"{self.path}: non-contiguous sampler bindings")
        blocks = info.get("ubos", [])
        if len(blocks) > 1 or len(names) > 16:
            raise ValueError(f"{self.path}: resource limits exceeded")
        size, fields = 0, []
        if blocks:
            size = (blocks[0]["block_size"] + 15) & ~15
            for field in info["types"][blocks[0]["type"]]["members"]:
                fields.append((field["name"], field["offset"], field.get("array", [1])[0]))
        self.inputs = [item["name"] for item in sorted(info.get("inputs", []), key=lambda x: x["location"])]
        bytecode = self.cross_compile(spirv, names)
        return bytecode, size, fields, names

    def cross_compile(self, spirv, names):
        if self.tools.target == "spirv":
            return spirv.read_bytes()
        if self.tools.target == "msl":
            metal = run(self.tools.cross, spirv, "--msl", "--msl-version", "20100",
                        "--msl-decoration-binding", "--msl-no-clip-distance-user-varying").decode()
            # Vulkan/HLSL use ordinary sampled images for non-comparison depth
            # reads. Metal requires a depth texture declaration even for these.
            for name in ("depthMap", "priorDepth"):
                if name in names:
                    metal = metal.replace(f"texture2d<float> {name} ", f"depth2d<float> {name} ")
                    metal = metal.replace(f"{name}.sample(", f"sampleTideDepth({name}, ")
                    metal = metal.replace(f"{name}.read(", f"readTideDepth({name}, ")
            if "sampleTideDepth(" in metal or "readTideDepth(" in metal:
                # A non-comparison depth fetch in MSL returns a scalar. The
                # original SPIR-V operation returns a vec4 and reads its .x.
                metal = metal.replace("using namespace metal;", """using namespace metal;
inline float4 sampleTideDepth(depth2d<float> image, sampler state, float2 uv) {
    return float4(image.sample(state, uv));
}
inline float4 readTideDepth(depth2d<float> image, uint2 xy, uint lod) {
    return float4(image.read(xy, lod));
}
""", 1)
            self.path.with_suffix(self.path.suffix + ".metal").write_text(metal)
            return metal.encode() + bytes([0])
        hlsl = self.path.with_suffix(self.path.suffix + ".hlsl")
        run(self.tools.cross, spirv, "--hlsl", "--shader-model", "60", "--output", hlsl)
        dxil = self.path.with_suffix(self.path.suffix + ".dxil")
        run(self.tools.dxc, "-E", "main", "-T", "vs_6_0" if self.vertex else "ps_6_0", "-Fo", dxil, hlsl)
        return dxil.read_bytes()


def emit(out, prefix, result, entry):
    data, size, fields, names = result
    code = prefix + "_code"
    uniforms = prefix + "_params" if fields else "nullptr"
    samplers = prefix + "_samplers" if names else "nullptr"
    out.write(f"alignas(4) constexpr unsigned char {code}[]={{\n")
    for i in range(0, len(data), 40):
        out.write(",".join(map(str, data[i:i + 40])) + ",\n")
    out.write("};\n")
    if fields:
        out.write(f"constexpr Uniform {uniforms}[]={{\n")
        for name, offset, count in fields:
            out.write(f'    {{"{name}",{offset},{count}}},\n')
        out.write("};\n")
    if names:
        out.write(f"constexpr const char *{samplers}[]={{")
        out.write(",".join(json.dumps(name) for name in names) + "};\n")
    return (f'{{{code},sizeof({code}),"{entry}",{size},{uniforms},{len(fields)},'
            f'{samplers},{len(names)}}}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--glslang", default="glslangValidator")
    parser.add_argument("--cross", default="spirv-cross")
    parser.add_argument("--target", required=True, choices=["spirv", "msl", "dxil"])
    parser.add_argument("--dxc", default="dxc")
    args = parser.parse_args()
    prepared = list(FIXED)
    for path in sorted(args.directory.glob("*.vert")):
        vert = path.read_text(encoding="utf-8")
        frag = path.with_suffix(".frag").read_text(encoding="utf-8")
        ident = key(vert, frag)
        if path.stem == "composite":
            frag = native_composite(frag)
        prepared.append((ident, path.stem, vert, frag))
    if len(prepared) == len(FIXED):
        parser.error(f"No field shaders in {args.directory}")
    build = args.out.parent / ("stages-" + args.target)
    build.mkdir(parents=True, exist_ok=True)
    programs = {}
    entry = "main0" if args.target == "msl" else "main"
    with args.out.with_suffix(".tmp").open("w") as out:
        out.write('#include "device.hpp"\nnamespace tide::gpu {\nnamespace {\n')
        for i, (ident, name, vert, frag) in enumerate(prepared):
            if ident in programs:
                continue
            v = Stage(args, build / f"{name}.vert", vert)
            f = Stage(args, build / f"{name}.frag", frag)
            for var, dtype in f.varyings.items():
                if v.varyings.get(var) != dtype:
                    raise ValueError(f"{name}: mismatched varying {var}")
            interface = {var: idx for idx, var in enumerate(f.varyings)}
            layout = "Art" if v.art else "Mesh"
            # DXIL links interpolators by physical register and mask, not
            # only by semantic. After optimization the caster, for example,
            # needs just four of the full surface rig's eleven outputs. Keep
            # both stages dense with the same types in the same order.
            fragment = f.compile(interface)
            if f.inputs != list(interface):
                interface = {var: idx for idx, var in enumerate(f.inputs)}
                fragment = f.compile(interface)
                if f.inputs != list(interface):
                    raise ValueError(f"{name}: unstable stage interface")
            vs = emit(out, f"vs{i}", v.compile(interface), entry)
            fs = emit(out, f"fs{i}", fragment, entry)
            programs[ident] = f'{{{ident}ull,{json.dumps(name)},Layout::{layout},{vs},{fs}}}'
            depth_key = {"caster": 5, "mask": 6}.get(name)
            if depth_key:
                # The projected fallback needs the ordinary colored caster.
                # The sun atlas has no color attachment, including on Metal.
                depth = Stage(args, build / f"{name}Depth.frag", frag, depth_only=True)
                depth_result = depth.compile(interface)
                if depth_result[1:] != fragment[1:] or depth.inputs != f.inputs:
                    raise ValueError(f"{name}: depth and color parameter layouts differ")
                fs = emit(out, f"depth{i}", depth_result, entry)
                programs[depth_key] = f'{{{depth_key}ull,"{name}Depth",Layout::{layout},{vs},{fs}}}'
        out.write("constexpr Program programs[]={\n" + ",\n".join(programs.values()) + "\n};\n}\n")
        out.write("""const Program *lookup(uint64_t key) {
    for (const auto &p : programs) if (p.key == key) return &p;
    return nullptr;
}
} // namespace tide::gpu
""")
    args.out.with_suffix(".tmp").replace(args.out)
    print(f"{len(programs)} native pipelines ({args.target}) in {args.out}")


if __name__ == "__main__":
    main()
