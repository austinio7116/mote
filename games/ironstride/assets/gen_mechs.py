#!/usr/bin/env python3
"""Ironstride: the mech chassis, as boxy low-poly parts (one OBJ per part per chassis) and
src/chassis_meta.h with each chassis's joints. Run, then `mote bake games/ironstride`.

Axes: x right, y up, z forward. Every part is modelled about its joint:
  pelvis (hip centre) / thigh (hip joint, hangs down) / shin (knee) / foot (ankle)
  torso (waist, on top of the pelvis; it twists) / arm_l, arm_r (shoulder; they pitch)
Materials: 'hull' is the paint (the game recolours it per side), 'trim' a darker panel,
'metal' joints and barrels, 'glass' the canopy, 'glow' vents and sensor lights."""
import os, math
HERE = os.path.dirname(os.path.abspath(__file__))
MT = {'hull': (255, 0, 255), 'trim': (70, 76, 92), 'metal': (46, 48, 58), 'glass': (255, 190, 70), 'glow': (255, 90, 40)}

class Obj:
    def __init__(s): s.v = []; s.f = []
    def vert(s, p): s.v.append(tuple(p)); return len(s.v)
    def quad(s, m, ids, inside):
        """a face, wound so its normal points away from `inside`"""
        p = [s.v[i - 1] for i in ids]
        a = [p[1][k] - p[0][k] for k in range(3)]; b = [p[2][k] - p[0][k] for k in range(3)]
        n = (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
        c = [sum(q[k] for q in p) / len(p) for k in range(3)]
        if sum(n[k] * (c[k] - inside[k]) for k in range(3)) < 0: ids = ids[::-1]
        s.f.append((m, tuple(ids)))
    def hexa(s, m, lo, hi, top=None, bot=None):
        """a box from lo to hi; top/bot = ((x0,z0),(x1,z1)) replace the x/z extent of that end (taper, shear).
        m: one material, or a dict of faces: 'top','bot','front','back','left','right', '*' the rest"""
        (x0, y0, z0), (x1, y1, z1) = lo, hi
        b = bot or ((x0, z0), (x1, z1)); t = top or ((x0, z0), (x1, z1))
        B = [s.vert((b[0][0], y0, b[0][1])), s.vert((b[1][0], y0, b[0][1])), s.vert((b[1][0], y0, b[1][1])), s.vert((b[0][0], y0, b[1][1]))]
        T = [s.vert((t[0][0], y1, t[0][1])), s.vert((t[1][0], y1, t[0][1])), s.vert((t[1][0], y1, t[1][1])), s.vert((t[0][0], y1, t[1][1]))]
        c = ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)
        mm = (lambda k: m.get(k, m.get('*'))) if isinstance(m, dict) else (lambda k: m)
        s.quad(mm('bot'), B, c); s.quad(mm('top'), T, c)
        s.quad(mm('back'), [B[0], B[1], T[1], T[0]], c); s.quad(mm('front'), [B[3], B[2], T[2], T[3]], c)
        s.quad(mm('left'), [B[0], B[3], T[3], T[0]], c); s.quad(mm('right'), [B[1], B[2], T[2], T[1]], c)
    def barrel(s, m, x, y, z0, z1, r):
        s.hexa(m, (x - r, y - r, z0), (x + r, y + r, z1))
    def write(s, name):
        with open(os.path.join(HERE, name + '.mtl'), 'w') as f:
            for k, c in MT.items(): f.write('newmtl %s\nKd %.3f %.3f %.3f\n\n' % (k, c[0] / 255, c[1] / 255, c[2] / 255))
        order = ['hull', 'trim', 'metal', 'glass', 'glow']
        with open(os.path.join(HERE, name + '.obj'), 'w') as f:
            f.write('# Ironstride %s\nmtllib %s.mtl\n' % (name, name))
            for p in s.v: f.write('v %.4f %.4f %.4f\n' % p)
            for m in order:
                fs = [ids for (mm, ids) in s.f if mm == m]
                if fs: f.write('usemtl %s\n' % m)
                for ids in fs: f.write('f ' + ' '.join(str(i) for i in ids) + '\n')

def mirror(build):
    """arm builders take sx = -1 (left) or +1 (right)"""
    return build

