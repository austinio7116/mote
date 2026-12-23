"""Candidate looks for the buildings: the whale's village drawn four ways, with planks, shingles, stairs and stones placed one by one."""
import math, random
import numpy as np
C = lambda h: np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], float)
class Pen:
    def __init__(s, a, m): s.a, s.m = a, m; s.lights = []
    def p(s, x, y, c, k=1):
        x, y = int(round(x)), int(round(y))
        if 0 <= x < s.a.shape[1] and 0 <= y < s.a.shape[0]: s.a[y, x] = s.a[y, x] * (1 - k) + C(c) * k; s.m[y, x] = 1
    def r(s, x, y, w, h, c): [s.p(i, j, c) for j in range(y, y + h) for i in range(x, x + w)]
    def l(s, x0, y0, x1, y1, c): n = max(abs(x1 - x0), abs(y1 - y0), 1); [s.p(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, c) for i in range(n + 1)]
    def win(s, x, y, w=2, h=3, fr='3a2438'): s.r(x - 1, y - 1, w + 2, h + 2, fr); s.r(x, y, w, h, 'ffc850'); s.r(x, y, w, 1, 'fff4b0'); s.lights.append((x + w / 2, y + h / 2))
    def glow(s, r=5, k=.3):
        Y, X = np.mgrid[0:s.a.shape[0], 0:s.a.shape[1]]
        for x, y in s.lights: g = np.exp(-((X - x) ** 2 + (Y - y) ** 2) / (r * r)) * k * s.m; s.a += g[..., None] * C('ff9a40')
    def smoke(s, x, y, n=9): [s.p(x + round(1.6 * math.sin(i * .8)) + (i > 4), y - i, 'd8c8e0', .75 - i * .07) for i in range(n)]
