"""The ground of each world: ter0..3.png, 96 x 72. (0,0) a 48 x 48 piece of rock that repeats, lit; (48,0) the same deep inside, dark.
Row 48: the edges the game lays over it, keyed: top strip 24 x 6 at (0,48), foot strip (24,48), left side 6 x 24 (48,48), right side (54,48), outer corners 4 of 6 x 6 at (60,48), inner corners at (60,54), what grows on top 24 x 8 at (0,54), what hangs below 24 x 8 at (24,54).
Pure ff00ff is 'leave the rock as it is', pure 00ff00 is 'cut away'."""
import os
import numpy as np
from PIL import Image
from paint import few
HERE = os.path.dirname(os.path.abspath(__file__)); C = lambda h: np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], float)
KEEP, CUT = np.array([255, 0, 255.]), np.array([0, 255, 0.])
def R(seed): return np.random.RandomState(seed)
def lay(a, x, y, c): a[int(y) % 48, int(x) % 48] = C(c) if isinstance(c, str) else c
def boards(seed, tones, seam, light, nail):                                 # old floorboards, end to end
    r = R(seed); a = np.zeros((48, 48, 3))
    for j in range(6):
        y = j * 8; off = r.randint(0, 48); cuts = [off, off + r.randint(18, 30)]
        for x in range(48):
            k = 0 if (x - cuts[0]) % 48 < (cuts[1] - cuts[0]) else 1; t = tones[(j * 2 + k * 3 + j // 2) % len(tones)]; m, d, l = map(C, t)
            for q in range(8): a[y + q, x] = m
            a[y, x] = l; a[y + 6, x] = d; a[y + 7, x] = C(seam)
        for k in range(5):                                                    # the grain
            x0, L, q = r.randint(48), r.randint(6, 16), r.choice([2, 3, 4, 5]); up = r.rand() < .3
            for i in range(L): p = a[y + q, (x0 + i) % 48]; a[y + q, (x0 + i) % 48] = p * (1.16 if up else .84)
        if r.rand() < .7:
            x, q = r.randint(4, 44), 3; [lay(a, x + u, y + q + v, a[y + 1, x] * f) for u, v, f in ((0, 0, .5), (1, 0, .55), (0, 1, .6), (1, 1, .5), (-1, 0, .75), (2, 1, .75), (0, -1, 1.2), (1, 2, .75))]
        for c in cuts:
            for q in range(7): lay(a, c, y + q, seam)
            for d in (-2, 2): lay(a, c + d, y + 2, nail); lay(a, c + d, y + 5, nail); lay(a, c + d, y + 1, light)
    return a
def bark(seed):                                                              # wood that grew: flowing grain, knots, amber in the cracks
    r = R(seed); a = np.zeros((48, 48, 3)); y, x = np.mgrid[0:48, 0:48]; tw = 2 * np.pi / 48; kn = [(10, 12, 5), (33, 30, 6), (20, 41, 4)]; f = x + 2.6 * np.sin(y * tw) + 1.3 * np.sin(y * tw * 3 + 1)
    for kx, ky, kr in kn: dx, dy = (x - kx + 24) % 48 - 24, (y - ky + 24) % 48 - 24; f = f + np.sign(dx + .1) * kr * np.exp(-(dx ** 2 + (dy * .7) ** 2) / kr ** 2 / 1.6) * 1.1
    g = (f % 6) / 6; ramp = [C(c) for c in ('2c1a26', '56302e', '7c4834', '9c6440', 'b88052')]
    v = np.where(g < .16, 0, np.where(g < .4, 3, np.where(g < .72, 2, 1))); v = np.where((g >= .16) & (g < .28) & ((y * 5 + x * 3) % 17 < 8), 4, v)
    for i in range(5): a[v == i] = ramp[i]
    for kx, ky, kr in kn:
        d = np.hypot((x - kx + 24) % 48 - 24, ((y - ky + 24) % 48 - 24) * .8); a[d < kr * .75] = ramp[2]; a[(d < kr * .75) & (d > kr * .5)] = ramp[0]; a[d < kr * .3] = ramp[0]; a[(np.abs(d - kr * .42) < .4)] = ramp[3]
    for _ in range(5):                                                        # drops of amber
        px, py = r.randint(48), r.randint(48); [lay(a, px + u, py + w, c) for u, w, c in ((0, 0, 'ffe890'), (1, 0, 'ffb040'), (0, 1, 'f09030'), (1, 1, 'c06020'), (0, 2, 'a04818'))]
    return a
def card(seed):                                                              # corrugated card and torn, printed paper
    r = R(seed); a = np.tile(C('b87c48'), (48, 48, 1)); lay3 = [('e0a868', 'b87c48', 'f4c88c'), ('e87c64', 'b85450', 'ffa488'), ('68a0b8', '447890', '94c8d4'), ('ecd0a0', 'c0a078', 'fff0cc')]
    for j, (m, d, l) in enumerate(lay3):
        y0 = j * 12
        for x in range(48):
            e = int(1.4 * np.sin(x * 2 * np.pi / 48 * (2 + j) + j) + r.rand() * 1.2)
            for q in range(12):
                y = (y0 + q + e) % 48; z = abs((x + (q - 3)) % 8 - 4) if 3 <= q < 8 and j in (0, 3) else 9
                c = C(l) if q == 0 else C(d) * .8 if q == 11 else C(m)
                if j in (0, 3) and 3 <= q < 8: c = C(l) if abs((x % 8) - 4) == abs(q - 3 if q < 6 else 7 - q) else C(d) if q in (3, 7) else C(d) * .86
                if j == 1 and (x + q * 2) % 9 == 0 and 2 < q < 9: c = C(l)
                if j == 2 and (x % 6, q) in ((2, 4), (2, 7), (5, 5), (5, 9)): c = C(l)
                a[y, x] = c
    return a
def metal(seed):                                                             # hull plates with things growing in the seams
    r = R(seed); a = np.zeros((48, 48, 3)); base = [('54608c', '323c60', '7c8cb8'), ('4c5880', '2c3456', '7080ac'), ('5c6890', '384268', '8898c0')]
    for j in range(2):
        for i in range(2):
            x0, y0 = i * 24 + (12 if j else 0), j * 24; m, d, l = map(C, base[(i + 2 * j) % 3])
            for q in range(24):
                for p in range(24):
                    c = m * (1.06 - .012 * q)
                    if q == 0 or p == 0: c = l
                    if q == 22 or p == 22: c = d
                    if q == 23 or p == 23: c = C('1a1e3a')
                    if (p, q) in ((3, 3), (19, 3), (3, 19), (19, 19)): c = l * 1.15
                    if (p, q) in ((4, 4), (20, 4), (4, 20), (20, 20)): c = d
                    a[y0 + q, (x0 + p) % 48] = c
            k = (i + 2 * j)
            if k == 0:
                for q in range(8, 16, 2):
                    for p in range(6, 17): lay(a, x0 + p, y0 + q, C('1e2444')); lay(a, x0 + p, y0 + q + 1, l)
            if k == 1:
                for p in range(5, 19): [lay(a, x0 + p, y0 + 10 + q, c) for q, c in enumerate(('1e2444', 'f0a040' if p % 6 < 3 else '3a3448', 'f0a040' if (p + 1) % 6 < 3 else '3a3448', '7c8cb8'))]
            if k == 2:
                for q in range(6, 18): [lay(a, x0 + 9 + p, y0 + q, c) for p, c in enumerate(('1e2444', '9cacd0', '6c7ca8', '323c60', '1e2444'))]
                lay(a, x0 + 10, y0 + 9, '50f0d0'); lay(a, x0 + 11, y0 + 9, '28a090')
            if k == 3:
                for t in range(26): q, p = 4 + t * .6, 6 + 5 * np.sin(t * .35) + t * .2; lay(a, x0 + p, y0 + q, '3c8458'); (t % 4 == 1) and [lay(a, x0 + p + 1, y0 + q, '78d070'), lay(a, x0 + p + 1, y0 + q - 1, '58b068')]
    return a
def nest(seed):                                                              # what the aliens grew behind the hull: cells of resin, veins with light in them
    r = R(seed); y, x = np.mgrid[0:48, 0:48].astype(float); P = [(r.uniform(0, 48), r.uniform(0, 48)) for _ in range(26)]
    D = np.stack([np.hypot((x - a + 24) % 48 - 24, ((y - b + 24) % 48 - 24) * 1.15) for a, b in P]); o = np.sort(D, 0); near = np.argmin(D, 0); e = o[1] - o[0]; dx = np.take_along_axis(np.stack([(x - a + 24) % 48 - 24 for a, _ in P]), near[None], 0)[0]; dy = np.take_along_axis(np.stack([(y - b + 24) % 48 - 24 for _, b in P]), near[None], 0)[0]
    ramp = [C(c) for c in ('1c0c30', '3a1c50', '562c6c', '743e88', '9a5ca8')]; l = -(dx * .5 + dy * .85) / 4 + (near % 3 - 1) * .3; v = np.clip(np.round(2 + l * 1.1), 1, 4).astype(int); v[e < 1.3] = 0; a = np.array(ramp)[v]
    for k in (4, 11, 19): m = (near == k) & (e > 1.6); a[m] = C('2c8c84'); a[m & (o[0] < 2.6)] = C('54d8b8'); a[m & (o[0] < 1.4)] = C('d0fff0')
    return a
#          lit edge, second line, foot, side light, side dark, outline-ish shade
EDGE = [dict(t=['ffdca0', 'e8a868', 'b87444'], b=['3c2028', '58302c'], l=['c88850', '9c6040'], r=['4c2a2c', '6c4034'], s=0),
        dict(t=['c8f070', '84c448', '4c8c3c', '2c5c34'], b=['281824', '442830'], l=['a87048', '7c4c38'], r=['341e28', '50302e'], s=1),
        dict(t=['ffffff', 'fff4dc', 'dcc4a4'], b=['fff8e8', 'b89880'], l=['ffffff', 'ecd8bc'], r=['f4e4cc', 'a88c78'], s=2),
        dict(t=['e8f4ff', '98acd8', '5c6c98'], b=['161a34', '2c3456'], l=['a8bce4', '6c7cac'], r=['1e2444', '343e64'], s=3), dict(t=['f0a8e8', 'b868c0', '7c4094'], b=['1c0c30', '3a1c50'], l=['a45cb0', '6c3880'], r=['281440', '442458'], s=4)]
def top(w, seed):
    r = R(seed); E = EDGE[w]; a = np.tile(KEEP, (6, 24, 1)); h = len(E['t'])
    for x in range(24):
        n = [0, int(1.6 + 1.3 * np.sin(x * np.pi / 6) + r.rand() * 1.4), int(r.rand() * 1.7), 0, int(1.2 + 1.2 * np.sin(x * np.pi / 4) + r.rand())][w]
        for q, c in enumerate(E['t']): a[q, x] = C(c)
        if w in (1, 4):
            for q in range(n): a[min(5, h - 1 + q), x] = C(E['t'][2 if q < n - 1 or w == 4 else 3])
        if w == 2: a[h - 1 + (n > 1), x] = C(E['t'][-1])
        if w == 0 and r.rand() < .16: a[1, x] = C(E['t'][0])
        if w == 3: a[1, x] = C('40e0c8') if x % 12 in (3, 4, 5) else a[1, x]
    return a
def side(w, k, seed):
    r = R(seed); E = EDGE[w][k]; a = np.tile(KEEP, (24, 6, 1))
    for y in range(24):
        j = int(r.rand() < .3) if w in (1, 2, 4) else 0
        for q in range(len(E)): a[y, q if k == 'l' else 5 - q] = C(E[q])
        if j: a[y, len(E) if k == 'l' else 5 - len(E)] = C(E[-1])
    return a
def foot(w, seed):
    r = R(seed); E = EDGE[w]['b']; a = np.tile(KEEP, (6, 24, 1))
    for x in range(24):
        for q in range(len(E)): a[5 - q, x] = C(E[q])
        if w in (1, 2, 4) and r.rand() < .35: a[5 - len(E), x] = C(E[-1])
    return a
def corners(w, T, L, Rt, B):
    out = np.tile(KEEP, (6, 24, 1)); rad = [2, 3, 1, 3, 4][w]
    for k in range(4):                                                        # tl, tr, bl, br
        c = np.tile(KEEP, (6, 6, 1)); tp, lf = k < 2, k % 2 == 0; H, V = (T if tp else B)[:, :6], (L if lf else Rt)[:6]
        for y in range(6):
            for x in range(6):
                dy, dx = (y if tp else 5 - y), (x if lf else 5 - x); h, v = H[y, x], V[y, x]; c[y, x] = h if not (h == KEEP).all() else v
                q = (rad - dx - .5) ** 2 + (rad - dy - .5) ** 2
                if dx < rad and dy < rad and q > rad * rad: c[y, x] = CUT
                elif dx < rad and dy < rad and q > (rad - 1.2) ** 2: c[y, x] = C(EDGE[w]['t'][0]) if tp and lf else C(EDGE[w]['t'][1]) if tp else C(EDGE[w]['l' if lf else 'r'][0])
        out[:, k * 6:k * 6 + 6] = c
    return out
def inner(w):                                                                # where two walls meet inside: a little shade
    out = np.tile(KEEP, (6, 24, 1)); E = EDGE[w]
    for k in range(4):
        x0, y0 = k * 6 + (0 if k % 2 == 0 else 5), (0 if k < 2 else 5); sx, sy = (1 if k % 2 == 0 else -1), (1 if k < 2 else -1); col = E['t'][1] if k < 2 else E['b'][0]
        for d in ((0, 0), (1, 0), (0, 1)): out[y0 + sy * d[1], x0 + sx * d[0]] = C(col)
    return out
def over(w, seed):                                                           # stands on the ground: 24 x 8, foot on the last row
    r = R(seed); a = np.tile(KEEP, (8, 24, 1)); P = lambda x, y, c: a.__setitem__((7 - y, x % 24), C(c))
    if w == 0:
        for x, n in ((3, 1), (4, 1), (5, 1), (15, 1), (16, 1)): P(x, 0, 'a8a0b0')                                  # dust, a crumb, a pin
        P(4, 1, 'c8c0cc'); P(19, 0, 'c89858'); P(20, 0, 'e8c080'); P(20, 1, 'fff0b8')
    if w == 1:
        for x in range(24):
            n = int(r.rand() * 2.6)
            for q in range(n): P(x, q, 'a8e058' if q == n - 1 else '5ca044')
        for x, c, d in ((6, 'ff9868', 'ffd8a0'), (17, 'f0e8ff', 'b8a0f0')): P(x, 0, 'e8d8c0'); P(x, 1, 'e8d8c0'); P(x, 2, 'fff4e0'); [P(x + u, 3, c) for u in (-1, 0, 1)]; P(x - 2, 3, c); P(x + 2, 3, c); [P(x + u, 4, d if u < 1 else c) for u in (-1, 0, 1)]
    if w == 2:
        for x in (4, 5, 6, 18, 19): P(x, 0, 'fff8e8')
        P(5, 1, 'ffffff'); [P(12, q, 'e85848') for q in range(3)]; P(13, 2, 'ff8870'); P(13, 1, 'ff8870'); P(14, 2, 'ff8870')
    if w == 3:
        for x in range(24):
            if r.rand() < .55: P(x, 0, '3c9068'); r.rand() < .5 and P(x, 1, '70d890')
        for x, c in ((5, 'ff7090'), (16, 'ffd060'), (21, 'ff7090')): P(x, 0, '3c9068'); P(x, 1, '3c9068'); P(x, 2, '3c9068'); P(x, 4, c); P(x - 1, 3, c); P(x + 1, 3, c); P(x, 3, 'fff4c0'); P(x - 1, 1, '70d890')
    if w == 4:                                                              # little pods with light in them, and feelers
        for x, n in ((2, 2), (9, 3), (14, 1), (20, 2)): [P(x, q, 'b868c0' if q < n - 1 else 'f0a8e8') for q in range(n)]
        for x in (5, 17): [P(x + u, q, c) for u, q, c in ((0, 0, '2c8c84'), (1, 0, '2c8c84'), (2, 0, '1c5c64'), (0, 1, '54d8b8'), (1, 1, 'd0fff0'), (2, 1, '2c8c84'), (0, 2, '54d8b8'), (1, 2, '54d8b8'), (1, 3, 'a0f0d8'))]
    return a
def hang(w, seed):                                                           # hangs from the ceiling: 24 x 8, tied at the first row
    r = R(seed); a = np.tile(KEEP, (8, 24, 1)); P = lambda x, y, c: a.__setitem__((y, x % 24), C(c))
    if w == 0:
        for x, n in ((2, 3), (3, 5), (4, 2), (13, 2), (18, 6)): [P(x, q, '9088a4' if q < n - 1 else 'c8c0d8') for q in range(n)]
        P(4, 3, '9088a4'); P(5, 1, '9088a4'); P(6, 0, '9088a4')
    if w == 1:
        for x in range(24):
            n = int(max(0, 2.4 * np.sin(x * .9) + r.rand() * 3))
            for q in range(min(7, n)): P(x, q, '6c4438' if q < n - 1 else '9c6848')
        for x, n in ((9, 7), (10, 4)): [P(x, q, '4c8c3c' if q < n - 1 else 'fff090') for q in range(n)]
    if w == 2:
        for x, n in ((5, 4), (17, 6)): [P(x, q, 'fff0d8') for q in range(n)]; [P(x + u, n + v, 'ffd048') for u, v in ((0, 0), (-1, 1), (0, 1), (1, 1)) if n + v < 8]
    if w == 3:
        for x, n in ((3, 5), (4, 3), (11, 7), (12, 5), (20, 4)): [P(x, q, '2c7058' if q % 3 else '58c080') for q in range(n)]
        P(11, 7, 'ff7090')
    if w == 4:
        for x, n in ((1, 3), (2, 6), (3, 2), (8, 4), (13, 7), (14, 3), (19, 5), (20, 2)): [P(x, q, '743e88' if q < n - 1 else 'f0a8e8' if x % 2 else '54d8b8') for q in range(n)]
    return a
if __name__ == '__main__':
    B = '3c2024'
    TEX = [boards(4, [('a06440', '7c4830', 'c08454'), ('8c5438', '6c3c2c', 'ac7048'), ('b07448', '885434', 'd09860'), ('985c40', '74442f', 'b87c50')], '40222a', 'd8a870', '54303a'), bark(3), card(5), metal(7), nest(9)]
    DEEP = [(.34, '1c0e24', .55), (.36, '140c20', .55), (.52, '4c2c48', .5), (.36, '0c0e26', .5), (.34, '120822', .5)]
    for w in range(5):
        t = TEX[w]; k, c, q = DEEP[w]; d = (t * k) * (1 - q) + (C(c) + t * k * .5) * q; a = np.tile(KEEP, (72, 96, 1)); a[:48, :48] = t; a[:48, 48:] = d
        T, L, Q, F = top(w, 1), side(w, 'l', 2), side(w, 'r', 3), foot(w, 4)
        a[48:54, 0:24] = T; a[48:54, 24:48] = F; a[48:72, 48:54] = L; a[48:72, 54:60] = Q; a[48:54, 60:84] = corners(w, T, L, Q, F); a[54:60, 60:84] = inner(w); a[54:62, 0:24] = over(w, 5); a[54:62, 24:48] = hang(w, 6)
        o = a.clip(0, 255).astype(np.uint8); s = ~((o == [255, 0, 255]).all(-1) | (o == [0, 255, 0]).all(-1)); q8 = o.copy(); q8[s] = (q8[s] // np.array([8, 4, 8]) * np.array([8, 4, 8])).astype(np.uint8); q8 = few(q8, s, 240); Image.fromarray(np.dstack([q8, np.where((o == [255, 0, 255]).all(-1), 0, 255).astype(np.uint8)]), 'RGBA').save(f'{HERE}/ter{w}.png')
    print('ground')
