#!/usr/bin/env python3
"""Leviathan: rounded, lit forms for the things you meet, the hooks and the stones. Worked four times too big and brought down, so the shading turns with the form. The edge is a dark tone of the thing itself, never black."""
from paint import *
K = 4; Lx, Ly, Lz = -.5, -.68, .54
class Sculpt:
    def __init__(s, w, h, seed=1): s.w, s.h = w, h; s.X, s.Y = [(v + .5) / K for v in grid(w * K, h * K)]; s.a = np.zeros((h * K, w * K, 3)); s.m = np.zeros((h * K, w * K), bool); s.seed = seed; s.spots = []
    def mask(s, fn): im = Image.new('L', (s.w * K, s.h * K)); fn(ImageDraw.Draw(im)); return np.array(im) > 127
    def lay(s, m, ramp, r=5, tex=0, rim='', shade=1, flat=0, grain=(5, 1)):
        """m a mask; ramp dark to light; r how round, in pixels; tex how rough; rim a cool light from behind on the lower right"""
        s.seed += 1; d = np.minimum(edt(np.pad(m, 1))[1:-1, 1:-1] / (r * K), 1); z = np.sqrt(1 - (1 - d) ** 2) * r * K * (1 - flat)
        if tex: z = z + (noise(s.w * K, s.h * K, s.seed, ((int(grain[0] * K), 1), (int(grain[1] * K) or 1, .45))) - .5) * tex * K
        gy, gx = np.gradient(blur(z, K * .45)); n = np.sqrt(gx * gx + gy * gy + 1); l = (-gx * Lx - gy * Ly + Lz) / n; v = (.12 + .8 * l).clip(0, 1) * shade; c = grad([(i / (len(ramp) - 1), q) for i, q in enumerate(ramp)], v)
        if rim: q = ((gx * -.75 + gy * -.4) / n - .42).clip(0, 1)[..., None] * 1.6; c = c * (1 - q.clip(0, .85)) + C(rim) * q.clip(0, .85)
        e = m & (edt(m) < K * .8); c[e] = c[e] * .45 + C(ramp[0]) * .3; s.a[m] = c[m]; s.m |= m; return s
    def poly(s, P, ramp, r=5, **k): return s.lay(s.mask(lambda d: d.polygon([(x * K, y * K) for x, y in P], fill=255)), ramp, r, **k)
    def ell(s, x, y, a, b, ramp, r=None, **k): return s.lay(((s.X - x) / a) ** 2 + ((s.Y - y) / b) ** 2 < 1, ramp, r or min(a, b), **k)
    def tube(s, P, r0, r1, ramp, **k):
        P = np.array(P, float); m = np.zeros_like(s.m)
        for i in range(len(P) - 1):
            a, b = P[i], P[i + 1]; ab = b - a; t = (((s.X - a[0]) * ab[0] + (s.Y - a[1]) * ab[1]) / max(ab @ ab, 1e-6)).clip(0, 1); q = (i + t) / (len(P) - 1); m |= np.hypot(s.X - a[0] - ab[0] * t, s.Y - a[1] - ab[1] * t) < r0 + (r1 - r0) * q
        return s.lay(m, ramp, max(r0, r1), **k)
    def paint(s, fn, c, k=1): m = s.mask(fn) & s.m; s.a[m] = s.a[m] * (1 - k) + C(c) * k; return s          # a mark on what is there already
    def dark(s, m, k): s.a[m & s.m] *= k; return s
    def light(s, x, y, r, c, k): s.spots.append((x, y, r, c, k)); return s
    def dot(s, x, y, c): s.spots.append((x, y, 0, c, 1)); return s
    def done(s, cut=.5):
        cov = s.m.reshape(s.h, K, s.w, K).mean((1, 3)); a = (s.a * s.m[..., None]).reshape(s.h, K, s.w, K, 3).mean((1, 3)) / np.maximum(cov, .01)[..., None]; m = cov > cut; X, Y = grid(s.w, s.h)
        for x, y, r, c, k in s.spots:
            if r: a += (np.exp(-((X - x) ** 2 + (Y - y) ** 2) / (r * r)) * k)[..., None] * C(c)
            elif 0 <= int(y) < s.h and 0 <= int(x) < s.w: a[int(y), int(x)] = C(c); m[int(y), int(x)] = True
        return a.clip(0, 255), m
