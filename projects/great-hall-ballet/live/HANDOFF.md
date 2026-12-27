# Live ballet for the Ballroom screen

For the agents working on `/Volumes/T7Blue/Odd Fellows`. Nothing in that folder has been changed.

Three dancers perform live and do what people type or say. The show runs as a small server on this Mac. The walkthrough shows its picture on the Ballroom screen and can send it requests.

## Start here

The owner wants two things, in this order:

1. **The screen, through LiveKit.** Ready to build in; the steps are in "Put it on the screen". Both ways below were tried in the real walkthrough without changing its files; `lodge-screen.jpg` shows the LiveKit one.
2. **The dancers on the Ballroom's own stage**, as 3D figures one can walk round. Not started; see "On the real stage".

Work on a second copy of the show, not the running one: `node live/server.mjs --port 8797 --guests --guest-port 8798 --code TEST --cast men --data /some/empty/folder --lodge "/Volumes/T7Blue/Odd Fellows/Odd-Fellows-Club/models/velvet_lodge/web"`, then open `http://localhost:8797/lodge/?room=ballroom&view=Stage`. With `--guests` this bench uses LiveKit; without it, the direct stream. Keep that tab in front: the walkthrough stops drawing in a hidden one.

## Run it

```bash
bash /Volumes/T7Blue/Developer/cpp-3d-styles/projects/great-hall-ballet/live/start.command
```

- `http://localhost:8787/` is the control page. `http://localhost:8787/?wall` is the picture alone, for a projector.
- The server needs macOS on Apple silicon, Xcode's Metal tools and Node. There are no packages to install.

## Put it on the screen

Target: `Odd-Fellows-Club/models/velvet_lodge/web/app.js`. The screen is the material `screen_image`, 8.00 x 3.45 m. The live picture has the same 2.32:1 shape and is already the right way up for the model's UVs.

| | `ballet-livekit.js` | `ballet-screen.js` |
|---|---|---|
| Works for | anybody who can reach the guest address, so phones and, with a LiveKit project, the published site | pages on this Mac only |
| Can do | what a guest can: watch, ask once every 3 seconds, wait in line | everything, at once, including exact moves |
| Needs | `--guests`, the entry code, `livekit-client` | nothing |

Use LiveKit for the walkthrough people visit. The direct one suits a projector or a page only the host opens.

### With LiveKit

1. Copy `live/web/ballet-livekit.js` to `web/`, and `live/node_modules/livekit-client/dist/livekit-client.esm.mjs` to `web/vendor/`.
2. In `app.js`, after the other imports:

```js
import { createBalletRoom } from './ballet-livekit.js';
import * as livekit from './vendor/livekit-client.esm.mjs';
const ballet = createBalletRoom(THREE, livekit, { url: 'http://127.0.0.1:8788', code: visitorsCode, onReply: t => hud.toast(t) });
```

3. Do step 3 below (`m.emissiveMap = ballet.texture`).

Do not write the entry code into a published file. Ask the visitor for it when `ballet.needCode` is true, then call `ballet.enter(code)`. A page on another site must be named when the show starts: `--allow https://that.site`. This needs the `guests.mjs` of 2026-12-27; a show started before then must be restarted once.

`createBalletRoom` has `texture`, `connected`, `say(text)`, `play()`, `pause()`, `enter(code)`, `ideas` (extra button names) and `dispose()`. It has no sound yet: the announcer and the piano's tune are clips the guest page plays itself (`voice.js`).

### Directly

1. Copy `live/web/ballet-screen.js` into `web/`.
2. In `app.js`, after the other imports:

```js
import { createBalletScreen } from './ballet-screen.js';
const ballet = createBalletScreen(THREE, { url: 'http://localhost:8787' });
```

3. For both: in `material()`, after the line that sets `THREE.DoubleSide` for `...|screen/`:

```js
if (name === 'screen_image') jobs.push(Promise.all(jobs).then(() => { m.emissiveMap = ballet.texture; }));
```

Both were tested against `app.js` as of 2026-12-27, added in memory by the bench above. With LiveKit the walkthrough ran at about 70 pictures a second on this Mac.

Still to decide in the walkthrough:

- Keep `projection.jpg` until `ballet.connected` is true. As written, the screen is black when the show is off.
- Call `ballet.pause()` when the visitor leaves the Ballroom and `ballet.play()` when they return. The renderer rests when nobody watches.
- Add a text box that calls `ballet.say(text)`.
- The band stands in front of the screen and hides the dancers' feet. Hide the band while the show is on (the People button hides it with the guests), or raise the picture.
- `build/bundle.py` packs the published copy. Check that it picks up the new file.

## On the real stage

The show already happens on this stage: `src/39/hall.bin` was baked from `models/main_lodge_hall/shell.glb`, and the Ballroom keeps that platform. So positions carry over without fitting. Show coordinates are metres: x to the audience's right, y up, z towards the audience, stage floor at y = 0.457, stage about x -2.8 to 2.8 and z -7.5 to -5.1. In the Ballroom's own space in `app.js` a show point (x, y, z) should be `(z, y, -x)`. That is worked out from the axes, not tried: check it with one marker at the front of the stage.

