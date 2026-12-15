"""Check the Allied yard's crane sweep against the hangar and unfolding door.

Run with Python 3 from the source root. Use an optional GACNST.aumesh path
to check a design exported from Blender before replacing the local asset.
"""
import math
from pathlib import Path
import struct
import sys


def ease(a, b, t):
    x = min(1., max(0., (t - a) / (b - a)))
    return x * x * (3. - 2. * x)


def clearance(path):
    raw = Path(path).read_bytes()
    signature, tag, slot, count, solids = struct.unpack_from('<8s32sIII', raw)
    assert (signature, tag.rstrip(b'\0'), slot) == (b'AUMESH1\0', b'GACNST', 300)
    vertices = list(struct.iter_unpack('<12f', raw[64 + solids * 4:]))
    assert len(vertices) == count
    crane, shutter, hall = set(), set(), set()
    for x, y, z, *_, part, u, v, w in vertices:
        x, y, z = (round(c * 128.) / 128. for c in (x, y, z))
        u, v, w = (round(c * 256.) / 256. for c in (u, v, w))
        if part == 65:
            crane.add((x - u, y - v, v))
        elif part == 62 and u > 9. and v > 0. and w > 2.9:
            shutter.add((y - v, z - w, v))
        elif part == 63 or part == 62 and u > 9. and w > 2.9:
            hall.add(y)

    # In world.vert the two yaws sum to [-.127, .287]. The hook's
    # additional travel is purely vertical. Bound each vertex between
    # samples using its maximum tangential speed per radian.
    step = .414 / 512.
    near = min(pin + dx * math.sin(a) + dy * math.cos(a)
               - .5 * step * math.hypot(dx, dy)
               for i in range(513) for a in [-.127 + i * step]
               for dx, dy, pin in crane)

    # During construction and sale the shutter extension and cos(angle)
    # increase while sin(angle) decreases. Use opposite interval ends to
    # bound their product. All parts share the same positive pad scaling.
    front = max(hall)
    for i in range(1000):
        t0, t1 = i / 1000., (i + 1) / 1000.
        sine = math.sin(1.49 * (1. - ease(.33, .72, t0)))
        cosine = math.cos(1.49 * (1. - ease(.33, .72, t1)))
        extension = .22 + .78 * ease(.50, .79, t1)
        front = max(front, max(pin + max(0., dy) * cosine + max(0., dz) * sine * extension
                               for dy, dz, pin in shutter))
    assert near > front, f'Crane reaches {near:.3f}, hangar extends to {front:.3f}'
    print(f'Allied crane clears the hangar throughout deployment by at least {near-front:.3f} model units.')


if __name__ == '__main__':
    clearance(sys.argv[1] if len(sys.argv) > 1 else 'work/mesh-edits/GACNST.aumesh')
