#!/usr/bin/env python3
"""Hanabi's eighty card paintings, each painted once and brought down to two sizes: 36 x 32 (bigcards.png) and 22 x 20 (cards.png).
Everything is placed on a 36 x 32 picture. Solid things go on one layer, light on another, and the water mirrors both.
python3 assets/cards.py, then `mote bake`."""
import math, os, random, sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter as gf
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import spirits as sp
from spirits import ramp, C, path, PI, scales
from brush import Brush, B, FIRE, BLUEFIRE
cos, sin = math.cos, math.sin
HERE = os.path.dirname(os.path.abspath(__file__))
SKY = dict(n=('060824', '141650', '3c2c78', '9a4a7c'), r=('10061c', '34103c', '7c2448', 'd86048'), g=('0a0820', '2c1a40', '7a3c3c', 'e89048'), b=('040a24', '0c2454', '1c5488', '58a8b8'), v=('0a0820', '241c50', '4c4080', '8c78a8'), w=('0c0a1c', '2a1830', '5c2c38', 'a85838'))
GOLD = ('7a2c08', 'f08018', 'ffc040', 'ffec90'); RED = ('6c0c28', 'f01c48', 'ff5058', 'ffb898'); BLUE = ('0c2c8c', '1c78f0', '48c0ff', 'b8f4ff'); VIO = ('3c1890', '9c60ff', 'dcb0ff', 'ffffff'); WHITE = ('404880', 'b0b8ff', 'f0f4ff', 'ffffff')
class Pic(Brush):
    """x, y and every size are in 36ths of the card's width, whatever size it is painted at"""
    def __init__(s, w, h, sky='n', hz=25, seed=1, town=True, stars=9):
        s.w, s.h = w, h; s.k = w / 36; s.q = h / 32; s.t = 1 if w > 30 else 1.3; sp.W, sp.H = w, h; s.I = sp.Ink(); s.E = sp.Ink(); s.hz = hz and round(hz * s.q); s.R = random.Random(seed); s.late = []
        Y, X = np.mgrid[0:h, 0:w]; s.X, s.Y = (X + .5) / s.k, (Y + .5) / s.q; s.bg = ramp(*SKY[sky])((s.Y / (hz or 34)).clip(0, 1) ** 1.5 * .84)
        for _ in range(int(stars * s.k * 1.2)): s.bg[int(s.R.random() * h * .6), int(s.R.random() * w)] += s.R.choice((60, 100, 150))
        if hz and town:
            x = 0
            while x < w:
                b = s.R.randint(2, 4); t = s.R.choice((1, 2, 2, 3)) if s.t == 1 else s.R.choice((1, 1, 2)); s.bg[s.hz - t:s.hz, x:x + b] = C('1c1030')
                if s.R.random() < .75 and x + 1 < w: s.bg[s.hz - 1 - (t > 2), x + 1] = C(s.R.choice(('ffc860', 'ffa040', 'ffe8a0')))
                x += b
    u = 1
    def zoom(s): return s.k, s.q, s.k * s.t ** .5
    def raw(s, P, w, col, edge=None, **k): s.I.stroke(s.P(P), lambda t: w(t) * s.k * s.t, col, edge, **k)
    def P(s, P): return [(x * s.k, y * s.q) for x, y in P]
    def st(s, P, w, col, edge=None, **k): f = w if callable(w) else (lambda t: w[0] + (w[1] - w[0]) * t) if isinstance(w, tuple) else lambda t: w; s.I.stroke(s.P(P), lambda t: f(t) * s.k * s.t, ramp(*col), edge and ramp(*edge), **k)
    def li(s, P, w, col): f = w if callable(w) else (lambda t: w[0] + (w[1] - w[0]) * t) if isinstance(w, tuple) else lambda t: w; s.E.stroke(s.P(P), lambda t: f(t) * s.k * s.t, ramp(*col), round_=0)
    def bl(s, x, y, rx, ry, col, *a, **k): s.I.blob(x * s.k, y * s.q, rx * s.k, ry * s.q, ramp(*col), *a, **k)
    def dot(s, x, y, r, c='fffbe8'): s.E.blob(x * s.k, y * s.q, r * s.k * s.t, r * s.q * s.t, ramp(c, c))
    def po(s, P, col, smooth=False, grad=None): return s.I.poly(s.P(P), ramp(*col) if grad else col if isinstance(col, str) else col[0], smooth, grad and tuple(s.P(grad)))
    def glow(s, x, y, r, c, k=.5): s.bg += (np.exp(-((s.X - x) ** 2 + (s.Y - y) ** 2) / (r * r)) * k)[..., None] * C(c)
    def over(s, x, y, r, c, k=.5): s.late.append((np.exp(-((s.X - x) ** 2 + (s.Y - y) ** 2) / (r * r)) * k)[..., None] * C(c))
    def burst(s, x, y, r, n, col, droop=0, u0=.2, w=.42, ph=0., jit=.06, heads=.55, sq=1., glow=.4):
        s.glow(x, y, r * 1.1, col[1], glow * .62); n = max(7, round(n * (.8 if s.t == 1 else .56))); u0 = max(u0, .3 if r > 6 else .18)
        for i in range(n):
            a = 2 * PI * (i + ph) / n; l = r * (1 + s.R.uniform(-jit, jit)); e = lambda u: (x + math.cos(a) * l * u * sq, y + math.sin(a) * l * u + droop * u ** 2.2); P = [e(u0), e((1 + u0) / 2), e(1)]; s.li(P, lambda t: w * (.3 + .8 * t), col); heads and s.dot(*P[-1], heads, col[2])
    def smoke(s, x, y, r, k=.8, c=('2c2850', '7c74a0', 'd8d0ec'), seed=3):   # puffs lit from above, soft at the edge
        R = random.Random(seed); m = np.zeros((s.h, s.w)); v = np.zeros((s.h, s.w))
        for _ in range(9): a, d = R.random() * 2 * PI, R.random() * r * .75; px, py, q = x + math.cos(a) * d * 1.3, y + math.sin(a) * d * .6, r * R.uniform(.3, .55); z = 1 - ((s.X - px) ** 2 + (s.Y - py) ** 2) / (q * q); b = z > 0; l = (.5 - (s.Y - py) / q * .42 - (s.X - px) / q * .22); v = np.where(b & (z > m), l, v); m = np.maximum(m, z.clip(0, 1))
        s.late.append((ramp(*c)(v.clip(0, 1)), (m ** .55 * k)[..., None]))
    def lamp(s, x, y, rx, ry, col=('a02c10', 'f07028', 'ffc850', 'fffbd8'), g=.55):
        s.glow(x, y, rx * 2.6, col[1], g); s.bl(x, y, rx, ry, col, lx=0, ly=0, tex=lambda u, v: 1.22 - .3 * (np.sin(v * 17) > .55)); [s.st([(x - rx * .5, y + q * ry), (x + rx * .5, y + q * ry)], ry * .13, ('3c1420', '8c4830', '3c1420')) for q in (-.98, .98)]; s.over(x, y, rx * 1.1, 'ff9030', .22)
    def done(s, sharp=.55):
        S = sp.S; b = lambda q: q.reshape(s.h, S, s.w, S, -1).mean((1, 3)); m = b(s.I.m); a = b(s.I.a * s.I.m[..., None]) / np.maximum(m, 1e-3); a = s.bg.clip(0, 255) * (1 - m) + a * m
        for q in s.late: a = a * (1 - q[1]) + q[0] * q[1] if isinstance(q, tuple) else a + q
        e = b(s.E.a * s.E.m[..., None]); g = gf(e, (.8 * s.k, .8 * s.k, 0)) * .16 + gf(e, (3.4 * s.k, 3.4 * s.k, 0)) * .3; soft = gf(a, (1, 1, 0)); a = a + (a - soft) * sharp; l = (e.max(-1, keepdims=True) / 255).clip(0, 1); a = a * (1 - .85 * l) + e * 1.12 + g; h = s.hz
        if h:
            r = a.copy()
            for y in range(h, s.h): d = y - h; src = max(0, h - 1 - int(d * h / (s.h - h) * .92)); o = int(round(1.2 * s.k * math.sin(y * 2.1))); a[y] = np.roll(.5 * r[src] + .5 * r[max(0, src - 1)], o, 0) * (.72 - .02 * d) + C('081434') * .7
            a[h] = a[h] * .6 + C('b0a0d8') * .22
        return a.clip(0, 255)
def rope(s, P, w, c=('5c1020', 'c82c38', 'ff7c60'), n=26): s.st(P, w, (c[1], c[1]), (c[2], c[2]), tex=lambda t, v, q: 1 - .5 * (((t * n + v * .35) % 1) > .66) + .25 * (((t * n + v * .35) % 1) < .25))
def flame(s, x, y, h, w, col=('d02808', 'ff8420', 'ffd860', 'fffff0'), lean=0): s.li([(x, y), (x - w * .5 + lean * .3, y - h * .45), (x + lean, y - h)], lambda t: w * (.55 + .7 * math.sin(min(1, t * 1.6) * PI * .75)) * (1 - t) ** .6, tuple(reversed(col))); s.dot(x, y - h * .16, w * .5, 'fffbe0')
# ------------------------------------------------------------------ the forty
def c0(N):  s = N('r', seed=2); s.burst(18, 12, 11.4, 20, RED, 1); s.burst(18, 12, 8, 15, ('a01040', 'ff5070', 'ffc0a8', 'ffffff'), .6, ph=.5, glow=.1); s.burst(18, 12, 4.4, 9, GOLD, .3, glow=.2, heads=.45); return s
def c1(N):
    s = N('b', seed=3); H = (27, 6)
    for i in range(9): q = (i - 4) * .55; s.li([(3 + i * .7, 23 - i * .3 + q), (13 + q * .4, 17 + q * 1.1), (H[0], H[1])], lambda t: .28 + .55 * t * t, ('0c1c60', '1850c0', '2890f0', 'a0ecff'))
    [s.dot(5 + s.R.random() * 17, 11 + s.R.random() * 12, .3, s.R.choice(('58b8ff', 'b0f0ff'))) for _ in range(14)]; s.burst(*H, 5.5, 9, BLUE, u0=.1, jit=.3, heads=0, glow=.6); s.dot(*H, 1.7, 'ffffff'); return s
def c2(N):  s = N('g', seed=4); s.burst(18, 10, 13, 22, GOLD, 4.4, u0=.25, w=.46); s.burst(18, 10, 8.4, 15, ('b05010', 'ffc040', 'fff0b0', 'ffffff'), 2, ph=.5, glow=.2); s.dot(18, 10, 1.4); return s
def c3(N):  s = N('n', hz=27, seed=5); s.lamp(18, 13, 6.6, 8); s.lamp(6.4, 18.5, 2.8, 3.6); s.lamp(30, 8, 2.6, 3.2); s.lamp(29.4, 20.4, 2, 2.6); [s.st([(18 + math.cos(a) * 1, 13 + math.sin(a) * 1), (18 + math.cos(a) * 3.2, 13 + math.sin(a) * 3.2)], lambda t: 1.1 * math.sin(t * PI) ** .5 + .1, ('e04830', 'f07048')) for a in np.arange(5) * PI * .4 - PI / 2]; return s
def c4(N):  s = N('w', hz=0, seed=6); s.st([(5, 30), (14, 20.4), (21, 13)], .95, ('6c3818', 'c88448', 'f0c080'), ('ffe0a0', 'ffe0a0')); s.st([(19, 15.2), (22, 12)], 1.5, ('701818', 'd84030', 'ff9060')); s.glow(23, 10, 14, 'ff7820', .7); s.burst(23, 10.6, 9.5, 17, GOLD, 0, u0=.25, jit=.5, w=.34, heads=.42); flame(s, 23, 13, 10, 2.6); return s
def c5(N):
    s = N('r', hz=0, seed=7); s.st([(2, 4), (12, 6), (22, 12), (30, 22), (33, 31)], .5, ('704020', 'd8a060'))
    for i, (x, y) in enumerate(((5, 5), (10, 6), (15, 8.4), (20, 11.6), (24.6, 16), (28.4, 21))): d = (-1) ** i; s.st([(x, y), (x + d * 1.5 - 1, y + (6.4 if d > 0 else 5.4))], 1.55, ('a01830', 'ff4048', 'c02038'), ('ffb090', 'ffb090')); s.st([(x + d * 1.5 - 1.1, y + (6 if d > 0 else 5)), (x + d * 1.5 - 1, y + (6.8 if d > 0 else 5.8))], 1.55, ('d89030', 'ffe080'))
    s.burst(30, 25, 8, 13, GOLD, jit=.4, u0=.1, glow=.8, heads=.5); s.burst(13, 24, 5.4, 10, RED, jit=.3, u0=.1); s.burst(4, 21, 3, 8, GOLD, jit=.3, u0=.1); s.dot(30, 25, 1.8); return s
def c6(N):
    s = N('b', hz=26, seed=8); Q = [(1, 24), (6, 14), (11, 24), (17, 9), (23, 24), (30, 6)]
    for a, b in zip(Q, Q[1:]): s.li([a, ((a[0] + b[0]) / 2 + (.8 if b[1] < a[1] else -.8), (a[1] + b[1]) / 2 - 1.6), b], lambda t: .45, ('2070e0', '60d0ff', 'e0ffff'))
    for (x, y), r in zip(Q[1:], (3, 3.4, 4.6, 5, 7.4)): s.burst(x, y - (2 if y > 20 else 0), r, 9, BLUE, u0=.1, glow=.35)
    s.dot(30, 6, 1.3); return s
def c7(N):
    s = N('w', hz=0, seed=9); s.glow(28, 9, 13, 'ff7020', .7); c = ('4c2c1c', 'b87840', 'f8d090'); rope(s, [(-1, 24), (8, 28), (18, 26), (20, 19), (12, 17), (9, 23), (17, 29), (27, 25), (31, 16), (28.4, 9)], 1.65, c, 34); s.st([(29, 12), (28.2, 9)], 1.7, ('c02808', 'ffb040')); s.burst(28, 8.4, 9, 15, GOLD, jit=.5, u0=.1, glow=.5, heads=.5); s.dot(28, 8.4, 2); return s
def c8(N):  s = N('n', seed=10); [s.burst(18, 12, r, n, c, .6, u0=.72, heads=.6, glow=.2) for r, n, c in ((11.6, 22, GOLD), (7.6, 15, RED), (3.8, 9, BLUE))]; s.dot(18, 12, 1.6); return s
def willow(s, x, y, r, n, col, fall, w=.4, seed=1):
    R = random.Random(seed); s.glow(x, y + 2, r, col[1], .3); n = round(n * (.78 if s.t == 1 else .55)); w *= .95
    for i in range(n): u = (i + .5) / n * 2 - 1; q = R.uniform(.82, 1.08); s.li([(x, y), (x + u * r * .5, y - 3.2 * (1 - u * u) - .4), (x + u * r * .88, y + fall * .3 * q), (x + u * r, y + fall * q)], lambda t: w * (1.2 - .85 * t), (col[3], col[2], col[1], col[1], col[0])); [s.dot(x + u * r * (.9 + .1 * k), y + fall * q * (.45 + .28 * k), .28, col[2]) for k in (0, 1)]
    s.dot(x, y - .6, 1.2, col[3])
