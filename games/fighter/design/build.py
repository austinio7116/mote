"""Builds a fighter: clothed high model -> low model with a painted picture -> src/fig_<name>.h     build.py NAME [tris]"""
import sys, os, subprocess, json
import numpy as np
from scipy.spatial import cKDTree
from human import *
from view import view, tris, normals, W as TMP

BONES = 'pelvis spine chest neck head clavL armL foreL handL clavR armR foreR handR thighL shinL footL toeL thighR shinR footR toeR x0 x1 x2 x3 x4 x5 x6 x7'.split()
BI = {b: i for i, b in enumerate(BONES)}; NB = len(BONES)
def bone_of(m):
    s = m[-1] if m[-2:] in ('.L', '.R') else ''
    b = m[:-2] if s else m
    if b in ('root', 'pelvis', 'spine05'): return 'pelvis'
    if b in ('spine04', 'spine03'): return 'spine'
    if b in ('spine02', 'spine01', 'breast'): return 'chest'
    if b.startswith('neck'): return 'neck'
    if b in ('clavicle', 'shoulder01'): return 'clav' + s
    if b.startswith('upperarm'): return 'arm' + s
    if b.startswith('lowerarm'): return 'fore' + s
    if b == 'wrist' or b.startswith('finger') or b.startswith('metacarpal'): return 'hand' + s
    if b.startswith('upperleg'): return 'thigh' + s
    if b.startswith('lowerleg'): return 'shin' + s
    if b == 'foot': return 'foot' + s
    if b.startswith('toe'): return 'toe' + s
    return 'head'

ss = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a + 1e-12), 0, 1))
def rgb(h): return np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)]) / 255.
def lerp(a, b, t): t = np.asarray(t)[..., None]; return a * (1 - t) + b * t

class Part:
    def __init__(s, name, V, T, B, two=0, dens=1.0, shine=0):
        s.name, s.V, s.T, s.B, s.two, s.dens, s.shine = name, np.array(V, float), np.array(T, int), np.array(B, float), two, dens, shine
def compact(V, T, *rest):
    u = np.unique(T); m = np.full(len(V), -1); m[u] = np.arange(len(u)); return (V[u], m[T]) + tuple(r[u] for r in rest)
def edges_open(T):
    e = np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]); k = {}
    for a, b in e: k[(a, b)] = 1
    return [(a, b) for a, b in e if (b, a) not in k]
def smooth(V, T, it, mask=None, lam=.5):
    n = len(V); e = np.unique(np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), 1), axis=0)
    op = set(x for p in edges_open(T) for x in p); fix = np.zeros(n, bool); fix[list(op)] = True
    d = np.bincount(e.ravel(), minlength=n)[:, None]; w = np.ones(n) if mask is None else mask; w = np.where(fix, 0, w)[:, None]
    for _ in range(it):
        A = np.zeros_like(V); np.add.at(A, e[:, 0], V[e[:, 1]]); np.add.at(A, e[:, 1], V[e[:, 0]]); V = V + lam * w * (A / np.maximum(d, 1) - V)
    return V
def weld(V, T, *r):
    k = np.round(V * 1e5).astype(np.int64); _, i, inv = np.unique(k, axis=0, return_index=True, return_inverse=True); return (V[i], inv.ravel()[T]) + tuple(x[i] for x in r)
def subdivide(V, T, *att):
    e = np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), 1); u, inv = np.unique(e, axis=0, return_inverse=True); inv = inv.ravel() + len(V); m = len(T)
    a, b, c = inv[:m], inv[m:2 * m], inv[2 * m:]
    T2 = np.concatenate([np.stack([T[:, 0], a, c], 1), np.stack([a, T[:, 1], b], 1), np.stack([c, b, T[:, 2]], 1), np.stack([a, b, c], 1)])
    return (np.concatenate([V, (V[u[:, 0]] + V[u[:, 1]]) / 2]), T2) + tuple(np.concatenate([x, (x[u[:, 0]] + x[u[:, 1]]) / 2]) for x in att)

