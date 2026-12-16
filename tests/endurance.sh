#!/bin/bash
# Exercise the host's defeat and score pages. Issue a short opening build
# order and let the AI play out the match, without a simulated end event.
set -euo pipefail
cd "$(dirname "$0")/.."
export AURORA_MATCH_TRACE=1
export FIELD_SIDE="${FIELD_SIDE:-Americans}"
INPUT_STEPS=tests/endurance
RUN_NAME="${RUN_NAME:-endurance-$FIELD_SIDE}"
source tests/skirmish.sh
case $FIELD_SIDE in
    Americans) yard=GACNST ;;
    Russians) yard=NACNST ;;
    YuriCountry) yard=YACNST ;;
esac
grep -F '[test] PASSED' "$log"
grep -q "local 1 defeated 0 .* buildings 3 first $yard" "$log"
grep -m 1 'local 1 defeated 1' "$log"
test -s "$SNAPS/result.bmp"
