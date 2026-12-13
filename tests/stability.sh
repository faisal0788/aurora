#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export AURORA_SIZE_TRACE=1 AURORA_FX_TRACE=1
INPUT_STEPS=tests/stability
RUN_NAME="${RUN_NAME:-stability}"
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
if grep -qE 'error=[1-9a-f]|invalid actor span|link failed' "$log"; then exit 1; fi
python3 tests/stability.py "$SNAPS"
