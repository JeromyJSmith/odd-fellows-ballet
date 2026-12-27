#!/bin/bash
# Builds render-metal and its shaders. The reference renderer is still build.sh.
set -eu
mkdir -p scratch
export TMPDIR="$PWD/scratch"
xcrun metal -std=metal3.1 -O3 -Wall -Wno-unused-variable -Wno-unused-function metal/stage.metal -o scratch/stage.metallib
clang++ -std=c++20 -O3 -ffast-math -fobjc-arc -Wall -Wextra -Wno-unused-parameter metal/main.mm -framework Metal -framework Foundation -o scratch/render-metal
mv scratch/stage.metallib render-metal.metallib
mv scratch/render-metal render-metal
