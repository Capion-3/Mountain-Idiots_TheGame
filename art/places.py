"""Mountain Idiots - art for the Job board (a cork notice board with pinned notes) and the
Shop (a wooden shop: wall, shelf, price tags). Same palette and outlines as the UI skin.

    python3 art/places.py      # writes assets/ui/... and art/preview/places_6x.png
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from creatures import rgb, write_png, blank, put, rect, CLEAR  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

K = rgb("2e1a12")                                     # dark outline (as the buttons)
WOOD_H, WOOD_L, WOOD, WOOD_D = rgb("d9a66b"), rgb("b07a4c"), rgb("8f5a36"), rgb("6b4027")
CORK, CORK_D, CORK_L = rgb("c58f5a"), rgb("a8703f"), rgb("d9a66b")
PAPER, PAPER_D, PAPER_L = rgb("f1dfb8"), rgb("d8c08e"), rgb("fbf1db")
PIN, PIN_L = rgb("e0473c"), rgb("f28b7f")


def cork_board():
    """32 x 32, 9-slice with a 7-pixel wooden frame; the cork in the middle repeats."""
    img = blank(32, 32)
    rect(img, 0, 0, 32, 32, K)
    rect(img, 1, 1, 30, 30, WOOD)
    rect(img, 1, 1, 30, 1, WOOD_H)
    rect(img, 1, 1, 1, 30, WOOD_L)
    rect(img, 1, 29, 30, 2, WOOD_D)
    rect(img, 30, 1, 1, 30, WOOD_D)
    for x, y in ((3, 3), (28, 3), (3, 27), (28, 27)):   # nails in the corners
        put(img, x, y, K)
    rect(img, 6, 6, 20, 20, K)
    rect(img, 7, 7, 18, 18, CORK)
    # cork speckles in an 18-pixel repeating pattern (the middle is tiled)
    for x, y in ((8, 9), (12, 8), (17, 10), (22, 8), (10, 13), (15, 14), (20, 13), (24, 15),
                 (9, 18), (13, 20), (18, 19), (23, 21), (11, 23), (16, 24), (21, 23)):
        put(img, x, y, CORK_D)
    for x, y in ((14, 11), (19, 16), (10, 21), (23, 11)):
        put(img, x, y, CORK_L)
    return img


def note(locked=False):
    """56 x 40 pinned paper note (drawn at 3x = 168 x 120)."""
    paper, dark, light = (PAPER, PAPER_D, PAPER_L) if not locked else (rgb("d6cbb3"), rgb("b8ab90"), rgb("e4dac4"))
    img = blank(56, 40)
    rect(img, 1, 3, 54, 36, K)
    rect(img, 2, 4, 52, 34, paper)
    rect(img, 2, 4, 52, 1, light)
    rect(img, 2, 36, 52, 2, dark)                        # the bottom curls a little
    put(img, 53, 4, dark); put(img, 52, 4, dark)         # dog-ear
    put(img, 53, 5, dark)
    # the pin
    rect(img, 26, 0, 4, 4, K)
    rect(img, 27, 1, 2, 2, PIN)
    put(img, 27, 1, PIN_L)
    return img


def wall_wood():
    """16 x 16 repeating wooden wall (the shop)."""
    img = blank(16, 16)
    rect(img, 0, 0, 16, 16, rgb("7a4a2c"))
    for y in (0, 8):
        rect(img, 0, y, 16, 1, rgb("5a3420"))            # gaps between the boards
        rect(img, 0, y + 1, 16, 1, rgb("8f5a36"))
    for x, y in ((3, 4), (11, 12), (6, 13), (13, 3)):
        rect(img, x, y, 3, 1, rgb("6b4027"))             # grain
    put(img, 1, 5, rgb("4a2b1c")); put(img, 9, 11, rgb("4a2b1c"))  # knots
    return img


def shelf():
    """32 x 10 shelf plank, 9-slice with a 4-pixel border (drawn long)."""
    img = blank(32, 10)
    rect(img, 0, 0, 32, 10, K)
    rect(img, 1, 1, 30, 2, WOOD_H)
    rect(img, 1, 3, 30, 3, WOOD_L)
    rect(img, 1, 6, 30, 3, WOOD_D)
    for x in (6, 17, 26):
        rect(img, x, 4, 3, 1, WOOD)
    return img


def tag():
    """24 x 12 price tag on a string (drawn at 3x)."""
    img = blank(24, 12)
    put(img, 12, 0, K); put(img, 12, 1, K)
    rect(img, 0, 2, 24, 10, K)
    rect(img, 1, 3, 22, 8, PAPER)
    rect(img, 1, 3, 22, 1, PAPER_L)
    rect(img, 1, 10, 22, 1, PAPER_D)
    put(img, 11, 3, K); put(img, 12, 3, K)               # the hole
    return img


OUT = {
    "ui/cork_board": cork_board(), "ui/note": note(), "ui/note_locked": note(True),
    "ui/wall_wood": wall_wood(), "ui/shelf": shelf(), "ui/tag": tag(),
}

if __name__ == "__main__":
    for name, img in OUT.items():
        write_png(os.path.join(ROOT, "assets", name + ".png"), img)
    cell_w, cell_h = 64, 46
    order = list(OUT)
    sheet = [[rgb("dbe7f2")] * (cell_w * 3) for _ in range(cell_h * 2)]
    for i, name in enumerate(order):
        img = OUT[name]
        ox, oy = (i % 3) * cell_w + (cell_w - len(img[0])) // 2, (i // 3) * cell_h + (cell_h - len(img)) // 2
        for y, row in enumerate(img):
            for x, p in enumerate(row):
                if p[3]:
                    sheet[oy + y][ox + x] = p
    write_png(os.path.join(ROOT, "art", "preview", "places_6x.png"),
              [[p for p in row for _ in range(6)] for row in sheet for _ in range(6)])
    print("places ok", len(OUT))
