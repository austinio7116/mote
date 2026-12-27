#!/usr/bin/env python3
"""Ironstride: the mech chassis and the weapons they carry, as low-poly parts (one OBJ per part) and src/chassis_meta.h
with each one's joints and mounts. Run, then `mote bake games/ironstride`.

Axes: x right, y up, z forward. Every part is modelled about its joint:
  pelvis (hip centre) / thigh (hip joint, hangs down) / shin (knee) / foot (ankle)
  torso (waist, on top of the pelvis; it twists) / arm_l, arm_r (shoulder; they pitch)
A weapon is modelled about its mount, pointing along z; the game hangs it wherever its hardpoint is, so a mech shows what it carries.
Materials: 'hull' the paint and 'hul2' a darker coat of it, 'acc' the side's marking (the game colours these three), 'trim' bare armour,
'metal' joints, 'steel' pistons and barrels, 'glass' the canopy, 'glow' vents, 'lens' a weapon's light. Anything built inside
`with o.fine():` is small detail that is only drawn close to; it goes to a file of its own."""
import os, math, contextlib
HERE = os.path.dirname(os.path.abspath(__file__))
B5 = lambda b: math.ceil(b * 255 / 31)
MT = {'hull': (255, 0, 31), 'hul2': (255, 0, 27), 'acc': (255, 0, 23), 'lens': (255, 0, 19), 'trim': (74, 80, 11), 'metal': (46, 48, 7), 'steel': (124, 130, 17), 'glass': (255, 190, 9), 'glow': (255, 90, 5)}
ORDER = ['hull', 'hul2', 'trim', 'metal', 'steel', 'glass', 'glow', 'acc', 'lens']
FACES = {}; FINE = set()

class Obj:
    def __init__(s): s.v = []; s.ix = {}; s.f = []; s.det = False
    @contextlib.contextmanager
    def fine(s): s.det = True; yield; s.det = False
    def vert(s, p):
        k = tuple(round(c, 3) for c in p)
        if k not in s.ix: s.v.append(k); s.ix[k] = len(s.v)
        return s.ix[k]
    def face(s, m, pts, inside):
        ids = []
        for p in pts:
            i = s.vert(p)
            if i not in ids: ids.append(i)
        if len(ids) < 3 or m is None: return
        p = [s.v[i - 1] for i in ids]; n = [0, 0, 0]
        for i in range(len(p)):
            a, b = p[i], p[(i + 1) % len(p)]
            n[0] += (a[1] - b[1]) * (a[2] + b[2]); n[1] += (a[2] - b[2]) * (a[0] + b[0]); n[2] += (a[0] - b[0]) * (a[1] + b[1])
        if sum(c * c for c in n) < 1e-7: return
        c = [sum(q[k] for q in p) / len(p) for k in range(3)]
        if sum(n[k] * (c[k] - inside[k]) for k in range(3)) < 0: ids = ids[::-1]
        for i in range(1, len(ids) - 1): s.f.append((m + ('_d' if s.det else ''), (ids[0], ids[i], ids[i + 1])))
    def loft(s, m, axis, secs):
        """a solid through a row of sections along an axis: (t, a0, a1, b0, b1, c). a, b: x, y along 'z'; x, z along 'y'; z, y along 'x'.
        c: how much each corner is cut off (or a pair: the corners at b0, at b1). m: a material, or a dict of 'lo' 'hi' (the b0 and b1
        sides) 'l' 'r' 'cut' 'end0' 'end1' '*'; a list gives one to each stretch"""
        def ring(q):
            t, a0, a1, b0, b1, c = q; c0, c1 = c if isinstance(c, tuple) else (c, c)
            P = [(a0 + c0, b0), (a1 - c0, b0), (a1, b0 + c0), (a1, b1 - c1), (a1 - c1, b1), (a0 + c1, b1), (a0, b1 - c1), (a0, b0 + c0)]
            return [(a, b, t) if axis == 'z' else (a, t, b) if axis == 'y' else (t, b, a) for a, b in P]
        R = [ring(q) for q in secs]; K = ['lo', 'cut', 'r', 'cut', 'hi', 'cut', 'l', 'cut']
        mid = lambda r: [sum(p[k] for p in r) / 8 for k in range(3)]
        def mat(i, k):
            d = m[i] if isinstance(m, list) else m
            return d if not isinstance(d, dict) else d.get(k, d.get('*'))
        for i in range(len(R) - 1):
            a, b = R[i], R[i + 1]; c = [(u + w) / 2 for u, w in zip(mid(a), mid(b))]
            for e in range(8): s.face(mat(i, K[e]), [a[e], a[(e + 1) % 8], b[(e + 1) % 8], b[e]], c)
        c = [sum(mid(r)[k] for r in R) / len(R) for k in range(3)]
        s.face(mat(0, 'end0'), R[0], c); s.face(mat(len(R) - 2, 'end1'), R[-1], c)
    def box(s, m, x0, x1, y0, y1, z0, z1, c=0): s.loft(m, 'z', [(z0, x0, x1, y0, y1, c), (z1, x0, x1, y0, y1, c)])
    def rod(s, m, axis, a, b, r, t0, t1, r1=None):
        r1 = r if r1 is None else r1; s.loft(m, axis, [(t0, a - r, a + r, b - r, b + r, r * .59), (t1, a - r1, a + r1, b - r1, b + r1, r1 * .59)])
    def bar(s, m, axis, a, b, r, t0, t1): s.loft(m, axis, [(t0, a - r, a + r, b - r, b + r, 0), (t1, a - r, a + r, b - r, b + r, 0)])
    def write(s, name):
        """the part as name.obj, and its fine detail, if it has any, as name_d.obj"""
        FACES[name] = (sum(not m.endswith('_d') for m, _ in s.f), len(s.f))
        for tag, fs in (('', [(m, q) for m, q in s.f if not m.endswith('_d')]), ('_d', [(m[:-2], q) for m, q in s.f if m.endswith('_d')])):
            if not fs: continue
            fn = name + tag
            if len({m for m, _ in fs}) < 2: fs.append(('metal' if fs[0][0] != 'metal' else 'trim', fs[0][1]))      # (a part in one colour would bake as another kind of thing: its first face again, underneath)
            use = sorted({i for _, q in fs for i in q}); new = {i: k + 1 for k, i in enumerate(use)}
            assert len(use) <= 256, (fn, len(use)); FINE.add(fn)
            with open(os.path.join(HERE, fn + '.mtl'), 'w') as f:
                for k in ORDER: r, g, b = MT[k]; f.write('newmtl %s\nKd %.5f %.5f %.5f\n\n' % (k, r / 255, g / 255, B5(b) / 255))
            with open(os.path.join(HERE, fn + '.obj'), 'w') as f:
                f.write('# Ironstride %s\nmtllib %s.mtl\n' % (fn, fn))
                for i in use: f.write('v %.4f %.4f %.4f\n' % s.v[i - 1])
                for m in ORDER:
                    g = [ids for (mm, ids) in fs if mm == m]
                    if g: f.write('usemtl %s\n' % m)
                    for ids in g: f.write('f %d %d %d\n' % tuple(new[k] for k in ids))

