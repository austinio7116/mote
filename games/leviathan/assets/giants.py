#!/usr/bin/env python3
"""Leviathan: the giants as you sail up to them, 128 x 104 each, and the one on the title. python3 assets/giants.py [n ...], then `mote bake`. The sea comes up to row 88."""
import sys
from ink import *
import ink, village as V
from paint import save, px, curve
F = lambda: Form(128, 104, 0)
def town(a, m, fn, glow=.34): p = V.Pen(a, m); fn(p); p.glow(6, glow)
def tops(m): return [int(np.nonzero(m[:, x])[0][0]) if m[:, x].any() else 90 for x in range(m.shape[1])]
def turf(s, x0, x1, top, seed, cols=('123c38', '2c8050', '80d060', 'e0ff98'), n=190, l=4.4, w=1.0, hang=5):          # moss and grass, blade by blade, hanging over the side
    R = random.Random(seed); f = field(seed, ((14, 1), (5, .7)))[int(40 * ink.S)]; P = sorted(((R.uniform(x0, x1), R.random()) for _ in range(n)), key=lambda p: -p[1])
    for x, k in P:
        d = hang * (.5 + 1.7 * max(0, f[min(len(f) - 1, max(0, int(x * ink.S)))] + .35)) * k; y = top(x) + d; a = PI / 2 + .25 * sin(x * .7); c = cols[1:] if k < .3 else cols[:3] if k > .7 else cols; s.st([(x, y - 1.6), (x + cos(a) * l * .5, y + sin(a) * l * .4), (x + cos(a + .3) * l * .8, y + sin(a) * l * (.6 + .4 * k))], lambda t: w * (1 - t) ** .6 + .08, c[::-1], None, round_=.25)
    for i in range(int((x1 - x0) * .9)): x = R.uniform(x0, x1); s.st([(x, top(x) + .8), (x + R.uniform(-.8, .8), top(x) - R.uniform(.8, 2.4))], lambda t: .5 * (1 - t) + .08, cols[2:], None, round_=0)
def barnacles(s, x, y, n, rx, ry, seed):
    R = random.Random(seed)
    for _ in range(n): u, v = R.gauss(0, .5) * rx, R.gauss(0, .5) * ry; r = R.uniform(.8, 1.7); s.bl(x + u, y + v, r, r * .9, ('3c3850', '90889c', 'e8dcd0', 'ffffff')); s.bl(x + u + .1, y + v - .1, r * .42, r * .36, ('100c20', '2c2438'))
def crown(s, x, y, r, col, seed, trunk=True, h=9):                              # a broad tree: a trunk, then leaves in clumps, lit from the upper left
    R = random.Random(seed); trunk and (s.st([(x - .6, y + h), (x, y + h * .5), (x + .4, y)], (1.5, .8), ('2c1420', '6c3c30', 'b87850')), s.st([(x, y + h * .5), (x + r * .5, y + 1)], (.8, .4), ('2c1420', '7c4838')))
    for u, v, k in sorted(((cos(a) * q, sin(a) * q * .72, q) for a, q in ((R.uniform(0, 6.3), R.random() ** .5) for _ in range(26))), key=lambda p: -p[1]):
        L = .5 - .3 * u - .42 * v; q = r * R.uniform(.26, .38); i = len(col) - 1; f = ramp(*col); c = lambda t, L=L: f((np.asarray(t) * .75 + L * .5 - .18).clip(0, 1)); s.I.blob(x + u * r * .75, y + v * r * .75, q, q * .8, c)
    for _ in range(int(r * 5)): u, v = R.gauss(0, .42), R.gauss(-.12, .34); s.st([(x + u * r, y + v * r), (x + u * r + .9, y + v * r + .5)], lambda t: .5 * (1 - t) + .1, col[-2:] if u + v < .1 else col[1:3], None, round_=0)
AUT = [('541420', 'b03018', 'f88028', 'ffd070'), ('5c2c10', 'c07810', 'ffc830', 'fff8a0'), ('480c28', 'a01c30', 'f05848', 'ffb088')]; PINE = ('0c2830', '1c6048', '50b060', 'd0ff90')
def fluke(s, x, y, w, stock, col, rim, wide=(1, 1), lift=0., turn=0., wet=14, seed=5):      # a whale's tail held up out of the sea, one body from the water to the tips. x, y: the notch; w: half its span; stock: (x, y, half width) from the water up to the waist; wide: how far each half reaches; lift: how high the tips are held
    I = s.I; X, Y = I.x, I.y; edge = [(.0, .50), (.10, .37), (.24, .25), (.46, .13), (.72, .02), (1.0, -.17), (.88, -.20), (.68, -.17), (.46, -.20), (.24, -.27), (.08, -.24), (0, -.12)]
    at = lambda u, v, q: (x + u * wide[q > 0] * q * w * cos(turn) - (v - lift * u * u) * w * sin(turn), y + (v - lift * u * u) * w + u * wide[q > 0] * q * w * sin(turn))
    P = np.array(stock, float); d = np.gradient(P[:, :2], axis=0); d /= np.hypot(d[:, 0], d[:, 1])[:, None]; nrm = np.stack([-d[:, 1], d[:, 0]], 1); L, R_ = P[:, :2] - nrm * P[:, 2:], P[:, :2] + nrm * P[:, 2:]
    body = s.mask([tuple(p) for p in path([tuple(p) for p in L], 60)] + [tuple(p) for p in path([tuple(p) for p in R_], 60)[::-1]], False); F = [s.mask([at(u, v, q) for u, v in edge]) for q in (-1, 1)]
    r = np.hypot(X - x, Y - y - .35 * w); an = np.arctan2(X - x, y + .6 * w - Y); fl = F[0] | F[1]; ribs = .5 * np.sin(an * 13) * (r / w - .25).clip(0, 1) * fl
    s.mass(body | fl, col, w * .30, ribs + .5 * field(seed, ((9, 1), (3, .5))), rim, rk=.7, amb=.2, gain=.8)
    s.st([tuple(p) for p in P[1:, :2] + nrm[1:] * -.25 * P[1:, 2:]] + [(x, y + .1 * w)], lambda t: 1.3 * (1 - t) + .4, col[2:4], None, round_=.5, light=(-.6, -.6))      # the keel along the back of it
    for q in (-1, 1): s.st([at(u, v, q) for u, v in ((.10, .36), (.24, .24), (.46, .12), (.72, .01), (.98, -.16))], lambda t: .75 * (1 - t * .6), col[2:], None, round_=.4)      # the thick front edge catches the light
    s.st([at(0, v, 1) for v in (-.14, .0, .12)], lambda t: .6 * (1 - t) + .1, col[:2], None, round_=0)      # the notch
    R = random.Random(seed)
    for _ in range(wet): q = R.choice((-1, 1)); u = R.uniform(.2, .95); a, b = at(u, float(np.interp(u, [0, .1, .24, .46, .72, 1], [.5, .37, .25, .13, .02, -.17])), q); h = R.uniform(2, 7) * w / 24; s.st([(a, b), (a, b + h)], lambda t: .36 * (1 - t) + .08, ('a8e0f0', 'f4ffff'), None, round_=0)      # the sea runs off it
