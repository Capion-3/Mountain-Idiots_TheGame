"""Builds levels/level6.txt: job 6, the wolf valley (Josefine).
Wolves sleep in the valley and hunt you when they see you, but they can't climb:
walls and ledges are safe (checkpoints are up there). The gems are on the high, safe-ish
route or right in the middle of a pack. Change it here and run again:
    python3 tools/make_level6.py"""
import os

W, H = 140, 22
FLOOR = 19                     # close enough below the ledges that you see the wolves                     # valley floor (top row of the ground)
g = [['.'] * W for _ in range(H)]

def fill(c0, c1, r0, r1, ch='#'):
    for r in range(r0, r1 + 1):
        for c in range(c0, c1 + 1):
            g[r][c] = ch

def put(r, c, ch):
    g[r][c] = ch

fill(0, W - 1, FLOOR, H - 1)
V = FLOOR - 1                  # standing on the valley floor

# 1. start up on a rock, look down into the valley
fill(0, 8, 12, V)
put(11, 2, 'T'); put(11, 4, 'S'); put(11, 6, 'C'); put(11, 8, '>')
fill(9, 11, 16, V)                                   # a step down
# 2. the first wolves sleep in the valley; a wall to run up
put(V, 20, 'w'); put(V, 23, 'w')
for c in (14, 17, 26): put(V, c, 'f')
fill(31, 32, 14, V); fill(31, 36, 14, 14)            # safe ledge on top (5 high: too high for wolves)
put(13, 34, 'C')
# 3. a meadow with a pack of three; a jump pad up to a high ledge with a gem
put(V, 38, 'P')
put(V, 44, 'J'); put(V, 45, 'J'); put(V, 46, 'J')
fill(44, 56, 13, 13); put(12, 52, '*')
put(V, 50, 'w'); put(V, 53, 'w'); put(V, 56, 'w')
for c in (40, 48, 58): put(V, c, 'f')
# 4. a tall wall (climb it if you're down there), the upper route with a checkpoint
fill(61, 62, 13, V); fill(61, 75, 13, 13)
put(12, 66, 'C'); put(12, 64, 'f')
fill(70, 71, 9, 12); put(8, 70, '*')                 # a little tower: a gem on top
# 5. down into the last valley: two wolves guard a gem
put(V, 85, 'w'); put(V, 88, 'w'); put(V, 92, '*')
for c in (80, 83, 95): put(V, c, 'f')
fill(101, 102, 13, V); fill(101, 109, 13, 13)        # 9 tiles: one climb (the wolves can't follow)
put(12, 104, 'C'); put(12, 106, 'f')
# 6. up the last steps to the watchers' camp
fill(110, 113, 10, 12)
fill(116, W - 1, 7, 12)
put(6, 118, 'f'); put(6, 121, 'f'); put(6, 124, 'T'); put(6, 130, 'G'); put(6, 136, 'T')

header = [
    "@job Photograph the yeti tracks before they melt",
    "@client Yeti Watch Club",
    "@cargo camera",
    "@quote The tracks are real! Bring the camera!",
    "@review1 Blurry. Like the yeti.",
    "@review2 One good photo. Of a wolf.",
    "@review3 Proof! Finally! Front page!",
    "@yeti off",
    "@theme day",
    "@pay 500",
    "@par 140",
    "@stars 9",
    "; Job 6 (Josefine): the wolf valley. Wolves (w) hunt you but can't climb: walls and ledges are safe.",
    "; Made by tools/make_level6.py - change it there and run it again.",
]
path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "levels", "level6.txt")
with open(path, "w") as f:
    f.write("\n".join(header + ["".join(r) for r in g]) + "\n")
print("level6 ok", W, "x", H)
