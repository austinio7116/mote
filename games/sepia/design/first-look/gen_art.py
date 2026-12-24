#!/usr/bin/env python3
"""Sepia's pictures: the grounds, the creatures (from above, all facing up; the game turns them), the title.
Greys in cuttle.png and big.png are shade only: the game paints them with whatever the cuttlefish is wearing."""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
HERE = os.path.dirname(os.path.abspath(__file__)); R = random.Random(7); rng = np.random.default_rng(7)
def save(im, n): im.save(os.path.join(HERE, n + '.png')); print(n, im.size)
def wrapnoise(n, f, seed=0):                      # smooth noise that tiles
    g = np.random.default_rng(seed).random((f, f)); y, x = np.mgrid[0:n, 0:n] * f / n; xi, yi = x.astype(int), y.astype(int); u, v = x - xi, y - yi; u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    a, b, c, d = g[yi % f, xi % f], g[yi % f, (xi + 1) % f], g[(yi + 1) % f, xi % f], g[(yi + 1) % f, (xi + 1) % f]; return (a * (1 - u) + b * u) * (1 - v) + (c * (1 - u) + d * u) * v
def ramp(v, cols):
    v = np.clip(v, 0, .9999) * (len(cols) - 1); i = v.astype(int); f = (v - i)[..., None]; c = np.array(cols, float); return c[i] * (1 - f) + c[np.minimum(i + 1, len(cols) - 1)] * f
def quant(a, cols):                               # a small flat palette, so it reads as pixel art
    c = np.array(cols, float); return c[((a[..., None, :] - c) ** 2).sum(-1).argmin(-1)]
N = 56
def disc(a, cx, cy, r, fn):
    for y in range(int(cy - r - 1), int(cy + r + 2)):
        for x in range(int(cx - r - 1), int(cx + r + 2)):
            d = math.hypot(x - cx, y - cy)
            if d <= r: c = fn(d / r, (x - cx) / r, (y - cy) / r); 
            else: continue
            if c is not None: a[y % N, x % N] = c
