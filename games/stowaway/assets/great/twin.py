"""The Copy: designs for what is inside (or left of) the suit. python twin.py <out.png> <frame.ppm> draws the choices in the arena."""
from make import *
W, H = 84, 72; F = 70
SUIT = ['4a1420', '8c3424', 'd06428', 'ff9038', 'ffc878']; WHT = ['3c4664', '7484a8', 'b4c4e0', 'e8f0fc', 'ffffff']; GLA = ['06202c', '0c4454', '188c98', '60e8e0', 'e0fff8']; MEAT = ['28081c', '5c1434', '9c2848', 'd85868', 'ffa898']; BONES = ['5c3c40', 'a87860', 'e8c898', 'fff8e0']; HOT = ['c81830', 'ff5040', 'ffd070', 'ffffff']; GEAR = ['12142a', '2c3454', '586890', '98acd0']
R = dict(suit=SUIT, white=WHT, glass=GLA, meat=MEAT, bone=BONES, hot=HOT, gear=GEAR, pit=['0c0410', '1c0818'])
def limb(q, pts, r0, r1):
    n = len(pts) - 1; l = [rod(q, pts[i], pts[i + 1], r0 + (r1 - r0) * i / n, r0 + (r1 - r0) * (i + 1) / n) for i in range(n)]; m = l[0]
    for b in l[1:]: m = smin(m, b, 1.5)
    return m
def claw(q, c, a, n=4, l=8, r=1.5, z=0, sp=.42): return mn(*[limb(q, [c, (c[0] + l * .55 * cos(a + (k - (n - 1) / 2) * sp), c[1] + l * .55 * sin(a + (k - (n - 1) / 2) * sp), c[2] + 2), (c[0] + l * cos(a + (k - (n - 1) / 2) * sp * .7 + .25), c[1] + l * sin(a + (k - (n - 1) / 2) * sp * .7 + .25), c[2] + 1)], r, .3) for k in range(n)])
def teeth(q, pts, dx, dy, l, r=1.2): return mn(*[rod(q, (x, y, z), (x + dx * l * (1 + .45 * (k % 2)), y + dy * l * (1 + .45 * (k % 2)), z + .5), r, .25) for k, (x, y, z) in enumerate(pts)])
def helm(q, c, r): return cut(ball(q, c, r), egg(q, (c[0] - r * .62, c[1] + r * .06, c[2] + r * .5), (r * .78, r * .56, r * .8)), .6)
def dA(p):      # the giant: the suit stretched over something far too big, walking on its knuckles
    def f(q):
        hx, hy = (24, 24 - p * 9); S = []
        body = smin(egg(q, (48, 28, 0), (19, 15, 14)), egg(q, (61, 42, 0), (10, 11, 10)), 7); body += .4 * sin(q[..., 0] * .5 + q[..., 1] * .3)
        tear = egg(turn(q, (50, 28, 12), .5), (50, 28, 13), (10, 3.6, 8)); S += [(cut(body, tear, .8), 'suit'), (egg(q, (49, 29, 3), (15, 9, 9)), 'meat'), (mn(*[limb(q, [(42 + k * 4.4, 21.5 + k * 2, 11), (42.5 + k * 4.4, 27 + k * 2, 13.4), (41 + k * 4.4, 32 + k * 2, 11)], 1, .8) for k in range(4)]), 'bone')]
        S += [(limb(q, [(62, 48, 6), (54, 56, 9), (62, 66, 8)], 6.4, 4.4), 'suit'), (box(q, (58, 67, 8), (7, 3, 5), 2), 'white'), (limb(q, [(66, 48, -8), (72, 57, -8), (70, 66, -8)], 5.4, 4), 'suit'), (box(q, (67, 67.4, -8), (6, 2.6, 4), 2), 'white')]
        A = [(37, 26, 11), (24 - p * 4, 40 - p * 1, 15), (16 - p * 7, 60 - p * 22, 15)]; Bk = [(42, 24, -12), (27, 44, -13), (31, 60, -12)]
        for a, s in ((Bk, .86), (A, 1)): S += [(limb(q, a, 7 * s, 4.6 * s), 'suit'), (egg(q, a[2], (6 * s, 5 * s, 5 * s)), 'white'), (claw(q, a[2], 2.2 + (1.2 * p if s == 1 else 0), 4, 11 * s, 2), 'bone'), (ring(turn(q, a[2], .3), (a[2][0] + 1, a[2][1] - 5 * (1 - 2 * p if s == 1 else 1), a[2][2]), 4.6 * s, 1.2, 1), 'gear')]
        S += [(box(q, (61, 21, -1), (7, 9, 8), 2.5), 'gear'), (mn(rod(q, (57, 14, 7), (57, 27, 8), 2), rod(q, (62, 14, 7), (62, 27, 8), 2)), 'white')]
        S += [(limb(q, [(38, 25, 4), (30, 24 - p * 3, 6), (hx + 4, hy, 7)], 7, 6), 'meat'), (helm(q, (hx, hy, 8), 10.5), 'white'), (ball(q, (hx - .5, hy, 8), 9), 'pit')]
        S += [(mn(*[ball(q, (hx + x, hy + y, 8 + z), r) for x, y, z, r in ((-5, -2.5, 8, 2.1), (-.5, -1, 9.2, 1.5), (-8, 1, 5.5, 1.4), (-3.4, 2.4, 8.6, 1.1))]), 'hot'), (teeth(q, [(hx - 9 + k * 2.4, hy + 5, 13.5 + min(k, 3) * .8) for k in range(5)], 0, -1, 2 + p, 1), 'bone')]; return S
    return f