BRONZE = ['2a1420', '6a3c24', 'b0742c', 'e8b84c', 'fff0a8']; BONE = ['3c3040', '8c7468', 'd0b898', 'f8ecd0']; BLUE = ['101c40', '1e4478', '3c80b0', '7cc4dc', 'd8fcff']; WOOD = ['24121c', '5c3028', '94583c', 'cc8c58', 'f4c890']; STONE = ['20222e', '474c5c', '7c828e', 'b4b8b8', 'ece8d8']; MOSS = ['143830', '2c7048', '68b058', 'c8f090']; IRON = ['1c1a2c', '4a4a68', '8c90b0', 'd8dcf4', 'ffffff']; GOLD = ['3a1c20', '8c5420', 'd89830', 'ffd868', 'fffbd0']
def ripples(s, c='c8f0f0', y=37.4, x0=1, x1=39, seed=0):
    R = random.Random(seed)
    for x in range(x0, x1):
        if R.random() < .74: s.dot(x, y + .8 * math.sin(x * .7), c if R.random() < .5 else '70b8c8')
    return s
def bell():
    s = Sculpt(40, 40, 3); s.tube(curve([(5, 39), (6, 26), (12, 12), (21, 4)]), 1.9, 1.1, BONE).tube(curve([(35, 39), (34, 26), (28, 12), (19, 4)]), 1.9, 1.1, BONE); s.tube([(12, 8), (28, 8)], 1.3, 1.3, WOOD); s.tube([(20, 7), (20, 12)], 1, 1, WOOD); s.ell(20, 32.6, 2.6, 2.8, BRONZE)
    s.poly(curve([(8.4, 31), (11.4, 27), (12.6, 18), (15.6, 12.4), (20, 11), (24.4, 12.4), (27.4, 18), (28.6, 27), (31.6, 31), (20, 32.6), (8.4, 31)], 8), BRONZE, 9, rim='58d8d0')
    s.paint(lambda d: d.line([(x * K, y * K) for x, y in curve([(12, 25.6), (20, 27.4), (28, 25.6)])], fill=255, width=3), '5a2c20', .75); s.paint(lambda d: d.line([(x * K, y * K) for x, y in curve([(13.4, 17), (20, 18.6), (26.6, 17)])], fill=255, width=3), '5a2c20', .7)
    [s.paint(lambda d, x=x, y=y: d.ellipse([(x - .8) * K, (y - .8) * K, (x + .8) * K, (y + .8) * K], fill=255), 'fff4b0', .9) for x, y in ((15, 21.6), (20, 22.6), (25, 21.6))]
    s.tube(curve([(13, 13), (11.6, 17), (12.6, 20)]), .8, .5, MOSS); s.ell(6, 38, 5, 2.4, MOSS, tex=1).ell(34, 38, 5, 2.4, MOSS, tex=1); return ripples(s, seed=1).done()
def calf():
    s = Sculpt(40, 40, 5); s.tube(curve([(12, 27), (6, 24), (4.6, 17)]), 3.8, 1.5, BLUE, rim='8cf0f0'); s.poly(curve([(4.8, 18), (1, 15), (.6, 10), (4.4, 12.6), (6, 15.4), (8.4, 12), (12.4, 11), (10.6, 15.6), (6.4, 18.4), (4.8, 18)]), BLUE, 2.5)
    s.poly(curve([(8, 25), (13, 18), (22, 14.6), (31, 16), (37, 21), (38.6, 26), (35.6, 31), (26, 34), (15, 32.6), (8, 25)], 8), BLUE, 8, rim='78d8e8', tex=.25)
    b = s.mask(lambda d: d.polygon([(x * K, y * K) for x, y in curve([(16, 31), (24, 29.4), (31, 28.6), (38.2, 26), (36, 31), (26, 34), (16, 32.6)])], fill=255)) & s.m; s.lay(b, ['5a7a98', '98c0cc', 'd8ecdc', 'fffcec'], 4)
    [s.paint(lambda d, P=P: d.line([(x * K, y * K) for x, y in curve(P)], fill=255, width=2), '6894a8', .8) for P in ([(19, 32.8), (27, 31.4), (35.4, 29.6)], [(18, 31.6), (26, 30.2), (36, 27.8)])]
    s.poly(curve([(21, 29), (17, 34), (18.6, 37.6), (23, 35), (25.4, 30.4), (21, 29)]), BLUE, 2.5, rim='78d8e8'); s.paint(lambda d: d.line([(x * K, y * K) for x, y in curve([(38, 25.4), (34, 27.6), (29.6, 26.6)])], fill=255, width=2), '0c1c3c', .9)
    s.ell(31.6, 23.6, 1.7, 1.7, ['081024', '081024', '0c1830'], 2); s.dot(31, 22.6, 'ffffff'); s.dot(30, 25.4, 'f8a8b0'); s.dot(29, 25.6, 'c890b0')
    s.ell(22, 15.6, 6.6, 2.4, MOSS, tex=1.2); s.tube([(20.4, 15), (20, 11)], .7, .6, WOOD); s.ell(20, 9, 3, 2.7, ['1c5040', '3c9058', '90d868', 'e8ffa8'], tex=.7); s.ell(25, 13, 1.6, 1.4, ['8c3c60', 'e080a0', 'ffd8e0']); [s.dot(x, y, 'e0ffff') for x, y in ((35, 9), (34, 7), (36, 6), (33, 5), (37, 8), (35, 12), (35, 14))]
    return ripples(s, y=35.6, seed=4).done()
