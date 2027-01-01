#!/usr/bin/env python3
"""MotoKart 2: draws the pixel art under assets/ (trees, small plants and stones, corner boards, item pictures, puffs and flames). Then `mote bake`."""
import os, math, random
from PIL import Image, ImageDraw
A = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets"))
def ramp(*c): return [tuple(x) + (255,) for x in c]
LEAF = ramp((22, 66, 52), (30, 92, 54), (44, 124, 58), (76, 160, 62), (128, 196, 76))
LEAF2 = ramp((36, 72, 44), (56, 104, 46), (86, 138, 50), (130, 172, 60), (184, 208, 88))
PINE = ramp((16, 52, 54), (22, 76, 58), (32, 104, 62), (54, 134, 68), (92, 166, 80))
PINE2 = ramp((22, 58, 48), (34, 84, 52), (50, 114, 56), (80, 146, 64), (122, 176, 82))
SPIN = ramp((22, 58, 76), (30, 82, 88), (44, 108, 98), (70, 136, 112), (108, 166, 132))
SNOW = ramp((128, 158, 212), (170, 194, 234), (208, 224, 248), (238, 245, 255), (255, 255, 255))
CACT = ramp((26, 76, 62), (36, 104, 66), (58, 136, 72), (98, 168, 84), (156, 200, 108))
PALM = ramp((28, 78, 54), (40, 108, 58), (64, 142, 62), (112, 176, 70), (172, 208, 92))
BARK = ramp((62, 40, 38), (92, 60, 44), (126, 86, 56), (160, 116, 74), (192, 150, 98))
SAND = ramp((112, 66, 56), (150, 92, 66), (190, 124, 82), (222, 160, 104), (246, 200, 142))
ROCK = ramp((70, 76, 96), (98, 106, 126), (132, 140, 158), (170, 178, 192), (208, 214, 224))
class C:
    def __init__(s, w, h, seed=1): s.w, s.h = w, h; s.i = Image.new("RGBA", (w, h), (0, 0, 0, 0)); s.p = s.i.load(); s.r = random.Random(seed)
    def put(s, x, y, c):
        if 0 <= x < s.w and 0 <= y < s.h: s.p[x, y] = c
    def blob(s, cx, cy, rx, ry, pal, rough=.12, lo=0, hi=4, specks=True):      # a round clump of leaves lit from the upper left
        ph = [s.r.uniform(-1, 1) for _ in range(12)]
        for y in range(int(cy - ry - 2), int(cy + ry + 3)):
            for x in range(int(cx - rx - 2), int(cx + rx + 3)):
                u, v = (x + .5 - cx) / rx, (y + .5 - cy) / ry; a = math.atan2(v, u); e = 1 + rough * ph[int((a / math.tau % 1) * 12) % 12]; d = math.hypot(u, v) / e
                if d > 1: continue
                n = math.sqrt(max(0, 1 - min(1, d * d))); t = -.50 * u - .74 * v + .45 * n; k = lo + (hi - lo) * max(0, min(1, (t + .62) / 1.45)); s.put(x, y, pal[int(k + .5)])
        if specks:
            for _ in range(int(rx * ry * .16)):
                a, d = s.r.uniform(0, math.tau), s.r.uniform(0, .85); x, y = int(cx + rx * d * math.cos(a)), int(cy + ry * d * math.sin(a))
                if 0 <= x < s.w - 1 and 0 <= y < s.h and s.p[x, y] in pal: k = pal.index(s.p[x, y]); q = max(lo, min(hi, k + (1 if y < cy else -1))); s.put(x, y, pal[q]); s.put(x + 1, y, pal[q])
    def trunk(s, x0, y0, x1, y1, w0, w1, pal=BARK):                            # from the foot (0) up to the top (1)
        for y in range(min(y0, y1), max(y0, y1) + 1):
            t = (y0 - y) / max(1, y0 - y1); c = x0 + (x1 - x0) * t; w = w0 + (w1 - w0) * t
            for x in range(int(round(c - w / 2)), int(round(c + w / 2))): f = (x + .5 - (c - w / 2)) / max(1, w); s.put(x, y, pal[3 if f < .3 else 2 if f < .62 else 1 if f < .85 else 0])
def pine(seed, pal, snow=None, tiers=5, slim=1.0):
    c = C(36, 56, seed); c.trunk(18, 55, 18, 46, 5, 4); top = 2; H = 48
    for k in range(tiers - 1, -1, -1):
        y0 = top + H * k / tiers * .86 - (2 if k else 0); y1 = top + H * (k + 1) / tiers * (.97 if k == tiers - 1 else 1.0); hw = (4.6 + 11.6 * (k + 1) / tiers) * slim
        for y in range(int(y0), int(y1) + 3):
            t = (y - y0) / (y1 - y0); w = hw * max(0, min(1, t)) ** .88
            for x in range(int(18 - w - 1), int(18 + w + 2)):
                u = (x + .5 - 18) / max(w, .6)
                if abs(u) > 1: continue
                fringe = [0, 2, 1, 3, 0, 2][(x + seed + k * 2) % 6]
                if y > y1 - 1 + fringe * .8 - abs(u) * 2.2: continue
                q = 2.6 - 1.7 * u - 1.5 * (1 - t if t > .3 else 1.7 - t * 3.3) + (.9 if (x * 3 + y * 2 + seed) % 7 == 0 else 0); q = int(max(0, min(4, q)))
                if snow and t > .12 and (.92 - .55 * t - .16 * u + (.12 if (x + seed) % 3 == 0 else 0)) > .60: c.put(x, y, snow[int(max(0, min(4, 3.4 - 2.0 * u)))])
                else: c.put(x, y, pal[q])
    return c.i
