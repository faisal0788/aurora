#!/bin/bash
# Real production with zoom, rotation and a pitched lens. Only input
# accepted by the host counts as a successful placement.
set -euo pipefail
cd "$(dirname "$0")/.."
RUN_NAME="${RUN_NAME:-angled}"
mkdir -p "work/$RUN_NAME"
INPUT_STEPS="work/$RUN_NAME/route"
export AURORA_UI_TRACE=1
CAMERA_CASE=tests/direct
awk '{if ($3=="east"){print "ffff 100 ^Right\nffff 100 ^Right\nffff 100 ^Up\nffff 540 ^="}
    print; if($3=="!power"){print "ffff 210 #";exit}}' tests/coast > "$INPUT_STEPS"
source tests/skirmish.sh
grep -m1 '^\[placement\]' "$log"
grep -m1 '^\[health\] GAPOWR' "$log"
grep -m1 '^\[test\] PASSED' "$log"
