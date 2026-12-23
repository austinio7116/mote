#!/usr/bin/env python3
"""Hanabi's eight spirits, 96 x 60 each: every feather, scale, tail and hair is one stroke of light, painted 8 times larger, then brought down.
python3 assets/spirits.py [out.png]"""
import math, os, random, sys
import numpy as np
from PIL import Image
S = 8; W, H = 96, 60; PI = math.pi
C = lambda h: np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], float)
def ramp(*c): c = np.array([C(q) for q in c]); return lambda t: np.stack([np.interp(np.asarray(t) * (len(c) - 1), np.arange(len(c)), c[:, k]) for k in range(3)], -1)
def path(P, n=200):                                                          # a smooth line through some points
    P = np.array(P, float); d = np.r_[0, np.cumsum(np.hypot(*np.diff(P, axis=0).T))]; t = np.linspace(0, d[-1], n); m = np.gradient(P, d, axis=0) if len(P) > 2 else np.repeat((P[1:] - P[:1]) / d[-1], 2, 0); i = np.clip(np.searchsorted(d, t, 'right') - 1, 0, len(P) - 2); h = d[i + 1] - d[i]; u = ((t - d[i]) / h)[:, None]; h = h[:, None]
    return (2 * u ** 3 - 3 * u ** 2 + 1) * P[i] + (u ** 3 - 2 * u ** 2 + u) * h * m[i] + (3 * u ** 2 - 2 * u ** 3) * P[i + 1] + (u ** 3 - u ** 2) * h * m[i + 1]
class Ink:
    def __init__(s): s.a = np.zeros((H * S, W * S, 3)); s.m = np.zeros((H * S, W * S)); s.g = np.zeros((H, W, 3)); s.dots = []; s.shift = 0; s.y, s.x = (np.mgrid[0:H * S, 0:W * S] + .5) / S
    def put(s, X, Y, col, k=1.):
        i, j = np.floor((Y + s.shift) * S).astype(int), np.floor(X * S).astype(int); ok = (i >= 0) & (i < H * S) & (j >= 0) & (j < W * S); i, j = i[ok], j[ok]; c = np.broadcast_to(col, X.shape + (3,))[ok]; k = np.broadcast_to(k, X.shape)[ok][:, None]; s.a[i, j] = s.a[i, j] * (1 - k) + c * k; s.m[i, j] = 1
    def stroke(s, P, w, col, edge=None, light=(-.5, -.8), round_=.55, tex=None):
        """a ribbon along P, w(t) wide; col(t) its colour; lit from `light`; edge(t) a thin bright rim"""
        n = int(np.hypot(*np.diff(np.array(P, float), axis=0).T).sum() * S * 1.9) + 8; p = path(P, n); d = np.gradient(p, axis=0); d /= np.hypot(*d.T)[:, None] + 1e-9; t = np.linspace(0, 1, n); ww = np.array([w(q) for q in t]); m = int(max(ww.max(), .1) * S * 2.6) + 3; v = np.linspace(-1, 1, m); nx, ny = -d[:, 1], d[:, 0]
        X = p[:, 0, None] + nx[:, None] * ww[:, None] * v; Y = p[:, 1, None] + ny[:, None] * ww[:, None] * v; c = np.repeat(col(t)[:, None], m, 1); L = np.hypot(*light); li = (nx[:, None] * v * light[0] + ny[:, None] * v * light[1]) / L; c = c * (1 + round_ * li)[..., None] * (1 - .25 * round_ * (v ** 4))[None, :, None]
        if tex is not None: c = c * tex(t[:, None], v[None, :], ww[:, None])[..., None]
        if edge is not None: e = (np.abs(v)[None] > 1 - np.minimum(.55, .5 / np.maximum(ww[:, None], .3))) & (li > -.15); c[e] = np.repeat(edge(t)[:, None], m, 1)[e]
        s.put(X, Y, c.clip(0, 255))
    def blob(s, cx, cy, rx, ry, col, rot=0, lx=-.45, ly=-.55, edge=None, tex=None):
        u, v = s.x - cx, s.y - cy - s.shift; c, q = math.cos(rot), math.sin(rot); u, v = (u * c + v * q) / rx, (-u * q + v * c) / ry; r = u * u + v * v; k = r <= 1; z = np.sqrt(np.maximum(0, 1 - r)); l = (u * lx + v * ly + z * .75).clip(0, 1)
        if tex is not None: l = (l * tex(u, v)).clip(0, 1)
        o = col(l); 
        if edge is not None: e = (r > (1 - .55 / max(rx, ry)) ** 2) & (u * lx + v * ly > .12); o[e] = C(edge)
        s.a[k] = o[k]; s.m[k] = 1
    def poly(s, P, col, smooth=False, grad=None):
        from PIL import ImageDraw
        P = (path(list(P) + [P[0]], 120) if smooth else np.array(P, float)) + [0, s.shift]; im = Image.new('L', (W * S, H * S)); ImageDraw.Draw(im).polygon([tuple(q * S) for q in P], fill=255); k = np.array(im) > 0
        if grad: (x0, y0), (x1, y1) = grad; t = (((s.x - x0) * (x1 - x0) + (s.y - s.shift - y0) * (y1 - y0)) / ((x1 - x0) ** 2 + (y1 - y0) ** 2)).clip(0, 1); s.a[k] = col(t)[k]
        else: s.a[k] = C(col)
        s.m[k] = 1; return k
    def stars(s, n, seed, c='e8f0ff', where=None): s.dots.append((n, seed, c, where))
    def glow(s, x, y, r, c, k): Y, X = np.mgrid[0:H, 0:W] + .5; s.g += (np.exp(-((X - x) ** 2 + (Y - y - s.shift) ** 2) / (r * r)) * k)[..., None] * C(c)
    def eye(s, x, y, c='ffb040', r=1.5, slit=False, k=.9): s.glow(x, y, r * 3.2, c, k); s.blob(x, y, r * 1.5, r, ramp(c, 'fff4c0', 'ffffff')); slit and s.stroke([(x, y - r), (x, y + r)], lambda t: .42, ramp('401010', '401010'), round_=0)
    def done(s, sharp=.55, sparks=(), out=None):
        from scipy.ndimage import gaussian_filter as blur
        b = lambda q: q.reshape(H, S, W, S, -1).mean((1, 3)); m = b(s.m)[..., 0]; a = b(s.a * s.m[..., None]) / np.maximum(m, 1e-3)[..., None]; k = m > .42; mm = blur(k.astype(float), 1.1)[..., None] + 1e-6; soft = np.dstack([blur(a[..., i] * k, 1.1) for i in range(3)]) / mm; a = a + (a - soft) * sharp
        R = random.Random(5)
        for n, seed, c, where in s.dots:
            R = random.Random(seed); dark = [(y, x) for y in range(1, H - 1) for x in range(1, W - 1) if k[y - 1:y + 2, x - 1:x + 2].all() and a[y, x].sum() < 330 and (where is None or where(x, y))]; R.shuffle(dark)
            for y, x in dark[:n]: a[y, x] = a[y, x] * .25 + C(c) * R.choice([.5, .75, 1]) * .8
        a = a + s.g; Y, X = np.mgrid[0:H, 0:W]; BAY = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16
        for x, y, c in sparks:
            if 0 <= x < W and 0 <= y < H and not k[int(y), int(x)]: a[int(y), int(x)] = C(c); k[int(y), int(x)] = True
        return a.clip(0, 255), k
