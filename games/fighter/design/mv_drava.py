"""Drava, soldier of a war that is over. Rhythm: drill. The bare hand and the boots keep the other busy in even beats; the arm of iron needs a moment, is lifted from the shoulder and the whole body goes with it, and steam comes out of it afterwards. Written with the left foot in front and mirrored: the arm called left here is the iron one."""
from blows import *
STYLE = 10; SHOW = 'drava'
ALT = (55, 100, 30, 218, .8, .9)
NAME, TITLE, HEIGHT, ELEMENT, WALK, HEALTH, ID = 'DRAVA', 'The last one of her company', 1.90, (.90, .45, .25), (24, 19), 230, 'DR'
TUNE = (1000, 820, 1, 0, 0)
BASE = base(py=-3, yaw=-44, lean=-2, clean=-3, cyaw=10, tilt=5, hlean=5, L=(16, -40, 42, 30, 20), R=(14, -42, -12, 30, 0), l=(13, 0, 19, 8, 0, 6), r=(-12, 0, -18, -40, 0, 6))      # drawn up straight, the bare hand behind her back, the iron one hanging in front like a weight on a chain
F = Fighter('DR', 'drava', BASE, free=dict(L=(14, -34, 24, 40, 0), R=(-14, -6, 20, 50, -40), kick=dict(L=(20, -34, 10, 30), R=(-22, 0, 20, 50))), mir=True)
F.force = .90
# she stands at ease and the arm hangs; now and then it twitches and she holds it still with the other hand
F.pose('IDLE', (0, '.lr', None), (30, ".lr", dict(py=-7, tilt=7, L=(16, -43, 41))), (52, '.lr', dict(py=-5, tilt=4)), (60, '.lr', dict(L=(14, -26, 46, 40, 30), hlean=16, tilt=2)), (67, '.lr', dict(L=(16, -45, 38, 20, 0), py=-9, tilt=9)), (90, '.lr', dict(hlean=0, py=-5, tilt=5)), (112, '.lr', None), loop=1)
F.pose('WALK', (0, '.lr', None), (10, 'r', dict(py=-2, tilt=1, l=(11, 30, 26, 8, 10, 26), L=(10, -40, 20))), (17, '!lr', dict(py=-11, tilt=9, l=(11, 0, 25, 8, 0, 8), pz=4, L=(10, -48, 34))), (27, 'l', dict(py=-4, tilt=4, r=(-11, 14, 4, -30, 24, 20), pz=2, L=(10, -46, 24))), (36, '!lr', dict(base=BASE, py=-10)), (48, '.lr', None), loop=1)
F.pose('WIN', (0, '.lr', None), (22, '.lr', dict(yaw=0, cyaw=0, py=-4, lean=0, clean=-2, tilt=0, R=(-14, -46, 4, 20, 0), L=(18, -50, 6, 20, 0), l=(9, 0, 0, 14, 0), r=(-9, 0, 0, -14, 0))), (44, '.lr', dict(L=(10, -30, 34, 50, 0), R=(6, -24, 36, 60, -40), hlean=20, clean=8)), (74, '.lr', dict(R=(12, -14, 34, 60, -40))), (92, '.lr', dict(R=(-14, -46, 4, 20, 0), L=(18, -50, 6, 20, 0), hlean=-6, clean=-4)), (130, '.lr', dict(hlean=4)))
F.pose('INTRO', (0, '.lr', dict(yaw=0, cyaw=0, py=-3, lean=0, clean=0, tilt=0, R=(-12, -48, 2, 16, 0), L=(18, -52, 4, 16, 0), l=(8, 0, 2, 14, 0), r=(-8, 0, 2, -14, 0))), (24, '.lr', dict(L=(30, -10, 30, 50, 0), clean=4)), (34, '!lr', dict(L=(24, -2, 40, 30, 0))), (50, '.lr', dict(L=(18, -50, 10, 20, 0))), (62, 'l', dict(r=(-14, 5, -8, -30, 10), py=-6)), (72, '!lr', dict(base=BASE, py=-14)), (86, '.lr', None))
F.pose('LOSE', (0, '.lr', None), (26, '.lr', dict(yaw=-6, cyaw=0, py=-30, clean=20, tilt=10, L=(18, -56, 14, 16, 0), hlean=16)), (54, '.', dict(py=-54, lean=14, clean=26, tilt=14, L=(20, -52, 16, 16, 0), R=(8, -10, 30, 60, -40), l=(14, 0, 20, 20, 0, 20), r=(-14, 0, -24, -16, 60, 10), hlean=34)))      # the arm has gone cold and pulls her down
G_ = dict(yaw=-50, py=-14, clean=10, tilt=0, L=(-10, 6, 26, 60, 60), R=(-4, -4, 24, 60, 0), hlean=10, l=(12, 0, 20, 4, 0, 10), r=(-13, 0, -22, -34, 0, 10)); F.pose('GUARD', (0, '.lr', G_), (30, '.lr', dict(py=-16)), (60, '.lr', dict(G_)), loop=1)      # behind the forearm of iron
CLIPS_FOR = dict(idle='DR_IDLE', walkf='DR_WALK', walkb='DR_WALK', win='DR_WIN', intro='DR_INTRO', lose='DR_LOSE', guard='DR_GUARD')
# ---- her own ways: the iron arm is swung from the shoulder like a hammer on a beam, or shot straight out like a piston
way('piston', 'L', dict(yaw=30, cyaw=18, py=-22, lean=-6, clean=2, pz=-10, L=(14, -14, -14, 50, 20), R=(-8, 4, 36)), dict(yaw=-62, cyaw=-22, py=-24, lean=18, clean=8, pz=32, L=(-6, 0, 66, 0, 20), R=(-26, -14, 0), l=(13, 0, 48, 0, 0, 12), r=(-14, 0, -30, -20, 46)), dict(pz=34), feet='r', hf='lr')
way('beam', 'L', dict(yaw=34, cyaw=26, py=-14, lean=0, tilt=-6, L=(52, 8, -10, 20, 0), R=(-10, 2, 34)), dict(yaw=-58, cyaw=-36, py=-24, lean=14, clean=8, tilt=6, L=(-2, 6, 60, 20, 0), R=(-34, -8, -10), pz=20, l=(13, 0, 34, -6, 0, 12), r=(-14, 0, -24, -10, 44)), dict(cyaw=-54, L=(-38, 0, 44)), feet='r', hf='lr')
way('dropbeam', 'L', dict(yaw=10, cyaw=10, py=-4, clean=-16, lean=-6, L=(18, 56, -4, 20, 0), R=(-10, 6, 34), pz=-6), dict(yaw=-34, cyaw=-14, py=-38, lean=30, clean=26, L=(-2, -28, 52, 20, 0), R=(-26, -20, -4), pz=22, l=(13, 0, 40, 4, 0, 26), r=(-14, 0, -22, -24, 46, 14)), dict(L=(-4, -44, 44), py=-42), feet='r', hf='lr')
way('jackup', 'L', dict(yaw=26, cyaw=16, py=-44, lean=20, clean=20, L=(16, -56, 0, 16, 0), R=(-10, 0, 34)), dict(yaw=-44, cyaw=-20, py=-4, lean=-6, clean=-12, L=(-2, 40, 42, 10, 0), R=(-26, -20, -6), pz=22, l=(13, 0, 34, 0, 10, 8), r=(-14, 0, -18, -20, 50)), dict(L=(-4, 58, 14)), feet='r', hf='lr')
CLOSE = dict(L=(-6, -8, 40, 70), R=(8, -6, 38, 70))
m = F.m
# ---- standing: one, two
m('A', 'Eyes Front', 'cross', (10, 2, 12), 'H', 8, 1070, 'BACK', (7, 0), 0, 0, (2, 10, 140))
m('A A', 'Present', 'spearL', (13, 3, 16), 'H', 12, 960, 'BACK', (7, -2), 0, 30, (2, 13, 340))
m('A A A', 'Fall Out', 'beam', (18, 3, 25), 'H', 19, 890, 'SPIN', (0, -9), 1, 50, (4, 18, 400))
m('A A R', 'Full Pressure', 'piston', (20, 3, 27), 'M', 24, 1010, 'KNOCK', (0, -10), 2, 120, (4, 20, 450))
m('A B', 'Boot', 'frontR', (15, 3, 19), 'M', 14, 1240, 'BODY', (6, -5), 1, 30, (2, 14, 160))
m('B', 'Clear the Way', 'frontR', (16, 3, 20), 'M', 16, 1210, 'BACK', (7, -6), 1, 70)
m('B B', 'Heel Down', 'axeR', (18, 4, 24), 'M', 18, 1180, 'SLAM', (0, -8), 1, 10, (3, 18, 260))
m('B A', 'Rivet', 'dropbeam', (19, 3, 25), 'M', 21, 1080, 'CRUMPLE', (0, -9), 1, 10, (3, 18, 240))
m('R', 'The Whole Arm', 'dropbeam', (27, 4, 29), 'M', 31, 1140, 'SLAM', (0, -6), 2, 20, (8, 27, 380), F_CHARGE, w=dict(yaw=30, L=(20, 58, -14, 20, 0), py=0), h=dict(py=-46))
# ---- toward
m('F A', 'Forward March', 'piston', (16, 3, 19), 'M', 17, 1010, 'BACK', (8, -3), 1, 60, (3, 16, 490), h=dict(pz=24))
m('F A A', 'Elbow Joint', 'elbowR', (14, 3, 20), 'H', 16, 1060, 'LEFT', (0, -7), 1, 20, (2, 13, 220))
m('F B', 'Knee Plate', 'kneeR', (16, 3, 20), 'M', 16, 880, 'BODY', (7, -7), 1, 20, (2, 16, 540))
m('F R', 'Battering Ram', 'shoulder', (22, 6, 29), 'M', 27, 950, 'KNOCK', (0, -11), 2, 130, (4, 26, 1150), F_ARMOUR)
# ---- away: behind the iron
m('K A', 'Shield Arm', 'beam', (20, 3, 20), 'H', 19, 910, 'RIGHT', (8, -4), 1, 40, (5, 20, 420), F_ARMOUR, w=dict(L=(10, 16, 30, 70, 40), pz=-12, clean=16))
m('K B', 'Kick the Gate', 'pushL', (17, 4, 21), 'M', 17, 1150, 'KNOCK', (0, -8), 1, 110)
F.hold('K R', 'Requisitioned', [(0, 'lr', {}), (12, '.lr', dict(L=(26, 4, 24, 50, 0), R=(-20, -8, 24), py=-20, pz=-8)), (25, '!lr', dict(yaw=-40, py=-14, lean=12, clean=4, pz=24, L=(-2, 8, 56, 30, 0), R=(-20, -20, 6))), (34, '!lr', dict(yaw=-30, py=-2, lean=-6, clean=-10, L=(10, 48, 24, 20, 0), pz=16)), (39, '.lr', dict(yaw=-20, cyaw=10)), (44, '!lr', dict(yaw=-50, cyaw=-10, py=-50, lean=32, clean=30, L=(2, -44, 42, 20, 0), R=(-24, -20, 0), pz=26, l=(14, 0, 40, 6, 0, 26), r=(-15, 0, -18, -26, 50, 14))), (60, '.lr', dict(py=-48)), (78, '.lr', None)], 25, 1, dmg=29, reach=1080, fwd=(12, 26, 560), flags=F_ARMOUR, push=30, A=4, R=27)
# ---- low
m('D A', 'Keep Your Head Down', 'lowjab', (12, 2, 13), 'M', 8, 930, 'BODY', (5, -2))
m('D B', 'Mine', 'sweep', (17, 4, 22), 'L', 14, 1220, 'LEG', (3, -12), 0, 10)
m('D B A', 'Jack', 'jackup', (17, 3, 26), 'M', 18, 1080, 'LAUNCH', (0, -13), 1, 8, (3, 17, 240), 0, 360, 58)
m('D R', 'Boiler Bursts', 'jackup', (18, 3, 31), 'M', 22, 1100, 'LAUNCH', (0, -12), 2, 8, (3, 18, 300), 0, 360, 67)
# ---- out of a jump
m('U A', 'Anvil', 'hophammer', (26, 4, 25), 'M', 21, 1080, 'SLAM', (0, -5), 1, 10, (6, 24, 480), F_HOPS)
m('U B', 'Over the Wire', 'hopkick', (21, 5, 25), 'M', 19, 1180, 'KNOCK', (0, -10), 1, 90, (5, 21, 610), F_HOPS)
m('U R', 'Pile Driver', 'hophammer', (29, 4, 31), 'M', 28, 1240, 'LAUNCH', (0, -11), 2, 10, (6, 27, 420), F_HOPS | F_RING, 900, 44, h=dict(py=-50))
# ---- running
m('Z A', 'Charge', 'piston', (16, 5, 26), 'M', 22, 1000, 'KNOCK', (0, -9), 1, 110, (0, 17, 980), F_ARMOUR)
m('Z B', 'Breach', 'flyside', (17, 6, 27), 'M', 21, 1160, 'KNOCK', (0, -11), 1, 120, (0, 20, 1100), F_HOPS)
m('Z R', 'Across the Wire Field', 'shoulder', (19, 9, 34), 'M', 30, 890, 'KNOCK', (0, -15), 2, 150, (0, 26, 1440), F_ARMOUR)
# ---- after a side step
m('S A', 'Flank', 'palmR', (13, 3, 17), 'H', 14, 1020, 'LEFT', (9, -3), 1, 15, (2, 13, 370))
m('S B', 'Side Door', 'sideL', (17, 3, 22), 'M', 18, 1170, 'BODY', (8, -6), 1, 50)
m('S R', 'Turret', 'turnhammer', (23, 5, 28), 'M', 26, 980, 'KNOCK', (0, -10), 2, 90, (4, 22, 440), F_HOMING, 1250)
# ---- 236, 214
m('236 R', 'Live Round', 'piston', (22, 7, 32), 'M', 33, 1010, 'KNOCK', (0, -12), 3, 170, (4, 28, 1200), 0, w=dict(yaw=36, pz=-16))
m('214 R', 'Steam Vent', 'dropbeam', (28, 6, 31), 'M', 24, 2800, 'LAUNCH', (0, -14), 3, 10, (0, 0, 0), F_FAR, 420, 46)
F.throw('Honourable Discharge', [(0, 'lr', {}), (8, '', dict(L=(24, 4, 42, 50, 0), R=(-18, 0, 38, 60, 0), pz=12)), (12, '!lr', dict(CLOSE, pz=24, py=-24, clean=16, yaw=-20)), (22, '.lr', dict(py=-6, lean=-6, clean=-8, L=(4, 30, 34, 40, 0), R=(-20, -20, 14))), (34, '.lr', dict(yaw=10, cyaw=14, L=(20, 30, 14, 50, 0), pz=10)), (44, '!lr', dict(yaw=-50, cyaw=-18, py=-24, lean=20, clean=14, L=(0, -6, 64, 10, 0), R=(-28, -14, -4), pz=30, l=(13, 0, 42, 0, 0, 14), r=(-14, 0, -26, -22, 48))), (60, '.lr', dict(py=-22)), (78, '.lr', None)], 34)
SUPER = dict(steps=[(28, 10, 'STAGGER'), (44, 10, 'BODY'), (58, 10, 'LEFT'), (112, 42, 'LAUNCH')], dist=820)
F.super('Last Order', [(0, '.lr', {}), (18, '.lr', dict(yaw=0, cyaw=0, py=-12, lean=0, clean=4, hlean=10, L=(24, 0, 34, 60, 0), R=(-6, -10, 34, 60, -40))), (28, '!lr', dict(yaw=-62, cyaw=-22, py=-24, lean=18, clean=8, pz=26, L=(-6, 0, 64, 0, 20), R=(-26, -14, 0), l=(13, 0, 44, 0, 0, 12), r=(-14, 0, -28, -20, 46))), (36, '.lr', dict(yaw=-50, cyaw=-10, L=(8, -14, 6, 50, 20), R=(-20, -20, 0))), (44, '!lr', dict(yaw=14, cyaw=22, R=(8, -16, 54, 40, -20), L=(26, -20, -4))), (52, '.lr', dict(yaw=34, cyaw=26, L=(52, 8, -10, 20, 0), R=(-10, 0, 30))), (58, '!lr', dict(yaw=-58, cyaw=-36, L=(-2, 8, 60, 20, 0), R=(-34, -8, -10))), (70, '.lr', dict(yaw=36, cyaw=24, py=-34, lean=4, clean=14, pz=0, L=(18, -20, -26, 50, 20), R=(-4, -8, 40, 60, -40))), (90, '.lr', dict(py=-40, clean=20)), (104, '.lr', dict(py=-44, L=(18, -20, -34, 50, 20))), (112, '!lr', dict(yaw=-66, cyaw=-26, py=-26, lean=22, clean=8, pz=40, L=(-6, 2, 68, 0, 20), R=(-30, -16, -10), l=(13, 0, 58, 0, 0, 14), r=(-14, 0, -30, -20, 50))), (130, '.lr', dict(pz=32, L=(-4, -4, 62))), (144, '!lr', dict(base=BASE, yaw=-20, cyaw=4, py=-3, clean=-4, tilt=2, L=(16, -52, 6, 16, 0), R=(4, 12, 20, 80, -60))), (160, '.lr', dict()), (170, '.lr', None)], 28, 2300, (8, 27, 1000), 'L')
F.row('drava', globals())
