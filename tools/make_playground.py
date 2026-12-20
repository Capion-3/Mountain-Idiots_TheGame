"""Builds levels/playground.txt: the test level with one station for every thing in the game.
Run again after changing it: python3 tools/make_playground.py   (Free play: "Test: playground")"""
import os

W, H = 136, 24
GROUND = 20                      # top row of the ground
g = [['.'] * W for _ in range(H)]

def fill(c0, c1, r0, r1, ch='#'):
    for r in range(r0, r1 + 1):
        for c in range(c0, c1 + 1):
            g[r][c] = ch

def put(r, c, ch):
    g[r][c] = ch

fill(0, W - 1, GROUND, H - 1)    # ground everywhere ...
fill(0, 1, 6, H - 1)             # ... a wall on the far left
F = GROUND - 1                   # the row you stand in

# 1. start
put(F, 4, 'S'); put(F, 6, 'C'); put(F, 2, 'T')
# 2. cabbage (fart double jump) + jump pad up to a ledge with a gem
put(F, 9, '>'); put(F, 11, 'P'); put(F, 14, 'J'); put(F, 15, 'J'); put(F, 16, 'J')
fill(19, 26, 11, 11); put(10, 23, '*')
# 3. Kaboomer on open ground
put(F, 29, '>'); put(F, 36, 'K')
# 4. crumbling bridge over a pit, spikes, icicles under a roof
put(F, 41, '>')
fill(44, 52, GROUND, H - 1, '.'); fill(44, 52, GROUND, GROUND, '%')
put(F, 55, '^'); put(F, 56, '^')
fill(59, 66, 15, 15); put(16, 60, 'v'); put(16, 63, 'v'); put(16, 66, 'v')
put(F, 69, 'C')
# 5. ice floor + a gem
put(F, 71, '>'); fill(73, 84, GROUND, GROUND, '~'); put(17, 80, '*')
# 6. whip: pick it up, hook the overhang, swing over the chasm
put(F, 86, '>'); put(F, 88, 'W')
fill(91, 99, GROUND, H - 1, '.'); fill(93, 97, 15, 16)  # overhang within whip range (260 px)
put(F, 101, 'C')
# 7. bow: a tall wall with a roof - rope arrows in the roof, platform arrows in the wall
put(F, 102, '>'); put(F, 103, 'B')
fill(106, 107, 9, F); fill(100, 105, 14, 14)  # a roof-ledge 5 up: the rope (160 px) reaches the ground
fill(106, 112, 9, 9); put(8, 110, '*')         # then platform arrows up the tall wall
# 8. wolves on open ground, a wall to climb away from them (they can't climb)
put(F, 114, '>'); put(F, 117, 'w'); put(F, 119, 'w')
fill(122, 123, 13, F); fill(122, 126, 13, 13)
# 9. a long climb (stamina) with a rest ledge, the goal on top
put(F, 125, 'C')
fill(129, 130, 4, F); fill(127, 128, 12, 12)
fill(129, 135, 4, 4); put(3, 133, 'G'); put(3, 131, 'g')
# cave decorations: a glowing crystal and a stalactite (they only light up in a dark level)
put(F, 21, 'c'); put(12, 22, 'i'); put(F, 25, 'f'); put(F, 27, 'f')
# seagull lanes (an M anywhere in a row = gulls fly past at that height)
put(6, 40, 'M'); put(12, 110, 'M')

header = [
    "@theme day",
    "; Test level (Josefine): one station for every thing in the game. Not a job: Free play only.",
    "; Stations: cabbage P + jump pad J, Kaboomer K, crumbling bridge %, spikes ^, icicles v,",
    "; ice ~, whip W, bow B, wolves w, seagull lanes M, climb wall, gems *, crystal c, stalactite i, yeti tracks f, yetis (on).",
    "; Made by tools/make_playground.py - change it there and run it again.",
]
path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "levels", "playground.txt")
with open(path, "w") as f:
    f.write("\n".join(header + ["".join(r) for r in g]) + "\n")
print("playground ok", W, "x", H)
