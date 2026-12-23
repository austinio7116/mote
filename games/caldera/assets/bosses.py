#!/usr/bin/env python3
"""Caldera's five guardians, 60 x 46 each: every scale, flame, plate and shard is one stroke, painted 8 times larger, then brought down.
python3 assets/bosses.py [out.png], then `mote bake`."""
import math, os, random, sys
import numpy as np
from PIL import Image
S = 8; W, H = 60, 46; PX, PY = 12, 14; PI = math.pi
C = lambda h: np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], float)
def ramp(*c): c = np.array([C(q) for q in c]); return lambda t: np.stack([np.interp(np.asarray(t) * (len(c) - 1), np.arange(len(c)), c[:, k]) for k in range(3)], -1)
def path(P, n=200):                                                          # a smooth line through some points
    P = np.array(P, float); d = np.r_[0, np.cumsum(np.hypot(*np.diff(P, axis=0).T))]; t = np.linspace(0, d[-1], n); m = np.gradient(P, d, axis=0) if len(P) > 2 else np.repeat((P[1:] - P[:1]) / d[-1], 2, 0); i = np.clip(np.searchsorted(d, t, 'right') - 1, 0, len(P) - 2); h = d[i + 1] - d[i]; u = ((t - d[i]) / h)[:, None]; h = h[:, None]
    return (2 * u ** 3 - 3 * u ** 2 + 1) * P[i] + (u ** 3 - 2 * u ** 2 + u) * h * m[i] + (3 * u ** 2 - 2 * u ** 3) * P[i + 1] + (u ** 3 - u ** 2) * h * m[i + 1]
class Ink:
    """painted on a sheet with room on every side, then set into the 60 x 46 space whole: nothing may be cut off at an edge"""
    def __init__(s): h, w = (H + 2 * PY) * S, (W + 2 * PX) * S; s.a = np.zeros((h, w, 3)); s.m = np.zeros((h, w)); s.gl = []; s.dots = []; s.shift = 0; s.y, s.x = (np.mgrid[0:h, 0:w] + .5) / S; s.y -= PY; s.x -= PX
    def put(s, X, Y, col, k=1.):
        i, j = np.floor((Y + s.shift + PY) * S).astype(int), np.floor((X + PX) * S).astype(int); ok = (i >= 0) & (i < s.a.shape[0]) & (j >= 0) & (j < s.a.shape[1]); i, j = i[ok], j[ok]; c = np.broadcast_to(col, X.shape + (3,))[ok]; k = np.broadcast_to(k, X.shape)[ok][:, None]; s.a[i, j] = s.a[i, j] * (1 - k) + c * k; s.m[i, j] = 1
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
        P = (path(list(P) + [P[0]], 120) if smooth else np.array(P, float)) + [0, s.shift]; im = Image.new('L', s.m.shape[::-1]); ImageDraw.Draw(im).polygon([tuple((q + [PX, PY]) * S) for q in P], fill=255); k = np.array(im) > 0
        if grad: (x0, y0), (x1, y1) = grad; t = (((s.x - x0) * (x1 - x0) + (s.y - s.shift - y0) * (y1 - y0)) / ((x1 - x0) ** 2 + (y1 - y0) ** 2)).clip(0, 1); s.a[k] = col(t)[k]
        else: s.a[k] = C(col)
        s.m[k] = 1; return k
    def stars(s, n, seed, c='e8f0ff', where=None): s.dots.append((n, seed, c, where))
    def glow(s, x, y, r, c, k): s.gl.append((x, y + s.shift, r, c, k))
    def eye(s, x, y, c='ffb040', r=1.5, slit=False, k=.9): s.glow(x, y, r * 3.2, c, k); s.blob(x, y, r * 1.5, r, ramp(c, 'fff4c0', 'ffffff')); slit and s.stroke([(x, y - r), (x, y + r)], lambda t: .75 * math.sin(t * PI) ** .5 + .15, ramp('300808', '300808'), round_=0)
    def done(s, sharp=.55, sparks=(), out=None):
        from scipy.ndimage import gaussian_filter as blur
        ys, xs = np.where(s.m > 0); x0, x1, y0, y1 = s.x[0, xs.min()], s.x[0, xs.max()], s.y[ys.min(), 0], s.y[ys.max(), 0]; q = min(1, (W - 1.6) / (x1 - x0), (H - 1.6) / (y1 - y0)); place = lambda lo, hi, n: min(max((n / 2) * (1 - q), .8 - lo * q), n - .8 - hi * q); tx, ty = place(x0, x1, W), place(y0, y1, H); print('drawn at %.2f' % q)
        i = np.clip(((((np.arange(H * S) + .5) / S - ty) / q + PY) * S).astype(int), 0, s.a.shape[0] - 1); j = np.clip(((((np.arange(W * S) + .5) / S - tx) / q + PX) * S).astype(int), 0, s.a.shape[1] - 1); s.a = s.a[i][:, j]; s.m = s.m[i][:, j]; Y, X = np.mgrid[0:H, 0:W] + .5; s.g = sum(((np.exp(-((X - (x * q + tx)) ** 2 + (Y - (y * q + ty)) ** 2) / (r * r * q * q)) * k)[..., None] * C(c) for x, y, r, c, k in s.gl), np.zeros((H, W, 3)))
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