def c9(N):  s = N('g', seed=11); willow(s, 18, 6.4, 14.5, 19, GOLD, 17.5); return s
def c10(N): s = N('b', seed=12); willow(s, 18, 6, 9.6, 15, BLUE, 19, .44, 2); willow(s, 6, 13, 4, 7, BLUE, 9, .3, 3); willow(s, 30.4, 11.6, 4, 7, BLUE, 10, .3, 4); return s
def c11(N):
    s = N('g', seed=13); s.glow(18, 4, 15, 'ffb040', .5); s.smoke(18, 2.4, 14, .85, ('4c2840', 'a87060', 'ffe0a8'))
    for i in range(34): x, y = s.R.random() * 38, 5 + s.R.random() * 15; l = 2.5 + s.R.random() * 4; s.li([(x, y), (x - l * .22, y + l)], lambda t: .16 + .3 * t, GOLD); s.dot(x - l * .22, y + l, .36)
    return s
def c12(N): s = N('r', seed=14); willow(s, 18, 8, 15.6, 23, ('b03010', 'ffb030', 'ff4038', 'ffd0a0'), 14.5, .44, 5); s.burst(18, 8.4, 6.6, 14, RED, 1, glow=.4); s.dot(18, 8, 1.7); return s
def flower(s, x, y, r, n, col, w, ph=0., light=True):
    for i in range(n): a = 2 * PI * (i + ph) / n; (s.li if light else s.st)([(x + math.cos(a) * r * .16, y + math.sin(a) * r * .16), (x + math.cos(a) * r, y + math.sin(a) * r)], lambda t: w * math.sin(min(1, t * 1.02) ** .8 * PI) ** .7 + .05, col)
def c14(N):
    s = N('n', seed=16); s.glow(18, 12.6, 14, '2870ff', .7); flower(s, 18, 12.4, 12, 8, ('0c1c70', '1848c8', '3890ff', 'a0e0ff'), 1.7); flower(s, 18, 12.4, 7.6, 8, ('3060e0', '78c8ff', 'd8fcff'), 1.1, .5); [s.li([(18, 12.4), (18 + math.cos(a) * 11, 12.4 + math.sin(a) * 11)], .16, ('ffffff', 'c0f0ff')) for a in np.arange(8) * PI / 4]
    s.dot(18, 12.4, 2, 'fff0a0'); s.smoke(4, 20, 7.4, .85); s.smoke(32.4, 19, 7.6, .85, seed=7); return s
def c15(N):
    s = N('v', hz=0, seed=17); s.smoke(18, 5, 15, .6); O = (18, 28.6)
    for i in range(12): a = math.radians(-166 + i * 13.8); s.po([(O[0] + math.cos(a) * 5, O[1] + math.sin(a) * 5), (O[0] + math.cos(a) * 20, O[1] + math.sin(a) * 20.4), (O[0] + math.cos(a + .245) * 20, O[1] + math.sin(a + .245) * 20.4), (O[0] + math.cos(a + .245) * 5, O[1] + math.sin(a + .245) * 5)], ('ffd0c0', 'e86080', '8c2458') if i % 2 else ('fff8f0', 'f0a8b0', 'b04870'), grad=((18, 8), (18, 26))); s.st([(O[0] + math.cos(a) * 1, O[1] + math.sin(a) * 1), (O[0] + math.cos(a) * 20.4, O[1] + math.sin(a) * 20.4)], .24, ('f0c880', '8c5030'), round_=0)
    s.bl(18, 15.6, 5, 5, ('ff9040', 'ffd870', 'fffbd8'), lx=0, ly=-.3); [s.st([(8 + k * 5, 20.6 + (k % 2)), (12 + k * 5, 19.6 + (k % 2)), (16 + k * 5, 20.8)], lambda t: .7 * math.sin(t * PI) + .1, ('ffffff', 'f8e0f0')) for k in range(3)]; s.bl(*O, 1.6, 1.6, ('8c5020', 'ffe090')); return s
def c16(N):
    s = N('v', hz=0, seed=18); s.glow(18, 12, 12, 'c0a0ff', .5); s.bl(18, 11, 4.8, 4.8, ('d0c0f0', 'fff8f0'))
    for i, y in enumerate((6, 13, 20, 27)): s.smoke(6 + 10 * (i % 2), y, 11, .62, seed=20 + i); s.smoke(30 - 9 * (i % 2), y + 2, 11, .62, ('3c2c64', '9484bc', 'f0e4ff'), seed=30 + i)
    for i in range(5): s.li([(-1, 5 + i * 6), (10, 2.4 + i * 6), (22, 7.4 + i * 6), (37, 3 + i * 6)], lambda t: .34 * math.sin(t * PI) + .06, ('5c4898', 'b8a4e8', '5c4898'))
    return s
def c17(N):  # sleeper: a sleeping shell-spirit, its mane of smoke loose on a pillow
    s = N('r', hz=0, seed=19); s.po([(2, 27), (9, 23), (27, 23), (34, 27), (31, 32), (5, 32)], ('a070d8', '4c2878', '1c0c38'), True, ((18, 22), (18, 32))); [s.st([(6 + k * 4, 26 + abs(k - 3) * .3), (7 + k * 3.6, 31)], .4, ('c8a0f0', '3c2068')) for k in range(7)]
    s.st([(18, 8), (17, 4), (20, 2.6), (19, -.6)], (1.6, .5), ('702038', 'f07048', 'ffe0a0'), ('ffffff', 'ffe0a0'), tex=lambda t, v, w: 1 - .35 * ((t * 7 + v * .5) % 1 > .6)); s.hair(18, 11, 4, -PI * .9, -PI * .1, 11, 5, 1.1, ('380818', '902038', 'f06040', 'ffd090'), None, .3); s.bl(18, 16.4, 9.8, 9.4, ('380818', 'a01c34', 'f05848', 'ffd0a0'), edge='ffe0b0'); s.st([(8.6, 13), (18, 16), (27.4, 13)], 1, ('a06020', 'fff0a0', 'a06020'))
    for q in (-1, 1): s.st([(18 + q * 1.8, 18.4), (18 + q * 4.4, 20.4), (18 + q * 7.4, 18)], lambda t: .95 * sin(t * PI) ** .6 + .1, ('28040c', '28040c'), round_=0); [s.st([(18 + q * (3 + k * 1.7), 20), (18 + q * (3.4 + k * 2.2), 21.6)], .3, ('28040c', '28040c'), round_=0) for k in range(3)]
    s.bl(18, 23, 1.5, 1.1, ('28040c', '601020')); [s.swirl(22 + k * 5, 7 - k * 3, 2.2 + k * .8, PI * .5, 1.1, .8, ('b090e0', 'ffffff')) for k in (0, 1)]; return s
def c18(N): s = N('g', seed=20); s.burst(18, 12.4, 17, 34, GOLD, 2, u0=.4, w=.42, glow=.6); s.burst(18, 12.4, 12, 25, RED, 1, u0=.4, ph=.5, glow=.3); s.burst(18, 12.4, 7.4, 16, ('c06010', 'ffe080', 'ffffff', 'ffffff'), .4, u0=.2, glow=.3); s.dot(18, 12.4, 2.6, 'ffffff'); return s
def c19(N):
    s = N('w', hz=0, seed=21); s.smoke(18, 2.6, 8, .7, ('3c2030', '94685c', 'ffc890')); K = s.po([(5, 32), (6.4, 18), (11, 9.6), (15, 7), (21, 7), (25, 9.6), (29.6, 18), (31, 32)], ('c88868', '7c4840', '3c2030'), True, ((8, 8), (30, 32)))
    I = s.I; x, y = I.x / s.k, I.y / s.q; r = np.floor(y / 2.7); m = K & (((y % 2.7) < .5) | (((x + (r % 2) * 2.2) % 4.4) < .5)); I.a[m] *= .55; s.po([(10, 32), (10.4, 21), (18, 15.4), (25.6, 21), (26, 32)], ('30080c', '30080c'), True); s.st([(9.6, 31), (10.4, 21.4), (18, 15), (25.6, 21.4), (26.4, 31)], 1, ('6c4438', 'e0a078', '6c4438')); s.glow(18, 24, 16, 'ff6818', .4)
    [flame(s, x_, 31, h, w) for x_, h, w in ((13.4, 8, 1.7), (18, 13, 2.4), (22.4, 9, 1.8))]; [s.dot(11.6 + i * 2.1, 30.6, .9, 'ffb040' if i % 2 else 'ff7020') for i in range(7)]; s.over(18, 27, 10, 'ff6010', .35); return s
def c20(N):
    s = N('b', hz=0, seed=22); s.glow(18, 19, 16, '2080ff', .7); s.po([(2, 32), (7, 27), (13, 23.6), (19, 22.4), (26, 24.4), (32, 28), (35, 32)], ('58405c', '1c1024'), True, ((18, 22), (18, 32)))
    for i in range(40): x = s.R.gauss(18, 6.4); y = 24.6 + abs(x - 18) * .3 + s.R.random() * 6; s.bl(x, y, 1.5, 1, s.R.choice((('140c1c', '4c3c50', '8c7888'), ('5c1408', 'e84818', 'ffc060'), ('0c1c50', '2878e0', 'a0e8ff'))))
    [flame(s, x, y, h, w, ('1028a0', '1c70f0', '58c0ff', 'd8fcff'), l) for x, y, h, w, l in ((18, 24, 17, 2.7, 1), (12.4, 25, 11, 2, -1), (24, 25, 12, 2.1, 1), (8, 27.4, 6.4, 1.3, -.6), (28.6, 27.4, 7, 1.4, .6))]; return s
def c21(N): s = N('v', seed=23); s.burst(28.4, 15.6, 6.6, 12, ('1c1440', '4c3c90', '6c5cb0', '9488d0'), .4, glow=.15, heads=.3); s.burst(20.6, 13, 7.6, 14, ('3c2080', '8458e0', 'b890ff', 'e0c8ff'), .4, glow=.25, heads=.42); s.burst(11, 10.4, 9, 17, ('9c3078', 'ff80c0', 'ffe0f0', 'ffffff'), .5, glow=.5); s.dot(11, 10.4, 1.4); return s
def c22(N):  # thief's match: two burning eyes in a hood, and the match
    s = N('r', hz=0, seed=24); s.glow(29, 18, 13, 'ff6020', .5)
    for i in range(21): u = (i - 10) / 10; s.st([(16 + u * 2, 1.4), (16 + u * 9.4, 8 + abs(u) * 3), (16 + u * 13.6, 19), (16 + u * 17, 34)], lambda t: 1.3 + .9 * t, ('6c5098', '342054', '140824') if u < .5 else ('ffa060', '8c3c50', '240c28'), None, light=(.7 if u > .4 else -.7, -.4), round_=.7)
    s.po([(16, 5.4), (8.4, 9), (6.6, 15.4), (10, 20), (22, 20), (25.4, 15.4), (23.6, 9)], '0c0414', True); s.po([(8, 14), (16, 12.6), (24, 14), (23, 18.6), (9, 18.6)], ('d09068', '4c2430'), True, ((26, 15), (8, 16)))
    for q in (-1, 1): s.slit(16 + q * 4, 15.4, q, 3, 'ffc040', .6, 1.4); s.st([(16 + q * 1.4, 14.2), (16 + q * 4.6, 12.2), (16 + q * 7.6, 12)], .7, ('180810', '180810'), round_=0)
    for i in range(6): s.st([(7 + i * .5, 18.4 + i * 1.9), (16, 20.4 + i * 2.1), (25.4 - i * .4, 18.2 + i * 1.9)], 1.1, ('5c4088', '8c68b8', 'e08860'), None, light=(0, -1), round_=.8)
    s.st([(29, 33), (29.4, 24)], .8, ('6c3818', 'f8d090')); [s.st([(33, 29 + k * 1.6), (28.6, 28.4 + k * 1.6)], .95, ('7c4038', 'ffd0a0'), ('ffe8c0', 'ffffff')) for k in range(3)]; s.flames(29.4, 24.6, 5, 1.6, 13, 1.7, FIRE, jit=.3); s.flames(29.4, 24.6, 3, .7, 7, 1.2, ('ffb040', 'fff0b0', 'ffffff')); return s
def c23(N):
    s = N('v', hz=0, seed=25); s.st([(18, 25), (18, 34)], 1.7, ('c07828', 'ffe090', '8c4c20')); s.bl(18, 14.4, 13, 12.8, ('5c3010', 'c88030', 'ffd870', 'fffbd8')); s.bl(18, 14.4, 10.6, 10.4, ('0c1c50', '2454a0', '78b8e8', 'd0f0ff'), lx=.1, ly=.75); s.burst(18, 13.6, 7.8, 14, ('c02868', 'ff70a0', 'ffd0e0', 'ffffff'), .5, glow=0); s.dot(18, 13.6, 1.3); s.li([(10, 11), (12.6, 7.4), (15.4, 5.6)], lambda t: .9 * math.sin(t * PI) + .05, ('d8f4ff', 'ffffff', 'd8f4ff')); [s.bl(18 + math.cos(a) * 11.9, 14.4 + math.sin(a) * 11.7, .8, .8, ('c02848', 'ff8088')) for a in np.arange(8) * PI / 4 + .39]; return s
def c24(N):  # fox mask: lacquer and fur
    s = N('r', hz=0, seed=26); s.glow(18, 16, 17, 'ff5838', .4); [s.st([(18 + q * 10.6, 12), (18 + q * (14 + k * 1.4), 20), (18 + q * (12.4 + k * 2), 31)], (.8, .4), ('700c20', 'f04050', 'ff9080'), tex=lambda t, v, w: 1 - .3 * (np.sin(t * 30 + v * 4) > .4)) for q in (-1, 1) for k in (0, 1)]
    for q in (-1, 1):
        X = lambda x: 18 + q * x; s.po([(X(2.6), 9.4), (X(6.4), 1.4), (X(9.8), -.2), (X(11.8), 12), (X(9), 15)], ('ffffff', 'e0c0cc', '7c5070'), False, ((12, 0), (28, 15))); s.po([(X(5), 9.4), (X(8.4), 2.6), (X(10), 11)], ('ff7060', '780c28'), False, ((18, 2), (18, 12))); [s.fe(X(5 + k * 1.1), 10.4, -PI / 2 + q * (.1 + k * .1), 5 - k * .4, .5, ('c0a0b0', 'ffffff', 'ffffff')) for k in range(4)]
    s.po([(18, 31.6), (13.4, 26.6), (8, 20), (6.6, 12.6), (10.4, 8.6), (18, 7.4), (25.6, 8.6), (29.4, 12.6), (28, 20), (22.6, 26.6)], ('ffffff', 'fff0ec', 'd0a8b4', '805878'), True, ((11, 8), (27, 31))); s.fur(18, 9.4, 7, 1.6, 26, -PI / 2, 2.4, .5, ('d0b0c0', 'ffffff', 'ffffff'), .9)
    for q in (-1, 1):
        X = lambda x: 18 + q * x; s.slit(X(6), 15.8, q, 4.2, 'ffb020', .7, 1.5); s.st([(X(1.8), 14), (X(4.4), 11.4), (X(5), 8.6)], lambda t: 1 * sin(t * PI) + .12, ('b01030', 'ff5850'), round_=.4); [s.st([(X(4.6 + k * .7), 21.4 + k * 2), (X(8), 21 + k * 1.6), (X(11 - k * 1.2), 18.6 + k * 2.2)], lambda t: .75 * (1 - t) + .1, ('b01030', 'ff5850'), round_=.3) for k in range(3)]; s.bl(X(11), 12, 1, 1, ('8c4c10', 'f8c848', 'ffffff'))
    s.po([(18, 7.6), (20.2, 11.4), (18, 15.4), (15.8, 11.4)], ('ffe070', 'd02030'), False, ((18, 8), (18, 15))); s.bl(18, 28, 2, 1.4, ('100410', '705068')); s.st([(14.8, 29), (18, 30.4), (21.2, 29)], .4, ('800c28', '800c28'), round_=0); return s
