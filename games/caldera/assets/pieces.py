"""Everything that stands, hangs or flies in the rooms, each painted 8 times larger. python3 assets/pieces.py, then `mote bake`."""
import sys
import paint
from paint import *
paint.S = 8; S = 8
cos, sin = math.cos, math.sin
class Bit(Canvas):
    def __init__(s, w, h): super().__init__(w, h); s.a[:] = -999
    def glow(s, x, y, r, c, k, ry=None): on = s.a[..., 0] > -900; b = s.a.copy(); super().glow(x, y, r, c, k, ry); s.a[~on] = b[~on]
    def disc(s, x, y, r, col, ry=None, rot=0): s.ball(x, y, r, ry or r, ramp(*col), rot=rot)
    def flat(s, x, y, r, c, k=1.): m = np.hypot(s.x - x, s.y - y) < r; s.a[m] = np.where(s.a[m] > -900, s.a[m], 0) * (1 - k) + C(c) * k
    def ring(s, x, y, r, w, col, **k): s.stroke([(x + r * cos(t), y + r * sin(t)) for t in np.linspace(-PI / 2, 1.5 * PI, 33)], w, ramp(*col) if not callable(col) else col, **k)
    def out(s, edge=None, sharp=.7):
        on = s.a[..., 0] > -900; k = on.reshape(s.h, S, s.w, S).mean((1, 3)); a = np.where(on[..., None], s.a, 0).clip(0, 255).reshape(s.h, S, s.w, S, 3).mean((1, 3)) / np.maximum(k, 1e-3)[..., None]; m = k > .5; mm = blur(m.astype(float), 1.) + 1e-6; soft = np.dstack([blur(a[..., i] * m, 1.) / mm for i in range(3)]); a = (a + (a - soft) * sharp).clip(0, 255)
        edge = None      # the author: no black borders, on anything
        if edge: p = np.pad(m, 1); e = ~m & (p[:-2, 1:-1] | p[2:, 1:-1] | p[1:-1, :-2] | p[1:-1, 2:]); a[e] = C(edge); m = m | e
        return np.dstack([np.where(m[..., None], a, 0), m * 255.])
def sheet(cells, name, n=255):
    a = np.hstack(cells) if not isinstance(cells[0], list) else np.vstack([np.hstack(r) for r in cells]); q = np.array([8, 4, 8]); rgb = (np.round(a[..., :3] / q) * q).clip(0, 248).astype(np.uint8); k = a[..., 3] > 0
    if len(np.unique(rgb[k], axis=0)) > n: P = Image.fromarray(rgb[k][None]).quantize(n, Image.MEDIANCUT, dither=0); rgb = np.array(Image.fromarray(rgb).quantize(palette=P, dither=0).convert('RGB')) // q * q
    rgb = np.where(k[..., None], rgb, 0).astype(np.uint8); Image.fromarray(np.dstack([rgb, (k * 255).astype(np.uint8)])).save(os.path.join(HERE, name + '.png')); return a
FIRE = ('7a1c10', 'e0501c', 'ffa838', 'fff0a0'); COLD = ('0c3468', '2478c8', '70ccff', 'eafcff'); GOLD = ('4a2410', 'a86428', 'f0b850', 'fff4b8'); IRON = ('181420', '464050', '8a8494', 'dcd8e4')
def petals(c, x, y, r, n, w, col, a0=0., curl=0.):
    for i in range(n): a = a0 + i * 2 * PI / n; c.stroke([(x + cos(a) * r * .15, y + sin(a) * r * .15), (x + cos(a + curl) * r * .6, y + sin(a + curl) * r * .6), (x + cos(a) * r, y + sin(a) * r)], lambda t: w * (sin(t * PI * .82 + .42)) ** .8, ramp(*col), .55)
# ---------------------------------------------------------------- bumpers: one per realm, at rest and struck
def bump(r, on):
    c = Bit(21, 21); x = y = 10.5
    if r == 0:                                                                # a great mushroom seen from above
        c.disc(x, y, 8.8, ('0c3a3c', '1c8a7c', '6af0d0', 'e8fff4') if not on else ('2a8a7c', '7affe0', 'e0fff8', 'ffffff')); [c.stroke([(x + cos(a) * 3.4, y + sin(a) * 3.4), (x + cos(a) * 8.4, y + sin(a) * 8.4)], .22, '0a4a48' if not on else '4ad0b8', 0, k=.55) for a in np.linspace(0, 2 * PI, 19)[:-1]]
        for a, q, s in ((-2.3, 5.6, 1.5), (-.9, 5.4, 1.1), (.5, 5.8, 1.4), (1.9, 5.6, 1.2), (3.3, 5.9, 1.)): c.disc(x + cos(a) * q, y + sin(a) * q, s, ('8ae8c8', 'f0fff0', 'ffffff'))
        c.disc(x, y, 2.8, ('58d8b8', 'd8fff0', 'ffffff'))
    elif r == 1:                                                              # a brass boiler with a hot dial
        c.disc(x, y, 8.9, GOLD); c.ring(x, y, 7.2, .7, ('5a3018', '8a5020', '5a3018'), round_=.8); [c.disc(x + cos(a) * 7.2, y + sin(a) * 7.2, .8, ('6a3a18', 'ffd880', 'ffffff')) for a in np.linspace(0, 2 * PI, 9)[:-1]]; c.disc(x, y, 4.9, ('2a1410', '4a2018', '7a3820')); c.disc(x, y, 4., FIRE if not on else ('ffb040', 'fff0a0', 'ffffff')); [c.stroke([(x + i * 1.9, y - 3.6), (x + i * 1.9, y + 3.6)], .35, '2a1410', 0) for i in (-1, 0, 1)] if not on else 0
    elif r == 2:                                                              # a cut gem
        n = 8; R = [(x + cos(a) * 9, y + sin(a) * 9) for a in np.linspace(PI / 8, 2 * PI + PI / 8, n + 1)]; Q = [(x + cos(a) * 4.6, y + sin(a) * 4.6) for a in np.linspace(PI / 8, 2 * PI + PI / 8, n + 1)]; q = ramp('3a1a86', '7a40d8', 'c890ff', 'fff0ff') if not on else ramp('a060ff', 'e0b0ff', 'ffffff')
        for i in range(n): a = PI / 8 + (i + .5) * 2 * PI / n; l = .5 - .5 * cos(a - PI / 4 - .3); c.shape([R[i], R[i + 1], Q[i + 1], Q[i]], q(np.array([.1 + .85 * l]))[0]); c.stroke([R[i], Q[i]], .2, 'f4e4ff', 0, k=.7)
        c.shape(Q, lambda t: q(.95 - .6 * t), grad=((x - 4, y - 4), (x + 4, y + 4))); c.stroke([Q[4], Q[5], Q[6]], .3, 'ffffff', 0)
    elif r == 3:                                                              # a camellia
        P = ('5a0c1c', 'c02038', 'ff5a60', 'ffc8c0') if not on else ('d83850', 'ff8080', 'ffe0d8', 'ffffff'); petals(c, x, y, 9.6, 6, 3.6, P, .3); petals(c, x, y, 7, 5, 2.8, P, .9); petals(c, x, y, 4.6, 4, 2., P, .2); [c.disc(x + cos(a) * 1.7, y + sin(a) * 1.7, .55, ('c88020', 'ffe060', 'ffffc0')) for a in np.linspace(0, 2 * PI, 8)[:-1]]; c.disc(x, y, 1., ('d89020', 'fff080'))
    else:                                                                     # a black sun with a burning heart
        [c.shape([(x + cos(a - .2) * 6, y + sin(a - .2) * 6), (x + cos(a) * 9.9, y + sin(a) * 9.9), (x + cos(a + .2) * 6, y + sin(a + .2) * 6)], ramp('fff0a0', 'ff9a30', 'c03010'), grad=((x + cos(a) * 9.9, y + sin(a) * 9.9), (x, y))) for a in np.linspace(0, 2 * PI, 13)[:-1]]; c.disc(x, y, 7.2, ('0c0810', '2c2028', '5e4a50', 'c0a090')); c.ring(x, y, 6., .4, ('ffb040', 'ff5a18', 'ffb040'), round_=0); c.disc(x, y, 3.6, FIRE if not on else ('ffd060', 'fffbd0', 'ffffff')); c.disc(x, y, 1.6, ('ffd060', 'ffffff'))
    return c.out()
