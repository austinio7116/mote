#!/usr/bin/env python3
"""Ironstride: the mech hangar (128 x 128) and the pilots' helmets (12 of 24 x 24), modelled solid and lit, then turned into pixel art (solid.py).
The hangar is seen level from the front, the floor tipped towards you: a mech stands with its feet at (50, 74), on the plate. Writes hangar.png, helmets.png; then mote bake."""
import sys, os
import numpy as np
from concurrent.futures import ProcessPoolExecutor
from PIL import Image
from solid import *
from gen_cockpit import mn, slab, tube, curve
HERE = os.path.dirname(os.path.abspath(__file__)); N = 8; K = .42; FL = 66      # K: how far the floor tips; FL: the line where the wall meets it
R = dict(wall=['0b0f14', '141a21', '1e2730', '2a3540', '384652', '485a66'], door=['10161c', '1b242c', '28343d', '37464f', '4a5c65', '61757d'], beam=['130f0c', '2a2018', '4a3820', '785a24', 'a88030', 'd8ac48'], floor=['0c0f13', '151a20', '20272e', '2d363e', '3c474f', '4e5b62'], plate=['12161a', '20272c', '333d43', '4a565c', '667378', '8a979a'],
         haz=['3a2806', '80580c', 'c88a14', 'f0b428'], blk=['060708', '0c0e10', '15181b'], lamp=['fff0c0', 'fff8e0'], crate=['0f1a14', '1c3024', '2c4a36', '42684a', '5c8860'], red=['2e0a0a', '6a1814', 'b02c20', 'e8604c'], tube=['101216', '1e2228', '30363e', '4a525c', '727c86'])
def hang(q):
    p = q.copy(); p[:, 1] -= K * q[:, 2]; x, y, z = p[:, 0], p[:, 1], p[:, 2]; O = []; rib = lambda v, n: np.abs((v % n) - n / 2)
    wall = np.maximum(z + .0, -(z + 20)); wall = np.maximum(wall, y - FL); wall = np.maximum(wall, -slab(np.minimum(rib(x + 5, 16) - .5, rib(y, 22) - .5), z, 0, .7, .1)); O.append((wall, 'wall'))
    d = slab(np.maximum(np.abs(x - 50) - 28, np.abs(y - 42) - 25), z, 0, 2.6, .8); d = np.maximum(d, -slab(rib(y, 7) - .6, z, 3, 1.3, .3)); d = np.maximum(d, -slab(np.abs(x - 50) - .6, z, 3, 2, .3)); O.append((d, 'door'))
    e = np.maximum(np.abs(x - 50) - 29, 16 - y); fr = slab(np.abs(e - 1.6) - 1.8, z, 0, 4.4, .8); fr = np.maximum(fr, y - FL); O.append((np.where(((x + y) % 8) < 4, fr, fr + .35), 'haz')); O.append((np.where(((x + y) % 8) >= 4, fr, fr + .35), 'blk'))
    fl = np.maximum(FL - y, -(y - FL - 12)); fl = slab(-(y - FL), y * 0, 0, 1, 0) if 0 else FL - y; fl = np.maximum(-(y - FL), 0) + np.minimum(-(y - FL), 0); fl = FL - y; fl = -fl if 0 else fl
    flo = np.maximum((FL - y), y - FL - 14); g = np.minimum(rib(x + 2, 26), rib(z, 26)); flo = np.maximum(flo, -np.maximum(g - .5, y - FL - 1.2)); O.append((flo, 'floor'))
    c = (50, FL - .6, 19); O.append((np.minimum(disc(p, c, 21, 1.6, .5, 1), ring(p, (50, FL - 2, 19), 19.6, .8, 1)), 'plate')); a = np.arctan2(p[:, 2] - 19, x - 50); rr = np.hypot(x - 50, z - 19); O.append((np.maximum(np.maximum(np.abs(rr - 16.4) - 1.4, np.abs(y - FL + 2.2) - .4), .8 - 3 * np.abs((a * 12 / np.pi) % 2 - 1) + .6), 'haz'))
    for X in (12, 92):      # the gantry towers, their catwalks and arms
        s = 1 if X < 50 else -1; O.append((mn(box(p, (X - 4, 30, 9), (1.4, 40, 1.4), .3), box(p, (X + 4, 30, 9), (1.4, 40, 1.4), .3), *[rod(p, (X - 4, Y, 9), (X + 4, Y + 11, 9), .7) for Y in range(-6, 60, 11)], *[box(p, (X, Y, 9), (4.6, .9, 1.2), .2) for Y in range(-6, 66, 11)]), 'beam'))
        O.append((mn(box(p, (X + s * 5, 27, 14), (10, 1, 6), .3), box(p, (X + s * 5, 48, 14), (9, 1, 6), .3)), 'plate')); O.append((mn(*[rod(p, (X + s * 5 + i * 4.6, 20.5 + 21 * j, 19), (X + s * 5 + i * 4.6, 27 + 21 * j, 19), .45) for i in (-2, -1, 0, 1, 2) for j in (0, 1)], *[rod(p, (X - 5 + s * 5, 20.5 + 21 * j, 19), (X + 5 + s * 5, 20.5 + 21 * j, 19), .5) for j in (0, 1)]), 'haz'))
        O.append((box(p, (X + s * 13, 48, 13), (3, 2.2, 2.6), .8), 'red')); O.append((tube(p, curve([(X, 6, 13), (X + s * 7, 22, 16), (X + s * 13, 40, 14), (X + s * 13, 47, 13)]), 1), 'blk'))
    O.append((mn(*[box(p, (X, 15.6, 16), (7, 1.4, 3), .6) for X in (26, 50, 74)], *[rod(p, (X + d, 0, 16), (X + d, 15, 16), .4) for X in (26, 50, 74) for d in (-4, 4)]), 'tube')); O.append((mn(*[box(p, (X, 17.4, 16.6), (6, .7, 2.6), .3) for X in (26, 50, 74)]), 'lamp'))
    cr = mn(box(p, (112, 59.5, 12), (7, 6, 6), .7), box(p, (116, 48, 11), (5, 5, 5), .7), box(p, (122, 60, 22), (6, 5.4, 5), .7)); cr = np.maximum(cr, -np.maximum(np.minimum(np.abs(x - 112) - .5, np.abs(y - 59) - .5), 17 - z)); O.append((cr, 'crate')); O.append((mn(*[rod(p, (104 + i * 4.6, 66, 30), (104 + i * 4.6, 54, 30), 1.7, 1.7) for i in range(3)]), 'tube')); O.append((mn(*[rod(p, (104 + i * 4.6, 54, 30), (104 + i * 4.6, 51, 30), 1.7, .3) for i in range(3)]), 'red'))
    return O
