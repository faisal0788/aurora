#!/bin/bash
# Use a QA build with the matching resolution. Reuse the normal combat
# test's initial orders and run without image readbacks during the sample.
set -euo pipefail
cd "$(dirname "$0")/.."
width=${1:-1920}
case "$width" in 1920|2560|3840);; *)exit 2;;esac
export YR_NATIVE="${YR_NATIVE:-$HOME/Games/yuri-api-test/native-api}"
source tests/data.sh
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=opengl
export AURORA_CHECK=1 AURORA_3D=1 AURORA_FX_TRACE=1 AURORA_ART="$PWD/summit.png" AURORA_QUALITY=high
unset RA2_API_PORT AURORA_OFF AURORA_NATIVE_AA AURORA_FIELD_WIDTH
export SNAPS="$PWD/work/bench-combat-$width"
export STEPS="$SNAPS/steps"
mkdir -p "$SNAPS"
mod=$(mktemp -d "$PWD/work/mods/yr/TimingXXXXXXXX")
trap 'rm -rf -- "$mod"' EXIT
sed -E 's/^ScreenWidth=.*/ScreenWidth=1280/;s/^ScreenHeight=.*/ScreenHeight=720/;s/^Play=.*/Play=no/;s/^GameMode=.*/GameMode=1/;s/^ScenIndex=.*/ScenIndex=0/;s/^Side=.*/Side=Americans/;s/^Color=.*/Color=2/;s/^(Slot0[2-7])=.*/\1=1,-2,-2/' "$YR_NATIVE/game/RA2MD.INI" >"$mod/RA2MD.INI"
python3 - "$width" >"$STEPS" <<'PY'
from pathlib import Path
import sys
scale=int(sys.argv[1])/1920
for row in Path('tests/combat').read_text().splitlines():
    page, delay, cmd = row.split()
    if cmd == 'pickYard':
        break
    if cmd.startswith('!'):
        if cmd=='!base':
            print('ffff 5800 H')
        continue
    if cmd[0] in '*~':
        cmd = cmd[0] + ','.join(str(round(int(v)*scale)) for v in cmd[1:].split(','))
    print(page, delay, cmd)
print("""ffff 220 measure
ffff 50 pickYard
ffff 640 ctrlUp
ffff 10 measured+destruction
ffff 100 !end
ffff 100 #""")
PY
"${AURORA_QA_EXE:-work/qa/check}" --game "$qa_data" --run --mod "${mod##*/}" --hd-voxels --mute --watchdog 100 \
 --waitlog Capture_Mouse@1 --move 555,342@1 >"$SNAPS/log" 2>&1
PYTHONPATH=tests python3 - "$SNAPS" "$width" <<'PY'
from armies import benchmark
from pathlib import Path
import sys
benchmark(Path(sys.argv[1]), int(sys.argv[2]), combat=True)
PY