FIRE = ramp('701018', 'd83818', 'ff9028', 'ffe078', 'fffff0')
def flame(I, x, y, a, l, w, col=FIRE, bend=.25): I.stroke([(x, y), (x + math.cos(a) * l * .5 - math.sin(a) * l * bend, y + math.sin(a) * l * .5 + math.cos(a) * l * bend), (x + math.cos(a) * l, y + math.sin(a) * l)], lambda t: w * (.75 + .5 * math.sin(t * PI)) * (1 - t) ** .7, col, round_=.15)
def scales(n, k=.42): return lambda t, v, w: 1 - k * (((t * n + .5 * (np.floor((v + 1) * 2.0) % 2)) % 1) > .68) + .16 * (((t * n + .5 * (np.floor((v + 1) * 2.0) % 2)) % 1) < .22)
def cracks(I, k, seed, w=.09, c=('ff6818', 'ffe070')):                         # glowing seams where cooled rock has split
    rs = np.random.RandomState(seed); P = rs.rand(26, 2) * [W, H]; D = np.sort(np.stack([np.hypot(I.x - x, I.y - y) for x, y in P]), 0); e = D[1] - D[0]; q = k & (e < .75); I.a[q] = ramp(*c)(1 - e / .75)[q]; q = k & (e >= .75) & (e < 1.7); I.a[q] = I.a[q] * .55 + C(c[0]) * .22
