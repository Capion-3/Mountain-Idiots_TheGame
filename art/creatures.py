"""Mountain Idiots - pixel art for Bastian's new things (Josefine & Claude).

Yeti, wolf, seagull, fart bomb, bow, whip and arrow, in the same style as our
characters: coloured outlines (never black), flat colours with one light and one
shadow tone, lit from the top-left. Everything faces RIGHT; the game flips it.

    python3 art/creatures.py            # writes assets/... and art/preview/creatures_6x.png
"""
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CLEAR = (0, 0, 0, 0)


def rgb(h):
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), 255)


def write_png(path, px):
    h, w = len(px), len(px[0])
    raw = b"".join(b"\x00" + bytes(c for p in row for c in p) for row in px)
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def blank(w, h):
    return [[CLEAR] * w for _ in range(h)]


def put(img, x, y, c):
    if 0 <= y < len(img) and 0 <= x < len(img[0]):
        img[y][x] = c


def ellipse(img, cx, cy, rx, ry, light, mid, dark):
    """A soft round shape lit from the top-left (three flat tones, no gradients)."""
    for y in range(len(img)):
        for x in range(len(img[0])):
            dx, dy = (x + 0.5 - cx) / rx, (y + 0.5 - cy) / ry
            if dx * dx + dy * dy <= 1.0:
                shade = dx * 0.55 + dy * 0.85
                img[y][x] = light if shade < -0.45 else (dark if shade > 0.45 else mid)


def rect(img, x0, y0, w, h, c):
    for y in range(y0, y0 + h):
        for x in range(x0, x0 + w):
            put(img, x, y, c)


def outline(img, color):
    """1-pixel coloured outline around everything (pixels next to transparency)."""
    h, w = len(img), len(img[0])
    out = [row[:] for row in img]
    for y in range(h):
        for x in range(w):
            if img[y][x][3]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                xx, yy = x + dx, y + dy
                if 0 <= xx < w and 0 <= yy < h and img[yy][xx][3]:
                    out[y][x] = color
                    break
    return out


def grid(rows, pal):
    w = len(rows[0])
    assert all(len(r) == w for r in rows), [len(r) for r in rows]
    return [[CLEAR if ch == "." else pal[ch] for ch in r] for r in rows]


# ---------------------------------------------------------------------------
# YETI: 28 x 32 (drawn at 2x = 56 x 64, its hit box is 52 x 64)
# ---------------------------------------------------------------------------
YO = rgb("3d4d6b")                                   # outline: deep cold blue
YW, YM, YD = rgb("fbfdff"), rgb("dfe8f3"), rgb("b4c3d8")  # fur light / mid / shadow
YF, YFD = rgb("8fa6c7"), rgb("6a80a6")               # face, face shadow
EYE, MOUTH, TEETH = rgb("2a2230"), rgb("7a2c3a"), rgb("ffffff")


def yeti(frame):
    """frame: walk_a, walk_b, arms_up (hold/roar/stomp), stunned"""
    img = blank(28, 32)
    up = frame == "arms_up"
    lift_l = 2 if frame == "walk_a" else 0
    lift_r = 2 if frame == "walk_b" else 0
    swing = {"walk_a": 1, "walk_b": -1}.get(frame, 0)
    # legs (short and stubby), back leg darker
    rect(img, 8, 25 - lift_l, 5, 6, YD)
    rect(img, 15, 25 - lift_r, 5, 6, YM)
    rect(img, 15, 25 - lift_r, 5, 1, YW)
    # arms behind the body
    if up:
        ellipse(img, 4.5, 6, 3, 6.5, YW, YM, YD)
        ellipse(img, 23.5, 6, 3, 6.5, YW, YM, YD)
    else:
        ellipse(img, 4, 18 + swing, 3, 6.5, YW, YM, YD)
    # body + head (one big furry blob)
    ellipse(img, 14, 17, 10.5, 10, YW, YM, YD)
    ellipse(img, 15, 9, 8, 7, YW, YM, YD)
    # fur tufts on the head
    for x, y in ((11, 2), (14, 1), (17, 2)):
        put(img, x, y, YW)
    # near arm in front (walking)
    if not up:
        ellipse(img, 24, 18 - swing, 3, 6.5, YW, YM, YD)
    # face patch, turned to the right
    ellipse(img, 17.5, 10.5, 5.5, 4.2, YF, YF, YFD)
    if frame == "stunned":
        for ex in (15, 20):                          # X eyes
            for d in (-1, 0, 1):
                put(img, ex + d, 9 + d, EYE)
                put(img, ex + d, 9 - d, EYE)
        rect(img, 16, 13, 3, 1, YFD)                 # wobbly mouth
        put(img, 19, 12, YFD)
    else:
        for ex in (15, 20):
            rect(img, ex, 9, 1, 2, EYE)              # eyes
        rect(img, 13, 7, 3, 1, YFD)                  # grumpy brows, down to the middle
        put(img, 16, 8, YFD)
        rect(img, 20, 7, 3, 1, YFD)
        put(img, 19, 8, YFD)
        if up:                                       # roaring mouth with teeth
            rect(img, 16, 12, 4, 2, MOUTH)
            put(img, 16, 12, TEETH)
            put(img, 19, 12, TEETH)
        else:
            rect(img, 16, 13, 3, 1, YFD)             # frown
            put(img, 15, 14, YFD)
            put(img, 19, 14, YFD)
    return outline(img, YO)


