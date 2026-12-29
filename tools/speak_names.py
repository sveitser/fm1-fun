#!/usr/bin/env python3
"""Speak every name in sounds/voice/names.json in Mandarin, one FLAC per name, for tools/make_voice.py.

The voice is Kokoro (Apache-2.0) run on this computer by sherpa-onnx. It speaks single short words badly, so each
word is said three times in one breath and the takes are cut apart; a Mandarin speech recogniser then listens to
every take, and the first one it writes down correctly (same syllables, same tones) is kept. Only needed when a
name changes: the FLAC files are in the repository, and any of them can be replaced by your own recording.

    pip install sherpa-onnx numpy soundfile pypinyin
    KOKORO=<kokoro-multi-lang-v1_1> PARAFORMER=<sherpa-onnx-paraformer-zh-small-2024-03-09> \\
        python3 tools/speak_names.py [bank/name ...]

Both models are releases of github.com/k2-fsa/sherpa-onnx (tts-models and asr-models)."""
import json
import os
import re
import sys
from pathlib import Path

import numpy as np
import sherpa_onnx
import soundfile
from pypinyin import Style, lazy_pinyin

VOICE = 3            # zf_001, a clear female voice
WAYS = (("……", .95), ("。", .95), ("！", .95), ("……", .85), ("。", .85), ("……", .75), ("，", .85))
OUT = Path(__file__).resolve().parent.parent / "sounds" / "voice"


def models():
    k, p = os.environ["KOKORO"] + "/", os.environ["PARAFORMER"] + "/"
    kokoro = sherpa_onnx.OfflineTtsKokoroModelConfig(
        model=k + "model.onnx", voices=k + "voices.bin", tokens=k + "tokens.txt", data_dir=k + "espeak-ng-data",
        dict_dir=k + "dict", lexicon=f"{k}lexicon-us-en.txt,{k}lexicon-zh.txt")
    tts = sherpa_onnx.OfflineTts(sherpa_onnx.OfflineTtsConfig(
        model=sherpa_onnx.OfflineTtsModelConfig(kokoro=kokoro, num_threads=1), max_num_sentences=5))
    asr = sherpa_onnx.OfflineRecognizer.from_paraformer(paraformer=p + "model.int8.onnx", tokens=p + "tokens.txt",
                                                        num_threads=1)
    return tts, asr


def takes(x, sr):
    """the takes, last first (it falls to a natural end), as (start, end)"""
    hop = sr // 100
    rms = np.array([np.sqrt(np.mean(x[i:i + hop] ** 2)) for i in range(0, len(x) - hop, hop)])
    on, runs, i = rms > rms.max() * .03, [], 0
    while i < len(on):
        if not on[i]:
            i += 1
            continue
        last = k = i
        while k < len(on) and k - last < 11:
            if on[k]:
                last = k
            k += 1
        runs.append((max(0, i - 2) * hop, min(len(x), (last + 4) * hop)))
        i = k
    runs = [r for r in runs if r[1] - r[0] > sr * .18]
    if len(runs) >= 3:
        return runs[::-1]
    a, b, fine = runs[0][0], runs[-1][1], sr // 200        # run together: cut at the quietest point near each third
    third, cuts = (b - a) // 3, [a]
    for k in (1, 2):
        mid = a + k * third
        cuts.append(min(range(mid - third // 4, mid + third // 4, fine), key=lambda i: float(np.sum(x[i - fine:i + fine] ** 2))))
    cuts.append(b)
    return [(cuts[i], cuts[i + 1]) for i in (2, 1, 0)]


def without_grunt(x, sr):
    """Kokoro sometimes starts with a short grunt (under 0.13 s) before a voiceless first consonant: cut it off"""
    hop = sr // 100
    rms = np.array([np.sqrt(np.mean(x[i:i + hop] ** 2)) for i in range(0, len(x) - hop, hop)])
    quiet = rms < rms.max() * .24
    start = next((i for i in range(3, 20) if quiet[i:i + 3].all() and not quiet[:i].all()), None)
    return x[start * hop:] if start and start <= 16 else None


def hear(asr, x, sr):
    s, quiet = asr.create_stream(), np.zeros(sr // 3, np.float32)
    s.accept_waveform(sr, np.concatenate([quiet, x, quiet]))
    asr.decode_stream(s)
    return re.sub(r"\W", "", s.result.text)


def score(heard, word):
    tones = [lazy_pinyin(w, style=Style.TONE3, neutral_tone_with_five=True) for w in (heard, word)]
    return 3 if heard == word else 2 if tones[0] == tones[1] else 1 if lazy_pinyin(heard) == lazy_pinyin(word) else 0


def main(only):
    tts, asr = models()
    for bank, rows in json.loads((OUT / "names.json").read_text()).items():
        for key, word, *said in rows:           # said: another spelling, where the voice misreads the word
            if only and f"{bank}/{key}" not in only:
                continue
            best = None
            for pause, speed in WAYS:
                a = tts.generate(pause.join((said or [word]) * 3) + "。", sid=VOICE, speed=speed)
                x = np.array(a.samples, dtype=np.float32)
                for lo, hi in takes(x, a.sample_rate):
                    for take in (without_grunt(x[lo:hi], a.sample_rate), x[lo:hi]):
                        if take is None:
                            continue
                        heard = hear(asr, take, a.sample_rate)
                        if best is None or score(heard, *(said or [word])) > best[0]:
                            best = (score(heard, *(said or [word])), heard, take)
                    if best[0] >= 2:
                        break
                if best[0] >= 2:
                    break
            (OUT / bank).mkdir(exist_ok=True)
            soundfile.write(OUT / bank / f"{key}.flac", best[2], a.sample_rate, subtype="PCM_16")
            print(f"{'ok   ' if best[0] >= 2 else 'CHECK'} {bank}/{key} {word} heard {best[1]} {len(best[2]) / a.sample_rate:.2f} s", flush=True)


if __name__ == "__main__":
    main(sys.argv[1:])
