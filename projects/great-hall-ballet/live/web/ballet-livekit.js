// The live ballet as a LiveKit video texture, for pages that cannot reach the show's own port: other computers, phones, a published site.
// It joins the guest room, so it can do what a guest can: watch, and ask one thing every 3 seconds.
//
//   import * as livekit from './vendor/livekit-client.esm.mjs';
//   const ballet = createBalletRoom(THREE, livekit, { url: 'http://127.0.0.1:8788', code: 'ENTRYCODE' });
//   material.emissiveMap = ballet.texture;      // 2.32:1, black until the first picture arrives
//   ballet.say('build a snowman');              // the answer comes through onReply
//
// ballet.pause() leaves the room and ballet.play() joins again: the show rests when nobody watches.
export function createBalletRoom(THREE, { Room, RoomEvent }, { url, code = '', flipY = false, onState, onReply, onIdeas } = {}) {
  const video = document.createElement('video'); video.muted = true; video.playsInline = true; video.autoplay = true;
  const texture = new THREE.VideoTexture(video); texture.colorSpace = THREE.SRGBColorSpace; texture.flipY = flipY; texture.anisotropy = 8; // glTF UVs want flipY = false
  const self = { video, texture, connected: false, needCode: false, ideas: [] }; let room = null, seat = '', playing = true, dead = false, timer = 0, turn = 0;
  const set = on => { if (self.connected !== on) { self.connected = on; onState?.(on); } };
  const later = () => { clearTimeout(timer); if (playing && !dead && !self.needCode) timer = setTimeout(join, 4000); };
  async function join() {
    const mine = ++turn, off = () => mine !== turn || !playing || dead; let r;
    try {
      const a = await fetch(url + '/join', { method: 'POST', body: JSON.stringify({ code }) }), j = await a.json(); if (off()) return;
      self.needCode = !!j.needCode; if (!a.ok) throw new Error(j.error || 'The entry code is needed.');
      seat = j.seat; onIdeas?.(self.ideas = j.ideas ?? []); r = room = new Room();
      r.on(RoomEvent.TrackSubscribed, t => { if (t.kind !== 'video') return; t.attach(video); video.play().catch(() => addEventListener('pointerdown', () => video.play().catch(() => { }), { once: true })); set(true); });
      r.on(RoomEvent.DataReceived, (b, from) => { if (from?.identity !== 'show') return; const m = JSON.parse(new TextDecoder().decode(b)); if (m.type === 'reply' || m.type === 'claude') onReply?.(m.text); else if (m.type === 'ideas') onIdeas?.(self.ideas = m.ideas); });
      r.on(RoomEvent.Disconnected, () => { if (r === room) { set(false); later(); } });
      await r.connect(j.url, j.token); if (off()) r.disconnect();
    } catch (e) { r?.disconnect(); if (mine === turn) { onReply?.(e.message); later(); } }
  }
  function leave() { turn++; clearTimeout(timer); const r = room; room = null; set(false); r?.disconnect(); }
  join();
  return Object.assign(self, {
    async say(text) { const r = await fetch(url + '/ask', { method: 'POST', body: JSON.stringify({ seat, text }) }); if (!r.ok) throw new Error((await r.json()).error); },
    enter(word) { code = word; self.needCode = false; leave(); if (playing) join(); }, // after asking the visitor for the entry code
    play() { if (!playing) { playing = true; join(); } }, pause() { playing = false; leave(); },
    dispose() { dead = true; leave(); texture.dispose(); video.srcObject = null; },
  });
}
