"""what grows: each is made once or a few times, then set down wherever it is wanted"""
from kit import *
def rnd(s): return np.random.default_rng(s)
def ball(n, r, rn, shell=.55): d = nrm(rn.normal(size=(n, 3))); return d * (rn.uniform(shell, 1, n) ** .6)[:, None] * np.asarray(r, float), d
def broad(seed, h=8., c=((58, 96, 40), (80, 124, 48), (104, 146, 60)), bark=(84, 62, 48), w=1., n=5200, leaf=.34, bare=.32):
    s = Shape(); r = rnd(seed); top = h * bare; s.tube([(0, 0, -.3), (.05 * h * r.uniform(-1, 1) * .3, 0, top * .6), (r.uniform(-.03, .03) * h, r.uniform(-.03, .03) * h, top * 1.5)], (h * .045, h * .032, h * .022), bark); K = 9
    for i in range(K):
        a = i * 2.4 + r.uniform(-.4, .4); q = (i + .5) / K; R = h * .27 * w * math.sqrt(q) * 1.15; at = np.array([math.cos(a) * R, math.sin(a) * R, h * (.80 - .30 * q + r.uniform(-.04, .06))]); s.tube([(0, 0, top), at * (.5, .5, 1) * (1, 1, .82), at], (h * .018, h * .010, h * .004), bark, 5); P, N = ball(n // K, h * np.array([.20, .20, .15]) * w ** .5 * r.uniform(.85, 1.2), r); s.leaves(P + at, leaf * h / 8, np.asarray(c, float) * r.uniform(.82, 1.15), None, seed + i)
    return s
def pine(seed, h=11., c=((30, 66, 50), (40, 84, 56), (56, 104, 66)), n=5200, w=.24, bark=(92, 62, 46), snow=0.):
    s = Shape(); r = rnd(seed); s.tube([(0, 0, -.3), (0, 0, h * .97)], (h * .022, h * .003), bark, 6); L = 17; k = n // L
    for i in range(L):
        t = i / (L - 1); z = h * (.14 + .82 * t); R = h * w * (1 - t) ** .85 * r.uniform(.86, 1.12) + h * .012; m = max(30, int(k * (1.7 - 1.4 * t))); a = r.uniform(0, TAU, m); arms = np.round(a / TAU * 11) / 11 * TAU + r.normal(0, .11, m) + i; q = r.random(m) ** .6; P = np.stack([np.cos(arms) * q * R, np.sin(arms) * q * R, z - q * R * .36 + r.normal(0, h * .006, m) + (q ** 3) * R * .12], -1); N = np.stack([np.cos(arms), np.sin(arms), -.35 + 0 * q], -1); s.leaves(P, h * .034, c, N, seed * 50 + i, long=2.6, spread=.4)
        if snow: b = r.random(m) < snow; s.leaves(P[b] + (0, 0, h * .012), h * .040, ((236, 244, 255), (214, 228, 250)), N[b], seed * 50 + i + 900, long=1.8, spread=.2)
    return s
def palm(seed, h=9., lean=.25, c=((70, 118, 40), (96, 146, 52), (122, 164, 64)), fronds=17, bark=(128, 104, 80)):
    s = Shape(); r = rnd(seed); a = r.uniform(0, TAU) if lean > 0 else math.pi; l = abs(lean) * h; T = np.linspace(0, 1, 16); P = np.stack([math.cos(a) * l * T ** 1.7, math.sin(a) * l * T ** 1.7 * .4, h * T], -1); bc = np.asarray(bark, float) * (1 - .22 * (np.arange(16) % 2))[:, None]; s.tube(P, .19 - .08 * T + .10 * np.exp(-T * 14), bc, 8); top = P[-1]
    for i in range(fronds):
        b = i * 2.399 + r.uniform(-.2, .2); up = r.uniform(-.35, 1.05); Ln = h * .42 * r.uniform(.85, 1.1); t = np.linspace(0, 1, 34); out_ = t * math.cos(up * .8); z = np.sin(up) * t * .9 - (.55 + .35 * (1 - up)) * t ** 2.2; R = top + np.stack([math.cos(b) * out_ * Ln, math.sin(b) * out_ * Ln, z * Ln], -1); s.tube(R[::3], .035, (120, 130, 60), 4); d = nrm(np.gradient(R, axis=0)); side = nrm(np.cross(d, [0, 0, 1.])); w = Ln * .30 * np.sin(np.clip(t * 1.02 + .06, 0, 1) * math.pi) ** .6
        for k in (-1, 1): tip = R + side * k * w[:, None] * .86 + d * w[:, None] * .45 - np.array([0, 0, 1.]) * w[:, None] * .42; e = d * Ln * .022; v = np.stack([R - e, R + e, tip], 1)[1:].reshape(-1, 3); cc = np.asarray(c, float)[r.integers(0, len(c), 33)] * r.uniform(.8, 1.15); s.add(v, np.arange(len(v)).reshape(-1, 3), np.repeat(cc, 3, 0), 1, 0)
    s.lump(top - (0, 0, .15), .28, (110, 84, 44), .2, seed, 2); return s
def baobab(seed, h=15., c=((62, 104, 48), (84, 128, 54), (108, 148, 66)), bark=(176, 112, 92)):
    s = Shape(); r = rnd(seed); R = h * .105; z = np.linspace(-.02, .72, 22); p = R * (1.0 + .34 * np.exp(-(z + .02) * 16) + .10 * np.sin(z * 6 + seed) - .42 * ss(.45, .72, z)); cb = mix(np.asarray(bark, float) * .82, np.asarray(bark, float) * 1.1, np.linspace(0, 1, 22)); s.turn(np.stack([p, z * h], -1), cb, n=40, wob=.16, seed=seed)
    for i in range(11):
        a = i * 2.4 + r.uniform(-.3, .3); L = h * r.uniform(.17, .30); u = r.uniform(.25, .8); b = np.array([math.cos(a), math.sin(a), 0]); A = np.array([0, 0, h * r.uniform(.62, .70)]) + b * R * .4; B = A + b * L * .6 + (0, 0, L * u * .4); C = A + b * L + (0, 0, L * u); s.tube([A, B, C], (R * .30, R * .15, R * .06), bark, 7)
        for k in range(3): D = C + r.normal(0, h * .035, 3) * (1, 1, .4); P, N = ball(300, h * np.array([.075, .075, .032]), r, .3); s.leaves(P + D, h * .018, np.asarray(c, float) * r.uniform(.8, 1.15), None, seed * 40 + i * 3 + k)
    return s
def acacia(seed, h=6., c=((92, 112, 48), (118, 134, 58), (142, 150, 72)), bark=(96, 70, 54)):
    s = Shape(); r = rnd(seed); s.tube([(0, 0, -.2), (.1 * h * r.uniform(-1, 1), 0, h * .3), (.05 * h, 0, h * .48)], (h * .036, h * .026, h * .02), bark)
    for i in range(10):
        a = i * 2.4; q = math.sqrt((i + .4) / 10); D = np.array([math.cos(a) * q * h * .58, math.sin(a) * q * h * .58, h * (.93 - .10 * q * q + r.uniform(-.03, .03))]); s.tube([(.05 * h, 0, h * .45), D * (.55, .55, .78), D], (h * .015, h * .010, h * .004), bark, 5); P, N = ball(560, h * np.array([.21, .21, .055]), r, .2); s.leaves(P + D, h * .032, np.asarray(c, float) * r.uniform(.85, 1.12), None, seed * 30 + i)
    return s
def cypress(seed, h=9., c=((28, 62, 44), (40, 80, 52), (54, 96, 58)), w=.105): s = Shape(); r = rnd(seed); s.tube([(0, 0, -.2), (0, 0, h * .3)], h * .02, (90, 66, 50), 6); n = 4200; t = r.random(n) ** .8; a = r.uniform(0, TAU, n); R = h * w * np.sin(np.clip(t * .93 + .07, 0, 1) * math.pi) ** .62 * (1 - .35 * t) * r.uniform(.7, 1.05, n); P = np.stack([np.cos(a) * R, np.sin(a) * R, h * (.05 + .95 * t)], -1); return s.leaves(P, h * .032, c, np.stack([np.cos(a) * .3, np.sin(a) * .3, 1 + 0 * a], -1), seed, long=2.4, spread=.25)
def bamboo(seed, h=12., c=((74, 124, 58), (100, 152, 70), (132, 176, 84)), n=9):
    s = Shape(); r = rnd(seed)
    for i in range(n):
        x, y = r.normal(0, .55, 2); hh = h * r.uniform(.7, 1.05); b = r.uniform(0, TAU); l = r.uniform(.05, .18) * hh; t = np.linspace(0, 1, 15); P = np.stack([x + math.cos(b) * l * t ** 2.4, y + math.sin(b) * l * t ** 2.4, hh * t - .15 * l * t ** 4], -1); s.tube(P, .075 * (1 - .7 * t) + .012, np.asarray((118, 156, 72), float) * (1 - .3 * (np.arange(15) % 2))[:, None], 6); k = 260; q = r.uniform(.32, 1, k); at = np.stack([np.interp(q, t, P[:, j]) for j in range(3)], -1) + r.normal(0, .42, (k, 3)) * (1.25 - q[:, None] * .5); s.leaves(at, .17, c, np.stack([r.normal(0, 1, k), r.normal(0, 1, k), -.9 + 0 * q], -1), seed * 20 + i, long=4.2, spread=.3)
    return s
def bush(seed, r_=1., c=((60, 100, 44), (84, 128, 52), (110, 148, 66)), n=900, flower=None): s = Shape(); r = rnd(seed); P, N = ball(n, np.array([1, 1, .72]) * r_, r, .5); P = P * (1 + .25 * fbm(N[:, 0] * 2, N[:, 1] * 2, N[:, 2] * 2, 3, .5, seed))[:, None]; P[:, 2] = np.abs(P[:, 2]); s.leaves(P, r_ * .16, c, None, seed); flower and s.leaves(P[:n // 6] * 1.05, r_ * .15, flower, None, seed + 1, 0, 1.); return s
def grass(seed, c=((110, 140, 60), (140, 164, 78), (170, 180, 96)), h=.55, n=46, r_=.35, w=.028, head=None): s = Shape(); r = rnd(seed); a = r.uniform(0, TAU, n); q = r.random(n) ** .5 * r_; B = np.stack([np.cos(a) * q, np.sin(a) * q, 0 * a], -1); L = h * r.uniform(.6, 1.15, n); d = np.stack([np.cos(a) * r.uniform(.1, .55, n), np.sin(a) * r.uniform(.1, .55, n), np.ones(n)], -1) * L[:, None]; e = np.stack([-np.sin(a), np.cos(a), 0 * a], -1) * w; m = B + d * .55 * (.7, .7, 1.1); v = np.stack([B - e, B + e, m + e * .7, B + d, m - e * .7], 1).reshape(-1, 3); i = np.arange(n)[:, None] * 5; f = np.concatenate([i + [0, 1, 2], i + [0, 2, 4], i + [4, 2, 3]]); cc = np.asarray(c, float)[r.integers(0, len(c), n)]; k = np.array([.62, .62, .95, 1.2, .95]); s.add(v, f, (cc[:, None] * k[None, :, None]).reshape(-1, 3), 1, 0); head is not None and s.leaves(B + d, w * 2.6, head, None, seed, 0, 1.3); return s
def flower(seed, c, h=.4, n=9, r_=.3, stem=(80, 130, 60), size=.11): s = grass(seed, ((70, 116, 50), (96, 140, 60)), h * .8, 16, r_); r = rnd(seed + 5); a = r.uniform(0, TAU, n); q = r.random(n) ** .5 * r_; P = np.stack([np.cos(a) * q, np.sin(a) * q, h * r.uniform(.7, 1.15, n)], -1); [s.leaves(P + r.normal(0, size * .35, P.shape), size, c, None, seed + k, 0, 1.1) for k in range(4)]; return s
def stone(seed, c=(150, 142, 134), r_=(1, .85, .62), c2=None, amp=.32): return Shape().lump((0, 0, .18), r_, c, amp, seed, 4, 3, 1.0, 0, 5, c2)
def agave(seed, c=((96, 136, 120), (120, 160, 138)), n=26, L=1.):
    s = Shape(); r = rnd(seed)
    for i in range(n): a = i * 2.4; u = .15 + 1.15 * (1 - i / n) ; u = 1.35 - u; d = np.array([math.cos(a) * math.cos(u), math.sin(a) * math.cos(u), math.sin(u)]); e = np.array([-math.sin(a), math.cos(a), 0]) * L * .085; m = d * L * .5; s.add([-e * .7, e * .7, m + e, d * L + (0, 0, .04), m - e], [(0, 1, 2), (0, 2, 4), (4, 2, 3)], np.asarray(c, float)[i % len(c)] * r.uniform(.85, 1.1), 0, 0)
    return s
def cactus(seed, h=5., c=(74, 118, 74)):
    s = Shape(); r = rnd(seed); n = 22; a = np.arange(n) / n * TAU
    def rib(P, R):
        P = np.asarray(P, float); K = len(P); s.tube(P, R, c, 12)
    t = np.linspace(0, 1, 14); prof = lambda R, k: R * np.sqrt(np.clip(1 - np.clip((k - .9) / .1, 0, 1) ** 2, .02, 1)); rib(np.stack([0 * t, 0 * t, h * t], -1), prof(h * .055, t))
    for i in range(r.integers(2, 5)): b = r.uniform(0, TAU); z = h * r.uniform(.3, .55); L = h * r.uniform(.25, .42); d = np.array([math.cos(b), math.sin(b), 0]); q = np.linspace(0, 1, 12); P = np.array([0, 0, z]) + d * (h * .15 * np.minimum(q * 2.4, 1))[:, None] + np.array([0, 0, 1.]) * (L * np.clip(q - .25, 0, 1) ** 1.1 * 1.3)[:, None]; rib(P, prof(h * .038, q))
    return s
