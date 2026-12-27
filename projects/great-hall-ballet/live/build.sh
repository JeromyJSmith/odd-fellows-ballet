#!/bin/bash
# Builds the live renderer into live/bin, or live/DIR:  build.sh [DIR].   build.sh --moves [DIR] builds only the movement, for tests
set -eu
cd "$(dirname "$0")"
for m in moves/*/move.hpp; do echo "#include \"${m#moves/}\""; done > moves/all.hpp.new; cmp -s moves/all.hpp.new moves/all.hpp && rm moves/all.hpp.new || mv moves/all.hpp.new moves/all.hpp
if [ "${1:-}" = --moves ]; then # movement only, no picture: works on Linux and without hall.bin
  out=${2:-bin/moves}; mkdir -p "$out"; "${CXX:-clang++}" -std=c++20 -O3 -ffast-math -Wall -Wextra -Wno-unused-parameter rehearse.cpp -o "$out/live"; exit
fi
out=${1:-bin}; mkdir -p "$out" bin/scratch
export TMPDIR="$PWD/bin/scratch"
[ -f ../src/39/hall.bin ] || { echo "Missing src/39/hall.bin. Run tools/bake_hall.py first (see README.md)." >&2; exit 1; }
xcrun metal -std=metal3.1 -O3 -Wno-unused-variable -Wno-unused-function ../src/39/metal/stage.metal -o "$out/live.metallib"
clang++ -std=c++20 -O3 -ffast-math -fobjc-arc -Wall -Wextra -Wno-unused-parameter live.mm -framework Metal -framework Foundation -framework ImageIO -framework CoreGraphics -o "$out/live"
ln -sf "$(cd ../src/39 && pwd)/hall.bin" "$out/hall.bin"
