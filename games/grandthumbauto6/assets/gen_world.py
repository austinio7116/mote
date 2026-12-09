#!/usr/bin/env python3
"""Grand Thumb Auto VI — the state map generator.

Writes world.png: one pixel per 4 m tile (384 x 384 = 1.5 km square), one colour
per tile type. It is the editable source of the whole world: regenerate it with a
new seed, or repaint it in Mote Studio with the colours in TILES.

Built on GrandThumbAuto's citygen grammar (tools/citygen.py): every shape is made
of rectangles with ragged, eroded edges (never circles), rivers are carved as
channels with coves, forks and tributaries, each city gets a jogging arterial
ring that bridges water, BSP local streets with merged L/T blocks, parks with
lakes, harbour roads, blocks packed with buildings, dead-end pruning, and a
final pass that joins every road into one network with straight bridges.

The layout, all within a short drive:
  · the mainland in the north: Port Thumb, a dense Miami-style city on the east
    coast with a river, a tower downtown and a harbour; Gulf Shores, a smaller
    city on the west coast; between them a lake, an airport, farms and forest,
    and the Gatorglades swamp along the south shore
  · Thumb Beach: a barrier island of hotels across Port Thumb's bay, joined by
    causeways, with two mansion islands in the bay
  · the Keys: four big islands stepping south-west, each with its own town,
    beaches and marinas, joined by straight bridges (the long one is the Seven
    Thumb Bridge), ending at Mile Thumb, the old-town key

    python3 gen_world.py [seed]
"""
import math, os, sys
import numpy as np
from PIL import Image
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
W = H = 384
SEED = int(sys.argv[1]) if len(sys.argv) > 1 else 6
rng = np.random.default_rng(SEED)

# tile colours: keep in step with world.c TILE_RGB (same order as the T_ enum)
TILES = [
    ('deep',      (24, 72, 150)),
    ('shallow',   (56, 196, 204)),
    ('sand',      (238, 222, 172)),
    ('grass',     (96, 170, 82)),
    ('road',      (66, 66, 74)),
    ('walk',      (204, 198, 186)),
    ('bridge',    (128, 128, 136)),
    ('dock',      (150, 108, 68)),
    ('mangrove',  (40, 104, 62)),
    ('plaza',     (222, 204, 170)),
    ('forest',    (44, 120, 60)),
    ('field',     (176, 186, 90)),
    ('grove',     (120, 160, 70)),
    ('marsh',     (110, 150, 110)),
    ('runway',    (90, 90, 96)),
    ('park',      (120, 196, 96)),
    ('golf',      (140, 210, 110)),
    ('lot',       (150, 146, 140)),     # parking / tarmac / container yard
    # plots (keep these last: the game treats every type from 'house' on as a plot)
    ('house',     (236, 120, 168)),
    ('shop',      (240, 176, 64)),
    ('hotel',     (160, 120, 220)),
    ('gas',       (250, 60, 60)),
    ('police',    (40, 60, 200)),
    ('shack',     (200, 90, 40)),
    ('motel',     (60, 200, 120)),
    ('safe',      (250, 250, 90)),
    ('tower',     (90, 220, 250)),
    ('warehouse', (180, 140, 110)),
    ('mansion',   (250, 160, 120)),
    ('store',     (250, 110, 200)),
    ('hangar',    (120, 130, 150)),
    ('terminal',  (210, 230, 250)),
    ('ctower',    (250, 250, 250)),
]
IDX = {n: i for i, (n, _) in enumerate(TILES)}
PLOT0 = IDX['house']
def t(name): return IDX[name]
DEEP, SHAL, SAND, GRASS, ROAD, WALK, BRIDGE = (t(n) for n in ('deep', 'shallow', 'sand', 'grass', 'road', 'walk', 'bridge'))
WATERS = (DEEP, SHAL)