def c25(N):
    s = N('g', hz=26, seed=27)
    for j, y in enumerate((5.4, 12.8, 20.2)): s.st([(-1, y - 3.6), (18, y - 2.9), (37, y - 3.6)], .3, ('6c4030', '6c4030')); [s.lamp(3.6 + i * 7.2, y + .5 * math.sin(i * 2 + j), 2.75, 3, (('8c1420', 'e83830', 'ff9860', 'fff0c0') if (i + j) % 2 else ('a02c10', 'f07028', 'ffc850', 'fffbd8')), .16) for i in range(5)]
    return s
def c26(N):
    s = N('r', hz=0, seed=28); s.glow(18, 14, 15, 'ff6040', .3); rope(s, [(-1, 12), (7, 10), (15, 15), (22, 21), (28, 17), (26, 9), (19, 9), (13, 17)], 2.1, n=22); rope(s, [(13, 17), (9, 22), (5, 17), (9, 9.6), (16, 10), (22, 15), (29, 13), (37, 10)], 2.1, n=22); rope(s, [(15, 15), (19, 18.6), (22, 21)], 2.1, n=6)
    for x in (13, 24): s.st([(x, 19.6), (x - .4, 24)], 1, ('c82c38', 'ff7c60')); s.bl(x - .4, 24.6, 1.8, 1.4, ('a06018', 'ffe080')); [s.st([(x - .4 + k * .5, 25.6), (x - .6 + k, 31.4)], .34, ('ff6050', 'a01c30')) for k in range(-2, 3)]
    return s
def c27(N):
    s = N('v', seed=29); s.st([(-1, 3.6), (10, 1.6), (22, 3.4), (37, 1.4)], 1.1, ('3c2430', '8c6058', '3c2430'))
    for x, l in ((4.6, 13), (11, 18.6), (18, 21), (25, 18), (31.6, 14)):
        s.glow(x, l * .5, 6, '9858ff', .22)
        for k in range(int(l * 1.25)): t = k / (l * 1.25); q = 2.7 * (1 - t) ** .6 + .3; [s.dot(x + s.R.uniform(-q, q), 3 + t * l + s.R.uniform(-.4, .4), .78 * (1 - t * .5), s.R.choice(('6430c8', '9c60ff', 'c898ff', 'f0d8ff'))) for _ in range(2)]
    return s
def c28(N):
    s = N('n', hz=26, seed=30, town=False); O = (15.6, 7.4)
    for q in (-1, 1): s.late.append((np.maximum(0, 1 - np.abs((s.Y - O[1]) - (s.X - O[0]) * .12 * q * q) / (1.2 + np.abs(s.X - O[0]) * .24)) * ((s.X - O[0]) * q > 0) * np.exp(-np.abs(s.X - O[0]) / 26) * .62)[..., None] * C('fff0a8'))
    s.po([(2, 27), (8, 22.6), (16, 21.4), (25, 23), (30, 27)], ('5c5078', '1c1430'), True, ((14, 21), (18, 27)))
    for i in range(5): y0, y1 = 10.4 + i * 2.7, 13.1 + i * 2.7; w0, w1 = 2.5 + i * .4, 2.9 + i * .4; s.po([(O[0] - w0, y0), (O[0] + w0, y0), (O[0] + w1, y1), (O[0] - w1, y1)], ('ff7868', 'c02840', '5c1030') if i % 2 == 0 else ('ffffff', 'd8c8e0', '6c5c88'), grad=((O[0] - 3, 0), (O[0] + 4, 0)))
    s.st([(O[0] - 3.6, 10.2), (O[0] + 3.6, 10.2)], .6, ('d8c8e0', '584870')); s.po([(O[0] - 2, 5), (O[0] + 2, 5), (O[0] + 2, 9.8), (O[0] - 2, 9.8)], ('fff8c0', 'ffd060'), grad=((15, 5), (15, 10))); s.po([(O[0] - 3, 5.2), (O[0], 1.6), (O[0] + 3, 5.2)], ('ff7060', '7c1430'), grad=((13, 2), (19, 5))); s.dot(*O, 1.7); s.smoke(31, 17, 6.4, .7); s.smoke(3, 15, 5, .6, seed=8); return s
def c29(N):
    s = N('w', hz=0, seed=31); s.glow(30, 7, 14, 'ff7820', .8); s.po([(4, 31), (8, 24), (22, 24), (26, 31)], ('a06838', '4c2818'), grad=((12, 23), (16, 31))); B = ('3c2820', '8c6038', 'e0b060', 'fff0b0'); s.st([(6.4, 24.4), (15, 17.4), (26, 9.4)], lambda t: 5.2 - 1.9 * t, B, ('fff0b0', 'ffe8a0'), light=(-.4, -.9)); [s.st([(x - .7, y + .55), (x + .7, y - .55)], w, ('8c5820', 'ffe898')) for x, y, w in ((9.6, 22, 5.5), (17, 15.9, 4.8), (25.4, 9.8, 4))]; s.st([(26.2, 9.4), (27, 8.8)], 2.4, ('180c10', '180c10'))
    for x in (9.6, 20.6): s.bl(x, 27, 4.4, 4.4, ('3c2014', 'b07840', 'f0c080')); s.bl(x, 27, 3, 3, ('3c1c14', '5c3020')); [s.st([(x, 27), (x + math.cos(a) * 3.4, 27 + math.sin(a) * 3.4)], .45, ('d89850', 'b07840')) for a in np.arange(6) * PI / 3]; s.bl(x, 27, 1, 1, ('a06018', 'ffe080'))
    s.burst(30, 6.4, 8, 14, GOLD, jit=.4, u0=.05, glow=.4, w=.55); s.dot(29.6, 6.8, 2.6); s.smoke(33, 13, 5, .7, ('4c2c34', 'a87868', 'ffe0b8')); return s
def c30(N): s = N('g', hz=26, seed=32); s.glow(18, 25, 20, 'ff8830', .7); s.burst(18, 22, 19, 40, GOLD, .0, u0=.32, w=.42, glow=.4); s.burst(18, 22, 12.6, 28, RED, 0, u0=.3, ph=.5, glow=.2); s.dot(18, 22, 2.6, 'fff4c0'); return s
def c31(N):
    s = N('b', seed=33); s.li([(10, 14), (18, 5), (27, 9)], lambda t: .3 * math.sin(t * PI) + .08, ('4080e0', 'a0e0ff', '4080e0'))
    for x, y, r in ((10, 14.4, 8.6), (26.4, 9.4, 7.4)): s.burst(x, y, r * .72, 12, BLUE, ph=.5, glow=.5); [s.li([(x - math.cos(a) * r, y - math.sin(a) * r), (x + math.cos(a) * r, y + math.sin(a) * r)], lambda t: .7 * math.sin(t * PI) ** 3 + .08, ('3080f0', 'e0f8ff', '3080f0')) for a in (0, PI / 2)]; s.dot(x, y, 1.9, 'ffffff')
    return s
def c32(N):
    s = N('n', hz=0, seed=34); s.bl(18, 15, 14.6, 14.4, ('8c84b8', 'd8d0e8', 'fff8e0'), lx=0, ly=0); s.bl(12, 9, 2.6, 2.2, ('c0b4d4', 'd0c4dc')); s.bl(27, 21, 2.2, 1.8, ('c0b4d4', 'd0c4dc')); [s.po([(18, 17), (18 + q * 8, 25), (18 + q * 15, 25.6), (18 + q * 12, 31)], ('48a070', '104038'), True, ((18, 18), (18 + q * 14, 30))) for q in (-1, 1)]
    for n, r, w, ph, c in ((8, 13, 3.1, 0, ('6c74c0', 'b8c0f0', 'ffffff')), (8, 9.4, 2.4, .5, ('9ca0e0', 'e8ecff', 'ffffff')), (6, 5.6, 1.7, .2, ('d8c8f0', 'ffffff', 'ffffff'))): flower(s, 18, 16, r, n, c, w, ph, False)
    [s.dot(18 + math.cos(a) * 2, 16 + math.sin(a) * 2, .6, 'ffd050') for a in np.arange(7) * PI * 2 / 7]; s.dot(18, 16, 1.2, 'ffe890'); return s
def barrel(s, x, y, r=6.2):
    s.st([(x, y - r * .95), (x, y + r * .95)], lambda t: r * (.84 + .22 * sin(t * PI)), ('d09050', '9c5830', '4c2418'), ('ffd8a0', 'e0a060'), light=(-1, 0), round_=.95, tex=lambda t, v, w: (1.05 - .55 * ((np.abs(v * 3.5) % 1) < .13)) * (1 - .22 * (np.sin(t * 7 + np.sin(v * 21) * 2.4 + np.floor(v * 3.5) * 2) > .5)))
    [s.st([(x - r * w, y + r * q), (x, y + r * (q + .12)), (x + r * w, y + r * q)], .75, ('8890a8', '586078', '181c2c'), ('ffffff', '8c98b0'), light=(0, -1), round_=.9) for q, w in ((-.7, .92), (.62, .96))]; s.bl(x, y - r * .97, r * .84, r * .25, ('381810', '9c5c34', 'e8b078')); s.st([(x + r * .2, y - r), (x + r * .4, y - r * 1.4)], .3, ('d8c0a0', 'ffe0a0')); s.dot(x + r * .4, y - r * 1.4, .6, 'ffffff')
    s.po([(x, y - 3), (x + 2.8, y), (x, y + 3), (x - 2.8, y)], ('ff8050', 'a01828'), False, ((x, y - 3), (x, y + 3))); s.flames(x, y + 1.9, 3, .8, 3.4, .7, ('ffb040', 'ffe880', 'ffffff'))
def c33(N): s = N('w', hz=0, seed=35); s.glow(18, 14, 18, 'ff8838', .5); s.po([(-1, 28.6), (37, 28.6), (37, 33), (-1, 33)], ('9c6038', '2c1418'), grad=((0, 28), (0, 33))); [s.st([(-1, 30 + k * 1.4), (37, 30 + k * 1.4)], .25, ('281014', '281014'), round_=0) for k in range(2)]; barrel(s, 18, 9.8, 6.2); barrel(s, 9.6, 23.2, 7); barrel(s, 26.4, 23.2, 7); return s
def c34(N):
    s = N('g', hz=27, seed=36); s.st([(6, 29), (6.6, 14), (7, 3)], 1, ('4c2818', 'c88850')); s.st([(4, 4.4), (14, 3), (24, 4.4)], .9, ('c88850', '6c4028')); s.st([(22, 4), (22, 7)], .35, ('d8b080', 'd8b080')); s.lamp(22, 14, 6.4, 7.2, g=.9); s.st([(22, 21.4), (22, 25)], .4, ('e04830', 'e04830')); [s.st([(22 + k * .4, 23), (22 + k * .7, 26.4)], .26, ('ff6048', 'c02838')) for k in (-1, 0, 1)]
    for a, r in ((.4, 10.6), (2.6, 11), (4.4, 10), (5.6, 11)): x, y = 22 + math.cos(a) * r, 14 + math.sin(a) * r * .8; [s.li([(x, y), (x + q * 1.1, y - .9)], lambda t: .3 * math.sin(t * PI) + .06, ('ffe8a0', 'ffd080')) for q in (-1, 1)]
    return s
def c35(N):
    s = N('g', seed=37)
    for i, (x, y, r, c) in enumerate(((4, 20, 2.8, BLUE), (10, 16.4, 4, VIO), (17.4, 12, 5.6, RED), (27, 8.6, 8.8, GOLD))): s.li([(x - 1, 25), (x, y)], lambda t: .24 * (1 - t) + .1, (c[0], c[1])); s.burst(x, y, r, 7 + i * 4, c, .3, u0=.2, glow=.45, heads=.36 + i * .08)
    s.dot(27, 8.6, 1.6); return s
def c36(N):
    s = N('b', hz=0, seed=38)
    for k in range(7): y = 3 + k * 4.2; d = 2.6 * math.sin(k * 1.7); s.li([(-1, y + 1), (10, y - 2 + d * .4), (22, y + 2.4), (37, y - 1.4)], lambda t: (.75 if k % 2 else .4) * math.sin(t * PI) ** .6 + .06, ('184878', '4098d0', 'a0e0ff', '3078a8'))
    s.li([(4, 18), (14, 13), (24, 14), (28, 19), (24, 22.6), (20.4, 20), (22.6, 17.4)], lambda t: .95 * (1 - t * .6), ('3c88c0', 'b0f0ff', 'ffffff'))
    for x, y, a in ((7, 8, .3), (15, 24, 1), (28, 7, -.4), (32, 26, .7), (11, 16.4, 2)): s.st([(x, y), (x + math.cos(a) * 2.8, y + math.sin(a) * 2.8)], lambda t: 1.1 * math.sin(t * PI) ** .7 + .05, ('ff90b0', 'ffe8f0'))
    return s
def c37(N):
    s = N('n', hz=16, seed=39, town=False); s.po([(-1, 16), (6, 11.4), (12, 14), (17, 16)], ('2c2c60', '1c1840'), True, ((8, 11), (8, 16))); s.po([(20, 16), (28, 10.4), (37, 13), (37, 16)], ('2c2c60', '1c1840'), True, ((28, 10), (28, 16))); s.glow(18, 7.6, 10, 'fff0c0', .5); s.bl(18, 7.6, 4.8, 4.8, ('d8c088', 'fff4d0', 'ffffff'), lx=-.2, ly=-.2)
    m = np.zeros((s.h, s.w, 3)); r = np.hypot((s.X - 18) / 2.1, s.Y - 24); k = (np.sin(r * 2.4) > .74) & (s.Y > 17); s.ring = k[..., None] * C('a0e0ff') * (.75 * np.exp(-r / 7))[..., None]; return s
