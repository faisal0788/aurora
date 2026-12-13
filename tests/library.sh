#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/library
RUN_NAME="${RUN_NAME:-library}"
export AURORA_FX_TRACE=1
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
python3 tests/library.py "$SNAPS"
