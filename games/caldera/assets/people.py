"""The eight you may meet between rooms, 56 x 56 each, painted 8 times larger: every form is covered in short strokes lit by where they lie. python3 assets/people.py"""
import sys
import paint
from paint import *
paint.S = 8; S = 8
from realms import dab, tone, along, strands, leaves, fungus, bark, gem, R_
cos, sin = math.cos, math.sin
P_ = 56
def form(c, x, y, rx, ry, cols, n, seed, ang=None, l=3., w=.55, rot=0., amb=.44, k=1., clip=None, tex=None, base=True):
    """a rounded body: strokes laid along ang(u, v), bright towards the upper left"""
    r = R_(seed); 
    if base: c.ball(x, y, rx, ry, ramp(cols[0], cols[1]), rot=rot, k=k)
    Q = [];
    while len(Q) < n:
        u, v = r.uniform(-1, 1), r.uniform(-1, 1)
        if u * u + v * v < .96: Q.append((u, v))
    Q.sort(key=lambda q: q[0] * -.5 - q[1] * .7 if False else (q[0] ** 2 + q[1] ** 2) * -1)
    for u, v in Q:
        X, Y = x + (u * rx * cos(rot) - v * ry * sin(rot)), y + (u * rx * sin(rot) + v * ry * cos(rot))
        if clip and not clip(X, Y): continue
        z = math.sqrt(max(0, 1 - u * u - v * v)); lit = amb + (-.42 * u - .50 * v) * .85 + .16 * (z - .5) + r.uniform(-.10, .10) + (tex(u, v) if tex else 0); a = ang(u, v) if ang else math.atan2(v, u) + PI / 2; dab(c, X, Y, a + rot + r.uniform(-.12, .12), l * r.uniform(.6, 1.25), w * r.uniform(.7, 1.25), tone(cols, lit), r.uniform(-.25, .25), k)
def cloth(c, P, cols, seed, folds, n=240, k=1.):                              # a hanging garment inside the shape P, with folds running down it
    m = c.mask(P); c.a[m] = C(cols[0]); r = R_(seed); X = [p[0] for p in P]; Y = [p[1] for p in P]; keep = c.a.copy()
    for _ in range(n):
        x, y = r.uniform(min(X), max(X)), r.uniform(min(Y), max(Y)); i, j = int(min(P_ * S - 1, max(0, y * S))), int(min(P_ * S - 1, max(0, x * S)))
        if m[i, j]: f = folds(x, y); dab(c, x, y, PI / 2 + f[1], r.uniform(3, 7), r.uniform(.45, .9), tone(cols, f[0] + r.uniform(-.09, .09)), r.uniform(-.4, .4), k)
    c.a[~m] = keep[~m]
def hair(c, x, y, n, a0, a1, l, w, cols, seed, r0=0., curl=.4, rx=1., k=1.):   # locks standing out from a head
    r = R_(seed); A = np.linspace(a0, a1, n); r.shuffle(A)
    for a in A: L = l * r.uniform(.72, 1.15); q = curl * r.uniform(.4, 1.3) * (1 if cos(a) > 0 else -1); X, Y = x + cos(a) * r0 * rx, y + sin(a) * r0; z = tone(cols, .5 - .30 * cos(a) - .34 * sin(a) + r.uniform(-.2, .2)); c.stroke([(X, Y), (X + cos(a + q * .5) * L * .5, Y + sin(a + q * .5) * L * .5), (X + cos(a + q) * L, Y + sin(a + q) * L)], lambda t: w * (1 - t) ** .7 + .08, lambda t, z=z: z[None] * (1.1 - .35 * np.asarray(t))[..., None], .5, k=k)
def eye(c, x, y, r, iris=('102848', '2a78b8', '90e0ff'), look=(0, .1), lid=0., white='f4f8ff', lidc='804848'):
    c.ball(x, y, r * 1.18, r * 1.1, ramp('1a1020', '2a1a28')); c.ball(x, y, r, r * .95, ramp('90a0b8', white, 'ffffff')); X, Y = x + look[0] * r, y + look[1] * r; c.ball(X, Y, r * .62, r * .66, ramp(*iris)); c.ball(X, Y, r * .30, r * .36, ramp('04040c', '04040c')); c.ball(X - r * .24, Y - r * .28, r * .2, r * .2, ramp('ffffff', 'ffffff'))
    if lid: m = ((c.x - x) ** 2 + (c.y - y) ** 2 < (r * 1.12) ** 2) & (c.y < y - r + 2 * r * lid); c.a[m] = ramp(lidc, '2a1418')(((c.y - y + r) / (2 * r * lid + .01)).clip(0, 1))[m]
def sea(c, top, bot, seed, shafts=((14, 6), (34, 9)), sc='80f0ff', k=.35):
    c.sky((0, top), (1, bot)); r = R_(seed); n = c.up8(noise(P_, P_, seed, ((18, 1), (8, .6), (4, .3)))); c.a *= (.78 + .44 * n)[..., None]
    for x, w in shafts: m = c.mask([(x, -4), (x + w, -4), (x + w * 1.9 - 14, 60), (x - 22, 60)]); c.a += (blur(m.astype(float), 14) * np.interp(c.y, [0, 48], [k, 0]))[..., None] * C(sc)
def bubbles(c, L):
    for x, y, r in L: c.ball(x, y, r, r, ramp('1a5a78', '6ac8e0', 'd0ffff'), k=.55); c.stroke([(x + r * cos(t), y + r * sin(t)) for t in np.linspace(0, 6.3, 20)], .16 + r * .06, 'c8ffff', 0, k=.8); c.ball(x - r * .35, y - r * .4, r * .26, r * .26, ramp('ffffff', 'ffffff'))