def hand(s, x, y, q):
    [s.st([(x + k * 1.5, y + 5), (x + k * 2 + q * .5, y + 10), (x + k * 2.6 + q, y + 16)], 1.5, ('90a8ff', '3858c0', '101c60'), None, light=(-.8, -.5), round_=.7) for k in (-1.6, -.8, 0, .8, 1.6)]; s.st([(x - 3.6, y + 6.6), (x + 3.6, y + 6.6)], .9, ('ffe080', 'c07820', 'ffe080'))
    s.po([(x - 3.4, y), (x + 3.2, y), (x + 3.6, y + 4), (x + 2, y + 7), (x - 2, y + 7), (x - 3.6, y + 4)], ('ffd8a8', 'd08868', '603038'), True, ((x, y - 2), (x + q, y + 7))); [s.st([(x + k * 1.9, y + 1.8), (x + k * 2.1 - q * .5, y - 3 + abs(k) * .5), (x + k * 1.9 - q * 2.2, y - 6.8 + abs(k + q * .3) * 1.1)], lambda t: 1.05 * (1 - .3 * t), ('905048', 'f0b088', 'fff0d0'), ('ffe8c0', 'ffffff'), round_=.9) for k in (-1.4, -.45, .5, 1.45)]
    s.st([(x - q * 2.4, y + 4.4), (x - q * 5, y + 1.6), (x - q * 5.6, y - 1)], lambda t: 1.15 - .25 * t, ('905048', 'f0b088', 'fff0d0'), ('ffe8c0', 'ffffff')); [s.st([(x - 2, y + 2.4 + k), (x + q * .4, y + 3 + k * 1.2), (x + 2, y + 2.2 + k)], .2, ('8c4840', '8c4840'), round_=0) for k in (0, 1.6)]
def c38(N):  # nimble hands, juggling fire
    s = N('r', hz=0, seed=40); s.glow(18, 8, 13, 'ff9838', .6); hand(s, 9, 18.6, -1); hand(s, 27, 18.6, 1)
    for x, y, c, L in ((8, 6, ('380414', 'b81838', 'ff7860', 'ffe8c0'), FIRE), (28, 5.6, ('061848', '1868d0', '70d0ff', 'ffffff'), BLUEFIRE)): [s.st([(x + u * 2, y), (x + u * 2.4, y - 3), (x + u * 1.2, y - 6 + abs(u))], (.8, .1), (L[2], L[1], L[0]), None, round_=.2) for u in (-1, 0, 1)]; s.bl(x, y, 2.9, 2.9, c, edge=c[3])
    s.burst(18, 7, 6.8, 13, GOLD, jit=.3, u0=.1, glow=.4); s.li([(8, 9.6), (13, 14), (18, 15), (23, 14), (28, 9.6)], lambda t: .4 * sin(t * PI) + .06, ('ff9040', 'fff0b0', 'ff9040')); s.dot(18, 7, 1.8); return s
def c39(N):  # opening note: the great drum struck
    s = N('g', hz=0, seed=41); s.glow(18, 14, 17, 'ff9030', .7); [s.li([(18 + cos(a) * r * 1.02, 15 + sin(a) * r * .9) for a in np.linspace(q - .75, q + .75, 9)], .5, ('b04818', 'ffd070', 'b04818')) for r in (13.4, 16.8) for q in (0, PI)]
    s.st([(18, 11), (18, 28)], lambda t: 9.6 + 1.5 * sin(t * PI), ('f04848', 'b01c34', '400818'), ('ffa080', 'ff6050'), light=(-1, -.1), round_=.95, tex=lambda t, v, w: 1 - .25 * (np.sin(np.arcsin(v.clip(-1, 1)) * 15 + np.sin(t * 5) * .4) > .7)); [s.st([(18 - w, y), (18, y + 2.6), (18 + w, y)], .9, ('8c5010', 'fff0a0', '8c5010'), round_=.8) for y, w in ((14.6, 10), (26.6, 10.2))]
    [s.bl(18 + cos(a) * 9.9, 14.4 + sin(a) * 4.6, .8, .8, ('8c5010', 'ffe890', 'ffffff')) for a in np.linspace(.12, PI - .12, 9)]; s.bl(18, 11.2, 10, 4.8, ('7c4c38', 'e0b888', 'fff8e0', 'ffffff'), lx=0, ly=-.1, edge='ffffff', tex=lambda u, v: 1.05 - .18 * (np.sin(np.hypot(u, v) * 19) > .3))
    [s.swirl(18 + q * 2.6, 22, 3.4, PI / 2 + q, 1.2, 1, ('a06018', 'ffe890'), None, q) for q in (-1, 1)]
    for q in (-1, 1): s.st([(18 + q * 16, -1), (18 + q * 3.4, 9)], .95, ('6c3418', 'ffd898'), ('ffffff', 'ffffff'), tex=lambda t, v, w: 1 - .25 * (np.sin(t * 12 + v * 5) > .5)); s.bl(18 + q * 3.2, 9.4, 1.6, 1.3, ('a86838', 'fff0c0', 'ffffff'))
    s.flames(18, 11, 7, 3, 7, 1.1, ('ffa030', 'ffe080', 'ffffff'), jit=.4); s.burst(18, 9, 5.4, 10, GOLD, u0=.3, glow=.3, jit=.3, heads=.35); return s
# ------------------------------------------------------------------ the forty that came later
BONE = ('8c7898', 'f0e8f0', 'ffffff'); WOOD = ('4c2818', 'a86838', 'e8b070')
def ring_(s, x, y, r, w, col, a0=0, a1=2 * PI, sq=1.): s.li([(x + math.cos(t) * r, y + math.sin(t) * r * sq) for t in np.linspace(a0, a1, 21)], w, col)
def c40(N):  # sparkler
    s = N('r', hz=0, seed=50); s.st([(4, 31), (13, 21), (20, 13)], .55, ('604858', 'c8b8c8')); s.po([(-1, 27), (6, 24.6), (10, 27.6), (8, 32), (-1, 33)], ('f0b890', '9c5848'), True, ((3, 24), (6, 32))); [s.st([(7 + k * 1.1, 25.4 + k * 1.2), (3.6 + k * .9, 27.4 + k * 1.3)], .9, ('d89070', 'ffd0b0')) for k in range(3)]
    s.burst(21, 12, 11.4, 26, GOLD, 0, u0=.12, jit=.55, w=.3, heads=.45, glow=.9); [s.dot(21 + s.R.gauss(0, 7), 12 + s.R.gauss(0, 6), .38, s.R.choice(('fff0a0', 'ffb040', 'ffffff'))) for _ in range(26)]; s.dot(21, 12, 2.4, 'ffffff'); return s
def c41(N):  # relay: one lights the next, up a stair
    s = N('b', hz=27, seed=51)
    for i, (x, y, r) in enumerate(((6, 20, 3.6), (15, 14, 5), (27, 8, 7))): s.burst(x, y, r, 9 + i * 3, BLUE, 0, u0=.12, glow=.3 + i * .12, heads=.45); s.dot(x, y, 1 + i * .3, 'ffffff')
    for a, b in (((6, 20), (15, 14)), ((15, 14), (27, 8))): s.li([a, ((a[0] + b[0]) / 2 - .4, (a[1] + b[1]) / 2 - 3), b], lambda t: .3 + .3 * t, ('ff9040', 'ffe0a0', 'ffffff'))
    return s
def c42(N):  # fire wheel
    s = N('r', hz=27, seed=52); s.st([(18, 13), (18, 29)], .9, WOOD)
    for k in range(14): a = k * 2 * PI / 14; s.li([(18 + math.cos(a + t * .95) * (5 + t * 9.6), 13 + math.sin(a + t * .95) * (5 + t * 8.6)) for t in (0, .33, .66, 1)], lambda t: .8 * (1 - t * .75), ('fff0b0', 'ffa040', 'e83038', '80102c')); s.dot(18 + math.cos(a + .95) * 14.6, 13 + math.sin(a + .95) * 12, .4, 'ffb060')
    s.glow(18, 13, 12, 'ff5030', .6); ring_(s, 18, 13, 5, .8, ('ffd070', 'fff8d0', 'ffd070')); s.dot(18, 13, 1.7, 'ffffff'); return s
def c43(N):  # dragon dance: scales, whiskers, a mane of fire
    s = N('w', hz=0, seed=53); s.glow(26, 10, 14, 'ff7030', .5); [s.st([(x, y), (x + .4, 33)], .5, ('7c4820', 'ffd890'), round_=.6) for x, y in ((5, 16), (13, 20), (20.4, 22))]; P = [(-3, 9), (4, 7), (8, 13), (13, 20), (19, 20), (22, 14), (25, 9)]
    s.st(P, lambda t: 3.7 - .3 * t, ('6c0c24', 'c02038', 'f05838'), ('ffc070', 'ffe090'), light=(0, -1), round_=.95, tex=lambda t, v, w: (.72 + .55 * ((np.sin(t * 60 + np.abs(v) * 4) + np.cos(v * 9) * .5) > .1))); s.st([(x + 1.4, y + 1.8) for x, y in P], 1, ('c07820', 'ffe898', 'c07820'), round_=.7, tex=lambda t, v, w: 1 - .4 * ((t * 22) % 1 < .2))
    for x, y, a in ((1, 4.4, -1.9), (5, 5, -1.3), (9, 10, -.8), (13, 16, -1), (17, 16, -1.8), (20, 12, -2.5)): [s.fe(x, y, a + d, 4.6, .9, ('a03010', 'ffa030', 'ffffb0'), .2) for d in (-.35, .1, .5)]
    s.hair(25, 9, 3.4, PI * .75, PI * 1.6, 15, 7.6, 1.5, ('901820', 'f06020', 'ffc040', 'ffffc0'), None, .5); s.po([(22, 6), (26, 3.4), (30, 5.4), (36, 8.6), (35.4, 11.4), (29, 11.6), (24, 13)], ('ffd070', 'e04838', '701028'), True, ((26, 3), (28, 13))); s.po([(24.4, 12.8), (29, 12), (34.6, 13), (32.6, 16), (27, 16.4)], ('f07048', '780c28'), True, ((28, 12), (28, 16))); s.po([(28.6, 11.4), (35.4, 11.2), (34, 13.4), (29, 13.2)], '20040c', False); [s.po([(29.6 + k * 1.7, 11.2), (31 + k * 1.7, 11.2), (30.3 + k * 1.7, 13)], 'ffffff', False) for k in range(4)]
    s.slit(28, 7.8, 1, 3, 'fff060', .8, 1.5); s.st([(25, 5), (22, 1), (18.6, -.6)], lambda t: 1.2 * (1 - t) + .15, ('a06020', 'ffe8a0', 'ffffff')); s.st([(27.4, 4), (26, 0), (23.4, -2)], lambda t: 1.1 * (1 - t) + .15, ('a06020', 'ffe8a0')); s.bl(35, 8.6, .8, .6, ('28040c', '28040c')); [s.st([(34, 10.6), (36 - k * 2, 16), (33 - k * 3, 21 + k)], (.5, .1), ('ffe080', 'ff9040'), round_=0) for k in (0, 1)]; return s
def c44(N):  # long fuse winding across the picture
    s = N('w', hz=0, seed=54); c = ('5c3c28', 'c89058', 'ffe0a8'); rope(s, [(4, 31), (30, 29), (32, 23.4), (6, 22), (4, 16.4), (29, 15.4), (30.6, 9.4), (14, 8.4)], 1.35, c, 46); s.glow(12, 8, 13, 'ff7820', .8); s.burst(12.4, 8.2, 7.6, 15, GOLD, 0, u0=.1, jit=.5, glow=.5, w=.36); s.dot(12.4, 8.2, 2.2, 'ffffff'); [s.dot(5 + i * 1.3, 4 + (i * 7) % 5, .32, 'ffb050') for i in range(5)]; return s
def c45(N):  # star string
    s = N('b', seed=55); P = [(-1, 5), (6, 11), (13, 14.4), (20, 14.6), (28, 11.4), (37, 4)]; s.li(P, .28, ('4070d0', 'b0d8ff', '4070d0'))
    for i, (x, y) in enumerate(((3, 8.6), (9.4, 13), (16.4, 15), (23.4, 13.8), (30.4, 10))): r = 4.2 + (i % 2) * 1.2; [s.li([(x - math.cos(a) * r, y - math.sin(a) * r), (x + math.cos(a) * r, y + math.sin(a) * r)], lambda t: .72 * math.sin(t * PI) ** 2.4 + .06, ('3080f0', 'ffffff', '3080f0')) for a in (0, PI / 2)]; s.glow(x, y, 5, '40a0ff', .45); s.dot(x, y, 1.1, 'ffffff')
    return s
def c46(N):  # dandelion clock
    s = N('b', hz=0, seed=56, town=False); s.st([(17, 33), (18, 24), (17, 15)], .7, ('1c5040', '60b070')); s.glow(17, 12.4, 12, '80b0ff', .5)
    for i in range(30): a = i * 2.4; r = 9.4 * math.sqrt((i + 4) / 34); x, y = 17 + math.cos(a) * r, 12.4 + math.sin(a) * r * .95; s.li([(17, 12.4), (x, y)], .13, ('8098d0', 'c8d8ff')); [s.li([(x, y), (x + math.cos(a + q) * 1.7, y + math.sin(a + q) * 1.7)], .15, ('ffffff', 'b0d0ff')) for q in (-.8, 0, .8)]; s.dot(x, y, .42, 'ffffff')
    s.bl(17, 12.4, 1.7, 1.7, ('705030', 'e0c080')); [(s.li([(x, y), (x + 1.4, y + 2)], .15, ('ffffff', 'a0a0c0')), [s.li([(x, y), (x + q, y - 1.5)], .17, ('ffffff', 'c0d8ff')) for q in (-1.2, 0, 1.2)]) for x, y in ((30, 6), (33, 14), (28.6, 22))]; return s
def c47(N):  # honeysuckle
    s = N('g', hz=0, seed=57); s.st([(-1, 28), (9, 23), (15, 14), (26, 7), (37, 4)], .8, ('2c4828', '78a050')); [s.po([(x, y), (x + dx, y + dy - 2.4), (x + dx * 2, y + dy * 2), (x + dx, y + dy + 2)], ('90d070', '204c30'), True, ((x, y - 3), (x, y + 4))) for x, y, dx, dy in ((5, 25, -2, -3.6), (13, 17, -4, -1), (27, 6.6, 3.4, 2.4), (20, 10, -2, -3.6))]; s.glow(20, 17, 14, 'ffa030', .5)
    for x, y, a0 in ((17, 14, 1.3), (27, 11, 1.1), (11, 23, .6)):
        for k in range(4): a = a0 + (k - 1.5) * .42; e = (x + math.cos(a) * 8.6, y + math.sin(a) * 8.6); s.st([(x, y), (x + math.cos(a) * 5, y + math.sin(a) * 5), e], lambda t: .5 + .9 * t, ('f08030', 'ffd060', 'fff4c0')); [s.st([e, (e[0] + math.cos(a + q) * 2.6, e[1] + math.sin(a + q) * 2.6)], lambda t: .75 * (1 - t) + .1, ('fff4c0', 'ffffff')) for q in (-1.2, -.4, 1)]; s.dot(e[0] + math.cos(a) * 2.4, e[1] + math.sin(a) * 2.4, .36, 'ffd050')
    return s
