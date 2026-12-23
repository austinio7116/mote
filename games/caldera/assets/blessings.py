"""The 36 blessings, one painting each, 36 x 36, painted 8 times larger in lit strokes. python3 assets/blessings.py"""
import people as pe
from people import *
from realms import smoke as _s
Q = 36
SEA = ('0a2c4c', '04101e'); FIRE = ('4a1420', '12060e'); NIGHT = ('1c1c58', '060618'); GOLDS = ('4a3010', '140a08'); VIO = ('3a1a5c', '0c0620')
WATER = ('041838', '0c4488', '2090d8', '80dcff', 'f4ffff'); FL = ('5a0c08', 'd83010', 'ff8c24', 'ffe070', 'fffff0'); ICE = ('123a78', '3a90d8', '9ce0ff', 'ffffff'); PE = ('123c8c', '3a92e0', '9adcff', 'ffffff'); BR = BRASS
def cv(bg, gx=18, gy=17, gc=None, gk=.7, gr=15, seed=1, motes=9, mc=('90d8ff', 'ffffff')):
    c = Canvas(Q, Q); d = np.hypot(c.x - gx, c.y - gy) / 27; c.a[:] = ramp(bg[0], bg[1])(d); r = R_(seed)
    for _ in range(90): a, e = r.uniform(0, 6.3), r.uniform(4, 25); dab(c, gx + cos(a) * e, gy + sin(a) * e, a + PI / 2, r.uniform(4, 9), 1.2, tone((bg[1], bg[0]), 1.0 - e / 27 + r.uniform(-.2, .2)), 1, .3)
    if gc: c.glow(gx, gy, gr, gc, gk)
    for _ in range(motes): x, y = r.uniform(1, 35), r.uniform(1, 35); c.glow(x, y, 1.3, mc[0], .5); c.ball(x, y, .32, .32, ramp(*mc))
    return c
def pearl(c, x, y, r, K=PE, seed=1, glow='60c0ff', k=.7):
    if glow: c.glow(x, y, r * 2.3, glow, k)
    form(c, x, y, r, r, K, int(r * r * 7), seed, lambda u, v: math.atan2(v, u) + PI / 2, r * .7, r * .09 + .14, amb=.46); c.ball(x - r * .36, y - r * .4, r * .27, r * .22, ramp('ffffff', 'ffffff')); c.stroke([(x + (r - .5) * cos(t), y + (r - .5) * sin(t)) for t in np.linspace(.2, 1.5, 8)], .22 + r * .03, K[2], 0, k=.8)
def fire(c, x, y, h, w, seed, n=26, cols=FL, k=1., gl=.55):
    r = R_(seed); c.glow(x, y - h * .35, h * .9, cols[2], gl); Z = sorted(r.uniform(-1, 1, n), key=lambda u: -abs(u))
    for i, u in enumerate(Z): H_ = h * (1 - .62 * abs(u)) * r.uniform(.7, 1.1); b = r.uniform(-1.4, 1.4); X = x + u * w; c.stroke([(X, y), (X + b, y - H_ * .4), (X - b * .7, y - H_ * .75), (X + b * .5 - u, y - H_)], lambda t, q=w * r.uniform(.14, .3): q * (.7 + .5 * sin(t * PI)) * (1 - t) ** .7 + .05, ramp(*[tone(cols, z) for z in (min(1, .25 + (1 - abs(u)) * .7), min(1, .45 + (1 - abs(u)) * .5), .3)]), .15, k=k)
def water(c, y0, seed, cols=WATER, n=260, amp=1.1, k=1.):
    r = R_(seed); m = c.y > y0 + amp * np.sin(c.x * .5 + seed); c.a[m] = c.a[m] * (1 - k) + C(cols[1]) * k
    for _ in range(n): x = r.uniform(-3, 36); y = r.uniform(y0, 37); y > y0 + amp * sin(x * .5 + seed) + .2 and dab(c, x, y, .30 * cos(x * .5 + seed + y * .3), r.uniform(2, 5), .42, tone(cols, .66 - .52 * (y - y0) / (37 - y0) + .24 * sin(y * 1.9 + x * .5) + r.uniform(-.1, .1)), 0, k)
    c.stroke([(x, y0 + amp * sin(x * .5 + seed)) for x in np.linspace(-1, 37, 30)], .42, cols[-1], 0, k=.85 * k)
