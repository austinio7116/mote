#!/usr/bin/env python3
"""Boostball: the four cars, each twice: close up (car_*.obj) and for when it is far away (car_*_lo.obj).

A car is a skin stretched over cross-sections from nose to tail: the lower edge lifts over the wheels to make the arches, and the
cabin is a second skin on top. Parts: body (painted), decal (the stripe), glass, trim (dark plastic and metal), glow (lamps and the
rocket), and four wheels, which src/cars.inc turns and lights. +Z forward, +Y up, metres. Every car has the same hit box.
Run, then `mote bake games/boostball`."""
import math, os
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); P = lambda n: os.path.join(HERE, n)
MTL = dict(body=(.85, .85, .88), decal=(.96, .96, .98), glass=(.10, .14, .22), dark=(.13, .14, .17), black=(.05, .05, .06), metal=(.60, .63, .70), lamp=(1, .97, .80), tail=(1, .13, .10), fire=(1, .58, .16), tyre=(.09, .09, .10), rim=(.78, .80, .86), rimd=(.20, .21, .25))

class Car:
    def __init__(s): s.V = []; s.F = []
    def v(s, x, y, z): s.V.append((x, y, z)); return len(s.V) - 1
    def tri(s, part, m, a, b, c, out):
        A, B, C = (np.array(s.V[i]) for i in (a, b, c)); n = np.cross(B - A, C - A)
        if np.linalg.norm(n) < 1e-7: return
        s.F.append((part, m, a, b, c) if np.dot(n, out) >= 0 else (part, m, a, c, b))
    def quad(s, part, m, a, b, c, d, out): s.tri(part, m, a, b, c, out); s.tri(part, m, a, c, d, out)
    def box(s, part, m, c, h, faces="xXyYzZ", taper=1.0):
        x, y, z = c; hx, hy, hz = h; p = [s.v(x + sx * hx * (taper if sy > 0 else 1), y + sy * hy, z + sz * hz * (taper if sy > 0 else 1)) for sy in (-1, 1) for sz in (-1, 1) for sx in (-1, 1)]
        F = dict(x=((0, 2, 6, 4), (-1, 0, 0)), X=((1, 3, 7, 5), (1, 0, 0)), y=((0, 1, 3, 2), (0, -1, 0)), Y=((4, 5, 7, 6), (0, 1, 0)), z=((0, 1, 5, 4), (0, 0, -1)), Z=((2, 3, 7, 6), (0, 0, 1)))
        for f in faces: q, o = F[f]; s.quad(part, m, *(p[i] for i in q), np.array(o, float))

def curve(pts):
    """a smooth line through (z, value) points that never overshoots"""
    pts = sorted(pts); x = np.array([p[0] for p in pts]); y = np.array([p[1] for p in pts]); h = np.diff(x); d = np.diff(y) / h; m = np.zeros(len(x)); m[0] = d[0]; m[-1] = d[-1]
    for i in range(1, len(x) - 1): m[i] = 0 if d[i - 1] * d[i] <= 0 else 2 / (1 / d[i - 1] + 1 / d[i])
    def f(z):
        z = min(max(z, x[0]), x[-1]); i = min(max(np.searchsorted(x, z) - 1, 0), len(h) - 1); t = (z - x[i]) / h[i]
        return float((1 + 2 * t) * (1 - t) ** 2 * y[i] + t * (1 - t) ** 2 * h[i] * m[i] + t * t * (3 - 2 * t) * y[i + 1] + t * t * (t - 1) * h[i] * m[i + 1])
    return f