def grounds():
    y, x = np.mgrid[0:N, 0:N]; out = []
    # sand: low ripples lit from the top left, a few grains and shell bits
    w = np.sin((y * 2 + 5 * np.sin(x * 2 * math.pi / N * 2) + 3 * np.sin(x * 2 * math.pi / N * 3 + 1)) * 2 * math.pi / N * 3.0) * .5 + .5
    a = quant(ramp(w * .55 + wrapnoise(N, 14, 1) * .45, [(206, 164, 104), (228, 190, 126), (242, 212, 152), (252, 232, 184)]), [(212, 172, 112), (230, 194, 132), (241, 211, 151), (250, 228, 178)])
    for _ in range(26): a[R.randrange(N), R.randrange(N)] = R.choice([(255, 246, 216), (190, 146, 92), (224, 150, 120)])
    out.append(a)
    # weed: overlapping blades, dark at the root and light at the tip
    a = np.zeros((N, N, 3)) + (22, 84, 70)
    for k in range(330):
        bx, by, l, s = R.uniform(0, N), k * N / 330 + R.uniform(-2, 2), R.uniform(6, 11), R.uniform(-.35, .35); t = R.choice([0, 0, 1])
        for i in range(int(l)): u = i / l; px, py = int(bx + s * i + math.sin(i * .6 + k) * .5) % N, int(by - i + 8) % N; a[py, px] = [(26, 104, 78), (40, 134, 86), (72, 168, 92), (134, 206, 104)][min(3, int(u * 4))] if not t else [(24, 96, 84), (30, 122, 96), (52, 152, 110), (92, 188, 128)][min(3, int(u * 4))]
    out.append(a)
    # coral: round heads with a pale rim and dark mouths
    a = np.zeros((N, N, 3)) + (150, 38, 74); pts = []
    for _ in range(4000):
        p = (R.uniform(0, N), R.uniform(0, N), R.choice([3.2, 3.8, 4.6]))
        if all(math.hypot(min(abs(p[0] - q[0]), N - abs(p[0] - q[0])), min(abs(p[1] - q[1]), N - abs(p[1] - q[1]))) > (p[2] + q[2]) * .84 for q in pts): pts.append(p)
    for cx, cy, r in pts:
        hue = R.choice([((255, 150, 140), (240, 100, 108), (206, 64, 92)), ((255, 176, 140), (246, 122, 104), (214, 74, 84)), ((255, 146, 176), (236, 92, 134), (196, 56, 104))])
        disc(a, cx, cy, r, lambda d, u, v: hue[2] if d > .86 and v + u > .1 else hue[0] if (u + v < -.45 and d < .9) else hue[1])
        for k in range(5): an = k * 2 * math.pi / 5 + cx; a[int(cy + math.sin(an) * r * .5) % N, int(cx + math.cos(an) * r * .5) % N] = hue[2]
        a[int(cy) % N, int(cx) % N] = (150, 40, 76)
    out.append(a)
    # slate: flat blue-violet cobbles
    a = np.zeros((N, N, 3)) + (52, 54, 92); S = []
    for _ in range(6000):
        c = (R.uniform(0, N), R.uniform(0, N), R.random())
        if all(math.hypot(min(abs(c[0] - q[0]), N - abs(c[0] - q[0])), min(abs(c[1] - q[1]), N - abs(c[1] - q[1])) * 1.25) > 6.6 for q in S): S.append(c)
    for py in range(N):
        for px in range(N):
            ds = sorted((math.hypot(min(abs(px - q[0]), N - abs(px - q[0])) * 1.0, min(abs(py - q[1]), N - abs(py - q[1])) * 1.25), i) for i, q in enumerate(S)); e = ds[1][0] - ds[0][0]; q = S[ds[0][1]]
            if e > 1.0: base = [(104, 112, 160), (120, 126, 176), (92, 104, 150)][int(q[2] * 3)]; k = 26 if (px - q[0]) % N > N / 2 and (py - q[1]) % N > N / 2 and e < 3.4 else -14 if (px - q[0]) % N < N / 2 and (py - q[1]) % N < N / 2 and e < 2.6 else 0; a[py, px] = [min(255, c + k) for c in base]
    out.append(a)
    # reef rock: the tops of the walls, dark, with small growths
    n = wrapnoise(N, 7, 3) * .5 + wrapnoise(N, 14, 4) * .35 + wrapnoise(N, 28, 5) * .15
    a = quant(ramp(n, [(26, 26, 58), (40, 38, 78), (56, 50, 98), (78, 66, 120)]), [(30, 30, 64), (42, 40, 80), (56, 52, 98), (74, 64, 116)])
    out.append(a)
    im = np.concatenate(out, 1).clip(0, 255).astype(np.uint8); save(Image.fromarray(im, 'RGB'), 'grounds')
    # light through the surface: thin bright webs that tile
    P = 64; pts = [(R.uniform(0, P), R.uniform(0, P)) for _ in range(22)]; g = np.zeros((P, P))
    for py in range(P):
        for px in range(P): ds = sorted(math.hypot(min(abs(px - q[0]), P - abs(px - q[0])), min(abs(py - q[1]), P - abs(py - q[1]))) for q in pts); g[py, px] = max(0, 1 - (ds[1] - ds[0]) / 4.6) ** 1.6
    g = (g * 255).astype(np.uint8); save(Image.fromarray(np.stack([g] * 3, -1), 'RGB'), 'caustic')
