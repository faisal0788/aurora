#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/close-match
RUN_NAME="${RUN_NAME:-close-match}"
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
test -s "$SNAPS/pause.bmp" && test -s "$SNAPS/resumed.bmp"
