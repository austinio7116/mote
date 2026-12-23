"""Three painted scenes, 128 x 128, behind the screens between rooms: the two gates, the market, the altar where the sea offers its blessings.
python3 assets/scenes.py, then assets/pack.py"""
import paint, people as pe, blessings as bl
from paint import *
from people import form, cloth, hair, eye, kelp, bubbles, BRASS
from blessings import scallop, arm, pearl
from realms import dab, tone, along, strands, leaves, fungus, bark, gem, links, R_
paint.S = 4; S = 4; Z = 128
cos, sin = math.cos, math.sin
def new(): c = Canvas(Z, Z); return c
def nz(seed, *o): return np.array(Image.fromarray(noise(Z, Z, seed, o).astype(np.float32)).resize((Z * 4, Z * 4), Image.BICUBIC), float)
RK = ('060a14', '16202e', '32475a', '5e7f8c', 'a0c4c4', 'e8fff4')
def rockwall(c, seed, cols=RK, n=5200, lit=(64, 30)):                         # a cave wall, boulder by boulder
    r = R_(seed); i, a, b = cells(Z, Z, 74, seed, 1, 1.15); P = np.random.RandomState(seed).rand(74, 2) * [Z, Z * 1.15] / [1, 1.15]; g = r.uniform(-.10, .10, 74); c.a[:] = C(cols[0])
    for _ in range(n):
        x, y = r.uniform(-2, 129), r.uniform(-2, 129); xi, yi = int(np.clip(x, 0, 127)), int(np.clip(y, 0, 127)); k = i[yi, xi]; e = b[yi, xi] - a[yi, xi]; u, v = (x - P[k][0]) / 9, (y - P[k][1]) / 9; l = .46 - .26 * u - .32 * v + g[k] - (.30 if e < .9 else 0) + r.uniform(-.1, .1) - .0030 * math.hypot(x - lit[0], y - lit[1]); dab(c, x, y, .7 + g[k] * 9 + r.uniform(-.25, .25), r.uniform(2.5, 6), r.uniform(.5, .95), tone(cols, l), r.uniform(-.4, .4))
def barnacle(c, x, y, q): c.ball(x, y, q, q * .85, ramp('3a4a50', '9ab0a8', 'f0fff0')); c.ball(x - q * .1, y - q * .15, q * .42, q * .34, ramp('0a1418', '1c2c30'))
def coral(c, x, y, a, l, w, d, K, r):
    X, Y = x + cos(a) * l, y + sin(a) * l; c.stroke([(x, y), ((x + X) / 2 + r.uniform(-.6, .6), (y + Y) / 2), (X, Y)], lambda t: w * (1 - .3 * t), ramp(K[0], K[1], K[2]), .85); (c.ball(X, Y, w * .95, w * .9, ramp(K[1], K[2], K[3])) if d == 0 else [coral(c, X, Y, a + s * r.uniform(.3, .62), l * r.uniform(.62, .84), w * .74, d - 1, K, r) for s in (-1, 1)])