def tail0(s, BL): fluke(s, 18, 46, 23, [(-3, 106, 18), (2, 92, 14), (8, 79, 9.6), (13.4, 68, 6.2), (16.6, 60, 4.4), (17.6, 54, 4)], BL, '80d0f0', wide=(.86, 1), lift=.12, turn=-.14)
def tail6(s, BL): fluke(s, 19, 52, 21, [(27, 106, 16), (24.4, 94, 12.6), (21.6, 82, 8.6), (19.8, 72, 5.6), (19.1, 64, 4), (19, 59, 3.7)], BL, 'ffc090', wide=(1, .9), lift=.12, turn=.1)      # the title whale faces left: this is another one, going down beside it
# ------------------------------------------------------------------ the whale
def whale(s=None):
    s = F(); I = s.I; x, y = I.x, I.y; n = field(3, ((15, 1), (6, .55))); BL = ('080c28', '182c64', '2c5c98', '60a4cc', 'c0f0f4')
    tail0(s, BL)
    body = [(8, 112), (12, 97), (19, 82), (30, 67), (46, 55.5), (72, 50.5), (96, 53), (113, 61), (123, 71), (126.5, 82), (124, 94), (118, 108)]
    jaw = np.interp(x, [60, 72, 86, 100, 114, 127], [76, 79.5, 82.4, 82.6, 79.6, 74]); pl = (y > jaw + .8) & (x > 58 + 9 * np.sin((y - 76) * .13) ** 2 - (y - 80) * .5); g = np.where(pl, 1.1 * np.abs(np.sin((y - jaw) * 1.25)) ** .6, 0)
    folds = 1.0 * s.near([(84, 62), (92, 58), (102, 58), (112, 63)], 2.4) + .8 * s.near([(80, 66), (82, 74), (90, 79)], 1.8) + .6 * s.near([(116, 66), (118, 72), (116, 78)], 1.6)
    m = s.mass(body, BL, 25, n * 3.4 + g + folds * 1.6 - 1.6 * s.near([(127, 74), (114, 79.6), (100, 82.6), (86, 82.4), (72, 79.5), (62, 76)], 1.3), '70d8f0', fall=(56, 104, .34), tint=(('283050', '6878a0', 'b8c4cc', 'f4f0dc'), pl * .82))
    s.on(m, '081028', s.near([(127, 74), (114, 79.6), (100, 82.6), (86, 82.4), (72, 79.5), (62, 76)], .8) * .95); s.on(m, 'b0e8f0', (n > .17) * .22 * (y < jaw)); R = random.Random(9)
    for P in ([(40, 66), (50, 72), (58, 82)], [(44, 64), (54, 70), (63, 81)], [(48, 63), (58, 69), (66, 77)]): s.st(P, tap(.55, .3, .4), ('90c0d8', 'e0f8f8'), None, round_=.2)                      # old scars
    for i in range(90): u = R.uniform(4, 82); v = R.uniform(66, 90); m[int(v * 8), int(u * 8)] and s.bl(u, v, R.uniform(.25, .6), .3, ('78b8d8', 'd8f8ff'))
    top = lambda q: float(np.interp(q, *zip(*[(p[0], p[1]) for p in body[1:9]]))) - 1.6 * (24 < q < 112); s.orb(103, 70, 5.4, 4.2, 1, lid=('101c44', '3870a8', 'a0dcf0'), tilt=.1, hood=.34, brow=2); barnacles(s, 122, 74, 12, 4, 4, 2); barnacles(s, 90, 60, 7, 5, 2, 3); barnacles(s, 70, 73, 9, 5, 4, 4); barnacles(s, 34, 76, 10, 5, 5, 5)
    turf(s, 31, 104, top, 7, n=215, hang=6)
    for X, c in ((32, ('541038', 'c03060', 'ff90a0', 'ffe0d0')), (108, ('5c280c', 'd07820', 'ffd060', 'fff8c0'))): [s.st([(X, top(X) + 3), (X + d * .6, top(X) - 3), (X + d, top(X) - 7 + abs(d) * .5)], lambda t: 1.1 - .4 * t, c) for d in (-5, 4.6, -2.4, 2.2, 0)]
    a, m = s.out(); g = {q: int(top(q)) + 1 for q in range(128)}
    def t(p):
        y = lambda q: g[q]; V.hull(p, 36, y(43) + 1, 16, 8, V.RUST, V.BONE, 5, 1); V.port(p, 44, y(43) - 8); p.r(42, y(43) - 3, 3, 4, '40263a')
        V.hull(p, 56, y(64) - 9, 15, 8, V.TEAL, V.WOOD, 6, 2, 1); V.port(p, 63, y(64) - 19); p.win(60, y(64) - 13, 2, 2); p.win(66, y(64) - 13, 2, 2); V.hull(p, 53, y(62) + 1, 20, 1, V.WOOD, V.BONE, 9, 3); [p.r(56 + i * 6, y(62) - 5, 3, 6, '40263a') for i in range(3)]; p.r(56, y(62) - 5, 3, 1, 'ffc850'); p.r(62, y(62) - 4, 3, 3, 'ffc850')
        V.hull(p, 85, y(91) + 2, 15, 7, V.OCHRE, V.BONE, 5, 4); V.port(p, 92, y(91) - 7); V.door(p, 88, y(91) + 2); [V.rib(p, q, y(q) + 2, h, 7, d) for q, h, d in ((38, 22, 1), (53, 14, -1), (74, 20, -1), (83, 24, 1), (103, 24, -1))]; V.shell(p, 79, y(79) + 1)
    town(a, m, t); return a, m