# ---------------------------------------------------------------- shared limbs
def legs(n, lt, ls, w, bird, fl, fw, fh):
    k = w; t = Obj()
    if bird:
        t.loft({'*': 'hull', 'lo': 'trim', 'end0': 'metal'}, 'y', [(-lt * .95, -k * .34, k * .34, -k * .4, k * .36, k * .12), (-lt * .4, -k * .62, k * .62, -k * .72, k * .7, k * .24), (lt * .14, -k * .55, k * .55, -k * .62, k * .55, k * .24)])
        t.rod('metal', 'x', 0, 0, k * .46, -k * .8, k * .8)
        with t.fine():
            t.loft('hul2', 'z', [(k * .55, -k * .36, k * .36, -lt * .62, -lt * .06, k * .1), (k * .8, -k * .26, k * .26, -lt * .55, -lt * .14, k * .1)])
            for x in (-1, 1): t.bar('steel', 'y', x * k * .42, -k * .74, k * .1, -lt * .95, -lt * .2)
        t.rod('metal', 'x', 0, -lt, k * .4, -k * .6, k * .6)
        s = Obj()
        s.loft({'*': 'trim', 'hi': 'hull'}, 'y', [(-ls, -k * .26, k * .26, -k * .28, k * .26, k * .08), (-ls * .45, -k * .3, k * .3, -k * .3, k * .3, k * .1), (-ls * .08, -k * .46, k * .46, -k * .46, k * .5, k * .14)])
        with s.fine():
            s.bar('steel', 'y', 0, -k * .5, k * .11, -ls * .85, -ls * .12)
            s.loft('hul2', 'y', [(-ls * .62, -k * .2, k * .2, k * .24, k * .42, 0), (-ls * .15, -k * .32, k * .32, k * .4, k * .66, 0)])
        s.rod('metal', 'x', 0, -ls, k * .32, -k * .42, k * .42)
    else:
        t.loft({'*': 'hull', 'lo': 'trim', 'end0': 'metal'}, 'y', [(-lt * .93, -k * .4, k * .4, -k * .4, k * .42, k * .12), (-lt * .5, -k * .6, k * .6, -k * .58, k * .62, k * .2), (lt * .1, -k * .62, k * .62, -k * .6, k * .6, k * .24)])
        t.rod('metal', 'x', 0, 0, k * .44, -k * .82, k * .82)
        with t.fine():
            t.loft('hul2', 'z', [(k * .5, -k * .4, k * .4, -lt * .74, -lt * .16, k * .1), (k * .76, -k * .3, k * .3, -lt * .68, -lt * .24, k * .1)])
            for x in (-1, 1): t.bar('steel', 'y', x * k * .36, -k * .66, k * .1, -lt * .95, -lt * .25)
        s = Obj()
        s.rod('metal', 'x', 0, 0, k * .42, -k * .56, k * .56)
        s.loft([{'*': 'hull', 'lo': 'trim'}, {'*': 'hull', 'lo': 'trim'}, {'*': 'hull', 'lo': 'trim'}], 'y', [(-ls * .97, -k * .36, k * .36, -k * .36, k * .4, k * .1), (-ls * .6, -k * .54, k * .54, -k * .6, k * .56, k * .18), (-ls * .22, -k * .6, k * .6, -k * .6, k * .66, k * .2), (-ls * .08, -k * .44, k * .44, -k * .4, k * .5, k * .14)])
        s.loft('hul2', 'y', [(-ls * .2, -k * .34, k * .34, k * .5, k * .78, k * .06), (ls * .1, -k * .26, k * .26, k * .4, k * .66, k * .06)])       # the knee cap
        with s.fine():
            s.loft('acc', 'z', [(k * .52, -k * .16, k * .16, -ls * .5, -ls * .3, 0), (k * .7, -k * .16, k * .16, -ls * .5, -ls * .3, 0)])
            for x in (-1, 1): s.loft('trim', 'x', [(x * k * .5, -k * .3, k * .3, -ls * .62, -ls * .26, 0), (x * k * .67, -k * .22, k * .22, -ls * .56, -ls * .32, 0)])
            s.bar('steel', 'y', 0, -k * .7, k * .12, -ls * .9, -ls * .35)
    t.write(n + '_thigh'); s.write(n + '_shin')
    f = Obj(); f.rod('metal', 'x', 0, -fh * .12, fh * .5, -fw * .62, fw * .62)
    if bird:
        f.loft({'*': 'trim', 'hi': 'hull'}, 'z', [(-fl * .3, -fw * .4, fw * .4, -fh, -fh * .3, fw * .1), (0, -fw * .62, fw * .62, -fh, fh * .1, fw * .16), (fl * .32, -fw * .6, fw * .6, -fh, -fh * .25, fw * .14)])
        for x in (-1, 0, 1): f.loft({'*': 'metal', 'hi': 'steel'}, 'z', [(fl * .2, x * fw * .4 - fw * .2, x * fw * .4 + fw * .2, -fh, -fh * .3, 0), (fl * .62, x * fw * .95 - fw * .19, x * fw * .95 + fw * .19, -fh, -fh * .35, 0), (fl * .95, x * fw * 1.1 - fw * .08, x * fw * 1.1 + fw * .08, -fh, -fh * .8, 0)])
        f.loft('metal', 'z', [(-fl * .78, -fw * .1, fw * .1, -fh, -fh * .75, 0), (-fl * .25, -fw * .22, fw * .22, -fh, -fh * .35, 0)])
    else:
        f.loft({'*': 'trim', 'hi': 'hull'}, 'z', [(-fl * .42, -fw * .66, fw * .66, -fh, -fh * .3, (0, fw * .16)), (-fl * .08, -fw * .85, fw * .85, -fh, fh * .12, (0, fw * .24)), (fl * .26, -fw * .95, fw * .95, -fh, -fh * .2, (0, fw * .24)), (fl * .56, -fw * .85, fw * .85, -fh, -fh * .55, (0, fw * .2))])
        for x in (-1, 1): f.loft({'*': 'metal', 'hi': 'steel'}, 'z', [(fl * .45, x * fw * .48 - fw * .36, x * fw * .48 + fw * .36, -fh, -fh * .4, 0), (fl * .8, x * fw * .48 - fw * .28, x * fw * .48 + fw * .28, -fh, -fh * .72, 0)])
        with f.fine(): f.loft('hul2', 'z', [(-fl * .02, -fw * .42, fw * .42, -fh * .2, fh * .3, 0), (fl * .3, -fw * .4, fw * .4, -fh * .5, -fh * .02, 0)])
    f.write(n + '_foot')

