#!/usr/bin/env python3
"""Grand Thumb Auto VI — the Art Deco city: Ocean Drive hotels, streamline
corner buildings, stepped deco towers and glass condo towers with white balcony
bands. Low poly, but with the things that make the look: rounded corners,
eyebrow ledges over the windows, a raised centre bay with a fin or spire, café
awnings at street level, neon.

Each model comes twice: the full one (near) and a _mid one (massing and window
bands only) for the middle distance. Same parts as gen_props: walls (tinted
pastel), roof, accent (tinted), trim (fixed colours), glazing.
+Z is the street side, +Y up, metres, origin at the plot centre on the ground.

    python3 gen_deco.py      then   mote bake games/grandthumbauto6
"""
import math
from gen_props import M, box, panel, write_rig, PARTS

def prism_sides(m, part, mtl, pts, y0, y1, centre, closed=True):
    """walls along an outline (x, z) from y0 to y1, facing away from centre"""
    lo = [m.v((x, y0, z)) for x, z in pts]
    hi = [m.v((x, y1, z)) for x, z in pts]
    n = len(pts)
    for i in range(n if closed else n - 1):
        j = (i + 1) % n
        mx = (pts[i][0] + pts[j][0]) / 2; mz = (pts[i][1] + pts[j][1]) / 2
        out = (mx - centre[0], 0, mz - centre[1])
        m.quad(part, mtl, lo[i], lo[j], hi[j], hi[i], ('dir', out))

def prism(m, part, mtl, pts, y0, y1, top=True, top_part=None, top_mtl=None):
    cx = sum(p[0] for p in pts) / len(pts); cz = sum(p[1] for p in pts) / len(pts)
    prism_sides(m, part, mtl, pts, y0, y1, (cx, cz))
    if top:
        panel(m, top_part or part, top_mtl or mtl, [(x, y1, z) for x, z in pts], (0, 1, 0))

def rrect(hw, hd, r, seg=3, front_only=False, cz=0.0):
    """a rectangle (x +-hw, z +-hd) with rounded corners, counter-clockwise from above"""
    pts = []
    corners = [(hw, hd, 0.0), (-hw, hd, 0.5 * math.pi), (-hw, -hd, math.pi), (hw, -hd, 1.5 * math.pi)]
    for k, (x, z, a0) in enumerate(corners):
        rr = r if (not front_only or k < 2) else 0.0
        if rr <= 0:
            pts.append((x, z + cz)); continue
        sx = 1 if x > 0 else -1; sz = 1 if z > 0 else -1
        ccx, ccz = x - sx * rr, z - sz * rr
        for i in range(seg + 1):
            a = a0 + 0.5 * math.pi * i / seg
            pts.append((ccx + rr * math.cos(a), ccz + rr * math.sin(a) + cz))
    return pts[::-1] if False else pts

def front_arc(pts, zmin):
    """the street-facing run of an outline: points with z >= zmin, in order"""
    idx = [i for i, (x, z) in enumerate(pts) if z >= zmin]
    # rotate so the run is contiguous
    n = len(pts)
    start = next(i for i in idx if (i - 1) % n not in idx)
    run = []
    i = start
    while i in idx:
        run.append(pts[i]); i = (i + 1) % n
        if i == start: break
    return run

def ledge(m, part, mtl, run, y, out=0.55, t=0.14, centre=(0, 0)):
    """an eyebrow: a thin shelf sticking out along a run of wall"""
    cx, cz = centre
    outer = []
    for x, z in run:
        dx, dz = x - cx, z - cz
        L = math.hypot(dx, dz) or 1
        # push out along the local normal (approximated from the centre for rounded runs)
        outer.append((x + dx / L * out, z + dz / L * out))
    n = len(run)
    a_lo = [m.v((x, y, z)) for x, z in run]
    b_lo = [m.v((x, y, z)) for x, z in outer]
    b_hi = [m.v((x, y + t, z)) for x, z in outer]
    a_hi = [m.v((x, y + t, z)) for x, z in run]
    for i in range(n - 1):
        mx = (outer[i][0] + outer[i + 1][0]) / 2 - cx; mz = (outer[i][1] + outer[i + 1][1]) / 2 - cz
        m.quad(part, mtl, b_lo[i], b_lo[i + 1], b_hi[i + 1], b_hi[i], ('dir', (mx, 0, mz)))
        m.quad(part, mtl, a_hi[i], a_hi[i + 1], b_hi[i + 1], b_hi[i], ('dir', (0, 1, 0)))
        m.quad(part, mtl, a_lo[i], a_lo[i + 1], b_lo[i + 1], b_lo[i], ('dir', (0, -1, 0)))

def win(m, mtl, x0, x1, y0, y1, z, face=1):
    zf = z + 0.3 * face          # well proud of the wall: 10 cm z-fought at a distance
    panel(m, 'glazing', mtl, [(x0, y0, zf), (x1, y0, zf), (x1, y1, zf), (x0, y1, zf)], (0, 0, face))

