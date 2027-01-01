#!/usr/bin/env python3
"""Draws what is spilled on the road, seen from straight above, 48 x 48 dots: src/spots.h. The game paints it over the road with these colours, some of them see-through.
The far side of the road is at the top; the light comes from there, so the one glint sits near the upper left edge."""
import math, os
N = 48; HERE = os.path.dirname(os.path.abspath(__file__))
JAM = [(0, 0, 0, 0), (104, 8, 32, 29), (146, 14, 42, 28), (184, 28, 54, 25), (238, 104, 108, 27), (255, 226, 218, 32), (58, 10, 26, 13), (232, 46, 52, 32), (170, 20, 42, 32), (255, 132, 116, 32), (112, 184, 78, 32), (54, 122, 62, 32), (252, 210, 112, 32)]
JAMR = JAM[:1] + [(92, 4, 28, 31), (150, 14, 42, 31), (246, 134, 138, 31), (255, 208, 198, 32)] + JAM[5:]      # on red ground: a broad pale rim
INK = [(0, 0, 0, 0), (18, 20, 58, 31), (32, 34, 94, 30), (54, 60, 138, 28), (122, 134, 214, 26), (222, 232, 255, 32), (14, 14, 40, 13)]
def shape(blobs, k=2.6):                                      # how far inside the spill each dot lies: round blobs (x, y, r) that run into one another
    return [[k * math.log(sum(math.exp((r - math.hypot(x + .5 - a, (y + .5 - b))) / k) for a, b, r in blobs)) for x in range(N)] for y in range(N)]
def spill(F, thick, drops):                                   # the tones: deep in the middle, thin toward the edge, a light rim where it faces the light, a soft dark edge below
    P = [[0] * N for _ in range(N)]; g = lambda x, y: F[y][x] if 0 <= x < N and 0 <= y < N else -9
    out = [(x, y) for y in range(-1, N + 1) for x in range(-1, N + 1) if g(x, y) <= 0]
    for y in range(N):
        for x in range(N):
            if F[y][x] <= 0: P[y][x] = 6 if g(x, y - 1) > 0 or g(x, y - 2) > 0 and F[y][x] > -2.2 else 0; continue
            d = min(math.hypot(x - a, y - b) for a, b in out); P[y][x] = 4 if d < 1.2 else 3 if d < 2.9 else 2 if d < thick else 1
    for a, b, r in drops:                                     # drops thrown out of it: solid, one light dot on top
        for y in range(N):
            for x in range(N):
                d = r - math.hypot(x + .5 - a, y + .5 - b)
                if d > 0: P[y][x] = 4 if y + .5 < b - r * .35 and x + .5 < a + r * .3 else 2
                elif d > -1.1 and y > b and P[y][x] == 0 and abs(x + .5 - a) < r: P[y][x] = 6
    return P
def put(P, art, x0, y0, key):
    for y, row in enumerate(art.split('/')):
        for x, c in enumerate(row):
            if c != '.': P[y0 + y][x0 + x] = key[c]
BERRY = dict(g=10, G=11, r=7, R=8, h=9, s=12, d=1)
STRAW = '...g.gg.../..gggGgg../.hrgGrrgR./hhrrsrrrRR/hrsrrrsrRR/hrrrsrrrRR/.rsrrrsRR./.rrrsrrRR./..rrrsRR../...rrRR.../....RR....'
HALF = '..gGg../.rhhrR./rh55hrR/rh55hrR/rhh5hrR/.rhhrR./..rrR..'
BERRY['5'] = 5
def seeds(P, L):
    for x, y in L: P[y][x] = 12
def glint(P, L):
    for x, y in L: P[y][x] = 5
def jam():                                                  # a poured pool with two whole strawberries
    P = spill(shape([(23, 23, 11.5), (12.5, 18, 5.5), (12, 31, 5), (22, 37, 5.5), (34, 34, 5.5), (37.5, 22, 5), (30, 12, 5.5), (19, 11.5, 4)]), 6, [(44, 36, 2.7), (4, 9, 2.2), (40, 43.5, 1.6), (5.5, 41, 1.9), (44, 9, 1.5)])
    put(P, STRAW, 26, 14, BERRY); put(P, HALF, 13, 26, BERRY); seeds(P, [(20, 16), (15, 21), (23, 22), (31, 31), (26, 34), (37, 26), (23, 29)]); glint(P, [(12, 17), (13, 15), (13, 16), (14, 14), (15, 13), (16, 13), (17, 12), (12, 18), (14, 15)]); return P
def ink():
    P = spill(shape([(24, 24, 12.5), (11.5, 21, 5), (14, 33, 5.5), (26, 38, 4.5), (36.5, 32, 5.5), (37, 19, 5), (27, 10.5, 5), (16, 12.5, 3.5)]), 5, [(44, 40, 2.5), (4.5, 9, 2.0), (36, 44.5, 1.6), (44, 8, 1.5), (4, 41, 1.4)])
    glint(P, [(13, 18), (14, 16), (14, 17), (15, 15), (16, 14), (17, 14), (18, 13), (13, 19), (15, 16)]); return P
def half(P):                                                  # half the size: what most of the four dots are; the rim and the fruit win a draw
    M = len(P) // 2; W = [4, 7, 1, 2, 3, 8, 10, 9, 11, 12, 5, 6, 0]
    return [[max(W, key=lambda c: (sum(P[2 * y + b][2 * x + a] == c for a in (0, 1) for b in (0, 1)) - (.6 if c == 12 else -1.6 if c == 5 and any(P[2 * y + b][2 * x + a] == 5 for a in (0, 1) for b in (0, 1)) else 0), -W.index(c))) for x in range(M)] for y in range(M)]
def main(out):
    L = [("JAM", jam()), ("INK", ink())]
    with open(out, "w") as h:
        h.write("/* made by tools/gen_spots.py: spilled jam and ink from above, 48 x 48 dots, then 24 x 24 and 12 x 12 for further off, two dots to a byte; what each colour is, and how much of it covers the road (of 32) */\n")
        for n, P in (("JAM", JAM), ("JAMR", JAMR), ("INK", INK)): h.write("static const uint16_t SPOT_C_%s[16] = { %s };\nstatic const uint8_t SPOT_K_%s[16] = { %s };\n" % (n, ", ".join("MOTE_RGB565(%d, %d, %d)" % c[:3] for c in P), n, ", ".join(str(c[3]) for c in P)))
        for n, P in L: f = [c for Q in (P, half(P), half(half(P))) for r in Q for c in r]; h.write("static const uint8_t SPOT_%s[%d] = { %s };\n" % (n, len(f) // 2, ",".join(str(f[i] | f[i + 1] << 4) for i in range(0, len(f), 2))))
    return L
if __name__ == "__main__": main(os.path.join(HERE, "..", "src", "spots.h"))
