"""Makes pixel art of a rendered picture: glow round the lights, contrast, few colours.   pix.pixel(im, w, h, colours)"""
import numpy as np
from PIL import Image, ImageFilter, ImageEnhance
def pixel(im, w, h, n=48, glow=.55, sat=1.25, con=1.12, sharp=70):
    im = im.convert('RGB'); a = np.asarray(im).astype(float); hot = Image.fromarray((np.clip(a - 190, 0, 65) * 3.9).astype('u1')); s = im.width / 60
    for r, k in ((s * .8, .5), (s * 3, .5)): a = a + np.asarray(hot.filter(ImageFilter.GaussianBlur(r))).astype(float) * k * glow
    im = Image.fromarray(np.clip(a, 0, 255).astype('u1')); im = ImageEnhance.Contrast(ImageEnhance.Color(im).enhance(sat)).enhance(con).resize((w, h), Image.LANCZOS).filter(ImageFilter.UnsharpMask(.7, sharp, 0)); return few(im, n) if n else im
def few(im, n, seed=1):      # the n colours that suit it best
    a = np.asarray(im).astype(float); p = a.reshape(-1, 3); w = np.array([.8, 1.1, .7]); q = p * w; g = np.random.default_rng(seed); c = [q[g.integers(len(q))]]
    for _ in range(n - 1): d = np.min([((q - x) ** 2).sum(1) for x in c], 0); c.append(q[g.choice(len(q), p=d / d.sum())] if d.sum() else q[0])
    c = np.array(c)
    for _ in range(14):
        k = np.argmin(((q[:, None] - c[None]) ** 2).sum(2), 1)
        for i in range(n):
            if (k == i).any(): c[i] = q[k == i].mean(0)
    return Image.fromarray(np.clip((c / w)[k], 0, 255).round().astype('u1').reshape(a.shape))