def c48(N):  # fireflies in a jar of night
    s = N('n', hz=26, seed=58, town=False)
    for i in range(26): x = -1 + i * 1.5; h = 5 + s.R.random() * 8; s.st([(x, 27), (x + s.R.uniform(-1, 1), 27 - h * .6), (x + s.R.uniform(-3, 3), 27 - h)], lambda t: .55 * (1 - t) + .08, ('0c2028', '2c5c48'))
    for x, y, r in ((8, 9, 1.4), (17, 14, 1.7), (27, 7, 1.5), (31, 17, 1.2), (12, 20, 1.1), (22, 21, 1.3), (3.6, 16, .9), (20, 4.6, 1)): s.glow(x, y, 5.4, 'c0f040', .75); s.dot(x, y, r, 'e0ff80'); s.dot(x, y, r * .5, 'ffffff'); s.li([(x - r * 1.3, y - r), (x + r * 1.3, y - r * 1.4)], .2, ('90b060', 'f0ffc0'))
    return s
def c49(N):  # long breath: a wind spirit, cheeks full, blowing
    s = N('b', hz=0, seed=59); s.glow(8, 14, 13, '70c0ff', .35); M = ('183070', '4c80d0', 'a8e0ff', 'ffffff'); s.hair(7, 15, 6, PI * .45, PI * 1.72, 25, 7.6, 2, M, None, .8, .4); s.bl(8, 15.4, 8, 8, ('102050', '3c68b8', '90d0ff', 'f0ffff'), edge='ffffff'); [s.swirl(x, y, r, a, 1.6, 1.1, M[1:], None, q) for x, y, r, a, q in ((3, 7, 3.4, 0, 1), (9, 5, 3, 1, -1), (2.6, 23, 3.2, 2, 1))]
    s.slit(5, 13.4, -1, 2.2, 'd0ffff', .7, 1.2); s.slit(11, 13.2, 1, 2.4, 'd0ffff', .7, 1.3); s.bl(11.6, 18, 2.6, 2.3, ('4c80d0', 'c8f0ff', 'ffffff')); s.bl(15.6, 17.4, 1.7, 1.9, ('081030', '183070')); s.st([(15, 15.4), (17.2, 17.4), (15, 19.6)], .6, ('a8e0ff', 'ffffff', 'a8e0ff'))
    for i in range(11): u = (i - 5) / 5; s.li([(17, 17.4 + u), (24, 17 + u * 5 + sin(i * 2) * .8), (31, 16 + u * 10 + cos(i * 1.7) * 1.4), (38, 13 + u * 13)], lambda t: .75 * sin(min(1, t + .12) * PI * .9) + .1, ('ffffff', 'a0e8ff', '3c80d0') if i % 2 else ('c0f0ff', '60b0f0', '2858a8'))
    s.swirl(29, 8.6, 3.6, 0, 1.3, .8, ('60b0f0', 'ffffff')); s.swirl(30, 26, 3, 2, 1.2, .7, ('60b0f0', 'ffffff'), None, -1); return s
def c50(N):  # cascade: a fall of light in steps
    s = N('g', hz=26, seed=60); s.glow(18, 12, 17, 'ffa030', .5)
    for r, y, n, f in ((4.6, 3.4, 9, 7), (9.4, 9, 15, 7.6), (15, 15, 22, 10)): willow(s, 18, y, r, n, GOLD, f, .4, int(r))
    [s.dot(18, y, 1.3, 'ffffff') for y in (2.8, 8.4, 14.4)]; return s
def c51(N):  # afterglow: embers over a sleeping bank
    s = N('r', hz=22, seed=61); s.glow(18, 21, 20, 'ff6030', .8); s.bl(18, 22, 6.4, 6.4, ('e84830', 'ffb050', 'fff0b0'), lx=0, ly=-.4)
    for i in range(30): x, y = s.R.random() * 36, s.R.random() * 19; s.dot(x, y, .3 + .35 * s.R.random(), s.R.choice(('ff7038', 'ffb050', 'ffe0a0', 'e04040'))); i % 3 or s.li([(x, y), (x + .3, y - 3)], lambda t: .22 * (1 - t) + .03, ('ff9040', '903040'))
    s.po([(-1, 22), (-1, 19), (8, 20.4), (13, 22)], ('4c2040', '200c28'), True, ((4, 19), (4, 22))); s.po([(23, 22), (30, 19.4), (37, 20), (37, 22)], ('4c2040', '200c28'), True, ((30, 19), (30, 22))); return s
def c52(N):  # fog lamp on a post
    s = N('v', hz=0, seed=62); s.smoke(8, 24, 9, .9, seed=2); s.st([(18, 33), (18, 19)], 1.1, ('302038', '80688c')); s.glow(18, 12, 16, 'ffb040', 1); s.po([(12.6, 18.4), (23.4, 18.4), (25, 7.6), (11, 7.6)], ('fff8d0', 'ffb038'), grad=((18, 8), (18, 19))); [s.st([(x0, 7.6), (x1, 18.4)], .55, ('3c2838', '3c2838'), round_=0) for x0, x1 in ((11, 12.6), (25, 23.4), (18, 18))]; s.po([(9, 8), (18, 1.6), (27, 8)], ('7c5470', '2c1a34'), grad=((14, 3), (22, 8))); s.st([(12, 18.8), (24, 18.8)], .8, ('7c5470', '3c2838')); s.dot(18, 13, 2.8, 'ffffff')
    s.smoke(30, 22, 8.4, .85, seed=7); s.smoke(4, 10, 5, .5, seed=8); return s
def foxhead(s, x, y, k, c, eye='ffc040'):                                      # a fox's face in fur
    for q in (-1, 1): X = lambda u: x + q * u * k; s.po([(X(1.4), y - 2.4 * k), (X(4.4), y - 8 * k), (X(6.2), y - 1 * k)], (c[2], c[1], c[0]), False, ((x, y - 8 * k), (x, y - k))); s.po([(X(3), y - 3 * k), (X(4.4), y - 6.2 * k), (X(5.2), y - 2 * k)], '28081c')
    s.fur(x, y, 5.4 * k, 4 * k, 60, PI / 2, 2.6 * k, .7 * k, c, .9); s.po([(x - 5.4 * k, y + .6 * k), (x, y + .4 * k), (x + 5.4 * k, y + .6 * k), (x + 2 * k, y + 4.6 * k), (x, y + 6 * k), (x - 2 * k, y + 4.6 * k)], ('ffffff', 'ffe8d8', 'b89098'), True, ((x, y), (x, y + 6 * k))); [s.slit(x + q * 2.7 * k, y + .2 * k, q, 1.9 * k, eye, .8, 1.2 * k) for q in (-1, 1)]; s.bl(x, y + 5 * k, .9 * k, .7 * k, ('100410', '604050'))
def c53(N):  # fox fire
    s = N('b', hz=0, seed=63); s.glow(18, 10, 17, '3070ff', .6); F = ('701c10', 'd05018', 'ffa040', 'ffe8b0')
    [s.fe(23, 28, a, l, 2.2, ('902810', 'f07828', 'ffc870', 'ffffff'), .3, ('ffe0a0', 'ffffff')) for a, l in ((-.1, 11), (-.35, 12.4), (-.6, 13), (-.85, 12.4), (-1.1, 11))]; s.fur(17, 28, 6, 4.4, 60, PI / 2, 3.4, .9, F, .5); s.fur(17, 28.6, 2.6, 3, 24, PI / 2, 2.6, .7, ('d0a090', 'ffffff', 'ffffff'), .4); foxhead(s, 17, 19.6, 1.15, F, '80f0ff')
    for x, y, h in ((5.4, 13, 10), (18, 8.4, 9), (30.6, 12.4, 10)): [s.st([(x + u * .8, y), (x + u * (2.6 - abs(u) * .4), y - h * .32), (x + u * .7 + .5, y - h * (1 - abs(u) * .42))], lambda t: 1.15 * sin(min(1, t * .8 + .25) * PI) ** .8 + .06, ('ffffff', 'a0f0ff', '3890ff', '1848c0'), None, round_=.2) for u in (-1, 1, -.5, .5, 0)]; s.glow(x, y - 3, 6, '60c0ff', .25)
    return s
def c54(N):  # black rain
    s = N('v', hz=26, seed=64); s.smoke(9, 6, 10, 1, ('100c1c', '342c48', '6c6088'), seed=3); s.smoke(26, 5, 11, 1, ('100c1c', '342c48', '6c6088'), seed=5)
    for i in range(24): x = s.R.random() * 37; y = 11 + s.R.random() * 10; l = 2.4 + s.R.random() * 3; s.st([(x, y), (x - l * .2, y + l)], lambda t: .2 + .36 * t, ('0c0814', '2c2440')); i % 3 or s.dot(x - l * .2, y + l, .34, 'b080ff')
    s.li([(20, 9), (17, 14), (20.4, 15), (17.4, 21)], lambda t: .55 * (1 - t * .5), ('ffffff', 'c090ff', '8040e0')); s.glow(19, 14, 8, 'a060ff', .5); return s
def c55(N):  # nightfall: a great curtain coming down
    s = N('r', hz=25, seed=65); s.glow(18, 24, 18, 'ff7040', .6)
    for i in range(9): x = i * 4.6 - .4; s.st([(x, -2), (x + .7 * math.sin(i), 7), (x, 14.4 + 2.4 * math.sin(i * 1.3 + 1))], 2.8, ('0c0820', '241c50', '4c3c88'), light=(-1, 0), round_=.8)
    s.li([(-1, 16), *[(i * 4.6 - .4, 16.6 + 2.4 * math.sin(i * 1.3 + 1)) for i in range(9)], (37, 16)], .4, ('9070d0', 'e0c8ff', '9070d0')); [s.dot(s.R.random() * 36, s.R.random() * 13, .36, s.R.choice(('ffffff', 'b0c0ff', 'ffe8a0'))) for _ in range(17)]; return s
def c56(N):  # owl eyes: feathers on feathers, two lamps
    s = N('v', hz=0, seed=66); F = ('140c24', '443060', '8c70a8', 'd8c0e8')
    for j in range(5): [s.fe(18 + (i - 4) * 3.2 + (j % 2) * 1.6, 17 + j * 3.6, PI / 2 + (i - 4) * .04, 6, 1.7, ('d8c0a0', '8c6878', '3c2848') if (i + j) % 4 == 0 else F, 0) for i in range(9)]
    for q in (-1, 1): [s.fe(18 + q * (5.4 + k * 1.2), 7.6 + k * .4, -PI / 2 + q * (.5 + k * .16), 9 - k * 1.1, 1.1, F, .15 * q) for k in range(5)]
    for q in (-1, 1):
        x = 18 + q * 6.6; [s.fe(x + cos(a) * 3.4, 13 + sin(a) * 3.4, a, 4.6, 1, ('3c2848', 'a08098', 'f0dcd0'), .08) for a in np.arange(20) * PI / 10]; s.glow(x, 13, 8, 'ffb020', .3); s.bl(x, 13, 4.6, 4.6, ('a03c08', 'ff9818', 'ffe050', 'ffffb0'), lx=0, ly=.4, edge='fff0a0', tex=lambda u, v: 1 - .25 * (np.sin(np.arctan2(v, u) * 16) > .4)); s.bl(x - q * .4, 13, 1.9, 2.7, ('080410', '080410')); s.bl(x - 1.3, 11.4, .9, .8, ('ffffff', 'ffffff'))
        [s.fe(18 + q * (1 + k), 9.6 - k * .5, (-.42 if q > 0 else PI + .42), 8.4 - k * .4, .8, F, 0, ('c0a8d8', 'f0e0ff') if k == 2 else None) for k in range(3)]
    s.po([(16, 14), (18, 13), (20, 14), (18.4, 20)], ('fff0b0', 'c07828', '4c2410'), True, ((16, 13), (20, 20))); return s
def shell(s, x, y, r, c, band=('8c4c10', 'fff0a0', '8c4c10')): s.bl(x, y, r, r, c, edge=c[3], tex=lambda u, v: 1.02 - .22 * (np.sin(np.arctan2(v + .4, u) * 9 + np.hypot(u, v) * 3) > .6)); s.st([(x - r * .97, y + r * .16), (x, y + r * .48), (x + r * .97, y + r * .16)], r * .13, band, round_=.8, tex=lambda t, v, w: 1 - .35 * ((t * 16 + v * .5) % 1 > .62)); s.st([(x - r * .1, y - r * .98), (x - r * .32, y), (x - r * .06, y + r * .98)], r * .11, band, round_=.8, tex=lambda t, v, w: 1 - .35 * ((t * 16 + v * .5) % 1 > .62)); s.st([(x - r * .72, y - r * .2), (x - r * .4, y - r * .66)], lambda t: r * .13 * sin(t * PI) + .05, ('ffffff', 'ffffff'), round_=0)
def c58(N):  # last coin
    s = N('g', hz=0, seed=68); s.glow(18, 15, 17, 'ffb030', .8); s.po([(-1, 33), (4, 25), (12, 22.6), (24, 23.4), (32, 26), (37, 33)], ('f0b890', '8c4c40'), True, ((18, 22), (18, 33))); [s.st([(8 + k * 5, 30), (9.4 + k * 4.6, 25 - (k % 3 > 0))], 1.9, ('b87058', 'ffd0b0')) for k in range(5)]
    s.bl(18, 14, 9.4, 9.4, ('8c4c08', 'f0b020', 'ffe878', 'fffff0'), edge='fffbd0'); s.bl(18, 14, 7.2, 7.2, ('b87010', 'ffc838', 'fff4a0')); s.po([(15.4, 11.4), (20.6, 11.4), (20.6, 16.6), (15.4, 16.6)], '502010'); [s.st([(18 + math.cos(a) * 5, 14 + math.sin(a) * 5), (18 + math.cos(a) * 6.4, 14 + math.sin(a) * 6.4)], .6, ('a05c08', 'a05c08'), round_=0) for a in np.arange(4) * PI / 2]; [s.li([(x - r, y), (x + r, y)], lambda t: .4 * math.sin(t * PI) + .04, ('ffd060', 'ffffff', 'ffd060')) or s.li([(x, y - r), (x, y + r)], lambda t: .4 * math.sin(t * PI) + .04, ('ffd060', 'ffffff', 'ffd060')) for x, y, r in ((27, 6, 3.4), (7, 9, 2.2))]; return s
def c59(N):  # countdown: a clock of light
    s = N('b', seed=69); s.glow(18, 12.6, 14, '3080ff', .6); ring_(s, 18, 12.6, 11, .55, ('2868e0', '90d8ff', '2868e0')); [s.dot(18 + math.sin(a) * 11, 12.6 - math.cos(a) * 11, 1.2 if k % 3 == 0 else .65, 'ffffff' if k % 3 == 0 else '90e0ff') for k, a in enumerate(np.arange(12) * PI / 6)]
    s.li([(18, 12.6), (18, 4.4)], lambda t: .85 * (1 - t * .5), GOLD); s.li([(18, 12.6), (23.4, 9.4)], lambda t: .95 * (1 - t * .5), GOLD); s.dot(18, 12.6, 1.4, 'fff8d0'); s.burst(18, 3.6, 3, 8, GOLD, 0, u0=.1, glow=.3, heads=.35); return s
