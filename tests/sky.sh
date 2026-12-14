#!/bin/bash
# A fixed visual sequence using synthetic animation cues in a real skirmish.
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/sky
RUN_NAME="${RUN_NAME:-sky-check}"
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
grep -F '[sky]' "$log"
if grep -Eq 'error=[1-9a-f]|Sky effects unavailable|invalid actor span|link failed' "$log"; then exit 1; fi
python3 tests/check_sky.py "$SNAPS"
