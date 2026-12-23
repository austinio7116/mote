"""Leviathan's brushes: strokes of light, feathers, hair, fur and flames (the same as Hanabi's), and great bodies with a hide. Everything is worked 8 times too large and brought down."""
import math, os, random
import numpy as np
from PIL import Image
S = 8; W, H = 96, 60; PI = math.pi
C = lambda h: np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], float)
def ramp(*c): c = np.array([C(q) for q in c]); return lambda t: np.stack([np.interp(np.asarray(t) * (len(c) - 1), np.arange(len(c)), c[:, k]) for k in range(3)], -1)
def path(P, n=200):                                                          # a smooth line through some points
    P = np.array(P, float); d = np.r_[0, np.cumsum(np.hypot(*np.diff(P, axis=0).T))]; t = np.linspace(0, d[-1], n); m = np.gradient(P, d, axis=0) if len(P) > 2 else np.repeat((P[1:] - P[:1]) / d[-1], 2, 0); i = np.clip(np.searchsorted(d, t, 'right') - 1, 0, len(P) - 2); h = d[i + 1] - d[i]; u = ((t - d[i]) / h)[:, None]; h = h[:, None]
    return (2 * u ** 3 - 3 * u ** 2 + 1) * P[i] + (u ** 3 - 2 * u ** 2 + u) * h * m[i] + (3 * u ** 2 - 2 * u ** 3) * P[i + 1] + (u ** 3 - u ** 2) * h * m[i + 1]