K = 8
class Pad:                                        # draw large, shrink to hard-edged pixels
    def __init__(s, w, h): s.w, s.h = w, h; s.im = Image.new('RGBA', (w * K, h * K), (0, 0, 0, 0)); s.d = ImageDraw.Draw(s.im)
    def ell(s, cx, cy, rx, ry, c): s.d.ellipse([(cx - rx) * K, (cy - ry) * K, (cx + rx) * K, (cy + ry) * K], fill=c)
    def poly(s, p, c): s.d.polygon([(x * K, y * K) for x, y in p], fill=c)
    def line(s, p, w, c): s.d.line([(x * K, y * K) for x, y in p], fill=c, width=int(w * K), joint='curve')
    def out(s, edge=None):
        a = np.array(s.im).reshape(s.h, K, s.w, K, 4).astype(float); al = a[..., 3].mean((1, 3)); wsum = a[..., 3].sum((1, 3)) + 1e-6; rgb = (a[..., :3] * a[..., 3:]).sum((1, 3)) / wsum[..., None]; m = al > 120; o = np.zeros((s.h, s.w, 4), np.uint8); o[..., :3] = rgb.clip(0, 255); o[..., 3] = m * 255
        if edge is not None:
            q = np.pad(m, 1); near = (q[:-2, 1:-1] | q[2:, 1:-1] | q[1:-1, :-2] | q[1:-1, 2:]) & ~m; o[near] = (*edge, 255)
        return Image.fromarray(o, 'RGBA')
def g(v): return (v, v, v, 255)
def strip(fr, n): w, h = fr[0].size; im = Image.new('RGBA', (w * len(fr), h), (0, 0, 0, 0)); [im.paste(f, (i * w, 0)) for i, f in enumerate(fr)]; save(im, n)
INK = (22, 24, 52)
def cuttle():
    fr = []
    for f in range(4):
        p = Pad(20, 20); t = f * math.pi / 2; L, Rr = [], []
        for i in range(25):                                                       # the frill, rippling from front to back
            u = i / 24; y = 7.4 + u * 9.4; r = 4.9 * math.sin(math.pi * (.16 + .80 * u)) ** .7 + 1.25 + .75 * math.sin(u * 15 - t); L.append((10 - r, y)); Rr.append((10 + r, y))
        p.poly(L + Rr[::-1], g(222)); p.ell(10, 12.2, 4.5, 5.6, g(150)); p.ell(9.6, 11.8, 3.7, 4.8, g(176)); p.ell(9.0, 10.8, 2.2, 3.0, g(202))
        for s in (-1, 1):
            for k, (dx, ln) in enumerate(((.75, 5.6), (2.2, 5.0), (3.7, 3.6))): sw = .5 * math.sin(t + k * 1.3 + s); p.line([(10 + s * dx, 7.2), (10 + s * (dx + .4) + sw * .4, 4.8), (10 + s * (dx + .2) + sw, 7.2 - ln)], 1.3, g(214 if k != 1 else 150))
        p.ell(10, 7.6, 3.6, 2.5, g(176))
        for s in (-1, 1): p.ell(10 + s * 3.5, 7.6, 1.55, 1.5, (252, 246, 226, 255)); p.ell(10 + s * 3.75, 7.5, .9, .85, (24, 20, 40, 255))
        fr.append(p.out(None))
    strip(fr, 'cuttle')
