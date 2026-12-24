"""The hero's sheet without its empty cells and margins: hero3.png -> ../src/hero_pack.h, pixel for pixel the same picture. Run it after every change to hero3.png."""
import os, numpy as np; from PIL import Image
D = os.path.dirname(os.path.abspath(__file__)); a = np.array(Image.open(D + '/hero3.png').convert('RGBA')).astype(int); on = a[..., 3] > 127; v = (a[..., 0] >> 3 << 11) | (a[..., 1] >> 2 << 5) | (a[..., 2] >> 3); v[~on] = 0xF81F
pal = sorted(set(v.reshape(-1))); key = pal.index(0xF81F); ix = np.searchsorted(pal, v); H, W = v.shape; C = []; data = []
for r in range(H // 20):
    for c in range(W // 24):
        q = on[r * 20:r * 20 + 20, c * 24:c * 24 + 24]
        if not q.any(): C.append((0, 0, 0, 0, 0)); continue
        y, x = np.where(q); x0, x1, y0, y1 = x.min(), x.max() + 1, y.min(), y.max() + 1; C.append((len(data), x0, y0, x1 - x0, y1 - y0)); data += list(ix[r * 20 + y0:r * 20 + y1, c * 24 + x0:c * 24 + x1].reshape(-1))
f = lambda l, n: ',\n'.join('  ' + ','.join(str(k) for k in l[i:i + n]) for i in range(0, len(l), n))
open(D + '/../src/hero_pack.h', 'w').write('/* made by assets/pack_hero.py from hero3.png: do not edit */\n#define HERO_KEY %d\n#define HERO_COLS %d\nstatic const uint16_t hero3_pal[%d] = { %s };\nstatic const struct { uint16_t o; uint8_t x, y, w, h; } HERO_CELL[%d] = {\n%s };\nstatic const uint8_t HERO_PIX[%d] = {\n%s };\n' % (key, W // 24, len(pal), ','.join('0x%04x' % p for p in pal), len(C), f(['{%d,%d,%d,%d,%d}' % q for q in C], 10), len(data), f(data, 40)))
print(len(pal), 'colours', len(data), 'bytes instead of', W * H)
