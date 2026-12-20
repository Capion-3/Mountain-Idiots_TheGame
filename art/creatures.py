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
# Cargo: what the jobs deliver (14 x 14)
# ---------------------------------------------------------------------------
BOX, BOXD, BOXL = rgb("d9a66b"), rgb("a8703f"), rgb("f1d29b")
CO = rgb("4e3328")


def pizza():
    rows = [
        "..............",
        "..............",
        "..............",
        "kkkkkkkkkkkkkk",
        "kLLLLLLLLLLLLk",
        "kLBBBBBBBBBBLk",
        "kLBByyyyyyBBLk",
        "kLBBBryryBBBLk",
        "kLBBBBryBBBBLk",
        "kLBBBBBBBBBBLk",
        "kDDDDDDDDDDDDk",
        "kkkkkkkkkkkkkk",
        "..............",
        "..............",
    ]
    return grid(rows, {"k": CO, "L": BOXL, "B": BOX, "D": BOXD, "r": rgb("e0473c"), "y": rgb("f6c453")})


def selfie():
    rows = [
        ".........kkkk.",
        "........kbbbbk",
        "........kbwbbk",
        "........kbbbbk",
        ".........kkkk.",
        "........kgk...",
        ".......kgk....",
        "......kgk.....",
        ".....kgk......",
        "....kgk.......",
        "...kgk........",
        "..kddk........",
        ".kddk.........",
        "..kk..........",
    ]
    return grid(rows, {"k": rgb("2f2a3a"), "b": rgb("5b6b8a"), "w": rgb("a8d8f0"), "g": rgb("c3cad6"),
                       "d": rgb("3a3448")})


def company_flag():
    rows = [
        ".kk...........",
        ".kpkkkkkkkkk..",
        ".kprrrrrrrrrk.",
        ".kprwwrwwwrrk.",
        ".kprrwrrwrrrk.",
        ".kprwwrwwwrrk.",
        ".kprrrrrrrrk..",
        ".kpkkkkkkkk...",
        ".kpk..........",
        ".kpk..........",
        ".kpk..........",
        ".kpk..........",
        "kkpkk.........",
        "kkkkk.........",
    ]
    return grid(rows, {"k": CO, "p": BOX, "r": rgb("e0473c"), "w": rgb("ffffff")})


def cocoa():
    rows = [
        "...w..w.......",
        "....w..w......",
        "...w..w.......",
        "..kkkkkkkk....",
        "..kccccccc k..".replace(" ", "k"),
        "..kMMMMMMMkkk.",
        "..kMLMMMMMk.k.",
        "..kMLMMMMMk.k.",
        "..kMMMMMMMkkk.",
        "..kMMMMMMMk...",
        "..kDDDDDDDk...",
        "...kkkkkkk....",
        "..............",
        "..............",
    ]
    return grid(rows, {"k": CO, "c": rgb("6b4027"), "M": rgb("e0473c"), "L": rgb("f28b7f"),
                       "D": rgb("a8423a"), "w": rgb("e3ebf3")})


def lamp():
    """A big film lamp (job 5, the cave)."""
    rows = [
        "...kkkkkkk....",
        "..kGGGGGGGk...",
        ".kGyyyyyyyGk..",
        ".kGyYYYYYyGk..",
        ".kGyYYYYYyGk..",
        ".kGyyyyyyyGk..",
        "..kGGGGGGGk...",
        "...kkkGkkk....",
        ".....kGk......",
        ".....kGk......",
        "....kGGGk.....",
        "...kGkkkGk....",
        "..kGk...kGk...",
        "..kk.....kk...",
    ]
    return grid(rows, {"k": rgb("2f2a3a"), "G": rgb("5b6b8a"), "y": rgb("f6c453"), "Y": rgb("fff0a0")})