# ------------------------------------------------------------------ the stag
def stag():
    s = F(); I = s.I; x, y = I.x, I.y; n = field(5, ((10, 1), (4, .7), (1.4, .5))); BR = ('1c0a18', '582420', 'a8582c', 'e8a050', 'fff0b8'); ANT = ('40202c', '986848', 'ecc890', 'fffbe0')
    for P in ([(26, 72), (27, 88), (26, 106)], [(68, 74), (70, 90), (69, 106)]): s.st(P, lambda t: 5 - 1.4 * t, ('14081c', '3c1c24', '703c2c'), round_=.8)
    s.mass([(5, 72), (10, 56), (24, 49), (44, 51), (62, 49), (76, 48), (86, 60), (84, 78), (70, 87), (46, 88), (22, 90), (9, 84)], BR, 20, n * 2.4, 'ffb060', fall=(56, 96, .4)); s.fur(43, 71, 38, 18, 620, .35, 5.2, .85, BR[:4], .3)
    for P in ([(16, 76), (15, 90), (17, 106)], [(77, 74), (80, 90), (79, 106)]): s.st(P, lambda t: 6 - 2 * t, BR, ('ffb060', 'ffe0a0'), round_=.75); 
    s.fur(16, 82, 5, 14, 90, 1.5, 4, .7, BR[:4]); s.fur(78, 80, 6, 14, 100, 1.5, 4, .7, BR[:4])
    s.st([(78, 70), (84, 52), (93, 38)], lambda t: 14 - 6 * t, BR, round_=.8); s.hair(86, 54, 4, .3, 3.3, 64, 17, 1.6, ('2c1020', '7c3420', 'd88838', 'ffe8a0'), None, .25, 1.5); s.fur(87, 50, 9, 17, 260, 1.9, 7, 1, ('30101c', '88401c', 'e09840', 'ffecb0'), .2)
    for q, k in ((1, .72), (-1, 1)):                                          # antlers, near one last
        c = ANT if k == 1 else ('301828', '6c4838', 'b08c68'); X = lambda v: 98 + (v if q < 0 else v * .92 + 5); O = 0 if q < 0 else -1
        for P, w in (([(0, 28), (-4, 18), (-14, 11), (-22, 4), (-21, -3)], 2.1), ([(-9, 14), (-9, 6), (-5, 0)], 1.2), ([(-17, 8), (-26, 10), (-31, 6)], 1.1), ([(-1.4, 22), (4, 15), (3, 7), (7, 1)], 1.4)) if q < 0 else (([(0, 28), (7, 18), (17, 13), (23, 5), (21, -3)], 2), ([(11, 16), (12, 7), (9, 1)], 1.2), ([(19, 10), (26, 10), (30, 6)], 1.1)): s.st([(X(a), b + O) for a, b in P], lambda t: w * (1 - .7 * t), c, ('ffe0a0', 'ffffff') if k == 1 else None, tex=lambda t, v, ww: 1 - .22 * (np.sin(t * 50 + v * 3) > .6))
    R = random.Random(3)
    for X, Y, r, c in ((77, 3, 4.6, 0), (67, 7, 3.6, 1), (93, 2, 3.4, 2), (106, 3, 3.6, 1), (121, 3, 4.4, 0), (126, 9, 3, 2), (112, 3, 3, 0)): crown(s, X, Y, r, AUT[c], int(X), False)
    s.st([(92, 33), (84, 30), (78, 32)], lambda t: 3.0 * math.sin(t * PI * .8 + .4), BR, ('ffe0a0', 'fff0c0')); s.st([(91, 32.6), (85, 31.4)], lambda t: 1.3 * (1 - t) + .1, ('4c1420', 'c06050'))
    s.mass([(88, 34), (93, 25.6), (102, 24.6), (110, 29), (117, 37), (124.5, 43), (126, 49), (121.6, 53.6), (113, 54), (104, 51), (95, 49), (89, 43)], BR, 9, n * 1.6 + 1.2 * s.near([(94, 30), (104, 30), (112, 36), (119, 43)], 2.2) + .9 * s.near([(98, 46), (106, 44), (112, 47)], 1.8), 'ffc070', fall=(40, 58, .3)); s.fur(98, 40, 7, 8, 120, .35, 3.4, .6, BR, .3); s.st([(100, 26.6), (110, 32), (119, 41)], lambda t: 1.5 * math.sin(t * PI) ** .6 + .1, ('ffd898', 'fffbe0'), round_=.3)
    s.bl(123.4, 45.4, 2.9, 2.5, ('0c0410', '2c1420', '785060', 'e0c0c0')); s.st([(124.6, 50.4), (118, 51), (112, 49)], lambda t: .5, ('200810', '200810'), round_=0); s.orb(105, 36.4, 3.2, 2.5, 1, ('fffcc0', 'ffd040', 'd06010', '401010'), lid=('38141c', 'a05828', 'ffd890'), tilt=-.25, hood=.3, brow=1.3, gk=.4)
    for i in range(9): s.st([(110 - i * 2.1, 51.6 + i * .3), (109 - i * 2.4, 58 + i * .8), (110 - i * 2.9, 65 + i * 2 - abs(i - 4))], lambda t: 1.1 * (1 - t) ** .7 + .08, ('fff0b0', 'e09848', '803820'), None, round_=.3)
    top = lambda q: float(np.interp(q, [5, 10, 24, 44, 62, 76, 86], [70, 55.6, 48.4, 50, 48, 47, 56])); turf(s, 9, 80, top, 11, ('302c18', '808020', 'd8c040', 'fff8a0'), 170, 4, 1, 5)
    for X, r, c, h in ((12, 7, 0, 9), (67, 7.4, 2, 9), (24, 9.6, 1, 12), (76, 6, 1, 7), (54, 9.4, 0, 12), (38, 6, 2, 7)): crown(s, X, top(X) - h + 1, r, AUT[c], int(X) + 3, True, h)
    a, m = s.out(); T = int(top(39)); town(a, m, lambda p: (V.cabin(p, 45, T + 3, 4, 8, V.SLATE, 0), V.cabin(p, 33, T + 2, 4, 7, V.TEAL, 1))); return a, m
