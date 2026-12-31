"""Tormo, masked wrestler. Rhythm: he plays to the crowd, chest out, arms up; then one chop that is heard in the last row, and out of nowhere he is in the air."""
from blows import *
STYLE = 6; SHOW = 'tormo'
ALT = (250, 330, 40, 352, .95, .9)
NAME, TITLE, HEIGHT, ELEMENT, WALK, HEALTH, ID = 'TORMO', 'The man on the poster', 2.04, (1, .70, .15), (27, 21), 226, 'TO'
TUNE = (1000, 1090, 1, 0, 0)      # heavy and light blows (thousandths), after a guard, wind-up, after a hit: desk/tune10.py
BASE = base(py=-10, yaw=-22, lean=-2, clean=-4, cyaw=-8, hlean=0, L=(30, 14, 30, 40, 0), R=(-34, 16, 18, 40, 0), l=(16, 0, 20, 8, 0, 12), r=(-18, 0, -20, -38, 0, 12))
F = Fighter('TO', 'tormo', BASE, free=dict(R=(-34, 0, 2, 50, 0), L=(34, 2, 2, 50, 0), kick=dict(L=(36, 4, 12, 50), R=(-38, 6, 4, 50))))
F.force = .92
# he breathes with the whole chest, rolls the shoulders and lifts both arms for the crowd
F.pose('IDLE', (0, '.lr', None), (20, '.lr', dict(py=-14, clean=2, px=3, L=(28, 8, 32, 40), R=(-32, 10, 22, 40))), (40, '.lr', dict(py=-8, clean=-10, lean=-4, hlean=-6, px=0, L=(38, 26, 20, 34, 0), R=(-42, 28, 8, 34, 0))), (56, '.lr', dict(clean=-12, L=(40, 34, 16), R=(-44, 36, 4))), (74, '.lr', dict(py=-14, clean=2, lean=-2, hlean=0, px=-4, L=(30, 10, 32, 40), R=(-34, 12, 20, 40))), (92, '.lr', None), loop=1)
F.pose('WALK', (0, '.lr', None), (11, 'r', dict(px=-5, py=-7, tilt=4, cyaw=-18, l=(17, 8, 26, 8, -8), L=(34, 6, 16), R=(-30, 10, 34))), (20, '!lr', dict(px=1, py=-15, tilt=0, l=(17, 0, 27, 8, 0))), (31, 'l', dict(px=6, py=-7, tilt=-4, cyaw=4, r=(-18, 8, -14, -30, 20), L=(26, 12, 38), R=(-38, 4, 8))), (41, '!lr', dict(px=0, py=-14, tilt=0, r=(-18, 0, -20, -38, 0))), (50, '.lr', None), loop=1)
F.pose('WIN', (0, '.lr', None), (14, '.lr', dict(yaw=0, cyaw=0, py=-26, clean=20, lean=6, L=(20, -36, 20, 50), R=(-20, -36, 20, 50), l=(17, 0, 10, 14, 0, 14), r=(-18, 0, -8, -20, 0, 14))), (28, '!lr', dict(py=-4, clean=-14, lean=-4, hlean=-14, L=(44, 34, 8, 20, 0), R=(-44, 34, 8, 20, 0))), (52, '.lr', dict(cyaw=24, L=(40, 38, 10), R=(-46, 30, 2))), (76, '.lr', dict(cyaw=-24, L=(46, 30, 2), R=(-40, 38, 10))), (98, '!lr', dict(cyaw=0, py=-14, clean=16, hlean=10, R=(24, -12, 26, 60, 40), L=(40, 10, -10, 30))), (130, '.lr', dict(clean=18)))
F.pose('INTRO', (0, '.lr', dict(yaw=0, cyaw=0, py=-4, lean=0, clean=10, hlean=26, L=(-14, -6, 26, 70, 20), R=(14, -10, 26, 70, 20), l=(12, 0, 6, 8, 0), r=(-12, 0, -6, -14, 0))), (20, '.lr', dict(hlean=28)), (34, '!lr', dict(hlean=-12, clean=-14, lean=-4, L=(46, 32, 6, 20, 0), R=(-46, 32, 6, 20, 0))), (52, '.lr', dict(clean=-16)), (60, 'r', dict(l=(18, 8, 18, 8, 0), py=-6)), (68, '!lr', dict(base=BASE, py=-16)), (82, '.lr', None))
F.pose('LOSE', (0, '.lr', None), (22, '.lr', dict(yaw=-10, cyaw=0, py=-20, clean=20, hlean=20, L=(26, -30, 16, 50), R=(-26, -30, 16, 50))), (46, '.lr', dict(py=-56, lean=10, clean=26, hlean=30, l=(18, 0, 16, 8, 0, 16), r=(-16, 0, -36, -20, 70), L=(6, -10, 26, 60), R=(-6, -10, 26, 60))), (70, '.', dict(hlean=40, clean=32, L=(-6, 6, 22, 70), R=(6, 6, 22, 70))))      # on one knee, hands over the mask
CLIPS_FOR = dict(idle='TO_IDLE', walkf='TO_WALK', walkb='TO_WALK', win='TO_WIN', intro='TO_INTRO', lose='TO_LOSE')
# ---- his own ways: open-hand chops across the chest, blows out of the air
way('knifeR', 'R', dict(yaw=-46, cyaw=-34, py=-12, lean=-2, R=(34, 14, 20, 80, 20), L=(20, 4, 34, 50)), dict(yaw=16, cyaw=30, py=-18, lean=8, clean=6, pz=14, R=(-16, 2, 56, 30, -20), L=(30, -8, -4, 50), r=RR), dict(cyaw=40, R=(-40, -4, 40)))
way('knifeL', 'L', dict(yaw=12, cyaw=32, py=-12, L=(-32, 14, 20, 80, 20), R=(-20, 4, 34, 50)), dict(yaw=-50, cyaw=-30, py=-18, lean=6, clean=6, pz=12, L=(16, 2, 56, 30, -20), R=(-30, -8, -4, 50)), dict(cyaw=-42, L=(40, -4, 40)))
way('bigboot', 'r', dict(yaw=-16, r=(-12, 66, 14, 0, 40, 10), lean=0, clean=12, py=-8, pz=-4), dict(yaw=28, r=(-2, 132, 92, 0, -16, 6), lean=-30, clean=26, pz=16, py=2, hlean=6), dict(r=(-2, 126, 94)), dict(r=(-8, 50, 26, 0, 20, 14), lean=-4, py=-8), feet='l')
way('splash', 'body', dict(M.TU, py=10, lean=30, clean=-20, hlean=-20, L=(46, 20, 6, 30), R=(-46, 20, 6, 30), l=(12, 40, -20, 0, 60), r=(-12, 40, -30, 0, 60)), dict(py=-24, lean=82, clean=-10, hlean=-10, pz=30, L=(44, 6, 24, 30), R=(-44, 6, 24, 30), l=(13, 30, -76, 0, 80), r=(-13, 30, -76, 0, 80)), dict(py=-62, lean=86), dict(py=-54, lean=26, clean=20, l=(14, 0, 24), r=(-16, 0, -22, -20, 40), L=(20, -40, 24, 40), R=(-20, -40, 24, 40)), feet='', hf='', tw=.5)
way('crossbody', 'body', dict(yaw=-60, py=-26, lean=10, clean=14, L=(20, -10, 30, 50), R=(-20, -10, 20, 50)), dict(yaw=-88, py=12, tilt=-50, lean=0, clean=-6, pz=62, L=(30, 40, 10, 20), R=(-34, 30, 16, 20), l=(14, 96, 40, -80, 30), r=(-6, 110, 0, -80, 40)), dict(py=-10, tilt=-50, pz=66), dict(yaw=-50, py=-52, tilt=6, lean=20, clean=16, l=(14, 0, 26), r=(-16, 0, -20, -40, 40), L=(24, -36, 20, 40), R=(-20, -40, 20, 40)), feet='', hf='', tw=.5)
CLOSE = dict(L=(-10, -4, 38, 70), R=(10, -8, 36, 70)); UP = dict(L=(18, 52, 6, 40), R=(-18, 52, 6, 40))      # shut behind the other; or both arms straight up with him on them
m = F.m
# ---- standing
m('A', 'Chop', 'knifeL', (10, 2, 12), 'H', 8, 880, 'BACK', (6, 0))
m('A A', 'And Again', 'knifeR', (12, 3, 14), 'H', 11, 870, 'BACK', (7, -2), 0, 20, (2, 12, 360))
m('A A A', 'For the Back Row', 'knifeR', (19, 3, 23), 'H', 18, 920, 'STAGGER', (8, -8), 1, 40, (4, 18, 410), w=dict(yaw=-60, cyaw=-40, py=-2, clean=-14, R=(20, 44, -4, 60, 20), L=(30, 20, 30, 40)), h=dict(py=-26, R=(-12, 0, 56, 30, -20)))
m('A A R', 'Out of Nowhere', 'dropkick', (19, 5, 28), 'M', 22, 1110, 'KNOCK', (0, -11), 2, 110, (6, 22, 490), F_HOPS)
m('A B', 'Boot to the Belt', 'frontR', (15, 3, 19), 'M', 14, 1240, 'BODY', (6, -5), 1, 20, (2, 14, 160), h=dict(r=(-2, 84, 86, 0, -10, 8)))
F.hold('A B A', 'Face First', [(0, 'lr', {}), (8, '', dict(L=(20, 10, 40, 60), R=(-20, 6, 40, 60), pz=10, py=-14)), (15, '!lr', dict(L=(-6, -4, 36, 80), R=(8, -14, 34, 70), pz=20, py=-20, clean=18, yaw=-10)), (28, '.lr', dict(yaw=-16, clean=-8, lean=-6, py=-4, L=(-8, 6, 30, 80), R=(-26, 40, 0, 40))), (36, 'l', dict(r=(-14, 30, 0, 0, 30), lean=-14, pz=16)), (44, '!lr', dict(yaw=-20, py=-62, lean=-26, clean=10, hlean=10, pz=16, L=(-4, -30, 30, 60), R=(-30, -34, -10, 30), l=(18, 0, 44, 8, -10, 14), r=(-16, 0, 26, -10, -10, 14))), (60, '.lr', dict(py=-62)), (78, '.lr', None)], 15, 1, dmg=22)
m('B', 'Show Them the Sole', 'bigboot', (15, 4, 20), 'H', 18, 1150, 'BACK', (7, -7), 1, 40)
m('B B', 'Heel on the Toes', 'stomp', (17, 4, 22), 'L', 13, 1140, 'LEG', (4, -11), 0, 5, (3, 16, 240))
m('B R', 'Swinging Door', 'lariat', (21, 4, 26), 'H', 24, 880, 'SPIN', (0, -9), 2, 60, (4, 21, 630))
m('R', 'Top of the Bill', 'twohammer', (25, 4, 28), 'M', 28, 1020, 'SLAM', (0, -6), 2, 30, (8, 25, 480), F_CHARGE, w=dict(L=(34, 44, -4, 30), R=(-34, 44, -4, 30), clean=-22))
# ---- toward
m('F A', 'Forearm', 'elbowR', (12, 3, 16), 'M', 14, 840, 'LEFT', (8, -3), 1, 20, (2, 14, 590))
m('F A A', 'Spin and Forearm', 'turnfist', (18, 4, 23), 'H', 19, 780, 'SPIN', (0, -9), 1, 40, (3, 17, 420))
m('F B', 'Knee to the Chest', 'kneeR', (16, 3, 20), 'M', 15, 860, 'BODY', (7, -7), 1, 20, (2, 16, 580))
m('F R', 'Across the Ropes', 'crossbody', (20, 6, 28), 'M', 26, 860, 'KNOCK', (0, -11), 2, 110, (8, 26, 1240), F_HOPS)
# ---- away
m('K A', 'Turn the Other Cheek', 'backL', (17, 3, 19), 'H', 16, 840, 'RIGHT', (8, -4), 1, 20, (7, 17, 510), F_EVADE, w=dict(lean=-18, clean=-14, pz=-16, L=(-30, 10, 10, 60, 60), R=(-40, 10, 0, 40)))
F.hold('K A A', 'Bow to the Balcony', [(0, 'lr', {}), (8, '', dict(L=(24, 0, 40, 60), R=(-24, 0, 40, 60), pz=10)), (15, '!lr', dict(CLOSE, pz=24, py=-28, clean=16, yaw=-6)), (24, '!lr', dict(py=-4, lean=-10, clean=-10, L=(-10, 10, 32, 80), R=(10, 8, 30, 80))), (34, '.lr', dict(lean=-24, clean=-24, py=-10, hlean=-20, L=(-6, 30, 24, 70), R=(6, 30, 24, 70))), (44, '!lr', dict(py=-46, lean=-58, clean=-30, hlean=-20, L=(4, 46, 10, 50), R=(-4, 46, 10, 50), l=(18, 0, 22, 8, 0, 20), r=(-18, 0, 6, -10, 0, 20))), (62, '.lr', dict(py=-46)), (78, '.lr', None)], 15, 1, dmg=25, fwd=(2, 14, 240))
m('K B', 'Leg Lariat', 'hopkick', (20, 4, 23), 'H', 19, 910, 'RIGHT', (7, -7), 1, 40, (6, 20, 650), F_HOPS, h=dict(yaw=60, tilt=-30, r=(20, 136, 78, 50, 0, 20)))
F.hold('K R', 'Wait for the Applause', [(0, 'lr', {}), (12, '.lr', dict(L=(46, 30, 6, 30), R=(-46, 30, 6, 30), clean=-14, py=-4, pz=-8, yaw=-6, cyaw=0)), (25, '!lr', dict(CLOSE, pz=26, py=-28, clean=18, lean=10, l=(17, 0, 34))), (33, '!lr', dict(UP, py=-2, lean=-4, clean=-8, pz=18)), (39, 'l', dict(yaw=-60, py=-4, r=(-4, 5, 4, -70, 20))), (44, '!lr', dict(yaw=-100, py=-34, lean=20, clean=24, r=(4, 0, 20, -110, 0), L=(-20, -20, 40, 40), R=(-10, -24, 46, 40))), (60, '.lr', dict(py=-32)), (78, '.lr', None)], 25, 1, dmg=30, reach=1080, fwd=(12, 26, 600), push=60, A=4, R=26)
# ---- low
m('D A', 'Low Chop', 'lowswipe', (13, 2, 15), 'M', 9, 1060, 'BODY', (4, -2))
m('D B', 'Sweep the Stage', 'turnsweep', (18, 4, 25), 'L', 15, 1100, 'LEG', (3, -13), 0, 10)
m('D B B', 'Kip Up', 'flipkick', (18, 4, 30), 'M', 18, 1120, 'LAUNCH', (0, -15), 1, 8, (2, 14, 180), F_HOPS, 360, 56)
m('D R', 'Curtain Goes Up', 'upR', (17, 3, 30), 'M', 20, 810, 'LAUNCH', (0, -12), 2, 8, (3, 17, 420), 0, 360, 68, w=dict(L=(6, -46, 10, 20), R=(-10, -50, 2, 20)), h=dict(L=(-6, 38, 30, 0, -40), yaw=8), f=dict(L=(-4, 54, 8)))
# ---- out of a jump
m('U A', 'Hammer from Above', 'hophammer', (24, 4, 23), 'M', 19, 1080, 'SLAM', (0, -5), 1, 10, (6, 22, 560), F_HOPS)
m('U B', 'Both Soles', 'dropkick', (21, 5, 28), 'M', 22, 1110, 'KNOCK', (0, -12), 1, 120, (5, 21, 770), F_HOPS)
m('U R', 'Third Rope', 'splash', (31, 6, 33), 'M', 28, 1080, 'SLAM', (0, -12), 2, 10, (8, 33, 1170), F_HOPS)
# ---- running
m('Z A', 'Clothes Line', 'lariat', (15, 5, 25), 'H', 21, 890, 'SPIN', (0, -6), 1, 50, (0, 15, 980), 0, 500)
m('Z B', 'Flying Boot', 'hopkick', (17, 6, 27), 'M', 21, 1200, 'KNOCK', (0, -11), 1, 110, (0, 20, 1050), F_HOPS)
m('Z R', 'Into the Seats', 'dive', (19, 9, 36), 'M', 29, 1130, 'KNOCK', (0, -16), 2, 120, (0, 25, 1280))
# ---- after a side step
m('S A', 'Side Chop', 'knifeR', (14, 3, 17), 'M', 15, 980, 'LEFT', (9, -3), 1, 15, (2, 14, 380))
m('S B', 'Step-Up Kick', 'highR', (18, 3, 22), 'H', 19, 890, 'LEFT', (8, -7), 1, 30)
m('S R', 'Cartwheel Elbow', 'cart', (23, 5, 27), 'M', 24, 1030, 'KNOCK', (0, -10), 2, 80, (4, 22, 450), F_HOMING, 1200)
# ---- 236, 214
m('236 R', 'Rocket', 'splash', (19, 8, 32), 'M', 31, 1070, 'KNOCK', (0, -13), 3, 130, (4, 26, 1450), F_HOPS, h=dict(py=-4, L=(8, 40, 30, 10), R=(-8, 40, 30, 10)))
F.hold('214 R', 'Double Bill', [(0, 'lr', {}), (12, '.lr', dict(L=(40, 10, 24, 50), R=(-40, 10, 24, 50), py=-24, pz=-8)), (23, '!lr', dict(CLOSE, pz=28, py=-32, clean=20, lean=12, yaw=-8, l=(17, 0, 36))), (31, '!lr', dict(py=-2, lean=-14, clean=-14, L=(-4, 26, 26, 70), R=(4, 26, 26, 70))), (38, '', dict(py=22, lean=-6, clean=-8, l=(12, 34, 20, 0, 30), r=(-12, 34, 6, 0, 40), pz=24)), (44, '!lr', dict(py=-60, lean=34, clean=36, hlean=10, L=(4, -44, 38, 50), R=(-4, -44, 38, 50), l=(20, 0, 38, 10, 0, 28), r=(-20, 0, -10, -30, 50, 14))), (62, '.lr', dict(py=-58)), (78, '.lr', None)], 23, 1, dmg=30, reach=1080, fwd=(8, 24, 760), pw=3, push=30, A=4, R=28)
F.throw('Over the Top', [(0, 'lr', {}), (8, '', dict(L=(24, 0, 42, 60), R=(-24, 0, 42, 60), pz=12)), (12, '!lr', dict(CLOSE, pz=24, py=-30, clean=18, yaw=-8)), (22, '!lr', dict(UP, py=-4, clean=-10, lean=-4, pz=16)), (30, '.lr', dict(py=0, clean=-14, cyaw=10)), (37, '.lr', dict(cyaw=-10, py=-6)), (44, '!lr', dict(yaw=-10, cyaw=0, py=-40, lean=26, clean=34, L=(14, -34, 46, 30), R=(-14, -34, 46, 30), l=(18, 0, 34, 10, 0, 20), r=(-19, 0, -20, -34, 40, 14))), (60, '.lr', dict(py=-38)), (78, '.lr', None)], 34)
SUPER = dict(steps=[(28, 9, 'STAGGER'), (42, 9, 'BACK'), (62, 10, 'LAUNCH', 80, 'A_LAUNCH'), (112, 42, 'SLAM', 10)], dist=900)
F.super('Grand Finale', [(0, '.lr', {}), (16, '.lr', dict(yaw=0, cyaw=0, py=-2, clean=-16, lean=-4, hlean=-16, L=(46, 34, 6, 20), R=(-46, 34, 6, 20))), (22, '.lr', dict(yaw=-46, cyaw=-34, py=-14, hlean=0, clean=0, R=(34, 14, 20, 80, 20), L=(20, 4, 34, 50))), (28, '!lr', dict(yaw=16, cyaw=30, py=-20, lean=10, clean=6, pz=18, R=(-16, 2, 56, 30, -20), L=(-10, 16, 22, 80, 20))), (35, '.lr', dict(cyaw=36, L=(-32, 14, 20, 80, 20), R=(-34, 0, 10, 50))), (42, '!lr', dict(yaw=-50, cyaw=-30, L=(16, 2, 56, 30, -20), R=(-30, -12, 0, 50))), (52, '.lr', dict(yaw=-20, cyaw=0, py=-48, clean=28, lean=14, L=(8, -44, 20, 30), R=(-8, -44, 20, 30))), (62, '!lr', dict(py=6, clean=-16, lean=-6, hlean=-14, L=(14, 52, 14, 20), R=(-14, 52, 14, 20))), (74, '.lr', dict(py=-46, clean=20, lean=10, hlean=-20, L=(20, -36, -20, 30), R=(-20, -36, -20, 30))), (88, '', dict(M.TU, py=66, lean=10, clean=-24, hlean=-10, L=(46, 24, 6, 20), R=(-46, 24, 6, 20), l=(13, 70, 0, 0, 60), r=(-13, 64, -20, 0, 60))), (100, '', dict(py=62, lean=70, pz=22, l=(13, 120, -60, 0, 80), r=(-13, 120, -60, 0, 80))), (112, '!', dict(py=-66, lean=86, clean=-8, pz=40, L=(44, 4, 24, 20), R=(-44, 4, 24, 20), l=(13, 22, -70, 0, 80), r=(-13, 22, -70, 0, 80))), (134, '.', dict(py=-68)), (152, 'lr', dict(yaw=-10, py=-52, lean=26, clean=20, l=(16, 0, 26, 8, 0, 14), r=(-17, 0, -18, -30, 40, 12), L=(20, -40, 24, 40), R=(-20, -40, 24, 40))), (170, '.lr', None)], 28, 2300, (8, 27, 1000), 'R')
F.row('tormo', globals())
