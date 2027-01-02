"""Everything that is drawn, into src/pics.h.  bake.py [quick]: quick uses the creature pictures made before"""
import numpy as np, subprocess, os, sys, pickle; from concurrent.futures import ThreadPoolExecutor; from PIL import Image
import tex, foes; D = os.path.dirname(os.path.abspath(__file__)); C = os.path.expanduser('~/.cache/fallingring'); os.makedirs(C, exist_ok=True); SC = os.environ.get('OUT', C)
sys.path.insert(0, D + '/../guns'); import pix as gunpix
def cc(n): subprocess.run(['gcc', '-O3', '-ffast-math', '-march=native', '-fopenmp', '-w', f'{D}/{n}.c', '-lm', '-o', f'{C}/{n}'], check=True)
def quant(rgb, n):      # rgb float n x 3 -> palette, indices
    im = Image.fromarray((np.clip(rgb, 0, 1).reshape(1, -1, 3) * 255 + .5).astype(np.uint8)); q = im.quantize(n, method=Image.Quantize.MEDIANCUT, kmeans=3, dither=Image.Dither.NONE); p = np.array(q.getpalette()[:n * 3] + [0] * (3 * n))[:n * 3].reshape(n, 3); return p, np.asarray(q).reshape(-1)
out = []; W = out.append
def arr(t, name, v, per=40): v = [int(x) for x in v]; W(f'static const {t} {name}[{len(v)}] = {{\n' + '\n'.join(','.join(map(str, v[i:i + per])) + ',' for i in range(0, len(v), per)) + '\n};')
def pal(name, p): arr('uint32_t', name, [(int(r) << 16) | (int(g) << 8) | int(b) for r, g, b in p], 12)
size = {}
def textures(s):
    o = tex.section(s); pix, hot = [], []
    for n in tex.NAMES:
        a, e = o[n]; c, g = tex.down(a * 1.05 + e), tex.down(e)
        for m in range(4):
            k = tex.crisp(tex.tone(c), .5 if m == 0 else .25); pix.append(k.reshape(-1, 3)); hot.append((g.max(-1) > .30).reshape(-1)); h = c.shape[0] // 2; c = c.reshape(h, 2, h, 2, 3).mean((1, 3)); g = g.reshape(h, 2, h, 2, 3).mean((1, 3))
    pix, hot = np.vstack(pix), np.concatenate(hot); p0, i0 = quant(pix[~hot], 224); p1, i1 = quant(pix[hot], 32); ix = np.zeros(len(pix), int); ix[~hot] = i0; ix[hot] = i1 + 224; arr('uint8_t', f'TEX_{s}', ix); pal(f'PAL_{s}', np.vstack([p0, p1])); size[f'tex{s}'] = len(ix); return np.vstack([p0, p1])[ix].reshape(-1, 3)
def sky(s):
    q = np.frombuffer(subprocess.run([C + '/sky', str(s)], capture_output=True, check=True).stdout, np.float32).reshape(512, 1920, 4)[..., :3].copy(); hot = np.clip(q - 1.1, 0, 4); b = hot.copy()
    for ax in (0, 1):
        k = np.exp(-np.arange(-24, 25) ** 2 / 200.); k /= k.sum(); b = np.apply_along_axis(lambda v: np.convolve(np.pad(v, 24, 'edge'), k, 'valid'), ax, b)
    c = tex.tone((q + b * .5) * .85).reshape(128, 4, 480, 4, 3).mean((1, 3)); f = tex.crisp(c, .4); k = np.roll(f, 112, 1)[:, :224]; f = f[:, 112:368]      # before you, behind you
    p, ix = quant(np.vstack([f.reshape(-1, 3), k.reshape(-1, 3)]), 255); arr('uint8_t', f'SKY_{s}', ix); pal(f'SKYP_{s}', p); size[f'sky{s}'] = len(ix); A = p[ix].astype(np.uint8); Image.fromarray(np.hstack([A[:32768].reshape(128, 256, 3), A[32768:].reshape(128, 224, 3)])).save(SC + f'/sky{s}.png')
def sprites(s, quick):
    f = C + f'/foe{s}.pkl'
    if not (quick and os.path.exists(f)): pickle.dump([foes.one(s, a, k, n) for a, k, n in foes.FRAMES], open(f, 'wb'))
    return pickle.load(open(f, 'rb'))
