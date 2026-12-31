#!/usr/bin/env python3
"""Draw the Chinese characters the firmware uses into app/zh_font_gen.h: 4 greys, three sizes.

Reads every string in app/*.c and app/*.h and keeps only the characters found there, so a new word needs a new
run of this tool (the build checks). Needs Pillow and a heavy Noto Sans SC (SIL Open Font License 1.1):

    python3 tools/make_zh_font.py NotoSansSC-ExtraBold.ttf     # write app/zh_font_gen.h
    python3 tools/make_zh_font.py --check                      # exit 1 if a character is missing from it"""
import re
import sys
from pathlib import Path

APP = Path(__file__).resolve().parent.parent / "app"
OUT = APP / "zh_font_gen.h"
SIZES = (18, 24, 34)          # beside Barlow's S and B, M, and L
DRAWN = {"songs.c": (18, 24), "copycat.c": (24,), "display.c": (24, 34), "synth_card.c": (18,), "band_panel.c": (18,), "app.c": (18, 34)}   # the sizes a file's words are drawn in
WIDEST = 170                  # a word card (34) this wide would fall back to 24, which has not got the characters
MARKS = {"！": .5, "，": .5}    # a full-width mark leaves half its cell empty: a narrower step


def used():
    """each size's characters"""
    sets = {size: set() for size in SIZES}
    for f in sorted(APP.glob("*.[ch]")):
        if f.name.endswith("_gen.h"):
            continue
        for s in re.findall(r'"((?:[^"\\\n]|\\.)*)"', f.read_text()):
            sizes = DRAWN.get(f.name, (34,))
            if 34 in sizes and sum(34 * MARKS.get(c, 1) for c in s if ord(c) > 0x2000) >= WIDEST:
                sys.exit(f"{f.name}: {s} is too wide for a card")
            for size in sizes:
                sets[size] |= {c for c in s if ord(c) > 0x2000}
    return sets


# Squeezing: each pixel's grey is coded by how likely it is beside the four already known (range ANS, 8-bit odds).
LOW = 1 << 12                 # the coder's state stays in LOW .. LOW * 256


def around(px, w, i):
    x, up = i % w, i - w
    left = px[i - 1] if x else 0
    if up < 0:
        return left
    return left | px[up] << 2 | (px[up - 1] if x else 0) << 4 | (px[up + 1] if x < w - 1 else 0) << 6


def learn(glyphs):
    """for each surrounding, where each grey's share of 256 begins"""
    count = [[0] * 4 for _ in range(256)]
    for *_, w, _h, _step, px in glyphs:
        for i, v in enumerate(px):
            count[around(px, w, i)][v] += 1
    odds = []
    for c in count:
        total = sum(c) or 1
        share = [max(1, round(n * 256 / total)) for n in c]
        share[share.index(max(share))] += 256 - sum(share)
        odds.append([0, share[0], share[0] + share[1], share[0] + share[1] + share[2], 256])
    return odds


def squeeze(px, w, odds):
    x, out = LOW, []
    for i in reversed(range(len(px))):
        o, v = odds[around(px, w, i)], px[i]
        n = o[v + 1] - o[v]
        while x >= LOW * n:
            out.append(x & 255)
            x >>= 8
        x = (x // n << 8) + x % n + o[v]
    return bytes([x & 255, x >> 8 & 255, x >> 16] + out[::-1])


def unsqueeze(data, at, w, h, odds):
    x, at, px = data[at] | data[at + 1] << 8 | data[at + 2] << 16, at + 3, [0] * (w * h)
    for i in range(w * h):
        o, slot = odds[around(px, w, i)], x & 255
        px[i] = v = next(k for k in (3, 2, 1, 0) if slot >= o[k])
        x = (o[v + 1] - o[v]) * (x >> 8) + slot - o[v]
        while x < LOW:
            x, at = x << 8 | data[at], at + 1
    return px


def main(arg):
    sets = used()
    chars = sorted(set().union(*sets.values()))
    if arg == "--check":
        have = {int(n): set(row) for n, row in re.findall(r"/\* (\d+): (.*) \*/", OUT.read_text())}
        lost = sorted({c for size in SIZES for c in sets[size] - have.get(size, set())})
        if lost:
            sys.exit("app/zh_font_gen.h lacks " + "".join(lost) + ": run tools/make_zh_font.py FONT.ttf")
        print(f"zh font  {len(chars)} characters, all there")
        return
    from PIL import Image, ImageDraw, ImageFont
    glyphs, first = [], [0]                             # (code, x, y, w, h, step, pixels), size by size
    for size in SIZES:
        font = ImageFont.truetype(arg, size)
        ascent, descent = font.getmetrics()
        up = (ascent + descent - size) // 2             # the font's line is taller than its cell
        for c in sorted(sets[size]):
            im = Image.new("L", (size * 2, size * 2))
            ImageDraw.Draw(im).text((size // 2, size // 2 - up), c, font=font, fill=255)
            im = im.point(lambda v: (v + 42) // 85)
            x0, y0, x1, y1 = im.getbbox()
            assert x1 - x0 <= 40
            glyphs.append((ord(c), x0 - size // 2, y0 - size // 2, x1 - x0, y1 - y0, round(size * MARKS.get(c, 1)),
                           list(im.crop((x0, y0, x1, y1)).tobytes())))
        first.append(len(glyphs))
    odds = learn(glyphs)
    data, at = bytearray(), []
    for g in glyphs:
        at.append(len(data))
        data += squeeze(g[6], g[3], odds)
        assert unsqueeze(data, at[-1], g[3], g[4], odds) == g[6]
    assert len(data) < 65536
    out = ["/* generated by tools/make_zh_font.py: Noto Sans SC ExtraBold (OFL 1.1), only the characters used, 4 greys, squeezed */",
           *(f"/* {size}: {''.join(sorted(sets[size]))} */" for size in SIZES), f"#define ZH_SIZES {len(SIZES)}u",
           "static const uint8_t zh_cell[ZH_SIZES] = {" + ", ".join(map(str, SIZES)) + "};",
           "static const uint16_t zh_first[ZH_SIZES + 1] = {" + ", ".join(map(str, first)) + "};",
           "typedef struct { uint16_t code, at; int8_t x, y; uint8_t w, h, step; } ZhGlyph;",
           f"static const ZhGlyph zh_glyphs[{len(glyphs)}] = {{"]
    out += ["    {%d, %d, %d, %d, %d, %d, %d}," % (g[0], a, *g[1:6]) for g, a in zip(glyphs, at)]
    out += ["};", "/* for each surrounding (left, above, above left, above right): where the odds of grey 1, 2 and 3 begin, of 256 */",
            "static const uint8_t zh_odds[256][3] = {"]
    out += ["    " + " ".join("{%d, %d, %d}," % tuple(o[1:4]) for o in odds[i:i + 8]) for i in range(0, 256, 8)]
    out += ["};", f"static const uint8_t zh_bits[{len(data)}] = {{"]
    out += ["    " + ",".join(map(str, data[i:i + 40])) + "," for i in range(0, len(data), 40)]
    OUT.write_text("\n".join(out + ["};"]) + "\n")
    print(f"zh font  {len(chars)} characters, {len(glyphs)} glyphs in {len(SIZES)} sizes, {len(data) + 10 * len(glyphs) + 768} B -> {OUT.name}")


if __name__ == "__main__":
    main(*sys.argv[1:2] or ["--check"])
