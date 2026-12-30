#!/usr/bin/env python3
"""Packs design/art/*.png into src/art.h: pictures stored column by column with a palette of their own and two smaller sizes for the distance.   python3 make_art.py"""
import os, numpy as np
from PIL import Image
D = os.path.dirname(os.path.abspath(__file__)); A = D + '/art'; out = ['/* made by design/make_art.py from design/art */', '#include <stdint.h>', 'typedef struct { const uint8_t *m[3]; uint8_t x, y, w, h; } Fr;', 'typedef struct { const Fr *f; const uint32_t *pal; uint8_t n, cw, ch, pad; } Sp;', 'typedef struct { const uint8_t *m[3]; const uint32_t *pal; } Tx;']; total = 0
def arr(t, n, a): global total; a = [int(v) for v in np.asarray(a).ravel()]; total += len(a) * (4 if '32' in t else 1); out.append('static const %s %s[%d]={%s};' % (t, n, len(a), ','.join(map(str, a))))
def palette(px, n):
    """n colours by k-means from PIL's own choice"""
    px = np.asarray(px, float); q = Image.fromarray(px.astype(np.uint8).reshape(1, -1, 3)).quantize(min(n, 256), kmeans=0, dither=0); p = np.array(q.getpalette()[:n * 3], float).reshape(-1, 3)
    u, c = np.unique(px.astype(int), axis=0, return_counts=True)
    for _ in range(6):
        i = near(u, p)
        for k in range(len(p)):
            s = i == k
            if s.any(): p[k] = (u[s] * c[s, None]).sum(0) / c[s].sum()
    return p
def near(u, p): u = np.asarray(u, float); r = np.empty(len(u), int); [r.__setitem__(slice(i, i + 4096), ((u[i:i + 4096, None] - p[None]) ** 2 * (1, 1.6, .8)).sum(2).argmin(1)) for i in range(0, len(u), 4096)]; return r
def pal32(p): p = np.clip(np.round(p), 0, 255).astype(int); return p[:, 0] << 16 | p[:, 1] << 8 | p[:, 2]
def half(a):
    w = a[:, :, 3:] / 255.; s = lambda z: z[0::2, 0::2] + z[1::2, 0::2] + z[0::2, 1::2] + z[1::2, 1::2]; k = s(w); c = s(a[:, :, :3] * w) / np.maximum(k, 1e-6); return np.dstack([c, np.where(k >= 2, 255, 0)])
def sprite(name, png, n=1, mips=3, ncol=255):
    im = np.asarray(Image.open(A + '/%s.png' % png).convert('RGBA')).astype(float); W = im.shape[1] // n; H = im.shape[0]; F = [im[:, i * W:i * W + W] for i in range(n)]; W4, H4 = -(-W // 4) * 4, -(-H // 4) * 4; F = [np.pad(f, ((H4 - H, 0), (0, W4 - W), (0, 0))) for f in F]; px = np.concatenate([f[f[:, :, 3] > 0][:, :3] for f in F]); p = palette(px, ncol); arr('uint32_t', name + '_pal', np.concatenate([[0], pal32(p)])); fr = []
    for i, f in enumerate(F):
        m = f[:, :, 3] > 0; ys, xs = np.where(m); x0, y0 = xs.min() // 4 * 4, ys.min() // 4 * 4; x1, y1 = -(-(xs.max() + 1) // 4) * 4, -(-(ys.max() + 1) // 4) * 4; a = f[y0:y1, x0:x1]; nm = []
        for k in range(3):
            if k < mips:
                q = np.zeros(a.shape[:2], int); s = a[:, :, 3] > 0; q[s] = 1 + near(a[s][:, :3], p); arr('uint8_t', '%s_%d_%d' % (name, i, k), q.T); nm.append('%s_%d_%d' % (name, i, k)); a = half(a) if k + 1 < mips else a
            else: nm.append('0')
        fr.append('{{%s},%d,%d,%d,%d}' % (','.join(nm), x0, y0, x1 - x0, y1 - y0))
    out.append('static const Fr %s_f[%d]={%s}; static const Sp %s={%s_f,%s_pal,%d,%d,%d,%d};' % (name, n, ','.join(fr), name, name, name, n, W4, H4, H4 - H))
