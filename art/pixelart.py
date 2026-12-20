"""Mountain Idiots - sample pixel art sheet.

Every sprite is a grid of characters; each character is a colour from a palette.
Writes PNGs with only the Python standard library.
"""
import os
import struct
import sys
import zlib

OUT = sys.argv[1] if len(sys.argv) > 1 else "out"
os.makedirs(OUT, exist_ok=True)

# ---------------------------------------------------------------------------
# PNG writer
# ---------------------------------------------------------------------------
def write_png(path, pixels):
    """pixels: list of rows, each a list of (r,g,b,a)."""
    h, w = len(pixels), len(pixels[0])
    raw = b"".join(b"\x00" + bytes(c for px in row for c in px) for row in pixels)
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)

CLEAR = (0, 0, 0, 0)

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from asset_paths import asset_path


def write_asset(root, name, img):
    """Game assets go into topic folders: assets/characters/rudy/idle.png, assets/tiles/rock.png, ..."""
    path = os.path.join(root, asset_path(name) + ".png")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    write_png(path, img)

def rgb(h):
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), 255)

def sprite(rows, pal):
    w = max(len(r) for r in rows)
    assert all(len(r) == w for r in rows), [len(r) for r in rows]
    return [[CLEAR if ch == "." else pal[ch] for ch in row] for row in rows]

def blank(w, h, color=CLEAR):
    return [[color] * w for _ in range(h)]

def paste(dst, src, x, y):
    for j, row in enumerate(src):
        for i, px in enumerate(row):
            if px[3] and 0 <= y + j < len(dst) and 0 <= x + i < len(dst[0]):
                dst[y + j][x + i] = px

def scale(img, k):
    return [[px for px in row for _ in range(k)] for row in img for _ in range(k)]

def flip(img):
    return [list(reversed(r)) for r in img]

# ---------------------------------------------------------------------------
# Palette: warm and a bit muted, coloured outlines instead of black
# ---------------------------------------------------------------------------
SKIN = {"S": rgb("f6cfae"), "s": rgb("b0705a"), "e": rgb("3a2c36"), "w": rgb("ffffff"),
        "r": rgb("f09a8c"), "m": rgb("8e4a4e")}
PANTS = {"P": rgb("5f5670"), "p": rgb("3a3448"), "D": rgb("86593f"), "d": rgb("4e3328")}
CREAM = {"b": rgb("efe4cf"), "c": rgb("c9b9a0")}

def player_palette(main, dark, light, jacket, jacket_dark, hair, hair_dark):
    pal = {"a": rgb(hair), "A": rgb(hair_dark)}
    pal.update(SKIN); pal.update(PANTS); pal.update(CREAM)
    pal.update({"H": rgb(main), "h": rgb(dark), "K": rgb(light), "J": rgb(jacket), "j": rgb(jacket_dark),
                "z": rgb("f2d7b6")})
    return pal

RED = player_palette("d6564a", "7a2a2e", "f4a48c", "c44a40", "6e262a", "7a4a32", "4e2e22")
BLUE = player_palette("4e80c8", "26386e", "96bdeb", "4270b4", "222f62", "e0b45c", "a87c34")

# ---------------------------------------------------------------------------
# The idiots: 20 x 24, big head, beanie with a pom-pom, scarf-less climbing jacket
# ---------------------------------------------------------------------------
HEAD = [
    "........hKh.........",
    ".......hKKKh........",
    ".....hhhHHHhhh......",
    "....hHHHHHHHHHHh....",
    "...hHKKHHHHHHHHHh...",
    "...hHKHHHHHHHHHHh...",
    "..hbbbbbbbbbbbbbbh..",
    "..hccccccccccccccch.",
]
HEAD[7] = "..hcccccccccccccch.."
FACE_OPEN = [
    "..saaSSSSSSSSSSaas..",
    "..sSSwwSSSSSSwwSSs..",
    "..sSSweSSSSSSweSSs..",
    "..sSrrSSSSSSSSrrSs..",
    "...sSSSSSmmSSSSSs...",
    "....ssSSSSSSSSss....",
]
FACE_SQUEEZE = [  # > <  eyes, mouth wide open
    "..saaSSSSSSSSSSaas..",
    "..sSeSSSSSSSSSSeSs..",
    "..sSSeeSSSSSSeeSSs..",
    "..sSrrSSSSSSSSrrSs..",
]
BODY = [
    ".....jJJJJzJJJJj....",
    "...jjJJJJJzJJJJJjj..",
    "..jJjJJJJJzJJJJJjJj.",
    "..jJjJJJJJzJJJJJjJj.",
    "..bbjJJJJJzJJJJJjbb.",
    "...bjjjjjjjjjjjjjb..",
]
IDIOT_IDLE = HEAD + FACE_OPEN + BODY + [
    ".....pPPPp.pPPPp....",
    ".....pPPPp.pPPPp....",
    "....dDDDDd.dDDDDd...",
    "....dddddd.dddddd...",
]

# Step frame: bobbed down one pixel, legs apart
IDIOT_STEP = ["...................."] + (HEAD + FACE_OPEN + BODY)[:20] + [
    "...pPPp......pPPp...",
    "..dDDDd......dDDDd..",
    "..ddddd......ddddd..",
]

# Jump: arms up and out, eyes squeezed, mouth open
IDIOT_JUMP = HEAD + FACE_SQUEEZE + [
    "bb.sSSSSSmmSSSSSs.bb",
    "jJ..ssSSSmmSSSss..Jj",
    ".jJj.jJJJJzJJJJj.jJj",
    "..jJjJJJJJzJJJJJjJj.",
    "....jJJJJJzJJJJJj...",
    "....jJJJJJzJJJJJj...",
    "....jjjjjjjjjjjjj...",
    ".....pPPPp.pPPPp....",
    "......pPPp.pPPp.....",
    "......dDDd.dDDd.....",
    "......dddd.dddd.....",
    "....................",
]
assert len(IDIOT_IDLE) == len(IDIOT_STEP) == len(IDIOT_JUMP) == 24, (len(IDIOT_IDLE), len(IDIOT_STEP), len(IDIOT_JUMP))

# ---------------------------------------------------------------------------
# Mountain tiles: 20 x 20
# ---------------------------------------------------------------------------
ROCK = {"R": rgb("8a776a"), "Q": rgb("9c897a"), "q": rgb("6e5e55"), "x": rgb("564a45"),
        "W": rgb("f7f9fc"), "V": rgb("d6e3ef"), "v": rgb("aebfd2"), "G": rgb("a2917f")}

ROCK_INSIDE = [
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRQQQRRRRRRRRRRRRRR",
    "RRRRRqqRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRQQRRR",
    "RRRRRRRRRRRRRRRRqRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRQQQRRRRRRRRR",
    "RRRRRRRRRqqqRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RQRRRRRRRRRRRRRRRRRR",
    "RqRRRRRRRRRRRRRRRQQR",
    "RRRRRRRRRRRRRRRRRRqR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
]

ROCK_CRACK = [
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRQRRRRRRRR",
    "RRRRRRRRRRQxRRRRRRRR",
    "RRRRRRRRRQxRRRRRRRRR",
    "RRRRRRRRRQxRRRRRRRRR",
    "RRRRRRRRQxRRRRRRRRRR",
    "RRRRRRRRQxxRRRRRRRRR",
    "RRRRRRRRRRQxRRRRRRRR",
    "RRRRRRRRRRRQxRRRRRRR",
    "RRRRRRRRRRRQxRRRRRRR",
    "RRRRRRRRRRQxRRRRRRRR",
    "RRRRRRRRRRRqRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRQQRRRRRRRRRRRRRRR",
    "RRRRqqRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
]

ROCK_STONE = [  # inside variant with an embedded stone
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRqRRR",
    "RRRRRRRRRRRRRRRqqRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRxxxxxRRRRRRRRR",
    "RRRRRxGGGQQxRRRRRRRR",
    "RRRRxGGGGGQQxRRRRRRR",
    "RRRRxGGGGGGGxRRRRRRR",
    "RRRRxqGGGGGGxRRRRRRR",
    "RRRRRxqqGGGxRRRRRRRR",
    "RRRRRRxxxxxRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRQQRRRRRRRRRRRRRRRR",
    "RRRQRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRqRRRRR",
    "RRRRRRRRRRRRRqqRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRQQRRR",
    "RRRRRRRRRRRRRRRRRRRR",
]

SNOW_TOP = [  # rock with snow on top, drips over the edge, shadow under the snow
    "WWWWWWWWWWWWWWWWWWWW",
    "WWWWWWWWWWWWWWWWWWWW",
    "WWWWWWWWWWWWWWWWWWWW",
    "WWWVWWWWWWWWWVWWWWWW",
    "VVVVVWWWVVVVVVVWWVVV",
    "vVVVVVVVVvvVVVVVVVvv",
    "qvvVVvvvvqqvVVvvvvqq",
    "qqqvvqqqqqqqvvqqqqqq",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRQQRRRR",
    "RRRRRRRRRRRRRRRqqRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRQQQRRRRRRRRRRRRR",
    "RRRRRRqqRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRRRRRR",
]

def with_left_edge(tile):
    """Darker outline on the left side, for rock exposed to air on the left."""
    out = [list(r) for r in tile]
    for y in range(len(out)):
        if out[y][0] in "RQqG":
            out[y][0] = "x"
            if out[y][1] in "RQG":
                out[y][1] = "q"
    return ["".join(r) for r in out]