def tap(w, a=.15, b=.5, tip=.0): return lambda t: w * min(1, .35 + t / a) * (1 if t < b else tip + (1 - tip) * max(0, 1 - (t - b) / (1 - b)) ** .75)
def feather(I, x, y, ang, l, w, col, bend=.12, edge=None):
    c, s = math.cos(ang), math.sin(ang); P = [(x, y), (x + c * l * .5 - s * l * bend, y + s * l * .5 + c * l * bend), (x + c * l, y + s * l)]
    I.stroke(P, lambda t: w * (.4 + .6 * min(1, t * 2.2)) * (1 if t < .72 else max(0, 1 - ((t - .72) / .28) ** 2) ** .5), col, edge=edge, round_=.35, tex=lambda t, v, ww: 1 - .32 * (np.abs(v) < .16) - .1 * (np.sin(t * 34 + np.abs(v) * 3) > .5)); return P
def crane():
    I = Ink(); deep, ice = ramp('182060', '2c48a8', '5890e8', 'c8f0ff', 'ffffff'), ramp('304cb0', '78b0f8', 'e8fcff'); tip = ramp('4068c8', '90c8ff', 'ffffff')
    for s in (-1, 1):
        X = lambda x: 48 + s * x
        for i in range(11): k = i / 10; a = -1.12 + k * 1.52; l = 23 + 9 * math.sin(k * PI * .75 + .5); x, y = 2 + 13 * (1 - k * .85), 25 - 9 * (1 - k); feather(I, X(x), y, a if s > 0 else PI - a, l, 2.5, deep, .1 * s, tip)
        for i in range(9): k = i / 8; a = -.95 + k * 1.5; feather(I, X(1 + 12 * (1 - k * .8)), 25 - 8 * (1 - k), a if s > 0 else PI - a, 17 + 4 * math.sin(k * PI), 2.1, ramp('24388c', '4c7cd8', 'a8d8ff'), .1 * s, tip)
        for i in range(7): k = i / 6; a = -.8 + k * 1.5; feather(I, X(0 + 9 * (1 - k * .8)), 25 - 6 * (1 - k), a if s > 0 else PI - a, 9, 1.8, ramp('5088e0', 'b0dcff', 'ffffff'), .1 * s)
    for i in (-3, 3, -2, 2, -1, 1, 0): feather(I, 48 + i * .8, 34, PI / 2 + i * -.17, 21 - abs(i) * 2, 2, ramp('101848', '283c98', '78b0f0'), .05 * i, tip)
    for s in (-1, 1): I.stroke([(48 + s * 2, 40), (48 + s * 3.5, 50), (48 + s * 3, 59)], lambda t: .5, ramp('80a0e0', 'e0f0ff'), round_=0)
    I.blob(48, 29, 6.2, 10, ramp('2c48a0', '78a8f0', 'e8f8ff', 'ffffff'), edge='ffffff', tex=lambda u, v: .86 + .2 * (np.sin(v * 16 + np.cos(u * 9) * 1.4) > 0)); I.stroke([(48, 25), (52, 19), (50, 13), (45, 9.5), (43, 6)], lambda t: 2.7 - 1.2 * t, ramp('f0fcff', 'c0dcff', '182050', '182050', 'e8f8ff'), edge=ramp('ffffff', 'a0c8ff', 'ffffff'))
    I.blob(41.5, 5.5, 3.4, 2.7, ramp('5078c8', 'e0f4ff', 'ffffff')); I.blob(42, 3.6, 2.4, 1.3, ramp('a01030', 'ff4058', 'ffa0a0')); I.poly([(39.5, 4.6), (28.5, 8.6), (39.5, 7.2)], ramp('ffe098', 'c08038'), grad=((38, 4), (38, 8))); I.eye(40.6, 5.3, 'ffc850', .7, k=.7); I.glow(48, 24, 16, '4080ff', .18); I.stars(26, 2)
    return I.done(sparks=[(9, 30, 'a0d0ff'), (87, 33, 'a0d0ff'), (20, 44, '6088e0'), (75, 46, '6088e0'), (33, 52, 'c0e0ff'), (62, 54, '6088e0')])