# ---------------------------------------------------------------- shared limbs
def leg_parts(name, lt, ls, w, bird, foot_l, foot_w, foot_h):
    """thigh / shin / foot. Human legs hang straight; bird legs: the thigh slopes forward and the shin back."""
    t = Obj(); k = w
    t.hexa({'*': 'hull', 'front': 'trim'}, (-k * 0.62, -lt, -k * 0.6), (k * 0.62, 0.12 * lt, k * 0.6), top=((-k * 0.7, -k * 0.7), (k * 0.7, k * 0.7)))
    t.hexa('metal', (-k * 0.75, -lt - k * 0.3, -k * 0.38), (k * 0.75, -lt + k * 0.3, k * 0.38))            # the knee
    t.write(name + '_thigh')
    s = Obj()
    s.hexa({'*': 'hull', 'back': 'trim'}, (-k * 0.5, -ls, -k * 0.45), (k * 0.5, 0, k * 0.5), top=((-k * 0.58, -k * 0.55), (k * 0.58, k * 0.62)), bot=((-k * 0.42, -k * 0.36), (k * 0.42, k * 0.36)))
    s.hexa('trim', (-k * 0.3, -ls * 0.75, k * 0.45), (k * 0.3, -ls * 0.2, k * 0.72))                        # a shin guard
    s.write(name + '_shin')
    f = Obj()
    f.hexa({'*': 'trim', 'top': 'hull'}, (-foot_w, -foot_h, -foot_l * 0.42), (foot_w, 0, foot_l * 0.58), top=((-foot_w * 0.7, -foot_l * 0.3), (foot_w * 0.7, foot_l * 0.3)))
    if bird:
        for sx in (-1, 1): f.hexa('metal', (sx * foot_w * 0.55 - 0.12 * foot_w, -foot_h, foot_l * 0.5), (sx * foot_w * 0.55 + 0.12 * foot_w, -foot_h * 0.45, foot_l * 0.95))
        f.hexa('metal', (-0.14 * foot_w, -foot_h, -foot_l * 0.8), (0.14 * foot_w, -foot_h * 0.5, -foot_l * 0.4))
    else:
        f.hexa('metal', (-foot_w * 0.8, -foot_h, foot_l * 0.55), (foot_w * 0.8, -foot_h * 0.4, foot_l * 0.8))
    f.write(name + '_foot')

def pelvis(name, w, h, d):
    o = Obj()
    o.hexa({'*': 'trim', 'front': 'hull'}, (-w, -h * 0.5, -d), (w, h * 0.5, d), bot=((-w * 0.6, -d * 0.7), (w * 0.6, d * 0.7)))
    o.hexa('metal', (-w * 1.25, -h * 0.25, -d * 0.4), (w * 1.25, h * 0.25, d * 0.4))                          # the hip axle
    o.hexa('metal', (-w * 0.4, h * 0.5, -d * 0.4), (w * 0.4, h * 0.5 + 0.25, d * 0.4))                        # the waist ring
    o.write(name + '_pelvis')

CH = []   # the meta rows

# ---------------------------------------------------------------- KESTREL: 25 t scout, bird legs, a pod with a pointed nose
def kestrel():
    n = 'kestrel'
    leg_parts(n, 1.9, 2.3, 0.5, True, 1.7, 0.42, 0.35)
    pelvis(n, 0.75, 0.6, 0.6)
    o = Obj()
    o.hexa({'*': 'hull', 'bot': 'trim'}, (-1.0, 0.25, -1.5), (1.0, 1.75, 1.0), top=((-0.75, -1.2), (0.75, 0.7)))                          # the pod
    o.hexa({'*': 'hull', 'top': 'glass', 'front': 'glass'}, (-0.8, 0.55, 1.0), (0.8, 1.55, 2.3), top=((-0.5, 1.0), (0.5, 1.5)), bot=((-0.7, 1.0), (0.7, 2.3)))   # the nose and canopy
    o.hexa('trim', (-0.55, 1.75, -1.1), (0.55, 2.0, 0.0))                                                        # a spine plate
    o.hexa('glow', (-0.6, 0.6, -1.56), (0.6, 1.3, -1.5))                                                         # the exhaust
    o.barrel('metal', 0, 0.2, 1.4, 2.7, 0.12)                                                                    # a chin gun
    o.hexa('metal', (-1.45, 0.75, -0.35), (1.45, 1.15, 0.35))                                                    # the shoulder axle
    o.write(n + '_torso')
    for sx, tag in ((-1, 'l'), (1, 'r')):
        a = Obj()
        a.hexa({'*': 'hull', 'front': 'trim'}, (-0.32, -0.45, -0.9), (0.32, 0.45, 1.2))
        a.barrel('metal', 0, 0.12, 1.2, 2.2, 0.1); a.barrel('metal', 0, -0.2, 1.2, 1.9, 0.08)
        a.hexa('trim', (sx * 0.32, -0.1, -0.7), (sx * 0.5, 0.1, 0.6))                                            # a fin
        a.write(n + '_arm_' + tag)
    CH.append(dict(name=n, tons=25, bird=1, hipx=0.95, lt=1.9, ls=2.3, footh=0.35, waist=0.55, sh=(1.75, 0.95, 0.0), eye=(0, 1.15, 1.6),
                   muz_arm=(0, 0.1, 2.2), muz_torso=(0, 0.2, 2.7), radius=2.2, stride=0.62, knee=0.75))