def salamander():
    I = Ink(); skin = ramp('400818', '8c1824', 'd83c24', 'ff8a40', 'ffd080')
    for i in range(12): t = i / 11; x, y = 39 + 12.5 * math.sin(t * 2.6), 12 + 25 * t; flame(I, x + 1, y, -.35 + t * .9, 5.6 + 1.4 * math.sin(i * 2), 1.6)
    I.stroke([(33, 25), (42, 15), (49, 18), (49.6, 29), (42, 37.4), (31, 40.6), (20, 41.4), (14.5, 38.4)], lambda t: 5.9 * (1 - t) ** .8 + .45, ramp('8c1824', 'c83020', 'f06830', 'ffb050'), ramp('ff9050', 'ffd890'), tex=scales(22))
    for s in (-1, 1):
        X = lambda x: 29 + s * x * .94; I.stroke([(X(11), 27), (X(18), 32), (X(20), 38)], lambda t: 3.4 - 1.2 * t, ramp('8c1824', 'd83c24', 'ff8a40'), ramp('ff9050', 'ffd890'), tex=scales(7)); [I.stroke([(X(20), 38), (X(16.5 + j * 2.6), 42.6 - (j == 1) * -.6)], lambda t: 1.4 * (1 - t) ** .6, ramp('f06830', 'ffe8a0', 'ffffff')) for j in range(4)]
    for i in range(15): a = -PI + .22 + i * (PI - .44) / 14; l = 9 + 3.6 * abs(math.sin(i * 1.7)); flame(I, 30 + math.cos(a) * 14, 18 + math.sin(a) * 9, a, l, 2.5, FIRE, .12 if i < 7 else -.12)
    I.blob(30, 21.5, 18, 12.6, skin, edge='ffc070', tex=lambda u, v: .68 + .22 * (np.sin(u * 22 + np.floor(v * 9) % 2 * 3) * np.sin(v * 28) > -.1)); I.poly([(14.5, 23), (22, 25.4), (30, 24.4), (38, 25.4), (45.5, 23), (42, 30.5), (35, 33.6), (30, 34.2), (25, 33.6), (18, 30.5)], ramp('300410', '901010', 'ff7018'), True, ((30, 24), (30, 35))); I.blob(30, 32, 8, 3, ramp('ff5018', 'ffb040', 'fff0a0'), lx=0, ly=-.3); I.glow(30, 31, 9, 'ff6010', .4)
    for x, l in ((18, 3.4), (21.5, 5.2), (25.5, 3), (34.5, 3), (38.5, 5.2), (42, 3.4)): I.poly([(x - 1.3, 24.4 + (l > 4) * .5), (x + 1.3, 24.4 + (l > 4) * .5), (x, 24.4 + l)], ramp('ffffff', 'ffd8a0'), False, ((x, 24), (x, 29)))
    for x in (23.5, 28, 32, 36.5): I.poly([(x - 1.1, 33.8), (x + 1.1, 33.8), (x, 30.6)], 'fff4d0')
    for s in (-1, 1): X = lambda x: 30 + s * x; I.blob(X(9.4), 17, 5.4, 4.8, ramp('300410', '701020')); I.eye(X(9.4), 17, 'ffb820', 2.9, True, .4); I.stroke([(X(3), 15.2), (X(9), 11.6), (X(16), 13.4)], lambda t: 1.9 * math.sin(t * PI) ** .6 + .3, ramp('ff8a40', 'ffe0a0', 'ff8a40'), ramp('fff0c0', 'fff0c0')); I.blob(X(2.2), 20.4, .9, .7, ramp('300410', '300410'))
    for y, r in ((11, 1.5), (14.2, 1.2), (16.8, .9)): I.blob(30, y, r, r, ramp('ff9028', 'ffe890', 'ffffff'))
    return I.done(sharp=.65, sparks=[(4, 10, 'ffb040'), (8, 5, 'ff7020'), (52, 5, 'ffe078'), (57, 9, 'ff7020'), (3, 27, 'ff7020')])