class Figure:
    def __init__(s, mix, height, extra=None):
        h = s.h = Human(mix); h.fist('L'); h.fist('R')
        if extra: extra(h)
        body = np.unique([v for f, g in zip(h.F, h.G) if g == 'body' for v in f]); k = height / h.V[body, 1].max(); h.V *= k
        s.B = np.zeros((h.n, NB))
        for m, (i, w) in h.W.items(): s.B[i, BI[bone_of(m)]] += w
        t = s.B.sum(1); s.B[t > 0] /= t[t > 0][:, None]; s.none = t == 0
        s.hidefist = np.zeros(h.n); s.parts = []; J = h.head; s.J = {}
        for sd in 'LR':
            s.J['clav' + sd] = J('clavicle.' + sd); s.J['arm' + sd] = J('upperarm01.' + sd); s.J['fore' + sd] = J('lowerarm01.' + sd); s.J['hand' + sd] = J('wrist.' + sd)
            s.J['thigh' + sd] = J('upperleg01.' + sd); s.J['shin' + sd] = J('lowerleg01.' + sd); s.J['foot' + sd] = J('foot.' + sd); s.J['toe' + sd] = J('toe2-1.' + sd)
        s.J['pelvis'] = (s.J['thighL'] + s.J['thighR']) / 2 + [0, .06, 0]; s.J['spine'] = J('spine04'); s.J['chest'] = J('spine02'); s.J['neck'] = J('neck01'); s.J['head'] = J('head')
        s.eye = {sd: h.V[np.unique([v for f, g in zip(h.F, h.G) if g == 'helper-%s-eye' % sd.lower() for v in f])].mean(0) for sd in 'LR'}
        s.top = h.V[body, 1].max()
        s.Tt = tris([f for f, g in zip(h.F, h.G) if g == 'helper-tights']); s.Tb = tris([f for f, g in zip(h.F, h.G) if g == 'body'])
        if s.none[np.unique(s.Tt)].any():      # weights for the tights from the body below
            q = np.unique(s.Tt); d, i = cKDTree(h.V[body]).query(h.V[q]); s.B[q] = np.where(s.none[q][:, None], s.B[body[i]], s.B[q])
    def shell(s, name, keep, off, sm=0, src='t', lip=.012, disp=None, **k):
        """cloth: the faces of the body suit whose corners pass keep(p, b), pushed out by off(p, n, b)"""
        T = s.Tt if src == 't' else s.Tb; V = s.h.V
        ok = np.zeros(len(V), bool); u = np.unique(T); ok[u] = keep(V[u], s.B[u]); T = T[ok[T].all(1)]
        V, T, B = compact(V, T, s.B); V, T, B = weld(V, T, B)
        V = smooth(V, T, sm); N = normals(V, T); o = off(V, N, B) if callable(off) else off; V2 = V + N * np.asarray(o).reshape(-1, 1) if np.ndim(o) < 2 else V + o
        for _ in range(2): V2 = np.concatenate([V2]) if 0 else smooth(V2, T, 1, lam=.3)
        for _ in range(1): V2, T, B, V = subdivide(V2, T, B, V)
        if disp: V2 = V2 + normals(V2, T) * disp(V2)[:, None]
        if lip:
            op = edges_open(T); n = len(V2); m = {}
            for a, b in op:
                for x in (a, b):
                    if x not in m: m[x] = n + len(m)
            ix = np.array(list(m)); N2 = normals(V2, T); V2 = np.concatenate([V2, V2[ix] - N2[ix] * lip]); B = np.concatenate([B, B[ix]])
            T = np.concatenate([T, [[b, a, m[a]] for a, b in op], [[b, m[a], m[b]] for a, b in op]])
        p = Part(name, V2, T, B, **k); s.parts.append(p); return p
    def skin(s, name, hide, **k):
        u = np.unique(s.Tb); ok = np.zeros(s.h.n, bool); ok[u] = ~hide(s.h.V[u], s.B[u]) & (s.hidefist[u] < .3); T = s.Tb[ok[s.Tb].all(1)]
        V, T, B = compact(s.h.V, T, s.B); s.parts.append(Part(name, V, T, B, **k)); return s.parts[-1]
    def fists(s, name, **k):
        """solid fists: a hull round the curled fingers and one round the thumb"""
        from scipy.spatial import ConvexHull
        h = s.h; s.hidefist = np.zeros(h.n); body = np.unique(s.Tb); on = np.zeros(h.n, bool); on[body] = True
        for sd in 'LR':
            fw = sum(h.w('finger%d-%d.%s' % (f, g, sd)) for f in range(2, 6) for g in (1, 2, 3)); th = sum(h.w('finger1-%d.%s' % (g, sd)) for g in (2, 3)); s.hidefist += fw + th; wr = h.head('wrist.' + sd)
            pm = sum(h.w('metacarpal%d.%s' % (m, sd)) for m in (1, 2, 3, 4)); P = h.V[on & ((fw > .5) | (pm > .6))]
            out = []
            for Q, grow in ((P, 1.03), (h.V[on & (th > .5)], 1.25)):
                c = Q.mean(0)
                if Q is not P: Q = Q + (P.mean(0) - c) * .30
                H = ConvexHull(Q); V, T = compact(Q, H.simplices); n = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); f = np.einsum('ij,ij->i', n, V[T].mean(1) - V.mean(0)) < 0; T[f] = T[f][:, ::-1]
                V, T = subdivide(V, T); V, T = subdivide(V, T); V = smooth(V, T, 3); V = V.mean(0) + (V - V.mean(0)) * grow * 1.13; out.append((V, T))
            s.add(name, out[0][0], out[0][1], {'hand' + sd: 1}, **k); k2 = dict(k); k2['dens'] = k.get('dens', 1) * .7; s.add(name, out[1][0], out[1][1], {'hand' + sd: 1}, **k2)
    def add(s, name, V, T, bones, **k):
        B = np.zeros((len(V), NB))
        for b, w in bones.items(): B[:, BI[b]] += w
        B /= B.sum(1, keepdims=True); s.parts.append(Part(name, V, T, B, **k)); return s.parts[-1]

