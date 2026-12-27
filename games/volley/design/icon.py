"""The picture in the launcher: a ball kicking up dust off the line at sunset, the net and a full stadium behind it. Drawn large with a light, then made into pixel art of few colours.
  icon.py [grass|clay] [OUT.png] -> ../icon.png"""
import os, sys, math, numpy as np
from PIL import Image, ImageFilter
W = 60; K = 8; n = W * K; rng = np.random.default_rng(5); HERE = os.path.dirname(os.path.abspath(__file__))
yy, xx = np.mgrid[0:n, 0:n]; X = (xx + .5) / K; Y = (yy + .5) / K; im = np.zeros((n, n, 3)); h = lambda s: np.array([int(s[i:i + 2], 16) for i in (0, 2, 4)], float)
def ramp(t, cs): t = np.clip(t, 0, 1) * (len(cs) - 1); i = np.minimum(t.astype(int), len(cs) - 2); f = (t - i)[..., None]; c = np.array([h(q) for q in cs]); return c[i] * (1 - f) + c[i + 1] * f
def put(m, c): global im; m = np.clip(m, 0, 1)[..., None]; im = im * (1 - m) + c * m
def glow(cx, cy, r, c, s): global im; d = np.exp(-((X - cx) ** 2 + (Y - cy) ** 2) / (r * r)); im = im + d[..., None] * h(c) * s
def noise(k, seed): r = np.random.default_rng(seed); a = Image.fromarray((r.random((k, k)) * 255).astype('u1')).resize((n, n), 3); return np.asarray(a) / 255.
SUN = (45, 11); GRASS = 'clay' not in sys.argv
# the sky and the stadium
im = ramp(Y / 20, ['3a2a68', '7a3c80', 'd0607c', 'ff9c5c', 'ffd080']) * 1.
glow(*SUN, 13, 'ffb060', .55); put((X - SUN[0]) ** 2 + (Y - SUN[1]) ** 2 < 4.6 ** 2, h('fff4c8'))
rim = 13.5 + 5.2 * np.cos((X - 30) / 30 * 1.25) * -1 + 3.2      # the bowl of the stands
st = (Y > rim) & (Y < 30); put(st, ramp((Y - rim) / 14, ['5c3c70', '3c2c5c', '241c44']))
for r in range(5):
    for i in range(34):      # the crowd, dot by dot
        px_ = i * 1.9 + (r % 2) * .9 - 1; base = 13.5 - 5.2 * math.cos((px_ - 30) / 30 * 1.25) + 3.2 + 1.7 + r * 1.9; c = ['e86c5c', 'f0b468', 'd8d0e0', '6c8cd0', 'b46cb4', 'f0e0b0'][rng.integers(6)]; near = math.exp(-abs(px_ - SUN[0]) / 18); put(((X - px_) ** 2 + (Y - base) ** 2 < .62) & (Y < 26.6), h(c) * (.55 + .5 * near))
put((Y > 25.6) & (Y < 29.4), ramp((X - 8) / 50, ['1c3460', '2c4c84', '4c6ca0'])); put(np.abs(Y - 25.8) < .35, h('f0b080'))
# the clay
t = (Y - 29.2) / 31; gr = noise(60, 1) * .5 + noise(24, 2) * .5; put(Y > 29.2, ramp(t * .75 + (gr - .5) * .34 + .1 - .15 * np.abs(X - SUN[0]) / 60, ['f0a068', 'e07c48', 'c85c38', 'a84430', '843430'] if not GRASS else ['c8d868', '8cc04c', '58a040', '2c7c3c', '185838']))
if GRASS:      # mown stripes, running away from us, and the low sun on them
    sx = (X - 30) / (Y - 14) * 40; dark_ = (np.floor(sx / 17) % 2 == 0) & (Y > 29.2); put(dark_ * .30, h('0c4c34')); put((Y > 29.2) * np.exp(-((X - SUN[0]) / 13) ** 2) * np.clip(1 - (Y - 29) / 30, 0, 1) * .5, h('ffe880'))
# the line it hits, coming towards us
def quad(p, soft=.12):
    m = np.ones((n, n)); c = np.mean(p, 0)
    for a, b in zip(p, p[1:] + p[:1]):
        e = (X - a[0]) * (b[1] - a[1]) - (Y - a[1]) * (b[0] - a[0]); s = (c[0] - a[0]) * (b[1] - a[1]) - (c[1] - a[1]) * (b[0] - a[0]); L = math.hypot(b[0] - a[0], b[1] - a[1]); m *= np.clip(e * np.sign(s) / L / soft, 0, 1)
    return m
