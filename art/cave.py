"""Mountain Idiots - the cave (job 5): rock edges without snow, glowing crystals,
stalactites and the cave background. Built from our own rock tiles so it matches.

    python3 art/cave.py      # writes assets/tiles/cave_*, assets/decor/crystal|stalactite,
                             # assets/backgrounds/cave/1-2.png and art/preview/cave_6x.png
"""
import math
import os
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from creatures import rgb, write_png, blank, put, rect, ellipse, outline, CLEAR  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read_png(path):
    d = open(path, "rb").read()
    i, idat = 8, b""
    while i < len(d):
        n = struct.unpack(">I", d[i:i + 4])[0]
        t, c = d[i + 4:i + 8], d[i + 8:i + 8 + n]
        if t == b"IHDR":
            w, h = struct.unpack(">II", c[:8])
        if t == b"IDAT":
            idat += c
        i += 12 + n
    raw = zlib.decompress(idat)
    s, prev, rows = w * 4 + 1, bytearray(w * 4), []
    for y in range(h):
        f, line = raw[y * s], bytearray(raw[y * s + 1:(y + 1) * s])
        for x in range(len(line)):
            a = line[x - 4] if x >= 4 else 0
            b, cc = prev[x], (prev[x - 4] if x >= 4 else 0)
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - cc
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - cc)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else (b if pb <= pc else cc))) & 255
        rows.append([tuple(line[x * 4:x * 4 + 4]) for x in range(w)])
        prev = line
    return rows


TILES = os.path.join(ROOT, "assets", "tiles")
EDGE, EDGE_L, MOSS, MOSS_L = rgb("4a3d38"), rgb("9c897a"), rgb("4f8a6e"), rgb("7cc2a0")


def cave_top(base, left=False, right=False):
    """A rock tile whose top is a bare stone edge with a little moss (no snow in a cave)."""
    img = [row[:] for row in base]
    w = len(img[0])
    for x in range(w):
        img[0][x] = EDGE
        img[1][x] = EDGE_L
    for x in (2, 7, 8, 13, 17):
        if x < w:
            img[1][x] = MOSS
            img[2][x] = MOSS if x % 2 else MOSS_L
    if left:
        for y in range(len(img)):
            img[y][0] = EDGE
    if right:
        for y in range(len(img)):
            img[y][w - 1] = EDGE
    return img


def crystal():
    """12 x 14 glowing crystal cluster (it lights up the dark)."""
    img = blank(12, 14)
    C, CL, CD = rgb("7fe0d0"), rgb("d8fff6"), rgb("3aa89a")
    for x0, h, w in ((2, 8, 3), (5, 12, 3), (8, 7, 3)):  # three spikes
        for y in range(h):
            top = 14 - h + y
            half = min(w, 1 + y // 2)
            for x in range(x0 + (w - half) // 2, x0 + (w - half) // 2 + half):
                put(img, x, top, CL if x == x0 + (w - half) // 2 and y < h - 2 else (CD if y > h - 3 else C))
    rect(img, 1, 12, 10, 2, rgb("5c4b44"))           # the rock it grows from
    return outline(img, rgb("1f5a54"))


def stalactite():
    """10 x 16 rock icicle hanging from the ceiling (just a picture)."""
    img = blank(10, 16)
    L, M, D = rgb("9c897a"), rgb("8a776a"), rgb("6e5e55")
    for y in range(16):
        half = max(0, 4 - y // 4)
        for x in range(5 - half, 5 + half):
            put(img, x, y, L if x < 5 - half + 1 else (D if x >= 5 + half - 1 else M))
    put(img, 5, 14, rgb("a8d8f0"))                    # a drop of water at the tip
    return outline(img, rgb("3a2f2c"))


W = 320


def cave_layer(height, color, dark, light, seed, stalactites, stalagmites):
    """A rock wall with stalactites from the top and stalagmites from the bottom."""
    img = [[CLEAR] * W for _ in range(height)]
    def tri(x, period, phase):
        t = ((x / period) + phase) % 1.0
        return 1.0 - abs(t - 0.5) * 2.0
    for x in range(W):
        # ceiling: hanging points
        top = int(stalactites[0] + sum(a * tri(x, W / n, ph) ** 3 for n, a, ph in stalactites[1]))
        bottom = int(stalagmites[0] + sum(a * tri(x, W / n, ph) ** 3 for n, a, ph in stalagmites[1]))
        for y in range(0, min(top, height)):
            img[y][x] = color if (x + y + seed) % 23 else dark
        for y in range(max(0, height - bottom), height):
            img[y][x] = color if (x * 3 + y + seed) % 29 else light
    return img


def preview(items):
    cell = 40
    sheet = [[rgb("2a2230")] * (cell * len(items)) for _ in range(cell)]
    for i, img in enumerate(items):
        ox, oy = i * cell + (cell - len(img[0])) // 2, (cell - len(img)) // 2
        for y, row in enumerate(img):
            for x, p in enumerate(row):
                if p[3]:
                    sheet[oy + y][ox + x] = p
    return [[p for p in row for _ in range(6)] for row in sheet for _ in range(6)]


if __name__ == "__main__":
    rock = read_png(os.path.join(TILES, "rock.png"))
    out = {
        "tiles/cave_top": cave_top(rock),
        "tiles/cave_corner_left": cave_top(read_png(os.path.join(TILES, "rock_left.png")), left=True),
        "tiles/cave_corner_right": cave_top(read_png(os.path.join(TILES, "rock_right.png")), right=True),
        "decor/crystal": crystal(),
        "decor/stalactite": stalactite(),
        # back: far, very dark; front: closer columns
        "backgrounds/cave/2": cave_layer(360, rgb("5c4b44"), rgb("4a3d38"), rgb("6e5e55"), 1,
                                         (40, [(3, 70, 0.1), (7, 40, 0.4), (13, 22, 0.7)]),
                                         (30, [(4, 50, 0.3), (9, 26, 0.6)])),
        "backgrounds/cave/1": cave_layer(360, rgb("7a6a60"), rgb("6e5e55"), rgb("8a776a"), 5,
                                         (20, [(2, 90, 0.6), (5, 45, 0.2), (11, 25, 0.9)]),
                                         (20, [(3, 70, 0.8), (8, 30, 0.1)])),
    }
    for name, img in out.items():
        write_png(os.path.join(ROOT, "assets", name + ".png"), img)
    write_png(os.path.join(ROOT, "art", "preview", "cave_6x.png"),
              preview([out["tiles/cave_top"], out["tiles/cave_corner_left"], out["tiles/cave_corner_right"],
                       out["decor/crystal"], out["decor/stalactite"]]))
    print("cave ok", len(out))
