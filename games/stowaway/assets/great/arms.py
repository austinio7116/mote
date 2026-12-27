"""The arms of the Climber (the worm's mouth in the shaft), three designs, one picture for each thing they do.
python arms.py sheet.png            all three side by side;   python arms.py [A|B|C]     writes ../../src/arms.h with that one.
The left arm: the wall is on its left. The base is at (28, 118), below the lip; x right, y down."""
from twin import *
W, H = 72, 122; GR = ['0c2024', '14403c', '28744c', '58a84c', 'a0dc60', 'e8ffa0']; FL = ['30102c', '6c1c3c', 'b83448', 'f07068', 'ffb8a0']; TH = ['6c4438', 'a87860', 'e8c898', 'fff8e0']; R = dict(green=GR, flesh=FL, tooth=TH, void=['0c2024'], belly=['28744c', '7cb850', 'd0e888', 'f4ffc0'])
def curve(P, n=14):      # a smooth line through the points
    P = np.array(P, float); Q = np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]]); o = []
    for i in range(len(P) - 1):
        a, b, c, d = Q[i:i + 4]
        for t in np.linspace(0, 1, n // (len(P) - 1) + 1)[:-1]: o.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(o + [P[-1]])
def tube(q, C, r0, r1): n = len(C) - 1; return mn(*[rod(q, C[i], C[i + 1], r0 + (r1 - r0) * i / n, r0 + (r1 - r0) * (i + 1) / n) for i in range(n)])
def ax(a): return np.array([cos(a), sin(a), 0.])
def digger(P, a, op):      # A: shoulder, elbow, wrist; a: which way the hand points; op: how far it is open
    def f(q):
        S, E, K = [np.array([*p, z], float) for p, z in zip(P, (0, 5, 3))]; d = ax(a); s = ax(a + pi / 2); up = smin(rod(q, S, (S + E) / 2, 9.5, 9), rod(q, (S + E) / 2, E, 9, 6.6), 3); M = E + (K - E) * .38; fo = smin(rod(q, E, M, 6.6, 8.2), rod(q, M, K, 8.2, 4.8), 2.5); arm = smin(up, smin(fo, ball(q, E, 7.6), 2), 2.5) + .35 * sin(q[..., 0] * .9) * sin(q[..., 1] * .8)
        v = (K - E) / np.linalg.norm(K - E); n = np.array([-v[1], v[0], 0]); G = [(rod(q, E - n * 5 + v * (2 + 6 * k), E - n * 11 + v * (-1 + 6 * k), 2, .3)) for k in range(3)]; pal = K + d * 6
        O = [(smin(arm, egg(turn(q, pal, 0), pal, (7.6, 7.6, 5.5)), 3), 'green'), (egg(q, pal + [0, 0, 4], (4.6, 4.6, 3.4)), 'flesh'), (mn(*G), 'tooth')]
        kn, cl = [], []
        for k, (off, l) in enumerate(((-.95, 15), (-.15, 18), (.62, 15.5), (1.55, 11))):
            b = pal + ax(a + off * .9) * 5.5 + [0, 0, 2]; j = b + ax(a + off * (.55 + .75 * op)) * l * .5 + [0, 0, 3.5]; t = j + ax(a + off * (.2 + .5 * op) - np.sign(off + .01) * (1.5 - 1.15 * op)) * l * .8 + [0, 0, 1]; kn.append(rod(q, b, j, 3.4, 2.9)); cl.append(tube(q, curve([j, (j + t) / 2 + ax(a + off) * 2.2, t], 6), 2.8, .35))
        return O + [(mn(*kn), 'green'), (mn(*cl), 'tooth')]
    return f
def feeler(P, a, op):      # B: a feeler with suckers under it and a mouth of three jaws at the end
    C = curve([(*p, 0) for p in P], 15)
    def f(q):
        n = len(C) - 1; arm = tube(q, C, 9.6, 4.6); O = []; L = []; su = []
        for i in range(1, n):
            v = C[i + 1] - C[i - 1]; v /= np.linalg.norm(v); m = np.array([-v[1], v[0], 0.]) * (1 if P[-1][0] < 90 else 1); r = 9.6 - 5 * i / n; L.append(ball(q, C[i] + [0, 0, 0], r + .55) if i % 2 == 0 else ball(q, C[i], r)); su.append(ring(q, C[i] + m * r * .72 + [0, 0, r * .62], r * .30, r * .15)); su.append(ball(q, C[i] + m * r * .70 + [0, 0, r * .55], r * .26))
        e = C[-1]; d = ax(a); s = ax(a + pi / 2); bulb = egg(turn(q, e + d * 4, -a), e + d * 4, (8, 6.8, 6.8)); O = [(smin(mn(arm, *L), bulb, 2.5), 'green'), (mn(*su), 'belly')]; J, F, T = [], [], []
        for k in (-1, 1, 0):
            w = (.12 + .72 * op) * k; b = e + d * 7 + s * k * 3.6 + [0, 0, 0 if k else -3]; m = b + ax(a + w * 1.15) * 9 + s * k * 1.2; t = m + ax(a + w - k * (.75 - .1 * op)) * 9.5; J.append(tube(q, curve([b, m, t], 8), 4.3 if k else 3.8, .9)); i_ = s * -k * 2.1; F.append(tube(q, curve([b + i_ + [0, 0, 1.4], m + i_ + [0, 0, 1.4], t + i_ * .4 + [0, 0, .5]], 8), 3, .6))
            if k: T += [rod(q, m + (t - m) * u - s * k * 1.5 + [0, 0, 2], m + (t - m) * u - s * k * 6 + d * 1.5 + [0, 0, 2], 1.3, .25) for u in (-.45, .05, .5)]; T.append(rod(q, t, t + ax(a + w - k * 1.15) * 5.5, 1.5, .25))
        return O + [(mn(*J), 'green'), (mn(ball(q, e + d * 9 + [0, 0, 2.4], 4.4), *F), 'flesh'), (mn(*T), 'tooth')]
    return f
def scythe(P, a, op):      # C: a hard leg like a mantis: thigh, shin, and a blade that folds against it
    def f(q):
        S, E, K = [np.array([*p, z], float) for p, z in zip(P, (0, 4, 4))]; v = (K - E) / np.linalg.norm(K - E); n = np.array([-v[1], v[0], 0]); up = smin(rod(q, S, S * .45 + E * .55, 7, 9), rod(q, S * .45 + E * .55, E, 9, 4.6), 3); sh = smin(rod(q, E, E + (K - E) * .35, 4.4, 7.4), rod(q, E + (K - E) * .35, K, 7.4, 3.8), 3); ba = a + (1 - op) * 2.2; b = [K]; 
        for k in range(1, 5): b.append(b[-1] + ax(ba - .55 + k * .30) * 8.6)
        B = tube(q, curve(b, 12), 4.4, .4); B = np.maximum(B, np.abs(q[..., 2] - 4) - 1.7)
        T = [rod(q, E + (K - E) * u + n * 5, E + (K - E) * u + n * 11 + v * 2.5, 1.9, .25) for u in (.22, .42, .62, .82)]; Z = [rod(q, b[k] + ax(ba - .55 + k * .3 + pi / 2) * 2.6, b[k] + ax(ba - .55 + k * .3 + pi / 2) * 6 + ax(ba) * 1.5, 1.4, .25) for k in (1, 2, 3)]
        return [(mn(up, sh), 'green'), (mn(ball(q, E, 5.2), ball(q, K, 5)), 'belly'), (egg(q, S * .55 + E * .45 + np.array([3, 0, 7]), (3, 8, 2.6)), 'belly'), (mn(*T), 'flesh'), (mn(B, *Z), 'tooth')]
    return f
U = -pi / 2; N = ['IDLE0', 'IDLE1', 'IDLE2', 'WIND0', 'WIND1', 'SHOOT', 'REACH', 'SNAP', 'LIMP']
def poses(w):
    if w == 'A':
        b = (28, 120); D = [((42, 92), (27, 78), U - .35, .35), ((43, 93), (28, 78), U - .15, .55), ((42, 92), (29, 79), U + .1, .4), ((46, 98), (30, 90), U - .5, .8), ((47, 101), (30, 95), U - .75, 1), ((34, 86), (28, 54), U + .12, .3), ((32, 80), (28, 40), U, 1.05), ((32, 80), (29, 41), U, .05), ((42, 92), (34, 70), U + 1.25, .3)]; return [digger((b, e, k), a, o) for e, k, a, o in D]
    if w == 'B':
        D = [([(28, 120), (39, 100), (28, 86), (25, 78)], U - .2, .2), ([(28, 120), (40, 100), (30, 86), (28, 78)], U + .1, .45), ([(28, 120), (39, 100), (32, 86), (32, 79)], U + .4, .25), ([(28, 120), (43, 108), (36, 94), (26, 92)], U - .35, .6), ([(28, 120), (45, 111), (41, 97), (28, 96)], U - .55, 1), ([(28, 120), (33, 94), (25, 72), (28, 52)], U + .08, .35), ([(28, 120), (30, 90), (26, 64), (28, 42)], U, 1.15), ([(28, 120), (31, 90), (25, 64), (28, 42)], U, .02), ([(28, 120), (36, 96), (27, 78), (34, 64)], U + 1.0, .3)]; return [feeler(*d) for d in D]
    D = [((44, 90), (27, 76), U + .2, .15), ((45, 91), (28, 77), U + .1, .25), ((44, 92), (29, 78), U + .2, .2), ((47, 98), (28, 88), U - .2, .45), ((48, 101), (28, 93), U - .4, .6), ((36, 86), (27, 56), U + .1, .6), ((33, 80), (26, 42), U + .1, 1), ((33, 80), (27, 42), U + .5, .62), ((44, 90), (32, 68), U + .7, .35)]; return [scythe((((28, 120)), e, k), a, o) for e, k, a, o in D]
def job3(j): w, k = j; return w, k, near(edge(tidy(render(poses(w)[k], W, H, R))), R)
if __name__ == '__main__':
    out_png = len(sys.argv) > 1 and sys.argv[1].endswith('.png'); which = 'ABC' if out_png else (sys.argv[1] if len(sys.argv) > 1 else 'B')
    with ProcessPoolExecutor(8) as e: out = {(w, k): a for w, k, a in e.map(job3, [(w, k) for w in which for k in range(9)])}
    if out_png:
        from PIL import ImageDraw; Z = 2; o = Image.new('RGB', (9 * W * Z, 3 * (H * Z + 18)), (34, 38, 60)); d = ImageDraw.Draw(o)
        for (w, k), a in out.items(): s = Image.fromarray(a).resize((W * Z, H * Z), 0); y = 'ABC'.index(w) * (H * Z + 18); o.paste(s, (k * W * Z, y + 14), s); d.text((k * W * Z + 4, y + 2), w + '  ' + N[k].lower(), fill=(255, 230, 140))
        o.save(sys.argv[1]); sys.exit()
    v = lambda c: (int(c[0]) >> 3 << 11) | (int(c[1]) >> 2 << 5) | (int(c[2]) >> 3); pal = [0xF81F] + sorted({v(c) for a in out.values() for c in a.reshape(-1, 4) if c[3]}); assert len(pal) <= 32; C = []; runs = []
    for k in range(9):
        a = out[which, k]; y, x = np.where(a[..., 3] > 0); x0, x1, y0, y1 = x.min(), x.max() + 1, y.min(), y.max() + 1; C.append((len(runs), x1 - x0, y1 - y0, 28 - x0, 0))
        for Y in range(y0, y1):
            r = [pal.index(v(a[Y, X])) if a[Y, X, 3] else 0 for X in range(x0, x1)]; i = 0
            while i < len(r):
                n = 1
                while i + n < len(r) and n < 8 and r[i + n] == r[i]: n += 1
                runs.append(r[i] << 3 | (n - 1)); i += n
    g = lambda l, n: ',\n'.join('  ' + ','.join(str(k) for k in l[i:i + n]) for i in range(0, len(l), n))
    open(D + '/../../src/arms.h', 'w').write('/* made by assets/great/arms.py: do not edit. As in giant.h, but ay is 0: the top of the picture is where the arm ends */\nenum { ' + ', '.join('A_' + n for n in N) + ' };\nstatic const uint16_t arms_pal[%d] = { %s };\nstatic const Runs ARMS[9] = { %s };\nstatic const uint8_t ARMS_RUN[%d] = {\n%s };\n' % (len(pal), ','.join('0x%04x' % p for p in pal), ', '.join('{%d,%d,%d,%d,%d}' % c for c in C), len(runs), g(runs, 40)))
    print(which, len(pal), 'colours', len(runs), 'bytes in runs', C)
