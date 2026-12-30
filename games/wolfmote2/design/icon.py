#!/usr/bin/env python3
"""Launcher icon candidates from the original paintings.   python3 icon.py SOURCE_FOLDER [A|B|C|D]   writes design/icon_choices.png and, for the letter given, icon.png"""
import sys, glob, os, numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as ND
D = os.path.dirname(os.path.abspath(__file__)); L = sorted(glob.glob(sys.argv[1] + '/*.png'))
def cut(i, box):
    im = Image.open(L[i]).convert('RGB').crop(box); a = np.asarray(im).astype(int); m = (a.min(2) > 226) & (a.max(2) - a.min(2) < 14); lab, n = ND.label(m); e = set(lab[0]) | set(lab[:, 0]) | set(lab[:, -1]); e.discard(0)
    if i in (8, 9): e |= {k + 1 for k, z in enumerate(np.bincount(lab.ravel())[1:]) if z > 120}      # between the arms and the body
    bg = ND.binary_dilation(np.isin(lab, list(e)), iterations=2)
    return Image.fromarray(np.dstack([a, np.where(bg, 0, 255)]).astype(np.uint8), 'RGBA')
def wall(name, tint, cx=30, cy=26):
    w = np.asarray(Image.open(D + '/art/%s.png' % name).convert('RGB').resize((96, 96), 1).crop((14, 10, 74, 70))).astype(float); yy, xx = np.mgrid[0:60, 0:60]; g = np.clip(1.5 - np.hypot(xx - cx, yy - cy) / 36, .22, 1.5); return Image.fromarray(np.clip(w * g[:, :, None] * tint, 0, 255).astype(np.uint8))
def put(bg, fig, w, x, y):
    f = fig.resize((w, fig.height * w // fig.width), Image.LANCZOS); a = np.asarray(f).copy(); a[:, :, 3] = np.where(a[:, :, 3] > 130, 255, 0); f = Image.fromarray(a, 'RGBA').filter(ImageFilter.UnsharpMask(1, 60, 0)); f.putalpha(Image.fromarray(a[:, :, 3])); bg.paste(f, (x, y), f); return bg
C = {}
C['A'] = put(wall('w_brick', (1.25, 1.1, .95)), cut(9, (120, 60, 510, 420)), 62, -1, 5)
C['B'] = put(wall('w_stone', (1.3, 1.1, .85)), cut(6, (650, 20, 900, 270)), 58, 1, 3)
C['C'] = put(wall('w_brick', (1.35, 1.1, .85), 30, 14), cut(2, (1430, 30, 2040, 724)), 56, 2, 5)
C['D'] = put(wall('w_metal', (1.1, 1.15, 1.3)), cut(8, (90, 60, 500, 420)), 62, -1, 5)
s = Image.new('RGB', (4 * 250, 250), (20, 20, 24)); [s.paste(c.resize((240, 240), 0), (i * 250 + 5, 5)) for i, c in enumerate(C.values())]; s.save(D + '/icon_choices.png')
if len(sys.argv) > 2: C[sys.argv[2]].save(D + '/../icon.png')