RED = ('5a0820', 'd02848', 'ff8890', 'fff0e8'); VIO = ('3a1460', '8a40c0', 'd898ff', 'fff0ff'); GOL = ('5a3008', 'd88020', 'ffd070', 'fffbe0')
def gates():
    c = new(); rockwall(c, 11); r = R_(4); ST = ('0c1020', '2c3850', '5c7090', '9cb4cc', 'e4f4ff', 'ffffff')
    for gx in (34, 94):
        c.glow(gx, 52, 34, '3090e0', .32, 46); arch = lambda q, t, b: [(gx - q, b)] + [(gx + q * cos(a), t + q * 1.12 - q * 1.12 * sin(a)) for a in np.linspace(PI, 0, 19)] + [(gx + q, b)]
        m = c.mask(arch(20.4, 13, 100)); c.a[m] = C('061230'); kp = c.a.copy()                      # the water that stands in the gate
        for _ in range(900):
            x, y = gx + r.uniform(-20, 20), r.uniform(12, 99); d = math.hypot((x - gx) / 20, (y - 52) / 44); a = math.atan2(y - 52, x - gx); q = .5 + .5 * sin(a * 3 + d * 8); dab(c, x, y, a + PI / 2 + .5, r.uniform(3, 7), .6, tone(('050e2a', '0c2c6a', '1c5cb0', '3c9ce0'), .16 + .50 * q * (.35 + d * .6) + r.uniform(-.08, .08)), 1.1)
        c.a[~m] = kp[~m]
        for i in range(17):                                                   # voussoirs, each worn at the corners
            a0, a1 = PI - PI * i / 17, PI - PI * (i + 1) / 17; am = (a0 + a1) / 2; q = 24.4; x, y = gx + q * cos(am), 13 + 22.8 - q * 1.10 * sin(am); form(c, x, y, 4.6, 2.7, ST, 60, 30 + i, lambda u, v: 0, 2.6, .5, rot=-am, amb=.44 + .10 * sin(am), base=True)
        for s in (-1, 1):
            for j in range(11): form(c, gx + s * 24.4, 38 + j * 5.7, 4.5, 3., ST, 60, 60 + j + int(gx) + s, lambda u, v: 0, 2.8, .5, amb=.42 - .09 * s)
        [c.stroke([(gx + 20.6 * cos(a), 36 - 22.8 * sin(a)) for a in np.linspace(PI, 0, 30)], .6, 'c8f0ff', 0, k=.7)]; [c.stroke([(gx + s * 20.4, 37), (gx + s * 20.4, 99)], .5, 'a0d8ff', 0, k=.5) for s in (-1, 1)]
        form(c, gx, 8.6, 7.2, 6, BRASS, 150, 7, None, 2.6, .5); pearl(c, gx, 8.4, 4.2, seed=int(gx)); [c.stroke([(gx + s * 6, 10), (gx + s * 12, 8), (gx + s * 16, 11.4), (gx + s * 13.4, 13)], lambda t: 1.2 * (1 - t * .7), ramp(*BRASS[1:]), .8) for s in (-1, 1)]
    for x, y, h, sd in ((1, 128, 66, 1), (6, 128, 44, 2), (126, 128, 70, 3), (121, 128, 40, 4), (64, 128, 38, 5)): kelp(c, x, y, h, sd)
    coral(c, 4, 60, -.9, 6, 1.3, 3, RED, r); coral(c, 125, 58, -2.3, 6, 1.3, 3, VIO, r); coral(c, 64, 96, -PI / 2, 9, 1.8, 4, RED, r); coral(c, 60, 98, -2., 6, 1.2, 3, GOL, r); coral(c, 69, 98, -1.1, 6, 1.2, 3, VIO, r); [barnacle(c, x, y, q) for x, y, q in ((9, 30, 1.5), (11.6, 33, 1.1), (57, 24, 1.4), (60, 27, 1.), (70, 22, 1.3), (118, 36, 1.5), (116, 40, 1.), (64, 14, 1.4), (62, 17, 1.))]
    c.stroke([(64, -2), (64, 32)], .5, BRASS[2], .5); c.glow(64, 40, 18, 'ffb050', .75); form(c, 64, 33, 3.6, 1.6, BRASS, 40, 2, lambda u, v: 0); c.ball(64, 40, 4.8, 6, ramp('c05018', 'ffb040', 'fff0a0', 'ffffff')); [c.stroke([(64 + i * 2.4, 34), (64 + i * 3.3, 40), (64 + i * 2.4, 46)], .4, BRASS[1], 0) for i in (-2, -1, 0, 1, 2)]; form(c, 64, 47, 3.6, 1.4, BRASS, 40, 3, lambda u, v: 0)
    fungus(c, 12, 76, 2.4, .6); fungus(c, 116, 78, 2.4, .6); [c.ball(x, y, .5, .5, ramp('90e8ff', 'ffffff')) or c.glow(x, y, 2, '70d0ff', .5) for x, y in zip(r.uniform(0, 128, 30), r.uniform(0, 96, 30))]; return c