def fish():
    fr = []                                                                       # the moray: a head out of its hole
    for f in range(4):
        p = Pad(20, 20); s = .5 * math.sin(f * math.pi / 2); p.ell(10, 12.6, 6.6, 6.0, (70, 62, 104, 255)); p.ell(10, 12.8, 5.4, 4.9, (18, 16, 40, 255)); j = .5 if f == 1 else 0
        p.poly([(6.7, 14.6), (13.3, 14.6), (13.2 + s, 8.4), (12.4 + s, 4.4), (10.9 + s + j, 1.6), (9.1 + s - j, 1.6), (7.6 + s, 4.4), (6.8 + s, 8.4)], (214, 170, 44, 255)); p.poly([(8.3, 14.6), (11.7, 14.6), (11.4 + s, 8), (10.6 + s, 3.2), (9.4 + s, 3.2), (8.6 + s, 8)], (246, 214, 92, 255))
        for bx, by in ((8, 12), (12, 11), (9, 9.4), (11.6, 7.9), (8.4, 6.6)): p.ell(bx + s * (14 - by) / 8, by, .62, .62, (130, 74, 34, 255))
        for q in (-1, 1): p.ell(10 + s + q * 2.0, 5.2, 1.05, 1.05, (255, 255, 255, 255)); p.ell(10 + s + q * 2.1, 4.9, .6, .6, (200, 20, 40, 255))
        p.line([(10 + s, 1.4), (10 + s, 3.4)], .7, (120, 40, 40, 255)); fr.append(p.out(INK))
    strip(fr, 'eel'); fr = []
    for f in range(4):                                                            # the barracuda: long, silver, striped
        p = Pad(20, 24); a = math.sin(f * math.pi / 2); cx = lambda y: 10 + a * max(0, y - 11) ** 1.5 * .055
        b = [(1.0, .5), (3, 1.5), (6, 2.4), (10, 3.0), (14, 2.5), (18, 1.3), (20, .8)]; p.poly([(cx(y) - r, y) for y, r in b] + [(cx(y) + r, y) for y, r in b[::-1]], (110, 142, 178, 255)); p.poly([(cx(y) - r * .45, y) for y, r in b] + [(cx(y) + r * .45, y) for y, r in b[::-1]], (188, 214, 232, 255))
        for y in (8, 10.4, 12.8, 15.2): p.line([(cx(y) - 2.3, y + .6), (cx(y), y), (cx(y) + 2.3, y + .6)], .75, (58, 80, 128, 255))
        e = cx(20); p.poly([(e, 18.6), (e - 3.6 + a, 23), (e + a, 21.2), (e + 3.6 + a, 23)], (74, 98, 150, 255))
        for q in (-1, 1): p.poly([(10 + q * 2.6, 9), (10 + q * 5.0, 11.6), (10 + q * 2.6, 11.4)], (84, 110, 160, 255)); p.ell(10 + q * 1.75, 5.2, .95, .95, (255, 236, 120, 255)); p.ell(10 + q * 1.9, 5.0, .5, .5, (30, 10, 30, 255))
        fr.append(p.out(INK))
    strip(fr, 'pike'); fr = []
    for f in range(4):                                                            # the parrotfish: fat and gaudy, with a beak
        p = Pad(20, 20); a = math.sin(f * math.pi / 2); cx = lambda y: 10 + a * max(0, y - 10) * .14
        for q in (-1, 1): p.poly([(10 + q * 3.6, 8), (10 + q * (7.4 + .5 * a * q), 11.4), (10 + q * 3.4, 11.8)], (255, 196, 70, 255))
        p.poly([(cx(16), 14.4), (cx(18) - 3.4 + a, 19), (cx(18) + a, 17.8), (cx(18) + 3.4 + a, 19)], (255, 120, 160, 255)); p.ell(cx(12), 12, 3.5, 4.8, (40, 176, 186, 255)); p.ell(10, 8.2, 4.4, 5.2, (52, 200, 196, 255)); p.ell(9.4, 7.6, 2.8, 3.9, (120, 232, 206, 255))
        for y in (9.2, 11.6, 13.8): p.line([(cx(y) - 3.2, y + .8), (cx(y), y), (cx(y) + 3.2, y + .8)], .8, (255, 112, 160, 255))
        p.ell(10, 3.3, 1.7, 1.5, (255, 240, 206, 255)); p.line([(10, 1.8), (10, 4)], .5, (200, 140, 120, 255))
        for q in (-1, 1): p.ell(10 + q * 2.9, 5.9, 1.1, 1.1, (255, 255, 255, 255)); p.ell(10 + q * 3.1, 5.8, .6, .6, (24, 20, 50, 255))
        fr.append(p.out(INK))
    strip(fr, 'parrot'); fr = []
    for f in range(4):                                                            # the lanternfish that never stops turning
        p = Pad(20, 20); a = math.sin(f * math.pi / 2)
        for q in (-1, 1): p.poly([(10 + q * 4.6, 10), (10 + q * 8.2, 12.6 + a * q), (10 + q * 4.4, 13.8)], (132, 62, 120, 255))
        p.poly([(10, 15), (7 + a, 19.4), (13 + a, 19.4)], (132, 62, 120, 255)); p.ell(10, 11.6, 5.7, 5.4, (84, 40, 98, 255)); p.ell(9.3, 10.9, 3.9, 3.7, (124, 60, 128, 255)); p.poly([(5.6, 8.6), (14.4, 8.6), (12.9, 6.4), (7.1, 6.4)], (30, 14, 44, 255))
        for k in range(5): x = 6.6 + k * 1.7; p.poly([(x - .55, 6.4), (x + .55, 6.4), (x, 8.0)], (255, 250, 230, 255))
        for q in (-1, 1): p.ell(10 + q * 3.1, 10.2, 1.05, 1.05, (190, 255, 236, 255)); p.ell(10 + q * 3.1, 9.9, .55, .55, (20, 40, 60, 255))
        p.line([(10, 9.6), (10 + a * .5, 5.4), (10 + a * .8, 2.8)], .7, (190, 130, 160, 255)); p.ell(10 + a * .8, 2.2, 1.6, 1.6, (255, 244, 150, 255)); p.ell(10 + a * .8, 2.0, .8, .8, (255, 255, 240, 255)); fr.append(p.out(INK))
    strip(fr, 'lantern')
