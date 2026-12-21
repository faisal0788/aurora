"""Bake the Aurora studio exports into a reusable Engine 2 art directory.

Only reads the project's original artwork. Run on the build host even when
the client is cross-compiled. Keep the artist-authored sources shared.
"""

from pathlib import Path
import argparse
import csv
import shutil
import subprocess
import tarfile
import tempfile
import struct
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
STUDIO = ROOT / "studio"


def bake(out, compiler, overrides):
    with (STUDIO / "blender/models.csv").open() as f:
        rows = list(csv.reader(f))[1:]
    names = {row[0] + ".aumesh": int(row[2]) for row in rows}
    if len(names) != 532 or len(set(names.values())) != 532:
        raise ValueError("Incorrect studio roster")
    with tempfile.TemporaryDirectory(dir=out) as work:
        directory = Path(work)
        for archive in sorted((ROOT / "packaging/geometry").glob("meshlist*.tar.xz")):
            with tarfile.open(archive, "r|xz") as src:
                for member in src:
                    dest = directory / member.name
                    if not member.isfile() or member.name not in names or dest.exists():
                        raise ValueError(f"Invalid or duplicate export {member.name}")
                    with src.extractfile(member) as data, dest.open("wb") as dst:
                        shutil.copyfileobj(data, dst)
        if overrides:
            for src in overrides.glob("*.aumesh"):
                if src.name not in names:
                    raise ValueError(src)
                shutil.copyfile(src, directory / src.name)
        if set(x.name for x in directory.iterdir()) != names.keys():
            raise ValueError("Incomplete art archives")
        exe = directory / "bake.exe"
        subprocess.run(
            [compiler, "-std=c++17", "-O1", STUDIO / "export.cpp", "-o", exe],
            check=True,
        )
        blob = directory / "fleet.dat"
        with blob.open("wb") as stream:
            subprocess.run([exe, directory], stdout=stream, check=True)
        with blob.open("rb") as stream:
            magic = stream.read(8)
            n, indices, *table = struct.unpack("<1404I", stream.read(5616))
        if magic != b"AURORA04" or blob.stat().st_size != 14036 + 20 * n + 4 * indices:
            raise ValueError("Malformed geometry library")
        for name, slot in names.items():
            start, count = table[2 * slot : 2 * slot + 2]
            if not count or count % 3 or start + count > indices:
                raise ValueError(f"Bad index range for {name}")
        blob.replace(out / "fleet.dat")


def programs(out):
    # Keep rig definitions, keyed motion and finishes. Replace the old
    # screen compositor, capture sampling and shadow targets with map space.
    vert = (ROOT / "world.vert").read_text()
    frag = (ROOT / "world.frag").read_text()
    rig = (ROOT / "engine2/src/rigging.glsl").read_text()
    hook = "void animateAssembly("
    if vert.count(hook) != 1:
        raise ValueError("Missing shared vertex rig hook")
    vert = vert.replace(hook, rig + "\n" + hook)

    def between(s, a, b):
        return s[s.index(a) : s.index(b, s.index(a) + len(a))]

    vert = vert[: vert.index("    vec2 pos=vec2(q.x,q.y*.50")]
    vert += """
    // Clip the reserve round at the aft feed collar in both camera and light passes.
    if(modelSlot==99. && aloft.y<0.)
        buildCut=dot(L.xz,vec2(.93358,.35836))+24.52+aloft.y;
    serviceJoint=info.z;
    height=q.z;
    fieldPoint=worldAnchor+q*fieldUnitScale();
#ifdef TIDE_CLIP
    gl_ClipVertex=vec4(buildCut,modelKey.x>=30.&&modelKey.x<43.?height+.08:1.,0.,1.);
#endif
    gl_Position=gl_ModelViewProjectionMatrix*vec4(fieldPoint,1.);
}
"""
    vert = vert.replace(
        "uniform float clockTime",
        "varying float serviceJoint;\nvarying vec3 fieldPoint;\n"
        "uniform float unitScale;\nuniform float clockTime",
    )
    frag = (
        frag[: frag.index("float visibility(float h)")]
        + """
uniform vec3 eye;
uniform float studioLight;
varying vec3 fieldPoint;
float visibility(float h){
    return mix(.13,1.,sunVisibility(fieldPoint))*daylight(fieldPoint);
}
"""
        + between(frag, "uniform vec2 modelKey", "    if(shadow>2.5)")
        + """
    if(shadow>.5){gl_FragColor=vec4(.025,.046,.073,.42);return;}
    vec3 n=normalize(N);
    vec3 v=eye;
"""
        + between(
            frag, "    if(dot(n,v)<0.)", "    if(shadow>2.5){\n        // The surface"
        )
        + (ROOT / "engine2/src/finish.glsl").read_text()
        + """
    gl_FragColor=vec4(c,1.);
}
"""
    )
    # GLSL 1.20 reserves noise3(vec3) for a vector result. Apple's compiler
    # rejects our scalar material function when it shares that signature.
    frag = frag.replace("noise3(", "surfaceNoise(")
    key = "vec3 sun=normalize(vec3(.702,-.892,1.))"
    if frag.count(key) != 1:
        raise ValueError("Could not locate the studio key light")
    frag = frag.replace(key, "vec3 sun=normalize(sunAxis)")
    (out / "surface.vert").write_text(vert)
    (out / "surface.frag").write_text(frag)


def textures(out):
    for name in ("earth", "works"):
        with Image.open(ROOT / (name + ".png")) as image:
            image.convert("RGB").save(out / (name + ".bmp"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("out", type=Path)
    parser.add_argument("--compiler", default="c++")
    parser.add_argument("--overrides", type=Path)
    parser.add_argument("--shaders-only", action="store_true")
    parser.add_argument("--programs-only", action="store_true")
    opt = parser.parse_args()
    opt.out.mkdir(exist_ok=True, parents=True)
    programs(opt.out)
    if not opt.programs_only:
        textures(opt.out)
    if not (opt.shaders_only or opt.programs_only):
        bake(opt.out, opt.compiler, opt.overrides)
