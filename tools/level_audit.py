#!/usr/bin/env python3
"""Level audit: predicts whether any sound or setup can overload the audio.

Runs the host build (./build.sh --host first) through every sound in every bank, in every setup
(plain, 4 friends, chords, chords + friends, echo full, silly full, two octaves up, and a song playing),
with a full-velocity smash and fast runs, and reads how hot each stage of the mix gets:

  mix max   the voices summed, before anything else (1.0 = full scale)
  mix lim   lowest gain the voice-mix limiter applied (1.00 = untouched)
  toy       loudest toy sound (party fanfare, etc.)
  pre max   everything summed before the output limiter
  lim min   lowest gain the output limiter applied
  out max   the level reaching the output clipper; it is perfectly clean below 0.70
  inner     samples that overflowed inside the echo or room reverb (should be 0)

The build is clean when "out max" stays under 0.70 and "inner" is 0 everywhere: limiters may turn
things down, but nothing distorts. --calibrate prints each sound's loudest single note, which is
what the level trims in app/sound.c are made from (target 0.30).

  python3 tools/level_audit.py            # full sweep and report (about a minute)
  python3 tools/level_audit.py --calibrate [bank ...]
"""
import collections, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOST = os.path.join(ROOT, 'app', 'build', 'host', 'wanjufang_host')
OUT = '/tmp/wanjufang_level_audit'
BANKS = [('animal', 19), ('dino', 8), ('vehicle', 9), ('inst', 12), ('synth', 5), ('drums', 8), ('sea', 6), ('space', 6), ('monster', 6),
         ('fasnacht', 4)]   # as PRESETS turns
NAMES = {'animal': ["pony", "rhino", "lion", "hippo", "giraffe", "elephant", "dog", "cat", "duck", "cow", "frog", "pig", "sheep",
                    "chick", "rooster", "bird", "owl", "donkey", "goat"],   # as ALGORITHM turns
         'dino': ["spino", "trex", "allo", "trike", "brachio", "diplo", "ptero", "quetz"],
         'inst': ["piano", "guitar", "banjo", "violin", "xylophone", "flute", "trumpet", "music box", "sax", "bass", "electric guitar", "clarinet"],
         'synth': ["saw", "acid", "cloud", "scream", "jelly"],
         'drums': ["toy drums", "bongos", "pots and pans", "body band", "rock", "marching", "steel drum", "latin"],
         'vehicle': ["plane", "train", "car", "fire truck", "police car", "rocket", "tractor", "boat", "bike"],
         'sea': ["whale", "dolphin", "fish", "crab", "jellyfish", "submarine"],
         'space': ["alien", "robot", "ufo", "astronaut", "planet", "shooting star"],
         'monster': ["fuzzy", "slime", "ghost", "dragon", "yeti", "giggle"],
         'fasnacht': ["piccolo", "drum", "gugge", "waggis"]}
SETUPS = {
    'plain': [],
    'friends4': ['turn K2 1'] * 4,
    'chords': ['tap ARP'],
    'chords+friends4': ['tap ARP'] + ['turn K2 1'] * 4,
    'echo100': ['turn K4 25'],
    'silly100': ['turn K3 25'],
    'oct+2': ['tap OCT+', 'tap OCT+'],
    'band': ['tap SEQ', 'tap FX', 'tap ENV', 'tap LFO', 'tap SEL', 'tap EDIT'],                # five of the band under the keys
    'band all up': ['tap ARP', 'turn K2 4', 'turn K4 25', 'tap GLO', 'turn K1 6', 'turn K2 8', 'tap GLO', 'tap SEQ', 'tap FX', 'turn K2 1',
                    'tap ENV', 'turn K2 1', 'tap LFO', 'turn K2 1', 'tap SEL', 'turn K2 1', 'tap EDIT', 'turn K2 1', 'turn K4 2'],
    'torn up': [],                  # a song, with each toy button that tears it up held in turn
}
GLO = {'plain': {}, 'detune': {1: 20}, 'howl': {2: 20}, 'howl low': {2: 20, 3: -8}, 'open': {2: 6, 3: 20}, 'wobble': {4: 12}, 'all up': {k: 20 for k in (1, 2, 3, 4)},
       'all but cutoff': {1: 20, 2: 20, 4: 20}}
for name, turns in GLO.items():     # GLO's synth, and its knobs turned from where they start
    SETUPS['glo ' + name] = ['tap GLO'] + [f'turn K{k} {n}' for k, n in turns.items()]
