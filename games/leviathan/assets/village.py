"""Leviathan's buildings: upturned boats on bone and stone, portholes, whale ribs, and tall spiral shells with a lamp in the mouth. Planks and stones are set one by one.
Used by gen_scene.py and gen_board.py; a Pen draws on any picture `a` with its mask `m`."""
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
def stones(p, x, y, w, h, c, seed=0, rough=.16):
    hi, md, lo, dk = c; R = random.Random(seed)
    for i in range(w):
        for j in range(h): v = R.random(); u = i / max(1, w - 1); p.p(x + i, y + j, dk if j == 0 else lo if u > .72 else hi if u < .22 else md if v > rough else lo if v < rough * .5 else hi)
WOOD = ('d8a878', 'a87450', '74484a', '40263a'); GREY = ('b8a8a8', '86788c', '5c5070', '362c4c'); RUST = ('f89868', 'd0583c', '943448', '5a1c3c'); TEAL = ('90dcc0', '48a094', '2c6880', '1c3c5c'); OCHRE = ('ffd878', 'd89840', '9c5c38', '5c3034'); SLATE = ('a8b8e8', '6478b8', '44508c', '282c5c'); LIME = ('fffaf0', 'e8dce4', 'b0a0c4', '6c5c8c'); ROSE = ('ffd8c8', 'f0a898', 'b86c80', '6c3858'); BONE = ('fffce8', 'e8d8c0', 'b09ca4', '685474'); COPPER = ('b8f0d0', '68b8a0', '3c7c88', '24445c')
def hull(p, x, yy, w, h, c, wall=BONE, wh=5, seed=0, chimney=0):                          # x, yy: left foot; w wide; the boat is h high, on walls wh high
    hi, md, lo, dk = c; stones(p, x + 2, yy - wh, w - 4, wh, wall, seed, .3)
    for j in range(h):
        t = (h - j) / h; d = int(round((w / 2) * (1 - math.sqrt(max(0, 1 - t ** 2.2)))))
        for i in range(x + d, x + w - d): p.p(i, yy - wh - h + j, hi if j == 0 or i == x + d else dk if (j % 3 == 2 and (i + j) % 7) or i == x + w - d - 1 else lo if i > x + w * .68 else md)
    p.r(x - 1, yy - wh, w + 2, 1, hi); p.r(x, yy - wh + 1, w, 1, dk); k = max(1, w // 5); [p.p(x + w // 2 + i, yy - wh - h - 1, WOOD[1]) for i in range(-k, k + 1)]; p.p(x - 2, yy - wh - 1, hi); p.p(x + w + 1, yy - wh - 1, md)
    if chimney: p.r(x + w - 5, yy - wh - h - 2, 2, 4, '5c3c44'); p.p(x + w - 5, yy - wh - h - 2, 'b8845c'); p.smoke(x + w - 4, yy - wh - h - 3, 7)
def port(p, x, yy, big=1):
    if big: [p.p(x + i, yy + j, 'e0a850') for i in range(-2, 3) for j in range(-2, 3) if 3 < i * i + j * j < 7]; [p.p(x + i, yy + j, 'ffe080') for i in (-1, 0, 1) for j in (-1, 0, 1)]
    else: p.r(x - 1, yy - 1, 3, 3, 'e0a850'); p.p(x, yy, 'ffe890'); p.p(x + 1, yy, 'ffe080')
    p.p(x - 1 if big else x, yy - 1 if big else yy, 'ffffff'); p.lights.append((x, yy))
def door(p, x, yy, h=4): p.r(x, yy - h, 3, h, '40263a'); p.r(x, yy - h, 3, 1, 'ffc850'); p.p(x + 1, yy - h + 1, 'ffe890')
def rib(p, x, yy, h, w, s, c=None): c = c or BONE; [(p.p(x + s * w * math.sin(t / h * 1.5), yy - t, c[0]), p.p(x + s * w * math.sin(t / h * 1.5) + 1, yy - t, c[2]), t < h * .4 and p.p(x + s * w * math.sin(t / h * 1.5) - 1, yy - t, c[1])) for t in range(h)]
def shell(p, x, b, h=30, r=5.4, c=ROSE, lamp=11, bands=10):                                # a tall spiral shell, the lamp in its mouth
    for j in range(h):
        w = r * (1 - (j / h) ** 1.5) + .8
        for i in range(-int(r) - 1, int(r) + 3): u = i / w; abs(u) <= 1 and p.p(x + i, b - j, c[3] if (j * 2 + i) % bands < 2 else c[0] if u < -.35 else c[1] if u < .4 else c[2])
    [p.p(x + i, b - h - j, 'fffaf0' if i == 0 else 'd8c8d0') for i in (0, 1) for j in range(3)]
    if lamp:
        k = max(1.6, r * .68); [p.p(x + i, b - lamp + j, '40263a') for i in range(-5, 6) for j in range(-5, 6) if i * i + j * j < k * k]; [p.p(x + i, b - lamp + j, 'ffe890' if i * i + j * j > k * .4 else 'ffffff') for i in range(-4, 5) for j in range(-4, 5) if i * i + j * j < (k - 1.1) ** 2]; p.lights += [(x, b - lamp)] * 3
def cabin(p, x, yy, w, h, c, k=0):                                                         # a small hull house, sized to its place; k picks the wall
    wall = (BONE, WOOD, LIME)[k % 3]; wh = 4 if h < 8 else 6; hull(p, x - w - 2, yy, w * 2 + 5, max(4, h - 2), c, wall, wh, k); port(p, x, yy - wh - max(4, h - 2) // 2 - 1, w > 4); door(p, x - 1, yy, wh - 1)
def skull(p, x, y):                                                                        # a great fish's skull, 26 wide
    for j in range(13):
        for i in range(26):
            u, v = (i - 9) / 10, (j - 6) / 6.4; a = u * u + v * v < 1; b = i >= 9 and abs(j - 5.5) < 4.6 - (i - 9) * .2
            if (a or b) and not (j > 6 and i > 11 and (j - 7) < 1.3): l = -u * .4 - v * .7; p.p(x + i, y + j, BONE[0] if l > .25 else BONE[1] if l > -.25 else BONE[2])
    [p.p(x + 7 + i, y + 5 + j, '40263a') for i in range(-3, 4) for j in range(-3, 4) if i * i + j * j < 9]; [p.p(x + 13 + i * 2, y + 6 + j, BONE[0]) for i in range(6) for j in range(2)]; [p.p(x + 13 + i, y + 12, BONE[2]) for i in range(11)]
