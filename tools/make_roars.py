#!/usr/bin/env python3
"""Synthesise the calls nobody recorded for us: rhino, hippo, giraffe and the eight dinosaurs.

Each is a throat (a rough pulse train through moving formants) plus breath, written like the other calls as 8-bit
mu-law at 11025 Hz in sounds/animals, with its steady pitch in roots.json, so that it plays in tune on the keys.

    python3 tools/make_roars.py [preview_dir]"""
import json
import math
import sys
import wave
from pathlib import Path

import numpy as np

SR = 44100
OUT = Path(__file__).resolve().parent.parent / "sounds" / "animals"


def line(points, n):
    """a curve through (part of the call, value) points"""
    return np.interp(np.linspace(0, 1, n), [p[0] for p in points], [p[1] for p in points])


def formant(x, freq, width):
    """a resonance whose frequency moves through the call (a two-pole filter, 32 samples at a time)"""
    y, a, b = np.zeros(len(x)), 0.0, 0.0
    r = math.exp(-math.pi * width / SR)
    for i in range(0, len(x), 32):
        c = 2 * r * math.cos(2 * math.pi * freq[i] / SR)
        for k in range(i, min(i + 32, len(x))):
            a, b = x[k] * (1 - r) * 2 + c * a - r * r * b, a
            y[k] = a
    return y


