#!/usr/bin/env python3
"""fx.png: weapon pickups and gunfire effects, drawn at 4x and shrunk.

  row 0 (16 px): pistol, SMG, shotgun, ammo box          (pickup icons)
  row 1 (16 px): muzzle flash, hit spark, smoke puff, blood-free dust puff
  row 2 (32 px): explosion, two frames
"""
import math, os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
S = 4

def canvas(w, h): return Image.new('RGBA', (w * S, h * S), (0, 0, 0, 0))

def shrink(im, w, h):
    a = np.array(im.resize((w, h), Image.LANCZOS))
    a[..., 3] = np.where(a[..., 3] > 100, 255, 0)
    return Image.fromarray(a, 'RGBA')

def gun_icon(kind, plain=False):
    im = canvas(16, 16); d = ImageDraw.Draw(im)
    s = lambda pts: [(x * S, y * S) for x, y in pts]
    metal, dark, grip = (70, 72, 84, 255), (28, 28, 36, 255), (120, 78, 50, 255)
    hi = (170, 176, 196, 255)
    if kind == 'pistol':
        d.polygon(s([(2.5, 5), (13, 5), (13, 8), (7, 8), (6.5, 12.5), (3.5, 12.5), (4, 8), (2.5, 8)]), fill=dark)
        d.polygon(s([(3, 5.5), (12.5, 5.5), (12.5, 6.4), (3, 6.4)]), fill=hi)
    elif kind == 'smg':
        d.polygon(s([(1.5, 5), (14, 5), (14, 8), (9, 8), (9.5, 13.5), (7.5, 13.5), (7, 8), (5, 8), (5, 11), (3, 11), (3, 8), (1.5, 8)]), fill=dark)
        d.polygon(s([(2, 5.5), (13.5, 5.5), (13.5, 6.4), (2, 6.4)]), fill=hi)
    elif kind == 'shotgun':
        d.polygon(s([(0.5, 6), (15.5, 6), (15.5, 8), (6, 8), (4.5, 11.5), (1, 11.5), (2.5, 8), (0.5, 8)]), fill=dark)
        d.polygon(s([(1, 6.2), (15, 6.2), (15, 6.9), (1, 6.9)]), fill=hi)
        d.polygon(s([(1, 8.3), (4.5, 8.3), (3.5, 11), (1.5, 11)]), fill=grip)
        d.polygon(s([(8, 8), (11.5, 8), (11.5, 9.4), (8, 9.4)]), fill=grip)
    elif kind == 'medkit':
        d.rounded_rectangle([2.5 * S, 4 * S, 13.5 * S, 13 * S], radius=1.5 * S, fill=(246, 246, 244, 255))
        d.rectangle([6.8 * S, 5.5 * S, 9.2 * S, 11.5 * S], fill=(230, 40, 50, 255))
        d.rectangle([4.5 * S, 7.3 * S, 11.5 * S, 9.7 * S], fill=(230, 40, 50, 255))
        d.rectangle([6 * S, 2.6 * S, 10 * S, 4 * S], fill=(120, 120, 130, 255))
    elif kind == 'vest':
        d.polygon(s([(4, 3), (6.5, 3), (8, 5), (9.5, 3), (12, 3), (13, 6), (12.5, 13.5), (3.5, 13.5), (3, 6)]), fill=(46, 70, 130, 255))
        d.polygon(s([(5, 8), (11, 8), (11, 9.2), (5, 9.2)]), fill=(220, 220, 230, 255))
    else:  # ammo box
        d.rectangle([2.5 * S, 6 * S, 13.5 * S, 13 * S], fill=(90, 110, 60, 255))
        d.rectangle([2.5 * S, 6 * S, 13.5 * S, 7.4 * S], fill=(120, 140, 80, 255))
        for k in range(4):
            x = 4 + k * 2.6
            d.rectangle([x * S, 2.5 * S, (x + 1.5) * S, 6 * S], fill=(230, 180, 70, 255))
            d.ellipse([x * S, 1.8 * S, (x + 1.5) * S, 3.4 * S], fill=(200, 120, 60, 255))
    if plain:
        # light, for the HUD over the street
        a = np.array(shrink(im, 16, 16)).astype(float)
        m = a[..., 3] > 0
        a[m, :3] = 255 - a[m, :3] * 0.3
        return Image.fromarray(a.astype(np.uint8), 'RGBA')
    # a soft gold ring so it reads as something to pick up
    ring = canvas(16, 16); dr = ImageDraw.Draw(ring)
    dr.ellipse([0.4 * S, 0.4 * S, 15.6 * S, 15.6 * S], outline=(255, 214, 90, 255), width=int(1.1 * S))
    ring.alpha_composite(im)
    return shrink(ring, 16, 16)

