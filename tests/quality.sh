#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/quality
RUN_NAME="${RUN_NAME:-quality}"
# Pin High to the display size so this also runs on software GL.
export AURORA_NATIVE_AA=1
unset AURORA_QUALITY AURORA_FIELD_WIDTH
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
# Ctrl+F6 must change the shared color/depth/picking target and restore it
# without changing the size of the display.
awk '
    /\[Aurora\] Mesh target/ {
        print
        if (++n == 1) display = $6
        if ($6 != display || $4 != (n == 2 ? "1280x720" : display)) exit 1
    }
    END { if (n != 3 || display == "1280x720") exit 1 }
' "$log"
