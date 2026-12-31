#!/usr/bin/env python3
"""What takes how much space in the firmware, and how much is left.

    FM1B_TOOLCHAIN=jieli ./build.sh        # first: it leaves app/build/wanjufang.elf
    python3 tools/space.py                 # what each part takes, and the spoken names box by box
    python3 tools/space.py --all           # and the biggest things in each part
    python3 tools/space.py --than old.elf  # what changed since another build (keep a copy of its .elf)

It reads the symbols of the finished firmware and looks up which file in app/ each comes from, so new code is counted
without telling this tool. Needs only Python. The parts add up to a little more than the firmware file, which holds
the platform's start-up code compressed."""
import argparse
import json
import re
import struct
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
APP = ROOT / "app"
PARTS = {               # each part, and the files in app/ it is made of; a new file is "other app code" until it is listed
    "spoken names": ["voice_gen.h"],
    "animal recordings": [], "dinosaur recordings": [],                  # samples_gen.h, told apart by name
    "pictures": ["characters.c", "side.c", "objects.c", "vehicles.c", "sea.c", "space.c", "monsters.c", "fasnacht.c",
                 "songpics.c", "paper.c", "display.c", "synth_card.c", "train.c"],
    "sound engine": ["sound.c", "synth_sound.c", "bus_sound.c", "fasnacht_sound.c"],
    "band": ["band.c", "band_panel.c", "machine.c", "machine_panel.c", "tune.c"],
    "songs": ["songs.c"],
    "knobs, buttons, games": ["app.c", "copycat.c"],
    "Chinese lettering": ["zh_font_gen.h"],
    "Latin lettering": [],                                               # FONT_*, made by the platform's build
    "other app code": [],
    "platform": [],                                                      # what is not in app/ at all
}


def symbols(path):
    """(name, bytes, place) of everything in an ELF file; the place is flash, ram or pool"""
    d = path.read_bytes()
    table, = struct.unpack_from("<I", d, 32)
    size, count, names = struct.unpack_from("<HHH", d, 46)
    sections = [struct.unpack_from("<10I", d, table + i * size) for i in range(count)]
    text = lambda at: d[at:d.index(b"\0", at)].decode()
    called = [text(sections[names][4] + s[0]) for s in sections]
    place = {".text": "flash", ".ram_text": "flash", ".data": "flash", ".bss": "ram", ".pool": "pool"}
    out, seen = [], set()
    for s in sections:
        if s[1] != 2:                                                    # the symbol table
            continue
        for at in range(s[4], s[4] + s[5], 16):
            name, value, length, _, _, where = struct.unpack_from("<IIIBBH", d, at)
            if not length or where >= len(sections) or called[where] not in place or (value, length) in seen:
                continue
            seen.add((value, length))
            out.append((text(sections[s[6]][4] + name), length, place[called[where]]))
    total = {p: sum(s[5] for s, n in zip(sections, called) if place.get(n) == p) for p in ("flash", "ram", "pool")}
    return out, total


def homes():
    """which file in app/ defines each name"""
    home = {}
    for f in sorted(APP.glob("*.[ch]")):
        for line in f.read_text().splitlines():
            if line[:1].isalpha() and not line.startswith(("typedef", "enum", "extern")) and (not line.endswith(";") or "=" in line):
                found = re.search(r"(\w+)\s*(?:\(|\[|=)", re.sub(r"__attribute__\(\(.*?\)\)|PLAT_ALIGN\(.*?\)", "", line))
                if found:
                    home.setdefault(found[1], f.name)
    return home


def dinosaurs():
    names = re.search(r"enum \{([^}]*DINO_COUNT[^}]*)\}", (APP / "sound.h").read_text())[1]
    return {n.lower() for n in re.findall(r"DINO_(\w+)", names)}


def part_of(name, home, dinos):
    base = name.split(".")[0]
    if base.startswith("FONT_"):
        return "Latin lettering"
    if base.startswith("sample_") and home.get(base) == "samples_gen.h":
        return "dinosaur recordings" if base.split("_")[1] in dinos else "animal recordings"
    file = home.get(base)
    if file == "samples_gen.h":
        return "animal recordings"
    return next((part for part, files in PARTS.items() if file in files), "other app code" if file else "platform")


def measure(path):
    found, total = symbols(path)
    home, dinos = homes(), dinosaurs()
    parts = {p: defaultdict(list) for p in ("flash", "ram", "pool")}
    for name, size, place in found:
        parts[place][part_of(name, home, dinos)].append((size, name))
    left = total["flash"] - sum(s for rows in parts["flash"].values() for s, _ in rows)
    if left > 0:
        parts["flash"]["platform"].append((left, "words, tables and gaps without a name of their own"))
    return parts


def spoken():
    """each box's spoken names: how many, and their bytes"""
    source = (APP / "voice_gen.h").read_text()
    clips = [(int(n) + 1) // 2 for n in re.findall(r"\{\d+u, (\d+)u\}", source)]
    rows, at = [], 0
    for box, names in json.loads((ROOT / "sounds/voice/names.json").read_text()).items():
        rows.append((box, len(names), sum(clips[at:at + len(names)])))
        at += len(names)
    return rows


def main():
    ask = argparse.ArgumentParser(description="What takes how much space in the firmware, and how much is left.")
    ask.add_argument("elf", nargs="?", type=Path, default=APP / "build" / "wanjufang.elf")
    ask.add_argument("--all", action="store_true", help="the biggest things in each part, too")
    ask.add_argument("--than", type=Path, metavar="OLD.elf", help="what changed since that build")
    arg = ask.parse_args()
    for f in (arg.elf, arg.than):
        if f and not f.is_file():
            ask.exit(1, f"{f} is not there: build the firmware first (FM1B_TOOLCHAIN=jieli ./build.sh)\n")
    parts = measure(arg.elf)
    before = measure(arg.than)["flash"] if arg.than else None
    weigh = lambda rows: sum(s for s, _ in rows)
    whole = sum(map(weigh, parts["flash"].values()))
    print(f"{'part':24}{'bytes':>9}{'share':>7}" + ("   change" if before is not None else ""))
    names = sorted(PARTS, key=lambda p: -weigh(parts["flash"][p]))
    for part in names:
        rows = parts["flash"][part]
        old = weigh(before[part]) if before is not None else 0
        if not rows and not old:
            continue
        print(f"{part:24}{weigh(rows):9,}{100 * weigh(rows) / whole:6.1f}%" + (f"{weigh(rows) - old:+9,}" if before is not None else ""))
        if arg.all:
            for size, name in sorted(rows, reverse=True)[:8]:
                print(f"    {size:9,}  {name}")
    print("\nspoken names, box by box")
    for box, count, size in spoken():
        print(f"    {box:20}{size:9,}   {count} names, {size // count:,} each")
    sizes = arg.elf.parent / "sizes.json"
    if sizes.is_file():
        s = json.loads(sizes.read_text())
        print(f"\nfirmware {s['flash']:,} of {s['app_slot']:,} B: {s['app_slot'] - s['flash']:,} left")
        print(f"memory   {s['ram']:,} of 98,304 B, and {s['pool']:,} of 344,064 B of big buffers")
    if arg.all:
        for place, title in (("ram", "memory"), ("pool", "big buffers")):
            print(f"\nthe biggest in {title}")
            for size, name in sorted((r for rows in parts[place].values() for r in rows), reverse=True)[:8]:
                print(f"    {size:9,}  {name}")


if __name__ == "__main__":
    main()