def pelvis(n, w, h, d):
    o = Obj()
    o.loft({'*': 'trim', 'hi': 'hull'}, 'y', [(-h * .75, -w * .34, w * .34, -d * .5, d * .6, w * .1), (-h * .1, -w * .78, w * .78, -d * .95, d, w * .2), (h * .5, -w * .85, w * .85, -d * .9, d * .9, w * .24)])
    o.rod('metal', 'x', 0, 0, h * .36, -w * 1.28, w * 1.28)
    o.rod('metal', 'y', 0, 0, min(w, d) * .62, h * .5, h * .5 + .3)
    with o.fine():
        o.loft('hul2', 'z', [(d * .88, -w * .36, w * .36, -h * .55, h * .35, w * .1), (d * 1.12, -w * .26, w * .26, -h * .45, h * .22, w * .1)])
        for x in (-1, 1): o.box('hul2', x * w * 1.0 - w * .16, x * w * 1.0 + w * .16, -h * .1, h * .62, -d * .55, d * .55, w * .06)
    o.write(n + '_pelvis')

def arm(n, w, up, fore, z0, z1, pad=1.0):
    """a shoulder pad, an upper arm, an elbow and a forearm that holds the guns. up: how far down the elbow is; fore: the forearm's half height"""
    for sx, tag in ((-1, 'l'), (1, 'r')):
        a = Obj(); q = lambda c0, c1: (min(sx * c0, sx * c1), max(sx * c0, sx * c1))
        a.rod('metal', 'x', 0, 0, w * .5, -w * .95, w * .9)
        x0, x1 = q(-w * .7, w * 1.0)
        a.loft({'*': 'hull', 'lo': 'trim'}, 'z', [(-w * 1.35 * pad, x0 + w * .2, x1 - w * .2, -w * .1, w * .85, (0, w * .3)), (-w * .3, x0, x1, -w * .4, w * 1.25, (0, w * .42)), (w * .6, x0, x1, -w * .4, w * 1.2, (0, w * .42)), (w * 1.4 * pad, x0 + w * .2, x1 - w * .2, w * .05, w * .75, (0, w * .3))])
        a.loft('trim', 'y', [(-up, -w * .4, w * .4, -w * .45, w * .4, w * .12), (-w * .2, -w * .5, w * .5, -w * .5, w * .5, w * .16)])
        a.rod('metal', 'x', -w * .1, -up, w * .52, -w * .66, w * .66)
        h = fore; y = -up - h * .25
        a.loft([{'*': 'hull', 'lo': 'trim', 'end0': 'trim'}, {'*': 'hull', 'lo': 'trim'}, {'*': 'metal'}], 'z', [(z0, -w * .5, w * .5, y - h * .7, y + h * .6, w * .18), (z0 * .2 + z1 * .3, -w * .82, w * .82, y - h, y + h, w * .28), (z1 - w * .35, -w * .72, w * .72, y - h * .9, y + h * .85, w * .28), (z1, -w * .6, w * .6, y - h * .76, y + h * .7, w * .22)])
        with a.fine():
            u0, u1 = q(w * .98, w * 1.14); a.loft('acc', 'x', [(u0 if sx > 0 else u1, -w * .5, w * .5, w * .05, w * .7, 0), (u1 if sx > 0 else u0, -w * .36, w * .36, w * .14, w * .6, 0)])
            u0, u1 = q(w * .78, w * .98); a.loft('hul2', 'x', [(u0 if sx > 0 else u1, z0 * .5, z1 * .62, y - h * .55, y + h * .55, w * .1), (u1 if sx > 0 else u0, z0 * .3, z1 * .5, y - h * .4, y + h * .4, w * .1)])
            a.box('trim', -w * .36, w * .36, y + h * .9, y + h * 1.18, z0 * .4, z1 * .45)
            a.bar('steel', 'y', 0, -w * .6, w * .11, -up * .9, -w * .25)
        a.write(n + '_arm_' + tag)
    return (0, -up - fore * .25, z1)

def vents(o, x0, x1, y0, y1, z, back=True, m='glow'):
    """a dark well with glowing bars, on the back"""
    s = -1 if back else 1
    o.box('metal', x0, x1, y0, y1, min(z, z + s * .1), max(z, z + s * .1))
    n = max(2, round((y1 - y0) / .32))
    for i in range(n):
        a = y0 + (y1 - y0) * (i + .22) / n; b = a + (y1 - y0) * .5 / n; o.box(m, x0 + .1, x1 - .1, a, b, min(z + s * .1, z + s * .17), max(z + s * .1, z + s * .17))
def stack(o, x, y0, y1, z, r):
    o.rod('trim', 'y', x, z, r, y0, y1, r * .8); o.rod('metal', 'y', x, z, r * .55, y1 - .02, y1 + .04)
def aerial(o, x, z, y0, y1):
    with o.fine(): o.bar('steel', 'y', x, z, .045, y0, y1)

CH = []
def add(**k): CH.append(k)

# ---------------------------------------------------------------- KESTREL: 25 t scout, bird legs, a pod with a pointed nose
def kestrel():
    n = 'kestrel'; legs(n, 1.9, 2.3, .55, True, 1.7, .42, .35); pelvis(n, .75, .6, .6); o = Obj()
    o.loft([{'*': 'hull', 'lo': 'trim'}] * 3, 'z', [(-1.55, -.55, .55, .55, 1.45, .2), (-.9, -.98, .98, .3, 1.75, (.35, .5)), (.35, -1.0, 1.0, .25, 1.8, (.35, .55)), (1.0, -.78, .78, .4, 1.6, (.25, .4))])
    o.loft([{'*': 'glass', 'lo': 'trim'}, {'*': 'glass', 'lo': 'trim'}], 'z', [(1.0, -.66, .66, .8, 1.52, (0, .34)), (1.7, -.48, .48, .74, 1.26, (0, .28)), (2.35, -.14, .14, .7, .84, (0, .05))])
    o.loft({'*': 'hull', 'lo': 'trim'}, 'z', [(.95, -.78, .78, .4, .82, (.2, 0)), (1.7, -.56, .56, .42, .76, (.14, 0)), (2.5, -.16, .16, .5, .7, 0)])
    o.box('trim', -.42, .42, 1.75, 2.0, -1.1, -.1, .12); vents(o, -.42, .42, .7, 1.3, -1.52); o.rod('metal', 'x', 0, .95, .26, -1.45, 1.45)
    with o.fine():
        for x in (-1, 1): o.loft('hul2', 'x', [(x * .95, -.7, .3, .75, 1.25, .1), (x * 1.09, -.55, .15, .85, 1.18, .08)]); o.bar('steel', 'z', x * .78, .34, .06, .4, 1.5)
        o.box('acc', -.12, .12, 1.72, 1.86, .1, .9)
    aerial(o, -.35, -1.0, 2.0, 3.1); aerial(o, .35, -.8, 2.0, 2.6); o.write(n + '_torso')
    m = arm(n, .4, .3, .36, -.75, 1.15, .85)
    add(name=n, tons=25, bird=1, hipx=.95, lt=1.9, ls=2.3, footh=.35, waist=.55, sh=(1.75, .95, 0), eye=(0, 1.15, 1.6), arm=m, side=(.72, 2.12, .1), ct=(0, .22, 1.2), head=(.3, 1.9, .4), ws=.62, radius=2.2, stride=.62, knee=.75)