def shingles(p, x, y, w, h, c, slope=1, sag=0):
    """a long roof seen from the side, h rows: dark ends, a lit ridge, tiles in rows with their joints staggered"""
    hi, md, lo, dk = c
    for j in range(h):
        d = (h - 1 - j) * slope; x0, x1 = int(x + d), int(x + w - d)
        for i in range(x0, x1): u = (i - x) / w; q = y + j + round(sag * math.sin(u * math.pi)); t = (i + (j // 2 % 2) * 2) % 4 == 0; p.p(i, q, hi if j == 0 else dk if j % 2 and t else lo if j % 2 else md if u < .7 else lo)
        p.p(x0, y + j, hi if j else dk); p.p(x1 - 1, y + j, dk)
    for i in range(x, x + w): p.p(i, y + h + round(sag * math.sin((i - x) / w * math.pi)), dk)
def gable(p, x, y, w, c, wall, k=1.0):
    """a roof seen from its end: an edge board each side, and the wall going up into the point"""
    hi, md, lo, dk = c; n = (w + 1) // 2; h = int(w / 2 * k)
    for j in range(h + 1):
        d = min(n, int((j + 1) / k)); a, b = x + n - d, x + w - 1 - n + d
        for i in range(a, b + 1): p.p(i, y + j, wall)
        for i, v in ((a - 1, hi), (a, md), (b, lo), (b + 1, dk)): p.p(i, y + j, v)
def planks(p, x, y, w, h, c, up=1, seed=0):
    hi, md, lo, dk = c; R = random.Random(seed)
    for i in range(w):
        for j in range(h):
            q = i if up else j; e = q % 3 == 2; v = R.random(); p.p(x + i, y + j, dk if j == 0 else lo if e or i > w - 3 else hi if q % 3 == 0 and v > .35 else md)
def stones(p, x, y, w, h, c, seed=0, rough=.16):
    hi, md, lo, dk = c; R = random.Random(seed)
    for i in range(w):
        for j in range(h): v = R.random(); u = i / max(1, w - 1); p.p(x + i, y + j, dk if j == 0 else lo if u > .72 else hi if u < .22 else md if v > rough else lo if v < rough * .5 else hi)
WOOD = ('d8a878', 'a87450', '74484a', '40263a'); GREY = ('b8a8a8', '86788c', '5c5070', '362c4c'); RUST = ('f89868', 'd0583c', '943448', '5a1c3c'); TEAL = ('90dcc0', '48a094', '2c6880', '1c3c5c'); OCHRE = ('ffd878', 'd89840', '9c5c38', '5c3034'); SLATE = ('a8b8e8', '6478b8', '44508c', '282c5c'); LIME = ('fffaf0', 'e8dce4', 'b0a0c4', '6c5c8c'); ROSE = ('ffd8c8', 'f0a898', 'b86c80', '6c3858'); BONE = ('fffce8', 'e8d8c0', 'b09ca4', '685474'); COPPER = ('b8f0d0', '68b8a0', '3c7c88', '24445c')
def driftwood(p, g):
    """A: crooked stilt houses knocked together from wrecks"""
    def house(x, y, w, h, rc, side=1, seed=1, legs=5):
        [p.r(x + 1 + i * (w - 3) // 2, y, 1, legs + 6, '4a3040') for i in range(3)]; p.l(x + 1, y + 2, x + w - 2, y + legs + 2, '5c3c44'); p.r(x - 1, y, w + 2, 1, 'b8845c'); p.r(x - 1, y + 1, w + 2, 1, '4a2c3c'); planks(p, x, y - h, w, h, GREY if seed % 2 else WOOD, 1, seed)
        if side: shingles(p, x - 2, y - h - 5, w + 4, 5, rc, 1, 1)
        else: gable(p, x - 1, y - h - w // 2 - 1, w + 2, rc, 'a87450')
    y = lambda x: int(g[x]); house(38, y(42) - 4, 11, 8, TEAL, 1, 1); p.win(42, y(42) - 10); house(55, y(60) - 6, 12, 9, RUST, 0, 2, 7); p.win(58, y(60) - 13); p.win(62, y(60) - 13); house(57, y(60) - 26, 9, 7, OCHRE, 1, 3, 0); p.win(60, y(60) - 31, 3, 2); p.r(64, y(60) - 41, 2, 6, '5c3c44'); p.smoke(65, y(60) - 42)
    house(88, y(92) - 5, 13, 8, OCHRE, 0, 5); p.win(91, y(92) - 11); p.win(96, y(92) - 11); [p.p(49 + i, y(50) - 5 + round(1.4 * math.sin(i * .6)), 'c89868') for i in range(6)]; [p.p(67 + i, y(70) - 9 + round(2 * math.sin(i / 21 * 3.14)), 'c89868') for i in range(21)]; [p.p(67 + i, y(70) - 12 + round(2 * math.sin(i / 21 * 3.14)), '8a6458') for i in range(0, 21, 1)]; [p.p(68 + i, y(70) - 11 + round(2 * math.sin(i / 21 * 3.14)), '8a6458') for i in range(0, 20, 4)]
    x = 77; b = y(78) + 2; [(p.p(x + round((b - j) * .06), j, 'd8a878' if (b - j) % 6 < 3 else 'a87450'), p.p(x + 7 - round((b - j) * .06), j, '74484a')) for j in range(b - 34, b)]; [p.l(x + round((b - j) * .06), j, x + 7 - round((b - j) * .06), j - 4, '74484a') for j in range(b - 2, b - 32, -7)]; [p.r(x + 2, j, 4, 1, 'c89868') for j in range(b - 30, b, 6)]
    p.r(x, b - 36, 8, 2, 'b8845c'); p.r(x, b - 34, 8, 1, '40263a'); p.r(x + 1, b - 41, 6, 5, '40263a'); p.r(x + 2, b - 41, 4, 5, 'ffe890'); p.r(x + 3, b - 41, 2, 5, 'ffffff'); p.lights += [(x + 4, b - 39)] * 3; [p.r(x + i, b - 42 - i, 8 - 2 * i, 1, TEAL[1 if i else 2]) for i in range(4)]; p.p(x + 4, b - 46, 'ffe070')
    p.l(48, y(48) - 30, 48, y(48) - 4, '74484a'); [p.r(49, y(48) - 30 + i, 6 - i, 1, 'd0583c' if i < 3 else '943448') for i in range(5)]
def harbour(p, g):
    """B: a whitewashed harbour town in steps, slate and terracotta, stairs and arches"""
    y = lambda x: int(g[x])
    def terrace(x, yy, w, h): [p.p(x + i, yy + j, '5c5078' if j % 3 == 2 or (i + j // 3 * 2) % 5 == 0 else ('c8b8c8', 'a898b0', '8c7ca0')[min(2, i * 3 // w)]) for i in range(w) for j in range(h)]; p.r(x, yy, w, 1, 'fff0e0')
    def house(x, yy, w, h, rc, wc=LIME, side=1, seed=0): stones(p, x, yy - h, w, h, wc, seed, .06); shingles(p, x - 1, yy - h - 4, w + 2, 4, rc, .8) if side else gable(p, x - 1, yy - h - (w + 2) // 2, w + 2, rc, wc[1])
    def door(x, yy, c='3c7088'): p.r(x, yy - 4, 3, 4, c); p.p(x + 1, yy - 5, c); p.p(x, yy - 5, '6c5c8c'); p.p(x + 2, yy - 5, '6c5c8c')
    b = y(70); terrace(38, b - 3, 66, 9); terrace(48, b - 12, 40, 9); terrace(56, b - 20, 20, 8)
    house(57, b - 20, 9, 9, SLATE, LIME, 0, 3); p.win(60, b - 26); house(67, b - 20, 8, 6, RUST, ROSE, 1, 4); p.win(70, b - 24, 2, 2); house(49, b - 12, 8, 6, RUST, LIME, 1, 1); p.win(52, b - 16, 2, 2); [p.p(60 + i, b - 12 + j, '4c4068') for i, j in ((0, -5), (1, -6), (2, -6), (3, -5))]; p.r(60, b - 16, 4, 4, '2c2448'); house(39, b - 3, 10, 7, SLATE, ROSE, 1, 2); p.win(41, b - 7, 2, 2); door(45, b - 3)
    house(54, b - 3, 11, 6, OCHRE, LIME, 1, 6); p.win(56, b - 7, 2, 2); p.win(61, b - 7, 2, 2); house(92, b - 3, 11, 8, RUST, LIME, 0, 7); p.win(95, b - 9); door(98, b - 3, '8c3c50'); [p.r(68 + i, b - 4 - i, 3, 1, 'fff0e0') for i in range(8)]; [p.r(68 + i, b - 3 - i, 3, 1, '786c90') for i in range(8)]
    x = 80
    for j in range(38):
        w = 3.6 + j * .05; yy = b - 13 - 25 + j
        for i in range(-4, 6): u = (i - .5) / w; abs(u) <= 1 and j < 27 and p.p(x + i, yy, ('fffaf0' if u < -.3 else 'e8dce4' if u < .35 else 'b0a0c4') if not 8 <= j < 14 else ('f89868' if u < -.3 else 'd0583c' if u < .35 else '943448'))
    t = b - 39; p.r(x - 5, t, 12, 1, 'fff0e0'); p.r(x - 5, t + 1, 12, 1, '4c4068'); [p.p(x - 5 + i, t - 1, 'd8c8d0') for i in range(0, 12, 2)]; p.r(x - 3, t - 6, 8, 6, '4c4068'); p.r(x - 2, t - 6, 6, 6, 'ffe890'); p.r(x, t - 6, 2, 6, 'ffffff'); p.lights += [(x + 1, t - 3)] * 3; [p.r(x - 3 + i, t - 7 - i, 8 - 2 * i, 1, RUST[0 if i > 2 else 1]) for i in range(4)]; p.p(x + 1, t - 11, 'ffe070'); p.win(x, b - 18, 1, 2)
def hulls(p, g):
    """C: upturned boats on bone and stone, portholes, a lamp in the mouth of a shell"""
    y = lambda x: int(g[x])
    def hull(x, yy, w, h, c, wall, wh, seed=0):
        hi, md, lo, dk = c; stones(p, x + 2, yy - wh, w - 4, wh, wall, seed, .3)
        for j in range(h):
            t = (h - j) / h; d = int(round((w / 2) * (1 - math.sqrt(max(0, 1 - t ** 2.2)))))
            for i in range(x + d, x + w - d): p.p(i, yy - wh - h + j, hi if j == 0 or i == x + d else dk if (j % 3 == 2 and (i + j) % 7) or i == x + w - d - 1 else lo if i > x + w * .68 else md)
        p.r(x - 1, yy - wh, w + 2, 1, hi); p.r(x, yy - wh + 1, w, 1, dk); [p.p(x + w // 2 + i, yy - wh - h - 1, WOOD[1]) for i in range(-3, 4)]; p.p(x - 2, yy - wh - 1, hi); p.p(x + w + 1, yy - wh - 1, md)
    def port(x, yy): [p.p(x + i, yy + j, 'e0a850') for i in range(-2, 3) for j in range(-2, 3) if 3 < i * i + j * j < 7]; [p.p(x + i, yy + j, 'ffe080') for i in (-1, 0, 1) for j in (-1, 0, 1)]; p.p(x - 1, yy - 1, 'ffffff'); p.lights.append((x, yy))
    def rib(x, yy, h, w, s): [(p.p(x + s * w * math.sin(t / h * 1.5), yy - t, BONE[0]), p.p(x + s * w * math.sin(t / h * 1.5) + 1, yy - t, BONE[2])) for t in range(h)]
    hull(36, y(43) + 1, 16, 8, RUST, BONE, 5, 1); port(44, y(43) - 8); p.r(42, y(43) - 3, 3, 4, '40263a'); hull(56, y(64) - 9, 15, 8, TEAL, WOOD, 6, 2); port(63, y(64) - 19); p.win(60, y(64) - 13, 2, 2); p.win(66, y(64) - 13, 2, 2); hull(53, y(62) + 1, 20, 1, WOOD, BONE, 9, 3); [p.r(56 + i * 6, y(62) - 5, 3, 6, '40263a') for i in range(3)]; p.r(56, y(62) - 5, 3, 1, 'ffc850'); p.r(62, y(62) - 4, 3, 3, 'ffc850'); hull(89, y(95) + 2, 15, 7, OCHRE, BONE, 5, 4); port(96, y(95) - 7)
    [(rib(52 + i * 0 - 24 + k * 0, y(30), 0, 0, 1)) for i in range(0) for k in range(0)]; [rib(q, y(q) + 2, h, 7, d) for q, h, d in ((30, 26, 1), (53, 14, -1), (74, 20, -1), (87, 24, 1), (108, 24, -1))]
    x, b = 80, y(80) + 1
    for j in range(30):                                                                                   # a tall spiral shell, the lamp in its mouth
        w = 5.4 * (1 - (j / 30) ** 1.5) + .8
        for i in range(-6, 8): u = i / w; abs(u) <= 1 and p.p(x + i, b - j, ROSE[3] if (j * 2 + i) % 10 < 2 else ROSE[0] if u < -.35 else ROSE[1] if u < .4 else ROSE[2])
    [p.p(x + i, b - 30 - j, 'fffaf0' if i == 0 else 'd8c8d0') for i in (0, 1) for j in range(3)]; [p.p(x + i, b - 11 + j, '40263a') for i in range(-3, 4) for j in range(-4, 4) if i * i + j * j < 13]; [p.p(x + i, b - 11 + j, 'ffe890' if i * i + j * j > 2 else 'ffffff') for i in range(-2, 3) for j in range(-2, 3) if i * i + j * j < 6]; p.lights += [(x, b - 11)] * 4
def pagoda(p, g):
    """D: tall and thin: stacked timber towers with curved roofs and paper lanterns"""
    y = lambda x: int(g[x])
    def tower(x, yy, w, fl, rc, seed=0):
        for k in range(fl):
            ww = w - k * 2; xx = x + k; h = 7; planks(p, xx, yy - h, ww, h, ('f8e4c0', 'e0b890', 'a87868', '4a2840'), 1, seed + k); [p.r(xx + i, yy - h, 1, h, '8c3c40') for i in (0, ww - 1)]; [p.win(xx + 2 + i * 4, yy - 5, 2, 3, '6c2c3c') for i in range((ww - 2) // 4)]; yy -= h
            for j in range(4):
                d = j - 1 if k < fl - 1 else j - 1; a, b = xx - 3 + (3 - j), xx + ww + 2 - (3 - j)
                for i in range(a, b + 1): p.p(i, yy - 3 + j, rc[0] if j == 0 else rc[1] if (i + j) % 3 else rc[2])
            p.p(xx - 4, yy - 1, rc[0]); p.p(xx + ww + 3, yy - 1, rc[1]); [p.p(i, yy + 1, rc[3]) for i in range(xx - 2, xx + ww + 2)]; yy -= 3
        [p.r(x + fl - 1 + i, yy - i, w - 2 * fl + 2 - 2 * i, 1, rc[1]) for i in range(max(1, (w - 2 * fl + 2) // 2))]; p.r(x + w // 2, yy - 7, 1, 4, 'ffe070')
    tower(39, y(43) + 1, 10, 2, TEAL, 1); tower(55, y(60) + 1, 13, 3, RUST, 2); tower(89, y(94) + 1, 12, 2, SLATE, 3); tower(76, y(79) + 1, 9, 4, OCHRE, 4); p.lights += [(80, y(79) - 38)] * 2
    for x0, x1, yy in ((49, 54, y(50) - 14), (69, 75, y(70) - 15), (85, 89, y(86) - 12)): [p.p(i, yy + round(2 * math.sin((i - x0) / (x1 - x0) * 3.14)), '6c4458') for i in range(x0, x1 + 1)]; m = (x0 + x1) // 2; p.r(m, yy + 3, 2, 3, 'ff7850'); p.p(m, yy + 3, 'ffe090'); p.lights.append((m, yy + 4))
