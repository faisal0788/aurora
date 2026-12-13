#!/bin/bash
# Compare the same campaign and input script in both presentation modes.
set -euo pipefail
cd "$(dirname "$0")/.."
export YR_NATIVE="${YR_NATIVE:-$HOME/Games/yuri-api-test/native-api}"
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=opengl
export AURORA_ART="$PWD/summit.png" AURORA_3D=1 AURORA_CHECK=1
unset STEPS RA2_API_PORT
source tests/data.sh
save="${PARITY_SAVE:-$YR_NATIVE/game/ALL01UMD.sav}"
cp "$save" "$qa_data/ALL01UMD.sav"
sha256sum "$qa_data/ALL01UMD.sav"
dir="$PWD/work/${PARITY_RUN:-parity}"
mkdir -p "$dir"
if [[ "${1:-}" != --quick ]]; then python3 build.py --test; fi
python3 tests/test_state.py
for mode in off on control; do
    unset AURORA_OFF
    if [[ $mode != on ]]; then export AURORA_OFF=1; fi
    export AURORA_AUDIT="$dir/$mode.txt"
    sed -E 's/^ScreenWidth=[0-9]+/ScreenWidth=1280/; s/^ScreenHeight=[0-9]+/ScreenHeight=720/;s/^Play=[A-Za-z]+/Play=no/' "$YR_NATIVE/game/RA2MD.INI" >work/mods/yr/QA/RA2MD.INI
    work/qa/check --game "$qa_data" --run --mod QA --hd-voxels --mute --watchdog 78 \
        --press 0xE2:1667@1 --press 0x100:1673@2 --select 0xB7:1317=0@3 --press 0xB7:1039@4 \
        --waitlog Capture_Mouse@5 --move 555,342@6 >"$dir/$mode.log" 2>&1
    grep -F '[audit] frame 240 ' "$dir/$mode.log"
    grep -q '^Frame 240 ' "$AURORA_AUDIT"
done
grep -q 'frame 240 renderer 0' "$dir/off.log"
grep -q 'frame 240 renderer 1' "$dir/on.log"
grep -qm1 -E '^\[land\].*triangles [1-9]' "$dir/on.log"
grep -q 'frame 240 renderer 0' "$dir/control.log"
sha256sum "$dir"/{off,on,control}.txt
python3 tests/state_diff.py "$dir"
