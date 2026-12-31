"""The place: the deck of a half-cut ship at a breakers' shore, at dusk.  Writes src/place_deck.h: one set of
pictures with two sets of colours, painted dusk and ink night, so that one can run into the other."""
import sys, os, numpy as np
from PIL import Image, ImageDraw, ImageFilter
from build import kmeans, rgb, ss, lerp, TMP
from scipy.spatial import cKDTree
W, H, S = 512, 72, 4; HOR = 54; rs = np.random.RandomState(7)
def noise(w, h, sx, sy, seed, oct=4):
    r = np.random.RandomState(seed); o = np.zeros((h, w)); a = 1; t = 0
    for k in range(oct):
        gx, gy = max(2, int(w / sx * 2 ** k)), max(2, int(h / sy * 2 ** k)); g = r.rand(gy + 1, gx); g = np.concatenate([g, g[:, :1]], 1); y = np.linspace(0, gy - 1e-3, h); x = np.linspace(0, gx, w, endpoint=False); yi, xi = y.astype(int), x.astype(int); fy, fx = (y - yi)[:, None], (x - xi)[None]; fy, fx = fy * fy * (3 - 2 * fy), fx * fx * (3 - 2 * fx)
        o += a * ((g[yi][:, xi] * (1 - fx) + g[yi][:, xi + 1] * fx) * (1 - fy) + (g[yi + 1][:, xi] * (1 - fx) + g[yi + 1][:, xi + 1] * fx) * fy); t += a; a *= .5
    return o / t
LOOKS = [dict(sky=['1a2140', '3a3a66', '7a4a72', 'c86a52', 'f2a45a'], sun='ffe2a0', dark='1b1a2c', mid='4a3550', haze='c07060', sea='6a4a5c'),
         dict(sky=['04050a', '070a14', '0c1424', '16304a', '2a6a8a'], sun='c8f4ff', dark='010205', mid='060c18', haze='123048', sea='06101c')]
