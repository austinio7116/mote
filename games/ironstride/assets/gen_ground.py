#!/usr/bin/env python3
"""Ironstride: ground.png, five 64 x 64 tiles that repeat without a seam, one for each kind of world (dust, tundra, verdant,
cinder, lunar). Grey is how bright the ground is there: 176 leaves it alone. Pure white on the cinder tile is glowing rock.
Run, then `mote bake games/ironstride`. src/ground.inc lays them over the land at two sizes."""
import os
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); N = 64; Y, X = np.mgrid[0:N, 0:N].astype(float)
def noise(R, lo, hi, sx=1, sy=1):
    """noise that wraps round, keeping waves of lo to hi to the tile (stretched by sx, sy); spread 1 about 0"""
    f = np.fft.fft2(R.standard_normal((N, N))); k = np.fft.fftfreq(N) * N; r = np.hypot(k[None] * sx, k[:, None] * sy)
    v = np.fft.ifft2(f * ((r >= lo) & (r <= hi))).real; return v / v.std()
def cells(R, n):
    """distance to the nearest and second nearest of n points, wrapping"""
    p = R.uniform(0, N, (n, 2)); dx = np.abs(X[..., None] - p[:, 0]); dy = np.abs(Y[..., None] - p[:, 1]); d = np.sort(np.hypot(np.minimum(dx, N - dx), np.minimum(dy, N - dy)), -1); return d[..., 0], d[..., 1]
def stones(R, a, n, r0, r1, lit, dark):
    """small stones: a lit side towards the sun (up and right in the tile), a shaded side away from it"""
    for _ in range(n):
        x, y, r = R.uniform(0, N), R.uniform(0, N), R.uniform(r0, r1); dx = (X - x + N / 2) % N - N / 2; dy = (Y - y + N / 2) % N - N / 2; d = np.hypot(dx, dy) / r; s = (dx - dy) / (r * 1.5)
        a[d < 1] = (176 + np.where(s > 0, lit, -dark) * np.clip(np.abs(s), .3, 1))[d < 1]
def dust():
    R = np.random.default_rng(3); w = noise(R, 1, 4) * 5; a = 176 + 20 * np.sin((Y * 9 + X * 2) * 2 * np.pi / N + w * .45) + noise(R, 10, 30) * 9 + noise(R, 1, 3) * 8; stones(R, a, 16, .8, 2.0, 60, 80); return a
def tundra():
    R = np.random.default_rng(5); a = 182 + noise(R, 1, 6, 2.2, 1) * 13 + noise(R, 14, 32) * 6; a[R.random((N, N)) < .012] = 250; stones(R, a, 5, .8, 1.6, -40, 90); return a
def verdant():
    R = np.random.default_rng(7); t = noise(R, 14, 32, 1, .5); a = 172 + t * 18 + noise(R, 2, 7) * 13; a[(t > 1.5)] += 22; a[(t < -1.6)] -= 30; stones(R, a, 4, .8, 1.5, 30, 60); return a
def cinder():
    R = np.random.default_rng(11); d0, d1 = cells(R, 15); e = d1 - d0; a = 184 + noise(R, 4, 24) * 12 + np.clip(e - 3, 0, 5) * 3; a[e < 2.2] = 96; g = (e < 1.1) & (noise(R, 1, 3) > .15); a = np.clip(a, 0, 240); a[g] = 255; return a
def lunar():
    R = np.random.default_rng(13); a = 176 + noise(R, 8, 30) * 10 + noise(R, 1, 4) * 8
    for r in [9, 6.5, 5, 4, 3.4, 3, 2.6, 2.4, 2.2, 2, 1.8, 1.8, 1.6]:
        x, y = R.uniform(0, N, 2); dx = (X - x + N / 2) % N - N / 2; dy = (Y - y + N / 2) % N - N / 2; d = np.hypot(dx, dy) / r; s = (dx - dy) / (r * 1.42)
        a = np.where(d < .85, 158 - s * 44, a); a = np.where((d >= .85) & (d < 1.15), 190 + s * 46, a)
    return a
out = np.concatenate([np.clip(f(), 0, 255 if f is cinder else 238) for f in (dust, tundra, verdant, cinder, lunar)], 1); q = np.where(out > 250, 255, np.minimum(np.round(out / 17) * 17, 238)).astype(np.uint8)
Image.fromarray(np.stack([q] * 3, -1)).save(os.path.join(HERE, 'ground.png')); print('ground.png')