# ---------------------------------------------------------------- JACKAL: 35 t, a lean runner with a long snout
def jackal():
    n = 'jackal'; legs(n, 2.2, 2.3, .6, False, 1.7, .5, .4); pelvis(n, .85, .65, .6); o = Obj()
    o.loft([{'*': 'trim', 'hi': 'hull'}, {'*': 'hull', 'lo': 'trim'}, {'*': 'hull', 'lo': 'trim'}], 'y', [(.25, -.6, .6, -.6, .62, .16), (.95, -.86, .86, -.85, .86, .24), (1.7, -1.2, 1.2, -.9, .95, .3), (2.05, -.95, .95, -.7, .66, .28)])
    o.loft([{'*': 'hull', 'lo': 'trim', 'hi': 'glass', 'cut': 'glass'}, {'*': 'hull', 'lo': 'trim', 'hi': 'glass', 'cut': 'glass'}, {'*': 'hull', 'lo': 'trim'}], 'z', [(.6, -.52, .52, 1.4, 2.3, (0, .24)), (1.3, -.46, .46, 1.36, 2.14, (0, .24)), (2.0, -.34, .34, 1.38, 1.8, (0, .16)), (2.5, -.16, .16, 1.44, 1.62, 0)])
    o.loft('trim', 'y', [(1.95, -.2, .2, -.85, .1, 0), (2.95, -.07, .07, -.95, -.45, 0)]); vents(o, -.5, .5, 1.05, 1.65, -.86); o.rod('metal', 'x', 0, 1.5, .3, -1.6, 1.6)
    with o.fine():
        o.loft('hul2', 'z', [(.8, -.5, .5, .62, 1.24, .12), (1.0, -.36, .36, .74, 1.16, .1)])
        for x in (-1, 1): o.box('acc', x * .8 - .16, x * .8 + .16, 1.98, 2.12, -.5, .3); o.box('metal', x * .86 - .2, x * .86 + .2, 1.2, 1.5, .85, 1.02)
        o.box('acc', -.22, .22, 2.5, 2.68, -.84, -.42)
    aerial(o, .5, -.6, 2.0, 3.0); o.write(n + '_torso')
    m = arm(n, .42, 1.25, .36, -.5, 1.2, .85)
    add(name=n, tons=35, bird=0, hipx=.85, lt=2.2, ls=2.3, footh=.4, waist=.55, sh=(1.9, 1.5, 0), eye=(0, 1.9, 1.6), arm=m, side=(.78, 2.35, .05), ct=(0, .95, .85), head=(.3, 2.3, .8), ws=.66, radius=2.3, stride=.58, knee=.7)

# ---------------------------------------------------------------- LANCER: 45 t, humanoid, an all-rounder
def lancer():
    n = 'lancer'; legs(n, 2.3, 2.5, .72, False, 1.9, .6, .45); pelvis(n, 1.05, .8, .75); o = Obj()
    o.loft([{'*': 'trim', 'hi': 'hull'}, {'*': 'hull', 'lo': 'trim'}, {'*': 'hull', 'lo': 'trim'}], 'y', [(.25, -.8, .8, -.7, .74, .2), (.95, -1.05, 1.05, -.92, .95, .26), (2.0, -1.5, 1.5, -1.0, 1.16, .36), (2.55, -1.2, 1.2, -.85, .72, .34)])
    o.loft([{'*': 'hull', 'hi': 'glass'}, {'*': 'hull', 'hi': 'glass'}], 'y', [(2.5, -.42, .42, -.4, .78, .14), (2.88, -.52, .52, -.45, .82, .16), (3.3, -.34, .34, -.35, .42, .14)])
    o.loft({'*': 'hul2'}, 'z', [(.85, -.8, .8, 1.15, 2.2, .18), (1.3, -.55, .55, 1.4, 2.06, .18)])
    o.box('trim', -.95, .95, .95, 2.5, -1.5, -.9, .22); vents(o, -.62, .62, 1.15, 1.85, -1.5); o.rod('metal', 'x', 0, 2.0, .34, -2.0, 2.0)
    for x in (-1, 1): stack(o, x * .72, 2.4, 3.05, -1.2, .17)
    with o.fine():
        for x in (-1, 1): o.box('metal', x * 1.02 - .2, x * 1.02 + .2, 1.5, 1.85, .9, 1.2); o.box('acc', x * 1.0 - .22, x * 1.0 + .22, 2.46, 2.6, -.5, .4); o.box('trim', x * .52 - .07, x * .52 + .07, 2.6, 3.1, -.1, .5)
        o.box('acc', -.12, .12, 3.22, 3.4, -.3, .35); o.loft('hul2', 'z', [(.7, -.5, .5, .4, .95, .1), (.98, -.36, .36, .5, .9, .1)])
    aerial(o, .85, -1.0, 2.5, 3.9); o.write(n + '_torso')
    m = arm(n, .52, 1.55, .44, -.6, 1.5)
    add(name=n, tons=45, bird=0, hipx=1.0, lt=2.3, ls=2.5, footh=.45, waist=.65, sh=(2.3, 2.0, 0), eye=(0, 2.85, .6), arm=m, side=(1.12, 2.95, -.1), ct=(0, .75, .95), head=(.65, 3.05, .1), ws=.8, radius=2.6, stride=.5, knee=.6)

