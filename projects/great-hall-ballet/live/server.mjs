#!/usr/bin/env node
// Runs the live renderer and shares it on the local network address you choose. No packages needed.
//   node live/server.mjs [--guests [IP]] [--code WORD] [--cast men|ballerinas] [--port 8787] [--host 127.0.0.1] [--size 1624x700] [--ai] [--guest-ai 30] [--claude] [--guest-port 8788] [--data DIR] [--allow https://site] [--lodge DIR]
import http from 'node:http';
import { spawn } from 'node:child_process';
import { readFile, realpath, rename, rm, writeFile } from 'node:fs/promises';
import { randomBytes } from 'node:crypto';
import { existsSync } from 'node:fs';
import { dirname, extname, join, sep } from 'node:path';
import { fileURLToPath } from 'node:url';
let { MOVES, askClaude, clean, direct, lines } = await import('./director.mjs');

const here = dirname(fileURLToPath(import.meta.url)), opt = { port: '8787', host: '127.0.0.1', size: '1624x700', allow: [] };
for (let a = process.argv.slice(2); a.length;) {
  const k = a.shift().replace(/^--/, '');
  if (k === 'ai') opt.ai = true; else if (k === 'claude') opt.claude = true; else if (k === 'guests') opt.guests = a[0] && !a[0].startsWith('--') ? a.shift() : '127.0.0.1'; else if (k === 'allow') opt.allow.push(a.shift()); else if (['port', 'host', 'size', 'lodge', 'cast', 'code', 'guest-ai', 'guest-port', 'data'].includes(k)) opt[k] = a.shift();
  else { console.error(`Unknown option --${k}`); process.exit(2); }
}
opt.data ??= here; // buttons, Claude's login and the process number live here
const [W, H] = opt.size.split('x').map(Number), bin = join(here, 'bin/live');
if (!existsSync(bin)) { console.error('Build it first: bash live/build.sh'); process.exit(1); }

