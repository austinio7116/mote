"""The last pass, put on by hand: small pictures drawn pixel by pixel and set on the posed figures, frame by frame.  A letter is a material, the digit after it a tone."""
import numpy as np
def put(o, c, x, y, rows, over=None):
    """each row is a string of two-letter pixels, '. ' is clear"""
    K = dict(c='COAT', i='IRON', p='PLATE', b='BRS', s='SKN', w='WOOD', t='STL', e='EMBER', y='EYE', k='BLK', l='BELT', d='BLOOD', g='GOLD', n='BONE', r='RAG', h='HOOD')
    for j, r in enumerate(rows):
        r = r.replace(' ', '')
        i = n = 0
        while i < len(r):
            if r[i] == '.': n += 1; i += 1; continue
            X, Y = x + n, y + j; q = c.at[K[r[i]]] + int(r[i + 1]); n += 1; i += 2
            if 0 <= X < o.shape[1] and 0 <= Y < o.shape[0] and (over is None or o[Y, X]): o[Y, X] = q
DOOR = ['. . . . . . p4p5p5p4p3. . . . . . ', '. . . . p3b3p4p4p3p3p3b2p2. . . . ', '. . . p4p4p2k0k1k1k1k0p2p2p1. . . ', '. . b4p4k0e0e0k1e0e0k1e0k0p2b2. . ', '. . p4p3e0e1k1e1e1k1e1e1k1p1p1. . ', '. p4p3e0e1k1e1e2k1e2e1k1e1e0p1p1. ', '. p4p2e1e2k1e2e2k1e2e2k1e2e1p1p1. ', '. p4p2k1k2k2k2k3k2k3k2k2k2k1p1p1. ', '. p3p2e2e3k1e3e3k1e3e3k1e3e2p1p1. ', '. p3p2e2e3k1e4e4k1e4e3k1e3e2p1p1. ', '. . p3p2e3k1e4e4k1e4e4k1e3p1p1. . ', '. . b2p2k0e3e3k1e4e3k1e3k0p1b1. . ', '. . . p2p2p1e2k1e3k1e2p1p1p0. . . ', '. . . . p1b2p2p2p1p1p1b1p0. . . . ', '. . . . . . p1p1p1p1p0. . . . . . ']
EYES = {0: ['s0s0s0s0s0s0s0s0s0', 's0k0k0s1s1k0k0s0s0', 's1k0t4s0s2t4k0s0s0', 's2s1s0s2s3s0s1s1s0', 's2s3s1s1s2s0s2s1s0', '. s2s0k0k0s0s1s0. ', '. . s2s3s2s1s0. . '], 5: ['s0s0s0s0s0s0s0s0s0', 's0k0k0s1s1s0s0s0s0', 's1k0t5s0s2k0k0s1s0', 's2s1s0s2s3s1s1s1s0', 's2s2s1s1s2s0s2s1s0', '. s1s0k0k0s0s1s0. ', '. . s2s2s1s1s0. . ']}
MUZ = ['. . t3t3. . ', '. t3t5t4t1. ', 't3t5k0k0t2. ', 't2t4k0k0t1. ', '. t1t2t1w1. ', 'w2w3w2w1w0. ', '. w1p5w0. . ', '. . p5p2. . ', '. . p4p2. . ', '. . p4p1. . ', '. . p3. . . ']
WOUND = {7: ['. d1. . d2. . ', '. . d2d2. . d1', 'd1d2d1d2d2d1. ', '. d2d2d0d2. . ', '. . d1d2d1. d0', '. . . d1. . . '], 8: ['. . d1. . . ', '. d1d2d2. . ', 'd1d2d0d2d1. ', '. d1d2d1d1. ', '. . d1. d1. ', '. . d1. . . ', '. . d0. . . '], 9: ['. d1d1. . ', 'd1d2d2d1. ', '. d1d0d1. ', '. . d1. . ', '. . d1. . ']}
HOUND = ['. . n1n3n2. n1n2. . . ', '. . . n2. . . n1. . . ', '. l1l0l2l3l2l2l1l0l0. ', 's0k0k0s1s2s1k0k0k0s0. ', 's1k0e4k0s2s1k0e3k0s0. ', 's2k0k0s2s3s1s0k0s0s0. ', '. l2l1i2i4i3i2i2l1l0. ', '. . i3i5k0i4k0i3k0i1. ', '. . i2i4k0i3k0i2k0i0. ', '. . i1i3k0i2k0i2k0i0. ', '. . . i1i2i1i1i1i0. . ']
LENS = ['. . g3g3g3. . ', '. g3g4g4g4g2. ', 'g2g3k0k0g3g3g1', 'g2g3k0k0k0g3g2', 'g2g3k0k0k0g3g1', '. g2g3g3g3g2. ', '. . g1g2g1. . ']
MUZM = ['. . t2t3t2. . . ', '. t3t4t4t3t1. . ', '. t4k0k0t3t1. . ', '. t3k0k0t2t0. . ', '. . t2t1t1. . . ', '. p2p3p3p2p1. . ', 'p2p3b2b3p2p1p0. ', 'p2p3b3b2p2p1p0. ', 'p1p2p2p2p1p1p0. ', '. p1p1p1p1p0. . ']
def finish(k, f, o, j, c):
    at = lambda n, dx=0, dy=0: (int(round(j[n][0])) + dx, int(round(j[n][1])) + dy)
    if k == 0:
        if f <= 6: x, y = at('head', -5, -7); put(o, c, x, y, EYES[5 if f in (5, 6) else 0])
        if f in (5, 6): x, y = at('mz', -3, -3); put(o, c, x, y, MUZ)
        if f == 7: put(o, c, *at('head', -2, -9), ['s1s2s2s1s0. ', 'k0k0s3k0k0s0', 's1s2s3s2s1s0', 's1s0s1s0s1s0', 's0k0k0k0s1. ', '. s1d1s2s0. '], 1)
        if f in WOUND: x, y = at('chest', -4, -3); put(o, c, x, y, WOUND[f], 1)
        if f == 11: put(o, c, *at('chest', -3, -1), ['. d1d2d1. ', 'd1d2d0d2d1', '. d1d1d1. '], 1)
    if k == 1 and f <= 8: x, y = at('door', -8, -7); put(o, c, x, y, DOOR, 1 if f == 7 else None)
    if k == 2 and f in (0, 1, 2, 3, 4, 5, 6, 12, 13): x, y = at('head', -5, -8); put(o, c, x, y, HOUND)
    if k == 3 and f in (5, 6): x, y = at('mz', -3, -3); put(o, c, x, y, MUZM)
    if k == 4 and f <= 7: x, y = at('head', 3 if f == 7 else -3, -9); put(o, c, x, y, LENS)
    return o
