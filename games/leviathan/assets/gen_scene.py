#!/usr/bin/env python3
"""Leviathan: paints the skies, the six giants as you sail up to them, the places on the way and the small signs (then `mote bake`). python3 assets/gen_scene.py"""
from paint import *
SH = 88                                                   # the sea begins at row 88; the game paints it, and everything in it upside down
def clouds(a, seed, y0, y1, lit, mid, dark, sun, cover=.5, sx=26, k=1):          # heaped clouds, thick enough to have a bright side and a shadow
    h, w = a.shape[:2]; X, Y = grid(w, h); n = noise(w * 2, h * 4, seed, ((sx, 1), (sx // 2, .6), (max(3, sx // 5), .42), (3, .22)))[::4, ::1][:h, :w]; e = np.interp(Y, [y0 - 6, y0 + 4, y1 - 4, y1 + 5], [-.3, 0, 0, -.34]); d = (n - (1 - cover) + e) * 6; m = np.clip(d * 1.6, 0, 1)
    gy, gx = np.gradient(blur(np.clip(d, 0, 2), .8)); L = np.hypot(X - sun[0], Y - sun[1]) + 1; l = ((gx * (sun[0] - X) + gy * (sun[1] - Y)) / L * -1.5 + .42 - np.clip(d, 0, 2) * .12 + 14 / (L + 24)).clip(0, 1); c = grad([(0, dark), (.45, mid), (1, lit)], l); return a * (1 - m[..., None] * k) + c * m[..., None] * k
def sky(i, st, layers, sun, seed, stars=20, rays=0):
    X, Y = grid(W, SH); a = grad(st, Y); sx, sy, r, sc, gc = sun; R = random.Random(seed)
    for _ in range(stars): x, y, q = R.random() * W, R.random() * 56, R.random() ** 2; px(a, x, y, C('fff4ff'), .25 + .75 * q); q > .8 and [px(a, x + u, y + v, C('c0d0ff'), .35) for u, v in ((1, 0), (-1, 0), (0, 1), (0, -1))]
    glow(a, sx, sy, r * 4.5, C(gc), .34); glow(a, sx, sy, r * 2, C(gc), .5); d = np.hypot(X - sx, Y - sy); q = np.clip(r + .5 - d, 0, 1)[..., None]; a = a * (1 - q) + (C(sc) * (1 - .1 * ((Y - sy) / r).clip(-1, 1)[..., None])) * q
    for L in layers: a = clouds(a, *L[:-1], (sx, sy), *L[-1])
    if rays: g = np.arctan2(Y - sy, X - sx); w = (np.sin(g * 17 + 1) + .6 * np.sin(g * 29)).clip(0, 1.4) * np.exp(-d / 70) * rays; a = a + w[..., None] * C(gc)
    save(a.clip(0, 255), f'sky{i}')
def skies():
    sky(0, [(0, '12123c'), (30, '4a2c74'), (58, 'c84c68'), (76, 'ff9850'), (88, 'ffe090')], [(41, 6, 34, 'ff9c90', '8c4888', '2c2058', (.44, 30, .85)), (45, 40, 70, 'ffe0a0', 'e86c70', '6c3070', (.5, 22, .95))], (22, 74, 9, 'fffbe0', 'ffc060'), 4, 34, .16)
    sky(1, [(0, '34204c'), (34, '98405c'), (62, 'f08c44'), (88, 'ffe490')], [(14, 4, 40, 'ffd8a0', 'd06858', '542850', (.5, 30, .9)), (17, 48, 74, 'fff0b0', 'f09450', 'a04450', (.48, 20, .9))], (100, 40, 9, 'fffbe0', 'ffb050'), 14, 8, .14)
    sky(2, [(0, '18408c'), (40, '4c94d4'), (70, 'a8dcf0'), (88, 'f8f8dc')], [(24, 4, 44, 'ffffff', 'b8d4f0', '5478b4', (.5, 32, .95)), (27, 46, 76, 'ffffff', 'd0e4f0', '80a8cc', (.55, 22, .95))], (22, 20, 7, 'ffffff', 'fff0b0'), 24, 0, .1)
    sky(3, [(0, '04061c'), (40, '14184c'), (70, '34308c'), (88, '7c68c8')], [(34, 6, 40, 'a8b0ff', '3c3c88', '0c0c34', (.42, 30, .8)), (37, 50, 78, 'c0b8ff', '5c50a8', '1c1850', (.48, 22, .85))], (102, 20, 9, 'fbfdff', '98a8ff'), 34, 80)
    sky(4, [(0, '240c30'), (30, '801c44'), (60, 'e85040'), (88, 'ffc070')], [(44, 4, 40, 'ffa080', 'a03450', '30103c', (.48, 30, .9)), (47, 46, 74, 'ffd890', 'e85c48', '802048', (.46, 22, .92))], (64, 58, 13, 'fff0b8', 'ff8840'), 44, 12, .2)
    sky(5, [(0, '040c18'), (36, '0c3040'), (66, '2c7c78'), (88, 'c0e8a0')], [(54, 4, 44, 'a0e8c0', '2c6468', '081c2c', (.48, 30, .85)), (57, 50, 78, 'd8ffc0', '4c9484', '184450', (.48, 22, .85))], (64, 26, 15, 'f4ffdc', '80e0b0'), 54, 34, .12)
    sky(6, [(0, '0c0c34'), (26, '3c2070'), (50, 'b43c70'), (70, 'ff8048'), (88, 'ffe490')], [(61, 0, 36, 'ff9a98', '7c3c88', '1c1848', (.47, 32, .9)), (64, 38, 72, 'ffe8a8', 'f07468', '6c2c6c', (.5, 22, .95))], (30, 62, 13, 'fffde8', 'ffb850'), 64, 40, .26)
class Big:                                                 # a giant: shapes painted over with weather and hide
    def __init__(s): s.a = np.zeros((104, W, 3)); s.m = np.zeros((104, W), bool)
    def put(s, t, x=0, y=0):
        a, m = t; h, w = m.shape; x, y = int(round(x)), int(round(y))
        for j in range(max(0, -y), min(h, 104 - y)):
            for i in range(max(0, -x), min(w, W - x)):
                if m[j, i]: s.a[y + j, x + i] = a[j, i]; s.m[y + j, x + i] = 1
    def hide(s, fn, ramp, seed, y0, y1, lightx=30, grain=.32, edge='181038', tex=((14, 1), (5, .6), (2, .4))):
        t = Thing(W, 104, 4); fn(t); a, m = t.done(edge); dd = edt(m); X, Y = grid(W, 104); n = noise(W, 104, seed, tex); r = a.mean(-1) / 255
        lum = np.clip(.5 * r + .55 - .55 * (Y - y0) / (y1 - y0) + grain * (n - .5) + .18 * np.exp(-((X - lightx) / 34) ** 2) - .1, 0, 1); inn = m & (dd > 1); a[inn] = (grad(ramp, lum) * (.62 + .5 * r[..., None]))[inn]; s.put((a, m)); return a, m, n
    def top(s, x):
        q = np.nonzero(s.m[:, int(min(max(x, 0), W - 1))])[0]; return q[0] if len(q) else 90
    def grass(s, x0, x1, seed, cs=('a8e070', '5cb060', '2c6a58'), deep=5):
        n = noise(W, 104, seed, ((12, 1), (5, .8))); T = [s.top(x) for x in range(W)]
        for x in range(x0, x1):
            for k in range(int(deep + 7 * n[20, x] + 3 * math.sin(x * .7))): y = T[x] - 1 + k; 0 <= y < 104 and (px(s.a, x, y, C(cs[0]) if k == 0 else C(cs[1]) * (1.1 - .05 * k) if k < 5 else C(cs[2])), s.m.__setitem__((y, x), True))
    def save(s, i): save(s.a, f'giant{i}', s.m.astype(float))
import village as V
KEEL = {'8a2440': V.RUST, '2c4a8a': V.SLATE, '8a5a14': V.OCHRE, '3a4a7a': V.SLATE, '1c5a6a': V.TEAL}
def build(B, fn, glow=.3): p = V.Pen(B.a, B.m); fn(p); p.glow(5, glow)
def hut(B, x, y, w, h, c0, c1, lit=0): build(B, lambda p: V.cabin(p, int(x), int(y) - 1, w, h, KEEL[c0], w + h))
def tree(c0, c1, w=18, h=22, seed=1): s = Thing(w, h); s.tube('3a2020', '9a6848', [(w / 2, h - 1), (w / 2 + .6, h * .5)], 1.7, 1.2); [s.ell(c0, c1, w / 2 + x * w / 20, h * .34 + y, r * w / 20, r * .9 * w / 20) for x, y, r in ((-4.6, 3, 4.6), (4.8, 3, 4.6), (0, -1.6, 6), (0, 4, 5))]; return s.done('1c0c14')
def coral(seed, c0, c1, w=12, h=13):
    R = random.Random(seed); s = Thing(w, h)
    for k in range(5): x = w * (.18 + .16 * k); s.tube(c0, c1, [(w / 2 + (x - w / 2) * .3, h - 2), (x, h * .6), (x + R.uniform(-1, 1), R.uniform(1.5, h * .4))], 1.7, 1.1)
    return s.done('140a20')
def eye(B, x, y, r=4.8, sq=1.35, c0='ffc040', c1='b04818', lid='3c4684', pw=1.5):
    X, Y = grid(W, 104); d = np.hypot((X - x) / sq, Y - y); B.a[d < r + 2] = B.a[d < r + 2] * .4 + C('100a28') * .6; B.a[d < r] = grad([(0, c0), (r, c1)], d)[d < r]; B.a[(abs(X - x) < pw) & (abs(Y - y) < r * .72)] = C('180818'); px(B.a, x - 2, y - 2, C('ffffff')); B.a[(d < r + 1.2) & (Y < y - r * .54)] = C(lid)
def places():
    import ink as K, giants as G
    PH = 62; X, Y = grid(W, PH)
    def water(a, h, dark, k=.6):
        for y in range(h, PH): o = [int(x + 1.5 * math.sin(y * 1.7) + (y - h) * .05 * math.sin(y * .8)) % W for x in range(W)]; a[y] = a[max(0, h - 1 - int((y - h) * 1.5))][o] * k + C(dark) * (1 - k)
    a = grad([(0, '18184c'), (22, '6c3078'), (44, 'ff8c58')], Y); a = clouds(a, 71, 2, 26, 'ffa890', '9c4c84', '2c1c58', (64, 44), .5, 26, .85); a = clouds(a, 74, 26, 44, 'ffe0a0', 'f07c68', '803870', (64, 44), .5, 18, .9); B = Big(); s = K.Form(W, 104, 0); s.mass([(-6, 46), (-4, 36), (14, 31), (30, 34), (48, 27), (72, 31), (96, 24), (118, 30), (134, 36), (134, 50), (-6, 50)], ('141c3c', '30485c', '5c8068', 'e0b888'), 16, K.field(4, ((9, 1), (3, .6))) * 5, 'ffb070'); T0 = lambda q: float(np.interp(q, [-4, 14, 30, 48, 72, 96, 118, 134], [36, 31, 34, 27, 31, 24, 30, 36])) + 1; G.turf(s, 0, 128, T0, 5, ('143040', '2c6454', '78a468', 'ffd8a0'), 200, 4, 1, 12); [G.crown(s, x, T0(x) - 3, 3.6, ('101c38', '285050', '68906c', 'ffd090'), x, True, 4) for x in (8, 32, 52, 76, 110, 122)]; h, m = s.out(); m = np.array(m); m[44:] = 0; B.put((h, m))
    def pier(p):
        p.r(4, 43, 120, 1, 'e0b080'); p.r(4, 44, 120, 2, '8c5c48'); [p.p(x, y, '5c3844') for x in range(5, 124, 4) for y in (44, 45)]; [p.r(x, 46, 2, 7, '4c3040') for x in range(8, 122, 14)]
        [V.rib(p, x, 43, h, 8, s) for x, h, s in ((2, 27, 1), (47, 30, 1), (81, 30, -1), (125, 27, -1))]; V.hull(p, 10, 43, 20, 8, V.RUST, V.BONE, 6, 1, 1); V.port(p, 20, 32); p.win(14, 39, 2, 2); V.door(p, 22, 43, 5); V.hull(p, 34, 43, 13, 7, V.TEAL, V.WOOD, 8, 2); V.port(p, 40, 31, 0); V.door(p, 39, 43, 5)
        V.hull(p, 56, 43, 17, 1, V.WOOD, V.BONE, 9, 3); [V.door(p, x, 43, 6) for x in (60, 66)]; V.hull(p, 57, 33, 15, 8, V.OCHRE, V.LIME, 5, 4); V.port(p, 64, 23); p.win(61, 30, 2, 2); p.win(66, 30, 2, 2); V.shell(p, 86, 43, 31, 6, V.ROSE, 12); V.hull(p, 94, 43, 17, 8, V.SLATE, V.BONE, 6, 5); V.port(p, 102, 32); p.win(98, 39, 2, 2); V.door(p, 104, 43, 5); V.hull(p, 112, 43, 12, 6, V.RUST, V.WOOD, 5, 6); V.port(p, 118, 34, 0)
    build(B, pier); water(a, 45, '1c1848')
    for j in range(PH): a[j][B.m[j]] = B.a[j][B.m[j]]
    P = [(0, 8), (34, 17), (68, 13), (100, 18), (127, 7)]
    for k, (x, y) in enumerate(curve(P, 10)): px(a, x, y, C('3a2040')); (k % 4 == 2) and (rect(a, x - 1, y + 1, 3, 3, C(['ffd060', 'ff8a70', '80e8e0'][k // 4 % 3])), glow(a, x, y + 2, 4, C('ffb050'), .4))
    save(a.clip(0, 255), 'place0')
    a = grad([(0, '1c4c94'), (24, '5ca4d8'), (46, 'f4f0d0')], Y); a = clouds(a, 81, 0, 24, 'ffffff', 'bcd8f0', '5888b8', (100, 6), .5, 28, .95); a = clouds(a, 84, 24, 46, 'ffffff', 'd8e8f0', '88b0cc', (100, 6), .52, 18, .95); B = Big(); s = K.Form(W, 104, 0); f = K.field(6, ((8, 1), (3, .7), (1.2, .4))); s.mass([(-6, 48), (0, 36), (10, 26), (18, 30), (26, 24), (36, 36), (46, 46), (46, 50), (-6, 50)], ('405c88', '6c8cb4', 'a8c8dc', 'f4fcff'), 14, f * 3.4, None); s.I.m[46 * K.S:] = 0; s.mass([(8, 47), (20, 43), (40, 40), (66, 38.4), (92, 40), (112, 43.4), (124, 47), (112, 51), (66, 53), (20, 51)], ('684838', 'c89858', 'f8dc98', 'fffbe0'), 9, f * 1.6 + .25 * np.sin(s.I.y * 4 + s.I.x * .25 + f * 6), 'fff0c0', edge=.1)
    T1 = lambda q: float(np.interp(q, [8, 20, 40, 66, 92, 112, 124], [47, 43, 40, 38.4, 40, 43.4, 47])); G.turf(s, 26, 48, T1, 3, n=36, l=3.6, hang=2); G.turf(s, 84, 108, T1, 4, n=40, l=3.6, hang=2)
    for x, y, l, h in ((36, 42, -1, 25), (28, 44, -1, 15), (95, 42, 1, 27), (105, 44, 1, 17)):                    # palms: a ringed trunk, then every leaf with its fingers
        U, V_ = x + l * h * .3, y - h; s.st([(x, y + 1), (x + l * h * .04, y - h * .5), (U, V_)], (1.5, .9), ('3c2020', '8c5838', 'd8a068', 'fff0c0'), round_=.7, tex=lambda t, v, w: 1 - .28 * (np.sin(t * h * 2.6) > .5)); k = h / 25
        for u, v, c in ((-13, 6, 0), (13, 6, 0), (-6, 11, 0), (7, 11, 0), (-13, -2, 1), (13, -2, 1), (-7, -7, 1), (8, -7, 1)):
            P = K.path([(U, V_), (U + u * .5 * k, V_ + (v * .3 - 4) * k), (U + u * k, V_ + v * k)], 14); col = (('0c3c38', '1c7848', '68c058'), ('186040', '48b050', 'd0ff80'))[c]; s.st(P, .5, col, None, round_=.3); [s.st([tuple(q), (q[0] + (1.4 if u > 0 else -1.4) * k, q[1] + (3.6 - 2.2 * n / 14) * k)], lambda t: .62 * (1 - t) + .1, col, None, round_=.2) for n, q in enumerate(P[1:], 1)]
        [s.bl(U + d, V_ + 1.4, 1, 1, ('50281c', 'a86838', 'e8b070')) for d in (-1, 1)]
    B.put(s.out())
    build(B, lambda p: ([V.rib(p, x, 43, h, 7, s) for x, h, s in ((40, 13, 1), (45, 18, 1), (50, 22, 1), (55, 24, 1), (60, 23, 1))], [p.p(x, 25 - 5 * math.sin((x - 46) / 26 * math.pi) + r, V.BONE[r * 2]) for x in range(46, 73) for r in (0, 1)], V.skull(p, 66, 30)), 0); water(a, 47, '1c5a78', .55)
    for j in range(PH): a[j][B.m[j]] = B.a[j][B.m[j]]
    save(a.clip(0, 255), 'place1')
    a = grad([(0, '040820'), (24, '182860'), (40, '5468b0')], Y); R = random.Random(4); [px(a, R.random() * W, R.random() * 34, C('ffffff'), R.uniform(.2, .9)) for _ in range(46)]; glow(a, 96, 14, 26, C('6078d8'), .5); d = np.hypot(X - 96, Y - 14); q = np.clip(8.5 - d, 0, 1)[..., None]; mo = C('fbfaf0') * (1 - .3 * (noise(W, PH, 9, ((5, 1), (3, .5))) > .56) * .6)[..., None] - (((X - 96) * .5 + (Y - 14) * .7).clip(0, 9) * 5)[..., None]; a = a * (1 - q) + mo * q
    a = clouds(a, 91, 4, 24, 'b8c4ff', '4c5898', '101840', (96, 14), .45, 28, .85); a = clouds(a, 94, 26, 41, 'd0d8ff', '6878b8', '202c60', (96, 14), .5, 20, .9); water(a, 40, '061430', .5)
    for y in range(41, PH):                                                  # the moon's road, in broken strokes that widen towards you
        k = y - 40; o = 2.2 * math.sin(y * 1.9) + 1.2 * math.sin(y * .7); w = 2.4 + k * .42
        for x in range(W): u = abs(x - 96 - o) / w; u < 1 and math.sin(x * .55 + y * 2.3) + math.sin(x * .23 - y * 1.1) > -.5 + u and px(a, x, y, C('f8f4e0'), .8 - .5 * u)
    save(a.clip(0, 255), 'place2')
def figures():                                             # who and what you meet: 40 x 40 each (the things are in sculpt.py)
    import sculpt as Z, cast
    def met(n): s = cast.Who(0); getattr(cast, n)(s); a, m = s.shot(1, s.fine, .6); return a[2:], m[2:]
    F = [Z.bell(), met('elder'), Z.wreck(), met('asking'), Z.chest(), Z.calf(), Z.lamps(), Z.menhir(), met('village'), Z.teeth()]
    save(np.vstack([np.hstack([f[0] for f in F[k:k + 5]]) for k in (0, 5)]), 'figures', np.vstack([np.hstack([f[1] for f in F[k:k + 5]]) for k in (0, 5)]).astype(float), dither=False)
def signs():                                                 # the gifts; the chart's pictures are in bits.py
    I = []
    s = Thing(16, 16); s.ell('8a1430', 'ff7a80', 5.4, 6, 4, 4); s.ell('8a1430', 'ff7a80', 10.6, 6, 4, 4); s.poly('8a1430', 'ff7a80', [(1.8, 7.6), (14.2, 7.6), (8, 14.6)], 4); s.line('ffffff', [(4, 4.4), (5.4, 3.8)], 1.2); I.append(s.done('180814'))                               # heart
    s = Thing(16, 16); s.poly('5a3418', 'd89858', [(5, 1), (10, 1), (10, 8), (15, 10.4), (15, 14), (4, 14)], 4); s.line('fff0d0', [(4.6, 14.4), (14.6, 14.4)], 1.4); s.line('fff0d0', [(0, 6), (3, 6)], 1.2); s.line('fff0d0', [(0, 10), (3, 10)], 1.2); I.append(s.done('180814'))                    # boot
    s = Thing(16, 16); s.line('8a6a40', [(3, 13), (8, 8)], 2); s.poly('6a7888', 'ffffff', [(6, 6), (14.6, 1), (10, 10)], 3); s.line('ffd060', [(4.4, 8), (8, 11.6)], 1.8); I.append(s.done('180814'))                    # edge
    s = Thing(16, 16); [s.poly('8a5a10', 'fff0a0', [(8 + 7 * math.sin(k * math.pi / 2.5 + d) * r, 8 - 7 * math.cos(k * math.pi / 2.5 + d) * r) for k in range(5) for d, r in ((0, 1), (math.pi / 5, .45))], 4)]; I.append(s.done('180814'))                    # star
    s = Thing(16, 16); s.poly('2c5a7a', 'c0f4ff', curve([(1.6, 12), (4, 5), (13.6, 2)]) + curve([(13.6, 2), (12, 10), (4, 13)]), 4); s.line('ffffff', [(3, 13.6), (11, 5)], .9); I.append(s.done('180814'))                    # feather
    s = Thing(16, 16); s.ell('8a88a8', 'ffffff', 8, 8.6, 5, 5); I.append(s.done('180814'))                               # pearl
    save(np.hstack([soften(g[0], g[1]) for g in I]), 'gifts', np.hstack([g[1] for g in I]).astype(float), dither=False)
if __name__ == '__main__': skies(); places(); figures(); signs()