def fbm(w, h, oct=5, base=4, seed_off=0):
    r = np.random.default_rng(SEED * 97 + seed_off)
    out = np.zeros((h, w)); amp = 1.0; tot = 0.0
    for o in range(oct):
        g = base * (2 ** o) + 2
        grid = r.random((g, g))
        ys = np.linspace(0, g - 1.001, h); xs = np.linspace(0, g - 1.001, w)
        y0 = ys.astype(int); x0 = xs.astype(int)
        fy = (ys - y0)[:, None]; fx = (xs - x0)[None, :]
        fy = fy * fy * (3 - 2 * fy); fx = fx * fx * (3 - 2 * fx)
        a = grid[y0][:, x0]; b = grid[y0][:, x0 + 1]; c = grid[y0 + 1][:, x0]; d = grid[y0 + 1][:, x0 + 1]
        out += amp * ((a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy)
        tot += amp; amp *= 0.5
    return out / tot

def ri(lo, hi): return int(rng.integers(lo, hi))
def rf(lo, hi): return float(rng.uniform(lo, hi))
def inb(x, y): return 0 <= x < W and 0 <= y < H

# ======================================================== shape primitives
def nb4(m):
    n = np.zeros(m.shape, np.int8)
    n[1:, :] += m[:-1, :]; n[:-1, :] += m[1:, :]; n[:, 1:] += m[:, :-1]; n[:, :-1] += m[:, 1:]
    return n

def ragged_edge(m, p=0.45):
    n = nb4(m)
    return m & ~((n <= 2) & (rng.random(m.shape) < p))

def patch(cx, cy, size):
    """citygen's ANGULAR organic blob: a union of offset rectangles with a ragged
    edge. Returns a mask."""
    m = np.zeros((H, W), bool)
    for _ in range(3 + size // 12):
        w2 = ri(max(2, size // 3), max(3, int(size * 0.8)))
        h2 = ri(max(2, size // 3), max(3, int(size * 0.8)))
        ox = int(cx + ri(-size // 2, size // 2 + 1) - w2 // 2)
        oy = int(cy + ri(-size // 2, size // 2 + 1) - h2 // 2)
        m[max(0, oy):max(0, oy + h2), max(0, ox):max(0, ox + w2)] = True
    return ragged_edge(m)

def erode_shores(land, passes=2):
    """citygen's RAGGED SHORES: bites out of the coast and crumbs off it"""
    for _ in range(passes):
        nw = nb4(~land)
        r = rng.random(land.shape)
        bite = land & (nw >= 2) & (r < 0.28)
        crumb = ~land & (nw <= 2) & (r < 0.20)
        land = (land & ~bite) | crumb
    return land

def landmass(x0, y0, x1, y1, bumps=1.0, coves=1.0):
    """an island or a coast from rectangles: a core rect, headlands and coves
    of angular patches along its edge"""
    m = np.zeros((H, W), bool)
    m[y0:y1, x0:x1] = True
    per = 2 * ((x1 - x0) + (y1 - y0))
    sz = max(5, min(16, min(x1 - x0, y1 - y0) // 3))
    def edge_pt():
        k = rng.random() * per
        if k < x1 - x0: return x0 + k, y0
        k -= x1 - x0
        if k < x1 - x0: return x0 + k, y1
        k -= x1 - x0
        if k < y1 - y0: return x0, y0 + k
        return x1, y0 + k - (y1 - y0)
    for _ in range(int(per / 22 * bumps)):
        ex, ey = edge_pt(); m |= patch(int(ex), int(ey), ri(sz // 2 + 2, sz + 3))
    for _ in range(int(per / 30 * coves)):
        ex, ey = edge_pt(); m &= ~patch(int(ex), int(ey), ri(sz // 2 + 2, sz + 2))
    return m

def disc_mask(m, cx, cy, r):
    x0, x1 = max(0, int(cx - r)), min(W, int(cx + r + 1))
    y0, y1 = max(0, int(cy - r)), min(H, int(cy + r + 1))
    if x0 >= x1 or y0 >= y1: return
    yy, xx = np.mgrid[y0:y1, x0:x1]
    m[y0:y1, x0:x1] |= (xx - cx) ** 2 + (yy - cy) ** 2 <= r * r

def channel(wm, x, y, ex, ey, w0, w1, steps, forks=1, tribs=1, taper_end=False):
    """citygen's river channel: aims at an exit, holds angular headings, swells
    from a narrow upper reach to a wide mouth, bites coves, forks round islands
    and takes tapering tributaries"""
    ang = math.atan2(ey - y, ex - x); hold = 0; turn = 0.0; off = 0.0; woff = rng.random() * 7
    for i in range(steps):
        tt = i / steps
        w = (w0 + (w1 - w0) * tt) * (0.70 + 0.55 * abs(math.sin(tt * 9 + woff)))
        if taper_end and tt > 0.65: w *= max(0.0, 1.0 - (tt - 0.65) / 0.32)
        if w < 0.9: break
        px2, py2 = -math.sin(ang), math.cos(ang)
        disc_mask(wm, x + px2 * off, y + py2 * off, w)
        if rng.random() < 0.03:
            side = rng.choice([-1, 1])
            disc_mask(wm, x + px2 * (off + side * w * 0.85), y + py2 * (off + side * w * 0.85), w * rf(0.45, 0.75))
        if hold > 0: hold -= 1
        else: turn = rng.choice([-1, 1]) * rf(0.15, 0.45); hold = ri(10, 26)
        d = (math.atan2(ey - y, ex - x) - ang + math.pi) % (2 * math.pi) - math.pi
        ang += d * 0.06 + turn * 0.055 + rf(-0.02, 0.02)
        off = max(-3, min(3, off + rf(-0.35, 0.35)))
        x += math.cos(ang) * 2.0; y += math.sin(ang) * 2.0
        if math.hypot(ex - x, ey - y) < 3: break
        if forks and rng.random() < 0.02 and 0.2 < tt < 0.7:
            forks -= 1
            sep = rf(7, 14); dur = ri(25, 50)
            fx, fy, fang = x + px2 * sep, y + py2 * sep, ang
            for j in range(dur):
                disc_mask(wm, fx, fy, max(1.8, w * 0.55 * (0.8 + 0.4 * math.sin(j * 0.2))))
                tg = math.atan2((y + math.sin(ang) * 2 * (j + 5)) - fy, (x + math.cos(ang) * 2 * (j + 5)) - fx)
                dd = (tg - fang + math.pi) % (2 * math.pi) - math.pi
                fang += dd * (0.14 if j > dur * 0.5 else 0.02) + rf(-0.04, 0.04)
                fx += math.cos(fang) * 2.0; fy += math.sin(fang) * 2.0
        if tribs and rng.random() < 0.025 and tt > 0.25:
            tribs -= 1
            disc_mask(wm, x, y, w * 1.25)
            tang = ang + math.pi + rng.choice([-1, 1]) * rf(0.6, 1.1)
            ts = ri(18, 36)
            channel(wm, x, y, x + math.cos(tang) * ts * 2.2, y + math.sin(tang) * ts * 2.2, w * 0.55, 1.2, ts, 0, 0, True)

# ============================================================ roads
def stamp(x, y, wid, bridging=True):
    """a road square, top-left at (x, y): water becomes bridge"""
    for dy in range(wid):
        for dx in range(wid):
            xx, yy = x + dx, y + dy
            if not inb(xx, yy): continue
            v = M[yy, xx]
            if v in WATERS or v == BRIDGE:
                if bridging: M[yy, xx] = BRIDGE
            else: M[yy, xx] = ROAD

def hline(x0, x1, y, wid, bridging=True):
    for x in range(min(x0, x1), max(x0, x1) + 1): stamp(x, y, wid, bridging)

def vline(x, y0, y1, wid, bridging=True):
    for y in range(min(y0, y1), max(y0, y1) + 1): stamp(x, y, wid, bridging)

def on_land(x, y, wid):
    return all(inb(x + d, y + e) and M[y + e, x + d] not in WATERS for d in range(wid + 1) for e in range(wid + 1))

def jog_line(vertical, pos, a, b, wid, lo, hi, bridging=True):
    """citygen's jogging arterial, from a to b along the axis, stepping sideways
    now and then (only ever on dry land, so every bridge stays straight)"""
    p = pos; s = a
    while s < b:
        e = min(b, s + ri(30, 70))
        if vertical: vline(p, s, e, wid, bridging)
        else: hline(s, e, p, wid, bridging)
        s = e
        if s >= b: break
        q = max(lo, min(hi - wid, p + ri(-10, 11)))
        if abs(q - p) < 3: continue
        if not all((on_land(r_, s, wid) if vertical else on_land(s, r_, wid)) for r_ in range(min(p, q), max(p, q) + 1)): continue
        if vertical: hline(min(p, q), max(p, q), s, wid, bridging)
        else: vline(s, min(p, q), max(p, q), wid, bridging)
        p = q

def road_mask(): return (M == ROAD) | (M == BRIDGE)

def prune(passes=10):
    """dead-end stubs back to plain ground; bridges to nowhere back to water"""
    for _ in range(passes):
        n = nb4(road_mask())
        kill_r = (M == ROAD) & (n <= 1)
        kill_b = (M == BRIDGE) & (n <= 1)
        if not kill_r.any() and not kill_b.any(): break
        M[kill_r] = WALK; M[kill_b] = SHAL

# ============================================================ urban grammar
BIGBLK = None
def city(R, density, ring=True, n_art=(2, 3), stop_lo=10, stop_hi=18, art_w=4):
    """GrandThumbAuto's citygen inside region R: pave it, a jogging arterial
    ring and grid that bridge its water, BSP local streets, merged blocks"""
    ys, xs = np.where(R)
    x0, x1, y0, y1 = int(xs.min()), int(xs.max()), int(ys.min()), int(ys.max())
    land = R & ~np.isin(M, WATERS)
    before = road_mask().copy()
    M[land] = WALK
    if ring:
        ix0, iy0 = x0 + ri(5, 12), y0 + ri(5, 12)
        ix1, iy1 = x1 - ri(5, 12), y1 - ri(5, 12)
        hline(ix0, ix1, iy0, art_w); hline(ix0, ix1, iy1 - art_w, art_w)
        vline(ix0, iy0, iy1, art_w); vline(ix1 - art_w, iy0, iy1, art_w)
    nv, nh = ri(*n_art), ri(*n_art)
    for i in range(nv):
        pos = int(x0 + (x1 - x0) * (i + 1) / (nv + 1) + ri(-8, 9))
        jog_line(True, pos, y0 + 2, y1 - 2, art_w, x0 + 6, x1 - 6)
    for i in range(nh):
        pos = int(y0 + (y1 - y0) * (i + 1) / (nh + 1) + ri(-8, 9))
        jog_line(False, pos, x0 + 2, x1 - 2, art_w, y0 + 6, y1 - 6)
    # anything the grid laid over open sea outside the region goes back
    outside = ~ndimage.binary_dilation(R, iterations=1) & ~before
    M[outside & (M == BRIDGE)] = DEEP
    M[outside & (M == ROAD)] = GRASS
    # BSP local streets in every big paved block
    dense = fbm(W, H, 3, 4, 40 + x0)
    def split(a0, b0, a1, b1, cells):
        w, h = a1 - a0, b1 - b0
        cx, cy = (a0 + a1) // 2, (b0 + b1) // 2
        stop = stop_lo + int((stop_hi - stop_lo) * (1.0 - dense[cy, cx] * density))
        if BIGBLK is not None and math.hypot(cx - BIGBLK[0], cy - BIGBLK[1]) < BIGBLK[2]: stop = max(stop, 16)
        if w < stop and h < stop: return
        horiz = (h > w) if abs(h - w) > 3 else rng.random() < 0.5
        if horiz and h < 8: horiz = False
        if not horiz and w < 8: return
        if horiz:
            cut = b0 + ri(4, max(5, h - 4))
            for x in range(a0, a1 + 1):
                for d in range(2):
                    if cells[cut + d, x] and M[cut + d, x] == WALK: M[cut + d, x] = ROAD
            split(a0, b0, a1, cut, cells); split(a0, cut + 2, a1, b1, cells)
        else:
            cut = a0 + ri(4, max(5, w - 4))
            for y in range(b0, b1 + 1):
                for d in range(2):
                    if cells[y, cut + d] and M[y, cut + d] == WALK: M[y, cut + d] = ROAD
            split(a0, b0, cut, b1, cells); split(cut + 2, b0, a1, b1, cells)
    lab, n = ndimage.label((M == WALK) & R)
    for i in range(1, n + 1):
        cells = lab == i
        if cells.sum() < 90: continue
        cy_, cx_ = np.where(cells)
        split(int(cx_.min()), int(cy_.min()), int(cx_.max()), int(cy_.max()), cells)
    # merge blocks into L/T shapes: lift short stretches of local street
    for _ in range(int(R.sum() / 900)):
        for _try in range(60):
            x, y = ri(x0 + 1, x1 - 1), ri(y0 + 1, y1 - 1)
            if M[y, x] != ROAD or not R[y, x]: continue
            horiz = M[y, x - 1] == ROAD or M[y, x + 1] == ROAD
            wide = ((M[y - 1, x] == ROAD) + (M[y + 1, x] == ROAD)) if horiz else ((M[y, x - 1] == ROAD) + (M[y, x + 1] == ROAD))
            if wide > 1: continue
            for i in range(ri(5, 12)):
                xx, yy = (x + i, y) if horiz else (x, y + i)
                for a, b in ((xx, yy), (xx, yy + 1) if horiz else (xx + 1, yy)):
                    if inb(a, b) and M[b, a] == ROAD and R[b, a]: M[b, a] = WALK
            break

def park(cx, cy, size, R):
    """a park ringed by road, with a lake in it (citygen's make_park)"""
    blob = patch(cx, cy, size) & R & np.isin(M, [WALK, ROAD])
    M[blob] = t('park')
    ring = ndimage.binary_dilation(blob, iterations=1) & ~blob & R & (M == WALK)
    M[ring] = ROAD
    inner = ndimage.binary_erosion(blob, iterations=3)
    ys, xs = np.where(inner)
    if len(xs):
        k = ri(0, len(xs))
        M[patch(int(xs[k]), int(ys[k]), ri(4, 7)) & inner] = SHAL

def pocket_parks(R, n):
    lab, cnt = ndimage.label((M == WALK) & R)
    if not cnt: return
    sizes = ndimage.sum(np.ones_like(lab), lab, range(1, cnt + 1))
    ids = [i + 1 for i, s_ in enumerate(sizes) if 25 <= s_ <= 140]
    rng.shuffle(ids)
    for i in ids[:n]: M[lab == i] = t('park')

def harbour_roads(R, maxn=3):
    """straight dockside roads along straight stretches of the city's shore"""
    d = ndimage.distance_transform_edt(~np.isin(M, WATERS))
    cand = R & (d >= 1.0) & (d < 2.4) & (M == WALK)
    segs = []
    for y in range(3, H - 3):
        x = 0
        while x < W:
            if cand[y, x]:
                s = x
                while x < W and cand[y, x]: x += 1
                if x - s >= 12: segs.append(('h', y, s, x - 1, x - s))
            x += 1
    for x in range(3, W - 3):
        y = 0
        while y < H:
            if cand[y, x]:
                s = y
                while y < H and cand[y, x]: y += 1
                if y - s >= 12: segs.append(('v', x, s, y - 1, y - s))
            y += 1
    segs.sort(key=lambda q: -q[4])
    for kind, c, a, b, _ in segs[:maxn]:
        if kind == 'h':
            sd = 1 if d[c + 1, a:b + 1].mean() > d[c - 1, a:b + 1].mean() else -1
            for x in range(a, b + 1):
                for dd in (0, sd):
                    if M[c + dd, x] == WALK: M[c + dd, x] = ROAD
        else:
            sd = 1 if d[a:b + 1, c + 1].mean() > d[a:b + 1, c - 1].mean() else -1
            for y in range(a, b + 1):
                for dd in (0, sd):
                    if M[y, c + dd] == WALK: M[y, c + dd] = ROAD

def connect():
    """one road network: drop crumbs, join every other piece to the main one
    with a straight road (bridged over water), the way citygen does"""
    for _ in range(40):
        lab, n = ndimage.label(road_mask())
        if n <= 1: return
        sizes = ndimage.sum(np.ones_like(lab), lab, range(1, n + 1))
        main_ = int(np.argmax(sizes)) + 1
        small = [i + 1 for i, s_ in enumerate(sizes) if s_ < 14 and i + 1 != main_]
        for i in small:
            comp = lab == i
            M[comp & (M == ROAD)] = WALK; M[comp & (M == BRIDGE)] = SHAL
        others = [i + 1 for i, s_ in enumerate(sizes) if s_ >= 14 and i + 1 != main_]
        if not others: continue
        i = others[0]
        comp = lab == i
        dm, (iy, ix) = ndimage.distance_transform_edt(lab != main_, return_indices=True)
        ys, xs = np.where(comp)
        k = int(np.argmin(dm[ys, xs]))
        sx, sy = int(xs[k]), int(ys[k]); gx, gy = int(ix[sy, sx]), int(iy[sy, sx])
        if abs(gx - sx) >= abs(gy - sy):
            hline(sx, gx, sy, 2); vline(gx, sy, gy, 2)
        else:
            vline(sx, sy, gy, 2); hline(sx, gx, gy, 2)

# ============================================================ plots
PLAIN = (WALK, GRASS, SAND, t('park'), t('lot'), t('forest'), t('field'), t('grove'), t('plaza'))
def plot(x0, y0, w, h, kind, allow=PLAIN):
    """a building plot on plain ground, a one-tile gap clear of other plots and of the road"""
    if x0 < 2 or y0 < 2 or x0 + w >= W - 2 or y0 + h >= H - 2: return False
    sub = M[y0:y0 + h, x0:x0 + w]
    if not np.isin(sub, allow).all(): return False
    ring = M[y0 - 1:y0 + h + 1, x0 - 1:x0 + w + 1]
    if (ring >= PLOT0).any() or (ring == ROAD).any() or (ring == BRIDGE).any(): return False
    M[y0:y0 + h, x0:x0 + w] = t(kind)
    return True

FOOT = {'house': (2, 2), 'shack': (2, 2), 'shop': (3, 3), 'store': (3, 3), 'tower': (4, 4), 'hotel': (4, 4),
        'mansion': (4, 3), 'warehouse': (5, 4), 'motel': (6, 2), 'gas': (3, 3), 'police': (4, 4), 'safe': (2, 2),
        'hangar': (6, 5), 'terminal': (8, 3), 'ctower': (2, 2)}

def pack(R, chooser, fill=0.85):
    """citygen's fill_blocks, for models of fixed size: walk round every block's
    street front in order and stand a building at each spot that fits, then
    fill what's left inside; the kind comes from the district"""
    rm = road_mask()
    droad = ndimage.distance_transform_edt(~rm)
    blocks, nb = ndimage.label(R & ~rm & np.isin(M, PLAIN))
    for front_pass in (True, False):
        sel = R & (blocks > 0) & ((droad >= 2) & (droad < 3) if front_pass else (droad >= 3))
        ys, xs = np.where(sel)
        if not len(xs): continue
        lab = blocks[ys, xs]
        cnt = np.bincount(lab, minlength=nb + 1).astype(float); cnt[cnt == 0] = 1
        mx = np.bincount(lab, xs, nb + 1) / cnt; my = np.bincount(lab, ys, nb + 1) / cnt
        ang = np.arctan2(ys - my[lab], xs - mx[lab])
        for k in np.lexsort((ang, lab)):
            x, y = int(xs[k]), int(ys[k])
            if M[y, x] >= PLOT0 or rng.random() > fill: continue
            kinds = chooser(x, y)
            if kinds is None: continue
            if isinstance(kinds, str): kinds = (kinds,)
            done = False
            for kind in kinds:
                w, h = FOOT[kind]
                for (ox, oy) in ((0, 0), (1 - w, 0), (0, 1 - h), (1 - w, 1 - h)):
                    if plot(x + ox, y + oy, w, h, kind): done = True; break
                if done: break

def place(x, y, kind, r=12):
    w, h = FOOT[kind]
    for rad in range(r):
        for dx in range(-rad, rad + 1):
            for dy in (-rad, rad):
                if plot(x + dx, y + dy, w, h, kind): return True
                if plot(x + dy, y + dx, w, h, kind): return True
    return False

# =========================================================================
#                                 THE STATE
# =========================================================================
YY, XX = np.mgrid[0:H, 0:W].astype(float)
M = np.full((H, W), DEEP, dtype=np.int32)
BAYX0, BAYX1 = 300, 318

# ---------------------------------------------------------------- land
main = landmass(10, 10, 300, 158, bumps=1.0, coves=0.8)
main |= landmass(184, 150, 296, 172, bumps=0.6, coves=0.4)          # the southern shore under Port Thumb
main &= ~(landmass(-20, 120, 60, 220, bumps=0.4, coves=0.3) & (YY > 128))   # the gulf bay in the south-west
main[:, BAYX0:] = False
beach_isl = landmass(BAYX1, 14, BAYX1 + 20, 176, bumps=0.5, coves=0.2)  # Thumb Beach
beach_isl[:, :BAYX1 - 1] = False
for gy in (64, 132):                                                     # inlets
    beach_isl[gy - 2:gy + 2, :] = False
KEYS = [  # x0, y0, x1, y1, name
    (196, 194, 300, 228, 'KEY LARGO'),
    (112, 214, 184, 254, 'PELICAN KEY'),
    (24, 236, 96, 280, 'MARATHUMB'),
    (60, 308, 190, 372, 'MILE THUMB'),
]
keys = np.zeros((H, W), bool)
for (x0, y0, x1, y1, nm) in KEYS:
    keys |= landmass(x0, y0, x1, y1, bumps=0.9, coves=0.9)
land = erode_shores(main | beach_isl | keys, 2)
land = ndimage.binary_opening(land, iterations=1)
lab, n = ndimage.label(land)
sizes = ndimage.sum(land, lab, range(1, n + 1))
for i, s_ in enumerate(sizes):
    if s_ < 30: land[lab == i + 1] = False
M[land] = GRASS
main &= land; keys &= land; beach_isl &= land

# ---------------------------------------------------------------- water inland
wm = np.zeros((H, W), bool)
LAKE = (150, 66)
wm |= patch(*LAKE, 18) | patch(LAKE[0] + 10, LAKE[1] - 6, 10)
channel(wm, LAKE[0] + 14, LAKE[1] + 4, BAYX0 + 6, 96, 2.4, 6.0, 140, forks=1, tribs=1)   # the Thumb River
for _ in range(5):
    wm |= patch(ri(20, 180), ri(20, 150), ri(3, 6))
wm[:, BAYX0:] = False
M[wm & land] = SHAL
# the Gatorglades: marsh, mangrove and channels along the south-west shore
n_sw = fbm(W, H, 5, 6, 9)
swamp = main & (YY > 112) & (XX < 180) & (M == GRASS)
M[swamp & (n_sw > 0.42)] = t('marsh')
M[swamp & (n_sw > 0.56)] = t('mangrove')
M[swamp & (np.abs(n_sw - 0.47) < 0.012)] = SHAL

# ---------------------------------------------------------------- cities
PORT = main & (XX > 196) & (YY < 176)
PORT_W = PORT | ((XX > 196) & (XX < BAYX0) & (YY < 176) & wm)              # with its river
GULF = main & (XX < 84) & (YY < 96) & (M == GRASS)
BEACH = beach_isl.copy()
# downtown: the driest stretch of Port Thumb near the bay
dry = (PORT & (M == GRASS)).astype(float)
score = ndimage.uniform_filter(dry, 41) + (XX - 196) / 400.0
score[~PORT] = -1; score[:, BAYX0 - 24:] = -1; score[:40] = -1; score[116:] = -1
dy_, dx_ = np.unravel_index(int(np.argmax(score)), score.shape)
DOWN = (int(dx_), int(dy_))
print('downtown at', DOWN)
BIGBLK = (DOWN[0], DOWN[1], 26)
city(PORT_W, 1.0, ring=True, n_art=(3, 4), stop_lo=9, stop_hi=15)
BIGBLK = None
city(GULF, 0.8, ring=True, n_art=(1, 3), stop_lo=10, stop_hi=17)
# Thumb Beach: one avenue down the island's bay side, cross streets, deep beachfront blocks
M[BEACH] = WALK
bxs = np.where(BEACH.any(axis=0))[0]
AVE = int(bxs.min()) + 4
bys = np.where(BEACH[:, AVE:AVE + 3].all(axis=1))[0]
vline(AVE, int(bys.min()), int(bys.max()) - 2, 3)
y = int(bys.min()) + ri(6, 12)
while y < bys.max() - 6:
    xs_ = np.where(BEACH[y])[0]
    if len(xs_): hline(int(xs_.min()) + 1, AVE + 9, y, 2)
    y += ri(9, 14)
park(236, 52, 12, PORT)
park(54, 56, 8, GULF)
pocket_parks(PORT, 5); pocket_parks(GULF, 2)
harbour_roads(PORT & (YY > 110), 3)

KEYR = []
for (x0, y0, x1, y1, nm) in KEYS:
    R = keys & (XX >= x0 - 10) & (XX <= x1 + 10) & (YY >= y0 - 10) & (YY <= y1 + 10)
    KEYR.append(R)
    big = nm == 'MILE THUMB'
    city(R, 0.9 if big else 0.3, ring=False, n_art=(2, 3) if big else (1, 2),
         stop_lo=10 if big else 18, stop_hi=16 if big else 30, art_w=3)

# ---------------------------------------------------------------- highways
def nearest_road_x(y, xa, xb, take_max=True):
    xs_ = [x for x in range(xa, xb) if M[y, x] == ROAD]
    return (max(xs_) if take_max else min(xs_)) if xs_ else None
# causeways: three straight roads across the bay to Thumb Beach
rivery = set(int(y) for y in np.where(wm[:, BAYX0 - 12:BAYX0].any(axis=1))[0])
cys = []
for want in (30, 98, 154):
    for dy in range(0, 30):
        ok = [y for y in (want + dy, want - dy) if all(y + k not in rivery for k in range(-6, 9))]
        if ok: cys.append(ok[0]); break
for cy_ in cys:
    xe = nearest_road_x(cy_, 200, BAYX0)
    xb = nearest_road_x(cy_, BAYX1, W, False)
    if xe is not None:
        hline(xe, xb if xb is not None else BAYX1 + 8, cy_, 3)
# the interstate: Gulf Shores to Port Thumb, and a north road past the airport
wet_rows = [int(np.isin(M[y, 70:236], WATERS).sum()) for y in range(H)]
iy = min(range(84, 112), key=lambda y: sum(wet_rows[y - 2:y + 5]))
jog_line(False, iy, 70, 236, 3, iy - 1, iy + 4)
jog_line(True, 124, 20, 150, 3, 112, 134)
jog_line(False, 46, 80, 210, 3, 40, 52)
# the Overseas Highway: key to key, every bridge one straight crossing and every
# corner on dry land
interior = ndimage.binary_erosion(land, iterations=3)
def crossing(A, B, vertical, near):
    """the best straight crossing from island A to island B: a row (or column)
    where a 3-wide road leaves A's interior, crosses one stretch of water and
    lands in B's interior. Returns (line, a_end, b_end)."""
    best, bs = None, 1e9
    for c in range(3, (W if vertical else H) - 6):
        lineA = (interior[:, c:c + 3].all(axis=1) & A[:, c]) if vertical else (interior[c:c + 3, :].all(axis=0) & A[c, :])
        lineB = (interior[:, c:c + 3].all(axis=1) & B[:, c]) if vertical else (interior[c:c + 3, :].all(axis=0) & B[c, :])
        ia, ib = np.where(lineA)[0], np.where(lineB)[0]
        if not len(ia) or not len(ib): continue
        if ia.mean() < ib.mean(): a_end, b_end = ia.max(), ib.min()
        else: a_end, b_end = ia.min(), ib.max()
        lo, hi = min(a_end, b_end), max(a_end, b_end)
        strip = land[lo:hi + 1, c:c + 3].any(axis=1) if vertical else land[c:c + 3, lo:hi + 1].any(axis=0)
        # one run of water only: land, then water, then land
        ch = np.flatnonzero(np.diff(strip.astype(int)))
        if len(ch) != 2: continue
        score = (hi - lo) + abs(c - near) * 0.5
        if score < bs: bs, best = score, (c, int(a_end), int(b_end))
    return best

def lpath(x0, y0, x1, y1, wid=3):
    """an L of road with its corner on dry land"""
    if interior[y0, x1] or not interior[y1, x0]:
        hline(x0, x1, y0, wid); vline(x1, y0, y1, wid)
    else:
        vline(x0, y0, y1, wid); hline(x0, x1, y1, wid)

def island(i):
    x0, y0, x1, y1, _ = KEYS[i]
    return keys & (XX >= x0 - 12) & (XX <= x1 + 12) & (YY >= y0 - 12) & (YY <= y1 + 12)
legs = [(main, island(0), True, 252), (island(0), island(1), False, 210), (island(1), island(2), False, 250),
        (island(2), island(3), True, 70)]
ends = []
for A, B, vert, near in legs:
    c, ea, eb = crossing(A, B, vert, near)
    if vert: vline(c, ea, eb, 3); ends.append(((c, ea), (c, eb)))
    else: hline(ea, eb, c, 3); ends.append(((ea, c), (eb, c)))
for k in range(len(ends) - 1):                         # across each key, from landing to the next take-off
    (_, (bx, by)), ((ax, ay), _) = ends[k], ends[k + 1]
    lpath(bx, by, ax, ay)
(lx, ly) = ends[-1][1]
cx3 = (KEYS[3][0] + KEYS[3][2]) // 2
lpath(lx, ly, cx3, (KEYS[3][1] + KEYS[3][3]) // 2)

# ---------------------------------------------------------------- tidy + join
def shore_bridges():
    """bridges that run along a shore instead of across water: back to sea"""
    dry = ~np.isin(M, WATERS) & (M != BRIDGE)
    blab, bn = ndimage.label(M == BRIDGE)
    hit = 0
    for i in range(1, bn + 1):
        comp = blab == i
        ys, xs = np.where(comp)
        w_, h_ = xs.max() - xs.min() + 1, ys.max() - ys.min() + 1
        L = max(w_, h_)
        if L < 10: continue
        if h_ >= w_: mid = comp & (YY > ys.min() + 3) & (YY < ys.max() - 3)
        else: mid = comp & (XX > xs.min() + 3) & (XX < xs.max() - 3)
        side = ndimage.binary_dilation(mid, iterations=2) & dry & ~ndimage.binary_dilation(comp & ~mid, iterations=3)
        if side.sum() > 0.3 * L:
            M[comp] = SHAL; hit += 1
    return hit
for _ in range(3):
    prune(14)
    connect()
    prune(14)
    if not shore_bridges(): break
prune(14); connect(); prune(14)
# a bridge is a straight crossing at least five tiles long: anything else (a road
# over a pond's corner, a junction in a cove) is filled in as land
blab, bn = ndimage.label(M == BRIDGE)
for i in range(1, bn + 1):
    comp = blab == i
    ys, xs = np.where(comp)
    w_, h_ = xs.max() - xs.min() + 1, ys.max() - ys.min() + 1
    if max(w_, h_) < 5 or min(w_, h_) > 4:
        pad = ndimage.binary_dilation(comp, iterations=1) & np.isin(M, WATERS)
        M[pad] = WALK
        M[comp] = ROAD
URB = ndimage.binary_dilation(PORT | GULF | BEACH | np.logical_or.reduce(KEYR), iterations=1)
rm = road_mask()
# country roads have grass verges, not pavements
M[(M == WALK) & ~URB] = GRASS
# the safety rail: no city road straight against open water
wet = np.isin(M, WATERS)
rail = ndimage.binary_dilation(M == ROAD, iterations=1) & wet & ~ndimage.binary_dilation(M == BRIDGE, iterations=2) & URB
M[rail] = WALK

# beaches all round the keys and along Gulf Shores' coast
dsea0 = ndimage.distance_transform_edt(~np.isin(M, WATERS) | (M == BRIDGE))
droad0 = ndimage.distance_transform_edt(~road_mask())
shore = (dsea0 <= 3) & (droad0 >= 2) & np.isin(M, [WALK, GRASS])
M[shore & (keys | (GULF & (XX < 40)))] = SAND

# ---------------------------------------------------------------- country
n_for = fbm(W, H, 5, 5, 11)
country = (M == GRASS) & main & ~URB
M[country & (n_for > 0.58)] = t('forest')
for fy in range(56, 112, 13):
    for fx in range(100, 196, 16):
        if rng.random() < 0.5:
            x0, y0 = fx + ri(0, 3), fy + ri(0, 3)
            sub = M[y0:y0 + ri(8, 12), x0:x0 + ri(10, 14)]
            sub[np.isin(sub, [GRASS, t('forest')])] = t('grove') if rng.random() < 0.4 else t('field')
# the airport, north of the lake
AX0, AY0 = 128, 14
blk = M[AY0:AY0 + 26, AX0:AX0 + 62]
blk[np.isin(blk, [GRASS, t('field'), t('grove'), t('forest'), t('marsh')])] = t('lot')
for (ry, rx0, rh) in ((AY0 + 5, AX0 + 3, 4), (AY0 + 16, AX0 + 8, 4)):
    sub = M[ry:ry + rh, rx0:AX0 + 58]
    sub[sub == t('lot')] = t('runway')
# Thumb International: the terminal, the tower and two hangars south of the
# second runway, facing it; planes stand on the apron between the runways
for kind, x, y in (('terminal', 138, 35), ('ctower', 148, 35), ('hangar', 152, 34), ('hangar', 160, 34)):
    if not plot(x, y, FOOT[kind][0], FOOT[kind][1], kind, allow=[t('lot')]): print('airport: no room for', kind, x, y)
# golf on the Port's north-west edge
golf = patch(206, 24, 12) & np.isin(M, [GRASS, WALK, t('forest')]) & (ndimage.distance_transform_edt(~road_mask()) >= 2)
M[golf] = t('golf')
# container yard behind the harbour roads
yard = PORT & (YY > 134) & (XX > 264) & (M == WALK) & (ndimage.distance_transform_edt(~road_mask()) >= 2)
M[yard] = t('lot')

# the old army yard, hidden in the Gatorglades: a clearing in the mangroves at
# the end of a dirt track, a shed, and what the army left in it
M[129:138, 139:151] = t('lot')
M[133, 126:139] = t('lot')
if not plot(142, 130, 6, 5, 'hangar', allow=[t('lot')]): print('army yard: no room')

# ---------------------------------------------------------------- coasts
landish = ~np.isin(M, WATERS)
sea = ~landish & (M != BRIDGE)
dsea = ndimage.distance_transform_edt(landish | (M == BRIDGE))
dland = ndimage.distance_transform_edt(sea)
lab_s, _ = ndimage.label(sea)
open_sea = sea & (lab_s == lab_s[0, W - 1])
bay = sea & (XX >= 270) & (XX <= BAYX1 + 1) & (YY < 180)
near_open = ndimage.binary_dilation(open_sea & ~bay, iterations=3)
beachable = (dsea <= 2.5) & np.isin(M, [GRASS, t('forest'), t('field'), t('grove')]) & near_open
beachable &= ~(PORT & (XX > 200))                                        # the city's shore is quays
M[beachable] = SAND
M[BEACH & np.isin(M, [GRASS, WALK]) & (XX > AVE + 14) & (ndimage.distance_transform_edt(~road_mask()) >= 2)] = SAND
M[open_sea & (dland <= 3 + 7 * fbm(W, H, 4, 10, 41))] = SHAL
M[bay & (M == DEEP)] = SHAL
for (x0, y0, x1, y1, nm) in KEYS:                                        # mangroves on the keys' bay side
    fr = keys & (YY < y0 + 6) & (dsea <= 2) & (n_for > 0.5) & np.isin(M, [GRASS, SAND])
    M[fr] = t('mangrove')
for (x0, y0, x1, y1, nm) in KEYS:                                        # marinas
    for k in range(3):
        px_ = x0 + 12 + k * 6
        ys_ = [y for y in range(y0 - 6, y0 + 16) if M[y, px_] not in WATERS]
        if not ys_: continue
        for yy in range(ys_[0] - 1, ys_[0] - 7, -1):
            if M[yy, px_] in WATERS: M[yy, px_] = t('dock')
for py_ in range(136, 170, 6):                                           # the harbour piers
    xs_ = [x for x in range(250, BAYX0) if M[py_, x] not in WATERS]
    if not xs_: continue
    for xx in range(max(xs_) + 1, min(max(xs_) + 10, BAYX1 - 3)):
        if M[py_, xx] in WATERS: M[py_, xx] = t('dock')

# ---------------------------------------------------------------- buildings
n_dist = fbm(W, H, 3, 5, 21)
def port_kind(x, y):
    dd = math.hypot(x - DOWN[0], y - DOWN[1])
    if dd < 26: return ('tower', 'shop') if rng.random() < 0.85 else ('shop',)
    if dd < 48: return ('shop', 'house') if n_dist[y, x] > 0.42 or rng.random() < 0.3 else ('house',)
    if y > 126 and x > 258: return ('warehouse', 'shop')
    return ('house',) if rng.random() < 0.85 else ('shop', 'house')
place(262, 80, 'police'); place(226, 100, 'safe'); place(250, 124, 'store'); place(214, 70, 'gas')
place(48, 46, 'police'); place(70, 72, 'store'); place(30, 86, 'gas')
pack(PORT, port_kind, 0.9)
pack(GULF, lambda x, y: 'shop' if math.hypot(x - 52, y - 54) < 18 and rng.random() < 0.6 else 'house', 0.85)
pack(BEACH, lambda x, y: ('hotel', 'shop') if x > AVE + 3 else (('house',) if rng.random() < 0.6 else ('shop', 'house')), 0.95)
def key_kind(x, y):
    if x > 272 and y < 232: return ('mansion', 'house')                             # Key Largo's millionaires' point
    r_ = rng.random()
    return 'house' if r_ < 0.55 else 'shack' if r_ < 0.7 else 'shop' if r_ < 0.82 else 'motel' if r_ < 0.92 else 'store'
for i, (x0, y0, x1, y1, nm) in enumerate(KEYS):
    cx, cy = (x0 + x1) // 2, (y0 + y1) // 2
    place(cx - 10, cy - 4, 'gas'); place(cx + 8, cy, 'store')
    if nm == 'MILE THUMB':
        place(cx - 20, cy, 'police'); place(cx + 20, cy + 6, 'safe')
        pack(KEYR[i], lambda x, y: 'shop' if rng.random() < 0.4 else 'house', 0.9)
    else:
        pack(KEYR[i], key_kind, 0.5)
# what's left inside a block: yards and gardens in the suburbs, squares downtown
droad = ndimage.distance_transform_edt(~road_mask())
inner = (M == WALK) & (droad >= 2)
dd_down = np.hypot(XX - DOWN[0], YY - DOWN[1])
M[inner & ~(PORT & (dd_down < 36))] = GRASS
M[inner & PORT & (dd_down < 36)] = t('plaza')
for _ in range(80):                                                      # pools in suburban yards
    x, y = ri(4, W - 6), ri(4, H - 6)
    if (M[y - 1:y + 3, x - 1:x + 3] == GRASS).all() and droad[y, x] >= 3 and URB[y, x]:
        M[y:y + 2, x:x + 2] = SHAL

# ================================================================ write
pal = np.array([c for _, c in TILES], dtype=np.uint8)
img = Image.fromarray(pal[M])
img.save(os.path.join(HERE, 'world.png'))
counts = {TILES[i][0]: int((M == i).sum()) for i in range(len(TILES))}
print('world.png %dx%d seed %d' % (W, H, SEED), {k: v for k, v in counts.items() if v})
blab, bn = ndimage.label(M == BRIDGE)
for i in range(1, bn + 1):
    ys, xs = np.where(blab == i)
    w_, h_ = xs.max() - xs.min() + 1, ys.max() - ys.min() + 1
    if min(w_, h_) > 4: print('NOT STRAIGHT bridge', i, 'x', xs.min(), xs.max(), 'y', ys.min(), ys.max())
lab, n = ndimage.label(road_mask())
print('bridges:', bn, ' road networks:', n, ' buildings:', int(sum(ndimage.label(M == i)[1] for i in range(PLOT0, len(TILES)))))
os.makedirs('/tmp/gt6', exist_ok=True)
img.resize((W * 2, H * 2), Image.NEAREST).save('/tmp/gt6/world_preview.png')
