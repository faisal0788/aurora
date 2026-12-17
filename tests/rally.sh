#!/bin/bash
# Exercise a real barracks and compare the same order in both framebuffers.
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/rally
RUN_NAME="${RUN_NAME:-rally}"
FIELD_SIDE=Americans
source tests/skirmish.sh
python3 tests/check_rally.py "$SNAPS"
