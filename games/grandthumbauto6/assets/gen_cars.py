#!/usr/bin/env python3
"""Grand Thumb Auto VI — car models.

Each car is LOFTED: a smooth shell swept through cross-sections along its length,
so it has a real hood line, beltline, shoulder, tapering nose, wheel arches and a
sloping glasshouse instead of stacked boxes. Then the details: chrome bumpers,
headlights, tail lights, grille, mirrors, and wheels with spoked rims.

Writes, per car, <name>.obj + .mtl + .rig (parts: body, roof, decal, trim, 4 wheels).
body/roof are tinted with the car's paint at draw time, decal with a second colour
(two-tone police doors, racing stripes); trim carries glass, chrome, lights, rubber.
+Z forward, +Y up, metres, origin on the ground at the centre.

Re-run, then `mote bake games/grandthumbauto6`.
"""
import math, os

HERE = os.path.dirname(os.path.abspath(__file__))

# ------------------------------------------------------------------ mesh builder
class M:
    def __init__(s):
        s.V = []; s.F = []          # F: [part, mtl, a, b, c]
    def v(s, p):
        s.V.append(tuple(p)); return len(s.V)
    def tri(s, part, mtl, a, b, c, out):
        """add a triangle whose normal points along `out` (a direction or a point
        to face away from, given as ('dir', vec) or ('from', point))"""
        A, B, C = s.V[a-1], s.V[b-1], s.V[c-1]
        n = cross(sub(B, A), sub(C, A))
        if out[0] == 'dir': d = out[1]
        else:
            cen = [(A[i]+B[i]+C[i])/3 for i in range(3)]; d = sub(cen, out[1])
        if dot(n, d) < 0: b, c = c, b
        s.F.append([part, mtl, a, b, c])
    def quad(s, part, mtl, a, b, c, d, out):
        s.tri(part, mtl, a, b, c, out); s.tri(part, mtl, a, c, d, out)
    def quad_raw(s, part, mtl, a, b, c, d):
        """winding as given: normal = (b-a) x (c-a)"""
        s.F.append([part, mtl, a, b, c]); s.F.append([part, mtl, a, c, d])

def loft_quad(m, part, mtl, A, B, j, left):
    """one band of a loft between ring A (front) and ring B (behind it). Rings run
    bottom -> top on the right side, so this winding faces out on the right; the
    mirrored left side takes the reverse winding. Consistent winding, never a guess
    from a centre point (that flipped faces on the tapering nose and tail)."""
    if left: m.quad_raw(part, mtl, A[j], A[j+1], B[j+1], B[j])
    else:    m.quad_raw(part, mtl, A[j], B[j], B[j+1], A[j+1])

def sub(a, b): return [a[i]-b[i] for i in range(3)]
def cross(u, w): return [u[1]*w[2]-u[2]*w[1], u[2]*w[0]-u[0]*w[2], u[0]*w[1]-u[1]*w[0]]
def dot(a, b): return sum(a[i]*b[i] for i in range(3))

def interp(pts, z):
    """smooth (cosine) interpolation through (z, value) control points"""
    if z <= pts[0][0]: return pts[0][1]
    for (z0, a), (z1, b) in zip(pts, pts[1:]):
        if z <= z1:
            t = (z - z0) / (z1 - z0) if z1 > z0 else 0
            t = (1 - math.cos(t * math.pi)) / 2
            return a + (b - a) * t
    return pts[-1][1]

def box(m, part, mtl, c, h, bottom=True):
    x0, x1 = c[0]-h[0], c[0]+h[0]; y0, y1 = c[1]-h[1], c[1]+h[1]; z0, z1 = c[2]-h[2], c[2]+h[2]
    p = [m.v((x0,y0,z0)), m.v((x1,y0,z0)), m.v((x1,y0,z1)), m.v((x0,y0,z1)),
         m.v((x0,y1,z0)), m.v((x1,y1,z0)), m.v((x1,y1,z1)), m.v((x0,y1,z1))]
    faces = [(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7),(4,5,6,7)] + ([(3,2,1,0)] if bottom else [])
    for a,b,cc,d in faces: m.quad(part, mtl, p[a], p[b], p[cc], p[d], ('from', c))

def panel(m, part, mtl, pts, out):
    """flat polygon (fan) facing `out`"""
    ids = [m.v(p) for p in pts]
    for i in range(1, len(ids)-1): m.tri(part, mtl, ids[0], ids[i], ids[i+1], ('dir', out))

# ------------------------------------------------------------------ the loft
def section(hw_low, hw_belt, y_bot, y_sill, y_belt, y_top, shoulder=0.86):
    """right half of a body cross-section, bottom centre -> top centre (x, y)"""
    return [(0.0, y_bot), (hw_low*0.9, y_bot), (hw_low, y_sill),
            (hw_belt, y_belt-0.14), (hw_belt*0.985, y_belt),
            (hw_belt*shoulder, y_top-0.025), (hw_belt*0.5, y_top), (0.0, y_top)]

def loft_body(m, spec):
    """the lower body shell: nose to tail"""
    zs = spec['stations']
    wheels = spec['wheels']; wr = spec['wr']
    rings = []
    for z in zs:
        hw_belt = interp(spec['width'], z)
        for wz in wheels:                       # flared arches: exaggerated, so they read small
            d = abs(z - wz)
            if d < wr * 1.6: hw_belt += spec.get('flare', 0.05) * (0.5 + 0.5 * math.cos(math.pi * d / (wr * 1.6)))
        hw_low = hw_belt * spec.get('tuck', 0.94)
        top = interp(spec['top'], z)
        belt = min(interp(spec['belt'], z), top - 0.03)
        sill = spec['sill']
        bot = spec['bottom']
        # wheel arches: lift the lower edge round each wheel
        for wz in wheels:
            d = abs(z - wz)
            ra = wr + 0.09
            if d < ra:
                arch = math.sqrt(ra*ra - d*d)
                y_arch = spec['axle'] + arch
                bot = max(bot, min(y_arch, belt - 0.12))
                sill = max(sill, min(y_arch + 0.02, belt - 0.1))
        sec = section(hw_low, hw_belt, bot, max(sill, bot + 0.02), belt, top, spec.get('shoulder', 0.86))
        rings.append((z, sec))
    n = len(rings[0][1])
    ids = []
    for z, sec in rings:
        right = [m.v((x, y, z)) for (x, y) in sec]
        left = [m.v((-x, y, z)) for (x, y) in sec]
        ids.append((right, left, sec))
    for k in range(len(rings) - 1):
        (r0, l0, s0), (r1, l1, s1) = ids[k], ids[k+1]
        zc = (rings[k][0] + rings[k+1][0]) / 2
        ymid = (s0[0][1] + s0[-1][1]) / 2
        for j in range(n - 1):
            # bands: 0-1 floor, 1-2 sill (dark), 2.. paint
            part, mtl = ('body', 'body')
            if j <= 1: part, mtl = ('trim', 'dark')
            dec = spec.get('decal_band')
            if dec and j in (2, 3) and dec[0] <= zc <= dec[1]: part, mtl = ('decal', 'decal')
            stripe = spec.get('stripe')
            if stripe and j == n - 2: part, mtl = ('decal', 'decal')
            loft_quad(m, part, mtl, r0, r1, j, False)
            loft_quad(m, part, mtl, l0, l1, j, True)
    # end caps: rings run front (+z) to back, so the first cap is the nose
    for k, sgn in ((0, 1), (len(rings)-1, -1)):
        r, l, sec = ids[k]
        ring = r + l[::-1]
        for i in range(1, len(ring) - 1):
            m.tri('body', 'body', ring[0], ring[i], ring[i+1], ('dir', (0, 0, sgn)))
    return rings

