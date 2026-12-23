#!/usr/bin/env python3
"""Caldera: paints every picture into assets/*.png (then `mote bake`) and writes the walls to src/tables.h. python3 assets/gen_art.py"""
import math, os, random, sys
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_edt as edt, gaussian_filter as blur
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); sys.dont_write_bytecode = True
from tables import REALMS, polys
W, CH = 128, 144; HH = CH * 3
C = lambda h: np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], float)
BAY = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16
def q565(a, dither=True): h, w = a.shape[:2]; q = np.array([8, 4, 8]); d = np.tile(BAY, (h // 4 + 1, w // 4 + 1))[:h, :w, None] if dither else .5; return (np.floor((a.clip(0, 255) + d * q) / q) * q).clip(0, 255).astype(np.uint8)
def save(a, n, alpha=None, dither=True, pal=0):
    o = q565(a, dither)
    if pal: o = np.array(Image.fromarray(a.clip(0, 255).astype(np.uint8)).quantize(pal, Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG).convert('RGB')); o = (o // np.array([8, 4, 8]) * np.array([8, 4, 8])).astype(np.uint8)
    (Image.fromarray(o) if alpha is None else Image.fromarray(np.dstack([o, (np.asarray(alpha, float) * 255).astype(np.uint8)]))).save(os.path.join(HERE, ('../paintings/' if n in ('wake', 'sleep', 'saved', 'flow') else '') + n + '.png'))
def grid(w, h): y, x = np.mgrid[0:h, 0:w].astype(float); return x, y
def grad(st, t): return np.stack([np.interp(t, [p for p, _ in st], [C(c)[k] for _, c in st]) for k in range(3)], -1)
def noise(w, h, seed, octs=((32, 1), (16, .5), (8, .25))):
    rs = np.random.RandomState(seed); x, y = grid(w, h); o = 0; t = 0
    for s, k in octs: g = rs.rand(h // s + 3, w // s + 3); u, v = x / s, y / s; i, j = u.astype(int), v.astype(int); f, e = u - i, v - j; f = f * f * (3 - 2 * f); e = e * e * (3 - 2 * e); o = o + k * ((g[j, i] * (1 - f) + g[j, i + 1] * f) * (1 - e) + (g[j + 1, i] * (1 - f) + g[j + 1, i + 1] * f) * e); t += k
    return o / t
def mask(w, h, fn, k=4): im = Image.new('L', (w * k, h * k)); fn(ImageDraw.Draw(im), k); return np.array(im.resize((w, h), Image.BOX), float) / 255
def poly(p, w, h): return mask(w, h, lambda d, k: d.polygon([(x * k, y * k) for x, y in p], fill=255))
def tube(P, r0, r1, w, h):
    def f(d, k):
        for i in range(len(P) - 1):
            for t in range(10): q = (i + t / 10) / (len(P) - 1); r = r0 + (r1 - r0) * q; x = P[i][0] + (P[i + 1][0] - P[i][0]) * t / 10; y = P[i][1] + (P[i + 1][1] - P[i][1]) * t / 10; d.ellipse([(x - r) * k, (y - r) * k, (x + r) * k, (y + r) * k], fill=255)
    return mask(w, h, f, 3)
def curve(P, n=8):
    out = []
    for i in range(len(P) - 1):
        a, b, c, d = P[max(i - 1, 0)], P[i], P[i + 1], P[min(i + 2, len(P) - 1)]
        for t in range(n): u = t / n; out.append(tuple(.5 * (2 * q + (r - p) * u + (2 * p - 5 * q + 4 * r - s) * u * u + (3 * q - p - 3 * r + s) * u ** 3) for p, q, r, s in zip(a, b, c, d)))
    return out + [P[-1]]
def over(a, m, c, k=1): m = (np.asarray(m) * k)[..., None]; a[:] = a * (1 - m) + c * m
def glow(a, x, y, r, c, k): X, Y = grid(a.shape[1], a.shape[0]); a += (np.exp(-((X - x) ** 2 + (Y - y) ** 2) / (r * r)) * k)[..., None] * C(c)
def round3(m, c0, c1, r=7):                                               # a soft round shape from its mask
    d = np.sqrt(np.minimum(edt(m > .5) / r, 1)); gy, gx = np.gradient(blur(d, .7)); l = (.5 + gy * 2.4 + gx * 1.3).clip(0, 1); return C(c0) + (C(c1) - C(c0)) * l[..., None]
# ------------------------------------------------------------------ what lies behind each table
def back_roots(R):
    x, y = grid(W, HH); a = grad([(0, '1e1230'), (200, '2a1228'), (432, '4a1418')], y); n = noise(W, HH, 3, ((48, 1), (24, .6), (12, .35), (6, .2))); a *= (.55 + n * .9)[..., None]
    for x0, y0, h, w in ((30, 60, 150, 5), (96, 210, 190, 7), (62, 330, 110, 4)):                                             # lava falling far away
        for k in range(h): q = w * (.6 + .5 * math.sin(k * .05)); s = 1 - abs(k / h - .5) * 1.5; a[y0 + k if y0 + k < HH else HH - 1, int(x0 - q / 2):int(x0 + q / 2) + 1] = C('c8481c') * (.5 + .3 * math.sin(k * .7 + x0)) * max(.35, s) + C('30101c')
        glow(a, x0, y0 + h * .6, h * .32, 'd84818', .2)
    for i in range(9):                                                                                                   # roots as thick as towers
        x0 = R.uniform(0, 128); y0 = R.uniform(-30, 330); P = curve([(x0, y0), (x0 + R.uniform(-30, 30), y0 + 45), (x0 + R.uniform(-40, 40), y0 + 95), (x0 + R.uniform(-60, 60), y0 + 150)]); m = tube(P, R.uniform(5, 9), 1.2, W, HH); over(a, m > .5, round3(m, '1c0f20', '5c3438', 6), .85)
    for i in range(26):
        x0, y0 = R.uniform(8, 120), R.uniform(10, 420); s = R.uniform(1.5, 3.4); glow(a, x0, y0, s * 2.6, '20c0a0', .22); over(a, (((x - x0) / (s * 1.3)) ** 2 + ((y - y0) / s) ** 2 < 1) & (y < y0 + .5), C('3aa890') * R.uniform(.5, .9)); over(a, (abs(x - x0) < .8) & (y >= y0) & (y < y0 + s * 1.6), C('7a8a80') * .6)
    return a
def back_forge(R):
    x, y = grid(W, HH); a = grad([(0, '1a1a2c'), (432, '3a1c1c')], y) * (.7 + .5 * noise(W, HH, 5))[..., None]; a[(y.astype(int) % 24) == 0] *= .55; a[((x + (y.astype(int) // 24 % 2) * 16).astype(int) % 32) == 0] *= .7
    for i in range(11):                                                                                                  # wheels within wheels
        x0, y0, r = R.uniform(0, 128), i * 42 + R.uniform(-12, 12), R.uniform(15, 36); d = np.hypot(x - x0, y - y0); t = np.arctan2(y - y0, x - x0); n = int(r * .55); e = r + 2.4 * np.sign(np.sin(t * n)); m = (d < e) & (d > r * .66) | (d < r * .28) & (d > r * .12) | (d < r * .7) & (np.abs(np.sin(t * 2.5 + i)) < 3.2 / np.maximum(d, 3)); b = round3(m.astype(float), '1e1a2a', '6a4a3c', 4); over(a, m, b, .8)
    for x0, y0 in ((26, 70), (98, 180), (34, 290), (92, 385)):
        q = (abs(x - x0) < 10) & (y > y0 - 10) & (y < y0 + 9) | (((x - x0) ** 2 + (y - y0 + 10) ** 2) < 100); over(a, q, C('140c18')); q2 = (abs(x - x0) < 7) & (y > y0 - 9) & (y < y0 + 7) | (((x - x0) ** 2 + (y - y0 + 9) ** 2) < 49); over(a, q2, grad([(y0 - 16, '8a2a18'), (y0 + 8, 'ffa83c')], y) * .8); over(a, q2 & (x.astype(int) % 5 == 0), C('140c18')); glow(a, x0, y0, 24, 'e06020', .3)
    for x0 in (12, 60, 113):
        for k in range(0, HH, 7): over(a, (abs(np.hypot((x - x0) * 1.5, y - k) - 3) < 1), C('5a5468') * .75)
    return a
def back_glass(R):
    x, y = grid(W, HH); a = grad([(0, '180a34'), (220, '4a1450'), (432, '86283c')], y) * (.8 + .3 * noise(W, HH, 7))[..., None]
    for lay, (c0, c1, wn) in enumerate((('341450', '4c1e64', .25), ('220c3e', '3a1854', .5), ('140728', '2a1044', .8))):
        for i in range(17):
            w = R.uniform(9, 20); x0 = R.uniform(-6, 124); y0 = R.uniform(0, 400); m = (abs(x - x0) < w / 2) & (y > y0) & (y < y0 + 150); tip = (abs(x - x0) < (y - y0 + w * 1.5) / 3) & (y <= y0) & (y > y0 - w * 1.5); over(a, m | tip, grad([(y0 - 20, c1), (y0 + 150, c0)], y), .8); over(a, (abs(x - x0 + w / 2 - 1) < .6) & m, C('a860c0'), .3)
            for q in range(int(y0) + 5, int(min(y0 + 140, HH - 3)), 6):
                for p in range(int(x0 - w / 2) + 3, int(x0 + w / 2) - 2, 4):
                    if 0 <= p < W - 1 and R.random() < wn * .55: a[q:q + 3, p:p + 2] = C(R.choice(['ff9a50', 'ffc070', 'e05a80', '70b0e0'])) * (.4 + .16 * lay)
    for y0 in (120, 262, 396): r = np.hypot((x - 64) / 1.5, y - y0 - 30); over(a, (r < 40) & (r > 36) & (y < y0 + 30), C('b878d8') * .5, .7)
    return a
def back_ash(R):
    x, y = grid(W, HH); a = grad([(0, '2c3050'), (160, '54486a'), (330, '7a5668'), (432, '94584c')], y) * (.78 + .32 * noise(W, HH, 9))[..., None]
    for y0, c in ((90, '4a4868'), (200, '544a64'), (300, '5c4658'), (390, '603e48')): over(a, y > y0 + 9 * np.sin(x * .05 + y0) + 4 * np.sin(x * .13), C(c), .4)
    def tree(x0, y0, ang, L, r):
        if L < 5:
            if R.random() < .8: s = R.uniform(2, 4.6); n = ((x - x0) ** 2 + (y - y0) ** 2 < s * s); over(a, n, C(R.choice(['c03a48', 'a02c44', 'd8584c'])) * R.uniform(.55, .85), .8)
            return
        x1, y1 = x0 + math.cos(ang) * L, y0 + math.sin(ang) * L; over(a, tube([(x0, y0), (x1, y1)], r, r * .7, W, HH) > .4, C('2a2238'), .9)
        for s in (-1, 1): tree(x1, y1, ang + s * R.uniform(.3, .62), L * R.uniform(.66, .8), r * .64)
    for x0, y0, L in ((20, 150, 28), (104, 262, 32), (34, 372, 30), (98, 432, 26), (76, 88, 20)): tree(x0, y0, -math.pi / 2 + R.uniform(-.1, .1), L, 3.4)
    for i in range(150): a[R.randrange(HH), R.randrange(W)] = C('d8ccd0') * R.uniform(.5, .9)
    return a
def back_crown(R):
    x, y = grid(W, HH); a = grad([(0, '060a28'), (170, '1a1c54'), (300, '4a2458'), (432, '6a2230')], y); n = noise(W, HH, 11, ((64, 1), (32, .6), (16, .3))); a += ((n - .5).clip(0) * 150)[..., None] * C('6a5ae0') / 255 * np.interp(y, [0, 300], [1, .2])[..., None]
    for i in range(170): q, p = R.randrange(330), R.randrange(W); k = R.uniform(.3, 1) * (1 - q / 420); a[q, p] = a[q, p] * (1 - k) + C(R.choice(['ffffff', 'bcd0ff', 'ffe0b0'])) * k
    d = np.hypot(x - 92, y - 62); over(a, d < 17, grad([(45, 'f4f0dc'), (80, 'a8a4c8')], y), .75); over(a, np.hypot(x - 86, y - 57) < 3.4, C('b8b4cc'), .5); over(a, np.hypot(x - 97, y - 68) < 2.4, C('9a96b8'), .5); glow(a, 92, 62, 34, '8090e0', .22)
    for y0, c in ((250, '30183e'), (320, '26122e'), (385, '1c0c20')):
        e = y0 + 16 * abs(((x / 26 + y0 * .37) % 2) - 1) + 6 * np.sin(x * .3 + y0); over(a, y > e, C(c), .85); v = noise(W, HH, int(y0), ((14, 1), (7, .5))); over(a, (y > e + 2) & (y < e + 60) & (abs(v - .5) < .022), C('f06828'), .7)
    return a
BACK = [back_roots, back_forge, back_glass, back_ash, back_crown]
ROCK = [('1a0c18', '54303a', '8a5450', '4ac0a0'), ('14141e', '4a4654', '8a7a74', 'f0b050'), ('12061f', '4a2268', '9a58b8', 'f0b0ff'), ('26202e', '6e6474', 'a89ca4', 'f4ecec'), ('120c20', '4c3450', '94606a', 'ffd070')]        # dark, body, lit, the edge that faces up
def tables():
    H = ['/* GENERATED by assets/gen_art.py from assets/tables.py - do not edit. */', '#pragma once', '#include <stdint.h>', 'enum { T_BUMP, T_RUNE, T_FOE, T_BELL, T_BLOCK, T_LAMP, T_GEAR, T_JET, T_CUP, T_GATE };', 'typedef struct { uint8_t t, x, y; int8_t a, b; } ThingDef;', 'typedef struct { const int16_t (*seg)[4]; const ThingDef *o; uint8_t nseg, no, vx, vy, m[4]; } ChamberDef;      /* m: the small flippers, left x y, right x y; 0 for none */']; T = dict(bump='T_BUMP', rune='T_RUNE', foe='T_FOE', bell='T_BELL', block='T_BLOCK', lamp='T_LAMP', gear='T_GEAR', jet='T_JET', cup='T_CUP', gate='T_GATE'); tab = []
    for r, alt in [(r, a) for r in range(5) for a in (0, 1)]:
        Q = REALMS[r]; rooms = Q['alt'] + Q['ch'][2:] if alt else Q['ch']; R = random.Random(r + 5); a = BACK[r](R); a *= .74; M = np.zeros((HH, W))
        for c, q in enumerate(rooms):
            y0 = (2 - c) * CH; name = '%d%d' % (r, c + 3 * alt); P = polys(q, c == 2); S = []
            for p in P:
                M[y0:y0 + CH] = np.maximum(M[y0:y0 + CH], poly(p, W, CH))
                for i in range(len(p)):
                    (x1, y1), (x2, y2) = p[i], p[(i + 1) % len(p)]
                    if (x1 in (0, 128) and x1 == x2) or (y1 == y2 and y1 in (0, 144)) or (x1 == x2 == 64): continue
                    S.append(tuple(int(round(v * 8)) for v in (x1, y1, x2, y2)))
            if alt and c == 2: continue
            sm = [0] * 4
            for sd, h, y in q.get('M', []): i = 2 * (sd == 'R'); sm[i:i + 2] = [128 - h if i else h, y]
            H.append('static const int16_t k_seg%s[][4] = { %s };' % (name, ', '.join('{ %d, %d, %d, %d }' % s for s in S))); O = [tuple(o) + (0,) * (5 - len(o)) for o in q['O']]
            H.append('static const ThingDef k_obj%s[] = { %s };' % (name, ', '.join('{ %s, %d, %d, %d, %d }' % ((T[o[0]],) + o[1:]) for o in O))); tab.append('{ k_seg%s, k_obj%s, %d, %d, %d, %d, { %d, %d, %d, %d } }' % (name, name, len(S), len(O) , *q['vent'], *sm))
        m = M > .5; x, y = grid(W, HH); d = edt(np.pad(m, ((1, 1), (6, 6)), mode='edge'))[1:-1, 6:-6]; dk, body, lit, cap = map(C, ROCK[r]); n = noise(W, HH, 40 + r, ((16, 1), (8, .8), (4, .6)))
        g = np.minimum(d, 9) + n * (5 if r != 2 else 2); gy, gx = np.gradient(blur(g, .8)); l = (.42 + gy * .42 + gx * .22 * np.sign(64 - x) + (n - .5) * .5 - np.minimum(d, 30) * .009).clip(0, 1)
        if r == 1: l *= np.where((y.astype(int) % 18 == 0) | ((x + (y // 18 % 2) * 11).astype(int) % 22 == 0), .5, 1)
        if r == 2: l = np.floor((l + .25 * np.sin((x * .8 + y * .5) * .24 + 5 * noise(W, HH, 77, ((40, 1),)))) * 6) / 6; l = l.clip(0, 1)
        rock = np.where((l < .5)[..., None], dk + (body - dk) * (l * 2)[..., None], body + (lit - body) * (l * 2 - 1).clip(0, 1)[..., None])
        up = m & ~np.roll(m, 1, 0); dn = m & ~np.roll(m, -1, 0); sd = m & (~np.roll(m, 1, 1) | ~np.roll(m, -1, 1))
        sh = blur(m.astype(float), 3.2) * 1.0; a *= (1 - .62 * np.maximum(np.roll(sh, 2, 0), sh))[..., None]                 # the rock's shade on what is behind it
        a = np.where(m[..., None], rock, a); a[sd] = a[sd] * .4 + lit * .6; a[dn] = a[dn] * .3 + C('ff7a30') * .7; a[np.roll(dn, -1, 0) & m] = a[np.roll(dn, -1, 0) & m] * .65 + C('d84a20') * .35; a[up] = cap; u2 = np.roll(up, 1, 0) & m; a[u2] = a[u2] * .4 + cap * .5
        v = noise(W, HH, 90 + r, ((18, 1), (9, .5))); cr = m & (abs(v - .5) < .013) & (d > 4) & (y > 40)
        if r in (0, 4, 1): a[cr] = C('ff8a30') * .8; a += (blur(cr.astype(float), 2) * m)[..., None] * C('c03810') * .9
        save(a[CH:] if alt else a, 'table%d%s' % (r, 'b' * alt), pal=250)
    H.append('static const ChamberDef k_ch[5][5] = {\n  ' + ',\n  '.join('{ ' + ', '.join(tab[i:i + 5]) + ' }' for i in range(0, 25, 5)) + ' };'); H.append('static const char *const k_realm[5] = { ' + ', '.join('"%s"' % q['name'] for q in REALMS) + ' };')
    open(os.path.join(HERE, '..', 'src', 'tables.h'), 'w').write('\n'.join(H) + '\n')
# ------------------------------------------------------------------ things
def sheet(cells, n): save(np.hstack([c[0] for c in cells]), n, np.hstack([np.asarray(c[1], float) for c in cells]), dither=False)
def disc(n, f):                                                        # f(radius, angle, x, y) -> colour or None
    a = np.zeros((n, n, 3)); m = np.zeros((n, n)); c = (n - 1) / 2
    for j in range(n):
        for i in range(n):
            q = f(math.hypot(i - c, j - c), math.atan2(j - c, i - c), i - c, j - c)
            if q is not None: a[j, i] = q; m[j, i] = 1
    return a, m
def shade(c, x, y, r): return C(c) * (1.05 - .45 * (x * .5 + y) / r)
def things():
    B = []
    for r in range(5):
        for on in (0, 1):
            def f(d, t, x, y, r=r, on=on):
                k = 1.35 if on else 1
                if d > 9.3: return None
                if r == 0: return C('102430') if d > 8.3 else shade('2ad0a8', x, y, 9) * k if math.hypot(x + 3, y + 3) > 2.2 and math.hypot(x - 4, y + 1) > 1.8 and math.hypot(x + 1, y - 4.4) > 1.7 else C('e8fff0')
                if r == 1: return C('1c1420') if d > 8.3 or 5 < d < 5.9 else (C('fff0c0') if d > 5.9 and abs(math.sin(t * 4)) > .93 else shade('d8923c', x, y, 9) * k) if d > 5 else shade('ff6a40' if on else '8a4a3c', x, y, 5) * k
                if r == 2: return C('28103c') if d > 8.3 else shade(['e070d0', '9050e0'][int((t + math.pi) / (math.pi / 4)) % 2], x, y, 9) * k if d > 3.4 else C('ffe0ff')
                if r == 3: e = 5.6 + 3.4 * abs(math.cos(t * 2.5)); return None if d > e else C('5a1428') if d > e - 1 else C('ffd070') * k if d < 2.6 else shade('e8485c', x, y, 9) * k
                e = 6.2 + 2.8 * abs(math.cos(t * 4)); return None if d > e else C('4a1c20') if d > e - .9 else C('fff8d0') if d < 3 else shade('ffc040', x, y, 9) * k
            B.append(disc(19, f))
    sheet(B, 'bumps')
    def rune(cool):
        c, h, l = (('3a90ff', 'd8f8ff', '102858') if cool else ('ff7a20', 'fff0a0', '581810')); g = [(0, -3), (0, -2), (-1, -1), (1, -1), (-2, 0), (0, 0), (2, 0), (-1, 1), (1, 1), (0, 2), (0, 3)]
        return disc(13, lambda d, t, x, y: None if abs(x) + abs(y) > 8 or max(abs(x), abs(y)) > 6 else C('18101c') if abs(x) + abs(y) > 7 or max(abs(x), abs(y)) > 5 else C(h) if (int(x), int(y)) in g else shade(c, x, y, 7) if d < 4.6 else C(l) * 1.4)
    def bell(k):
        c = ['ff7a20', 'd86a60', '9a78b0', '3a90ff'][k]; return disc(21, lambda d, t, x, y: None if d > 10 else C('1a101c') if d > 9.1 or 6 < d < 6.8 else shade('c08a4c', x, y, 10) if d > 6.8 else C('ffffff') if d < 1.6 else shade(c, x, y, 7) * (1.25 if d < 4 else 1))
    def lamp(cool):
        c, h = (('3a90ff', 'e0fbff') if cool else ('ff8424', 'fff2a8')); return disc(13, lambda d, t, x, y: C('2a1838') if (abs(x) < 3 and y in (-6, 5)) else None if y < -5 or y > 4 or abs(x) > 4.6 - (abs(y + .5) > 3.6) else C('2a1838') if abs(x) > 3.6 or abs(y + .5) > 4.2 else C(h) if abs(x) < 1.5 and abs(y + .5) < 2.6 else C(c))
    def block(cr): return disc(13, lambda d, t, x, y: None if abs(x) * 1.25 + abs(y) > 7.2 else C('3a1010') if abs(x) * 1.25 + abs(y) > 6.1 else C('ffffff') if cr and (x + 2 * y in (0, 1)) else shade('ffcf60' if x < 0 and y < 0 else 'ff8a30' if x < 0 else 'e0501c' if y < 0 else 'a82c14', x, y, 14))
    sheet([rune(0), rune(1), lamp(0), lamp(1), block(0), block(1)], 'marks'); sheet([bell(k) for k in range(4)], 'bells')
    sheet([disc(29, lambda d, t, x, y: None if d > (13.6 if math.sin(t * 9) > 0 else 11) else C('1a141c') if d > (12.6 if math.sin(t * 9) > 0 else 10) or 3 < d < 4 or d < 1.4 else shade('b07a48', x, y, 13) if d > 8 or d < 4 or abs(math.sin(t * 1.5)) < 2 / d else C('3a2830') if d > 7.2 else None)], 'gear')
    def vent(k): return disc(21, lambda d, t, x, y: None if d > 10 else shade('6a5a64', x, y, 10) if d > 7.4 + .8 * math.sin(t * 6) else C('140c1a') if d > 6.6 else (C('3a3038') if abs(x) > 1 and abs(y) > 1 else C('18121c')) if k == 0 else C(['dff8ff', '80d8ff', '3a90ff', '2050b0'][int(d * .6 + t * .64 + k * .8) % 4]))
    sheet([vent(k) for k in range(4)], 'vent')
    # the pearl, whole and small
    sheet([disc(9, lambda d, t, x, y: None if d > 4.4 else C('2a60c8') if d > 3.7 else C('ffffff') if math.hypot(x + 1.3, y + 1.4) < 1.5 else C('a8e8ff') if x + y < 1.5 else C('58a8f8')), disc(9, lambda d, t, x, y: None if d > 3.5 else C('5a48b0') if d > 2.8 else C('ffffff') if math.hypot(x + 1, y + 1) < 1 else C('c0b0ff'))], 'pearl')
    sheet([disc(7, lambda d, t, x, y, k=k: None if d > 3.4 else C(['1a3a80', '2a2030'][k]) if d > 2.6 else C(['ffffff', '50404c'][k]) if x < 0 and y < 0 and d < 2 else C(['68b8ff', '3a2c38'][k])) for k in (0, 1)], 'hearts')
class Shape:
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
def foes():
    F = []
    for f in (0, 1):
        s = Shape(17, 15); b = f * 1.2; s.poly('c03010', 'ffd050', [(3, 9), (2, 3 + b), (5, 5), (8, 0 + b), (11, 5), (15, 3 - b + 1), (14, 9)], 3); s.ell('b02c14', 'ff9a3c', 8.5, 9, 5.6, 4.6, 4); s.eye(6.4, 8.6, 1.4, 'ffe880'); s.eye(10.6, 8.6, 1.4, 'ffe880'); s.line('4a0c10', [(6.5, 11.8), (10.5, 11.8)]); F.append(s.done())
    for f in (0, 1):
        s = Shape(17, 15); [s.line('c8904c', [(8.5, 8), (8.5 + 7.4 * math.cos(t + f * .4), 8 + 6.6 * math.sin(t + f * .4))], 2.2) for t in np.arange(0, 6.2, .785)]; s.ell('5a3428', 'ffb45c', 8.5, 8, 5.4, 5.2, 4); s.eye(8.5, 8, 2.8, 'ff6a20', 1); F.append(s.done())
    for f in (0, 1):
        s = Shape(17, 15); s.poly('a03050', 'ffb0a0', [(8.5, 0.5), (13, 6), (8.5, 14), (4, 6)], 4); s.poly('c04838', 'ffd890', [(4, 6), (0.5, 3 + f * 2), (3, 10)], 2); s.poly('802838', 'ff9a70', [(13, 6), (16.5, 3 + f * 2), (14, 10)], 2); s.eye(6.9, 6.6, 1.2, 'fff080'); s.eye(10.1, 6.6, 1.2, 'fff080'); F.append(s.done())
    for f in (0, 1):
        s = Shape(17, 15); w = 1 - f * .45; [s.poly('b03a28', 'ffb868', [(8.5, 6), (8.5 + q * 8 * w, 1.5), (8.5 + q * 7.4 * w, 8), (8.5 + q * 4 * w, 13), (8.5, 9)], 3) for q in (-1, 1)]; s.ell('6a2430', 'ffd8a0', 8.5, 8, 1.8, 4.6, 2); s.line('ffd8a0', [(8, 4), (5.6, .8)], .8); s.line('ffd8a0', [(9, 4), (11.4, .8)], .8); s.eye(8.5 - 4.8 * w, 5.6, 1.1, 'ffe060'); s.eye(8.5 + 4.8 * w, 5.6, 1.1, 'ffe060'); F.append(s.done())
    for f in (0, 1):
        s = Shape(17, 15); [s.poly('8a1c30', 'ff7a50', [(8.5, 7), (8.5 + q * 5, 1 + f * 4), (8.5 + q * 8.3, 4 + f * 5), (8.5 + q * 5, 9)], 3) for q in (-1, 1)]; s.ell('a02020', 'ffb050', 8.5, 9, 4, 4.8, 4); s.poly('ffd070', 'fff0b0', [(5.4, 5.5), (4.6, 1.4), (7.6, 4.6)], 2); s.poly('ffd070', 'fff0b0', [(11.6, 5.5), (12.4, 1.4), (9.4, 4.6)], 2); s.eye(6.9, 8, 1.2, 'fff080', 0); s.eye(10.1, 8, 1.2, 'fff080', 0); F.append(s.done())
    sheet(F, 'foes')                                                                    # the five guardians are painted by bosses.py
    S = []
    s = Shape(17, 17); s.poly('8a2010', 'fff080', [(8.5, 1), (13, 8), (12, 13), (8.5, 16), (5, 13), (4, 8)], 4); S.append(s.done())
    s = Shape(17, 17); s.poly('2a2430', 'b09488', [(2, 4), (12, 2), (15, 6), (15, 12), (11, 15), (3, 14)], 5); [s.line('241820', [(x, 3), (x, 8)], 1) for x in (6, 9.4, 12.6)]; S.append(s.done())
    s = Shape(17, 17); s.poly('7030a0', 'ffd0ff', [(8.5, 0), (13, 7), (8.5, 17), (4, 7)], 4); S.append(s.done()); S.append(S[0])
    s = Shape(17, 17); s.poly('2a1420', 'a05a58', [(3, 5), (8, 1), (14, 4), (15, 11), (9, 16), (2, 12)], 5); s.line('ff8a30', [(5, 6), (9, 9), (8, 14)], 1)
def charms():
    I = []; K = [('60b0ff', 'pearls'), ('b0a8c0', 'heavy'), ('80e8ff', 'frost'), ('3a90ff', 'tide'), ('d8c8a0', 'net'), ('ffe060', 'spark'), ('8aa0c0', 'anchor'), ('ff9a60', 'reach'), ('c090ff', 'echo'), ('ffb0b0', 'shell'), ('d0e8f0', 'steam'), ('ff5a6a', 'magnet'), ('70e0c0', 'mouth'), ('a0c8ff', 'cool'), ('ffc850', 'chain'), ('ff7a9a', 'heart'), ('90e0ff', 'bubble'), ('ffd040', 'greed')]
    for i, (c, n) in enumerate(K):
        s = Shape(20, 20); e = lambda *a: s.ell(*a); d = '%02x%02x%02x' % tuple(int(v * .38) for v in C(c)); L = lambda P, w=2: s.line(c, P, w)
        if n == 'pearls': e(d, c, 7.5, 11.5, 5, 5); e(d, 'c0a8ff', 14, 6.5, 3.6, 3.6)
        elif n == 'heavy': s.poly(d, c, [(4, 17), (6, 8), (14, 8), (16, 17)]); e(d, c, 10, 6, 3, 3); s.line('1a141c', [(10, 11), (10, 15)], 1.4)
        elif n == 'frost': [L([(10 - 8 * math.cos(t), 10 - 8 * math.sin(t)), (10 + 8 * math.cos(t), 10 + 8 * math.sin(t))], 1.5) for t in (0, 1.047, 2.094)]; e(c, 'ffffff', 10, 10, 2.4, 2.4)
        elif n == 'tide': [L(curve([(1, y), (5, y - 3), (9, y), (13, y - 3), (19, y)]), 2) for y in (7, 12, 17)]
        elif n == 'net': [L([(3 + k * 4.6, 4), (6 + k * 2.6, 17)], 1) for k in range(4)]; [L([(3 + y * .1, y), (17 - y * .1, y)], 1) for y in (5, 9, 13, 17)]
        elif n == 'spark': s.poly(d, c, [(11, 1), (4, 11), (9, 11), (7, 19), (16, 8), (11, 8)], 3)
        elif n == 'anchor': L([(10, 4), (10, 17)], 2.4); L([(6, 7.5), (14, 7.5)]); L(curve([(3, 12), (5, 16.4), (10, 17.6), (15, 16.4), (17, 12)]), 2.2); e(d, c, 10, 3.6, 2.6, 2.6)
        elif n == 'reach': s.tube(d, c, [(4, 6), (17, 14)], 3.6, 1.8)
        elif n == 'echo': [s.add(c, c, lambda q, k, r=r: q.arc([(10 - r) * k, (10 - r) * k, (10 + r) * k, (10 + r) * k], 0, 360, fill=255, width=int(1.4 * k))) for r in (3, 6, 9)]
        elif n == 'shell': s.poly(d, c, [(10, 17), (2, 10), (4, 5), (10, 3), (16, 5), (18, 10)]); [s.line('b05a68', [(10, 16), (x, 5)], .8) for x in (5, 10, 15)]
        elif n == 'steam': [L(curve([(x, 17), (x - 2, 12), (x + 2, 8), (x, 3)]), 1.8) for x in (5, 10, 15)]
        elif n == 'magnet': s.add(d, c, lambda q, k: (q.arc([3 * k, 3 * k, 17 * k, 17 * k], 180, 360, fill=255, width=4 * k), q.rectangle([3 * k, 10 * k, 7 * k, 17 * k], fill=255), q.rectangle([13 * k, 10 * k, 17 * k, 17 * k], fill=255))); [s.line('f0f0f0', [(x, 14), (x, 17)], 4) for x in (5, 15)]
        elif n == 'mouth': e(d, c, 10, 10, 8, 8); e('0c2028', '0c2029', 10, 10, 4.6, 4.6)
        elif n == 'cool': s.poly(d, c, [(10, 1), (16, 11), (14, 17), (10, 18.6), (6, 17), (4, 11)]); e('ffffff', 'ffffff', 7.6, 12, 1.4, 2)
        elif n == 'chain': [s.add(c, c, lambda q, k, x=x, y=y: q.ellipse([(x - 4) * k, (y - 3.4) * k, (x + 4) * k, (y + 3.4) * k], outline=255, width=int(1.8 * k))) for x, y in ((6, 6), (10, 10), (14, 14))]
        elif n == 'heart': s.poly(d, c, [(10, 18), (2, 9), (3, 4), (7, 3), (10, 6), (13, 3), (17, 4), (18, 9)])
        elif n == 'bubble': s.add(c, c, lambda q, k: q.ellipse([2 * k, 2 * k, 18 * k, 18 * k], outline=255, width=int(1.5 * k))); e('ffffff', 'ffffff', 6.6, 6.6, 1.5, 1.5); e('2a60c8', 'a8e8ff', 10.5, 11, 3.4, 3.4)
        else: [s.ell('8a5a10', c, 10, y, 6.6, 2.8, 3) for y in (16, 12, 8, 4.5)]
        I.append(s.done())
    sheet(I, 'charms')
# ------------------------------------------------------------------ the mountain, asleep, awake and saved
# where the lava runs: it leaves the crater by a notch, splits round the rock and cools on its way to the sea. (points, width at the start, width at the end, heat at the start, heat at the end)
LAVA = [([(62, 35), (61, 41), (63, 47), (60, 54)], 3.6, 3.2, 1.0, .92), ([(60, 54), (55, 61), (54, 68), (48, 76), (45, 85), (39, 93), (37, 101)], 2.6, 3.4, .92, .5), ([(60, 54), (65, 61), (66, 70), (70, 77), (69, 86), (74, 94), (75, 101)], 2.5, 4.2, .92, .54),
        ([(54, 69), (57, 76), (55, 84), (59, 92), (58, 101)], 1.5, 1.7, .74, .42), ([(69, 76), (77, 82), (81, 89), (90, 95), (93, 101)], 1.5, 2.0, .72, .42), ([(71, 35), (75, 41), (76, 47), (82, 54), (84, 61), (89, 67)], 1.7, .7, .95, .34), ([(47, 78), (39, 82), (33, 88), (27, 91)], 1.3, .6, .7, .3), ([(55, 35), (51, 41), (49, 46), (44, 51)], 1.2, .5, .9, .34)]
def flow():                                                                # for every spot of lava: how far it has run, how far from the middle of the stream, how hot. The game moves the crust along it
    H = 101; best = np.full((H, W), 9.); S = np.zeros((H, W)); V = np.zeros((H, W)); T = np.zeros((H, W)); X, Y = grid(W, H); rag = noise(W, H, 91, ((5, 1), (3, .8))); wide = noise(W, H, 92, ((9, 1), (5, .5))); start = {}
    for P, w0, w1, h0, h1 in LAVA:
        c = curve(P, 24); d = start.get(P[0], abs(P[0][1] - 35) * 1.1); L = [0]
        for a, b in zip(c, c[1:]): L.append(L[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
        for (x, y), l in zip(c, L):
            q = l / L[-1]; x += 1.1 * math.sin(y * .55 + P[0][0]) * min(1, l / 6); r = (w0 + (w1 - w0) * q) * (.44 + .72 * wide[min(H - 1, int(y)), int(x)]); e = np.hypot(X + .5 - x, (Y + .5 - y) * .9) / r + (rag - .5) * .75; m = e < best; best[m] = e[m]; S[m] = d + l; V[m] = ((X + .5 - x) / r)[m]; T[m] = h0 + (h1 - h0) * q
        for p in P: start.setdefault(p, d + L[min(len(L) - 1, P.index(p) * 24)])
    return best, S, V, T
def mountain(mode, n):
    X, Y = grid(W, W); R = random.Random(4); sky = {'sleep': [(0, '081030'), (60, '1c3470'), (96, '4a78a8')], 'wake': [(0, '12061c'), (50, '4a1030'), (96, 'd0481c')], 'saved': [(0, '3a70c0'), (50, '90c0e0'), (96, 'ffd8a8')]}[mode]; a = grad(sky, Y); nz = noise(W, W, 6, ((40, 1), (20, .6), (10, .4)))
    if mode != 'saved': [a.__setitem__((R.randrange(60), R.randrange(W)), C('e8ecff') * R.uniform(.4, 1)) for _ in range(70)]
    rim = 30 + 3 * np.sin(X * .5); e = 34 + (np.abs(X - 64) - 13).clip(0) ** .86 * 1.62 + 2.2 * np.sin(X * .33) + 1.2 * np.sin(X * .9); top = {'sleep': '9ab8e8', 'wake': 'c04a30', 'saved': '6aa860'}[mode]; bot = {'sleep': '182850', 'wake': '1c0c1c', 'saved': '2c6848'}[mode]
    if mode == 'wake':
        glow(a, 64, 26, 34, 'ff7020', .85); q = np.exp(-((X - 64 + 10 * np.sin(Y * .13)) / (7 + (34 - Y).clip(0) * .7)) ** 2) * (Y < 36); s = nz * 1.5; over(a, q * (.5 + s * .5).clip(0, 1), grad([(0, '30141c'), (22, '8a2c1c'), (36, 'ffb040')], Y), .9)
        for i in range(46): t = R.uniform(-2.3, -.84); L = R.uniform(8, 42); x, y = 64 + math.cos(t) * L, 33 + math.sin(t) * L * .9 + L * L * .008; a[int(max(0, y)), int(x) % W] = C('ffe080')
    if mode == 'saved': glow(a, 20, 84, 40, 'ffe0a0', .4)
    m = (Y > e) & (Y < 100); gx = np.gradient(blur(nz * 26, 1.2), axis=1); l = (.55 - (X - 64) * .006 + gx * .28 + (nz - .5) * .6).clip(0, 1); l = np.floor(l * 7) / 7; k = ((Y - 34) / 66).clip(0, 1); 
    ang = (X - 64) / (Y - 14).clip(6); gully = noise(W, 400, 17, ((9, 1), (5, .6), (3, .3))); wob = (nz - .5) * 26; ridge = gully[((ang + 1.9) * 78 + wob * .5 + Y * .12).astype(int).clip(0, 399), (Y * .35 + 20).astype(int).clip(0, 127)]; lit = np.gradient(blur(ridge, .6), axis=1)      # ridges and gullies running down from the crater
    l = (.5 - (X - 64) * .0065 + (ridge - .5) * .75 - lit * 1.5 + (noise(W, W, 23, ((4, 1), (2, 1))) - .5) * .3).clip(0, 1); base = (C(top)[None, None] * (1 - k)[..., None] + C(bot)[None, None] * k[..., None]) * (.4 + .85 * l)[..., None]; over(a, m, base)
    if mode == 'wake':
        b, S, V, T = flow(); H = 101; crust = noise(W, H, 93, ((5, 1), (3, .7))); M = m[:H]; near = blur((b < 1) * T, 3.2) * 1.5 + blur((b < 1) * T, 8) * 1.1; A = a[:H]
        A += (near * (.35 + .9 * ridge[:H]) * M)[..., None] * C('d83c10') * .62                                                # its light on the rock
        old = (b >= 1) & (b < 2.3 + 1.6 * (crust - .5)) & M & (Y[:H] > 40); over(A, old, C('22090c') + (C('5c140c') - C('22090c')) * (crust * T)[..., None], .72); f = old & (abs(crust - .5) < .035) & (T > .45); A[f] = C('b83010')      # what has cooled beside it, still cracked with red
        lake = (Y[:H] > 31.5) & (Y[:H] < e[:H] + 1.6) & (abs(X[:H] - 64) < 13.5) & (Y[:H] >= e[:H] - 1.2); A[lake] = C('ffe890'); glow(a, 64, 32, 12, 'ff9030', .55)
        F = (b < 1) & (Y[:H] >= e[:H] - 1) & (Y[:H] < 100); A[F] = C('8a2410'); z = np.zeros((100, W, 3), np.uint8); q = F[:100]; z[..., 0] = (np.clip(V[:100] * 4 + 15.5, 0, 31).astype(int) * 8) * q; z[..., 1] = (np.clip(S[:100] * .6, 0, 63).astype(int) * 4) * q; z[..., 2] = (np.clip((T * (1.12 - .5 * b.clip(0, 1) ** 2))[:100] * 31, 1, 31).astype(int) * 8) * q; Image.fromarray(z[30:]).save(os.path.join(HERE, 'flow.png')); print('flow', z[30:].shape)
        for P, *_ in LAVA:                                                  # steam where it meets the sea
            if P[-1][1] > 100:
                for i in range(9): x, y, r = P[-1][0] + R.gauss(0, 4), 99 - R.random() * 9, R.uniform(1.6, 4); over(a, np.exp(-(((X - x) / r) ** 2 + ((Y - y) / r) ** 2)) * (Y < 100), C('ffa080'), .3)
    else: glow(a, 64, 33, 9, '60c0ff', 1.1); glow(a, 64, 33, 24, '3a80ff', .3); a[31:35, 62:66] = C('f0fcff')
    if mode == 'saved':
        for i in range(260): x, y = R.randrange(W), R.randrange(52, 99); (y > e[y, x] + 3) and over(a, (np.hypot(X - x, (Y - y) * 1.3) < R.uniform(1.4, 3)), C(R.choice(['3a8a50', '58a858', '2a7048', '88c060'])) * R.uniform(.75, 1.05), .8)
        for i in range(30): x, y = R.randrange(26, 104), R.randrange(66, 98); a[y, x] = C(R.choice(['ffc0d0', 'fff0a0']))
    s = Y >= 100; ref = a[(199 - Y.astype(int)).clip(0, 127), (X + 1.6 * np.sin(Y * 1.4)).astype(int).clip(0, 127)] * .55 + C({'sleep': '0c2048', 'wake': '200818', 'saved': '2c70a0'}[mode]) * .5; a = np.where(s[..., None], ref, a); a[100] = C({'sleep': '9ad0ff', 'wake': 'ffa050', 'saved': 'fff0d0'}[mode]) * .8
    for i in range(60): x, y = R.randrange(W), R.randrange(102, 128); a[y, x:x + R.randrange(2, 8)] = a[y, x] * 1.3 + 14
    if mode == 'sleep': glow(a, 64, 104, 5, '80d0ff', .6)
    save(a, n, pal=250); return a
def logo():
    w, h, k = 118, 26, 5; im = Image.new('L', (w * k, h * k)); d = ImageDraw.Draw(im)
    def L(P, t=4.6): d.line([(x * k, y * k) for x, y in P], fill=255, width=int(t * k), joint='curve'); [d.ellipse([(x - t / 2) * k, (y - t / 2) * k, (x + t / 2) * k, (y + t / 2) * k], fill=255) for x, y in P]
    arc = lambda x, y, r, q, a0, a1: [(x + r * math.cos(math.radians(a0 + (a1 - a0) * i / 14)), y + q * math.sin(math.radians(a0 + (a1 - a0) * i / 14))) for i in range(15)]
    def A(x): L([(x, 21), (x + 6, 4), (x + 12, 21)]); L([(x + 3, 16), (x + 9, 16)], 3.4)
    L(arc(11, 12.5, 7, 8.5, -50, -310)); A(22); L([(41, 4), (41, 21), (49, 21)]); L([(56, 4), (56, 21)]); L([(56, 4)] + arc(58, 12.5, 7.5, 8.5, -90, 90) + [(56, 21)]); L([(82, 4), (73, 4), (73, 21), (82, 21)]); L([(73, 12.5), (80, 12.5)], 4); L([(89, 21), (89, 4)] + arc(93, 8.4, 4.6, 4.4, -90, 90) + [(89, 12.8), (97, 21)]); A(102)
    m = np.array(im.resize((w, h), Image.BOX)) > 118; X, Y = grid(w, h); a = grad([(2, 'fff8d0'), (9, 'ffd050'), (14, 'ff8a28'), (22, 'd82c18')], Y); p = np.pad(m, 1); a[m & (~p[:-2, 1:-1])] = C('ffffff'); a[m & ~p[2:, 1:-1]] = C('7a1018'); v = noise(w, h, 12, ((10, 1), (5, .6))); a[m & (abs(v - .5) < .02) & (Y > 9)] = C('8a1818'); o = np.zeros_like(m)
    for i in (-1, 0, 1):
        for j in (-1, 0, 1, 2): o |= np.roll(np.roll(m, i, 1), j, 0)
    sh = np.roll(np.roll(m, 1, 1), 1, 0); a[o & ~m] = C('6a1010'); o = m | sh; save(a, 'logo', o | m, dither=False)
def icon(t):
    a = np.array(Image.fromarray(t[8:104, 16:112].clip(0, 255).astype(np.uint8)).resize((60, 60), Image.BOX), float); X, Y = grid(60, 60); glow(a, 30, 42, 12, '40a0ff', .9); d = np.hypot(X - 30, Y - 42); over(a, d < 8.5, C('2050b0')); over(a, d < 7.4, grad([(34, 'd8f8ff'), (50, '3a88f0')], Y)); over(a, np.hypot(X - 27, Y - 39) < 2.4, C('ffffff')); Image.fromarray(q565(a, False)).save(os.path.join(HERE, '..', 'icon.png'))
if __name__ == '__main__': tables(); things(); foes(); charms(); import cards; cards.make(globals()); t = mountain('wake', 'wake'); mountain('sleep', 'sleep'); mountain('saved', 'saved'); logo(); import mountains; mountains.main()      # mountain('wake') is still needed for flow.png, the course of the lava