def smith():
    I = Ink(); iron = ramp('181420', '3c3644', '7c7480', 'c8bcc0', 'fff4e8'); brass = ramp('4c2418', 'a86028', 'f0b050', 'fff0a8')
    for i in range(9): flame(I, 22 + i * 2, 8, -PI / 2 + (i - 4) * .1, 7 + 2 * abs(math.sin(i * 2)), 1.9)
    for s in (-1, 1):
        X = lambda x: 30 + s * x; I.stroke([(X(15), 15), (X(22), 16), (X(27), 10), (X(27.4), 1.5)], lambda t: 4.4 * (1 - t) ** .7 + .2, ramp('6c3420', 'c88038', 'ffd078', 'fffce0'), ramp('ffe0a0', 'ffffff'), tex=lambda t, v, w: 1 - .34 * ((t * 9) % 1 > .74)); [I.stroke([(X(17 + j * 1.2), 30 + j * 3.4), (X(21), 34 + j * 4)], lambda t: 1.1 - .4 * t, ramp('5c5460', 'b0a4a8')) for j in range(3)]
    k = I.poly([(12, 15), (16, 8.5), (23, 5.4), (30, 4.6), (37, 5.4), (44, 8.5), (48, 15), (49.5, 25), (47, 34), (41, 41), (30, 44), (19, 41), (13, 34), (10.5, 25)], 'ffffff', True); u, v = (I.x - 30) / 20, (I.y - 24) / 20; l = (.62 - u * .34 - v * .34 - .3 * (u * u + v * v) + .07 * np.sin(I.x * 1.7 + np.sin(I.y * 1.3) * 2) * np.sin(I.y * 1.9)).clip(0, 1); I.a[k] = iron(l)[k]
    for P in ([(30, 5), (30, 14)], [(15, 27), (20, 31), (21, 40)], [(45, 27), (40, 31), (39, 40)]): I.stroke(P, lambda t: .55, ramp('100c14', '100c14'), round_=0)
    I.stroke([(11, 16.6), (20, 13.6), (30, 12.8), (40, 13.6), (49, 16.6)], lambda t: 2.6, brass, ramp('fff0b8', 'fff0b8'), tex=lambda t, v, w: 1 - .22 * (np.abs(v) > .62)); I.stroke([(30, 4), (30, 13)], lambda t: 2, brass, ramp('fff0b8', 'fff0b8'))
    for s in (-1, 1):
        X = lambda x: 30 + s * x; I.poly([(X(3.6), 21.6), (X(8), 18), (X(16), 17.6), (X(16.6), 23), (X(11), 26.6), (X(5), 25.6)], ramp('08040c', '2c0c10'), True, ((30, 17), (30, 27))); I.glow(X(10.6), 22, 5, 'ff6818', .55); I.blob(X(10.6), 22, 4, 2.7, ramp('ff5010', 'ffb038', 'fffbe0'), s * -.12, lx=0, ly=0); I.stroke([(X(3), 20), (X(9), 17.6), (X(17.4), 15.8)], lambda t: 1.7, ramp('8c8088', 'fff0e0', '9c9098')); [I.blob(X(x), y, 1.15, 1.15, brass, edge='fff8d0') for x, y in ((16.6, 14.8), (11, 13.4), (16.4, 29.6), (13.6, 35.6))]
    I.poly([(27.6, 14.6), (32.4, 14.6), (34.6, 28), (32.6, 30.4), (27.4, 30.4), (25.4, 28)], brass, False, ((37, 30), (27, 14))); I.stroke([(29, 15.6), (28.2, 28)], lambda t: .5, ramp('fff8d0', 'ffe090'), round_=0)
    k = I.poly([(18.5, 32.4), (30, 31.6), (41.5, 32.4), (39.6, 39.6), (30, 41.6), (20.4, 39.6)], '100408', True); I.a[k] = ramp('fff8c0', 'ffb030', 'f04810', '701010')((np.abs(I.y - 37.4) / 5 + .16 * np.sin(I.x * 1.4 + np.sin(I.y) * 2)).clip(0, 1))[k]; I.glow(30, 37, 10, 'ff6010', .4)
    for x in np.linspace(20.6, 39.4, 7): I.stroke([(x, 31.8), (30 + (x - 30) * .94, 41.4)], lambda t: .85, ramp('c8bcc0', '4c4450'), round_=.8)
    I.stroke([(18, 32.2), (30, 31.2), (42, 32.2)], lambda t: 1, ramp('807480', 'e8dcd8', '807480')); return I.done(sharp=.6, sparks=[(16, 3, 'ffb040'), (44, 3, 'ff7020'), (39, 1, 'ffe078'), (5, 28, 'ff7020'), (55, 30, 'ffb040')])
def shard(I, x, y, a, l, w, c=('4c2090', 'a050e0', 'f0a8ff', 'ffffff')):       # a splinter of glass: one bright face, one dark, a white edge
    dx, dy = math.cos(a), math.sin(a); nx, ny = -dy, dx; P = lambda u, v: (x + dx * l * u + nx * w * v, y + dy * l * u + ny * w * v); up = nx * -.5 + ny * -.8 > 0; f, g = (c[2:], c[:2]) if up else (c[:2], c[2:])
    I.poly([P(0, 0), P(.28, 1), P(1, 0)], ramp(*f), False, (P(0, 0), P(1, 0))); I.poly([P(0, 0), P(.28, -1), P(1, 0)], ramp(*g), False, (P(0, 0), P(1, 0))); I.stroke([P(.04, 0), P(1, 0)], lambda t: .34, ramp('f0c0ff', 'ffffff'), round_=0)