# ---------------------------------------------------------------- targets: burning, cooled, asleep
def rune(r, st):
    c = Bit(15, 15); x = y = 7.5; F = (FIRE, COLD, ('201c28', '3a3644', '605a6c', '8c8698'))[st]; T = [ramp(*F)(np.array([q]))[0] for q in (0, .35, .7, 1)]; D = (('3a1410', '7a3a20', 'c07838'), ('0a2038', '2a5a80', '78b0d0'), ('16121c', '2e2a36', '4a4454'))[st]
    if r == 0:                                                                # a seed pod, split by its light
        c.disc(x, y, 6.6, D); [c.stroke([(x + cos(a) * 6.3, y + sin(a) * 6.3), (x + cos(a + .35) * 4, y + sin(a + .35) * 4), (x + cos(a) * 1, y + sin(a) * 1)], lambda t: .85 * sin(t * PI * .8 + .4), ramp(T[1], T[2], T[3]), 0) for a in np.linspace(-PI / 2, 1.5 * PI, 6)[:-1]]; c.disc(x, y, 2.5, (T[1], T[2], T[3]))
    elif r == 1:                                                              # a brand in an iron plate
        P = [(x + cos(a) * 7, y + sin(a) * 7) for a in np.linspace(PI / 8, 2 * PI + PI / 8, 9)]; c.shape(P, ramp(D[2], D[1], D[0]), grad=((2, 1), (12, 14))); c.stroke(P, .5, ramp(D[2], D[2], D[0], D[2]), 0); c.disc(x, y, 4.5, (D[0], D[0], D[1])); c.stroke([(x, y - 3.6), (x, y + 3.6)], .85, ramp(T[2], T[3], T[2]), 0); c.stroke([(x - 3.2, y - 1), (x, y - 3.2), (x + 3.2, y - 1)], .75, ramp(T[1], T[3], T[1]), 0); c.stroke([(x - 2.6, y + 2.2), (x + 2.6, y + 2.2)], .7, ramp(T[1], T[2], T[1]), 0)
    elif r == 2:                                                              # a star of glass
        for i in range(8): a = i * PI / 4 - PI / 2; R1 = 7.3 if i % 2 == 0 else 5.2; [c.shape([(x, y), (x + cos(a) * R1, y + sin(a) * R1), (x + cos(a + s * PI / 8) * 3.9, y + sin(a + s * PI / 8) * 3.9)], T[k]) for s, k in ((-1, 2 if sin(a) < .3 else 1), (1, 1 if sin(a) < .3 else 0))]
        c.disc(x, y, 2.6, (T[2], T[3], 'ffffff' if st < 2 else T[3]))
    elif r == 3:                                                              # a paper charm on a ring
        c.ring(x, y, 5.9, 1.1, D, round_=.8); c.shape([(x - 3, y - 4.6), (x + 3, y - 4.6), (x + 3, y + 4.8), (x, y + 3.6), (x - 3, y + 4.8)], ramp('fff4dc', 'd8c0a8') if st < 2 else ramp('8a8088', '5a525c'), grad=((4, 2), (11, 13))); c.disc(x, y - 1, 2.2, (T[0], T[1], T[2])); c.disc(x, y - 1, 1., (T[2], T[3])); c.stroke([(x, y + 1.6), (x, y + 3.2)], .5, T[1], 0)
    else:                                                                     # an eye of the mountain
        c.disc(x, y, 6.8, ('0c0810', '2c2028', '5e4a50', '9a8080')); m = ((c.x - x) / 5.8) ** 2 + ((np.abs(c.y - y) + 1.2) / 4.6) ** 2 < 1; q = ramp(T[3], T[2], T[1], T[0])((np.hypot(c.x - x, c.y - y) / 5.6).clip(0, 1)); c.a[m] = q[m]; c.stroke([(x, y - 2.8), (x, y + 2.8)], lambda t: .9 * sin(t * PI) + .1, '140810', 0)
    return c.out()