SONG_SETUPS = ('plain', 'friends4', 'chords', 'echo100', 'torn up')
TEAR = ['FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'SAVE', 'SEQ']
RUN = [7, 9, 11, 12, 14, 19, 21, 23, 26, 0, 2, 4]
KEYS = ['mix_min', 'pk_toy', 'pk_echo', 'pk_room', 'pk_mix', 'pk_pre', 'lim_min', 'peak', 'inner_clips']


def host(lines):
    with tempfile.TemporaryDirectory(dir=OUT) as own:
        path = os.path.join(own, 'script.txt')
        with open(path, 'w') as f:
            f.write('\n'.join(lines) + '\n')
        return subprocess.run([HOST, path, own], capture_output=True, text=True).stdout


def play_part(song, torn=False):
    if torn:
        return ['tap PLAY', 'wait 1000'] + [x for b in TEAR for x in (f'press {b}', 'wait 1300', f'release {b}', 'wait 300')] + ['tap PLAY']
    if song:
        return ['tap PLAY', 'wait 12000', 'tap PLAY']
    out = [f'tapkey {k} 127' for k in (7, 11, 14)] + ['wait 400']   # a three-key smash
    for k in RUN:                                                     # a fast run at full velocity
        out += [f'tapkey {k} 127', 'wait 70']
    out.append('wait 600')
    for k in RUN[:6]:
        out += [f'tapkey {k} 127', 'wait 140']
    return out + ['wait 1500']


def measure(bank, item, setup, song):
    lines = ['wait 300'] + ['turn PRESET 1'] * bank + ['turn ALGO 1'] * item + SETUPS[setup] + ['wait 1500']
    lines += [f'expect {k} -1' for k in KEYS] + play_part(song, setup == 'torn up') + [f'expect {k} -1' for k in KEYS]
    got = re.findall(r'FAIL expect (\w+) == -1, got (-?\d+)', host(lines))
    vals = dict(got[len(KEYS):])
    return {k: int(vals.get(k, 0)) for k in KEYS}


def calibrate(only=()):
    for b, (name, n) in enumerate(BANKS):
        if only and name not in only:
            continue
        keys = [7, 9, 11, 12, 14] if name == 'drums' else [0, 7, 14, 21, 26]
        peaks = []
        for i in range(n):
            best = 0.0
            for k in keys:
                lines = ['wait 300'] + ['turn PRESET 1'] * b + ['turn ALGO 1'] * i + ['wait 2500', 'expect pk_mix -1',
                         f'tapkey {k} 127', 'wait 1800', 'expect pk_mix -1']
                got = re.findall(r'FAIL expect pk_mix == -1, got (-?\d+)', host(lines))
                best = max(best, int(got[1]) / 100 if len(got) > 1 else 0.0)
            peaks.append(best)
        print(f"{name:8}", '  '.join(f"{NAMES[name][i]} {p:.2f}" for i, p in enumerate(peaks)))


def sweep():
    todo = [(b, i, setup, song) for b, (_, n) in enumerate(BANKS) for i in range(n) for setup in SETUPS
            for song in (False, True) if (setup in SONG_SETUPS if song else setup != 'torn up')]
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        rows = list(pool.map(lambda job: measure(*job), todo))
    for r, (b, i, setup, song) in zip(rows, todo):
        r.update(bank=BANKS[b][0], item=i, setup=setup + ('+song' if song else ''))
    by = collections.defaultdict(list)
    for r in rows:
        by[r['setup']].append(r)
    print(f"{'setup':18} {'mix max':>8} {'hottest':>22} {'mix lim':>8} {'toy':>5} {'pre max':>8} {'lim min':>8} {'out max':>8} {'inner':>6}")
    clean = True
    for s, rs in by.items():
        w = max(rs, key=lambda r: r['pk_mix'])
        out_max = max(r['peak'] for r in rs) / 100
        inner = sum(r['inner_clips'] for r in rs)
        clean &= out_max < .70 and inner == 0
        print(f"{s:18} {w['pk_mix']/100:8.2f} {w['bank'] + ':' + NAMES[w['bank']][w['item']]:>22} "
              f"{min(r['mix_min'] for r in rs)/100:8.2f} {max(r['pk_toy'] for r in rs)/100:5.2f} "
              f"{max(r['pk_pre'] for r in rs)/100:8.2f} {min(r['lim_min'] for r in rs)/100:8.2f} {out_max:8.2f} {inner:6}")
    print()
    print('CLEAN: nothing distorts in any setup' if clean else 'DISTORTS: see out max >= 0.70 or inner > 0 above')
    return 0 if clean else 1


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    if '--calibrate' in sys.argv:
        calibrate([a for a in sys.argv[1:] if not a.startswith('-')])
    else:
        sys.exit(sweep())
