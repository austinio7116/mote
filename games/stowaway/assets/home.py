#!/usr/bin/env python3
"""The end of the way: evening on the living world, with the ship set down across the water. Writes back9.png; then mote bake."""
import numpy as np, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from space import *; from back import keep250
x, y = plane(); HZ = 104.
def n1(u, seed, o=5): return fbm(np.stack([u, 0 * u + seed * 3.7, 0 * u], -1), seed, o)
def paint():
    a = pal((y / HZ).clip(0, 1), '16305c', '28548a', '5a88a8', 'c89c90', 'ffc488')
    g = a.copy(); ball(g, 128, 34, 25, giant(['c89878', 'e8c8a0', '9c6c68', 'f0dcc0', 'b08878'], 5), sun=(-.7, .45, .55), air='ffd0a0', airk=.5, tilt=.45, ring=(8, ['f0d0b0', 'c8a088', 'f8e4c8']), glowk=.1, night=.12)
    r = np.hypot(x - 128, y - 34)
    a = a * .45 + g * .55; sx, sy = 52, 93; d = np.hypot(x - sx, (y - sy) * 1.15); a += np.exp(-(d / 46) ** 2)[..., None] * C('ff9c50') * .42 + np.exp(-(d / 15) ** 2)[..., None] * C('ffd898') * .55; a = np.where((d < 6)[..., None], C('fff4d0'), a)
    p = np.stack([x / 60, y / 13, 0 * x], -1); w = fbm(p + 9, 3, 4); q = fbm(p + np.stack([w * 1.6, w, 0 * w], -1), 7, 6); k = ss(.5, .68, q) * ss(4, 22, y) * (1 - ss(88, 100, y)); lit = (q - fbm(p + np.stack([w * 1.6 - .03, w - .12, 0 * w], -1), 7, 6)) * 9
    a = a * (1 - .74 * k[..., None]) + pal((.45 + lit).clip(0, 1), '56608c', '9c7c94', 'e8a088', 'ffd8a8') * (.74 * k)[..., None]
    for i, (base, amp, sc, seed, col, hz) in enumerate(((97, 30, 46, 11, '6c7ca4', .62), (102, 24, 30, 23, '48648c', .4), (105, 17, 20, 31, '30506c', .22))):      # far hills, each nearer and darker
        top = base - amp * (n1(x / sc + i * 5, seed, 6) - .28).clip(0) * 1.7; s = np.stack([x / sc * 3, (y - top) / 16, 0 * x + i], -1); l = ridge(s, seed + 2, 5) - ridge(s + np.array([.06, .05, 0]), seed + 2, 5); c = C(col) * (1 + 3.4 * l[..., None]); c = c + (ss(.0, .5, l * 4) * .3)[..., None] * C('ffb070'); fog = (hz + .38 * ss(80, 106, y))[..., None]; c = c * (1 - fog) + C('e0a890') * fog * .8
        a = np.where((y > top)[..., None], c, a)
    X, Y = x - 146, y - 97; hull = (X / 27) ** 2 + (Y / 6.4) ** 2 < 1; nz = np.sqrt((1 - (Y / 6.4) ** 2).clip(0)); sc = C('3c4c74') * (.55 + .7 * nz[..., None]) + (ss(.2, 1, -X / 27) * nz * .5)[..., None] * C('ffb878')      # the ship
    for rx, rr in ((-13, 13), (2, 15), (16, 12)): e = np.abs(np.hypot((x - 146 - rx) / 3.2, Y / rr) - 1) < .16; a = np.where((e & (y < 104))[..., None], C('5c6c98') * (.7 + .5 * ss(-10, 8, -Y))[..., None], a)
    sc = np.where((np.abs(X) % 6.5 < .5)[..., None], sc * .7, sc); lamp = (np.abs(Y + .6) < .7) & ((X * 1.0) % 4 < 1.5) & (np.abs(X) < 22); sc = np.where(lamp[..., None], C('fff0b0'), sc); a = np.where((hull & (y < 103.5))[..., None], sc, a)
    sea = y > HZ; m = a[(np.clip((2 * HZ - y) * 1, 0, H - .01) * K).astype(int).clip(0, H * K - 1), (np.clip(x + 2.2 * np.sin(y * 2.6 + 6 * fbm(np.stack([x / 14, y / 2.2, 0 * x], -1), 5, 3)), 0, W - .01) * K).astype(int)]; c = m * .62 + C('123c5c') * .3; gl = ss(.55, .72, fbm(np.stack([x / 7, y / 1.1, 0 * x], -1), 14, 3)) * np.exp(-((x - sx) / (6 + (y - HZ) * .7)) ** 2); c += gl[..., None] * C('ffc878') * .9; a = np.where(sea[..., None], c, a)
    for i, (base, amp, sc, seed, dark, light) in enumerate(((121, 12, 40, 41, '143c40', '4c8850'), (133, 14, 26, 47, '0c2c34', '387848'), (148, 12, 30, 53, '081c28', '24583c'))):      # woods down to the shore
        big = base - amp * (n1(x / sc + 2, seed, 4) - .4) * 2; f = fbm(np.stack([x / (2.6 + i), y / (2.2 + i), 0 * x + i], -1), seed + 1, 3); f2 = fbm(np.stack([(x + .5) / (2.6 + i), (y + .7) / (2.2 + i), 0 * x + i], -1), seed + 1, 3); top = big - 4 * f - 5 * ss(.6, .8, n1(x / 3.1, seed + 5, 2)); l = (.36 + (f2 - f) * 6 + .3 * np.exp(-((y - top) / 4) ** 2)).clip(0, 1); c = C(dark) + (C(light) - C(dark)) * l[..., None] + (ss(.7, 1, l) * np.exp(-((x - sx) / 60) ** 2))[..., None] * C('ffb060') * .4; mist = (.3 - .1 * i) * ss(0, 14, y - top)[..., None]; c = c * (1 - mist) + C('88949c') * mist; a = np.where((y > top)[..., None], c, a)
    a = blur(a, (1, 1, 0)).reshape(H, K, W, K, 3).mean((1, 3)); return (a.clip(0, 1) * .84 * 255)
if __name__ == '__main__': keep250(paint(), 9)
