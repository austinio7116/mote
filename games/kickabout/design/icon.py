"""The icon, drawn as pixel art: solid shapes with light worked out, each material given its few chosen colours, a quiet background.   icon.py NAME OUT.png"""
import numpy as np, math, sys
from PIL import Image
N, S = 60, 8; M = N * S; Y, X = np.mgrid[0:M, 0:M]; X = (X + .5) / S; Y = (Y + .5) / S; H = lambda h: tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
R = dict(white='5a5f94 8f98c4 c3cbe6 eef2fb ffffff', black='0e0e24 16172f 20223f 2e3156 4c5280', seam='4a4f82 7079a8 98a1c8 b9c2de d0d8ec', red='5a0f38 8f1539 c8233c ee4444 ff8462', shorts='6a6f9e 9aa3cb ccd4ec f3f6ff ffffff', skin='6b2f35 9c5140 cc7f55 eeaa77 ffd3a0', hair='1d1020 34192a 542a30 7c4334 a8623c', boot='8a4a10 c47a12 f2b01c ffdc3c fff6a0', sole='1a1a30 2a2a48 3c3e62 5a5e88 8a90b8', gold='6e2c1a a8501a dc8a1e ffc832 fff2a0', base='15132e 221f48 332f66 4d488c 7a74c0'); R = {k: [H(c) for c in v.split()] for k, v in R.items()}; NM = list(R)
class Pic:
    def __init__(s): s.z = np.full((M, M), -1e9); s.id = np.full((M, M), -1); s.l = np.zeros((M, M)); s.L = np.array([-.52, -.62, .59])
    def put(s, m, z, part, lum): m = m & (z > s.z); s.z[m] = z[m]; s.id[m] = (part if isinstance(part, np.ndarray) else np.full((M, M), NM.index(part)))[m]; s.l[m] = np.broadcast_to(lum, (M, M))[m]
    def light(s, nx, ny, nz): return np.clip((nx * s.L[0] + ny * s.L[1] + nz * s.L[2]) * .62 + .36, 0, 1)
    def ball(s, cx, cy, r, part, cz=0, sx=1, sy=1, a=0):
        dx, dy = X - cx, Y - cy; u, v = (dx * math.cos(a) + dy * math.sin(a)) / (r * sx), (-dx * math.sin(a) + dy * math.cos(a)) / (r * sy); q = 1 - u * u - v * v; z = np.sqrt(np.clip(q, 0, 1)); nx, ny = u * math.cos(a) - v * math.sin(a), u * math.sin(a) + v * math.cos(a); s.put(q > 0, cz + z * r, part, s.light(nx, ny, z))
    def limb(s, a, b, ra, rb, part, k=40):
        for i in range(k + 1): t = i / k; s.ball(a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, ra + (rb - ra) * t, part, (a[2] if len(a) > 2 else 0) + ((b[2] if len(b) > 2 else 0) - (a[2] if len(a) > 2 else 0)) * t)
    def football(s, cx, cy, r, rx, ry, rz, cz=0):
        g = (1 + 5 ** .5) / 2; P = np.array([(0, a, b * g) for a in (1, -1) for b in (1, -1)] + [(a, b * g, 0) for a in (1, -1) for b in (1, -1)] + [(b * g, 0, a) for a in (1, -1) for b in (1, -1)]) / math.hypot(1, g); F = [(p, 2.327, 1) for p in P]
        for i in range(12):
            for j in range(i):
                for k in range(j):
                    if min(P[i] @ P[j], P[i] @ P[k], P[j] @ P[k]) > .4: c = P[i] + P[j] + P[k]; F.append((c / np.linalg.norm(c), 2.267, 0))
        c, n = math.cos, math.sin; Q = np.array([[c(rz), -n(rz), 0], [n(rz), c(rz), 0], [0, 0, 1]]) @ np.array([[c(ry), 0, n(ry)], [0, 1, 0], [-n(ry), 0, c(ry)]]) @ np.array([[1, 0, 0], [0, c(rx), -n(rx)], [0, n(rx), c(rx)]]); u, v = (X - cx) / r, (Y - cy) / r; q = 1 - u * u - v * v; z = np.sqrt(np.clip(q, 0, 1)); D = np.stack([u, v, z], -1); A = np.stack([D @ (Q @ p) / k for p, k, _ in F], -1); o = np.sort(A, -1); w = np.array([f[2] for f in F])[A.argmax(-1)]; gap = o[..., -1] - o[..., -2]; id_ = np.where(w == 1, NM.index('black'), np.where(gap * r < .24, NM.index('seam'), NM.index('white'))); s.put(q > 0, cz + z * r, id_, s.light(u, v, z))
    def cup(s, cx, y0, prof, part='gold'):      # turned on a lathe: (height down from y0, radius)
        ys = np.array([p[0] for p in prof], float) + y0; rs = np.array([p[1] for p in prof], float); yy = Y[:, 0]; r = np.interp(yy, ys, rs, left=0, right=0); r = np.convolve(np.pad(r, 6, 'edge'), np.ones(13) / 13, 'valid'); r[(yy < ys[0]) | (yy > ys[-1])] = 0; sl = np.gradient(r, 1 / S); r2 = np.maximum(r[:, None], 1e-6); u = (X - cx) / r2; m = np.abs(u) < 1
        t = np.clip(u, -1, 1); k = np.full((M, M), .52); k += .42 * np.exp(-((t + .42) / .17) ** 2) - .25 * np.exp(-((t - .14) / .20) ** 2) + .16 * np.exp(-((t - .60) / .13) ** 2) - .42 * np.clip((np.abs(t) - .80) / .2, 0, 1); k = np.maximum(k, .20 + .1 * (np.abs(t) < .8)); k -= np.clip(sl[:, None], -.8, .8) * -.22; s.put(m, np.sqrt(np.clip(1 - t * t, 0, 1)) * r2, part, np.clip(k, 0, 1))
    def onto(s, bg, rim=None):
        o = bg.copy(); 
        for y in range(N):
            for x in range(N):
                b = s.id[y * S:y * S + S, x * S:x * S + S]; m = b >= 0
                if m.mean() < .5: continue
                k = np.bincount(b[m], minlength=len(NM)).argmax(); l = s.l[y * S:y * S + S, x * S:x * S + S][b == k].mean(); o[y, x] = R[NM[k]][min(4, int(l * 5))]
        return o
    def mask(s): return np.array([[(s.id[y * S:y * S + S, x * S:x * S + S] >= 0).mean() >= .5 for x in range(N)] for y in range(N)])
