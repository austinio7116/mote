#!/usr/bin/env python3
"""Hanabi: paints every picture the game uses into assets/*.png (then `mote bake`). python3 assets/gen_art.py   The spirits are painted by assets/spirits.py"""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_edt as edt, gaussian_filter as blur
HERE = os.path.dirname(os.path.abspath(__file__)); W = 128
C = lambda h: np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], float)
BAY = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16
def q565(a, dither=True):
    h, w = a.shape[:2]; q = np.array([8, 4, 8]); d = np.tile(BAY, (h // 4 + 1, w // 4 + 1))[:h, :w, None] if dither else .5; return (np.floor((a.clip(0, 255) + d * q) / q) * q).clip(0, 255).astype(np.uint8)
def save(a, n, alpha=None, dither=True):
    o = q565(a, dither); im = Image.fromarray(o) if alpha is None else Image.fromarray(np.dstack([o, (alpha * 255).astype(np.uint8)])); im.save(os.path.join(HERE, n + '.png')); print(n, im.size)
def grid(w, h): y, x = np.mgrid[0:h, 0:w].astype(float); return x, y
def grad(st, t): return np.stack([np.interp(t, [p for p, _ in st], [C(c)[k] for _, c in st]) for k in range(3)], -1)
def noise(w, h, seed, octs=((32, 1), (16, .5), (8, .25))):
    rs = np.random.RandomState(seed); x, y = grid(w, h); o = 0; t = 0
    for s, k in octs:
        g = rs.rand(h // s + 3, w // s + 3); u, v = x / s, y / s; i, j = u.astype(int), v.astype(int); f, e = u - i, v - j; f = f * f * (3 - 2 * f); e = e * e * (3 - 2 * e); o = o + k * ((g[j, i] * (1 - f) + g[j, i + 1] * f) * (1 - e) + (g[j + 1, i] * (1 - f) + g[j + 1, i + 1] * f) * e); t += k
    return o / t
def px(a, x, y, c, k=1):
    x, y = int(math.floor(x)), int(math.floor(y))
    if 0 <= x < a.shape[1] and 0 <= y < a.shape[0]: a[y, x] = a[y, x] * (1 - k) + np.asarray(c) * k
def add(a, x, y, c, k=1):
    x, y = int(round(x)), int(round(y))
    if 0 <= x < a.shape[1] and 0 <= y < a.shape[0]: a[y, x] += np.asarray(c) * k
def rect(a, x, y, w, h, c): a[max(0, int(y)):max(0, int(y + h)), max(0, int(x)):max(0, int(x + w))] = c
def glow(a, x, y, r, c, k): X, Y = grid(a.shape[1], a.shape[0]); a += np.exp(-((X - x) ** 2 + (Y - y) ** 2) / (r * r))[..., None] * np.asarray(c) * k
# ------------------------------------------------------------------ the river, in four places
H = 84
def sky(top, midc, low, glowc, seed):
    x, y = grid(W, H); a = grad([(0, top), (44, midc), (84, low)], y); n = noise(W, H, seed); a += ((n - .5) * 34)[..., None] * C('8c7cff') / 255 * np.interp(y, [0, 60], [1, .4])[..., None]; a += (np.exp(-((y - 84) / 16) ** 2))[..., None] * C(glowc) * .5; R = random.Random(seed)
    for _ in range(46): px(a, R.random() * W, R.random() * 58, C('b8c4ff'), R.uniform(.12, .5))
    return a
def ridge(a, base, amp, c, ph, f=.045, mist=None):
    for x in range(W):
        h = int(base + amp * math.sin(x * f + ph) + amp * .45 * math.sin(x * f * 2.7 + ph * 2) + amp * .2 * math.sin(x * f * 6.1 + ph)); a[max(h, 0):, x] = C(c)
        if mist: px(a, x, h, C(mist), .7)
        for y in range(max(h, 0), H): a[y, x] += C('3a3470') * max(0, (y - h) / 90)
def pine(a, x, y, h, c, edge):
    for k in range(h):
        w = int((k % 5) * .6 + k * .24)
        for i in range(-w, w + 1): px(a, x + i, y - h + k, C(edge) if i == -w and k % 5 > 1 else C(c))
# buildings: planks, tiles, paper windows and lanterns, set one by one, and kept dark enough that the fireworks stay the brightest thing
RUST, TEAL, BLUE, GOLD, STRAW = (('ff9a70', 'c04848', '7c2848', '341838'), ('88dcc8', '3c8890', '245078', '14203c'), ('a0b0f0', '5464b0', '343c84', '181c48'), ('ffd888', 'c88040', '84442c', '3c1c30'), ('d0a880', '80607c', '4c3c64', '221a40'))
def light(a, x, y, w, h, R, on=.8, bars=True):
    if R.random() < on:
        c = C(R.choice(['ffc050', 'ffa840', 'ffd070'])); rect(a, x, y, w, h, c); rect(a, x, y, w, 1, C('fff0b8')); glow(a, x + w / 2, y + h / 2, 3.6 + w * .4, C('ff9838'), .2)
        if bars and w > 2: [rect(a, x + i, y, 1, h, c * .62) for i in range(1, w, 2)]
    else: rect(a, x, y, w, h, C('241c44')); px(a, x, y, C('4c4478'))
def lantern(a, x, y, c='ff6848', big=0): rect(a, x, y - 1, 2 + big, 1, C('40203c')); rect(a, x, y, 2 + big, 3 + big, C(c)); rect(a, x, y + 1, 1 + big, 1 + big, C('fff0b0')); glow(a, x + 1, y + 1.5, 5 + 2 * big, C('ff8038'), .38)
def eaves(a, x, y, w, c, dim=1., h=4, up=1):                                                          # one curved tiled roof, its corners turned up
    hi, md, lo, dk = [C(q) * dim for q in c]
    for j in range(h):
        g = 3 - (h - 1 - j) * 1.3; x0, x1 = int(round(x - g)), int(round(x + w - 1 + g))
        for i in range(x0, x1 + 1): px(a, i, y - h + j, hi if j == 0 else (lo if (i + j * 2) % 3 == 0 else md) if i < x + w * .66 else (dk if (i + j * 2) % 3 == 0 else lo))
    for s, i in ((-1, x - 4), (1, x + w + 3)): px(a, i, y - 1 - up, hi if s < 0 else md); px(a, i - s, y - 1, hi if s < 0 else md); px(a, i, y - 2 - up, hi, .5)
    rect(a, x - 2, y, w + 4, 1, C('120c28'))
def wall(a, x, y, w, h, c, R, dim=1., post='6c2c44', on=.8):
    hi, lo = C(c) * dim, C(c) * dim * .58
    for i in range(w): a[max(0, y - h):y, max(0, min(W - 1, x + i))] = hi + (lo - hi) * (i / max(1, w - 1)) if 0 <= x + i < W else a[max(0, y - h):y, max(0, min(W - 1, x + i))]
    [rect(a, x + i, y - h, 1, h, C(post) * dim) for i in (0, w - 1)]; rect(a, x, y - 1, w, 1, C(post) * dim * .8); rect(a, x, y - h, w, 1, lo * .45); n = max(1, (w - 2) // 4); g = (w - n * 3) / (n + 1)
    for i in range(n): light(a, int(round(x + g + i * (3 + g))), y - h + 2, 3, max(2, h - 4), R, on)
def tower(a, x, y, w, floors, roof, R, dim=1., c='d8b0a0', h=6, on=.85):                              # stacked timber floors, each with a curved roof, paper lanterns at the corners
    for k in range(floors):
        ww = w - k * 2; xx = x + k; wall(a, xx, y, ww, h, c, R, dim, on=on); y -= h; eaves(a, xx, y, ww, roof, dim); k == 0 and [lantern(a, q, y + 1) for q in (xx - 3, xx + ww + 1)]; y -= 3
    for i in range(max(1, (w - 2 * floors + 3) // 2)): rect(a, x + floors - 1 + i, y - i - 1, w - 2 * floors + 2 - 2 * i, 1, C(roof[0 if i == 0 else 1]) * dim)
    m = x + w // 2; rect(a, m, y - 8, 1, 6, C('ffd070') * dim); px(a, m, y - 9, C('fff8d0')); px(a, m - 1, y - 5, C('c89048')); px(a, m + 1, y - 5, C('c89048'))
def cottage(a, x, y, w, R, roof=STRAW, dim=1., h=5, steep=8):                                           # a steep straw roof down to the ground nearly, smoke hole, warm paper doors
    wall(a, x, y, w, h, '9c7c8c', R, dim, '4c2c48', 1); hi, md, lo, dk = [C(q) * dim for q in roof]; n = steep; m = w / 2 + 3
    for j in range(n):
        g = m * (j + 2.4) / (n + 1.4); x0, x1 = int(round(x + w / 2 - g)), int(round(x + w / 2 + g))
        for i in range(x0, x1): u = (i - x0) / (x1 - x0); px(a, i, y - h - n + j, hi if j == 0 or i == x0 else (lo if (i * 3 + j) % 4 == 0 else md) if u < .6 else (dk if (i * 3 + j) % 4 == 0 else lo))
    rect(a, x + w / 2 - 3, y - h - n - 1, 6, 1, dk); [px(a, x + w / 2 - 2 + q, y - h - n - 2, hi) for q in (0, 4)]; rect(a, x - 2, y - h, w + 4, 1, C('120c28'))
def house(a, x, y, w, h, R, roof=BLUE, dim=.8, on=.75): wall(a, x, y, w, h, 'a08ca8', R, dim, '40285c', on); eaves(a, x, y - h, w, roof, dim, 3, 0)
def garland(a, x0, y0, x1, y1, sag, n, R):
    for i in range(int(x1 - x0) + 1): t = i / (x1 - x0); px(a, x0 + i, y0 + (y1 - y0) * t + sag * math.sin(t * math.pi), C('6c4870'))
    for k in range(n): t = (k + 1) / (n + 1); lantern(a, int(x0 + (x1 - x0) * t), int(y0 + (y1 - y0) * t + sag * math.sin(t * math.pi)) + 2, R.choice(['ff6848', 'ff9840', 'f05070']))
def bank(a, c='0c0a24', edge='2c2460'):
    for x in range(W): h = 81 + int(round(.8 * math.sin(x * .3))); a[h:, x] = C(c); px(a, x, h, C(edge))
def places():
    R = random.Random(3); a = sky('060824', '121a52', '3c4a86', '5a6cb0', 5); ridge(a, 40, 14, '26306e', .4, .04, '8890d0'); ridge(a, 54, 9, '1b2258', 2.6, .06, '4a58a4')          # the spring: snow light, pines, a waterfall
    for k in range(30): px(a, 91 + .8 * math.sin(k * .7), 46 + k, C('b8d4ff'), .8); px(a, 92 + .8 * math.sin(k * .7 + 1), 46 + k, C('7c98e0'), .8); px(a, 93, 48 + k, C('d8e8ff'), .35)
    glow(a, 92, 76, 9, C('8cb0ff'), .3); ridge(a, 70, 4, '141a44', 1.2, .09)
    for i in range(24): pine(a, i * 5.6 + R.uniform(-2, 2), 78 + R.random() * 3, R.randint(9, 19), R.choice(['0c1234', '10183e', '0e1538']), '2a3a78')
    cottage(a, 6, 82, 13, R, dim=.85); cottage(a, 27, 82, 16, R, steep=10); cottage(a, 105, 82, 15, R, steep=9); tower(a, 53, 82, 13, 3, TEAL, R, .95); lantern(a, 46, 77); rect(a, 47, 80, 1, 3, C('40203c')); lantern(a, 98, 77); rect(a, 99, 80, 1, 3, C('40203c'))
    bank(a); save(a, 'place0')
    a = sky('070a2a', '1c1a5a', '8a3f6e', 'c05a70', 9); ridge(a, 60, 6, '3a2468', 1.2, .05, '7a4a90'); ridge(a, 68, 4, '281a52', 3.1, .08)                      # the bridge town
    for x, w, h, c in ((-3, 11, 6, BLUE), (24, 11, 5, RUST), (37, 13, 7, BLUE), (52, 11, 6, TEAL), (64, 13, 8, BLUE), (79, 11, 6, RUST), (91, 10, 5, BLUE), (119, 12, 7, TEAL)): house(a, x, 82, w, h, R, c, .72)
    tower(a, 10, 82, 13, 3, RUST, R, 1); tower(a, 104, 82, 12, 4, GOLD, R, 1); garland(a, 25, 58, 101, 56, 5, 5, R)
    for x in range(30, 100):
        u = (x - 65) / 35; y = 66 + 13 * u * u; rect(a, x, y, 1, 3, C('b8384a')); px(a, x, y, C('ff7a6a')); px(a, x, y - 4, C('d84a52')); 
        if x % 6 == 0: rect(a, x, y - 5, 1, 5, C('e85a5a')); px(a, x, y - 6, C('ffd080'))
        if x in (42, 43, 64, 65, 87, 88): rect(a, x, y + 3, 1, 82 - y, C('6a2038'))
    [lantern(a, x, y, big=1) for x, y in ((29, 72), (97, 72))]; bank(a); save(a, 'place1')
    a = sky('0a0826', '2a1a5c', 'a84a5c', 'e07850', 14); ridge(a, 66, 4, '34205e', .3, .06, '6a3c80')                                                   # the castle city
    for y in range(66, 84):                                                                            # the castle: white floors, blue tiles, a stone foot, gold fish on the ridge
        w = 19 + ((y - 66) / 17) ** 1.6 * 6
        for x in range(int(86 - w), int(86 + w)): u = (x - 86) / w; v = (x + (y // 3) * 3) % 6; px(a, x, y, C('9084b8' if u < -.3 else '6c60a0' if u < .4 else '4c4080') * (.5 if y % 3 == 2 or v == 0 else 1))
    y = 66
    for k, (w, h) in enumerate(((32, 7), (26, 7), (20, 6), (14, 6))):
        x = 86 - w // 2; wall(a, x, y, w, h, 'd8cce8', R, .9, '7868a8', .85); y -= h; eaves(a, x, y, w, BLUE, 1.1)
        if k in (0, 2): [px(a, 86 + q, y - 5 + abs(q) - (k == 0) * 1 + r, C(('fff0f8', '6c7cc8')[r > 0])) for q in range(-5, 6) for r in range(3) if y - 5 + abs(q) + r < y]; light(a, 85, y - 3, 2, 2, R, 1, False)
        y -= 3
    [rect(a, 80 + i, y - i, 12 - 2 * i, 1, C(BLUE[min(1, i)]) * 1.1) for i in range(4)]; [(px(a, 86 + s * 5 - (s < 0), y - 2, C('ffd070')), px(a, 86 + s * 6 - (s < 0), y - 3, C('fff0a0')), px(a, 86 + s * 5 - (s < 0), y - 4, C('ffc050'))) for s in (-1, 1)]
    for x, w, h, c in ((-4, 11, 7, BLUE), (20, 11, 9, TEAL), (45, 12, 7, RUST), (113, 12, 8, RUST), (122, 11, 6, BLUE)): house(a, x, 82, w, h, R, c, .75)
    tower(a, 8, 82, 12, 3, RUST, R, 1); tower(a, 31, 82, 13, 4, GOLD, R, 1); house(a, 57, 82, 12, 5, R, BLUE, .75); house(a, 101, 82, 12, 5, R, TEAL, .75); garland(a, 45, 63, 62, 70, 3, 2, R)
    bank(a); save(a, 'place2')
    a = sky('050620', '101650', '2c5a8c', '4aa0b0', 21); x, y = grid(W, H)                                                                            # the sea: the gate, masts, a light
    a[70:] = grad([(70, '3a6c9c'), (84, '14264e')], y)[70:]
    for i in range(90): xx, yy = R.random() * W, 70 + R.random() * 12; rect(a, xx, yy, R.randint(2, 6), 1, C('8cd0e0') * R.uniform(.4, .9))
    for x0, h0 in ((8, 9), (19, 6), (112, 12)): [rect(a, x0 - k * 1.4, 71 - h0 + k, k * 2.8 + 2, 1, C('101a40')) for k in range(h0)]
    for x0 in (42, 79):                                                                                # the gate: round lacquered posts, a doubled beam, a sacred rope, a lit name board
        for y in range(38, 83):
            for i in range(6): u = i / 5; px(a, x0 + i, y, C(('ff9a78', 'e85850', 'c83c48', 'a82c44', '80203c', '5c1834')[i]) * (1 if y < 72 else .8)); 
        rect(a, x0 - 1, 77, 8, 6, C('2c1838')); rect(a, x0 - 1, 77, 8, 1, C('6c4c78')); rect(a, x0, 50, 6, 1, C('5c1834')); [px(a, x0 + q, 70 + q % 2, C('ffb890'), .4) for q in range(3)]
    for x in range(29, 99):
        u = (x - 63.5) / 34; y0 = 34 - 4 * u * u * abs(u) ** .5; [px(a, x, y0 + r, C(c)) for r, c in enumerate(('8c98e0' if x % 3 else '4c5498', '343c84', '1c1840', 'ff9a78', 'd84850', 'a02c44'))]
        if x in (29, 98): px(a, x, y0 - 1, C('a0b0f0'))
    rect(a, 36, 46, 55, 4, C('c03c48')); rect(a, 36, 46, 55, 1, C('ff9a78')); rect(a, 36, 49, 55, 1, C('701c3c')); rect(a, 60, 38, 7, 9, C('3c1838')); rect(a, 61, 39, 5, 7, C('ffc860')); rect(a, 61, 39, 5, 1, C('fff0b8')); [rect(a, 62, y, 3, 1, C('a04c28')) for y in (41, 43)]; glow(a, 63.5, 42, 8, C('ff9838'), .35)
    for x in range(48, 80): y = 52 + 2.6 * math.sin((x - 48) / 31 * math.pi); px(a, x, y, C('fff0c8') if x % 3 else C('b89068')); px(a, x, y + 1, C('b89068') if x % 3 else C('805c50'))
    for x in (54, 63, 72): [px(a, x + (j // 2) % 2, 55 + j, C('fffce8')) for j in range(5)]
    for x0 in (39, 87): lantern(a, x0, 52, big=1)
    for x0 in (14, 24, 105, 117): rect(a, x0, 60, 1, 20, C('0c1030')); [px(a, x0 + 1 + k, 62 + k * 1.6, C('0c1030')) for k in range(7)]; rect(a, x0 - 5, 79, 12, 3, C('0c1030')); px(a, x0, 59, C('ffd070')); glow(a, x0, 59, 4, C('ffb050'), .3)
    tower(a, 109, 73, 9, 3, TEAL, R, .8, h=5); bank(a, '0a1030', '3a6a90'); save(a, 'place3')
def curve(P, n=8):
    out = []
    for i in range(len(P) - 1):
        p0, p1, p2, p3 = P[max(i - 1, 0)], P[i], P[i + 1], P[min(i + 2, len(P) - 1)]
        for t in range(n): u = t / n; out.append(tuple(.5 * (2 * b + (c - a) * u + (2 * a - 5 * b + 4 * c - d) * u * u + (3 * b - a - 3 * c + d) * u ** 3) for a, b, c, d in zip(p0, p1, p2, p3)))
    return out + [P[-1]]
def logo():
    w, h = 116, 34; k = 4; im = Image.new('L', (w * k, h * k)); d = ImageDraw.Draw(im); L = lambda p, t=5.4: (d.line([(x * k, y * k) for x, y in p], fill=255, width=int(t * k), joint='curve'), [d.ellipse([(x - t / 2) * k, (y - t / 2) * k, (x + t / 2) * k, (y + t / 2) * k], fill=255) for x, y in p])
    arc = lambda cx, cy, rx, ry, a0, a1: [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / 16)), cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / 16))) for i in range(17)]
    x = 5; L([(x, 5), (x, 29)]); L([(x + 12, 5), (x + 12, 29)]); L([(x, 17), (x + 12, 16)]); x = 25; L([(x, 29), (x + 7, 5), (x + 14, 29)]); L([(x + 3, 22), (x + 11, 22)], 4); x = 47; L([(x, 29), (x, 5), (x + 12, 29), (x + 12, 5)]); x = 66; L([(x, 29), (x + 7, 5), (x + 14, 29)]); L([(x + 3, 22), (x + 11, 22)], 4)
    x = 88; L([(x, 5), (x, 29)]); L([(x, 5)] + arc(x + 5, 10.6, 6, 5.6, -90, 90) + [(x, 16.4)]); L([(x, 16.4)] + arc(x + 5.6, 22.6, 6.6, 6.3, -90, 90) + [(x, 29)]); x = 110; L([(x, 5), (x, 29)])
    m = np.array(im.resize((w, h), Image.BOX)) > 120; X, Y = grid(w, h); a = grad([(4, 'fff8d0'), (13, 'ffd060'), (20, 'ff8a50'), (30, 'ff3c70')], Y); R = random.Random(2); p = np.pad(m, 1); a[m & (~p[:-2, 1:-1] | ~p[1:-1, :-2])] = C('ffffff'); a[m & (~p[2:, 1:-1])] = C('a01c58')
    for _ in range(70): i, j = R.randrange(w), R.randrange(h); a[j, i] = np.where(m[j, i], C('ffffff'), a[j, i])
    o = np.zeros_like(m)
    for i in (-1, 0, 1):
        for j in (-1, 0, 1, 2): o |= np.roll(np.roll(m, i, 1), j, 0)
    a[o & ~m] = C('1a0c34'); save(a, 'logo', (o | m).astype(float), dither=False)
if __name__ == '__main__': places(); logo()                                                          # cards.py paints the cards, spirits.py the spirits, things.py the rest