def market():
    c = new(); c.sky((0, '1c1448'), (.35, '14285a'), (1, '060c24')); r = R_(8); n = nz(3, (30, 1), (12, .5)); c.a *= (.7 + .6 * n)[..., None]; WD = ('140a08', '3c2414', '744a28', 'b07c48', 'e8bc80')
    c.a[int(12 * S):int(63 * S)] = c.a[int(12 * S):int(63 * S)] * .3 + C('241410') * .7; c.a[int(63 * S):] = C('1c0e08')
    for y0, y1, x0 in ((16, 40, 0), (40, 72, 1)):                            # the back wall, plank by plank
        for x in range(-6, 130, 9): b = r.uniform(.12, .34); [dab(c, x + r.uniform(.8, 7.6), r.uniform(y0 - 2, y1), PI / 2 + r.uniform(-.03, .03), r.uniform(5, 13), .6, tone(WD, b + r.uniform(-.1, .1) - .003 * abs(x - 64)), 0, .8) for _ in range(34)]
    c.glow(64, 34, 50, 'ff9a40', .34, 30)
    for x, y, q, K in ((10, 32, 3.4, GOL), (18, 33, 2.6, VIO), (112, 32, 3.4, RED), (104, 33.4, 2.4, GOL), (120, 33, 2.8, VIO)): c.ball(x, y, q, q * 1.2, ramp('0c3040', '3a90a0', 'c0fff4'), k=.75); [c.ball(x + a, y + b, .9, .9, ramp(K[1], K[2], K[3])) for a, b in ((-1, 1.4), (1, 1.6), (0, .2))]; form(c, x, y - q * 1.3, q * .6, .9, WD, 14, 3, lambda u, v: 0, 1.2, .4)
    for x0, x1 in ((0, 27), (96, 128)): [dab(c, r.uniform(x0, x1 - 6), 37 + r.uniform(0, 2.4), 0, r.uniform(4, 9), .5, tone(WD, .7 + r.uniform(-.2, .2))) for _ in range(40)]
    OC = ('2a0a2c', '7a2458', 'd05080', 'ff98a8', 'ffe8e0')                    # the keeper: an octopus in a hat
    for i, (P, w) in enumerate((([(54, 40), (42, 46), (32, 38), (26, 42)], 3.6), ([(74, 40), (86, 46), (96, 38), (103, 43)], 3.6), ([(58, 42), (50, 52), (40, 50), (38, 44)], 3.), ([(70, 42), (78, 52), (88, 50), (90, 44)], 3.))): arm(c, P, w, OC, i)
    form(c, 64, 30, 13.4, 12.6, OC, 620, 5, lambda u, v: math.atan2(v, u) + PI / 2, 3.2, .6, amb=.5); r2 = R_(3); [c.ball(64 + u * 10, 25 + v * 5, q, q * .8, ramp(OC[1], OC[2])) for u, v, q in zip(r2.uniform(-1, 1, 12), r2.uniform(-1, .6, 12), r2.uniform(.6, 1.3, 12))]
    [eye(c, 64 + s * 5.2, 31.4, 3.1, ('3a2004', 'd89020', 'fff0a0'), (.1, .15), .26, 'fffbe8', OC[2]) for s in (-1, 1)]; c.stroke([(59, 38), (64, 40), (69.6, 37.4)], .7, OC[0], 0); [c.ball(64 + s * 8.8, 35.4, 1.7, 1., ramp('ff8090', 'ffb0b0'), k=.6) for s in (-1, 1)]
    c.ball(64, 20.4, 12.4, 2.8, ramp('2a1a08', 'a87830', 'ffe08a')); [dab(c, 64 + u * 11, 20.4 + v * 2.2, .1 * u, 3, .5, tone(BRASS, .6 - .3 * u + r.uniform(-.15, .15))) for u, v in r.uniform(-1, 1, (70, 2)) if u * u + v * v < 1]; form(c, 64, 16.6, 7, 4.6, BRASS, 120, 6, lambda u, v: .9 * u, 2.6, .5); c.stroke([(57.4, 18.6), (64, 20), (70.6, 18.6)], .9, 'c02838', .4)
    ST_ = (('5a0c18', 'a82030', 'e85058', 'ffb0a0'), ('6a5a50', 'c8b8a0', 'fff4dc', 'ffffff'))                # the awning: striped cloth in heavy folds
    for i in range(16):
        x = i * 8; K = ST_[i % 2]; [dab(c, x + r.uniform(0, 7.4), r.uniform(-4, 6), PI / 2 + r.uniform(-.04, .04), r.uniform(4, 9), .62, tone(K, .50 + .30 * cos((x + 3) * .39 + 1) * 1. + r.uniform(-.1, .1))) for _ in range(46)]
        m = c.mask([(x, 8), (x + 8, 8), (x + 8, 11.6), (x + 4, 15.4), (x, 11.6)]); c.a[m] = ramp(K[2], K[1], K[0])(((c.y - 8) / 8 + .25 * ((c.x - x) / 8)).clip(0, 1))[m]; c.stroke([(x, 11.6), (x + 4, 15.4), (x + 8, 11.6)], .5, ramp(*BRASS[2:]), .4)
    c.a[int(8 * S):int(9.4 * S)] *= .55
    for x, y in ((30, 24), (98, 24), (5, 22), (123, 22)): c.stroke([(x, 12), (x, y - 5)], .35, '2a1810', 0); c.glow(x, y, 13, 'ff9030', .7); c.ball(x, y, 3.8, 4.6, ramp('a02c14', 'ff8a30', 'ffd070', 'fffbe0'), lx=-.2, ly=-.2); [c.stroke([(x - 3.8 * cos(q), y + 4.6 * sin(q)), (x, y + 4.6 * sin(q) + .5), (x + 3.8 * cos(q), y + 4.6 * sin(q))], .22, 'a03418', 0, k=.7) for q in (-.7, -.2, .3, .8)]; [c.stroke([(x - 2, y + z), (x + 2, y + z)], .7, '2a1418', .4) for z in (-4.5, 4.5)]
    for y0, y1 in ((63, 73), (73, 128)):                                      # the counter
        [dab(c, r.uniform(-4, 126), r.uniform(y0, y1), r.uniform(-.02, .02), r.uniform(6, 18), .7, tone(WD, (.74 if y0 < 70 else .34) + r.uniform(-.16, .16) - .02 * (y0 > 70)), 0, 1) for _ in range(520 if y0 < 70 else 900)]
    c.stroke([(-1, 63), (129, 63)], .7, ramp('ffe0a0', 'e8b070', 'ffe0a0'), 0); c.stroke([(-1, 72.6), (129, 72.6)], .9, WD[0], 0); return c
