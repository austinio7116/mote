#!/usr/bin/env python3
"""Grand Thumb Auto VI — buildings and palms.

Buildings are rigs with four parts so each one can be painted at draw time:
  walls (pastel), roof, accent (shutters, awnings, signs), trim (fixed colours:
  glass, doors, white rails, posts). +Z is the street side, +Y up, metres,
  origin at the centre of the plot on the ground.
Palms are plain models (palm = near, palm_lo = far).

Re-run, then `mote bake games/grandthumbauto6`.
"""
import math, os, random
from gen_cars import M, box, panel, sub, cross, dot

HERE = os.path.dirname(os.path.abspath(__file__))
PARTS = ['walls', 'roof', 'accent', 'trim', 'glazing']

MTLS = {'walls': (0.95, 0.85, 0.9), 'roof': (0.8, 0.82, 0.86), 'accent': (0.3, 0.7, 0.7),
        'glass': (0.18, 0.3, 0.42), 'glass2': (0.5, 0.66, 0.78), 'skyglass': (0.56, 0.66, 0.9), 'skyglass2': (0.78, 0.74, 0.92), 'door': (0.42, 0.28, 0.18),
        'white': (0.96, 0.96, 0.94), 'dark': (0.12, 0.12, 0.14), 'concrete': (0.72, 0.7, 0.66),
        'sign': (0.98, 0.92, 0.5), 'neon': (1.0, 0.35, 0.75), 'wood': (0.55, 0.38, 0.22),
        'thatch': (0.78, 0.66, 0.38), 'red': (0.9, 0.15, 0.12), 'blue': (0.15, 0.3, 0.85),
        'trunk': (0.55, 0.42, 0.28), 'trunk2': (0.44, 0.32, 0.2), 'frond': (0.22, 0.6, 0.24),
        'frond2': (0.32, 0.74, 0.3), 'coco': (0.35, 0.25, 0.12), 'lamplit': (1.0, 0.95, 0.75),
        'hull': (0.95, 0.95, 0.96), 'stripe': (0.1, 0.35, 0.75), 'deck': (0.72, 0.6, 0.44)}

def gable(m, part, mtl, cx, cz, hw, hd, y0, h, over=0.35):
    """a pitched roof, ridge running along x"""
    x0, x1 = cx - hw - over, cx + hw + over
    zf, zb = cz + hd + over, cz - hd - over
    yr = y0 + h
    a, b, c, d = m.v((x0, y0, zf)), m.v((x1, y0, zf)), m.v((x1, yr, cz)), m.v((x0, yr, cz))
    m.quad(part, mtl, a, b, c, d, ('dir', (0, 1, 1)))
    a, b, c, d = m.v((x0, y0, zb)), m.v((x1, y0, zb)), m.v((x1, yr, cz)), m.v((x0, yr, cz))
    m.quad(part, mtl, a, b, c, d, ('dir', (0, 1, -1)))
    # gable ends (walls colour)
    for sx in (-1, 1):
        x = cx + sx * hw
        panel(m, 'walls', 'walls', [(x, y0, cz - hd), (x, y0, cz + hd), (x, yr - 0.2, cz)], (sx, 0, 0))

def windows_row(m, cx, y, z, hw, n, w=0.7, h=1.0, face=(0, 0, 1), mtl='glass', shutters=False):
    for i in range(n):
        x = cx - hw + (2 * hw) * (i + 0.5) / n
        zf = z + 0.2 * face[2]
        panel(m, 'glazing', mtl, [(x - w / 2, y, zf), (x + w / 2, y, zf), (x + w / 2, y + h, zf), (x - w / 2, y + h, zf)], face)
        panel(m, 'glazing', 'glass2', [(x - w / 2, y + h * 0.62, zf + 0.12 * face[2]), (x + w / 2, y + h * 0.62, zf + 0.12 * face[2]),
                                   (x + w / 2, y + h, zf + 0.12 * face[2]), (x - w / 2, y + h, zf + 0.12 * face[2])], face)
        if shutters:
            for sx in (-1, 1):
                xs = x + sx * (w / 2 + 0.18)
                panel(m, 'accent', 'accent', [(xs - 0.16, y, zf), (xs + 0.16, y, zf), (xs + 0.16, y + h, zf), (xs - 0.16, y + h, zf)], face)