def kelp(c, x, y, h, seed, cols=('0a2c24', '1c6a48', '58b868', 'c8f090'), k=1.):
    r = R_(seed); P = [(x + 2.4 * sin(t * 5 + seed), y - h * t) for t in np.linspace(0, 1, 12)]; c.stroke(P, .55, ramp(*cols[:3]), .5, k=k)
    for i, (X, Y) in enumerate(P[1:]): [dab(c, X, Y, -PI / 2 + s * r.uniform(.5, 1.0), r.uniform(3.4, 6.2) * (1 - i * .04), .8, tone(cols, .5 - .22 * s + r.uniform(-.15, .2)), s * .7, k) for s in (-1, 1)]
def sand(c, y0, seed, cols=('4a3420', '8a683c', 'd0a868', 'ffe8b0'), n=420):
    r = R_(seed); m = c.y > y0 + 1.4 * np.sin(c.x * .16 + seed) + .5 * np.sin(c.x * .5); c.a[m] = C(cols[1])
    for _ in range(n): x = r.uniform(-2, 58); y = r.uniform(y0, 57); y > y0 + 1.4 * sin(x * .16 + seed) + .4 and dab(c, x, y, .12 * sin(x * .3 + y), r.uniform(2, 5), .42, tone(cols, .62 - .5 * (y - y0) / (58 - y0) + .22 * sin(y * 2.2 + x * .22) + r.uniform(-.14, .14)))
BRASS = ('241008', '6a3a18', 'b87830', 'f0c060', 'fff8c8')
def diver():
    c = Canvas(P_, P_); c.up8 = lambda a: np.array(Image.fromarray(a.astype(np.float32)).resize((P_ * 8, P_ * 8), Image.BICUBIC), float); sea(c, '1c6a84', '061c30', 1); [kelp(c, x, 60, h, i) for i, (x, h) in enumerate(((4, 40), (9, 26), (51, 44), (47, 24)))]
    SU = ('1c1210', '4a3222', '86603c', 'c09a68', 'ecd8a8'); c.stroke([(40, 20), (50, 12), (47, -4)], 2.2, ramp('301c14', '8a5a34', 'd8a468'), .8, tex=lambda t, v, w: 1 - .45 * ((t * 16) % 1 < .35))
    cloth(c, [(7, 60), (9, 47), (17, 41), (39, 41), (47, 47), (49, 60)], SU, 2, lambda x, y: (.62 - .017 * (x - 10) + .20 * sin(x * 1.0 + .25 * y), .03 * (x - 28)), 420); form(c, 28, 41.5, 14.5, 4.6, BRASS, 240, 3, lambda u, v: .1 * u, 4, .5); [c.ball(28 + a, 43.4 - abs(a) * .1, 1.15, 1.15, ramp(*BRASS[1:])) for a in (-10.5, -5.2, 0, 5.2, 10.5)]
    form(c, 28, 24, 17, 17.6, BRASS, 760, 4, None, 4.6, .55, tex=lambda u, v: .16 * (abs(u * .8 + v - -.62) < .16)); [c.ball(28 + 14.4 * cos(a), 25 + 14.4 * sin(a), 1.1, 1.1, ramp(*BRASS[1:])) for a in np.linspace(0, 2 * PI, 13)[:-1]]
    c.stroke([(28 + 11.6 * cos(t), 25 + 11.6 * sin(t)) for t in np.linspace(-2.3, 4.0, 60)], 1.6, ramp('fff0b0', 'c88838', '4a2410', 'b87830', 'fff0b0'), .7); c.ball(28, 25, 10.4, 10.4, ramp('06101c', '0c2a3c', '1c5a6c')); keep = c.a.copy(); inn = (c.x - 28) ** 2 + (c.y - 25) ** 2 < 10.3 ** 2
    SK = ('4a241c', '94583c', 'd09468', 'f8cfa0', 'fff0d8'); form(c, 28, 24.6, 7.4, 8.6, SK, 300, 5, lambda u, v: PI / 2 + u * .7, 2.4, .5, amb=.5); [dab(c, 28 + s * 1.6, 19.4 + i * .95, s * .16 if s > 0 else PI - .16, 3.4, .26, C('8a5038')) for s in (-1, 1) for i in (0, 1)]
    [eye(c, 28 + s * 3.1, 24, 1.75, look=(-.1 * s + .1, .1), lid=.3, lidc='d09468') for s in (-1, 1)]; hair(c, 24.8, 21.4, 7, PI + .1, 2 * PI - .5, 2.2, .5, ('a8a8b0', 'e8e8f0', 'ffffff'), 6, 0, .2); hair(c, 31.2, 21.4, 7, PI + .5, 2 * PI - .1, 2.2, .5, ('a8a8b0', 'e8e8f0', 'ffffff'), 7, 0, .2)
    form(c, 28, 27.6, 1.7, 2., SK, 40, 8, None, 1.2, .4, amb=.62); hair(c, 28, 30, 74, .05, PI - .05, 6.6, .75, ('78808c', 'b8c0cc', 'eef2f8', 'ffffff'), 9, .6, .35, 5.6); hair(c, 28, 29.3, 26, -.3, PI + .3, 4.2, .7, ('98a0ac', 'e0e6ee', 'ffffff'), 10, .3, .5, 3)
    c.a[~inn] = keep[~inn]; c.a[inn] += (np.exp(-((c.x - 22) + (c.y - 17) * .8) ** 2 / 3.4) * 74)[inn][..., None]; c.stroke([(20.4, 21), (21.8, 18.4), (24.4, 16.6)], .5, 'ffffff', 0, k=.8)
    c.glow(43, 45, 9, 'ff6070', .6); c.ball(43, 45.6, 5, 6, ramp('10303c', '3a8090', 'c0f4ff'), k=.45); [heart(c, x, y, q) for x, y, q in ((41.6, 47.4, 1.9), (44.8, 46.4, 1.6), (43, 43.4, 1.5))]; c.stroke([(39, 40), (47, 40)], 1.1, ramp('8a5a2c', 'e8b870', '6a4020'), .7); c.stroke([(39.4, 43.6), (39, 47), (40.4, 50)], .4, 'e8ffff', 0, k=.8)
    form(c, 38, 50.6, 3.4, 2.7, SU[1:], 90, 12, lambda u, v: .4, 2.2, .5); [c.stroke([(37 + i * 1.6, 50.6 - i * .5), (41 + i * 1.3, 49 - i * .6)], .85, ramp(SU[3], SU[2]), .7) for i in range(3)]; bubbles(c, ((8, 14, 1.6), (11, 8, 1.1), (6, 5, .8), (49, 24, 1.1))); return c
