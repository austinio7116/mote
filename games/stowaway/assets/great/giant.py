"""The Copy out of its suit: the Giant (design A of twin.py), one picture for each thing it does. python giant.py writes ../../src/giant.h; python giant.py x.png draws them side by side.
World as in twin.py: it looks left, the floor is y = 70, its middle x = 44."""
from twin import *
W, H, LK, AX = 118, 80, (-20, -8), 64; FL = 78
def bend(a, b, l, s):      # the joint between two lengths of l, to one side or the other
    a, b = np.array(a[:2], float), np.array(b[:2], float); d = b - a; n = np.hypot(*d) + 1e-6; k = np.sqrt(max(0, l * l - n * n / 4)); m = (a + b) / 2 + s * k * np.array([-d[1], d[0]]) / n; return m
def giant(at=(0, 0), hd=(24, 24), nh=(16, 60), fh=(31, 60), nf=(62, 66), ff=(70, 66), jaw=0, na=2.2, fa=2.2, tear=1, es=1, fs=1, low=0):
    dx, dy = at
    def f(q):
        hx, hy = hd; S = []; b = q - np.array([dx, dy, 0.])
        body = smin(egg(b, (48, 28, 0), (19, 15, 14)), egg(b, (61, 42 - low, 0), (10, 11, 10)), 7); body += .4 * sin(b[..., 0] * .5 + b[..., 1] * .3)
        gap = egg(turn(b, (50, 28, 12), .5), (50, 28, 13), (10 + tear, 3.6 * tear, 8)); S += [(cut(body, gap, .8), 'suit'), (egg(b, (49, 29, 3), (15, 9, 9)), 'meat'), (mn(*[limb(b, [(42 + k * 4.4, 21.5 + k * 2, 11), (42.5 + k * 4.4, 27 + k * 2, 13.4), (41 + k * 4.4, 32 + k * 2, 11)], 1, .8) for k in range(4)]), 'bone')]
        hip = (62 + dx, 48 + dy - low); hip2 = (66 + dx, 48 + dy - low); kn = bend(hip, nf, 13, 1); k2 = bend(hip2, ff, 12, 1)
        S += [(limb(q, [(*hip, 6), (*kn, 9), (*nf, 8)], 6.4, 4.4), 'suit'), (box(q, (nf[0] - 4, nf[1] + 1, 8), (7, 3, 5), 2), 'white'), (limb(q, [(*hip2, -8), (*k2, -8), (*ff, -8)], 5.4, 4), 'suit'), (box(q, (ff[0] - 3, ff[1] + 1.4, -8), (6, 2.6, 4), 2), 'white')]
        s1, s2 = (37 + dx, 26 + dy), (42 + dx, 24 + dy); e1, e2 = bend(s1, nh, 21, es), bend(s2, fh, 20, fs)
        for a, s, w in (([(*s2, -12), (*e2, -13), (*fh, -12)], .86, fa), ([(*s1, 11), (*e1, 15), (*nh, 13)], 1, na)):
            v = np.array(a[2]) - np.array(a[1]); v /= np.linalg.norm(v); S += [(limb(q, a, 7 * s, 4.6 * s), 'suit'), (egg(q, a[2], (6 * s, 5 * s, 5 * s)), 'white'), (claw(q, a[2], w, 4, 11 * s, 2), 'bone'), (rod(q, np.array(a[2]) - v * 5.4, np.array(a[2]) - v * 4.4, 5.4 * s), 'gear')]
        S += [(box(b, (61, 21, -1), (7, 9, 8), 2.5), 'gear'), (mn(rod(b, (57, 14, 7), (57, 27, 8), 2), rod(b, (62, 14, 7), (62, 27, 8), 2)), 'white')]
        S += [(limb(q, [(38 + dx, 25 + dy, 4), ((34 + dx + hx) / 2, (25 + dy + hy) / 2 - 1, 6), (hx + 4, hy, 7)], 7, 6), 'meat'), (helm(q, (hx, hy, 8), 10.5), 'white'), (ball(q, (hx - .5, hy, 8), 9), 'pit')]
        S += [(mn(*[ball(q, (hx + x, hy + y - jaw * 1.4, 8 + z), r) for x, y, z, r in ((-5, -2.5, 8, 2.1), (-.5, -1, 9.2, 1.5), (-8, 1, 5.5, 1.4), (-3.4, 2.4 - jaw * 3, 8.6, 1.1))]), 'hot'), (teeth(q, [(hx - 9 + k * 2.4, hy + 5 + jaw * 1.5, 13.5 + min(k, 3) * .8) for k in range(5)], 0, -1, 2 + jaw, 1), 'bone')]
        if jaw: S += [(egg(q, (hx - 4, hy + 3.5, 14), (4.6, 2.4, 2.6)), 'meat'), (teeth(q, [(hx - 8.6 + k * 2.4, hy + .6, 14.4 + min(k, 3) * .8) for k in range(4)], 0, 1, 2, .9), 'bone')]
        return S
    return f