def lamp(r, st):                                                              # a light that only needs a pass: seed pod, miner's lamp, star, paper, cage
    from realms import dab, tone, leaves
    c = Bit(15, 19); x, y = 7.5, 10.4; F = (('8a2408', 'f07018', 'ffc048', 'fffbd8'), ('0c3a78', '2c90e0', '90e0ff', 'ffffff'))[st]; R = np.random.RandomState(r); ball_ = lambda q, w: [c.ball(x, y, q, w, ramp(*F), lx=-.2, ly=-.25), [dab(c, x + u * q * .85, y + v * w * .85, PI / 2 + u * .8, 2.4, .42, tone(F, .92 - .5 * (u * u + v * v) - .12 * u + R.uniform(-.1, .1))) for u, v in R.uniform(-1, 1, (46, 2)) if u * u + v * v < 1]]
    if r == 0:
        G = ('0f3a24', '2f7a44', '78c870', 'd8ffb0'); c.stroke([(x, 0), (x + .8, 2.6), (x, 5)], .55, ramp(*G[1:]), .5); ball_(4.6, 5.8); [c.stroke([(x, 4.4), (x + s * q, y - 1.5), (x + s * q * .8, y + 5.4)], lambda t: 1.3 * sin(t * PI * .86 + .3), ramp(G[2], G[1], G[0]) if s > 0 else ramp(G[3], G[2], G[1]), .7) for s, q in ((-1, 5.2), (1, 5.2))]; [dab(c, x, 4.6, a, 3.6, .7, tone(G, .75 - .2 * cos(a)), .4) for a in (.25, 1.1, 2.1, 2.9)]
    elif r == 1:
        c.ring(x, 2., 1.5, .5, GOLD[1:]); c.shape([(x - 4.6, 6), (x - 2, 3.4), (x + 2, 3.4), (x + 4.6, 6)], ramp(GOLD[3], GOLD[1], GOLD[0]), grad=((x - 4, 4), (x + 4, 6))); ball_(4.2, 4.6); [c.stroke([(x + s * 4.4, 6), (x + s * 4.9, y), (x + s * 4.4, 15)], .62, ramp(GOLD[3 if s < 0 else 2], GOLD[1]), .7) for s in (-1, 1)]; c.stroke([(x, 6), (x, 15)], .3, GOLD[1], 0, k=.7); form_(c, x, 16, 5.2, 1.7, GOLD, 40, 3); c.ball(x, 3.6, 1.3, 1., ramp(*GOLD[1:]))
    elif r == 2:
        for i in range(10): a = i * PI / 5 - PI / 2; q = 7.2 if i % 2 == 0 else 3.4; [c.shape([(x, y), (x + cos(a) * q, y + sin(a) * q), (x + cos(a + s * PI / 5) * (3.4 if i % 2 == 0 else 7.2) * (1 if i % 2 == 0 else .0) + (0 if i % 2 == 0 else cos(a + s * PI / 5) * 3.4), y + sin(a + s * PI / 5) * 3.4)], tone(F, .80 - .30 * cos(a + s * .3 - .9) + (.1 if s < 0 else -.12))) for s in (-1, 1)] if i % 2 == 0 else 0
        c.ball(x, y, 2.6, 2.6, ramp(F[2], 'ffffff')); [dab(c, x, y, i * 2 * PI / 5 - PI / 2, 6.4, .34, C('ffffff')) for i in range(5)]; c.stroke([(x, 0), (x, 3.4)], .3, 'c8b0ff', 0)
    elif r == 3:
        ball_(5.2, 5.4); [c.stroke([(x - 5.2 * cos(q), y + 5.4 * sin(q)), (x, y + 5.4 * sin(q) + .7), (x + 5.2 * cos(q), y + 5.4 * sin(q))], .26, F[0], 0, k=.6) for q in (-.85, -.45, -.05, .35, .75)]; [form_(c, x, q, 2.8, .95, ('2a1210', '6a2c20', 'c06840'), 16, 4) for q in (4.8, 16)]; c.stroke([(x, 1), (x, 4.4)], .4, 'c06840', 0); c.stroke([(x, 16.6), (x - .4, 18.8)], .6, ramp('f05038', '8a1c18'), 0); dab(c, x, y - 2.4, PI / 2, 4.4, .8, C(F[0]), 0, .55); dab(c, x - 1.6, y - .6, .1, 3.2, .6, C(F[0]), 0, .55)
    else:
        IR = ('140e16', '40343c', '8a747a', 'e0c8c0'); c.ring(x, 2.4, 1.7, .6, IR[1:]); ball_(4., 4.8); [c.stroke([(x, 4), (x + u * 5.4, y - 1), (x + u * 4.4, 15.4)], .55, ramp(IR[3], IR[2], IR[1]) if u < 0 else ramp(IR[2], IR[1]), .7) for u in (-1, -.42, .42, 1)]; form_(c, x, 4.4, 3.2, 1.2, IR, 20, 5); form_(c, x, 16, 4.8, 1.6, IR, 34, 6); [dab(c, x + s * 4.6, 15.4, PI / 2 - s * .4, 2.8, .6, C(IR[2])) for s in (-1, 1)]
    return c.out()
def form_(c, *a, **k): from people import form; form(c, *a, **k)
def block(k, st):                                                             # a lump of crystal; or basalt with fire caught in it
    from realms import dab, tone
    c = Bit(15, 15); x = y = 7.5; R = np.random.RandomState(3 + k)
    K = ('5a0c10', 'd04018', 'ff9838', 'ffe48c', 'ffffff') if k == 0 else ('100a10', '30242c', '64505a', 'a88c8c', 'f0d8c8'); P = [(2.2, 5.4), (5, 1.6), (10.4, 1.2), (13.4, 5), (13, 10.2), (9.6, 13.6), (4.4, 13.2), (1.4, 9.6)]; M = (6.4, 6.2); N = (9.4, 9.2)
    F = [([P[0], P[1], M], .82), ([P[1], P[2], M], 1.), ([P[2], P[3], N, M], .62), ([P[3], P[4], N], .32), ([P[4], P[5], N], .14), ([P[5], P[6], M, N], .30), ([P[6], P[7], M], .46), ([P[7], P[0], M], .64)]
    for Q_, t in F:
        c.shape(Q_, tone(K, t)); m = c.mask(Q_); keep = c.a.copy(); cx, cy = np.mean(Q_, 0); [dab(c, cx + R.uniform(-3, 3), cy + R.uniform(-3, 3), .8 + t, R.uniform(1.6, 3.6), .4, tone(K, t + R.uniform(-.16, .16))) for _ in range(22)]; c.a[~m] = keep[~m]
    [c.stroke([a, b], .2, tone(K, 1.), 0, k=.75) for a, b in ((M, P[1]), (M, P[0]), (M, P[2]), (M, N))]
    if k: [c.stroke(l, w, ramp('ffd860', 'ff7018', 'ffb040'), 0) for l, w in (([(4, 3), (6.4, 6.2), (5, 9.4), (7, 13)], .55), ([(6.4, 6.2), (9.4, 9.2), (12.6, 8)], .5), ([(9.4, 9.2), (9.8, 12.6)], .4))]
    if st: [c.stroke(l, .5, 'fffbe0' if k == 0 else 'fff0a0', 0) for l in ([(2.6, 3.4), (5.4, 6.6), (4.2, 9), (6.6, 12.8)], [(12.4, 3.4), (9, 5.6), (10.6, 8.4), (13, 10)], [(5.4, 6.6), (9, 5.6)])]
    return c.out()
def bell(st):
    c = Bit(23, 23); x = 11.5; B = (('4a1c10', 'a8481c', 'f09a40', 'fff0b0'), ('5a1c10', 'c84c18', 'ff9a38', 'fff4b0'), ('7a1c0c', 'e85018', 'ffb040', 'fffcd0'), ('10303c', '2a7a90', '8ae0e0', 'f0ffff'))[st]; c.ring(x, 3.2, 2., .8, B)
    P = [(x - 2.4, 4.4), (x + 2.4, 4.4), (x + 5.4, 7), (x + 6.6, 13), (x + 9.4, 18.6), (x - 9.4, 18.6), (x - 6.6, 13), (x - 5.4, 7)]; m = c.mask(P, True); u = ((c.x - x) / 9.4); l = (.72 - .55 * (u + .35) ** 2 * 1.6 - .1 * (c.y - 5) / 14).clip(0, 1); c.a[m] = ramp(*B)(l)[m]
    for yy, w in ((8.2, 5.6), (15.4, 7.8)): c.stroke([(x - w, yy), (x, yy + .9), (x + w, yy)], .4, B[0], 0, k=.8); c.stroke([(x - w, yy + .8), (x, yy + 1.7), (x + w, yy + .8)], .25, B[3], 0, k=.6)
    [c.disc(x + i * 3.1, 12.2 + .25 * (2 - abs(i)), 1.05, (B[1], B[3], 'ffffff')) for i in (-1, 0, 1)]; c.stroke([(x - 9.6, 18.4), (x, 19.4), (x + 9.6, 18.4)], 1.1, ramp(B[1], B[3], B[1], B[0]), .7); c.disc(x, 20.6, 1.9, (B[0], B[1], B[2]))
    if 0 < st < 3: [c.stroke(q, .4 * st, ramp('fff8c0', 'ffd060'), 0) for q in ([(8, 6), (9.5, 10), (7.5, 13), (9, 17.6)], [(15.5, 8), (14, 12), (16, 15), (15, 18)])[:st]]
    return c.out()
