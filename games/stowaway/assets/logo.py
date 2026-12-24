#!/usr/bin/env python3
"""The name, as a run of hull plates with holes gnawed through it and light behind. Writes logo.png, 120 x 34; then mote bake."""
import os, math, random
from PIL import Image
D = os.path.dirname(os.path.abspath(__file__)); F = dict(S='011110 110011 110000 011110 000011 110011 011110', T='111111 111111 001100 001100 001100 001100 001100', O='011110 110011 110011 110011 110011 110011 011110', W='11000011 11000011 11011011 11011011 11011011 11111111 01100110', A='011110 110011 110011 111111 110011 110011 110011', Y='110011 110011 110011 011110 001100 001100 001100')
S = 4; SX = 2; name = 'STOWAWAY'; W, H = 120, 34; on = set(); x0 = 1
for n, ch in enumerate(name):
    for j, r in enumerate(F[ch].split()):
        for i, c in enumerate(r):
            if c == '1':
                for b in range(S):
                    for a in range(SX): on.add((x0 + i * SX + a, 3 + j * S + b))
    x0 += len(r) * SX + 2
on = {(x, y) for x, y in on}
def soft(on):      # corners rounded off and filled
    out = set(on)
    for y in range(H):
        for x in range(W):
            q = [(x + dx, y + dy) in on for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))]
            if (x, y) in on and ((not q[0] and not q[2]) or (not q[1] and not q[2]) or (not q[0] and not q[3]) or (not q[1] and not q[3])): out.discard((x, y))
            if (x, y) not in on and ((q[0] and q[2]) or (q[1] and q[2]) or (q[0] and q[3]) or (q[1] and q[3])): out.add((x, y))
    return out
on = soft(on); rnd = random.Random(4); im = Image.new('RGBA', (W, H), (0, 0, 0, 0)); px = im.load()
RAMP = [(240, 252, 255), (196, 220, 248), (150, 180, 226), (108, 134, 190), (78, 98, 152), (56, 72, 120)]
for (x, y) in on:
    if not (0 <= x < W and 0 <= y < H): continue
    k = (y - 3) / 28 * 4.4; up = (x, y - 1) not in on; lf = (x - 1, y) not in on; dn = (x, y + 1) not in on; rt = (x + 1, y) not in on
    if up: k = 0
    elif lf: k = max(0, k - 1.4)
    elif dn or rt: k = 5
    elif (y - 3) % 8 == 7: k += 1.2
    elif (x * 3 + y * 5) % 23 == 0: k -= .8
    c = RAMP[max(0, min(5, int(k + (.5 if (x + y) & 1 else 0))))]
    px[x, y] = c + (255,)
for (x, y) in on:      # its shadow, and light from underneath
    for d in (1, 2):
        X, Y = x + (d > 1), y + d
        if (X, Y) not in on and Y < H and X < W and px[X, Y][3] == 0: px[X, Y] = ((24, 112, 112) if d == 1 else (14, 40, 62)) + (255,)
for _ in range(9):      # moss
    x = rnd.randrange(4, W - 4); ys = [y for y in range(H) if (x, y) in on and (x, y - 1) not in on]
    if ys:
        y = rnd.choice(ys)
        for i in range(-2, 3):
            if (x + i, y) in on: px[x + i, y] = (192, 240, 128, 255) if i % 2 else (108, 192, 80, 255); (abs(i) < 2 and (x + i, y + 1) in on) and px.__setitem__((x + i, y + 1), (56, 128, 60, 255))
im.save(D + '/logo.png')
