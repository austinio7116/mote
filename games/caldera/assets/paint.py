"""The brushes for Caldera's rooms: everything is painted 4 times larger, lit, then brought down.
Canvas: strokes, shapes, glows and fog, back to front.   relief(): a height map lit from the upper left, with lava light from below."""
import math, os
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter as blur, distance_transform_edt as edt
PI = math.pi; S = 4; HERE = os.path.dirname(os.path.abspath(__file__))
C = lambda h: np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], float) if isinstance(h, str) else np.asarray(h, float)
def ramp(*c): c = np.array([C(q) for q in c]); return lambda t: np.stack([np.interp(np.clip(t, 0, 1) * (len(c) - 1), np.arange(len(c)), c[:, k]) for k in range(3)], -1)
def path(P, n=200):
    P = np.array(P, float); d = np.r_[0, np.cumsum(np.hypot(*np.diff(P, axis=0).T))]; t = np.linspace(0, d[-1], n); m = np.gradient(P, d, axis=0) if len(P) > 2 else np.repeat((P[1:] - P[:1]) / d[-1], 2, 0); i = np.clip(np.searchsorted(d, t, 'right') - 1, 0, len(P) - 2); h = d[i + 1] - d[i]; u = ((t - d[i]) / h)[:, None]; h = h[:, None]
    return (2 * u ** 3 - 3 * u ** 2 + 1) * P[i] + (u ** 3 - 2 * u ** 2 + u) * h * m[i] + (3 * u ** 2 - 2 * u ** 3) * P[i + 1] + (u ** 3 - u ** 2) * h * m[i + 1]
def noise(w, h, seed, octs=((32, 1), (16, .5), (8, .25))):                    # 0..1, w x h, scales in its own pixels
    rs = np.random.RandomState(seed); y, x = np.mgrid[0:h, 0:w].astype(float); o = 0; t = 0
    for s, k in octs: g = rs.rand(int(h / s) + 3, int(w / s) + 3); u, v = x / s, y / s; i, j = u.astype(int), v.astype(int); f, e = u - i, v - j; f = f * f * (3 - 2 * f); e = e * e * (3 - 2 * e); o = o + k * ((g[j, i] * (1 - f) + g[j, i + 1] * f) * (1 - e) + (g[j + 1, i] * (1 - f) + g[j + 1, i + 1] * f) * e); t += k
    return o / t
def cells(w, h, n, seed, sx=1., sy=1.):                                       # nearest and second nearest of n points: (which, d1, d2)
    from scipy.spatial import cKDTree
    rs = np.random.RandomState(seed); P = rs.rand(n, 2) * [w * sx, h * sy]; y, x = np.mgrid[0:h, 0:w]; d, i = cKDTree(P).query(np.c_[x.ravel() * sx, y.ravel() * sy], k=2); return i[:, 0].reshape(h, w), d[:, 0].reshape(h, w), d[:, 1].reshape(h, w)
