#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export AURORA_PICK_AUDIT=1
INPUT_STEPS=tests/yard-hit
RUN_NAME="${RUN_NAME:-yard-hit}"
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
python3 tests/test_identity.py "$SNAPS"