def loft_cabin(m, spec):
    """glasshouse: windscreen, roof, rear screen and side glass. The section has a
    roof rail (body colour) between the side glass and the roof, so every window is
    framed, and the side glass is two bands: dark below, a sky reflection above."""
    g = spec['cabin']
    zs = g['stations']                 # (z, height above the body top at the centre)
    rows = []
    for z, h in zs:
        top = interp(spec['top'], z)
        hw = interp(spec['width'], z) * g.get('base_w', 0.84)
        rw = hw * g.get('roof_w', 0.8)
        y0 = top - 0.005
        y1 = y0 + h
        crown = g.get('crown', 0.02) * (h > 0.05)
        sec = [(hw, y0), (hw + (rw - hw) * 0.55, y0 + h * 0.55), (rw, y1),
               (rw * 0.86, y1 + crown * 0.6), (0.0, y1 + crown)]
        rows.append((z, sec))
    ids = []
    for z, sec in rows:
        ids.append(([m.v((x, y, z)) for x, y in sec], [m.v((-x, y, z)) for x, y in sec]))
    roof_from, roof_to = sorted(g['roof'])
    for k in range(len(rows) - 1):
        zc = (rows[k][0] + rows[k+1][0]) / 2
        y_mid = rows[k][1][0][1]
        (r0, l0), (r1, l1) = ids[k], ids[k+1]
        on_roof = roof_from <= zc <= roof_to
        for j in range(4):
            if j == 0: part, mtl = ('trim', 'glass')                    # side glass, lower
            elif j == 1: part, mtl = ('trim', 'glass2')                 # side glass, sky reflection
            elif j == 2: part, mtl = ('roof', 'body')                   # roof rail / pillar
            else: part, mtl = (('roof', 'body') if on_roof else ('trim', 'glass2' if k % 2 else 'glass'))
            loft_quad(m, part, mtl, r0, r1, j, False)
            loft_quad(m, part, mtl, l0, l1, j, True)

def wheel(m, part, c, r, w, rim='rim'):
    """tyre with a 5-spoke rim on the outside face"""
    n = 10
    side = 1 if c[0] > 0 else -1
    xo, xi = c[0] + side * w / 2, c[0] - side * w / 2
    O = []; I = []
    for i in range(n):
        a = 2 * math.pi * i / n
        y = c[1] + r * math.cos(a); z = c[2] + r * math.sin(a)
        O.append(m.v((xo, y, z))); I.append(m.v((xi, y, z)))
    for i in range(n):
        j = (i + 1) % n
        m.quad(part, 'tire', O[i], I[i], I[j], O[j], ('from', c))
    # sidewall ring (tyre) then the rim disc, slightly inset
    xr = xo - side * 0.012
    rr = r * 0.68
    R = [m.v((xr, c[1] + rr * math.cos(2*math.pi*i/n), c[2] + rr * math.sin(2*math.pi*i/n))) for i in range(n)]
    for i in range(n):
        j = (i + 1) % n
        m.quad(part, 'tire', O[i], O[j], R[j], R[i], ('dir', (side, 0, 0)))
    # rim: dark well with five bright spokes and a hub
    hub = m.v((xr + side * 0.01, c[1], c[2]))
    for i in range(n):
        j = (i + 1) % n
        m.tri(part, 'rimdark', hub, R[i], R[j], ('dir', (side, 0, 0)))
    for s in range(5):
        a = 2 * math.pi * s / 5
        a0, a1 = a - 0.16, a + 0.16
        p0 = (xr + side * 0.02, c[1] + 0.06 * math.cos(a), c[2] + 0.06 * math.sin(a))
        p1 = (xr + side * 0.02, c[1] + rr * 0.95 * math.cos(a0), c[2] + rr * 0.95 * math.sin(a0))
        p2 = (xr + side * 0.02, c[1] + rr * 0.95 * math.cos(a1), c[2] + rr * 0.95 * math.sin(a1))
        a_, b_, c_ = m.v(p0), m.v(p1), m.v(p2)
        m.tri(part, rim, a_, b_, c_, ('dir', (side, 0, 0)))
    hc = [m.v((xr + side * 0.025, c[1] + 0.07 * math.cos(2*math.pi*i/6), c[2] + 0.07 * math.sin(2*math.pi*i/6))) for i in range(6)]
    for i in range(1, 5): m.tri(part, rim, hc[0], hc[i], hc[i+1], ('dir', (side, 0, 0)))

def details(m, spec, rings):
    nose_z, nose = rings[0][0], rings[0][1]
    tail_z, tail = rings[-1][0], rings[-1][1]
    def y_at(sec, frac):  # height between sill and belt on an end ring
        return sec[2][1] + (sec[4][1] - sec[2][1]) * frac
    nw = nose[4][0]; tw = tail[4][0]
    # headlights: two wide lamps high on the nose, grille between
    hy = y_at(nose, spec.get('lamp_y', 0.72)); lh = spec.get('lamp_h', 0.075)
    for s in (-1, 1):
        x0, x1 = s * nw * 0.42, s * nw * 0.9
        panel(m, 'trim', 'lamp', [(x0, hy - lh, nose_z + 0.006), (x1, hy - lh, nose_z + 0.006),
                                  (x1, hy + lh, nose_z + 0.006), (x0, hy + lh, nose_z + 0.006)], (0, 0, 1))
    gy = y_at(nose, 0.38)
    panel(m, 'trim', 'grille', [(-nw * 0.38, gy - 0.07, nose_z + 0.006), (nw * 0.38, gy - 0.07, nose_z + 0.006),
                                (nw * 0.38, gy + 0.08, nose_z + 0.006), (-nw * 0.38, gy + 0.08, nose_z + 0.006)], (0, 0, 1))
    # tail lights: a full-width strip with a dark centre
    ty = y_at(tail, spec.get('tail_y', 0.7)); th = 0.06
    for s in ((-1, 1) if not spec.get('fins') else ()):
        x0, x1 = s * tw * 0.3, s * tw * 0.92
        panel(m, 'trim', 'tail', [(x0, ty - th, tail_z - 0.006), (x1, ty - th, tail_z - 0.006),
                                  (x1, ty + th, tail_z - 0.006), (x0, ty + th, tail_z - 0.006)], (0, 0, -1))
    if not spec.get('fins'): panel(m, 'trim', 'dark', [(-tw * 0.3, ty - th * 0.6, tail_z - 0.006), (tw * 0.3, ty - th * 0.6, tail_z - 0.006),
                              (tw * 0.3, ty + th * 0.6, tail_z - 0.006), (-tw * 0.3, ty + th * 0.6, tail_z - 0.006)], (0, 0, -1))
    # bumpers
    bm = spec.get('bumper', 'chrome')
    by = spec['sill'] + 0.06
    box(m, 'trim', bm, (0, by, nose_z + 0.03), (nw * 0.97, 0.055, 0.05))
    box(m, 'trim', bm, (0, by, tail_z - 0.03), (tw * 0.97, 0.055, 0.05))
    # mirrors at the base of the windscreen
    if 'cabin' in spec:
        zA = spec['cabin']['stations'][0][0]
        yb = interp(spec['top'], zA) + 0.06
        hw = interp(spec['width'], zA)
        for s in (-1, 1):
            box(m, 'trim', 'dark', (s * (hw + 0.06), yb, zA - 0.05), (0.07, 0.04, 0.05))

