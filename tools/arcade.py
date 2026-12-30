"""The arcade banner over the simulator and the installer: a neon floor under a night sky, with pixel creatures on it."""

NAME = """
............................................#.......
.....................##########............##.......
######.#########.....##########......##############.
######.#########.....##......##......##############.
..##.................##########......##..........##.
..##.................##########......##############.
..##.................##......##......##############.
#################....##########......##.....##......
#################....##......##......##.....##......
..##....######.......##########......##.############
..##....##..##.......##########......##.############
..##....##..##.......##......##......##...##........
..####..##..##....################..###...#########.
######.###..##.#..################..###...#########.
######.###..##.##....###....###.....###..###....###.
##....###...##.##..#####....#####...##..###.....##..
....####....#####.#####.......####.###.####..#####..
.....##.....####...##...........#...##..#....####..."""

BRACHIO = """
....................####..
...................##.###.
...................######.
...................###....
...................###....
..................####....
..................###.....
.................####.....
................####......
.......############.......
....###############.......
...################.......
..#################.......
.##.###############.......
##...####....####.........
#....###......###.........
.....###......###.........
.....####.....####........"""

TRIKE = """
................#.........
...............###...#....
...............####..##...
.....#######...#####.##...
...##########..#######....
..############.####.###..#
.##################.######
##.######################.
#..#################.###..
...##############..####...
...####....####...........
...###......###...........
...####.....####.........."""

PTERO_UP = """
.....##...............
.....####.............
......#####...........
.......######.........
###.....######..###...
.####....######.#####.
...############.##.###
.....##################
........########......
.........#####........
........##.##........."""

PTERO_DOWN = """
......................
......................
......................
...................##.
###.............###...
.####..........######.
...############.##.###
.....##################
......##########......
......########........
.....#####............
....####..............
...###................
...#.................."""

NOTE = """
..######
..######
..#....#
..#....#
..#....#
###..###
###..###"""

FLAKE = """
....#....
.#..#..#.
..#.#.#..
...###...
#########
...###...
..#.#.#..
.#..#..#.
....#...."""


def pixels(art, colour, eye=None):
    """one path of a square a pixel; '.' is nothing"""
    rows = art.strip("\n").split("\n")
    path = ""
    for y, row in enumerate(rows):
        x = 0
        while x < len(row):
            if row[x] == ".":
                x += 1
                continue
            run = len(row[x:]) - len(row[x:].lstrip("#"))
            path += f"M{x} {y}h{run}v1h-{run}z"
            x += run
    return f'<path class="{colour}" d="{path}"/>', max(map(len, rows)), len(rows)


def sprite(art, colour, cls="", scale=4):
    path, w, h = pixels(art, colour)
    return f'<svg class="{cls}" width="{w * scale}" height="{h * scale}" viewBox="0 0 {w} {h}">{path}</svg>'


def backdrop():
    out = ['<svg class="back" viewBox="0 0 1600 176" preserveAspectRatio="xMidYMax slice" shape-rendering="geometricPrecision">']
    seed = 7
    for _ in range(70):
        seed = (seed * 1103515245 + 12345) % 2 ** 31
        x, y, s = seed % 1600, (seed >> 11) % 116, 2 + (seed >> 23) % 2
        out.append(f'<rect class="star" x="{x}" y="{y}" width="{s}" height="{s}"/>')
    top = 128
    out.append(f'<rect class="floor" y="{top}" width="1600" height="48"/>')
    lines = "".join(f"M0 {y}H1600" for y in (top, top + 5, top + 12, top + 22, top + 35))
    lines += "".join(f"M{800 + k * 34} {top}L{800 + k * 150} 176" for k in range(-24, 25))
    out.append(f'<path class="grid" d="{lines}"/></svg>')
    return "".join(out)


def banner(home=None):
    """home: the link back to the simulator, on a page that is not the simulator"""
    path, w, h = pixels(NAME, "ink")
    zh = f'<svg class="zh" viewBox="0 0 {w} {h}" role="img" aria-label="玩具房" shape-rendering="crispEdges">{path}</svg>'
    inside = f'{zh}<span class="word">TOY ROOM</span>'
    title = f'<a class="name" id="home" href="{home}">{inside}</a>' if home else f"<h1>{inside}</h1>"
    up, uw, uh = pixels(PTERO_UP, "pink up")
    down, _, dh = pixels(PTERO_DOWN, "pink down")
    ptero = f'<svg class="fly extra" width="{uw * 4}" height="{dh * 4}" viewBox="0 0 {uw} {dh}">{up}{down}</svg>'
    walkers = (sprite(FLAKE, "ink", "fly extra", 3) + ptero + sprite(NOTE, "gold", "step late extra", 4) +
               sprite(BRACHIO, "lime", "step", 5) + sprite(TRIKE, "cyan", "step late", 5))
    return (f'<header class="scene">{backdrop()}<div class="scene-title">'
            f'<div class="walkers" aria-hidden="true">{walkers}</div>{title}</div></header>\n')


def nav(here, play, install):
    current = ' aria-current="page"'
    return (f'<div class="navbar"><nav class="nav" aria-label="Pages"><a href="{play}"{current if here == "play" else ""} id="back">Play</a>'
            f'<a href="https://github.com/sveitser/fm1-fun">Source code</a>'
            + (f'<a href="{install}"{current}>Install</a>' if here == "install" else f'<a class="go" href="{install}">Install on FM-1</a>') +
            '</nav></div>\n')