def pano(k):
    global rs; rs = np.random.RandomState(7)
    L = LOOKS[k]; w, h = W * S, H * S; y = np.linspace(0, 1, h)[:, None] * (H / HOR); st = [0, .35, .62, .84, 1.0]; cols = [rgb(c) for c in L['sky']]; im = np.zeros((h, w, 3))
    for c in range(3): im[:, :, c] = np.interp(y, st, [q[c] for q in cols])
    X, Y = np.meshgrid(np.arange(w) / S, np.arange(h) / S); sx, sy = 150, HOR - 9; d = np.hypot((X - sx) * .8, Y - sy)
    im = lerp(im, rgb(L['sun']), .75 * np.exp(-(d / 26) ** 1.2)); im = lerp(im, rgb(L['sun']), ss(7.5, 6.5, d))
    X2, Y2 = X, Y + 1.5 * np.sin(X * 2 * np.pi / 256 + 1); n = noise(w, h * 2, 210, 30, 3, 3); n = n[np.clip((Y2 * S + h / 2).astype(int), 0, 2 * h - 1), np.arange(w)[None]]; top = ss(3, 22, Y); sunny = 1 - .9 * np.exp(-(d / 17) ** 2); cl = ss(.52, .80, n) * ss(HOR + 2, HOR - 14, Y) * .55 * top * sunny; edge = (ss(.50, .62, n) - ss(.62, .80, n)) * .6 * top * sunny; im = lerp(im, lerp(rgb(L['mid']), rgb(L['haze']), ss(5, HOR, Y)), cl * .8); im = lerp(im, rgb(L['sun']), edge * .55 * np.exp(-(np.abs(X - sx) / 150) ** 2) * ss(4, 40, Y))
    if k == 1:                                       # night: a moon and stars
        for _ in range(0): a, b = rs.randint(w), rs.randint(int(h * .55)); im[b:b + 2, a:a + 2] = .5 + .4 * rs.rand()
    # sea
    sea = Y > HOR; g = noise(w, h, 60, 1.2, 9, 3); im = np.where(sea[..., None], lerp(rgb(L['sea']) * .8, rgb(L['sky'][4]), np.clip(.55 * np.exp(-((X - sx) / 46) ** 2) + .25, 0, 1) * ss(.42, .62, g)), im)
    p = Image.fromarray((np.clip(im, 0, 1) * 255).astype(np.uint8)); 
    def layer(col, fn, blur=0, a=1.0):
        nonlocal p; m = Image.new('L', (w, h), 0); fn(ImageDraw.Draw(m)); m = m.filter(ImageFilter.GaussianBlur(blur)) if blur else m; c = Image.new('RGB', (w, h), tuple(int(v * 255) for v in col)); p = Image.composite(c, p, m.point(lambda v: int(v * a)))
    P = lambda *q: [(x * S, y * S) for x, y in q]
    def wrap(fn, xs):
        def f(d):
            for x in xs:
                for o in (-W, 0, W): fn(d, x + o)
        return f
    # far shore: chimneys, hulls
    def far(d):
        for i in range(60):
            x = rs.rand() * W; b = 3 + rs.rand() * 10; hh = 1.5 + rs.rand() ** 2 * 6; d.rectangle([x * S, (HOR - hh) * S, (x + b) * S, (HOR + 1) * S], fill=255)
        for i in range(9): x = rs.rand() * W; d.rectangle([x * S, (HOR - 10 - rs.rand() * 6) * S, (x + 1.0) * S, HOR * S], fill=255)
    layer(lerp(rgb(L['haze']), rgb(L['mid']), .55), far, 2, .85)
    # wrecks: a bow standing up, a hull cut open to its ribs
    def bow(d, x):
        d.polygon(P((x, HOR + 5), (x - 13, HOR - 22), (x - 9, HOR - 24), (x + 8, HOR - 19), (x + 58, HOR - 13), (x + 64, HOR + 5)), fill=255); d.rectangle([(x + 34) * S, (HOR - 27) * S, (x + 48) * S, (HOR - 12) * S], fill=255); d.rectangle([(x + 39) * S, (HOR - 34) * S, (x + 43) * S, (HOR - 20) * S], fill=255); d.line(P((x + 20, HOR - 17), (x + 20, HOR - 36), (x - 8, HOR - 23)), fill=255, width=2)
    def ribs(d, x):
        for i in range(9):
            q = x + i * 9.0; hh = 25 - abs(i - 3) * 1.8; pts = [(q + 5.5 * np.sin(t * 1.5) , HOR + 4 - hh * t) for t in np.linspace(0, 1, 9)]; d.line(P(*pts), fill=255, width=int(1.6 * S)); 
        d.line(P((x - 2, HOR + 3), (x + 78, HOR + 3)), fill=255, width=3 * S); d.line(P((x + 2, HOR - 7), (x + 74, HOR - 6)), fill=255, width=S)
    def crane(d, x):
        d.polygon(P((x - 5, HOR + 4), (x - 1.3, HOR - 34), (x + 1.3, HOR - 34), (x + 5, HOR + 4), (x + 3, HOR + 4), (x, HOR - 24), (x - 3, HOR + 4)), fill=255); d.polygon(P((x - 14, HOR - 33), (x + 46, HOR - 39), (x + 46, HOR - 37.6), (x - 14, HOR - 30.5)), fill=255); d.line(P((x, HOR - 44), (x + 40, HOR - 38)), fill=255, width=2); d.line(P((x, HOR - 44), (x - 12, HOR - 32)), fill=255, width=2); d.line(P((x, HOR - 34), (x, HOR - 44)), fill=255, width=S); d.line(P((x + 38, HOR - 38), (x + 38, HOR - 16)), fill=255, width=2); d.rectangle([(x + 35) * S, (HOR - 17) * S, (x + 41) * S, (HOR - 13) * S], fill=255)
        for i in range(8): d.line(P((x - 4 + i * .4, HOR + 2 - i * 4.4), (x + 4 - i * .4, HOR - 3 - i * 4.2)), fill=255, width=2)
    layer(lerp(rgb(L['mid']), rgb(L['haze']), .25), wrap(crane, [44, 330]), .8, .95); layer(lerp(rgb(L['mid']), rgb(L['haze']), .12), wrap(bow, [215, 470]), .8)
    layer(lerp(rgb(L['mid']), rgb(L['haze']), .42), wrap(ribs, [92, 372]), 2.4, .62); layer(lerp(rgb(L['dark']), rgb(L['mid']), .6), wrap(crane, [268]), 1, .9)
    a = np.asarray(p, float) / 255; haze = ss(HOR - 20, HOR + 1, Y) * ss(HOR + 9, HOR + 1, Y); a = lerp(a, rgb(L['haze']), .30 * haze * (.5 + .5 * np.exp(-((X - sx) / 90) ** 2)))
    # smoke
    q = np.asarray(p, float) * 0; n2 = noise(w, h, 90, 22, 21); sm = ss(.55, .8, n2) * np.exp(-(((X - 400) / 60) ** 2 + ((Y - 22) / 16) ** 2)); a = lerp(a, rgb(L['mid']), sm * .7)
    a = a.reshape(H, S, W, S, 3).mean((1, 3))
    return a
