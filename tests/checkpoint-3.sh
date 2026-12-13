#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export AURORA_FX_TRACE=1
case ${SCENARIO:-combat} in
    combat|sale) INPUT_STEPS=tests/${SCENARIO:-combat} ;;
    *) exit 2 ;;
esac
RUN_NAME="${RUN_NAME:-checkpoint-3-${SCENARIO:-combat}}"
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
if grep -qE 'error=[1-9a-f]|invalid actor span|link failed' "$log"; then exit 1; fi
python3 tests/check_combat.py "$SNAPS" "$INPUT_STEPS"
python3 tests/check_lines.py "$SNAPS"