// ---- renderer ----
const viewers = new Set(); let hall = null, guestsHere = false, show, state = {}, lastPicture = null, closing = false, quickDeaths = 0;
let history = [], held = null, swapping = false; // every cue with its frame: the same cues always give the same show
function launch(args, take, gone) {
  const p = spawn(bin, [String(W), String(H), ...args], { cwd: join(here, 'bin'), stdio: ['pipe', 'pipe', 'inherit'] });
  let parts = [], have = 0, need = 5; p.stdin.on('error', () => { });
  p.stdout.on('data', d => {
    parts.push(d); have += d.length;
    while (have >= need) {
      const b = parts.length > 1 ? Buffer.concat(parts) : parts[0], n = 5 + b.readUInt32LE(0);
      if (b.length < n) { parts = [b]; need = n; return; }
      parts = [b.subarray(n)]; have = b.length - n; need = 5; take(b.subarray(0, n), p);
    }
  });
  p.on('exit', code => gone(code, p)); return p;
}
let born = 0;
function died(code, p) {
  if (closing || p !== show) return; quickDeaths = Date.now() - born < 5000 ? quickDeaths + 1 : 0;
  if (quickDeaths > 3) { console.error('The renderer keeps stopping. Giving up.'); process.exit(1); }
  console.error(`Renderer stopped (${code}); starting it again.`); start();
}
function start() {
  born = Date.now(); history = []; held = null; show = launch([], packet, died);
  if (opt.cast) tell([clean({ verb: 'cast', args: { set: opt.cast } })]);
  tell([clean({ verb: 'exit' })]); // the stage is empty until somebody asks for the dancers
  audience();
}
const pass = l => held ? held.push(l) : show.stdin.write(l + '\n');
/** Puts a newly built renderer on stage: it replays the show's cues in the background, then takes over at the next picture. */
async function swap() {
  let tellMe, next; const reply = ms => new Promise((ok, no) => { const t = setTimeout(() => no(new Error('too slow')), ms); tellMe = (e, v) => { clearTimeout(t); e ? no(e) : ok(v); }; });
  const old = show, seen = history.length; let ready = reply(120000);
  next = launch(['--resume'], (b, p) => { if (p === show) packet(b, p); else if (b[4] === 82) tellMe(null); }, (code, p) => { if (p === show) died(code, p); else tellMe(new Error(`the new renderer stopped (${code})`)); });
  try { next.stdin.write(history.slice(0, seen).map(c => `C ${c}\n`).join('') + `S ${state.frame ?? 0}\n`); await ready; if (old !== show) throw new Error('the old renderer restarted meanwhile'); }
  catch (e) { next.kill(); throw e; }
  const at = await new Promise(ok => { held = []; halted = ok; old.stdin.write('halt\n'); }); // the old one draws no more pictures
  const wait = held; held = null; born = Date.now(); show = next;
  next.stdin.write(history.slice(seen).map(c => `C ${c}\n`).join('') + `S ${at}\nG\n`); audience(); for (const l of wait) pass(l);
}
let halted = null;
/** After an update: new words and moves come in while the show runs. If anything is wrong with them, the running show carries on as it is. */
async function refresh() {
  if (swapping) return; swapping = true;
  try { const d = await import(`./director.mjs?v=${Date.now()}`); await swap(); ({ MOVES, askClaude, clean, direct, lines } = d); resident?.kill(); console.log('Updated without stopping the show.'); }
  catch (e) { console.error(`Update not used: ${e.message}`); } finally { swapping = false; }
}
function audience() { // draw only what somebody is looking at
  if (held) return; show.stdin.write(`jpeg ${viewers.size ? 'on' : 'off'}\nraw ${guestsHere ? 'on' : 'off'}\n${viewers.size || guestsHere ? 'play' : 'pause'}\n`);
}
function packet(b, p) {
  if (p !== show) return; if (b[4] === 67) { history.push(String(b.subarray(5))); return; } if (b[4] === 72) { halted?.(+b.subarray(5)); return; }
  if (b[4] === 89) { hall?.frame(b.subarray(5)); return; }
  if (b[4] === 83) { try { const was = state.now; state = JSON.parse(b.subarray(5)); if (state.now !== was) began(state); } catch { } } else lastPicture = b;
  for (const v of viewers) if (v.writableLength < 1.5e6) v.write(b); // a slow viewer skips pictures instead of falling behind
}
const tell = cues => { for (const l of lines(cues)) pass(l); for (const c of cues) if (c.verb === 'stop') asked = []; else if (MOVES.stage.includes(c.verb)) announce(c); else asked = [...asked, c].slice(-24); };

// ---- the announcer: only lines recorded beforehand (voice/lines.json), never anybody's own words ----
const NAMES = ['duncan', 'david', 'jero']; let asked = [], spoke = 0;
function began(s) { // a move starts on stage: say its line, if somebody asked for it
  if (s.improvising) return; const verb = String(s.now).split(' + ')[0], i = asked.findIndex(c => c.verb === verb); if (i < 0) return;
  const c = asked[i]; asked.splice(0, i + 1); announce(c);
}
function announce({ verb, who, args }) {
  let line = verb === 'cast' ? (args.set === 'men' ? 'men' : 'ballerina') : verb === 'light' ? (args.color === 'disco' ? 'disco' : null) : verb === 'tutu' && +args.on === 0 ? null : verb;
  if ((verb === 'stack' && +args.n === 2) || (verb === 'bow' && state.cast !== 'men')) line = null;
  const first = !MOVES.solo.includes(verb) || state.cast === 'ballerinas' ? [] : args.part === 'ballerina' ? ['ballerinas'] : who.length === 1 ? [NAMES[who[0]]] : who.length === 3 && verb !== 'bow' ? ['everyone'] : [];
  const clips = [...first, line].filter(n => n && existsSync(join(here, 'voice', n + '.mp3'))); if (!clips.length || Date.now() - spoke < 2000) return;
  spoke = Date.now(); note({ voice: clips }); hall?.speak(clips);
}
function note(o) { if (o.text && !o.thinking && o.from !== 'claude') hall?.heard({ from: o.from === 'guest' ? 'guest' : 'host', text: o.text, did: o.reply === 'asked Claude' ? 'waiting for you' : (o.cues ?? []).join(', ') || 'nothing yet' }); const j = Buffer.from(JSON.stringify(o)), h = Buffer.alloc(5); h.writeUInt32LE(j.length); h[4] = 78; const b = Buffer.concat([h, j]); for (const v of viewers) v.write(b); }

