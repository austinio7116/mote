#!/usr/bin/env python3
"""Cuts the original full size paintings (the user's own sheets of 3 July 2026) into clean sprites, and makes the frames the original game lacked.
   python3 cut.py SOURCE_FOLDER      writes design/art/*.png, which make_art.py packs into src/art.h"""
import sys, os, glob
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage as ND
from collections import Counter
S = sys.argv[1]; D = os.path.dirname(os.path.abspath(__file__)); A = D + '/art'; os.makedirs(A, exist_ok=True)
def src(t): return glob.glob(S + '/*' + glob.escape(t) + '.png')[0]
def key(path, small=60):
    """the sheets have a chequered 'transparent' background painted in: take its two greys out, keep what is inside each figure"""
    im = np.asarray(Image.open(path).convert('RGB')).astype(int); b = im[:20].reshape(-1, 3)
    lo = np.percentile(b, 1); bg = (im.min(2) >= lo - 14) & (im.max(2) - im.min(2) < 12); fg = ND.binary_opening(~bg, np.ones((3, 3))); lab, n = ND.label(fg); out = []
    for i, sl in enumerate(ND.find_objects(lab)):
        h, w = sl[0].stop - sl[0].start, sl[1].stop - sl[1].start
        if h < small or w < small: continue
        out.append((sl, i + 1))
    return im, bg, lab, out
def rgba(im, m): return Image.fromarray(np.dstack([im, np.where(m, 255, 0)]).astype(np.uint8), 'RGBA')
def bleed(a):
    """colour the clear pixels like their nearest solid neighbour so that nothing white gets into the edge when it is made smaller"""
    m = a[:, :, 3] > 0; i = ND.distance_transform_edt(~m, return_distances=False, return_indices=True); a = a.copy(); a[:, :, :3] = a[i[0], i[1], :3]; return a
def peel(img, n):
    if not n: return img
    """take the black line round the figure off (n source pixels)"""
    a = np.asarray(img).copy(); m = np.pad(a[:, :, 3] > 0, 1); m = ND.binary_erosion(m, iterations=n)[1:-1, 1:-1]; dark = a[:, :, :3].max(2) < 46; edge = (a[:, :, 3] > 0) & ~m
    a[:, :, 3] = np.where((a[:, :, 3] > 0) & ~(edge & dark), 255, 0); return Image.fromarray(a, 'RGBA')
def small(img, w, h, sharp=60, cut=118):
    a = bleed(np.asarray(img)); c = Image.fromarray(a[:, :, :3]).resize((w, h), Image.LANCZOS); al = Image.fromarray(a[:, :, 3]).resize((w, h), Image.BOX)
    if sharp: c = c.filter(ImageFilter.UnsharpMask(1.0, sharp, 0))
    al = np.where(np.asarray(al) > cut, 255, 0).astype(np.uint8); r = np.dstack([np.asarray(c), al]); r[al == 0] = 0; return Image.fromarray(r, 'RGBA')
def grab(im, bg, lab, sl, idx=None):
    """one figure: everything that is not background inside the box, holes of background that the figure closes in stay clear only where they are really chequered"""
    m = (lab[sl] == idx) if idx else ~bg[sl]; f = ND.binary_fill_holes(m); hole = f & ~m; hl, n = ND.label(hole)
    for i, s in enumerate(ND.find_objects(hl)):
        q = hl[s] == i + 1
        ring = ND.binary_dilation(np.pad(q, 6), iterations=5); Y, X = np.where(ring); Y += s[0].start - 6 + sl[0].start; X += s[1].start - 6 + sl[1].start; k = (Y < im.shape[0]) & (X < im.shape[1]); Y, X = Y[k], X[k]; r = im[Y, X][~bg[Y, X]]
        if q.sum() > 12 and bg[sl][s][q].mean() > .9 and len(r) and (np.median(r.max(1)) < 110 or np.median(r[:, 0]) > 2 * np.median(r[:, 1])): f[s] &= ~q      # (the white middle of a muzzle flash is no hole)
    return rgba(im[sl], f)

