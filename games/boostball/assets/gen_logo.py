#!/usr/bin/env python3
"""Boostball: the name, drawn from its own letters (no font). Four versions; the game uses the one named on the command line (default A).
gen_logo.py [A|B|C|D] writes logo.png (colours) and logo_a.png (how solid). gen_logo.py all DIR writes all four to look at."""
import math, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageChops
from scipy import ndimage as N
HERE = os.path.dirname(os.path.abspath(__file__)); S = 12
L = dict(B=([(0, 0), (8, 0), (10, 2), (10, 5), (9, 6), (10, 7), (10, 10), (8, 12), (0, 12)], [[(3.4, 2.9), (6.7, 2.9), (6.7, 4.7), (3.4, 4.7)], [(3.4, 7.3), (6.7, 7.3), (6.7, 9.1), (3.4, 9.1)]]),
  O=([(2.4, 0), (7.6, 0), (10, 2.4), (10, 9.6), (7.6, 12), (2.4, 12), (0, 9.6), (0, 2.4)], [[(3.9, 2.9), (6.1, 2.9), (6.7, 3.6), (6.7, 8.4), (6.1, 9.1), (3.9, 9.1), (3.3, 8.4), (3.3, 3.6)]]),
  S=([(2, 0), (10, 0), (9.6, 2.9), (3.4, 2.9), (3.4, 4.6), (8, 4.6), (10, 6.6), (10, 10), (8, 12), (0, 12), (.4, 9.1), (6.6, 9.1), (6.6, 7.4), (2, 7.4), (0, 5.4), (0, 2)], []),
  G=([(2.4, 0), (10, 0), (9.6, 2.9), (3.9, 2.9), (3.3, 3.6), (3.3, 8.4), (3.9, 9.1), (6.7, 9.1), (6.7, 7.6), (4.9, 7.6), (4.9, 5.2), (10, 5.2), (10, 12), (2.4, 12), (0, 9.6), (0, 2.4)], []), E=([(0, 0), (10, 0), (9.6, 2.9), (3.4, 2.9), (3.4, 4.6), (8.6, 4.6), (8.6, 7.4), (3.4, 7.4), (3.4, 9.1), (10, 9.1), (9.6, 12), (0, 12)], []),
  **{"1": ([(1.4, 0), (6.6, 0), (6.6, 9.1), (9.4, 9.1), (9.4, 12), (.8, 12), (.8, 9.1), (3.2, 9.1), (3.2, 2.9), (1.4, 2.9)], []), "2": ([(0, 0), (8, 0), (10, 2), (10, 5.4), (8, 7.4), (3.4, 7.4), (3.4, 9.1), (10, 9.1), (9.6, 12), (0, 12), (0, 6.6), (2, 4.6), (6.6, 4.6), (6.6, 2.9), (0, 2.9)], []), "3": ([(0, 0), (8, 0), (10, 2), (10, 5), (9, 6), (10, 7), (10, 10), (8, 12), (0, 12), (.4, 9.1), (6.6, 9.1), (6.6, 7.4), (2.4, 7.4), (2.4, 4.6), (6.6, 4.6), (6.6, 2.9), (0, 2.9)], []), "!": ([(0, 0), (4.4, 0), (3.6, 7.6), (.8, 7.6)], [])},
  T=([(0, 0), (10, 0), (10, 2.9), (6.7, 2.9), (6.7, 12), (3.3, 12), (3.3, 2.9), (0, 2.9)], []), A=([(2.4, 0), (7.6, 0), (10, 2.4), (10, 12), (6.7, 12), (6.7, 8.9), (3.3, 8.9), (3.3, 12), (0, 12), (0, 2.4)], [[(3.3, 2.9), (6.7, 2.9), (6.7, 6.1), (3.3, 6.1)]]), L=([(0, 0), (3.4, 0), (3.4, 9.1), (10, 9.1), (9.6, 12), (0, 12)], []))
def word(size, t, x, y, h, w=None, gap=.9, slant=.18, skip=()):
    """a mask of the word; x, y, h in final dots. Also where each letter's middle is."""
    k = h / 12; kw = (w or h * .83) / 10; m = Image.new("L", (size[0] * S, size[1] * S), 0); d = ImageDraw.Draw(m); mid = []
    for i, c in enumerate(t):
        o, holes = L[c]; f = lambda p: ((x + i * (10 + gap) * kw + p[0] * kw + (12 - p[1]) * k * slant) * S, (y + p[1] * k) * S); mid.append((x + i * (10 + gap) * kw + 5 * kw + 6 * k * slant, y + 6 * k))
        if i in skip: continue
        d.polygon([f(p) for p in o], fill=255); [d.polygon([f(p) for p in q], fill=0) for q in holes]
    return m, mid
