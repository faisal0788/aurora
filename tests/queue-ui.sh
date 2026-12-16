#!/bin/bash
# Drive production with left and right clicks. Read the cards that were
# actually drawn, including the state before and after each order.
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/queue-ui
RUN_NAME="${RUN_NAME:-queue-ui}"
FIELD_SIDE=Americans
export AURORA_QUEUE_TRACE=1
source tests/skirmish.sh
python3 tests/check_queue.py "$SNAPS"
