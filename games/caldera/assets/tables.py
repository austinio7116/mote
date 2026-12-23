"""Caldera's tables: five realms of three chambers (0 = bottom, 2 = the guardian's). One chamber is 128 x 144, in its own coordinates.
gen_art.py paints the rock from these shapes AND writes the collision walls (src/tables.h) from them, so what you see is what the pearl hits.
L / R: the wall's edge from the ceiling down to the slope (R is L mirrored when left out). P: extra rocks.
O: things. bump, rune*, foe*, bell*, block*, lamp*, gear, jet   (* burns orange until the pearl has cooled it)
   cup* catches the pearl, cools and throws it up; gate: a whirlpool, a = which thing in the list it leads to (+1 the next, -1 the one before).
M: small flippers higher up, (side, distance of the hinge from that side, y); their ledge is added to the rock.
alt: a second pair of lower chambers; each climb takes one of the two at every step.
   (kind, x, y, a, b)   a bump or a foe: swings a px across and b px down; gear: a = turning speed.   vent: where the way up opens.
Leave 9 px or more between a solid thing and a wall or its neighbour: a pearl is 7 across, and wedges in anything narrower. CALDERA_DROP=1 finds such places."""
import math
BASE_L = [(8, 98), (34, 121), (39, 126), (38, 133), (50, 140)]
REALMS = [
 dict(name='THE ROOTS', ch=[
  dict(L=[(50, 7), (32, 9), (14, 17), (8, 30), (10, 44), (5, 56), (6, 78), (9, 90)], P=[], vent=(64, 20), O=[('bump', 64, 48), ('rune', 27, 30), ('rune', 101, 30), ('rune', 22, 69), ('rune', 106, 69), ('rune', 43, 60), ('rune', 85, 60)]),
  dict(L=[(50, 8), (36, 8), (18, 13), (7, 26), (6, 44), (13, 58), (7, 72), (6, 88)], P=[], vent=(22, 28), O=[('bump', 40, 50), ('bump', 88, 50), ('rune', 64, 60), ('foe', 64, 28, 26, 0), ('foe', 64, 88, 24, 0), ('rune', 25, 72), ('rune', 103, 72)]),
  dict(L=[(40, 6), (18, 10), (6, 24), (5, 50), (9, 66), (5, 82)], P=[], vent=(64, 38), O=[('bump', 26, 76), ('bump', 102, 76)])]),
 dict(name='THE FORGE', ch=[
  dict(L=[(50, 7), (20, 7), (8, 19), (8, 52), (14, 58), (6, 66), (6, 88)], P=[], vent=(64, 76), O=[('gear', 38, 46, 5), ('gear', 90, 46, -5), ('bell', 64, 26), ('rune', 21, 78), ('rune', 107, 78), ('foe', 64, 62, 22, 0), ('rune', 22, 25), ('rune', 106, 25)]),
  dict(L=[(50, 7), (30, 7), (6, 14), (6, 60), (15, 68), (6, 76), (6, 90)], P=[[(18, 52), (30, 58), (30, 62), (18, 57)], [(110, 52), (98, 58), (98, 62), (110, 57)]], vent=(64, 20), O=[('cup', 26, 32), ('cup', 102, 32), ('gear', 64, 52, 6), ('foe', 64, 86, 28, 0), ('lamp', 38, 72), ('lamp', 90, 72), ('rune', 64, 34)]),
  dict(L=[(40, 6), (8, 6), (6, 30), (6, 86)], P=[], vent=(64, 38), O=[('gear', 29, 74, 5), ('gear', 99, 74, -5)])]),
 dict(name='THE GLASS CITY', ch=[
  dict(L=[(50, 7), (26, 12), (8, 26), (6, 48), (12, 72), (6, 90)], P=[], vent=(106, 30), O=[('block', 36, 42), ('block', 47, 36), ('block', 58, 33), ('block', 70, 33), ('block', 81, 36), ('block', 92, 42), ('bump', 64, 62), ('lamp', 18, 58), ('lamp', 110, 58), ('lamp', 36, 66), ('lamp', 92, 66), ('foe', 64, 86, 30, 0)]),
  dict(L=[(50, 7), (34, 8), (16, 10), (8, 24), (6, 60), (12, 70), (6, 88)], P=[[(46, 22), (49, 18), (52, 22), (51, 38), (49, 41), (47, 38)], [(82, 22), (79, 18), (76, 22), (77, 38), (79, 41), (81, 38)]], vent=(20, 64), O=[('lamp', 32, 28), ('lamp', 64, 28), ('lamp', 96, 28), ('bump', 64, 58), ('block', 36, 68), ('block', 92, 68), ('foe', 64, 88, 30, 0), ('block', 52, 74), ('block', 76, 74), ('rune', 20, 42), ('rune', 108, 42)]),
  dict(L=[(44, 6), (24, 9), (8, 22), (6, 60), (10, 74), (6, 88)], P=[], vent=(64, 40), O=[('bump', 21, 80), ('bump', 107, 80)])]),
 dict(name='THE ASH GARDEN', ch=[
  dict(L=[(50, 7), (38, 9), (20, 11), (9, 22), (14, 36), (6, 50), (8, 72), (5, 86)], P=[], vent=(20, 56), O=[('bump', 42, 54), ('bump', 86, 54), ('rune', 32, 26), ('rune', 96, 26), ('rune', 64, 72), ('foe', 64, 40, 16, 5), ('foe', 64, 90, 28, 4), ('rune', 20, 78), ('rune', 108, 78)]),
  dict(L=[(50, 7), (32, 10), (12, 18), (6, 34), (12, 50), (6, 62), (7, 88)], P=[], vent=(106, 32), O=[('jet', 20, 80), ('jet', 108, 80), ('foe', 38, 42, 14, 8), ('foe', 90, 42, 14, -8), ('foe', 64, 74, 26, 5), ('rune', 64, 30), ('rune', 42, 24), ('rune', 86, 24), ('rune', 64, 56)]),
  dict(L=[(44, 6), (26, 8), (10, 18), (6, 40), (11, 62), (5, 84)], P=[], vent=(64, 40), O=[('bump', 64, 84)])]),
 dict(name='THE CROWN', ch=[
  dict(L=[(50, 7), (28, 7), (8, 18), (12, 36), (6, 50), (8, 90)], P=[], vent=(20, 66), O=[('bell', 64, 46), ('block', 64, 27), ('block', 81, 36), ('block', 81, 56), ('block', 64, 65), ('block', 47, 56), ('block', 47, 36), ('rune', 27, 30), ('rune', 101, 30), ('foe', 64, 86, 30, 4), ('lamp', 36, 74), ('lamp', 92, 74)]),
  dict(L=[(50, 7), (32, 7), (12, 12), (6, 28), (9, 48), (5, 66), (8, 88)], P=[], vent=(64, 20), O=[('gear', 34, 58, 6), ('gear', 94, 58, -6), ('lamp', 21, 28), ('lamp', 107, 28), ('foe', 64, 34, 30, 0), ('foe', 64, 84, 28, 6), ('rune', 64, 58), ('block', 48, 46), ('block', 80, 46), ('rune', 23, 83), ('rune', 105, 83)]),
  dict(L=[(44, 6), (20, 8), (7, 22), (6, 84)], P=[], vent=(64, 42), O=[('bump', 20, 82), ('bump', 108, 82)])])]