# ------------------------------------------------------------------ the tortoise
def tortoise():
    s = F(); I = s.I; x, y = I.x, I.y; n = field(8, ((9, 1), (3, .6), (1.2, .5))); SK = ('10202c', '285048', '58905c', 'a8cc78', 'f4ffc0'); SH = ('1c1020', '50302c', '946038', 'd8a860', 'fff0b8')
    s.st([(12, 82), (4, 84), (-4, 90)], lambda t: 5 * (1 - t) + 1, SK, round_=.7, tex=scales(7, .3))
    for X in (24, 88): s.st([(X, 82), (X + 1, 94), (X, 108)], lambda t: 10, SK, ('b0e890', 'e8ffc0'), round_=.8, tex=scales(7, .34))
    s.st([(92, 76), (103, 74), (111, 66)], lambda t: 9.6 - 2.6 * t, SK, ('b0e890', 'e8ffc0'), round_=.8, tex=lambda t, v, w: 1 - .34 * (np.sin(t * 34 + v * v * 2) > .55))
    dome = [(2, 85), (6, 68), (17, 53), (32, 43), (50, 38), (66, 39), (82, 45), (95, 57), (103, 73), (105, 84), (54, 91)]
    u, v = (x - 54) / 52, (88 - y) / 50; C_ = [(-.78, .2), (-.38, .3), (.02, .33), (.42, .3), (.8, .2), (-.6, .62), (-.2, .74), (.22, .74), (.62, .6), (-.96, 0), (0, 1.12)]; D = np.stack([np.hypot((u - a) * 1.12, (v - b) * 1.06) for a, b in C_]); so = np.sort(D, 0); e = so[1] - so[0]
    plate = 3.4 * np.minimum(1, e / .16) ** .6 + .55 * np.sin(so[0] * 52) * (e > .06) + n * 1.6
    m = s.mass(dome, SH, 24, plate, 'ffc070', fall=(48, 94, .3), tint=(('18302c', '386840', '88a850', 'e0f0a0'), ((e < .1) * .75 + (n > .12) * .35).clip(0, .8))); s.on(m, '1c1018', (e < .035) * .8); s.on(m, 'fff0b0', ((e > .06) & (e < .085)) * .3)
    s.st([(1, 84), (22, 89), (54, 91), (86, 89), (106, 83)], lambda t: 3.2, ('40281c', '9c6c3c', 'e8c078', 'fff4c8'), ('fff0b0', 'fffbe0', 'fff0b0'), round_=.7, tex=lambda t, v, w: 1 - .4 * ((t * 15) % 1 > .84))
    # the mountain on it: facets of rock, then snow
    top = [(20, 56), (26, 46), (31, 38), (35, 29), (39, 23), (43, 13), (46, 9), (49, 3), (52, 6), (55, 5), (59, 14), (63, 19), (67, 27), (73, 33), (79, 42), (86, 53)]; tx, ty = np.array(top, float).T; rs = np.random.RandomState(4); h = np.interp(x[0], tx, ty) + np.interp(x[0], np.arange(0, 130, 1.5), rs.rand(87) - .5) * 2; k = (y > h) & (y < 51 + 2 * np.sin(x * .5)) & (x > 20) & (x < 86)
    ridge = 51 + 5 * np.sin(y * .33) + (y - 20) * .1; f = sum(np.sin(x * q + np.sin(y * .24 + p) * 2.3 + p) * w for q, p, w in ((.36, 0, .5), (.8, 2, .32), (1.7, 1, .2))); l = (.5 + .25 * np.where(x < ridge, 1, -1) + .28 * f - .004 * y).clip(0, 1); l = np.floor(l * 7) / 7 * .7 + l * .3
    I.a[k] = ramp('1c2048', '404880', '7480b8', 'b4c0e8', 'f0f4ff')(l)[k]; I.m[k] = 1; d = y - h; sn = k & (d < 13 + 4 * np.sin(x * .9) + 3 * np.sin(x * 2.1 + 1) - np.abs(x - 51) * .4); I.a[sn] = ramp('6c84cc', 'b8ccf8', 'ffffff')((l * 1.4).clip(0, 1))[sn]; I.a[k & (d < .5)] = C('ffffff')
    R = random.Random(6)
    for i in sorted(range(34), key=lambda i: (i * 7) % 34):                                      # firs up its sides
        X = R.uniform(22, 84); Y = max(np.interp(X, tx, ty) + 7, 47 + R.uniform(-5, 6)); hh = R.uniform(4.5, 8.5) * (.7 + (Y - 38) / 30); 64 < X < 84 and Y < 50 or [s.po([(X, Y - hh + j * hh * .24), (X + hh * (.17 + j * .08), Y - hh * .52 + j * hh * .26), (X - hh * (.17 + j * .08), Y - hh * .52 + j * hh * .26)], ('90d088', '2c7058', '103040'), False, ((X - 2, Y - hh), (X + 2, Y))) for j in (2, 1, 0)]
    T = lambda q: float(np.interp(q, [2, 6, 17, 32, 50, 66, 82, 95, 104], [84, 68, 53, 43.6, 39, 40, 45.6, 57, 74])); turf(s, 9, 98, lambda q: T(q) + 1 + (3 if 24 < q < 80 else 0), 13, ('103428', '30784c', '88cc58', 'f0ffa0'), 210, 4.2, 1, 6)
    crown(s, 12, 50, 6.4, PINE, 5, True, 9); crown(s, 98, 50, 6, PINE, 8, True, 11)
    s.mass([(106, 64), (107, 56), (113, 51.6), (121, 53), (126, 59), (127, 66), (123, 71), (115, 73), (109, 71)], SK, 8, n * 1.3 + .8 * s.near([(110, 66), (114, 68), (120, 68.4)], 1.4) + .8 * s.near([(108, 58), (111, 63), (110, 68)], 1.3), 'd8f0a0', fall=(58, 76, .25)); s.st([(127, 66.4), (120, 67.4), (112, 65.6)], lambda t: .55, ('101c18', '101c18'), round_=0); s.st([(124, 57.6), (125, 58.4)], .5, ('101c18', '101c18'), round_=0)
    s.orb(116, 60, 3.1, 2.5, 1, ('fcffc0', 'c8f040', '488818', '102c10'), lid=('1c3c30', '6ca060', 'e0f8a0'), glow='a0ff40', gk=.25, tilt=.05, hood=.42, brow=1.7)
    for i in range(9): s.st([(112 + i * 1.4, 69 + sin(i) * .6), (111 + i * 1.4, 76), (112 + i * 1.2 - 1, 84 - abs(i - 4) * 1.6)], lambda t: 1.2 * (1 - t) ** .7 + .06, ('ffffff', 'd0e8d0', '7ca890'), None, round_=.35)
    a, m = s.out()
    def t(p): V.hull(p, 66, 47, 24, 6, V.RUST, V.LIME, 7, 2); [p.r(70 + i * 5, 41, 2, 6, V.RUST[1]) for i in range(4)]; V.door(p, 77, 47, 5); p.win(73, 42, 2, 3); p.win(82, 42, 2, 3); V.hull(p, 70, 34, 16, 6, V.TEAL, V.LIME, 6, 3); V.port(p, 78, 24); p.win(75, 30, 2, 2); p.win(80, 30, 2, 2); V.shell(p, 78, 21, 11, 2.6, V.OCHRE, 0, 8)
    town(a, m, t); return a, m
