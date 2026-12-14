#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export AURORA_UI_TRACE=1
INPUT_STEPS=tests/field-ui
FIELD_SIDE=Americans
if [[ "${1:-}" == --soviet ]]; then FIELD_SIDE=Russians; shift; fi
RUN_NAME="${RUN_NAME:-field-ui-$FIELD_SIDE}"
source tests/skirmish.sh
if grep -Eq 'error=[1-9a-f]|invalid actor span|link failed' "$log"; then exit 1; fi
python3 tests/check_field_ui.py "$SNAPS"