def convertible_interior(m, spec):
    """open cockpit: dark tub floor, two seats, a steering wheel, windscreen frame"""
    z0, z1 = spec['tub']
    ytop = interp(spec['top'], (z0 + z1) / 2)
    hw = interp(spec['width'], (z0 + z1) / 2) * 0.82
    panel(m, 'trim', 'interior', [(-hw, ytop - 0.16, z0), (hw, ytop - 0.16, z0), (hw, ytop - 0.16, z1), (-hw, ytop - 0.16, z1)], (0, 1, 0))
    for s in (-1, 1):
        box(m, 'trim', 'seat', (s * hw * 0.48, ytop - 0.05, z0 + 0.42), (hw * 0.36, 0.12, 0.16))
        box(m, 'trim', 'seat', (s * hw * 0.48, ytop + 0.12, z0 + 0.25), (hw * 0.34, 0.2, 0.05))
    # windscreen: a raked glass pane with a chrome frame
    zA = z1 + 0.02
    yA = interp(spec['top'], zA)
    hwA = interp(spec['width'], zA) * 0.86
    top_z, top_y = zA - 0.32, yA + 0.38
    panel(m, 'trim', 'glass', [(-hwA, yA, zA), (hwA, yA, zA), (hwA * 0.95, top_y, top_z), (-hwA * 0.95, top_y, top_z)], (0, 0.6, 1))
    box(m, 'trim', 'chrome', (0, top_y + 0.01, top_z), (hwA * 0.96, 0.012, 0.02))
    box(m, 'trim', 'dark', (0.32 * (1 if spec.get('lhd', True) else -1) * -1, ytop + 0.1, z1 - 0.18), (0.15, 0.13, 0.015))

# ------------------------------------------------------------------ the cars
def stations(front, rear, n_mid=8):
    """dense at both ends so noses and tails round off, even in the middle"""
    L = front - rear
    ends = [0.0, 0.04, 0.12, 0.22]
    zs = [front - e for e in ends]
    for i in range(1, n_mid):
        zs.append(front - 0.22 - (L - 0.44) * i / n_mid)
    zs += [rear + e for e in reversed(ends)]
    return sorted(set(round(z, 4) for z in zs), reverse=True)

CARS = {}

# Bayside: a classic open-top cruiser — long hood, low deck, chrome everywhere
CARS['bayside'] = dict(
    stations=stations(2.35, -2.35), wheels=(1.45, -1.45), wr=0.37, axle=0.37,
    bottom=0.22, sill=0.3,
    width=[(2.35, 0.78), (2.2, 0.88), (1.5, 0.93), (-1.6, 0.94), (-2.2, 0.9), (-2.35, 0.82)],
    top=[(2.35, 0.78), (2.1, 0.88), (0.6, 0.94), (0.3, 0.92), (-0.9, 0.9), (-1.4, 0.93), (-2.35, 0.9)],
    belt=[(2.35, 0.72), (0.0, 0.86), (-2.35, 0.86)],
    tub=(-1.35, 0.25), lamp_y=0.75, tail_y=0.72, open_top=True, fins=True)

# Stinger: a low wedge supercar with a wing
CARS['stinger'] = dict(
    stations=stations(2.25, -2.2), wheels=(1.35, -1.32), wr=0.38, axle=0.38,
    bottom=0.16, sill=0.24, shoulder=0.8,
    width=[(2.25, 0.74), (2.0, 0.92), (1.3, 0.98), (0.0, 0.93), (-1.3, 1.0), (-2.0, 0.96), (-2.2, 0.86)],
    top=[(2.25, 0.5), (2.0, 0.58), (1.1, 0.72), (0.6, 0.78), (-1.6, 0.86), (-2.2, 0.82)],
    belt=[(2.25, 0.46), (1.2, 0.66), (-2.2, 0.74)],
    cabin=dict(stations=[(0.65, 0.0), (0.2, 0.28), (-0.15, 0.4), (-0.75, 0.4), (-1.35, 0.14), (-1.6, 0.0)],
               roof=(-0.8, -0.1), base_w=0.8, roof_w=0.78),
    stripe=True, lamp_y=0.6, tail_y=0.65, wing=True, bumper='dark')

# Gulfstream: a long-hood fastback muscle car
CARS['gulfstream'] = dict(
    stations=stations(2.45, -2.4), wheels=(1.55, -1.5), wr=0.39, axle=0.39,
    bottom=0.2, sill=0.3, shoulder=0.9,
    width=[(2.45, 0.84), (2.3, 0.92), (1.6, 0.95), (-1.6, 0.97), (-2.3, 0.93), (-2.4, 0.86)],
    top=[(2.45, 0.8), (2.2, 0.86), (0.6, 0.9), (-2.4, 0.86)],
    belt=[(2.45, 0.74), (-2.4, 0.8)],
    cabin=dict(stations=[(0.55, 0.0), (0.15, 0.36), (-0.6, 0.42), (-1.0, 0.4), (-1.9, 0.08), (-2.15, 0.0)],
               roof=(-1.0, -0.0), base_w=0.84, roof_w=0.74),
    stripe=True, lamp_y=0.7, tail_y=0.68)

# Keymaster: a tall, square-shouldered SUV
CARS['keymaster'] = dict(
    stations=stations(2.4, -2.4), wheels=(1.5, -1.5), wr=0.44, axle=0.44,
    bottom=0.34, sill=0.46, shoulder=0.93, tuck=0.97,
    width=[(2.4, 0.86), (2.2, 0.95), (-2.2, 0.96), (-2.4, 0.9)],
    top=[(2.4, 1.02), (2.0, 1.12), (0.9, 1.16), (-2.4, 1.16)],
    belt=[(2.4, 0.98), (-2.4, 1.1)],
    cabin=dict(stations=[(0.95, 0.0), (0.45, 0.48), (0.2, 0.56), (-2.0, 0.56), (-2.25, 0.5), (-2.38, 0.0)],
               roof=(0.2, -2.15), base_w=0.9, roof_w=0.88, crown=0.0),
    lamp_y=0.8, tail_y=0.78, bumper='dark', roofrack=True)