def gearp():
    c = Bit(29, 29); from paint import gear
    c.a[:] = 0; c2 = Canvas(29, 29); c2.a[:] = -9999; gear(c2, 14.5, 14.5, 13., 10, ('2a1410', '8a4c24', 'e0a050', 'fff0b0'), spokes=5, hole=.32); on = c2.a[..., 0] > -900; c.a[:] = np.where(on[..., None], c2.a, -999); c.ring(14.5, 14.5, 10.6, .45, ('5a2c14', 'c07c38', '5a2c14')); [c.disc(14.5 + cos(a) * 10.6, 14.5 + sin(a) * 10.6, .8, ('7a4018', 'ffe8a0', 'ffffff')) for a in np.linspace(.3, 2 * PI + .3, 6)[:-1]]; c.disc(14.5, 14.5, 3.6, ('3a1c14', 'b06a30', 'ffe0a0')); c.disc(14.5, 14.5, 1.5, ('140a0c', '4a2a1c')); return c.out()
def cup(st):                                                                  # an offering cup: burning, cooled
    c = Bit(21, 19); x = 10.5; F = (FIRE, COLD)[st]; c.stroke([(x, 10), (x, 15)], 1.4, ramp(*GOLD), .9); c.disc(x, 12.4, 1.8, GOLD, 1.1); c.shape([(x - 5.4, 17.4), (x - 3, 15), (x + 3, 15), (x + 5.4, 17.4)], ramp(GOLD[3], GOLD[1], GOLD[0]), grad=((x - 5, 15), (x + 5, 17))); m = (((c.x - x) / 9.2) ** 2 + ((c.y - 5.2) / 6.8) ** 2 < 1) & (c.y > 5.2); u = (c.x - x) / 9.2; c.a[m] = ramp(*GOLD)((.75 - .7 * (u + .3) ** 2 - .4 * (c.y - 5.2) / 7).clip(0, 1))[m]
    [c.stroke([(x + s * 8.6, 6), (x + s * 9.8, 3.4), (x + s * 7.8, 8.6)], .5, ramp(*GOLD), .6) for s in (-1, 1)]; [c.disc(x + i * 4, 8.6 - abs(i) * .7, .9, (F[1], F[3], 'ffffff')) for i in (-1, 0, 1)]; c.disc(x, 5.2, 9.2, (GOLD[1], GOLD[3], GOLD[2]), 2.5); c.disc(x, 5.4, 7.6, F, 1.8); [c.stroke([(x + i * 3, 5), (x + i * 3.6 + .8, 2.6), (x + i * 2.6, .8)], lambda t: 1.3 * (1 - t) + .1, ramp(F[1], F[2], F[3]), 0) for i in ((-1, 0, 1) if st == 0 else ())]; return c.out()
def clam(st):                                                                 # a clam that keeps a pearl: open, holding, asleep
    c = Bit(23, 21); x = 11.5; K = ('4a2860', 'a860b0', 'f0b0e0', 'fff4ff') if st < 2 else ('3a3448', '6a6078', 'a8a0b4', 'dcd8e4')
    def shell(y0, up, h): [c.stroke([(x, y0), (x + i * 1.6, y0 + up * h * .6), (x + i * 2.45, y0 + up * h * (1 - .035 * i * i))], lambda t: .5 + 1.35 * t, ramp(K[0], K[1], K[2] if i % 2 else K[3]), .7) for i in (-4, 4, -3, 3, -2, 2, -1, 1, 0)]
    if st < 2: shell(15, -1, 13); c.disc(x, 13.6, 8.6, ('5a1c48', 'c04888', 'ff98b8'), 3.6); (c.disc(x, 11.6, 3.6, ('5a8ad0', 'c8ecff', 'ffffff')) if st else [c.disc(x + q, 13, .7, ('ff90b0', 'ffffff')) for q in (-4, 0, 4)]); shell(20, -1, 5.4)
    else: shell(18.5, -1, 9.6); c.stroke([(x - 9, 14.6), (x, 17), (x + 9, 14.6)], .5, '2a1c38', 0)
    return c.out()
def swirl(f):
    c = Bit(23, 23); x = y = 11.5; d = np.hypot(c.x - x, c.y - y); a = np.arctan2(c.y - y, c.x - x); m = d < 10.4 + .6 * np.sin(a * 5 + f); w = np.sin(a * 3 + d * .95 - f * 2 * PI / 6 * 1.); q = ((w * .5 + .5) ** 1.3 * (d / 10.4) ** .5 + .15).clip(0, 1); c.a[m] = ramp('100626', '3a1a86', '8a50f0', 'e0c0ff', 'ffffff')(q)[m]; k = d < 2.6; c.a[k] = ramp('ffffff', 'c0a0ff', '4a20a0')(d / 2.6)[k]; return c.out('1a0a3a')
