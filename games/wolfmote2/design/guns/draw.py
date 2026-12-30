#!/usr/bin/env python3
"""Models -> pixels -> src/guns.h.   python3 draw.py       all, about four minutes;   draw.py 3 5  those two again, the rest from the saved pixels;   draw.py keep  none
Each gun keeps one palette; each frame is cut to its own edges and packed (runs and repeats), and unpacked into memory when it is shown."""
import sys, json; from look import *; from pix import convert
from scipy.ndimage import gaussian_filter
FR = {0: 14, 1: 14, 2: 15, 3: 17, 4: 20, 5: 16, 6: 13, 7: 18, 8: 18}
from lz import pack
def ramp(v, R): v = np.clip(v, 0, .999) * (len(R) - 1); i = v.astype(int); f = (v - i)[..., None]; R = np.array(R, float); return R[i] * (1 - f) + R[np.minimum(i + 1, len(R) - 1)] * f
FIRE = [(0, 0, 0), (60, 14, 4), (150, 48, 8), (232, 110, 20), (255, 180, 60), (255, 232, 150), (255, 255, 236)]; BLUE = [(0, 0, 0), (4, 14, 60), (8, 54, 150), (20, 120, 230), (90, 195, 255), (190, 240, 255), (250, 255, 255)]
def star(N, lobes, seed, cores=((0, 0),), wide=1., R=FIRE, power=1.4):
    r = np.random.RandomState(seed); S = 4; y, x = np.mgrid[0:N * S, 0:N * S]; x = (x + .5) / S - N / 2; y = (y + .5) / S - N / 2; v = np.zeros(x.shape)
    for cx, cy in cores:
        dx, dy = (x - cx) / wide, y - cy; t = np.arctan2(dx, -dy); d = np.hypot(dx, dy) / (N / 2 - abs(cx) - 1); L = np.full(t.shape, .30)
        for i in range(lobes): a = i * 6.2832 / lobes + r.uniform(-.28, .28); w = r.uniform(.13, .24); l = r.uniform(.62, 1.0); q = (t - a + 3.1416) % 6.2832 - 3.1416; L = np.maximum(L, l * np.exp(-(q / w) ** 2 * (.35 + d)))
        v = np.maximum(v, np.clip(1.12 - (d / L) ** power, 0, 1)); v = np.maximum(v, np.clip(1.25 - d / .24, 0, 1) ** .7)
    v = v.reshape(N, S, N, S).mean((1, 3)); v = np.floor(v * 9 + .5) / 9; return ramp(v, R)
def smoke(N, H, n, seed, drift, r0, r1):
    r = np.random.RandomState(seed); P = [(r.uniform(-.5, .5), r.uniform(-.4, .4), r.uniform(.7, 1.2), r.uniform(-1, 1)) for _ in range(9)]; o = []
    for f in range(n):
        t = f / (n - 1); y, x = np.mgrid[0:H, 0:N].astype(float); v = np.zeros((H, N)); R = r0 + (r1 - r0) * t
        for i, (a, b, s, w) in enumerate(P): cy = H - 4 - R * .7 - t * drift * (.6 + .5 * i / 9) + b * R; cx = N / 2 + a * R * 1.7 + w * 3 * t; v = np.maximum(v, np.clip(1.25 - np.hypot(x - cx, (y - cy)) / (R * s * (.55 + .45 * t)), 0, 1))
        v = gaussian_filter(v, .5) * (1 - t) ** .8 * .8; o.append(np.floor(np.clip(v, 0, 1) * 7 + .5).astype(np.uint8))
    return o
def jet(N, H, seed):      # burning fuel leaving the nozzle: a tongue that swells upwards from its foot
    r = np.random.RandomState(seed); S = 4; y, x = np.mgrid[0:H * S, 0:N * S]; x = (x + .5) / S - N / 2; y = H - 6 - (y + .5) / S; v = np.zeros(x.shape); p = r.uniform(0, 6, 3)
    for i in range(9): t = i / 8.; R = 3.5 + 11 * t ** .8 * (1 - .35 * t); cx = (np.sin(t * 5 + p[0]) * 3.2 + r.uniform(-1, 1)) * t; cy = t * (H - 22); v = np.maximum(v, np.clip(1.5 - .75 * t - np.hypot(x - cx, (y - cy) * .85) / R, 0, 1.0))
    v = v.reshape(H, S, N, S).mean((1, 3)); v = np.floor(v * 8 + .5) / 8; return ramp(v, FIRE)
STEELR = [(0, 0, 0), (18, 22, 34), (54, 64, 88), (110, 124, 150), (176, 190, 208), (232, 238, 244)]
def slash(k):      # the streak the edge leaves behind it, 96 by 96 from the corner of the screen: widest at the blade, gone at its tail
    S = 4; N = 96; y, x = np.mgrid[0:N * S, 0:N * S]; x = (x + .5) / S; y = (y + .5) / S; cx, cy, a0, a1, R = ((60, 62, 29, 80, 64), (51, 83, 20, 64, 55))[k]; a = np.degrees(np.arctan2(cy - y, cx - x)); d = R - np.hypot(x - cx, y - cy); t = np.clip((a1 - a) / (a1 - a0), 0, 1); w = 15 * t ** 1.3 + .01; on = (d > 0) & (d < w) & (a > a0) & (a < a1); v = np.where(on, np.clip(1 - d / w, 0, 1) ** .8, 0) * t ** .7 * .95
    v = v.reshape(N, S, N, S).mean((1, 3)); return ramp(np.floor(v * 7 + .5) / 7, STEELR)