class Ink:
    def __init__(s): s.a = np.zeros((H * S, W * S, 3)); s.m = np.zeros((H * S, W * S)); s.g = np.zeros((H, W, 3)); s.dots = []; s.shift = 0; s.y, s.x = (np.mgrid[0:H * S, 0:W * S] + .5) / S
    def put(s, X, Y, col, k=1.):
        i, j = np.floor((Y + s.shift) * S).astype(int), np.floor(X * S).astype(int); ok = (i >= 0) & (i < H * S) & (j >= 0) & (j < W * S); i, j = i[ok], j[ok]; c = np.broadcast_to(col, X.shape + (3,))[ok]; k = np.broadcast_to(k, X.shape)[ok][:, None]; s.a[i, j] = s.a[i, j] * (1 - k) + c * k; s.m[i, j] = 1
    def stroke(s, P, w, col, edge=None, light=(-.5, -.8), round_=.55, tex=None):
        """a ribbon along P, w(t) wide; col(t) its colour; lit from `light`; edge(t) a thin bright rim"""
        n = int(np.hypot(*np.diff(np.array(P, float), axis=0).T).sum() * S * 1.9) + 8; p = path(P, n); d = np.gradient(p, axis=0); d /= np.hypot(*d.T)[:, None] + 1e-9; t = np.linspace(0, 1, n); ww = np.array([w(q) for q in t]); m = int(max(ww.max(), .1) * S * 2.6) + 3; v = np.linspace(-1, 1, m); nx, ny = -d[:, 1], d[:, 0]
        X = p[:, 0, None] + nx[:, None] * ww[:, None] * v; Y = p[:, 1, None] + ny[:, None] * ww[:, None] * v; c = np.repeat(col(t)[:, None], m, 1); L = np.hypot(*light); li = (nx[:, None] * v * light[0] + ny[:, None] * v * light[1]) / L; c = c * (1 + round_ * li)[..., None] * (1 - .25 * round_ * (v ** 4))[None, :, None]
        if tex is not None: c = c * tex(t[:, None], v[None, :], ww[:, None])[..., None]
        if edge is not None: e = (np.abs(v)[None] > 1 - np.minimum(.55, .5 / np.maximum(ww[:, None], .3))) & (li > -.15); c[e] = np.repeat(edge(t)[:, None], m, 1)[e]
        s.put(X, Y, c.clip(0, 255))
    def blob(s, cx, cy, rx, ry, col, rot=0, lx=-.45, ly=-.55, edge=None, tex=None):
        u, v = s.x - cx, s.y - cy - s.shift; c, q = math.cos(rot), math.sin(rot); u, v = (u * c + v * q) / rx, (-u * q + v * c) / ry; r = u * u + v * v; k = r <= 1; z = np.sqrt(np.maximum(0, 1 - r)); l = (u * lx + v * ly + z * .75).clip(0, 1)
        if tex is not None: l = (l * tex(u, v)).clip(0, 1)
        o = col(l); 
        if edge is not None: e = (r > (1 - .55 / max(rx, ry)) ** 2) & (u * lx + v * ly > .12); o[e] = C(edge)
        s.a[k] = o[k]; s.m[k] = 1
    def poly(s, P, col, smooth=False, grad=None):
        from PIL import ImageDraw
        P = (path(list(P) + [P[0]], 120) if smooth else np.array(P, float)) + [0, s.shift]; im = Image.new('L', (W * S, H * S)); ImageDraw.Draw(im).polygon([tuple(q * S) for q in P], fill=255); k = np.array(im) > 0
        if grad: (x0, y0), (x1, y1) = grad; t = (((s.x - x0) * (x1 - x0) + (s.y - s.shift - y0) * (y1 - y0)) / ((x1 - x0) ** 2 + (y1 - y0) ** 2)).clip(0, 1); s.a[k] = col(t)[k]
        else: s.a[k] = C(col)
        s.m[k] = 1; return k
    def stars(s, n, seed, c='e8f0ff', where=None): s.dots.append((n, seed, c, where))
    def glow(s, x, y, r, c, k): Y, X = np.mgrid[0:H, 0:W] + .5; s.g += (np.exp(-((X - x) ** 2 + (Y - y - s.shift) ** 2) / (r * r)) * k)[..., None] * C(c)
    def eye(s, x, y, c='ffb040', r=1.5, slit=False, k=.9): s.glow(x, y, r * 3.2, c, k); s.blob(x, y, r * 1.5, r, ramp(c, 'fff4c0', 'ffffff')); slit and s.stroke([(x, y - r), (x, y + r)], lambda t: .42, ramp('401010', '401010'), round_=0)
    def done(s, sharp=.55, sparks=(), out=None):
        from scipy.ndimage import gaussian_filter as blur
        b = lambda q: q.reshape(H, S, W, S, -1).mean((1, 3)); m = b(s.m)[..., 0]; a = b(s.a * s.m[..., None]) / np.maximum(m, 1e-3)[..., None]; k = m > .42; mm = blur(k.astype(float), 1.1)[..., None] + 1e-6; soft = np.dstack([blur(a[..., i] * k, 1.1) for i in range(3)]) / mm; a = a + (a - soft) * sharp
        R = random.Random(5)
        for n, seed, c, where in s.dots:
            R = random.Random(seed); dark = [(y, x) for y in range(1, H - 1) for x in range(1, W - 1) if k[y - 1:y + 2, x - 1:x + 2].all() and a[y, x].sum() < 330 and (where is None or where(x, y))]; R.shuffle(dark)
            for y, x in dark[:n]: a[y, x] = a[y, x] * .25 + C(c) * R.choice([.5, .75, 1]) * .8
        a = a + s.g; Y, X = np.mgrid[0:H, 0:W]; BAY = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16
        for x, y, c in sparks:
            if 0 <= x < W and 0 <= y < H and not k[int(y), int(x)]: a[int(y), int(x)] = C(c); k[int(y), int(x)] = True
        return a.clip(0, 255), k
def tap(w, a=.15, b=.5, tip=.0): return lambda t: w * min(1, .35 + t / a) * (1 if t < b else tip + (1 - tip) * max(0, 1 - (t - b) / (1 - b)) ** .75)
def feather(I, x, y, ang, l, w, col, bend=.12, edge=None):
    c, s = math.cos(ang), math.sin(ang); P = [(x, y), (x + c * l * .5 - s * l * bend, y + s * l * .5 + c * l * bend), (x + c * l, y + s * l)]
    I.stroke(P, lambda t: w * (.4 + .6 * min(1, t * 2.2)) * (1 if t < .72 else max(0, 1 - ((t - .72) / .28) ** 2) ** .5), col, edge=edge, round_=.35, tex=lambda t, v, ww: 1 - .32 * (np.abs(v) < .16) - .1 * (np.sin(t * 34 + np.abs(v) * 3) > .5)); return P