# ---------------------------------------------------------------- VAGRANT: 55 t, bird legs, its arms are weapon mounts
def vagrant():
    n = 'vagrant'; legs(n, 2.4, 2.9, .82, True, 2.3, .65, .5); pelvis(n, 1.1, .85, .85); o = Obj()
    o.loft([{'*': 'hull', 'lo': 'trim'}] * 3, 'z', [(-1.8, -.75, .75, .5, 1.75, .28), (-1.1, -1.25, 1.25, .28, 2.15, (.4, .6)), (.6, -1.3, 1.3, .25, 2.25, (.4, .65)), (1.4, -1.0, 1.0, .4, 1.95, (.3, .5))])
    o.loft([{'*': 'glass', 'lo': 'hull'}, {'*': 'glass', 'lo': 'hull'}], 'z', [(1.4, -.84, .84, 1.0, 1.9, (0, .42)), (1.95, -.66, .66, .98, 1.62, (0, .34)), (2.4, -.36, .36, .96, 1.18, (0, .1))])
    o.loft({'*': 'hull', 'lo': 'trim'}, 'z', [(1.35, -1.0, 1.0, .4, 1.02, (.26, 0)), (2.0, -.8, .8, .42, 1.0, (.2, 0)), (2.5, -.42, .42, .55, .97, (.1, 0))])
    o.box('trim', -.65, .65, 2.18, 2.55, -1.3, .1, .18); vents(o, -.6, .6, .75, 1.5, -1.78); o.rod('metal', 'x', 0, 1.35, .4, -2.05, 2.05)
    for x in (-1, 1): stack(o, x * .95, 1.7, 2.6, -1.35, .18)
    with o.fine():
        for x in (-1, 1): o.loft('hul2', 'x', [(x * 1.26, -.9, .35, .8, 1.6, .16), (x * 1.42, -.7, .15, .92, 1.5, .14)]); o.box('acc', x * .62 - .12, x * .62 + .12, 2.2, 2.34, .25, .95); o.box('trim', x * .26 - .04, x * .26 + .04, 1.2, 1.88, 1.44, 1.62)
    aerial(o, .3, -.9, 2.5, 3.8); o.write(n + '_torso')
    for sx, tag in ((-1, 'l'), (1, 'r')):
        a = Obj(); a.rod('metal', 'x', 0, 0, .46, -.75, .6)
        a.loft({'*': 'hull', 'lo': 'trim', 'end1': 'metal'}, 'z', [(-1.15, -.46, .46, -.46, .5, .16), (-.4, -.66, .66, -.72, .78, .24), (.55, -.62, .62, -.66, .72, .24)])
        with a.fine(): a.loft('acc', 'x', [(sx * .62, -.45, .25, -.3, .36, 0), (sx * .78, -.32, .12, -.2, .26, 0)]); a.box('hul2', -.3, .3, .72, .9, -.6, .3)
        a.write(n + '_arm_' + tag)
    add(name=n, tons=55, bird=1, hipx=1.25, lt=2.4, ls=2.9, footh=.5, waist=.7, sh=(2.5, 1.35, 0), eye=(0, 1.55, 1.9), arm=(0, 0, .75), side=(.95, 2.7, .1), ct=(.5, .42, 1.7), head=(.5, 2.4, .6), ws=.92, radius=3.0, stride=.55, knee=.7)

# ---------------------------------------------------------------- WARDEN: 65 t, broad, square shoulders
def warden():
    n = 'warden'; legs(n, 2.6, 2.8, .95, False, 2.4, .8, .55); pelvis(n, 1.4, 1.0, .95); o = Obj()
    o.loft([{'*': 'trim', 'hi': 'hull'}, {'*': 'hull', 'lo': 'trim'}, {'*': 'hull', 'lo': 'trim'}], 'y', [(.25, -1.15, 1.15, -.95, .95, .26), (.95, -1.5, 1.5, -1.2, 1.25, .34), (2.15, -2.1, 2.1, -1.3, 1.35, .46), (2.75, -1.95, 1.95, -1.1, .95, .4)])
    o.loft([{'*': 'hull', 'hi': 'glass', 'cut': 'glass', 'lo': 'trim'}, {'*': 'hull', 'hi': 'glass', 'cut': 'glass', 'lo': 'trim', 'end1': 'hull'}], 'z', [(.9, -.82, .82, 1.75, 3.0, (.2, .3)), (1.65, -.72, .72, 1.72, 2.8, (.2, .3)), (2.15, -.5, .5, 1.85, 2.2, (.12, .1))])
    o.loft({'*': 'hul2'}, 'z', [(1.1, -1.1, 1.1, .55, 1.6, .22), (1.55, -.8, .8, .8, 1.5, .2)]); o.box('trim', -1.3, 1.3, .9, 2.6, -1.75, -1.1, .28); vents(o, -.9, .9, 1.1, 1.95, -1.75); o.rod('metal', 'x', 0, 2.0, .42, -2.7, 2.7)
    for x in (-1, 1): stack(o, x * .95, 2.4, 3.3, -1.45, .2)
    with o.fine():
        for x in (-1, 1): o.box('trim', x * 1.5 - .28, x * 1.5 + .28, 1.2, 1.85, 1.15, 1.42); o.box('metal', x * 1.5 - .2, x * 1.5 + .2, 1.32, 1.72, 1.42, 1.48); o.box('acc', x * 1.45 - .3, x * 1.45 + .3, 2.68, 2.82, -.1, .7); o.box('hull', x * .3 - .05, x * .3 + .05, 2.3, 3.02, 1.0, 1.7)
        o.box('steel', -.7, .7, .62, .74, 1.2, 1.36)
    aerial(o, -.4, -1.4, 2.6, 4.4); o.write(n + '_torso')
    m = arm(n, .66, 1.75, .56, -.9, 1.8)
    add(name=n, tons=65, bird=0, hipx=1.35, lt=2.6, ls=2.8, footh=.55, waist=.75, sh=(3.05, 2.0, 0), eye=(0, 2.35, 1.5), arm=m, side=(1.5, 3.4, .1), ct=(0, 1.12, 1.45), head=(.55, 3.15, .8), ws=1.0, radius=3.3, stride=.44, knee=.5)

# ---------------------------------------------------------------- RAVAGER: 75 t, low and wide, built round its guns
def ravager():
    n = 'ravager'; legs(n, 2.5, 2.7, 1.05, False, 2.7, .9, .6); pelvis(n, 1.6, 1.0, 1.0); o = Obj()
    o.loft([{'*': 'hull', 'lo': 'trim'}] * 3, 'z', [(-1.55, -1.3, 1.3, .5, 1.95, .35), (-.8, -2.25, 2.25, .3, 2.3, (.5, .6)), (.7, -2.25, 2.25, .25, 2.25, (.5, .6)), (1.75, -1.35, 1.35, .45, 1.55, (.3, .35))])
    o.loft([{'*': 'hull', 'hi': 'glass'}, {'*': 'hull', 'hi': 'glass'}], 'y', [(2.15, -.75, .75, -.5, 1.35, .24), (2.45, -.8, .8, -.5, 1.2, .26), (2.95, -.5, .5, -.35, .6, .2)])
    for x in (-1, 1): o.loft({'*': 'hul2'}, 'z', [(-1.1, x * 2.0 - .4, x * 2.0 + .4, 1.4, 2.4, .2), (0, x * 2.05 - .5, x * 2.05 + .5, 1.3, 2.8, .26), (1.15, x * 2.0 - .4, x * 2.0 + .4, 1.4, 2.35, .2)])
    vents(o, -.95, .95, .75, 1.6, -1.52); o.rod('metal', 'x', 0, 1.7, .44, -3.1, 3.1)
    for x in (-1, 1): stack(o, x * .85, 1.9, 2.9, -1.0, .24)
    with o.fine():
        o.loft('trim', 'z', [(1.6, -.95, .95, .6, 1.35, .2), (1.92, -.7, .7, .72, 1.25, .18)])
        for x in (-1, 1): o.box('acc', x * 2.05 - .24, x * 2.05 + .24, 2.72, 2.88, -.4, .4); o.box('metal', x * 1.55 - .24, x * 1.55 + .24, 1.1, 1.55, 1.0, 1.42); o.box('trim', x * .3 - .05, x * .3 + .05, 2.35, 2.98, .55, 1.28)
    aerial(o, .5, -.4, 2.8, 4.0); o.write(n + '_torso')
    for sx, tag in ((-1, 'l'), (1, 'r')):
        a = Obj(); a.rod('metal', 'x', 0, 0, .56, -.9, .8)
        a.loft([{'*': 'hull', 'lo': 'trim'}, {'*': 'hull', 'lo': 'trim'}, {'*': 'hull', 'lo': 'trim'}, 'metal'], 'z', [(-1.55, -.5, .5, -.55, .55, .2), (-.8, -.78, .78, -.85, .88, .3), (.7, -.78, .78, -.85, .88, .3), (1.5, -.6, .6, -.62, .62, .24), (1.7, -.46, .46, -.48, .48, .2)])
        with a.fine(): a.loft('acc', 'x', [(sx * .74, -.7, .4, -.3, .45, 0), (sx * .9, -.55, .25, -.18, .32, 0)]); a.box('hul2', -.42, .42, .82, 1.04, -.9, .6, .1); a.bar('steel', 'z', 0, -.92, .13, -.6, 1.3)
        a.write(n + '_arm_' + tag)
    add(name=n, tons=75, bird=0, hipx=1.55, lt=2.5, ls=2.7, footh=.6, waist=.8, sh=(3.5, 1.7, 0), eye=(0, 2.55, .9), arm=(0, 0, 1.6), side=(1.25, 2.95, -.2), ct=(0, 1.0, 1.7), head=(.65, 3.1, .1), ws=1.12, radius=3.6, stride=.42, knee=.48)

