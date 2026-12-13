#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/overlays
RUN_NAME="${RUN_NAME:-checkpoint-1}"
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
grep -m1 -F '[Aurora] comparison view native' "$log"
grep -m1 -F 'footprint 4' "$log"
grep -m1 -F 'cells 4 valid 1' "$log"
grep -m1 -F 'cells 4 valid 0' "$log"
grep -m1 -E '^\[ink\].*adornment' "$log"
grep -m1 -E '^\[ink\].*cursor' "$log"
grep -m1 -E '^\[ink\].*caption' "$log"
if grep -qE 'error=[1-9a-f]|invalid actor span|link failed' "$log"; then exit 1; fi
for name in $(awk '$3~/^!/{print substr($3,2)}' tests/overlays); do
    test -s "$SNAPS/$name-native.bmp" && test -s "$SNAPS/$name.bmp" || exit 1
done
python3 tests/compare.py "$SNAPS"
python3 tests/shroud.py "$SNAPS"