# Shrimper: a pickup with an open bed
CARS['shrimper'] = dict(
    stations=stations(2.6, -2.6), wheels=(1.65, -1.6), wr=0.43, axle=0.43,
    bottom=0.32, sill=0.44, shoulder=0.94, tuck=0.97,
    width=[(2.6, 0.86), (2.4, 0.95), (-2.6, 0.95)],
    top=[(2.6, 1.0), (2.3, 1.08), (0.6, 1.1), (-0.95, 1.1), (-1.02, 0.74), (-2.6, 0.74)],
    belt=[(2.6, 0.96), (-0.9, 1.04), (-1.0, 0.7), (-2.6, 0.7)],
    cabin=dict(stations=[(0.65, 0.0), (0.25, 0.55), (0.0, 0.6), (-0.85, 0.6), (-0.95, 0.0)],
               roof=(0.0, -0.9), base_w=0.9, roof_w=0.86, crown=0.0),
    bed=(-1.0, -2.55), lamp_y=0.8, tail_y=0.72)

# Cruiser: a police sedan — black and white doors, light bar
CARS['cruiser'] = dict(
    stations=stations(2.45, -2.45), wheels=(1.5, -1.5), wr=0.39, axle=0.39,
    bottom=0.22, sill=0.32, shoulder=0.88,
    width=[(2.45, 0.82), (2.25, 0.9), (-2.25, 0.92), (-2.45, 0.86)],
    top=[(2.45, 0.8), (2.1, 0.88), (0.9, 0.92), (-1.6, 0.92), (-2.45, 0.9)],
    belt=[(2.45, 0.76), (-2.45, 0.84)],
    cabin=dict(stations=[(0.95, 0.0), (0.4, 0.42), (0.05, 0.48), (-0.95, 0.48), (-1.45, 0.24), (-1.65, 0.0)],
               roof=(0.05, -1.0), base_w=0.86, roof_w=0.8),
    decal_band=(-1.2, 1.1), lamp_y=0.72, tail_y=0.7, lightbar=True)

# Breeze: a small rounded hatchback, cute and nippy
CARS['breeze'] = dict(
    stations=stations(1.95, -1.9, 6), wheels=(1.22, -1.2), wr=0.33, axle=0.33,
    bottom=0.2, sill=0.3, shoulder=0.84,
    width=[(1.95, 0.74), (1.6, 0.84), (-1.5, 0.86), (-1.9, 0.8)],
    top=[(1.95, 0.7), (1.55, 0.82), (-1.9, 0.86)],
    belt=[(1.95, 0.66), (-1.9, 0.84)],
    cabin=dict(stations=[(0.95, 0.0), (0.4, 0.46), (0.05, 0.56), (-1.45, 0.55), (-1.8, 0.22), (-1.88, 0.0)],
               roof=(0.05, -1.45), base_w=0.88, roof_w=0.82),
    lamp_y=0.72, tail_y=0.75)

# Cabbie: the Keys' yellow taxi, a checker band and a roof sign
CARS['cabbie'] = dict(
    stations=stations(2.4, -2.4), wheels=(1.5, -1.5), wr=0.37, axle=0.37,
    bottom=0.22, sill=0.32, shoulder=0.88,
    width=[(2.4, 0.8), (2.2, 0.9), (-2.2, 0.91), (-2.4, 0.85)],
    top=[(2.4, 0.78), (2.05, 0.88), (-2.4, 0.88)],
    belt=[(2.4, 0.74), (-2.4, 0.82)],
    cabin=dict(stations=[(0.9, 0.0), (0.35, 0.44), (0.0, 0.5), (-1.0, 0.5), (-1.45, 0.25), (-1.65, 0.0)],
               roof=(0.0, -1.0), base_w=0.86, roof_w=0.8),
    decal_band=(-1.6, 1.4), lamp_y=0.72, tail_y=0.7, taxisign=True)

# Dune: a beach buggy, open with a roll bar and fat tyres
CARS['dune'] = dict(
    stations=stations(2.0, -1.85, 6), wheels=(1.25, -1.2), wr=0.35, axle=0.35,
    bottom=0.26, sill=0.34, tuck=0.9, flare=0.08,
    width=[(2.0, 0.7), (1.7, 0.82), (-1.5, 0.86), (-1.85, 0.8)],
    top=[(2.0, 0.74), (1.6, 0.86), (0.5, 0.9), (-1.85, 0.9)],
    belt=[(2.0, 0.7), (0.0, 0.84), (-1.85, 0.84)],
    tub=(-1.1, 0.2), lamp_y=0.7, tail_y=0.7, open_top=True, rollbar=True, bumper='dark')

# Surfvan: a tall two-tone camper with a window band
CARS['surfvan'] = dict(
    stations=stations(2.35, -2.35), wheels=(1.55, -1.55), wr=0.4, axle=0.4,
    bottom=0.3, sill=0.42, shoulder=0.95, tuck=0.97,
    width=[(2.35, 0.86), (2.15, 0.95), (-2.2, 0.96), (-2.35, 0.92)],
    top=[(2.35, 0.98), (1.9, 1.1), (-2.35, 1.12)],
    belt=[(2.35, 0.94), (-2.35, 1.06)],
    cabin=dict(stations=[(1.75, 0.0), (1.35, 0.62), (1.1, 0.74), (-2.2, 0.74), (-2.32, 0.0)],
               roof=(1.1, -2.2), base_w=0.96, roof_w=0.94, crown=0.02),
    decal_band=(-2.4, 2.4), lamp_y=0.75, tail_y=0.75, bumper='dark')

