"""Assemble the same shared pass sources used by the compatibility renderer.

Shaders are keyed by paired source, so edits to a pass cannot silently select
stale bytecode. This runs on the build host even when targeting another OS.
"""
from pathlib import Path
import re
import sys

src = Path(__file__).resolve().parents[1] / "src"
assets, out = map(Path, sys.argv[1:])
out.mkdir(parents=True, exist_ok=True)


def blocks(file, n=1):
    values = re.findall(r'R"\((.*?)\)"', (src / file).read_text(), re.S)
    if len(values) != n:
        raise ValueError(f"Expected {n} shader blocks in {file}, found {len(values)}")
    return values if n > 1 else values[0]


def insert(source, prefix):
    offset = source.index("\n") + 1
    return source[:offset] + prefix + source[offset:]


def pair(name, vert, frag, field=False):
    if field:
        frag = insert(frag, lighting)
    for suffix, code in (("vert", vert), ("frag", frag)):
        (out / f"{name}.{suffix}").write_bytes(code.encode("utf-8"))


sun = blocks("sun.inc")
lighting = sun + blocks("radiance.inc") + blocks("atmosphere.inc")
rig = (assets / "surface.vert").read_text()
insignia = blocks("insignia.inc")
paint = insert((assets / "surface.frag").read_text(), insignia)
shadow = paint[:paint.index("if(shadow>.5){gl_FragColor=")] + "gl_FragColor=vec4(.025,.046,.073,.42);}\n"
small = insert(blocks("distant.inc"), insignia)
pair("surface", rig, paint, True)
pair("caster", rig, shadow, True)
pair("distant", insert(rig, "#define TIDE_CLIP\n"), small, True)
pair("grove", rig, insert(small, "#define TIDE_GROVE\n"), True)
world, effects = blocks("view.cpp", 2)
pair("effects", world, effects, True)
pair("terrain", world, blocks("terrain.inc"), True)
screen, separate, blur, composite, upscale = blocks("post.inc", 5)
pair("shafts", screen, "#version 120\n" + sun + separate)
pair("blur", screen, blur)
pair("composite", screen, composite)
pair("upscale", screen, upscale)
weather, particles = blocks("weather_fx.inc", 2)
pair("rain", "#version 120\n#define LAYERS\n" + weather, particles)
pair("precipitation", "#version 120\n" + weather, particles)
