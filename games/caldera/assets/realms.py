"""What lies behind each realm: five paintings, 160 x 320, from the top of the realm down to its roots. The game moves them slower than the rooms.
Painted as Hanabi's spirits are: a dark form first, then hundreds of short strokes over it, each lit by where it lies. No outlines."""
from paint import *
W, H = 160, 320
cos, sin = math.cos, math.sin
R_ = lambda s: np.random.RandomState(int(abs(s)) % 100003)
def dab(c, x, y, a, l, w, col, bend=0., k=1., tip=.1):                        # one stroke of the brush, in one colour, a little lighter along its middle
    P = [(x, y), (x + cos(a) * l * .5 - sin(a) * bend, y + sin(a) * l * .5 + cos(a) * bend), (x + cos(a) * l, y + sin(a) * l)]; col = np.asarray(col, float); c.stroke(P, lambda t: w * min(1, .45 + t * 4) * (1 - t) ** .55 + tip * w, lambda t: col[None] * (1.12 - .3 * np.asarray(t))[..., None], .35, k=k)
def tone(cols, t): return ramp(*cols)(np.array([min(1, max(0, t))]))[0]
def along(P, n): p = path(P, n); d = np.gradient(p, axis=0); return p, np.arctan2(d[:, 1], d[:, 0]), np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]
def mist(c, col, y0, y1, k0, k1, seed=0): n = c.up(noise(W, H, seed, ((46, 1), (22, .7), (10, .4), (5, .2)))); t = np.interp(c.y, [y0, y1], [k0, k1]); c.fog(col, (t * (.45 + 1.1 * n)).clip(0, .96))
def bark(c, P, w, cols, seed, light=-1, moss=None, dens=1., k=1.):
    """a root: furrowed bark in long overlapping plates, light on one side; moss grows on what faces up"""
    r = R_(seed); W_ = lambda t: w * (1.18 - .42 * t) * (1 + .13 * sin(t * 19 + seed) + .07 * sin(t * 43 + seed * 2)); c.stroke(P, lambda t: W_(t) * 1.04, ramp(cols[0], cols[0]), .3, k=k); L = along(P, 50)[2][-1]; n = int(L * w * .52 * dens); p, a, _ = along(P, 400); J = []
    for _ in range(n): t = r.uniform(0, .985); v = r.uniform(-1, 1); J.append((t, v))
    J.sort(key=lambda q: -abs(q[1]) + .15 * r.rand())
    for t, v in J:
        i = int(t * 399); A = a[i]; nx, ny = -sin(A), cos(A); ww = W_(t); x, y = p[i][0] + nx * v * ww * .93, p[i][1] + ny * v * ww * .93; face = (nx * v * -.75 + ny * v * -.55); lit = .40 + .46 * face * 1.15 + r.uniform(-.17, .17) - .10 * abs(v) ** 3; f = sin(v * 7 + 2.4 * sin(t * 11 + seed) + seed); lit += .11 * f; dab(c, x, y, A + r.uniform(-.14, .14) + .22 * sin(t * 30 + v * 3), r.uniform(4, 10) * (.6 + w * .05), r.uniform(.42, .95) * (.55 + w * .045), tone(cols, lit), r.uniform(-.6, .6), k)
    for _ in range(int(L / 60)):                                              # knots: a dark eye the grain runs round
        i = r.randint(30, 370); v = r.uniform(-.4, .3); A = a[i]; x, y = p[i][0] - sin(A) * v * w, p[i][1] + cos(A) * v * w; s = w * r.uniform(.16, .26); c.ball(x, y, s * 1.5, s * .95, ramp(cols[0], cols[1]), k=k, rot=A); [dab(c, x + cos(z) * s * 1.7 * cos(A) - sin(z) * s * 1.15 * sin(A), y + cos(z) * s * 1.7 * sin(A) + sin(z) * s * 1.15 * cos(A), A + PI / 2 + z * 1., s * r.uniform(.8, 1.3), .5, tone(cols, .42 - .35 * sin(z) + r.uniform(-.12, .12)), .3, k) for z in np.linspace(0, 6.28, 15)[:-1]]
    if moss:
        for _ in range(int(L * 2.2 * dens)):
            t = r.uniform(0, .99); i = int(t * 399); A = a[i]; nx, ny = -sin(A), cos(A); s = -1 if ny > 0 else 1; ny *= s; nx *= s
            if noise_at(seed, t) + r.uniform(-.25, .25) < .5 or ny > -.12 and r.rand() < .6: continue
            ww = W_(t); d = r.uniform(.62, 1.06); x, y = p[i][0] + nx * ww * d, p[i][1] + ny * ww * d; dab(c, x, y, PI / 2 + r.uniform(-.7, .7), r.uniform(1.6, 4.4), r.uniform(.35, .7), tone(moss, .25 + .55 * (1.1 - d) + .35 * r.rand() + (.25 if d > .95 else 0)), r.uniform(-.4, .4), k)
def noise_at(s, t): return .5 + .5 * sin(t * 17 + s * 1.7) * cos(t * 7.3 + s)
def strands(c, x, y, n, sp, l, cols, seed, k=1.):                            # hanging moss
    r = R_(seed)
    for i in range(n): X = x + r.uniform(-sp, sp); q = l * (1 - .6 * abs(X - x) / (sp + .1)) * r.uniform(.55, 1.1); b = r.uniform(-1.6, 1.6); c.stroke([(X, y + r.uniform(-1, 1)), (X + b, y + q * .5), (X + b * .4, y + q)], lambda t: .62 * (1 - t) + .16, lambda t, z=tone(cols, r.uniform(.15, .95)): z[None] * (.75 + .5 * np.asarray(t))[..., None], .2, k=k)
def leaves(c, x, y, rx, ry, n, cols, seed, l=2.4, w=.8, k=1., droop=.9):      # a cushion of leaves, dark beneath, bright where the light falls
    r = R_(seed); Q = []
    while len(Q) < n:
        u, v = r.uniform(-1, 1), r.uniform(-1, 1)
        if u * u + v * v < 1: Q.append((u, v))
    Q.sort(key=lambda q: -(q[1] * .9 + q[0] * .35))
    for u, v in Q: lit = .46 - .40 * v - .20 * u + r.uniform(-.2, .2); dab(c, x + u * rx, y + v * ry, droop + u * -1.1 + r.uniform(-.7, .7), l * r.uniform(.7, 1.3), w * r.uniform(.7, 1.2), tone(cols, lit), r.uniform(-.5, .5), k)
