#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
INPUT_STEPS=tests/quality
if [[ ${1:-} == --4k || ${1:-} == --quick-4k ]]; then
    INPUT_STEPS=tests/quality-4k
fi
RUN_NAME="${RUN_NAME:-quality}"
# Pin High to the display size so this also runs on software GL.
export AURORA_NATIVE_AA=1 AURORA_HISTORY_TRACE=1
unset AURORA_NO_HISTORY
unset AURORA_QUALITY AURORA_FIELD_WIDTH
source tests/skirmish.sh
grep -F '[test] PASSED' "$log"
# Exercise High -> Economy -> High, then at 4K also exercise Balanced,
# its round trip through Economy, and the switch back to full resolution.
# Changing a target must invalidate history. Economy must not sample it.
awk -v fourk="$([[ $INPUT_STEPS == tests/quality-4k ]] && echo 1 || echo 0)" '
    BEGIN {
        display = fourk ? "3840x2160" : "1920x1080"
        expected[1]=expected[3]=expected[7]=display
        expected[2]=expected[5]="1280x720"
        expected[4]=expected[6]="2560x1440"
    }
    /\[Aurora\] Mesh target/ {
        print
        width=$4; first=1; ++state
        if ($6 != display || width != expected[state]) exit 1
    }
    /^\[history\]/ {
        if (state==2 || state==5 || $2 "x" $3 != width || (first && $4)) exit 1
        if ($4 && !first && $5!=last) good[state]++
        last=$5; first=0
    }
    END {
        if (state!=(fourk ? 7 : 3)) exit 1
        for(i=1;i<=state;i++) if(i!=2 && i!=5 && !good[i]) exit 1
    }
' "$log"
if grep -Eq "error=[1-9a-f]|error C[0-9]+|link failed" "$log"; then exit 1; fi