def c60(N):  # grand finale: the whole sky at once
    s = N('r', seed=70)
    for x, y, r, n, c in ((5, 14, 5.6, 12, BLUE), (31, 15, 6, 13, VIO), (10, 6.6, 6, 13, GOLD), (27, 6, 6.4, 14, RED), (18, 12, 9.6, 22, GOLD)): s.burst(x, y, r, n, c, .5, u0=.25, glow=.36, heads=.42)
    s.burst(18, 12, 5.6, 14, RED, .2, u0=.2, ph=.5, glow=.2); s.dot(18, 12, 1.8, 'ffffff'); [s.li([(x0, 25), (x1, y1)], lambda t: .3 * (1 - t) + .06, ('ffb060', '803040')) for x0, x1, y1 in ((8, 5, 19), (14, 11, 13), (18, 18, 21), (23, 26, 13), (28, 31, 20))]; return s
def c61(N):  # king of shells: a face of lacquer under a burning crown
    s = N('v', hz=0, seed=71); s.glow(18, 14, 18, 'ffb040', .45); [s.li([(18 + cos(a) * 13, 18 + sin(a) * 12), (18 + cos(a) * 19, 18 + sin(a) * 17)], (.7, .1), ('ffd080', 'ff9040')) for a in np.arange(18) * PI / 9]; s.hair(18, 21, 8, PI * .02, PI * .98, 21, 6, 1.7, ('280848', '7028b0', 'd070f0', 'ffe0ff'), None, .3); shell(s, 18, 20, 9.6, ('200640', '7020b8', 'c060f0', 'ffd8ff'))
    s.flames(18, 9, 9, 7, 9, 1.5, FIRE, jit=.4); s.po([(8, 13.6), (6, 2.6), (12, 7.6), (18, .4), (24, 7.6), (30, 2.6), (28, 13.6), (18, 15.4)], ('fffbc0', 'f0b030', '8c4810', '4c2008'), False, ((10, 1), (26, 16))); s.st([(8, 13), (18, 14.8), (28, 13)], 1, ('a06018', 'fff8b0', 'a06018'), round_=.9); [s.bl(x, y, r, r, c) for x, y, r, c in ((6, 2.6, 1.2, ('901030', 'ff6070', 'ffffff')), (18, .9, 1.3, ('1048a0', '60c8ff', 'ffffff')), (30, 2.6, 1.2, ('901030', 'ff6070', 'ffffff')), (18, 10, 1.7, ('901030', 'ff6070', 'ffffff')), (12.6, 10.8, 1, ('087048', '70f0b0')), (23.4, 10.8, 1, ('087048', '70f0b0')))]
    [s.slit(18 + q * 4.2, 19.4, q, 3.2, 'ffe060', .8, 1.5) for q in (-1, 1)]; return s
def c62(N):  # dry cellar: shells on shelves
    s = N('w', hz=0, seed=72); s.po([(-1, -1), (37, -1), (37, 33), (-1, 33)], ('6c4838', '2c1a1c'), grad=((18, 0), (18, 33))); s.po([(3, 33), (3, 11), (10, 3.6), (18, 1.6), (26, 3.6), (33, 11), (33, 33)], ('30181c', '140a10'), grad=((18, 2), (18, 33))); s.over(18, 6, 15, 'ff9030', .5)
    for y in (15.4, 28): s.st([(3, y + 1), (33, y + 1)], .9, ('b87848', '704028')); [s.bl(x, y - 4, 4, 4, c, edge='ffe0b0') or s.st([(x - 3.8, y - 3.6), (x, y - 2.6), (x + 3.8, y - 3.6)], .55, ('e0a040', 'fff0a0', 'e0a040')) for x, c in zip((8, 18, 28), ((('601020', 'd83840', 'ff9878'), ('604010', 'e0a030', 'fff0a0'), ('102860', '3878d8', 'a0e0ff')) if y < 20 else (('102860', '3878d8', 'a0e0ff'), ('601020', 'd83840', 'ff9878'), ('401860', '9050d0', 'e0b0ff'))))]
    s.lamp(18, 5.6, 2.2, 2.7, g=.5); return s
def c65(N):  # mockingbird, feather by feather
    s = N('v', hz=0, seed=75); s.glow(16, 14, 17, 'ffd890', .5); s.bl(17, 13, 12.4, 12.4, ('e8b878', 'fff0c0', 'fffbe8'), lx=0, ly=0); W_ = ('100c30', '34347c', '7c88d0', 'e0ecff'); s.st([(-1, 28), (12, 25.6), (24, 25.8), (37, 22)], (1.4, .8), ('301818', '7c4830', '4c2820'), ('d09868', 'ffd0a0'), light=(0, -1), tex=lambda t, v, w: 1 - .3 * (np.sin(t * 19 + v * 5) > .5)); [s.fe(x, y, a, 4.4, 1.3, ('184828', '40a058', 'c0f0a0')) for x, y, a in ((28, 24.4, -.8), (31, 23.6, -1.7), (30, 24, .7), (4, 27.2, -1.9))]
    [s.fe(8, 20.4, PI * (.78 - k * .05), 13 - k * .7, 1.1, W_, .1) for k in range(5)]; s.fur(14, 17, 7, 5.6, 70, PI * .62, 3.4, .7, ('30306c', '7880c0', 'd0dcff'), .3); [s.fe(16.4 - k * .8, 13 + k * 1.1, PI * (.83 - k * .035), 12 - k, 1.25, W_ if k % 2 else ('0c0824', '241c58', '5058a8', 'b0c0f8'), .12) for k in range(6)]
    s.fur(20.4, 9.4, 4.2, 4, 46, PI * .8, 2.2, .6, ('30306c', '8088c8', 'e0e8ff'), .4); s.po([(23.6, 7.6), (30, 5), (24.6, 9.6)], ('fff0b0', 'c07828'), False, ((25, 5), (25, 10))); s.po([(24, 10), (29, 12), (23.4, 12)], ('e0a040', '7c3c18'), False, ((25, 10), (25, 12))); s.st([(18, 7.8), (24.4, 8)], .8, ('181438', '30306c'), round_=0); s.slit(21.6, 8.6, 1, 1.8, 'ffd040', .6, 1.3); [s.st([(x, 22), (x + .4, 25.6)], .5, ('8c5030', 'ffc080')) for x in (14, 17)]
    [(s.bl(x, y, 1.4, 1.1, ('ffd070', 'fffbe0')), s.li([(x + 1.2, y), (x + 1.2, y - 5), (x + 3.4, y - 3.6)], .4, ('ffe8a0', 'ffffff'))) for x, y in ((31, 9.4), (27.6, 18))]; return s
def c66(N):  # hall of mirrors
    s = N('v', hz=0, seed=76)
    for k, (w, h) in enumerate(((17, 16), (12.4, 11.8), (8.6, 8.2), (5.4, 5.2))): s.po([(18 - w, 15.6 - h), (18 + w, 15.6 - h), (18 + w, 15.6 + h), (18 - w, 15.6 + h)], (('ffe090', 'a86020') if k % 2 == 0 else ('d8c8ff', '6848a0')), grad=((18 - w, 15 - h), (18 + w, 15 + h))); q = .84; s.po([(18 - w * q, 15.6 - h * q), (18 + w * q, 15.6 - h * q), (18 + w * q, 15.6 + h * q), (18 - w * q, 15.6 + h * q)], ('283078', '100c30'), grad=((18, 0), (18, 31)))
    for x, y, r in ((18, 15.6, 3.8), (7.4, 8, 3), (28.6, 23.4, 3), (28.6, 8, 2.4), (7.4, 23.4, 2.4)): s.burst(x, y, r, 10, ('3888d8', '60e0d0', 'd0fff0', 'ffffff'), 0, u0=.15, glow=.3, heads=.34); s.dot(x, y, .8, 'ffffff')
    return s
def c67(N):  # full moon over the water
    s = N('n', hz=22, seed=77, town=False); s.glow(18, 11.6, 17, 'c0c0ff', .8); s.bl(18, 11.6, 9.8, 9.6, ('a8a0c8', 'f4ecd8', 'fffff4'), lx=-.2, ly=-.2); [s.bl(x, y, r, r * .8, ('c8bcd0', 'd8ccd8')) for x, y, r in ((14.4, 8.6, 2), (21.6, 13.4, 2.6), (15.6, 15.6, 1.4), (21, 7, 1.1))]
    s.po([(-1, 22), (4, 19.4), (10, 22)], '141034', True); s.po([(27, 22), (33, 18.6), (37, 20), (37, 22)], '141034', True); [s.li([(x, y), (x + 5, y - .6), (x + 9, y + .3)], lambda t: .32 * math.sin(t * PI) + .04, ('6060a0', 'd0d0ff', '6060a0')) for x, y in ((-1, 7), (27, 13.6))]; return s
def c68(N):  # red opera: painted, feathered, furious
    s = N('r', hz=0, seed=78); s.glow(18, 14, 18, 'ff4040', .4); [[s.fe(18 + q * (5 + k * 1.3), 7 + k * .6, -PI / 2 + q * (.16 + k * .24), 10 - k * .6, 1.2, ('480418', 'b81830', 'ff6840', 'ffd890'), .15 * q) for k in range(6)] for q in (-1, 1)]
    s.hair(18, 21, 6, 0, PI, 23, 8, 1.4, ('280818', '801830', 'e05050', 'ffc0a0'), None, .3); s.po([(18, 30), (12, 26), (8, 19), (8, 10.4), (12.4, 6), (18, 5), (23.6, 6), (28, 10.4), (28, 19), (24, 26)], ('ffffff', 'fff0e8', 'd0a0a8', '703850'), True, ((12, 6), (25, 29))); s.st([(8.4, 7.4), (18, 4.6), (27.6, 7.4)], 1.3, ('a06018', 'fff0a0', 'a06018'), round_=.9); [s.bl(18 + k * 4, 5 + abs(k) * .6, 1.1, 1.1, ('901030', 'ff6070', 'ffffff')) for k in (-2, -1, 0, 1, 2)]
    for q in (-1, 1):
        X = lambda x: 18 + q * x; s.po([(X(1.4), 15), (X(3.6), 10.6), (X(9.8), 7.6), (X(9.4), 13), (X(8), 18.6), (X(4), 18)], ('ff5048', 'b81430', '600820'), True, ((18, 8), (18, 19))); s.slit(X(5.2), 14.6, q, 3.8, 'fff0a0', .5, 1.6); s.st([(X(1.4), 11.6), (X(4), 8.8), (X(9), 5.8)], lambda t: 1.1 * sin(t * PI) ** .6 + .1, ('180410', '180410'), round_=0); s.swirl(X(5.6), 21.6, 2, PI * .5, 1, .7, ('b01030', 'ff6058'), None, q)
    s.po([(18, 8), (19.6, 12), (18, 17), (16.4, 12)], ('ffe070', 'd03020'), True, ((18, 8), (18, 17))); s.st([(16.4, 20.4), (18, 21.2), (19.6, 20.4)], .4, ('a06070', 'a06070'), round_=0); s.po([(14.6, 24), (18, 23), (21.4, 24), (18, 27)], '30040c', True); s.st([(14.4, 24), (18, 22.8), (21.6, 24)], .6, ('ff4050', 'ffa0a0', 'ff4050')); s.st([(15.6, 25.4), (18, 26.8), (20.4, 25.4)], .6, ('d01838', 'ff6070', 'd01838')); return s
def c69(N):  # blue tide: a great wave
    s = N('b', hz=0, seed=79); s.po([(-1, 33), (-1, 18), (5, 8), (14, 2.6), (24, 4), (29, 9.4), (28.4, 14), (24, 11), (19, 11.4), (16.4, 16), (19, 23), (27, 28), (37, 29), (37, 33)], ('a0e8ff', '2c80e0', '0c2470'), True, ((10, 3), (20, 32)))
    for k in range(5): s.li([(1 + k * 2.2, 31 - k * .6), (3 + k * 2.2, 18 - k * 1.4), (10 + k * 1.8, 7.6 + k * .6), (20 + k * .8, 6 + k * .9)], lambda t: .34 * math.sin(t * PI) + .05, ('1c50b0', '80d8ff', 'ffffff'))
    for i in range(24): t = i / 23; x, y = 12 + 17 * t, 3.4 + 9 * t ** 2.2; s.dot(x + s.R.uniform(-1, 1.6), y + s.R.uniform(-1.6, 1.4), .5 + .5 * s.R.random(), s.R.choice(('ffffff', 'd0f4ff', '90e0ff')))
    [s.li([(29 + k * .4, 13 + k), (28 + k, 17 + k * 2)], lambda t: .6 * (1 - t) + .08, ('ffffff', '90e0ff')) for k in range(3)]; s.burst(31, 6, 3.6, 9, BLUE, 0, u0=.1, glow=.3, heads=.36); s.st([(-1, 31), (12, 29.6), (24, 31.4), (37, 30)], 1, ('c0f0ff', 'ffffff')); return s
def lant(s, x, y, rx, ry, g=.35): s.glow(x, y, rx * 2.6, 'ff8020', g); s.bl(x, y, rx, ry, ('701018', 'e85820', 'ffc048', 'fffbd0'), lx=0, ly=0, tex=lambda u, v: 1.2 - .45 * (np.abs(v * 2.6 % 1 - .5) > .36)); [s.st([(x - rx * .5, y + q * ry), (x + rx * .5, y + q * ry)], .45, ('200818', '8c5040', '200818'), round_=0) for q in (-1, 1)]
def c70(N):  # gold parade: a carved float under a gold roof
    s = N('w', hz=0, seed=80); s.glow(18, 16, 18, 'ffa030', .55); s.po([(9, 12), (27, 12), (26.4, 22), (9.6, 22)], ('300814', '701828'), False, ((0, 12), (0, 22))); [s.st([(x, 11), (x, 22)], .9, ('ff7050', 'a01830', '400818'), ('ffb090', 'ffb090'), light=(-1, 0), round_=.8) for x in (9.6, 15, 21, 26.4)]; [lant(s, x, 15.6, 1.9, 2.4, .25) for x in (12.3, 18, 23.7)]
    for i in range(19): u = (i - 9) / 9; s.st([(18 + u * 2.4, 1.4), (18 + u * 7.6, 6), (18 + u * 15.6, 9.6 + (1 - u * u) * 1.8)], lambda t: .7 + .6 * t, ('fffbc0', 'e8a830', '8c4810') if i % 2 else ('ffe080', 'c07820', '6c3008'), None, light=(-.6, -.6), round_=.8)
    s.st([(1, 8), (9, 11), (18, 12), (27, 11), (35, 8)], .9, ('ffffc8', 'd89028', 'ffffc8'), light=(0, -1), round_=.9); [s.swirl(18 + q * 16, 8, 1.8, PI / 2, 1, .8, ('d89028', 'ffffc8'), None, q) for q in (-1, 1)]; s.bl(18, 1, 1.6, 1.8, ('8c4810', 'ffd850', 'ffffff')); s.flames(18, 0, 3, .6, 2.6, .7, FIRE); [s.st([(18 + q * 15, 9.6), (18 + q * 15, 12)], .2, ('805030', '805030'), round_=0) or lant(s, 18 + q * 15, 14.4, 1.7, 2.2) for q in (-1, 1)]
    s.po([(4.6, 21), (31.4, 21), (33, 27), (3, 27)], ('fff0a0', 'c07820', '5c2408'), False, ((6, 21), (30, 28))); [s.swirl(7 + k * 4.4, 24, 1.9, k, 1.1, .7, ('7c3808', 'ffffd0'), None, 1 if k % 2 else -1) for k in range(6)]; [s.st([(4 - k * .6, 21 + k * 6), (32 + k * .6, 21 + k * 6)], .7, ('ffffc8', 'd89028', 'ffffc8'), round_=.8) for k in (0, 1)]
    for x in (9, 27): s.bl(x, 28.6, 3.4, 3.4, ('381008', 'a05020', 'ffc860'), edge='fff0a0'); [s.st([(x, 28.6), (x + cos(a) * 3, 28.6 + sin(a) * 3)], .4, ('ffe890', '6c2c10')) for a in np.arange(8) * PI / 4]; s.bl(x, 28.6, 1, 1, ('d89028', 'ffffc8'))
    return s
