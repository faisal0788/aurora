#!/bin/sh
set -eu
root="${HOME}/.local/opt/aurora-tideline"
verify=0
stage=0
while [ "$#" -gt 0 ]; do
  case "$1" in
    --stage) stage=1 ;;
    --verify) verify=1 ;;
    --prefix) shift;root=$(realpath -m "$1") ;;
    --help) echo "Usage: sh Tideline-Linux-x86_64.run [--verify] [--prefix PATH]"; exit 0 ;;
    *) echo "Unknown option $1" >&2;exit 2 ;;
  esac
  shift
done
test "$(uname -m)" = x86_64 || { echo "Requires Linux x86-64";exit 1; }
file=$(mktemp)
trap 'rm -- "$file"' EXIT
offset=$(awk '/^__TIDELINE_ARCHIVE__$/{print NR+1;exit}' "$0")
tail -n +"$offset" "$0" >"$file"
echo "@SHA@  $file" | sha256sum -c - >/dev/null
tar -tzf "$file" >/dev/null
echo "Tideline archive verified"
if [ "$verify" = 1 ];then exit 0;fi
if [ -e "$root" ] && [ ! -f "$root/.tideline-2" ] && [ -n "$(ls -A "$root")" ];then
 echo "Choose an empty folder. Existing files were left alone." >&2;exit 1
fi
mkdir -p "$root"
tar -xzf "$file" -C "$root" --no-same-owner
# Beta 6 replaced the opening film.
rm -f -- "$root/assets/IronTide.mpg" "$root/assets/IronTide.srt"
touch "$root/.tideline-2"
if [ "$stage" = 1 ]; then exit 0; fi
apps="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
mkdir -p "$apps"
cat >"$apps/aurora-tideline.desktop" <<END
[Desktop Entry]
Type=Application
Name=Aurora Tideline
Exec="$root/AppRun"
Icon=$root/tideline.svg
Terminal=false
Categories=Game;StrategyGame;
END
echo "Installed. Start Aurora Tideline from Applications or run $root/AppRun"
exit 0
__TIDELINE_ARCHIVE__
