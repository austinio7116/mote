#!/usr/bin/env python3
"""Leviathan: paints everything on a giant's back into assets/*.png (then `mote bake`). python3 assets/gen_board.py"""
from paint import *
BW, BH, CX, CY = 144, 120, 72, 60                     # a back; the middle of the board is its middle. Board squares are 14 x 14, 8 by 6
fbm = lambda s, k=1: noise(BW, BH, s, ((int(24 * k), 1), (int(12 * k), .6), (int(5 * k), .5)))
def back(i, a_, b_, pw, dy, ramp, patch, patchat, rim, flecks, feat, edge=.1, seed=0):
    X, Y = grid(BW, BH); n = fbm(20 + i * 7 + seed); fine = noise(BW, BH, 5 + i, ((4, 1), (2, .8))); a = np.zeros((BH, BW, 3))
    e = 1 - (np.abs((X - CX) / a_) ** pw + np.abs((Y - CY - dy) / b_) ** pw) + (n - .5) * .22; body = e > 0
    lum = np.clip(e * 1.4, 0, 1) * .62 + .3 * n + .14 * fine - .08; a[:] = grad(ramp, lum); m = n > patchat; a[m] = grad([(patchat, patch[0]), (patchat + .14, patch[1]), (.92, patch[2])], n + (fine - .5) * .14)[m]
    feat(a, X, Y, e, n, fine); body = e > 0; R = random.Random(i)
    for _ in range(90): x, y = R.random() * BW, R.random() * BH; px(a, x, y, C(R.choice(flecks)), .75)
    ed = body & (e < edge) & (e != .3); a[ed] = a[ed] * .5 + C(rim[0]) * .5
    foam = (e > -.15) & ~body; a[foam] = C(rim[1]) * (.86 + .2 * fine[foam])[:, None]; out = body | (foam & (fine > .3)); return a, out, body
def arcs(a, body, L, c, k=.5):
    for P in L:
        for x, y in curve(P, 14): 0 <= int(y) < BH and 0 <= int(x) < BW and body[int(y), int(x)] and px(a, x, y, C(c), k)
