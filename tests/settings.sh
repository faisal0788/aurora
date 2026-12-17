#!/bin/bash
# Exercise both options routes with the game's own save/load paths.
set -euo pipefail
cd "$(dirname "$0")/.."
export YR_NATIVE="${YR_NATIVE:-$HOME/Games/yuri-api-test/native-api}"
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=opengl
export AURORA_ART="$PWD/summit.png" AURORA_CHECK=1 AURORA_3D=1
unset RA2_API_PORT
source tests/data.sh
scale=1
case "${1:-}" in
    --4k) scale=2;python3 build.py --test --4k;;
    --quick-4k) scale=2;;
    --quick) ;;
    '') python3 build.py --test;;
    *) exit 2;;
esac
export SNAPS="$PWD/work/settings-$scale"
export STEPS="$SNAPS/steps"
profile="$PWD/work/mods/yr/SettingsQA"
mkdir -p "$SNAPS" "$profile"
# Keep the temporary shortcut and game options out of every player's profile.
rm -f "$profile/KeyboardMD.ini"
sed -E '
    s/^ScreenWidth=.*/ScreenWidth=1280/
    s/^ScreenHeight=.*/ScreenHeight=720/
    s/^Play=.*/Play=no/
    s/^GameMode=.*/GameMode=1/
    s/^ScenIndex=.*/ScenIndex=0/
    s/^(Slot0[2-7])=.*/\1=1,-2,-2/
    s/^ShowHidden=.*/ShowHidden=no/
    s/^ToolTips=.*/ToolTips=yes/
    s/^DetailLevel=.*/DetailLevel=2/
    s/^IsScoreShuffle=.*/IsScoreShuffle=no/
    s/^AllowHiResModes=.*/AllowHiResModes=yes/
' "$YR_NATIVE/game/RA2MD.INI" >"$profile/RA2MD.INI"
python3 - "$scale" >"$STEPS" <<'PY'
from pathlib import Path
import re, sys
scale = int(sys.argv[1])
def point(m):
    return f'{int(m[1])*scale},{int(m[2])*scale}'
print(re.sub(r'(\d+),(\d+)', point, Path('tests/settings').read_text()),end='')
PY
work/qa/check --game "$qa_data" --run --mod SettingsQA --hd-voxels --mute --watchdog 185 \
    --waitlog Capture_Mouse@1 --move 555,342@1 >"$SNAPS/log" 2>&1
python3 tests/check_settings.py "$SNAPS" "$profile" "$scale"