def build(name, spec):
    m = M()
    rings = loft_body(m, spec)
    if spec.get('open_top'): convertible_interior(m, spec)
    elif 'cabin' in spec: loft_cabin(m, spec)
    details(m, spec, rings)
    if spec.get('wing'):
        zt = rings[-1][0] + 0.22; yt = interp(spec['top'], zt + 0.1) + 0.22; hw = interp(spec['width'], zt) * 0.95
        box(m, 'decal', 'decal', (0, yt, zt), (hw, 0.02, 0.13))
        for s in (-1, 1): box(m, 'trim', 'dark', (s * hw * 0.62, yt - 0.11, zt + 0.02), (0.025, 0.1, 0.05), False)
    if spec.get('lightbar'):
        y = 0.92 + 0.48 + 0.02
        box(m, 'trim', 'lbred', (0.28, y + 0.05, -0.45), (0.26, 0.045, 0.09))
        box(m, 'trim', 'lbblue', (-0.28, y + 0.05, -0.45), (0.26, 0.045, 0.09))
    if spec.get('fins'):
        # the late-fifties rear: raked fins with twin bullet lamps, a full-width
        # chrome grille, and round chrome lamp pods at the corners
        zt = spec['stations'][-1]; zf = -0.7
        for sx in (-1, 1):
            hw = interp(spec['width'], zt) * 0.9
            xi, xo = sx * (hw - 0.05), sx * hw
            yb0, yb1 = interp(spec['top'], zf) - 0.02, interp(spec['top'], zt) - 0.02
            ya = yb1 + 0.5                                   # the fin's tip, over the tail
            za = zt - 0.08
            for x, o in ((xo, sx), (xi, -sx)):                # the two faces of the blade
                panel(m, 'body', 'body', [(x, yb0, zf), (x, yb1, zt), (x, ya, za)], (o, 0, 0))
            # its raked top edge and back
            m.quad('body', 'body', m.v((xi, yb0, zf)), m.v((xo, yb0, zf)), m.v((xo, ya, za)), m.v((xi, ya, za)), ('dir', (0, 1, 0.4)))
            m.quad('body', 'body', m.v((xo, yb1, zt)), m.v((xi, yb1, zt)), m.v((xi, ya, za)), m.v((xo, ya, za)), ('dir', (0, 0, -1)))
            # twin bullet lamps on the fin
            for yl in (yb1 + 0.13, yb1 + 0.27):
                xc = (xi + xo) / 2
                panel(m, 'trim', 'tail', [(xc - 0.06, yl - 0.04, zt - 0.03), (xc + 0.06, yl - 0.04, zt - 0.03), (xc + 0.06, yl + 0.04, zt - 0.03), (xc - 0.06, yl + 0.04, zt - 0.03)], (0, 0, -1))
            # the corner pod: a chrome ring with a lamp in it
            hwp = interp(spec['width'], zt) * 0.82
            cy = spec['sill'] + 0.22
            pts = [(sx * hwp + 0.13 * math.cos(a * math.pi / 3), cy + 0.13 * math.sin(a * math.pi / 3), zt - 0.03) for a in range(6)]
            panel(m, 'trim', 'chrome', pts, (0, 0, -1))
            pts = [(sx * hwp + 0.075 * math.cos(a * math.pi / 3), cy + 0.075 * math.sin(a * math.pi / 3), zt - 0.04) for a in range(6)]
            panel(m, 'trim', 'tail', pts, (0, 0, -1))
        # the grille between the pods: chrome with dark slots
        hwg = interp(spec['width'], zt) * 0.66
        y0, y1 = spec['sill'] + 0.13, spec['sill'] + 0.34
        panel(m, 'trim', 'chrome', [(-hwg, y0, zt - 0.02), (hwg, y0, zt - 0.02), (hwg, y1, zt - 0.02), (-hwg, y1, zt - 0.02)], (0, 0, -1))
        for k in range(5):
            x0 = -hwg + 0.05 + k * (2 * hwg - 0.1) / 5
            panel(m, 'trim', 'dark', [(x0, y0 + 0.04, zt - 0.05), (x0 + 0.13, y0 + 0.04, zt - 0.05), (x0 + 0.13, y1 - 0.04, zt - 0.05), (x0, y1 - 0.04, zt - 0.05)], (0, 0, -1))
        box(m, 'trim', 'chrome', (0, y1 + 0.03, zt - 0.02), (hwg + 0.1, 0.02, 0.03), False)
    if spec.get('taxisign'):
        y = interp(spec['top'], -0.5) + 0.5
        box(m, 'trim', 'lamp', (0, y + 0.12, -0.5), (0.32, 0.1, 0.12))
        box(m, 'trim', 'dark', (0, y + 0.01, -0.5), (0.34, 0.02, 0.14), False)
    if spec.get('rollbar'):
        zr = -0.45; y0 = interp(spec['top'], zr); hw = interp(spec['width'], zr) * 0.78
        for sx in (-1, 1): box(m, 'trim', 'dark', (sx * hw, y0 + 0.36, zr), (0.04, 0.36, 0.04), False)
        box(m, 'trim', 'dark', (0, y0 + 0.72, zr), (hw + 0.04, 0.04, 0.04), False)
        box(m, 'trim', 'lamp', (0, y0 + 0.8, zr), (0.28, 0.05, 0.05))
    if spec.get('roofrack'):
        y = 1.16 + 0.56
        for s in (-1, 1): box(m, 'trim', 'chrome', (s * 0.68, y + 0.03, -0.9), (0.025, 0.025, 1.1), False)
    if spec.get('bed'):
        z0, z1 = spec['bed']; zb = (z0 + z1) / 2; hl = (z0 - z1) / 2
        yf = interp(spec['top'], zb) + 0.004
        hw = interp(spec['width'], zb)
        panel(m, 'trim', 'interior', [(-hw * 0.9, yf, z0), (hw * 0.9, yf, z0), (hw * 0.9, yf, z1), (-hw * 0.9, yf, z1)], (0, 1, 0))
        for sx in (-1, 1):
            box(m, 'body', 'body', (sx * (hw - 0.05), yf + 0.17, zb), (0.05, 0.17, hl + 0.05), False)
        box(m, 'body', 'body', (0, yf + 0.17, z1 - 0.02), (hw - 0.02, 0.17, 0.05), False)
        box(m, 'trim', 'chrome', (0, yf + 0.36, z1 - 0.02), (hw - 0.02, 0.015, 0.055), False)
    for wn, (sx, wz) in (('wheel_fl', (1, spec['wheels'][0])), ('wheel_fr', (-1, spec['wheels'][0])),
                         ('wheel_rl', (1, spec['wheels'][1])), ('wheel_rr', (-1, spec['wheels'][1]))):
        hw = interp(spec['width'], wz) * spec.get('tuck', 0.94)
        wheel(m, wn, (sx * (hw - 0.1), spec['axle'], wz), spec['wr'], 0.24)
    return m

MTLS = {"body": (0.85, 0.85, 0.88), "decal": (0.96, 0.96, 0.98), "glass": (0.07, 0.1, 0.16), "glass2": (0.36, 0.5, 0.66),
        "dark": (0.09, 0.09, 0.1), "chrome": (0.82, 0.84, 0.88), "lamp": (1.0, 0.97, 0.82),
        "tail": (0.92, 0.08, 0.1), "grille": (0.05, 0.05, 0.06), "tire": (0.06, 0.06, 0.07),
        "rim": (0.86, 0.87, 0.9), "rimdark": (0.2, 0.2, 0.23), "interior": (0.32, 0.2, 0.14),
        "seat": (0.86, 0.82, 0.72), "seatdk": (0.12, 0.12, 0.14), "lbred": (1.0, 0.1, 0.1), "lbblue": (0.15, 0.35, 1.0)}
PARTS = ["body", "roof", "decal", "trim", "wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr"]

