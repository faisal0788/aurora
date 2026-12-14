#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/scroll
RUN_NAME="${RUN_NAME:-scroll}"
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
python3 tests/check_scroll.py "$SNAPS"