# ------------------------------------------------------------------------------------------------ the five enemies
EN = [('guard', 'AM (2)', 96), ('brute', 'AM (5)', 94), ('rusher', 'AM (3)', 96), ('commando', 'AM (1)', 96), ('boss', 'AM (4)', 94)]
def canvas(W, H): return Image.new('RGBA', (W, H), (0, 0, 0, 0))
def put(g, cx, by, W=640, H=660): c = canvas(W, H); c.alpha_composite(g, (int(cx - g.width / 2), by - g.height)); return c
def enemy(name, t, H):
    im, bg, lab, o = key(src(t)); o = sorted(o, key=lambda q: q[0][1].start); G = [grab(im, bg, lab, s, i) for s, i in o]; base = 650
    def redclean(z):      # paper white left between the drops of blood
        a = np.asarray(z).copy(); c = a[:, :, :3].astype(int); red = (c[:, :, 0] > 80) & (c[:, :, 0] > 3 * c[:, :, 1]) & (c[:, :, 1] < 40) & (a[:, :, 3] > 0); near = ND.binary_dilation(red, iterations=9); pale = (c.min(2) > 95) & near & (np.abs(c[:, :, 1] - c[:, :, 2]) < 25); a[ND.binary_dilation(pale, iterations=1) & near & (c.min(2) > 60)] = 0; return Image.fromarray(a, 'RGBA')
    G[2], G[3] = redclean(G[2]), redclean(G[3]); idle, fire, pain, dead = [put(g, 320, base) for g in G]
    # star of the muzzle flash: yellow, orange or white, near the middle
    f = np.asarray(fire).astype(int); R, Gc, B = f[:, :, 0], f[:, :, 1], f[:, :, 2]; hot = (f[:, :, 3] > 0) & (R > 185) & (((B < Gc * .5) & (Gc > 60)) | (f[:, :, :3].min(2) > 215)); y, x = np.where((R > 235) & (Gc > 215) & (f[:, :, 3] > 0)); n = (abs(x - 320) < 60) & (y < 400); cx, cy = int(np.median(x[n])), int(np.median(y[n]))
    yy, xx = np.mgrid[0:660, 0:640]; star = ND.binary_closing(hot & ((xx - cx) ** 2 + (yy - cy) ** 2 < 84 ** 2), iterations=4); star = ND.binary_dilation(star, iterations=5)
    a = np.asarray(fire).copy(); d = np.asarray(idle); a[star] = d[star]; aim = Image.fromarray(a, 'RGBA')
    dr = ImageDraw.Draw(aim); u = 5      # the pistol from the front, in the painting's own 5 pixel dots: slide, muzzle, frame
    P = [".333333.", "34444433", "34555443", "34111143", "34100143", "34100143", "34111143", "33444433", ".322223.", ".322223.", "..2222..", "..2332..", "..2332..", "..2332..", "..2222.."]; C = {'0': (6, 6, 9), '1': (24, 26, 32), '2': (34, 36, 44), '3': (52, 56, 66), '4': (84, 90, 104), '5': (138, 146, 160)}
    for j, row in enumerate(P):
        for i, c in enumerate(row):
            if c != '.': dr.rectangle([cx - 4 * u + i * u, cy - 5 * u + j * u, cx - 4 * u + i * u + u - 1, cy - 5 * u + j * u + u - 1], fill=C[c] + (255,))
    # going down 1: on the knees. The same painting with the shins behind him: everything from the knee down goes, boots show dark on either side
    p = np.asarray(pain).copy(); ys = np.where(p[:, :, 3].any(1))[0]; top = ys[0]; knee = base - int((base - top) * .235); cutm = p.copy(); cutm[knee:] = 0
    xs = np.arange(640)
    for x0 in xs:      # round the cut off so that the knees are knees
        col = np.where(cutm[:, x0, 3] > 0)[0]
        if len(col) and col[-1] >= knee - 2:
            run = cutm[knee - 2, :, 3] > 0; l = x0
            while l > 0 and run[l - 1]: l -= 1
            r = x0
            while r < 639 and run[r + 1]: r += 1
            q = (x0 - (l + r) / 2) / max(1, (r - l) / 2); cutm[knee - int(26 * q ** 4):, x0] = 0
    kn = canvas(640, 660); boots = Image.fromarray(p[base - 62:base], 'RGBA'); ba = np.asarray(boots).copy(); ba[:, :, :3] = ba[:, :, :3] * .55; kn.alpha_composite(Image.fromarray(ba, 'RGBA'), (0, base - 62 - 6)); up = Image.fromarray(cutm, 'RGBA'); kn.alpha_composite(up.crop((0, 0, 640, knee)), (0, base - knee))
    # going down 2: pitching forward, the fallen figure seen half way down
    g = G[3]; t2 = g.resize((int(g.width * .86), int(g.height * 1.45)), Image.LANCZOS); ta = np.asarray(t2).copy(); ta[:, :, 3] = np.where(ta[:, :, 3] > 128, 255, 0); pit = put(Image.fromarray(ta, 'RGBA'), 320, base)
    fr = [idle, aim, fire, pain, kn, pit, dead]; k = H / (base - min(np.where(np.asarray(z)[:, :, 3].any(1))[0][0] for z in fr[:4])); out = []
    for z in fr:
        z = peel(z, 4); bb = z.getbbox(); w = int(640 * k + .5); h = int(660 * k + .5); out.append(small(z, w, h))
    W = out[0].width; sh = canvas(W * 7, out[0].height)
    for i, z in enumerate(out): sh.alpha_composite(z, (i * W, 0))
    sh.save(A + '/en_%s.png' % name); print(name, W, out[0].height, 'star', cx, cy)
