#!/usr/bin/env python3
"""Effects, small icons, made here.   python3 fx.py   writes design/art/fx_*.png, bar.png"""
import os, numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from scipy import ndimage as ND
D = os.path.dirname(os.path.abspath(__file__)); A = D + '/art'
def smooth(n, f, seed): z = ND.gaussian_filter(np.random.default_rng(seed).normal(size=(n, n)), f, mode='wrap'); return z / z.std()
def ramp(t, stops):
    t = np.clip(t, 0, 1); xs = [s[0] for s in stops]; return np.stack([np.interp(t, xs, [s[1][c] for s in stops]) for c in range(3)], -1)
def sheet(L, name):
    s = Image.new('RGBA', (sum(i.width for i in L), max(i.height for i in L))); x = 0
    for i in L: s.paste(i, (x, 0)); x += i.width
    s.save(A + '/%s.png' % name)
def im(rgb, m): a = np.dstack([np.clip(rgb, 0, 255), np.where(m, 255, 0)]).astype(np.uint8); a[~m] = 0; return Image.fromarray(a, 'RGBA')
FIRE = [(0, (34, 26, 26)), (.18, (70, 34, 26)), (.34, (150, 40, 14)), (.5, (226, 90, 16)), (.66, (255, 160, 36)), (.82, (255, 226, 110)), (1, (255, 252, 226))]
# explosion: billows round a ball, hottest where they stand towards you; it swells, breaks up and goes to dark smoke
N = 64; yy, xx = np.mgrid[0:N, 0:N]; c = N / 2 - .5; L = []; big, mid, fin = smooth(N * 2, 7, 1), smooth(N * 2, 3.4, 2), smooth(N * 2, 1.7, 3)
for i in range(8):
    t = i / 7; R = N * (.20 + .235 * (1 - (1 - t) ** 2.4)); dy = yy - c + t * 3; d = np.hypot(xx - c, dy) / R; s = int(i * 3); cut = lambda z, k: np.roll(z, (s * k, s), (0, 1))[N // 2:N // 2 + N, N // 2:N // 2 + N]; bump = .17 * cut(big, 1) + .10 * cut(mid, 1) + .035 * cut(fin, 2)
    h = 1 - d ** 2 + bump; m = (np.hypot(xx - c, yy - c) < 31) & (h > .02 + .42 * max(0, t - .45) * (1 + .9 * cut(mid, 0))); gx, gy = np.gradient(bump * R)[1], np.gradient(bump * R)[0]; heat = np.clip(h, 0, 1.2) * (1.28 - 1.18 * t) + .10 * (1 - t) - (gy * .25 + gx * .1) * .55; heat = np.round(heat * 14) / 14; L.append(im(ramp(heat, FIRE), m))
sheet(L, 'fx_boom')
# puff of stone dust or smoke, grey, lit from above
L = []; N = 24; yy, xx = np.mgrid[0:N, 0:N]; c = N / 2 - .5
for i in range(4):
    t = i / 3; R = N * (.22 + .24 * t); b = .22 * smooth(N, 3, 20 + i) + .10 * smooth(N, 1.4, 30 + i); h = 1 - (np.hypot(xx - c, yy - c) / R) ** 2 + b; m = h > .05 + .5 * t * (.5 + .4 * smooth(N, 1.6, 40 + i)); v = np.clip(.45 + .45 * h - (yy - c) / N * .7, .25, 1); v = np.round(v * 7) / 7; L.append(im(v[:, :, None] * np.array((214, 206, 194)), m))
sheet(L, 'fx_puff')
# blood spray
L = []; r = np.random.default_rng(8); drops = [(r.uniform(0, 6.283), r.uniform(.25, 1), r.uniform(1.1, 2.6)) for _ in range(26)]
for i in range(4):
    a = Image.new('L', (32 * 4, 32 * 4)); q = ImageDraw.Draw(a); t = (i + 1) / 4
    for an, sp, sz in drops:
        x = 64 + np.cos(an) * sp * 58 * t ** .7; y = 60 + np.sin(an) * sp * 46 * t ** .7 + 26 * t * t; z = sz * 4 * (1 - .55 * t); q.ellipse([x - z, y - z, x + z, y + z], fill=255); q.line([x, y, x - np.cos(an) * 14 * (1 - t), y - np.sin(an) * 14 * (1 - t)], fill=255, width=int(z))
    if i < 2: z = 24 - i * 8; q.ellipse([64 - z, 60 - z, 64 + z, 60 + z], fill=255)
    m = np.asarray(a.resize((32, 32), Image.BOX)) > 90; e = ND.distance_transform_edt(m); L.append(im(np.where((e > 1.2)[:, :, None], (178, 16, 14), (112, 6, 8)) + 0 * (m[:, :, None]), m))
sheet(L, 'fx_blood')
# muzzle flashes (light, added to the picture)
def star(N, seed, pts, inner, col, ell=1.):
    yy, xx = np.mgrid[0:N * 2, 0:N * 2]; c = N - .5; dx = (xx - c) / N; dy = (yy - c) / N * ell; a = np.arctan2(dy, dx); d = np.hypot(dx, dy); r = np.random.default_rng(seed); ph = np.sort(r.uniform(0, 6.283, pts)); ln = r.uniform(.55, .98, pts); w = r.uniform(.10, .2, pts); R = np.full(a.shape, inner)
    for p, l, k in zip(ph, ln, w): da = np.abs((a - p + np.pi) % (2 * np.pi) - np.pi); R = np.maximum(R, inner + (l - inner) * np.clip(1 - da / (k * 1.6), 0, 1) ** 1.6)
    h = np.clip(1 - d / R, 0, 1); g = np.clip(1 - d, 0, 1) ** 2 * .22; rgb = ramp(h ** .62, col) * (h > 0)[:, :, None] + g[:, :, None] * np.array(col[-2][1]); return np.clip(rgb, 0, 255)
def light(z): z = np.asarray(Image.fromarray(z.astype(np.uint8)).resize((z.shape[1] // 2, z.shape[0] // 2), Image.BOX)); return im(z.astype(float), z.max(2) > 7)
HOT = [(0, (120, 26, 0)), (.3, (236, 96, 10)), (.55, (255, 186, 50)), (.8, (255, 240, 160)), (1, (255, 255, 240))]; BLUE = [(0, (0, 20, 110)), (.3, (10, 80, 230)), (.55, (70, 170, 255)), (.8, (180, 232, 255)), (1, (245, 253, 255))]
sheet([light(star(48, s, p, .30, HOT)) for s, p in ((1, 7), (2, 8), (3, 6))] + [light(star(48, 9, 9, .36, BLUE))], 'fx_flash')
# fireball (3 pictures), plasma bolt (2), cannon ball
L = []; N = 28; yy, xx = np.mgrid[0:N, 0:N]; c = N / 2 - .5
for i in range(3): b = .16 * smooth(N, 3, 60 + i) + .08 * smooth(N, 1.5, 70 + i); h = 1 - (np.hypot(xx - c, yy - c) / (N * .42)) ** 2 + b; L.append(im(ramp(np.round((h * .95 + .12) * 14) / 14, FIRE[2:] and [(max(0, (p - .3) / .7), q) for p, q in FIRE[2:]]), h > .04))
sheet(L, 'fx_fire')
L = []
for i in range(2): h = 1 - np.hypot((xx - c), (yy - c)) / (N * (.44 - .03 * i)); a = np.arctan2(yy - c, xx - c); h = h + .10 * np.sin(a * 5 + i * 2.1 + h * 6) * (1 - np.clip(h, 0, 1)); L.append(im(ramp(np.clip(h, 0, 1) ** .7, BLUE), h > .03))
sheet(L, 'fx_plasma')
N = 20; yy, xx = np.mgrid[0:N, 0:N]; c = N / 2 - .5; d = np.hypot(xx - c, yy - c) / (N / 2); nx, ny = (xx - c) / (N / 2), (yy - c) / (N / 2); nz = np.sqrt(np.clip(1 - d * d, 0, 1)); l = np.clip(-.45 * nx - .62 * ny + .65 * nz, 0, 1); v = .16 + .62 * l + .9 * np.clip(l - .82, 0, 1) * 3; v = np.round(v * 12) / 12; im(v[:, :, None] * np.array((150, 156, 172)), d < .98).save(A + '/fx_ball.png')
# marks on floor and walls: only their darkness or redness counts
def blob(N, seed, R, rough, arms=0):
    yy, xx = np.mgrid[0:N, 0:N]; c = N / 2 - .5; a = np.arctan2(yy - c, xx - c); r = np.random.default_rng(seed); e = sum(r.normal() / k * np.cos(k * a + r.uniform(0, 6.28)) for k in range(2, 9)) * rough
    if arms: e = e + sum(np.clip(1 - np.abs((a - r.uniform(-3.1, 3.1) + np.pi) % 6.283 - np.pi) / .16, 0, 1) * r.uniform(.2, .55) for _ in range(arms))
    return 1 - np.hypot(xx - c, yy - c) / (N / 2 * R * (1 + e))
h = blob(48, 6, .72, .07, 3); r = np.random.default_rng(3); q = np.zeros((48, 48))
for _ in range(9): x, y = r.normal(24, 13, 2); z = r.uniform(.8, 2.2); yy, xx = np.mgrid[0:48, 0:48]; q = np.maximum(q, 1 - np.hypot(xx - x, yy - y) / z)
m = (h > 0) | (q > 0); col = np.where((h > .16)[:, :, None], (112, 8, 10), (78, 4, 8)); yy, xx = np.mgrid[0:48, 0:48]; gl = (h > .3) & (np.hypot(xx - 18, (yy - 17) * 1.6) < 5); col = np.where(gl[:, :, None], (176, 40, 36), col); im(col.astype(float), m).save(A + '/fx_pool.png')
h = blob(24, 12, .5, .16, 7); m = h > 0; im(np.where((h > .25)[:, :, None], (126, 10, 10), (86, 4, 8)).astype(float), m).save(A + '/fx_splat.png')
def P(rows, C): a = np.zeros((len(rows), len(rows[0]), 4), np.uint8); [a.__setitem__((j, i), C[ch] + (255,)) for j, r in enumerate(rows) for i, ch in enumerate(r) if ch != '.']; return Image.fromarray(a, 'RGBA')
P(["..cc..", ".cbbc.", "cbaabc", "cbaabd", ".cbbd.", "..dd.."], {'a': (10, 9, 9), 'b': (34, 30, 28), 'c': (86, 80, 74), 'd': (150, 144, 134)}).save(A + '/fx_hole.png')
# small pictures of the status bar: green plus (no red cross, a protected emblem), bullet, fuel, ball, cell, gold key, silver key
C = {'r': (44, 184, 98), 'R': (140, 240, 172), 'd': (18, 104, 56), 'g': (236, 184, 70), 'G': (255, 232, 150), 'b': (160, 104, 30), 'c': (206, 112, 60), 's': (176, 188, 206), 'S': (238, 244, 255), 't': (104, 114, 134), 'o': (124, 138, 74), 'O': (172, 188, 108), 'p': (76, 86, 46), 'u': (60, 140, 255), 'U': (170, 220, 255), 'k': (52, 58, 70), 'K': (120, 130, 150)}
I = [["..Rr...", "..Rr...", "RRRrrr.", "rrrrrd.", "..rd...", "..rd...", "......."], ["...c...", "..ccb..", "..gGb..", "..gGb..", "..gGb..", "..bbb..", "..gGb.."], ["..pOOO.", ".pO..O.", "oOOOOo.", "oOopoo.", "oopopo.", "ooopoo.", "pppppp."], ["..KKk..", ".KSKKk.", "KSKKKKk", "KKKKKkk", "KKKKkkk", ".kKkkk.", "..kkk.."], [".tsst..", ".uUUu..", ".uUUu..", ".uUUu..", ".uUUu..", ".uUUu..", ".tsst.."]]
sheet([P(r, C) for r in I], 'ic_small'); K = [".gGg.......", "gG.Gggggggg", "g...gbbbgbg", "gg.gb...b.b", ".ggb......."]; sheet([P(K, C), P([r.replace('g', 's').replace('G', 'S').replace('b', 't') for r in K], C)], 'ic_key')
# status bar: a steel plate with sunk windows
W, H = 128, 15; a = np.zeros((H, W, 3)); a[:] = (70, 76, 88); a += (np.round(ND.gaussian_filter(np.random.default_rng(1).normal(size=(H, W)), (.5, 5)) * 9))[:, :, None]; a[0] = (24, 26, 32); a[1] = (132, 142, 160); a[2] = (92, 100, 114); a[-1] = (36, 40, 48)
def win(x0, x1):
    a[3:H - 1, x0:x1] = (12, 14, 19); a[3, x0:x1] = (4, 5, 8); a[3:H - 1, x0] = (6, 7, 10); a[H - 2, x0:x1] = (118, 128, 146); a[3:H - 1, x1 - 1] = (106, 114, 130)
for x0, x1 in ((2, 37), (39, 70), (72, 101), (103, 126)): win(x0, x1)
Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).convert('RGBA').save(A + '/bar.png')
# lamp glows: soft light, stronger in the middle, no edge to be seen
def halo(col, name, N=48):
    yy, xx = np.mgrid[0:N, 0:N]; c = N / 2 - .5; d = np.hypot(xx - c, yy - c) / (N / 2); g = np.clip(1 - d, 0, 1) ** 2.2; z = g[:, :, None] * np.array(col); im(z, z.max(2) > 4).save(A + '/%s.png' % name)
halo((255, 190, 96), 'lampglow'); halo((70, 150, 255), 'blueglow')
h = blob(16, 3, .8, .12); im(np.where((h > .35)[:, :, None], (10, 12, 18), (34, 38, 48)).astype(float), h > 0).save(A + '/fx_scorch.png')
p = Image.open(A + '/props.png'); p.crop((23 * 64, 0, 24 * 64, 64)).crop(p.crop((23 * 64, 0, 24 * 64, 64)).getbbox()).save(A + '/one_banner.png')
k = np.asarray(p.crop((10 * 64, 0, 11 * 64, 64))).astype(float).copy(); l = k[:, :, :3].mean(2); red = (k[:, :, 0] > 110) & (k[:, :, 1] < k[:, :, 0] * .45); g = np.clip(l * 1.35 + 14, 0, 255); k[:, :, :3] = np.stack([g * .92, g * .97, g * 1.08], 2); k[red, :3] = np.stack([l[red] * .7, l[red] * 1.5 + 20, l[red] * 2.6 + 50], 1); k[k[:, :, 3] == 0] = 0; Image.fromarray(np.clip(k, 0, 255).astype(np.uint8), 'RGBA').save(A + '/silverkey.png')
