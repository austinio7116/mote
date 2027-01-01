#!/usr/bin/env python3
"""MotoKart 2: the bulrushes and the willow of the marsh upside down, in the colours they have in still water. Reads design/sheets/props.png, writes design/sheets/mirror.png."""
import os; from PIL import Image
A = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../assets/"); W = (120, 156, 154)
p = Image.open(A + "../design/sheets/props.png").convert("RGBA").crop((360, 0, 432, 56)).transpose(Image.FLIP_TOP_BOTTOM); o = Image.new("RGBA", p.size)
for y in range(56):
    for x in range(72):
        r, g, b, a = p.getpixel((x, y))
        if a > 127 and not (y > 34 and y % 7 == 0): o.putpixel((x, y), tuple(int(c * .66 + w * .20) for c, w in zip((r, g, b), W)) + (255,))      # broken here and there by a ripple
o.save(A + "../design/sheets/mirror.png")
