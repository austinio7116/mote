#!/usr/bin/env python3
"""Ironstride: launcher icon candidates (icon_a..d.png, 60 x 60, in authoring/icon_src) made from renders of the
game's own Behemoth (authoring/icon_src/*.png, taken with IRON_TITLE + IRON_NOUI). The picked one is copied
to the game root as icon.png."""
import os
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); SRC = os.path.join(HERE, 'icon_src'); ASSETS = os.path.join(HERE, '..', 'assets')
def crop(name, box):
    return Image.open(os.path.join(SRC, name + '.png')).convert('RGB').crop(box).resize((60, 60), Image.LANCZOS)
def lettered(im):
    lg = Image.open(os.path.join(ASSETS, 'logo_e.png')).convert('RGBA')
    lg = lg.resize((58, int(lg.height * 58 / lg.width)), Image.LANCZOS)
    a = lg.split()[3].point(lambda v: 255 if v > 110 else 0)
    im.paste(lg, (1, 1), a); return im
def frame(im):
    px = im.load()
    for i in range(60):
        for (x, y) in ((i, 0), (i, 59), (0, i), (59, i)): px[x, y] = (20, 18, 22)
    return im
if __name__ == '__main__':
    frame(crop('behemoth_cinder', (10, 10, 118, 118))).save(os.path.join(SRC, 'icon_a.png'))
    frame(crop('behemoth_tundra', (10, 10, 118, 118))).save(os.path.join(SRC, 'icon_b.png'))
    frame(lettered(crop('behemoth_full', (14, 4, 114, 104)))).save(os.path.join(SRC, 'icon_c.png'))
    frame(lettered(crop('behemoth_tundra', (6, 0, 122, 116)))).save(os.path.join(SRC, 'icon_d.png'))
    print('icons written')