def lamps():
    s = Sculpt(40, 40, 9)
    for x, y, r, d in ((30, 12, 6, 1), (9, 19, 5.4, 0), (20.5, 16, 9, 1)):
        for i in range(5): q = x + (i - 2) * r * .36; s.tube(curve([(q, y + r * .4), (q + (1.3 if (i + d) % 2 else -1.3), y + r * 1.05), (q - (1 if (i + d) % 2 else -1), y + r * 1.7), (q + (.8 if i % 2 else -.8), y + r * (2.2 + .2 * (i % 2)))]), r * .15, .35, ['4a1c58', 'a04890', 'f090c0', 'ffd8e8'])
        P = [(x - r, y + r * .5)] + [(x - r * math.cos(t), y - r * .86 * math.sin(t)) for t in np.linspace(.1, math.pi - .1, 14)] + [(x + r, y + r * .5), (x + r * .62, y + r * .28), (x + r * .3, y + r * .56), (x, y + r * .3), (x - r * .3, y + r * .56), (x - r * .62, y + r * .28)]; s.poly(P, ['58206c', 'b04898', 'f088b8', 'ffc8d8', 'fff8f0'], r * .85, rim='a0f0ff'); s.light(x, y - r * .1, r * .62, 'a07050', .6); s.dot(x - r * .42, y - r * .42, 'ffffff')
    [s.dot(x, y, c) for x, y, c in ((4, 7, 'ffd0f0'), (37, 25, 'a0f0ff'), (14, 5, 'a0f0ff'), (2, 33, 'ff98d0'), (35, 36, 'ffd0f0'), (12, 36, 'a0f0ff'))]; return s.done(.4)
def menhir():
    s = Sculpt(40, 40, 12); s.poly(curve([(8, 38), (9.4, 26), (11, 13), (15, 5.4), (21, 3), (26.4, 7), (29.4, 17), (31.6, 38), (8, 38)], 5), STONE, 7, tex=1.4, rim='60c8d8')
    sp = [(19.6 + (1 + t * .92) * math.cos(t * 1.25), 14.6 + (1 + t * .92) * .95 * math.sin(t * 1.25)) for t in np.linspace(0, 6.4, 44)]; marks = [sp, [(14.4, 24.6), (17.4, 27), (20.4, 24.6), (23.4, 27), (26, 24.8)], [(14, 30.4), (26.6, 30.4)], [(16.6, 33.2), (18.6, 33.2)], [(21.4, 33.2), (24, 33.2)]]
    for P in marks: s.paint(lambda d: d.line([(x * K + 2, y * K + 3) for x, y in P], fill=255, width=6), 'f0f0e0', .45); s.paint(lambda d: d.line([(x * K, y * K) for x, y in P], fill=255, width=5), '1c7c84', 1); s.paint(lambda d: d.line([(x * K, y * K) for x, y in P], fill=255, width=3), '78fff0', .95)
    s.light(19.6, 14.6, 8, '105048', .7); s.ell(12, 36.6, 6, 3, MOSS, tex=1.4).ell(28.6, 37.2, 6, 2.6, MOSS, tex=1.4).ell(24.6, 6.4, 3.4, 1.7, MOSS, tex=.8); s.tube(curve([(10.6, 35), (11.6, 29), (10.8, 24)]), 1, .6, MOSS); [s.dot(x, y, c) for x, y, c in ((9, 34, 'ffd0e0'), (31, 35, 'fff0a0'), (14, 36, 'fff0a0'))]; return s.done()