# ---------------------------------------------------------------- LANCER: 45 t, humanoid, an all-rounder
def lancer():
    n = 'lancer'
    leg_parts(n, 2.3, 2.5, 0.68, False, 1.9, 0.6, 0.45)
    pelvis(n, 1.05, 0.8, 0.75)
    o = Obj()
    o.hexa({'*': 'hull', 'back': 'trim'}, (-1.35, 0.25, -1.0), (1.35, 2.5, 1.0), bot=((-0.95, -0.75), (0.95, 0.8)), top=((-1.5, -0.95), (1.5, 1.05)))   # the chest
    o.hexa({'*': 'hull', 'front': 'glass'}, (-0.55, 2.5, -0.3), (0.55, 3.25, 0.95), top=((-0.42, -0.2), (0.42, 0.6)))                  # the head
    o.hexa('trim', (-0.9, 1.0, 1.0), (0.9, 2.2, 1.3), top=((-0.75, 1.0), (0.75, 1.2)))                                                 # a chest plate
    o.hexa('glow', (-0.5, 0.6, 1.0), (0.5, 0.85, 1.08))
    o.hexa('trim', (-1.0, 0.9, -1.5), (1.0, 2.6, -1.0))                                                                                # the pack
    o.hexa('glow', (-0.7, 1.2, -1.56), (0.7, 1.6, -1.5))
    o.hexa('metal', (-2.0, 1.75, -0.4), (2.0, 2.25, 0.4))                                                                              # the shoulder axle
    o.write(n + '_torso')
    for sx, tag in ((-1, 'l'), (1, 'r')):
        a = Obj()
        a.hexa({'*': 'hull', 'top': 'trim'}, (-0.55, -0.2, -0.75), (0.55, 0.75, 0.75), top=((-0.45, -0.6), (0.45, 0.6)))               # the shoulder pad
        a.hexa('trim', (-0.36, -1.5, -0.4), (0.36, -0.2, 0.4))                                                                         # the upper arm
        a.hexa({'*': 'hull', 'front': 'metal'}, (-0.45, -2.25, -0.5), (0.45, -1.4, 1.5))                                                # the forearm, a gun housing
        a.barrel('metal', 0, -1.8, 1.5, 2.6, 0.16)
        a.write(n + '_arm_' + tag)
    CH.append(dict(name=n, tons=45, bird=0, hipx=1.0, lt=2.3, ls=2.5, footh=0.45, waist=0.65, sh=(2.3, 2.0, 0.0), eye=(0, 2.85, 0.6),
                   muz_arm=(0, -1.8, 2.6), muz_torso=(0, 1.6, 1.3), radius=2.6, stride=0.5, knee=0.6))