def fungus(c, x, y, s, k=1., col=('0a3c48', '1c8c86', '6ff0cc', 'f0fff4')):  # a shelf mushroom: gills beneath, a spotted cap, light spilling from it
    c.glow(x, y + s * .3, s * 4.4, col[1], .42 * k); c.stroke([(x + .2 * s, y + s * 2.3), (x - s * .1, y + s), (x, y)], lambda t: s * (.42 - .1 * t), ramp('1f5a5c', '8fd8c8', 'e0fff0'), .8)
    for i in range(9): u = (i - 4) / 4; dab(c, x + u * s * .3, y + s * .05, PI / 2 - u * 1.25, s * (1.15 + .25 * abs(u)), s * .13, tone(('1a6a70', '9af0d8'), .35 + .5 * (i % 2)))
    m = [(x + s * 1.75 * cos(a), y + s * .12 - max(0, sin(a)) * s * 1.35 + max(0, -sin(a)) * s * .28) for a in np.linspace(0, 2 * PI, 40)]; M = c.mask(m); u = (c.x - x) / (s * 1.75); v = (c.y - y) / (s * 1.35); c.a[M] = ramp(*col)((.52 - .42 * u - .52 * (v + .45)).clip(0, 1))[M]
    for i in range(7): a = PI * (.12 + .76 * i / 6); dab(c, x + cos(a) * s * 1.5, y - sin(a) * s * .95 + s * .05, a + PI if a > PI / 2 else -a + PI * 0 + PI, s * .5, s * .12, tone(col, .85), 0, .6)
    [c.ball(x + a * s, y - b * s, q * s, q * s * .72, ramp(col[2], 'ffffff')) for a, b, q in ((-.75, .55, .24), (0, .95, .28), (.72, .5, .2), (-.25, .4, .14), (.4, .8, .13))]
def fern(c, x, y, l, a, cols, seed, k=1.):
    r = R_(seed); b = r.uniform(.25, .55) * (1 if cos(a) > 0 else -1); P = [(x + cos(a + b * t) * l * t, y + sin(a + b * t) * l * t) for t in np.linspace(0, 1, 12)]
    for i, (X, Y) in enumerate(P[1:]): t = i / 11; A = a + b * t; [dab(c, X, Y, A + s * 1.05, l * .34 * (1 - t) ** .8 + .5, .42, tone(cols, .35 + .4 * (s * cos(A) < 0) + .2 * r.rand()), 0, k) for s in (-1, 1)]
    c.stroke(P, lambda t: .4 * (1 - t) + .1, tone(cols, .7), .2, k=k)
def boulders(c, y0, seed, cols, n=26, s=(5, 13), k=1., x0=-8, x1=168):       # tumbled stones: facets of short strokes
    r = R_(seed); Q = sorted((y0 + r.uniform(0, 60), r.uniform(x0, x1), r.uniform(*s)) for _ in range(n))
    for y, x, q in Q:
        c.ball(x, y, q * 1.12, q * .86, ramp(cols[0], cols[0]), k=k); Z = r.uniform(0, 6)
        for _ in range(int(q * q * .75)): u, v = r.uniform(-1, 1), r.uniform(-1, 1); (u * u + v * v < .95) and dab(c, x + u * q, y + v * q * .76, .5 + .5 * sin(Z) + r.uniform(-.25, .25) + (1.2 if u + v > .3 else 0), q * r.uniform(.25, .5), q * .09 + .2, tone(cols, .45 - .36 * v - .26 * u + r.uniform(-.13, .13)), 0, k)
def roots():
    c = Canvas(W, H); c.sky((0, '0e5058'), (.25, '0b3a46'), (.55, '0c2430'), (.8, '241420'), (1, '6a2214')); r = R_(4); c.glow(46, 10, 60, '6affd0', .30, 110); c.glow(118, 40, 40, '50d8c8', .22, 90)
    FAR = ('0a2c38', '124450', '1f6a6c', '3a9488'); MID = ('0a1c26', '16343c', '2c5a58', '5c9480', 'a8d8a8'); NEAR = ('0c0e14', '241c20', '4a3428', '7c5a3c', 'b89464', 'e8d0a0'); MOSS = ('0c3428', '1c6a40', '4fae58', 'b0f080', 'f0ffc0')
    for i in range(7): x = -6 + i * 27 + r.uniform(-5, 5); bark(c, [(x, -12), (x + r.uniform(-10, 10), 90), (x + r.uniform(-22, 22), 200), (x + r.uniform(-30, 30), 335)], r.uniform(3.5, 6.5), FAR, 60 + i, dens=.8)
    mist(c, '1a6a6a', 0, 320, .72, .25, 1)
    for m_, w_ in ((38, 13), (104, 17)): m = c.mask([(m_, -10), (m_ + w_, -10), (m_ + w_ * 2 - 26, 240), (m_ - 46, 240)]); g = blur(m.astype(float), 9) * np.interp(c.y, [0, 230], [.34, 0]); c.a += g[..., None] * C('90ffd8')
    for i, (x, b, w) in enumerate(((24, 26, 9), (92, -30, 9.5), (150, 12, 9))): bark(c, [(x, -20), (x + b * .5, 66), (x - b * .55, 160), (x + b * .7, 250), (x + b * 1.4, 345)], w, MID, 20 + i, moss=('0e3a34', '1f6a50', '4aa870', '98e09a'))
    for x, y, n, s, l in ((30, 60, 16, 7, 30), (92, 96, 14, 6, 26), (140, 40, 16, 7, 34), (70, 170, 14, 6, 26)): strands(c, x, y, n, s, l, ('0f4a40', '2c8a64', '7fd890'), int(x))
    mist(c, '0f4048', 40, 320, .42, .12, 2); c.glow(80, 330, 86, 'ff5a1c', .5, 54)
    for i, (P, w) in enumerate((([(-14, 18), (26, 46), (52, 108), (44, 180), (74, 250), (66, 345)], 15), ([(178, -30), (142, 40), (126, 122), (146, 206), (116, 282), (128, 350)], 17), ([(60, -26), (80, 26), (112, 58), (176, 70)], 8.5))): bark(c, P, w, NEAR, 40 + i, moss=MOSS)
    for x, y, n, s, l in ((22, 58, 20, 8, 34), (118, 72, 22, 12, 30), (52, 128, 16, 6, 28), (134, 226, 18, 8, 32), (64, 262, 16, 8, 26)): strands(c, x, y, n, s, l, MOSS[1:], int(x) + 3)
    for x, y, s in ((38, 92, 4.6), (47, 100, 3.), (133, 96, 4.8), (124, 105, 2.8), (50, 206, 4.4), (59, 214, 2.8), (134, 252, 5.), (18, 34, 3.2), (100, 48, 3.2)): fungus(c, x, y, s)
    for i, (x, y, l, a) in enumerate(((20, 48, 17, -2.0), (24, 50, 16, -1.1), (150, 150, 18, -2.2), (156, 152, 16, -1.3), (40, 236, 17, -1.9), (46, 238, 15, -1.0), (106, 60, 14, -1.8))): fern(c, x, y, l, a, MOSS, i)
    for i in range(420): x = r.uniform(0, W); d = r.rand(); dab(c, x, 322 - d * 26 - 10 * noise_at(3, x / 60), -PI / 2 + r.uniform(-.8, .8), r.uniform(3, 9), .7, tone(('1a0c0c', '5a2814', 'c05a20', 'ffc060'), .1 + .7 * (1 - d) * r.rand()), r.uniform(-1, 1))
    for i in range(80): x, y = r.uniform(0, W), r.uniform(0, 280); c.glow(x, y, 1.6, '70ffc8', .5) if i % 5 == 0 else 0; c.ball(x, y, .4, .4, ramp('8affd8', 'f0fff8'), k=.9)
    return c
