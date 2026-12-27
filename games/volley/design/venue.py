"""The places: each court with its walls, crowd and view, painted once at full care and packed for the game.
  venue.py sheet OUT.png [NAMES]      whole pictures and what the screen shows, side by side
  venue.py bake                       -> src/venues.h
The camera is the game's (eye() in src/draw.inc): 40 m back, looking down, 436 dots to a metre at one metre. The picture is 176 x 200; the screen is a window of 128 x 128 in it."""
import sys, os, math, numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); W, H, CX, CY = 176, 200, 88, 173; HW, HL, SB, DW, NET = 4.6, 11., 6.2, 5.95, .95; ZB = HL + 5.4; XS = 9.4
def hexc(s): return np.array([int(s[i:i + 2], 16) for i in (0, 2, 4)], float)
def eye(x, y, z): v = z + HL; d = 40 + .893 * v - .45 * y; k = 436 / d; return CX + x * k, CY - k * (.45 * v + .893 * y), k
def noise(x, z, s, seed=0):      # smooth noise, about -1..1
    x, z = x / s + seed * 17.3, z / s + seed * 7.1; i, j = np.floor(x), np.floor(z); u, v = x - i, z - j; u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    h = lambda a, b: (lambda q: q - np.floor(q))(np.sin(a * 127.1 + b * 311.7 + seed * 74.7) * 43758.5453) * 2 - 1
    return (h(i, j) * (1 - u) + h(i + 1, j) * u) * (1 - v) + (h(i, j + 1) * (1 - u) + h(i + 1, j + 1) * u) * v
