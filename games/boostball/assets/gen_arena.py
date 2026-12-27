#!/usr/bin/env python3
"""Boostball: pictures for the arenas. Each is saved with its smaller copies stacked underneath (full size, half, quarter ...), which is how src/arena.inc reads it.

  crowd_blue/orange(_up)(_day).png  a stand full of people, eight rows, tiles sideways; _up: on their feet with scarves
  boards.png, ribbon.png   advert boards beside the pitch, the lit strip between the tiers
  roof.png, boxes.png      under the roof; the glass-fronted boxes at the back of the stand
  netting.png              goal net: how much of each dot is string
  shine.png                reflections on the glass walls
  sky_*.png                all the way round, 512 x 64, the horizon at the bottom
Run, then `mote bake games/boostball`."""
import math, os, random, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
HERE = os.path.dirname(os.path.abspath(__file__)); P = lambda n: os.path.join(HERE, n)
FONT = os.path.join(HERE, "..", "..", "..", "assets", "ui-font", "Audiowide.ttf")
BLUE = (40, 112, 255); ORANGE = (255, 122, 24)

def save256(q, name):
    """at most 255 colours (the game keeps one byte a dot), and never so few that they would be packed two to a byte"""
    im = Image.fromarray((q * 255 + .5).astype(np.uint8)); u = np.unique(np.asarray(im).reshape(-1, 3), axis=0)
    if len(u) > 255:
        import scipy.cluster.vq as vq
        px = np.asarray(im).reshape(-1, 3).astype(float); w = np.array([1, 1.4, .8]); np.random.seed(1); c, _ = vq.kmeans2(px[np.random.choice(len(px), min(len(px), 12000), False)] * w, 250, 12, minit="++", seed=1); i, _ = vq.vq(px * w, c); c = np.round(np.clip(c / w / 255, 0, 1) * np.array([31, 63, 31])) / np.array([31, 63, 31]); a = (c[i].reshape(np.asarray(im).shape) * 255 + .5).astype(np.uint8); a[np.asarray(im).sum(2) == 0] = 0; im = Image.fromarray(a)
    elif len(u) < 18:                                     # a few unused dots in the empty corner
        a = np.asarray(im).copy(); [a.__setitem__((a.shape[0] - 1, a.shape[1] - 1 - k), (8 * k + 8, 0, 8)) for k in range(18)]; im = Image.fromarray(a)
    im.save(P(name + ".png"))
