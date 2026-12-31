"""Naro: knees, elbows, shins. Rhythm: two short, one long; the front knee stays light and up between the blows. Close to the other he takes the neck and climbs."""
from blows import *
STYLE = 3; SHOW = 'naro'
ALT = (160, 180, 25, 268, .72, 1.12)      # second dress: hue from, to, least fullness; new hue, fullness, brightness
NAME, TITLE, HEIGHT, ELEMENT, WALK, HEALTH, ID = 'NARO', 'The pearl diver', 1.76, (.10, .66, .92), (27, 23), 196, 'NA'
TUNE = (1000, 910, 1, 0, 0)      # heavy and light blows (thousandths), after a guard, wind-up, after a hit: desk/tune6.py
BASE = base(py=-8, yaw=-30, lean=-5, clean=13, cyaw=8, hlean=8, L=(8, 13, 33, 40, 40), R=(-12, 8, 24, 44, 40), l=(8, 0, 24, 0, 14, 6), r=(-14, 0, -17, -44, 0, 12))
F = Fighter('NA', 'naro', BASE, free=dict(R=(-10, 10, 22, 44, 40), L=(8, 14, 30, 44, 40), kick=dict(L=(4, 12, 34, 40), R=(-30, -34, -8, 20))))
F.force = 0.95
UPK = lambda y, z=24: (8, y, z, 0, 44, 10)
F.pose('IDLE', (0, '.lr', None), (9, 'r', dict(l=UPK(20), px=-4, py=-7, tilt=2)), (15, '.r', dict(l=UPK(26), py=-6)), (22, '!lr', dict(l=(8, 0, 24, 0, 14, 6), px=0, py=-11, tilt=0, L=(8, 10, 34), R=(-12, 11, 25))), (38, '.lr', dict(py=-7, lean=-8, pz=-3, L=(9, 15, 32), R=(-13, 6, 24))), (47, 'r', dict(l=UPK(12), px=-3, pz=0, lean=-5)), (54, '!lr', dict(l=(8, 0, 24, 0, 14, 6), px=0, py=-10)), (66, '.lr', None), loop=1)
F.pose('WALK', (0, '.lr', None), (8, 'r', dict(l=UPK(26, 28), px=-4, py=-6, lean=-9)), (17, '!lr', dict(l=(8, 0, 26, 0, 14, 6), px=1, py=-11, lean=-3)), (25, 'l', dict(r=(-14, 9, -12, -40, 30), py=-7)), (33, '!lr', dict(r=(-14, 0, -17, -44, 0), py=-10)), (40, '.lr', None), loop=1)
F.pose('WIN', (0, '.lr', None), (16, '.lr', dict(yaw=0, cyaw=0, py=-30, lean=10, clean=18, hlean=6, L=(12, -40, 16, 30), R=(-12, -40, 16, 30), l=(12, 0, 8, 8, 0, 12), r=(-14, 0, -6, -12, 0, 12))), (32, '!r', dict(py=0, lean=-8, clean=-6, hlean=-14, l=(8, 60, 26, 0, 60, 6), R=(-20, 46, 14, 20, 40), L=(26, -30, -4, 40))), (62, '.r', dict(l=(8, 64, 26, 0, 60, 6), R=(-20, 48, 12, 20, 40))), (78, '!lr', dict(l=(11, 0, 10, 8, 0, 4), lean=-2, clean=-4, py=-4)), (130, '.lr', dict(hlean=-10)))
F.pose('INTRO', (0, '.lr', dict(yaw=0, cyaw=0, py=-50, lean=16, clean=20, hlean=20, L=(6, -44, 24, 20), R=(-6, -44, 24, 20), l=(9, 0, 20, 0, 0, 20), r=(-10, 0, -20, 0, 50, 10))), (18, '.lr', dict(hlean=30)), (34, '.lr', dict(py=-6, lean=0, clean=0, hlean=-4, L=(14, -10, 24, 50), R=(-14, -10, 24, 50), l=(8, 0, 14, 0, 0))), (44, 'r', dict(l=UPK(40, 26), py=-3)), (52, '!lr', dict(l=(8, 0, 24, 0, 14, 6), py=-11)), (68, '.lr', None))
CLIPS_FOR = dict(idle='NA_IDLE', walkf='NA_WALK', walkb='NA_WALK', win='NA_WIN', intro='NA_INTRO')
m = F.m
NECK = dict(L=(-2, 12, 40, 70, 20), R=(4, 10, 38, 70, 20))      # both hands behind the other's neck
PULL = dict(L=(-2, -14, 26, 70, 20), R=(4, -16, 24, 70, 20))      # the neck is pulled down onto the knee
# ---- standing
m('A', 'Quick Tide', 'jab', (9, 2, 11), 'H', 7, 1090, 'BACK', (7, 1))
m('A A', 'Elbow Over', 'elbowR', (11, 3, 14), 'H', 11, 1040, 'LEFT', (7, -2), 0, 15, (2, 11, 200), h=dict(R=(20, 8, 22, 90, 60), cyaw=30, L=(-8, 8, 16, 50, 40)))
m('A A B', 'Knee After', 'kneeR', (15, 3, 20), 'M', 17, 1040, 'STAGGER', (7, -7), 1, 20, (2, 15, 280), h=PULL, w=NECK)
m('A A R', "Breaker's Elbow", 'elbowup', (18, 3, 28), 'M', 19, 1040, 'LAUNCH', (0, -12), 2, 8, (3, 17, 260), 0, 360, 58)
m('A B', 'Shin Cut', 'lowR', (13, 3, 18), 'L', 12, 1200, 'LEG', (4, -9), 1, 8)
m('B', 'Round Shin', 'midR', (14, 3, 19), 'M', 15, 1260, 'LEFT', (6, -6), 1, 25)
m('B B', 'Other Shin', 'highR', (17, 3, 22), 'H', 18, 1260, 'RIGHT', (7, -8), 1, 40, (2, 17, 200))
m('B R', 'Shin and Elbow', 'elbowL', (17, 3, 22), 'H', 18, 1060, 'KNOCK', (0, -9), 1, 70, (3, 17, 360), h=dict(L=(-16, 8, 24, 90, 60)))
m('R', 'Harbour Wall', 'highR', (23, 4, 27), 'H', 27, 1300, 'SPIN', (0, -7), 2, 60, (8, 22, 280), F_CHARGE, w=dict(yaw=-30, py=-18, lean=2, r=(-18, 30, -24, -30, 60, 40)), f=dict(yaw=96, r=(34, 120, 40, 100)))
# ---- toward: in, and up
m('F A', 'Splitting Elbow', 'elbowL', (13, 3, 16), 'M', 13, 1040, 'BACK', (8, -3), 1, 10, (2, 13, 300), w=dict(L=(-8, 26, 4, 70, 20)), h=dict(L=(-10, -4, 28, 80, 40), lean=14, clean=14))
m('F A B', 'Knee Through', 'kneeL', (16, 3, 20), 'M', 16, 1040, 'BODY', (7, -8), 1, 20, (2, 16, 340), w=NECK, h=PULL)
m('F B', 'Long Knee', 'kneeR', (15, 3, 18), 'M', 15, 1060, 'BODY', (7, -5), 1, 15, (2, 15, 460), w=NECK, h=dict(PULL, lean=-18))
m('F B B', 'Second Knee', 'kneeL', (14, 3, 21), 'M', 16, 1040, 'CRUMPLE', (0, -9), 1, 10, (2, 14, 160), w=NECK, h=PULL)
m('F R', 'Spring Tide', 'kneeR', (20, 4, 30), 'M', 23, 1080, 'LAUNCH', (0, -12), 2, 8, (5, 20, 640), 0, 360, 66, w=dict(py=-36, clean=26, L=(6, -20, 24, 40), R=(-10, -24, 16, 40)), h=dict(py=8, lean=-26, r=(-4, 84, 30, 0, 60, 4), L=(16, 34, 16, 40), R=(-16, -30, -6, 20)))
# ---- away: he lets it pass
m('K A', 'Lean and Elbow', 'elbowR', (17, 3, 18), 'H', 16, 1080, 'STAGGER', (8, -5), 1, 20, (8, 17, 380), F_EVADE, w=dict(lean=-24, clean=-10, pz=-16, py=-12))
m('K B', 'Push Off', 'pushL', (15, 3, 20), 'M', 13, 1340, 'KNOCK', (0, -8), 1, 110, w=dict(lean=-14, l=(4, 66, 16, 0, 20, 14)))
F.hold('K R', 'Catch and Turn', [(0, 'lr', {}), (11, '.lr', dict(lean=-20, clean=-6, pz=-12, py=-14, L=(18, 12, 30, 50), R=(-20, 10, 26, 50))), (22, '!lr', dict(NECK, lean=6, clean=12, pz=20, py=-14, yaw=-16, l=(8, 0, 34))), (27, 'l', dict(r=(-11, 24, -16, 0, 60, 14), yaw=-26, L=(-2, 0, 32, 70), R=(4, -4, 30, 70))), (32, '!l', dict(r=(-6, 66, 20, 0, 60, 6), yaw=20, lean=-12, clean=22, py=0, L=(-2, -14, 26, 70), R=(4, -16, 24, 70))), (38, 'l', dict(r=(-16, 6, -14, 40, 20, 10), yaw=60, lean=4, py=-16, L=(10, -2, 30, 60), R=(20, -6, 26, 60))), (44, '!lr', dict(yaw=80, cyaw=34, py=-20, lean=16, r=(-18, 0, -12, 50, 10), L=(44, -6, 26, 50), R=(46, -10, 14, 50))), (58, '.lr', dict(cyaw=40)), (78, '.lr', None)], 22, 2, dmg=25, reach=1040, fwd=(10, 22, 420), flags=F_EVADE, push=110)
# ---- low
m('D A', 'Low Elbow', 'lowswipe', (12, 2, 15), 'M', 9, 1020, 'BODY', (5, -2), h=dict(R=(14, -16, 30, 80, 40)))
m('D B', 'Cut the Root', 'lowR', (15, 3, 19), 'L', 14, 1220, 'LEG', (4, -9), 1, 8, w=dict(py=-18), h=dict(py=-14))
m('D B B', 'Cut Again', 'lowL', (17, 3, 22), 'L', 15, 1240, 'SLAM', (0, -13), 1, 8, (2, 16, 160))
m('D R', 'From the Deep', 'elbowup', (16, 3, 31), 'M', 20, 1060, 'LAUNCH', (0, -13), 2, 8, (3, 16, 300), 0, 360, 70, w=dict(py=-46, clean=28, R=(-10, -50, 6, 40, 0)), h=dict(py=8, R=(8, 40, 14, 40, -30)))
# ---- out of a jump
m('U A', 'Falling Elbow', 'hophammer', (26, 4, 22), 'M', 19, 1060, 'SLAM', (0, -4), 1, 10, (6, 24, 480), F_HOPS, w=dict(R=(-8, 40, 4, 80, 40), L=(14, 10, 30, 50)), h=dict(R=(4, -8, 28, 90, 40), L=(14, -20, 10, 50)))
m('U B', 'Flying Knee', 'hopknee', (20, 5, 26), 'M', 21, 1100, 'KNOCK', (0, -11), 1, 90, (5, 22, 640), F_HOPS)
m('U R', 'Whole Wave', 'hopkick', (27, 5, 29), 'M', 26, 1320, 'KNOCK', (0, -10), 2, 110, (6, 27, 640), F_HOPS)
# ---- running
m('Z A', 'Running Elbow', 'runelbow', (14, 4, 22), 'M', 19, 1120, 'STAGGER', (8, -6), 1, 40, (0, 14, 740))
m('Z B', 'Running Knee', 'kneeR', (15, 5, 24), 'M', 21, 1060, 'KNOCK', (0, -9), 1, 90, (0, 18, 920), w=dict(L=(10, 20, 30, 50), R=(-14, 16, 26, 50)), h=dict(lean=-18, py=6))
m('Z R', 'High Water', 'hopknee', (18, 6, 30), 'M', 27, 1120, 'LAUNCH', (0, -13), 2, 20, (0, 22, 1120), F_HOPS, 360, 62, h=dict(L=(16, 40, 12, 40), R=(-18, -30, -10, 20)))
# ---- after a side step
m('S A', 'Side Elbow', 'elbowR', (13, 3, 16), 'M', 15, 1060, 'RIGHT', (8, -3), 1, 15, (2, 13, 300))
m('S A B', 'Elbow, Knee', 'kneeR', (15, 3, 21), 'M', 17, 1040, 'CRUMPLE', (0, -9), 1, 10, (2, 15, 260), w=NECK, h=PULL)
m('S B', 'Side Shin', 'midR', (15, 3, 20), 'M', 18, 1280, 'STAGGER', (7, -7), 1, 40, (0, 0, 0), 0, 800)
m('S R', 'Round the Post', 'turnfist', (20, 5, 25), 'H', 24, 1140, 'SPIN', (0, -9), 2, 50, (3, 19, 300), F_HOMING, 1200, h=dict(Rb=(-34, 4, 6, 80, 40)))
# ---- 236, 214
m('236 R', 'Bow Wave', 'kneeR', (21, 5, 28), 'M', 30, 1080, 'KNOCK', (0, -7), 3, 130, (6, 22, 1020), 0, 360, 0, w=dict(NECK, py=-34, clean=24), h=dict(PULL, py=6, lean=-22, r=(-4, 72, 36, 0, 60, 4)))
m('214 R', 'Undertow', 'sweep', (25, 5, 30), 'L', 22, 1500, 'LAUNCH', (0, -14), 3, 10, (4, 24, 220), F_RING, 900, 52, h=dict(py=-46, r=(-2, 6, 78, 40, 20, 10), clean=30))
# ---- throw: the neck, two knees, over the hip
F.throw('Clinch', [(0, 'lr', {}), (8, '', dict(L=(14, 14, 42, 50), R=(-14, 12, 42, 50), pz=10, lean=4)), (12, '!lr', dict(NECK, pz=22, py=-12, lean=4, clean=14, yaw=-14)), (17, 'l', dict(r=(-11, 24, -18, 0, 60, 14), yaw=-26, L=(-2, 6, 38, 70), R=(4, 4, 36, 70))), (21, '!l', dict(PULL, r=(-6, 66, 22, 0, 60, 6), yaw=18, lean=-12, clean=24, py=1)), (25, 'l', dict(r=(-11, 22, -18, 0, 60, 14), yaw=-26, lean=-2, clean=16, L=(-2, 4, 36, 70), R=(4, 2, 34, 70))), (29, '!l', dict(PULL, r=(-6, 68, 22, 0, 60, 6), yaw=18, lean=-14, clean=26, py=2)), (36, 'l', dict(yaw=-70, r=(4, 8, 14, -90, 10), lean=16, py=-20, L=(-24, 10, 26, 60), R=(-16, 0, 34, 60))), (44, '!lr', dict(yaw=-100, cyaw=-20, py=-34, lean=28, clean=30, r=(6, 0, 20, -110, 0), L=(-34, -34, 24, 40), R=(-30, -38, 34, 40))), (60, '.lr', dict(py=-34)), (78, '.lr', None)], 33)
M.MV[-1]['power'] = 2
# ---- super
SUPER = dict(steps=[(28, 12, 'STAGGER'), (46, 7, 'LEFT'), (58, 7, 'RIGHT'), (70, 7, 'LEFT'), (86, 10, 'LAUNCH', 46, 'A_LAUNCH'), (112, 32, 'SLAM', 10)], dist=880)
F.super('Spring Flood', [(0, '.lr', {}), (16, '.lr', dict(yaw=0, cyaw=0, py=-40, lean=10, clean=24, hlean=20, L=(16, -44, 14, 30), R=(-16, -44, 14, 30))), (28, '!l', dict(NECK, yaw=20, py=4, lean=-20, clean=18, hlean=0, r=(-4, 72, 32, 0, 60, 4), pz=20)), (38, '.lr', dict(yaw=-56, py=-14, lean=4, clean=10, r=(-13, 0, -20, -30, 30), l=(6, 0, 32), R=(-14, 4, 0, 60, 20), L=(0, 10, 28, 50))), (46, '!lr', dict(yaw=30, cyaw=24, R=(20, 8, 22, 90, 60), L=(-8, 0, 12, 50), pz=26)), (52, 'l', dict(yaw=-4, cyaw=0, r=(-20, 60, -6, 10, 50, 50), lean=-8, py=-4, R=(-12, 6, 20, 50))), (58, '!l', dict(M.K_HIGH, r=(6, 118, 82, 60, 20, 50))), (64, '.lr', dict(yaw=10, r=(-13, 0, -14, -20, 20), l=(6, 0, 32, 0, 0), lean=0, tilt=0, ctilt=0, py=-14, L=(-20, 6, 8, 80, 20), R=(-10, 6, 24, 50))), (70, '!lr', dict(yaw=-60, cyaw=-26, L=(-16, 8, 26, 90, 60), lean=8, clean=6, pz=28)), (78, '.lr', dict(yaw=-10, cyaw=0, py=-44, clean=28, lean=12, L=(8, -30, 20, 40), R=(-10, -34, 10, 40))), (86, '!', dict(py=30, lean=-24, clean=22, r=(-4, 100, 36, 0, 60, 0), l=(6, 60, 14, 0, 60), L=(16, 40, 12, 40), R=(-18, -30, -10, 20))), (100, '.', dict(py=44, lean=-6, clean=-18, L=(16, 20, 24, 50), R=(-8, 44, -4, 80, 40), r=(-9, 50, -10, 0, 60), l=(8, 54, 10, 0, 50))), (112, '!lr', dict(py=-40, lean=30, clean=40, hlean=16, pz=28, R=(4, -14, 30, 90, 40), L=(18, -20, 6, 50), l=(12, 0, 38, 6, 0, 20), r=(-14, 0, -20, -20, 50, 10))), (148, '.lr', dict(py=-42)), (170, '.lr', None)], 28, 2200, (8, 28, 1100), 'r')
F.row('naro', globals())