def camera():
    """A chunky old camera (job 6: photograph the yeti tracks)."""
    rows = [
        "..............",
        "..............",
        "...kkk........",
        "..kGGGk.kkkk..",
        "kkkkkkkkkrrkk.",
        "kGGGGkkkkGGGGk",
        "kGGGkwwwkGGGGk",
        "kGGkwbbbwkGGGk",
        "kGGkwbLbwkGGGk",
        "kGGkwbbbwkGGGk",
        "kGGGkwwwkGGGGk",
        "kDDDDkkkDDDDDk",
        ".kkkkkkkkkkkk.",
        "..............",
    ]
    return grid(rows, {"k": rgb("2f2a3a"), "G": rgb("6b7080"), "D": rgb("4a4e5c"), "w": rgb("c3cad6"),
                       "b": rgb("3a5a8a"), "L": rgb("a8d8f0"), "r": rgb("e0473c")})


def yeti_track():
    """10 x 6 big yeti footprint pressed into the snow (decoration on the ground)."""
    rows = [
        ".d.d.d....",
        "..........",
        ".ddddd....",
        "dDDDDDd...",
        "dDDDDDDd..",
        ".dddddd...",
    ]
    return grid(rows, {"d": rgb("a9bfd6"), "D": rgb("8aa3bf")})


def cake():
    """A three-tier wedding cake (job 7)."""
    rows = [
        "......kk......",
        ".....kpk......",
        ".....kkk......",
        "....kWWWk.....",
        "....kpppk.....",
        "...kWWWWWk....",
        "...kWWWWWk....",
        "...kpppppk....",
        "..kWWWWWWWk...",
        "..kWWWWWWWk...",
        "..kSSSSSSSk...",
        "..kpppppppk...",
        ".kkkkkkkkkkk..",
        "..............",
    ]
    return grid(rows, {"k": rgb("8a6a5a"), "W": rgb("fffaf0"), "S": rgb("ead9c6"), "p": rgb("f5a3c0")})


def tooth():
    """A 'genuine' yeti tooth on a little cushion (job 8)."""
    rows = [
        "..............",
        "....kkkkk.....",
        "...kWWWWLk....",
        "...kWWWWLk....",
        "...kWWWWLk....",
        "....kWWLk.....",
        "....kWWLk.....",
        ".....kWk......",
        ".....kWk......",
        "......k.......",
        "..kkkkkkkkk...",
        ".kRRRRRRRRRk..",
        ".kDDDDDDDDDk..",
        "..kkkkkkkkk...",
    ]
    return grid(rows, {"k": rgb("3a2c36"), "W": rgb("fffaf0"), "L": rgb("d8cfc0"), "R": rgb("c0392b"),
                       "D": rgb("8a2a20")})


# ---------------------------------------------------------------------------
# Clients waiting at the summit (16 x 24, like small players; face right, flipped in game)
# ---------------------------------------------------------------------------
SKIN, SKIN_D, EYES = rgb("f6cfae"), rgb("d9a58a"), rgb("2a2230")