# ---------------------------------------------------------------- WARDEN: 65 t, broad, missile boxes on the shoulders
def warden():
    n = 'warden'
    leg_parts(n, 2.6, 2.8, 0.9, False, 2.4, 0.8, 0.55)
    pelvis(n, 1.4, 1.0, 0.95)
    o = Obj()
    o.hexa({'*': 'hull', 'back': 'trim'}, (-1.9, 0.25, -1.3), (1.9, 2.7, 1.3), bot=((-1.3, -1.0), (1.3, 1.0)), top=((-2.1, -1.2), (2.1, 1.1)))
    o.hexa({'*': 'hull', 'front': 'glass', 'top': 'trim'}, (-0.8, 1.9, 1.1), (0.8, 2.8, 2.0), top=((-0.6, 1.1), (0.6, 1.6)), bot=((-0.7, 1.1), (0.7, 2.0)))   # a jutting cockpit
    for sx in (-1, 1):
        o.hexa({'*': 'trim', 'front': 'metal'}, (sx * 1.55 - 0.75, 2.7, -1.0), (sx * 1.55 + 0.75, 3.9, 1.1))                             # a missile box
        for i in range(2):
            for j in range(2): o.hexa('glow', (sx * 1.55 - 0.5 + i * 0.55, 2.95 + j * 0.5, 1.1), (sx * 1.55 - 0.5 + i * 0.55 + 0.4, 2.95 + j * 0.5 + 0.35, 1.14))
    o.hexa('trim', (-1.2, 0.5, 1.3), (1.2, 1.7, 1.6), top=((-1.0, 1.3), (1.0, 1.45)))
    o.hexa('glow', (-0.9, 0.9, -1.36), (0.9, 1.5, -1.3))
    o.hexa('metal', (-2.7, 1.7, -0.5), (2.7, 2.3, 0.5))
    o.write(n + '_torso')
    for sx, tag in ((-1, 'l'), (1, 'r')):
        a = Obj()
        a.hexa({'*': 'hull', 'top': 'trim'}, (-0.65, -0.5, -0.9), (0.65, 0.7, 0.9))
        a.hexa('trim', (-0.45, -1.7, -0.5), (0.45, -0.5, 0.5))
        a.hexa({'*': 'hull', 'front': 'metal'}, (-0.6, -2.7, -0.8), (0.6, -1.6, 1.8))
        a.barrel('metal', -0.22, -2.0, 1.8, 3.0, 0.17); a.barrel('metal', 0.22, -2.0, 1.8, 3.0, 0.17); a.barrel('metal', 0, -2.4, 1.8, 2.7, 0.13)
        a.write(n + '_arm_' + tag)
    CH.append(dict(name=n, tons=65, bird=0, hipx=1.35, lt=2.6, ls=2.8, footh=0.55, waist=0.75, sh=(3.05, 2.0, 0.0), eye=(0, 2.35, 1.5),
                   muz_arm=(0, -2.1, 3.0), muz_torso=(1.55, 3.3, 1.2), radius=3.3, stride=0.44, knee=0.5))

# ---------------------------------------------------------------- COLOSSUS: 95 t, hunched, a great gun on one shoulder
def colossus():
    n = 'colossus'
    leg_parts(n, 2.8, 3.0, 1.15, False, 3.0, 1.05, 0.7)
    pelvis(n, 1.8, 1.2, 1.2)
    o = Obj()
    o.hexa({'*': 'hull', 'back': 'trim'}, (-2.4, 0.25, -1.6), (2.4, 3.0, 1.7), bot=((-1.6, -1.2), (1.6, 1.2)), top=((-2.6, -1.6), (2.6, 2.1)))     # a hunched hull, leaning forward
    o.hexa({'*': 'hull', 'front': 'trim'}, (-1.7, 1.2, 1.7), (1.7, 2.8, 2.5), top=((-1.5, 1.7), (1.5, 2.3)), bot=((-1.3, 1.7), (1.3, 2.2)))        # the prow
    o.hexa('glass', (-0.7, 2.1, 2.3), (0.7, 2.65, 2.56))                                                                                   # a slit of canopy
    o.hexa('trim', (-2.2, 3.0, -1.3), (2.2, 3.5, 1.2))
    o.hexa({'*': 'trim', 'front': 'metal'}, (0.6, 3.5, -1.6), (2.2, 4.5, 0.8))                                                              # the gun mount
    o.barrel('metal', 1.4, 4.0, 0.8, 4.6, 0.3); o.hexa('trim', (1.0, 3.6, 4.0), (1.8, 4.4, 4.6))
    o.hexa({'*': 'trim', 'front': 'metal'}, (-2.2, 3.5, -1.0), (-0.9, 4.3, 0.9))                                                            # a missile rack
    for i in range(3): o.hexa('glow', (-2.05 + i * 0.4, 3.7, 0.9), (-1.75 + i * 0.4, 4.1, 0.94))
    o.hexa('glow', (-1.2, 0.9, -1.66), (1.2, 1.7, -1.6))
    o.hexa('metal', (-3.3, 1.9, -0.6), (3.3, 2.6, 0.6))
    o.write(n + '_torso')
    for sx, tag in ((-1, 'l'), (1, 'r')):
        a = Obj()
        a.hexa({'*': 'hull', 'top': 'trim'}, (-0.8, -0.6, -1.1), (0.8, 0.9, 1.1), top=((-0.65, -0.9), (0.65, 0.9)))
        a.hexa('trim', (-0.55, -1.9, -0.6), (0.55, -0.6, 0.6))
        a.hexa({'*': 'hull', 'front': 'metal'}, (-0.8, -3.1, -1.0), (0.8, -1.8, 2.0))
        for i in (-1, 1):
            for j in (-1, 1): a.barrel('metal', i * 0.3, -2.45 + j * 0.3, 2.0, 3.2, 0.15)
        a.write(n + '_arm_' + tag)
    CH.append(dict(name=n, tons=95, bird=0, hipx=1.75, lt=2.8, ls=3.0, footh=0.7, waist=0.9, sh=(3.8, 2.25, 0.0), eye=(0, 2.4, 2.3),
                   muz_arm=(0, -2.45, 3.2), muz_torso=(1.4, 4.0, 4.6), radius=4.0, stride=0.36, knee=0.42))