def thin(V, T, K, goal):
    import ctypes; so = TMP + 'thin.so'; c = os.path.dirname(os.path.abspath(__file__)) + '/thin.c'
    if not os.path.exists(so) or os.path.getmtime(so) < os.path.getmtime(c): subprocess.check_call(['gcc', '-O2', '-shared', '-fPIC', c, '-o', so, '-lm'])
    V, T, K = weld(V, T, K); T = T[(T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2])]; V = np.ascontiguousarray(V, np.float64).copy(); T = np.ascontiguousarray(T, np.int32).copy(); K = np.ascontiguousarray(K, np.float64).copy(); p = lambda a: a.ctypes.data_as(ctypes.c_void_p)
    n = ctypes.CDLL(so).thin(p(V), len(V), p(T), len(T), p(K), int(goal)); return compact(V, T[:n].astype(int))

def grid(P, close=False):
    """P[i][j] points -> V, T"""
    P = np.asarray(P, float); n, m = P.shape[:2]; V = P.reshape(-1, 3); T = []
    for i in range(n - 1):
        for j in range(m if close else m - 1):
            a, b, c, d = i * m + j, i * m + (j + 1) % m, (i + 1) * m + j, (i + 1) * m + (j + 1) % m; T += [[a, c, b], [b, c, d]]
    return V, np.array(T)