def teeth():
    s = Sculpt(40, 40, 20)
    def rock(x, w, h, l, sh=1): s.poly([(x - w, 38), (x - w * .9, 38 - h * .42), (x - w * .5 + l * .5, 38 - h * .72), (x + l, 38 - h), (x + w * .42 + l * .7, 38 - h * .74), (x + w * .74, 38 - h * .36), (x + w, 38)], ['1c1c34', '44445e', '80809a', 'bcb8c4', 'f4ece4'], 4, tex=1.7, rim='68b8d8', shade=sh)
    rock(13, 5, 17, 1.4, .72); rock(27, 5, 20, -1.6, .72); rock(6.4, 5.6, 25, 2, .95); rock(33.4, 5.8, 31, -3, 1); rock(20, 5.4, 12, .6, .95); s.poly([(17.4, 27), (22.4, 26.4), (21.8, 29.6), (18, 30)], GOLD, 1.6); [s.dot(x, y, c) for x, y, c in ((17, 25, 'fffbd0'), (22, 25, 'ffffff'), (20, 24, 'ffe890'), (24, 27, 'b0f8ff'))]
    s.poly(curve([(0, 39.4), (2, 35.6), (7, 34.6), (12, 36.4), (17, 34.4), (22, 36), (28, 34.2), (34, 35.8), (38, 34.6), (40, 39.4)]), ['3c80a0', '90d0dc', 'e8fcfc', 'ffffff'], 2.4, tex=1.1); [s.dot(x, y, 'e8ffff') for x, y in ((11, 29), (13, 32), (26, 30), (28, 27), (1, 30), (39, 28))]; return s.done()
def chest():
    s = Sculpt(40, 40, 30); s.ell(20, 37.4, 19, 2.8, ['6a4838', 'b88c60', 'e8cc90', 'fff0c0'], tex=.7); s.poly(curve([(5, 19), (6, 11), (13, 5), (27, 4.4), (34.6, 9.6), (35.4, 18), (20, 17), (5, 19)], 6), WOOD, 6, tex=.35)
    s.poly([(5, 19), (35, 18.4), (34, 23), (6, 23.4)], ['0c0814', '180c1c', '241430'], 3); [s.ell(x, y, r, r, c) for x, y, r, c in ((10, 21.6, 2.2, GOLD), (14.4, 20.4, 2.4, GOLD), (19, 21.4, 2.4, ['50586c', 'a8b8cc', 'f0f4fc', 'ffffff']), (23.6, 20.2, 2.4, GOLD), (28, 21.4, 2.3, GOLD), (31.4, 21.8, 1.8, ['5c1c40', 'd04070', 'ff98a8', 'ffffff']))]
    s.poly([(5.6, 23), (34.4, 22.6), (33, 36.4), (7, 36.8)], WOOD, 4, tex=.35); [s.paint(lambda d, y=y: d.line([(6 * K, y * K), (34 * K, (y - .3) * K)], fill=255, width=2), '3c1c1c', .7) for y in (27.6, 32)]; s.poly([(9, 23), (12, 23), (12, 36.8), (9.6, 36.8)], GOLD, 1.6).poly([(28, 22.8), (31, 22.8), (30.4, 36.6), (28, 36.6)], GOLD, 1.6); s.poly(curve([(9.6, 18), (10, 10), (14, 5.4), (16.6, 5), (13, 10), (12.4, 18)]), GOLD, 1.6).poly(curve([(28, 17.6), (27.4, 9), (24.6, 4.8), (27.4, 4.6), (30.8, 9), (31.2, 17.6)]), GOLD, 1.6)
    s.ell(20, 25.4, 2.8, 3, GOLD); s.paint(lambda d: d.ellipse([19.3 * K, 24.4 * K, 20.9 * K, 26.8 * K], fill=255), '2c1018', 1); [s.ell(x, y, 1.5, 1.4, c) for x, y, c in ((5, 36.6, GOLD), (36, 36, GOLD), (33, 37.8, ['50586c', 'a8b8cc', 'f0f4fc', 'ffffff']))]; [s.dot(x, y, 'ffffff') for x, y in ((14, 18), (24, 17), (31, 19))]; return s.done()
