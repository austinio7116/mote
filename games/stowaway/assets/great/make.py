"""The five new great ones, part by part. python make.py [name..] writes ../big<n>.png and ../../src/great_meta.h; then mote bake."""
from solid import *; from PIL import Image; import sys, os; from concurrent.futures import ProcessPoolExecutor
D = os.path.dirname(os.path.abspath(__file__)); cos, sin, pi = np.cos, np.sin, np.pi
def mn(*l):
    a = l[0]
    for b in l[1:]: a = np.minimum(a, b)
    return a
ST = ['12142a', '232a4a', '3c4a78', '6078a8', '94acd4', 'ccdcf4', 'ffffff']; DK = ['12142a', '232a4a', '3c4a78']; OR = ['8c3424', 'd06428', 'ffa040', 'ffe08c']; RD = ['5c1430', 'c82c48', 'ff7870', 'ffe08c']
# ---------------------------------------------------------------- 6, the Unfinished
def body6(q):      # a round hull they never finished: plates over half of it, ribs, wires and a drum for the rest
    c = (34, 32, 0); S = []; full = egg(q, c, (23, 20, 19)); shell = np.abs(full + 1) - 1
    shell = cut(shell, box(turn(q, (50, 18, 8), .5), (51, 17, 8), (13, 13, 30), 3)); shell = cut(shell, box(turn(q, (46, 48, 14), -.35), (48, 46, 14), (9, 4, 20), 1.5))
    seam = mn(np.abs(q[..., 0] - 29 + .16 * (q[..., 1] - 30)), np.abs(q[..., 1] - 44 + .1 * (q[..., 0] - 30)), np.where(q[..., 0] < 29, np.abs(q[..., 1] - 19 - .12 * (q[..., 0] - 30)), 9)); shell = np.where(seam < .55, np.maximum(shell, -(np.abs(full) - .9)), shell)
    S += [(shell, 'steel'), (egg(q, c, (17, 14.5, 13)), 'dark'), (mn(*[np.maximum(ring(q, (34, 32, z), r, 1.2), -(q[..., 0] - 36)) for z, r in ((-9, 17), (0, 20.2), (9, 17))]), 'steel')]
    S += [(mn(rod(q, (42, 14, 10), (50, 30, 12), 1.1), rod(q, (47, 13, 6), (55, 27, 6), 1.1)), 'orange'), (rod(q, (45, 15, 12), (54, 23, 9), 1), 'red'), (disc(turn(q, (47, 25, 12), .5), (47, 25, 12), 4, 3.4, .8, 0), 'dark'), (ball(q, (43, 22, 14), 1.7), 'orange')]
    S += [(ring(q, (27, 32, 18), 10, 2.6), 'steel'), (disc(q, (27, 32, 17), 8.4, 2, 1), 'dark'), (mn(*[ball(q, (27 + 10 * cos(a * 1.047 + .5), 32 + 10 * sin(a * 1.047 + .5), 21), .95) for a in range(6)]), 'dark')]
    for x, s in ((22, -1), (46, 1)): S += [(mn(rod(q, (x, 16, 0), (x + s * 3, 6, 0), 2.6, 1.9), ring(q, (x + s * 4, 3.4, 0), 3, 1.2)), 'steel'), (disc(turn(q, (x + s * 1.2, 11.5, 0), s * .3), (x + s * 1.2, 11.5, 0), 3.1, 1, .5, 1), 'orange')]
    S += [(mn(disc(q, (34, 51, 2), 9, 2.4, 1, 1), disc(q, (34, 55, 2), 6.5, 2, .8, 1)), 'steel'), (mn(disc(q, (34, 53, 2), 7.4, .8, .3, 1), disc(q, (34, 57.5, 2), 4.6, .8, .4, 1)), 'orange')]
    for x, s in ((11.5, -1), (56.5, 1)): S += [(disc(q, (x, 33, 3), 6.4, 4, 1.4, 0), 'steel'), (disc(q, (x + s * 3.4, 33, 3), 3.8, 2, .8, 0), 'orange'), (ring(q, (x + s * 4, 33, 3), 5, .8, 0), 'dark')]
    S += [(mn(*[ball(q, (x, y, 19 * np.sqrt(max(0, 1 - ((x - 34) / 23) ** 2 - ((y - 32) / 20) ** 2))), .9) for x, y in ((17, 22), (25, 15.5), (33, 14.5), (15, 40), (24, 48), (33, 48))]), 'dark')]; return S