def write(name, m, spec):
    used = {}
    # every car keeps the same 8-part layout; a part this car has no use for gets
    # one tiny triangle hidden inside the body (the baker refuses empty parts)
    for part in PARTS:
        if not any(fc[0] == part for fc in m.F):
            a = m.v((0.0, 0.45, 0.0)); b = m.v((0.01, 0.45, 0.0)); c = m.v((0.0, 0.45, 0.01))
            m.F.append([part, 'dark', a, b, c])
    with open(os.path.join(HERE, "car_%s.mtl" % name), "w") as f:
        for k, (r, g, b) in MTLS.items(): f.write("newmtl %s\nKd %.3f %.3f %.3f\n\n" % (k, r, g, b))
    with open(os.path.join(HERE, "car_%s.obj" % name), "w") as f:
        f.write("# Grand Thumb Auto VI car '%s' (+Z fwd, +Y up, metres)\nmtllib car_%s.mtl\n" % (name, name))
        for x, y, z in m.V: f.write("v %.4f %.4f %.4f\n" % (x, y, z))
        for part in PARTS:
            faces = [fc for fc in m.F if fc[0] == part]
            if not faces:            # every part must exist so all cars share one layout
                faces = []
            f.write("o %s\n" % part); cur = None
            for _, mt, a, b, c in faces:
                if mt != cur: f.write("usemtl %s\n" % mt); cur = mt
                f.write("f %d %d %d\n" % (a, b, c))
            used[part] = len(faces)
    with open(os.path.join(HERE, "car_%s.rig" % name), "w") as f:
        f.write("# %s rig: body root; wheels pivot at their axles\n" % name)
        f.write("part body parent -1 pivot 0 0 0\n")
        for p in ("roof", "decal", "trim"): f.write("part %s parent body pivot 0 0 0\n" % p)
        wz = spec['wheels']
        for wn, sx, z in (('wheel_fl', 1, wz[0]), ('wheel_fr', -1, wz[0]), ('wheel_rl', 1, wz[1]), ('wheel_rr', -1, wz[1])):
            if wn in spec.get('pivots', {}):
                f.write("part %s parent body pivot %.3f %.3f %.3f\n" % ((wn,) + tuple(spec['pivots'][wn])))
                continue
            hw = interp(spec['width'], z) * spec.get('tuck', 0.94)
            f.write("part %s parent body pivot %.3f %.3f %.3f\n" % (wn, sx * (hw - 0.1), spec['axle'], z))
    return used

def build_lo(name, spec):
    """the traffic version (~100 tris): the same silhouette from a coarse loft —
    nose, middle and tail stations, a 5-point section, a cabin wedge, box wheels
    and the lamps — for cars beyond the near ones"""
    m = M()
    zs = spec['stations']; front, rear = zs[0], zs[-1]
    z_st = [front, front - 0.35, (front + rear) * 0.5, rear + 0.35, rear]
    rings = []
    for z in z_st:
        hw = interp(spec['width'], z); top = interp(spec['top'], z)
        belt = min(interp(spec['belt'], z), top - 0.03); bot = spec['bottom'] + 0.08
        sec = [(0.0, bot), (hw * 0.92, bot), (hw, belt), (hw * 0.82, top), (0.0, top)]
        if z in (front, rear): sec = [(x * 0.9, y if y < top else top - 0.06) for x, y in sec]
        rings.append(([m.v((x, y, z)) for x, y in sec], [m.v((-x, y, z)) for x, y in sec]))
    for k in range(len(rings) - 1):
        (r0, l0), (r1, l1) = rings[k], rings[k + 1]
        for j in range(4):
            part, mtl = ('trim', 'dark') if j == 0 else ('body', 'body')
            loft_quad(m, part, mtl, r0, r1, j, False)
            loft_quad(m, part, mtl, l0, l1, j, True)
    for k, sgn in ((0, 1), (len(rings) - 1, -1)):
        r, l = rings[k]; ring = r + l[::-1]
        for i in range(1, len(ring) - 1): m.tri('body', 'body', ring[0], ring[i], ring[i + 1], ('dir', (0, 0, sgn)))
    cab = spec.get('cabin')
    if cab and not spec.get('open_top'):
        st = cab['stations']; zf, zb = st[0][0], st[-1][0]
        zrf, zrb = cab['roof']
        yb = interp(spec['top'], (zf + zb) / 2)
        hb = interp(spec['width'], (zf + zb) / 2) * cab.get('base_w', 0.85)
        hr = hb * cab.get('roof_w', 0.8) / cab.get('base_w', 0.85) if cab.get('base_w') else hb * 0.9
        yr = yb + max(h for _, h in st)
        P = [m.v(p) for p in ((hb, yb, zf), (-hb, yb, zf), (-hb, yb, zb), (hb, yb, zb),
                              (hr, yr, zrf), (-hr, yr, zrf), (-hr, yr, zrb), (hr, yr, zrb))]
        c = (0, (yb + yr) / 2, (zf + zb) / 2)
        m.quad('trim', 'glass', P[0], P[1], P[5], P[4], ('from', c))
        m.quad('trim', 'glass', P[3], P[2], P[6], P[7], ('from', c))
        m.quad('trim', 'glass2', P[0], P[3], P[7], P[4], ('from', c))
        m.quad('trim', 'glass2', P[1], P[2], P[6], P[5], ('from', c))
        m.quad('roof', 'body', P[4], P[5], P[6], P[7], ('dir', (0, 1, 0)))
    else:
        z = (front + rear) * 0.5; hw = interp(spec['width'], z) * 0.8; y = interp(spec['top'], z)
        panel(m, 'roof', 'interior', [(-hw, y + 0.01, front * 0.3), (hw, y + 0.01, front * 0.3), (hw, y + 0.01, rear * 0.7), (-hw, y + 0.01, rear * 0.7)], (0, 1, 0))
    # lamps and tail lights as flat panels on the caps
    for sx in (-1, 1):
        hw = interp(spec['width'], front) * 0.9
        ly = spec.get('lamp_y', 0.7); ty = spec.get('tail_y', 0.7)
        panel(m, 'trim', 'lamp', [(sx * hw * 0.35, ly - 0.06, front + 0.01), (sx * hw * 0.8, ly - 0.06, front + 0.01), (sx * hw * 0.8, ly + 0.05, front + 0.01), (sx * hw * 0.35, ly + 0.05, front + 0.01)], (0, 0, 1))
        panel(m, 'trim', 'tail', [(sx * hw * 0.35, ty - 0.06, rear - 0.01), (sx * hw * 0.85, ty - 0.06, rear - 0.01), (sx * hw * 0.85, ty + 0.05, rear - 0.01), (sx * hw * 0.35, ty + 0.05, rear - 0.01)], (0, 0, -1))
    if spec.get('lightbar'):
        y = 0.92 + 0.48 + 0.02
        box(m, 'trim', 'lbred', (0.28, y + 0.05, -0.45), (0.26, 0.045, 0.09), False)
        box(m, 'trim', 'lbblue', (-0.28, y + 0.05, -0.45), (0.26, 0.045, 0.09), False)
    for wn, (sx, wz) in (('wheel_fl', (1, spec['wheels'][0])), ('wheel_fr', (-1, spec['wheels'][0])),
                         ('wheel_rl', (1, spec['wheels'][1])), ('wheel_rr', (-1, spec['wheels'][1]))):
        hw = interp(spec['width'], wz) * spec.get('tuck', 0.94)
        r = spec['wr']
        box(m, wn, 'tire', (sx * (hw - 0.1), spec['axle'], wz), (0.11, r * 0.92, r * 0.8), False)
    return m