def thing(i, n, sc): return np.frombuffer(subprocess.run([C + '/things', str(i), str(n * sc)], capture_output=True, check=True).stdout, np.float32).reshape(n * sc, n * sc, 4), n, sc
def gun(g, n, sc, half, yaw, pitch):      # g: the order in the game
    a = np.frombuffer(subprocess.run([gunpix.B, str(gunpix.ORDER[g]), '100', str(n * sc), str(half), str(yaw), str(pitch)], capture_output=True, check=True).stdout, np.float32).reshape(n * sc, n * sc, 4).copy(); m = a[..., 3].astype(int) - 1; a[m >= gunpix.GEM, :3] *= .12; a[..., 3] = (a[..., 3] > 0) * 1. + np.isin(m, [gunpix.GLOW, gunpix.CELL]); return a, n, sc
def fit(g, n, sc, yaw, pitch):      # as large as the square allows
    h = 30.; k = gun(g, 48, 4, h, yaw, pitch)[0][..., 3] > 0; ys, xs = np.where(k); m = k.shape[0]; r = max(abs(xs - m / 2).max(), abs(ys - m / 2).max()) / (m / 2); return gun(g, n, sc, h * r * 1.04, yaw, pitch)
def raw(g, w, h, sc, half, yaw, pitch, ox, oy):      # as it lies about, w x h dots; half: half the width, in the gun's measure
    n = max(w, h) * sc; a = np.frombuffer(subprocess.run([gunpix.B, str(gunpix.ORDER[g]), '100', str(n), str(half * max(w, h) / w), str(yaw), str(pitch), str(ox), str(oy)], capture_output=True, check=True).stdout, np.float32).reshape(n, n, 4).copy(); m = a[..., 3].astype(int) - 1; a[m >= gunpix.GEM, :3] *= .12; a[..., 3] = (a[..., 3] > 0) * 1. + np.isin(m, [gunpix.GLOW, gunpix.CELL]); y, x = (n - h * sc) // 2, (n - w * sc) // 2; return a[y:y + h * sc, x:x + w * sc]
def level(g, w, h, yaw, pitch, sc=12, ex=2.1, kk=.6):      # a gun on its side, as large as w x h allows, in the middle
    k = raw(g, 64, 64, 3, 40, yaw, pitch, 0, 0)[..., 3] > 0; ys, xs = np.where(k); x0, x1, y0, y1 = [(q - 96) * 80 / 192 for q in (xs.min(), xs.max() + 1, ys.min(), ys.max() + 1)]; a = raw(g, w, h, sc, max((x1 - x0) / 2, (y1 - y0) / 2 * w / h) * 1.03, yaw, pitch, (x0 + x1) / 2, -(y0 + y1) / 2)
    dn = lambda q: q.reshape(h, sc, w, sc, -1).mean((1, 3)); K = dn((a[..., 3:] > 0).astype(float)); hot = dn((a[..., 3:] > 1.5).astype(float))[..., 0] > .5; return tex.crisp(np.clip(dn(foes.tone(a[..., :3] * ex) * (a[..., 3:] > 0)) / np.maximum(K, .01), 0, 1), kk), K[..., 0] > .5, hot
def small(t, ex=.9, k=.7):
    G, n, sc = t; dn = lambda a: a.reshape(n, sc, n, sc, -1).mean((1, 3)); K = dn((G[..., 3:] > 0).astype(float)); hot = dn((G[..., 3:] > 1.5).astype(float))[..., 0] > .5; c = tex.crisp(np.clip(dn(foes.tone(G[..., :3] * ex) * (G[..., 3:] > 0)) / np.maximum(K, .01), 0, 1), k); return c, K[..., 0] > .5, hot