def call(seconds, root, pitch, loud, formants, rough=0.0, rasp=30.0, breath=0.1, sub=0.0, drive=2.0, seed=1):
    """root: MIDI note of the steady part; pitch: semitones around it; loud: envelope; formants: (curve, width, level);
    rough: how deep the growl at rasp Hz; sub: how much of the octave below; breath: noise in the throat"""
    n, rng = int(seconds * SR), np.random.default_rng(seed)
    wander = np.interp(np.arange(n), np.arange(0, n + 400, 400), rng.normal(0, 1, n // 400 + 2))
    hz = 440 * 2 ** ((root - 69 + line(pitch, n) + .12 * wander * (1 + 2 * rough)) / 12)
    phase = np.cumsum(hz) / SR
    pulse = 1 - 2 * (phase % 1) + sub * (1 - 2 * ((phase / 2) % 1))
    noise = rng.normal(0, 1, n)
    flutter = np.cumsum(rasp * (1 + .25 * wander)) / SR
    growl = 1 - rough * (.5 + .5 * np.sin(2 * np.pi * flutter)) ** 2
    throat = (pulse * growl + breath * noise * (.4 + .6 * growl)) * line(loud, n)
    x = sum(level * formant(throat, line(curve, n), width) for curve, width, level in formants)
    x = np.tanh(drive * x / np.abs(x).max())
    return x / np.abs(x).max()


def join(*parts):
    """calls after each other, with (gap seconds, level)"""
    out = [np.concatenate([np.zeros(int(gap * SR)), level * x]) for x, gap, level in parts]
    return np.concatenate(out)


SNAP = [(0, 0), (.04, 1), (.6, .85), (1, 0)]
CALLS = {}
# hippo: one long honk, then the famous wheezy laugh, ho ho ho
ho = [([(0, 420), (.3, 520), (1, 380)], 90, 1.0), ([(0, 900), (1, 760)], 130, .7), ([(0, 2100), (1, 1900)], 250, .25)]
CALLS["hippo"] = 50, join((call(.5, 50, [(0, -2), (.15, 0), (.8, 0), (1, -2)], [(0, 0), (.08, 1), (.7, .9), (1, 0)], ho, .35, 24, .08, .5), 0, 1),
                          *[(call(.15, 50, [(0, 1), (.4, 0), (1, -1)], SNAP, ho, .3, 24, .1, .5, seed=k), .045, .95 - .13 * k) for k in range(1, 4)])
# rhino: two quick puffs through the nose, then a grumbling bellow
nose = [([(0, 700), (1, 500)], 260, 1.0), ([(0, 1700), (1, 1300)], 420, .8)]
grunt = [([(0, 360), (.4, 480), (1, 340)], 90, 1.0), ([(0, 1050), (.4, 1250), (1, 950)], 150, .6), ([(0, 2300), (1, 2100)], 260, .3)]
CALLS["rhino"] = 52, join((call(.13, 52, [(0, 0), (1, 0)], SNAP, nose, .5, 45, 3.0, seed=4), 0, .75),
                          (call(.62, 52, [(0, -3), (.2, 0), (.75, 0), (1, -4)], [(0, 0), (.08, 1), (.7, .85), (1, 0)], grunt, .5, 28, .3, .4), .03, 1))
# T. rex: the biggest: opens up into a wide, rough roar and sinks to a growl
wide = [([(0, 380), (.2, 760), (.6, 700), (1, 380)], 110, 1.0), ([(0, 950), (.2, 1450), (.6, 1300), (1, 850)], 170, .8),
        ([(0, 2200), (.2, 2900), (1, 2100)], 320, .5)]
CALLS["trex"] = 53, call(1.25, 53, [(0, -5), (.12, 0), (.62, 0), (1, -7)], [(0, 0), (.05, .8), (.15, 1), (.6, .9), (1, 0)], wide, .62, 33, .55, .7, 3.2)
# Spinosaurus: higher and hollow, a trumpet of a call down its long snout
hollow = [([(0, 520), (.25, 640), (1, 500)], 60, 1.0), ([(0, 1250), (.25, 1750), (.7, 1600), (1, 1150)], 110, .9), ([(0, 3000), (1, 2700)], 300, .35)]
CALLS["spino"] = 60, call(1.05, 60, [(0, -4), (.1, 1), (.2, 0), (.7, 0), (1, -5)], [(0, 0), (.05, .9), (.2, 1), (.65, .85), (1, 0)], hollow, .4, 41, .3, .3, 2.6, 7)
# Allosaurus: two sharp barks, the second longer
bark = [([(0, 520), (.25, 880), (1, 520)], 120, 1.0), ([(0, 1200), (.25, 1700), (1, 1100)], 190, .8), ([(0, 2600), (1, 2400)], 320, .5)]
CALLS["allo"] = 57, join((call(.26, 57, [(0, -3), (.2, 0), (.8, 0), (1, -2)], SNAP, bark, .5, 38, .45, .5, 3.0, 2), 0, .9),
                         (call(.6, 57, [(0, -3), (.12, 0), (.7, 0), (1, -5)], [(0, 0), (.05, 1), (.6, .9), (1, 0)], bark, .55, 36, .45, .5, 3.0, 3), .06, 1))
# Triceratops: a low, round bellow through the nose, half cow and half horn
low = [([(0, 300), (.35, 430), (1, 300)], 60, 1.0), ([(0, 760), (.35, 980), (1, 740)], 100, .7), ([(0, 1900), (1, 1800)], 260, .25)]
CALLS["trike"] = 55, call(1.1, 55, [(0, -4), (.2, 0), (.75, 0), (1, -3)], [(0, 0), (.1, .9), (.35, 1), (.7, .9), (1, 0)], low, .25, 26, .12, .35, 1.8, 9)

# Brachiosaurus: a long, deep, singing call, like a whale on land
sing = [([(0, 210), (.3, 340), (.7, 300), (1, 200)], 45, 1.0), ([(0, 560), (.3, 820), (1, 520)], 80, .75), ([(0, 1500), (.3, 1750), (1, 1400)], 200, .3)]
CALLS["brachio"] = 48, call(1.25, 48, [(0, -5), (.2, 0), (.5, 0), (.62, 2), (.72, 0), (1, -5)], [(0, 0), (.08, .9), (.4, 1), (.75, .9), (1, 0)], sing, .15, 22, .1, .4, 1.7, 11)


def whip(seconds):
    """a tail swung through the air, faster and faster, then the crack"""
    n, rng = int(seconds * SR), np.random.default_rng(5)
    u = np.linspace(0, 1, n)
    swish = formant(rng.normal(0, 1, n), 300 + 1700 * u ** 3, 260) * u ** 3
    crack = np.zeros(n)
    k = int(.72 * n)
    crack[k:] = rng.normal(0, 1, n - k) * np.exp(-np.arange(n - k) / SR * 45)
    swish[k:] = 0
    return .45 * swish / np.abs(swish).max() + crack / np.abs(crack).max()


# Diplodocus: a soft moo, and then its tail cracks like a whip
CALLS["diplo"] = 52, join((call(.62, 52, [(0, -3), (.2, 0), (.8, 0), (1, -2)], [(0, 0), (.08, 1), (.75, .85), (1, 0)], sing, .12, 20, .1, .3, 1.6, 12), 0, .85),
                          (whip(.42), .0, 1))
# Pteranodon: two hoarse screeches high over the sea
screech = [([(0, 1100), (.3, 1700), (1, 1200)], 160, 1.0), ([(0, 2300), (.3, 3100), (1, 2400)], 300, .9), ([(0, 4100), (1, 3900)], 500, .4)]
CALLS["ptero"] = 74, join((call(.24, 74, [(0, -3), (.25, 0), (.7, 0), (1, -4)], SNAP, screech, .55, 62, .5, .2, 2.4, 13), 0, .85),
                          (call(.42, 74, [(0, -3), (.12, 0), (.7, 0), (1, -6)], [(0, 0), (.06, 1), (.6, .9), (1, 0)], screech, .6, 58, .55, .2, 2.4, 14), .04, 1))
# Quetzalcoatlus: as tall as a giraffe: it claps its great beak like a stork, then croaks
beak = [([(0, 900), (1, 800)], 120, 1.0), ([(0, 2300), (1, 2200)], 260, .8)]
croak = [([(0, 480), (.3, 640), (1, 460)], 100, 1.0), ([(0, 1150), (.3, 1500), (1, 1050)], 170, .8), ([(0, 2500), (1, 2400)], 320, .4)]
CALLS["quetz"] = 59, join(*[(call(.03, 59, [(0, 0), (1, 0)], [(0, 1), (.3, .5), (1, 0)], beak, 0, 30, 3.0, seed=20 + k), .022, .55 + .08 * k) for k in range(5)],
                          (call(.55, 59, [(0, -3), (.12, 0), (.7, 0), (1, -5)], [(0, 0), (.06, 1), (.6, .9), (1, 0)], croak, .65, 44, .4, .4, 2.6, 21), .02, 1))
# giraffe: a low hum through the nose, with a little lift at the end
hum = [([(0, 260), (.5, 330), (1, 300)], 50, 1.0), ([(0, 820), (1, 900)], 90, .4), ([(0, 1900), (1, 2000)], 220, .16)]
CALLS["giraffe"] = 55, call(.85, 55, [(0, -2), (.18, 0), (.7, 0), (1, 3)], [(0, 0), (.1, 1), (.7, .9), (1, 0)], hum, .1, 24, .06, .25, 1.4, 22)


def main(preview=None):
    roots = json.loads((OUT / "roots.json").read_text())
    for name, (root, x) in CALLS.items():
        spectrum = np.fft.rfft(x)                              # to 11025 Hz: nothing above 5 kHz, then every fourth sample
        f = np.fft.rfftfreq(len(x), 1 / SR)
        spectrum *= np.clip((5200 - f) / 400, 0, 1) * np.clip((f - 90) / 60, 0, 1)
        y = np.fft.irfft(spectrum, len(x))[::4]
        y *= .98 / np.abs(y).max()
        code = np.round(np.sign(y) * np.log1p(255 * np.abs(y)) / np.log(256) * 127).astype(np.int8)
        (OUT / f"{name}.mulaw").write_bytes(code.tobytes())
        roots[name] = {"root": float(root), "voiced": 1.0}
        if preview:
            with wave.open(str(Path(preview) / f"{name}.wav"), "wb") as w:
                w.setnchannels(1), w.setsampwidth(2), w.setframerate(11025)
                w.writeframes((y * 32000).astype(np.int16).tobytes())
        print(f"{name:6} {len(y) / 11025:.2f} s {len(y)} B, note {root}")
    (OUT / "roots.json").write_text(json.dumps(roots, indent=1, sort_keys=True) + "\n")


if __name__ == "__main__":
    main(*sys.argv[1:])
