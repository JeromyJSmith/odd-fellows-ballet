// The live ballet as a picture you can put anywhere. No dependencies.
//
//   const ballet = createBalletScreen(THREE, { url: 'http://localhost:8787' });
//   material.emissiveMap = ballet.texture;      // 2.32:1, the shape of the hall's 8.00 x 3.45 m screen
//   ballet.say('stack three high');             // resolves to { ok, cues, reply }
//
// Leave THREE out to get only ballet.canvas. Pictures stop while the tab is hidden, and the show rests when nobody watches.
export function createBalletScreen(THREE, { url = '', width = 1624, height = 700, flipY = false, onStatus, onNote, onState } = {}) {
  const canvas = document.createElement('canvas'); canvas.width = width; canvas.height = height;
  const ctx = canvas.getContext('2d', { alpha: false }); ctx.fillStyle = '#0b0408'; ctx.fillRect(0, 0, width, height);
  let texture = null, stopped = false, playing = true, reader = null, busy = false, waiting = null, wake = null, wait = 500;
  if (THREE) {
    texture = new THREE.CanvasTexture(canvas); texture.colorSpace = THREE.SRGBColorSpace; texture.flipY = flipY; texture.anisotropy = 8; // glTF UVs want flipY = false
    texture.minFilter = THREE.LinearMipmapLinearFilter; texture.generateMipmaps = true;
  }
  const self = { canvas, texture, status: {}, frames: 0, connected: false };
  async function draw(jpeg) { // always the newest picture; late ones are dropped
    if (busy) { waiting = jpeg; return; } busy = true;
    try { const im = await createImageBitmap(new Blob([jpeg], { type: 'image/jpeg' })); if (!stopped) { ctx.drawImage(im, 0, 0, canvas.width, canvas.height); self.frames++; if (texture) texture.needsUpdate = true; } im.close(); } catch { }
    busy = false; if (waiting) { const w = waiting; waiting = null; draw(w); }
  }
  const text = new TextDecoder(), set = on => { if (self.connected !== on) { self.connected = on; onState?.(on); } };
  async function read() {
    const r = await fetch(url + '/stream'); if (!r.ok) throw new Error(r.status); reader = r.body.getReader(); let buf = new Uint8Array(1 << 20), n = 0;
    for (; ;) {
      const { value, done } = await reader.read(); if (done) return; set(true); wait = 500;
      if (n + value.length > buf.length) { const b = new Uint8Array((n + value.length) * 2); b.set(buf.subarray(0, n)); buf = b; } buf.set(value, n); n += value.length;
      let at = 0, last = null;
      while (n - at >= 5) {
        const len = new DataView(buf.buffer, at, 4).getUint32(0, true); if (n - at < 5 + len) break; const type = buf[at + 4], body = buf.slice(at + 5, at + 5 + len); at += 5 + len;
        if (type === 74) last = body; else { const j = JSON.parse(text.decode(body)); if (type === 83) { self.status = j; onStatus?.(j); } else onNote?.(j); }
      }
      if (last) draw(last); buf.copyWithin(0, at, n); n -= at;
    }
  }
  const watching = () => playing && !document.hidden;
  (async () => {
    while (!stopped) {
      if (!watching()) { await new Promise(r => wake = r); continue; }
      try { await read(); } catch { } reader = null; set(false);
      if (!stopped && watching()) { await new Promise(r => { wake = r; setTimeout(r, wait); }); wait = Math.min(8000, wait * 1.6); } // the server may be restarting
    }
  })();
  const check = () => { if (watching()) wake?.(); else reader?.cancel().catch(() => { }); };
  document.addEventListener('visibilitychange', check);
  const post = async (path, o) => { const r = await fetch(url + path, { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify(o) }); const j = await r.json(); if (!r.ok) throw Object.assign(new Error(j.error), j); return j; };
  return Object.assign(self, {
    say: (text, from = '') => post('/say', { text, from }), // plain words
    cue: cues => post('/cue', { cues: [].concat(cues) }),    // exact moves, e.g. { verb: 'stack', args: { order: '102' } }
    play() { playing = true; check(); }, pause() { playing = false; check(); }, // pause when the visitor leaves the hall
    dispose() { stopped = true; playing = false; check(); wake?.(); document.removeEventListener('visibilitychange', check); texture?.dispose(); },
  });
}
