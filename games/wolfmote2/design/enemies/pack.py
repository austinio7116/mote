#!/usr/bin/env python3
"""Every frame of the enemies -> src/foes.h, each cut to its own edges and packed, with two smaller sizes behind it.   python3 pack.py"""
from look import *; sys.path.append(D + '/../guns'); import lz as dr
from collections import Counter
SHOW = {0: range(12), 1: range(12), 2: range(14), 3: range(12)}; LIVE = range(4); FPS = 'stand walk aim fire hit fall lie'
SZ = (112, 56, 40, 28, 20)
def main():
    build(); out = ['/* made by design/enemies/pack.py */', 'typedef struct { const uint8_t *d; uint8_t x, y, w, h; int8_t mx, my; } Ef;', 'typedef struct { const Ef *f; const uint32_t *pal; } Foe;']; tot = 0; mxs = sm = 0
    for k, fs in SHOW.items():
        c = None; I = []; J = []
        for f in fs: c, o, j = frame(k, f); I.append([o] + [far(k, f, n) for n in SZ[1:]]); J.append(j)
        used = sorted(set(np.concatenate([np.unique(o) for i in I for o in i])) - {0}); lut = np.zeros(256, np.uint8); lut[used] = np.arange(1, len(used) + 1); L = []; sz = 0
        if k not in LIVE: out.append('#ifdef MOTE_HOST      /* shown to the user, not in the game yet */')
        out.append('static const uint32_t ep%d[%d]={0,%s};' % (k, len(used) + 1, ','.join(str(int(a) << 16 | int(b) << 8 | int(d)) for a, b, d in np.round(c.p[used] * 255))))
        for f, i, j in zip(fs, I, J):
            for n, o in enumerate(i):
                q = lut[o]; ys, xs = np.where(q); x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1; st = q[y0:y1, x0:x1].T.tobytes(); mxs = max(mxs, len(st)) if n == 0 else mxs; sm = max(sm, len(st)) if n else sm; p = dr.pack(st); sz += len(p)
                out.append('static const uint8_t e%d_%d_%d[%d]={%s};' % (k, f, n, len(p), ','.join(map(str, p)))); L.append('{e%d_%d_%d,%d,%d,%d,%d,%d,%d}' % (k, f, n, x0, y0, x1 - x0, y1 - y0, (round(j['mz'][0]) - 56) * (f == 6), (108 - round(j['mz'][1])) * (f == 6)))
        out.append('static const Ef ef%d[%d]={%s};' % (k, len(L), ','.join(L)));
        if k not in LIVE: out.append('#endif')
        print('kind', k, len(used), 'colours', len(L) // 5, 'frames', sz, 'bytes'); tot += sz if k in LIVE else 0
    out += ['#define ECELL %d' % mxs, '#define ESMALL %d' % sm]; open(D + '/../../src/foes.h', 'w').write('\n'.join(out) + '\n'); dr.tight(D + '/../../src/foes.h', 'foe_hf'); print('all', tot, 'cell', mxs)
main()