def hpart(i): return i, render(hang, 128, 128 // N, R, ss=3, look=(0, i * 128 // N), flat=('lamp',), rim=.6, depth=70)
HEL = [('d8d8d0', 'f0a020', 0), ('4a6a3a', 'e8c040', 1), ('b03028', '60d0f0', 2), ('3a5a90', 'f06838', 3), ('e0b030', '50c0a0', 4), ('585860', 'e04040', 1), ('d07030', '70e0a0', 0), ('284048', 'e8e070', 3), ('8a4a90', '80d8ff', 4), ('c8b890', 'd05028', 2), ('2c2c34', '60f070', 0), ('70a8b0', 'f0c050', 3)]
def ramp(c, n=6): c = np.array([int(c[i:i + 2], 16) for i in (0, 2, 4)], float); return [''.join('%02x' % int(v) for v in np.clip((c * (.22 + .86 * i / (n - 1)) + np.array([8, 6, 22]) * (1 - i / (n - 1)) + (24 if i == n - 1 else 0)), 0, 255)) for i in range(n)]
def helm(i):
    shell, vis, kind = HEL[i]
    def f(q):
        q = turn(q, (12, 12, 0), .42 if i & 1 else -.42, 1); x, y, z = q[:, 0], q[:, 1], q[:, 2]; O = []; s = egg(q, (12, 10.5, 0), (8.2, 8.6, 8.8)); s = np.minimum(s, box(q, (12, 15, 1.6), (6.4, 4, 6.6), 2.6)); v = np.maximum(np.maximum(np.abs(y - 10.8) - (3.2 if kind != 1 else 2), np.abs(x - 12) - 6.6), 2 - z)
        if kind == 2: v = np.maximum(np.maximum(np.abs(y - 10.8 - np.abs(x - 12) * .25) - 2.2, np.abs(x - 12) - 6.8), 2 - z)
        if kind == 4: v = np.minimum(np.hypot(x - 8.8, y - 11) - 2.7, np.hypot(x - 15.2, y - 11) - 2.7); v = np.maximum(v, 2 - z)
        O.append((np.maximum(s, -(v - .5)), 'shell')); O.append((np.maximum(s + .8, v - .5), 'vis')); O.append((mn(disc(q, (3.6, 12, 0), 3, 1.2, .5, 0), disc(q, (20.4, 12, 0), 3, 1.2, .5, 0), box(q, (12, 17.6, 7.4), (2.6, 1.3, 1.6), .5)), 'met'))
        O.append((box(q, (12, 23.6, -1), (11, 2.6, 6), 2.4), 'suit')); O.append((ring(q, (12, 20.6, 0), 5.6, 1.3, 1), 'met'))
        if kind in (0, 3): O.append((np.maximum(np.maximum(s - .5, np.abs(x - 12) - 1.3), y - 7), 'vis2'))
        if kind == 1: O.append((mn(rod(q, (4, 10, -1), (3, 1.5, -2), .5), ball(q, (3, 1.6, -2), .9)), 'met'))
        if kind == 3: O.append((box(q, (12, 5.4, 5.4), (4, .9, 3.6), .4), 'met'))
        return O
    a = render(f, 24, 24, dict(shell=ramp(shell), vis=ramp(vis, 5), vis2=ramp(vis, 5), met=ramp('8a94a0', 5), suit=ramp('3a4450', 4)), ss=4, depth=40, rim=1); return i, edge(tidy(a), .5)
if __name__ == '__main__':
    with ProcessPoolExecutor(12) as e:
        A, B = e.map(hpart, range(N)), e.map(helm, range(12)); a = np.vstack([v for _, v in sorted(A, key=lambda t: t[0])]); b = np.hstack([v for _, v in sorted(B, key=lambda t: t[0])])
    a = tidy(a).astype(float); y, x = np.mgrid[0:128, 0:128]; g = np.zeros((128, 128))      # the lamps' light, falling in three soft cones
    for X in (26, 50, 74): t = np.clip((y - 18) / 56, 0, 1.2); g += np.clip(1 - np.abs(x - X) / (6 + 15 * t), 0, 1) * (y > 17) * (1 - t * .7)
    g = np.floor(np.clip(g, 0, 1.2) * 5 + ((x + y) & 1) * .5) / 5; a[..., :3] = np.clip(a[..., :3] * (.72 + .5 * g[..., None]) + np.array([20, 15, 6]) * g[..., None], 0, 255); a[..., 3] = 255
    im = Image.fromarray(a.astype(np.uint8)).convert('RGB').quantize(64, dither=0).convert('RGB'); im.save(HERE + '/hangar.png'); Image.fromarray(b).save(HERE + '/helmets.png')