# ------------------------------------------------------------------ the manta
def manta():
    s = F(); I = s.I; x, y = I.x, I.y; n = field(12, ((11, 1), (4, .5))); VI = ('0c0828', '2c1868', '5c38b0', 'a070e8', 'f0c8ff'); q = np.abs(x - 64)
    s.st([(66, 58), (76, 34), (92, 24), (106, 25), (112, 30)], lambda t: 1.8 - 1.2 * t, VI[1:], ('d0a0ff', 'ffffff')); lead = np.interp(q, [0, 12, 24, 36, 48, 58, 64], [49, 51.5, 53, 50, 41, 32, 33])
    right = [(64, 49), (76, 51.5), (88, 53), (100, 50), (112, 40), (121, 31), (127, 29), (128.5, 36), (125, 47), (119, 58), (112, 64), (108, 72), (99, 76), (94, 84), (84, 88), (78, 97), (64, 101)]; P = right + [(128 - a, b) for a, b in right[-2:0:-1]]
    rib = .9 * np.sin((q * .55 + (y - lead) * .16) * 2.1) * (q > 20) * ((y - lead) / 14).clip(0, 1); m = s.mass(P, VI, 17, n * 2.2 + rib + 1.5 * s.near([(4, 36), (20, 49), (40, 54), (64, 51), (88, 54), (108, 49), (124, 36)], 3.4), '70d8ff', fall=(44, 100, .34))
    ang = np.arctan2(y - 74, q); R_ = np.hypot(q * .72, y - 74)
    for r0 in (27, 34, 41): w = (1 - np.abs(R_ - r0 - 1.6 * np.sin(q * .3)) / .7).clip(0, 1) * (y - lead > 4) * (q > 18); s.on(m, '40e0ff', w * (np.sin(q * 1.9 + r0) > -.2) * .85)
    R = random.Random(7); S_ = ink.S
    for _ in range(150):                                                      # its lights
        t = R.random(); X = 3 + t * 122; Q = abs(X - 64); Y = float(np.interp(Q, [0, 12, 24, 36, 48, 58, 64], [49, 51.5, 53, 50, 41, 32, 33])) + R.uniform(2, 26)
        if Q > 15 and 0 < Y < 100 and m[int(Y * S_), int(X * S_)]: r = R.choice((.3, .4, .5, .75)); s.bl(X, Y, r, r, ('60f0ff', 'e0ffff', 'ffffff')); r > .4 and s.glow(X, Y, 2.4, '20b0ff', .55)
    for d in (-1, 1): X = lambda v: 64 + d * v; [s.st([(X(14 + i * 1.7), 82 + i * 1.8), (X(18 + i * 1.9), 79 + i * 1.6), (X(22 + i * 1.6), 80 + i * 1.4)], tap(.7, .3, .3), ('0c0424', '180c40'), ('9070e0', 'c0a0ff'), round_=0) for i in range(4)]
    s.mass([(45, 80), (47, 70), (53, 63), (64, 60.5), (75, 63), (81, 70), (83, 80), (77, 92), (64, 97), (51, 92)], VI, 13, n * 2 + 1.3 * s.near([(50, 71), (57, 66), (64, 65), (71, 66), (78, 71)], 2.4) + .9 * s.near([(56, 86), (64, 88), (72, 86)], 2), '80e0ff', fall=(66, 100, .22))
    for d in (-1, 1):                                                         # the lobes it steers with
        X = lambda v: 64 + d * v; s.st([(X(17), 70), (X(21), 80), (X(19), 90), (X(12), 95)], lambda t: 4.2 * math.sin(t * PI * .72 + .55) ** .8, VI, ('c0a0ff', 'ffffff'), round_=.75, tex=lambda t, v, w: 1 - .18 * (np.sin(v * 9) > .4))
        s.orb(X(11.5), 77, 3.5, 2.5, d, ('f0ffff', '60fff0', '1890b0', '082848'), lid=('180c48', '6c48c0', 'd8b0ff'), glow='30e0ff', gk=.5, tilt=.24, hood=.28, brow=1.5)
    s.st([(53, 88), (58, 90), (64, 90.6), (70, 90), (75, 88)], lambda t: .6, ('080418', '080418'), round_=0); [s.st([(64 + d * k, 67.5 + k * .3), (64 + d * k * 1.2, 72)], tap(.6), ('60f0ff', 'c0ffff'), None, round_=0) for d in (-1, 1) for k in (1.4, 4.2)]; s.bl(64, 65.4, .8, .8, ('60f0ff', 'ffffff')); s.glow(64, 66, 5, '30c0ff', .4)
    a, m = s.out(); T = [int(np.interp(abs(u - 64), [0, 12, 24, 36, 48, 58, 64], [49, 51.5, 53, 50, 41, 32, 33])) for u in range(128)]
    def t(p):
        for X, c in ((30, V.OCHRE), (96, V.ROSE), (62, V.TEAL)): Y = T[X] + 1; V.rib(p, X - 5, Y + 1, 13, 4, 1); V.rib(p, X + 6, Y + 1, 13, 4, -1); V.shell(p, X, Y, 20 if X == 62 else 16, 4.2, c, 7, 9)
        V.cabin(p, 45, T[45] + 2, 5, 8, V.SLATE, 0); V.cabin(p, 80, T[80] + 2, 5, 8, V.RUST, 1); V.shell(p, 113, 31, 0, 0, V.OCHRE, 0) if 0 else (p.r(110, 30, 4, 5, 'e0a850'), p.r(111, 31, 2, 3, 'fff4b0'), p.lights.append((112, 33)), p.lights.append((112, 33)))
    town(a, m, t, .26); return a, m
