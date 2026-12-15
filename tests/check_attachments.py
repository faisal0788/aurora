"""Check 3D attachments in skirmish logs recorded with AURORA_ATTACH_TRACE=1.

Pass logs from a camera sweep around a completed refinery or a parachute
drop. Keep the drop in view while turning and zooming through touchdown.
"""
from collections import defaultdict
from math import cos, dist, hypot, radians, sin
from pathlib import Path
import re
import sys


def check(path):
    by_actor = defaultdict(list)
    worst = 0
    text = path.read_text(errors="replace")
    if "[test] PASSED" not in text or re.search(r"error=[1-9a-f]|link failed", text):
        raise ValueError("Skirmish failed or encountered a GPU error")
    if re.search(r"^\[cue\] \d+ (?:PARACH |[GN]AREFN(?:OR|L[1-4]D?) )", text, re.M):
        raise ValueError("Duplicate 2D effect")
    for line in text.splitlines():
        if not line.startswith("[socket] "):
            continue
        _, frame, kind, actor, mesh, *data = line.split()
        (x, y, z, px, py, pz, sx, sy, fx, fy, fz, cx, cy,
         mag, yaw, tilt, scale, inv) = map(float, data)
        by_actor[kind, actor].append((x, y, z, mag, yaw, tilt, inv))
        if kind == "intake":
            # Independent measurements from the two intake rims.
            u, v, h = {"302": (15.55, 5.1, 10.66), "325": (13.1, .85, 10.2)}[mesh]
            k = scale / 2**.5
            expected = (x+(u-v)*k, y+(u+v)*k, z+(h-2.58)*scale)
            if dist(expected, (px, py, pz)) > .05:
                raise ValueError(f"Intake moved off the model at {frame}")
        elif kind == "harness" and mesh == "200":
            if hypot(px-x, py-y) > 5 or not 18 < pz-z < 26:
                raise ValueError(f"Harness separated at {frame}")
        # Equivalent to the camera in world.vert, including perspective.
        a, b = radians(yaw), radians(tilt)
        u, v, h = px-fx, py-fy, pz-fz
        along = sin(a)*u + cos(a)*v
        depth = cos(b)*along + sin(b)*h
        zoom = mag / max(.01, 1-inv*depth)
        actual = (cx+zoom*(cos(a)*u-sin(a)*v), cy+zoom*(sin(b)*along-cos(b)*h))
        error = dist(actual, (sx, sy))
        if not error < .5:  # traces round the camera and positions to 3 decimals
            raise ValueError(f"Projection off by {error:.2f} pixels at {frame}")
        worst = max(worst, error)
    if not by_actor:
        raise ValueError("No attachment samples")
    exercised = set()
    for (kind, actor), rows in by_actor.items():
        spans = [max(c)-min(c) for c in zip(*rows)]
        dx, dy, dz, zoom, turn, tilt, lens = spans
        if max(dx, dy) > .02 or (kind == "intake" and dz > .02):
            raise ValueError(f"{kind} drifted during the sweep for {actor}: {spans[:3]}")
        if zoom > .1 and turn > 10 and tilt > 4 and lens > 0:
            if kind == "intake" or dz > 100:
                exercised.add(kind)
    if exercised != {kind for kind, _ in by_actor}:
        raise ValueError("Incomplete camera sweep. Check zoom, turn, tilt and perspective")
    if "harness" in exercised:
        traces = text.rsplit(" harness ", 1)[-1]
        if not re.search(r"^\[test\] \d+ !landed ", traces, re.M):
            raise ValueError("Missing landing capture or parachute still visible")
    print(path, len(by_actor), "actors,", sum(map(len, by_actor.values())),
          "samples, maximum projection difference", round(worst, 3), "pixels")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit("Usage: check_attachments.py LOG [LOG ...]")
    for arg in sys.argv[1:]:
        check(Path(arg))
