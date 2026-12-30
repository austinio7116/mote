#!/usr/bin/env python3
"""All pictures of the four bosses -> src/bosses.h, each cut to its own edges and packed, in five sizes.   python3 pack.py [k:f ...]   draws only those again (none named: all that are not kept yet)"""
import sys, os, boss, numpy as np; D = boss.D; sys.path.insert(0, D + '/../guns'); import lz
KEEP = boss.E + '/kept'; os.makedirs(KEEP, exist_ok=True); SZ = (132, 66, 47, 33, 24); NF = 20
def main():
    boss.build(); again = {tuple(map(int, a.split(':'))) for a in sys.argv[1:]}; out = ['/* made by design/bosses/pack.py */']; big = small = 0
    for k in range(5):
        fs = range(NF + (0, 2, 4, 4)[k]) if k < 4 else range(3); I = []; c = boss.B(k)
        for f in fs:
            p = '%s/%d_%d.npz' % (KEEP, k, f)
            if (k, f) in again or not os.path.exists(p):
                P = [boss.frame(k, 100 + f if k < 4 else f)[1]] + [boss.far(k, 100 + f if k < 4 else f, n)[1] for n in SZ[1:]]; np.savez_compressed(p, *P)
            z = np.load(p); I.append([z['arr_%d' % i] for i in range(5)])
        # colours that hardly differ become one, so that 255 are enough and the pictures pack better
        used = sorted(set(np.concatenate([np.unique(o) for i in I for o in i])) - {0}); col = np.round(c.p[used] * 255).astype(int); lut = np.zeros(len(c.p), int); pal = []
        for u, q in zip(used, col):
            for j, r in enumerate(pal):
                if abs(r - q).max() <= 5: lut[u] = j + 1; break
            else: pal.append(q); lut[u] = len(pal)
        assert len(pal) < 256; out.append('static const uint32_t bp%d[%d]={0,%s};' % (k, len(pal) + 1, ','.join(str(int(a) << 16 | int(b) << 8 | int(d)) for a, b, d in pal))); L = []; sz = 0
        for f, i in zip(fs, I):
            for n, o in enumerate(i):
                if k == 4 and n != (0 if f == 0 else 1): continue
                q = lut[o].astype(np.uint8); ys, xs = np.where(q); x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1; st = q[y0:y1, x0:x1].T.tobytes(); big = max(big, len(st)) if n == 0 else big; small = max(small, len(st)) if n else small; b = lz.pack(st); sz += len(b)
                out.append('static const uint8_t b%d_%d_%d[%d]={%s};' % (k, f, n, len(b), ','.join(map(str, b)))); L.append('{b%d_%d_%d,%d,%d,%d,%d}' % (k, f, n, x0, y0, x1 - x0, y1 - y0))
        out.append('static const Ef bf%d[%d]={%s};' % (k, len(L), ','.join(L))); print('boss', k, len(pal), 'colours', len(L), 'pictures', sz, 'bytes', flush=True)
    out += ['#define BCELL %d' % big, '#define BSMALL %d' % small]; p = D + '/../../src/bosses.h'; open(p, 'w').write('\n'.join(out) + '\n'); lz.tight(p, 'boss_hf'); print('largest', big, small)
main()
