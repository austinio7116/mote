#!/usr/bin/env python3
"""Nova (working title) — the editable art for the first look.

Textures for the sphere impostors are equirectangular maps in the engine's
convention: column u = atan2(z, x) / 2pi + 0.5, row v = asin(y) / pi + 0.5 with
row 0 at y = -1 (the bottom pole). Each one is painted per texel from the
surface direction, so faces land where they should (+z is forward).

  nova_head.png nova_body.png pom.png      Nova and Pom
  planet_a.png planet_b.png planet_c.png   three garden planet surfaces to choose from
  canopy_a.png canopy_b.png                tree tops (green, blossom)
  flowers.png cloud.png sparkle.png        billboards
  ear.obj scarf.obj trunk.obj tulip.obj    small meshes (colours in the .mtl)

Re-run, then `mote bake games/nova`.
"""
import math, random, os
import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
rng = np.random.default_rng(7)

def dirs(w, h):
    """unit direction per texel of a w x h equirect map (rows bottom pole first)"""
    u = (np.arange(w) + 0.5) / w; v = (np.arange(h) + 0.5) / h
    lon = (u - 0.5) * 2 * np.pi; lat = (v - 0.5) * np.pi
    LON, LAT = np.meshgrid(lon, lat)
    x = np.cos(LAT) * np.cos(LON); z = np.cos(LAT) * np.sin(LON); y = np.sin(LAT)
    return x, y, z

def ang(x, y, z, d):
    d = np.array(d, float); d /= np.linalg.norm(d)
    return np.arccos(np.clip(x * d[0] + y * d[1] + z * d[2], -1, 1))

def save(img, name):
    Image.fromarray(img.astype(np.uint8), 'RGB').save(os.path.join(HERE, name))

def noise3(x, y, z, freq, seed):
    """cheap smooth noise on the sphere: a few random waves"""
    r = np.random.default_rng(seed)
    out = np.zeros_like(x)
    for k in range(6):
        d = r.normal(size=3); d /= np.linalg.norm(d)
        ph = r.uniform(0, 6.28)
        f = freq * (1 + k * 0.7)
        out += np.sin((x * d[0] + y * d[1] + z * d[2]) * f + ph) / (1 + k * 0.6)
    return out / 2.5

# ---------------------------------------------------------------- Nova
FUR = (244, 128, 52); CREAM = (252, 236, 214); SOCK = (70, 44, 44)
def nova_head():
    w, h = 128, 64
    x, y, z = dirs(w, h)
    img = np.zeros((h, w, 3)); img[:] = FUR
    # the muzzle and chin: cream, low on the front
    muzzle = (z > 0.5) & (y < 0.02) & (np.abs(x) < 0.55)
    img[muzzle] = CREAM
    # cheek fluff: cream at the lower sides
    cheeks = (np.abs(x) > 0.55) & (y < -0.05) & (z > -0.1)
    img[cheeks] = CREAM
    # eyes: big glossy ovals, a white highlight up and to the left
    for sx in (-1, 1):
        ex, ey = sx * 0.34, 0.16
        d = np.sqrt(((x - ex) / 0.17) ** 2 + ((y - ey) / 0.22) ** 2)
        eye = (d < 1) & (z > 0)
        img[eye] = (40, 30, 60)
        hl = np.sqrt(((x - ex + 0.05) / 0.06) ** 2 + ((y - ey - 0.07) / 0.07) ** 2) < 1
        img[hl & (z > 0)] = (255, 255, 255)
        # rosy cheeks
        bl = np.sqrt(((x - sx * 0.52) / 0.12) ** 2 + ((y + 0.12) / 0.07) ** 2) < 1
        img[bl & (z > 0)] = (255, 150, 150)
    # the nose, and a little mouth
    nose = np.sqrt((x / 0.08) ** 2 + ((y + 0.02) / 0.06) ** 2) < 1
    img[nose & (z > 0)] = (40, 24, 28)
    mouth = (np.abs(x) < 0.05) & (y < -0.08) & (y > -0.14) & (z > 0)
    img[mouth] = (120, 60, 60)
    save(img, 'nova_head.png')

def nova_body():
    w, h = 64, 32
    x, y, z = dirs(w, h)
    img = np.zeros((h, w, 3)); img[:] = FUR
    belly = np.sqrt((x / 0.6) ** 2 + ((y + 0.1) / 0.75) ** 2) < 1
    img[belly & (z > 0.3)] = CREAM
    save(img, 'nova_body.png')

def pom():
    w, h = 96, 48
    x, y, z = dirs(w, h)
    img = np.zeros((h, w, 3)); img[:] = (246, 244, 240)
    img[(z < -0.2)] = (222, 220, 226)                      # a greyer back
    img[(y < -0.35) & (z > 0)] = (255, 250, 240)           # a soft white tummy
    for sx in (-1, 1):
        ex, ey = sx * 0.38, 0.12
        d = np.sqrt(((x - ex) / 0.27) ** 2 + ((y - ey) / 0.28) ** 2)
        img[(d < 1) & (z > 0)] = (255, 255, 255)
        dp = np.sqrt(((x - ex) / 0.16) ** 2 + ((y - ey) / 0.17) ** 2)
        img[(dp < 1) & (z > 0)] = (30, 26, 40)
        hl = np.sqrt(((x - ex + 0.05) / 0.05) ** 2 + ((y - ey - 0.06) / 0.05) ** 2) < 1
        img[hl & (z > 0)] = (255, 255, 255)
    beak = (np.abs(x) < 0.09 - (0.12 - (-y)) * 0.4) & (y < -0.04) & (y > -0.2) & (z > 0)
    img[beak] = (250, 170, 60)
    save(img, 'pom.png')

# ---------------------------------------------------------------- trees (second go)
def soft_canopy(name, base, light, under=None, freq=2.6, seed=4, thresh=0.12):
    """a clean canopy: two tones in big soft clumps, lighter on top, an optional
    deeper tone underneath"""
    w, h = 64, 32
    x, y, z = dirs(w, h)
    n = noise3(x, y, z, freq, seed) + y * 0.35
    img = np.zeros((h, w, 3)); img[:] = base
    img[n > thresh] = light
    if under is not None: img[y < -0.45] = under
    save(img, name)

def flower_canopy(name, base, light, dots, seed=12):
    """a flowering bush: two greens with little flowers dotted over it"""
    w, h = 64, 32
    x, y, z = dirs(w, h)
    n = noise3(x, y, z, 2.6, seed) + y * 0.35
    img = np.zeros((h, w, 3)); img[:] = base
    img[n > 0.12] = light
    k = np.random.default_rng(seed).random((h, w))
    for i, c in enumerate(dots):
        img[(k > 0.9 - i * 0.06) & (k < 0.93 - i * 0.06) & (y > -0.3)] = c
    save(img, name)

def birch():
    """a birch trunk: slim, white, with dark bands; two slim branches"""
    o = Obj()
    N = 6
    prof = [(0.0, 0.13), (0.3, 0.09), (0.7, 0.08), (1.1, 0.07), (1.5, 0.055), (1.9, 0.045)]
    rings = [[o.vert((math.cos(2 * math.pi * k / N) * r, y, math.sin(2 * math.pi * k / N) * r)) for k in range(N)] for y, r in prof]
    for i in range(len(rings) - 1):
        for k in range(N):
            k2 = (k + 1) % N
            m = 'mark' if (i * 3 + k) % 5 == 0 else 'birch'
            o.face(m, rings[i][k], rings[i + 1][k], rings[i + 1][k2], rings[i][k2])
    for (ang_, y0) in ((0.8, 1.2), (3.9, 1.45)):
        bx, bz = math.cos(ang_), math.sin(ang_)
        b0 = [o.vert((bx * 0.04 + math.cos(2 * math.pi * k / 4) * 0.03, y0 + math.sin(2 * math.pi * k / 4) * 0.03, bz * 0.04)) for k in range(4)]
        tip = o.vert((bx * 0.4, y0 + 0.35, bz * 0.4))
        for k in range(4): o.face('birch', b0[k], b0[(k + 1) % 4], tip)
    o.write('birch', {'birch': (246, 244, 238), 'mark': (70, 60, 64)})

def trunk2():
    """a proper trunk: eight-sided, tapering, a flared root base and a gentle lean;
    two short branches reaching up into the canopy"""
    o = Obj()
    N = 8
    prof = [(0.0, 0.2, 0.0), (0.12, 0.13, 0.0), (0.5, 0.1, 0.02), (0.95, 0.085, 0.05), (1.25, 0.07, 0.06)]
    rings = [[o.vert((lean + math.cos(2 * math.pi * k / N) * r, y, math.sin(2 * math.pi * k / N) * r)) for k in range(N)] for y, r, lean in prof]
    for i in range(len(rings) - 1):
        for k in range(N):
            k2 = (k + 1) % N
            o.face('bark', rings[i][k], rings[i + 1][k], rings[i + 1][k2], rings[i][k2])
    # roots: three little wedges at the foot
    for k in range(3):
        a = 2 * math.pi * k / 3 + 0.4
        p0 = o.vert((math.cos(a) * 0.17, 0.12, math.sin(a) * 0.17)); p1 = o.vert((math.cos(a) * 0.36, 0.0, math.sin(a) * 0.36))
        p2 = o.vert((math.cos(a + 0.35) * 0.18, 0.0, math.sin(a + 0.35) * 0.18)); p3 = o.vert((math.cos(a - 0.35) * 0.18, 0.0, math.sin(a - 0.35) * 0.18))
        o.face('bark', p0, p2, p1); o.face('bark', p0, p1, p3)
    # two branches
    for (ang_, tilt) in ((0.6, 0.7), (3.6, 0.6)):
        bx, bz = math.cos(ang_), math.sin(ang_)
        b0 = [o.vert((0.03 + bx * 0.05 + math.cos(2 * math.pi * k / 4) * 0.04, 0.8 + math.sin(2 * math.pi * k / 4) * 0.04, bz * 0.05)) for k in range(4)]
        tip = o.vert((0.03 + bx * 0.42, 0.8 + tilt * 0.45, bz * 0.42))
        for k in range(4): o.face('bark', b0[k], b0[(k + 1) % 4], tip)
    o.write('trunk2', {'bark': (160, 112, 84)})

# ---------------------------------------------------------------- the baddies
def eyes(img, x, y, z, ex, ey, rx, ry, pupil=(30, 26, 40), white=(255, 255, 255), look=0.0):
    for sx in (-1, 1):
        d = np.sqrt(((x - sx * ex) / rx) ** 2 + ((y - ey) / ry) ** 2)
        img[(d < 1) & (z > 0)] = white
        dp = np.sqrt(((x - sx * ex - look) / (rx * 0.6)) ** 2 + ((y - ey + ry * 0.15) / (ry * 0.62)) ** 2)
        img[(dp < 1) & (z > 0)] = pupil
        hl = np.sqrt(((x - sx * ex + rx * 0.25) / (rx * 0.22)) ** 2 + ((y - ey - ry * 0.3) / (ry * 0.22)) ** 2)
        img[(hl < 1) & (z > 0)] = (255, 255, 255)