def side_win(m, mtl, x, z0, z1, y0, y1, face):
    xf = x + 0.3 * face
    panel(m, 'glazing', mtl, [(xf, y0, z0), (xf, y0, z1), (xf, y1, z1), (xf, y1, z0)], (face, 0, 0))

def awnings(m, x0, x1, n, y, z, depth=1.3, drop=0.5):
    """café awnings: n sloped canopies in a row, painted accent"""
    w = (x1 - x0) / n
    for i in range(n):
        a0, a1 = x0 + i * w + 0.15, x0 + (i + 1) * w - 0.15
        a, b = m.v((a0, y, z)), m.v((a1, y, z))
        c, d = m.v((a1, y - drop, z + depth)), m.v((a0, y - drop, z + depth))
        m.quad('accent', 'accent', a, b, c, d, ('dir', (0, 1, 0.4)))
        m.quad('accent', 'accent', a, b, c, d, ('dir', (0, -1, -0.4)))
        # the valance: a short hanging strip
        e, f = m.v((a1, y - drop - 0.35, z + depth)), m.v((a0, y - drop - 0.35, z + depth))
        m.quad('accent', 'accent', d, c, e, f, ('dir', (0, 0, 1)))

def shopfront(m, x0, x1, z, h=2.7):
    win(m, 'glass2', x0, x1, 0.3, h, z)
    win(m, 'door', -0.7, 0.7, 0.0, 2.4, z + 0.06)

# ---------------------------------------------------------------- hotels
def ocean_hotel(full=True):
    """Ocean Drive deco hotel: a pastel block, a raised centre bay with fluted
    pilasters and a fin on top, eyebrows over every window, café awnings and a
    neon name sign"""
    m = M()
    hw, hd, fh, floors = 7.0, 6.0, 3.1, 4
    H = floors * fh
    zf = hd - 0.6                                   # main facade, the bay stands proud of it
    box(m, 'walls', 'walls', (0, H / 2, -0.3), (hw, H / 2, hd - 0.3), False)
    box(m, 'roof', 'roof', (0, H + 0.08, -0.3), (hw, 0.08, hd - 0.3), False)
    bw = 2.4
    box(m, 'walls', 'walls', (0, (H + 2.4) / 2, hd - 0.3), (bw, (H + 2.4) / 2, 0.3), False)   # the bay
    box(m, 'walls', 'walls', (0, H + 2.4 + 0.7, hd - 0.4), (bw * 0.6, 0.7, 0.25), False)       # stepped top
    box(m, 'accent', 'accent', (0, H + 2.4 + 1.4 + 1.6, hd - 0.45), (0.22, 1.6, 0.22), False)  # the fin
    # parapet steps at the corners of the main roof
    for sx in (-1, 1):
        box(m, 'walls', 'walls', (sx * (hw - 0.9), H + 0.5, zf - 0.3), (0.9, 0.5, 0.3), False)
    if full:
        # pilasters on the bay: accent strips running past the roof
        for sx in (-1, 1):
            box(m, 'accent', 'accent', (sx * (bw - 0.35), (H + 2.4) / 2 + 0.3, hd + 0.05), (0.14, (H + 2.4) / 2 + 0.3, 0.1), False)
        win(m, 'skyglass2', -0.9, 0.9, 3.6, H + 1.8, hd)                       # the bay's tall glass strip
        for f in range(1, floors):
            y = f * fh
            for x0 in (-hw + 0.7, -hw + 2.5, bw + 0.6, bw + 2.4):
                win(m, 'skyglass', x0, x0 + 1.2, y + 0.7, y + 2.1, zf)
            # eyebrows across each wing of the front and round the sides
            for sx in (-1, 1):
                xa, xb = (bw, hw) if sx > 0 else (-hw, -bw)
                ledge(m, 'trim', 'white', [(xa, zf), (xb, zf)], y + 2.3, out=0.5, centre=(0, -50))
                side_win(m, 'skyglass2', sx * hw, -hd + 1.5, -hd + 3.0, y + 0.7, y + 2.1, sx)
                side_win(m, 'skyglass2', sx * hw, -0.6, 0.9, y + 0.7, y + 2.1, sx)
        shopfront(m, -hw + 0.4, hw - 0.4, zf)
        awnings(m, -hw + 0.3, -bw - 0.1, 2, 3.0, zf)
        awnings(m, bw + 0.1, hw - 0.3, 2, 3.0, zf)
        # name sign across the bay, neon
        box(m, 'trim', 'neon', (0, 3.3, hd + 0.08), (bw - 0.5, 0.35, 0.06), False)
        box(m, 'trim', 'white', (0, 0.3, hd + 1.6), (bw + 0.2, 0.3, 0.15))  # planter wall
    else:
        for f in range(1, floors):
            y = f * fh
            win(m, 'glass', -hw + 0.5, -bw - 0.3, y + 0.7, y + 2.1, zf)
            win(m, 'glass', bw + 0.3, hw - 0.5, y + 0.7, y + 2.1, zf)
        win(m, 'glass2', -hw + 0.4, hw - 0.4, 0.3, 2.7, zf)
    return m

