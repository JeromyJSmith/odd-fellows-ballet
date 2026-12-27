// The guest room. Sends the show out through LiveKit and brings guests' requests back, one at a time.
// Guests get their own small web server, so nobody on the network can reach the control page.
// With LIVEKIT_URL, LIVEKIT_API_KEY and LIVEKIT_API_SECRET set it uses that LiveKit project; otherwise it runs a private one here.
import http from 'node:http';
import { spawn } from 'node:child_process';
import { createHmac, randomBytes, randomInt, timingSafeEqual } from 'node:crypto';
import { readFile } from 'node:fs/promises';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url)), ROOM = 'great-hall', HOST_ONLY = ['stop', 'blackout', 'improv', 'sleep', 'normal'];
const GAP = 3000, LINE = 30, MOST = 80; // milliseconds between one guest's requests, longest line, most guests

const same = (a, b) => { const h = s => createHmac('sha256', 'code').update(s).digest(); return timingSafeEqual(h(a), h(b)); };
export async function openGuests({ ideas = () => [], clean, helper, code, ip = '127.0.0.1', port = 8788, size: [W, H], understand, tell, state, note, watching, welcome = () => false }) {
  let rtc; try { rtc = await import('@livekit/rtc-node'); } catch { throw new Error('Guests need two packages. Run: npm install --prefix live'); }
  const { Room, RoomEvent, VideoSource, LocalVideoTrack, TrackPublishOptions, TrackSource, VideoFrame, VideoBufferType } = rtc, { VideoEncoding } = await import('@livekit/rtc-ffi-bindings');
  const cloud = process.env.LIVEKIT_URL, key = cloud ? process.env.LIVEKIT_API_KEY : 'k' + randomBytes(6).toString('hex'), secret = cloud ? process.env.LIVEKIT_API_SECRET : randomBytes(32).toString('hex');
  if (!key || !secret) throw new Error('LIVEKIT_URL is set, but LIVEKIT_API_KEY or LIVEKIT_API_SECRET is missing.');
  // Anywhere but this Mac alone, guests need the entry code. It is new on every start unless --code sets it.
  if (!code && (cloud || ip !== '127.0.0.1')) code = Array.from({ length: 6 }, () => 'ABCDEFGHJKMNPQRSTUVWXYZ23456789'[randomInt(31)]).join('');
  code = code?.toUpperCase(); let wrong = [];
  const url = cloud || `ws://${ip}:${port - 908}`; let sfu, closing = false;
  if (!cloud) { // keys are new on every start and are passed in the environment, not on the command line
    const config = JSON.stringify({ port: port - 908, bind_addresses: [ip], rtc: { tcp_port: ip === '127.0.0.1' ? 0 : port - 907, udp_port: port - 906, ips: { includes: [`${ip}/32`] }, node_ip: ip, use_external_ip: false, enable_loopback_candidate: ip === '127.0.0.1' }, keys: { [key]: secret }, room: { max_participants: MOST + 1 }, logging: { level: 'error' } });
    sfu = spawn('livekit-server', [], { env: { ...process.env, LIVEKIT_CONFIG: config }, stdio: ['ignore', 'ignore', 'inherit'] });
    process.on('exit', () => sfu.kill()); // never leave it running behind us
    let dead = ''; sfu.on('error', () => { dead = 'livekit-server is not installed. Run: brew install livekit'; }); sfu.on('exit', c => { dead ||= `livekit-server stopped (${c}). Is port ${port - 908} in use?`; if (!closing) console.error(dead); });
    for (let i = 0; ; i++) { if (dead) throw new Error(dead); try { await fetch(`http://${ip}:${port - 908}`); break; } catch { if (i > 60) throw new Error('livekit-server did not start.'); await new Promise(r => setTimeout(r, 100)); } }
  }
  const b64 = o => Buffer.from(typeof o === 'string' ? o : JSON.stringify(o)).toString('base64url');
  function token(sub, grant, hours = 6) {
    const now = Math.floor(Date.now() / 1000), t = `${b64({ alg: 'HS256', typ: 'JWT' })}.${b64({ iss: key, sub, nbf: now - 10, exp: now + hours * 3600, video: { room: ROOM, roomJoin: true, canSubscribe: false, canPublish: false, canPublishData: false, ...grant } })}`;
    return `${t}.${createHmac('sha256', secret).update(t).digest('base64url')}`;
  }

  // ---- the show joins as a performer ----
  const room = new Room(), source = new VideoSource(W, H);
  await room.connect(url, token('show', { canPublish: true, canPublishData: true }, 24), { autoSubscribe: false, dynacast: false });
  const options = new TrackPublishOptions(); options.source = TrackSource.SOURCE_CAMERA; options.simulcast = false; /* the small copy ran at only 20 pictures a second */ options.videoEncoding = new VideoEncoding({ maxBitrate: 3_500_000n, maxFramerate: 30 });
  await room.localParticipant.publishTrack(LocalVideoTrack.createVideoTrack('show', source), options);
  const resident = () => [...room.remoteParticipants.values()].find(p => p.identity.startsWith('claude-stay-'))?.identity, isHelper = id => id.startsWith('claude-'), guests = () => [...room.remoteParticipants.values()].filter(p => !isHelper(p.identity)).length;
  const send = (o, to) => room.localParticipant.publishData(Buffer.from(JSON.stringify(o)), { reliable: true, ...(to ? { destination_identities: [to] } : {}) }).catch(() => { });
  const count = () => { watching([...room.remoteParticipants.values()].some(p => p.identity !== resident())); send({ type: 'house', claude: !!resident(), guests: guests(), waiting: line.length }); };

  // ---- requests wait their turn ----
  const line = [], last = new Map(), seats = new Map(); let ready = 0;
  room.on(RoomEvent.ParticipantConnected, count).on(RoomEvent.ParticipantDisconnected, p => { last.delete(p.identity); for (const [s, id] of seats) if (id === p.identity) seats.delete(s); count(); });
  room.on(RoomEvent.Disconnected, () => { if (!closing) console.error('The guest room closed. Restart the show to open it again.'); });
  async function ask(id, raw) { // comes in privately over the web page; guests cannot send anything to each other
    const now = Date.now(), text = String(raw ?? '').replace(/\s+/g, ' ').trim().slice(0, 200);
    if (!text) return; if (now - (last.get(id) ?? 0) < GAP) return send({ type: 'reply', text: 'One at a time! Try again in a moment.' }, id); last.set(id, now);
    if (line.length >= LINE) return send({ type: 'reply', text: 'The dancers have a long list. Try again soon.' }, id);
    if (!isHelper(id) && resident() && /\bclaude\b/i.test(text)) { note({ text, from: 'guest', cues: [], reply: 'asked Claude' }); return send({ type: 'reply', text: 'Claude heard you…' }, id); }
    const { cues, reply } = await understand(text, isHelper(id) ? 'claude' : 'guest', () => send({ type: 'reply', text: 'Hmm, let me think about that one…' }, id)), fine = cues.filter(c => !HOST_ONLY.includes(c.verb)).slice(0, 4);
    note({ text, from: isHelper(id) ? 'claude' : 'guest', cues: fine.map(c => c.verb), reply: fine.length ? '' : 'not understood' }); // only the host sees the words
    if (!fine.length) return send({ type: 'reply', text: cues.length ? 'Only the host can do that one.' : reply || "They don't know that one yet. Try spin, flip or stack." }, id);
    line.push({ id, cues: fine }); send({ type: 'reply', text: line.length > 1 ? `Got it. You are number ${line.length} in line.` : 'Got it. Watch the stage!' }, id); pump();
  }
  function direct(id, m) { // Claude's own moves: checked like everybody's, and they wait in the same line
    const cues = (Array.isArray(m.cues) ? m.cues : []).slice(0, 4).map(clean).filter(c => c && !HOST_ONLY.includes(c.verb)), text = String(m.words ?? '').replace(/\s+/g, ' ').trim().slice(0, 120);
    if (cues.length && line.length < LINE) line.push({ id, cues }); if (text) send({ type: 'claude', text }); note({ text: text || 'Claude', from: 'claude', cues: cues.map(c => c.verb), reply: '' }); pump();
  }
  function pump() {
    const s = state(), now = Date.now(); if (!line.length || now < ready || s.queued || !(s.now === 'ready' || s.improvising)) return;
    const { id, cues } = line.shift(); tell(cues); ready = now + 1500;
    send({ type: 'now', moves: cues.map(c => c.verb), waiting: line.length }); send({ type: 'yours' }, id); // never the guest's own words
  }
  const beat = setInterval(pump, 200);

  // ---- the guests' page ----
  const files = { '/': ['web/guest.html', 'text/html; charset=utf-8'], '/voice.js': ['web/voice.js', 'text/javascript'], '/livekit-client.mjs': ['node_modules/livekit-client/dist/livekit-client.esm.mjs', 'text/javascript'] }, joins = new Map();
  const web = http.createServer(async (req, res) => {
    const path = new URL(req.url, 'http://x').pathname, json = (c, o) => res.writeHead(c, { 'content-type': 'application/json', 'cache-control': 'no-store' }).end(JSON.stringify(o));
    const from = req.headers.origin; res.setHeader('vary', 'origin');
    if (from && welcome(from)) { // a page elsewhere, such as the lodge walkthrough, may show the ballet too (ballet-livekit.js)
      res.setHeader('access-control-allow-origin', from);
      if (req.method === 'OPTIONS') { res.setHeader('access-control-allow-headers', 'content-type, x-seat'); res.setHeader('access-control-allow-methods', 'GET, POST'); return res.writeHead(204).end(); }
    }
    try {
      if (req.method === 'POST' && path === '/join') {
        let b = ''; for await (const c of req) { b += c; if (b.length > 500) return json(413, { error: 'Too long.' }); }
        const now = Date.now(); let mine = false, stay = false;
        if (code || helper) {
          let given = ''; try { stay = !!JSON.parse(b).stay; given = String(JSON.parse(b).code ?? '').toUpperCase().replace(/[^A-Z0-9]/g, '').slice(0, 40); } catch { }
          wrong = wrong.filter(t => now - t < 60000); if (wrong.length >= 60) return json(429, { error: 'Too many wrong codes. Wait a minute.' });
          mine = !!helper && same(given, helper); // Claude's own login: the same rights as a guest, but not counted as one
          if (code && !mine && !same(given, code)) { if (given) wrong.push(now); return json(401, { error: given ? 'That code is not right.' : '', needCode: true }); }
        }
        const who = (cloud && req.headers['cf-connecting-ip']) || req.socket.remoteAddress, n = (joins.get(who) ?? []).filter(t => now - t < 60000);
        if (n.length >= 30) return json(429, { error: 'Too many tries. Wait a minute.' }); joins.set(who, [...n, now]); if (joins.size > 2000) joins.clear();
        if (guests() >= MOST) return json(503, { error: 'The hall is full.' });
        const id = (mine ? (stay ? 'claude-stay-' : 'claude-') : 'guest-') + randomBytes(6).toString('hex'), seat = randomBytes(18).toString('base64url'); seats.set(seat, id); if (seats.size > 1000) seats.delete(seats.keys().next().value);
        return json(200, { ideas: ideas(), url, seat, token: token(id, { canSubscribe: true }) });
      }
      if (req.method === 'POST' && path === '/ask') {
        let b = ''; for await (const c of req) { b += c; if (b.length > 2000) return json(413, { error: 'Too long.' }); }
        let m; try { m = JSON.parse(b); } catch { return json(400, { error: 'Not understood.' }); }
        const id = seats.get(m?.seat); if (!id) return json(403, { error: 'Reload the page to join again.' });
        json(202, {}); return id === resident() ? direct(id, m) : ask(id, m.text);
      }
      const clip = req.method === 'GET' && path.match(/^\/voice\/([a-z]+)\.mp3$/);
      if (clip) { if (!seats.has(req.headers['x-seat'])) return json(403, { error: 'Join first.' }); return res.writeHead(200, { 'content-type': 'audio/mpeg' }).end(await readFile(join(here, 'voice', clip[1] + '.mp3')).catch(() => '')); }
      if (req.method !== 'GET' || !Object.hasOwn(files, path)) return json(404, { error: 'Not found.' });
      const [f, type] = files[path]; res.writeHead(200, { 'content-type': type }).end(await readFile(join(here, f)));
    } catch (e) { console.error(e.message); if (!res.headersSent) json(500, { error: 'Something went wrong.' }); }
  });
  await new Promise((ok, no) => web.once('error', no).listen(port, ip, ok));
  return {
    address: `http://${ip}:${port}/`, code, guests, ideas() { send({ type: 'ideas', ideas: ideas() }); }, speak(clips) { send({ type: 'voice', clips }); },
    heard(o) { const id = resident(); if (id) send({ type: 'heard', ...o }, id); return !!id; }, // everything people ask for, to Claude only
    frame(yuv) { source.captureFrame(new VideoFrame(new Uint8Array(yuv), W, H, VideoBufferType.I420)); },
    async close() { closing = true; clearInterval(beat); web.close(); await Promise.race([room.disconnect().catch(() => { }), new Promise(r => setTimeout(r, 800))]); sfu?.kill(); },
  };
}
