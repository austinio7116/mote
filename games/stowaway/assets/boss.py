#!/usr/bin/env python3
"""The six great ones, three pictures each (as it moves, as it strikes, laid open): 48 x 40 cells with the feet on the bottom row, all facing right.
Every pixel is one of a handful of colours, lit from the upper left; bodies are turned solids, faces and plates are put on by hand. Writes boss.png; then mote bake."""
import os, math
from PIL import Image
D = os.path.dirname(os.path.abspath(__file__)); exec(next(l for l in open(D + '/live.py') if l.startswith('P = dict')))
RAMP = dict(leaf='nvVuU', steel='kn' 'slw', rust='bdroO', gold='bcoyY', flesh='pPqQY', sea='nngGt', deep='ksGtT', chitin='kpPqQ', bone='bBcCY', ember='droOy', dark='kknss')
W, H = 48, 40
class Cell:
    def __init__(s): s.p = {}
    def dot(s, x, y, c):
        if 0 <= x < W and 0 <= y < H: s.p[int(x), int(y)] = c
    def solid(s, cx, cy, rx, ry, ramp, turn=0, squash=1, tex=None, lo=0, clip=None):      # a turned solid: the light falls from the upper left, a thin glow comes back from below right
        R = RAMP[ramp]; ca, sa = math.cos(turn), math.sin(turn)
        for y in range(H):
            for x in range(W):
                if clip and not clip(x, y): continue
                dx, dy = x + .5 - cx, y + .5 - cy; u = (dx * ca + dy * sa) / rx; v = (-dx * sa + dy * ca) / ry; d = u * u + v * v
                if d > 1: continue
                nz = math.sqrt(1 - d); nx = (u * ca - v * sa); ny = (u * sa + v * ca); l = -.5 * nx - .62 * ny + .6 * nz; k = .5 + l * 2.6
                if tex: k += tex(x, y, u, v)
                if d > .8 and nx + ny > .55: k = max(k, 1.25)
                i = max(lo, min(4, int(k + (.22 if (x + y) & 1 else 0)))); s.p[x, y] = R[i]
    def limb(s, pts, r0, r1, ramp):
        n = 40; L = []
        for i in range(n + 1):
            t = i / n * (len(pts) - 1); k = min(int(t), len(pts) - 2); f = t - k; L.append((pts[k][0] + (pts[k + 1][0] - pts[k][0]) * f, pts[k][1] + (pts[k + 1][1] - pts[k][1]) * f, r0 + (r1 - r0) * i / n))
        R = RAMP[ramp]
        for x in range(W):
            for y in range(H):
                b = min(((math.hypot(x + .5 - a, y + .5 - c) / r, x + .5 - a, y + .5 - c, r) for a, c, r in L), key=lambda q: q[0])
                if b[0] <= 1: l = (-b[1] - b[2] * 1.1) / b[3]; s.p[x, y] = R[max(0, min(4, int(2.4 + l * 1.7)))]
    def put(s, x, y, art, flip=False):
        for j, r in enumerate(art.strip('\n').split('\n')):
            if flip: r = r[::-1]
            for i, c in enumerate(r):
                if c not in '. ': s.dot(x + i, y + j, c)
    def mirror(s, ax=24):
        for (x, y), c in list(s.p.items()):
            if x < ax: s.p[2 * ax - 1 - x, y] = c
