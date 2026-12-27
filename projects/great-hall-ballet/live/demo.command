#!/bin/bash
# Double-click for a demo that people elsewhere can join. Video goes through your LiveKit project (free plan is enough),
# the guest page through a temporary Cloudflare address. The show runs on this Mac: keep it on. Close the window to stop everything.
cd "$(dirname "$0")" || exit 1
ENV=${DEMO_ENV:-.env}; PORT=${DEMO_PORT:-8787}; GUEST=${DEMO_GUEST_PORT:-8788}; DATA=${DEMO_DATA:-.}
stop() { echo; echo "$1"; [ -t 0 ] && read -rp "Press Return to close."; exit 1; }
if [ ! -f "$ENV" ]; then
  (umask 077; printf '# From cloud.livekit.io: your project > Settings > API keys. Keep this file private; git ignores it.\nLIVEKIT_URL=\nLIVEKIT_API_KEY=\nLIVEKIT_API_SECRET=\n' > "$ENV"); open -e "$ENV"
  stop "Paste your three LiveKit values into the file that just opened, save it, then start this again."
fi
get() { sed -n "s/^ *\(export \)\{0,1\}$1 *= *//p" "$ENV" | tail -1 | tr -d "\"' \r"; } # read as text, never run as a script
export LIVEKIT_URL="$(get LIVEKIT_URL)" LIVEKIT_API_KEY="$(get LIVEKIT_API_KEY)" LIVEKIT_API_SECRET="$(get LIVEKIT_API_SECRET)"
[ -n "$LIVEKIT_URL" ] && [ -n "$LIVEKIT_API_KEY" ] && [ -n "$LIVEKIT_API_SECRET" ] || stop "One of the three LiveKit values in live/$ENV is still empty."
[ -x bin/live ] || bash build.sh || stop "The build failed."
if [ -z "$DEMO_PRIVATE" ]; then
  command -v cloudflared >/dev/null || stop "cloudflared is missing. Run: brew install cloudflared"
  echo "This gives the guest page a public web address. Only people with the entry code get in."; read -rp "Type yes to go public: " a; [ "$a" = yes ] || stop "Nothing was started."
fi
old=$(cat "$DATA/.show.pid" 2>/dev/null)
if [ -n "$old" ] && ps -p "$old" -o args= | grep -q "server.mjs"; then
  read -rp "A show is already running. Type yes to stop it and start the demo: " a; [ "$a" = yes ] || stop "The other show keeps running."
  kill "$old"; for _ in $(seq 50); do kill -0 "$old" 2>/dev/null || break; sleep .2; done
fi
code=$(LC_ALL=C tr -dc 'ABCDEFGHJKMNPQRSTUVWXYZ23456789' < /dev/urandom | head -c 6); log=$(mktemp); tunnel=
caffeinate -i node server.mjs --port "$PORT" --guest-port "$GUEST" --data "$DATA" --guests --code "$code" --cast men --ai --claude --guest-ai 30 & show=$!
trap 'pkill -TERM -P $show 2>/dev/null; kill $show $tunnel 2>/dev/null; rm -f "$log"' EXIT; trap 'exit 0' INT TERM HUP
for _ in $(seq 100); do kill -0 $show 2>/dev/null || stop "The show did not start. The reason is above."; curl -sf -o /dev/null "http://127.0.0.1:$GUEST/" && break; sleep .3; done
link="http://127.0.0.1:$GUEST"
if [ -z "$DEMO_PRIVATE" ]; then
  cloudflared --config /dev/null tunnel --no-autoupdate --url "http://127.0.0.1:$GUEST" > "$log" 2>&1 & tunnel=$!; link=
  for _ in $(seq 100); do link=$(grep -oE 'https://[a-z0-9-]+\.trycloudflare\.com' "$log" | head -1); [ -n "$link" ] && break; sleep .3; done
  [ -n "$link" ] || { cat "$log"; stop "No public address came back."; }
  printf '%s/#%s' "$link" "$code" | pbcopy; open "http://localhost:$PORT/"
fi
echo; echo "Send this to your guests${DEMO_PRIVATE:+ (private test)}:  $link/#$code"; echo "Entry code: $code. You direct at http://localhost:$PORT/"; echo "Close this window to end the demo."
wait $show