# ---------------------------------------------------------------- JACKAL: 35 t, a lean runner with a long snout
def jackal():
    n = 'jackal'
    leg_parts(n, 2.2, 2.3, 0.55, False, 1.7, 0.5, 0.4)
    pelvis(n, 0.85, 0.65, 0.6)
    o = Obj()
    o.hexa({'*': 'hull', 'back': 'trim'}, (-1.05, 0.25, -0.9), (1.05, 2.0, 0.9), bot=((-0.7, -0.6), (0.7, 0.7)), top=((-1.2, -0.9), (1.2, 0.9)))
    o.hexa({'*': 'hull', 'top': 'glass'}, (-0.5, 1.5, 0.9), (0.5, 2.2, 2.4), top=((-0.35, 0.9), (0.35, 1.9)), bot=((-0.45, 0.9), (0.45, 2.4)))       # the snout, glazed on top
    o.hexa('trim', (-0.25, 2.0, -0.8), (0.25, 2.9, 0.1), top=((-0.12, -0.8), (0.12, -0.3)))                                                    # a dorsal fin
    o.hexa('glow', (-0.5, 0.7, -0.96), (0.5, 1.2, -0.9))
    o.hexa('metal', (-1.6, 1.3, -0.35), (1.6, 1.75, 0.35))
    o.write(n + '_torso')
    for sx, tag in ((-1, 'l'), (1, 'r')):
        a = Obj()
        a.hexa({'*': 'hull', 'top': 'trim'}, (-0.4, -0.3, -0.6), (0.4, 0.5, 0.6))
        a.hexa('trim', (-0.28, -1.3, -0.3), (0.28, -0.3, 0.3))
        a.hexa({'*': 'hull', 'front': 'metal'}, (-0.35, -1.9, -0.4), (0.35, -1.2, 1.3))
        a.barrel('metal', 0, -1.55, 1.3, 2.3, 0.12)
        a.write(n + '_arm_' + tag)
    CH.append(dict(name=n, tons=35, bird=0, hipx=0.85, lt=2.2, ls=2.3, footh=0.4, waist=0.55, sh=(1.9, 1.5, 0.0), eye=(0, 1.9, 1.6),
                   muz_arm=(0, -1.55, 2.3), muz_torso=(0, 1.2, 2.4), radius=2.3, stride=0.58, knee=0.7))

