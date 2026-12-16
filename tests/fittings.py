"""Read only the fittings used by the live renderer from the packed mesh library."""
from collections import defaultdict
from mmap import ACCESS_READ, mmap
from struct import Struct, unpack_from, iter_unpack
import sys

POINT = Struct("<hhh3b3Bhhhxx")
SLOTS = 701


def groups(data, slot):
    count, total = unpack_from("<II", data, 8)
    first, size = unpack_from("<II", data, 16 + slot*8)
    assert first + size <= total and size > 0
    start = 16 + SLOTS*20  # draw ranges, then XYZ bounds
    offset = start + count*POINT.size + 4*first
    parts = defaultdict(set)
    for index, in iter_unpack("<I", data[offset:offset + size*4]):
        assert index < count
        x, y, z, _, _, _, _, _, part, a, b, c = POINT.unpack_from(data, start+index*POINT.size)
        parts[part].add((x/128, y/128, z/128, a/256, b/256, c/256))
    return parts


def hinges(points):
    return {p[3:] for p in points}


def check(data):
    assert data[:8] == b"AURORA04"
    for slot in (92, 102, 103):
        parts = groups(data, slot)
        assert len(hinges(parts[93])) == 4
        assert hinges(parts[93]) == hinges(parts[94])
        # At full extension, the pad should contact the ground and clear
        # both the displaced axles and the lower body of each distinct rig.
        inner = min(abs(p[1])+21 for p in parts[94])
        outer = max(abs(y)+(8 if key in (11, 12) else 5) for key, vertices in parts.items()
                    if key not in (93, 94) for _, y, z, *_ in vertices if z < 5)
        assert inner > outer and abs(min(p[2] for p in parts[94])-2.51) < .1
        print(f"Slot {slot} has four supports with {inner-outer:.2f} units clearance.")
    for slot in (170, 171, 172, 173):
        parts = groups(data, slot)
        assert len(hinges(parts[90])) == 3
        assert hinges(parts[90]) == hinges(parts[96])
        assert abs(min(p[2] for p in parts[96])) < .03
    for slot in (301, 324, 342):
        parts = groups(data, slot)
        assert parts[74] and parts[75] and len(hinges(parts[95])) == 2
        left, right = sorted({p[4] for p in parts[95]})
        assert left < 0 < right
        assert right-left > 2*(5.65+1.18)
    print("Landing gear and factory carriage hinges passed.")


if __name__ == "__main__":
    with open(sys.argv[1], "rb") as stream, mmap(stream.fileno(), 0, access=ACCESS_READ) as data:
        check(data)
