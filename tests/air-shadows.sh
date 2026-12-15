#!/bin/bash
# Test shadows on the flat deployment area of Breakwater Bay.
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/air-shadows
RUN_NAME="${RUN_NAME:-air-shadows}"
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