# ---------------------------------------------------------------- VAGRANT: 55 t, bird legs, two missile drums for arms
def vagrant():
    n = 'vagrant'
    leg_parts(n, 2.4, 2.9, 0.75, True, 2.3, 0.65, 0.5)
    pelvis(n, 1.1, 0.85, 0.85)
    o = Obj()
    o.hexa({'*': 'hull', 'bot': 'trim'}, (-1.3, 0.25, -1.7), (1.3, 2.2, 1.4), top=((-1.0, -1.4), (1.0, 1.0)))
    o.hexa({'*': 'hull', 'front': 'glass', 'top': 'trim'}, (-0.9, 0.9, 1.4), (0.9, 2.0, 2.3), top=((-0.6, 1.4), (0.6, 1.9)), bot=((-0.8, 1.4), (0.8, 2.3)))
    o.hexa('trim', (-0.7, 2.2, -1.3), (0.7, 2.6, 0.3)); o.hexa('glow', (-0.8, 0.7, -1.76), (0.8, 1.5, -1.7))
    o.barrel('metal', -0.5, 0.45, 1.6, 2.9, 0.13); o.barrel('metal', 0.5, 0.45, 1.6, 2.9, 0.13)
    o.hexa('metal', (-2.0, 1.1, -0.45), (2.0, 1.6, 0.45))
    o.write(n + '_torso')
    for sx, tag in ((-1, 'l'), (1, 'r')):
        a = Obj()
        a.hexa({'*': 'hull', 'front': 'metal', 'back': 'trim'}, (-0.6, -0.75, -1.3), (0.6, 0.75, 1.3))                                         # the drum
        for i in range(3):
            for j in range(3): a.hexa('glow', (-0.42 + i * 0.3, -0.5 + j * 0.37, 1.3), (-0.42 + i * 0.3 + 0.22, -0.5 + j * 0.37 + 0.26, 1.34))
        a.write(n + '_arm_' + tag)
    CH.append(dict(name=n, tons=55, bird=1, hipx=1.25, lt=2.4, ls=2.9, footh=0.5, waist=0.7, sh=(2.5, 1.35, 0.0), eye=(0, 1.55, 1.9),
                   muz_arm=(0, 0.0, 1.4), muz_torso=(0.5, 0.45, 2.9), radius=3.0, stride=0.55, knee=0.7))

# ---------------------------------------------------------------- RAVAGER: 75 t, low and wide, both arms great cannon
def ravager():
    n = 'ravager'
    leg_parts(n, 2.5, 2.7, 1.0, False, 2.7, 0.9, 0.6)
    pelvis(n, 1.6, 1.0, 1.0)
    o = Obj()
    o.hexa({'*': 'hull', 'back': 'trim'}, (-2.3, 0.25, -1.4), (2.3, 2.2, 1.5), bot=((-1.4, -1.0), (1.4, 1.1)), top=((-2.0, -1.2), (2.0, 1.2)))
    o.hexa({'*': 'hull', 'front': 'glass'}, (-0.7, 2.2, -0.2), (0.7, 2.9, 1.3), top=((-0.5, 0.0), (0.5, 0.9)))                                  # a low turret of a head
    o.hexa('trim', (-2.5, 1.6, -1.0), (-1.7, 2.7, 1.0)); o.hexa('trim', (1.7, 1.6, -1.0), (2.5, 2.7, 1.0))                                       # shoulder guards
    o.hexa('trim', (-1.3, 0.6, 1.5), (1.3, 1.6, 1.85)); o.hexa('glow', (-1.0, 0.8, -1.46), (1.0, 1.5, -1.4))
    o.hexa('metal', (-3.1, 1.4, -0.5), (3.1, 2.0, 0.5))
    o.write(n + '_torso')
    for sx, tag in ((-1, 'l'), (1, 'r')):
        a = Obj()
        a.hexa({'*': 'hull', 'top': 'trim'}, (-0.7, -0.8, -1.4), (0.7, 0.8, 1.6))                                                              # the breech
        a.barrel('metal', 0, 0, 1.6, 4.4, 0.3); a.hexa('trim', (-0.42, -0.42, 3.9), (0.42, 0.42, 4.4))                                          # the barrel and its brake
        a.barrel('metal', 0, -0.6, 1.6, 2.6, 0.14)
        a.write(n + '_arm_' + tag)
    CH.append(dict(name=n, tons=75, bird=0, hipx=1.55, lt=2.5, ls=2.7, footh=0.6, waist=0.8, sh=(3.5, 1.7, 0.0), eye=(0, 2.55, 0.9),
                   muz_arm=(0, 0, 4.4), muz_torso=(0, 1.1, 1.9), radius=3.6, stride=0.42, knee=0.48))

