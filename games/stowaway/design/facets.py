#!/usr/bin/env python3
"""Reads the shapes that can throw light back out of the ground's pictures (assets/ter0-4.png: ice facets, panels, bevels, rivets, crystals) and writes src/facets.h.
   Run it after any change to those pictures. MAP: which shape each texel of the 48 x 48 pattern belongs to, 0 for none. SHAPE: its middle, and how strongly it shines, 0 to 31. SPARK: points that flare."""
import os, math
import numpy as np
from collections import deque
from PIL import Image
G = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); out = ['/* made by design/facets.py from assets/ter0-4.png */', 'typedef struct { uint8_t x, y, k; } Facet;']; N = 48
bump = [max(0, round(16 * (.5 + .5 * math.cos(math.pi * (i - 64) / 13)))) if abs(i - 64) < 13 else 0 for i in range(128)]; out.append('static const uint8_t BUMP[128] = { %s };' % ','.join(map(str, bump)))
for t in range(5):
    a = np.asarray(Image.open(f'{G}/assets/ter{t}.png').convert('RGB')).astype(int)[:N, :N]; L = a[..., 0] * .3 + a[..., 1] * .59 + a[..., 2] * .11; lab = -np.ones((N, N), int); R = []
    for y in range(N):
        for x in range(N):
            if lab[y, x] >= 0: continue
            n = len(R); q = deque([(y, x, y, x)]); lab[y, x] = n; P = []
            while q:
                v, u, V, U = q.popleft(); P.append((v, u, V, U))      # V, U: not folded back at the edge of the pattern
                for dv, du in ((0, 1), (1, 0), (0, -1), (-1, 0)):
                    Y, X = (v + dv) % N, (u + du) % N
                    if lab[Y, X] < 0 and abs(L[Y, X] - L[v, u]) <= 7 and abs(a[Y, X] - a[v, u]).sum() < 40: lab[Y, X] = n; q.append((Y, X, V + dv, U + du))
            R.append(P)
    rec = [(0, 0, 0)]; mp = np.zeros((N, N), int); mean = L.mean()
    order = sorted(range(len(R)), key=lambda n: -len(R[n]))
    for n in order:
        P = R[n]; s = len(P); l = np.mean([L[p[0], p[1]] for p in P]); V = [p[2] for p in P]; U = [p[3] for p in P]; w, h = max(U) - min(U) + 1, max(V) - min(V) + 1
        near = [L[(p[0] + d) % N, (p[1] + e) % N] for p in P for d, e in ((0, 1), (1, 0), (0, -1), (-1, 0)) if lab[(p[0] + d) % N, (p[1] + e) % N] != n]; up = l - (np.mean(near) if near else l); thin = s / (w * h) < .42 or min(w, h) <= 2
        c = np.mean([a[p[0], p[1]] for p in P], axis=0); k = 0
        if t == 0: k = 0 if l < mean * .55 or s < 4 else 17 if not thin else 15
        elif t == 4: k = 20 if c[1] > c[0] * 1.25 else 5 if s >= 12 and l > mean else 0
        elif t == 2 and c[2] > c[1] * 1.35 and l > mean: k = 22
        elif up > 5 and thin and s >= 3: k = 17
        elif s >= 24 and l > mean * .55 and w < 40 and h < 40: k = 9
        if not k or len(rec) > 254: continue
        for p in P: mp[p[0], p[1]] = len(rec)
        rec.append((int(np.mean(U)) % N, int(np.mean(V)) % N, k))
    pts = []
    for y in range(N):
        for x in range(N):
            ring = [L[(y + d) % N, (x + e) % N] for d in (-1, 0, 1) for e in (-1, 0, 1) if d or e]; up = L[y, x] - np.mean(ring)
            if L[y, x] >= max(ring) and up > (9 if t == 0 else 8) and (t != 4 or a[y, x, 1] > a[y, x, 0] * 1.2): pts.append((up, x, y))
    cells = [[] for _ in range(16)]
    for up, x, y in sorted(pts, reverse=True):
        c = cells[y // 12 * 4 + x // 12]
        if len(c) < (4 if t == 0 else 3) and all(abs(x - p[0]) + abs(y - p[1]) > 4 for p in c): c.append((x, y))
    at = [0]; flat = []
    for c in cells: flat += [p[1] % 12 * 16 + p[0] % 12 for p in c]; at.append(len(flat))
    out.append(f'static const uint8_t FMAP{t}[2304] = {{ {",".join(map(str, mp.flatten()))} }};'); out.append(f'static const Facet FSHAPE{t}[{len(rec)}] = {{ {",".join("{%d,%d,%d}" % r for r in rec)} }};')
    out.append(f'static const uint8_t FSPARK{t}[{len(flat) or 1}] = {{ {",".join(map(str, flat or [0]))} }}, FAT{t}[17] = {{ {",".join(map(str, at))} }};'); print(t, 'shapes', len(rec) - 1, 'sparks', len(flat), 'texels', int((mp > 0).sum()))
out.append('static const struct { const uint8_t *map; const Facet *shape; const uint8_t *spark, *at; } FACET[5] = { ' + ', '.join(f'{{ FMAP{t}, FSHAPE{t}, FSPARK{t}, FAT{t} }}' for t in range(5)) + ' };')
open(f'{G}/src/facets.h', 'w').write('\n'.join(out) + '\n')