def fbm(x, z, s, seed=0): return noise(x, z, s, seed) * .55 + noise(x, z, s / 2, seed + 1) * .3 + noise(x, z, s / 4, seed + 2) * .15
# court: the playing part, side: round it, wall, seat, stone: what they are made of; crowd: what they wear; rows of seats; view: what is behind
V = {
 'LONDON':    dict(kind='grass', court='5c9a3c', side='4c8834', wall='17402c', trim='dce8d0', seat='24523a', stone='1c3a2c', line='f4f6ec', rows=8, full=.94, wear='b49a5e', view='london', crowd='f2f0e8 f2f0e8 e4dccc c8d4e4 9cb4d0 d8a8a0 f0d890 6c84a4 b8c8a4', hats=.18, chair='17402c', flowers=('b48ce0', 'f0ecf8')),
 'PARIS':     dict(kind='clay', court='c8623a', side='b8552f', wall='1c4a3a', trim='e8e0cc', seat='a89c84', stone='6c6454', line='f6eee0', rows=9, full=.95, view='paris', crowd='f0ead8 e8dcc0 f4f0e8 c4b498 d89a78 90a8c0 5c6c80 e0c078 b05848', hats=.4, chair='1c4a3a'),
 'NEW YORK':  dict(kind='hard', court='2c62a8', side='3c8460', wall='163a6c', trim='f0f0f0', seat='27497c', stone='1a2c4c', line='f6faff', rows=11, full=.97, view='newyork', crowd='e84c44 f0f0f0 3c6cb4 f0c04c 2c3444 6cb0d8 f08850 88c078 c8ccd8', hats=.1, chair='163a6c'),
 'MELBOURNE': dict(kind='hard', court='2f84c8', side='1f5fa4', wall='123c74', trim='78d0f0', seat='4a7cae', stone='22406c', line='ffffff', rows=9, full=.93, view='melbourne', crowd='f4f4ee f8d860 f09048 58b878 f4f4ee e85c6c 78c4e8 3a5a90 fff0b0', hats=.3, chair='f0f4f8'),
 'MONACO':    dict(kind='clay', court='cc6a40', side='bc5c36', wall='2c5a78', trim='f0e6d0', seat='c8a888', stone='a08468', line='f8f0e4', rows=4, full=.92, view='monaco', crowd='f4f0e6 f4ece0 e8d4b0 8cb4d4 5a7ca8 e8a890 d8c090 f0f0f0', hats=.3, chair='2c5a78'),
 'ROME':      dict(kind='clay', court='c05a38', side='b04e30', wall='6c7c58', trim='ece4d4', seat='e4dccc', stone='c0b6a4', line='f6eee2', rows=5, full=.9, view='rome', crowd='f0e8d8 e0a070 c86450 6888a8 f0d8a0 98a878 f8f4ec 4c5c78', hats=.2, chair='ece4d4'),
 'DESERT':    dict(kind='hard', court='6a58a8', side='4c8a6c', wall='34406c', trim='f0dca8', seat='b8946c', stone='8c6c50', line='fafaff', rows=5, full=.9, view='desert', crowd='f8f4e8 f0c878 e88c5c 78b8c8 f8f4e8 c86878 88a86c 5c6ca0', hats=.45, chair='34406c'),
 'ALPS':      dict(kind='clay', court='c46844', side='b05a38', wall='6c4a30', trim='f0e4cc', seat='8c6440', stone='5c4430', line='f8f0e4', rows=3, full=.9, view='alps', crowd='f0f0ec c84840 4870a8 f0c860 789c60 e8e0d0 34445c', hats=.2, chair='6c4a30', flowers=('e04848', 'f4f0f0')),
 'ARENA':     dict(kind='hard', court='2a58b0', side='23263c', wall='14162a', trim='3cc8f0', seat='1c2038', stone='10121f', line='f8fcff', rows=13, full=.96, view='arena', crowd='4c5478 5c648c 3c4468 6c6c90 444a70 7c7494 505c84', hats=0, chair='2c3050', dark=1),
 'PARK':      dict(kind='hard', court='5a8f6c', side='a85a48', wall='4c6a4c', trim='c8d0c8', seat='8c7454', stone='5a5a50', line='f0f4ec', rows=0, full=0, view='park', crowd='f0f0f0 e06050 5080c0 f0c860', hats=.2, chair='6c5a40'),
}
def court(v, x, z):      # the ground, at any places
    ax, az = np.abs(x), np.abs(z); s, c = hexc(v['side']), hexc(v['court']); inn = (ax < DW) & (az < HL); k = v['kind']; o = np.where(inn[..., None], c, s); n = fbm(x, z, 2.2, 3); fine = noise(x, z, .16, 9); far = (z + HL) / 28
    if k == 'grass':
        band = np.where(np.floor((x + DW * 4 + .001) / 1.19).astype(int) % 2 == 0, 1.06, .93); o = o * band[..., None]; o = o * (1 + .05 * n + .05 * fine)[..., None]
        # worn where they play: along both baselines, a little at the service line
        w = np.exp(-((az - HL - .15) / .95) ** 2) * np.exp(-(ax / 3.3) ** 4) * 1.02 + .34 * np.exp(-((az - HL + 1.5) / 1.6) ** 2) * np.exp(-(ax / 2.6) ** 2) + .2 * np.exp(-((az - SB) / .8) ** 2) * np.exp(-(ax / 1.4) ** 2); w = np.clip(w * (1.05 + .75 * fbm(x, z, .8, 5) + .3 * fine), 0, .92)[..., None]; o = o * (1 - w) + hexc(v['wear']) * (1 + .07 * fine[..., None]) * w
    elif k == 'clay':
        o = o * (1 + .05 * n + .035 * fine + .022 * np.sin(z * 9 + n * 2))[..., None]      # drawn with the broom
        sc = np.clip(fbm(x * 1.6, z * .55, .7, 11) * 2.2 - .55, 0, 1) * np.exp(-((az - HL - .2) / 1.7) ** 2) * np.exp(-(ax / 4.2) ** 4); o = o * (1 + .20 * sc)[..., None] + np.array([12, 10, 8.]) * sc[..., None]; dk = np.clip(fbm(x, z * .5, .55, 21) * 2.4 - .8, 0, 1) * np.exp(-((az - HL - .4) / 1.4) ** 2) * np.exp(-(ax / 4) ** 4); o = o * (1 - .16 * dk)[..., None]
    else:
        o = o * (1 + .025 * n + .012 * fine)[..., None]; sc = np.clip(fbm(x, z, .5, 31) * 2 - .9, 0, 1) * np.exp(-((az - HL) / 1.3) ** 2) * np.exp(-(ax / 3.6) ** 4); o = o * (1 - .13 * sc)[..., None]
    return o * (1.07 - .12 * far)[..., None]