# ------------------------------------------------------------------ the crab
def crab():
    s = F(); I = s.I; x, y = I.x, I.y; n = field(15, ((10, 1), (3.4, .6), (1.3, .4))); RD = ('240618', '781828', 'd04028', 'ff9048', 'ffe8a8'); R = random.Random(5); q = np.abs(x - 64)
    for d in (-1, 1):
        X = lambda v: 64 + d * v
        for k in range(3): s.st([(X(32), 76), (X(45 + k * 6), 63 + k * 8), (X(49 + k * 6), 78 + k * 6), (X(46 + k * 7), 108)], lambda t: 4.4 - 3 * t, RD[:4], ('ff9060', 'ffd090'), round_=.8, tex=lambda t, v, w: 1 - .3 * ((t * 5) % 1 > .86)); [s.st([(X(41 + k * 6), 66 + k * 8), (X(43 + k * 6), 61 + k * 8)], lambda t: 1 * (1 - t) + .1, ('ffb060', 'fff0c0'))]
        s.st([(X(34), 68), (X(46), 66), (X(54), 56), (X(52), 44)], lambda t: 5.6 - .8 * t, RD, ('ffa868', 'ffe0a0'), round_=.8, tex=lambda t, v, w: 1 - .34 * (abs((t * 3) % 1 - .5) > .44))
        g = n * 1.6; back = [(X(a), b) for a, b in ((44, 48), (39, 38), (39, 25), (44, 13), (52, 4), (54, 6), (51, 15), (52, 26), (55, 36), (58, 46), (52, 51))]; s.mass(back, RD, 8, g + .8 * s.near([(X(42), 40), (X(43), 26), (X(49), 12)], 1.6), 'ff80a0', fall=(20, 60, .2))
        fr = [(X(a), b) for a, b in ((53, 47), (56, 36), (55, 26), (56.5, 14), (60, 7), (64, 15), (65.4, 27), (64, 38), (59, 47))]; s.mass(fr, RD, 6, g, 'ff80a0', fall=(20, 60, .2))
        for i in range(6): Y = 12 + i * 4.4; s.po([(X(51 + i * .25), Y), (X(54.4), Y + 1.4), (X(51.4 + i * .3), Y + 2.8)], ('fff8d8', 'e0a878'), False, ((X(51), Y), (X(54), Y + 3))); s.po([(X(56.4 - i * .1), Y + 2), (X(53.6), Y + 3.2), (X(56 - i * .1), Y + 4.4)], ('fff8d8', 'e0a878'), False, ((X(56), Y), (X(54), Y + 3)))
        for i in range(7): s.bl(X(41 + R.uniform(-1, 4)), R.uniform(14, 44), .8, .7, ('ff9048', 'ffe8b0', 'ffffff'))
    shell = [(18, 77), (22, 63), (34, 53), (48, 48), (64, 46.6), (80, 48), (94, 53), (106, 63), (110, 77), (102, 88), (86, 95), (64, 98), (42, 95), (26, 88)]; bump = n * 2.6
    for _ in range(80): u, v = R.uniform(24, 104), R.uniform(50, 92); r = R.uniform(.7, 2.1); dd = np.hypot(x - u, y - v); bump = bump + r * .9 * np.sqrt((1 - (dd / r) ** 2).clip(0, 1))
    m = s.mass(shell, RD, 22, bump + 1.7 * s.near([(30, 62), (46, 57), (64, 60), (82, 57), (98, 62)], 3) - 1.2 * s.near([(64, 48), (64, 62)], 2) - 1.3 * s.near([(40, 52), (44, 62), (38, 74)], 1.8) - 1.3 * s.near([(88, 52), (84, 62), (90, 74)], 1.8), 'ff70a0', fall=(54, 100, .32)); s.on(m, 'ffe0a0', (n > .2) * .2)
    for i in range(10): t = i / 9; u = 22 + t * 84; v = 64 - 15.6 * math.sin(t * PI) ** .8; k = (t - .5) * 2; (i in (0, 1, 8, 9)) and s.po([(u - 2.6, v + 2), (u + k * 5, v - 5), (u + 2.6, v + 2)], ('ffe8a8', 'ff8840', '902028'), False, ((u, v - 5), (u, v + 2)))
    for d in (-1, 1):                                                         # under the shell: jaws and eyes on stalks
        X = lambda v: 64 + d * v; s.po([(X(3), 66.4), (X(17), 63), (X(24), 67), (X(18), 75), (X(5), 76)], '1c0414', True); s.st([(X(9), 78), (X(11), 72), (X(12.6), 67)], lambda t: 2.6, RD[1:], round_=.8); s.orb(X(12.6), 68, 4.2, 3.9, d, ('ffffd0', 'ffe050', 'f07018', '581010'), lid=('501020', 'd05030', 'ffc070'), glow='ffb030', gk=.45, tilt=.22, hood=.2, brow=1.6, slit=.24)
        [s.st([(X(2.4 + i * 3.6), 80 + i * .3), (X(2.8 + i * 3.9), 86), (X(1.6 + i * 3.3), 92 - i * 1.2)], lambda t: 1.9 * (1 - t) ** .5 + .15, ('ffc078', 'd05030', '601020'), ('ffe8b0', 'ff9058'), round_=.5) for i in (3, 2, 1, 0)]; s.st([(X(4), 70), (X(9), 60), (X(21), 55)], lambda t: .6 * (1 - t) + .15, ('ff9048', 'ffe0a0'), round_=0)
    barnacles(s, 30, 76, 9, 5, 4, 3); barnacles(s, 98, 72, 9, 5, 5, 4); barnacles(s, 50, 54, 5, 4, 2, 6); barnacles(s, 47, 34, 0, 1, 1, 1)
    T = lambda u: float(np.interp(u, [18, 22, 34, 48, 64, 80, 94, 106], [77, 63, 53, 48, 46.6, 48, 53, 63])); turf(s, 34, 96, lambda u: T(u) + .4, 21, ('10383c', '1c7860', '68c870', 'e8ff98'), 120, 3.8, .9, 4)
    s.st([(69, 46), (67, 26), (67, 12)], (1.1, .6), ('381828', '8c5038', 'e0a868')); s.st([(56, 22), (78, 20)], .7, ('381828', 'a86840')); s.po([(57, 23), (77, 21), (80.6, 30), (77, 39), (67, 40.4), (57, 39.6), (60.4, 31)], ('fffbe8', 'e8d0b0', '9c7488'), True, ((58, 24), (80, 40))); [s.st([(58.6 + i * 6, 23), (62 + i * 6.2, 31), (58.6 + i * 6, 39)], .22, ('b89890', 'b89890'), round_=0) for i in (1, 2)]; s.po([(67, 11), (76, 13), (73, 14.6), (76, 17), (67, 16)], ('ff7060', 'b02048'), False, ((67, 12), (75, 17)))
    s.po([(50, 39), (56, 42), (78, 42), (86, 37.6), (82, 48), (76, 50.6), (58, 50.6), (53, 47)], ('e8a868', '985038', '401828'), True, ((60, 40), (66, 51))); [s.st([(53, 42.6 + i * 2.6), (68, 45 + i * 2.6), (84, 41.6 + i * 2.6)], .24, ('401828', '401828'), round_=0) for i in (0, 1)]
    a, m = s.out(); town(a, m, lambda p: (V.cabin(p, 40, int(T(40)) + 3, 5, 9, V.TEAL, 0), V.cabin(p, 90, int(T(90)) + 3, 5, 10, V.OCHRE, 1), [p.win(X, 46, 1, 1) for X in (60, 66, 72)], V.rib(p, 30, 58, 16, 6, 1), V.rib(p, 100, 60, 16, 6, -1))); return a, m
