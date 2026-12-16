"""Orbit back to the base when it is outside the native viewport."""
import re
import sys
from pathlib import Path

data = (Path(sys.argv[1]) / "log").read_text(errors="replace")
if "[test] PASSED" not in data:
    raise SystemExit("Incomplete flank capture")
origin, shots = None, {}
for line in data.splitlines():
    if line.startswith("[presented] "):
        origin = int(line.split()[2])
    elif line.startswith("[test] ") and " !" in line:
        shots[line.split()[2][1:]] = origin
yards = {}
for shot, actor, lit, total in re.findall(
        r"^\[pixels\] (deployed|side|home) (\w+) role 2 open 255 lit (\d+) total (\d+)", data, re.M):
    if int(lit) > 5000 and int(lit) > .6 * int(total):
        yards.setdefault(shot, set()).add(actor)
if not all(shot in shots for shot in ("deployed", "side", "home")):
    raise SystemExit("Missing camera origins")
if shots["side"] - shots["deployed"] < 670:
    raise SystemExit("Pan did not clear the original viewport")
common = set.intersection(*(yards.get(shot, set()) for shot in ("deployed", "side", "home")))
if not common:
    raise SystemExit("No common lit building in all three views")
print("Same yard visible before pan, at 90 degrees and after reset", shots)