arr = lambda m: np.asarray(m, float) / 255
class Pic:
    def __init__(s, w, h): s.w, s.h = w, h; s.rgb = np.zeros((h * S, w * S, 3)); s.a = np.zeros((h * S, w * S))
    def put(s, mask, col):
        m = mask[..., None]; a = s.a[..., None]; col = np.asarray(col, float); col = col / 255 if col.max() > 1.01 else col; na = a + m * (1 - a); s.rgb = np.where(na > 1e-4, (s.rgb * a * (1 - m) + col * m) / np.maximum(na, 1e-4), 0); s.a = na[..., 0]
    def out(s):
        a = s.a.reshape(s.h, S, s.w, S).mean((1, 3)); c = (s.rgb * s.a[..., None]).reshape(s.h, S, s.w, S, 3).mean((1, 3)) / np.maximum(a, 1e-4)[..., None]; return np.clip(c, 0, 1), a
def grad(shape, stops, y0, y1):
    y = np.clip((np.arange(shape[0]) / S - y0) / (y1 - y0), 0, 1); t = [q[0] for q in stops]; return np.stack([np.interp(y, t, [q[1][c] / 255 for q in stops]) for c in range(3)], -1)[:, None].repeat(shape[1], 1)
def extrude(p, m, dx, dy, col, col2):
    n = 14
    for i in range(n, 0, -1): q = np.roll(np.roll(m, int(dy * S * i / n), 0), int(dx * S * i / n), 1); p.put(q, np.array(col) * (i / n) + np.array(col2) * (1 - i / n))
def bevel(m, width):
    """light from the upper left on an edge that slopes for `width` dots"""
    d = np.minimum(N.distance_transform_edt(m > .5), width * S) / S; d = N.gaussian_filter(d, S * .12); gy, gx = np.gradient(d * S); return np.clip(-(gx * -.5 + gy * -.86), -1, 1) * -1
def ball(p, cx, cy, r, glow=(110, 225, 255)):
    H, W = p.a.shape; yy, xx = np.mgrid[0:H, 0:W]; x = (xx / S - cx) / r; y = -(yy / S - cy) / r; q = x * x + y * y; ins = q < 1; z = np.sqrt(np.clip(1 - q, 0, 1)); a, b = .45, -.55; X = x * math.cos(a) + z * math.sin(a); Z = -x * math.sin(a) + z * math.cos(a); Y = y * math.cos(b) - Z * math.sin(b); Z = y * math.sin(b) + Z * math.cos(b)
    X, Y, Z = abs(X), abs(Y), abs(Z); A, B, C, D, E = .5257311, .8506508, .5773503, .3568221, .9341724; pn = np.maximum(np.maximum(A * Y + B * Z, A * X + B * Y), B * X + A * Z); hx = np.sort(np.stack([C * (X + Y + Z), D * X + E * Z, E * Y + D * Z, E * X + D * Y, E * Z - D * X, E * Y - D * Z, E * X - D * Y]), 0); h1, h2 = hx[-1], hx[-2]; k = pn * .9742 - h1
    light = np.clip(.42 + .75 * (x * -.45 + y * .62 + z * .64), .2, 1.15); c = np.ones(x.shape + (3,)) * np.array([.95, .96, 1]); seam = (h1 - h2 < .03) & (k < 0); c[seam] = (.55, .60, .74); c[k > 0] = (.10, .13, .26); c = c * light[..., None]; rg = abs(k - .045) < .022; c[rg] = np.array(glow) / 255; sp = np.clip((x * -.38 + y * .55 + z * .744) - .93, 0, 1) * 9; c += sp[..., None]; p.put(ins.astype(float), np.clip(c, 0, 1))
def flame(p, x0, x1, y, h, seed=0, col=((255, 90, 20), (255, 190, 60), (255, 250, 220))):
    """a jet from x1 (hot, wide) back to x0"""
    H, W = p.a.shape; yy, xx = np.mgrid[0:H, 0:W]; t = np.clip((xx / S - x0) / (x1 - x0), 0, 1); on = (xx / S > x0) & (xx / S < x1); v = abs(yy / S - y) / h
    for k, c in ((1, col[0]), (.62, col[1]), (.30, col[2])): w = t ** 1.3 * k * (1 + .12 * np.sin(xx / S * 1.7 + seed)); p.put(np.clip((w - v) * h * 1.6, 0, 1) * on * np.clip(t * 3, 0, 1), np.array(c))
