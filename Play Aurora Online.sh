#!/usr/bin/env bash
set -euo pipefail
root=$(dirname "$(readlink -f "$0")")
cd "$root"
bin="$root/work/aurora-online"
if [[ ! -x "$bin" ]] || [[ -n "$(find online -type f \( -name '*.go' -o -name go.mod -o -name room.html \) -newer "$bin" -print -quit)" ]]; then
    command -v go >/dev/null || { echo 'Install Go 1.22 or newer to build Aurora Online from source.' >&2; exit 1; }
    mkdir -p work
    (cd online && CGO_ENABLED=0 go build -trimpath -buildvcs=false -ldflags='-s -w' -o "$bin" .)
fi
exec "$bin" play -- "$root/Play Aurora 3D.sh" "$@"
