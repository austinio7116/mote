"""Mends a model before it is written: where one flat piece lies on or just in front of another (a square on a banner, a window on a wall) the piece behind is cut
away, so that the two never fight for the same dots on the screen. Loose sheets are set into the surface they lie on; what stands on a surface (a box) leaves a hole behind it.
All corners along a shared edge are shared, so no cracks open."""
import math
EPS = 1e-4
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def unit(a): l = math.sqrt(dot(a, a)); return (a[0] / l, a[1] / l, a[2] / l) if l > 1e-12 else None
def key(p, q=2000): return (round(p[0] * q), round(p[1] * q), round(p[2] * q))
def c2(a, b, c): return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
def inside(t, p, e=0.0): s = [c2(t[i], t[(i + 1) % 3], p) for i in range(3)]; return all(v > e for v in s) or all(v < -e for v in s)
def overlap(a, b, tol):                                       # do two flat triangles share more than an edge? (tol: metres they may touch by)
    for T, U in ((a, b), (b, a)):
        o = 1 if c2(*T) > 0 else -1
        for i in range(3):
            p, q = T[i], T[(i + 1) % 3]; l = math.dist(p, q)
            if l < 1e-9: return False
            if max(o * c2(p, q, u) / l for u in U) < tol: return False
    return True
class Net:                                                    # points and the segments between them, on one plane
    def __init__(s): s.P = []; s.at = {}; s.S = set()
    def pt(s, p):
        k = (round(p[0] * 2000), round(p[1] * 2000))
        for a in (0, 1, -1):
            for b in (0, 1, -1):
                if (k[0] + a, k[1] + b) in s.at: return s.at[(k[0] + a, k[1] + b)]
        s.at[k] = len(s.P); s.P.append(p); return s.at[k]
    def split(s, segs):                                       # cut every segment wherever another crosses or a point lies on it
        segs = list({tuple(sorted(x)) for x in segs if x[0] != x[1]})
        for i in range(len(segs)):
            for j in range(i):
                a, b = (s.P[k] for k in segs[i]); c, d = (s.P[k] for k in segs[j]); u, v, w, x = c2(a, b, c), c2(a, b, d), c2(c, d, a), c2(c, d, b)
                if u * v < -1e-12 and w * x < -1e-12: t = w / (w - x); s.pt((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
        out = set()
        for a, b in segs:
            A, B = s.P[a], s.P[b]; l = math.dist(A, B); on = [(0, a), (1, b)]
            for k, p in enumerate(s.P):
                if k in (a, b): continue
                t = ((p[0] - A[0]) * (B[0] - A[0]) + (p[1] - A[1]) * (B[1] - A[1])) / (l * l)
                if 0 < t < 1 and abs(c2(A, B, p)) / l < 8e-4: on.append((t, k))
            on.sort(); [out.add(tuple(sorted((on[i][1], on[i + 1][1])))) for i in range(len(on) - 1) if on[i][1] != on[i + 1][1]]
        s.S = out
    def fill(s, use=None):                                    # triangles over all points that keep every segment: shortest edges first
        ids = sorted(use if use is not None else {i for e in s.S for i in e}); P = s.P; E = set(s.S); near = lambda a, b: [e for e in E]
        def clash(a, b):
            A, B = P[a], P[b]; l = math.dist(A, B)
            for k in ids:
                if k in (a, b): continue
                p = P[k]; t = ((p[0] - A[0]) * (B[0] - A[0]) + (p[1] - A[1]) * (B[1] - A[1])) / (l * l)
                if 0 < t < 1 and abs(c2(A, B, p)) / l < 8e-4: return True
            for c, d in E:
                if a in (c, d) or b in (c, d): continue
                C, D = P[c], P[d]
                if c2(A, B, C) * c2(A, B, D) < 0 and c2(C, D, A) * c2(C, D, B) < 0: return True
            return False
        for _, a, b in sorted((math.dist(P[a], P[b]), a, b) for i, a in enumerate(ids) for b in ids[:i]):
            e = (min(a, b), max(a, b))
            if e not in E and not clash(a, b): E.add(e)
        nb = {i: set() for i in ids}; [(nb[a].add(b), nb[b].add(a)) for a, b in E]; T = []
        for a in ids:
            for b in nb[a]:
                if b < a: continue
                for c in nb[a] & nb[b]:
                    if c < b: continue
                    t = (P[a], P[b], P[c])
                    if abs(c2(*t)) / max(math.dist(t[0], t[1]), math.dist(t[1], t[2]), math.dist(t[0], t[2])) < 8e-4 or any(k not in (a, b, c) and inside(t, P[k], 1e-9) for k in ids): continue
                    T.append((a, b, c) if c2(*t) > 0 else (a, c, b))
        return T
def buried(F, hulls):                                         # what lies wholly inside another solid piece is never seen
    keep = []
    for f in F:
        n = unit(cross(sub(f[2][1], f[2][0]), sub(f[2][2], f[2][0]))); t = f[2]; m = tuple(sum(p[i] for p in t) / 3 for i in range(3))
        if n is None: continue
        S = [tuple(p[i] * .97 + m[i] * .03 + n[i] * 8e-3 for i in range(3)) for p in t] + [tuple(m[i] + n[i] * 8e-3 for i in range(3))]
        if not any(q == f[0] and all(dot(k, p) < d + 1e-4 for p in S for k, d in H) for q, H in hulls): keep.append(f)
    return keep
def mend(F, depth=.30, tol=.012, thin=.13):                             # F: [(part, material, (p, p, p))]; returns the same, mended
    F = [(q, m, t) for q, m, t in F if unit(cross(sub(t[1], t[0]), sub(t[2], t[0])))]; N = [unit(cross(sub(t[1], t[0]), sub(t[2], t[0]))) for _, _, t in F]; edges = {}
    for i, (_, _, t) in enumerate(F):
        for k in range(3): edges.setdefault(tuple(sorted((key(t[k]), key(t[(k + 1) % 3])))), []).append(i)
    piece = list(range(len(F)))                               # which triangles hang together
    def root(i):
        while piece[i] != i: piece[i] = piece[piece[i]]; i = piece[i]
        return i
    for l in edges.values(): [piece.__setitem__(root(l[0]), root(j)) for j in l[1:] if root(l[0]) != root(j)]
    solid = {}
    for i in range(len(F)):                                   # a piece is a loose sheet if all of it looks the same way
        r = root(i); solid.setdefault(r, []).append(i)
    loose = {r: all(dot(N[i], N[l[0]]) > .999 for i in l) for r, l in solid.items()}; done = [False] * len(F); out = []; cut = 0
    for i in sorted(range(len(F)), key=lambda i: dot(N[i], F[i][2][0])):
        if done[i]: continue
        n = N[i]; u = unit(cross(n, (0, 1, 0) if abs(n[1]) < .9 else (1, 0, 0))); v = cross(n, u); flat = lambda t: tuple((dot(p, u), dot(p, v)) for p in t); d0 = dot(n, F[i][2][0])
        same = [j for j in range(len(F)) if not done[j] and F[j][0] == F[i][0] and dot(N[j], n) > .9995 and all(abs(dot(n, p) - d0) < 2e-3 for p in F[j][2])]
        over = [j for j in range(len(F)) if not done[j] and F[j][0] == F[i][0] and j not in same and dot(N[j], n) > .97 and all(2e-3 <= dot(n, p) - d0 < depth for p in F[j][2])]
        for j in list(over):                                  # a thin board fixed to the surface, no thicker than a hand and nowhere past its edge, is painted on instead: its front is set in, the rest goes
            r = root(j)
            if r in loose and not loose[r] and dot(n, F[j][2][0]) - d0 <= thin and all(dot(N[k], n) > .97 or dot(n, p) - d0 < thin + 1e-3 for k in solid[r] for p in F[k][2]):
                front = [k for k in solid[r] if k in over]; base = [flat(F[b][2]) for b in same if root(b) != r]; ok = lambda p: any(all((c2(b[q], b[(q + 1) % 3], p) if c2(*b) > 0 else -c2(b[q], b[(q + 1) % 3], p)) > -.02 * math.dist(b[q], b[(q + 1) % 3]) for q in range(3)) for b in base)
                if front and all(ok(((t[a][0] + t[b][0]) / 2, (t[a][1] + t[b][1]) / 2)) for k in front for t in [flat(F[k][2])] for a in range(3) for b in range(3)) and all(p2 in {key(q) for k2 in front for q in F[k2][2]} or dot(n, p) - d0 < 2e-3 for k in solid[r] for p in F[k][2] for p2 in [key(p)]):
                    for k in solid[r]:
                        if k not in front and not done[k]: done[k] = True
                    loose[r] = True
        # only the part of the plane that is really covered is touched
        S2 = {j: flat(F[j][2]) for j in same + over}; hit = {(a, b) for a in same for b in over + same if (a < b or b in over) and overlap(S2[a], S2[b], tol)}
        if not hit: 
            for j in same: done[j] = True; out.append(F[j])
            continue
        cov = {b for _, b in hit if b in over}; cut += len(hit); sheets = [j for j in cov if loose[root(j)]]
        for j in list(sheets): sheets += [k for k in solid[root(j)] if k not in sheets and k in over]                      # a sheet is set in as a whole
        lay = sorted(set(same) | cov | set(sheets), key=lambda j: (round(dot(n, F[j][2][0]) - d0, 3), j)); net = Net(); segs = []
        for j in lay: q = [net.pt(p) for p in S2.setdefault(j, flat(F[j][2]))]; segs += [(q[0], q[1]), (q[1], q[2]), (q[2], q[0])]
        def label(p):
            for j in reversed(lay):
                if inside(S2[j], p): return F[j][1] if j in same or j in sheets else None
            return None
        mid = lambda t: tuple(sum(net.P[k][i] for k in t) / 3 for i in (0, 1)); net.split(segs); T = net.fill(); L = [label(mid(t)) for t in T]; side = {}
        for t, l in zip(T, L): [side.setdefault(tuple(sorted((t[k], t[(k + 1) % 3]))), []).append(l) for k in range(3)]
        keep = {e for e, l in side.items() if len(l) == 1 and l[0] is not None or len(l) == 2 and l[0] != l[1]}; deg = {}; [deg.setdefault(k, set()).add(a + b - k) for a, b in keep for k in (a, b)]
        rim = set(); 
        for k, w in deg.items():                              # corners in the middle of a straight edge between the same two pieces go
            if len(w) == 2:
                a, b = w; A, B, C = net.P[a], net.P[b], net.P[k]
                if abs(c2(A, B, C)) / math.dist(A, B) < 8e-4 and side[tuple(sorted((a, k)))] in (side[tuple(sorted((b, k)))], side[tuple(sorted((b, k)))][::-1]): rim.add(k)
        for k in rim: a, b = deg[k]; keep -= {tuple(sorted((a, k))), tuple(sorted((b, k)))}; keep.add(tuple(sorted((a, b)))); deg[a].discard(k); deg[a].add(b); deg[b].discard(k); deg[b].add(a)
        net.S = keep; T = net.fill()
        for t in T:
            l = label(mid(t))
            if l is not None: P3 = [tuple(u[i] * net.P[k][0] + v[i] * net.P[k][1] + n[i] * d0 for i in range(3)) for k in t]; P3 = P3 if dot(cross(sub(P3[1], P3[0]), sub(P3[2], P3[0])), n) > 0 else P3[::-1]; out.append((F[i][0], l, tuple(P3)))
        for j in same + sheets: done[j] = True
    out += [F[j] for j in range(len(F)) if not done[j]]
    # a corner that lies on the middle of a neighbour's edge: the neighbour takes it in
    pts = {}; old = {key(p, 500) for _, _, t in F for p in t}; [pts.setdefault(key(p, 500), p) for _, _, t in out for p in t if key(p, 500) not in old]; todo = out; out = []; R = 0
    while todo:
        q, m, t = todo.pop(); hit = None; long = max(math.dist(t[0], t[1]), math.dist(t[1], t[2]), math.dist(t[0], t[2])); w = cross(sub(t[1], t[0]), sub(t[2], t[0]))
        if math.sqrt(dot(w, w)) / long < 5e-3 or len(out) > 3000: continue      # a splinter
        for k in range(3):
            a, b, c = t[k], t[(k + 1) % 3], t[(k + 2) % 3]; ab = sub(b, a); l2 = dot(ab, ab)
            for p in pts.values():
                if min(math.dist(p, x) for x in t) < 6e-3: continue
                s = dot(sub(p, a), ab) / l2
                if 0 < s < 1 and math.dist(p, tuple(a[i] + ab[i] * s for i in range(3))) < 1.5e-3: hit = (a, b, c, p); break
            if hit: break
        if hit: a, b, c, p = hit; todo += [(q, m, (a, p, c)), (q, m, (p, b, c))]; R += 1
        else: out.append((q, m, t))
    return out, cut
