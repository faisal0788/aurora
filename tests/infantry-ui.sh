#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export AURORA_UI_TRACE=1
INPUT_STEPS=tests/infantry-ui
FIELD_SIDE=Americans
RUN_NAME="${RUN_NAME:-infantry-ui}"
source tests/skirmish.sh
grep -Fq '[test] PASSED' "$log"
python3 tests/check_infantry.py "$SNAPS"
