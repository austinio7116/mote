"""Lin, the last pupil of a school that has closed. Rhythm: stillness on one leg, then three things at once, then stillness again. The lifted leg is always ready, so her kicks have hardly any wind-up; the sleeves fly after the hands and hide them. Light and quick, breaks easily, always comes to rest on one foot."""
from blows import *
STYLE = 12; SHOW = 'lin'
ALT = (325, 352, 40, 204, .30, 1.12)
NAME, TITLE, HEIGHT, ELEMENT, WALK, HEALTH, ID = 'LIN', 'The last pupil', 1.66, (.95, .45, .65), (27, 23), 212, 'LI'
TUNE = (1000, 1135, 0, 0, 0)
BASE = base(py=1, yaw=-30, lean=-2, clean=-2, hlean=6, L=(40, 30, 26, 40, 0), R=(-46, 34, 0, 40, 0), l=(4, 52, 26, 0, 40, 10), r=(-3, 0, 0, -30, 0, 0))      # the crane: one leg, both wings
F = Fighter('LI', 'lin', BASE, free=dict(L=(34, 14, 10, 40, 0), R=(-40, 20, -8, 40, 0), kick=dict(L=(42, 20, 6, 30, 0), R=(-44, 24, -10, 30, 0))))
F.force = 1.0
F.pose('IDLE', (0, '.r', None), (34, '.r', dict(L=(44, 20, 24, 40, 0), R=(-48, 24, -2, 40, 0), py=-3)), (64, '.r', dict(L=(38, 36, 24, 40, 0), R=(-44, 40, 0, 40, 0), py=2)), (84, '.r', dict(hyaw=8, hlean=2)), (90, '.r', dict(hyaw=-8)), (118, '.r', None), loop=1)
F.pose('WALK', (0, 'r', None), (9, 'r', dict(l=(4, 40, 40, 0, 0, 6), pz=6, L=(44, 14, 20, 40, 0), R=(-48, 20, -4, 40, 0))), (17, '!lr', dict(l=(3, 0, 30, -10, 0, 0), r=(-3, 0, 0, -30, 14, 0), pz=16, py=-8, L=(46, 4, 16, 30, 0), R=(-48, 8, -6, 30, 0))), (26, 'l', dict(r=(-5, 46, 24, -10, 40, 10), l=(3, 0, 22, -10, 0, 0), pz=22, py=1, L=(40, 34, 20, 40, 0), R=(-44, 38, 4, 40, 0))), (37, 'l', dict(r=(-5, 30, 18, -20, 20, 6), pz=18)), (45, '!r', dict(base=BASE, py=-6, l=(4, 20, 20, 0, 30, 10))), (52, 'r', None), loop=1)
F.pose('WIN', (0, '.r', None), (20, '.r', dict(L=(44, 44, 10, 20, 0), R=(-46, 46, 0, 20, 0), hlean=-8)), (48, '.r', dict(L=(-4, 2, 26, 70, 40), R=(-34, -6, -10, 40, 0), hlean=26, hyaw=-20, py=-4)), (84, '.r', dict()), (108, '.r', dict(L=(40, 30, 22, 40, 0), R=(-44, 34, 0, 40, 0), hlean=0, hyaw=0)), (136, '.r', dict(L=(8, -6, 34, 70, 40), R=(-8, -6, 34, 70, -40), clean=16, hlean=16)))      # head under the wing, like a bird asleep; then she bows, still on one leg
F.pose('INTRO', (0, '.lr', dict(yaw=-10, cyaw=0, py=0, lean=0, clean=14, l=(5, 0, 4, 10, 0), r=(-5, 0, 0, -10, 0), L=(8, -8, 32, 70, 40), R=(-8, -8, 32, 70, -40), hlean=18)), (28, '.lr', dict()), (48, '.lr', dict(L=(40, -20, 10, 20, 0), R=(-40, -20, 4, 20, 0), clean=0, hlean=0)), (64, 'r', dict(l=(5, 30, 14, 10, 40, 10), L=(46, 24, 10, 30, 0), R=(-48, 26, 0, 30, 0))), (76, '.r', dict(base=BASE, L=(42, 44, 14, 20, 0), R=(-44, 46, -2, 20, 0))), (96, '.r', None))
F.pose('LOSE', (0, '.r', None), (20, '!lr', dict(l=(9, 0, 24, 0, 0, 10), r=(-9, 0, -12, -30, 30, 10), py=-22, clean=20, L=(26, -30, 24, 30, 0), R=(-26, -28, 14, 30, 0), hlean=16)), (54, '.', dict(l=(10, 0, 8, 10, 66, 16), r=(-10, 0, -14, -10, 66, 16), py=-54, lean=10, clean=34, L=(20, -46, 30, 40, 0), R=(-20, -46, 30, 40, 0), hlean=34)))      # both feet on the ground: for her that is having lost
W_ = dict(yaw=-24, py=-6, clean=14, hlean=8, L=(-10, 6, 28, 70, 50), R=(6, 0, 30, 70, -50)); P_ = dict(yaw=-24, py=-54, lean=10, clean=14, l=(5, 5, 56, 0, -24, 0), r=(-3, 0, 0, -30, 40, 20), L=(36, 8, 22, 30, 0), R=(-44, 24, -10, 30, 0), hlean=0)
F.pose('GUARD', (0, '.r', W_), (60, '.r', dict(py=-7)), loop=1); F.pose('CROUCH', (0, '.r', P_), (60, '.r', dict(py=-56)), loop=1)
CLIPS_FOR = dict(idle='LI_IDLE', walkf='LI_WALK', walkb='LI_WALK', win='LI_WIN', intro='LI_INTRO', lose='LI_LOSE', guard='LI_GUARD', crouch='LI_CROUCH')
# ---- her own ways: beak and wing with the leg still up, and the leg that is up already
way('beak', 'L', dict(L=(6, 22, 16, 60, 60), clean=-4), dict(yaw=-54, cyaw=-12, lean=8, pz=8, L=(-6, 4, 56, 20, 70), R=(-46, 30, -14, 30, 0)), dict(L=(-6, 0, 54)), feet='r', hf='r')
way('wing', 'R', dict(yaw=-52, cyaw=-22, R=(-30, 16, -24, 20, 0), clean=-4), dict(yaw=20, cyaw=20, py=-10, lean=10, clean=8, pz=18, R=(0, 2, 58, 10, 0), L=(40, 10, -16, 20, 0), l=(6, 0, 34, -6, 0, 10), r=(-6, 0, -14, -40, 40)), dict(cyaw=44, R=(30, -10, 48)), feet='r', hf='lr')
way('wingup', 'R', dict(yaw=-40, cyaw=-12, py=-30, lean=14, clean=16, R=(-10, -46, -16, 14, 0), L=(30, 0, 24, 40, 0), l=(6, 0, 26, 0, 0, 12), r=(-6, 0, -8, -30, 40, 14)), dict(yaw=10, cyaw=12, py=6, lean=-8, clean=-12, pz=10, R=(-4, 36, 44, 10, 0), L=(40, -20, -20, 20, 0), l=(4, 40, 26, 0, 40, 10), r=(-3, 0, 0, -30, 14)), dict(R=(-14, 58, 14), L=(30, -30, -24)), feet='r', hf='r')
way('wings', 'both', dict(py=2, clean=-14, L=(28, 50, 0, 10, 0), R=(-28, 52, -6, 10, 0)), dict(yaw=-10, py=-14, lean=16, clean=22, pz=18, L=(8, -6, 56, 14, 0), R=(-8, -6, 56, 14, 0), l=(6, 0, 34, 0, 0, 12), r=(-7, 0, -14, -40, 40)), dict(L=(16, -34, 40), R=(-16, -34, 40)), feet='r', hf='lr')
way('toe', 'l', dict(l=(4, 58, 16, 0, 50, 6), lean=-4), dict(yaw=-42, l=(0, 104, 86, -10, -20, 0), lean=-20, clean=14, py=2, pz=6), dict(l=(0, 98, 84)), dict(l=(4, 60, 30, 0, 40, 10), lean=-4), feet='r', hf='r')
way('needle', 'l', dict(l=(4, 60, 14, 0, 50, 6), py=-8), dict(yaw=-36, l=(0, 158, 58, -6, -30, 0), lean=-36, clean=20, py=3, pz=6, hlean=6), dict(l=(0, 170, 34), lean=-40), dict(l=(4, 66, 28, 0, 40, 10), lean=-6), feet='r', hf='r')
way('side', 'l', dict(yaw=-70, l=(4, 62, 14, -40, 30, 20), tilt=-6), dict(M.SIDE, L=(46, 4, 0, 10, 0), R=(-30, 40, -20, 10, 0)), dict(pz=16), dict(l=(4, 60, 26, -30, 30, 16), tilt=-4, yaw=-50), feet='r', hf='r')
way('claw', 'l', dict(l=(4, 70, 26, 0, 40, 6), py=-2), dict(yaw=-34, l=(2, 12, 70, 0, 10, 0), lean=8, clean=16, py=-18, pz=10, r=(-3, 0, 0, -30, 30, 10)), dict(l=(2, 0, 58, 0, 0), py=-22), dict(l=(4, 30, 30, 0, 30, 10), py=-8), feet='r', hf='r')
way('reed', 'l', dict(P_, yaw=20, l=(26, 8, 40, 30, 0, 0)), dict(P_, yaw=-44, l=(-4, 7, 84, -20, 0, 0), L=(44, -10, 0, 20, 0)), dict(l=(-26, 7, 66, -40), yaw=-60), feet='r', hf='r')
way('hopwings', 'both', dict(py=12, clean=-16, lean=-6, L=(44, 48, 0, 10, 0), R=(-44, 48, 0, 10, 0), l=(6, 50, 6, 0, 60, 10), r=(-6, 40, -16, -20, 60, 10)), dict(py=-14, lean=20, clean=26, L=(8, -14, 54, 10, 0), R=(-8, -14, 54, 10, 0), l=(5, 0, 30, 0, 0, 12), r=(-6, 0, -12, -30, 50, 8), pz=16), dict(L=(20, -40, 34), R=(-20, -40, 34)), feet='', hf='lr')
way('stoop', 'l', dict(py=20, clean=10, lean=0, l=(4, 66, 20, 0, 50, 6), r=(-4, 56, -10, -20, 70, 10), L=(48, 34, 0, 10, 0), R=(-48, 34, 0, 10, 0)), dict(py=10, lean=-4, clean=20, l=(1, 40, 74, 0, -30, 0), r=(-4, 56, 0, -10, 70, 20), pz=20, L=(46, 48, -8, 10, 0), R=(-46, 48, -8, 10, 0)), dict(py=-4, l=(1, 14, 66, 0, 0)), dict(py=-16, l=(4, 24, 30, 0, 20, 8), r=(-3, 0, 0, -30, 30)), feet='', hf='r')
m = F.m
# ---- standing: beak, beak, wing
m('A', 'Peck', 'beak', (8, 2, 8), 'H', 6, 980, 'BACK', (7, 1), 0, 0, (2, 9, 160))
m('A A', 'Wing', 'wing', (11, 3, 11), 'H', 9, 1020, 'LEFT', (7, 1), 0, 20, (2, 12, 230))
m('A A A', 'Both Wings', 'wings', (14, 3, 17), 'M', 14, 1140, 'BODY', (6, -4), 1, 20, (3, 14, 180))
m('A A R', 'The Fan Opens', 'wings', (17, 3, 23), 'M', 22, 980, 'KNOCK', (0, -9), 2, 110, (4, 18, 420), w=dict(L=(-20, 10, 20, 50, 0), R=(20, 6, 22, 50, 0)), h=dict(L=(30, 6, 50, 10, 0), R=(-30, 6, 50, 10, 0)))
m('A B', 'Heron', 'toe', (12, 3, 14), 'H', 13, 1130, 'BACK', (6, -3), 1, 30, (2, 12, 200))
m('B', 'The Other Foot', 'toe', (11, 3, 15), 'M', 12, 1160, 'BODY', (6, -3), 0, 40, h=dict(l=(0, 90, 90)))
m('B B', 'And Again', 'side', (13, 3, 16), 'H', 14, 1190, 'BACK', (6, -5), 1, 60, (3, 13, 220))
m('B B B', 'Three Feathers', 'needle', (16, 3, 22), 'H', 17, 1030, 'LAUNCH', (0, -11), 1, 8, (3, 17, 310), 0, 340, 52)
m('B A', 'Snow off the Branch', 'claw', (14, 3, 17), 'M', 14, 1080, 'LEG', (4, -6), 1, 0, (3, 14, 200))
m('R', 'One Clean Kick', 'side', (24, 4, 24), 'H', 28, 1230, 'KNOCK', (0, -5), 2, 130, (8, 25, 420), F_CHARGE)
# ---- toward
m('F A', 'Long Neck', 'beak', (13, 3, 14), 'M', 13, 1160, 'BODY', (7, -2), 1, 30, (3, 13, 420), w=dict(yaw=0, clean=-10), h=dict(lean=20, py=-6, r=(-3, 0, 0, -30, 20)))
m('F A A', 'Turning Wing', 'turnfist', (16, 3, 18), 'H', 15, 890, 'SPIN', (0, -6), 1, 20, (2, 16, 320))
m('F B', 'Step over the Ditch', 'axeR', (17, 4, 18), 'M', 17, 1160, 'SLAM', (0, -6), 1, 10, (3, 18, 320))
m('F R', 'Wind under the Wings', 'dropkick', (19, 5, 27), 'M', 25, 1150, 'KNOCK', (0, -12), 2, 150, (4, 20, 990), F_HOPS)
# ---- away: she is gone from where one strikes
m('K A', 'Fold', 'wing', (16, 3, 15), 'H', 14, 1000, 'RIGHT', (8, -2), 1, 20, (7, 17, 650), F_EVADE, w=dict(pz=-26, lean=-18, L=(-8, 4, 24, 60, 40), R=(10, 0, 24, 60, -40)))
m('K B', 'Turn Your Back', 'backkick', (17, 3, 20), 'M', 18, 1150, 'KNOCK', (0, -8), 1, 100)
m('K R', 'Over the Reeds', 'flipkick', (17, 5, 27), 'H', 23, 1140, 'LAUNCH', (0, -13), 2, 10, (4, 18, 260), F_EVADE | F_HOPS, 340, 58)
# ---- low
m('D A', 'Peck at the Water', 'lowjab', (10, 2, 9), 'M', 6, 1010, 'BODY', (5, -2))
m('D B', 'Reed', 'reed', (14, 4, 17), 'L', 11, 1240, 'LEG', (3, -10), 0, 0)
m('D B A', 'Take Off', 'wingup', (14, 3, 22), 'M', 14, 990, 'LAUNCH', (0, -11), 1, 8, (3, 15, 280), 0, 340, 58)
m('D R', 'Ring in the Water', 'turnsweep', (19, 4, 24), 'L', 20, 1220, 'LAUNCH', (0, -13), 2, 10, (0, 0, 0), F_HOMING, 1200, 44)
# ---- out of a jump
m('U A', 'Come Down', 'hopwings', (22, 4, 20), 'M', 17, 1120, 'SLAM', (0, -3), 1, 10, (5, 22, 520), F_HOPS)
m('U B', 'Flying Knee and Foot', 'hopkick', (17, 5, 19), 'H', 16, 1160, 'BACK', (5, -6), 1, 70, (4, 18, 690), F_HOPS)
m('U R', 'Stoop', 'stoop', (23, 5, 24), 'M', 24, 1160, 'CRUMPLE', (0, -10), 2, 10, (4, 24, 760), F_HOPS)
# ---- running
m('Z A', 'Low over the Marsh', 'wings', (14, 4, 20), 'M', 17, 1160, 'KNOCK', (0, -7), 1, 90, (0, 16, 800))
m('Z B', 'Both Feet for Once', 'dropkick', (15, 6, 26), 'M', 20, 1190, 'KNOCK', (0, -11), 1, 140, (0, 18, 1130), F_HOPS)
m('Z R', 'The Flock Rises', 'cart', (19, 5, 25), 'M', 26, 1130, 'LAUNCH', (0, -12), 2, 20, (0, 22, 1060), F_HOPS, 340, 56)
# ---- after a side step
m('S A', 'Side Wind', 'wing', (11, 3, 13), 'H', 12, 1020, 'LEFT', (9, -1), 1, 15, (2, 12, 350))
m('S B', 'High Water', 'highR', (15, 3, 18), 'H', 17, 1080, 'RIGHT', (7, -5), 1, 40)
m('S R', 'Heel behind the Sleeve', 'heel', (21, 4, 25), 'H', 25, 960, 'SPIN', (0, -9), 2, 60, (3, 21, 400), F_HOMING, 1250)
# ---- 236, 214
m('236 R', 'Nine Yards of Silk', 'twoturn', (25, 6, 25), 'M', 28, 840, 'KNOCK', (0, -10), 3, 140, (4, 26, 1060), F_HOMING, 1100)
m('214 R', 'White Morning', 'needle', (23, 5, 29), 'M', 27, 1200, 'LAUNCH', (0, -13), 3, 6, (5, 24, 620), F_EVADE, 340, 74)
F.throw('Dance with Me', [(0, 'r', {}), (12, '!lr', dict(yaw=-20, py=-14, lean=8, clean=10, pz=16, L=(6, 4, 44, 50, 0), R=(-8, 6, 44, 50, 0), l=(6, 0, 30, 0, 0, 10), r=(-6, 0, -10, -40, 34))), (21, 'l', dict(yaw=-80, py=-4, lean=0, pz=8, r=(6, 8, 14, -90, 20, 10), L=(-10, 14, 38, 60, 0), R=(4, 10, 36, 60, 0))), (28, 'r', dict(yaw=-120, py=-8, r=(8, 0, 26, -120, 0), l=(2, 5, 6, -100, 20, 10))), (38, '!lr', dict(yaw=-70, cyaw=-26, py=-24, lean=16, clean=26, r=(8, 0, 26, -110, 0), l=(6, 0, -4, -80, 40, 14), L=(-10, -26, 44, 30, 0), R=(30, -20, 30, 30, 0))), (56, '.r', dict(base=BASE, py=-6, L=(44, 10, 20, 40, 0), R=(-48, 14, 0, 40, 0))), (78, '.r', None)], 38)
SUPER = dict(steps=[(28, 6, 'STAGGER'), (40, 6, 'LEFT'), (52, 6, 'RIGHT'), (64, 7, 'BODY'), (76, 9, 'LAUNCH'), (112, 38, 'SLAM')], dist=800)
F.super('Morning over the Marsh', [(0, '.r', {}), (18, '.r', dict(L=(-8, 8, 28, 70, 40), R=(8, 4, 28, 70, -40), clean=16, hlean=18, py=-8)), (28, '!lr', dict(yaw=-54, cyaw=-12, lean=10, pz=14, py=-8, clean=4, L=(-6, 4, 56, 20, 70), R=(-46, 30, -14, 30, 0), l=(5, 0, 32, -6, 0, 10), r=(-5, 0, -10, -40, 34))), (40, '!lr', dict(yaw=20, cyaw=26, R=(6, 4, 56, 10, 0), L=(42, 12, -14, 20, 0))), (52, '!lr', dict(yaw=-50, cyaw=-30, L=(-10, 6, 54, 10, 0), R=(-44, 14, -16, 20, 0))), (64, '!lr', dict(yaw=-10, cyaw=0, clean=18, L=(8, -4, 54, 10, 0), R=(-8, -4, 54, 10, 0))), (70, 'r', dict(clean=0, py=-12, l=(4, 40, 30, 0, 40, 10), L=(40, -10, 10, 20, 0), R=(-40, -10, 4, 20, 0))), (76, '!r', dict(yaw=-36, py=3, pz=6, lean=-36, clean=20, l=(0, 162, 52, -6, -30, 0), r=(-3, 0, 0, -30, 10), L=(48, 20, -4, 10, 0), R=(-48, 24, -10, 10, 0))), (84, '.lr', dict(base=BASE, py=-36, clean=18, l=(6, 0, 20, 0, 0, 14), r=(-6, 0, -6, -30, 40, 16), L=(36, -36, -10, 10, 0), R=(-36, -36, -14, 10, 0))), (94, '', dict(py=62, lean=0, clean=-4, l=(4, 110, 14, 0, 50, 6), r=(-4, 96, -10, -20, 60, 8), L=(50, 30, 0, 6, 0), R=(-50, 30, -4, 6, 0))), (103, '', dict(py=70, l=(4, 122, 24, 0, 40, 4), L=(46, 46, -6, 6, 0), R=(-46, 46, -8, 6, 0))), (112, '!r', dict(py=-26, lean=14, clean=26, r=(-1, 6, 26, -10, 0, 10), l=(5, 40, 0, 0, 60, 20), pz=20, L=(48, 40, -20, 6, 0), R=(-48, 40, -22, 6, 0), hlean=14)), (124, '.r', dict(py=-30)), (142, '.r', dict(base=BASE, pz=20, r=(-1, 6, 26, -30, 0, 0), l=(4, 58, 46, 0, 40, 10), L=(42, 42, 14, 20, 0), R=(-46, 46, 0, 20, 0))), (158, 'r', dict(L=(44, 22, 20, 30, 0), R=(-48, 26, -2, 30, 0), r=(-1, 6, 26, -30, 0, 0), pz=20)), (170, '!r', None)], 28, 2300, (10, 27, 900), 'L')
F.row('lin', globals())