def things():
    p = Pad(18, 18); p.ell(9, 9.4, 7.0, 6.8, (74, 72, 110, 255)); p.ell(8.6, 8.8, 6.3, 6.0, (122, 120, 160, 255)); p.ell(7.6, 7.4, 4.2, 3.7, (160, 160, 196, 255)); p.ell(6.6, 6.2, 1.9, 1.5, (204, 206, 230, 255))
    for x, y, r in ((12, 12, 1.6), (13.4, 9.6, 1.0), (5.0, 12.4, 1.3)): p.ell(x, y, r, r * .8, (70, 134, 116, 255)); p.ell(x - .3, y - .3, r * .5, r * .4, (120, 184, 140, 255))
    p.line([(9, 9), (11, 10.5), (10.6, 12.6)], .6, (74, 72, 110, 255)); save(p.out(INK), 'stone'); fr = []
    for f in range(4):                                                            # a pearl in its shell
        p = Pad(14, 14); 
        for k in range(5): an = math.pi * (1.08 + k * .21); p.poly([(7, 11), (7 + math.cos(an - .13) * 6.4, 10.4 + math.sin(an - .13) * 7.4), (7 + math.cos(an + .13) * 6.4, 10.4 + math.sin(an + .13) * 7.4)], (236 - k % 2 * 24, 170 - k % 2 * 26, 200 - k % 2 * 14, 255))
        p.ell(7, 11, 5.6, 2.1, (198, 120, 168, 255)); p.ell(7, 10.6, 4.4, 1.3, (250, 212, 222, 255)); p.ell(7, 8.4, 2.7, 2.7, (226, 232, 250, 255)); p.ell(6.4, 7.7, 1.4, 1.4, (255, 255, 255, 255)); im = p.out(INK)
        if f: x, y = ((3, 3), (10, 4), (7, 2))[f - 1]; [im.putpixel((x + a, y + b), (255, 255, 236, 255)) for a, b in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1))]
        fr.append(im)
    strip(fr, 'pearl'); fr = []
    for f in range(2):                                                            # the den: a warm hollow in the rock
        p = Pad(18, 18); p.ell(9, 9, 8.2, 8.0, (96, 84, 134, 255)); p.ell(8.6, 8.6, 7.2, 7.0, (130, 116, 166, 255)); p.ell(9, 9.6, 5.8, 5.6, (52, 30, 62, 255)); p.ell(9, 10.4, 4.4, 4.0, (170, 78, 70, 255)); p.ell(9, 11.0, 2.9 + .4 * f, 2.6 + .4 * f, (255, 180, 88, 255)); p.ell(9, 11.4, 1.5, 1.3, (255, 240, 180, 255))
        for x, y in ((3, 4), (15, 5), (2.6, 13), (15, 14)): p.ell(x, y, 1.2, 1.2, (232, 110, 140, 255))
        fr.append(p.out(INK))
    strip(fr, 'den')
