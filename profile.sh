#!/bin/bash
# The host writes some files under its working game directory even with a
# separate mod profile. Create an independent, writable first-run snapshot
# of the user's installed game data. Preserve any saves made on later runs.
set -euo pipefail
here=$(dirname "$(readlink -f "$0")")
source_game="${YR_NATIVE:-$HOME/Games/yuri-api-test/native-api}/game"
target="$here/work/aurora-game"
mkdir -p "$here/work"
exec 8>"$here/work/profile.lock"
flock 8
if [[ -f "$target/.initialized" ]]; then
    if [[ ! -f "$target/gamemd.exe" ]]; then
        echo "Missing game executable in $target" >&2
        exit 1
    fi
    if [[ ! -e "$target/aubay.yro" ]]; then cp "$here/maps/aubay.yro" "$target/"; fi
    exit 0
fi
if [[ -e "$target" || ! -f "$source_game/gamemd.exe" ]]; then
    echo "Cannot initialize $target from $source_game" >&2
    exit 1
fi
temp=$(mktemp -d "$here/work/new-profile.XXXXXXXX")
cp -RL --preserve=mode,timestamps --reflink=auto "$source_game/." "$temp/"
if [[ -e "$temp/ALL01UMD.sav" && "$temp/ALL01UMD.sav" -ef "$source_game/ALL01UMD.sav" ]]; then
    echo "Autosave isolation failed" >&2
    exit 1
fi
if [[ ! -e "$temp/aubay.yro" ]]; then cp "$here/maps/aubay.yro" "$temp/"; fi
touch "$temp/.initialized"
mv -T "$temp" "$target"
