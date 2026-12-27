#!/usr/bin/env python3
"""Makes piano.mp3: the announcer's line, then an original 20 s rag that starts 5 s after the cue, when the piano on stage starts to play.
Run voice/record.sh first (it records pianocall). Needs numpy and ffmpeg."""
import subprocess, numpy as np
from pathlib import Path
here = Path(__file__).resolve().parent; R = 44100; START, BEAT = 5.0, .5
out = np.zeros(int(R * 27.5)); rng = np.random.default_rng(4)
def note(t, midi, dur, vol):
    f = 440 * 2 ** ((midi - 69) / 12); n = int(R * (dur + .5)); x = np.arange(n) / R; s = np.zeros(n)
    for k in range(1, 11):
        fk = k * f * (1 + .00035 * k * k) ** .5
        if fk > 12000: break
        for d in (-.0009, .0012): s += np.sin(2 * np.pi * fk * (1 + d) * x + rng.random() * 6) * np.exp(-x * (1.5 + .75 * k + f / 500)) / k ** 1.25
    s += rng.normal(size=n) * np.exp(-x * 190) * .25
    s *= np.minimum(1, x / .003) * np.where(x < dur, 1, np.exp(-(x - dur) * 16)); i = int(R * t); s = s[:len(out) - i]; out[i:i + len(s)] += s * vol
C, A7, D7, G7, F, E7 = (48, 64, 67, 72), (45, 61, 67, 69), (50, 60, 66, 69), (43, 59, 65, 67), (41, 60, 65, 69), (40, 62, 68, 71)
bars = [C, A7, D7, G7, C, E7, F, G7]  # the left hand strides: a low note, then a chord
for b, c in enumerate(bars):
    for q in range(4):
        t = START + (b * 4 + q) * BEAT
        if q % 2 == 0: note(t, c[0] - (12 if q == 0 else 5), .42, .30); note(t, c[0] if q == 0 else c[0] + 7, .42, .16)
        else: [note(t, m, .20, .11) for m in c[1:]]
# the right hand, in sixteenths of a bar (beat = 4): position, note, length
tune = [[(0, 76, 2), (2, 79, 2), (4, 84, 3), (7, 79, 3), (10, 76, 2), (12, 79, 4)], [(0, 73, 2), (2, 76, 2), (4, 81, 3), (7, 79, 3), (10, 76, 2), (12, 73, 4)],
        [(0, 74, 2), (2, 78, 2), (4, 81, 3), (7, 84, 3), (10, 81, 2), (12, 78, 4)], [(0, 79, 2), (2, 77, 2), (4, 74, 3), (7, 71, 3), (10, 74, 2), (12, 77, 4)],
        [(0, 76, 1), (1, 77, 1), (2, 78, 1), (3, 79, 4), (7, 84, 3), (10, 79, 2), (12, 88, 4)], [(0, 86, 3), (3, 83, 3), (6, 80, 2), (8, 83, 3), (11, 80, 3), (14, 76, 2)],
        [(0, 77, 2), (2, 81, 2), (4, 84, 3), (7, 81, 3), (10, 77, 2), (12, 80, 4)], [(0, 79, 2), (2, 83, 2), (4, 86, 3), (7, 83, 3), (10, 81, 2), (12, 83, 4)]]
for b, bar in enumerate(tune):
    for p, m, l in bar: t = START + (b * 4 + p / 4) * BEAT; note(t, m, l * BEAT / 4, .24); l >= 3 and note(t, m - 12, l * BEAT / 4, .12)
for i, m in enumerate([72, 76, 79, 84, 88, 91, 96]): note(START + 16 + i * .125, m, .3, .2)  # a run up, a rest, and the last two chords
for t, ms in ((18.0, (43, 55, 65, 71, 74, 79)), (19.0, (36, 48, 64, 67, 72, 84))): [note(START + t, m, .8, .17) for m in ms]
wet = out.copy()
for d, g in ((.031, .16), (.047, .12), (.083, .08)): k = int(R * d); wet[k:] += out[:-k] * g
wet *= .55 / np.abs(wet).max()
call = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', here / 'pianocall.mp3', '-f', 'f32le', '-ac', '1', '-ar', str(R), '-'], capture_output=True, check=True).stdout, 'f4')
print(f'line {len(call) / R:.1f} s'); assert len(call) < R * START, 'the line runs into the music'
wet[:len(call)] += call
subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ac', '1', '-ar', str(R), '-i', '-', '-b:a', '128k', here / 'piano.mp3'], input=np.clip(wet, -1, 1).astype('f4').tobytes(), check=True)