def foe(r, f):
    c = Bit(21, 19); x, y = 10.5, 10; u = (-1, 1)[f]
    if r == 0:                                                                # a root beetle
        [c.stroke([(x + s * 4, y + q), (x + s * 7.4, y + q - 1 + u * s * .6), (x + s * 9, y + q + 2.4 - u * s * .5)], .55, ramp('5a2c18', 'c07838'), .5) for s in (-1, 1) for q in (-2, 1, 4)]; [c.stroke([(x + s * 2, y - 5), (x + s * 5, y - 9), (x + s * 2.4, y - 9.4)], lambda t: 1.1 * (1 - .6 * t), ramp('4a1c10', 'd87830', 'ffe0a0')) for s in (-1, 1)]; c.disc(x, y - 3.6, 3.9, ('2a100c', '7a3418', 'e89040'), 3.); [c.ball(x + s * 2.6, y + 1.8, 4.6, 6.2, ramp('5a1008', 'd84418', 'ffa040', 'fff0b0'), rot=-s * .16) for s in (1, -1)]; c.stroke([(x, y - 3), (x, y + 7.6)], .35, '3a0c08', 0); [c.disc(x + s * 3.2, y + q, .9, ('fff0a0', 'ffffff')) for s in (-1, 1) for q in (0, 3.4)]; [c.disc(x + s * 1.8, y - 4.8, .9, ('ffff90', 'ffffff')) for s in (-1, 1)]
    elif r == 1:                                                              # a soot imp with a spanner
        [c.stroke([(x + i * 2.2, y - 2), (x + i * 3.4 + u * .4, y - 6), (x + i * 2.6, y - 9)], lambda t: 1.9 * (1 - t) + .1, ramp('c02c10', 'ff8a28', 'fff0a0'), 0) for i in (-1.4, 0, 1.4)]; c.disc(x, y + 1.4, 6.3, ('0c080c', '2c2226', '5a4848', '8a7470')); [c.stroke([(x + s * 5, y + 3), (x + s * 8, y + 1 - u * s * 1.4), (x + s * 9, y - 1.6 - u * s * 1.6)], 1., ramp('1c1418', '4a3a3c'), .6) for s in (-1, 1)]; [c.disc(x + s * 2.6, y + .4, 1.9, ('ff8020', 'ffe880', 'ffffff')) for s in (-1, 1)]; [c.disc(x + s * 2.6 + .3, y + .6, .75, ('200808', '200808')) for s in (-1, 1)]; c.stroke([(x - 3, y + 4.4), (x, y + 5.4), (x + 3, y + 4.4)], .6, 'ffb040', 0); [c.stroke([(x + s * 2, y + 7), (x + s * 2.6, y + 8.6)], .9, '2a1c1e', 0) for s in (-1, 1)]
    elif r == 2:                                                              # a paper-lantern bat
        for s in (-1, 1): q = u * 2; T = [(x + s * 2, y - 1), (x + s * 5, y - 6 - q), (x + s * 10, y - 6 - q), (x + s * 9.6, y + 2), (x + s * 7.6, y + .6), (x + s * 6.6, y + 5), (x + s * 4.4, y + 3.4), (x + s * 2, y + 7)]; c.shape(T, ramp('ffc080', 'c03060', '4a1058'), grad=((x, y), (x + s * 10, y - 2))); [c.stroke([(x + s * 2, y), T[i]], .22, 'ffe0b0', 0) for i in (2, 4, 6)]
        c.disc(x, y + 1, 3.6, ('8a1c30', 'f06040', 'ffc070', 'fff0c0'), 4.8); [c.shape([(x + s * .8, y - 2.6), (x + s * 2.6, y - 7), (x + s * 3.2, y - 1.8)], ramp('ffb070', '8a1c40'), grad=((x + s * 2.6, y - 7), (x, y))) for s in (-1, 1)]; [c.disc(x + s * 1.5, y - .6, 1., ('ffff80', 'ffffff')) for s in (-1, 1)]; c.stroke([(x - 1.3, y + 2.2), (x, y + 3), (x + 1.3, y + 2.2)], .35, '4a0818', 0)
    elif r == 3:                                                              # an ember moth
        for s in (-1, 1): q = u * 1.2; petals_ = [((x + s * 9.4, y - 5 - q), 3.2, ('5a1c10', 'd8501c', 'ffb050', 'fff0b0')), ((x + s * 7.6, y + 4.4 + q * .5), 2.6, ('4a1410', 'b83c18', 'ff9040'))]; [c.stroke([(x + s, y), ((x + p[0]) / 2 + s, (y + p[1]) / 2 - 1), p], lambda t, w=w: w * sin(t * PI * .8 + .25), ramp(*col), .5) for p, w, col in petals_]; c.disc(x + s * 7, y - 3.6 - q, 1.3, ('2a0808', '2a0808')); c.disc(x + s * 7, y - 3.6 - q, .7, ('ffffa0', 'ffffff')); c.stroke([(x + s * .6, y - 4), (x + s * 2, y - 7), (x + s * 4, y - 8.4)], .3, 'ffd090', 0)
        c.stroke([(x, y - 4.4), (x, y + 1), (x, y + 6.4)], lambda t: 1.9 * sin(t * PI * .75 + .5), ramp('fff0c0', 'c06830', '3a1410'), .8); [c.disc(x + s * 1., y - 3.8, .7, ('300808', '802020')) for s in (-1, 1)]
    else:                                                                     # a cinder spirit
        [c.stroke([(x + i * 1.9, y + 3), (x + i * 3.4 + u * .8, y - 3), (x + i * 2 - u * .6, y - 8.6 + abs(i) * 1.6)], lambda t: 2.6 * (1 - t) ** .8 + .1, ramp('b02010', 'ff7020', 'ffd050', 'fffcd0'), 0) for i in (-1.8, 1.8, -1, 1, 0)]; c.disc(x, y + 2.4, 5.6, ('c03010', 'ff9030', 'ffe880', 'ffffff'), 5.); [c.shape([(x + s * .8, y + 1.8), (x + s * 3.8, y + .2), (x + s * 3.2, y + 3)], '3a0808') for s in (-1, 1)]; c.shape([(x - 2.4, y + 4.4), (x - 1, y + 5), (x, y + 4.4), (x + 1, y + 5), (x + 2.4, y + 4.4), (x, y + 6.6)], '3a0808')
    return c.out()
def imp(f):                                                                   # the thief: sitting, looking about, leaping
    c = Bit(23, 21); x, y = 11.5, 12; j = f == 2; [c.stroke([(x + 3, y + 4), (x + 8, y + 5 - j * 4), (x + 9.6, y - 1 - j * 3)], .7, ramp('8a1830', 'ff5a50', 'ffc080'), .4)]; c.shape([(x + 8.4, y - 1 - j * 3), (x + 10, y - 4 - j * 3), (x + 11.4, y - .4 - j * 3)], 'ffb040')
    c.disc(x - 6, y + 2, 3.9, ('4a2c14', 'a8743c', 'f0cc80'), 4.4); c.stroke([(x - 6, y - 2), (x - 6.8, y - 3.8)], .9, ramp('a8743c', 'f0cc80'), .4); [c.disc(x - 6 + a, y + b, .7, ('ffd040', 'ffffff')) for a, b in ((-1, 1), (1.2, 3))]
    [c.stroke([(x + s * 2, y + 5), (x + s * (3 + j * 2), y + 7.6)], 1.2, ramp('8a1830', 'e04040'), .5) for s in (-1, 1)]; c.disc(x, y + 2, 4.6, ('5a0c28', 'c82840', 'ff7058', 'ffd0a0'), 5.2); c.disc(x, y + 3, 2.6, ('d86848', 'ffc890', 'fff0c0'), 3.2); c.disc(x, y - 4, 5., ('6a1030', 'd83048', 'ff8060', 'ffe0b0'), 4.4)
    [c.stroke([(x + s * 3, y - 7), (x + s * 5.4, y - 10), (x + s * 3.8, y - 11.6)], lambda t: 1.2 * (1 - t) + .1, ramp('ffb050', 'fff4c0')) for s in (-1, 1)]; o = (-.6, .8, 0)[f]; [c.disc(x + s * 2.1, y - 4.2, 1.6, ('ffffa0', 'ffffff')) for s in (-1, 1)]; [c.disc(x + s * 2.1 + o, y - 4., .75, ('200810', '200810')) for s in (-1, 1)]; c.stroke([(x - 2.4, y - 1.6), (x, y - .7), (x + 2.6, y - 1.9)], .5, '3a0818', 0); c.stroke([(x + 3.6, y + 1), (x + 6, y - 1 - j * 4)], .9, ramp('c82840', 'ff7058'), .4); return c.out()