def baddie_textures():
    # Bumble: a fuzzy yellow body with two black bands (the body's long axis is local y)
    x, y, z = dirs(64, 32)
    img = np.zeros((32, 64, 3)); img[:] = (252, 206, 70)
    img[((y > -0.45) & (y < -0.12)) | ((y > 0.25) & (y < 0.55))] = (54, 40, 44)
    img[y < -0.82] = (54, 40, 44)                                  # the dark tail end
    save(img, 'bee_body.png')
    x, y, z = dirs(64, 32)
    img = np.zeros((32, 64, 3)); img[:] = (62, 44, 46)
    eyes(img, x, y, z, 0.38, 0.12, 0.26, 0.3)
    for sx in (-1, 1): img[(np.sqrt(((x - sx * 0.55) / 0.12) ** 2 + ((y + 0.2) / 0.07) ** 2) < 1) & (z > 0)] = (255, 140, 150)
    save(img, 'bee_head.png')
    # Clunk: a ladybird shell, red with black spots and a seam down the middle (z forward)
    x, y, z = dirs(64, 32)
    img = np.zeros((32, 64, 3)); img[:] = (232, 64, 74)
    for (dx, dy, dz) in ((0.5, 0.7, 0.3), (-0.5, 0.7, 0.3), (0.6, 0.55, -0.4), (-0.6, 0.55, -0.4), (0.0, 0.8, -0.55), (0.75, 0.2, 0.0), (-0.75, 0.2, 0.0)):
        img[ang(x, y, z, (dx, dy, dz)) < 0.27] = (40, 30, 36)
    img[(np.abs(x) < 0.06) & (y > 0)] = (40, 30, 36)
    save(img, 'lady_shell.png')
    x, y, z = dirs(64, 32)
    img = np.zeros((32, 64, 3)); img[:] = (40, 32, 40)
    eyes(img, x, y, z, 0.36, 0.15, 0.26, 0.3)
    save(img, 'lady_head.png')
    # Snapper: a snapdragon head, pink petals, a wide dark mouth with teeth, two eyes
    x, y, z = dirs(64, 32)
    img = np.zeros((32, 64, 3)); img[:] = (250, 120, 170)
    img[(np.sin(np.arctan2(z, x) * 6) > 0.6)] = (255, 160, 200)
    mouth = (z > 0.3) & (np.abs(y + 0.12) < 0.13) & (np.abs(x) < 0.62)
    img[mouth] = (110, 30, 60)
    teeth = mouth & (np.abs(y + 0.12) > 0.07) & (np.sin(x * 40) > 0.2)
    img[teeth] = (255, 255, 250)
    eyes(img, x, y, z, 0.3, 0.38, 0.18, 0.2)
    save(img, 'snap_head.png')
    # Shellby: a snail shell, a spiral of lilac and peach bands, seen from the side (x)
    x, y, z = dirs(64, 32)
    a = np.arctan2(y, z); rr = np.sqrt(y * y + z * z)
    sp = np.sin(a * 1.0 + rr * 14.0)
    img = np.zeros((32, 64, 3)); img[:] = (230, 190, 250)
    img[sp > 0.2] = (255, 200, 170)
    img[np.abs(sp) < 0.2] = (180, 140, 220)
    save(img, 'snail_shell.png')
    x, y, z = dirs(64, 32)
    img = np.zeros((32, 64, 3)); img[:] = (190, 230, 160)
    eyes(img, x, y, z, 0.0, 0.5, 0.01, 0.01)
    mouth = (z > 0) & (np.abs(x) < 0.18) & (np.abs(y + 0.15) < 0.03)
    img[mouth] = (90, 120, 80)
    for sx in (-1, 1): img[(np.sqrt(((x - sx * 0.42) / 0.12) ** 2 + ((y + 0.05) / 0.07) ** 2) < 1) & (z > 0)] = (255, 160, 160)
    save(img, 'snail_body.png')
    # Pop: a mole, soft brown with a pink nose, tiny eyes, a cream face
    x, y, z = dirs(64, 32)
    img = np.zeros((32, 64, 3)); img[:] = (130, 100, 110)
    img[(z > 0.55) & (y < 0.3)] = (236, 214, 204)
    img[(np.sqrt((x / 0.14) ** 2 + ((y + 0.05) / 0.1) ** 2) < 1) & (z > 0)] = (255, 140, 170)
    for sx in (-1, 1): img[(np.sqrt(((x - sx * 0.25) / 0.06) ** 2 + ((y - 0.25) / 0.06) ** 2) < 1) & (z > 0)] = (30, 24, 34)
    save(img, 'mole.png')
    # Burr: a burr ball, dark green-brown with paler hooks
    x, y, z = dirs(64, 32)
    img = np.zeros((32, 64, 3)); img[:] = (110, 120, 70)
    img[noise3(x, y, z, 14, 9) > 0.3] = (150, 160, 90)
    eyes(img, x, y, z, 0.3, 0.1, 0.2, 0.26, look=0.05)
    brow = (z > 0) & (np.abs(y - 0.42 + np.abs(x) * 0.35) < 0.04) & (np.abs(x) < 0.5)
    img[brow] = (50, 44, 30)
    save(img, 'burr.png')
    # a thistle head: purple spikes
    x, y, z = dirs(32, 16)
    img = np.zeros((16, 32, 3)); img[:] = (180, 110, 220)
    img[np.sin(np.arctan2(z, x) * 9) * np.cos(y * 9) > 0.3] = (220, 160, 250)
    img[y < -0.3] = (120, 170, 110)
    save(img, 'thistle.png')

def thorn():
    """a little cone, tip at +y: burr spikes, thistle prickles"""
    o = Obj()
    N = 5
    base = [o.vert((math.cos(2 * math.pi * k / N) * 0.06, 0, math.sin(2 * math.pi * k / N) * 0.06)) for k in range(N)]
    tip = o.vert((0, 0.18, 0))
    for k in range(N): o.face('thorn', base[k], tip, base[(k + 1) % N])
    o.write('thorn', {'thorn': (240, 236, 200)})

def wing():
    """a bee wing: a flat rounded leaf, both sides"""
    o = Obj()
    pts = [(0, 0, 0), (0.18, 0.06, 0.05), (0.32, 0.1, 0.0), (0.36, 0.1, -0.1), (0.26, 0.06, -0.16), (0.1, 0.02, -0.1)]
    ids = [o.vert(p) for p in pts]
    for k in range(1, len(ids) - 1): o.face('wing', ids[0], ids[k], ids[k + 1]); o.face('wing', ids[0], ids[k + 1], ids[k])
    o.write('wing', {'wing': (240, 248, 255)})

# ---------------------------------------------------------------- planets
def planet(name, grass, grass2, grass3, flower_cols, pond, rim, path=None, stripes=None, seed=11, pond_dir=(0.5, 0.35, -0.8), tilt=(0.3, 0.95, 0.1)):
    w, h = 256, 128
    x, y, z = dirs(w, h)
    n = noise3(x, y, z, 5.0, seed)
    img = np.zeros((h, w, 3)); img[:] = grass
    img[n > 0.18] = grass2
    img[n < -0.3] = grass3
    if stripes:
        # a patchwork of fields: bands of crops in a few colours, hedges between
        n2 = noise3(x, y, z, 2.2, 5)
        cells = np.floor((n2 + 1.2) * 2.4).astype(int)
        for k, c in enumerate(stripes):
            m = (cells % len(stripes)) == k
            band = (np.sin((x * 0.7 + z * 0.7) * 38 + k) > 0.2) & m
            img[m] = c
            img[band] = tuple(int(v * 0.86) for v in c)
        edge = np.abs(((n2 + 1.2) * 2.4) % 1.0 - 0.5) > 0.46
        img[edge] = (70, 120, 60)
    if path:
        # a winding sandy path
        tilt = (x * tilt[0] + y * tilt[1] + z * tilt[2])
        wav = 0.08 * np.sin(np.arctan2(z, x) * 3)
        p = np.abs(tilt - wav) < 0.045
        img[p] = path
    # the pond, with a pale rim
    pa = ang(x, y, z, pond_dir)
    img[pa < 0.36] = rim
    img[pa < 0.3] = pond
    img[(pa < 0.22) & (noise3(x, y, z, 30, 3) > 0.4)] = tuple(min(255, int(v * 1.15)) for v in pond)
    # flower dots
    k = rng.random((h, w))
    for i, c in enumerate(flower_cols):
        img[(k > 0.992 - i * 0.002) & (k < 0.994 - i * 0.002) & (pa > 0.42)] = c
    save(img, name)

def canopy(name, base, light, dark):
    w, h = 64, 32
    if not name.endswith('.png'): pass
    x, y, z = dirs(w, h)
    n = noise3(x, y, z, 9.0, 3)
    img = np.zeros((h, w, 3)); img[:] = base
    img[n > 0.25] = light
    img[n < -0.35] = dark
    save(img, name)

# ---------------------------------------------------------------- billboards
def flowers():
    S = 8; W, H = 16, 16
    sheet = Image.new('RGBA', (W * 4 * S, H * S), (0, 0, 0, 0))
    d = ImageDraw.Draw(sheet)
    def cell(i): return i * W * S
    # 0 tulip (pink), 1 daisy, 2 bluebell, 3 a grass tuft
    for i, (petal, centre) in enumerate((((250, 110, 150), None), ((255, 255, 255), (250, 210, 60)), ((110, 130, 250), None))):
        cx = cell(i) + W * S // 2
        d.line([(cx, 15 * S), (cx, 7 * S)], fill=(70, 150, 70, 255), width=S)
        d.ellipse([cx - 4 * S, 10 * S, cx, 13 * S], fill=(90, 170, 80, 255))
        if i == 0:
            d.polygon([(cx - 4 * S, 3 * S), (cx - 2 * S, 5 * S), (cx, 2 * S), (cx + 2 * S, 5 * S), (cx + 4 * S, 3 * S), (cx + 3 * S, 8 * S), (cx - 3 * S, 8 * S)], fill=petal + (255,))
        elif i == 1:
            for a in range(8):
                ang_ = a * math.pi / 4
                d.ellipse([cx + math.cos(ang_) * 3 * S - 1.6 * S, 5 * S + math.sin(ang_) * 3 * S - 1.6 * S,
                           cx + math.cos(ang_) * 3 * S + 1.6 * S, 5 * S + math.sin(ang_) * 3 * S + 1.6 * S], fill=petal + (255,))
            d.ellipse([cx - 1.8 * S, 3.2 * S, cx + 1.8 * S, 6.8 * S], fill=centre + (255,))
        else:
            for k in range(3):
                bx = cx - 2 * S + k * 2 * S
                d.ellipse([bx - 1.6 * S, 3 * S + k * S, bx + 1.6 * S, 6.5 * S + k * S], fill=petal + (255,))
    cx = cell(3)
    for k in range(5):
        x0 = cx + (3 + k * 2.4) * S
        d.polygon([(x0 - S, 15 * S), (x0 + S, 15 * S), (x0 + (k - 2) * 0.8 * S, (6 + abs(k - 2)) * S)], fill=(90, 180, 80, 255))
    small = sheet.resize((W * 4, H), Image.LANCZOS)
    a = np.array(small); a[..., 3] = np.where(a[..., 3] > 110, 255, 0)
    Image.fromarray(a, 'RGBA').save(os.path.join(HERE, 'flowers.png'))

