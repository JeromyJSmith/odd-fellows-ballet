#!/bin/bash
# A contact sheet of a script, to look at a move. Needs a Mac, ffmpeg and a build in bin/next (bash build.sh bin/next).
#   bash sheet.sh OUT.png FRAMES EVERY COLUMNS "0 cast 012 set=men" "1 improv 0 on=0" "15 moonwalk 012"
set -eu
O=$(cd "$(dirname "$1")" && pwd)/$(basename "$1"); N=$2; E=$3; C=$4; shift 4
cues=$(mktemp); trap 'rm -f "$cues"' EXIT; printf '%s\n' "$@" > "$cues"; cd "$(dirname "$0")/bin/next"
EVERY=$E ./live 812 350 --script "$cues" "$N" | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 812x350 -i - -vf "crop=600:350,tile=${C}x$(( (N + E - 1) / E / C + 1 ))" -frames:v 1 "$O"
