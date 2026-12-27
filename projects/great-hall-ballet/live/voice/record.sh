#!/bin/bash
# Records the announcer's lines with VoiceStudio, without opening its window. Lines already recorded are kept.
#   live/voice/record.sh VOICE     a saved voice's name or ID (see: voicestudio voices list). Only use a voice you have permission for.
[ -n "$1" ] || { sed -n 2,3p "$0"; exit 1; }
export VOICE="$1"; cd "$(dirname "$0")" || exit 1
one() {
  [ -s "$1.mp3" ] && exit 0
  t=$(mktemp -d) && voicestudio speak --voice "$VOICE" --language English --seed "${SEED:-7}" -o "$t/a.wav" "$2" >/dev/null &&
    ffmpeg -v error -y -i "$t/a.wav" -af "silenceremove=start_periods=1:start_threshold=-45dB,loudnorm=I=-16:TP=-1.5" -ar 44100 -b:a 96k "$t/a.mp3" && mv "$t/a.mp3" "$1.mp3" && echo "$1" || echo "FAILED $1"
  rm -r "$t"
}
export -f one
node -e 'for(const [k,v] of Object.entries(JSON.parse(require("fs").readFileSync("lines.json"))))process.stdout.write(k+"\0"+v+"\0")' | xargs -0 -n 2 -P 3 bash -c 'one "$0" "$1"'