def heart(c, x, y, r): m = c.mask([(x, y + r), (x - r * 1.05, y - r * .1), (x - r * .95, y - r * .8), (x - r * .45, y - r), (x, y - r * .5), (x + r * .45, y - r), (x + r * .95, y - r * .8), (x + r * 1.05, y - r * .1)], True); c.a[m] = ramp('a01030', 'ff4860', 'ffb0b8', 'ffffff')((1.05 - np.hypot(c.x - x + r * .4, c.y - y + r * .45) / (r * 1.4)).clip(0, 1))[m]
def witch():
    """a close portrait: a dark, calm face with burning gold eyes, a great drift of white hair, and salt crystals grown through it like a crown"""
    c = new(); r = R_(12); c.sky((0, '0c1238'), (.55, '3a1a5c'), (1, '150a2c')); n = c.up8(noise(P_, P_, 9, ((18, 1), (8, .6), (4, .3)))); c.a *= (.55 + .9 * n)[..., None]; c.glow(28, 24, 32, '8a50d8', .5)
    HR = ('3c3a74', '8088c0', 'c4d0ee', 'ffffff'); SK = ('240c1c', '5c2a30', '9c5840', 'd89468', 'ffd8a8')
    def lock(P, w, t): c.stroke(P, lambda q: w * sin(PI * (.18 + .80 * q)) ** .7 + .08, tone(HR, t), .5)
    for k in range(120):                                                      # the hair behind, lifted by the water
        s_ = -1 if k % 2 else 1; a = r.uniform(-1.45, .95); q = r.uniform(19, 31); x0, y0 = 28 + s_ * 9 * cos(a), 23 + 11 * sin(a); wv = r.uniform(-3, 3)
        lock([(x0, y0), (28 + s_ * q * .72 * cos(a - .15), 24 + q * .72 * sin(a - .15) + wv), (28 + s_ * q * cos(a + .10), 26 + q * sin(a + .10) - wv)], r.uniform(.7, 1.5), .22 + .20 * (s_ < 0) + .22 * sin(a * 9 + s_) + r.uniform(-.1, .12) - .10 * a)
    for t, l, w in ((-2.52, 13, 2.), (-.62, 13, 2.), (-2.20, 17, 2.4), (-.94, 17, 2.4), (-1.88, 20, 2.7), (-1.26, 20, 2.7), (-1.57, 23, 3.1)):      # the crown
        a, b = cos(t), sin(t); x0, y0 = 28 + a * 11, 22 + b * 12; tip = (x0 + a * l * .62, y0 + b * l * .62); m1 = (x0 + a * l * .34, y0 + b * l * .34); K = ('5a2c90', 'd070c0', 'ffc0e0', 'ffffff')
        for sg, z in ((-1, .92), (1, .40)): c.shape([(x0 - sg * -b * w * .4, y0 - sg * a * w * .4), (m1[0] - sg * -b * w * .62, m1[1] - sg * a * w * .62), tip, (x0, y0)], ramp(*[tone(K, z + .1), tone(K, z - .22)]), grad=(tip, (x0, y0)))
    RB = ('0c1c30', '14485c', '2c8c90', '90e0c8'); P = [(0, 57), (3, 50), (13, 45.6), (22, 43), (28, 47), (34, 43), (43, 45.6), (53, 50), (56, 57)]; c.shape([(22.6, 38), (33.4, 38), (35, 47), (28, 51), (21, 47)], ramp(SK[1], SK[0]), grad=((24, 40), (32, 48))); m = c.mask(P, True); c.a[m] = C(RB[0]); keep = c.a.copy()
    for _ in range(330): x, y = r.uniform(0, 56), r.uniform(43, 57); d = x - 28; dab(c, x, y, PI / 2 - d * .035, r.uniform(3, 6), r.uniform(.5, .9), tone(RB, .42 - .010 * d + .22 * sin(d * .7) + r.uniform(-.1, .1)))
    c.a[~m] = keep[~m]
    y = c.y; u = (c.x - 28) / 11.; au = np.abs(u); v = (y - 26.5) / 15.; jaw = np.interp(y, [11, 13, 16.5, 22, 28, 32, 36, 39, 41.4], [.10, .62, .90, 1., .97, .87, .66, .42, .10]); fm = (au < jaw) & (y > 11) & (y < 41.4); g = lambda a, b, p, q: np.exp(-(a / p) ** 2 - (b / q) ** 2); e = np.clip(au / np.maximum(jaw, .05), 0, 1)
    l = .60 - .24 * u - .10 * v - .34 * e ** 4 - .34 * g(au - .44, v + .10, .25, .11) + .24 * g(au - .56, v - .22, .20, .12) + .16 * g(u, v + .60, .45, .22) + .26 * g(u + .05, v - .06, .07, .26) + .22 * g(u + .03, v - .30, .09, .06) - .22 * g(u - .13, v - .10, .07, .24) - .30 * g(au - .10, v - .385, .09, .035) - .16 * g(u, v - .47, .08, .06) - .20 * g(au - .60, v - .52, .16, .20) + .18 * g(u, v - .86, .22, .08) - .16 * g(u, v - .74, .30, .035)
    c.a[fm] = ramp(*SK)(l.clip(0, 1))[fm]; keep = c.a.copy()
    for _ in range(230): x, Y = r.uniform(17, 39), r.uniform(12, 41); iy, ix = int(Y * 8), int(x * 8); fm[iy, ix] and dab(c, x, Y, PI / 2 + (x - 28) * -.05, r.uniform(1.4, 3), .45, tone(SK, l[iy, ix] + r.uniform(-.05, .05)), .1, .5)
    for s_ in (-1, 1):
        X = lambda q: 28 + s_ * q; c.glow(X(4.9), 24.8, 4.6, 'ffb030', .42)
        c.shape([(X(1.9), 26), (X(3.6), 23.5), (X(6.4), 22.7), (X(8.8), 23.2), (X(7.2), 26), (X(4.6), 27)], '1c0818', True); c.shape([(X(2.6), 25.7), (X(4.2), 24.1), (X(6.4), 23.7), (X(7.7), 24.1), (X(6.5), 25.8), (X(4.6), 26.4)], 'fff6cc', True); c.ball(X(5.1), 25, 1.25, 1.3, ramp('a83808', 'ffa820', 'ffe060')); c.ball(X(5.1), 25, .52, .8, '1c0818' and ramp('1c0818', '1c0818')); c.ball(X(5.1) - .5, 24.5, .36, .36, ramp('ffffff', 'ffffff'))
        c.stroke([(X(1.8), 21.7), (X(4.6), 19.6), (X(8.6), 20.2)], lambda t: .72 * (1 - t * .65), ramp('e0e6fa', 'a8b4dc'), .3); [c.ball(X(3.2 + i * 1.55), 28.6 + [0, .5, .2][i], .42, .42, ramp('d8e8ff', 'ffffff')) for i in range(3)]
        c.stroke([(X(10.3), 28), (X(10.9), 31.6)], .3, 'f0c060', 0); c.shape([(X(10.9), 31), (X(12.1), 33.4), (X(10.9), 36), (X(9.7), 33.4)], ramp('ffffff', 'ff90d0', '8038a0'), grad=((X(10), 31), (X(11.6), 36)))
    c.shape([(24.2, 35), (26.6, 34), (28, 34.5), (29.4, 34), (31.8, 35), (28, 35.6)], '7c1c40'); c.shape([(24.4, 35.1), (28, 35.5), (31.6, 35.1), (29.8, 36.8), (26.2, 36.8)], ramp('e85878', '9c2448'), grad=((26, 35), (30, 37))); c.stroke([(24, 35), (28, 35.5), (32, 34.8)], .2, '300818', 0)
    for k in range(64):                                                       # the hair in front, parted in the middle and swept past her cheeks
        s_ = -1 if k % 2 else 1; q = r.uniform(0, 1); f = r.uniform(-.7, .7); lock([(28 + s_ * .3, 10.6 + 1.6 * q), (28 + s_ * (7.4 + 2.6 * q), 13.6 - 1.4 * q + f), (28 + s_ * (11 + 3 * q), 24 + f), (28 + s_ * (12 + 5 * q), 36), (28 + s_ * (10 + 8 * q + 1.4 * f), r.uniform(44, 53))], r.uniform(.55, 1.05), .60 - .18 * s_ + .22 * sin(q * 19) + r.uniform(-.08, .08))
    gem_ = [(28, 11.6), (30.4, 14.4), (28, 18.4), (25.6, 14.4)]; c.glow(28, 15, 5, '70f0ff', .6); c.shape(gem_, ramp('e8ffff', '58d8f0', '1c60a8'), grad=((26, 12), (30, 18))); c.shape([(28, 11.6), (28, 18.4), (25.6, 14.4)], 'd8ffff', k=.5)
    [(c.glow(x, y, 2.2, 'ffd0f0', .5), c.ball(x, y, .45, .45, ramp('ffd8f4', 'ffffff'))) for x, y in zip(r.uniform(2, 54, 16), r.uniform(2, 50, 16)) if abs(x - 28) > 15]; return c