def scales(n, k=.42): return lambda t, v, w: 1 - k * (((t * n + .5 * ((np.floor((v + 1) * 2.0)) % 2)) % 1) > .68) + .16 * (((t * n + .5 * ((np.floor((v + 1) * 2.0)) % 2)) % 1) < .22)
cos, sin = math.cos, math.sin
B = lambda *c: c
FIRE, BLUEFIRE = B('701028', 'e83820', 'ffa030', 'fff0a0'), B('102070', '2868e0', '70d0ff', 'f0ffff')
class Brush:
    def zoom(s): return 1, 1, 1
    def raw(s, P, w, col, edge=None, **k): s.I.stroke(P, w, col, edge, **k)
    def fe(s, x, y, a, l, w, col, bend=.12, edge=None): kx, ky, kw = s.zoom(); feather(s.I, x * kx, y * ky, a, l * kx, w * kw, ramp(*col), bend, edge and ramp(*edge))
    def wing(s, q, x, y, rows, edge=None, drop=.62):
        """rows of feathers from the shoulder, longest first: (n, first angle, last angle, length, width, colours, how far the arm carries them)"""
        for n, a0, a1, l, w, col, arm in rows:
            for i in range(n):
                k = i / max(1, n - 1); a = a0 + (a1 - a0) * k + (0 if s.u > 0 else drop * (1 - .3 * k)); r = arm * (1 - k * .85); b = a0 + (0 if s.u > 0 else drop); L = l * (.82 + .26 * sin(k * PI * .8 + .35)); s.fe(x + q * cos(b * .7) * r, y + sin(b * .7) * r, a if q > 0 else PI - a, L, w, col, .1 * q, edge)
    def slit(s, x, y, q, w, c='ffc040', k=.5, h=None, pupil='300818', socket='10061c', tilt=.34):
        """a narrow burning eye in a deep socket; q: which side of the face, so the outer corner lifts"""
        h = h or w * .42; X = lambda a: x + q * a; T = tilt * w; s.po([(X(-w * 1.25), y + h * .9 + T * .3), (X(-w * .1), y - h * 1.4), (X(w * 1.3), y - h * .9 - T), (X(w * .9), y + h * .7), (X(-w * .1), y + h * 1.6)], socket); s.glow(x, y, w * 1.25, c, k * .3)
        s.po([(X(-w * .85), y + h * .55 + T * .2), (X(0), y - h * .7), (X(w * .95), y - h * .55 - T * .7), (X(w * .5), y + h * .6), (X(-w * .1), y + h * .95)], ('ffffff', c, c), False, ((x, y - h), (x, y + h))); s.st([(X(.1), y - h * .7), (X(.1), y + h * .8)], .36, (pupil, pupil), round_=0)
    def hair(s, x, y, r, a0, a1, n, l, w, col, edge=None, sway=.2, sq=1., jit=.25):   # a mane standing out from a head
        for i in np.argsort([abs(math.sin(j * 2.7)) for j in range(n)]):
            a = a0 + (a1 - a0) * i / max(1, n - 1); L = l * (1 - jit + 2 * jit * abs(sin(i * 1.9))); X, Y = x + cos(a) * r, y + sin(a) * r * sq; s.st([(X, Y), (X + cos(a + sway) * L * .5, Y + sin(a + sway) * L * .5), (X + cos(a - sway * .5) * L, Y + sin(a - sway * .5) * L)], lambda t: w * (1 - t) ** .75 + .04, col, edge)
    def fur(s, x, y, rx, ry, n, a, l, w, col, fan=0., rot=0):                      # a coat: short hairs, lit from the upper left
        P = []
        while len(P) < n:
            u, v = s.R.uniform(-1, 1), s.R.uniform(-1, 1)
            if u * u + v * v < 1: P.append((u, v))
        P.sort(key=lambda p: -(p[0] * cos(a - rot) + p[1] * sin(a - rot))); f = ramp(*col); c, d = cos(rot), sin(rot)
        for u, v in P:
            k = min(1, max(0, .5 - .34 * u - .42 * v + s.R.uniform(-.2, .2))); m = f(np.array([max(0, k - .22), k, min(1, k + .3)])); X, Y = x + u * rx * c - v * ry * d, y + u * rx * d + v * ry * c; A = a + fan * (v if abs(cos(a - rot)) > .7 else -u) + s.R.uniform(-.2, .2)
            s.raw([(X, Y), (X + cos(A) * l, Y + sin(A) * l)], lambda t: w * (1 - t) ** .6 + .05, lambda t: np.stack([np.interp(t, [0, .5, 1], m[:, i]) for i in range(3)], -1), None, round_=.3)
    def flames(s, x, y, n, spread, h, w, col=FIRE, lean=0, up=-1, jit=.35):          # tongues of fire side by side
        for i in np.argsort([-abs(j - (n - 1) / 2) for j in range(n)]):
            k = (i - (n - 1) / 2) / max(1, (n - 1) / 2); H = h * (1 - .4 * abs(k)) * (1 - jit * abs(sin(i * 2.3 + s.u))); X = x + k * spread; b = (1 if i % 2 else -1) * w * .9; s.st([(X, y), (X + b + k * 1.2, y + up * H * .4), (X - b * .6 + lean * .6 + k * 2, y + up * H * .75), (X + lean + k * 3 + s.u * .5, y + up * H)], lambda t: w * (.75 + .5 * sin(t * PI)) * (1 - t) ** .7 + .04, col, round_=.12)
    def swirl(s, x, y, r, a0, turns, w, col, edge=None, q=1, sq=1.): s.st([(x + cos(a0 + q * t * turns * 2 * PI) * r * (1 - t * .82), y + sin(a0 + q * t * turns * 2 * PI) * r * (1 - t * .82) * sq) for t in np.linspace(0, 1, 12)], lambda t: w * (1 - t) ** .6 + .1, col, edge, round_=.3)