def scales(n, k=.42): return lambda t, v, w: 1 - k * (((t * n + .5 * ((np.floor((v + 1) * 2.0)) % 2)) % 1) > .68) + .16 * (((t * n + .5 * ((np.floor((v + 1) * 2.0)) % 2)) % 1) < .22)
def dragon():
    I = Ink();  body = ramp('0c3c60', '147080', '20a898', '58e0b0'); far = ramp('082848', '0c4460', '147078'); rim = ramp('58d8c8', 'b8ffe0', 'ffffff')
    I.stroke([(94, 40), (88, 53), (76, 55), (68, 44), (74, 34), (86, 30)], lambda t: 1 + 5.0 * t ** .8, far, rim, tex=scales(24))
    for k in range(9): a = -2.4 + k * .35; feather(I, 92.5, 41, a - .2, 7 + 2 * math.sin(k * 2), .9, ramp('20a898', 'a0ffd8'), .15)
    P = [(86, 30), (74, 27), (64, 38), (54, 53), (38, 54), (27, 45), (25, 33), (33, 24)]; q = path(P, 60)
    for i in range(3, 56, 2): d = q[i + 1] - q[i - 1]; a = math.atan2(d[1], d[0]); I.stroke([tuple(q[i]), (q[i][0] + math.cos(a - 2.0) * 11.5, q[i][1] + math.sin(a - 2.0) * 11.5)], lambda t: 1.7 * (1 - t), ramp('20907c', 'ffd070', 'fff0b0'), round_=.2)
    I.stroke(P, lambda t: 6 + 1.6 * math.sin(t * PI), body, rim, tex=scales(38)); I.stroke([(x + 1.5, y + 3.4) for x, y in P[2:6]], lambda t: 2 * math.sin(t * PI) ** .5, ramp('e0c070', 'fff0b0', 'e0c070'), tex=lambda t, v, w: 1 - .4 * ((t * 22) % 1 > .7))
    for x, y, a in ((60, 47, .5), (31, 51, 2.2)):
        I.stroke([(x, y), (x + math.cos(a) * 7, y + math.sin(a) * 6), (x + math.cos(a) * 7 + 3, y + math.sin(a) * 6 + 3)], lambda t: 2 - .5 * t, ramp('20907c', '58e0b0')); [I.stroke([(x + math.cos(a) * 7 + 3, y + math.sin(a) * 6 + 2), (x + math.cos(a) * 7 + 5 + j * 1.5, y + math.sin(a) * 6 + 6 - j)], lambda t: .8 * (1 - t), ramp('ffe8a0', 'ffffff')) for j in range(3)]
    I.shift = 3
    for k in range(15): a = PI + .95 - k * .13; l = 20 + 6 * math.sin(k * 2.3); x, y = 40 - k * .1, 23 - k * .8; I.stroke([(x, y), (x + math.cos(a) * l * .5, y + math.sin(a) * l * .5 + 2.5 * math.sin(k)), (x + math.cos(a) * l, y + math.sin(a) * l)], lambda t: 2.2 * (1 - t) ** .8, ramp('0c5868', '20b8a0', 'c0ffe0'), rim)
    for dx, l in ((0, 0), (4, 1)): I.stroke([(42 + dx, 11), (38 + dx, 4), (30 + dx * 1.3, -.5)], lambda t: 1.3 * (1 - t * .75), ramp('b87838', 'ffe090', 'fff8d0')); I.stroke([(38 + dx, 6), (39 + dx, 2.5), (41 + dx, -1.5)], lambda t: .8 * (1 - t * .7), ramp('d89848', 'fff0b0'))
    I.poly([(40, 24), (50, 25), (60, 28), (65, 27), (63, 31), (52, 32), (42, 30)], ramp('20907c', '0c4460'), True, ((50, 24), (50, 32))); I.poly([(44, 23), (62, 23.4), (64, 26.5), (50, 26.5)], '701830')
    I.poly([(34, 22), (36, 13), (43, 9.5), (51, 11.5), (55, 15), (63, 15.5), (67.5, 17.5), (67.5, 22), (62, 23.6), (54, 22.6), (48, 25), (41, 27)], ramp('b0ffd8', '40c8a8', '147080'), True, ((50, 8), (46, 27)))
    for x in (53, 56.5, 60, 63.5): I.poly([(x, 22.4), (x + 2, 22.4), (x + 1, 25.4)], 'fffff0'); I.poly([(x - 1, 28.6), (x + 1, 28.6), (x, 25.8)], 'fff8d8')
    I.stroke([(43, 13), (49, 12), (54, 15.5)], lambda t: 1.5 * math.sin(t * PI) ** .6 + .3, ramp('ffe090', 'fff8d0')); I.eye(48.5, 16, 'ffb830', 1.5, True); I.blob(65, 17.8, 1.1, .8, ramp('083040', '083040')); I.stroke([(41, 22), (45, 20), (51, 20.5)], lambda t: .5, ramp('147080', '0c4460'), round_=0)
    for k in range(5): I.stroke([(43 + k * 2.6, 12.5 + k * .5), (40 + k * 2.6, 8.5 + k * .6)], lambda t: 1.5 * (1 - t), ramp('ffd070', 'fff8d0'), round_=.2)
    for x, y in ((45, 20), (47.6, 21.8), (43, 22.6), (45.6, 24), (41, 19.6), (42.6, 17), (56, 18.6), (58.6, 19.6), (61, 18.4), (53.4, 20.2)): I.stroke([(x - 1.1, y - .5), (x, y + .7), (x + 1.2, y - .3)], lambda t: .38, ramp('0c5868', '0c5868'), round_=0)
    I.stroke([(66, 20), (74, 13), (82, 17), (90, 10)], lambda t: .75 * (1 - t * .5), ramp('ffe8a0', 'ffffff'), round_=0); I.stroke([(64, 23), (73, 25), (79, 21), (87, 24)], lambda t: .65 * (1 - t * .5), ramp('ffe8a0', 'ffffff'), round_=0)
    for k in range(5): I.stroke([(44 + k * 3, 30), (44 + k * 3.2, 34), (42 + k * 3.4, 38 - abs(k - 2))], lambda t: 1 * (1 - t), ramp('20b8a0', 'e0fff0'))
    I.shift = 0; I.blob(86, 5, 3.6, 3.6, ramp('f090c0', 'ffe0f0', 'ffffff')); I.glow(86, 5, 8, 'ff90d0', .3); I.stars(20, 4, 'c0ffe8'); return I.done(sparks=[(80, 3, 'ffc0e0'), (91, 10, 'ffc0e0'), (81, 9, 'ff80c0'), (6, 40, '40c8a8'), (12, 52, '40c8a8')])