def big():                                        # the title's cuttlefish, from the side: greys take on a pattern
    p = Pad(92, 56); pts = lambda f, n=60: [f(i / n) for i in range(n + 1)]
    for k, (y0, ln, dy, w) in enumerate(((33, 25, 9, 3.4), (35, 27, 14, 3.0), (31, 26, 3, 3.6), (37, 22, 17, 2.6), (29, 22, -3, 3.0))):
        q = pts(lambda u: (28 - ln * u, y0 + dy * u ** 1.3 + 2.2 * math.sin(u * 5 + k * 1.7)), 24)
        for i, (x, y) in enumerate(q): r = w * (1 - .78 * i / 24); p.ell(x, y, r, r, g([150, 166, 184, 140, 172][k]))
        for i in range(4, 22, 4): x, y = q[i]; p.ell(x, y + .8, .7, .6, g(226))
    top = pts(lambda u: (24 + 64 * u, 29 - 17 * math.sin(math.pi * u ** .72) ** .8 + 3 * u)); bot = pts(lambda u: (24 + 64 * u, 33 + 13.5 * math.sin(math.pi * u ** .8) ** .85 - 1 * u)); p.poly(top + bot[::-1], g(168))
    p.poly(pts(lambda u: (28 + 57 * u, 28 - 15 * math.sin(math.pi * u ** .72) ** .8 + 3 * u)) + pts(lambda u: (28 + 57 * u, 28 - 4 * math.sin(math.pi * u) + 2 * u))[::-1], g(206)); p.poly(pts(lambda u: (30 + 54 * u, 36 + 9.6 * math.sin(math.pi * u ** .8) ** .85)) + pts(lambda u: (30 + 54 * u, 37 + 4 * math.sin(math.pi * u)))[::-1], g(132))
    fin = pts(lambda u: (34 + 55 * u, 33 + 2.0 * math.sin(math.pi * u) + 1.2 * math.sin(u * 26))); p.poly(fin + pts(lambda u: (34 + 55 * u, 37.5 + 4.2 * math.sin(math.pi * u) + 1.8 * math.sin(u * 26 + 1)))[::-1], g(236)); p.line(fin, .8, g(120))
    p.ell(29, 30, 9.5, 9.2, g(178)); p.ell(27.6, 27.4, 6.2, 5.0, g(204)); p.ell(28, 29.6, 5.0, 4.7, (250, 242, 214, 255)); p.ell(28, 29.8, 4.2, 3.9, (230, 170, 74, 255))
    p.line([(24.8, 28.6), (26.4, 31.2), (28, 29.6), (29.6, 31.2), (31.2, 28.6)], 1.7, (22, 16, 36, 255)); p.ell(26.4, 27.6, .9, .9, (255, 255, 255, 255)); save(p.out(INK), 'big')
def logo():                                       # five letters; the game dresses each one in a different ground
    p = Pad(112, 34); W = 6.6
    def arc(cx, cy, rx, ry, a0, a1, n=20): return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
    S = [arc(14, 11.2, 6.4, 5.6, -30, -270) + arc(14, 22.6, 6.8, 5.9, -90, 150)]; E = [[(33, 6), (33, 28)], [(33, 6.6), (45, 5.2)], [(33, 16.8), (43, 16.4)], [(33, 27.4), (45.6, 28.4)]]
    P = [[(56, 6), (56, 29)], [(56, 6.4)] + arc(61.5, 12.4, 7.4, 6.2, -90, 90) + [(56, 18.6)]]; I = [[(80, 6), (80, 28.6)]]; A = [[(90, 28.6), (97.6, 5.6), (105.4, 28.6)], [(93.4, 21), (102.4, 21)]]
    for shade, dy, w in ((112, 1.6, W), (236, 0, W), (206, .8, W * .55)):
        for L in (S, E, P, I, A):
            for st in L:
                q = [(x, y + dy) for x, y in st]; p.line(q, w, g(shade)); [p.ell(x, y, w / 2, w / 2, g(shade)) for x, y in q]
    save(p.out(INK), 'logo')