def wreck():
    s = Sculpt(40, 40, 40); s.tube([(18, 26), (14, 3)], 1.3, .8, WOOD); s.tube([(6, 11), (23, 7)], .9, .7, WOOD); s.tube([(31, 22), (35, 10)], 1, .6, WOOD); s.poly(curve([(7, 11.6), (14.6, 9.6), (19, 9), (18, 14), (20.4, 19), (16, 17.6), (14.6, 21.6), (12.4, 17), (8.6, 20), (9.4, 15), (7, 11.6)], 4), ['584c5c', '9c8c88', 'd8c8b0', 'fff4d8'], 3, tex=1.2)
    s.poly(curve([(1.4, 23), (9, 26), (20, 25.4), (31, 21.6), (38.4, 17), (36, 27), (31.6, 34.6), (24, 38), (9, 38), (4, 32), (1.4, 23)], 6), WOOD, 7, tex=.6, rim='58b0c8'); [s.paint(lambda d, o=o: d.line([(x * K, (y + o) * K) for x, y in curve([(2.4, 25), (9, 28), (20, 27.6), (31, 23.8), (37.4, 20)])], fill=255, width=2), '381a1c', .75) for o in (1.6, 5, 8.4)]
    s.poly([(19, 29.4), (22, 27.6), (25.6, 28.6), (28, 30), (26.4, 33.6), (23.4, 35), (20, 33.8), (20.6, 31.6)], ['08060e', '100a16', '1c1220'], 3); s.dot(22, 31, 'ffe070'); s.dot(25, 31, 'ffe070'); s.ell(7, 34, 4, 2.6, MOSS, tex=1).ell(33, 27, 2.6, 3, MOSS, tex=1); [s.ell(x, y, 1, 1, ['6a5868', 'd8c8c8', 'ffffff']) for x, y in ((12, 33.6), (14.4, 35), (10.8, 36))]; return ripples(s, y=38, seed=6).done()
def hook(gold):
    s = Sculpt(18, 22, 50 + gold); R = ['4a2018', 'a86428', 'ffd460', 'fff6b8', 'ffffff'] if gold else IRON; s.ell(8.4, 3.4, 2, 2, ['140c20', '1c1028', '241430'], 1); s.tube(curve([(8.4, 5.4), (8.2, 11), (8.6, 16), (11.4, 19.4), (14.8, 18), (15.6, 14)]), 1.75, 1.3, R, rim='ff9050'); s.poly([(15.6, 8.4), (17.8, 14.6), (15.6, 14), (12.4, 15.6)], R, 1.6)
    s.lay((np.hypot(s.X - 8.4, s.Y - 3.4) < 3.3) & (np.hypot(s.X - 8.4, s.Y - 3.4) > 1.2), R, 1.1); s.tube([(5.6, 7.6), (11.2, 7.6)], .9, .9, ['4a1810', 'a83820', 'ff8040', 'ffd080']); return s.done(.42)
def boulder(kind, seed):
    s = Sculpt(18, 22, seed); R = ['24222e', '565466', '8e8c96', 'c8c4bc', 'f8f0dc']
    if kind == 0: s.poly([(1, 21.4), (2.4, 13), (5.6, 7.4), (9.4, 3.4), (12.6, 6.6), (15.4, 12.6), (17, 21.4)], R, 5, tex=1.1, grain=(4, 1)); s.lay(s.mask(lambda d: d.polygon([(x * K, y * K) for x, y in [(4.6, 9.4), (9.4, 3.2), (14, 9.2), (12, 8.6), (10.6, 11), (8.6, 9), (6.6, 10.8)]], fill=255)), ['90a8cc', 'd0e4f8', 'ffffff', 'ffffff'], 2)
    else: s.poly([(9, 21.4), (9.6, 13), (13, 8.4), (16.4, 13), (17.4, 21.4)], R, 4, tex=1, shade=.8, grain=(4, 1)); s.poly([(.8, 21.4), (2, 12), (6.4, 5), (10, 9.4), (12.4, 21.4)], R, 4, tex=1.1, grain=(4, 1)); s.lay(s.mask(lambda d: d.polygon([(x * K, y * K) for x, y in [(3.6, 9.6), (6.4, 4.8), (9.8, 9.4), (8, 9), (6.6, 11.4), (5.4, 9.2)]], fill=255)), ['90a8cc', 'd0e4f8', 'ffffff', 'ffffff'], 2)
    s.ell(4, 20.8, 3, 1.4, MOSS, tex=.6); return s.done()
