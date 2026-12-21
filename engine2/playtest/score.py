"""Score one offline Tideline first-play cohort. Python 3.8+, standard library only."""
import argparse
import csv
import re
import sys
from collections import Counter
from decimal import Decimal
from pathlib import Path

SHEET = Path(__file__).with_name("observations.csv")
IDS = tuple(f"P{i:02}" for i in range(1, 11))
TIMES = ("deploy_s", "income_s", "counter_s")
FIELDS = (
    "participant", "first_play", "coached", "status", *TIMES,
    "defeat_source", "defeat_answer", "explains_defeat",
    "loss_readable", "route_readable", "route_answer",
    "muted_alert", "alert_s", "notes",
)
FOLLOW_UP = ("loss_readable", "route_readable", "muted_alert")
CHOICES = {
    "first_play": ("yes", "no"),
    "coached": ("yes", "no"),
    "status": ("complete", "stopped"),
    "defeat_source": ("own", "reference"),
    "explains_defeat": ("yes", "no"),
    **{key: ("yes", "no", "unavailable") for key in FOLLOW_UP},
}


def read_sheet(stream):
    reader = csv.DictReader(stream, strict=True)
    if reader.fieldnames != list(FIELDS):
        raise ValueError("Use the original observations.csv header and column order.")
    rows = {}
    for raw in reader:
        if None in raw or None in raw.values():
            raise ValueError(f"Line {reader.line_num} has the wrong column count.")
        row = {k: v.strip() for k, v in raw.items()}
        pid = row["participant"]
        if pid not in IDS or pid in rows:
            raise ValueError(f"Line {reader.line_num} needs a unique ID from P01 through P10.")
        for key, allowed in CHOICES.items():
            if row[key] and row[key] not in allowed:
                raise ValueError(f"{pid} {key} must be blank or one of {', '.join(allowed)}.")
        for key in (*TIMES, "alert_s"):
            value = row[key]
            if not value or (key in TIMES and value == "miss"):
                continue
            if not re.fullmatch(r"[0-9]+(?:\.[0-9]+)?", value):
                raise ValueError(f"{pid} {key} requires nonnegative decimal seconds.")
            row[key] = Decimal(value)
        if row["alert_s"] != "" and row["muted_alert"] != "yes":
            raise ValueError(f"{pid} alert_s requires a successful muted alert response.")
        rows[pid] = row
    missing = sorted(set(IDS) - rows.keys())
    if missing:
        raise ValueError("Restore the missing rows, leaving unknown results blank. " + ", ".join(missing))
    return rows


def classify(row):
    if row["first_play"] == "no" or row["coached"] == "yes":
        return "ineligible"
    if not row["first_play"] or not row["coached"] or not row["status"]:
        return "missing"
    if row["status"] == "stopped":
        return "stopped"
    if any(row[k] == "" for k in TIMES):
        return "missing"
    timely = all(row[k] != "miss" and row[k] <= 300 for k in TIMES)
    return "pass" if timely else "fail"


def report(rows):
    groups = {k: [] for k in ("pass", "fail", "stopped", "missing", "ineligible")}
    for pid in IDS:
        groups[classify(rows[pid])].append(pid)
    if groups["ineligible"] or groups["missing"]:
        decision = "INCOMPLETE"
    elif len(groups["pass"]) >= 8:
        decision = "MET"
    else:
        decision = "NOT MET"
    lines = [f"Phase 10 first play  {decision}", f"All three actions within 300 seconds   {len(groups['pass'])}/10   Target 8/10"]
    for label, people in groups.items():
        lines.append(f"{label:12} {len(people):2}   {' '.join(people)}".rstrip())
    completed = [rows[pid] for key in ("pass", "fail") for pid in groups[key]]
    lines.append("Follow-up only, among eligible completed sessions")
    explanations = Counter(
        (r["explains_defeat"] or "unrated") if r["defeat_answer"] else "missing"
        for r in completed
    )
    lines.append(f"explains_defeat  yes {explanations['yes']}   no {explanations['no']}   "
                 f"unrated {explanations['unrated']}   missing {explanations['missing']}")
    for key in FOLLOW_UP:
        counts = Counter(r[key] for r in completed)
        lines.append(f"{key:16} yes {counts['yes']}   no {counts['no']}   "
                     f"unavailable {counts['unavailable']}   blank {counts['']}")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sheet", nargs="?", type=Path, default=SHEET)
    args = parser.parse_args()
    try:
        with args.sheet.open(encoding="utf-8-sig", newline="") as stream:
            print(report(read_sheet(stream)))
    except (OSError, csv.Error, ValueError) as exc:
        print(f"Cannot score sheet. {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
