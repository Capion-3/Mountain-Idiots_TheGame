"""Mountain Idiots - a drawing kit for making characters on the iPad (Josefine).

Writes art/kit/:
  palette.png            our colours as big swatches (take them with the eyedropper)
  figure_template.png    20 x 24 with light guide lines: head, body, legs, feet, the ground
  figure_template_10x.png  the same, 10x, to see the zones
  example_rudy.png       Rudy's idle frame at 1x (how big a figure really is)
  example_rudy_10x.png   Rudy at 10x with a grid: look at it pixel by pixel

    python3 art/kit.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cave import read_png            # noqa: E402
from creatures import write_png, rgb  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KIT = os.path.join(ROOT, "art", "kit")
os.makedirs(KIT, exist_ok=True)
CLEAR = (0, 0, 0, 0)


def colours_of(path):
    seen = []
    for row in read_png(path):
        for p in row:
            if p[3] and p not in seen:
                seen.append(p)
    # dark to light, so a row reads like a ramp
    return sorted(seen, key=lambda c: c[0] * 0.3 + c[1] * 0.59 + c[2] * 0.11)


A = os.path.join(ROOT, "assets")
GROUPS = [
    ("rudy", "characters/rudy/idle.png"), ("bo", "characters/bo/idle.png"),
    ("bjorn", "characters/bjorn/idle.png"), ("zippy", "characters/zippy/idle.png"),
    ("ace", "characters/ace/idle.png"), ("grumbo", "characters/grumbo/idle.png"),
    ("rock", "tiles/rock.png"), ("snow", "tiles/snow_top.png"), ("wood", "ui/btn_wood.png"),
    ("yeti", "enemies/yeti/walk_a.png"),
]

# 1. palette: one row per source, 12 x 12 swatches with a 2-pixel gap, drawn 3x
rows = [colours_of(os.path.join(A, p)) for _, p in GROUPS]
cols = max(len(r) for r in rows)
S, G = 12, 2
w, h = cols * (S + G) + G, len(rows) * (S + G) + G
img = [[rgb("ffffff")] * w for _ in range(h)]
for j, r in enumerate(rows):
    for i, c in enumerate(r):
        for y in range(S):
            for x in range(S):
                img[G + j * (S + G) + y][G + i * (S + G) + x] = c
write_png(os.path.join(KIT, "palette.png"), [[p for p in row for _ in range(3)] for row in img for _ in range(3)])

# 2. template 20 x 24: faint zones (head 3-12, body 12-19, legs 19-22, feet 22-23) and the ground line
FW, FH = 20, 24
zones = {range(1, 12): (246, 207, 174, 60),    # head (big: chibi)
         range(12, 19): (224, 71, 60, 50),     # body / jacket
         range(19, 22): (95, 86, 112, 60),     # legs
         range(22, 24): (78, 51, 40, 70)}      # feet on the ground
tpl = [[CLEAR] * FW for _ in range(FH)]
for y in range(FH):
    for rr, c in zones.items():
        if y in rr:
            for x in range(3, 17):
                tpl[y][x] = c
write_png(os.path.join(KIT, "figure_template.png"), tpl)


def big(src, k, grid_col=(0, 0, 0, 40)):
    """k times bigger with a thin grid between the pixels, on a light background."""
    hh, ww = len(src), len(src[0])
    out = [[(236, 240, 246, 255)] * (ww * k) for _ in range(hh * k)]
    for y in range(hh * k):
        for x in range(ww * k):
            p = src[y // k][x // k]
            if p[3]:
                a = p[3] / 255
                out[y][x] = tuple(int(p[i] * a + out[y][x][i] * (1 - a)) for i in range(3)) + (255,)
            if x % k == 0 or y % k == 0:
                out[y][x] = tuple(int(out[y][x][i] * 0.85) for i in range(3)) + (255,)
    return out


write_png(os.path.join(KIT, "figure_template_10x.png"), big(tpl, 10))
rudy = read_png(os.path.join(A, "characters/rudy/idle.png"))
write_png(os.path.join(KIT, "example_rudy.png"), rudy)
write_png(os.path.join(KIT, "example_rudy_10x.png"), big(rudy, 10))
print("kit ok:", ", ".join(sorted(os.listdir(KIT))))