# ------------------------------------------------------------------ the Land
def land():
    s = F(); I = s.I; x, y = I.x, I.y; q = np.abs(x - 64); n = field(18, ((12, 1), (4.6, .7), (1.8, .5), (.8, .25))); ST = ('081420', '1c3c4c', '4c7c80', '98c4ac', 'f0ffd8'); R = random.Random(8); W_ = 9 * (n > .05)
    crack = np.abs(np.sin(x * .19 + 2.2 * np.sin(y * .13 + 1) + n * 3)) ; rock = n * 4.6 - 1.5 * (crack < .12)
    m = s.mass([(-8, 108), (-4, 84), (6, 64), (20, 48), (38, 38), (64, 33.6), (90, 38), (108, 48), (122, 64), (132, 84), (136, 108)], ST, 32, rock, 'a0fff0', fall=(44, 106, .34), tint=(('0c2c28', '1c6040', '60b058', 'd8ff98'), ((n > .08) * (.9 - (y - 40) / 60)).clip(0, .85)))
    for d in (-1, 1):                                                         # cheeks, brows, the eyes under them
        X = lambda v: 64 + d * v; s.mass([(X(20), 82), (X(32), 78), (X(47), 80), (X(54), 92), (X(48), 106), (X(24), 106)], ST, 12, n * 3.4, 'a0fff0', fall=(76, 108, .3)); s.po([(X(9), 74), (X(18), 65), (X(36), 62.4), (X(47), 67), (X(42), 78), (X(26), 81), (X(13), 79)], '040c14', True); s.orb(X(28), 71.6, 8.4, 5.4, d, ('ffffd8', 'ffe068', 'e08820', '482010'), socket='040c14', lid=('10283c', '386870', '90c0a8'), glow='ffb030', gk=.6, tilt=.2, hood=.26, brow=2, slit=.13)
        s.mass([(X(6), 70), (X(8), 60), (X(20), 57), (X(38), 53), (X(54), 58), (X(58), 66), (X(48), 64), (X(34), 62.6), (X(18), 68), (X(10), 74)], ST, 6, n * 3 + 1 * (np.sin(x * .9 + y * .3) > .4), 'c0fff0'); [s.st([(X(12 + i * 3.1), 58.6 - 3.6 * math.sin(i / 13 * PI) - i * .1), (X(12.6 + i * 3.2), 62.4 - 3 * math.sin(i / 13 * PI)), (X(14.6 + i * 3.2), 67.6 - 3 * math.sin(i / 13 * PI) - (i % 3))], lambda t: 1.5 * (1 - t) ** .6 + .08, ('d8ff98', '58a858', '14483c'), None, round_=.3) for i in range(14)]
    s.mass([(59, 60), (69, 60), (72, 74), (77, 84), (73, 90), (64, 91.6), (55, 90), (51, 84), (56, 74)], ST, 7, n * 2.6 + 1.2 * s.near([(64, 60), (64, 84)], 3.4), 'a0fff0', light=(-.62, -.5, .6)); [s.bl(64 + d * 6, 88, 2.2, 1.2, ('040c14', '0c1c24')) for d in (-1, 1)]
    for i in range(46):                                                       # the forest is its beard
        X = R.uniform(8, 120); Y = 100 + R.uniform(-3, 8) - 6 * (abs(X - 64) > 40); hh = R.uniform(6, 11); [s.po([(X, Y - hh + j * hh * .24), (X + hh * (.17 + j * .08), Y - hh * .52 + j * hh * .26), (X - hh * (.17 + j * .08), Y - hh * .52 + j * hh * .26)], ('80c890', '1c5c50', '08202c'), False, ((X - 2, Y - hh), (X + 2, Y))) for j in (2, 1, 0)]
    T = lambda u: float(np.interp(u, [-4, 6, 20, 38, 64, 90, 108, 122, 132], [84, 64, 48, 38, 33.6, 38, 48, 64, 84])); turf(s, 2, 126, lambda u: T(u) + .8, 31, ('0c3434', '2c7c54', '80d068', 'f0ffa8'), 330, 5.4, 1.1, 9)
    for d in (-1, 1):
        X = lambda v: 64 + d * v
        for P, w in (([(X(16), 45), (X(17.4), 53), (X(15), 60), (X(16.4), 76), (X(15), 108)], 1.7), ([(X(47), 50), (X(49.4), 62), (X(50.4), 80), (X(52), 108)], 1.9)): s.st(P, lambda t: w * (.55 + .7 * t), ('f8ffff', 'a8e8f0', '60b8d8'), ('ffffff', 'd0ffff'), round_=.3, tex=lambda t, v, ww: .84 + .22 * np.sin(v * 7 + np.sin(t * 24) * 2)); s.glow(P[0][0], P[0][1] + 3, 4, 'a0f0ff', .25)
    a, m = s.out(); top = [int(T(u)) + 2 for u in range(128)]
    def city(p):
        [V.rib(p, u, top[u], h, 9, k) for u, h, k in ((16, 24, 1), (110, 24, -1), (36, 30, 1), (94, 30, -1))]; V.shell(p, 51, top[51], 25, 4.8, V.TEAL, 9); V.shell(p, 81, top[81], 23, 4.8, V.OCHRE, 9); V.shell(p, 66, top[66], 32, 6.4, V.ROSE, 13)
        for u, w, h, c, k in ((26, 5, 8, V.RUST, 0), (103, 5, 8, V.SLATE, 2), (40, 6, 10, V.SLATE, 1), (92, 5, 9, V.RUST, 0), (58, 4, 7, V.OCHRE, 2), (74, 4, 7, V.TEAL, 0)): V.cabin(p, u, top[u], w, h, c, k)
    town(a, m, city, .28); return a, m
# ------------------------------------------------------------------ the title: one of them, close to, coming up beside the boat
def hero():
    s = F(); I = s.I; x, y = I.x, I.y; n = field(31, ((17, 1), (6, .55))); fine = field(32, ((3, 1), (1.2, .6))); BL = ('060820', '142458', '285090', '58a0c8', 'c8f4f0')
    tail6(s, BL)
    body = [(8, 112), (16, 94), (25, 78), (38, 64), (54, 55.5), (72, 51.5), (92, 51), (110, 54), (124, 60), (140, 72), (140, 112)]
    J = ([20, 34, 48, 62, 78, 94, 112, 128], [92, 83.5, 79.6, 79.4, 81.4, 82.6, 80.6, 76]); jaw = np.interp(x, *J); JP = [(a, b) for a, b in zip(*J)]; pl = y > jaw + 2.4
    g = np.where(pl, 1.7 * np.abs(np.sin((y - jaw - .12 * (x - 60)) * .92)) ** .55, 0); fold = 1.9 * s.near([(44, 64), (52, 60), (62, 60), (70, 64)], 3) + 1.4 * s.near([(72, 68), (74, 75), (70, 79)], 2.2) + 1.3 * s.near([(78, 62), (84, 70), (84, 78)], 2.6) + 1.1 * s.near([(92, 60), (99, 69), (98, 79)], 2.6) + .9 * s.near([(108, 60), (114, 69), (113, 78)], 2.4)
    m = s.mass(body, BL, 26, n * 4 + fine * .5 + g + fold - 2 * s.near(JP, 1.6), 'ff9870', fall=(52, 104, .3), light=(-.62, -.62, .48), tint=(('201c44', '605c88', 'c0a8b0', 'fff0d0'), pl * .85))
    s.on(m, '05061a', s.near(JP, 1.15)); s.on(m, 'a8e8f0', (n > .19) * .2 * ~pl)
    for i in range(46): t = i / 45; u = 25 + t * 101; v = float(np.interp(u, *J)); s.st([(u, v - .2), (u - .3, v + 3 + .8 * sin(i * 1.7))], lambda t: .62 * (1 - t) + .16, ('f8ecc0', 'c8a078', '705068'), None, round_=.2)      # baleen
    s.st([(p_[0], p_[1] - 1.5) for p_ in JP], lambda t: 1.35 * math.sin(t * PI) ** .4 + .1, BL[1:], ('80c8e8', 'd0ffff', '80c8e8'), light=(0, -1), round_=.7)
    for P in ([(88, 60), (98, 66), (108, 75)], [(92, 58.6), (102, 65), (113, 74)], [(97, 58), (107, 64), (118, 72.6)]): s.st(P, tap(.7, .3, .4), ('a0d0e0', 'f0ffff'), ('204878', '204878'), round_=.2)
    R = random.Random(9)
    for _ in range(120): u, v = R.uniform(24, 126), R.uniform(56, 82); m[int(v * 8), int(u * 8)] and s.bl(u, v, R.uniform(.2, .55), .3, ('78b8d8', 'd8f8ff'))
    s.orb(57, 69.6, 8.6, 6.3, -1, ('ffffd0', 'ffd850', 'f07010', '581020'), lid=('0c1840', '3468a0', 'a8e0f0'), tilt=.13, hood=.3, brow=3, gk=.6, slit=.13); s.st([(44, 61.4), (54, 57), (66, 59), (73, 64)], lambda t: 2 * math.sin(t * PI) ** .6 + .1, BL[1:], ('b0e8ff', 'e8ffff', '80c0e0'), light=(-.2, -1), round_=.7)
    for a_ in ((28, 80, 13, 5, 4, 2), (76, 60, 9, 5, 3, 3), (40, 88, 10, 7, 4, 4), (104, 71, 9, 5, 4, 5), (35, 71, 6, 3, 3, 8)): barnacles(s, *a_)
    top = lambda q: float(np.interp(q, *zip(*body[:10]))) - (1.6 if 30 < q < 140 else 0); turf(s, 41, 134, lambda q: top(q), 7, ('0c3438', '207850', '78d060', 'f0ffa0'), 300, 5, 1.1, 7)
    for X, c in ((45, ('541038', 'c03060', 'ff90a0', 'ffe0d0')), (50, ('5c280c', 'd07820', 'ffd060', 'fff8c0'))): [s.st([(X, top(X) + 3), (X + d * .6, top(X) - 2), (X + d, top(X) - 6 + abs(d) * .5)], lambda t: 1.1 - .4 * t, c) for d in (-4, 3.6, -2, 1.8, 0)]
    a, m = s.out(); g = [int(top(q)) + 1 for q in range(128)]
    def t(p):
        [V.rib(p, u, g[u] + 2, h, 7, d) for u, h, d in ((56, 22, 1), (76, 24, -1), (86, 25, 1), (107, 24, -1), (112, 20, 1), (125, 19, -1))]; V.shell(p, 81, g[81] + 1, 22, 5.2, V.ROSE, 9); V.shell(p, 109, g[109] + 1, 17, 4.2, V.TEAL, 7)
        V.hull(p, 57, g[64] + 2, 17, 8, V.RUST, V.BONE, 6, 1, 1); V.port(p, 65, g[64] - 8); p.win(61, g[64] - 2, 2, 2); V.door(p, 67, g[64] + 2, 5); V.hull(p, 87, g[95] - 7, 15, 7, V.TEAL, V.WOOD, 6, 2); V.port(p, 94, g[95] - 16); p.win(91, g[95] - 11, 2, 2); p.win(97, g[95] - 11, 2, 2); V.hull(p, 85, g[95] + 2, 19, 1, V.WOOD, V.BONE, 8, 3); [V.door(p, 88 + i * 6, g[95] + 2, 5) for i in range(3)]; V.hull(p, 113, g[120] + 2, 16, 7, V.OCHRE, V.BONE, 6, 4); V.port(p, 121, g[120] - 8); V.door(p, 117, g[120] + 2, 5)
    town(a, m, t, .34); return a, m