def fox():
    I = Ink(); R = random.Random(3)
    for i in (0, 8, 1, 7, 2, 6, 3, 5, 4):
        k = (i - 4) / 4; a = -PI / 2 + k * 1.62; L = 47 - 3 * abs(k) - (9 if i == 4 else 0) - 10 * (1 - abs(k)); s = 1 if k >= 0 else -1; b = (.26 if i != 4 else .12) * s; x0, y0 = 48 + k * 5, 46; f = lambda t, q=0: (x0 + math.cos(a + q) * L * t - math.sin(a) * L * b * math.sin(t * PI * 1.25), min(57, y0 + math.sin(a + q) * L * t + math.cos(a) * L * b * math.sin(t * PI * 1.25))); P = [f(t) for t in (0, .25, .5, .75, 1)]
        I.stroke(P, lambda t: 1.5 + 5.6 * math.sin(min(1, t * 1.12) ** 1.4 * PI * .82) ** .9 * (1 if t < .85 else 1 - (t - .85) / .15 * .93), ramp('380c30', '881c48', 'd83c50', 'ff8850', 'ffd890', 'ffffff'), ramp('a02850', 'ff7858', 'fff0c0', 'ffffff'), tex=lambda t, v, w: .86 + .26 * np.sin(v * 7 + t * 9 + np.sin(t * 20) * .7)); I.glow(*P[-1], 6, 'ff9050', .28)
    for s in (-1, 1): [I.stroke([(48 + s * (9 + j), 38 + j * 2.6), (48 + s * (15 + j * .3), 42 + j * 3), (48 + s * (17.5 - j * 1.6), 47 + j * 3.4)], lambda t: 2.4 * (1 - t) ** .8, ramp('d8a8b8', 'fff0f0', 'ffffff'), ramp('ffd0c0', 'ffffff')) for j in range(4)]
    fur = ramp('b07898', 'f0d0d8', 'fff8f4', 'ffffff')
    for s in (-1, 1):
        X = lambda x: 48 + s * x
        I.poly([(X(2.5), 25), (X(8), 9), (X(12), 5.5), (X(14.5), 17), (X(13.5), 30)], ramp('ffffff', 'f0c8d0', 'a86080') if s < 0 else ramp('fff0f0', 'd8a0b8', '905078'), False, ((48, 5), (48, 30))); I.poly([(X(6), 23), (X(9), 13), (X(11.5), 9.5), (X(12.6), 19), (X(11), 26)], ramp('ff7060', '902048'), False, ((48, 9), (48, 25)))
    I.poly([(48, 57.5), (43, 51), (37, 44.5), (32.5, 41), (34, 31), (39, 23.5), (48, 21), (57, 23.5), (62, 31), (63.5, 41), (59, 44.5), (53, 51)], fur, True, ((58, 58), (42, 24)))
    I.poly([(48, 56), (44.5, 49), (45.5, 38), (48, 34), (50.5, 38), (51.5, 49)], ramp('ffffff', 'ffe8e4'), True, ((48, 34), (48, 56)))
    for s in (-1, 1):
        X = lambda x: 48 + s * x
        I.poly([(X(3.2), 37.6), (X(7), 33.6), (X(12.6), 31.4), (X(11), 36.4), (X(7), 38.8)], '4c1030'); I.glow(X(7.8), 35.4, 4, 'ff5020', .5); I.poly([(X(4.6), 37), (X(7.4), 34.4), (X(11), 33.2), (X(9.8), 36), (X(7), 37.6)], ramp('ffe070', 'ff7028'), False, ((48, 33), (48, 38))); I.stroke([(X(7.8), 34.4), (X(7.8), 37.3)], lambda t: .5, ramp('501020', '501020'), round_=0)
        I.stroke([(X(3), 31.5), (X(7), 28.5), (X(12), 27.5)], lambda t: .95 * math.sin(t * PI) ** .5 + .15, ramp('d82840', 'ff5058'), round_=0); I.stroke([(X(9), 41), (X(12.5), 41.4), (X(15), 40)], lambda t: .7 * (1 - t) + .15, ramp('d82840', 'ff5058'), round_=0); I.stroke([(X(8), 43.8), (X(11), 44.6), (X(12.8), 43.8)], lambda t: .65 * (1 - t) + .15, ramp('d82840', 'ff5058'), round_=0); I.stroke([(X(.4), 53.8), (X(2.6), 54), (X(4.4), 51.6)], lambda t: .45, ramp('701838', 'b04060'), round_=0)
    I.poly([(48, 23), (50, 27), (48, 31.5), (46, 27)], ramp('ff6068', 'c01838'), True, ((48, 23), (48, 32))); I.blob(48, 27, .9, 1, ramp('ffd060', 'fff8d0')); I.blob(48, 51.6, 1.9, 1.3, ramp('300818', '702040', 'ff90a0')); return I.done(sharp=.7, sparks=[(R.randrange(4, 92), R.randrange(1, 40), R.choice(['ff9050', 'ffd890', 'ff5868'])) for _ in range(16)])