def with_right_edge(tile):
    return [r[::-1] for r in with_left_edge([r[::-1] for r in tile])]

def snow_corner_left(tile):
    """Snow that rounds off over the left edge."""
    out = [list(r) for r in with_left_edge(tile)]
    for y, n in [(0, 2), (1, 1)]:
        for x in range(n):
            out[y][x] = "."
    out[2][0] = "V"
    out[3][0] = "V"
    out[4][0] = "v"
    out[5][0] = "v"
    return ["".join(r) for r in out]

def snow_corner_right(tile):
    return [r[::-1] for r in snow_corner_left([r[::-1] for r in tile])]

# ---------------------------------------------------------------------------
# Checkpoint flag 20 x 24 and Kaboomer 20 x 20
# ---------------------------------------------------------------------------
FLAG_PAL = {"o": rgb("5a4a44"), "O": rgb("8a776a"), "F": rgb("c3cad6"), "f": rgb("8e97a8"),
            "g": rgb("5fae6e"), "G": rgb("3e7c4c")}
FLAG_OFF = [
    "......O.............",
    ".....oOo............",
    "......OFFFFFFFFf....",
    "......OFFFFFFFFFFf..",
    "......OFFFFFFFFf....",
    "......OFFFFFf.......",
    "......OFf...........",
    "......O.............",
    "......O.............",
    "......O.............",
    "......O.............",
    "......O.............",
    "......O.............",
    "......O.............",
    "......O.............",
    "......O.............",
    "......O.............",
    "......O.............",
    "......O.............",
    "......O.............",
    "......O.............",
    ".....oOo............",
    "....ooooo...........",
    "....................",
]
FLAG_ON = [r.replace("F", "g").replace("f", "G") for r in FLAG_OFF]

KAB_PAL = {"k": rgb("2f2a3a"), "K": rgb("4a4360"), "L": rgb("6d6488"), "e": rgb("ffffff"),
           "p": rgb("e0473c"), "y": rgb("f6c453"), "u": rgb("c98b4a"), "d": rgb("2f2a3a")}
KABOOMER = [
    "............y.......",
    "...........yp.......",
    "..........u.........",
    ".........u..........",
    "......kkkukkk.......",
    "....kkKKKKKKKkk.....",
    "...kKKLLKKKKKKKk....",
    "..kKKLLKKKKKKKKKk...",
    "..kKLKKeeKKKeeKKk...",
    "..kKKKKekKKKkeKKk...",
    "..kKKKKKKKKKKKKKk...",
    "..kKKKKKkkkkKKKKk...",
    "..kKKKKkpppkKKKKk...",
    "...kKKKKKKKKKKKk....",
    "....kkKKKKKKKkk.....",
    "......kkkkkkk.......",
    "......kd...dk.......",
    "......kd...dk.......",
    ".....kkd...dkk......",
    "....................",
]

# ---------------------------------------------------------------------------
# Render individual PNGs (1x) and a preview sheet
# ---------------------------------------------------------------------------
sprites = {
    "red_idle": sprite(IDIOT_IDLE, RED), "red_step": sprite(IDIOT_STEP, RED), "red_jump": sprite(IDIOT_JUMP, RED),
    "blue_idle": sprite(IDIOT_IDLE, BLUE), "blue_step": sprite(IDIOT_STEP, BLUE), "blue_jump": sprite(IDIOT_JUMP, BLUE),
    "rock": sprite(ROCK_INSIDE, ROCK), "rock_stone": sprite(ROCK_STONE, ROCK), "rock_crack": sprite(ROCK_CRACK, ROCK),
    "snow_top": sprite(SNOW_TOP, ROCK),
    "snow_corner_left": sprite(snow_corner_left(SNOW_TOP), ROCK),
    "snow_corner_right": sprite(snow_corner_right(SNOW_TOP), ROCK),
    "rock_left": sprite(with_left_edge(ROCK_INSIDE), ROCK), "rock_right": sprite(with_right_edge(ROCK_INSIDE), ROCK),
    "flag_off": sprite(FLAG_OFF, FLAG_PAL), "flag_on": sprite(FLAG_ON, FLAG_PAL),
    "kaboomer": sprite(KABOOMER, KAB_PAL),
}
for name, img in sprites.items():
    write_png(os.path.join(OUT, name + ".png"), img)

SKY = rgb("b6d6ee")
SKY_LOW = rgb("d6e8f4")

# Little test scene, 24 x 12 tiles at 20 px, drawn at game scale (2x) -> 960 x 480
LEVEL = [
    "........................",
    "........................",
    "..................G.....",
    "................#####...",
    "................#####...",
    "..........C.....#####...",
    ".........####...#####...",
    "...S.....####...#####...",
    "#######..####..######...",
    "#######..####..######...",
    "#######..####..######...",
    "#######..####..######...",
]
TW = 20
H, W = len(LEVEL), len(LEVEL[0])
scene = blank(W * TW, H * TW)
for y in range(H * TW):  # sky gradient
    t = y / (H * TW)
    c = tuple(int(SKY[i] * (1 - t) + SKY_LOW[i] * t) for i in range(3)) + (255,)
    scene[y] = [c] * (W * TW)

# distant mountains: two flat layers, lighter = further away
def ridge(color, base, peaks):
    for x in range(W * TW):
        hgt = 0
        for px, ph, pw in peaks:
            hgt = max(hgt, ph - abs(x - px) * ph / pw)
        for y in range(int(base - hgt), H * TW):
            if 0 <= y < H * TW:
                scene[y][x] = color
ridge(rgb("c9dcec"), 150, [(60, 70, 90), (210, 100, 120), (330, 60, 80), (430, 90, 100)])
ridge(rgb("aec6dc"), 190, [(120, 60, 80), (280, 80, 90), (400, 50, 70)])
for y in range(160, 175):  # snowy tips on the near ridge are implied by the lighter far ridge
    pass

def solid(c, r):
    return 0 <= r < H and 0 <= c < W and LEVEL[r][c] == "#"

for r in range(H):
    for c in range(W):
        if not solid(c, r):
            continue
        top, left, right = not solid(c, r - 1), not solid(c - 1, r), not solid(c + 1, r)
        if top and left: t = "snow_corner_left"
        elif top and right: t = "snow_corner_right"
        elif top: t = "snow_top"
        elif left: t = "rock_left"
        elif right: t = "rock_right"
        else:
            v = (c * 7 + r * 13) % 11
            t = "rock_stone" if v == 0 else ("rock_crack" if v == 5 else "rock")
        paste(scene, sprites[t], c * TW, r * TW)

paste(scene, sprites["flag_on"], 10 * TW, 5 * TW - 4)
paste(scene, sprites["flag_off"], 18 * TW, 2 * TW - 4)
paste(scene, sprites["red_idle"], 3 * TW, 8 * TW - 24)
paste(scene, sprites["blue_jump"], 5 * TW + 6, 6 * TW - 6)
paste(scene, sprites["kaboomer"], 11 * TW, 6 * TW - 20)

# chain between the two idiots: a sagging line of small links
import math
ax, ay = 3 * TW + 16, 8 * TW - 10
bx, by = 5 * TW + 10, 6 * TW + 8
LINK, LINK_D = rgb("7c7488"), rgb("4a4458")
for i in range(1, 12):
    t = i / 12
    x = ax + (bx - ax) * t
    y = ay + (by - ay) * t + math.sin(t * math.pi) * 10
    for dx, dy, col in [(0, 0, LINK), (1, 0, LINK), (0, 1, LINK_D), (1, 1, LINK_D)]:
        xx, yy = int(x) + dx, int(y) + dy
        if 0 <= yy < len(scene) and 0 <= xx < len(scene[0]):
            scene[yy][xx] = col

write_png(os.path.join(OUT, "scene_2x.png"), scale(scene, 2))

