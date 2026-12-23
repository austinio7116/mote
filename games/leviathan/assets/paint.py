#!/usr/bin/env python3
"""The brushes the painters share."""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_edt as edt, gaussian_filter as blur
HERE = os.path.dirname(os.path.abspath(__file__)); W = 128
C = lambda h: np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], float)
BAY = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16
def q565(a, dither=True):
    h, w = a.shape[:2]; q = np.array([8, 4, 8]); d = np.tile(BAY, (h // 4 + 1, w // 4 + 1))[:h, :w, None] if dither else .5; return (np.floor((a.clip(0, 255) + d * q) / q) * q).clip(0, 255).astype(np.uint8)
def few(o, solid, n):                                                      # at most n colours: the rarest go to the nearest that stays (a picture with more than 255 takes twice the room)
    v, back, c = np.unique(o[solid], axis=0, return_inverse=True, return_counts=True); back = back.ravel(); L = np.array([.55, .77, .35])
    if len(v) <= n: return o
    u = v.astype(float) * L; alive = np.ones(len(v), bool); to = np.arange(len(v)); D = ((u[:, None] - u[None]) ** 2).sum(-1); np.fill_diagonal(D, 1e12); c = c.astype(float)
    while alive.sum() > n:                                                 # fold the pair that shows least: near in colour and seldom used
        E = D * np.minimum(c[:, None], c[None]); i, j = np.unravel_index(np.argmin(E), E.shape); i, j = (i, j) if c[i] <= c[j] else (j, i); to[to == i] = j; c[j] += c[i]; alive[i] = False; D[i] = D[:, i] = 1e12
    o = o.copy(); o[solid] = v[to[back]]; return o
def save(a, n, alpha=None, dither=True, colours=250):
    o = q565(a, dither); solid = np.ones(o.shape[:2], bool) if alpha is None else np.asarray(alpha) > .5
    if len(np.unique(o[solid], axis=0)) < 900: o = few(o, solid, colours)
    im = Image.fromarray(o) if alpha is None else Image.fromarray(np.dstack([o, (alpha * 255).astype(np.uint8)])); im.save(os.path.join(HERE, n + '.png')); print(n, im.size)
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
def curve(P, n=8):
    out = []
    for i in range(len(P) - 1):
        p0, p1, p2, p3 = P[max(i - 1, 0)], P[i], P[i + 1], P[min(i + 2, len(P) - 1)]
        for t in range(n): u = t / n; out.append(tuple(.5 * (2 * b + (c - a) * u + (2 * a - 5 * b + 4 * c - d) * u * u + (3 * b - a - 3 * c + d) * u ** 3) for a, b, c, d in zip(p0, p1, p2, p3)))
    return out + [P[-1]]
def mask(w, h, fn, k=4): im = Image.new('L', (w * k, h * k)); fn(ImageDraw.Draw(im), k); return np.array(im.resize((w, h), Image.BOX), float) / 255
def tube(P, r0, r1, w, h):
    def f(d, k):
        for i in range(len(P) - 1):
            for t in range(10): q = (i + t / 10) / (len(P) - 1); r = r0 + (r1 - r0) * q; x = P[i][0] + (P[i + 1][0] - P[i][0]) * t / 10; y = P[i][1] + (P[i + 1][1] - P[i][1]) * t / 10; d.ellipse([(x - r) * k, (y - r) * k, (x + r) * k, (y + r) * k], fill=255)
    return mask(w, h, f, 3)
def round3(m, c0, c1, r=7):                                               # a soft round shape from its mask
    d = np.sqrt(np.minimum(edt(m > .5) / r, 1)); gy, gx = np.gradient(blur(d, .7)); l = (.5 + gy * 2.4 + gx * 1.3).clip(0, 1); return C(c0) + (C(c1) - C(c0)) * l[..., None]
class Thing:                                                                                        # solid little objects: charms, stops on the river, what you meet
    def __init__(s, w, h, k=6): s.w, s.h, s.k = w, h, k; s.L = []; s.eyes = []
    def add(s, c0, c1, fn, r=6): s.L.append((mask(s.w, s.h, lambda d, k: fn(d, k), s.k) > .45, c0, c1, r))
    def poly(s, c0, c1, p, r=6): s.add(c0, c1, lambda d, k: d.polygon([(x * k, y * k) for x, y in p], fill=255), r)
    def ell(s, c0, c1, x, y, a, b, r=6): s.add(c0, c1, lambda d, k: d.ellipse([(x - a) * k, (y - b) * k, (x + a) * k, (y + b) * k], fill=255), r)
    def tube(s, c0, c1, P, r0, r1): s.L.append((tube(P, r0, r1, s.w, s.h) > .45, c0, c1, 4))
    def line(s, c, P, w=1): s.add(c, c, lambda d, k: d.line([(x * k, y * k) for x, y in P], fill=255, width=int(w * k), joint='curve'))
    def eye(s, x, y, r, c, slit=0): s.eyes.append((x, y, r, c, slit))
    def done(s, edge='180814'):
        a = np.zeros((s.h, s.w, 3)); al = np.zeros((s.h, s.w), bool); cr, ed = C(edge), None
        for m, c0, c1, r in s.L:
            if c0 != c1:
                o = np.zeros_like(m)
                o[1:] |= m[:-1]; o[:-1] |= m[1:]; o[:, 1:] |= m[:, :-1]; o[:, :-1] |= m[:, 1:]
                a[o & ~m] = cr; al |= o; a[m] = round3(m.astype(float), c0, c1, r)[m]
            else: a[m] = C(c0); al |= m
        X, Y = grid(s.w, s.h)
        for x, y, r, c, sl in s.eyes:
            d = np.hypot(X + .5 - x, Y + .5 - y); a[(d < r * 1.7) & al] = a[(d < r * 1.7) & al] * .4 + C(c) * .35; a[d < r] = C(c); a[d < r * .55] = C('fffbe0'); al |= d < r
            if sl: a[(abs(X + .5 - x) < .6) & (abs(Y + .5 - y) < r * .8)] = cr
        return a, al
def tsheet(I, n): save(np.hstack([a for a, _ in I]), n, np.hstack([m.astype(float) for _, m in I]), dither=False)
def soften(a, m, k=.42):                                                  # a near-black edge takes a dark tone of whatever it goes round
    a = np.array(a, float); m = np.asarray(m) > 0; h, w = m.shape; p = np.pad(m, 1); rim = m & ~(p[:-2, 1:-1] & p[2:, 1:-1] & p[1:-1, :-2] & p[1:-1, 2:]) & (a.max(-1) < 64); o = a.copy()
    for y, x in zip(*np.nonzero(rim)):
        q = [a[v, u] for v in range(max(0, y - 1), min(h, y + 2)) for u in range(max(0, x - 1), min(w, x + 2)) if m[v, u] and a[v, u].max() >= 64]
        if q: o[y, x] = np.mean(q, 0) * k + C('140c28') * .3
    return o
