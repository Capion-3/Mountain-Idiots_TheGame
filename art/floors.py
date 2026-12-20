"""Mountain Idiots - the tops of the ledges in depth view (Bastian's depth, Josefine's art).

Seen from the side and a little from above, every ledge has a flat top you can walk
around on. One tile is 20 x 28 art pixels (drawn 2x = 40 x 56, the depth's height).
Three flat light bands (back darker, front lighter) instead of a smooth gradient, a dark
back edge and a bright front lip. They repeat sideways.

    python3 art/floors.py     # writes assets/tiles/floor_*.png and art/preview/floors_6x.png
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from creatures import rgb, write_png, blank, put, rect  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 20, 28


def floor(back_edge, back, mid, front, lip, specks, speck2=None):
    img = blank(W, H)
    rect(img, 0, 0, W, 1, back_edge)       # where the floor meets the dark behind it
    rect(img, 0, 1, W, 8, back)            # far
    rect(img, 0, 9, W, 10, mid)            # middle
    rect(img, 0, 19, W, 8, front)          # near
    rect(img, 0, 27, W, 1, lip)            # the bright front edge
    # little marks that repeat every tile (footprints in snow, cracks in ice, pebbles in a cave)
    for x, y in ((3, 4), (14, 6), (8, 12), (17, 15), (2, 17), (11, 22), (6, 25), (16, 24)):
        put(img, x, y, specks)
        if speck2 is not None:
            put(img, (x + 1) % W, y, speck2)
    return img


OUT = {
    "tiles/floor_snow": floor(rgb("9fb2c8"), rgb("d6e0ec"), rgb("e6edf5"), rgb("f3f7fb"), rgb("ffffff"),
                              rgb("c9d5e3")),
    "tiles/floor_ice": floor(rgb("6f9fc4"), rgb("a8d0ea"), rgb("bfe0f2"), rgb("d6eef9"), rgb("ffffff"),
                             rgb("ffffff"), rgb("8fc0e0")),
    "tiles/floor_cave": floor(rgb("2e2522"), rgb("5c4b44"), rgb("6e5e55"), rgb("7d6c62"), rgb("9c897a"),
                              rgb("4f8a6e"), rgb("4a3d38")),
}

if __name__ == "__main__":
    for name, img in OUT.items():
        write_png(os.path.join(ROOT, "assets", name + ".png"), img)
    sheet = [[rgb("2a2230")] * (W * 3 * 2 + 8) for _ in range(H + 4)]
    for i, img in enumerate(OUT.values()):
        for rep in range(2):                 # two side by side: shows that it repeats
            for y, row in enumerate(img):
                for x, p in enumerate(row):
                    sheet[2 + y][2 + i * (W * 2 + 2) + rep * W + x] = p
    write_png(os.path.join(ROOT, "art", "preview", "floors_6x.png"),
              [[p for p in row for _ in range(6)] for row in sheet for _ in range(6)])
    print("floors ok", len(OUT))