def perch(): c = Bit(17, 8); [c.stroke([(1.5, 3 + i * .9), (8.5, 5.4 + i * .8), (15.5, 3 + i * .9)], .9, ramp('3a2414', '9a6a38', 'e0b070', '5a3a20'), .8) for i in (0, 1, 2)]; [c.stroke([(3 + i * 3, 3), (4 + i * 3.4, 6.6)], .4, ramp('c89850', '6a4424'), .3) for i in range(4)]; return c.out()
def tile(r, st):                                                              # a plate that drops: a leaf, a branded iron, stained glass, a wooden charm, a black scale
    from realms import dab, tone
    c = Bit(15, 17); x = 7.5; R = np.random.RandomState(r + 5); K = (('10301c', '2c6c3c', '6cb860', 'd0f8a0'), ('1c1418', '54443c', '9c8268', 'f0d8a8'), ('1c1050', '5a38b8', 'b088ff', 'f8ecff'), ('4a1410', 'a03c24', 'e88850', 'ffe0b0'), ('0a080e', '2c2430', '6c5a64', 'd0b8b8'))[r]; F = FIRE if st == 0 else COLD
    if st:
        P = [(1.4, 13.6), (3, 12.2), (12, 12.2), (13.6, 13.6), (13, 16), (2, 16)]; c.shape(P, tone(K, .4)); [dab(c, 1.8 + u * 8.6, 12.7 + v * 2.8, 0, R.uniform(1.6, 3.4), .4, tone(K, .85 - .7 * v + R.uniform(-.12, .12))) for u, v in R.rand(50, 2)]; c.stroke([(4, 13.8), (11, 13.8)], .75, ramp(F[1], F[3], F[1]), 0); return c.out()
    P = [[(7.5, .8), (11.4, 3.6), (13.4, 8), (11.6, 13), (7.5, 16.4), (3.4, 13), (1.6, 8), (3.6, 3.6)], [(2, 1.6), (13, 1.6), (13.6, 4), (13, 15.4), (2, 15.4), (1.4, 4)], [(7.5, .6), (13.4, 5), (12, 13), (7.5, 16.4), (3, 13), (1.6, 5)], [(7.5, .8), (13.6, 4.6), (13, 15.6), (2, 15.6), (1.4, 4.6)], [(7.5, .8), (12, 2.6), (13.6, 8), (7.5, 16.4), (1.4, 8), (3, 2.6)]][r]
    m = c.mask(P, r in (0, 4)); c.a[m] = tone(K, .4); keep = c.a.copy(); ang = lambda u, v: (math.atan2(v - 1.2, u) if r == 0 else 0. + .06 * sin(u * 9) if r in (1, 3) else math.atan2(v, u) + PI / 2)
    for u, v in R.uniform(-1, 1, (210, 2)): dab(c, x + u * 6.4, 8.6 + v * 7.8, ang(u, v), R.uniform(1.8, 4), .45, tone(K, .52 - .30 * u - .28 * v + R.uniform(-.13, .13)))
    if r == 0: c.stroke([(7.5, 1), (7.5, 16)], .5, K[3], 0, k=.8); [c.stroke([(7.5, 4 + i * 3), (7.5 + s * 5, 2.6 + i * 3)], .26, K[3], 0, k=.6) for i in range(4) for s in (-1, 1)]
    if r == 1: [c.ball(a, b, .95, .95, ramp(K[0], K[2], 'ffffff')) for a in (3.2, 11.8) for b in (3.4, 13.6)]
    if r == 2: [c.stroke([(7.5, 8.6), q], .32, 'f8ecff', 0, k=.8) for q in P]
    if r == 3: c.stroke([(1.4, 4.6), (7.5, .9), (13.6, 4.6)], .9, ramp(K[0], K[1]), .6); c.stroke([(5.4, 1.4), (7.5, 3.4), (9.6, 1.4)], .5, 'e83828', 0)
    if r == 4: [c.stroke(l, .4, ramp('ffb040', 'f05018'), 0) for l in ([(4, 3), (5, 6), (3, 9)], [(11, 3), (10.4, 6), (12.4, 8)], [(6.6, 12), (7.6, 14), (7.4, 16)])]
    c.a[~m] = keep[~m]; c.ball(x, 8.7, 3.9, 4.3, ramp(K[0], K[0]), k=.75); c.ball(x, 8.7, 3.1, 3.5, ramp(*F), lx=-.3, ly=-.35); c.ball(x - .9, 7.4, .9, .8, ramp('ffffff', 'ffffff'), k=.9); return c.out()
def weight(st):                                                               # a great iron weight on its chain, a rune burning in it
    from realms import dab, tone
    c = Bit(25, 19); x = 12.5; R = np.random.RandomState(4); K = ('0e0c14', '343040', '6e687c', 'b4aec0', 'f4f0fa') if st == 0 else ('082038', '1c5488', '48a0dc', 'a8e4ff', 'ffffff'); c.ring(x, 3.4, 2.4, .95, K[1:]); P = [(6.6, 5.6), (18.4, 5.6), (20.6, 8.6), (23.4, 17.6), (1.6, 17.6), (4.4, 8.6)]; m = c.mask(P); c.a[m] = C(K[1]); keep = c.a.copy()
    for _ in range(330): a, b = R.uniform(1, 23), R.uniform(5, 18); dab(c, a, b, R.uniform(-.1, .1), R.uniform(2, 5), .5, tone(K, .84 - .034 * (a - 4) - .045 * (b - 5) + R.uniform(-.13, .13)))
    c.a[~m] = keep[~m]; c.stroke([(6.6, 5.9), (18.4, 5.9)], .55, K[4], 0, k=.85); [c.ball(a, b, 1.05, 1., ramp(K[0], K[3], 'ffffff')) for a, b in ((5.4, 15.4), (19.6, 15.4), (7.6, 8.4), (17.4, 8.4))]; F = FIRE if st == 0 else COLD; c.stroke([(x - 3.6, 13), (x, 8.6), (x + 3.6, 13)], 1.25, F[1], 0); c.stroke([(x, 8.8), (x, 16)], 1.15, F[1], 0); c.stroke([(x - 3.4, 12.8), (x, 8.8), (x + 3.4, 12.8)], .62, F[3], 0); c.stroke([(x, 9), (x, 15.6)], .55, F[3], 0); return c.out()
def sat(k):                                                                   # the Queen's shard, the Heart's stone
    from realms import dab, tone
    c = Bit(19, 19); x = y = 9.5; R = np.random.RandomState(k)
    if k == 0:
        K = ('2c1470', '7a48dc', 'c8a0ff', 'ffffff'); T, B, L_, Q_ = (9.5, .8), (9.5, 18.2), (4.4, 8), (14.6, 8)
        for P, t in (([T, L_, (8, 8.6)], .8), ([T, (8, 8.6), Q_], 1.), ([L_, (8, 8.6), B], .55), ([(8, 8.6), Q_, B], .22)): c.shape(P, tone(K, t)); m = c.mask(P); keep = c.a.copy(); [dab(c, P[0][0] + R.uniform(-4, 4), P[0][1] + R.uniform(-2, 9), 1.4, 4, .4, tone(K, t + R.uniform(-.15, .15))) for _ in range(14)]; c.a[~m] = keep[~m]
        c.stroke([T, (8, 8.6), B], .3, 'ffffff', 0, k=.8)
    else: form_(c, x, y, 8, 7.4, ('140a10', '3c2628', '7a5450', 'c89c88'), 170, 5, None, 2.6, .6); [c.stroke(l, .6, ramp('ffe070', 'ff6018'), 0) for l in ([(4, 6), (8, 8), (7, 12), (11, 16)], [(8, 8), (12, 6), (15, 8)])]
    return c.out()
