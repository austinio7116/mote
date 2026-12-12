#!/usr/bin/env python3
"""Nova's title logo (logo_a.png, the one picked of four) and the lives icon (life.png).
Drawn large and shrunk, then alpha made hard (the baker keys alpha < 128)."""
import os, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
MOTE = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
S = 6                                    # supersampling
W, H = 116, 40

def star(d, cx, cy, r, fill, n=4, inner=0.32):
    pts = []
    for k in range(2 * n):
        a = -math.pi / 2 + k * math.pi / n
        rr = r * (1 if k % 2 == 0 else inner)
        pts.append((cx + math.cos(a) * rr, cy + math.sin(a) * rr))
    d.polygon(pts, fill=fill)

def logo(name, font, size, top, bottom, edge, edge2=None, bounce=(0, 0, 0, 0), tilt=(0, 0, 0, 0), colours=None, track=0, sparkle=True):
    f = ImageFont.truetype(os.path.join(MOTE, font), size * S)
    face = Image.new('L', (W * S, H * S), 0)
    tint = Image.new('RGB', (W * S, H * S), (0, 0, 0))
    widths = [f.getbbox(c)[2] - f.getbbox(c)[0] for c in 'NOVA']
    total = sum(widths) + track * S * 3
    x = (W * S - total) / 2
    for i, c in enumerate('NOVA'):
        bb = f.getbbox(c)
        g = Image.new('L', (widths[i] + 8 * S, H * S), 0)
        ImageDraw.Draw(g).text((4 * S - bb[0], (H * S - (bb[3] - bb[1])) / 2 - bb[1] + bounce[i] * S), c, font=f, fill=255)
        if tilt[i]: g = g.rotate(tilt[i], resample=Image.BICUBIC)
        face.paste(255, (int(x - 4 * S), 0), g)
        if colours:
            t2 = Image.new('RGB', g.size, colours[i]); tint.paste(t2, (int(x - 4 * S), 0), g)
        x += widths[i] + track * S
    a = np.array(face) > 128
    ys = np.where(a.any(1))[0]; y0, y1 = ys[0], ys[-1]
    yy = np.clip((np.arange(H * S) - y0) / max(1, y1 - y0), 0, 1)[:, None, None]
    if colours:
        base = np.array(tint).astype(float)
        col = base * (1.12 - 0.35 * yy)                         # each letter its colour, darker towards the foot
    else:
        col = np.array(top, float) * (1 - yy) + np.array(bottom, float) * yy
        col = np.broadcast_to(col, (H * S, W * S, 3)).copy()
    # a shine across the upper third of each letter
    shine = (yy[..., 0] < 0.36) & a
    col[shine] = col[shine] * 0.55 + 255 * 0.45
    out = np.zeros((H * S, W * S, 4), np.uint8)
    def grow(mask, px):
        return np.array(Image.fromarray((mask * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(2 * px * S + 1))) > 128
    o1 = grow(a, 2)
    if edge2:
        o2 = grow(a, 3)
        sh = np.roll(o2, 2 * S, 0)                              # a drop below
        out[sh] = (*edge2, 255); out[o2] = (*edge2, 255)
    else:
        sh = np.roll(o1, 2 * S, 0); out[sh] = (*edge, 255)
    out[o1] = (*edge, 255)
    out[a] = np.concatenate([np.clip(col[a], 0, 255), np.full((a.sum(), 1), 255)], 1)
    im = Image.fromarray(out, 'RGBA')
    if sparkle:
        d = ImageDraw.Draw(im)
        xs = np.where(a.any(0))[0]
        star(d, xs[-1] + 1 * S, y0 + 1 * S, 6 * S, (255, 255, 255, 255))
        star(d, xs[0] + 2 * S, y1 - 1 * S, 4 * S, (255, 255, 255, 255))
    small = np.array(im.resize((W, H), Image.LANCZOS))
    small[..., 3] = np.where(small[..., 3] > 120, 255, 0)
    Image.fromarray(small, 'RGBA').save(os.path.join(HERE, name + '.png'))

def life():
    """Nova's face, small, for the lives count: orange, cream muzzle, two eyes, her white bobble"""
    P = ["...WW....",
         "..WWWW...",
         ".OOOOOOO.",
         "OOOOOOOOO",
         "OKOOOOKOO",
         "OKOCCCKOO",
         "OOCCCCCOO",
         ".OOCCCOO.",
         "..OOOOO.."]
    C = {'W': (250, 250, 255), 'O': (255, 150, 60), 'K': (50, 30, 50), 'C': (255, 226, 180)}
    im = Image.new('RGBA', (9, 9), (0, 0, 0, 0))
    for y, r in enumerate(P):
        for x, c in enumerate(r):
            if c in C: im.putpixel((x, y), (*C[c], 255))
    im.save(os.path.join(HERE, 'life.png'))

def star_icon():
    """the star for collecting every coin on a planet: two 9x9 frames, earned (gold) and not yet (grey)"""
    P = ["....X....",
         "....X....",
         "...XXX...",
         "XXXXXXXXX",
         ".XXXXXXX.",
         "..XXXXX..",
         "..XXXXX..",
         ".XXX.XXX.",
         ".X.....X."]
    im = Image.new('RGBA', (18, 9), (0, 0, 0, 0))
    for fr, (hi, lo) in enumerate((((255, 240, 130), (255, 190, 50)), ((170, 164, 196), (120, 112, 150)))):
        for y, r in enumerate(P):
            for x, c in enumerate(r):
                if c == 'X': im.putpixel((fr * 9 + x, y), (*(hi if y < 5 else lo), 255))
    im.save(os.path.join(HERE, 'star.png'))

if __name__ == '__main__':
    logo('logo_a', 'assets/ui-font/Audiowide.ttf', 30, (255, 244, 150), (255, 150, 40), (60, 30, 90), track=1)
    life(); star_icon()
    print('title art written')