def build_jetski():
    """a jet ski: a pointed planing hull, a raised deck (painted), a stripe, a
    dark saddle and handlebars. +Z is the nose. Same 8-part layout as the cars
    (the wheel parts are tiny placeholders) so it drives through the same code."""
    m = M()
    zs = [1.35, 1.15, 0.8, 0.3, -0.3, -0.9, -1.25]
    def sec(z):
        t = (1.35 - z) / 2.6
        hw = 0.12 + 0.43 * min(1.0, t * 2.2) - 0.06 * max(0.0, t - 0.8) * 3
        top = 0.38 + 0.12 * min(1.0, t * 3) - 0.08 * max(0.0, t - 0.75) * 4
        return [(0.0, 0.0 + 0.05 * (1 - min(1, t * 3))), (hw * 0.55, 0.06), (hw, 0.2), (hw * 0.96, top - 0.04), (hw * 0.6, top), (0.0, top + 0.02)]
    rings = []
    for z in zs:
        sc = sec(z)
        rings.append(([m.v((x, y, z)) for x, y in sc], [m.v((-x, y, z)) for x, y in sc]))
    for k in range(len(rings) - 1):
        (r0, l0), (r1, l1) = rings[k], rings[k + 1]
        for j in range(5):
            part, mtl = ('trim', 'dark') if j == 0 else ('decal', 'decal') if j == 2 else ('body', 'body')
            loft_quad(m, part, mtl, r0, r1, j, False)
            loft_quad(m, part, mtl, l0, l1, j, True)
    for k, sgn in ((0, 1), (len(rings) - 1, -1)):
        r, l = rings[k]; ring = r + l[::-1]
        for i in range(1, len(ring) - 1): m.tri('body', 'body', ring[0], ring[i], ring[i + 1], ('dir', (0, 0, sgn)))
    # the saddle, a steering column with bars, a windshield lip
    box(m, 'trim', 'seatdk', (0, 0.56, -0.45), (0.2, 0.07, 0.55))
    box(m, 'roof', 'body', (0, 0.6, 0.45), (0.14, 0.12, 0.16))
    box(m, 'trim', 'dark', (0, 0.75, 0.42), (0.36, 0.025, 0.03), False)
    box(m, 'trim', 'glass2', (0, 0.66, 0.68), (0.18, 0.06, 0.02), False)
    box(m, 'trim', 'tail', (0, 0.3, -1.27), (0.12, 0.04, 0.02), False)
    return m

JETSKI = dict(wheels=(0.8, -0.8), width=[(1.35, 0.3), (-1.25, 0.4)], axle=0.1)

def tube(m, part, mtl, rings, cap_front=True, cap_back=True):
    """a loft through rings of (z, [(x, y) right half, bottom -> top])"""
    ids = [([m.v((x, y, z)) for x, y in sec], [m.v((-x, y, z)) for x, y in sec]) for z, sec in rings]
    n = len(rings[0][1])
    for k in range(len(ids) - 1):
        (r0, l0), (r1, l1) = ids[k], ids[k + 1]
        for j in range(n - 1):
            mt = mtl(k, j) if callable(mtl) else mtl
            pt = part(k, j) if callable(part) else part
            loft_quad(m, pt, mt, r0, r1, j, False)
            loft_quad(m, pt, mt, l0, l1, j, True)
    for k, sgn, on in ((0, 1, cap_front), (len(ids) - 1, -1, cap_back)):
        if not on: continue
        r, l = ids[k]; ring = r + l[::-1]
        for i in range(1, len(ring) - 1):
            m.tri(part(0, 0) if callable(part) else part, 'body', ring[0], ring[i], ring[i + 1], ('dir', (0, 0, sgn)))

def slab(m, part, mtl, pts, y0, y1):
    """a flat plate (wing, tailplane) from a top-view outline, y0..y1 thick"""
    top = [m.v((x, y1, z)) for x, z in pts]; bot = [m.v((x, y0, z)) for x, z in pts]
    for i in range(1, len(pts) - 1):
        m.tri(part, mtl, top[0], top[i], top[i + 1], ('dir', (0, 1, 0)))
        m.tri(part, mtl, bot[0], bot[i + 1], bot[i], ('dir', (0, -1, 0)))
    for i in range(len(pts)):
        j = (i + 1) % len(pts)
        cx = sum(p[0] for p in pts) / len(pts); cz = sum(p[1] for p in pts) / len(pts)
        m.quad(part, mtl, bot[i], bot[j], top[j], top[i], ('from', (cx, (y0 + y1) / 2, cz)))

def strut(m, part, mtl, a, b, w):
    """a thin flat strut from a to b, seen from front and back"""
    p = [(a[0], a[1] - w, a[2]), (b[0], b[1] - w, b[2]), (b[0], b[1] + w, b[2]), (a[0], a[1] + w, a[2])]
    panel(m, part, mtl, [(x, y, z + 0.02) for x, y, z in p], (0, 0, 1))
    panel(m, part, mtl, [(x, y, z - 0.02) for x, y, z in p][::-1], (0, 0, -1))
    q = [(a[0], a[1], a[2] - w), (b[0], b[1], b[2] - w), (b[0], b[1], b[2] + w), (a[0], a[1], a[2] + w)]
    panel(m, part, mtl, q, (0, 1, 0)); panel(m, part, mtl, q[::-1], (0, -1, 0))