def smoke(c, L, cols, seed, k=1., lx=0., ly=.8, fine=1.):                     # a cloud: one soft body of drifting air, brighter where less of it lies towards the light; then brushed over along its folds
    h, w = c.h, c.w; r = R_(seed); y, x = np.mgrid[0:h * 2, 0:w * 2] / 2.; f = lambda sd, *o: noise(w * 2, h * 2, sd, [(a * 2, b) for a, b in o]); wx, wy = (f(seed + 5, (26, 1), (11, .5)) - .5) * 17, (f(seed + 6, (26, 1), (11, .5)) - .5) * 13; n = f(seed + 7, (19, 1), (9.5, .62), (4.8, .36), (2.4, .2)); iy, ix = np.clip((y + wy) * 2, 0, h * 2 - 1).astype(int), np.clip((x + wx) * 2, 0, w * 2 - 1).astype(int); n = n[iy, ix]
    body = np.zeros_like(x)
    for a, b, q in L: body = np.maximum(body, 0) + np.exp(-(((x - a) / q) ** 2 + ((y - b) / (q * .74)) ** 2) * 1.25) * .9
    d = 1 - np.exp(-body * 1.5) + (n - .5) * 1.5 * (.35 + .65 * np.exp(-((body - .55) / .6) ** 2)); G = [blur(d, q) for q in (1.4, 3.4, 7.)]; sh = lambda g, q: np.roll(np.roll(g, int(-round(ly * q * 2)), 0), int(-round(lx * q * 2)), 1); lit = .46 + 1.25 * (G[0] - sh(G[0], 2.2)) + 1.05 * (G[1] - sh(G[1], 5)) + .55 * (G[2] - sh(G[2], 10)) + .22 * (n - .5); al = ((blur(d, .7) - .43) * 5.5).clip(0, 1); al = al * al * (3 - 2 * al)
    up = lambda a: np.array(Image.fromarray(a.astype(np.float32)).resize((w * S, h * S), Image.BICUBIC), float); A = (up(al) * k).clip(0, 1)[..., None]; c.a = c.a * (1 - A) + ramp(*cols)(up(lit).clip(0, 1)) * A; gy, gx = np.gradient(G[0]); ys, xs = np.where(al > .55); 
    for i in r.choice(len(ys), min(len(ys), int(len(ys) * .16 * fine)), replace=False) if len(ys) else ():
        Y, X = ys[i], xs[i]; t = lit[Y, X] + r.uniform(-.07, .07); dab(c, X / 2., Y / 2., math.atan2(gx[Y, X], -gy[Y, X]) if False else math.atan2(gy[Y, X], gx[Y, X]) + PI / 2, r.uniform(1.6, 4.2), r.uniform(.4, .9), tone(cols, t), r.uniform(-.6, .6), .55 * k)
def ridge(c, P, base, cols, seed, k=1., glow=None):                           # a mountain: strokes running down from its crest, lit on the left
    r = R_(seed); X = np.arange(P[0][0], P[-1][0], .8); Y = np.interp(X, [p[0] for p in P], [p[1] for p in P]) + 5 * (noise(len(X), 1, seed, ((13, 1), (6, .7), (3, .4)))[0] - .5) * 2; c.shape([(X[0], base)] + list(zip(X, Y)) + [(X[-1], base)], cols[0], k=k); sl = np.gradient(blur(Y, 5), X).clip(-.7, .7); Q = [(X[i], Y[i] + r.rand() ** 1.25 * (base - Y[i]), i) for i in r.randint(0, len(X), int(len(X) * 15))]; Q.sort(key=lambda q: q[1] - Y[q[2]])
    for x, y, i in Q: d = (y - Y[i]) / (base - Y[i] + 1); f = sin(x * .33 + 5 * sin(d * 3 + x * .05) + seed); left = f > 0; lit = .55 - .30 * sl[i] * .6 + (.2 if left else -.22) - .30 * d + r.uniform(-.13, .13); lit += glow * max(0, d) ** 2 if glow else 0; dab(c, x, y, PI / 2 + (.55 if left else -.5) + sl[i] * .35 + r.uniform(-.2, .2), r.uniform(3.5, 9), r.uniform(.5, 1.2), tone(cols, lit), r.uniform(-.5, .5), k)