def queen():
    I = Ink(); I.glow(30, 18, 20, 'a040ff', .22)
    for t, l, w in ((-2.95, 19, 2), (-.19, 19, 2), (-2.62, 24, 2.5), (-.52, 24, 2.5), (-2.27, 23, 2.5), (-.87, 23, 2.5), (-1.93, 22, 2.6), (-1.21, 22, 2.6), (-1.57, 19, 3)): shard(I, 30 + math.cos(t) * 7, 19.5 + math.sin(t) * 7, t, l * .70, w)
    for s in (-1, 1): [shard(I, 30 + s * (3 + j * 2.6), 33 + j * .6, PI / 2 - s * (.16 + j * .23), 12.5 + j * 1.3, 3.4, ('30105c', '6c2cb0', 'c070f0', 'f8d0ff') if j % 2 else ('4c1c80', '9040d0', 'e898ff', 'ffffff')) for j in (4, 3, 2, 1, 0)]
    shard(I, 30, 31, PI / 2, 13.5, 3.6, ('7c2cb8', 'c058e8', 'ffc8ff', 'ffffff'))
    for s in (-1, 1): [I.stroke([(30 + s * 5, 11 + j), (30 + s * (11 + j * .7), 18 + j), (30 + s * (10.5 + j * 1.3), 27 + j), (30 + s * (13.5 + j * 1.7), 36 + j)], lambda t: 1.4 * (1 - t * .75), ramp('8040d0', 'd890ff', 'ffffff'), ramp('f0c8ff', 'ffffff')) for j in (3, 2, 1, 0)]
    I.stroke([(30, 27), (30, 35)], lambda t: 2.5, ramp('9058b8', 'e8c8f0')); F = [(21.4, 14), (30, 8.6), (38.6, 14), (38, 23), (34, 29.4), (30, 32.6), (26, 29.4), (22, 23)]; c = (30, 21)
    for i, v in enumerate((.97, 1., .78, .62, .55, .66, .8, .92)): I.poly([F[i], F[(i + 1) % 8], c], ramp('8c58b8', 'd8b0f0', 'fff8ff', 'ffffff')(v)[None][0].astype(int).tolist() and '%02x%02x%02x' % tuple(int(q) for q in ramp('8c58b8', 'd8b0f0', 'fff4ff')(v)))
    for s in (-1, 1): X = lambda x: 30 + s * x; I.poly([(X(1.4), 21), (X(4), 18.4), (X(8), 17.4), (X(7), 21.4), (X(4), 22.4)], '3c0c50'); I.glow(X(4.7), 20.2, 3, 'ff5020', .45); I.poly([(X(2.6), 20.8), (X(4.6), 19), (X(7), 18.6), (X(6), 21), (X(4.2), 21.5)], ramp('fff0a0', 'ff6020'), False, ((30, 18), (30, 22))); I.stroke([(X(1.8), 18.6), (X(4.4), 16.4), (X(8), 15.6)], lambda t: .6 * (1 - t * .5), ramp('6c2098', '9040c0'), round_=0); I.stroke([(X(5), 22.6), (X(4.6), 27)], lambda t: .4, ramp('ff7030', 'ffc080'), round_=0)
    I.poly([(30, 21), (31.2, 25), (30, 25.8), (28.8, 25)], 'b888d8'); I.poly([(27, 28), (30, 27.2), (33, 28), (30, 29.6)], ramp('e03878', '901050'), False, ((30, 27), (30, 30))); I.poly([(30, 9.4), (32, 12.8), (30, 16.2), (28, 12.8)], ramp('fff0a0', 'ff7828', 'c02048'), False, ((29, 9), (31, 16))); I.glow(30, 12.6, 4, 'ff8030', .4)
    return I.done(sharp=.6, sparks=[(6, 8, 'f0c0ff'), (54, 10, 'f0c0ff'), (12, 28, 'c070ff'), (48, 27, 'c070ff'), (3, 20, 'ffffff')])
