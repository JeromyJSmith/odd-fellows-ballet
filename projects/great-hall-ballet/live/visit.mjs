// Claude's guest login: joins the running show like any guest and asks for moves.   node live/visit.mjs "Duncan spins" ["take a bow" ...]
// Without words it only checks that it can get in. Shares the guests' limits.
import { readFileSync } from 'node:fs';
import { Room, RoomEvent, dispose } from '@livekit/rtc-node';
const page = process.env.SHOW || 'http://127.0.0.1:8788', code = readFileSync(process.env.CLAUDE_LOGIN || new URL('./.claude-login', import.meta.url), 'utf8');
const r = await fetch(page + '/join', { method: 'POST', body: JSON.stringify({ code }) }), j = await r.json(); if (!r.ok) { console.error(j.error || 'Refused.'); process.exit(1); }
const room = new Room(), wait = ms => new Promise(f => setTimeout(f, ms));
room.on(RoomEvent.DataReceived, (b, from) => { if (from?.identity !== 'show') return; const m = JSON.parse(new TextDecoder().decode(b)); console.log(m.type, m.text ?? m.ideas?.join(', ') ?? m.clips?.join(', ') ?? m.moves?.join(', ') ?? (m.type === 'house' ? `${m.guests} watching` : '')); });
await room.connect(j.url, j.token, { autoSubscribe: false, dynacast: false }); console.log(`in as ${room.localParticipant.identity}; buttons: ${j.ideas.join(', ') || 'none yet'}`);
for (const text of process.argv.slice(2)) { const a = await fetch(page + '/ask', { method: 'POST', body: JSON.stringify({ seat: j.seat, text }) }); if (!a.ok) console.log((await a.json()).error); await wait(9000); }
await wait(500); await room.disconnect(); await dispose(); process.exit();