class Canvas:
    def __init__(s, w, h): s.w, s.h = w, h; s.a = np.zeros((h * S, w * S, 3)); s.y, s.x = (np.mgrid[0:h * S, 0:w * S] + .5) / S
    def sky(s, *stops): p = [q[0] for q in stops]; c = np.array([C(q[1]) for q in stops]); t = s.y / s.h; s.a[:] = np.stack([np.interp(t, p, c[:, k]) for k in range(3)], -1)
    def mask(s, P, smooth=False): P = path(list(P) + [P[0]], 160) if smooth else P; im = Image.new('L', (s.w * S, s.h * S)); ImageDraw.Draw(im).polygon([(x * S, y * S) for x, y in P], fill=255); return np.array(im) > 0
    def shape(s, P, col, smooth=False, k=1., grad=None):                      # col: a colour, or a ramp along grad ((x0,y0),(x1,y1))
        m = s.mask(P, smooth); c = C(col) if grad is None else col((((s.x - grad[0][0]) * (grad[1][0] - grad[0][0]) + (s.y - grad[0][1]) * (grad[1][1] - grad[0][1])) / ((grad[1][0] - grad[0][0]) ** 2 + (grad[1][1] - grad[0][1]) ** 2)).clip(0, 1))[m]; s.a[m] = s.a[m] * (1 - k) + c * k; return m
    def stroke(s, P, w, col, round_=.6, light=(-.6, -.6), edge=None, tex=None, k=1.):
        w0 = w; w = w if callable(w) else (lambda t: w0); col = col if callable(col) else (lambda t, c=col: np.broadcast_to(C(c), np.shape(t) + (3,))); n = int(np.hypot(*np.diff(np.array(P, float), axis=0).T).sum() * S * 1.8) + 8; p = path(P, n); d = np.gradient(p, axis=0); d /= np.hypot(*d.T)[:, None] + 1e-9; t = np.linspace(0, 1, n); ww = np.array([max(0., w(q)) for q in t]); m = int(max(ww.max(), .1) * S * 2.6) + 3; v = np.linspace(-1, 1, m); nx, ny = -d[:, 1], d[:, 0]
        X = p[:, 0, None] + nx[:, None] * ww[:, None] * v; Y = p[:, 1, None] + ny[:, None] * ww[:, None] * v; c = np.repeat(col(t)[:, None], m, 1); li = (nx[:, None] * v * light[0] + ny[:, None] * v * light[1]); c = c * (1 + round_ * li)[..., None] * (1 - .3 * round_ * v ** 4)[None, :, None]
        if tex is not None: c = c * tex(t[:, None], v[None, :], ww[:, None])[..., None]
        if edge is not None: e = (li > .3) & ((1 - np.abs(v)[None]) * ww[:, None] < .9) & (ww[:, None] > .5); c[e] = c[e] * .25 + C(edge) * .75
        i, j = np.floor(Y * S).astype(int), np.floor(X * S).astype(int); ok = (i >= 0) & (i < s.h * S) & (j >= 0) & (j < s.w * S); s.a[i[ok], j[ok]] = s.a[i[ok], j[ok]] * (1 - k) + c[ok].clip(0, 255) * k
    def ball(s, x, y, rx, ry, col, lx=-.45, ly=-.55, k=1., rot=0.):
        x0, x1, y0, y1 = [int(q) for q in (max(0, (x - rx - ry) * S), min(s.w * S, (x + rx + ry) * S + 2), max(0, (y - ry - rx) * S), min(s.h * S, (y + ry + rx) * S + 2))]; u, v = s.x[y0:y1, x0:x1] - x, s.y[y0:y1, x0:x1] - y; c, q = math.cos(rot), math.sin(rot); u, v = (u * c + v * q) / rx, (-u * q + v * c) / ry; r = u * u + v * v; m = r <= 1; l = (u * lx + v * ly + np.sqrt(np.maximum(0, 1 - r)) * .75).clip(0, 1); a = s.a[y0:y1, x0:x1]; a[m] = a[m] * (1 - k) + col(l)[m] * k
    def glow(s, x, y, r, c, k, ry=None): d = ((s.x - x) / r) ** 2 + ((s.y - y) / (ry or r)) ** 2; s.a += (np.exp(-d) * k)[..., None] * C(c)
    def fog(s, c, k): k = np.asarray(k)[..., None]; s.a = s.a * (1 - k) + C(c) * k                                    # k: how thick, a number or a map
    def up(s, a): return np.array(Image.fromarray(a.astype(np.float32)).resize((s.w * S, s.h * S), Image.BICUBIC), float)
    def done(s, sharp=.5): return down(s.a, sharp)
def down(a, sharp=.5):
    h, w = a.shape[0] // S, a.shape[1] // S; b = a.clip(0, 255).reshape(h, S, w, S, -1).mean((1, 3)); return (b + (b - np.dstack([blur(b[..., i], 1.1) for i in range(b.shape[2])])) * sharp).clip(0, 255)
def relief(h, albedo, amb=.34, sun=(-.55, -.65, .5), k=1., under=None):       # h: heights in big pixels; under: (colour, map) of light from below
    gy, gx = np.gradient(h * k); n = np.sqrt(gx * gx + gy * gy + 1); L = np.array(sun) / np.linalg.norm(sun); l = ((-gx * L[0] - gy * L[1] + L[2]) / n).clip(0, 1); o = albedo * (amb + (1.25 - amb) * l)[..., None]
    if under is not None: u = ((gy * .9 + .15) / n).clip(0, 1); o = o + C(under[0]) * (u * under[1])[..., None]
    return o