def oak(seed, pal, snow=False):
    c = C(36, 56, seed); c.trunk(18, 55, 18, 30, 6, 4); c.trunk(18, 40, 11, 30, 3, 2); c.trunk(18, 38, 25, 29, 3, 2)
    B = [(18, 24, 14, 13, 0, 2), (9, 27, 8, 7.5, 0, 3), (27, 27, 8, 7.5, 0, 2), (25, 17, 9, 8.5, 0, 3), (12, 15, 9.5, 9, 1, 4), (19, 10, 9, 8, 1, 4), (17, 24, 8, 6.5, 1, 4), (7, 24, 5, 4.5, 1, 4), (27, 23, 5.5, 4.5, 1, 3)]
    if seed & 1: B = [(36 - x, y + (i % 3) - 1, a, b, l, h) for i, (x, y, a, b, l, h) in enumerate(B)]
    for x, y, a, b, l, h in B: c.blob(x, y, a, b, pal, .13, l, h)
    if snow:
        for x, y, a, b in ((12, 9, 7, 3.6), (20, 5, 7.5, 3.4), (28, 15, 5.5, 2.6), (6, 21, 4.5, 2.2), (17, 20, 5, 2)): c.blob(x if not seed & 1 else 36 - x, y, a, b, SNOW, .16, 1, 4, False)
    return c.i
def saguaro(seed):
    c = C(36, 56, seed)
    def limb(x, y0, y1, w):                                                    # a ribbed column with a round top
        for y in range(y1, y0 + 1):
            d = y - y1; hw = w / 2 if d >= w / 2 else math.sqrt(max(0, (w / 2) ** 2 - (w / 2 - d - .5) ** 2))
            for xx in range(int(math.floor(x - hw + .5)), int(math.floor(x + hw + .5))): f = (xx + .5 - x) / (w / 2); q = 3 - int((f + 1) * 1.55); q += 1 if (xx - int(x)) % 3 == 0 and f < .4 else 0; q = max(0, min(4, q)); c.put(xx, y, CACT[q])
            if (y * 5 + int(x)) % 11 == 0: c.put(int(x - w * .2), y, (246, 238, 190, 255))
    a = [(8, 34, 16, 7), (28, 28, 11, 7)] if seed & 1 else [(28, 36, 20, 7), (7, 30, 15, 6)]
    for x, y0, y1, w in a:
        for xx in range(min(x, 18), max(x, 18)): 
            for q in range(5): c.put(xx, y0 - 2 + q, CACT[3 if q == 0 else 2 if q < 3 else 1 if q == 3 else 0])
        limb(x, y0 + 1, y1, w)
    limb(18, 55, 3, 10)
    if seed & 1: [c.put(x, y, k) for x, y, k in ((16, 2, (240, 120, 150, 255)), (18, 1, (255, 170, 180, 255)), (20, 2, (232, 92, 130, 255)), (27, 10, (240, 120, 150, 255)), (29, 10, (255, 170, 180, 255)))]
    return c.i
