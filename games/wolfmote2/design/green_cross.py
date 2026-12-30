#!/usr/bin/env python3
"""The two medical boxes (cells 0 and 1 of art/props.png): a white cross on a green plate, no red cross (a protected emblem). Run after cut.py, then make_art.py. Running it twice changes nothing."""
import os
from PIL import Image
P = os.path.dirname(os.path.abspath(__file__)) + '/art/props.png'; im = Image.open(P).convert('RGBA'); px = im.load()
PLATE = [(15, 28, 50, 54), (84, 16, 107, 42)]
if any(px[x, y][0] > 2 * px[x, y][1] + 40 for x in range(20, 45) for y in range(29, 54)):
    for x0, y0, x1, y1 in PLATE:
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                r, g, b, a = px[x, y]
                if not a: continue
                red = r > 1.6 * g + 24
                if red: k = r / 170.; px[x, y] = tuple(min(255, int(v * (.72 + .30 * k))) for v in (226, 226, 214)) + (a,)          # the cross keeps its light and shade
                else: l = (r * 3 + g * 6 + b) / 10. / 100; px[x, y] = tuple(min(255, int(v * l)) for v in (30, 128, 72)) + (a,)          # so does the plate
    im.save(P)