def glow(p, m, r, col, k=1.): g = N.gaussian_filter(m, r * S); p.put(np.clip(g / max(g.max(), 1e-6) * k, 0, 1), np.array(col))
FIRE = [(0, (255, 246, 150)), (.42, (255, 186, 40)), (.55, (255, 120, 16)), (1, (232, 48, 30))]; ICE = [(0, (226, 250, 255)), (.45, (110, 206, 255)), (.55, (40, 120, 250)), (1, (24, 56, 200))]; CHROME = [(0, (250, 252, 255)), (.30, (150, 176, 214)), (.48, (240, 246, 255)), (.52, (52, 60, 98)), (.75, (120, 134, 178)), (1, (236, 240, 255))]

def solid(p, m, stops, y0, y1, deep, deep2, dx=1.6, dy=2.6):
    a = arr(m); extrude(p, a, dx, dy, deep, deep2); c = grad(a.shape, stops, y0, y1); b = bevel(a, 1.0); c = np.clip(c + b[..., None] * .34, 0, 1); p.put(a, c)
def A():
    """two decks at speed: BOOST in fire with the ball as its first O, BALL in ice"""
    p = Pic(124, 54); s = (124, 54); m, mid = word(s, "BOOST", 21, 4, 22, 17.6, .8, skip=(1,)); m2, _ = word(s, "BALL", 33, 30, 20, 17.6, .8)
    flame(p, 0, 26, 12, 7.5); flame(p, 6, 36, 38, 5.5, 2, ((40, 90, 255), (90, 200, 255), (235, 252, 255)))
    solid(p, m2, ICE, 30, 50, (14, 20, 84), (24, 40, 140)); solid(p, m, FIRE, 4, 26, (96, 16, 40), (150, 30, 36)); ball(p, mid[1][0] + .2, 15, 12.2, (255, 190, 80)); return p
