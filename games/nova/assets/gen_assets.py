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
import math, os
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
    """the launcher: a classic toadstool. A fat stalk, slightly bellied, with a
    little skirt; a smooth domed cap (16 around) whose rim curls under, flat cream
    spots on top and pale gills underneath. Origin at the foot, cap top ~1.7 m"""
    o = Obj()
    N = 12
    def ring(y, r, ph=0.0):
        return [o.vert((math.cos(2 * math.pi * k / N + ph) * r, y, math.sin(2 * math.pi * k / N + ph) * r)) for k in range(N)]
    def band(a, b, m):
        for k in range(N):
            k2 = (k + 1) % N
            o.face(m, a[k], b[k], b[k2], a[k2])
    # the stalk: wider at the foot, a belly, narrowing to the cap
    st = [ring(0.0, 0.36), ring(0.4, 0.32), ring(0.85, 0.27)]
    for k in range(2): band(st[k], st[k + 1], 'stalk')
    # the skirt round the stalk, two-thirds up
    sk0, sk1 = ring(0.6, 0.3), ring(0.5, 0.42)
    band(sk0, sk1, 'skirt'); band(sk1, sk0, 'skirt')
    # the cap: a dome from the curled-under rim up to the crown
    prof = [(0.78, 0.9), (0.9, 1.08), (1.14, 1.1), (1.4, 0.9), (1.6, 0.56)]
    rings = [ring(y, r) for y, r in prof]
    for k in range(len(rings) - 1): band(rings[k], rings[k + 1], 'cap')
    top = o.vert((0, 1.72, 0))
    for k in range(N): o.face('cap', rings[-1][k], top, rings[-1][(k + 1) % N])
    # gills under the cap, from the rim in to the stalk
    gin = ring(0.84, 0.27)
    band(gin, rings[0], 'gills')
    # flat cream spots: little discs lying on the cap, just proud of it
    spots = [(0.0, 0.25, 0.22), (1.1, 0.55, 0.17), (2.3, 0.52, 0.18), (3.5, 0.56, 0.16), (4.6, 0.5, 0.17), (5.6, 0.58, 0.15),
             (2.9, 0.82, 0.12)]
    for (az, t, rad) in spots:
        # a point on the dome at azimuth az, fraction t from the crown down to the rim
        y = 1.72 - t * (1.72 - 1.0); r = 0.06 + t * 1.06
        cx, cz = math.cos(az) * r, math.sin(az) * r
        nrm = (cx * 0.8, (y - 0.4) * 0.8, cz * 0.8); L = math.sqrt(sum(v * v for v in nrm)); nrm = tuple(v / L for v in nrm)
        # two axes across the dome there
        ax = (-math.sin(az), 0.0, math.cos(az))
        bx = (nrm[1] * ax[2] - nrm[2] * ax[1], nrm[2] * ax[0] - nrm[0] * ax[2], nrm[0] * ax[1] - nrm[1] * ax[0])
        c = o.vert((cx + nrm[0] * 0.03, y + nrm[1] * 0.03, cz + nrm[2] * 0.03))
        pts = []
        for k in range(7):
            a = 2 * math.pi * k / 7
            pts.append(o.vert((cx + nrm[0] * 0.03 + (ax[0] * math.cos(a) + bx[0] * math.sin(a)) * rad,
                               y + nrm[1] * 0.03 + (ax[1] * math.cos(a) + bx[1] * math.sin(a)) * rad,
                               cz + nrm[2] * 0.03 + (ax[2] * math.cos(a) + bx[2] * math.sin(a)) * rad)))
        for k in range(7): o.face('spot', c, pts[k], pts[(k + 1) % 7])
    o.write('toadstool', {'stalk': (252, 244, 230), 'skirt': (246, 236, 220), 'cap': (240, 104, 136), 'gills': (236, 206, 196), 'spot': (255, 250, 236)})

def main():
    nova_head(); nova_body(); pom()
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
    flowers(); cloud(); sparkle()
    ear(); scarf(); trunk(); tulip(); toadstool()
    stem('dstem', 1.7, 0.06, (140, 210, 140), bend=0.15)
    stem('fstem', 0.5, 0.09, (110, 196, 120))
    canopy('puff.png', (250, 250, 252), (255, 255, 255), (226, 232, 246))
    print('assets written')

if __name__ == '__main__':
    main()
