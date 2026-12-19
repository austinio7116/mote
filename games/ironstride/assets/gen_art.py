#!/usr/bin/env python3
"""Ironstride: the 2D art. hudfont.png (a 3x5 instrument font in five colours), the cockpit frame
candidates, the effects sheet, the launcher icon. Run, then `mote bake games/ironstride`."""
import os, math, random
from PIL import Image, ImageDraw
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))

G35 = {
 ' ': '.../.../.../.../...', '!': '.X./.X./.X./.../.X.', '"': 'X.X/X.X/.../.../...', '#': 'X.X/XXX/X.X/XXX/X.X', '$': '.XX/XX./.XX/XX./.X.',
 '%': 'X.X/..X/.X./X../X.X', '&': '.X./X.X/.X./X.X/.XX', "'": '.X./.X./.../.../...', '(': '..X/.X./.X./.X./..X', ')': 'X../.X./.X./.X./X..',
 '*': '.../X.X/.X./X.X/...', '+': '.../.X./XXX/.X./...', ',': '.../.../.../.X./X..', '-': '.../.../XXX/.../...', '.': '.../.../.../.../.X.',
 '/': '..X/..X/.X./X../X..', '0': 'XXX/X.X/X.X/X.X/XXX', '1': '.X./XX./.X./.X./XXX', '2': 'XXX/..X/XXX/X../XXX', '3': 'XXX/..X/.XX/..X/XXX',
 '4': 'X.X/X.X/XXX/..X/..X', '5': 'XXX/X../XXX/..X/XXX', '6': 'XXX/X../XXX/X.X/XXX', '7': 'XXX/..X/.X./.X./.X.', '8': 'XXX/X.X/XXX/X.X/XXX',
 '9': 'XXX/X.X/XXX/..X/XXX', ':': '.../.X./.../.X./...', ';': '.../.X./.../.X./X..', '<': '..X/.X./X../.X./..X', '=': '.../XXX/.../XXX/...',
 '>': 'X../.X./..X/.X./X..', '?': 'XXX/..X/.X./.../.X.', '@': 'XXX/X.X/X.X/X../XXX', 'A': '.X./X.X/XXX/X.X/X.X', 'B': 'XX./X.X/XX./X.X/XX.',
 'C': '.XX/X../X../X../.XX', 'D': 'XX./X.X/X.X/X.X/XX.', 'E': 'XXX/X../XX./X../XXX', 'F': 'XXX/X../XX./X../X..', 'G': '.XX/X../X.X/X.X/.XX',
 'H': 'X.X/X.X/XXX/X.X/X.X', 'I': 'XXX/.X./.X./.X./XXX', 'J': '..X/..X/..X/X.X/.X.', 'K': 'X.X/X.X/XX./X.X/X.X', 'L': 'X../X../X../X../XXX',
 'M': 'X.X/XXX/XXX/X.X/X.X', 'N': 'XX./X.X/X.X/X.X/X.X', 'O': '.X./X.X/X.X/X.X/.X.', 'P': 'XX./X.X/XX./X../X..', 'Q': '.X./X.X/X.X/XXX/.XX',
 'R': 'XX./X.X/XX./X.X/X.X', 'S': '.XX/X../.X./..X/XX.', 'T': 'XXX/.X./.X./.X./.X.', 'U': 'X.X/X.X/X.X/X.X/XXX', 'V': 'X.X/X.X/X.X/X.X/.X.',
 'W': 'X.X/X.X/XXX/XXX/X.X', 'X': 'X.X/X.X/.X./X.X/X.X', 'Y': 'X.X/X.X/.X./.X./.X.', 'Z': 'XXX/..X/.X./X../XXX', '[': 'XX./X../X../X../XX.',
 '\\': 'X../X../.X./..X/..X', ']': '.XX/..X/..X/..X/.XX', '^': '.X./X.X/.../.../...', '_': '.../.../.../.../XXX',
}
FONT_COLS = [(110, 255, 130), (255, 200, 60), (255, 80, 60), (255, 255, 255), (110, 220, 255), (150, 70, 62)]
def hudfont():
    im = Image.new('RGBA', (64 * 4, 6 * len(FONT_COLS)), (0, 0, 0, 0))
    for r, col in enumerate(FONT_COLS):
        for i in range(64):
            g = G35.get(chr(32 + i))
            if not g: continue
            for y, row in enumerate(g.split('/')):
                for x, c in enumerate(row):
                    if c == 'X': im.putpixel((i * 4 + x, r * 6 + y), (*col, 255))
    im.save(os.path.join(HERE, 'hudfont.png'))

