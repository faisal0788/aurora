#!/bin/bash
# Read back a screenshot before the first model card appears. This exercises
# the transition from the full SDL pack stride to a 240x144 RGBA grid.
set -euo pipefail
cd "$(dirname "$0")/.."
case "${1:-}" in
    --quick|--quick-4k) mode=$1;;
    --4k) python3 build.py --test --4k; mode=--quick-4k;;
    '') python3 build.py --test; mode=--quick;;
    *) exit 2;;
esac
sides=(Americans Russians YuriCountry)
for i in 0 1 2; do
    (
        FIELD_SIDE=${sides[i]}
        INPUT_STEPS=tests/panel
        RUN_NAME="${RUN_NAME:-panel}/$FIELD_SIDE"
        source tests/skirmish.sh "$mode"
        grep -Fq '[test] PASSED' "$log"
        grep -Eq "\[panel\] side $i standby [3-5] offline 1 .*slots 1" "$log"
        if grep -Eq 'error=[1-9a-f]|link failed|invalid actor span' "$log"; then exit 1; fi
        test -s "$SNAPS/start.bmp"
        test -s "$SNAPS/yard0.bmp"
        echo "$FIELD_SIDE deployment, standby radar and first production slot passed"
    )
done