def step(k):      # hand and far foot together, then the others
    a = k * pi / 2; w = lambda c, r, p: c - r * cos(a + p); u = lambda y, r, p: y - r * max(0, -sin(a + p)); g = 1.5 * abs(sin(a)); return giant((0, -g), (23, 25 - g), (w(18, 9, 0), u(60, 7, 0)), (w(30, 9, pi), u(60, 6, pi)), (w(62, 6, pi), u(66, 4, pi)), (w(70, 6, 0), u(66, 4, 0)), es=-1, fs=-1)
P = [('WALK0', step(0)), ('WALK1', step(1)), ('WALK2', step(2)), ('WALK3', step(3)),
     ('CROUCH', giant((2, 11), (20, 42), (14, 62), (30, 62), (60, 66), (69, 66), low=6, es=-1, fs=-1)), ('AIR', giant((0, -2), (20, 20), (2, 16), (12, 6), (74, 60), (82, 54), jaw=1, na=3.3, fa=3.7, es=-1, fs=-1)),
     ('WIND', giant((6, -1), (30, 20), (52, 7), (26, 60), jaw=1, na=4.4, es=1)), ('SWIPE', giant((-6, 2), (14, 30), (-6, 52), (30, 61), (58, 66), (72, 66), jaw=1, na=2.9, es=-1)),
     ('SPIT', giant((3, 0), (22, 15), (18, 60), (33, 60), jaw=1.6)), ('RUN0', giant((0, 5), (12, 31), (-2, 56), (8, 58), (76, 64), (84, 62), jaw=1, na=2.6, es=-1, fs=-1, low=4)), ('RUN1', giant((0, 2), (13, 29), (30, 58), (38, 60), (52, 66), (58, 66), jaw=1, low=2, es=-1, fs=-1)),
     ('OPEN0', giant((-2, 15), (10, 50), (-4, 64), (26, 64), (62, 66), (72, 66), tear=1.7, na=2.9, low=11)), ('OPEN1', giant((-2, 14), (10, 48.5), (-4, 64), (26, 64), (62, 66), (72, 66), tear=2, na=2.9, low=10))]
def job2(k): return k, near(edge(tidy(render(P[k][1], W, H, R, look=LK))), R)
if __name__ == '__main__':
    with ProcessPoolExecutor(10) as e: out = dict(e.map(job2, range(len(P))))
    if len(sys.argv) > 1:
        Z = 3; o = Image.new('RGB', (5 * W * Z, 3 * (H * Z + 6)), (34, 38, 60)); from PIL import ImageDraw; d = ImageDraw.Draw(o)
        for k in out: s = Image.fromarray(out[k]).resize((W * Z, H * Z), 0); o.paste(s, (k % 5 * W * Z, k // 5 * (H * Z + 6)), s); d.line([(k % 5 * W * Z, k // 5 * (H * Z + 6) + FL * Z), (k % 5 * W * Z + W * Z - 9, k // 5 * (H * Z + 6) + FL * Z)], fill=(90, 100, 150)); d.text((k % 5 * W * Z + 4, k // 5 * (H * Z + 6) + 4), P[k][0], fill=(255, 230, 140))
        o.save(sys.argv[1])
    v = lambda c: (int(c[0]) >> 3 << 11) | (int(c[1]) >> 2 << 5) | (int(c[2]) >> 3); pal = sorted({v(c) for a in out.values() for c in a.reshape(-1, 4) if c[3]}); pal = [0xF81F] + pal; C = []; data = []
    for k in range(len(P)):
        a = out[k]; y, x = np.where(a[..., 3] > 0); x0, x1, y0, y1 = x.min(), x.max() + 1, y.min(), y.max() + 1; C.append((len(data), x1 - x0, y1 - y0, AX - x0, FL - y0)); 
        for Y in range(y0, y1):
            r = [pal.index(v(a[Y, X])) if a[Y, X, 3] else 0 for X in range(x0, x1)]; data += r
    runs = []      # a run: the colour and how many, 5 bits and 3
    for c, w, h, ax, ay in C:
        o = len(runs)
        for Y in range(h):
            r = data[c + Y * w:c + Y * w + w]; i = 0
            while i < w:
                n = 1
                while i + n < w and n < 8 and r[i + n] == r[i]: n += 1
                runs.append(r[i] << 3 | (n - 1)); i += n
        C[C.index((c, w, h, ax, ay))] = (o, w, h, ax, ay)
    assert len(pal) <= 32; g = lambda l, n: ',\n'.join('  ' + ','.join(str(k) for k in l[i:i + n]) for i in range(0, len(l), n))
    open(D + '/../../src/giant.h', 'w').write('/* made by assets/great/giant.py: do not edit. Each picture is runs from left to right, top to bottom: colour << 3 | length - 1; colour 0 is nothing. ax, ay: where its middle stands on the floor */\nenum { ' + ', '.join('G_' + n for n, _ in P) + ' };\n#define GIANT_N %d\nstatic const uint16_t giant_pal[%d] = { %s };\nstatic const struct { uint16_t o; uint8_t w, h, ax, ay; } GIANT[%d] = { %s };\nstatic const uint8_t GIANT_RUN[%d] = {\n%s };\n' % (len(P), len(pal), ','.join('0x%04x' % p for p in pal), len(C), ', '.join('{%d,%d,%d,%d,%d}' % c for c in C), len(runs), g(runs, 40)))
    print(len(pal), 'colours', len(data), 'pixels', len(runs), 'bytes in runs')
