"""The footballers: a jointed body, posed in code, seen from above at an angle, lit, and turned into pixel art. Writes assets/men.png (rows: 8 directions, columns: frames) in key colours.
The game puts in the kits. men.png can be touched up by hand; pack_men.py turns it into src/men_pack.h.   figures.py [SHEET.png]"""
import numpy as np, math, os, sys
from multiprocessing import Pool
from PIL import Image
W, H, FX, FY, SS = 24, 24, 12, 19, 5; PXM = float(os.environ.get('PXM', 10)); ELEV = math.radians(40)      # cell; where the feet are; pixels a metre; how far from above
PART = 'hair skin shirt shirt2 trim shorts socks boots glove ball eye'.split(); KEY = dict(hair=(90, 50, 20), skin=(240, 180, 130), shirt=(230, 30, 30), shirt2=(250, 250, 250), trim=(255, 200, 0), shorts=(30, 30, 230), socks=(30, 200, 30), boots=(120, 0, 160), glove=(255, 120, 0), ball=(0, 230, 230), eye=(60, 60, 60))
def key(p, s): c = KEY[p]; return tuple(int(v * (.45, .72, 1)[s]) for v in c)      # three steps of light
TH, SHN, UA, FA = .47, .46, .30, .28
def rot(a, v): return np.array([v[0], v[1] * math.cos(a) + v[2] * math.sin(a), -v[1] * math.sin(a) + v[2] * math.cos(a)])      # tip forward by a, about the side axis (y is ahead, z up)
def body(lean=0, twist=0, legs=((0, 0, 0), (0, 0, 0)), arms=((0, .4, .15), (0, .4, .15)), lift=0, hipz=None, roll=0, side=0, nod=0, pitch=0, bank=0):
    """legs: thigh forward, knee bend, outwards; arms: upper arm forward, elbow bend, outwards. Left, right. pitch, bank: the whole body tipped (dives, falls)."""
    J = {}; hip = np.zeros(3); ct, st = math.cos(twist), math.sin(twist); up = rot(lean, np.array([roll, 0, 1.])); up /= np.linalg.norm(up); J['hip'] = hip; J['chest'] = hip + up * .40; J['neck'] = hip + up * .56; J['head'] = hip + up * .74 + rot(lean + nod, np.array([0, .05, .02])); lat = np.array([ct, st, 0.])
    for k, s in ((0, -1), (1, 1)):
        a, b, o = legs[k]; h = hip + np.array([s * .11, 0, -.02]); d = lambda t: np.array([s * math.sin(o) , math.cos(o) * math.sin(t), -math.cos(o) * math.cos(t)]); kn = h + d(a) * TH; an = kn + d(a - b) * SHN; q = a - b; toe = an + np.array([s * .04, math.cos(q) * .20, math.sin(q) * .20 - .02]); J['h%d' % k], J['k%d' % k], J['a%d' % k], J['t%d' % k] = h, kn, an, toe
        a, b, o = arms[k]; sh = J['chest'] + lat * s * .23 + up * .06; a += lean * .5; d = lambda t: np.array([s * math.sin(o), math.cos(o) * math.sin(t), -math.cos(o) * math.cos(t)]); el = sh + d(a) * UA; ha = el + d(a + b) * FA; J['s%d' % k], J['e%d' % k], J['w%d' % k] = sh, el, ha
    if pitch or bank:
        cp, sp, cb, sb = math.cos(pitch), math.sin(pitch), math.cos(bank), math.sin(bank)
        for n, v in J.items(): y, z = v[1] * cp + v[2] * sp, -v[1] * sp + v[2] * cp; x, z = v[0] * cb + z * sb, -v[0] * sb + z * cb; J[n] = np.array([x, y, z])
    low = min(v[2] for v in J.values()) - .07; dz = (hipz if hipz is not None else -low) + lift
    for n in J: J[n] = J[n] + np.array([side, 0, dz])
    return J
def run(p, A, K, lean, arm, fly):
    s, c = math.sin(p), math.cos(p); leg = lambda s, c: (.10 + A * s, .22 + K * max(0, c) ** 1.15 + .25 * max(0, -s) * (1 - max(0, c)), .03)
    return body(lean=lean, twist=.22 * s, legs=(leg(s, c), leg(-s, -c)), arms=((-arm * s - .28, 1.45 + .35 * max(0, -s), .16), (arm * s - .28, 1.45 + .35 * max(0, s), .16)), lift=fly * abs(s) ** 1.5)
