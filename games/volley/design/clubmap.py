#!/usr/bin/env python3
"""The map of the roguelike: one enormous tennis court for each of the four worlds, and what stands about on it, seen from above at a slant. Solids by Fairway's design/solid.py.
python clubmap.py sheet OUT.png   |   clubmap.py bake -> src/clubmap.h"""
import sys, os, math; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'fairway', 'design')); import solid as S, things as F; from things import *
HERE = os.path.dirname(os.path.abspath(__file__)); EL = 52
# colours of the ground (three tones), of what lies outside the sidelines, and of the kiosk
WORLD = [dict(ground=[(44, 98, 168), (52, 110, 182), (62, 122, 194)], out=[(46, 118, 82), (54, 130, 90), (64, 142, 98)], roof='red', wall='cream', bag='red'),
    dict(ground=[(186, 88, 48), (200, 100, 56), (214, 114, 68)], out=[(150, 70, 42), (162, 78, 46), (174, 88, 54)], roof='orange', wall='cream', bag='blue'),
    dict(ground=[(78, 142, 58), (94, 158, 66), (112, 174, 78)], out=[(40, 96, 56), (48, 108, 62), (58, 120, 70)], roof='green', wall='white', bag='white'),
    dict(ground=[(86, 58, 142), (96, 66, 156), (108, 76, 170)], out=[(28, 34, 66), (34, 42, 78), (42, 52, 92)], roof='blue', wall='stone', bag='orange')]
def lines_(sx, sz): return lambda p: np.where(p[:, 1] > .3, np.min([np.abs(np.abs(p[:, 0]) - sx) + 0 * p[:, 0], np.abs(np.abs(p[:, 2]) - sz), np.where(np.abs(p[:, 0]) < sx, np.abs(np.abs(p[:, 2]) - sz * .5), 9), np.where(np.abs(p[:, 2]) < sz * .5, np.abs(p[:, 0]), 9)], 0) - .42 + 9 * ((np.abs(p[:, 0]) > sx + .5) | (np.abs(p[:, 2]) > sz + .5)), 9)
COURT = ['blue', 'orange', 'green', 'purple']
def court(w): return [P('green' if w is WORLD[0] else 'sand' if w is WORLD[1] else 'lime' if w is WORLD[2] else 'navy', box((0, 0, 0), (12.4, .8, 14.4), .4), (COURT[WORLD.index(w)], box((0, 1, 0), (8.6, 2, 11.6), 0)), ('white', lines_(7, 10)), v=-.13), P('white', box((0, 1.6, 0), (9, 1.3, .3), .1), v=.1)]
BALL = lambda x, y, z, r=1.6: ell((x, y, z), r)
def targets(w):      # the ball machine, and cones to hit
    cone = lambda x, z: [P('orange', lathe([(0, 7), (.9, 7), (3, .8), (4, .6), (4, 0), (0, 0)], .3, (x, 0, z)), ('white', lambda p: np.abs(p[:, 1] - 3.6) - .9), v=.05)]
    return [P('blue', box((-4, 5, -3), (6, 5, 5), 1), ('white', box((-4, 5, 2), (3.6, 1, 2), 0)), v=.05), P('dark', lathe([(3, 0), (7.4, 6), (6.4, 6), (0, 1)], .4, (-4, 10, -3)), v=.14), P('lime', any_(*[BALL(-4 + x, 15, -3 + z, 2.3) for x, z in ((-3, 0), (2, -2), (1.6, 2.6), (-1, 3))])), P('steel', cap((0, 5, 1), (4, 6, 5), 2, 2.4))] + cone(9, 6) + cone(3, 11) + cone(12, -4)