# deck: the line down the middle from nose to tail; side: how wide; sill: the bottom edge; cabin: (z, y) up the windscreen, over the roof and down the back
STYLE = dict(
  striker=dict(wr=.19, axles=(.44, -.45), z=(.78, -.74), deck=[(.78, .235), (.70, .285), (.45, .345), (.15, .385), (-.45, .425), (-.66, .425), (-.74, .40)], side=[(.78, .28), (.66, .385), (.44, .43), (0, .405), (-.45, .445), (-.66, .42), (-.74, .37)], sill=[(.78, .12), (.5, .10), (-.5, .10), (-.74, .17)], shoulder=.80, crown=.030, flare=.035,
      cabin=[(.20, .378), (-.08, .575), (-.36, .585), (-.60, .425)], cw=(.335, .235), wing=("struts", .60, -.66, .43), scoop=(.10, .55), nozzle=(.0, .275, .095), lights="slant"),
  bruiser=dict(wr=.22, axles=(.45, -.45), z=(.76, -.76), deck=[(.76, .40), (.70, .455), (.40, .475), (-.10, .48), (-.70, .485), (-.76, .46)], side=[(.76, .33), (.68, .40), (.45, .44), (0, .42), (-.45, .44), (-.70, .42), (-.76, .39)], sill=[(.76, .17), (.5, .15), (-.5, .15), (-.76, .20)], shoulder=.90, crown=.012, flare=.05,
      cabin=[(.30, .470), (.14, .690), (-.26, .700), (-.34, .485)], cw=(.36, .30), wing=None, scoop=None, nozzle=(.0, .315, .105), lights="square", bullbar=True, rack=True, bed=True),
  dart=dict(wr=.17, axles=(.46, -.46), z=(.84, -.78), deck=[(.84, .165), (.70, .205), (.40, .275), (.10, .325), (-.40, .370), (-.70, .365), (-.78, .34)], side=[(.84, .21), (.72, .36), (.46, .435), (.05, .385), (-.46, .455), (-.70, .43), (-.78, .38)], sill=[(.84, .085), (.5, .075), (-.5, .075), (-.78, .15)], shoulder=.70, crown=.035, flare=.03,
      cabin=[(.34, .285), (-.02, .465), (-.22, .470), (-.62, .365)], cw=(.27, .165), wing=("fins", .60, -.68, .45), scoop=None, nozzle=(.0, .235, .10), lights="slit", intakes=True),
  hammer=dict(wr=.20, axles=(.47, -.44), z=(.78, -.76), deck=[(.78, .335), (.72, .375), (.40, .395), (.05, .405), (-.50, .420), (-.68, .430), (-.76, .445)], side=[(.78, .35), (.70, .40), (.47, .435), (.05, .41), (-.44, .45), (-.68, .435), (-.76, .40)], sill=[(.78, .13), (.5, .11), (-.5, .11), (-.76, .16)], shoulder=.88, crown=.018, flare=.045,
      cabin=[(.10, .400), (-.12, .575), (-.34, .580), (-.64, .425)], cw=(.345, .255), wing=("lip", .47, -.74, .40), scoop=None, blower=True, nozzle=(.0, .285, .095), lights="round"))
STRIPE = .085