def build_plane():
    """the Skipper: a high-wing four-seater. +Z is the nose, wheels on the ground at
    y = 0. Parts: body/roof painted, decal the stripe, the prop on wheel_fl, the
    nose wheel on wheel_fr, the main wheels on wheel_rl/rr."""
    m = M()
    def sec(hw, y0, y1):
        r = min(hw, (y1 - y0) / 2) * 0.55
        return [(0.0, y0), (hw - r, y0), (hw, y0 + r), (hw, y1 - r), (hw - r, y1), (0.0, y1)]
    rings = [(3.55, sec(0.32, 0.95, 1.45)), (3.2, sec(0.5, 0.75, 1.62)), (2.2, sec(0.6, 0.62, 1.75)),
             (0.8, sec(0.62, 0.6, 2.05)), (-0.6, sec(0.6, 0.62, 2.0)), (-1.6, sec(0.42, 0.85, 1.78)),
             (-3.2, sec(0.2, 1.25, 1.66)), (-4.3, sec(0.1, 1.42, 1.62))]
    def mt(k, j):
        if j == 2 and 1 <= k <= 5: return 'decal'          # the stripe down the side
        if j == 3 and k in (2, 3): return 'glass'           # the side windows
        return 'body'
    tube(m, lambda k, j: 'decal' if mt(k, j) == 'decal' else 'trim' if mt(k, j) == 'glass' else 'body', mt, rings)
    # the windscreen: a raked panel from the cowl to the wing
    panel(m, 'trim', 'glass2', [(-0.55, 1.72, 2.25), (0.55, 1.72, 2.25), (0.52, 2.06, 1.2), (-0.52, 2.06, 1.2)], (0, 0.7, 0.7))
    # the wing: on top of the cabin, slightly tapered, the tips in the stripe colour
    slab(m, 'body', 'body', [(-5.4, 1.45), (5.4, 1.45), (5.4, 0.25), (-5.4, 0.25)], 2.05, 2.17)
    for sx in (-1, 1):
        slab(m, 'decal', 'decal', [(sx * 5.4, 1.45), (sx * 5.75, 1.35), (sx * 5.75, 0.35), (sx * 5.4, 0.25)][::sx], 2.05, 2.17)
        # the strut from the belly to under the wing
        strut(m, 'trim', 'dark', (sx * 0.6, 0.75, 0.8), (sx * 2.7, 2.05, 0.8), 0.04)
        # main gear leg
        strut(m, 'trim', 'dark', (sx * 0.55, 0.65, 0.55), (sx * 1.08, 0.26, 0.55), 0.04)
    # the tail: tailplane and fin
    slab(m, 'body', 'body', [(-1.9, -3.4), (1.9, -3.4), (1.6, -4.25), (-1.6, -4.25)], 1.48, 1.56)
    m_f = [(0.0, 1.6, -3.0), (0.0, 1.6, -4.35), (0.0, 2.75, -4.4), (0.0, 2.6, -3.85)]
    for side in (-1, 1):
        panel(m, 'decal', 'decal', [(side * 0.06, y, z) for _, y, z in m_f][::side], (side, 0, 0))
    # the prop: a spinner and two blades (spun on wheel_fl), and the wheels
    box(m, 'wheel_fl', 'chrome', (0, 1.2, 3.68), (0.12, 0.12, 0.12))
    box(m, 'wheel_fl', 'dark', (0, 1.2, 3.72), (0.08, 0.95, 0.03), False)
    wheel(m, 'wheel_fr', (0.06, 0.2, 2.7), 0.2, 0.12)
    box(m, 'trim', 'dark', (0, 0.55, 2.7), (0.03, 0.35, 0.04), False)
    wheel(m, 'wheel_rl', (1.15, 0.24, 0.55), 0.24, 0.14)
    wheel(m, 'wheel_rr', (-1.15, 0.24, 0.55), 0.24, 0.14)
    return m

PLANE = dict(wheels=(2.7, 0.55), width=[(3, 1.2), (-3, 1.2)], axle=0.24,
             pivots=dict(wheel_fl=(0, 1.2, 3.7), wheel_fr=(0.06, 0.2, 2.7), wheel_rl=(1.15, 0.24, 0.55), wheel_rr=(-1.15, 0.24, 0.55)))

def build_tank():
    """an old army tank: hull, tracks, turret and gun. +Z is the front. Painted
    olive (body/roof), the star in decal, the road wheels on the wheel parts."""
    m = M()
    # hull: a loft with a sloped glacis and a raked back
    def hs(hw, y0, y1): return [(0.0, y0), (hw * 0.9, y0), (hw, y0 + 0.25), (hw, y1), (0.0, y1)]
    tube(m, 'body', 'body', [(3.4, hs(1.3, 0.75, 0.95)), (2.7, hs(1.45, 0.5, 1.5)), (-2.8, hs(1.45, 0.5, 1.55)), (-3.2, hs(1.35, 0.6, 1.4))])
    # tracks: dark slabs either side with mudguards over them
    for sx in (-1, 1):
        box(m, 'trim', 'tire', (sx * 1.62, 0.55, 0.0), (0.32, 0.5, 3.25))
        box(m, 'body', 'body', (sx * 1.62, 1.12, 0.0), (0.36, 0.04, 3.35), False)
    # road wheels: four groups of two, spun as the 'wheels'
    for wn, sx, zz in (('wheel_fl', 1, 1.6), ('wheel_fr', -1, 1.6), ('wheel_rl', 1, -1.6), ('wheel_rr', -1, -1.6)):
        for dz in (-0.75, 0.75):
            wheel(m, wn, (sx * 1.98, 0.45, zz + dz), 0.36, 0.06, 'rimdark')
    # the turret and its gun
    tr = [(1.2, [(0.0, 1.55), (1.0, 1.55), (0.9, 2.25), (0.0, 2.3)]), (-1.0, [(0.0, 1.55), (1.15, 1.55), (1.05, 2.25), (0.0, 2.3)]),
          (-1.9, [(0.0, 1.6), (0.9, 1.6), (0.8, 2.2), (0.0, 2.25)])]
    tube(m, 'roof', 'body', tr)
    box(m, 'roof', 'body', (0, 1.95, 1.4), (0.32, 0.25, 0.3))                   # the mantlet
    box(m, 'trim', 'dark', (0, 1.98, 3.45), (0.09, 0.09, 1.9), False)           # the barrel
    box(m, 'trim', 'dark', (0, 1.98, 5.4), (0.13, 0.13, 0.12))                  # muzzle
    box(m, 'trim', 'dark', (0.45, 2.42, -0.4), (0.3, 0.12, 0.3))                # the hatch
    # a white star on each side of the turret
    for sx in (-1, 1):
        pts = []
        for k in range(10):
            a = math.pi / 2 + k * math.pi / 5
            r = 0.3 if k % 2 == 0 else 0.13
            pts.append((sx * 1.13, 1.92 + r * math.sin(a), -0.4 + sx * r * math.cos(a)))
        cx = (sx * 1.135, 1.92, -0.4)
        ids = [m.v(p) for p in pts]; c = m.v(cx)
        for i in range(10): m.tri('decal', 'decal', c, ids[i], ids[(i + 1) % 10], ('dir', (sx, 0, 0)))
    return m

TANK = dict(wheels=(1.6, -1.6), width=[(3, 1.82), (-3, 1.82)], axle=0.45, tuck=1.0,
            pivots=dict(wheel_fl=(1.98, 0.45, 1.6), wheel_fr=(-1.98, 0.45, 1.6), wheel_rl=(1.98, 0.45, -1.6), wheel_rr=(-1.98, 0.45, -1.6)))

if __name__ == "__main__":
    for name, spec in CARS.items():
        m = build(name, spec)
        used = write(name, m, spec)
        print("%-10s %4d tris  %s" % (name, len(m.F), used))
        ml = build_lo(name, spec)
        write(name + '_lo', ml, spec)
        print("%-10s %4d tris" % (name + '_lo', len(ml.F)))
    mj = build_jetski()
    write('jetski', mj, JETSKI)
    mp = build_plane(); write('skipper', mp, PLANE); print("%-10s %4d tris" % ('skipper', len(mp.F)))
    mt = build_tank(); write('tank', mt, TANK); print("%-10s %4d tris" % ('tank', len(mt.F)))
    print("%-10s %4d tris" % ('jetski', len(mj.F)))
