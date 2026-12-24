"""The ground of the three hidden places in space. It borrows the cutting of ground.py and brings stuff of its kind."""
import sys, numpy as np, ground as g
from PIL import Image
from paint import few
C, KEEP, lay, R = g.C, g.KEEP, g.lay, g.R
wrap = lambda d: (d + 24) % 48 - 24
def cells(seed, n, sq=1.15, xs=1.):
    r = R(seed); y, x = np.mgrid[0:48, 0:48].astype(float); P = [(r.uniform(0, 48), r.uniform(0, 48)) for _ in range(n)]; D = np.stack([np.hypot(wrap(x - a) * xs, wrap(y - b) * sq) for a, b in P]); o = np.sort(D, 0); near = np.argmin(D, 0); A = np.array(P); return x, y, near, o[1] - o[0], wrap(x - A[near, 0]), wrap(y - A[near, 1]), r
def ice(seed):                                                            # big clean facets, each split by one bright crease, with air caught in some
    x, y, near, e, dx, dy, r = cells(seed, 13, 1.3); ramp = [C(c) for c in ('12305c', '205488', '3480b4', '58acd4', '94d8ec', 'dcf8ff')]; th = r.uniform(0, 6.28, 13); f = dx * np.cos(th[near]) + dy * np.sin(th[near]); v = 2 + (near % 3 == 0) * 1 - (near % 4 == 1) * 1 + (f > 0) * 1 - (dy > 5) * 1; v[(abs(f) < .55) & (e > 2)] += 1; v = v.clip(1, 4); v[(e < 1.5) & (dx + dy < 0)] = 5; v[(e < 1.5) & (dx + dy >= 0)] = 0; a = np.array(ramp)[v]
    for k in (2, 7, 10):
        yy, xx = np.where((near == k) & (e > 3)); 
        for i in r.permutation(len(yy))[:4]: lay(a, xx[i], yy[i], 'dcf8ff'); lay(a, xx[i], yy[i] + 1, '205488')
    return a
def scutes(seed):                                                         # plates of a shell that was grown, not built: each overlaps the next; some still carry a sign
    a = np.zeros((48, 48, 3)); ramp = [C(c) for c in ('14201e', '2c3c38', '46584e', '667864', '90a080', 'c4c8a0')]; S = {1: ('.#.', '#.#', '.#.', '.#.', '.#.'), 4: ('###', '.#.', '.#.', '#.#', '.#.'), 6: ('#.#', '#.#', '.#.', '###', '.#.')}
    for j in range(3, -2, -1):
        for i in range(2):
            x0, y0 = i * 24 + (12 if j % 2 else 0), j * 12; k = (j % 4) * 2 + i
            for q in range(19):
                for p in range(24):
                    u = (p - 11.5) / 12; low = 18 - 6.5 * u * u
                    if q > low: continue
                    v = 3 - (abs(u) > .55) - (q > low - 5) + (u < -.1) * (abs(u) < .75) * (q < low - 6); v = 0 if q > low - 1 else 5 if q > low - 2.2 and u < .25 else 4 if q > low - 2.2 else v
                    if p in (6, 17) and q < low - 4: v = max(0, v - 2)
                    if p in (7, 18) and q < low - 4: v = min(4, v + 1)
                    a[(y0 + q) % 48, (x0 + p) % 48] = ramp[int(np.clip(v, 0, 5))]
            if k in S: [lay(a, x0 + 10 + p, y0 + 9 + q, 'ffd070' if q < 3 else 'd89038') for q, s in enumerate(S[k]) for p, c in enumerate(s) if c == '#']
    return a
def wreck(seed):                                                          # hull that has been pulled until it tore: cold plates, and the light of the ring in the tears
    a = g.metal(seed); l = a.mean(-1, keepdims=True); a = (l + (a - l) * .35) * np.array([.86, .80, .98]); x, y, near, e, dx, dy, r = cells(seed + 4, 7, .9); w = e + 1.1 * np.sin(x * 2 * np.pi / 16) * np.sin(y * 2 * np.pi / 12)
    n2 = np.argsort(np.stack([np.hypot(wrap(x - a) , wrap(y - b) * .9) for a, b in PTS(seed + 4, 7)]), 0)[1]; open_ = np.isin(np.minimum(near, n2) * 7 + np.maximum(near, n2), TEARS(near, n2, w)); k = np.isin(near, (0, 2, 5)); a[k] *= .84; w = np.where(open_, w, 9); a[(w < 2.6) & (dy < 0)] *= 1.35; a[(w < 2.2)] *= .5; a[(w < 1.2)] = C('2c1848'); a[(w < .6)] = C('9468e0'); a[(w < .22)] = C('e0c8ff'); return a
