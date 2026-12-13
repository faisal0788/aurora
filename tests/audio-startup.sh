#!/bin/bash
# Match i386 SDL, audio format, and the executable's per-thread allocation.
set -euo pipefail
cd "$(dirname "$0")/.."
size=$(readelf -lW "${1:-work/aurora/aurora}" | awk '$1=="TLS" {print $6}')
[[ "$size" =~ ^0x[[:xdigit:]]+$ ]]
cc -m32 -Wall -Wextra -I/usr/include/SDL2 -DTEST_TLS="$size" tests/audio-startup.c -pthread -lSDL2 -o work/audio-startup
SDL_AUDIODRIVER=pulseaudio timeout -k 1 5 work/audio-startup