for e in EN: enemy(*e)

# ------------------------------------------------------------------------------------------------ things to pick up, scenery, first person guns
def strip_shadow(z, lo=110, at=.74):
    """the painted grey shadow under each thing goes (the game lays its own on the floor)"""
    a = np.asarray(z).copy(); h = a.shape[0]; c = a[:, :, :3].astype(int); grey = (c.max(2) - c.min(2) < 16) & (c.min(2) > lo); y = np.arange(h)[:, None]; edge = a[:, :, 3] > 0
    cand = grey & edge & (y > h * at); lab, n = ND.label(cand); clear = np.pad(a[:, :, 3] == 0, 1, constant_values=True); near = ND.binary_dilation(clear, iterations=3)[1:-1, 1:-1]
    for i, s in enumerate(ND.find_objects(lab)):
        q = lab[s] == i + 1
        if (near[s] & q).any() and q.sum() > 25: a[s][q] = 0
    m = ND.binary_opening(a[:, :, 3] > 0, np.ones((5, 5))); l2, n = ND.label(m)
    if n > 1: big = np.argmax(ND.sum(m, l2, range(1, n + 1))) + 1; m = l2 == big
    m = ND.binary_propagation(m, mask=a[:, :, 3] > 0, iterations=3) if False else ND.binary_dilation(m, iterations=2) & (a[:, :, 3] > 0); a[~m] = 0; z = Image.fromarray(a, 'RGBA'); return z.crop(z.getbbox())