def PTS(seed, n): r = R(seed); return [(r.uniform(0, 48), r.uniform(0, 48)) for _ in range(n)]
def TEARS(a, b, w): k, c = np.unique((np.minimum(a, b) * 7 + np.maximum(a, b))[w < .8], return_counts=True); return k[np.argsort(-c)][[0, 2, 5]]
def strip(n): a = np.tile(KEEP, (8, 24, 1)); return a
def draw(rows, pal, up): 
    a = strip(8); rows = rows.strip('\n').split('\n'); y0 = 8 - len(rows) if up else 0
    for q, s in enumerate(rows):
        for p, c in enumerate(s):
            if c != '.': a[y0 + q, p] = C(pal[c])
    return a
ICE = dict(a='3480b4', b='94d8ec', c='ffffff', d='205488', e='58acd4'); GOLD = dict(a='2c3c38', b='667864', c='c4c8a0', d='ffd070', e='d89038', f='fff4c0'); RUST = dict(a='343248', b='6c6884', c='a8a4bc', d='9468e0', e='c8a8ff', f='f4e8ff')
SET = [
 ('ter0', ice(5) * np.array([.72, .80, .88]), (.40, '081428', .5), 1, dict(t=['ffffff', 'd4f4ff', '8cc8e4', '58a0cc'], b=['0c2448', '205488'], l=['a8e4f8', '58acd4'], r=['16386c', '2c6ca0'], s=1),
  draw("""
.....c...........c......
.....b...........b...c..
..c.cb.........c.bc..b..
..b.bee.......cb.eb.ceb.
.cbceaeb..c..cbeceebceaa""", ICE, 1), draw("""
bebaeb.beabbeb.bbaebaebb
.b.a.b..b.a.b...bae.b.e.
.b.a....b.a.....bae.b...
.e......b.......bae.....
........e........b......
.................b......
.................c......""", ICE, 0)),
 ('ter1', scutes(3), (.34, '0a1412', .5), 3, dict(t=['f0ecc8', 'b8bc94', '66785f'], b=['101c1a', '2c3c38'], l=['a8b490', '5c705e'], r=['18262a', '304440'], s=3),
  draw("""
......f...........d.....
......d..........ede....
...c..e...........e..c..
..cbc.b....c......b.cb..
..bab.ba..cbb....bab.bb.""", GOLD, 1), draw("""
.b..a...b.a....b...a.b..
.b..a...b......b...a.b..
.a..b...a......a...b....
....b..........a...b....
....a..........d........
....d...................
....e...................""", GOLD, 0)),
 ('ter2', wreck(7), (.36, '0c0a1c', .5), 3, dict(t=['ffe0a8', 'e08c50', '6c4c5c'], b=['100e20', '2c2a44'], l=['b8b4d0', '6c6888'], r=['1c1a30', '3c3854'], s=3),
  draw("""
................c.......
...c...........bc.......
...b....c......b........
..ba.....b..e..b.....c..
..b.bb...ba.db.ba..bbb..""", RUST, 1), draw("""
..a....b...a........b...
..a....b...a........b...
..a....a...a........a...
...a...b....b.......a...
...a...d....b......a....
...b...e....a......d....
...d........a......f....
............b...........""", RUST, 0))]
EDGE0 = [dict(e) for e in g.EDGE]
for n, tex, (k, c, q), w, E, ov, hg in SET:
    g.EDGE = [dict(e) for e in EDGE0]; g.EDGE[w] = E; d = (tex * k) * (1 - q) + (C(c) + tex * k * .5) * q; a = np.tile(KEEP, (72, 96, 1)); a[:48, :48] = tex; a[:48, 48:] = d; T, L, Q, F = g.top(w, 1), g.side(w, 'l', 2), g.side(w, 'r', 3), g.foot(w, 4)
    if n == 'ter1': T[1] = np.where((T[1] == C('40e0c8')).all(-1, keepdims=True), C('ffd070'), T[1])
    if n == 'ter2': T[1] = np.where((T[1] == C('40e0c8')).all(-1, keepdims=True), C('fff4d0'), T[1])
    a[48:54, 0:24] = T; a[48:54, 24:48] = F; a[48:72, 48:54] = L; a[48:72, 54:60] = Q; a[48:54, 60:84] = g.corners(w, T, L, Q, F); a[54:60, 60:84] = g.inner(w); a[54:62, 0:24] = ov; a[54:62, 24:48] = hg
    o = a.clip(0, 255).astype(np.uint8); s = ~((o == [255, 0, 255]).all(-1) | (o == [0, 255, 0]).all(-1)); q8 = o.copy(); q8[s] = (q8[s] // np.array([8, 4, 8]) * np.array([8, 4, 8])).astype(np.uint8); q8 = few(q8, s, 240); Image.fromarray(np.dstack([q8, np.where((o == [255, 0, 255]).all(-1), 0, 255).astype(np.uint8)]), 'RGBA').save(f'{g.HERE}/{n}.png')