LOOK = [float(v) for v in os.environ.get('LOOK', '.94,.69,.88,.94').split(',')]      # how bright the light squares are, the dark ones, all outside them, and how much of the painting's light and shade is kept
STANDS, GROWN = [float(v) for v in os.environ.get('GROW', '.92,.86').split(',')]                        # how bright walls are, and moss
def calm(a, solid, dim=1):
    """The painting stays; the 8 by 6 squares are laid on it as light: sunlit ones a little warm, shaded ones a little cool, each with a lit top edge and a shaded foot, like worn paving. Its brightest specks are held down so the people stay the brightest things there."""
    X, Y = grid(BW, BH); gx, gy = X - (CX - 56), Y - (CY - 42); on = (gx >= 0) & (gx < 112) & (gy >= 0) & (gy < 84); m = solid & on; mean = a[m].mean(0); hi, lo, rim, keep = LOOK
    b = mean + (a - mean) * keep; g = b.mean(-1, keepdims=True); b = g + (b - g) * 1.12; top = mean.mean() * 1.45; g = b.mean(-1, keepdims=True); b *= np.where(g > top, (top + (g - top) * .35) / np.maximum(g, 1), 1); out = np.clip(b, 0, 255) * rim * dim
    lit = ((gx // 14 + gy // 14) % 2) == 0; b = np.where(lit[..., None], b * hi * dim * np.array([1.03, 1.0, .95]), b * lo * dim * np.array([.95, .99, 1.08])); ix, iy = gx % 14, gy % 14
    b = np.where(((ix == 0) | (iy == 0))[..., None], b * .80, b); b = np.where(((iy == 1) & (ix > 0) & lit)[..., None], b * 1.10, b)
    r = np.where(on[..., None], b, out); return np.where(solid[..., None], np.clip(r, 0, 255), a)
def deck():                                                                    # your boat, seen from above: planks, a rail, and the sea washing round it
    X, Y = grid(BW, BH); fine = noise(BW, BH, 77, ((4, 1), (2, .8))); n = fbm(91); e = 1 - (np.abs((X - CX) / 65) ** 7 + np.abs((Y - CY) / 51) ** 6); body = e > 0; row = ((Y - 18) // 7).astype(int); u = X + row * 37 % 53 + 6 * noise(BW, BH, 78, ((40, 1), (20, .5))); a = np.zeros((BH, BW, 3)); tone = np.sin(row * 2.7) * .09 + np.sin((u // 53) * 4.1 + row * 1.7) * .1
    grain = np.sin(Y * 2.2 + 3 * noise(BW, BH, 79, ((30, 1), (9, .4))) * 6) * .05; a[:] = grad([(0, '3c2018'), (.35, '7c4828'), (.65, 'b0743c'), (1, 'e4b468')], np.clip(.5 + tone + grain + (n - .5) * .5 + (fine - .5) * .16, 0, 1)); m = (((Y - 18) % 7) < 1) | ((u % 53) < 1); a[m] = a[m] * .55; m = ((u % 53 > 2) & (u % 53 < 4) & (((Y - 18) % 7) >= 3) & (((Y - 18) % 7) < 4)); a[m] = C('3c2830')
    wet = n > .66; a[wet] = a[wet] * .74 + C('4888a0') * .18; rail = body & (e < .30); a[rail] = grad([(0, '4c2418'), (.4, '9c5c2c'), (.8, 'f0c070'), (1, 'fff0b0')], np.clip(e / .3 * 1.1, 0, 1))[rail]; a[body & (e >= .30) & (e < .37)] = C('2c1418'); a[body & (e < .05)] = C('2c1418')
    for q in range(9): x, y = CX - 56 + q * 14, CY; [glow(a, x, CY + d * 48.5, 2.2, C('ffd890'), .5) for d in (-1, 1)]
    foam = (e > -.13 - .08 * np.sin(X * .3) * np.sin(Y * .37)) & ~body; a[foam] = C('d8f4f4') * (.86 + .2 * fine[foam])[:, None]; return a, body | (foam & (fine > .3)), body
def backs():
    O = []
    def whale(a, X, Y, e, n, f):
        b = e > 0; arcs(a, b, [[(CX - 60, CY + 47 + k * 2.4), (CX - 20, CY + 43 + k * 3), (CX + 20, CY + 43 + k * 3), (CX + 60, CY + 47 + k * 2.4)] for k in range(4)], '9cc8d8', .4)
        for x, y, r in ((30, 26, 5), (112, 88, 4), (101, 24, 3)): d = np.abs(np.hypot(X - x, Y - y) - r); a[d < .7] = a[d < .7] * .6 + C('c8e4e8') * .4
    O.append(back(0, 65, 54, 5, 3, [(0, '122444'), (.35, '27507c'), (.7, '3f789c'), (1, '66a6ba')], ('2c6a74', '46929a', '78c0b4'), .62, ('0c1c38', 'd0f8f0', 'd8fff0'), ['b8e0dc', '86b8c4', 'ffd8a0', '9ce0d8'], whale))
    def stag(a, X, Y, e, n, f):
        fur = noise(BW, BH, 9, ((3, 1), (2, 1))); a *= (.86 + .3 * fur)[..., None]
        for s in (-1, 1):                                                                       # the antlers come round the edge of its back
            for P, r0, r1 in (([(CX + s * 12, CY + 56), (CX + s * 38, CY + 53), (CX + s * 60, CY + 42), (CX + s * 64, CY + 16)], 3, 1.2), ([(CX + s * 40, CY + 53), (CX + s * 48, CY + 46)], 2, .8), ([(CX + s * 58, CY + 44), (CX + s * 66, CY + 40)], 1.8, .8)):
                t = tube(P, r0 + 1, r1 + 1, BW, BH) > .4; a[t] = C('2a1420'); e[t] = .3; t = tube(P, r0, r1, BW, BH) > .4; a[t] = round3(t.astype(float), '7a5038', 'fff0cc', 3)[t]
    O.append(back(1, 63, 52, 5, 2, [(0, '3a1c28'), (.3, '6e3c2a'), (.65, '9a6232'), (1, 'c89048')], ('6a6a2c', '8e963a', 'c4b850'), .5, ('3a1428', 'ffe8c0', 'fff4c0'), ['ff8a30', 'ffc040', 'd84828', 'ffe890'], stag))
    def tort(a, X, Y, e, n, f):
        best = np.full(X.shape, 1e9); sec = best.copy(); idx = np.zeros(X.shape)                        # the plates of its shell
        for k, (x, y) in enumerate([(CX + (i - 1.5) * 33 + (j % 2) * 16, CY + (j - 1) * 31) for j in range(-1, 4) for i in range(-1, 5)]):
            d = np.hypot((X - x), (Y - y) * 1.1) + (n - .5) * 9; c = d < best; sec = np.where(c, best, np.minimum(sec, d)); idx = np.where(c, k, idx); best = np.where(c, d, best)
        g = sec - best; a *= (.92 + .1 * np.sin(idx * 2.3) + .1 * np.cos(best * .9))[..., None]; m = g < 2; a[m] = a[m] * .45 + C('2c2030') * .55; m = (g >= 2) & (g < 3.4); a[m] = a[m] * .75 + C('fff0d0') * .25
    O.append(back(2, 64, 52, 4, 1, [(0, '33262c'), (.35, '6c543e'), (.7, 'a08660'), (1, 'd2ba8c')], ('8a8c78', 'b4b8a8', 'e8ece8'), .66, ('241a28', 'e0f4f0', 'fff8e0'), ['ffffff', 'e8e0d0', '70a060', 'c8d890'], tort))
    def manta(a, X, Y, e, n, f):
        b = e > 0; r = np.hypot((X - CX) * .8, Y - CY)
        for k in range(1, 6): m = np.abs(r - k * 11 - 3 * np.sin(np.arctan2(Y - CY, X - CX) * 5)) < .8; a[m] = a[m] * .72 + C('b49cff') * .28
        R = random.Random(5)
        for k in range(64): t = R.uniform(0, 6.3); q = R.uniform(8, 62); x, y = CX + math.cos(t) * q * 1.1, CY + math.sin(t) * q; glow(a, x, y, 2.4, C('40e0ff'), .35); px(a, x, y, C('c8ffff'))
    O.append(back(3, 66, 53, 4.2, 2, [(0, '1c1444'), (.35, '3c2a7a'), (.7, '6048aa'), (1, '9078d8')], ('4a3a9a', '6a58c0', '90a0f0'), .68, ('140e34', 'c8f0ff', 'd0e0ff'), ['80f0ff', 'c0a0ff', 'ffb0f0'], manta))
    def crab(a, X, Y, e, n, f):
        R = random.Random(9)
        for _ in range(120):
            x, y, r = R.uniform(4, BW - 4), R.uniform(4, BH - 4), R.uniform(1, 2.6); d = np.hypot(X - x, Y - y); a[d < r] = a[d < r] * .7 + C('ffc890') * .3; m = (d >= r) & (d < r + 1) & (Y > y); a[m] = a[m] * .7
        arcs(a, e > 0, [[(CX - 56, CY - 20), (CX - 20, CY - 8), (CX + 20, CY - 8), (CX + 56, CY - 20)], [(CX - 56, CY + 20), (CX - 20, CY + 30), (CX + 20, CY + 30), (CX + 56, CY + 20)]], '5a1a1c', .55)
    O.append(back(4, 63, 52, 4.6, 1, [(0, '3c1220'), (.35, '86322c'), (.7, 'c05e40'), (1, 'f09a64')], ('9a5040', 'c47c50', 'e8b070'), .7, ('300c1c', 'ffe8d8', 'ffe8c0'), ['ffd8b0', 'fff0e0', '7ad0c0'], crab))
    def land(a, X, Y, e, n, f):
        R = random.Random(3); b = e > 0                                                                 # drowned streets, and gold let into the stone
        for q in (-42, 0, 42): m = b & (np.abs(X - CX - q - 3 * np.sin(Y * .08)) < 1.2) & (f > .3); a[m] = a[m] * .55 + C('d8b860') * .45
        for q in (-28, 14): m = b & (np.abs(Y - CY - q - 3 * np.sin(X * .07)) < 1.2) & (f > .3); a[m] = a[m] * .55 + C('d8b860') * .45
        m = b & (((X + 3 * n * 6).astype(int) % 7 == 0) | ((Y + n * 14).astype(int) % 7 == 0)) & (n > .46) & (n < .62); a[m] *= .8
    O.append(back(5, 68, 56, 6, 2, [(0, '101c28'), (.35, '27444e'), (.7, '4a7272'), (1, '84a898')], ('2c6050', '4a8a64', '90c080'), .6, ('0a141e', 'c0f0e0', 'fff0b0'), ['ffe08a', '80d0b0', 'c0f0e0'], land))
    O.append(deck())
    for i, (a, m, b) in enumerate(O): save(calm(a, b, (1, .94, .95, 1, .80, 1, .92)[i]), f'back{i}', m.astype(float), dither=False)
# ------------------------------------------------------------ the people are in people.py, what stands on the backs in pixels.py
def claw():
    s = Thing(44, 74); s.tube('7a2418', 'ff9868', [(24, 0), (25, 22), (21, 34)], 6, 7); s.poly('8a2a1c', 'ffa878', curve([(10, 32), (4, 44), (6, 58), (14, 70)]) + [(18, 58), (20, 50)], 9); s.poly('8a2a1c', 'ffb080', curve([(16, 30), (34, 34), (40, 48), (34, 64), (22, 73)]) + [(24, 60), (19, 50)], 10); [s.ell('c86848', 'ffe0c0', x, y, 1.6, 1.5, 2) for x, y in ((30, 42), (34, 50), (26, 38), (24, 14), (10, 46))]; a, m = s.done('240a14'); save(a, 'claw', m.astype(float), dither=False)
def seatile():                                                          # a piece of sea that joins up with itself; the game slides two of them over each other
    t = np.zeros((64, 64)); X, Y = grid(64, 64); R = np.random.RandomState(4)
    for k in range(46): fx, fy = R.randint(-5, 6), R.randint(-7, 8); f = math.hypot(fx, fy) or 1; t += np.sin((X * fx + Y * fy) * 2 * math.pi / 64 + R.uniform(0, 6.3)) / f ** .9
    t = (t - t.min()) / (t.max() - t.min()); r = np.argsort(np.argsort(t.ravel())).reshape(64, 64) / 4095; v = (r * 31.99).astype(int) * 8; Image.fromarray(np.dstack([v, v, v]).astype(np.uint8)).save(os.path.join(HERE, 'seatile.png'))
if __name__ == '__main__': backs(); claw(); seatile()
