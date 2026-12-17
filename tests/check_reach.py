"""Verify that the same visible yard becomes selectable after a camera rebase."""
import re
import sys
from pathlib import Path

text = (Path(sys.argv[1]) / 'log').read_text(errors='replace')
segment = text.split('!wide ', 1)[-1].split('!chosen ', 1)[0]
calls = re.findall(r'^\[view-sync\] ', segment, re.M)
if len(calls) != 1:
    raise SystemExit(f'Expected one native camera follow-up, saw {len(calls)}')
clicks = re.findall(r'^\[orbit-click\] (\w+) at (\d+),(\d+) move (\d+).*zoom ([.\d]+)', segment, re.M)
if len(clicks) != 2 or clicks[0][0] != clicks[1][0] or float(clicks[0][4]) > .76:
    raise SystemExit(f'Wrong subject or zoom {clicks}')
ident = clicks[0][0]
if any(abs(int(clicks[0][i])-int(clicks[1][i]))>2 for i in (1,2)):
    raise SystemExit(f"Screen landmark moved during follow-up {clicks}")
if re.search(r"^\[selected\] (wide|restored) "+ident+"$", text,re.M):
    raise SystemExit("Yard must start deselected")
if not re.search(r'^\[hit\] type 2 actor '+ident+r' .*permitted 1', segment, re.M):
    raise SystemExit('Target did not acquire a valid host click')
if not re.search(r'^\[selected\] chosen '+ident+'$',text,re.M):
    raise SystemExit('The game did not select the clicked yard')
for name in ('side','wide','restored','chosen'):
    if not re.search(r'^\[pixels\] '+name+' '+ident+' role 2 open 255 lit [1-9]', text,re.M):
        raise SystemExit('Yard disappeared during '+name)
print('Rebased once, then selected the same yard at 0.75x')