if __name__ == '__main__':
    build(); out = ['/* made by design/guns/draw.py from the models in design/guns */', 'typedef struct { const uint8_t *d; uint8_t x, y, w, h, mx, my; } Gf;', 'typedef struct { const Gf *f; const uint32_t *pal; } Gun;']; tot = 0
    def arr(n, a, t='uint8_t'): out.append('static const %s %s[%d]={%s};' % (t, n, len(a), ','.join(str(int(v)) for v in a)))
    for g, n in FR.items():
        z = np.load(W + '/g%d.npz' % g) if len(sys.argv) > 1 and (sys.argv[1] == 'keep' or str(g) not in sys.argv[1:]) else 0; p, I, M = (z['p'], list(z['I']), list(z['m'])) if z else convert(g, n); np.savez_compressed(W + '/g%d.npz' % g, p=p, I=np.array(I), m=np.array(M)); arr('gp%d' % g, [0] + [int(a) << 16 | int(b) << 8 | int(c) for a, b, c in np.round(p[1:] * 255)], 'uint32_t'); L = []; sz = 0; rawn = 0
        for f, q in enumerate(I):
            ys, xs = np.where(q); x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1; b = pack(q[y0:y1, x0:x1].tobytes()); arr('g%d_%d' % (g, f), b); m = M[f]; L.append('{g%d_%d,%d,%d,%d,%d,%d,%d}' % (g, f, x0, y0, x1 - x0, y1 - y0, np.clip(round(m[0]), 0, 127), np.clip(round(m[1]), 0, 127))); sz += len(b); rawn += (x1 - x0) * (y1 - y0)
        out.append('static const Gf gf%d[%d]={%s};' % (g, n, ','.join(L))); tot += sz; print('gun', g, n, 'frames', rawn, '->', sz, 'bytes')
    def add(name, ims):
        N = ims[0].shape[1]; H = ims[0].shape[0]; px = np.concatenate([i.reshape(-1, 3) for i in ims]); u = np.unique(np.round(px).astype(int), axis=0); u = u[u.sum(1) > 6]; arr(name + '_pal', [0] + [a << 16 | b << 8 | c for a, b, c in u], 'uint32_t'); ix = {tuple(c): i + 1 for i, c in enumerate(u)}; fr = []; sz2 = 0
        for i, m in enumerate(ims): q = np.array([[ix.get(tuple(c), 0) for c in r] for r in np.round(m).astype(int)]); b = pack(np.asarray(q.T, np.uint8).tobytes()); sz2 += len(b); arr('%s_%d' % (name, i), b); fr.append('{{%s_%d,0,0},0,0,%d,%d}' % (name, i, N, H))
        out.append('static const Fr %s_f[%d]={%s}; static const Sp %s={%s_f,%s_pal,%d,%d,%d,0};' % (name, len(ims), ','.join(fr), name, name, name, len(ims), N, H)); return sz2
    tot += add('fl_pistol', [star(38, 6, 3), star(38, 5, 8), star(38, 6, 14)]); tot += add('fl_double', [star(86, 9, 5, ((-6, 0), (7, 1)), 1.15), star(86, 7, 11, ((-5, -4), (6, -4)), 1.0, power=.9) * .8]); tot += add('fl_plasma', [star(48, 6, 21, R=BLUE), star(48, 7, 27, R=BLUE), star(48, 6, 33, R=BLUE)])
    tot += add('fl_smg', [star(34, 5, 41), star(34, 6, 44), star(34, 5, 47)]); tot += add('fl_pump', [star(62, 8, 52, power=1.1), star(62, 6, 55, power=.9) * .8]); tot += add('fl_chain', [star(52, 7, 61, ((-3, 1), (3, -1))), star(52, 6, 64, ((-2, -3), (2, 3))), star(52, 7, 67, ((3, 1), (-3, 0)))]); tot += add('fl_cannon', [star(90, 11, 71, power=1.1), star(90, 8, 75, power=.8) * .85]); tot += add('fl_flame', [jet(46, 46, s) for s in (3, 5, 8)]); tot += add('fl_slash', [slash(0), slash(1)])
    for nm, a in (('sm_pump', smoke(40, 42, 5, 24, 18, 6, 12)), ('sm_chain', smoke(26, 40, 6, 27, 20, 3, 8)), ('sm_cannon', smoke(68, 60, 7, 31, 20, 11, 20)), ('sm_pistol', smoke(22, 34, 5, 2, 15, 3, 6)), ('sm_double', smoke(52, 52, 6, 4, 18, 8, 15)), ('sm_vent', smoke(28, 34, 5, 7, 16, 3, 7))): B = [pack(i.tobytes()) for i in a]; [arr('%s_%d' % (nm, k), b) for k, b in enumerate(B)]; out.append('static const uint8_t *const %s[%d]={%s};' % (nm, len(B), ','.join('%s_%d' % (nm, k) for k in range(len(B))))); out.append('enum { %s_w = %d, %s_h = %d, %s_n = %d };' % (nm, a[0].shape[1], nm, a[0].shape[0], nm, len(a))); tot += sum(map(len, B))
    open(D + '/../../src/guns.h', 'w').write('\n'.join(out) + '\n'); import lz; lz.tight(D + '/../../src/guns.h', 'gun_hf'); print('all', tot, 'bytes')