Suggested way, not built:

1. Compile `show.hpp` to WebAssembly (Emscripten is not installed here). It is plain C++20 and needs no Metal: a test program built with `clang++` alone ran it. `Show::tell(cue)`, `step()` 30 times a second, then `shoot(stage)` fill `stage.verts` and `stage.faces`; skip the first `fixedVerts` and `fixedFaces`, which are the room.
2. Put those into one `THREE.BufferGeometry` per material (`Face::m`), and give each material a look close to `src/39/pigment.hpp`.
3. Send every page the same cues with their frame numbers. The same cues on the same frames always give the same show, so everybody sees the same dance and only cues travel. The renderer reports each one as `C FRAME CUE`; LiveKit's data channel can carry them. A visitor who arrives late replays the history.

Measured in native C++ on this Mac with the three men, the snowman, snow and the piano: 8 ms a picture for movement and shapes, about 220,000 points and 383,000 triangles. WebAssembly will be slower. That is fine to try on a computer and too heavy for phones, so cut the snowflakes, hair and cloth detail there, or leave phones the screen.

The band is on the same platform and must leave it. The screen can then show a close-up of the same show.

## API

| Call | Does |
|---|---|
| `POST /say {"text":"stack three high","from":"Ana"}` | Plain words. Returns `ok`, `cues`, `reply`, `by`. |
| `POST /cue {"cues":[{"verb":"stack","args":{"order":"102"}}]}` | Exact moves, for agents. `order` runs bottom to top. Unknown moves are refused. |
| `GET /moves`, `GET /status` | Move list; who stands where, tower height, milliseconds per picture. |
| `GET /stream` | Packets: 4-byte little-endian length, 1 type byte (`J` JPEG, `S` status, `N` what somebody said), payload. |

Dancers: 0 gold or Duncan, 1 teal or David, 2 violet or Jero. In `cues`, `"together": true` starts a move with the one before it.

## Limits

- It answers only pages on this Mac. `--allow https://site` admits another site. `--host 0.0.0.0` opens it to the local network with no password, so do that only on a network you trust.
- The published GitHub Pages walkthrough cannot reach it for visitors elsewhere. For that use guests with a LiveKit project, below.
- `--ai` sends sentences the built-in director does not understand to Claude, through the `claude` command signed in on this Mac. It uses that account and takes about 6 seconds. Claude gets no tools, and only known moves come back.
- Sound is the announcer and the piano's tune, on the two show pages only. There is no filter on what people write. Requests appear on the control page, so moderate before showing that page in public.

## Guests (LiveKit)

`npm install --prefix live` once, then `node live/server.mjs --guests --cast men`. Guests open `http://127.0.0.1:8788/`, watch, and type or tap a request. Requests wait their turn; the host's page at port 8787 goes first.

- Phones on the same Wi-Fi: `--guests <this Mac's address>`, e.g. `--guests 192.168.1.20`. Guests need the entry code printed at the start (new each time, or set one with `--code WORD`); the printed link includes it. The control page stays on this Mac.
- People elsewhere: double-click `demo.command`. It reads the three LiveKit values from `live/.env` (private, ignored by git; made on the first run), starts the show, and gives the guest page a temporary public `trycloudflare.com` address after a typed yes. The control page is never public. This Mac must stay on. LiveKit's free plan (December 2026): 50 GB and 5,000 minutes a month, about 30 guest-hours at 3.5 Mbit/s. Tested with a separate LiveKit server on this Mac; LiveKit Cloud and the public address were then tested from a browser on this Mac; phones are not tested yet.
- Guests cannot publish or message each other. Their words reach only the host's page. One request per 3 seconds each, 80 guests at most. Blackout and stop are for the host. Guests use Claude only with `--ai --guest-ai 30`: at most 30 calls in any hour, on the host's account, counted from the start of the server. Each idea Claude works out becomes a button on both pages (up to 60, kept in `live/ideas.json`). Claude names the button, so nobody's raw words are shown; pressing it replays the moves without another call.

