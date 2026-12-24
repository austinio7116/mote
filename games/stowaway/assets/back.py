"""What lies behind each world, painted in many short strokes and then calmed: back0..3.png, 192 x 176. The game moves it slower than the ground."""
import math, os, random, sys
import numpy as np
from concurrent.futures import ProcessPoolExecutor
from ink import path, Pic, ramp, C, PI
from paint import save, noise
from scipy.ndimage import gaussian_filter as blur
W, H = 192, 176; sin, cos = math.sin, math.cos
def ground(P, stops, seed=1, k=.25):
    I = P.I; t = (I.y / H).clip(0, 1); c = np.stack([np.interp(t, np.linspace(0, 1, len(stops)), [C(s)[q] for s in stops]) for q in range(3)], -1); n = np.kron(noise(W, H, seed, ((40, 1), (14, .6), (5, .3))), np.ones((8, 8)))[..., None]; I.a[:] = c * (1 - k + 2 * k * n); I.m[:] = 1
def light(a, x, y, r, c, k): Y, X = np.mgrid[0:a.shape[0], 0:a.shape[1]]; a += (np.exp(-((X - x) ** 2 + (Y - y) ** 2) / r ** 2) * k)[..., None] * C(c)
def beam(a, x0, y0, dx, w, c, k, spread=.25):
    Y, X = np.mgrid[0:a.shape[0], 0:a.shape[1]]; d = (Y - y0).clip(0); u = (X - x0 - d * dx) / (w + d * spread); a += ((np.abs(u) < 1) * (1 - np.abs(u)).clip(0) ** .6 * k * (Y >= y0) * np.exp(-d / 150))[..., None] * C(c)
