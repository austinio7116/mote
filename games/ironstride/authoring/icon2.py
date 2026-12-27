"""Ironstride's launcher pictures, 60 x 60, no lettering: the game's mechs, lit and drawn large, then brought down. icon2.py OUTDIR writes A..D and a sheet; icon2.py use A puts one in icon.png"""
import os, sys, numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage as nd
H = os.path.dirname(os.path.abspath(__file__)); A = H + '/../assets/'; K = 8; N = 60 * K
CH = dict(behemoth=dict(hipx=1.95, lt=3.0, ls=3.2, footh=.8, waist=.95, sh=(4.3, 2.6, 0)), colossus=dict(hipx=1.75, lt=2.8, ls=3.0, footh=.7, waist=.9, sh=(3.8, 2.25, 0)), warden=dict(hipx=1.35, lt=2.6, ls=2.8, footh=.55, waist=.75, sh=(3.05, 2.0, 0)))
def rot(ax, a): c, s = np.cos(a), np.sin(a); return np.array({'x': [[1, 0, 0], [0, c, -s], [0, s, c]], 'y': [[c, 0, s], [0, 1, 0], [-s, 0, c]], 'z': [[c, -s, 0], [s, c, 0], [0, 0, 1]]}[ax])
def load(n):
    V = []; F = []; m = ''; k = 0
    for l in open(A + n + '.obj').readlines() + ['next'] + (open(A + n + '_d.obj').readlines() if os.path.exists(A + n + '_d.obj') else []):      # the body, then its small parts
        w = l.split()
        if l == 'next': k = len(V); continue
        if not w: continue
        if w[0] == 'v': V.append([float(x) for x in w[1:4]])
        elif w[0] == 'usemtl': m = w[1]
        elif w[0] == 'f': q = [int(x.split('/')[0]) - 1 + k for x in w[1:]]; F += [(q[0], q[i], q[i + 1], m) for i in range(1, len(q) - 1)]
    return np.array(V), F
def mech(n, arm=(.0, .0), step=.5, twist=0., guns=(None, None), hand=(0, -1.7, 1.6)):
    c = CH[n]; T = []; hy = c['lt'] + c['ls'] + c['footh'] - .25; add = lambda name, R, t: T.append((*load(name), R, np.array(t, float))); I = np.eye(3); add(n + '_pelvis', I, (0, hy, 0)); Rt = rot('y', twist); w = np.array((0, hy + c['waist'], 0)); add(n + '_torso', Rt, w)
    for s, a, side, g in ((-1, arm[0], '_arm_l', guns[0]), (1, arm[1], '_arm_r', guns[1])):
        R = Rt @ rot('x', -a); o = w + Rt @ np.array((s * c['sh'][0], c['sh'][1], c['sh'][2])); add(n + side, R, o)
        if g: add('wp_' + g, R, o + R @ np.array(hand))
    for s, a in ((-1, step), (1, -step)):
        R = rot('x', -a); h = np.array((s * c['hipx'], hy, 0)); k = h + R @ np.array((0, -c['lt'], 0)); b = -a * .3 + .32; R2 = rot('x', b); f = k + R2 @ np.array((0, -c['ls'], 0)); add(n + '_thigh', R, h); add(n + '_shin', R2, k); add(n + '_foot', I, f)
    return T
