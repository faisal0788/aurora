#!/bin/bash
set -eu
export AURORA_3D=1
exec "$(dirname "$(readlink -f "$0")")/Play Aurora.sh" "$@"