def palm(seed):
    c = C(36, 56, seed); lean = 4 if seed & 1 else -4; tx, ty = 18 + lean, 16
    for y in range(ty, 56):
        t = (55 - y) / (55 - ty); x = 18 + lean * t * t; w = 5 - 1.8 * t
        for xx in range(int(round(x - w / 2)), int(round(x + w / 2))): f = (xx - (x - w / 2)) / w; c.put(xx, y, BARK[(4 if f < .3 else 3 if f < .6 else 1) - (1 if y % 4 == 0 else 0)])
    F = [(-16, 6), (-15, -4), (-9, -11), (0, -14), (10, -11), (15, -3), (15, 7), (-8, 12), (9, 13)]
    for n in (0, 6, 7, 8, 1, 5, 2, 4, 3):                                       # fronds: an arched rib with leaflets hanging from it
        dx, dy = F[n]
        for i in range(26):
            t = i / 25; x = tx + dx * t; y = ty + dy * t * (1.5 - .5 * t) + 9 * t * t; ln = int(5.2 * math.sin(math.pi * min(1, .15 + t * .85))) + 1; base = 3 if dx < 2 else 2
            for q in range(ln): c.put(int(x), int(y) + q, PALM[max(0, min(4, base + (1 if q == 0 else 0) - (q + 1) // 2 - (1 if n in (6, 7, 8, 0) else 0)))])
    for x, y in ((-2, 1), (1, 2), (3, 0)): c.blob(tx + x, ty + y + 1, 2, 2, SAND, 0, 0, 3, False)
    return c.i
def deco():                                                                     # nine small things, 20 x 14: three for each country
    S = Image.new("RGBA", (180, 14), (0, 0, 0, 0)); L = []
    c = C(20, 14, 3); [c.blob(x, y, a, b, LEAF, .15, l, h) for x, y, a, b, l, h in ((10, 9, 9, 5, 0, 2), (6, 9, 5.5, 4.4, 1, 4), (13, 7, 6, 5.4, 1, 4))]; [c.put(x, y, (250, 236, 246, 255)) for x, y in ((5, 7), (12, 4), (15, 7), (9, 9))]; L.append(c.i)
    c = C(20, 14, 4)
    for x, h, k in ((3, 7, 0), (6, 9, 1), (9, 6, 2), (12, 10, 0), (15, 8, 1), (17, 6, 2)):
        for y in range(h): c.put(x, 13 - y, LEAF2[2 if y > 2 else 1])
        q = [(250, 92, 84, 255), (252, 220, 90, 255), (250, 250, 250, 255)][k]; [c.put(x + a, 13 - h + b, q) for a, b in ((0, 0), (-1, 0), (1, 0), (0, -1))]; c.put(x, 13 - h, (255, 250, 180, 255) if k != 1 else (214, 120, 40, 255)); c.put(x - 1, 12, LEAF2[3]); c.put(x + 1, 12, LEAF2[3])
    L.append(c.i)
    def stone(pal, seed, top=None):
        c = C(20, 14, seed); c.blob(12, 10, 7, 5, pal, .1, 0, 3, False); c.blob(7, 9.5, 6, 5.4, pal, .1, 1, 4, False)
        if top: c.blob(7, 5.6, 5, 2, SNOW, .1, 2, 4, False); c.blob(13, 6.6, 4.6, 1.7, SNOW, .1, 1, 4, False)
        for x in range(20):
            for y in range(13, 14): c.put(x, y, (0, 0, 0, 0))
        return c.i
    L.append(stone(ROCK, 5)); c = C(20, 14, 6)
    c.blob(10, 9, 7.5, 5, SAND, .14, 0, 3); c.blob(8, 7.6, 5, 3.6, SAND, .14, 1, 4)
    for x, y in ((4, 5), (7, 3), (12, 3), (16, 6), (17, 9), (3, 9)): c.put(x, y, SAND[2])
    L.append(c.i); L.append(stone(SAND, 7)); c = C(20, 14, 8)
    for k in range(7):                                                          # an agave
        a = -75 + k * 25; [c.put(int(10 + math.sin(math.radians(a)) * i + d), int(13 - math.cos(math.radians(a)) * i), CACT[(4 if d == 0 else 2) if i < 9 else 4]) for i in range(11) for d in ((0, 1) if i < 7 else (0,))]
    L.append(c.i); L.append(stone(ROCK, 9, True)); c = C(20, 14, 10); c.blob(10, 13, 9.5, 6.5, SNOW, .06, 1, 4, False); c.blob(5, 13.5, 5, 4, SNOW, .06, 1, 4, False); L.append(c.i)
    c = C(20, 14, 11); [c.blob(x, y, a, b, SPIN, .15, l, h) for x, y, a, b, l, h in ((10, 10, 8, 4.4, 0, 2), (7, 9, 5, 4, 1, 4), (13, 9, 5, 4, 1, 3))]; c.blob(7, 6, 4.6, 1.8, SNOW, .1, 2, 4, False); c.blob(14, 6.4, 3.6, 1.5, SNOW, .1, 2, 4, False); L.append(c.i)
    for n, i in enumerate(L): S.paste(i, (n * 20, 0))
    S.save(os.path.join(A, "..", "design", "sheets", "deco.png"))
def boards():                                                                   # corner boards: arrows to the right, to the left; 40 x 24
    S = Image.new("RGBA", (80, 24), (0, 0, 0, 0))
    for n in (0, 1):
        c = C(40, 24)
        for x in (6, 33):
            for y in range(15, 24): [c.put(x + q, y, k) for q, k in enumerate(((150, 156, 172, 255), (96, 102, 122, 255), (70, 76, 96, 255)))]
        for y in range(1, 16):
            for x in range(1, 39):
                e = (y in (1, 15)) or (x in (1, 38)); 
                if (x in (1, 38)) and (y in (1, 15)): continue
                u = x if n == 0 else 39 - x; d = abs(y - 8); k = (u + d - 5) % 11; arrow = k < 6 and 2 < y < 14 and 4 < u + d < 36
                c.put(x, y, ((255, 236, 130, 255) if y == 1 else (198, 140, 30, 255)) if e else (206, 40, 44, 255) if arrow and y < 9 else (166, 28, 40, 255) if arrow else (252, 250, 244, 255) if y < 9 else (224, 226, 236, 255))
        S.paste(c.i, (n * 40, 0))
    S.save(os.path.join(A, "..", "design", "sheets", "sign.png"))
RED = ramp((122, 20, 44), (176, 28, 44), (222, 44, 48), (246, 88, 70), (255, 150, 120))
GOLD = ramp((150, 78, 24), (206, 122, 28), (246, 172, 40), (255, 210, 74), (255, 240, 150))
CREAM = ramp((176, 138, 112), (212, 178, 144), (240, 216, 182), (252, 238, 212), (255, 250, 236))
GREEN = ramp((18, 84, 52), (28, 124, 60), (52, 172, 74), (104, 212, 100), (176, 242, 146))
STEEL = ramp((40, 44, 62), (62, 70, 94), (92, 104, 132), (134, 150, 178), (196, 210, 228))
def items():                                                                    # what you hold: ten pictures, 24 x 24
    L = []; Q = lambda s: C(24, 24, s)
    def mush(c, cx, cy, r, pal, n=3):
        w = r * .56; h = int(r * .95)
        for y in range(h):
            for x in range(int(cx - w), int(cx + w + 1)): f = (x + .5 - cx) / w; c.put(x, int(cy) + y, CREAM[max(0, min(4, int(3.2 - f * 1.5 - (1.4 if y < 2 else 0))))])
        t = C(24, 24, 1); t.blob(cx, cy + r * .10, r, r, pal, 0, 0, 4, False)
        for y in range(24):
            for x in range(24):
                if y < cy + r * .22 and t.p[x, y][3]: c.put(x, y, t.p[x, y])
        for a, b, q in ((-.45, -.18, .25), (.18, -.55, .24), (.66, -.02, .17))[:n]:
            for y in range(24):
                for x in range(24):
                    if math.hypot((x + .5 - cx - a * r) / q, (y + .5 - cy - b * r) / q) <= r and y < cy + r * .22 and t.p[x, y][3]: c.put(x, y, (255, 255, 255, 255) if x < cx + a * r + q * r * .5 else (238, 214, 210, 255))
    def banana(c, cx, cy, r, w):
        for y in range(24):
            for x in range(24):
                u, v = x + .5 - cx, y + .5 - cy; d = math.hypot(u, v); a = math.degrees(math.atan2(v, u))
                if not 12 < a < 172: continue
                k = 1 - abs((a - 92) / 80) ** 2.4; half = w * k + .55; e = (d - r) / half
                if abs(e) <= 1: c.put(x, y, BARK[1] if a < 21 or a > 163 else GOLD[max(1, min(4, int(3.4 - e * 1.7)))])
    def shell(c, cx, cy, r, pal):
        t = C(24, 24, 1); t.blob(cx, cy, r, r * .92, pal, 0, 0, 4, False)
        for y in range(24):
            for x in range(24):
                if y < cy + r * .18 and t.p[x, y][3]: c.put(x, y, t.p[x, y])
        for i in range(3):
            for q in range(5): x = int(cx + (i - 1) * r * .62); y = int(cy - r * (.50 if i == 1 else .28)) + q - 2; w = [1, 2, 2, 2, 1][q]; [c.put(x + d, y, pal[1 if d < w - 1 else 0]) for d in range(-w, w)]
        for x in range(int(cx - r - 1), int(cx + r + 2)):
            for q in range(4): c.put(x, int(cy + r * .18) + q, CREAM[[4, 3, 2, 0][q]] if not ((x in (int(cx - r - 1), int(cx + r + 1))) and q in (0, 3)) else (0, 0, 0, 0))
        for x in range(int(cx - r * .7), int(cx + r * .7) + 1): c.put(x, int(cy + r * .18) + 4, CREAM[1])
    c = Q(1); mush(c, 12, 12, 10, RED); L.append(c.i)
    c = Q(2); mush(c, 12, 6.5, 5.6, RED, 2); mush(c, 6, 16, 5.6, RED, 2); mush(c, 18, 16, 5.6, RED, 2); L.append(c.i)
    c = Q(3); banana(c, 12.5, 6, 10.5, 3.4); L.append(c.i)
    c = Q(4); banana(c, 12, -2.5, 10, 2.3); banana(c, 12, 4, 10, 2.3); banana(c, 12, 10.5, 10, 2.3); L.append(c.i)
    c = Q(5); shell(c, 12, 14, 10, GREEN); L.append(c.i); c = Q(6); shell(c, 12, 14, 10, RED); L.append(c.i)
    c = Q(7)
    for y in range(24):
        for x in range(24):
            u, v = x + .5 - 12, y + .5 - 12.8; a = math.atan2(u, -v); s5 = math.tau / 5; b = abs((a + s5 / 2) % s5 - s5 / 2); d = math.hypot(u, v); R, r = 11.6, 5.9; px, py = d * math.cos(b), d * math.sin(b); ax, ay = R, 0; bx, by = r * math.cos(s5 / 2), r * math.sin(s5 / 2)
            if (bx - ax) * (py - ay) - (by - ay) * (px - ax) >= 0: c.put(x, y, GOLD[max(1, min(4, int(3.2 - u * .10 - v * .13)))])
    for y in (10, 11, 12, 13): c.put(10, y, (70, 44, 40, 255)); c.put(14, y, (70, 44, 40, 255))
    L.append(c.i)
    c = Q(8)
    for y in range(24):
        for x in range(24):
            u, v = (x - y) * .7071, (x + y - 23) * .7071                       # the rocket flies up to the right: u along it, v across
            w = 5.2 if -6 < u < 4 else 5.2 * math.sqrt(max(0, 1 - ((u - 4) / 7.6) ** 2)) if 4 <= u < 11.6 else 0
            if abs(v) <= w and w > 0: c.put(x, y, (STEEL if u > -3.6 else CREAM)[max(0, min(4, int(3.0 - v * .40)))])
            elif -10 < u < -3 and 4.5 < abs(v) < 4.5 + (-3 - u) * .8 and abs(v) < 8.4: c.put(x, y, RED[3 if v < 0 else 1])
            elif -11.5 < u <= -6 and abs(v) < 3.6 * (1 - (-6 - u) / 6.5): c.put(x, y, GOLD[4 if abs(v) < 1.4 else 2])
    for x, y in ((14, 7), (15, 7), (14, 8), (15, 8), (14, 6)): c.put(x, y, (255, 255, 255, 255))
    c.put(15, 7, (30, 34, 50, 255)); c.put(15, 8, (30, 34, 50, 255)); L.append(c.i)
    i = Image.new("L", (192, 192), 0); ImageDraw.Draw(i).polygon([(x * 8, y * 8) for x, y in ((14, .5), (4, 13.5), (10.6, 13.5), (7.5, 23.5), (20, 9.4), (13, 9.4), (17.5, .5))], fill=255); i = i.resize((24, 24), Image.BOX); c = Q(9)
    for y in range(24):
        for x in range(24):
            if i.getpixel((x, y)) > 120: c.put(x, y, GOLD[4 if (x + y * .5) < 14.5 else 3 if (x + y * .5) < 18.5 else 2])
    L.append(c.i); c = Q(10); mush(c, 12, 12.5, 11.8, GOLD); L.append(c.i)
    S = Image.new("RGBA", (240, 24), (0, 0, 0, 0)); [S.paste(q, (n * 24, 0)) for n, q in enumerate(L)]; S.save(os.path.join(A, "..", "design", "sheets", "items.png"))
def fx():                                                                       # puffs (white, sand, snow: 4 ages, 14 x 14), flames (3, orange and blue), sparkles, "?"
    S = Image.new("RGBA", (112, 62), (0, 0, 0, 0))
    for r, pal in enumerate((ramp((150, 154, 166), (180, 184, 194), (206, 210, 218), (228, 230, 236), (246, 246, 250)), ramp((150, 106, 66), (180, 134, 84), (206, 162, 106), (228, 190, 134), (246, 216, 166)), ramp((176, 198, 232), (200, 216, 242), (222, 234, 250), (240, 246, 255), (255, 255, 255)))):
        for k, (n, R) in enumerate(((3, 2.7), (4, 3.4), (5, 3.0), (5, 1.9))):
            c = C(14, 14, 20 + k); 
            for q in range(n): a = q * math.tau / n + k; d = 1.2 + k * 1.05; c.blob(7 + d * math.cos(a), 7 + d * math.sin(a), R, R, pal, .1, 0, 4, False)
            S.paste(c.i, (k * 14, r * 14))
    for r, P in enumerate((((255, 250, 210), (255, 206, 72), (250, 126, 36), (206, 54, 36)), ((245, 252, 255), (160, 224, 255), (70, 150, 250), (54, 84, 210)))):
        for k in range(3):
            c = C(14, 14)
            for y in range(14):
                for x in range(14):
                    u = abs(x + .5 - 7) / 6; v = y / 13; w = (1 - v) ** .7 * (1 - .22 * ((x + k * 2 + y) % 3 == 0)) * [1, .86, .94][k]
                    if v > [.98, .8, .9][k] or u > w: continue
                    q = u / max(w, .01) * .7 + v * .75; c.put(x, y, P[0 if q < .34 else 1 if q < .62 else 2 if q < .95 else 3] + (255,))
            S.paste(c.i, (56 + k * 14, r * 14))
    for k in range(3):
        c = C(14, 14)
        for y in range(14):
            for x in range(14):
                u, v = abs(x - 6), abs(y - 6); R = [6, 4, 2][k]
                if u * v * 5 + (u + v) <= R: c.put(x, y, (255, 255, 255, 255) if u + v < R * .5 else (255, 240, 150, 255))
        S.paste(c.i, (56 + k * 14, 28))
    q = ["..WWWWWW..", ".WWWWWWWW.", ".WWW..WWWs", ".sss..WWWs", ".....WWWWs", "....WWWWs.", "...WWWWs..", "...WWWs...", "...sss....", "...WWWs...", "...WWWs...", "....sss..."]
    c = C(14, 14); [c.put(x + 2, y + 1, (255, 255, 255, 255) if ch == "W" else (24, 70, 150, 255)) for y, l in enumerate(q) for x, ch in enumerate(l) if ch != "."]; S.paste(c.i, (98, 28))
    S.crop((0, 0, 112, 42)).save(os.path.join(A, "..", "design", "sheets", "fx.png"))
def medals():                                                                    # first, second, third, and a flag for the rest: 20 x 28
    S = Image.new("RGBA", (80, 28), (0, 0, 0, 0)); SIL = ramp((86, 96, 124), (128, 142, 172), (176, 190, 214), (218, 228, 242), (252, 254, 255)); BRZ = ramp((104, 50, 34), (150, 82, 46), (200, 120, 66), (236, 164, 100), (255, 212, 158))
    for n, pal in enumerate((GOLD, SIL, BRZ)):
        c = C(20, 28, 1)
        for y in range(0, 13):
            for x in range(20):
                a = 3 + y * .42 <= x < 9 + y * .42; b = 11 - y * .42 <= x < 17 - y * .42
                if a or b: c.put(x, y, ((228, 60, 56, 255) if int((x - (y * .42 if a else -y * .42)) - (3 if a else 11)) not in (2, 3) else (250, 250, 252, 255)))
        c.blob(10, 18.5, 9, 9, pal, 0, 0, 3, False); c.blob(10, 18.5, 6.6, 6.6, [pal[4], pal[3], pal[3], pal[2], pal[2]], 0, 0, 4, False)
        for y, l in enumerate((["..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."], [".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"], [".###.", "#...#", "....#", "..##.", "....#", "#...#", ".###."])[n]):
            for x, ch in enumerate(l): c.put(8 + x, 15 + y, pal[0]) if ch == "#" else None
        S.paste(c.i, (n * 20, 0))
    c = C(20, 28, 1)
    for y in range(2, 27): c.put(2, y, (226, 230, 240, 255)); c.put(3, y, (130, 138, 160, 255))
    for y in range(12):
        for x in range(15): w = int(math.sin(x * .5) * 1.4 + .5); c.put(4 + x, 3 + y + w, (246, 246, 250, 255) if (x // 3 + y // 3) & 1 else (44, 46, 60, 255))
    S.paste(c.i, (60, 0)); S.save(os.path.join(A, "..", "design", "sheets", "medal.png"))
def trees():
    L = [pine(1, PINE), pine(4, PINE2, None, 4, 1.05), oak(2, LEAF), oak(5, LEAF2), saguaro(1), saguaro(2), palm(1), palm(2), pine(3, SPIN, SNOW), pine(6, SPIN, SNOW, 4, 1.05), oak(8, SPIN, True), oak(9, SPIN, True)]
    S = Image.new("RGBA", (36 * 12, 56), (0, 0, 0, 0)); [S.paste(i, (n * 36, 0)) for n, i in enumerate(L)]; S.save(os.path.join(A, "..", "design", "sheets", "tree.png"))
# ---- the sequel's circuits: what stands beside each (36 x 56 each), two to four pictures for a circuit
DARK = ramp((26, 20, 30), (44, 34, 44), (66, 52, 60), (92, 74, 80), (126, 104, 104))
WHITE = ramp((132, 146, 172), (172, 186, 206), (208, 218, 230), (236, 242, 246), (255, 255, 255))
CORAL = ramp((136, 34, 78), (186, 52, 92), (228, 84, 108), (250, 132, 132), (255, 190, 176))
TEAL = ramp((14, 76, 92), (22, 108, 116), (40, 146, 142), (92, 188, 170), (160, 226, 200))
STRAW = ramp((132, 88, 34), (176, 126, 48), (214, 166, 70), (240, 202, 104), (255, 232, 160))
MOONR = ramp((70, 74, 92), (102, 106, 126), (138, 142, 162), (178, 182, 198), (218, 222, 232))
BRASS = ramp((84, 50, 26), (128, 82, 36), (178, 124, 52), (222, 172, 80), (252, 220, 140))
def rod(c, x, y0, y1, w, pal):
    for y in range(min(y0, y1), max(y0, y1) + 1):
        for q in range(w): c.put(x - w // 2 + q, y, pal[3 if q == 0 else 2 if q < w - 1 else 1])
def rect(c, x, y, w, h, pal, lit=3):
    for j in range(h):
        for i in range(w): c.put(x + i, y + j, pal[lit + 1 if j == 0 and lit < 4 else lit if i < w * .6 else lit - 1])
def glow(c, x, y, r, col):
    for j in range(-r, r + 1):
        for i in range(-r, r + 1):
            if i * i + j * j <= r * r: c.put(x + i, y + j, col if i * i + j * j > r * r * .3 else (255, 252, 220, 255))
def props():
    L = []; N = lambda s: C(36, 56, s)
    c = N(1); rod(c, 18, 18, 55, 2, WHITE); K = [(244, 84, 72, 255), (252, 250, 242, 255)]; D = [(196, 52, 58, 255), (206, 208, 214, 255)]                          # beach umbrella
    for y in range(8, 25):
        w = 17 * math.sqrt(max(0, 1 - ((24 - y) / 17) ** 2)) if y < 24 else 17
        for x in range(36):
            u = (x + .5 - 18) / max(w, 1)
            if abs(u) <= 1: a = math.asin(max(-1, min(1, u))); k = int((a / math.pi + .5) * 6.99) & 1; e = y >= 22 and (x % 6 in (0, 5)); (None if e and y == 24 else c.put(x, y, D[k] if u > .45 or y > 22 else K[k]))
    c.put(18, 7, WHITE[4]); L.append(c.i)
    c = N(2); rod(c, 18, 12, 55, 3, TEAL); rect(c, 14, 52, 9, 4, TEAL, 2)                                                                                            # harbour lamp with a flower basket
    for x in range(10, 27): c.put(x, 14, TEAL[2]); c.put(x, 15, TEAL[0])
    for x in (10, 26): rect(c, x - 3, 16, 7, 7, STRAW, 3); [c.put(x + i, 23, TEAL[1]) for i in range(-2, 3)]; [c.put(x + i, 15, TEAL[3]) for i in range(-3, 4)]
    c.blob(12, 34, 4.4, 3.6, LEAF, .2, 1, 4); c.blob(24, 34, 4.4, 3.6, LEAF, .2, 1, 3); [c.put(x, y, k) for x, y, k in ((9, 33, CORAL[3]), (12, 32, CORAL[4]), (14, 35, CORAL[3]), (22, 33, GOLD[4]), (25, 34, CORAL[3]), (26, 32, GOLD[3]), (11, 36, GOLD[4]))]; L.append(c.i)
    c = N(3); rod(c, 18, 2, 55, 3, WHITE); cols = [(226, 60, 60), (250, 214, 80), (60, 120, 210), (250, 250, 250), (70, 170, 120)]                                      # a mast with signal flags
    for n in range(5):
        for s in (-1, 1):
            for i in range(9):
                for j in range(6 - i // 3): x = 18 + s * (3 + i); y = 5 + n * 9 + int(i * .7) + j; k = cols[(n + (s > 0) * 2) % 5]; c.put(x, y, tuple(int(v * (.82 if j > 3 or s > 0 else 1)) for v in k) + (255,))
    L.append(c.i)
    c = N(4)                                                                                                                                                       # crates and barrels stacked on the quay
    def crate(x, y, w, h, pal):
        for j in range(h):
            for i in range(w): e = i in (0, w - 1) or j in (0, h - 1); d = abs(i * h - j * w) < w; c.put(x + i, y + j, pal[4 if j == 0 else 3 if i == 0 else 1 if i == w - 1 or j == h - 1 else 3 if d else 2])
    crate(3, 40, 16, 16, SAND); crate(19, 43, 14, 13, BARK); crate(7, 27, 13, 13, BARK); 
    for y in range(29, 43):
        for x in range(21, 32): u = (x - 26) / 5.6; c.put(x, y, (TEAL if y % 5 else STEEL)[max(0, min(4, int(3 - u * 1.6)))])
    L.append(c.i)
    for seed in (11, 12):                                                                                                                                          # ember: burnt trees, a last glow in the bark
        c = N(seed); s = 1 if seed & 1 else -1; c.trunk(18, 55, 18 + 2 * s, 10, 7, 2, DARK)
        for x0, y0, dx, dy in ((18, 38, 12, -14), (18, 32, -12, -12), (19, 24, 9, -12), (18, 22, -8, -13), (19, 15, 5, -10)): c.trunk(x0, y0, x0 + dx * s, y0 + dy, 3, 1, DARK); c.trunk(x0 + int(dx * s * .6), y0 + int(dy * .6), x0 + int(dx * s * .6) - 3 * s, y0 + int(dy * .6) - 7, 2, 1, DARK)
        for x, y in ((17, 50), (18, 47), (18, 46), (17, 43), (19, 36), (19, 35), (18, 30)): c.put(x, y, (255, 150, 50, 255)); c.put(x, y + 1, (214, 74, 30, 255))
        L.append(c.i)
    c = N(13)                                                                                                                                                      # basalt pillars
    for x, w, t in ((2, 8, 30), (24, 9, 24), (9, 8, 12), (17, 8, 20), (13, 7, 34), (27, 7, 40), (5, 7, 42)):
        for y in range(t, 56):
            for i in range(w): c.put(x + i, y, DARK[4 if y < t + 2 else 3 if i < w * .35 else 2 if i < w * .75 else 1] if (y - t) % 9 != 8 else DARK[1])
    for x, y in ((10, 40), (11, 41), (11, 42), (20, 44), (21, 45), (30, 48), (30, 49), (8, 50)): c.put(x, y, (255, 140, 40, 255))
    L.append(c.i)
    c = N(14); FIRE = ramp((150, 30, 24), (214, 66, 26), (250, 128, 38), (255, 190, 76), (255, 238, 170)); c.blob(18, 50, 15, 8, DARK, .1, 0, 3)                       # glowing crystals in a heap of slag
    for x, h, w, l in ((18, 40, 8, 0), (10, 26, 6, -4), (26, 28, 7, 4), (22, 20, 5, 2), (5, 14, 4, -3)):
        for j in range(h):
            t = j / h; hw = w / 2 * (1 if t < .72 else (1 - t) / .28); cx = x + l * t
            for i in range(int(cx - hw), int(cx + hw + 1)): c.put(i, 51 - j, FIRE[max(0, min(4, int((3.4 if i < cx - hw * .1 else 1.9) + t * 1.0 - (1 if j < 4 else 0))))])
    L.append(c.i)
    c = N(21); rod(c, 10, 6, 55, 3, BARK); [c.put(x, 8 + (x == 9), BARK[2]) for x in range(8, 30)]; [c.put(x, 9, BARK[1]) for x in range(8, 30)]                       # lanterns on a post; a dark cypress
    for x, y, p in ((18, 14, CORAL), (27, 14, STRAW)): c.blob(x, y + 5, 5, 6, [p[2], p[3], p[4], (255, 244, 200, 255), (255, 252, 230, 255)], 0, 1, 4, False); [c.put(x + i, y - 1, BARK[0]) or c.put(x + i, y + 11, BARK[0]) for i in range(-2, 3)]; c.put(x, y + 12, p[1]); c.put(x, y + 13, p[1]); c.put(x, 11, BARK[0]); c.put(x, 12, BARK[0])
    L.append(c.i); c = N(22); c.trunk(18, 55, 18, 50, 4, 4); [c.blob(18 + (i % 2) * 2 - 1, 48 - i * 5.4, 7.6 - abs(i - 2.5) * .9, 6, ramp((14, 30, 48), (20, 46, 60), (30, 66, 72), (48, 92, 86), (84, 128, 108)), .1, 0, 4) for i in range(8)]; L.append(c.i)
    c = N(23)                                                                                                                                                      # reeds; a leaning willow
    for k in range(17): x = 3 + k * 1.9; h = 22 + (k * 7) % 21; [c.put(int(x + (i / h) ** 2 * ((k % 3) - 1) * 5), 55 - i, LEAF2[1 + (k + i // 9) % 3]) for i in range(h)]; k % 2 and [c.put(int(x + ((k % 3) - 1) * 5) + q, 55 - h - j, BARK[2 + (q == 0)]) for j in range(8) for q in (0, 1, 2)]
    L.append(c.i); c = N(24); c.trunk(20, 55, 17, 18, 7, 4)
    for k, x in enumerate((5, 9, 13, 17, 21, 25, 29, 32)): c.blob(x, 15 + abs(x - 18) * .35, 5.5, 6, LEAF2, .15, 1, 4); [c.put(x + (j * (k % 3)) // 12 - 1 + q, 18 + j, LEAF2[max(0, 3 - j // 9 - q)]) for j in range(20 + (k * 5) % 14) for q in (0, 1)]
    L.append(c.i)
    c = N(25); [c.blob(x, y, a, b, SAND, .1, l, h) for x, y, a, b, l, h in ((18, 47, 17, 10, 0, 3), (12, 42, 10, 8, 1, 4), (24, 45, 8, 6, 1, 3), (16, 34, 7, 6, 1, 4))]; L.append(c.i)                                     # quarry: a heap; a warning post
    c = N(26); rod(c, 18, 16, 55, 4, STEEL); [c.put(x, y, GOLD[3] if ((x + y) // 4) & 1 else (40, 36, 40, 255)) for y in range(26, 38) for x in range(5, 32)]; glow(c, 18, 11, 5, (255, 150, 50, 255)); rect(c, 14, 15, 9, 3, STEEL); L.append(c.i)
    c = N(27); [rod(c, x, 28, 55, 2, STEEL) for x in (8, 18, 28)]; [c.put(8 + i, 54 - i, STEEL[1]) for i in range(20)]; [c.put(28 - i, 54 - i, STEEL[1]) for i in range(20)]                                         # rooftops: a water tank; aerials on a chimney
    for y in range(8, 30):
        for x in range(5, 32): c.put(x, y, BARK[max(0, min(4, int(3.6 - (x - 5) / 9)))] if y % 7 else BARK[0])
    for y in range(8): [c.put(x, y, STEEL[3 if x < 18 else 1]) for x in range(18 - y * 2, 19 + y * 2)]
    L.append(c.i); c = N(28); [c.put(x, y, (ramp((84, 44, 52), (118, 60, 62), (152, 80, 74), (184, 106, 90), (214, 140, 112))[1 if (y % 4 == 3 or (x + (y // 4 % 2) * 3) % 6 == 5) else 3 if x < 18 else 2])) for y in range(30, 56) for x in range(9, 27)]; rect(c, 7, 27, 22, 4, STEEL, 2); rod(c, 18, 3, 27, 2, STEEL); [c.put(x, y, STEEL[3]) for y, w in ((5, 9), (9, 11), (13, 13)) for x in range(18 - w, 19 + w)]; L.append(c.i)
    c = N(29)                                                                                                                                                      # reef: a sea fan; a barrel sponge and kelp
    for a in range(-70, 71, 14): dx = math.sin(math.radians(a)); [c.put(int(18 + dx * r + math.sin(r * .3) + q), int(50 - math.cos(math.radians(a)) * r * 1.15), CORAL[2 + (q == 0) + (r > 26)]) for r in range(4, 38 - abs(a) // 8) for q in (0, 1)]; [c.put(int(18 + dx * r + (k - 4)), int(50 - math.cos(math.radians(a)) * r * 1.15), CORAL[2]) for r in range(14, 36, 5) for k in range(8)]
    rect(c, 14, 49, 8, 7, CORAL, 2); L.append(c.i); c = N(30)
    for k, (x, h) in enumerate(((6, 46), (13, 54), (22, 50), (30, 38))): [c.put(int(x + math.sin(j * .22 + k) * 2.4 + q * s), 55 - j, TEAL[max(0, min(4, 1 + j // 14 + (s < 0) - (q > 2)))]) for j in range(h) for s in (-1, 1) for q in range(1 + (j % 6 < 4) * 2)]
    c.blob(18, 49, 9, 7, CORAL, .06, 1, 4); L.append(c.i)
    c = N(31)                                                                                                                                                      # farm: corn; hay bales
    for k in range(7): x = 4 + k * 4.7; h = 40 + (k * 5) % 12; [c.put(int(x) + q, 55 - i, LEAF2[2 + (q == 0)]) for i in range(h) for q in (0, 1)]; [c.put(int(x + s * i * .8), int(55 - h * f - 4 + i * i * .16 - i * .9), LEAF2[3 if s < 0 else 1]) for f in (.25, .45, .65, .82) for s in (-1, 1) for i in range(7)]; [c.put(int(x) + q, 55 - h - j, STRAW[3 - q]) for j in range(5) for q in (0, 1)]; [c.put(int(x) + 2 + q, int(55 - h * .55) - j, STRAW[4 - q]) for j in range(8) for q in (0, 1, 2)]
    L.append(c.i); c = N(32)
    for bx, by in ((9.5, 46), (26.5, 46), (18, 30)):
        for y in range(56):
            for x in range(36): r = math.hypot(x + .5 - bx, y + .5 - by); r < 9.6 and c.put(x, y, STRAW[max(0, min(4, int(2.9 - (x - bx + y - by) * .09 + (.8 if int(r * 1.1) % 3 == 0 else 0))))])
    L.append(c.i)
    c = N(33); [c.put(int(18 + s * (2 + (55 - (55 - j)) * .2)) + q, j, STEEL[3 - q]) for j in range(2, 56) for s in (-1, 1) for q in (0, 1)]; [c.put(int(18 - (2 + j0 * .2) + i * (4 + j0 * .4) / 9), j0 + (i if n & 1 else 9 - i), STEEL[2]) for n, j0 in enumerate(range(4, 54, 10)) for i in range(10)]; [c.put(x, y, STEEL[3 if y % 2 else 1]) for y in (9, 10, 19, 20) for x in range(4, 33)]; L.append(c.i)       # dam: a pylon; a sluice post
    c = N(34); rect(c, 11, 22, 14, 34, MOONR, 3); rect(c, 8, 18, 20, 5, MOONR, 3); glow(c, 18, 12, 4, (255, 120, 60, 255)); [c.put(x, y, GOLD[3] if ((x + y) // 3) & 1 else (50, 48, 56, 255)) for y in range(30, 35) for x in range(11, 25)]; L.append(c.i)
    c = N(35); c.trunk(18, 55, 21, 6, 6, 2, MOONR); [c.trunk(18 + int((55 - y) * .06), y, 18 + d, y - 9, 2, 1, MOONR) for y, d in ((44, 11), (37, -10), (30, 12), (24, -7), (18, 9))]; L.append(c.i)                                       # ridge: a dead pine; a cairn
    c = N(36); [c.blob(18 + o, y, a, b, ROCK, .06, 0, 4, False) for o, y, a, b in ((0, 51, 13, 5), (1, 43, 10, 5), (-1, 35.5, 8, 4.4), (1, 29, 6, 4), (0, 23.5, 4, 3))]; L.append(c.i)
    def gear(c, cx, cy, r, n, pal):
        for y in range(56):
            for x in range(36):
                u, v = x + .5 - cx, y + .5 - cy; d = math.hypot(u, v); a = math.atan2(v, u) / math.tau * n % 1; R = r + (2.4 if a < .5 else 0)
                if d < R and d > r * .22 and not (r * .42 < d < r * .76 and abs((math.atan2(v, u) / math.tau * 5) % 1 - .5) < .30): c.put(x, y, pal[max(0, min(4, int(2.6 - (u + v) * .07 + (1 if r * .76 < d < r * .84 else 0))))])
    c = N(37); rod(c, 18, 24, 55, 5, BRASS); gear(c, 18, 17, 14, 12, BRASS); L.append(c.i); c = N(38); rod(c, 11, 8, 55, 7, BRASS); rod(c, 25, 20, 55, 6, STEEL); [rect(c, x, y, w, 3, BRASS, 3) for x, y, w in ((6, 8, 11), (6, 30, 11), (6, 50, 11), (21, 20, 9), (21, 40, 9))]; c.blob(25, 14, 6, 6, STEEL, 0, 1, 4, False); L.append(c.i)       # clock: a wheel on a post; pipes
    c = N(39); rect(c, 8, 52, 20, 4, BRASS, 3); rod(c, 18, 30, 52, 3, BRASS); [c.put(x, y, LEAF[4 if x < 13 else 3 if x < 22 else 2]) for y in range(12, 30) for x in range(int(18 - 5 - (y - 12) * .62), int(18 + 5 + (y - 12) * .62) + 1)]; [c.put(x, 30, (255, 240, 170, 255)) for x in range(5, 32)]; L.append(c.i)                                     # library: a lamp; a pot of pencils
    c = N(40)
    for x, t, p in ((9, 8, RED), (15, 2, GOLD), (21, 12, TEAL), (27, 6, GREEN)): rod(c, x, t + 7, 40, 5, p); [c.put(x - 2 + i, t + 7 - j, CREAM[2] if j < 5 else (40, 36, 40, 255)) for j in range(7) for i in range(j // 3, 5 - j // 3)]
    rect(c, 5, 34, 27, 22, STEEL, 3); L.append(c.i)
    c = N(41); [c.blob(x, y, a, b, MOONR, .12, l, h) for x, y, a, b, l, h in ((18, 48, 16, 9, 0, 3), (12, 41, 9, 9, 1, 4), (25, 45, 8, 7, 1, 3))]; L.append(c.i); c = N(42); rod(c, 18, 30, 55, 3, STEEL); [c.put(x, 55 - j, STEEL[2]) for j in range(8) for x in (18 - 9 + j, 18 + 9 - j)]                                                          # moon: boulders; a dish
    for y in range(56):
        for x in range(36): u, v = (x + .5 - 18) * .8 + (y + .5 - 18) * .6, -(x + .5 - 18) * .6 + (y + .5 - 18) * .8; math.hypot(u / 15, v / 8) < 1 and v > -4 and c.put(x, y, WHITE[3 if v < 0 else 1])
    L.append(c.i)
    S = Image.new("RGBA", (36 * len(L), 56), (0, 0, 0, 0)); [S.paste(i, (n * 36, 0)) for n, i in enumerate(L)]; S.save(os.path.join(A, "..", "design", "sheets", "props.png")); print(len(L), "props")
def deco2():                                                                    # small things on the ground: three for the pier, three for the volcano
    L = []; c = C(20, 14, 1)
    for x in range(20):
        for y in range(14): u, v = (x - 9.5) / 8.5, (13 - y) / 12; a = math.atan2(v, u); d = math.hypot(u, v); v >= 0 and d < 1 and c.put(x, y, CORAL[4 if int(a * 7) % 2 else 2 if d < .85 else 3])
    L.append(c.i); c = C(20, 14, 2); [c.put(x, y, [(250, 214, 70), (226, 170, 40)][x > 11] + (255,)) for y in range(5, 14) for x in range(5 + (y - 5) // 4, 16 - (y - 5) // 4)]; [c.put(x, 5, (255, 240, 150, 255)) for x in range(5, 16)]; [c.put(int(10 + 5 * math.cos(t / 10)), int(5 - 4 * math.sin(t / 10)), (240, 240, 244, 255)) for t in range(32)]; L.append(c.i)
    c = C(20, 14, 3); c.trunk(2, 13, 18, 9, 1, 1); [c.put(x, y, BARK[[4, 3, 2, 1][y - 9 + (x > 12)] if y - 9 + (x > 12) < 4 else 1]) for x in range(1, 19) for y in range(9, 13)]; [c.put(14 + i, 9 - i, BARK[3]) for i in range(6)]; [c.put(6 - i // 2, 9 - i, BARK[2]) for i in range(5)]; L.append(c.i)
    c = C(20, 14, 4); c.blob(11, 10, 8, 5.4, DARK, .1, 0, 3, False); c.blob(6, 10, 5.5, 4.6, DARK, .1, 1, 4, False); [c.put(x, y, (255, 150, 50, 255)) for x, y in ((10, 9), (11, 10), (12, 10), (13, 11), (7, 11), (6, 12))]; L.append(c.i)
    c = C(20, 14, 5); FIRE = ramp((150, 30, 24), (214, 66, 26), (250, 128, 38), (255, 190, 76), (255, 238, 170)); [c.put(int(x + d * j / h) + q, 13 - j, FIRE[3 if q == 0 else 1] if j < h - 1 else FIRE[4]) for x, h, d in ((9, 12, 1), (5, 8, -2), (13, 9, 2), (16, 5, 2)) for j in range(h) for q in range(3 - (j > h * .6) - (j > h * .85))]; L.append(c.i)
    c = C(20, 14, 6); [c.put(int(10 + math.sin(math.radians(a)) * i), int(13 - math.cos(math.radians(a)) * i), DARK[3 if i < 8 else 4] if i < 10 else (250, 130, 50, 255)) for a in (-70, -42, -14, 12, 38, 68) for i in range(12)]; L.append(c.i)
    S = Image.new("RGBA", (20 * len(L), 14), (0, 0, 0, 0)); [S.paste(i, (n * 20, 0)) for n, i in enumerate(L)]; S.save(os.path.join(A, "..", "design", "sheets", "deco2.png"))
if __name__ == "__main__": props(); deco2(); trees(); deco(); boards(); items(); fx(); medals()