def thunder():
    I = Ink(); R = random.Random(8); col = lambda s: ramp('401868', '7830b0', 'c868f0') if s else ramp('301058', '582490')
    I.stroke([(48 + 39 * math.cos(a), 33 - 27 * math.sin(a)) for a in np.linspace(-.35, PI + .35, 14)], lambda t: .8, ramp('b88040', 'ffd880', 'b88040'))
    for i in range(7):
        a = PI * (i / 6) * 1.16 - .25; x, y = 48 + 39 * math.cos(a), 34 - 26.5 * math.sin(a); r = 6.6; I.blob(x, y, r, r, ramp('582018', 'c04030', 'ff9058'), edge='ffd080'); I.blob(x, y, r - 1.7, r - 1.7, ramp('d8a878', 'fff0d0', 'ffffff'), lx=-.2, ly=-.25)
        for q in range(3): b = q * 2 * PI / 3 + i; I.stroke([(x + math.cos(b + t * 1.9) * (1 + t * 2.7), y + math.sin(b + t * 1.9) * (1 + t * 2.7)) for t in (0, .35, .7, 1)], lambda t: 1.25 * (1 - t) ** .7 + .1, ramp('5018a0', '9040d8'), round_=0)
        for q in range(8): b = q * PI / 4; I.blob(x + math.cos(b) * (r - .8), y + math.sin(b) * (r - .8), .5, .5, ramp('ffe090', 'fff8d0'))
    for s in (-1, 1):
        P = [(48 + s * 12, 48), (48 + s * 23, 47), (48 + s * 26, 36), (48 + s * 22, 29)]; I.stroke([(48 + s * 27, 34), (48 + s * 20, 24), (48 + s * 17, 17)], lambda t: .9, ramp('a87038', 'ffe0a0')); I.blob(48 + s * 17, 16.5, 1.9, 1.9, ramp('c04040', 'ffb090', 'ffffff')); I.stroke(P, lambda t: 5.2 - 2.4 * t + 1.2 * math.sin(t * PI * 2) ** 2, ramp('7830b0', 'a848e0', '9038c8'), ramp('e098ff', 'f8d8ff'), tex=lambda t, v, w: 1 + .12 * np.sin(t * 13)); I.blob(48 + s * 25, 32.5, 3, 2.8, ramp('602890', 'b858f0', 'f0b8ff'), edge='ffe0ff'); I.stroke([(48 + s * 21.5, 40), (48 + s * 29, 39)], lambda t: 1.2, ramp('e0a040', 'fff0a0'))
    I.blob(48, 56, 20, 12, ramp('401868', '7830b0', 'b858f0', 'f0b0ff'), tex=lambda u, v: .9 + .14 * np.cos(u * 9)); I.stroke([(34, 51), (42, 57), (48, 58.5), (54, 57), (62, 51)], lambda t: 1.6, ramp('ffc040', 'fff0a0', 'ffc040'), tex=lambda t, v, w: 1 - .45 * ((t * 9) % 1 > .72))
    for k in range(23): a = -PI * 1.13 + k * PI * 1.26 / 22; l = 15 + 4.5 * abs(math.sin(k * 1.9)); x, y = 48 + math.cos(a) * 9, 33 + math.sin(a) * 9; I.stroke([(x, y), (x + math.cos(a + .25) * l * .5, y + math.sin(a + .25) * l * .5), (x + math.cos(a - .12) * l, y + math.sin(a - .12) * l * .95)], lambda t: 2.7 * (1 - t) ** .75, ramp('501080', '9838e0', 'e8a0ff', 'ffffff'), ramp('b060f0', 'ffffff'))
    for s in (-1, 1): I.stroke([(48 + s * 6, 25), (48 + s * 9.5, 18), (48 + s * 8, 9.5)], lambda t: 2.6 * (1 - t) ** .8 + .1, ramp('c07830', 'ffd870', 'fffce0'), ramp('ffe8a0', 'ffffff'), tex=lambda t, v, w: 1 - .3 * ((t * 6) % 1 > .75))
    I.blob(48, 36, 12.2, 12.8, ramp('401060', '8838c8', 'c870f8', 'f0b8ff'), edge='f8d8ff')
    for s in (-1, 1): X = lambda x: 48 + s * x; I.stroke([(X(1.5), 32.5), (X(5), 30), (X(10.5), 27)], lambda t: 1.9 * (1 - t * .55), ramp('f8d8ff', 'ffffff')); I.poly([(X(2), 34.4), (X(9.8), 30.6), (X(8.6), 36.2), (X(4), 37)], '200830'); I.glow(X(6), 34.6, 4, 'ffe040', .5); I.poly([(X(3.4), 34.8), (X(8.8), 32.2), (X(7.8), 35.6), (X(4.6), 36.2)], ramp('ffffff', 'ffd030'), False, ((48, 32), (48, 36))); I.blob(X(6.4), 34.4, .7, .9, ramp('601010', '601010')); I.blob(X(9.6), 39.5, 2.3, 1.6, ramp('9038c8', 'e080ff'))
    I.blob(48, 38, 2.9, 2, ramp('702098', 'c060f0', 'f8c8ff')); I.poly([(39.5, 41.4), (48, 43), (56.5, 41.4), (54, 46.6), (48, 48), (42, 46.6)], '300820', True); I.poly([(43, 45.4), (48, 44.6), (53, 45.4), (48, 47.4)], 'e04060', True); [I.poly([(x, 42), (x + 2, 42.3), (x + 1, 43.9)], 'fffff0') for x in (43.6, 46, 48.4, 50.6)]; [I.poly([(48 + s * 7.4, 46.4), (48 + s * 4.6, 47), (48 + s * 6.3, 40.6)], 'fffff0') for s in (-1, 1)]
    for P in ([(3, 52), (9, 47), (7, 45), (14, 40)], [(93, 50), (87, 46), (90, 43), (82, 38)]): [I.stroke([p, q], lambda t: .8, ramp('fff080', 'ffffff'), round_=0) for p, q in zip(P, P[1:])]
    return I.done(sparks=[(R.randrange(8, 88), R.randrange(1, 58), R.choice(['fff080', 'e8a0ff', 'ffffff'])) for _ in range(12)])