BAY = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16
# colours that move: the game finds these exact entries in a picture's palette and turns them. LAVA flows, WINK twinkles
LAVA = [(248, 0, 8 * i) for i in range(12)]; WINK = [(0, 252, 8 * i) for i in range(10)]
def indexed(a, name, n=220, key=None, marks=()):
    """a to a picture of few colours; key: a mask left clear; marks: (mask, exact colours, which one of them) painted over"""
    h, w = a.shape[:2]; q = np.array([8, 4, 8]); d = (np.tile(BAY, (h // 4 + 1, w // 4 + 1))[:h, :w, None] - .5) * .9; f = (np.floor((a.clip(0, 255) + d * q + q / 2) / q) * q).clip(0, 248).astype(np.uint8)
    im = Image.fromarray(f).quantize(n, Image.MEDIANCUT, dither=Image.NONE); im = Image.fromarray(f).quantize(palette=im, dither=Image.NONE); o = np.array(im.convert('RGB')); o = (o // q * q).astype(np.uint8)
    for m, cols, which in marks: o[m] = np.array(cols, np.uint8)[which[m] % len(cols)]
    if key is None: Image.fromarray(o).save(os.path.join(HERE, name + '.png'))
    else: Image.fromarray(np.dstack([np.where(key[..., None], 0, o), np.where(key, 0, 255).astype(np.uint8)]).astype(np.uint8)).save(os.path.join(HERE, name + '.png'))
# ---- small things that grow on the rock or are bolted to it
def shroom(c, x, y, s, k=1., col=('0c4a50', '28b8a0', 'b0fff0')):
    c.glow(x, y - s, s * 5, col[1], .32 * k); c.stroke([(x, y + s * 1.6), (x + s * .2, y - s * .4)], s * .28, ramp('3a7a78', '9ae8d8')); m = c.mask([(x + s * 1.7 * math.cos(a), y - s * .3 + (s * 1.25 if math.sin(a) < 0 else s * .35) * math.sin(a)) for a in np.linspace(0, 2 * PI, 40)]); t = ((c.y - (y - s * 1.5)) / (s * 1.6)).clip(0, 1); l = (1 - t) * .8 + .25 * (c.x < x); c.a[m] = ramp(*col)(l)[m]
    for i in range(3): c.ball(x + (i - 1) * s * .8, y - s * (.75 - .2 * abs(i - 1)), s * .22, s * .18, ramp(col[2], 'ffffff'))
def gear(c, x, y, r, n, col, hole=.3, rot=0., spokes=5, k=1., rim=None):
    d = np.hypot(c.x - x, c.y - y); a = np.arctan2(c.y - y, c.x - x) + rot; t = np.cos(a * n); R = r * (1 + .1 * np.clip(t * 2.2, -1, 1)); m = d < R; cut = (d > r * (hole + .18)) & (d < r * .72) & (np.abs(((a / (2 * PI) * spokes) % 1) - .5) < .36); m &= ~cut & (d > r * hole * .45)
    z = np.minimum(np.minimum(R - d, np.abs(d - r * .74) + .4), 1.6); gy, gx = np.gradient(z * S); l = (.5 - .22 * gx - .3 * gy + .14 * (np.sin(d * 2.2) > .7)).clip(0, 1); q = ramp(*col)(l)
    c.a[m] = c.a[m] * (1 - k) + q[m] * k
    if rim: e = m & (R - d < .6) & ((c.x - x) * .6 + (c.y - y) * .8 < -r * .2); c.a[e] = C(rim)
def crystal(c, x, y, h, w, col, lean=0., k=1., edge=None):
    top, L, Rr = (x + lean, y - h), (x - w, y - h * .72 + 0), (x + w, y - h * .78); q = ramp(*col)
    for P, l0, l1 in (([(x - w, y), L, top, (x - w * .15 + lean * .4, y - h * .66), (x - w * .15, y)], .95, .45), ([(x - w * .15, y), (x - w * .15 + lean * .4, y - h * .66), top, Rr, (x + w, y)], .5, .08)): c.shape(P, lambda t, a=l0, b=l1: q(a + (b - a) * t), grad=(top, (x, y)), k=k)
    if edge: c.stroke([(x - w, y), L, top], .35, edge, 0, k=.8); c.stroke([(x - w * .15, y), (x - w * .15 + lean * .4, y - h * .66), top], .28, edge, 0, k=.6)
