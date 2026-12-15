#!/bin/bash
# Select the actual installed entry. Exercise host placement at either spawn.
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/coast
if [[ "${1:-}" == --dispatch ]]; then
    INPUT_STEPS=tests/dispatch
    shift
    if [[ "${1:-}" != --quick && -n "${1:-}" ]]; then echo 'Use --dispatch at 1080p.' >&2; exit 2; fi
fi
RUN_NAME="${RUN_NAME:-${INPUT_STEPS#tests/}}"
export AURORA_UI_TRACE=1 AURORA_FX_TRACE=1
source tests/skirmish.sh
python3 tests/check_coast.py "$SNAPS"