def stack(im, name, mean=False):
    """im: float array h,w,3 (0..1, linear-ish); writes it with its half-size copies below"""
    h, w = im.shape[:2]; out = np.zeros((2 * h, w, 3)); y = 0; a = im
    while a.shape[0] >= 2 and a.shape[1] >= 2:
        out[y:y + a.shape[0], :a.shape[1]] = a; y += a.shape[0]
        if mean: a = (a[0::2, 0::2] + a[1::2, 0::2] + a[0::2, 1::2] + a[1::2, 1::2]) / 4; continue
        a = np.sqrt((a[0::2, 0::2] ** 2 + a[1::2, 0::2] ** 2 + a[0::2, 1::2] ** 2 + a[1::2, 1::2] ** 2) / 4)
    # to 5-6-5 with a little ordered noise so that slow changes of tone do not band
    b = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16 - .47
    b = np.tile(b, (out.shape[0] // 4 + 1, w // 4 + 1))[:out.shape[0], :w, None]
    lv = np.array([31, 63, 31]); q = np.clip(np.round(out * lv + b * .8 * (out > 0)), 0, lv) / lv
    save256(q, name)

def shrink(im, w, h): return np.asarray(im.resize((w, h), Image.LANCZOS), float) / 255

# --------------------------------------------------------------- people
SKIN = [(238, 192, 158), (214, 160, 120), (168, 112, 78), (112, 74, 54), (246, 208, 178)]
OTHER = [(214, 216, 224), (44, 48, 62), (70, 74, 90), (150, 40, 44), (190, 176, 150), (60, 96, 84), (110, 90, 130), (30, 34, 50)]
def crowd(name, team, up, day, seed):
    S = 8; W, H = 128, 64; rnd = random.Random(seed); im = Image.new("RGB", (W * S, H * S), (26, 28, 40) if not day else (96, 104, 124)); d = ImageDraw.Draw(im)
    f = lambda c, k: tuple(int(max(0, min(255, v * k))) for v in c)
    for row in range(8):
        y0 = row * 8 * S; lit = (.62 + .05 * row) if not day else .98                     # nearer the pitch, nearer the lights
        d.rectangle([0, y0, W * S, y0 + 8 * S], fill=f((52, 58, 82), lit)); d.rectangle([0, y0 + 7 * S, W * S, y0 + 8 * S], fill=f((92, 98, 122), lit))
        k = 0; x = -2.0
        while x < W - 2:
            if 57 <= x % 128 <= 64: x += .5; continue                                     # the steps
            r = random.Random(seed * 1000 + row * 97 + k); k += 1; full = r.random() > .07; x += 0
            if full:
                sh = team if r.random() < .56 else r.choice(OTHER); sh = f(sh, r.uniform(.72, 1.05)); sk = r.choice(SKIN); jump = up and r.random() < .8; cx = (x + 3 + r.uniform(-.5, .5)) * S; b = y0 + 8.6 * S - (r.uniform(.6, 2.2) * S if jump else 0); L = lit * r.uniform(.86, 1.1)
                for ox in (0, W * S, -W * S):
                    c = cx + ox
                    if jump:
                        if r.random() < .3:                                               # a scarf held up
                            d.line([(c - 2.9 * S, b - 7.7 * S), (c + 2.9 * S, b - 7.7 * S)], fill=f(team, L * 1.1), width=int(1.4 * S)); d.line([(c - .8 * S, b - 7.7 * S), (c + .8 * S, b - 7.7 * S)], fill=f((235, 235, 240), L), width=int(1.4 * S))
                        for s in (-1, 1): d.line([(c + s * 1.7 * S, b - 4 * S), (c + s * 2.5 * S, b - 7.4 * S)], fill=f(sh, L * .9), width=int(1.1 * S)); d.ellipse([c + s * 2.5 * S - 5, b - 8 * S, c + s * 2.5 * S + 5, b - 6.8 * S], fill=f(sk, L))
                    d.rounded_rectangle([c - 2.3 * S, b - 4.6 * S, c + 2.3 * S, b + S], radius=int(1.4 * S), fill=f(sh, L)); d.rounded_rectangle([c - 2.0 * S, b - 4.6 * S, c + 1.2 * S, b - 3.6 * S], radius=6, fill=f(sh, L * 1.25))
                    d.ellipse([c - 1.35 * S, b - 7.1 * S, c + 1.35 * S, b - 4.2 * S], fill=f(sk, L * 1.05)); d.chord([c - 1.45 * S, b - 7.4 * S, c + 1.45 * S, b - 4.7 * S], 180, 360, fill=f(r.choice([(40, 28, 22), (74, 50, 30), (22, 22, 26), team, (150, 120, 70)]), L))
            x += r.uniform(5.3, 6.1)
        for ox in (0,):                                                                   # the steps, with a lit edge
            d.rectangle([(57.5) * S, y0, 63.5 * S, y0 + 8 * S], fill=f((70, 74, 92), lit)); d.rectangle([57.5 * S, y0 + 2 * S, 63.5 * S, y0 + 3 * S], fill=f((150, 152, 160), lit)); d.rectangle([57.5 * S, y0 + 6 * S, 63.5 * S, y0 + 7 * S], fill=f((150, 152, 160), lit))
    a = shrink(im, W, H)
    if day: a = a * np.array([1.30, 1.24, 1.16])
    if not day: a = a * np.array([.98, .97, 1.06]) * 1.02
    stack(np.clip(a, 0, 1), name)

# ---------------------------------------------------------------- adverts
def text(d, x, y, t, size, fill, S, anchor="mm", skew=0): d.text((x * S, y * S), t, font=ImageFont.truetype(FONT, int(size * S)), fill=fill, anchor=anchor)
def boards():
    """four adverts of 64 x 16 in a 256 x 16 strip"""
    S = 8; W, H = 256, 16; im = Image.new("RGB", (W * S, H * S)); d = ImageDraw.Draw(im)
    A = [("BOOSTBALL", (12, 16, 40), (24, 40, 110), (255, 160, 50)), ("NITRO COLA", (150, 8, 24), (214, 24, 40), (255, 244, 236)), ("MOTE", (10, 96, 110), (20, 150, 160), (240, 255, 250)), ("TURBO TYRES", (232, 160, 10), (255, 206, 50), (26, 20, 24))]
    for i, (t, c0, c1, fg) in enumerate(A):
        x = i * 64
        for y in range(H * S): k = y / (H * S); d.line([(x * S, y), ((x + 64) * S, y)], fill=tuple(int(c1[j] * (1 - k) + c0[j] * k) for j in range(3)))
        for s in range(-1, 9): d.polygon([((x + s * 8) * S, 16 * S), ((x + s * 8 + 3) * S, 16 * S), ((x + s * 8 + 11) * S, 0), ((x + s * 8 + 8) * S, 0)], fill=None)
        text(d, x + 32, 8, t, {"BOOSTBALL": 8.2, "NITRO COLA": 8, "MOTE": 13, "TURBO TYRES": 7.4}[t], fg, S)
        d.rectangle([(x + 63.3) * S, 0, (x + 64) * S, H * S], fill=(8, 10, 18))
    d.rectangle([0, 0, W * S, .9 * S], fill=(236, 240, 250)); d.rectangle([0, 15 * S, W * S, 16 * S], fill=(10, 12, 20)); stack(shrink(im, W, H), "boards")
def ribbon():
    S = 8; W, H = 256, 8; im = Image.new("RGB", (W * S, H * S), (6, 8, 16)); d = ImageDraw.Draw(im)
    for i in range(4):
        x = i * 64; c = [(90, 190, 255), (255, 170, 70)][i & 1]; text(d, x + 26, 4, ["BOOSTBALL", "GO  GO  GO", "BOOSTBALL", "MAKE NOISE"][i], 6.4, c, S)
        for k in range(3): d.polygon([((x + 53 + k * 3) * S, 1.5 * S), ((x + 54.4 + k * 3) * S, 1.5 * S), ((x + 56 + k * 3) * S, 4 * S), ((x + 54.4 + k * 3) * S, 6.5 * S), ((x + 53 + k * 3) * S, 6.5 * S), ((x + 54.6 + k * 3) * S, 4 * S)], fill=c)
    d.rectangle([0, 0, W * S, .7 * S], fill=(120, 130, 160)); d.rectangle([0, 7.4 * S, W * S, 8 * S], fill=(120, 130, 160)); stack(shrink(im, W, H), "ribbon")
def boxes():
    S = 8; W, H = 64, 16; im = Image.new("RGB", (W * S, H * S), (20, 22, 34)); d = ImageDraw.Draw(im); r = random.Random(4)
    for i in range(8):
        x = i * 8; c = r.choice([(255, 206, 130), (255, 190, 110), (180, 210, 255), (70, 80, 110), (255, 220, 160)]); d.rectangle([(x + .7) * S, 4 * S, (x + 7.4) * S, 12 * S], fill=c); d.rectangle([(x + .7) * S, 4 * S, (x + 7.4) * S, 6 * S], fill=tuple(min(255, int(v * 1.12)) for v in c))
        for k in range(2):
            q = x + 2 + k * 3 + r.random(); d.ellipse([q * S, 7 * S, (q + 1.5) * S, 8.6 * S], fill=(40, 30, 34)); d.rectangle([(q - .3) * S, 8.4 * S, (q + 1.8) * S, 12 * S], fill=(40, 34, 44))
    d.rectangle([0, 0, W * S, 1 * S], fill=(56, 62, 86)); d.rectangle([0, 13 * S, W * S, 14 * S], fill=(66, 72, 98)); stack(shrink(im, W, H) * .82, "boxes")
def roof():
    S = 8; W, H = 64, 32; im = Image.new("RGB", (W * S, H * S), (15, 18, 30)); d = ImageDraw.Draw(im); g = (52, 60, 88); g2 = (34, 40, 62)
    for x in range(0, 64, 16): d.line([(x * S, 0), ((x + 8) * S, 16 * S), (x * S, 32 * S)], fill=g2, width=S); d.line([((x + 16) * S, 0), ((x + 8) * S, 16 * S), ((x + 16) * S, 32 * S)], fill=g2, width=S)
    for x in range(0, 65, 16): d.rectangle([(x - .8) * S, 0, (x + .8) * S, 32 * S], fill=g)
    for y in (0, 16, 31): d.rectangle([0, (y - .7) * S, W * S, (y + .9) * S], fill=g)
    d.rectangle([0, 29.5 * S, W * S, 32 * S], fill=(120, 132, 168)); stack(shrink(im, W, H), "roof")
def netting():
    W = H = 64; a = np.zeros((H, W)); yy, xx = np.mgrid[0:H, 0:W] + .5
    for q in (xx, yy): a = np.maximum(a, np.clip(1.0 - np.abs((q + 8) % 16 - 8) * .8, 0, 1))
    stack(np.repeat(a[..., None], 3, 2) * .9, "netting", True)
def shine():
    W = H = 64; yy, xx = np.mgrid[0:H, 0:W] / 64; t = (xx + yy * .6) % 1; a = np.clip(1 - np.abs(t - .3) / .10, 0, 1) * .10 + np.clip(1 - np.abs(t - .52) / .035, 0, 1) * .07; a = a * (1 - yy * .55) + .008
    stack(a[..., None] * np.array([.7, .85, 1.1]), "shine")

# -------------------------------------------------------------------- skies
def save565(a, name): 
    b = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16 - .47; h, w = a.shape[:2]; b = np.tile(b, (h // 4 + 1, w // 4 + 1))[:h, :w, None]; lv = np.array([31, 63, 31]); q = np.clip(np.round(np.clip(a, 0, 1) * lv + b), 0, lv) / lv; save256(q, name)
def noise(w, h, fx, fy, seed, octs=5):
    rs = np.random.RandomState(seed); out = np.zeros((h, w)); amp = 1; tot = 0
    for o in range(octs):
        gx, gy = fx << o, fy << o; g = rs.rand(gy + 2, gx); X = np.arange(w) * gx / w; Y = np.arange(h) * gy / h; i = X.astype(int); j = Y.astype(int); f = X - i; k = Y - j; f = f * f * (3 - 2 * f); k = k * k * (3 - 2 * k); k = k[:, None]
        a = g[j][:, i % gx] * (1 - f) + g[j][:, (i + 1) % gx] * f; b = g[j + 1][:, i % gx] * (1 - f) + g[j + 1][:, (i + 1) % gx] * f; out += amp * (a * (1 - k) + b * k); tot += amp; amp *= .55
    return out / tot
def ramp(stops, h):
    y = np.linspace(1, 0, h); s = np.array([q[0] for q in stops]); return np.stack([np.interp(y, s, [q[1][c] / 255 for q in stops]) for c in range(3)], 1)
def sky_city():
    W, H = 512, 64; g = np.repeat(ramp([(0, (74, 66, 116)), (.25, (40, 42, 92)), (.6, (18, 22, 58)), (1, (7, 9, 30))], H)[:, None], W, 1); y = np.linspace(1, 0, H)[:, None]
    c = np.clip((noise(W, H, 6, 3, 3) - .5) * 3.2, 0, 1); g += (c * (1 - y * .6))[..., None] * np.array([.10, .085, .17]); r = random.Random(8)
    for i in range(170): x, q = r.randrange(W), r.randrange(0, 44); k = r.random() ** 3 * .75 + .12; g[q, x] += k * (1 - c[q, x]) * np.array([.9, .95, 1])
    yy, xx = np.mgrid[0:H, 0:W]; rr = np.hypot(xx - 150, yy - 20); g += np.exp(-(rr / 13) ** 2)[..., None] * np.array([.12, .13, .2]); m = np.clip(5.2 - rr, 0, 1); cr = np.clip(np.hypot(xx - 152.4, yy - 18.6) - 4.2, 0, 1); g = g * (1 - (m * cr)[..., None]) + (m * cr)[..., None] * np.array([1, .97, .86]); save565(g, "sky_city")

def towers(g, seed, lo, hi, wlo, whi, col, win, dens, top=None):
    """a row of buildings standing on the horizon"""
    H, W = g.shape[:2]; r = random.Random(seed); x = 0
    while x < W:
        w = r.randint(wlo, whi); h = r.randint(lo, hi); x1 = min(W, x + w)
        g[H - h:H, x:x1] = np.array(col) / 255 * r.uniform(.85, 1.15)
        if r.random() < .3 and w > 4: g[H - h - r.randint(1, 5):H - h, x + w // 2:x + w // 2 + 1] = np.array(col) / 255
        for yy in range(H - h + 1, H, 2):
            for xx in range(x + 1, x1 - 1, 2):
                if r.random() < dens: g[yy, xx] = np.array(r.choice(win)) / 255 * r.uniform(.5, 1)
        if top and r.random() < .5: g[H - h, x:x1] = np.array(r.choice(top)) / 255
        x = x1 + (r.randint(0, 3) if r.random() < .5 else 0)
def sky_dusk():
    W, H = 512, 64; g = np.repeat(ramp([(0, (255, 176, 96)), (.16, (250, 128, 84)), (.36, (196, 82, 112)), (.62, (98, 58, 124)), (1, (34, 32, 84))], H)[:, None], W, 1); y = np.linspace(1, 0, H)[:, None]; x = np.arange(W) / W
    sun = np.exp(-((x - .5) / .10) ** 2)[None, :] * np.exp(-(y / .30) ** 2); g += sun[..., None] * np.array([.30, .22, .06]); c = np.clip((noise(W, H, 5, 6, 5) - .52) * 5, 0, 1); lit = np.array([1, .50, .38]) * .75 + 0; g = g * (1 - .55 * c[..., None]) + c[..., None] * .55 * (lit * (1 - y[..., None] * .55))
    towers(g, 3, 13, 27, 9, 22, (120, 62, 96), [(255, 190, 120)], .06); towers(g, 5, 8, 20, 10, 26, (62, 40, 78), [(255, 206, 120), (255, 170, 90)], .16)
    im = Image.fromarray((np.clip(g, 0, 1) * 255).astype(np.uint8)); d = ImageDraw.Draw(im)      # dockside cranes
    for cx, f in ((40, 1), (212, -1), (330, 1), (456, -1)): k = (40, 26, 52); d.line([(cx, 63), (cx, 30)], fill=k); d.line([(cx + 6 * f, 63), (cx + 6 * f, 34)], fill=k); d.line([(cx, 44), (cx + 6 * f, 50)], fill=k); d.line([(cx - 10 * f, 34), (cx + 26 * f, 34)], fill=k); d.line([(cx, 27), (cx + 24 * f, 34)], fill=k); d.line([(cx, 27), (cx - 10 * f, 34)], fill=k); d.point((cx, 26), fill=(255, 70, 50))
    save565(np.asarray(im, float) / 255, "sky_dusk")
def sky_day():
    W, H = 512, 64; g = np.repeat(ramp([(0, (196, 226, 246)), (.3, (128, 190, 240)), (1, (44, 112, 214))], H)[:, None], W, 1); y = np.linspace(1, 0, H)[:, None]
    n = noise(W, H, 8, 4, 12, 6); up = noise(W, H, 8, 4, 12, 6); up = np.roll(up, 3, 0); d = np.clip((n - .50 - .10 * np.abs(y - .45)) * 7, 0, 1); lit = np.clip(.78 + (n - up) * 3.2, .55, 1); c = np.stack([lit, lit * .985 + .005, lit * .93 + .07], -1); g = g * (1 - d[..., None]) + c * d[..., None]; save565(g, "sky_day")
def sky_neon():
    W, H = 512, 64; g = np.repeat(ramp([(0, (112, 40, 130)), (.2, (58, 26, 110)), (.55, (20, 14, 62)), (1, (6, 6, 28))], H)[:, None], W, 1); y = np.linspace(1, 0, H)[:, None]; x = np.arange(W)[None, :]
    for k, (c, h, a) in enumerate((((.1, .9, .75), .46, .55), ((.9, .2, .8), .62, .35))): ln = h + .10 * np.sin(x / W * 2 * math.pi * (2 + k) + k) + .05 * np.sin(x / W * 2 * math.pi * 7 + 2 * k); rays = .55 + .9 * (noise(W, 1, 60, 1, 9 + k, 3) - .4); t = y - ln; g += (np.where(t < 0, np.exp(-(t / .05) ** 2), np.exp(-t / .16)) * rays * a)[..., None] * np.array(c) * .5
    r = random.Random(5)
    for i in range(130): g[r.randrange(0, 40), r.randrange(W)] += r.random() ** 2 * .8
    towers(g, 21, 16, 34, 7, 16, (40, 22, 78), [(120, 200, 255), (255, 120, 220)], .12, [(255, 60, 190), (60, 230, 255)]); towers(g, 22, 9, 22, 8, 20, (18, 12, 44), [(90, 240, 255), (255, 90, 200), (255, 230, 150)], .22, [(60, 230, 255), (255, 60, 190), (150, 90, 255)]); save565(g, "sky_neon")
def containers():
    S = 8; W, H = 128, 64; im = Image.new("RGB", (W * S, H * S), (30, 20, 34)); d = ImageDraw.Draw(im); r = random.Random(6); cols = [(178, 58, 44), (38, 98, 142), (206, 134, 40), (52, 116, 92), (146, 148, 152), (110, 52, 84), (42, 62, 116)]
    for row in range(3):
        for i in range(-1, 3):
            x = i * 43 + row * 13; y = row * 21.3; c = r.choice(cols); L = (.62, .78, .92)[2 - row] if False else (.95, .80, .62)[row]; f = lambda k: tuple(int(min(255, v * k * L)) for v in c)
            for ox in (0, 128 * S, -128 * S):
                X = lambda q: q * S + ox; d.rectangle([X(x), y * S, X(x + 42), (y + 20.6) * S], fill=f(1)); [d.rectangle([X(x + 1.5 + k * 2), (y + 1.8) * S, X(x + 2.5 + k * 2), (y + 19) * S], fill=f(.78)) for k in range(20)]; d.rectangle([X(x), y * S, X(x + 42), (y + 1.3) * S], fill=f(1.35)); d.rectangle([X(x), (y + 19.4) * S, X(x + 42), (y + 20.6) * S], fill=f(.5)); d.rectangle([X(x), y * S, X(x + 1), (y + 20.6) * S], fill=f(1.2))
    stack(shrink(im, W, H), "containers")
def fence():
    W = H = 64; yy, xx = np.mgrid[0:H, 0:W] + .5; a = np.zeros((H, W))
    for q in ((xx + yy) % 16, (xx - yy) % 16): a = np.maximum(a, np.clip(1 - np.abs(q - 8) * .9, 0, 1))
    stack(np.repeat(a[..., None], 3, 2) * .75, "fence", True)
def roof_day():
    S = 8; W, H = 64, 32; im = Image.new("RGB", (W * S, H * S), (176, 192, 214)); d = ImageDraw.Draw(im)
    for x in range(0, 65, 16): d.rectangle([(x - 1) * S, 0, (x + 1) * S, 32 * S], fill=(236, 240, 246)); d.line([(x * S, 0), ((x + 16) * S, 16 * S)], fill=(214, 222, 234), width=S); d.line([((x + 16) * S, 16 * S), (x * S, 32 * S)], fill=(214, 222, 234), width=S)
    for y in (0, 16): d.rectangle([0, (y - .7) * S, W * S, (y + .9) * S], fill=(236, 240, 246))
    d.rectangle([0, 29 * S, W * S, 32 * S], fill=(250, 252, 255)); stack(shrink(im, W, H), "roof_day")
def neon():
    """the lit strips of the world arena"""
    S = 8; W, H = 256, 8; im = Image.new("RGB", (W * S, H * S), (10, 6, 34)); d = ImageDraw.Draw(im)
    for i in range(4): x = i * 64; c = [(80, 240, 255), (255, 90, 210)][i & 1]; text(d, x + 27, 4, ["WORLD LEAGUE", "BOOSTBALL", "WORLD LEAGUE", "ONE GOAL"][i], [5.2, 6.4, 5.2, 6.4][i], c, S); [d.polygon([((x + 55 + k * 3) * S, 1.4 * S), ((x + 56.4 + k * 3) * S, 1.4 * S), ((x + 58 + k * 3) * S, 4 * S), ((x + 56.4 + k * 3) * S, 6.6 * S), ((x + 55 + k * 3) * S, 6.6 * S), ((x + 56.6 + k * 3) * S, 4 * S)], fill=c) for k in range(2)]
    d.rectangle([0, 0, W * S, .9 * S], fill=(255, 70, 200)); d.rectangle([0, 7.1 * S, W * S, 8 * S], fill=(70, 230, 255)); stack(shrink(im, W, H), "neon")
def beam():
    W, H = 16, 64; yy, xx = np.mgrid[0:H, 0:W]; a = np.clip(1 - ((xx - 7.5) / 7.2) ** 2, 0, 1) ** 1.5 * (yy / 63.) ** 1.6 * .34; stack(a[..., None] * np.array([.75, .8, 1.15]), "beam")

if __name__ == "__main__":
    crowd("crowd_blue_day", BLUE, 0, 1, 1); crowd("crowd_orange_day", ORANGE, 0, 1, 2); crowd("crowd_blue_up_day", BLUE, 1, 1, 1); crowd("crowd_orange_up_day", ORANGE, 1, 1, 2)
    sky_dusk(); sky_day(); sky_neon(); containers(); fence(); roof_day(); neon(); beam()
    crowd("crowd_blue", BLUE, 0, 0, 1); crowd("crowd_orange", ORANGE, 0, 0, 2); crowd("crowd_blue_up", BLUE, 1, 0, 1); crowd("crowd_orange_up", ORANGE, 1, 0, 2)
    boards(); ribbon(); boxes(); roof(); netting(); shine(); sky_city()
