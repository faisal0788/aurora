#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
prefix=${RUN_NAME:-checkpoint-4}
reuse=--quick
if [[ "${1:-}" == --4k || "${1:-}" == --quick-4k ]]; then reuse=--quick-4k; fi
RUN_NAME="$prefix/library" tests/library.sh "$@"
python3 tests/models.py "work/$prefix/library/log" >"work/$prefix/library/models.md"
diff -u review/MODELS.md "work/$prefix/library/models.md"
RUN_NAME="$prefix/combat" SCENARIO=combat tests/checkpoint-3.sh "$reuse"
python3 tests/scene_pairs.py "work/$prefix/combat" "work/$prefix/pairs"
for pattern in 'MTNK slot 100' 'E1 slot 200' 'AMCV slot 102' 'GACNST slot 300'; do
    grep -m1 -F "[gpu-art] $pattern " "work/$prefix/combat/log"
done
if [[ "$reuse" == --quick-4k ]]; then
    grep -m1 -F '[test] snapshot 3840x2160' "work/$prefix/combat/log"
fi
