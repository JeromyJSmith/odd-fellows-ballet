#!/bin/bash
# Double-click to start the live ballet. Close the window to stop it.
cd "$(dirname "$0")/.." || exit 1
bash live/build.sh || { read -rp "The build failed. Press Return to close."; exit 1; }
(sleep 1.5; open "http://localhost:8787/") &
exec node live/server.mjs "$@"
