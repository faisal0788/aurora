"""Verify scrolling from map origins logged by the normal presentation path."""
from pathlib import Path
import sys

view={}
pans=[]
current=None
for line in (Path(sys.argv[1])/'log').read_text(errors='replace').splitlines():
    fields=line.split()
    if line.startswith('[presented] '):
        current=tuple(map(int,fields[2:4]))
    elif line.startswith('[test] ') and len(fields)>2 and fields[2].startswith('!'):
        view[fields[2][1:]]=current
    elif line.startswith('[pan] '):pans.append(float(fields[1]))
print('Zoomed and rotated origins',view)
# A starting location can abut either end of the map.
if view['left'][0]>=view['right'][0]-50 or view['return'][0]<=view['left'][0]+50:
    raise SystemExit('Horizontal edge scroll stalled or reversed')
if view['south'][1]<=view['north'][1]+50:
    raise SystemExit('Turned edge scroll stalled or reversed')
if abs(view['north'][0]-view['south'][0])>25:
    raise SystemExit('Rotated view drifted off axis')
if len(pans)!=2 or not 2.48<pans[1]/pans[0]<2.52:
    raise SystemExit(f'Unexpected middle-drag distances {pans}')
print('Middle drag distances',pans)