def ship():                                                                     # what comes up beside your boat by night: the drowned's own ship
    s = Form(128, 104, 3); WO = ('060a14', '14283a', '2c5460', '5c9c98', 'b0f0dc'); SA = ('0c1428', '24405c', '4c8090', '90d0c8', 'e0fff4'); GH = ('30ffb0', 'e8fff0')
    for x, h, lean in ((38, 6, -2), (70, -4, 1), (100, 12, 4)): s.st([(x, 78), (x + lean * .5, 40), (x + lean, h)], lambda t: 2.4 - 1.2 * t, WO); [s.st([(x + lean * q - w, y + 1), (x + lean * q, y - 1), (x + lean * q + w, y + 2)], .9, WO) for y, w, q in ((h + 12, 11, .8), (h + 34, 15, .4))]
    R = random.Random(8)
    for x, y, w, h in ((37, 18, 11, 17), (37, 40, 14, 20), (71, 8, 12, 18), (70, 30, 16, 23), (103, 24, 10, 15), (102, 46, 13, 17)):
        P = [(x - w, y), (x, y - 2), (x + w, y + 1), (x + w * 1.12, y + h * .5), (x + w * .95, y + h)] + [(x + w * (.95 - 1.9 * i / 8), y + h - (5 if i % 2 else 0) - R.random() * 4) for i in range(1, 8)] + [(x - w * .95, y + h * .9), (x - w * .8, y + h * .5)]
        s.mass(P, SA, 9, 1.4 * np.sin((s.I.x - x) * .5 + s.I.y * .16), '70ffd0', amb=.16); [s.bl(x + R.uniform(-.6, .6) * w, y + R.uniform(.3, .8) * h, R.uniform(1, 2.4), R.uniform(1.4, 3), ('08101c', '0c1828')) for _ in range(2)]; s.st([(x - w * .5, y + 1), (x - w * .55, y + h * .8)], .35, ('0c1428', '24405c'), round_=0)
    s.bl(70.6, 40, 5, 4.6, ('90b8b0', 'e8fff0', 'ffffff')); s.st([(68.4, 45), (72.8, 45)], 2, ('90b8b0', 'e8fff0')); [s.bl(u, 40.4, 1.5, 1.8, ('08101c', '08101c')) for u in (68.6, 72.6)]
    s.mass([(6, 62), (18, 70), (40, 75), (84, 75), (108, 68), (124, 56), (121, 74), (112, 92), (100, 104), (28, 104), (16, 88)], WO, 16, 2.2 * np.sin((s.I.y - .05 * (s.I.x - 64) ** 2 / 20) * 1.15) + field(12, ((9, 1), (3, .5))) * 1.5, '60ffd0', amb=.12)
    s.st([(6, 62), (18, 70), (40, 75.4), (84, 75.4), (108, 68), (124, 56)], 1.7, ('1c2c38', '5c8c80', 'c8ffe8')); s.st([(12, 78), (40, 85), (86, 85), (118, 74)], .8, ('1c2c38', '5c8c80')); [s.st([(x, y), (x, y + 6)], .6, ('1c2c38', '5c8c80')) for x, y in ((20, 65), (32, 68), (44, 69.4), (56, 70), (68, 70), (80, 69.6), (92, 67), (104, 63.4))]; s.st([(18, 65), (40, 69), (84, 69), (106, 62.6)], .7, ('1c2c38', '7cb0a0'))
    [(s.po([(x - 3, y - 2.6), (x + 3, y - 2.6), (x + 3, y + 2.8), (x - 3, y + 2.8)], '04080c', False), s.bl(x, y, 1.9, 1.8, GH), s.glow(x, y, 7, '20ff90', .55)) for x, y in ((28, 88), (44, 91), (60, 92), (76, 92), (92, 89))]
    s.st([(5, 63), (0, 54), (4, 46), (10, 50)], lambda t: 2.4 - 1.2 * t, WO[1:]); s.st([(2, 60), (-6, 52)], 1.2, WO)
    for x, y in ((116, 54), (12, 58), (71, -2)): s.glow(x, y, 13, '30ffa0', .7); s.bl(x, y, 2.2, 2.6, GH); s.st([(x - 2, y - 3), (x + 2, y - 3)], .7, WO); s.st([(x - 2, y + 3), (x + 2, y + 3)], .7, WO)
    for i in range(34): x = R.uniform(10, 118); y = 76 - abs(x - 64) * .12; s.st([(x, y), (x + R.uniform(-1.5, 1.5), y + 5), (x + R.uniform(-2, 2), y + R.uniform(7, 18))], lambda t: 1.1 * (1 - t) + .1, ('0c3c38', '208868', '70e0a0'), None, round_=.4)
    a, m = s.out(); return a, m
ALL = [whale, stag, tortoise, manta, crab, land, hero, ship]
if __name__ == '__main__':
    for i in [int(q) for q in sys.argv[1:]] or range(len(ALL)): a, m = ALL[i](); save(a, f'giant{i}', m.astype(float), dither=False)
