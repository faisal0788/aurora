#!/bin/bash
set -euo pipefail
here=$(dirname "$(readlink -f "$0")")
export YR_NATIVE="${YR_NATIVE:-$HOME/Games/yuri-api-test/native-api}"
export AURORA_ART="$here/summit.png"
bin="$here/work/aurora/aurora"
edits="$here/work/mesh-edits"
dirty=
if [[ -x "$bin" && -d "$edits" ]]; then
    dirty=$(find "$edits" -maxdepth 1 \( -type d -o -name '*.aumesh' \) -newer "$bin" -print -quit)
fi
if [[ ! -x "$bin" || -n "$dirty" ]] || [[ -n "$(find "$here" \( -name .git -o -name work -o -name outputs -o -name review -o -name captures \) -prune -o -type f -newer "$bin" -print -quit)" ]]; then
    python3 "$here/build.py"
fi
for flag in "$@"; do
    if [[ "$flag" == --game ]]; then exec "$bin" --run --mod Aurora "$@"; fi
done
"$here/profile.sh"
exec "$bin" --run --game "$here/work/aurora-game" --mod Aurora "$@"