def roof(m, z0=0): return P(m, slab([(-13, 0), (-10, 7), (10, 7), (13, 0)], 9, .4, (0, 6, z0), (0, 0, 0)), ('white', lambda p: np.abs((p[:, 0] + 52) % 5.2 - 2.6) - 1.3), v=.05)
def shop(w): return [P(w['wall'], box((0, 2, -2), (11, 6, 7), .4), ('dark', box((0, 3, 6), (8, 3, 3), 0))), P('wood', box((0, 0, 6.4), (10, 2.4, 1.6), .3), v=.1), roof(w['roof'], -1)] + [P('lime', any_(ell((-5, 3.6, 7), 1.5), ell((-2, 3.6, 7), 1.5), ell((1, 3.6, 7), 1.5))), P('red', cap((5, 3, 7), (7, 6, 7), .8))]
def rest(w):      # the players' bench under a parasol, a towel over it, a bottle
    return [P('wood', any_(box((-1, 4, 2), (12, .9, 3.4), .3), box((-1, 8, -2), (12, 2, .8), .3)), v=.08), P('dark', any_(*[box((x, 2, 2), (.8, 2.4, 3), .2) for x in (-11, 9)])), P('white', any_(box((-6, 5.4, 2.2), (3, .6, 3.8), .3), box((-6, 3, 6), (3, 2.6, .5), .3)), ('red', any_(box((-6, 2, 7), (4, .5, 2), 0), box((-6, 5, 4.6), (4, 3, .4), 0))), v=.05), P('aqua', cap((4, 5, 2.6), (4, 8.6, 2.6), 1.3)), P('white', lathe([(0, 9), (5, 7.6), (10.6, 3), (0, 5)], .4, (3, 13, -7)), (w['roof'], lambda p: np.sin(np.arctan2(p[:, 0] - 3, p[:, 2] + 7) * 4)), v=.04), P('wood', cap((3, 0, -7), (3, 20, -7), .6))]
def event(w):      # a racket bag somebody has left, and nobody knows whose
    return [P(w['bag'], melt(1.6, box((0, 4, 3), (11, 3.4, 4.6), 2), ell((9, 4, 3), (4, 3.6, 4.6))), ('dark', box((0, 5.4, 3), (11, .5, 9), 0)), v=.04), P('dark', rope([(-6, 7, 5), (0, 11, 6), (6, 7, 5)], .8)), P('dark', any_(cap((-10, 5, 3), (-15, 6.4, 3), 1), cap((-10, 3.6, 5), (-14.6, 3, 5), 1)))] + place([P('bolt', rope([(-4.4, 9, 0), (-3, 13.6, 0), (3.4, 13.6, 0), (4.6, 9.4, 0), (.4, 6.4, 0), (0, 3.6, 0)], 1.9), v=.0), P('bolt', ell((0, -.6, 0), 2.1), v=.0)], (0, 9, -3), (-46, 0, 0), .92)
def chair(w): return [P('green', any_(*[cap((x, 0, z), (x * .6, 15, z * .5), .8) for x in (-5, 5) for z in (-4, 5)]), v=.1), P('wood', any_(*[box((0, 3 + 3.4 * i, 5 - i * .7), (4 - .3 * i, .5, .6), .1) for i in range(4)])), P('green', any_(box((0, 15, 0), (4.4, .8, 3.6), .3), box((0, 19, -3), (4.4, 3.6, .7), .3)), v=.05), P('white', box((0, 25, 0), (6, .7, 5), .3), v=.05), P('steel', any_(cap((-5, 16, -3), (-5, 25, -3), .5), cap((5, 16, -3), (5, 25, -3), .5)))]
def basket(w): return [P('steel', both(box((0, 4, 0), (5.6, 4, 5), .4), lambda p: np.minimum(np.abs((p[:, 0] + 50) % 3 - 1.5), np.abs((p[:, 1] + 50) % 3 - 1.5)) - .5), v=.1), P('lime', any_(*[BALL(x, 8, z, 2.1) for x, z in ((-3, -2), (2, -3), (3, 2), (-2, 2.4), (0, 0))])), P(w['bag'], rope([(-5.6, 8, 0), (0, 14, 0), (5.6, 8, 0)], .8))]
def towel(w): return [P('white', box((0, .6, 0), (7, .8, 4.6), .4), (w['roof'], any_(box((-5, 1, 0), (.8, 2, 6), 0), box((5, 1, 0), (.8, 2, 6), 0))), v=.02), P('lime', BALL(9, 1.6, 3))]
def racket(w): return [P(w['bag'], any_(*[lambda p: np.hypot((np.hypot((p[:, 0] + 3) / 5, p[:, 2] / 4) - 1) * 4.4, p[:, 1] - 1) - .9]), v=.06), P('white', lambda p: np.maximum(np.maximum((np.hypot((p[:, 0] + 3) / 5, p[:, 2] / 4) - 1) * 4, np.abs(p[:, 1] - .8) - .3), np.minimum(np.abs((p[:, 0] + 50) % 2.6 - 1.3), np.abs((p[:, 2] + 50) % 2.6 - 1.3)) - .4), v=.1), P('dark', cap((2, 1, 0), (10, 1, 2), 1)), P('lime', BALL(-3, 2, 6.4))]
def train(w):      # a gym mat with weights, a hurdle and a skipping rope
    bell = lambda x, z, r, m: [P('steel', cap((x - 9, 3, z), (x + 9, 3, z), .8)), P(m, any_(F.cyl_((x - 9.4, 3, z), (x - 7, 3, z), r), F.cyl_((x + 7, 3, z), (x + 9.4, 3, z), r)), v=.06)]
    return [P('navy', box((0, .4, 1), (14.4, .6, 11), .4), (w['roof'], any_(box((0, 1, -9), (14, 2, .8), 0), box((0, 1, 11), (14, 2, .8), 0))), v=.1)] + bell(-1, 7, 4, 'red') + bell(1, -1, 3.2, 'dark') + [P('white', box((-1, 13, -7), (11, 2.2, .7), .3), ('red', any_(*[box((x, 13, -7), (1.6, 4, 2), 0) for x in (-8, -1, 6)])), v=.05), P('steel', any_(cap((-10, 13, -7), (-10, 1, -7), .8), cap((8, 13, -7), (8, 1, -7), .8)))]
