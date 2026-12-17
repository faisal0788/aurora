#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export AURORA_PICK_AUDIT=1
INPUT_STEPS=tests/direct
RUN_NAME="${RUN_NAME:-direct}"
source tests/skirmish.sh
python3 tests/check_flank.py "$SNAPS"
python3 tests/check_direct.py "$SNAPS"