C = {}
def horn(f):      # an old beetle the size of a cart: plates, a grown-over back, one great horn
    c = Cell(); b = (f == 1); up = f == 2; oy = 0 if not up else 2
    legs = [(10, 0), (19, 1), (28, 0)]
    for i, (x, q) in enumerate(legs):
        s = 3 if (q ^ b) else -2
        if up: c.limb([(x + 2, 20), (x - 1 + s, 11), (x + 3 + s, 5)], 2, 1.1, 'bone')
        else: c.limb([(x + 2, 29), (x - 2 + s, 34), (x + 1 + s, 39)], 2.2, 1.3, 'bone')
    if up:
        c.solid(21, 28, 19, 11.5, 'leaf', clip=lambda x, y: y > 22); c.solid(21, 25, 16, 7, 'flesh', tex=lambda x, y, u, v: -1.1 if (x % 6) == 0 else 0); c.solid(38, 29, 6, 6, 'chitin'); c.limb([(42, 31), (46, 35), (45, 39)], 2.2, .8, 'bone')
        c.put(35, 26, "k.k.\n.k..\nk.k.\n"); return c
    c.solid(37, 28, 7.5, 7, 'chitin', lo=1)
    c.solid(20, 24, 19, 14, 'leaf', tex=lambda x, y, u, v: (-1.5 if abs(u - .12 - v * .12) < .035 else 0) + (.6 * math.sin(x * .9 + y * .5) * math.sin(y * .8 - x * .3)), clip=lambda x, y: y < 32)
    for x, y in ((9, 21), (16, 15), (28, 19), (13, 27), (24, 26), (32, 25)): c.solid(x + .5, y + .5, 2.6, 2.6, 'gold', lo=1)
    for x, h in ((7, 4), (12, 6), (17, 5), (20, 7), (26, 5), (30, 3)):
        top = 24 - 14 * math.sqrt(max(0, 1 - ((x - 20) / 19) ** 2))
        for j in range(h): c.dot(x + (1 if j > h - 3 and x % 2 else 0), top - j, 'U' if j > h - 3 else 'u')
        if x in (12, 26): c.put(x - 1, int(top) - h, ".Q.\nQYQ\n.Q.")
    c.limb([(39, 27), (44, 24), (46, 17), (44, 12)], 3.1, .9, 'bone'); c.limb([(41, 32), (45, 32), (47, 29)], 1.8, .7, 'bone')
    c.put(35, 26, "nRRn\nRYrR\nnRRn"); return c
def lantern(f):      # a deep-water angler
    c = Cell(); op = f == 1; fl = f == 2; sad = 2 if fl else 0
    c.limb([(9, 21), (3, 13), (1, 9)], 3.4, .8, 'sea'); c.limb([(9, 25), (3, 32), (1, 36)], 3.4, .8, 'sea')
    for i in range(5): c.dot(3 + i, 14 + i, 'T'); c.dot(3 + i, 31 - i, 'T')
    c.limb([(20, 12), (17, 6), (11, 4)], 3, .8, 'sea')
    c.solid(24, 24, 18, 13.5, 'deep', tex=lambda x, y, u, v: (.7 if (x * 2 + y * 3) % 7 == 0 else 0) - (.5 if v > .4 else 0))
    c.limb([(21, 31), (16, 36), (11, 38)], 3, .9, 'sea')
    gap = 8 if op else 4 if fl else 2
    for x in range(27, 44):
        t = (x - 27) / 16; y0 = 25 - gap * t * .75 + 1; y1 = 25 + gap * t + 1
        for y in range(int(y0), int(y1) + 1):
            if math.hypot((x - 24) / 18.5, (y - 24) / 14) < 1: c.dot(x, y, 'd' if y0 + 1.5 < y < y1 - 1 else 'k')
        if x % 3 == 0:
            for j in range(3 if op else 2): c.dot(x, y0 + j, 'w' if j < 2 else 'l'); c.dot(x + 1, y1 - j, 'w' if j < 2 else 'l')
    if fl: c.put(30, 15, "k...k\n.k.k.\n..k..\n.k.k.\nk...k")
    else: c.solid(33, 17, 4, 4, 'gold', lo=2); c.put(33, 15, ".kk\n.kk\n.kk\n.kk")
    c.limb([(26, 11), (30, 4 + sad), (37, 3 + sad), (42, 6 + sad * 2)], 1.2, .8, 'sea'); c.solid(43, 8 + sad * 2, 3, 3, 'gold', lo=2); c.dot(42, 7 + sad * 2, 'W'); return c