def lava(c, y0, seed): water(c, y0, seed, ('3a0808', 'c03010', 'ff8a20', 'ffd860', 'fffff0')); c.glow(18, y0, 22, 'ff6020', .4, 7)
def bolt(c, P, w=.9, col='a090ff'):
    for a, b in zip(P, P[1:]): c.glow((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, 4, col, .16)
    for a, b in zip(P, P[1:]): c.stroke([a, b], w * 1.5, col, 0, k=.6)
    for a, b in zip(P, P[1:]): c.stroke([a, b], w * .62, 'fffff0', 0)
def scallop(c, x, y, s, K, n=6, k=1.): [c.stroke([(x, y + s * .9), (x + i * s * .16, y - s * .05), (x + i * s * .235, y - s * .92 + abs(i) ** 1.7 * s * .036)], lambda t: s * (.03 + .115 * t), ramp(*([K[1], K[2], K[3]] if i % 2 else [K[0], K[1], K[2]])), .75, tex=lambda t, v, w: 1 - .20 * ((t * 7) % 1 < .2), k=k) for i in sorted(range(-n, n + 1), key=lambda q: -abs(q))]; c.stroke([(x - s * .34, y + s * .96), (x + s * .34, y + s * .96)], s * .13, ramp(K[2], K[1]), .8)
def arm(c, P, w, K, seed, suck=True):                                        # a tentacle
    c.stroke(P, lambda t: w * (1 - .8 * t), ramp(*K[1:4]), .9); p, a, d = along(P, 120); r = R_(seed)
    for _ in range(int(d[-1] * w * 2.4)): i = r.randint(0, 112); q = w * (1 - .8 * i / 119); v = r.uniform(-.9, .9); dab(c, p[i][0] - sin(a[i]) * v * q, p[i][1] + cos(a[i]) * v * q, a[i], 2., .34, tone(K, .5 - .42 * v * (1 if cos(a[i]) > 0 else -1) + r.uniform(-.14, .14)))
    if suck: [c.ball(p[i][0] - sin(a[i]) * w * .55 * (1 - .8 * i / 119), p[i][1] + cos(a[i]) * w * .55 * (1 - .8 * i / 119), w * .30 * (1 - .8 * i / 119) + .16, w * .26 * (1 - .8 * i / 119) + .14, ramp(K[2], K[4], 'ffffff')) for i in range(6, 112, 11)]
def b0(): c = cv(VIO, 18, 16, 'ff90d0', .4); K = ('4a1848', 'a84888', 'f0a0c8', 'fff0f4'); scallop(c, 18, 13, 13, K); c.ball(18, 25, 13, 6, ramp('4a1030', 'c04878', 'ff98b8')); r = R_(1); [dab(c, 18 + u * 12, 25 + v * 5, .2 * u, 3, .4, tone(('6a1840', 'd05888', 'ffb0cc', 'ffffff'), .5 - .4 * v + r.uniform(-.15, .15))) for u, v in r.uniform(-1, 1, (90, 2)) if u * u + v * v < .9]; pearl(c, 11, 22, 4, seed=2); pearl(c, 25, 22, 4, ('3a1c80', '8058e0', 'c8b0ff', 'ffffff'), 3, 'b080ff'); pearl(c, 18, 20, 5.4, seed=4); [c.stroke([(18 + i * 1.4, 35), (18 + i * 2.2, 31), (18 + i * 2.6, 28.4 + abs(i) * .1)], .9, ramp(K[1], K[3]), .7) for i in range(-5, 6)]; return c
def b1(): c = cv(FIRE, 18, 16, 'ff8030', .3); r = R_(2); [form(c, x, y, q, q * .8, ('100c10', '342a30', '685860', 'a89890'), int(q * q * 4), i, lambda u, v: .5, 2, .5) for i, (x, y, q) in enumerate(((4, 31, 6), (32, 31, 6), (12, 34, 5), (25, 34, 5)))]; [bolt(c, [(18, 28), (18 + sin(a) * 6, 30 - abs(cos(a)) * 1), (18 + sin(a) * 13, 33)], .5, 'ff7020') for a in (-1.3, -.7, .7, 1.3)]; form(c, 18, 17, 11.4, 11.4, ('08080c', '2c2a34', '64606c', 'b0acb8', 'ffffff'), 520, 5, None, 3.4, .55, amb=.36); [c.ball(18 + 9 * cos(a), 17 + 9 * sin(a), .9, .9, ramp('2c2a34', 'b0acb8', 'ffffff')) for a in np.linspace(.2, 6.5, 11)[:-1]]; c.ball(14, 12.4, 2.4, 1.7, ramp('ffffff', 'ffffff'), k=.85); [dab(c, 18 + cos(a) * 14, 26 + sin(a) * 5, a, r.uniform(3, 7), .4, C('ffd070')) for a in r.uniform(-3.1, 0, 14)]; return c
def b2():
    c = cv(NIGHT, 18, 18, '60b0ff', .7, 17)
    for i in range(6):
        a = i * PI / 3 + .26; c.stroke([(18, 18), (18 + cos(a) * 15, 18 + sin(a) * 15)], lambda t: 1.35 * (1 - t * .6), ramp('ffffff', 'a8e8ff', 'ffffff'), .7)
        for d, l in ((5, 3.4), (8.6, 4.4), (12, 2.8)): [c.stroke([(18 + cos(a) * d, 18 + sin(a) * d), (18 + cos(a) * d + cos(a + s * .95) * l, 18 + sin(a) * d + sin(a + s * .95) * l)], lambda t: .8 * (1 - t) + .16, ramp('d0f4ff', '60b8ff'), .6) for s in (-1, 1)]
    pearl(c, 18, 18, 4.4, ICE, 3); return c
def b3(): c = cv(SEA, 10, 9, 'c0d8ff', .4); pearl(c, 10, 9, 5.4, ('6a78b0', 'b8c4e8', 'f0f4ff', 'ffffff'), 3, 'a0c0ff'); lava(c, 26, 2); [c.stroke([(38, 21 + i * 1.5), (28, 17 + i * 1.6 + sin(i) * 1), (18, 20 + i * 1.3), (10, 25 + i * .7), (3, 26 + i * .5)], lambda t, q=.9: q * (1.2 - .5 * t), tone(WATER, .95 - i * .11), .5) for i in range(7)]; r = R_(5); [c.ball(x, y, .6, .6, ramp('b0ecff', 'ffffff')) for x, y in zip(r.uniform(6, 32, 24), r.uniform(15, 24, 24))]; return c
def b4():
    c = cv(SEA, 18, 14, '60c0ff', .4); lava(c, 30, 3); RO = ('4a2c10', 'a87434', 'f0c878', 'fff4c8'); f = lambda x: 27 - ((x - 18) / 15) ** 2 * 14
    for i in range(-6, 7): [c.stroke([(18 + i * 2.6 + s * q * 7 - s * 3, f(min(33, max(3, 18 + i * 2.6 + s * q * 7 - s * 3))) - (1 - 0) * 0 - (0)) for q in np.linspace(0, 1, 6)], .5, ramp(*RO[1:3]), .8) for s in (-1, 1)]
    for j in range(4): c.stroke([(x, f(x) - j * 3.4 * (1 - ((x - 18) / 16) ** 2 * .5)) for x in np.linspace(3, 33, 18)], .56, ramp(RO[1], RO[3], RO[1]), .8, tex=lambda t, v, w: 1 - .4 * ((t * 22 + v * .4) % 1 < .3))
    [c.stroke([(x, f(x)), (x, f(x) - 3.4), (x, f(x) - 6.8), (x, f(x) - 10)], .5, ramp(RO[2], RO[1]), .8) for x in np.linspace(5, 31, 10)]; pearl(c, 18, 15, 5.6, seed=5); [form(c, x, 12.6, 1.9, 1.9, BR, 50, 3) for x in (3, 33)]; return c
def b5():
    c = cv(('1c1448', '050412'), 18, 12, '5040c0', .3); fire(c, 8, 35, 17, 4.6, 1, gl=.2); fire(c, 28, 35, 17, 4.6, 2, cols=('0c1c60', '2860e0', '60c0ff', 'd0f8ff', 'ffffff'), gl=.2); L = [(8, 18), (11, 9), (14.6, 14), (18.4, 4), (21.6, 12), (24.4, 7.4), (28, 18)]
    for a, b in zip(L, L[1:]): c.stroke([a, b], 1.9, '7a40ff', 0, k=.75)
    for a, b in zip(L, L[1:]): c.stroke([a, b], 1.05, 'fff070', 0)
    for a, b in zip(L, L[1:]): c.stroke([a, b], .42, 'ffffff', 0)
    [c.stroke([a, b], .5, 'ffe890', 0) for a, b in (((14.6, 14), (13, 18)), ((18.4, 4), (21, 1)), ((21.6, 12), (20.6, 17)))]; return c
def b6():
    c = cv(SEA, 18, 14, '50b0d0', .35); kelp(c, 5, 38, 24, 2); kelp(c, 32, 38, 18, 4); IR = ('0c1018', '2c3440', '5c6878', 'a8b8c8', 'f0f8ff'); r = R_(6)
    c.stroke([(18, 9), (18, 31)], 2.1, ramp(*IR[1:4]), .9); c.stroke([(9, 12.6), (27, 12.6)], 1.6, ramp(IR[3], IR[2], IR[1]), .9); c.stroke([(5, 22), (8, 29), (18, 32.6), (28, 29), (31, 22)], 2., ramp(*IR[1:4], IR[1]), .9); [c.shape([(18 + s * 13, 17.6), (18 + s * 16.4, 25), (18 + s * 9.4, 24.4)], ramp(IR[4], IR[1]), grad=((18 + s * 13, 17), (18 + s * 13, 26))) for s in (-1, 1)]
    [dab(c, 18 + r.uniform(-1.6, 1.6), y, PI / 2, 3, .36, tone(IR, .6 + r.uniform(-.3, .3))) for y in r.uniform(9, 29, 50)]; c.stroke([(18 + 3.4 * cos(t), 5.6 + 3.4 * sin(t)) for t in np.linspace(0, 6.3, 24)], 1., ramp(*BR[1:4]), .8); [c.stroke([(20 + i * 3.4 + 2 * cos(t), 4 - i * .4 + 1.4 * sin(t)) for t in np.linspace(0, 6.3, 16)], .55, ramp(*BR[1:4]), .8) for i in range(5)]; [(c.ball(x, y, q, q * .8, ramp('6a4a40', 'c8a898', 'fff0e0'))) for x, y, q in ((16.6, 20, 1.1), (19, 23.4, .9), (17.2, 26, 1.2), (10, 29.4, 1.), (24, 30.6, 1.1))]; fungus(c, 26, 12, .9, .4, ('5a1c30', 'd05068', 'ffb0a8', 'ffffff')); return c
def b7(): c = cv(SEA, 18, 10, '60d0ff', .5); K = ('2a0c28', '7a2458', 'd05890', 'ffa0c0', 'ffe8f0'); [arm(c, P, w, K, i) for i, (P, w) in enumerate((([(2, 38), (3, 26), (9, 18), (7, 10), (12, 6)], 3.2), ([(34, 38), (33, 26), (27, 18), (29, 10), (24, 6)], 3.2), ([(11, 38), (12, 30), (17, 24), (14, 17)], 2.6), ([(26, 38), (24, 30), (19, 25), (22, 17)], 2.6)))]; pearl(c, 18, 10.4, 5, seed=7); return c
def b8(): c = cv(('0c4448', '04141c'), 18, 21, '50ffd0', .4); [c.stroke([(18 + q * cos(t), 17 + q * .8 * sin(t)) for t in np.linspace(PI * 1.06, PI * 1.94, 30)], .55, ramp('0c6a60', '90ffe0', '0c6a60'), 0, k=1 - q / 24) for q in (12, 15.4, 19)]; c.stroke([(18, 36), (17, 28), (18, 22)], lambda t: 3.6 - .8 * t, ramp('8ad8c0', 'e8fff0', '6ab8a8'), .8); fungus(c, 18, 21, 7.4, .8); pearl(c, 18, 7, 2.8, seed=3); return c
def b9(): c = cv(('4a2030', '12060e'), 18, 17, 'ffb080', .5); lava(c, 31, 4); scallop(c, 18, 18, 14.6, ('4a1c28', 'b85868', 'f8b0a8', 'fff4e4'), 7); pearl(c, 18, 27, 4.4, seed=2); c.stroke([(18 + 16.4 * cos(t), 18 + 15.6 * sin(t)) for t in np.linspace(PI * 1.05, PI * 1.95, 30)], .4, 'fff0d0', 0, k=.7); return c
def puffy(c, L, cols, seed, ly=-.7, lx=-.4):
    r = R_(seed); h = np.full(c.x.shape, -99.)
    for x, y, q in L:
        for i in range(int(q * 11)): a = r.uniform(0, 6.3); e = q * math.sqrt(r.rand()) * (i > 0); p = q * r.uniform(.22, .5); X, Y = x + cos(a) * e, y + sin(a) * e * .8; d = p * p - (c.x - X) ** 2 - (c.y - Y) ** 2; h = np.maximum(h, np.where(d > 0, np.sqrt(np.maximum(0, d)) + 1.6 * r.rand() + (1 - e / q) * 1.4, -99.))
    m = h > -50; g = blur(np.where(m, h, 0.), 2.4) * 8; gy, gx = np.gradient(g); q = np.sqrt(gx * gx + gy * gy + 1); l = (.42 + .5 * (-gx * -lx * -1 + gy * -ly * -1 * -1) / q * 0 + .48 * ((gx * -lx) + (gy * -ly)) / q * -1 * -1 + .12 / q).clip(0, 1); a = blur(m.astype(float), 1.8)[..., None]; c.a = c.a * (1 - a) + ramp(*cols)(l) * a
def b10(): c = cv(SEA, 18, 14, 'c0f0ff', .4); water(c, 29, 5); puffy(c, [(18, 25, 4), (15, 19, 5), (22, 17, 5), (18, 11, 7), (10, 9, 5), (27, 8, 5)], ('3a5a78', '80a8c0', 'd0e8f0', 'ffffff'), 3); pearl(c, 18, 10, 3.8, seed=2); return c
def b11():
    c = cv(VIO, 18, 14, 'ff70b0', .4); K = ('4a0818', 'c01c34', 'ff6060', 'ffc0b0'); P = [(9.6, 4), (8.6, 14), (11, 24), (18, 29), (25, 24), (27.4, 14), (26.4, 4)]; c.stroke(P, 4.4, ramp(*K[1:3], K[1]), .9); p, a, d = along(P, 120); r = R_(3); [dab(c, p[i][0] - sin(a[i]) * v * 4, p[i][1] + cos(a[i]) * v * 4, a[i], 3.4, .45, tone(K, .5 + .4 * v * cos(a[i]) * -1 - .3 * sin(a[i]) * v * -1 + r.uniform(-.12, .12))) for i, v in zip(r.randint(0, 116, 260), r.uniform(-1, 1, 260))]
    [c.stroke([(x - 4.6 * s * 0 - 4.4, 5), (x + 4.4, 5)], 2.6, ramp('a0a8b8', 'ffffff', '8088a0'), .8) for s, x in ((-1, 9.6), (1, 26.4))]; [c.stroke([(9.6 + i * .6, 1.6 - 0 * i), (18, -1.4 - i * 2 + 3 + 4 + i * 1.2), (26.4 - i * .6, 1.6)], .35, 'ffb0e0', 0, k=.8) for i in range(3)]; pearl(c, 18, 13, 4, seed=3); return c
def b12():
    c = cv(('0c2c48', '02060e'), 18, 20, '40c0ff', .5); K = ('04080e', '142434', '34566a', '7ab0b8', 'd8f8f0'); r = R_(9); form(c, 18, 19, 17, 16, K, 620, 4, None, 3.6, .7, amb=.34); c.ball(18, 22, 12.4, 10.6, ramp('02040a', '0a1c30'))
    for _ in range(200): a = r.uniform(0, 6.3); e = r.uniform(.6, 9.4); dab(c, 18 + cos(a) * e * 1.14, 22 + sin(a) * e, a + PI / 2 + .3, 2.6, .5, tone(('0a3a80', '2090e8', '90f0ff', 'ffffff'), 1.05 - e / 10 + r.uniform(-.15, .15)), .6)
    [c.shape([(18 + 12.4 * cos(a) - 1.5 * sin(a) * s, 22 + 10.6 * sin(a) + 1.5 * cos(a) * s) for s in (-1, 1)] + [(18 + 7.8 * cos(a), 22 + 6.4 * sin(a))], ramp('fffff0', '90a8a0'), grad=((18 + 12 * cos(a), 22 + 10 * sin(a)), (18 + 8 * cos(a), 22 + 6.4 * sin(a)))) for a in np.linspace(0, 6.28, 16)[:-1] + .1]
    [eye(c, 18 + s * 8.4, 7.4, 2.9, ('5a3a04', 'f0b020', 'fff8b0'), (-.1 * s, .3), .2, 'fffff0', K[2]) for s in (-1, 1)]; c.stroke([(18, 4), (20, 0), (26, 1.6)], .5, ramp(K[3], K[2]), .4); c.glow(26.4, 2.4, 5, 'fff080', .9); c.ball(26.4, 2.6, 1.4, 1.4, ramp('ffe060', 'ffffff')); return c
def b13():
    c = cv(SEA, 18, 15, '60e0ff', .5); fire(c, 18, 21, 17, 5, 4, cols=('0c1c60', '2860e0', '60c0ff', 'd0f8ff', 'ffffff')); SK = ('4a2418', '9a5c3c', 'd89868', 'ffd8a8', 'fff4dc')
    for s in (-1, 1): form(c, 18 + s * 7.6, 28.6, 6.6, 5.6, SK, 240, 5 + s, lambda u, v: .5 * s, 2.6, .5, rot=-s * .35, amb=.5); [c.stroke([(18 + s * (9 - i * .6), 27 - i * .6), (18 + s * (12.4 - i * 1.2), 21.6 - i * 1.4), (18 + s * (10.4 - i * 1.7), 17.8 - i * .7 + (i == 0) * 2)], lambda t: 1.45 - .5 * t, ramp(SK[1], SK[2], SK[3]), .85) for i in range(4)]; c.stroke([(18 + s * 8.6, 37), (18 + s * 9.4, 31)], 4., ramp('1c3a78', '4a88d8'), .8); c.stroke([(18 + s * 4.8, 33), (18 + s * 13, 34)], .9, ramp(*BR[2:]), .6)
    return c
def b14():
    c = cv(GOLDS, 18, 18, 'ffc050', .5)
    for i, (x, y, a) in enumerate(((3, 31, -.8), (10.4, 24.4, -.7), (18, 18, -.75), (25.6, 11.4, -.7), (33, 5, -.8))):
        L_, w = (5.6, 3.1) if i % 2 == 0 else (5.6, 1.1); c.stroke([(x + L_ * cos(t) * cos(a) - w * sin(t) * sin(a), y + L_ * cos(t) * sin(a) + w * sin(t) * cos(a)) for t in np.linspace(0, 6.3, 30)], 1.6, ramp('fff4b0', 'd89030', '5a2c0c', 'e8a840', 'fff4b0'), .85); r = R_(i); [dab(c, x + L_ * cos(t) * cos(a) - w * sin(t) * sin(a), y + L_ * cos(t) * sin(a) + w * sin(t) * cos(a), math.atan2(-L_ * sin(t) * sin(a) + w * cos(t) * cos(a), -L_ * sin(t) * cos(a) - w * cos(t) * sin(a)), 1.6, .3, tone(BR, r.uniform(.3, 1))) for t in r.uniform(0, 6.3, 22)]
    [(c.glow(x, y, 3, 'fff0a0', .8), [dab(c, x, y, z, 2.6, .28, C('ffffff')) for z in np.arange(4) * PI / 2]) for x, y in ((14, 18), (28, 6), (6, 27))]; return c
def b15():
    c = cv(('5a1030', '10040c'), 18, 17, 'ff4070', .7); K = ('4a0418', 'b01038', 'ff4060', 'ffa0a8', 'ffffff'); P = [(18, 33), (4, 18.4), (3.4, 9.6), (9.6, 3.6), (18, 9.4), (26.4, 3.6), (32.6, 9.6), (32, 18.4)]; m = c.mask(P, True); c.a[m] = C(K[1]); kp = c.a.copy(); r = R_(8)
    for _ in range(760): x, y = r.uniform(3, 33), r.uniform(3, 33); m[int(y * 8), int(x * 8)] and dab(c, x, y, math.atan2(y - 14, x - 18) + PI / 2, r.uniform(2, 4.4), .55, tone(K, .74 - .020 * ((x - 10) ** 2 + (y - 9) ** 2) ** .5 * 1.55 + r.uniform(-.11, .11)))
    c.a[~m] = kp[~m]; c.stroke([(7.4, 12), (8.6, 8.4), (11.6, 7)], 1.1, 'ffffff', 0, k=.9); [c.stroke([(6 + i, 22 + i * 1.6), (13, 19.6 + i * 1.9), (20, 22.4 + i * 1.6), (29 - i * 1.6, 19.4 + i * 1.8)], .55, C(WATER[4 - i % 2]), 0, k=.55) for i in range(4)]; pearl(c, 18, 17, 3.6, seed=2); return c
def b16():
    c = cv(SEA, 18, 18, '80d0ff', .35); r = R_(4); c.ball(18, 18, 15, 15, ramp('0c3a60', '2a80b0'), k=.5)
    for _ in range(330): a = r.uniform(0, 6.3); e = 15 * r.uniform(.74, 1) ; dab(c, 18 + cos(a) * e, 18 + sin(a) * e, a + PI / 2, r.uniform(2, 5), .42, tone(('60f0e0', '70a0ff', 'e080ff', 'ffb0d0', 'fff0a0'), .5 + .5 * sin(a * 2 + e * .5)), 1., .25 + .55 * ((e / 15 - .74) / .26) ** 2)
    c.stroke([(18 + 15 * cos(t), 18 + 15 * sin(t)) for t in np.linspace(0, 6.3, 50)], .4, 'e0ffff', 0, k=.7); c.stroke([(7.6, 14), (9.6, 9.6), (13.6, 7)], 1.3, 'ffffff', 0, k=.92); c.ball(26.6, 27.4, 1.6, 1.1, ramp('ffffff', 'ffffff'), k=.7); pearl(c, 18, 19, 5.6, seed=6); return c
def b17():
    c = cv(GOLDS, 18, 14, '60ffe0', .55); WD = ('1c0c06', '5a3014', '9a5c28', 'd89c54', 'ffdc98'); cloth(c := c, [(4, 34), (4, 21), (32, 21), (32, 34)], WD, 3, lambda x, y: (.58 - .012 * (x - 4) - .02 * (y - 21) + .16 * sin(y * 2.2), PI / 2), 300) if False else None
    P = [(4, 34), (3.4, 21), (32.6, 21), (32, 34)]; m = c.mask(P); c.a[m] = C(WD[1]); r = R_(2); [dab(c, x, y, r.uniform(-.05, .05), r.uniform(3, 7), .5, tone(WD, .66 - .030 * (y - 21) - .010 * x + .20 * (((y - 21) % 4.3) < .9) * -1 + r.uniform(-.12, .12))) for x, y in zip(r.uniform(3, 28, 330), r.uniform(21.4, 34, 330))]
    LD = [(3, 13), (5, 6), (11, 2), (25, 2), (31, 6), (33, 13)]; m = c.mask(LD + [(33, 16), (3, 16)]); c.a[m] = C(WD[0]); [dab(c, x, y, 0, r.uniform(3, 6), .5, tone(WD, .5 - .03 * (y - 2) + r.uniform(-.12, .12)), -.4) for x, y in zip(r.uniform(4, 28, 200), r.uniform(3, 9, 200)) if m[int(y * 8), int(x * 8)]]
    GM = ('0c4a50', '20a8a0', '80fff0', 'ffffff'); c.ball(18, 20, 14.4, 7, ramp('5a3a10', 'c08828')); [c.shape([(x, y - q * 1.3), (x + q, y), (x, y + q * 1.3), (x - q, y)], ramp(GM[3], GM[2], GM[1], GM[0]), grad=((x - q, y - q), (x + q, y + q))) for x, y, q in zip(r.uniform(6, 30, 60), 20 - 6.4 * np.sqrt(r.rand(60)) * 1., r.uniform(1., 2.3, 60)) if abs(x - 18) < 13 - abs(y - 20) * .7]; [c.ball(x, y, 1.1, 1., ramp(*BR[1:])) for x, y in zip(r.uniform(7, 29, 20), r.uniform(17, 21, 20))]
    [c.stroke([(x, 21), (x, 34)], 1.2, ramp(*BR[1:4]), .8) for x in (7, 29)]; c.stroke([(3.4, 21.4), (32.6, 21.4)], 1.1, ramp(BR[4], BR[2]), .8); form(c, 18, 25.4, 2.8, 3.2, BR, 70, 5); c.ball(18, 25, .8, 1.1, ramp('1c0c06', '1c0c06')); [(c.glow(x, y, 3, 'b0fff0', .9), [dab(c, x, y, z, 2.4, .26, C('ffffff')) for z in np.arange(4) * PI / 2]) for x, y in ((12, 13), (24, 11), (18, 8))]; return c
def great(c, seed, foam=True):                                                # the great wave
    r = R_(seed); 
    for i in range(70): t = i / 69; c.stroke([(-2, 37 - 0 * t), (2 + 5 * t, 24 - 12 * t + 8 * t), (12 + 3 * t, 8 + 9 * t), (23 + t * 1, 5 + 9 * t), (30 - 2 * t, 11 + 7 * t), (28 - 3 * t, 17 + 3 * t)], lambda q: 1.0 * (1 - q * .4), tone(WATER, .92 - .8 * t + .18 * sin(t * 31) + r.uniform(-.05, .05)), .4)
def b18():
    c = cv(NIGHT, 27, 8, 'fff0c0', .3); pearl(c, 28, 7, 4, ('8a80b0', 'd8d0e8', 'fff8f0', 'ffffff'), 3, 'e0d0ff', .4); great(c, 3); r = R_(6)
    for _ in range(120): t = r.rand(); X, Y = np.array([(6, 16), (13, 6.6), (23, 4.6), (30, 10.6), (28.4, 17)])[min(3, int(t * 4))] * (1 - (t * 4) % 1) + np.array([(6, 16), (13, 6.6), (23, 4.6), (30, 10.6), (28.4, 17)])[min(4, int(t * 4) + 1)] * ((t * 4) % 1); q = r.uniform(.5, 1.5); c.ball(X + r.normal(0, 1), Y + r.normal(0, .9) + .6, q, q, ramp('90d0f0', 'e8fcff', 'ffffff'))
    water(c, 30, 8); [c.ball(x, y, .4, .4, ramp('ffffff', 'ffffff')) for x, y in zip(r.uniform(16, 35, 24), r.uniform(12, 27, 24))]; return c
def b19():
    c = cv(SEA, 18, 18); r = R_(4)
    for _ in range(760): e = 21 * math.sqrt(r.rand()); a = r.uniform(0, 6.3); q = .5 + .5 * sin(a * 3 + 9 * math.log(e + 2)); dab(c, 18 + cos(a) * e, 18 + sin(a) * e * .86, a + PI / 2 + .42, r.uniform(2.6, 6) * (.4 + e / 24), .3 + e * .035, tone(WATER, .10 + .036 * e + .50 * q * (.4 + e / 30) + r.uniform(-.08, .08)), 1.2)
    c.ball(18, 18, 3.4, 2.8, ramp('01040c', '041228')); [c.ball(18 + cos(a) * e, 18 + sin(a) * e * .86, .5, .5, ramp('d0f8ff', 'ffffff')) for a, e in zip(r.uniform(0, 6.3, 40), r.uniform(6, 18, 40))]; fire(c, 28, 13, 7, 2.2, 3, 12); pearl(c, 9, 25, 3, seed=2); return c
def b20():
    c = cv(NIGHT, 18, 9, 'ffe0b0', .5); pearl(c, 18, 9, 6.4, ('8a7068', 'e8c8a8', 'fff4d8', 'ffffff'), 3, 'ffd8a0', .6); water(c, 18, 3, n=520, amp=.5); r = R_(8); [dab(c, 18 - q / 2 + r.uniform(-1.6, 1.6), y, 0, q, .42, C('fff0c8'), 0, .9) for y, q in zip(np.linspace(18.6, 35, 26), 4 + 8 * r.rand(26) + np.linspace(0, 4, 26))]; [c.stroke([(-1, y), (9, y - 1.2), (18, y + .6), (27, y - 1), (37, y)], .5, 'e0fcff', 0, k=.7) for y in (23, 29)]; return c
def b21():
    c = cv(SEA, 24, 11, 'ffe080', .5); r = R_(3)
    for q, z in ((10.4, 'c02838'), (8, 'fff4e8'), (5.6, 'c02838'), (3.2, 'fff4e8'), (1.4, 'ffd040')): c.ball(23.6, 12.4, q, q, ramp(z, z)); [dab(c, 23.6 + cos(a) * q * .84, 12.4 + sin(a) * q * .84, a + PI / 2, q * .5 + .6, .5, C(z) * (1.05 - .30 * cos(a - 3.9 + PI) + r.uniform(-.06, .06)) if 0 else C(z) * (.82 - .24 * cos(a - .8) + r.uniform(-.06, .06)), .3) for a in r.uniform(0, 6.3, int(q * 7))]
    c.stroke([(2, 34), (23.4, 12.6)], .95, ramp('6a3c18', 'c88848', 'f0c888'), .8); c.shape([(23.8, 12.2), (17.6, 15), (20.8, 18.2)], ramp('ffffff', '90b8d0', '4a7090'), grad=((19, 13), (23, 18))); [dab(c, 3 + i * 1.7 + s * .4, 33 - i * 1.7 + s * .4, PI * .75 + s * 1.15 + PI / 2 * 0, 5, .6, tone(('1a8a8a', '80fff0', 'ffffff'), .5 + .3 * s)) for i in range(4) for s in (-1, 1)]; c.glow(23.6, 12.4, 6, 'ffffff', .8); [dab(c, 23.6, 12.4, a, r.uniform(5, 10), .3, C('fff8d0')) for a in np.linspace(.3, 6.5, 9)]; return c
def b22():
    c = cv(('30406c', '060818'), 18, 16, '90b0ff', .22); r = R_(4); water(c, 31, 3, ('10183c', '2c3c70', '5c74a8', 'a8c0e8', 'e8f4ff'), 160, .4)
    def cube(x, y, q, sd):                                                    # a crystal of salt, half clear
        h = q * .56; T, L_, R2, M, Bl, Br, B = (x, y - q), (x - q, y - q + h), (x + q, y - q + h), (x, y - q + 2 * h), (x - q, y + h * .9), (x + q, y + h * .9), (x, y + 2 * h * .95); K = ('5c70a8', 'a0b4dc', 'dce8fa', 'ffffff')
        for P, t in (([T, R2, M, L_], .98), ([L_, M, B, Bl], .62), ([M, R2, Br, B], .20)): c.shape(P, tone(K, t)); m = c.mask(P); keep = c.a.copy(); [dab(c, x + r.uniform(-q, q), y + r.uniform(-q, q), .5 if t > .9 else PI / 2, r.uniform(2, 4.6), .5, tone(K, t + r.uniform(-.16, .12))) for _ in range(int(q * 11))]; c.a[~m] = keep[~m]
        [c.stroke([a, b], .32, 'ffffff', 0, k=.9) for a, b in ((L_, M), (M, R2), (M, B))]
    cube(8.6, 24.6, 6.2, 1); cube(27.6, 25.4, 5.6, 2); cube(18.4, 16.6, 9, 3); [(c.glow(x, y, 2.6, 'ffffff', .7), [dab(c, x, y, z, 2.6, .28, C('ffffff')) for z in np.arange(4) * PI / 2]) for x, y in ((18.4, 7), (4.6, 20), (31, 21))]; [c.ball(x, y, .5, .5, ramp('c0d8ff', 'ffffff')) for x, y in zip(r.uniform(3, 33, 22), r.uniform(2, 14, 22))]; return c
def b23():
    c = cv(NIGHT, 27, 9, '80e0ff', .4); A = -.72; ca, sa = cos(A), sin(A)
    for u0, u1, w in ((-14, -4, 5.6), (-4, 5, 4.5), (5, 13, 3.5)): form(c, 18 + ca * (u0 + u1) / 2, 19 + sa * (u0 + u1) / 2, (u1 - u0) / 2 + .8, w, BR, int((u1 - u0) * w * 5.4), int(w * 9), lambda u, v: 0, 3, .5, rot=A, amb=.48); c.stroke([(18 + ca * u1 - sa * w * v, 19 + sa * u1 + ca * w * v) for v in (-1, 0, 1)], .9, ramp('fff8c8', 'b87830', '5a2c10'), .8)
    X, Y = 18 + ca * -14.6, 19 + sa * -14.6; c.ball(X, Y, 3, 5.6, ramp('0c4a80', '50c8ff', 'f0ffff'), rot=A); [(c.glow(x, y, 2, 'a0f0ff', .7), c.ball(x, y, q, q, ramp('b0f0ff', 'ffffff'))) for x, y, q in ((29, 7.6, .9), (31.4, 5, .8), (33.4, 2.6, .6), (7, 5, .7), (11, 3, .9), (4, 11, .6))]; c.stroke([(7, 5), (11, 3), (4, 11), (7, 5)], .16, 'a0d8ff', 0, k=.6); return c
def b24():
    c = cv(SEA, 18, 17, '80e0c0', .45); r = R_(5); K = ('0a2c20', '1c6a48', '58b878', 'c8f8a0')
    for i in range(90): t = r.uniform(-1, 1); y = 21 + r.uniform(0, 9); c.stroke([(18 + t * 15, y - 5 * abs(t) - 2), (18 + t * 7, y + 2.6), (18 - t * 4, y + 3), (18 - t * 13, y - 3)], .55, tone(K, .8 - (y - 21) * .06 + r.uniform(-.2, .2)), .6)
    pearl(c, 18, 17.6, 7.4, seed=4); c.stroke([(13.4, 17), (15.2, 18.6), (17, 17)], .5, '1c4a90', 0); c.stroke([(19.4, 17), (21.2, 18.6), (23, 17)], .5, '1c4a90', 0); c.stroke([(17, 20.6), (18.2, 21.3), (19.4, 20.6)], .4, '1c4a90', 0); [c.stroke([(x, y), (x + q, y), (x, y + q), (x + q, y + q)], .4, 'e0f8ff', 0) for x, y, q in ((27, 9, 2), (30.4, 4, 2.8))]
    for i in range(34): t = r.uniform(-1, 1); y = 26 + r.uniform(0, 5); c.stroke([(18 + t * 14, y - 4), (18 + t * 5, y + 2), (18 - t * 9, y)], .55, tone(K, .75 - (y - 26) * .08 + r.uniform(-.2, .2)), .6)
    return c
def b25():
    c = cv(('241c54', '05040f'), 18, 22, '7050e0', .35); water(c, 29, 4, ('040c28', '14306c', '3c74c0', '9cd0ff', 'f0fcff'), 260, 1.4); L = [(20, 9), (13.4, 18), (19, 18.6), (12.4, 31)]; c.glow(13, 31, 8, 'c0a0ff', .6, 3)
    for P in (L, [(28, 9), (25.4, 15), (28.4, 15.6), (25, 23)], [(8, 9), (5.4, 15), (7.6, 15.4), (5, 21)]):
        big_ = P is L
        for w, col, k in ((2.3, '7a40ff', .7), (1.3, 'ffe860', 1), (.5, 'ffffff', 1)): [c.stroke([a, b], w * (1 if big_ else .5), col, 0, k=k) for a, b in zip(P, P[1:])]
    puffy(c, [(9, 6, 6), (18, 4, 8), (28, 6, 6), (14, 9, 4.6), (23, 9, 4.6)], ('0c0a24', '28265c', '5a5a9c', 'a8a8e0', 'f0f0ff'), 5); return c
def b26():
    c = cv(SEA, 18, 16, '60d0ff', .3); kelp(c, 4, 38, 22, 2); kelp(c, 32, 38, 26, 5); form(c, 18, 34, 13, 6, ('1c1210', '4a3222', '86603c', 'c09a68'), 200, 3, lambda u, v: 1.4, 3, .6); form(c, 18, 28.4, 11, 3.2, BR, 160, 4, lambda u, v: .1, 3, .5); form(c, 18, 16, 13, 13.4, BR, 560, 5, None, 3.6, .55); [c.ball(18 + 10.8 * cos(a), 17 + 10.8 * sin(a), .95, .95, ramp(*BR[1:])) for a in np.linspace(0, 6.28, 11)[:-1]]; c.stroke([(18 + 8.6 * cos(t), 17 + 8.6 * sin(t)) for t in np.linspace(-2.3, 4, 40)], 1.3, ramp('fff0b0', 'c88838', '4a2410', 'fff0b0'), .7); c.ball(18, 17, 7.6, 7.6, ramp('04101c', '0c3a5a', '3a9ac0'))
    GM = ('0c4a50', '20a8a0', '80fff0', 'ffffff'); [c.shape([(x, y - q * 1.4), (x + q, y), (x, y + q * 1.4), (x - q, y)], ramp(GM[3], GM[2], GM[1], GM[0]), grad=((x - q, y - q), (x + q, y + q))) for x, y, q in ((15.6, 18, 2.4), (20.6, 17, 2.8), (18, 21, 2.))]; c.glow(18, 18, 6, '80fff0', .5); c.stroke([(12.4, 14), (13.8, 11.8), (16.4, 10.6)], .6, 'ffffff', 0, k=.8); return c
def b27():
    c = cv(GOLDS, 18, 15, 'ffc860', .4); c.stroke([(18, 5), (18, 31)], 1.2, ramp(*BR[1:4]), .9); form(c, 18, 32.4, 7.4, 2.4, BR, 110, 3, lambda u, v: 0); form(c, 18, 4.6, 2.2, 2.2, BR, 50, 4); c.stroke([(4, 12.6), (18, 8.4), (32, 7)], 1.1, ramp(BR[2], BR[4], BR[2]), .9)
    for x, y in ((5, 22.6), (31, 16.6)): X0, Y0 = (4, 12.6) if x < 18 else (32, 7); [c.stroke([(X0, Y0), (x + s * 4.6, y)], .28, BR[3], 0) for s in (-1, 1)]; m = (((c.x - x) / 5.6) ** 2 + ((c.y - y) / 4) ** 2 < 1) & (c.y > y); c.a[m] = ramp(*BR)((.75 - .11 * (c.x - x + 3) - .07 * (c.y - y)).clip(0, 1))[m]; c.stroke([(x - 5.6, y), (x + 5.6, y)], .6, ramp(BR[4], BR[2]), .5)
    [c.shape([(x, y - q * 1.4), (x + q, y), (x, y + q * 1.4), (x - q, y)], ramp('ffffff', '80fff0', '20a8a0', '0c4a50'), grad=((x - q, y - q), (x + q, y + q))) for x, y, q in ((3.4, 20.4, 1.9), (7, 20.6, 1.7), (5.2, 18.4, 2.))]; pearl(c, 31, 13.6, 3, seed=2); return c
def b28():
    c = cv(GOLDS, 18, 18, 'ffb060', .5); K = ('4a2010', 'b06030', 'f0b070', 'fff0d0', 'ffffff')
    for i in range(330, -1, -1): t = i / 330; a = t * 4.4 * PI + 2.6; e = 1.4 * math.exp(t * 2.25); w = e * .46 + .3; X, Y = 18.6 + cos(a) * e, 18.4 + sin(a) * e * .94; c.ball(X, Y, w, w, ramp(*[tone(K, z + .16 * sin(t * 88)) for z in (.12, .42, .72, .95)]))
    c.ball(18.6, 18.4, 1.5, 1.5, ramp(K[1], K[3])); [(c.glow(x, y, 3, 'fff0b0', .9), [dab(c, x, y, z, 2.8, .28, C('ffffff')) for z in np.arange(4) * PI / 2]) for x, y in ((9, 8), (29, 13), (12, 28))]; return c
def b29():
    c = cv(FIRE, 18, 14, 'ffa030', .8, 18); r = R_(7)
    for s in (-1, 1):
        for i in range(26): t = i / 25; a = -PI / 2 + s * (.36 + 1.55 * t); L_ = 19 - 8 * t ** 1.4; X, Y = 18 + s * (1.6 + 3 * (1 - t)), 15 + 3 * t; c.stroke([(X, Y), (X + cos(a) * L_ * .5, Y + sin(a) * L_ * .5 - 1), (X + cos(a + s * .22) * L_, Y + sin(a + s * .22) * L_)], lambda q: 1.25 * (1 - q) ** .6 + .1, ramp(*[tone(FL, min(1, z + r.uniform(-.1, .1))) for z in (.98, .72, .48, .26)]), .4)
    for i in range(-5, 6): c.stroke([(18, 20), (18 + i * 1.4, 27), (18 + i * 2.6 + sin(i) * 1, 36)], lambda q: 1.1 * (1 - q) + .16, ramp('fff0a0', 'ff9030', 'c02810'), .3)
    form(c, 18, 17.6, 3.8, 5.8, FL[1:], 150, 3, lambda u, v: PI / 2, 2, .5, amb=.6); form(c, 18, 9.6, 2.9, 2.9, FL[1:], 70, 4, None, 1.4, .4, amb=.64); c.shape([(20, 8.8), (24, 10.6), (20, 11.4)], ramp('fff8c0', 'c87010'), grad=((20, 9), (22, 12))); c.ball(19, 9, .6, .6, ramp('200804', '200804')); [c.stroke([(17, 7.4), (15.6 - i, 4 - i * .4)], lambda q: .6 * (1 - q) + .1, 'fff0a0', 0) for i in range(3)]; [c.ball(x, y, .5, .5, ramp('ffb040', 'fffbd0')) for x, y in zip(r.uniform(1, 35, 26), r.uniform(1, 35, 26))]; return c
def b30():
    c = cv(SEA, 18, 18, 'ff80a0', .35); r = R_(5)
    def br(x, y, a, l, w, d, K): X, Y = x + cos(a) * l, y + sin(a) * l; c.stroke([(x, y), ((x + X) / 2 + r.uniform(-.8, .8), (y + Y) / 2), (X, Y)], lambda t: w * (1 - .3 * t), ramp(K[0], K[1], K[2]), .85); (c.ball(X, Y, w * .95, w * .9, ramp(K[1], K[2], K[3])) if d == 0 else [br(X, Y, a + s * r.uniform(.3, .62), l * r.uniform(.62, .84), w * .72, d - 1, K) for s in (-1, 1)])
    br(27, 37, -1.35, 9, 1.7, 3, ('3a1460', '8a40c0', 'd898ff', 'fff0ff')); br(9, 37, -1.7, 8, 1.6, 3, ('5a3008', 'd88020', 'ffd070', 'fffbe0')); br(18, 37, -PI / 2, 11, 2.3, 4, ('5a0820', 'd02848', 'ff8890', 'fff0e8')); heart(c, 18, 9, 4.4); c.glow(18, 9, 7, 'ff80a0', .5); return c
def b31(): c = cv(NIGHT, 18, 18, '70d0ff', .5); lava(c, 30, 6); [gem(c, 18 + cos(a) * 8.4, 18 + sin(a) * 8.4, 0.01 + 8, 2.4, ICE, i) if 0 else c.shape([(18 + cos(a) * q, 18 + sin(a) * q) for a, q in ((A - .2, 7.6), (A - .09, 12), (A, 15.6 + (i % 2) * 1.6), (A + .1, 12), (A + .2, 7.6))], ramp('ffffff', '90dcff', '2a78c8'), grad=((18 + cos(A) * 16 - 3, 18 + sin(A) * 16 - 3), (18 + cos(A) * 7 + 2, 18 + sin(A) * 7 + 2))) for i, A in enumerate(np.linspace(0, 6.28, 14)[:-1])]; [c.stroke([(18 + cos(A) * 8, 18 + sin(A) * 8), (18 + cos(A) * 15, 18 + sin(A) * 15)], .25, 'ffffff', 0) for A in np.linspace(0, 6.28, 14)[:-1]]; pearl(c, 18, 18, 8, ICE, 5); return c
def b32():
    c = cv(SEA, 18, 18, '4060c0', .3)
    for z, K, tr, gl in ((-.5, PE, ('123c8c', '3a92e0', 'c0f0ff'), '60c0ff'), (PI - .5, ('3a1c80', '8058e0', 'c8b0ff', 'ffffff'), ('3a1c80', '9068f0', 'ecd8ff'), 'b080ff')):
        for i in range(16): q = 10.4 + (i - 7.5) * .42; c.stroke([(18 + q * cos(z - t), 18 + q * .92 * sin(z - t)) for t in np.linspace(2.5 - abs(i - 7.5) * .12, .22, 16)], lambda t: .12 + .55 * t, tone(tr, .25 + .06 * (7.5 - abs(i - 7.5)) + .2 * sin(i * 2.1)), .2, k=.9)
        pearl(c, 18 + 10.4 * cos(z), 18 + 9.6 * sin(z), 6, K, 4, gl, .6)
    return c
def b33():
    c = cv(GOLDS, 18, 18, 'ffd070', .6); GL = ('3a5a70', '90c8d8', 'e8ffff'); c.stroke([(18, 18)] * 1 + [(18, 18.1)], .1, 'ffffff', 0) if False else None
    for s in (-1, 1): m = np.abs(c.x - 18) < 1.2 + 8.4 * np.clip(np.abs(c.y - 18) / 11.6, 0, 1) ** .62; m &= (c.y - 18) * s > 0; m &= np.abs(c.y - 18) < 12; c.a[m] = c.a[m] * .55 + C('70a8c0') * .30
    r = R_(6); SA = ('8a4a10', 'e09828', 'ffd860', 'fffbd0'); m1 = lambda x, y: abs(x - 18) < .6 + 8. * min(1, abs(y - 18) / 11.6) ** .62; [dab(c, x, y, r.uniform(-.3, .3), 1.6, .4, tone(SA, .75 - .05 * (x - 12) + r.uniform(-.2, .2))) for x, y in zip(r.uniform(9, 27, 1100), r.uniform(10, 30, 1100)) if m1(x, y) and ((y < 17.4 and y > 10.4 + .6 * sin(x)) or y > 21.6 + abs(x - 18) * .66)]; c.stroke([(18, 17), (18, 25)], .5, 'ffe890', 0)
    [c.stroke([(18 + s * (1.4 + 8.4 * abs(t) ** .62), 18 + t * 11.6) for t in np.linspace(-1, 1, 24)], .5, 'e8ffff', 0, k=.8) for s in (-1, 1)]; c.stroke([(11.4, 9), (12.4, 12.6), (15, 15.4)], .7, 'ffffff', 0, k=.8); [form(c, 18, y, 12, 2.3, BR, 170, int(y), lambda u, v: 0, 3, .5) for y in (4.6, 31.4)]; [c.stroke([(18 + s * 10.4, 5), (18 + s * 10.4, 31)], .9, ramp(*BR[1:4]), .9) for s in (-1, 1)]; return c
def b34():
    c = cv(SEA, 18, 8, '80d0ff', .35); K = ('0c1828', '2c4860', '6890a8', 'b8d8e0', 'ffffff'); r = R_(3); form(c, 18, 18, 14, 17, K, 560, 3, lambda u, v: PI / 2 + u * .5, 4, .65, amb=.44); c.shape([(18, -6), (22.6, 6), (13.6, 6)], ramp(K[3], K[1]), grad=((14, 0), (22, 6))); m = ((c.x - 18) / 12) ** 2 + ((c.y - 32) / 12.6) ** 2 < 1; c.a[m] = ramp('e8f4f4', '90a8b0')(((c.y - 20) / 14).clip(0, 1))[m]
    c.ball(18, 27.4, 9, 5.6, ramp('1c0408', '5a1018')); [c.shape([(18 + 9 * cos(a) - 1.2 * s_, 27.4 + 5.6 * sin(a)) for s_ in (-1, 1)] + [(18 + 9 * cos(a) * .84, 27.4 + 5.6 * sin(a) * .36)], ramp('ffffff', 'b0c8d0'), grad=((18, 22), (18, 33))) for a in np.linspace(.12, 6.16, 19)]
    [eye(c, 18 + s * 8.8, 15, 1.9, ('100810', '481820', 'ff5040'), (-.15 * s, .1), .28, 'fff0d0', K[1]) for s in (-1, 1)]; [c.ball(18 + s * 2.4, 19.6, .5, .4, ramp(K[0], K[0])) for s in (-1, 1)]; [c.stroke([(18 + s * (11 + i * .9), 21 + i * 1.6), (18 + s * (13 + i * .3), 24 + i * 1.5)], .4, K[0], 0, k=.8) for s in (-1, 1) for i in range(3)]; return c
def b35():
    c = cv(FIRE, 23, 11, 'fff0a0', .7, 13); K = ('2c0808', '7a1c14', 'd84c24', 'ff9450', 'ffe8b8'); r = R_(5); [dab(c, 24, 10.6, a, r.uniform(8, 17), .5, tone(FL, r.uniform(.55, 1))) for a in np.linspace(0, 6.28, 22)]; c.stroke([(-2, 38), (6, 31), (10, 25)], 3.4, ramp(K[1], K[2], K[3]), .9); form(c, 14, 20, 9, 7.8, K, 360, 3, None, 2.8, .55, rot=-.7, amb=.5)
    for P, w in (([(17, 13), (20, 6.6), (27, 5)], 3.2), ([(20, 19), (26, 17.4), (28.6, 12.6)], 2.7)): c.stroke(P, lambda t, w=w: w * (1 - t) ** .6 + .2, ramp(K[2], K[3], K[4]), .9)
    [c.ball(17.4 + i * 1.4, 14.6 - i * 1.7 + 2, .6, .6, ramp(K[3], 'ffffff')) for i in range(4)]; c.glow(24, 10.6, 6, 'ffffff', .9); return c
ALL_ = [globals()['b%d' % i] for i in range(36)]
def one_(i): a = ALL_[i]().a.clip(0, 255).reshape(Q, 8, Q, 8, 3).mean((1, 3)); a = a + (a - np.dstack([blur(a[..., j], 1.) for j in range(3)])) * .7; return np.dstack([a.clip(0, 255), np.full((Q, Q), 255.)])
def make():
    from concurrent.futures import ProcessPoolExecutor
    from pieces import sheet
    with ProcessPoolExecutor(12) as ex: return sheet([[a] for a in ex.map(one_, range(36))], 'cards', 255)
if __name__ == '__main__': make()
