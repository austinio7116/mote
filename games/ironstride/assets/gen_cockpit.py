#!/usr/bin/env python3
"""Ironstride: the three cockpits, modelled solid and lit, then turned into pixel art (solid.py). Writes cockpit_a|b|c.png, 160 x 152: the screen lies 16 px in and 12 px down, so the
frame can sway with the walk. What is see-through is the canopy. The game draws into the screens (S in here, SCREENS in hud.c) and into the slots in the side posts.
gen_cockpit.py [a b c]; then mote bake."""
import sys, os
import numpy as np
from concurrent.futures import ProcessPoolExecutor
from PIL import Image
from solid import *
HERE = os.path.dirname(os.path.abspath(__file__)); W, H, N = 160, 152, 8
SCR = [(20, 112, 51, 137), (61, 110, 98, 137), (108, 112, 139, 137)]      # left, middle, right: x0 y0 x1 y1, inclusive
SLOT = [(20, 46, 24, 92), (135, 46, 139, 92)]                             # heat, throttle
def mn(*l):
    a = l[0]
    for b in l[1:]: a = np.minimum(a, b)
    return a
def poly(q, P):      # how far from the edge of a flat shape, less than 0 inside it
    P = np.array(P, float); x, y = q[..., 0], q[..., 1]; d = np.full(x.shape, 1e9); s = np.ones(x.shape)
    for i in range(len(P)):
        a, b = P[i], P[i - 1]; e = b - a; wx, wy = x - a[0], y - a[1]; t = np.clip((wx * e[0] + wy * e[1]) / (e @ e), 0, 1); bx, by = wx - e[0] * t, wy - e[1] * t; d = np.minimum(d, bx * bx + by * by)
        c1, c2, c3 = y >= a[1], y < b[1], e[0] * wy > e[1] * wx; s = np.where((c1 & c2 & c3) | (~c1 & ~c2 & ~c3), -s, s)
    return s * np.sqrt(d)
def slab(a, z, z0, th, r):      # what lies where a < 0, th thick on either side of z0, with rounded edges
    u, v = a + r, np.abs(z - z0) - th + r; return np.sqrt(np.maximum(u, 0) ** 2 + np.maximum(v, 0) ** 2) + np.minimum(np.maximum(u, v), 0) - r
def tube(q, P, r): return mn(*[rod(q, P[i], P[i + 1], r) for i in range(len(P) - 1)])
def curve(P, n=10):
    P = np.array(P, float); Q = np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]]); o = []
    for i in range(len(P) - 1):
        a, b, c, d = Q[i:i + 4]; o += [.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3) for t in np.linspace(0, 1, n)[:-1]]
    return o + [P[-1]]
ST = dict(edge=['1a1c22', '3a3f4a', '6b7280', 'a4acb8', 'dfe4ea'], rub=['08090c', '14161b', '23262e', '363b45'], scr=['0a1210', '0a1210'], slot=['050708', '0a0d0e', '12171a'], red=['3a0c0c', '8c1c18', 'e84030', 'ffb090'], amb=['3c2408', '94540c', 'f0a020', 'ffe8a0'], grn=['0c2c14', '1c7030', '50e070', 'd0ffd0'], wht=['2c2e34', '6a6e78', 'b4b8c0', 'f4f4f0'], haz=['4a3208', '9c6c10', 'dca01c', 'ffd860'], blk=['0a0a0e', '16161c', '24242c'])
HULL = dict(a=['0e1216', '1c2329', '2c363d', '3f4c54', '56666e', '71838b', '93a5ab'], b=['14110e', '282219', '433a2b', '625640', '84765a', 'a89a7a', 'ccc0a0'], c=['120c0e', '251a1c', '3c2b2c', '574041', '74595a', '937779', 'b59c9c'])
PAD = dict(a=['0e1014', '1a1e24', '2a2f38', '3c4350', '525b6a'], b=['1a0e0a', '341c12', '54301e', '74462c', '94603e'], c=['0c0e12', '181c22', '282e36', '3a424c', '505a66'])
WIN = dict(a=[(42, 15), (118, 15), (133, 27), (128, 101), (108, 101), (102, 95), (58, 95), (52, 101), (32, 101), (27, 27)],
           b=[(52, 14), (108, 14), (126, 22), (134, 40), (134, 100), (118, 97), (98, 94.5), (62, 94.5), (42, 97), (26, 100), (26, 40), (34, 22)],
           c=[(46, 21), (114, 21), (131, 36), (131, 84), (118, 98), (42, 98), (29, 84), (29, 36)])