# ---------------------------------------------------------------- BEHEMOTH: 100 t, a walking fortress
def behemoth():
    n = 'behemoth'
    leg_parts(n, 3.0, 3.2, 1.3, False, 3.3, 1.2, 0.8)
    pelvis(n, 2.0, 1.3, 1.3)
    o = Obj()
    o.hexa({'*': 'hull', 'back': 'trim'}, (-2.7, 0.25, -1.8), (2.7, 3.4, 1.8), bot=((-1.8, -1.3), (1.8, 1.3)))
    o.hexa({'*': 'trim', 'front': 'hull'}, (-2.0, 0.8, 1.8), (2.0, 3.0, 2.4), top=((-1.7, 1.8), (1.7, 2.2)))                                     # a glacis
    o.hexa({'*': 'hull', 'front': 'glass'}, (-0.8, 3.4, 0.2), (0.8, 4.2, 1.7), top=((-0.6, 0.4), (0.6, 1.3)))
    for sx in (-1, 1):
        o.hexa({'*': 'trim', 'front': 'metal'}, (sx * 2.0 - 0.8, 3.4, -1.5), (sx * 2.0 + 0.8, 4.8, 1.0))                                          # twin racks
        for i in range(2):
            for j in range(3): o.hexa('glow', (sx * 2.0 - 0.55 + i * 0.6, 3.6 + j * 0.38, 1.0), (sx * 2.0 - 0.55 + i * 0.6 + 0.45, 3.6 + j * 0.38 + 0.26, 1.04))
    o.barrel('metal', 0, 1.6, 2.3, 4.2, 0.26)                                                                                              # a hull gun
    o.hexa('glow', (-1.4, 1.0, -1.86), (1.4, 2.0, -1.8))
    o.hexa('metal', (-3.7, 2.2, -0.7), (3.7, 3.0, 0.7))
    o.write(n + '_torso')
    for sx, tag in ((-1, 'l'), (1, 'r')):
        a = Obj()
        a.hexa({'*': 'hull', 'top': 'trim'}, (-0.9, -0.7, -1.2), (0.9, 1.1, 1.2), top=((-0.7, -1.0), (0.7, 1.0)))
        a.hexa('trim', (-0.6, -2.2, -0.7), (0.6, -0.7, 0.7))
        a.hexa({'*': 'hull', 'front': 'metal'}, (-0.9, -3.6, -1.1), (0.9, -2.1, 2.2))
        a.barrel('metal', -0.35, -2.6, 2.2, 3.7, 0.2); a.barrel('metal', 0.35, -2.6, 2.2, 3.7, 0.2); a.barrel('metal', 0, -3.2, 2.2, 3.3, 0.16)
        a.write(n + '_arm_' + tag)
    CH.append(dict(name=n, tons=100, bird=0, hipx=1.95, lt=3.0, ls=3.2, footh=0.8, waist=0.95, sh=(4.3, 2.6, 0.0), eye=(0, 3.8, 1.3),
                   muz_arm=(0, -2.7, 3.7), muz_torso=(2.0, 4.1, 1.1), radius=4.4, stride=0.33, knee=0.4))

# ---------------------------------------------------------------- vehicles: a hull (the "pelvis") and a turret (the "torso"); bird = 2 marks them
def stub(name):
    for p in ('thigh', 'shin', 'foot', 'arm_l', 'arm_r'):
        o = Obj(); o.hexa({'*': 'metal', 'top': 'trim'}, (-0.05, -0.05, -0.05), (0.05, 0.05, 0.05)); o.write(name + '_' + p)   # (two materials: a part bakes as a model)