def streamline_hotel(full=True):
    """streamline moderne: rounded front corners, ribbon windows and eyebrow
    bands that wrap the curve, a round tower element at one corner"""
    m = M()
    hw, hd, fh, floors = 7.0, 6.0, 3.1, 4
    H = floors * fh
    seg = 3 if full else 2
    out = rrect(hw, hd, 2.6, seg, front_only=True)
    prism(m, 'walls', 'walls', out, 0, H, top=True, top_part='roof', top_mtl='roof')
    run = front_arc(out, -hd + 0.1)
    # the corner drum, a floor taller, with a flagpole
    drum = [(hw - 2.6 + 2.2 * math.cos(a), hd - 2.6 + 2.2 * math.sin(a)) for a in [i * 2 * math.pi / (6 if full else 5) for i in range(6 if full else 5)]]
    prism(m, 'accent', 'accent', drum, H, H + 2.2, top=True)
    if full:
        box(m, 'trim', 'white', (hw - 2.6, H + 3.6, hd - 2.6), (0.05, 1.4, 0.05), False)
        for f in range(1, floors):
            y = f * fh
            # ribbon glass round the front curve: one panel per run segment
            for i in range(len(run) - 1):
                (x0, z0), (x1, z1) = run[i], run[i + 1]
                if abs(z0 - z1) < 1e-3 and abs(x0 - x1) > 4:      # long straight front: split it
                    pass
                nx, nz = (z1 - z0), -(x1 - x0)
                L = math.hypot(nx, nz) or 1
                ox, oz = nx / L * 0.1, nz / L * 0.1
                if (nx * (x0 + x1) / 2 + nz * (z0 + z1) / 2) < 0: ox, oz = -ox, -oz
                panel(m, 'glazing', 'skyglass', [(x0 + ox, y + 0.8, z0 + oz), (x1 + ox, y + 0.8, z1 + oz),
                                              (x1 + ox, y + 2.1, z1 + oz), (x0 + ox, y + 2.1, z0 + oz)], (ox, 0, oz))
            ledge(m, 'trim', 'white', run, y + 2.35, out=0.55, centre=(0, 0))
        shopfront(m, -hw + 2.8, hw - 2.8, hd)
        awnings(m, -hw + 2.8, hw - 2.8, 3, 3.0, hd)
        box(m, 'trim', 'neon', (-hw + 1.2, H * 0.6, hd - 0.3), (0.12, H * 0.3, 0.5), False)   # vertical neon blade
    else:
        for f in range(1, floors):
            win(m, 'glass', -hw + 2.6, hw - 2.6, f * fh + 0.8, f * fh + 2.1, hd)
    return m

# ---------------------------------------------------------------- shops
def deco_shop(full=True):
    """a two-storey deco corner building: one rounded corner rising into a
    stepped tower with a fin, eyebrows, a sign band and a café awning"""
    m = M()
    hw, hd, H = 5.0, 4.6, 7.0
    out = rrect(hw, hd, 1.8, 3 if full else 2, front_only=True)
    out = [(x, z) for x, z in out]
    prism(m, 'walls', 'walls', out, 0, H, top=True, top_part='roof', top_mtl='roof')
    # corner tower on the right
    box(m, 'walls', 'walls', (hw - 1.4, H + 1.4, hd - 1.4), (1.2, 1.4, 1.2), False)
    box(m, 'accent', 'accent', (hw - 1.4, H + 2.9, hd - 1.4), (0.8, 0.12, 0.8))
    box(m, 'accent', 'accent', (hw - 1.4, H + 4.0, hd - 1.4), (0.14, 1.1, 0.14), False)
    if full:
        run = front_arc(out, -hd + 0.1)
        ledge(m, 'trim', 'white', run, 6.0, out=0.45)
        for x0 in (-hw + 0.6, -1.4, 1.2):
            win(m, 'skyglass', x0, x0 + 1.6, 4.0, 5.7, hd)
        box(m, 'accent', 'accent', (-0.6, 3.55, hd + 0.05), (hw - 1.4, 0.32, 0.05), False)   # sign band
        box(m, 'trim', 'sign', (-0.6, 3.55, hd + 0.11), (2.2, 0.2, 0.02), False)
        shopfront(m, -hw + 0.4, hw - 1.9, hd)
        awnings(m, -hw + 0.3, hw - 2.0, 2, 3.05, hd, depth=1.2)
    else:
        win(m, 'glass', -hw + 0.6, hw - 1.9, 4.0, 5.7, hd)
        win(m, 'glass2', -hw + 0.4, hw - 1.9, 0.3, 2.7, hd)
    return m

