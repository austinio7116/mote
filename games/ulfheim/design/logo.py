"""The ULFHEIM logos. logo.py OUT.png [title.ppm] : draws the choices A to D, each on the title picture, and saves each as OUT_A.png ... (transparent)"""
import sys, numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage as nd
K = 8      # drawn at eight times the size, then brought down
LET = dict(U=([[(0, 0), (0, .84), (.17, 1), (.45, 1), (.62, .84), (.62, 0)]], .62), L=([[(0, 0), (0, 1), (.5, .84)]], .5), F=([[(0, 1), (0, 0), (.54, -.0)], [(0, .5), (.42, .42)]], .5), H=([[(0, 0), (0, 1)], [(.6, 0), (.6, 1)], [(0, .4), (.6, .58)]], .6), E=([[(.5, 0), (0, 0), (0, 1), (.52, 1)], [(0, .5), (.42, .5)]], .5), I=([[(0, 0), (0, 1)]], 0), M=([[(0, 1), (0, 0), (.4, .5), (.8, 0), (.8, 1)]], .8))
def stroke(d, P, w):
    for a, b in zip(P, P[1:]):
        a, b = np.array(a, float), np.array(b, float); u = (b - a) / np.hypot(*(b - a)); n = np.array((-u[1], u[0])) * w / 2; d.polygon([tuple(q) for q in (a + n, b + n, b - n, a - n)], fill=255)
    for q in P[1:-1]: d.polygon([(q[0] - w / 2, q[1]), (q[0], q[1] - w / 2), (q[0] + w / 2, q[1]), (q[0], q[1] + w / 2)], fill=255); d.rectangle((q[0] - w * .36, q[1] - w * .36, q[0] + w * .36, q[1] + w * .36), fill=255)
def word(W, H, top, h, w, gap, tall=None, sx=1.):
    """the letters as a mask; tall: how much taller the first and last are"""
    im = Image.new('L', (W * K, H * K)); d = ImageDraw.Draw(im); T = 'ULFHEIM'; tot = sum(LET[c][1] * h * sx + w for c in T) + gap * 6; x = (W - tot) / 2 + w / 2
    for i, c in enumerate(T):
        P, a = LET[c]; e = tall if tall and i in (0, 6) else 0; y0, hh = top + w / 2 - (e or 0) * .35, h - w + (e or 0)
        for s in P: stroke(d, [((x + px * h * sx) * K, (y0 + py * hh) * K) for px, py in s], w * K)
        x += a * h * sx + w + gap
    return np.array(im) > 127
def bevel(m, deep, light=(-.55, -.8)):
    """0 to 1: how much light each point of a cut shape catches"""
    z = np.minimum(nd.distance_transform_edt(m), deep * K); z = nd.gaussian_filter(z, 1.5); gy, gx = np.gradient(z); return gx * light[0] * -1 + gy * light[1] * -1, z / (deep * K)
def ramp(v, C):
    C = np.array(C, float); v = np.clip(v, 0, .9999) * (len(C) - 1); i = v.astype(int); return C[i] + (C[i + 1] - C[i]) * (v - i)[..., None]