def build(st, lo):
    c = Car(); deck, side, sill = curve(st["deck"]), curve(st["side"]), curve(st["sill"]); zf, zr = st["z"]; wr = st["wr"]; R = wr + .045
    n = 3 if lo else 6; zs = {zf, zr, *([] if lo else [zf - .05, zr + .04])}
    for a in st["axles"]: zs |= {a + R * math.cos(math.pi * k / n) for k in range(n + 1)}
    zs = sorted((z for z in zs if zr <= z <= zf), reverse=True); out = [zs[0]]; gap = .012 if not lo else .04
    for z in zs[1:]:
        if out[-1] - z > gap: out.append(z)
    out[-1] = zr; zs = []
    for a, b in zip(out, out[1:] + [None]):
        zs.append(a)
        if b is not None and a - b > (.17 if not lo else .5): zs += [a + (b - a) * k / 2 for k in (1,)] if a - b < .36 else [a + (b - a) * k / 3 for k in (1, 2)]
    rings = []
    for z in zs:
        w, yd, ys = side(z), deck(z), sill(z); fl = 0
        for a in st["axles"]:
            q = R * R - (z - a) ** 2
            if q > -1e-9: ys = max(ys, wr + math.sqrt(max(q, 0))); fl = max(fl, st["flare"] * math.sqrt(max(q, 0)) / R)
        ysh = ys + (yd - ys) * .0 + max(yd - .035, ys + .012) - ys; ym = max(sill(z) + (ysh - sill(z)) * .55, ys + .004); wt = w * st["shoulder"]
        pts = [(w * .97 + fl, ys), (w + fl, ym), (w * .955 + fl * .5, ysh), (wt, yd), (STRIPE, yd + st["crown"]), (0, yd + st["crown"])]
        if lo: pts = [pts[0], pts[2], pts[3], pts[5]]
        rings.append(pts)
    ids = [[[c.v(sx * x, y, z) for (x, y) in r] for r, z in zip(rings, zs)] for sx in (1, -1)]
    for si, sx in enumerate((1, -1)):
        I = ids[si]
        for i in range(len(zs) - 1):
            for k in range(len(rings[0]) - 1):
                part = "decal" if not lo and k == 4 else "body"; o = np.array([sx * (1 if k < 2 else .4), .1 if k < 2 else 1, 0]); c.quad(part, part, I[i][k], I[i + 1][k], I[i + 1][k + 1], I[i][k + 1], o)
        # nose and tail
        for e, oz in ((0, 1), (-1, -1)):
            ring = rings[e]; m = ("glow" if False else "trim", "dark"); ctr = [c.v(0, y, zs[e]) for (x, y) in ring]
            for k in range(len(ring) - 1): c.quad(*(m if k == 0 and not lo else ("body", "body")), I[e][k], I[e][k + 1], ctr[k + 1], ctr[k], np.array([0, 0, oz], float))
    # what is dark behind the wheels and underneath
    w0 = .30; c.box("trim", "black", (0, .5 * (wr + .19), .0), (w0, .5 * (wr + .02), (zf - zr) / 2 - .06), "xXyzZ"[:3] if lo else "xXy")
    # cabin: a windscreen, a roof with the stripe, a back window; the sides lean in
    cab = st["cabin"]; wb, wtp = st["cw"]; C = []
    for i, (z, y) in enumerate(cab): w = wb if i in (0, 3) else wtp; C.append((z, y, w * (1 if i else .93)))
    for sx in (1, -1):
        L = [c.v(sx * w, y - (.03 if i in (0, 3) else 0), z) for i, (z, y, w) in enumerate(C)]; M = [c.v(sx * STRIPE, y + (.012 if i in (1, 2) else 0), z) for i, (z, y, w) in enumerate(C)]; M0 = [c.v(0, y + (.012 if i in (1, 2) else 0), z) for i, (z, y, w) in enumerate(C)]
        for i in range(3):
            glass = i != 1; o = np.array([0, 1, .6 if i == 0 else -.4 if i == 2 else 0]); c.quad(*(("glass", "glass") if glass else ("body", "body")), L[i], L[i + 1], M[i + 1], M[i], o)
            c.quad(*(("glass", "glass") if glass else (("body", "body") if lo else ("decal", "decal"))), M[i], M[i + 1], M0[i + 1], M0[i], o)
        o = np.array([sx, .3, 0])
        if lo: c.quad("glass", "glass", L[0], L[1], L[2], L[3], o)
        else:                                              # side windows with a painted pillar behind them
            (z1, y1, w1), (z2, y2, w2), (z0, y0, wa), (z3, y3, wd) = C[1], C[2], C[0], C[3]; f = .30; top = c.v(sx * (w1 + (w2 - w1) * .8), y1 + (y2 - y1) * .8, z1 + (z2 - z1) * .8); b = c.v(sx * (wa + (wd - wa) * .62), y0 + (y3 - y0) * .62 - .03, z0 + (z3 - z0) * .62)
            c.quad("glass", "glass", L[0], L[1], top, b, o); c.quad("body", "body", b, top, L[2], L[3], o)
    if not lo:
        # splitter, skirts, diffuser
        c.box("trim", "dark", (0, sill(zf) + .005, zf - .06), (side(zf) + .06, .016, .085), "xXyYZ")
        for sx in (1, -1): c.box("trim", "dark", (sx * (side(0) - .005), sill(0) + .012, 0), (.03, .022, st["axles"][0] - R - .01), "xXyY" if sx else "")
        for x in (-.2, -.07, .07, .2): c.box("trim", "dark", (x, sill(zr) - .02, zr + .02), (.010, .045, .07), "xXzy")
        for sx in (1, -1): c.box("trim", "dark", (sx * (wb + .045), cab[0][1] + .035, cab[0][0] - .075), (.035, .020, .022), "xXYyZz")      # mirrors
    # lamps
    yl = deck(zf); ws = side(zf)
    kind = st["lights"]; q = dict(slant=(.95, .52, -.020, -.055), square=(.95, .60, -.045, -.13), slit=(1.02, .40, -.012, -.035), round=(.93, .62, -.045, -.12))[kind]
    for sx in (1, -1):
        e = .008; z1 = zf + e; a, b, t, u = q; zb = z1 if kind != "slant" else z1; c.quad("glow", "lamp", c.v(sx * ws * a, yl + u, zb - .012), c.v(sx * ws * b, yl + u - (.012 if kind == "slant" else 0), zb), c.v(sx * ws * b, yl + t, zb), c.v(sx * ws * a, yl + t + (.012 if kind == "slant" else 0), zb - .012), np.array([0, 0, 1.0]))
        yt = deck(zr); wt = side(zr); z2 = zr - e; c.quad("glow", "tail", c.v(sx * wt * .95, yt - .10, z2), c.v(sx * wt * .42, yt - .085, z2), c.v(sx * wt * .42, yt - .045, z2), c.v(sx * wt * .95, yt - .035, z2), np.array([0, 0, -1.0]))
    # the rocket
    nx, ny, nr = st["nozzle"]; k = 6 if lo else 10; rg = [[c.v(nx + r * math.cos(2 * math.pi * i / k), ny + r * math.sin(2 * math.pi * i / k), z) for i in range(k)] for r, z in ((nr * .8, zr + .02), (nr * 1.12, zr - .085), (nr * .84, zr - .080), (nr * .5, zr - .03))]
    for i in range(k):
        j = (i + 1) % k; o = np.array([math.cos(2 * math.pi * (i + .5) / k), math.sin(2 * math.pi * (i + .5) / k), 0]); c.quad("trim", "metal", rg[0][i], rg[0][j], rg[1][j], rg[1][i], o); c.quad("trim", "metal", rg[1][i], rg[1][j], rg[2][j], rg[2][i], np.array([0, 0, -1.0]))
        if not lo: c.quad("trim", "black", rg[2][i], rg[2][j], rg[3][j], rg[3][i], np.array([0, 0, -1.0]) - o * .4)
    r = rg[2] if lo else rg[3]
    for i in range(1, k - 1): c.tri("glow", "fire", r[0], r[i], r[i + 1], np.array([0, 0, -1.0]))
    # wings and the rest of what makes each one itself
    if st["wing"]:
        t, y, z, hw = st["wing"]
        if t in ("struts",):
            for sx in (1, -1):
                if not lo: c.box("trim", "dark", (sx * .24, y - .095, z + .02), (.018, .085, .04), "xXzZ")
                c.box("body", "body", (sx * hw, y - .012, z - .01), (.014, .062, .115), "xXyYzZ")
            c.quad("body", "body", c.v(-hw, y, z + .10), c.v(hw, y, z + .10), c.v(hw, y + .035, z - .10), c.v(-hw, y + .035, z - .10), np.array([0, 1.0, 0])); c.quad("trim", "dark", c.v(-hw, y - .02, z + .08), c.v(hw, y - .02, z + .08), c.v(hw, y + .034, z - .10), c.v(-hw, y + .034, z - .10), np.array([0, -1.0, -.2]))
        if t == "fins":
            for sx in (1, -1): a = [c.v(sx * .34, deck(z + .20) - .02, z + .22), c.v(sx * .36, deck(z) - .03, z - .09), c.v(sx * .43, y, z - .12), c.v(sx * .42, y - .02, z + .0)]; c.quad("body", "body", *a, np.array([sx, 0, 0.])); c.quad("body", "body", *a, np.array([-sx, 0, 0.]))
            c.quad("trim", "dark", c.v(-.42, y - .015, z + .0), c.v(.42, y - .015, z + .0), c.v(.43, y + .01, z - .12), c.v(-.43, y + .01, z - .12), np.array([0, 1.0, 0])); c.quad("trim", "dark", c.v(-.42, y - .017, z + .0), c.v(.42, y - .017, z + .0), c.v(.43, y + .008, z - .12), c.v(-.43, y + .008, z - .12), np.array([0, -1.0, 0]))
        if t == "lip": a = [c.v(s_ * hw, yy, zz) for (yy, zz) in ((deck(-.62) + .01, -.62), (y + .035, z - .03), (y - .03, z - .02)) for s_ in (1, -1)]; c.quad("body", "body", a[0], a[1], a[3], a[2], np.array([0, 1.0, .3])); c.quad("trim", "dark", a[2], a[3], a[5], a[4], np.array([0, 0, -1.0]))
    if not lo:
        if st.get("scoop"): hw, z = st["scoop"]; c.box("trim", "dark", (0, deck(z) + .040, z - .10), (hw, .022, .09), "xXYZz", .8)
        if st.get("blower"): c.box("trim", "metal", (0, deck(.42) + .05, .40), (.10, .045, .13), "xXYZz", .85); c.box("trim", "black", (0, deck(.42) + .115, .41), (.12, .026, .09), "xXYZz", .9)
        if st.get("bullbar"):
            c.box("trim", "metal", (0, .27, zf + .055), (.27, .018, .018), "yYZz"); c.box("trim", "metal", (0, .39, zf + .045), (.25, .016, .016), "yYZz")
            for sx in (1, -1): c.box("trim", "metal", (sx * .20, .31, zf + .035), (.018, .10, .03), "xXYZ")
        if st.get("rack"):
            z, y = cab[1]; c.box("trim", "dark", (0, y + .022, z - .03), (.24, .012, .02), "xXYZz")
            for x in (-.18, -.06, .06, .18): c.box("glow", "lamp", (x, y + .045, z - .02), (.042, .026, .02), "xXYZ"); 
        if st.get("bed"):
            z = -.55; c.quad("trim", "black", c.v(-.29, deck(z) + .020, -.37), c.v(.29, deck(z) + .020, -.37), c.v(.29, deck(z) + .020, -.71), c.v(-.29, deck(z) + .020, -.71), np.array([0, 1.0, 0]))
            for sx in (1, -1): c.box("trim", "metal", (sx * .22, deck(z) + .09, -.42), (.016, .10, .016), "xXzZY")
            c.box("trim", "metal", (0, deck(z) + .20, -.42), (.235, .016, .016), "yYzZxX")
        if st.get("intakes"):
            for sx in (1, -1): c.quad("trim", "black", c.v(sx * (side(-.06) + .006), .16, .10), c.v(sx * (side(-.16) + .012), .13, -.18), c.v(sx * (side(-.16) + .008), .27, -.18), c.v(sx * (side(-.06) + .002), .23, -.02), np.array([sx, .2, 0.]))
    # wheels
    piv = {}
    for name, sx, az in (("wheel_fl", -1, 0), ("wheel_fr", 1, 0), ("wheel_rl", -1, 1), ("wheel_rr", 1, 1)):
        z = st["axles"][az]; x = sx * (side(z) - .035); piv[name] = (x, wr, z); hw = .078 if az == 0 else .088; N = 8 if lo else 14; ring = lambda r, xx: [c.v(xx, wr + r * math.cos(2 * math.pi * (i + .5) / N), z + r * math.sin(2 * math.pi * (i + .5) / N)) for i in range(N)]
        inn, a0, a1 = ring(wr, x - sx * hw), ring(wr, x + sx * (hw - .022)), ring(wr * .90, x + sx * hw); O = np.array([sx, 0, 0.])
        for i in range(N): j = (i + 1) % N; o = np.array([0, math.cos(2 * math.pi * (i + 1) / N), math.sin(2 * math.pi * (i + 1) / N)]); c.quad(name, "tyre", inn[i], inn[j], a0[j], a0[i], o); c.quad(name, "tyre", a0[i], a0[j], a1[j], a1[i], o + O)
        if lo:
            r0 = ring(wr * .62, x + sx * hw); cc = c.v(x + sx * hw, wr, z)
            for i in range(N): j = (i + 1) % N; c.quad(name, "tyre", a1[i], a1[j], r0[j], r0[i], O); c.tri(name, "rim" if i % 2 else "rimd", cc, r0[i], r0[j], O)
        else:
            r0, r1 = ring(wr * .70, x + sx * (hw - .002)), ring(wr * .60, x + sx * (hw - .035)); cc = c.v(x + sx * (hw - .035), wr, z)
            for i in range(N): j = (i + 1) % N; c.quad(name, "tyre", a1[i], a1[j], r0[j], r0[i], O); c.quad(name, "rim", r0[i], r0[j], r1[j], r1[i], O); c.tri(name, "rimd", cc, r1[i], r1[j], O)
            for k in range(5):
                a = 2 * math.pi * k / 5; pt = lambda r, da, dx: c.v(x + sx * (hw - .012 + dx), wr + r * math.cos(a + da), z + r * math.sin(a + da)); c.quad(name, "rim", pt(wr * .12, -1.2, .006), pt(wr * .66, -.16, 0), pt(wr * .66, .16, 0), pt(wr * .12, 1.2, .006), O)
    return c, piv

