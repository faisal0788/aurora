#!/bin/bash
# Capture the seven matched art views with the installed shader and mesh pack.
# Build the playable Linux renderer with python3 build.py before running.
set -euo pipefail
cd "$(dirname "$0")/.."
export SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=opengl AURORA_3D=1
export YR_NATIVE="${YR_NATIVE:-$HOME/Games/yuri-api-test/native-api}"
unset AURORA_QUALITY AURORA_OFF AURORA_VOXELS AURORA_NATIVE_AA AURORA_NO_HISTORY AURORA_TEST_PAN
build="${AURORA_BUILD_ROOT:-$PWD/work}"
out="${1:-$build/art-field}"
width="${2:-3840}"
case "$width" in 1280|1920|2560|3840) ;; *) echo 'Width must be 1280, 1920, 2560 or 3840' >&2; exit 2;; esac
mkdir -p "$out"
python3 - "$build/aurora" "$out" <<'PY'
from pathlib import Path
import os, shlex, subprocess, sys
bundle, out = map(Path, sys.argv[1:])
if not (bundle / 'programs.h').is_file():
    raise SystemExit('Run python3 build.py first')
commands = subprocess.check_output(['ninja', '-t', 'commands', 'ra2'],
    cwd=Path(os.environ['YR_NATIVE'])/'build-linux', text=True)
cc = shlex.split(next(line for line in commands.splitlines() if line.endswith('/win32hle/screen.c')))
subprocess.run([*cc[:cc.index('-MD')], '-I'+str(bundle), '-I.', '-ffunction-sections',
    '-fdata-sections', '-Wl,--gc-sections', 'tests/art-field.c', '-o', out/'art',
    '-lSDL2', '-lGL', '-lpng', '-lm'], check=True)
PY
view(){
    local name=$1
    shift
    "$out/art" "$width" "$@" | ffmpeg -v error -y -f rawvideo -pix_fmt bgra \
        -video_size "${width}x$((width*9/16))" -i - -frames:v 1 "$out/$name.png"
    test -s "$out/$name.png"
}
# Optional fixed renderer benchmark. Same camera and motions at each
# display size. Only capture a single image after the timed batch.
if [[ ${3:-} == --crowd ]];then
    export AURORA_CROWD="${4:-240}" AURORA_QUALITY=high
    case "$AURORA_CROWD" in 240|500|1000) ;; *) echo 'Choose 240, 500 or 1000 units' >&2;exit 2;; esac
    view crowd .98 0 -10 32 100
    exit
fi
unset AURORA_CROWD
if [[ ${3:-} == --distance ]];then
    [[ $width == 1920 ]] || { echo 'The distance test requires width 1920' >&2; exit 2; }
    python3 tests/check_distance.py "$out/art"
    exit
fi
view wide 1.13 0 -9 32
view allied 2.89 -343 -79 30
view soviet 2.77 -12 -78 30
view yuri 2.87 318 -73 30
view grizzly 5.3 -346 85 23
view heavy 5.02 -25 85 23
view psi 5.24 310 85 23
