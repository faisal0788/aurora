"""Check the actual GI status strip at normal zoom, in orbit and deployed."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image

root = Path(sys.argv[1])
frame, shown, shots = [], [], {}
target = None
for line in (root/'log').read_text(errors='replace').splitlines():
    fields = line.split()
    if line.startswith('[orbit-click] ') and ' move 9 ' in line:
        target = fields[1]
    if line.startswith('[squad] E1 ') and fields[-2:] == [target, '1']:
        frame.append(tuple(map(float, fields[2:7])))
    elif line.startswith('[presented] '):
        shown, frame = frame, []
    elif line.startswith('[test] ') and len(fields) >= 3 and fields[2].startswith('!'):
        shots[fields[2][1:]] = shown

for name in ('standing', 'close', 'side', 'deployed'):
    with Image.open(root/(name+'.bmp')) as image:
        pixels = np.asarray(image.convert('RGB'), dtype=np.int16)
    k = pixels.shape[1]/1280
    if not shots.get(name):
        raise SystemExit('Missing GI strip in '+name)
    # A second soldier can be nearer the centre when the camera turns.
    # Check the clicked ID, confirmed in the actual selection, on this frame.
    (action,x,head,edge,scale), = shots[name]
    if name=='deployed' and action not in (28,29,30):
        raise SystemExit('Deployment did not complete')
    if not (0 < scale <= 2*k+.1 and head-edge >= (5 if name=='standing' else 24)*k):
        raise SystemExit('Status strip would cover the helmet in '+name)
    # Measure the green ticks above the projected head on the presented frame.
    strip = pixels[max(0,round(edge-6*scale)):round(edge+1),
                   max(0,round(x-11*scale)):round(x+11*scale)]
    r,g,b = strip.transpose(2,0,1)
    green = (g>100)&(g-r>54)&(g-b>58)
    if not green.size or green.sum(axis=1).max() < 5*scale:
        raise SystemExit('Missing visible health ticks in '+name)
    print(name, 'GI strip above head by',round(head-edge),'pixels')