def dB(p):      # the jaw: the helmet has split in two and bites; it runs on arms
    def f(q):
        c = (40, 34, 0); g = .22 + p * .42; hin = (58, 34, 0); u = turn(q, hin, -g * -1); d = turn(q, hin, g * -1); S = []
        up = np.maximum(np.abs(ball(u, c, 21) + 1) - 1.3, u[..., 1] - 33); lo = np.maximum(np.abs(egg(d, (40, 35, 0), (19.5, 16, 18)) + 1) - 1.3, 35.5 - d[..., 1])
        S += [(up, 'white'), (lo, 'white'), (np.maximum(np.abs(ball(u, c, 21.8)) - .9, np.abs(u[..., 1] - 32) - 1.7), 'gear'), (np.maximum(np.abs(egg(d, (40, 35, 0), (20.4, 17, 19))) - .9, np.abs(d[..., 1] - 37) - 1.7), 'gear')]
        S += [(np.maximum(ball(u, c, 19), u[..., 1] - 31), 'meat'), (np.maximum(egg(d, (40, 35, 0), (17.6, 14, 16)), 38 - d[..., 1]), 'meat')]
        an = [2.95 - k * .3 for k in range(9)]; S += [(teeth(u, [(40 + 18.4 * cos(a), 31.5, 18.4 * sin(a)) for a in an], .05, 1, 5 + p * 1.5, 2), 'bone'), (teeth(d, [(40 + 17 * cos(a - .1), 38, 16 * sin(a - .1)) for a in an], .05, -1, 4 + p * 1.5, 1.8), 'bone')]
        S += [(limb(q, [(52, 38, 4), (36, 38 + p * 2, 10), (22 - p * 16, 39 + p * 3, 14), (17 - p * 16, 36 + p * 11, 14)], 4, 1.6), 'meat')]
        S += [(np.maximum(ball(u, (39.6, 33.4, .4), 21.3), egg(u, (32, 22, 17), (10, 5.5, 9))), 'glass'), (mn(ball(u, (29, 22.4, 17.8), 2.6), ball(u, (36, 21.4, 19), 2)), 'hot')]
        for i, (x, kx, ky, fx, z) in enumerate(((50, 66, 32, 74, 9), (46, 56, 44, 62, 15), (38, 30, 48, 27, 14), (52, 76, 40, 80, -8), (34, 17, 46, 9, 6))):
            if p and i in (2, 4): ky -= 8; fx -= 3
            S += [(limb(q, [(x, 46, z * .5), (kx, ky, z), (fx, 64 - (p * 9 if i == 4 else 0), z)], 4.2, 2.8), 'suit'), (ring(q, (fx + (kx - fx) * .16, 60.5 - (p * 9 if i == 4 else 0), z), 3, 1, 1), 'gear'), (egg(q, (fx, 65.5 - (p * 9 if i == 4 else 0), z), (4, 2.8, 3)), 'white'), (claw(q, (fx, 66 - (p * 9 if i == 4 else 0), z), 2.5, 3, 6, 1.3), 'white')]
        return S
    return f