def house():
    """conch cottage: raised on piers, porch with white posts, gable tin roof, shutters"""
    m = M()
    hw, hd, y0, ww = 3.6, 3.0, 0.7, 3.0
    for sx in (-1, 1):
        for sz in (-1, 1): box(m, 'trim', 'concrete', (sx * (hw - 0.3), y0 / 2, sz * (hd - 0.3)), (0.18, y0 / 2, 0.18), False)
    box(m, 'walls', 'walls', (0, y0 + ww / 2, -0.4), (hw, ww / 2, hd - 0.4), True)
    # porch deck, posts, rail and its own roof
    box(m, 'trim', 'wood', (0, y0 - 0.05, hd - 0.2), (hw, 0.06, 0.8))
    for i in range(5):
        x = -hw + 0.15 + i * (2 * hw - 0.3) / 4
        box(m, 'trim', 'white', (x, y0 + 1.25, hd + 0.5), (0.07, 1.25, 0.07), False)
    box(m, 'trim', 'white', (0, y0 + 0.75, hd + 0.5), (hw, 0.04, 0.04), False)
    panel(m, 'trim', 'white', [(-hw, y0 + 0.1, hd + 0.52), (hw, y0 + 0.1, hd + 0.52), (hw, y0 + 0.75, hd + 0.52), (-hw, y0 + 0.75, hd + 0.52)], (0, 0, 1))
    m.quad('roof', 'roof', m.v((-hw - 0.2, y0 + 2.6, hd + 0.75)), m.v((hw + 0.2, y0 + 2.6, hd + 0.75)),
           m.v((hw + 0.2, y0 + 2.95, hd - 0.75)), m.v((-hw - 0.2, y0 + 2.95, hd - 0.75)), ('dir', (0, 1, 0.3)))
    # door and shuttered windows on the porch side
    zf = hd - 0.8
    panel(m, 'trim', 'door', [(-0.5, y0, zf + 0.15), (0.5, y0, zf + 0.15), (0.5, y0 + 2.1, zf + 0.15), (-0.5, y0 + 2.1, zf + 0.15)], (0, 0, 1))
    windows_row(m, -2.1, y0 + 0.8, zf, 0.01, 1, shutters=True)
    windows_row(m, 2.1, y0 + 0.8, zf, 0.01, 1, shutters=True)
    for sx in (-1, 1):
        for zz in (-1.4, 0.6):
            x = sx * (hw + 0.2)
            panel(m, 'glazing', 'glass', [(x, y0 + 0.8, zz - 0.35), (x, y0 + 0.8, zz + 0.35), (x, y0 + 1.8, zz + 0.35), (x, y0 + 1.8, zz - 0.35)], (sx, 0, 0))
    gable(m, 'roof', 'roof', 0, -0.4, hw, hd - 0.4, y0 + ww, 2.0)
    # steps
    box(m, 'trim', 'concrete', (0, 0.2, hd + 1.15), (0.7, 0.2, 0.25))
    return m

def shop():
    """two-storey shopfront: big windows, an awning, a balcony with rail, a parapet sign"""
    m = M()
    hw, hd, h = 5.0, 4.6, 7.2
    box(m, 'walls', 'walls', (0, h / 2, 0), (hw, h / 2, hd), False)
    box(m, 'roof', 'roof', (0, h + 0.05, 0), (hw + 0.1, 0.08, hd + 0.1))
    box(m, 'walls', 'walls', (0, h + 0.6, hd - 0.1), (hw, 0.55, 0.1), False)          # parapet
    panel(m, 'accent', 'accent', [(-hw * 0.7, h + 0.25, hd + 0.2), (hw * 0.7, h + 0.25, hd + 0.2),
                                  (hw * 0.7, h + 0.95, hd + 0.2), (-hw * 0.7, h + 0.95, hd + 0.2)], (0, 0, 1))
    # ground floor glass and door
    panel(m, 'trim', 'glass', [(-hw + 0.4, 0.4, hd + 0.2), (hw - 0.4, 0.4, hd + 0.2), (hw - 0.4, 2.8, hd + 0.2), (-hw + 0.4, 2.8, hd + 0.2)], (0, 0, 1))
    panel(m, 'trim', 'glass2', [(-hw + 0.4, 2.0, hd + 0.11), (hw - 0.4, 2.0, hd + 0.11), (hw - 0.4, 2.8, hd + 0.11), (-hw + 0.4, 2.8, hd + 0.11)], (0, 0, 1))
    panel(m, 'trim', 'door', [(-0.6, 0.0, hd + 0.3), (0.6, 0.0, hd + 0.3), (0.6, 2.4, hd + 0.3), (-0.6, 2.4, hd + 0.3)], (0, 0, 1))
    # awning, sloped
    a, b = m.v((-hw, 3.4, hd)), m.v((hw, 3.4, hd))
    c, d = m.v((hw, 2.9, hd + 1.4)), m.v((-hw, 2.9, hd + 1.4))
    m.quad('accent', 'accent', a, b, c, d, ('dir', (0, 1, 0.5)))
    m.quad('accent', 'accent', a, b, c, d, ('dir', (0, -1, -0.5)))
    # upstairs: tall windows, a balcony deck and rail
    windows_row(m, 0, 4.4, hd, hw - 1.0, 3, w=1.0, h=1.9, shutters=True)
    box(m, 'trim', 'wood', (0, 3.9, hd + 0.6), (hw, 0.06, 0.6))
    box(m, 'trim', 'white', (0, 4.85, hd + 1.15), (hw, 0.04, 0.04), False)
    panel(m, 'trim', 'white', [(-hw, 3.95, hd + 1.17), (hw, 3.95, hd + 1.17), (hw, 4.85, hd + 1.17), (-hw, 4.85, hd + 1.17)], (0, 0, 1))
    return m

def hotel():
    """an art deco hotel: banded storeys, a stepped crown, porthole windows, neon sign"""
    m = M()
    hw, hd = 7.0, 6.0
    floors, fh = 5, 3.0
    H = floors * fh
    box(m, 'walls', 'walls', (0, H / 2, 0), (hw, H / 2, hd), False)
    box(m, 'roof', 'roof', (0, H + 0.1, 0), (hw + 0.15, 0.12, hd + 0.15))
    box(m, 'walls', 'walls', (0, H + 1.5, 0), (hw * 0.55, 1.4, hd * 0.55), False)      # stepped crown
    box(m, 'accent', 'accent', (0, H + 3.2, 0), (hw * 0.3, 0.4, hd * 0.3), False)
    for f in range(floors):
        y = f * fh
        # an accent band between floors on the front and both sides
        box(m, 'accent', 'accent', (0, y + fh - 0.1, hd + 0.06), (hw, 0.1, 0.06), False)
        # deco ribbon windows: one long band per floor, wrapping onto both sides
        windows_row(m, 0, y + 0.8, hd, hw - 0.8, 1, w=2 * hw - 1.6, h=1.5)
        for sx in (-1, 1):
            x = sx * (hw + 0.2)
            panel(m, 'glazing', 'glass', [(x, y + 0.8, -hd + 0.8), (x, y + 0.8, hd - 0.8), (x, y + 2.3, hd - 0.8), (x, y + 2.3, -hd + 0.8)], (sx, 0, 0))
    # vertical neon sign on the corner, entrance canopy
    box(m, 'trim', 'neon', (hw - 0.3, H * 0.55, hd + 0.5), (0.18, H * 0.3, 0.4))
    box(m, 'accent', 'accent', (0, 3.2, hd + 1.2), (2.6, 0.12, 1.2))
    panel(m, 'trim', 'door', [(-1.2, 0.0, hd + 0.3), (1.2, 0.0, hd + 0.3), (1.2, 2.6, hd + 0.3), (-1.2, 2.6, hd + 0.3)], (0, 0, 1))
    return m

