#!/bin/bash
# Generate an actual save through the game dialogs, then play it three times.
set -euo pipefail
cd "$(dirname "$0")/.."
export YR_NATIVE="${YR_NATIVE:-$HOME/Games/yuri-api-test/native-api}"
source tests/data.sh
export PARITY_RUN="${PARITY_RUN:-skirmish-parity}" AURORA_SKIRMISH_AUDIT=1
if [[ -z "${PARITY_SAVE:-}" ]]; then
    RUN_NAME="$PARITY_RUN/session"
    INPUT_STEPS=tests/skirmish-save
    mkdir -p "work/$RUN_NAME"
    marker=$(mktemp "work/$RUN_NAME/start-XXXXXX")
    source tests/skirmish.sh
    grep -F '[test] PASSED' "$log"
    mapfile -t saves < <(find "$qa_data" -maxdepth 1 -type f -iname 'SAVE*.SAV' -newer "$marker")
    if [[ ${#saves[@]} != 1 ]]; then echo "Cannot identify the new skirmish save" >&2; exit 1; fi
    export PARITY_SAVE="$SNAPS/skirmish.sav"
    mv "${saves[0]}" "$PARITY_SAVE"
elif [[ "${1:-}" != --quick ]]; then
    python3 build.py --test
fi
tests/parity.sh --quick
python3 tests/check_actions.py "work/$PARITY_RUN"
