"""Bodur, by far the widest. Rhythm: nobody moves him; he walks up like a wall, lets a blow go against his belly, and then one open hand or the whole of him comes down. Armour in many moves, few of them quick."""
from blows import *
STYLE = 7; SHOW = 'bodur'
ALT = (80, 150, 30, 8, 1.0, .9)
NAME, TITLE, HEIGHT, ELEMENT, WALK, HEALTH, ID = 'BODUR', 'The man who stayed', 1.84, (.60, .42, .23), (20, 15), 220, 'BO'
TUNE = (1000, 1225, -1, 0, 0)      # heavy and light blows (thousandths), after a guard, wind-up, after a hit: desk/tune10.py
BASE = base(py=-30, yaw=-14, lean=12, clean=10, cyaw=-4, hlean=-10, L=(24, -12, 42, 50, -20), R=(-28, -18, 30, 50, -20), l=(32, 0, 16, 28, 0, 30), r=(-34, 0, -16, -38, 0, 30))
F = Fighter('BO', 'bodur', BASE, free=dict(R=(-34, -20, 14, 60, 0), L=(32, -18, 16, 60, 0), kick=dict(L=(38, -2, 16, 50), R=(-38, -2, 12, 50))), add=dict(py=-6))
F.force = .86
F.pose('IDLE', (0, '.lr', None), (30, '.lr', dict(py=-34, clean=13, px=5, tilt=-3, L=(26, -16, 40), R=(-28, -20, 32))), (60, '.lr', dict(py=-29, clean=7, px=0, tilt=0, L=(24, -8, 42), R=(-30, -14, 28))), (90, '.lr', dict(py=-34, clean=13, px=-5, tilt=3)), (120, '.lr', None), loop=1)
F.pose('WALK', (0, '.lr', None), (15, 'r', dict(px=-12, py=-24, tilt=8, ctilt=-5, l=(34, 11, 22, 26, 0, 24), L=(30, -6, 40))), (27, '!lr', dict(px=3, py=-38, tilt=0, ctilt=0, l=(32, 0, 24, 28, 0, 34), pz=4)), (43, 'l', dict(px=12, py=-24, tilt=-8, ctilt=5, r=(-36, 11, -10, -34, 10, 24), pz=2, R=(-32, -8, 34))), (55, '!lr', dict(px=0, py=-37, tilt=0, ctilt=0, r=(-34, 0, -16, -38, 0, 34), pz=0)), (66, '.lr', None), loop=1)
F.pose('WIN', (0, '.lr', None), (24, '.lr', dict(yaw=0, cyaw=0, py=-34, lean=10, clean=16, L=(26, -30, 28, 50), R=(-26, -30, 28, 50), l=(33, 0, 6, 34, 0, 30), r=(-34, 0, -6, -34, 0, 30))), (44, 'l', dict(px=16, py=-16, tilt=-12, r=(-46, 40, -4, -34, 10, 40), L=(34, -8, 20), R=(-34, -10, 16))), (56, '!lr', dict(px=0, py=-42, tilt=0, r=(-34, 0, -6, -34, 0, 34), clean=18)), (84, '.lr', dict(py=-14, lean=0, clean=-4, hlean=-10, L=(14, -34, 24, 70), R=(-14, -34, 24, 70))), (130, '.lr', dict(clean=-8, L=(12, -32, 26))))
F.pose('INTRO', (0, '.lr', dict(yaw=0, cyaw=0, py=-60, lean=6, clean=16, hlean=26, L=(26, -40, 20, 40), R=(-26, -40, 20, 40), l=(38, 0, 10, 40, 0, 40), r=(-38, 0, 0, -40, 0, 40))), (28, '.lr', dict(hlean=30)), (46, '.lr', dict(py=-26, clean=6, hlean=-6)), (60, 'r', dict(px=-12, l=(38, 24, 14, 30, 0, 34), tilt=10, py=-20)), (70, '!lr', dict(base=BASE, py=-42)), (90, '.lr', None))
F.pose('LOSE', (0, '.lr', None), (34, '.lr', dict(yaw=-6, cyaw=0, py=-56, lean=4, clean=20, hlean=20, L=(26, -36, 18, 40), R=(-26, -36, 18, 40), l=(36, 0, 18, 40, 0, 40), r=(-36, 0, 4, -40, 0, 40))), (60, '.lr', dict(py=-74, lean=-8, clean=26, hlean=36, l=(34, 2, 54, 30, -30, 30), r=(-34, 2, 48, -30, -30, 30), L=(20, -30, 30), R=(-20, -30, 30))))      # he sits down
CLIPS_FOR = dict(idle='BO_IDLE', walkf='BO_WALK', walkb='BO_WALK', win='BO_WIN', intro='BO_INTRO', lose='BO_LOSE')
# ---- his own ways: open hands from the hip, the belly, the whole weight sitting down
way('slabR', 'R', dict(yaw=-44, cyaw=-22, py=-36, lean=4, R=(-26, -26, -10, 50, -40), L=(20, -6, 34, 50), pz=-8), dict(yaw=24, cyaw=22, py=-32, lean=18, clean=10, R=(4, 0, 58, 20, -80), L=(26, -20, 6, 60), pz=24, l=(30, 0, 34, 20, 0, 30), r=(-30, 0, -24, -14, 34, 16)), dict(cyaw=28), feet='r', hf='lr')
way('slabL', 'L', dict(yaw=14, cyaw=20, py=-34, L=(26, -24, 0, 50, -40), R=(-20, -8, 32, 50)), dict(yaw=-40, cyaw=-22, py=-32, lean=16, clean=10, L=(-4, 0, 58, 20, -80), R=(-26, -20, 6, 60), pz=18, l=(30, 0, 30, 10, 0, 28)), dict(cyaw=-26))
way('swat', 'R', dict(yaw=-46, cyaw=-30, py=-30, R=(-54, 10, -8, 30, 0), L=(26, 0, 26, 60), lean=2), dict(yaw=26, cyaw=34, py=-32, lean=16, clean=12, R=(-4, -2, 56, 40, 0), L=(34, -10, -6, 50), pz=18, r=(-30, 0, -20, -8, 36, 16)), dict(cyaw=48, R=(30, -8, 44)), feet='r', hf='lr')
way('stampR', 'r', dict(yaw=-6, px=16, py=-14, tilt=-14, r=(-40, 66, 6, -20, 0, 44), l=(26, 0, 14, 20, 0, 14), L=(40, 0, 10, 50), R=(-36, 6, 10, 50), clean=6), dict(yaw=10, px=0, py=-42, tilt=0, r=(-12, 2, 66, -10, 0, 30), lean=18, clean=18, pz=22, L=(36, -10, 6, 50), R=(-34, -10, 6, 50)), dict(py=-46), feet='l', hf='lr')
way('sitdown', 'body', dict(M.TU, py=-4, lean=-10, clean=20, L=(40, 0, 20, 40), R=(-40, 0, 20, 40), l=(24, 44, 34, 20, 0, 24), r=(-24, 44, 24, -20, 0, 24)), dict(py=-70, lean=-14, clean=22, hlean=8, pz=36, L=(40, -20, 10, 40), R=(-40, -20, 10, 40), l=(30, 14, 88, 24, -20, 30), r=(-30, 14, 82, -24, -20, 30)), dict(py=-76), dict(py=-54, lean=24, clean=24, pz=10, l=(32, 0, 26, 28, 0, 34), r=(-34, 0, -10, -38, 20, 34), L=(26, -36, 30, 40), R=(-26, -36, 30, 40)), feet='', hf='', tw=.56)
CLOSE = dict(L=(-8, -10, 40, 70), R=(8, -14, 38, 70))
m = F.m
# ---- standing
m('A', 'Open Hand', 'slabL', (12, 2, 13), 'H', 9, 1080, 'BACK', (6, 0), 0, 25)
m('A A', 'Other Hand', 'slabR', (14, 3, 16), 'H', 13, 1100, 'BACK', (7, -2), 0, 30, (2, 14, 200))
m('A A A', 'Both Hands', 'push', (19, 4, 24), 'M', 18, 1120, 'KNOCK', (0, -9), 1, 120, (4, 19, 340), F_ARMOUR, w=dict(py=-40, L=(16, -20, 10), R=(-16, -20, 10)), h=dict(l=(31, 0, 36, 20, 0, 26), r=(-32, 0, -22, -30, 40, 16)))
m('A A R', 'Shut the Gate', 'clap', (22, 4, 27), 'M', 24, 1080, 'CRUMPLE', (0, -9), 2, 10, (4, 21, 320), h=dict(l=(31, 0, 32, 20, 0, 26), r=(-32, 0, -22, -30, 30, 16)))
m('A B', 'Heavy Knee', 'kneeR', (17, 3, 20), 'M', 16, 760, 'BODY', (6, -7), 1, 20, (2, 16, 440))
m('B', 'Foot of the Hill', 'stampR', (19, 4, 22), 'L', 16, 900, 'LEG', (4, -11), 1, 10)
m('B B', 'It Shakes', 'stampR', (22, 4, 26), 'M', 20, 1500, 'STAGGER', (6, -9), 2, 20, (0, 0, 0), F_RING, 700)
m('B R', 'Belly First', 'belly', (20, 5, 25), 'M', 23, 760, 'KNOCK', (0, -8), 2, 140, (4, 22, 680), F_ARMOUR, w=dict(l=(32, 0, 18, 28), r=(-34, 0, -20, -38)), h=dict(l=(30, 0, 50, 24), r=(-32, 0, 0, -30, 30)))
m('R', 'Sledge', 'twohammer', (28, 4, 30), 'M', 32, 1030, 'SLAM', (0, -5), 2, 30, (8, 27, 430), F_CHARGE, h=dict(l=(32, 0, 34, 24, 0, 34), r=(-34, 0, -18, -30, 36, 26)))
# ---- toward: the wall comes nearer
m('F A', 'Swat', 'swat', (17, 3, 19), 'M', 17, 1140, 'LEFT', (8, -3), 1, 40, (3, 17, 320), F_ARMOUR)
F.hold('F A A', 'Hug the Mountain', [(0, 'lr', {}), (8, '.', dict(L=(50, 0, 24, 50), R=(-50, 0, 24, 50), py=-28, yaw=-6, cyaw=0)), (15, '!lr', dict(CLOSE, pz=22, py=-34, clean=14, yaw=-4)), (24, '!lr', dict(py=-14, lean=-10, clean=-8, hlean=16, L=(-13, 0, 30, 80), R=(13, -4, 28, 80))), (30, '.lr', dict(py=-18, L=(-8, 0, 34, 80), R=(8, -4, 32, 80))), (36, '!lr', dict(py=-12, clean=-14, L=(-15, 2, 26, 80), R=(15, -2, 25, 80))), (44, '!lr', dict(py=-62, lean=36, clean=34, hlean=10, pz=30, L=(4, -40, 38, 50), R=(-4, -40, 38, 50), l=(34, 0, 38, 24, 0, 34), r=(-34, 0, -10, -36, 40, 24))), (62, '.lr', dict(py=-62)), (78, '.lr', None)], 15, 1, dmg=27)
m('F B', 'Hip like a Door', 'shoulder', (18, 5, 25), 'M', 19, 920, 'BACK', (8, -6), 1, 110, (3, 21, 740), 0, w=dict(l=(30, 0, 18), py=-42), h=dict(l=(30, 0, 48, -10, 0, 20), r=(-28, 0, -16, -40, 40)))
m('F R', 'Landslide', 'push', (25, 7, 32), 'M', 27, 1140, 'KNOCK', (0, -10), 2, 150, (4, 29, 1000), 0, w=dict(py=-50, lean=20, clean=20), h=dict(py=-34, lean=26, l=(30, 0, 40, 20, 0, 26), r=(-30, 0, -26, -30, 50)))
# ---- away: hit me
m('K A', 'Is That All', 'swat', (20, 3, 20), 'H', 20, 1110, 'SPIN', (0, -7), 1, 40, (6, 20, 300), F_ARMOUR, w=dict(lean=-8, clean=-10, pz=-14))
m('K B', 'Push the Boat Out', 'pushL', (18, 4, 22), 'M', 18, 980, 'KNOCK', (0, -8), 1, 120)
F.hold('K R', 'Lift the Cart', [(0, 'lr', {}), (13, '.lr', dict(L=(40, -20, 24, 50), R=(-40, -20, 24, 50), py=-48, pz=-8, lean=16, clean=20)), (26, '!lr', dict(CLOSE, pz=26, py=-46, clean=22, yaw=-6, l=(32, 0, 34, 24, 0, 34))), (34, '!lr', dict(py=-6, lean=-6, clean=-8, L=(18, 50, 8, 40), R=(-18, 50, 8, 40), pz=16)), (39, '.lr', dict(py=-8, clean=-14)), (44, '!lr', dict(py=-44, lean=22, clean=30, L=(14, -20, 52, 30), R=(-14, -20, 52, 30), pz=28)), (60, '.lr', dict(py=-44)), (78, '.lr', None)], 26, 2, dmg=32, reach=1060, fwd=(12, 27, 520), flags=F_ARMOUR, push=130, A=5, R=28)
# ---- low
m('D A', 'Dig', 'lowjab', (13, 2, 14), 'M', 9, 1040, 'BODY', (4, -2), h=dict(L=(-4, 0, 56, 20, -70)))
m('D B', 'Furrow', 'sweep', (19, 4, 23), 'L', 15, 1180, 'LEG', (3, -12), 0, 20)
m('D B B', 'Sit on It', 'sitdown', (22, 5, 30), 'M', 22, 840, 'SLAM', (0, -13), 2, 10, (4, 22, 670), F_HOPS)
m('D R', 'Break the Sod', 'upR', (19, 4, 32), 'M', 23, 790, 'LAUNCH', (0, -12), 2, 8, (3, 19, 460), 0, 360, 66, w=dict(L=(6, -46, 10, 20), R=(-10, -50, 2, 20), py=-54, yaw=-30), h=dict(L=(-6, 38, 32, 0, -40), yaw=6, py=-6), f=dict(L=(-4, 54, 8)))
# ---- out of a jump: he hardly leaves the ground, the ground minds it
m('U A', 'Boulder', 'hophammer', (27, 4, 25), 'M', 22, 1080, 'SLAM', (0, -5), 1, 10, (6, 25, 440), F_HOPS)
m('U B', 'Seat Taken', 'sitdown', (25, 5, 28), 'M', 23, 840, 'SLAM', (0, -8), 1, 10, (6, 26, 940), F_HOPS)
m('U R', 'The Ground Gives', 'hopstomp', (30, 5, 32), 'M', 28, 1700, 'LAUNCH', (0, -10), 2, 10, (6, 28, 380), F_HOPS | F_RING, 1000, 46, h=dict(l=(32, 0, 20, 28, 0, 36), r=(-34, 0, -4, -34, 0, 36), py=-54))
# ---- running: nobody stops him, he neither
m('Z A', 'Rolling Stone', 'lariat', (17, 5, 27), 'M', 23, 1060, 'SPIN', (0, -8), 1, 70, (0, 17, 710), F_ARMOUR, 500)
m('Z B', 'Barge', 'shoulder', (17, 8, 31), 'M', 26, 870, 'KNOCK', (0, -13), 1, 150, (0, 24, 1200), F_ARMOUR, w=dict(py=-46), h=dict(py=-40, l=(28, 0, 48, -10, 0, 20), r=(-26, 0, -14, -40, 50)))
m('Z R', 'Avalanche of One', 'belly', (20, 9, 36), 'M', 32, 800, 'KNOCK', (0, -16), 2, 170, (0, 27, 1510), F_ARMOUR)
# ---- after a side step
m('S A', 'Side Slab', 'slabL', (15, 3, 18), 'M', 17, 1120, 'LEFT', (9, -3), 1, 40, (2, 15, 280))
m('S B', 'Hip Check', 'belly', (17, 5, 22), 'M', 19, 780, 'KNOCK', (0, -8), 1, 110, (3, 20, 620), w=dict(yaw=-50), h=dict(yaw=-66, cyaw=10, tilt=-12))
m('S R', 'Turn of the Millstone', 'turnhammer', (24, 6, 29), 'M', 28, 810, 'KNOCK', (0, -10), 2, 90, (4, 23, 440), F_HOMING, 1300)
# ---- 236, 214
m('236 R', 'Moving House', 'push', (26, 8, 34), 'M', 32, 1180, 'KNOCK', (0, -11), 3, 170, (4, 31, 1240), F_ARMOUR, w=dict(py=-54, lean=24, clean=22, pz=-12), h=dict(l=(30, 0, 42, 20, 0, 26), r=(-30, 0, -28, -30, 50)))
m('214 R', 'Fault Line', 'stampR', (30, 6, 32), 'M', 24, 3000, 'LAUNCH', (0, -14), 3, 10, (0, 0, 0), F_FAR, 420, 44)
F.throw('Carry Him Home', [(0, 'lr', {}), (8, '', dict(L=(30, -10, 42, 60), R=(-30, -10, 42, 60), pz=12)), (12, '!lr', dict(CLOSE, pz=26, py=-42, clean=18, yaw=-6)), (22, '.lr', dict(py=-12, lean=-8, clean=-10, L=(-6, 20, 28, 70), R=(6, 20, 28, 70))), (30, 'r', dict(px=-10, tilt=8, l=(34, 9, 20, 26, 0, 24))), (36, '!lr', dict(px=0, tilt=0, py=-26, l=(32, 0, 34, 24, 0, 30))), (44, '!', dict(py=-72, lean=20, clean=30, hlean=8, pz=40, L=(6, -30, 44, 50), R=(-6, -30, 44, 50), l=(36, 0, 48, 30, 0, 40), r=(-34, 0, 0, -40, 60, 30))), (62, '.lr', dict(py=-72)), (78, '.lr', None)], 38)
SUPER = dict(steps=[(30, 12, 'STAGGER'), (52, 10, 'BACK'), (76, 12, 'LAUNCH', 90, 'A_LAUNCH'), (112, 40, 'SLAM', 6)], dist=860)
F.super('The Hill Comes Down', [(0, '.lr', {}), (12, 'l', dict(yaw=0, cyaw=0, px=16, py=-12, tilt=-14, r=(-46, 60, 0, -30, 0, 44), L=(44, 6, 6, 50), R=(-44, 6, 6, 50), clean=0)), (20, '!lr', dict(px=0, py=-46, tilt=0, r=(-34, 0, -10, -34, 0, 34), clean=18, lean=10)), (30, '!lr', dict(yaw=-8, py=-30, lean=20, clean=8, pz=26, L=(-2, 2, 58, 20, -80), R=(2, 2, 58, 20, -80), l=(31, 0, 40, 20, 0, 26), r=(-32, 0, -22, -30, 40, 16))), (41, '.lr', dict(py=-42, pz=0, lean=14, clean=22, L=(34, -20, 0, 50), R=(-34, -20, 0, 50))), (52, '!lr', dict(yaw=-6, lean=-14, clean=-12, py=-14, pz=44, L=(42, -8, -14, 50), R=(-42, -8, -14, 50), l=(30, 0, 52, 24), r=(-32, 0, 4, -30, 30))), (64, '.lr', dict(py=-56, pz=20, lean=20, clean=28, L=(10, -48, 24, 30), R=(-10, -48, 24, 30), r=(-34, 0, -8, -36, 0, 30))), (76, '!lr', dict(py=0, lean=-8, clean=-16, hlean=-16, L=(16, 52, 14, 20), R=(-16, 52, 14, 20))), (87, '.lr', dict(py=-50, clean=20, lean=12, hlean=-20, L=(30, -30, -20, 40), R=(-30, -30, -20, 40))), (99, '', dict(py=54, lean=-6, clean=14, pz=30, L=(46, 20, 6, 30), R=(-46, 20, 6, 30), l=(26, 90, 50, 20, 0, 24), r=(-26, 90, 36, -20, 0, 24))), (112, '!', dict(py=-74, lean=-12, clean=22, hlean=8, pz=50, L=(42, -16, 10, 40), R=(-42, -16, 10, 40), l=(32, 10, 100, 24, -20, 30), r=(-32, 10, 96, -24, -20, 30))), (138, '.', dict(py=-76)), (156, 'lr', dict(py=-54, lean=24, clean=24, pz=10, l=(32, 0, 30, 28, 0, 34), r=(-34, 0, -10, -38, 20, 34), L=(26, -34, 30, 40), R=(-26, -34, 30, 40))), (170, '.lr', None)], 30, 2200, (14, 30, 900), 'both')
F.row('bodur', globals())
