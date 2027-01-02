"""The guns in the hand: models (arms.c) -> dots -> src/guns.h (python3 draw.py; under a minute).   draw.py sheet   only the picture of all of them.
Every picture is the gun with empty sockets; the crystals lie in a second small picture over it, in eight greys, so that any crystal can sit in any socket."""
import sys; from pix import *; from squeeze import squeeze; from concurrent.futures import ThreadPoolExecutor
NG = 18; NAME = D + '/../../src/guns.h'; COLD, HOT, GEMS = 40, 8, 96; SHOW = np.array([(.05, 1, .12), (1, .2, .02), (.03, .42, 1)])
def quant(c, n): im = Image.fromarray((np.clip(c, 0, 1).reshape(1, -1, 3) * 255 + .5).astype(np.uint8)).quantize(n, method=Image.Quantize.MAXCOVERAGE, kmeans=4, dither=0); i = np.asarray(im).reshape(-1); p = np.array((im.getpalette() + [0] * 768)[:n * 3]).reshape(n, 3) / 255; u = np.unique(i); inv = np.zeros(n, int); inv[u] = np.arange(len(u)); return p[u], inv[i]
def gemcol(v, t): w = np.clip((v - .75) / .25, 0, 1) * .35; return np.clip(v * ((.42 + .66 * np.sqrt(t)) * (1 - w) + 1.05 * w), 0, 1)
def one(n):
    g = ORDER[n]; L = []
    for f in range(FRAMES[g]):
        a, m = raw(g, f, 0); b, _ = raw(g, f, 2); c, on, hot, _ = down(a); c2, _, _, k = down(b); L.append((c, on, hot, c2.mean(-1), k, m))
    p0, i0 = quant(np.vstack([c[on & ~h] for c, on, h, *_ in L]), COLD); o = np.argsort(p0 @ (.3, .59, .11)); inv = np.argsort(o); p0, i0 = p0[o], inv[i0]; hs = np.vstack([c[h] for c, on, h, *_ in L]); p1, i1 = quant(hs, HOT) if len(hs) else (np.zeros((0, 3)), np.zeros(0, int)); o = np.argsort(p1 @ (.3, .59, .11)) if len(hs) else []; inv = np.argsort(o) if len(hs) else []; p1, i1 = (p1[o], inv[i1]) if len(hs) else (p1, i1)
    pal = np.vstack([np.zeros((1, 3)), p0, p1]); hot0 = 1 + len(p0); F = []; a = b = 0
    for c, on, h, v, k, m in L:
        I = np.zeros(on.shape, np.uint8); q = on & ~h; I[q] = 1 + i0[a:a + q.sum()]; a += q.sum(); I[h] = hot0 + i1[b:b + h.sum()]; b += h.sum(); O = np.where(k > 0, 1 + (k - 1) * 8 + np.clip(np.round((v - .3) * 10), 0, 7).astype(int), 0).astype(np.uint8); F.append((I, O, m))
    return pal, hot0, F
def whole(pal, I, O, bg):
    q = np.where((I > 0)[..., None], pal[I], bg); s, l = (O.astype(int) - 1) // 8, (O.astype(int) - 1) % 8; return np.where((O > 0)[..., None], gemcol((.3 + .1 * l)[..., None], SHOW[np.maximum(s, 0)]), q)
if __name__ == '__main__':
    build()
    with ThreadPoolExecutor(3) as ex: L = list(ex.map(one, range(NG)))
    bg = np.array((.27, .24, .23)); rows = []
    for p, h, F in L: im = [whole(p, I, O, bg)[40:128, 40:140] for I, O, m in F]; im += [im[0] * 0] * (6 - len(im)); rows.append(np.hstack(im))
    S = os.path.expanduser('~/thumby-color/remaster_work/ring/tmp/guns_sheet.png'); Image.fromarray((np.repeat(np.repeat(np.vstack(rows), 2, 0), 2, 1) * 255).astype(np.uint8)).save(S)
    if 'sheet' in sys.argv: sys.exit()
    o = ['/* made by design/guns/draw.py from the models in design/guns/arms.c; packed, see unpack.inc */', '/* d: the gun with empty sockets; o: the crystals over it, 1 + socket * 8 + how bright; m: the muzzle */', 'typedef struct { const uint8_t *d, *o; uint8_t x, y, w, h, ox, oy, ow, oh, mx, my; } Gf;', 'enum { NGUN = %d, GUNGEM = %d };' % (NG, GEMS)]; H = {}; big = 0
    for g, (p, hot, F) in enumerate(L):
        fr = []; assert len(p) <= GEMS
        for f, (I, O, m) in enumerate(F):
            e = (I > 0) | (O > 0); ys, xs = np.where(e); x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1; b = I[y0:y1, x0:x1].T; n = 'gn%d_%d' % (g, f); H[n] = y1 - y0; o.append('static const uint8_t %s[%d]={%s};' % (n, b.size, ','.join(map(str, b.ravel())))); z = '0'; t = (0, 0, 0, 0); size = b.size
            if O.any(): ys, xs = np.where(O); u0, u1, v0, v1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1; b = O[v0:v1, u0:u1].T; z = 'gg%d_%d' % (g, f); H[z] = v1 - v0; o.append('static const uint8_t %s[%d]={%s};' % (z, b.size, ','.join(map(str, b.ravel())))); t = (u0 - x0, v0 - y0, u1 - u0, v1 - v0); size += b.size
            big = max(big, size); fr.append('{%s,%s,%s}' % (n, z, ','.join(map(str, (x0, y0, x1 - x0, y1 - y0) + t + (int(round(m[0])), int(round(m[1]))))))) 
        o.append('static const Gf gf%d[%d]={%s};' % (g, len(fr), ','.join(fr))); o.append('static const uint32_t gp%d[%d]={%s};' % (g, len(p), ','.join(str(int(a * 255 + .5) << 16 | int(b * 255 + .5) << 8 | int(c * 255 + .5)) for a, b, c in p)))
    every = lambda s: ','.join(s % g for g in range(NG)); tail = ['static const Gf *const GUNF[NGUN]={%s};' % every('gf%d'), 'static const uint32_t *const GUNP[NGUN]={%s};' % every('gp%d'), 'static const Od *const GUNO[NGUN]={%s};' % every('&go%d'), 'static const uint8_t GUNN[NGUN]={%s}, GUNC[NGUN]={%s}, GUNH[NGUN]={%s};' % (','.join(str(len(F) - 1) for _, _, F in L), ','.join(str(len(p)) for p, _, _ in L), ','.join(str(h) for _, h, _ in L))]
    open(NAME, 'w').write('\n'.join(o) + '\n'); squeeze(NAME, [(r'gn%d_\d+' % g, 'go%d' % g) for g in range(NG)] + [(r'gg\d+_\d+', 'gox')], lambda n: H[n]); open(NAME, 'a').write('\n'.join(tail) + '\nenum { GUNMOST = %d };\n' % big); print('most dots in one', big)
