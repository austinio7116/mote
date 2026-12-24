#!/usr/bin/env python3
"""icon.png, 60 x 60, from the game's pictures: the climber at twice size before one of the worlds outside.   icon.py [A|B|C|D] [sheet.png]"""
import os, sys
import numpy as np
from PIL import Image
H = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); sys.path.insert(0, H + '/assets'); from space import outside
A = lambda n: Image.open(os.path.join(H, 'assets', n)).convert('RGBA')
big = lambda im, k=2: im.resize((im.width * k, im.height * k), 0)
def world(i, x, y, w, dim=1.): a = outside(i)[y:y + w, x:x + w] * dim; return Image.fromarray(a.clip(0, 255).astype(np.uint8)).resize((60, 60), Image.LANCZOS).convert('RGBA')
def hero(r, c): return big(A('hero3.png').crop((c * 24, r * 20, c * 24 + 24, r * 20 + 20)))
def floor(o, top, tint=(1, 1, 1)):
    t = A('ter3.png'); g = Image.new('RGBA', (30, 30))
    for x in range(30):
        for y in range(30): p = t.getpixel((x % 24, 48 + y)) if y < 6 else (0,) * 4; q = t.getpixel((x % 48, y % 48)); p = p if p[3] else q; g.putpixel((x, y), tuple(int(min(255, p[k] * tint[k])) for k in range(3)) + (255,))
    o.alpha_composite(big(g).crop((0, 0, 60, 60 - top)), (0, top))
def scarf(o, x, y, wave):
    for i, d in enumerate(wave):
        for a in range(2):
            for b in range(4 if i < 5 else 2):
                X, Y = x - i * 2 + a, y + d * 2 + b
                if 0 <= X < 60 and 0 <= Y < 60: o.putpixel((X, Y), (64, 224, 216, 255) if b < 2 else (28, 144, 160, 255))
def pet(o, x, y): o.alpha_composite(big(A('gear.png').crop((208, 0, 224, 16))), (x, y))
def a(): o = world(0, 62, 14, 96); floor(o, 48, (.9, 1.12, 1.12)); scarf(o, 20, 33, (0, 0, 1, 1, 0, -1, -1, 0, 0)); o.alpha_composite(hero(1, 0), (8, 9)); return o
def b(): o = world(3, 54, 16, 104); scarf(o, 22, 37, (0, 1, 1, 2, 3, 3, 4, 5, 5, 6)); o.alpha_composite(hero(3, 1), (10, 14)); return o
def c(): o = world(4, 62, 14, 96); floor(o, 48, (1.05, .9, 1.35)); pet(o, 2, 17); scarf(o, 30, 33, (0, 0, 1, 1)); o.alpha_composite(hero(0, 0), (18, 9)); return o
def d():      # the helmet, close
    o = world(0, 70, 20, 84); h = A('hero3.png').crop((0, 0, 24, 20)); h = h.crop(h.getbbox()); o.alpha_composite(big(h, 5).crop((0, 0, 60, 54)), (10, 6)); return o
ALL = dict(A=a, B=b, C=c, D=d); K = next((q for q in sys.argv[1:] if q in ALL), 'B'); ALL[K]().convert('RGB').save(H + '/icon.png')
for q in sys.argv[1:]:
    if q.endswith('.png'):
        s = Image.new('RGB', (4 * 260, 330), (24, 26, 40))
        for i, f in enumerate(ALL.values()): m = f().convert('RGB'); s.paste(big(m, 4), (i * 260 + 10, 10)); s.paste(m, (i * 260 + 100, 260))
        s.save(q)
