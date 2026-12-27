// What both pages share: the announcer, and the buttons. Add a button here for every new move; open pages pick it up within a minute.
// Plays the announcer's recorded lines, one after another. Browsers allow sound only after a click.
export function createVoice({ headers = () => ({}), url = '/voice/' } = {}) {
  let ctx = null, on = false, end = 0; const clips = new Map();
  const load = name => { if (!clips.has(name)) clips.set(name, fetch(`${url}${name}.mp3`, { headers: headers() }).then(r => { if (!r.ok) throw 0; return r.arrayBuffer(); }).then(b => ctx.decodeAudioData(b)).catch(() => { clips.delete(name); return null; })); return clips.get(name); };
  return {
    get on() { return on; }, played: 0,
    async set(v) { on = v; if (on) { ctx ??= new AudioContext(); await ctx.resume(); } else await ctx?.suspend(); },
    async say(names) {
      if (!on || end - ctx.currentTime > 1.5) return; // already talking: let this one go
      const buffers = (await Promise.all(names.map(load))).filter(Boolean); if (!on) return;
      const tune = names.at(-1) === 'piano' ? buffers.at(-1) : null;
      for (const b of buffers) { const s = ctx.createBufferSource(); s.buffer = b; s.connect(ctx.destination); const at = Math.max(end, ctx.currentTime); s.start(at); end = at + Math.min(b.duration, b === tune ? 3 : 99) + .05; /* the piano's tune plays on under the next lines */ this.played++; }
    },
  };
}