def dC(p):      # the stalker: thin, tall, one arm grown into a blade
    def f(q):
        S = []; sh = (44 - p * 8, 24 + p * 5, 0); hp = (54, 42, 0); hd = (30 - p * 11, 13 + p * 8, 4)
        S += [(limb(q, [sh, (53 - p * 3, 30, 0), hp], 8, 5), 'suit'), (mn(*[limb(q, [(sh[0] - 4 + k * 3, sh[1] + 2 + k * 4, 8), (sh[0] + 1 + k * 3, sh[1] + 4 + k * 4, 8.4), (sh[0] + 6 + k * 2.6, sh[1] + 3 + k * 4, 6)], .9, .7) for k in range(4)]), 'bone')]
        S += [(limb(q, [hp, (42 - p * 6, 52, 6), (52 - p * 12, 60, 6), (47 - p * 14, 68, 6)], 5, 2), 'suit'), (limb(q, [hp, (63, 53, -5), (58 + p * 8, 61, -5), (64 + p * 8, 68, -5)], 4.6, 2), 'suit'), (mn(claw(q, (47 - p * 14, 68, 6), 3, 3, 8, 1.5, sp=.3), claw(q, (64 + p * 8, 68, -5), 3, 3, 7, 1.4, sp=.3)), 'bone')]
        bl = [(sh[0] - 2, sh[1], 9), (36 - p * 4, 42 - p * 26, 13), (24 - p * 6, 38 - p * 22, 14)]; tip = (6, 64, 12) if not p else (0, 50, 14)
        S += [(limb(q, bl, 4.2, 3), 'suit'), (ring(q, (bl[2][0] + 2, bl[2][1], 14), 3.4, 1.1, 0), 'gear'), (np.minimum(limb(q, [bl[2], (12 - p * 6, 44 - p * 14, 14), tip], 3.6, .4) + np.abs(q[..., 2] - 14) * .3, 99), 'bone'), (limb(q, [(bl[2][0] - 1, bl[2][1] + 2, 16.4), (12 - p * 6, 45 - p * 14, 16)], .9, .5), 'glass')]
        o = [(sh[0] + 5, sh[1] + 1, -8), (66, 34, -9), (70 - p * 4, 48 - p * 26, -8)]; S += [(limb(q, o, 3.6, 2.2), 'suit'), (egg(q, o[2], (3.4, 3.4, 3)), 'white'), (claw(q, o[2], 1.8 - p * 3, 4, 12, 1.4, sp=.3), 'bone')]
        S += [(limb(q, [(sh[0] - 1, sh[1] - 3, 1), (38 - p * 8, 15 + p * 5, 3), hd], 4.4, 4), 'meat'), (helm(q, hd, 9.2), 'white'), (ball(q, hd, 7.8), 'pit'), (ball(q, (hd[0] - 5, hd[1] - 1, hd[2] + 5.6), 2.8), 'hot'), (mn(*[limb(q, [(hd[0] - 6 + k * 2.6, hd[1] + 6, hd[2] + 5), (hd[0] - 7 + k * 2.4, hd[1] + 11 + k % 2 * 3, hd[2] + 5), (hd[0] - 10 + k * 3 - p * 3, hd[1] + 15 + k % 2 * 4, hd[2] + 5)], 1.3, .4) for k in range(4)]), 'meat')]
        return S
    return f