def barnacles(kind, seed):
    s = Sculpt(18, 22, seed); R = ['3a2434', '80606c', 'bca09c', 'e8d4c4', 'fff8ec']
    for x, y, w, h in ([(5.2, 13.6, 3.6, 8), (13, 12.6, 3.6, 8.6), (9, 21, 5.4, 9.6), (3.4, 21.2, 2.9, 5.2), (15, 21.2, 2.7, 5)] if kind else [(9.4, 21.2, 7.6, 16), (3.8, 21.2, 3.2, 7), (14.6, 21.2, 3, 8)]):
        s.poly(curve([(x - w, y), (x - w * .72, y - h * .5), (x - w * .46, y - h), (x + w * .46, y - h), (x + w * .72, y - h * .5), (x + w, y), (x - w, y)], 4), R, w * .8)
        [s.paint(lambda d, q=q: d.line([((x + w * .4 * q) * K, (y - h) * K), ((x + w * .86 * q) * K, y * K)], fill=255, width=2), '5a3c4c', .55) for q in (-.55, 0, .55)]; s.ell(x, y - h, w * .5, w * .24, ['140a18', '241024', '34182c'], 1); s.dot(x, y - h, 'ff9870')
    return s.done()
CORAL = {'rose': ['4a1038', '981c54', 'e04c80', 'ff98a8', 'ffe0d0'], 'amber': ['48201c', '9c4818', 'e08c30', 'ffc868', 'fff4c0'], 'violet': ['2c1458', '5c2c98', '9858d0', 'd49cf4', 'fce4ff']}
def coral(seed, col):
    R = random.Random(seed); s = Sculpt(18, 22, seed); P = CORAL[col]; s.ell(9, 20.4, 6.4, 1.8, P, tex=.5)
    for x, y, b in ((3.6, 8.6, -.6), (14.6, 7.6, .6), (6.6, 4.4, -.2), (11.6, 3.4, .3), (9, 8.6, 0)):
        y += R.uniform(-.8, .8); s.tube(curve([(9 + (x - 9) * .3, 20.4), (9 + (x - 9) * .8, 14.4), (x, y)]), 1.9, 1.35, P, tex=.25); s.tube([(x + b * .6, y + 5), (x + (2.4 if b > 0 else -2.4 if b < 0 else 1.8), y + 2.6)], 1.1, .9, P); s.dot(x - .4, y - .5, P[4])
    return s.done(.42)
def fan(col):
    s = Sculpt(18, 22, 3); P = CORAL[col]; s.tube([(9, 21.4), (9, 14)], 1.5, 1.2, P); s.poly(curve([(9, 18.4), (4, 15), (.8, 10), (1.6, 5.4), (4.4, 4.6), (6, 1.8), (9, 2.6), (12, 1.6), (13.8, 4.4), (16.6, 5.6), (17.1, 10), (14, 15), (9, 18.4)], 6), P, 6.5, tex=.3)
    for x, y in ((9, 2.4), (4.8, 4.6), (13.2, 4.6), (2.4, 9), (15.6, 9), (3.6, 13.6), (14.4, 13.6)): s.paint(lambda d: d.line([(9 * K, 17 * K), ((9 + (x - 9) * .6) * K, (y + 4) * K), (x * K, y * K)], fill=255, width=3, joint='curve'), P[0], .75)
    return s.done()
def tree(cols, seed):
    R = random.Random(seed); s = Sculpt(18, 22, seed); s.tube(curve([(9, 21.6), (8.6, 17), (9.2, 11)]), 1.7, 1.1, WOOD); s.tube([(9, 15.6), (12.4, 11.6)], .8, .6, WOOD); s.ell(9, 21, 4.4, 1, MOSS)
    for x, y, r, k in ((4.4, 11, 3.6, .8), (13.8, 11, 3.6, .74), (9, 11.6, 3.8, .8), (5.6, 7, 3.9, .96), (12.6, 7, 3.9, .9), (9, 4.8, 4.2, 1.06)): s.ell(x, y, r, r * .88, cols, tex=1.1, grain=(3, 1), shade=k)
    [s.dot(R.uniform(3, 15), R.uniform(3, 12), cols[-1]) for _ in range(5)]; return s.done()