# ---------------------------------------------------------------- COLOSSUS: 95 t, hunched, a great gun on one shoulder
def colossus():
    n = 'colossus'; legs(n, 2.8, 3.0, 1.2, False, 3.0, 1.05, .7); pelvis(n, 1.8, 1.2, 1.2); o = Obj()
    o.loft([{'*': 'trim', 'hi': 'hull'}, {'*': 'hull', 'lo': 'trim'}, {'*': 'hull', 'lo': 'trim'}], 'y', [(.25, -1.45, 1.45, -1.2, 1.2, .34), (1.1, -1.95, 1.95, -1.5, 1.7, .44), (2.3, -2.6, 2.6, -1.6, 2.1, .6), (3.15, -2.3, 2.3, -1.35, 1.45, .55)])
    o.loft([{'*': 'hull', 'lo': 'trim'}, {'*': 'hull', 'lo': 'trim', 'end1': 'hull'}], 'z', [(1.4, -1.4, 1.4, 1.2, 3.0, (.3, .4)), (2.2, -1.2, 1.2, 1.35, 2.85, (.3, .4)), (2.62, -.8, .8, 1.6, 2.72, (.2, .2))])
    o.loft({'*': 'glass', 'end1': 'glass'}, 'z', [(2.3, -.72, .72, 2.05, 2.62, .12), (2.72, -.6, .6, 2.1, 2.52, .1)])
    o.box('trim', -1.8, 1.8, 3.0, 3.4, -1.3, .9, .2); vents(o, -1.2, 1.2, 1.1, 2.1, -1.62); o.rod('metal', 'x', 0, 2.25, .54, -3.3, 3.3)
    for x in (-1, 1): stack(o, x * .5, 3.3, 4.3, -1.05, .28)
    with o.fine():
        for x in (-1, 1): o.loft('hul2', 'z', [(1.75, x * 1.75 - .45, x * 1.75 + .45, 1.35, 2.3, .16), (2.2, x * 1.7 - .34, x * 1.7 + .34, 1.5, 2.2, .14)]); o.box('acc', x * 1.4 - .5, x * 1.4 + .5, 3.36, 3.48, .3, .75); o.box('steel', x * .85 - .06, x * .85 + .06, 1.65, 2.75, 2.28, 2.5)
        o.box('trim', -.7, .7, 1.5, 1.95, 2.5, 2.68, .08); o.box('metal', -.55, .55, 1.6, 1.68, 2.68, 2.74)
    aerial(o, -.2, -1.2, 3.4, 5.4); aerial(o, .15, -1.2, 3.4, 4.8); o.write(n + '_torso')
    m = arm(n, .82, 1.95, .66, -1.0, 2.0)
    add(name=n, tons=95, bird=0, hipx=1.75, lt=2.8, ls=3.0, footh=.7, waist=.9, sh=(3.8, 2.25, 0), eye=(0, 2.4, 2.3), arm=m, side=(1.45, 4.05, .1), ct=(0, 1.2, 1.75), head=(1.0, 3.55, 1.0), ws=1.25, radius=4.0, stride=.36, knee=.42)

# ---------------------------------------------------------------- BEHEMOTH: 100 t, a walking fortress
def behemoth():
    n = 'behemoth'; legs(n, 3.0, 3.2, 1.35, False, 3.3, 1.2, .8); pelvis(n, 2.0, 1.3, 1.3); o = Obj()
    o.loft([{'*': 'trim', 'hi': 'hull'}, {'*': 'hull', 'lo': 'trim'}, {'*': 'hull', 'lo': 'trim'}], 'y', [(.25, -1.7, 1.7, -1.3, 1.35, .4), (1.2, -2.3, 2.3, -1.7, 1.85, .5), (2.7, -2.8, 2.8, -1.8, 1.9, .65), (3.5, -2.55, 2.55, -1.55, 1.3, .6)])
    o.loft([{'*': 'hul2', 'lo': 'trim'}, {'*': 'hul2', 'lo': 'trim'}], 'z', [(1.4, -1.8, 1.8, .85, 3.0, .45), (2.2, -1.5, 1.5, 1.1, 2.75, .4), (2.55, -1.0, 1.0, 1.5, 2.4, .3)])
    o.loft([{'*': 'hull', 'hi': 'glass'}, {'*': 'hull', 'hi': 'glass'}], 'y', [(3.4, -.85, .85, -.2, 1.65, .26), (3.8, -.9, .9, -.25, 1.6, .28), (4.35, -.6, .6, -.05, 1.0, .22)])
    vents(o, -1.4, 1.4, 1.2, 2.4, -1.82); o.rod('metal', 'x', 0, 2.6, .62, -3.7, 3.7)
    for x in (-1, 1): stack(o, x * .8, 3.3, 4.6, -1.25, .32)
    with o.fine():
        for x in (-1, 1): o.box('trim', x * 2.15 - .35, x * 2.15 + .35, 1.4, 2.3, 1.6, 2.02, .1); o.box('metal', x * 2.15 - .24, x * 2.15 + .24, 1.55, 2.15, 2.02, 2.08); o.box('acc', x * 1.7 - .5, x * 1.7 + .5, 3.44, 3.58, .4, 1.1); o.box('hull', x * .35 - .06, x * .35 + .06, 3.5, 4.4, .75, 1.62)
        o.box('acc', -.9, .9, 2.36, 2.52, 2.2, 2.52); o.box('trim', -2.0, 2.0, 3.46, 3.66, -1.2, -.3, .08)
    aerial(o, -.6, -.2, 4.3, 6.0); aerial(o, .6, -.2, 4.3, 5.4); o.write(n + '_torso')
    m = arm(n, .94, 2.3, .78, -1.1, 2.2)
    add(name=n, tons=100, bird=0, hipx=1.95, lt=3.0, ls=3.2, footh=.8, waist=.95, sh=(4.3, 2.6, 0), eye=(0, 3.8, 1.3), arm=m, side=(1.9, 4.45, -.1), ct=(0, 1.75, 2.4), head=(1.1, 4.0, .6), ws=1.35, radius=4.4, stride=.33, knee=.4)

