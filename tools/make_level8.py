"""Builds levels/level8.txt: job 8, the storm peak (Josefine). The end of act 2: everything
you've learned on one climb, in a snow storm - ice, a crumbling bridge, a Kaboomer, spikes,
a jump pad, seagulls with fart bombs, and the yeti (on). Change it here and run again:
    python3 tools/make_level8.py"""
import os

W, H = 150, 34
g = [['.'] * W for _ in range(H)]

def fill(c0, c1, r0, r1, ch='#'):
    for r in range(r0, r1 + 1):
        for c in range(c0, c1 + 1):
            g[r][c] = ch

def put(r, c, ch):
    g[r][c] = ch

# rising ledges, each 2 higher with a 3-wide gap (an easy jump, a long fall)
LEDGES = [(0, 14, 31), (18, 32, 29), (36, 52, 27), (56, 72, 25), (76, 90, 23), (94, 108, 21), (112, 127, 19)]
for c0, c1, top in LEDGES:
    fill(c0, c1, top, H - 1)
fill(128, W - 1, 10, H - 1)                          # the summit block: a 9-tile climb

put(30, 3, 'S'); put(30, 5, 'C'); put(30, 8, '>'); put(30, 1, 'T')
fill(20, 30, 29, 29, '~')                            # ice
fill(40, 46, 27, 27, '%'); fill(40, 46, 28, H - 1, '.'); put(26, 43, '*')  # crumbling bridge, a gem over it
put(24, 58, 'C'); put(24, 66, 'K')                   # a Kaboomer
put(22, 82, '^'); put(22, 83, '^')                   # spikes
put(20, 96, 'C'); put(20, 98, 'B')                   # the bow: shoot the gulls (or the yeti)
put(20, 101, 'J'); put(20, 102, 'J'); put(20, 103, 'J')
fill(103, 112, 13, 13); put(12, 108, '*')            # up the pad to a gem
put(18, 114, 'C')
put(9, 132, 'T'); put(9, 140, 'G'); put(9, 144, '^'); put(9, 145, '^'); put(9, 147, '*')
for row in (8, 15, 22):                               # seagull lanes, in the wind
    put(row, 1, 'M')

header = [
    "@job Fetch a 'genuine' yeti tooth from the storm peak",
    "@client Dubious History Museum",
    "@cargo tooth",
    "@quote It's definitely real. Probably. Bring it.",
    "@review1 That's a goat tooth.",
    "@review2 Real enough for the gift shop.",
    "@review3 Our new star exhibit!",
    "@theme storm",
    "@pay 650",
    "@par 170",
    "@stars 13",
    "; Job 8 (Josefine): the storm peak, the end of act 2. Everything at once, and the yeti.",
    "; Made by tools/make_level8.py - change it there and run it again.",
]
path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "levels", "level8.txt")
with open(path, "w") as f:
    f.write("\n".join(header + ["".join(r) for r in g]) + "\n")
print("level8 ok", W, "x", H)