def mountain():
    I = Ink(); R = random.Random(4); top = [(1, 60), (8, 51), (15, 45), (21, 35), (28, 28), (32, 19), (38, 11), (43, 5.5), (47, 7.5), (51, 4.5), (56, 9), (62, 17), (66, 27), (73, 33), (79, 43), (87, 50), (95, 60)]; tx, ty = np.array(top, float).T; h = np.interp(I.x[0], tx, ty); rs = np.random.RandomState(2); n = np.interp(I.x[0], np.arange(0, 97, 1.7), rs.rand(58) - .5); h = h + n * 2.2; k = I.y > h
    n2 = sum(np.sin(I.x * f + np.sin(I.y * .21 + p) * 2.4 + p) * w for f, p, w in ((.31, 0, .5), (.67, 2, .3), (1.5, 1, .2))); d = I.y - h; side = np.where(I.x < 48 + 5 * np.sin(I.y * .3), 1, -1); l = (.5 + .23 * side + .26 * n2 - .004 * I.y).clip(0, 1); l = np.floor(l * 7) / 7 * .7 + l * .3; I.a[k] = ramp('181c48', '343c80', '5c68b8', '98a8e8', 'd8e4ff')(l)[k]; I.m[k] = 1
    sn = k & (d < 11 + 4 * np.sin(I.x * 1.1) + 3 * np.sin(I.x * 2.3 + 1) - np.abs(I.x - 48) * .42); I.a[sn] = ramp('7888d0', 'b8c8f8', 'ffffff')((l * 1.35).clip(0, 1))[sn]; r = k & (d < .5); I.a[r] = C('f0f8ff')
    for s in (-1, 1):
        X = lambda x: 48 + s * x
        I.stroke([(X(3), 31), (X(9), 27.5), (X(17), 25.5)], lambda t: 3.2 * math.sin(t * PI * .85 + .3) ** .7, ramp('a0b0f0', 'f0f6ff', 'c0d0ff') if s < 0 else ramp('6878c8', 'b8c8ff', '8090d8')); I.poly([(X(4), 33.6), (X(9), 31), (X(16), 30.2), (X(14), 35.4), (X(8), 36.8)], '0c0c28', True); I.glow(X(10), 33.6, 6, 'ff8020', .55); I.blob(X(10), 33.4, 3.2, 2, ramp('ff7020', 'ffd050', 'ffffff')); I.blob(X(10), 33.4, .8, 1.5, ramp('601808', '601808'))
        I.stroke([(X(10.5), 36.5), (X(11.5), 43), (X(10.5), 50), (X(12.5), 59)], lambda t: .9 + .6 * t, ramp('80d0ff', 'e0f8ff', 'a0e0ff'), tex=lambda t, v, w: .86 + .2 * np.sin(t * 60 + v * 3)); I.blob(X(12.5), 59, 4, 1.8, ramp('a0d8ff', 'ffffff'))
    I.poly([(48, 29), (52.4, 41.5), (50, 44), (46, 44), (43.4, 41.5)], ramp('f0f4ff', '7080d0', '283068'), True, ((44, 30), (53, 44))); I.stroke([(39.5, 48), (44, 46.4), (48, 47), (52, 46.4), (56.5, 48)], lambda t: 1.2 * math.sin(t * PI) ** .5 + .2, ramp('0c0c28', '0c0c28'), round_=0)
    for i in range(56):                                                       # the forest is its beard
        x = R.uniform(3, 93); y = max(np.interp(x, tx, ty) + 6, 51 + R.uniform(-2, 7) - 3.5 * math.cos((x - 48) / 13) * (abs(x - 48) < 20)); hh = R.uniform(4.5, 8.5)
        if abs(abs(x - 48) - 11.6) < 3 and y < 59: continue
        [I.poly([(x, y - hh + j * hh * .24), (x + hh * (.16 + j * .08), y - hh * .55 + j * hh * .26), (x - hh * (.16 + j * .08), y - hh * .55 + j * hh * .26)], ramp('58a088', '1c4858', '102038'), False, ((x - 2, y - hh), (x + 2, y))) for j in (2, 1, 0)]
    I.poly([(68, 38.5), (79, 38.5), (76.5, 35.6), (70.5, 35.6)], ramp('ff8860', 'a03048'), False, ((70, 35), (72, 39))); I.poly([(70, 35.8), (77, 35.8), (73.5, 32.6)], ramp('ffa070', 'c04050'), False, ((70, 33), (74, 36))); I.poly([(70, 38.4), (77, 38.4), (77, 42), (70, 42)], 'ffd880'); [I.stroke([(x, 38.4), (x, 42)], lambda t: .4, ramp('803040', '803040'), round_=0) for x in (70, 73.5, 77)]; I.glow(73.5, 40, 5, 'ff9040', .3)
    return I.done(sharp=.8, sparks=[(18, 20, 'ffffff'), (76, 16, 'ffffff'), (30, 9, 'c0d0ff'), (66, 6, 'c0d0ff'), (12, 34, 'c0d0ff'), (84, 30, 'ffffff')])
def mooneater():
    I = Ink(); vi = ramp('140838', '3c1878', '7838c0', 'c078f8'); rim = ramp('9860f0', 'f0c0ff', 'ffffff')
    for a, l in ((-1.0, 19), (-.75, 21), (-.5, 19), (-.25, 16), (.1, 14), (.4, 17), (.65, 19), (.9, 17)): feather(I, 76, 32, a, l, 2.2, ramp('301060', '8038d0', 'f088e8', 'ffe0ff'), .12 if a < 0 else -.12, rim)
    for k in range(9): a = -1.9 + k * .13; feather(I, 46 + k * 2.4, 17 + k * .5, a, 15 - k * .9, 1.7, ramp('301060', '8038d0', 'f088e8', 'ffe0ff'), .15, rim)
    P = [(80, 32), (66, 31), (50, 29), (34, 29), (22, 31)]
    I.stroke(P, lambda t: 2.6 + 18.5 * math.sin(min(1, t * 1.03) * PI * .54) ** 1.25, vi, rim, round_=.75, tex=scales(17, .34)); I.stroke([(74, 38), (60, 44.5), (44, 47), (30, 47.5)], lambda t: 3.8 * math.sin(t * PI * .8 + .1) ** .7, ramp('5c3098', 'b888e8', 'f0d8ff'), tex=lambda t, v, w: 1 - .32 * (np.sin(v * 9) > .5))
    for k in range(7): feather(I, 53 + k * .4, 38 + k * .7, .35 + k * .17, 16 - k * .8, 1.7, ramp('502090', 'b058e8', 'ffc0f8'), -.12, rim)
    I.blob(23, 30, 16.5, 19, ramp('1c0c48', '482088', '8840d0', 'd898ff'), edge='f8d8ff'); I.poly([(3, 31), (12, 29), (25, 32), (33, 39), (30, 47), (19, 51), (8, 49), (2, 42)], '0c0420', True)
    I.blob(12.5, 40, 9.2, 9.2, ramp('d89840', 'ffe088', 'fffbe0', 'ffffff')); [I.blob(x, y, r, r, ramp('c89048', 'f0c878')) for x, y, r in ((10, 37, 1.5), (15.5, 41, 2), (10.5, 44, 1.2), (16, 35.5, 1))]; I.glow(12.5, 40, 15, 'ffc060', .42)
    for i in range(8): t = i / 7; x, y = 4.5 + t * 27, 30.4 - 1.2 * math.sin(t * PI) + 7.4 * max(0, t - .5) * 1.6; I.poly([(x - 1.4, y - .4), (x + 1.4, y), (x + .3, y + 5.2 - abs(t - .5) * 3)], ramp('ffffff', 'c8a8e8'), False, ((x, y), (x, y + 5)))
    I.stroke([(1.5, 42), (7, 50), (19, 52.6), (30, 48.6), (34, 41)], lambda t: 2.5, ramp('6030a8', 'a058e0', '6030a8'), rim); [I.poly([(5 + i * 4.6 - .2 * i, 50.2 + 1.2 * math.sin(i / 5 * PI)), (7.6 + i * 4.6 - .2 * i, 50.2 + 1.2 * math.sin(i / 5 * PI)), (6.4 + i * 4.5, 46)], 'fff8ff') for i in range(5)]; I.stroke([(2, 31), (12, 28.6), (25, 31), (34, 39)], lambda t: 1.6, ramp('8040c8', 'c078f8', '7038b8'), rim)
    I.blob(25.5, 21.5, 5, 4.8, ramp('300818', '801030')); I.eye(25.5, 21.7, 'ff4048', 2.5, True, .55); I.stroke([(19, 17.5), (25, 15.4), (31, 18.6)], lambda t: 1.5 * math.sin(t * PI) ** .6 + .2, ramp('b070f0', 'f8d8ff')); I.blob(11, 21.8, 2.5, 2.5, ramp('300818', '801030')); I.eye(11, 22, 'ff4048', 1.2, False, .4)
    I.stroke([(9, 28), (3, 20), (8, 11), (3, 3)], lambda t: 1.1 * (1 - t * .7), ramp('b070f0', 'ffe0ff'), rim, round_=.2); I.stroke([(17, 26.4), (18, 14), (28, 8), (27, 1.5)], lambda t: 1.1 * (1 - t * .7), ramp('b070f0', 'ffe0ff'), rim, round_=.2); I.stroke([(5, 50), (2, 54), (7, 58)], lambda t: .9 * (1 - t * .6), ramp('b070f0', 'ffe0ff')); I.stars(46, 9, 'ffffff', lambda x, y: x > 34 and y < 44); return I.done(sparks=[(38, 6, 'ffe0ff'), (62, 6, 'c080ff'), (90, 32, 'c080ff'), (47, 55, 'ffe088'), (40, 57, 'c080ff'), (70, 54, 'c080ff')])
