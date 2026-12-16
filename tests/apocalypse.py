"""Check animation groups in the same model archive the installer consumes."""
from pathlib import Path
import struct
import tarfile

root = Path(__file__).resolve().parents[1]
with tarfile.open(root/'packaging/geometry/meshlist00.tar.xz') as archive:
    data = archive.extractfile('APOC.aumesh').read()
magic, name, slot, count, solids = struct.unpack_from('<8s32sIII', data)
assert magic == b'AUMESH1\0' and name.rstrip(b'\0') == b'APOC' and slot == 90
corners = memoryview(data)[64 + 4*solids:]
assert len(corners) == count*48
panels = [0, 0]
turning = 0
for x, y, z, part in struct.iter_unpack('<3f20xf12x', corners):
    if x > 5 and abs(y) > 13 and 7 < z < 13.1:
        assert part == 0, 'A front body panel moves with the turning assembly'
        panels[y > 0] += 1
    if part == 1:
        assert z > 13, 'Turning assembly includes low body geometry'
        turning += 1
# Mirrored bevels are slightly asymmetric where the sample region cuts them.
assert turning and min(panels) and min(panels) > .98*max(panels), (turning, panels)
print('APOC stationary front panels', panels, 'rotating corners', turning)
