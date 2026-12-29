#!/usr/bin/env python3
"""Cut the spoken names into 4-bit IMA ADPCM clips at 8 kHz for the firmware.

sounds/voice/names.json lists every name in the firmware's order; sounds/voice/<bank>/<name>.flac says it (or
.wav, .mp3 or .m4a: your own recording, say; a recording wins over the FLAC). Usage:
    python3 tools/make_voice.py [preview_dir]       # writes app/voice_gen.h and app/voice_index_gen.h
"""
import json
import subprocess
import sys
import wave
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
SRC, APP = ROOT / "sounds" / "voice", ROOT / "app"
OWN = (".wav", ".m4a", ".mp3", ".flac")      # the first there is used
RATE = 8000
TEMPO = 1.1          # spoken 10% faster (pitch kept): saves flash; lower rates cost the S and SH sounds
FLOOR = 0.03         # a word starts where it rises above 3% of its peak (was 1%)
TAIL_FLOOR = 0.01    # and ends below 1%: a soft last P, K or SH ("sheep", "chick", "fish") stays
MAX_GAP = 0.08       # pauses inside a name (between words) shortened to this many seconds
STEPS = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
         107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
         876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
         5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
         27086, 29794, 32767]
INDEX = [-1, -1, -1, -1, 2, 4, 6, 8]


def decode(path, rate, filters=None):
    cmd = ["ffmpeg", "-loglevel", "error", "-i", str(path), "-ac", "1", "-ar", str(rate)]
    if filters:
        cmd += ["-af", filters]
    return np.frombuffer(subprocess.run(cmd + ["-f", "f32le", "-"], capture_output=True, check=True).stdout, np.float32)


def resample(x, rate_in, rate_out):
    af = "highpass=f=110,lowpass=f=3700" + (f",atempo={TEMPO}" if TEMPO != 1 else "")
    p = subprocess.run(["ffmpeg", "-loglevel", "error", "-f", "f32le", "-ar", str(rate_in), "-ac", "1", "-i", "-",
                        "-af", af, "-ar", str(rate_out), "-f", "f32le", "-"],
                       input=x.astype(np.float32).tobytes(), capture_output=True, check=True)
    return np.frombuffer(p.stdout, np.float32)


def trim(x, sr):
    """keep the spoken word: the loud run around the peak (gaps under 0.2 s bridged), widened while still audible"""
    hop = sr // 200
    rms = np.array([np.sqrt(np.mean(x[i:i + hop] ** 2)) for i in range(0, len(x) - hop, hop)])
    top = int(rms.argmax())
    loud = rms > rms.max() * 0.06
    gap = 40
    lo = hi = top
    while True:
        nxt = [j for j in range(lo - 1, max(-1, lo - gap - 1), -1) if loud[j]]
        if not nxt: break
        lo = nxt[0]
    while True:
        nxt = [j for j in range(hi + 1, min(len(rms), hi + gap + 1)) if loud[j]]
        if not nxt: break
        hi = nxt[0]
    while lo > 0 and rms[lo - 1] > rms.max() * FLOOR: lo -= 1
    while hi + 1 < len(rms) and rms[hi + 1] > rms.max() * TAIL_FLOOR: hi += 1
    a = max(0, lo * hop - int(sr * .01))
    b = min(len(x), (hi + 1) * hop + int(sr * .03))
    y = x[a:b].copy()
    # shorten the silent runs between words to MAX_GAP, joined with a 5 ms crossfade
    quiet = rms[lo:hi + 1] < rms.max() * FLOOR       # near silence only: a soft S or F stays
    keep, xf, i = [], int(sr * .005), 0
    while i < len(quiet):
        j = i
        while j < len(quiet) and quiet[j] == quiet[i]: j += 1
        if quiet[i] and i > 0 and j < len(quiet) and (j - i) * hop > MAX_GAP * sr:   # inside the name only
            keep.append((i * hop + int(MAX_GAP * sr / 2) + lo * hop - a, j * hop - int(MAX_GAP * sr / 2) + lo * hop - a))
        i = j
    for s0, e0 in reversed(keep):
        fade = np.linspace(1, 0, xf)
        y[s0 - xf:s0] = y[s0 - xf:s0] * fade + y[e0 - xf:e0] * (1 - fade)
        y = np.concatenate([y[:s0], y[e0:]])
    fi, fo = int(sr * .004), int(sr * .03)
    y[:fi] *= np.linspace(0, 1, fi)
    y[-fo:] *= np.linspace(1, 0, fo)
    return y / max(1e-6, np.abs(y).max()) * 0.92