def texture(name, png, cols=False, edge=0):
    """walls column by column, floors row by row; edge darkens the foot and head of a wall, where it meets floor and ceiling"""
    a = np.asarray(Image.open(A + '/%s.png' % png).convert('RGB')).astype(float); n = a.shape[0]
    if edge: y = (np.arange(n) + .5) / n; a = a * (1 - .34 * np.exp(-(1 - y) / .05) - .26 * np.exp(-y / .06))[:, None, None]
    p = palette(a.reshape(-1, 3), 256); arr('uint32_t', name + '_pal', pal32(p)); nm = []
    for k in range(3): q = near(a.reshape(-1, 3), p).reshape(n, n); arr('uint8_t', '%s_%d' % (name, k), q.T if cols else q); nm.append('%s_%d' % (name, k)); a = (a[0::2, 0::2] + a[1::2, 0::2] + a[0::2, 1::2] + a[1::2, 1::2]) / 4; n //= 2
    out.append('static const Tx %s={{%s},%s_pal};' % (name, ','.join(nm), name))
def pack_art(path):
    """walls, doors, floors: opened when a floor is loaded; furniture, things to pick up and fire: opened when they come into view.  What lies flat on walls or in the bar stays plain, and so do the way out and the silver door, to save memory."""
    import sys; sys.path.insert(0, D + '/pack'); from squeeze import squeeze; import re
    s = open(path).read(); n0 = {m[1]: int(m[2]) for m in re.finditer(r'static const uint8_t (\w+)\[(\d+)\]', s)}; h = {m[1]: int(m[2]) for m in re.finditer(r'\{\{(\w+)_0,\w+,\w+\},\d+,\d+,\d+,(\d+)\}', s)}; tx = re.compile(r'[wvdfc]_[a-z0-9]+_[012]')
    squeeze(path, [(r'w_[a-z]+_[012]', 'ow'), (r'v_[a-z]+_[012]', 'ov'), (r'd_(wood|steel)_[012]', 'od'), (r'f_\d_[012]', 'of'), (r'c_\d_[012]', 'oc'), (r'props_\d+_\d', 'op'), (r'(gside|ammo3|silverkey)_\d_\d', 'og'), (r'fx_(boom|puff|blood|flash|fire|plasma|ball)_\d_\d', 'ox')], lambda n: round(n0[n] ** .5) if tx.fullmatch(n) else h[n[:-2]] >> int(n[-1]),
            [(t + '_pal', t + r'_[012]', 0) for t in sorted({n[:-2] for n in n0 if tx.fullmatch(n)})] + [(t + '_pal', t + r'_\d+_\d', 1) for t in ('props', 'ammo3', 'gside', 'silverkey', 'fx_boom', 'fx_puff', 'fx_blood', 'fx_flash', 'fx_fire', 'fx_plasma', 'fx_ball')])
for w in ('w_brick', 'w_stone', 'w_crack', 'w_moss', 'w_metal', 'v_rubble', 'v_black', 'v_moss', 'v_brown', 'd_steel', 'd_wood', 'd_exit', 'd_silver', 'd_down'): texture(w, w, True, 1)
for w in ('f_0', 'f_1', 'f_2', 'f_3', 'c_0', 'c_1', 'c_2', 'c_3'): texture(w, w)
sprite('props', 'props', 24); sprite('ammo3', 'ammo3', 3); sprite('gside', 'guns_side', 9); sprite('gbar', 'guns_bar', 9, 1)
for n, c, m in (('fx_boom', 8, 2), ('fx_puff', 4, 2), ('fx_blood', 4, 2), ('fx_flash', 4, 2), ('fx_fire', 3, 2), ('fx_plasma', 2, 2), ('fx_ball', 1, 2), ('fx_pool', 1, 2), ('fx_splat', 1, 2), ('fx_hole', 1, 1), ('ic_small', 5, 1), ('ic_key', 2, 1), ('lampglow', 1, 2), ('blueglow', 1, 2), ('fx_scorch', 1, 1), ('one_banner', 1, 3), ('silverkey', 1, 3), ('bar', 1, 1)): sprite(n, n, c, m, 255 if n in ('fx_boom', 'fx_flash', 'one_banner') else 63)
open(D + '/../src/art.h', 'w').write('\n'.join(out) + '\n'); pack_art(D + '/../src/art.h'); print('bytes of plain pictures', total)