# ---------------------------------------------------------------------------
# WOLF: 28 x 18 (2x = 56 x 36; hit box 44 x 28)
# ---------------------------------------------------------------------------
WO = rgb("2c2a3a")
WL, WM, WD = rgb("a3a9ba"), rgb("7c8296"), rgb("5a5f73")
WB = rgb("d3d6df")                                   # belly
WN, WE = rgb("2a2230"), rgb("f6c453")               # nose, eye (yellow: a bit spooky)


def wolf(frame):
    """frame: run_a, run_b, stand, howl, scared"""
    img = blank(28, 18)
    head_up = frame == "howl"
    scared = frame == "scared"
    # legs: four, the far pair darker
    legs = {"run_a": (-1, 1), "run_b": (1, -1)}.get(frame, (0, 0))
    for x, dx, c in ((7, legs[0], WD), (17, legs[1], WD), (9, legs[1], WM), (19, legs[0], WM)):
        rect(img, x + dx, 12, 2, 5, c)
    # tail: up and bushy when hunting, tucked down when scared
    if scared:
        ellipse(img, 3, 12, 2.5, 3.5, WL, WM, WD)
    else:
        ellipse(img, 3, 5 if frame != "stand" else 8, 2.5, 3.5, WL, WM, WD)
    # body
    ellipse(img, 12.5, 9.5, 9, 4.5, WL, WM, WD)
    rect(img, 9, 12, 7, 1, WB)                       # belly
    # head
    hx, hy = (21, 4) if head_up else (22, 6)
    ellipse(img, hx, hy + 1, 4, 3.5, WL, WM, WD)
    if head_up:                                      # snout to the sky
        rect(img, hx + 1, hy - 4, 3, 3, WM)
        put(img, hx + 2, hy - 5, WN)
    else:
        rect(img, hx + 3, hy + 1, 3, 2, WM)          # snout
        put(img, hx + 5, hy + 1, WN)
        rect(img, hx + 3, hy + 3, 3, 1, WB)          # chin
    # ears: pointy, flat back when scared
    if scared:
        rect(img, hx - 4, hy - 1, 3, 1, WD)
    else:
        rect(img, hx - 2, hy - 3, 2, 2, WD)
        put(img, hx - 2, hy - 4, WD)
        rect(img, hx + 1, hy - 3, 2, 2, WM)
        put(img, hx + 1, hy - 4, WM)
    # eye
    if scared:
        put(img, hx + 1, hy, WN)                     # squeezed shut
        put(img, hx + 2, hy, WN)
    else:
        put(img, hx + 1, hy, WE)
        put(img, hx + 2, hy, WN)
    return outline(img, WO)


# ---------------------------------------------------------------------------
# SEAGULL: 22 x 14 (2x = 44 x 28) and its fart bomb
# ---------------------------------------------------------------------------
GO = rgb("4a5568")
GW, GM = rgb("ffffff"), rgb("e4e9f0")
GG, GGD = rgb("aeb6c4"), rgb("7f889a")              # wings
GB = rgb("f2a03d")                                   # beak and feet


def gull(frame):
    """frame: wings_up, wings_down, knocked_out"""
    img = blank(22, 14)
    # far wing
    if frame == "wings_up":
        ellipse(img, 8, 3.5, 4, 3, GG, GG, GGD)
    # body, tail, head
    ellipse(img, 10, 8, 7, 3.5, GW, GM, GM)
    rect(img, 1, 7, 3, 2, GG)                        # grey tail
    ellipse(img, 16, 5.5, 3.5, 3, GW, GW, GM)
    rect(img, 19, 5, 3, 1, GB)                       # beak
    put(img, 19, 6, GB)
    if frame == "knocked_out":
        put(img, 16, 4, EYE); put(img, 18, 4, EYE); put(img, 17, 5, EYE)
        put(img, 16, 6, EYE); put(img, 18, 6, EYE)
    else:
        put(img, 17, 4, EYE)
    # near wing
    if frame == "wings_up":
        ellipse(img, 10, 3, 4.5, 3, GG, GG, GGD)
    else:
        ellipse(img, 9, 11, 4.5, 2.5, GG, GG, GGD)
    return outline(img, GO)


def fart_bomb():
    img = blank(10, 10)
    ellipse(img, 5, 5.5, 4, 4, rgb("c7e07a"), rgb("8fb34a"), rgb("5d7f2e"))
    put(img, 5, 1, rgb("5d7f2e"))                    # little knot on top
    return outline(img, rgb("3f5a22"))