def eye6(q): return [(egg(q, (8, 8, 0), (7, 7, 5)), 'red'), (ring(q, (8, 8, 4), 4.2, .9), 'dark'), (egg(q, (8, 8, 4), (2.6, 2.6, 2)), 'orange')]
def saw6(q):
    c = (15, 15, 0); T = [box(turn(turn(q, c, k * pi / 5), (15, 3.6, 0), .55), (15, 3.8, 0), (2.6, 3.4, 1), .4) for k in range(10)]; p = disc(q, c, 10.4, 1.4, .5); p = cut(p, mn(*[disc(q, (15 + 6.6 * cos(a * pi / 2 + .4), 15 + 6.6 * sin(a * pi / 2 + .4), 0), 1.7, 9, .2) for a in range(4)]))
    return [(mn(*T), 'steel'), (p, 'steel'), (ring(q, (15, 15, 1), 9.2, .7), 'dark'), (disc(q, (15, 15, 1), 3.8, 2.4, .8), 'orange'), (ball(q, (15, 15, 3.6), 1.5), 'dark')]
def gun6(q):      # points left; hangs by the ring on top
    S = [(mn(disc(q, (24, 11, 0), 7, 7, 2, 0), disc(q, (9, 11, 0), 4.2, 8, .8, 0)), 'steel'), (mn(*[disc(q, (x, 11, 0), 5, 1, .5, 0) for x in (3, 8, 13)]), 'dark'), (disc(q, (.8, 11, 0), 2.6, 1.6, .5, 0), 'orange'), (box(q, (24, 16.5, 3), (4, 3, 3), 1), 'dark'), (mn(*[box(q, (21 + k * 3.2, 17, 5), (1, 3, 1.5), .5) for k in range(3)]), 'orange'), (ring(q, (24, 2.8, 0), 2.2, .9), 'steel'), (ball(q, (24, 10, 6.5), 2), 'red')]; return S
def ram6(q): S = [(mn(box(q, (15, 17, 0), (13, 5, 9), 2), disc(q, (15, 9, 0), 4, 6, 1, 1)), 'steel'), (mn(*[box(q, (4 + k * 7.3, 23, 0), (2.2, 2.4, 7), .8) for k in range(4)]), 'steel'), (mn(*[np.maximum(box(q, (15, 17, 9), (12.4, 3, .9), .3), np.abs(((q[..., 0] + q[..., 1]) % 7) - 3.5) - 1.6)]), 'orange'), (disc(q, (15, 5, 0), 5.2, 1.4, .6, 1), 'dark'), (ring(q, (15, 2, 0), 2.2, .9), 'steel')]; return S
def hook6(q): return [(mn(box(q, (5, 2, 0), (4, 2, 3), .8), rod(q, (5, 3, 0), (5, 7, 0), 1)), 'steel'), (np.maximum(ring(q, (5, 10, 0), 2.6, 1), -(q[..., 1] - 7.6) * 1 if 0 else ring(q, (5, 10, 0), 2.6, 1)), 'orange')]
def link6(q): return [(egg(q, (4.5, 4.5, 0), (4, 4, 4)), 'steel'), (ring(q, (4.5, 4.5, 2), 2.6, .7), 'dark')]
# ---------------------------------------------------------------- 8, one of the swarm, and what the swarm is round
PU = ['1c1038', '442070', '8040b0', 'c078e8', 'f0c8ff']; TL = ['14504c', '30a890', '90f8d0']; GO = ['a04c20', 'f0a030', 'ffe880', 'ffffff']
BUG = """
...pp...
..pPPp..
.tQWPPp.
tTtPPpk.
.tkppk..
..k.k...
........
/
.Q...Q..
..QpQ...
.tQWPp..
tTtPPpk.
.tkppk..
..k.k...
........"""
def bug8(w): return lambda q: BUG.strip('\n').split('\n/\n')[w]
def core8(o):
    def f(q):
        c = (12, 12, 0); s = np.abs(ball(q, c, 9.4)) - .8
        for a in range(5): s = cut(s, disc(turn(q, c, a * 1.2566 + o * .3), (12, 3.6, 6), 2.6, 12, .3)) if 0 else cut(s, ball(q, (12 + 7 * cos(a * 1.2566 + o * .6), 12 + 7 * sin(a * 1.2566 + o * .6), 6.4), 3.1), .6)
        return [(s, 'pur'), (ball(q, (12, 12, 0), 7), 'gold'), (mn(*[rod(q, (12 + 9 * cos(a), 12 + 9 * sin(a), 0), (12 + 11.6 * cos(a + .3), 12 + 11.6 * sin(a + .3), 0), 1, .3) for a in (.4, 1.5, 2.7, 3.8, 5.1)]), 'pur')]
    return f