# Character sheet: all frames of both idiots + flag + kaboomer, 6x
sheet = blank(8 * 22, 2 * 26, rgb("efe6d8"))
for i, n in enumerate(["red_idle", "red_step", "red_jump", "blue_idle", "blue_step", "blue_jump"]):
    paste(sheet, sprites[n], 2 + (i % 3) * 22 + (i // 3) * 0, 1 + (i // 3) * 26)
paste(sheet, sprites["flag_off"], 2 + 3 * 22 + 4, 1)
paste(sheet, sprites["flag_on"], 2 + 4 * 22, 1)
paste(sheet, sprites["kaboomer"], 2 + 3 * 22 + 4, 1 + 26 + 4)
tiles = ["snow_corner_left", "snow_top", "snow_corner_right", "rock_left", "rock", "rock_crack", "rock_stone", "rock_right"]
tile_sheet = blank(len(tiles) * 22, 22, rgb("efe6d8"))
for i, n in enumerate(tiles):
    paste(tile_sheet, sprites[n], 1 + i * 22, 1)
write_png(os.path.join(OUT, "characters_6x.png"), scale(sheet, 6))
write_png(os.path.join(OUT, "tiles_6x.png"), scale(tile_sheet, 6))
print("ok", OUT)

# ===========================================================================
# THE CAST: four idiots with personality (20 x 24), one per ability
# ===========================================================================
def pal(**kw):
    p = dict(SKIN)
    p.update({k: rgb(v) for k, v in kw.items()})
    return p

# ANCHOR - big, slow, unbothered. Huge beard, sleepy eyes, flat beanie, round belly.
ANCHOR_PAL = pal(H="5f8a55", h="31492e", K="8db57f", b="efe4cf", c="c9b9a0",
                 a="8a5a3c", A="5c3a26", J="d9a441", j="7c5a22", P="5f5670", p="3a3448",
                 D="86593f", d="4e3328", z="f2d7b6")
ANCHOR = [
    "....................",
    "......hhhhhhhh......",
    ".....hHHHHHHHHh.....",
    "....hHKKHHHHHHHh....",
    "...hHKHHHHHHHHHHh...",
    "..hbbbbbbbbbbbbbbh..",
    "..hccccccccccccccch.",
    "..sSSSSSSSSSSSSSSs..",
    "..sSeeeSSSSSSeeeSs..",
    "..sSSSSSSrrSSSSSSs..",
    "..saSSSSSSSSSSSSas..",
    "..saaaSSSAAASSaaas..",
    "..saaaaaaaaaaaaaas..",
    "...aaaaaaaaaaaaaa...",
    ".jjjJaaaaAaaaaaJjjj.",
    "jJJJJJaaaaaaaaJJJJJj",
    "jJjJJJJJaaaaJJJJJjJj",
    "jJjJJJJJJJJJJJJJJjJj",
    "bbjJJJJJJJJJJJJJJjbb",
    "bbjJJJJJJJJJJJJJJjbb",
    "..jjjjjjjjjjjjjjjj..",
    "...pPPPPp..pPPPPp...",
    "..dDDDDDDd.dDDDDDDd.",
    "..dddddddd.dddddddd.",
]
ANCHOR[6] = "..hcccccccccccccch.."

# HOPPER - small, hyper, can't stand still. Spiky hair, sweatband, huge eyes, tongue out.
HOPPER_PAL = pal(H="e8c547", h="9a7a1e", K="fff0a0", b="f26b5b", c="b94338",
                 a="e8c547", A="9a7a1e", J="5ec4b6", j="2b7d72", P="f26b5b", p="9e3b31",
                 D="ffffff", d="9aa3b5", t="f07c8c", z="ffffff")
HOPPER = [
    "....................",
    "......h......h......",
    "....h.hK..h.hK......",
    "...hKhhKhhKhHKh.....",
    "....hHHHHHHHHHHhh...",
    "...hHHHHHHHHHHHHh...",
    "...hbbbbbbbbbbbbh...",
    "...hccccccccccccch..",
    "...sSSSSSSSSSSSSs...",
    "...swwwSSSSSSwwws...",
    "...sweeSSSSSSeews...",
    "...swwwSSSSSSwwws...",
    "...sSrrSSmmSSrrSs...",
    "....sSSSStmSSSSs....",
    ".....sssSSSSsss.....",
    "......jJJzJJj.......",
    "....bjJJJzJJJjb.....",
    ".....jJJJzJJJj......",
    ".....jjjjjjjjj......",
    "......pPP.pPP.......",
    "......pPP.pPP.......",
    ".....dDDD.dDDD......",
    ".....dddd.dddd......",
    "....................",
]
HOPPER[7] = "...hcccccccccccch..."

# SWINGER - show-off. Goggles pushed up, long scarf flying, big confident grin.
SWINGER_PAL = pal(H="8d5bb8", h="4b2d68", K="c8a2e8", g="7fd1e8", G="2e6f86", o="3a2c36",
                  a="3a2c36", A="1e161c", J="8d5bb8", j="4b2d68", f="f29b38", F="b8621a",
                  P="5f5670", p="3a3448", D="86593f", d="4e3328", z="f2d7b6")
SWINGER = [
    "....................",
    "......aaaaaaa.......",
    "....aaAaaaaaaaa.....",
    "...aaaaaaaaaaaaa....",
    "..oooooooooooooooo..",
    "..ogggGooooogggGoo..",
    "..oggggooooogggggo..",
    "..aoooooooooooooa...",
    "..aSSSSSSSSSSSSSSs..",
    "..sSSeeSSSSSSeeSSs..",
    "..sSSSSSSSSSSSSSSs..",
    "..sSrrSSSSSSSSrrSs..",
    "...sSSwwwwwwwwSSs...",
    "....ssSSSSSSSSss....",
    "..fffffffffffffFFff.",
    "...FFfJJJJzJJJJffFFf",
    "...sjJJJJJzJJJJJjsFf",
    "...SjJJJJJzJJJJJjS.f",
    "....jJJJJJzJJJJJj...",
    "....jjjjjjjjjjjjj...",
    ".....pPPPp.pPPPp....",
    ".....pPPPp.pPPPp....",
    "....dDDDDd.dDDDDd...",
    "....dddddd.dddddd...",
]

# YANKER - grumpy. Unibrow, big moustache, rope coiled over the shoulder, helmet.
YANKER_PAL = pal(H="d6564a", h="7a2a2e", K="f4a48c", l="ffd766",
                 a="6b4630", A="3e2a1d", J="4e80c8", j="26386e", R="c9a46a", r2="8a6a3a",
                 P="5f5670", p="3a3448", D="86593f", d="4e3328", z="f2d7b6", y="c9a46a", Y="8a6a3a")
YANKER = [
    "....................",
    "......hhhhhhhh......",
    ".....hHHHlHHHHh.....",
    "....hHKKHHHHHHHh....",
    "...hHKHHHHHHHHHHh...",
    "..hhhhhhhhhhhhhhhhh.",
    "...sSSSSSSSSSSSSSs..",
    "...saaaaaaaaaaaaas..",
    "...sSSeSSSSSSSeSSs..",
    "...sSSeSSSSSSSeSSs..",
    "...sSSSSSSSSSSSSSs..",
    "...sSaaaaaaaaaaaSs..",
    "...saaaAAAAAAaaaas..",
    "....sSSSSmmmSSSSs...",
    ".....ssSSSSSSSss....",
    "....yYYyJJzJJJJj....",
    "...yY..YyJzJJJJJj...",
    "..sY....YJzJJJJJjs..",
    "..SyY..YyJzJJJJJjS..",
    "....yYYyjjjjjjjjj...",
    ".....pPPPp.pPPPp....",
    ".....pPPPp.pPPPp....",
    "....dDDDDd.dDDDDd...",
    "....dddddd.dddddd...",
]
YANKER[5] = "..hhhhhhhhhhhhhhhh.."

# ===========================================================================
# KABOOMER as Bastian built it: a square on two legs, one big eye, moods
# ===========================================================================
KB = {"k": rgb("3a2f3f"), "K": rgb("a8423a"), "L": rgb("d8675b"), "M": rgb("7a2c2a"),
      "w": rgb("ffffff"), "e": rgb("2a2230"), "u": rgb("c98b4a"), "y": rgb("f6c453"), "p": rgb("e0473c"),
      "B": rgb("2a2230")}
KABOOMER_CALM = [
    "..........yp........",
    ".........u..........",
    ".........u..........",
    "...kkkkkkukkkkkk....",
    "...kLLLKKKKKKKKk....",
    "...kLKKKKKKKKKKk....",
    "...kKKKKwwwwKKKk....",
    "...kKKKwwwwwwKKk....",
    "...kKKKwwweewKKk....",
    "...kKKKwwweewKKk....",
    "...kKKKKwwwwKKKk....",
    "...kKKKKKKKKKKKk....",
    "...kKKKKKKKKKKMk....",
    "...kMMMMMMMMMMMk....",
    "...kkkkkkkkkkkkk....",
    ".....kk....kk.......",
    ".....kk....kk.......",
    "....kkk...kkk.......",
    "....................",
    "....................",
]
KABOOMER_ANGRY = [
    "..........yp........",
    ".........upy........",
    ".........u..........",
    "...kkkkkkukkkkkk....",
    "...kLLLKKKKKKKKk....",
    "...kLKKBBKKKKKKk....",
    "...kKKKKBBBBKKKk....",
    "...kKKwwwwBBBBKk....",
    "...kKwwwwwwwwKKk....",
    "...kKwwweeewwKKk....",
    "...kKwwweeewwKKk....",
    "...kKwwwwwwwwKKk....",
    "...kKKwwwwwwKKMk....",
    "...kMMMMMMMMMMMk....",
    "...kkkkkkkkkkkkk....",
    "....kk......kk......",
    "...kk........kk.....",
    "..kkk........kkk....",
    "....................",
    "....................",
]

# Cabbage plant (P): eat it for fart double-jumps
CAB = {"g": rgb("7cc26b"), "G": rgb("4f9446"), "D": rgb("2f6a34"), "l": rgb("b8e6a0"),
       "s": rgb("6b4a35"), "S": rgb("8a6446"), "e": rgb("2a2230"), "r": rgb("f09a8c")}
CABBAGE = [
    "....................",
    "....................",
    "....................",
    "........DD..........",
    "......DDggDD........",
    "....DDgglggGDD......",
    "...DggglllgggGD.....",
    "..DGgglllggggGGD....",
    "..DGggegggggegGD....",
    "..DGggggggggggGD....",
    "..DGGgrggrggrgGD....",
    "...DGGggGGggGGD.....",
    "..DlDDGGGGGGDDlD....",
    ".DllD.DDDDDD.DllD...",
    "..DD..........DD....",
    "..ssSSSSSSSSSSss....",
    "...ssssssssssss.....",
    "....................",
    "....................",
    "....................",
]
CABBAGE = [r.replace("grggrggrg", "ggggmgggg") for r in CABBAGE]
CAB["m"] = rgb("8e4a4e")

# Jump pad (J): 3 tiles wide, springs under a bouncy top
PADP = {"t": rgb("f26b5b"), "T": rgb("b94338"), "h": rgb("ffb0a6"), "m": rgb("9aa3b5"),
        "M": rgb("5f6678"), "y": rgb("f6c453"), "Y": rgb("b98c2a")}
PAD_ROWS = [
    "hhhhhhhhhhhhhhhhhhhh",
    "tttttttttttttttttttt",
    "TTTTTTTTTTTTTTTTTTTT",
    "...M.M......M.M.....",
    "..M.M......M.M......",
    "...M.M......M.M.....",
    "..M.M......M.M......",
    "yYyYyYyYyYyYyYyYyYyY",
    "MMMMMMMMMMMMMMMMMMMM",
    "mmmmmmmmmmmmmmmmmmmm",
]

cast = [("anchor", ANCHOR, ANCHOR_PAL), ("hopper", HOPPER, HOPPER_PAL),
        ("swinger", SWINGER, SWINGER_PAL), ("yanker", YANKER, YANKER_PAL)]
for name, rows, p in cast:
    write_png(os.path.join(OUT, name + ".png"), sprite(rows, p))

props = {"kaboomer_calm": sprite(KABOOMER_CALM, KB), "kaboomer_angry": sprite(KABOOMER_ANGRY, KB),
         "cabbage": sprite(CABBAGE, CAB), "pad": sprite(PAD_ROWS, PADP)}
for n, img in props.items():
    write_png(os.path.join(OUT, n + ".png"), img)

cast_sheet = blank(4 * 26 + 2, 28, rgb("efe6d8"))
for i, (name, rows, p) in enumerate(cast):
    paste(cast_sheet, sprite(rows, p), 3 + i * 26, 2)
write_png(os.path.join(OUT, "cast_6x.png"), scale(cast_sheet, 6))

prop_sheet = blank(4 * 24 + 40, 26, rgb("efe6d8"))
paste(prop_sheet, props["kaboomer_calm"], 2, 3)
paste(prop_sheet, props["kaboomer_angry"], 26, 3)
paste(prop_sheet, props["cabbage"], 50, 3)
for k in range(3):
    paste(prop_sheet, props["pad"], 74 + k * 20, 13)
write_png(os.path.join(OUT, "props_6x.png"), scale(prop_sheet, 6))
print("cast ok")

# ===========================================================================
# Game assets: `python3 art/pixelart.py art/preview assets` also writes the
# sprites the game loads into the second folder (1 pixel = 1 pixel; the game scales 2x).
# ===========================================================================
# ---------------------------------------------------------------------------
# KABOOMER v2: a little box guy on stubby boots with a fuse like a hair tuft.
# Calm: sleepy half-closed eye, content smile, rosy cheeks - looks harmless.
# Angry: eye wide open, slanted brow, gritted teeth, flushed, sparking fuse.
# The pupil is NOT drawn here: the game draws it so it can look at the player.
# 20 x 16 face/body + separate 20 x 4 legs (two walking poses).
# ---------------------------------------------------------------------------
KB2_CALM_PAL = {"k": rgb("3a2a44"), "B": rgb("9a5bb5"), "L": rgb("c38ad8"), "D": rgb("6e3d86"),
                "n": rgb("6e3d86"), "w": rgb("ffffff"), "r": rgb("f29bb2"), "m": rgb("3a2a44"),
                "u": rgb("c98b4a"), "y": rgb("f6c453"), "o": rgb("f08a3c")}
KB2_ANGRY_PAL = dict(KB2_CALM_PAL)
KB2_ANGRY_PAL.update({"B": rgb("c0446e"), "L": rgb("e07a98"), "D": rgb("86274a"), "e": rgb("3a2a44"),
                      "t": rgb("ffffff"), "T": rgb("3a2a44"), "y": rgb("fff0a0"), "o": rgb("e0473c")})
KAB_CALM = [
    ".........yo.........",
    "..........u.........",
    ".........u..........",
    "..kkkkkkkukkkkkkkk..",
    "..kLLLBBBBBBBBBBBk..",
    "..kLBBBBBBBBBBBBBk..",
    "..kBBBBwwwwwwBBBBk..",
    "..kBBBnnnnnnnnBBBk..",
    "..kBBBwwwwwwwwBBBk..",
    "..kBBBBwwwwwwBBBBk..",
    "..kBBBBBBBBBBBBBBk..",
    "..kBBrrBmBBmBrrBBk..",
    "..kBBBBBBmmBBBBBBk..",
    "..kDBBBBBBBBBBBDDk..",
    "..kDDDDDDDDDDDDDDk..",
    "..kkkkkkkkkkkkkkkk..",
]
KAB_ANGRY = [
    "........yoy.........",
    ".........ou.........",
    ".........u..........",
    "..kkkkkkkukkkkkkkk..",
    "..kLLLBBBBBBBBBBBk..",
    "..kLBeeeBBBBBBBBBk..",
    "..kBBBBBeeeeBBBBBk..",
    "..kBBBwwwwwweeBBBk..",
    "..kBBwwwwwwwwwwBBk..",
    "..kBBwwwwwwwwwwBBk..",
    "..kBBBwwwwwwwwBBBk..",
    "..kBBBBBBBBBBBBBBk..",
    "..kBBtTtTtTtTtTBBk..",
    "..kDBBBBBBBBBBBDDk..",
    "..kDDDDDDDDDDDDDDk..",
    "..kkkkkkkkkkkkkkkk..",
]
KAB_LEG_PAL = {"k": rgb("3a2a44"), "b": rgb("86593f"), "d": rgb("4e3328")}
KAB_LEGS_A = [
    "....kk......kk......",
    "....kk......kk......",
    "...bbbb....bbbb.....",
    "...dddd....dddd.....",
]
KAB_LEGS_B = [
    ".....kk....kk.......",
    "....kk......kk......",
    "..bbbb......bbbb....",
    "..dddd......dddd....",
]
def flash(img):
    """Fuse blinking: the whole sprite goes almost white."""
    # keep the dark outline, eye and mouth so it still reads against the snow
    return [[px if not px[3] or sum(px[:3]) < 200 else
             ((255, 255, 255, 255) if sum(px[:3]) > 500 else (240, 232, 246, 255)) for px in row] for row in img]

kab = {
    "kaboomer_calm": sprite(KAB_CALM, KB2_CALM_PAL),
    "kaboomer_angry": sprite(KAB_ANGRY, KB2_ANGRY_PAL),
    "kaboomer_legs_a": sprite(KAB_LEGS_A, KAB_LEG_PAL),
    "kaboomer_legs_b": sprite(KAB_LEGS_B, KAB_LEG_PAL),
}
kab["kaboomer_calm_flash"] = flash(kab["kaboomer_calm"])
kab["kaboomer_angry_flash"] = flash(kab["kaboomer_angry"])

# preview: calm and angry with a pupil drawn in, on legs
def with_pupil(img, x, y, size):
    out = [list(r) for r in img]
    for j in range(size):
        for i in range(size):
            out[y + j][x + i] = rgb("2a2230")
    return out
kab_sheet = blank(4 * 24, 24, rgb("efe6d8"))
for i, (face, px, py, sz) in enumerate([("kaboomer_calm", 9, 8, 2), ("kaboomer_angry", 9, 8, 3),
                                         ("kaboomer_calm_flash", 9, 8, 2), ("kaboomer_angry_flash", 9, 8, 3)]):
    paste(kab_sheet, with_pupil(kab[face], px, py, sz), 2 + i * 24, 2)
    paste(kab_sheet, kab["kaboomer_legs_a" if i % 2 == 0 else "kaboomer_legs_b"], 2 + i * 24, 18)
write_png(os.path.join(OUT, "kaboomer_6x.png"), scale(kab_sheet, 6))

if len(sys.argv) > 2:
    ADIR = sys.argv[2]
    os.makedirs(ADIR, exist_ok=True)
    game = {n: sprites[n] for n in ["rock", "rock_stone", "rock_crack", "rock_left", "rock_right",
                                    "snow_top", "snow_corner_left", "snow_corner_right", "flag_off", "flag_on"]}
    game["cabbage"] = props["cabbage"]
    game.update(kab)
    # (character frames are exported further down, with the animations)
    for n, img in game.items():
        write_asset(sys.argv[2], n, img)
    print("assets ok", len(game))

# ===========================================================================
# EXTRA PACK: decorations, effects and things for later (2026-12-20)
# ===========================================================================
def add_outline(img, color):
    """Coloured outline around every shape (pixels next to transparency)."""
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

def blob(w, h, cx, cy, rx, ry, light, mid, dark):
    """Soft round shape lit from the top-left."""
    img = blank(w, h)
    for y in range(h):
        for x in range(w):
            dx, dy = (x + 0.5 - cx) / rx, (y + 0.5 - cy) / ry
            d = dx * dx + dy * dy
            if d <= 1.0:
                shade = dx * 0.6 + dy * 0.8
                img[y][x] = light if shade < -0.35 else (dark if shade > 0.35 else mid)
    return img

EX = {
    # pine
    "N": rgb("4f8a5b"), "n": rgb("2f5e3d"), "M": rgb("75b07a"), "W": rgb("f7f9fc"), "V": rgb("d6e3ef"),
    "t": rgb("7a5236"), "T": rgb("4e3328"),
    # sign / plank
    "P": rgb("c99a5e"), "p": rgb("8a6236"), "q": rgb("5c4028"), "a": rgb("3a2c36"),
    # ice
    "I": rgb("bfe6f5"), "i": rgb("8ccbe6"), "j": rgb("5a9fc4"), "w": rgb("ffffff"),
    # goat
    "G": rgb("efe8dc"), "g": rgb("c9bfae"), "h": rgb("6b5a4e"), "e": rgb("2a2230"), "k": rgb("3a2c36"),
    "r": rgb("f29bb2"),
    # snowman
    "S": rgb("ffffff"), "s": rgb("c9d8e8"), "o": rgb("f08a3c"), "c": rgb("d6564a"), "C": rgb("7a2a2e"),
    # pad
    "R": rgb("e0574a"), "Q": rgb("ffb0a6"), "x": rgb("8a2f2a"), "m": rgb("9aa3b5"), "z": rgb("5f6678"),
    "y": rgb("f6c453"), "Y": rgb("b98c2a"),
}

PINE = [
    ".........WW.........",
    "........WWWV........",
    "........NMNn........",
    ".......WWWWVV.......",
    "......NMNNNNnn......",
    "......NNNNNNnn......",
    ".....WWWWWWVVVV.....",
    ".....NMNNNNNNnnn....",
    "....NMNNNNNNNNnnn...",
    "....NNNNNNNNNNNnn...",
    "...WWWWWWWWVVVVVV...",
    "...NMNNNNNNNNNNnnn..",
    "..NMNNNNNNNNNNNNnnn.",
    "..NNNNNNNNNNNNNNNnn.",
    "..nNNNNNNNNNNNNNnnn.",
    ".WWWWWWWWWWVVVVVVVV.",
    ".NMNNNNNNNNNNNNNNnnn",
    "NMNNNNNNNNNNNNNNNNnn",
    "NNNNNNNNNNNNNNNNNNnn",
    "nnNNNNNNNNNNNNNNNnnn",
    ".nnnnnnnttTTnnnnnnn.",
    "........ttTT........",
    "........ttTT........",
    ".......ttttTT.......",
]
BUSH = [
    "......WWWWVV........",
    "....WWWWWWWWVV......",
    "...NMMWWWWVVNnn.....",
    "..NMMNNNNNNNNNnn.WV.",
    ".NMNNNNNNNNNNNNnWWVV",
    ".NNNNNNNNNNNNNNnNNnn",
    "nNNNNNNNNNNNNNNNNNnn",
    "nnNNNNNNNNNNNNNNNnnn",
    ".nnnnnnnnnnnnnnnnnn.",
]
SIGN = [
    "....................",
    "..aaaaaaaaaaaaaaa...",
    "..aPPPPPPPPPPPPPpa..",
    "..aPPPPPPPaPPPPPpa..",
    "..aPPPPPPPaaPPPPpa..",
    "..aPPaaaaaaaaPPPpa..",
    "..aPPaaaaaaaaaPPpa..",
    "..aPPaaaaaaaaPPPpa..",
    "..aPPPPPPPaaPPPPpa..",
    "..apPPPPPPaPPPPPpa..",
    "..appppppppppppppa..",
    "..aaaaaaaaaaaaaaaa..",
    "........aqpa........",
    "........aqpa........",
    "........aqpa........",
    "........aqpa........",
    "........aqpa........",
    "........aqpa........",
    ".......aaqpaa.......",
    "......aaaaaaaa......",
]
ICE = [
    "wwwwwwwwwwwwwwwwwwww",
    "wIIIIIIIIIIIIIIIIIIi",
    "wIwwIIIIIIIIIIIIIIIi",
    "wIwIIIIIIIIIIIIIIIIi",
    "wIIIIIIIIIIIIIjIIIIi",
    "wIIIIIIIIIIIIjIIIIIi",
    "wIIIIIIIIIIIjIIIIIIi",
    "wIIIIIIIIIIjjIIIIIIi",
    "wIIIIIIIIIIIIjIIIIIi",
    "wIIIIIwwIIIIIIIIIIIi",
    "wIIIIwwIIIIIIIIIIIIi",
    "wIIIIIIIIIIIIIIIIIIi",
    "wIIIIIIIIIIIIIIIIIIi",
    "wIIIjIIIIIIIIIIIIIIi",
    "wIIIIjIIIIIIIIIwwIIi",
    "wIIIIIjIIIIIIIIIwIIi",
    "wIIIIIIIIIIIIIIIIIIi",
    "wIIIIIIIIIIIIIIIIIIi",
    "wIIIIIIIIIIIIIIIIIIi",
    "iiiiiiiiiiiiiiiiiiij",
]
PLANK = [
    "WWWWVVWWWWWWWVVWWWWW",
    "aPPPPPPPPaPPPPPPPPPa",
    "aPPpPPPPPaPPPPPpPPPa",
    "apppppppppppppppppppa"[:20],
    "aaaaaaaaaaaaaaaaaaaa",
    ".aq..............qa.",
    ".aq..............qa.",
    ".aa..............aa.",
]
GOAT = [
    "....hh....hh........",
    "...h.hh..hh.h.......",
    "......hhhh..........",
    ".....kGGGGk.........",
    "....kGGGGGGk........",
    "...kGGeGGeGGk.......",
    "...kGGGGGGGGk.......",
    "...kGrGGGGrGk.......",
    "....kGGkkGGk........",
    ".....kGggGk.........",
    "......kggk..........",
    ".....kGGGGkkkkkkk...",
    "....kGGGGGGGGGGGGk..",
    "....kGGGGGGGGGGGGGk.",
    "....kgGGGGGGGGGGGgk.",
    ".....kggggggggggggk.",
    ".....kk.kk....kk.kk.",
    ".....kh.kh....kh.kh.",
    ".....kk.kk....kk.kk.",
    "....................",
]
SNOWMAN = [
    "........aaaa........",
    ".......aaaaaa.......",
    ".......aaaaaa.......",
    ".....aaaaaaaaaa.....",
    "......sSSSSSSs......",
    ".....sSSaSSaSSs.....",
    ".....sSSSSSSSSs.....",
    ".....sSSSoooSSs.....",
    "......sSSSSSSs......",
    ".....cccccccccc.....",
    "....sSSSSccSSSSs....",
    "...sSSSSSCcSSSSSs...",
    "pp.sSSSSSaSSSSSSs.pp",
    ".pppSSSSSSSSSSSppp..",
    "...sSSSSSaSSSSSSs...",
    "....sSSSSSSSSSSs....",
    "...sSSSSSSSSSSSSs...",
    "..sSSSSSSSSSSSSSSs..",
    "..sSSSSSSaSSSSSSSs..",
    "..sSSSSSSSSSSSSSSs..",
    "..sSSSSSSaSSSSSSSs..",
    "...sSSSSSSSSSSSSs...",
    "....ssSSSSSSSSss....",
    "......ssssssss......",
]
PAD_PIX = [
    "QQQQQQQQQQQQQQQQQQQQ",
    "RRRRRRRRRRRRRRRRRRRR",
    "xxxxxxxxxxxxxxxxxxxx",
    "..zm..zm....zm..zm..",
    "...zm..zm....zm..zm.",
    "..zm..zm....zm..zm..",
    "...zm..zm....zm..zm.",
    "yYyYyYyYyYyYyYyYyYyY",
    "zzzzzzzzzzzzzzzzzzzz",
]
SUMMIT = [
    "......yy............",
    ".....yaay...........",
    "......aa............",
    "......aYYYYYYYYYy...",
    "......aYYyyYYYYYYYy.",
    "......aYyywyyYYYYYYy",
    "......aYYyyYYYYYYYy.",
    "......aYYYyYYYYYYy..",
    "......aYYYYYYYYy....",
    "......aYYYYy........",
    "......aY............",
] + ["......aa............"] * 18 + [
    ".....aaaa...........",
    "...aaaaaaaa.........",
    "....................",
]
EX["Y"] = rgb("f6c453"); EX["y"] = rgb("fff0a0")

# Procedural ones
BOULDER = add_outline(blob(20, 14, 10, 8, 9.2, 6.2, rgb("b3a596"), rgb("8a776a"), rgb("6e5e55")), rgb("4e4440"))
for x in range(4, 16):  # snow cap
    if BOULDER[2][x][3] and BOULDER[2][x] != rgb("4e4440"):
        BOULDER[2][x] = rgb("f7f9fc")
for x in range(6, 13):
    BOULDER[1][x] = rgb("f7f9fc") if BOULDER[1][x][3] else BOULDER[1][x]

FART_PAL = (rgb("c8d68a"), rgb("a3b65a"), rgb("7d8a3c"))
fart_s = add_outline(blob(8, 8, 4, 4, 3.2, 3.2, *FART_PAL), rgb("5d6a2c"))
fart_m = add_outline(blob(12, 12, 6, 6, 5, 5, *FART_PAL), rgb("5d6a2c"))
fart_l = blank(18, 14)
for (cx, cy, r) in [(6, 8, 4.5), (11, 6, 5), (13, 9.5, 3.5)]:
    paste(fart_l, blob(18, 14, cx, cy, r, r * 0.9, *FART_PAL), 0, 0)
fart_l = add_outline(fart_l, rgb("5d6a2c"))

CLOUD = blank(40, 16)
for (cx, cy, rx, ry) in [(10, 10, 8, 5), (20, 7, 10, 7), (30, 10, 8, 5)]:
    paste(CLOUD, blob(40, 16, cx, cy, rx, ry, rgb("ffffff"), rgb("f2f6fb"), rgb("dce7f2")), 0, 0)
for x in range(4, 37):  # flat bottom
    for y in (14, 15):
        CLOUD[y][x] = CLEAR

BIRD_A = sprite([
    "k..........k",
    "kk........kk",
    ".kk.kkkk.kk.",
    "..kkkkkkkk..",
    "....kkkko...",
    "............",
], {"k": rgb("3a2c36"), "o": rgb("f08a3c")})
BIRD_B = sprite([
    "............",
    "............",
    "....kkkk....",
    "..kkkkkkkk..",
    ".kk.kkkko.k.",
    "kk.......kk.",
], {"k": rgb("3a2c36"), "o": rgb("f08a3c")})

GEM = add_outline(sprite([
    "....ww......",
    "...wIIi.....",
    "..wIIIIi....",
    ".wIIwIIIi...",
    "wIIIIIIIIj..",
    ".iIIIIIIj...",
    "..iIIIIj....",
    "...iIIj.....",
    "....ij......",
    "............",
], {"w": rgb("ffffff"), "I": rgb("8ef0c8"), "i": rgb("4fc49a"), "j": rgb("2e8a6a")}), rgb("1e5a46"))

extras = {
    "pine": sprite(PINE, EX), "bush": sprite(BUSH, EX), "sign": sprite(SIGN, EX),
    "ice": sprite(ICE, EX), "plank": sprite(PLANK, EX), "goat": sprite(GOAT, EX),
    "snowman": sprite(SNOWMAN, EX), "pad_pixel": sprite(PAD_PIX, EX), "summit_flag": sprite(SUMMIT, EX),
    "boulder": BOULDER, "fart_small": fart_s, "fart_medium": fart_m, "fart_large": fart_l,
    "cloud": CLOUD, "bird_a": BIRD_A, "bird_b": BIRD_B, "gem": GEM,
}
for n, img in extras.items():
    write_png(os.path.join(OUT, n + ".png"), img)

# Preview: a little decorated scene + a sheet of everything
sheet = blank(6 * 44, 3 * 46, rgb("efe6d8"))
order = ["pine", "bush", "boulder", "sign", "snowman", "goat",
         "ice", "plank", "pad_pixel", "summit_flag", "gem", "cloud",
         "fart_small", "fart_medium", "fart_large", "bird_a", "bird_b"]
for i, n in enumerate(order):
    img = extras[n]
    cx, cy = (i % 6) * 44 + 22, (i // 6) * 46 + 44
    paste(sheet, img, cx - len(img[0]) // 2, cy - len(img))
write_png(os.path.join(OUT, "extras_4x.png"), scale(sheet, 4))
print("extras ok", len(extras))

# Decorated test scene with the extras, at game scale (2x)
deco = [row[:] for row in scene]
paste(deco, extras["pine"], 1 * TW, 8 * TW - 24)
paste(deco, extras["bush"], 5 * TW, 8 * TW - 9)
paste(deco, extras["snowman"], 12 * TW - 4, 6 * TW - 24)
paste(deco, extras["sign"], 14 * TW + 2, 6 * TW - 20)
paste(deco, extras["goat"], 19 * TW, 3 * TW - 19)
paste(deco, extras["boulder"], 16 * TW + 4, 3 * TW - 14)
paste(deco, extras["cloud"], 2 * TW, 1 * TW)
paste(deco, extras["cloud"], 14 * TW, 0)
paste(deco, extras["bird_a"], 8 * TW, 1 * TW + 6)
paste(deco, extras["gem"], 7 * TW + 4, 5 * TW)
paste(deco, extras["fart_large"], 2 * TW - 4, 8 * TW - 18)
write_png(os.path.join(OUT, "scene_deco_2x.png"), scale(deco, 2))

if len(sys.argv) > 2:
    for n, img in extras.items():
        write_asset(sys.argv[2], n, img)
    print("extra assets ok", len(extras))

# ===========================================================================
# ANIMATION FRAMES for every character (2026-12-20)
# Frames: idle, blink, step_a (legs apart, body bobs down), step_b (one leg
# lifted), jump (legs tucked), fall (legs spread). Made from each character's
# own grid so their legs, shoes and faces stay theirs. The last 4 rows are legs.
# ===========================================================================
LEG = set("pPdD")
EMPTY = "." * 20

def _legs(grid):
    return grid[20:24]

def _shift_leg_pixels(rows, left_dx, right_dx):
    out = []
    for r in rows:
        new = ["."] * 20
        for x, ch in enumerate(r):
            if ch in LEG:
                dx = left_dx if x < 10 else right_dx
                if 0 <= x + dx < 20:
                    new[x + dx] = ch
            elif ch != ".":
                new[x] = ch
        out.append("".join(new))
    return out

def frame_blink(grid):
    """Close the eyes: only the rows with eyes in them (and the ones right next
    to them), so white teeth further down (Ace's grin) stay."""
    eye_rows = [i for i, r in enumerate(grid[:16]) if "e" in r]
    near = {j for i in eye_rows for j in (i - 1, i, i + 1)}
    return [r.replace("e", "s").replace("w", "S") if i in near else r for i, r in enumerate(grid)]

def frame_step_a(grid):   # bob down one pixel, legs apart
    legs = _shift_leg_pixels(_legs(grid), -1, 1)
    return [EMPTY] + grid[:20] + legs[1:]

def frame_step_b(grid):   # right leg lifted one pixel
    legs = _legs(grid)
    lifted = []
    for y in range(4):
        below = legs[y + 1] if y + 1 < 4 else EMPTY
        row = list(legs[y])
        for x in range(10, 20):
            row[x] = below[x] if below[x] in LEG else (row[x] if row[x] not in LEG else ".")
        lifted.append("".join(row))
    return grid[:20] + lifted

def frame_jump(grid):     # legs tucked up one pixel
    legs = _legs(grid)
    return grid[:20] + [legs[0], legs[2], legs[3], EMPTY]

def frame_fall(grid):     # legs spread wide
    return grid[:20] + _shift_leg_pixels(_legs(grid), -1, 1)

# Hand-made changes for the four cast members: arms thrown up (hands beside the
# head, sleeves down to the shoulders, the hanging hands removed), wide-open eyes.
def edit_grid(grid, edits):
    rows = [list(r) for r in grid]
    for (y, x, ch) in edits:
        rows[y][x] = ch
    return ["".join(r) for r in rows]

def arms_up(hand_rows, sleeve_rows, left, right, hand, sleeve, clear):
    e = []
    for y in hand_rows:
        e += [(y, left, hand), (y, left + 1, hand), (y, right - 1, hand), (y, right, hand)]
    for y in sleeve_rows:
        e += [(y, left + 1, sleeve), (y, right - 1, sleeve)]
    return e + [(y, x, ".") for (y, x) in clear]

ARMS_UP = {
    "bjorn": arms_up([10, 11], [12, 13, 14], 0, 19, "b", "j",
                     [(y, x) for y in range(15, 20) for x in (0, 1, 18, 19)])
             + [(y, 2, "j") for y in range(15, 20)] + [(y, 17, "j") for y in range(15, 20)],
    "zippy": arms_up([9, 10], [11, 12, 13], 1, 18, "b", "j", [(16, 4), (16, 14)])
             + [(14, 3, "j"), (14, 16, "j")],
    "ace":   arms_up([8, 9], [10, 11, 12, 13], 0, 19, "S", "j", [(16, 3), (17, 3), (16, 17), (17, 17)]),
    "grumbo": arms_up([7, 8], [9, 10, 11, 12, 13], 0, 19, "S", "j", [(17, 2), (18, 2), (17, 17), (18, 17)]),
}
EYES_WIDE = {  # rows that replace the eye rows
    "bjorn":  {8: "..sSSwwSSSSSSwwSSs..", 9: "..sSSweSSrrSSweSSs.."},
    "zippy":  {},
    "ace":    {9: "..sSwweSSSSSSwweSs.."},
    "grumbo": {8: "...sSweSSSSSSSweSs..", 9: "...sSwwSSSSSSSwwSs.."},
}
def eyes_wide(name, grid):
    rows = list(grid)
    for y, r in EYES_WIDE[name].items():
        rows[y] = r
    return rows

CHAR_GRIDS = {
    "rudy": (IDIOT_IDLE, RED), "bo": (IDIOT_IDLE, BLUE),
    "bjorn": (ANCHOR, ANCHOR_PAL), "zippy": (HOPPER, HOPPER_PAL),
    "ace": (SWINGER, SWINGER_PAL), "grumbo": (YANKER, YANKER_PAL),
}
anim = {}
for name, (grid, pal_) in CHAR_GRIDS.items():
    frames = {
        "idle": grid, "blink": frame_blink(grid), "step_a": frame_step_a(grid),
        "step_b": frame_step_b(grid), "jump": frame_jump(grid), "fall": frame_fall(grid),
    }
    if name in ("rudy", "bo"):           # hand-drawn ones
        frames["step_a"] = IDIOT_STEP
        frames["jump"] = IDIOT_JUMP
        # Fall: the jump pose with eyes wide open in panic.
        frames["fall"] = HEAD + FACE_OPEN[:4] + IDIOT_JUMP[12:]
    else:
        up = edit_grid(grid, ARMS_UP[name])
        frames["jump"] = frame_jump(up)
        frames["fall"] = frame_fall(eyes_wide(name, up))
        if name == "bjorn":              # he sleeps standing up: his "blink" is opening his eyes
            frames["blink"] = eyes_wide(name, grid)
    for f, rows in frames.items():
        assert len(rows) == 24 and all(len(r) == 20 for r in rows), (name, f)
        anim[name + "_" + f] = sprite(rows, pal_)

FRAME_ORDER = ["idle", "blink", "step_a", "step_b", "jump", "fall"]
anim_sheet = blank(len(FRAME_ORDER) * 22 + 2, len(CHAR_GRIDS) * 26 + 2, rgb("efe6d8"))
for j, name in enumerate(CHAR_GRIDS):
    for i, f in enumerate(FRAME_ORDER):
        paste(anim_sheet, anim[name + "_" + f], 2 + i * 22, 2 + j * 26)
write_png(os.path.join(OUT, "animations_4x.png"), scale(anim_sheet, 4))
if len(sys.argv) > 2:
    for n, img in anim.items():
        write_asset(sys.argv[2], n, img)
    print("animation assets ok", len(anim))

# ===========================================================================
# OBSTACLES for levels 2-4 (2026-12-20): spikes, icicles, crumbling rock, ice tiles
# ===========================================================================
SPIKE_PAL = {"W": rgb("ffffff"), "I": rgb("cdeefa"), "i": rgb("8ccbe6"), "j": rgb("4f8fb8"), "k": rgb("2e5a7a")}
SPIKES_UP = [
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "...k.........k......",
    "..kWk.......kWk.....",
    "..kWk.......kWk.....",
    ".kWIik..k..kWIik..k.",
    ".kWIik.kWk.kWIik.kWk",
    "kWIIijkkWkkWIIijkWIk",
    "kWIIijkWIikWIIijkWIi",
    "kWIIijkWIijWIIijkWIi",
    "WIIIijWIIijWIIIjWIIi",
    "WIIIijWIIijWIIIjWIIi",
    "jjjjjjjjjjjjjjjjjjjj",
    "kkkkkkkkkkkkkkkkkkkk",
    "....................",
]
SPIKES_UP = [r if len(r) == 20 else (r + "." * 20)[:20] for r in SPIKES_UP]
ICICLES = [
    "kkkkkkkkkkkkkkkkkkkk",
    "jjjjjjjjjjjjjjjjjjjj",
    "WIIIijWIIijWIIIjWIIi",
    "kWIIijkWIijWIIijkWIi",
    ".kWIik.kWIkkWIijkWk.",
    ".kWIik.kWk.kWIik.k..",
    "..kWk...k...kWIk....",
    "..kWk.......kWk.....",
    "..kWk.......kWk.....",
    "...k.........k......",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
    "....................",
]

# Crumbling rock: like rock but lighter, with cracks; three stages of cracking.
CR = dict(ROCK)
CR.update({"R": rgb("a08b78"), "Q": rgb("b8a38f"), "q": rgb("7a6656"), "x": rgb("4e4038")})
CRUMBLE_1 = [
    "QQQQQQQQQQQQQQQQQQQQ",
    "QRRRRRRRRRRRRRRRRRRq",
    "QRRRRRRRxRRRRRRRRRRq",
    "QRRRRRRxRRRRRRRRRRRq",
    "QRRRRRRxRRRRRRRRRRRq",
    "QRRRRRRRxxRRRRRRRRRq",
    "QRRRRRRRRRxRRRRRRRRq",
    "QRRRRRRRRRRRRRRRRRRq",
    "QRRRRRRRRRRRRRRxRRRq",
    "QRRRRRRRRRRRRRxRRRRq",
    "QRRRRRRRRRRRRxRRRRRq",
    "QRRRxRRRRRRRRRRRRRRq",
    "QRRRRxRRRRRRRRRRRRRq",
    "QRRRRRxRRRRRRRRRRRRq",
    "QRRRRRRRRRRRRRRRRRRq",
    "QRRRRRRRRRRRRRRRRRRq",
    "QRRRRRRRRRRRxRRRRRRq",
    "QRRRRRRRRRRRRxRRRRRq",
    "QRRRRRRRRRRRRRRRRRRq",
    "qqqqqqqqqqqqqqqqqqqq",
]
def more_cracks(rows, extra):
    out = [list(r) for r in rows]
    for (y, x) in extra:
        out[y][x] = "x"
    return ["".join(r) for r in out]
CRUMBLE_2 = more_cracks(CRUMBLE_1, [(2, 9), (3, 10), (4, 10), (5, 11), (6, 12), (7, 12), (8, 13), (12, 6), (13, 7),
                                    (14, 7), (15, 8), (16, 8), (16, 3), (17, 4), (18, 4), (6, 4), (7, 3), (8, 3)])
CRUMBLE_3 = more_cracks(CRUMBLE_2, [(y, x) for y in range(1, 19) for x in (10,) ] + [(10, x) for x in range(1, 19)])

ICE_TOP = [r for r in ICE]
ICE_TOP[0] = "WWWWWWWWWWWWWWWWWWWW"
ICE_TOP[1] = "WWVWWWWWWWVWWWWWWVWW"
ICE_TOP[2] = "wVIIIIVIIIIIIVIIIIIi"
ICE_TILE_PAL = dict(EX); ICE_TILE_PAL.update({"W": rgb("f7f9fc"), "V": rgb("d6e3ef")})

obstacles = {
    "spikes": sprite(SPIKES_UP, SPIKE_PAL), "icicles": sprite(ICICLES, SPIKE_PAL),
    "crumble_1": sprite(CRUMBLE_1, CR), "crumble_2": sprite(CRUMBLE_2, CR), "crumble_3": sprite(CRUMBLE_3, CR),
    "ice_top": sprite(ICE_TOP, ICE_TILE_PAL),
}
ob_sheet = blank(len(obstacles) * 24 + 4, 24, rgb("efe6d8"))
for i, (n, img) in enumerate(obstacles.items()):
    paste(ob_sheet, img, 2 + i * 24, 2)
paste(ob_sheet, extras["ice"], 2 + len(obstacles) * 24 - 24, 2)
write_png(os.path.join(OUT, "obstacles_6x.png"), scale(ob_sheet, 6))
if len(sys.argv) > 2:
    for n, img in obstacles.items():
        write_asset(sys.argv[2], n, img)
    print("obstacle assets ok", len(obstacles))

# ===========================================================================
# IDIOT EXPEDITIONS UI (2026-12-20): stars, coin, gear icons, base camp cabin
# ===========================================================================
UI = {"k": rgb("3a2c36"), "Y": rgb("f6c453"), "y": rgb("fff0a0"), "O": rgb("d99a2b"), "g": rgb("9aa3b5"),
      "G": rgb("c8cdd8"), "W": rgb("ffffff"), "B": rgb("86593f"), "b": rgb("5c4028"), "R": rgb("d6564a"),
      "r": rgb("7a2a2e"), "L": rgb("c9a46a"), "l": rgb("8a6a3a"), "N": rgb("7cc26b"), "n": rgb("4f9446"),
      "S": rgb("9aa3b5"), "s": rgb("5f6678"), "M": rgb("5f8a55"), "w": rgb("f7f9fc"), "v": rgb("d6e3ef")}
STAR_ON = [
    ".....kk.....",
    ".....kYk....",
    "....kYYk....",
    "kkkkkYyYkkkk",
    "kYYYYyyYYYYk",
    ".kYYYyYYYYk.",
    "..kYYYYYYk..",
    "..kYYYYYYk..",
    ".kYYYkkYYYk.",
    ".kYYk..kYYk.",
    "kYkk....kkYk",
    "kk........kk",
]
STAR_OFF = [r.replace("Y", "G").replace("y", "G") for r in STAR_ON]
COIN = [
    "...kkkkkk...",
    "..kYYYYYYk..",
    ".kYyyYYYYOk.",
    "kYyYYkkYYYOk",
    "kYyYkYYYYYOk",
    "kYYYkYYYYYOk",
    "kYYYkYYYYYOk",
    "kYYYYkkYYYOk",
    "kYYYYYYYYYOk",
    ".kOYYYYYYOk.",
    "..kOOOOOOk..",
    "...kkkkkk...",
]
ICON_GLOVES = [
    "................",
    "...kk.kk.kk.....",
    "..kRRkRRkRRk....",
    "..kRRkRRkRRkkk..",
    "..kRRkRRkRRkRRk.",
    "..kRRRRRRRRkRRk.",
    "..kRRRRRRRRRRRk.",
    "..kRRRRRRRRRRk..",
    "..krRRRRRRRRRk..",
    "...krRRRRRRRk...",
    "...kWWWWWWWWk...",
    "...kWWWWWWWWk...",
    "....kkkkkkkk....",
    "................",
    "................",
    "................",
]
ICON_BOOTS = [
    "................",
    "....kkkkk.......",
    "....kBBBk.......",
    "....kBBBk.......",
    "....kBBBk.......",
    "....kBBBk.......",
    "....kBBBbkkkk...",
    "....kBBBBBBBBk..",
    "...kBBBBBBBBBBk.",
    "...kbbbbbbbbbbk.",
    "...kkkkkkkkkkkk.",
    "...S.S.S.S.S.S..",
    "...s.s.s.s.s.s..",
    "................",
    "................",
    "................",
]
ICON_SPRING = [
    "................",
    "....kkkkk.......",
    "....kNNNk.......",
    "....kNNNk.......",
    "....kNNNnkkkk...",
    "...kNNNNNNNNNk..",
    "...knnnnnnnnnk..",
    "...kkkkkkkkkkk..",
    "....kSSSSSSSk...",
    ".....ksssssk....",
    "....kSSSSSSSk...",
    ".....ksssssk....",
    "....kSSSSSSSk...",
    "...kkkkkkkkkkk..",
    "................",
    "................",
]
ICON_BACKPACK = [
    "................",
    ".....kkkkkk.....",
    "....kLLLLLLk....",
    "...kLLkkkkLLk...",
    "...kLk....kLk...",
    "..kkLkkkkkkLkk..",
    "..kLLLNNNNLLLk..",
    "..kLLNNnNNNLLk..",
    "..kLLNnNNnNLLk..",
    "..kLLLNNNNLLLk..",
    "..kLLLLLLLLLLk..",
    "..klllllllllll..",
    "..kkkkkkkkkkkk..",
    "................",
    "................",
    "................",
]
ICON_HELMET = [
    "................",
    "......kkkk......",
    "....kkRRRRkk....",
    "...kRRRYYRRRk...",
    "..kRRRYyyYRRRk..",
    "..kRRRRYYRRRRk..",
    "..kRRRRRRRRRRk..",
    ".kkrrrrrrrrrrkk.",
    ".kYYYYYYYYYYYYk.",
    "..kkkkkkkkkkkk..",
    "................",
    "....kN.kN.kN....",
    ".....N..N..N....",
    "................",
    "................",
    "................",
]
CABIN = [
    "..........................wwww..................",
    "........................wwwwwwww................",
    "......................wwwwvvvwwwww..............",
    "....................wwwwwvvvvvwwwwww............",
    "..................wwwwwwvvvvvvvwwwwwww..........",
    "................wwwwwwwvvvvvvvvvwwwwwwww........",
    "..............wwwwwwwvvvvvvvvvvvvwwwwwwwww......",
    "............kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk....",
    "...........kbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbk...",
    "..........kbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbk..",
    ".........kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk.",
    "...........kBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBk.....",
    "...........kbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbk.....",
    "...........kBBBkkkkkkBBBBBBBBBBBkkkkkkBBBBk.....",
    "...........kbbbkYYYYkbbbbbbbbbbbkYYYYkbbbbk.....",
    "...........kBBBkYyYYkBBBBkkkkBBBkYyYYkBBBBk.....",
    "...........kbbbkYYYYkbbbkBBBBkbbkYYYYkbbbbk.....",
    "...........kBBBkkkkkkBBBkBBBBkBBkkkkkkBBBBk.....",
    "...........kbbbbbbbbbbbbkBBBBkbbbbbbbbbbbbk.....",
    "...........kBBBBBBBBBBBBkBBYBkBBBBBBBBBBBBk.....",
    "...........kbbbbbbbbbbbbkBBBBkbbbbbbbbbbbbk.....",
    "...........kBBBBBBBBBBBBkBBBBkBBBBBBBBBBBBk.....",
    "...........kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk.....",
    "..........wwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwww....",
]
ui_sprites = {
    "star_on": sprite(STAR_ON, UI), "star_off": sprite(STAR_OFF, UI), "coin": sprite(COIN, UI),
    "icon_gloves": sprite(ICON_GLOVES, UI), "icon_boots": sprite(ICON_BOOTS, UI),
    "icon_spring": sprite(ICON_SPRING, UI), "icon_backpack": sprite(ICON_BACKPACK, UI),
    "icon_helmet": sprite(ICON_HELMET, UI), "cabin": sprite(CABIN, UI),
}
ui_sheet = blank(200, 30, rgb("efe6d8"))
x = 2
for n in ["star_on", "star_off", "coin", "icon_gloves", "icon_boots", "icon_spring", "icon_backpack", "icon_helmet"]:
    paste(ui_sheet, ui_sprites[n], x, 2); x += 18
paste(ui_sheet, ui_sprites["cabin"], 148, 2)
write_png(os.path.join(OUT, "expedition_ui_6x.png"), scale(ui_sheet, 6))
if len(sys.argv) > 2:
    for n, img in ui_sprites.items():
        write_asset(sys.argv[2], n, img)
    print("ui assets ok", len(ui_sprites))

# ===========================================================================
# UI SKIN (2026-12-20): wooden plank buttons and parchment panels in a wooden
# frame. Drawn as 9-slice textures: the corners stay crisp, the middle stretches.
# ===========================================================================
WOOD = {"k": rgb("2e1a12"), "d": rgb("4a2b1c"), "D": rgb("6b4027"), "B": rgb("8f5a36"), "L": rgb("b07a4c"), "H": rgb("d9a66b"),
        "g": rgb("7a4a2c"), "Y": rgb("f6c453"), "y": rgb("fff0a0")}
# Wooden sign button (inspo: chunky planks with rounded ends, light top edge, thick dark
# underside, small cracks only at the ends). 24 x 14; the game draws the 5-pixel ends as
# they are and REPEATS the 14-pixel middle (never stretches it), so the grain stays crisp.
BTN = [
    "..kkkkkkkkkkkkkkkkkkkk..",
    ".kHHHHHHHHHHHHHHHHHHHHk.",
    "kHLLLLLLLLLLLLLLLLLLLLHk",
    "kLBBBBBBBBBBBBBBBBBBBBDk",
    "kLBBBBBggggBBBBBBBBBBBDk",
    "kLBBBBBBBBBBBBBBggggBBDk",
    "kLBgBBBBBBBBBBBBBBBBBBDk",
    "kLBgBBBBBBBBBBBBBBBBgBDk",
    "kLBBBBBBBBBggggBBBBBgBDk",
    "kLBBBBBBBBBBBBBBBBBBBBDk",
    "kLBBBBggggBBBBBBBBBBBBDk",
    "kDBBBBBBBBBBBBBBBBBBBBDk",
    "kDDDDDDDDDDDDDDDDDDDDDDk",
    "kdDDDDDDDDDDDDDDDDDDDDdk",
    ".kddddddddddddddddddddk.",
    "..kkkkkkkkkkkkkkkkkkkk..",
]
BTN_HI = [r.replace("H", "y").replace("L", "H").replace("B", "L").replace("g", "B") for r in BTN]  # lighter wood, same dark edge
PAPER = {"k": rgb("3a2318"), "F": rgb("8f5a36"), "f": rgb("6b4027"), "h": rgb("b07a4c"), "P": rgb("f1dfb8"),
         "p": rgb("e3c996"), "n": rgb("c9a46a"), "N": rgb("5c4028")}
PANEL = [
    ".kkkkkkkkkkkkkkkkkkkkkkkkkkkkkk.",
    "khhhhhhhhhhhhhhhhhhhhhhhhhhhhhhk",
    "khFFFFFFFFFFFFFFFFFFFFFFFFFFFFfk",
    "khFNFFFFFFFFFFFFFFFFFFFFFFFFNFfk",
    "khFFffffffffffffffffffffffffFFfk",
    "khFFfPPPPPPPPPPPPPPPPPPPPPPfFFfk",
    "khFFfPPPPPPPPPPPPPPPPPPPPPPfFFfk",
    "khFFfPPPPPPPPPPPPPPPPPPPPPPfFFfk",
] + ["khFFfPPPPPPPPPPPPPPPPPPPPPPfFFfk"] * 14 + [
    "khFFfPPPPPPPPPPPPPPPPPPPPPpfFFfk",
    "khFFfppppppppppppppppppppppfFFfk",
    "khFFffffffffffffffffffffffffFFfk",
    "khFNFFFFFFFFFFFFFFFFFFFFFFFFNFfk",
    "khFFFFFFFFFFFFFFFFFFFFFFFFFFFFfk",
    "kffffffffffffffffffffffffffffffk",
    ".kkkkkkkkkkkkkkkkkkkkkkkkkkkkkk.",
    "................................",
]
PANEL = PANEL[:32]
skin = {"btn_wood": sprite(BTN, WOOD), "btn_wood_hi": sprite(BTN_HI, WOOD), "panel_paper": sprite(PANEL, PAPER)}
skin_sheet = blank(110, 40, rgb("9a9078"))
paste(skin_sheet, skin["btn_wood"], 2, 2); paste(skin_sheet, skin["btn_wood_hi"], 2, 20); paste(skin_sheet, skin["panel_paper"], 40, 2)
write_png(os.path.join(OUT, "ui_skin_6x.png"), scale(skin_sheet, 6))
if len(sys.argv) > 2:
    for n, img in skin.items():
        write_asset(sys.argv[2], n, img)
    print("skin assets ok", len(skin))