# the same for the middle distance, where the figure is about 56 or 40 rows high
S56 = {0: ('head', -3, -3, ['s0s0s0s0s0s0', 'k0k0s3k0k0s0', 's2s4s3s3s1s0', '. s2k0k0s0. ']), 1: ('door', -4, -4, ['. p4p5p4p3p2. . ', 'p4e2e1e2e1p2p1', 'p5e3e2e3e2e2p1', 'p4k0k0k0k0k0b3', 'p3e4e5e5e4e3b2', 'p2p1e4e5e3p0p0', '. p1p1p0p0p0. ']), 2: ('head', -3, -2, ['k0k0s3k0k0s0', 'e4k0s4e4k0s0', 'i4k0i5k0i3i1', 'i2k0i3k0i1. ']), 4: ('head', -2, -5, ['. g3g4g2. ', 'g3k0k0g4g2', 'g4k0k0g3g1', '. g3g3g2. '])}
S40 = {0: ('head', -2, -2, ['k0s3k0s0', 's3s4s2s0', '. k0s1. ']), 1: ('door', -3, -3, ['. p4p3p2. ', 'p4e3e2e2p1', 'p3k0k0k0p1', 'p2e4e5e4p0', '. p1p0p0. ']), 2: ('head', -2, -1, ['e4k0e4k0', 'i4k0i4i1']), 4: ('head', -1, -3, ['g3g4g2', 'g4k0g3', 'g2g3g1'])}
def small(k, f, n, o, j, c):
    T = S56 if n == 56 else S40 if n == 40 else {}
    if k in T and (f <= (6 if k == 0 else 6 if k in (2, 4) else 8) or f > 11):
        w, dx, dy, r = T[k]; put(o, c, int(round(j[w][0] * n / 112)) + dx, int(round(j[w][1] * n / 112)) + dy, r)
    if k == 4 and n >= 40 and f <= 8: put(o, c, int(round(j['door'][0] * n / 112)) - (3 if n == 56 else 2), int(round(j['door'][1] * n / 112)) - (3 if n == 56 else 2), ['. p3p4p3p3p2. ', 'p3k0k0k0k0k0p2', 'p4k0p4p3p1k0p1', 'p3k0p3k0p1k0p1', 'p3k0p1p1p1k0p1', 'p2k0k0k0k0k0p0', '. p1p1p1p1p0. '] if n == 56 else ['. p4p3p2. ', 'p4k0k0k0p1', 'p3k0t3k0p1', 'p2k0k0k0p0', '. p1p1p0. '])
    return o