# ---------------------------------------------------------------- the cockpit
CW, CHT = 160, 152       # drawn 16 px left and 12 px up of the screen, so it can sway
def cockpit(name, style):
    S = 4
    im = Image.new('RGBA', (CW * S, CHT * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    def P(pts): return [(x * S, y * S) for x, y in pts]
    steel, dark, lite, edge = (58, 64, 78, 255), (30, 33, 42, 255), (96, 104, 122, 255), (14, 15, 20, 255)
    ox, oy = 16, 12          # the screen's corner in the picture
    dash = oy + 93           # the top of the dashboard
    if style == 'a':         # angular: a peaked top bar, raked side struts, a dash with a raised centre
        d.polygon(P([(0, 0), (CW, 0), (CW, oy + 9), (ox + 100, oy + 3), (ox + 28, oy + 3), (0, oy + 9)]), fill=steel)
        d.polygon(P([(0, 0), (ox + 5, 0), (ox + 11, dash + 4), (0, dash + 4)]), fill=steel)
        d.polygon(P([(CW, 0), (CW - ox - 5, 0), (CW - ox - 11, dash + 4), (CW, dash + 4)]), fill=steel)
        d.polygon(P([(0, dash + 2), (ox + 30, dash + 2), (ox + 40, dash - 6), (ox + 88, dash - 6), (ox + 98, dash + 2), (CW, dash + 2), (CW, CHT), (0, CHT)]), fill=steel)
        d.line(P([(ox + 5, 0), (ox + 11, dash + 2)]), fill=lite, width=S); d.line(P([(CW - ox - 5, 0), (CW - ox - 11, dash + 2)]), fill=lite, width=S)
        d.line(P([(0, oy + 9), (ox + 28, oy + 3), (ox + 100, oy + 3), (CW, oy + 9)]), fill=edge, width=S)
        d.line(P([(ox + 11, dash + 2), (ox + 30, dash + 2), (ox + 40, dash - 6), (ox + 88, dash - 6), (ox + 98, dash + 2), (CW - ox - 11, dash + 2)]), fill=lite, width=S)
    elif style == 'b':       # a bubble canopy: thin bowed frame, two braces, a low rounded dash
        d.rectangle(P([(0, 0), (CW, oy + 4)]), fill=steel)
        d.polygon(P([(0, 0), (ox + 3, 0), (ox + 6, dash + 4), (0, dash + 4)]), fill=steel)
        d.polygon(P([(CW, 0), (CW - ox - 3, 0), (CW - ox - 6, dash + 4), (CW, dash + 4)]), fill=steel)
        d.line(P([(ox + 40, oy + 4), (ox + 30, dash + 4)]), fill=steel, width=2 * S); d.line(P([(ox + 88, oy + 4), (ox + 98, dash + 4)]), fill=steel, width=2 * S)
        d.pieslice(P([(ox - 30, dash - 4), (ox + 158, dash + 90)]), 180, 360, fill=steel)
        d.rectangle(P([(0, dash + 30), (CW, CHT)]), fill=steel)
        d.arc(P([(ox - 30, dash - 4), (ox + 158, dash + 90)]), 180, 360, fill=lite, width=S)
    else:                    # a bunker: heavy armoured hood, a deep brow, corner gussets
        d.rectangle(P([(0, 0), (CW, oy + 12)]), fill=steel)
        d.rectangle(P([(0, 0), (ox + 12, CHT)]), fill=steel); d.rectangle(P([(CW - ox - 12, 0), (CW, CHT)]), fill=steel)
        d.rectangle(P([(0, dash), (CW, CHT)]), fill=steel)
        for sx in (0, 1):
            x0 = ox + 12 if sx == 0 else CW - ox - 12; s = 1 if sx == 0 else -1
            d.polygon(P([(x0, oy + 12), (x0 + s * 16, oy + 12), (x0, oy + 28)]), fill=steel)
            d.polygon(P([(x0, dash), (x0 + s * 16, dash), (x0, dash - 16)]), fill=steel)
        d.rectangle(P([(ox + 12, oy + 12), (CW - ox - 12, oy + 13)]), fill=edge); d.rectangle(P([(ox + 12, dash - 1), (CW - ox - 12, dash)]), fill=lite)
    # dashboard panels: dark wells where the instruments are drawn (doll, radar, weapons)
    wy = dash + 5
    for (x0, x1) in ((ox + 2, ox + 30), (ox + 46, ox + 82), (ox + 98, ox + 126)):
        d.rectangle(P([(x0, wy), (x1, oy + 127)]), fill=dark, outline=edge, width=S)
    small = im.resize((CW, CHT), Image.LANCZOS); a = np.array(small)
    a[..., 3] = np.where(a[..., 3] > 127, 255, 0)
    # rivets and a little wear, drawn at 1x
    R = random.Random(7)
    for (x, y) in [(ox + 20, oy + 1), (ox + 64, oy + 0), (ox + 108, oy + 1), (ox + 3, oy + 30), (ox + 5, oy + 60), (ox + 124, oy + 30), (ox + 122, oy + 60), (ox + 36, dash + 1), (ox + 92, dash + 1)]:
        if a[y, x, 3]: a[y, x, :3] = (128, 136, 150); a[y + 1, x, :3] = (20, 22, 28)
    for _ in range(260):
        x, y = R.randrange(CW), R.randrange(CHT)
        if a[y, x, 3] and tuple(a[y, x, :3]) == steel[:3]: a[y, x, :3] = [max(0, min(255, int(c) + R.choice((-9, -5, 6)))) for c in a[y, x, :3]]
    Image.fromarray(a, 'RGBA').save(os.path.join(HERE, name + '.png'))

# ---------------------------------------------------------------- effects
def fx():
    R = np.random.RandomState(3)
    # an explosion: 4 frames of 32 px, a white-hot core cooling to orange and smoke
    sheet = np.zeros((32, 128, 4), np.uint8)
    yy, xx = np.mgrid[0:32, 0:32]
    for f in range(4):
        n = R.rand(8, 8); n = np.array(Image.fromarray((n * 255).astype(np.uint8)).resize((32, 32), Image.BICUBIC)) / 255.0
        r = np.hypot(xx - 15.5, yy - 15.5) / (7 + f * 3.2) + (n - 0.5) * 0.7
        heat = np.clip(1.15 - r - f * 0.16, 0, 1)
        col = np.zeros((32, 32, 3))
        col[..., 0] = np.clip(heat * 3, 0, 1) * 255; col[..., 1] = np.clip(heat * 3 - 0.9, 0, 1) * 255; col[..., 2] = np.clip(heat * 3 - 2.1, 0, 1) * 255
        dark = (heat < 0.3) & (heat > 0.06)
        col[dark] = (70 - f * 8, 60 - f * 8, 58 - f * 8)
        sheet[:, f * 32:(f + 1) * 32, :3] = col; sheet[:, f * 32:(f + 1) * 32, 3] = np.where(heat > 0.06, 255, 0)
    Image.fromarray(sheet, 'RGBA').save(os.path.join(HERE, 'boom.png'))
    # smoke: 3 puffs of 16 px, light to dark
    sm = np.zeros((16, 48, 4), np.uint8); yy, xx = np.mgrid[0:16, 0:16]
    for f, g in enumerate((150, 96, 52)):
        n = R.rand(5, 5); n = np.array(Image.fromarray((n * 255).astype(np.uint8)).resize((16, 16), Image.BICUBIC)) / 255.0
        r = np.hypot(xx - 7.5, yy - 7.5) / 7.5 + (n - 0.5) * 0.6
        sm[:, f * 16:(f + 1) * 16, :3] = (g + (n[..., None] - 0.5) * 50).clip(0, 255); sm[:, f * 16:(f + 1) * 16, 3] = np.where((r < 0.85) & (np.hypot(xx - 7.5, yy - 7.5) < 7.6), 255, 0)
    Image.fromarray(sm, 'RGBA').save(os.path.join(HERE, 'smoke.png'))
    # a glow: a round light for muzzle flashes and blasts, drawn additively. A few hard steps on pure
    # black (the baker keeps 16 colours: a soft ramp would leave a faint lit square round it)
    yy, xx = np.mgrid[0:16, 0:16]; r = np.hypot(xx - 7.5, yy - 7.5) / 7.0
    g = np.floor(np.clip(1 - r, 0, 1) ** 1.3 * 6) / 6
    gl = np.zeros((16, 16, 4), np.uint8); gl[..., 0] = g * 255; gl[..., 1] = g * 215; gl[..., 2] = g * 140; gl[..., 3] = 255
    Image.fromarray(gl, 'RGBA').save(os.path.join(HERE, 'glow.png'))

def icon():
    im = Image.new('RGB', (60, 60), (20, 24, 34)); d = ImageDraw.Draw(im)
    for y in range(60): d.line([(0, y), (59, y)], fill=(int(120 - y * 1.4) if y < 40 else 40, int(60 + y * 0.4) if y < 40 else 34, 40 if y < 40 else 30))
    d.polygon([(0, 40), (14, 33), (30, 38), (46, 31), (59, 37), (59, 59), (0, 59)], fill=(34, 28, 30))
    hull, dk = (205, 170, 70), (60, 52, 44)
    d.polygon([(21, 14), (39, 14), (42, 30), (18, 30)], fill=hull); d.rectangle([26, 8, 34, 14], fill=hull); d.rectangle([27, 10, 33, 12], fill=(255, 210, 90))
    d.rectangle([11, 15, 18, 22], fill=dk); d.rectangle([42, 15, 49, 22], fill=dk); d.rectangle([11, 22, 16, 34], fill=hull); d.rectangle([44, 22, 49, 34], fill=hull)
    d.rectangle([23, 30, 37, 35], fill=dk); d.rectangle([21, 35, 27, 47], fill=hull); d.rectangle([33, 35, 39, 47], fill=hull)
    d.rectangle([19, 47, 28, 51], fill=dk); d.rectangle([32, 47, 41, 51], fill=dk)
    d.line([(13, 34), (13, 38)], fill=(255, 80, 50)); d.line([(47, 34), (47, 38)], fill=(255, 80, 50))
    im.save(os.path.join(HERE, '..', 'icon.png'))

if __name__ == '__main__':
    hudfont(); cockpit('cockpit_a', 'a'); cockpit('cockpit_b', 'b'); cockpit('cockpit_c', 'c'); fx(); icon()
    print('art written')