def write(style, base, lo):
    c, piv = build(STYLE[style], lo); parts = ["body", "decal", "glass", "trim", "glow", "wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr"]
    if lo: 
        x = c.V; a = len(x); x += [(0, .2, 0), (.001, .2, 0), (0, .2, .001)]; c.F.append(("decal", "decal", a, a + 1, a + 2))      # every car has the same list of parts
    with open(P(base + ".mtl"), "w") as f: [f.write("newmtl %s\nKd %.3f %.3f %.3f\n\n" % (k, *v)) for k, v in MTL.items()]
    with open(P(base + ".obj"), "w") as f:
        f.write("# Boostball car '%s'%s, made by gen_cars.py\nmtllib %s.mtl\n" % (style, " (far away)" if lo else "", base)); [f.write("v %.4f %.4f %.4f\n" % v) for v in c.V]
        for p in parts:
            f.write("o %s\n" % p); cur = None
            for q, m, a, b, d in c.F:
                if q != p: continue
                if m != cur: f.write("usemtl %s\n" % m); cur = m
                f.write("f %d %d %d\n" % (a + 1, b + 1, d + 1))
    with open(P(base + ".rig"), "w") as f:
        f.write("# parts and where the wheels turn\npart body parent -1 pivot 0 0 0\n"); [f.write("part %s parent body pivot 0 0 0\n" % p) for p in parts[1:5]]; [f.write("part %s parent body pivot %.4f %.4f %.4f\n" % (p, *piv[p])) for p in parts[5:]]
    print("%-15s %4d triangles" % (base, len(c.F)), {p: sum(q[0] == p for q in c.F) for p in parts[:6]})
if __name__ == "__main__":
    for s, b in (("striker", "car"), ("bruiser", "car_bruiser"), ("dart", "car_dart"), ("hammer", "car_hammer")): write(s, b, 0); write(s, b + "_lo", 1)