def frost_flowers():
    """winter flowers for Frost Drift, four cells like flowers.png: 0 a snowdrop (white, nodding),
    1 a blue crocus, 2 a lilac crocus, 3 a frosted grass tuft"""
    S = 8; W, H = 16, 16
    sheet = Image.new('RGBA', (W * 4 * S, H * S), (0, 0, 0, 0))
    d = ImageDraw.Draw(sheet)
    def cell(i): return i * W * S
    cx = cell(0) + W * S // 2                                   # snowdrop: arching stem, a hanging bell
    d.arc([cx - 2 * S, 3 * S, cx + 5 * S, 15 * S], 180, 270, fill=(110, 180, 120, 255), width=S)
    d.line([(cx - 2 * S + S // 2, 9 * S), (cx - 2 * S + S // 2, 15 * S)], fill=(110, 180, 120, 255), width=S)
    d.ellipse([cx, 3 * S, cx + 4 * S, 9 * S], fill=(255, 255, 255, 255))
    d.ellipse([cx + 1.2 * S, 7.6 * S, cx + 2.8 * S, 9.4 * S], fill=(150, 220, 150, 255))
    for i, col in ((1, (120, 150, 250)), (2, (200, 150, 250))):  # crocus: a cup of three petals on a short stem
        cx = cell(i) + W * S // 2
        d.line([(cx, 15 * S), (cx, 9 * S)], fill=(110, 180, 120, 255), width=S)
        d.polygon([(cx - 3.5 * S, 4 * S), (cx - 1.2 * S, 10 * S), (cx + 1.2 * S, 10 * S), (cx + 3.5 * S, 4 * S), (cx + 1.5 * S, 6 * S), (cx, 3 * S), (cx - 1.5 * S, 6 * S)], fill=col + (255,))
        d.ellipse([cx - 0.8 * S, 5 * S, cx + 0.8 * S, 7 * S], fill=(255, 220, 90, 255))
    cx = cell(3)                                                # frosted grass
    for k in range(5):
        x0 = cx + (3 + k * 2.4) * S
        d.polygon([(x0 - S, 15 * S), (x0 + S, 15 * S), (x0 + (k - 2) * 0.8 * S, (6 + abs(k - 2)) * S)], fill=(160, 210, 190, 255))
        d.ellipse([x0 + (k - 2) * 0.8 * S - S, (5 + abs(k - 2)) * S, x0 + (k - 2) * 0.8 * S + S, (7 + abs(k - 2)) * S], fill=(255, 255, 255, 255))
    small = sheet.resize((W * 4, H), Image.LANCZOS)
    a = np.array(small); a[..., 3] = np.where(a[..., 3] > 110, 255, 0)
    Image.fromarray(a, 'RGBA').save(os.path.join(HERE, 'frost_flowers.png'))

LAVA_KEY = (255, 32, 0)          # painted where lava is: the game draws it moving and glowing

def ember_planet(name, rock, rock2, rock3, speck, seed=51, pond_dir=(0.5, 0.35, -0.8), tilt=(0.6, 0.2, 0.7), hot=None, veins=0.022, rivers=1):
    """an Ember Isles planet: rock in three tones, split by glowing veins, a winding lava river
    and a lava lake (all painted LAVA_KEY), a few hot specks"""
    w, h = 256, 128
    x, y, z = dirs(w, h)
    n = noise3(x, y, z, 4.0, seed)
    img = np.zeros((h, w, 3)); img[:] = rock
    img[n > 0.2] = rock2
    img[n < -0.25] = rock3
    n2 = noise3(x, y, z, 7.0, seed + 3)
    t = (x * tilt[0] + y * tilt[1] + z * tilt[2])
    wav = 0.09 * np.sin(np.arctan2(z, x) * 3)
    t2 = (x * tilt[2] - y * tilt[0] + z * tilt[1]); wav2 = 0.08 * np.sin(np.arctan2(y, x) * 4 + 1)
    pa = ang(x, y, z, pond_dir)
    if hot is not None:                                       # the rock beside the lava, lit red-hot
        img[np.abs(n2) < veins * 2.6] = hot
        img[np.abs(t - wav) < 0.06] = hot
        if rivers > 1: img[np.abs(t2 - wav2) < 0.055] = hot
        img[(pa < 0.42) & (pa >= 0.36)] = hot
    img[np.abs(n2) < veins] = LAVA_KEY                        # veins
    img[np.abs(t - wav) < 0.032] = LAVA_KEY                   # a river of lava
    if rivers > 1: img[np.abs(t2 - wav2) < 0.028] = LAVA_KEY  # and another
    img[pa < 0.36] = rock3
    img[pa < 0.3] = LAVA_KEY                                  # the lake
    k = rng.random((h, w))
    img[(k > 0.994) & (pa > 0.4)] = speck
    save(img, name)

def ember_flowers():
    """fire flowers for Ember Isles, four cells: a flame tulip, a gold star flower, a red spike,
    and a charred tuft with a glowing tip"""
    S = 8; W, H = 16, 16
    sheet = Image.new('RGBA', (W * 4 * S, H * S), (0, 0, 0, 0))
    d = ImageDraw.Draw(sheet)
    def cell(i): return i * W * S
    cx = cell(0) + W * S // 2
    d.line([(cx, 15 * S), (cx, 8 * S)], fill=(90, 60, 50, 255), width=S)
    d.polygon([(cx - 4 * S, 4 * S), (cx - 2 * S, 7 * S), (cx, 1 * S), (cx + 2 * S, 7 * S), (cx + 4 * S, 4 * S), (cx + 3 * S, 9 * S), (cx - 3 * S, 9 * S)], fill=(255, 110, 40, 255))
    d.polygon([(cx - 2 * S, 6 * S), (cx, 3 * S), (cx + 2 * S, 6 * S), (cx + 1.5 * S, 8.5 * S), (cx - 1.5 * S, 8.5 * S)], fill=(255, 220, 90, 255))
    cx = cell(1) + W * S // 2
    d.line([(cx, 15 * S), (cx, 8 * S)], fill=(90, 60, 50, 255), width=S)
    pts = []
    for k in range(10):
        a = -math.pi / 2 + k * math.pi / 5; r = (4 if k % 2 == 0 else 1.8) * S
        pts.append((cx + math.cos(a) * r, 5 * S + math.sin(a) * r))
    d.polygon(pts, fill=(255, 200, 60, 255)); d.ellipse([cx - S, 4 * S, cx + S, 6 * S], fill=(255, 120, 40, 255))
    cx = cell(2) + W * S // 2
    d.polygon([(cx - 2 * S, 15 * S), (cx + 2 * S, 15 * S), (cx, 3 * S)], fill=(230, 60, 50, 255))
    d.polygon([(cx - 1 * S, 14 * S), (cx + 1 * S, 14 * S), (cx, 6 * S)], fill=(255, 160, 70, 255))
    cx = cell(3)
    for k in range(5):
        x0 = cx + (3 + k * 2.4) * S
        tip = (x0 + (k - 2) * 0.8 * S, (6 + abs(k - 2)) * S)
        d.polygon([(x0 - S, 15 * S), (x0 + S, 15 * S), tip], fill=(70, 50, 50, 255))
        d.ellipse([tip[0] - S, tip[1] - S, tip[0] + S, tip[1] + S], fill=(255, 140, 50, 255))
    small = sheet.resize((W * 4, H), Image.LANCZOS)
    a = np.array(small); a[..., 3] = np.where(a[..., 3] > 110, 255, 0)
    Image.fromarray(a, 'RGBA').save(os.path.join(HERE, 'ember_flowers.png'))

def flame_sheet(name, F=6, W=24, face=False):
    """flames, F frames across of W x W: a field of heat rising from the base, broken by moving
    noise into licking tongues, banded dark red > red > orange > gold > a white-hot heart, a few
    sparks lifting off. face: a living flame's eyes and mouth."""
    S = 4
    N = W * S
    sheet = np.zeros((N, N * F, 4), dtype=np.uint8)
    yy, xx = np.mgrid[0:N, 0:N].astype(float)
    u = (xx - N / 2) / (N / 2)                        # -1..1 across
    v = 1 - yy / N                                    # 0 at the base, 1 at the top
    bands = [(0.12, (150, 20, 20)), (0.3, (225, 50, 25)), (0.5, (255, 120, 30)), (0.7, (255, 200, 70)), (0.86, (255, 245, 200))]
    R = random.Random(5)
    for f in range(F):
        ph = f / F * 2 * math.pi
        sway = 0.12 * math.sin(ph)
        # a teardrop of heat, narrowing as it rises, swaying
        w = 0.75 * (1 - v) ** 0.7 + 0.04
        cu = u - sway * v * v
        heat = 1 - (np.abs(cu) / w) ** 1.6 - 0.95 * v ** 1.4
        # licks: noise that rises with time
        n = (np.sin(cu * 9 + ph * 2 + v * 4) * np.sin(v * 13 - ph * 3 + cu * 3) + 0.6 * np.sin(cu * 17 - v * 21 + ph * 4)) * 0.18
        heat = heat + n * v
        img = np.zeros((N, N, 4), dtype=np.uint8)
        for (t, c) in bands:
            m = heat > t
            img[m, :3] = c; img[m, 3] = 255
        # sparks
        for k in range(4):
            sx = N / 2 + R.uniform(-0.5, 0.5) * N * 0.6
            sy = N * (0.25 - 0.2 * ((f / F + k * 0.27) % 1.0))
            r = S * 0.8
            mm = (xx - sx) ** 2 + (yy - sy) ** 2 < r * r
            img[mm, :3] = (255, 220, 120); img[mm, 3] = 255
        if face:
            for sx in (-1, 1):
                e = ((xx - N / 2 - sx * N * 0.13) / (N * 0.06)) ** 2 + ((yy - N * 0.62) / (N * 0.09)) ** 2 < 1
                img[e, :3] = (40, 16, 24); img[e, 3] = 255
                hl = ((xx - N / 2 - sx * N * 0.13 + N * 0.02) / (N * 0.025)) ** 2 + ((yy - N * 0.58) / (N * 0.03)) ** 2 < 1
                img[hl, :3] = (255, 255, 255)
            mo = ((xx - N / 2) / (N * 0.1)) ** 2 + ((yy - N * 0.76) / (N * 0.05)) ** 2 < 1
            img[mo & (img[..., 3] > 0), :3] = (90, 20, 20)
        sheet[:, f * N:(f + 1) * N] = img
    im = Image.fromarray(sheet, 'RGBA').resize((W * F, W), Image.LANCZOS)
    a = np.array(im); a[..., 3] = np.where(a[..., 3] > 110, 255, 0)
    Image.fromarray(a, 'RGBA').save(os.path.join(HERE, name + '.png'))

def fireball_sheet(name='fireball', F=6, W=24):
    """a fireball, F frames of W x W: a round white-hot core, flames licking outward all the way
    round (stronger to the top, as fire rises), banded gold > orange > red at the ragged edge"""
    S = 4; N = W * S
    sheet = np.zeros((N, N * F, 4), dtype=np.uint8)
    yy, xx = np.mgrid[0:N, 0:N].astype(float)
    u = (xx - N / 2) / (N / 2); v = (yy - N / 2) / (N / 2)
    r = np.sqrt(u * u + v * v); a = np.arctan2(v, u)
    bands = [(0.0, (190, 30, 20)), (0.22, (240, 80, 25)), (0.42, (255, 150, 40)), (0.62, (255, 215, 90)), (0.8, (255, 250, 220))]
    for f in range(F):
        ph = f / F * 2 * math.pi
        # the ragged edge: licks round the rim, longer upward, moving round
        edge = 0.62 + 0.13 * np.sin(a * 7 + ph * 2) + 0.08 * np.sin(a * 11 - ph * 3) + 0.16 * np.clip(-np.sin(a), 0, 1)
        heat = 1 - r / edge
        img = np.zeros((N, N, 4), dtype=np.uint8)
        for (t, c) in bands:
            m = heat > t
            img[m, :3] = c; img[m, 3] = 255
        sheet[:, f * N:(f + 1) * N] = img
    im = Image.fromarray(sheet, 'RGBA').resize((W * F, W), Image.LANCZOS)
    a2 = np.array(im); a2[..., 3] = np.where(a2[..., 3] > 110, 255, 0)
    Image.fromarray(a2, 'RGBA').save(os.path.join(HERE, name + '.png'))

def embers():
    """particles for fire: six round blobs 8x8, colour over a particle's life: white-hot, gold,
    orange, red, dark red, smoke"""
    S = 8; W = 8
    cols = [(255, 250, 220), (255, 215, 90), (255, 140, 40), (230, 60, 25), (140, 24, 20), (70, 56, 62)]
    sheet = Image.new('RGBA', (W * len(cols) * S, W * S), (0, 0, 0, 0)); d = ImageDraw.Draw(sheet)
    for i, c in enumerate(cols):
        cx = i * W * S + W * S // 2; r = W * S * (0.42 if i < 5 else 0.46)
        d.ellipse([cx - r, W * S / 2 - r, cx + r, W * S / 2 + r], fill=c + (255,))
        if i < 4:
            r2 = r * 0.5; c2 = cols[max(0, i - 1)]
            d.ellipse([cx - r2, W * S / 2 - r2, cx + r2, W * S / 2 + r2], fill=c2 + (255,))
    small = sheet.resize((W * len(cols), W), Image.LANCZOS)
    a = np.array(small); a[..., 3] = np.where(a[..., 3] > 100, 255, 0)
    Image.fromarray(a, 'RGBA').save(os.path.join(HERE, 'embers.png'))

def glow():
    """a soft round glow for additive blending: orange fading to black (black adds nothing)"""
    W = 32
    yy, xx = np.mgrid[0:W, 0:W].astype(float)
    r = np.sqrt((xx - W / 2 + 0.5) ** 2 + (yy - W / 2 + 0.5) ** 2) / (W / 2)
    k = np.clip(1 - r, 0, 1) ** 1.8
    img = np.zeros((W, W, 4), dtype=np.uint8)
    img[..., 0] = (255 * k).astype(np.uint8); img[..., 1] = (120 * k).astype(np.uint8); img[..., 2] = (30 * k).astype(np.uint8); img[..., 3] = 255
    Image.fromarray(img, 'RGBA').save(os.path.join(HERE, 'glow.png'))

def magmaw():
    """Magmaw's head, in two meshes built along +y (the game points +y out of its face): the
    skull, a broad wedge with a row of teeth down each side of the snout and across the front;
    and the lower jaw, flatter, with its own teeth. Hinge at the origin."""
    for name, rings, col, col2, sgn in (
        ('magmaw_skull', [(0.0, 0.8, 0.55, 0, 0.3), (0.5, 0.95, 0.6, 0, 0.32), (1.1, 0.8, 0.45, 0, 0.26), (1.6, 0.5, 0.28, 0, 0.18), (1.85, 0.28, 0.16, 0, 0.12)], (168, 46, 38), (120, 30, 30), -1),
        ('magmaw_jaw', [(0.0, 0.7, 0.22, 0, -0.16), (0.6, 0.85, 0.22, 0, -0.16), (1.2, 0.68, 0.16, 0, -0.12), (1.7, 0.36, 0.1, 0, -0.08)], (140, 36, 34), (255, 170, 90), 1)):
        o = Obj()
        loft(o, rings, 'skin', n=12, p=2.2)
        R = random.Random(4)
        for sx in (-1, 1):                               # teeth down each side
            for k in range(5):
                y0 = 0.45 + k * 0.27
                # the ring's half-width there
                rx = np.interp(y0 + 0.13, [r[0] for r in rings], [r[1] for r in rings]) * 0.93
                zc = np.interp(y0 + 0.13, [r[0] for r in rings], [r[4] for r in rings]) + (sgn * -1) * 0.02
                ln = (0.2 + 0.1 * R.random()) * sgn
                a = o.vert((sx * rx, y0, zc)); b = o.vert((sx * rx, y0 + 0.26, zc)); t = o.vert((sx * rx * 0.97, y0 + 0.13, zc + ln))
                o.face('tooth', a, b, t)
        for k in range(3):                               # and across the front
            x0 = -0.24 + k * 0.16; yf = rings[-1][0] - 0.12; zc = rings[-1][4]
            a = o.vert((x0, yf, zc)); b = o.vert((x0 + 0.16, yf, zc)); t = o.vert((x0 + 0.08, yf, zc + 0.24 * sgn))
            o.face('tooth', a, b, t)
        o.write(name, {'skin': col, 'tooth': (255, 244, 220)})

def ember_textures():
    """painted skins for Ember Isles' baddies (64x32 sphere maps, z forward)"""
    HOT, CORE = (255, 140, 40), (255, 225, 130)
    # Cinderbug: a charcoal shell with a network of glowing cracks
    x, y, z = dirs(64, 32)
    n = noise3(x, y, z, 5.0, 61)
    img = np.zeros((32, 64, 3)); img[:] = (52, 44, 50); img[n > 0.15] = (66, 56, 62); img[n < -0.2] = (40, 34, 40)
    c = noise3(x, y, z, 6.0, 62)
    img[np.abs(c) < 0.06] = HOT; img[np.abs(c) < 0.025] = CORE
    save(img, 'cinder_shell.png')
    x, y, z = dirs(64, 32)
    img = np.zeros((32, 64, 3)); img[:] = (34, 28, 34)
    eyes(img, x, y, z, 0.36, 0.15, 0.24, 0.28, pupil=(140, 30, 10), white=(255, 190, 80))
    save(img, 'cinder_head.png')
    # Spitter: red salamander skin, gold spots, a pale belly
    x, y, z = dirs(64, 32)
    img = np.zeros((32, 64, 3)); img[:] = (222, 64, 52)
    img[y < -0.35] = (255, 176, 100)
    for k in range(14):
        a = k * 2.399; yy_ = 0.6 - k * 0.07
        img[ang(x, y, z, (math.cos(a) * math.sqrt(max(0, 1 - yy_ * yy_)), yy_, math.sin(a) * math.sqrt(max(0, 1 - yy_ * yy_)))) < 0.2] = (255, 206, 70)
    save(img, 'spitter_skin.png')
    x, y, z = dirs(64, 32)
    img = np.zeros((32, 64, 3)); img[:] = (222, 64, 52)
    img[y < -0.4] = (255, 176, 100)
    eyes(img, x, y, z, 0.32, 0.3, 0.22, 0.26)
    img[(z > 0.2) & (np.abs(y + 0.18) < 0.035) & (np.abs(x) < 0.55)] = (90, 20, 26)     # a wide grin
    for sx in (-1, 1): img[(np.sqrt(((x - sx * 0.6) / 0.11) ** 2 + ((y + 0.05) / 0.08) ** 2) < 1) & (z > 0)] = (255, 130, 110)
    save(img, 'spitter_head.png')
    # Fizzle: a lump of coal, glowing seams, an angry face
    x, y, z = dirs(64, 32)
    n = noise3(x, y, z, 4.0, 71)
    img = np.zeros((32, 64, 3)); img[:] = (44, 40, 48); img[n > 0.2] = (60, 56, 64); img[n < -0.25] = (30, 28, 34)
    c = noise3(x, y, z, 5.0, 72)
    img[(np.abs(c) < 0.035) & (z < 0.3)] = HOT
    eyes(img, x, y, z, 0.3, 0.12, 0.2, 0.22)
    for sx in (-1, 1):                                    # cross brows
        img[(z > 0) & (np.abs((y - 0.42) + sx * (x - sx * 0.3) * 0.5) < 0.05) & (np.abs(x - sx * 0.3) < 0.22)] = (20, 18, 22)
    img[(z > 0.3) & (np.abs(y + 0.22) < 0.03) & (np.abs(x) < 0.28)] = (20, 18, 22)
    save(img, 'coal.png')
    # crust: dark plates over glowing cracks (magma boulders, the Magmite's rock)
    x, y, z = dirs(64, 32)
    c = noise3(x, y, z, 7.0, 81)
    img = np.zeros((32, 64, 3)); img[:] = (50, 40, 46)
    img[noise3(x, y, z, 3.0, 82) > 0.2] = (64, 52, 58)
    img[np.abs(c) < 0.07] = HOT; img[np.abs(c) < 0.03] = CORE
    save(img, 'crust.png')

def smoke():
    """a soft grey puff of smoke (billboard)"""
    S = 8; W = 16
    im = Image.new('RGBA', (W * S, W * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    for (cx, cy, r, c) in ((64, 74, 40, (58, 46, 58)), (44, 60, 28, (78, 62, 74)), (82, 54, 30, (92, 74, 84)), (60, 44, 26, (112, 92, 100))):
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=c + (255,))
    small = im.resize((W, W), Image.LANCZOS)
    a = np.array(small); a[..., 3] = np.where(a[..., 3] > 100, 255, 0)
    Image.fromarray(a, 'RGBA').save(os.path.join(HERE, 'smoke.png'))

def volcano(name, rock, rock2, rim, glow):
    """a volcano (Ember Isles' launcher): a cone with flared, concave slopes and ridges, a ragged
    crater rim, a glowing throat; and rivers of lava poured down it: ribbons lying on the slope
    from notches in the rim, winding, widening, cooling from gold through orange to red, each
    ending in a pool at the foot. Origin at its foot, 2.7 tall."""
    o = Obj()
    R = random.Random(17)
    N = 16
    prof = [(0.0, 2.45), (0.3, 2.05), (0.75, 1.6), (1.3, 1.22), (1.9, 0.95), (2.4, 0.8), (2.65, 0.74)]
    def rad(y):                                   # the slope's radius at height y
        ys = [q[0] for q in prof]; rs = [q[1] for q in prof]
        return float(np.interp(y, ys, rs))
    ridge = [1 + 0.09 * math.sin(k * 2.4) + 0.05 * (R.random() - 0.5) for k in range(N)]
    rings = []
    for (yy, rr) in prof:
        top = yy > 2.6
        rings.append([o.vert((math.cos(2 * math.pi * k / N) * rr * ridge[k], yy + (0.12 * (R.random() - 0.5) if top else 0),
                              math.sin(2 * math.pi * k / N) * rr * ridge[k])) for k in range(N)])
    inner = [[o.vert((math.cos(2 * math.pi * k / N) * rr, yy, math.sin(2 * math.pi * k / N) * rr)) for k in range(N)] for (yy, rr) in ((2.5, 0.56), (2.2, 0.36))]
    for i in range(len(rings) - 1):
        for k in range(N):
            k2 = (k + 1) % N
            o.face('rock' if (k + i) % 3 else 'rock2', rings[i][k], rings[i][k2], rings[i + 1][k2], rings[i + 1][k])
    for k in range(N):
        k2 = (k + 1) % N
        o.face('rim', rings[-1][k], rings[-1][k2], inner[0][k2], inner[0][k])
        o.face('hot1', inner[0][k], inner[0][k2], inner[1][k2], inner[1][k])
    c = o.vert((0, 2.15, 0))
    for k in range(N): o.face('hot0', inner[1][k], inner[1][(k + 1) % N], c)
    # the lava rivers
    for (a0, wind, seed) in ((0.5, 0.5, 1), (2.7, -0.4, 2), (4.6, 0.35, 3)):
        segs = 9; left = []; right = []
        for q in range(segs + 1):
            u = q / segs
            y = 2.62 - 2.6 * u
            a = a0 + wind * math.sin(u * 3.3 + seed) * (0.3 + 0.5 * u)
            w = (0.09 + 0.16 * u) / max(0.4, rad(y))            # half-width, as an angle
            rr = rad(y) * 1.035 + 0.02
            left.append(o.vert((math.cos(a - w) * rr, y, math.sin(a - w) * rr)))
            right.append(o.vert((math.cos(a + w) * rr, y, math.sin(a + w) * rr)))
        for q in range(segs):
            m = 'hot0' if q < 2 else 'hot1' if q < 5 else 'hot2'
            o.face(m, left[q], right[q], right[q + 1], left[q + 1])
        # the pool at the foot
        af = a0 + wind * math.sin(3.3 + seed) * 0.8
        cx, cz = math.cos(af) * 2.75, math.sin(af) * 2.75
        pc = o.vert((cx, 0.06, cz)); pr = []
        for k in range(8):
            b = 2 * math.pi * k / 8
            pr.append(o.vert((cx + math.cos(b) * 0.55, 0.05, cz + math.sin(b) * 0.42)))
        for k in range(8): o.face('hot2' if k % 2 else 'hot1', pc, pr[k], pr[(k + 1) % 8])
    o.write(name, {'rock': rock, 'rock2': rock2, 'rim': rim, 'hot0': (255, 225, 70), 'hot1': (255, 140, 30), 'hot2': (255, 70, 24)})

def magma_rock(name, seed, rock, rock2, magma, stretch=(1.0, 1.0, 1.0)):
    """a lumpy boulder split by glowing magma: a jittered icosphere, faces along a few crack
    bands glowing (hot colours: the game leaves them unshaded). Base at the origin."""
    R = random.Random(seed)
    t = (1 + 5 ** 0.5) / 2
    V = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t), (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
    F = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8),
         (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
    V = [tuple(c / math.sqrt(sum(x * x for x in v)) for c in v) for v in V]
    mids = {}
    def mid(a, b):
        k = (min(a, b), max(a, b))
        if k not in mids:
            m = [(V[a][i] + V[b][i]) / 2 for i in range(3)]; l = math.sqrt(sum(x * x for x in m))
            V.append(tuple(x / l for x in m)); mids[k] = len(V) - 1
        return mids[k]
    F2 = []
    for (a, b, c) in F:
        ab, bc, ca = mid(a, b), mid(b, c), mid(c, a)
        F2 += [(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)]
    o = Obj()
    ids = []
    for v in V:
        j = 0.82 + 0.3 * R.random()
        x, y, z = v[0] * j * stretch[0], v[1] * j * stretch[1], v[2] * j * stretch[2]
        ids.append(o.vert((x * 0.5, max(-0.1, y * 0.5 + 0.38 * stretch[1]), z * 0.5)))
    cracks = [(R.uniform(-1, 1), R.uniform(-1, 1), R.uniform(-1, 1)) for _ in range(3)]
    for (a, b, c) in F2:
        cx = [(V[a][i] + V[b][i] + V[c][i]) / 3 for i in range(3)]
        hot = any(abs(sum(cx[i] * n[i] for i in range(3))) / math.sqrt(sum(x * x for x in n)) < 0.09 for n in cracks)
        o.face('magma' if hot else ('rock' if R.random() < 0.6 else 'rock2'), ids[a], ids[b], ids[c])
    o.write(name, {'rock': rock, 'rock2': rock2, 'magma': magma})

def basalt(name, col, col2, top):
    """a cluster of basalt columns: six-sided, of different heights"""
    o = Obj()
    for (cx, cz, hh, rr) in ((0, 0, 1.6, 0.26), (0.42, 0.12, 1.1, 0.24), (-0.36, 0.22, 1.3, 0.23), (0.1, -0.42, 0.8, 0.25), (-0.3, -0.3, 0.55, 0.22)):
        bot = [o.vert((cx + math.cos(k * math.pi / 3) * rr, 0, cz + math.sin(k * math.pi / 3) * rr)) for k in range(6)]
        tp = [o.vert((cx + math.cos(k * math.pi / 3) * rr, hh, cz + math.sin(k * math.pi / 3) * rr)) for k in range(6)]
        for k in range(6):
            o.face('a' if k % 2 else 'b', bot[k], bot[(k + 1) % 6], tp[(k + 1) % 6], tp[k])
        c = o.vert((cx, hh + 0.02, cz))
        for k in range(6): o.face('top', tp[k], tp[(k + 1) % 6], c)
    o.write(name, {'a': col, 'b': col2, 'top': top})

def cloud():
    S = 8; W, H = 48, 24
    im = Image.new('RGBA', (W * S, H * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    for (cx, cy, r) in ((14, 15, 8), (24, 11, 10), (35, 15, 8), (20, 17, 7), (30, 17, 7)):
        d.ellipse([(cx - r) * S, (cy - r) * S, (cx + r) * S, (cy + r) * S], fill=(236, 242, 255, 255))
    for (cx, cy, r) in ((22, 9, 7), (32, 12, 5), (14, 13, 5)):
        d.ellipse([(cx - r) * S, (cy - r) * S, (cx + r) * S, (cy + r) * S], fill=(255, 255, 255, 255))
    small = im.resize((W, H), Image.LANCZOS)
    a = np.array(small); a[..., 3] = np.where(a[..., 3] > 100, 255, 0)
    Image.fromarray(a, 'RGBA').save(os.path.join(HERE, 'cloud.png'))

def coin():
    # a spinning gold coin: 8 frames of 16x16 across, the face narrowing as it turns
    F = 8; W = 16; S = 8
    sheet = Image.new('RGBA', (W * F, W), (0, 0, 0, 0))
    for f in range(F):
        a = f * math.pi / F                       # half a turn: the coin is the same from both sides
        cx = abs(math.cos(a)); edge = math.sin(a)
        im = Image.new('RGBA', (W * S, W * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        R = W * S / 2 - 4; c = W * S / 2
        hw = max(R * cx, S * 1.2)
        # the rim (seen edge-on as a thick bar)
        th = S * 1.6 * edge
        d.ellipse([c - hw - th / 2, c - R, c + hw + th / 2, c + R], fill=(176, 104, 26, 255))
        d.ellipse([c - hw + th / 2 - S * 0.2, c - R, c + hw + th / 2, c + R], fill=(222, 150, 36, 255))
        # the face
        fw = hw * 0.98
        d.ellipse([c - fw + th / 2, c - R + 2, c + fw + th / 2, c + R - 2], fill=(255, 206, 58, 255))
        fi = fw * 0.72
        d.ellipse([c - fi + th / 2, c - R * 0.72, c + fi + th / 2, c + R * 0.72], fill=(246, 178, 40, 255))
        # a star on the face
        if cx > 0.3:
            pts = []
            for k in range(10):
                ang = -math.pi / 2 + k * math.pi / 5
                rr = R * (0.5 if k % 2 == 0 else 0.22)
                pts.append((c + th / 2 + math.cos(ang) * rr * cx, c + math.sin(ang) * rr))
            d.polygon(pts, fill=(255, 238, 140, 255))
        # a shine along the upper left
        if cx > 0.2:
            d.ellipse([c - fw * 0.75 + th / 2, c - R * 0.82, c - fw * 0.25 + th / 2, c - R * 0.3], fill=(255, 252, 220, 255))
        small = im.resize((W, W), Image.LANCZOS)
        sheet.paste(small, (f * W, 0))
    a = np.array(sheet); a[..., 3] = np.where(a[..., 3] > 110, 255, 0)
    Image.fromarray(a, 'RGBA').save(os.path.join(HERE, 'coin.png'))

def sparkle():
    S = 8; W = 8
    im = Image.new('RGBA', (W * S, W * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    c = W * S / 2
    pts = []
    for k in range(8):
        a = -math.pi / 2 + k * math.pi / 4
        r = (W * S / 2 - 2) if k % 2 == 0 else W * S / 7
        pts.append((c + math.cos(a) * r, c + math.sin(a) * r))
    d.polygon(pts, fill=(255, 244, 170, 255))
    d.ellipse([c - 6, c - 6, c + 6, c + 6], fill=(255, 255, 255, 255))
    small = im.resize((W, W), Image.LANCZOS)
    a = np.array(small); a[..., 3] = np.where(a[..., 3] > 90, 255, 0)
    Image.fromarray(a, 'RGBA').save(os.path.join(HERE, 'sparkle.png'))

# ---------------------------------------------------------------- meshes
class Obj:
    def __init__(s): s.v = []; s.f = []
    def vert(s, p): s.v.append(p); return len(s.v)
    def face(s, mtl, *ids): s.f.append((mtl, ids))
    def write(s, name, mtls):
        with open(os.path.join(HERE, name + '.mtl'), 'w') as f:
            for k, c in mtls.items(): f.write('newmtl %s\nKd %.3f %.3f %.3f\n\n' % (k, c[0] / 255, c[1] / 255, c[2] / 255))
        with open(os.path.join(HERE, name + '.obj'), 'w') as f:
            f.write('# Nova %s\nmtllib %s.mtl\n' % (name, name))
            for p in s.v: f.write('v %.4f %.4f %.4f\n' % p)
            cur = None
            for m, ids in s.f:
                if m != cur: f.write('usemtl %s\n' % m); cur = m
                f.write('f ' + ' '.join(str(i) for i in ids) + '\n')

def ear():
    """a fox ear: a flattened pyramid, orange, the inner face pink, a dark tip; tip at +y"""
    o = Obj()
    base = [o.vert((-0.11, 0, 0.03)), o.vert((0.11, 0, 0.03)), o.vert((0, 0, -0.06))]
    mid = [o.vert((-0.06, 0.16, 0.02)), o.vert((0.06, 0.16, 0.02)), o.vert((0, 0.16, -0.03))]
    tip = o.vert((0, 0.26, 0.0))
    o.face('fur', base[0], base[2], mid[2], mid[0]); o.face('fur', base[2], base[1], mid[1], mid[2])
    o.face('inner', base[1], base[0], mid[0], mid[1])
    o.face('tip', mid[0], mid[2], tip); o.face('tip', mid[2], mid[1], tip); o.face('tip', mid[1], mid[0], tip)
    o.write('ear', {'fur': FUR, 'inner': (255, 190, 175), 'tip': SOCK})

def scarf():
    """the scarf: a ring round the neck (radius 0.21) and a ribbon trailing back"""
    o = Obj()
    N = 10
    ring = []
    for k in range(N):
        a = 2 * math.pi * k / N
        ring.append((o.vert((math.cos(a) * 0.21, -0.04, math.sin(a) * 0.21)), o.vert((math.cos(a) * 0.23, 0.05, math.sin(a) * 0.23))))
    for k in range(N):
        a0, a1 = ring[k], ring[(k + 1) % N]
        o.face('scarf', a1[0], a1[1], a0[1], a0[0]); o.face('scarf', a0[0], a0[1], a1[1], a1[0])   # both sides: a thin band
    # the knot at the back and the comet ribbon streaming out behind (-z) and up
    pts = [(0.0, 0.0, -0.22), (0.05, 0.05, -0.38), (0.1, 0.14, -0.55), (0.12, 0.26, -0.72), (0.1, 0.38, -0.86)]
    wid = [0.09, 0.1, 0.11, 0.1, 0.07]
    prev = None
    for i, (p, wd) in enumerate(zip(pts, wid)):
        a = o.vert((p[0] - wd, p[1], p[2])); b = o.vert((p[0] + wd, p[1], p[2]))
        if prev:
            m = 'scarf' if i < 3 else 'scarf2'
            o.face(m, prev[0], prev[1], b, a); o.face(m, a, b, prev[1], prev[0])
        prev = (a, b)
    o.write('scarf', {'scarf': (110, 180, 255), 'scarf2': (180, 220, 255)})   # bright: mesh light is darker than the spheres'

def trunk():
    o = Obj()
    N = 6; vs = []
    for k in range(N):
        a = 2 * math.pi * k / N
        vs.append((o.vert((math.cos(a) * 0.1, 0, math.sin(a) * 0.1)), o.vert((math.cos(a) * 0.07, 0.9, math.sin(a) * 0.07))))
    for k in range(N):
        a0, a1 = vs[k], vs[(k + 1) % N]
        o.face('bark', a0[0], a0[1], a1[1], a1[0])
    o.write('trunk', {'bark': (150, 100, 70)})

def tulip():
    """the launcher, first idea: a giant spring tulip. A curled stem, two leaves,
    a big cup of six petals open at the top; stand in it and it flings you"""
    o = Obj()
    N = 6
    st = []
    for k in range(N):
        a = 2 * math.pi * k / N
        st.append((o.vert((math.cos(a) * 0.09, 0, math.sin(a) * 0.09)), o.vert((math.cos(a) * 0.09, 1.0, math.sin(a) * 0.09))))
    for k in range(N):
        a0, a1 = st[k], st[(k + 1) % N]
        o.face('stem', a0[0], a0[1], a1[1], a1[0])
    for sx in (-1, 1):
        a = o.vert((0, 0.05, 0)); b = o.vert((sx * 0.55, 0.55, 0.12)); c = o.vert((sx * 0.25, 0.3, -0.1))
        o.face('leaf', a, b, c); o.face('leaf', a, c, b)
    # the cup: six petals from a ring at y 1.0 out to y 1.8
    for k in range(N):
        a0 = 2 * math.pi * k / N; a1 = 2 * math.pi * (k + 1) / N; am = (a0 + a1) / 2
        b0 = o.vert((math.cos(a0) * 0.18, 1.0, math.sin(a0) * 0.18)); b1 = o.vert((math.cos(a1) * 0.18, 1.0, math.sin(a1) * 0.18))
        m0 = o.vert((math.cos(a0) * 0.55, 1.45, math.sin(a0) * 0.55)); m1 = o.vert((math.cos(a1) * 0.55, 1.45, math.sin(a1) * 0.55))
        t = o.vert((math.cos(am) * 0.62, 1.95, math.sin(am) * 0.62))
        mat = 'petal' if k % 2 else 'petal2'
        for f in ((b0, b1, m1, m0), (m0, m1, t)):
            o.face(mat, *f); o.face(mat, *reversed(f))
    # a bright centre inside the cup
    cv = [o.vert((math.cos(2 * math.pi * k / N) * 0.17, 1.02, math.sin(2 * math.pi * k / N) * 0.17)) for k in range(N)]
    for k in range(1, N - 1): o.face('centre', cv[0], cv[k + 1], cv[k])
    o.write('tulip', {'stem': (120, 200, 130), 'leaf': (150, 220, 150), 'petal': (250, 160, 200), 'petal2': (255, 200, 226), 'centre': (255, 236, 150)})

def stem(name, h, r, col, bend=0.0):
    """a plain stem (a launcher's stalk): a 6-sided tube, gently bent"""
    o = Obj()
    N = 6; rings = []
    for k in range(4):
        t = k / 3.0; y = h * t; x = bend * t * t
        rr = r * (1.0 - 0.25 * t)
        rings.append([o.vert((x + math.cos(2 * math.pi * i / N) * rr, y, math.sin(2 * math.pi * i / N) * rr)) for i in range(N)])
    for k in range(3):
        for i in range(N):
            j = (i + 1) % N
            o.face('stem', rings[k][i], rings[k + 1][i], rings[k + 1][j], rings[k][j])
    o.write(name, {'stem': col})

def toadstool():
    """the launcher's stalk: a fly agaric's. White, a little bellied, a frilled skirt
    hanging two-thirds up; the cap (red, white warts) and the bulb at the foot are
    drawn by the game. Origin at the foot, the cap sits on top at 1.0 m"""
    o = Obj()
    N = 10
    def ring(y, r):
        return [o.vert((math.cos(2 * math.pi * k / N) * r, y, math.sin(2 * math.pi * k / N) * r)) for k in range(N)]
    def band(a, b, m):
        for k in range(N):
            k2 = (k + 1) % N
            o.face(m, a[k], b[k], b[k2], a[k2])
    st = [ring(0.0, 0.3), ring(0.45, 0.25), ring(1.02, 0.22)]
    for k in range(2): band(st[k], st[k + 1], 'stalk')
    # the skirt: a frill hanging down and out from just under the cap
    sk0, sk1 = ring(0.82, 0.23), ring(0.62, 0.38)
    band(sk0, sk1, 'skirt'); band(sk1, sk0, 'skirt')
    o.write('toadstool', {'stalk': (250, 248, 240), 'skirt': (244, 240, 230)})

def trap_jaw(name, outer, inner, lip, tooth, teeth=13, nub=False):
    """one half of Queen Bloomjaw's trap: a dome shell hinged at the back (origin), reaching
    forward along +z (1.0 long, 0.9 wide, 0.36 deep), opening downward. The outside, a lighter
    inside, a lip round the rim and teeth hanging from it (long spikes, or soft nubs). The game
    draws it twice: as the upper jaw, and mirrored as the lower."""
    o = Obj()
    L, W, H = 1.0, 0.9, 0.36
    NT, NP = 4, 14                                  # rings from the crown to the rim; steps round
    def pt(th, ph, k):                              # th 0 crown .. pi/2 rim; ph round (0 = front)
        return (math.sin(th) * math.sin(ph) * W / 2 * k, math.cos(th) * H * k, L / 2 + math.sin(th) * math.cos(ph) * L / 2 * k)
    for mat, k, flip in ((outer and 'out', 1.0, False), ('in', 0.93, True)):
        top = o.vert(pt(0, 0, k)); rings = []
        for i in range(1, NT + 1):
            th = (math.pi / 2) * i / NT
            rings.append([o.vert(pt(th, 2 * math.pi * j / NP, k)) for j in range(NP)])
        for j in range(NP):
            j2 = (j + 1) % NP
            o.face(mat, *((top, rings[0][j2], rings[0][j]) if not flip else (top, rings[0][j], rings[0][j2])))
            for i in range(NT - 1):
                q = (rings[i][j], rings[i][j2], rings[i + 1][j2], rings[i + 1][j])
                o.face(mat, *(q if flip else q[::-1]))
        if mat == 'out': rim_out = rings[-1]
        else: rim_in = rings[-1]
    for j in range(NP):                             # the lip joining outside to inside
        j2 = (j + 1) % NP
        o.face('lip', rim_out[j], rim_out[j2], rim_in[j2], rim_in[j])
    # teeth round the front of the rim (not across the hinge at the back)
    for t in range(teeth):
        ph = -2.2 + 4.4 * (t + 0.5) / teeth
        a = pt(math.pi / 2, ph - 0.11, 0.97); b = pt(math.pi / 2, ph + 0.11, 0.97); c = pt(math.pi / 2, ph, 0.9)
        tip = (c[0], -0.17 if not nub else -0.07, c[2])
        if nub:
            m = pt(math.pi / 2, ph, 0.95)
            o.face('tooth', o.vert(a), o.vert(b), o.vert((m[0], -0.08, m[2])))
        else:
            o.face('tooth', o.vert(a), o.vert(b), o.vert(tip))
    o.write(name, {'out': outer, 'in': inner, 'lip': lip, 'tooth': tooth})

def trap_leaf(name, col, col2):
    """a big rosette leaf for the boss's foot: a long blade, folded at the midrib, rising then
    arching over to the tip. Base at the origin, reaching along +z."""
    o = Obj()
    N = 9; Lz = 1.7
    mid, left, right = [], [], []
    for i in range(N + 1):
        t = i / N
        z = Lz * t; y = 0.55 * math.sin(t * math.pi * 0.8) - 0.2 * t * t
        w = 0.32 * math.sin(math.pi * min(1, t * 1.05)) ** 0.7
        mid.append(o.vert((0, y + 0.03, z)))
        left.append(o.vert((-w, y - 0.07 * w / 0.32, z))); right.append(o.vert((w, y - 0.07 * w / 0.32, z)))
    for i in range(N):
        o.face('leaf', mid[i], mid[i + 1], left[i + 1], left[i])
        o.face('leaf2', mid[i], right[i], right[i + 1], mid[i + 1])
    o.write(name, {'leaf': col, 'leaf2': col2})

def crystal(name, col, col2, col3):
    """an ice crystal: a six-sided prism, a little tapered, coming to a point; faces in three
    tones so it catches the light like cut ice. Base at the origin, 1.0 tall"""
    o = Obj()
    N = 6
    b = [o.vert((math.cos(2 * math.pi * k / N) * 0.16, 0.0, math.sin(2 * math.pi * k / N) * 0.16)) for k in range(N)]
    t = [o.vert((math.cos(2 * math.pi * k / N) * 0.13, 0.72, math.sin(2 * math.pi * k / N) * 0.13)) for k in range(N)]
    tip = o.vert((0, 1.0, 0))
    for k in range(N):
        k2 = (k + 1) % N
        m = ('a', 'b', 'c')[k % 3]
        o.face(m, b[k], t[k], t[k2], b[k2])
        o.face(('c', 'a', 'b')[k % 3], t[k], tip, t[k2])
    o.write(name, {'a': col, 'b': col2, 'c': col3})

def loft(o, rings, mat, n=12, p=2.6, cap_lo=True, cap_hi=True, lo=None, hi=None):
    """a body made of cross-sections: rings (y, rx, rz, x0, z0), each a rounded-box (superellipse)
    loop in the XZ plane; joined into bands, capped at the ends"""
    loops = []
    for (y, rx, rz, x0, z0) in rings:
        L = []
        for k in range(n):
            a = 2 * math.pi * k / n
            c, sn = math.cos(a), math.sin(a)
            ex = abs(c) ** (2 / p) * (1 if c >= 0 else -1); ez = abs(sn) ** (2 / p) * (1 if sn >= 0 else -1)
            L.append(o.vert((x0 + rx * ex, y, z0 + rz * ez)))
        loops.append(L)
    for i in range(len(loops) - 1):
        for k in range(n):
            k2 = (k + 1) % n
            o.face(mat, loops[i][k], loops[i][k2], loops[i + 1][k2], loops[i + 1][k])
    if cap_lo:
        y, rx, rz, x0, z0 = rings[0]; c = o.vert((x0, y if lo is None else lo, z0))
        for k in range(n): o.face(mat, c, loops[0][(k + 1) % n], loops[0][k])
    if cap_hi:
        y, rx, rz, x0, z0 = rings[-1]; c = o.vert((x0, y if hi is None else hi, z0))
        for k in range(n): o.face(mat, c, loops[-1][k], loops[-1][(k + 1) % n])

def snow_monster():
    """Frost Drift's boss: a hulking snow brute. Origin between its feet, facing +z, about 3.6 m
    tall: a great rounded hunched body, a small head low at the front, short thick legs. The body
    and legs are two meshes (a mesh holds at most 256 points); the arms (snowmon_arm) are separate
    so the game can swing them; the ice spikes are placed by the game."""
    o = Obj()
    # the body: a lumpy, hunched mass leaning forward, the head sunk into its shoulders
    R3 = random.Random(5)
    rings = []
    for (y, rx, rz) in ((0.95, 0.75, 0.66), (1.35, 1.0, 0.86), (1.8, 1.18, 0.98), (2.25, 1.3, 1.02), (2.6, 1.26, 0.98),
                        (2.88, 1.08, 0.88), (3.08, 0.8, 0.7), (3.2, 0.45, 0.42)):
        lean = (y - 0.95) * 0.42                  # forward over the top
        rings.append((y, rx * (0.95 + 0.1 * R3.random()), rz * (0.95 + 0.1 * R3.random()), 0, -0.15 + lean))
    loft(o, rings, 'snow', n=16, p=2.0, lo=0.85, hi=3.26)
    # the belly
    loft(o, [(1.2, 0.62, 0.36, 0, 0.6), (1.65, 0.76, 0.44, 0, 0.82), (2.1, 0.74, 0.42, 0, 1.02)], 'belly', n=10, p=2.0)
    # the brow: a heavy ledge out over the muzzle, where the eyes glint
    loft(o, [(2.96, 0.62, 0.16, 0, 1.36), (3.1, 0.66, 0.2, 0, 1.3)], 'snow2', n=8, p=2.6)
    o.write('snow_monster', {'snow': (240, 244, 255), 'belly': (214, 228, 252), 'snow2': (226, 228, 250)})
    lg = Obj()
    for sx in (-1, 1):
        loft(lg, [(0.02, 0.55, 0.62, sx * 0.72, 0.15), (0.32, 0.5, 0.52, sx * 0.72, 0.08), (0.7, 0.46, 0.48, sx * 0.64, -0.05), (1.05, 0.46, 0.5, sx * 0.52, -0.1)],
             'snow2', n=10, p=2.0, lo=0.0)
    lg.write('snowmon_legs', {'snow2': (226, 228, 250)})
    # the jaws: a wide shell hinged at the back (origin), reaching forward +z, opening downward:
    # snow outside, a dark cave inside, a ragged row of icicle teeth round the rim, fangs at the
    # corners. The game draws it as the upper jaw, and mirrored as the lower.
    j = Obj()
    L, W, H = 0.8, 1.15, 0.34
    NT, NP = 3, 16
    def pt(th, ph, k):
        return (math.sin(th) * math.sin(ph) * W / 2 * k, math.cos(th) * H * k, L / 2 + math.sin(th) * math.cos(ph) * L / 2 * k)
    rims = {}
    for mat, k, flip in (('out', 1.0, False), ('cave', 0.9, True)):
        top = j.vert(pt(0, 0, k)); rings = []
        for i in range(1, NT + 1):
            rings.append([j.vert(pt((math.pi / 2) * i / NT, 2 * math.pi * q / NP, k)) for q in range(NP)])
        for q in range(NP):
            q2 = (q + 1) % NP
            j.face(mat, *((top, rings[0][q2], rings[0][q]) if not flip else (top, rings[0][q], rings[0][q2])))
            for i in range(NT - 1):
                f4 = (rings[i][q], rings[i][q2], rings[i + 1][q2], rings[i + 1][q])
                j.face(mat, *(f4 if flip else f4[::-1]))
        rims[mat] = rings[-1]
    for q in range(NP):
        q2 = (q + 1) % NP
        j.face('lip', rims['out'][q], rims['out'][q2], rims['cave'][q2], rims['cave'][q])
    R = random.Random(7)
    nt = 11
    sp_ = 4.7 / nt
    for t in range(nt):
        ph = -2.35 + sp_ * (t + 0.5)
        corner = abs(ph) > 1.6
        ln = (0.36 if corner else 0.14 + 0.1 * R.random()) * (1.25 if t % 3 == 1 else 1)
        wd = sp_ * 0.5                                    # broad triangles, edge to edge: a saw of teeth
        a = pt(math.pi / 2, ph - wd, 0.95); b = pt(math.pi / 2, ph + wd, 0.95); c = pt(math.pi / 2, ph, 0.88)
        tip = (c[0] * 0.95, -ln, c[2] * 0.97)
        back = (c[0] * 0.9, 0, c[2] * 0.9)
        va, vb, vt, vk = j.vert(a), j.vert(b), j.vert(tip), j.vert(back)
        j.face('tooth', va, vb, vt); j.face('tooth2', vb, vk, vt); j.face('tooth2', vk, va, vt)
    j.write('snowmon_jaw', {'out': (238, 242, 255), 'cave': (44, 26, 78), 'lip': (120, 100, 170), 'tooth': (236, 248, 255), 'tooth2': (176, 214, 250)})
    # the maw: a great funnel pushing out of the face (built along +y, which the game points
    # forward and a little down): snow outside, a rolled lip, and inside a dark throat; ragged
    # icicle teeth all round the inside of the lip, longest at the top and the corners.
    mz = Obj()
    R4 = random.Random(23)
    NZ = 16
    def ring_(y, w, h, jit=0.0):
        return [mz.vert((math.cos(2 * math.pi * k / NZ) * w * (1 + jit * (R4.random() - 0.5)), y, math.sin(2 * math.pi * k / NZ) * h * (1 + jit * (R4.random() - 0.5)))) for k in range(NZ)]
    def band_(a, b, m):
        for k in range(NZ):
            k2 = (k + 1) % NZ
            mz.face(m, a[k], a[k2], b[k2], b[k])
    r0 = ring_(-0.1, 0.5, 0.42); r1 = ring_(0.25, 0.6, 0.52); r2 = ring_(0.5, 0.74, 0.66, 0.12)
    r3 = ring_(0.56, 0.62, 0.54, 0.1); r4 = ring_(0.3, 0.5, 0.42); r5 = ring_(0.0, 0.34, 0.28)
    band_(r0, r1, 'snow'); band_(r1, r2, 'snow'); band_(r2, r3, 'lip'); band_(r3, r4, 'cave'); band_(r4, r5, 'deep')
    back_ = mz.vert((0, -0.15, 0))
    for k in range(NZ): mz.face('deep', r5[k], r5[(k + 1) % NZ], back_)
    for k in range(NZ):                              # teeth from the inner lip, pointing into the throat
        a = 2 * math.pi * (k + 0.5) / NZ
        c, sn = math.cos(a), math.sin(a)
        top = sn > 0.3; corner = abs(c) > 0.8
        ln = (0.34 if corner else 0.22 + 0.14 * R4.random()) * (1.3 if top else 0.9)
        p0, p1 = r3[k], r3[(k + 1) % NZ]
        tip = mz.vert((c * 0.62 * (1 - ln * 1.1), 0.5 - ln * 0.35, sn * 0.54 * (1 - ln * 1.1)))
        mz.face('tooth', p0, p1, tip)
        bk = mz.vert((c * 0.56, 0.42, sn * 0.48))
        mz.face('tooth2', p1, bk, tip); mz.face('tooth2', bk, p0, tip)
    mz.write('snowmon_maw', {'snow': (236, 240, 255), 'lip': (200, 206, 246), 'cave': (60, 34, 104), 'deep': (18, 8, 40),
                             'tooth': (242, 252, 255), 'tooth2': (150, 210, 250)})
    # the mouth, carved into the face like a jack-o'-lantern's: a wide grin, corners swept up, the
    # lower edge a deep curve, jagged icicle teeth notched in from both edges. Two meshes in the
    # face's plane (x across, y up, wrapped back round the face in z), origin at the mouth's
    # middle: the upper lip with its teeth, and the jaw (its teeth, and the dark inside reaching
    # up behind the lip) which the game drops to open the mouth.
    HW = 0.72
    def wz(x): return -0.4 * (x / HW) ** 2               # wrapped round the face
    def top_y(x): return 0.1 + 0.05 * math.cos(math.pi * x / (2 * HW)) + 0.1 * (x / HW) ** 4
    def bot_y(x): return 0.14 - 0.5 * max(0.0, math.cos(math.pi * x / (2 * HW))) ** 0.7
    NX = 14
    xs = [-HW + 2 * HW * i / NX for i in range(NX + 1)]
    up = Obj()
    for i in range(NX):                                   # a sliver of dark under the lip
        x0, x1 = xs[i], xs[i + 1]
        a = up.vert((x0, top_y(x0), wz(x0) + 0.01)); b = up.vert((x1, top_y(x1), wz(x1) + 0.01))
        dd = 0.36 * max(0.0, math.cos(math.pi * (x0 + x1) / 2 / (2 * HW))) + 0.04     # deep enough to stay dark behind the teeth when the jaw drops
        c = up.vert((x1, top_y(x1) - dd, wz(x1) + 0.005)); d = up.vert((x0, top_y(x0) - dd, wz(x0) + 0.005))
        up.face('dark', a, b, c, d)
        # the lip: a lumpy band of snow above the edge
        e = up.vert((x0, top_y(x0) + 0.12, wz(x0) - 0.02)); f = up.vert((x1, top_y(x1) + 0.12, wz(x1) - 0.02))
        up.face('lip', e, f, b, a)
    R5 = random.Random(3)
    def teeth(o, x0, x1, n, edge, sgn, lens):
        """a row of teeth edge to edge along a lip from x0 to x1, their roots sunk into the gum
        (so no dark shows round them), tips pointing into the mouth (sgn -1 down, +1 up)"""
        cuts = [x0] + [x0 + (x1 - x0) * (i + 0.5 * (R5.random() - 0.5) * 0.5) / n for i in range(1, n)] + [x1]
        for i in range(n):
            a_, b_ = cuts[i], cuts[i + 1]
            xm = (a_ + b_) / 2 + 0.01 * sgn
            l = lens[i] * (0.9 + 0.2 * R5.random())
            root = -0.07 * sgn                          # into the gum, behind the lip line
            pa = o.vert((a_, edge(a_) + root, wz(a_) + 0.02)); pm = o.vert((xm, edge(xm) + root, wz(xm) + 0.025))
            pb = o.vert((b_, edge(b_) + root, wz(b_) + 0.02))
            tip = o.vert((xm, edge(xm) + sgn * l, wz(xm) + 0.035))
            bk = o.vert((xm, edge(xm), wz(xm) - 0.03))
            o.face('tooth', pa, pm, tip); o.face('tooth2', pm, pb, tip); o.face('tooth2', pb, bk, tip); o.face('tooth2', bk, pa, tip)
    teeth(up, -0.66, 0.66, 6, top_y, -1, [0.2, 0.17, 0.24, 0.18, 0.22, 0.16])
    up.write('snowmon_lip', {'dark': (40, 20, 72), 'lip': (226, 230, 252), 'tooth': (242, 252, 255), 'tooth2': (160, 212, 250)})
    jw = Obj()
    for i in range(NX):
        x0, x1 = xs[i], xs[i + 1]
        # the dark inside: from up behind the lip down to the jaw's edge, darkest in the middle
        a = jw.vert((x0, top_y(x0) + 0.02, wz(x0))); b = jw.vert((x1, top_y(x1) + 0.02, wz(x1)))
        c = jw.vert((x1, bot_y(x1), wz(x1))); d = jw.vert((x0, bot_y(x0), wz(x0)))
        jw.face('dark' if abs(x0 + x1) / 2 > 0.4 else 'deep', a, b, c, d)
        # the chin: a band of snow below the edge
        e = jw.vert((x0, bot_y(x0) - 0.14, wz(x0) - 0.03)); f = jw.vert((x1, bot_y(x1) - 0.14, wz(x1) - 0.03))
        jw.face('lip', d, c, f, e)
    teeth(jw, -0.56, 0.56, 5, bot_y, 1, [0.14, 0.19, 0.16, 0.19, 0.13])
    jw.write('snowmon_jawlow', {'dark': (40, 20, 72), 'deep': (16, 6, 34), 'lip': (226, 230, 252), 'tooth': (242, 252, 255), 'tooth2': (160, 212, 250)})
    # the mouth, made to be seen from the front: a wide jagged opening facing +z (origin at its
    # centre), a lumpy snow lip round it, a dark cave going to black at the back, big uneven
    # icicle teeth from the top and bottom with long fangs at the corners. The game stretches
    # it taller to open it.
    mo = Obj()
    R2 = random.Random(11)
    NM = 20
    W2, H2 = 0.66, 0.36
    jag = [1.0 + 0.08 * (R2.random() - 0.5) for _ in range(NM)]
    def rim(k, sc, z):
        a = 2 * math.pi * k / NM
        return (math.cos(a) * W2 * sc * jag[k], math.sin(a) * H2 * sc * jag[k], z)
    lip_o = [mo.vert(rim(k, 1.32 + 0.06 * R2.random(), 0.02)) for k in range(NM)]
    lip_t = [mo.vert(rim(k, 1.14, 0.13)) for k in range(NM)]
    rim_i = [mo.vert(rim(k, 0.98, 0.08)) for k in range(NM)]
    mid = [mo.vert(rim(k, 0.62, -0.02)) for k in range(NM)]
    back = mo.vert((0, -0.02, -0.12))
    for k in range(NM):
        k2 = (k + 1) % NM
        mo.face('lip', lip_o[k], lip_o[k2], lip_t[k2], lip_t[k])
        mo.face('lip2', lip_t[k], lip_t[k2], rim_i[k2], rim_i[k])
        mo.face('cave', rim_i[k], rim_i[k2], mid[k2], mid[k])
        mo.face('deep', mid[k], mid[k2], back)
    def tooth(a0, a1, ln, up):
        # a triangle tooth on the rim between angles a0..a1, pointing towards the middle
        p0 = (math.cos(a0) * W2 * 0.99, math.sin(a0) * H2 * 0.99, 0.1)
        p1 = (math.cos(a1) * W2 * 0.99, math.sin(a1) * H2 * 0.99, 0.1)
        am = (a0 + a1) / 2
        bx, by = math.cos(am) * W2 * 0.99, math.sin(am) * H2 * 0.99
        tip = (bx * (1 - ln * 0.9), by - (ln if up else -ln) * 0.95, 0.07)
        bk = (bx * 0.96, by * 0.96, 0.03)
        v0, v1, vt, vb = mo.vert(p0), mo.vert(p1), mo.vert(tip), mo.vert(bk)
        mo.face('tooth', v0, v1, vt); mo.face('tooth2', v1, vb, vt); mo.face('tooth2', vb, v0, vt)
    # upper teeth (angles 0..pi run across the top), lower (pi..2pi)
    top = [0.18, 0.42, 0.64, 0.86, 1.08, 1.3, 1.52, 1.74, 1.96, 2.18, 2.42, 2.66, 2.96]
    for i in range(len(top) - 1):
        corner = i == 0 or i == len(top) - 2
        tooth(top[i], top[i + 1], (0.4 if corner else 0.15 + 0.15 * R2.random()), True)
    bot = [3.3, 3.58, 3.84, 4.1, 4.36, 4.62, 4.88, 5.14, 5.4, 5.66, 5.94, 6.12]
    for i in range(len(bot) - 1):
        corner = i == 0 or i == len(bot) - 2
        tooth(bot[i], bot[i + 1], (0.34 if corner else 0.12 + 0.12 * R2.random()), False)
    mo.write('snowmon_mouth', {'lip': (236, 240, 255), 'lip2': (190, 196, 236), 'cave': (52, 30, 92), 'deep': (16, 8, 34),
                               'tooth': (240, 250, 255), 'tooth2': (176, 216, 252)})
    # an arm: from the shoulder (origin) hanging down -y; a bent elbow, a huge mitt of a hand
    a = Obj()
    loft(a, [(0.15, 0.42, 0.42, 0, 0), (-0.55, 0.36, 0.36, 0, 0.0), (-1.05, 0.33, 0.33, 0, 0.04), (-1.5, 0.36, 0.36, 0, 0.12),
             (-1.9, 0.5, 0.5, 0, 0.18), (-2.3, 0.52, 0.48, 0, 0.2), (-2.55, 0.36, 0.34, 0, 0.18)],
         'snow', n=10, p=2.2, lo=0.3, hi=-2.66)
    a.write('snowmon_arm', {'snow': (236, 240, 255)})
    # an ice spike: a sharp four-sided shard, base at the origin, 1.0 long up +y (4 faces: cheap,
    # there are dozens of these about)
    sp = Obj()
    b = [sp.vert((0.11, 0, 0)), sp.vert((0, 0, 0.11)), sp.vert((-0.11, 0, 0)), sp.vert((0, 0, -0.11))]
    tip = sp.vert((0.02, 1.0, 0.0))
    for k in range(4):
        sp.face('ice' if k % 2 == 0 else 'ice2', b[k], b[(k + 1) % 4], tip)
    sp.write('ice_spike', {'ice': (150, 226, 255), 'ice2': (90, 170, 240)})
    # a fang: a small downward icicle (base at origin, pointing -y)
    fg = Obj()
    fb = [fg.vert((0.05, 0, 0)), fg.vert((-0.05, 0, 0)), fg.vert((0, 0, 0.05))]
    ft = fg.vert((0, -0.18, 0.01))
    for k in range(3): fg.face('fang', fb[k], fb[(k + 1) % 3], ft)
    fg.write('fang', {'fang': (246, 252, 255)})

def main():
    nova_head(); nova_body(); pom()
    snow_monster()
    magmaw()
    # Frost Drift look candidates: A mint and lilac, B crisp winter, C aurora night
    planet('frost_a.png', (236, 248, 246), (246, 255, 252), (224, 232, 248), [(255, 255, 255), (200, 236, 255), (230, 210, 255)],
           (176, 236, 240), (250, 255, 255), path=(214, 236, 232), seed=41, pond_dir=(0.5, 0.35, -0.8), tilt=(0.6, 0.2, 0.7))
    planet('frost_b.png', (244, 248, 255), (255, 255, 255), (228, 238, 252), [(255, 255, 255), (190, 220, 255), (255, 255, 255)],
           (140, 196, 250), (255, 255, 255), path=(226, 236, 250), seed=43, pond_dir=(0.5, 0.35, -0.8), tilt=(0.6, 0.2, 0.7))
    planet('frost_c.png', (202, 210, 244), (214, 222, 250), (186, 192, 236), [(255, 255, 255), (170, 255, 230), (255, 190, 240)],
           (120, 236, 230), (220, 228, 255), path=(176, 186, 232), seed=47, pond_dir=(0.5, 0.35, -0.8), tilt=(0.6, 0.2, 0.7))
    # Ember Isles look candidates: A sunset ember, B obsidian inferno, C magma twilight
    ember_planet('ember_a.png', (214, 136, 116), (232, 166, 140), (176, 104, 96), (255, 220, 140), seed=51)
    ember_planet('ember_b.png', (52, 44, 52), (70, 58, 66), (34, 28, 38), (255, 190, 90), seed=53, hot=(150, 50, 36), veins=0.034, rivers=2)
    ember_planet('ember_c.png', (88, 96, 120), (110, 118, 142), (64, 68, 94), (255, 170, 200), seed=57)
    volcano('volcano_a', (196, 116, 100), (170, 96, 88), (230, 150, 120), (255, 200, 60))
    volcano('volcano_b', (60, 50, 58), (42, 36, 44), (90, 72, 80), (255, 210, 70))
    volcano('volcano_c', (90, 96, 124), (70, 74, 100), (120, 126, 156), (255, 200, 70))
    crystal('obsidian_a', (120, 70, 80), (160, 96, 100), (255, 170, 90))
    crystal('obsidian_b', (40, 30, 48), (70, 54, 76), (255, 130, 40))
    crystal('obsidian_c', (60, 40, 90), (96, 70, 130), (255, 110, 170))
    magma_rock('magmarock_a', 3, (62, 52, 60), (44, 38, 46), (255, 120, 30))
    magma_rock('magmarock_b', 8, (58, 48, 56), (40, 34, 42), (255, 150, 40), stretch=(1.0, 1.5, 0.9))
    basalt('basalt_a', (150, 96, 92), (126, 80, 80), (200, 130, 110))
    basalt('basalt_b', (58, 52, 62), (42, 38, 48), (255, 150, 60))
    basalt('basalt_c', (78, 84, 110), (62, 66, 92), (255, 140, 120))
    crystal('crystal_a', (200, 190, 250), (232, 224, 255), (170, 160, 236))
    crystal('crystal_b', (170, 214, 255), (214, 238, 255), (130, 184, 246))
    crystal('crystal_c', (120, 250, 230), (200, 255, 246), (255, 160, 236))
    # Queen Bloomjaw candidates: A classic trap, B bloom queen, C friendly face
    trap_jaw('jaw_a', (112, 196, 96), (236, 84, 96), (200, 60, 80), (252, 250, 240))
    trap_jaw('jaw_b', (255, 190, 170), (255, 120, 150), (240, 150, 160), (255, 250, 236), teeth=11)
    trap_jaw('jaw_c', (130, 210, 120), (255, 150, 170), (110, 186, 110), (255, 255, 255), teeth=9, nub=True)
    trap_leaf('trap_leaf', (104, 190, 104), (128, 210, 120))
    planet('planet_a.png', (110, 196, 90), (140, 214, 100), (84, 170, 80), [(255, 255, 255), (255, 220, 80), (255, 140, 180)],
           (90, 170, 240), (220, 236, 200))
    planet('planet_b.png', (150, 220, 170), (180, 234, 190), (124, 200, 160), [(255, 200, 230), (255, 255, 255), (220, 190, 255)],
           (160, 200, 255), (250, 240, 230), path=(246, 226, 190))
    planet('planet_c.png', (120, 190, 90), (150, 206, 100), (96, 170, 80), [(255, 255, 255)],
           (90, 170, 240), (220, 236, 200), stripes=[(214, 200, 110), (150, 196, 90), (230, 160, 190), (120, 170, 80)])
    # more planets of the pastel garden: the same palette, the pond and path elsewhere
    planet('planet_b2.png', (156, 222, 176), (186, 236, 196), (128, 202, 164), [(255, 210, 236), (255, 255, 255), (250, 236, 150)],
           (170, 206, 255), (250, 240, 230), path=(246, 226, 190), seed=23, pond_dir=(-0.6, -0.3, 0.7), tilt=(0.9, 0.2, 0.3))
    planet('planet_b3.png', (148, 216, 186), (178, 232, 204), (122, 198, 172), [(220, 200, 255), (255, 255, 255), (255, 200, 230)],
           (150, 196, 255), (246, 240, 236), path=(244, 222, 196), seed=31, pond_dir=(0.1, 0.9, 0.4), tilt=(0.2, 0.3, 0.95))
    canopy('canopy_a.png', (90, 180, 80), (130, 210, 100), (60, 140, 70))
    canopy('canopy_b.png', (255, 176, 200), (255, 214, 226), (230, 140, 176))
    flowers(); frost_flowers(); ember_flowers(); smoke(); flame_sheet('flame'); flame_sheet('flicker', face=True); fireball_sheet(); embers(); glow(); ember_textures(); cloud(); sparkle(); coin()
    ear(); scarf(); trunk(); tulip(); toadstool(); thorn(); wing(); trunk2()
    soft_canopy('leaf_soft.png', (104, 196, 120), (150, 222, 140), under=(84, 170, 120))
    soft_canopy('blossom_soft.png', (255, 176, 204), (255, 214, 230), under=(236, 150, 190), seed=6)
    soft_canopy('pine_soft.png', (84, 170, 130), (118, 200, 150), under=(66, 146, 120), freq=3.5, seed=8)
    soft_canopy('leaf_yg.png', (150, 206, 104), (190, 226, 130), under=(120, 180, 96), seed=14)
    soft_canopy('leaf_bg.png', (92, 180, 150), (130, 210, 170), under=(74, 154, 136), seed=17)
    soft_canopy('blossom_white.png', (250, 244, 240), (255, 255, 255), under=(226, 214, 230), seed=19)
    soft_canopy('lilac.png', (200, 170, 240), (226, 204, 252), under=(170, 140, 220), seed=21)
    soft_canopy('birch_leaf.png', (176, 222, 120), (210, 238, 150), under=(140, 196, 110), freq=3.2, seed=23)
    soft_canopy('bush.png', (90, 170, 110), (120, 196, 120), under=(70, 140, 100), freq=3.0, seed=25)
    flower_canopy('flowerbush.png', (96, 176, 112), (126, 200, 124), [(255, 160, 200), (255, 236, 130), (255, 255, 255)])
    birch()
    baddie_textures()
    stem('dstem', 1.7, 0.06, (140, 210, 140), bend=0.15)
    stem('fstem', 0.5, 0.09, (110, 196, 120))
    canopy('puff.png', (250, 250, 252), (255, 255, 255), (226, 232, 246))
    print('assets written')

if __name__ == '__main__':
    main()