def burst(w, h, core, edge, spikes, r_in, r_out, seed):
    im = canvas(w, h); d = ImageDraw.Draw(im)
    cx, cy = w * S / 2, h * S / 2
    rng = np.random.default_rng(seed)
    pts = []
    for k in range(spikes * 2):
        a = k * math.pi / spikes + rng.uniform(-0.15, 0.15)
        r = (r_out if k % 2 == 0 else r_in) * S * rng.uniform(0.8, 1.0)
        pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    d.polygon(pts, fill=edge)
    d.ellipse([cx - r_in * 0.75 * S, cy - r_in * 0.75 * S, cx + r_in * 0.75 * S, cy + r_in * 0.75 * S], fill=core)
    return shrink(im, w, h)

def puff(w, h, col, seed, n=6):
    im = canvas(w, h); d = ImageDraw.Draw(im)
    rng = np.random.default_rng(seed)
    for k in range(n):
        r = rng.uniform(0.18, 0.3) * w * S
        x = w * S / 2 + rng.uniform(-0.2, 0.2) * w * S; y = h * S / 2 + rng.uniform(-0.2, 0.2) * h * S
        c = tuple(int(v * rng.uniform(0.85, 1.1)) for v in col[:3]) + (255,)
        d.ellipse([x - r, y - r, x + r, y + r], fill=c)
    return shrink(im, w, h)

def explosion(frame):
    im = canvas(32, 32); d = ImageDraw.Draw(im)
    rng = np.random.default_rng(7 + frame)
    cx = cy = 16 * S
    big = 13 if frame == 0 else 15
    layers = [((120, 40, 40, 255), big), ((240, 110, 40, 255), big * 0.78), ((255, 200, 80, 255), big * 0.52), ((255, 250, 210, 255), big * 0.28)]
    if frame == 1: layers = [((70, 56, 60, 255), big), ((180, 70, 40, 255), big * 0.75), ((250, 150, 60, 255), big * 0.45)]
    for col, r in layers:
        for k in range(7):
            a = k / 7 * 2 * math.pi + rng.uniform(-0.3, 0.3)
            rr = r * rng.uniform(0.45, 0.6) * S
            x, y = cx + math.cos(a) * r * 0.45 * S, cy + math.sin(a) * r * 0.45 * S
            d.ellipse([x - rr, y - rr, x + rr, y + rr], fill=col)
    return shrink(im, 32, 32)

def main():
    sheet = Image.new('RGBA', (64, 96), (0, 0, 0, 0))
    for k, kind in enumerate(('pistol', 'smg', 'shotgun', 'ammo')):
        sheet.alpha_composite(gun_icon(kind), (k * 16, 0))
    sheet.alpha_composite(burst(16, 16, (255, 255, 220, 255), (255, 190, 60, 255), 6, 3.0, 7.5, 1), (0, 16))
    sheet.alpha_composite(burst(16, 16, (255, 255, 255, 255), (255, 230, 120, 255), 4, 1.6, 5.0, 2), (16, 16))
    sheet.alpha_composite(puff(16, 16, (120, 112, 124), 3), (32, 16))
    sheet.alpha_composite(puff(16, 16, (220, 200, 170), 4, 4), (48, 16))
    sheet.alpha_composite(explosion(0), (0, 32))
    sheet.alpha_composite(explosion(1), (32, 32))
    # row 4: the guns again without the ring, for the HUD
    for k, kind in enumerate(('pistol', 'smg', 'shotgun')):
        sheet.alpha_composite(gun_icon(kind, True), (k * 16, 64))
    # row 5: health and armour pickups
    sheet.alpha_composite(gun_icon('medkit'), (0, 80))
    sheet.alpha_composite(gun_icon('vest'), (16, 80))
    sheet.save(os.path.join(HERE, 'fx.png'))
    big = Image.new('RGB', (64, 96), (60, 50, 90)); big.paste(sheet, (0, 0), sheet)
    os.makedirs('/tmp/gt6', exist_ok=True)
    big.resize((384, 576), Image.NEAREST).save('/tmp/gt6/fx_preview.png')
    print('fx.png')

if __name__ == '__main__':
    main()