def altar():
    c = new(); c.sky((0, '1c7898'), (.4, '0c3c60'), (1, '041024')); n = nz(5, (34, 1), (14, .6), (6, .3)); c.a *= (.75 + .5 * n)[..., None]; r = R_(6)
    for x, w, k in ((20, 12, .30), (48, 20, .42), (84, 14, .34), (106, 9, .24)): m = c.mask([(x, -4), (x + w, -4), (x + w * 1.9 - 10, 110), (x - 20, 110)]); c.a += (blur(m.astype(float), 11) * np.interp(c.y, [0, 100], [k, 0]))[..., None] * C('90f8ff')
    FR = ('0a2a40', '14485e', '2a7484'); [form(c, x, y, q, q * .7, FR, int(q * q * 1.3), i, lambda u, v: .8, 5, .9, amb=.4, k=.8) for i, (x, y, q) in enumerate(((8, 74, 16), (120, 72, 17), (36, 82, 12), (94, 82, 13)))]
    K = ('4a1c34', 'b04c70', 'f0a0b8', 'fff0ec'); c.glow(64, 58, 46, 'ffd0e0', .30, 36); scallop(c, 64, 48, 44, K, 9); c.ball(64, 82, 45, 14, ramp('3a0c28', '8a2c58', 'e078a0')); [dab(c, 64 + u * 42, 82 + v * 12, .1 * u, r.uniform(4, 9), .8, tone(('4a1030', 'b04878', 'ff9cbc', 'ffe8f0'), .5 - .4 * v - .15 * abs(u) + r.uniform(-.13, .13))) for u, v in r.uniform(-1, 1, (520, 2)) if u * u + v * v < .94]; c.glow(64, 70, 30, 'fff0f8', .38, 14)
    for i, (x, y, q) in enumerate(((2, 96, 13), (18, 102, 11), (110, 102, 11), (127, 96, 14), (40, 108, 10), (88, 108, 10), (64, 112, 13))): form(c, x, y, q, q * .8, RK, int(q * q * 2.2), 50 + i, lambda u, v: .8 + u * .5, 3.4, .8, amb=.42)
    coral(c, 10, 92, -1.3, 13, 2.2, 4, RED, r); coral(c, 22, 95, -1.0, 9, 1.6, 3, GOL, r); coral(c, 118, 92, -1.9, 13, 2.2, 4, VIO, r); coral(c, 106, 95, -2.1, 9, 1.6, 3, RED, r); [kelp(c, x, 112, h, int(x)) for x, h in ((-1, 62), (5, 44), (129, 66), (123, 46))]; [pearl(c, x, y, q, seed=int(x)) for x, y, q in ((34, 76, 2.6), (95, 77, 2.4), (28, 80, 1.8))]
    bubbles(c, ((14, 30, 2.), (18, 20, 1.4), (12, 12, 2.4), (112, 24, 1.8), (116, 12, 2.6), (108, 8, 1.2), (110, 40, 1.2))); [c.ball(x, y, .45, .45, ramp('c0ffff', 'ffffff')) for x, y in zip(r.uniform(0, 128, 50), r.uniform(0, 90, 50))]; return c
def one(f): paint.S = 4; return f().done(.7)
def make():
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(3) as ex: Q = list(ex.map(one, (gates, market, altar)))
    for a, n in zip(Q, ('gates', 'market', 'altar')): indexed(a, '../paintings/' + n, 250)
    return Q
if __name__ == '__main__':
    import sys
    Q = make(); len(sys.argv) > 1 and Image.fromarray(np.hstack(Q).astype(np.uint8)).resize((1536, 512), 0).save(sys.argv[1])