// ---- what people say ----
// Guests may use the host's Claude account only with --ai --guest-ai N, and then at most N times in any hour.
let thinking = 0, guestCalls = [];
const guestMay = () => { const now = Date.now(); guestCalls = guestCalls.filter(t => now - t < 3600000); return guestCalls.length < (Math.floor(+opt['guest-ai']) || 0); };
// Ideas Claude worked out become buttons for everybody. Pressing one replays its moves and does not ask Claude again.
const ideas = new Map(), known = new Map(), key = t => t.toLowerCase().replace(/[^\p{L}\p{N}]+/gu, ' ').trim();
const shelf = join(opt.data, 'ideas.json'); let saving = Promise.resolve();
if (existsSync(shelf)) try { for (const [t, c] of Object.entries(JSON.parse(await readFile(shelf, 'utf8')))) { const cues = c.map(clean).filter(Boolean); if (cues.length) { ideas.set(t, cues); known.set(key(t), cues); } } } catch (e) { console.error(`${shelf} is damaged, so it was set aside: ${e.message}`); await rename(shelf, `${shelf}.damaged-${Date.now()}`); }
function keep(text, button, cues) {
  cues = cues.filter(c => !['stop', 'blackout', 'improv', 'sleep', 'normal'].includes(c.verb)); if (!cues.some(c => c.verb !== 'shrug')) return;
  known.set(key(text), cues); if (known.size > 200) known.delete(known.keys().next().value);
  if (!button || ideas.has(button) || direct(button, state).cues.length && Object.values(MOVES).flat().includes(key(button))) return;
  ideas.set(button, cues); known.set(key(button), cues); if (ideas.size > 60) ideas.delete(ideas.keys().next().value);
  saving = saving.then(async () => { await writeFile(shelf + '.new', JSON.stringify(Object.fromEntries(ideas), null, 1)); await rename(shelf + '.new', shelf); }).catch(e => console.error(`Buttons not saved: ${e.message}`));
  note({ ideas: [...ideas.keys()] }); hall?.ideas();
}
let resident = null;
function stay() { // Claude's place in the room; it comes back if it drops out
  resident = spawn(process.execPath, [join(here, 'claude-guest.mjs'), `http://127.0.0.1:${opt.port}`, hall.address], { env: { ...process.env, CLAUDE_LOGIN: join(opt.data, '.claude-login') }, stdio: ['ignore', 'inherit', 'inherit'] });
  resident.on('exit', () => { if (!closing) setTimeout(() => { if (!closing) stay(); }, 1500); });
}
async function understand(text, from, wait) {
  const again = known.get(key(text)); if (again) return { cues: again.map(c => structuredClone(c)), reply: '', by: 'idea' };
  let { cues } = direct(text, state), reply = '', by = 'director'; const capped = from === 'guest' || from === 'claude';
  if (!cues.length && opt.ai && thinking < 2 && (!capped || guestMay())) {
    if (capped) { guestCalls.push(Date.now()); wait?.(); }
    thinking++; note({ text, from, thinking: true });
    try { let button; ({ cues, reply, button } = await askClaude(text)); by = 'claude'; keep(text, button, cues); } catch (e) { console.error(e.message); } finally { thinking--; }
  }
  return { cues, reply, by };
}
async function say(text, from) {
  if (opt.claude && /\bclaude\b/i.test(text) && resident?.exitCode === null) { const out = { ok: true, text, from, cues: [], reply: 'asked Claude', by: 'claude' }; note(out); return out; }
  let { cues, reply, by } = await understand(text, from); const understood = cues.length > 0;
  if (!understood) { cues = [clean({ verb: 'shrug' })]; reply ||= "They don't know that one yet."; }
  tell(cues); const out = { ok: understood, text, from, cues: lines(cues), reply, by }; note(out); return out;
}