# ---------------------------------------------------------------- 9, the Climber: all of it fills the shaft
GR = ['0c2024', '14403c', '28744c', '58a84c', 'a0dc60', 'e8ffa0']; FL = ['30102c', '6c1c3c', 'b83448', 'f07068', 'ffb8a0']; TH = ['a87860', 'e8c898', 'fff8e0']
def lip(q, c, rx, rz, r, wob=0):      # a ring lying flat, seen from a little above
    a = np.arctan2((q[..., 2] - c[2]) / rz, (q[..., 0] - c[0]) / rx); near = np.stack([c[0] + rx * cos(a), np.full_like(a, c[1]) + wob * sin(a * 6), c[2] + rz * sin(a)], -1); return ln(q - near) - r, a
def tilt9(q): return turn(q, (84, 40, 0), -.62, 0)
def back9(q):
    p = tilt9(q); r, a = lip(p, (84, 40, 0), 70, 40, 12); r += .8 * np.abs(sin(a * 11)) - .4; g, b = lip(p, (84, 44, 0), 58, 31, 9); d, _ = lip(p, (84, 54, 0), 46, 23, 9); T = []
    for k in range(26): t = k * 2 * pi / 26; T.append(rod(p, (84 + 59 * cos(t), 34, 31 * sin(t)), (84 + 48 * cos(t), 26 + (k & 1) * 3, 25 * sin(t)), 3, .5))
    for k in range(20): t = k * 2 * pi / 20 + .1; T.append(rod(p, (84 + 46 * cos(t), 45, 23 * sin(t)), (84 + 36 * cos(t), 39, 18 * sin(t)), 2.2, .4))
    return [(r, 'green'), (mn(g + .7 * np.abs(sin(b * 16)), d), 'flesh'), (egg(p, (84, 62, 0), (50, 8, 26)), 'void'), (mn(*T), 'tooth')]
def front9(q):      # the near lip, and the eyes under it
    p = tilt9(q); r, a = lip(p, (84, 40, 0), 70, 40, 12); r += .8 * np.abs(sin(a * 11)) - .4; r = np.maximum(r, -(p[..., 2] - 6)); body = egg(q, (84, 86, 0), (82, 30, 44)); body += 1.1 * np.abs(sin(q[..., 0] * .16)) * np.abs(sin(q[..., 1] * .2)); m = smin(r, body, 7); T = []
    for k in range(13): t = (k + .5) * pi / 13; T.append(rod(p, (84 + 60 * cos(t), 34, 32 * sin(t)), (84 + 51 * cos(t), 24 + (k & 1) * 3, 27 * sin(t)), 3.2, .5))
    E = [(84, 74, 46, 8), (63, 71, 43, 6), (105, 71, 43, 6), (45, 66, 37, 4.6), (123, 66, 37, 4.6)]
    return [(m, 'green'), (mn(*T), 'tooth'), (mn(*[ring(q, (x, y, z), r + .6, 1.7) for x, y, z, r in E]), 'green'), (mn(*[ball(q, (x, y, z - 1), r) for x, y, z, r in E]), 'tooth'), (mn(*[ball(q, (x, y - r * .3, z + r * .55 - 1), r * .56) for x, y, z, r in E]), 'flesh'), (mn(*[egg(q, (x, y - r * .45, z + r * 1.02 - 1), (r * .14 + .3, r * .4, r * .25)) for x, y, z, r in E]), 'void')]
def claw9(q):
    P = [(13, 92, 0), (15, 70, 4), (9, 48, 6), (14, 26, 3)]; m = mn(rod(q, P[0], P[1], 8, 6.6), rod(q, P[1], P[2], 6.6, 5), rod(q, P[2], P[3], 5, 5.6)); S = [mn(*[ring(q, (P[1][0] + (P[2][0] - P[1][0]) * k / 4, P[1][1] + (P[2][1] - P[1][1]) * k / 4, 5), 6.2, .7, 1) for k in range(5)])]
    return [(smin(m, ball(q, P[1], 7.6), 2), 'green'), (S[0], 'green'), (mn(rod(q, (12, 24, 6), (4, 12, 5), 2.8, 2.2), rod(q, (4, 12, 5), (9, 1, 3), 2.2, .4), rod(q, (16, 24, 6), (23, 14, 4), 2.6, 2), rod(q, (23, 14, 4), (18, 4, 3), 2, .4), rod(q, (14, 24, 8), (14, 10, 10), 2.4, .5)), 'tooth')]
