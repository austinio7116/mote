"""the twenty-one places.  blender -b --factory-startup -P scenes.py -- 6,5 384 48   (numbers from 0, size, samples)"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from plants import *
A_ = [(14, 104), (34, 108), (56, 104), (78, 108), (100, 101), (111, 88), (89, 86), (65, 89), (42, 83), (62, 73)]; B_ = [(64, 108), (88, 105), (110, 97), (94, 86), (70, 91), (46, 97), (21, 92), (31, 79), (55, 79), (78, 73)]; mir = lambda L: [(128 - x, y) for x, y in L]; C_ = mir(A_); D_ = mir(B_)
NODES = [A_, D_, B_, C_, A_, C_, B_, A_, D_, C_, B_, D_, A_, C_, B_, D_, A_, C_, B_, D_, A_]
import re
NODES = [[(int(a), int(b)) for a, b in re.findall(r'\{ (\d+), (\d+) \}', l)] for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../src/nodes.h')) if l.startswith(' {')]
def at(h, px, y): return np.array([rays(px, 0)[0] * y, y, float(h(np.array([rays(px, 0)[0] * y]), np.array([float(y)]))[0])])      # a spot on the ground y metres off, above pixel column px
def earth(cols, road_c, rough=1., rock=None, scale=.05):
    """a colour for the ground: cols from hollow to crest, mottled; bare rock on steep parts; the road"""
    def f(X, Y, Z, st, r):
        t = .5 + .9 * fbm(X * scale, Y * scale, 0, 5, .55, 4) + .55 * fbm(X * .7, Y * .7, 0, 3, .5, 9) * rough; c = ramp(np.clip(t, 0, 1), cols)
        if rock is not None: c = mix(c, rock, ss(.18, .42, st + .10 * fbm(X * .1, Y * .1, 0, 4, .5, 2)))
        q = np.asarray(road_c, float) * (1 + .28 * fbm(X * 1.6, Y * 1.6, 0, 4, .6, 7))[..., None]; return mix(c, q, r)
    return f
def verge(rd, n, seed, O, size=(.7, 1.2), h=None, y1=90, side=.62):
    """little stones along the road's edge"""
    P = rd.pts; r = rnd(seed); i = r.integers(1, len(P) - 1, n); T = nrm(P[i] - P[i - 1]); k = r.choice([-1, 1], n) * rd.w * r.uniform(.92, 1.3, n); x = P[i, 0] - T[:, 1] * k; y = P[i, 1] + T[:, 0] * k; scatter(O, np.stack([x, y, h(x, y) - .05], -1), r.uniform(*size, n), None, seed)
def stepping(z, nodes, c, seed=3, r_=1.15, c2=None):
    Q = curve(nodes); T = np.stack([rays(Q[:, 0], Q[:, 1])[0], np.ones(len(Q)), -rays(Q[:, 0], Q[:, 1])[1]], -1); W = T * ((EYE - z) / T[:, 2])[:, None]; W[:, 2] = z; o = [stone(seed + i, c, (1, .9, .34), c2, .16) for i in range(4)]; O = [s.make('st%d' % i, 0) for i, s in enumerate(o)]; L = 0; P = [W[0]]
    for a, b in zip(W, W[1:]):
        L += np.linalg.norm(b - a)
        if L > 2.5: P.append(b); L = 0
    r = rnd(seed); scatter(O, np.array(P) + (0, 0, .05), r.uniform(.85, 1.15, len(P)) * r_, None, seed)
P = {}
def place(i):
    def f(g): P[i] = g; return g
    return f
@place(5)
def kashmir():
    begin(dict(k=.00022, near=(176, 200, 236), sun=(255, 226, 204), h=700., dirx=.4, wave=.10)); S = sky([(0, (246, 226, 214)), (5, (206, 220, 240)), (16, (120, 172, 232)), (45, (44, 100, 196)), (90, (24, 60, 150))], (62, 26), ((255, 230, 200), .35, 22.), None, dict(cov=.44, base=900, top=1500, scale=1100, lit=(255, 250, 244), dark=(150, 160, 200), at=3, gain=1.8)); sun(S, (255, 226, 190), 4.2)
    def h(X, Y): m = ss(700, 2400, Y); r = ridge(X / 1250, Y / 1250, 8, .5, 6); f = ss(330, 640, Y) * (30 + 60 * ridge(X / 420, Y / 420, 6, .5, 3)); shore = ss(190, 250, Y + 14 * fbm(X / 40, Y / 40, 0, 3, .5, 2)) * 3 - 3.2; return shore + f + m * (r * 1150 + 60)
    def col(X, Y, Z, st, r): g = ramp(np.clip(.5 + fbm(X / 40, Y / 40, 0, 4, .5, 5), 0, 1), [(0, (52, 82, 50)), (1, (116, 132, 66))]); rk = ramp(np.clip(.5 + fbm(X / 90, Y / 90, Z / 60, 6, .6, 5), 0, 1), [(0, (74, 72, 96)), (1, (150, 138, 142))]); c = mix(g, rk, ss(60, 190, Z + 60 * fbm(X / 90, Y / 90, 0, 4, .5, 8))); sn = ss(190, 330, Z + 120 * fbm(X / 120, Y / 120, 0, 5, .55, 1)) * ss(.62, .34, st); return mix(c, (246, 249, 255), sn)
    ground(h, col, mat=3, nu=900, nv=1000); water(0, (10, 44, 66)); stepping(.0, NODES[5], (206, 186, 160), c2=(232, 216, 190))
    pop = [cypress(s, 14, ((198, 116, 30), (228, 156, 42), (240, 186, 66)), .10).make('pop', 0) for s in (1, 2, 3)]; chin = [broad(s, 13, ((196, 74, 26), (226, 110, 32), (240, 150, 48)), n=4200).make('ch', 0) for s in (4, 5)]; r = rnd(1); x = np.r_[np.linspace(-110, -30, 16), np.linspace(66, 130, 13)] + r.normal(0, 2, 29); y = 246 + r.uniform(-6, 14, 29); scatter(pop, np.stack([x, y, h(x, y) - .3], -1), r.uniform(.9, 1.5, 29), None, 2); x = r.uniform(-140, 150, 40); y = r.uniform(256, 300, 40); scatter(chin, np.stack([x, y, h(x, y) - .4], -1), r.uniform(.8, 1.3, 40), None, 3)
    def boat(c, L=17):
        s = Shape(); w = (126, 74, 44); s.box(0, 0, .1, L, 4.2, 1.1, (92, 52, 36), top=1.06); s.box(0, 0, 1.2, L * .82, 3.6, 2.3, w); [s.box(-L * .41 + (i + .5) * L * .82 / 7, -1.84, 1.75, 1.1, .1, 1.2, (255, 214, 130), mat=4 if i % 3 == 1 else 0) for i in range(7)]; s.box(0, 0, 3.5, L * .9, 4.6, .25, c); s.box(-L * .1, 0, 3.75, L * .5, 3., 1.5, w); s.roof(-L * .1, 0, 5.2, L * .5, 3, 1., c); [s.box(k * L * .43, -1.9, 1.2, .2, .2, 2.4, (240, 214, 170)) for k in (-1, 1)]; return s
    boat((206, 60, 44)).make().location = (38, 128, -.1); boat((44, 120, 140), 14).make().location = (62, 165, -.1)
    sh = Shape(); t = np.linspace(-1, 1, 15); v = []; 
    for k in t: w = .75 * (1 - abs(k) ** 2.4); z = .25 + .75 * abs(k) ** 3; v += [(k * 4, -w, z + .3), (k * 4, 0, z - .15), (k * 4, w, z + .3)]
    sh.add(v, [(i * 3 + j, i * 3 + 3 + j, i * 3 + 4 + j, i * 3 + 1 + j) for i in range(14) for j in range(2)], (150, 90, 50)); [sh.tube([(k, -.4, 1.2), (k, .4, 1.2)], .04, (120, 80, 50)) for k in (-1, 1)]; sh.box(-.6, 0, 1.9, 2.4, 1.5, .15, (230, 80, 90)); [sh.box(-.6 + a, b, .3, .08, .08, 1.7, (230, 210, 170)) for a in (-1.1, 1.1) for b in (-.6, .6)]; o = sh.make(); o.location = (-17, 62, 0); o.rotation_euler = (0, 0, .35)
    pad = Shape(); r = rnd(7)
    for i in range(26): a = r.uniform(0, TAU); q = r.random() ** .5 * 2.; R = r.uniform(.22, .42); n = 12; e = np.linspace(.3, TAU - .1, n); pad.add(np.vstack([[math.cos(a) * q, math.sin(a) * q, .03], np.stack([math.cos(a) * q + R * np.cos(e), math.sin(a) * q + R * np.sin(e), .03 + 0 * e], -1)]), [(0, j, j + 1) for j in range(1, n)], np.array((64, 134, 66)) * r.uniform(.8, 1.3), 0, 0)
    for i in range(3): a = r.uniform(0, TAU); q = r.random() * 1.8; [pad.leaves(np.array([[math.cos(a) * q, math.sin(a) * q, .22]] * 9) + r.normal(0, .08, (9, 3)), .26, ((255, 150, 190), (255, 206, 224)), None, i, 0)]
    pad = pad.make('pad', 0); rd = NODES[5]; Q = curve(rd); q = spread(300, 5, 13, 90); px = 64 + q[:, 0] / q[:, 1] * FP; py = HZ + EYE / q[:, 1] * FP; keep = np.sqrt(((px[:, None] - Q[None, :, 0]) ** 2 + ((py[:, None] - Q[None, :, 1]) * 1.6) ** 2).min(1)) > 8; keep &= fbm(q[:, 0] / 12, q[:, 1] / 18, 0, 2, .5, 3) > .20; scatter([pad], q[keep], 1., None, 1)
