#!/usr/bin/env python3
"""palms.png: painted palm sprites for billboards (every palm in the game is a
sprite: no triangles, and far more detail than a low-poly model can afford).

Four palms per row (different lean, crown and height), three rows: day, dusk
(warmer and darker) and night (a violet silhouette). Each cell is 64 x 96.
Painted at 4x and box-filtered down, so the leaflets come out as fine pixel
detail; alpha is thresholded (the engine colour-keys sprites).
"""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
CW, CH, SS = 64, 96, 4

def bez(p0, p1, p2, t):
    return ((1 - t) ** 2 * p0[0] + 2 * (1 - t) * t * p1[0] + t * t * p2[0],
            (1 - t) ** 2 * p0[1] + 2 * (1 - t) * t * p1[1] + t * t * p2[1])

def shade(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c)

def palm(seed):
    rnd = random.Random(seed)
    W, H = CW * SS, CH * SS
    im = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    # trunk: a gentle curve from the ground to the crown
    lean = rnd.uniform(-14, 14) * SS
    base = (W / 2 - lean * 0.3, H - 1)
    top = (W / 2 + lean * 0.5, H * 0.26)
    mid = (W / 2 + lean * 0.05 + rnd.uniform(-4, 4) * SS, H * 0.62)
    n = 60
    for i in range(n):
        t0, t1 = i / n, (i + 1) / n
        a, b = bez(base, mid, top, t0), bez(base, mid, top, t1)
        w = (3.4 - 1.3 * t0) * SS
        band = (i % 5) == 0
        col = (112, 82, 58) if not band else (84, 60, 44)
        d.line([a, b], fill=col + (255,), width=int(w))
        # light down the left of the trunk
        d.line([(a[0] - w * 0.25, a[1]), (b[0] - w * 0.25, b[1])], fill=shade(col, 1.25) + (255,), width=max(1, int(w * 0.3)))
    cx, cy = top
    # fronds: back ones first (darker), then front ones
    nf = rnd.randint(8, 10)
    fronds = []
    for f in range(nf):
        ang = -math.pi / 2 + (f / (nf - 1) - 0.5) * math.pi * 1.75 + rnd.uniform(-0.15, 0.15)
        L = rnd.uniform(24, 31) * SS * (0.8 if abs(math.cos(ang)) < 0.4 else 1.0)
        back = rnd.random() < 0.4
        fronds.append((back, ang, L))
    fronds.sort(key=lambda q: not q[0])
    for back, ang, L in fronds:
        dx, dy = math.cos(ang), math.sin(ang)
        p0 = (cx, cy)
        p1 = (cx + dx * L * 0.55, cy + dy * L * 0.45 - L * 0.16)      # arch up
        p2 = (cx + dx * L, cy + dy * L * 0.3 + L * 0.48)              # droop to the tip
        upper = dy < -0.3
        lit = 1.18 if (dx < 0.2 and not back) else 0.95
        if back: lit *= 0.72
        light = shade((132, 200, 84), lit); darkc = shade((58, 138, 62), lit); rib = shade((70, 110, 50), lit)
        pts = [bez(p0, p1, p2, i / 24) for i in range(25)]
        d.line(pts, fill=rib + (255,), width=int(1.4 * SS))
        # leaflets: pairs hanging off the rib, longest a third of the way out
        for i in range(2, 24, 2):
            t = i / 24
            x, y = pts[i]
            tx, ty = pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]
            tl = math.hypot(tx, ty) or 1; tx, ty = tx / tl, ty / tl
            ll = (5.5 * math.sin(math.pi * min(1, t * 1.15)) + 1.5) * SS
            for side in (-1, 1):
                nx, ny = -ty * side, tx * side
                # hang: blend the normal toward straight down
                hx, hy = nx * 0.75 + tx * 0.45, ny * 0.75 + ty * 0.45 + 0.45
                hl = math.hypot(hx, hy); hx, hy = hx / hl, hy / hl
                col = light if (i + (side > 0)) % 2 else darkc
                d.line([(x, y), (x + hx * ll, y + hy * ll)], fill=col + (255,), width=int(0.9 * SS))
    # coconuts tucked under the crown
    for k in range(rnd.randint(2, 4)):
        ox, oy = rnd.uniform(-3.5, 3.5) * SS, rnd.uniform(1.0, 3.5) * SS
        r = 1.8 * SS
        d.ellipse([cx + ox - r, cy + oy - r, cx + ox + r, cy + oy + r], fill=(118, 84, 34, 255))
    # down to size: average colour over covered subpixels, alpha by coverage
    a = np.array(im).astype(float)
    a = a.reshape(CH, SS, CW, SS, 4)
    cov = a[..., 3].mean(axis=(1, 3)) / 255.0
    rgb = (a[..., :3] * a[..., 3:4] / 255.0).sum(axis=(1, 3)) / np.maximum(1e-6, a[..., 3].sum(axis=(1, 3))[..., None] / 255.0)
    return rgb, cov > 0.42

def main():
    sheet = np.zeros((CH * 3, CW * 4, 4), np.uint8)
    for i in range(4):
        rgb, mask = palm(7 + i * 13)
        for row, (k, tint) in enumerate(((1.0, (1, 1, 1)), (0.72, (1.18, 0.86, 0.98)), (0.34, (1.15, 0.8, 1.7)))):
            c = np.clip(rgb * k * np.array(tint), 0, 255)
            cell = np.zeros((CH, CW, 4), np.uint8)
            cell[..., :3] = c.astype(np.uint8); cell[..., 3] = np.where(mask, 255, 0)
            sheet[row * CH:(row + 1) * CH, i * CW:(i + 1) * CW] = cell
    Image.fromarray(sheet, 'RGBA').save(os.path.join(HERE, 'palms.png'))
    big = Image.new('RGB', (CW * 4, CH * 3), (150, 140, 200))
    big.paste(Image.fromarray(sheet, 'RGBA'), (0, 0), Image.fromarray(sheet, 'RGBA'))
    big.resize((CW * 4 * 3, CH * 3 * 3), Image.NEAREST).save('/tmp/gt6/palms_sprite.png')
    print('palms.png %dx%d' % (CW * 4, CH * 3))

if __name__ == '__main__':
    main()
