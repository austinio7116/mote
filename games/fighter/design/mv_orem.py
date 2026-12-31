"""Orem, keeper of a well in the salt desert. Rhythm: he hardly moves, and when he does it is one long movement. He walks as if a full jar stood on his head. The arms are the beam over the well: they go up slowly, fall by their own weight and come up with the bucket. Reaches farther than anybody and has little to offer to one who stands close."""
from blows import *
STYLE = 11; SHOW = 'orem'
ALT = (24, 62, 45, 228, .72, .95)
NAME, TITLE, HEIGHT, ELEMENT, WALK, HEALTH, ID = 'OREM', 'He keeps the well', 2.12, (.95, .75, .35), (23, 19), 224, 'OR'
TUNE = (1090, 869, 2, 0, 2)
BASE = base(py=-1, yaw=-50, lean=0, clean=-2, cyaw=6, hlean=5, L=(-6, -8, 56, 16, 60), R=(4, -62, 6, 10, 0), l=(3, 0, 13, -14, 0, 0), r=(-6, 0, -13, -62, 0, 0))      # one straight line; an open hand is held out, the other hangs beside the knee
F = Fighter('OR', 'orem', BASE, free=dict(R=(-2, -30, 22, 30, 0), L=(2, -44, 30, 20, 40), kick=dict(L=(10, -34, 34, 20, 0), R=(-20, -46, -6, 20, 0))))
F.force = 1.0
F.pose('IDLE', (0, '.lr', None), (56, '.lr', dict(py=0, clean=-4, L=(-6, -3, 57, 16, 70), hlean=8)), (88, '.lr', dict(L=(-8, -10, 55, 16, 40), hyaw=-6)), (120, '.lr', None), loop=1)      # nothing but his breath
F.pose('WALK', (0, '.lr', None), (14, 'r', dict(l=(3, 11, 30, -14, -12, 6), pz=2, R=(4, -61, 14))), (25, '!lr', dict(l=(3, 0, 36, -14, 0, 0), pz=10, py=-4, R=(4, -61, 18))), (40, 'l', dict(r=(-6, 9, 2, -50, 22, 6), l=(3, 0, 22, -14, 0, 0), pz=8, py=-2, R=(4, -62, 0))), (52, '!lr', dict(base=BASE, py=-2)), (60, '.lr', None), loop=1)
F.pose('WIN', (0, '.lr', None), (24, '.lr', dict(yaw=-10, cyaw=0, L=(4, -20, 40, 40, 80), R=(-4, -20, 40, 40, 80), hlean=20)), (54, '.lr', dict(L=(-6, 18, 26, 60, 60), R=(6, 18, 26, 60, 60), hlean=-14, clean=-8)), (72, '.lr', dict()), (100, '.lr', dict(L=(6, -50, 26, 14, 40), R=(-6, -58, 8, 10, 0), hlean=6, clean=2)), (140, '.lr', dict(hlean=16, clean=10)))      # he drinks out of his two hands, and bows
F.pose('INTRO', (0, '.lr', dict(yaw=-10, cyaw=0, clean=14, hlean=22, L=(10, -8, 30, 60, 0), R=(4, -36, 38, 40, 0))), (20, '.lr', dict(L=(4, -36, 38, 40, 0), R=(-10, 6, 32, 60, 0), clean=8)), (38, '.lr', dict(L=(10, 10, 32, 60, 0), R=(4, -36, 38, 40, 0), clean=4)), (56, '.lr', dict(L=(4, -30, 40, 40, 0), R=(-10, 0, 34, 60, 0), hlean=0, clean=-2)), (74, '.lr', dict(yaw=-44, R=(4, -58, 10, 14, 0), L=(-4, -20, 50, 20, 40))), (90, '.lr', None))      # hand over hand, as if a rope ran through them
F.pose('LOSE', (0, '.lr', None), (28, '!lr', dict(yaw=-20, cyaw=0, py=-46, lean=6, clean=8, L=(6, -48, 24, 20, 0), R=(-6, -48, 20, 20, 0), l=(8, 0, 26, 0, 0, 4), r=(-8, 0, -30, -10, 60, 4), hlean=16)), (56, '.', dict(py=-62, lean=4, clean=6, L=(8, -34, 38, 30, 90), R=(-8, -34, 38, 30, 90), l=(9, 0, 8, 0, 66, 10), r=(-9, 0, -14, 0, 66, 10), hlean=30)))      # on his knees, sand in both open hands
G_ = dict(yaw=-30, py=-3, clean=-8, lean=-3, hlean=8, L=(-10, 10, 40, 50, 90), R=(4, -20, 30, 50, 60)); C_ = dict(yaw=-34, py=-60, clean=2, hlean=8, L=(-6, 2, 50, 20, 60), R=(4, -46, 16, 14, 0), l=(4, 0, 15, -14, 0, 8), r=(-6, 0, -13, -60, 66, 10))
F.pose('GUARD', (0, '.lr', G_), (60, '.lr', dict(py=-4)), loop=1); F.pose('CROUCH', (0, '.', C_), (60, '.', dict(py=-62)), loop=1)
CLIPS_FOR = dict(idle='OR_IDLE', walkf='OR_WALK', walkb='OR_WALK', win='OR_WIN', intro='OR_INTRO', lose='OR_LOSE', guard='OR_GUARD', crouch='OR_CROUCH')
# ---- his own ways
way('offer', 'L', dict(cyaw=14, pz=-3, L=(0, -4, 34, 40, 60), clean=-6), dict(yaw=-62, cyaw=-10, lean=4, pz=8, L=(-6, 4, 68, 4, 60)), dict(L=(-6, 2, 66)))
way('lowoffer', 'L', dict(C_, cyaw=14, L=(0, -4, 30, 40, 60)), dict(C_, yaw=-56, cyaw=-6, pz=6, L=(-6, 0, 68, 4, 60)))
way('press', 'R', dict(yaw=-56, cyaw=-14, py=-8, R=(-2, -14, 8, 60, 60), L=(-6, -20, 40), clean=-6), dict(yaw=10, cyaw=16, py=-12, lean=8, clean=4, pz=20, R=(4, 2, 70, 0, 60), L=(8, -46, 10), l=(4, 0, 46, -8, 0, 4), r=(-7, 0, -20, -60, 34)), dict(pz=22), feet='r', hf='lr')
way('beam', 'R', dict(yaw=-20, cyaw=0, py=0, clean=-14, lean=-4, R=(-4, 64, 4, 6, 0), L=(4, -30, 44, 20, 0), pz=-6, hlean=-8), dict(yaw=-4, cyaw=4, py=-22, lean=26, clean=30, R=(4, 2, 70, 0, 0), L=(4, -40, -20, 10, 0), pz=16, l=(4, 0, 44, -6, 0, 10), r=(-7, 0, -17, -60, 40, 6), hlean=10), dict(R=(4, -46, 52), py=-28, clean=38), feet='r', hf='lr', tw=.6)
way('bucket', 'R', dict(yaw=-44, cyaw=-10, py=-30, lean=16, clean=24, R=(-4, -56, -34, 6, 0), L=(-4, -20, 46, 20, 0), l=(4, 0, 26, -10, 0, 8)), dict(yaw=0, cyaw=12, py=2, lean=-6, clean=-14, R=(2, 26, 62, 4, 60), L=(6, -56, -20, 8, 0), pz=14, l=(4, 0, 36, -10, 0, 4), r=(-7, 0, -16, -60, 40)), dict(R=(0, 62, 20), hlean=-8), feet='r', hf='lr', tw=.6)
way('scythe', 'L', dict(yaw=10, cyaw=26, py=-8, L=(-46, -4, 20, 14, 0), R=(4, -50, -10), clean=2), dict(yaw=-58, cyaw=-20, py=-14, lean=6, clean=6, pz=12, L=(6, 0, 68, 4, 0), R=(-10, -46, -20), l=(4, 0, 34, -10, 0, 4), r=(-8, 0, -24, -60, 30)), dict(cyaw=-46, L=(40, 0, 48)), feet='r', hf='lr')
way('fan', 'R', dict(yaw=-70, cyaw=-30, py=-10, R=(40, -6, 20, 20, 0), L=(4, -44, 16), clean=2), dict(yaw=0, cyaw=12, py=-14, lean=4, clean=4, pz=14, R=(-2, 2, 70, 4, 0), L=(14, -46, -8), l=(4, 0, 36, -8, 0, 4), r=(-7, 0, -16, -60, 34)), dict(cyaw=44, R=(-44, 2, 44)), feet='r', hf='lr')
way('dam', 'both', dict(yaw=-24, cyaw=0, py=-14, lean=-6, clean=2, L=(8, -14, 14, 60, 60), R=(-8, -14, 14, 60, 60)), dict(yaw=-10, cyaw=0, py=-20, lean=16, clean=8, pz=26, L=(8, 2, 66, 4, 60), R=(-8, 2, 66, 4, 60), l=(4, 0, 56, -4, 0, 8), r=(-8, 0, -22, -60, 44)), dict(pz=28), feet='r', hf='lr')
way('furrow', 'R', dict(yaw=-60, cyaw=-20, py=-56, lean=16, clean=26, R=(-40, -50, 0, 6, 0), L=(4, -10, 40), l=(4, 0, 16, -14, 0, 10), r=(-6, 0, -13, -60, 60, 14)), dict(yaw=10, cyaw=20, py=-60, lean=22, clean=36, R=(4, -44, 58, 4, 0), L=(14, -20, -20), pz=12, l=(4, 0, 18, -14, 0, 14), r=(-6, 0, -13, -60, 60, 14)), dict(cyaw=50, R=(44, -46, 34)), feet='r', hf='lr')
way('gate', 'r', dict(yaw=-20, r=(-8, 60, 14, 0, 0, 6), py=-1, lean=-4, clean=2), dict(yaw=22, r=(-2, 94, 98, 0, -14, 0), lean=-20, clean=14, pz=8, py=-3), dict(r=(-2, 90, 100)), dict(r=(-6, 20, 44, -10, 0, 0), lean=0, pz=10), feet='l')
way('stride', 'l', dict(yaw=-40, l=(4, 50, 20, -10, 0, 4), py=-2, lean=-4, clean=2), dict(yaw=-56, l=(2, 46, 98, -10, -10, 0), lean=-14, clean=10, pz=10, py=-10), dict(l=(2, 30, 98)), dict(l=(4, 0, 50, -10, 0, 4), lean=0, pz=16, py=-10), feet='r')
way('hopbeam', 'both', dict(py=6, clean=-16, L=(6, 60, 4, 8, 0), R=(-6, 60, 0, 8, 0), l=(4, 26, 10, 0, 40, 4), r=(-8, 20, -14, -20, 50, 4)), dict(py=-34, lean=22, clean=36, L=(6, -14, 64, 6, 0), R=(-6, -14, 64, 6, 0), l=(6, 0, 40, 0, 0, 12), r=(-8, 0, -18, -60, 50, 8), pz=20), dict(py=-40, L=(8, -46, 46), R=(-8, -46, 46)), feet='', hf='lr')
way('hopgate', 'r', dict(py=6, r=(-6, 50, 0, 0, 40, 6), l=(4, 40, 16, 0, 40, 6)), dict(yaw=26, py=14, lean=-24, r=(-2, 108, 100, 0, -10, 0), l=(6, 40, 4, 0, 60, 10), clean=18, pz=14), dict(r=(-2, 100, 100)), dict(py=-24, lean=6, r=(-8, 0, -20, -60, 20), l=(6, 0, 24)), feet='')
m = F.m
# ---- standing
m('A', 'Open Hand', 'offer', (10, 2, 12), 'H', 7, 840, 'BACK', (6, -1), 0, 0, (2, 11, 200))
m('A A', 'Other Hand', 'press', (13, 3, 16), 'M', 12, 990, 'BACK', (6, -4), 0, 40, (2, 15, 250))
m('A A A', 'The Beam Falls', 'beam', (20, 3, 26), 'M', 20, 1060, 'SLAM', (0, -9), 1, 10, (4, 19, 260))
m('A A R', 'Dam', 'dam', (21, 3, 28), 'M', 23, 1010, 'KNOCK', (0, -11), 2, 130, (4, 20, 410))
m('A B', 'Long Stride', 'stride', (15, 3, 18), 'M', 13, 1210, 'BODY', (5, -6), 1, 30, (2, 16, 180))
m('B', 'Garden Gate', 'gate', (16, 3, 20), 'M', 16, 1270, 'BACK', (5, -7), 1, 70)
m('B B', 'Over the Threshold', 'stride', (18, 3, 22), 'M', 16, 1200, 'KNOCK', (0, -9), 1, 90, (3, 18, 330))
m('B A', 'Turn the Page', 'fan', (18, 3, 22), 'H', 17, 840, 'SPIN', (0, -7), 1, 20, (3, 18, 380))
m('R', 'Eleven Hundred Kilometres', 'press', (27, 4, 29), 'M', 30, 980, 'KNOCK', (0, -7), 2, 150, (6, 26, 550), F_CHARGE, w=dict(yaw=-70, R=(-6, -20, -10, 60, 60)), h=dict(pz=28))
# ---- toward
m('F A', 'Give', 'press', (15, 3, 18), 'M', 16, 980, 'BACK', (7, -4), 1, 60, (3, 16, 430))
m('F A A', 'Take', 'scythe', (18, 3, 23), 'H', 17, 840, 'LEFT', (0, -8), 1, 20, (2, 17, 360))
m('F B', 'One Step of Mine', 'gate', (20, 3, 23), 'M', 19, 1280, 'KNOCK', (0, -9), 1, 100, (3, 19, 390))
m('F R', 'Noon', 'beam', (25, 4, 29), 'M', 28, 1070, 'SLAM', (0, -9), 2, 10, (5, 24, 560), F_ARMOUR, w=dict(R=(-2, 66, 2, 4, 0), L=(2, 66, 2, 4, 0)), h=dict(L=(-4, 2, 68, 4, 0)), f=dict(L=(-4, -46, 52)))
# ---- away
m('K A', 'Shade', 'scythe', (17, 4, 20), 'H', 16, 840, 'RIGHT', (7, -4), 1, 60, (4, 16, 120))
m('K B', 'Keep Your Distance', 'stride', (17, 3, 22), 'M', 15, 1190, 'BACK', (4, -7), 1, 130)
m('K R', 'Not One Step', 'dam', (21, 4, 28), 'M', 24, 980, 'KNOCK', (0, -10), 2, 160, (0, 0, 0), F_ARMOUR, w=dict(clean=-6, L=(-8, 8, 34, 60, 90), R=(8, 8, 34, 60, 90)), h=dict(r=(-6, 0, -14, -60, 40), l=(4, 0, 40, -8, 0, 8), pz=16))
# ---- low
m('D A', 'Test the Ground', 'lowoffer', (11, 2, 12), 'M', 8, 860, 'BODY', (4, -3))
m('D B', 'Furrow', 'furrow', (19, 4, 23), 'L', 14, 990, 'LEG', (2, -13), 0, 10)
m('D B A', 'Draw Water', 'bucket', (18, 3, 27), 'M', 17, 890, 'LAUNCH', (0, -13), 1, 8, (3, 18, 350), 0, 340, 58)
m('D R', 'The Well Gives', 'bucket', (19, 3, 32), 'M', 21, 890, 'LAUNCH', (0, -13), 2, 8, (3, 19, 430), 0, 360, 67)
# ---- out of a jump
m('U A', 'Rain at Last', 'hopbeam', (26, 4, 25), 'M', 20, 1000, 'SLAM', (0, -6), 1, 10, (6, 24, 510), F_HOPS)
m('U B', 'Over the Dune', 'hopgate', (22, 5, 26), 'M', 18, 1310, 'KNOCK', (0, -11), 1, 90, (5, 22, 520), F_HOPS)
m('U R', 'The Dune Moves', 'hopbeam', (29, 4, 32), 'M', 26, 1040, 'LAUNCH', (0, -12), 2, 10, (6, 27, 420), F_HOPS | F_RING, 920, 44, h=dict(py=-56, L=(6, -44, 50, 6, 0), R=(-6, -44, 50, 6, 0)))
# ---- running
m('Z A', 'Caravan', 'press', (17, 5, 27), 'M', 21, 980, 'KNOCK', (0, -10), 1, 110, (0, 18, 940))
m('Z B', 'Late for Prayer', 'hopgate', (19, 5, 27), 'M', 20, 1310, 'KNOCK', (0, -11), 1, 120, (0, 20, 960), F_HOPS)
m('Z R', 'The Wind Behind Me', 'dam', (20, 8, 34), 'M', 28, 1050, 'KNOCK', (0, -15), 2, 160, (0, 26, 1250), F_ARMOUR)
# ---- after a side step
m('S A', 'Aside', 'fan', (14, 3, 18), 'H', 14, 840, 'LEFT', (8, -4), 1, 20, (2, 14, 360))
m('S B', 'Lift the Latch', 'gate', (17, 3, 22), 'M', 16, 1300, 'BODY', (7, -7), 1, 40)
m('S R', 'All Round the Horizon', 'scythe', (22, 5, 28), 'M', 25, 890, 'SPIN', (0, -10), 2, 60, (4, 21, 400), F_HOMING, 1300, w=dict(yaw=40, cyaw=36))
# ---- 236, 214
m('236 R', 'Sand in the Bucket', 'bucket', (23, 6, 32), 'M', 30, 1000, 'LAUNCH', (0, -13), 3, 60, (4, 26, 940), 0, 380, 60)
m('214 R', 'Salt Storm', 'press', (27, 6, 31), 'M', 24, 3000, 'KNOCK', (0, -14), 3, 120, (0, 0, 0), F_FAR, w=dict(py=-14, L=(0, -4, 44, 40, 60)), h=dict(r=(-6, 0, -14, -60, 34), l=(4, 0, 36, -8, 0, 4), pz=12))
F.throw('Hand over Hand', [(0, 'lr', {}), (12, '!lr', dict(yaw=-50, cyaw=-10, lean=10, clean=6, pz=8, L=(-6, 2, 60, 20, 0), R=(4, -4, 46, 30, 0))), (20, '.lr', dict(yaw=-6, cyaw=12, py=-10, lean=-4, clean=0, L=(6, -14, 20, 60, 0), R=(-2, 2, 58, 10, 0), pz=0)), (28, '.lr', dict(yaw=-50, cyaw=-10, L=(-4, 2, 58, 10, 0), R=(-10, -16, 14, 60, 0))), (38, '!lr', dict(yaw=36, cyaw=26, py=-22, lean=8, clean=24, L=(-30, -30, 34, 16, 0), R=(-40, -30, 10, 16, 0), l=(6, 0, 24, 10, 0, 8), r=(-10, 0, -16, 0, 0, 10))), (56, '.lr', dict(py=-18)), (80, '.lr', None)], 38)
SUPER = dict(steps=[(30, 6, 'STAGGER'), (54, 9, 'BODY'), (72, 9, 'LEFT'), (90, 10, 'RIGHT'), (112, 38, 'SLAM')], dist=900)
F.super('The Seventh Well', [(0, '.lr', {}), (18, '.lr', dict(yaw=-40, cyaw=8, L=(-2, -6, 34, 50, 60), hlean=10)), (30, '!lr', dict(yaw=-62, cyaw=-10, lean=6, pz=8, L=(-6, 10, 66, 4, 60))), (42, '.lr', dict(yaw=-30, cyaw=0, lean=0, py=-40, clean=20, pz=0, L=(4, -30, 40, 10, 0), R=(-4, -56, 20, 10, 0), l=(6, 0, 24, 0, 0, 8), r=(-9, 0, -22, -20, 60, 8), hlean=26)), (54, '!lr', dict(py=-62, clean=38, lean=14, R=(-2, -66, 28, 4, 0), L=(14, -30, 20, 40, 0))), (90, '.lr', dict(py=-63, hlean=10)), (102, '.lr', dict(base=BASE, yaw=-10, cyaw=0, py=0, clean=-14, L=(24, 56, 10, 10, 0), R=(-24, 56, 10, 10, 0), hlean=-10)), (112, '!lr', dict(py=-6, clean=8, L=(3, 6, 52, 30, 0), R=(-3, 6, 52, 30, 0), hlean=10)), (132, '.lr', dict(py=-5)), (150, '.lr', dict(yaw=-44, L=(-6, -4, 56, 16, 90), R=(4, -60, 6, 10, 0), hlean=14)), (170, '.lr', None)], 30, 2300, (14, 29, 700), 'L')
F.row('orem', globals())
