#!/bin/bash
# Real SDL window on the GPU's offscreen driver, using an isolated profile.
set -euo pipefail
src=$(cd "$(dirname "$0")/.." && pwd)
work="$src/work"
export YR_NATIVE="${YR_NATIVE:-$HOME/Games/yuri-api-test/native-api}"
export SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=opengl SDL_AUDIODRIVER=dummy
export AURORA_TEST_SPLIT=1 AURORA_CHECK=1 STEPS="$src/tests/steps" SNAPS="$work/checks" AURORA_ART="$src/summit.png"
unset RA2_API_PORT
if [[ "${1:-}" == "--4k" ]]; then
    export STEPS="$src/tests/steps-4k"
    python3 "$src/build.py" --test --4k
else
    python3 "$src/build.py" --test
fi
mkdir -p "$SNAPS"
cp "$YR_NATIVE/game/RA2MD.INI" "$work/mods/yr/QA/RA2MD.INI"
sed -i -E 's/^ScreenWidth=[0-9]+/ScreenWidth=1280/; s/^ScreenHeight=[0-9]+/ScreenHeight=720/;s/^Play=[A-Za-z]+/Play=no/' "$work/mods/yr/QA/RA2MD.INI"
cd "$src"
source tests/data.sh
"$work/qa/check" --run --game "${QA_GAME:-$qa_data}" --mute --mod QA --hd-voxels --watchdog 90 \
    --waitlog Capture_Mouse@1 --move 860,510@2 --drag 75,50,1030,640@5 --click 650,390@8 \
    > "$SNAPS/session.log" 2>&1
grep -F '[test] split during actor capture' "$SNAPS/session.log"
if grep -Fq '[test] invalid actor span' "$SNAPS/session.log"; then
    echo "Frame capture failed" >&2
    exit 1
fi
grep -F '[test] PASSED' "$SNAPS/session.log"
grep -F '[Aurora] Battlefield lighting' "$SNAPS/session.log"
grep -E 'models [1-9]' "$SNAPS/session.log" | head -3
grep -F '[Aurora] Mesh target' "$SNAPS/session.log"
grep -m 2 -E 'vehicles [1-9].*people [1-9].*error=0' "$SNAPS/session.log"
if grep -qE 'error=[1-9a-f]' "$SNAPS/session.log"; then
    echo "OpenGL check failed" >&2
    exit 1
fi
awk -f "$src/tests/continuity.awk" "$SNAPS/session.log"
awk -f "$src/tests/subjects.awk" "$SNAPS/session.log"
grep -F '[Aurora] Sun depth atlas 3072x2048 ready' "$SNAPS/session.log"
