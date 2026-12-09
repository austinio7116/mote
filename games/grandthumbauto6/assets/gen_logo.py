#!/usr/bin/env python3
"""The Grand Thumb Auto VI logo and launcher icon.

  logo.png       "grand / thumb / auto" in chunky rounded lowercase, white with
                 a deep purple drop shadow, and a neon-outline "VI" running
                 pink to orange
  logo_glow.png  the neon's glow on black, drawn additively over the logo
  ../icon.png    the launcher icon: the logo over a sunset with palms

The letters are drawn as thick round-capped strokes and arcs at 4x and
shrunk, so the curves come out clean. Original letterforms, made for this.
"""
import math, os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
SS = 4

# ---- the letters: strokes in a unit box (x-height 0..1, ascenders to -0.62,
# descenders to 1.35), each a list of ('line', x0, y0, x1, y1) and
# ('arc', cx, cy, r, a0, a1) in degrees (0 = right, 90 = down)
def ring(cx=0.42, cy=0.5, r=0.42): return [('arc', cx, cy, r, 0, 360)]
GLYPH = {
    'o': (0.84, ring()),
    'a': (0.84, ring() + [('line', 0.84, 0.1, 0.84, 1.0)]),
    'd': (0.84, ring() + [('line', 0.84, -0.62, 0.84, 1.0)]),
    'b': (0.84, ring() + [('line', 0.0, -0.62, 0.0, 1.0)]),
    'g': (0.84, ring() + [('line', 0.84, 0.1, 0.84, 1.08), ('arc', 0.42, 1.08, 0.42, 0, 150)]),
    'n': (0.84, [('line', 0.0, 0.05, 0.0, 1.0), ('arc', 0.42, 0.45, 0.42, 180, 360), ('line', 0.84, 0.45, 0.84, 1.0)]),
    'h': (0.84, [('line', 0.0, -0.62, 0.0, 1.0), ('arc', 0.42, 0.45, 0.42, 180, 360), ('line', 0.84, 0.45, 0.84, 1.0)]),
    'u': (0.84, [('line', 0.0, 0.0, 0.0, 0.55), ('arc', 0.42, 0.55, 0.42, 0, 180), ('line', 0.84, 0.0, 0.84, 1.0)]),
    'm': (1.3, [('line', 0.0, 0.05, 0.0, 1.0), ('arc', 0.325, 0.4, 0.325, 180, 360), ('line', 0.65, 0.4, 0.65, 1.0),
                ('arc', 0.975, 0.4, 0.325, 180, 360), ('line', 1.3, 0.4, 1.3, 1.0)]),
    'r': (0.6, [('line', 0.0, 0.05, 0.0, 1.0), ('arc', 0.42, 0.45, 0.42, 190, 290)]),
    't': (0.6, [('line', 0.2, -0.45, 0.2, 0.7), ('arc', 0.52, 0.7, 0.32, 90, 180), ('line', -0.06, 0.08, 0.6, 0.08)]),
}

def text_strokes(word, x0, y0, size, gap=0.4):
    """the strokes of a word in pixels: (kind, params...) with size = x-height"""
    out = []
    x = x0
    for ch in word:
        w, strokes = GLYPH[ch]
        for st in strokes:
            if st[0] == 'line':
                _, a, b, c, d = st
                out.append(('line', x + a * size, y0 + b * size, x + c * size, y0 + d * size))
            else:
                _, cx, cy, r, a0, a1 = st
                out.append(('arc', x + cx * size, y0 + cy * size, r * size, a0, a1))
        x += (w + gap) * size
    return out, x