ALT = [
 [dict(L=[(50, 6), (20, 7), (8, 16), (6, 40), (6, 90)], M=[('L', 30, 76), ('R', 30, 76)], vent=(64, 20), O=[('bump', 64, 52), ('rune', 24, 32), ('rune', 104, 32), ('rune', 45, 24), ('rune', 83, 24)]),
  dict(L=[(50, 7), (30, 8), (12, 14), (6, 30), (9, 50), (6, 70), (6, 90)], vent=(64, 20), O=[('gate', 19, 84, 1), ('gate', 107, 30, -1), ('bump', 64, 42, 20, 0), ('rune', 26, 32), ('rune', 46, 66), ('rune', 82, 66), ('rune', 105, 62), ('foe', 64, 90, 24, 0)])],
 [dict(L=[(50, 7), (18, 7), (7, 18), (6, 90)], M=[('L', 30, 64)], vent=(64, 58), O=[('gear', 94, 68, -5), ('cup', 104, 34), ('cup', 74, 24), ('bell', 48, 26), ('rune', 22, 27), ('foe', 64, 90, 26, 0)]),
  dict(L=[(50, 7), (24, 7), (8, 16), (6, 90)], M=[('L', 30, 62), ('R', 30, 62)], vent=(64, 66), O=[('gear', 64, 36, 6), ('rune', 24, 27), ('rune', 104, 27), ('bell', 34, 90), ('bell', 94, 90), ('lamp', 44, 44), ('lamp', 84, 44), ('lamp', 64, 84)])],
 [dict(L=[(50, 7), (28, 9), (10, 18), (6, 40), (10, 66), (6, 90)], vent=(64, 20), O=[('block', 41, 50), ('block', 52, 50), ('block', 64, 50), ('block', 76, 50), ('block', 87, 50), ('block', 47, 39), ('block', 58, 39), ('block', 70, 39), ('block', 81, 39), ('lamp', 20, 32), ('lamp', 108, 32), ('lamp', 22, 74), ('lamp', 106, 74), ('bump', 64, 74, 24, 0)]),
  dict(L=[(50, 7), (26, 8), (9, 18), (6, 40), (6, 90)], M=[('L', 30, 72), ('R', 30, 72)], vent=(64, 68), O=[('gate', 18, 94, 1), ('gate', 64, 19, -1), ('block', 37, 30), ('block', 48, 34), ('block', 80, 34), ('block', 91, 30), ('lamp', 19, 34), ('lamp', 109, 34), ('rune', 64, 48), ('foe', 64, 92, 24, 0)])],
 [dict(L=[(50, 7), (34, 9), (16, 12), (7, 24), (10, 40), (6, 60), (7, 88)], vent=(64, 20), O=[('cup', 26, 34), ('cup', 102, 34), ('bump', 64, 48, 18, 6), ('rune', 40, 70), ('rune', 88, 70), ('jet', 20, 82), ('jet', 108, 82), ('foe', 64, 88, 26, 5)]),
  dict(L=[(50, 7), (30, 7), (12, 14), (6, 30), (6, 90)], M=[('L', 30, 54), ('R', 30, 80)], vent=(103, 24), O=[('rune', 40, 24), ('rune', 64, 32), ('rune', 84, 22), ('rune', 101, 50), ('lamp', 20, 78), ('foe', 62, 64, 18, 4), ('foe', 64, 94, 22, 4)])],
 [dict(L=[(50, 7), (26, 7), (8, 18), (6, 90)], M=[('L', 30, 68), ('R', 30, 68)], vent=(64, 22), O=[('gate', 18, 92, 1), ('gate', 110, 92, -1), ('bell', 64, 46), ('cup', 24, 34), ('cup', 104, 34), ('block', 45, 26), ('block', 83, 26), ('block', 64, 72), ('foe', 64, 90, 26, 4)]),
  dict(L=[(50, 7), (26, 7), (9, 16), (6, 40), (9, 62), (6, 90)], vent=(64, 40), O=[('gear', 64, 64, 7), ('bell', 34, 28), ('bell', 94, 28), ('lamp', 64, 24), ('rune', 27, 60), ('rune', 101, 60), ('cup', 64, 88), ('jet', 20, 84), ('jet', 108, 84), ('foe', 64, 42, 26, 4)])]]