put(quad([(-6, 60.5), (-6, 53), (66, 40.2), (66, 43.6)]), ramp((X / 60) * .7 + (noise(50, 3) - .5) * .5 + .25, ['c8a8a0', 'f0dccc', 'fffaf0'])); put(quad([(-6, 60.9), (-6, 60.1), (66, 43.2), (66, 43.8)]) * .5, h('74303a'))
# the net
nt = 20.5 + 1.1 * np.cos((X - 30) / 30 * 1.6); mesh = (Y > nt) & (Y < 32.5) & ((np.abs((X + Y * .15) % 2.4 - 1.2) < .34) | (np.abs((Y - nt) % 2.2 - 1.1) < .30)); put(mesh * .8, h('181430')); put(((Y > nt) & (Y < 32.5)) * .30, h('181430')); put((Y > nt - 1.1) & (Y < nt + .9), ramp((Y - nt + 1.1) / 2, ['fffdf0', 'e8dce8', 'a898c0']))
# its shadow, long, away from the sun
CX, CY, R = 28.5, 30.0, 18.4; a, b = X - (CX - 7), Y - (CY + 19.2); put(np.clip(1.3 - np.sqrt((a / 17) ** 2 + ((b + a * .16) / 3.4) ** 2), 0, .3) * 2.4, h('54202c' if not GRASS else '0c3430'))
# what it throws up, flying away from where it struck
def spray(k, front):
    for i in range(k):
        a = math.radians(rng.uniform(188, 352) if not front else rng.choice([rng.uniform(180, 222), rng.uniform(318, 360)])); q = rng.uniform(.35, 1); d0 = (15 if not front else 21) + (13 if not front else 7) * q; ln = rng.uniform(1.2, 4.2) * (1.2 - q * .5); w_ = rng.uniform(.45, 1.05) * (1.25 - q * .5); ca, sa = math.cos(a), math.sin(a) * .62
        x0, y0 = CX + ca * d0, 47.5 + sa * d0; x1, y1 = x0 + ca * ln, y0 + sa * ln; L_ = math.hypot(x1 - x0, y1 - y0); t = np.clip(((X - x0) * (x1 - x0) + (Y - y0) * (y1 - y0)) / (L_ * L_), 0, 1); d = np.hypot(X - x0 - (x1 - x0) * t, Y - y0 - (y1 - y0) * t); lit = .45 + .6 * math.exp(-abs(x0 - SUN[0] + 4) / 20)
        put(np.clip((w_ * (.35 + .65 * t) - d) / .25, 0, 1), np.minimum(255, h((['fff0a0', 'd4f068', '8cd048', '4c9c3c'] if GRASS else ['fff0c0', 'ffd090', 'f89c60', 'd06c44'])[rng.integers(4)]) * (lit + .15)))
glow(CX + 4, 47, 9, 'fff0a0' if GRASS else 'ffc080', .32); spray(120, 0)
# the ball
dx, dy = (X - CX) / R, (Y - CY) / R; d2 = dx * dx + dy * dy; z = np.sqrt(np.maximum(0, 1 - d2)); L = np.array([.55, -.62, .56]); L /= np.linalg.norm(L); l = dx * L[0] + dy * L[1] + z * L[2]
fz = (noise(120, 4) - .5) * .16 + (noise(230, 6) - .5) * .12; col = ramp(l * .62 + .33 + fz, ['28401c', '4c6c20', '84a028', 'b8d034', 'e4f04c', 'faff94', 'ffffdc'])
bounce = np.clip(dy * .9 - .25, 0, 1) * np.clip(1 - l, 0, 1); col = col + bounce[..., None] * h('e07040' if not GRASS else '508830') * .55; rimt = np.clip(1 - z * 2.6, 0, 1) * np.clip(dx * .75 - dy * .7, 0, 1); col = col + rimt[..., None] * h('ffb060') * .9
an = math.radians(-24); u, v = dx * math.cos(an) + dy * math.sin(an), -dx * math.sin(an) + dy * math.cos(an)
for s in (-1, 1):      # the seams, sunk into the felt
    e = np.hypot(u - s * 1.16, v * .92) - .80; col = np.where((np.abs(e - s * 0) < .115)[..., None], col * .72, col); col = np.where((np.abs(e) < .068)[..., None], ramp(l * .7 + .35, ['6c7468', 'b8bcaa', 'f4f0dc', 'ffffff']), col)
spec = np.exp(-(((dx - .34) / .20) ** 2 + ((dy + .42) / .15) ** 2)); col = col + spec[..., None] * 60; put(np.clip((1 - np.sqrt(d2)) * R / .35, 0, 1), np.clip(col, 0, 255))
spray(26, 1); glow(*SUN, 20, 'ff9050', .10)
# down to 60, few colours, a little order in the shades
im = np.clip(im, 0, 255); s = np.asarray(Image.fromarray(im.astype('u1')).resize((W, W), Image.BOX)).astype(float); bl = np.asarray(Image.fromarray(s.astype('u1')).filter(ImageFilter.GaussianBlur(1.0))).astype(float); s = np.clip(s + (s - bl) * .75, 0, 255); s = np.clip((s - 128) * 1.06 + 130, 0, 255)
q = Image.fromarray(s.astype('u1')).quantize(56, method=Image.MEDIANCUT, dither=0); pal = np.array(q.getpalette()[:56 * 3], float).reshape(-1, 3); B = np.array([[0, 2], [3, 1]]) / 4 - .375; out = np.zeros((W, W, 3), 'u1')
for y in range(W):
    for x in range(W): out[y, x] = pal[((pal - (s[y, x] + B[y % 2, x % 2] * 13)) ** 2 * [2, 4, 3]).sum(1).argmin()]
Image.fromarray(out).save(sys.argv[-1] if sys.argv[-1].endswith('.png') else os.path.join(HERE, '..', 'icon.png'))