class Pic(Brush):
    """u is the beat of the wings: 1 up, -1 down"""
    def __init__(s, w, h, u, seed=7): globals().update(W=w, H=h); s.I = Ink(); s.w, s.h, s.u = w, h, u; s.R = random.Random(seed); s.sp = []
    def st(s, P, w, col, edge=None, **k):
        f = w if callable(w) else (lambda t: w[0] + (w[1] - w[0]) * t) if isinstance(w, tuple) else lambda t: w
        s.I.stroke(P, f, ramp(*col), edge and ramp(*edge), **k)
    def bl(s, x, y, rx, ry, col, **k): s.I.blob(x, y, rx, ry, ramp(*col), **k)
    def po(s, P, col, smooth=True, g=None): s.I.poly(P, ramp(*col) if g else col if isinstance(col, str) else col[0], smooth, g)
    def glow(s, x, y, r, c, k=.4): s.I.glow(x, y, r, c, k)
    def spark(s, *c, n=10, box=None):
        x0, y0, x1, y1 = box or (1, 1, s.w - 1, s.h - 1); s.sp += [(s.R.randrange(int(x0), int(x1)), s.R.randrange(int(y0), int(y1)), s.R.choice(c)) for _ in range(n)]
    def done(s): return s.I.done(sharp=.62, sparks=s.sp)

def field(seed, octs):                                                       # soft noise over the whole picture, sizes in pixels
    from paint import noise
    return noise(W * S, H * S, seed, tuple((max(1, int(q * S)), k) for q, k in octs)) - .5
