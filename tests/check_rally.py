"""Measure the building rally overlay in a live blue Allied skirmish."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image

root = Path(sys.argv[1])
if '[test] PASSED' not in (root/'log').read_text(errors='replace'):
    raise SystemExit('Rally skirmish did not finish')

def pixels(name, native=False):
    ink = (74, 129, 205) if native else (69, 129, 248)
    with Image.open(root/(name + ('-native.bmp' if native else '.bmp'))) as frame:
        scale = frame.height / 720
        rgb = np.asarray(frame.crop((0, 0, round(1112*scale), round(688*scale))).convert('RGB'))
        y, x = np.where(np.all(rgb == ink, axis=2))
        return (np.column_stack((x, y)) + .5) / scale

def route(name, compare=False):
    dots = pixels(name)
    if len(dots) < 100:
        raise SystemExit(f'{name} missing rally dashes')
    # The native line shares its colour with the faction paint. Fit the
    # isolated HD stroke first, then check native support along its length.
    centre = dots.mean(axis=0)
    axis = np.linalg.eigh(np.cov(dots.T))[1][:, -1]
    if axis[0] < 0:
        axis = -axis
    along = (dots - centre) @ axis
    ends = centre + np.array([[along.min()], [along.max()]]) * axis
    if np.ptp(along) < 100 or np.diff(np.sort(along)).max() > 12:
        raise SystemExit(f'{name} incomplete line {ends}')
    if compare:
        delta = pixels(name, True) - centre
        near = abs(delta @ [-axis[1], axis[0]]) < 3
        bins = np.histogram(delta[near] @ axis, 12, (along.min(), along.max()))[0]
        if np.count_nonzero(bins >= 4) < 10:
            raise SystemExit(f'{name} misses native rally line {bins}')
    print(name, ends.round(1).tolist())
    return ends

for name in ('selected', 'deselect', 'clean'):
    if len(pixels(name)) > 15:
        raise SystemExit(f'{name} stray rally line')
first = route('away', True)
np.testing.assert_allclose(route('pan'), first + [80, 0], atol=3)
# On this level road the order vector rotates 45 degrees and pitches to 40.
dx, dy = first[1] - first[0]
expected = np.array([dx - 2*dy, (dx + 2*dy)*np.sin(np.radians(40))]) / np.sqrt(2)
turn = route('turn')
np.testing.assert_allclose(turn[1] - turn[0], expected, atol=6)
zoom = route('zoom')
if np.linalg.norm(zoom[1] - zoom[0]) < 1.15*np.linalg.norm(expected):
    raise SystemExit('Zoom did not enlarge the route')
route('perspective')
second = route('second', True)
if np.linalg.norm(first[1] - second[1]) < 65:
    raise SystemExit('Rally point did not move')
np.testing.assert_allclose(second[0], first[0], atol=3)
np.testing.assert_allclose(route('reselect', True), second, atol=3)
