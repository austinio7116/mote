"""mesh.py   the bodies as small numbers: walk over the surface from face to face; every new place is guessed from the face beside it"""
from pk import *
import collections
zz = lambda x: np.where(np.asarray(x) >= 0, 2 * np.asarray(x), -2 * np.asarray(x) - 1)
def load(n):
    v = arr('fig_%s.h' % n, n + '_v').reshape(-1, 11); f = arr('fig_%s.h' % n, n + '_f').reshape(-1, 3); s = open(FIGS + 'fig_%s.h' % n).read(); t = re.search(r'fig_%s = \{(.*?)\}' % n, s)[1].split(','); return v, f, [int(x) for x in re.findall(r', *(\d+)', re.search(r'fig_%s = \{(.*?)\};' % n, s)[1])]
def walk(v, f, nsolid, q=1):
    P, inv = np.unique(np.round(v[:, :3] / q).astype(int), axis=0, return_inverse=True); inv = inv.ravel(); S = collections.defaultdict(list); order = []; done = np.zeros(len(f), bool); place = {}; corners = collections.defaultdict(list); cnum = {}
    def corner(c): # which of the corners known at this place; -1 a new one
        l = corners[inv[c]]; a = tuple(v[c, 3:6]) + tuple(v[c, 9:])
        for i, x in enumerate(l):
            if tuple(v[x, 3:6]) + tuple(v[x, 9:]) == a: return i
        return -1
    def nk(c):      # normal known here?
        for i, x in enumerate(corners[inv[c]]):
            if (v[x, 3:6] == v[c, 3:6]).all(): return i
        return -1
    pl = []; pa = []        # places in order
    def emit(c, guess, near, uvg, S):
        p = inv[c]; new = p not in place
        if new:
            place[p] = len(place); r = P[p] - guess; S['pos'].append(zz(r)); w = v[c, 6:9]; m = [x for x in near]
            k = next((i for i, x in enumerate(m) if (v[x, 6:8] == w[:2]).all()), 3); S['bsame'].append(k)
            if k == 3: S['bone'].append(w[:2])
            if w[2] != 255 or 1: S['wt'].append((int(w[2]) - int(v[m[min(k, len(m) - 1)], 8] if m else 0)) & 255)
        i = -1 if new else corner(c)
        if not new: S['cref'].append(i + 1)
        if i < 0:
            S['uv'].append(((v[c, 9:] - uvg) & 255)); corners[p].append(c)
    for lo, hi in ((0, nsolid), (nsolid, len(f))):
        E = collections.defaultdict(list)
        for t in range(lo, hi):
            for a, b in ((0, 1), (1, 2), (2, 0)): E[(inv[f[t][a]], inv[f[t][b]])].append((t, a))
        st = []; left = list(range(lo, hi)); last = None
        def push(t, k): st.append((f[t][(k + 1) % 3], f[t][k], f[t][(k + 2) % 3]))      # the edge as the neighbour sees it, and the corner behind it
        for seed in left:
            if done[seed]: continue
            t = seed; c = f[t]; S['op'].append(3); near = [last] if last is not None else []
            for k in range(3):
                S['seed'].append(place.get(inv[c[k]], -1) + 1); emit(c[k], P[inv[near[-1]]] if near else 0, near[-1:], v[near[-1], 9:] if near else 0, S); near = near + [c[k]]
            done[t] = 1; order.append(t); [push(t, k) for k in (0, 1, 2)]
            while st:
                a, b, o = st.pop(); cand = [(t, k) for t, k in E[(inv[a], inv[b])] if not done[t]]
                if len(cand) < len(E[(inv[a], inv[b])]): continue      # one face on the other side was read already
                if not cand: S['op'].append(1); continue
                t, k = cand[0]; A, B, C = f[t][k], f[t][(k + 1) % 3], f[t][(k + 2) % 3]; p = inv[C]
                if p in place:      # one that is known: neighbour over an open edge?
                    nb = [];
                    for x in reversed(st[-60:]):
                        for q_ in (x[0], x[1]):
                            if inv[q_] not in nb and inv[q_] not in (inv[a], inv[b]): nb.append(inv[q_])
                    if p in nb: S['op'].append(2); S['cand'].append(min(nb.index(p), 255))
                    else: S['op'].append(4); S['far'].append(place[p])
                else: S['op'].append(0)
                sa, sb = A == a or (v[A] == v[a]).all(), B == b or (v[B] == v[b]).all(); S['seam'].append(int(sa) + 2 * int(sb))
                if not sa: emit(A, 0, [a], v[a, 9:], S)
                if not sb: emit(B, 0, [b], v[b, 9:], S)
                uvg = v[A, 9:] + v[B, 9:] - v[o, 9:] if sa and sb else (v[A, 9:] + v[B, 9:]) // 2
                emit(C, P[inv[a]] + P[inv[b]] - P[inv[o]], [A, B, o], uvg, S); done[t] = 1; order.append(t); last = C; push(t, (k + 1) % 3); push(t, (k + 2) % 3)
    return S, order

