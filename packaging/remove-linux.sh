#!/usr/bin/env bash
set -euo pipefail
root=$(dirname "$(readlink -f "$0")")
[[ "$root" != / && -f "$root/.aurora-install" ]] || exit 1
link="$HOME/.local/share/applications/aurora-preview.desktop"
if [[ -f "$link" ]] && grep -Fq "Exec=\"$root/Play Aurora\"" "$link"; then rm -f "$link"; fi
link="$HOME/.local/share/applications/aurora-online.desktop"
if [[ -f "$link" ]] && grep -Fq -e "Exec=\"$root/Aurora Online\"" -e "Exec=\"$root/Play Aurora\" --online" "$link"; then rm -f "$link"; fi
cd "$root"
rm -rf -- app env cache runtime/pcrecomp runtime/host/build-linux runtime/host/work runtime/host/src work/aurora work/mesh-edits
rm -f -- 'Aurora Online' 'Play Aurora' 'Uninstall Aurora' work/mesh-compiler work/tiles.dat
echo "Settings, saved games and the private game copy remain in $root."