def new(): c = Canvas(P_, P_); c.up8 = lambda a: np.array(Image.fromarray(a.astype(np.float32)).resize((P_ * 8, P_ * 8), Image.BICUBIC), float); return c
def turtle():
    c = new(); sea(c, '2a8a7c', '052430', 3, ((8, 7), (30, 9), (44, 5)), 'c0ffd0', .42); [kelp(c, x, 60, h, i + 5) for i, (x, h) in enumerate(((52, 46), (47, 30), (3, 26)))]; sand(c, 48, 3)
    SH = ('10140c', '2c3818', '5a6c2c', '9cac50', 'e8f0a0'); SK = ('14281c', '34583a', '6c9458', 'b4d088', 'f0fcc8'); [form(c, x, y, a, b, SK, 110, 20 + i, lambda u, v: .3, 2.4, .6, amb=.36) for i, (x, y, a, b) in enumerate(((20, 49.5, 6, 3.6), (45, 49.5, 5.6, 3.4)))]
    form(c, 33, 36, 21, 15.5, SH, 700, 4, lambda u, v: math.atan2(v * .8 + .25, u) + PI / 2, 4.4, .75, amb=.42); c.stroke([(12.6, 40), (22, 46.6), (34, 48.6), (46, 46), (54, 39)], 2., ramp('3a4a20', 'b0b860', 'e8f0a0', '5a6c2c'), .8, tex=lambda t, v, w: 1 - .4 * ((t * 13) % 1 < .16))
    for i, (x, y, q) in enumerate(((20, 34, 5), (28, 27, 5.4), (38, 26, 5.4), (47, 33, 4.8), (25, 41, 4.8), (34, 36, 6), (43, 41, 4.8))):          # plates, ring within ring
        for j, z in enumerate((1, .74, .48, .24)): c.shape([(x + q * z * 1.08 * cos(a), y + q * z * .86 * sin(a)) for a in np.arange(6) * PI / 3 + .3], tone(SH, (.12, .42, .6, .8)[j] - .008 * (x - 20) - .010 * (y - 26)))
        r = R_(40 + i); [dab(c, x + cos(a) * q * d, y + sin(a) * q * d * .8, a + PI / 2, 1.8, .3, tone(SH, .62 - .3 * cos(a - .9) + r.uniform(-.16, .16))) for a, d in zip(r.uniform(0, 6.3, 34), r.uniform(.2, .88, 34))]
    MO = ('0f3a24', '237044', '5cb85c', 'c0f490'); [leaves(c, x, y, a, b, n, MO, i + 60, 1.7, .55) for i, (x, y, a, b, n) in enumerate(((31, 22.6, 8.4, 2.8, 170), (22, 27, 4.4, 2.6, 70), (44, 26, 5, 2.8, 90), (37, 30, 3, 1.6, 34)))]
    [(c.stroke([(x, 23), (x + b * .4, 23 - h * .5), (x + b, 23 - h)], lambda t: .7 * (1 - t) + .2, ramp('3a2618', '8a6238'), .7), leaves(c, x + b, 22 - h, q, q * .72, int(q * 30), ('0f4a30', '2c8a50', '8ae078', 'e8ffb0'), int(x), 1.5, .5)) for x, h, b, q in ((26, 9, -1.4, 4), (35, 12, 1.4, 4.8), (43, 7, 1.4, 3.2))]; fungus(c, 21.6, 25, 1.4); fungus(c, 40, 24, 1.2)
    c.stroke([(19, 41), (15, 42), (12, 41)], 5., ramp(*SK[1:4]), .8, tex=lambda t, v, w: 1 - .22 * ((t * 8 + v * .5) % 1 < .3)); form(c, 11, 37.4, 9, 8, SK, 460, 7, lambda u, v: PI * .5 + u, 2.1, .6, amb=.5, tex=lambda u, v: .10 * sin(u * 13) * sin(v * 13))
    for s, x in ((-1, 6.4), (1, 14.6)): c.stroke([(x - 2.7, 36.4), (x, 38.4), (x + 2.7, 36.4)], .75, ramp('10201a', '10201a'), 0); [c.stroke([(x - 2.6 + i * .3, 35.2 - i * 1.1), (x, 34 - i * 1.0), (x + 2.6 - i * .3, 35.2 - i * 1.1)], .32, ramp(SK[4], SK[1]), 0, k=.8) for i in (0, 1)]
    c.stroke([(5.4, 41.8), (10, 43.6), (15.4, 41.6)], .55, '14281c', 0); [c.ball(10 + s * 1., 40, .35, .35, ramp('14281c', '14281c')) for s in (-1, 1)]; [c.stroke([(8 + i * 2.2, 31.4), (9 + i * 2, 30.6), (10.4 + i * 2, 31.2)], .28, SK[1], 0, k=.8) for i in range(3)]; bubbles(c, ((16, 27, 1.4), (19.6, 20, 2.), (17, 12, 2.7), (22, 5, 1.6))); return c