class Form(Pic):
    """big bodies: a shape swells out from its edge, a bump map (scales, grooves, folds; heights in pixels) roughens it, and light falls on the result"""
    def mask(s, P, smooth=True):
        from PIL import ImageDraw
        P = path(list(P) + [P[0]], 400) if smooth else np.array(P, float); im = Image.new('L', (W * S, H * S)); ImageDraw.Draw(im).polygon([tuple(q * S) for q in P], fill=255); return np.array(im) > 0
    def mass(s, m, col, r=20, bump=None, rim=None, rk=.9, light=(-.45, -.72, .53), amb=.1, gain=.86, fall=None, tint=None, edge=.55, soft=.35):
        from scipy.ndimage import distance_transform_edt as edt, gaussian_filter as blur
        if not isinstance(m, np.ndarray): m = s.mask(m)
        q = np.pad(m, 1); q[-1] = q[-2]; q[:, 0] = q[:, 1]; q[:, -1] = q[:, -2]; d = np.minimum(edt(q)[1:-1, 1:-1] / S / r, 1); z = np.sqrt(1 - (1 - d) ** 2) * r
        if bump is not None: z = z + bump * np.minimum(1, d * r / 1.5)
        gy, gx = np.gradient(blur(z * S, S * soft)); n = np.sqrt(gx * gx + gy * gy + 1); l = (-gx * light[0] - gy * light[1] + light[2]) / n; v = amb + gain * l
        if fall: v = v - fall[2] * ((s.I.y - fall[0]) / (fall[1] - fall[0])).clip(0, 1)
        c = ramp(*col)(v.clip(0, 1))
        if tint is not None: t, k = tint; k = k[..., None]; c = c * (1 - k) + ramp(*t)(v.clip(0, 1)) * k
        if rim: q = ((gx * .8 + gy * .1) / n * -1 - .5).clip(0, .5)[..., None] * 2 * rk; c = c * (1 - q) + C(rim) * q
        e = m & (d * r < edge); c[e] *= .55; s.I.a[m] = c[m]; s.I.m[m] = 1; return m
    def on(s, m, col, k): k = (k * m * (s.I.m > 0)); k = np.clip(k, 0, 1)[..., None]; s.I.a = s.I.a * (1 - k) + (C(col) if isinstance(col, str) else col) * k          # colour laid on what is there
    def near(s, P, w):                                                       # 1 on the line, 0 at w away
        from scipy.ndimage import distance_transform_edt as edt
        p = path(P, 400); m = np.ones_like(s.I.m, bool); i, j = (p[:, 1] * S).astype(int), (p[:, 0] * S).astype(int); ok = (i >= 0) & (i < H * S) & (j >= 0) & (j < W * S); m[i[ok], j[ok]] = 0; return (1 - edt(m) / S / w).clip(0, 1)
    def orb(s, x, y, rx, ry, q=1, c=('fff6a0', 'ffb028', 'b04010', '401018'), socket='100818', lid=('1c2450', '5068a8', 'a8c8f0'), slit=.16, tilt=.12, glow='ff9020', gk=.35, hood=.45, brow=1.6):
        """a great eye: deep socket, a lit iris with threads in it, and a heavy lid hanging over the top; q is the side of the face"""
        I = s.I; X, Y = (I.x - x) * q, I.y - y - (I.x - x) * q * -tilt; I.glow(x, y, rx * 2, glow, gk); k = ((X / (rx + 2.2)) ** 2 + (Y / (ry + 2)) ** 2) < 1; f = (((X / (rx + 2.2)) ** 2 + (Y / (ry + 2)) ** 2))[k][:, None]; I.a[k] = C(socket) * (1.15 - .25 * f) + I.a[k] * .25 * f; I.m[k] = 1
        e = np.abs(X / rx) ** 1.7 + np.abs(Y / ry) ** 2.1 < 1; r = np.hypot(X / rx * 1.15, Y / ry); a = np.arctan2(Y, X); o = ramp(*c)((r * .95 + .1 * np.sin(a * 17) * (r > .3) + .22 * (-Y / ry) * (Y < 0)).clip(0, 1)); I.a[e] = o[e]
        p = e & ((X / (rx * slit)) ** 2 + (Y / (ry * .9)) ** 2 < 1); I.a[p] = C('14060c'); h = (I.x - x + rx * .34) ** 2 + (I.y - y + ry * .42) ** 2 < (ry * .2 + .25) ** 2; I.a[h] = C('ffffff')
        top = lambda t: (x + q * (-rx - 2.4 + t * (2 * rx + 4.8)), y - tilt * (-rx - 2.4 + t * (2 * rx + 4.8)) - ry * (1.05 - hood) - 1.1 * math.sin(t * PI)); s.st([top(t) for t in np.linspace(0, 1, 7)], lambda t: brow * (.35 + math.sin(t * PI) ** .6), lid, None, light=(-.2, -1), round_=.6); s.st([(px_, py_ + brow * 1.05) for px_, py_ in (top(t) for t in np.linspace(.06, .94, 7))], .45, (socket, socket), round_=0)
        s.st([(x + q * (-rx - .6), y + tilt * rx + ry * .55), (x, y + ry * 1.12), (x + q * (rx + .6), y - tilt * rx + ry * .55)], lambda t: .75 * math.sin(t * PI) ** .5 + .1, lid[1:], None, light=(0, 1), round_=.5)
    def out(s, sharp=.7): return s.I.done(sharp=sharp, sparks=s.sp)
