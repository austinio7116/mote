#!/usr/bin/env python3
"""Ironstride: the title lettering candidates (logo_a..d.png, 124 px wide). Drawn large, shrunk, the
alpha made hard (the baker keys alpha < 128). Run, then `mote bake games/ironstride`."""
import os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
MOTE = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
S = 6
W, H = 124, 30
COND = '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'

def grow(mask, px):
    return np.array(Image.fromarray((mask * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(2 * px * S + 1))) > 128

def letters(font, size, text='IRONSTRIDE', shear=0.0, track=0):
    f = ImageFont.truetype(font, size * S)
    im = Image.new('L', (W * S * 2, H * S), 0); d = ImageDraw.Draw(im)
    x = 0
    for ch in text:
        bb = f.getbbox(ch)
        d.text((x - bb[0] + 8 * S, (H * S - (f.getbbox('I')[3] - f.getbbox('I')[1])) / 2 - f.getbbox('I')[1]), ch, font=f, fill=255)
        x += bb[2] - bb[0] + track * S
    a = np.array(im) > 128
    xs = np.where(a.any(0))[0]; a = a[:, xs[0]:xs[-1] + 1]
    if shear:
        h, w = a.shape; out = np.zeros((h, w + int(h * shear) + 2), bool)
        for y in range(h): o = int((h - y) * shear); out[y, o:o + w] = a[y]
        a = out
    h, w = a.shape; scale = min(1.0, (W - 6) * S / w)
    a = np.array(Image.fromarray((a * 255).astype(np.uint8)).resize((int(w * scale), int(h * scale)), Image.LANCZOS)) > 128
    out = np.zeros((H * S, W * S), bool); h, w = a.shape
    oy, ox = (H * S - h) // 2, (W * S - w) // 2; out[oy:oy + h, ox:ox + w] = a
    return out

def finish(name, a, fill, edge, shadow=None, edge_px=1, hi=None, bar=None):
    """fill: f(yy) -> rgb array over the letters (yy 0 top .. 1 foot of the letters)"""
    ys = np.where(a.any(1))[0]; y0, y1 = ys[0], ys[-1]
    yy = np.clip((np.arange(H * S) - y0) / max(1, y1 - y0), 0, 1)[:, None] * np.ones((1, W * S))
    out = np.zeros((H * S, W * S, 4), np.uint8)
    o = grow(a, edge_px)
    if shadow is not None:
        sh = np.roll(np.roll(grow(a, edge_px), 2 * S, 0), 1 * S, 1); out[sh] = (*shadow, 255)
    if bar is not None: bar(out, y1)
    out[o] = (*edge, 255)
    col = fill(yy)
    if hi is not None:                              # a lit top edge: the letter's own top rows
        top = a & ~np.roll(a, int(1.4 * S), 0)
        col[top] = col[top] * 0.4 + np.array(hi) * 0.6
    out[a, :3] = np.clip(col[a], 0, 255); out[a, 3] = 255
    small = np.array(Image.fromarray(out, 'RGBA').resize((W, H), Image.LANCZOS))
    small[..., 3] = np.where(small[..., 3] > 120, 255, 0)
    Image.fromarray(small, 'RGBA').save(os.path.join(HERE, name + '.png'))

def ramp(stops):
    def f(yy):
        out = np.zeros(yy.shape + (3,))
        for k in range(3):
            out[..., k] = np.interp(yy, [s[0] for s in stops], [s[1][k] for s in stops])
        return out
    return f

def hazard(out, y1):
    """black and amber stripes under the letters"""
    yb0, yb1 = y1 + 2 * S, min(H * S - 1, y1 + 4 * S)
    for y in range(yb0, yb1):
        for x in range(6 * S, (W - 6) * S):
            out[y, x] = (240, 170, 30, 255) if ((x + y) // (3 * S)) % 2 == 0 else (24, 22, 20, 255)

def stacked(name, font, fill, edge, hi, bar):
    """IRON over STRIDE, as big as the width allows: 124 x 44"""
    global H
    keep = H; H = 44
    f = ImageFont.truetype(font, 30 * S)
    def word(t, size):
        f2 = ImageFont.truetype(font, size * S)
        im = Image.new('L', (W * S * 2, 30 * S), 0); ImageDraw.Draw(im).text((4 * S, 0), t, font=f2, fill=255)
        a = np.array(im) > 128; xs = np.where(a.any(0))[0]; ys = np.where(a.any(1))[0]
        return a[ys[0]:ys[-1] + 1, xs[0]:xs[-1] + 1]
    top, bot = word('IRON', 30), word('STRIDE', 30)
    avail = H * S - 9 * S                                    # room for the hazard stripe and the gaps
    hb = min((W - 6) * S * bot.shape[0] / bot.shape[1], avail / 2.25)
    def fit(m, h, wmax):
        w = min(int(m.shape[1] * h / m.shape[0]), wmax)
        return np.array(Image.fromarray((m * 255).astype(np.uint8)).resize((w, int(h)), Image.LANCZOS)) > 128
    bot = fit(bot, hb, (W - 6) * S); top = fit(top, hb * 1.25, (W - 6) * S)
    a = np.zeros((H * S, W * S), bool)
    y = 1 * S; x = (W * S - top.shape[1]) // 2; a[y:y + top.shape[0], x:x + top.shape[1]] = top
    y += top.shape[0] + 2 * S; x = (W * S - bot.shape[1]) // 2; a[y:y + bot.shape[0], x:x + bot.shape[1]] = bot
    finish(name, a, fill, edge, shadow=(0, 0, 0), hi=hi, bar=bar)
    H = keep

if __name__ == '__main__':
    # A: gunmetal steel, a lit top edge, a dark outline, a stripe of hazard paint under it
    finish('logo_a', letters(COND, 22), ramp([(0, (210, 216, 226)), (0.45, (140, 148, 162)), (0.55, (96, 102, 116)), (1, (150, 156, 170))]),
           (16, 16, 22), shadow=(0, 0, 0), hi=(255, 255, 255), bar=hazard)
    # B: amber and bronze, wide and technical
    finish('logo_b', letters(os.path.join(MOTE, 'assets/ui-font/Audiowide.ttf'), 18), ramp([(0, (255, 236, 150)), (0.5, (255, 170, 50)), (1, (170, 80, 20))]),
           (30, 16, 10), shadow=(0, 0, 0), hi=(255, 255, 220))
    # C: dark armour plate leaning forward, edged with reactor orange
    finish('logo_c', letters(COND, 22, shear=0.22), ramp([(0, (110, 116, 130)), (0.5, (60, 64, 76)), (1, (36, 38, 46))]),
           (255, 120, 30), shadow=(40, 10, 0), hi=(190, 196, 210))
    # D: white paint, red edge, heavy italic
    finish('logo_d', letters(os.path.join(MOTE, 'games/grandthumbauto3/assets/title.ttf'), 20), ramp([(0, (255, 255, 255)), (0.6, (226, 228, 236)), (1, (170, 174, 190))]),
           (170, 24, 24), shadow=(20, 0, 0), edge_px=1)
    # E: as A, stacked, nearly twice the height
    stacked('logo_e', COND, ramp([(0, (210, 216, 226)), (0.45, (140, 148, 162)), (0.55, (96, 102, 116)), (1, (150, 156, 170))]), (16, 16, 22), (255, 255, 255), hazard)
    print('logos written')