MS = 'op seed pos bsame bone wt uv seam cref cand far'.split()
def streams(v, f, nsolid):
    S, order = walk(v, f, nsolid); out = []
    for k in MS:
        w = {'pos': 3, 'bone': 2, 'uv': 2}.get(k, 1); a = np.array(S.get(k, []), int).reshape(-1, w)
        if k in ('seed', 'pos', 'far'): out += [(a >> 8, w, 8, 1), (a & 255, w, 8, 1)]
        else: assert a.size == 0 or a.max() < 256; out.append((a, w, {'op': 3, 'bsame': 2, 'seam': 2, 'cref': 4}.get(k, 8), 1))
        if k == 'cref': assert a.max() < 16
    return out, order
def unpack(st, n0, n1):
    b = np.concatenate([np.asarray(s[0], np.uint8).ravel() for s in st]); l = np.array([np.size(s[0]) for s in st], np.int32); P = np.zeros(900 * 10, np.uint8); C = np.zeros(1900 * 5, np.uint8); F = np.zeros(1300 * 3, np.uint16); left = ctypes.c_int(); p = lambda a: a.ctypes.data_as(ctypes.c_void_p)
    r = L.mesh_dec(p(b), p(l), n0, n1, p(P), p(C), p(F), ctypes.byref(left)); np_, nc = r >> 16, r & 65535; P = P[:np_ * 10].reshape(-1, 10); xyz = P[:, :6].copy().view(np.int16); C = C[:nc * 5].reshape(-1, 5); return xyz, P[:, 6:], C[:, :3].copy().view(np.int8), C[:, 3:], F[:(n0 + n1) * 3].reshape(-1, 3), left.value
if __name__ == '__main__':
    for n in ('brack', 'ilve'):
        v, f, m = load(n); st, order = streams(v, f, m[2]); q = pack(st); xyz, bw, nrm, uv, F, left = unpack(st, m[2], len(f) - m[2]); at = np.repeat(np.arange(len(xyz)), bw[:, 3]); G = F.astype(int); src = f[order]
        def canon(p, b, u): x = np.hstack([p, b, u]).reshape(-1, 3 * 8); return x
        a = canon(xyz[at[G.ravel()]], bw[at[G.ravel()], :3], uv[G.ravel()])
        # each face the same, with the same corner first or turned round
        s_ = np.hstack([v[src.ravel()][:, :3], v[src.ravel()][:, 6:]]).reshape(-1, 3, 8); a = a.reshape(-1, 3, 8); same = np.zeros(len(a), bool)
        for r in range(3): same |= (np.roll(s_, r, 1) == a).all((1, 2))
        # normals against those of build.py, corner by corner
        rn = nrm[G.ravel()].reshape(-1, 3, 3).astype(float); sn = v[src.ravel()][:, 3:6].reshape(-1, 3, 3).astype(float); best = np.full(len(a), 999.)
        for r in range(3): d = np.abs(np.roll(sn, r, 1) - rn).max((1, 2)); ok = (np.roll(s_, r, 1) == a).all((1, 2)); best[ok] = np.minimum(best[ok], d[ok])
        print(n, 'packed', len(q), 'left over', left, 'places', len(xyz), 'corners', len(uv), 'faces the same', same.sum(), 'of', len(a), 'normals differ: middle %.0f, 90%% under %.0f, most %.0f of 120' % (np.median(best), np.percentile(best, 90), best.max()), 'rooms', L.mesh_room(), L.pack_size())