def gas():
    """a gas station: canopy on posts, two pump islands, a kiosk"""
    m = M()
    box(m, 'roof', 'roof', (0, 4.6, 1.0), (5.5, 0.25, 3.6))
    box(m, 'accent', 'accent', (0, 4.6, 1.0), (5.55, 0.14, 3.65))
    for sx in (-1, 1):
        for sz in (-1, 1): box(m, 'trim', 'white', (sx * 4.2, 2.2, 1.0 + sz * 2.4), (0.18, 2.2, 0.18), False)
    for sx in (-1, 1):
        box(m, 'trim', 'concrete', (sx * 2.2, 0.12, 1.0), (0.6, 0.12, 1.6))
        box(m, 'trim', 'red', (sx * 2.2, 0.9, 1.0), (0.3, 0.65, 0.3), False)
    box(m, 'walls', 'walls', (0, 1.6, -4.0), (4.0, 1.6, 1.8), False)
    box(m, 'roof', 'roof', (0, 3.25, -4.0), (4.2, 0.08, 2.0))
    panel(m, 'trim', 'glass', [(-3.2, 0.5, -2.18), (3.2, 0.5, -2.18), (3.2, 2.5, -2.18), (-3.2, 2.5, -2.18)], (0, 0, 1))
    box(m, 'trim', 'sign', (4.8, 5.8, 4.4), (0.1, 1.0, 0.8), False)
    box(m, 'trim', 'white', (4.8, 2.4, 4.4), (0.12, 2.4, 0.12), False)
    return m

def police():
    """police station: a flat-roofed block, blue band, a flagpole"""
    m = M()
    hw, hd, h = 7.0, 6.0, 6.5
    box(m, 'walls', 'walls', (0, h / 2, 0), (hw, h / 2, hd), False)
    box(m, 'roof', 'roof', (0, h + 0.08, 0), (hw + 0.2, 0.12, hd + 0.2))
    box(m, 'accent', 'accent', (0, 3.4, hd + 0.11), (hw, 0.3, 0.03), False)
    windows_row(m, 0, 0.9, hd, hw - 1.0, 4, w=1.6, h=1.6)
    windows_row(m, 0, 4.2, hd, hw - 1.0, 5, w=1.2, h=1.4)
    panel(m, 'trim', 'door', [(-1.0, 0.0, hd + 0.3), (1.0, 0.0, hd + 0.3), (1.0, 2.6, hd + 0.3), (-1.0, 2.6, hd + 0.3)], (0, 0, 1))
    box(m, 'trim', 'white', (-hw + 1.0, 4.5, hd + 1.5), (0.06, 4.5, 0.06), False)
    box(m, 'trim', 'blue', (-hw + 1.7, 8.2, hd + 1.5), (0.7, 0.45, 0.02), False)
    return m

def shack():
    """seafood shack: wooden hut on stilts, thatched roof, a counter and a sign"""
    m = M()
    for sx in (-1, 1):
        for sz in (-1, 1): box(m, 'trim', 'wood', (sx * 3.0, 0.4, sz * 2.4), (0.15, 0.4, 0.15), False)
    box(m, 'walls', 'walls', (0, 2.0, 0), (3.0, 1.2, 2.4), True)
    box(m, 'trim', 'wood', (0, 1.1, 2.8), (3.0, 0.1, 0.5))
    gable(m, 'roof', 'roof', 0, 0, 3.0, 2.4, 3.2, 1.8, over=0.7)
    panel(m, 'trim', 'dark', [(-2.2, 1.6, 2.42), (2.2, 1.6, 2.42), (2.2, 2.8, 2.42), (-2.2, 2.8, 2.42)], (0, 0, 1))
    box(m, 'accent', 'accent', (0, 5.4, 2.0), (1.6, 0.4, 0.06), False)
    return m

def motel():
    """a long two-storey motel with an outside walkway and a tall neon sign"""
    m = M()
    hw, hd = 11.0, 3.4
    box(m, 'walls', 'walls', (0, 3.0, -0.6), (hw, 3.0, hd - 0.6), False)
    box(m, 'roof', 'roof', (0, 6.1, 0), (hw + 0.3, 0.1, hd + 0.2))
    box(m, 'trim', 'concrete', (0, 3.0, hd - 0.3), (hw, 0.08, 0.6))
    box(m, 'trim', 'white', (0, 3.9, hd + 0.25), (hw, 0.04, 0.04), False)
    for i in range(8):
        x = -hw + 1.3 + i * 2.75
        for y in (0.0, 3.1):
            panel(m, 'accent', 'accent', [(x - 0.5, y, hd - 1.18), (x + 0.5, y, hd - 1.18), (x + 0.5, y + 2.1, hd - 1.18), (x - 0.5, y + 2.1, hd - 1.18)], (0, 0, 1))
            panel(m, 'trim', 'glass', [(x + 0.7, y + 0.9, hd - 1.18), (x + 1.6, y + 0.9, hd - 1.18), (x + 1.6, y + 1.9, hd - 1.18), (x + 0.7, y + 1.9, hd - 1.18)], (0, 0, 1))
    box(m, 'trim', 'white', (hw + 1.5, 3.5, hd + 1.0), (0.15, 3.5, 0.15), False)
    box(m, 'trim', 'neon', (hw + 1.5, 7.4, hd + 1.0), (0.2, 1.2, 1.4), False)
    return m

