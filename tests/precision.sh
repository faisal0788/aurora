#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
RUN_NAME="${RUN_NAME:-precision}"
export AURORA_TEST_PREFS="$PWD/work/$RUN_NAME/" AURORA_UI_TRACE=1 AURORA_PICK_AUDIT=1
mkdir -p "$AURORA_TEST_PREFS"
rm -f "$AURORA_TEST_PREFS/camera-v1.txt"
INPUT_STEPS=tests/precision
CAMERA_CASE=tests/precision
source tests/skirmish.sh
grep -m1 '^\[recall\]' "$log"
grep -m1 '^\[guide\]' "$log"
grep -m1 '^\[lens\] save' "$log"
# Start again with the same profile. Check preference restoration, then
# change the physical pointer immediately after a distant click.
cp "$log" "$SNAPS/recall.log"
sed 's/140 pickYard/140 abortYard/' tests/direct > "$SNAPS/cancel"
INPUT_STEPS="$SNAPS/cancel"
case "${1:-}" in *4k) set -- --quick-4k;; *) set -- --quick;; esac
source tests/skirmish.sh
python3 - "$SNAPS" <<'PY'
from pathlib import Path
import sys,re
p=Path(sys.argv[1])
log=(p/'log').read_text(errors='replace')
prefs=(p/'camera-v1.txt').read_text().split()
assert '[lens] load '+' '.join('%.2f'%float(n) if i!=3 else n for i,n in enumerate(prefs)) in log
assert '[test] PASSED' in log and '[view-sync]' in log and '[field-click]' not in log
target=re.findall(r'\[orbit-click\] (\w+) .* move 15 ',log)[0]
assert '[selected] chosen '+target not in log
print('Saved lens restored and pointer movement cancelled a pending order')
PY