def client(kind):
    jackets = {"hiker": ("5fa55a", "3f7a3e"), "influencer": ("e86fa3", "b44a7c"),
               "boss": ("6b7080", "4a4e5c"), "watcher": ("b9a46a", "8a7748"),
               "director": ("2f2a3a", "1f1a28"), "bride": ("fffaf0", "e4dccf"),
               "curator": ("7a4a2c", "5a3420")}
    jl, jd = (rgb(c) for c in jackets[kind])
    img = blank(16, 24)
    if kind == "hiker":                                  # big backpack behind
        rect(img, 1, 11, 4, 8, rgb("a8703f")); rect(img, 1, 11, 4, 1, rgb("d9a66b"))
    rect(img, 4, 12, 9, 8, jl)                           # jacket
    rect(img, 4, 18, 9, 2, jd)
    rect(img, 5, 20, 3, 3, rgb("3a3448")); rect(img, 9, 20, 3, 3, rgb("3a3448"))  # legs
    rect(img, 5, 23, 3, 1, rgb("4e3328")); rect(img, 9, 23, 3, 1, rgb("4e3328"))  # boots
    for y in range(3, 12):                               # head
        for x in range(3, 14):
            dx, dy = (x + 0.5 - 8.5) / 5.6, (y + 0.5 - 7.5) / 4.8
            if dx * dx + dy * dy <= 1.0:
                put(img, x, y, SKIN if dx < 0.55 else SKIN_D)
    put(img, 10, 7, EYES); put(img, 12, 7, EYES)         # eyes (looking right)
    put(img, 11, 9, rgb("b0705a"))                       # mouth
    if kind == "hiker":                                  # orange beanie
        rect(img, 3, 2, 11, 3, rgb("f2a03d")); rect(img, 3, 4, 11, 1, rgb("c97a24")); put(img, 8, 1, rgb("f2a03d"))
    elif kind == "influencer":                           # sunglasses, phone up, blond hair
        rect(img, 3, 2, 11, 3, rgb("f6d46b")); put(img, 3, 5, rgb("f6d46b")); put(img, 3, 6, rgb("f6d46b"))
        rect(img, 9, 6, 5, 2, EYES)
        rect(img, 13, 9, 2, 4, rgb("2f2a3a")); put(img, 13, 9, rgb("a8d8f0"))
        rect(img, 12, 12, 2, 2, SKIN)
    elif kind == "boss":                                 # combover, tie
        rect(img, 4, 3, 9, 2, rgb("6b4027")); put(img, 12, 3, rgb("6b4027")); put(img, 13, 4, rgb("6b4027"))
        rect(img, 8, 12, 1, 6, rgb("e0473c")); rect(img, 7, 12, 3, 1, rgb("e0473c"))
        rect(img, 4, 12, 2, 1, rgb("ffffff")); rect(img, 11, 12, 2, 1, rgb("ffffff"))
    elif kind == "director":                             # beret, sunglasses, megaphone
        rect(img, 3, 2, 10, 2, rgb("c0392b")); put(img, 12, 1, rgb("c0392b")); put(img, 13, 2, rgb("c0392b"))
        rect(img, 9, 6, 5, 2, EYES)
        rect(img, 12, 12, 3, 3, rgb("f6c453")); put(img, 15, 11, rgb("f6c453")); put(img, 15, 15, rgb("f6c453"))
    elif kind == "bride":                                # veil, flowers, nervous sweat drop
        rect(img, 3, 2, 11, 3, rgb("c98b4a")); put(img, 3, 5, rgb("c98b4a"))
        rect(img, 2, 1, 3, 12, rgb("eef3f8")); put(img, 5, 1, rgb("eef3f8"))
        rect(img, 12, 13, 3, 3, rgb("e86fa3")); put(img, 13, 12, rgb("5fa55a"))
        put(img, 13, 4, rgb("a8d8f0"))
    elif kind == "curator":                              # bald top, monocle, bow tie
        rect(img, 4, 3, 2, 3, rgb("d8d8d8")); rect(img, 12, 4, 2, 2, rgb("d8d8d8"))
        rect(img, 11, 6, 3, 3, rgb("f6c453")); put(img, 12, 7, rgb("a8d8f0"))
        rect(img, 7, 12, 3, 1, rgb("c0392b")); put(img, 8, 13, rgb("c0392b"))
    elif kind == "watcher":                              # bucket hat, binoculars
        rect(img, 2, 3, 13, 1, rgb("7f8f4a")); rect(img, 4, 1, 9, 2, rgb("9aab5c"))
        rect(img, 10, 6, 2, 2, EYES); rect(img, 13, 6, 2, 2, EYES); put(img, 12, 6, EYES)
        rect(img, 10, 10, 4, 2, rgb("3a3448"))
    return outline(img, rgb("3a2c36"))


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
    "items/cargo/pizza": pizza(), "items/cargo/selfie": selfie(), "items/cargo/flag": company_flag(),
    "items/cargo/cocoa": cocoa(), "items/cargo/lamp": lamp(), "items/cargo/camera": camera(),
    "items/cargo/cake": cake(), "items/cargo/tooth": tooth(),
    "decor/yeti_track": yeti_track(),
    "characters/clients/hiker": client("hiker"), "characters/clients/influencer": client("influencer"),
    "characters/clients/boss": client("boss"), "characters/clients/watcher": client("watcher"),
    "characters/clients/director": client("director"),
    "characters/clients/bride": client("bride"), "characters/clients/curator": client("curator"),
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