def icon():                                       # half in the weed, half on the coral: only the coral half shows
    G = np.array(Image.open(os.path.join(HERE, 'grounds.png'))).astype(int); im = np.zeros((60, 60, 3), int); w = lambda t, x, y: G[y % 56, t * 56 + x % 56]
    for y in range(60):
        for x in range(60): im[y, x] = w(1 if x < 30 + 2.5 * math.sin(y * .45) else 0, x, y)
    c = np.array(Image.open(os.path.join(HERE, 'cuttle.png')).crop((0, 0, 20, 20)).resize((60, 60), 0)); m = c[..., 3] > 0; sh = np.zeros_like(m); sh[4:, 3:] = m[:-4, :-3]; im[sh & ~m] = im[sh & ~m] * 6 // 10
    for y in range(60):
        for x in range(60):
            if not m[y, x]: continue
            r, g_, b = c[y, x, :3].astype(int); edge = any(not (0 <= y + j < 60 and 0 <= x + i < 60) or not m[y + j, x + i] for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            im[y, x] = (r, g_, b) if abs(r - g_) > 3 or abs(g_ - b) > 3 else w(1, x, y) * (150 + (r - 176)) // 150; im[y, x] = im[y, x] if not edge else (im[y, x] * 2 + 255 * 1) // 3 if x < 30 else im[y, x] // 4
    Image.fromarray(im.clip(0, 255).astype(np.uint8), 'RGB').save(os.path.join(HERE, '..', 'icon.png'))
def chapter_two():                                # the second chapter: its grounds and the things in it
    R = random.Random(21); y, x = np.mgrid[0:N, 0:N]
    w = np.sin((x + y * 2 + 4 * np.sin(x * 2 * math.pi / N * 2 + 1)) * 2 * math.pi / N * 3) * .5 + .5                  # pale sand: nearly white, waiting for a colour
    a = quant(ramp(w * .5 + wrapnoise(N, 14, 11) * .5, [(204, 200, 226), (226, 222, 240), (242, 238, 248), (255, 254, 255)]), [(206, 202, 228), (226, 222, 241), (241, 238, 248), (254, 253, 255)])
    for _ in range(22): a[R.randrange(N), R.randrange(N)] = R.choice([(255, 226, 240), (186, 180, 216), (206, 240, 246)])
    save(Image.fromarray(a.clip(0, 255).astype(np.uint8), 'RGB'), 'pale'); fr = []
    for f in range(6):                                                                                                  # the garden: a bud filling for three turns, then a flower tiring for three
        p = Pad(14, 14); c = 7
        if f < 3:
            r = 2.3 + f * .75; p.ell(c, c + 1.2, r + 1.1, r + 1.0, (18, 74, 66, 255)); p.ell(c, c, r + .5, r + 1.0, (64, 172, 104, 255)); p.ell(c - .5, c - .6, r - .5, r - .1, (150, 226, 124, 255))
            p.poly([(c - .5 - f * .55, c - r - .6), (c + .5 + f * .55, c - r - .6), (c + .3, c + .2 + f * .7), (c - .3, c + .2 + f * .7)], (255, 128, 170, 255))
        else:
            q = f - 3; L = 5.9 - q * .7
            for k in range(8): an = k * math.pi / 4 + .39; p.ell(c + math.cos(an) * L * .62, c + math.sin(an) * L * .62, 2.1 - q * .2, 2.1 - q * .2, (255, 236, 244, 255) if k & 1 else (255, 168, 200, 255))
            p.ell(c, c, 2.7 - q * .2, 2.7 - q * .2, (214, 70, 120, 255)); p.ell(c - .3, c - .3, 1.6 - q * .1, 1.6 - q * .1, (255, 226, 110, 255))
        fr.append(p.out(INK))
    strip(fr, 'bud'); fr = []
    for f in range(2):                                                                                                  # an ink sac, held down by two threads of weed
        p = Pad(14, 14); q = .35 * f; p.ell(7, 11.6, 4.6, 1.6, (30, 26, 60, 255)); p.ell(7, 7.4 - q, 5.0 + q * .5, 5.0, (44, 36, 92, 255)); p.ell(6.6, 6.9 - q, 4.0, 4.0, (74, 58, 140, 255)); p.ell(7.4, 8.4 - q, 2.6, 2.3, (28, 20, 60, 255)); p.ell(5.1, 5.0 - q, 1.3, 1.0, (214, 206, 255, 255)); p.line([(3.2, 12.6), (4.4, 9.8)], .8, (70, 168, 110, 255)); p.line([(10.8, 12.6), (9.6, 9.8)], .8, (70, 168, 110, 255)); fr.append(p.out((236, 226, 255)))
    strip(fr, 'sac'); fr = []
    for side in (0, 1):                                                                                                 # a mirror shell: a slab of mother-of-pearl standing across the corner
        p = Pad(18, 18); m = lambda q: [(18 - u, v) if side else (u, v) for u, v in q]
        p.ell(9, 10.4, 6.9, 5.9, (58, 50, 92, 255)); p.ell(9, 9.8, 6.0, 5.0, (92, 82, 134, 255))
        p.poly(m([(1.6, 13.6), (13.6, 1.6), (16.4, 4.4), (4.4, 16.4)]), (120, 92, 150, 255)); p.poly(m([(2.6, 13.4), (13.4, 2.6), (15.4, 4.6), (4.6, 15.4)]), (236, 214, 244, 255))
        p.poly(m([(4.4, 11.6), (7.4, 8.6), (9.4, 10.6), (6.4, 13.6)]), (160, 240, 236, 255)); p.poly(m([(8.4, 7.6), (10.6, 5.4), (12.6, 7.4), (10.4, 9.6)]), (255, 190, 226, 255)); p.line(m([(3.6, 13.0), (13.0, 3.6)]), .9, (255, 255, 255, 255)); fr.append(p.out(INK))
    strip(fr, 'mirror'); fr = []
    for f in range(4):                                                                                                  # the mimic: an octopus, round head first, arms streaming behind, striped so nobody mistakes it for a hunter
        p = Pad(20, 20); t = f * math.pi / 2
        for k in range(6):
            u = (k - 2.5) / 2.5; bx = 10 + u * 3.6; q = [(bx + u * 3.0 * v + .9 * math.sin(v * 4.2 - t + k), 10.5 + v * (8.4 - 1.6 * abs(u))) for v in [i / 10 for i in range(11)]]
            for i, (ax, ay) in enumerate(q): r = 1.35 - .07 * i; p.ell(ax, ay, r, r, (255, 244, 224, 255) if i % 4 in (2, 3) else (232, 112, 52, 255))
        p.ell(10, 7.6, 5.0, 5.9, (206, 82, 40, 255)); p.ell(9.5, 7.0, 4.1, 5.0, (250, 146, 70, 255)); p.ell(8.8, 5.4, 2.0, 2.4, (255, 196, 120, 255))
        for sy in (4.2, 7.0): p.line([(6.2, sy + .9), (10, sy), (13.8, sy + .9)], .9, (255, 244, 224, 255))
        for q in (-1, 1): p.ell(10 + q * 3.4, 10.2, 1.5, 1.4, (255, 252, 236, 255)); p.ell(10 + q * 3.5, 10.0, .75, .8, (30, 22, 50, 255))
        fr.append(p.out(INK))
    strip(fr, 'mimic')
if __name__ == '__main__': grounds(); cuttle(); fish(); things(); big(); logo(); icon(); chapter_two()