def smithy():
    c = new(); sea(c, '1c5a78', '04101e', 4, ((22, 12),), '90e8ff', .12); ST = ('0a1018', '16242f', '2f4252', '5c7484', 'a8c4cc'); r = R_(4)
    for y in np.arange(4, 58, 5.2):                                           # drowned masonry
        for x in np.arange(-4 + (int(y / 5.2) % 2) * 4, 60, 8.4):
            if ((x + 4 - 28) / 15) ** 2 + (max(0, 34 - y) / 20) ** 2 < 1 and 1: continue
            b = r.uniform(.2, .5) - .003 * y; [dab(c, x + r.uniform(.4, 4), y + .5 + 4 * v, r.uniform(-.08, .08), r.uniform(2, 4.6), .55, tone(ST, b + .28 - .46 * v + r.uniform(-.12, .12))) for v in r.rand(20)]
    c.ball(28, 36, 14, 20, ramp('04080e', '081420', '0c2434')); c.glow(28, 40, 13, '30b0ff', .5)
    for i in range(13): a = PI - PI * i / 12; x, y = 28 + 15.4 * cos(a), 33 - 17.6 * sin(a); form(c, x, y, 2.6, 2.2, ST, 34, 30 + i, lambda u, v: .4, 1.8, .5, rot=-a + PI / 2, amb=.5)
    [form(c, 28 + s * 15.4, y, 2.7, 2.4, ST, 34, int(y + s), lambda u, v: 0, 1.8, .5, amb=.42 - .1 * s) for s in (-1, 1) for y in (38, 43, 48, 53)]
    AN = ('080c14', '2c3444', '68748c', 'b8c8dc', 'ffffff'); P = [(14.6, 41.4), (21, 39.6), (39, 39.6), (39, 43.8), (33.4, 45.6), (32, 50), (36, 54), (20, 54), (24, 50), (23, 45.6), (18.6, 44.4)]; m = c.mask(P); c.a[m] = C(AN[1]); kp = c.a.copy(); [dab(c, x, y, r.uniform(-.1, .1), r.uniform(2, 5), .5, tone(AN, .84 - .045 * (y - 39) - .012 * (x - 14) + r.uniform(-.13, .13))) for x, y in zip(r.uniform(14, 39, 700), r.uniform(39, 54, 700)) if m[int(y * 8), int(x * 8)]]; c.a[~m] = kp[~m]; dab(c, 20, 40, 0, 18, .45, C('ffffff'))
    c.stroke([(25, 39), (36, 27)], 1.15, ramp('4a2c18', 'b07c48', 'e8c088'), .8); c.stroke([(33, 25.6), (39.6, 31.6)], 2.7, ramp(*AN[::-1][:4]), .8); c.stroke([(33.6, 24.4), (40.4, 30.4)], .4, 'ffffff', 0)
    [(c.stroke([(x, 13), (x, 13 + h)], .45, ramp('6a4a30', 'c8a068'), .6), c.ball(x, 13 + h + q * .6, q, q * .8, ramp(*AN[1:]))) for x, h, q in ((20, 8, 1.7), (24, 5, 1.3), (32, 6, 1.4))]
    for x, y, q in ((9, 14, 3.4), (47, 22, 4.), (44, 8, 2.6)):               # jellyfish for lamps
        c.glow(x, y, q * 3.2, '60e0ff', .6); [c.stroke([(x + i * q * .3, y + q * .3), (x + i * q * .36 + sin(i + x) * 1.2, y + q * 1.6), (x + i * q * .2, y + q * 2.9)], lambda t: .3 * (1 - t) + .08, 'b0f4ff', 0, k=.75) for i in range(-2, 3)]; M = ((c.x - x) / q) ** 2 + ((c.y - y) / (q * .85)) ** 2 < 1; M &= c.y < y + q * .34; c.a[M] = ramp('ffffff', 'a0f8ff', '3aa0e0', '1a50a0')((np.hypot(c.x - x + q * .3, c.y - y + q * .4) / (q * 1.4)).clip(0, 1))[M]; [dab(c, x + i * q * .3, y - q * .7 + abs(i) * .25, PI / 2 + i * .22, q * .85, .2, C('e8ffff')) for i in range(-2, 3)]
    [kelp(c, x, 60, h, i + 9) for i, (x, h) in enumerate(((3, 34), (53, 28), (48, 16)))]; sand(c, 53, 7, ('1c2430', '3c4c58', '7c8c8c', 'c8d0c0'), 160); bubbles(c, ((30, 33, .9), (28, 27, 1.3), (31, 20, .8))); return c
