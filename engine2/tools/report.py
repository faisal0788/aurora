"""Summarize tide-balance results. Preserve unresolved games as their own column."""
import argparse
import csv
from collections import Counter
from itertools import combinations
from pathlib import Path

fleets = ("Azure", "Ember", "Veil")
parser = argparse.ArgumentParser()
parser.add_argument("prefix", help="prefix passed to tide-balance --out")
parser.add_argument("--title", default="Tideline balance review")
args = parser.parse_args()


def read(name):
    with Path(f"{args.prefix}-{name}.csv").open(newline="", encoding="utf8") as f:
        return list(csv.DictReader(f))


games, designs = read("matches"), read("units")
if not games or len(games) % 2:
    raise ValueError("Schedule incomplete")
for a, b in zip(games[::2], games[1::2]):
    if (
        any(a[k] != b[k] for k in ("pair", "terrain", "landing", "level", "seats"))
        or a["first"] != b["second"] or a["second"] != b["first"]
        or a["styleA"] != b["styleB"] or a["styleB"] != b["styleA"]
    ):
        raise ValueError(f"Missing positional mirror for {a['pair']}")


def rate(w, l):
    return f"{100 * w / (w + l):.1f}%" if w + l else "—"


def score(label, rows):
    results = Counter(g["outcome"] for g in rows)
    wins = []
    for fleet in fleets:
        played = [g for g in rows if fleet in (g["first"], g["second"]) and g["outcome"] in fleets]
        wins.append(rate(results[fleet], len(played) - results[fleet]))
    first = sum(g["outcome"] == g["first"] for g in rows)
    second = sum(g["outcome"] == g["second"] for g in rows)
    cells = [label, len(rows), *wins, rate(first, second), results["draw"], results["timeout"]]
    print("| " + " | ".join(map(str, cells)) + " |")


print(f"# {args.title}\n")
print(f"**{len(games):,} AI games** across {len(games)//2:,} mirrored pairs. "
      "The commanders swapped sides with their fleet and strategy. "
      "Win rates exclude draws and games still in progress at the tick limit. "
      "Each fleet's percentage uses its own games. First side means the first team on the map.\n")
print("These are deterministic skirmishes under the normal game rules. "
      "The eight-minute default is a measurement limit. Play continues normally in the game. "
      "These results measure the included bots. Human strategy and map choice can change a matchup.\n")
print("| Setup | Games | Azure | Ember | Veil | First side | Draw | Unfinished |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for size in sorted({int(g["seats"]) for g in games}):
    subset = [g for g in games if int(g["seats"]) == size]
    label = f"{size//2}v{size//2}"
    score(label, subset)
    for mode, name in enumerate(["Rapid", "Expedition"]):
        score(f"{label} {name}", [g for g in subset if g["landing"] == str(mode)])
if any(g["seats"] != "2" for g in games):
    score("All team battles", [g for g in games if g["seats"] != "2"])
focus = [g for g in games if g["seats"] == "2"] or games
kind = "Duels" if focus[0]["seats"] == "2" else "Team games"
print(f"\n## {kind} by matchup\n")
print("| Opponents | First fleet wins | Second fleet wins | First fleet win rate | Unfinished |")
print("| --- | ---: | ---: | ---: | ---: |")
for a, b in combinations(fleets, 2):
    counts = Counter(g["outcome"] for g in focus if {g["first"], g["second"]} == {a, b})
    print(f"| {a} vs {b} | {counts[a]} | {counts[b]} | {rate(counts[a],counts[b])} | {counts['timeout']} |")
print(f"\n## {kind} by battlefield\n")
print("| Battlefield | Games | Azure | Ember | Veil | First side | Draw | Unfinished |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for k in sorted({int(g["terrain"]) for g in focus}):
    name = {0: "Glasswater", 1: "Breakwater"}.get(k, f"Crosswind seed {k-2}")
    for mode, suffix in enumerate(("Rapid", "Expedition")):
        score(f"{name} · {suffix}",
              [g for g in focus if int(g["terrain"]) == k and int(g["landing"]) == mode])

print("\n## Designs to review\n")
print(f"{kind} only. The ratio divides the replacement value removed by direct damage "
      "by the roster value of all deployments, including starting pieces. "
      "The table flags the highest ratios among designs deployed at least 100 times. "
      "A high ratio can reflect a favorable matchup or long defensive uptime. "
      "Healing, disabling, mining, capture and damage over time do not earn credit here.\n")
print("| Fleet | Design | Deployed | Kills | Value ratio |")
print("| --- | --- | ---: | ---: | ---: |")
ranked = sorted(
    ((int(d["creditsRemoved"]) / int(d["deploymentValue"]), d)
     for d in designs if int(d["deployed"]) >= 100 and int(d["deploymentValue"]) > 0),
    key=lambda pair: -pair[0]
)
for ratio, d in ranked[:10]:
    print(f"| {d['fleet']} | {d['name']} | {d['deployed']} | {d['kills']} | {ratio:.2f}× |")
print(f"\n{sum(int(d['deployed']) > 0 for d in designs)} of {len(designs)} roster designs appeared in "
      "these deployment statistics. The full roster has separate production tests.")
