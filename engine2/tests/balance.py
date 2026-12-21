"""Audit scheduling, stat aggregation and invalid multiplayer configurations."""
import csv
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

league, host, *coastal = sys.argv[1:]


def league_smoke(tmp, *rules):
    outputs = []
    for workers in ("1", "4"):
        prefix = str(Path(tmp) / workers)
        subprocess.run(
            [league, *rules, "--threads", workers, "--smoke", "--out", prefix], check=True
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
    return [row["checksum"] for row in games]


def mirrored_coast(executable, rule):
    rows = list(csv.DictReader(subprocess.check_output(
        [executable, "--glasswater", rule, "--smoke"], text=True
    ).splitlines()))
    assert len(rows) == 144
    fixtures = set()
    for i in range(0, len(rows), 4):
        group = rows[i:i+4]
        assert [(r["seat"], r["sea"]) for r in group] == [
            ("0", "0"), ("0", "1"), ("1", "0"), ("1", "1"),
        ]
        fields = ("level", "expedition", "raider", "defender", "style", "rivalStyle")
        values = {tuple(r[k] for k in fields) for r in group}
        assert len(values) == 1
        fixtures.update(values)
        assert all(r["ticks"] == "180" for r in group)
        for a, b in (group[:2], group[2:]):
            assert a["pair"] == b["pair"] and a["hash"] != b["hash"]
    assert len(fixtures) == 36


with TemporaryDirectory() as tmp:
    classic = league_smoke(tmp)
    advanced = league_smoke(tmp, "--advanced")
    beta = league_smoke(tmp, "--beta")
    adaptive = league_smoke(tmp, "--adaptive")
    assert all(a != b for a, b in zip(beta, adaptive))
    assert all(a != b for a, b in zip(advanced, beta))
    assert all(a != b for a, b in zip(classic, advanced))
    prefix = str(Path(tmp) / "crosswind")
    subprocess.run(
        [league, "--advanced", "--crosswind", "500", "1", "--ticks", "20", "--out", prefix],
        check=True,
    )
    with open(f"{prefix}-matches.csv", newline="", encoding="utf-8") as data:
        rows = list(csv.DictReader(data))
    assert len(rows) == 144
    for a, b in zip(rows[::2], rows[1::2]):
        assert a["terrain"] == b["terrain"] == "502"
        assert a["first"] == b["second"] and a["second"] == b["first"]
        assert a["styleA"] == b["styleB"] == a["styleB"] == b["styleA"]
    for args in (["1"], ["-1", "1"], ["0", "0"], ["0", "65"], ["0", "1", "--teams"]):
        invalid = subprocess.run([league, "--crosswind", *args], capture_output=True, timeout=4)
        assert invalid.returncode == 1
if coastal:
    mirrored_coast(coastal[0], "--advanced")
    mirrored_coast(coastal[0], "--adaptive")

for invalid in [
    "--players 1", "--players 9", "--teams 1,1", "--bots 2,1", "--crews 0,7",
    "--players 4 --teams 0,1", "--styles 2,1,0", "--players 5 --bay", "--bots 0,5",
]:
    result = subprocess.run([host, *invalid.split()], capture_output=True, timeout=4)
    assert result.returncode == 1 and b"READY" not in result.stdout, invalid
