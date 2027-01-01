#!/usr/bin/env python3
"""MotoKart 2: writes the editable models under assets/ (kart.obj + kart.rig, rocket, banana, shells, item cube, gantry, stand, landmarks).
Then `mote bake`. Local frame: +Z forward, +Y up, metres."""
import os, math, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mend import mend, buried, unit, cross, sub, dot
A = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets"))
FAR_CELL = dict(cottage=.9, lanterns=.5, belltower=.6, hut=.34, stilthut=.30, bigcog=1.2, church=.7, cover=.30, oak=1.0, hotair=1.6, tower=1.0, boat=.6, mosstree=.42)      # things that are seen from far off, and how coarse they may be there, in metres
class M:
    def __init__(s, mats): s.v = []; s.f = []; s.mats = mats; s.hull = []
    def prim(s, part, vs, faces, mtl):                       # a convex piece: every face is turned outward
        b = len(s.v); s.v += vs; n = len(vs); c = [sum(p[i] for p in vs) / n for i in range(3)]
        H = []
        for fc in faces:
            w = unit(cross(sub(vs[fc[1]], vs[fc[0]]), sub(vs[fc[2]], vs[fc[0]])))
            if w: d = dot(w, vs[fc[0]]); H.append((w, d) if dot(w, c) < d else (tuple(-x for x in w), -d))
        E = {}
        for fc in faces: [E.__setitem__(e, E.get(e, 0) + 1) for e in (tuple(sorted((fc[i], fc[(i + 1) % len(fc)]))) for i in range(len(fc)))]
        if all(v == 2 for v in E.values()) and all(dot(w, p) < d + 2e-3 for w, d in H for p in vs): s.hull.append((part, H))      # a closed convex piece
        for k, fc in enumerate(faces):
            m = mtl[k] if isinstance(mtl, (list, tuple)) else mtl
            if m is None: continue
            P = [vs[i] for i in fc]; nx = ny = nz = 0
            for i in range(len(P)):
                p, q = P[i], P[(i + 1) % len(P)]; nx += (p[1] - q[1]) * (p[2] + q[2]); ny += (p[2] - q[2]) * (p[0] + q[0]); nz += (p[0] - q[0]) * (p[1] + q[1])
            m0 = [sum(p[i] for p in P) / len(P) - c[i] for i in range(3)]
            if nx * m0[0] + ny * m0[1] + nz * m0[2] < 0: fc = fc[::-1]
            for i in range(1, len(fc) - 1): s.f.append((part, m, (b + fc[0], b + fc[i], b + fc[i + 1])))
    def box(s, part, m, cx, cy, cz, hx, hy, hz, tx=1, tz=1):  # tx, tz: how wide the top is
        vs = [(cx + a * hx * (tx if y > 0 else 1), cy + y * hy, cz + d * hz * (tz if y > 0 else 1)) for y in (-1, 1) for a, d in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        s.prim(part, vs, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], m)
    def loft(s, part, m, secs, x0=0, caps=True):              # secs: (z, half width low, half width high, y low, y mid, y high)
        vs = []
        for z, wl, wh, yl, ym, yh in secs: vs += [(x0 - wl, yl, z), (x0 - wl, ym, z), (x0 - wh, yh, z), (x0 + wh, yh, z), (x0 + wl, ym, z), (x0 + wl, yl, z)]
        fs = []
        for i in range(len(secs) - 1): fs += [(i * 6 + k, i * 6 + (k + 1) % 6, i * 6 + 6 + (k + 1) % 6, i * 6 + 6 + k) for k in range(5)]
        if caps: fs += [tuple(range(6)), tuple(range(len(vs) - 6, len(vs)))]
        s.prim(part, vs, fs, m)
    def turned(s, part, prof, n, axis, c, mt, ph=0.0, arc=None):   # a round shape: prof = (along, radius); mt(i, k) = material
        vs = []; fs = []; ms = []
        def P(a, r, t):
            u, w = r * math.cos(t), r * math.sin(t); p = {'x': (a, u, w), 'y': (u, a, w), 'z': (u, w, a)}[axis]; return (p[0] + c[0], p[1] + c[1], p[2] + c[2])
        for a, r in prof: vs += [P(a, r, ph + 2 * math.pi * k / n) for k in range(n)]
        for i in range(len(prof) - 1):
            for k in range(n):
                q = [i * n + k, i * n + (k + 1) % n, i * n + n + (k + 1) % n, i * n + n + k]
                if prof[i][1] < 1e-6: q = [q[0], q[2], q[3]]
                elif prof[i + 1][1] < 1e-6: q = [q[0], q[1], q[2]]
                fs.append(tuple(q)); ms.append(mt(i, k))
        for e, i in ((0, 0), (1, len(prof) - 1)):
            if prof[i][1] > 1e-6: fs.append(tuple(i * n + k for k in range(n))); ms.append(mt(-1 - e, 0))
        s.prim(part, vs, fs, ms)
    def squares(s, w, y0, h, z):                              # room for the start squares: the game paints them there itself (banner() in scene.inc), front and back
        for e in (-1, 1): s.prim(None, [(-w, y0, z * e), (w, y0, z * e), (w, y0 + h, z * e), (-w, y0 + h, z * e), (0, y0, 0)], [(0, 1, 2, 3)], "hole")
    def write(s, name, parts=None, two=()):                   # two: the colours that are thin sheets, seen from both sides
        if parts is None and not name.startswith('dr_'):      # flat pieces that lie on one another are made one, corners in the same place are shared
            n0 = len(s.f); order = list(s.mats); F, cut = mend(buried([(q, m, tuple(tuple(s.v[i]) for i in t)) for q, m, t in s.f], s.hull)); F = [f for f in F if f[1] != 'hole']; F.sort(key=lambda f: order.index(f[1])); at = {}; s.f = [(q, m, tuple(at.setdefault(tuple(round(x, 3) for x in p), len(at)) for p in t)) for q, m, t in F]; s.v = list(at)
            s.f = [f for f in s.f if len(set(f[2])) == 3]; print('  mended' if cut else '  clean', name, n0, '->', len(s.f), end='  ')
        s.f += [(q, m, (t[0], t[2], t[1])) for q, m, t in s.f if m in two]
        use = sorted({i for f in s.f for i in f[2]}); at = {o: n for n, o in enumerate(use)}; s.v = [s.v[i] for i in use]; s.f = [(q, m, tuple(at[i] for i in t)) for q, m, t in s.f]      # corners no face uses go
        if name in ('tower', 'wallgate', 'hut', 'xing'): m0 = list(s.mats)[0]; s.f.sort(key=lambda f: f[1] != m0)      # the colour that can be changed comes first
        if len(s.v) > 255 and name not in ('kart', 'klite'):  # and corners in the same place are shared
            at = {}; to = []; [to.append(at.setdefault(tuple(round(x, 4) for x in p), len(at))) for p in s.v]; s.v = list(at); s.f = [(q, m, tuple(to[i] for i in t)) for q, m, t in s.f]
        assert name in ('kart', 'klite') or name.startswith('dr_') or len(s.v) <= 255, name + ': one model file may have 255 corners at most'
        with open(os.path.join(A, name + ".mtl"), "w") as h:
            for n, c in s.mats.items(): h.write("newmtl %s\nKd %.3f %.3f %.3f\n\n" % ((n,) + tuple(x / 255 for x in c)))
        with open(os.path.join(A, name + ".obj"), "w") as h:
            h.write("mtllib %s.mtl\n" % name)
            for p in s.v: h.write("v %.4f %.4f %.4f\n" % p)
            for part in parts or [None]:
                if part: h.write("o %s\n" % part)
                cur = None
                for q, m, t in s.f:
                    if part and q != part: continue
                    if m != cur: h.write("usemtl %s\n" % m); cur = m
                    h.write("f %d %d %d\n" % tuple(i + 1 for i in t))
        print(name, len(s.v), "corners", len(s.f), "triangles")
        if name in FAR_CELL:                                  # the same thing for a distance: corners that lie close together become one, so nothing opens up
            c = FAR_CELL[name]; k = lambda p: tuple(math.floor(x / c + .5) for x in p); sm = {}
            for p in s.v: z = sm.setdefault(k(p), [0, 0, 0, 0]); [z.__setitem__(i, z[i] + p[i]) for i in range(3)]; z[3] += 1
            at = {q: i for i, q in enumerate(sm)}; o = M(s.mats); o.v = [tuple(z[i] / z[3] for i in range(3)) for z in sm.values()]; seen = {}
            for q, m, t in s.f:
                u = tuple(at[k(s.v[i])] for i in t)
                if len(set(u)) == 3: r = u.index(min(u)); seen.setdefault(u[r:] + u[:r], (q, m, u))
            o.f = list(seen.values()); o.name_far = True; o.write_plain(name + "_f")
    def write_plain(s, name):
        use = sorted({i for f in s.f for i in f[2]}); at = {o: n for n, o in enumerate(use)}
        with open(os.path.join(A, name + ".mtl"), "w") as h: [h.write("newmtl %s\nKd %.3f %.3f %.3f\n\n" % ((n,) + tuple(x / 255 for x in c))) for n, c in s.mats.items()]
        with open(os.path.join(A, name + ".obj"), "w") as h:
            h.write("mtllib %s.mtl\n" % name); [h.write("v %.4f %.4f %.4f\n" % s.v[i]) for i in use]; cur = None
            for q, m, t in s.f:
                if m != cur: h.write("usemtl %s\n" % m); cur = m
                h.write("f %d %d %d\n" % tuple(at[i] + 1 for i in t))
        print("   from afar", len(use), "corners", len(s.f), "triangles")

def kart(name="kart", lite=False):                            # lite: for karts further off
    k = M(dict(hull=(205, 205, 214), accent=(240, 240, 240), dark=(34, 34, 42), seat=(62, 60, 74), metal=(196, 200, 212), tire=(38, 38, 44), wall=(58, 58, 66), hub=(226, 228, 236), plate=(250, 250, 250), glove=(238, 238, 240), visor=(40, 52, 84), glint=(130, 180, 230), lamp=(255, 70, 50)))
    W = dict(wheel_fl=(-.255, .095, .30), wheel_fr=(.255, .095, .30), wheel_rl=(-.265, .115, -.27), wheel_rr=(.265, .115, -.27))
    if lite:
        k.loft("hull", "hull", [(.50, .09, .05, .05, .07, .10), (.40, .165, .10, .045, .09, .15), (.08, .13, .09, .05, .13, .20)])
        for sx in (-1, 1): k.box("hull", "hull", sx * .205, .11, -.02, .055, .065, .19, .8, .8)
        k.box("hull", "hull", 0, .18, -.30, .15, .09, .11, .7, .8); k.box("accent", "accent", 0, .375, -.40, .26, .014, .07); k.box("accent", "accent", 0, .075, .505, .19, .016, .035)
        for sx in (-1, 1): k.box("trim", "dark", sx * .13, .30, -.39, .014, .07, .02)
        k.box("trim", "dark", 0, .055, -.02, .20, .014, .36); k.box("trim", "metal", 0, .135, -.44, .085, .03, .04)
    else:
        k.loft("hull", "hull", [(.50, .09, .05, .05, .07, .10), (.42, .165, .10, .045, .09, .145), (.20, .15, .10, .05, .12, .215), (.08, .13, .09, .05, .13, .20)])
        for sx in (-1, 1): k.loft("hull", "hull", [(.17, .035, .015, .05, .08, .10), (.10, .06, .04, .045, .10, .165), (-.14, .06, .045, .045, .11, .185), (-.20, .045, .03, .06, .10, .15)], sx * .205)
        k.loft("hull", "hull", [(-.20, .15, .10, .09, .19, .27), (-.33, .145, .09, .09, .18, .25), (-.41, .11, .06, .11, .16, .20)])
        k.loft("accent", "accent", [(.485, .035, .033, .09, .098, .110), (.42, .05, .048, .12, .14, .152), (.20, .05, .048, .19, .21, .222)])
        k.box("accent", "accent", 0, .375, -.40, .26, .013, .068); k.box("accent", "accent", 0, .075, .505, .19, .016, .035)
        for sx in (-1, 1): k.box("trim", "dark", sx * .262, .372, -.405, .010, .052, .085); k.box("trim", "dark", sx * .13, .30, -.39, .014, .07, .02)
        k.box("trim", "dark", 0, .055, -.02, .20, .014, .36); k.box("trim", "seat", 0, .235, -.185, .115, .10, .03, .8); k.box("trim", "dark", 0, .155, -.43, .10, .045, .035)
        for sx in (-1, 1): k.turned("trim", [(-.50, .030), (-.40, .026)], 6, 'z', (sx * .062, .135, 0), lambda i, q: "dark" if i == -1 else "metal")
        for sx in (-1, 1): k.box("trim", "lamp", sx * .115, .20, -.415, .022, .017, .01)
        k.box("trim", "dark", 0, .265, .10, .075, .010, .03); k.box("trim", "dark", 0, .10, .30, .235, .012, .014); k.box("trim", "dark", 0, .115, -.27, .24, .014, .016)
    k.loft("suit", "hull", [(.0, .09, .07, .16, .24, .30), (-.06, .125, .085, .15, .31, .375), (-.16, .115, .08, .15, .30, .365)])
    for sx in (-1, 1) if not lite else (): k.prim("suit", [(sx * .105, .345, -.12), (sx * .150, .32, -.12), (sx * .150, .28, -.06), (sx * .105, .30, -.06), (sx * .055, .295, .075), (sx * .085, .285, .075), (sx * .085, .255, .085), (sx * .055, .26, .085)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], "hull"); k.box("trim", "glove", sx * .072, .275, .092, .022, .022, .022) if not lite else None
    hc = (0, .475, -.09); R = .118
    if lite: k.turned("helmet", [(-.09, .08), (.0, R), (.10, R * .5)], 6, 'y', hc, lambda i, q: None if i == -1 else "hull")
    else: k.turned("helmet", [(-.095, .070), (-.045, R * .97), (.02, R), (.075, R * .78), (.112, R * .32), (.118, 0)], 9, 'y', hc, lambda i, q: None if i == -1 else "hull", math.pi / 9)
    k.prim("trim", [(x * R * 1.02, hc[1] + y, hc[2] + z * R * 1.02) for y in (-.03, .03) for x, z in ((-.86, .52), (-.32, .98), (.32, .98), (.86, .52))] + [(0, hc[1], hc[2])], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6)], ["visor", "glint", "visor"]) if not lite else None
    if lite: ring = [(math.sin(a) * (R + .006), math.cos(a) * (R + .006)) for a in (.5, -.6, -1.7)]
    else: ring = [(math.sin(a) * (R + .006), math.cos(a) * (R + .006)) for a in [math.radians(d) for d in (38, 5, -30, -65, -100)]]
    vs = []
    for z, y in ring: vs += [(-.026, hc[1] + y, hc[2] + z), (.026, hc[1] + y, hc[2] + z)]
    b = len(vs); vs.append((0, hc[1], hc[2])); k.prim("accent", vs, [(i * 2, i * 2 + 1, i * 2 + 3, i * 2 + 2) for i in range(len(ring) - 1)], "accent")
    for n, (x, y, z) in W.items():
        front = n[6] == "f"; r, w = (.095, .052) if front else (.115, .066); s = 1 if x > 0 else -1; N = 6 if lite else 8
        k.turned(n, [(-s * w, r * .93), (s * w * .75, r), (s * w, r * .8)] if not lite else [(-s * w, r), (s * w, r)], N, 'x', (x, y, z), lambda i, q: ("tire" if q % 2 else "wall") if i == 0 else "tire" if i == 1 else "wall" if i == -2 else None)
        if not lite: k.prim(n, [(x + s * (w + .004), y + r * .56 * math.cos(t), z + r * .56 * math.sin(t)) for t in [i * math.pi / 2 for i in range(4)]] + [(x, y, z)], [(0, 1, 2, 3)], "hub")
    parts = ["hull", "accent", "trim", "suit", "helmet"] + list(W); k.write(name, parts)
    with open(os.path.join(A, name + ".rig"), "w") as f:
        for p in parts[:5]: f.write("part %s parent %s pivot 0 0 0\n" % (p, "-1" if p == "hull" else "hull"))
        for n, c in W.items(): f.write("part %s parent hull pivot %.3f %.3f %.3f\n" % ((n,) + c))

def items():                                                  # what is carried, thrown or flown, and the parcels they come in
    def quads(m, pts, t, a, b=None):                          # a flat piece seen from both sides
        n = len(pts); m.prim(None, list(pts) + [tuple(p[i] + t[i] for i in range(3)) for p in pts], [tuple(range(n)), tuple(range(n, 2 * n))], [b or a, a])
    c = M(dict(red=(236, 62, 72), red2=(178, 32, 58), yel=(255, 216, 74), top=(206, 216, 228), top2=(150, 160, 182), foam=(255, 255, 255)))      # fizz can: lies along Z, its open end at -Z
    c.turned(None, [(-.36, .13), (-.32, .17), (-.10, .17), (.10, .17), (.32, .17), (.36, .13)], 8, 'z', (0, 0, 0), lambda i, q: "foam" if i == -1 else "top" if i == -2 else ("top", "red", "yel", "red", "top2")[i] if q % 2 else ("top2", "red2", "yel", "red2", "top")[i]); c.write("can")
    c = M(dict(jam=(150, 16, 44), jam2=(196, 32, 60), glass=(206, 230, 234), glass2=(150, 184, 196), hi=(255, 255, 255), lab=(255, 246, 222), lab2=(226, 206, 180), berry=(226, 44, 56), leaf=(84, 160, 70), lid=(236, 196, 92), lid2=(186, 138, 58), dark=(92, 8, 30)))      # jam jar, tipped over: lies along X, mouth at +X; the jam has run to the lower side
    S = lambda i, q: math.cos((q + .5) * math.tau / 8)
    c.turned(None, [(-.36, .15), (-.31, .21), (-.15, .215), (.10, .215), (.17, .21), (.25, .155), (.27, .185), (.34, .185)], 8, 'x', (0, .215, 0), lambda i, q: "glass2" if i == -1 else "dark" if i == -2 else ("lab" if S(i, q) > -.2 else "lab2") if i == 2 else ("glass" if q % 2 else "glass2") if i >= 5 else ("hi" if i < 4 and S(i, q) > .8 else "glass" if S(i, q) > .5 else "jam2" if S(i, q) > -.2 else "jam"))
    c.turned(None, [(0, .20), (.07, .20)], 8, 'y', (.52, .0, .30), lambda i, q: "lid2" if i < 0 else "lid" if q % 2 else "lid2"); c.turned(None, [(.071, .14), (.072, .14)], 8, 'y', (.52, .0, .30), lambda i, q: None if i == -1 else "lid"); c.write("jar")
    p = M(dict(a=(255, 255, 255), b=(214, 226, 240), c=(176, 194, 222), heart=(236, 74, 84)))                                                   # paper plane, nose at +Z, 1.1 m long
    for sx in (-1, 1):
        quads(p, [(0, .02, .60), (sx * .46, .10, -.46), (sx * .05, .02, -.42)], (0, .008, 0), "a", "b"); quads(p, [(0, .02, .60), (sx * .05, .02, -.42), (0, -.20, -.40)], (sx * .006, 0, 0), "c", "c")
        quads(p, [(sx * .20, .066, -.16), (sx * .29, .08, -.32), (sx * .17, .055, -.32)], (0, .02, 0), "heart")
    p.write("glider")
    b = M(dict(a=(236, 96, 92), b=(60, 180, 190), a2=(196, 62, 76), b2=(38, 134, 158), rod=(200, 212, 226), tip=(255, 232, 170)))                # umbrella, open: its middle at 0, the dome toward +Y
    N = 8; R = [(0, .34), (.42, .25), (.72, .02)]; rim = lambda k, r: (r * math.cos(k * math.tau / N), r * math.sin(k * math.tau / N))
    for k in range(N):
        for i in range(2):
            (r0, y0), (r1, y1) = R[i], R[i + 1]; q = [(rim(k, r0)[0], y0, rim(k, r0)[1]), (rim(k, r1)[0], y1, rim(k, r1)[1]), (rim(k + 1, r1)[0], y1, rim(k + 1, r1)[1]), (rim(k + 1, r0)[0], y0, rim(k + 1, r0)[1])]; q = q[:3] if i == 0 else q; quads(b, q, (0, .012, 0), "ab"[k & 1], ("a2", "b2")[k & 1])
    b.box(None, "rod", 0, -.10, 0, .018, .44, .018); b.box(None, "tip", 0, .38, 0, .03, .05, .03, .3, .3); b.write("brolly")
    b = M(dict(a=(40, 54, 104), b=(30, 38, 78), w=(255, 255, 255), w2=(208, 218, 236), k=(70, 66, 78), eye=(255, 255, 255), t=(70, 146, 184), t2=(46, 98, 150)))    # magpie without its wings, 1.2 m from beak to tail, flying toward +Z
    b.turned(None, [(-.26, .04), (-.12, .115), (.06, .13), (.20, .085), (.27, .10), (.35, .085), (.42, .03)], 6, 'z', (0, 0, 0), lambda i, q: "w" if 1 <= i <= 2 and q in (3, 4, 5) else "w2" if i == 0 and q in (3, 4, 5) else "a" if q % 2 else "b", 0.0); b.box(None, "k", 0, .0, .47, .022, .02, .07, .6, .6)
    quads(b, [(-.05, .02, -.22), (.05, .02, -.22), (.11, .04, -.62), (0, .04, -.78), (-.11, .04, -.62)], (0, .014, 0), "t", "t2"); [b.box(None, "eye", sx * .075, .045, .33, .012, .018, .018) for sx in (-1, 1)]; b.write("magpie")
    b = M(dict(a=(40, 54, 104), t=(70, 146, 184), w=(255, 255, 255), b=(30, 38, 78)))                                                            # one wing, toward +X from the shoulder
    quads(b, [(0, 0, .12), (.30, 0, .16), (.28, 0, -.14), (0, 0, -.10)], (0, .012, 0), "a", "b"); quads(b, [(.30, 0, .16), (.62, 0, .04), (.58, 0, -.12), (.28, 0, -.14)], (0, .012, 0), "w"); quads(b, [(.62, 0, .04), (.74, 0, -.12), (.58, 0, -.12)], (0, .012, 0), "t"); b.write("wing")
    b = M(dict(box=(222, 172, 112), box2=(186, 134, 84), top=(244, 204, 146), rib=(236, 74, 76), rib2=(184, 44, 62), str=(250, 248, 240)))      # a parcel tied with red ribbon; it hangs from a balloon
    a, y, c = .27, .22, .05
    for d in range(4):
        X = lambda u, h, w=a: [(u, h, w), (w, h, -u), (-u, h, -w), (-w, h, u)][d]
        for u0, u1, mm in ((-a, -c, "box"), (-c, c, "rib"), (c, a, "box")): b.prim(None, [X(u0, -y), X(u1, -y), X(u1, y), X(u0, y), (0, 0, 0)], [(0, 1, 2, 3)], mm + ("2" if d in (2, 3) else ""))
        b.prim(None, [X(-a, y), X(-c, y), X(-c, y, c), X(-a, y, c), (0, 0, 0)], [(0, 1, 2, 3)], "top"); b.prim(None, [X(-c, y), X(c, y), X(c, y, c), X(-c, y, c), (0, 0, 0)], [(0, 1, 2, 3)], "rib")
    b.prim(None, [(-c, y, -c), (c, y, -c), (c, y, c), (-c, y, c), (0, 0, 0)], [(0, 1, 2, 3)], "rib"); b.prim(None, [(-a, -y, -a), (a, -y, -a), (a, -y, a), (-a, -y, a), (0, 0, 0)], [(0, 1, 2, 3)], "box2")
    for sx in (-1, 1): b.prim(None, [(0, .23, 0), (sx * .15, .33, .03), (sx * .16, .25, -.06), (0, .22, -.06)], [(0, 1, 2), (0, 2, 3), (0, 1, 3), (1, 2, 3)], "rib")
    b.box(None, "str", 0, .50, 0, .010, .26, .010); b.write("parcel")
    b = M(dict(a=(255, 214, 74), b=(255, 214, 74), lit=(255, 250, 235))); pr = [(-.36, .05), (-.24, .19), (.02, .30), (.20, .24), (.32, 0)]    # its balloon, coloured by the row
    b.turned(None, pr, 7, 'y', (0, 0, 0), lambda i, q: "lit" if i == 2 and q == 2 else "a"); b.write("balloon")