def scene(k):
    def f(q):
        x, y, z = q[..., 0], q[..., 1], q[..., 2]; w = poly(q, WIN[k]); O = []; hull = slab(-(w - 4.5), z, 0, 9, 2.2)      # the outer shell, thick and near
        dz = 10 + (y - 100) * .16; dash = slab(np.maximum(-(w - 5), 101 - y), z, dz, 9, 3)      # the dashboard leans towards you
        hull = smin(hull, dash, 2)
        for g in dict(a=[((0, 30, 9), (30, 0.7, 2)), ((160, 30, 9), (30, .7, 2)), ((80, 0, 9), (.7, 9, 2)), ((0, 96, 9), (26, .7, 2)), ((160, 96, 9), (26, .7, 2)), ((44, 0, 9), (.7, 9, 2)), ((116, 0, 9), (.7, 9, 2))],
                      b=[((80, 6, 9), (30, .7, 2)), ((14, 60, 9), (.7, 34, 2)), ((146, 60, 9), (.7, 34, 2))], c=[((14, 34, 9), (14, .7, 2)), ((146, 34, 9), (14, .7, 2)), ((14, 98, 9), (14, .7, 2)), ((146, 98, 9), (14, .7, 2)), ((60, 8, 9), (.7, 12, 2)), ((100, 8, 9), (.7, 12, 2))])[k]: hull = np.maximum(hull, -box(q, g[0], g[1], .3))
        for x0, y0, x1, y1 in SCR + SLOT: hull = np.maximum(hull, -box(q, ((x0 + x1 + 1) / 2, (y0 + y1 + 1) / 2, 20), ((x1 - x0 + 1) / 2 + .2, (y1 - y0 + 1) / 2 + .2, 18), .3))
        O.append((hull, 'hull')); O.append((slab(np.abs(w - 3) - 2.2, z, 0, 5.5, 1.4), 'edge')); O.append((slab(np.abs(w - .5) - 1.1, z, -1, 3.4, 1), 'rub'))      # the metal lip, and the seal of the glass
        for i, (x0, y0, x1, y1) in enumerate(SCR + SLOT):
            c = ((x0 + x1 + 1) / 2, (y0 + y1 + 1) / 2); h = ((x1 - x0 + 1) / 2, (y1 - y0 + 1) / 2); fr = 1.7 if i < 3 else 1.0; e = np.maximum(np.abs(x - c[0]) - h[0], np.abs(y - c[1]) - h[1]); zz = 10 + (c[1] - 100) * .16 if i < 3 else 0
            O.append((slab(np.abs(e - fr / 2) - fr / 2 - .1, z, zz + 9, 1.7 if i < 3 else 1.2, .7), 'rub' if i < 3 else 'edge')); O.append((np.maximum(e - .1, np.abs(z - (zz + 4)) - 1), 'scr' if i < 3 else 'slot'))
        bolts = dict(a=[(33, 21), (127, 21), (22, 38), (138, 38), (62, 7), (98, 7), (55, 107), (104, 107), (20, 102), (140, 102)], b=[(30, 14), (130, 14), (18, 38), (142, 38), (80, 9), (20, 104), (140, 104)], c=[(38, 14), (122, 14), (22, 27), (138, 27), (80, 13), (66, 13), (94, 13), (20, 42), (140, 42), (20, 104), (140, 104), (50, 104), (110, 104), (34, 104), (126, 104)])[k]
        O.append((mn(*[egg(q, (X, Y, 9.4 if Y < 100 else 20), (1.5, 1.5, 1.2)) for X, Y in bolts]), 'edge'))
        bt = lambda X, Y, s=1.5: box(q, (X, Y, 20 + (Y - 104) * .16), (s, 1.1, 2), .5)      # buttons down the strips between the screens
        rows = [(55.5, 116 + 5 * i) for i in range(5)] + [(103.5, 116 + 5 * i) for i in range(5)]; col = ['grn', 'wht', 'amb', 'wht', 'red', 'amb', 'grn', 'wht', 'wht', 'grn']
        for c in ('grn', 'wht', 'amb', 'red'): O.append((mn(*[bt(*rows[i]) for i in range(10) if col[i] == c]), c))
        if k == 'a':
            O.append((np.maximum(box(q, (80, 104, 20), (17, 1.9, 1.2), .4), np.abs(((x + y) % 6) - 3) - 1.6), 'haz')); O.append((box(q, (80, 104, 19.6), (17.4, 2.2, 1.2), .4), 'blk'))
            O.append((tube(q, curve([(152, 6, 8), (143, 24, 11), (141, 42, 10), (144, 70, 10), (142, 100, 12)]), 1.5), 'blk')); O.append((tube(q, curve([(155, 6, 8), (146, 26, 10), (145, 50, 10), (147, 72, 10), (146, 100, 12)]), 1.3), 'red')); O.append((mn(*[box(q, (143.5, Y, 11), (4, 1.4, 2), .6) for Y in (32, 64, 95)]), 'edge'))
            O.append((mn(rod(q, (66, 11, 13), (94, 11, 13), 1.6), rod(q, (66, 11, 13), (66, 9, 7), 1.6), rod(q, (94, 11, 13), (94, 9, 7), 1.6)), 'pad')); O.append((mn(*[rod(q, (X, 9.5, 8), (X + .4, 7.4, 13), .9) for X in (46, 50.5, 55)]), 'wht')); O.append((mn(*[disc(q, (X, 9.7, 8.6), 1.9, 1.2, .4) for X in (46, 50.5, 55)]), 'blk')); O.append((mn(*[box(q, (X, 9, 9), (2, 1.5, 1.6), .5) for X in (105, 110.5)]), 'amb'))
        if k == 'b':
            for s in (-1, 1): O.append((tube(q, curve([(80 + s * 21, 12, 2), (80 + s * 27, 40, 4), (80 + s * 31, 70, 4), (80 + s * 33, 97, 3)]), 2.0), 'hull')); O.append((tube(q, curve([(80 + s * 21 - s * .4, 12, 4), (80 + s * 26.4, 40, 6), (80 + s * 30.4, 70, 6), (80 + s * 32.4, 97, 5)]), .7), 'edge'))
            O.append((tube(q, curve([(30, 106, 18), (50, 103.4, 20), (80, 101.6, 21), (110, 103.4, 20), (130, 106, 18)]), 2.6), 'pad')); O.append((disc(q, (80, 8, 9), 4.5, 1.8, .8), 'edge')); O.append((egg(q, (80, 8, 11), (3, 3, 1.6)), 'red')); O.append((mn(*[box(q, (X, 9, 9), (3.4, 1.6, 1.4), .4) for X in (60, 100)]), 'blk')); O.append((mn(*[box(q, (X, 9, 10.2), (.9, .9, .9), .3) for X in (58, 60.5, 98, 100.5)]), 'grn'))
        if k == 'c':
            for sx in (-1, 1):
                for yy in (0, 1): X, Y = 80 + sx * 45, 30 if not yy else 90; O.append((turn_box(q, (X, Y, 6), (13, 2.6, 4), sx * (.72 if not yy else -.78), 1), 'hull')); O.append((mn(ball(q, (X - sx * 7, Y - (5.6 if not yy else -5.8), 10), 1.5), ball(q, (X + sx * 7, Y + (5.6 if not yy else -5.8), 10), 1.5)), 'edge'))
            O.append((np.maximum(slab(np.maximum(np.abs(x - 80) - 33, np.abs(y - 17) - 2.4), z, 9.4, 1.4, .5), np.abs(((x - y) % 9) - 4.5) - 2.4), 'haz')); O.append((slab(np.maximum(np.abs(x - 80) - 33.6, np.abs(y - 17) - 2.8), z, 8.8, 1.4, .5), 'blk'))
            O.append((mn(*[tube(q, curve([(4 + i * 3.4, 44, 9), (6 + i * 3.4, 62, 12), (4 + i * 3.4, 92, 9)]), 1.3) for i in range(3)]), 'blk')); O.append((mn(*[box(q, (80 + i * 6, 104, 20), (2, 1.6, 1.4), .4) for i in (-2, -1, 0, 1, 2)]), 'amb'))
        return O
    return f