def lines(x, z, ex, ez):      # how much of a white line is here. ex, ez: half a dot in metres
    b = lambda d, half, e: np.clip((half + e - np.abs(d)) / (2 * e), 0, 1) * np.minimum(1, (half * 2 + .0) / (2 * e) * 1.35 + .22); ax, az = np.abs(x), np.abs(z); L = np.zeros(x.shape)
    for d, m, e in ((ax - DW, az < HL + .05, ex), (ax - HW, az < HL + .05, ex), (az - HL, ax < DW + .05, ez), (az - SB, ax < HW + .03, ez), (x, az < SB, ex), (x, (az > HL - .32) & (az < HL), ex)): L = np.maximum(L, b(d, .05, e) * m)
    return np.minimum(1, L * 1.25)
def ground(v, SS=4):
    ys, xs = np.mgrid[0:H * SS, 0:W * SS]; sx, sy = (xs + .5) / SS, (ys + .5) / SS; t = (CY - sy) / 436; vv = 40 * t / (.45 - .893 * t); ok = t < .5; vv = np.where(ok, vv, 1e3); k = 436 / (40 + .893 * vv); x = (sx - CX) / k; z = vv - HL
    c = court(v, x, z); L = lines(x, z, .5 / k, .5 / (k * .5))[..., None]; Lc = hexc(v['line'])
    if v['kind'] == 'clay': L = L * (1 - .35 * np.clip(fbm(x, z, .5, 41) * 2 - .3, 0, 1))[..., None]
    if v['kind'] == 'grass': L = L * (1 - .25 * np.clip(fbm(x, z, .6, 42) * 2 - .3, 0, 1))[..., None]
    c = c * (1 - L) + Lc * L; ex = (np.abs(x) > XS)[..., None]; c = np.where(ex, c * (.7 if v['rows'] else 1), c)
    return c.reshape(H, SS, W, SS, 3).mean((1, 3))
class Pic:
    def __init__(s, a): s.a = a; s.crowd = np.zeros(a.shape[:2], bool)
    def dot(s, x, y, c, a=1.):
        x, y = int(math.floor(x)), int(math.floor(y))
        if 0 <= x < W and 0 <= y < H: s.a[y, x] = s.a[y, x] * (1 - a) + c * a
    def box(s, x0, y0, x1, y1, c, a=1.): x0, x1 = max(0, int(x0)), min(W, int(x1)); y0, y1 = max(0, int(y0)), min(H, int(y1)); s.a[y0:y1, x0:x1] = s.a[y0:y1, x0:x1] * (1 - a) + c * a
def shade(c, k): return np.clip(c * k, 0, 255)
def ramp(y, stops):      # colours down the sky
    for (a, c), (b, d) in zip(stops, stops[1:]):
        if y <= b: t = min(1, max(0, (y - a) / (b - a))); return hexc(c) * (1 - t) + hexc(d) * t
    return hexc(stops[-1][1])
