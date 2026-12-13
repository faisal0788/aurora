#!/bin/bash
# Render a fixed synthetic coastal layout or a fixed-camera wind and sea study.
set -euo pipefail
src=$(cd "$(dirname "$0")/.." && pwd)
out="$src/outputs"
mkdir -p "$out"
build="$src/work/aurora"
if [[ ! -x "$build/aurora" || -n "$(find "$src" -path "$src/work" -prune -o -path "$src/.git" -prune -o -type f -newer "$build/aurora" -print -quit)" ]]; then
    python3 "$src/build.py"
fi
export SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=opengl
sed -n '/^static GLuint load_shader/,/^#include "effects.inc"/p' "$src/battle.c" | sed '/#include "scene.inc"/d; /#include "effects.inc"/d' > "$build/draw.inc"
gcc -m32 -O2 -I"$src" -I"$build" "$src/studio/coast.c" -lSDL2 -lGL -lpng -lm -o "$build/coast"
if [[ "${1:-}" == movie ]]; then
    "$build/coast" movie | ffmpeg -y -loglevel error -f rawvideo -video_size 1920x1080 -pix_fmt bgra -framerate 30 -i - -vf 'crop=1664:936:0:0' -an -c:v libx264 -crf 17 -preset fast -pix_fmt yuv420p -movflags +faststart "$out/Wind-and-Water.mp4"
else
    "$build/coast" | ffmpeg -y -loglevel error -f rawvideo -video_size 3840x2160 -pix_fmt bgra -i - -vf 'crop=3200:1800:42:46' -frames:v 1 -pix_fmt rgb24 "$out/Coast.png"
fi