def crabs():
    c = new(); sea(c, '1c7894', '062438', 5, ((10, 8), (36, 10)), 'a0fff0', .4); [kelp(c, x, 60, h, i + 3) for i, (x, h) in enumerate(((2, 34), (54, 38), (28, 24)))]; sand(c, 40, 5)
    for x, K, s, q in ((14, ('2c0808', '7a1c14', 'd84c24', 'ff9450', 'ffe0a8'), 1, 1), (42, ('081438', '183c80', '3c80d0', '88c8f8', 'e8fcff'), -1, 2)):
        [c.stroke([(x + z * 6, 38 + i * 2.2), (x + z * (11.6 + i * .3), 35.6 + i * 3), (x + z * (13 - i * .4), 42 + i * 2.6)], lambda t: 1.15 - .8 * t, ramp(K[2], K[3], K[1]), .8) for z in (-1, 1) for i in range(3)]
        form(c, x, 36.4, 10.4, 7.4, K, 520, 10 * q, lambda u, v: math.atan2(v, u) + PI / 2, 2.6, .55, amb=.5); r = R_(q); [c.ball(x + u * 8.4, 34.6 + v * 4.6, .62, .55, ramp(K[2], K[4])) for u, v in r.uniform(-1, 1, (26, 2)) if u * u + v * v < .9 and v < .3]; c.stroke([(x - 9.4, 38.4), (x, 42.2), (x + 9.4, 38.4)], .7, K[1], 0, k=.8)
        for z in (-1, 1): c.stroke([(x + z * 3, 31), (x + z * 3.6, 27), (x + z * 3.4, 24.6)], .9, ramp(K[2], K[3]), .8); eye(c, x + z * 3.4, 22.6, 2.7, ('201008', '6a3a18', 'd89040'), (.36 * s, .28 if z * s > 0 else .2), .34 if q == 1 else .18, 'fffbe8', K[2])
        [c.stroke([(x + z * 1.2, 19.4 - (z * s > 0) * 1.), (x + z * 5.8, 18.6 - (z * s < 0) * 1.4)], .5, K[0], 0) for z in (-1, 1)] if q == 2 else 0; c.stroke([(x - 3, 39), (x + s, 40.4), (x + 3.4, 38.4)], .6, K[0], 0)
        for z, cy, big in ((-s, 29, 0), (s, 42, 1)):                          # claws: one raised, one on the table
            X = x + z * (11.4 if not big else 8); c.stroke([(x + z * 8, 35), (x + z * 12, 34 if not big else 38), (X, cy + 3)], 1.5, ramp(K[1], K[3]), .8); q_ = 4.6 if not big else 4.; form(c, X, cy, q_, q_ * .92, K, 170, int(X * 3), None, 1.9, .5, amb=.54); c.shape([(X - .5 - z * 1, cy - q_ * 1.25), (X + 1.8 * z, cy - q_ * .9), (X + z * .2, cy + .4)], '1c6078' if not big else 'c89c60'); [dab(c, X + z * .3 + a, cy - 1, -PI / 2 + a * .3, q_ * .8, .24, C(K[4])) for a in (-1.2, 1.6)]
    form(c, 28, 53, 15, 4.6, ('3a2414', '7a5430', 'c09458', 'f0d090'), 300, 40, lambda u, v: .05, 4, .5, amb=.56)
    for x, y, q in ((20, 50, 3.6), (28, 48.6, 4), (36, 50, 3.6)):             # three shells; the pebble is under one of them
        [c.stroke([(x, y + q * .8), (x + i * q * .2, y - q * .1), (x + i * q * .27, y - q * .8 + abs(i) * .22)], lambda t: .25 + q * .14 * t, ramp('7a3a50', 'e890a8', 'fff0e8' if i % 2 else 'ffc8d0'), .7) for i in (-4, 4, -3, 3, -2, 2, -1, 1, 0)]
    c.ball(31.6, 54, 1, .8, ramp('5a6878', 'd8e8f0', 'ffffff')); [c.ball(x, 55, 1., .7, ramp('1a8a8a', '90fff0', 'ffffff')) for x in (15, 40, 42.4)]; bubbles(c, ((27, 14, 1.6), (30, 8, 1.1), (26, 4, .8))); return c