FR = []      # name, joints, ball in the hands
def add(n, j, ball=None): FR.append((n, j, ball))
add('stand', body(.04, legs=((.06, .10, .07), (-.04, .08, .07)))); add('stand', body(.07, legs=((.10, .20, .08), (-.02, .16, .08)), arms=((.1, .5, .2), (.1, .5, .2))))
for i in range(8): add('run', run(i * math.pi / 4, .62, 1.15, .16, .62, .05))
for i in range(8): add('sprint', run(i * math.pi / 4, .95, 1.65, .34, 1.0, .11))
add('kick', body(.10, .45, legs=((.28, .30, .05), (-.75, 1.55, .10)), arms=((.7, .5, .75), (-.7, .6, .5)))); add('kick', body(.02, .05, legs=((.02, .22, .04), (.18, .55, .05)), arms=((.2, .5, .9), (-.3, .6, .6)))); add('kick', body(-.16, -.35, legs=((-.16, .10, .04), (1.10, .16, 0)), arms=((-.5, .4, .95), (.5, .5, .5)), lift=.03)); add('kick', body(-.06, -.30, legs=((-.10, .10, .04), (.85, .75, 0)), arms=((-.4, .5, .8), (.4, .6, .4))))
add('pass', body(.08, .2, legs=((.14, .28, .05), (-.40, .75, .15)), arms=((.4, .5, .6), (-.4, .6, .4)))); add('pass', body(.02, -.15, legs=((-.05, .15, .05), (.55, .20, .12)), arms=((-.3, .5, .7), (.4, .5, .4))))
add('slide', body(-.70, legs=((1.45, .15, .12), (1.10, 1.45, .25)), arms=((-.9, .3, .5), (-.3, .6, .9)), hipz=.17)); add('slide', body(-.95, legs=((1.52, .05, .10), (1.25, 1.75, .30)), arms=((-1.1, .1, .6), (.1, .5, 1.1)), hipz=.14))
add('down', body(.2, legs=((.5, 1.0, .1), (.2, .8, .1)), arms=((.8, .5, .6), (1.0, .5, .5)), pitch=1.15)); add('down', body(.15, legs=((.45, .9, .1), (.05, .35, .1)), arms=((1.9, .6, .4), (1.4, .7, .5)), pitch=1.52)); add('down', body(.75, legs=((1.35, 1.75, .1), (.1, 1.55, .12)), arms=((.5, .3, .3), (.9, .5, .2))))
add('jump', body(.18, legs=((.35, .95, .08), (.1, .85, .08)), arms=((-.8, .6, .5), (-.8, .6, .5)))); add('jump', body(-.18, legs=((-.25, .85, .10), (-.05, 1.15, .10)), arms=((.7, .8, .9), (.6, .8, .9)), nod=-.4)); add('jump', body(.32, legs=((.25, .45, .10), (.05, .75, .10)), arms=((-.4, .7, .8), (-.5, .7, .8)), nod=.6))
add('throw', body(-.18, legs=((.22, .1, .04), (-.2, .25, .04)), arms=((3.0, 1.0, -.18), (3.0, 1.0, -.18))), 'hands'); add('throw', body(.22, legs=((.2, .2, .04), (-.35, .35, .04)), arms=((2.2, .2, -.12), (2.2, .2, -.12))))
add('hold', body(.02, legs=((.05, .1, .08), (-.05, .1, .08)), arms=((.5, 1.55, -.10), (.5, 1.55, -.10))), 'hands')
add('ready', body(.34, legs=((.55, .95, .26), (.55, .95, .26)), arms=((.6, .7, .75), (.6, .7, .75))))
add('dive', body(.1, legs=((.3, .7, .1), (.7, 1.3, .1)), arms=((2.4, .2, .1), (2.4, .2, .1)), pitch=.85, lift=.10)); add('dive', body(0, legs=((-.10, .35, .08), (.25, .95, .08)), arms=((2.95, .05, -.02), (2.95, .05, -.02)), pitch=1.35, lift=.42)); add('dive', body(0, legs=((.05, .3, .1), (.3, .9, .1)), arms=((2.9, .1, -.02), (2.9, .1, -.02)), pitch=1.55, lift=.02)); add('dive', body(.35, legs=((.9, 1.3, .1), (.7, 1.2, .1)), arms=((1.9, .8, -.1), (1.9, .8, -.1)), pitch=1.50))
add('cheer', body(-.05, legs=((.1, .15, .10), (-.1, .15, .10)), arms=((2.7, .25, .35), (2.7, .25, .35)))); add('cheer', body(-.12, legs=((-.1, .95, .10), (.15, 1.1, .10)), arms=((2.9, .1, .45), (2.9, .1, .45)), lift=.30)); add('cheer', body(.05, .3, legs=((.6, 1.1, .05), (-.1, .15, .05)), arms=((2.6, .8, .1), (-.3, 1.3, .3)), lift=.05))
for i in (0, 2, 4, 6): J = run(i * math.pi / 4, .75, 1.3, .30, 0, .06); add('wings', J); [J.__setitem__(n, v) for k, s in ((0, -1), (1, 1)) for n, v in (('e%d' % k, J['s%d' % k] + np.array([s * .28, -.02, .03 + s * .04])), ('w%d' % k, J['s%d' % k] + np.array([s * .55, -.06, .05 + s * .09])))]
add('sad', body(.22, legs=((.03, .08, .08), (-.03, .08, .08)), arms=((-.55, .95, .50), (-.55, .95, .50)), nod=.9))
BIG = None
add('poke', body(.12, .25, legs=((-.35, .55, .10), (.75, .75, .05)), arms=((.5, .5, .8), (-.5, .5, .7)))); add('poke', body(-.22, -.25, legs=((-.45, .85, .12), (1.18, .12, .04)), arms=((-.4, .4, 1.0), (.7, .4, .9))))
add('guard', body(.26, .10, legs=((.50, .80, .34), (.18, .75, .30)), arms=((.3, .5, 1.0), (.3, .5, 1.0)))); add('guard', body(.26, -.10, legs=((.18, .75, .30), (.50, .80, .34)), arms=((.35, .5, .9), (.25, .5, 1.1))))
add('over', body(.20, -.20, legs=((.62, .50, .42), (.02, .30, .06)), arms=((-.3, .6, .8), (.6, .7, .7)), roll=-.10)); add('over', body(.20, .30, legs=((.25, .35, .75), (.10, .40, .02)), arms=((.5, .6, .7), (-.4, .6, .9)), roll=.14))
add('sole', body(-.06, .0, legs=((-.05, .30, .05), (.80, .95, .06)), arms=((.1, .5, .95), (-.1, .5, .95))))
add('chop', body(.22, .45, legs=((.30, .55, .12), (-.55, 1.35, -.22)), arms=((-.5, .7, .7), (.7, .7, .6))))
add('snake', body(.12, -.30, legs=((-.12, .40, .06), (.42, .30, .62)), arms=((.6, .6, .7), (-.4, .5, 1.0)), roll=.12)); add('snake', body(.22, .35, legs=((-.30, .60, .10), (.55, .45, -.25)), arms=((-.5, .7, .8), (.7, .6, .8)), roll=-.16))
add('flick', body(.38, .0, legs=((.10, .25, .05), (-.30, 1.55, .05)), arms=((-.5, .4, .7), (-.5, .4, .7)))); add('flick', body(.10, .0, legs=((.35, .80, .08), (-.25, .85, .08)), arms=((.7, .5, .9), (.7, .5, .9)), lift=.16))
add('dip', body(.18, .35, legs=((.20, .60, .10), (.15, .70, .45)), arms=((.4, .6, .9), (-.3, .6, .7)), roll=.24))
add('volley', body(-.05, .75, legs=((.05, .25, .05), (-.65, 1.50, .55)), arms=((.9, .5, .8), (-.8, .5, 1.0)), roll=.22)); add('volley', body(-.18, -.45, legs=((-.10, .20, .02), (1.30, .10, .55)), arms=((-.7, .4, 1.2), (.7, .5, 1.2)), roll=-.42, lift=.10))
add('bike', body(-.45, 0, legs=((.95, 1.35, .10), (.10, .55, .10)), arms=((.9, .5, .8), (.9, .5, .8)), lift=.10)); add('bike', body(-.10, 0, legs=((.35, 1.25, .10), (1.45, .08, .05)), arms=((-.9, .4, .9), (-.9, .4, .9)), pitch=-1.75, lift=.62)); add('bike', body(.10, 0, legs=((1.05, .95, .15), (.75, .60, .10)), arms=((-1.1, .4, .7), (-1.1, .4, .7)), pitch=-1.45, lift=.12))
add('stoop', body(.10, 0, legs=((-.25, .55, .08), (-.05, .95, .08)), arms=((-.7, .5, .6), (-.7, .5, .6)), pitch=1.15, lift=.42, nod=-.5)); add('stoop', body(0, 0, legs=((-.10, .40, .10), (.05, .60, .10)), arms=((1.7, .7, .5), (1.7, .7, .5)), pitch=1.50, lift=.03))
add('leap', body(-.05, 0, legs=((-.20, .45, .10), (.40, 1.15, .10)), arms=((2.95, .05, -.02), (2.95, .05, -.02)), pitch=.80, lift=.45)); add('reach', body(-.10, 0, legs=((-.05, .55, .08), (.15, 1.00, .10)), arms=((3.02, .05, .02), (3.02, .05, .02)), lift=.22))
SMALL = len(FR)      # what follows is only drawn large, for posters and pages
add('fold', body(-.04, legs=((.08, .10, .20), (.02, .08, .20)), arms=((.62, 1.75, -.42), (.62, 1.75, -.42)))); add('hips', body(-.02, legs=((.05, .08, .18), (.05, .08, .18)), arms=((-.35, 1.0, .62), (-.35, 1.0, .62)))); add('point', body(.06, .25, legs=((.35, .35, .12), (-.20, .25, .12)), arms=((1.45, .05, .05), (-.3, .9, .5)))); add('head', body(-.12, legs=((-.15, .95, .10), (.10, 1.05, .10)), arms=((.6, .9, .9), (.5, .9, .9)), lift=.30, nod=-.2)); add('despair', body(.30, legs=((.10, .25, .10), (.02, .20, .10)), arms=((2.5, 2.1, .30), (2.5, 2.1, .30)), nod=.7))
_n = [f[0] for f in FR]; at = lambda name, k=0: _n.index(name) + k
PAGE = [(n, 1) for n in range(2, 10)] + [(n, 2) for n in (0, 1, 40, 41)] + [(at('sad'), 2), (at('despair'), 2), (at('fold'), 2), (at('hips'), 2), (at('point'), 1), (at('hold'), 2)]
BUST = [(at('fold'), 2), (at('stand'), 2)]
POST = [(n, 1) for n in range(2, 10)] + [(n, 6) for n in range(2, 10)] + [(at('stand'), 2), (at('stand', 1), 2), (at('cheer'), 2), (at('cheer', 1), 2), (at('kick', 2), 1), (at('ready'), 2), (at('volley', 1), 1), (at('head'), 1), (at('fold'), 2), (at('hips'), 2), (at('point'), 1), (at('run', 1), 2), (at('run', 5), 2), (at('hold'), 2)]
LIE = [(at('slide'), 0), (at('bike', 1), 0), (at('dive', 1), 0), (at('down', 1), 0), (at('over'), 0), (at('sprint', 1), 0)]
BIGS = [(n, d, 1) for n, d in PAGE] + [(n, d, 2) for n, d in BUST] + [(n, d, 3) for n, d in POST] + [(n, d, 4) for n, d in LIE]      # the order of the enum in src/front.inc
def draw(a):
    global W, H, FX, FY, PXM, SS
    n, d = a[:2]
    if len(a) > 2: W, H, FX, FY, PXM, SS = {1: (60, 60, 30, 53, 25.5, 4), 2: (60, 60, 30, 79, 41, 3), 3: (60, 60, 30, 53, 21, 4), 4: (60, 60, 30, 48, 17, 4)}[a[2]]      # the large ones for the menu pages; 2: from the chest up; 3: as tall as a poster; 4: lying across one
    el_ = math.radians(14) if len(a) > 2 and a[2] == 2 else ELEV      # faces are seen from the front
    name, J, bl = FR[n]; f = d * math.pi / 4      # 0: to the right, then clockwise as on the screen (2: towards us)
    fx, fy = math.cos(f), -math.sin(f); sp = []      # y is away from us here
    def T(p): x, y, z = p; return np.array([x * -fy * -1 + y * fx if False else y * fx + x * fy, y * fy - x * fx, z])
    def cap(p, q, r0, r1, part, k=12, fn=None):
        p, q = np.asarray(p, float), np.asarray(q, float)
        for i in range(k + 1): t = i / k; sp.append((T(p + (q - p) * t), r0 + (r1 - r0) * t, part if not fn else fn(t)))
    mid = lambda a, b, t: J[a] + (J[b] - J[a]) * t; keeper = 0
    lat = (J['s1'] - J['s0']); lat = lat / np.linalg.norm(lat); up = J['chest'] - J['hip']; up = up / np.linalg.norm(up); front = np.cross(up, lat)
    nn = 4 if len(a) > 2 else 1
    for s in [i / nn for i in range(-nn, nn + 1)]: cap(J['hip'] + lat * s * .085 + up * .04, J['chest'] + lat * s * .15 + up * .05, .125, .125 if s and nn == 1 else .135 - .01 * abs(s), 'shirt2' if abs(s) < .2 else 'shirt', 9 * nn)
    cap(J['chest'] + up * .13, J['neck'] + up * .03, .085, .07, 'trim', 3); h = J['head']; cap(h + front * .05 - up * .01, h + front * .06 + up * .03, .160, .160, 'skin', 2); cap(h - front * .075 + up * .02, h - front * .055 + up * .105, .150, .148, 'hair', 4)
    if len(a) > 2: [cap(h + front * .205 + lat * q * .062 + up * .045, h + front * .205 + lat * q * .062 + up * .02, .024, .024, 'eye', 2) for q in (-1, 1)]
    for k in (0, 1):
        s = 'h%d k%d a%d t%d s%d e%d w%d' % ((k,) * 7); hh, kn, an, to, sh, el, wr = s.split(); cap(J[hh], mid(hh, kn, .62), .125, .118, 'shorts', 7); cap(mid(hh, kn, .6), J[kn], .090, .078, 'skin', 5); cap(mid(kn, an, .12), J[an], .082, .062, 'socks', 7); cap(J[an], J[to], .070, .062, 'boots', 4); cap(J[sh], mid(sh, el, .85), .092, .078, 'shirt', 5); cap(mid(sh, el, .8), mid(sh, el, .95), .080, .076, 'trim', 2); cap(mid(sh, el, 1), J[wr], .056, .052, 'skin', 6); cap(J[wr], J[wr] + (J[wr] - J[el]) * .12, .066, .064, 'glove', 2)
    if bl: c = (J['w0'] + J['w1']) / 2 + front * .06; cap(c, c + 1e-3, .15, .15, 'ball', 1)
    w, hgt = W * SS, H * SS; X, Y = np.meshgrid((np.arange(w) + .5) / SS - FX, (np.arange(hgt) + .5) / SS - FY); X /= PXM; Y /= PXM; dep = np.full(X.shape, -9.); idm = np.full(X.shape, -1); lum = np.zeros(X.shape); ce, se = math.cos(el_), math.sin(el_); L = np.array([-.42, .72, .62]); L /= np.linalg.norm(L)
    for c, r, part in sp:
        sx, sy, sd = c[0], -(c[2] * ce + c[1] * se), c[2] * se - c[1] * ce; dx, dy = X - sx, Y - sy; q = r * r - dx * dx - dy * dy; m = q > 0
        if not m.any(): continue
        z = np.sqrt(np.where(m, q, 0)); de = sd + z; m &= de > dep; dep[m] = de[m]; idm[m] = PART.index(part); lum[m] = ((dx * L[0] - dy * L[1] + z * L[2]) / r)[m] * .8 + .22 * min(1, max(0, c[2] / 1.5))
    out = Image.new('RGBA', (W, H), (0, 0, 0, 0)); PR = np.array([1.15, 1.25, 1, .95, .9, 1, 1.05, 1.15, 1.1, 1.3, 2.5])
    for y in range(H):
        for x in range(W):
            b = idm[y * SS:(y + 1) * SS, x * SS:(x + 1) * SS]; m = b >= 0
            if m.sum() < SS * SS * .46: continue
            cnt = np.bincount(b[m], minlength=len(PART)) * PR; k = int(cnt.argmax()); u = lum[y * SS:(y + 1) * SS, x * SS:(x + 1) * SS][b == k].mean(); out.putpixel((x, y), key(PART[k], 0 if u < .30 else 1 if u < .66 else 2) + (255,))
    return n, d, out
if __name__ == '__main__':
    here = os.path.dirname(os.path.abspath(__file__)); o = Image.new('RGBA', (W * SMALL, H * 8), (0, 0, 0, 0))
    with Pool(8) as p:
        for n, d, im in p.imap_unordered(draw, [(n, d) for n in range(SMALL) for d in range(8)], 8): o.paste(im, (n * W, d * H))
    o.save(sys.argv[1] if len(sys.argv) > 1 else here + '/../assets/men.png'); L = BIGS; b = Image.new('RGBA', (60 * len(L), 60), (0, 0, 0, 0))
    with Pool(8) as p:
        for i, (n, d, im) in enumerate(p.imap(draw, L)): b.paste(im, (i * 60, 0))
    b.save(here + '/../assets/men_big.png'); L = []; [L.append((f[0], i)) for i, f in enumerate(FR) if not i or FR[i - 1][0] != f[0]]; print(SMALL, 'frames', L)
