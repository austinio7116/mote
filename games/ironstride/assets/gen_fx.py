#!/usr/bin/env python3
"""Ironstride: fire, smoke and cloud, for src/paint.inc. fx.png is 12 pictures of 32 x 32, one above the other: 0-5 a blast from flash to embers, 6-9 four puffs of
smoke (or dust), 10 a muzzle flash, 11 a ring. Red holds how hot or how bright (16 steps), green how solid (16 steps); the game colours them.
cloud.png is a 64 x 64 tile of cloud that joins up with itself. Run, then `mote bake games/ironstride`."""
import os
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); R = np.random.RandomState(11)
def tile(n, octs, seed):
    """noise that joins up with itself, 0..1"""
    r = np.random.RandomState(seed); out = np.zeros((n, n)); amp = 1; tot = 0
    for o in octs:
        g = r.rand(o, o); t = np.arange(n) * o / n; i = t.astype(int); f = t - i; f = f * f * (3 - 2 * f); j = (i + 1) % o
        a = g[np.ix_(i, i)] * (1 - f) + g[np.ix_(i, j)] * f; b = g[np.ix_(j, i)] * (1 - f) + g[np.ix_(j, j)] * f
        out += amp * (a * (1 - f[:, None]) + b * f[:, None]); tot += amp; amp *= .55
    return out / tot
yy, xx = np.mgrid[0:32, 0:32]; X, Y = (xx - 15.5) / 15.5, (yy - 15.5) / 15.5; rad = np.hypot(X, Y)
def balls(seed, n, spread, size):
    """a heap of round billows, lit from the upper left: returns how high it stands and which way it faces"""
    r = np.random.RandomState(seed); h = np.full((32, 32), -1.); lit = np.zeros((32, 32))
    for k in range(n):
        a = r.rand() * 6.283; d = spread * np.sqrt(r.rand()); s = size * (.65 + .6 * r.rand()); cx, cy = np.cos(a) * d, np.sin(a) * d
        q = ((X - cx) ** 2 + (Y - cy) ** 2) / s ** 2; z = np.where(q < 1, np.sqrt(np.clip(1 - q, 0, 1)) * s + (.25 - d) * .3, -1.)
        l = (-(X - cx) * .5 - (Y - cy) * .75) / s + .45 * np.sqrt(np.clip(1 - q, 0, 1)); m = z > h; h[m] = z[m]; lit[m] = l[m]
    return h, lit
F = []
for f in range(6):                                                # the blast
    t = f / 5; h, lit = balls(20 + f // 3, 13, .20 + .34 * t, .42 + .06 * t); n = tile(32, (5, 10), 40 + f)
    solid = np.clip((h + .28) * 5, 0, 1) * np.clip((n + .55 - t * .62) * 3, 0, 1) if f > 2 else np.clip((h + .28) * 6, 0, 1)
    heat = np.clip(1.25 - t * .95 + lit * .30 - rad * .35 * (1 - t) + (n - .5) * (.3 + .7 * t), 0, 1)
    F.append((heat, solid * np.clip((1.02 - rad) * 6, 0, 1) * (1 - .35 * t)))
for f in range(4):                                                # smoke
    h, lit = balls(60 + f, 11, .42, .40); n = tile(32, (6, 12), 80 + f)
    F.append((np.clip(.48 + lit * .55 + (n - .5) * .25, 0, 1), np.clip((h + .12) * 2.6, 0, 1) * np.clip((1 - rad) * 3.2, 0, 1) * (.75 + .4 * n)))
an = np.arctan2(Y, X); star = .34 + .55 * np.abs(np.cos(an * 2.5 + .4)) ** 5 + .1 * np.cos(an * 7)
F.append((np.clip(1.35 - rad / star, 0, 1), np.clip((star - rad) * 7, 0, 1)))
F.append((np.clip(1 - np.abs(rad - .82) * 6, 0, 1), np.clip(1 - np.abs(rad - .82) * 6, 0, 1)))
im = np.zeros((32 * len(F), 32, 3), np.uint8)
for i, (a, b) in enumerate(F):
    im[i * 32:i * 32 + 32, :, 0] = np.round(np.clip(a, 0, 1) * 15) * 17; im[i * 32:i * 32 + 32, :, 1] = np.round(np.clip(b, 0, 1) * 15) * 17
Image.fromarray(im).save(os.path.join(HERE, 'fx.png'))
c = tile(64, (3, 6, 12, 24), 5); c = (c - c.min()) / (c.max() - c.min()); Image.fromarray((np.round(c * 15) * 17).astype(np.uint8)).convert('RGB').save(os.path.join(HERE, 'cloud.png'))