# ---------------------------------------------------------------- 10, the Ship itself
CY = ['14504c', '30a890', '90f8d0']
def core10(q):
    c = (50, 48, 0); R = 40; full = ball(q, c, R); sh = np.abs(full + 2.5) - 2.5; sh = cut(sh, disc(q, (50, 48, 30), 23, 40, 1)); a = np.arctan2(q[..., 1] - 48, q[..., 0] - 50); rr = np.sqrt((q[..., 0] - 50) ** 2 + (q[..., 1] - 48) ** 2)
    sp = np.minimum(np.abs(((a + pi / 4) % (pi / 2)) - pi / 4) * rr, 9); seam = np.minimum(sp, np.where(rr > 24, np.abs(rr - 32), 9)); sh = np.where((seam < .8) & (rr < 39), np.maximum(sh, -(np.abs(full) - 1.6)), sh)
    S = [(sh, 'steel'), (ball(q, c, 33), 'dark'), (ring(q, (50, 48, 31), 24, 2.6), 'steel'), (mn(*[box(turn(q, c, k * pi / 8), (50, 21.4, 32), (1.8, 1.5, 3), .5) for k in range(16)]), 'dark')]
    for k in range(4): t = k * pi / 2 + pi / 4; x, y = 50 + 41 * cos(t), 48 + 41 * sin(t); u = turn(q, (x, y, 0), t); S += [(mn(disc(u, (x, y, 0), 8, 5, 1.6, 0), disc(u, (x + 5, y, 0), 5.6, 3, 1, 0)), 'steel'), (disc(u, (x + 3.4, y, 0), 7, 1, .4, 0), 'orange')]
    for k in range(4):
        t = k * pi / 2; S.append((box(turn(q, c, t), (50, 13.5, 21), (6, 2.6, 6), 1), 'steel')); S.append((mn(*[box(turn(q, c, t), (47 + j * 3, 13.4, 27.2), (.8, 1.7, .8), .3) for j in range(3)]), 'orange'))
    S.append((mn(*[ball(q, (50 + 28 * cos(a_), 48 + 28 * sin(a_), 28.4), 1.1) for a_ in np.arange(16) * pi / 8 + pi / 16]), 'dark')); S.append((disc(q, (50, 48, 20), 23, 2, .5), 'pit')); S.append((mn(*[ring(q, (50, 48, 21), r, .6) for r in (12, 17.5)]), 'dark')); return S
def eye10(q): c = (17, 17, 0); return [(egg(q, c, (15.5, 15.5, 10)), 'red'), (mn(*[rod(turn(q, c, k * pi / 7), (17, 6, 7.4), (17, 2.6, 5), .7) for k in range(14)]), 'orange'), (ring(q, (17, 17, 9), 8, 1.3), 'steel'), (egg(q, (17, 17, 7), (6, 6, 5)), 'orange'), (egg(q, (17, 17, 12), (1.6, 4, 2)), 'pit')]
def plug10(q):      # on the left wall; the cable goes in from the right
    return [(mn(box(q, (4, 13, 0), (4, 12, 8), 1.5), disc(q, (11, 13, 0), 8.5, 4, 1.4, 0)), 'steel'), (mn(*[disc(q, (13 + k * 2.6, 13, 0), 9.4 - k * .9, .7, .4, 0) for k in range(3)]), 'orange'), (disc(q, (21, 13, 0), 5, 4, 1.2, 0), 'steel'), (mn(ball(q, (4, 4.5, 8), 1.2), ball(q, (4, 21.5, 8), 1.2)), 'dark'), (mn(rod(q, (12, 4, 6), (12, 1.5, 7), .8), rod(q, (12, 1.5, 7), (18, 1.5, 7), .9), rod(q, (18, 1.5, 7), (18, 6, 6), .8)), 'orange'), (ball(q, (4, 13, 8), 2), 'red')]
