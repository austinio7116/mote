"""Voss, who has won every night. Rhythm: he hardly takes part. He stands upright in his cloak, looks past the other, and the black arm does the fighting by itself: it lifts, it reaches, it strikes, and the rest of him follows a moment later. Slow, very strong, never in a hurry; walks as if the ring were empty.
The second form (key '% ...', fighter V2) is the night without the man: bent low, two clawed hands, fast. It fights with the same moves except for those written with %, and lies in the same packed block: only its body costs room."""
from blows import *
import moves as M_
STYLE = 15; SHOW = 'voss'
ALT = (250, 285, 50, 352, 1.0, 1.0)
NAME, TITLE, HEIGHT, ELEMENT, WALK, HEALTH, ID = 'VOSS', 'He has won every night', 2.12, (.55, .30, .95), (19, 16), 208, 'VO'
TUNE = (1000, 1041, 0, 0, 0)
BASE = base(py=-4, yaw=-34, lean=0, clean=-2, cyaw=-4, hlean=10, L=(22, -46, 4, 26, 0), R=(-10, -18, 36, 60, 40), l=(16, 0, 13, 10, 0, 4), r=(-17, 0, -14, -40, 0, 4))      # simply stands there
F = Fighter('VO', 'voss', BASE, free=dict(L=(20, -44, 2, 26, 0), R=(-26, -40, 6, 30, 0), kick=dict(L=(24, -44, 0, 26, 0), R=(-28, -38, 4, 30, 0))))
F.force = 0.87
F.pose('IDLE', (0, '.lr', None), (50, '.lr', dict(py=-5, clean=0)), (66, '.lr', dict(R=(-34, -4, 34, 70, 60), hyaw=-14, hlean=16)), (74, '!lr', dict(R=(-26, -10, 40, 70, 90))), (92, '.lr', dict(R=(-12, -26, 32, 50, 20), hlean=6, hyaw=0)), (120, '.lr', None), loop=1)      # the arm stirs; he looks at it until it is quiet again
F.pose('WALK', (0, '.lr', None), (16, 'r', dict(l=(16, 7, 32, 8, -10, 8), pz=4)), (28, '!lr', dict(l=(16, 0, 36, 8, 0, 4), pz=12, py=-9, R=(-26, -44, 4, 30, 0))), (44, 'l', dict(r=(-17, 6, 4, -36, 20, 8), l=(16, 0, 22, 8, 0, 4), pz=10, py=-5)), (56, '!lr', dict(base=BASE, py=-7)), (64, '.lr', None), loop=1)
F.pose('WIN', (0, '.lr', None), (30, '.lr', dict(yaw=-10, cyaw=0, R=(-14, -10, 32, 50, 60), hlean=24, hyaw=-16)), (60, '.lr', dict(R=(-14, -8, 32, 60, 90))), (90, '.lr', dict(R=(-24, -46, 8, 30, 0), L=(2, -30, 26, 60, 0), hlean=18, hyaw=0, clean=6)), (140, '.lr', dict(py=-6)))      # one night more in the arm
F.pose('INTRO', (0, '.lr', dict(yaw=-10, cyaw=0, hlean=34, clean=8, L=(8, -40, 20, 40, 0), R=(-22, -46, 8, 30, 0))), (30, '.lr', dict(hlean=30)), (44, '.lr', dict(hlean=0)), (60, '.lr', dict(R=(-34, 0, 24, 40, 0), hyaw=-10)), (72, '.lr', dict(R=(-26, -44, 12, 30, 0), hyaw=0)), (90, '.lr', None))
F.pose('LOSE', (0, '.lr', None), (22, '!lr', dict(py=-34, clean=20, lean=8, hlean=12, r=(-17, 0, -26, -20, 50, 10))), (54, '.', dict(py=-62, lean=6, clean=24, l=(16, 0, 14, 0, 66, 10), r=(-16, 0, -10, 0, 66, 10), L=(-12, -26, 34, 60, 0), R=(-14, -40, 32, 50, 0), hlean=16)))      # he holds the arm like something ill
W_ = dict(yaw=-24, py=-10, clean=4, R=(8, 4, 30, 70, 0), L=(18, -44, 6, 26, 0), hlean=6); F.pose('GUARD', (0, '.lr', W_), (60, '.lr', dict(py=-11)), loop=1)
CLIPS_FOR = dict(idle='VO_IDLE', walkf='VO_WALK', walkb='VO_WALK', win='VO_WIN', intro='VO_INTRO', lose='VO_LOSE', guard='VO_GUARD')
# ---- the arm by itself: first it rises, then it takes him with it
AWAY = dict(hyaw=-20, hlean=12)
way('seize', 'R', dict(yaw=-44, cyaw=-10, R=(-20, 6, 20, 70, 0), hyaw=-16), dict(yaw=4, cyaw=20, lean=6, clean=2, py=-10, pz=14, R=(0, 6, 64, 10, 40), l=(16, 0, 34, 4, 0, 6), r=(-17, 0, -20, -40, 20)), dict(R=(0, 4, 62)), feet='r', hf='lr')
way('back', 'R', dict(yaw=-60, cyaw=-30, R=(30, 0, 24, 60, 0), hyaw=-10), dict(yaw=6, cyaw=16, py=-10, clean=0, pz=10, R=(-4, 6, 62, 10, 0), l=(16, 0, 30, 6, 0, 6), r=(-17, 0, -18, -40, 16), hyaw=-14), dict(cyaw=50, R=(-46, 4, 34)), feet='r', hf='lr')
way('hoist', 'R', dict(yaw=-50, cyaw=-10, py=-30, lean=8, clean=20, R=(-16, -54, 0, 10, 0), l=(16, 0, 22, 6, 0, 14)), dict(yaw=4, cyaw=14, py=0, lean=-4, clean=-10, R=(-2, 40, 46, 10, 0), pz=12, l=(16, 0, 32, 4, 0, 4), r=(-17, 0, -16, -40, 26), hlean=-8), dict(R=(-6, 58, 20)), feet='r', hf='lr')
way('crush', 'R', dict(yaw=-30, cyaw=-10, py=0, clean=-12, R=(-14, 58, 0, 14, 0), pz=-4, hlean=-6), dict(yaw=0, cyaw=12, py=-26, lean=22, clean=26, R=(4, -10, 60, 10, 0), pz=18, l=(16, 0, 38, 4, 0, 12), r=(-17, 0, -22, -36, 40, 8), hlean=10), dict(R=(4, -50, 42), py=-32), feet='r', hf='lr', tw=.6)
way('boot', 'r', dict(yaw=-10, r=(-12, 50, 14, 0, 0, 10), lean=-2), dict(yaw=20, r=(-4, 84, 92, 0, -10, 0), lean=-14, clean=8, pz=12, py=-6), dict(r=(-4, 80, 94)), dict(r=(-10, 14, 46, -10, 0, 4), pz=14, lean=0), feet='l', hf='l')
way('cloak', 'L', dict(yaw=16, cyaw=26, L=(-26, 0, 28, 50, 0), py=-8), dict(yaw=-58, cyaw=-26, py=-14, lean=4, clean=4, pz=12, L=(10, 0, 58, 10, 0), l=(16, 0, 32, -4, 0, 6), r=(-17, 0, -20, -50, 26)), dict(L=(50, 6, 20), cyaw=-46), feet='r', hf='lr')
way('hem', 'r', dict(yaw=-60, py=-34, clean=10, r=(-24, 4, -30, -60, 20, 20)), dict(yaw=26, py=-36, r=(-2, 10, 82, 30, 0, 0), lean=-4, clean=14, l=(14, 0, 6, 20, 30, 20), pz=4), dict(r=(30, 8, 60, 60)), dict(r=(-10, 10, 20, 10, 10), py=-24), feet='l', hf='l')
way('hopcrush', 'R', dict(py=8, clean=-16, R=(-14, 58, -4, 14, 0), l=(14, 34, 14, 0, 40, 10), r=(-15, 26, -14, -20, 50, 10)), dict(py=-36, lean=24, clean=30, R=(2, -18, 56, 10, 0), l=(16, 0, 34, 6, 0, 20), r=(-17, 0, -24, -30, 50, 14), pz=18), dict(R=(2, -48, 40), py=-42), feet='', hf='lr')
m = F.m
# ---- standing
m('A', 'Go Home', 'back', (12, 3, 13), 'H', 9, 750, 'BACK', (7, -1), 0, 20, (2, 12, 240))
m('A A', 'I Said', 'seize', (15, 3, 17), 'M', 14, 930, 'BACK', (6, -4), 1, 40, (2, 15, 360))
m('A A A', 'Go Home Now', 'crush', (20, 3, 26), 'M', 21, 980, 'SLAM', (0, -9), 1, 10, (4, 19, 330))
m('A A R', 'The Arm Decides', 'seize', (22, 3, 29), 'M', 26, 1140, 'KNOCK', (0, -11), 2, 150, (4, 22, 380))
m('A B', 'Step Aside', 'boot', (16, 3, 20), 'M', 15, 1200, 'BODY', (6, -6), 1, 40, (2, 15, 140))
m('B', 'Boot', 'boot', (17, 3, 21), 'M', 17, 1240, 'BACK', (6, -7), 1, 80)
m('B B', 'Sole of the Boot', 'stomp', (18, 3, 24), 'M', 18, 1100, 'SLAM', (0, -9), 1, 10, (3, 18, 300))
m('B A', 'Cloak in the Face', 'cloak', (17, 3, 21), 'H', 17, 970, 'LEFT', (6, -7), 1, 30, (3, 17, 310))
m('R', 'What Ten Thousand Nights Weigh', 'crush', (29, 4, 31), 'M', 35, 1100, 'SLAM', (0, -7), 2, 10, (8, 28, 380), F_CHARGE | F_ARMOUR)
# ---- toward
m('F A', 'Come Here', 'seize', (16, 3, 20), 'M', 18, 1050, 'STAGGER', (8, -5), 1, 0, (3, 16, 440))
m('F A A', 'Closer', 'hoist', (17, 3, 25), 'M', 18, 1040, 'LAUNCH', (0, -12), 1, 8, (3, 17, 260), 0, 340, 54)
m('F B', 'Through the Door', 'boot', (20, 3, 23), 'M', 20, 1260, 'KNOCK', (0, -10), 1, 130, (3, 19, 360))
m('F R', 'Walk Through', 'shoulder', (23, 7, 29), 'M', 29, 990, 'KNOCK', (0, -12), 2, 140, (4, 27, 1070), F_ARMOUR)
# ---- away
m('K A', 'Not Worth a Look', 'back', (16, 3, 18), 'H', 17, 780, 'RIGHT', (8, -4), 1, 40)
m('K B', 'Turn of the Cloak', 'backkick', (20, 3, 25), 'M', 21, 1140, 'KNOCK', (0, -10), 1, 120)
F.hold('K R', 'By the Throat', [(0, 'lr', {}), (13, '.lr', dict(yaw=-44, R=(-20, 6, 20, 70, 0), hyaw=-16)), (26, '!lr', dict(yaw=4, cyaw=18, py=-8, lean=6, pz=14, R=(2, 10, 58, 20, 0), l=(16, 0, 32, 4, 0, 6))), (36, '.lr', dict(yaw=0, py=-2, lean=-6, clean=-8, R=(-2, 40, 40, 20, 0), pz=8, hlean=-6)), (41, '.lr', dict(R=(-2, 42, 40, 20, 0), hyaw=-24)), (46, '!lr', dict(yaw=10, cyaw=24, py=-34, lean=22, clean=30, R=(6, -40, 42, 20, 0), pz=18, hyaw=0, hlean=12, r=(-17, 0, -20, -34, 40, 10))), (64, '.lr', dict(py=-32)), (86, '.lr', None)], 26, 1, dmg=33, reach=1080, fwd=(12, 26, 480), flags=F_ARMOUR, push=30, A=4, R=30)
# ---- low
m('D A', 'Below Notice', 'lowjab', (13, 2, 14), 'M', 9, 1060, 'BODY', (4, -3))
m('D B', 'Hem of the Night', 'hem', (18, 4, 23), 'L', 15, 1220, 'LEG', (3, -13), 0, 10)
m('D R', 'Stand Up', 'hoist', (18, 3, 32), 'M', 24, 890, 'LAUNCH', (0, -13), 2, 8, (3, 18, 450), 0, 360, 67)
# ---- out of a jump
m('U A', 'Lid', 'hopcrush', (25, 4, 26), 'M', 22, 910, 'SLAM', (0, -7), 1, 10, (6, 24, 570), F_HOPS)
m('U B', 'Heavy Boot', 'hopkick', (22, 5, 27), 'M', 20, 1240, 'KNOCK', (0, -11), 1, 110, (5, 22, 520), F_HOPS)
m('U R', 'The Lights Shake', 'hopcrush', (30, 4, 33), 'M', 30, 1200, 'LAUNCH', (0, -12), 2, 10, (6, 28, 400), F_HOPS | F_RING, 940, 44, h=dict(py=-52, R=(2, -46, 44, 10, 0)))
# ---- running: he only walks faster
m('Z A', 'Out of My Way', 'back', (16, 5, 25), 'M', 21, 1120, 'KNOCK', (0, -10), 1, 110, (0, 18, 800))
m('Z R', 'Nothing Stops It', 'seize', (20, 8, 35), 'M', 32, 1140, 'KNOCK', (0, -15), 2, 160, (0, 26, 1160), F_ARMOUR)
# ---- after a side step
m('S A', 'Where Were You', 'cloak', (15, 3, 18), 'H', 16, 970, 'LEFT', (8, -4), 1, 20, (2, 15, 350))
m('S R', 'Round the Ring', 'turnhammer', (24, 5, 29), 'M', 28, 1000, 'SPIN', (0, -11), 2, 80, (4, 23, 420), F_HOMING, 1250)
# ---- 236, 214
m('236 R', 'One More Night', 'hoist', (24, 6, 33), 'M', 32, 1060, 'LAUNCH', (0, -14), 3, 40, (4, 27, 1030), F_ARMOUR, 380, 66)
m('214 R', 'Put Out the Light', 'crush', (28, 6, 32), 'M', 27, 2800, 'CRUMPLE', (0, -14), 3, 10, (0, 0, 0), F_FAR, 420)
F.throw('Not Tonight', [(0, 'lr', {}), (12, '!lr', dict(yaw=0, cyaw=14, py=-6, lean=4, pz=12, R=(0, 14, 54, 20, 0))), (24, '.lr', dict(lean=-6, clean=-6, R=(-4, 42, 38, 20, 0), hyaw=-20)), (34, '.lr', dict(yaw=-40, cyaw=-20, R=(-30, 30, 10, 30, 0))), (42, '!lr', dict(yaw=10, cyaw=30, py=-14, lean=12, clean=10, R=(20, 10, 56, 10, 0), pz=20, hyaw=-10, l=(16, 0, 34, 6, 0, 8))), (58, '.lr', dict(py=-10, R=(30, -30, 40))), (80, '.lr', None)], 36)
SUPER = dict(steps=[(30, 8, 'STAGGER'), (56, 8, 'BODY', 46, 'HELD'), (72, 8, 'BODY', 54, 'HELD'), (88, 8, 'BODY', 60, 'HELD'), (112, 40, 'SLAM')], dist=780)
F.super('Every Night Since', [(0, '.lr', {}), (18, '.lr', dict(R=(-22, 10, 20, 70, 0), hyaw=-20, hlean=16)), (30, '!lr', dict(yaw=4, cyaw=20, py=-8, lean=6, pz=14, R=(0, 10, 62, 10, 40), l=(16, 0, 32, 4, 0, 6), r=(-17, 0, -18, -40, 16), hyaw=0)), (44, '.lr', dict(py=0, lean=-6, clean=-6, R=(-2, 46, 40, 10, 40), hlean=-10)), (90, '.lr', dict(clean=-10, R=(-2, 52, 36, 10, 40), hyaw=-26, hlean=14)), (104, '.lr', dict(py=2, clean=-16, R=(-6, 60, 14, 10, 40), hyaw=0, hlean=-6)), (112, '!lr', dict(py=-44, lean=26, clean=34, R=(4, -48, 40, 10, 0), pz=20, r=(-17, 0, -22, -30, 56, 14), hlean=14)), (132, '.lr', dict(py=-44)), (152, '.lr', dict(base=BASE, R=(-22, -20, 28, 50, 60), hlean=22, hyaw=-14)), (170, '.lr', None)], 30, 2300, (12, 29, 760), 'R')
F.row('voss', globals())
# ---------------------------------------------------------------- the second form
BASE2 = base(py=-22, yaw=-30, lean=18, clean=20, cyaw=-6, hlean=-14, L=(36, -26, 36, 50, 0), R=(-44, -6, 26, 50, 0), l=(20, 0, 24, 12, 0, 16), r=(-22, 0, -28, -44, 10, 16))
G = Fighter('VO', 'voss2', BASE2, free=dict(L=(34, -20, 14, 50, 0), R=(-40, -10, 10, 50, 0))); G.force = .92
G.pose('%IDLE', (0, '.lr', None), (14, '.lr', dict(py=-28, clean=26, L=(40, -34, 34), R=(-48, -16, 24))), (20, '!lr', dict(hyaw=14, htilt=10)), (30, '.lr', dict(hyaw=-6, htilt=-6, py=-22)), (44, '.lr', None), loop=1)
G.pose('%WALK', (0, '.lr', None), (8, 'r', dict(l=(14, 10, 40, 6, -10, 20), cyaw=14, py=-26, R=(-30, -20, 40), L=(40, -30, 4))), (15, '!lr', dict(l=(14, 0, 44, 6, 0, 16), pz=10)), (23, 'l', dict(r=(-14, 10, 18, -20, 20, 20), l=(14, 0, 24, 6, 0, 16), cyaw=-18, R=(-46, -20, 0), L=(24, -20, 44))), (30, '!lr', dict(base=BASE2, py=-28)), (36, '.lr', None), loop=1)
G.pose('%INTRO', (0, '.', dict(yaw=-10, cyaw=0, py=-62, lean=6, clean=34, l=(16, 0, 14, 0, 66, 10), r=(-16, 0, -10, 0, 66, 10), L=(10, -44, 30, 40, 0), R=(-10, -44, 30, 40, 0), hlean=36)), (24, '.', dict(clean=30)), (38, '!lr', dict(py=-20, clean=-20, lean=-6, l=(20, 0, 20, 12, 0, 16), r=(-22, 0, -20, -44, 10, 16), L=(56, 20, 6, 30, 0), R=(-56, 20, 6, 30, 0), hlean=-34)), (62, '.lr', dict(clean=-24, py=-14, L=(58, 28, 0), R=(-58, 28, 0))), (76, '!lr', dict(base=BASE2, py=-32, clean=28)), (90, '.lr', None))      # it stands up inside him
way('rake', 'R', dict(yaw=-56, cyaw=-20, R=(-40, 20, -14, 40, 0), py=-24), dict(yaw=14, cyaw=26, py=-30, lean=22, clean=16, pz=22, R=(2, 2, 60, 20, 0), L=(36, -10, -20, 40, 0), l=(18, 0, 44, 6, 0, 16), r=(-20, 0, -30, -30, 50, 10)), dict(R=(36, -30, 40), cyaw=44), feet='r', hf='lr')
way('rakeL', 'L', dict(yaw=10, cyaw=20, L=(40, 20, -14, 40, 0), py=-24), dict(yaw=-60, cyaw=-26, py=-30, lean=20, clean=16, pz=20, L=(-2, 2, 60, 20, 0), R=(-36, -10, -20, 40, 0)), dict(L=(-36, -30, 40), cyaw=-44), hf='lr')
way('maul', 'both', dict(py=16, lean=10, clean=-10, L=(40, 44, 0, 20, 0), R=(-40, 44, 0, 20, 0), l=(14, 40, 0, 0, 60, 20), r=(-14, 34, -20, -10, 70, 20)), dict(py=-34, lean=36, clean=30, L=(8, -10, 58, 20, 0), R=(-8, -10, 58, 20, 0), l=(18, 0, 40, 6, 0, 24), r=(-20, 0, -26, -30, 56, 14), pz=26), dict(L=(20, -44, 40), R=(-20, -44, 40), py=-42), feet='', hf='lr')
g = G.m
g('% A', 'Claw', 'rakeL', (9, 2, 11), 'H', 8, 1060, 'LEFT', (7, 0), 0, 10, (2, 9, 160))
g('% A A', 'Claw Again', 'rake', (10, 3, 13), 'H', 11, 1080, 'RIGHT', (7, -2), 0, 20, (2, 10, 220))
g('% A A A', 'And Again', 'maul', (15, 4, 22), 'M', 18, 1080, 'SLAM', (0, -9), 1, 10, (2, 15, 420), F_HOPS)
g('% F A', 'It Is Hungry', 'rake', (13, 4, 18), 'M', 18, 1100, 'BODY', (8, -5), 1, 20, (2, 14, 720))
g('% R', 'It Comes Down on You', 'maul', (22, 5, 27), 'M', 31, 1120, 'SLAM', (0, -9), 2, 10, (4, 22, 960), F_HOPS | F_ARMOUR)
g('% D R', 'It Comes Up Under You', 'rake', (15, 4, 28), 'M', 23, 1100, 'LAUNCH', (0, -13), 2, 8, (2, 15, 360), 0, 380, 66, w=dict(py=-50, R=(-30, -50, 0, 30, 0)), h=dict(py=-4, lean=0, clean=-10, R=(0, 40, 46, 20, 0)), f=dict(R=(10, 60, 10, 20, 0)))
SUPER2 = dict(steps=[(28, 6, 'STAGGER'), (46, 7, 'LEFT'), (56, 7, 'RIGHT'), (66, 7, 'LEFT'), (76, 7, 'STAGGER'), (112, 40, 'LAUNCH')], dist=1000)
G._clip('VO_%SU', [(a_, b_, dict(base=BASE2) if c_ is None else c_) for a_, b_, c_ in [(0, '.lr', {}), (16, '.lr', dict(py=-40, clean=36, lean=20, L=(30, -40, 20, 40, 0), R=(-30, -40, 20, 40, 0), hlean=20)), (28, '!lr', dict(yaw=-30, py=-30, lean=26, pz=20, L=(0, 6, 60, 20, 0), hlean=-14)), (38, '.lr', dict(yaw=10, L=(40, 20, -14, 40, 0), R=(-40, 14, -10))), (46, '!lr', dict(yaw=-60, cyaw=-26, L=(-10, -4, 58, 20, 0))), (56, '!lr', dict(yaw=14, cyaw=26, R=(10, -4, 58, 20, 0), L=(36, 10, -20, 40, 0))), (66, '!lr', dict(yaw=-60, cyaw=-26, L=(-10, -10, 58, 20, 0), R=(-40, 14, -14, 40, 0))), (76, '!lr', dict(yaw=0, cyaw=0, py=-12, lean=-6, clean=-24, L=(56, 10, 4, 20, 0), R=(-56, 10, 4, 20, 0), pz=0, hlean=-20)), (104, '.lr', dict(py=-8, clean=-34, L=(60, 26, -10, 10, 0), R=(-60, 26, -10, 10, 0), hlean=-40)), (112, '!lr', dict(py=-34, lean=30, clean=34, L=(6, 0, 60, 20, 0), R=(-6, 0, 60, 20, 0), pz=26, l=(20, 0, 40, 10, 0, 20), hlean=-10)), (134, '.lr', dict(py=-36)), (170, '.lr', None)]], tumble=2, lead=3); mv('VO', '% SU', 'There Is No Morning', 'VO_%SU', 28, 16, 40, 'M', 70, 2300, 'LAUNCH', 0, -20, 'both', 3, 10, (8, 27, 1000), F_SUPER, 800)
D = dict(M_.WHO['VO']); hits2 = [(t, d, r, dict(BACK='H_BACK', LEFT='H_LEFT', RIGHT='H_RIGHT', BODY='H_BODY', STAGGER='H_STAGGER', LAUNCH='A_LAUNCH')[r], 90 if t == 112 else 0) for t, d, r in SUPER2['steps']]
D.update(of='VO', form='%', fig='voss2', hits=hits2, gap=SUPER2['dist'], ai=['AAA', 'AA', 'BA', 'A', 'R', 'A'], idle='%IDLE', walk='%WALK', intro='%INTRO', win='%INTRO', hp=200, walkf=130, walkb=100, show='voss2', alt=None); D.pop('guard', None); M_.WHO['V2'] = D
