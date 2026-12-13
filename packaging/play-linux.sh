#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")"
export AURORA_ART="$PWD/app/summit.png" AURORA_3D=1 SDL_RENDER_DRIVER=opengl
exec "$PWD/work/aurora/aurora" --run --game "$PWD/runtime/host/game" --mod Aurora "$@" >>logs/play.log 2>&1
