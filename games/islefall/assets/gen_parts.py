#!/usr/bin/env python3
"""Islefall: the models (OBJ + MTL), low-poly but rounded. Run, then `mote bake games/islefall`.
Axes: x right, y up, z forward. Body parts are modelled about their joints; weapons about the grip, pointing +z.
Colour keys the game repaints per outfit: top, pants, hat, skin."""
import os, math
HERE = os.path.dirname(os.path.abspath(__file__))
C = {'top': (255, 0, 255), 'pants': (0, 255, 255), 'hat': (255, 255, 0), 'skin': (0, 255, 0),
     'boot': (70, 56, 60), 'glove': (240, 240, 235), 'dark': (44, 46, 58), 'eye': (30, 30, 44), 'white': (250, 250, 250), 'steel': (150, 160, 176),
     'grip': (110, 74, 52), 'red': (230, 66, 60), 'blue': (70, 170, 250), 'gold': (255, 196, 50), 'wood': (176, 116, 66), 'orange': (255, 140, 40), 'green': (96, 190, 90), 'glass': (120, 220, 250)}
class Obj:
    def __init__(s): s.v = []; s.f = []
    def vert(s, p): s.v.append(p); return len(s.v)
    def face(s, m, ids, inside):
        p = [s.v[i - 1] for i in ids]
        a = [p[1][k] - p[0][k] for k in range(3)]; b = [p[2][k] - p[0][k] for k in range(3)]
        n = (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
        c = [sum(q[k] for q in p) / len(p) for k in range(3)]
        if sum(n[k] * (c[k] - inside[k]) for k in range(3)) < 0: ids = ids[::-1]
        s.f.append((m, tuple(ids)))
    def box(s, m, lo, hi, top=1.0):
        (x0, y0, z0), (x1, y1, z1) = lo, hi; cx, cz = (x0 + x1) / 2, (z0 + z1) / 2
        t = lambda x, z: (cx + (x - cx) * top, y1, cz + (z - cz) * top)
        B = [s.vert(p) for p in ((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1))]
        T = [s.vert(t(x, z)) for x, z in ((x0, z0), (x1, z0), (x1, z1), (x0, z1))]
        c = (cx, (y0 + y1) / 2, cz)
        for ids in (B, T, [B[0], B[1], T[1], T[0]], [B[1], B[2], T[2], T[1]], [B[2], B[3], T[3], T[2]], [B[3], B[0], T[0], T[3]]): s.face(m, ids, c)
    def loft(s, rings, n=6, axis='y', rot=0.5, cap=(True, True)):
        """rings: (t, rx, rz, ox, oz, material of the band up to the next ring) along an axis"""
        R = []
        for (t, rx, rz, ox, oz, m) in rings:
            row = []
            for k in range(n):
                a = 2 * math.pi * (k + rot) / n; u, v = ox + math.cos(a) * rx, oz + math.sin(a) * rz
                row.append(s.vert((u, t, v) if axis == 'y' else (u, v, t)))
            R.append(row)
        for i in range(len(R) - 1):
            a, b = rings[i], rings[i + 1]
            mid = ((a[3] + b[3]) / 2, (a[0] + b[0]) / 2, (a[4] + b[4]) / 2) if axis == 'y' else ((a[3] + b[3]) / 2, (a[4] + b[4]) / 2, (a[0] + b[0]) / 2)
            for k in range(n): s.face(a[5], [R[i][k], R[i][(k + 1) % n], R[i + 1][(k + 1) % n], R[i + 1][k]], mid)
        def end(i, o):
            r, q = rings[i], rings[o]; ins = (q[3], q[0], q[4]) if axis == 'y' else (q[3], q[4], q[0])
            s.face(r[5] if i == 0 else rings[i - 1][5], R[i], ins)
        if cap[0]: end(0, 1)
        if cap[1]: end(len(rings) - 1, len(rings) - 2)
    def write(s, name):
        used = []
        for m, _ in s.f:
            if m not in used: used.append(m)
        if len(used) == 1:                                   # two materials at least: a part always bakes as a model
            s.v += [(0, 0, 0), (0.001, 0, 0), (0, 0.001, 0)]; k = len(s.v); extra = 'dark' if used[0] != 'dark' else 'steel'; s.f.append((extra, (k - 2, k - 1, k))); used.append(extra)
        with open(os.path.join(HERE, name + '.mtl'), 'w') as f:
            for k in used: f.write('newmtl %s\nKd %.3f %.3f %.3f\n\n' % (k, *[c / 255 for c in C[k]]))
        with open(os.path.join(HERE, name + '.obj'), 'w') as f:
            f.write('# Islefall %s\nmtllib %s.mtl\n' % (name, name))
            for p in s.v: f.write('v %.4f %.4f %.4f\n' % p)
            for m in used:
                f.write('usemtl %s\n' % m)
                for mm, ids in s.f:
                    if mm == m: f.write('f ' + ' '.join(map(str, ids)) + '\n')
        NAMES.append(name)
NAMES = []

def body():
    o = Obj()                                                # torso: from the hips (0) to the neck (0.60); belt, jacket, a small pack
    o.loft([(-0.08, .17, .13, 0, 0, 'pants'), (0.04, .19, .14, 0, 0, 'dark'), (0.10, .18, .135, 0, 0, 'top'), (0.42, .25, .165, 0, 0, 'top'), (0.56, .17, .12, 0, 0, 'top'), (0.60, .08, .08, 0, 0, 'top')], n=8)
    o.box('dark', (-.14, .12, -.30), (.14, .46, -.13), .85); o.write('torso')
    o = Obj(); o.loft([(-.30, .062, .062, 0, 0, 'top'), (-.02, .085, .085, 0, 0, 'top'), (.06, .06, .06, 0, 0, 'top')], n=6); o.write('uparm')
    o = Obj(); o.loft([(-.22, .055, .055, 0, 0, 'skin'), (.0, .06, .06, 0, 0, 'skin')], n=6); o.loft([(-.36, .05, .05, 0, 0, 'glove'), (-.29, .085, .08, 0, 0, 'glove'), (-.20, .065, .065, 0, 0, 'glove')], n=6); o.write('forearm')
    o = Obj(); o.loft([(-.40, .075, .08, 0, 0, 'pants'), (.02, .11, .115, 0, 0, 'pants')], n=6); o.write('thigh')
    o = Obj(); o.loft([(-.26, .07, .075, 0, 0, 'pants'), (.0, .078, .082, 0, 0, 'pants')], n=6)
    o.loft([(-.42, .085, .14, 0, .045, 'boot'), (-.33, .085, .13, 0, .035, 'boot'), (-.22, .08, .085, 0, 0, 'boot')], n=6); o.write('shin')

def body_f():
    o = Obj()                                                # a woman's torso: narrower shoulders, a drawn-in waist, a short jacket over a belt
    o.loft([(-0.08, .165, .13, 0, 0, 'pants'), (0.03, .185, .14, 0, 0, 'dark'), (0.08, .165, .125, 0, 0, 'white'), (0.20, .135, .105, 0, 0, 'top'), (0.36, .195, .155, 0, .015, 'top'), (0.48, .20, .14, 0, 0, 'top'), (0.56, .13, .10, 0, 0, 'top'), (0.60, .065, .065, 0, 0, 'top')], n=8)
    o.box('dark', (-.11, .16, -.26), (.11, .44, -.12), .85); o.write('torso_f')
def heads_f():
    def fringe(o): o.loft([(.21, .205, .20, 0, -.005, 'hat'), (.33, .165, .165, 0, -.005, 'hat'), (.41, .05, .05, 0, 0, 'hat')], n=8)
    o = Obj(); skull(o); face(o); fringe(o)                                              # 6: a long ponytail and a headband
    o.loft([(.17, .212, .207, 0, 0, 'white'), (.215, .212, .207, 0, 0, 'white')], n=8); o.loft([(-.22, .02, .02, 0, -.36, 'hat'), (-.02, .075, .06, 0, -.33, 'hat'), (.20, .075, .07, 0, -.26, 'hat'), (.30, .04, .05, 0, -.17, 'hat')], n=6); o.write('head6')
    o = Obj(); skull(o); face(o)                                                         # 7: long hair down the back, a beanie
    o.loft([(-.16, .15, .05, 0, -.17, 'hat'), (.06, .20, .10, 0, -.13, 'hat'), (.24, .215, .17, 0, -.03, 'hat')], n=8); o.loft([(.21, .22, .215, 0, 0, 'top'), (.27, .225, .22, 0, 0, 'top'), (.38, .16, .16, 0, 0, 'top'), (.44, .04, .04, 0, 0, 'top')], n=8)
    for sx in (-1, 1): o.box('hat', (sx * .185 - .03, -.05, .0), (sx * .185 + .03, .24, .11))
    o.write('head7')
    o = Obj(); skull(o); face(o); fringe(o)                                              # 8: two buns, and round glasses
    for sx in (-1, 1): o.loft([(.30, .05, .05, sx * .15, -.03, 'hat'), (.38, .095, .095, sx * .16, -.03, 'hat'), (.46, .05, .05, sx * .16, -.03, 'hat')], n=6); o.box('gold', (sx * .078 - .045, .125, .185), (sx * .078 + .045, .22, .20)); o.box('eye', (sx * .078 - .03, .14, .195), (sx * .078 + .03, .205, .21))
    o.write('head8')
def face(o, y=.17, z=.185):
    for sx in (-1, 1): o.box('eye', (sx * .075 - .024, y - .035, z - .02), (sx * .075 + .024, y + .035, z + .012))
def skull(o, m='skin', top='skin'):
    o.loft([(0, .09, .09, 0, 0, m), (.05, .165, .165, 0, .01, m), (.20, .195, .19, 0, .005, top), (.33, .15, .15, 0, -.005, top), (.38, .06, .06, 0, -.01, top)], n=8)
def heads():
    o = Obj(); skull(o); face(o)                                                         # 0: a cap, peak forward, hair behind
    o.loft([(.22, .21, .21, 0, 0, 'hat'), (.34, .17, .17, 0, 0, 'hat'), (.41, .06, .06, 0, 0, 'hat')], n=8); o.box('hat', (-.13, .22, .15), (.13, .255, .36)); o.box('dark', (-.15, .04, -.225), (.15, .24, -.12)); o.write('head0')
    o = Obj(); o.loft([(0, .12, .12, 0, 0, 'hat'), (.06, .21, .21, 0, 0, 'hat'), (.24, .235, .23, 0, 0, 'hat'), (.38, .16, .16, 0, 0, 'hat'), (.43, .05, .05, 0, 0, 'hat')], n=8)   # 1: a racing helmet, a glowing visor
    o.box('glass', (-.16, .13, .14), (.16, .25, .245)); o.box('white', (-.03, .28, -.2), (.03, .44, .16)); o.write('head1')
    o = Obj(); skull(o); face(o, .15)                                                     # 2: a frog hood, eyes on top
    o.loft([(.02, .20, .16, 0, -.05, 'hat'), (.22, .23, .22, 0, -.02, 'hat'), (.37, .18, .18, 0, 0, 'hat'), (.43, .06, .06, 0, 0, 'hat')], n=8)
    for sx in (-1, 1): o.loft([(.36, .06, .06, sx * .12, .06, 'hat'), (.45, .075, .075, sx * .12, .06, 'white'), (.50, .04, .04, sx * .12, .06, 'white')], n=6); o.box('eye', (sx * .12 - .025, .42, .115), (sx * .12 + .025, .475, .145))
    o.write('head2')
    o = Obj(); o.loft([(0, .08, .08, 0, 0, 'dark'), (.04, .19, .16, 0, 0, 'hat'), (.34, .20, .17, 0, 0, 'hat'), (.38, .14, .12, 0, 0, 'hat')], n=8)                                      # 3: a robot: a screen for a face, an aerial
    o.box('dark', (-.14, .10, .13), (.14, .29, .185))
    for sx in (-1, 1): o.box('glass', (sx * .06 - .028, .16, .18), (sx * .06 + .028, .24, .20)); o.box('steel', (sx * .22 - .03, .13, -.05), (sx * .22 + .03, .26, .05))
    o.box('steel', (-.012, .38, -.012), (.012, .52, .012)); o.box('red', (-.035, .51, -.035), (.035, .58, .035)); o.write('head3')
    o = Obj(); skull(o); face(o)                                                         # 4: hair in a big bun, goggles up
    o.loft([(.10, .20, .15, 0, -.07, 'hat'), (.25, .215, .20, 0, -.02, 'hat'), (.37, .16, .16, 0, -.01, 'hat'), (.42, .05, .05, 0, 0, 'hat')], n=8); o.loft([(.38, .06, .06, 0, -.08, 'hat'), (.47, .11, .11, 0, -.09, 'hat'), (.56, .05, .05, 0, -.09, 'hat')], n=6)
    o.box('orange', (-.15, .25, .14), (.15, .32, .215)); o.write('head4')
    o = Obj(); skull(o); face(o)                                                         # 5: a wide straw hat and a scarf
    o.loft([(.24, .36, .36, 0, 0, 'hat'), (.27, .34, .34, 0, 0, 'hat'), (.29, .17, .17, 0, 0, 'red'), (.33, .165, .165, 0, 0, 'hat'), (.42, .11, .11, 0, 0, 'hat')], n=8); o.loft([(-.03, .14, .14, 0, 0, 'red'), (.06, .17, .17, 0, .01, 'red')], n=8); o.write('head5')

def weapons():
    o = Obj(); o.box('steel', (-.03, .03, -.05), (.03, .11, .27)); o.box('grip', (-.028, -.12, -.04), (.028, .04, .04)); o.write('w_pistol')
    o = Obj(); o.box('dark', (-.04, .0, -.16), (.04, .12, .26)); o.box('steel', (-.02, .04, .26), (.02, .08, .40)); o.box('orange', (-.028, -.20, .08), (.028, .02, .15)); o.box('grip', (-.028, -.12, -.06), (.028, .02, .01)); o.write('w_smg')
    o = Obj(); o.box('steel', (-.04, .0, -.18), (.04, .13, .34)); o.box('dark', (-.022, .04, .34), (.022, .09, .62)); o.box('grip', (-.035, -.04, -.44), (.035, .10, -.18)); o.box('dark', (-.03, -.17, .08), (.03, .01, .18)); o.box('grip', (-.028, -.13, -.10), (.028, .01, -.03)); o.box('glass', (-.025, .13, -.04), (.025, .19, .10)); o.write('w_rifle')
    o = Obj(); o.box('dark', (-.045, .02, -.10), (.045, .12, .16)); o.box('steel', (-.045, .05, .16), (-.004, .10, .58)); o.box('steel', (.004, .05, .16), (.045, .10, .58)); o.box('grip', (-.04, -.02, .22), (.04, .05, .44)); o.box('grip', (-.035, -.08, -.42), (.035, .08, -.10)); o.write('w_shotgun')
    o = Obj(); o.box('green', (-.04, .0, -.22), (.04, .11, .30)); o.box('dark', (-.018, .04, .30), (.018, .08, .92)); o.box('green', (-.035, -.05, -.48), (.035, .09, -.22)); o.box('dark', (-.035, .13, -.10), (.035, .20, .18)); o.box('glass', (-.03, .135, .18), (.03, .195, .20)); o.box('grip', (-.028, -.13, -.12), (.028, .01, -.05)); o.write('w_sniper')
    o = Obj(); o.loft([(-.45, .09, .09, 0, .08, 'orange'), (-.36, .075, .075, 0, .08, 'steel'), (.42, .075, .075, 0, .08, 'orange'), (.55, .11, .11, 0, .08, 'orange')], n=6, axis='z'); o.box('grip', (-.028, -.13, -.04), (.028, .02, .04)); o.write('w_launcher')
    o = Obj(); o.box('steel', (-.03, .04, -.02), (.03, .13, .10)); o.loft([(.02, .055, .055, 0, .075, 'dark'), (.12, .055, .055, 0, .075, 'dark')], n=6, axis='z'); o.box('steel', (-.022, .06, .12), (.022, .115, .40)); o.box('grip', (-.028, -.13, -.07), (.028, .05, .01)); o.write('w_revolver')
    o = Obj(); o.box('white', (-.04, .0, -.40), (.04, .13, .20)); o.box('dark', (-.02, .04, .20), (.02, .09, .52)); o.box('dark', (-.03, -.18, -.28), (.03, .01, -.18)); o.box('grip', (-.028, -.13, -.06), (.028, .01, .01)); o.box('red', (-.02, .13, -.12), (.02, .20, .06)); o.write('w_burst')
    o = Obj(); o.box('green', (-.05, -.02, -.20), (.05, .14, .32)); o.box('dark', (-.025, .03, .32), (.025, .09, .74)); o.box('dark', (-.09, -.20, .02), (.09, -.01, .20)); o.box('green', (-.035, -.04, -.46), (.035, .10, -.20)); o.box('steel', (-.09, -.10, .60), (-.06, .05, .63)); o.box('steel', (.06, -.10, .60), (.09, .05, .63)); o.box('grip', (-.028, -.14, -.12), (.028, .0, -.05)); o.write('w_lmg')
    o = Obj(); o.box('wood', (-.03, .02, -.34), (.03, .09, .42)); o.box('steel', (-.34, .05, .30), (.34, .085, .37), .8); o.box('white', (-.32, .06, .10), (.32, .07, .115)); o.box('red', (-.012, .09, -.06), (.012, .115, .50)); o.box('grip', (-.028, -.12, -.10), (.028, .03, -.03)); o.write('w_crossbow')
    o = Obj(); o.loft([(-.09, .05, .05, 0, 0, 'green'), (-.02, .095, .095, 0, 0, 'green'), (.06, .085, .085, 0, 0, 'green'), (.10, .04, .04, 0, 0, 'steel'), (.14, .04, .04, 0, 0, 'steel')], n=6); o.box('gold', (.03, .06, -.02), (.07, .15, .02)); o.write('i_grenade')
    o = Obj(); o.box('wood', (-.025, -.10, -.025), (.025, .62, .025)); o.box('steel', (-.03, .54, -.30), (.03, .64, .34), .7); o.box('red', (-.045, .52, -.06), (.045, .66, .06)); o.write('w_pick')
    o = Obj(); o.box('white', (-.13, -.02, -.09), (.13, .20, .09)); o.box('red', (-.03, .03, .09), (.03, .15, .10)); o.box('red', (-.07, .07, .09), (.07, .11, .102)); o.write('i_medkit')
    o = Obj(); o.loft([(-.02, .09, .09, 0, 0, 'blue'), (.13, .10, .10, 0, 0, 'blue'), (.19, .045, .045, 0, 0, 'white'), (.25, .05, .05, 0, 0, 'white')], n=6); o.write('i_shield')
    o = Obj(); o.box('green', (-.16, 0, -.11), (.16, .17, .11)); o.box('gold', (-.165, .06, -.115), (.165, .10, .115)); o.write('i_ammo')
    o = Obj(); o.box('wood', (-.2, 0, -.12), (.2, .08, .12)); o.box('wood', (-.17, .08, -.10), (.17, .16, .10)); o.box('dark', (-.03, 0, -.125), (.03, .165, .125)); o.write('i_mats')

def props():
    o = Obj(); o.box('wood', (-.45, 0, -.28), (.45, .38, .28)); o.loft([(-.47, .30, .22, .38, 0, 'gold'), (-.40, .30, .22, .38, 0, 'wood'), (.40, .30, .22, .38, 0, 'gold'), (.47, .30, .22, .38, 0, 'gold')], n=8, axis='y')
    o = Obj(); o.box('wood', (-.45, 0, -.28), (.45, .36, .28)); o.box('orange', (-.48, .36, -.31), (.48, .60, .31), .82); o.box('gold', (-.10, .24, .27), (.10, .46, .35)); o.box('gold', (-.49, .33, -.32), (.49, .39, .32)); o.write('chest')
    o = Obj(); o.box('blue', (-.75, 0, -.75), (.75, 1.1, .75)); o.box('gold', (-.80, .42, -.80), (.80, .62, .80)); o.box('white', (-.80, 1.1, -.80), (.80, 1.24, .80), .9); o.box('dark', (-.80, 0, -.80), (.80, .10, .80)); o.write('crate')      # a supply drop
    o = Obj(); o.loft([(2.6, 1.9, 1.9, 0, 0, 'white'), (3.3, 1.6, 1.6, 0, 0, 'orange'), (3.8, .9, .9, 0, 0, 'white'), (4.0, .1, .1, 0, 0, 'orange')], n=8); o.write('chute')
    o = Obj(); o.loft([(0, .85, .85, 0, 0, 'dark'), (.10, .85, .85, 0, 0, 'steel'), (.12, .70, .70, 0, 0, 'blue'), (.20, .60, .60, 0, 0, 'blue')], n=8); o.box('gold', (-.10, .20, -.38), (.10, .24, .12)); o.box('gold', (-.30, .20, .06), (.30, .24, .20)); o.box('gold', (-.16, .20, .20), (.16, .24, .36)); o.write('i_pad')
    o = Obj()                                                                              # the glider: a kite of two bright wings on a bar
    for sx in (-1, 1):
        a, b, c, d = o.vert((0, .35, .55)), o.vert((sx * 1.5, .15, -.25)), o.vert((sx * .75, .22, -.45)), o.vert((0, .30, -.35))
        o.face('top', [a, b, c], (0, -9, 0)); o.face('white', [a, c, d], (0, -9, 0)); o.face('top', [a, b, c], (0, 9, 0)); o.face('white', [a, c, d], (0, 9, 0))
    o.box('steel', (-.02, -.28, -.02), (.02, .34, .02)); o.box('dark', (-.3, -.3, -.02), (.3, -.26, .02)); o.write('glider')
    o = Obj()                                                                              # the plane: a fat red cargo plane, high wing, two propellers
    o.loft([(-7, .4, .5, 0, 1.2, 'red'), (-3, 1.6, 1.6, 0, .3, 'red'), (3.5, 1.7, 1.7, 0, 0, 'white'), (4.2, 1.6, 1.5, 0, 0, 'glass'), (5.2, 1.3, 1.0, 0, -.2, 'red'), (6.2, .5, .4, 0, -.4, 'red')], n=8, axis='z')
    o.box('white', (-9, 1.5, -1.2), (9, 1.85, 1.3)); o.box('red', (-3, 1.4, -7.3), (3, 1.6, -6)); o.box('red', (-.15, 1.4, -7.5), (.15, 4.2, -5.6), .7)
    for sx in (-1, 1): o.loft([(-1, .4, .4, sx * 4.5, 1.2, 'gold'), (2, .6, .6, sx * 4.5, 1.2, 'dark'), (2.4, .2, .2, sx * 4.5, 1.2, 'dark')], n=6, axis='z')
    o.write('plane')
if __name__ == '__main__':
    body(); body_f(); heads(); heads_f(); weapons(); props()
    with open(os.path.join(HERE, '..', 'src', 'models.h'), 'w') as f:
        f.write('/* GENERATED by assets/gen_parts.py */\n' + ''.join('#include "%s.h"\n' % n for n in NAMES))
    print(len(NAMES), 'models')
