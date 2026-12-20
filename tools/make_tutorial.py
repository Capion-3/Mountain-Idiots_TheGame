"""Builds levels/tutorial.txt: a short level that teaches the controls, one thing at a time,
with a note above each station (@hint lines). Run again after changing it:
    python3 tools/make_tutorial.py      (Free play: "Test: tutorial")   - Bastian"""
import os

W, H = 116, 22
GROUND = 18                      # top row of the ground
g = [['.'] * W for _ in range(H)]
hints = []

def fill(c0, c1, r0, r1, ch='#'):
    for r in range(r0, r1 + 1):
        for c in range(c0, c1 + 1):
            g[r][c] = ch

def block(c0, c1, height):       # ground `height` tiles above the normal ground
    fill(c0, c1, GROUND - height, H - 1)

def put(r, c, ch):
    g[r][c] = ch

def hint(c, height, text):       # a note above the tile you stand on at column c
    hints.append((c, GROUND - 1 - height, text))

F = GROUND - 1                   # the row you stand in on the normal ground
fill(0, W - 1, GROUND, H - 1)    # ground everywhere ...
fill(0, 1, 2, H - 1)             # ... walls at both ends
fill(W - 2, W - 1, 2, H - 1)

# 1. walk, in and out
put(F, 5, 'S'); put(F, 3, 'T')
hint(6, 0, "Walk: A/D or arrows.   In and out: W/S or up/down")
# 2. jump: a step up, then a gap
hint(13, 0, "Jump: Space or Right Shift.   Jump together!")
block(16, 19, 2)
fill(22, 24, GROUND, H - 1, '.')                   # a gap: fall in and you start over
hint(20, 0, "Jump the gap!")
put(F, 27, 'T')
# 3. climb a wall
hint(29, 0, "Hold grip (Left Shift or -) at the wall, push into it: climb")
block(32, 45, 6)
put(GROUND - 7, 37, '*')
hint(40, 6, "Partner down there? Hold push/grab (Q or .): haul")
# 4. checkpoint, cabbage double jump
put(F, 48, 'C')
put(F, 50, 'P')
hint(51, 0, "Eat the cabbage: jump again in the air (a fart!)")
block(56, 61, 4)
# 5. jump pad up to a high ledge
put(F, 64, 'J'); put(F, 65, 'J'); put(F, 66, 'J')
hint(63, 0, "Land on the jump pad, steer onto the ledge")
block(69, 78, 7)
put(GROUND - 8, 74, '*')
# 6. checkpoint, the bow and a tall wall
put(F, 82, 'C')
put(F, 85, 'B')
hint(86, 0, "Bow: hold E or Enter, let go to shoot. Arrows are steps")
block(91, W - 3, 9)
put(GROUND - 10, 96, '*')
# 7. the goal
hint(104, 9, "Everyone to the flag!")
put(GROUND - 10, 109, 'G')
put(GROUND - 10, 107, '>')

lines = ["@theme day", "@yeti off",
         "; Tutorial (Bastian): one thing at a time, a note above each station.",
         "; Made by tools/make_tutorial.py - change it there and run it again."]
lines += ["@hint %d %d %s" % h for h in hints]
lines += [''.join(row) for row in g]
path = os.path.join(os.path.dirname(__file__), '..', 'levels', 'tutorial.txt')
with open(path, 'w') as f:
    f.write('\n'.join(lines) + '\n')
print(path)