def c71(N):  # rainbow over the town
    s = N('n', hz=25, seed=81); [ring_(s, 18, 25, 21 - k * 2.1, 1.05, (c, c), PI, 2 * PI, .98) for k, c in enumerate(('ff4058', 'ff9838', 'ffe450', '60e078', '48b8ff', 'a870ff'))]; s.glow(18, 18, 16, 'ffd0ff', .22); [s.dot(*q, .7, 'ffffff') for q in ((6, 5), (18, 1.6), (30, 5.4), (18, 18), (12, 20))]; s.burst(18, 18.6, 4, 10, WHITE, 0, u0=.15, glow=.3, heads=.4); return s
def c72(N):  # painted sky: a brush drawing light
    s = N('n', hz=0, seed=82); [s.li([(1, y), (9, y - 4.4), (17, y + 1.4), (24.6, 13.4 + k * .9)], lambda t: 1.15 * math.sin(min(1, t * 1.06 + .12) * PI) ** .6 + .1, c) for k, (y, c) in enumerate(((9, ('ff3050', 'ff8078', 'ffd0c0')), (13.6, ('ffa020', 'ffd860', 'fff4c0')), (18.4, ('2070f0', '60c8ff', 'd0f8ff'))))]; s.glow(12, 12, 12, 'ff80a0', .3)
    s.st([(36, 32), (30, 21.6)], 1.3, ('a02838', 'ff8060', 'ffd090')); s.st([(30.2, 22), (28.4, 19)], 1.7, ('c08830', 'ffe8a0')); s.st([(28.6, 19.4), (26.4, 16.4), (24, 13.4)], lambda t: 2.1 * math.sin((1 - t) * PI * .62) + .1, ('f0e0e8', 'fff0d0', 'ffb060')); [s.dot(*q, r, c) for q, r, c in (((6, 24), 1, 'ff6070'), ((12, 26), .8, 'ffd050'), ((17.6, 24), 1, '50b0ff'), ((26, 5), .7, 'ffffff'), ((32, 9), .6, 'ffe0a0'))]; return s
def c73(N):  # dye house: cloth drying on poles
    s = N('g', hz=0, seed=83); s.st([(-1, 4), (37, 4)], .8, WOOD); [s.st([(x, 4), (x, 33)], .8, WOOD) for x in (2, 34)]
    for x, c, l in ((8, ('7c1030', 'f03850', 'ffa098'), 22), (18, ('84480c', 'ffb828', 'fff0a0'), 25), (28, ('0c2c84', '3090f0', 'b0ecff'), 21)): s.st([(x, 4), (x + .8, 4 + l * .5), (x - .5, 4 + l)], 4.2, c, light=(-1, .1), round_=.5, tex=lambda t, v, w: .84 + .24 * np.sin(v * 7 + t * 5)); [s.bl(x + q * 2.6, 3.6, .7, 1.2, ('b08050', 'ffe0a0')) for q in (-1, 1)]; s.po([(x - 4.4, 4 + l - .6), (x + 3.6, 4 + l - .6), (x + 3, 5.2 + l), (x - 4, 5.2 + l)], c[2])
    [s.bl(x, 31.4, 3.6, 2.2, ('3c2018', '8c5838')) or s.bl(x, 30.6, 3, 1.2, c) for x, c in ((8, ('a01838', 'ff5868')), (18, ('b07010', 'ffd050')), (28, ('1848b0', '60c0ff')))]; return s
def c74(N):  # paper screen with a light behind
    s = N('v', hz=0, seed=84); s.glow(18, 16, 20, 'ffb050', .4)
    for i, (x0, x1, d) in enumerate(((1.6, 9.6, 1.6), (9.6, 18, -1.6), (18, 26.4, 1.6), (26.4, 34.4, -1.6))): y0, y1 = 5 + d * .6, 5 - d * .6; s.po([(x0, y0), (x1, y1), (x1, y1 + 23), (x0, y0 + 23)], ('ffe8b0', 'ffb860') if i % 2 else ('fff8e0', 'ffd890'), grad=((x0, 5), (x1, 28))); [s.st([(x0, y0 + k * 23 / 4), (x1, y1 + k * 23 / 4)], .42, ('6c3828', '6c3828'), round_=0) for k in range(5)]; [s.st([(x, y0 if x < x1 else y1), (x, (y0 if x < x1 else y1) + 24)], .55, ('4c2420', '8c5038'), round_=0) for x in (x0, x1)]
    s.po([(20, 27.6), (20.6, 21), (22.6, 18.4), (24.6, 21), (25.4, 27.6)], 'b87040', True); s.bl(22.7, 16, 2.1, 2.3, ('b87040', 'b87040')); s.st([(24.4, 21), (28, 16), (30.4, 15)], .7, ('b87040', 'b87040'), round_=0); return s
def c75(N):  # powder boat
    s = N('n', hz=22, seed=85); s.glow(22, 12, 11, 'ff9030', .5); s.po([(3, 19), (33, 17.4), (28, 24), (8, 24)], ('c08050', '4c2820'), True, ((16, 17), (18, 24))); s.st([(2, 18.4), (17, 20), (34, 16.4)], .7, ('e0a868', 'ffe0a8')); [barrel(s, x, y, 3.4) for x, y in ((10, 16), (17, 16), (13.6, 10.4))]; s.st([(26, 18), (26.4, 5)], .6, WOOD); s.lamp(26.6, 7.4, 2.4, 3, g=.6); [s.li([(x, 25 + k), (x + 7, 24.6 + k)], lambda t: .3 * math.sin(t * PI) + .04, ('6080c0', 'd0e0ff', '6080c0')) for k, x in enumerate((2, 20, 9))]; return s
def c76(N):  # full house: the crowd, lit by what it is cheering
    s = N('r', hz=0, seed=86); s.burst(8, 7, 7.4, 14, GOLD, .4, glow=.5); s.burst(28, 7.4, 7.8, 15, RED, .4, glow=.5); s.burst(18, 4, 5, 11, BLUE, .4, glow=.3)
    for j, (y0, X, z) in enumerate(((18.6, (3, 11, 18.6, 26, 33.4), 1), (26, (7, 18, 29.4), 1.45))):
        for i, x in enumerate(X):
            c = (('ff9070', 'a02848', '200414'), ('80c0ff', '2050a0', '060c28'), ('ffc868', 'a05818', '280c08'), ('c0a0ff', '5030a0', '100828'))[(i + j * 3) % 4]
            for q in (-1, 1):
                if (i + j) % 2 == 0 or q == 1: s.st([(x + q * 2.2 * z, y0 + 5 * z), (x + q * 3.5 * z, y0 + 1), (x + q * 3 * z, y0 - 3.4 * z)], (.9 * z, .6 * z), (c[2], c[1], c[0]), None, round_=.7); s.bl(x + q * 3 * z, y0 - 4.2 * z, .85 * z, .95 * z, ('a05840', 'ffd0a0', 'ffffff'))
            s.po([(x - 4 * z, y0 + 14), (x - 3.4 * z, y0 + 5 * z), (x, y0 + 3 * z), (x + 3.4 * z, y0 + 5 * z), (x + 4 * z, y0 + 14)], c, True, ((x, y0 + 2 * z), (x, y0 + 9 * z))); s.bl(x, y0, 2 * z, 2.3 * z, ('0c0610', '1c1024', '603048', 'ffb888'), lx=0, ly=-1); s.st([(x - 1.7 * z, y0 - 1.2 * z), (x, y0 - 2.3 * z), (x + 1.7 * z, y0 - 1.2 * z)], .3, ('c07858', 'ffe0b0', 'c07858'), round_=0)
    return s
def c77(N):  # storm lamp in the wind
    s = N('b', hz=0, seed=87); [s.li([(-1, y), (12, y - 2), (25, y + 2.4), (37, y - 1)], lambda t: .4 * math.sin(t * PI) + .05, ('183c68', '70b0e0', '183c68')) for y in (5, 11, 21, 27)]; [s.li([(x, y), (x - 3, y + 4)], .2, ('80b0e0', 'd0e8ff')) for x, y in ((5, 3), (33, 6), (8, 16), (31, 18), (4, 25), (34, 27))]
    s.glow(18, 17, 15, 'ffa030', 1); s.st([(12, 9), (13, 2), (23, 2), (24, 9)], .7, ('505868', 'd0d8e8')); s.st([(12.6, 8.6), (23.4, 8.6)], 1.4, ('404858', 'c0c8d8', '404858')); s.bl(18, 17.6, 7.4, 8, ('d07018', 'ffb840', 'fff0a0'), lx=0, ly=.1, edge='fffbe0'); flame(s, 18, 23, 10.6, 2.4); [s.st([(18 + q * 5, 9.6), (18 + q * 8.4, 17.6), (18 + q * 5.6, 25.6)], .5, ('505868', 'd0d8e8')) for q in (-1, 1)]; s.st([(11, 26.6), (25, 26.6)], 1.8, ('303848', 'a8b0c0', '303848')); s.st([(10, 29.4), (26, 29.4)], 1.2, ('303848', '8088a0')); return s
def c78(N):  # phoenix rising
    s = N('r', hz=0, seed=88); s.glow(18, 14, 20, 'ff7020', .6); F = ('500418', 'c01828', 'ff7020', 'ffe070')
    for q in (-1, 1):
        [s.fe(18 + q * 2.6, 15 + k * .3, (-1.4 + k * .23 if q > 0 else PI + 1.4 - k * .23), 17.6 - abs(k - 3) * .8, 1.15, F if k % 2 else ('38040c', '901020', 'e84018', 'ffb040'), .16 * q) for k in range(9)]; [s.fe(18 + q * 2.4, 15 + k * .4, (-1.2 + k * .34 if q > 0 else PI + 1.2 - k * .34), 9, 1, ('901020', 'f05818', 'ffc040', 'ffffc0'), .14 * q) for k in range(5)]
    for k in (-3, 3, -2, 2, -1, 1, 0): s.st([(18, 19), (18 + k * 1.2, 25), (18 + k * 3.4, 31 - abs(k) * .5)], lambda t: .95 * (1 - t * .5), ('ffd060', 'f05020', '901020') if k % 2 else ('ffffa0', 'ff9028', 'c02018'), None, round_=.6); s.bl(18 + k * 3.4, 30.4 - abs(k) * .6, 1.1, 1.2, ('c02018', 'ffc040', 'ffffd0'))
    s.fur(18, 17, 2.2, 4, 34, PI / 2, 2.6, .6, ('a02018', 'ff8028', 'ffe070', 'ffffd0'), .3); s.st([(18, 14), (17, 10), (18.6, 6.4)], (1.9, 1.2), ('d04818', 'ffa030', 'ffe890'), ('ffffc0', 'ffffff')); [s.fe(17.6, 5, a, 5.6, .5, F, .2) for a in (-2.7, -2.3, -1.9, -1.5)]; s.bl(18.8, 5.6, 2, 1.8, ('d04818', 'ffb038', 'ffffb0')); s.po([(20.4, 4.8), (24, 6.4), (20.2, 7)], ('fff0b0', '8c4818'), False, ((21, 5), (21, 7))); s.bl(19.4, 5.3, .6, .6, '20040c 20040c'.split()); [s.dot(18 + s.R.gauss(0, 10), 14 + s.R.gauss(0, 9), .35, s.R.choice(('ffe080', 'ff9040', 'ffffff'))) for _ in range(18)]; return s
def c79(N):  # sparrows of light
    s = N('r', seed=89); s.glow(18, 12, 15, 'ff5060', .3)
    for i, (x, y, k) in enumerate(((5, 19, .62), (12, 13.6, .78), (20.4, 11, .95), (30, 6, 1.15))):
        for q in (-1, 1): s.li([(x, y), (x + q * 3.2 * k - 1 * k, y - 3.4 * k), (x + q * 5.4 * k - 2.4 * k, y - (1.6 if q > 0 else 4.6) * k)], lambda t: 1.15 * k * math.sin(min(1, t + .2) * PI * .85) + .06, ('ffe0b0', 'ff7068', 'c02048'))
        s.li([(x - 4 * k, y + 1.6 * k), (x, y), (x + 2.4 * k, y - .8 * k)], lambda t: 1.3 * k * math.sin(min(1, t * .8 + .16) * PI) + .1, ('ff5060', 'ffd0a0', 'ffffff')); s.dot(x + 2.3 * k, y - .9 * k, .75 * k, 'ffffff'); s.li([(x - 4 * k, y + 1.6 * k), (x - 9 * k, y + 4.4 * k)], lambda t: .4 * k * (1 - t) + .04, ('ff9050', '802038'))
    return s
# ------------------------------------------------------------------ the show pieces
def trail(s, x, y, a, r, col, droop=0, w=.42, u0=.12, bend=0, head=.5):       # one star's path, dark where it began and lit at its head
    e = lambda u: (x + cos(a + bend * u) * r * u, y + sin(a + bend * u) * r * u + droop * u ** 2.2); s.li([e(u0), e((u0 + 1) / 2), e(1)], lambda t: w * (.25 + .85 * t), col); head and s.dot(*e(1), head, 'fffbe8')
def c13(N):  # dragon eggs: a gold break whose every star splits into crackle
    s = N('g', seed=15); R = s.R; s.glow(18, 11, 15, 'ff9030', .6)
    for i in range(13): a = i * 2 * PI / 13 + .1; r = R.uniform(9.4, 12); trail(s, 18, 11, a, r, ('581808', 'c05010', 'ffb030'), 1.4, .36, .2, 0, 0); x, y = 18 + cos(a) * r, 11 + sin(a) * r + 1.4; [s.li([(x, y), (x + cos(b) * 2, y + sin(b) * 2)], (.34, .1), ('ffffff', 'ffd060')) for b in np.arange(6) * PI / 3 + i]; s.dot(x, y, .6, 'ffffff'); [s.dot(x + R.gauss(0, 1.7), y + R.gauss(0, 1.7), .3, R.choice(('ffe080', 'ffffff', 'ff9040'))) for _ in range(5)]
    s.dot(18, 11, 1.7, 'ffffff'); s.smoke(6, 19, 5, .5); return s