B4 = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16
def bands(cols, f):      # smooth steps between a few colours, with a tidy checker where they meet
    c = [H(h) for h in cols]; o = np.zeros((N, N, 3), 'u1')
    for y in range(N):
        for x in range(N): v = max(0, min(len(c) - 1.001, f(x, y) * (len(c) - 1))); v = math.floor(v * 3) / 3; i = int(v); d = v - i; o[y, x] = [c[i][q] + (c[i + 1][q] - c[i][q]) * d for q in range(3)]
    return o
def grass(o, y0, vx=30, cols=('1c6a4a', '2a8a50', '3cab58')):
    for y in range(y0, N):
        for x in range(N): d = (y - y0 + 2); u = (x - vx) / d * 9; k = int(math.floor(u / 9)) & 1; o[y, x] = H(cols[1 + k] if y > y0 + 1 else cols[0])
def lamp(o, cx, cy, w=4, h=2, c=('ffffff', 'ffe9a8')):
    for j in range(h):
        for i in range(w): x, y = cx + i * 2, cy + j * 2; o[y, x] = H(c[0])
    
def shadow(o, cx, cy, rx, ry, c='12503f'):
    for y in range(N):
        for x in range(N):
            if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 < 1: o[y, x] = H(c)
def outline(o, m, c):      # a thin edge of light behind the shape, so it stands off the background
    c = H(c); g = np.zeros_like(m); g[1:] |= m[:-1]; g[:-1] |= m[1:]; g[:, 1:] |= m[:, :-1]; g[:, :-1] |= m[:, 1:]; o[g & ~m] = c