def tower(floors, name):
    """a city tower: a glass-banded shaft on a podium, a setback crown, a roof
    plant room and an antenna. Bands of ribbon glazing on all four faces."""
    m = M()
    hw, hd = 6.5, 6.5
    fh = 3.2
    Hh = floors * fh
    box(m, 'walls', 'walls', (0, 2.2, 0), (hw + 0.8, 2.2, hd + 0.8), False)        # podium
    box(m, 'walls', 'walls', (0, 4.4 + (Hh - 4.4) / 2, 0), (hw, (Hh - 4.4) / 2, hd), False)
    box(m, 'roof', 'roof', (0, Hh + 0.1, 0), (hw + 0.2, 0.12, hd + 0.2))
    box(m, 'walls', 'walls', (0, Hh + 1.6, 0), (hw * 0.6, 1.5, hd * 0.6), False)     # setback crown
    box(m, 'accent', 'accent', (0, Hh + 3.25, 0), (hw * 0.62, 0.15, hd * 0.62))
    box(m, 'trim', 'dark', (hw * 0.25, Hh + 3.9, hd * 0.2), (0.9, 0.6, 0.9), False)   # plant room
    box(m, 'trim', 'white', (-hw * 0.3, Hh + 6.0, -hd * 0.3), (0.06, 2.6, 0.06), False)
    for f in range(2, floors):
        y = f * fh
        for face, (nx, nz) in enumerate(((0, 1), (0, -1), (1, 0), (-1, 0))):
            if nz:
                z = nz * (hd + 0.3)
                panel(m, 'glazing', 'glass' if f % 2 else 'glass2',
                      [(-hw + 0.5, y + 0.5, z), (hw - 0.5, y + 0.5, z), (hw - 0.5, y + 2.5, z), (-hw + 0.5, y + 2.5, z)], (0, 0, nz))
            else:
                x = nx * (hw + 0.3)
                panel(m, 'glazing', 'glass' if f % 2 else 'glass2',
                      [(x, y + 0.5, -hd + 0.5), (x, y + 0.5, hd - 0.5), (x, y + 2.5, hd - 0.5), (x, y + 2.5, -hd + 0.5)], (nx, 0, 0))
    # shopfront at street level and an entrance canopy
    panel(m, 'glazing', 'glass2', [(-hw, 0.4, hd + 1.1), (hw, 0.4, hd + 1.1), (hw, 3.4, hd + 1.1), (-hw, 3.4, hd + 1.1)], (0, 0, 1))
    box(m, 'accent', 'accent', (0, 4.0, hd + 1.6), (3.0, 0.12, 0.9))
    return m

def warehouse():
    """harbour warehouse: a long shed with a curved-ish roof, roller doors, a sign band"""
    m = M()
    hw, hd, h = 9.0, 7.0, 6.0
    box(m, 'walls', 'walls', (0, h / 2, 0), (hw, h / 2, hd), False)
    for sz in (-1, 1):
        a, b = m.v((-hw - 0.3, h, sz * (hd + 0.3))), m.v((hw + 0.3, h, sz * (hd + 0.3)))
        c, d = m.v((hw + 0.3, h + 1.6, sz * 2.5)), m.v((-hw - 0.3, h + 1.6, sz * 2.5))
        m.quad('roof', 'roof', a, b, c, d, ('dir', (0, 1, sz)))
    a, b = m.v((-hw - 0.3, h + 1.6, -2.5)), m.v((hw + 0.3, h + 1.6, -2.5))
    c, d = m.v((hw + 0.3, h + 1.9, 0)), m.v((-hw - 0.3, h + 1.9, 0))
    m.quad('roof', 'roof', a, b, c, d, ('dir', (0, 1, -0.2)))
    a, b = m.v((-hw - 0.3, h + 1.6, 2.5)), m.v((hw + 0.3, h + 1.6, 2.5))
    m.quad('roof', 'roof', d, c, b, a, ('dir', (0, 1, 0.2)))
    for sx in (-1, 1):
        panel(m, 'walls', 'walls', [(sx * hw, h, -hd), (sx * hw, h, hd), (sx * hw, h + 1.6, 2.5), (sx * hw, h + 1.9, 0), (sx * hw, h + 1.6, -2.5)][:3] +
              [(sx * hw, h + 1.6, 2.5)], (sx, 0, 0))
    for k in range(3):
        x = -hw + 3 + k * 6
        panel(m, 'accent', 'accent', [(x - 1.8, 0, hd + 0.2), (x + 1.8, 0, hd + 0.2), (x + 1.8, 3.8, hd + 0.2), (x - 1.8, 3.8, hd + 0.2)], (0, 0, 1))
    panel(m, 'trim', 'white', [(-hw + 0.5, 4.4, hd + 0.11), (hw - 0.5, 4.4, hd + 0.11), (hw - 0.5, 5.4, hd + 0.11), (-hw + 0.5, 5.4, hd + 0.11)], (0, 0, 1))
    return m

