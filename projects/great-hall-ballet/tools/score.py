#!/usr/bin/env python3
"""Original music-box waltz for the film: 30 s, 90 bpm in three, timed to the choreography. Writes out/score.wav."""
import array, math, random, wave
from pathlib import Path

RATE, LENGTH, BEAT = 44100, 30.0, 2 / 3
L, R = (array.array("d", bytes(8 * int(RATE * LENGTH))) for _ in range(2))
NAMES = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)
rnd = random.Random(9)


def hz(n):
    return 440 * 2 ** ((NAMES[n[0]] + n.count("#") + 12 * int(n[-1]) - 57) / 12)


def note(at, n, gain, kind, hold=1.0, pan=0.0):
    f = hz(n)
    parts, decay, attack = {
        "box": (((1, 1), (2.0, .22), (3.01, .20), (5.42, .09)), 1.5, .002),
        "pluck": (((1, 1), (2, .45), (3, .22), (4, .1)), 5.5, .003),
        "bass": (((1, 1), (2, .5), (3, .16)), 3.2, .006),
        "pad": (((1, 1), (1.004, .8), (2, .42), (3.006, .20), (4, .09)), 0, .35)}[kind]
    size = hold + .7 if kind == "pad" else min(4.0, 6 / decay)
    a, b = gain * math.cos((pan + 1) * math.pi / 4), gain * math.sin((pan + 1) * math.pi / 4)
    start, total = int(at * RATE), int(size * RATE)
    waves = [(2 * math.pi * f * r / RATE, g, decay * (1 + .35 * (r - 1)) / RATE) for r, g in parts if f * r < 16000]
    for i in range(min(total, len(L) - start)):
        t = i / RATE
        env = min(1, t / attack) * min(1, (size - t) / (.7 if kind == "pad" else .05))
        v = env * sum(g * math.sin(w * i) * math.exp(-d * i) for w, g, d in waves)
        L[start + i] += a * v
        R[start + i] += b * v


def bar(n, beat=0.0):
    return (3 * n + beat) * BEAT


# Harmony per bar: bass, then the two off-beat chord tones and a pad.
CHORDS = {0: "D2 A3 D4 F#4", 1: "D2 A3 D4 F#4", 2: "A2 A3 C#4 E4", 3: "D2 A3 D4 F#4", 4: "B2 B3 D4 F#4", 5: "G2 B3 D4 G4",
          6: "E2 B3 E4 G4", 7: "A2 A3 C#4 G4", 8: "D2 A3 D4 F#4", 9: "G2 B3 D4 G4", 10: "E2 B3 E4 G4", 11: "A2 A3 C#4 G4",
          12: "D2 A3 D4 F#4", 13: "G2 B3 D4 G4", 14: "D2 A3 D4 F#4"}
for n, c in CHORDS.items():
    bass, *tones = c.split()
    loud = .4 if n < 3 or n in (6, 7) else 1
    for t in tones:
        note(bar(n), t, .021 * (.6 + .4 * loud) * (1.35 if n >= 8 else 1), "pad", 3 * BEAT, rnd.uniform(-.6, .6))
    if n >= 3 and n != 14:
        note(bar(n), bass, .15 * loud, "bass")
        for beat in (1, 2):
            for t in tones[1:]:
                note(bar(n, beat), t, .038 * loud, "pluck", pan=.25)
# Bar 1: one note as each spotlight comes on. Then the tune.
TUNE = [(1, 0, "D5"), (1, 1, "F#5"), (1, 2, "A5"), (2, 0, "C#6"), (2, 2, "A5"),
        (3, 0, "F#5"), (3, 1, "A5"), (3, 2, "D6"), (4, 0, "C#6"), (4, 1.5, "B5"), (4, 2, "F#5"),
        (5, 0, "G5"), (5, 1, "B5"), (5, 2, "D6"), (5, 2.5, "E6"),
        (7, 1, "A5"), (7, 2, "C#6"), (7, 2.5, "E6"),
        (8, 0, "F#6"), (8, .5, "E6"), (8, 1, "D6"), (8, 1.5, "A5"), (8, 2, "D6"), (8, 2.5, "F#6"),
        (9, 0, "G6"), (9, .5, "F#6"), (9, 1, "E6"), (9, 1.5, "D6"), (9, 2, "B5"),
        (10, 0, "E6"), (10, 1, "G6"), (10, 2, "F#6"), (11, 0, "E6"), (11, 1, "C#6"), (11, 1.5, "D6"), (11, 2, "E6"),
        (12, 0, "F#6"), (12, 1.5, "E6"), (12, 2, "D6"), (13, 0, "B5"), (13, 1, "D6"), (13, 2, "G6"),
        (14, 0, "F#6"), (14, .5, "A6"), (14, 1, "D7")]
for n, b, name in TUNE:
    note(bar(n, b), name, .13 if n > 2 else .11, "box", pan=-.12)
    if n >= 8 and b == int(b):
        note(bar(n, b), name[:-1] + str(int(name[-1]) - 1), .045, "box", pan=.2)
# Each string letting go (frames in d.hpp), the gold one last.
for frame, name in ((300, "B5"), (306, "G5"), (318, "E6"), (332, "B6"), (346, "E7")):
    note(frame / 24, name, .10 if frame < 340 else .15, "pluck", pan=rnd.uniform(-.5, .5))
    note(frame / 24, name, .05 if frame < 340 else .10, "box")

peak = max(max(map(abs, L)), max(map(abs, R)))
out = Path(__file__).resolve().parent.parent / "out/score.wav"
out.parent.mkdir(exist_ok=True)
pcm = array.array("h")
for i in range(len(L)):
    fade = min(1, (len(L) - i) / (RATE * 1.2))
    pcm.append(int(24000 * fade * L[i] / peak))
    pcm.append(int(24000 * fade * R[i] / peak))
with wave.open(str(out), "wb") as w:
    w.setnchannels(2), w.setsampwidth(2), w.setframerate(RATE)
    w.writeframes(pcm.tobytes())
print(out, "peak before scaling", round(peak, 2))