def turn_box(q, c, s, a, r): return box(turn(q, c, a), c, s, r)
def strip(j): k, i = j; h = H // N; return k, i, render(scene(k), W, h, dict(ST, hull=HULL[k], pad=PAD[k]), ss=3, look=(0, i * h), flat=('scr',), rim=.8)
def finish(k, a):
    a = tidy(a); R = np.random.RandomState(5); hull = np.array([[int(c[i:i + 2], 16) for i in (0, 2, 4)] for c in HULL[k]]); o = a.copy(); idx = np.full(a.shape[:2], -1)
    for i, c in enumerate(hull): idx[(a[..., :3] == c).all(-1) & (a[..., 3] > 0)] = i
    n = np.array(Image.fromarray((R.rand(20, 21) * 255).astype(np.uint8)).resize((W, H), 3)) / 255.; n2 = R.rand(H, W)      # worn paint: broad stains, and chips where an edge is
    for y in range(1, H - 1):
        for x in range(1, W - 1):
            i = idx[y, x]
            if i < 0: continue
            far = max(0, poly(np.array([[x + .5, y + .5, 0.]]), WIN[k])[0]); j = i - (1 if n[y, x] < .22 else 0) - (1 if far > 7 and i > 1 else 0) - (1 if far > 15 + 3 * ((x + y) & 1) and i > 2 else 0); near_edge = idx[y - 1, x] >= 0 and idx[y - 1, x] < i - 1
            if n2[y, x] > .99: j += 1
            if near_edge and n2[y, x] > .6: j += 2
            o[y, x, :3] = hull[max(0, min(len(hull) - 1, j))]
    return o
if __name__ == '__main__':
    which = sys.argv[1:] or ['a', 'b', 'c']
    with ProcessPoolExecutor(12) as e: parts = {(k, i): a for k, i, a in e.map(strip, [(k, i) for k in which for i in range(N)])}
    for k in which: a = finish(k, np.vstack([parts[k, i] for i in range(N)])); im = Image.fromarray(a); im.save(f'{HERE}/cockpit_{k}.png'); print(k, len({tuple(c) for c in a.reshape(-1, 4)}), 'colours')
