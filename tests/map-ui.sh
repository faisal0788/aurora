#!/bin/bash
# Check both ways of cancelling after browsing a different battlefield.
set -euo pipefail
cd "$(dirname "$0")/.."
case "${1:-}" in ''|--quick) ;; *) echo 'Run the map menu test at 1080p.' >&2; exit 2;; esac
INPUT_STEPS=tests/map-ui
RUN_NAME="${RUN_NAME:-map-ui}"
source tests/skirmish.sh
grep -Fq '[test] PASSED' "$log"
python3 tests/check_map_ui.py "$SNAPS"
