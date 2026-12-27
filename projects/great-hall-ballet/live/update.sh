#!/bin/bash
# Puts new moves into the running show without stopping it. Builds and tests beside it first; if anything fails, the show is left alone.
#   live/update.sh [DATA_DIR]     DATA_DIR is the show's --data folder, if it has one
set -eu
cd "$(dirname "$0")"; data=${1:-.}
bash build.sh bin/next
LIVE_BIN=bin/next node --test --test-reporter=dot test.mjs
mv bin/next/live.metallib bin/live.metallib; mv bin/next/live bin/live
pid=$(cat "$data/.show.pid" 2>/dev/null || true)
if [ -n "$pid" ] && ps -p "$pid" -o args= | grep -q "server.mjs"; then kill -HUP "$pid"; echo "Sent to the running show."; else echo "Built. No show is running."; fi