def boss(w):      # a stadium
    bowl = lambda p: np.maximum(np.maximum((np.hypot(p[:, 0] / 27, p[:, 2] / 21) - 1) * 21, np.abs(p[:, 1] - 4) - 6 - np.clip((np.hypot(p[:, 0] / 27, p[:, 2] / 21) - .6) * 8, 0, 4)), -(np.hypot(p[:, 0] / 17, p[:, 2] / 14.6) - 1) * 14)
    crowd = lambda p: np.where((p[:, 1] > 2) & (noise(p, 1.6, 3) > .52) & (np.hypot(p[:, 0] / 27, p[:, 2] / 21) < .93), -1., 1.); crowd2 = lambda p: np.where((p[:, 1] > 2) & (noise(p, 1.5, 9) > .58) & (np.hypot(p[:, 0] / 27, p[:, 2] / 21) < .93), -1., 1.)
    return [P(w['wall'], bowl, ('navy', lambda p: np.where((np.hypot(p[:, 0] / 27, p[:, 2] / 21) < .94) & (p[:, 1] > 1), -1., 1.)), ('cream', crowd), (w['roof'], crowd2), v=.05)] + place(court(w), (0, 0, 0), k=.98) + [q for x, z in ((-25, -12), (25, -12), (-25, 13), (25, 13)) for q in (P('steel', cap((x, 4, z), (x, 19, z), .9)), P('bolt', box((x, 20, z), (3, 1.8, 1), .4)))]
def drawn(a): i, j, x, y, w, h = a; n = SPR[j][0]; S.W, S.H = w, h; return S.render(place(parts(i)[j], (0, UP.get(n, 0), 0)), elev=EL)
def smooth(n, k, seed):
    r = np.random.default_rng(seed); g = r.random((k, k)); y, x = np.mgrid[0:n, 0:n] * k / n; i, j = y.astype(int), x.astype(int); u, v = y - i, x - j; u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v); q = lambda a, b: g[(i + a) % k, (j + b) % k]; return q(0, 0) * (1 - u) * (1 - v) + q(1, 0) * u * (1 - v) + q(0, 1) * (1 - u) * v + q(1, 1) * u * v