def spring(f):
    c = Bit(23, 23); x = y = 11.5; [c.disc(x + cos(a) * 9.2, y + sin(a) * 9.2, 2.3, ('2a3a40', '6a8a88', 'c8e8d8')) for a in np.linspace(0, 2 * PI, 13)[:-1]]; d = np.hypot(c.x - x, c.y - y); m = d < 7.9; w = np.sin(d * 1.9 - f * 2 * PI / 4); c.a[m] = ramp('0a3a8a', '1c80d8', '60d8ff', 'e8ffff')((.45 + .3 * w - d * .02).clip(0, 1))[m]; [c.disc(x + a, y + b, .9, ('a0f0ff', 'ffffff')) for a, b in ((-3, -3 + f % 2), (2.6, 1 - f % 2), (0, 3))]; c.stroke([(x - 5.4, y - 3.6), (x - 2, y - 6.2)], .5, 'ffffff', 0, k=.8); return c.out('0a2030')
def brazier(st):
    c = Bit(19, 23); x = 9.5; [c.stroke([(x + s * 3, 16), (x + s * 5.4, 22)], .8, ramp(*IRON[:3]), .7) for s in (-1, 1)]; c.stroke([(x, 16), (x, 21)], .8, ramp(*IRON[:3]), .7)
    if st < 3: [c.stroke([(x + i * 2.3, 12), (x + i * 2.9 + sin(st * 2.1 + i) * 1.3, 7), (x + i * 1.6 + sin(st * 2.1 + i * 2) * 1.8, 1.4 + abs(i) * 2.4)], lambda t: 2.8 * (1 - t) ** .8 + .1, ramp('c02c10', 'ff8428', 'ffe070', 'fffde0'), 0) for i in (-1.7, 1.7, -.8, .8, 0)]
    m = (((c.x - x) / 7.8) ** 2 + ((c.y - 12) / 5.6) ** 2 < 1) & (c.y > 12); c.a[m] = ramp(*IRON)((.7 - .6 * ((c.x - x) / 7.8 + .35) ** 2 - .3 * (c.y - 12) / 5).clip(0, 1))[m]; c.disc(x, 12, 8, IRON, 1.7); c.disc(x, 12.1, 6.4, ('ff7020', 'ffe080', 'ffffff') if st < 3 else COLD, 1.1); [c.disc(x + i * 3.4, 14.6 - abs(i) * .5, .7, GOLD[1:]) for i in (-1, 0, 1)]
    if st == 3: [c.disc(x + a, 10 - b, .8, ('a0e8ff', 'ffffff')) for a, b in ((-2, 0), (1, 2), (3, .5))]
    return c.out()
def seal(st):                                                                 # a strongbox door: shut, awake, cracking, cooled
    c = Bit(25, 25); x = y = 12.5; K = (IRON, ('4a1c10', 'a8481c', 'f09a40', 'fff0b0'), ('6a1c0c', 'd84c18', 'ffa840', 'fffcd0'), ('0c3458', '2a78b8', '80d0f8', 'f0ffff'))[st]; c.disc(x, y, 11.4, K); c.ring(x, y, 9.6, .5, (K[0], K[1], K[0]), round_=0); [c.disc(x + cos(a) * 9.7, y + sin(a) * 9.7, 1., (K[1], K[3], 'ffffff')) for a in np.linspace(0, 2 * PI, 9)[:-1]]; c.disc(x, y, 6.6, (K[0], K[1], K[2])); [c.stroke([(x, y), (x + cos(a) * 6, y + sin(a) * 6)], .8, ramp(K[3], K[2]), .6) for a in np.linspace(.3, 2 * PI + .3, 7)[:-1]]; [c.disc(x + cos(a) * 6, y + sin(a) * 6, 1.1, (K[1], K[3], 'ffffff')) for a in np.linspace(.3, 2 * PI + .3, 7)[:-1]]; c.disc(x, y, 2.6, (K[1], K[3], 'ffffff'))
    if st == 2: [c.stroke(q, .55, ramp('ffffd0', 'ffd050'), 0) for q in ([(4, 6), (8, 9), (7, 13), (11, 20)], [(20, 5), (16, 10), (19, 14), (16, 20)])]
    return c.out()
def vent(f):                                                                  # the way up: barred, then a well of light
    c = Bit(25, 25); x = y = 12.5; d = np.hypot(c.x - x, c.y - y); a = np.arctan2(c.y - y, c.x - x); c.disc(x, y, 11.6, ('1c1a24', '5a5868', 'a8a8b8', 'f0f0f8') if f == 0 else ('0c3a5a', '3a9ac8', 'a8f0ff', 'ffffff')); [c.disc(x + cos(t) * 10, y + sin(t) * 10, .8, ('4a4858', 'd8d8e8')) for t in np.linspace(0, 2 * PI, 11)[:-1]]; m = d < 8.6
    if f == 0: c.a[m] = ramp('040408', '10101c', '1c1c2c')(d / 8.6)[m]; [c.stroke([(x + i * 3.4, y - 8.2 * math.sqrt(1 - (i * .39) ** 2)), (x + i * 3.4, y + 8.2 * math.sqrt(1 - (i * .39) ** 2))], .75, ramp(*IRON), .8) for i in (-2, -1, 0, 1, 2)]; c.stroke([(x - 8, y), (x + 8, y)], .8, ramp(*IRON), .8)
    else: q = .5 + .5 * np.sin(a * 4 + d * 1.1 - f * 2 * PI / 4); c.a[m] = ramp('ffffff', 'b0f8ff', '40b0f0', '0c4a98')((d / 8.6 * .8 + q * .3 - .1).clip(0, 1))[m]
    return c.out()
PEARLS = (('123c8c', '3a92e0', '9adcff', 'ffffff'), ('100c14', '3c3644', '8a8496', 'f4f2fa'), ('4a3890', '9c84dc', 'dccff8', 'ffffff'), ('064a44', '1fa88c', '8af0cc', 'ffffff'), ('7a1608', 'e85018', 'ffb850', 'fffbe0'), ('3a1c80', '8058e0', 'c8b0ff', 'ffffff'))
def pearl(k): c = Bit(11, 11); q = PEARLS[k]; r = 4.1 if k < 5 else 3.; c.disc(5.5, 5.5, r + .25, q); c.disc(4.1, 3.9, 1.15 if k < 5 else .8, ('ffffff', 'ffffff')); c.stroke([(5.5 + cos(t) * (r - .7), 5.5 + sin(t) * (r - .7)) for t in np.linspace(.1, 1.5, 6)], .42, q[2], 0, k=.85); return c.out('0c1430')
def heart(st):                                                                # a little shell of life: full, empty, half mended
    c = Bit(9, 9); K = (('a01838', 'ff5a70', 'ffd0d0', 'ffffff'), ('1c1824', '3a3444', '5a5468', '7a7488'), ('4a1830', 'a03858', 'd88098', 'ffc0c8'))[st]; m = c.mask([(4.5, 8.2), (1, 4.6), (.9, 2.4), (2.6, 1), (4.5, 2.4), (6.4, 1), (8.1, 2.4), (8, 4.6)], True); c.a[m] = ramp(*K)((1 - ((c.x - 3) ** 2 + (c.y - 2.6) ** 2) / 34).clip(0, 1) ** 1.6)[m]; c.disc(2.9, 3., .8, (K[2], K[3])) if st != 1 else 0; return c.out('12080e')