def down(rgb, m):      # area average, with a clear edge
    H, W = m.shape; q = lambda a: a.reshape(H // K, K, W // K, K, -1).mean((1, 3)); a = q(m[..., None].astype(float)); c = q(rgb * m[..., None]) / np.maximum(a, 1e-6); return np.dstack((c, (a > .42) * 255.)).clip(0, 255).astype(np.uint8)
def hexs(s): return [tuple(int(q[i:i + 2], 16) for i in (0, 2, 4)) for q in s.split()]
def lay(base, top, glow=None):
    if glow is not None: base = np.clip(base + glow, 0, 255)
    a = top[..., 3:] / 255.; return base * (1 - a) + top[..., :3] * a
def shadow(im, dx, dy, k):
    a = np.roll(im[..., 3] > 0, (dy, dx), (0, 1)); a[:dy] = 0; o = np.zeros(im.shape, np.uint8); o[a] = (*k, 255); return np.array(Image.alpha_composite(Image.fromarray(o), Image.fromarray(im)))
def wolf(W, H, cx, top, s, C):
    """a wolf's head from the front, in flat facets. C: ear, brow, cheek, muzzle, nose, eye"""
    im = Image.new('RGBA', (W * K, H * K)); d = ImageDraw.Draw(im)
    def p(k, *P):
        for f in (1, -1): d.polygon([((cx + f * x * s) * K, (top + y * s) * K) for x, y in P], fill=(*C[k], 255))
    p(2, (0, .30), (.30, .24), (.58, .46), (.66, .66), (.48, .70), (.52, .84), (.32, .80), (.22, 1.02), (0, 1.10)); p(0, (.16, .30), (.42, -.08), (.56, .46)); p(4, (.28, .28), (.41, .06), (.48, .40)); p(1, (0, .22), (.20, .24), (.42, .42), (.20, .52), (.10, .62), (0, .60)); p(3, (0, .56), (.10, .58), (.20, .84), (.10, 1.0), (0, 1.04)); p(4, (0, .86), (.09, .86), (.05, .95), (0, .97)); p(5, (.13, .55), (.36, .44), (.29, .56), (.17, .60)); p(6, (0, .22), (.05, .24), (.04, .84), (0, .84))
    a = np.array(im).astype(float); m = a[..., 3] > 0; return down(a[..., :3], m)
def noise(sh, s, seed): r = np.random.RandomState(seed); return nd.zoom(r.rand(sh[0] // s + 2, sh[1] // s + 2), s, order=1)[:sh[0], :sh[1]]
W, H = 128, 48
def A():      # cut from ice, with snow lying on it
    m = word(W, H, 7, 25, 5.2, 2.0, None, .80); b, z = bevel(m, 2.6); yy = np.linspace(0, 1, H * K)[:, None]; v = .50 + .42 * b - .10 * (yy - .4) + .10 * (noise(m.shape, 26, 3) - .5); rgb = ramp(v, hexs('16305e 2a62a0 4a9ad2 8fd4f2 d8f6ff ffffff'))
    up = m & ~np.roll(m, int(2.2 * K), 0); snow = np.zeros_like(m); r = np.random.RandomState(4)      # snow: a cap over every top edge, thicker in the middle
    edge = m & ~np.roll(m, 1, 0); thick = nd.gaussian_filter(edge.astype(float), (0, 7)); ys, xs = np.where(edge)
    for y, x in zip(ys, xs):
        t = int((.9 + 1.5 * min(1, thick[y, x] * 1.1)) * K); snow[max(0, y - t):y + int(1.1 * K + 4 * np.sin(x * .09)), x] = 1
    rgb[snow] = (246, 251, 255); lo = snow & ~np.roll(snow, -int(.9 * K), 0); rgb[lo] = (176, 206, 236); m2 = m | snow
    for x, l in ((14, 6), (31, 4), (45, 5), (71, 6), (91, 3), (118, 5)):      # icicles
        yb = np.where(m[:, x * K])[0]
        if len(yb):
            y = yb.max()
            for q in range(l * K): w = int((1 - q / (l * K)) * 1.1 * K); m2[y + q, x * K - w:x * K + w] = 1; rgb[y + q, x * K - w:x * K + w] = (150, 212, 244) if q < l * K * .7 else (220, 246, 255)
    return shadow(down(rgb, m2), 1, 1, (14, 22, 50)), None
def B():      # forged steel with a wolf's head over the middle
    m = word(W, H, 22, 21, 5.0, 2.2, 5, .86); b, z = bevel(m, 2.4); yy = (np.arange(H * K) / K - 19) / 24; v = np.where(yy < .52, .78 - .55 * yy, .30 + .75 * (yy - .52))[:, None] + .34 * b; rgb = ramp(v, hexs('2a3252 5a6c94 9cb2d2 dae8f6 ffffff')); im = shadow(down(rgb, m), 1, 1, (12, 14, 34))
    w = wolf(W, H, 64, 1.5, 21, hexs('5a6c8e b8c8de 8498b8 e6eef8 1c2238 5ae0ff dfe8f4')); return np.array(Image.alpha_composite(Image.fromarray(shadow(w, 1, 1, (12, 14, 34))), Image.fromarray(im))), None
def C_():      # runes cut in stone, lit from inside
    s = Image.new('L', (W * K, H * K)); d = ImageDraw.Draw(s); d.polygon([(q[0] * K, q[1] * K) for q in ((5, 9), (22, 5), (50, 7), (83, 4), (108, 7), (124, 10), (122, 24), (125, 35), (104, 41), (77, 39), (47, 42), (21, 39), (3, 36), (6, 23))], fill=255); s = np.array(s) > 127
    n = noise(s.shape, 34, 8) * .6 + noise(s.shape, 11, 9) * .4; b, z = bevel(s, 3); gy, gx = np.gradient(nd.gaussian_filter(n, 5)); v = .42 + .5 * b * (z < .98) + 9 * (gx + gy) + .18 * (n - .5); rgb = ramp(v, hexs('1a1e34 303a56 4c5a78 7484a2 a8b8cc'))
    m = word(W, H, 12, 21, 3.6, 3.4, None, .84); dist = nd.distance_transform_edt(m) / K; rgb[nd.binary_dilation(m, iterations=int(.9 * K))] = (18, 22, 44); rgb[m] = ramp(dist / 1.8, hexs('1f8fd8 4fd0ff b8f6ff ffffff'))[m]
    g = nd.gaussian_filter(m[K // 2::K, K // 2::K].astype(float), 2.4)[..., None] * np.array((10, 70, 110.)); im = down(rgb, s).astype(float); im[..., :3] = np.clip(im[..., :3] + g, 0, 255); return shadow(im.astype(np.uint8), 1, 2, (10, 12, 30)), g * .5
def D():      # gold letters over a pale moon with the wolf dark against it
    yy, xx = np.mgrid[:H * K, :W * K] / K; r = np.hypot(xx - 64, yy - 20); mo = r < 19.5; n = noise(mo.shape, 40, 5); rgb = ramp(.95 - .016 * r - .25 * (n > .62), hexs('6e8ec4 a8c4ea dcecff ffffff')); moon = down(rgb, mo)
    w = wolf(W, H, 64, 2.5, 27, hexs('1c2850 26366a 1a2448 32467e 0e1430 ffb838 3a5090')); m = word(W, H, 26, 19, 4.8, 2.4, 4, .95); b, z = bevel(m, 2.4); v = .52 + .42 * b - .02 * (yy - 35); l = shadow(down(ramp(v, hexs('5a2410 a8501c e89a30 ffd76a fff6cc')), m), 1, 1, (24, 12, 24))
    im = Image.alpha_composite(Image.fromarray(moon), Image.fromarray(w)); return np.array(Image.alpha_composite(im, Image.fromarray(l))), None
if __name__ == '__main__':
    out = sys.argv[1]; bg = np.array(Image.open(sys.argv[2]).convert('RGB')).astype(float); sheet = Image.new('RGB', (4 * 396 + 12, 560), (24, 26, 34)); dr = ImageDraw.Draw(sheet)
    from PIL import ImageFont
    F = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 20)
    for i, (k, f, n) in enumerate((('A', A, 'A  Ice and snow'), ('B', B, 'B  Steel, wolf above'), ('C', C_, 'C  Runes in stone'), ('D', D, 'D  Gold, wolf and moon'))):
        l, g = f(); Image.fromarray(l).save(out.replace('.png', '_%s.png' % k)); t = bg.copy(); t[:H] = lay(t[:H], l, g); im = Image.fromarray(t.clip(0, 255).astype(np.uint8)); sheet.paste(im.resize((384, 384), 0), (12 + i * 396, 44)); sheet.paste(im, (12 + i * 396, 432)); dr.text((14 + i * 396, 12), n, font=F, fill=(240, 240, 250)); dr.text((150 + i * 396, 480), 'actual size', font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 14), fill=(150, 155, 170))
    sheet.save(out)