def loader(f):      # the hold's own crane, still at work
    c = Cell(); op = f == 2; cl = f == 1
    def box(x0, y0, x1, y1, a, m, d):
        for y in range(y0, y1):
            for x in range(x0, x1): c.dot(x, y, a if y == y0 or x == x0 else d if y == y1 - 1 or x == x1 - 1 else m)
    box(17, 0, 24, 5, 'w', 'l', 's'); box(8, 5, 24, 25, 'w', 'l', 's'); box(10, 7, 24, 10, 'Y', 'y', 'o')
    for x in range(10, 24):
        for y in range(7, 10):
            if (x + y) % 6 < 3: c.dot(x, y, 'n')
    box(12, 12, 24, 22, 'n', 'n', 's')
    for x, y in ((9, 6), (9, 23), (22, 23)): c.dot(x, y, 'k')
    for y in range(11, 24, 3): c.dot(9, y, 's'); c.dot(10, y, 's')
    if op: c.solid(24, 17, 8, 5.2, 'ember', lo=1); c.solid(24, 17, 4, 3, 'gold', lo=3)
    else:
        for x in range(14, 24):
            for y in range(15, 19): c.dot(x, y, 'R' if y == 15 else 'r')
        for x in range(20, 24):
            for y in range(15, 19): c.dot(x, y, 'Y' if cl else 'O')
    box(14, 25, 24, 28, 'l', 's', 'n')
    ax = 3 if cl else 6; c.limb([(8, 12), (ax, 17), (ax, 25)], 2.8, 2.4, 'steel'); c.solid(ax + 1, 17, 3, 3, 'gold', lo=1); c.limb([(ax, 26), (ax - 1 if cl else ax + 1, 32), (ax + (3 if cl else 5), 38)], 2.6, 1.2, 'steel'); c.limb([(ax + 2, 27), (ax + 7, 30), (ax + (5 if cl else 7), 36)], 2, 1, 'steel')
    c.mirror(); c.limb([(24, 28), (24, 31)], 3, 2, 'steel'); return c
