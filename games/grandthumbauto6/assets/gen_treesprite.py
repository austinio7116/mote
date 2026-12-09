#!/usr/bin/env python3
"""trees.png: painted sprites for every non-palm plant, drawn as billboards.

Columns (64 x 64 cells): 0-1 broadleaf trees, 2 citrus tree with oranges,
3 round bush, 4 mangrove clump, 5 hibiscus bush (pink flowers).
Rows: day, dusk, night (as palms.png). Painted at 4x and box-filtered down;
alpha thresholded for the engine's colour key.
"""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
C, SS = 64, 4
LIGHT = (-0.6, -0.8)       # light from the upper left (screen space)

def shade(c, k): return tuple(max(0, min(255, int(v * k))) for v in c)

def canopy(d, rnd, cx, cy, rx, ry, base, n=60, blob=(0.22, 0.42), flowers=None):
    """a leafy mass: many overlapping round clumps, dark at the back and the
    bottom, lit on the upper left, a scatter of bright leaf flecks on top"""
    W = rx * 2
    clumps = []
    for i in range(n):
        a = rnd.uniform(0, 2 * math.pi); r = math.sqrt(rnd.random())
        x, y = cx + math.cos(a) * r * rx * 0.85, cy + math.sin(a) * r * ry * 0.85
        rr = rnd.uniform(*blob) * min(rx, ry)
        clumps.append((y, x, rr))
    clumps.sort()                                  # back (top) first, front (bottom) last
    for y, x, rr in clumps:
        # lit by where the clump faces: upper-left bright, lower-right dark
        nx, ny = (x - cx) / rx, (y - cy) / ry
        k = 0.78 + 0.32 * max(-1, min(1, -(nx * LIGHT[0] + ny * LIGHT[1]))) + rnd.uniform(-0.06, 0.06)
        d.ellipse([x - rr, y - rr, x + rr, y + rr], fill=shade(base, k * 0.82) + (255,))
        # the clump's own lit cap
        d.ellipse([x - rr * 0.85, y - rr * 0.95, x + rr * 0.55, y + rr * 0.35], fill=shade(base, k * 1.02) + (255,))
    for i in range(n * 2):                          # leaf flecks
        a = rnd.uniform(0, 2 * math.pi); r = math.sqrt(rnd.random())
        x, y = cx + math.cos(a) * r * rx * 0.8, cy + math.sin(a) * r * ry * 0.8
        if (x - cx) / rx + (y - cy) / ry > 0.4: continue
        s = rnd.uniform(0.6, 1.4) * SS
        d.ellipse([x - s, y - s, x + s, y + s], fill=shade(base, 1.3) + (255,))
    if flowers:
        col, cnt = flowers
        for i in range(cnt):
            a = rnd.uniform(0, 2 * math.pi); r = math.sqrt(rnd.random()) * 0.85
            x, y = cx + math.cos(a) * r * rx, cy + math.sin(a) * r * ry
            s = rnd.uniform(1.0, 1.8) * SS
            d.ellipse([x - s, y - s, x + s, y + s], fill=col + (255,))
            d.ellipse([x - s * 0.4, y - s * 0.4, x + s * 0.2, y + s * 0.2], fill=shade(col, 1.25) + (255,))

def trunk(d, x0, y0, x1, y1, w, col=(104, 78, 58)):
    d.line([(x0, y0), (x1, y1)], fill=col + (255,), width=int(w))
    d.line([(x0 - w * 0.25, y0), (x1 - w * 0.25, y1)], fill=shade(col, 1.25) + (255,), width=max(1, int(w * 0.3)))

def cell(kind, seed):
    rnd = random.Random(seed)
    S = C * SS
    im = Image.new('RGBA', (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    if kind in ('oak', 'oak2'):
        # a spreading shade tree: trunk forking into two limbs, a broad canopy
        base = (70, 146, 66) if kind == 'oak' else (92, 156, 70)
        trunk(d, S * 0.5, S - 1, S * 0.5, S * 0.55, 5 * SS)
        trunk(d, S * 0.5, S * 0.62, S * 0.36, S * 0.42, 2.6 * SS)
        trunk(d, S * 0.5, S * 0.6, S * 0.65, S * 0.4, 2.6 * SS)
        canopy(d, rnd, S * 0.5, S * 0.36, S * 0.44, S * 0.3 if kind == 'oak' else S * 0.33, base, 70)
    elif kind == 'citrus':
        trunk(d, S * 0.5, S - 1, S * 0.5, S * 0.6, 3.6 * SS)
        canopy(d, rnd, S * 0.5, S * 0.48, S * 0.38, S * 0.34, (58, 128, 58), 55, flowers=((250, 150, 30), 16))
    elif kind == 'bush':
        canopy(d, rnd, S * 0.5, S * 0.64, S * 0.46, S * 0.32, (66, 140, 64), 45, blob=(0.3, 0.5))
    elif kind == 'mangrove':
        # arching prop roots under a dense low crown
        for i in range(7):
            x = S * (0.2 + 0.6 * i / 6)
            d.arc([x - S * 0.12, S * 0.62, x + S * 0.12, S * 1.2], 180, 360, fill=(96, 80, 60, 255), width=int(1.6 * SS))
        canopy(d, rnd, S * 0.5, S * 0.46, S * 0.46, S * 0.26, (44, 112, 64), 55)
    elif kind == 'hibiscus':
        canopy(d, rnd, S * 0.5, S * 0.62, S * 0.44, S * 0.34, (60, 134, 64), 45, blob=(0.28, 0.48), flowers=((246, 70, 140), 22))
    a = np.array(im).astype(float).reshape(C, SS, C, SS, 4)
    cov = a[..., 3].mean(axis=(1, 3)) / 255.0
    rgb = (a[..., :3] * a[..., 3:4] / 255.0).sum(axis=(1, 3)) / np.maximum(1e-6, a[..., 3].sum(axis=(1, 3))[..., None] / 255.0)
    return rgb, cov > 0.42

KINDS = ['oak', 'oak2', 'citrus', 'bush', 'mangrove', 'hibiscus']

def main():
    sheet = np.zeros((C * 3, C * len(KINDS), 4), np.uint8)
    for i, k in enumerate(KINDS):
        rgb, mask = cell(k, 31 + i * 7)
        for row, (kk, tint) in enumerate(((1.0, (1, 1, 1)), (0.72, (1.18, 0.86, 0.98)), (0.34, (1.15, 0.8, 1.7)))):
            c = np.clip(rgb * kk * np.array(tint), 0, 255)
            sheet[row * C:(row + 1) * C, i * C:(i + 1) * C, :3] = c.astype(np.uint8)
            sheet[row * C:(row + 1) * C, i * C:(i + 1) * C, 3] = np.where(mask, 255, 0)
    out = Image.fromarray(sheet, 'RGBA')
    out.save(os.path.join(HERE, 'trees.png'))
    big = Image.new('RGB', out.size, (150, 140, 200)); big.paste(out, (0, 0), out)
    big.resize((out.size[0] * 3, out.size[1] * 3), Image.NEAREST).save('/tmp/gt6/trees_sprite.png')
    print('trees.png %dx%d' % out.size)

if __name__ == '__main__':
    main()