def dither(y, n, x): return (int(y) * 7 + int(x) * 3) % 4 / 4. * n
from views import VIEW
def people(P, v, x, y, k, rng, dim=1.):      # one spectator, sitting: head, shoulders. x, y: the seat, k: dots to a metre
    cols = v['crowd'].split(); c = shade(hexc(cols[rng.integers(len(cols))]), dim * rng.uniform(.86, 1.06)); sk = shade(hexc(['f0c49c', 'e0a878', 'b87848', '8a5434', 'f4d0ac'][rng.integers(5)]), dim); hr = shade(hexc(['3c2a1c', '1c1614', '6c4a28', 'c8a058', '9c9c98'][rng.integers(5)]), dim); x, y = int(x), int(y)
    if rng.random() < v['hats']: hr = shade(hexc(['f8f4e4', 'f8f4e4', 'e8d8a8', '3c5c90'][rng.integers(4)]), dim)
    for j, row in enumerate(('.hh.', '.ss.', 'cccc', 'cCCc')):
        for i, q in enumerate(row):
            X, Y = x + i, y - 4 + j
            if q == '.' or not (0 <= X < W and 0 <= Y < H): continue
            P.a[Y, X] = dict(h=hr, s=sk if i == 1 else shade(sk, .82), c=c, C=shade(c, .84))[q]; P.crowd[Y, X] = 1
def paint(name):
    v = V[name]; rng = np.random.default_rng(sum(map(ord, name))); P = Pic(ground(v)); ybase = eye(0, 0, ZB)[1]; wh = 1.25; ytop = eye(0, wh, ZB)[1]; a = P.a; wall, trim = hexc(v['wall']), hexc(v['trim'])
    rows = v['rows']; rise, deep = .42, .85; seats = [(wh + .1 + i * rise, ZB + .3 + i * deep) for i in range(rows)]; last = eye(0, seats[-1][0] + .9, seats[-1][1])[1] if rows else ytop
    VIEW[v['view']](P, v, int(math.ceil(last)), rng, ybase)
    for y in range(max(0, int(last)), int(ytop) + 1): a[y] = hexc(v['stone']) if rows else a[y]
    for i in range(rows - 1, -1, -1):      # the stand, from the top row down
        sy, sz = seats[i]; x0, yy, k = eye(0, sy, sz); y1 = eye(0, sy - rise, sz)[1]; dim = (1 - .028 * i) * (.8 if v.get('dark') else 1); P.box(0, round(yy) - 1, W, round(y1) + 1, shade(hexc(v['seat']), .9 * dim)); P.box(0, round(yy) - 1, W, round(yy), shade(hexc(v['seat']), 1.16 * dim))
        wide = 4.35; n = int(W / wide) + 2; off = rng.uniform(0, wide)
        for q in range(n):
            x = q * wide - off; X = (x - CX) / k
            if abs((X + 60) % 8.6 - 4.3) < .42: P.box(x, round(yy) - 1, x + 4, round(y1) + 1, shade(hexc(v['stone']), 1.35 * dim)); continue      # the stairs
            if rng.random() < v['full']: people(P, v, x, round(yy) + 1, k, rng, dim)
    # the wall behind the court
    if rows or v['view'] != 'park':
        for y in range(int(round(ytop)), int(round(ybase))): a[y] = shade(wall, 1.12 - .3 * (y - ytop) / (ybase - ytop))
        a[int(round(ytop))] = shade(trim, .92 if not v.get('dark') else 1)
        nm = {'LONDON': 'LONDON', 'NEW YORK': 'NEW YORK', 'DESERT': 'DESERT CUP', 'ALPS': 'ALPEN CUP', 'ARENA': 'THE FINALS'}.get(name, name)
        for x0 in (CX,): text(P, nm, x0, int(round(ytop)) + 3, trim, .78)
    if v.get('flowers'):
        for x in range(W):
            for j in range(3):
                g = shade(hexc('3c7a34'), rng.uniform(.75, 1.15)); f = hexc(v['flowers'][rng.integers(2)]); a[int(round(ybase)) - 1 + j - 1, x] = f if rng.random() < (.5 if j < 2 else .15) else g
    y = int(round(ybase)); sh = v.get('dark')
    for j, q in enumerate((.72, .82, .92)): a[y + (1 if v.get('flowers') else 0) + j] *= q      # the shade at its foot
    for s in (-1, 1): sides(P, v, s, rng)
    if v.get('dark'): spot(P)
    furniture(P, v, rng); P.top = int(math.ceil(last)) if rows else int(round(ybase)); return P