// ---- web ----
const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.mjs': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.png': 'image/png', '.jpg': 'image/jpeg', '.mp3': 'audio/mpeg', '.wasm': 'application/wasm', '.glb': 'model/gltf-binary' };
const local = h => ['localhost', '127.0.0.1', '[::1]'].includes(h), open_ = !['127.0.0.1', 'localhost', '::1'].includes(opt.host);
function allowed(req) { // other websites must not be able to drive or watch the show
  const host = (req.headers.host ?? '').replace(/:\d+$/, ''); if (!open_ && !local(host)) return false;
  const o = req.headers.origin; if (!o) return true;
  try { const u = new URL(o); return local(u.hostname) || u.host === req.headers.host || opt.allow.includes(o); } catch { return false; }
}
async function body(req) { let b = ''; for await (const d of req) { b += d; if (b.length > 4000) throw new Error('Too long'); } return JSON.parse(b || '{}'); }
async function file(res, root, path) {
  const base = await realpath(root), f = await realpath(join(base, path)); if (f !== base && !f.startsWith(base + sep)) throw new Error('outside');
  let data = await readFile(f); if (opt.lodge && root === opt.lodge && path === '/app.js') data = lodgePatch(String(data));
  res.writeHead(200, { 'content-type': TYPES[extname(f)] ?? 'application/octet-stream', 'cache-control': 'no-cache' }).end(data);
}
// Test bench only: serves the lodge walkthrough with the two lines from HANDOFF.md added in memory. The files are never written.
function lodgePatch(js) {
  const at = "  if (/leaf|rose|petal|glass_(panel|lun)|rug_runner|screen/.test(name)) m.side = THREE.DoubleSide;\n"; if (!js.includes(at)) throw new Error('app.js has changed; see HANDOFF.md');
  if (hall) return `import { createBalletRoom } from '/ballet-livekit.js';\nimport * as livekit from '${hall.address}livekit-client.mjs';\nconst ballet = window.ballet = createBalletRoom(THREE, livekit, { url: '${hall.address.slice(0, -1)}', code: '${hall.code ?? ''}' });\n` + js.replace(at, at + "  if (name === 'screen_image') jobs.push(Promise.all(jobs).then(() => { m.emissiveMap = ballet.texture; }));\n");
  return `import { createBalletScreen } from '/ballet-screen.js';\nconst ballet = window.ballet = createBalletScreen(THREE);\n` + js.replace(at, at + "  if (name === 'screen_image') jobs.push(Promise.all(jobs).then(() => { m.emissiveMap = ballet.texture; }));\n");
}
const hits = new Map();
const server = http.createServer(async (req, res) => {
  const url = new URL(req.url, 'http://x'), send = (code, o) => res.writeHead(code, { 'content-type': 'application/json' }).end(JSON.stringify(o));
  try {
    if (!allowed(req)) return send(403, { error: 'This page may not use the show. Start the server with --allow ORIGIN.' });
    if (req.headers.origin) { res.setHeader('access-control-allow-origin', req.headers.origin); res.setHeader('vary', 'origin'); }
    if (req.method === 'OPTIONS') { res.setHeader('access-control-allow-headers', 'content-type'); res.setHeader('access-control-allow-methods', 'GET, POST'); return res.writeHead(204).end(); }
    if (req.method === 'POST' && (url.pathname === '/say' || url.pathname === '/cue')) {
      if (!/^application\/json/.test(req.headers['content-type'] ?? '')) return send(415, { error: 'Send JSON.' });
      const ip = req.socket.remoteAddress, now = Date.now(), recent = (hits.get(ip) ?? []).filter(t => now - t < 10000); if (recent.length >= 20) return send(429, { error: 'Slow down a little.' });
      recent.push(now); hits.set(ip, recent); if (hits.size > 2000) hits.clear();
      const b = await body(req).catch(() => null); if (!b) return send(400, { error: 'That was not valid JSON.' });
      if (url.pathname === '/say') { const text = String(b.text ?? '').replace(/\s+/g, ' ').trim().slice(0, 240); if (!text) return send(400, { error: 'Say something.' }); return send(200, await say(text, String(b.from ?? '').slice(0, 40))); }
      const cues = (Array.isArray(b.cues) ? b.cues : [b]).slice(0, 12).map(clean); if (!cues.length || cues.includes(null)) return send(400, { error: 'Unknown move.', moves: MOVES });
      tell(cues); return send(200, { ok: true, cues: lines(cues) });
    }
    if (req.method !== 'GET') return send(405, { error: 'Not allowed.' });
    if (url.pathname === '/stream') {
      res.writeHead(200, { 'content-type': 'application/octet-stream', 'cache-control': 'no-store', 'x-size': `${W}x${H}` });
      req.socket.setNoDelay(true); if (lastPicture) res.write(lastPicture); viewers.add(res); if (viewers.size === 1) audience();
      res.on('close', () => { viewers.delete(res); if (!viewers.size) audience(); }); return;
    }
    if (url.pathname === '/status') return send(200, { ...state, viewers: viewers.size, guests: hall?.guests() ?? 0, size: [W, H], ideas: [...ideas.keys()], ai: !!opt.ai, guestAiLeft: (guestMay(), Math.max(0, (Math.floor(+opt['guest-ai']) || 0) - guestCalls.length)) });
    if (/^\/voice\/[a-z]+\.mp3$/.test(url.pathname)) return await file(res, here, url.pathname);
    if (url.pathname === '/moves') return send(200, MOVES);
    if (opt.lodge && url.pathname === '/lodge') return res.writeHead(302, { location: '/lodge/' + url.search }).end();
    if (opt.lodge && url.pathname.startsWith('/lodge/')) return await file(res, opt.lodge, decodeURIComponent(url.pathname.slice(6)).replace(/\/$/, '/index.html'));
    await file(res, join(here, 'web'), url.pathname === '/' ? '/index.html' : decodeURIComponent(url.pathname));
  } catch (e) { if (!res.headersSent) send(e.code === 'ENOENT' || e.message === 'outside' ? 404 : 500, { error: e.code === 'ENOENT' || e.message === 'outside' ? 'Not found.' : e.message }); else res.end(); }
});
server.on('error', e => { console.error(e.code === 'EADDRINUSE' ? `Port ${opt.port} is taken. Try --port ${+opt.port + 1}` : e.message); closing = true; show?.kill(); process.exit(1); });
server.listen(+opt.port, opt.host, async () => { start(); console.log(`Live ballet: http://${open_ ? opt.host : 'localhost'}:${opt.port}/   picture ${W}x${H}, 30 a second${opt.ai ? ', Claude helps with unusual requests' : ''}`);
  if (!opt.guests) return;
  try {
    const { openGuests } = await import('./guests.mjs');
    const helper = randomBytes(12).toString('hex').toUpperCase(), slip = join(opt.data, '.claude-login'); await rm(slip, { force: true }); await writeFile(slip, helper, { mode: 0o600 }); // new at every start
    hall = await openGuests({ helper, ideas: () => [...ideas.keys()], port: +(opt['guest-port'] ?? 8788), clean: c => clean(c), ip: opt.guests, code: opt.code?.replace(/[^a-z0-9]/gi, ''), size: [W, H], welcome: o => { try { return local(new URL(o).hostname) || opt.allow.includes(o); } catch { return false; } }, understand, tell, note, state: () => state, watching: on => { if (on !== guestsHere) { guestsHere = on; audience(); } } });
    console.log(`Guests:      ${hall.address}${hall.code ? `   entry code ${hall.code}   (link that includes it: ${hall.address}#${hall.code})` : ''}`);
    if (opt.claude) stay();
  } catch (e) { console.error(`No guest room: ${e.message}`); }
});
process.on('SIGHUP', refresh); // sent by update.sh
await writeFile(join(opt.data, '.show.pid'), String(process.pid));
for (const s of ['SIGINT', 'SIGTERM']) process.on(s, () => { if (closing) return; closing = true; show?.kill(); resident?.kill(); Promise.resolve(hall?.close()).finally(() => process.exit(0)); });