def draw_strokes(d, strokes, width, fill, dx=0, dy=0):
    for st in strokes:
        if st[0] == 'line':
            _, x0, y0, x1, y1 = st
            d.line([(x0 + dx, y0 + dy), (x1 + dx, y1 + dy)], fill=fill, width=int(width))
            for (x, y) in ((x0, y0), (x1, y1)):
                d.ellipse([x + dx - width / 2, y + dy - width / 2, x + dx + width / 2, y + dy + width / 2], fill=fill)
        else:
            _, cx, cy, r, a0, a1 = st
            n = max(8, int(abs(a1 - a0) / 6))
            pts = [(cx + dx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + dy + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
            d.line(pts, fill=fill, width=int(width), joint='curve')
            for (x, y) in (pts[0], pts[-1]):
                d.ellipse([x - width / 2, y - width / 2, x + width / 2, y + width / 2], fill=fill)

def vi_outline(x0, y0, h):
    """the neon VI as outline polygons (V and I), h tall"""
    w = h * 0.62
    t = h * 0.16
    V = [(x0, y0), (x0 + t * 1.05, y0), (x0 + w / 2, y0 + h * 0.76), (x0 + w - t * 1.05, y0), (x0 + w, y0), (x0 + w / 2 + t * 0.45, y0 + h), (x0 + w / 2 - t * 0.45, y0 + h)]
    ix = x0 + w + h * 0.12
    I = [(ix, y0), (ix + t, y0), (ix + t, y0 + h), (ix, y0 + h)]
    return V, I

def make_logo(W, H, size, vi_h, layout):
    """returns (logo RGBA, glow RGB) at W x H"""
    Wb, Hb = W * SS, H * SS
    s = size * SS
    img = Image.new('RGBA', (Wb, Hb), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    words = []
    for word, (lx, ly) in zip(('grand', 'thumb', 'auto'), layout['words']):
        st, xe = text_strokes(word, lx * SS, ly * SS, s)
        words.append(st)
    sw = s * 0.31
    # the drop shadow, then the letters
    for st in words: draw_strokes(d, st, sw + SS * 0.6, (58, 26, 92, 255), dx=SS * 1.6, dy=SS * 1.8)
    for st in words: draw_strokes(d, st, sw + SS * 0.6, (40, 18, 64, 255))
    for st in words: draw_strokes(d, st, sw, (255, 250, 246, 255))
    # the neon VI: a bright core line, pink at the top running to orange
    vx, vy = layout['vi']
    V, I = vi_outline(vx * SS, vy * SS, vi_h * SS)
    core = Image.new('RGBA', (Wb, Hb), (0, 0, 0, 0)); dc = ImageDraw.Draw(core)
    for poly in (V, I): dc.line(poly + [poly[0]], fill=(255, 255, 255, 255), width=int(SS * 1.3), joint='curve')
    grad = np.zeros((Hb, Wb, 3), np.uint8)
    for y in range(Hb):
        t = clamp((y - vy * SS) / (vi_h * SS), 0, 1)
        grad[y, :] = (255, int(80 + 110 * t), int(200 - 150 * t))
    cm = np.array(core)[..., 3] > 0
    a = np.array(img)
    a[cm, :3] = np.minimum(255, grad[cm].astype(int) + 60).astype(np.uint8); a[cm, 3] = 255
    img = Image.fromarray(a, 'RGBA')
    # the glow: the neon blurred wide, on black
    glow = Image.new('RGB', (Wb, Hb), (0, 0, 0))
    gl = np.zeros((Hb, Wb, 3), float)
    gl[cm] = grad[cm]
    g_img = Image.fromarray(gl.astype(np.uint8)).filter(ImageFilter.GaussianBlur(SS * 2.5))
    glow = Image.fromarray(np.clip(np.array(g_img).astype(float) * 2.2, 0, 255).astype(np.uint8))
    # down to size
    small = img.resize((W, H), Image.LANCZOS)
    sa = np.array(small); sa[..., 3] = np.where(sa[..., 3] > 110, 255, 0)
    return Image.fromarray(sa, 'RGBA'), glow.resize((W, H), Image.LANCZOS)

def clamp(v, a, b): return a if v < a else b if v > b else v

def main():
    # the title card logo: 120 x 76
    layout = dict(words=[(3, 10), (3, 34), (3, 58)], vi=(82, 36))
    logo, glow = make_logo(124, 82, 12, 34, layout)
    # the title card version: smaller, to sit in the sky above the two of them
    logo, glow = make_logo(62, 80, 8.2, 24, dict(words=[(2, 7), (2, 23), (2, 39)], vi=(6, 53)))
    logo.save(os.path.join(HERE, 'logo.png'))
    glow.save(os.path.join(HERE, 'logo_glow.png'))
    # the launcher icon: the logo over a sunset
    S = 60 * SS
    bg = np.zeros((S, S, 3), np.uint8)
    for y in range(S):
        t = y / S
        top, mid, low = np.array((96, 60, 170)), np.array((236, 110, 170)), np.array((255, 180, 120))
        c = top + (mid - top) * (t / 0.55) if t < 0.55 else mid + (low - mid) * ((t - 0.55) / 0.45)
        bg[y, :] = c
    bgi = Image.fromarray(bg)
    d = ImageDraw.Draw(bgi)
    d.rectangle([0, int(S * 0.8), S, S], fill=(120, 80, 160))                 # the sea
    for k in range(5): d.line([(S * 0.1 + k * S * 0.17, S * 0.84 + k % 2 * 8), (S * 0.18 + k * S * 0.17, S * 0.84 + k % 2 * 8)], fill=(255, 190, 160), width=SS)
    def palm(x, y, h):
        pc = (52, 24, 72)
        d.line([(x, y), (x + h * 0.15, y - h)], fill=pc, width=int(h * 0.07))
        for a in range(-160, 0, 28):
            ex, ey = x + h * 0.15 + math.cos(math.radians(a)) * h * 0.45, y - h + math.sin(math.radians(a)) * h * 0.2 + h * 0.12
            d.line([(x + h * 0.15, y - h), ((x + h * 0.15 + ex) / 2, y - h - h * 0.06), (ex, ey)], fill=pc, width=int(h * 0.05), joint='curve')
    palm(S * 0.06, S * 0.98, S * 0.55); palm(S * 0.9, S * 0.98, S * 0.42)
    bgi = bgi.resize((60, 60), Image.LANCZOS).convert('RGBA')
    ilogo, iglow = make_logo(60, 60, 7.2, 19, dict(words=[(3, 5), (3, 18), (3, 31)], vi=(37, 34)))
    out = np.array(bgi).astype(float)
    out[..., :3] = np.clip(out[..., :3] + np.array(iglow).astype(float) * 0.8, 0, 255)
    la = np.array(ilogo)
    m = la[..., 3] > 0
    out[m, :3] = la[m, :3]
    Image.fromarray(out.astype(np.uint8), 'RGBA').save(os.path.join(HERE, '..', 'icon.png'))
    # previews
    os.makedirs('/tmp/gt6', exist_ok=True)
    prev = Image.new('RGB', logo.size, (40, 30, 70))
    pa = np.array(prev).astype(float); pa = np.clip(pa + np.array(glow).astype(float), 0, 255)
    la = np.array(logo); m = la[..., 3] > 0; pa[m] = la[m, :3]
    Image.fromarray(pa.astype(np.uint8)).resize((logo.size[0] * 4, logo.size[1] * 4), Image.NEAREST).save('/tmp/gt6/logo_preview.png')
    Image.open(os.path.join(HERE, '..', 'icon.png')).resize((240, 240), Image.NEAREST).save('/tmp/gt6/icon_preview.png')
    print('logo.png, logo_glow.png, icon.png')

if __name__ == '__main__':
    main()