def current():
    c = new(); sea(c, '0c4a70', '200c14', 6, ((20, 14),), '70d0ff', .3); r = R_(6); c.glow(28, 60, 30, 'ff6428', .85, 24)
    for j in range(260):                                                      # the water itself, twisting upwards, from ember to blue
        t = r.rand(); ph = r.uniform(0, 6.3); w = 5 + 13 * t; y = 60 - t * 64; a = ph + t * 7; x = 28 + 4 * sin(t * 4) + w * cos(a); front = sin(a) > 0; z = tone(('ff5a20', 'ffb050', 'ffe8b0', 'a8f4ff', '58c0f0', '2a78c8'), t + r.uniform(-.08, .08)); dab(c, x, y, -PI / 2 + -sin(a) * 1.15 * (1 if front else -1), r.uniform(5, 11), r.uniform(.4, 1.0), z * (1 if front else .55), 1.2 * cos(a), .85)
    RK = ('0c0810', '2a1c24', '5a3a38', 'a86040', 'ffb060')
    for i, (x, y, q) in enumerate(((3, 54, 9), (14, 58, 7), (44, 58, 8), (54, 52, 10), (24, 61, 5), (34, 61, 5))): form(c, x, y, q, q * .9, RK, int(q * q * 3.4), 50 + i, lambda u, v: 1. + u, 3, .7, amb=.30 if x < 28 else .42)
    [c.stroke([(x, 58), (x + 1, 52), (x - .6, 47)], lambda t: 1. * (1 - t) + .1, ramp('ffb040', 'ff5a1c'), 0, k=.9) for x in (21, 28, 36)]
    for x, y, q, a, K in ((17, 34, 4.4, -1.0, ('7a2008', 'f07020', 'ffd060', 'fffbd8')), (39, 25, 4.8, -2.0, ('5a1048', 'd84898', 'ffa8d0', 'ffffff')), (25, 14, 4., -1.2, ('0a5a50', '30b898', 'a0ffd8', 'ffffff')), (37, 43, 3.6, -1.9, ('7a5008', 'e8b020', 'fff080', 'ffffff'))):   # fish riding it
        ca, sa = cos(a), sin(a); [c.stroke([(x - ca * q * .8, y - sa * q * .8), (x - ca * q * 1.7 - sa * s * q * .5, y - sa * q * 1.7 + ca * s * q * .5)], lambda t: .3 + q * .2 * t, ramp(K[1], K[2]), .4) for s in (-1, -.4, .4, 1)]; form(c, x, y, q, q * .52, K, int(q * 26), int(x), lambda u, v: 0, 1.6, .45, rot=a, amb=.56, tex=lambda u, v: .16 * (sin(u * 9) > .4)); [c.stroke([(x, y), (x - ca * q * .5 - sa * s * q * .9, y - sa * q * .5 + ca * s * q * .9)], lambda t: q * .2 * (1 - t) + .15, ramp(K[2], K[1]), .4) for s in (-1, 1)]; X, Y = x + ca * q * .55, y + sa * q * .55; c.ball(X, Y, .95, .95, ramp('ffffff', 'ffffff')); c.ball(X + ca * .2, Y + sa * .2, .5, .5, ramp('080810', '080810'))
    bubbles(c, ((10, 24, 1.4), (47, 38, 1.2), (46, 12, 1.8), (13, 10, 1.), (30, 32, .9))); return c
def pool():
    c = new(); c.sky((0, '081028'), (.6, '14284c'), (1, '081020')); r = R_(7); c.glow(28, 8, 26, '5ab0ff', .55); RK = ('060810', '1a2238', '3c4c70', '7890b8', 'd0e4f8')
    for i, (x, y, q) in enumerate(((-2, 10, 12), (8, 2, 9), (58, 10, 12), (48, 2, 9), (0, 26, 9), (56, 27, 9), (22, -3, 7), (36, -3, 7))): form(c, x, y, q, q, RK, int(q * q * 2.4), i, lambda u, v: 1.1 + u * .6, 3.4, .75, amb=.36)
    [gem(c, x, y, -h, w, ('1c3a78', '4a8ad0', 'b0e4ff', 'ffffff'), i) for i, (x, y, h, w) in enumerate(((14, 5, 9, 1.6), (20, 2, 6, 1.2), (41, 5, 8, 1.5), (35, 2, 5, 1.1)))]
    c.ball(28, 13.6, 4.4, 4.4, ramp('3a78c0', 'b0e4ff', 'ffffff')); c.glow(28, 13.6, 13, '90d8ff', .7); m = c.mask([(26, 18), (30, 18), (40, 40), (16, 40)]); c.a += (blur(m.astype(float), 10) * .28)[..., None] * C('a0e0ff')
    c.ball(28, 40, 24, 12.4, ramp('040a1c', '061430')); r = R_(17)
    for _ in range(620):
        u, v = r.uniform(-1, 1), r.uniform(-1, 1); d = math.sqrt(u * u + v * v)
        if d < .97: dab(c, 28 + u * 23, 40 + v * 11.4, 0 + .3 * u * v, r.uniform(2, 5), .42, tone(('061838', '0e4080', '2c88d0', '88dcff', 'ffffff'), .72 - .62 * d + .26 * sin(d * 21) + r.uniform(-.1, .1)))
    c.glow(28, 40, 10, 'd0f8ff', .7, 4.4); c.ball(28, 40, 4.4, 2.6, ramp('90d8ff', 'ffffff', 'ffffff')); [dab(c, 28 - 3 + r.uniform(-2, 2), 41.6 + i * 1.6, 0, 5, .34, C('e8fbff'), 0, .8) for i in range(5)]
    for i, a in enumerate(np.linspace(0, 2 * PI, 23)[:-1]): x, y = 28 + 25.6 * cos(a), 40.6 + 13.6 * sin(a); form(c, x, y, 3.9 + (i % 3) * .5, 3 + (i % 2) * .4, RK, 70, 60 + i, lambda u, v: .3 + u, 2, .55, amb=.40 + .10 * (sin(a) > 0))
    for x, y, q in ((14, 38, 3.2), (41, 44, 3.6), (37, 35, 2.4)): c.ball(x, y, q * 1.3, q * .62, ramp('0c3a2c', '2c8a58', '90e098')); [dab(c, x, y, a, q * 1.1, .24, C('b0f0a0'), 0, .7) for a in np.linspace(.3, 6, 7)]; [c.stroke([(x, y - .3), (x + cos(a) * q * .5, y - .8 - abs(sin(a)) * q * .5), (x + cos(a) * q * .8, y - q * .6 - abs(sin(a)) * q * .5)], lambda t: .75 * sin(t * PI * .8 + .4), ramp('c03878', 'ff90c0', 'fff0f8'), .5) for a in np.linspace(.2, 2.94, 7)]; c.ball(x, y - 1.2, .6, .6, ramp('f0b030', 'fff8b0'))
    [c.ball(x, y, .4, .4, ramp('b0f0ff', 'ffffff')) or c.glow(x, y, 1.8, '80d8ff', .6) for x, y in zip(r.uniform(8, 48, 14), r.uniform(12, 34, 14))]; return c