FONT = {c: r for c, r in zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ ', '757 656 344 656 746 744 357 575 727 113 565 447 577 657 257 644 256 665 316 722 557 552 577 525 522 716 000'.split())}
GL = dict(A=('010', '101', '111', '101'), B=('110', '111', '101', '110'), C=('011', '100', '100', '011'), D=('110', '101', '101', '110'), E=('111', '110', '100', '111'), F=('111', '110', '100', '100'), G=('011', '100', '101', '011'), H=('101', '111', '101', '101'), I=('1', '1', '1', '1'), K=('101', '110', '110', '101'), L=('10', '10', '10', '11'), M=('10001', '11011', '10101', '10001'), N=('1001', '1101', '1011', '1001'), O=('010', '101', '101', '010'), P=('110', '101', '110', '100'), R=('110', '101', '110', '101'), S=('011', '110', '011', '110'), T=('111', '010', '010', '010'), U=('101', '101', '101', '111'), W=('10001', '10101', '11011', '10001'), Y=('101', '101', '010', '010')); GL[' '] = ('00',) * 4
def text(P, s, cx, y, c, a=1.):
    w = sum(len(GL[q][0]) + 1 for q in s) - 1; x = int(cx - w / 2)
    for q in s:
        for j, r in enumerate(GL[q]):
            for i, b in enumerate(r):
                if b == '1': P.dot(x + i, y + j, c, a)
        x += len(GL[q][0]) + 1
def quad(P, pts, col):      # a flat piece in the world: four corners, col(u, v) gives its colour
    q = [eye(*p)[:2] for p in pts]; x0, x1 = min(p[0] for p in q), max(p[0] for p in q); y0, y1 = min(p[1] for p in q), max(p[1] for p in q)
    for y in range(max(0, int(y0)), min(H, int(y1) + 1)):
        for x in range(max(0, int(x0)), min(W, int(x1) + 1)):
            px, py, ins, n = x + .5, y + .5, False, len(q)
            for i in range(n):
                (ax, ay), (bx, by) = q[i], q[i - 1]
                if (ay > py) != (by > py) and px < (bx - ax) * (py - ay) / (by - ay) + ax: ins = not ins
            if ins: P.a[y, x] = col(x, y)
def sides(P, v, s, rng):      # the wall and the first seats along the side
    w = hexc(v['wall']); X = XS * s; wh = 1.1
    if v['view'] == 'park': return
    quad(P, [(X, 0, -HL - 6), (X, 0, ZB), (X, wh, ZB), (X, wh, -HL - 6)], lambda x, y: shade(w, .82)); n = 3 if v['rows'] else 0
    for r in range(n):
        x0 = X + s * (.2 + r * .85); y0 = wh + r * .42; quad(P, [(x0, y0, -HL - 6), (x0, y0, ZB + 6), (x0 + s * .9, y0 + .42, ZB + 6), (x0 + s * .9, y0 + .42, -HL - 6)], lambda x, y: shade(hexc(v['seat']), .85))
        for q in range(46):
            z = ZB + 4 - q * .62
            if rng.random() < v['full']: x, y, k = eye(x0 + s * .45, y0 + .5, z); people(P, v, x - 2, y + 2, k, rng, .9 if not v.get('dark') else .7)
def spot(P):      # the lamps of the arena: everything but the court lies in the dark
    for y in range(H):
        for x in range(W):
            if P.crowd[y, x]: continue
            t = (CY - y) / 436; z = 40 * t / (.45 - .893 * t) - HL if t < .5 else 99; k = 436 / (40 + .893 * (z + HL)); X = (x - CX) / k; d = max(abs(X) / 9., abs(z) / 15.5); P.a[y, x] *= 1.08 if d < .72 else max(.62, 1.08 - (d - .72) * 1.4) if z < 17 else 1
def furniture(P, v, rng):      # the umpire up on the chair, benches, the people of the court
    ch, ink = hexc(v['chair']), hexc('20242c'); x, y, k = eye(6.75, 0, .1); x, y = int(x), int(y); wood = shade(ch, 1.25); dk = shade(ch, .7)
    for i in range(-5, 12): P.dot(x + i, y + 1, P.a[min(H - 1, y + 1), min(W - 1, max(0, x + i))] * .62)
    for j in range(15): P.dot(x - 3 - (j > 9), y - j, wood); P.dot(x + 4 + (j < 5), y - j, dk); P.dot(x - 1 + (j < 5) * -1, y - j, dk, .8) if j % 1 == 0 and j < 13 else 0
    for j in (3, 7, 11): P.box(x - 3, y - j, x + 5, y - j + 1, shade(ch, 1.05))
    P.box(x - 4, y - 16, x + 6, y - 13, wood); P.box(x + 4, y - 21, x + 6, y - 13, dk)
    navy, sk = hexc('2c3c60') if name_is_light(v) else hexc('e8e4d8'), hexc('e0ac80'); P.box(x - 1, y - 21, x + 4, y - 16, navy); P.box(x - 4, y - 17, x + 2, y - 15, shade(navy, .8)); P.box(x - 4, y - 15, x - 2, y - 11, shade(navy, .8)); P.box(x, y - 25, x + 3, y - 21, sk); P.box(x, y - 26, x + 3, y - 24, hexc('f4f0e4')); P.dot(x - 1, y - 24, hexc('f4f0e4'))
    for s in (-1,):      # a bench with bags on the other side
        bx, by, _ = eye(-7.2, 0, .8); bx, by = int(bx), int(by); P.box(bx - 6, by, bx + 8, by + 2, P.a[by, max(0, bx)] * .62); P.box(bx - 5, by - 4, bx + 6, by - 2, wood); P.box(bx - 5, by - 2, bx - 4, by + 1, dk); P.box(bx + 5, by - 2, bx + 6, by + 1, dk); P.box(bx - 3, by - 7, bx + 1, by - 4, hexc('d84c40')); P.box(bx - 3, by - 7, bx + 1, by - 6, hexc('f08070')); P.box(bx + 2, by - 5, bx + 5, by - 4, hexc('f4f4f0'))
    if v['rows'] < 3: return
    top = hexc(v['trim']) if v['kind'] != 'grass' else hexc('3c4c80')
    for X in (-7.9, -4.3, 4.3, 7.9):      # line judges and ball boys at the back wall
        kid = abs(X) < 5; px, py, _ = eye(X, 0, ZB - .45); person(P, int(px), int(py), hexc('3c6cb0') if kid else top, hexc('28304c') if not kid else hexc('e8e4dc'), sk, 8 if kid else 9)
    for X, Z in ((6.0, 1.0), (-6.0, -.9)): px, py, _ = eye(X, 0, Z); person(P, int(px), int(py), hexc('3c6cb0'), hexc('e8e4dc'), sk, 7, 1)
def name_is_light(v): return True
def person(P, x, y, shirt, legs, sk, h, crouch=0):
    for i in range(-2, 5): P.dot(x + i, y + 1, P.a[min(H - 1, y + 1), min(W - 1, max(0, x + i))] * .66)
    b = 2 if crouch else h - 5
    P.box(x - 1, y - b, x + 2, y + 1, legs); P.dot(x, y, P.a[y, max(0, x)] * .8) if not crouch else 0; P.box(x - 1, y - b - 3, x + 2, y - b, shirt); P.box(x + 1, y - b - 3, x + 2, y - b, shade(shirt, .8)); P.box(x - 1, y - b - 5, x + 1, y - b - 3, sk); P.box(x - 1, y - b - 6, x + 1, y - b - 5, hexc('38281c'))
def net(P):      # only for looking at: the game draws the net itself, over the far player
    x0, y1, k = eye(-DW - .35, 0, 0); y0 = eye(0, NET, 0)[1]; x1 = eye(DW + .35, 0, 0)[0]
    for x in range(int(x0), int(x1) + 1):
        for y in range(int(y0) + 1, int(y1) + 1): P.dot(x, y, hexc('10181c'), .42 if (x + y) & 1 else .2)
        P.dot(x, y0, hexc('fafafa')); P.dot(x, y0 + 1, hexc('d8dce0'), .55)
    P.box(CX, y0, CX + 1, y1 + 1, hexc('f0f0f0'))
    for x in (int(x0), int(x1)): P.box(x, y0 - 1, x + 1, y1 + 2, hexc('2c3438'))
def img(P): return Image.fromarray(np.clip(P.a + .5, 0, 255).astype('uint8'))
def bake(n):
    from coder import tight
    P = paint(n); a = np.clip(P.a, 0, 255); m = P.crowd; out = np.zeros((H, W), int); pal = []
    for sel, k, base in ((~m, 100, 0), (m, 28, 100)):
        px = a[sel].astype('uint8'); 
        if not len(px): pal += [(0, 0, 0)] * k; continue
        q = Image.fromarray(px.reshape(1, -1, 3)).quantize(k, method=Image.Quantize.MAXCOVERAGE if 0 else Image.Quantize.MEDIANCUT, kmeans=3, dither=0); c = q.getpalette()[:k * 3]; c += [0] * (k * 3 - len(c)); c = [tuple(c[i:i + 3]) for i in range(0, k * 3, 3)]; idx = np.asarray(q)[0].astype(int)
        order = sorted(range(k), key=lambda i: sum(c[i])); inv = [0] * k
        for i, j in enumerate(order): inv[j] = i
        out[sel] = base + np.array(inv)[idx]; pal += [c[j] for j in order]
    look = np.array(pal, 'uint8')[out]; Image.fromarray(look).save(f'/tmp/claude-1000/ten/q_{n.replace(" ", "_")}.png')
    return [(r >> 3) << 11 | (g >> 2) << 5 | b >> 3 for r, g, b in pal], tight(out, 7), P.top
if __name__ == '__main__':
    from concurrent.futures import ProcessPoolExecutor
    if sys.argv[1] == 'sheet':
        N = sys.argv[3:] or list(V); N = [n.replace('_', ' ') for n in N]
        with ProcessPoolExecutor(6) as ex: Q = list(ex.map(paint, N))
        cols = min(len(N), 5); S = Image.new('RGB', (cols * (W * 2 + 8), (len(N) + cols - 1) // cols * (H * 2 + 8)))
        for i, (n, P) in enumerate(zip(N, Q)): net(P); S.paste(img(P).resize((W * 2, H * 2), 0), (i % cols * (W * 2 + 8), i // cols * (H * 2 + 8)))
        S.save(sys.argv[2])
    if sys.argv[1] == 'bake':
        sys.path.insert(0, os.path.join(HERE, '..', '..', 'fairway', 'design')); from coder import tight, pack
        N = list(V)
        with ProcessPoolExecutor(8) as ex: R = list(ex.map(bake, N))
        o = ['/* The places, packed by design/venue.py: 128 colours each (from CROWD0 on: people, who can move), then the picture, row by row. */', '#define NVENUE %d' % len(N), '#define CROWD0 100', 'static const char *const VNAME[NVENUE] = { %s };' % ', '.join('"%s"' % n for n in N)]; at = 0; data = b''; off = []
        for n, (pal, b, _) in zip(N, R): off.append(len(data)); data += b
        o.append('static const uint16_t VPAL[NVENUE][128] = { %s };' % ', '.join('{ %s }' % ','.join('%d' % q for q in p) for p, _, _ in R)); o.append('static const uint8_t VTOP[NVENUE] = { %s };      /* the first row of the stand */' % ', '.join(str(q[2]) for q in R)); o.append('static const uint32_t VAT[NVENUE] = { %s };' % ', '.join(map(str, off))); o.append('static const uint8_t VDATA[%d] = { %s };' % (len(data), ','.join(map(str, data)))); open(os.path.join(HERE, '..', 'src', 'venues.h'), 'w').write('\n'.join(o) + '\n'); print([len(b) for _, b, _ in R], len(data))