REALMS[3]['ch'][2].update(M=[('L', 24, 88), ('R', 24, 88)], O=[])
def arch(y=52, x=6, top=7): return [(50, top)] + [(round(64 - (64 - x) * math.cos(a), 1), round(y - (y - top) * math.sin(a), 1)) for a in (1.22, 1.08, .94, .8, .66, .52, .38, .24, .1, 0)] + [(x, 90)]      # a smooth roof the pearl can run round
def guide(x0, y0, y1, w=3): return [(x0, y0 + 2), (x0 + w / 2, y0), (x0 + w, y0 + 2), (x0 + w, y1 - 2), (x0 + w / 2, y1), (x0, y1 - 2)]
def lanes(X, y0, y1): return [guide(x - 1.2, y0, y1, 2.4) for x in X]
def rail(side, a1=.92):      # a rail that keeps its distance from the roof
    f = lambda a, r: (round(64 + side * (58 - r) * math.cos(a), 1), round(52 - (45 - r) * math.sin(a), 1)); A = [a1 * i / 7 for i in range(8)]; return [f(A[0], 14.5)] + [f(a, 13) for a in A] + [f(a1 + .03, 14.5)] + [f(a, 16) for a in A[::-1]]
LOOP = dict(L=arch(), P=[rail(-1), rail(1)])
def loop(*o): return [('loop', 12, 58), ('loop', 116, 58)] + list(o)
# the second set: rooms with a trial of their own. trial: what the room asks for (see TRIAL in game.c)
NEW = [
 [dict(trial='loops', **LOOP, vent=(64, 24), O=loop(('bump', 46, 50), ('bump', 82, 50), ('bump', 64, 74))),
  dict(trial='order', L=[(50, 7), (30, 8), (12, 16), (6, 32), (9, 54), (6, 90)], vent=(64, 22), O=[('spark', 24, 40), ('spark', 104, 40), ('spark', 44, 24), ('spark', 84, 24), ('spark', 64, 46), ('spark', 27, 76), ('spark', 101, 76), ('bump', 44, 62), ('bump', 84, 62)]),
  dict(trial='chase', L=[(50, 7), (24, 8), (8, 18), (6, 40), (10, 66), (6, 90)], vent=(64, 20), O=[('imp', 64, 44), ('perch', 64, 44), ('perch', 24, 34), ('perch', 104, 34), ('perch', 34, 72), ('perch', 94, 72), ('bump', 44, 48), ('bump', 84, 48)]),
  dict(trial='spring', L=[(50, 7), (32, 8), (14, 15), (6, 32), (6, 90)], M=[('L', 30, 78)], vent=(100, 30), O=[('spring', 24, 36), ('fire', 52, 26), ('fire', 76, 38), ('fire', 106, 62), ('fire', 70, 66), ('bump', 46, 50)])],
 [dict(trial='weight', L=[(50, 7), (18, 7), (8, 16), (6, 90)], vent=(64, 24), O=[('weight', 32, 80, 0, 44), ('weight', 96, 80, 0, 44), ('gear', 64, 56, 6), ('rune', 20, 30), ('rune', 108, 30)]),
  dict(trial='bank', L=[(50, 7), (26, 7), (8, 18), (6, 90)], vent=(64, 62), O=[('tile', 40, 26, 0), ('tile', 52, 23, 0), ('tile', 64, 22, 0), ('tile', 76, 23, 0), ('tile', 88, 26, 0), ('gear', 32, 60, 5), ('gear', 96, 60, -5)]),
  dict(trial='lock', L=[(50, 7), (22, 7), (8, 18), (6, 60), (12, 68), (6, 76), (6, 90)], vent=(64, 20), O=[('lock', 24, 38), ('lock', 104, 38), ('seal', 64, 50), ('bump', 34, 76), ('bump', 94, 76)]),
  dict(trial='loops', **LOOP, vent=(64, 72), O=loop(('gear', 64, 46, 7), ('lamp', 40, 72), ('lamp', 88, 72)))],
 [dict(trial='lanes', L=[(50, 7), (26, 8), (10, 17), (6, 34), (6, 90)], P=lanes((37, 55, 73, 91), 20, 32), vent=(64, 80), O=[('lane', 28, 27), ('lane', 46, 27), ('lane', 64, 27), ('lane', 82, 27), ('lane', 100, 27), ('bump', 40, 56), ('bump', 88, 56), ('bump', 64, 50)]),
  dict(trial='bank', L=[(50, 7), (30, 9), (12, 18), (6, 40), (6, 90)], M=[('R', 30, 76)], vent=(64, 20), O=[('tile', 12, 42, 0), ('tile', 12, 54, 0), ('tile', 12, 66, 0), ('tile', 116, 34, 1), ('tile', 116, 46, 1), ('tile', 116, 58, 1), ('bump', 64, 46), ('block', 48, 28), ('block', 80, 28)]),
  dict(trial='chase', L=[(50, 7), (26, 8), (8, 20), (6, 90)], vent=(64, 42), O=[('gate', 20, 88, 1), ('gate', 108, 28, -1), ('imp', 64, 26), ('perch', 64, 26), ('perch', 30, 30), ('perch', 34, 62), ('perch', 94, 62), ('perch', 100, 86), ('bump', 64, 66)]),
  dict(trial='order', L=[(50, 7), (28, 8), (10, 18), (6, 40), (6, 90)], M=[('L', 28, 70), ('R', 28, 70)], vent=(64, 62), O=[('spark', 22, 34), ('spark', 43, 22), ('spark', 64, 34), ('spark', 85, 22), ('spark', 106, 34), ('spark', 22, 92), ('spark', 106, 92)])],
 [dict(trial='spring', L=[(50, 7), (34, 9), (14, 14), (6, 30), (9, 60), (6, 90)], vent=(64, 24), O=[('spring', 64, 58), ('fire', 28, 30), ('fire', 100, 30), ('fire', 24, 66), ('fire', 104, 66), ('foe', 64, 86, 26, 5)]),
  dict(trial='lanes', L=[(50, 7), (26, 8), (10, 17), (6, 34), (6, 90)], P=lanes((37, 55, 73, 91), 20, 32), vent=(20, 56), O=[('lane', 28, 27), ('lane', 46, 27), ('lane', 64, 27), ('lane', 82, 27), ('lane', 100, 27), ('jet', 20, 84), ('jet', 108, 84), ('bump', 50, 58), ('bump', 82, 58)]),
  dict(trial='weight', L=[(50, 7), (30, 8), (12, 16), (6, 34), (6, 90)], vent=(64, 20), O=[('weight', 64, 84, 0, 46), ('foe', 36, 40, 12, 8), ('foe', 92, 40, 12, -8), ('bump', 28, 72), ('bump', 100, 72)]),
  dict(trial='loops', **LOOP, vent=(64, 22), O=loop(('foe', 64, 48, 22, 6), ('bump', 44, 70), ('bump', 84, 70)))],
 [dict(trial='lock', L=[(50, 7), (24, 7), (8, 18), (6, 90)], M=[('L', 30, 72), ('R', 30, 72)], vent=(64, 20), O=[('lock', 22, 34), ('lock', 106, 34), ('lock', 64, 76), ('seal', 64, 48), ('gate', 18, 94, 1), ('gate', 110, 94, -1)]),
  dict(trial='spring', L=[(50, 7), (26, 7), (8, 18), (6, 90)], vent=(64, 20), O=[('spring', 22, 74), ('spring', 106, 74), ('fire', 28, 30), ('fire', 46, 44), ('fire', 82, 44), ('fire', 100, 30), ('fire', 64, 78), ('gear', 64, 42, 6)]),
  dict(trial='bank', L=[(50, 7), (26, 7), (8, 18), (6, 90)], vent=(64, 44), O=[('tile', 28, 34, 0), ('tile', 40, 28, 0), ('tile', 52, 24, 0), ('tile', 76, 24, 1), ('tile', 88, 28, 1), ('tile', 100, 34, 1), ('bell', 34, 66), ('bell', 94, 66), ('foe', 64, 88, 26, 4)]),
  dict(trial='chase', L=[(50, 7), (24, 7), (8, 18), (6, 90)], M=[('L', 28, 66), ('R', 28, 66)], vent=(64, 20), O=[('imp', 64, 40), ('perch', 64, 40), ('perch', 26, 30), ('perch', 102, 30), ('perch', 22, 90), ('perch', 106, 90), ('perch', 64, 74), ('block', 45, 30), ('block', 83, 30)])]]
