#!/bin/bash
# Renders the finished film with its music: bash make.sh [WIDTH]
set -eu
cd "$(dirname "$0")"
width=${1:-1920}
python3 tools/score.py
../../film render great-hall-ballet --metal --width "$width" --frames 720 --output picture
ffmpeg -v error -y -i out/picture.mp4 -i out/score.wav -filter_complex \
  "[1:a]aecho=0.85:0.55:43|71|113|167:0.28|0.22|0.16|0.11,highshelf=f=6000:g=-3,loudnorm=I=-17:TP=-1.5,aresample=48000[a]" \
  -map 0:v -map "[a]" -c:v copy -c:a aac -b:a 256k -shortest -movflags +faststart out/great-hall-ballet.mp4
rm out/picture.mp4
echo out/great-hall-ballet.mp4