# ---------------------------------------------------------------------------
# Bow, whip coil, arrow
# ---------------------------------------------------------------------------
WOODL, WOOD, WOODD = rgb("d9a66b"), rgb("a8703f"), rgb("6b4027")
STRING, STEEL, FLETCH = rgb("efe4cf"), rgb("c3cad6"), rgb("e0473c")


def bow():
    rows = [
        "....kk......",
        "...kLWk.....",
        "...kWks.....",
        "..kLWk.s....",
        "..kWWk.s....",
        "..kWDk..s...",
        "..kWDk..s...",
        "..kWWk.s....",
        "..kLWk.s....",
        "...kWks.....",
        "...kLWk.....",
        "....kk......",
    ]
    return grid(rows, {"k": rgb("4e3328"), "L": WOODL, "W": WOOD, "D": WOODD, "s": STRING})


def whip():
    rows = [
        "...kkkkk....",
        "..kWWWWWk...",
        ".kWkkkkkWk..",
        ".kWk...kWk..",
        ".kWk.kkWWk..",
        ".kWk.kWkk...",
        "..kWkkWk....",
        "...kWWWk....",
        "....kkLLk...",
        "......kLLk..",
        ".......kHHk.",
        "........kk..",
    ]
    return grid(rows, {"k": rgb("4e3328"), "W": rgb("8a5a3a"), "L": WOODL, "H": WOODD})


def arrow():
    rows = [
        "f.........s.",
        "ffWWWWWWWWss",
        "f.........s.",
    ]
    return grid(rows, {"f": FLETCH, "W": WOODL, "s": STEEL})


# ---------------------------------------------------------------------------
# Summit Solutions' helicopter (the rival, for the postcard): smug purple and gold
# ---------------------------------------------------------------------------
def helicopter():
    rows = [
        "......rrrrrrrrrrrrrrrrrrrr....",
        "................m.............",
        "...............kkk............",
        "...........kkkkPPPkkkkk.......",
        "k.........kPPPPPPPPPGGGk......",
        "kGk......kPPPPPPPPPPGbbbk.....",
        "kPPkkkkkkPPPPPPPPPPPGbbbbk....",
        ".kPPPPPPPPPPYYYYYPPPGbbbbbk...",
        "..kkkkkkkPPPPPPPPPPPPPPPPPk...",
        "........kDDDDDDDDDDDDDDDDk....",
        ".........kkkkkkkkkkkkkkkk.....",
        "...........k.........k........",
        ".........kkkkkkkkkkkkkkkk.....",
    ]
    return grid(rows, {"r": rgb("4a4360"), "m": rgb("4a4360"), "k": rgb("2c2240"), "P": rgb("7a5aa8"),
                       "D": rgb("553d7a"), "G": rgb("f6c453"), "Y": rgb("f6c453"), "b": rgb("a8d8f0")})


# ---------------------------------------------------------------------------
OUT = {
    "enemies/yeti/walk_a": yeti("walk_a"), "enemies/yeti/walk_b": yeti("walk_b"),
    "enemies/yeti/arms_up": yeti("arms_up"), "enemies/yeti/stunned": yeti("stunned"),
    "enemies/wolf/run_a": wolf("run_a"), "enemies/wolf/run_b": wolf("run_b"),
    "enemies/wolf/stand": wolf("stand"), "enemies/wolf/howl": wolf("howl"), "enemies/wolf/scared": wolf("scared"),
    "enemies/gull/wings_up": gull("wings_up"), "enemies/gull/wings_down": gull("wings_down"),
    "enemies/gull/knocked_out": gull("knocked_out"),
    "effects/fart_bomb": fart_bomb(),
    "items/bow": bow(), "items/whip": whip(), "items/arrow": arrow(),
    "decor/helicopter": helicopter(),
}

if __name__ == "__main__":
    for name, img in OUT.items():
        write_png(os.path.join(ROOT, "assets", name + ".png"), img)
    # preview sheet at 6x on a snowy background
    order = list(OUT)
    cell = 34
    cols = 6
    rows_n = (len(order) + cols - 1) // cols
    sheet = [[rgb("dbe7f2")] * (cols * cell) for _ in range(rows_n * cell)]
    for i, name in enumerate(order):
        img = OUT[name]
        ox = (i % cols) * cell + (cell - len(img[0])) // 2
        oy = (i // cols) * cell + (cell - len(img)) // 2
        for y, row in enumerate(img):
            for x, p in enumerate(row):
                if p[3]:
                    sheet[oy + y][ox + x] = p
    big = [[p for p in row for _ in range(6)] for row in sheet for _ in range(6)]
    write_png(os.path.join(ROOT, "art", "preview", "creatures_6x.png"), big)
    print("creatures ok", len(OUT))
