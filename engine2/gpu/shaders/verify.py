"""Cross-check every native shader from a CMake build's gpu/stages directory.

Needs glslangValidator, spirv-cross, spirv-val, dxc and dxv on PATH, or
specify their paths below. This checks the Metal source interface on any
host. Loading the resulting shaders on a Mac is a separate runtime test.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile


def run(*args):
    program = [str(value) for value in args]
    attempt = subprocess.run(program, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if attempt.returncode:
        raise RuntimeError(f"{' '.join(program)}\n{attempt.stdout}")
    return attempt.stdout


def check(stage, description, actual, expected):
    if actual != expected:
        raise ValueError(f"{stage} {description}: got {actual!r}, expected {expected!r}")


def signature(dump, mode):
    # The first signature is the physical layout. The second only contains
    # interpolation modes. DXC may repack trailing components independently
    # in each stage even if the GLSL varying locations match perfectly.
    table = dump.partition(f"; {mode} signature:")[2].partition(";\n;\n")[0]
    channels = re.findall(r"^; (TEXCOORD|SV_Position)\s+(\d+)\s+([xyzw]+)\s+(\d+)\s+"
                          r"(?:NONE|POS)\s+(float|uint)", table, re.M)
    return {(name, index): (register, mask, kind) for name, index, mask, register, kind in channels}


def validate(stage, location, args):
    source = location / "stages-spirv" / (stage + ".spv")
    for api in ("msl", "dxil"):
        if source.read_bytes() != (location / ("stages-" + api) / source.name).read_bytes():
            raise ValueError(f"{stage}: {api} shader does not share Vulkan SPIR-V input")
    run(args.spirv_val, "--target-env", "vulkan1.0", source)
    ref = json.loads(run(args.cross, source, "--reflect"))
    metal = (location / "stages-msl" / (stage + ".metal")).read_text()
    dxil = location / "stages-dxil" / (stage + ".dxil")
    run(args.dxv, dxil)
    dump = run(args.dxc, "-dumpbin", dxil)

    # Vulkan sets 0/2 contain vertex/pixel textures, sets 1/3 parameters.
    base = 0 if stage.endswith(".vert") else 2
    images = sorted(ref.get("textures", []), key=lambda item: item["binding"])
    slots = [str(i) for i in range(len(images))]
    for kind in ("texture", "sampler"):
        actual = re.findall(r"\[\[" + kind + r"\((\d+)\)\]\]", metal)
        check(stage, "MSL " + kind, sorted(actual, key=int), slots)
    registers = {}
    for i, image in enumerate(images):
        name = image["name"]
        check(stage, name, (image["set"], image["binding"]), (base, i))
        depth = name in ("depthMap", "priorDepth") or image["type"] == "sampler2DShadow"
        dtype = "depth2d" if depth else "texture2d"
        declaration = f"{dtype}<float> {name} [[texture({i})]]"
        check(stage, "MSL " + declaration, declaration in metal, True)
        registers[name] = f"t{i},space{base}" if base else f"t{i}"
        if stage != "readDepth.frag":  # Load() is a fetch without a sampler
            registers[f"_{name}_sampler"] = f"s{i},space{base}" if base else f"s{i}"

    blocks = ref.get("ubos", [])
    check(stage, "MSL uniform buffer", metal.count("[[buffer(0)]]"), len(blocks))
    if blocks:
        block = blocks[0]
        check(stage, "TideParams", (block["set"], block["binding"]), (base + 1, 0))
        registers["TideParams"] = f"cb0,space{base+1}"
        expected = [entry["offset"] for entry in ref["types"][block["type"]]["members"]]
        actual = [int(n) for n in re.findall(r";\s+Offset:\s+(\d+)\s*$", dump, re.M)]
        check(stage, "DXIL uniform offsets", actual, expected)
    actual = re.findall(r"^; (\w+)\s+(?:cbuffer|texture|sampler)\s+.*?\s+(\S+)\s+1\s*$", dump, re.M)
    check(stage, "DXIL registers", dict(actual), registers)
    if stage in ("maskDepth.frag", "casterDepth.frag"):
        check(stage, "MSL depth only", "fragment void main0(" in metal, True)
        check(stage, "SPIR-V depth only", ref.get("outputs", []), [])
        check(stage, "DXIL depth only", "SV_Target" in dump, False)
    return dump


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--glslang", default="glslangValidator")
    parser.add_argument("--cross", default="spirv-cross")
    parser.add_argument("--spirv-val", default="spirv-val")
    parser.add_argument("--dxc", default="dxc")
    parser.add_argument("--dxv", default="dxv")
    args = parser.parse_args()
    generator = Path(__file__).resolve().parents[1] / "native_shaders.py"
    with tempfile.TemporaryDirectory() as folder:
        tmp = Path(folder)
        for target in ("spirv", "msl", "dxil"):
            run(sys.executable, generator, args.directory, tmp / (target + ".h"),
                "--target", target, "--glslang", args.glslang, "--cross", args.cross, "--dxc", args.dxc)
        dumps = {source.stem: validate(source.stem, tmp, args)
                 for source in sorted((tmp / "stages-spirv").glob("*.spv"))}
        passes = [key for key in dumps if key.endswith(".frag")]
        for shader in passes:
            vertex = {"casterDepth.frag": "caster.vert", "maskDepth.frag": "mask.vert"}.get(
                shader, shader.replace(".frag", ".vert"))
            outputs = signature(dumps[vertex], "Output")
            inputs = signature(dumps[shader], "Input")
            check(vertex, "DXIL position", ("SV_Position", "0") in outputs, True)
            for channel, value in inputs.items():
                check(shader, f"DXIL {channel} from {vertex}", outputs.get(channel), value)
        print(f"Validated {len(dumps)} SPIR-V/DXIL stages, their Metal bindings and {len(passes)} pipelines.")


if __name__ == "__main__":
    main()