def c57(N):  # chrysanthemum: the great one, hundreds of fine trails
    s = N('w', seed=67); s.glow(18, 12, 17, 'ff8030', .75)
    for r, n, c, w, ph in ((14.6, 38, ('681008', 'd83818', 'ff9038', 'ffe8a0'), .3, 0), (11, 30, ('902008', 'f07020', 'ffc850', 'fffbd0'), .3, .5), (7, 20, ('c05010', 'ffb840', 'fff4b0', 'ffffff'), .3, 0)): [trail(s, 18, 12, (i + ph) * 2 * PI / n, r * (1 + .05 * (i % 2)), c, 1.6, w * 1.25, .1, .1, .34 if r > 9 else 0) for i in range(n)]
    s.dot(18, 12, 2.2, 'ffffff'); return s
def c63(N):  # strobe: hard white flashes, a cross of light in each
    s = N('n', seed=73); s.glow(18, 12, 15, '4060d0', .35); R = s.R
    for i, (x, y, r) in enumerate(((18, 11, 8), (7, 7, 4.6), (29, 6.4, 5), (7, 17.4, 3.8), (28.4, 17, 4.2), (18, 2.6, 2.3), (13, 20, 1.9), (33, 11.4, 1.8), (2.6, 12, 1.8))): s.glow(x, y, r * .7, '80a0ff', .25); [s.li([(x - cos(a) * r * k, y - sin(a) * r * k), (x, y), (x + cos(a) * r * k, y + sin(a) * r * k)], lambda t: .5 * sin(t * PI) ** 3 + .08, ('4070ff', 'ffffff', '4070ff')) for a, k in ((0, 1), (PI / 2, 1), (PI / 4, .5), (-PI / 4, .5))]; s.dot(x, y, r * .17, 'ffffff')
    [s.dot(R.uniform(2, 34), R.uniform(1, 22), .3, 'c0d8ff') for _ in range(26)]; return s
def c64(N):  # glitter: a slow gold curtain of sparks round a pink heart
    s = N('v', seed=74); R = s.R; s.glow(18, 11, 15, 'ffb040', .5); s.burst(18, 10.6, 7.4, 16, ('901858', 'ff5090', 'ffb0c8', 'ffffff'), .5, u0=.2, heads=.45)
    for i in range(150): a, r = R.uniform(0, 2 * PI), 5 + 10 * R.random() ** .7; x, y = 18 + cos(a) * r, 11 + sin(a) * r * .8 + r * r * .02; s.dot(x, y, R.choice((.25, .3, .5)), R.choice(('fff8c0', 'ffd050', 'ff9830', 'ffffff'))); r > 11 and i % 3 == 0 and s.li([(x, y - 1.8), (x, y)], (.1, .3), ('a05010', 'ffe080'))
    s.dot(18, 10.6, 1.5, 'ffffff'); return s
def c80(N):  # crossette: every star breaks into four
    s = N('b', seed=90); s.glow(18, 11.4, 15, '3080ff', .5); C2 = ('ffffff', '80f0ff', '2868e8')
    for i in range(8):
        a = i * PI / 4 + .2; r = 10.4; trail(s, 18, 11.4, a, r, ('102880', '3070e8', '80d0ff'), 0, .42, .1, 0, 0); x, y = 18 + cos(a) * r, 11.4 + sin(a) * r * .92; [s.li([(x, y), (x + cos(a + b) * 4, y + sin(a + b) * 4)], (.62, .14), C2) for b in (PI / 4, -PI / 4, PI * .75, -PI * .75)]; s.dot(x, y, .8, 'ffffff')
    s.dot(18, 11.4, 1.5, 'ffffff'); return s
def c81(N):  # kaleidoscope: a rose of mirrors
    s = N('v', hz=0, seed=91); s.glow(18, 16, 19, 'c060ff', .5); [flower(s, 18, 16, r, n, c, w, ph) for r, n, c, w, ph in ((16, 12, ('30107c', '7030e0', 'e080ff'), 1.25, 0), (12.6, 12, ('0c4c90', '30b0f0', 'c0ffff'), 1, .5), (9.6, 12, ('901050', 'ff50a0', 'ffd0e8'), 1, 0), (6, 6, ('a05008', 'ffc030', 'fffbc0'), 1.1, .5))]
    for r, n, c in ((15.4, 12, 'ffe080'), (11.4, 12, 'ffffff'), (7.4, 12, 'a0f0ff')): [s.dot(18 + cos(a) * r, 16 + sin(a) * r * .95, .7, c) for a in (np.arange(n) + (.5 if r > 12 else 0)) * 2 * PI / n]
    s.dot(18, 16, 1.8, 'ffffff'); return s
def c82(N):  # golden palm: thick fronds over a rising trunk
    s = N('g', seed=92); s.glow(18, 9, 15, 'ff9828', .6); s.li([(18.6, 25), (17.4, 17), (18, 9)], (.3, .75), ('903008', 'ffa030', 'fff0b0')); [s.dot(18 + s.R.uniform(-1, 1), y, .3, 'ffd060') for y in range(11, 25)]
    for i, a in enumerate(np.linspace(-PI * 1.08, PI * .08, 8)):
        P = [(18, 9), (18 + cos(a) * 8, 8 + sin(a) * 6), (18 + cos(a) * 14, 9 + sin(a) * 5 + 4.6), (18 + cos(a) * 15.6, 17 + sin(a) * 3)]; s.li(P, lambda t: .62 * sin(min(1, t * .86 + .06) * PI) ** .8 + .06, ('ffd060', 'ffc040', 'f08018', '802008')); [s.dot(P[2][0] + s.R.uniform(-1.4, 1.4), P[2][1] + s.R.uniform(0, 5), .34, s.R.choice(('ffe080', 'ffb040', 'ffffff'))) for _ in range(5)]
    s.dot(18, 8.6, 1.2, 'ffffff'); return s
def c83(N):  # saturn: a red ball with a tilted ring of gold and blue
    s = N('n', seed=93); s.glow(18, 12, 15, 'ff4060', .45); R_ = lambda t, r: (18 + cos(t) * r * cos(.32) - sin(t) * r * .3 * -sin(.32), 12 + cos(t) * r * -sin(.32) + sin(t) * r * .3)
    ring = lambda a0, a1: [s.li([R_(t, r) for t in np.linspace(a0, a1, 25)], w, c) for r, w, c in ((15.6, .5, ('3090ff', 'b0f0ff', '3090ff')), (13.4, .62, ('e07818', 'fff0a0', 'e07818')))]
    ring(PI, 2 * PI); s.burst(18, 12, 8.6, 24, ('8c0828', 'ff3050', 'ffa090', 'fff0e0'), 0, u0=.1, w=.42, heads=.6, glow=.5); s.burst(18, 12, 5, 13, ('c02858', 'ff80a0', 'ffe0e8', 'ffffff'), 0, ph=.5, u0=.1, w=.34, heads=.4, glow=.2); ring(0, PI); [s.dot(*R_(t, 15.6), .5, 'ffffff') for t in np.arange(16) * PI / 8]; s.dot(18, 12, 1.6, 'ffffff'); return s
def c84(N):  # butterfly: two wings of light
    s = N('b', seed=94); s.glow(18, 11, 16, '6080ff', .5)
    for q in (-1, 1):
        for i in range(11): a = -1.15 + i * .13; r = 15.4 - abs(i - 4) * .55; trail(s, 18 + q, 11.6, a if q > 0 else PI - a, r, ('201880', '4060f0', '80d8ff', 'ffffff'), 0, .46, .06, .12 * q, .55)
        for i in range(8): a = .42 + i * .13; trail(s, 18 + q, 12.4, a if q > 0 else PI - a, 10.4 - abs(i - 3) * .6, ('501080', 'b040f0', 'ff90f0', 'ffffff'), 0, .44, .06, -.1 * q, .5)
        s.li([(18, 10), (18 + q * 2, 5), (18 + q * 5, 2.4)], .3, ('ffe080', 'ffffff')); s.dot(18 + q * 5, 2.4, .5); s.dot(18 + q * 9, 7, 1.3, 'ffe890'); s.dot(18 + q * 6.4, 16.4, 1, 'ffe890')
    s.li([(18, 7.4), (18, 18)], lambda t: .9 * sin(t * PI) ** .5, ('ffffff', 'ffe890', 'ffb040')); return s
def c85(N):  # niagara: a curtain of fire falling from a wire into the river
    s = N('n', hz=26, seed=95); R = s.R; s.glow(18, 10, 18, 'ff9040', .3); s.li([(-1, 3), (18, 4.6), (37, 3)], .4, ('fff0b0', 'ffffff', 'fff0b0'))
    for i in range(30): x = i * 1.24 + R.uniform(-.25, .25); y = 4.6 - ((x - 18) / 18) ** 2 * 1.6; h = R.uniform(15, 21); s.li([(x, y), (x + R.uniform(-.3, .3), y + h * .5), (x + R.uniform(-.5, .5), y + h)], (.34, .2), R.choice((('ffe8a0', 'ffb840', 'c06018', '601808'), ('fff0d0', 'e0c8d0', '9080c8', '382868'), ('ffd070', 'f09028', 'a03810', '381018')))); i % 3 == 0 and s.dot(x, y + h * R.uniform(.2, .9), .4, 'ffffff')
    [s.dot(R.uniform(1, 35), R.uniform(22, 27), .34, 'ffe8b0') for _ in range(24)]; return s
def c86(N):  # red heart
    s = N('r', seed=96); H = lambda t, k: (18 + 16 * sin(t) ** 3 * k, 11.4 - (13 * cos(t) - 5 * cos(2 * t) - 2 * cos(3 * t) - cos(4 * t)) * k * .82); s.glow(18, 11, 15, 'ff2858', .65)
    for i in range(34): t = i * 2 * PI / 34; x, y = H(t, .78); s.li([H(t, .3), H(t, .55), (x, y)], (.12, .5), ('700820', 'f02850', 'ff98a0')); s.dot(x, y, .66, 'fff0e8')
    for i in range(20): t = i * 2 * PI / 20; s.dot(*H(t, .42), .5, 'ffd0a0')
    s.dot(18, 11.6, 1.8, 'ffffff'); return s
def c87(N):  # shooting stars: seven comets on one slant
    s = N('b', seed=97); R = s.R; s.glow(24, 8, 17, '3070ff', .45)
    for x, y, k in ((31, 7, 1.25), (22, 3.4, .95), (19.4, 12.4, 1.1), (33, 17.4, .85), (10, 7, .75), (9, 17, .8), (25.4, 20, .6)):
        for j in range(3): s.li([(x, y), (x - 6 * k - j, y + 3.4 * k + (j - 1) * .7), (x - 13 * k - j * 2, y + 7.4 * k + (j - 1) * 1.5)], lambda t: .95 * k * (1 - t) ** 1.2 * (1 if j == 1 else .5) + .05, ('ffffff', '80e0ff', '2868f0', '182078'))
        [s.li([(x - cos(a) * 2 * k, y - sin(a) * 2 * k), (x + cos(a) * 2 * k, y + sin(a) * 2 * k)], lambda t: .5 * sin(t * PI) ** 2 + .04, ('80d0ff', 'ffffff', '80d0ff')) for a in (0, PI / 2)]; s.dot(x, y, 1.15 * k, 'ffffff'); [s.dot(x - R.uniform(2, 11) * k, y + R.uniform(1, 7) * k, .28, 'c0f0ff') for _ in range(5)]
    return s
def c88(N):  # a thousand suns: the sky goes white and small suns fill it
    s = N('r', seed=98); s.glow(18, 12, 20, 'd03010', .6); [s.li([(18 + cos(a) * 4, 12 + sin(a) * 4), (18 + cos(a) * 21, 12 + sin(a) * 19)], (.55, .08), ('f08030', 'b03010', '500810')) for a in np.arange(22) * PI / 11]
    for i in range(24): a, r = i * 2.39996, 3.3 * math.sqrt(i + 1.6); x, y = 18 + cos(a) * r * 1.08, 12 + sin(a) * r * .9; k = 1.5 - r * .045; [s.li([(x + cos(b) * .5, y + sin(b) * .5), (x + cos(b) * 1.7 * k, y + sin(b) * 1.7 * k)], (.36, .1), ('ffe890', 'ff9020' if i % 3 else 'ff4040')) for b in np.arange(6) * PI / 3 + i]; s.dot(x, y, .62 * k, 'ffffff')
    s.dot(18, 12, 1.7, 'ffffff'); return s
def c89(N):  # serpents: they squirm as they climb
    s = N('v', seed=99); s.glow(18, 12, 15, '50ff90', .3)
    for i, (a, c) in enumerate(((-2.75, ('0c4c30', '30d078', 'd0ffc0')), (-2.2, ('48107c', 'b050f0', 'ffc0ff')), (-1.75, ('0c4c30', '40e080', 'f0ffd0')), (-1.3, ('48107c', 'c060ff', 'ffd0ff')), (-.85, ('0c4c30', '30d078', 'd0ffc0')), (-.35, ('48107c', 'b050f0', 'ffc0ff')))):
        P = [(18 + cos(a) * u * 16 - sin(a) * sin(u * 13 + i) * 2.1 * (u + .15), 20 + sin(a) * u * 17 + cos(a) * sin(u * 13 + i) * 2.1 * (u + .15)) for u in np.linspace(.05, 1, 16)]; s.li(P, lambda t: .3 + .55 * t, c); s.dot(*P[-1], .95, 'ffffff'); [s.li([P[-1], (P[-1][0] + cos(a + b) * 2, P[-1][1] + sin(a + b) * 2)], (.4, .08), ('ffffff', c[1])) for b in (-.5, .5)]
    s.dot(18, 20, 1.8, 'ffffff'); return s
def paint(i, w, h):
    s = globals()['c%d' % i](lambda sky='n', **k: Pic(w, h, sky, **k)); a = s.done(); return (a + s.ring).clip(0, 255) if hasattr(s, 'ring') else a
def job(q): return paint(*q)
def sheets():
    from multiprocessing import Pool
    BAY = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16. - .47
    with Pool(14) as p: r = p.map(job, [(i, w, h) for w, h in ((36, 32), (22, 20)) for i in range(90)], 2)
    for n, a in (('bigcards', r[:90]), ('cards', r[90:])):
        a = np.vstack([np.hstack(a[k:k + 5]) for k in range(0, 90, 5)]); y, x = np.mgrid[0:a.shape[0], 0:a.shape[1]]; a = (a + BAY[y % 4, x % 4][..., None] * [5, 2.5, 5]).clip(0, 255); Image.fromarray(a.astype(np.uint8)).save(os.path.join(sys.argv[1] if len(sys.argv) > 1 else HERE, n + '.png'))
if __name__ == '__main__': sheets()