def shard(f): c = Bit(9, 9); w = (3.4, 2.4, .9, 2.4)[f]; P = [(4.5, .6), (4.5 + w, 3.4), (4.5, 8.4), (4.5 - w, 3.4)]; c.shape(P, ramp('ffffff', '80f0e0', '1a8a9a'), grad=((3, 1), (6, 8))); c.shape([(4.5, .6), (4.5 + w, 3.4), (4.5, 8.4)], '1a8a9a', k=.4); c.stroke([(4.5 - w, 3.4), (4.5 + w, 3.4)], .25, 'f0ffff', 0, k=.8); return c.out('08242c')
def shot(k, f):                                                               # what guardians throw: fire, slag, glass, ash, a clot of the mountain's blood
    c = Bit(15, 15); x = y = 7.5; t = f * 2.1
    if k == 2: c.shape([(7.5, 0.8), (10, 6), (7.5, 14.2), (5, 6)], ramp('ffffff', 'd090ff', '5a20b0'), grad=((5, 1), (10, 13))); c.shape([(7.5, .8), (10, 6), (7.5, 14.2)], '4a1a98', k=.45); c.stroke([(7.5, 1), (7.5, 13)], .3, 'ffffff', 0); return c.out('1a0838')
    [c.stroke([(x + cos(a) * 2, y + sin(a) * 2), (x + cos(a + .5) * 5, y + sin(a + .5) * 5), (x + cos(a + .9) * 6.8, y + sin(a + .9) * 6.8)], lambda q: 1.9 * (1 - q) + .1, ramp(*(('ffd060', 'ff7020', 'b02010'), ('ffb050', '9a4020', '3a1c18'), 0, ('e0d0d0', '9a8088', '5a4850'), ('ff8060', 'd02818', '6a0c14'))[k]), 0) for a in np.linspace(t, t + 2 * PI, 8)[:-1]]; c.disc(x, y, 4., (('e04010', 'ffa030', 'fff0a0', 'ffffff'), ('2a1818', '7a3820', 'ff9a40', 'fff0a0'), 0, ('5a4a54', 'a89098', 'f0e0e0', 'ffffff'), ('6a0810', 'd82818', 'ff9060', 'fff0c0'))[k]); return c.out()
def hammer(st):                                                               # the Smith's: 34 wide, 46 tall, held at the bottom. cold, then white hot
    c = Bit(36, 48); x = 18; c.stroke([(x, 47), (x + .4, 30), (x, 12)], 2.2, ramp('5a3018', 'a86a34', '7a4622'), .9, tex=lambda t, v, w: 1 - .35 * ((t * 11 + v * .4) % 1 < .3)); c.disc(x, 46, 2.6, GOLD, 1.8)
    K = ('1c1a24', '5a5666', 'a8a4b4', 'f4f2fa') if st == 0 else ('a02c0c', 'ff7a20', 'ffd860', 'ffffff')
    P = [(2, 5), (5, 2.6), (31, 2.6), (34, 5), (34, 16), (31, 18.4), (5, 18.4), (2, 16)]; m = c.mask(P); n = noise(36 * S, 48 * S, 3, ((24, 1), (10, .7), (5, .4))); l = (.85 - .5 * (c.y - 2.6) / 16 + (n - .5) * .5 - .12 * (np.abs(c.x - x) > 11)).clip(0, 1); c.a[m] = ramp(*K)(l)[m]; [c.stroke([(x + s * 10.8, 2.8), (x + s * 10.8, 18.2)], .5, K[0], 0, k=.8) for s in (-1, 1)]; [c.stroke([(x + s * 15.6, 5), (x + s * 15.6, 16)], .5, K[3], 0, k=.6) for s in (-1, 1)]; c.stroke([(5, 3.1), (31, 3.1)], .5, K[3], 0, k=.9)
    F = ('ff8a30', 'fff0a0') if st == 0 else ('ffffff', 'fffbe0'); c.ring(x, 10.4, 4.6, .6, F, round_=0); c.stroke([(x, 6.6), (x, 14.4)], .7, F[1], 0); c.stroke([(x - 3, 9), (x, 6.6), (x + 3, 9)], .6, F[1], 0); [c.disc(x + s * 6.8, 10.4, 1., GOLD) for s in (-1, 1)]; return c.out('0c0810')
def fist(): c = Bit(21, 21); [c.disc(4.6 + i * 3.9, 7.6 + (i in (0, 3)) * .8, 2.7, ('2a262e', '6a6470', 'b8b2c0', 'f4f0fa'), 3.6) for i in range(4)]; c.disc(10.5, 12.4, 7.6, ('1c1820', '544e5a', '9a94a4', 'dcd8e4'), 5.6); c.disc(4.4, 13.6, 3., ('2a262e', '6a6470', 'b8b2c0'), 2.4); [c.stroke([(6.6 + i * 3.9, 6), (6.6 + i * 3.9, 10)], .35, '141018', 0) for i in range(3)]; c.stroke([(5, 17), (16, 17)], 1.3, ramp(*GOLD), .7); return c.out()
def main():
    R = range(5); sheet([bump(r, o) for r in R for o in (0, 1)], 'bumps'); sheet([rune(r, o) for r in R for o in (0, 1, 2)], 'runes'); sheet([lamp(r, o) for r in R for o in (0, 1)], 'lamps'); sheet([block(k, o) for k in (0, 1) for o in (0, 1)], 'blocks'); sheet([bell(i) for i in range(4)], 'bells'); sheet([gearp()], 'gear'); sheet([cup(0), cup(1)], 'cups'); sheet([clam(i) for i in range(3)], 'clams'); sheet([swirl(i) for i in range(6)], 'swirl'); sheet([foe(r, f) for r in R for f in (0, 1)], 'foes'); sheet([imp(i) for i in range(3)], 'imp'); sheet([perch()], 'perch'); sheet([tile(r, o) for r in R for o in (0, 1)], 'tiles'); sheet([weight(0), weight(1)], 'weights'); sheet([spring(i) for i in range(4)], 'springs'); sheet([brazier(i) for i in range(4)], 'braziers'); sheet([seal(i) for i in range(4)], 'seals'); sheet([vent(i) for i in range(5)], 'vent'); sheet([pearl(i) for i in range(6)], 'pearl'); sheet([heart(i) for i in range(3)], 'hearts'); sheet([shard(i) for i in range(4)], 'shards'); sheet([shot(k, f) for k in R for f in range(3)], 'shots'); sheet([hammer(0), hammer(1)], 'hammer'); sheet([fist()], 'fist'); sheet([sat(0), sat(1)], 'sats')
if __name__ == '__main__': main()