def hangar():
    """an aircraft hangar: a barrel roof over a wide shed, the whole front one big
    door (accent) with its frame, a sign band over it. 6 x 5 tiles."""
    m = M()
    hw, hd, h = 11.0, 9.0, 6.0
    for sx in (-1, 1):
        panel(m, 'walls', 'walls', [(sx * hw, 0, -hd), (sx * hw, 0, hd), (sx * hw, h, hd), (sx * hw, h, -hd)][::sx], (sx, 0, 0))
    panel(m, 'walls', 'walls', [(hw, 0, -hd), (-hw, 0, -hd), (-hw, h, -hd), (hw, h, -hd)], (0, 0, -1))
    # the barrel roof: six bands, and its end walls
    N = 6; arc = []
    for k in range(N + 1):
        a = math.pi * k / N
        arc.append((math.cos(a) * hw, h + math.sin(a) * 4.2))
    for k in range(N):
        (x0, y0), (x1, y1) = arc[k], arc[k + 1]
        nx, ny = (math.cos(math.pi * (k + 0.5) / N), math.sin(math.pi * (k + 0.5) / N))
        a_, b_ = m.v((x0, y0, hd + 0.3)), m.v((x0, y0, -hd - 0.3))
        c_, d_ = m.v((x1, y1, -hd - 0.3)), m.v((x1, y1, hd + 0.3))
        m.quad('roof', 'roof', a_, b_, c_, d_, ('dir', (nx, ny, 0)))
    for sz in (-1, 1):
        pts = [(x, y, sz * hd) for x, y in arc]
        panel(m, 'walls', 'walls', pts if sz > 0 else pts[::-1], (0, 0, sz))
    # the front: a door almost as wide as the shed, in panels, and the frame round it
    panel(m, 'trim', 'dark', [(-hw + 0.8, 0, hd + 0.12), (hw - 0.8, 0, hd + 0.12), (hw - 0.8, h - 0.3, hd + 0.12), (-hw + 0.8, h - 0.3, hd + 0.12)], (0, 0, 1))
    for k in range(5):
        x0 = -hw + 1.2 + k * (2 * hw - 2.4) / 5
        x1 = x0 + (2 * hw - 2.4) / 5 - 0.25
        panel(m, 'accent', 'accent', [(x0, 0.1, hd + 0.35), (x1, 0.1, hd + 0.35), (x1, h - 0.7, hd + 0.35), (x0, h - 0.7, hd + 0.35)], (0, 0, 1))
    panel(m, 'trim', 'white', [(-5, h + 0.8, hd + 0.3), (5, h + 0.8, hd + 0.3), (5, h + 2.0, hd + 0.3), (-5, h + 2.0, hd + 0.3)], (0, 0, 1))
    return m

def terminal():
    """Thumb International's terminal: long and low, two floors of glass behind a
    white frame, a deep canopy over the kerb, a sign along the roof. 8 x 3 tiles."""
    m = M()
    hw, hd, h = 15.0, 5.0, 8.0
    box(m, 'walls', 'walls', (0, h / 2, 0), (hw, h / 2, hd), False)
    box(m, 'roof', 'roof', (0, h + 0.2, 0), (hw + 0.6, 0.25, hd + 0.8))
    for face in (1, -1):
        z = face * (hd + 0.2)
        for fl, (y0, y1) in enumerate(((0.6, 3.4), (4.4, 7.2))):
            panel(m, 'glazing', 'glass2' if fl else 'glass', [(-hw + 0.6, y0, z), (hw - 0.6, y0, z), (hw - 0.6, y1, z), (-hw + 0.6, y1, z)][::face], (0, 0, face))
        for k in range(9):
            x = -hw + 0.6 + k * (2 * hw - 1.2) / 8
            box(m, 'trim', 'white', (x, h / 2, face * (hd + 0.35)), (0.18, h / 2, 0.12), False)
    box(m, 'accent', 'accent', (0, 3.9, hd + 2.6), (hw - 1, 0.18, 2.4))            # the canopy over the kerb
    for x in (-hw + 2, -4, 4, hw - 2): box(m, 'trim', 'white', (x, 1.9, hd + 4.6), (0.12, 1.9, 0.12), False)
    panel(m, 'trim', 'sign', [(-7, h + 0.5, hd + 0.9), (7, h + 0.5, hd + 0.9), (7, h + 1.7, hd + 0.9), (-7, h + 1.7, hd + 0.9)], (0, 0, 1))
    box(m, 'trim', 'dark', (6, h + 1.1, -1), (2.0, 0.7, 1.5), False)               # plant on the roof
    return m

def ctower():
    """the control tower: a slim shaft, a wide glass cab on top with a roof
    overhang, an antenna and its red light. 2 x 2 tiles."""
    m = M()
    box(m, 'walls', 'walls', (0, 1.6, 0), (3.6, 1.6, 3.6), False)                   # the base block
    box(m, 'walls', 'walls', (0, 12.0, 0), (1.6, 9.0, 1.6), False)                  # the shaft
    for k in range(5): box(m, 'glazing', 'glass', (0, 5 + k * 3.2, 1.75), (0.4, 0.8, 0.05), False)
    box(m, 'walls', 'walls', (0, 21.5, 0), (3.0, 0.5, 3.0))                         # the cab floor
    # the cab: eight raked glass faces
    n = 8; r0, r1, y0, y1 = 3.0, 3.5, 22.0, 25.0
    for k in range(n):
        a0, a1 = 2 * math.pi * k / n, 2 * math.pi * (k + 1) / n
        am = (a0 + a1) / 2
        p = [(math.cos(a0) * r0, y0, math.sin(a0) * r0), (math.cos(a1) * r0, y0, math.sin(a1) * r0),
             (math.cos(a1) * r1, y1, math.sin(a1) * r1), (math.cos(a0) * r1, y1, math.sin(a0) * r1)]
        panel(m, 'glazing', 'glass2' if k % 2 else 'skyglass', p[::-1], (math.cos(am), 0, math.sin(am)))
    pts = [(math.cos(2 * math.pi * k / n) * 4.0, 25.3, math.sin(2 * math.pi * k / n) * 4.0) for k in range(n)]
    panel(m, 'roof', 'roof', pts[::-1], (0, 1, 0))
    pts2 = [(x, 25.0, z) for x, _, z in pts]
    panel(m, 'roof', 'roof', pts2, (0, -1, 0))
    box(m, 'trim', 'white', (0, 27.5, 0), (0.06, 2.2, 0.06), False)
    box(m, 'trim', 'red', (0, 29.8, 0), (0.18, 0.18, 0.18))
    return m

