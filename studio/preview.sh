#!/bin/bash
set -euo pipefail
export SDL_VIDEODRIVER=offscreen
cd "$(dirname "$0")"
home=$(cd .. && pwd)
mkdir -p "$home/outputs"
mkdir -p "$home/work/frames" "$home/work/include/SDL2"
# This host has its SDL2 development headers in the multiarch tree.
cfg=/usr/include/i386-linux-gnu/SDL2/_real_SDL_config.h
if [[ ! -f "$home/work/include/SDL2/_real_SDL_config.h" && -f "$cfg" ]]; then
    ln -s "$cfg" "$home/work/include/SDL2/_real_SDL_config.h"
fi
g++ -std=c++17 -O3 -ffast-math -Wall -I"$home/work/include" -I/usr/include/SDL2 scene.cpp -o "$home/work/scene" -l:libSDL2-2.0.so.0 -l:libGL.so.1
names=('Grizzly' 'Rhino' 'Lasher' 'Apocalypse' 'Allied MCV' 'Soviet MCV' 'Yuri MCV' 'Battle Fortress')
tints=(7cb4ea eb795f b996fc e16f50 7cb4ea eb795f b996fc 7cb4ea)
angle=(-48 -52 -56 -51 -60 -53 -49 -47)
pitch=(21 23 22 23 18 20 19 20)
span=(77 80 74 86 91 94 94 93)
bin="$home/work/scene"
frames=$home/work/frames
if [[ ${1:-} == movie ]];then
    for i in {0..7};do
        fov=(85 90 83 94 103 106 110 104)
        filter="vflip,scale=960:540:flags=lanczos,drawbox=x=33:y=32:width=4:height=20:color=0x${tints[i]}:t=fill,drawtext=fontfile=/usr/share/fonts/truetype/noto/NotoSansDisplay-Bold.ttf:text='${names[i]}':fontsize=24:fontcolor=0xf4f3ed:x=51:y=32"
        "$bin" "$i" 1920 1080 300 "${angle[i]}" 17 "${fov[i]}" |ffmpeg -v error -f rawvideo -s 1920x1080 -pix_fmt rgb24 -framerate 30 -i - -vf "$filter" -an -c:v libx264 -preset veryfast -crf 12 -pix_fmt yuv420p -y "$frames/$i.mp4"
    done
    ins=()
    for i in {0..7};do ins+=(-i "$frames/$i.mp4");done
    ffmpeg -v error "${ins[@]}" -filter_complex '[0][1][2][3]xstack=inputs=4:layout=0_0|960_0|0_540|960_540[a];[4][5][6][7]xstack=inputs=4:layout=0_0|960_0|0_540|960_540[b];[a][b]concat=n=2:v=1:a=0[out]' -map '[out]' -c:v libx264 -crf 16 -preset fast -movflags +faststart -pix_fmt yuv420p -y "$home/outputs/Vehicles.mp4"
else
    for i in {0..7};do
        filter="vflip,scale=1152:720:flags=lanczos,drawbox=x=39:y=38:width=5:height=26:color=0x${tints[i]}:t=fill,drawtext=fontfile=/usr/share/fonts/truetype/noto/NotoSansDisplay-Bold.ttf:text='${names[i]}':fontsize=30:fontcolor=0xf4f3ee:x=59:y=38"
        "$bin" "$i" 2304 1440 1 "${angle[i]}" "${pitch[i]}" "${span[i]}" |ffmpeg -v error -f rawvideo -s 2304x1440 -pix_fmt rgb24 -i - -vf "$filter" -frames:v 1 -y "$frames/$i.png"
    done
    ffmpeg -v error -framerate 1 -i "$frames/%d.png" -vf 'tile=2x4:padding=2:color=0x111517' -frames:v 1 -y "$home/outputs/Vehicles.png"
fi
