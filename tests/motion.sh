#!/bin/bash
# Run after python3 build.py --test, or use a current playable shader bundle.
set -euo pipefail
cd "$(dirname "$0")/.."
build="${AURORA_BUILD_ROOT:-$PWD/work}"
bin="$build/motion-test"
mkdir -p "$bin"
for test in motion infantry-pose animal-pose meters; do
    cc -std=c11 -O2 -Wall -Wextra -Werror "tests/$test.c" -lm -o "$bin/$test"
    "$bin/$test"
done
python3 tests/yard-clearance.py
python3 tests/apocalypse.py
python3 tests/fittings.py "$build/${1:-qa}/fleet.dat"
export YR_NATIVE="${YR_NATIVE:-$HOME/Games/yuri-api-test/native-api}"
export SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=opengl AURORA_NATIVE_AA=1 AURORA_3D=1
unset AURORA_NO_HISTORY AURORA_NO_INSTANCING AURORA_QUALITY
python3 - "$build/${1:-qa}" "$bin" <<'PY'
from pathlib import Path
import os,shlex,subprocess,sys
build,bin=map(Path,sys.argv[1:])
if not (build/'programs.h').exists():
    raise SystemExit('Build Aurora first. See tests/motion.sh.')
lines=subprocess.check_output(['ninja','-t','commands','ra2'],cwd=Path(os.environ['YR_NATIVE'])/'build-linux',text=True)
cc=shlex.split(next(line for line in lines.splitlines() if line.endswith('/win32hle/screen.c')))
cc=cc[:cc.index('-MD')]
subprocess.run([*cc,'-I'+str(build),'-I.','-ffunction-sections','-fdata-sections','-Wl,--gc-sections',
                'tests/motion-field.c','-o',bin/'field','-lSDL2','-lGL','-lpng','-lm'],check=True)
PY
"$bin/field"