def tortoise():
    I = Ink(); R = random.Random(6); skin = ramp('1c4840', '3c8868', '88d098', 'd8ffc8'); rim = ramp('a0f0b0', 'f0ffe0')
    I.stroke([(16, 47), (9, 50), (3, 55)], lambda t: 2.6 * (1 - t) + .2, skin, rim)
    for x in (30, 58): I.stroke([(x, 44), (x + 1, 51), (x + 1, 58)], lambda t: 4.4, ramp('183838', '2c6850'))
    I.stroke([(66, 47), (74, 45), (80, 37), (83, 31)], lambda t: 5.6 - 1.4 * t, skin, rim, tex=lambda t, v, w: 1 - .2 * (np.sin(t * 40) > .55)); I.blob(85, 29.5, 7.4, 5.6, ramp('28604c', '58a878', 'a8e8a0', 'f0ffd0'), .12, edge='f0ffe0'); I.poly([(88, 27), (94, 29.4), (94.4, 32), (90, 33.6), (84, 33)], ramp('c8f0a8', '58a878'), True, ((90, 27), (90, 34))); I.stroke([(94, 31.4), (89, 32), (84, 31.2)], lambda t: .45, ramp('183838', '183838'), round_=0); I.eye(86.5, 28, 'ffd040', 1.2, False, .6); I.stroke([(82.5, 26), (86, 24.6), (90, 26)], lambda t: 1 * math.sin(t * PI) ** .5 + .15, ramp('e0ffd0', 'ffffff'))
    for k in range(7): I.stroke([(83 + k * 1.3, 33.5), (82 + k * 1.3, 40), (84 + k * 1.1 - 2, 47 - abs(k - 3) * 1.6)], lambda t: 1.1 * (1 - t) ** .7, ramp('c8e8d0', 'ffffff'))
    def dome(x): return 47 - 27 * math.sqrt(max(0, 1 - ((x - 42) / 31) ** 2)) ** 1.0
    k = (I.y < 48) & (I.y > 47 - 25 * np.sqrt(np.maximum(0, 1 - ((I.x - 42) / 31) ** 2))) & (np.abs(I.x - 42) < 31); u, v = (I.x - 42) / 31, (47 - I.y) / 25; z = np.sqrt(np.maximum(0, 1 - u * u - v * v)); l = (-u * .4 + v * .6 + z * .35).clip(0, 1)
    P = np.array([(-.02, .62), (-.40, .52), (.38, .52), (-.21, .22), (.2, .22), (-.62, .2), (.62, .2), (-.86, .12), (.86, .12), (0, 1.0), (-.38, .95), (.36, .95)]); D = np.stack([np.hypot((u - a) * 1.15, (v - b) * 1.05) for a, b in P]); so = np.sort(D, 0); e = so[1] - so[0]; a = ramp('183c3c', '2c7058', '58b878', 'c0f0a0')((l * .9 + (e.clip(0, .22) - .06)).clip(0, 1)); ring = (np.sin(so[0] * 46) > .55); a[ring] *= .8; a[e < .05] = C('0c2028'); g = (e > .05) & (e < .085); a[g] = a[g] * .4 + C('c8ffb0') * .6 * (.45 + l[g][:, None] * .7); I.a[k] = a[k]; I.m[k] = 1
    I.stroke([(10, 46.5), (24, 49.6), (42, 50.6), (60, 49.6), (74, 46.5)], lambda t: 2.6, ramp('3c8060', 'a8e090', '58a070'), rim, tex=lambda t, v, w: 1 - .4 * ((t * 13) % 1 > .8))
    for x in (20, 66): I.stroke([(x, 48), (x + (2 if x > 40 else -1), 53), (x + (4 if x > 40 else -1), 58)], lambda t: 5 - .8 * t, skin, rim, tex=scales(5, .25)); [I.poly([(x + (0 if x > 40 else -5) + j * 3, 57.4), (x + (2.6 if x > 40 else -2.4) + j * 3, 57.4), (x + (1.6 if x > 40 else -3.6) + j * 3, 60)], 'fff0c0') for j in range(3)]
    for x in np.linspace(17, 66, 34): I.blob(x, dome(x) + 2.4 + R.uniform(-1, .6), 2.8, 1.9, ramp('1c5038', '48a050', 'a8f078'))
    I.stroke([(28, 24), (26, 16), (31, 11), (29, 6)], lambda t: 1.5 - .7 * t, ramp('5c3428', 'a86848')); [I.blob(x, y, w, 2.5, ramp('184838', '309060', '90f0a0')) for x, y, w in ((22, 13, 5.5), (34, 9.4, 5.5), (28, 5, 6), (20, 17, 3.4))]
    y = 22
    for j, w in enumerate((8, 6.4, 4.8)): I.poly([(47 - w * .55, y), (47 + w * .55, y), (47 + w * .55, y - 4), (47 - w * .55, y - 4)], ramp('fff0a0', 'ffb850'), False, ((47, y - 4), (47, y))); [I.stroke([(47 + q * w * .5, y), (47 + q * w * .5, y - 4)], lambda t: .45, ramp('702838', '702838'), round_=0) for q in (-1, 0, 1)]; I.poly([(47 - w - 1, y - 4.2), (47 - w * .5, y - 6), (47 + w * .5, y - 6), (47 + w + 1, y - 4.2), (47 + w, y - 3.2), (47 - w, y - 3.2)], ramp('ff9068', 'b03848'), False, ((47, y - 6), (47, y - 3))); y -= 5.6
    I.stroke([(47, y - .4), (47, y - 4)], lambda t: .5, ramp('ffe080', 'ffffff'), round_=0); I.glow(47, 14, 9, 'ff9838', .28); [I.blob(x, dome(x) - .8, 1.2, 1.2, ramp('d04878', 'ffb0c8', 'ffffff')) for x in (37, 40, 57, 60, 63)]; return I.done(sharp=.7, sparks=[(56, 8, 'ffb0c8'), (62, 14, 'ffb0c8'), (68, 20, 'ff80a8'), (12, 30, 'c0ffa0'), (77, 22, 'c0ffa0'), (72, 9, 'ffb0c8')])