def occlusion(V, T, N, nd=90, res=420):
    """how much of the sky each corner sees, weighted by the way it looks; from pictures of depth"""
    import ctypes; from view import L, fp
    i = np.arange(nd) + .5; ph = np.arccos(1 - 2 * i / nd); th = np.pi * (1 + 5 ** .5) * i; D = np.stack([np.cos(th) * np.sin(ph), np.cos(ph), np.sin(th) * np.sin(ph)], 1)
    lo, hi = V.min(0), V.max(0); c = (lo + hi) / 2; r = np.linalg.norm(hi - lo) / 2; sc = res / (2 * r); a = np.zeros(len(V)); tot = np.zeros(len(V)); up = np.zeros(len(V))
    Vf, Tf = np.ascontiguousarray(V, np.float32), np.ascontiguousarray(T, np.int32); C = np.zeros_like(Vf); out = np.zeros((res, res, 3), np.uint8); z = np.zeros(res * res, np.float32)
    for d in D:
        f = -d; rt = np.cross(f, [0, 1, 0] if abs(f[1]) < .95 else [1, 0, 0]); rt /= np.linalg.norm(rt); u = np.cross(rt, f)
        cam = np.array([*rt, *u, *f, *c, sc], np.float32); L.view(fp(Vf), len(Vf), Tf.ctypes.data_as(ctypes.c_void_p), len(Tf), fp(C), fp(C), fp(cam), res, res, out.ctypes.data_as(ctypes.c_void_p), fp(z))
        w = np.clip(N @ d, 0, 1); q = V + N * .006 - c; x = np.clip((res / 2 + sc * (q @ rt)).astype(int), 0, res - 1); y = np.clip((res / 2 - sc * (q @ u)).astype(int), 0, res - 1)
        vis = (q @ f) < z[y * res + x] + .004; sky = .55 + .45 * d[1]; a += w * vis * sky; tot += w * sky; up += w * vis * max(d[1], 0)
    return a / np.maximum(tot, 1e-6)

