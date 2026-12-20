"""Mountain Idiots - our own parallax background layers (Josefine & Claude).

Three layers in light, neutral colours so the game can tint them for each level
theme (day / dusk / night). Each layer repeats sideways (width 320 art pixels).
Writes PNGs to assets/backgrounds/mountains/ as 3.png (back) .. 1.png (front),
the same layout the game uses for downloaded parallax packs.

    python3 art/backgrounds.py            # writes the PNGs (and a preview)
The editable .ase versions are made from these with LibreSprite (see art/README.md).
"""
import math
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "backgrounds", "mountains")
os.makedirs(OUT, exist_ok=True)
W = 320  # tile width in art pixels (repeats seamlessly)


def write_png(path, px):
    h, w = len(px), len(px[0])
    raw = b"".join(b"\x00" + bytes(c for p in row for c in p) for row in px)
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def rgb(h):
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), 255)


CLEAR = (0, 0, 0, 0)


def tri(x, period, phase=0.0):
    """0..1..0 triangle wave: pointy mountain peaks."""
    t = ((x / period) + phase) % 1.0
    return 1.0 - abs(t - 0.5) * 2.0


def noise(x, seed):
    """Small repeatable wobble, periodic over the tile width."""
    return (math.sin(x * 2 * math.pi * 7 / W + seed) * 0.5 + math.sin(x * 2 * math.pi * 13 / W + seed * 2.3) * 0.5)


def mountains(height, waves, base, light, shadow, edge, snow, snow_shadow, snow_line, seed):
    """An irregular ridge: several triangle waves added together give big peaks with
    smaller shoulders. Left faces are lit, right faces in shadow, snow on the high parts."""
    img = [[CLEAR] * W for _ in range(height)]
    tops = [base + sum(a * tri(x, W / n, ph) for n, a, ph in waves) + noise(x, seed) * 0.4 for x in range(W)]
    # Light or shadow is decided from a smoothed ridge, so a whole mountain side is one
    # flat colour (per-column decisions made thin vertical stripes on small bumps).
    smooth = [sum(tops[(x + d) % W] for d in range(-8, 9)) / 17.0 for x in range(W)]
    for x in range(W):
        top = int(round(height - tops[x]))
        right_face = smooth[(x + 4) % W] < smooth[x - 4] - 0.5
        for y in range(max(top, 0), height):
            depth = y - top
            line = snow_line + noise(x * 3 + 11, seed) * 4      # ragged snow line
            snowy = (height - y) > line and depth < 26
            if snowy:
                c = snow_shadow if right_face else snow
            else:
                c = shadow if right_face else light
            img[y][x] = edge if depth == 0 else c
    return img


def treeline(height, color, dark, snow, seed):
    """A row of pine trees of mixed sizes with snowy tips and branch steps."""
    img = [[CLEAR] * W for _ in range(height)]
    x, k = 0, 0
    sizes = [26, 18, 31, 22, 15, 28, 20, 34, 17, 24]
    while x < W:
        tree_h = sizes[k % len(sizes)] + int(noise(x, seed) * 3)
        half = max(4, tree_h // 3)
        cx = x + half
        base = height - 3
        for y in range(tree_h):
            row = base - y
            tier = y % 6                                  # each branch tier flares out then narrows
            w = int(half * (1 - y / tree_h) + 0.5) + (2 if tier == 0 else (1 if tier == 1 else 0))
            for dx in range(-w, w + 1):
                if 0 <= row < height:
                    c = dark if dx > 0 else color
                    if y >= tree_h - 3 or (tier == 0 and abs(dx) >= w - 1):
                        c = snow
                    img[row][(cx + dx) % W] = c
        x += half * 2 - 2 + (k * 7) % 5
        k += 1
    for y in range(height - 3, height):                    # snowy ground under the forest
        for xx in range(W):
            img[y][xx] = snow if y == height - 3 else color
    return img


layers = {
    # back: tall distant range, very light, lots of snow
    "3": mountains(140, [(2, 55, 0.1), (3, 34, 0.45), (7, 12, 0.2), (11, 6, 0.6)], 38,
                   rgb("dde5ee"), rgb("c7d2df"), rgb("b7c4d4"), rgb("ffffff"), rgb("e3ebf3"), 100, 1.0),
    # middle: closer, darker rock, snow only on the tops
    "2": mountains(115, [(2, 38, 0.6), (3, 26, 0.15), (5, 14, 0.4), (13, 5, 0.0)], 18,
                   rgb("b9c5d3"), rgb("98a7b9"), rgb("82939f"), rgb("f4f7fb"), rgb("d3dce6"), 72, 4.0),
    # front: a snowy pine forest
    "1": treeline(48, rgb("8fa3b7"), rgb("71859b"), rgb("eef3f8"), 2.0),
}
for name, img in layers.items():
    write_png(os.path.join(OUT, name + ".png"), img)

# Preview: all three stacked over a day sky, twice side by side to show the seam is invisible.
PW, PH = W * 2, 150
sky_top, sky_bot = (166, 206, 236), (218, 234, 246)
prev = [[tuple(int(sky_top[i] + (sky_bot[i] - sky_top[i]) * y / PH) for i in range(3)) + (255,) for _ in range(PW)] for y in range(PH)]
tints = {"3": (201, 220, 236), "2": (180, 203, 224), "1": (165, 190, 214)}
for name in ("3", "2", "1"):
    img = layers[name]
    oy = PH - len(img)
    for y, row in enumerate(img):
        for x in range(PW):
            p = row[x % W]
            if p[3]:
                t = tints[name]
                prev[oy + y][x] = tuple(int(p[i] * (0.25 + 0.75 * t[i] / 255)) for i in range(3)) + (255,)
big = [[p for p in row for _ in range(3)] for row in prev for _ in range(3)]
os.makedirs(os.path.join(ROOT, "art", "preview"), exist_ok=True)
write_png(os.path.join(ROOT, "art", "preview", "background_mountains_3x.png"), big)
print("backgrounds ok")