def crystal(cols, P):
    s = Sculpt(18, 22, 8)
    for x, w, h, l in P:
        t = (x + l, 21.4 - h); a, b, c, d = (x - w, 21.4), (x - w + l * .7, 21.4 - h * .74), (x + w + l * .7, 21.4 - h * .68), (x + w, 21.4); m = x - w * .12
        for Q, i in (([a, b, t, (m + l * .7, 21.4 - h * .62), (m, 21.4)], 3), ([(m, 21.4), (m + l * .7, 21.4 - h * .62), t, c, d], 1)):
            k = s.mask(lambda e: e.polygon([(u * K, v * K) for u, v in Q], fill=255)); s.a[k] = grad([(0, cols[i + 1]), (1, cols[i - 1 if i > 1 else 0])], ((s.Y - 21.4 + h) / h).clip(0, 1))[k]; s.m |= k
        s.paint(lambda e: e.line([(u * K, v * K) for u, v in (b, t, (m + l * .7, 21.4 - h * .62), (m, 21.4))], fill=255, width=2), cols[4], .8); s.dot(x + l, 21.8 - h, 'ffffff')
    return s.done()
def anemone(cols, tip):
    s = Sculpt(18, 22, 5); s.poly(curve([(3.6, 21.6), (5, 17), (4.4, 13), (13.6, 13), (13, 17), (14.4, 21.6), (3.6, 21.6)], 4), cols, 4.5); s.ell(9, 13, 5, 1.7, cols[:3], 2)
    for i, (x, y) in enumerate(((2, 9), (16, 9), (4.8, 5.4), (13.2, 5.4), (7.4, 8.6), (10.8, 8.4), (9, 3.6))): s.tube(curve([(6 + i % 5 * 1.5, 14), (x * .8 + 1.8, 11), (x, y)]), 1.15, .85, cols); s.ell(x, y - .4, 1.25, 1.2, tip)
    return s.done(.42)
def pot():
    s = Sculpt(18, 22, 6); [s.ell(x, y, 2.9, 2.3, ['4a1420', 'a83828', 'f07848', 'ffc090']) for x, y in ((6, 6.6), (12, 6.2), (9, 5.4))]; s.poly(curve([(2, 8.4), (16, 8.4), (15.6, 21.4), (2.4, 21.4), (2, 8.4)], 3), ['0c0a18', '181022', '281830'], 4)
    [s.tube([(x, 8.6), (x + (9 - x) * .06, 21)], .9, .9, WOOD) for x in (3, 6, 9, 12, 15)]; [s.tube([(2, y), (16, y)], .95, .95, ['3a2418', '8c6438', 'd8b070', 'fff0b8']) for y in (8.6, 14.6, 20.6)]; s.dot(2, 6, 'ffc090'); s.dot(16, 5, 'ffc090'); return s.done()