def net(o, cx, cy, pull, step, c, c2):      # a net pulled back round one point
    big = np.zeros((M, M)); u, v = X - cx, Y - cy; d = np.hypot(u, v); k = 1 + pull * np.exp(-(d / 17) ** 2); a, b = (u + v) * .7071 / k, (u - v) * .7071 / k; big = (np.abs((a / step + .5) % 1 - .5) * step * k < .62) | (np.abs((b / step + .5) % 1 - .5) * step * k < .62); q = big.reshape(N, S, N, S).mean((1, 3)); o[q > .5] = H(c); o[(q > .5) & (d.reshape(N, S, N, S).mean((1, 3)) < 25)] = H(c2)
def make(name):
    p = Pic()
    if name == 'net':      # the ball has hit the net
        o = bands(['f6b04a', 'e8604c', 'a83264', '5c2470', '2c1a58', '181240'], lambda x, y: math.hypot(x - 30, y - 31) / 46); net(o, 30, 30, .9, 7.2, 'b8a4dc', 'fff4e0'); p.football(30, 30, 18.5, .5, .32, .2); outline(o, p.mask(), '2a1448'); return p.onto(o)
    if name == 'cup':
        o = bands(['ffd86a', 'f79a4a', 'dc4f5c', '96306e', '52246e', '281a56'], lambda x, y: math.hypot(x - 30, (y - 24) * 1.0) / 44)
        for y in range(N):
            for x in range(N):
                a = math.atan2(y - 24, x - 30); 
                if int((a + math.pi) / math.pi * 9) & 1 and math.hypot(x - 30, y - 24) > 12: o[y, x] = [min(255, int(v * 1.0 + 20)) for v in o[y, x]]
        p.cup(30, 5, [(0, 16), (2, 16.6), (3, 15.4), (10, 14.8), (18, 12.5), (24, 8), (28, 3.6), (31, 2.6), (33, 4), (35, 2.6), (38, 3), (41, 6.5), (43, 9)]); p.cup(30, 48, [(0, 11), (7, 11)], 'base')
        for s in (-1, 1): Q = [(30 + s * (14.5 + 9 * math.sin(t / 16 * math.pi)), 10 + 15 * t / 16 - (2 if t < 1 else 0), -8) for t in range(17)]; [p.limb(Q[i], Q[i + 1], 1.7, 1.7, 'gold', 6) for i in range(16)]
        outline(o, p.mask(), '4a1a3c'); o = p.onto(o)
        for x, y, c in ((5, 9, 'fff2a0'), (10, 37, '5ad0f0'), (52, 34, 'ffe060'), (55, 8, 'ff7a8a'), (8, 24, 'ffffff'), (50, 47, '5ad0f0'), (13, 50, 'ff7a8a'), (54, 21, 'ffffff'), (4, 45, 'ffe060'), (45, 54, 'ffe060'), (17, 3, '5ad0f0'), (45, 2, 'ffffff')): o[y, x] = o[y, x + 1] = H(c); o[y + 1, x + (x & 1)] = H(c)
        for d in range(-4, 5): o[13 + d, 23] = H('ffffff') if abs(d) < 4 else H('fff2a0'); o[13, 23 + d] = H('ffffff') if abs(d) < 4 else H('fff2a0')
        return o
    if name in ('volley', 'strike'):
        o = bands(['18144a', '2c2070', '5a2c86', 'a03c80', 'e8605c', 'ffa04c'], lambda x, y: y / 43)
        for x in range(N):      # the stand, dark, a few lit faces
            for y in range(37, 44):
                o[y, x] = H('2a1a4e') if (x * 7 + y * 13) % 5 else H('5a3474')
        grass(o, 44)
        if name == 'strike':      # a striker, the ball coming at you
            shadow(o, 36, 55, 13, 2.6); shadow(o, 17, 56, 9, 3)
            f = lambda a, b, ra, rb, k: p.limb(a, b, ra, rb, k)
            f((39, 31, 0), (41, 41, 2), 4.3, 3.3, 'shorts'); f((41, 40, 2), (42, 45, 1), 2.6, 2.3, 'skin'); f((42, 45.5, 0), (44, 54, -2), 2.7, 1.9, 'red'); f((44, 55.5, -1), (39.5, 56.5, 3), 1.8, 1.6, 'boot')
            f((34, 31, 2), (26, 35, 9), 4.5, 3.5, 'shorts'); f((26, 35, 10), (22.5, 37.5, 12), 2.7, 2.5, 'skin'); f((22.5, 38, 13), (18, 45, 15), 2.7, 2.0, 'red'); f((17, 46, 16), (12, 43, 18), 2.0, 1.7, 'boot')
            for d in (-4.6, -1.6, 1.6, 4.6): f((36.4 + d * .62, 29, 3), (37.5 + d, 15.5 + abs(d) * .25, 3), 3.4, 3.7, 'red')
            f((31, 16, 3), (23.5, 19, 6), 2.9, 2.4, 'red'); f((23.5, 19, 6), (17.5, 13.5, 9), 1.9, 1.6, 'skin'); f((44, 16, 0), (51, 21, -3), 2.9, 2.4, 'red'); f((51, 21, -3), (55.5, 15.5, -4), 1.9, 1.6, 'skin'); f((37.3, 13, 3), (36.8, 10.5, 4), 2.1, 2.1, 'skin'); p.ball(36.2, 6.9, 4.3, 'skin', 6, .90, 1.10); p.ball(36.9, 4.6, 4.7, 'hair', 5, 1, .82); outline(o, p.mask(), '241044'); o = p.onto(o)
            for x, y, c in ((34, 7, '2a1430'), (37, 7, '2a1430'), (35, 9, '9c5140'), (36, 9, '9c5140'), (37, 13, 'ffffff'), (38, 13, 'ffffff'), (36, 13, 'ffffff')): o[y, x] = H(c)
            q = Pic(); q.football(12.5, 47, 10.8, .45, .3, .3); outline(o, q.mask(), '241044'); return q.onto(o)
        f = lambda a, b, ra, rb, k: p.limb(a, b, ra, rb, k)      # overhead kick
        f((36, 34, 0), (27, 33, -3), 4.2, 3.4, 'shorts'); f((27, 33, -3), (23, 35, -4), 2.6, 2.4, 'skin'); f((23, 35, -4), (15, 40, -5), 2.6, 2.0, 'red'); f((14, 41, -5), (11, 37, -4), 1.9, 1.6, 'boot')
        f((35, 32, 5), (29, 24, 8), 4.4, 3.5, 'shorts'); f((29, 24, 8), (27.5, 21, 8), 2.7, 2.5, 'skin'); f((27.5, 21, 8), (25, 12.5, 8), 2.7, 2.0, 'red'); f((25, 11.5, 9), (20.5, 8.5, 9), 1.9, 1.7, 'boot')
        for d in (-3.2, 0, 3.2): f((38, 34 + d, 1), (47, 36 + d * 1.15, 1), 3.9, 4.2, 'red')
        f((47, 40, 4), (43, 47, 6), 3, 2.5, 'red'); f((43, 47, 6), (46, 53, 6), 2, 1.7, 'skin'); f((48, 33, -4), (54, 40, -5), 2.8, 2.4, 'red'); f((54, 40, -5), (57, 46, -5), 1.9, 1.6, 'skin'); f((48, 34.5, 2), (51, 32, 2), 2.3, 2.3, 'skin'); p.ball(53, 29.6, 4.4, 'skin', 4); p.ball(54.6, 31.2, 4.6, 'hair', 5.4); shadow(o, 36, 56, 17, 2.2); outline(o, p.mask(), '241044'); o = p.onto(o); q = Pic(); q.football(12, 14, 10, .5, .3, .2); outline(o, q.mask(), '241044'); return q.onto(o)
if __name__ == '__main__': Image.fromarray(make(sys.argv[1])).save(sys.argv[2])
