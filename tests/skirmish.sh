# Shared offscreen driver. Source from the repository root after setting
# INPUT_STEPS and RUN_NAME. Keep every run in the disposable QA profile.
export YR_NATIVE="${YR_NATIVE:-$HOME/Games/yuri-api-test/native-api}"
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER="${AURORA_TEST_AUDIO:-dummy}" SDL_RENDER_DRIVER=opengl
export SNAPS="$PWD/work/${RUN_NAME:?Choose a capture folder in work/}" AURORA_ART="$PWD/summit.png"
export STEPS="$SNAPS/steps" AURORA_CHECK=1 AURORA_3D=1
unset RA2_API_PORT
source tests/data.sh
# Camera tests may use generated steps for a cancellation check.
map_case=${CAMERA_CASE:-$INPUT_STEPS}
if [[ "$INPUT_STEPS" == tests/air-shadows || "$INPUT_STEPS" == tests/coast || "$INPUT_STEPS" == tests/map-ui || "$INPUT_STEPS" == tests/flank || "$map_case" == tests/direct || "$map_case" == tests/precision || "$INPUT_STEPS" == tests/dispatch ]]; then
    if [[ ! -e "$qa_data/aubay.yro" ]]; then cp maps/aubay.yro "$qa_data/"; fi
    cmp maps/aubay.yro "$qa_data/aubay.yro"
fi
mkdir -p "$SNAPS"
if [[ "${1:-}" == --4k || "${1:-}" == --quick-4k ]]; then
    sed 's/1527,547/3054,1094/g;s/1570,624/3140,1248/g;s/1570,395/3140,790/g;s/1527,474/3054,948/;s/743,432/1486,864/g;s/830,485/1660,970/g;s/803,481/1606,962/g;s/1854,267/3708,534/g;s/1748,369/3496,738/g;s/1838,369/3676,738/g;s/1748,445/3496,890/g;s/1810,311/3620,622/g' "$INPUT_STEPS" >"$STEPS"
    if [[ "${1:-}" == --4k ]]; then python3 build.py --test --4k; fi
else
    cp "$INPUT_STEPS" "$STEPS"
    if [[ "${1:-}" != --quick ]]; then python3 build.py --test; fi
fi
mkdir -p work/mods/yr/OverlayQA
cfg=work/mods/yr/OverlayQA/RA2MD.INI
sed -E 's/^ScreenWidth=[0-9]+/ScreenWidth=1280/; s/^ScreenHeight=[0-9]+/ScreenHeight=720/;s/^Play=[A-Za-z]+/Play=no/' "$YR_NATIVE/game/RA2MD.INI" >"$cfg"
# Keep this interaction test on the first ordinary skirmish map with one AI.
sed -i -E 's/^GameMode=[0-9]+/GameMode=1/; s/^ScenIndex=[0-9]+/ScenIndex=0/; s/^(Slot0[2-7])=.*/\1=1,-2,-2/' "$cfg"
watchdog=108
if [[ "$INPUT_STEPS" == tests/air-shadows || "$INPUT_STEPS" == tests/coast || "$INPUT_STEPS" == tests/map-ui || "$INPUT_STEPS" == tests/flank || "$map_case" == tests/direct || "$map_case" == tests/precision || "$INPUT_STEPS" == tests/dispatch || "$INPUT_STEPS" == tests/field-ui || "$INPUT_STEPS" == tests/endurance || "$INPUT_STEPS" == tests/panel || "$INPUT_STEPS" == tests/queue-ui || "$INPUT_STEPS" == tests/rally ]]; then
    # Standardize both miners independently of the user's last faction.
    case "${FIELD_SIDE:-Americans}" in
        Russians) sed -i -E 's/^Side=.+/Side=Russians/;s/^Color=[0-9]+/Color=1/' "$cfg";;
        Americans) sed -i -E 's/^Side=.+/Side=Americans/;s/^Color=[0-9]+/Color=2/' "$cfg";;
        YuriCountry) sed -i -E 's/^Side=.+/Side=YuriCountry/;s/^Color=[0-9]+/Color=7/' "$cfg";;
        *) return 2;;
    esac
    watchdog=135
    # Two construction queues and a complete mining cycle can each span
    # many wall-clock seconds on a busy test runner.
    if [[ "$INPUT_STEPS" == tests/field-ui ]]; then watchdog=295; fi
    if [[ "$INPUT_STEPS" == tests/dispatch ]]; then watchdog=175; fi
    if [[ "$INPUT_STEPS" == tests/endurance ]]; then
        watchdog=1050
        sed -i -E 's/^GameSpeed=.*/GameSpeed=0/;s/^Slot01=.*/Slot01=4,-2,-2/;s/^ShortGame=.*/ShortGame=yes/' "$cfg"
    fi
fi
log="$SNAPS/log"
work/qa/check --game "$qa_data" --run --mod OverlayQA --hd-voxels --mute --watchdog "$watchdog" \
  --waitlog Capture_Mouse@1 --move 555,342@1 >"$log" 2>&1