def lavafall(c, P, w, seed):                                                  # molten rock, threads of white heat between darker skins
    r = R_(seed); c.glow(P[len(P) // 2][0], P[len(P) // 2][1], w * 5, 'ff5018', .4); c.stroke(P, lambda t: w * (1 + .25 * sin(t * 21)), ramp('ffb040', 'f05018', 'a02410'), .3); p, a, _ = along(P, 300)
    for _ in range(int(len(p) * .55 * max(1, w * .5))): i = r.randint(0, 296); v = r.uniform(-.85, .85); dab(c, p[i][0] - sin(a[i]) * v * w, p[i][1] + cos(a[i]) * v * w, a[i] + r.uniform(-.12, .12), r.uniform(3, 9), w * .13 + .12, tone(('7a1c0c', 'e84a14', 'ffa030', 'ffe890', 'ffffff'), .95 - abs(v) * .75 + r.uniform(-.35, .1)))
def crown():
    c = Canvas(W, H); c.sky((0, '050822'), (.3, '0c1c4c'), (.5, '2a1c50'), (.68, '6a1e3c'), (.84, 'c03c20'), (1, 'ff8a30')); r = R_(6); n = c.up(noise(W, H, 5, ((46, 1), (22, .7), (10, .4), (5, .25)))); c.fog('5a7ae0', (np.exp(-((c.y - 56 + (c.x - 80) * .75 + 34 * (n - .5)) / 24) ** 2) * n ** 1.6 * 1.25).clip(0, .8))
    for i in range(260): x, y = r.uniform(0, W), r.uniform(0, 190); q = r.choice([.28, .3, .42, .7], p=[.45, .3, .18, .07]); (c.glow(x, y, 2.8, '90b0ff', .6), [dab(c, x, y, z, 2.2, .25, C('d8e8ff')) for z in np.arange(4) * PI / 2]) if q > .6 else 0; c.ball(x, y, q, q, ramp('90a0e0', 'ffffff'))
    c.glow(80, 214, 60, 'ff5a1c', .85, 84); SM = ('140c20', '2e1830', '6a2834', 'c84c2c', 'ffa050', 'ffe0a0')
    smoke(c, [(52, 84, 22), (104, 76, 26), (78, 58, 28), (30, 104, 16), (132, 100, 18), (62, 108, 22), (98, 108, 24), (80, 132, 24), (80, 160, 18)], SM, 3)
    for i in range(46):                                                       # the fountain: many thin arcs, white at the root
        t = r.uniform(-1, 1); h = r.uniform(60, 150) * (1 - .25 * abs(t)); x = 80 + t * 2.2; e = 240; P = [(x, e), (x + t * 9, e - h * .85), (x + t * 26, e - h), (x + t * 42, e - h * (.5 - .25 * r.rand()))]; c.stroke(P, lambda q: (.5 + 1.1 * min(1, q * 5)) * (1 - q) ** 1.1 + .18, ramp('ffffff', 'fff0a0', 'ffa030', 'e83c14', '7a1410'), .1, k=.92)
    c.glow(80, 238, 15, 'fff0a0', .9, 9); c.glow(80, 232, 34, 'ff9030', .5, 22)
    for i in range(120): a = r.uniform(-2.7, -.44); d = r.uniform(20, 120); x, y = 80 + cos(a) * d * .8, 232 + sin(a) * d; c.ball(x, y, r.uniform(.3, .8), r.uniform(.3, .8), ramp('ff9030', 'fff8c0'))
    ridge(c, [(-6, 214), (18, 226), (44, 232), (62, 240), (80, 236), (98, 239), (116, 231), (140, 224), (168, 208)], 330, ('1c0c1c', '3c1a28', '7a3434', 'd87048', 'ffc080'), 11, glow=.55); lavafall(c, [(80, 242), (77, 262), (83, 286), (78, 330)], 5.5, 1); lavafall(c, [(52, 238), (45, 262), (50, 292), (42, 330)], 2.6, 2); lavafall(c, [(112, 234), (120, 258), (114, 290), (122, 330)], 2.8, 3); mist(c, 'd04a24', 220, 325, .02, .45, 9)
    DK = ('0c0812', '1e1420', '3a2630', '64444a', '9a6a5c', 'e8a070')
    ridge(c, [(-8, 178), (6, 170), (15, 196), (26, 222), (36, 262), (48, 300), (58, 330)], 334, DK, 21); ridge(c, [(104, 330), (116, 296), (126, 254), (138, 214), (148, 176), (156, 160), (168, 172)], 334, DK, 22); lavafall(c, [(14, 206), (19, 240), (13, 280), (20, 330)], 1.7, 5); lavafall(c, [(146, 196), (141, 236), (148, 280), (140, 330)], 1.8, 6)
    for i in range(110): x, y = r.uniform(0, W), r.uniform(120, 318); c.ball(x, y, .45, .45, ramp('ff9038', 'fff4b0'))
    return c
def brush_disc(c, x, y, r0, r1, cols, seed, dens=1., light=-2.3, k=1.):       # metal, brushed round and round
    r = R_(seed)
    for _ in range(int((r1 * r1 - r0 * r0) * .75 * dens)): a = r.uniform(0, 6.28); d = math.sqrt(r.uniform(r0 * r0, r1 * r1)); e = (d - r0) / max(.1, r1 - r0); lit = .46 + .34 * cos(a - light) * (e - .35) * 1.5 + .16 * cos(2 * (a - light)) + r.uniform(-.13, .13); dab(c, x + cos(a) * d, y + sin(a) * d, a + PI / 2, r.uniform(2, 5.5), r.uniform(.35, .7), tone(cols, lit), .4, k)
def cog(c, x, y, r, n, cols, seed, rot=0., spokes=5, k=1.):
    for i in range(n):                                                        # teeth, each a lit block
        a = rot + i * 2 * PI / n; w = PI / n * .56; P = [(x + cos(a + s * w * q) * d, y + sin(a + s * w * q) * d) for s, q, d in ((-1, 1.25, r * .88), (-1, .8, r * 1.13), (1, .8, r * 1.13), (1, 1.25, r * .88))]; l = .5 + .4 * cos(a + 2.3); c.shape(P, tone(cols, l * .8), k=k); [dab(c, x + cos(a + z * w) * r * .92, y + sin(a + z * w) * r * .92, a, r * .2, .55, tone(cols, l + .3 * (z < 0) - .12), 0, k) for z in (-.6, 0, .6)]
    hub = r * .30; m = np.hypot(c.x - x, c.y - y); ang = np.arctan2(c.y - y, c.x - x) - rot; ringm = (m < r * .95) & (m > r * .70); sp = (m < r * .72) & (np.abs(((ang / (2 * PI) * spokes) % 1) - .5) * m * 2 * PI / spokes < r * .10); M = ringm | sp | (m < hub * 1.1); c.a[M] = c.a[M] * (1 - k) + C(cols[0]) * k; brush_disc(c, x, y, r * .71, r * .94, cols, seed, 1.2, k=k)
    for i in range(spokes):
        a = rot + (i + .5) * 2 * PI / spokes
        for _ in range(int(r * 1.5)): d = R_(seed + i * 97 + _).uniform(hub, r * .66); v = R_(seed + i * 31 + _ * 7).uniform(-1, 1); dab(c, x + cos(a) * d - sin(a) * v * r * .085, y + sin(a) * d + cos(a) * v * r * .085, a, r * .16, r * .024 + .22, tone(cols, .5 - .34 * v * cos(a + .8) + .1 * v), 0, k)
    [c.ball(x + cos(a) * r * .825, y + sin(a) * r * .825, r * .05 + .35, r * .05 + .35, ramp(cols[0], cols[2], cols[-1]), k=k) for a in np.arange(spokes * 2) * PI / spokes + rot]; brush_disc(c, x, y, hub * .3, hub, cols, seed + 5, 1.6, k=k); c.ball(x, y, hub * .52, hub * .52, ramp(cols[0], cols[2], cols[-1], 'ffffff'), k=k)
def bricks(c, cols, seed, bw=15, bh=7.4, k=1., x0=0, x1=W, y0=0, y1=H, warm=None):
    r = R_(seed); row = 0; y = y0
    while y < y1:
        x = x0 - (row % 2) * bw / 2 - r.uniform(0, 2)
        while x < x1: b = r.uniform(.2, .62) + (warm * (y / H) ** 2 if warm else 0); [dab(c, x + r.uniform(.8, bw * .62), y + .9 + (bh - 2) * v, r.uniform(-.06, .06), r.uniform(bw * .25, bw * .5), bh * .11, tone(cols, b + .24 - .42 * v + r.uniform(-.12, .12)), 0, k) for v in r.uniform(0, 1, 15)]; x += bw
        y += bh; row += 1
def pipe(c, P, w, cols, seed, k=1.):
    r = R_(seed); c.stroke(P, w, ramp(cols[0], cols[0]), .2, k=k); p, a, d = along(P, 400)
    for _ in range(int(d[-1] * w * .7)): i = r.randint(0, 392); v = r.uniform(-1, 1); A = a[i]; f = -sin(A) * v * -.7 + cos(A) * v * -.7; dab(c, p[i][0] - sin(A) * v * w * .92, p[i][1] + cos(A) * v * w * .92, A, r.uniform(4, 11), w * .10 + .2, tone(cols, .42 + .5 * f + (.3 if abs(f - .42) < .09 else 0) + r.uniform(-.08, .08)), 0, k)
    for t in np.arange(18, d[-1], 44): i = int(np.searchsorted(d, t).clip(1, 398)); A = a[i]; [c.stroke([(p[i][0] + cos(A) * o - sin(A) * -w * 1.28, p[i][1] + sin(A) * o + cos(A) * -w * 1.28), (p[i][0] + cos(A) * o - sin(A) * w * 1.28, p[i][1] + sin(A) * o + cos(A) * w * 1.28)], 1.25, ramp(*(cols[::-1] if -sin(A) < cos(A) else cols)), .6, k=k) for o in (-1.3, 1.3)]
def links(c, x, y0, y1, s, cols, k=1.):
    y = y0; i = 0
    while y < y1:
        if i % 2 == 0: [c.stroke([(x + s * .62 * cos(t) , y + s * .95 * sin(t)) for t in np.linspace(q, q + PI, 9)], s * .24, tone(cols, z), .8, k=k) for q, z in ((PI / 2, .78), (-PI / 2, .38))]
        else: c.stroke([(x, y - s * .9), (x, y + s * .9)], s * .27, tone(cols, .6), .9, k=k)
        y += s * 1.35; i += 1
def furnace(c, x, y, s, seed, face=True):                                     # a furnace with a mouth full of fire
    r = R_(seed); IR = ('0c080c', '2a1c20', '5a3c34', '9a6a4a', 'e0a868'); arch = lambda q, z=0: [(x - q, y + s * 1.2)] + [(x + q * cos(a), y - z + q * 1.05 * -sin(a)) for a in np.linspace(PI, 0, 15)] + [(x + q, y + s * 1.2)]; c.glow(x, y, s * 2.4, 'ff6a20', .75)
    for i in range(15): a0, a1 = PI - PI * i / 15, PI - PI * (i + 1) / 15; P = [(x + d * cos(a), y - d * 1.05 * sin(a)) for a, d in ((a0, s * 1.02), (a0, s * 1.42), (a1, s * 1.42), (a1, s * 1.02))]; c.shape(P, IR[0]); [dab(c, x + d * cos(a), y - d * 1.05 * sin(a), -a + PI / 2, s * .16, s * .05, tone(IR, .3 + .4 * sin(a) + (.25 if d < s * 1.12 else 0) + r.uniform(-.12, .12))) for a, d in zip(r.uniform(a1 + .03, a0 - .03, 16), r.uniform(s * 1.06, s * 1.38, 16))]
    m = c.mask(arch(s)); c.a[m] = ramp('fffbd0', 'ffc850', 'ff7a20', 'a82810', '3a0c0c')((np.hypot((c.x - x) / s, (c.y - y - s * .9) / (s * 1.9))).clip(0, 1))[m]; keep = c.a.copy()
    for _ in range(int(s * 9)): u = r.uniform(-.95, .95); hgt = s * (1.9 - 1.0 * abs(u)) * r.uniform(.3, 1); X = x + u * s; Y = y + s * 1.15; c.stroke([(X, Y), (X + r.uniform(-1.5, 1.5), Y - hgt * .5), (X + r.uniform(-2.5, 2.5) - u * 2, Y - hgt)], lambda t, q=r.uniform(.07, .16): s * q * (1 - t) + .1, tone(('c83010', 'ff7a20', 'ffc048', 'fff8c0'), r.uniform(.1, 1)), 0, k=.75)
    if face: [pipe(c, [(x + i * s * .4, y - s * 1.1), (x + i * s * .4, y + s * 1.2)], s * .062 + .3, IR, seed + i + 9) for i in (-2, -1, 0, 1, 2)]; pipe(c, [(x - s, y + s * .3), (x + s, y + s * .3)], s * .07 + .3, IR, seed + 20)
    c.a[~m] = keep[~m]; [dab(c, x - s * 1.4 + u * s * 2.4, y + s * (1.16 + .22 * v), 0, s * .5, s * .05 + .2, tone(IR, .75 - .6 * v + r.uniform(-.12, .12))) for u, v in r.rand(60, 2)]
def forge():
    c = Canvas(W, H); c.a[:] = C('120a10'); bricks(c, ('160c12', '2e1a1e', '542e28', '8a4c34', 'd88848'), 3, warm=.42); mist(c, '3a1a1a', 0, 320, .55, .15, 3); c.glow(80, 336, 100, 'ff6a20', .55, 90); r = R_(9)
    BR = ('1c0e10', '5a2e1c', 'a8642c', 'f0b050', 'fff0b0'); ST = ('100c12', '302830', '5e5258', '988a88', 'e0d0c0'); FA = ('180e12', '3a2220', '644032', '926044', 'c08a5c')
    for x, y, q, n, a in ((34, 60, 34, 20, .1), (132, 34, 25, 16, .3), (128, 168, 40, 24, .2), (20, 226, 30, 18, 0)): cog(c, x, y, q, n, FA, int(x + y), a, 6, k=.85)
    mist(c, '4a2018', 0, 320, .42, .22, 4)
    for x, y, s, z in ((42, 118, 13, 1), (112, 232, 15, 2), (34, 292, 14, 3), (112, 86, 10, 4)): furnace(c, x, y, s, z)
    for x in (2, 78, 156): pipe(c, [(x, -8), (x, 330)], 7.5 if x != 78 else 6, ST, x + 1); [c.ball(x + s * 4, y, 1.1, 1.1, ramp(ST[0], ST[3], 'ffffff')) for y in range(20, 320, 44) for s in (-1, 1)]
    pipe(c, [(-8, 176), (30, 178), (58, 186), (74, 206), (100, 206), (170, 200)], 5.2, BR, 31); pipe(c, [(170, 122), (130, 124), (104, 120), (92, 104), (92, 40), (100, 20), (172, 16)], 4.2, BR, 32)
    for x, y, q, n, a, k_ in ((146, 128, 27, 16, .2, 0), (14, 158, 25, 16, 0, 1), (86, 262, 25, 14, .1, 0), (64, 28, 19, 13, .2, 1)): c.ball(x + 3, y + 5, q * 1.16, q * 1.16, ramp('0a0608', '0a0608'), k=.45); cog(c, x, y, q, n, (BR, ST)[k_], int(x * 3 + y), a)
    for x, y1 in ((54, 158), (118, 60), (26, 70), (140, 74)): links(c, x, -4, y1, 3.6, ST)
    m = c.mask([(40, 160), (68, 160), (64, 180), (58, 186), (50, 186), (44, 180)]); c.a[m] = C(ST[0]); [dab(c, 41 + 26 * u, 161 + 24 * v, PI / 2, r.uniform(3, 7), .7, tone(ST, .75 - .7 * abs(u - .3) - .25 * v + r.uniform(-.1, .1))) for u, v in r.rand(120, 2) if abs(u - .5) < .5 - v * .22]; c.ball(54, 160, 14.4, 3, ramp('c04010', 'ffb040', 'fffbd0')); lavafall(c, [(67, 161), (72, 170), (73, 200), (72, 240), (73, 330)], 2.0, 12)
    for i in range(120): x, y = r.uniform(0, W), 320 - r.rand() ** 1.6 * 300; c.ball(x, y, .45, .45, ramp('ff9a30', 'fff6c0'))
    return c
def gem(c, x, y, h, w, cols, seed, lean=0., k=1., n=1., glow=1):                      # a crystal: tall faces, each brushed from light to dark along its length
    r = R_(seed); top = (x + lean, y - h); sh = .78 + .06 * r.rand(); L = [(x - w, y), (x - w * .92 + lean * sh * .8, y - h * sh)]; A = [(x - w * .30, y), (x - w * .26 + lean * sh * .8, y - h * (sh - .05))]; B = [(x + w * .42, y), (x + w * .40 + lean * sh * .8, y - h * (sh - .03))]; E = [(x + w, y), (x + w * .94 + lean * sh * .8, y - h * (sh + .02))]
    for (p, q), (u, v), t0, t1 in ((L, A, .80, .42), (A, B, .55, .22), (B, E, .26, .04)):
        c.shape([p, q, v, u], tone(cols, (t0 + t1) / 2), k=k); c.shape([q, top, v], tone(cols, t0 + .14), k=k)
        for _ in range(int(h * w * .16 * n)): a, b = r.rand(), r.rand(); X0 = p[0] + (u[0] - p[0]) * a; X1 = q[0] + (v[0] - q[0]) * a; Y0 = y; Y1 = q[1] + (v[1] - q[1]) * a; X, Y = X0 + (X1 - X0) * b, Y0 + (Y1 - Y0) * b; dab(c, X, Y, math.atan2(Y1 - Y0, X1 - X0) + r.uniform(-.05, .05), r.uniform(9, 24), r.uniform(.4, .5 + w * .09), tone(cols, t0 + (t1 - t0) * a + .36 * (b - .45) + .10 * sin(b * 7 + a * 5 + seed) + r.uniform(-.05, .05)), 0, k)
        for _ in range(int(w * 2 * n)): a, b = r.rand(), r.rand(); X = q[0] + (v[0] - q[0]) * a; Y = q[1] + (v[1] - q[1]) * a; dab(c, X, Y, math.atan2(top[1] - Y, top[0] - X), math.hypot(top[1] - Y, top[0] - X) * .8, .4, tone(cols, t0 + .15 + r.uniform(-.15, .15)), 0, k)
    [dab(c, p[0], p[1], math.atan2(q[1] - p[1], q[0] - p[0]), math.hypot(q[1] - p[1], q[0] - p[0]), .34, tone(cols, 1.), 0, k * .75) for p, q in (A, L, B)]; [dab(c, p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t, math.atan2(q[1] - p[1], q[0] - p[0]), h * .16, w * .07 + .2, C('ffffff'), 0, .6 * k) for p, q, t in ((L[0], L[1], .55), (A[0], A[1], .25))]; glow and c.glow(top[0], top[1], w * .9, cols[-1], .5 * k)
def spire(c, x, y, tiers, w, cols, roof, win, seed, k=1.):                    # a tower of glass: storeys under swept roofs, windows lit
    r = R_(seed)
    for i in range(tiers):
        W_ = w * (1 - .085 * i); hh = w * 1.12; y0 = y - i * hh * 1.36; c.shape([(x - W_ * .72, y0), (x - W_ * .70, y0 - hh), (x + W_ * .70, y0 - hh), (x + W_ * .72, y0)], cols[1], k=k); [dab(c, x + u * W_ * .68, y0 - .5, -PI / 2, hh * r.uniform(.5, 1), W_ * .06 + .2, tone(cols, .62 - .42 * u + r.uniform(-.12, .12)), 0, k) for u in np.linspace(-1, 1, int(W_ * 2.2))]; n = max(2, int(W_ / 2.6))
        for a in range(n):
            for b in (0, 1):
                X = x + ((a + .5) / n - .5) * W_ * 1.2; Y = y0 - hh * (.28 + .42 * b)
                if r.rand() < .8: z = C(win[r.randint(len(win))]); c.glow(X, Y, 1.8, z, .22 * k); c.shape([(X - .75, Y - 1.15), (X + .75, Y - 1.15), (X + .75, Y + 1.15), (X - .75, Y + 1.15)], z, k=k)
        R0 = W_ * 1.22; yr = y0 - hh * .98; P = [(x - R0, yr + W_ * .02 - W_ * .16), (x - R0 * .55, yr + W_ * .10), (x, yr + W_ * .14), (x + R0 * .55, yr + W_ * .10), (x + R0, yr - W_ * .14), (x + W_ * .60, yr - W_ * .40), (x - W_ * .60, yr - W_ * .40)]; c.shape(P, roof[0], k=k); [dab(c, x + u * W_ * .56, yr - W_ * .40, PI / 2 - u * -.95 * -1 if False else math.atan2(W_ * .5, u * W_ * .62), W_ * .52, W_ * .05 + .18, tone(roof, .66 - .4 * u + r.uniform(-.15, .15)), 0, k) for u in np.linspace(-1, 1, int(W_ * 2.4))]; dab(c, x - R0, yr - W_ * .14, .16, R0 * 1.0, .4, C(roof[-1]), W_ * .05, k)
    yt = y - tiers * w * 1.12 * 1.36 + w * .5; gem(c, x, yt, w * 2.1, w * .26, roof[1:] + ('ffffff',), seed, k=k)
def glass():
    c = Canvas(W, H); c.sky((0, '120a3c'), (.25, '2c1462'), (.48, '5a2484'), (.68, '9a3a86'), (.86, 'e0607a'), (1, 'ffa860')); r = R_(3)
    for i in range(170): x, y = r.uniform(0, W), r.uniform(0, 170); q = r.choice([.25, .35, .6], p=[.6, .32, .08]); c.ball(x, y, q, q, ramp('9090e0', 'ffffff')); q > .5 and c.glow(x, y, 2.4, 'c0b0ff', .6)
    for i in range(4):                                                        # curtains of light: upright strokes side by side
        for x in np.arange(-6, 168, .9): y = 26 + i * 17 + 11 * sin(x * .045 + i * 1.6) + 4 * sin(x * .13 + i); c.stroke([(x, y + 7), (x + 1, y - 9 - 7 * r.rand())], lambda t: .75 * (1 - t), ('50f0d0', '70c0ff', 'b080ff', 'ff90e0')[i], 0, k=.16)
    c.glow(118, 52, 44, 'a090ff', .5); c.ball(118, 52, 17, 17, ramp('6a58b8', 'b8a8f4', 'f0e8ff', 'ffffff')); [dab(c, 118 + a * 15, 52 + b * 15, r.uniform(0, 6), r.uniform(2, 5), .8, tone(('8a78d0', 'b8a8f4', 'e0d8ff', 'ffffff'), .62 - .30 * (a + b) + r.uniform(-.10, .06)), .5, .5) for a, b in r.uniform(-1, 1, (230, 2)) if a * a + b * b < .95]
    smoke(c, [(10, 128, 20), (44, 136, 18), (150, 120, 22), (120, 138, 16)], ('4a2478', '8a3c90', 'd870a0', 'ffc0b0'), 8, .7, -.5, -.5)
    FAR = ('4a2c80', '6a3f98', '9058b0', 'c088cc'); W1 = ('ffd890', 'ffb0c0', 'c8a0f0')
    for i in range(9): spire(c, 6 + i * 19 + r.uniform(-4, 4), 262, r.randint(5, 9), r.uniform(5, 7), FAR, ('54308a', '8450a8', 'c088d0', 'f0c0e8'), W1, i, .85)
    mist(c, 'b04a88', 110, 330, .05, .68, 4)
    for x, y, t, w, z in ((26, 306, 9, 12, 1), (88, 320, 10, 13.5, 2), (142, 300, 8, 11.5, 3)): spire(c, x, y, t, w, ('1c0f52', '382088', '6a44c8', 'b490ff'), ('200c50', '5a2ca0', 'a868f0', 'f0c8ff'), ('ffe08a', '80f4ff', 'ff9ad8', 'fff4d0'), z)
    mist(c, '7a2c80', 180, 330, .0, .5, 5); CR = ('140a3c', '3a1c86', '7a48dc', 'b98cff', 'f4e0ff')
    for x, y, h, w, l in ((8, 334, 150, 12, -9), (30, 336, 84, 9, 6), (152, 334, 172, 14, 8), (128, 336, 92, 9, -7), (72, 336, 52, 8, -4), (90, 338, 40, 7, 5), (108, 338, 58, 7, 3)): gem(c, x, y, h, w, CR, int(x + h), l)
    for x, h, w, l in ((18, 44, 5, 2), (34, 26, 4, -1), (66, 34, 4.5, 2), (92, 54, 6, -3), (146, 38, 5, 2), (156, 24, 4, 0)): gem(c, x, -3, -h, w, CR, int(x + h), l)
    for i in range(70): x, y = r.uniform(0, W), r.uniform(0, 320); c.ball(x, y, .4, .4, ramp('ffc0f0', 'ffffff'))
    return c
def maple(c, x, y, h, w, lean, cols, LF, seed, k=1., spread=1.):              # a tree: painted bark, then its leaves in cushions from the back to the front
    r = R_(seed); tips = []; limbs = []
    def limb(x, y, a, l, w, d):
        X, Y = x + cos(a) * l, y + sin(a) * l; mx, my = (x + X) / 2 + r.uniform(-1, 1) * l * .16, (y + Y) / 2 + r.uniform(-1, 1) * l * .12; limbs.append(([(x, y), (mx, my), (X, Y)], w))
        if d <= 1: tips.append((X, Y))
        if d == 0: return
        for s in (-1, 1): limb(X, Y, a + s * r.uniform(.35, .8), l * r.uniform(.6, .82), w * .6, d - 1)
    limb(x, y, -PI / 2 + lean, h, w, 3); tips.sort(key=lambda q: -q[1]); T = [(X + r.uniform(-3, 3), Y + r.uniform(-3, 3)) for X, Y in tips]
    for X, Y in T[::2]: leaves(c, X, Y + 3, h * .30 * spread, h * .20 * spread, int(95 * k), (LF[0], LF[0], LF[1]), seed + int(X), k=k)
    for P, q in limbs: bark(c, P, q, cols, seed + int(P[0][0]), dens=1.5, k=k) if q > 1.4 else c.stroke(P, lambda t, q=q: q * (1 - .5 * t), ramp(cols[1], cols[2]), .7, k=k)
    for X, Y in T: leaves(c, X, Y, h * .27 * spread, h * .18 * spread, int(120 * k), LF, seed + int(X * 3 + Y), k=k)
def ash():
    c = Canvas(W, H); c.sky((0, '161c34'), (.3, '2e3454'), (.52, '5c4c6c'), (.72, '96606a'), (.88, 'd08058'), (1, 'f0a050')); r = R_(12); c.glow(48, 74, 58, 'ffc0a0', .42); c.ball(48, 74, 24, 24, ramp('c89080', 'ffd8c0', 'fff8ec')); [dab(c, 48 + a * 22, 74 + b * 22, r.uniform(0, 6), r.uniform(2, 6), .9, tone(('d0a090', 'eec8b0', 'ffe8d4', 'ffffff'), .66 - .28 * (a + b) + r.uniform(-.12, .06)), .6, .5) for a, b in r.uniform(-1, 1, (330, 2)) if a * a + b * b < .95]
    smoke(c, [(20, 100, 17), (52, 106, 20), (90, 98, 14)], ('5a4a68', '9a7080', 'e8a890', 'ffe0c8'), 5, .85, .3, -.7); smoke(c, [(128, 62, 18), (154, 54, 20), (104, 70, 10)], ('3e3c5c', '6c5a78', 'b08890', 'f0c0b0'), 6, .75, .6, -.4)
    ridge(c, [(-6, 186), (22, 160), (40, 146), (58, 134), (70, 140), (92, 168), (120, 184), (168, 176)], 330, ('4a4866', '6c6684', '9890a4', 'd8c8cc', 'fff0ec'), 31, .95); mist(c, 'b07a78', 150, 300, .1, .72, 6)
    ridge(c, [(-6, 214), (30, 206), (70, 216), (104, 196), (132, 186), (168, 204)], 330, ('2c2a44', '464060', '6e6078', 'a88a90', 'e0b8a8'), 32); mist(c, 'c08068', 200, 320, .0, .55, 7)
    LB = (('4a2438', '7a3c48', 'b86a60', 'e8a488'),) ; maple(c, 128, 250, 30, 4, .12, ('2a2638', '4a4256', '7a6a78'), ('5a2c3c', '94484c', 'd07860', 'ffc0a0'), 3, .85); maple(c, 16, 262, 26, 3.4, -.1, ('2a2638', '4a4256', '7a6a78'), ('5a2c3c', '94484c', 'd07860', 'ffc0a0'), 5, .85); mist(c, 'b87468', 210, 325, .0, .45, 8)
    RD = ('2a080c', '6a1418', 'b82c20', 'f05c34', 'ffb080'); x, y = 82, 280                                      # the gate, plank by plank
    for s in (-1, 1): bark(c, [(x + s * 18, y + 48), (x + s * 17.4, y + 10), (x + s * 16.4, y - 26)], 2.7, RD, 70 + s, dens=2.2)
    bark(c, [(x - 23, y - 14.6), (x, y - 14), (x + 23, y - 14.6)], 1.9, RD, 75, dens=2.6); bark(c, [(x - 31, y - 32), (x - 14, y - 27.6), (x, y - 26.8), (x + 14, y - 27.6), (x + 31, y - 32)], 3., RD, 76, dens=2.6); c.stroke([(x - 32, y - 35.4), (x - 14, y - 30.6), (x, y - 29.8), (x + 14, y - 30.6), (x + 32, y - 35.4)], 1.3, ramp('2a1c28', '5a4454', '2a1c28'), .8); bark(c, [(x, y - 26), (x, y - 15)], 2., RD, 77, dens=3); c.stroke([(x - 15, y - 10), (x, y - 5.6), (x + 15, y - 10)], 1., ramp('c8a868', 'fff0c0', 'c8a868'), .8, tex=lambda t, v, w: 1 - .35 * ((t * 26 + v) % 1 < .4)); [c.shape([(x + q, y - 7.6 + abs(q) * -.12), (x + q + 1.8, y - 7.6), (x + q + .6, y - 4.8), (x + q + 2.6, y - 2.4), (x + q + 1, y - .4), (x + q - .4, y - 4)], 'fff8f0') for q in (-9, -1, 7)]
    BK = ('0c0a12', '1e1a28', '3e3444', '6a5864', 'a48c90'); RF = ('4a0c18', '9a1c20', 'e04428', 'ff8c48', 'ffd890')
    maple(c, 146, 334, 58, 8, -.2, BK, RF, 21, spread=.92); maple(c, 4, 338, 60, 7.4, .2, BK, RF, 27, spread=.92)
    ST = ('16141e', '3a3844', '6c6870', 'a8a09c', 'e8dcd0')                   # a stone lantern
    x, y = 46, 322; bark(c, [(x, y), (x, y - 20)], 2.8, ST, 81, dens=2.4); [c.shape(P, ramp(ST[4], ST[2], ST[0]), grad=((x - 8, y - 40), (x + 9, y - 18))) for P in ([(x - 7, y - 20), (x + 7, y - 20), (x + 5, y - 23), (x - 5, y - 23)], [(x - 5, y - 23), (x + 5, y - 23), (x + 5, y - 31), (x - 5, y - 31)], [(x - 10, y - 30), (x - 6, y - 32), (x, y - 38), (x + 6, y - 32), (x + 10, y - 30), (x + 6, y - 29.6), (x - 6, y - 29.6)])]; [dab(c, x + a * 9, y - 31 - (1 - abs(a)) * 5 * b, .3 * a, 3, .5, tone(ST, .8 - .5 * a - .3 * (1 - b) + r.uniform(-.1, .1))) for a, b in zip(r.uniform(-1, .7, 60), r.rand(60))]; c.glow(x, y - 27, 13, 'ff9a40', .75); c.shape([(x - 3, y - 24.4), (x + 3, y - 24.4), (x + 3, y - 29.4), (x - 3, y - 29.4)], ramp('fffbd0', 'ffb040'), grad=((x, y - 27), (x + 4, y - 23))); [c.stroke([(x + q, y - 29.6), (x + q, y - 24.2)], .32, '2a1c20', 0) for q in (-1, 1)]
    for x, y in ((34, 178), (122, 146), (102, 214)):                          # paper lanterns in the branches
        c.stroke([(x, y - 14), (x, y - 5)], .35, '1a1218', 0); c.glow(x, y, 15, 'ff8830', .6); c.ball(x, y, 4.6, 5.4, ramp('a02c14', 'ff8a30', 'ffd070', 'fffbe0'), lx=-.2, ly=-.2); [c.stroke([(x - 4.6 * cos(q), y + 5.4 * sin(q)), (x, y + 5.4 * sin(q) + .6), (x + 4.6 * cos(q), y + 5.4 * sin(q))], .22, 'a03418', 0, k=.7) for q in (-.8, -.4, 0, .4, .8)]; c.stroke([(x - 2.4, y - 5.2), (x + 2.4, y - 5.2)], .9, '2a1418', .4); c.stroke([(x - 2.4, y + 5.2), (x + 2.4, y + 5.2)], .9, '2a1418', .4); c.stroke([(x, y + 6), (x, y + 10)], .5, 'e04828', 0)
    for i in range(150): x, y = r.uniform(0, W), r.uniform(20, H); dab(c, x, y, r.uniform(0, 6.3), r.uniform(1.2, 2.8), r.uniform(.3, .7), tone(RF if i % 3 == 0 else ('8a7c88', 'd0c4c8', 'ffffff'), r.uniform(.4, 1)), .4, .9)
    return c
BACK = [roots, forge, glass, ash, crown]
CALM = (('06161c', .42, .16), ('16080a', .40, .16), ('0e0624', .42, .16), ('140f1c', .38, .16), ('0c0510', .40, .14))      # (tint, light, haze). the author, 2026-12-23: "too noisy and bright": it stays dark and quiet, so the pearl and the pieces are what you see
def one(i):
    a = BACK[i]().done(.2)[:, 16:144]; k, h = CALM[i][1:]; L = a.mean(2); soft = np.dstack([blur(a[..., q], 1.1) for q in range(3)]); a = a * .35 + soft * .65      # the brushwork melts together; the big shapes keep their form
    m = a.mean(2, keepdims=True); a = a * np.minimum(1, (70 + (m - 70) * .5) / np.maximum(m, 1)) ** (m > 70)      # lamps, moons and fire held down
    return a * k * (1 - h) * 1.12 + C(CALM[i][0]) * h      # 128 wide: it stands still from side to side
if __name__ == '__main__':
    import sys
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(5) as ex: Q = list(ex.map(one, range(5)))
    for i, a in enumerate(Q): indexed(a, '../paintings/back%d' % i, 250)
    if len(sys.argv) > 1: Image.fromarray(np.hstack(Q).clip(0, 255).astype(np.uint8)).resize((1600, 640), Image.LANCZOS).save(sys.argv[1])