NAMES = [('THE FIRST BULBS', 'TWO MUSHROOMS', 'THE LEDGE', 'THE WHIRLPOOLS', 'THE GREAT LOOP', 'FOLLOW THE LIGHT', 'THE ROOT IMP', 'THE SPRING'), ('TWIN GEARS', 'CUPS AND GEAR', 'THE LEFT HAND', 'THE BELL PAIR', 'COUNTERWEIGHTS', 'THE FIVE PLATES', 'THE STRONGBOX', 'THE RING ROAD'), ('THE GLASS ARC', 'SHOP WINDOWS', 'THE WALL', 'NIGHT TRAIN', 'FIVE STREETS', 'TWO FACADES', 'THE CAT BURGLAR', 'STREET LAMPS'), ('THREE FLOWERS', 'THE UPDRAUGHT', 'OFFERING CUPS', 'THE CROOKED PATH', 'THE GARDEN WELL', 'PAPER DOORS', 'THE STONE LANTERN', 'ROUND THE TREE'), ('THE RING OF GLASS', 'THE MILLWORK', 'THREE BELLS', 'THE LAST GEAR', 'THE VAULT', 'LAST WATER', 'THE GATEHOUSE', 'THE CINDER THIEF')]
for q, a, n, nm in zip(REALMS, ALT, NEW, NAMES): boss = q['ch'][2]; q['rooms'] = q['ch'][:2] + a + n + [boss]; [r.setdefault('trial', 'cool') for r in q['rooms']]; boss['trial'] = 'boss'; [r.update(name=x) for r, x in zip(q['rooms'], nm)]; boss['name'] = q['name']
def mirror(p): return [(128 - x, y) for x, y in p]
def polys(c, top):
    L = c['L'] + BASE_L; R = mirror(c['L']) if 'R' not in c else c['R']; R = R + mirror(BASE_L); out = []
    if top: out.append([(0, 0)] + [(64, 0), (64, c['L'][0][1])] + L + [(50, 144), (0, 144)]); out.append([(128, 0), (64, 0), (64, c['L'][0][1])] + R + [(78, 144), (128, 144)])
    else: out.append([(0, 0), (50, 0)] + L + [(50, 144), (0, 144)]); out.append([(128, 0), (78, 0)] + R + [(78, 144), (128, 144)])
    for side, h, y in c.get('M', []): p = [(0, y - 4 - (h - 3) * .8), (h - 3, y - 4), (h + 2, y + 1), (h, y + 4), (0, y + 10)]; out.append(p if side == 'L' else mirror(p))
    return out + c.get('P', [])
