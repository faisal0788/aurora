#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export AURORA_PICK_AUDIT=1
INPUT_STEPS=tests/picking
RUN_NAME="${RUN_NAME:-checkpoint-2}"
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
if grep -qE 'error=[1-9a-f]|invalid actor span|link failed' "$log"; then exit 1; fi
python3 tests/check_picks.py "$SNAPS"