# ------------------------------------------------------------ big words, in the lettering of the title
GLYPH = dict(A=(.8, [[(0, 1), (.4, 0), (.8, 1)], [(.17, .66), (.63, .66)]]), B=(.6, [[(0, 0), (0, 1), (.4, 1), (.62, .8), (.42, .5), (0, .5)], [(.38, .5), (.56, .25), (.36, 0), (0, 0)]]), C=(.66, [[(.66, .1), (.4, 0), (.1, .16), (0, .5), (.1, .84), (.4, 1), (.66, .9)]]), D=(.68, [[(0, 0), (0, 1), (.34, 1), (.62, .8), (.68, .5), (.62, .2), (.34, 0), (0, 0)]]), E=(.52, [[(.52, 0), (0, 0), (0, 1), (.52, 1)], [(0, .5), (.42, .5)]]), F=(.52, [[(.52, 0), (0, 0), (0, 1)], [(0, .5), (.42, .5)]]), G=(.7, [[(.66, .12), (.4, 0), (.1, .16), (0, .5), (.1, .84), (.4, 1), (.68, .88), (.68, .56), (.42, .56)]]), H=(.62, [[(0, 0), (0, 1)], [(.62, 0), (.62, 1)], [(0, .5), (.62, .5)]]), I=(0, [[(0, 0), (0, 1)]]), K=(.6, [[(0, 0), (0, 1)], [(.58, 0), (.04, .54), (.6, 1)]]), L=(.5, [[(0, 0), (0, 1), (.5, 1)]]), M=(.8, [[(0, 1), (0, 0), (.4, .62), (.8, 0), (.8, 1)]]),
    N=(.64, [[(0, 1), (0, 0), (.64, 1), (.64, 0)]]), O=(.74, [[(.37, 0), (.08, .16), (0, .5), (.08, .84), (.37, 1), (.66, .84), (.74, .5), (.66, .16), (.37, 0)]]), P=(.56, [[(0, 1), (0, 0), (.36, 0), (.58, .27), (.36, .55), (0, .55)]]), Q=(.74, [[(.37, 0), (.08, .16), (0, .5), (.08, .84), (.37, 1), (.66, .84), (.74, .5), (.66, .16), (.37, 0)], [(.46, .7), (.76, 1.04)]]), R=(.58, [[(0, 1), (0, 0), (.36, 0), (.58, .27), (.36, .53), (0, .53)], [(.3, .53), (.6, 1)]]), S=(.56, [[(.56, .1), (.3, 0), (.04, .1), (.04, .38), (.52, .6), (.54, .88), (.28, 1), (0, .9)]]), T=(.64, [[(0, 0), (.64, 0)], [(.32, 0), (.32, 1)]]), U=(.64, [[(0, 0), (0, .7), (.14, .96), (.32, 1), (.5, .96), (.64, .7), (.64, 0)]]), V=(.72, [[(0, 0), (.36, 1), (.72, 0)]]), W=(1, [[(0, 0), (.24, 1), (.5, .34), (.76, 1), (1, 0)]]), Y=(.68, [[(0, 0), (.34, .5), (.68, 0)], [(.34, .5), (.34, 1)]]))
def word(txt, cw, ch, cap, cold=0):
    t = cap * .235; gap = cap * .27; sp = cap * .44; k = 8; wd = sum(sp if c == ' ' else GLYPH[c][0] * cap * .86 + t + gap for c in txt) - gap; x = (cw - wd) / 2 + t / 2; y0 = (ch - cap - 1) / 2; im = Image.new('L', (cw * k, ch * k)); d = ImageDraw.Draw(im)
    for c in txt:
        if c == ' ': x += sp; continue
        w, S = GLYPH[c]
        for s in S:
            p = [((x + a * cap * .86) * k, (y0 + t / 2 + b * (cap - t)) * k) for a, b in s]; d.line(p, fill=255, width=int(t * k), joint='curve'); [d.ellipse([a - t * k / 2, b - t * k / 2, a + t * k / 2, b + t * k / 2], fill=255) for a, b in p]
        x += w * cap * .86 + t + gap
    m = np.array(im.resize((cw, ch), Image.BOX)) > 118; Y = grid(cw, ch)[1] - y0; a = grad([(0, 'f4fcff'), (cap * .45, 'a8dcf4'), (cap, '4878c8')] if cold else [(0, 'fffbe0'), (cap * .35, 'ffe08a'), (cap * .65, 'ff9a5a'), (cap, 'd84a6a')], Y); p = np.pad(m, 1); a[m & ~p[:-2, 1:-1]] = C('ffffff'); o = np.zeros_like(m)
    for i in (-1, 0, 1):
        for j in (-1, 0, 1, 2): o |= np.roll(np.roll(m, i, 1), j, 0)
    a[o & ~m] = C('180c34'); return a, o | m
WORDS = [('THE HOOKS', 0), ('TEMPER', 0), ('ITS BACK MOVES', 0), ('RED SQUARES', 0), ('YOUR TURN', 0), ('LB AND RB', 0), ('GONE UNDER', 1), ('THE SEA IS WIDE', 1), ('ALL ABOARD', 0), ('STORM OVER', 0), ('BEATEN OFF', 0), ('A RELIC', 0), ('FIRST WATERS', 0), ('DEEP WATERS', 1), ('LAST WATERS', 0)]
def words():
    R = [word(t, 128, 24, 18) for t in ('FREE', 'LAND')] + [word(t, 128, 15, 10 if len(t) < 14 else 9, c) for t, c in WORDS]; save(np.vstack([r[0] for r in R]), 'words', np.vstack([r[1] for r in R]).astype(float), dither=False, colours=15)
if __name__ == '__main__': words()
