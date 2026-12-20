"""Builds levels/level7.txt: job 7, the wedding cliff (Josefine).
Tall cliffs with the bow: shoot arrows into a wall and they're steps, shoot one into a roof
and it's a rope to swing over a chasm. You can always climb if you fall (10-tile walls).
The gems need the bow. Change it here and run again: python3 tools/make_level7.py"""
import os

W, H = 104, 30
GROUND = 27
g = [['.'] * W for _ in range(H)]

def fill(c0, c1, r0, r1, ch='#'):
    for r in range(r0, r1 + 1):
        for c in range(c0, c1 + 1):
            g[r][c] = ch

def put(r, c, ch):
    g[r][c] = ch

fill(0, W - 1, GROUND, H - 1)
F = GROUND - 1
# 1. at the foot of the cliffs: pick up the bow
put(F, 3, 'S'); put(F, 5, 'C'); put(F, 8, 'B'); put(F, 10, '>'); put(F, 1, 'T')
# 2. cliff A (10 tiles): climb it, or shoot a staircase; a gem out in the air only arrows reach
fill(12, 30, 17, F); put(14, 8, '*')
put(16, 20, 'C'); put(16, 24, 'P'); put(16, 14, 'b')
# 3. a chasm with a roof over it: a rope arrow in the roof swings you across (a gem under it)
fill(31, 38, 9, 10); put(13, 34, '*')
# 4. cliff B on the other side (climb out if you fall in)
fill(39, 55, 17, F); put(16, 46, 'C'); put(16, 42, 'T')
# 5. cliff C (10 tiles) with a gem in the air beside it
fill(56, 75, 7, F); put(11, 52, '*')
put(6, 60, 'C'); put(6, 64, '^'); put(6, 65, '^'); put(6, 70, 'b')
# 6. the chapel on the top
fill(78, W - 1, 4, F)
put(3, 82, 'T'); put(3, 90, 'b'); put(3, 96, 'G'); put(3, 101, 'T')

header = [
    "@job Get the wedding cake to the chapel. Intact-ish.",
    "@client A nervous bride",
    "@cargo cake",
    "@quote The wedding is at the TOP. Don't ask why.",
    "@review1 The cake fell. Twice.",
    "@review2 Only one tier left. Fine.",
    "@review3 Best day ever! You're invited!",
    "@yeti off",
    "@theme dusk",
    "@pay 560",
    "@par 150",
    "@stars 11",
    "; Job 7 (Josefine): the wedding cliff. The bow: arrows in walls are steps, in roofs they're ropes.",
    "; Made by tools/make_level7.py - change it there and run it again.",
]
path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "levels", "level7.txt")
with open(path, "w") as f:
    f.write("\n".join(header + ["".join(r) for r in g]) + "\n")
print("level7 ok", W, "x", H)