# ---------------------------------------------------------------- towers
def deco_tower(full=True):
    """a stepped deco tower: three setbacks, vertical glass strips between
    pilaster fins, a crown and a lit spire"""
    m = M()
    tiers = [(7.0, 0.0, 22.0), (5.2, 22.0, 36.0), (3.6, 36.0, 46.0)]
    for k, (hw, y0, y1) in enumerate(tiers):
        out = rrect(hw, hw, 0.9 if full else 0.0, 1, False) if full else [(hw, hw), (-hw, hw), (-hw, -hw), (hw, -hw)]
        prism(m, 'walls', 'walls', out, y0, y1, top=True, top_part='roof', top_mtl='roof')
        n = 3 if k < 2 else 2
        g0 = y0 + (4.0 if k == 0 else 1.0)
        for face in range(4):
            for i in range(n):
                u0 = -hw + 1.0 + i * (2 * hw - 2.0) / n + 0.35
                u1 = -hw + 1.0 + (i + 1) * (2 * hw - 2.0) / n - 0.35
                if not full: u0, u1 = -hw + 1.0, hw - 1.0
                if face == 0: win(m, 'skyglass', u0, u1, g0, y1 - 0.8, hw)
                elif face == 1: win(m, 'skyglass', -u1, -u0, g0, y1 - 0.8, -hw, -1)
                elif face == 2: side_win(m, 'skyglass2', hw, -u1, -u0, g0, y1 - 0.8, 1)
                else: side_win(m, 'skyglass2', -hw, u0, u1, g0, y1 - 0.8, -1)
                if not full: break
        if full and k < 2:
            ledge(m, 'trim', 'white', [(-hw, hw), (hw, hw)], y1 - 0.3, out=0.4, centre=(0, -50))
    box(m, 'accent', 'accent', (0, 47.0, 0), (2.4, 1.0, 2.4), False)
    box(m, 'trim', 'neon' if full else 'white', (0, 51.5, 0), (0.25, 3.5, 0.25), False)       # spire
    if full:
        win(m, 'glass2', -6.4, 6.4, 0.4, 3.4, 7.0)
        box(m, 'accent', 'accent', (0, 3.9, 7.9), (3.0, 0.12, 0.9))
    return m

def condo_tower(full=True):
    """a bayfront condo: a rounded glass tower wrapped in white balcony bands,
    a podium with a pool deck, a lit crown"""
    m = M()
    n = 10 if full else 7
    R, Hh = 6.6, 54.0
    ring = [(R * math.cos(2 * math.pi * i / n + 0.3), R * 0.92 * math.sin(2 * math.pi * i / n + 0.3)) for i in range(n)]
    box(m, 'walls', 'walls', (0, 2.4, 0), (7.4, 2.4, 7.4), False)                     # podium
    prism(m, 'glazing', 'skyglass', ring, 4.8, Hh, top=True, top_part='roof', top_mtl='roof')
    step = 2 if full else 4
    ry = 4.8 + 3.2
    k = 0
    while ry < Hh - 2:
        big = [(x * 1.16, z * 1.16) for x, z in ring]
        # a white slab: its outer edge and its top, as a ring
        lo = [m.v((x, ry, z)) for x, z in big]
        hi = [m.v((x, ry + 0.6, z)) for x, z in big]
        inn = [m.v((x, ry + 0.6, z)) for x, z in ring]
        for i in range(n):
            j = (i + 1) % n
            mx, mz = (big[i][0] + big[j][0]) / 2, (big[i][1] + big[j][1]) / 2
            m.quad('trim', 'white', lo[i], lo[j], hi[j], hi[i], ('dir', (mx, 0, mz)))
            if full: m.quad('trim', 'white', inn[i], inn[j], hi[j], hi[i], ('dir', (0, 1, 0)))
        ry += 3.2 * step
        k += 1
    # the crown: an accent cap and a lit ring
    prism(m, 'accent', 'accent', [(x * 0.8, z * 0.8) for x, z in ring], Hh, Hh + 3.0, top=True)
    if full:
        win(m, 'glass2', -6.8, 6.8, 0.4, 3.6, 7.4)
        box(m, 'accent', 'accent', (0, 4.2, 8.2), (3.2, 0.12, 0.9))
    return m

if __name__ == '__main__':
    for name, fn in (('dhotel', ocean_hotel), ('shotel', streamline_hotel), ('dshop', deco_shop),
                     ('dtower', deco_tower), ('condo', condo_tower)):
        write_rig('bld_' + name, fn(True), PARTS)
        write_rig('bld_' + name + '_mid', fn(False), PARTS)
