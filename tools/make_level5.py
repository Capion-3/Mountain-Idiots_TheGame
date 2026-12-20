"""Builds levels/level5.txt: job 5, the cave (Josefine). Solid rock with tunnels carved out.
Change it here and run again: python3 tools/make_level5.py"""
import os

W, H = 110, 30
g = [['#'] * W for _ in range(H)]

def carve(c0, c1, r0, r1, ch='.'):
    for r in range(r0, r1 + 1):
        for c in range(c0, c1 + 1):
            g[r][c] = ch

def put(r, c, ch):
    g[r][c] = ch

# 1. the entrance hall (floor row 10)
carve(2, 21, 4, 9)
put(9, 4, 'S'); put(9, 6, 'C'); put(9, 11, 'c'); put(9, 16, '>')
put(4, 8, 'i'); put(4, 14, 'i'); put(4, 19, 'i')
# 2. drop into the lower tunnel (floor row 16), a Kaboomer in the dark
carve(18, 45, 11, 15); carve(18, 21, 4, 15)
put(15, 25, 'c'); put(15, 33, 'K'); put(14, 38, '*'); put(11, 29, 'i'); put(11, 41, 'i')
# 3. the chasm: a crumbling bridge (safe-ish) or the whip on the roof (a gem in the middle)
put(15, 42, 'W')
carve(46, 55, 11, H - 1)
carve(46, 55, 16, 16, '%')
put(13, 50, '*'); put(11, 47, 'i'); put(11, 53, 'i')
# 4. on the other side: checkpoint, cabbage, and up a shaft (jump pad, or climb the wall)
carve(56, 74, 11, 15); put(15, 58, 'C'); put(15, 61, 'P'); put(15, 65, 'c')
carve(70, 74, 3, 15)
put(15, 71, 'J'); put(15, 72, 'J'); put(15, 73, 'J')
# 5. the upper tunnel (floor row 8) with a spike pit
carve(75, 100, 3, 7); put(7, 79, 'C'); put(7, 82, 'c')
carve(86, 88, 8, 9); put(9, 86, '^'); put(9, 87, '^'); put(9, 88, '^')
put(3, 84, 'i'); put(3, 92, 'i'); put(7, 92, 'c')
# 6. the film set: a big chamber at the end
carve(100, 108, 1, 7); put(7, 101, 'c'); put(6, 97, '*'); put(7, 106, 'G'); put(1, 103, 'i')

header = [
    "@job Carry the big lamp to the cave film set",
    "@client A film crew",
    "@cargo lamp",
    "@quote Lights! Camera! Where are the lights?",
    "@review1 We filmed in the dark. Art film now.",
    "@review2 Bit dim. Like you two.",
    "@review3 Oscar-worthy lighting!",
    "@yeti off",
    "@theme cave",
    "@pay 450",
    "@par 150",
    "@stars 7",
    "; Job 5 (Josefine): the cave. Dark: you only see near yourselves, crystals c and the film set.",
    "; Safe route: the crumbling bridge. Brave route: the whip on the roof (a gem in the middle).",
    "; Made by tools/make_level5.py - change it there and run it again.",
]
path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "levels", "level5.txt")
with open(path, "w") as f:
    f.write("\n".join(header + ["".join(r) for r in g]) + "\n")
print("level5 ok", W, "x", H)