Claude has its own guest login. Its code is in `live/.claude-login` (readable only by this Mac's user, new at every start, kept out of git). It can do only what a guest can, shares the 30 calls, and is not counted in "watching". `node live/visit.mjs "Duncan spins"` joins with it and asks for something.

With `--claude`, Claude stays in the room (`claude-guest.mjs`). It gets everything people type or say to the show, not the room's own conversation. It answers when somebody says "Claude, …", and otherwise adds something of its own at most every 90 seconds. It rests when no guest has asked for anything in 10 minutes. At most 40 calls an hour on the host's account, apart from the guests' 30.
- The Talk button uses the browser's own speech recognition (Chrome sends the audio to Google) and appears only on https or on this Mac.

## Changing the show while it runs

`live/update.sh` puts new moves in without stopping the show. It builds and tests beside it, then the new renderer replays every cue in the background (about 9 s for each hour played) and takes over at the next picture, even mid-dance. A build or phrase file that fails is refused and the show carries on. This covers `src/`, `live/*.hpp`, `live.mm` and `director.mjs`. Changes to `server.mjs` or `guests.mjs` still need a restart; pages rejoin by themselves. Try those on a second copy first: `--port 8797 --guest-port 8798 --data DIR`.

## Snow and the snowman

`snow` starts snowfall, `thaw` stops it, `snowman` has the three build one (about 25 s; it starts the snow if needed), `melt` removes it. `snow.hpp` draws it and keeps its state: three separate balls (`ball[0..2]`) plus face, nose, buttons, scarf and twigs, so each can be thrown or knocked off on its own. `solid()` says whether dancers must go round it. With partners on stage it stands at the side.

The snowman is also a character: `frosty move=spin|jump|flip|kick|wave|arms|clap|bow|left|right|center|sway|tutu|bare` is his own cue, and `Snow::join` has him do whatever all three dancers do.

## The donkey and the piano

`donkey 1` (one dancer): `donkey.hpp` draws it, `ride()` in `show.hpp` directs it. It uses the hall's own door on the left.

`piano` lowers a piano who plays himself, or has him play again; `hoist` lifts him away. `piano.hpp` borrows the cabinet and slings of style 112 and the limbs and pie-cut eyes of style 433; both sources are in `../recipes`. The tune is original: `voice/record.sh VOICE`, then `python3 voice/music.py`, makes `voice/piano.mp3`. It starts 5 s after the cue at 120 beats a minute, which `Piano::ready` and `beat` must match.

## The announcer

Lines are in `voice/lines.json`. `voice/record.sh VOICE` records them with VoiceStudio in the background, without its window; about 40 seconds each, so they are made beforehand. Only recorded lines are played, never what somebody typed. Both pages have a sound button, off at first; in one room turn it on in one place only. The recordings are of a real person's voice and are kept out of git.

## The men

`men.hpp` holds the second cast: 0 Duncan, 1 David, 2 Jero. "Bring on the guys" / "bring back the ballerinas" sends one cast out by the hall's left-hand door and the other in by it, about 7 seconds (`recast`). Partners come and go the same way (`enlist`). Nothing fades. `stop` lets a walk that has begun finish. David's hair is simulated (`Mane`).

Each lead has a partner of the other cast: "give us each a ballerina", "Jero, dance with your ballerina", "David dips his ballerina", "Jero dances with David", "Jero's ballerina spins", "send away the ballerinas". "Change David to a ballerina" changes one person; if they are a couple, the two trade places. Moves that need the three leads (stack, circle, leaps) send the partners off first.

## Add a move

Moves are in `show.hpp`: `solo()` for one dancer, `perform_()` for all three. Add the name to `director.mjs` (`SOLO` or `GROUP`, and a pattern in `TABLE`), then:

```bash
bash live/build.sh && node --test live/test.mjs
```

The tests put the dancers through 5 minutes of random moves and check for jolts, collisions and feet through the floor.

## 3D dancers on the lodge's stage: what to do next (27 December 2026)

The approach holds. A WebAssembly build of the current `show.hpp` gave the same positions as the Mac build for 18,000 frames and 84 cues (moves of every kind). Three things need attention:

1. **Rebuild `stage_wasm` now, and after every `live/update.sh`.** The present build is from 13:25 on 27 December, before the empty stage. It does not know `exit` or `begin`, so after "Start the show from the beginning" the 3D dancers and the video differ. Build the list of small moves first: `bash live/build.sh --moves`, then `build_stage_wasm.sh`. A page that is already open keeps its old build, so it must reload after an update.
2. **`applyHistory` stops after 18,000 frames (10 minutes).** A visitor who joins later sees the rest played back about 20 times too fast, for minutes. Remove the cap: movement alone takes about 1 second per 18,000 frames. Replay in slices of about 5,000 frames, let the page draw between slices, and show the dancers only when they have caught up.
3. **`history` and `frame` in `/join`, and the `cue` and `sync` messages, need a restart of the show.** `guests.mjs` and `server.mjs` are read only at the start.

Test with a show that has run for more than 10 minutes, and with `exit`, `begin` and `moonwalk`.

**WebMCP.** Both ballet pages now offer `ballet_list_moves`, `ballet_get_stage` and `ballet_perform` (`offerTools` in `web/voice.js`). Checked in Chrome 159 with `--enable-features=WebMCP,WebMCPTesting`. There, `modelContext.executeTool(tool, input)` takes the input itself, e.g. `{ text: 'Everyone spin' }`. `verify_live_stage.mjs` wraps it as `{ inputArguments: '{}' }`, which only works for tools without input: test `lodge_show_say` with a real text.