def fit(z, W, H, cw, ch, sharp=60, hang=False):
    k = min(W / z.width, H / z.height); q = small(z, max(1, round(z.width * k)), max(1, round(z.height * k)), sharp); c = canvas(cw, ch); c.alpha_composite(q, ((cw - q.width) // 2, 0 if hang else ch - q.height)); return c
def sheet(L, name):
    s = canvas(sum(i.width for i in L), max(i.height for i in L)); x = 0
    for i in L: s.alpha_composite(i, (x, 0)); x += i.width
    s.save(A + '/%s.png' % name); print(name, len(L), s.size)
im, bg, lab, o = key(src('07_53_58 AM')); o.sort(key=lambda q: q[0][0].stop); rows = [o[:6], o[6:12], o[12:18], o[18:24], o[24:]]; Z = []
for r in rows: r.sort(key=lambda q: q[0][1].start); Z += [peel(strip_shadow(grab(im, bg, lab, s, i), *((84, .8) if len(Z) >= 24 else (110, .74))), 0 if len(Z) == 12 and s[1].start > 950 and s[1].start < 1200 else 3) for s, i in r]
def specks(z):      # pale crumbs of the painting's white paper left on the outline
    a = np.asarray(z).copy(); H, W = a.shape[:2]
    for _ in range(2):
        b = a.copy(); o = a[:, :, 3] > 0; l = a[:, :, :3].astype(int).mean(2); q = a[:, :, :3].astype(int); sat = q.max(2) - q.min(2)
        for y in range(H):
            for x in range(W):
                if not o[y, x] or l[y, x] < 120 or sat[y, x] > 60: continue
                n = [(y + j, x + i) for j in (-1, 0, 1) for i in (-1, 0, 1) if (i or j) and 0 <= y + j < H and 0 <= x + i < W]; c = [p for p in n if o[p]]; d = 8 - len(c)
                if d >= 3 and (not c or l[y, x] > np.mean([l[p] for p in c]) + 40): b[y, x] = 0
        a = b
    return Image.fromarray(a, 'RGBA')
P24 = [fit(z, 62, 62, 64, 64, hang=i in (16, 23)) for i, z in enumerate(Z[:24])]
sheet([specks(z) if i not in (0, 1, 19, 21) else z for i, z in enumerate(P24)], 'props')
side = Z[24:]
im, bg, lab, o = key(src('04_15_23 PM')); o.sort(key=lambda q: q[0][0].stop); Z2 = []
for r in (o[:3], o[3:6], o[6:]): r.sort(key=lambda q: q[0][1].start); Z2 += [peel(strip_shadow(grab(im, bg, lab, s, i), 84, .8), 5) for s, i in r]
sheet([fit(z, 46, 46, 48, 48) for z in Z2[:3]], 'ammo3')
g9 = [Z2[3], side[0], Z2[4], side[1], Z2[5], side[2], Z2[6], Z2[7], Z2[8]]      # knife pistol smg shotgun double chain fire cannon plasma
sheet([fit(z, 62, 30, 64, 32) for z in g9], 'guns_side')
def bright(z): a = np.asarray(z).astype(float).copy(); a[:, :, :3] = 255 * (a[:, :, :3] / 255) ** .62; return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA')
sheet([bright(fit(z, 26, 11, 26, 11, 120)) for z in g9], 'guns_bar')
# first person: the same framing as the original game's sheet (72 x 56, the arms run off the bottom)
im, bg, lab, o = key(src('04_11_11 PM')); a6 = [peel(grab(im, bg, lab, s, i), 4) for s, i in sorted(o, key=lambda q: q[0][1].start)]
im, bg, lab, o = key(src('07_42_27 AM')); a3 = [peel(grab(im, bg, lab, s, i), 5) for s, i in sorted(o, key=lambda q: q[0][1].start)]
FP = [(a6[0], .137), (a3[0], .098), (a6[1], .125), (a3[1], .098), (a6[2], .125), (a3[2], .092), (a6[3], .118), (a6[4], .118), (a6[5], .118)]; L = []
for z, k in FP:
    q = small(z, round(z.width * k), round(z.height * k), 70); c = canvas(80, 64); x = (80 - q.width) // 2; q = q.crop((max(0, -x), 0, max(0, -x) + min(80, q.width), min(64, q.height))); c.alpha_composite(q, (max(0, x), 0)); L.append(c)
sheet(L, 'fp')

# ------------------------------------------------------------------------------------------------ walls: 128 x 128, from the painted tiles
def tiles(t, mn, sew=9):
    im = np.asarray(Image.open(src(t)).convert('RGB')).astype(int); lum = im.max(2); m = ND.binary_opening(lum > 44, np.ones((3, 3))); m = ND.binary_closing(m, np.ones((sew, sew))); lab, n = ND.label(m); out = []
    for s in ND.find_objects(lab):
        h, w = s[0].stop - s[0].start, s[1].stop - s[1].start
        if h > mn and w > mn: out.append((s[0].start // 200, s[1].start, im[s]))
    out.sort(key=lambda q: (q[0], q[1])); return [q[2] for q in out]
def tex(px, n=128, inset=3): px = px[inset:-inset, inset:-inset]; return np.asarray(Image.fromarray(px.astype(np.uint8)).resize((n, n), Image.LANCZOS).filter(ImageFilter.UnsharpMask(1, 45, 0))).astype(float)
def wrap(a):
    """make a tile run on into the next one: half a tile sideways, then the best matching strip over the join (as the original did, at twice the size)"""
    n = 128; a = np.roll(a, n // 2, axis=1); P0, P1, F = 48, 80, 8; best, bd = None, 1e18
    for d in list(range(4, P0 - 32)) + list(range(P1 + 1, n - 34)):
        st = a[:, d:d + 32]; e = np.abs(st[:, :F] - a[:, P0:P0 + F]).sum() + np.abs(st[:, -F:] - a[:, P1 - F:P1]).sum()
        if e < bd: bd, best = e, st.copy()
    w = np.ones(32); w[:F] = (np.arange(F) + 1) / (F + 1); w[-F:] = w[:F][::-1]; a[:, P0:P1] = a[:, P0:P1] * (1 - w[None, :, None]) + best * w[None, :, None]; return a
def calm(a, lim=26):
    """smooth the fine speckle on the faces of the stones, leave every edge and crack"""
    m = np.stack([ND.median_filter(a[:, :, c], 5, mode='wrap') for c in range(3)], 2); d = np.abs(a - m).max(2, keepdims=True); k = np.clip((lim - d) / (lim * .4), 0, 1) * .8; return a * (1 - k) + m * k
def lift(a, g, mul=(1, 1, 1), sat=1.): a = calm(a); a = 255 * np.power(np.clip(a, 0, 255) / 255, g); l = a.mean(2, keepdims=True); return np.clip((l + (a - l) * sat) * np.array(mul), 0, 255)
def save(a, n): Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).save(A + '/%s.png' % n)
T = dict(zip(['exit', 'stone', 'brick', 'steel', 'crack', 'moss', 'metal', 'wood'], [np.asarray(Image.open(src('08_48_45 AM')).convert('RGB')).astype(int)[17 + 442 * j:429 + 442 * j, 17 + 442 * i:429 + 442 * i] for j in range(2) for i in range(4)])); U = dict(zip(['exit', 'stone', 'crack', 'moss', 'brick', 'broken', 'dark', 'steel', 'hazard', 'rubble', 'black', 'brown'], tiles('08_38_38 AM', 90))); print('tiles', len(T), len(U), T['brick'].shape, U['brick'].shape)
for n, g, mul, sat in (('brick', .70, (1, 1, 1), .92), ('stone', .72, (1, 1, 1), 1), ('crack', .66, (1.05, 1, .92), 1), ('moss', .68, (.96, 1.02, .96), 1.05), ('metal', .74, (1, 1, 1), 1)): save(lift(wrap(tex(T[n])), g, mul, sat), 'w_' + n)
for n, g, mul, sat in (('broken', .70, (1, 1, 1), .92), ('rubble', .66, (1.05, 1, .92), 1), ('black', .55, (1, 1, 1.02), 1), ('moss', .68, (.96, 1.02, .96), 1.05), ('crack', .72, (1, 1, 1), 1), ('brown', .74, (1, 1, 1), .9)): save(lift(tex(U[n], inset=2), g, mul, sat), 'v_' + n)
save(lift(tex(T['steel']), .72), 'd_steel'); save(lift(tex(T['wood']), .60, (1.06, 1, .9)), 'd_wood'); save(lift(tex(T['exit']), .80), 'd_exit')

# ------------------------------------------------------------------------------------------------ floors and ceilings, made here: large quiet slabs, one cell of the map = one tile
rng = np.random.default_rng(5)
def smooth(n, f, seed):
    r = np.random.default_rng(seed).normal(size=(n, n)); z = ND.gaussian_filter(r, f, mode='wrap'); return z / z.std()
def slabs(n, boxes, base, seed, vary=.05, grout=.55, soft=.035, chips=6, bev=.10, tint=.016):
    """boxes: (x, y, w, h) in 1/16 of the tile, wrapping round"""
    r = np.random.default_rng(seed); out = np.zeros((n, n, 3)); u = n // 16; low = np.round(smooth(n, n / 14, seed) * 2) / 2; fine = np.kron(np.round(smooth(n // 2, .8, seed + 1) * 1.2) / 1.2, np.ones((2, 2)))
    for x, y, w, h in boxes:
        x, y, w, h = x * u, y * u, w * u, h * u; f = np.ones((h, w)) * (1 + r.normal() * vary); f[0, :] = f[:, 0] = grout; f[1, 1:] += bev; f[1:, 1] += bev * .7; f[-1, 1:] -= bev * .8; f[1:, -1] -= bev * .8
        for c in ((1, 1), (1, w - 1), (h - 1, 1), (h - 1, w - 1)): f[c] = grout + .1
        for _ in range(r.integers(0, chips + 1)):      # a nick out of an edge
            k = r.integers(2, 5); e = r.integers(4); cx = r.integers(2, w - 5); cy = r.integers(2, h - 5)
            if e == 0: f[1:3, cx:cx + k] = grout + .15; f[3, cx:cx + k] += bev * .5
            elif e == 1: f[cy:cy + k, 1:3] = grout + .15; f[cy:cy + k, 3] += bev * .5
            elif e == 2: f[h - 2:h, cx:cx + k] = grout + .1
            else: f[cy:cy + k, w - 2:w] = grout + .1
        ti = 1 + r.normal(size=3) * tint; Y = (np.arange(h) + y) % n; X = (np.arange(w) + x) % n; out[np.ix_(Y, X)] = f[:, :, None] * ti
    return out * (1 + soft * low + soft * .8 * np.where(np.abs(fine) > .8, fine, 0))[:, :, None] * np.array(base)
S1 = [(0, 0, 8, 8), (8, 0, 8, 8), (4, 8, 8, 8), (12, 8, 8, 8)]; S2 = [(0, 0, 10, 8), (10, 0, 6, 5), (10, 5, 6, 11), (0, 8, 5, 8), (5, 8, 5, 8)]
save(slabs(128, S1, (158, 124, 88), 1), 'f_0'); save(slabs(128, S2, (118, 132, 122), 7), 'f_1')
# ruins: broken paving, cells round scattered points
P = np.array([(x * 32 + 16 + rng.normal() * 7 + (16 if y % 2 else 0), y * 32 + 16 + rng.normal() * 6) for y in range(4) for x in range(4)]); yy, xx = np.mgrid[0:128, 0:128]; ds = np.stack([np.minimum(np.abs(xx - p[0] % 128), 128 - np.abs(xx - p[0] % 128)) + 0. + 1j * np.minimum(np.abs(yy - p[1] % 128), 128 - np.abs(yy - p[1] % 128)) for p in P]); ds = np.abs(ds); so = np.sort(ds, 0); who = ds.argmin(0); gap = so[1] - so[0]
v = 1 + np.random.default_rng(3).normal(size=16)[who] * .06; low = np.round(smooth(128, 8, 9) * 2) / 2; v = v * (1 + .03 * low); gx = np.roll(gap, 1, 0) + np.roll(gap, 1, 1) - np.roll(gap, -1, 0) - np.roll(gap, -1, 1); v = np.where((gap > 3) & (gap < 5.5), v - np.sign(gx) * .07, v); v = np.where(gap < 3, .62, v); save(v[:, :, None] * np.array((150, 126, 92)), 'f_2')
a = slabs(128, [(0, 0, 16, 8), (0, 8, 8, 8), (8, 8, 8, 8)], (104, 116, 132), 11, .035, .5, .018, 0, .12, .01)
for x, y, w, h in [(0, 0, 128, 64), (0, 64, 64, 64), (64, 64, 64, 64)]:
    for rx, ry in ((6, 6), (w - 8, 6), (6, h - 8), (w - 8, h - 8)): a[y + ry:y + ry + 3, x + rx:x + rx + 3] *= .72; a[y + ry:y + ry + 2, x + rx:x + rx + 2] *= 1.75
save(a, 'f_3')
c = slabs(64, [(0, 0, 16, 16)], (92, 84, 78), 21, 0, 1, .03, 0, 0, 0); w = slabs(64, [(0, 0, 16, 16)], (112, 78, 48), 22, 0, 1, .03, 0, 0, 0); gr = 1 + .10 * np.sin(np.arange(64) * .0 + np.array([0, 1.6, 3, 4.1, 5.5, .4, 2, 3.6, 5, 1, 0, 0])[:, None]); c[:12] = w[:12] * gr[:, :, None]; c[0] *= .55; c[1] *= 1.2; c[11] *= .5; c[12:15] *= .72; save(c, 'c_0')
save(slabs(64, [(0, 0, 8, 8), (8, 0, 8, 8), (4, 8, 8, 8), (12, 8, 8, 8)], (82, 94, 92), 31, .05, .5, .03, 3), 'c_1'); save(slabs(64, [(0, 0, 8, 8), (8, 0, 8, 8), (4, 8, 8, 8), (12, 8, 8, 8)], (104, 88, 68), 37, .05, .5, .03, 3), 'c_2')
a = slabs(64, [(0, 0, 16, 16)], (70, 80, 94), 41, .0, .5, .015, 0, .1, .0); a[:6] *= 1.25; a[6:8] *= .55; a[2:4, 8:10] *= 1.5; a[2:4, 40:42] *= 1.5; save(a, 'c_3')
# the way down, seen behind the green door: an arch with steps going down into the dark
g = np.asarray(Image.open(A + '/w_stone.png').convert('RGB')).astype(float) * .8; yy, xx = np.mgrid[0:128, 0:128]; X = xx - 63.5; arch = (np.abs(X) < 44) & ((yy > 52) | (X ** 2 + (yy - 52) ** 2 < 44 ** 2)); rim = (np.abs(X) < 50) & ((yy > 52) | (X ** 2 + (yy - 52) ** 2 < 50 ** 2)) & ~arch; g[rim] = g[rim] * .3 + np.array((120, 124, 130)) * (.8 + .2 * ((np.arctan2(yy - 52, X) * 5).astype(int) % 2))[rim][:, None]; g[arch] = 0
for i in range(9):
    y1 = 127 - i * 9 + i * i * .42; y0 = 127 - (i + 1) * 9 + (i + 1) ** 2 * .42; hw = 44 - i * 2.6; lit = .92 ** (i * 1.2) * (1 - i / 10); q = arch & (yy <= y1) & (yy > y0) & (np.abs(X) < hw); ed = q & (yy < y0 + 2.2); g[q] = np.array((74, 78, 84)) * lit; g[ed] = np.array((128, 134, 140)) * lit
    side = arch & (yy <= y1) & (np.abs(X) >= hw); g[side] = np.array((52, 55, 60)) * lit
save(g, 'd_down')
# the vault's silver door: the steel door with a silver lock across the middle
d = np.asarray(Image.open(A + '/d_steel.png').convert('RGB')).astype(float); l = d.mean(2, keepdims=True); d = np.clip(l * np.array((1.12, 1.2, 1.34)), 0, 255); m = Image.fromarray(d.astype(np.uint8)); q = ImageDraw.Draw(m); q.ellipse([42, 44, 86, 88], fill=(70, 78, 92)); q.ellipse([44, 45, 84, 85], fill=(196, 206, 222)); q.ellipse([48, 50, 80, 82], fill=(150, 160, 178)); q.arc([46, 47, 82, 83], 180, 280, fill=(240, 246, 255), width=2); q.ellipse([58, 56, 70, 68], fill=(18, 20, 28)); q.polygon([(62, 66), (66, 66), (69, 77), (59, 77)], fill=(18, 20, 28)); m.save(A + '/d_silver.png')
# two more pictures of the chain gun: the barrels turned a third and two thirds of the way to the next one
z = a3[2]; a = np.asarray(z).copy(); h, w = a.shape[:2]; ax = np.asarray(z)[:int(h * .2), :, 3].any(0); cx = np.where(ax)[0].mean(); EX = []
for ph in (20, 40):
    b = a.copy()
    for y0, y1 in ((.075, .285), (.335, .455)):
        for y in range(int(h * y0), int(h * y1)):
            xs = np.where(a[y, :, 3] > 0)[0]; xs = xs[abs(xs - cx) < w * .3]
            if not len(xs): continue
            hw = min(cx - xs.min(), xs.max() - cx) * .98
            for x in range(int(cx - hw), int(cx + hw)): u = np.degrees(np.arcsin(np.clip((x - cx) / hw, -1, 1))); v = u + ph; v = v - 60 if v > 88 else v; b[y, x] = a[y, int(round(cx + hw * np.sin(np.radians(v))))] if a[y, int(round(cx + hw * np.sin(np.radians(v)))), 3] else b[y, x]
    EX.append(b)
for b in EX:
    k = FP[5][1]; q = small(Image.fromarray(b, 'RGBA'), round(w * k), round(h * k), 70); c = canvas(80, 64); x = (80 - q.width) // 2; c.alpha_composite(q.crop((0, 0, q.width, min(64, q.height))), (x, 0)); L.append(c)
sheet(L, 'fp')