BAY = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16.
def tones(cols, n, seed):      # a ground that joins at its edges: soft patches, grain, a few tufts
    f = smooth(n, 4, seed) * .5 + smooth(n, 8, seed + 1) * .3 + smooth(n, 16, seed + 2) * .2; f = (f - f.min()) / (f.max() - f.min()); b = np.tile(BAY, (n // 4, n // 4)); q = np.clip((f * 2.2 + b * .8 - .1).astype(int), 0, 2); o = np.array(cols, float)[q]; r = np.random.default_rng(seed + 5)
    for _ in range(n * n // 60): y, x = r.integers(n, size=2); o[y, x] *= .84; o[(y - 1) % n, x] *= 1.09
    return o.clip(0, 255)
def surface(i, cols, n, seed):      # hard: fine grains; clay: brushed and scuffed; grass: mown in stripes
    o = tones(cols, n, seed); y, x = np.mgrid[0:n, 0:n]
    if i == 1: r = np.random.default_rng(seed); o *= (1 + .035 * np.sign(np.sin(y * np.pi / 2)))[..., None]; [o.__setitem__((slice(a % n, a % n + 1), slice(b, b + 7)), o[a % n:a % n + 1, b:b + 7] * 1.13) for a, b in r.integers(0, n - 8, size=(16, 2))]
    if i == 2: o *= np.where((y // 16) & 1, .93, 1.06)[..., None]
    return o.clip(0, 255)
SW, SH = 128, 176; SPR = [('TARGETS', 0, 64, 36, 32), ('SHOP', 36, 64, 34, 32), ('REST', 70, 64, 34, 32), ('EVENT', 0, 96, 36, 32), ('BOSS', 0, 128, 64, 48), ('CHAIR', 106, 64, 20, 32), ('BASKET', 40, 98, 18, 20), ('TOWEL', 62, 98, 26, 14), ('RACKET', 92, 98, 28, 16), ('TRAIN', 68, 132, 36, 34)]      # name, x, y, w, h on the sheet
UP = {'BOSS': -1, 'EVENT': -7, 'SHOP': -3, 'REST': -8, 'TARGETS': -7, 'CHAIR': -10, 'BASKET': -5, 'TOWEL': 0, 'RACKET': 0, 'TRAIN': -7}
def parts(i): w = WORLD[i]; return [targets(w), shop(w), rest(w), event(w), boss(w), chair(w), basket(w), towel(w), racket(w), train(w)]
def world(i, pool):
    w = WORLD[i]; im = np.zeros((SH, SW, 3)); al = np.zeros((SH, SW), bool); im[:64, :64] = surface(i, w['ground'], 64, i * 10 + 1); im[:64, 64:] = tones(w['out'], 64, i * 10 + 2); al[:64] = 1
    for (n, x, y, a, b), (c, m) in zip(SPR, pool.map(drawn, [(i, j, *q[1:]) for j, q in enumerate(SPR)])): im[y:y + b, x:x + a] = c; al[y:y + b, x:x + a] = m
    return im, al
def quant(im, al, K=111):
    px = im[al]; w3 = np.array([.55, .75, .4]); lab = lambda c: c * w3; u, n = np.unique(px.round(), axis=0, return_counts=True); C = [u[n.argmax()]]; d = ((lab(u) - lab(C[0])) ** 2).sum(1)
    while len(C) < min(K, len(u)): C.append(u[(d * n ** .5).argmax()]); d = np.minimum(d, ((lab(u) - lab(C[-1])) ** 2).sum(1))
    C = np.array(C, float)
    for _ in range(8): k = ((lab(u)[:, None] - lab(C)[None]) ** 2).sum(2).argmin(1); C = np.array([np.average(u[k == i], axis=0, weights=n[k == i]) if (k == i).any() else C[i] for i in range(len(C))])
    C = C[np.argsort(C.sum(1))]; k = np.zeros(al.shape, int); k[al] = np.concatenate([((lab(q)[:, None] - lab(C)[None]) ** 2).sum(2).argmin(1) for q in np.array_split(px, 40)]) + 1; return k, C.round().astype(int)
if __name__ == '__main__':
    with ProcessPoolExecutor(10) as pool: R = [world(i, pool) for i in range(4)]
    if sys.argv[1] == 'sheet':
        o = Image.new('RGB', (4 * 260 * 2, SH * 4), (20, 24, 34))
        for i, (im, al) in enumerate(R):
            k, C = quant(im, al); z = np.vstack([[60, 90, 60], C])[k]; o.paste(Image.fromarray(z.astype(np.uint8)).resize((SW * 4, SH * 4), 0), (i * 520, 0))
        o.save(sys.argv[2])
    else:
        from coder import tight; at, dat, pal = [], [], []
        with ProcessPoolExecutor(4) as ex: Q = list(ex.map(quant, [r[0] for r in R], [r[1] for r in R])); D = list(ex.map(tight, [q[0] for q in Q], [7] * 4))
        for (k, C), d in zip(Q, D): at.append(len(dat)); dat += list(d); pal.append([0] + [int(r) >> 3 << 11 | int(g) >> 2 << 5 | int(b) >> 3 for r, g, b in C])
        print(len(dat), 'bytes'); open(HERE + '/../src/clubmap.h', 'w').write('/* The court and the stops of the map of the roguelike, a sheet of %d x %d for each world. Made by design/clubmap.py bake: do not edit. */\nenum { %s, NMS };\n#define MSW %d\n#define MSH %d\nstatic const uint8_t MSPR[NMS][4] = { %s };\nstatic const uint32_t MSAT[4] = { %s };\nstatic const uint16_t MSPAL[4][%d] = { %s };\nstatic const uint8_t MSDATA[] = { %s };\n' % (SW, SH, ', '.join('MS_' + s[0] for s in SPR), SW, SH, ', '.join('{ %d, %d, %d, %d }' % s[1:] for s in SPR), ', '.join(map(str, at)), len(pal[0]), ', '.join('{ %s }' % ', '.join(map(str, p)) for p in pal), ','.join(map(str, dat))))