def dD(p):      # the crowd: all the copies that did not work, grown together
    def f(q):
        S = []; m = smin(egg(q, (44, 44, 0), (24, 19, 17)), egg(q, (42, 26, 0), (15, 13, 13)), 8); m += .5 * sin(q[..., 0] * .6) * sin(q[..., 1] * .55 + 1); S += [(m, 'suit'), (np.maximum(m - .9, -mn(*[ball(q, c, r) for c, r in (((38, 38, 16), 8), ((58, 42, 14), 6), ((30, 54, 13), 6))])*-1), 'meat')]
        hs = [((38, 14 - p * 3, 5), 9.5, 0), ((22, 31 - p * 2, 11), 8, 1), ((56, 23, 8), 7.5, 2), ((41, 38 + p, 17), 8.5, 3), ((64, 40, 8), 6.5, 4), ((25, 52, 13), 6.5, 5)]
        for c, r, k in hs:
            S += [(helm(q, c, r), 'white'), (ball(q, c, r * .86), 'pit' if k not in (1, 4) else 'glass')]
            if k in (0, 3): S += [(mn(ball(q, (c[0] - r * .55, c[1] - r * .1, c[2] + r * .72), r * .2), ball(q, (c[0] - r * .05, c[1] - r * .1, c[2] + r * .88), r * .2)), 'hot'), (teeth(q, [(c[0] - r * .75 + j * r * .3, c[1] + r * .42, c[2] + r * .7) for j in range(4)], 0, -1, r * (.14 + .1 * p), .9), 'bone')]
            elif k in (2, 5): S += [(ball(q, (c[0] - r * .35, c[1], c[2] + r * .8), r * .32), 'hot')]
        for a, b, d, r in (((24, 42, 10), (12, 40 - p * 14, 14), (6 - p * 2, 52 - p * 32, 14), 4), ((30, 58, 12), (18, 60, 14), (12, 67, 14), 4.2), ((44, 58, 12), (42, 63, 14), (38, 67, 14), 4.2), ((62, 54, 8), (72, 58, 8), (74, 67, 8), 4.2), ((58, 30, 0), (72, 24 - p * 4, 2), (78, 34 - p * 24, 2), 3.6), ((48, 16, -2), (58, 8, 0), (64, 14 - p * 9, 0), 3), ((34, 34, 14), (22, 42 - p * 4, 20), (16 - p * 6, 34, 21), 3)): S += [(limb(q, [a, b, d], r, r * .72), 'suit'), (egg(q, d, (r * .95, r * .8, r * .8)), 'white'), (claw(q, d, np.arctan2(d[1] - b[1], d[0] - b[0]), 3, 6.5, 1.3), 'white')]
        return S
    return f
