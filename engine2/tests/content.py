"""Check that the game, its authoring tools and published roster stay in sync."""

import csv
import io
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
generated = subprocess.check_output([sys.argv[1], "--roster"], text=True)
if generated != (root / "Fleet-roster.csv").read_text(encoding="utf8"):
    raise ValueError("Regenerate Fleet-roster.csv with tide-tests --roster")
rows = list(csv.DictReader(io.StringIO(generated)))
if len(rows) != 165 or len({row["Studio ID"] for row in rows}) != len(rows):
    raise ValueError("Invalid fleet model coverage")

with TemporaryDirectory() as temp:
    work = Path(temp)
    scenario = work / "coast.map"
    script = root / "tools/coast.py"
    exporter = root.parent / "studio/coastal_map.py"
    embedded = (root / "src/breakwater.inc").read_text(encoding="ascii")
    subprocess.run([sys.executable, exporter, scenario], check=True)
    archive = root.parent / "maps/aubay.yro"
    for source in [scenario, archive]:
        result = work / (source.name + ".tide")
        subprocess.run([sys.executable, script, source, result], check=True)
        text = result.read_text(encoding="ascii")
        if 'R"bay(' + text + ')bay"\n' != embedded:
            raise ValueError(f"Breakwater Bay differs from {source.name}")
    malformed = work / "bad.yro"
    malformed.write_bytes(archive.read_bytes()[:-1])
    output = work / "bad.tide"
    trial = subprocess.run([sys.executable, script, malformed, output], capture_output=True)
    if not trial.returncode or output.exists():
        raise ValueError("Truncated archive was accepted")