def items2():                                                 # the second set: a steam engine, a bowling ball, a cherry bomb, a firework rocket, an air horn, ice
    m = M(dict(g=(58, 158, 104), g2=(34, 112, 84), g3=(116, 206, 134), r=(228, 66, 72), r2=(162, 38, 66), y=(255, 212, 92), y2=(214, 142, 56), k=(58, 62, 92), k2=(38, 40, 64), w=(206, 216, 232), glow=(255, 158, 50), lit=(255, 246, 200), floor=(118, 92, 84)))      # steam engine, nose to +Z, its cab open at the back; 1.7 m long
    N = 8; m.box(None, [None, "r2", "r2", "r", "r2", "r"], 0, .23, -.06, .25, .05, .70)
    m.turned(None, [(-.20, .215), (.50, .215)], N, 'z', (0, .50, 0), lambda i, k: None if i < 0 else "g3" if k in (1, 2) else "g" if k in (0, 3) else "g2")
    m.turned(None, [(.505, .236), (.68, .236)], N, 'z', (0, .50, 0), lambda i, k: "k2" if i == -1 else "k" if i == -2 else "k" if k in (1, 2) else "k2")
    m.turned(None, [(.10, .232), (.16, .232)], N, 'z', (0, .50, 0), lambda i, k: "y2" if i < 0 or k > 3 else "y")
    m.turned(None, [(.75, .075), (.94, .065)], 6, 'y', (0, 0, .59), lambda i, k: None if i < 0 else "k" if k % 2 else "k2"); m.turned(None, [(.945, .12), (1.03, .13)], 6, 'y', (0, 0, .59), lambda i, k: "k2" if i == -2 else "y2" if i < 0 else "y")
    m.turned(None, [(.72, .11), (.80, .10), (.87, .04)], 6, 'y', (0, 0, -.04), lambda i, k: None if i == -1 else "lit" if i < 0 else "y" if k % 2 else "y2"); m.box(None, [None, "lit", "y2", "y", "lit", "y"], 0, .50, .72, .08, .08, .035)
    for sx in (-1, 1):                                        # the cab: open at the back, a window on each side
        m.box(None, ["g2", "y", "g2", "g", "g2", "g"], sx * .30, .45, -.50, .03, .17, .26); m.box(None, "g2", sx * .30, .775, -.27, .03, .15, .03); m.box(None, "g2", sx * .30, .775, -.73, .03, .15, .03); m.box(None, "k2", sx * .16, .23, -.80, .055, .045, .035)
    m.box(None, [None, None, "g", "g2", "g2", "g2"], 0, .60, -.225, .265, .31, .02); m.box(None, [None, "y2", "glow", None, None, None], 0, .46, -.27, .11, .09, .02); m.box(None, [None, "floor", None, None, None, None], 0, .285, -.50, .26, .004, .24)
    m.prim(None, [(-.38, .93, -.84), (.38, .93, -.84), (.38, .93, -.16), (-.38, .93, -.16), (-.38, .97, -.84), (.38, .97, -.84), (.38, .97, -.16), (-.38, .97, -.16), (-.18, 1.05, -.84), (.18, 1.05, -.84), (.18, 1.05, -.16), (-.18, 1.05, -.16)], [(0, 1, 2, 3), (0, 3, 7, 4), (1, 2, 6, 5), (4, 7, 11, 8), (5, 6, 10, 9), (8, 9, 10, 11), (0, 1, 5, 9, 8, 4), (3, 2, 6, 10, 11, 7)], ["r2", "r2", "r2", "r", "r", "r", "r2", "r2"])
    m.prim(None, [(-.27, .05, .66), (.27, .05, .66), (.27, .27, .66), (-.27, .27, .66), (0, .05, .92), (0, .22, .74)], [(0, 1, 2, 3), (0, 1, 4), (0, 4, 5, 3), (1, 2, 5, 4), (2, 3, 5)], ["r2", "r2", "r2", "r", "y"]); m.write("loco")
    m = M(dict(k=(66, 72, 104), k2=(44, 46, 72), w=(214, 222, 236), r=(228, 66, 72)))                                                        # one of its wheels, radius .19, seen from both sides
    m.turned(None, [(-.03, .19), (.03, .19)], 8, 'x', (0, 0, 0), lambda i, k: "w" if i < 0 else "k" if k % 2 else "k2"); [m.box(None, ["r", "r", "r", "r", "r", "r"], 0, 0, 0, .042, a, b) for a, b in ((.15, .032), (.032, .15))]; m.write("locow")
    b = M(dict(a=(108, 116, 255), b=(72, 72, 220), hi=(214, 230, 255), k=(24, 18, 56)))                                      # bowling ball, radius .5
    N = 9; pr = [(-.5, 0), (-.40, .30), (-.15, .477), (.15, .477), (.40, .30), (.5, 0)]
    b.turned(None, pr, N, 'y', (0, 0, 0), lambda i, k: "b" if i < 0 else "hi" if (i, k) in ((3, 2), (1, 6)) else "a" if (k + i * 2) % 9 in (2, 3, 5, 8) else "b")
    for x, z in ((-.12, .12), (.14, .10), (0, -.14)): b.turned(None, [(.38, .085), (.478, .085)], 6, 'y', (x, 0, z), lambda i, k: "k")
    b.write("bowl")
    b = M(dict(a=(244, 72, 84), b=(206, 38, 66), c=(148, 24, 60), hi=(255, 210, 196), st=(150, 108, 72), lf=(96, 192, 84), lf2=(52, 130, 66)))      # cherry bomb, radius .45, its stem a burning fuse
    pr = [(-.42, .14), (-.26, .36), (.02, .45), (.27, .37), (.38, .18), (.32, .05)]
    b.turned(None, pr, 8, 'y', (0, 0, 0), lambda i, k: "c" if i < 0 else "hi" if (i, k) in ((2, 2), (2, 6)) else ("c", "b", "a", "a", "c")[i] if k % 2 else ("c", "c", "b", "a", "c")[i])
    b.box(None, "st", 0, .47, 0, .034, .15, .034); b.box(None, "st", .05, .65, 0, .085, .034, .034)
    b.prim(None, [(0, .40, 0), (-.20, .52, .14), (-.44, .50, .06), (-.24, .44, -.10), (-.22, .49, 0)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4), (0, 1, 2, 3)], ["lf", "lf", "lf2", "lf2", "lf2"]); b.write("cherry")
    b = M(dict(w=(255, 255, 255), v=(196, 208, 230), r=(236, 66, 80), r2=(180, 36, 64), y=(255, 218, 82), y2=(236, 152, 48), s=(74, 88, 146), st=(206, 156, 100)))                 # firework rocket, nose to +Z, 1.5 m long with its stick
    b.turned(None, [(-.34, .15), (-.12, .15), (.10, .15), (.32, .15)], 8, 'z', (0, 0, 0), lambda i, k: "s" if i == -1 else None if i < 0 else (("r", "r2") if (k // 2 + i) % 2 else ("w", "v"))[k > 3])
    b.turned(None, [(.32, .23), (.72, 0)], 8, 'z', (0, 0, 0), lambda i, k: "y2" if i < 0 else "y" if k < 4 else "y2"); b.box(None, "st", 0, -.18, -.40, .025, .025, .62); b.write("fwork")
    b = M(dict(b=(66, 164, 226), b2=(36, 108, 178), w=(250, 252, 255), w2=(206, 218, 236), y=(255, 212, 80), k=(74, 84, 118), r=(238, 72, 78), r2=(178, 38, 66), i=(96, 20, 50)))      # air horn: a can of pressed air with a trumpet, its mouth to +Z
    b.turned(None, [(0, .13), (.12, .13), (.28, .13), (.40, .13), (.46, .07)], 8, 'y', (0, 0, 0), lambda i, k: "k" if i < 0 else ("k" if i == 3 else "w" if i == 1 and k % 4 else "y" if i == 1 else "b" if k < 5 else "b2")); b.box(None, "k", 0, .52, 0, .05, .06, .07)
    b.turned(None, [(.04, .05), (.30, .09), (.46, .17), (.56, .27)], 8, 'z', (0, .56, 0), lambda i, k: "i" if i == -2 else None if i < 0 else "r" if k in (0, 1, 2, 3) else "r2"); b.write("airhorn")
    b = M(dict(a=(226, 250, 255), b=(176, 230, 255), c=(136, 204, 255), hi=(255, 255, 255)))                                                    # a ring of ice round a frozen kart
    for k in range(9):
        a = k * math.tau / 9 + .2; r = .50 + .09 * (k % 2); h = (.62, .36, .48)[k % 3]; x, z = math.sin(a) * r * .78, math.cos(a) * r * 1.12; o = .20 * h; w = .13 + .03 * (k % 2)
        tx, tz = x * (1 + o), z * (1 + o); B = [(x + math.cos(a + q) * w, -.02, z + math.sin(a + q) * w) for q in (.4, 2.0, 3.5, 5.1)]; b.prim(None, B + [(tx, h, tz)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], ["a", "b", "c", "hi"])
    b.write("icering")

def marks():                                                  # landmarks: what tells you where on a circuit you are
    def quad(m, p, c, back=None):                             # one flat face, seen from the side its corners turn round to; back: the colour of the other side
        n = len(p); cc = [sum(q[i] for q in p) / n for i in range(3)]; ux = [p[1][i] - p[0][i] for i in range(3)]; vx = [p[2][i] - p[0][i] for i in range(3)]; nn = (ux[1] * vx[2] - ux[2] * vx[1], ux[2] * vx[0] - ux[0] * vx[2], ux[0] * vx[1] - ux[1] * vx[0])
        m.prim(None, list(p) + [tuple(cc[i] - nn[i] for i in range(3))], [tuple(range(n))], c)
        if back: m.prim(None, list(p) + [tuple(cc[i] + nn[i] for i in range(3))], [tuple(range(n))], back)
    # a sandcastle as big as a house, its gate over the beach road
    c = M(dict(cap=(232, 70, 62), a=(244, 214, 150), b=(222, 184, 120), t=(255, 234, 184), d=(150, 108, 76), shell=(255, 176, 160)))      # one tower; the colour of its roof is chosen when it is placed
    c.turned(None, [(-1, 3.4), (4.6, 2.7), (4.9, 3.1), (6.0, 3.1)], 8, 'y', (0, 0, 0), lambda i, q: ("a" if q % 2 else "b") if i == 0 else "t" if i == 1 or i == -2 else "a", .39)
    for k in range(8): a = .39 + k * math.tau / 8 + math.tau / 16; c.box(None, "t" if k % 2 else "a", math.cos(a) * 2.6, 6.35, math.sin(a) * 2.6, .5, .4, .5)
    c.turned(None, [(6, 1.5), (8.6, 1.3)], 6, 'y', (0, 0, 0), lambda i, q: None if i < 0 else "a" if q % 2 else "b"); c.turned(None, [(8.6, 1.9), (11.4, 0)], 6, 'y', (0, 0, 0), lambda i, q: None if i < 0 else "cap")
    [c.box(None, "d", 0, 2.6, z * 2.95, .45, .8, .12) for z in (-1, 1)]; [c.box(None, "shell", 1.4, 5.4, z * 2.6, .4, .4, .2) for z in (-1, 1)]; c.write("tower")
    c = M(dict(cap=(48, 130, 196), a=(244, 214, 150), b=(222, 184, 120), t=(255, 234, 184), pole=(250, 246, 236)))                                                      # the wall between two towers, with a flag
    c.box(None, ["b", "t", "b", "a", "b", "a"], 0, 5.9, 0, 6.8, .9, 1.5)
    for i in range(7): c.box(None, [None] + ["t" if i % 2 else "a"] * 5, -5.7 + i * 1.9, 7.15, 0, .55, .35, 1.46)
    c.box(None, "pole", 0, 9.0, 0, .08, 1.6, .08); [quad(c, [(0, 10.5, z), (2.1, 10.0, z), (0, 9.4, z)] if z < 0 else [(0, 9.4, z), (2.1, 10.0, z), (0, 10.5, z)], "cap") for z in (-.02, .02)]
    c.write("wallgate")
    # a beach hut on short legs, its gable to +Z; the first colour is chosen when it is placed
    h = M(dict(a=(255, 120, 110), white=(252, 250, 244), roof=(96, 110, 150), roof2=(74, 86, 126), door=(70, 84, 124), leg=(150, 112, 80)))
    h.box(None, ["leg", "leg", "leg", "leg", "leg", "leg"], 0, .15, 0, .95, .15, 1.2); h.box(None, ["a", "a", "a", "a", "a", "a"], 0, 1.4, 0, 1.0, 1.1, 1.2)
    for z in (-1.2, 1.2): quad(h, [(-1.0, 2.5, z), (1.0, 2.5, z), (0, 3.5, z)] if z > 0 else [(1.0, 2.5, z), (-1.0, 2.5, z), (0, 3.5, z)], "a")
    for sx in (-1, 1): h.prim(None, [(sx * 1.25, 2.28, -1.45), (sx * 1.25, 2.28, 1.45), (0, 3.62, 1.45), (0, 3.62, -1.45), (0, 2.2, 0)], [(0, 1, 2, 3)], "roof" if sx > 0 else "roof2")
    for x in (-.78, -.26, .26, .78): h.box(None, "white", x, 1.4, 1.205, .10, 1.1, .02)
    h.box(None, "door", 0, 1.15, 1.23, .30, .8, .02); h.write("hut", two=("roof", "roof2"))
    # one pair of ribs of something very large, with its piece of the spine over the road
    b = M(dict(a=(250, 236, 210), b=(236, 214, 186), c=(255, 222, 196)))
    for sx in (-1, 1):
        P = [(.2, 7.4, .60), (4.0, 7.0, .54), (6.9, 4.6, .44), (7.2, 1.8, .34), (6.5, -1.5, .22)]
        for k in range(4):
            (x0, y0, r0), (x1, y1, r1) = P[k], P[k + 1]; vs = []
            for j, (x, y, r) in enumerate(((x0, y0, r0), (x1, y1, r1))):
                A, B = P[max(0, k + j - 1)], P[min(4, k + j + 1)]; dx, dy = B[0] - A[0], B[1] - A[1]; l = math.hypot(dx, dy); nx, ny = -dy / l, dx / l; vs += [(sx * (x + nx * r * e), y + ny * r * e, r * g + (k + j) * .22) for e, g in ((1, 0), (0, 1.2), (-1, 0), (0, -1.2))]
            b.prim(None, vs, [(q, (q + 1) % 4, 4 + (q + 1) % 4, 4 + q) for q in range(4)], ["a", "c", "c", "a"] if k < 2 else ["a", "b", "c", "b"])
    b.box(None, ["c", "a", "b", "b", "b", "b"], 0, 7.6, 0, .70, .60, 1.9, .6, .8); b.box(None, "b", 0, 8.6, -.3, .18, .7, .6, .3, .4); b.write("rib")
    # its skull, looking toward +Z, by the road
    k = M(dict(a=(250, 238, 212), b=(218, 198, 170), c=(160, 134, 122), hole=(54, 34, 42), glow=(255, 150, 50)))
    k.prim(None, [(-1.9, 1.0, -2.2), (1.9, 1.0, -2.2), (1.5, 3.4, -2.0), (-1.5, 3.4, -2.0), (-2.0, 1.2, .6), (2.0, 1.2, .6), (1.6, 3.5, .4), (-1.6, 3.5, .4)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["b", "a", "c", "a", "a", "b"])
    k.prim(None, [(-1.5, 1.1, .6), (1.5, 1.1, .6), (1.2, 2.7, .5), (-1.2, 2.7, .5), (-.9, 1.0, 4.4), (.9, 1.0, 4.4), (.7, 1.9, 4.2), (-.7, 1.9, 4.2)], [(4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["a", "c", "b", "a", "b"])
    k.prim(None, [(-1.3, -.2, .2), (1.3, -.2, .2), (1.3, .5, .2), (-1.3, .5, .2), (-.8, -.4, 4.0), (.8, -.4, 4.0), (.8, .2, 4.0), (-.8, .2, 4.0)], [(4, 5, 6, 7), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["b", "c", "b", "c"])
    for sx in (-1, 1):
        k.box(None, "hole", sx * 1.72, 2.5, -.3, .22, .42, .52); k.box(None, "glow", sx * 1.88, 2.5, -.3, .10, .22, .26); k.box(None, "hole", sx * .5, 1.95, 3.9, .16, .14, .3)
        k.prim(None, [(sx * 1.2, 3.2, -1.8), (sx * 1.7, 3.0, -1.0), (sx * 1.3, 3.4, -.8), (sx * 3.0, 5.4, -3.4)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], ["b", "a", "b"])
        for q in range(4): z = 1.5 + q * .8; x = 1.38 - q * .14; k.prim(None, [(sx * x, 1.1, z), (sx * x, 1.1, z + .4), (sx * (x - .25), 1.1, z + .2), (sx * (x - .05), .45, z + .2)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "a")
    k.write("skull")
    # hot springs: shelves of pale stone, each with a pool of turquoise water
    p = M(dict(w=(70, 214, 214), w2=(120, 236, 226), lip=(255, 250, 226), a=(246, 222, 150), b=(224, 176, 96), c=(200, 134, 74)))
    for x, y, z, r, n, ph in ((0, 3.4, 0, 2.6, 8, .2), (2.8, 2.2, 1.6, 2.3, 8, .5), (-2.4, 1.6, 2.4, 2.4, 8, .1), (.8, .8, 4.2, 2.5, 8, .3)):
        p.turned(None, [(y - 3.4, r + 1.1), (y - .25, r + .12), (y, r + .22), (y, r - .2)], n, 'y', (x, 0, z), lambda i, q: "w" if i == -2 else None if i < 0 else ("a", "b", "a", "c")[q % 4] if i == 0 else "lip", ph)
        p.prim(None, [(x + math.cos(a) * r * .5, y + .03, z + math.sin(a) * r * .5 - .2) for a in (0, 1.4, 2.6, 4.2, 5.2)] + [(x, y - 1, z)], [(0, 1, 2, 3, 4)], "w2")
    p.write("spring")
    # a stone head taller than the road is wide, its eyes and mouth lit from inside
    g = M(dict(a=(136, 118, 122), b=(110, 92, 102), c=(78, 64, 78), top=(168, 150, 146), eye=(255, 176, 60), hot=(255, 226, 130), moss=(150, 96, 70)))
    g.box(None, ["c", "top", "b", "a", "a", "b"], 0, 2.6, 0, 1.7, 2.9, 1.5, .86, .82); g.box(None, ["c", "top", "b", "b", "a", "b"], 0, 4.4, 1.25, 1.6, .38, .5, .96, .8); g.box(None, ["c", "top", "a", "a", "a", "b"], 0, 3.05, 1.55, .42, 1.1, .5, .5, .4)
    for sx in (-1, 1): g.box(None, "eye", sx * .85, 3.62, 1.26, .42, .30, .16); g.box(None, "hot", sx * .85, 3.62, 1.36, .20, .16, .10); g.box(None, ["c", "top", "b", "b", "a", "b"], sx * 1.85, 3.2, 0, .26, 1.3, .5, .7, .7)
    g.box(None, "eye", 0, 1.35, 1.42, .95, .22, .14); [g.box(None, "b", x, 1.35, 1.55, .10, .26, .06) for x in (-.5, 0, .5)]; g.box(None, ["c", "top", "b", "a", "a", "b"], 0, 5.9, 0, 1.9, .42, 1.6, .8, .8); g.write("idol")
def library():                                                # the Great Library: everything on a desk, as large as a mouse sees it
    def ring(m, prof, n, c, mt, ph=0.0): m.turned(None, prof, n, 'y', c, mt, ph)
    g = M(dict(yel=(255, 204, 66), yel2=(226, 158, 44), wood=(244, 214, 166), lead=(70, 66, 82), band=(206, 214, 226), rub=(244, 130, 140), page=(255, 250, 232), page2=(222, 210, 186), ink=(46, 48, 84), red=(212, 60, 62)))      # start: two pencils with a page between them
    for sx in (-1, 1):
        g.turned(None, [(-1, .55), (7.2, .55), (8.6, .16), (9.1, 0)], 6, 'y', (sx * 6.6, 0, 0), lambda i, q: None if i < 0 else ("yel" if q % 2 else "yel2") if i == 0 else "wood" if i == 1 else "lead")
        for y in (4.6, 7.0): g.box(None, "red", sx * 5.9, y, 0, .5, .10, .16)
    g.box(None, ["page2", "page", "page2", "page", "page", "page2"], 0, 5.8, 0, 5.8, 1.4, .10); g.squares(5.4, 4.75, 1.4, .10)
    for z in (-.10, .10): g.prim(None, [(-5.4, 6.55, z), (5.4, 6.55, z), (5.4, 6.80, z), (-5.4, 6.80, z), (0, 5, 0)], [(0, 1, 2, 3)], "red")
    g.write("gate_lib")
    c = M(dict(a=(240, 150, 72), b=(206, 108, 52), c=(252, 190, 116), w=(255, 244, 226), pink=(244, 150, 150), eye=(196, 236, 90), pup=(30, 30, 40), nose=(214, 92, 96)))      # a cat, from the shoulders up, looking toward +Z; its chin is at 0
    c.turned(None, [(-3.4, 2.2), (-2.4, 3.4), (0, 3.9), (1.9, 3.1), (2.9, 1.2)], 8, 'z', (0, 2.6, 0), lambda i, q: "a" if i < 0 else ("b" if q % 2 and i == 1 else "a" if q in (4, 5, 6, 7) else "c") if i < 3 else "a", .39)
    c.box(None, "w", 0, 1.5, 3.0, 1.5, .95, .75, .7, .6); c.box(None, "nose", 0, 2.35, 3.55, .38, .22, .2, .9, .7); c.box(None, "pup", 0, 1.35, 3.72, .9, .06, .06)
    for sx in (-1, 1):
        c.box(None, "eye", sx * 1.62, 3.35, 2.55, .72, .52, .40, .8, .8); c.box(None, "pup", sx * 1.58, 3.35, 2.93, .20, .46, .08)
        c.prim(None, [(sx * .9, 5.6, .6), (sx * 3.1, 4.6, .4), (sx * 2.0, 5.0, -.9), (sx * 2.7, 8.2, -.2)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], ["pink", "a", "b"]); c.box(None, "b", sx * .7, 5.55, 1.6, .16, .12, .9)
        for q in range(2): c.prim(None, [(sx * 1.4, 1.6 + q * .4, 3.1), (sx * 1.4, 1.72 + q * .4, 3.1), (sx * 5.0, 1.2 + q * .9, 3.3), (sx * 1.4, 1.6, 2.5)], [(0, 1, 2)], "w"); c.prim(None, [(sx * 1.4, 1.6 + q * .4, 3.1), (sx * 1.4, 1.72 + q * .4, 3.1), (sx * 5.0, 1.2 + q * .9, 3.3), (sx * 1.4, 1.6, 3.9)], [(0, 1, 2)], "w")
    c.box(None, ["b", "a", "a", "a", "a", "a"], 0, -4.0, -2.0, 4.0, 4.0, 2.6, .7, .8); c.box(None, "w", 0, -3.6, .7, 1.7, 3.2, .5, .7, .5); c.write("cat")
    p = M(dict(a=(244, 152, 70), a2=(222, 124, 54), b=(178, 86, 44), w=(255, 248, 234), w2=(236, 214, 190), gap=(120, 72, 66), claw=(74, 60, 72), pink=(244, 150, 150)))      # its paw: the middle of the foot at 0, toes toward -X, the leg goes back along +X and up
    for q, (z, x, r) in enumerate(((-1.05, -.75, .40), (-.36, -1.15, .46), (.36, -1.15, .46), (1.05, -.75, .40))):      # four toes, each a soft step with a flat top, a claw in front; a dark cleft between
        p.prim(None, [(x - .55, 0, z - r * .8), (x - .55, 0, z + r * .8), (.4, 0, z + r), (.4, 0, z - r), (x - .75, .55, z - r * .7), (x - .75, .55, z + r * .7), (.4, .75, z + r), (.4, .75, z - r), (x - .30, 1.05, z - r * .6), (x - .30, 1.05, z + r * .6), (.4, 1.45, z + r * .8), (.4, 1.45, z - r * .8)],
          [(0, 1, 5, 4), (4, 5, 9, 8), (8, 9, 10, 11), (0, 4, 7, 3), (4, 8, 11, 7), (1, 5, 6, 2), (5, 9, 10, 6), (0, 1, 2, 3)], ["w", "w", "w", "w2", "w", "w2", "w", "pink"])
        p.prim(None, [(x - .70, .42, z - .10), (x - .70, .42, z + .10), (x - .66, .20, z), (x - 1.12, .10, z)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "claw")
    for z, x in ((-.72, -.70), (0, -1.05), (.72, -.70)): p.box(None, "gap", x + .55, .62, z, .75, .60, .05)
    p.prim(None, [(.2, .1, -1.35), (.2, .1, 1.35), (.2, 1.5, 1.05), (.2, 1.5, -1.05), (1.9, .3, -1.15), (1.9, .3, 1.15), (1.9, 2.2, .95), (1.9, 2.2, -.95)], [(0, 1, 2, 3), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["w2", "w2", "w2", "w", "w"])      # the white sock
    for x0, x1 in ((1.9, 3.0), (3.0, 3.7), (3.7, 5.0), (5.0, 5.7), (5.7, 7.2), (7.2, 7.9), (7.9, 9.6)):
        f = lambda x: ((x - 1.9) * .33 + .3, (x - 1.9) * .36 + 2.2, 1.0 + (x - 1.9) * .05); (l0, h0, w0), (l1, h1, w1) = f(x0), f(x1); st = round((x1 - x0) * 10) == 7
        p.prim(None, [(x0, l0, -w0), (x0, l0, w0), (x0, h0, w0 * .8), (x0, h0, -w0 * .8), (x1, l1, -w1), (x1, l1, w1), (x1, h1, w1 * .8), (x1, h1, -w1 * .8)], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["b"] * 4 if st else ["b", "a2", "a", "a"])
    p.write("paw")
    l = M(dict(brass=(236, 186, 84), brass2=(184, 130, 54), green=(56, 158, 112), green2=(36, 116, 92), glow=(255, 246, 196), base=(90, 58, 48)))      # a reading lamp: its shade lies across Z
    ring(l, [(-.5, 2.6), (.3, 2.6), (.7, 1.6)], 8, (0, 0, 0), lambda i, q: "base" if i == 0 else "brass" if i > 0 or i == -2 else None); l.box(None, ["brass2", "brass", "brass2", "brass", "brass", "brass2"], 0, 5.4, 0, .28, 5.0, .28)
    l.prim(None, [(-1.1, 11.6, -3.6), (-1.1, 11.6, 3.6), (1.1, 11.6, 3.6), (1.1, 11.6, -3.6), (-2.5, 9.0, -4.0), (-2.5, 9.0, 4.0), (2.5, 9.0, 4.0), (2.5, 9.0, -4.0)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["green", "glow", "green", "green2", "green", "green2"]); l.box(None, "brass", 0, 11.8, 0, .5, .25, 3.0, .7, .9); l.box(None, "glow", 0, 8.9, 0, .5, .4, 2.8); l.write("lamp")
    o = M(dict(sea=(72, 146, 178), sea2=(56, 120, 160), land=(224, 190, 112), land2=(148, 172, 96), cap=(246, 240, 222), stand=(150, 92, 60)))      # a globe, 4 m from the middle to its edge; it turns
    import random; R = random.Random(5); pr = [(-4, 0), (-3.2, 2.4), (-1.3, 3.8), (1.3, 3.8), (3.2, 2.4), (4, 0)]; L = {(1, 1), (1, 2), (2, 1), (2, 2), (2, 3), (3, 2), (2, 6), (1, 6), (3, 6), (3, 7), (2, 7), (1, 9)}
    ring(o, pr, 10, (0, 0, 0), lambda i, q: "cap" if i in (0, 4) and q % 2 else ("land" if (i + q) % 2 else "land2") if (i, q) in L else "sea" if q % 2 else "sea2"); o.write("globe")
    o = M(dict(stand=(150, 92, 60), stand2=(116, 68, 50), brass=(236, 186, 84)))      # what it hangs in
    ring(o, [(-5.6, 2.8), (-5.0, 2.8), (-4.6, 1.0), (-4.2, .4)], 8, (0, 0, 0), lambda i, q: "stand" if q % 2 else "stand2")
    P = [(math.cos(math.radians(a)) * 4.5, math.sin(math.radians(a)) * 4.5) for a in range(-90, 91, 36)]
    for (x0, y0), (x1, y1) in zip(P, P[1:]): o.prim(None, [(x0 * e, y0 * e, z) for e, z in ((1, -.35), (1, .35), (.94, 0))] + [(x1 * e, y1 * e, z) for e, z in ((1, -.35), (1, .35), (.94, 0))], [(0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], "brass")
    o.write("globestand")
    k = M(dict(gl=(66, 72, 132), gl2=(44, 48, 100), hi=(150, 164, 226), cap=(236, 186, 84), ink=(28, 28, 62), q=(255, 252, 244), q2=(206, 216, 236), rib=(190, 160, 110)))      # an ink bottle and a goose feather
    k.box(None, ["gl2", "gl", "gl2", "gl", "gl", "gl2"], 0, 1.4, 0, 2.0, 1.8, 2.0, .9, .9); k.box(None, "hi", -1.2, 1.8, 1.92, .22, .9, .06); ring(k, [(3.2, 1.0), (3.9, 1.0), (4.0, .7)], 8, (0, 0, 0), lambda i, q: "ink" if i == -2 else None if i < 0 else "cap")
    for z in (-.03, .03): fc = [(0, 1, 2, 3, 4)]; k.prim(None, [(.3, 4.4, z), (2.6, 7.4, z), (5.4, 12.6, z), (3.4, 10.4, z), (.9, 6.8, z), (0, 0, -z * 60)], fc, "q" if z > 0 else "q2")
    k.prim(None, [(0, 3.4, .06), (.25, 3.3, .06), (5.0, 12.0, .06), (0, 5, -3)], [(0, 1, 2)], "rib"); k.prim(None, [(0, 3.4, -.06), (.25, 3.3, -.06), (5.0, 12.0, -.06), (0, 5, 3)], [(0, 1, 2)], "rib"); k.write("inkpot")
    b = M(dict(a=(178, 58, 62), a2=(134, 40, 54), b=(60, 116, 156), b2=(42, 84, 124), c=(82, 148, 96), c2=(58, 112, 80), d=(222, 172, 76), d2=(176, 126, 56), pg=(250, 240, 214), pg2=(224, 208, 176), gold=(250, 214, 120)))      # a heap of books, each turned a little
    y = -.4
    for col, h, w, dd, yaw in (("a", 1.5, 4.2, 3.0, .12), ("b", 1.1, 3.8, 2.8, -.22), ("c", 1.3, 3.6, 2.6, .35), ("d", .9, 3.0, 2.2, -.08), ("a", 1.0, 2.7, 2.0, .5)):
        ca, sa = math.cos(yaw), math.sin(yaw); T = lambda x, yy, z: (x * ca + z * sa, yy, -x * sa + z * ca)
        for (hx, hz, y0, y1, ox, mm) in ((w, dd, y, y + .16, 0, [col] * 6), (w - .22, dd - .22, y + .16, y + h - .16, .12, ["pg", "pg", "pg2", "pg", "pg", "pg2"]), (w, dd, y + h - .16, y + h, 0, [col + "2", col, col, col, col, col]), (.12, dd, y, y + h, -w, [col] * 6)):
            vs = [T(ox + sx * hx, yy, sz * hz) for yy in (y0, y1) for sx, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; b.prim(None, vs, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], mm)
        y += h
    b.write("books")
def dam():
    g = M(dict(con=(206, 204, 194), con2=(172, 170, 166), top=(232, 230, 218), org=(240, 120, 40), wht=(250, 250, 246), dk=(66, 74, 92), lamp=(255, 226, 130), stl=(96, 116, 140)))      # start: two gate towers with the hoist between them
    for sx in (-1, 1):
        g.box(None, ["con2", "top", "con2", "con", "con", "con2"], sx * 7.6, 2.6, 0, 1.3, 3.8, 1.6, .88, .88); g.box(None, ["con2", "top", "con", "con", "con", "con2"], sx * 7.6, 6.75, 0, 1.45, .35, 1.75); g.box(None, ["org", "org", "org", "org", "org", "org"], sx * 7.6, 8.0, 0, 1.0, .9, 1.2, .55, .8); g.box(None, "lamp", sx * 7.6, 9.1, 0, .22, .25, .22)
        [g.box(None, "dk", sx * 7.6, 4.4, z * 1.46, .45, .7, .16) for z in (-1, 1)]
    g.box(None, ["stl", "wht", "stl", "stl", "stl", "stl"], 0, 6.2, 0, 6.4, .22, .5)
    g.box(None, "wht", 0, 5.25, 0, 5.75, .75, .10); g.squares(5.6, 4.6, 1.3, .10)
    g.write("gate_dam")
    h = M(dict(wall=(226, 208, 176), wall2=(190, 168, 144), roof=(74, 128, 122), roof2=(52, 100, 104), win=(96, 156, 184), win2=(170, 214, 226), sill=(250, 240, 216), door=(196, 92, 60), base=(150, 146, 144)))      # the turbine hall; its front looks toward +Z
    h.box(None, ["base", "base", "base", "base", "base", "base"], 0, .4, 0, 15.4, .8, 5.4); h.box(None, ["wall", "wall", "wall2", "wall", "wall", "wall2"], 0, 4.4, 0, 15, 3.6, 5)
    h.prim(None, [(-15.6, 7.9, 5.6), (15.6, 7.9, 5.6), (15.6, 7.9, -5.6), (-15.6, 7.9, -5.6), (-15.6, 11.2, 0), (15.6, 11.2, 0)], [(0, 1, 5, 4), (2, 3, 4, 5), (3, 0, 4), (1, 2, 5)], ["roof", "roof2", "wall2", "wall2"])
    for i in range(6):
        x = -12.5 + i * 5; h.prim(None, [(x + a, y, 5.05) for a, y in ((-1.3, 2.2), (1.3, 2.2), (1.3, 5.4), (.8, 6.4), (0, 6.8), (-.8, 6.4), (-1.3, 5.4))] + [(x, 4, 0)], [(0, 1, 2, 3, 4, 5, 6)], "win" if i not in (2, 3) else "door"); h.box(None, "sill", x, 2.05, 5.1, 1.6, .15, .16)
        if i not in (2, 3): h.prim(None, [(x - 1.0, 3.2, 5.1), (x - .3, 3.2, 5.1), (x + .8, 5.6, 5.1), (x + .1, 5.6, 5.1), (x, 4, 0)], [(0, 1, 2, 3)], "win2"); h.box(None, "sill", x, 4.3, 5.1, .08, 2.2, .06)
        if i % 2 == 0: h.box(None, ["roof2", "roof", "roof2", "roof2", "roof", "roof2"], x + 2.5, 10.8, 0, .9, 1.0, .9, .8, .8)
    h.write("hall")
    r = M(dict(hub=(236, 178, 84), hub2=(196, 132, 60), bl=(224, 232, 238), bl2=(134, 156, 180), base=(176, 172, 164), base2=(140, 136, 134)))      # an old turbine wheel on a plinth; it turns
    r.turned(None, [(0, 3.0), (.9, 3.0), (.9, 1.2)], 8, 'y', (0, 0, 0), lambda i, q: None if i < 0 else ("base" if q % 2 else "base2") if i == 0 else "base"); r.turned(None, [(.9, 1.1), (3.4, 1.0), (4.6, .3)], 6, 'y', (0, 0, 0), lambda i, q: None if i < 0 else "hub" if q % 2 else "hub2")
    for q in range(6):
        a = q * math.tau / 6; P = lambda rr, da, y: (math.cos(a + da) * rr, y, math.sin(a + da) * rr); A, B, C, D = P(.95, -.42, 1.5), P(.95, .42, 3.0), P(3.0, .24, 2.75), P(3.0, -.24, 1.85)
        for T in ((A, D, C), (A, C, B)): r.prim(None, list(T) + [P(1.8, .6, -2)], [(0, 1, 2)], "bl2"); r.prim(None, list(T) + [P(1.8, -.6, 7)], [(0, 1, 2)], "bl")
    r.write("runner")
    t = M(dict(con=(214, 210, 200), con2=(176, 172, 170), top=(238, 234, 222), roof=(74, 128, 122), roof2=(52, 100, 104), win=(80, 98, 124), rail=(240, 120, 40)))      # the tower in the lake where the water goes in
    t.turned(None, [(-4, 2.4), (6.4, 2.2), (6.7, 2.9), (7.4, 2.9), (7.4, 2.0), (10.0, 1.9), (10.0, 2.7), (12.6, 0)], 8, 'y', (0, 0, 0), lambda i, q: None if i < 0 else "roof" if i == 6 and q % 2 else "roof2" if i == 6 else "rail" if i == 2 else "top" if i == 3 else "win" if i == 4 and q % 2 else "con" if q % 2 else "con2"); t.write("intake")
    l = M(dict(bark=(150, 98, 62), bark2=(116, 72, 52), hi=(182, 126, 80), end=(240, 204, 146), ring=(200, 150, 98)))      # a floating log, across the way
    l.turned(None, [(-1.9, .55), (1.9, .60)], 8, 'x', (0, 0, 0), lambda i, q: "end" if i < 0 else ("bark", "hi", "bark", "bark2")[q % 4]); [l.turned(None, [(sx * 1.92 - .01, .28), (sx * 1.92 + .01, .28)], 6, 'x', (0, 0, 0), lambda i, q: "ring") for sx in (-1, 1)]; l.box(None, "bark2", .8, .62, .1, .16, .28, .16); l.write("logm")
def farm():                                                   # what lives in a valley: a cow, a length of fence
    c = M(dict(w=(250, 246, 236), w2=(214, 208, 210), k=(64, 54, 66), pink=(240, 160, 158), horn=(232, 214, 170), eye=(30, 28, 40)))      # a cow looking toward +Z; feet at 0
    side = lambda f: [f, "w", "w", "w", "w", "w"]
    for z0, z1, l, r, t in ((-1.25, -.65, "k", "w", "w"), (-.65, .05, "w", "k", "k"), (.05, .55, "k", "w", "k"), (.55, 1.05, "w", "w", "w")):
        c.prim(None, [(-.52, .85, z0), (.52, .85, z0), (.46, 1.85, z0), (-.46, 1.85, z0), (-.52, .85, z1), (.52, .85, z1), (.46, 1.85, z1), (-.46, 1.85, z1)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], [l if z0 < -1 else None, "w2" if z1 > 1 else None, "w2", r, t, l])
    for x in (-.33, .33):
        for z in (-1.02, .82): c.box(None, "w2" if x > 0 else "w", x, .47, z, .13, .47, .13); c.box(None, "k", x, .07, z, .15, .07, .15)
    c.box(None, ["k", "k", "w", "k", "k", "k"], 0, 1.85, 1.35, .30, .34, .40, .85, .8); c.box(None, "pink", 0, 1.62, 1.80, .24, .17, .14, .85, .8); c.box(None, "pink", 0, .80, -.55, .24, .14, .24)
    for sx in (-1, 1): c.box(None, "k", sx * .46, 2.0, 1.15, .20, .08, .08); c.prim(None, [(sx * .18, 2.15, 1.1), (sx * .30, 2.15, 1.2), (sx * .30, 2.12, 1.0), (sx * .40, 2.55, 1.15)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "horn")
    c.box(None, "k", 0, 1.35, -1.32, .05, .45, .05); c.write("cow")
    f = M(dict(a=(250, 246, 236), b=(206, 196, 196)))      # 4.6 m of white fence along Z
    for z in (-2.2, 0): f.box(None, ["b", "a", "a", "a", "a", "a"], 0, .6, z, .11, .75, .11, .8, .8)
    for y in (.45, .95): f.box(None, ["b", "a", None, "a", None, "a"], .02, y, 0, .05, .10, 2.3)
    f.write("fence")
def city():
    def quad(m, p, c): n = len(p); cc = [sum(q[i] for q in p) / n for i in range(3)]; ux = [p[1][i] - p[0][i] for i in range(3)]; vx = [p[2][i] - p[0][i] for i in range(3)]; nn = (ux[1] * vx[2] - ux[2] * vx[1], ux[2] * vx[0] - ux[0] * vx[2], ux[0] * vx[1] - ux[1] * vx[0]); m.prim(None, list(p) + [tuple(cc[i] - nn[i] for i in range(3))], [tuple(range(n))], c)
    g = M(dict(iron=(74, 70, 104), iron2=(56, 52, 84), wht=(250, 246, 236), dk=(46, 42, 72), a=(255, 206, 90), b=(255, 110, 110), c=(104, 214, 226)))      # start: two aerials with lanterns strung between them
    for sx in (-1, 1): g.box(None, "iron", sx * 6.9, 4.0, 0, .32, 4.6, .32, .5, .5); g.box(None, "iron2", sx * 6.9, 7.6, 0, 1.1, .10, .10); g.box(None, "iron2", sx * 6.9, 8.2, 0, .7, .10, .10); g.box(None, "b", sx * 6.9, 8.9, 0, .22, .25, .22)
    g.box(None, "wht", 0, 5.8, 0, 6.5, .86, .12); g.squares(6.4, 5.0, 1.6, .12)
    for i in range(7): x = -5.4 + i * 1.8; g.box(None, "abc"[i % 3], x, 4.45 - .35 * (1 - (x / 5.4) ** 2), 0, .24, .30, .24, .7, .7)
    g.write("gate_roof")
    t = M(dict(st=(248, 190, 156), st2=(204, 140, 136), top=(255, 216, 176), roof=(74, 110, 130), roof2=(54, 82, 110), face=(255, 240, 190), hand=(60, 44, 66), win=(255, 206, 110), rim=(120, 74, 88)))      # a clock tower, 40 m from the street
    t.box(None, ["st2", "top", "st2", "st", "st", "st2"], 0, 13, 0, 4.0, 13, 4.0, .92, .92); t.box(None, ["st2", "top", "top", "top", "top", "top"], 0, 26.4, 0, 4.3, .5, 4.3); t.box(None, ["st2", "top", "st2", "st", "st", "st2"], 0, 30, 0, 3.7, 3.2, 3.7); t.box(None, ["st2", "top", "top", "top", "top", "top"], 0, 33.6, 0, 4.2, .4, 4.2)
    t.prim(None, [(-4, 34, -4), (4, 34, -4), (4, 34, 4), (-4, 34, 4), (0, 42, 0)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], ["roof2", "roof", "roof", "roof2"]); t.box(None, "win", 0, 42.4, 0, .25, .6, .25)
    for a in range(4):
        ca, sa = [(1, 0), (0, 1), (-1, 0), (0, -1)][a]; P = lambda x, y, z: (x * ca + z * sa, y, -x * sa + z * ca)
        quad(t, [P(math.cos(k * math.tau / 8 + .39) * 2.7, 30 + math.sin(k * math.tau / 8 + .39) * 2.7, 3.76) for k in range(8)], "face"); quad(t, [P(-.16, 30, 3.84), P(.16, 30, 3.84), P(.16, 32.2, 3.84), P(-.16, 32.2, 3.84)], "hand"); quad(t, [P(0, 29.85, 3.84), P(1.5, 30.6, 3.84), P(1.4, 30.95, 3.84), P(-.1, 30.2, 3.84)], "hand")
        for y in (6, 12, 18): quad(t, [P(-.7, y, 4.02 - y * .008), P(.7, y, 4.02 - y * .008), P(.7, y + 3, 3.98 - y * .008), P(-.7, y + 3, 3.98 - y * .008)], "win")
    t.write("clock")
    b = M(dict(a=(250, 196, 96), b=(240, 110, 96), c=(255, 232, 170), fin=(108, 92, 170), gon=(74, 62, 110), win=(255, 226, 140)))      # an airship, nose to +Z
    b.turned(None, [(-6.4, .5), (-4.4, 1.7), (-1.0, 2.5), (2.6, 2.3), (5.2, 1.3), (6.4, .3)], 10, 'z', (0, 0, 0), lambda i, q: "c" if i < 0 else "b" if q in (0, 5) else "a" if i != 2 or q % 2 else "c"); b.box(None, ["gon", "gon", "gon", "win", "win", "gon"], 0, -2.7, .6, .6, .5, 1.5)
    for sx, sy in ((1, 0), (-1, 0), (0, 1), (0, -1)): b.box(None, "fin", sx * 1.9, sy * 1.9, -5.2, .12 + abs(sx) * 1.2, .12 + abs(sy) * 1.2, .9)
    b.write("blimp")
    w = M(dict(y=(255, 206, 72), o=(244, 116, 72), rim=(255, 246, 214), rim2=(216, 78, 96), leg=(66, 60, 92), back=(92, 80, 116), beam=(136, 116, 150)))      # a billboard with a hole to jump through, 26 m wide; rays spread from the hole. Origin: the middle of the lower edge of the hole
    N = 16; SQ = lambda v: math.copysign(abs(v) ** .72, v); hole = [(SQ(math.cos(k * math.tau / N)) * 7.4, 4.2 + SQ(math.sin(k * math.tau / N)) * 5.2) for k in range(N)]
    def out(k): c, s = math.cos(k * math.tau / N), math.sin(k * math.tau / N); m = min(13 / max(abs(c), 1e-6), 8.6 / max(abs(s), 1e-6)); return (c * m, 4.2 + s * m)
    for k in range(N):
        a, bb = hole[k], hole[(k + 1) % N]; c, d = out(k + 1), out(k); F = [(d[0], d[1], 0), (c[0], c[1], 0), (bb[0], bb[1], 0), (a[0], a[1], 0)]
        w.prim(None, F + [(0, 4.2, 9)], [(0, 1, 2, 3)], "y" if k % 2 else "o"); w.prim(None, [(p[0], p[1], .4) for p in F] + [(0, 4.2, -9)], [(0, 1, 2, 3)], "back")
        w.prim(None, [(a[0], a[1], -.3), (bb[0], bb[1], -.3), (bb[0], bb[1], .7), (a[0], a[1], .7), (a[0] * 1.6, 4.2 + (a[1] - 4.2) * 1.6, 0)], [(0, 1, 2, 3)], "rim" if k % 2 else "rim2")
    w.write("board"); w = M(w.mats)
    for sx in (-1, 1): w.box(None, "leg", sx * 9.5, -16, .5, .5, 12, .5)
    for sx in (-1, 1):                                        # its back: a frame of beams, with struts across the corners
        w.box(None, "leg", sx * 9.5, 4.2, .92, .42, 8.4, .32); w.box(None, "beam", sx * 12.6, 4.2, .90, .32, 8.5, .24)
        for y0, y1 in ((-4.0, 1.4), (7.0, 12.4)): w.prim(None, [(sx * 9.7, y0 - .3, z) for z in (.70, 1.06)] + [(sx * 9.7, y0 + .3, z) for z in (.70, 1.06)] + [(sx * 12.5, y1 - .3, z) for z in (.70, 1.06)] + [(sx * 12.5, y1 + .3, z) for z in (.70, 1.06)], [(0, 4, 6, 2), (1, 5, 7, 3), (0, 1, 5, 4), (2, 3, 7, 6)], "beam")
    for y in (-3.4, 11.8): w.box(None, "beam", 0, y, .86, 12.2, .34, .20)
    w.write("boardback")
    k = M(dict(wood=(170, 112, 88), wood2=(132, 82, 78), hoop=(80, 64, 90), roof=(112, 98, 140), roof2=(84, 72, 116), leg=(66, 56, 84)))      # a water tank on legs
    for x, z in ((-1, -1), (1, -1), (1, 1), (-1, 1)): k.box(None, "leg", x * 1.3, 1.4, z * 1.3, .16, 1.6, .16)
    k.box(None, "leg", 0, 2.9, 0, 2.0, .15, 2.0); k.turned(None, [(3.0, 2.0), (4.0, 2.0), (4.2, 2.0), (6.0, 1.95)], 10, 'y', (0, 0, 0), lambda i, q: "hoop" if i == 1 or i < 0 else "wood" if q % 2 else "wood2"); k.turned(None, [(6.0, 2.3), (7.6, 0)], 10, 'y', (0, 0, 0), lambda i, q: "roof" if q % 2 else "roof2"); k.write("tank")
    m = M(dict(red=(224, 74, 70), red2=(176, 48, 62), cream=(255, 236, 196), win=(255, 222, 130), post=(90, 60, 70), dk=(52, 44, 66), roof=(96, 86, 120)))      # one car of the tram, its length along Z
    m.box(None, ["dk", "dk", "red2", "red", "red", "red2"], 0, .95, 0, 1.35, .65, 4.4); m.box(None, ["cream"] * 6, 0, 1.66, 0, 1.38, .09, 4.43); m.box(None, ["win", "win", "win", "win", "win", "win"], 0, 2.3, 0, 1.28, .6, 4.3); m.box(None, ["roof", "roof", "roof", "roof", "roof", "roof"], 0, 3.1, 0, 1.42, .22, 4.5, .8, .95); m.box(None, "dk", 0, .2, 0, 1.0, .2, 3.9)
    for sx in (-1, 1): [m.box(None, "post", sx * 1.30, 2.3, z, .04, .6, .16) for z in (-4.1, -2.4, -.8, .8, 2.4, 4.1)]
    m.write("tram")
    x = M(dict(lamp=(255, 74, 60), post=(240, 236, 226), post2=(214, 70, 66), dk=(50, 46, 66)))      # the lamps at the crossing; the first colour flashes
    x.box(None, "post", 0, .5, 0, .10, .5, .10); x.box(None, "post2", 0, 1.3, 0, .10, .35, .10); x.box(None, "post", 0, 2.0, 0, .10, .4, .10); x.box(None, "dk", 0, 2.65, 0, .85, .38, .14)
    for sx in (-1, 1): [x.prim(None, [(sx * .42 + math.cos(q * math.tau / 6) * .28, 2.65 + math.sin(q * math.tau / 6) * .28, z) for q in range(6)] + [(0, 2.65, 0)], [tuple(range(6))], "lamp") for z in (-.16, .16)]
    x.write("xing")
def scenery():
    P = dict(post=(208, 212, 222), dark=(40, 42, 52), white=(244, 244, 248), red=(222, 58, 50), beam=(64, 70, 92), gold=(250, 204, 70))
    g = M(P); w = 4.9                                                                     # the arch over the start line: posts, a beam with squares, flags
    for sx in (-1, 1): g.box(None, "post", sx * w, 3.0, 0, .16, 3.0, .16); g.box(None, "red", sx * w, .25, 0, .30, .25, .30, .7, .7); g.box(None, "gold", sx * w, 6.95, 0, .10, .10, .10, .2, .2)
    g.box(None, "beam", 0, 6.15, 0, w + .2, .62, .14)
    g.squares(w, 5.73, .84, .14)
    g.write("gantry")
    s = M(dict(step=(150, 156, 172), side=(104, 110, 130), roof=(222, 62, 54), roof2=(242, 240, 236), post=(210, 214, 222), a=(240, 90, 80), b=(80, 150, 240), c=(250, 214, 80), d=(90, 200, 120), e=(245, 245, 245), skin=(240, 196, 156)))
    import random; R = random.Random(4)                                                   # a stand of people: length along Z, looking toward +X
    s.prim(None, [(0, 0, -4), (0, .8, -4), (-3.2, 2.9, -4), (-3.2, 0, -4), (0, 0, 4), (0, .8, 4), (-3.2, 2.9, 4), (-3.2, 0, 4)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6)], ["side", "side", "side", "step", "side"])
    S0 = s
    for r in range(4):
        if r % 2 == 0: s = M(S0.mats)                                                     # the people: two rows to a file
        x = -.45 - r * .72; y = .8 + (2.1 / 3.2) * -x
        for q in range(11):
            z = -3.6 + q * .72 + R.uniform(-.1, .1)
            if R.random() < .12: continue
            c = R.choice("abcde"); s.prim(None, [(x + .16, y, z - .2), (x + .16, y, z + .2), (x + .10, y + .5, z + .17), (x + .10, y + .5, z - .17), (x - .3, y, z)], [(0, 1, 2, 3)], c); s.prim(None, [(x + .10, y + .5, z - .10), (x + .10, y + .5, z + .10), (x + .08, y + .74, z + .09), (x + .08, y + .74, z - .09), (x - .3, y + .5, z)], [(0, 1, 2, 3)], "skin")
        if r % 2: s.write('crowd%d' % (r // 2 + 1))
    s = S0
    for q in range(8): z0, z1 = -4.2 + q * 1.05, -4.2 + (q + 1) * 1.05; s.prim(None, [(.3, 4.7, z0), (.3, 4.7, z1), (-3.4, 4.2, z1), (-3.4, 4.2, z0), (-1.5, 4.3, (z0 + z1) / 2)], [(0, 1, 2, 3)], "roof" if q & 1 else "roof2")
    s.prim(None, [(.3, 4.7, -4.2), (.3, 4.7, 4.2), (.3, 4.45, 4.2), (.3, 4.45, -4.2), (-1, 4.5, 0)], [(0, 1, 2, 3)], "roof")
    for z in (-3.9, 3.9): s.box(None, "post", -3.1, 3.5, z, .07, .8, .07)
    s.write("stand", two=("roof", "roof2"))
    D = M(dict(a=(214, 118, 72), b=(238, 156, 98), c=(182, 88, 62), top=(246, 190, 130)))                                                                   # a rock arch, in layers
    def rock(prof, cx, cz, n, ph):
        for i in range(len(prof) - 1):
            (y0, r0), (y1, r1) = prof[i], prof[i + 1]; D.turned(None, [(y0, r0), (y1, r1)], n, 'y', (cx, 0, cz), (lambda m: lambda a, q: "top" if a == -2 else m)("abca"[i % 4]), ph)
    rock([(-1, 3.4), (1.6, 2.6), (4.2, 2.0), (6.6, 2.4), (8.4, 2.9), (9.8, 2.2)], -4.6, 0, 7, .3); rock([(-1, 2.9), (2.0, 2.0), (5.0, 1.6), (7.2, 2.1), (8.6, 2.6), (9.4, 1.8)], 4.4, .4, 7, .9)
    for i, (x0, x1, y0, y1, h0, h1) in enumerate(((-3.4, -1.2, 6.9, 7.8, 9.4, 9.9), (-1.2, 1.4, 7.8, 7.6, 9.9, 9.6), (1.4, 3.6, 7.6, 6.6, 9.6, 9.0))): D.prim(None, [(x0, y0, -1.5), (x1, y1, -1.4), (x1, h1, -1.1), (x0, h0, -1.2), (x0, y0, 1.6), (x1, y1, 1.5), (x1, h1, 1.2), (x0, h0, 1.3)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (2, 3, 7, 6)], ["bca"[i], "bca"[i], "c", "top"])
    D.write("arch")
    L = M(dict(log=(158, 104, 66), log2=(132, 84, 56), snow=(248, 251, 255), snow2=(206, 222, 246), stone=(142, 148, 164), glass=(255, 214, 110), door=(196, 62, 52), smoke=(210, 214, 226)))    # the mountain lodge
    L.box(None, "stone", 0, .5, 0, 4.1, .8, 3.1); L.box(None, ["log", "log", "log", "log2", "log", "log2"], 0, 2.4, 0, 3.8, 1.2, 2.8)
    for z in (-2.8, 2.8): L.prim(None, [(-3.8, 3.6, z), (3.8, 3.6, z), (0, 6.6, z), (0, 3, 0)], [(0, 1, 2)], "log2")
    for sx in (-1, 1): L.prim(None, [(0, 7.1, -3.8), (0, 7.1, 3.8), (sx * 5.0, 3.15, 3.8), (sx * 5.0, 3.15, -3.8), (0, 6.6, -3.8), (0, 6.6, 3.8), (sx * 5.0, 2.7, 3.8), (sx * 5.0, 2.7, -3.8)], [(0, 1, 2, 3), (4, 5, 6, 7), (1, 2, 6, 5), (0, 3, 7, 4), (2, 3, 7, 6)], ["snow", "log2", "snow2", "snow2", "snow2"])
    L.box(None, "stone", 1.9, 6.4, -.8, .45, 1.3, .45); L.box(None, "snow", 1.9, 7.8, -.8, .55, .14, .55)
    for z in (-1, 1):
        L.box(None, "door", 0, 1.75, z * 2.85, .55, 1.0, .05)
        for x in (-2.3, 2.3): L.box(None, "glass", x, 2.45, z * 2.85, .6, .5, .05)
        L.box(None, "glass", 0, 4.5, z * 2.85, .6, .45, .05)
    for sx in (-1, 1):
        for z in (-1.4, 1.4): L.box(None, "glass", sx * 3.85, 2.45, z, .05, .5, .6)
    L.write("lodge")
def sequel():                                                 # Tidewater Pier and Ember Isle: arches over the start, landmarks, hazards
    def squares(m, w, y0, h, rows, cols, z, a, b):
        for r in range(rows):
            for q in range(cols): x0, x1 = -w + q * 2 * w / cols, -w + (q + 1) * 2 * w / cols; m.prim(None, [(x0, y0 + r * h, z), (x1, y0 + r * h, z), (x1, y0 + r * h + h, z), (x0, y0 + r * h + h, z), (0, y0 + h, 0)], [(0, 1, 2, 3)], a if (q + r) & 1 else b)
    g = M(dict(mast=(236, 232, 220), wood=(150, 100, 66), wood2=(118, 76, 54), rope=(214, 186, 130), navy=(34, 62, 112), white=(248, 248, 244), red=(226, 66, 58), yel=(250, 208, 76), blu=(60, 130, 210)))
    for sx in (-1, 1):                                        # two ship's masts, a sail between them with the start squares, bunting over it
        g.turned(None, [(-1, .22), (8.6, .13)], 6, 'y', (sx * 5.7, 0, 0), lambda i, q: "mast" if q % 2 else "wood"); g.box(None, "wood2", sx * 5.7, .35, 0, .5, .4, .5, .8, .8); g.box(None, "yel", sx * 5.7, 8.75, 0, .17, .17, .17)
        for y in (4.55, 6.9): g.box(None, "wood", sx * 2.9, y, 0, 2.9, .09, .14)
    g.box(None, "red", 0, 5.72, 0, 5.2, 1.10, .08); g.squares(5.0, 4.72, 1.1, .08)
    for i in range(9): x = -4.8 + i * 1.2; y = 8.2 - 1.0 * (1 - (x / 5.6) ** 2); g.prim(None, [(x - .45, y, 0), (x + .45, y, 0), (x, y - .85, .02), (x, y - .3, -.4)], [(0, 1, 2)], ("yel", "blu", "red")[i % 3]); g.prim(None, [(x - .45, y, .01), (x + .45, y, .01), (x, y - .85, .03), (x, y - .3, .4)], [(0, 1, 2)], ("yel", "blu", "red")[i % 3])
    g.write("gate_pier")
    g = M(dict(a=(74, 60, 70), b=(98, 80, 88), c=(54, 42, 54), top=(130, 106, 108), glow=(255, 150, 50), hot=(255, 214, 110), chain=(150, 140, 146), dark=(36, 30, 40), white=(244, 226, 196)))
    for sx in (-1, 1):                                        # two horns of basalt that lean over the road, a plate on chains between them
        P = [(-1.5, 6.6, 1.5), (1.6, 6.5, 1.25), (4.2, 6.1, 1.0), (6.6, 5.2, .7), (8.4, 3.9, .38), (9.3, 2.9, .05)]; N = 6
        for i in range(len(P) - 1):
            (y0, x0, r0), (y1, x1, r1) = P[i], P[i + 1]; vs = [(sx * (x + r * math.cos(k * math.tau / N)), y, r * math.sin(k * math.tau / N)) for y, x, r in ((y0, x0, r0), (y1, x1, r1)) for k in range(N)]; g.prim(None, vs, [(k, (k + 1) % N, N + (k + 1) % N, N + k) for k in range(N)], [("b", "a", "c", "c", "a", "b")[(k + i) % 6] if i < 4 else "glow" for k in range(N)])
        for y, x in ((2.4, 5.12), (4.9, 4.72)): g.prim(None, [(sx * x, y - .5, -.35), (sx * (x - .06), y + .1, -.05), (sx * (x - .02), y + .7, -.4), (sx * (x + 1), y, .3)], [(0, 1, 2)], "glow"); g.prim(None, [(sx * x, y - .5, .35), (sx * (x - .06), y + .1, .05), (sx * (x - .02), y + .7, .4), (sx * (x + 1), y, -.3)], [(0, 1, 2)], "hot")
        g.box(None, "chain", sx * 2.6, 7.6, 0, .07, 1.2, .07)
    g.box(None, "dark", 0, 5.85, 0, 3.7, .72, .12)
    g.squares(3.5, 5.3, 1.1, .12)
    g.write("gate_ember")
    c = M(dict(leg=(240, 176, 52), leg2=(206, 138, 40), cab=(236, 238, 244), glass=(70, 104, 146), jib=(250, 196, 70), dark=(60, 66, 84), weight=(110, 118, 138)))      # the dock crane: it stands across the pier. X across the road
    for sx in (-1, 1):
        for z in (-1.8, 1.8): c.prim(None, [(sx * 7.6 + a, -4, z + b) for a, b in ((-.28, -.28), (.28, -.28), (.28, .28), (-.28, .28))] + [(sx * 6.9 + a, 10, z * .8 + b) for a, b in ((-.24, -.24), (.24, -.24), (.24, .24), (-.24, .24))], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["leg2", "leg", "leg", "leg2"])
        c.box(None, "leg2", sx * 7.35, 2.6, 0, .16, .2, 1.7); c.box(None, "leg", sx * 6.95, 9.7, 0, .36, .3, 1.80)
    for z in (-1.45, 1.45): c.box(None, "jib", 0, 10.2, z, 12.5, .34, .24)
    for x in (-12.2, -8, -4, 0, 4, 8, 12.2): c.box(None, "leg2", x, 10.2, 0, .14, .16, 1.4)
    c.box(None, ["dark", "cab", "cab", "glass", "cab", "glass"], 5.2, 11.5, 0, 1.3, 1.0, 1.2); c.box(None, "leg", 5.2, 12.65, 0, 1.45, .14, 1.35); c.box(None, "weight", 10.8, 11.1, 0, 1.0, .6, 1.3); c.box(None, "dark", 0, 9.75, 0, .6, .16, 1.0); c.write("crane")
    b = M(dict(a=(226, 74, 62), b=(186, 52, 54), top=(250, 122, 96), frame=(250, 236, 214), hook=(60, 66, 84)))                                                             # its load, hung from a hook; the origin is its middle
    b.box(None, ["b", "top", "a", "b", "a", "b"], 0, 0, 0, 1.55, .85, .95)
    for sx in (-1, 0, 1):
        for z in (-.97, .97): b.box(None, "frame", sx * 1.42, 0, z, .09, .84, .02)
    for sx in (-1, 1):
        for z in (-1, 1): b.prim(None, [(sx * 1.4, .85, z * .8), (sx * 1.4 + .07, .85, z * .8), (.04, 2.6, 0), (-.04, 2.6, 0), (sx * 1.5, .7, z)], [(0, 1, 2, 3)], "hook"); b.prim(None, [(sx * 1.4, .85, z * .8 + .02), (sx * 1.4 + .07, .85, z * .8 + .02), (.04, 2.6, .02), (-.04, 2.6, .02), (0, .7, -z * 3)], [(0, 1, 2, 3)], "hook")
    b.box(None, "hook", 0, 2.7, 0, .2, .2, .2); b.write("load")
    w = M(dict(rim=(250, 250, 246), spoke=(206, 214, 228), hub=(250, 206, 76)))                                                                                             # the big wheel: it turns about Z; radius 9
    N = 12
    for z in (-.55, .55):
        for k in range(N):
            a, e = k * math.tau / N, (k + 1) * math.tau / N; w.prim(None, [(r * math.cos(t), r * math.sin(t), z) for r, t in ((8.75, a), (9.15, a), (9.15, e), (8.75, e))] + [(0, 0, 0)], [(0, 1, 2, 3)], "rim")
            if k % 2 == 0: nx, ny = -math.sin(a) * .09, math.cos(a) * .09; w.prim(None, [(.6 * math.cos(a) + nx, .6 * math.sin(a) + ny, z), (.6 * math.cos(a) - nx, .6 * math.sin(a) - ny, z), (8.8 * math.cos(a) - nx, 8.8 * math.sin(a) - ny, z), (8.8 * math.cos(a) + nx, 8.8 * math.sin(a) + ny, z), (0, 0, 0)], [(0, 1, 2, 3)], "spoke")
    w.turned(None, [(-.8, .7), (.8, .7)], 8, 'z', (0, 0, 0), lambda i, q: "hub"); w.write("wheel", two=("rim", "spoke"))
    f = M(dict(leg=(60, 140, 176), leg2=(44, 108, 148), base=(240, 236, 224), roof=(232, 84, 70), door=(250, 206, 76)))                                                      # what it stands on: the middle of the wheel is 11 above the deck
    for z in (-1.5, 1.5):
        for sx in (-1, 1): f.prim(None, [(sx * 4.6 + a, 0, z * 1.25 + b) for a, b in ((-.3, -.2), (.3, -.2), (.3, .2), (-.3, .2))] + [(sx * .1 + a, 11.2, z + b) for a, b in ((-.2, -.14), (.2, -.14), (.2, .14), (-.2, .14))], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["leg2", "leg", "leg", "leg2"])
        f.box(None, "leg2", 0, 5.2, z * 1.12, 2.5, .16, .12)
    f.box(None, "base", 0, .6, 0, 2.2, .6, 1.4); f.box(None, "roof", 0, 1.4, 0, 2.6, .2, 1.7, .7, .6); f.write("wheelbase")
    q = M(dict(a=(236, 86, 74), b=(74, 158, 214), c=(252, 208, 84), d=(102, 190, 120), roof=(250, 248, 240), dark=(70, 84, 110)))                                            # one of its cabins, four colours by turn
    q.box(None, "a", 0, -.95, 0, .62, .40, .5, .95, .95); q.box(None, "roof", 0, .02, 0, .74, .10, .62, .5, .5); [q.box(None, "dark", sx * .54, -.32, z * .4, .04, .28, .04) for sx in (-1, 1) for z in (-1, 1)]; q.write("cabin")
    h = M(dict(white=(248, 246, 240), red=(222, 64, 56), rail=(84, 96, 124), glass=(255, 236, 150), roof=(200, 52, 50), rock=(134, 140, 156), rock2=(104, 110, 130), door=(66, 104, 140)))      # the lighthouse on its rock
    h.turned(None, [(-4, 7.2), (.2, 5.6), (1.5, 3.4)], 9, 'y', (0, 0, 0), lambda i, k: "rock" if (k + i) % 2 else "rock2", .3)
    for i in range(5): y0, y1 = 1.3 + i * 2.3, 3.6 + i * 2.3; h.turned(None, [(y0, 2.0 - i * .17), (y1, 2.0 - (i + 1) * .17)], 9, 'y', (0, 0, 0), lambda k, j, i=i: None if k < 0 else "red" if i % 2 else "white")
    h.turned(None, [(12.8, 1.7), (13.1, 1.75)], 9, 'y', (0, 0, 0), lambda i, k: "rail"); h.turned(None, [(13.1, .85), (14.7, .85)], 8, 'y', (0, 0, 0), lambda i, k: "glass" if k % 2 else "white"); h.turned(None, [(14.7, 1.2), (15.9, 0)], 8, 'y', (0, 0, 0), lambda i, k: "roof"); h.box(None, "door", 0, 2.2, 2.0, .45, .9, .1); h.write("beacon")
    t = M(dict(hull=(40, 92, 150), hull2=(236, 238, 242), deck=(196, 150, 104), cab=(250, 248, 240), glass=(70, 104, 146), roof=(236, 96, 70), mast=(130, 92, 66)))           # a fishing boat, bow toward +Z
    t.prim(None, [(-1.1, -.5, -2.6), (1.1, -.5, -2.6), (1.2, -.5, .6), (0, -.4, 3.2), (-1.2, -.5, .6), (-1.35, .75, -2.8), (1.35, .75, -2.8), (1.45, .8, .7), (0, 1.25, 3.9), (-1.45, .8, .7)], [(0, 1, 6, 5), (1, 2, 7, 6), (2, 3, 8, 7), (3, 4, 9, 8), (4, 0, 5, 9), (5, 6, 7, 8, 9)], ["hull"] * 5 + ["deck"])
    t.prim(None, [(-1.36, .55, -2.82), (1.36, .55, -2.82), (1.47, .6, .72), (0, 1.02, 3.95), (-1.47, .6, .72), (-1.38, .82, -2.84), (1.38, .82, -2.84), (1.49, .87, .74), (0, 1.32, 4.0), (-1.49, .87, .74)], [(0, 1, 6, 5), (1, 2, 7, 6), (2, 3, 8, 7), (3, 4, 9, 8), (4, 0, 5, 9)], "hull2")
    t.box(None, ["cab", "cab", "glass", "glass", "glass", "glass"], 0, 1.65, -.9, .75, .8, .9, .9, .9); t.box(None, "roof", 0, 2.55, -.9, .95, .10, 1.15); t.box(None, "mast", 0, 3.0, 1.0, .06, 2.0, .06); t.write("boat", two=("hull2",))
    import random; R = random.Random(9); r = M(dict(a=(120, 92, 88), b=(92, 70, 74), c=(70, 52, 62), hot=(255, 140, 44)))                                                      # a boulder with fire in its cracks, radius 1
    pr = [(-1, 0), (-.72, .62), (-.15, .98), (.45, .86), (.88, .42), (1, 0)]; N = 8; vs = [(rr * math.cos(k * math.tau / N) * (j := R.uniform(.86, 1.1)), y * j, rr * math.sin(k * math.tau / N) * j) for y, rr in pr for k in range(N)]; fs = [(i * N + k, i * N + (k + 1) % N, i * N + N + (k + 1) % N, i * N + N + k) for i in range(5) for k in range(N)]
    fs = [f if 0 < f[0] // N < 4 else (f[0], f[2], f[3]) if f[0] // N == 0 else (f[0], f[1], f[2]) for f in fs]; r.prim(None, vs, fs, [("hot" if R.random() < .13 else R.choice("aabbc")) for _ in fs]); r.write("boulder")
# ---- six drivers, each with a kart of their own. Every one is drawn twice: near, and simpler for a distance (lite).
TAU = math.tau
class D(M):
    def loft(s, part, m, secs, x0=0, caps=True): M.loft(s, part, list(m[:5]) * (len(secs) - 1) + [m[-1]] * 2 if isinstance(m, (list, tuple)) else m, secs, x0, caps)      # a list: the five sides, then the ends
    def ball(s, part, m, c, r, n=8, k=4, y0=-1.0, y1=1.0, sq=(1, 1, 1), ph=0.0):      # a round thing, or a slice of one; m: a material or f(ring, side)
        pr = []
        for i in range(k + 1): t = y0 + (y1 - y0) * i / k; a = math.asin(max(-1, min(1, t))) if abs(t) < 1 else math.copysign(math.pi / 2, t); pr.append((math.sin(a), math.cos(a) if abs(t) < .999 else 0))
        b = len(s.v); s.turned(part, [(y * r, q * r) for y, q in pr], n, 'y', (0, 0, 0), (lambda i, q: m(i, q)) if callable(m) else (lambda i, q: m), ph); s.v[b:] = [(c[0] + p[0] * sq[0], c[1] + p[1] * sq[1], c[2] + p[2] * sq[2]) for p in s.v[b:]]
    def tube(s, part, m, pts, rs, n=6, caps=True):            # a bent pipe or limb through the points
        vs = []
        for i, p in enumerate(pts):
            a, b = pts[max(0, i - 1)], pts[min(len(pts) - 1, i + 1)]; d = [b[k] - a[k] for k in range(3)]; l = math.sqrt(sum(x * x for x in d)) or 1; d = [x / l for x in d]; u = (0, 0, 1) if abs(d[1]) > .8 else (0, 1, 0); r = (d[1] * u[2] - d[2] * u[1], d[2] * u[0] - d[0] * u[2], d[0] * u[1] - d[1] * u[0]); q = math.sqrt(sum(x * x for x in r)) or 1; r = [x / q for x in r]; w = (r[1] * d[2] - r[2] * d[1], r[2] * d[0] - r[0] * d[2], r[0] * d[1] - r[1] * d[0])
            vs += [tuple(p[k] + rs[i] * (math.cos(t) * r[k] + math.sin(t) * w[k]) for k in range(3)) for t in [TAU * j / n for j in range(n)]]
        for i in range(len(pts) - 1): f = [(j, (j + 1) % n, n + (j + 1) % n, n + j) for j in range(n)]; s.prim(part, vs[i * n:i * n + 2 * n], f + ([tuple(range(n))] if caps and i == 0 else []) + ([tuple(range(n, 2 * n))] if caps and i == len(pts) - 2 else []), (lambda mm: [mm] * (n + 2))(m[i] if isinstance(m, (list, tuple)) else m))
    def plate(s, part, m, pts, t=(0, .012, 0), m2=None):       # a flat piece with two faces and no edge
        c = tuple(sum(p[k] for p in pts) / len(pts) for k in range(3)); s.prim(part, [tuple(p[k] + t[k] for k in range(3)) for p in pts] + [c], [tuple(range(len(pts)))], m); s.prim(part, [tuple(p[k] - t[k] for k in range(3)) for p in pts] + [c], [tuple(range(len(pts)))], m2 or m)
    def wheel(s, name, c, r, w, tire, wall, hub, n=10, spoke=0, lite=False):
        x, y, z = c; sd = 1 if x > 0 else -1; n = 7 if lite else n; s.turned(name, [(-sd * w, r * .94), (sd * w * .7, r), (sd * w, r * .84)] if not lite else [(-sd * w, r), (sd * w, r)], n, 'x', c, lambda i, q: (tire if (q % 2 or n % 2) else wall) if i == 0 else wall if i == 1 else hub if i == -2 else tire if i == -1 else None)
        if spoke and not lite:
            for k in range(spoke): a = k * TAU / spoke; ca, sa = math.cos(a), math.sin(a); X = x + sd * (w + .003); s.prim(name, [(X, y + r * .78 * ca - r * .10 * sa, z + r * .78 * sa + r * .10 * ca), (X, y + r * .78 * ca + r * .10 * sa, z + r * .78 * sa - r * .10 * ca), (X, y + r * .10 * sa, z - r * .10 * ca), (X, y - r * .10 * sa, z + r * .10 * ca), (x, y, z)], [(0, 1, 2, 3)], wall)
    def far(s, cell, big):                                    # the model again for a distance: corners that lie close together become one, small faces go
        o = D(s.mats); o.key = s.key; at = {}; sm = {}; k = lambda part, p: (part,) + tuple(math.floor(x / (cell if not part.startswith("wheel") else (.03, cell, cell)[n]) + .5) for n, x in enumerate(p))
        ar = lambda P: .5 * math.dist((0, 0, 0), [(P[1][(i + 1) % 3] - P[0][(i + 1) % 3]) * (P[2][(i + 2) % 3] - P[0][(i + 2) % 3]) - (P[1][(i + 2) % 3] - P[0][(i + 2) % 3]) * (P[2][(i + 1) % 3] - P[0][(i + 1) % 3]) for i in range(3)])
        for q, m, t in s.f:
            for i in t: c = sm.setdefault(k(q, s.v[i]), [0, 0, 0, 0, set()]); (None if i in c[4] else (c[4].add(i), [c.__setitem__(j, c[j] + s.v[i][j]) for j in range(3)], c.__setitem__(3, c[3] + 1)))
        for c, z in sm.items(): at[c] = len(o.v); o.v.append(tuple(z[j] / z[3] for j in range(3)))
        seen = {}
        for q, m, t in s.f:
            u = tuple(at[k(q, s.v[i])] for i in t); e = (q,) + tuple(sorted(u))
            if len(set(u)) == 3: w = ar([s.v[i] for i in t]); (seen.__setitem__(e, (w, m, u)) if e not in seen or w > seen[e][0] else None)
        for (q, *_), (w, m, u) in seen.items():
            if ar([o.v[i] for i in u]) > big or q.startswith("wheel"): o.f.append((q, m, u))
        have = {q for q, _, _ in o.f}
        for q, m, t in s.f:                                    # every part keeps at least one face
            if q not in have: have.add(q); b = len(o.v); o.v += [s.v[i] for i in t]; o.f.append((q, m, (b, b + 1, b + 2)))
        return o
    def rig(s, name, W, neck):
        if name.endswith("_l"): s.far(.105, .0020).rig(name[:-2] + "_f", W, neck)
        parts = ["hull", "accent", "trim", "suit", "helmet", "wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr"]; s.write(name, parts)
        with open(os.path.join(A, name + ".rig"), "w") as f:
            for p in parts[:5]: f.write("part %s parent %s pivot %.3f %.3f %.3f\n" % ((p, "-1" if p == "hull" else "hull") + ((neck if p == "helmet" else s.key if p == "accent" else (0, 0, 0)))))
            for n, c in zip(parts[5:], W): f.write("part %s parent hull pivot %.3f %.3f %.3f\n" % ((n,) + c))
    key = (0, 0, 0)
def drivers():
    for lite in (False, True):
        E = "_l" if lite else ""; n8 = 6 if lite else 8; n10 = 7 if lite else 10
        # ROSIE RIVET, mechanic: a cherry hot rod with its engine out in the open. Auburn bun, teal scarf, goggles.
        k = D(dict(red=(222, 40, 44), red2=(168, 24, 44), cream=(255, 232, 190), dark=(38, 36, 48), chrome=(214, 224, 238), chrome2=(142, 156, 184), denim=(58, 96, 160), denim2=(40, 68, 124), skin=(244, 186, 144), hair=(196, 84, 36), hair2=(146, 54, 30), scarf=(48, 178, 172), tire=(40, 38, 46), wall=(250, 240, 220), hub=(214, 224, 238), lamp=(255, 90, 60), glass=(120, 200, 236)))
        W = [(-.27, .085, .37), (.27, .085, .37), (-.285, .145, -.27), (.285, .145, -.27)]
        k.loft("hull", "red", [(.56, .055, .04, .06, .10, .14), (.40, .10, .07, .05, .12, .18), (.12, .15, .11, .05, .13, .19), (-.10, .18, .14, .05, .14, .20)]); k.loft("hull", ["red", "red", "red", "red2", "red"] * 2 + ["red2", "red2"], [(-.10, .18, .16, .05, .15, .22), (-.32, .19, .15, .06, .17, .29), (-.46, .12, .09, .11, .17, .23)])
        k.loft("accent", "cream", [(.545, .022, .02, .12, .135, .148), (.40, .035, .03, .15, .175, .188), (.30, .035, .03, .165, .182, .195)])
        if not lite:
            for sx in (-1, 1): k.plate("accent", "cream", [(sx * .184, .13, -.10), (sx * .196, .20, -.24), (sx * .19, .13, -.36), (sx * .196, .15, -.24)], (sx * .006, 0, 0))
        k.plate("accent", "cream", [(-.040, .305, -.12), (.040, .305, -.12), (.042, .238, -.465), (-.042, .238, -.465)], (0, .010, 0))
        for sx in (-1, 1): k.prim("accent", [(sx * .150, .235, -.22), (sx * .165, .355, -.47), (sx * .150, .20, -.47), (sx * .13, .235, -.22), (sx * .150, .34, -.47), (sx * .125, .20, -.47)], [(0, 1, 2), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4)], ["red", "red2", "cream", "lamp"])
        k.box("trim", "dark", 0, .20, .20, .075, .05, .085); k.box("trim", "chrome2", 0, .265, .20, .055, .025, .075); k.ball("trim", "chrome", (0, .30, .20), .05, 6, 2, -.2, 1)
        for sx in (-1, 1):
            for q in (0, 1, 2) if not lite else (0, 2): z = .265 - q * .065; k.tube("trim", ["chrome2", "chrome"], [(sx * .07, .22, z), (sx * .15, .20, z - .02), (sx * .205, .285 - q * .012, z - .07)], [.016, .017, .021], 5 if not lite else 4)
        k.box("trim", "dark", 0, .045, -.02, .17, .012, .38); k.box("trim", "chrome", 0, .10, .575, .13, .014, .012); k.box("trim", "chrome", 0, .13, -.475, .15, .016, .012)
        for sx in (-1, 1): k.box("trim", "lamp", sx * .085, .205, -.445, .022, .022, .01); k.ball("trim", "chrome", (sx * .10, .185, .47), .032, 6, 2)
        for a, b in ((.37, .20), (-.27, .24)): k.box("trim", "dark", 0, .10 if a > 0 else .145, a, b, .011, .013)
        k.loft("suit", ["denim"] * 5 + ["denim2"] * 2, [(.02, .075, .06, .16, .24, .31), (-.07, .115, .08, .15, .30, .385), (-.17, .11, .075, .15, .30, .37)])
        for sx in (-1, 1): k.tube("suit", ["scarf", "skin"], [(sx * .105, .345, -.09), (sx * .155, .275, -.02), (sx * .075, .275, .105)], [.036, .032, .024], 5 if not lite else 4)
        if not lite: k.box("trim", "dark", 0, .265, .125, .075, .012, .02)
        hc = (0, .485, -.08); k.ball("helmet", lambda i, q: "skin", hc, .10, n8, 3, -.95, .75); k.ball("helmet", lambda i, q: "hair" if (q + i) % 3 else "hair2", (0, .505, -.10), .122, n8, 3, -.55, 1, (1, 1, .95)); k.ball("helmet", lambda i, q: "hair" if q % 2 else "hair2", (0, .655, -.135), .075, n8, 3, -.9, 1)
        k.turned("helmet", [(-.022, .126), (.022, .124)], n10, 'y', (0, .555, -.095), lambda i, q: "scarf" if i == 0 else None); k.plate("helmet", "scarf", [(-.02, .56, -.215), (-.10, .60, -.27), (-.085, .52, -.26)], (0, 0, .008)); k.plate("helmet", "scarf", [(.02, .56, -.215), (.10, .60, -.27), (.085, .52, -.26)], (0, 0, .008))
        if not lite: [k.box("helmet", "glass", sx * .045, .515, .028, .032, .024, .012) for sx in (-1, 1)]; k.box("helmet", "dark", 0, .515, .022, .092, .012, .010)
        for q, (c, r, w) in enumerate(zip(W, (.085, .085, .145, .145), (.036, .036, .078, .078))): k.wheel(("wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr")[q], c, r, w, "tire", "wall", "hub", lite=lite)
        k.rig("dr_rosie" + E, W, (0, .39, -.10))
        # CAPTAIN BRINE: a tug on wheels, with a funnel and fenders. Yellow oilskins, a sou'wester with a long back brim, a white beard.
        k = D(dict(navy=(36, 62, 110), navy2=(26, 44, 84), white=(246, 244, 234), rust=(196, 66, 48), wood=(196, 142, 88), yel=(255, 214, 66), yel2=(226, 160, 40), coat=(232, 158, 36), coat2=(188, 112, 34), ring=(236, 72, 52), black=(34, 34, 44), skin=(238, 168, 130), beard=(250, 250, 252), brass=(240, 188, 84), tire=(38, 38, 46), wall=(70, 72, 86), hub=(240, 188, 84), lamp=(255, 100, 70), fend=(56, 54, 62), rope=(226, 198, 146)))
        W = [(-.27, .10, .31), (.27, .10, .31), (-.29, .115, -.27), (.29, .115, -.27)]
        S = [(.54, .02, .15), (.38, .14, .19), (.10, .205, .225), (-.20, .215, .225), (-.42, .15, .18)]                                                # bow to stern: z, half width at the water, at the rail
        for part, m, y0, y1, a, b in (("hull", "rust", .045, .115, .0, .45), ("hull", ["navy", "navy2"], .115, .225, .45, 1), ("accent", "white", .225, .262, 1.03, 1.06)):
            vs = [];
            for z, w0, w1 in S: vs += [(-(w0 + (w1 - w0) * a), y0 + (.05 if z > .5 else 0), z), ((w0 + (w1 - w0) * a), y0 + (.05 if z > .5 else 0), z), ((w0 + (w1 - w0) * b), y1 + (.05 if z > .5 else .02 if z > .3 else 0), z + (.06 if z > .5 else 0)), (-(w0 + (w1 - w0) * b), y1 + (.05 if z > .5 else .02 if z > .3 else 0), z + (.06 if z > .5 else 0))]
            f = []; ms = []
            for i in range(len(S) - 1): q = i * 4; f += [(q + 1, q + 5, q + 6, q + 2), (q, q + 4, q + 7, q + 3)]; ms += [m if isinstance(m, str) else m[0]] * 2
            f += [(0, 1, 2, 3), (16, 17, 18, 19)]; ms += [m if isinstance(m, str) else m[1]] * 2
            if part == "hull" and y1 > .2: f += [(i * 4 + 2, i * 4 + 6, i * 4 + 7, i * 4 + 3) for i in range(4)]; ms += ["wood"] * 4
            k.prim(part, vs, f, ms)
        k.box("trim", "white", -.0, .275, .16, .10, .06, .06, .85, .7); k.box("trim", "navy", 0, .295, .225, .07, .025, .005); k.tube("trim", ["white", "yel", "black"], [(.135, .21, -.33), (.135, .33, -.335), (.135, .43, -.34), (.135, .50, -.342)], [.052, .050, .049, .056], n8); k.tube("trim", "black", [(.135, .20, .16), (.135, .20, .165)], [.01, .01], 4) if 0 else None
        for sx in (-1, 1):
            for z in (.10, -.06) if not lite else (.02,): k.turned("trim", [(-.022, .055), (.022, .055)], 6, 'x', (sx * .235, .165, z), lambda i, q: "fend" if i < 0 else "black")
        nr = 8 if lite else 12; rr = [(math.sin(TAU * i / nr), math.cos(TAU * i / nr)) for i in range(nr)]
        for i in range(nr): j = (i + 1) % nr; k.prim("accent", [(rr[i][0] * .040 - .04, .245 + rr[i][1] * .040, -.452), (rr[j][0] * .040 - .04, .245 + rr[j][1] * .040, -.452), (rr[j][0] * .092 - .04, .245 + rr[j][1] * .092, -.452), (rr[i][0] * .092 - .04, .245 + rr[i][1] * .092, -.452), (-.04, .245, -.43)], [(0, 1, 2, 3)], "ring" if (i * 4 // nr + (i * 8 // nr) % 2) % 2 or (i * 8 // nr) % 2 else "white")
        k.box("trim", "brass", 0, .125, -.430, .03, .02, .012); [k.box("trim", "lamp", sx * .105, .175, -.425, .02, .02, .012) for sx in (-1, 1)]; [k.box("trim", "black", 0, .10, z, .24, .012, .014) for z in (.31, -.27)]
        k.loft("suit", ["coat2", "coat", "coat", "coat", "coat"] + ["coat2"] * 2, [(.02, .10, .08, .20, .27, .34), (-.07, .155, .10, .19, .31, .415), (-.20, .15, .10, .19, .30, .39)])
        for sx in (-1, 1): k.tube("suit", ["coat", "coat", "skin"], [(sx * .135, .365, -.10), (sx * .185, .295, -.01), (sx * .10, .30, .085), (sx * .075, .31, .11)], [.048, .046, .036, .03], 5 if not lite else 4)
        k.ball("helmet", "skin", (0, .485, -.08), .10, n8, 3, -.9, .8); k.ball("helmet", "beard", (0, .43, -.015), .088, n8, 3, -1, .45, (1.05, 1.0, .85)); k.ball("helmet", lambda i, q: "yel" if i else "yel2", (0, .535, -.09), .112, n8, 3, 0, 1, (1, .95, 1.05))
        vs = [(math.sin(a) * r, y, -.09 - math.cos(a) * rz) for a in [TAU * i / n10 for i in range(n10)] for r, rz, y in ((.108, .115, .548), (.165, .20 if math.cos(a) > .2 else .14, .548 - (.085 if math.cos(a) > .2 else .012 if math.cos(a) > -.5 else -.02)))]; k.prim("helmet", vs, [(i * 2, i * 2 + 1, (i * 2 + 3) % (2 * n10), (i * 2 + 2) % (2 * n10)) for i in range(n10)], ["yel2" if math.cos(TAU * (i + .5) / n10) > .3 else "yel" for i in range(n10)])
        for q, (c, r, w) in enumerate(zip(W, (.10, .10, .115, .115), (.05, .05, .058, .058))): k.wheel(("wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr")[q], c, r, w, "tire", "wall", "hub", lite=lite)
        k.rig("dr_brine" + E, W, (0, .41, -.10))
        # MOSS, a stone giant on a log with sawn rounds for wheels. All shoulders; a small head with a flower growing on it.
        k = D(dict(bark=(150, 98, 62), bark2=(112, 70, 48), cut=(232, 194, 134), ring=(196, 146, 90), stone=(176, 182, 190), stone2=(134, 140, 162), stone3=(212, 216, 216), moss=(134, 204, 62), moss2=(92, 158, 56), mossl=(178, 232, 92), petal=(255, 250, 240), eye=(255, 214, 90), stem=(84, 146, 60), dark=(48, 40, 46), rope=(214, 180, 120), hub=(120, 80, 54), lamp=(255, 110, 70)))
        W = [(-.275, .105, .32), (.275, .105, .32), (-.29, .125, -.28), (.29, .125, -.28)]
        k.turned("hull", [(-.44, .145), (-.20, .165), (.18, .155), (.50, .135)], n8, 'z', (0, .165, 0), lambda i, q: "cut" if i < 0 else ("bark" if (q + i) % 3 else "bark2"), .2)
        for z in (-.443, .503): s_ = -1 if z < 0 else 1; k.turned("hull", [(0, .085), (.002 * s_, .085)], n8, 'z', (0, .165, z), lambda i, q: "ring" if i < 0 else None, .2)
        k.tube("hull", ["bark", "cut"], [(.10, .24, .28), (.20, .33, .33), (.205, .335, .333)], [.045, .032, .031], 5); k.plate("accent", "moss", [(-.10, .318, .30), (.02, .325, .36), (.08, .32, .18), (-.06, .325, .12)], (0, .01, 0)); k.plate("accent", "moss2", [(-.16, .22, -.10), (-.17, .20, .12), (-.12, .29, .10), (-.11, .29, -.06)], (-.008, .01, 0))
        for z in (.09, -.33) if not lite else (): k.turned("trim", [(z - .014, .172), (z + .014, .172)], n8, 'z', (0, .165, 0), lambda i, q: "rope" if i >= 0 else None, .2)
        [k.box("trim", "bark2", 0, y, z, .24, .018, .02) for y, z in ((.105, .32), (.125, -.28))]; [k.box("trim", "lamp", sx * .075, .20, -.45, .018, .018, .01) for sx in (-1, 1)]
        k.loft("suit", ["stone3", "stone", "stone3", "stone", "stone"] * 2 + ["stone2", "stone2"], [(.03, .11, .10, .28, .37, .44), (-.07, .20, .15, .27, .40, .52), (-.21, .18, .13, .27, .39, .49)]); k.loft("suit", ["moss2", "moss", "mossl", "moss", "moss2"] * 2 + ["moss2", "moss2"], [(-.045, .19, .15, .40, .50, .545), (-.17, .205, .155, .36, .46, .535), (-.232, .19, .13, .23, .36, .49)])      # a thick coat of moss over its back, ragged at the hem
        for sx, d in ((-.12, .07), (0, .045), (.12, .085)): k.prim("suit", [(sx - .06, .235, -.236), (sx + .06, .235, -.236), (sx, .235 - d, -.226), (sx - .06, .235, -.21), (sx + .06, .235, -.21), (sx, .235 - d, -.21)], [(0, 1, 2), (3, 4, 5), (0, 2, 5, 3), (1, 2, 5, 4)], "moss")
        for sx in (-1, 1): k.ball("suit", (lambda i, q: "stone3" if i == 2 else "stone" if (q + i) % 2 else "stone2"), (sx * .225, .45, -.09), .082, 6, 3, -1, 1, (1, .95, 1.1), .3); k.box("suit", ["stone2", "stone3", "stone", "stone", "stone", "stone"], sx * .245, .32, .0, .052, .06, .075, .85, .85); k.box("suit", ["stone2", "stone3", "stone", "stone", "stone", "stone"], sx * .17, .33, .13, .06, .042, .05, .85, .85)
        k.box("helmet", ["stone2", "moss", "stone", "stone", "stone", "stone2"], 0, .575, -.055, .098, .07, .085, .82, .82); k.box("helmet", "stone3", 0, .605, .025, .092, .016, .022); [k.box("helmet", "eye", sx * .042, .575, .034, .018, .016, .006) for sx in (-1, 1)]
        k.tube("helmet", "stem", [(.02, .64, -.06), (.035, .71, -.07), (.025, .77, -.075)], [.010, .009, .008], 4)
        for q in range(5): a = q * TAU / 5 + .3; ca, sa = math.cos(a), math.sin(a); k.plate("helmet", "petal", [(.025 + ca * .015, .785 + sa * .015, -.08), (.025 + ca * .055 - sa * .024, .785 + sa * .055 + ca * .024, -.09), (.025 + ca * .072, .785 + sa * .072, -.10), (.025 + ca * .055 + sa * .024, .785 + sa * .055 - ca * .024, -.09)], (0, 0, .004))
        k.ball("helmet", "eye", (.025, .785, -.08), .022, 5, 2)
        for q, (c, r, w) in enumerate(zip(W, (.105, .105, .125, .125), (.042, .042, .052, .052))): k.wheel(("wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr")[q], c, r, w, "bark2", "cut", "ring", n=9, lite=lite)
        k.rig("dr_moss" + E, W, (0, .51, -.06))
        # TICK, a clockwork footman on a copper boiler with tall wire wheels. The key in its back turns as it drives.
        k = D(dict(cop=(214, 120, 70), cop2=(164, 82, 54), copl=(246, 172, 112), brass=(244, 196, 84), brass2=(190, 138, 50), cream=(250, 244, 226), cream2=(210, 206, 200), teal=(44, 140, 142), dark=(44, 40, 52), eye=(110, 236, 220), red=(224, 62, 58), tire=(58, 50, 56), hub=(244, 196, 84), lamp=(255, 100, 70)))
        W = [(-.25, .10, .34), (.25, .10, .34), (-.27, .17, -.25), (.27, .17, -.25)]
        k.turned("hull", [(-.42, .07), (-.34, .125), (-.05, .15), (.28, .145), (.44, .10), (.53, .035)], n10, 'z', (0, .17, 0), lambda i, q: "cop2" if i < 0 else "cop" if i in (0, 2) else "copl" if i == 3 else "cop")
        for z, r in ((-.05, .157), (.28, .152)) if not lite else ((.28, .152),): k.turned("trim", [(z - .014, r), (z + .014, r)], n10, 'z', (0, .17, 0), lambda i, q: "brass" if i >= 0 else None)
        k.tube("trim", ["brass", "brass", "cream"], [(0, .29, .30), (0, .41, .30), (0, .43, .30), (0, .46, .30)], [.028, .026, .042, .044], 6); [k.tube("trim", "brass2", [(sx * .13, .20, .22), (sx * .175, .16, .0), (sx * .15, .13, -.38)], [.015, .015, .02], 5 if not lite else 4) for sx in (-1, 1)]
        [k.box("trim", "dark", 0, y, z, .22, .010, .012) for y, z in ((.10, .34), (.17, -.25))]; k.box("trim", "lamp", 0, .17, -.425, .03, .03, .01)
        k.turned("suit", [(.20, .095), (.27, .115), (.40, .105), (.43, .07)], n8, 'y', (0, 0, -.09), lambda i, q: "teal" if i == 0 else "cream2" if i == 1 and q % 2 else "cream" if i == 1 else "brass", .39)
        for sx in (-1, 1): k.tube("suit", ["brass", "cream", "brass2"], [(sx * .11, .385, -.09), (sx * .165, .36, -.07), (sx * .155, .27, .04), (sx * .075, .29, .12)], [.032, .024, .022, .026], 5 if not lite else 4)
        if not lite: k.box("trim", "dark", 0, .285, .135, .08, .010, .016)
        k.turned("helmet", [(.455, .10), (.53, .108), (.585, .085), (.615, .045), (.625, 0)], n8, 'y', (0, 0, -.085), lambda i, q: None if i == -1 else "cream" if i == 0 and q % 2 else "cream2" if i == 0 else "brass" if i == 1 else "cream", .39); k.turned("helmet", [(.015, .052), (.034, .046)], n8, 'z', (0, .515, 0), lambda i, q: "eye" if i == -2 else "brass"); k.tube("helmet", ["brass2", "red"], [(0, .615, -.085), (0, .69, -.085), (0, .73, -.085)], [.008, .008, .024], 5); k.turned("helmet", [(.435, .055), (.46, .055)], 6, 'y', (0, 0, -.085), lambda i, q: "dark")
        k.key = (0, .345, -.20); k.tube("accent", "brass2", [(0, .345, -.18), (0, .345, -.31)], [.017, .017], 5)
        for sx in (-1, 1):
            c = (sx * .088, .345); R = .082; pts = [(c[0] + R * math.cos(a), c[1] + R * math.sin(a) * .85) for a in [TAU * i / 6 for i in range(6)]]; q = [(c[0] + R * .42 * math.cos(a), c[1] + R * .42 * math.sin(a) * .85) for a in [TAU * i / 6 for i in range(6)]]
            for i in range(6): j = (i + 1) % 6; k.prim("accent", [pts[i] + (-.332,), pts[j] + (-.332,), q[j] + (-.332,), q[i] + (-.332,), pts[i] + (-.300,), pts[j] + (-.300,), q[j] + (-.300,), q[i] + (-.300,)], [(0, 1, 2, 3), (4, 5, 6, 7)] + ([] if lite else [(0, 1, 5, 4)]), "brass" if i in (0, 1, 2) else "brass2")
        for q, (c, r, w) in enumerate(zip(W, (.10, .10, .17, .17), (.026, .026, .032, .032))): k.wheel(("wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr")[q], c, r, w, "tire", "brass", "dark", n=12, spoke=4, lite=lite)
        k.rig("dr_tick" + E, W, (0, .44, -.085))
        # INKA, an octopus with a great spotted head, in half a scallop shell. Two arms steer, two hold on behind.
        k = D(dict(vio=(150, 84, 206), vio2=(112, 58, 170), viol=(190, 128, 236), spot=(246, 172, 226), eyew=(255, 252, 240), pupil=(40, 24, 60), sh=(255, 176, 140), sh2=(240, 116, 112), shl=(255, 232, 202), shb=(255, 140, 116), shc=(255, 246, 214), pearl=(250, 246, 250), aqua=(62, 186, 196), aqua2=(34, 134, 158), dark=(48, 36, 64), lamp=(255, 90, 90)))
        W = [(-.265, .10, .30), (.265, .10, .30), (-.29, .12, -.26), (.29, .12, -.26)]
        k.loft("hull", ["shl", "sh", "sh", "sh", "shl"] * 3 + ["sh2", "sh2"], [(.50, .06, .035, .06, .10, .13), (.34, .17, .11, .05, .13, .19), (.02, .215, .16, .05, .15, .21), (-.36, .17, .13, .07, .15, .21)])
        N = 5 if lite else 8; rim = [(math.sin(a), math.cos(a)) for a in [math.radians(-82 + 164 * i / N) for i in range(N + 1)]]
        for i in range(N):                                       # the raised half of the shell behind the driver: ribs like a fan
            (x0, y0), (x1, y1) = rim[i], rim[i + 1]; xm, ym = (x0 + x1) / 2 * 1.07, (y0 + y1) / 2 * 1.07; b = (0, .13, -.36); o = lambda x, y, r=.33: (x * r, .13 + y * r * 1.02, -.425 + .11 * (.3 + y * .7)); c1 = "shb" if i % 2 else "shc"; c2 = "sh2" if i % 2 else "sh"
            k.prim("accent", [(x0 * .07, .15, -.40), (x1 * .07, .15, -.40), o(x1, y1), o(xm, ym), o(x0, y0), (0, .3, 0)], [(0, 1, 2, 3, 4)], c1); k.prim("accent", [(x0 * .07, .15, -.37), (x1 * .07, .15, -.37), tuple(p + d for p, d in zip(o(x1, y1), (0, 0, .025))), tuple(p + d for p, d in zip(o(xm, ym), (0, 0, .025))), tuple(p + d for p, d in zip(o(x0, y0), (0, 0, .025))), (0, .3, -1)], [(0, 1, 2, 3, 4)], c2)
        k.ball("trim", "pearl", (0, .14, -.42), .045, 6, 3); [k.box("trim", "lamp", sx * .10, .12, -.385, .02, .018, .012) for sx in (-1, 1)]; [k.box("trim", "aqua2", 0, y, z, .24, .012, .014) for y, z in ((.10, .30), (.12, -.26))]; k.ball("trim", "pearl", (0, .155, .47), .034, 6, 2)
        k.ball("suit", lambda i, q: "vio" if i else "vio2", (0, .27, -.10), .12, n8, 3, -.6, .8)
        for sx in (-1, 1): k.tube("suit", ["vio", "vio", "viol"], [(sx * .09, .29, -.05), (sx * .19, .25, .0), (sx * .17, .235, .12), (sx * .07, .28, .15)], [.045, .038, .030, .020], 5 if not lite else 4); k.tube("suit", ["vio2", "vio", "viol"], [(sx * .10, .25, -.13), (sx * .22, .25, -.17), (sx * .275, .18, -.08), (sx * .25, .20, .02)], [.045, .036, .028, .016], 5 if not lite else 4)
        N = 7 if lite else 10; k.turned("helmet", [(.33, .10), (.39, .135), (.47, .135), (.56, .165), (.66, .155), (.735, .10), (.765, 0)] if not lite else [(.33, .10), (.46, .135), (.58, .165), (.70, .12), (.765, 0)], N, 'y', (0, 0, -.10), lambda i, q: None if i < 0 else "vio2" if i == 0 else "spot" if (not lite and ((i == 3 and q in (6, 8)) or (i == 4 and q in (7, 1)) or (i == 2 and q in (9, 5)))) else "viol" if i >= (4 if not lite else 2) else "vio", .3)
        for sx in (-1, 1): k.ball("helmet", "eyew", (sx * .075, .455, .015), .044, 6, 3, -1, 1, (1, 1.1, .8)); k.box("helmet", "pupil", sx * .07, .455, .05, .014, .022, .006)
        for q, (c, r, w) in enumerate(zip(W, (.10, .10, .12, .12), (.045, .045, .055, .055))): k.wheel(("wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr")[q], c, r, w, "aqua2", "aqua", "pearl", lite=lite)
        k.rig("dr_inka" + E, W, (0, .36, -.10))
        # SPROUT, a turnip who has never left its pot, in a wheelbarrow with the handles trailing behind. Tall leaves.
        k = D(dict(pot=(214, 112, 70), pot2=(170, 80, 56), potl=(240, 148, 98), soil=(92, 60, 48), wood=(206, 158, 98), wood2=(158, 112, 70), tin=(108, 172, 122), tin2=(74, 132, 98), tinl=(152, 206, 150), root=(250, 242, 232), pink=(226, 82, 142), pink2=(182, 52, 118), leaf=(96, 184, 66), leaf2=(60, 138, 60), leafl=(160, 220, 90), dark=(48, 40, 52), tire=(60, 52, 56), hub=(206, 158, 98), lamp=(255, 100, 70)))
        W = [(-.25, .095, .33), (.25, .095, .33), (-.27, .11, -.22), (.27, .11, -.22)]
        vs = [(-.10, .07, .40), (.10, .07, .40), (.12, .07, -.26), (-.12, .07, -.26), (-.16, .215, .52), (.16, .215, .52), (.215, .235, -.36), (-.215, .235, -.36)]; k.prim("hull", vs, [(0, 1, 2, 3), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (4, 5, 6, 7)], ["tin2", "tin", "tin", "tin2", "tin", "soil"])
        for a, b in ((4, 5), (5, 6), (6, 7), (7, 4)): k.tube("accent", "tinl", [vs[a], vs[b]], [.015, .015], 4)
        for sx in (-1, 1): k.tube("trim", ["wood", "wood2"], [(sx * .10, .07, .34), (sx * .165, .13, -.32), (sx * .195, .21, -.56)], [.020, .021, .020], 5 if not lite else 4); k.tube("trim", "dark", [(sx * .190, .195, -.52), (sx * .20, .225, -.60)], [.027, .027], 5 if not lite else 4); k.box("trim", "lamp", sx * .12, .165, -.325, .022, .02, .012)
        [k.box("trim", "dark", 0, y, z, .22, .011, .013) for y, z in ((.095, .33), (.11, -.22))]
        for x, z, h in (((-.075, .36, .07), (.07, .40, .06), (.0, .24, .08), (.11, .20, .06), (-.12, .16, .06)) if not lite else ((-.07, .36, .07), (.07, .30, .07))):      # seedlings in the soil: two leaves on each
            for sx in (-1, 1): k.plate("trim", "leaf" if sx > 0 else "leafl", [(x, .215, z), (x + sx * .035, .215 + h * .75, z - .012), (x + sx * .062, .215 + h * .8, z), (x + sx * .038, .215 + h * .35, z + .014)], (0, .004, 0))
        k.turned("suit", [(.16, .095), (.33, .135), (.335, .155), (.385, .16), (.386, .13)], n10, 'y', (0, 0, -.09), lambda i, q: "soil" if i == -2 else "pot2" if i < 0 or i == 1 else "potl" if i == 2 else "pot" if q % 3 else "pot2" if i == 0 else "soil")
        for sx in (-1, 1): k.tube("suit", ["root", "root"], [(sx * .09, .43, -.05), (sx * .175, .36, .03), (sx * .07, .30, .14)], [.022, .020, .022], 5 if not lite else 4)
        k.turned("helmet", [(.375, .075), (.42, .125), (.49, .15), (.555, .12), (.595, .05), (.60, 0)] if not lite else [(.375, .08), (.46, .145), (.55, .12), (.60, 0)], n10, 'y', (0, 0, -.09), lambda i, q: None if i < 0 else "root" if i == 0 else ("root" if q % 3 == 0 else "pink") if i == 1 and not lite else "pink" if i < 3 else "pink2")
        for sx in (-1, 1): k.box("helmet", "dark", sx * .05, .475, .062, .015, .024, .006)
        for ang, ln, c1, c2 in ((0, .34, "leaf", "leafl"), (-34, .29, "leaf2", "leaf"), (36, .30, "leaf", "leafl"), (150, .20, "leaf2", "leaf")) if not lite else ((0, .33, "leaf", "leafl"), (-34, .29, "leaf2", "leaf"), (36, .30, "leaf", "leafl")):
            a = math.radians(ang); ux, uy = math.sin(a), abs(math.cos(a)) if ang < 90 else .45; f = lambda t, w, z: (ux * t * ln + uy * w * (1 if ang < 90 else .3), .585 + uy * t * ln - ux * w, -.09 + z - .16 * t * t + (.22 * t if ang > 90 else 0))
            L = [(0, .012), (.35, .055), (.68, .072), (.90, .045), (1.04, 0)]; left = [f(t, -w, 0) for t, w in L]; right = [f(t, w, 0) for t, w in L]; mid = [f(t, 0, .022) for t, w in L]
            for side, m in ((left, c1), (right, c2)):
                for i in range(4): q = [mid[i], side[i], side[i + 1], mid[i + 1]]; q = q[:3] if i == 3 else q; [k.prim("helmet", q + [tuple(sum(p[j] for p in q) / len(q) + d * (0, 0, .03)[j] for j in range(3))], [tuple(range(len(q)))], m) for d in (-1, 1)]
        for q, (c, r, w) in enumerate(zip(W, (.095, .095, .11, .11), (.034, .034, .042, .042))): k.wheel(("wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr")[q], c, r, w, "tire", "wood2", "hub", n=9, lite=lite)
        k.rig("dr_sprout" + E, W, (0, .40, -.09))
def drivers2():                                               # six more, won by playing
    WN = ("wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr")
    for lite in (False, True):
        E = "_l" if lite else ""; n8 = 6 if lite else 8; n10 = 7 if lite else 10; n5 = 4 if lite else 5
        # PIP, a penguin in a bath on gold feet. The tap points forward, the shower stands behind.
        k = D(dict(tub=(246, 248, 252), tub2=(196, 208, 228), pink=(255, 172, 190), pink2=(232, 124, 158), rim=(255, 255, 255), water=(96, 200, 236), foam=(236, 250, 255), gold=(250, 196, 76), gold2=(196, 134, 48), blk=(48, 56, 92), blk2=(32, 38, 68), wht=(252, 250, 244), beak=(255, 158, 44), eye=(24, 24, 36), scarf=(232, 64, 72), scarf2=(176, 40, 62), tire=(46, 46, 60), wall=(255, 156, 178), hub=(250, 196, 76), lamp=(255, 90, 70)))
        W = [(-.265, .09, .31), (.265, .09, .31), (-.275, .11, -.27), (.275, .11, -.27)]
        S = [(.52, .06, .13, .15, .30), (.40, .13, .19, .08, .285), (.05, .155, .205, .065, .27), (-.28, .15, .205, .08, .30), (-.43, .08, .17, .15, .36)]      # z, half width at the foot and at the rim, foot, rim
        vs = [p for z, a, b, y0, y1 in S for p in ((-a, y0, z), (-(a + b) / 2 - .02, y0 + .07, z), (-b, y1, z), (b, y1, z), ((a + b) / 2 + .02, y0 + .07, z), (a, y0, z))]
        fs = []; ms = []
        for i in range(4): q = i * 6; fs += [(q, q + 1, q + 7, q + 6), (q + 1, q + 2, q + 8, q + 7), (q + 3, q + 4, q + 10, q + 9), (q + 4, q + 5, q + 11, q + 10), (q + 5, q, q + 6, q + 11), (q + 2, q + 3, q + 9, q + 8)]; ms += ["pink2", "pink", "pink", "pink2", "pink2", "water"]
        k.prim("hull", vs, fs + [tuple(range(6)), tuple(range(24, 30))], ms + ["pink", "pink"])
        rim = [(x, y1 + .004, z) for z, a, b, y0, y1 in S for x in (-b,)] + [(b, y1 + .004, z) for z, a, b, y0, y1 in S[::-1]]
        for i in range(len(rim)): k.tube("accent", "rim", [rim[i], rim[(i + 1) % len(rim)]], [.024, .024], 4)
        for x, z, r in (((.10, .26, .055), (-.09, .30, .065), (.02, .20, .05), (-.11, .10, .05), (.12, .08, .045)) if not lite else ((.09, .26, .06), (-.09, .28, .07))): k.ball("accent", "foam", (x, .285, z), r, 6, 2, -.1, 1)      # suds
        k.tube("trim", ["gold", "gold", "gold2"], [(0, .27, .49), (0, .40, .50), (0, .435, .545), (0, .385, .60)], [.022, .022, .022, .024], n5); k.box("trim", "gold", 0, .425, .50, .065, .012, .014)
        if not lite: k.box("trim", "lamp", -.065, .427, .50, .012, .018, .018); k.box("trim", "water", .065, .427, .50, .012, .018, .018)
        k.tube("trim", "gold", [(.15, .32, -.40), (.15, .74, -.42), (.14, .80, -.37), (.11, .79, -.30)], [.015, .014, .014, .014], 4); k.turned("trim", [(-.022, .062), (.012, .02)], n8, 'y', (.10, .775, -.285), lambda i, q: "gold2" if i < 0 else "gold")
        for a, b, y in ((.31, .19, .09), (-.27, .20, .11)): k.box("trim", "gold2", 0, y, a, b, .013, .015); [k.ball("trim", "gold", (sx * .15, y - .01, a), .036, 5, 2) for sx in (-1, 1) if not lite]
        for sx in (-1, 1): k.box("trim", "lamp", sx * .10, .26, -.425, .022, .022, .016)
        k.loft("suit", ["blk", "blk", "blk", "blk", "blk", "blk2", "blk2"], [(.0, .09, .075, .22, .31, .40), (-.09, .145, .11, .22, .32, .44), (-.20, .11, .09, .22, .32, .43)]); k.ball("suit", "wht", (0, .32, -.035), .105, n8, 3, -.9, .95, (.86, 1.1, .62))
        for sx in (-1, 1): k.tube("suit", ["blk", "blk2"], [(sx * .13, .41, -.09), (sx * .205, .335, -.02), (sx * .17, .315, .11)], [.045, .042, .018], n5)
        k.ball("helmet", lambda i, q: "blk", (0, .535, -.09), .128, n8, 4 if not lite else 3, -.95, 1, (1, 1.02, 1)); k.ball("helmet", "wht", (0, .515, -.045), .100, n8, 3, -.8, .7, (.98, .92, .95))
        k.prim("helmet", [(-.048, .515, .035), (.048, .515, .035), (0, .548, .03), (0, .485, .03), (0, .508, .135)], [(0, 2, 4), (2, 1, 4), (1, 3, 4), (3, 0, 4)], ["beak", "beak", "gold2", "gold2"])
        for sx in (-1, 1): k.box("helmet", "eye", sx * .050, .562, .034, .016, .022, .010)
        k.turned("helmet", [(-.026, .118), (.020, .122)], n10, 'y', (0, .425, -.085), lambda i, q: "scarf" if q % 2 else "scarf2"); k.tube("helmet", ["scarf", "scarf2"], [(.05, .43, -.19), (.10, .40, -.29), (.09, .43, -.38)], [.034, .036, .040], 4)
        if not lite: [k.plate("helmet", "blk2", [(sx * .008, .655, -.09), (sx * .045, .72, -.15), (sx * .012, .70, -.17), (sx * .0, .65, -.12)], (sx * .006, 0, 0)) for sx in (-1, 1)]
        for q, (c, r, w) in enumerate(zip(W, (.09, .09, .11, .11), (.036, .036, .045, .045))): k.wheel(WN[q], c, r, w, "tire", "wall", "hub", lite=lite)
        k.rig("dr_pip" + E, W, (0, .41, -.10))
        # SIR DENT, a knight in plate with a red plume, behind a wooden horse in a chequered cloth.
        k = D(dict(st=(196, 206, 224), st2=(132, 146, 176), stl=(240, 246, 255), gold=(248, 196, 74), red=(226, 52, 62), red2=(166, 30, 58), wht=(250, 244, 230), blue=(58, 96, 196), blue2=(38, 62, 146), horse=(236, 224, 204), horse2=(192, 174, 156), mane=(228, 92, 54), mane2=(176, 60, 46), dark=(40, 42, 58), tire=(120, 80, 54), wall=(178, 128, 80), hub=(248, 196, 74), lamp=(255, 100, 70)))
        W = [(-.255, .10, .30), (.255, .10, .30), (-.275, .135, -.27), (.275, .135, -.27)]
        k.loft("hull", ["horse2", "horse", "horse", "horse", "horse2", "horse", "horse2"], [(.38, .08, .06, .15, .24, .33), (.26, .13, .11, .10, .22, .32), (-.05, .145, .13, .10, .21, .285), (-.40, .14, .12, .11, .22, .30), (-.46, .10, .08, .16, .23, .28)])
        k.tube("hull", ["horse", "horse"], [(0, .24, .31), (0, .43, .44), (0, .52, .475)], [.095, .075, .066], n8); k.prim("hull", [(-.055, .575, .43), (.055, .575, .43), (.055, .445, .45), (-.055, .445, .45), (-.038, .475, .66), (.038, .475, .66), (.038, .395, .645), (-.038, .395, .645)], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (4, 5, 6, 7), (0, 1, 2, 3)], ["horse", "horse", "horse2", "horse", "horse2", "horse"])
        n = 4 if lite else 6
        for i in range(n):                                    # the cloth over its back: squares of two colours
            z1, z0 = .24 - i * .60 / n, .24 - (i + 1) * .60 / n
            for sx in (-1, 1):
                for j, (xa, ya, xb, yb) in enumerate(((.150, .30, .176, .205), (.176, .205, .192, .10))): k.prim("accent", [(sx * xa, ya, z1), (sx * xa, ya, z0), (sx * xb, yb, z0), (sx * xb, yb - (.02 if j else 0), (z1 + z0) / 2) if j else (sx * xb, yb, (z0 + z1) / 2), (sx * xb, yb, z1), (0, .2, (z0 + z1) / 2)], [(0, 1, 2, 3, 4)], ("blue", "wht")[(i + j) % 2])
        k.box("accent", "gold", 0, .312, .245, .155, .014, .014); k.box("accent", "gold", 0, .312, -.36, .150, .014, .014)
        for i in range(4 if not lite else 2): t = i / (3 if not lite else 1); k.prim("trim", [(-.018, .36 + .24 * t, .285 + .10 * t), (.018, .36 + .24 * t, .285 + .10 * t), (.018, .43 + .22 * t, .33 + .09 * t), (-.018, .43 + .22 * t, .33 + .09 * t), (0, .41 + .26 * t, .21 + .10 * t)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], ["mane", "mane2", "mane", "mane2"])
        for sx in (-1, 1): k.prim("trim", [(sx * .02, .57, .45), (sx * .055, .57, .45), (sx * .04, .57, .42), (sx * .042, .65, .44)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], ["horse2", "horse", "horse"]); k.box("trim", "dark", sx * .056, .525, .50, .007, .018, .016); k.tube("trim", "red", [(sx * .052, .445, .60), (sx * .10, .38, .30), (sx * .08, .37, .11)], [.010, .010, .010], 4)
        k.box("trim", "red", 0, .455, .57, .056, .012, .045); k.box("trim", "dark", 0, .10, .30, .24, .013, .015); k.box("trim", "dark", 0, .135, -.27, .25, .013, .015); [k.box("trim", "lamp", sx * .07, .225, -.462, .022, .022, .012) for sx in (-1, 1)]
        k.tube("trim", ["mane", "mane2"], [(0, .28, -.44), (0, .33, -.54), (0, .17, -.60)], [.03, .045, .012], n5)
        k.loft("suit", ["st2", "st", "stl", "st", "st2", "st2", "st2"], [(.02, .08, .065, .24, .31, .38), (-.07, .13, .10, .22, .32, .43), (-.19, .11, .09, .22, .31, .42)]); k.box("suit", "blue", 0, .315, .022, .045, .055, .006)
        for sx in (-1, 1): k.ball("suit", "stl", (sx * .155, .405, -.10), .062, n8, 2, -.4, 1); k.tube("suit", ["st", "st2"], [(sx * .155, .39, -.09), (sx * .175, .315, .0), (sx * .085, .375, .10)], [.040, .036, .034], n5)
        k.turned("helmet", [(.40, .085), (.44, .112), (.56, .120), (.625, .085), (.655, .02)] if not lite else [(.40, .09), (.45, .118), (.56, .12), (.65, .02)], n8, 'y', (0, 0, -.09), lambda i, q: "st2" if i <= 0 else ("st", "stl")[q % 2] if i == 1 else "stl", ph=TAU / 16)
        k.prim("helmet", [(-.095, .555, -.02), (.095, .555, -.02), (.095, .435, -.02), (-.095, .435, -.02), (0, .54, .062), (0, .445, .048)], [(0, 4, 5, 3), (4, 1, 2, 5), (0, 1, 4), (3, 5, 2)], ["stl", "st", "stl", "st2"])      # the visor, a prow of two plates with a slot
        for sx in (-1, 1): k.plate("helmet", "dark", [(sx * .012, .520, .064), (sx * .080, .530, .006), (sx * .080, .506, .006), (sx * .012, .498, .062)], (sx * .002, 0, .004))
        k.box("helmet", "gold", 0, .60, -.085, .010, .062, .105, 1, .5)
        for a, b, m in (((0, .66, -.10), (0, .76, -.16), "red"), ((0, .76, -.16), (0, .755, -.27), "red"), ((0, .755, -.27), (0, .62, -.36), "red2")): k.tube("helmet", m, [a, b], [.030 if a[1] < .7 else .056, .056 if b[1] > .7 else .014], n5)
        for q, (c, r, w) in enumerate(zip(W, (.10, .10, .135, .135), (.028, .028, .032, .032))): k.wheel(WN[q], c, r, w, "tire", "wall", "hub", spoke=4, lite=lite)
        k.rig("dr_dent" + E, W, (0, .41, -.10))
        # ZEB, from elsewhere, in a saucer with lamps round the rim; two eyes on stalks.
        k = D(dict(hul=(188, 200, 226), hul2=(122, 134, 176), hull=(234, 242, 255), teal=(60, 214, 196), teal2=(34, 142, 150), dark=(44, 40, 72), la=(255, 224, 92), lb=(255, 108, 148), skin=(156, 226, 88), skin2=(98, 172, 70), skinl=(210, 250, 136), eye=(252, 252, 255), pup=(40, 28, 66), suit=(116, 84, 206), suit2=(80, 54, 158), tire=(52, 48, 80), wall=(60, 214, 196), hub=(234, 242, 255), glow=(140, 255, 226), lamp=(255, 90, 80)))
        W = [(-.24, .085, .27), (.24, .085, .27), (-.24, .085, -.29), (.24, .085, -.29)]
        nn = 10 if lite else 14; k.turned("hull", [(.055, .13), (.115, .30), (.185, .43)], nn, 'y', (0, 0, .02), lambda i, q: "dark" if i < 0 else "hul2" if i == 0 else ("hul", "hul2")[q % 2]); k.turned("hull", [(.185, .43), (.215, .415), (.275, .245)], nn, 'y', (0, 0, .02), lambda i, q: "dark" if i < 0 else "teal" if i == 0 else ("hull", "hul")[q % 2])
        for i in range(nn // 2): a = TAU * (i * 2 + 1) / nn; k.ball("accent", ("la", "lb")[i % 2], (math.cos(a) * .345, .248, .02 + math.sin(a) * .345), .036, 5, 2, -.3, 1)
        k.turned("accent", [(.268, .245), (.300, .232)], nn, 'y', (0, 0, .02), lambda i, q: "teal2" if i < 0 else "teal")
        k.turned("trim", [(-.13, .03), (.02, .052), (.05, .035)], n8, 'z', (.12, .19, -.34), lambda i, q: "dark" if i < 0 else "hul2"); k.turned("trim", [(-.13, .03), (.02, .052), (.05, .035)], n8, 'z', (-.12, .19, -.34), lambda i, q: "dark" if i < 0 else "hul2")
        for sx in (-1, 1): k.ball("trim", "glow", (sx * .12, .19, -.47), .032, 5, 2); k.box("trim", "hul2", sx * .15, .10, .27, .10, .016, .018); k.box("trim", "hul2", sx * .15, .10, -.29, .10, .016, .018)
        k.box("trim", "dark", 0, .30, .14, .10, .035, .05, .85, .6); k.box("trim", "glow", 0, .335, .125, .065, .010, .022); k.tube("trim", "hul2", [(-.17, .29, -.13), (-.18, .53, -.17)], [.010, .007], 4); k.ball("trim", "lb", (-.18, .55, -.17), .028, 5, 2)
        k.loft("suit", ["suit", "suit", "suit", "suit", "suit", "suit2", "suit2"], [(.0, .07, .055, .25, .32, .38), (-.09, .105, .075, .25, .33, .42), (-.18, .085, .065, .25, .33, .41)]); k.turned("suit", [(-.012, .088), (.02, .070)], n8, 'y', (0, .415, -.09), lambda i, q: "teal")
        for sx in (-1, 1): k.tube("suit", ["suit", "skin2"], [(sx * .10, .39, -.09), (sx * .16, .33, .0), (sx * .075, .345, .11)], [.032, .028, .030], n5)
        k.turned("helmet", [(.40, .045), (.44, .125), (.50, .155), (.56, .125), (.595, .06)] if not lite else [(.40, .05), (.46, .15), (.55, .13), (.595, .05)], n8, 'y', (0, 0, -.08), lambda i, q: "skin2" if i <= 0 else "skinl" if i >= (3 if not lite else 2) else "skin")
        k.box("helmet", "pup", 0, .470, .068, .038, .009, .012)
        for sx in (-1, 1): k.tube("helmet", "skin", [(sx * .05, .57, -.06), (sx * .095, .69, -.03)], [.020, .017], n5); k.ball("helmet", "eye", (sx * .10, .725, -.02), .056, n8, 3); k.box("helmet", "pup", sx * .098, .725, .034, .020, .026, .008)
        if not lite: [k.ball("helmet", "skin2", p, .022, 5, 2) for p in ((.10, .535, -.15), (-.06, .56, -.17), (.0, .51, -.225))]
        for q, (c, r, w) in enumerate(zip(W, (.085,) * 4, (.045,) * 4)): k.wheel(WN[q], c, r, w, "tire", "wall", "hub", lite=lite)
        k.rig("dr_zeb" + E, W, (0, .41, -.09))
        # BRUNO, a bear in a beehive of coiled straw on its side, a pot of honey at the front.
        k = D(dict(st=(244, 194, 84), st2=(206, 142, 52), stl=(255, 226, 132), dark=(74, 48, 44), fur=(150, 92, 58), fur2=(110, 64, 48), furl=(224, 176, 122), nose=(40, 30, 38), red=(222, 64, 58), red2=(168, 40, 52), wht=(250, 244, 228), pot=(92, 148, 206), pot2=(58, 102, 162), honey=(255, 178, 36), bee=(255, 214, 60), wood=(170, 114, 72), wood2=(124, 80, 58), tire=(124, 80, 58), wall=(206, 154, 96), hub=(244, 194, 84), lamp=(255, 100, 70)))
        W = [(-.265, .10, .30), (.265, .10, .30), (-.285, .13, -.28), (.285, .13, -.28)]
        pr = [(.50, .07), (.44, .125), (.35, .165), (.23, .19), (.10, .20)] if not lite else [(.50, .08), (.36, .16), (.10, .20)]
        k.turned("hull", pr, n10, 'z', (0, .20, 0), lambda i, q: "dark" if i == -1 else "st2" if i < 0 else ("stl", "st", "st2", "st")[i % 4] if q % n10 in range(1, 4) else ("st", "st2")[i % 2])
        pr = [(.10, .20), (-.02, .205), (-.14, .21), (-.27, .205), (-.38, .18), (-.45, .12)] if not lite else [(.10, .20), (-.14, .21), (-.36, .18), (-.45, .12)]
        k.turned("hull", pr, n10, 'z', (0, .20, 0), lambda i, q: "dark" if i < 0 else ("st", "st2", "stl", "st2")[i % 4] if q % n10 in range(1, 4) else ("st2", "st")[i % 2])
        for z, r in ((.16, .207), (-.33, .207)): k.turned("accent", [(z - .016, r), (z + .016, r)], n10, 'z', (0, .20, 0), lambda i, q: "red")
        k.turned("trim", [(.36, .040), (.40, .075), (.47, .078), (.495, .06)], n8, 'y', (0, 0, .33), lambda i, q: "honey" if i < -1 else "pot2" if i <= 0 else ("pot", "pot2")[q % 2] if i == 1 else "wht"); k.ball("trim", "honey", (.045, .485, .37), .030, 5, 2); k.tube("trim", "wood", [(0, .49, .33), (-.05, .62, .30)], [.010, .010], 4); k.ball("trim", "st2", (-.052, .63, .30), .028, 6, 2)
        for a, b, y in ((.30, .25, .10), (-.28, .26, .13)): k.box("trim", "wood2", 0, y, a, b, .015, .017)
        for sx in (-1, 1):
            k.box("trim", "lamp", sx * .08, .24, -.435, .022, .022, .022)
            if not lite: k.ball("trim", "bee", (sx * .15, .42, -.36 + sx * .05), .026, 5, 2); k.plate("trim", "wht", [(sx * .15, .44, -.36 + sx * .05), (sx * .15 - .035, .475, -.37 + sx * .05), (sx * .15, .465, -.38 + sx * .05), (sx * .15 + .035, .475, -.37 + sx * .05)], (0, .003, 0))
        k.loft("suit", ["red", "red", "red", "red", "red", "red2", "red2"], [(.02, .10, .08, .24, .32, .38), (-.08, .165, .115, .24, .34, .44), (-.22, .14, .10, .24, .33, .43)]); k.ball("suit", "furl", (0, .33, -.0), .085, n8, 2, -.8, .8, (.9, .9, .5))
        for sx in (-1, 1): k.tube("suit", ["fur", "fur2"], [(sx * .145, .40, -.10), (sx * .215, .335, .0), (sx * .10, .34, .115)], [.054, .052, .050], n5)
        k.ball("helmet", "fur", (0, .535, -.10), .142, n8, 4 if not lite else 3, -.95, 1, (1.04, .92, .95)); k.ball("helmet", "furl", (0, .495, .020), .070, n8, 3, -1, 1, (1, .78, .85)); k.ball("helmet", "nose", (0, .522, .072), .027, 5, 2)
        for sx in (-1, 1): k.ball("helmet", lambda i, q: "fur2", (sx * .115, .645, -.11), .052, n8, 2, -1, 1, (1, 1, .6)); k.box("helmet", "furl", sx * .115, .645, -.074, .022, .022, .006); k.box("helmet", "nose", sx * .055, .567, .026, .015, .019, .010)
        for q, (c, r, w) in enumerate(zip(W, (.10, .10, .13, .13), (.042, .042, .055, .055))): k.wheel(WN[q], c, r, w, "tire", "wall", "hub", lite=lite)
        k.rig("dr_bruno" + E, W, (0, .42, -.10))
        # COUNT MORT, in a coffin lined with red silk, candles at the corners; a collar as wide as the kart.
        k = D(dict(wd=(128, 78, 88), wd2=(88, 54, 74), wdl=(170, 112, 104), wdr=(206, 62, 92), silk=(206, 40, 74), silk2=(146, 24, 66), gold=(238, 186, 84), gold2=(176, 122, 58), blk=(78, 62, 116), blk2=(56, 42, 90), hair=(40, 34, 56), skin=(250, 250, 240), skin2=(204, 214, 226), eye=(255, 74, 60), wht=(248, 246, 240), wax=(244, 234, 208), fire=(255, 192, 64), tire=(38, 34, 50), wall=(96, 62, 76), hub=(238, 186, 84), lamp=(255, 80, 70)))
        W = [(-.25, .09, .36), (.25, .09, .36), (-.29, .12, -.26), (.29, .12, -.26)]
        O = [(.10, .60), (.215, .04), (.12, -.46)]; ring = lambda f, y, dz=0: [(x * f, y, z * (1 if z > 0 else 1) + dz) for x, z in O] + [(-x * f, y, z + dz) for x, z in O[::-1]]
        vs = ring(.86, .075) + ring(1, .235); k.prim("hull", vs, [(0, 1, 2, 3, 4, 5)] + [(i, (i + 1) % 6, 6 + (i + 1) % 6, 6 + i) for i in range(6)] + [(6, 7, 8, 9, 10, 11)], ["wd2", "wd", "wd", "wd2", "wd", "wd", "wdl", "silk2"])
        top = ring(1, .240)
        for i in range(6): k.tube("accent", "gold", [top[i], top[(i + 1) % 6]], [.019, .019], 4)
        k.prim("accent", [(-.075, .243, .575), (.075, .243, .575), (.158, .25, .20), (-.158, .25, .20), (-.05, .285, .55), (.05, .285, .55), (.105, .30, .21), (-.105, .30, .21)], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (4, 5, 6, 7)], ["wdl", "wd", "wd2", "wd", "wdl"])      # the lid, shut over the feet
        k.box("accent", "gold", 0, .306, .37, .014, .006, .115); k.box("accent", "gold", 0, .306, .42, .048, .006, .014)
        k.prim("trim", [(-.12, .24, -.44), (.12, .24, -.44), (.15, .47, -.52), (0, .55, -.545), (-.15, .47, -.52), (0, .38, -.56)], [(0, 1, 2, 3, 4)], "silk"); k.prim("trim", [(-.12, .24, -.45), (.12, .24, -.45), (.15, .47, -.53), (0, .55, -.555), (-.15, .47, -.53), (0, .38, -.42)], [(0, 1, 2, 3, 4)], "wdr")      # its head board, a gold bat on the back
        for sx in (-1, 1): k.prim("trim", [(0, .435, -.531), (sx * .035, .455, -.538), (sx * .105, .475, -.545), (sx * .085, .395, -.518), (sx * .045, .405, -.521), (0, .345, -.500), (0, .42, -.30)], [(0, 1, 2, 3, 4, 5)], "gold")
        k.tube("trim", "gold", [(-.135, .24, -.455), (-.158, .475, -.53), (0, .56, -.555), (.158, .475, -.53), (.135, .24, -.455)], [.014] * 5, 4)
        for sx in (-1, 1): k.tube("trim", "wax", [(sx * .20, .25, .05), (sx * .20, .345, .05)], [.022, .019], n5); k.prim("trim", [(sx * .20 - .014, .355, .05), (sx * .20 + .014, .355, .05), (sx * .20, .355, .068), (sx * .20, .355, .032), (sx * .20, .415, .05)], [(0, 2, 4), (2, 1, 4), (1, 3, 4), (3, 0, 4)], "fire"); k.box("trim", "lamp", sx * .07, .15, -.45, .022, .022, .012); k.box("trim", "gold2", sx * .205, .15, -.12, .014, .014, .05)
        for a, b, y in ((.36, .24, .09), (-.26, .27, .12)): k.box("trim", "blk", 0, y, a, b, .013, .015)
        k.loft("suit", ["blk", "blk", "blk", "blk", "blk", "blk2", "blk2"], [(.0, .075, .06, .24, .32, .40), (-.09, .125, .10, .24, .33, .43), (-.19, .11, .09, .24, .32, .42)]); k.prim("suit", [(-.042, .40, .012), (.042, .40, .012), (0, .27, .016), (0, .36, -.05)], [(0, 1, 2)], "wht"); k.box("suit", "silk", 0, .385, .020, .030, .012, .010)
        for sx in (-1, 1): k.tube("suit", ["blk", "blk2", "skin"], [(sx * .12, .395, -.09), (sx * .175, .325, -.01), (sx * .095, .315, .09), (sx * .07, .325, .125)], [.040, .036, .028, .024], n5); k.prim("suit", [(sx * .045, .40, -.13), (sx * .13, .42, -.02), (sx * .255, .60, -.12), (sx * .10, .60, -.21), (sx * .13, .5, -.35)], [(0, 1, 2, 3)], "silk"); k.prim("suit", [(sx * .045, .40, -.14), (sx * .13, .42, -.03), (sx * .255, .60, -.13), (sx * .10, .60, -.22), (sx * .12, .5, .2)], [(0, 1, 2, 3)], "blk")
        k.prim("suit", [(-.10, .60, -.218), (.10, .60, -.218), (.045, .40, -.138), (-.045, .40, -.138), (0, .5, -.4)], [(0, 1, 2, 3)], "silk"); k.prim("suit", [(-.10, .60, -.222), (.10, .60, -.222), (.17, .25, -.33), (-.17, .25, -.33), (0, .45, 0)], [(0, 1, 2, 3)], "blk2")
        k.turned("helmet", [(.425, .035), (.47, .085), (.56, .108), (.63, .09), (.665, .03)] if not lite else [(.425, .04), (.50, .10), (.60, .10), (.665, .03)], n8, 'y', (0, 0, -.075), lambda i, q: "skin2" if i < 0 else "skin", ph=TAU / 16)
        k.ball("helmet", "hair", (0, .585, -.095), .118, n8, 3, -.35, 1, (1.02, .92, .98)); k.prim("helmet", [(-.045, .64, .014), (.045, .64, .014), (0, .575, .040), (0, .64, -.06)], [(0, 1, 2)], "hair")
        for sx in (-1, 1): k.prim("helmet", [(sx * .10, .565, -.06), (sx * .10, .515, -.06), (sx * .165, .60, -.09), (sx * .10, .545, -.09)], [(0, 1, 2), (0, 2, 3), (1, 3, 2)], ["skin", "skin2", "skin2"]); k.box("helmet", "eye", sx * .042, .545, .030, .018, .013, .008); k.prim("helmet", [(sx * .012, .492, .012), (sx * .036, .492, .012), (sx * .024, .458, .022), (sx * .024, .485, -.02)], [(0, 1, 2)], "wht")
        for q, (c, r, w) in enumerate(zip(W, (.09, .09, .12, .12), (.034, .034, .042, .042))): k.wheel(WN[q], c, r, w, "tire", "wall", "hub", spoke=5, lite=lite)
        k.rig("dr_mort" + E, W, (0, .42, -.09))
        # DIGBY, a mole in a hard hat, behind a drill.
        k = D(dict(yel=(250, 196, 52), yel2=(204, 138, 36), blk=(48, 48, 60), blk2=(34, 34, 46), st=(178, 190, 212), st2=(112, 124, 156), stl=(236, 244, 255), fur=(206, 172, 176), fur2=(156, 122, 142), pink=(255, 158, 164), pink2=(214, 104, 124), hat=(255, 120, 50), hat2=(200, 78, 36), lampw=(255, 250, 206), blue=(66, 118, 182), blue2=(44, 80, 136), wht=(250, 248, 240), tire=(44, 44, 56), wall=(110, 110, 128), hub=(250, 196, 52), lamp=(255, 90, 70)))
        W = [(-.265, .12, .20), (.265, .12, .20), (-.275, .12, -.29), (.275, .12, -.29)]
        k.loft("hull", ["yel2", "yel", "yel", "yel", "yel2", "blk", "yel2"], [(.24, .15, .12, .08, .22, .33), (.10, .18, .15, .07, .20, .32), (-.12, .185, .16, .07, .19, .25), (-.36, .18, .15, .08, .20, .31), (-.45, .15, .12, .12, .21, .29)])
        P = [(.25, .150), (.33, .130), (.42, .095), (.52, .052), (.62, .0)] if not lite else [(.25, .150), (.42, .095), (.62, .0)]; k.turned("accent", P, n8, 'z', (0, .205, 0), lambda i, q: "blk" if i < 0 else ("stl", "st", "st2", "st2")[(q + i * 2) % 4])
        k.turned("accent", [(.225, .165), (.262, .165)], n8, 'z', (0, .205, 0), lambda i, q: "blk" if i < 0 else "blk2" if q % 2 else "yel")
        for sx in (-1, 1):
            for q in range(3 if not lite else 2): z = .06 - q * (.15 if not lite else .28); k.prim("trim", [(sx * .188, .185, z), (sx * .188, .185, z - .07), (sx * .184, .095, z - .02), (sx * .184, .095, z + .05), (0, .14, z)], [(0, 1, 2, 3)], "blk")
            k.tube("trim", ["st2", "blk"], [(sx * .12, .28, -.37), (sx * .13, .46, -.40), (sx * .13, .53, -.44)], [.026, .026, .030], n5); k.box("trim", "lamp", sx * .10, .22, -.455, .024, .022, .012); k.ball("trim", "lampw", (sx * .10, .335, .21), .034, 6, 2)
        k.box("trim", "blk", 0, .335, .10, .085, .035, .03, .9, .6); [k.box("trim", "blk2", 0, .12, z, .25, .015, .018) for z in (.20, -.29)]
        k.loft("suit", ["blue", "blue", "fur", "blue", "blue", "blue2", "blue2"], [(.0, .09, .07, .24, .32, .38), (-.09, .145, .105, .24, .33, .43), (-.20, .12, .09, .24, .32, .42)]); [k.box("suit", "yel", sx * .045, .365, -.005, .016, .045, .022) for sx in (-1, 1)]
        for sx in (-1, 1): k.tube("suit", ["fur", "pink2"], [(sx * .13, .39, -.09), (sx * .20, .33, .0), (sx * .10, .365, .115)], [.044, .040, .046], n5)
        k.ball("helmet", "fur", (0, .515, -.09), .125, n8, 3, -.95, .8, (1, .95, 1)); k.prim("helmet", [(-.065, .52, .015), (.065, .52, .015), (.055, .435, .010), (-.055, .435, .010), (-.022, .482, .125), (.022, .482, .125), (.022, .452, .122), (-.022, .452, .122)], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (4, 5, 6, 7)], ["fur", "fur", "fur2", "fur", "fur2"]); k.ball("helmet", "pink", (0, .475, .130), .032, 6, 2)
        k.box("helmet", "wht", 0, .432, .072, .017, .018, .008)
        for sx in (-1, 1): k.box("helmet", "stl", sx * .064, .532, .022, .036, .030, .012); k.box("helmet", "blk2", sx * .058, .530, .036, .018, .022, .006)
        k.turned("helmet", [(.565, .165), (.585, .150), (.65, .118), (.69, .05)] if not lite else [(.565, .160), (.65, .118), (.69, .05)], n8, 'y', (0, 0, -.085), lambda i, q: "hat2" if i < 0 else "hat" if q % 2 or i else "hat2", ph=TAU / 16); k.box("helmet", "blk", 0, .625, .035, .036, .030, .018); k.ball("helmet", "lampw", (0, .625, .052), .028, 6, 2)
        for q, (c, r, w) in enumerate(zip(W, (.12,) * 4, (.055,) * 4)): k.wheel(WN[q], c, r, w, "tire", "wall", "hub", lite=lite)
        k.rig("dr_digby" + E, W, (0, .41, -.10))
def forest():
    g = M(dict(wood=(168, 112, 66), wood2=(124, 80, 54), hi=(206, 148, 90), stone=(176, 172, 160), stone2=(140, 138, 134), white=(250, 246, 232), red=(226, 70, 58), yel=(250, 206, 76), blu=(70, 140, 214), grn=(96, 176, 84)))      # start: two trunks on stone feet, a beam with the squares, bunting
    for sx in (-1, 1):
        g.box(None, ["stone2", "stone", "stone2", "stone", "stone", "stone2"], sx * 6.1, .35, 0, .75, .75, .75, .8, .8); g.turned(None, [(1.1, .38), (8.0, .30)], 6, 'y', (sx * 6.1, 0, 0), lambda i, q: "hi" if i == -2 else None if i < 0 else ("wood", "wood2", "wood")[q % 3])
        g.prim(None, [(sx * 6.0, 3.9, .16), (sx * 6.0, 4.5, .16), (sx * 4.7, 4.95, .16), (sx * 4.3, 4.95, .16), (sx * 6.0, 3.9, -.16), (sx * 6.0, 4.5, -.16), (sx * 4.7, 4.95, -.16), (sx * 4.3, 4.95, -.16)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 3, 7, 4)], ["wood", "wood", "wood2"])
    g.box(None, ["wood2", "hi", "wood2", "wood", "wood", "wood2"], 0, 7.3, 0, 7.2, .28, .34); g.box(None, ["wood2", "hi", "wood2", "wood", "wood", "wood2"], 0, 5.1, 0, 5.9, .16, .20)
    g.box(None, "white", 0, 6.12, 0, 5.4, .86, .12); g.squares(5.2, 5.4, 1.44, .12)
    for i in range(9):
        x = -4.8 + i * 1.2; y = 8.9 - 1.0 * (1 - (x / 5.6) ** 2); c = ("yel", "blu", "red", "grn")[i % 4]; g.prim(None, [(x - .42, y, 0), (x + .42, y, 0), (x, y - .8, .02), (x, y - .3, -.4)], [(0, 1, 2)], c); g.prim(None, [(x - .42, y, .01), (x + .42, y, .01), (x, y - .8, .03), (x, y - .3, .4)], [(0, 1, 2)], c)
    for sx in (-1, 1): g.box(None, "wood2", sx * 6.1, 8.5, 0, .10, .55, .10); g.box(None, "yel", sx * 6.1, 9.15, 0, .18, .16, .18)
    g.write("gate_forest")
    w = M(dict(st=(196, 190, 176), st2=(160, 154, 146), st3=(222, 214, 196), wall=(248, 240, 220), wall2=(218, 204, 182), cap=(198, 72, 56), cap2=(158, 52, 50), wood=(124, 82, 56), glow=(255, 222, 130)))      # a windmill standing over the road: a stone arch, the tower on it. The road runs along Z
    N = 7; A = [(math.cos(k * math.pi / N) * 5.9, 1.4 + math.sin(k * math.pi / N) * 4.6) for k in range(N + 1)]
    for z in (-3.6, 3.6):
        for k in range(N):
            (x0, y0), (x1, y1) = A[k], A[k + 1]
            if k == 0: P = [(x0, y0), (8.6, 1.4), (8.6, 8.2), (x1 / 5.9 * 8.6, 8.2), (x1, y1)]
            elif k == N - 1: P = [(x0, y0), (x0 / 5.9 * 8.6, 8.2), (-8.6, 8.2), (-8.6, 1.4), (x1, y1)]
            else: P = [(x0, y0), (x0 / 5.9 * 8.6, 8.2), (x1 / 5.9 * 8.6, 8.2), (x1, y1)]
            for t in range(1, len(P) - 1): w.prim(None, [(p[0], p[1], z) for p in (P[0], P[t], P[t + 1])] + [(0, 4, 0)], [(0, 1, 2)], "st" if k % 2 else "st3")
    for sx in (-1, 1):
        w.box(None, ["st2", None, "st", "st2", "st", "st2"], sx * 7.25, -.8, 0, 1.35, 2.2, 3.6)
        w.prim(None, [(sx * 8.6, 1.4, -3.6), (sx * 8.6, 8.2, -3.6), (sx * 8.6, 8.2, 3.6), (sx * 8.6, 1.4, 3.6), (0, 4, 0)], [(0, 1, 2, 3)], "st2")
    for k in range(N): (x0, y0), (x1, y1) = A[k], A[k + 1]; w.prim(None, [(x0, y0, -3.6), (x1, y1, -3.6), (x1, y1, 3.6), (x0, y0, 3.6), (x0 * 3, y0 * 3, 0)], [(0, 1, 2, 3)], "st2")
    w.prim(None, [(-8.6, 8.2, -3.6), (8.6, 8.2, -3.6), (8.6, 8.2, 3.6), (-8.6, 8.2, 3.6), (0, 4, 0)], [(0, 1, 2, 3)], "st3")
    for sx in (-1, 1): w.box(None, [None, "st3", "st", "st2", "st", "st2"], sx * 7.9, 8.75, 0, .7, .55, 3.6)
    w.turned(None, [(8.2, 3.5), (9.2, 3.3), (15.4, 2.5)], 8, 'y', (0, 0, 0), lambda i, q: None if i < 0 else "st2" if i == 0 else "wall" if q in (0, 1, 2, 3, 7) else "wall2", math.pi / 8); w.turned(None, [(15.4, 3.0), (16.1, 2.7), (19.0, 0)], 8, 'y', (0, 0, 0), lambda i, q: "cap" if q % 2 else "cap2", math.pi / 8)
    w.box(None, "wood", 0, 14.4, 2.9, .30, .30, 1.4)
    for x, y, z, hx, hz in ((0, 10.6, 3.12, .5, .06), (0, 10.6, -3.12, .5, .06), (3.05, 12, 0, .06, .5), (-3.05, 12, 0, .06, .5)): w.box(None, "glow", x, y, z, hx, .75, hz)
    w.write("mill")
    S = M(dict(sail=(252, 248, 236), sail2=(224, 210, 188), arm=(124, 82, 56), hub=(198, 72, 56)))      # its sails, 13 m long; they come down in front of the arch
    for t in range(4):
        a = t * math.pi / 2; c, z = math.cos(a), math.sin(a); f = lambda u, v, d: (u * c - v * z, u * z + v * c, d); q = lambda p, d: [f(u, v, d) for u, v in p]
        S.prim(None, q([(-.20, 0), (.20, 0), (.14, 13.2), (-.14, 13.2)], .14) + q([(-.20, 0), (.20, 0), (.14, 13.2), (-.14, 13.2)], -.14), [(0, 1, 2, 3), (4, 5, 6, 7), (0, 3, 7, 4), (1, 2, 6, 5), (2, 3, 7, 6)], "arm")
        for i in range(5):
            y0, y1 = 3.0 + i * 2.02, 4.86 + i * 2.02; P = [(.18, y0), (1.7, y0), (1.7, y1), (.18, y1)]; S.prim(None, q(P, .03) + [f(.8, y0 + 1, -.8)], [(0, 1, 2, 3)], "sail" if i % 2 == 0 else "sail2"); S.prim(None, q(P, -.03) + [f(.8, y0 + 1, .8)], [(0, 1, 2, 3)], "sail2" if i % 2 == 0 else "sail")
    S.box(None, "hub", 0, 0, 0, .55, .55, .34); S.write("sails")
    o = M(dict(bark=(128, 88, 60), bark2=(98, 66, 52), a=(104, 170, 74), b=(76, 138, 66), c=(54, 108, 62), d=(140, 196, 86)))      # the old oak, twenty metres across
    o.turned(None, [(-1, 2.6), (1.2, 1.5), (6.4, 1.15)], 7, 'y', (0, 0, 0), lambda i, q: None if i < 0 else "bark" if q % 2 else "bark2")
    for sx, sz, l in ((1, .2, 5.4), (-.9, .5, 5.0), (.1, -1, 4.6)): o.prim(None, [(sx * .5 - .4, 4.4, sz * .5), (sx * .5 + .4, 4.4, sz * .5), (sx * .5, 5.4, sz * .5 + .4), (sx * l - .2, 7.4, sz * l), (sx * l + .2, 7.4, sz * l), (sx * l, 7.8, sz * l + .2)], [(0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], ["bark2", "bark", "bark"])
    for x, y, z, r, ph in ((0, 9.6, 0, 6.0, 0), (5.4, 8.0, 1.0, 3.9, .4), (-4.8, 8.3, 2.4, 4.1, .2), (.6, 8.0, -4.9, 3.8, .6), (.8, 13.0, .4, 3.7, .3)):
        o.turned(None, [(-r * .55, r * .55), (-r * .15, r), (r * .30, r * .86), (r * .62, r * .34)], 8, 'y', (x, y, z), lambda i, q: "c" if i == -1 else "d" if i == -2 else ("c", "b", "a")[i] if q % 2 else ("c", "a", "d")[i], ph)
    o.write("oak")
    h = M(dict(a=(250, 242, 222), a2=(216, 200, 180), beam=(128, 86, 62), roof=(206, 92, 66), roof2=(164, 66, 58), win=(110, 152, 180), sill=(255, 214, 90), door=(74, 122, 120), st=(168, 162, 152)))      # a cottage, its gable to +Z
    h.box(None, "st", 0, .2, 0, 2.9, .9, 3.7); h.box(None, ["a2", "a2", "a2", "a", "a", "a2"], 0, 2.3, 0, 2.75, 1.5, 3.5)
    for z in (-3.5, 3.5): h.prim(None, [(-2.75, 3.8, z), (2.75, 3.8, z), (0, 6.6, z), (0, 4, 0)], [(0, 1, 2)], "a"); h.box(None, "beam", 0, 3.8, z * 1.004, 2.75, .12, .05)
    for sx in (-1, 1): h.prim(None, [(0, 7.0, -4.1), (0, 7.0, 4.1), (sx * 3.5, 3.35, 4.1), (sx * 3.5, 3.35, -4.1), (0, 6.6, -4.1), (0, 6.6, 4.1), (sx * 3.5, 2.95, 4.1), (sx * 3.5, 2.95, -4.1)], [(0, 1, 2, 3), (4, 5, 6, 7), (1, 2, 6, 5), (0, 3, 7, 4), (2, 3, 7, 6)], ["roof" if sx > 0 else "roof2", "roof2", "beam", "beam", "roof2"])
    h.box(None, "st", -1.4, 6.6, -1.6, .5, 1.3, .5); h.box(None, "door", -.9, 2.0, 3.56, .55, 1.15, .05)
    for x, y, z in ((1.2, 2.5, 3.56), (.2, 5.0, 3.56), (0, 2.5, -3.56)): h.box(None, "win", x, y, z, .55, .5, .05); h.box(None, "sill", x, y - .62, z, .65, .12, .12)
    for sx in (-1, 1): [h.box(None, "win", sx * 2.80, 2.4, z, .05, .5, .6) for z in (-1.7, 1.7)]
    h.write("cottage")
    def church(m, name):                                      # a nave, a tower with a tall roof
        m.box(None, ["a2", "a2", "a2", "a", "a", "a2"], 0, 2.6, 0, 2.9, 3.2, 5.0)
        for z in (-5.0, 5.0): m.prim(None, [(-2.9, 5.8, z), (2.9, 5.8, z), (0, 9.2, z), (0, 4, 0)], [(0, 1, 2)], "a2" if z < 0 else "a")
        for sx in (-1, 1): m.prim(None, [(0, 9.6, -5.4), (0, 9.6, 5.4), (sx * 3.6, 5.4, 5.4), (sx * 3.6, 5.4, -5.4), (0, 9.2, -5.4), (0, 9.2, 5.4), (sx * 3.6, 5.0, 5.4), (sx * 3.6, 5.0, -5.4)], [(0, 1, 2, 3), (4, 5, 6, 7), (1, 2, 6, 5), (0, 3, 7, 4), (2, 3, 7, 6)], ["roof" if sx > 0 else "roof2", "roof2", "roof2", "roof2", "roof2"]); [m.box(None, "win", sx * 2.95, 3.4, z, .05, 1.1, .45) for z in (-2.8, 0, 2.8)]
        m.box(None, ["a2", "a2", "a2", "a", "a", "a2"], 0, 6.2, 6.6, 1.9, 6.8, 1.9); m.box(None, "a2", 0, 13.1, 6.6, 2.15, .22, 2.15); m.prim(None, [(-2.1, 13.3, 4.5), (2.1, 13.3, 4.5), (2.1, 13.3, 8.7), (-2.1, 13.3, 8.7), (0, 20.5, 6.6)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], ["roof2", "roof", "roof", "roof2"]); m.box(None, "gold", 0, 20.7, 6.6, .22, .45, .22)
        m.box(None, "door", 0, 1.6, 8.54, .8, 1.5, .05); m.box(None, "win", 0, 11.2, 8.54, .6, 1.0, .05); [m.box(None, "win", sx * 1.94, 11.2, 6.6, .05, 1.0, .6) for sx in (-1, 1)]; m.box(None, "gold", 0, 8.4, 8.54, .7, .7, .05); m.write(name)
    church(M(dict(a=(244, 238, 224), a2=(206, 196, 184), roof=(110, 118, 140), roof2=(82, 90, 116), win=(96, 140, 176), gold=(252, 208, 80), door=(140, 88, 60))), "church")
    church(M(dict(a=(224, 150, 104), a2=(178, 108, 90), roof=(248, 251, 255), roof2=(210, 224, 246), win=(255, 216, 120), gold=(252, 208, 80), door=(120, 66, 60))), "chapel")
    b = M(dict(wood=(186, 82, 62), wood2=(146, 58, 54), beam=(240, 226, 200), roof=(110, 98, 100), roof2=(84, 74, 84), dark=(92, 52, 52)))      # a length of covered bridge, 4.4 m; the road runs along Z
    for sx in (-1, 1):
        b.box(None, ["dark", "beam", "wood2", "wood", "wood", "wood2"], sx * 5.05, 1.0, 0, .14, 1.2, 2.2); b.box(None, ["dark", "beam", "wood2", "wood", "wood", "wood2"], sx * 5.05, 4.5, 0, .14, .55, 2.2)
        for z in (-1.95, .25): b.box(None, "beam", sx * 5.05, 3.0, z, .20, 2.0, .20)
        b.prim(None, [(0, 8.0, -2.3), (0, 8.0, 2.3), (sx * 6.0, 4.75, 2.3), (sx * 6.0, 4.75, -2.3), (0, 7.6, -2.3), (0, 7.6, 2.3), (sx * 6.0, 4.4, 2.3), (sx * 6.0, 4.4, -2.3)], [(0, 1, 2, 3), (4, 5, 6, 7), (1, 2, 6, 5), (0, 3, 7, 4), (2, 3, 7, 6)], ["roof" if sx > 0 else "roof2", "dark", "beam", "beam", "roof2"])
    b.box(None, "beam", 0, 5.2, -1.95, 4.95, .16, .16); b.write("cover")
    b = M(dict(a=(236, 78, 66), b=(252, 214, 84), c=(250, 244, 228), d=(66, 140, 206), rope=(110, 80, 64), bas=(176, 116, 70), bas2=(134, 84, 58)))      # a hot-air balloon, its basket below; the origin is the middle of the balloon
    b.turned(None, [(-6.6, 1.0), (-3.6, 3.7), (0, 5.2), (3.2, 4.4), (5.2, 2.0), (5.7, .3)], 10, 'y', (0, 0, 0), lambda i, q: "c" if i < 0 or i == 4 else "d" if i == 2 and q % 2 else ("a", "b")[q % 2]); b.box(None, ["bas2", "rope", "bas2", "bas", "bas", "bas2"], 0, -9.3, 0, .9, .75, .9)
    for sx in (-1, 1): [b.box(None, "rope", sx * .8, -7.6, z * .8, .06, 1.1, .06) for z in (-1, 1)]
    b.write("hotair")
    t = M(dict(bark=(146, 98, 62), bark2=(104, 68, 50), hi=(178, 124, 78), worn=(214, 172, 116), worn2=(192, 148, 96), end=(238, 202, 142), ring=(196, 148, 96), earth=(120, 82, 60), leaf=(118, 184, 78), leaf2=(74, 134, 64)))      # a fallen tree to drive along: 23 m of it lies along Z; its top is worn flat, at 0. The roots stand at -Z, the broken end is at +Z
    HW = 1.95; secs = [(-11.5, 1.22), (-7.5, 1.02), (2, .98), (11.5, .88)]; ang = [math.radians(a) for a in (48, 12, -28, -68, -112, -152, -192, -228)]
    def cut(z, k): R = 2.75 * k; return [(HW * (1 if q == 0 else -1), 0, z) if q in (0, 7) else (math.cos(a) * R, -1.9 + math.sin(a) * R, z) for q, a in enumerate(ang)]
    V = [p for z, k in secs for p in cut(z, k)]; F = []; Q = []
    for e in range(3):
        for q in range(7): F.append((e * 8 + q, e * 8 + q + 1, e * 8 + 8 + q + 1, e * 8 + 8 + q)); Q.append(("hi", "bark", "bark2", "bark2", "bark2", "bark", "hi")[(q + 0) % 7] if (e + q) % 3 else "bark")
    F += [tuple(range(8)), tuple(range(24, 32))]; Q += ["earth", "end"]; t.prim(None, V, F, Q)
    for k in range(6): z0, z1 = -11.5 + k * 23 / 6, -11.5 + (k + 1) * 23 / 6; [t.prim(None, [(x0, 0, z0), (x1, 0, z0), (x1, 0, z1), (x0, 0, z1), (0, -3, (z0 + z1) / 2)], [(0, 1, 2, 3)], c) for x0, x1, c in ((-HW, -.9 - .2 * (k % 2), "hi"), (-.9 - .2 * (k % 2), .8 + .3 * (k % 2), "worn"), (.8 + .3 * (k % 2), HW, "worn2"))]
    for a, l, w in ((62, 4.9, .55), (28, 5.0, .6), (-8, 4.4, .55), (-50, 3.8, .5), (-130, 3.8, .5), (-172, 4.5, .55), (-206, 5.2, .6), (-240, 4.7, .55)):      # the roots, all round but not across the way
        c, q = math.cos(math.radians(a)), math.sin(math.radians(a)); r0 = 2.3; bx, by = c * r0, -1.9 + q * r0; t.prim(None, [(bx - q * w, by + c * w, -11.6), (bx + q * w, by - c * w, -11.6), (bx, by, -10.2), (c * l, -1.9 + q * l, -12.6)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], ["earth", "bark2", "hi"])
    for x, y, z, l in ((2.0, -1.0, 6.5, 1), (-2.0, -1.2, 9.2, -1)):      # two broken branches with leaves on them
        t.prim(None, [(x, y - .3, z - .3), (x, y + .3, z), (x, y - .3, z + .3), (x + l * 2.4, y + 1.1, z + 1.3)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "bark"); t.turned(None, [(-1.1, .5), (0, 1.5), (1.0, .5)], 6, 'y', (x + l * 2.6, y + 1.3, z + 1.5), lambda i, q: "leaf" if i in (1, -2) else "leaf2")
    t.write("trunk")
def desert():
    g = M(dict(wood=(170, 108, 70), wood2=(124, 74, 58), hi=(212, 150, 98), iron=(92, 84, 104), white=(250, 238, 212), red=(206, 70, 50), lamp=(255, 222, 130)))      # start: the frame of an old mine, its wheel on top
    for sx in (-1, 1):
        for z in (-1.3, 1.3): g.prim(None, [(sx * 7.6 + a, -1, z * 1.3 + b) for a, b in ((-.3, -.3), (.3, -.3), (.3, .3), (-.3, .3))] + [(sx * 6.2 + a, 7.6, z * .6 + b) for a, b in ((-.24, -.24), (.24, -.24), (.24, .24), (-.24, .24))], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["wood2", "wood", "wood", "wood2"])
        g.box(None, "wood2", sx * 6.95, 3.4, 0, .16, .2, 1.4); g.box(None, "lamp", sx * 5.7, 4.6, 0, .22, .30, .22, .7, .7); g.box(None, "iron", sx * 5.7, 5.0, 0, .26, .10, .26)
    g.box(None, ["wood2", "hi", "wood2", "wood", "wood", "wood2"], 0, 7.8, 0, 7.4, .30, 1.0); g.box(None, "wood", 0, 5.2, 0, 6.3, .14, .20); g.box(None, "white", 0, 6.3, 0, 5.4, .86, .12); g.squares(5.2, 5.58, 1.44, .12)
    g.turned(None, [(-.18, 1.5), (.18, 1.5)], 10, 'x', (0, 9.9, 0), lambda i, q: "red" if i < 0 else "iron"); g.turned(None, [(-.24, .5), (.24, .5)], 8, 'x', (0, 9.9, 0), lambda i, q: "white" if i < 0 else "iron"); [g.box(None, "wood2", sx * .6, 9.0, 0, .14, 1.1, .22) for sx in (-1, 1)]
    g.write("gate_dust")
    C = dict(a=(218, 122, 76), b=(240, 160, 104), c=(180, 88, 66), d=(150, 68, 64), top=(250, 194, 136))
    def ring(m, prof, cx, cz, n, ph, st="abcadb"):            # rock in bands, each a little wider or narrower than the last
        for i in range(len(prof) - 1): c = st[i % len(st)]; m.turned(None, [prof[i], prof[i + 1]], n, 'y', (cx, 0, cz), lambda e, q: ("top" if e == -2 else "d") if e < 0 else c if q % 3 else dict(a="c", b="a", c="d", d="d")[c], ph)
    r = M(C); ring(r, [(-1, 3.6), (1.4, 2.6), (3.4, 1.7), (5.2, 1.0)], 0, 0, 8, .2); ring(r, [(5.2, 1.6), (6.2, 3.9), (8.0, 4.6), (9.6, 4.1), (10.6, 2.7)], .5, .2, 8, .5, "cabd"); r.write("balance")      # a great stone on a thin foot
    n = M(C); ring(n, [(-2, 5.6), (2, 4.4), (5, 4.6), (9, 3.4), (12, 3.7), (17, 2.6), (20, 2.9), (24, 2.0), (26, 1.2)], 0, 0, 8, .1); ring(n, [(-2, 3.6), (3, 2.8), (6, 3.0), (11, 1.7), (13, 1.0)], 4.6, 1.4, 7, .6, "bacd"); n.write("needle")      # a needle, 26 m
    p = M(dict(a=(236, 176, 122), a2=(196, 128, 96), top=(255, 214, 160), dark=(96, 52, 56), wood=(140, 88, 62), blue=(64, 150, 170)))      # a village of clay houses, one on another; it faces +Z
    for x, y, z, hx, hy, hz in ((0, 1.6, 0, 8.0, 2.4, 3.6), (-2.6, 5.6, -.8, 4.8, 1.6, 2.6), (4.6, 5.2, -1.0, 2.0, 1.2, 2.2), (-3.6, 8.6, -1.2, 2.6, 1.4, 1.9)):
        p.box(None, [None, "top", "a2", "a", "a", "a2"], x, y, z, hx, hy, hz, .96, .96); [p.box(None, "wood", x + hx * f, y + hy * .62, z + hz * .97, .12, .12, .5) for f in (-.6, .6)] if hx > 4 else None
    for x, y, z, hx, hy, c in ((-5.4, 1.0, 3.62, .6, 1.2, "blue"), (.2, 1.0, 3.62, .6, 1.2, "dark"), (4.9, 1.8, 3.60, .5, .5, "dark"), (-2.2, 1.8, 3.60, .5, .5, "dark"), (-5.0, 5.2, 1.82, .5, 1.0, "dark"), (-1.0, 5.6, 1.80, .45, .45, "dark"), (4.6, 5.0, 1.22, .45, .9, "blue"), (-3.6, 8.3, .72, .5, .9, "dark")): p.box(None, c, x, y, z, hx, hy, .06) if (x, y) not in ((-1.0, 5.6), (4.9, 1.8)) else None
    for x, y0, y1, z in ((2.4, 1.0, 5.2, 4.2), (-6.4, 4.0, 8.0, 2.4)): [p.box(None, "wood", x + d, (y0 + y1) / 2, z, .07, (y1 - y0) / 2, .07) for d in (-.35, .35)]; [p.box(None, "wood", x, y0 + .6 + k * 1.1, z, .28, .06, .06) for k in range(4)]
    p.write("pueblo")
    s = M(dict(bone=(250, 238, 210), bone2=(214, 192, 164), dark=(90, 56, 60)))      # a steer's skull on a post
    s.box(None, "dark", 0, 1.0, 0, .14, 1.4, .14); s.box(None, ["bone2", "bone", "bone2", "bone", "bone", "bone2"], 0, 2.9, .1, .55, .6, .35, .8, .8); s.box(None, ["bone2", "bone", "bone2", "bone", "bone", "bone2"], 0, 2.1, .2, .30, .45, .26)
    for sx in (-1, 1): s.box(None, "dark", sx * .28, 2.85, .45, .14, .16, .04); s.prim(None, [(sx * .4, 3.0, 0), (sx * .4, 3.4, 0), (sx * .4, 3.2, .3), (sx * 1.6, 3.2, 0), (sx * 1.6, 3.5, 0), (sx * 1.6, 3.35, .2)], [(0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], "bone"); s.prim(None, [(sx * 1.6, 3.2, 0), (sx * 1.6, 3.5, 0), (sx * 1.6, 3.35, .2), (sx * 2.1, 4.3, 0)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "bone2")
    s.write("steer")
def snow():
    g = M(dict(ice=(150, 206, 240), ice2=(110, 166, 220), hi=(226, 246, 255), snow=(250, 252, 255), snow2=(206, 222, 246), red=(222, 60, 64), wood=(150, 96, 66), lamp=(255, 220, 130)))      # start: two pillars of cut ice, crossed skis on top
    for sx in (-1, 1):
        g.box(None, ["ice2", "hi", "ice2", "ice", "ice", "ice2"], sx * 6.5, 1.6, 0, 1.05, 2.6, 1.05, .9, .9); g.box(None, ["ice2", "hi", "ice2", "hi", "ice", "ice2"], sx * 6.5, 5.6, 0, .85, 1.4, .85, .92, .92); g.box(None, "lamp", sx * 6.5, 5.6, 0, .35, .6, .90); g.box(None, ["snow2", "snow", "snow2", "snow", "snow", "snow2"], sx * 6.5, 7.25, 0, 1.0, .26, 1.0, .8, .8); g.box(None, ["snow2", "snow", "snow2", "snow", "snow", "snow2"], sx * 6.5, 4.24, 0, 1.12, .10, 1.12)
    g.box(None, "wood", 0, 6.95, 0, 5.6, .14, .22); g.box(None, "red", 0, 6.0, 0, 5.6, .92, .12); g.squares(5.3, 5.28, 1.44, .12)
    for sx in (-1, 1): g.prim(None, [(sx * -2.4, 6.9, sx * .1), (sx * -2.0, 6.9, sx * .1), (sx * 2.5, 10.3, sx * .1), (sx * 2.1, 10.5, sx * .1), (sx * -2.4, 6.9, sx * .1 + .12), (sx * -2.0, 6.9, sx * .1 + .12), (sx * 2.5, 10.3, sx * .1 + .12), (sx * 2.1, 10.5, sx * .1 + .12)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], "red")
    g.write("gate_snow")
    m = M(dict(w=(250, 252, 255), w2=(212, 226, 248), dark=(52, 50, 66), nose=(250, 146, 50), scarf=(226, 62, 66), stick=(120, 80, 60)))      # a snowman, eight metres
    for y, r in ((1.6, 2.1), (4.3, 1.5), (6.4, 1.05)): m.turned(None, [(y - r * .85, r * .5), (y - r * .35, r * .95), (y + r * .35, r * .95), (y + r * .85, r * .5)], 8, 'y', (0, 0, 0), lambda i, q: "w2" if i in (0, -1) or q in (4, 5, 6) else "w")
    m.turned(None, [(5.15, 1.15), (5.6, 1.1)], 8, 'y', (0, 0, 0), lambda i, q: "scarf"); m.box(None, "scarf", .7, 4.6, 1.35, .28, .8, .12); m.turned(None, [(7.2, 1.25), (7.4, 1.25)], 8, 'y', (0, 0, 0), lambda i, q: "dark"); m.turned(None, [(7.4, .84), (7.75, .85)], 8, 'y', (0, 0, 0), lambda i, q: "scarf"); m.turned(None, [(7.75, .8), (8.7, .85)], 8, 'y', (0, 0, 0), lambda i, q: "dark")
    m.prim(None, [(-.2, 6.2, .9), (.2, 6.2, .9), (0, 6.6, .9), (0, 6.3, 2.2)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "nose"); [m.box(None, "dark", sx * .38, 6.75, .98, .13, .15, .08) for sx in (-1, 1)]; [m.box(None, "dark", 0, y, z, .15, .15, .10) for y, z in ((3.7, 1.45), (4.4, 1.45), (1.9, 2.02))]
    for sx in (-1, 1): m.prim(None, [(sx * 1.2, 4.4, -.12), (sx * 1.2, 4.7, 0), (sx * 1.2, 4.4, .12), (sx * 3.6, 6.0, -.06), (sx * 3.6, 6.2, 0), (sx * 3.6, 6.0, .06)], [(0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], "stick")
    m.write("snowman")
    l = M(dict(st=(96, 112, 146), st2=(70, 84, 120), hi=(150, 168, 196), red=(226, 74, 66), snow=(248, 251, 255)))      # a pylon of the lift, the top of its arm at 0; the cable runs along Z
    l.turned(None, [(-44, .95), (-.6, .45)], 6, 'y', (0, 0, 0), lambda i, q: None if i < 0 else ("st", "hi", "st2")[q % 3]); l.box(None, ["st2", "snow", "st2", "st", "st", "st2"], 0, -.35, 0, 3.2, .28, .35)
    for sx in (-1, 1): l.box(None, "red", sx * 2.9, -.02, 0, .22, .20, 1.0)
    l.write("pylon")
    c = M(dict(a=(236, 84, 70), a2=(188, 56, 62), glass=(120, 176, 214), roof=(250, 250, 252), arm=(80, 92, 120)))      # one cabin of the lift; its hook is at 0
    c.box(None, ["a2", "a2", "a2", "a", "a", "a2"], 0, -3.9, 0, 1.05, .65, 1.35); c.box(None, "glass", 0, -2.8, 0, 1.0, .5, 1.3); c.box(None, ["a2", "roof", "roof", "roof", "roof", "roof"], 0, -2.1, 0, 1.15, .20, 1.45, .8, .85); c.box(None, "arm", 0, -1.0, 0, .10, 1.0, .10); [c.box(None, "a", sx * .98, -2.8, z, .10, .5, .10) for sx in (-1, 1) for z in (-1.25, 1.25)]; c.write("gondola")
    t = M(dict(a=(250, 176, 50), a2=(212, 128, 42), glass=(96, 140, 180), dk=(56, 58, 78), dk2=(84, 88, 110), bl=(214, 224, 238), bl2=(160, 176, 200), lamp=(255, 244, 190), red=(230, 70, 60)))      # the snow groomer, its blade to +Z
    for sx in (-1, 1): t.prim(None, [(sx * 1.05, 0, -1.7), (sx * 1.05, .95, -2.2), (sx * 1.05, .95, 1.9), (sx * 1.05, 0, 1.4), (sx * 1.95, 0, -1.7), (sx * 1.95, .95, -2.2), (sx * 1.95, .95, 1.9), (sx * 1.95, 0, 1.4)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6)], ["dk", "dk2", "dk", "dk2", "dk"])
    t.box(None, ["a2", "a", "a2", "a", "a", "a2"], 0, 1.35, -.6, 1.5, .55, 1.6); t.box(None, ["a2", "a", "glass", "glass", "glass", "glass"], 0, 2.5, .35, 1.2, .65, .95, .86, .8); t.box(None, "a", 0, 3.25, .30, 1.1, .12, .85); t.box(None, "red", 0, 3.5, .3, .2, .16, .2); [t.box(None, "lamp", sx * .8, 3.0, 1.15, .22, .18, .12) for sx in (-1, 1)]
    t.prim(None, [(-2.4, -.05, 2.5), (2.4, -.05, 2.5), (2.4, 1.25, 2.9), (-2.4, 1.25, 2.9), (-2.4, -.05, 2.3), (2.4, -.05, 2.3), (2.4, 1.25, 2.6), (-2.4, 1.25, 2.6)], [(0, 1, 2, 3), (4, 5, 6, 7), (2, 3, 7, 6), (0, 3, 7, 4), (1, 2, 6, 5)], ["bl", "bl2", "bl", "bl2", "bl2"]); [t.box(None, "dk2", sx * .8, .6, 2.1, .12, .12, .5) for sx in (-1, 1)]; t.write("groomer")
GATE = dict(white=(250, 246, 232))
def feast():                                                  # Lantern Steps
    LC = dict(red=(240, 74, 58), red2=(196, 48, 54), gold=(255, 214, 96), glow=(255, 238, 160), org=(255, 150, 60), pink=(246, 120, 160), rope=(70, 54, 84))
    def lantern(m, x, y, z, r, c, c2): m.turned(None, [(y - r, r * .45), (y - r * .35, r), (y + r * .35, r), (y + r, r * .45)], 6, 'y', (x, 0, z), lambda i, q: "gold" if i < 0 else "glow" if i == 1 and q % 2 == 0 else c if q % 2 else c2)
    g = M(dict(wood=(170, 60, 58), wood2=(118, 40, 56), hi=(224, 96, 76), **GATE, **LC))      # start: a red gate with two roofs and big lanterns
    for sx in (-1, 1):
        g.turned(None, [(-.2, .42), (8.2, .34)], 6, 'y', (sx * 5.5, 0, 0), lambda i, q: None if i < 0 else ("wood", "wood2", "hi")[q % 3]); lantern(g, sx * 4.4, 3.7, 0, .62, "red", "org"); g.box(None, "rope", sx * 4.4, 4.7, 0, .05, .5, .05)
    g.box(None, "wood", 0, 5.1, 0, 5.6, .16, .20); g.box(None, "white", 0, 6.12, 0, 5.4, .86, .12); g.squares(5.2, 5.4, 1.44, .12)
    g.prim(None, [(-6.4, 7.3, -.8), (6.4, 7.3, -.8), (6.4, 7.3, .8), (-6.4, 7.3, .8), (-6.0, 8.3, 0), (6.0, 8.3, 0), (-7.4, 7.9, 0), (7.4, 7.9, 0)], [(0, 1, 5, 4), (3, 2, 5, 4), (0, 1, 2, 3), (0, 4, 6), (3, 4, 6), (0, 3, 6), (1, 5, 7), (2, 5, 7), (1, 2, 7)], ["wood2", "hi", "wood2", "gold", "gold", "wood2", "gold", "gold", "wood2"]); g.write("gate_lantern")
    l = M(LC)                                                 # five lanterns on a rope over the lane; the ends of the rope are at 0
    P = [(-4.9, 0), (-3.4, -.75), (-1.7, -1.2), (0, -1.35), (1.7, -1.2), (3.4, -.75), (4.9, 0)]
    for a, b in zip(P, P[1:]): l.prim(None, [(a[0], a[1], 0), (b[0], b[1], 0), (b[0], b[1] + .10, 0), (a[0], a[1] + .10, 0), ((a[0] + b[0]) / 2, a[1], -1)], [(0, 1, 2, 3)], "rope"); l.prim(None, [(a[0], a[1], -.02), (b[0], b[1], -.02), (b[0], b[1] + .10, -.02), (a[0], a[1] + .10, -.02), ((a[0] + b[0]) / 2, a[1], 1)], [(0, 1, 2, 3)], "rope")
    for k, (x, y) in enumerate(P[1:-1]): lantern(l, x, y - .55, 0, .50 + .08 * (k == 2), *(("red", "org"), ("org", "gold"), ("pink", "red"), ("org", "gold"), ("red", "org"))[k])
    l.write("lanterns")
    p = M(dict(iron=(74, 62, 98), iron2=(52, 44, 76), **LC)); p.turned(None, [(0, .5), (.5, .22), (4.95, .15)], 6, 'y', (0, 0, 0), lambda i, q: "iron" if q % 2 else "iron2", .26); p.box(None, "iron", 0, 4.58, 0, 1.33, .11, .09); [lantern(p, sx * 1.15, 3.9, 0, .52, "red", "org") for sx in (-1, 1)]; p.write("lantpost")
    f = M(dict(st=(168, 160, 190), st2=(126, 118, 154), st3=(206, 198, 220), wat=(96, 186, 230), wat2=(188, 232, 250)))      # the fountain on the square
    f.turned(None, [(-1, 3.3), (1.0, 3.3), (1.0, 2.7)], 10, 'y', (0, 0, 0), lambda i, q: "wat" if i == -2 else "st3" if i == 1 else "st" if q % 2 else "st2"); f.turned(None, [(1.0, 2.8), (1.06, 2.8), (1.06, 0)], 10, 'y', (0, 0, 0), lambda i, q: "wat"); f.turned(None, [(1.0, .5), (2.8, .4)], 6, 'y', (0, 0, 0), lambda i, q: "st" if q % 2 else "st2"); f.turned(None, [(2.7, .6), (3.2, 1.6), (3.35, 1.6)], 8, 'y', (0, 0, 0), lambda i, q: "wat" if i == -2 else "st3" if i else "st2"); f.turned(None, [(3.35, .35), (4.8, .16), (5.0, .0)], 6, 'y', (0, 0, 0), lambda i, q: "wat2")
    for k in range(4): a = k * math.pi / 2 + .4; f.prim(None, [(math.cos(a - .12) * 1.6, 3.3, math.sin(a - .12) * 1.6), (math.cos(a + .12) * 1.6, 3.3, math.sin(a + .12) * 1.6), (math.cos(a + .1) * 2.4, 1.05, math.sin(a + .1) * 2.4), (math.cos(a - .1) * 2.4, 1.05, math.sin(a - .1) * 2.4), (0, 2, 0)], [(0, 1, 2, 3)], "wat2"); f.prim(None, [(math.cos(a - .12) * 1.55, 3.3, math.sin(a - .12) * 1.55), (math.cos(a + .12) * 1.55, 3.3, math.sin(a + .12) * 1.55), (math.cos(a + .1) * 2.35, 1.05, math.sin(a + .1) * 2.35), (math.cos(a - .1) * 2.35, 1.05, math.sin(a - .1) * 2.35), (math.cos(a) * 9, 4, math.sin(a) * 9)], [(0, 1, 2, 3)], "wat2")      # seen from behind too
    f.write("fountain")
    b = M(dict(a=(196, 178, 190), a2=(140, 122, 156), roof=(190, 66, 66), roof2=(134, 46, 62), glow=(255, 224, 130), gold=(255, 206, 90), dark=(60, 46, 80)))      # the bell tower over the town
    b.box(None, [None, "a", "a2", "a", "a", "a2"], 0, 8, 0, 2.7, 9, 2.7, .92, .92); b.box(None, "a", 0, 17.2, 0, 3.1, .3, 3.1); [b.box(None, ["a2", "a", "a2", "a", "a", "a2"], x * 2.2, 19.4, z * 2.2, .45, 2.0, .45) for x in (-1, 1) for z in (-1, 1)]; b.turned(None, [(18.2, 1.3), (18.8, 1.0), (20.3, .7), (20.9, .2)], 7, 'y', (0, 0, 0), lambda i, q: "gold" if q % 2 else "roof"); b.box(None, "a", 0, 21.6, 0, 3.0, .25, 3.0); b.prim(None, [(-3.4, 21.8, -3.4), (3.4, 21.8, -3.4), (3.4, 21.8, 3.4), (-3.4, 21.8, 3.4), (0, 28, 0)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4), (0, 1, 2, 3)], ["roof2", "roof", "roof", "roof2", "dark"]); b.box(None, "gold", 0, 28.3, 0, .22, .6, .22)
    for a in range(4):
        q = lambda x, y, z: [(x, y, z), (z, y, -x), (-x, y, -z), (-z, y, x)][a]; b.prim(None, [q(math.cos(k * math.tau / 10) * 1.7, 13.2 + math.sin(k * math.tau / 10) * 1.7, 2.62) for k in range(10)] + [(0, 13, 0)], [tuple(range(10))], "glow"); b.prim(None, [q(-.12, 13.1, 2.70), q(.12, 13.1, 2.70), q(.12, 14.6, 2.70), q(-.12, 14.6, 2.70), (0, 13, 0)], [(0, 1, 2, 3)], "dark"); b.prim(None, [q(0, 13.05, 2.70), q(0, 13.3, 2.70), q(1.0, 13.0, 2.70), q(1.0, 12.8, 2.70), (0, 13, 0)], [(0, 1, 2, 3)], "dark")
        for y in (4, 8.5): b.prim(None, [q(-.5, y, 2.78), q(.5, y, 2.78), q(.5, y + 1.6, 2.72), q(-.5, y + 1.6, 2.72), (0, y, 0)], [(0, 1, 2, 3)], "glow")
    b.write("belltower")
    s = M(dict(wood=(146, 92, 80), wood2=(102, 62, 72), a=(236, 86, 74), b=(250, 232, 200), fruit=(255, 170, 70), fruit2=(140, 210, 110), **LC))      # a market stall, its front to +Z
    s.box(None, ["wood2", "wood", "wood2", "wood", "wood", "wood2"], 0, .8, .4, 2.2, .8, .9)
    for sx in (-1, 1): [s.box(None, "wood2", sx * 2.1, 1.7, z, .10, 1.7, .10) for z in (-1.2, 1.4)]
    for k in range(6): x0, x1 = -2.5 + k * 5 / 6, -2.5 + (k + 1) * 5 / 6; s.prim(None, [(x0, 4.0, -1.5), (x1, 4.0, -1.5), (x1, 3.0, 2.2), (x0, 3.0, 2.2), (x0, 3.8, -1.5), (x1, 3.8, -1.5), (x1, 2.6, 2.2), (x0, 2.6, 2.2)], [(0, 1, 2, 3), (2, 3, 7, 6), (4, 5, 6, 7), (0, 1, 5, 4)] + ([(0, 3, 7, 4)] if k == 0 else []) + ([(1, 2, 6, 5)] if k == 5 else []), "a" if k % 2 else "b")
    for x, c in ((-1.4, "fruit"), (0, "fruit2"), (1.4, "fruit")): s.box(None, c, x, 1.8, .5, .55, .25, .55, .6, .6)
    lantern(s, 1.7, 2.1, 1.7, .36, "red", "org"); s.write("stall")
    D = dict(red=(236, 62, 56), red2=(178, 38, 56), gold=(255, 206, 70), wh=(255, 250, 236), dk=(52, 30, 50), grn=(80, 200, 150), org=(255, 146, 52), mouth=(140, 26, 50))
    d = M(D)                                                  # the paper dragon's head, looking to +Z; the ground is at 0
    d.box(None, ["red2", "red", "red2", "red", "red", "red2"], 0, 2.7, 0, 1.15, .75, 1.2, .8, .9); d.box(None, ["mouth", "red", "red", "gold", "red", "red2"], 0, 2.55, 1.9, .85, .42, .9, .85, .8); d.box(None, ["red2", "mouth", "red2", "gold", "red", "red2"], 0, 1.65, 1.6, .75, .20, 1.0)
    for sx in (-1, 1):
        d.box(None, "wh", sx * .62, 3.45, .75, .36, .36, .30); d.box(None, "dk", sx * .62, 3.42, 1.08, .16, .20, .06); d.box(None, "gold", sx * .5, 3.0, 2.6, .20, .20, .20); d.prim(None, [(sx * .6, 3.4, -.3), (sx * .95, 3.4, -.3), (sx * .75, 3.4, .2), (sx * 1.3, 4.9, -1.1)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "gold"); d.prim(None, [(sx * 1.0, 3.2, -.9), (sx * 1.0, 1.9, -.9), (sx * 2.3, 3.6, -1.7), (sx * 1.0, 2.5, -1.4)], [(0, 1, 2), (0, 3, 2), (1, 3, 2)], ["grn", "org", "org"])
        d.prim(None, [(sx * .4, 2.12, 2.7), (sx * .7, 2.12, 2.7), (sx * .55, 2.12, 2.4), (sx * .55, 1.75, 2.6)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "wh"); d.box(None, "dk", sx * .5, .8, -.2, .18, .8, .2)
    d.prim(None, [(-.5, 1.5, 2.3), (.5, 1.5, 2.3), (0, 1.5, 1.6), (0, .7, 2.5)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "grn"); d.write("dragon")
    e = M(D)                                                  # one length of its body with the legs of two dancers under it
    e.turned(None, [(-1.15, 1.0), (0, 1.2), (1.15, 1.0)], 7, 'z', (0, 2.35, 0), lambda i, q: "red2" if i < 0 else ("red", "org", "red", "gold")[(q + i * 2) % 4]); [e.prim(None, [(-.2, 3.3, z - .5), (.2, 3.3, z - .5), (0, 3.3, z + .5), (0, 4.2, z - .4)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "grn") for z in (-.55, .6)]
    for sx, z in ((-1, .35), (1, -.35)): e.box(None, "dk", sx * .45, .75, z, .18, .75, .2); e.box(None, "gold", sx * .45, .12, z + .12, .22, .14, .34)
    e.write("dragonb")
def mirrored(m, name):                                        # the same upside down, in the colours it has in the water
    W = (120, 156, 154); n = M({k: tuple(int(c * .66 + w * .20) for c, w in zip(v, W)) for k, v in m.mats.items()}); n.v = [(x, -y, z) for x, y, z in m.v]; n.f = [(q, c, (t[0], t[2], t[1])) for q, c, t in m.f]; n.hull = []; n.write(name, parts=0)
def marsh():                                                  # Mirror Marsh
    g = M(dict(wood=(150, 108, 72), wood2=(104, 72, 56), hi=(196, 150, 98), reed=(120, 156, 74), reed2=(84, 120, 62), cat=(128, 78, 52), **GATE))      # start: poles tied together, bulrushes at the feet
    for sx in (-1, 1):
        g.turned(None, [(-1.4, .36), (8.0, .28)], 6, 'y', (sx * 6.0, 0, 0), lambda i, q: "hi" if i == -2 else None if i < 0 else ("wood", "wood2", "wood")[q % 3])
        for k, (x, z, h) in enumerate(((6.6, .5, 3.4), (6.9, -.4, 2.7), (5.6, .7, 2.4), (7.3, .2, 3.9))): g.prim(None, [(sx * x - .07, 0, z), (sx * x + .07, 0, z), (sx * x, 0, z + .1), (sx * x + .1, h, z)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "reed" if k % 2 else "reed2"); g.box(None, "cat", sx * x + .08, h, z, .15, .45, .15)
    g.box(None, ["wood2", "hi", "wood2", "wood", "wood", "wood2"], 0, 7.2, 0, 7.0, .26, .28); g.box(None, "wood", 0, 5.1, 0, 5.9, .16, .20); g.box(None, "white", 0, 6.12, 0, 5.4, .86, .12); g.squares(5.2, 5.4, 1.44, .12); g.write("gate_marsh")
    f = M(dict(a=(106, 182, 70), a2=(66, 132, 62), hi=(160, 214, 88), bel=(244, 238, 186), eye=(255, 208, 62), eye2=(222, 160, 40), dk=(30, 36, 40), mo=(44, 88, 52), sp=(70, 124, 58)))      # the giant frog, looking to +Z: eyes on top, back legs folded up beside it, a pale throat
    f.loft(None, ["a2", "a", "hi", "a", "a2"] * 4 + ["a2", "a"], [(-2.3, .5, .3, .35, .7, 1.0), (-1.5, 1.5, .8, .3, 1.2, 1.9), (-.2, 1.8, 1.0, .35, 1.5, 2.7), (1.0, 1.75, 1.05, .7, 1.7, 2.75), (2.2, 1.0, .75, 1.2, 1.7, 2.1)])
    f.prim(None, [(-1.45, 1.35, 1.35), (1.45, 1.35, 1.35), (.95, 1.45, 2.25), (-.95, 1.45, 2.25), (-1.0, .45, .9), (1.0, .45, .9), (.6, .8, 2.0), (-.6, .8, 2.0)], [(2, 3, 7, 6), (4, 5, 6, 7), (0, 3, 7, 4), (1, 2, 6, 5)], ["bel", "bel", "bel", "bel"])      # the throat
    for sx in (-1, 1):
        f.turned(None, [(-.62, .30), (-.25, .62), (.25, .62), (.62, .30)], 7, 'z', (sx * 1.0, 3.0, .95), lambda i, q: "eye2" if i == -1 or q in (4, 5) else "eye"); f.box(None, "dk", sx * 1.0, 3.02, 1.60, .42, .13, .05); f.prim(None, [(sx * .45, 3.35, .55), (sx * 1.55, 3.35, .55), (sx * 1.6, 3.35, 1.45), (sx * .4, 3.35, 1.45), (sx * 1.0, 3.85, .95)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], ["a", "hi", "a", "hi"])      # eyes under heavy lids
        f.prim(None, [(sx * 1.5, .35, -2.0), (sx * 1.6, 1.5, -1.9), (sx * 2.1, 2.45, -.55), (sx * 2.75, 1.7, -.6), (sx * 2.5, .5, -1.9), (sx * 2.2, .5, .55), (sx * 2.7, .9, .4)], [(0, 1, 4), (1, 2, 3, 4), (2, 6, 3), (3, 6, 4), (4, 6, 5, 0), (0, 5, 2, 1), (2, 5, 6)], ["a2", "hi", "a", "a", "a2", "a2", "a"])      # thigh and shin, folded: the knee stands high
        f.prim(None, [(sx * 1.9, .02, -.9), (sx * 2.5, .02, -.9), (sx * 3.3, .02, 1.3), (sx * 2.6, .02, 1.7), (sx * 1.8, .02, 1.4), (sx * 2.3, .5, -.3)], [(0, 1, 5), (1, 2, 5), (2, 3, 5), (3, 4, 5), (4, 0, 5)], ["a2", "a", "hi", "hi", "a2"])      # the long back foot
        f.prim(None, [(sx * 1.2, 1.4, 1.1), (sx * 1.7, 1.3, .8), (sx * 1.6, 1.2, 1.4), (sx * 1.35, .1, 2.2), (sx * 1.75, .1, 2.1), (sx * 1.6, .1, 2.5)], [(0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], ["a2", "a", "hi"]); f.prim(None, [(sx * 1.2, .02, 1.95), (sx * 2.0, .02, 2.0), (sx * 2.1, .02, 2.8), (sx * 1.5, .02, 3.0), (sx * 1.0, .02, 2.7), (sx * 1.55, .3, 2.3)], [(0, 1, 5), (1, 2, 5), (2, 3, 5), (3, 4, 5), (4, 0, 5)], ["a2", "a", "hi", "hi", "a2"])      # arm and hand
    for x, y, z, r in ((0, 2.76, .2, .34), (-.55, 2.55, -.6, .26), (.6, 2.5, -.75, .28)): f.box(None, "sp", x, y, z, r, .06, r)
    f.write("frog")
    p = M(dict(a=(126, 184, 78), b=(96, 156, 70), rim=(172, 210, 104), rim2=(74, 124, 66), und=(150, 96, 92)))      # a lily pad to drive on, its top at 0, eight metres across, with a turned-up edge and a notch at the side
    n = 14; A = [math.radians(100 + k * 340 / n) for k in range(n + 1)]; q = lambda r, y, a: (math.cos(a) * r, y, math.sin(a) * r)
    for k in range(n): a, b = A[k], A[k + 1]; p.prim(None, [(0, 0, 0), q(4.0, 0, a), q(4.0, 0, b), (0, -3, 0)], [(0, 1, 2)], "a" if k % 2 else "b"); low = 1 if abs(math.sin((a + b) / 2)) < .97 else 1; p.prim(None, [q(4.0, 0, a), q(4.0, 0, b), q(4.25, .26, b), q(4.25, .26, a), (0, 1.2, 0)], [(0, 1, 2, 3)], "rim"); p.prim(None, [q(4.0, 0, a), q(4.0, 0, b), q(4.25, .26, b), q(4.25, .26, a), (0, -9, 0)], [(0, 1, 2, 3)], "rim"); p.prim(None, [q(4.25, .26, a), q(4.25, .26, b), q(3.7, -.5, b), q(3.7, -.5, a), (0, 0, 0)], [(0, 1, 2, 3)], "rim2" if k % 2 else "und")
    p.write("pad")
    b = M(dict(a=(250, 170, 200), b=(255, 214, 228), c=(228, 120, 168), y=(255, 214, 80)))      # a water lily in flower
    for n, r, y, w, c, ph in ((8, 2.3, 1.1, .75, ("a", "c"), 0), (7, 1.5, 1.8, .6, ("b", "a"), .3)):
        for k in range(n): a = k * math.tau / n + ph; u, v = math.cos(a), math.sin(a); b.prim(None, [(0, .1, 0), (u * r * .6 - v * w, y * .45, v * r * .6 + u * w), (u * r, y, v * r), (u * r * .6 + v * w, y * .45, v * r * .6 - u * w), (u * r * .5, y * .30, v * r * .5)], [(0, 1, 2), (0, 2, 3), (0, 1, 4), (0, 3, 4), (1, 2, 4), (2, 3, 4)], [c[0], c[0], c[1], c[1], c[1], c[1]])
    b.turned(None, [(.2, .5), (1.2, .4)], 6, 'y', (0, 0, 0), lambda i, q: "y"); b.write("bloom")
    h = M(dict(wall=(178, 128, 84), wall2=(130, 90, 68), roof=(206, 176, 104), roof2=(160, 128, 80), leg=(108, 78, 62), win=(255, 226, 140), dk=(74, 52, 52)))      # a house on stilts, its door to +Z
    [h.box(None, "leg", x, 2.0, z, .34, 4.0, .34) for x in (-2.6, 2.6) for z in (-2.4, 2.4)]; h.box(None, ["dk", "wall", "wall2", "wall", "wall", "wall2"], 0, 5.8, .6, 3.6, .2, 3.9); h.box(None, [None, None, "wall2", "wall", "wall", "wall2"], 0, 7.6, -.2, 2.7, 1.7, 2.6); h.prim(None, [(-3.7, 8.9, -3.6), (3.7, 8.9, -3.6), (3.7, 8.9, 3.4), (-3.7, 8.9, 3.4), (-1.2, 12.2, -.2), (1.2, 12.2, -.2)], [(0, 1, 5, 4), (1, 2, 5), (2, 3, 4, 5), (3, 0, 4), (0, 1, 2, 3)], ["roof2", "roof", "roof", "roof2", "dk"])
    h.box(None, "dk", 0, 7.2, 2.42, .6, 1.15, .06); [h.box(None, "win", sx * 1.7, 7.7, 2.42, .5, .5, .06) for sx in (-1, 1)]; [h.box(None, "win", sx * 2.72, 7.7, -.2, .06, .5, .7) for sx in (-1, 1)]; [h.box(None, "leg", x, 6.6, 4.3, .15, .6, .15) for x in (-3.3, 3.3)]; h.box(None, "leg", 0, 7.2, 4.3, 3.5, .16, .16); h.write("stilthut"); mirrored(h, "stilthut_m")
    t = M(dict(b=(132, 116, 104), b2=(90, 80, 80), hi=(168, 150, 130), m=(140, 166, 112), m2=(104, 134, 96)))      # a dead tree in the water with moss hanging from it
    def limb(p, q, r0, r1): d = (q[0] - p[0], q[1] - p[1], q[2] - p[2]); n = math.hypot(d[0], d[2]) or 1; sx, sz = -d[2] / n, d[0] / n; t.prim(None, [(p[0] + sx * r0, p[1], p[2] + sz * r0), (p[0] - sx * r0, p[1], p[2] - sz * r0), (p[0], p[1] - r0 * 1.3, p[2]), (q[0] + sx * r1, q[1], q[2] + sz * r1), (q[0] - sx * r1, q[1], q[2] - sz * r1), (q[0], q[1] - r1 * 1.3, q[2])], [(0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5), (3, 4, 5)], ["hi", "b", "b2", "hi"])
    t.turned(None, [(.12, 1.3), (1.2, .74), (4.2, .62), (7.6, .44)], 6, "y", (0, 0, 0), lambda i, q: "b2" if i < 0 else ("b", "b2", "hi")[q % 3])
    for p, q in (((0, 4.0, 0), (4.4, 6.6, 1.0)), ((0, 5.4, 0), (-3.8, 8.2, .8)), ((0, 6.6, 0), (1.0, 9.4, -3.4)), ((2.4, 5.4, .55), (3.4, 8.0, -1.0)), ((0, 7.2, 0), (.6, 10.2, .8))): limb(p, q, .42, .20)
    for x, y, z, l in ((2.2, 5.1, .5, 2.6), (3.4, 5.9, .8, 3.3), (4.2, 6.4, 1.0, 2.2), (-1.8, 6.6, .4, 3.4), (-3.0, 7.5, .6, 2.8), (.7, 8.4, -2.2, 3.0), (3.1, 7.1, -.5, 2.4)): t.prim(None, [(x - .5, y, z), (x + .5, y, z + .1), (x, y, z - .35), (x + .05, y - l, z)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], ["m", "m2", "m2"])
    t.write("mosstree"); mirrored(t, "mosstree_m")
    l = M(dict(w=(140, 100, 70), w2=(94, 68, 56), iron=(66, 62, 70), glow=(255, 226, 130), glow2=(255, 184, 82)))      # a lamp on a post at the edge of the boards: the road is at 0, its arm reaches over it to +X
    l.turned(None, [(-1.15, .26), (3.7, .22)], 5, "y", (0, 0, 0), lambda i, q: "w2" if i == -1 else "w" if q % 2 else "w2"); l.box(None, "w", .55, 3.55, 0, .66, .14, .14); l.box(None, ["glow2", None, "glow2", "glow", "glow", "glow2"], 1.05, 2.75, 0, .32, .42, .32); l.prim(None, [(.60, 3.17, -.45), (1.50, 3.17, -.45), (1.50, 3.17, .45), (.60, 3.17, .45), (1.05, 3.5, 0)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4), (0, 1, 2, 3)], "iron"); l.write("marshlamp"); mirrored(l, "marshlamp_m")
    u = M(dict(wood=(160, 104, 68), wood2=(108, 70, 56), hi=(204, 150, 98), pole=(196, 160, 104))); u.prim(None, [(-.9, .7, -2.6), (.9, .7, -2.6), (1.1, .7, 1.4), (0, .9, 3.4), (-1.1, .7, 1.4), (-.6, -.3, -2.2), (.6, -.3, -2.2), (.7, -.3, 1.2), (0, -.1, 2.7), (-.7, -.3, 1.2)], [(0, 1, 6, 5), (1, 2, 7, 6), (2, 3, 8, 7), (3, 4, 9, 8), (4, 0, 5, 9)], ["wood2", "wood", "hi", "wood", "wood2"]); u.prim(None, [(-.8, .45, -2.5), (.8, .45, -2.5), (1.0, .45, 1.3), (0, .55, 3.0), (-1.0, .45, 1.3), (0, -2, 0)], [(0, 1, 2, 3, 4)], "wood2"); [u.box(None, "hi", 0, .72, z, .95, .08, .25) for z in (-1.3, .5)]; u.box(None, "pole", .5, 1.0, .3, .07, .07, 3.4); u.write("punt")
def quarry():                                                 # Deep Quarry
    Y = dict(y=(250, 188, 48), y2=(204, 138, 40), dk=(58, 58, 70), dk2=(84, 86, 102), glass=(110, 164, 196), steel=(156, 164, 180), steel2=(112, 120, 140), rock=(204, 172, 122), rock2=(158, 128, 98), lamp=(255, 244, 190), red=(226, 70, 56))
    g = M(dict(**GATE, **Y))                                  # start: a steel frame striped black and yellow
    for sx in (-1, 1):
        for k in range(6): g.box(None, "y" if k % 2 == 0 else "dk", sx * 6.0, .5 + k * 1.35, 0, .42, .675, .42)
        g.box(None, "lamp", sx * 6.0, 8.5, 0, .32, .28, .32, .6, .6)
    g.box(None, ["steel2", "steel", "steel2", "steel", "steel", "steel2"], 0, 7.35, 0, 6.4, .28, .36); g.box(None, "steel", 0, 5.1, 0, 5.8, .16, .20); g.box(None, "white", 0, 6.12, 0, 5.4, .86, .12); g.squares(5.2, 5.4, 1.44, .12); g.write("gate_quarry")
    t = M(Y)                                                  # a dumper truck, 7 m long, its nose to +Z
    for x, z, r in ((-1.7, 2.1, 1.05), (1.7, 2.1, 1.05), (-1.7, -1.7, 1.15), (1.7, -1.7, 1.15)): t.turned(None, [(-.45, r), (.45, r)], 8, 'x', (x, r, z), lambda i, q: "steel" if i < 0 else "dk" if q % 2 else "dk2")
    t.box(None, "dk", 0, 1.35, 0, 1.2, .3, 3.2); t.box(None, ["y2", "y", "y2", "y", "y", "y2"], 0, 2.2, 2.5, 1.5, .8, .9); t.box(None, ["y2", "y", "glass", "glass", "glass", "glass"], -.6, 3.5, 2.4, .85, .55, .75, .9, .9); t.box(None, "dk2", 0, 1.9, 3.45, 1.1, .4, .08); [t.box(None, "lamp", sx * 1.2, 2.4, 3.45, .22, .20, .08) for sx in (-1, 1)]; t.box(None, "red", -.6, 4.2, 2.3, .18, .16, .18)
    t.prim(None, [(-1.6, 1.8, -3.0), (1.6, 1.8, -3.0), (1.6, 1.8, 1.2), (-1.6, 1.8, 1.2), (-2.1, 3.7, -3.8), (2.1, 3.7, -3.8), (2.1, 4.0, 1.7), (-2.1, 4.0, 1.7)], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (0, 1, 2, 3)], ["y2", "y", "y", "y2", "dk"]); t.prim(None, [(-2.0, 3.65, -3.7), (2.0, 3.65, -3.7), (2.0, 3.9, 1.6), (-2.0, 3.9, 1.6), (-.7, 4.9, -2.2), (.9, 5.2, -.6), (0, 2, -1)], [(0, 1, 4), (1, 2, 5), (1, 5, 4), (2, 3, 5), (3, 4, 5), (3, 0, 4)], ["rock2", "rock", "rock", "rock", "rock2", "rock2"]); t.write("truck")
    d = M(Y)                                                  # the great digger; its arm reaches out to +Z, the wheel is a piece of its own at (0, 4.2, 11.6)
    for sx in (-1, 1): d.prim(None, [(sx * 1.6, 0, -3.4), (sx * 1.6, 1.5, -4.0), (sx * 1.6, 1.5, 4.0), (sx * 1.6, 0, 3.4), (sx * 3.2, 0, -3.4), (sx * 3.2, 1.5, -4.0), (sx * 3.2, 1.5, 4.0), (sx * 3.2, 0, 3.4)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6)], ["dk", "dk2", "dk", "dk2", "dk"])
    d.turned(None, [(1.5, 2.2), (2.1, 2.2)], 8, 'y', (0, 0, 0), lambda i, q: "steel2"); d.box(None, ["y2", "y", "y2", "y", "y", "y2"], 0, 3.7, -1.0, 2.7, 1.6, 3.2); d.box(None, ["y2", "y", "glass", "glass", "glass", "glass"], 1.6, 6.3, 1.4, 1.0, 1.0, 1.0, .9, .9); d.box(None, "dk2", 0, 4.0, -4.8, 2.4, 1.2, .8); d.box(None, "steel", -1.4, 6.4, -2.2, .28, 1.2, .28)
    B = lambda y0, z0, y1, z1, w, c, c2: d.prim(None, [(-w, y0 - w, z0), (w, y0 - w, z0), (w, y0 + w, z0), (-w, y0 + w, z0), (-w, y1 - w, z1), (w, y1 - w, z1), (w, y1 + w, z1), (-w, y1 + w, z1)], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (0, 1, 2, 3), (4, 5, 6, 7)], [c2, c, c, c2, c2, c])
    B(4.6, 1.6, 4.3, 11.0, .55, "y", "y2"); B(5.2, -.6, 11.2, .8, .30, "steel", "steel2"); B(11.2, .9, 4.9, 10.0, .10, "dk2", "dk"); B(11.2, .5, 5.4, -4.2, .10, "dk2", "dk"); d.box(None, "red", 0, 11.6, .8, .3, .25, .3); d.write("digger")
    w = M(Y); w.turned(None, [(-.4, 2.5), (.4, 2.5)], 10, 'z', (0, 0, 0), lambda i, q: "steel" if i < 0 else "steel2" if q % 2 else "dk2"); w.turned(None, [(-.55, .8), (.55, .8)], 6, 'z', (0, 0, 0), lambda i, q: "y")
    for k in range(8): a = k * math.tau / 8; c, s = math.cos(a), math.sin(a); f = lambda r, u, z: (c * r - s * u, s * r + c * u, z); w.prim(None, [f(2.4, -.5, -.6), f(2.4, .5, -.6), f(2.4, .5, .6), f(2.4, -.5, .6), f(3.4, .7, -.6), f(3.4, .7, .6)], [(0, 1, 4), (2, 3, 5), (0, 3, 5, 4), (1, 2, 5, 4)], ["y2", "y2", "y", "dk"])
    w.write("bigwheel")
    l = M(Y); [l.box(None, "y" if k % 2 else "y2", sx * 4.95, .5, k * 1.1 - 1.6, .22, .34, .55) for sx in (-1, 1) for k in range(4)]; [l.box(None, "steel", sx * 4.95, -.55, 0, .30, .28, 2.4) for sx in (-1, 1)]; l.box(None, "steel2", 0, -1.2, 0, 5.0, .22, .3); l.write("beltleg")      # the sides of the belt
    h = M(Y); [h.box(None, "steel2", sx * 6.2, 1.5, z, .30, 6.0, .30) for sx in (-1, 1) for z in (-2.4, 2.4)]; h.prim(None, [(-6.6, 7.4, -2.8), (6.6, 7.4, -2.8), (6.6, 7.4, 2.8), (-6.6, 7.4, 2.8), (-7.6, 11.4, -3.8), (7.6, 11.4, -3.8), (7.6, 11.4, 3.8), (-7.6, 11.4, 3.8)], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (0, 1, 2, 3), (4, 5, 6, 7)], ["y2", "y", "y", "y2", "dk", "rock"]); [h.box(None, "dk", x, 7.0, 0, 1.0, .4, 1.6, 1.6, 1.4) for x in (-3.4, 3.4)]; h.turned(None, [(11.4, 3.6), (13.6, 1.0)], 7, 'y', (0, 0, 0), lambda i, q: "rock" if q % 2 else "rock2"); h.write("hopper")
    r = M(Y); r.turned(None, [(-1, 3.8), (1.2, 2.8), (3.2, 1.3), (4.1, .2)], 8, 'y', (0, 0, 0), lambda i, q: "rock" if (q + i) % 3 else "rock2"); r.turned(None, [(-1, 2.4), (.9, 1.6), (2.0, .3)], 7, 'y', (3.0, 0, 1.6), lambda i, q: "rock" if (q + i) % 2 else "rock2", .4); r.write("heap")
    s = M(Y); s.box(None, [None, None, "steel2", "steel", "steel", "steel2"], 0, 1.8, 0, 4.0, 2.2, 3.0); s.prim(None, [(-4.4, 3.8, -3.4), (4.4, 3.8, -3.4), (4.4, 5.6, 0), (-4.4, 5.6, 0), (4.4, 3.8, 3.4), (-4.4, 3.8, 3.4)], [(0, 1, 2, 3), (3, 2, 4, 5), (0, 3, 5), (1, 2, 4), (0, 1, 4, 5)], ["y2", "y", "steel2", "steel", "dk"]); s.box(None, "dk", 0, 1.4, 3.02, 1.5, 1.6, .06); [s.box(None, "glass", x, 2.4, 3.02, .6, .5, .06) for x in (-2.8, 2.8)]; [s.box(None, "glass", sx * 4.02, 2.4, 0, .06, .5, 1.2) for sx in (-1, 1)]; s.write("shed")
def reef():                                                   # Glass Reef
    C = dict(cor=(255, 122, 120), cor2=(214, 78, 106), pk=(250, 170, 196), sh=(250, 236, 214), sh2=(214, 184, 176), pearl=(250, 252, 255), sea=(80, 190, 180), sea2=(48, 140, 150))
    g = M(dict(**GATE, **C))                                  # start: two horns of coral with starfish, a net frame between
    for sx in (-1, 1):
        for (x0, y0, r0), (x1, y1, r1) in (((6.4, -.5, .8), (6.6, 3.4, .6)), ((6.6, 3.4, .6), (6.0, 7.6, .42)), ((6.6, 2.8, .4), (8.1, 5.6, .22)), ((6.2, 5.6, .4), (7.4, 9.4, .16)), ((6.0, 7.6, .42), (5.2, 9.6, .14))):
            V = [(sx * (x + math.cos(a) * r), y, math.sin(a) * r) for x, y, r in ((x0, y0, r0), (x1, y1, r1)) for a in [k * math.tau / 6 for k in range(6)]]; g.prim(None, V, [(k, (k + 1) % 6, 6 + (k + 1) % 6, 6 + k) for k in range(6)] + [tuple(range(6, 12))], ["cor", "cor2", "cor", "pk", "cor", "cor2", "pk"])
        for k in range(5): a = k * math.tau / 5 + math.pi / 2; g.prim(None, [(sx * 6.0, 7.2, .5), (sx * 6.0 + math.cos(a - .5) * .4, 7.2 + math.sin(a - .5) * .4, .48), (sx * 6.0 + math.cos(a) * 1.0, 7.2 + math.sin(a) * 1.0, .45), (sx * 6.0 + math.cos(a + .5) * .4, 7.2 + math.sin(a + .5) * .4, .48), (sx * 6.0, 7.2, 0)], [(0, 1, 2, 3)], "sh")
    g.box(None, "sea2", 0, 7.1, 0, 5.8, .20, .22); g.box(None, "sea2", 0, 5.1, 0, 6.2, .16, .20); g.box(None, "white", 0, 6.12, 0, 5.4, .86, .12); g.squares(5.2, 5.4, 1.44, .12); g.write("gate_reef")
    c = M(dict(a=(240, 104, 62), a2=(190, 66, 58), hi=(255, 156, 90), dk=(48, 36, 52), wh=(255, 250, 240)))      # the crab, looking to +Z; it walks to its side
    c.prim(None, [(-1.7, .9, -.9), (1.7, .9, -.9), (2.1, 1.2, .5), (-2.1, 1.2, .5), (-1.2, 1.9, -.6), (1.2, 1.9, -.6), (1.4, 1.9, .5), (-1.4, 1.9, .5), (1.2, 1.0, 1.2), (-1.2, 1.0, 1.2)], [(4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (3, 0, 4, 7), (7, 6, 8, 9), (2, 8, 6), (3, 9, 7), (0, 1, 2, 8, 9, 3)], ["hi", "a2", "a", "a2", "a", "a", "a2", "a2"])
    for sx in (-1, 1):
        c.box(None, "a", sx * .5, 2.2, .8, .10, .35, .10); c.box(None, "wh", sx * .5, 2.7, .85, .24, .24, .20); c.box(None, "dk", sx * .5, 2.7, 1.07, .10, .14, .05)
        for z, l in ((-.7, 3.1), (-.1, 3.4), (.5, 3.2)): c.prim(None, [(sx * 1.7, 1.2, z - .16), (sx * 1.7, 1.2, z + .16), (sx * 2.6, 1.9, z + .1), (sx * 2.6, 1.9, z - .1), (sx * l, 0, z), (sx * 2.4, 1.3, z)], [(0, 1, 2, 3), (0, 3, 5), (1, 2, 5), (0, 1, 5), (2, 3, 4), (3, 5, 4), (2, 5, 4)], ["hi", "a2", "a", "a2", "a", "a2", "a2"])
        c.prim(None, [(sx * 1.5, 1.2, .9), (sx * 1.9, 1.2, .7), (sx * 1.7, 1.6, .8), (sx * 2.3, 1.6, 2.0), (sx * 2.7, 1.6, 1.8), (sx * 2.5, 2.0, 1.9)], [(0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], "a2"); c.box(None, ["a2", "hi", "a2", "a", "a", "a"], sx * 2.3, 1.95, 2.4, .60, .42, .65, .8, .8); [c.prim(None, [(sx * 2.3 + d - .2, 1.7, 3.0), (sx * 2.3 + d + .2, 1.7, 3.0), (sx * 2.3 + d, 2.3, 3.0), (sx * 2.3 + d * .3, 2.0, 4.0)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], ["a2", "a", "hi"]) for d in (-.4, .4)]
    c.write("crab")
    w = M(dict(wood=(168, 120, 94), wood2=(128, 90, 84), hi=(178, 140, 106), weed=(90, 170, 120), dk=(58, 48, 62), gold=(255, 212, 96)))      # half a ship, open at both ends, to drive through along Z; the road is at 0
    N = 6; S = [(-13, 3.3, 3.6), (-8, 3.9, 5.4), (-2, 4.1, 5.0), (4, 4.0, 5.8), (9, 3.6, 4.2), (13, 3.2, 5.2)]
    for sx in (-1, 1):
        for k in range(5):
            (z0, w0, h0), (z1, w1, h1) = S[k], S[k + 1]; f = lambda t, z, wd, h: (sx * (wd - 1.0 * (1 - t) ** 2), -1.2 + t * (h + 1.2), z)
            for r in range(3): t0, t1 = r / 3, (r + 1) / 3; w.prim(None, [f(t0, z0, w0, h0), f(t0, z1, w1, h1), f(t1, z1, w1, h1), f(t1, z0, w0, h0), (0, 2, (z0 + z1) / 2)], [(0, 1, 2, 3)], "wood" if (k + r) % 2 else "wood2")
        for z in (-10, 1, 6.5): w.box(None, "hi", sx * 3.35, 2.5, z, .16, 3.4, .22, 1, 1)
    for z in (-10, 1, 6.5): w.box(None, "hi", 0, 5.8, z, 3.5, .18, .22)
    w.turned(None, [(5.8, .42), (12.6, .30)], 6, 'y', (0, 0, 1), lambda i, q: "hi" if q % 2 else "wood"); w.box(None, "wood2", 0, 10.4, 1, 3.4, .16, .16); w.box(None, "gold", 0, 12.9, 1, .25, .25, .25); [w.box(None, "weed", sx * 3.5, y, z, .32, .9, .5, .3, .3) for sx, y, z in ((1, 5.8, -7), (-1, 6.0, 4), (1, 6.4, 5))]; w.write("wreck", two=("wood", "wood2"))
    r = M(dict(b=(246, 240, 222), b2=(204, 194, 186)))        # two ribs of the whale over the road, joined at the top by a bone of its back
    for sx in (-1, 1):
        P = [(6.4, -1.2, .55), (7.2, 2.6, .55), (6.2, 6.0, .48), (3.4, 8.3, .42), (0, 9.0, .40)]
        for (x0, y0, r0), (x1, y1, r1) in zip(P, P[1:]): r.prim(None, [(sx * (x0 - r0), y0, -r0 * .7), (sx * (x0 + r0), y0, -r0 * .7), (sx * (x0 + r0), y0, r0 * .7), (sx * (x0 - r0), y0, r0 * .7), (sx * (x1 - r1), y1 - (.2 if x1 < 5 else 0), -r1 * .7), (sx * (x1 + r1), y1 + (.4 if x1 < 5 else 0), -r1 * .7), (sx * (x1 + r1), y1 + (.4 if x1 < 5 else 0), r1 * .7), (sx * (x1 - r1), y1 - (.2 if x1 < 5 else 0), r1 * .7)] if x0 > 5 and x1 > 5 else [(sx * x0, y0 - .5, -.35), (sx * x0, y0 + .4, -.35), (sx * x0, y0 + .4, .35), (sx * x0, y0 - .5, .35), (sx * x1, y1 - .5, -.35), (sx * x1, y1 + .4, -.35), (sx * x1, y1 + .4, .35), (sx * x1, y1 - .5, .35)], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["b2", "b", "b2", "b"])
    r.box(None, ["b2", "b", "b2", "b", "b", "b2"], 0, 9.3, 0, .9, .7, 1.3); r.box(None, "b", 0, 10.4, 0, .25, .7, .8, .6, .5); r.write("whalerib")
    k = M(dict(b=(246, 240, 222), b2=(204, 194, 186), dk=(80, 90, 110))); k.box(None, ["b2", "b", "b2", "b", "b", "b2"], 0, 1.6, -1.2, 2.2, 1.8, 1.8, .75, .8); k.prim(None, [(-1.6, .2, .1), (1.6, .2, .1), (1.4, 2.6, .1), (-1.4, 2.6, .1), (-.4, -.1, 6.4), (.4, -.1, 6.4), (.3, .5, 6.4), (-.3, .5, 6.4)], [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (4, 5, 6, 7)], ["b2", "b", "b", "b2", "b"]); [k.box(None, "dk", sx * 1.85, 1.7, -.4, .25, .55, .6) for sx in (-1, 1)]; k.write("whaleskull")
    h = M(dict(a=(66, 100, 158), a2=(46, 74, 128), hi=(98, 142, 196), bel=(206, 222, 232), dk=(30, 34, 60)))      # the living whale, its nose to +X (it circles)
    secs = [(-9, .5, .35, .3), (-5, 1.3, 1.1, .2), (0, 2.4, 2.1, 0), (4.5, 2.5, 2.2, 0), (7.6, 1.9, 1.5, -.1), (9.2, .9, .7, -.3)]; V = []; F = []; Q = []
    for z, a, b, y in secs: V += [(z, y + math.sin(t) * b, math.cos(t) * a) for t in [math.radians(d) for d in (20, 60, 120, 160, 215, 325)]]
    for e in range(5):
        for q in range(6): F.append((e * 6 + q, e * 6 + (q + 1) % 6, e * 6 + 6 + (q + 1) % 6, e * 6 + 6 + q)); Q.append(("a", "hi", "a", "a2", "bel", "a2")[q])
    F += [tuple(range(6)), tuple(range(30, 36))]; Q += ["a2", "a"]; h.prim(None, V, F, Q)
    for s in (-1, 1): h.prim(None, [(-8.6, .3, 0), (-9.4, .6, s * .3), (-11.6, .9, s * 3.0), (-9.8, .1, s * 1.0), (-9.6, .1, 0)], [(0, 1, 2), (0, 2, 3), (4, 1, 2), (4, 2, 3)], ["hi", "a", "a2", "a2"]); h.prim(None, [(4.6, -.9, s * 2.1), (2.8, -.9, s * 2.1), (3.4, -1.3, s * 2.0), (1.4, -2.0, s * 4.8)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], ["a", "a2", "a2"]); h.box(None, "dk", 6.9, .1, s * 1.92, .22, .20, .14)
    h.write("whale")
    t = M(dict(a=(206, 214, 204), a2=(150, 170, 176), hi=(236, 238, 220), weed=(90, 176, 130)))      # what is left of a temple
    t.box(None, ["a2", "hi", "a2", "a", "a", "a2"], 0, .1, 0, 8.2, .9, 4.6); t.box(None, ["a2", "hi", "a2", "a", "a", "a2"], 0, 1.2, 0, 7.6, .3, 4.0)
    for x, z, hh in ((-6.4, 3, 7.4), (-2.1, 3, 7.4), (2.1, 3, 7.4), (6.4, 3, 4.2), (-6.4, -3, 7.4), (-2.1, -3, 5.2), (6.4, -3, 2.6)): t.turned(None, [(1.4, .72), (1.5 + hh, .58)], 6, 'y', (x, 0, z), lambda i, q: "hi" if i == -2 else None if i < 0 else "a" if q % 2 else "a2")
    t.box(None, ["a2", "hi", "a2", "a", "a", "a2"], -2.1, 9.4, 3, 5.4, .5, .8); t.prim(None, [(-7.6, 9.9, 2.2), (3.4, 9.9, 2.2), (3.4, 9.9, 3.8), (-7.6, 9.9, 3.8), (-2.1, 12.4, 2.2), (-2.1, 12.4, 3.8)], [(0, 1, 4), (3, 2, 5), (0, 4, 5, 3), (1, 2, 5, 4)], ["a2", "a", "a2", "hi"]); t.turned(None, [(-2.2, .62), (2.2, .62)], 6, 'x', (3.4, 2.1, -.5), lambda i, q: "hi" if i < 0 else "a" if q % 2 else "a2"); [t.box(None, "weed", x, y, z, .35, .9, .35, .2, .2) for x, y, z in ((-4.4, 2.3, 3.2), (5.2, 2.3, 1.2), (6.4, 6.6, 3))]; t.write("temple")
    o = M(dict(a=(176, 132, 206), a2=(126, 90, 170), hi=(220, 184, 236), inn=(255, 200, 206), pearl=(252, 252, 255)))      # a giant clam, open to +Z, a pearl in it
    for up in (0, 1):
        f = lambda a, r, lift: (math.cos(a) * r, .35 + (lift + r * (.75 if up else -.06)), math.sin(a) * r * .75 - (.6 if up else 0) * r * .3); A = [math.radians(-10 + k * 200 / 8) for k in range(9)]
        for k in range(8): r0, r1 = 1.9 + .25 * (k % 2), 1.9 + .25 * ((k + 1) % 2); P = [(0, .35, -.6), f(A[k], r0, 0), f(A[k + 1], r1, 0)]; o.prim(None, P + [(0, 8 if up else -8, 0)], [(0, 1, 2)], "inn"); o.prim(None, [(x, y + (.05 if up else -.05), z) for x, y, z in P] + [(0, -8 if up else 8, 0)], [(0, 1, 2)], "a" if k % 2 else "a2")
    o.turned(None, [(.35, .3), (.65, .55), (1.1, .45), (1.35, .1)], 7, 'y', (0, 0, .5), lambda i, q: "pearl"); o.write("clam")
    v = M(dict(a=(214, 160, 70), a2=(160, 108, 58), hi=(250, 208, 120), glass=(120, 210, 224), dk=(60, 54, 70)))      # an old diving bell
    v.turned(None, [(0, 1.7), (.5, 1.8), (2.6, 1.6), (3.7, .9), (4.0, .3)], 8, 'y', (0, 0, 0), lambda i, q: "hi" if i in (0, 3) else "a" if q % 2 else "a2"); [v.turned(None, [(1.45, .72), (1.75, .72)], 7, 'z', (0, 1.8, 0), lambda i, q: "glass" if i == -2 else "dk")]; v.box(None, "dk", 0, 4.4, 0, .16, .5, .16); [v.box(None, "dk", x, 6.0 + k * 2.2, 0, .10, 1.1, .10) for k in range(5) for x in (0,)]; v.write("diver")
def harvest():                                                # Harvest Loop
    C = dict(red=(206, 74, 58), red2=(160, 50, 52), wh=(250, 242, 222), wh2=(206, 192, 186), roof=(124, 104, 112), roof2=(92, 78, 94), dk=(70, 46, 50), hay=(250, 206, 96), hay2=(214, 160, 70), wood=(178, 124, 78), wood2=(128, 88, 66))
    g = M(dict(hay=C['hay'], hay2=C['hay2'], ring=(255, 226, 136), wood=C['wood'], wood2=C['wood2'], leaf=(120, 176, 72), pump=(246, 136, 50), pump2=(212, 98, 44), **GATE))      # start: two stacks of round bales, a beam of rough wood between, pumpkins at the feet
    for sx in (-1, 1):
        for x, y in ((6.1, 1.2), (8.3, 1.2), (7.2, 3.1)): g.turned(None, [(-1.1, 1.2), (1.1, 1.2)], 7, 'z', (sx * x, y, 0), lambda i, q: "ring" if i < 0 else "hay" if q in (1, 2, 3) else "hay2")
        g.turned(None, [(3.6, .24), (8.0, .20)], 6, 'y', (sx * 6.6, 0, 0), lambda i, q: "wood" if q % 2 else "wood2"); g.turned(None, [(0, .4), (.35, .85), (.9, .85), (1.2, .35)], 6, 'y', (sx * 6.3, 0, 2.0), lambda i, q: "pump" if q % 2 else "pump2"); g.box(None, "leaf", sx * 6.3, 1.35, 2.0, .12, .2, .12)
    g.box(None, ["wood2", "wood", "wood2", "wood", "wood", "wood2"], 0, 7.2, 0, 7.4, .24, .26); g.box(None, "wood", 0, 5.1, 0, 6.6, .16, .20); g.box(None, "white", 0, 6.12, 0, 5.4, .86, .12); g.squares(5.2, 5.4, 1.44, .12); g.write("gate_harvest")
    b = M(dict(**C)); d = M(dict(**C)); m = M(dict(**C, beam=(150, 98, 66)))      # the great barn, open at both ends, to drive through along Z; the road is at 0. b: walls and roof, d: what is on one end wall, m: what stands inside, and the little tower on the roof
    P = [(7.0, -.6), (7.0, 6.4), (5.0, 10.2), (0, 12.6)]; Z = [-13, -4.4, 4.4, 13]
    for sx in (-1, 1):
        for k in range(3):
            z0, z1 = Z[k], Z[k + 1]; f = lambda i, z: (sx * P[i][0], P[i][1], z); b.prim(None, [f(0, z0), f(0, z1), f(1, z1), f(1, z0), (0, 3, 0)], [(0, 1, 2, 3)], "red" if k % 2 else "red2")
        q = lambda i, z, o: (sx * (P[i][0] + o), P[i][1] - (.35 if o else 0), z); b.prim(None, [(sx * 7.7, 5.9, -13.6), (sx * 7.7, 5.9, 13.6), (sx * 5.1, 10.4, 13.6), (sx * 5.1, 10.4, -13.6), (0, 5, 0)], [(0, 1, 2, 3)], "roof"); b.prim(None, [(sx * 5.1, 10.4, -13.6), (sx * 5.1, 10.4, 13.6), (0, 12.9, 13.6), (0, 12.9, -13.6), (0, 5, 0)], [(0, 1, 2, 3)], "roof2" if sx > 0 else "roof")
        for z in (-4.4, 4.4): m.box(None, "beam", sx * 6.7, 3.2, z, .26, 3.6, .3); m.prim(None, [(sx * 6.7, 5.0, z - .2), (sx * 6.7, 5.7, z - .2), (sx * 4.2, 7.0, z - .2), (sx * 4.9, 7.0, z - .2), (sx * 6.7, 5.0, z + .2), (sx * 6.7, 5.7, z + .2), (sx * 4.2, 7.0, z + .2), (sx * 4.9, 7.0, z + .2)], [(0, 1, 2, 3), (4, 5, 6, 7), (1, 2, 6, 5), (0, 3, 7, 4)], "beam")
        for e in (-1, 1):
            z = e * 13; b.prim(None, [(sx * 5.4, -.6, z), (sx * 7.0, -.6, z), (sx * 7.0, 6.4, z), (sx * 5.4, 6.4, z), (0, 0, 0)], [(0, 1, 2, 3)], "red"); 
            if e > 0: d.box(None, "wh", sx * 5.45, 3.0, z + e * .32, .22, 3.6, .12); d.box(None, "wh2", sx * 7.0, 3.0, z + e * .32, .2, 3.6, .12)
            if e > 0: d.prim(None, [(sx * 9.6, .1, z + e * .8), (sx * 7.2, .1, z + e * .5), (sx * 7.2, 5.8, z + e * .5), (sx * 9.6, 5.8, z + e * .8), (sx * 8, 3, 0)], [(0, 1, 2, 3)], "red2"); d.prim(None, [(sx * 7.3, .4, z + e * .66), (sx * 7.3, 1.0, z + e * .66), (sx * 9.5, 5.6, z + e * .94), (sx * 9.5, 5.0, z + e * .94), (0, 0, 0)], [(0, 1, 2, 3)], "wh")      # door leaves folded back, a white bar across each
    for e in (-1, 1):
        z = e * 13; b.prim(None, [(-7.0, 6.4, z), (7.0, 6.4, z), (5.0, 10.2, z), (0, 12.6, z), (-5.0, 10.2, z), (0, 8, 0)], [(0, 1, 2, 3, 4)], "red"); 
        if e > 0: d.box(None, "wh", 0, 6.5, z + e * .32, 5.66, .24, .12); d.box(None, "wh", 0, 8.9, z + e * .30, 1.5, 1.4, .1); d.box(None, "dk", 0, 8.9, z + e * .38, 1.2, 1.1, .1); d.box(None, "hay", .1, 8.2, z + e * .55, 1.0, .45, .25, .7, .7)
        if e > 0: [d.prim(None, [(sx * 7.3, 6.3, z + e * .6), (sx * 7.3, 6.8, z + e * .6), (sx * 5.0, 10.7, z + e * .6), (sx * 4.9, 10.1, z + e * .6), (0, 0, 0)], [(0, 1, 2, 3)], "wh") for sx in (-1, 1)]; [d.prim(None, [(sx * 5.0, 10.1, z + e * .6), (sx * 5.0, 10.7, z + e * .6), (0, 13.1, z + e * .6), (0, 12.5, z + e * .6), (0, 0, 0)], [(0, 1, 2, 3)], "wh") for sx in (-1, 1)]
    for z in (-4.4, 4.4): m.box(None, "beam", 0, 7.2, z, 6.7, .24, .28)
    for x, z in ((-5.9, -9), (5.9, 0), (-5.9, 9), (5.9, 9.5)): m.box(None, ["hay2", "hay", "hay2", "hay2", "hay2", "hay2"], x, .8, z, .9, .9, 1.5)
    m.box(None, "roof2", 0, 13.5, 0, 1.1, 1.0, 1.1); m.box(None, "roof", 0, 14.8, 0, 1.5, .35, 1.5, .1, .1); m.write("barnin"); d.write("barntrim", two=("red2",)); b.write("barn", two=("red", "red2", "roof", "roof2"))
    t = M(dict(a=(196, 204, 212), a2=(150, 160, 178), hi=(236, 240, 240), band=(120, 126, 148), red=C['red'], red2=C['red2']))      # two silos of iron side by side, red caps
    for x, z, r, h in ((-1.6, 0, 2.6, 13.5), (3.2, 1.0, 2.1, 10)):
        t.turned(None, [(0, r), (h * .33, r), (h * .36, r), (h * .68, r), (h * .71, r), (h, r)], 8, 'y', (x, 0, z), lambda i, q: None if i < 0 else "band" if i in (1, 3) else ("a", "hi", "a", "a2", "a2", "a2", "a", "a")[q]); t.turned(None, [(h, r * 1.06), (h + 1.3, r * .7), (h + 2.0, 0)], 8, 'y', (x, 0, z), lambda i, q: "red" if q in (0, 1, 2, 7) else "red2")
    t.box(None, "band", .9, 9.0, .5, 1.0, .25, .4); t.write("silo")
    p = M(dict(a=(250, 146, 50), a2=(216, 100, 40), hi=(255, 182, 84), st=(116, 158, 70), st2=(82, 120, 62), leaf=(96, 160, 66), wood=C['wood2'], sash=(74, 120, 200), gold=(255, 222, 110)))      # the prize pumpkin on its cart: a rosette on its front
    n = 12; V = []; F = []; Q = []
    for y, r in ((.0, 1.6), (.9, 3.0), (2.2, 3.4), (3.5, 2.8), (4.2, 1.2)): V += [(math.cos(k * math.tau / n) * r * (1 if k % 2 else .86), 1.1 + y, math.sin(k * math.tau / n) * r * (1 if k % 2 else .86)) for k in range(n)]
    for e in range(4):
        for k in range(n): F.append((e * n + k, e * n + (k + 1) % n, e * n + n + (k + 1) % n, e * n + n + k)); Q.append("hi" if e == 3 or (e == 2 and k % 2) else "a" if k % 2 else "a2")
    F.append(tuple(range(4 * n, 5 * n))); Q.append("a2"); p.prim(None, V, F, Q); p.turned(None, [(5.1, .5), (6.0, .35), (6.7, .45)], 5, 'y', (.2, 0, 0), lambda i, q: "st" if q % 2 or i < 0 else "st2")
    p.box(None, "wood", 0, .75, 0, 2.9, .22, 2.9); [p.turned(None, [(-.2, .75), (.2, .75)], 7, 'x', (sx * 3.0, .75, z), lambda i, q: "wood") for sx in (-1, 1) for z in (-1.8, 1.8)]
    p.turned(None, [(3.35, .95), (3.6, .85)], 8, 'z', (0, 3.4, 0), lambda i, q: "gold"); p.turned(None, [(3.6, .5), (3.75, .4)], 8, 'z', (0, 3.4, 0), lambda i, q: "sash"); [p.prim(None, [(sx * .1, 2.9, 3.55), (sx * .6, 2.7, 3.55), (sx * .8, 1.3, 3.75), (sx * .3, 1.4, 3.75), (0, 2, 0)], [(0, 1, 2, 3)], "sash") for sx in (-1, 1)]; p.write("pumpkin")
    w = M(dict(a=(224, 220, 214), a2=(160, 158, 170), wood=C['wood'], wood2=C['wood2'], tank=(176, 116, 84), tank2=(130, 86, 74)))      # a wind pump: its tower with a barrel of water beside it (its wheel is a model of its own)
    for sx in (-1, 1):
        for sz in (-1, 1): w.prim(None, [(sx * 2.0 - .2, 0, sz * 2.0 - .2), (sx * 2.0 + .2, 0, sz * 2.0 - .2), (sx * 2.0, 0, sz * 2.0 + .25), (sx * .35 - .16, 12, sz * .35 - .16), (sx * .35 + .16, 12, sz * .35 - .16), (sx * .35, 12, sz * .35 + .2)], [(0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], ["wood2", "wood", "wood"])
    for y, r in ((3.6, 1.55), (7.6, 1.0)): w.box(None, "wood", 0, y, 0, r, .16, r)
    w.box(None, "wood2", 0, 12.2, -.3, .5, .4, .9); w.prim(None, [(0, 12.4, -1.0), (0, 13.6, -3.8), (0, 11.2, -3.8), (.12, 12.4, -3.0)], [(0, 1, 2), (0, 1, 3), (1, 2, 3), (2, 0, 3)], "a"); w.turned(None, [(0, 1.7), (2.2, 1.8)], 8, 'y', (4.4, 0, 0), lambda i, q: "wood" if i == -2 else "tank" if q % 2 else "tank2"); w.write("windpump")
    h = M(dict(a=(250, 246, 236), a2=(196, 200, 214), red=C['red'], hub=(120, 104, 110)))      # the wheel of the pump, turning about Z, its middle at 0
    for k in range(9): a = k * math.tau / 9; c, sn = math.cos(a), math.sin(a); f = lambda r, u, z: (c * r - sn * u, sn * r + c * u, z); h.prim(None, [f(.6, -.2, 0), f(2.9, -.6, -.12), f(2.9, .6, .28), f(.6, .2, 0), (0, 0, -9 if k % 2 else -9)], [(0, 1, 2, 3)], "red" if k % 3 == 0 else "a"); h.prim(None, [f(.6, -.2, 0), f(2.9, -.6, -.12), f(2.9, .6, .28), f(.6, .2, 0), (0, 0, 9)], [(0, 1, 2, 3)], "a2")
    h.turned(None, [(-.25, .55), (.45, .3)], 7, 'z', (0, 0, 0), lambda i, q: "hub"); h.write("pumpwheel")
    k = M(dict(g=(70, 150, 90), g2=(46, 108, 76), hi=(110, 190, 110), dk=(58, 52, 66), rim=(255, 206, 80), glass=(160, 214, 232), wh=(244, 240, 230), pipe=(120, 118, 130)))      # a tractor, looking to +Z
    k.box(None, ["g2", "hi", "g2", "g", "g", "g"], 0, 1.75, 1.3, .65, .6, 1.5, .85, 1); k.box(None, "g2", 0, 1.2, -.7, .8, .45, 1.0); k.box(None, "wh", 0, 1.7, 2.84, .45, .4, .06); [k.box(None, "glass", 0, 2.75, z, .72, .6, .05) for z in (-1.4, .1)]; [k.box(None, "glass", sx * .75, 2.75, -.65, .05, .6, .75) for sx in (-1, 1)]; k.box(None, ["g2", "hi", "g", "g", "g", "g"], 0, 3.5, -.65, .95, .15, 1.0); k.box(None, "pipe", .35, 2.9, 1.6, .10, .75, .10)
    for sx in (-1, 1):
        k.turned(None, [(-.32, 1.35), (.32, 1.35)], 10, 'x', (sx * 1.25, 1.35, -.9), lambda i, q: "dk"); k.turned(None, [(sx * .30, .75), (sx * .42, .55)], 8, 'x', (sx * 1.25, 1.35, -.9), lambda i, q: "rim"); k.turned(None, [(-.22, .72), (.22, .72)], 7, 'x', (sx * .95, .72, 2.0), lambda i, q: "dk"); k.turned(None, [(sx * .20, .4), (sx * .30, .3)], 6, 'x', (sx * .95, .72, 2.0), lambda i, q: "rim"); k.prim(None, [(sx * .95, 2.6, -2.1), (sx * 1.6, 2.6, -2.1), (sx * 1.6, 2.85, -.9), (sx * .95, 2.85, -.9), (sx * .95, 2.3, .3), (sx * 1.6, 2.3, .3), (sx * 1.2, 0, -.9)], [(0, 1, 2, 3), (3, 2, 5, 4)], "g")
    k.write("tractor", two=("g",))
    l = M(dict(hay=C['hay'], hay2=C['hay2'], ring=(255, 228, 140), ring2=(196, 140, 62)))      # a round bale rolling about X, its middle at 0
    l.turned(None, [(-1.15, 1.35), (1.15, 1.35)], 10, 'x', (0, 0, 0), lambda i, q: "ring2" if i < 0 else ("hay", "hay2")[q % 2])
    for sx in (-1, 1): l.turned(None, [(sx * 1.15, 1.1), (sx * 1.22, .95)], 9, 'x', (0, 0, 0), lambda i, q: "ring"); l.turned(None, [(sx * 1.22, .5), (sx * 1.30, .35)], 7, 'x', (0, 0, 0), lambda i, q: "ring2")
    l.write("bale")
    c = M(dict(shirt=(86, 124, 190), shirt2=(60, 90, 150), hay=C['hay'], hay2=C['hay2'], hat=(150, 98, 62), wood=C['wood2'], face=(246, 214, 160), dk=(50, 40, 50), patch=(222, 90, 70)))      # a scarecrow
    c.box(None, "wood", 0, 1.1, 0, .14, 1.3, .14); c.box(None, ["shirt2", "shirt", "shirt2", "shirt", "shirt", "shirt2"], 0, 2.7, 0, .7, .85, .38, .85, .9); c.box(None, "patch", .25, 2.5, .37, .2, .2, .05); [c.box(None, ["shirt2", "shirt", "shirt2", "shirt", "shirt", "shirt2"], sx * 1.25, 3.2, 0, .75, .24, .26) for sx in (-1, 1)]; [c.box(None, "hay", sx * 2.2, 3.15, 0, .30, .32, .22, .6, .6) for sx in (-1, 1)]; c.box(None, "hay2", 0, 1.75, 0, .62, .25, .35)
    c.box(None, "face", 0, 4.05, 0, .46, .48, .42, .9, .9); [c.box(None, "dk", sx * .18, 4.15, .40, .08, .10, .06) for sx in (-1, 1)]; c.box(None, "dk", 0, 3.88, .42, .22, .05, .05); c.box(None, "hat", 0, 4.55, 0, .95, .08, .9); c.box(None, "hat", 0, 4.95, 0, .5, .36, .48, .45, .45); c.write("scarecrow")
    o = M(dict(a=(250, 244, 226), a2=(206, 200, 206), roof=(92, 118, 150), roof2=(66, 86, 120), win=(255, 224, 140), dk=(84, 64, 70), wood=C['wood'], red=C['red']))      # the farmhouse, its door to +Z
    o.box(None, [None, None, "a2", "a", "a", "a2"], 0, 2.6, 0, 4.6, 3.0, 3.2); o.prim(None, [(-5.2, 5.4, -3.8), (5.2, 5.4, -3.8), (5.2, 5.4, 3.8), (-5.2, 5.4, 3.8), (-5.2, 8.8, 0), (5.2, 8.8, 0)], [(0, 1, 5, 4), (2, 3, 4, 5), (0, 1, 2, 3), (0, 3, 4), (1, 2, 5)], ["roof2", "roof", "dk", "a", "a"]); o.box(None, "red", 3.0, 8.6, -.8, .5, 1.3, .5); o.box(None, ["wood", "roof", "roof2", "roof", "roof", "roof2"], 0, 3.3, 4.6, 4.8, .14, 1.5); [o.box(None, "wood", x, 1.5, 5.8, .13, 1.7, .13) for x in (-4.4, -1.5, 1.5, 4.4)]; o.box(None, "wood", 0, .1, 4.6, 4.8, .2, 1.5)
    o.box(None, "red", 0, 1.4, 3.22, .7, 1.3, .06); [o.box(None, "win", x, 1.7, 3.22, .7, .7, .06) for x in (-2.7, 2.7)]; [o.box(None, "win", x, 4.4, 3.22, .55, .6, .06) for x in (-2.7, 0, 2.7)]; [o.box(None, "win", sx * 4.62, y, 0, .06, .7, .7) for sx in (-1, 1) for y in (1.8, 4.4)]; o.write("farmhouse")
    u = M(dict(a=(250, 244, 230), a2=(212, 204, 210), red=(222, 76, 66), red2=(172, 52, 58), dk=(110, 60, 60), flag=(255, 208, 74), pole=(150, 104, 74), blue=(82, 138, 206)))      # the big tent of the fair, striped, its way in to +Z
    n = 12; P = lambda r, y, k: (math.cos((k + .5) * math.tau / n) * r, y, math.sin((k + .5) * math.tau / n) * r)
    for k in range(n):
        c = ("red", "red2") if k % 2 else ("a", "a2")
        if k not in (2,): u.prim(None, [P(6.4, 0, k), P(6.4, 0, k + 1), P(6.0, 4.0, k + 1), P(6.0, 4.0, k), (0, 2, 0)], [(0, 1, 2, 3)], c[0])
        else: u.prim(None, [P(5.6, 0, k), P(5.6, 0, k + 1), P(5.6, 4.0, k + 1), P(5.6, 4.0, k), (0, 2, 0)], [(0, 1, 2, 3)], "dk")
        u.prim(None, [P(7.0, 3.8, k), P(7.0, 3.8, k + 1), P(2.2, 7.4, k + 1), P(2.2, 7.4, k), (0, 2, 0)], [(0, 1, 2, 3)], c[0]); u.prim(None, [P(2.2, 7.4, k), P(2.2, 7.4, k + 1), (0, 11, 0), (0, 5, 0)], [(0, 1, 2)], c[0]); u.prim(None, [P(7.0, 3.8, k), P(7.0, 3.8, k + 1), tuple((a + b) / 2 for a, b in zip(P(7.0, 3.0, k), P(7.0, 3.0, k + 1))), (0, 3, 0)], [(0, 1, 2)], "blue" if k % 2 else "flag")
    u.box(None, "pole", 0, 12.0, 0, .12, 1.4, .12); u.prim(None, [(0, 13.4, -.05), (0, 12.2, -.05), (2.2, 12.8, -.05), (0, 12.8, .1)], [(0, 1, 2), (0, 1, 3), (1, 2, 3), (2, 0, 3)], "flag"); u.write("marquee", two=("blue", "flag"))
    v = M(dict(wood=C['wood'], wood2=C['wood2'], a=(250, 244, 230), g=(92, 160, 96), g2=(64, 124, 88), pump=(246, 136, 50), ap=(222, 70, 60), gr=(140, 190, 80)))      # a stall with an awning in green and white, its counter to +Z
    v.box(None, ["wood2", "wood", "wood2", "wood", "wood", "wood2"], 0, .8, .8, 2.4, .8, .6); [v.box(None, "wood2", sx * 2.3, 1.9, z, .12, 1.9, .12) for sx in (-1, 1) for z in (-1.2, 1.5)]
    for k in range(6): x0, x1 = -2.7 + k * .9, -1.8 + k * .9; v.prim(None, [(x0, 4.4, -1.5), (x1, 4.4, -1.5), (x1, 3.3, 2.2), (x0, 3.3, 2.2), (x0, 4.2, -1.5), (x1, 4.2, -1.5), (x1, 2.8, 2.25), (x0, 2.8, 2.25)], [(0, 1, 2, 3), (2, 3, 7, 6), (4, 5, 6, 7), (0, 1, 5, 4)] + ([(0, 3, 7, 4)] if k == 0 else [(1, 2, 6, 5)] if k == 5 else []), "g" if k % 2 else "a")
    [v.box(None, c, x, 1.85, .8, .42, .28, .4, .7, .7) for x, c in ((-1.6, "pump"), (-.55, "ap"), (.5, "gr"), (1.6, "pump"))]; v.write("fairstall")
def storm():                                                  # Thunder Ridge
    S = dict(st=(142, 146, 160), st2=(100, 104, 126), hi=(184, 188, 194), dk=(78, 76, 100), lit=(255, 214, 120), lit2=(255, 170, 84), moss=(98, 128, 98), wood=(140, 100, 74), wood2=(96, 70, 64), iron=(74, 78, 98))
    def tower(m, x, z, r, h, n=8, top=None):                  # a round tower: a belt, battlements; top: how high each side still stands
        m.turned(None, [(-2, r * 1.12), (.8, r * 1.02), (h * .55, r), (h * .55 + .5, r * 1.07), (h * .55 + .9, r), (h, r)], n, 'y', (x, 0, z), lambda i, q: None if i < 0 else "hi" if i in (2, 3) else ("st", "st2")[q % 2] if q < n // 2 else ("st2", "st")[q % 2]); m.turned(None, [(h, r * 1.18), (h + .9, r * 1.18)], n, 'y', (x, 0, z), lambda i, q: "dk" if i == -2 else "st2" if i == -1 else "hi" if q % 2 else "st")
        for k in range(0, n, 2): a = (k + .5) * math.tau / n; m.box(None, ["st2", "hi", "st", "st", "st2", "st"], x + math.cos(a) * r * 1.02, h + 1.5, z + math.sin(a) * r * 1.02, .62, .65, .62)
    g = M(dict(**{k: S[k] for k in ('st', 'st2', 'hi', 'wood', 'wood2', 'iron')}, flag=(222, 170, 60), flag2=(170, 116, 50), **GATE))      # start: two old standing stones, a beam lashed across, torn pennants
    for sx in (-1, 1):
        g.prim(None, [(sx * 5.9, -1, -.9), (sx * 7.9, -1, -.9), (sx * 7.9, -1, .9), (sx * 5.9, -1, .9), (sx * 6.2, 7.6, -.6), (sx * 7.4, 8.6, -.5), (sx * 7.4, 8.6, .5), (sx * 6.2, 7.6, .6)], [(4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["hi", "st", "st2", "st", "hi" if sx > 0 else "st2"])
        for y in (5.0, 7.0): g.box(None, "wood2", sx * 6.8, y, 0, .95, .22, .95)
        for z in (.30,): g.prim(None, [(sx * 4.6, 4.9, z), (sx * 3.6, 4.9, z), (sx * 4.3, 3.5, z), (sx * 4.1, 4.4, z - .1)], [(0, 1, 2), (0, 1, 3), (1, 2, 3), (2, 0, 3)], ["flag", "flag2", "flag2", "flag2"])
    g.box(None, ["wood2", "wood", "wood2", "wood", "wood", "wood2"], 0, 7.2, 0, 8.2, .24, .26); g.box(None, "wood", 0, 5.1, 0, 6.6, .16, .20); g.box(None, "white", 0, 6.12, 0, 5.4, .86, .12); g.squares(5.2, 5.4, 1.44, .12); g.write("gate_storm")
    c = M(dict(**S))                                          # the gatehouse of the castle: the road goes through it along Z at height 0
    for sx in (-1, 1): tower(c, sx * 9.0, 0, 3.3, 15 if sx < 0 else 12, 7)
    c.box(None, ["dk", "st2", "st2", "st", "st", "st2"], 0, 9.3, 0, 6.6, 1.9, 2.6); [c.box(None, ["st2", "hi", "st", "st", "st2", "st"], x, 11.8, z, .7, .6, .45) for x in (-3.6, 0, 3.6) for z in (-2.1, 2.1)]
    for sx in (-1, 1): c.prim(None, [(sx * 6.0, 4.6, -2.6), (sx * 6.0, 7.4, -2.6), (sx * 3.0, 7.4, -2.6), (sx * 6.0, 4.6, 2.6), (sx * 6.0, 7.4, 2.6), (sx * 3.0, 7.4, 2.6)], [(0, 1, 2), (3, 4, 5), (0, 2, 5, 3)], ["st", "st", "dk"])
    c.write("castgate")
    l = M(dict(lit=S['lit'], lit2=S['lit2'], dk=S['dk'], flag=(214, 78, 70), flag2=(160, 50, 62), gold=(255, 210, 90), iron=S['iron']))      # its lit windows and hangings, on both sides
    for e in (-1, 1):
        for sx in (-1, 1):
            for y in (4.6, 10.0): l.box(None, "lit" if y < 6 else "lit2", sx * 9.0, y, e * 3.32, .34, .85, .12)
            l.prim(None, [(sx * 4.2, 11.0, e * 2.78), (sx * 2.4, 11.0, e * 2.78), (sx * 2.4, 7.4, e * 2.78), (sx * 3.3, 6.6, e * 2.78), (sx * 4.2, 7.4, e * 2.78), (0, 9, 0)], [(0, 1, 2, 3, 4)], "flag" if sx > 0 else "flag2"); l.prim(None, [(sx * 3.3 - .4, 9.4, e * 2.92), (sx * 3.3, 10.1, e * 2.92), (sx * 3.3 + .4, 9.4, e * 2.92), (sx * 3.3, 8.7, e * 2.92), (0, 9, 0)], [(0, 1, 2, 3)], "gold")
        l.box(None, "lit", 0, 9.4, e * 2.66, .5, .8, .12)
    [l.prim(None, [(x - .16, 7.5, -.2), (x + .16, 7.5, -.2), (x, 7.5, .1), (x, 6.1, -.05)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], "iron") for x in (-2.4, -.8, .8, 2.4)]; l.write("castlit")
    t = M(dict(**S)); tower(t, 0, 0, 3.6, 17); t.box(None, "lit", 0, 12.4, 3.5, .45, .9, .2); t.box(None, "lit2", 3.5, 7.4, 0, .2, .8, .4); t.box(None, "lit", 0, 5.4, -3.6, .4, .8, .2); t.turned(None, [(18.2, 3.0), (23, 0)], 8, 'y', (0, 0, 0), lambda i, q: "dk" if i < 0 or q % 2 else "iron"); t.write("keeptower")
    r = M(dict(**S))                                          # a length of ruined wall with empty windows, broken down in steps
    for x0, x1, h in ((-7, -4.4, 8.2), (-4.4, -2.8, 6.8), (2.8 - 5.6 + 2.0, 1.0, 5.4), (1.0, 3.0, 4.0), (3.0, 5.0, 2.2), (5.0, 7.0, 1.2)): r.box(None, ["st2", "hi", "st2", "st", "st", "st2"], (x0 + x1) / 2, h / 2 - 1, 0, (x1 - x0) / 2, h / 2 + 1, .7)
    r.box(None, ["st2", "hi", "st2", "st", "dk", "st"], -1.8, .2, 0, 1.0, 1.4, .7); r.box(None, ["dk", "hi", "st2", "st", "st", "st2"], -1.8, 5.6, 0, 1.0, .5, .7); [r.box(None, ["st2", "hi", "st", "st2", "st", "st"], x, .3, z, a, .45, a * .8) for x, z, a in ((4.2, 2.0, .7), (6.6, 1.6, .5), (1.6, -2.1, .6))]; r.box(None, "moss", -5.7, 7.3, 0, 1.0, .12, .75); r.write("ruinwall")
    h = M(dict(**S))                                          # a ring of standing stones, two still joined by a lintel
    for k, (a, hh) in enumerate(((0, 5.2), (42, 5.2), (95, 4.4), (140, 2.0), (190, 5.0), (235, 4.2), (290, 4.8))):
        a = math.radians(a); x, z = math.cos(a) * 6.4, math.sin(a) * 6.4; u, v = -math.sin(a), math.cos(a); q = lambda p, d, y, w=1: (x + u * p * w + math.cos(a) * d * w, y, z + v * p * w + math.sin(a) * d * w); h.prim(None, [q(-1, -.55, -.6), q(1, -.55, -.6), q(1, .55, -.6), q(-1, .55, -.6), q(-1, -.55, hh, .8), q(1, -.55, hh + (.0 if k < 2 else .5), .8), q(1, .55, hh + (.0 if k < 2 else .5), .8), q(-1, .55, hh, .8)], [(4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["hi", "st2", "st", "st", "st2"])
    a0, a1 = 0, math.radians(42); P = [(math.cos(a) * rr, y, math.sin(a) * rr) for y in (5.2, 6.2) for a, rr in ((a0 - .12, 5.8), (a1 + .12, 5.8), (a1 + .12, 7.0), (a0 - .12, 7.0))]; h.prim(None, P, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["dk", "hi", "st2", "st", "st", "st2"]); h.turned(None, [(-.3, 1.7), (.5, 1.5)], 7, 'y', (0, 0, 0), lambda i, q: "moss" if i == -2 else "st2"); h.write("stonering")
    b = M(dict(a=(255, 255, 250), b=(214, 226, 255), c=(255, 240, 170)))      # a bolt of lightning, its foot at 0
    P = [(0, 0), (1.0, 4.0), (-.4, 5.6), (.9, 10.5), (-.9, 12.6), (.4, 19), (-1.2, 21), (.2, 30)]
    for k, ((x0, y0), (x1, y1)) in enumerate(zip(P, P[1:])): w0, w1 = .30 + .03 * k, .33 + .03 * k; b.prim(None, [(x0 - w0, y0, 0), (x0 + w0, y0, 0), (x0, y0, w0), (x1 - w1, y1, 0), (x1 + w1, y1, 0), (x1, y1, w1)], [(0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], ["a", "a", "b"])
    for (x0, y0), (x1, y1) in (((.9, 10.5), (4.2, 6.4)), ((-.9, 12.6), (-4.4, 8.0))): b.prim(None, [(x0 - .2, y0, 0), (x0 + .2, y0 + .3, 0), (x0, y0, .25), (x1, y1, 0)], [(0, 1, 3), (1, 2, 3), (2, 0, 3)], ["a", "b", "b"])
    b.write("bolt")
    w = M(dict(a=(255, 226, 110), b=(255, 190, 80)))                            # where it is going to strike: a ring on the road
    n = 14
    for k in range(n):
        if k % 7 == 6: continue
        u, v = k * math.tau / n, (k + 1) * math.tau / n; w.prim(None, [(math.cos(u) * .62, 0, math.sin(u) * .62), (math.cos(v) * .62, 0, math.sin(v) * .62), (math.cos(v), 0, math.sin(v)), (math.cos(u), 0, math.sin(u)), (0, -5, 0)], [(0, 1, 2, 3)], "a" if k % 2 else "b")
    w.write("strikemark")
    p = M(dict(wood=S['wood2'], red=(232, 92, 66), wh=(246, 240, 226), red2=(176, 62, 58)))      # a wind sock on a mast at the end of the rope bridge; its sock points to +X
    p.box(None, "wood", 0, 2.6, 0, .14, 3.4, .14); p.turned(None, [(0, .62), (1.1, .54)], 7, 'x', (.1, 5.6, 0), lambda i, q: "red2" if i == -1 else "red"); p.turned(None, [(1.1, .54), (2.1, .45)], 7, 'x', (.1, 5.6, 0), lambda i, q: None if i < 0 else "wh"); p.turned(None, [(2.1, .45), (3.0, .34)], 7, 'x', (.1, 5.6, 0), lambda i, q: "red2" if i < 0 else "red"); p.write("windsock")
def gear():                                                   # Gearworks: inside a great clock
    G = dict(br=(236, 184, 88), br2=(188, 126, 58), br3=(120, 76, 50), hi=(255, 226, 144), cu=(206, 116, 74), cu2=(150, 74, 60), st=(150, 160, 178), st2=(96, 104, 132), dk=(66, 52, 62))
    def teeth(m, n, r0, r1, z0, z1, axis, w, cols, c=(0, 0, 0)):      # the teeth round a cog, narrower at their tips
        for k in range(n):
            a = k * math.tau / n; P = lambda r, d, z: ((math.cos(a) * r - math.sin(a) * d) + c[0], z, (math.sin(a) * r + math.cos(a) * d) + c[2]) if axis == 'y' else ((math.cos(a) * r - math.sin(a) * d) + c[0], (math.sin(a) * r + math.cos(a) * d) + c[1], z + c[2])
            m.prim(None, [P(r0, -w, z0), P(r0, w, z0), P(r1, w * .6, z0), P(r1, -w * .6, z0), P(r0, -w, z1), P(r0, w, z1), P(r1, w * .6, z1), P(r1, -w * .6, z1)], [(4, 5, 6, 7), (0, 1, 2, 3), (2, 3, 7, 6), (0, 3, 7, 4), (1, 2, 6, 5)], [cols[0], cols[2], cols[1], cols[1], cols[1]])
    f = M(dict(G, br=(255, 206, 104), br2=(222, 148, 68), hi=(255, 242, 178), cu2=(196, 92, 70)))      # a cog lying flat, to drive on: its top at 0
    f.turned(None, [(-1.5, 11.4), (0, 11.4), (0, 9.6), (0, 3.4)], 12, 'y', (0, 0, 0), lambda i, k: "br3" if i == -1 else "cu2" if i == -2 else "br3" if i == 0 else "hi" if i == 1 else "br" if k % 4 < 2 else "br2"); teeth(f, 12, 10.9, 13.2, -1.3, -.12, 'y', 1.5, ("br", "br2", "br3")); f.write("cogfloor")
    c = M(dict(**G))                                          # a cog standing in the wall, seen from +Z and from behind
    c.turned(None, [(-.8, 7.6), (.8, 7.6), (.8, 6.2), (.9, 2.4), (1.6, 2.1)], 12, 'z', (0, 0, 0), lambda i, k: "br2" if i == -1 else "cu" if i == -2 else ("br3", "hi", "br3" if k % 3 else "br", "hi")[i]); teeth(c, 12, 7.4, 9.2, -.6, .6, 'z', 1.0, ("br", "br2", "br3")); c.write("bigcog")
    p = M(dict(**G))                                          # the pendulum, hung at 0: a steel rod and a brass bob as wide as a kart
    p.box(None, ["st2", "st", "st2", "st", "st", "st2"], 0, -7.2, 0, .28, 7.4, .22); p.turned(None, [(-.7, 1.7), (-.3, 2.5), (.3, 2.5), (.7, 1.7)], 12, 'z', (0, -16.4, 0), lambda i, k: ("hi" if i in (-1, -2) else ("br2" if i == 1 else "br"))); p.box(None, ["st2", "st", "st2", "st", "st", "st2"], 0, -13.9, 0, .7, .5, .45); p.turned(None, [(-1.0, .9), (1.0, .9)], 8, 'z', (0, 0, 0), lambda i, k: "cu" if i < 0 else "cu2"); p.write("pendulum")
    d = M(dict(fc=(255, 244, 206), fc2=(246, 214, 146), ink=(70, 48, 56), rim=G['br'], rim2=G['br2'], back=G['br3']))      # the lit face of the clock, looking to +Z
    n = 24; d.turned(None, [(-1.0, 13.4), (.9, 13.4), (.9, 11.8), (.95, 5.6)], n, 'z', (0, 0, 0), lambda i, k: "back" if i == -1 else "fc2" if i == -2 else ("rim2", "rim", "fc")[i])
    for k in range(12): a = k * math.tau / 12; R = lambda r, w: (math.cos(a) * r - math.sin(a) * w, math.sin(a) * r + math.cos(a) * w, 1.25); h = .62 if k % 3 == 0 else .3; d.prim(None, [R(8.0, -h), R(11.0, -h), R(11.0, h), R(8.0, h), (0, 0, -3)], [(0, 1, 2, 3)], "ink")
    d.write("clockface")
    h = M(dict(ink=(70, 48, 56), red=(214, 74, 62)))          # one hand of the clock, turning about Z
    h.prim(None, [(-.5, -2.4, 1.6), (.5, -2.4, 1.6), (.75, 6.2, 1.6), (0, 9.6, 1.6), (-.75, 6.2, 1.6), (0, 2, .2)], [(0, 1, 2, 3, 4)], "ink"); h.turned(None, [(1.5, 1.1), (2.0, .8)], 8, 'z', (0, 0, 0), lambda i, k: "red"); h.write("clockhand")
    w = M(dict(**G))                                          # a weight on its chain
    w.turned(None, [(-2.6, 1.0), (-2.1, 1.5), (2.1, 1.5), (2.6, .9), (3.4, .5)], 10, 'y', (0, 0, 0), lambda i, k: "br3" if i == -1 else "hi" if i == -2 else ("br3", "br" if k < 5 else "br2", "hi", "br2")[i])
    for k in range(9): w.box(None, "st" if k % 2 else "st2", 0, 4.1 + k * 2.4, 0, .34 if k % 2 else .14, 1.1, .14 if k % 2 else .34)
    w.write("clockweight")
    s = M(dict(**G))                                          # the mainspring: a blue steel band wound round a brass post, standing on its edge
    N = 30
    for k in range(N):
        a0, a1 = k * .52, (k + 1) * .52; r0, r1 = 1.7 + a0 * .30, 1.7 + a1 * .30; P = lambda a, r, y: (math.cos(a) * r, y, math.sin(a) * r); s.prim(None, [P(a0, r0, 0), P(a1, r1, 0), P(a1, r1 + .42, 0), P(a0, r0 + .42, 0), P(a0, r0, 3.6), P(a1, r1, 3.6), P(a1, r1 + .42, 3.6), P(a0, r0 + .42, 3.6)], [(4, 5, 6, 7), (0, 1, 5, 4), (2, 3, 7, 6)] + ([(0, 3, 7, 4)] if k == 0 else [(1, 2, 6, 5)] if k == N - 1 else []), ["st", "st2", "st2" if k % 2 else "st"] + ["st"] * 2)
    s.turned(None, [(0, 1.2), (4.6, 1.0)], 8, 'y', (0, 0, 0), lambda i, k: "hi" if i < 0 else "br" if k % 2 else "br2"); s.write("mainspring")
    k = M(dict(wood=(150, 92, 64), wood2=(110, 64, 56), roof=(94, 128, 86), roof2=(66, 96, 76), cr=(250, 236, 200), dk=(52, 40, 52), red=(214, 80, 66)))      # the cuckoo's house, its door to +Z
    k.box(None, ["wood2", "wood", "wood2", "wood", "wood", "wood2"], 0, 5.0, 0, 3.0, 3.4, 2.0); k.prim(None, [(-3, 8.4, -2), (3, 8.4, -2), (0, 11.4, -2), (-3, 8.4, 2), (3, 8.4, 2), (0, 11.4, 2)], [(0, 1, 2), (3, 4, 5)], "wood")
    for e in (-1, 1): k.prim(None, [(e * 4.0, 7.2, -2.7), (e * 4.0, 7.2, 2.7), (0, 11.4, 2.7), (0, 11.4, -2.7), (e * 4.0, 7.8, -2.7), (e * 4.0, 7.8, 2.7), (0, 12.1, 2.7), (0, 12.1, -2.7)], [(0, 1, 2, 3), (4, 5, 6, 7), (1, 2, 6, 5), (0, 3, 7, 4), (0, 1, 5, 4)], ["wood2", "roof" if e < 0 else "roof2", "cr", "cr", "cr"])
    k.box(None, "cr", 0, 8.3, 2.1, 1.15, 1.35, .16); k.box(None, "dk", 0, 8.2, 2.3, .85, 1.05, .1); k.turned(None, [(2.05, 1.7), (2.3, 1.7)], 10, 'z', (0, 4.4, 0), lambda i, q: "cr" if i < 0 else "wood2"); k.box(None, "dk", 0, 5.0, 2.42, .12, .7, .06); k.box(None, "dk", .5, 4.4, 2.42, .6, .12, .06); k.box(None, ["wood2", "wood", "wood2", "wood", "wood", "wood2"], 0, .8, 0, 1.0, .9, 1.0); k.write("cuckoohouse")
    b = M(dict(bl=(92, 168, 206), bl2=(62, 118, 172), wh=(250, 244, 226), be=(255, 186, 70), dk=(48, 40, 54), st=G['st']))      # the cuckoo on its rod, looking to +Z
    b.box(None, "st", 0, -.1, -1.6, .14, .14, 1.8); b.prim(None, [(-.55, -.4, -.9), (.55, -.4, -.9), (.6, -.3, .4), (-.6, -.3, .4), (-.4, .4, -1.0), (.4, .4, -1.0), (.5, .7, .3), (-.5, .7, .3)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["wh", "bl", "bl2", "bl2", "wh", "bl"])
    b.box(None, ["bl2", "bl", "bl2", "bl", "bl", "bl2"], 0, 1.05, .35, .46, .45, .46); b.prim(None, [(-.2, .9, .8), (.2, .9, .8), (.2, 1.2, .8), (-.2, 1.2, .8), (0, 1.0, 1.6)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], "be"); [b.box(None, "dk", sx * .47, 1.2, .5, .03, .12, .12) for sx in (-1, 1)]; b.write("cuckoo")
    g = M(dict(**G, **GATE))                                  # start: two brass columns and a beam of steel between cogs
    for sx in (-1, 1): g.turned(None, [(-1, 1.2), (.7, 1.2), (.9, .8), (8.0, .75)], 7, 'y', (sx * 6.6, 0, 0), lambda i, k: "hi" if i < 0 else ("br3", "hi", "br" if k % 2 else "br2")[i])
    g.turned(None, [(-.4, 1.8), (.4, 1.8)], 10, 'z', (0, 8.6, 0), lambda i, k: "cu" if i < 0 else "cu2"); teeth(g, 6, 1.7, 2.4, -.3, .3, 'z', .36, ("cu", "cu2", "cu2"), (0, 8.6, 0))
    g.box(None, ["st2", "st", "st2", "st", "st", "st2"], 0, 7.2, 0, 5.9, .24, .3); g.box(None, "white", 0, 6.12, 0, 5.4, .86, .12); g.squares(5.2, 5.4, 1.44, .12); g.write("gate_gear", two=())
def moon():                                                   # Moon Yard: a building yard on the moon
    Q = dict(wh=(240, 242, 248), wh2=(182, 188, 208), or1=(255, 146, 56), or2=(200, 88, 52), dk=(58, 60, 84), st=(140, 148, 170), st2=(92, 98, 126), gl=(120, 214, 236), gl2=(74, 156, 200), lit=(255, 228, 140), gold=(246, 196, 84), gold2=(190, 136, 62), rock=(170, 172, 186), rock2=(122, 124, 146), rock3=(206, 208, 216))
    g = M(dict(**Q, **GATE))                                  # start: two lattice masts with lamps, a beam between
    for sx in (-1, 1):
        g.box(None, ["st2", "wh2", "st2", "st", "st", "st2"], sx * 6.8, .1, 0, 1.0, .8, 1.0); g.box(None, "or1", sx * 6.8, 4.4, 0, .42, 3.6, .42, .6, .6); g.box(None, "wh", sx * 6.8, 4.2, 0, .50, .45, .50); g.box(None, "wh", sx * 6.8, 6.5, 0, .46, .3, .46); g.turned(None, [(8.0, .7), (8.5, .8), (9.1, .3)], 7, 'y', (sx * 6.8, 0, 0), lambda i, k: "dk" if i == -1 else "lit")
    g.box(None, ["st2", "wh", "st2", "wh2", "wh2", "st2"], 0, 7.2, 0, 6.4, .22, .3); g.box(None, "white", 0, 6.12, 0, 5.4, .86, .12); g.squares(5.2, 5.4, 1.44, .12); g.write("gate_moon")
    d = M(dict(**Q))                                          # the glass dome over the road: ribs, a low wall, and big arches open along Z
    RIB = [math.radians(q) for q in (0, 31, 62, 118, 149, 180, 211, 242, 298, 329)]; n = 10; P = lambda a, e, r: (math.cos(a) * math.cos(e) * r, math.sin(e) * r * .82, math.sin(a) * math.cos(e) * r)
    for k in range(n):
        a = RIB[k]
        for q in range(4):
            e0, e1 = [math.radians(x) for x in (0, 26, 50, 72, 84)][q:q + 2]; w = .035
            d.prim(None, [P(a - w, e0, 15), P(a + w, e0, 15), P(a + w * 1.3, e1, 15), P(a - w * 1.3, e1, 15), P(a, e0, 14.2), P(a, e1, 14.2)], [(0, 1, 2, 3), (1, 4, 5, 2), (0, 3, 5, 4)], ["wh", "st", "wh2"])
    d.turned(None, [(11.9, 2.6), (12.6, 2.2), (13.2, .8)], 8, 'y', (0, 0, 0), lambda i, k: "or1" if i < 0 else "wh" if k % 2 else "wh2"); d.write("dome")
    e = M(dict(**Q, g1=(110, 196, 110), g2=(62, 142, 98)))                                          # what stands inside and round the dome: the low wall, plants under lamps
    for k in range(n):
        if k in (2, 7): continue
        a0, a1 = RIB[k], RIB[k + 1] if k < 9 else math.tau; O = lambda a, r, y: (math.cos(a) * r, y, math.sin(a) * r); e.prim(None, [O(a0, 15.2, -1), O(a1, 15.2, -1), O(a1, 14.4, -1), O(a0, 14.4, -1), O(a0, 15.2, 1.6), O(a1, 15.2, 1.6), O(a1, 14.4, 1.6), O(a0, 14.4, 1.6)], [(4, 5, 6, 7), (0, 1, 5, 4), (3, 2, 6, 7), (1, 2, 6, 5), (0, 3, 7, 4)], ["or1", "wh2", "wh", "wh", "wh"])
    for sx in (-1, 1):
        for z in (-5, 0, 5): e.box(None, "wh2", sx * 9.6, .5, z, 1.4, .7, 1.7); e.prim(None, [(sx * 9.6 - 1.1, 1.2, z - 1.4), (sx * 9.6 + 1.1, 1.2, z - 1.4), (sx * 9.6 + 1.1, 1.2, z + 1.4), (sx * 9.6 - 1.1, 1.2, z + 1.4), (sx * 9.6, 3.4 + .4 * (z == 0), z)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], ["g1", "g2", "g1", "g2"])
    e.write("domewall")
    r = M(dict(**Q))                                          # the rocket on its fins, nose up
    r.turned(None, [(1.6, 1.5), (3.0, 2.3), (10.5, 2.5), (12.2, 2.4), (16.0, 1.5), (19.0, 0)], 10, 'y', (0, 0, 0), lambda i, k: "dk" if i < 0 else (("st", "st2")[k % 2], "wh" if k % 5 < 3 else "wh2", "or1" if k % 5 < 3 else "or2", "wh" if k % 5 < 3 else "wh2", "or1" if k % 5 < 3 else "or2")[i]); r.turned(None, [(0.2, 1.7), (1.7, 1.0)], 8, 'y', (0, 0, 0), lambda i, k: "dk" if i < 0 else "st2")
    for k in range(4):
        a = k * math.tau / 4 + .4; O = lambda q, y, w: (math.cos(a) * q - math.sin(a) * w, y, math.sin(a) * q + math.cos(a) * w); r.prim(None, [O(2.0, 6.4, -.16), O(4.4, 1.6, -.16), O(4.4, -.6, -.16), O(2.0, 2.6, -.16), O(2.0, 6.4, .16), O(4.4, 1.6, .16), O(4.4, -.6, .16), O(2.0, 2.6, .16)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6)], ["or2", "or1", "or1", "or1", "or2"])
    r.turned(None, [(2.2, 1.0), (2.75, .8)], 8, 'z', (0, 9.0, 0), lambda i, k: "gl" if i < 0 else "gold"); r.write("rocket")
    t = M(dict(**Q))                                          # the tower beside it, on its pad
    t.turned(None, [(-1.5, 9.5), (.3, 9.0)], 12, 'y', (0, 0, 0), lambda i, k: "st" if i == -2 else "st2" if i == -1 else "or1" if k % 2 else "dk")
    for x in (6.0, 8.0):
        for z in (-1, 1): t.box(None, "or2", x, 9.5, z, .16, 9.4, .16)
    for y in (4, 9, 14, 18.6): t.box(None, ["st2", "wh2", "st2", "st", "st", "st2"], 7, y, 0, 1.3, .16, 1.3)
    t.box(None, ["st2", "wh", "st2", "wh2", "st", "st2"], 4.6, 13.0, 0, 1.6, .3, .4); t.write("launchpad")
    l = M(dict(**Q))                                          # an old lander in gold foil
    l.turned(None, [(1.4, 2.2), (2.0, 2.7), (3.4, 2.7), (3.8, 2.2)], 8, 'y', (0, 0, 0), lambda i, k: "dk" if i == -1 else "wh2" if i == -2 else ("gold2", "gold" if k % 2 else "gold2", "gold")[i]); l.prim(None, [(-1.6, 3.8, -1.4), (1.6, 3.8, -1.4), (1.6, 3.8, 1.4), (-1.6, 3.8, 1.4), (-1.3, 6.2, -1.1), (1.3, 6.2, -1.1), (1.1, 6.0, 1.1), (-1.1, 6.0, 1.1)], [(4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["wh", "wh2", "wh2", "wh", "wh"]); l.box(None, "gl2", 0, 5.1, 1.28, .7, .45, .14)
    for k in range(4): a = k * math.tau / 4 + .78; c, s_ = math.cos(a), math.sin(a); l.prim(None, [(c * 2.3 - .12, 3.0, s_ * 2.3), (c * 2.3 + .12, 3.0, s_ * 2.3), (c * 4.3 + .12, .1, s_ * 4.3), (c * 4.3 - .12, .1, s_ * 4.3), (c * 2.3, 2.6, s_ * 2.3 + .2), (c * 4.3, .1, s_ * 4.3 + .2)], [(0, 1, 2, 3), (1, 4, 5, 2), (0, 3, 5, 4)], "st"); l.turned(None, [(-.1, .7), (.2, .6)], 6, 'y', (c * 4.3, 0, s_ * 4.3), lambda i, k: "gold" if i < 0 else "gold2")
    l.write("lander")
    v = M(dict(**Q))                                          # the big rover that goes along the road, its front to +Z
    for sx in (-1, 1):
        for z in (-1.9, 0, 1.9): v.turned(None, [(-.4, .75), (.4, .75)], 8, 'x', (sx * 1.55, .75, z), lambda i, k: "st" if i < 0 else "dk")
    v.box(None, ["st2", "wh", "wh2", "wh", "wh2", "wh2"], 0, 1.75, 0, 1.35, .45, 2.7); v.prim(None, [(-1.2, 2.2, .3), (1.2, 2.2, .3), (1.2, 2.2, 2.5), (-1.2, 2.2, 2.5), (-1.0, 3.5, .5), (1.0, 3.5, .5), (.9, 3.3, 1.8), (-.9, 3.3, 1.8)], [(4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["wh", "wh2", "gl2", "gl", "gl2"]); v.box(None, ["or2", "or1", "or2", "or1", "or2", "or2"], 0, 2.65, -1.4, 1.1, .5, 1.0); v.box(None, "lit", 0, 1.75, 2.75, .9, .16, .1); v.box(None, "or1", 0, 3.75, .8, .25, .25, .25); v.write("rover")
    x = M(dict(**Q, bl=(70, 132, 206), bl2=(48, 92, 164)))    # the yard: containers in stacks, a tank
    for cx, y, z, c, c2 in ((0, 1.2, 0, "or1", "or2"), (0, 3.7, .6, "bl", "bl2"), (3.4, 1.2, -.4, "wh", "wh2"), (3.3, 3.7, -.2, "or1", "or2"), (-3.5, 1.2, .8, "bl", "bl2")): x.box(None, [c2, c, c2, c, c2, c2], cx, y, z, 1.45, 1.2, 3.2); x.box(None, "dk", cx, y, z + 3.25, .08, 1.0, .08)
    x.turned(None, [(-3, .9), (-2.4, 1.6), (2.4, 1.6), (3, .9)], 9, 'z', (-7.2, 1.7, 0), lambda i, k: "wh" if i < 0 else ("st", "wh" if k % 3 else "or1", "st")[i]); x.write("moonyard")
    m = M(dict(**Q))                                          # a crater: a low ring of ground, dark inside
    n = 14
    for k in range(n): a0, a1 = k * math.tau / n, (k + 1) * math.tau / n; h0, h1 = [1.7 + .5 * math.sin(k_ * 2.4) for k_ in (k, (k + 1) % n)]; O = lambda a, r, y: (math.cos(a) * r, y, math.sin(a) * r); m.prim(None, [O(a0, 11, -1.4), O(a1, 11, -1.4), O(a1, 8.2, h1), O(a0, 8.2, h0), O(a1, 5.6, -1.4), O(a0, 5.6, -1.4)], [(0, 1, 2, 3), (3, 2, 4, 5)], ["rock" if k % 2 else "rock3", "rock2"])
    m.write("crater")
    b = M(dict(**Q))                                          # living quarters: two long tanks side by side under one mast
    for z, l_ in ((-2.6, 5.5), (2.6, 4.2)): b.turned(None, [(-l_, 1.4), (-l_ + .9, 2.3), (l_ - .9, 2.3), (l_, 1.4)], 9, 'x', (0, 2.2, z), lambda i, k: "wh2" if i < 0 else ("st", "wh" if k % 3 else "wh2", "st")[i])
    for x_ in (-2.6, 0, 2.6): b.box(None, "lit", x_, 2.5, 4.9, .55, .45, .1)
    b.box(None, ["st2", "st", "st2", "wh2", "st", "st2"], 0, 2.0, 0, 1.2, 1.4, 1.2); b.box(None, "or1", 0, 6.4, 0, .14, 3.0, .14); b.turned(None, [(9.3, .5), (9.9, .3)], 6, 'y', (0, 0, 0), lambda i, k: "lit"); b.write("moonbase")
def weight():                                                 # what the balloons of a challenge are tied to
    b = M(dict(str=(250, 248, 240), a=(92, 108, 150), a2=(62, 72, 112), t=(136, 156, 198)))
    b.box(None, ["a2", "a", "a2", "t", "a", "a2"], 0, .10, 0, .20, .10, .20); b.box(None, "str", 0, .62, 0, .014, .42, .014); b.write("weight")
def goldcup():                                                # what the battle is about
    c = M(dict(g=(255, 222, 92), g2=(255, 184, 62), g3=(216, 134, 48), hi=(255, 250, 204), dk=(92, 44, 44), bs=(74, 58, 96)))
    c.turned(None, [(0, .34), (.14, .30)], 8, 'y', (0, 0, 0), lambda i, k: "bs"); c.turned(None, [(.14, .24), (.22, .10), (.42, .07)], 6, 'y', (0, 0, 0), lambda i, k: "g3" if i == 0 else "g2")
    c.turned(None, [(.42, .10), (.56, .30), (.80, .40), (1.04, .43)], 8, 'y', (0, 0, 0), lambda i, k: "dk" if i > 2 else ("g3", "g2", "g")[min(2, max(0, i))] if k % 2 else ("g2", "g", "hi")[min(2, max(0, i))])
    for s in (-1, 1): c.box(None, "g", s * .52, .92, 0, .12, .04, .05); c.box(None, "g2", s * .61, .77, 0, .035, .16, .05); c.box(None, "g3", s * .49, .62, 0, .13, .035, .05)
    c.write("goldcup")
def podium():                                                 # the three steps, their fronts to +Z; the game stands the karts on them
    p = M(dict(g=(255, 208, 84), g2=(206, 142, 58), s=(206, 218, 236), s2=(140, 154, 188), b=(232, 150, 96), b2=(166, 92, 72), ink=(66, 46, 78), red=(214, 62, 74)))
    for x, h, c, c2 in ((0, 1.5, "g", "g2"), (2.7, 1.0, "s", "s2"), (-2.7, .6, "b", "b2")): p.box(None, [c2, c, c2, c, c2, c2], x, h / 2 - .1, 0, 1.33, h / 2 + .1, 1.5)
    seg = {1: ((0, .5, .09, .5),), 2: ((0, 1.0, .3, .09), (.22, .75, .09, .22), (0, .5, .3, .09), (-.22, .25, .09, .22), (0, 0, .3, .09)), 3: ((0, 1.0, .3, .09), (.22, .5, .09, .5), (0, .5, .24, .09), (0, 0, .3, .09))}
    for n, x, h, k in ((1, 0, 1.5, .8), (2, 2.7, 1.0, .58), (3, -2.7, .6, .36)):
        for cx, cy, hx, hy in seg[n]: p.box(None, "ink", x - cx * k, h * .5 - .5 * k + cy * k, 1.53, hx * k, hy * k, .05)
    p.write("podium")
if __name__ == "__main__": drivers(); drivers2(); sequel(); marks(); library(); dam(); city(); farm(); items(); items2(); scenery(); forest(); desert(); snow(); feast(); marsh(); quarry(); reef(); harvest(); storm(); gear(); moon(); podium(); goldcup(); weight()