def house(P, R):
    ground(P, ['281c34', '34223a', '2c1c30'], 1)
    for x in range(0, W, 16): P.st([(x + R.uniform(-.5, .5), 0), (x, H)], .7, ('1c1226', '241830')); [P.st([(x + 8 + 3 * sin(y * .2), y), (x + 8, y + 5)], .8, ('3c2844', '4c3250')) for y in range(6, H, 14)]       # papered wall
    P.po([(116, 12), (164, 12), (164, 70), (116, 70)], ('40608c', '284070', '182850'), False, ((140, 12), (140, 70))); P.bl(148, 30, 8, 8, ('b8c0d8', 'e8f0ff', 'ffffff')); P.st([(116, 50), (128, 44), (140, 52), (152, 46), (164, 52)], 5, ('182444', '20305c')); P.I.stars(26, 4)
    for q in ([(114, 10), (166, 10)], [(114, 41), (166, 41)], [(114, 72), (166, 72)], [(115, 10), (115, 72)], [(140, 10), (140, 72)], [(165, 10), (165, 72)]): P.st(q, 2, ('5c4048', '7c5858', '5c4048'), ('b09090', 'b09090'))
    for y in (92, 150): P.st([(0, y), (W, y)], 3.4, ('54343c', '6c4444', '54343c'), ('a07868', 'a07868')); P.st([(0, y + 4), (W, y + 4)], 1.5, ('1c1224', '1c1224'))
    def jar(x, y, w, h, c): P.po([(x - w, y), (x - w, y - h * .8), (x - w * .6, y - h), (x + w * .6, y - h), (x + w, y - h * .8), (x + w, y)], c, True, ((x - w, y - h), (x + w, y))); P.st([(x - w * .7, y - h * .75), (x - w * .75, y - 4)], .8, ('c8c0d8', '8880a8')); P.st([(x - w * .7, y - h - 1), (x + w * .7, y - h - 1)], 2, ('8c6858', 'b89078'))
    def book(x, y, w, h, c, l): P.po([(x, y), (x, y - h), (x + w, y - h), (x + w, y)], c, False, ((x, y), (x + w, y))); [P.st([(x + .5, y - h * q), (x + w - .5, y - h * q)], .7, (l, l)) for q in (.2, .26, .8)]
    jar(16, 90, 11, 36, ('7c5870', '54405c', '382c48')); jar(44, 90, 9, 26, ('98604c', '74443c', '48282c')); x = 62
    for w, h, c in ((9, 44, ('5c3444', '8c4c54', '4c2c40')), (7, 38, ('345060', '4c7480', '2c4054')), (11, 48, ('5c5038', '8c7848', '4c4034')), (8, 40, ('54345c', '7c4c80', '44305c'))): book(x, 90, w, h, c, 'c0a070'); x += w + .6
    P.bl(150, 122, 21, 21, ('4c3034', '8c6050', 'c09070')); P.bl(150, 122, 17, 17, ('a89c90', 'd8ccb8', 'ece4d0')); [P.st([(150 + cos(a) * 13, 122 + sin(a) * 13), (150 + cos(a) * 15.5, 122 + sin(a) * 15.5)], .8, ('4c3440', '4c3440')) for a in np.arange(12) * PI / 6]; P.st([(150, 122), (143, 113)], 1.1, ('3c2834', '3c2834')); P.st([(150, 122), (151, 108)], .9, ('3c2834', '3c2834'))
    x = 8
    for w, h, c in ((12, 40, ('44305c', '6c4c84', '3c2c54')), (8, 46, ('6c3c34', 'a05c44', '54302c')), (10, 36, ('34544c', '508070', '2c4844')), (9, 42, ('5c4430', '94703c', '4c3828')), (12, 32, ('5c3048', '8c4860', '4c2c44'))): book(x, 148, w, h, c, 'c0a070'); x += w + .8
    jar(90, 148, 13, 30, ('6c8088', '4c6070', '343c54')); [P.bl(84 + (i * 5) % 14, 143 - (i // 3) * 5, 2.6, 2.4, ('a04c50', 'e08068')) for i in range(9)]
    for i in range(5): P.st([(i * 44 - 10, 176), (i * 44 + 8, 166 + i % 2 * 3), (i * 44 + 30, 176)], 3, ('241828', '382438'))
    def post(a): beam(a, 128, 30, -.62, 22, '6080c0', .42, .1); beam(a, 152, 40, -.62, 10, '6080c0', .3, .1); light(a, 40, 120, 40, 'c07030', .14)
    return post
def tree(P, R):
    ground(P, ['2c2436', '3c3038', '2c2430', '1c1c28'], 2)
    P.bl(100, 74, 64, 78, ('20202c', '58503c', '8c7848', 'c0a058'), lx=0, ly=0); P.bl(104, 62, 34, 46, ('705c3c', 'a88c50', 'e0c078'), lx=0, ly=0)
    for i in range(170):                                                      # the wall inside the trunk: long grain, lit towards the opening
        a = R.uniform(0, 2 * PI); r = R.uniform(48, 120); x, y = 100 + cos(a) * r * .9, 74 + sin(a) * r * 1.1; k = max(0, 1 - (r - 48) / 60); L = R.uniform(14, 34); c = [('2c2028', '4c3834', '2c2028'), ('3c2c2c', '785840', '3c2c2c'), ('5c4430', 'b08850', '5c4430')][int(k * 2.6)]; P.st([(x, y - L / 2), (x + R.uniform(-3, 3), y), (x + R.uniform(-2, 2), y + L / 2)], lambda t, w=R.uniform(1.2, 2.8): w * sin(PI * t) ** .5 + .1, c)
    for (x0, y0, x1, y1, w) in ((-6, 40, 70, 96, 9), (196, 20, 128, 104, 10), (-6, 130, 90, 150, 12), (198, 130, 112, 160, 11), (30, -6, 56, 60, 6), (160, -6, 146, 58, 5)):      # great roots across it
        m = ((x0 + x1) / 2 + R.uniform(-8, 8), (y0 + y1) / 2 - 12); P.st([(x0, y0), m, (x1, y1)], (w, 1.2), ('4c3430', '6c4c3c', '54403c'), ('b89058', 'e0b870')); [P.st([(x0 + (m[0] - x0) * q, y0 + (m[1] - y0) * q + d), (x0 + (m[0] - x0) * (q + .3), y0 + (m[1] - y0) * (q + .3) + d)], .6, ('34242c', '34242c')) for q, d in ((.1, 1), (.4, -2), (.6, 2))]
        for q in np.linspace(.1, .9, 9): x = x0 + (x1 - x0) * q; y = (1 - q) ** 2 * y0 + 2 * q * (1 - q) * m[1] + q * q * y1; P.st([(x, y - w * (1 - q) - 1), (x + R.uniform(-3, 3), y - w * (1 - q) + 2)], 1.6, ('54803c', '3c5c34'))
    for x, y, s, c in ((26, 116, 1.5, ('5c4c90', '9080c8', 'c8b8f0')), (40, 122, 1, ('5c4c90', '9080c8', 'c8b8f0')), (160, 124, 1.7, ('94503c', 'd0805c', 'f8c090')), (178, 118, 1.1, ('94503c', 'd0805c', 'f8c090')), (92, 140, 1.3, ('3c7c80', '60b8a8', 'b0f0d8'))):
        P.st([(x, y + 12 * s), (x + 1, y)], 1.6 * s, ('8c7c78', 'c8b8a0')); P.po([(x - 10 * s, y + 2 * s), (x - 7 * s, y - 5 * s), (x, y - 8 * s), (x + 7 * s, y - 5 * s), (x + 10 * s, y + 2 * s)], c, True, ((x + 5, y + 3 * s), (x - 5, y - 8 * s))); P.glow(x, y, 16 * s, c[1], .22)
    for _ in range(46): x, y = R.uniform(0, W), R.uniform(150, 176); P.st([(x, y), (x + R.uniform(-3, 3), y - R.uniform(5, 14))], (1.1, .2), ('24382c', '3c6438'))
    P.spark('fff0a0', 'e8d070', n=40)
    def post(a): beam(a, 96, -10, .1, 12, 'e0b860', .24, .25); light(a, 104, 60, 60, 'c89040', .2)
    return post
def book(P, R):
    ground(P, ['685c8c', '9c7ca0', 'd09c98', 'e8b898'], 3, .08); P.bl(138, 46, 24, 24, ('f0a878', 'f8c890', 'fce0b0'), lx=0, ly=0); [P.st([(138 + cos(a) * 28, 46 + sin(a) * 28), (138 + cos(a) * 36, 46 + sin(a) * 36)], (2.4, .3), ('f8c890', 'f0a878')) for a in np.arange(16) * PI / 8]
    def sheet(pts, c, sh=5):                                                # a sheet of cut paper: its shadow, then itself, with a torn white edge
        P.po([(x + 2, y - 1 + sh * .2) for x, y in pts] + [(W + 9, H + 9), (-9, H + 9)], '4c3c64' if sh > 5 else '6c5480', False); P.po([(x, y - 1.6) for x, y in pts] + [(W + 9, H + 9), (-9, H + 9)], 'f0dcd0', False); P.po(pts + [(W + 9, H + 9), (-9, H + 9)], c, False)
    def ridge(y, a, n, seed, zig=0): r = random.Random(seed); return [(x, y + a * sin(x * n + seed) + a * .5 * sin(x * n * 2.3 + seed * 2) + (r.uniform(-.7, .7)) - (zig * abs(((x / 13) % 2) - 1))) for x in range(-6, W + 8, 2)]
    sheet(ridge(84, 9, .035, 1), 'b08cac'); sheet(ridge(104, 8, .05, 4, 12), '8c74a0'); 
    for x, y, h in ((38, 104, 34), (52, 106, 46), (66, 105, 30)): P.po([(x - 6, y), (x - 6, y - h), (x + 6, y - h), (x + 6, y)], 'dcc0c0', False); P.po([(x - 5, y), (x - 5, y - h + 1), (x + 6, y - h + 1), (x + 6, y)], '7c6494', False); P.po([(x - 8, y - h), (x, y - h - 13), (x + 8, y - h)], 'b87080', False); P.po([(x - 1.5, y - h + 12), (x - 1.5, y - h + 7), (x + 1.5, y - h + 7), (x + 1.5, y - h + 12)], 'f8d890', False)
    sheet(ridge(126, 7, .045, 7), '706094', 6); sheet(ridge(148, 8, .06, 9, 9), '584c80', 7); sheet(ridge(166, 4, .08, 2), '443c6c', 7)
    for x, y, s in ((30, 34, 1.2), (92, 22, .9), (174, 78, 1), (76, 62, .7)):
        P.st([(x, -4), (x, y - 5 * s)], .4, ('c8b0c0', 'c8b0c0'))
        for q, c in ((1.6, '7c6494'), (0, 'f4e4dc')): [P.bl(x + u * s + q, y + v * s + q, r * s, r * s * .8, (c, c)) for u, v, r in ((-9, 2, 6), (0, -2, 9), (9, 2, 6.5))]
    def post(a): a *= .72; light(a, 138, 46, 50, 'f0a060', .12)
    return post
def dull(a): l = a.mean(-1, keepdims=True); return (l + (a - l) * .74) * .9
LIGHT = [('58c0a0', (27, 35, 28)), ('48b8f0', (23, 34, 38)), ('ff7a30', (42, 27, 21)), ('ffc060', (37, 33, 26)), ('b070f0', (34, 24, 39))]      # the lamps of each kind of deck, and what its hull looks like in that light
def ship(R, i):                                                         # a deck of the Seed Ship: the great window with a world outside, and the plant beds under it
    from space import outside; from PIL import Image, ImageDraw; lamp, tint = LIGHT[i]; P = Pic(W, H, 1, 14)
    ground(P, ['141838', '1c2450', '181c40'], 4); pl = ('1c2450', '28346c', '303c78')
    for y0, y1 in ((-6, 9), (113, 119), (141, 153)):                    # wall plates, each a shade apart, with rivets and a seam
        x = -4
        while x < 190:
            w = R.choice([14, 20, 27, 34]); s = R.uniform(.7, 1.15); q = lambda h: '%02x%02x%02x' % tuple(int(min(255, v * s)) for v in C(h)); P.po([(x + .6, y0), (x + w - .6, y0), (x + w - .6, y1), (x + .6, y1)], tuple(q(c) for c in pl), False, ((x, y0), (x, y1))); P.st([(x + 1, y0 + .6), (x + w - 1, y0 + .6)], .4, (q('5c6ca8'), q('5c6ca8')))
            for rx in (x + 2.5, x + w - 2.5): P.bl(rx, y1 - 2.4, .7, .7, ('101430', '6c7cb8'))
            if w > 25 and y1 - y0 > 10: [P.st([(x + 8, y0 + 3.5 + k * 2.2), (x + w - 8, y0 + 3.5 + k * 2.2)], .55, ('0c1028', '0c1028')) for k in range(3)]
            elif w > 18 and R.random() < .8: P.bl(x + w / 2, (y0 + y1) / 2, 2.6, 1.3, (lamp, 'ffffff')); P.glow(x + w / 2, (y0 + y1) / 2, 7, lamp, .3)
            x += w
    for y in (136, 172):
        P.st([(0, y), (W, y)], 3, ('2c3460', '44508c', '2c3460'), ('7c90c8', '7c90c8')); P.st([(0, y - 22), (W, y - 22)], 1, (lamp, 'fff4e8', lamp)); [P.glow(x, y - 19, 26, lamp, .16) for x in (20, 70, 120, 170)]; [P.bl(x, y + .2, .7, .7, ('101430', '98acd8')) for x in range(6, W, 12)]
        for layer in range(2):                                         # the beds: a dim row behind, then the leaves in front
            for _ in range(46):
                x = R.uniform(0, W); h = R.uniform(6, 17) if not layer else R.uniform(3, 12); b = R.uniform(-5, 5); dim = ('142c3c', '1c4450', '24585c'); P.st([(x, y - 3), (x + b * .3, y - 3 - h * .6), (x + b, y - 3 - h)], lambda t, w=R.uniform(.8, 2): w * (1 - t) ** .5 + .2, dim if not layer else R.choice([('1c4848', '2c8060', '68cc88'), ('1c3c54', '2c6c78', '58b8b0'), ('342c5c', '6c4c8c', 'b880c0')]))
                if layer and R.random() < .3: P.bl(x + b, y - 3 - h, 1.7, 1.7, R.choice([('c04868', 'ff90a0'), ('d08840', 'ffd890'), ('8c70d0', 'd8c0ff')])); P.glow(x + b, y - 3 - h, 4, 'ffb0a0', .14)
    a, _ = P.done(); a = a.astype(float); a = blur(a, (.4, .4, 0)); a = a * .74 * .8 + C('0c1030') * .2; a = dull(a * np.array(tint) / 32)
    im = Image.new('L', (W * 4, H * 4)); ImageDraw.Draw(im).polygon([(8 * 4, 13 * 4)] + [(x * 4, y * 4) for x, y in path([(151, 12), (170, 34), (170, 92), (151, 110)], 80)] + [(8 * 4, 109 * 4)], fill=255); k = np.array(im.resize((W, H), Image.BOX), float)[..., None] / 255; Y, X = np.mgrid[0:H, 0:W]; s = outside(i); lum = s.mean(-1, keepdims=True); s = (lum + (s - lum) * .94) * .66 + C('060a1c') * .12; rim = np.minimum(np.minimum(X - 8, 168 - X), np.minimum(Y - 14, 108 - Y)).clip(0, 9) / 9; s = s * (.62 + .38 * rim)[..., None]
    for g, wd in ((-30, 9), (-14, 3), (78, 5)): s += (abs(X + Y * .55 - g - 60) < wd)[..., None] * C('90b0e0') * .028      # a faint shine on the glass
    a = a * (1 - k) + s * k; F = Pic(W, H, 1, 15)
    for q in ([(6, 12), (151, 12)], [(6, 110), (151, 110)], [(151, 12), (170, 34), (170, 92), (151, 110)], [(48, 12), (48, 110)], [(7, 12), (7, 110)]): F.st(q, 2.9, ('343f70', '5868a0', '343f70'), ('8094c8', '8094c8') if q[0][0] < 151 else None)
    for x, y in [(x, y) for x in range(14, 150, 17) for y in (12, 110)] + [(48, y) for y in range(26, 104, 19)] + [(170, y) for y in (42, 62, 82)]: F.bl(x, y, .85, .85, ('141a38', 'c0d0f0'))
    for x, y in ((48, 12), (48, 110), (151, 12), (151, 110), (7, 12), (7, 110)): F.bl(x, y, 4.4, 4.4, ('2c3864', '5c6ca4', '98acd8')); F.bl(x, y, 1.7, 1.7, ('141a38', lamp))
    for x in (180, 188): F.st([(x, 0), (x, H)], 3, ('242c54', '4c5890', '242c54'), ('7c90c8', '7c90c8')); [F.st([(x - 3.4, y), (x + 3.4, y)], 1.3, ('687cb0', '98acd8')) for y in range(10, H, 26)]
    f, fk = F.done(); f = f.astype(float) * .70 * .8 + C('0c1030') * .2; f = dull(f * np.array(tint) / 32); fk = np.asarray(fk, float)[..., None]; sh = blur(np.roll(fk[..., 0], 2, 0), 1.3)[..., None]; a = a * (1 - .4 * sh * (1 - fk)); return a * (1 - fk) + f * fk
def nest(P, R):                                                              # a tunnel grown between the ribs of the ship
    ground(P, ['1c1030', '2c1844', '241438', '160c28'], 5, .3); P.bl(96, 88, 60, 70, ('1c1030', '3c2458', '5c3878'), lx=0, ly=0); P.bl(96, 92, 30, 42, ('4c2c68', '744a8c', '9c68a8'), lx=0, ly=0)
    for i in range(9):                                                       # hoops of the hull going away, each smaller
        k = 1 - i / 10.5; rx, ry = 104 * k, 98 * k; q = lambda a: (96 + cos(a) * rx, 90 + sin(a) * ry); P.st([q(a) for a in np.linspace(PI * .02, PI * 1.98, 26)], 4.6 * k + .5, ('1c1838', '3c3c68', '2c2850'), ('5c6498', '5c6498'))
        for b in np.linspace(0, 2 * PI, 9)[:-1]: a = b + i * .37; x, y = q(a); L = 15 * k; P.st([(x, y), (x + cos(a + 2.7) * L, y + sin(a + 2.7) * L), (x + cos(a + 3.4) * L * 1.8, y + sin(a + 3.4) * L * 1.8)], (3.4 * k, .3), ('3c1c50', '743e88', '9c5ca8'), ('d088d0', '9c5ca8'))
    for x, y, r in ((26, 128, 13), (48, 142, 9), (164, 132, 14), (142, 146, 9), (20, 40, 9), (172, 44, 10), (12, 150, 8), (182, 152, 8)): P.bl(x, y, r, r * 1.25, ('3c1c50', '6c3c80', 'a868b0'), edge='e0a0e0'); P.bl(x + 1, y + 1, r * .6, r * .78, ('1c5c64', '2c9c90', '90f0d8')); P.glow(x, y, r * 2, '54d8b8', .2); P.bl(x + r * .1, y + r * .15, r * .22, r * .34, ('0c2c38', '104048'))
    for _ in range(26): x = R.uniform(0, W); L = R.uniform(10, 44); P.st([(x, -2), (x + R.uniform(-5, 5), L * .6), (x + R.uniform(-7, 7), L)], (1.6, .3), ('3c1c50', '743e88', '9c5ca8'))
    def post(a): light(a, 96, 92, 54, '9050a8', .2)
    return post
def keep250(a, w):                                                       # 250 colours, gathered by the picture itself
    from paint import q565; from PIL import Image; q = q565(a); im = Image.fromarray(q).quantize(250, method=Image.Quantize.MEDIANCUT, dither=0).convert('RGB'); o = (np.array(im) // np.array([8, 4, 8]) * np.array([8, 4, 8])).astype(np.uint8); Image.fromarray(o).save(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'back%d.png' % w)); print('back', w, len(np.unique(o.reshape(-1, 3), axis=0)))
def make(w):
    if w in (3, 5, 6, 7, 8): keep250(ship(random.Random(6), (3, 5, 6, 7, 8).index(w)), w); return
    P = Pic(W, H, 1, 11 + w); R = random.Random(3 + w); post = [house, tree, book, None, nest][w](P, R); a, k = P.done(); a = a.astype(float); s, c, q = [(.66, '1c1028', .24), (.60, '141420', .25), (.86, '4c3c64', .18), (.74, '0c1030', .2), (.62, '140a24', .22)][w]; a = blur(a, (.45, .45, 0)); a = a * s * (1 - q) + C(c) * q; post(a); keep250(a, w)
if __name__ == '__main__':
    with ProcessPoolExecutor(9) as ex: list(ex.map(make, list(map(int, sys.argv[1:])) if len(sys.argv) > 1 else range(9)))