# ---------------------------------------------------------------- vehicles: a hull (the "pelvis") and a turret (the "torso"); bird = 2 marks them
def stub(name):
    for p in ('thigh', 'shin', 'foot', 'arm_l', 'arm_r'):
        o = Obj(); o.box({'*': 'metal', 'hi': 'trim'}, -.05, .05, -.05, .05, -.05, .05); o.write(name + '_' + p)
def rhino():
    n = 'rhino'; stub(n); o = Obj()
    o.loft([{'*': 'hull', 'lo': 'metal', 'end0': 'trim'}] * 3, 'z', [(-3.4, -1.7, 1.7, -.4, .8, (0, .25)), (-2.4, -2.05, 2.05, -.6, 1.0, (0, .35)), (1.6, -2.05, 2.05, -.6, .95, (0, .35)), (3.5, -1.7, 1.7, -.3, .05, (0, .1))])
    for x in (-1, 1):
        o.loft({'*': 'metal', 'hi': 'trim'}, 'z', [(-3.6, x * 2.2 - .5, x * 2.2 + .5, -.8, 0, 0), (-2.7, x * 2.2 - .5, x * 2.2 + .5, -1.4, .3, 0), (2.5, x * 2.2 - .5, x * 2.2 + .5, -1.4, .3, 0), (3.6, x * 2.2 - .5, x * 2.2 + .5, -.7, -.05, 0)])
        o.loft({'*': 'hull'}, 'z', [(-2.9, x * 2.25 - .56, x * 2.25 + .56, .1, .45, (0, .1)), (2.4, x * 2.25 - .56, x * 2.25 + .56, .1, .45, (0, .1))])
        with o.fine():
            for z in (-2.2, -1.1, 0, 1.1, 2.2): o.rod('steel', 'x', z, -.85, .42, x * 2.6, x * 2.74)
            o.box('acc', x * 1.2 - .3, x * 1.2 + .3, .6, .74, 1.75, 2.1); o.box('trim', x * 1.6 - .3, x * 1.6 + .3, .9, 1.2, -2.9, -1.2)
    vents(o, -1.0, 1.0, 0, .6, -3.4); o.write(n + '_pelvis'); t = Obj()
    t.loft([{'*': 'hull', 'hi': 'hul2'}] * 3, 'z', [(-1.9, -.8, .8, .1, .9, .2), (-1.0, -1.4, 1.4, 0, 1.15, (0, .4)), (.6, -1.4, 1.4, 0, 1.1, (0, .4)), (1.7, -.7, .7, .2, .85, .2)])
    t.rod('steel', 'z', 0, .55, .22, 1.6, 5.0); t.rod('metal', 'z', 0, .55, .36, 4.4, 5.0); t.rod('trim', 'z', 0, .55, .34, 1.6, 2.5); t.rod('glass', 'y', -.35, -.3, .34, 1.1, 1.42, .24)
    with t.fine(): t.rod('steel', 'z', .9, 1.35, .07, -.2, 1.3); t.box('trim', .72, 1.08, 1.1, 1.4, -.6, 0); t.box('acc', -.2, .2, 1.1, 1.2, -1.2, -.8)
    aerial(t, .9, -1.2, 1.0, 2.8); t.write(n + '_torso')
    add(name=n, tons=40, bird=2, hipx=0, lt=0, ls=0, footh=1.4, waist=.9, sh=(1.5, .5, 0), eye=(0, 1.2, 0), arm=(0, 0, 1), side=(.9, .55, 5), ct=(0, .55, 5.0), head=(0, 1.2, 0), ws=1, radius=3.2, stride=.3, knee=.3)
def mule():
    n = 'mule'; stub(n); o = Obj(); o.box({'*': 'trim', 'lo': 'metal'}, -1.6, 1.6, -.4, .2, -4.0, 4.0)
    for x in (-1, 1):
        for z in (-2.8, -1.1, 2.7): o.rod('metal', 'x', z, -.62, .74, x * 1.45, x * 2.1)
        with o.fine():
            for z in (-2.8, -1.1, 2.7): o.rod('steel', 'x', z, -.62, .32, x * 2.1, x * 2.18)
            o.box('glow', x * 1.2 - .2, x * 1.2 + .2, .5, .75, 3.95, 4.06)
    o.loft([{'*': 'hull', 'cut': 'hull'}, {'*': 'hull', 'hi': 'glass', 'cut': 'glass'}, {'*': 'hull'}], 'y', [(.2, -1.65, 1.65, 1.9, 4.0, (0, .25)), (1.15, -1.65, 1.65, 1.9, 3.95, (0, .3)), (2.05, -1.5, 1.5, 1.95, 3.3, (0, .3)), (2.3, -1.35, 1.35, 2.0, 3.1, (0, .2))])
    for z in (-3.9, -1.0): o.loft({'*': 'hul2', 'hi': 'hull'}, 'z', [(z, -1.65, 1.65, .25, 2.55, .2), (z + 2.6, -1.65, 1.65, .25, 2.55, .2)])
    with o.fine():
        for z in (-3.3, -2.0, -.5, .8):
            for x in (-1, 1): o.box('trim', x * 1.68 - .06, x * 1.68 + .06, .4, 2.4, z - .08, z + .08)
        o.box('acc', -.7, .7, 2.5, 2.62, -3.2, -2.0)
    o.write(n + '_pelvis'); t = Obj(); t.box({'*': 'metal', 'hi': 'trim'}, -.3, .3, 0, .3, -.3, .3); t.write(n + '_torso')
    add(name=n, tons=30, bird=2, hipx=0, lt=0, ls=0, footh=1.3, waist=2.6, sh=(1.5, .5, 0), eye=(0, 1, 0), arm=(0, 0, 1), side=(0, .3, 1), ct=(0, .3, 1), head=(0, 1, 0), ws=1, radius=3.2, stride=.3, knee=.3)

