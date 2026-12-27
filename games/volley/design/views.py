"""What lies behind each court, above the stands: painted dot by dot on the 176 wide picture. top: the first row the stand covers."""
import math, numpy as np
def hexc(s): return np.array([int(s[i:i + 2], 16) for i in (0, 2, 4)], float)
W = 176
BAY = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16.
def sky(P, top, cols, y0=0):      # bands of colour with a fine mesh between them
    n = len(cols) - 1; c = [hexc(q) for q in cols]; hh = max(1, top - y0)
    for y in range(y0, max(top, 1)):
        for x in range(W): t = (y - y0) / hh * n; i = min(n, int(t + BAY[y & 3, x & 3])); P.a[y, x] = c[i]
def cloud(P, x, y, w, c, c2, seed):
    r = np.random.default_rng(seed)
    for q in range(max(3, w // 4)):
        cx = x + (q + .5) * w / max(3, w // 4) + r.uniform(-1, 1); rr = (1 - abs(cx - x - w / 2) / (w * .62)) * w * .2 + 1
        for j in range(-int(rr) - 1, 2):
            for i in range(-int(rr * 1.5) - 1, int(rr * 1.5) + 2):
                if (i / 1.5) ** 2 + (j * 1.15) ** 2 <= rr * rr and 0 <= y + j < P.lim: P.dot(cx + i, y + j, c if j < -rr * .15 else c2)
def ridge(rng, base, amp, rough, seed):
    x = np.arange(W); r = np.random.default_rng(seed); y = np.zeros(W)
    for o in range(6): f = rough * 2 ** o; ph = r.uniform(0, 6.28); y += np.abs(np.sin(x * f + ph)) * amp / 1.75 ** o
    return base - y
def tree(P, x, y, r, ramp, rng, lim, tall=1.):      # a round crown of leaves lit from the left
    for q in range(int(r * r * 2.2)):
        a, d = rng.uniform(0, 6.283), math.sqrt(rng.random()) * r; i, j = d * math.cos(a), d * math.sin(a) * tall; l = (-i * .5 - j * .8) / r * .5 + .5 + rng.uniform(-.2, .2); c = ramp[min(len(ramp) - 1, max(0, int(l * len(ramp))))]
        for (u, v_) in ((0, 0), (1, 0)): 
            if 0 <= y + j < lim: P.dot(x + i + u, y + j + v_, c)
R = lambda s: [hexc(q) for q in s.split()]
OAK, DARK, PINE, OLIVE = R('1c3c20 2c5428 3c6c30 548840 74a454'), R('142c20 1c3c28 2c5030 3c643c'), R('18382c 204834 2c5c3c 3c7048 508654'), R('3c4c2c 506438 687c48 88985c')
def bar(P, y0, y1, c, x0=0, x1=W): P.box(x0, y0, x1, y1, c)
def london(P, v, top, rng, yb):
    P.lim = top; sky(P, top, ['7cb0dc', '94c0e4', 'b0d2ea', 'd0e4ee'])
    for x, y, w, s in ((10, 14, 34, 1), (74, 9, 26, 2), (120, 20, 44, 3), (52, 30, 22, 4)): cloud(P, x, y, w, hexc('ffffff'), hexc('d4e2ee'), s)
    for x in range(-4, W + 6, 7): tree(P, x + rng.uniform(-2, 2), top - 17 + rng.uniform(-3, 2), rng.uniform(6, 9), OAK, rng, top)
    # the ivy covered house with its white windows and the clock
    g, d = hexc('2c5c3c'), hexc('1c4430'); bar(P, top - 20, top - 5, g, 52, 125)
    for y in range(top - 20, top - 5):
        for x in range(52, 125):
            if rng.random() < .3: P.dot(x, y, hexc('3c7448') if rng.random() < .6 else d)
    bar(P, top - 22, top - 20, hexc('e8ecdc'), 50, 127); bar(P, top - 29, top - 22, hexc('dcE4d0'.lower()), 80, 97); bar(P, top - 31, top - 29, d, 78, 99); bar(P, top - 27, top - 23, hexc('24382c'), 86, 91); P.dot(88, top - 26, hexc('f4f0d0')); P.dot(88, top - 25, hexc('f4f0d0')); P.dot(89, top - 25, hexc('f4f0d0'))
    for x in list(range(56, 78, 7)) + list(range(101, 122, 7)):
        for y in (top - 18, top - 11): bar(P, y, y + 5, hexc('f0f0e4'), x, x + 5); bar(P, y + 1, y + 4, hexc('54748c'), x + 1, x + 4); P.dot(x + 1, y + 1, hexc('a4c4d4'))
    bar(P, top - 5, top, hexc('173c2a')); bar(P, top - 5, top - 4, hexc('3c7454'))
def paris(P, v, top, rng, yb):
    P.lim = top; sky(P, top, ['8cbce0', 'a8cce8', 'c8dcec', 'e4e8e4'])
    for x, y, w, s in ((22, 12, 40, 5), (106, 8, 30, 6), (140, 18, 34, 7)): cloud(P, x, y, w, hexc('ffffff'), hexc('dce4ec'), s)
    h = hexc('a8b4c4'); x0 = 126      # the tower, far away
    for y in range(6, top): w = .4 + max(0, (y - 6)) ** 1.75 / max(1, (top - 6)) ** 1.75 * 7; P.box(x0 - w, y, x0 + w + 1, y + 1, h if (y // 2 + 0) % 2 or w < 1.5 else hexc('bcc6d2'))
    bar(P, top - 9, top - 8, hexc('98a4b6'), x0 - 5, x0 + 6)
    for x in range(-4, W + 6, 6): tree(P, x + rng.uniform(-2, 2), top - 6 + rng.uniform(-2, 2), rng.uniform(4, 6), OAK, rng, top)
    st = hexc('d4ccb8'); bar(P, top - 5, top, st); bar(P, top - 5, top - 4, hexc('f0ead8')); [bar(P, top - 3, top - 1, hexc('8c8470'), x, x + 5) for x in range(2, W, 9)]
def newyork(P, v, top, rng, yb):
    P.lim = top; sky(P, top, ['4c78b8', '7898c8', 'b4a8c0', 'e8b498', 'f4c890']); y0 = top
    for lay, c, lo, hi, wn in ((0, '8c88a8', 10, 26, 'b8a8b0'), (1, '5c6488', 5, 18, 'f0d090')):
        x = -2
        while x < W:
            w = int(rng.integers(5, 12)); h = int(rng.integers(lo, hi)); bar(P, max(0, y0 - h), y0, hexc(c), x, x + w); bar(P, max(0, y0 - h), y0, hexc(c) * 1.12, x, x + 1)
            for yy in range(max(0, y0 - h) + 2, y0 - 1, 3):
                for xx in range(x + 2, x + w - 1, 2):
                    if rng.random() < .42: P.dot(xx, yy, hexc(wn))
            if h > hi - 5: bar(P, max(0, y0 - h - 4), y0 - h, hexc(c), x + w // 2, x + w // 2 + 1)
            x += w + int(rng.integers(0, 3))
    lamps(P, top, 'e8f0ff')
def lamps(P, top, c):      # the rows of floodlights on the rim
    bar(P, top - 3, top, hexc('24344c')); bar(P, top - 3, top - 2, hexc('5c7ca4'))
    for x in range(8, W, 32): bar(P, top - 7, top - 3, hexc('34445c'), x, x + 14); [bar(P, top - 6, top - 4, hexc(c), x + 1 + i * 3, x + 3 + i * 3) for i in range(4)]
def melbourne(P, v, top, rng, yb):
    P.lim = top; sky(P, top, ['2c8cd8', '4ca4e4', '78c0ec', 'a8dcf4'])
    for x, y, w, s in ((8, 22, 26, 8), (112, 14, 40, 9)): cloud(P, x, y, w, hexc('ffffff'), hexc('d0ecf8'), s)
    for x, w, h in ((14, 8, 14), (24, 6, 22), (31, 9, 17), (43, 6, 12), (128, 7, 18), (137, 9, 25), (148, 7, 15), (157, 8, 20)): bar(P, top - h, top, hexc('88b4d4'), x, x + w); bar(P, top - h, top, hexc('a0c8e0'), x, x + 2); [P.dot(x + i, y, hexc('b8dcec')) for y in range(top - h + 2, top, 3) for i in range(3, w - 1, 2)]
    for x in range(W):      # the white roof, drawn back
        t = (x - 88) / 88; y = top - 7 - 5 * (1 - t * t); P.box(x, y, x + 1, top, hexc('e8f0f4')); P.dot(x, y, hexc('ffffff')); P.dot(x, y + 1, hexc('c0d4e0'))
        if x % 11 < 1: P.box(x, y + 1, x + 1, top, hexc('b0c4d4'))
    bar(P, top - 2, top, hexc('2c64a0'))
def monaco(P, v, top, rng, yb):
    hz = top - 26; P.lim = top; sky(P, hz, ['5c9cd8', '80b8e4', 'a8d0ec', 'd4e8f0'])
    for x, y, w, s in ((90, 16, 44, 10), (20, 24, 26, 11)): cloud(P, x, y, w, hexc('ffffff'), hexc('dcecf4'), s)
    for y in range(hz, top):
        for x in range(W): t = (y - hz) / 26; c = hexc('3c84b8') * (1 - t) + hexc('2470a8') * t; P.a[y, x] = c * (1.2 if (x * 5 + y * 11 + (y * y) % 7) % 13 < 2 and y > hz + 1 else 1)
    r = ridge(rng, hz + 6, 30, .017, 4)      # the head of rock with the town
    for x in range(0, 86):
        yy = int(r[x] + max(0, x - 40) ** 1.45 * .28)
        for y in range(max(0, yy), hz + 5):
            l = rng.random(); P.dot(x, y, hexc('9c9c8c') if l < .25 else hexc('7c8c74') if l < .6 else hexc('6c8064'))
    for q in range(46): x = rng.integers(0, 56); y = rng.integers(hz - 11, hz + 3); w = rng.integers(3, 6); h = rng.integers(3, 6); c = hexc(['f0dcb8', 'f0c8a0', 'f4ecd8', 'e8b490'][rng.integers(4)]); P.box(x, y - h, x + w, y, c); P.box(x + w - 1, y - h, x + w, y, c * .84); P.box(x, y - h, x + w, y - h + 1, hexc('c86c48')); P.dot(x + 1, y - 2, hexc('64788c'))
    for x, y, s in ((96, hz + 6, 1), (128, hz + 4, .8), (152, hz + 10, 1.5), (110, hz + 13, 1.3)):      # boats
        h = int(9 * s); P.box(x - 4 * s, y, x + 4 * s, y + 2, hexc('fafafa')); P.box(x - 4 * s, y + 2, x + 4 * s, y + 3, hexc('184c78')); [P.box(x + 1, y - h + j, x + 1 + (j * .5 * s), y - h + j + 1, hexc('ffffff')) for j in range(h)]; [P.box(x - j * .32 * s, y - h + j, x, y - h + j + 1, hexc('dce8ee')) for j in range(1, h)]
    for x in list(range(0, 34, 5)) + list(range(140, W + 5, 5)): tree(P, x, top - 3 + rng.uniform(-1, 1), rng.uniform(4, 5.5), PINE, rng, top)
    for x in range(0, W, 3): P.box(x, top - 3, x + 1, top, hexc('f4f0e4'))
    bar(P, top - 4, top - 3, hexc('ffffff'))
def pinetree(P, x, y, h, rng, lim):      # a stone pine: a bare trunk under a flat crown
    for j in range(h): P.dot(x + math.sin(j * .3) * .7, y - j, hexc('6c4c38')); P.dot(x + 1 + math.sin(j * .3) * .7, y - j, hexc('4c3428'))
    w = h * .55
    for q in range(int(w * 26)):
        i, j = rng.uniform(-1, 1), rng.uniform(-1, 1)
        if i * i + j * j < 1: l = -j * .5 + .5 - i * .15 + rng.uniform(-.2, .2); P.dot(x + i * w, y - h + j * w * .36, PINE[min(4, max(0, int(l * 5)))])
def statue(P, x, y, s, rng):      # a marble athlete on his block
    m, d, l = hexc('ece8dc'), hexc('b8b4a8'), hexc('ffffff'); P.box(x - 3, y - 3, x + 4, y, hexc('d4ccbc')); P.box(x - 3, y - 3, x + 4, y - 2, l); arm = [(3, -12), (-3, -12), (3, -9)][s % 3]
    P.box(x - 1, y - 8, x, y - 3, m); P.box(x + 1, y - 8, x + 2, y - 3, d); P.box(x - 1, y - 13, x + 2, y - 8, m); P.box(x + 1, y - 13, x + 2, y - 8, d); P.box(x, y - 16, x + 2, y - 13, m); P.dot(x, y - 16, l)
    for t in range(5): P.dot(x + arm[0] * t / 4 + (1 if arm[0] > 0 else 0), y - 12 + (arm[1] + 9) * t / 4 - t * .4 * (s % 2), m)
    P.dot(x - 2, y - 11, m); P.dot(x - 2, y - 10, m)
def rome(P, v, top, rng, yb):
    P.lim = top; sky(P, top, ['5ca0dc', '84bce4', 'b4d4e4', 'f0dcc0'])
    for x, y, w, s in ((40, 12, 30, 12), (124, 18, 36, 13)): cloud(P, x, y, w, hexc('fffaf0'), hexc('e8dcd4'), s)
    for x in range(-4, W + 6, 6): tree(P, x + rng.uniform(-2, 2), top - 7 + rng.uniform(-2, 2), rng.uniform(5, 7), OLIVE, rng, top)
    for x, h in ((12, 34), (38, 42), (70, 36), (104, 44), (136, 37), (164, 41)): pinetree(P, x, top - 6, h, rng, top)
    bar(P, top - 4, top, hexc('dcd4c4')); bar(P, top - 4, top - 3, hexc('f8f4ea'))
    for i, x in enumerate((24, 54, 86, 119, 151)): statue(P, x, top - 4, i, rng)
def palm(P, x, y, h, rng, lean):
    for j in range(h): P.dot(x + lean * (j / h) ** 2 * 5, y - j, hexc('8c6c4c')); P.dot(x + 1 + lean * (j / h) ** 2 * 5, y - j, hexc('64482f' if j % 3 else '7c5c3c'))
    cx, cy = x + lean * 5, y - h
    for a in np.linspace(-.5, math.pi + .5, 11):
        L = rng.uniform(7, 9.5)
        for t in np.linspace(0, 1, 13): px, py = cx + math.cos(a) * L * t, cy - math.sin(a) * L * .55 * t + 5.5 * t * t; P.dot(px, py, hexc('4c8c48' if math.sin(a) > .3 and t < .7 else '34703c')); P.dot(px, py + 1, hexc('285c34'))
def desert(P, v, top, rng, yb):
    P.lim = top; sky(P, top, ['4c94d4', '78b4e0', 'b0d0e0', 'f4dcb8', 'f8c890'])
    for (c, cl, base, amp, f, s) in (('a08cac', 'bca4b8', top - 9, 30, .021, 3), ('b47c74', 'd89c84', top - 3, 17, .034, 8)):
        r = ridge(rng, base, amp, f, s)
        for x in range(W):
            for y in range(max(0, int(r[x])), top): lit = r[min(W - 1, x + 2)] < r[max(0, x - 1)]; k = ((x * 3 + y * 2) // 7 + int(4 * math.sin(x * .4 + y * .3))) % 4 == 0; P.dot(x, y, hexc(cl if (lit != k) else c))
    for x, h, l in ((8, 38, .5), (24, 29, -.4), (47, 33, .3), (126, 31, -.4), (146, 40, .5), (166, 30, -.3)): palm(P, x, top - 2, h, rng, l)
    for x in range(0, W, 5): tree(P, x, top - 1, 3.4, OLIVE, rng, top)
def alps(P, v, top, rng, yb):
    P.lim = top; sky(P, top, ['3c88d0', '64a8e0', '98c8ec', 'c8e4f0'])
    for x, y, w, s in ((4, 30, 34, 21), (118, 26, 40, 22)): cloud(P, x, y, w, hexc('ffffff'), hexc('dcecf6'), s)
    peaks = [(-6, 40, .95), (34, 22, 1.1), (70, 44, .9), (104, 12, 1.05), (150, 30, 1.)]; y_ = lambda x: min(p[1] + abs(x - p[0]) * p[2] + 2.4 * math.sin(x * .9 + p[0]) for p in peaks)
    for x in range(W):
        y0 = y_(x); near = min(peaks, key=lambda p: p[1] + abs(x - p[0]) * p[2]); 
        for y in range(max(0, int(y0)), top):
            lit = x + 3 * math.sin(y * .5) < near[0] + (y - near[1]) * .25; snow = y < near[1] + 30 + 6 * math.sin(x * .7) + 4 * math.sin(x * 1.9 + y * .4); c = ('ffffff' if lit else 'b4cce4') if snow else ('9ca4b0' if lit else '707c90'); P.dot(x, y, hexc(c))
    m = top - 24
    for x in range(W):      # meadows and dark woods
        y0 = m + 7 * math.sin(x * .035 + 1) + 2 * math.sin(x * .13)
        for y in range(int(y0), top): P.dot(x, y, hexc('74b04c') if (y - y0) > 2 else hexc('94cc64'))
    for q in range(70):
        x = rng.integers(0, W); y = int(m + 7 * math.sin(x * .035 + 1) + rng.uniform(1, 16)); h = 5 + int((y - m) * .28)
        if abs(x - 36) < 10 or abs(x - 126) < 12: continue
        for j in range(h): w = j * .36; P.box(x - w, y - h + j, x + 1, y - h + j + 1, hexc('387048')); P.box(x + 1, y - h + j, x + 1 + w, y - h + j + 1, hexc('204c34'))
    for x, y, s in ((36, top - 6, 1), (126, top - 5, 1.2), (84, top - 9, .8)):      # wooden houses with flowers at the windows
        w, h = int(15 * s), int(8 * s); P.box(x - w // 2, y - h, x + w // 2, y, hexc('9c6840')); P.box(x + w // 2 - 3, y - h, x + w // 2, y, hexc('74492c')); P.box(x - w // 2, y - 3, x + w // 2, y, hexc('f0e8d8'))
        for j in range(int(5 * s)): P.box(x - w // 2 - 2 + j * 1.6, y - h - j, x + w // 2 + 2 - j * 1.6, y - h - j + 1, hexc('6c4434' if j < 4 * s - 1 else '8c5c44'))
        for i in range(-w // 2 + 2, w // 2 - 2, 4): P.box(x + i, y - h + 2, x + i + 2, y - h + 4, hexc('f8e8a0')); P.box(x + i, y - h + 4, x + i + 2, y - h + 5, hexc('e04848'))
def arena(P, v, top, rng, yb):
    P.lim = top; bar(P, 0, max(top, 1), hexc('0a0c18'))
    for y in range(0, top):
        for x in range(W):
            if (x * 7 + y * 13) % 29 == 0 and y > 8: P.dot(x, y, hexc('1c2038'))
    for x in range(6, W, 28): bar(P, 2, 4, hexc('343a58'), x, x + 20); [bar(P, 4, 6, hexc('f0f8ff'), x + 2 + i * 5, x + 5 + i * 5) for i in range(4)]; [bar(P, 6, 7, hexc('6c88b8'), x + 2 + i * 5, x + 5 + i * 5) for i in range(4)]
    bar(P, 10, 11, hexc('2c3454')); bar(P, 14, max(15, top - 1), hexc('10142a')); y = max(12, top - 6); bar(P, y, y + 4, hexc('1c50b0')); [bar(P, y + 1, y + 3, hexc('58d0f4'), x, x + 9) for x in range(3, W, 14)]
def park(P, v, top, rng, yb):
    yb = int(round(yb)); P.lim = yb; sky(P, yb - 20, ['6cb0e0', '8cc4ea', 'b0d8f0', 'd8ecf4'])
    for x, y, w, s in ((14, 26, 38, 31), (92, 18, 30, 32), (130, 38, 40, 33)): cloud(P, x, y, w, hexc('ffffff'), hexc('d8e8f2'), s)
    bar(P, yb - 22, yb, hexc('4c8840'))
    for x in range(-4, W + 6, 9): tree(P, x + rng.uniform(-3, 3), yb - 30 + rng.uniform(-6, 4), rng.uniform(9, 14), OAK, rng, yb)
    bar(P, yb - 30, yb - 8, hexc('e8dcc0'), 96, 140); bar(P, yb - 30, yb - 8, hexc('c8b898'), 134, 140)      # the club house
    for j in range(9): bar(P, yb - 30 - j, yb - 29 - j, hexc('b05c40' if j % 3 else '8c4430'), 92 + j * 2, 144 - j * 2)
    for x in (100, 109, 124): bar(P, yb - 25, yb - 18, hexc('fafaf0'), x, x + 6); bar(P, yb - 24, yb - 19, hexc('5c88a8'), x + 1, x + 5)
    bar(P, yb - 22, yb - 8, hexc('4c6c58'), 116, 122)
    for x in range(-2, W + 4, 5): tree(P, x, yb - 9 + rng.uniform(-1, 1), 5.5, DARK, rng, yb)
    for y in range(yb - 17, yb):      # the fence
        for x in range(W):
            if (x + y) % 4 == 0 or (x - y) % 4 == 0: P.dot(x, y, hexc('a8b8ac'), .45)
    for x in range(10, W, 26): bar(P, yb - 18, yb + 1, hexc('54645c'), x, x + 1)
    bar(P, yb - 18, yb - 17, hexc('8c9c94'))
VIEW = dict(london=london, paris=paris, newyork=newyork, melbourne=melbourne, monaco=monaco, rome=rome, desert=desert, alps=alps, arena=arena, park=park)