// [heading, buttons]. A button is what it says, or [label, what it says]. test.mjs checks that the dancers know every one of them.
export const BUTTONS = [
  ['The show', [['Start from the beginning', 'Start the show from the beginning'], ['Empty the stage', 'Clear the stage'], 'Stop', ['Everything back to normal', 'Back to normal'], ['Only move when asked', 'Stop improvising'], ['Improvise in between', 'Start improvising']]],
  ['Who is on stage', ['Everybody on stage', ['Bring on the guys', 'Bring on the guys'], ['Bring on the ballerinas', 'Bring on the ballerinas'], ['Everybody change', 'Everybody change'], ['Duncan changes', 'Duncan, change'], ['David changes', 'David, change'], ['Jero changes', 'Jero, change']]],
  ['All together', ['Dance', 'Stack three high', ['Two high', 'Stack two high'], 'Get down', 'Can-can', 'Leap across the stage', ['Circle', 'Make a circle'], 'Swap places', 'Stadium wave', 'Gather', ['Spread out', 'Spread out'], 'Line up', ['Finale', 'Finale']]],
  ['In pairs', ['Give us each a ballerina', 'Waltz', 'Twirl your ballerina', 'Lift your ballerina', 'Dip your ballerina', 'Dance in pairs', ['Duncan and David dance', 'Duncan dances with David'], ['David and Jero dance', 'David dances with Jero'], ['Jero and Duncan dance', 'Jero dances with Duncan'], ['Partners leave', 'Partners leave']]],
  ['Snow', ['Let it snow', 'Build a snowman', 'Dance with the snowman', 'Put a tutu on the snowman', ['Take his tutu off', "Take off the snowman's tutu"], 'Melt the snowman', 'Stop snowing']],
  ['Piano and donkey', ['Bring on the piano', 'Send the piano away', 'David rides a donkey', 'Duncan rides a donkey', 'Jero rides a donkey']],
  ['Lights', ['Disco lights', 'Disco off', 'Normal lights', 'Red light', 'Orange light', 'Gold light', 'Green light', 'Teal light', 'Blue light', 'Purple light', 'Pink light', ['Dim', 'Dim the lights'], ['Bright', 'Brighter lights'], 'Blackout', 'Lights on', 'Rose petals']],
  ['Costumes', ['Put on tutus', 'Take off the tutus', 'Red dresses', 'Blue dresses', 'Gold dresses', 'Pink dresses', 'Green dresses', 'White dresses']],
  ['Camera and speed', ['Close-up', ['Duncan close-up', 'Close-up on Duncan'], ['David close-up', 'Close-up on David'], ['Jero close-up', 'Close-up on Jero'], 'Wide shot', 'Side view', ['From above', 'From above'], 'Orbit', 'Normal camera', 'Slow motion', 'Faster', 'Normal speed']],
];
export const WHO = ['Everyone', 'Duncan', 'David', 'Jero', 'Snowman']; // Duncan is the gold ballerina, David teal, Jero violet
export const SOLO = ['spin', ['spin 5 times', 'spin five times'], 'jump', ['jump high', 'jump high'], 'backflip', 'front flip', 'kick', 'clap', 'wave', 'arms up', ['plié', 'plie'], ['arabesque', 'arabesque'], 'bow', 'curtsey', 'nod', ['shake head', 'shake your head'], 'shrug', 'blow a kiss', 'freeze', 'fall asleep', 'wake up', 'step left', 'step right', ['to the middle', 'go to the middle'], 'step forward', 'step back', 'moonwalk'];
export const words = b => Array.isArray(b) ? b : [b, b];
/** Joins what the browser heard. Some browsers repeat the sentence so far in every piece; those pieces replace the one before. */
export const sentence = parts => parts.map(p => p.trim()).filter(Boolean).reduce((all, p) => { const last = all.at(-1); if (last && p.toLowerCase().startsWith(last.toLowerCase())) all[all.length - 1] = p; else all.push(p); return all; }, []).join(' ');
/** Offers the show to an AI agent in the browser (WebMCP), where the browser has it. ask(text) sends a request, status() reads the stage. */
export function offerTools(ask, status, context = globalThis.document?.modelContext ?? globalThis.navigator?.modelContext) {
  const answer = o => ({ content: [{ type: 'text', text: JSON.stringify(o) }] }), none = { type: 'object', properties: {}, additionalProperties: false };
  const moves = () => ({ groups: Object.fromEntries(BUTTONS.map(([g, list]) => [g, list.map(b => words(b)[1])])), who: WHO, moves: SOLO.map(b => words(b)[1]), note: 'Moves go after a name, as in "David spin" or "Everyone bow". Several can be joined with "then". Only "Everybody on stage" brings the three men and the three ballerinas on together. "Bring on the guys" and "Bring on the ballerinas" each replace whoever is there, so do not use one after the other to get both.' });
  const tools = [
    { name: 'ballet_list_moves', description: 'Every request the live dancers know, by group. Read this first and use these exact words.', inputSchema: none, annotations: { readOnlyHint: true }, execute: async () => answer(moves()) },
    { name: 'ballet_get_stage', description: 'Who is on stage now, what they are doing, and which props and lights are on.', inputSchema: none, annotations: { readOnlyHint: true }, execute: async () => answer(await status()) },
    { name: 'ballet_perform', description: 'Asks the live dancers to do something at once, in plain English, for example "Build a snowman". "Everybody on stage" brings the men and the ballerinas on together. The audience sees it.', inputSchema: { type: 'object', properties: { text: { type: 'string', minLength: 1, maxLength: 200, description: 'The request.' } }, required: ['text'], additionalProperties: false }, annotations: { readOnlyHint: false }, execute: async ({ text } = {}) => { const t = String(text ?? '').trim().slice(0, 200); return t ? answer(await ask(t) ?? { sent: t }) : { ...answer({ error: 'Say what they should do.' }), isError: true }; } },
  ];
  if (context?.registerTool) for (const tool of tools) try { Promise.resolve(context.registerTool(tool)).catch(e => console.warn(tool.name, e)); } catch (e) { console.warn(tool.name, e); }
  return tools;
}
/** The Talk button: asks for the microphone, then the browser turns one sentence into text. Says what is wrong when it cannot. */
export function talkButton(mic, say, log) {
  const Ear = window.SpeechRecognition || window.webkitSpeechRecognition; mic.hidden = false;
  let ear = null; const rest = () => { ear = null; mic.setAttribute('aria-pressed', false); mic.textContent = 'Talk'; };
  mic.onclick = async () => {
    if (ear) return ear.stop?.();
    if (!isSecureContext || !navigator.mediaDevices) return log('Talking needs a secure page: use the https link, or this page on the Mac itself.');
    if (!Ear) return log('This browser cannot turn speech into words. Open this page in Chrome or Safari to talk.');
    ear = {}; mic.setAttribute('aria-pressed', true); mic.textContent = 'Asking…';
    try { const s = await navigator.mediaDevices.getUserMedia({ audio: true }); for (const t of s.getTracks()) t.stop(); } // this is what makes the browser ask
    catch (e) { rest(); return log(e.name === 'NotFoundError' ? 'No microphone found.' : 'The microphone is blocked here. Allow it in the browser’s site settings. The browser inside the Claude app never allows it: open this page in Chrome.'); }
    ear = new Ear(); ear.lang = 'en-US'; ear.continuous = ear.interimResults = true; mic.textContent = 'Listening…';
    // The browser reports half sentences while somebody speaks. They only fill the box; one request goes out after a pause.
    const box = document.querySelector('#say'); let heard = '', quiet = 0;
    ear.onresult = e => { heard = sentence([...e.results].map(r => r[0].transcript)); if (box) box.value = heard; clearTimeout(quiet); quiet = setTimeout(() => ear?.stop(), 1400); };
    ear.onend = () => { clearTimeout(quiet); rest(); if (box) box.value = ''; if (heard) say(heard); };
    ear.onerror = e => { if (e.error !== 'aborted') log({ 'not-allowed': 'The microphone is blocked. Allow it for this page in the browser’s site settings.', network: 'This browser cannot turn speech into words. Open this page in Chrome or Safari to talk.', 'service-not-allowed': 'This browser cannot turn speech into words. Open this page in Chrome or Safari to talk.' }[e.error] ?? 'I did not catch that. Try again.'); };
    try { ear.start(); } catch { rest(); }
  };
}
/** Adds a line to the chat, newest at the bottom. It stays where it is while somebody reads further up. */
export function chat(list, text, more = '', kind = '') {
  const low = list.scrollHeight - list.scrollTop - list.clientHeight < 40, li = document.createElement('li'); li.className = kind; li.append(text);
  if (more) { const s = document.createElement('small'); s.textContent = ' ' + more; li.append(s); }
  list.append(li); while (list.children.length > 200) list.firstChild.remove(); if (low) list.scrollTop = list.scrollHeight;
}
/** Draws every button into box, and draws them again when this file changes, so an open page never needs a reload. */
export function drawButtons(box, say) {
  let who = WHO[0], seen = null, find = '';
  const el = (tag, text, more) => Object.assign(document.createElement(tag), { textContent: text }, more), button = (text, go) => el('button', text, { type: 'button', onclick: go });
  const draw = (groups, people, solo) => {
    box.replaceChildren(el('style', '.set{display:flex;flex-wrap:wrap;gap:8px;margin:0 0 14px}.set h2{flex-basis:100%;margin:0;font-size:15px;font-weight:600;color:#c9aa9e}.set button{font-size:15px}.set [aria-pressed=true]{background:#e8a53b;color:#1b0a10}.find{position:sticky;top:-14px;z-index:1;width:100%;margin:0 0 14px;font:inherit;padding:10px 12px;border-radius:10px;border:1px solid #6b3442;background:#1b0a10;color:inherit}[hidden]{display:none!important}'));
    const search = el('input', '', { className: 'find', type: 'search', placeholder: 'Find a move', value: find }); search.setAttribute('aria-label', 'Find a move'); box.append(search);
    const set = (title, list) => { const s = el('section', '', { className: 'set' }); s.append(el('h2', title), ...list); box.append(s); };
    for (const [title, list] of groups) set(title, list.map(b => { const [l, t] = words(b); return button(l, () => say(t)); }));
    const picks = people.map(p => { const b = button(p, () => { who = p; for (const x of picks) x.setAttribute('aria-pressed', x === b); }); b.setAttribute('aria-pressed', p === who); return b; });
    set('Moves: who does them?', picks); set('Now pick the move', solo.map(b => { const [l, t] = words(b); return button(l, () => say(`${who} ${t}`)); }));
    const filter = () => { find = search.value; const f = find.trim().toLowerCase(); for (const s of box.querySelectorAll('.set')) { const all = !f || s.querySelector('h2').textContent.toLowerCase().includes(f) || s.contains(picks[0]); let any = false; for (const b of s.querySelectorAll('button')) { b.hidden = !all && !b.textContent.toLowerCase().includes(f); any ||= !b.hidden; } s.hidden = !any; } };
    search.oninput = filter; filter();
  };
  draw(BUTTONS, WHO, SOLO);
  setInterval(async () => { if (document.hidden) return; try {
    const r = await fetch('/voice.js', { cache: 'no-store' }), text = await r.text(); if (!r.ok || text === seen) return;
    if (seen !== null) { const m = await import(`/voice.js?${Date.now()}`); draw(m.BUTTONS, m.WHO, m.SOLO); } seen = text; } catch { } }, 30000);
}