def draw(T, eye, at, fov, hull, sun, sunc, sky, glass, glow, rim, acc=(236, 236, 240)):
    """a plain scan of every triangle, with a depth picture; returns colour and cover"""
    z = np.array(at, float) - eye; z /= np.linalg.norm(z); x = np.cross((0, 1, 0), z); x /= np.linalg.norm(x); y = np.cross(z, x); M = np.array((x, y, z)); f = N / 2 / np.tan(fov / 2)
    col = np.zeros((N, N, 3)); dep = np.full((N, N), 1e9); lum = np.zeros((N, N), bool); sun = np.array(sun, float); sun /= np.linalg.norm(sun)
    B = dict(hull=hull, hul2=tuple(v * .68 for v in hull), trim=(82, 90, 106), metal=(56, 60, 74), steel=(150, 160, 178), acc=acc, glass=glass, glow=glow)
    for V, F, R, t in T:
        P = V @ R.T + t; C = (P - eye) @ M.T; mid = None; cen = P.mean(0)
        for a, b, c, m in F:
            q = C[[a, b, c]]
            if q[:, 2].min() < .2: continue
            n = np.cross(P[b] - P[a], P[c] - P[a]); L = np.linalg.norm(n)
            if L < 1e-9: continue
            n /= L; vw = eye - P[a]; vw = vw / np.linalg.norm(vw)
            if n @ vw < 0: n = -n
            sx = N / 2 + q[:, 0] / q[:, 2] * f; sy = N / 2 - q[:, 1] / q[:, 2] * f; x0, x1 = int(max(0, sx.min())), int(min(N - 1, sx.max()) + 1); y0, y1 = int(max(0, sy.min())), int(min(N - 1, sy.max()) + 1)
            if x0 >= x1 or y0 >= y1: continue
            D = (sy[1] - sy[2]) * (sx[0] - sx[2]) + (sx[2] - sx[1]) * (sy[0] - sy[2])
            if abs(D) < 1e-6: continue
            X, Y = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5); u = ((sy[1] - sy[2]) * (X - sx[2]) + (sx[2] - sx[1]) * (Y - sy[2])) / D; v = ((sy[2] - sy[0]) * (X - sx[2]) + (sx[0] - sx[2]) * (Y - sy[2])) / D; w = 1 - u - v; iz = u / q[0, 2] + v / q[1, 2] + w / q[2, 2]; d = 1 / np.maximum(iz, 1e-9); ok = (u >= 0) & (v >= 0) & (w >= 0) & (d < dep[y0:y1, x0:x1])
            if not ok.any(): continue
            c0 = np.array(B.get(m, hull), float); dl = max(0, n @ sun); h = sun + vw; h /= np.linalg.norm(h); sp = max(0, n @ h) ** 18; k = c0 / 255 * (np.array(sunc) * dl + np.array(sky) * (.55 + .45 * n[1])) + sp * .30 * np.array(sunc) / 255
            if m in ('glass', 'glow'): k = c0 * 1.0
            else: k = k + np.array(rim) * max(0, 1 - (n @ vw)) ** 3
            col[y0:y1, x0:x1][ok] = k; dep[y0:y1, x0:x1][ok] = d[ok]; lum[y0:y1, x0:x1][ok] = m in ('glass', 'glow')
    m = dep < 1e8; g = nd.minimum_filter(dep, 2 * K // 2); near = nd.gaussian_filter(np.where(m, dep, dep[m].max() + 6), 9); occ = np.clip((np.where(m, dep, 0) - near) * .30, 0, .5) * m; edge = np.clip((dep - g) * .9, 0, 1) * m * .45      # parts stand apart from what is behind them
    col *= (1 - occ - edge * ~lum)[..., None].clip(.2, 1); return col, m, lum
def finish(bg, c, m, lum, glowk=1.):
    im = np.where(m[..., None], c, bg); g = np.where(lum[..., None], c, 0); im = im + nd.gaussian_filter(g, (14, 14, 0)) * 1.3 * glowk; im = np.clip(im, 0, 255); q = im.reshape(60, K, 60, K, 3).mean((1, 3)); q = q + .55 * (q - nd.gaussian_filter(q, (.8, .8, 0))); return Image.fromarray(q.clip(0, 255).astype(np.uint8))
yy, xx = np.mgrid[:N, :N] / K
def grad(C): p = np.linspace(0, 1, len(C)); return np.dstack([np.interp(yy / 60, p, [c[i] for c in C]) for i in range(3)])
def disc(b, x, y, r, c, halo): d = np.hypot(xx - x, yy - y); b = b + np.array(halo) * np.exp(-np.maximum(0, d - r) / 9)[..., None]; k = np.clip((r - d) * 2 + .5, 0, 1)[..., None]; return b * (1 - k) + np.array(c) * k
E3 = lambda *p: np.array(p, float)
def pA():      # the whole mech, striding out of a low sun
    b = disc(grad([(48, 22, 74), (170, 50, 72), (255, 138, 50), (255, 206, 110)]), 30, 26, 23, (255, 240, 184), (120, 70, 10)); gnd = yy > 53 + .8 * np.sin(xx * .3); b[gnd] = (64, 26, 46); return finish(b, *draw(mech('warden', (.05, .12), .62, .0, ('ac60', 'a120')), E3(-15, 3.2, 13.5), (0, 5.35, .8), .575, (52, 108, 206), (-.75, .7, .35), (255, 226, 186), (86, 84, 130), (255, 236, 120), (255, 90, 40), (150, 80, 40)), .6)
def pB():      # head, shoulders and guns of the largest one, yellow against blue
    b = grad([(16, 34, 92), (40, 100, 180), (130, 200, 236)]); return finish(b, *draw(mech('behemoth', (-.02, .02), .2, -.12, ('a120', 'a120'), (0, -2.7, 2.1)), E3(-8.5, 9.2, 13), (-.1, 9.1, .6), .80, (255, 184, 36), (-.6, .8, .5), (255, 246, 226), (84, 104, 150), (90, 240, 255), (255, 80, 40), (40, 70, 110)), .5)
def pC():      # looking up at it from the ground, red
    b = disc(grad([(8, 16, 44), (20, 60, 104), (70, 160, 180)]), 47, 13, 9, (232, 246, 250), (30, 60, 70)); return finish(b, *draw(mech('colossus', (.05, .22), .55, .12, ('a120', 'ac60'), (0, -2.2, 1.9)), E3(9.5, 1.2, 12.5), (.3, 6.3, .8), .90, (232, 54, 40), (.35, .8, .6), (255, 240, 220), (84, 100, 140), (255, 224, 90), (90, 240, 255), (40, 90, 120)), .6)
def pD():      # face to face, close
    b = grad([(120, 30, 20), (240, 110, 30), (255, 200, 90)]); return finish(b, *draw(mech('warden', (.0, .0), .0, 0., ('ac60', 'ac60')), E3(-1.2, 9.3, 12), (0, 7.75, 0), .56, (176, 196, 220), (-.6, .8, .6), (255, 244, 226), (92, 84, 110), (70, 214, 255), (255, 70, 30), (150, 70, 20)), .25)
P = dict(A=pA, B=pB, C=pC, D=pD)
if __name__ == '__main__':
    if sys.argv[1] == 'use': P[sys.argv[2]]().save(H + '/../icon.png'); sys.exit()
    o = sys.argv[1]; T = [Image.open(H + '/../icon.png').convert('RGB')] + [P[k]() for k in 'ABCD']; s = Image.new('RGB', (5 * 250 + 10, 370), (24, 26, 34)); d = ImageDraw.Draw(s); F = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 18)
    for i, (n, im) in enumerate(zip(('Now', 'A  Striding at sunset', 'B  Yellow giant', 'C  From the ground', 'D  Face to face'), T)): s.paste(im.resize((240, 240), 0), (10 + i * 250, 40)); s.paste(im, (10 + i * 250, 294)); d.text((12 + i * 250, 10), n, font=F, fill='white')
    s.save(o + '/ironstride_icons.png')