def cable10(q): return [(disc(q, (4.5, 4.5, 0), 4, 5, 1, 2), 'dark'), (ring(q, (4.5, 4.5, 2), 3.2, 1), 'steel')]
B = {6: (dict(steel=ST, dark=DK, orange=OR, red=RD), 128, [('BODY', body6, 68, 60), ('SAW', saw6, 30, 30), ('GUN', gun6, 32, 22), ('RAM', ram6, 30, 27), ('EYE', eye6, 16, 16), ('HOOK', hook6, 10, 14), ('LINK', link6, 9, 9)]),
     8: (dict(pur=PU, teal=TL, wing=['c078e8', 'f0c8ff'], gold=GO), 64, [('CORE', core8(0), 24, 24), ('CORE2', core8(1), 24, 24), ('BUG', bug8(0), 8, 7), ('BUG2', bug8(1), 8, 7)]),
     9: (dict(green=GR, flesh=FL, tooth=TH, void=['0c2024']), 196, [('BACK', back9, 168, 58), ('FRONT', front9, 168, 100), ('CLAW', claw9, 27, 90)]),
     10: (dict(steel=ST, dark=DK, orange=OR, red=RD, pit=['12142a']), 134, [('CORE', core10, 100, 96), ('EYE', eye10, 34, 34), ('PLUG', plug10, 27, 26), ('CABLE', cable10, 9, 9)])}
def near(a, R):      # nothing but the colours it was given
    P = np.array(sorted({tuple(int(c[i:i + 2], 16) for i in (0, 2, 4)) for r in R.values() for c in r})); m = a[..., 3] > 0; q = a[m][:, :3].astype(int); a[m, :3] = P[((q[:, None] - P[None]) ** 2 * np.array([3, 5, 2])).sum(-1).argmin(1)]; return a
def one(a):
    n, k = a; R, W, C = B[n]; nm, f, w, h = C[k]
    if nm.startswith('BUG'):
        K = dict(k='1c1038', p='442070', P='8040b0', Q='c078e8', W='f0c8ff', t='30a890', T='90f8d0'); o = np.zeros((h, w, 4), np.uint8)
        for y, row in enumerate(f(0).split('\n')):
            for x, c in enumerate(row):
                if c in K: o[y, x] = [int(K[c][i:i + 2], 16) for i in (0, 2, 4)] + [255]
        return n, k, o
    return n, k, near(edge(tidy(render(f, w, h, R))), R)
def pack(C, W):      # rows, tallest first
    o = sorted(range(len(C)), key=lambda k: -C[k][3]); x = y = hh = 0; P = {}
    free = []
    for k in o:
        w, h = C[k][2:]; done = 0
        for i, (fx, fy, fw, fh) in enumerate(free):
            if w <= fw and h <= fh: P[k] = (fx, fy); free[i] = (fx + w, fy, fw - w, fh); free.append((fx, fy + h, w, fh - h)); done = 1; break
        if done: continue
        if x + w > W: free.append((x, y, W - x, hh)); x = 0; y += hh; hh = 0
        hh = hh or h; P[k] = (x, y); x += w; free.append((x - w, y + h, w, hh - h)) if h < hh else 0
    return P, y + hh
if __name__ == '__main__':
    want = [int(v) for v in sys.argv[1:]] or list(B)
    with ProcessPoolExecutor(10) as e: out = list(e.map(one, [(n, k) for n in want for k in range(len(B[n][2]))]))
    for n in want:
        R, W, C = B[n]; P, H = pack(C, W); im = Image.new('RGBA', (W, H), (0, 0, 0, 0))
        for m, k, a in out:
            if m == n: im.paste(Image.fromarray(a), P[k])
        cols = len(set(tuple(c) for c in np.array(im).reshape(-1, 4) if c[3])); im.save(f'{D}/../big{n}.png'); open(f'{D}/meta{n}.txt', 'w').write(''.join(f'static const uint8_t C{n}_{C[k][0]}[4] = {{ {P[k][0]}, {P[k][1]}, {C[k][2]}, {C[k][3]} }};\n' for k in range(len(C)))); print(n, im.size, cols, 'colours', im.size[0] * im.size[1] // 2, 'bytes', {C[k][0]: P[k] for k in P})
    open(D + '/../../src/great_meta.h', 'w').write('/* made by assets/great/make.py: where each part is on its sheet */\n' + ''.join(open(f'{D}/meta{n}.txt').read() for n in [0] + list(B) if os.path.exists(f'{D}/meta{n}.txt')))
