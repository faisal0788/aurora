#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/quality
RUN_NAME="${RUN_NAME:-quality}"
# Pin High to the display size so this also runs on software GL.
export AURORA_NATIVE_AA=1 AURORA_HISTORY_TRACE=1
unset AURORA_NO_HISTORY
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
# Both sets of field targets must start cold and alternate once stable.
# An optional shader link failure can otherwise silently disable the effect.
awk '
    /\[Aurora\] Mesh target/ {++state; width=$4; first=1}
    /^\[history\]/ {
        if (state==2 || $2 "x" $3 != width || (first && $4)) exit 1
        if ($4 && !first && $5!=last) good[state]++
        last=$5; first=0
    }
    END {if (!good[1] || !good[3]) exit 1}
' "$log"
if grep -Eq "error=[1-9a-f]|error C[0-9]+|link failed" "$log"; then exit 1; fi