def crystal(t, n=48, sc=8):      # a six-sided stone with two points, seen a little from above, in greys: the game gives it the colour of the part. Four turns of 15 degrees are all of them
    y, x = np.mgrid[0:n * sc, 0:n * sc]; x = (x + .5) / sc - 24; y = 42 - 16.6 - (y + .5) / sc; P = np.radians(14); N = []
    for i in range(6):
        a = np.radians(60 * i + 15 * t + 4); c, s_ = np.cos(a), np.sin(a); N += [((c, 0, s_), 5.7), ((c * .82, .57, s_ * .82), 8.9), ((c * .82, -.57, s_ * .82), 8.9)]
    L = np.array([-.55, .62, -.56]); L /= np.linalg.norm(L); en = np.full(x.shape, -1e9); e2 = en.copy(); ex = -en; sh = np.zeros(x.shape); bk = np.zeros(x.shape)
    for m, d in N:
        m = np.array(m); m = np.array([m[0], m[1] * np.cos(P) - m[2] * np.sin(P), m[1] * np.sin(P) + m[2] * np.cos(P)]); z = (d - m[0] * x - m[1] * y) / (m[2] if abs(m[2]) > 1e-3 else 1e-3); l = m @ L
        if m[2] < 0: w = z > en; e2 = np.where(w, en, np.maximum(e2, z)); en = np.where(w, z, en); sh = np.where(w, .10 + .80 * max(l, 0) ** 1.3, sh)
        else: w = z < ex; ex = np.where(w, z, ex); bk = np.where(w, .16 * max(-l, 0) + .07 * (int(round(d * 10)) % 2), bk)
    k = en < ex; v = np.clip(sh + bk + .34 * (en - e2 < .5), 0, 1) * k; dn = lambda a: a.reshape(n, sc, n, sc).mean((1, 3)); K = dn(k.astype(float)); v = dn(v) / np.maximum(K, .01); return np.repeat((np.round(np.clip(v, .06, 1) * 11)[..., None] / 11) ** 1.7 * np.array([1, 1, 1.]), 3, 2)[..., :3], K > .5, K > .5
def things():      # your guns, then what lies about (48 wide, set into the 96 of the creatures)
    o = []
    for g in range(18):      # the guns as they lie about: modelled in design/guns
        c, k, h = (np.pad(a, [(7, 7), (1, 1)] + [(0, 0)] * (a.ndim - 2)) for a in level(g, 46, 34, 76, 12)); ys = np.where(k.any(1))[0]; s = 43 - ys[-1]; q = lambda a: np.pad(np.roll(a, s, 0), [(42, 6), (24, 24)] + [(0, 0)] * (a.ndim - 2)); o.append((q(c), q(k), q(h)))
    for i in (40, 41, 'a', 'b', 'c', 'd', 48, 49):
        c, k, g = small(thing(i, 48, 8)) if type(i) is int else crystal('abcd'.index(i)); q = lambda a: np.pad(a, [(42, 6), (24, 24)] + [(0, 0)] * (a.ndim - 2)); o.append((q(c), q(k), q(g)))
    c, k, g = small((np.frombuffer(subprocess.run([C + '/things', '107', '384', '1'], capture_output=True, check=True).stdout, np.float32).reshape(384, 384, 4), 48, 8), .5, .5); o.append((q(c), q(k), q(g)))      # the drone that flies beside you
    return o
HANG = list(range(15, 27)) + [60, 61, 62, 63, 64, 65, 66, 68, 69, 70, 71, 101, 109, 75, 76, 77, 79] + list(range(27, 32)) + [81, 82, 83, 84, 85, 86, 87, 111, 89, 104, 107, 92]      # in the order of the game: the drawings in things.c
def steel():      # what hangs in the 46 crystals, worn steel, 60 x 60, fifteen colours each, packed like the creatures, into src/stones.h
    import struct; from concurrent.futures import ThreadPoolExecutor as TP
    def one(i): return small((np.frombuffer(subprocess.run([C + '/things', str(i), '240', '1'], capture_output=True, check=True).stdout, np.float32).reshape(240, 240, 4), 60, 4), .38, .5)
    with TP(8) as t: R = list(t.map(one, HANG))
    pl, meta, pics, show = [], [], [], []
    for c, k, g in R:
        p, ix = quant(c[k], 15); p = np.vstack([p, np.zeros((15, 3))])[:15]; o = np.argsort(p @ [.3, .59, .11]); r = np.empty(15, int); r[o] = range(15); im = np.zeros((60, 60), np.uint8); im[k] = r[ix] + 1; p = np.vstack([np.zeros((1, 3)), p[o]]); pl += [(int(a) >> 3) << 11 | (int(b) >> 2) << 5 | int(d) >> 3 for a, b, d in p]
        ys, xs = np.where(k); x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1; q = im[y0:y1, x0:x1].T; meta.append((x0, x1 - x0, y0, y1 - y0)); pics.append((0, q.shape[1], q.size, q.tobytes())); show.append(p[im])
    subprocess.run(['gcc', '-O2', '-w', D + '/../guns/pack.c', '-lm', '-o', C + '/pack'], check=True); r = subprocess.run([C + '/pack'], input=struct.pack('i', len(pics)) + b''.join(struct.pack('3i', g, st, n) + p for g, st, n, p in pics), capture_output=True, check=True); print(r.stderr.decode().strip())
    od, q, at, data = r.stdout[:514], 514, [], bytearray()
    for _ in pics: n = struct.unpack_from('i', r.stdout, q)[0]; at.append(len(data)); data += r.stdout[q + 4:q + 4 + n]; q += 4 + n
    data += bytes(4); rows = lambda v, k: ',\n'.join(','.join(map(str, v[i:i + k])) for i in range(0, len(v), k))
    open(D + '/../../src/stones.h', 'w').write('/* made by design/art/bake.py, steel() */\nstatic const Od STOD = { %d, %d, { %s } };\nstatic const struct { uint16_t at; uint8_t x, w, y, h; } STAT[%d] = { %s };\nstatic const uint16_t STPAL[%d] = {\n%s };\nstatic const uint8_t STDAT[%d] = {\n%s };\n' % (od[0], od[1], ','.join(map(str, od[2:])), len(pics), ', '.join('{%d,%d,%d,%d,%d}' % (a, *m) for a, m in zip(at, meta)), len(pl), rows(pl, 16), len(data), rows(list(data), 60)))
    size['stones'] = len(data) + 2 * len(pl); print('crystal pictures', len(data), 'bytes'); Image.fromarray(np.vstack([np.hstack((show + [show[0] * 0] * 10)[a:a + 8]) for a in range(0, 48, 8)]).astype(np.uint8)).save(SC + '/stones.png')