def floor(k):
    n = 128; X, Y = np.meshgrid(np.arange(n), np.arange(n)); base = [rgb('6b6470'), rgb('1c2230')][k]; g = noise(n, n, 40, 40, 5); im = np.tile(base, (n, n, 1)) * (.82 + .36 * g)[..., None]; rust = [rgb('8a5a44'), rgb('10141e')][k]; r = noise(n, n, 22, 26, 8); im = lerp(im, rust, ss(.50, .72, r) * .7)
    seam = np.zeros((n, n)); 
    for y0 in (0, 64): seam = np.maximum(seam, np.abs((Y - y0 + 64) % 128 - 64) < 1)
    row = Y // 64; seam = np.maximum(seam, np.abs((X - row * 64 + 64) % 128 - 64) < 1); im[seam > 0] *= .38; hi = np.roll(seam, 1, 0) + np.roll(seam, 1, 1); im[(hi > 0) & (seam == 0)] = np.minimum(1, im[(hi > 0) & (seam == 0)] * 1.35)
    for a in range(0, 128, 16):
        for y0 in (5, 59, 69, 123):
            im[y0, (a + 6) % 128] = np.minimum(1, im[y0, (a + 6) % 128] * 1.7); im[(y0 + 1) % 128, (a + 7) % 128] *= .55
    # raised tread, only here and there
    tr = ((X + Y) % 8 == 0) & ((X // 4 + Y // 4) % 2 == 0) | ((X - Y) % 8 == 0) & ((X // 4 + Y // 4) % 2 == 1); m = (Y // 64 + X // 64) % 2 == 0; im[tr & m] = np.minimum(1, im[tr & m] * 1.18)
    wetm = noise(n, n, 44, 44, 31); wet = wetm > .535; im[wet] *= .62; return im, wet
def wall(k):
    w, h = 128, 32; X, Y = np.meshgrid(np.arange(w), np.arange(h)); base = [rgb('7a4038'), rgb('141a28')][k]; r = noise(w, h, 24, 30, 4); im = np.tile(base, (h, w, 1)) * (.75 + .5 * r)[..., None]; im = lerp(im, [rgb('3a2a30'), rgb('05070c')][k], ss(.45, .7, noise(w, h, 10, 40, 6)) * .7)
    im[Y < 3] = [rgb('b08070'), rgb('2c5a78')][k]; im[Y == 3] *= .35; rib = (X % 32) < 3; im[rib] *= 1.35; im[(X % 32) == 3] *= .4; im[(Y == 27) | (Y == 28)] *= 1.3; im[Y == 29] *= .4; im *= (1.1 - .5 * Y / h)[..., None]
    for x in range(0, 128, 8): im[8, x + 5] = np.minimum(1, im[8, x + 5] * 1.7); im[23, x + 5] = np.minimum(1, im[23, x + 5] * 1.7)
    return np.clip(im, 0, 1)
if __name__ == '__main__':
    here = os.path.dirname(os.path.abspath(__file__)); wide = lambda d, n: np.concatenate([d, n * 1.6], -1)      # both colourings at once; night differences are small, so they count more
    def q(a, b, n):
        t = wide(a.reshape(-1, 3), b.reshape(-1, 3)); pal = kmeans(t, n); return pal[:, :3], pal[:, 3:] / 1.6, cKDTree(pal).query(t)[1]
    D, N = pano(0), pano(1); Image.fromarray((np.clip(np.concatenate([D, N]), 0, 1) * 255).astype(np.uint8)).resize((2048, 576), 0).save(TMP + 'pano.png'); pd, pn, pi = q(D, N, 256)
    F, wet = floor(0); Fn, _ = floor(1); a1, b1, i1 = q(F[~wet], Fn[~wet], 32); a2, b2, i2 = q(F[wet], Fn[wet], 32); fi = np.zeros((128, 128), int); fi[~wet] = i1; fi[wet] = 32 + i2; fd, fn = np.zeros((64, 3)), np.zeros((64, 3)); fd[:len(a1)] = a1; fd[32:32 + len(a2)] = a2; fn[:len(b1)] = b1; fn[32:32 + len(b2)] = b2
    m2 = F.reshape(64, 2, 64, 2, 3); m2 = np.median(np.median(m2, 3), 1); m2 = .5 * m2 + .5 * (np.roll(m2, 1, 0) + np.roll(m2, -1, 0) + np.roll(m2, 1, 1) + np.roll(m2, -1, 1)) / 4; w2 = wet.reshape(64, 2, 64, 2).mean((1, 3)) > .5
    f2i = np.where(w2, 32 + cKDTree(a2).query(m2.reshape(-1, 3))[1].reshape(64, 64), cKDTree(a1).query(m2.reshape(-1, 3))[1].reshape(64, 64)); wd, wn, wi = q(wall(0), wall(1), 64)
    A = lambda n, v: 'static const uint8_t pl_%s[%d] = {%s};' % (n, len(v), ','.join(map(str, v))); c8 = lambda p, n: [int(round(np.clip(v, 0, 1) * 255)) for r in np.concatenate([p, np.zeros((n - len(p), 3))]) for v in r]
    open(here + '/../src/place_deck.h', 'w').write('\n'.join(['/* made by design/place.py - do not edit */', A('pano', pi), A('floor', fi.ravel()), A('far', f2i.ravel()), A('wall', wi)] + [A(n + str(k), c8(p, m)) for n, m, pp in (('pp', 256, (pd, pn)), ('fp', 64, (fd, fn)), ('wp', 64, (wd, wn))) for k, p in enumerate(pp)] + ['static const Place place_deck = { pl_pano, pl_floor, pl_far, pl_wall, { pl_pp0, pl_pp1 }, { pl_fp0, pl_fp1 }, { pl_wp0, pl_wp1 }, %d };' % HOR]) + '\n')