def B():
    """a club badge"""
    p = Pic(124, 60); H, W = p.a.shape; im = Image.new("L", (W, H), 0); d = ImageDraw.Draw(im); sh = lambda g: [((62 + (x - 62) * g) * S, (30 + (y - 30) * g) * S) for x, y in [(34, 3), (62, 0), (90, 3), (94, 30), (84, 48), (62, 60), (40, 48), (30, 30)]]; d.polygon(sh(1), fill=255); a = arr(im); p.put(a, grad(a.shape, CHROME, 0, 60)); im = Image.new("L", (W, H), 0); ImageDraw.Draw(im).polygon(sh(.93), fill=255); a = arr(im); c = grad(a.shape, [(0, (28, 60, 170)), (1, (10, 16, 60))], 0, 60); c[:, W // 2:] = grad((H, 1), [(0, (240, 110, 24)), (1, (120, 26, 30))], 0, 60); p.put(a, c)
    ball(p, 62, 14.5, 11.5, (255, 220, 120)); bn = Image.new("L", (W, H), 0); ImageDraw.Draw(bn).polygon([(6 * S, 26 * S), (121 * S, 26 * S), (117 * S, 45 * S), (2 * S, 45 * S)], fill=255); b = arr(bn); extrude(p, b, 0, 2.2, (8, 8, 26), (16, 18, 50)); p.put(b, grad(b.shape, [(0, (40, 46, 92)), (1, (16, 18, 48))], 26, 45)); m, _ = word((124, 60), "BOOSTBALL", 7, 29, 13, 10.9, 1.3); solid(p, m, [(0, (255, 255, 255)), (.5, (255, 236, 170)), (1, (255, 170, 50))], 29, 42, (90, 24, 30), (120, 40, 30), .7, 1.2); return p
def C():
    """a neon sign"""
    p = Pic(124, 54); s = (124, 54)
    for t, x, y, col, sk in (("BOOST", 12, 5, (255, 120, 40), ()), ("BALL", 27, 30, (60, 200, 255), ())):
        m, mid = word(s, t, x, y, 19, 17, 1.6, .14, sk); a = arr(m) > .5; d = N.distance_transform_edt(a) / S; tube = np.clip(1 - abs(d - 1.0) / .85, 0, 1) ** .6 * a; g = N.gaussian_filter(tube, 2.6 * S); p.put(np.clip(g / g.max() * .75, 0, 1), np.array(col) * .8); p.put(np.clip(tube * 1.5, 0, 1), np.array(col)); core = np.clip(1 - abs(d - 1.0) / .42, 0, 1) * a; p.put(core * .95, np.array([255, 246, 232] if col[0] > 200 else [232, 250, 255]))
    return p
def D():
    """one line of chrome over a boosting ball"""
    p = Pic(124, 46); s = (124, 46); m, _ = word(s, "BOOSTBALL", 2, 15, 21, 11.2, 1.1, .16); flame(p, 2, 84, 11, 6.5); ball(p, 88, 12, 11.6, (255, 190, 80)); solid(p, m, CHROME, 15, 36, (24, 30, 88), (40, 60, 150), 1.1, 2.4); u = Image.new("L", (124 * S, 46 * S), 0); q = ImageDraw.Draw(u); q.polygon([(4 * S, 42 * S), (60 * S, 42 * S), (59 * S, 44.6 * S), (3.4 * S, 44.6 * S)], fill=255); p.put(arr(u), np.array((60, 150, 255))); u = Image.new("L", (124 * S, 46 * S), 0); ImageDraw.Draw(u).polygon([(63 * S, 42 * S), (119 * S, 42 * S), (118.4 * S, 44.6 * S), (62.4 * S, 44.6 * S)], fill=255); p.put(arr(u), np.array((255, 140, 40))); return p
def words():
    """GOAL in both teams' colours, and the count: 128 x 96 of them on one sheet"""
    p = Pic(128, 96); s = (128, 96); BL = ((14, 20, 84), (24, 40, 140)); FR = ((96, 16, 40), (150, 30, 36))
    for y, st, dp in ((2, ICE, BL), (36, FIRE, FR)):
        m, _ = word(s, "GOAL", 2, y, 26, 23, .8); d = ImageDraw.Draw(m); f = lambda q: ((103 + q[0] * 2.2 + (12 - q[1]) * 2.17 * .18) * S, (y + q[1] * 26 / 12) * S); d.polygon([f(q) for q in L["!"][0]], fill=255); d.polygon([f(q) for q in ((.9, 9.1), (3.7, 9.1), (3.7, 12), (.9, 12))], fill=255); solid(p, m, st, y, y + 26, *dp, 1.6, 3)
    for i, c in enumerate("321"): m, _ = word(s, c, 2 + i * 24, 70, 21, 18); solid(p, m, FIRE, 70, 91, *FR, 1.2, 2.6)
    m, _ = word(s, "GO", 75, 70, 21, 17.5, .8); d = ImageDraw.Draw(m); f = lambda q: ((114.5 + q[0] * 1.7 + (12 - q[1]) * 1.75 * .18) * S, (70 + q[1] * 21 / 12) * S); d.polygon([f(q) for q in L["!"][0]], fill=255); d.polygon([f(q) for q in ((.9, 9.1), (3.7, 9.1), (3.7, 12), (.9, 12))], fill=255); solid(p, m, [(0, (220, 255, 200)), (.45, (120, 240, 110)), (.55, (40, 200, 80)), (1, (10, 140, 80))], 70, 91, (8, 60, 50), (12, 90, 60), 1.2, 2.6); return p
def shadowed(p):      # a soft dark halo so it reads over any arena
    c, a = p.out(); return c, a
if __name__ == "__main__":
    a = sys.argv[1] if len(sys.argv) > 1 else "A"
    def keep(p, n): c, al = p.out(); q = np.round(c * [31, 63, 31]) / [31, 63, 31]; Image.fromarray((q * 255 + .5).astype(np.uint8)).save(os.path.join(HERE, n + ".png")); g = (np.round(al * 15) * 17).astype(np.uint8); Image.fromarray(np.dstack([g] * 3)).save(os.path.join(HERE, n + "_a.png"))
    if a != "all": keep(words(), "words"); keep(globals()[a](), "logo"); sys.exit()
    for k in ("ABCD" if a == "all" else a):
        c, al = shadowed(globals()[k]()); o = sys.argv[2] if a == "all" else HERE; n = "logo_%s" % k if a == "all" else "logo"
        if a == "all": Image.fromarray((np.dstack([c, al]) * 255).astype(np.uint8)).save(os.path.join(o, n + ".png"))