def moth():
    from scipy.ndimage import distance_transform_edt as edt
    I = Ink()
    def wing(s, P, cols, n, spot, vein, seed):
        P = [(30 + s * x, y) for x, y in P]; k = I.poly(P, 'ffffff', True); d = edt(k) / S; ox, oy = 30 + s * 2, 19; r = np.hypot(I.x - ox, I.y - oy); a = np.arctan2(I.y - oy, (I.x - ox) * s); t = (r / r[k].max()).clip(0, 1); b = cols((t + .05 * np.sin(a * n)).clip(0, 1)); b *= (.88 + .2 * np.sin(a * n * 2.4 + r * .7))[..., None]; e = d + .8 * np.sin(a * 23) + .5 * np.sin(a * 51)
        b[e < 2.6] = ramp('fff8c0', 'ffa030', 'd83010', '300810')((e[e < 2.6] / 2.6).clip(0, 1)); I.a[k] = b[k]; [I.stroke([(ox, oy), (30 + s * v[0], v[1])], lambda t: .42 * (1 - t * .6), ramp('ffb060', 'e84818'), round_=0) for v in vein]
        x, y, w = spot; x = 30 + s * x; I.blob(x, y, w, w * .9, ramp('140810', '140810')); I.blob(x, y, w * .8, w * .72, ramp('e83808', 'ffb030', 'fff8b0'), lx=0, ly=0); I.stroke([(x, y - w * .6), (x, y + w * .6)], lambda t: .75 * math.sin(t * PI) ** .5 + .1, ramp('200408', '200408'), round_=0); I.blob(x - .9, y - 1, .6, .6, ramp('ffffff', 'ffffff')); I.glow(x, y, w * 1.7, 'ff5010', .35)
    ash = ramp('2c2430', '5c5060', '9c9098', 'dcd0cc')
    for s in (-1, 1): wing(s, [(2, 22), (11, 23), (21, 28), (23.5, 35), (18, 38), (15, 44.5), (10.5, 40), (4, 31)], ash, 8, (13.6, 33, 3.2), [(20, 33), (14, 41)], 1)
    for s in (-1, 1): wing(s, [(2, 17), (9, 8), (20, 2), (28.5, 1.5), (27, 9), (27.6, 16), (22, 22.6), (12, 25), (3, 23)], ash, 9, (17.6, 12, 4.4), [(26, 4), (25, 16), (16, 23)], 2)
    for i in range(8): I.blob(30, 38 - i * 2.1, 1.7 + 1.5 * math.sin((i + 1) / 9 * PI), 1.8, ramp('3c2c34', 'a89498', 'fff0e8') if i % 2 else ramp('701410', 'e84818', 'ffc060'))
    for k in range(22): a = k * PI / 11; I.stroke([(30, 18.6), (30 + math.cos(a) * 5, 18.6 + math.sin(a) * 4.8)], lambda t: 1 * (1 - t) + .15, ramp('c8b8b8', 'ffffff') if k % 2 else ramp('847880', 'e8dcd8'))
    I.blob(30, 12.6, 3.8, 3.2, ramp('6c5c68', 'dcd0d0', 'ffffff')); [I.eye(30 + s * 2.7, 12.2, 'ff3810', 1.25, False, .5) for s in (-1, 1)]
    for s in (-1, 1):
        P = [(30 + s * 1.2, 10), (30 + s * 4, 5), (30 + s * 8, 2.4), (30 + s * 12, 1.6)]; q = path(P, 11); [I.stroke([tuple(q[i]), (q[i][0] + s * dx, q[i][1] + dy * math.sin(i / 11 * PI))], lambda t: .4, ramp('e8d8d0', 'ffffff'), round_=0) for i in range(2, 11) for dx, dy in ((.6, -2.2), (1.2, 2))]; I.stroke(P, lambda t: .5, ramp('fff0e0', 'ffffff'), round_=0)
    return I.done(sharp=.65, sparks=[(5, 30, 'ffa030'), (54, 31, 'ffa030'), (3, 38, 'ff6018'), (57, 40, 'ff6018'), (24, 43, 'ffd070'), (37, 44, 'ff6018')])