def stones():      # what hangs in the crystals: 60 x 60, sixteen colours each
    steel()
    ic, ip = [], []
    for g in range(18):      # the guns on the crystal screen, 44 x 15, level, sixteen colours each, 0 is nothing
        c, k, _ = level(g, 44, 15, 86, 4, 16); p, ix = quant(c[k], 15); im = np.zeros(k.shape, int); im[k] = ix + 1; p = np.vstack([np.zeros((1, 3)), p]); ip += [(int(a) >> 3) << 11 | (int(b) >> 2) << 5 | int(d) >> 3 for a, b, d in p]; v = im.reshape(-1); ic += list(v[0::2] | v[1::2] << 4)
    arr('uint8_t', 'GUNICON', ic); arr('uint16_t', 'GUNICONP', ip, 16)
def pack(name, fr):
    px = np.vstack([c[k & ~g] for c, k, g in fr]); hx = np.vstack([c[k & g] for c, k, g in fr]); p0, i0 = quant(px, 224); p1, i1 = quant(hx, 24); pal(f'FPAL_{name}', np.vstack([p0, p1, np.zeros((8, 3))])); a = b = 0; pix, cols, meta = [], [], []
    for c, k, g in fr:
        im = np.full(k.shape, 255); n = (k & ~g).sum(); im[k & ~g] = i0[a:a + n]; a += n; n = (k & g).sum(); im[k & g] = i1[b:b + n] + 224; b += n; xs = np.where(k.any(0))[0]; x0, x1 = xs[0], xs[-1] + 1; meta.append((len(cols), x0, x1 - x0, k.shape[0]))
        for x in range(x0, x1):
            ys = np.where(im[:, x] != 255)[0]
            if len(ys): cols.append((ys[0] << 24) | len(pix)); pix += list(im[ys[0]:ys[-1] + 1, x])
            else: cols.append(len(pix))
    cols.append(len(pix)); arr('uint8_t', f'FPIX_{name}', pix); arr('uint32_t', f'FCOL_{name}', cols, 16); W(f'static const Pic FPIC_{name}[{len(meta)}] = {{ ' + ', '.join('{%d,%d,%d,%d}' % m for m in meta) + ' };'); size['foe' + name] = len(pix) + 4 * len(cols)
if __name__ == '__main__':
    quick = 'quick' in sys.argv; subprocess.run(['true'])
    with ThreadPoolExecutor(3) as ex: list(ex.map(cc, ['ring', 'foes', 'sky', 'things']))
    gunpix.build(); foes.BIN = C + '/foes'; W('/* made by design/art/bake.py */\n#include <stdint.h>\ntypedef struct { uint16_t at; uint8_t x, w, h; } Pic;'); W('enum { ' + ', '.join('T_' + n.upper() for n in tex.NAMES) + ', NTEX };')
    for s in range(3): textures(s); sky(s); pack(str(s), sprites(s, quick))
    pack('G', things()); stones(); open(D + '/../../src/pics.h', 'w').write('\n'.join(out) + '\n'); print(size, sum(size.values()))