def dE(p):      # the open suit: it stands as you do, and opens from neck to belt; the ribs are the teeth
    def f(q):
        S = []; w = 4.5 + p * 6; c = (42, 34, 0); b = smin(egg(q, c, (16 + p * 4, 19, 12)), egg(q, (43, 48, 0), (12, 8, 10)), 5); g = egg(q, (40, 35, 13), (w, 16, 13)); S += [(cut(b, g, 1), 'suit'), (egg(q, (41, 35, -1), (14 + p * 3, 16, 7)), 'meat'), (np.maximum(np.abs(g) - 1, np.abs(b) - 1.4), 'white')]
        S += [(teeth(q, [(40 - w * np.sqrt(max(.05, 1 - (y / 16) ** 2)) - .4, 35 + y, 12.4 - abs(y) * .24) for y in range(-13, 15, 4)], 1, .1, 3.4 + p * 3, 1.5), 'bone'), (teeth(q, [(40 + w * np.sqrt(max(.05, 1 - (y / 16) ** 2)) + .4, 37 + y, 11.6 - abs(y) * .24) for y in range(-13, 13, 4)], -1, .1, 3.4 + p * 3, 1.5), 'bone')]
        S += [(limb(q, [(37, 52, 3), (31, 60, 5), (32, 66, 5)], 6.5, 4.6), 'suit'), (limb(q, [(49, 52, 0), (56, 60, 0), (55, 66, 0)], 6.5, 4.6), 'suit'), (mn(box(q, (29, 67, 6), (7, 3, 5), 2), box(q, (53, 67, 1), (7, 3, 5), 2)), 'white')]
        hd = (50 + p * 5, 11 + p * 2, 0); S += [(limb(q, [(43, 20, 0), (48, 14, 0)], 5, 4), 'meat'), (helm(turn(q, hd, .75 + p * .3), hd, 10), 'white'), (ball(q, hd, 8.7), 'glass'), (mn(limb(q, [(hd[0] - 6, hd[1] - 6, 6), (hd[0] - 2, hd[1] - 2, 8.4), (hd[0] - 3, hd[1] + 3, 8.2)], .6, .5), rod(q, (hd[0] - 2, hd[1] - 2, 8.4), (hd[0] + 3, hd[1] - 4, 7.6), .5)), 'pit')]
        S += [(limb(q, [(29, 24, 4), (18 - p * 3, 34 - p * 14, 8), (17 - p * 11, 48 - p * 34, 9)], 5.6, 4), 'suit'), (limb(q, [(55, 24, 0), (67 + p * 2, 34 - p * 12, 2), (68 + p * 7, 48 - p * 34, 3)], 5.6, 4), 'suit')]
        for d, a in (((17 - p * 11, 49 - p * 36, 9), 1.8 + p * 2.6), ((68 + p * 7, 49 - p * 36, 3), 1.4 - p * 2.6)): S += [(egg(q, d, (4.6, 4.4, 4)), 'white'), (claw(q, d, a, 4, 11, 1.6), 'bone')]
        for k in range(4): a = 2.5 + k * .42; L = 13 + p * 17; S += [(limb(q, [(40, 30 + k * 4, 6), (40 + L * .5 * cos(a), 31 + k * 5 + L * .3 * sin(a), 17), (40 + L * cos(a + .3), 32 + k * 5 + L * .55 * sin(a + .5 * (k % 2)), 18)], 2, .5), 'meat')]
        S += [(mn(ball(q, (39.5, 27, 7), 2.8), ball(q, (42, 36, 7), 2), ball(q, (38.6, 42, 7), 1.6)), 'hot')]; return S
    return f
C = dict(A=('THE GIANT', dA), B=('THE JAW', dB), C=('THE STALKER', dC), D=('THE CROWD', dD), E=('THE OPEN SUIT', dE))
def job(a): k, p = a; return a, near(edge(tidy(render(C[k][1](p), W, H, R))), R)
if __name__ == '__main__':
    J = [(k, p) for k in C if k in (sys.argv[3] if len(sys.argv) > 3 else 'ABCDE') for p in (0, 1)]
    with ProcessPoolExecutor(10) as e: out = dict(e.map(job, J))
    np.save(sys.argv[1] + '.npy', out, allow_pickle=True); bg = Image.open(sys.argv[2]).convert('RGB'); ks = sorted({k for k, _ in J}); from PIL import ImageDraw, ImageFont
    Z = 4; o = Image.new('RGB', (len(ks) * (128 * Z + 10), 2 * (104 * Z + 8) + 34), (10, 10, 20)); d = ImageDraw.Draw(o); fo = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 24)
    for i, k in enumerate(ks):
        d.text((i * 522 + 8, 2), k + '   ' + C[k][0], font=fo, fill=(255, 230, 140))
        for p in (0, 1): b = bg.copy(); s = Image.fromarray(out[k, p]); b.paste(s, (43, 104 - F), s); o.paste(b.crop((0, 18, 128, 122)).resize((512, 416), 0), (i * 522, 34 + p * 424))
    o.save(sys.argv[1])
