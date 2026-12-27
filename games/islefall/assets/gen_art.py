#!/usr/bin/env python3
"""Islefall: the item icons for the pockets (icons.png, fifteen 14x9 cells) and the title lettering candidates."""
import os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); MOTE = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
ART = {   # W white body, G grey, B brown, R red, C cyan, O orange, N green
 0: ["..GGGGG.......", ".GGRRGGGG.....", "....BB..GG....", "....BB...G....", "....BB........", "....BB........", "....BB........", "....BB........", ".............."],
 1: ["..............", "...WWWWWWWW...", "...WWWWWWWG...", "...GWWWWW.....", "...BB.G.......", "...BB.........", "..BB..........", "..............", ".............."],
 2: ["..............", "..WWWWWWW.....", ".WWWWWWWWWWGG.", ".WWWWWWWW.....", "..BB..OO......", "..BB..OO......", "......OO......", "......OO......", ".............."],
 3: ["......CC......", ".....CCCC.....", "BBWWWWWWWWGGGG", "BBBWWWWWWWGG..", "BB.BB.GG......", "...BB..GG.....", ".......GG.....", "..............", ".............."],
 4: ["..............", "..............", "BBGWWWWWWWWWWW", "BBBGWWWWWWWWWW", "BB.BB.BBBB....", "...B..........", "..............", "..............", ".............."],
 5: ["...GCCCCC.....", "....G..G......", "NNNNNNNNGGGGGG", "NNNNNNNN......", "N..BB.G.......", "...BB.........", "..............", "..............", ".............."],
 6: ["..............", "O.WWWWWWWW.OO.", "OOWWWWWWWWOOO.", "OOWWWWWWWWOOO.", "O.WWWWWWWW.OO.", "....BB..B.....", "....BB........", "..............", ".............."],
 7: ["..............", "..GWWWWWWWWWW.", "..WGGWWWWWWWW.", "..WGGWG.......", "..BB.G........", ".BBB..........", ".BB...........", "..............", ".............."],
 8: ["......RR......", ".....RRRR.....", "WWWWWWWWWGGGGG", "WWWWWWWWWGG...", "WWGGWBB.......", "..GG.BB.......", "..GG..........", "..............", ".............."],
 9: ["..............", "NNNNNNNNN.....", "NNNNNNNNNGGGGG", "NN.NNNNNN...G.", "...BBOOO....G.", "...B.OOO......", ".....OOO......", "..............", ".............."],
 10: [".......GG.....", "........GG....", "...RRRRRRRRRR.", "BBBBBBBBBWG...", "BB.BBBBBBWG...", "....BB..GG....", ".......GG.....", "..............", ".............."],
 13: ["......OO......", ".....GGGO.....", "......G..O....", "....NNNNN.....", "...NNWNNNN....", "...NNNNNNN....", "...NNNNNNN....", "....NNNNN.....", ".............."],
 14: ["......OO......", ".....OOOO.....", "....OOOOOO....", "......OO......", "......OO......", "..CCCCCCCCCC..", ".CCCCCCCCCCCC.", ".GGGGGGGGGGGG.", ".............."],
 11: ["....GGGG......", "..WWWWWWWW....", "..WWWRRWWW....", "..WRRRRRRW....", "..WRRRRRRW....", "..WWWRRWWW....", "..WWWWWWWW....", "..............", ".............."],
 12: ["......WW......", "......WW......", ".....CCCC.....", "....CCCCCC....", "....CWCCCC....", "....CWCCCC....", "....CCCCCC....", ".....CCCC.....", ".............."] }
K = {'W': (244, 246, 250), 'G': (140, 150, 170), 'B': (176, 112, 66), 'R': (240, 70, 64), 'C': (90, 200, 255), 'O': (255, 146, 40), 'N': (110, 200, 100)}
def icons():
    im = Image.new('RGBA', (14 * 15, 9), (0, 0, 0, 0))
    for i, rows in ART.items():
        for y, r in enumerate(rows):
            for x, c in enumerate(r):
                if c in K: im.putpixel((i * 14 + x, y), (*K[c], 255))
    im.save(os.path.join(HERE, 'icons.png'))
S = 6; W, H = 124, 34
def logo(name, font, top, bot, edge, tilt=0.0, edge2=None):
    f = ImageFont.truetype(font, 30 * S); im = Image.new('L', (W * S * 2, H * S * 2), 0); d = ImageDraw.Draw(im); x = 0
    for i, ch in enumerate('ISLEFALL'):
        b = f.getbbox(ch); d.text((x - b[0], 40 + (i % 2) * 2 * S * (1 if tilt else 0)), ch, font=f, fill=255); x += b[2] - b[0] + 2 * S
    a = np.array(im) > 128; ys = np.where(a.any(1))[0]; xs = np.where(a.any(0))[0]; a = a[ys[0]:ys[-1] + 1, xs[0]:xs[-1] + 1]
    if tilt: h, w = a.shape; o = np.zeros((h, w + int(h * tilt)), bool); [o[y].__setitem__(slice(int((h - y) * tilt), int((h - y) * tilt) + w), a[y]) for y in range(h)] ; a = o
    sc = min((W - 8) * S / a.shape[1], (H - 10) * S / a.shape[0]); a = np.array(Image.fromarray((a * 255).astype(np.uint8)).resize((int(a.shape[1] * sc), int((H - 10) * S)), Image.LANCZOS)) > 128
    m = np.zeros((H * S, W * S), bool); oy, ox = 3 * S, (W * S - a.shape[1]) // 2; m[oy:oy + a.shape[0], ox:ox + a.shape[1]] = a
    grow = lambda q, p: np.array(Image.fromarray((q * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(2 * p * S + 1))) > 128
    out = np.zeros((H * S, W * S, 4), np.uint8); g2 = grow(m, 2)
    if edge2: out[np.roll(g2, 2 * S, 0)] = (*edge2, 255); out[g2] = (*edge2, 255)
    g1 = grow(m, 1); out[np.roll(g1, 1 * S, 0)] = (*edge, 255); out[g1] = (*edge, 255)
    yy = np.clip((np.arange(H * S) - oy) / a.shape[0], 0, 1)[:, None, None]; col = np.array(top) * (1 - yy) + np.array(bot) * yy; col = np.broadcast_to(col, (H * S, W * S, 3)).copy(); hi = m & ~np.roll(m, 2 * S, 0); col[hi] = 255
    out[m, :3] = col[m]; out[m, 3] = 255; q = np.array(Image.fromarray(out, 'RGBA').resize((W, H), Image.LANCZOS)); q[..., 3] = np.where(q[..., 3] > 120, 255, 0); Image.fromarray(q, 'RGBA').save(os.path.join(HERE, name + '.png'))
if __name__ == '__main__':
    icons(); B = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
    logo('logo_a', B, (255, 240, 130), (255, 150, 40), (110, 40, 20), 0.12, (255, 255, 255)); logo('logo_b', os.path.join(MOTE, 'assets/ui-font/Audiowide.ttf'), (255, 255, 255), (130, 220, 255), (20, 60, 130), 0.0)
    logo('logo_c', B, (255, 255, 255), (255, 214, 90), (30, 110, 200), 0.0, (14, 40, 90)); print('art written')
