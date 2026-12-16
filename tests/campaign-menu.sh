#!/bin/bash
# Follow the actual campaign route, change difficulty and back out at 1080p.
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/campaign-menu
RUN_NAME="${RUN_NAME:-campaign-menu}"
source tests/skirmish.sh
python3 tests/check_campaign_menu.py "$SNAPS"