def worm(f):      # what lives in the furnace: only the head and neck
    c = Cell(); op = f >= 1; tired = f == 2; dy = 7 if tired else 3
    for i in range(4): c.solid(19 + (0, 1, 2, 1)[i] - (2 if tired else 0) * (i < 2), 17 + i * 7 + dy * (i < 2), 9.5 - i * .1, 6.5, 'rust', tex=lambda x, y, u, v: (1.6 if abs(v + .1) < .12 and abs(u) < .85 else 0))
    c.solid(24, 13 + dy, 14, 11, 'rust', tex=lambda x, y, u, v: .7 * math.sin(x * 1.1) * math.sin(y * .9 + x * .4)); 
    for x, h in ((14, 5), (18, 5), (23, 5), (28, 5)):
        for j in range(h): c.dot(x - j // 3, 3 + int((x - 24) ** 2 / 26) - j + dy, 'Y' if j > h - 3 else 'O' if j > h - 5 else 'o')
    g = 9 if f == 1 else 5 if tired else 2
    for x in range(24, 40):
        t = (x - 24) / 14; y0, y1 = 15 + dy - g * .5 * t, 15 + dy + g * t * .8
        for y in range(int(y0), int(y1) + 1):
            if math.hypot((x - 24) / 14.6, (y - 13 - dy) / 11.6) < 1: c.dot(x, y, 'Y' if op and y0 + 2 < y < y1 - 1.5 else 'O' if op and y0 + 1 < y < y1 else 'k')
        if x % 3 == 1: c.dot(x, y0, 'w'); c.dot(x, y0 + 1, 'w'); c.dot(x + 1, y1, 'w')
    if tired: c.put(26, 8 + dy, "k..k\n.kk.\n.kk.\nk..k")
    else: c.put(26, 7 + dy, "kkkk.\nkYYYk\nkYkkk\n.kkk.")
    return c
def queen(f):      # she fills the end of the ship; the great eye opens only after she has struck
    c = Cell(); eye = f == 2; hit = f == 1
    c.limb([(12, 30), (5, 27), (2, 35), (3, 39)], 2.6, 1, 'chitin'); c.limb([(13, 33), (9, 32), (7, 39)], 2.4, 1, 'chitin'); c.limb([(13, 20), (4, 13 if not hit else 8), (3, 4 if not hit else 1)], 2.6, .8, 'chitin'); c.limb([(17, 12), (12, 5), (14, 0)], 1.8, .7, 'chitin')
    c.solid(24, 29, 16, 11, 'chitin', tex=lambda x, y, u, v: (-1.3 if (y - 29) % 5 == 0 else 0) + (.5 if (x * 3 + y) % 5 == 0 else 0)); c.solid(24, 17, 12.5, 11.5, 'chitin', tex=lambda x, y, u, v: .8 * math.sin(math.hypot(x - 24, y - 17) * 1.7))
    for x, y, r in ((13, 27, 2.6), (17, 34, 2.4), (11, 33, 1.9)): c.solid(x, y, r, r, 'leaf', lo=2)
    c.mirror()
    if eye: c.solid(24, 17, 9, 8, 'bone', lo=3); c.solid(24, 17, 5.4, 5.8, 'ember', lo=1); c.limb([(24, 13.5), (24, 20.5)], 1.7, 1.5, 'dark'); c.put(20, 12, "WW.\nW..")
    else:
        for x in range(15, 33): y = 17 + int(2.2 * math.sin((x - 15) / 17 * math.pi)); c.dot(x, y, 'k'); c.dot(x, y + 1, 'Q' if x % 3 else 'k'); c.dot(x, y - 1, 'P')
    for s in (0, 1): c.put(17 if not s else 28, 25, "wl\nwl\n.w" if hit else "wl\n.w", bool(s))
    for x in range(20, 28): c.dot(x, 26, 'k'); (hit or eye) and c.dot(x, 27, 'd')
    return c
# the Swallower: a thing like an eel, as long as a deck, that lives in the ring of light. Colours of its kind: the black of the hole, violet, and the gold it swims in
P.update({'1': '0a0818', '2': '1e1238', '3': '382060', '4': '6440a0', '5': 'a47ce0', '6': 'e0c8ff'}); RAMP.update(hide='12345', belly='23456', maw='1drOy', glowr='roOyY')
def plates(k, ph=0): return lambda x, y, u, v: (-1.1 if (x + ph + int(3 * abs(v) * 2)) % k == 0 else 0) + (.5 if (x + ph + int(3 * abs(v) * 2)) % k == 1 else 0)
def tooth(c, x, y, n, d):      # a needle, n long, pointing d
    for i in range(n): c.dot(x + (1 if i > n - 2 else 0), y + d * i, 'W' if i < n - 1 else 'l')
    c.dot(x - 1, y, 'l')
def rimlit(c):      # the ring burns below it, and the sky is violet above
    p = dict(c.p); skin = set('12345')
    for (x, y), q in p.items():
        if q not in skin: continue
        if (x, y + 1) not in p: c.p[x, y] = 'O' if (x + y) % 5 else 'y'
        elif (x, y + 2) not in p: c.p[x, y] = 'o' if q in '123' else q
        elif (x, y - 1) not in p: c.p[x, y] = '6' if x % 4 else '5'
    return c
def swallower(f):
    c = Cell(); wide = f == 1; low = f == 2; dy = 4 if low else 0; up = -4 if wide else 0; dn = 5 if wide else 1 if low else 0
    for i, (x, h) in enumerate(((3, 7), (9, 10), (15, 11), (21, 9), (27, 6))):      # the crest: spines with skin between them
        for j in range(h):
            for w in range(6 - j * 5 // h): c.dot(x + w - j // 2, 13 + dy + up // 2 - j + (x < 6) * 2, 'O' if j >= h - 2 else ('5' if w == 0 else '4' if (w + j) % 3 else '3'))
    # the inside of the mouth
    for y in range(12, 38):
        for x in range(12, 44):
            t = (x - 12) / 32; hi = 19 + dy + up * t; lo = 25 + dy + dn * t * 1.1 - 1
            if hi - 1 <= y <= lo + 1: c.dot(x, y, 'Y' if x < 17 and not low else 'y' if x < 21 else 'O' if x < 25 else 'r' if x < 30 else 'd' if x < 36 else '2')
    c.solid(18, 28 + dy + dn * .6, 17, 5.6, 'belly', turn=.10 + dn * .035, tex=plates(6))      # lower jaw
    c.solid(33, 28.5 + dy + dn * 1.1, 11, 3.8, 'belly', turn=.02 + dn * .03)
    c.solid(9, 21 + dy, 11, 11.5, 'hide', tex=plates(6, 2))      # the neck
    c.solid(22, 15.5 + dy + up * .5, 17, 8.2, 'hide', turn=up * .02, tex=plates(7)); c.solid(36, 17 + dy + up, 10.5, 5, 'hide', turn=.12 + up * .03, lo=1)      # upper jaw and snout
    for x in range(17, 45, 4): t = (x - 12) / 32; tooth(c, x, int(20.5 + dy + up * t), 4 if x % 8 == 1 or wide else 3, 1); tooth(c, x + 2, int(25.5 + dy + dn * t * 1.1), 3 if x % 8 else 4, -1)
    c.put(41, 15 + dy + up, "1.\n.1")
    for k, (x, y) in enumerate(((25, 10), (31, 11), (36, 13))):      # three eyes a side
        y += dy + up * (.4 + .2 * k); y = int(y)
        if low: c.put(x - 1, y, "1.1\n.1.\n1.1")
        else: c.put(x - 1, y - 1, (".yy.\nyY1y\n.yy." if k == 0 else ".y.\ny1y\n.y.") if not wide else (".WW.\nWR1W\n.WW." if k == 0 else ".W.\nWrW\n.W."))
    for x, y in ((5, 20), (10, 21), (15, 20)): c.put(x, y + dy, "t" if (x // 5) % 2 else "T")      # lights along the side
    if low:
        for x, y in ((6, 31), (10, 32), (14, 32)): c.solid(x, y, 2.6, 2, 'glowr', lo=1)      # the soft throat, where the light of what it ate shines through
    for x0, l in ((30, 8), (24, 7)): c.limb([(x0, 31 + dy + dn), (x0 - 2, min(38, 34 + dy + dn)), (x0 - 6, min(39, 36 + dy + dn))], 1.1, .5, 'ember')      # barbels
    return rimlit(c)
def coil(f):      # what follows the head: a thick length, a thinner one, the tail
    c = Cell()
    if f < 2:
        rx, ry = ((15.5, 11.5), (13, 8))[f]
        for x in range(-9, 10, 6):
            n = (9, 7)[f] - abs(x) // 4
            for j in range(n):
                for w in range(5 - j * 4 // n): c.dot(24 + x + w - 2 - j // 2, 20 - int(ry * .86) - j, 'O' if j >= n - 2 else '5' if w == 0 else '4' if (w + j) % 3 else '3')
        c.solid(24, 20, rx, ry, 'hide', tex=plates(6)); c.solid(24, 20 + ry * .55, rx * .82, ry * .42, 'belly', tex=plates(6))
        for x in (-8, 0, 8): c.put(24 + x, 19, "T" if x else "tT")
    else:
        c.limb([(44, 20), (30, 20), (17, 20)], 6, 1.6, 'hide')
        for s in (-1, 1):
            for i in range(17):
                e = i * 4 // 5 + 2; m = 0 if i < 11 else (i - 10) * 2
                for w in range(m, e + 1): c.dot(20 - i, 20 + s * w, 'O' if w >= e or i > 15 else '5' if w == e - 1 else '4' if (w * 2 + i) % 5 else '3')
        c.put(36, 19, "tT")
    return rimlit(c)
FN = [swallower, coil]; im = Image.new('RGBA', (96, 120), (0, 0, 0, 0)); px = im.load()
for i, fn in enumerate(FN):
    for f in range(3):
        for (x, y), ch in fn(f).p.items(): v = P[ch]; px[i * 48 + x, f * 40 + y] = tuple(int(v[k:k + 2], 16) for k in (0, 2, 4)) + (255,)
im.save(D + '/boss.png')