def finish(fig, name, paint, ntri=1100, tex=128, chains=(), dens=None, colours=62):
    """merge, darken corners, thin out, unwrap, paint, write"""
    H = []
    for i, p in enumerate(fig.parts):
        V, T, B = p.V, p.T, p.B
        while len(V) < 5000 or np.linalg.norm(V[T[:, 0]] - V[T[:, 1]], axis=1).mean() > .010:
            if len(V) > 60000: break
            V, T, B = subdivide(V, T, B)
        H.append((V, T, B, np.full(len(V), i)))
    off = np.cumsum([0] + [len(h[0]) for h in H]); V = np.concatenate([h[0] for h in H]); T = np.concatenate([h[1] + o for h, o in zip(H, off)]); P = np.concatenate([h[3] for h in H]); N = np.concatenate([normals(h[0], h[1]) for h in H])
    ao = occlusion(V, T, N); print('high model', len(V), 'corners', len(T), 'faces')
    C = np.zeros((len(V), 3)); G = np.zeros(len(V))
    for i, p in enumerate(fig.parts):
        m = P == i; r = paint(fig, p.name, V[m], N[m], ao[m]); C[m], G[m] = r if isinstance(r, tuple) else (r, 0)
    # painted light: corners dark, tops lit, the fine shape brought out
    L = np.array([-.25, .75, .6]); L /= np.linalg.norm(L); face = np.isin(P, [i for i, p in enumerate(fig.parts) if p.name in ('skin', 'beard', 'eye') or getattr(p, 'lit', 0)]) & (V[:, 1] > fig.J['head'][1] - .02) & (V[:, 2] > fig.eye['L'][2] - .09); ao = np.where(face, np.maximum(ao, .80), ao); ao = np.where(np.isin(P, [i for i, p in enumerate(fig.parts) if getattr(p, 'lit', 0) == 2]), np.maximum(ao, .62), ao); lit = (.62 + .38 * np.clip(N @ L, -1, 1)) * (.35 + .65 * np.clip(ao * 1.25, 0, 1))
    C2 = np.clip(C * (.45 + .75 * lit)[:, None], 0, 1); C2 = C2
    # low model in Blender
    import pickle; KK = [np.asarray(dens(fig, p.name, p.V), float) if dens else np.ones(len(p.V)) for p in fig.parts]
    ar = [(np.linalg.norm(np.cross(p.V[p.T[:, 1]] - p.V[p.T[:, 0]], p.V[p.T[:, 2]] - p.V[p.T[:, 0]]), axis=1) / 2 * k[p.T].mean(1)).sum() * p.dens for p, k in zip(fig.parts, KK)]
    ar = np.sqrt(ar); share = ar / ar.sum() * ntri; CV, CT, CP = [], [], []
    for i, p in enumerate(fig.parts):
        V_, T_, K_ = p.V, p.T, KK[i]
        while len(T_) < share[i] * 6: V_, T_, K_ = subdivide(V_, T_, K_)
        lo_v, lo_t = thin(V_, T_, K_ ** 2, max(4, int(share[i]))); CT.append(lo_t + sum(map(len, CV))); CV.append(lo_v); CP += [i] * len(lo_t); print('  %-9s %4d' % (p.name, len(lo_t)), end='')
    print(); pickle.dump(dict(low=(np.concatenate(CV).tolist(), np.concatenate(CT).tolist(), CP), parts=[(p.V.tolist(), p.T.tolist(), k.tolist(), float(p.dens)) for p, k in zip(fig.parts, KK)]), open(TMP + 'hi_%s.pk' % name, 'wb'))
    q = subprocess.run(['blender', '-b', '-t', '4', '--python', os.path.dirname(os.path.abspath(__file__)) + '/unwrap.py', '--', TMP + 'hi_%s.pk' % name, TMP + 'lo_%s.pk' % name], capture_output=True, text=True)
    if 'THIN OK' not in q.stdout: print(q.stdout[-3000:], q.stderr[-3000:]); sys.exit(1)
    print(q.stdout[q.stdout.index('THIN OK'):].split('\n')[0]); d = {k: np.array(v) for k, v in pickle.load(open(TMP + 'lo_%s.pk' % name, 'rb')).items()}; lv, lt, lu, lp = d['V'], d['T'], d['UV'], d['P']            # corners, faces, uv per face corner, part per face
    # bones per corner: from the nearest corner of the same part
    lo_, hi_ = lu.reshape(-1, 2).min(0), lu.reshape(-1, 2).max(0); lu = (lu - lo_) / (hi_ - lo_) * .985 + .0075; trees = [cKDTree(V[P == i]) for i in range(len(fig.parts))]; idx = [np.nonzero(P == i)[0] for i in range(len(fig.parts))]
    BH = np.concatenate([h[2] for h in H]); vp = np.zeros(len(lv), int); vp[lt.ravel()] = np.repeat(lp, 3); lb = np.zeros((len(lv), NB)); 
    for i in range(len(fig.parts)):
        m = np.nonzero(vp == i)[0]
        if len(m): dd, j = trees[i].query(lv[m], k=6); w = 1 / (dd + 1e-4); lb[m] = (BH[idx[i][j]] * (w / w.sum(1, keepdims=True))[:, :, None]).sum(1)
    b2 = np.argsort(-lb, 1)[:, :2]; w2 = np.take_along_axis(lb, b2, 1); w2 = w2 / w2.sum(1, keepdims=True); w0 = np.round(w2[:, 0] * 255).astype(int)
    # normals: smooth over the part, but only between faces that turn less than 60 degrees
    fn = np.cross(lv[lt[:, 1]] - lv[lt[:, 0]], lv[lt[:, 2]] - lv[lt[:, 0]]); fa = np.linalg.norm(fn, axis=1); fu = fn / (fa[:, None] + 1e-12); near = [[] for _ in lv]
    for f, t in enumerate(lt):
        for x in t: near[x].append(f)
    cn = np.zeros((len(lt), 3, 3))
    for f, t in enumerate(lt):
        for k, x in enumerate(t):
            q = [g for g in near[x] if fu[g] @ fu[f] > .3]; n = fn[q].sum(0); cn[f, k] = n / (np.linalg.norm(n) + 1e-12)
    # the picture
    img = np.zeros((tex, tex, 3)); got = np.zeros((tex, tex), bool); glow = np.zeros((tex, tex), bool)
    for f, t in enumerate(lt):
        uv = lu[f] * tex; x0, y0 = np.floor(uv.min(0) - 1).astype(int); x1, y1 = np.ceil(uv.max(0) + 1).astype(int); xs, ys = np.meshgrid(np.arange(max(0, x0), min(tex, x1 + 1)), np.arange(max(0, y0), min(tex, y1 + 1)))
        p = np.stack([xs.ravel() + .5, ys.ravel() + .5], 1); a, b, c = uv; det = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        if abs(det) < 1e-9: continue
        w1 = ((p[:, 0] - a[0]) * (c[1] - a[1]) - (p[:, 1] - a[1]) * (c[0] - a[0])) / det; w2_ = ((b[0] - a[0]) * (p[:, 1] - a[1]) - (b[1] - a[1]) * (p[:, 0] - a[0])) / det; w0_ = 1 - w1 - w2_
        e = -.75 / max(1, np.sqrt(abs(det))); ok = (w0_ > e) & (w1 > e) & (w2_ > e)
        if not ok.any(): continue
        ins = (w0_ >= 0) & (w1 >= 0) & (w2_ >= 0); bw = np.clip(np.stack([w0_, w1, w2_], 1)[ok], 0, 1); bw /= bw.sum(1, keepdims=True); pos = bw @ lv[t]; i = lp[f]
        dd, j = trees[i].query(pos, k=5); w = 1 / (dd + 1e-3); col = (C2[idx[i][j]] * (w / w.sum(1, keepdims=True))[:, :, None]).sum(1); gl = G[idx[i][j[:, 0]]] > 0
        X, Y, I = xs.ravel()[ok], ys.ravel()[ok], ins[ok]; put = I | ~got[Y, X]; img[Y[put], X[put]] = col[put]; glow[Y[put], X[put]] = gl[put]; got[Y[I], X[I]] = True
    from PIL import Image
    full = got | (img.sum(2) > 0); ii = cKDTree(np.argwhere(full)).query(np.argwhere(~full))[1]; img[~full] = img[full][ii]; glow[~full] = False
    im8 = (np.clip(img, 0, 1) * 255).astype(np.uint8); Image.fromarray(im8).save(TMP + 'tex_%s.png' % name)
    pal = kmeans(img[full & ~glow], colours); ix = cKDTree(pal).query(img.reshape(-1, 3))[1].reshape(tex, tex); gc = img[glow]
    if len(gc): pg = kmeans(gc, 64 - colours); ix[glow] = colours + cKDTree(pg).query(gc)[1]; pal = np.concatenate([pal, pg])
    pal = np.concatenate([pal, np.zeros((64 - len(pal), 3))]); print('picture used', got.mean())
    # corners of the drawing: one for every different (corner, uv, normal)
    uvk = lu * tex * 2; key = {}; ov = []; of = np.zeros((len(lt), 3), int); q8 = lambda x: np.clip(np.round(x), 0, 255).astype(int)
    for f, t in enumerate(lt):
        for k, x in enumerate(t):
            n = np.round(cn[f, k] * 120).astype(int); u = q8(lu[f, k] * tex * (256 / tex) - .0); K = (x, *(np.round(uvk[f, k]).astype(int)), *np.round(n / 40).astype(int))
            if K not in key: key[K] = len(ov); ov.append((x, n, u))
            of[f, k] = key[K]
    print('%s: %d faces, %d corners, %d drawn corners' % (name, len(lt), len(lv), len(ov)))
    np.savez(TMP + 'fig_%s.npz' % name, V=lv, T=lt, P=lp, N=cn, UV=lu, img=im8, ix=ix, pal=pal, names=[p.name for p in fig.parts])
    order = np.argsort(lp, kind='stable'); two = np.array([p.two for p in fig.parts])[lp]
    order = np.concatenate([order[two[order] == 0], order[two[order] == 1]]); n1 = int((two == 0).sum())
    o = ['/* made by design/build.py - do not edit */']
    vv = [[*np.round(lv[x] * 10000).astype(int), *n, b2[x][0], b2[x][1], w0[x], *u] for x, n, u in ov]
    o.append('static const FigVert %s_v[%d] = {\n%s };' % (name, len(vv), '\n'.join('{%s},' % ','.join(map(str, v)) for v in vv)))
    o.append('static const uint16_t %s_f[%d] = {\n%s };' % (name, len(lt) * 3, ','.join(str(x) for f in order for x in of[f])))
    o.append('static const uint8_t %s_t[%d] = {%s};' % (name, tex * tex, ','.join(map(str, ix.ravel()))))
    o.append('static const uint8_t %s_p[192] = {%s};' % (name, ','.join(str(int(round(v * 255))) for c in pal for v in c)))
    j = [fig.J[b] for b in BONES if b in fig.J]; j += [np.zeros(3)] * (29 - len(j))
    ch = []
    for c in chains:                                                                          # (parent bone, first x bone, points)
        n = len(c[2]) - 1; ch.append((BI[c[0]], c[1], n | (c[3] if len(c) > 3 else 0) << 4))      # high half: how soft it hangs (0: as before)
        for a in range(n): j[21 + c[1] + a] = np.array(c[2][a])
    ends = [c[2][-1] for c in chains]
    o.append('static const float %s_j[29][3] = {%s};' % (name, ','.join('{%.4ff,%.4ff,%.4ff}' % tuple(p) for p in j)))
    o.append('static const float %s_e[%d][3] = {%s};' % (name, max(1, len(ends)), ','.join('{%.4ff,%.4ff,%.4ff}' % tuple(p) for p in (ends or [(0, 0, 0)]))))
    o.append('static const uint8_t %s_c[%d][3] = {%s};' % (name, max(1, len(ch)), ','.join('{%d,%d,%d}' % c for c in (ch or [(0, 0, 0)]))))
    o.append('static const Fig fig_%s = { %s_v, %s_f, %s_t, %s_p, %s_j, %s_e, %s_c, %d, %d, %d, %d, %d, %d };' % (name, *[name] * 7, len(vv), len(lt), n1, len(ch), {128: 7, 256: 8}[tex], colours))
    open(os.path.dirname(os.path.abspath(__file__)) + '/figs/fig_%s.h' % name, 'w').write('\n'.join(o) + '\n')
    print('bytes', len(vv) * 14 + len(lt) * 6 + tex * tex + 192)

def kmeans(X, k, it=12):
    rs = np.random.RandomState(1); X = X[rs.permutation(len(X))[:12000]]; u = np.unique(np.round(X * 60), axis=0) / 60
    if len(u) <= k: return u
    C = X[rs.permutation(len(X))[:1]].copy()
    for _ in range(k - 1): d = cKDTree(C).query(X)[0] ** 1.6; C = np.concatenate([C, X[rs.choice(len(X), 1, p=d / d.sum())]])
    for _ in range(it):
        i = cKDTree(C).query(X)[1]
        for j in range(k):
            m = i == j
            if m.any(): C[j] = X[m].mean(0)
    return C

if __name__ == '__main__':
    import importlib; m = importlib.import_module('fig_' + sys.argv[1]); m.build(*[int(a) for a in sys.argv[2:]])