def mansion():
    """a lagoon-front mansion: two white wings, a hipped terracotta roof, a portico,
    a pool terrace on the water side"""
    m = M()
    box(m, 'walls', 'walls', (0, 3.5, 0), (7.0, 3.5, 4.5), False)
    box(m, 'walls', 'walls', (-5.0, 2.2, 3.0), (2.5, 2.2, 3.5), False)
    for (cx, cz, hw, hd, y0, rh) in ((0, 0, 7.0, 4.5, 7.0, 2.4), (-5.0, 3.0, 2.5, 3.5, 4.4, 1.6)):
        top0, top1 = m.v((cx - hw * 0.4, y0 + rh, cz)), m.v((cx + hw * 0.4, y0 + rh, cz))
        c = [m.v((cx - hw - 0.4, y0, cz - hd - 0.4)), m.v((cx + hw + 0.4, y0, cz - hd - 0.4)),
             m.v((cx + hw + 0.4, y0, cz + hd + 0.4)), m.v((cx - hw - 0.4, y0, cz + hd + 0.4))]
        m.quad('roof', 'roof', c[0], c[1], top1, top0, ('dir', (0, 1, -1)))
        m.quad('roof', 'roof', c[3], c[2], top1, top0, ('dir', (0, 1, 1)))
        m.tri('roof', 'roof', c[1], c[2], top1, ('dir', (1, 1, 0)))
        m.tri('roof', 'roof', c[0], c[3], top0, ('dir', (-1, 1, 0)))
    for k in range(4):
        box(m, 'trim', 'white', (-2.4 + k * 1.6 + 2.4, 2.6, 5.4), (0.18, 2.6, 0.18), False)
    box(m, 'trim', 'white', (2.4, 5.3, 5.4), (3.0, 0.2, 1.0))
    windows_row(m, 2.0, 1.0, 4.5, 4.0, 4, w=1.0, h=1.8)
    windows_row(m, 2.0, 4.4, 4.5, 4.0, 4, w=1.0, h=1.6)
    box(m, 'trim', 'concrete', (2.0, 0.15, -7.5), (5.5, 0.15, 3.0))
    panel(m, 'accent', 'accent', [(-1.5, 0.32, -9.0), (5.5, 0.32, -9.0), (5.5, 0.32, -6.0), (-1.5, 0.32, -6.0)], (0, 1, 0))
    return m

def store():
    """a convenience store: flat roof, a bright fascia band, big windows, an ice box"""
    m = M()
    hw, hd, h = 5.5, 4.5, 3.8
    box(m, 'walls', 'walls', (0, h / 2, 0), (hw, h / 2, hd), False)
    box(m, 'roof', 'roof', (0, h + 0.05, 0), (hw + 0.1, 0.1, hd + 0.1))
    box(m, 'accent', 'accent', (0, h - 0.2, hd + 0.35), (hw + 0.2, 0.45, 0.35))
    panel(m, 'glazing', 'glass2', [(-hw + 0.5, 0.3, hd + 0.2), (hw - 0.5, 0.3, hd + 0.2), (hw - 0.5, 2.7, hd + 0.2), (-hw + 0.5, 2.7, hd + 0.2)], (0, 0, 1))
    panel(m, 'trim', 'door', [(-0.7, 0, hd + 0.11), (0.7, 0, hd + 0.11), (0.7, 2.4, hd + 0.11), (-0.7, 2.4, hd + 0.11)], (0, 0, 1))
    box(m, 'trim', 'white', (hw - 0.8, 0.6, hd + 0.6), (0.5, 0.6, 0.35))
    return m

def palm(lo=False):
    """a curved palm: a segmented trunk leaning one way, a crown of drooping fronds"""
    m = M()
    segs = 3 if lo else 5
    sides = 4 if lo else 5
    H = 7.0
    pts = []
    for i in range(segs + 1):
        t = i / segs
        pts.append((1.4 * t * t, H * t, 0.0))         # the lean
    rings = []
    for i, (cx, cy, cz) in enumerate(pts):
        r = 0.28 * (1 - 0.35 * i / segs)
        rings.append([m.v((cx + r * math.cos(2 * math.pi * k / sides), cy, cz + r * math.sin(2 * math.pi * k / sides))) for k in range(sides)])
    for i in range(segs):
        for k in range(sides):
            k2 = (k + 1) % sides
            c = pts[i]
            m.quad('trunk', 'trunk' if i % 2 == 0 else 'trunk2', rings[i][k], rings[i + 1][k], rings[i + 1][k2], rings[i][k2], ('from', (c[0], c[1] + H / segs / 2, c[2])))
    top = pts[-1]
    nf = 6 if lo else 9
    for f in range(nf):
        a = 2 * math.pi * f / nf + 0.3 + (0.25 if f % 2 else 0)
        dx, dz = math.cos(a), math.sin(a)
        L = 4.0 if f % 2 == 0 else 3.4
        lift = 0.75 if f % 2 == 0 else 0.35
        # a frond arches up from the crown and droops to its tip, widest a third of the way out
        p0 = (top[0], top[1] + 0.1, top[2])
        p1 = (top[0] + dx * L * 0.45, top[1] + lift, top[2] + dz * L * 0.45)
        p2 = (top[0] + dx * L, top[1] - 1.5, top[2] + dz * L)
        wx, wz = -dz * 0.7, dx * 0.7
        mtl = 'frond' if f % 2 else 'frond2'
        a_ = m.v(p0); b_ = m.v((p1[0] + wx, p1[1] - 0.15, p1[2] + wz)); c_ = m.v((p1[0] - wx, p1[1] - 0.15, p1[2] - wz)); d_ = m.v(p2)
        e_ = m.v(p1)
        for out in ((0, 1, 0), (0, -1, 0)):          # both sides: a leaf is seen from above and below
            if lo:
                m.tri('leaf', mtl, a_, b_, c_, ('dir', out)); m.tri('leaf', mtl, b_, d_, c_, ('dir', out))
            else:
                # folded along the rib: four tris, so the frond reads as a V not a flat card
                m.tri('leaf', mtl, a_, b_, e_, ('dir', out)); m.tri('leaf', mtl, a_, e_, c_, ('dir', out))
                m.tri('leaf', mtl, b_, d_, e_, ('dir', out)); m.tri('leaf', mtl, e_, d_, c_, ('dir', out))
    if not lo:
        box(m, 'leaf', 'coco', (top[0], top[1] - 0.25, top[2]), (0.26, 0.16, 0.26))
    return m