def rhino():
    n = 'rhino'; stub(n)
    o = Obj()
    o.hexa({'*': 'hull', 'bot': 'metal'}, (-2.2, -0.6, -3.4), (2.2, 0.9, 3.4), top=((-1.9, -3.0), (1.9, 2.4)))
    for sx in (-1, 1): o.hexa('metal', (sx * 2.2 - 0.5, -1.4, -3.6), (sx * 2.2 + 0.5, 0.1, 3.6), bot=((sx * 2.2 - 0.5, -3.0), (sx * 2.2 + 0.5, 3.0)))   # the tracks
    o.hexa('glow', (-1.0, 0.0, -3.46), (1.0, 0.5, -3.4))
    o.write(n + '_pelvis')
    t = Obj()
    t.hexa({'*': 'hull', 'top': 'trim'}, (-1.4, 0.0, -1.6), (1.4, 1.1, 1.5), top=((-1.1, -1.3), (1.1, 1.0)))
    t.barrel('metal', 0, 0.55, 1.5, 5.0, 0.22); t.hexa('trim', (-0.3, 0.25, 4.5), (0.3, 0.85, 5.0))
    t.hexa('glass', (-0.5, 1.1, -0.6), (0.1, 1.4, 0.0))
    t.write(n + '_torso')
    CH.append(dict(name=n, tons=40, bird=2, hipx=0, lt=0, ls=0, footh=1.4, waist=0.9, sh=(1.5, 0.5, 0.0), eye=(0, 1.2, 0.0),
                   muz_arm=(0, 0, 1), muz_torso=(0, 0.55, 5.0), radius=3.2, stride=0.3, knee=0.3))
def mule():
    n = 'mule'; stub(n)
    o = Obj()
    o.hexa({'*': 'trim', 'bot': 'metal'}, (-1.8, -0.4, -4.0), (1.8, 0.2, 4.0))
    for sx in (-1, 1):
        for z in (-2.8, 0.0, 2.8): o.hexa('metal', (sx * 1.8 - 0.35, -1.3, z - 0.75), (sx * 1.8 + 0.35, 0.0, z + 0.75))                         # six wheels
    o.hexa({'*': 'hull', 'front': 'glass'}, (-1.7, 0.2, 2.0), (1.7, 2.2, 4.0), top=((-1.5, 2.2), (1.5, 3.4)))                                   # the cab
    o.hexa('hull', (-1.7, 0.2, -3.9), (1.7, 2.6, 1.7)); o.hexa('trim', (-1.75, 1.2, -3.95), (1.75, 1.5, 1.75))                                  # the load
    o.write(n + '_pelvis')
    t = Obj(); t.hexa({'*': 'metal', 'top': 'trim'}, (-0.3, 0, -0.3), (0.3, 0.3, 0.3)); t.write(n + '_torso')
    CH.append(dict(name=n, tons=30, bird=2, hipx=0, lt=0, ls=0, footh=1.3, waist=2.6, sh=(1.5, 0.5, 0.0), eye=(0, 1.0, 0.0),
                   muz_arm=(0, 0, 1), muz_torso=(0, 0.3, 1.0), radius=3.2, stride=0.3, knee=0.3))

def meta():
    with open(os.path.join(HERE, '..', 'src', 'chassis_meta.h'), 'w') as f:
        f.write('/* GENERATED by assets/gen_mechs.py: each chassis\'s parts and joints. Do not edit. */\n')
        for c in CH:
            for p in ('pelvis', 'torso', 'thigh', 'shin', 'foot', 'arm_l', 'arm_r'): f.write('#include "%s_%s.h"\n' % (c['name'], p))
        f.write('#define NCHASSIS_MESH %d\nstatic const ChassisMesh CHASSIS_MESH[NCHASSIS_MESH] = {\n' % len(CH))
        for c in CH:
            n = c['name']
            f.write('    { &%s_pelvis, &%s_torso, &%s_thigh, &%s_shin, &%s_foot, &%s_arm_l, &%s_arm_r,\n' % ((n,) * 7))
            f.write('      %d, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, { %.3ff, %.3ff, %.3ff }, { %.3ff, %.3ff, %.3ff }, { %.3ff, %.3ff, %.3ff }, { %.3ff, %.3ff, %.3ff }, %.3ff, %.3ff, %.3ff },\n' % (
                c['bird'], c['hipx'], c['lt'], c['ls'], c['footh'], c['waist'], *c['sh'], *c['eye'], *c['muz_arm'], *c['muz_torso'], c['radius'], c['stride'], c['knee']))
        f.write('};\n')

if __name__ == '__main__':
    kestrel(); jackal(); lancer(); vagrant(); warden(); ravager(); colossus(); behemoth(); rhino(); mule(); meta()
    print('mechs written:', ', '.join(c['name'] for c in CH))