def heart():
    I = Ink(); I.glow(30, 24, 24, 'ff3008', .2)
    for P, w in (([(24, 13), (20, 6), (12, 4), (6, 7)], 3.6), ([(37, 13), (41, 6), (49, 3.5), (55, 6.5)], 3.6), ([(31, 13), (29, 6), (32, 0)], 4.2)): I.stroke(P, lambda t: w * (1 - .3 * t), ramp('6c1018', 'b82820', '701418'), ramp('ff8050', 'ffa060'), tex=lambda t, v, ww: 1 - .4 * ((t * 7) % 1 > .72)); x, y = P[-1]; I.blob(x, y, w * .62, w * .62, ramp('ff5010', 'ffc040', 'fffbd0'), lx=0, ly=0)
    k = I.poly([(30, 45), (20, 38.6), (11.5, 29), (9.4, 19), (14, 10.6), (22, 8.6), (30, 12.6), (38, 8.6), (46, 10.6), (50.6, 19), (48.5, 29), (40, 38.6)], 'ffffff', True); u, v = (I.x - 30) / 21, (I.y - 24) / 20; n = np.sin(I.x * .9 + np.sin(I.y * .7) * 2) * np.sin(I.y * 1.1 + 1); l = (.55 - u * .36 - v * .34 - .28 * (u * u + v * v) + .1 * n).clip(0, 1); I.a[k] = ramp('200408', '5c1014', 'a82820', 'e86038', 'ffc080')(l)[k]; cracks(I, k, 11)
    for P in ([(14, 12), (19, 17), (14, 24), (18, 32), (25, 38)], [(46, 13), (43, 21), (47, 27), (41, 34)], [(30, 44), (32, 38), (28, 34)], [(24, 10), (26, 14)]): I.stroke(P, lambda t: 1.15 * (1 - t * .55), ramp('ffe070', 'ff8020', 'ffd060'), ramp('fffbd0', 'fffbd0'), round_=.2)
    I.blob(30, 23.4, 12.4, 9.8, ramp('180206', '4c0c10', '802018')); I.stroke([(17.8, 23.4), (23, 16), (30, 13.8), (37, 16), (42.2, 23.4)], lambda t: 1.9 * math.sin(t * PI) ** .4 + .2, ramp('8c2018', 'f08050', 'ffc890', 'a83020'), ramp('ffd8a0', 'ffd8a0')); I.stroke([(17.8, 23.4), (23, 30.6), (30, 32.8), (37, 30.6), (42.2, 23.4)], lambda t: 1.6 * math.sin(t * PI) ** .4 + .2, ramp('601014', 'a83020', '601014'))
    r = np.hypot((I.x - 30) / 8.1, (I.y - 23.4) / 7.5); q = r < 1; an = np.arctan2(I.y - 23.4, I.x - 30); I.a[q] = (ramp('fffbd0', 'ffd040', 'ff8010', 'b02008', '400408')(r.clip(0, 1)) * (.85 + .2 * np.sin(an * 21 + np.sin(r * 9)))[..., None])[q]; I.stroke([(30, 16.8), (30, 30)], lambda t: 1.9 * math.sin(t * PI) ** .8 + .1, ramp('100204', '100204'), round_=0); I.blob(26.4, 20, 1.6, 1.4, ramp('ffffff', 'ffffff')); I.blob(33, 27.4, .8, .7, ramp('fff0b0', 'ffffff')); I.glow(30, 23.4, 12, 'ff8010', .3)
    return I.done(sharp=.6, sparks=[(4, 22, 'ff7020'), (56, 24, 'ff7020'), (8, 36, 'ffb040'), (52, 38, 'ffb040'), (15, 43, 'ff7020')])
ALL = [salamander, smith, queen, moth, heart]
if __name__ == '__main__':
    r = [f() for f in ALL]; a = np.hstack([np.dstack([(np.floor(x / [8, 4, 8]) * [8, 4, 8]), k * 255.]) for x, k in r]).astype(np.uint8); a[a[..., 3] == 0] = 0; out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '../paintings/bosses.png'); Image.fromarray(a, 'RGBA').save(out); print(out, a.shape)