# ---------------------------------------------------------------- the weapons, about their mounts, for a mech of middling size
WP = []   # (name, how far the muzzle is from the mount)
def weapon(name, o, ln): o.write('wp_' + name); WP.append((name, ln))
def cradle(o, w, z0, z1): o.box('trim', -w, w, -.62, 0, z0, z1)
def weapons():
    o = Obj(); o.rod('trim', 'z', 0, 0, .2, -.5, .3); o.rod('steel', 'z', 0, 0, .1, .3, .95); o.rod('lens', 'z', 0, 0, .13, .95, 1.05); weapon('slas', o, 1.05)
    o = Obj(); o.rod('trim', 'z', 0, 0, .27, -.6, .5); o.rod('steel', 'z', 0, 0, .15, .5, 1.35); o.rod('metal', 'z', 0, 0, .23, 1.15, 1.4); o.rod('lens', 'z', 0, 0, .15, 1.4, 1.46); weapon('mlas', o, 1.46)
    o = Obj(); o.box('trim', -.34, .34, -.34, .34, -.8, .8, .14); o.rod('steel', 'z', 0, 0, .19, .8, 2.3); o.rod('metal', 'z', 0, 0, .3, 1.3, 1.55); o.rod('metal', 'z', 0, 0, .3, 2.05, 2.35); o.rod('lens', 'z', 0, 0, .2, 2.35, 2.42); weapon('llas', o, 2.42)
    o = Obj(); o.rod('trim', 'z', 0, 0, .34, -.6, .4)
    for a in range(3): x, y = .17 * math.cos(a * 2.094 + 1.57), .17 * math.sin(a * 2.094 + 1.57); o.rod('steel', 'z', x, y, .1, .4, 1.25); o.rod('lens', 'z', x, y, .1, 1.25, 1.31)
    weapon('puls', o, 1.31)
    o = Obj(); o.box('hul2', -.42, .42, -.42, .42, -.9, .7, .18); o.rod('metal', 'z', 0, 0, .22, .7, 2.6)
    for z in (.95, 1.4, 1.85): o.rod('steel', 'z', 0, 0, .38, z, z + .2)
    o.rod('lens', 'z', 0, 0, .3, 2.35, 2.66, .2); weapon('ion', o, 2.66)
    o = Obj(); o.rod('trim', 'z', 0, 0, .2, -.5, .7); o.rod('metal', 'z', 0, 0, .16, .7, 1.05, .3); o.rod('acc', 'z', 0, .36, .16, -.5, .4); weapon('flam', o, 1.05)
    o = Obj(); o.box('trim', -.24, .24, -.2, .2, -.5, .35)
    for x in (-1, 1): o.rod('steel', 'z', x * .11, 0, .07, .35, 1.2)
    weapon('mgun', o, 1.2)
    for nm, r, l in (('ac30', .15, 1.9), ('ac60', .2, 2.0), ('a120', .29, 2.1)):
        o = Obj(); o.box('trim', -r * 1.9, r * 1.9, -r * 1.7, r * 1.7, -.8, .55, r * .6); o.rod('metal', 'z', 0, 0, r * 1.35, .55, 1.0); o.rod('steel', 'z', 0, 0, r, 1.0, l); o.box('metal', -r * 1.5, r * 1.5, -r * 1.2, r * 1.2, l - .42, l, r * .5)
        with o.fine(): o.box('hul2', -r * 1.3, r * 1.3, r * 1.6, r * 2.1, -.6, .4)
        weapon(nm, o, l)
    o = Obj(); o.box('hul2', -.36, .36, -.36, .36, -1.0, .6, .12); o.box('metal', -.12, .12, -.12, .12, .6, 3.0)
    for y in (-1, 1): o.box('steel', -.2, .2, y * .24 - .09, y * .24 + .09, .6, 3.0)
    o.box('lens', -.24, .24, -.1, .1, 1.0, 1.2); o.box('lens', -.24, .24, -.1, .1, 1.8, 2.0); weapon('gaus', o, 3.0)
    for nm, c, r, s, d in (('rckt', 3, 2, .3, .8), ('vip4', 2, 2, .42, .9), ('vip6', 3, 2, .42, .95), ('ls10', 5, 2, .29, 1.1), ('ls20', 5, 4, .29, 1.2)):
        w, h = c * s / 2 + .1, r * s / 2 + .1; o = Obj(); o.box({'*': 'hull', 'lo': 'trim', 'end1': 'metal', 'end0': 'trim'}, -w, w, -h, h, -d, .8, .1)
        for i in range(c):
            for j in range(r): x, y = (i - (c - 1) / 2) * s, (j - (r - 1) / 2) * s; e = s * .33; o.face('glow', [(x - e, y - e, .84), (x + e, y - e, .84), (x + e, y + e, .84), (x - e, y + e, .84)], (x, y, 0))
        with o.fine(): o.box('acc', -w * .5, w * .5, h, h + .08, -d * .5, 0)
        weapon(nm, o, .9)

PARTS = ('pelvis', 'torso', 'thigh', 'shin', 'foot', 'arm_l', 'arm_r')
def pair(n): return '{ &%s, %s }' % (n, '&%s_d' % n if n + '_d' in FINE else '0')
def meta():
    V = lambda v: '{ %.3ff, %.3ff, %.3ff }' % tuple(v)
    with open(os.path.join(HERE, '..', 'src', 'chassis_meta.h'), 'w') as f:
        f.write('/* GENERATED by assets/gen_mechs.py: each chassis\'s parts, joints and weapon mounts. Do not edit. */\n')
        for c in CH:
            for p in PARTS: f.write(''.join('#include "%s.h"\n' % q for q in ('%s_%s' % (c['name'], p), '%s_%s_d' % (c['name'], p)) if q in FINE))
        for w, _ in WP: f.write(''.join('#include "%s.h"\n' % q for q in ('wp_' + w, 'wp_%s_d' % w) if q in FINE))
        f.write('#define NCHASSIS_MESH %d\nstatic const ChassisMesh CHASSIS_MESH[NCHASSIS_MESH] = {\n' % len(CH))
        for c in CH:
            n = c['name']; f.write('    { ' + ', '.join(pair(n + '_' + p) for p in PARTS) + ',\n')
            f.write('      %d, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %s, %s, %s, %s, %s, %s, %.3ff, %.3ff, %.3ff, %.3ff },\n' % (c['bird'], c['hipx'], c['lt'], c['ls'], c['footh'], c['waist'], *(V(c[k]) for k in ('sh', 'eye', 'arm', 'side', 'ct', 'head')), c['ws'], c['radius'], c['stride'], c['knee']))
        f.write('};\nstatic const struct { Shape md; float len; } WEAPON_MESH[NWEAPON] = {\n' + ''.join('    { %s, %.2ff },\n' % (pair('wp_' + w), l) for w, l in WP) + '};\n')

if __name__ == '__main__':
    kestrel(); jackal(); lancer(); vagrant(); warden(); ravager(); colossus(); behemoth(); rhino(); mule(); weapons(); meta()
    for c in CH: p = [FACES[c['name'] + '_' + q] for q in ('pelvis', 'torso', 'thigh', 'thigh', 'shin', 'shin', 'foot', 'foot', 'arm_l', 'arm_r')]; print('%-9s %4d faces, %4d close to' % (c['name'], sum(a for a, _ in p), sum(b for _, b in p)))
    print('weapons', {w: FACES['wp_' + w][1] for w, _ in WP})