def adpcm(x):
    pcm = np.clip(np.round(x * 32767), -32768, 32767).astype(int)
    pred, idx, out, dec = 0, 0, [], []
    for s in pcm:
        step = STEPS[idx]
        diff = s - pred
        code = 8 if diff < 0 else 0
        diff = abs(diff)
        delta = step >> 3
        if diff >= step: code |= 4; diff -= step; delta += step
        step >>= 1
        if diff >= step: code |= 2; diff -= step; delta += step
        step >>= 1
        if diff >= step: code |= 1; delta += step
        pred = max(-32768, min(32767, pred - delta if code & 8 else pred + delta))
        idx = max(0, min(88, idx + INDEX[code & 7]))
        out.append(code)
        dec.append(pred)
    if len(out) & 1:
        out.append(0)
    packed = bytes(out[i] | (out[i + 1] << 4) for i in range(0, len(out), 2))
    return packed, np.array(dec, np.int16)


def main(preview=None):
    data, clips, names, first = bytearray(), [], [], []
    for bank, rows in json.loads((SRC / "names.json").read_text()).items():
        first.append((bank, len(clips)))
        for key, word, *_ in rows:
            if bank == "prompts":
                first.append((key, len(clips)))
            take = next((p for p in (SRC / bank / (key + end) for end in OWN) if p.exists()), None)
            if take is None:
                sys.exit(f"no recording of {bank}/{key} ({word})")
            y = resample(trim(decode(take, 44100), 44100), 44100, RATE)
            packed, dec = adpcm(y / max(1e-6, np.abs(y).max()) * 0.92)
            clips.append((len(data), len(y)))
            names.append(f"{key} {word}")
            data += packed
            if preview:
                Path(preview).mkdir(parents=True, exist_ok=True)
                with wave.open(str(Path(preview) / f"{bank}-{key}.wav"), "wb") as w:
                    w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE); w.writeframes(dec.tobytes())
    made = "/* generated by tools/make_voice.py from sounds/voice"
    index = [f"{made}: where each bank's names start */"] + [f"#define VOICE_{b.upper()} {n}" for b, n in first]
    (APP / "voice_index_gen.h").write_text("\n".join(index) + "\n")
    out = [f"{made}: spoken names, 4-bit IMA ADPCM at {RATE} Hz */", f"#define VOICE_RATE {RATE}",
           f"#define VOICE_CLIPS {len(clips)}", f"static const uint8_t voice_data[{len(data)}] = {{"]
    out += ["    " + ",".join(str(b) for b in data[i:i + 32]) + "," for i in range(0, len(data), 32)]
    out += ["};", "/* each clip: its first byte in voice_data and its length in samples (two per byte) */",
            "static const uint32_t voice_clips[VOICE_CLIPS][2] = {"]
    out += [f"    {{{off}u, {n}u}}, /* {name} */" for (off, n), name in zip(clips, names)] + ["};"]
    (APP / "voice_gen.h").write_text("\n".join(out) + "\n")
    print(f"{len(clips)} names, {sum(n for _, n in clips) / RATE:.1f} s, {len(data)} B -> app/voice_gen.h")


if __name__ == "__main__":
    main(*sys.argv[1:])
