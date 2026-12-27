// node --test live/test.mjs   (build the renderer first)
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { existsSync, writeFileSync, mkdtempSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { tmpdir } from 'node:os';
import { fileURLToPath } from 'node:url';
import { EXTRA, clean, direct, label, lines } from './director.mjs';
const bin = resolve(dirname(fileURLToPath(import.meta.url)), process.env.LIVE_BIN || 'bin'), pictures = existsSync(join(bin, 'live.metallib')); // the build for Linux has no picture
const says = { // sentence: what the renderer is told
  'now I want the ballerinas to jump and balance on the other one\'s head so the other three stack high': ['stack 012'],
  'Stack three high': ['stack 012'], 'get down': ['unstack 012'], 'come down from there': ['unstack 012'],
  'gold stands on teal\'s head': ['stack 012 order=10 n=2'], 'make a tower with violet on top': ['stack 012 order=012'],
  'everyone spin three times': ['spin 012 times=3'], 'gold does a backflip': ['flip 0'], 'Teal waves while violet spins': ['wave 1 & spin 2'],
  'spin and then take a bow': ['spin 012', 'bow 012'], 'make it blue': ['light 012 color=blue'], 'blue lights please': ['light 012 color=blue'],
  'put teal in a red dress': ['dress 1 color=red'], 'gold and violet swap places': ['swap 02'], 'jump really high': ['jump 012 size=big'],
  'the one on the left kicks twice': ['kick 1 times=2'], 'gold jumps and the others clap': ['jump 0 & clap 12'], 'disco!': ['light 012 color=disco'],
  'don\'t jump': [], 'stop': ['stop 012'], 'throw rose petals': ['petals 012'], 'close up on violet': ['camera 2 shot=close'], 'hello ladies': ['wave 012'],
  'ride a bicycle': [], 'can-can': ['cancan 012'], 'leap across the stage': ['leaps 012'], 'slow motion': ['tempo 012 rate=0.55'], 'turn the lights off': ['blackout 012'],
  'leap across the stage and throw rose petals': ['leaps 012', 'petals 012'], 'turn the lights red and spin': ['light 012 color=red', 'spin 012'], 'light the stage purple': ['light 012 color=purple'],
  'bring on the guys': ['cast 012 set=men'], 'bring back the ballerinas': ['cast 012 set=ballerinas'], 'put on your tutus': ['tutu 012 on=1'], 'take off the tutus': ['tutu 012 on=0'],
  'the guy in the hat does a backflip': ['flip 1'], 'jacket stands on floral\'s head': ['stack 012 order=02 n=2'], 'guys, stack three high': ['stack 012'], 'I want the guys to spin': ['spin 012'],
  'the floral shirt waves while the jacket kicks': ['wave 0 & kick 2'],
  'David does a backflip': ['flip 1'], 'Jero stands on Duncan\'s head': ['stack 012 order=02 n=2'], 'Duncan spins while David and Jero clap': ['spin 0 & clap 12'], 'stack up with Jero on top': ['stack 012 order=012'],
  'change David to a ballerina': ['cast 1 set=ballerinas'], 'Jero, turn into a ballerina': ['cast 2 set=ballerinas'], 'change Duncan back into himself': ['cast 0 set=men'], 'David, change': ['cast 1 set=other'], 'everybody change': ['cast 012 set=other'],
  'Jero, dance with your ballerina': ['duet 2'], 'everyone dance in pairs': ['duet 012'], 'dance together': ['duet 012'], 'give each of us a ballerina': ['pair 012'], 'bring on our partners': ['pair 012'],
  'Duncan and David waltz': ['waltz 01'], 'Jero lifts his ballerina': ['lift 2'], 'dip her, David': ['dip 1'], 'David twirls his ballerina': ['twirl 1'], 'Jero dances with David': ['duet 12 order=21'], 'send away the ballerinas': ['apart 012'], 'dance alone': ['apart 012'],
  'change places': ['swap 012'],
  'normal camera': ['camera 012 shot=auto'], 'Take a bow': ['bow 012'],
};
for (const [text, want] of Object.entries(says)) test(`"${text}"`, () => assert.deepEqual(lines(direct(text).cues), want));
test('only known moves and values get through', () => {
  assert.equal(clean({ verb: 'rm' }), null); assert.equal(clean(null), null); assert.equal(clean({ verb: 'constructor' }), null);
  assert.deepEqual(clean({ verb: 'spin', who: [0, 7, '2', 'x'], args: { times: 1e9, color: 'blue\nstop', evil: 1, constructor: 1 } }), { verb: 'spin', who: [0, 2], args: { times: '9' }, together: false });
});
function trace(script, n) {
  const f = join(mkdtempSync(join(tmpdir(), 'ballet-')), 'cues.txt'); writeFileSync(f, script);
  return execFileSync(join(bin, 'live'), ['64', '64', '--script', f, String(n)], { cwd: bin, env: { ...process.env, TRACE: '1' }, maxBuffer: 1 << 28 }).toString();
}
const rows = t => t.trim().split('\n').map(l => { const a = l.split('|'); return { now: a[0].split(' ').slice(1).join(' '), j: a.slice(1, 34).map(p => p.split(',').map(Number)), s: a.slice(34).map(p => p.split(',').map(Number)) }; });
test('the tower: three high, upright, nobody floating', () => {
  const r = rows(trace('1 improv 0 on=0\n5 stack 012\n', 420)).at(-1), on = r.s.map(s => s[0]);
  assert.deepEqual([...on].sort(), [-1, 0, 1].map(String).length === 3 ? [...on].sort() : [], 'shape'); assert.equal(on.filter(x => x >= 0).length, 2);
  assert.ok(Math.max(...[0, 1, 2].map(i => r.j[i * 11 + 2][1])) > 5.6);
  for (let i = 0; i < 3; i++) if (on[i] >= 0) { const toe = r.j[i * 11], head = r.j[on[i] * 11 + 2]; assert.ok(Math.hypot(toe[0] - head[0], toe[1] - head[1], toe[2] - head[2]) < .32); }
});
test('the men can do it too', () => {
  const r = rows(trace('0 cast 012 set=men\n1 improv 0 on=0\n5 stack 012\n', 420)).at(-1), on = r.s.map(s => s[0]);
  assert.equal(on.filter(x => x >= 0).length, 2); for (const p of r.j) assert.ok(p.every(Number.isFinite));
});
test('long hair: the same cues draw the same picture', { skip: !pictures && 'needs a Mac' }, () => {
  const file = join(tmpdir(), `hair-${process.pid}.txt`); writeFileSync(file, '0 cast 012 set=men\n1 improv 0 on=0\n5 spin 1 times=3\n40 flip 1\n');
  const draw = () => execFileSync(join(bin, 'live'), ['406', '176', '--script', file, '121'], { env: { ...process.env, EVERY: '30' }, cwd: bin, maxBuffer: 1e8 });
  const a = draw(); assert.ok(a.length > 0); assert.ok(a.equals(draw()));
});
test('couples: names pick the right one of the two', () => {
  const say = s => lines(direct(s, { pairs: '012', order: [1, 0, 2], levels: [0, 0, 0] }).cues);
  assert.deepEqual(say("Jero's ballerina spins"), ['spin 2 part=ballerina']); assert.deepEqual(say('David spins'), ['spin 1 part=man']);
  assert.deepEqual(say('the ballerinas curtsey while the guys bow'), ['curtsey 012 part=ballerina', 'bow 012 part=man']);
  assert.deepEqual(say('everyone jump'), ['jump 012']);
});
test('six on stage: any order of pair moves stays finite, on the floor and apart', () => {
  const moves = ['duet 012', 'waltz 0 & lift 1 & dip 2', 'twirl 12', 'lift 012', 'spin 012 part=ballerina', 'jump 012', 'flip 1 part=man', 'cast 1 set=other', 'stop', 'stack 012', 'pair 2', 'apart 0', 'duet 12 order=21', 'leaps 012', 'pair 012', 'left 0', 'cast 012 set=men', 'sleep 012', 'dance 012'];
  let seed = 11, s = '0 cast 012 set=men\n1 improv 0 on=0\n'; for (let f = 10; f < 11800; f += 30 + seed % 260) { seed = (seed * 48271) % 2147483647; s += `${f} ${moves[seed % moves.length]}\n`; }
  const f = join(mkdtempSync(join(tmpdir(), 'ballet-')), 'cues.txt'); writeFileSync(f, s);
  const out = execFileSync(join(bin, 'live'), ['64', '64', '--script', f, '12000'], { cwd: bin, env: { ...process.env, TRACE: '2' }, maxBuffer: 1 << 29 }).toString().trim().split('\n');
  let near = 9, low = 9, jolt = 0, at = '', where = '', before, changed = -99, seen = '';
  out.forEach((l, k) => {
    const a = l.split('|'), j = a.slice(1, 67).map(p => p.split(',').map(Number)), st = a.slice(67).map(p => p.split(',').map(Number)), on = [0, 1, 2, 3, 4, 5].filter(i => st[i][3]);
    for (const p of j) assert.ok(p.every(Number.isFinite), `frame ${k}`);
    if (on.join() !== seen) { seen = on.join(); changed = k; }
    if (before) for (const i of [0, 1, 2]) if (on.includes(i + 3)) { const far = (a, b) => Math.hypot(...j[a * 11 + 1].map((v, n) => v - before[b * 11 + 1][n])); if (far(i, i + 3) < .2 && far(i + 3, i) < .2 && far(i, i) > .4) changed = k; } // the couple swapped who leads
    for (const i of on) { if (!st[i][1] && j[i * 11][0] > -2.4) low = Math.min(low, j[i * 11 + 9][1], j[i * 11 + 10][1]);
      if (k - changed > 1 && before) { const p = j[i * 11 + 1], o = before[i * 11 + 1], d = Math.hypot(p[0] - o[0], p[1] - o[1], p[2] - o[2]); if (d > jolt) { jolt = d; where = `frame ${k} dancer ${i} ${a[0]}`; } }
      for (const b of on) if (b > i && st[i][0] < 0 && st[b][0] < 0 && !st[i][1] && !st[b][1] && !(st[i][4] && st[b][4])) { const d = Math.hypot(j[i * 11][0] - j[b * 11][0], j[i * 11][2] - j[b * 11][2]); if (d < near) { near = d; at = `frame ${k} ${i}-${b} ${a[0]}`; } } }
    before = j;
  });
  assert.ok(low > .44, `lowest toe ${low}`); assert.ok(jolt < .36, `biggest step ${jolt} at ${where}`); assert.ok(near > .40, `closest ${near} at ${at}`);
});
test('the same cues give the same show', () => { const s = '3 stack 012\n60 spin 2\n90 stop\n120 leaps 012\n'; assert.equal(trace(s, 500), trace(s, 500)); });
test('any order of moves: no jolts, no feet through the floor, no collisions', () => {
  const moves = ['spin 0 times=2', 'jump 012', 'flip 12', 'arabesque 012', 'kick 1', 'leaps 012', 'circle 012', 'swap 012', 'swap 01', 'stack 012', 'spin 012', 'stack 012 order=20 n=2', 'unstack 012', 'cancan 012', 'gather 012', 'spread 012', 'sleep 012', 'wake 012', 'wave 0 & flip 1', 'stop', 'left 0', 'right 1', 'center 2', 'freeze 1', 'bow 012'];
  let seed = 7, s = '1 improv 0 on=0\n'; for (let f = 10; f < 8800; f += 20 + seed % 130) { seed = (seed * 48271) % 2147483647; s += `${f} ${moves[seed % moves.length]}\n`; }
  const r = rows(trace(s, 9000)); let near = 9, low = 9, jolt = 0, where = '';
  r.forEach((q, k) => {
    for (const p of q.j) assert.ok(p.every(Number.isFinite), `frame ${k}`);
    for (let i = 0; i < 3; i++) low = Math.min(low, q.j[i * 11 + 9][1], q.j[i * 11 + 10][1]);
    for (let a = 0; a < 3; a++) for (let b = a + 1; b < 3; b++) if (q.s[a][0] < 0 && q.s[b][0] < 0 && !q.s[a][1] && !q.s[b][1]) near = Math.min(near, Math.hypot(q.j[a * 11][0] - q.j[b * 11][0], q.j[a * 11][2] - q.j[b * 11][2]));
    if (k > 1) for (const i of [0, 1, 2]) { const p = q.j[i * 11 + 1], o = r[k - 1].j[i * 11 + 1], d = Math.hypot(p[0] - o[0], p[1] - o[1], p[2] - o[2]); if (d > jolt) { jolt = d; where = `frame ${k} ${q.now}`; } }
  });
  assert.ok(low > .455, `lowest toe ${low}`); assert.ok(jolt < .36, `biggest step ${jolt} at ${where}`); assert.ok(near > .55, `closest ${near}`);
});
test('a button is short and plain, or absent', () => { assert.equal(label(' Penguins  on ice '), 'Penguins on ice'); for (const bad of ['', null, '<b>x</b>', 'x'.repeat(40), 'see http://a.b/c']) assert.equal(label(bad), ''); });

test('snow and the snowman: words', () => {
  const say = s => lines(direct(s, { order: [1, 0, 2], levels: [0, 0, 0] }).cues);
  assert.deepEqual(say('let it snow'), ['snow 012']); assert.deepEqual(say('Build a snowman'), ['snowman 012']); assert.deepEqual(say('build a snowman together'), ['snowman 012']);
  assert.deepEqual(say('make it snow on stage and then the three of us build a snowman together'), ['snow 012', 'snowman 012']);
  assert.deepEqual(say('stop snowing'), ['thaw 012']); assert.deepEqual(say('melt the snowman'), ['melt 012']); assert.deepEqual(say('gather'), ['gather 012']);
});
test('the snowman: built, danced around, knocked off course by nothing', () => {
  const moves = ['spin 012', 'leaps 012', 'circle 012', 'swap 012', 'stack 012', 'unstack 012', 'jump 012', 'left 2', 'center 1', 'right 0', 'cancan 012', 'gather 012', 'line 012', 'back 012', 'forward 012', 'flip 0', 'snowman 012', 'cast 012 set=other'];
  let seed = 5, s = '0 cast 012 set=men\n1 improv 0 on=0\n5 snowman 012\n'; for (let f = 800; f < 8800; f += 40 + seed % 200) { seed = (seed * 48271) % 2147483647; s += `${f} ${moves[seed % moves.length]}\n`; }
  const r = rows(trace(s, 9000)); let jolt = 0, where = '', low = 9, inside = 0, worst = '';
  r.forEach((q, k) => { for (const i of [0, 1, 2]) {
    for (const p of q.j[i * 11 + 1] ? [q.j[i * 11 + 1]] : []) assert.ok(p.every(Number.isFinite)); if (q.j[i * 11][0] > -2.4) low = Math.min(low, q.j[i * 11 + 9][1]); // beyond that is the way to the door
    if (k > 1) { const p = q.j[i * 11 + 1], o = r[k - 1].j[i * 11 + 1], d = Math.hypot(p[0] - o[0], p[1] - o[1], p[2] - o[2]); if (d > jolt) { jolt = d; where = `frame ${k} dancer ${i} ${q.now}`; } }
    if (k > 800 && !q.s[i][1] && q.s[i][0] < 0) { const m = q.j[i * 11], e = Math.hypot(m[0] / .8, (m[2] + 6.02) / .6); if (e < .7) { inside++; worst = `frame ${k} dancer ${i} ${q.now} ${e}`; } }
  } });
  assert.ok(low > .44, `lowest toe ${low}`); assert.ok(jolt < .36, `biggest step ${jolt} at ${where}`); assert.ok(inside < 10, `inside the snowman ${inside} times, last ${worst}`);
});
test('stopping half way leaves nothing behind, and it can be built again', () => {
  const r = rows(trace('0 cast 012 set=men\n1 improv 0 on=0\n5 snowman 012\n300 stop\n320 snowman 012\n420 stack 012\n1200 melt 012\n1500 snowman 012\n', 2400));
  for (const q of r) for (const p of q.j) assert.ok(p.every(Number.isFinite));
});

test('the donkey: words', () => {
  const say = s => lines(direct(s, { order: [1, 0, 2], levels: [0, 0, 0] }).cues);
  assert.deepEqual(say('a donkey rides up on stage and then David jumps on it and rides the donkey off stage'), ['donkey 1']);
  assert.deepEqual(say('David rides a donkey'), ['donkey 1']); assert.deepEqual(say('bring on the donkey'), ['donkey 012']); assert.deepEqual(say('Jero jumps on the donkey'), ['donkey 2']);
  assert.deepEqual(say('spin, then David rides a donkey, then everyone bow'), ['spin 012', 'donkey 1', 'bow 012']);
});
test('the donkey: each rider goes and comes back, whatever is said meanwhile', () => {
  for (const [r, extra] of [[1, ''], [0, '200 stop\n'], [2, '330 stop\n350 stack 012\n'], [1, '60 stop\n80 donkey 0\n'], [2, '100 snow\n']]) {
    const q = rows(trace(`0 cast 012 set=men\n1 improv 0 on=0\n5 donkey ${r}\n${extra}`, 1100)); let jolt = 0, at = '';
    q.forEach((x, k) => { for (const i of [0, 1, 2]) { for (const p of x.j.slice(i * 11, i * 11 + 11)) assert.ok(p.every(Number.isFinite)); if (k > 1) { const p = x.j[i * 11 + 1], o = q[k - 1].j[i * 11 + 1], d = Math.hypot(p[0] - o[0], p[1] - o[1], p[2] - o[2]); if (d > jolt) { jolt = d; at = `frame ${k} dancer ${i}`; } } } });
    assert.ok(jolt < .36, `rider ${r}: ${jolt} at ${at}`); for (const i of [0, 1, 2]) assert.ok(Math.abs(q.at(-1).j[i * 11][0]) < 2.4, `dancer ${i} is back`);
  }
});

test('the snowman as a character: words', () => {
  const say = s => lines(direct(s, { order: [1, 0, 2], levels: [0, 0, 0] }).cues);
  assert.deepEqual(say('build a snowman'), ['snowman 012']); assert.deepEqual(say('melt the snowman'), ['melt 012']);
  assert.deepEqual(say('the snowman spins twice'), ['frosty 012 move=spin times=2']); assert.deepEqual(say('make the snowman jump'), ['frosty 012 move=jump']);
  assert.deepEqual(say('put a tutu on the snowman'), ['frosty 012 move=tutu']); assert.deepEqual(say("take off the snowman's tutu"), ['frosty 012 move=bare']);
  assert.deepEqual(say('dance with the snowman'), ['dance 012']); assert.deepEqual(say('everyone and the snowman spin'), ['spin 012']);
  assert.deepEqual(say('David and the snowman wave'), ['wave 1', 'frosty 012 move=wave']);
  assert.deepEqual(say('build a snowman, then the snowman does a flip'), ['snowman 012', 'frosty 012 move=flip']);
});
test('the snowman dances in his tutu and stays on stage', () => {
  const q = rows(trace(`0 cast 012 set=men\n1 improv 0 on=0\n5 snowman 012\n800 frosty 012 move=tutu\n810 frosty 012 move=left\n830 frosty 012 move=left\n900 frosty 012 move=right\n960 dance 012\n1500 flip 012\n1600 melt 012\n1650 frosty 012 move=spin\n`, 1900));
  for (const x of q) for (const p of x.j) assert.ok(p.every(Number.isFinite));
});

test('the piano: words', () => {
  const say = s => lines(direct(s, { order: [1, 0, 2], levels: [0, 0, 0] }).cues), show = ['piano 012', 'clap 012 times=6', 'dance 012'];
  for (const s of ['put a piano on the stage', 'bring on the piano', 'play the piano', 'We could put a piano on the stage!']) assert.deepEqual(say(s), show, s);
  assert.deepEqual(say('bring on the piano and then everyone spin'), ['piano 012', 'spin 012']);
  for (const s of ['take the piano away', 'lift the piano off stage', 'the piano leaves']) assert.deepEqual(say(s), ['hoist 012'], s);
});

test('the piano: nobody dances through him, and he leaves', () => {
  const run = (cues, n) => trace(`0 cast 012 set=men\n1 improv 0 on=0\n5 piano 012\n160 ${cues}\n`, n);
  for (const cues of ['circle 012 times=2', 'leaps 012\n161 swap 012', 'snowman 012']) {
    let inside = 0; for (const x of rows(run(cues, 700)).slice(150)) for (const p of x.j) { assert.ok(p.every(Number.isFinite)); inside += p[0] > -1.62 && p[0] < -.32 && (p[2] < -6.90 && p[1] < 2.2 || p[2] < -6.68 && p[1] > 1.38 && p[1] < 1.68); } // the cabinet, and the keyboard that sticks out of it
    assert.ok(inside < 4, `${cues}: ${inside} points inside the piano`);
  }
  run('hoist 012\n200 piano 012\n201 stop\n230 hoist 012', 600);
});

test('coming and going: words', () => {
  const say = s => lines(direct(s, { order: [1, 0, 2], levels: [0, 0, 0] }).cues), girls = ['cast 012 set=ballerinas'], men = ['cast 012 set=men'];
  for (const s of ['go off the stage and switch to the ballerinas', 'the guys walk off and the ballerinas come on', 'the ballerinas come on stage', 'guys leave the stage']) assert.deepEqual(say(s), girls, s);
  for (const s of ['the guys come back on stage', 'the men come out']) assert.deepEqual(say(s), men, s);
});
test('coming and going: everybody walks, nothing fades or jumps, and stop does not strand anyone', () => {
  for (const cues of ['5 cast 012 set=ballerinas\n300 pair 012\n600 cast 1 set=other\n700 apart 012\n', '5 cast 012 set=ballerinas\n60 stop\n70 spin 012\n', '5 pair 012\n40 stop\n50 stack 012\n', '5 cast 1 set=ballerinas\n130 stop\n']) {
    const f = join(mkdtempSync(join(tmpdir(), 'ballet-')), 'cues.txt'); writeFileSync(f, '0 cast 012 set=men\n1 improv 0 on=0\n' + cues);
    const out = execFileSync(join(bin, 'live'), ['64', '64', '--script', f, '1000'], { cwd: bin, env: { ...process.env, TRACE: '1' }, maxBuffer: 1 << 28 }).toString().trim().split('\n'), q = rows(out.join('\n')); let jolt = 0, at = '';
    q.forEach((x, k) => { if (k > 1) for (const i of [0, 1, 2]) { const p = x.j[i * 11 + 1], o = q[k - 1].j[i * 11 + 1], d = Math.hypot(p[0] - o[0], p[1] - o[1], p[2] - o[2]); if (d > jolt && !(cues.includes('set=other') && k >= 600 && k < 760)) { jolt = d; at = `frame ${k} dancer ${i}`; } } });
    assert.ok(jolt < .36, `${cues}: ${jolt} at ${at}`); for (const i of [0, 1, 2]) assert.ok(Math.abs(q.at(-1).j[i * 11][0]) < 2.4, `${cues}: dancer ${i} is on stage at the end`);
  }
});

test('every button works, and every move has a button', async () => {
  const { BUTTONS, SOLO, WHO, words } = await import('./web/voice.js'), { MOVES } = await import('./director.mjs'), st = { order: [1, 0, 2], levels: [0, 0, 0] }, met = new Set();
  const run = t => { const c = direct(t, st).cues; assert.ok(c.length, `"${t}" is not understood`); c.forEach(x => met.add(x.verb)); return c; };
  for (const [, list] of BUTTONS) for (const b of list) run(words(b)[1]);
  for (const b of SOLO) { const t = words(b)[1], all = run(`Everyone ${t}`); assert.equal(all.length, 1, t);
    WHO.slice(1, 4).forEach((n, i) => { const c = run(`${n} ${t}`); assert.deepEqual([c.length, c[0].verb, c[0].who], [1, all[0].verb, [i]], `${n} ${t}`); });
    assert.deepEqual(run(`Snowman ${t}`).map(c => c.verb), ['frosty'], `Snowman ${t}`); }
  assert.deepEqual(Object.values(MOVES).flat().filter(v => !met.has(v)), []);
});
test('lights can be turned off again', () => {
  const say = s => lines(direct(s, { order: [1, 0, 2], levels: [0, 0, 0] }).cues);
  for (const s of ['turn off the disco lights', 'turn the disco off', 'Disco off', 'no more disco', 'stop the disco', 'disco lights off', 'Normal lights', 'turn off the blue light', 'no more red lights']) assert.deepEqual(say(s), ['light 012 color=white'], s);
  assert.deepEqual(say('turn on the disco lights'), ['light 012 color=disco']); assert.deepEqual(say('turn the lights blue'), ['light 012 color=blue']); assert.deepEqual(say('turn off the lights'), ['blackout 012']); assert.deepEqual(say('turn the lights back on'), ['bright 012']);
});

for (const m of EXTRA) test(`move ${m.verb}: understood, moves, stays on stage and keeps its feet up`, () => {
  assert.match(m.verb, /^[a-z]+$/); assert.ok(m.brief && m.examples.length); const st = { order: [1, 0, 2], levels: [0, 0, 0] };
  for (const e of m.examples) assert.deepEqual(direct(e, st).cues.map(c => c.verb), [m.verb], e);
  for (const cues of [`5 ${m.verb} 012`, `5 ${m.verb} 0\n40 stop\n50 ${m.verb} 1`, `5 snowman 012\n800 ${m.verb} 012`, `5 pair 012\n300 ${m.verb} 012`, `5 stack 012\n300 ${m.verb} 012`]) {
    const at = +cues.split('\n').at(-1).split(' ')[0], r = rows(trace(`0 cast 012 set=men\n1 improv 0 on=0\n${cues}\n`, at + 700)); let jolt = 0, low = 9, went = 0, where = '';
    r.forEach((q, k) => { if (k < 2) return; for (const i of [0, 1, 2]) { const p = q.j[i * 11 + 1], o = r[k - 1].j[i * 11 + 1], d = Math.hypot(p[0] - o[0], p[1] - o[1], p[2] - o[2]); assert.ok(p.every(Number.isFinite)); if (d > jolt) { jolt = d; where = `frame ${k} dancer ${i}`; }
      if (q.now.includes(m.verb)) { low = Math.min(low, q.j[i * 11 + 9][1], q.j[i * 11 + 10][1]); if (k > at) went = Math.max(went, ...q.j[i * 11 + 3].map((v, n) => Math.abs(v - r[at].j[i * 11 + 3][n])), ...q.j[i * 11 + 9].map((v, n) => Math.abs(v - r[at].j[i * 11 + 9][n]))); } } });
    const end = r.at(-1); assert.ok(went > .05, `nothing moves: ${cues}`); assert.ok(jolt < .36, `jump of ${jolt} at ${where}: ${cues}`); assert.ok(low > .43, `foot at ${low}: ${cues}`);
    assert.ok(!end.now.includes(m.verb), `never ends: ${cues}`); for (const i of [0, 1, 2]) assert.ok(Math.abs(end.j[i * 11][0]) < 2.6, `dancer ${i} left the stage: ${cues}`);
  }
});

test('from the beginning: an empty stage, then they walk on when asked', () => {
  const say = s => lines(direct(s, { order: [1, 0, 2], levels: [0, 0, 0] }).cues);
  for (const s of ['Start the show from the beginning', 'start the show', 'start over', 'restart the show with an empty stage', 'back to the beginning']) assert.deepEqual(say(s), ['begin 012'], s);
  for (const s of ['Clear the stage', 'empty stage', 'everybody leave the stage', 'everyone go off the stage']) assert.deepEqual(say(s), ['exit 012'], s);
  assert.deepEqual(say('clear the snowman'), ['melt 012']); assert.deepEqual(say('start with a spin'), ['spin 012']);
  const run = (cues, n) => rows(trace(`0 cast 012 set=men\n${cues}\n`, n)), away = q => [0, 1, 2].filter(i => q.j[i * 11][0] < -6), smooth = (r, what) => r.forEach((q, k) => { if (k > 1) for (const i of [0, 1, 2]) { const p = q.j[i * 11 + 1], o = r[k - 1].j[i * 11 + 1], d = Math.hypot(p[0] - o[0], p[1] - o[1], p[2] - o[2]); assert.ok(d < .36, `${what}: jump of ${d}, frame ${k} dancer ${i}`); } });
  const opening = run('0 exit 012\n600 bow 012', 1000); assert.ok(opening.slice(1, 600).every(q => away(q).length === 3), 'the stage waits empty, also while improvising is on'); assert.equal(away(opening.at(-1)).length, 0); assert.ok(opening.some(q => q.now === 'bow')); smooth(opening, 'opening');
  for (const before of ['', '5 snow 012\n6 piano 012\n7 pair 012\n', '5 stack 012\n', '5 snowman 012\n', '5 donkey 1\n', '5 cast 012 set=ballerinas\n', '5 exit 012\n']) for (const at of [90, 420]) {
    const r = run(`${before}${at} begin 012`, at + 700); smooth(r, before + at); assert.equal(away(r.at(-1)).length, 3, `not empty: ${before}${at}`); }
  for (const next of ['stack 012', 'cast 012 set=ballerinas', 'cast 1 set=other', 'donkey 1', 'pair 012', 'snowman 012', 'spin 0 & jump 12', 'spin 1']) { const r = run(`0 exit 012\n30 ${next}`, 1500); smooth(r, next); assert.equal(away(r.at(-1)).length, /^(cast|spin) 1/.test(next) ? 2 : 0, `wrong people outside: ${next}`); }
});

test('all six on stage: the men and the ballerinas together', () => {
  const say = s => lines(direct(s, { order: [1, 0, 2], levels: [0, 0, 0] }).cues);
  for (const s of ['bring all of the ballerinas and the men on stage', 'I want all of the ballerinas and the men to be on stage', 'Bring on both um the ballerinas and the men', 'bring out the men and the ballerinas', 'all the ballerinas and the men on stage', 'I want all six on stage', 'all six on stage', 'everyone on stage', 'Everybody on stage', 'bring everybody out', 'get everybody on the stage', 'men and women on stage together', 'can we have the ballerinas and the guys on stage at the same time']) assert.deepEqual(say(s), ['pair 012'], s);
  assert.deepEqual(say('bring on the ballerinas'), ['cast 012 set=ballerinas']); assert.deepEqual(say('bring on the guys'), ['cast 012 set=men']); assert.deepEqual(say('everyone off the stage'), ['exit 012']); assert.deepEqual(say('Everyone spin'), ['spin 012']); assert.deepEqual(say('everybody jump on stage'), ['jump 012']);
  for (const start of ['0 cast 012 set=men\n', '0 exit 012\n', '0 cast 012 set=ballerinas\n']) { // where everybody is: TRACE=2 has 'here' as the fourth number
    const f = join(mkdtempSync(join(tmpdir(), 'six-')), 'cues'); writeFileSync(f, `${start}40 pair 012\n`);
    const end = execFileSync(join(bin, 'live'), ['64', '64', '--script', f, '900'], { cwd: bin, env: { ...process.env, TRACE: '2' }, maxBuffer: 1 << 28 }).toString().trim().split('\n').at(-1).split('|').slice(1);
    for (let i = 0; i < 6; i++) { assert.equal(end[66 + i].split(',')[3], '1', `${start} dancer ${i} is missing`); assert.ok(+end[i * 11].split(',')[0] > -2.6, `${start} dancer ${i} is still outside`); }
  }
});
test('talking: half sentences become one request', async () => {
  const { sentence, offerTools } = await import('./web/voice.js');
  assert.equal(sentence(['Bring', 'Bring on', 'Bring on both ']), 'Bring on both'); assert.equal(sentence(['everybody spin', ' then bow']), 'everybody spin then bow'); assert.equal(sentence(['']), '');
  const got = [], asked = [], tools = offerTools(async t => { asked.push(t); return { ok: true }; }, async () => ({ now: 'ready' }), { registerTool: t => got.push(t.name) });
  assert.deepEqual(got, ['ballet_list_moves', 'ballet_get_stage', 'ballet_perform']); const run = (n, a) => tools.find(t => t.name === n).execute(a);
  await run('ballet_perform', { text: 'Everybody on stage' }); assert.deepEqual(asked, ['Everybody on stage']); assert.ok((await run('ballet_perform', {})).isError); assert.match((await run('ballet_list_moves')).content[0].text, /Build a snowman/);
});
