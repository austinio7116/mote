"""Solid models turned into pixel art: distance fields, one light from the upper left, a cool one from below right, soft shade in the corners, and then a few colours for each material.
x right, y down, z towards you; one unit is one pixel of the finished picture."""
import numpy as np
L = np.array([-.52, -.66, .54]); L /= np.linalg.norm(L); B = np.array([.75, .45, .1]); B /= np.linalg.norm(B)
def ln(v): return np.sqrt((v * v).sum(-1))
def ball(p, c, r): return ln(p - np.array(c, float)) - r
def egg(p, c, r): r = np.array(r, float); q = p - np.array(c, float); k0 = ln(q / r); k1 = ln(q / (r * r)); return k0 * (k0 - 1) / np.maximum(k1, 1e-6)
def rod(p, a, b, r, r2=None): a = np.array(a, float); b = np.array(b, float); pa = p - a; ba = b - a; h = np.clip((pa @ ba) / (ba @ ba), 0, 1); return ln(pa - h[..., None] * ba) - (r if r2 is None else r + (r2 - r) * h)
def box(p, c, s, r=1): q = np.abs(p - np.array(c, float)) - np.array(s, float) + r; return ln(np.maximum(q, 0)) + np.minimum(q.max(-1), 0) - r
def ring(p, c, R, r, ax=2): q = p - np.array(c, float); o = [i for i in range(3) if i != ax]; a = np.sqrt((q[..., o] ** 2).sum(-1)) - R; return np.sqrt(a * a + q[..., ax] ** 2) - r
def disc(p, c, R, hh, r=.6, ax=2): q = p - np.array(c, float); o = [i for i in range(3) if i != ax]; a = np.sqrt((q[..., o] ** 2).sum(-1)) - R + r; b = np.abs(q[..., ax]) - hh + r; return np.minimum(np.maximum(a, b), 0) + np.sqrt(np.maximum(a, 0) ** 2 + np.maximum(b, 0) ** 2) - r
def smin(a, b, k): h = np.clip(.5 + .5 * (b - a) / k, 0, 1); return b + (a - b) * h - k * h * (1 - h)
def cut(a, b, k=0): return np.maximum(a, -b) if not k else -smin(-a, b, k)
def turn(p, c, a, ax=2): c = np.array(c, float); q = p - c; i, j = [k for k in range(3) if k != ax]; r = q.copy(); ca, sa = np.cos(a), np.sin(a); r[..., i] = ca * q[..., i] + sa * q[..., j]; r[..., j] = -sa * q[..., i] + ca * q[..., j]; return r + c
def render(scene, w, h, ramps, ss=4, depth=60, look=(0, 0), dith=.0, rim=1.0, flat=()):
    """scene(p) -> list of (distance, material name); ramps: name -> colours dark to light. Returns h x w x 4 uint8"""
    X, Y = np.meshgrid((np.arange(w * ss) + .5) / ss + look[0], (np.arange(h * ss) + .5) / ss + look[1]); P = np.stack([X, Y, np.full_like(X, depth)], -1).reshape(-1, 3); live = np.ones(len(P), bool); hit = np.zeros(len(P), bool); t = np.zeros(len(P))
    names = [n for _, n in scene(P[:1])]
    def dist(p): return np.min(np.stack([d for d, _ in scene(p)], 0), 0)
    for _ in range(90):
        i = np.where(live)[0]
        if not len(i): break
        q = P[i].copy(); q[:, 2] -= t[i]; d = dist(q); t[i] += np.maximum(d * .8, .02); hit[i[d < .03]] = 1; live[i[(d < .03) | (t[i] > depth * 2)]] = 0
    I = np.where(hit)[0]; q = P[I].copy(); q[:, 2] -= t[I]; D = np.stack([d for d, _ in scene(q)], 0); mat = D.argmin(0); e = .12; N = np.stack([dist(q + np.eye(3)[k] * e) - dist(q - np.eye(3)[k] * e) for k in range(3)], -1); N /= np.maximum(ln(N), 1e-6)[:, None]
    ao = np.zeros(len(I)); 
    for k, s in enumerate((.8, 1.8, 3.6, 6)): ao += np.clip(s - dist(q + N * s), 0, s) / s * (.42, .3, .2, .14)[k]
    sh = np.ones(len(I)); tt = np.full(len(I), .6)
    for _ in range(26): d = dist(q + N * .15 + L * tt[:, None]); sh = np.minimum(sh, np.clip(9 * d / tt, 0, 1)); tt += np.clip(d, .35, 4)
    dl = np.clip(N @ L, 0, 1); hv = L + np.array([0, 0, 1]); hv /= np.linalg.norm(hv); sp = np.clip(N @ hv, 0, 1) ** 24; bk = np.clip(N @ B, 0, 1) ** 2 * np.clip(1 - N[:, 2], 0, 1); v = (.24 + .78 * dl * (.35 + .65 * sh)) * (1 - .75 * np.clip(ao, 0, 1)) + .5 * sp ** 1.6 * sh + .34 * rim * bk + .06 * np.clip(-N[:, 1], 0, 1)
    for k, n in enumerate(names):
        if n in flat: v[mat == k] = .8 + 0 * v[mat == k]
    V = np.zeros(w * h * ss * ss); M = np.full(w * h * ss * ss, -1); V[I] = v; M[I] = mat; V = V.reshape(h, ss, w, ss).transpose(0, 2, 1, 3).reshape(h, w, -1); M = M.reshape(h, ss, w, ss).transpose(0, 2, 1, 3).reshape(h, w, -1); out = np.zeros((h, w, 4), np.uint8)
    uniq = sorted(set(names)); mid = np.array([uniq.index(n) for n in names] + [-1])
    for y in range(h):
        for x in range(w):
            m = mid[M[y, x]]; on = m >= 0
            if on.mean() < .5: continue
            u, c = np.unique(m[on], return_counts=True); b = u[c.argmax()]; val = V[y, x][m == b].mean(); R = ramps[uniq[b]]; f = np.clip(val * .92, 0, .999) ** 1.12 * len(R); i = int(f); fr = f - i
            if dith and fr > 1 - dith and (x + y) & 1: i += 1
            i = min(i, len(R) - 1); s = R[i]; out[y, x] = (int(s[:2], 16), int(s[2:4], 16), int(s[4:], 16), 255)
    return out
def tidy(a, n=1):      # a pixel alone among others that agree takes their colour
    for _ in range(n):
        b = a.copy()
        for y in range(1, a.shape[0] - 1):
            for x in range(1, a.shape[1] - 1):
                if not a[y, x, 3]: continue
                q = [tuple(a[y + j, x + i]) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))]
                if tuple(a[y, x]) not in q:
                    m = max(set(q), key=q.count)
                    if q.count(m) >= 3 and m[3]: b[y, x] = m
        a = b
    return a
def edge(a, k=.55, col=(16, 12, 30)):      # the side away from the light ends in a dark line inside the shape
    b = a.copy(); h, w = a.shape[:2]; o = lambda y, x: 0 <= y < h and 0 <= x < w and a[y, x, 3] > 0
    for y in range(h):
        for x in range(w):
            if a[y, x, 3] and (not o(y + 1, x) or not o(y, x + 1)): b[y, x, :3] = (a[y, x, :3] * (1 - k) + np.array(col) * k).astype(np.uint8)
    return b
