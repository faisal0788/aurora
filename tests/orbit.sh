#!/bin/bash
# Live renderer integration check. The in-game match starts with its usual fog.
set -euo pipefail
src=$(cd "$(dirname "$0")/.." && pwd)
work="$src/work"
export YR_NATIVE="${YR_NATIVE:-$HOME/Games/yuri-api-test/native-api}"
export SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=opengl SDL_AUDIODRIVER=dummy
export AURORA_3D=1 AURORA_CHECK=1 SNAPS="$work/orbit-checks" AURORA_ART="$src/summit.png"
export STEPS="$src/tests/orbit"
unset RA2_API_PORT
mkdir -p "$SNAPS"
if [[ "${1:-}" == --4k ]]; then
    sed 's/1527,474/3054,948/' "$STEPS" >"$SNAPS/orbit-4k"
    export STEPS="$SNAPS/orbit-4k"
    python3 "$src/build.py" --test --4k
else
    python3 "$src/build.py" --test
fi
cfg="$work/mods/yr/QA/RA2MD.INI"
sed -E 's/^ScreenWidth=[0-9]+/ScreenWidth=1280/; s/^ScreenHeight=[0-9]+/ScreenHeight=720/;s/^Play=[A-Za-z]+/Play=no/' "$YR_NATIVE/game/RA2MD.INI" >"$cfg"
log="$SNAPS/session.log"
cd "$src"
source tests/data.sh
"$work/qa/check" --run --game "${QA_GAME:-$qa_data}" --mute --mod QA --hd-voxels --watchdog 90 \
    --waitlog Capture_Mouse@1 --move 1021,580@3 >"$log" 2>&1
grep -F '[test] PASSED' "$log"
grep -m 1 -E '^\[land\].*triangles [1-9]' "$log"
grep -m 1 -E '^\[GPU\].*vehicles [1-9].*error=0' "$log"
if grep -qE 'error=[1-9a-f]|invalid actor span|link failed' "$log"; then exit 1; fi
awk '
/^\[orbit-click\]/ {
    if(!clicks)unit=$2
    if(unit!=$2)unexpected=1
    clicks++
}
/^\[tracking\]/ && $2==unit {
    if(!found){x=$3;y=$4;found=1}
    if(($3-x)^2+($4-y)^2>100)moved=1
}
END {
    print "Rendered vehicle selected, tracked and moved:", (moved && clicks==2 && !unexpected)?"yes":"no"
    if(!moved||clicks!=2||unexpected)exit 1
}' "$log"