def lamp():
    """street lamp: a tall pole, a curved arm, a lantern head"""
    m = M()
    box(m, 'pole', 'dark', (0, 2.6, 0), (0.07, 2.6, 0.07), False)
    box(m, 'pole', 'dark', (0, 0.15, 0), (0.18, 0.15, 0.18), False)
    box(m, 'pole', 'dark', (0, 5.15, 0.6), (0.05, 0.05, 0.65), False)
    box(m, 'pole', 'lamplit', (0, 5.02, 1.2), (0.16, 0.08, 0.26))
    return m

def umbrella():
    """beach umbrella: an eight-panel canopy (painted) on a pole"""
    m = M()
    box(m, 'pole', 'white', (0, 1.1, 0), (0.035, 1.1, 0.035), False)
    n = 8; R = 1.25; y0, y1 = 1.85, 2.35
    top = m.v((0, y1, 0))
    ring = [m.v((R * math.cos(2 * math.pi * i / n), y0, R * math.sin(2 * math.pi * i / n))) for i in range(n)]
    for i in range(n):
        j = (i + 1) % n
        m.tri('canopy' if i % 2 == 0 else 'canopy2', 'walls', top, ring[i], ring[j], ('dir', (0, 1, 0)))
        m.tri('canopy' if i % 2 == 0 else 'canopy2', 'walls', top, ring[i], ring[j], ('dir', (0, -1, 0)))
    return m

def lounger():
    m = M()
    box(m, 'pole', 'white', (0, 0.28, 0), (0.32, 0.05, 0.9))
    a, b = m.v((-0.32, 0.33, -0.75)), m.v((0.32, 0.33, -0.75))
    c, d = m.v((0.32, 0.8, -1.05)), m.v((-0.32, 0.8, -1.05))
    m.quad('canopy', 'walls', a, b, c, d, ('dir', (0, 0.6, 1)))
    m.quad('canopy', 'walls', a, b, c, d, ('dir', (0, -0.6, -1)))
    box(m, 'canopy', 'walls', (0, 0.34, 0.1), (0.3, 0.02, 0.8))
    return m

def boat():
    """a small motor boat: a pointed white hull, a blue stripe, a cabin with a windscreen"""
    m = M()
    sec = lambda hw, ytop, ybot: [(0.0, ybot), (hw * 0.6, ybot + 0.1), (hw, ytop - 0.25), (hw, ytop), (0.0, ytop)]
    stations = [(3.2, 0.02, 0.9, 0.5), (2.6, 0.55, 0.85, 0.2), (1.5, 1.0, 0.8, 0.0), (-1.5, 1.05, 0.75, 0.0), (-2.6, 1.0, 0.75, 0.05)]
    rings = []
    for z, hw, yt, yb in stations:
        rings.append([m.v((x, y, z)) for x, y in sec(hw, yt, yb)] + [m.v((-x, y, z)) for x, y in sec(hw, yt, yb)])
    n = 5
    for k in range(len(rings) - 1):
        A, B = rings[k], rings[k + 1]
        for j in range(n - 1):
            mt = 'hull' if j < 2 else 'stripe' if j == 2 else 'hull'
            m.quad_raw('hull', mt, A[j], B[j], B[j + 1], A[j + 1])
            m.quad_raw('hull', mt, A[n + j], A[n + j + 1], B[n + j + 1], B[n + j])
    # deck and transom
    for k in range(len(rings) - 1):
        A, B = rings[k], rings[k + 1]
        m.quad_raw('hull', 'deck', A[4], A[n + 3], B[n + 3], B[4]) if False else None
    deck = [(0.02, 3.2), (0.55, 2.6), (1.0, 1.5), (1.05, -1.5), (1.0, -2.6)]
    pts = [(x, 0.9, z) for x, z in deck] + [(-x, 0.9, z) for x, z in reversed(deck)]
    panel(m, 'hull', 'deck', pts, (0, 1, 0))
    panel(m, 'hull', 'hull', [(-1.0, 0.75, -2.6), (1.0, 0.75, -2.6), (1.0, 0.0, -2.6), (-1.0, 0.0, -2.6)], (0, 0, -1))
    box(m, 'cabin', 'white', (0, 1.35, -0.2), (0.75, 0.45, 0.9), False)
    panel(m, 'cabin', 'glass', [(-0.7, 1.2, 0.72), (0.7, 1.2, 0.72), (0.6, 1.75, 0.5), (-0.6, 1.75, 0.5)], (0, 0.4, 1))
    box(m, 'cabin', 'dark', (0, 1.0, -2.75), (0.3, 0.4, 0.2), False)            # outboard
    return m

