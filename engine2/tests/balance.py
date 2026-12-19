"""Audit scheduling, stat aggregation and invalid multiplayer configurations."""
import csv
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

league, host = sys.argv[1:]
with TemporaryDirectory() as tmp:
    outputs = []
    for workers in ("1", "4"):
        prefix = str(Path(tmp) / workers)
        subprocess.run(
            [league, "--threads", workers, "--smoke", "--out", prefix], check=True
        )
        outputs.append(
            tuple(Path(f"{prefix}-{name}.csv").read_bytes() for name in ("matches", "units"))
        )
    assert outputs[0] == outputs[1]
    games = list(csv.DictReader(outputs[0][0].decode().splitlines()))
    assert len(games) == 8
    assert {int(g["seats"]) for g in games} == {2, 4, 6, 8}
    for a, b in zip(games[::2], games[1::2]):
        assert a["pair"] == b["pair"] and a["first"] == b["second"]
        assert a["styleA"] == b["styleB"] and a["ticks"] == b["ticks"] == "180"
    rows = list(csv.DictReader(outputs[0][1].decode().splitlines()))
    assert len(rows) == 165
    assert sum(int(row["deployed"]) for row in rows) >= 32
for invalid in [
    "--players 1", "--players 9", "--teams 1,1", "--bots 2,1", "--crews 0,7",
    "--players 4 --teams 0,1", "--styles 2,1,0", "--players 5 --bay", "--bots 0,4",
]:
    result = subprocess.run([host, *invalid.split()], capture_output=True, timeout=4)
    assert result.returncode == 1 and b"READY" not in result.stdout, invalid