def bottle():
    c = new(); sea(c, '2090a8', '083048', 8, ((6, 8), (28, 10), (46, 6)), 'c0fff8', .45); [kelp(c, x, 60, h, i + 2) for i, (x, h) in enumerate(((4, 40), (9, 24), (52, 34)))]; sand(c, 41, 8, n=560); r = R_(8)
    GL = ('04241c', '0c5a48', '20a080', '78e8c0', 'e8fff4'); A = -.72; ca, sa = cos(A), sin(A); at = lambda u, v: (25 + u * ca - v * sa, 38 + u * sa + v * ca); W = lambda u: 8.2 if u < 9 else 8.2 - (u - 9) * 1.35 if u < 13 else 2.9; c.ball(24, 48.5, 15, 3, ramp('3a2818', '5a4024'), k=.7)
    P = [at(u, W(u)) for u in np.arange(-11, 22.1, 1.)] + [at(u, -W(u)) for u in np.arange(22, -11.1, -1.)]; m = c.mask(P); inner = c.a.copy(); c.a[m] = inner[m] * .3 + C('0c4a3c') * .7; keep = c.a.copy()
    PP = ('8a6438', 'd8b478', 'fff0c8', 'ffffff'); scroll = lambda u, v: at(u, v)                                  # the letter, rolled up inside
    for _ in range(420): u, v = r.uniform(-8, 8), r.uniform(-1, 1); X, Y = at(u, v * 4.6); dab(c, X, Y, A, r.uniform(2, 4.4), .5, tone(PP, .72 - .5 * abs(v + .3) + r.uniform(-.1, .1)))
    [c.stroke([at(e, 4.6 * cos(t)) if 0 else (at(e, 0)[0] + 1.5 * cos(t) * ca - 4.6 * sin(t) * -sa * -1, at(e, 0)[1] + 1.5 * cos(t) * sa + 4.6 * sin(t) * ca) for t in np.linspace(0, 6.3, 24)], .4, 'a87c48', 0) for e in (8.6,)]; c.stroke([at(0, -4.8), at(.4, 0), at(0, 4.8)], .9, ramp('8a1020', 'f04050', '8a1020'), .5); X, Y = at(.4, -.6); c.ball(X, Y, 1.8, 1.8, ramp('6a0818', 'd02838', 'ff9090'))
    for _ in range(420): u = r.uniform(-11, 20); v = r.uniform(-1, 1); X, Y = at(u, v * W(u) * .96); dab(c, X, Y, A + r.uniform(-.05, .05), r.uniform(3, 7), .4, tone(GL, .34 - .46 * v + .34 * abs(v) ** 5 + r.uniform(-.1, .1)), 0, .20 + .5 * abs(v) ** 3)
    c.a[~m] = keep[~m]; [c.stroke([at(u, -W(u) * .62) for u in np.linspace(a, b, 8)], w, 'f4fffa', 0, k=.9) for a, b, w in ((-8, 3, .75), (5, 8, .55), (14, 19, .4))]; c.stroke([at(u, W(u) * .9) for u in np.linspace(-9, 9, 8)], .5, '90ffd8', 0, k=.7); c.stroke([at(19.5, -3.6), at(19.5, 3.6)], 1.2, ramp(GL[4], GL[2], GL[1]), .7); CK = ('4a2c14', '9a6a38', 'd8ac6c', 'fce0a8'); X, Y = at(23.6, 0); form(c, X, Y, 3.4, 2.7, CK, 110, 9, lambda u, v: r.uniform(0, 3), 1.2, .5, rot=A, amb=.56)
    for x, y, q, K in ((44, 49, 5.4, ('6a1c10', 'd85028', 'ffa058', 'ffe8b0')),):                                # a starfish
        for i in range(5): a = -1.3 + i * 2 * PI / 5; c.stroke([(x, y), (x + cos(a) * q, y + sin(a) * q * .8)], lambda t: q * .34 * (1 - t) ** .7 + .25, ramp(K[2], K[1]), .8); [c.ball(x + cos(a) * q * d, y + sin(a) * q * d * .8, .36, .36, ramp(K[2], K[3])) for d in (.25, .45, .65, .82)]
    [c.stroke([(11, 54), (11 + i * 1.1, 50.6), (11 + i * 1.4, 48 + abs(i) * .5)], lambda t: .3 + .8 * t, ramp('7a3a50', 'e890a8', 'fff0e8' if i % 2 else 'ffc8d0'), .7) for i in (-3, 3, -2, 2, -1, 1, 0)]; [c.ball(x, y, q, q * .7, ramp('5a5048', 'b0a898', 'f0e8d8')) for x, y, q in ((33, 53, 1.3), (36, 55, .9), (4, 50, 1.4))]; bubbles(c, ((47, 12, 1.6), (44, 7, 1.), (49, 4, .8))); return c
def one(f):
    a = f().a.clip(0, 255).reshape(P_, 8, P_, 8, 3).mean((1, 3)); a = a + (a - np.dstack([blur(a[..., i], 1.) for i in range(3)])) * .75; return np.dstack([a.clip(0, 255), np.full((P_, P_), 255.)])
ALL = [diver, witch, turtle, smithy, crabs, current, pool, bottle]
def make():
    from concurrent.futures import ProcessPoolExecutor
    from pieces import sheet
    with ProcessPoolExecutor(8) as ex: return sheet(list(ex.map(one, ALL)), 'people', 255)
if __name__ == '__main__': make()