def sailboat():
    """a sailboat: a slim hull, a mast and two white sails"""
    m = M()
    stations = [(3.0, 0.02), (2.2, 0.7), (0.0, 1.0), (-2.4, 0.85), (-2.9, 0.7)]
    rings = []
    for z, hw in stations:
        rings.append([m.v((0, 0.0, z)), m.v((hw * 0.7, 0.3, z)), m.v((hw, 0.85, z)),
                      m.v((-hw * 0.7, 0.3, z)), m.v((-hw, 0.85, z))])
    for k in range(len(rings) - 1):
        A, B = rings[k], rings[k + 1]
        m.quad_raw('hull', 'hull', A[0], B[0], B[1], A[1]); m.quad_raw('hull', 'hull', A[1], B[1], B[2], A[2])
        m.quad_raw('hull', 'hull', A[0], A[3], B[3], B[0]); m.quad_raw('hull', 'hull', A[3], A[4], B[4], B[3])
    deck = [(0.02, 3.0), (0.7, 2.2), (1.0, 0.0), (0.85, -2.4), (0.7, -2.9)]
    panel(m, 'hull', 'deck', [(x, 0.85, z) for x, z in deck] + [(-x, 0.85, z) for x, z in reversed(deck)], (0, 1, 0))
    box(m, 'sail', 'dark', (0, 5.0, 0.4), (0.05, 4.2, 0.05), False)
    for out in ((1, 0, 0), (-1, 0, 0)):
        panel(m, 'sail', 'white', [(0, 1.4, 0.3), (0, 9.0, 0.35), (0, 1.4, -2.4)], out)
        panel(m, 'sail', 'white', [(0, 1.6, 0.55), (0, 8.2, 0.5), (0, 1.6, 2.8)], out)
    return m

def write_rig(name, m, parts):
    for part in parts:
        if not any(fc[0] == part for fc in m.F):
            a = m.v((0, 0.02, 0)); b = m.v((0.01, 0.02, 0)); c = m.v((0, 0.02, 0.01))
            m.F.append([part, 'dark', a, b, c])
    with open(os.path.join(HERE, name + '.mtl'), 'w') as f:
        for k, (r, g, b) in MTLS.items(): f.write('newmtl %s\nKd %.3f %.3f %.3f\n\n' % (k, r, g, b))
    with open(os.path.join(HERE, name + '.obj'), 'w') as f:
        f.write('# Grand Thumb Auto VI %s\nmtllib %s.mtl\n' % (name, name))
        for x, y, z in m.V: f.write('v %.4f %.4f %.4f\n' % (x, y, z))
        for part in parts:
            f.write('o %s\n' % part); cur = None
            for p, mt, a, b, c in m.F:
                if p != part: continue
                if mt != cur: f.write('usemtl %s\n' % mt); cur = mt
                f.write('f %d %d %d\n' % (a, b, c))
    if parts == PARTS or name in ('umbrella', 'lounger'):
        with open(os.path.join(HERE, name + '.rig'), 'w') as f:
            f.write('# %s: parts painted at draw time\npart %s parent -1 pivot 0 0 0\n' % (name, parts[0]))
            for p in parts[1:]: f.write('part %s parent %s pivot 0 0 0\n' % (p, parts[0]))
    print('%-8s %4d tris' % (name, len(m.F)))

if __name__ == '__main__':
    for name, fn in (('house', house), ('shop', shop), ('hotel', hotel), ('gas', gas),
                     ('police', police), ('shack', shack), ('motel', motel), ('warehouse', warehouse),
                     ('mansion', mansion), ('store', store), ('tower', lambda: tower(9, 'tower')),
                     ('tower2', lambda: tower(15, 'tower2')), ('hangar', hangar), ('terminal', terminal), ('ctower', ctower)):
        write_rig('bld_' + name, fn(), PARTS)
    write_rig('lamp', lamp(), ['pole'])
    write_rig('umbrella', umbrella(), ['pole', 'canopy', 'canopy2'])
    write_rig('lounger', lounger(), ['pole', 'canopy'])
    write_rig('boat', boat(), ['hull', 'cabin'])
    write_rig('sailboat', sailboat(), ['hull', 'sail'])
    write_rig('palm', palm(False), ['trunk', 'leaf'])
    write_rig('palm_lo', palm(True), ['trunk', 'leaf'])

def write_glows():
    """additive glow sprites, 8 colours in a row of 16 px cells:
    warm, pink, cyan, violet, red, amber, white-hot, green"""
    from PIL import Image
    N = 16
    cols = [(255, 226, 170), (255, 70, 190), (60, 230, 255), (170, 90, 255),
            (255, 50, 40), (255, 170, 40), (255, 255, 255), (80, 255, 130)]
    # row 0: bright glows for lights; row 1: dim, soft-edged patches for light
    # spilled on the ground and reflections on wet roads
    im = Image.new('RGB', (N * len(cols), N * 2))
    for i, col in enumerate(cols):
        for y in range(N):
            for x in range(N):
                r = math.hypot(x + 0.5 - N / 2, y + 0.5 - N / 2) / (N / 2)
                k = max(0.0, 1 - r) ** 1.7
                core = max(0.0, 1 - r * 2.6)
                c = [col[j] * k + (255 - col[j] * k) * core * 0.85 for j in range(3)]
                im.putpixel((i * N + x, y), tuple(int(min(255, v)) for v in c))
                k2 = max(0.0, 1 - r) ** 2.2 * 0.45
                im.putpixel((i * N + x, N + y), tuple(int(col[j] * k2) for j in range(3)))
    im.save(os.path.join(HERE, 'glows.png'))
    print('glows.png')

if __name__ == '__main__':
    write_glows()
