#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export AURORA_PICK_AUDIT=1
INPUT_STEPS=tests/flank
RUN_NAME="${RUN_NAME:-flank}"
source tests/skirmish.sh
python3 tests/check_flank.py "$SNAPS"
python3 tests/check_reach.py "$SNAPS"