@place(6)
def ceylon():
    begin(dict(k=.0011, near=(58, 88, 150), sun=(120, 160, 220), h=60., dirx=.2, wave=.2)); MO = (12.5, 13.)
    def ex(C, D, A, E, g):
        r = rnd(4); n = 900; a = r.uniform(-34, 34, n); e = 4 + 40 * r.random(n) ** .8; b = r.random(n) ** 5; H_, W_ = A.shape; k = W_ / 360; ix = (((a + 90) % 360) * k).astype(int); iy = ((90 - e) * k).astype(int)
        for dy in range(-1, 2):
            for dx in range(-1, 2): C[iy + dy, ix + dx] += (np.array([.8, .9, 1.2])[None] * (b * 3.2 + .10)[:, None]) * (1 if dx == dy == 0 else .45)
        q = np.abs((A * .8 + E * .6) - 2 + 5 * fbm(A * .08, E * .08, 0, 4, .5, 3)); C += lin((110, 120, 200)) * (np.exp(-(q / 7) ** 2) * (.30 + .5 * fbm(A * .22, E * .22, 0, 5, .6, 6)) * ss(2, 12, E))[..., None]; return C
    def moon(C, D, A, E, g): m = ss(3.7, 3.35, g); t = 1 - .34 * ss(.0, .25, fbm(A * .33, E * .33, 0, 3, .5, 12)); return C * (1 - m[..., None]) + (lin((255, 250, 226)) * 1.15)[None, None] * (m * t)[..., None]
    S = sky([(0, (86, 124, 186)), (5, (52, 86, 160)), (18, (26, 44, 118)), (45, (12, 18, 70)), (90, (8, 10, 44))], MO, ((150, 190, 255), .42, 9.), moon, dict(cov=.34, base=900, top=1200, scale=700, lit=(150, 180, 240), dark=(36, 54, 120), at=5, gain=1.6, k=.6), ex); sun(S, (170, 200, 255), 4.2, 2)
    hill = lambda X, Y: 26 * np.exp(-((X - 60) / 70) ** 2 - ((Y - 290) / 90) ** 2) + 20 * np.exp(-((X + 95) / 60) ** 2 - ((Y - 240) / 70) ** 2) + 30 * np.exp(-((X + 10) / 110) ** 2 - ((Y - 430) / 110) ** 2)
    def base(X, Y): return .9 * fbm(X / 26, Y / 26, 0, 3, .5, 3) + ss(110, 200, Y) * 1.5 + hill(X, Y) + ss(560, 1500, Y) * (260 * ridge(X / 900, Y / 900, 6, .5, 9)) + 110 * np.exp(-((X - 330) / 190) ** 2 - ((Y - 1500) / 200) ** 2)
    rd = road_of(base, NODES[6], 1.7); 
    def h(X, Y): z = base(X, Y); t = ss(120, 160, Y) * ss(700, 520, Y); w = 1.5; q = z / w; q2 = np.floor(q) + ss(.55, .95, q - np.floor(q)); d = rd.dist(X, Y); return z * (1 - t) + q2 * w * t - .25 * ss(2, 1.2, d)
    def col(X, Y, Z, st, r):
        g = ramp(np.clip(.5 + fbm(X / 9, Y / 9, 0, 5, .55, 5), 0, 1), [(0, (24, 66, 46)), (.6, (52, 106, 58)), (1, (94, 140, 70))]); z = base(X, Y) / 1.5; t = z - np.floor(z); tea = ss(130, 170, Y) * ss(700, 560, Y); c = mix(g, mix((34, 92, 52), (96, 152, 70), ss(.3, .9, t)), tea); return mix(c, np.array((255, 246, 226.)) * (1 + .2 * fbm(X * 1.5, Y * 1.5, 0, 4, .6, 7))[..., None], r)
    ground(h, col, rd, 7, 900, 1000)
    gr = [grass(s, ((58, 104, 60), (84, 134, 70), (120, 160, 86)), .6).make('g', 0) for s in range(5)]; off = lambda k: (lambda x, y: rd.dist(x, y) > k); scatter(gr, spread(9000, 3, 14, 110, .6, off(1.7), h), rnd(3).uniform(.8, 1.5, len(spread(9000, 3, 14, 110, .6, off(1.7), h))), None, 4)
    bs = [bush(s, 1., ((34, 80, 50), (54, 108, 58), (82, 134, 70))).make('b', 0) for s in range(4)]; q = spread(420, 8, 15, 130, .62, lambda x, y: (rd.dist(x, y) > 4) * (fbm(x / 10, y / 10, 0, 3, .5, 4) > .05), h); scatter(bs, q, rnd(2).uniform(.6, 1.5, len(q)), None, 2)
    st_ = [stone(s, (150, 150, 166)).make('s', 0) for s in range(4)]; verge(rd, 260, 5, st_, (.16, .42), h)
    # frangipani, orchids and lamps along the way
    fl = [flower(s, ((255, 236, 246), (255, 190, 214)), size=.14).make('f', 0) for s in range(3)]; q = spread(500, 12, 14, 70, .6, lambda x, y: (rd.dist(x, y) > 2.2) * (fbm(x / 6, y / 6, 0, 3, .5, 14) > .12), h); scatter(fl, q, 1.2, None, 6)
    for i, (px, y, H, l) in enumerate(((3, 34, 15, .16), (12, 48, 17, .22), (118, 36, 16, .2), (127, 30, 12, .15), (104, 66, 15, .2), (25, 80, 14, .2))): o = palm(i + 3, H, l * (1 if px < 64 else 1)).make(); p = at(h, px, y); o.location = p; o.rotation_euler = (0, 0, i * 2.1)
    # the white dagoba, its gold spire, lamps at its foot
    d = Shape(); w = (236, 234, 230); R = 15
    for k in range(3): d.turn([(R * 1.28 - k * 1.1, k * 1.), (R * 1.28 - k * 1.1, k * 1. + .95), (R * 1.0, k * 1. + 1.)], w, n=48, smooth=0)
    t = np.linspace(0, math.pi / 2, 18); d.turn(np.stack([R * np.cos(t) ** .85, 3 + R * .98 * np.sin(t)], -1), w, n=56); d.box(0, 0, 3 + R * .95, 5, 5, 3.4, w); d.box(0, 0, 3 + R * .95 + 3.4, 5.8, 5.8, .5, (220, 190, 120), mat=2); z0 = 3 + R * .95 + 3.9; d.turn([(1.9 - i * .11 + .16 * (i % 2), z0 + i * .55) for i in range(15)] + [(.12, z0 + 10.5), (0, z0 + 11)], (255, 206, 96), n=20, mat=2); o = d.make(); p = at(h, 32, 185); o.location = p - (0, 0, 1.); 
    L = Shape(); r = rnd(8)
    for i in range(44): a = i / 44 * TAU; L.lump(p + (math.cos(a) * R * 1.32, math.sin(a) * R * 1.32, 1.2), .34, (255, 190, 90), 0, 0, 1, 4)
    for i in range(0, len(rd.pts), 34): q = rd.pts[i] + (2.4 * (-1) ** (i // 34), 0, .5); q[2] = h(q[:1], q[1:2])[0] + .35; L.lump(q, .16, (255, 184, 84), 0, 0, 1, 4); lamp(q + (0, 0, .5), (255, 170, 80), 26, .2)
    L.make(); [lamp(p + (math.cos(a) * R * 1.7, math.sin(a) * R * 1.7, 2), (255, 176, 90), 2600, .5) for a in (-2.6, -1.9, -1.2, -.5)]
@place(9)
def ise():
    begin(dict(k=.00055, near=(214, 206, 236), sun=(255, 214, 204), h=160., dirx=.03, wave=.30)); S = sky([(0, (255, 214, 190)), (3, (255, 190, 190)), (9, (236, 176, 214)), (20, (170, 160, 226)), (45, (104, 120, 206)), (90, (70, 84, 170))], (2., 4.2), ((255, 214, 160), .8, 11.), ((255, 246, 214), 1.75, 5), dict(cov=.42, base=1100, top=1500, scale=1300, lit=(255, 214, 196), dark=(170, 130, 190), at=8, gain=1.7)); sun(S, (255, 190, 140), 3., 1.5)
    isl = [(-560, 1500, 240, 70), (-300, 1900, 200, 90), (420, 1300, 190, 85), (700, 1700, 260, 120), (180, 2500, 260, 90)]
    def h(X, Y): z = np.full(X.shape, -6.); [np.maximum(z, -6 + b * 1.35 * np.exp(-((X - x) / a) ** 2 - ((Y - y) / a / .8) ** 2) * (.7 + .8 * ridge(X / 300, Y / 300, 6, .5, 2)), out=z) for x, y, a, b in isl]; return z
    ground(h, lambda X, Y, Z, st, r: mix(ramp(np.clip(.5 + fbm(X / 30, Y / 30, 0, 5, .55, 5), 0, 1), [(0, (30, 62, 60)), (1, (74, 108, 76))]), (126, 108, 110), ss(4, 0, Z)), mat=3); water(0, (24, 58, 92)); stepping(0, NODES[9], (214, 200, 196), c2=(240, 230, 220))
    s = Shape(); R_ = (222, 52, 34); K = (44, 34, 46); H_ = 15.; W_ = 5.6      # the great gate
    for k in (-1, 1): s.tube([(k * W_ * 1.10, 0, -2), (k * W_, 0, H_ * .5), (k * W_ * .94, 0, H_ * .93)], (.85, .78, .70), R_, 20); [s.tube([(k * W_ * 1.10, f * 3.4, -2), (k * W_ * 1.02, f * 2.9, H_ * .46)], .42, R_, 14) for f in (-1, 1)]; [s.box(k * W_ * 1.05, 0, z, .5, 8, .7, R_) for z in (2., 5.6)]; s.turn([(1.1, 0), (1.1, 1.3), (.9, 1.3)], K, (k * W_ * 1.09, 0, -.3), 20)
    s.box(0, 0, H_ * .70, W_ * 2.9, .8, 1.0, R_); s.box(0, 0, H_ * .74, 1.3, .5, 2.6, (240, 200, 110), mat=2); t = np.linspace(-1, 1, 17)
    for a, b, d, c, z0 in ((9.2, 1., 1.3, R_, H_ * .92), (9.8, .75, 2.2, K, H_ * .985)):
        for u, v in zip(t, t[1:]): z = lambda q: z0 + 1.1 * abs(q) ** 2.2; vv = [(q * a, e * d / 2, z(q) + f * b) for q in (u, v) for e in (-1, 1) for f in (0, 1)]; s.add(vv, [(0, 4, 5, 1), (2, 3, 7, 6), (1, 5, 7, 3), (0, 2, 6, 4), (0, 1, 3, 2), (4, 6, 7, 5)], c, 0, 0)
    o = s.make(); o.location = (-27, 88, 0); o.rotation_euler = (0, 0, .18)
    rk = lambda s_, r_, c=(112, 98, 106), c2=(150, 134, 128): stone(s_, c, r_, c2, .42); f = Shape(); f.join(rk(3, (9, 6, 12)), (40, 96, -1.)); f.join(rk(8, (4.6, 4, 6.4)), (57, 97, -1)); T = np.linspace(0, 1, 14)      # the wedded rocks and their rope
    for j in range(3): f.tube(np.stack([44 + 10 * T, 94 + 0 * T, 9.6 - 4 * T - 1.9 * np.sin(T * math.pi) + .3 * j], -1), .26, (236, 212, 160), 7)
    [f.box(45 + 2 * i, 93.6, 9.2 - i * 1.0 - 1.4 * math.sin((i + .4) / 5 * math.pi) - .9, .5, .06, 1.0, (255, 255, 255)) for i in range(5)]
    r = rnd(6); [f.join(rk(20 + i, (r.uniform(.8, 2.4), r.uniform(.8, 2), r.uniform(.6, 1.6))), (x, y, -.2)) for i, (x, y) in enumerate(((-13.5, 24), (-15, 28), (14, 24.5), (17, 30), (12.2, 20), (-10.6, 19), (-24, 42), (28, 52), (30, 62), (50, 90), (34, 90)))]; f.make()
    def bon(seed, H): s = Shape(); r = rnd(seed); T = np.linspace(0, 1, 12); L = np.stack([H * .5 * np.sin(T * 2.6) * T, 0 * T, H * T ** .9 * .9], -1); s.tube(L, H * .05 * (1.1 - .8 * T), (96, 66, 58)); [(s.tube([L[k], L[k] + d * .6, L[k] + d], H * .018, (96, 66, 58), 5), [s.leaves(ball(1300, H * np.array([.30, .26, .055]), r, .1)[0] + L[k] + d, H * .035, ((28, 74, 58), (44, 98, 66), (74, 124, 76)), np.array([[0, 0, 1.]] * 1300), k + seed, long=2.4, spread=.6)]) for k, d in ((6, H * np.array([.34, 0, .06])), (8, H * np.array([-.36, 0, .05])), (10, H * np.array([.18, 0, .1])), (11, H * np.array([-.05, 0, .12])))]; return s
    f = Shape(); f.join(rk(31, (3.4, 2.6, 3.2)), (-17.2, 32, -.3)); f.join(rk(33, (3, 2.6, 2.4)), (17.2, 34, -.3)); f.make(); o = bon(2, 7).make(); o.location = (-18.4, 32, 2.); o = bon(5, 6).make(); o.location = (17.4, 34, 1.7); o.rotation_euler = (0, 0, 2.6); o = bon(9, 10).make(); o.location = (41, 96, 10)
    def sail(c): s = Shape(); s.box(0, 0, 0, 9, 2.4, 1.2, (90, 60, 56), top=1.15); s.tube([(0, 0, 1), (0, 0, 11)], .12, (90, 60, 56)); s.add([(-3, .2, 3), (3, .2, 3), (2.6, .2, 10.5), (-2.6, .2, 10.5)], [(0, 1, 2, 3)], c, 1, 0); return s
    [setattr(sail(c).make(), 'location', l) for c, l in (((255, 236, 220), (18, 260, 0)), ((255, 210, 200), (-20, 420, 0)), ((255, 236, 220), (70, 360, 0)))]
@place(15)
def minas():
    begin(dict(k=.00045, near=(170, 206, 240), sun=(255, 240, 214), h=260., dirx=.5, wave=.12)); S = sky([(0, (214, 236, 250)), (6, (140, 204, 248)), (20, (56, 146, 236)), (45, (22, 92, 206)), (90, (14, 60, 160))], (50, 42), ((255, 244, 220), .3, 20.), None, dict(cov=.50, base=800, top=1500, scale=1000, lit=(255, 255, 255), dark=(130, 160, 214), at=2, gain=1.9)); sun(S, (255, 238, 206), 4.6)
    dome = [(-330, 1050, 130, 330), (-130, 1300, 110, 250), (130, 900, 88, 300), (400, 1250, 150, 380), (640, 1500, 180, 330), (-640, 1500, 200, 380)]
    def base(X, Y):
        sh = ss(92, 150, Y + 16 * fbm(X / 30, Y / 30, 0, 3, .5, 6)); z = .9 * fbm(X / 22, Y / 22, 0, 4, .5, 3) + .2 - 4.4 * sh + ss(560, 700, Y) * (14 + 30 * ridge(X / 260, Y / 260, 5, .5, 4))
        for x, y, a, b in dome: q = np.sqrt(((X - x) / a) ** 2 + ((Y - y) / a) ** 2) * (1 + .16 * fbm(X / 90, Y / 90, 0, 4, .5, 5)); z = np.maximum(z, b * (1 - np.clip(q, 0, 1) ** 2.6) ** .62 * (1 + .06 * fbm(X / 40, Y / 40, 0, 5, .6, 7)) - 2)
        return z
    rd = road_of(base, NODES[15], 1.7); h = lambda X, Y: base(X, Y) - .22 * ss(2, 1.2, rd.dist(X, Y))
    def col(X, Y, Z, st, r):
        g = ramp(np.clip(.5 + fbm(X / 9, Y / 9, 0, 5, .55, 5), 0, 1), [(0, (52, 112, 44)), (.6, (96, 158, 54)), (1, (156, 194, 76))]); c = mix(g, (240, 220, 170), ss(.4, -.6, Z) * ss(300, 200, Y)); w = Y > 520; rk = ramp(np.clip(.5 + .8 * fbm(X / 26, Y / 26, Z / 110, 5, .6, 3), 0, 1), [(0, (92, 78, 92)), (.5, (148, 128, 128)), (1, (190, 170, 156))]); f = ramp(np.clip(.5 + fbm(X / 16, Y / 16, Z / 16, 5, .6, 5), 0, 1), [(0, (24, 74, 46)), (1, (84, 138, 62))]); k = ss(.46, .66, st + .28 * fbm(X / 60, Y / 60, Z / 60, 4, .5, 6)); c = np.where(w[..., None], mix(f, rk, k), c); return mix(c, np.array((232, 204, 150.)) * (1 + .25 * fbm(X * 1.5, Y * 1.5, 0, 4, .6, 7))[..., None], r)
    ground(h, col, rd, 7, 900, 1000); water(-1.5, (12, 116, 150))
    off = lambda k, n=None, s=4: (lambda x, y: (rd.dist(x, y) > k) * (h(x, y) > -.7) * (1 if n is None else fbm(x / 7, y / 7, 0, 3, .5, s) > n)); gr = [grass(s, ((96, 150, 50), (130, 178, 64), (170, 200, 90)), .6).make('g', 0) for s in range(5)]; q = spread(9000, 3, 14, 100, .6, off(1.8), h); scatter(gr, q, rnd(3).uniform(.8, 1.5, len(q)), None, 4)
    for j, c in enumerate((((255, 90, 150), (255, 160, 200)), ((255, 220, 70), (255, 240, 150)), ((250, 250, 255), (230, 220, 255)))): fl = [flower(s, c, size=.15).make('f', 0) for s in range(3)]; q = spread(900, 12 + j, 14, 75, .6, off(2.3, .02, 20 + j), h); scatter(fl, q, 1.3, None, 6)
    st_ = [stone(s, (186, 170, 160)).make('s', 0) for s in range(4)]; verge(rd, 240, 5, st_, (.16, .42), h)
    bs = [bush(s, 1., ((50, 116, 46), (80, 148, 54), (120, 176, 72))).make('b', 0) for s in range(4)]; q = spread(300, 8, 15, 95, .62, off(4, .10), h); scatter(bs, q, rnd(2).uniform(.6, 1.6, len(q)), None, 2)
    for i, (px, y, H, l) in enumerate(((5, 33, 15, .2), (14, 46, 14, .16), (0, 60, 16, .2), (122, 34, 14, .2), (112, 72, 14, .15), (126, 60, 17, .18))): o = palm(i + 9, H, l).make(); o.location = at(h, px, y); o.rotation_euler = (0, 0, i * 2.3 + 1)
    ip = [broad(s, 9, c, n=3600).make('i', 0) for s, c in ((3, ((70, 128, 48), (100, 156, 60), (130, 180, 74))), (4, ((240, 180, 40), (255, 210, 60), (255, 230, 110))), (5, ((200, 80, 170), (230, 120, 200), (246, 170, 220))))]
    p = np.array([at(h, x, y) for x, y in ((20, 92), (32, 98), (96, 96), (105, 90), (118, 98))]); scatter(ip, p, (1.1, .9, .9, 1.2, 1.1), None, 11)
    s = Shape(); s.box(0, 0, -.2, 10, 2.8, 1.4, (250, 250, 250), top=1.2); s.box(0, 0, 1.2, 10.8, 3.1, .3, (230, 70, 60)); s.box(-2, 0, 1.4, 3, 2, 1.6, (250, 240, 220)); s.tube([(0, 0, 1), (0, 0, 13)], .12, (200, 160, 110)); s.add([(.3, 0, 2.5), (5, .4, 2.6), (.3, 0, 12.6)], [(0, 1, 2)], (255, 250, 240), 1, 0); s.add([(-.3, 0, 3), (-4.4, .3, 3), (-.3, 0, 11)], [(0, 1, 2)], (255, 120, 90), 1, 0); s.make().location = (-26, 230, -1.5)
def meadow(i, base, col, road_c, g=None, n=9000, gh=.6, fl=(), bs=None, sc=(170, 160, 150), w=1.7, wet=None, k=1., nb=260, bn=.08):
    """the ground with the road laid on it, and all that grows close to us: grass, flowers, bushes, stones along the edge"""
    rd = road_of(base, NODES[i], w); h = lambda X, Y: base(X, Y) - .22 * ss(2, 1.2, rd.dist(X, Y)); dry = (lambda x, y: 1) if wet is None else (lambda x, y: h(x, y) > wet)
    def c(X, Y, Z, st, r): return mix(col(X, Y, Z, st, r), np.asarray(road_c, float) * (1 + .28 * fbm(X * 1.5, Y * 1.5, 0, 4, .6, 7))[..., None], r)
    ground(h, c, rd, 7, 900, 1000); off = lambda q, m=None, s=4, f=7.: (lambda x, y: (rd.dist(x, y) > q) * dry(x, y) * (1 if m is None else fbm(x / f, y / f, 0, 3, .5, s) > m))
    if g: O = [grass(s, g, gh).make('g', 0) for s in range(5)]; q = spread(n, 3, 14, 110, .6, off(1.8, *( () if n > 5000 else (.0, 5))), h); scatter(O, q, rnd(3).uniform(.8, 1.5, len(q)) * k, None, 4)
    for j, (cc, m, th) in enumerate(fl): O = [flower(s, cc, size=.15).make('f', 0) for s in range(3)]; q = spread(m, 12 + j, 14, 80, .6, off(2.3, th, 20 + j), h); scatter(O, q, 1.3, None, 6 + j)
    if bs: O = [bush(s, 1., bs).make('b', 0) for s in range(4)]; q = spread(nb, 8, 15, 120, .62, off(4, bn, 4, 10.), h); scatter(O, q, rnd(2).uniform(.5, 1.5, len(q)), None, 2)
    if sc: O = [stone(s, sc).make('s', 0) for s in range(4)]; verge(rd, 260, 5, O, (.16, .42), h)
    return h, rd, off
def put(O, h, L, seed=0):
    """things at (pixel column, metres away, size)"""
    L = np.array(L, float); scatter(O, np.array([at(h, a, b) - (0, 0, .1) for a, b, _ in L]), L[:, 2], None, seed)
def soil(X, Y, S, a=9., s=5, k=1.): return ramp(np.clip(.5 + k * (fbm(X / a, Y / a, 0, 5, .55, s) + .35 * fbm(X / 1.1, Y / 1.1, 0, 3, .5, s + 3)), 0, 1), S)
def crags(X, Y, Z, S, a=60., s=3): return ramp(np.clip(.5 + .8 * fbm(X / a, Y / a, Z / (a * .4), 6, .6, s), 0, 1), S)
def house(w, d, h_, wall, roof, seed=0, win=(70, 66, 84), lit=.3):
    s = Shape(); r = rnd(seed); s.box(0, 0, -2, w, d, h_ + 2, wall); s.roof(0, 0, h_, w, d, d * .42, roof, wall=wall); n = max(1, int(w / 2.2))
    for f in range(max(1, int(h_ / 3))):
        for i in range(n): l = r.random() < lit; s.box(-w / 2 + (i + .5) * w / n, -d / 2 - .03, 1. + f * 3, .8, .1, 1.3, (255, 206, 120) if l else win, mat=4 if l else 0)
    s.box(-w * .3, d * .1, h_ + .4, .7, .7, d * .42 + .5, np.asarray(wall) * .8); return s
def pinev(kw=None, n=4, H=11, **q): return [pine(s, H, **q).make('pn', 0) for s in range(n)]
def fall(h, x, y, z0, z1, w):
    """a waterfall and the spray at its foot"""
    s = Shape(); t = np.linspace(0, 1, 30); X = np.linspace(-1, 1, 9); v = [(x + k * w * (.7 + .3 * a) + .5 * math.sin(a * 9 + k * 5), y - 7 * a ** .5 - 1.2 * math.cos(k * 7), z0 + (z1 - z0) * a) for a in t for k in X]; s.add(v, [(i * 9 + j, i * 9 + 9 + j, i * 9 + 10 + j, i * 9 + 1 + j) for i in range(29) for j in range(8)], (244, 252, 255), 1); r = rnd(int(abs(x))); P = r.normal(0, 1, (260, 3)) * (w * 1.3, 2, w * .7) + (x, y - 9, z1 + w * .4); s.leaves(P, w * .28, ((250, 254, 255),), None, 1, 1); s.make()
@place(0)
def amber():
    begin(dict(k=.0005, near=(214, 206, 226), sun=(255, 220, 176), h=140., dirx=.2, wave=.22)); S = sky([(0, (255, 216, 160)), (4, (255, 196, 164)), (10, (240, 178, 196)), (22, (150, 170, 226)), (45, (84, 128, 206)), (90, (60, 96, 180))], (11, 4.5), ((255, 210, 140), .9, 12.), ((255, 244, 206), 1.6, 5), dict(cov=.46, base=1100, top=1500, scale=1500, lit=(255, 214, 180), dark=(170, 136, 178), at=12, gain=1.7)); sun(S, (255, 196, 132), 3.6, 2)
    def base(X, Y): d = ss(66, 104, Y - X * .16 + 9 * fbm(X / 26, Y / 26, 0, 3, .5, 6)); return 1.0 * fbm(X / 18, Y / 18, 0, 4, .5, 3) + .5 - 3.4 * d + 7 * np.exp(-((X - 60) / 26) ** 2 - ((Y - 112) / 34) ** 2) + 9 * np.exp(-((X + 62) / 24) ** 2 - ((Y - 140) / 40) ** 2) + .10 * np.sin(Y * 2.2 + 3 * fbm(X / 6, Y / 6, 0, 3, .5, 9))
    h, rd, off = meadow(0, base, lambda X, Y, Z, st, r: mix(mix(soil(X, Y, [(0, (206, 164, 112)), (.6, (240, 208, 152)), (1, (255, 232, 184))]), (92, 116, 70), ss(3, 5, Z)), (150, 118, 92), ss(-.7, -1.5, Z)), (252, 240, 214), ((150, 160, 88), (190, 186, 110), (214, 204, 136)), 3600, .9, (), None, (190, 170, 150)); water(-1.5, (30, 84, 122))
    pn = pinev(c=((34, 84, 60), (50, 108, 68), (84, 140, 78))); put(pn, h, [(8, 34, 1.), (0, 42, 1.2), (17, 58, 1.), (4, 74, 1.3), (118, 46, 1.2), (126, 34, 1.05), (111, 74, 1.2), (123, 84, 1.5), (104, 96, 1.1), (116, 108, 1.4), (22, 112, .8), (127, 60, 1.5)], 3)
    s = Shape(); H = 27     # the lighthouse
    for j in range(6): a, b = 2.9 - j * .27, 2.9 - (j + 1) * .27; s.turn([(a, H * j / 7), (b, H * (j + 1) / 7)], (222, 44, 38) if j % 2 == 0 else (252, 248, 240), n=30)
    z = H * 6 / 7; s.turn([(1.9, z), (1.9, z + .5)], (60, 50, 60), n=24); s.turn([(1.0, z + .5), (1.0, z + 2.6)], (255, 220, 130), n=16, mat=4); s.turn([(1.5, z + 2.6), (0, z + 4.4)], (200, 40, 40), n=20); s.box(4.6, 1, 0, 6, 4.5, 3, (250, 244, 232)); s.roof(4.6, 1, 3, 6, 4.5, 2., (196, 66, 44), wall=(250, 244, 232)); s.lump((0, 0, -1.6), (9, 7, 3.4), (120, 106, 104), .3, 3, 4, 3); p = at(h, 32, 142); s.make().location = p
    d = Shape(); r = rnd(4)      # driftwood, shells, and amber at the tide line
    for i, (px, y) in enumerate(((22, 24), (106, 23), (88, 60), (30, 66))): q = at(h, px, y); a = r.uniform(-.5, .5); L = r.uniform(2, 3.4); d.tube([q + (-L * math.cos(a), -L * math.sin(a), .15), q + (0, 0, .35), q + (L * math.cos(a), L * math.sin(a), .55)], (.2, .17, .07), (178, 156, 138), 8)
    q = spread(210, 9, 15, 80, .55, off(2.2), h); [d.lump(p + (0, 0, .1), r.uniform(.10, .24), ((255, 150, 20), (255, 184, 50), (250, 244, 236), (150, 140, 144))[i % 4], .2, i, 1, 5 if i % 4 < 2 else 0) for i, p in enumerate(q)]; d.make()
    b = Shape(); b.box(0, 0, 0, 7, 2.2, 1.1, (120, 60, 46), top=1.2); b.tube([(0, 0, 1), (0, 0, 9)], .1, (90, 60, 50)); b.add([(.2, 0, 2), (3.2, 0, 2.1), (.2, 0, 8.6)], [(0, 1, 2)], (255, 236, 214), 1, 0); b.add([(-.2, 0, 2.4), (-3., 0, 2.4), (-.2, 0, 7.8)], [(0, 1, 2)], (255, 226, 200), 1, 0); [setattr(b.make(), 'location', l) for l in ((4, 230, -1.5), (-24, 330, -1.5))]
@place(1)
def bohemia():
    begin(dict(k=.00085, near=(190, 206, 230), sun=(255, 226, 180), h=160., dirx=-.4)); S = sky([(0, (246, 230, 206)), (7, (190, 214, 240)), (20, (104, 162, 228)), (45, (52, 108, 200)), (90, (30, 70, 160))], (-58, 28), ((255, 226, 180), .4, 24.), None, dict(cov=.50, base=900, top=1500, scale=1100, lit=(255, 250, 240), dark=(150, 160, 196), at=9, gain=1.8)); sun(S, (255, 222, 170), 4.6)
    def base(X, Y): return 1.1 * fbm(X / 30, Y / 30, 0, 4, .5, 3) + ss(90, 260, Y) * 5 + 62 * np.exp(-((X - 118) / 78) ** 2 - ((Y - 400) / 90) ** 2) + ss(200, 520, Y) * 26 * (fbm(X / 170, Y / 170, 0, 4, .5, 8) + .3) + ss(700, 2200, Y) * 220 * (fbm(X / 700, Y / 700, 0, 5, .5, 4) + .35)
    def col(X, Y, Z, st, r): f = ramp(np.clip(.5 + 1.4 * fbm(X / 55, Y / 38, 0, 2, .4, 15), 0, 1), [(0, (116, 144, 56)), (.35, (152, 164, 66)), (.5, (214, 180, 84)), (.7, (134, 152, 62)), (1, (176, 122, 66))]); return mix(soil(X, Y, [(0, (74, 112, 44)), (.6, (122, 150, 58)), (1, (168, 174, 76))]), f * (1 + .1 * np.sin(Y * 1.1 + X * .5))[..., None], ss(110, 170, Y))
    h, rd, off = meadow(1, base, col, (226, 200, 154), ((104, 136, 50), (142, 160, 62), (178, 178, 84)), 9000, .6, ((((226, 50, 40), (255, 90, 60)), 700, .08), (((255, 240, 200), (255, 214, 90)), 500, .10)), ((170, 70, 34), (206, 110, 40), (120, 120, 50)), nb=200)
    A = [[broad(s + 10 * j, 9, c, n=4200).make('t', 0) for s in range(2)] for j, c in enumerate((((196, 62, 26), (226, 96, 32), (240, 134, 44)), ((226, 150, 30), (244, 184, 50), (252, 210, 84)), ((104, 128, 46), (140, 150, 58), (170, 166, 72))))]; T = sum(A, [])
    put(T, h, [(6, 38, 1.2), (122, 40, 1.3), (113, 64, 1.1), (0, 60, 1.3), (15, 84, 1.), (126, 88, 1.4), (104, 104, 1.), (24, 110, .9)], 5); q = spread(900, 5, 125, 900, .62, lambda x, y: (fbm(x / 60, y / 60, 0, 3, .5, 6) > .04) * ((x / y > -.10) | (y > 262)) * (np.hypot(x - 118, (y - 385)) > 34), h); scatter(T, q, rnd(5).uniform(.8, 1.5, len(q)), None, 7)
    s = Shape(); w = (244, 232, 210); R = (196, 70, 46); r = rnd(3)      # the village
    for i in range(17): px, y = r.uniform(4, 50), r.uniform(150, 235); s.join(house(r.uniform(7, 11), 6.5, r.uniform(3.4, 6), np.array(w) * r.uniform(.9, 1.04), np.array(R) * r.uniform(.8, 1.15), i), at(h, px, y), r.uniform(-.5, .5))
    c = at(h, 30, 188); s.box(*c - (0, 0, 1), 5, 5, 17, w); s.turn([(3.2, 0), (2.6, 1.6), (1.5, 2.8), (1.5, 4), (.7, 5.2), (.1, 9)], (70, 110, 110), c + (0, 0, 16), 24); s.make()
    k = Shape(); st = (232, 218, 200); bl = (92, 78, 104)      # the castle on its rock
    k.lump((0, 0, -9), (34, 22, 13), (142, 128, 118), .3, 5, 5, 3); k.box(0, 3, 0, 40, 18, 10, st); [k.box(-19 + i * 2.7, -6.1, 10, 1.4, .6, 1.2, st) for i in range(15)]
    for x, y, a, b in ((-20, -5, 3.4, 19), (20, -5, 3.4, 21), (-7, 4, 4.2, 30), (6, 6, 3.4, 37), (14, 5, 2.6, 28), (-14, 8, 2.6, 25)): k.turn([(a, 0), (a, b), (a * 1.16, b), (a * 1.16, b + 1.6)], st, (x, y, 0), 22); k.turn([(a * 1.3, b + 1.6), (0, b + 1.6 + a * 3.)], (186, 58, 46), (x, y, 0), 22); [k.box(x + d, y - a - .05, z, .7, .3, 1.7, (66, 56, 78)) for z in range(5, int(b) - 1, 6) for d in (0,)]
    k.box(0, 6, 10, 22, 10, 8, st); k.roof(0, 6, 18, 22, 10, 7, (186, 58, 46), wall=st); [k.box(-8 + i * 4, .9, 12.5, 1.2, .3, 2.4, (70, 60, 84)) for i in range(5)]; k.make().location = at(h, 104, 385) + (0, 0, 3)
@place(2)
def zabargad():
    begin(dict(k=.00045, near=(150, 206, 240), sun=(255, 240, 214), h=240., dirx=.6, wave=.16)); S = sky([(0, (206, 236, 248)), (6, (120, 200, 246)), (20, (36, 134, 230)), (45, (12, 80, 196)), (90, (8, 50, 150))], (56, 46), ((255, 244, 220), .3, 20.), None, dict(cov=.38, base=900, top=1400, scale=900, lit=(255, 255, 255), dark=(130, 170, 220), at=21, gain=1.9)); sun(S, (255, 240, 210), 4.8)
    def vol(X, Y): dx, dy = X + 60, Y - 900; a = np.arctan2(dy, dx); q = np.hypot(dx, dy); g = 1 - np.abs(np.sin(a * 13 + 3 * fbm(dx / 160, dy / 160, 0, 3, .5, 4))) ** .6; z = 330 * np.exp(-q / 210) * 1.35 - 24 - 26 * g * ss(40, 160, q) * ss(480, 200, q) + 26 * fbm(X / 60, Y / 60, 0, 5, .55, 6) * ss(520, 200, q); return np.minimum(z, 252 + 14 * fbm(X / 20, Y / 20, 0, 3, .5, 8) + .10 * (q - 40))
    def base(X, Y): sh = ss(76, 122, Y + X * .12 + 12 * fbm(X / 26, Y / 26, 0, 3, .5, 6)); return np.maximum(1. * fbm(X / 20, Y / 20, 0, 4, .5, 3) + .4 - 4. * sh, vol(X, Y))
    def col(X, Y, Z, st, r): b = mix(soil(X, Y, [(0, (92, 122, 40)), (.5, (150, 176, 60)), (1, (204, 214, 112))]), (232, 226, 170), ss(.0, -1.1, Z)); v = mix(crags(X, Y, Z, [(0, (52, 40, 48)), (.5, (92, 70, 68)), (1, (142, 108, 90))], 40), (96, 130, 62), ss(50, 6, Z + 40 * fbm(X / 40, Y / 40, 0, 4, .5, 2)) * .8); v = mix(v, (170, 60, 40), ss(190, 262, Z) * .55); return np.where((Y > 300)[..., None], v, b)
    h, rd, off = meadow(2, base, col, (244, 234, 178), ((104, 150, 50), (140, 180, 64), (180, 206, 90)), 3400, .7, ((((255, 110, 90), (255, 160, 120)), 300, .12),), None, (74, 62, 72), wet=-.6); water(-1.4, (8, 128, 164))
    rk = [stone(s, (62, 52, 62), (1.3, 1, .9), (104, 88, 90), .5).make('r', 0) for s in range(5)]; put(rk, h, [(4, 22, 1.7), (12, 25, 1.), (124, 24, 1.8), (113, 27, .9), (102, 82, 2.), (112, 92, 3.), (120, 100, 2.4), (6, 74, 2.4), (15, 88, 2.), (64, 98, 1.), (26, 100, 1.4), (50, 20, .5), (86, 20, .4)], 3)
    for i, (px, y, H, l) in enumerate(((119, 40, 14, .2), (127, 34, 13, .2), (107, 66, 14, .2), (2, 48, 14, .22), (13, 66, 13, .2))): o = palm(i + 21, H, l).make(); o.location = at(h, px, y); o.rotation_euler = (0, 0, i * 2.2)
    g = Shape(); r = rnd(4); [g.lump(p + (0, 0, .12), r.uniform(.10, .22), ((190, 236, 40), (150, 214, 30), (226, 250, 110))[i % 3], .15, i, 1, 5, flat_=1) for i, p in enumerate(spread(260, 9, 15, 74, .55, off(2.1), h))]; [g.lump((-60 + u * 100 + r.normal(0, 6 + 14 * u), 900 + r.normal(0, 14), 252 + u * 118 + r.normal(0, 5 + 12 * u)), (13 + 26 * u) * r.uniform(.7, 1.2), mix((236, 220, 216), (250, 246, 250), u), .34, i, 3, 1, 1.6) for i, u in enumerate(r.random(46) ** .9)]; g.make()
@place(3)
def nishapur():
    begin(dict(k=.0007, near=(232, 176, 190), sun=(255, 206, 150), h=200., dirx=-.3)); S = sky([(0, (255, 206, 140)), (5, (255, 170, 130)), (13, (232, 124, 150)), (26, (140, 90, 176)), (45, (70, 62, 156)), (90, (44, 40, 120))], (-17, 7), ((255, 206, 140), .8, 13.), ((255, 246, 210), 1.8, 5), dict(cov=.42, base=1100, top=1500, scale=1500, lit=(255, 190, 150), dark=(150, 80, 140), at=31, gain=1.7)); sun([S[0] * 1. - .45, -.55, .42], (255, 206, 150), 3.8, 2); sun(S, (255, 170, 110), 1.8, 2)
    def base(X, Y): return .9 * fbm(X / 24, Y / 24, 0, 4, .5, 3) * ss(210, 130, Y) + ss(420, 1500, Y) * 330 * ridge(X / 520, Y / 520, 7, .5, 5)
    h, rd, off = meadow(3, base, lambda X, Y, Z, st, r: np.where((Y > 400)[..., None], crags(X, Y, Z, [(0, (120, 66, 84)), (1, (214, 140, 116))], 60), mix(soil(X, Y, [(0, (184, 122, 74)), (.6, (220, 164, 100)), (1, (244, 200, 132))]), (120, 140, 66), ss(.10, .3, fbm(X / 13, Y / 13, 0, 4, .5, 8)) * .8)), (250, 226, 178), ((150, 150, 70), (190, 176, 90), (214, 196, 110)), 4200, .55, ((((236, 40, 80), (255, 110, 140)), 900, .06), (((255, 250, 236), (255, 214, 226)), 500, .10)), ((60, 104, 50), (84, 130, 58), (120, 150, 70)), nb=170)
    cy = [cypress(s, 11, ((24, 70, 54), (38, 92, 62), (60, 116, 72))).make('c', 0) for s in range(3)]; put(cy, h, [(3, 40, 1.1), (11, 56, 1.1), (18, 74, 1.1), (24, 94, 1.1), (30, 118, 1.1), (125, 40, 1.1), (118, 56, 1.1), (112, 80, 1.1), (107, 104, 1.1)], 3)
    s = Shape(); w = (236, 206, 160); T = (20, 164, 176); D = (18, 84, 150); G = (255, 206, 96); r = rnd(2)
    def dome(x, y, z, R, c=T): t = np.linspace(0, 1, 24); q = np.where(t < .35, 1.0 + .10 * np.sin(t / .35 * math.pi), np.cos((t - .35) / .65 * math.pi / 2) ** .72); s.turn([(R * .96, 0), (R * .96, R * .55)], w, (x, y, z), 36); s.turn([(R * .975, R * .16), (R * .975, R * .40)], D, (x, y, z), 36); s.turn(np.stack([R * q, R * .55 + R * 1.5 * t], -1), np.where((np.arange(24) % 6 == 0)[:, None], (120, 226, 220), c), (x, y, z), 40); s.turn([(.12 * R, 0), (.05 * R, .2 * R), (.09 * R, .3 * R), (0, .62 * R)], G, (x, y, z + R * 2.02), 14, 2)
    def arch(x, y, z, W, H, c, k=.12):
        t = np.linspace(0, 1, 11); L = [(-W / 2, 0), (-W / 2, H * .58)] + [(-W / 2 * (1 - q ** 1.5), H * (.58 + .42 * q ** .72)) for q in t[1:]]; L = L + [(-a, b) for a, b in L[-2::-1]]; s.add([(x, y, z + H * .4)] + [(x + a, y, z + b) for a, b in L], [(0, i + 1, i) for i in range(1, len(L))], c, 0, 0)
    s.box(0, 6, -1, 46, 20, 12, w); s.box(0, -5.4, -1, 17, 3, 20, w); s.box(0, -6.95, 0, 15.4, .12, 18., T); arch(0, -7.05, 0, 11.6, 15.4, w); arch(0, -7.1, 0, 10.4, 14.4, D); arch(0, -7.2, 0, 5.2, 8, (255, 190, 96)); arch(0, -7.25, 0, 4.4, 7.2, (70, 34, 50)); s.box(0, -7.1, 16., 15., .1, 1.5, D)
    for k in (-1, 1):
        for j in range(2): x = k * (12.6 + j * 6.6); s.box(x, -4.1, .4, 5.4, .12, 9.6, T); arch(x, -4.2, .6, 4.4, 8.4, w); arch(x, -4.26, .6, 3.6, 7.4, (96, 52, 70))
        x = k * 25.5; s.turn([(2.1, -1), (1.7, 27), (2.5, 28), (2.5, 29.4)], w, (x, -3, 0), 24); [s.turn([(2.02 - z * .013, z), (2. - z * .013, z + 2.2)], T if j % 2 else D, (x, -3, 0), 24) for j, z in enumerate((4, 9, 14, 19, 24))]; s.turn([(1.4, 29.4), (1.4, 33)], w, (x, -3, 0), 18); s.turn([(1.7, 33), (1.8, 34), (1.2, 36), (0, 38)], T, (x, -3, 0), 20)
    s.box(0, -4.05, 10.2, 46, .1, .8, D); dome(0, 7, 11, 9.2); dome(-15.5, 5, 11, 4.2); dome(15.5, 5, 11, 4.2); o = s.make(); o.location = at(h, 80, 178); o.rotation_euler = (0, 0, .10)
    s = Shape()
    for i in range(26): px = r.uniform(0, 128); y = r.uniform(205, 270); a = r.uniform(6, 11); p = at(h, px, y); s.box(*p, a, a, r.uniform(4, 8), np.array(w) * r.uniform(.8, 1.)); i % 2 and s.turn(np.stack([a * .38 * np.cos(np.linspace(0, 1.57, 8)), 6 + a * .34 * np.sin(np.linspace(0, 1.57, 8))], -1), np.array(w) * .95, p, 18)
    f = Shape(); f.turn([(3, 0), (3.2, .7), (2.8, .7), (2.7, .4), (0, .4)], (240, 220, 190), n=30); f.turn([(2.7, .5), (0, .5)], (60, 190, 210), n=30, mat=6); f.turn([(.3, .4), (.25, 1.6), (1., 1.8), (.1, 1.9)], (240, 220, 190), n=16); f.make().location = at(h, 62, 128); s.make()
@place(4)
def badakhshan():
    begin(dict(k=.00026, near=(170, 196, 236), sun=(230, 220, 226), h=700., dirx=-.5, wave=.35)); S = sky([(0, (216, 230, 246)), (8, (140, 188, 240)), (22, (54, 118, 218)), (45, (22, 70, 178)), (90, (12, 40, 130))], (-52, 34), ((255, 240, 220), .3, 22.), None, dict(cov=.36, base=1300, top=1900, scale=1100, lit=(255, 255, 255), dark=(150, 170, 220), at=44, gain=1.8)); sun(S, (255, 234, 206), 4.8)
    rx = lambda Y: 4 + 26 * np.sin(Y / 46 + .6) + 14 * np.sin(Y / 21) - 0 * Y
    def base(X, Y):
        m = ss(420, 2300, Y); w = 2.2 + Y * .035; v = np.abs(X - np.interp(Y, [0, 60, 100, 140, 200, 300, 500], [30, 26, 50, -10, 40, -30, 40])); far = ss(120, 150, Y); z = 1.2 * fbm(X / 24, Y / 24, 0, 4, .5, 3) + ss(115, 150, Y) * (-3.2 * ss(w * 1.9, w * .9, v)) + ss(180, 420, Y) * (np.abs(X) / 9 + 30 * ridge(X / 200, Y / 200, 5, .5, 6)) * ss(20, 110, v); return z + m * (720 * ridge(X / 1000 + 3, Y / 1100, 8, .52, 14) + 40)
    def col(X, Y, Z, st, r): g = soil(X, Y, [(0, (96, 116, 56)), (.5, (146, 152, 76)), (1, (190, 180, 106))]); rk = crags(X, Y, Z, [(0, (82, 76, 100)), (.5, (134, 118, 128)), (1, (186, 164, 156))], 90); c = mix(g, rk, ss(25, 110, Z + 40 * fbm(X / 60, Y / 60, 0, 4, .5, 8))); c = mix(c, (44, 78, 190), ss(.32, .40, fbm(X / 70, Y / 70, Z / 60, 4, .5, 22)) * ss(40, 100, Z) * ss(420, 260, Z) * .75); return mix(c, (248, 250, 255), ss(170, 270, Z + 110 * fbm(X / 130, Y / 130, 0, 5, .55, 1)) * ss(.66, .36, st))
    h, rd, off = meadow(4, base, col, (226, 212, 184), ((126, 140, 62), (160, 164, 80), (196, 188, 104)), 7600, .5, ((((90, 110, 255), (150, 170, 255)), 800, .06), (((255, 220, 80), (255, 240, 160)), 400, .10)), None, (160, 152, 156)); water(-1.7, (22, 110, 178))
    lp = [stone(s, (30, 54, 170), (1.2, 1, .9), (74, 108, 226), .42).make('l', 0) for s in range(4)]; put(lp, h, [(6, 23, 1.3), (16, 26, .8), (121, 23, 1.5), (110, 26, .8), (3, 50, 1.2), (124, 56, 1.4), (52, 20.5, .5), (90, 60, .6), (28, 72, .8)], 3); po = [cypress(s, 15, ((96, 140, 46), (130, 170, 56), (170, 194, 74)), .10).make('p', 0) for s in range(3)]; put(po, h, [(3, 88, 1.), (9, 94, 1.1), (15, 100, 1.), (21, 108, 1.1), (125, 84, 1.1), (119, 96, 1.), (113, 106, 1.1), (107, 116, 1.), (100, 122, .9), (28, 116, .9)], 3)
    s = Shape()      # felt tents
    for px, y, R, c, b in ((92, 128, 4.2, (246, 236, 214), (210, 50, 50)), (76, 134, 3.6, (240, 226, 200), (40, 90, 180)), (40, 126, 4, (246, 236, 214), (220, 130, 40))): p = at(h, px, y); s.turn([(R, -.5), (R, 2.4)], c, p, 30); s.turn([(R * 1.03, 1.7), (R * 1.03, 2.4)], b, p, 30); s.turn([(R * 1.04, 2.4), (R * .7, 3.6), (R * .2, 4.4), (0, 4.5)], np.array(c) * .97, p, 30); s.box(p[0], p[1] - R - .05, p[2], 1.4, .3, 2.1, b); s.tube([p + (.4, 0, 4.3), p + (.4, 0, 5.4)], .16, (90, 80, 80), 6)
    a, b = at(h, 40, 126) + (0, 0, 7), at(h, 76, 134) + (0, 0, 7); [s.tube([q - (0, 0, 7.4), q], .1, (120, 90, 70), 6) for q in (a, b)]; t = np.linspace(0, 1, 18); L = a + (b - a) * t[:, None] - np.array([0, 0, 1.]) * (2.4 * np.sin(t * math.pi))[:, None]; s.tube(L, .04, (240, 240, 240), 4); [s.add([q, q + (.8, 0, 0), q + (.8, 0, -.9), q + (0, 0, -.9)], [(0, 1, 2, 3)], ((50, 100, 220), (250, 250, 250), (226, 50, 50), (50, 160, 80), (250, 210, 60))[i % 5], 1, 0) for i, q in enumerate(L[1:-1])]; s.make()
def stupa(s, at_, H, c=(255, 184, 50), base=(250, 240, 226), mat=2): P = np.array([(1.35, 0), (1.35, .12), (1.18, .12), (1.18, .24), (1.02, .24), (1.02, .36), (.86, .36), (.84, .46), (.72, .60), (.60, .74), (.40, .92), (.30, 1.02), (.34, 1.05), (.24, 1.16), (.27, 1.19), (.18, 1.32), (.20, 1.35), (.12, 1.50), (.13, 1.54), (.05, 1.80), (0, 2.1)]) / 2.1 * H; s.turn(P[:3], base, at_, 28, 0); s.turn(P[2:], c, at_, 28, mat)
@place(7)
def mogok():
    begin(dict(k=.0006, near=(214, 116, 120), sun=(255, 190, 110), h=90., dirx=0.)); S = sky([(0, (255, 190, 90)), (4, (255, 144, 80)), (11, (240, 84, 84)), (22, (176, 50, 110)), (45, (84, 32, 110)), (90, (50, 24, 90))], (0, 8), ((255, 190, 100), .9, 13.), ((255, 240, 190), 2.4, 5), dict(cov=.42, base=1100, top=1450, scale=1500, lit=(255, 160, 100), dark=(150, 44, 90), at=52, gain=1.8)); sun(S, (255, 176, 96), 4.4, 2); sun([-.5, -.7, .35], (255, 190, 150), 3.2, 4)
    H_ = [(-170, 330, 60, 26), (20, 420, 80, 30), (190, 340, 70, 36), (-60, 620, 120, 60), (240, 700, 140, 80), (-420, 800, 160, 100)]
    def base(X, Y): return 1. * fbm(X / 26, Y / 26, 0, 4, .5, 3) + sum(b * np.exp(-((X - x) / a) ** 2 - ((Y - y) / a) ** 2) for x, y, a, b in H_) + ss(700, 2200, Y) * 420 * ridge(X / 800, Y / 800, 7, .5, 9)
    G_ = ((70, 90, 40), (104, 114, 48), (140, 132, 60)); h, rd, off = meadow(7, base, lambda X, Y, Z, st, r: soil(X, Y, [(0, (76, 66, 36)), (.6, (124, 104, 50)), (1, (170, 134, 70))]), (246, 206, 150), ((120, 116, 50), (160, 142, 64), (196, 166, 84)), 8600, .6, ((((255, 60, 90), (255, 120, 130)), 700, .06),), G_, (150, 110, 100), nb=260)
    T = [broad(s, 10, G_, n=4400).make('t', 0) for s in range(4)]; put(T, h, [(2, 36, 1.2), (126, 38, 1.3), (118, 62, 1.1), (10, 66, 1.), (0, 90, 1.4), (124, 100, 1.4)], 5); q = spread(700, 5, 125, 800, .62, lambda x, y: fbm(x / 60, y / 60, 0, 3, .5, 6) > .0, h); scatter(T, q, rnd(5).uniform(.7, 1.4, len(q)), None, 7)
    s = Shape(); [stupa(s, at(h, px, y) - (0, 0, .5), H) for px, y, H in ((100, 330, 78), (22, 320, 52), (112, 300, 34), (88, 300, 30), (72, 440, 44), (10, 300, 24), (38, 600, 60))]; stupa(s, at(h, 14, 96), 17, (250, 244, 236), (220, 200, 190), 0); stupa(s, at(h, 117, 112), 21); [s.lump(at(h, 14, 96) + (math.cos(a) * 6.4, math.sin(a) * 6.4, .5), .3, (255, 190, 90), 0, 0, 1, 4) for a in np.linspace(3.3, 6.1, 9)]
    s.make()
@place(8)
def hpakan():
    begin(dict(k=.0017, near=(178, 222, 210), sun=(236, 246, 220), h=130., dirx=.15, wave=.30)); S = sky([(0, (226, 240, 222)), (8, (178, 224, 212)), (22, (104, 188, 188)), (45, (54, 140, 156)), (90, (30, 100, 120))], (14, 24), ((255, 250, 220), .5, 16.), None, dict(cov=.44, base=700, top=1000, scale=1100, lit=(240, 252, 244), dark=(130, 184, 180), at=61, gain=1.7)); sun(S, (255, 246, 214), 3.6, 4)
    K = [(-200, 420, 75, 190), (-60, 560, 80, 230), (130, 430, 66, 200), (250, 540, 90, 260), (30, 800, 120, 300), (-330, 760, 130, 330), (-110, 330, 40, 90), (400, 800, 130, 300)]
    def h(X, Y):
        z = -3 + ss(26, 40, np.abs(X) / (1 + Y / 90) + 6 * fbm(X / 20, Y / 20, 0, 3, .5, 3)) * 4 + ss(230, 330, Y) * 9
        for x, y, a, b in K: q = np.hypot((X - x) / a, (Y - y) / a) * (1 + .25 * fbm(X / 50, Y / 50, 0, 4, .5, 5)); z = np.maximum(z, b * (1 - np.clip(q, 0, 1) ** 2.4) ** .7 * (1 + .10 * fbm(X / 30, Y / 30, 0, 5, .6, 7)) - 3)
        return z
    def col(X, Y, Z, st, r): f = ramp(np.clip(.5 + fbm(X / 12, Y / 12, Z / 12, 5, .6, 5), 0, 1), [(0, (20, 80, 58)), (1, (92, 158, 84))]); return mix(f, crags(X, Y, Z, [(0, (120, 136, 124)), (1, (206, 206, 186))], 30), ss(.62, .84, st + .30 * fbm(X / 40, Y / 40, Z / 40, 4, .5, 6)))
    ground(h, col, mat=3, nu=900, nv=1000); water(0, (10, 92, 84)); stepping(0, NODES[8], (196, 206, 180), c2=(226, 230, 204))
    fall(h, -34, 392, 118, 0, 5); jd = [stone(s, (24, 132, 84), (1.2, 1, .85), (96, 204, 140), .4).make('j', 0) for s in range(5)]; r = rnd(3); O = np.array([(-14, 26, 1.5), (-10, 21, .9), (13.6, 23, 1.4), (17, 29, 1.9), (-19, 36, 1.8), (4, 19.5, .7), (-34, 74, 3), (34, 70, 3), (27, 60, 2), (0, 98, 2.4), (10, 104, 1.5), (-40, 90, 3.4), (6, 53, .8)]); scatter(jd, np.column_stack([O[:, :2], O[:, 2] * -.05]), O[:, 2], None, 3)
    bm = [bamboo(s, 15).make('b', 0) for s in range(4)]; q = [(-15, 30, 1.), (-19, 40, 1.1), (-25, 52, 1.1), (-34, 66, 1.2), (-17, 34, 1.), (15.8, 31, 1.), (20, 42, 1.1), (27, 55, 1.1), (36, 70, 1.2), (-46, 92, 1.3), (46, 92, 1.3), (-54, 116, 1.3), (56, 118, 1.4)]; scatter(bm, np.array([(a, b, max(0, float(h(np.array([a * 1.]), np.array([b * 1.]))[0])) - .3) for a, b, _ in q]), [c for *_, c in q], None, 5)
    s = Shape(); s.box(0, 0, 0, 7, 1.5, .5, (150, 110, 60)); s.tube([(-3, 0, .5), (-3, 0, 5)], .05, (120, 100, 60)); s.box(1, 0, .6, 2.4, 1.3, 1.3, (190, 150, 90)); s.lump((-1.4, 0, .9), (.8, .6, .6), (40, 170, 110), .3, 2, 2, 3); s.make().location = (15, 92, 0); T = [broad(s, 8, ((40, 100, 56), (68, 134, 66), (104, 164, 82)), n=3000).make('t', 0) for s in range(3)]; q = spread(420, 5, 115, 420, .62, lambda x, y: h(x, y) > .4, h); scatter(T, q, rnd(5).uniform(.7, 1.3, len(q)), None, 7)
@place(10)
def ridge_():
    begin(dict(k=.0006, near=(150, 74, 110), sun=(255, 150, 90), h=160., dirx=0.))
    def ex(C, D, A, E, g):
        r = rnd(7); H_, W_ = A.shape; k = W_ / 360
        for a0, e0, e1 in ((-13.5, 21, .3), (12, 23, .3), (-3, 15, 3)):
            def bolt(a, e, end, w, d):
                while e > end:
                    a2 = a + r.normal(0, .55); e2 = e - r.uniform(.3, .8); n = 14; t = np.linspace(0, 1, n); q = np.hypot((A[None] - 0), 0) if 0 else None; x, y = a + (a2 - a) * t, e + (e2 - e) * t; ix = (((x + 90) % 360) * k).astype(int); iy = ((90 - y) * k).astype(int)
                    for R, p in ((0, 9.), (4, .22), (22, .012)):
                        for u in range(-R, R + 1, max(1, R // 5)):
                            for v in range(-R, R + 1, max(1, R // 5)):
                                if u * u + v * v <= R * R: C[np.clip(iy + v, 0, H_ - 1), (ix + u) % W_] += np.array([.86, .80, 1.2]) * p * w
                    if d and r.random() < .12: bolt(a2, e2, e2 - r.uniform(2, 5), w * .45, d - 1)
                    a, e = a2, e2
            bolt(a0, e0, e1, 1., 2)
        return C
    S = sky([(0, (255, 140, 70)), (2.5, (236, 90, 70)), (7, (150, 50, 104)), (16, (70, 36, 104)), (45, (30, 22, 66)), (90, (20, 16, 50))], (-6, 2), ((255, 150, 80), .5, 12.), None, [dict(cov=.62, base=900, top=1500, scale=1500, lit=(150, 100, 170), dark=(40, 26, 70), at=71, gain=1.5)], ex); sun([-.45, -.5, .55], (255, 180, 150), 3.2, 4); sun([-.1, .9, .12], (255, 120, 60), 2.2, 3)
    def base(X, Y): return .9 * fbm(X / 24, Y / 24, 0, 4, .5, 3) + ss(500, 900, Y) * 30 * ss(.0, .16, fbm(X / 500, Y / 500, 0, 3, .5, 6)) + 0 * X
    h, rd, off = meadow(10, base, lambda X, Y, Z, st, r: soil(X, Y, [(0, (136, 40, 26)), (.55, (196, 74, 36)), (1, (232, 120, 60))]), (250, 190, 140), ((190, 150, 70), (220, 184, 96), (166, 120, 56)), 3200, .6, (), ((110, 116, 74), (140, 140, 90), (170, 160, 104)), (190, 90, 60), nb=140)
    wh = [Shape().lump((0, 0, 0), (2.4, 2.4, 1.7), (244, 224, 214), .22, s, 4, 3).make('w', 0) for s in range(3)]; put(wh, h, [(4, 30, 1.), (120, 27, .9), (16, 80, 1.2), (28, 98, 1.3), (36, 112, 1.1), (110, 70, 1.2), (122, 88, 1.4), (6, 110, 1.5), (52, 140, 1.4), (98, 150, 1.5), (74, 160, 1.4)], 2)
    gm = [broad(s, 11, ((112, 134, 96), (140, 158, 110), (172, 180, 130)), (226, 206, 194), 1.1, 2600, .3, .45).make('g', 0) for s in range(3)]; put(gm, h, [(1, 42, 1.2), (126, 46, 1.2), (12, 116, 1.1), (118, 130, 1.2), (60, 260, 1.2), (30, 240, 1.2), (84, 300, 1.4)], 2)
    s = Shape(); p = at(h, 100, 104); z = 17; W_ = (190, 186, 196)      # the wind pump
    for a in range(4): b = a * TAU / 4 + .5; s.tube([p + (2.4 * math.cos(b), 2.4 * math.sin(b), 0), p + (.2 * math.cos(b), .2 * math.sin(b), z)], .13, W_, 6)
    for k in range(1, 6): q = 2.4 * (1 - k / 6.4); c = [p + (q * math.cos(a * TAU / 4 + .5), q * math.sin(a * TAU / 4 + .5), z * k / 6) for a in range(5)]; s.tube(c, .07, W_, 5)
    for a in range(16): b = a / 16 * TAU; u = np.array([math.cos(b), 0, math.sin(b)]); v = np.array([-math.sin(b), .5, math.cos(b)]); o = p + (0, -.8, z + .3); s.add([o + u * .7 - v * .1, o + u * 3.3 - v * .45, o + u * 3.3 + v * .45, o + u * .7 + v * .1], [(0, 1, 2, 3)], (236, 226, 226), 0, 0)
    s.box(*(p + (0, 2, z - .6)), .1, 3, 1.8, (226, 70, 44)); s.turn([(2.6, 0), (2.6, 2.6), (0, 3)], (176, 160, 160), at(h, 111, 106), 24); s.join(house(8, 5.5, 3.4, (214, 170, 140), (176, 176, 190), 4, lit=1.), at(h, 26, 122), .2); s.box(*(at(h, 26, 122) + (0, -4, 2.8)), 8, 2.6, .15, (176, 176, 190)); s.make(); lamp(at(h, 26, 122) + (0, -6, 2), (255, 180, 90), 500)
    g = Shape(); r = rnd(4); [g.lump(p + (0, 0, .1), r.uniform(.09, .2), ((60, 220, 255), (255, 80, 200), (100, 255, 140), (255, 190, 60))[i % 4], .15, i, 1, 5, flat_=1) for i, p in enumerate(spread(170, 9, 15, 74, .55, off(2.1), h))]; g.make()
@place(11)
def madagascar():
    begin(dict(k=.0010, near=(236, 140, 160), sun=(255, 206, 130), h=110., dirx=0.)); S = sky([(0, (255, 210, 120)), (4, (255, 164, 110)), (11, (250, 110, 130)), (22, (196, 76, 160)), (45, (106, 56, 156)), (90, (64, 40, 120))], (0, 5.4), ((255, 206, 120), .9, 13.), ((255, 246, 200), 2.7, 5), dict(cov=.42, base=1100, top=1450, scale=1500, lit=(255, 190, 140), dark=(186, 70, 130), at=82, gain=1.8)); sun(S, (255, 190, 110), 4.4, 2); sun([-.4, -.7, .5], (255, 176, 160), 2.2, 6)
    base = lambda X, Y: .8 * fbm(X / 26, Y / 26, 0, 4, .5, 3) + ss(600, 1500, Y) * 60 * (fbm(X / 400, Y / 400, 0, 4, .5, 2) + .3)
    h, rd, off = meadow(11, base, lambda X, Y, Z, st, r: mix(soil(X, Y, [(0, (150, 66, 58)), (.6, (204, 108, 82)), (1, (240, 156, 116))]), (150, 150, 66), ss(.0, .3, fbm(X / 14, Y / 14, 0, 4, .5, 8)) * .8), (255, 206, 176), ((170, 160, 70), (206, 180, 90), (230, 200, 120)), 6500, .6, ((((255, 130, 180), (255, 190, 210)), 700, .06),), ((90, 116, 50), (124, 142, 60), (160, 160, 80)), (200, 130, 120), nb=170)
    B = [baobab(s, 19).make('b', 0) for s in range(4)]; put(B, h, [(4, 46, 1.), (125, 48, 1.05), (17, 70, 1.05), (111, 74, 1.), (28, 100, 1.05), (101, 106, 1.), (36, 140, 1.05), (92, 146, 1.), (43, 190, 1.05), (85, 196, 1.), (-12, 80, 1.1), (142, 84, 1.1), (4, 150, 1.), (124, 160, 1.), (14, 250, 1.), (112, 260, 1.)], 9)
    s = Shape(); p = at(h, 60, 150); s.box(*(p + (0, 0, 1.)), 4.6, 2.2, .9, (150, 90, 60)); s.box(*(p + (0, 0, 1.9)), 4.2, 2, 1.3, (236, 206, 130), top=.7); [s.turn([(0, -.1), (1., -.1), (1., .1), (0, .1)], (120, 70, 50), p + (0, 0, 1), 16) for _ in (0,)]; [s.lump(p + (-4.4 - i * .1, i * 1.2 - .6, 1.3), (1.4, .5, .7), (226, 206, 196), .1, i, 2) for i in (0, 1)]; [s.tube([p + (-4.4 + a, b, 1.2), p + (-4.4 + a, b, 0)], .13, (210, 190, 180), 5) for a in (-1, 1) for b in (-.7, .6)]; s.make()
@place(12)
def katanga():
    begin(dict(k=.00065, near=(150, 206, 206), sun=(236, 232, 200), h=200., dirx=-.5, wave=.14)); S = sky([(0, (220, 240, 226)), (7, (140, 212, 214)), (20, (56, 150, 190)), (45, (26, 98, 156)), (90, (16, 60, 116))], (-50, 36), ((255, 244, 214), .35, 22.), None, dict(cov=.54, base=800, top=1500, scale=1100, lit=(255, 252, 240), dark=(110, 150, 170), at=91, gain=1.8)); sun(S, (255, 236, 200), 4.6)
    def base(X, Y):
        sh = ss(84, 118, Y - X * .08 + 12 * fbm(X / 26, Y / 26, 0, 3, .5, 6)); t = ss(300, 350, Y + 30 * fbm(X / 60, Y / 60, 0, 4, .5, 2)); return 1.2 * fbm(X / 22, Y / 22, 0, 4, .5, 3) + .5 - 4.4 * sh + t * (52 + 26 * ridge(X / 160, Y / 160, 6, .5, 5) - 26 * np.exp(-((X - 82) / 22) ** 2)) + ss(420, 900, Y) * 130 * ridge(X / 420, Y / 420, 6, .5, 8)
    def col(X, Y, Z, st, r): b = mix(soil(X, Y, [(0, (140, 66, 38)), (.55, (196, 106, 58)), (1, (230, 150, 86))]), (92, 142, 56), ss(-.02, .22, fbm(X / 14, Y / 14, 0, 4, .5, 8)) * .9); ring = .5 + .5 * np.sin(Z * .9 + 5 * fbm(X / 50, Y / 50, Z / 50, 4, .5, 3)); c = mix(mix((20, 110, 84), (100, 200, 150), ring), (186, 110, 70), ss(.0, .2, fbm(X / 60, Y / 60, Z / 30, 4, .5, 12)) * .8); f = soil(X, Y, [(0, (40, 100, 52)), (1, (110, 158, 72))], 16); v = mix(f, c, ss(.42, .64, st + .2 * fbm(X / 40, Y / 40, 0, 4, .5, 6))); return np.where((Y > 240)[..., None], v, b)
    h, rd, off = meadow(12, base, col, (246, 206, 154), ((96, 148, 50), (136, 176, 62), (176, 196, 90)), 7000, .6, ((((255, 120, 40), (255, 180, 60)), 600, .06),), ((44, 110, 50), (72, 140, 58), (110, 170, 76)), (60, 160, 116), wet=-.6); water(-1.5, (8, 128, 132)); fall(h, 78, 318, 46, 0, 7)
    ml = [stone(s, (14, 120, 84), (1.2, 1, .9), (100, 214, 156), .45).make('m', 0) for s in range(4)]; put(ml, h, [(6, 23, 1.2), (122, 23, 1.4), (112, 27, .8), (15, 27, .7), (4, 76, 1.6), (100, 82, 1.4), (48, 20.5, .5), (60, 78, .8)], 3)
    s = Shape(); r = rnd(5); [s.lump(at(h, px, y) + (0, 0, H * .3), (H * .26, H * .26, H * .75), (190, 92, 52), .5, i, 4, 3, 1.6, c2=(220, 130, 80)) for i, (px, y, H) in enumerate(((112, 66, 6), (117, 70, 4), (12, 70, 5), (17, 74, 3.4)))]; s.make(); T = [broad(s, 11, ((40, 106, 46), (70, 140, 54), (112, 172, 72)), n=4400).make('t', 0) for s in range(4)]; put(T, h, [(1, 40, 1.15), (126, 42, 1.25), (121, 84, 1.1), (5, 90, 1.1), (24, 96, .8), (107, 98, .8)], 4); q = spread(500, 5, 260, 800, .62, lambda x, y: (h(x, y) > .5) * (np.abs(x - 80) > 16), h); scatter(T, q, rnd(5).uniform(.8, 1.4, len(q)), None, 7)
@place(13)
def griqua():
    begin(dict(k=.0008, near=(246, 214, 160), sun=(255, 230, 160), h=140., dirx=.25)); S = sky([(0, (255, 226, 150)), (5, (252, 214, 150)), (13, (206, 206, 186)), (26, (124, 176, 210)), (45, (70, 130, 196)), (90, (40, 90, 160))], (15, 12), ((255, 230, 160), .8, 15.), ((255, 250, 220), 1.9, 5), dict(cov=.40, base=1100, top=1500, scale=1400, lit=(255, 244, 210), dark=(206, 170, 150), at=101, gain=1.8)); sun(S, (255, 214, 130), 5., 2); sun([-.5, -.6, .5], (255, 220, 180), 1.6, 6)
    KP = [(-120, 420, 52, 58), (-170, 460, 60, 74), (170, 700, 80, 60), (330, 900, 110, 90)]
    def base(X, Y):
        z = .8 * fbm(X / 26, Y / 26, 0, 4, .5, 3) + ss(900, 2400, Y) * 130 * (fbm(X / 700, Y / 700, 0, 4, .5, 2) + .2)
        for x, y, a, b in KP: q = np.hypot((X - x) / a, (Y - y) / a) * (1 + .3 * fbm(X / 30, Y / 30, 0, 4, .5, 5)); z = np.maximum(z, b * (1 - np.clip(q, 0, 1) ** 2.2) ** .8 * (1 + .22 * fbm(X / 14, Y / 14, 0, 4, .5, 7)) - 1)
        return z
    h, rd, off = meadow(13, base, lambda X, Y, Z, st, r: np.where((Z > 5)[..., None], crags(X, Y, Z, [(0, (136, 72, 40)), (.5, (200, 118, 62)), (1, (240, 170, 96))], 14), soil(X, Y, [(0, (170, 116, 36)), (.6, (222, 166, 60)), (1, (250, 206, 104))])), (250, 220, 170), ((206, 160, 50), (234, 192, 76), (250, 218, 120)), 12000, .8, (), ((130, 130, 50), (164, 154, 64), (190, 170, 80)), (186, 120, 70), nb=110)
    T = [acacia(s, 9).make('t', 0) for s in range(4)]; put(T, h, [(6, 42, 1.25), (123, 44, 1.3), (109, 88, 1.1), (18, 96, 1.), (92, 150, 1.1), (76, 210, 1.2), (118, 190, 1.2), (4, 170, 1.2), (60, 330, 1.3), (100, 300, 1.3), (84, 380, 1.2), (50, 260, 1.1)], 4)
    st_ = [stone(s, (166, 84, 30), (1.2, 1, .8), (236, 166, 60), .4).make('r', 0) for s in range(4)]; put(st_, h, [(3, 22, 1.1), (125, 22, 1.2), (114, 25, .7), (12, 25, .6)], 2)
    def giraffe(): s = Shape(); c = (214, 150, 74); s.lump((0, 0, 2.7), (1.05, .5, .62), c, .1, 2, 3); [s.tube([(a, b, 2.5), (a, b, 0)], (.16, .09), (226, 190, 130), 6) for a in (-.75, .7) for b in (-.24, .24)]; s.tube([(.75, 0, 2.9), (1.2, 0, 4.1), (1.5, 0, 5.2)], (.36, .22, .17), c, 8); s.lump((1.75, 0, 5.3), (.44, .17, .19), c, .05, 3, 2); s.tube([(1.5, .08, 5.4), (1.48, .1, 5.75)], .05, (120, 70, 40), 4); s.tube([(-1., 0, 2.9), (-1.25, 0, 1.7)], .05, (90, 60, 40), 4); r = rnd(3); [s.lump((x, k * (.44 if x < .7 else .2), z), (.17, .06, .17), (140, 74, 36), .2, i, 1) for i, (x, z) in enumerate(((-.6, 2.8), (-.2, 2.5), (.2, 2.9), (.5, 2.6), (-.3, 3.05), (.9, 3.4), (1.15, 4.), (1.35, 4.6))) for k in (-1, 1)]; return s
    g = giraffe().make('gi', 0); scatter([g], np.array([at(h, a, b) for a, b in ((66, 140), (58, 152), (40, 170))]), (2.1, 2., 1.6), (.2, 2.9, .5), 1)
@place(14)
def kimberley():
    begin(dict(k=.0008, near=(40, 44, 96), sun=(90, 90, 160), h=80., dirx=0., wave=.1))
    def ex(C, D, A, E, g):
        r = rnd(4); n = 1500; a = r.uniform(-34, 34, n); e = 1 + 42 * r.random(n); b = r.random(n) ** 11; H_, W_ = A.shape; k = W_ / 360; ix = (((a + 90) % 360) * k).astype(int); iy = ((90 - e) * k).astype(int); t = np.array([(.75, .9, 1.3), (1.2, 1., .8), (1., 1., 1.)])[r.integers(0, 3, n)]
        for dy in range(-1, 2):
            for dx in range(-1, 2): C[iy + dy, ix + dx] += t * (b * 4 + .06)[:, None] * (1 if dx == dy == 0 else .5)
        q = (A * .50 + E * .86) - 11 + 3 * fbm(A * .08, E * .08, 0, 4, .5, 3); d = ss(-.05, .22, fbm(A * .16, E * .16, 0, 6, .6, 6) - np.abs(q) * .02); w = np.exp(-(q / 6.5) ** 2); return C + mix(lin((130, 96, 210)), lin((255, 220, 200)), np.exp(-(q / 2.8) ** 2)) * (w * (.22 + .85 * d) * ss(0, 6, E))[..., None]
    S = sky([(0, (74, 66, 140)), (4, (50, 46, 116)), (14, (28, 28, 84)), (45, (14, 14, 54)), (90, (8, 8, 36))], (-40, 40), None, None, None, ex); sun(S, (160, 180, 255), 2.2, 2)
    def base(X, Y): q = np.hypot((X + 26) / 24, (Y - 132) / 34); return .7 * fbm(X / 26, Y / 26, 0, 4, .5, 3) - 26 * ss(1.0, .55, q + .06 * fbm(X / 6, Y / 6, 0, 3, .5, 4)) + 1.6 * np.exp(-((q - 1.12) / .12) ** 2) + ss(240, 330, Y) * 20 * np.exp(-((X - 60) / 80) ** 2) + ss(500, 1500, Y) * 70 * (fbm(X / 400, Y / 400, 0, 4, .5, 2) + .3)
    h, rd, off = meadow(14, base, lambda X, Y, Z, st, r: mix(soil(X, Y, [(0, (72, 62, 84)), (.6, (116, 98, 116)), (1, (158, 136, 148))]), (70, 96, 150), ss(-1, -6, Z)), (222, 204, 206), ((112, 112, 90), (146, 142, 112), (170, 166, 140)), 4200, .5, (), None, (150, 150, 180)); water(-9, (20, 90, 190))
    s = Shape(); W_ = (150, 104, 84)
    def tower(px, y, H):
        p = at(h, px, y); q = H * .26
        for a, b in ((-1, -1), (1, -1), (-1, 1), (1, 1)): s.tube([p + (a * q, b * q * .7, -.5), p + (a * q * .32, b * q * .3, H)], H * .017, W_, 6)
        for k in range(1, 6): z = H * k / 6; w = q * (1 - .68 * k / 6); [s.tube([p + (-w, b * w * .8, z), p + (w, b * w * .8, z)], H * .010, W_, 5) for b in (-1, 1)]; w2 = q * (1 - .68 * (k - 1) / 6); [s.tube([p + (-w2 * e, -w2 * .8, z - H / 6), p + (w * e, -w * .8, z)], H * .008, W_, 5) for e in (-1, 1)]
        s.box(*(p + (0, 0, H)), H * .22, H * .18, H * .03, W_); a = np.linspace(0, TAU, 28); c = p + (0, -.4, H * 1.10); R = H * .10; s.tube(c + np.stack([R * np.cos(a), 0 * a, R * np.sin(a)], -1), H * .012, (226, 190, 130), 6); [s.tube([c - (R * math.cos(t), 0, R * math.sin(t)), c + (R * math.cos(t), 0, R * math.sin(t))], H * .006, (226, 190, 130), 4) for t in (0, 1.05, 2.1)]; s.tube([p + (0, 0, H * 1.18), p + (H * .8, 3, 1)], H * .006, (150, 140, 150), 4); s.lump(p + (0, -1, H * 1.24), H * .022, (255, 214, 130), 0, 0, 1, 4); lamp(p + (0, -4, H * .5), (255, 184, 100), H * 90)
    tower(98, 118, 25); tower(66, 210, 24); tower(12, 250, 24)
    for i, (px, y, w) in enumerate(((112, 112, 9), (121, 104, 8), (80, 190, 9), (54, 230, 9), (3, 210, 9))): p = at(h, px, y); s.join(house(w, 6, 3.6, (170, 120, 100), (126, 116, 146), i, lit=1.), p, .1); lamp(p + (0, -5, 2.4), (255, 180, 90), 420)
    for i in range(0, len(rd.pts), 40): q = rd.pts[i] + (2.3 * (-1) ** (i // 40), 0, 0); q[2] = h(q[:1], q[1:2])[0]; s.tube([q, q + (0, 0, 1.3)], .06, (110, 80, 70), 5); s.lump(q + (0, 0, 1.5), .2, (255, 196, 100), 0, 0, 1, 4); lamp(q + (0, 0, 1.7), (255, 176, 90), 60, .2)
    s.make(); g = Shape(); r = rnd(4); [g.lump(p + (0, 0, .1), r.uniform(.08, .17), (220, 240, 255), .1, i, 1, 4, flat_=1) for i, p in enumerate(spread(70, 9, 15, 74, .55, off(2.1), h))]; g.make(); lamp((-26, 132, -2), (60, 140, 255), 5000, 3)
@place(16)
def ouro():
    begin(dict(k=.0010, near=(236, 200, 176), sun=(255, 220, 160), h=170., dirx=-.4)); S = sky([(0, (255, 222, 166)), (6, (252, 206, 170)), (15, (196, 190, 206)), (28, (120, 160, 214)), (45, (76, 120, 196)), (90, (44, 80, 160))], (-24, 15), ((255, 216, 150), .7, 16.), ((255, 246, 214), 1.6, 5), dict(cov=.48, base=900, top=1400, scale=1200, lit=(255, 236, 204), dark=(190, 150, 160), at=111, gain=1.8)); sun([-.6, -.35, .5], (255, 212, 150), 4.4, 2)
    def base(X, Y): return 1.1 * fbm(X / 28, Y / 28, 0, 4, .5, 3) + ss(118, 300, Y) * (44 + 16 * fbm(X / 70, Y / 70, 0, 3, .5, 8)) + ss(360, 1300, Y) * 240 * ridge(X / 520, Y / 520, 6, .5, 5)
    h, rd, off = meadow(16, base, lambda X, Y, Z, st, r: mix(soil(X, Y, [(0, (84, 116, 46)), (.6, (134, 152, 60)), (1, (178, 180, 84))]), soil(X, Y, [(0, (60, 100, 52)), (1, (130, 146, 76))], 40), ss(280, 400, Y)), (236, 214, 178), ((110, 142, 50), (150, 168, 66), (190, 190, 90)), 8600, .6, ((((255, 130, 30), (255, 190, 60)), 800, .04), (((200, 70, 190), (240, 150, 230)), 500, .08)), ((70, 116, 44), (104, 144, 54), (146, 170, 74)), (190, 170, 150), nb=170)
    s = Shape(); r = rnd(6); R = (206, 92, 54); W_ = [(252, 246, 234), (250, 226, 176), (206, 224, 236), (250, 210, 190), (252, 246, 234)]; C = at(h, 64, 185)
    for row in range(9):
        y = 128 + row * 17
        for i in range(24):
            x = (-.52 + (i + .5 * (row % 2)) / 23 * 1.04) * y
            if abs(x - C[0]) < 17 and y < 214 and y > 140 or (abs(x) < 9 and y < 150): continue
            p = np.array([x, y + r.uniform(-4, 4), 0]); p[2] = h(p[:1], p[1:2])[0]; s.join(house(r.uniform(7, 10), 7, r.uniform(4, 7.5), W_[r.integers(5)], np.array(R) * r.uniform(.8, 1.15), row * 30 + i, ((60, 90, 150), (150, 60, 50), (60, 110, 80))[r.integers(3)], .15), p, r.uniform(-.25, .25))
    s.make(); c = Shape(); w = (255, 250, 238); t = (226, 178, 104)      # the church
    c.box(0, 8, -3, 15, 24, 15, w); c.roof(0, 8, 12, 24, 15, 5, R, math.pi / 2, wall=w); c.box(0, -4.6, -3, 15, 1.2, 16.4, w); c.box(0, -5.25, 0, 4., .3, 6.4, (70, 110, 90)); c.box(0, -5.2, -1, 5.2, .25, 8.2, t); c.box(0, -5.35, 0, 3.8, .3, 6., (76, 116, 96)); [c.box(k * 4.6, -5.25, 6.4, 1.9, .3, 3.2, (74, 96, 140)) for k in (-1, 1)]; c.box(0, -5.2, 12.6, 15.6, .5, .8, t); a = np.linspace(0, math.pi, 16); c.add([(0, -5., 13.4)] + [(6.6 * math.cos(q) * (1 - .25 * math.sin(q * 2) ** 2), -5., 13.4 + 5 * math.sin(q) ** 1.4) for q in a], [(0, i + 1, i + 2) for i in range(15)], w, 0, 0); q = np.linspace(0, TAU, 18); c.add([(0, -5.25, 9.8)] + [(1.5 * math.cos(v), -5.25, 9.8 + 1.5 * math.sin(v)) for v in q], [(0, i + 1, i + 2) for i in range(17)], (84, 130, 190), 0, 0); c.box(0, -5, 18.2, .3, .3, 3, (255, 206, 96), mat=2); c.box(0, -5, 19.8, 1.6, .3, .3, (255, 206, 96), mat=2)
    for k in (-1, 1): x = k * 10; c.turn([(3.4, -3), (3.4, 17), (3.8, 17), (3.8, 17.8), (3.1, 17.8), (3.1, 22), (3.7, 22), (3.7, 22.7)], w, (x, -3, 0), 28); c.turn([(3.46, 9), (3.46, 9.8)], t, (x, -3, 0), 28); [c.box(x, -6.45, z, 1.2, .3, 2.6, (70, 70, 100)) for z in (4, 11.4, 18.4)]; c.turn([(3.5, 22.7), (3.3, 24.4), (2., 26), (.9, 26.7), (.9, 27.4), (0, 29)], (214, 168, 90), (x, -3, 0), 28); c.box(x, -3, 29, .25, .25, 2, (255, 206, 96), mat=2)
    c.make().location = C - (0, 0, 1); T = [broad(q, 9, k, n=4000).make('t', 0) for q, k in ((1, ((56, 110, 44), (88, 142, 54), (130, 170, 72))), (2, ((240, 170, 30), (255, 204, 60), (255, 226, 110))), (3, ((190, 70, 180), (224, 110, 210), (246, 170, 230))), (4, ((56, 110, 44), (88, 142, 54), (130, 170, 72))))]; put(T, h, [(3, 40, 1.15), (125, 40, 1.2), (118, 70, 1.), (10, 76, 1.1), (0, 104, 1.2), (124, 104, 1.2)], 8); q = spread(130, 5, 120, 300, .6, lambda x, y: np.hypot(x - C[0], y - 185) > 26, h); scatter(T, q, .8, None, 3)
def geode(seed, R=2.): 
    s = Shape(); r = rnd(seed); t = np.linspace(.0, 1.25, 12); s.turn(np.stack([R * np.sin(t * 1.25 + .0), R * (1 - np.cos(t * 1.25)) * 1.], -1), (104, 96, 112), n=30, wob=.12, seed=seed, mat=3); s.turn(np.stack([R * .86 * np.sin(t * 1.25), .24 * R + R * .80 * (1 - np.cos(t * 1.25))], -1), (240, 226, 250), n=30, wob=.12, seed=seed); 
    for i in range(110): a = r.uniform(0, TAU); q = r.random() ** .5 * .80 * R; z = .26 * R + (q / R) ** 2 * R * .8; p = np.array([q * math.cos(a), q * math.sin(a), z]); d = nrm(np.array([-math.cos(a) * q / R * .9, -math.sin(a) * q / R * .9, 1]) + r.normal(0, .2, 3)); crystal(s, p, d, R * r.uniform(.16, .36), R * r.uniform(.045, .085), ((150, 60, 226), (190, 100, 255), (112, 36, 190), (222, 160, 255))[i % 4])
    return s
def crystal(s, p, d, L, w, c, mat=5): u = nrm(np.cross(d, [.3, .9, .2])); v = np.cross(d, u); a = np.arange(6) * TAU / 6; ring = lambda k, z: p + d * z + k * w * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * v); V = np.vstack([ring(1, 0), ring(1, L * .74), [p + d * L]]); [s.add(V[list(f)], [tuple(range(len(f)))], np.asarray(c) * (.80 + .40 * ((i % 6) % 3) / 2), mat, 0) for i, f in enumerate([(j, (j + 1) % 6, (j + 1) % 6 + 6, j + 6) for j in range(6)] + [(j + 6, (j + 1) % 6 + 6, 12) for j in range(6)])]
@place(17)
def artigas():
    begin(dict(k=.0010, near=(176, 116, 206), sun=(255, 180, 190), h=130., dirx=-.1)); S = sky([(0, (255, 176, 160)), (4, (246, 140, 176)), (12, (180, 96, 206)), (26, (98, 62, 178)), (45, (56, 40, 134)), (90, (34, 26, 100))], (-6, 5), ((255, 190, 170), .8, 13.), ((255, 236, 216), 1.9, 5), dict(cov=.42, base=1100, top=1450, scale=1500, lit=(255, 176, 190), dark=(110, 60, 160), at=121, gain=1.8)); sun(S, (255, 170, 150), 3.8, 2); sun([-.4, -.6, .6], (230, 200, 255), 2.4, 6)
    base = lambda X, Y: 1.1 * fbm(X / 28, Y / 28, 0, 4, .5, 3) + ss(160, 420, Y) * 16 * (fbm(X / 130, Y / 130, 0, 4, .5, 6) + .35) + ss(500, 1600, Y) * 170 * (fbm(X / 500, Y / 500, 0, 5, .5, 2) + .3)
    h, rd, off = meadow(17, base, lambda X, Y, Z, st, r: soil(X, Y, [(0, (84, 92, 84)), (.6, (128, 134, 104)), (1, (176, 164, 146))]), (238, 210, 220), ((104, 140, 92), (140, 170, 112), (196, 180, 170)), 9000, .65, ((((200, 110, 255), (230, 170, 255)), 1000, .03), (((255, 240, 250), (255, 210, 236)), 400, .1)), ((80, 96, 70), (108, 120, 84), (140, 140, 104)), (150, 136, 164), nb=130)
    for i, (px, y, R, a, z) in enumerate(((9, 26, 2.1, -.55, .4), (119, 26, 2.3, .55, 2.), (4, 58, 3.4, -.4, 3.), (108, 82, 3.4, .35, 4.), (24, 92, 3., -.2, 5.), (65, 21.5, .8, .1, 1.))): o = geode(i + 2, R).make(); o.location = at(h, px, y) + (0, 0, R * .55); o.rotation_euler = (.72, a * .5, -a); lamp(at(h, px, y) + (0, -R * 1.2, R * 1.1), (200, 130, 255), R * R * 26, .4)
    s = Shape(); r = rnd(7)
    for px, y, n, L in ((20, 24, 7, 1.7), (108, 23, 6, 1.5), (126, 58, 8, 3.), (15, 72, 7, 2.6), (90, 100, 8, 2.8), (38, 116, 8, 3)): p = at(h, px, y); [crystal(s, p + r.normal(0, L * .14, 3) * (1, 1, 0) - (0, 0, .2), nrm(np.array([r.normal(0, .42), r.normal(0, .3), 1.])), L * r.uniform(.5, 1.1), L * r.uniform(.09, .16), ((160, 70, 236), (200, 120, 255), (124, 44, 206), (230, 176, 255))[i % 4]) for i in range(n)]
    s.make(); T = [broad(q, 13, ((58, 84, 64), (84, 108, 74), (116, 130, 92)), (110, 86, 92), 1.35, 6500, .34, .26).make('t', 0) for q in range(3)]; put(T, h, [(100, 130, 1.4), (22, 170, 1.3), (125, 190, 1.4), (56, 280, 1.3), (80, 330, 1.4), (4, 260, 1.3), (108, 380, 1.4)], 4)
@place(18)
def muzo():
    begin(dict(k=.0008, near=(176, 222, 222), sun=(236, 246, 224), h=150., dirx=-.3)); S = sky([(0, (232, 244, 232)), (8, (184, 228, 224)), (22, (104, 186, 200)), (45, (54, 136, 170)), (90, (30, 96, 130))], (-20, 34), ((255, 250, 224), .4, 20.), None, dict(cov=.48, base=700, top=1100, scale=1100, lit=(255, 255, 250), dark=(140, 190, 190), at=131, gain=1.8)); sun(S, (255, 246, 216), 4.2, 3); sun([-.4, -.6, .6], (230, 250, 240), 1.4, 8)
    def base(X, Y): m = ss(170, 420, Y); return 1.2 * fbm(X / 24, Y / 24, 0, 4, .5, 3) - 30 * ss(112, 160, Y + 8 * fbm(X / 20, Y / 20, 0, 3, .5, 4)) + m * (260 * ridge(X / 230 + 1.2, Y / 330, 6, .5, 21)) + ss(700, 1700, Y) * 340 * ridge(X / 600, Y / 600, 6, .5, 5)
    def col(X, Y, Z, st, r): f = ramp(np.clip(.5 + fbm(X / 14, Y / 14, Z / 14, 5, .6, 5), 0, 1), [(0, (10, 78, 50)), (.5, (36, 126, 62)), (1, (104, 178, 80))]); return np.where((Y > 135)[..., None], mix(f, crags(X, Y, Z, [(0, (96, 110, 100)), (1, (190, 190, 166))], 30), ss(.70, .84, st + .22 * fbm(X / 30, Y / 30, Z / 30, 4, .5, 6))), soil(X, Y, [(0, (34, 108, 44)), (.6, (74, 154, 56)), (1, (136, 194, 80))]))
    h, rd, off = meadow(18, base, col, (240, 218, 176), ((56, 140, 50), (96, 172, 62), (150, 204, 90)), 9000, .65, ((((255, 70, 110), (255, 140, 160)), 800, .04), (((255, 210, 50), (255, 236, 130)), 500, .08), (((220, 130, 255), (240, 190, 255)), 400, .1)), ((24, 104, 46), (52, 140, 56), (100, 176, 76)), (120, 150, 130), nb=330, bn=.0)
    fall(h, -92, 300, 96, 6, 5); fall(h, 96, 330, 120, 6, 6)
    T = [broad(s, 11, ((22, 98, 44), (48, 134, 54), (96, 172, 72)), n=4600).make('t', 0) for s in range(4)]; put(T, h, [(1, 40, 1.2), (126, 42, 1.3), (120, 66, 1.2), (7, 70, 1.2), (0, 96, 1.5), (126, 98, 1.5), (18, 102, 1.), (111, 104, 1.1)], 4); q = spread(1500, 5, 180, 900, .62, None, h); scatter(T, q, rnd(5).uniform(.7, 1.3, len(q)), None, 7); tf = [palm(s, 8, .08, ((30, 120, 50), (60, 156, 60), (110, 190, 80)), 13, (96, 76, 60)).make('tf', 0) for s in range(3)]; put(tf, h, [(13, 36, 1.), (115, 34, .95), (23, 78, 1.), (104, 84, 1.)], 2)
    s = Shape(); s.join(house(8, 6, 3.6, (252, 244, 226), (196, 84, 52), 2, (50, 130, 90)), at(h, 40, 100), .25); s.join(house(5, 5, 3, (250, 226, 170), (186, 76, 50), 3, (60, 90, 150)), at(h, 50, 106), -.1); g = rnd(3)      # clouds lie in the valley below
    s.make(); c = Shape(); [c.lump((x, y, z), (a, a * .6, a * .28), (250, 254, 252), .5, i, 4, 1, 1.4) for i, (x, y, z, a) in enumerate(((-90, 250, -8, 60), (30, 230, -12, 60), (120, 260, -7, 60), (-20, 330, 4, 70), (170, 360, 12, 70), (-190, 340, 8, 70)))]; c.make()
    e = Shape(); [crystal(e, at(h, px, y) + g.normal(0, .3, 3) * (1, 1, 0), nrm(np.array([g.normal(0, .4), g.normal(0, .3), 1.])), g.uniform(.7, 1.5) * k, .22 * k, ((10, 190, 90), (60, 236, 140), (0, 140, 70))[i % 3]) for px, y, k in ((22, 23, 1.), (106, 22.5, 1.1), (5, 24, 1.3), (124, 25, 1.4)) for i in range(5)]; e.make()
@place(19)
def queretaro():
    begin(dict(k=.0008, near=(246, 160, 140), sun=(255, 206, 130), h=160., dirx=-.2)); S = sky([(0, (255, 206, 116)), (4, (255, 166, 96)), (11, (248, 116, 104)), (22, (180, 84, 146)), (45, (92, 62, 156)), (90, (56, 44, 120))], (-14, 7), ((255, 206, 120), .9, 13.), ((255, 246, 204), 2.1, 5), dict(cov=.42, base=1100, top=1450, scale=1500, lit=(255, 190, 130), dark=(180, 74, 116), at=141, gain=1.8)); sun([-.6, -.4, .4], (255, 196, 130), 3.8, 2); sun(S, (255, 170, 90), 2.4, 2)
    M = [(-330, 800, 130, 105), (-200, 950, 90, 90), (420, 1100, 200, 110)]
    def base(X, Y):
        z = .9 * fbm(X / 26, Y / 26, 0, 4, .5, 3) + ss(230, 500, Y) * 8 + ss(1200, 2600, Y) * 300 * ridge(X / 900, Y / 900, 6, .5, 4)
        for x, y, a, b in M: q = np.hypot((X - x) / a, (Y - y) / a) * (1 + .3 * fbm(X / 70, Y / 70, 0, 4, .5, 5)); z = np.maximum(z, b * (.72 * ss(1.0, .86, q) + .28 * ss(1.5, .9, q)) + 6 * fbm(X / 20, Y / 20, 0, 3, .5, 2) * ss(1.3, 1, q))
        return z
    h, rd, off = meadow(19, base, lambda X, Y, Z, st, r: np.where((Y > 500)[..., None], mix(crags(X, Y, Z * 4, [(0, (150, 54, 40)), (.5, (214, 96, 58)), (1, (250, 156, 96))], 60), (200, 120, 80), .1), soil(X, Y, [(0, (170, 78, 42)), (.6, (218, 122, 64)), (1, (246, 172, 104))])), (255, 220, 170), ((160, 150, 70), (196, 176, 84), (226, 200, 116)), 3600, .5, ((((255, 60, 110), (255, 130, 160)), 600, .06), (((255, 214, 50), (255, 236, 130)), 500, .08)), ((110, 130, 74), (140, 156, 88), (170, 176, 110)), (200, 120, 80), nb=80)
    C = [cactus(s, 7).make('c', 0) for s in range(4)]; put(C, h, [(5, 34, 1.15), (122, 36, 1.2), (14, 60, 1.1), (112, 66, 1.1), (126, 74, 1.4), (2, 84, 1.4), (100, 108, 1.1), (24, 112, 1.1), (60, 130, 1.)], 2); A = [agave(s, L=1.6).make('a', 0) for s in range(3)]; put(A, h, [(16, 24, 1.), (109, 23, 1.05), (3, 23, 1.2), (125, 23.5, 1.2), (48, 20.5, .6), (92, 60, 1.), (34, 74, 1.), (77, 80, 1.), (66, 58, .8), (104, 88, 1.)], 2)
    s = Shape(); c = (240, 186, 130); H = 27; W_ = 15; y = 0; N = 15; a = np.linspace(0, math.pi, 13)       # the aqueduct
    for i in range(N + 1): s.box(i * W_, 0, -14, 3., 3.4, 14 + H - 7, c); s.box(i * W_, 0, H - 7.6, 3.8, 4.2, .7, np.array(c) * .9)
    for i in range(N):
        x = (i + .5) * W_; R = W_ / 2 - 1.5; v = [(x - R * math.cos(q), H - 7 + R * .82 * math.sin(q)) for q in a]
        for f in (-1.7, 1.7): V = [(p, f, z) for p, z in v] + [(p, f, H) for p, z in v]; s.add(V, [(j, j + 1, j + 14, j + 13) for j in range(12)], c, 0, 0)
        V = [(p, f, z) for p, z in v for f in (-1.7, 1.7)]; s.add(V, [(2 * j, 2 * j + 1, 2 * j + 3, 2 * j + 2) for j in range(12)], np.array(c) * .8, 0, 0)
    for f in (-1.7, 1.7): [s.add([(i * W_ - 1.5, f, H - 7), (i * W_ + 1.5, f, H - 7), (i * W_ + 1.5, f, H), (i * W_ - 1.5, f, H)], [(0, 1, 2, 3)], c, 0, 0) for i in range(N + 1)]
    s.box(N * W_ / 2, 0, H, N * W_ + 4, 4, 1.6, np.array(c) * 1.03); o = s.make(); p = at(h, 52, 235); o.location = p; o.rotation_euler = (0, 0, -.16); t = Shape(); t.box(0, 0, -2, 12, 12, 10, (252, 238, 214)); t.turn(np.stack([5.4 * np.cos(np.linspace(0, 1.57, 12)), 8 + 5.4 * np.sin(np.linspace(0, 1.57, 12))], -1), (226, 90, 70), n=26); t.box(8, -1, -2, 4.5, 4.5, 17, (252, 238, 214)); t.turn([(2.6, 15), (2., 17), (0, 18.4)], (226, 90, 70), (8, -1, 0), 20); t.join(house(9, 7, 4, (250, 210, 150), (200, 80, 50), 3), (-13, -2, 0)); t.make().location = at(h, 34, 200)
@place(20)
def labrador():
    begin(dict(k=.00035, near=(40, 90, 130), sun=(60, 150, 150), h=130., dirx=0., wave=.12))
    def ex(C, D, A, E, g):
        r = rnd(4); n = 1300; a = r.uniform(-34, 34, n); e = 2 + 42 * r.random(n); b = r.random(n) ** 6; H_, W_ = A.shape; k = W_ / 360; ix = (((a + 90) % 360) * k).astype(int); iy = ((90 - e) * k).astype(int)
        for dy in range(-1, 2):
            for dx in range(-1, 2): C[iy + dy, ix + dx] += np.array([.8, .95, 1.2]) * (b * 3.4 + .06)[:, None] * (1 if dx == dy == 0 else .45)
        for y0, am, ph, s, c1, c2 in ((7, 3.4, .3, 1.15, (40, 255, 170), (60, 120, 255)), (12.5, 3., 2.2, .8, (60, 255, 200), (190, 80, 255)), (4.5, 2., 4., .55, (110, 255, 150), (40, 200, 220))):
            low = y0 + am * np.sin(A * .12 + ph) + am * .5 * np.sin(A * .31 + ph * 2) + 1.6 * fbm(A * .2, 0 * A, 0, 3, .5, 8); q = E - low; ray = .55 + 1.1 * np.clip(fbm(A * 1.1 + E * .05, 0 * A + ph, 0, 4, .6, 3) + .25, 0, 1); f = np.where(q < 0, np.exp(q / .35), np.exp(-q / (4.6 * ray + 1.2))) * ray; f *= .5 + .7 * np.clip(fbm(A * .09, 0 * A + ph * 3, 0, 2, .5, 5) + .45, 0, 1); C += mix(lin(c1), lin(c2), ss(1, 10, q)) * (f * s * ss(.2, 3, E))[..., None]
        return C
    S = sky([(0, (50, 110, 140)), (5, (26, 66, 116)), (16, (14, 34, 86)), (45, (8, 18, 58)), (90, (6, 10, 40))], (30, 40), None, None, None, ex); sun(S, (170, 214, 255), 1.7, 3); sun([.0, .5, .85], (90, 255, 190), .9, 40)
    def base(X, Y): sh = ss(86, 116, Y - X * .05 + 12 * fbm(X / 26, Y / 26, 0, 3, .5, 6)); return 1.2 * fbm(X / 20, Y / 20, 0, 4, .45, 3) + .7 - 4.4 * sh + ss(560, 800, Y) * (12 + 150 * ridge(X / 400, Y / 400, 6, .5, 5))
    def col(X, Y, Z, st, r): s_ = soil(X, Y, [(0, (184, 206, 236)), (1, (244, 250, 255))]); rk = mix(crags(X, Y, Z, [(0, (50, 62, 84)), (1, (104, 118, 140))], 40), (60, 120, 230), ss(.18, .3, fbm(X / 5, Y / 5, Z / 5, 4, .5, 9)) * .6); return mix(s_, rk, ss(.26, .48, st + .2 * fbm(X / 40, Y / 40, 0, 4, .5, 6)))
    h, rd, off = meadow(20, base, col, (150, 176, 214), None, sc=(70, 84, 112)); water(-1.6, (10, 60, 84))
    pn = [pine(s, 12, ((24, 70, 66), (36, 92, 78), (56, 114, 92)), 6200, .24, snow=.55).make('p', 0) for s in range(4)]; put(pn, h, [(4, 36, 1.1), (124, 37, 1.15), (-1, 48, 1.3), (13, 60, 1.1), (116, 64, 1.15), (126, 66, 1.4), (6, 82, 1.3), (20, 96, 1.), (108, 100, 1.), (121, 98, 1.4), (0, 100, 1.5)], 3)
    s = Shape(); [s.lump((x, y, -1.5), (a, a * .7, b), (176, 226, 250), .55, i + 3, 4, 3, .9, 1, 3, (246, 252, 255)) for i, (x, y, a, b) in enumerate(((-70, 330, 24, 30), (60, 300, 20, 22), (130, 420, 32, 40), (-10, 480, 18, 20), (24, 180, 5, 4), (-34, 200, 6, 5)))]; [s.box(r_[0], r_[1], -1.62, r_[2], r_[2] * .8, .25, (226, 242, 255), r_[0]) for r_ in rnd(5).uniform((-60, 116, 2), (60, 200, 7), (26, 3))]
    p = at(h, 40, 92); s.make(); q = Shape(); q.join(house(7, 5.5, 3.2, (150, 96, 76), (236, 246, 255), 2, lit=1.), p, .25); q.make(); lamp(p + (0, -5, 2), (255, 176, 90), 700); lb = [stone(s, (40, 60, 100), (1.2, 1, .8), (70, 170, 240), .45).make('l', 0) for s in range(3)]; put(lb, h, [(9, 24, 1.1), (118, 23.5, 1.2), (54, 21, .5), (92, 62, .8), (28, 68, .8)], 2)
if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:]; import time
    import traceback
    for i in a[0].split(','):
        try: t = time.time(); P[int(i)](); t2 = time.time(); shoot(f'{SP}/bl/p{int(i):02d}', int(a[1]), int(a[2]), 5); print(f'PLACE {i} made {t2 - t:.0f}s, drawn {time.time() - t2:.0f}s', flush=True)
        except Exception as e: print('PLACE', i, 'FAILED', traceback.format_exc()[-500:], flush=True)