def moth():
    I = Ink(); R = random.Random(9)
    def wing(s, P, cols, n, spot, vein):
        P = [(48 + s * x, y) for x, y in P]; k = I.poly(P, 'ffffff', True); from scipy.ndimage import distance_transform_edt as edt; d = edt(k) / S; ox, oy = 48 + s * 4, 26; r = np.hypot(I.x - ox, I.y - oy); a = np.arctan2(I.y - oy, (I.x - ox) * s); t = (r / r[k].max()).clip(0, 1); q = (t + .035 * np.sin(a * n)).clip(0, 1); b = cols(q); b *= (.92 + .13 * np.sin(a * n * 2.6 + r * .4))[..., None]; b[np.sin(q * 40) > .86] *= .72
        b[d < 3.4] = ramp('fff4d0', 'ffc070')((d[d < 3.4] / 3.4)); b[(d > 2.2) & (d < 3.1) & (np.sin(a * n * 3.2) > -.1)] = C('8c3018'); b[d < .8] = C('fffbe8'); I.a[k] = b[k]
        for v in vein: I.stroke([(ox, oy), (48 + s * v[0], v[1])], lambda t: .5 * (1 - t * .5), ramp('fff0c0', 'ffc878'), round_=0)
        x, y, w = spot; x = 48 + s * x; I.blob(x, y, w, w * .92, ramp('3c1020', '3c1020')); I.blob(x, y, w * .82, w * .75, ramp('ff7820', 'ffd060', 'fff8c0'), lx=0, ly=0); I.blob(x, y, w * .52, w * .48, ramp('201040', '3858c0', '80d8ff')); I.blob(x - w * .16, y - w * .18, w * .2, w * .2, ramp('ffffff', 'ffffff')); I.glow(x, y, w * 1.8, 'ff9030', .3)
    for s in (-1, 1): wing(s, [(3, 28), (14, 30), (27, 35), (31, 44), (25, 50), (21, 58.5), (16, 52), (9, 48), (4, 38)], ramp('581c30', 'a04838', 'e89048', 'ffd890'), 9, (18.5, 42, 4.6), [(27, 42), (21, 53), (12, 47)])
    for s in (-1, 1): wing(s, [(3, 23), (13, 11), (28, 3), (42, 1), (46.5, 5), (41, 13), (40, 24), (32, 32), (18, 33), (4, 30)], ramp('682030', 'b85038', 'f0a050', 'ffe0a0'), 11, (27, 16.5, 5.6), [(42, 6), (38, 17), (34, 28), (22, 32), (30, 6)])
    for i in range(9): I.blob(48, 47 - i * 2.3, 2.2 + 1.6 * math.sin((i + 1) / 10 * PI), 2.1, ramp('783020', 'e09850', 'fff0c0') if i % 2 else ramp('501828', 'a85838', 'f0b870'))
    for k in range(26): a = k * PI / 13; I.stroke([(48, 23), (48 + math.cos(a) * 6.4, 23 + math.sin(a) * 6)], lambda t: 1.1 * (1 - t) + .15, ramp('ffd898', 'fffbe8') if k % 2 else ramp('e8a860', 'ffe8b8'))
    I.blob(48, 16.4, 4.6, 3.9, ramp('a86038', 'ffd898', 'ffffff')); [I.eye(48 + s * 3.4, 16, 'ff6020', 1.35, False, .5) for s in (-1, 1)]
    for s in (-1, 1):
        P = [(48 + s * 1.6, 13.4), (48 + s * 5, 7), (48 + s * 11, 3.4), (48 + s * 16, 2.6)]; q = path(P, 14); [I.stroke([tuple(q[i]), (q[i][0] + s * .9, q[i][1] - 3.1 * math.sin(i / 14 * PI) - .3)], lambda t: .42, ramp('ffe0a0', 'ffffff'), round_=0) or I.stroke([tuple(q[i]), (q[i][0] + s * 1.6, q[i][1] + 2.5 * math.sin(i / 14 * PI) + .3)], lambda t: .42, ramp('ffe0a0', 'ffffff'), round_=0) for i in range(2, 14)]; I.stroke(P, lambda t: .55, ramp('fff0c0', 'ffffff'), round_=0)
    for x, y, r in ((9, 41, 1), (87, 41, 1), (14, 53, .8), (82, 53, .8)): [I.poly([(x, y), (x + s * 5.4 * r, y - 4.4 * r), (x + s * 5.8 * r, y + .4), (x + s * 2.6 * r, y + 3.2 * r)], ramp('fff0c0', 'e08840'), True, ((x, y - 4), (x, y + 3))) for s in (-1, 1)]; I.blob(x, y, .8, 2.2 * r, ramp('783020', 'c07040'))
    return I.done(sharp=.65, sparks=[(R.randrange(2, 94), R.randrange(26, 59), R.choice(['ffd890', 'ff9040', 'fff8d0'])) for _ in range(18)])
ALL = [crane, dragon, fox, thunder, mountain, mooneater, tortoise, moth]
if __name__ == '__main__':
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(4) as p: r = [q.result() for q in [p.submit(f) for f in ALL]]
    a = np.hstack([np.dstack([(np.floor(x / [8, 4, 8]) * [8, 4, 8]), k * 255.]) for x, k in r]).astype(np.uint8); a[a[..., 3] == 0] = 0; out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), 'spirits.png'); Image.fromarray(a, 'RGBA').save(out); print(out, a.shape)
