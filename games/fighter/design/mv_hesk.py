"""Hesk, wrestler. Rhythm: slow heavy steps with open arms, few blows; every second string ends in a hold. Armour while she closes in."""
from blows import *
STYLE = 2; SHOW = 'hesk'
ALT = (146, 164, 40, 350, 1.25, 1.12)      # second dress: hue from, to, least fullness; new hue, fullness, brightness
NAME, TITLE, HEIGHT, ELEMENT, WALK, HEALTH, ID = 'HESK', 'The ice cutter of Varn', 1.94, (.65, .92, 1), (24, 17), 207, 'HE'
TUNE = (1000, 820, 0, 0, 0)      # heavy and light blows (thousandths), after a guard, wind-up, after a hit: desk/tune6.py
BASE = base(py=-16, yaw=-26, lean=10, clean=9, cyaw=-10, hlean=0, L=(26, 6, 38, 56, -10), R=(-30, -10, 25, 56, -10), l=(22, 0, 22, 10, 0, 18), r=(-23, 0, -24, -38, 0, 16))
F = Fighter('HE', 'hesk', BASE, free=dict(R=(-30, -12, 14, 60, 0), L=(30, -10, 12, 60, 0), kick=dict(L=(34, -4, 22, 60), R=(-36, -6, 14, 60))))
F.force = 0.89
# she stands like someone on moving ice: weight goes over from one foot to the other, the hands open and close
F.pose('IDLE', (0, '.lr', None), (26, '.lr', dict(px=5, py=-19, tilt=-3, ctilt=4, clean=12, L=(29, 2, 36, 60, -20), R=(-28, -14, 28, 56, 0))), (52, '.lr', dict(px=0, py=-16, tilt=0, ctilt=0, clean=8, L=(24, 8, 40, 54, 0), R=(-31, -8, 26, 56, -20))), (78, '.lr', dict(px=-6, py=-19, tilt=3, ctilt=-4, clean=12, L=(27, 4, 38, 58, -10), R=(-33, -12, 22, 60, 0))), (104, '.lr', None), loop=1)
F.pose('WALK', (0, '.lr', None), (12, '', dict(px=-7, py=-14, tilt=6, ctilt=-5, l=(22, 7, 26, 10, -8), L=(30, 2, 40), R=(-32, -4, 18))), (22, '!lr', dict(px=2, py=-22, tilt=0, ctilt=0, l=(22, 0, 26, 10, 0))), (34, '', dict(px=8, py=-14, tilt=-6, ctilt=5, r=(-23, 7, -20, -34, 24), L=(28, 10, 30), R=(-26, -8, 34))), (44, '!lr', dict(px=0, py=-21, tilt=0, ctilt=0, r=(-23, 0, -24, -38, 0))), (52, '.lr', None), loop=1)
F.pose('WIN', (0, '.lr', None), (22, '.lr', dict(yaw=0, cyaw=0, py=-34, lean=14, clean=20, hlean=6, L=(20, -36, 20, 50), R=(-14, -44, 20, 50), l=(26, 0, 6, 14, 0, 24), r=(-27, 0, -4, -16, 0, 24))), (38, '!lr', dict(py=-9, lean=-4, clean=-10, hlean=-16, R=(-22, 30, 26, 40, 60), L=(26, -34, 8, 60, 20))), (60, '.lr', dict(R=(-22, 32, 24), clean=-12)), (74, '!lr', dict(py=-14, R=(-26, 26, 22, 60, 60), clean=0)), (86, '!lr', dict(py=-8, R=(-22, 32, 24, 40, 60), clean=-12)), (130, '.lr', dict(hlean=-10, py=-10)))
F.pose('INTRO', (0, '.lr', dict(yaw=0, cyaw=0, py=-6, lean=2, clean=6, hlean=22, L=(-12, -18, 26, 70), R=(12, -22, 26, 70), l=(20, 0, 8, 12, 0), r=(-21, 0, -8, -16, 0))), (22, '.lr', dict(hlean=-4, clean=-4)), (34, '', dict(l=(26, 26, 14, 14, 0, 20), px=-12, tilt=8, L=(40, 0, 20, 70), R=(-40, -4, 16, 70))), (44, '!lr', dict(l=(24, 0, 20, 12, 0, 20), px=2, py=-26, tilt=0, clean=14, hlean=-6, L=(34, -14, 30, 60), R=(-34, -16, 26, 60))), (56, '.lr', dict(py=-22)), (72, '.lr', None))
CLIPS_FOR = dict(idle='HE_IDLE', walkf='HE_WALK', walkb='HE_WALK', win='HE_WIN', intro='HE_INTRO')
m = F.m
CLOSE = dict(L=(-10, -8, 38, 70), R=(10, -12, 36, 70))      # the arms are shut behind the other's back
# ---- standing
m('A', 'Heavy Palm', 'palm', (11, 2, 13), 'H', 8, 1060, 'BACK', (6, 0), w=dict(py=-18, R=(-32, -8, 20)), h=dict(py=-20))
m('A A', 'Other Palm', 'palmR', (13, 3, 16), 'H', 11, 1060, 'LEFT', (7, -2), 0, 20, (2, 13, 180), w=dict(R=(-26, 6, 2, 50, -20), py=-18), h=dict(R=(10, 8, 54, 40, -70), py=-22))
m('A A A', 'Shove', 'push', (18, 3, 23), 'M', 15, 1100, 'KNOCK', (0, -9), 1, 90, (3, 18, 260))
F.hold('A A R', 'Over the Hip', [(0, 'lr', {}), (9, '', dict(L=(30, 4, 34, 60), R=(-34, 2, 34, 60), pz=6, yaw=-20)), (16, '!lr', dict(L=(-4, 2, 42, 70), R=(6, -12, 40, 70), yaw=-14, pz=18, py=-24, clean=12)), (24, 'l', dict(yaw=-70, cyaw=-10, py=-32, pz=20, clean=24, lean=14, L=(-10, 0, 28, 70), R=(0, -16, 30, 70), r=(-6, 4, 4, -70, 20))), (32, 'lr', dict(yaw=-116, cyaw=-16, py=-14, lean=22, clean=26, tilt=0, r=(4, 0, 18, -110, 0), L=(-30, 6, 26, 60), R=(-22, 4, 34, 60))), (44, '!lr', dict(yaw=-40, cyaw=-20, py=-46, lean=34, clean=36, hlean=14, L=(-6, -44, 36, 40), R=(6, -44, 38, 40), l=(22, 0, 34, 10, 0, 24), r=(-20, 0, -18, -40, 40, 14))), (60, '.lr', dict(py=-46)), (78, '.lr', None)], 16, 0, dmg=24)
m('A B', 'Knee Lift', 'kneeR', (15, 3, 19), 'M', 15, 1020, 'BODY', (6, -6), 1, 15, (2, 15, 280), h=dict(L=(-2, -20, 26, 60), R=(2, -20, 26, 60)))
m('B', 'Flat Boot', 'frontR', (17, 4, 21), 'M', 17, 1260, 'BODY', (4, -7), 1, 60, w=dict(py=-14))
m('B B', 'Stamp', 'stomp', (19, 4, 24), 'L', 14, 1140, 'LEG', (4, -11), 1, 5, (3, 18, 260))
m('B R', 'Break the Ice', 'hammer', (23, 4, 26), 'M', 21, 1120, 'SLAM', (0, -11), 2, 10, (4, 23, 280))
m('R', 'Ice Axe', 'twohammer', (26, 4, 29), 'M', 28, 1160, 'SLAM', (0, -6), 2, 30, (8, 26, 380), F_CHARGE, w=dict(py=2, r=(-23, 0, -30, -46, 20)), h=dict(py=-46))
# ---- toward: she walks through
m('F A', 'Left Swing', 'hookL', (16, 3, 18), 'M', 14, 1080, 'LEFT', (8, -3), 1, 15, (2, 16, 340), F_ARMOUR, w=dict(L=(-6, -14, -14, 60), py=-22), h=dict(py=-22, pz=20))
F.hold('F A A', 'Crush', [(0, 'lr', {}), (9, '.', dict(L=(44, 2, 26, 60), R=(-44, 0, 26, 60), pz=4, py=-18, yaw=-12, cyaw=0, clean=2)), (16, '!lr', dict(CLOSE, pz=24, py=-26, clean=12, yaw=-8)), (22, 'lr', dict(py=-30, clean=16)), (34, '.lr', dict(py=0, lean=-12, clean=-14, hlean=22, L=(-12, 4, 30, 80), R=(12, 0, 28, 80))), (39, '.lr', dict(py=1, lean=-15, clean=-20)), (44, '!lr', dict(py=-52, lean=34, clean=34, hlean=8, pz=26, L=(-4, -42, 38, 50), R=(4, -42, 38, 50), l=(22, 0, 36, 10, 0, 28), r=(-22, 0, -16, -38, 50, 14))), (62, '.lr', dict(py=-52)), (78, '.lr', None)], 16, 1, dmg=26)
m('F B', 'Walking Knee', 'kneeL', (16, 3, 20), 'M', 15, 1020, 'STAGGER', (7, -8), 1, 20, (2, 16, 420), F_ARMOUR, h=dict(L=(6, -20, 22, 60), R=(-10, -18, 20, 60)))
m('F R', 'Ice Breaker', 'shoulder', (22, 6, 29), 'M', 26, 1140, 'KNOCK', (0, -10), 2, 130, (6, 26, 860), F_ARMOUR, w=dict(py=-40, clean=18), h=dict(py=-32))
# ---- away: she takes the blow and takes hold
m('K A', 'Long Backhand', 'backL', (16, 4, 20), 'H', 15, 1140, 'RIGHT', (7, -4), 1, 25, (0, 0, 0), F_HOMING, 1200, w=dict(py=-22, L=(-34, 0, 8, 60, 60)), h=dict(py=-20))
m('K A R', 'Whole Turn', 'turnhammer', (24, 5, 28), 'M', 23, 1200, 'SPIN', (0, -11), 2, 60, (4, 23, 280), F_HOMING, 1200)
m('K B', 'Hip Check', 'belly', (18, 5, 23), 'M', 17, 1000, 'KNOCK', (0, -7), 1, 120, (4, 21, 480), w=dict(yaw=-50, py=-34), h=dict(yaw=-70, cyaw=10, lean=0, tilt=-14, L=(24, -20, 24, 60), R=(-30, -10, 10, 60)))
F.hold('K R', 'Hold Still', [(0, 'lr', {}), (12, '.lr', dict(L=(46, 4, 18, 70), R=(-46, 0, 14, 70), pz=-8, py=-24, lean=2, clean=2, yaw=-20, cyaw=0)), (25, '!lr', dict(CLOSE, pz=26, py=-28, clean=16, lean=12, yaw=-10, l=(22, 0, 36))), (31, 'l', dict(yaw=-80, py=-24, lean=0, pz=20, r=(-2, 4, 6, -80, 20), L=(-26, 0, 34, 60), R=(-8, -10, 36, 60))), (37, 'lr', dict(yaw=-120, cyaw=-10, py=-30, clean=10, r=(8, 0, 12, -120, 10), L=(-40, 4, 16, 60), R=(-30, -4, 26, 60))), (44, '!lr', dict(yaw=10, cyaw=26, py=-22, lean=18, clean=16, pz=22, L=(6, 2, 52, 40), R=(12, 0, 54, 40), l=(22, 0, 36, 10, 0, 20), r=(-23, 0, -20, -30, 40, 16))), (58, '.lr', dict(cyaw=34)), (78, '.lr', None)], 25, 2, dmg=28, reach=1080, fwd=(12, 26, 640), flags=F_ARMOUR, push=130, A=5, R=26)
# ---- low
m('D A', 'Low Palm', 'lowjab', (12, 2, 14), 'M', 8, 1040, 'BODY', (4, -2))
m('D B', 'Thin Ice', 'sweep', (18, 4, 21), 'L', 14, 1200, 'LEG', (3, -11), 0, 10)
m('D B R', 'Through the Ice', 'twohammer', (23, 4, 27), 'M', 21, 1080, 'SLAM', (0, -12), 2, 10, (4, 23, 280))
m('D R', 'Haul Up', 'upR', (18, 4, 31), 'M', 21, 1120, 'LAUNCH', (0, -12), 2, 8, (3, 18, 300), 0, 360, 68, w=dict(L=(6, -48, 10, 20), R=(-10, -52, 2, 20), py=-48, yaw=-34), h=dict(L=(-8, 38, 32, 0, -40), yaw=6, py=2), f=dict(L=(-6, 54, 8)))
# ---- out of a jump
m('U A', 'Avalanche', 'hophammer', (27, 4, 23), 'M', 19, 1080, 'SLAM', (0, -4), 1, 10, (6, 25, 460), F_HOPS)
m('U B', 'Both Boots', 'dropkick', (23, 5, 29), 'M', 23, 1240, 'KNOCK', (0, -13), 1, 120, (6, 24, 420), F_HOPS)
m('U R', 'Crack the Lake', 'hopslam', (31, 5, 33), 'M', 26, 1500, 'LAUNCH', (0, -10), 2, 10, (6, 29, 460), F_HOPS | F_RING, 900, 48)
# ---- running
m('Z A', 'Boom Arm', 'lariat', (15, 5, 25), 'H', 21, 1140, 'SPIN', (0, -6), 1, 50, (0, 15, 720), 0, 500, h=dict(py=-18))
m('Z B', 'Shoulder to the Hips', 'shoulder', (17, 7, 30), 'M', 24, 1120, 'KNOCK', (0, -12), 1, 120, (0, 21, 1000), F_ARMOUR, w=dict(py=-46, lean=26), h=dict(py=-44, lean=42))
m('Z R', 'Whole Weight', 'dive', (19, 9, 36), 'M', 30, 1180, 'KNOCK', (0, -16), 2, 120, (0, 25, 1180), F_ARMOUR)
# ---- after a side step
m('S A', 'Side Palm', 'hookL', (15, 3, 18), 'M', 16, 1100, 'LEFT', (8, -3), 1, 20, (2, 15, 280), w=dict(L=(-20, -16, -8, 50), py=-24))
F.hold('S A A', 'From the Side', [(0, 'lr', {}), (8, '.', dict(L=(40, -6, 26, 60), R=(-40, -10, 26, 60), py=-26, clean=12)), (15, '!lr', dict(CLOSE, pz=22, py=-36, clean=22, yaw=-10)), (24, 'lr', dict(py=-30, lean=14)), (34, '.lr', dict(py=2, lean=-18, clean=-26, hlean=10, L=(-10, 14, 26, 80), R=(10, 10, 24, 80))), (39, '.lr', dict(lean=-20, clean=-30)), (44, '!lr', dict(yaw=30, cyaw=20, py=-50, lean=30, clean=34, tilt=0, pz=22, L=(0, -40, 40, 50), R=(10, -44, 34, 50), l=(22, 0, 36, 10, 0, 28), r=(-22, 0, -14, -30, 50, 14))), (62, '.lr', dict(py=-50)), (78, '.lr', None)], 15, 1, dmg=24, fwd=(2, 14, 220))
m('S B', 'Side Boot', 'frontR', (18, 4, 22), 'M', 19, 1260, 'KNOCK', (0, -7), 1, 70, w=dict(yaw=-40), h=dict(yaw=40, tilt=-8))
m('S R', 'Swing the Saw', 'turnhammer', (23, 6, 27), 'M', 25, 1220, 'KNOCK', (0, -10), 2, 80, (4, 22, 300), F_HOMING, 1300)
# ---- 236, 214
m('236 R', 'Ice Wall', 'push', (23, 5, 29), 'M', 31, 1160, 'KNOCK', (0, -7), 3, 140, (6, 24, 980), F_ARMOUR, w=dict(py=-40, clean=20, pz=-14))
m('214 R', 'Frost Line', 'twohammer', (28, 6, 31), 'M', 22, 3000, 'STAGGER', (6, -13), 3, 20, (0, 0, 0), F_FAR, 440, h=dict(py=-58, L=(8, -56, 34, 30), R=(-8, -56, 34, 30)))
# ---- throw: arms round, off the ground, squeezed twice, down
F.throw('Bear Hug', [(0, 'lr', {}), (8, '', dict(L=(30, 0, 40, 60), R=(-30, 0, 40, 60), pz=12, yaw=-10, cyaw=0)), (12, '!lr', dict(CLOSE, pz=24, py=-26, clean=14)), (20, 'lr', dict(py=-28, clean=16)), (28, '!lr', dict(py=-2, lean=-10, clean=-8, hlean=20, L=(-13, 2, 30, 80), R=(13, -2, 28, 80))), (32, '.lr', dict(clean=-2, py=-6, L=(-8, 0, 34, 80), R=(8, -4, 32, 80))), (36, '!lr', dict(clean=-20, py=0, lean=-14, L=(-15, 4, 27, 80), R=(15, 0, 25, 80))), (40, '.lr', dict(clean=-22)), (44, '!lr', dict(py=-54, lean=36, clean=36, hlean=10, pz=26, L=(2, -42, 36, 50), R=(-2, -42, 36, 50), l=(22, 0, 36, 10, 0, 28), r=(-22, 0, -14, -38, 50, 14))), (62, '.lr', dict(py=-54)), (78, '.lr', None)], 38)
M.MV[-1]['lift'] = 1; M.MV[-1]['power'] = 2
# ---- super: she catches them, squeezes three times, each time colder, and breaks the ice with them
SUPER = dict(steps=[(30, 14, 'STAGGER', 0, 'HELD'), (58, 8, 'BODY', 34, 'HELD'), (78, 8, 'BODY', 42, 'HELD'), (98, 8, 'STAGGER', 54, 'HELD'), (112, 36, 'SLAM', 8)], dist=640)
HUG = dict(L=(-14, 0, 29, 80), R=(14, -4, 27, 80))
F.super('Black Winter', [(0, '.lr', {}), (18, '.lr', dict(py=-6, yaw=0, cyaw=0, lean=-8, clean=-18, hlean=-26, L=(52, 14, 4, 50), R=(-52, 14, 4, 50))), (30, '!lr', dict(py=-28, lean=18, clean=14, hlean=0, L=(-10, 0, 40, 80), R=(10, -4, 38, 80), pz=26, l=(22, 0, 44))), (46, '.lr', dict(py=-26, clean=18, L=(-6, 0, 36, 80), R=(6, -4, 34, 80))), (58, '!lr', dict(HUG, py=-2, lean=-10, clean=-12, hlean=16)), (68, '.lr', dict(L=(-8, 0, 34, 80), R=(8, -4, 32, 80), tilt=6, py=-8, clean=-4)), (78, '!lr', dict(HUG, tilt=0, py=-2, clean=-16)), (88, '.lr', dict(L=(-8, 0, 34, 80), R=(8, -4, 32, 80), tilt=-6, py=-10, clean=-2)), (98, '!lr', dict(HUG, tilt=0, py=2, lean=-14, clean=-22)), (106, '.lr', dict(py=6, lean=-18, clean=-28, L=(-6, 26, 24, 70), R=(6, 26, 24, 70), hlean=-10)), (112, '!lr', dict(py=-62, lean=38, clean=44, hlean=16, L=(4, -46, 38, 40), R=(-4, -46, 38, 40), l=(24, 0, 40, 10, 0, 30), r=(-24, 0, -14, -40, 50, 16))), (148, '.lr', dict(py=-60)), (170, '.lr', None)], 30, 1800, (6, 30, 800))
F.row('hesk', globals())
