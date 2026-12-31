"""Irsa, grew up outside. Rhythm: on hands and feet, she circles, sinks down and is suddenly in your face with everything at once; rakes with the fingers, kicks out behind like a foal, butts with the head. Never a closed fist, never the same speed for long."""
from blows import *
STYLE = 9; SHOW = 'irsa'
ALT = (5, 24, 77, 44, .30, 1.12, (88, 105, 10, 16, 1.2, 1.1))
NAME, TITLE, HEIGHT, ELEMENT, WALK, HEALTH, ID = 'IRSA', 'She who came over the fence', 1.68, (.30, .80, .20), (31, 25), 194, 'IR'
TUNE = (1000, 865, 2, 0, -2)      # heavy and light blows (thousandths), after a guard, wind-up, after a hit: desk/tune10.py
BASE = base(py=-50, yaw=-26, lean=40, clean=20, cyaw=6, hlean=-40, L=(12, -46, 30, 30, 0), R=(-22, -6, 34, 40, 20), l=(26, 0, 20, 30, 10, 40), r=(-24, 0, -22, -40, 44, 40))
FOUR = dict(py=-54, lean=58, clean=18, hlean=-50, L=(16, -50, 24, 20, 0), R=(-16, -50, 24, 20, 0))      # both hands on the floor
F = Fighter('IR', 'irsa', BASE, free=dict(R=(-24, -20, 20, 40, 20), L=(18, -40, 20, 40, 0), kick=dict(L=(24, -44, 20, 20), R=(-24, -40, 16, 20))), add=dict(py=-18, lean=12, clean=4, hlean=-14))
F.force = .95
F.pose('IDLE', (0, '.lr', None), (16, '.lr', dict(py=-54, px=3, clean=24, R=(-22, -10, 36))), (30, '.lr', dict(py=-50, px=5, hyaw=14, R=(-20, -44, 26, 20, 0), L=(14, -44, 28))), (46, '.lr', dict(py=-55, px=0, hyaw=10, L=(16, -14, 34, 40, 0), R=(-20, -48, 26, 20, 0))), (62, '.lr', dict(py=-50, px=-4, hyaw=-12, L=(14, -46, 28, 30, 0))), (80, '.lr', None), loop=1)
F.pose('WALK', (0, '.lr', None), (7, 'l', dict(FOUR, py=-50, r=(-22, 8, 4, -36, 30, 36), pz=4)), (13, '!lr', dict(FOUR, py=-56, r=(-22, 0, 8, -36, 20, 40), pz=8, L=(16, -40, 36, 20, 0))), (20, 'r', dict(FOUR, py=-50, l=(26, 8, 30, 24, 10, 36), r=(-24, 0, -14, -40, 40, 40), R=(-16, -40, 36, 20, 0), pz=4)), (26, '!lr', dict(FOUR, py=-55, l=(26, 0, 22, 30, 10, 40))), (32, '.lr', None), loop=1)
F.pose('WIN', (0, '.lr', None), (18, '.lr', dict(FOUR, yaw=0, py=-60)), (32, '!lr', dict(yaw=0, py=-22, lean=6, clean=-18, hlean=-24, L=(36, 10, 20, 50, 0), R=(-36, 10, 20, 50, 0), l=(22, 0, 12, 26, 0, 30), r=(-22, 0, -14, -30, 20, 30))), (62, '.lr', dict(clean=-22, hlean=-30, L=(40, 16, 10), R=(-40, 16, 10))), (84, '.lr', dict(FOUR, yaw=-10, py=-56, hyaw=30)), (106, '.lr', dict(hyaw=-24)), (130, '.lr', dict(hyaw=0)))
F.pose('INTRO', (0, '.lr', dict(FOUR, py=-66, yaw=-40, hlean=10, hyaw=-20)), (22, '.lr', dict(hlean=-30, hyaw=30)), (40, '.lr', dict(hyaw=-10, hlean=-50)), (50, 'l', dict(r=(-26, 6, -2, -40, 30, 40), py=-50)), (58, '!lr', dict(base=BASE, py=-58)), (68, '.lr', dict(hlean=-52, clean=10)), (82, '.lr', None))
F.pose('LOSE', (0, '.lr', None), (24, '.lr', dict(FOUR, yaw=-50, py=-62, hlean=0)), (52, '.lr', dict(yaw=-70, py=-70, lean=60, clean=34, hlean=40, hyaw=-30, L=(10, -40, 16, 60, 0), R=(-4, -34, 20, 60, 0), l=(18, 0, 14, -10, 30, 20), r=(-18, 0, -14, -90, 50, 20))))      # curls up and looks away
LOW = dict(FOUR, py=-72, lean=76, clean=10, hlean=-60, L=(24, -34, 26, 50, 0), R=(-24, -34, 26, 50, 0), l=(30, 0, 14, 36, 20, 50), r=(-28, 0, -16, -44, 50, 46))
F.pose('CROUCH', (0, '.lr', LOW), (30, '.lr', dict(LOW, py=-74)), (60, '.lr', LOW), loop=1)      # belly to the floor
F.pose('GUARD', (0, '.lr', dict(yaw=-14, cyaw=0, py=-50, lean=20, clean=30, hlean=10, L=(-2, 10, 24, 70, 40), R=(2, 8, 24, 70, 40))), (60, '.lr', dict(yaw=-14, cyaw=0, py=-51, lean=20, clean=30, hlean=10, L=(-2, 10, 24, 70, 40), R=(2, 8, 24, 70, 40))), loop=1)
F.pose('LOW', (0, '.lr', dict(LOW, lean=50, clean=34, hlean=0, L=(-2, 0, 24, 70, 40), R=(2, -2, 24, 70, 40))), (60, '.lr', dict(LOW, py=-73, lean=50, clean=34, hlean=0, L=(-2, 0, 24, 70, 40), R=(2, -2, 24, 70, 40))), loop=1)
CLIPS_FOR = dict(crouch='IR_CROUCH', guard='IR_GUARD', low='IR_LOW', idle='IR_IDLE', walkf='IR_WALK', walkb='IR_WALK', win='IR_WIN', intro='IR_INTRO', lose='IR_LOSE')
# ---- her own ways: fingers, forehead, heels; out of the hands and back onto them
way('rakeR', 'R', dict(yaw=-50, cyaw=-28, py=-48, lean=34, R=(-36, 22, 0, 60, 0), L=(14, -44, 26)), dict(yaw=14, cyaw=26, py=-30, lean=26, clean=4, hlean=-26, R=(-2, 10, 58, 30, 0), L=(26, -34, 10), pz=18, l=(22, 0, 38, 14, 0, 26), r=(-20, 0, -26, -20, 54, 20)), dict(cyaw=44, R=(26, -26, 44)), feet='r', hf='lr')
way('rakeL', 'L', dict(yaw=4, cyaw=28, py=-48, lean=34, L=(36, 22, 0, 60, 0), R=(-16, -40, 22)), dict(yaw=-52, cyaw=-26, py=-30, lean=26, clean=4, hlean=-26, L=(4, 10, 58, 30, 0), R=(-26, -34, 6), pz=14), dict(cyaw=-42, L=(-26, -26, 44)))
way('rakeup', 'L', dict(yaw=-6, cyaw=20, py=-58, lean=46, L=(20, -52, 6, 20), R=(-16, -44, 22)), dict(yaw=-46, cyaw=-20, py=-8, lean=-4, clean=-14, hlean=-14, L=(-2, 40, 40, 20, 0), R=(-26, -20, -10), pz=18, l=(18, 0, 34, 6, 20, 14), r=(-18, 0, -20, -40, 50, 14)), dict(L=(-6, 56, 10)), feet='r', hf='lr')
way('foal', 'r', dict(FOUR, yaw=60, py=-40, r=(-8, 26, 10, 40, 20, 20), l=(12, 0, 4, 80, 20, 20)), dict(yaw=172, py=-22, lean=84, clean=6, hlean=-20, pz=22, r=(-4, 96, 96, 176, -10, 0), l=(10, 0, 26, 170, 40, 14), L=(16, -54, 16, 10, 0), R=(-16, -54, 16, 10, 0)), dict(r=(-4, 92, 98)), dict(FOUR, yaw=70, py=-44, r=(-20, 20, 0, 40, 20, 30), l=(16, 0, 14, 70, 20, 30)), feet='l')
way('butt', 'body', dict(FOUR, py=-60, pz=-10, hlean=-20), dict(py=-18, lean=34, clean=14, hlean=20, pz=30, L=(30, -26, -16, 40, 0), R=(-30, -26, -16, 40, 0), l=(22, 0, 40, 16, 0, 20), r=(-20, 0, -24, -24, 60, 14)), dict(hlean=26), feet='r', hf='lr')
way('pounce', 'both', dict(M.TU, py=-24, lean=30, clean=-6, L=(26, 20, 24, 50, 0), R=(-26, 20, 24, 50, 0), l=(18, 24, 6, 20, 50, 30), r=(-18, 22, -20, -20, 60, 30)), dict(py=-18, lean=36, clean=8, hlean=-30, pz=20, L=(12, 6, 54, 30, 0), R=(-12, 6, 54, 30, 0), l=(18, 20, -14, 10, 60, 30), r=(-18, 24, -34, -10, 70, 30)), dict(py=-40, L=(14, -20, 48), R=(-14, -20, 48)), dict(FOUR, py=-60, l=(26, 0, 20, 30, 10, 40), r=(-24, 0, -22, -40, 44, 40)), feet='', hf='', tw=.55)
way('nip', 'l', dict(FOUR, yaw=-50, l=(24, 10, 10, 0, 20, 30)), dict(yaw=-70, py=-56, lean=20, clean=20, l=(0, 8, 90, -20, 0, 0), r=(-18, 0, -14, -80, 40, 40), L=(20, -44, -4, 20), R=(-24, -46, 6, 20)), dict(l=(-26, 8, 78, -20)), feet='r')
m = F.m
# ---- on her place
m('A', 'Scratch', 'rakeL', (9, 2, 11), 'H', 7, 1080, 'LEFT', (7, 1))
m('A A', 'Scratch Back', 'rakeR', (11, 2, 14), 'H', 10, 1100, 'RIGHT', (7, -2), 0, 20, (2, 11, 180))
m('A A A', 'Claw and Climb', 'rakeup', (15, 3, 24), 'M', 18, 840, 'KNOCK', (0, -10), 1, 60, (3, 15, 460))
m('A A R', 'Thick Skull', 'butt', (18, 4, 25), 'M', 21, 840, 'KNOCK', (0, -9), 2, 90, (4, 18, 570))
m('A B', 'Nip at the Heel', 'nip', (14, 3, 19), 'L', 13, 1240, 'LEG', (4, -10), 0, 10, (2, 13, 160))
m('B', 'Hind Leg', 'foal', (15, 3, 20), 'M', 16, 1190, 'BODY', (7, -6), 1, 40)
m('B B', 'And Again Harder', 'foal', (19, 4, 24), 'M', 20, 1120, 'KNOCK', (0, -10), 2, 110, (3, 18, 420))
m('B A', 'Turn and Bite Air', 'rakeR', (14, 3, 20), 'H', 15, 1100, 'SPIN', (0, -8), 1, 30, (2, 14, 260))
m('R', 'Goat on the Wall', 'butt', (24, 4, 27), 'M', 28, 840, 'CRUMPLE', (0, -6), 2, 20, (10, 24, 760), F_CHARGE, w=dict(pz=-24, py=-64))
# ---- toward
m('F A', 'Long Scratch', 'rakeR', (12, 3, 16), 'M', 14, 1120, 'STAGGER', (8, -4), 1, 20, (3, 14, 480), h=dict(py=-34, pz=26))
m('F A A', 'Up the Tree', 'rakeup', (16, 3, 26), 'M', 17, 840, 'LAUNCH', (0, -13), 1, 8, (3, 16, 430), 0, 360, 56)
m('F B', 'Under the Fence', 'slide', (17, 6, 24), 'L', 16, 1280, 'LEG', (4, -13), 1, 20, (3, 21, 780))
m('F R', 'Pounce', 'pounce', (19, 6, 27), 'M', 25, 980, 'KNOCK', (0, -11), 2, 70, (6, 26, 1360), F_HOPS)
# ---- away
m('K A', 'Shy Away and Scratch', 'rakeL', (17, 3, 18), 'H', 15, 1060, 'LEFT', (8, -4), 1, 15, (8, 17, 530), F_EVADE, w=dict(FOUR, pz=-28, L=(34, -4, 6, 60, 0)))
m('K B', 'Kick the Bucket', 'foal', (20, 4, 22), 'M', 20, 1140, 'KNOCK', (0, -8), 1, 120, w=dict(pz=-10))
F.hold('K R', 'Down We Go', [(0, 'lr', {}), (12, '.lr', dict(FOUR, py=-64, pz=-12)), (18, '', dict(M.TU, py=-22, lean=24, clean=0, hlean=-24, L=(30, 16, 28, 50, 0), R=(-30, 16, 28, 50, 0), l=(24, 26, 10, 20, 50, 30), r=(-24, 24, -10, -20, 60, 30))), (25, '!', dict(py=-6, lean=14, clean=20, L=(-6, 10, 32, 70, 0), R=(6, 6, 32, 70, 0), l=(26, 50, 38, 30, 0, 30), r=(-26, 50, 34, -30, 0, 30), pz=16)), (34, '', dict(py=-20, lean=34, yaw=-50, l=(24, 34, 30, 0, 20, 30), r=(-20, 20, 10, -60, 30, 30))), (44, '!lr', dict(yaw=-90, py=-60, lean=54, clean=30, hlean=-10, L=(-8, -40, 34, 40, 0), R=(-20, -40, 24, 40, 0), l=(22, 0, 30, -60, 20, 40), r=(-20, 0, 6, -120, 40, 40))), (58, '.lr', dict(FOUR, yaw=-60, py=-60)), (78, '.lr', None)], 25, 0, dmg=27, reach=1060, fwd=(12, 26, 760), push=30, A=4, R=26)
# ---- low
m('D A', 'Dig', 'lowswipe', (12, 2, 13), 'M', 9, 1060, 'BODY', (5, -2), w=dict(FOUR, R=(-28, -30, 0, 40, 0)), h=dict(py=-46, lean=50))
m('D B', 'Ankle Bone', 'nip', (13, 3, 18), 'L', 12, 1260, 'LEG', (4, -9), 0, 10)
m('D B B', 'Whole Litter', 'turnsweep', (18, 4, 25), 'L', 16, 1240, 'KNOCK', (0, -14), 1, 20, (2, 15, 200))
m('D R', 'Out of the Burrow', 'rakeup', (17, 3, 30), 'M', 20, 840, 'LAUNCH', (0, -13), 2, 8, (3, 17, 510), 0, 360, 67, w=dict(py=-66))
# ---- out of a jump
m('U A', 'Off the Branch', 'pounce', (22, 4, 23), 'M', 18, 960, 'SLAM', (0, -5), 1, 10, (5, 21, 820), F_HOPS)
m('U B', 'Hare Kick', 'dropkick', (22, 5, 28), 'M', 21, 970, 'KNOCK', (0, -11), 1, 110, (5, 21, 880), F_HOPS)
m('U R', 'From the Rooftop', 'hopslam', (28, 5, 29), 'M', 26, 860, 'SLAM', (0, -11), 2, 10, (6, 27, 1030), F_HOPS)
# ---- running
m('Z A', 'Tear Past', 'rakeR', (13, 4, 21), 'M', 18, 1140, 'SPIN', (0, -7), 1, 30, (0, 15, 1000))
m('Z B', 'Through the Hedge', 'slide', (14, 8, 26), 'L', 19, 1320, 'LEG', (4, -15), 1, 20, (0, 21, 1200))
m('Z R', 'Whole Weight', 'pounce', (17, 8, 33), 'M', 28, 950, 'KNOCK', (0, -15), 2, 120, (0, 24, 1540), F_HOPS)
# ---- after a side step
m('S A', 'From the Bushes', 'rakeL', (13, 3, 17), 'M', 15, 1010, 'LEFT', (8, -4), 1, 15, (2, 13, 420))
m('S B', 'Side Foal', 'foal', (17, 3, 22), 'M', 18, 1070, 'SPIN', (0, -8), 1, 50, (2, 15, 350))
m('S R', 'Round and Round', 'turnhammer', (22, 5, 27), 'M', 24, 680, 'KNOCK', (0, -9), 2, 70, (4, 21, 480), F_HOMING, 1200)
# ---- 236, 214
m('236 R', 'Full Moon', 'pounce', (20, 8, 32), 'M', 31, 900, 'SLAM', (0, -13), 3, 20, (4, 27, 1750), F_HOPS, h=dict(clean=0, L=(18, 14, 50), R=(-18, 14, 50)))
m('214 R', 'Briar Patch', 'hopslam', (28, 6, 30), 'M', 25, 2700, 'LAUNCH', (0, -13), 3, 10, (8, 26, 160), F_FAR | F_HOPS, 420, 46)
F.throw('Playing Rough', [(0, 'lr', {}), (8, '', dict(L=(20, 4, 40, 50, 0), R=(-20, 4, 40, 50, 0), py=-36, pz=12)), (12, '!lr', dict(py=-26, lean=16, clean=14, yaw=-10, L=(-4, 4, 40, 70, 0), R=(4, 0, 40, 70, 0), pz=24)), (22, 'l', dict(py=-34, yaw=-60, r=(-4, 6, 20, -80, 20, 20), L=(-14, 4, 36, 70, 0), R=(-4, -4, 38, 70, 0))), (30, 'lr', dict(yaw=-110, py=-44, r=(10, 0, 40, -110, 10, 30), lean=30, clean=20, L=(-24, 10, 16, 70, 0), R=(-14, 2, 20, 70, 0))), (36, '.lr', dict(py=-50)), (44, '!lr', dict(yaw=-160, py=-62, lean=56, clean=30, L=(-10, -34, -24, 40, 0), R=(-20, -34, -24, 40, 0))), (60, '.lr', dict(py=-60)), (78, '.lr', None)], 32)
SUPER = dict(steps=[(26, 9, 'STAGGER'), (40, 7, 'LEFT'), (50, 7, 'RIGHT'), (60, 8, 'LEFT'), (78, 9, 'LAUNCH', 90, 'A_LAUNCH'), (112, 32, 'SLAM', 6)], dist=780)
F.super('Let Off the Chain', [(0, '.lr', {}), (14, '.lr', dict(FOUR, yaw=0, cyaw=0, py=-66, hlean=0)), (20, '', dict(M.TU, py=-20, lean=30, clean=-6, L=(26, 20, 24, 50, 0), R=(-26, 20, 24, 50, 0), l=(18, 24, 6, 20, 50, 30), r=(-18, 22, -20, -20, 60, 30))), (26, '!lr', dict(py=-28, lean=30, clean=8, hlean=-30, pz=20, L=(12, 6, 54, 30, 0), R=(-12, 6, 54, 30, 0), l=(22, 0, 40, 14, 0, 26), r=(-20, 0, -24, -20, 54, 20))), (34, '.lr', dict(yaw=4, cyaw=28, L=(36, 22, 0, 60, 0), R=(-20, -10, 30))), (40, '!lr', dict(yaw=-50, cyaw=-26, L=(4, 8, 58, 30, 0), R=(-34, 20, 4, 60, 0))), (50, '!lr', dict(yaw=14, cyaw=28, R=(-2, 8, 58, 30, 0), L=(36, 20, 2, 60, 0))), (60, '!lr', dict(yaw=-50, cyaw=-26, L=(4, 8, 58, 30, 0), R=(-20, -30, 10, 50, 0))), (70, '.lr', dict(FOUR, yaw=0, cyaw=0, py=-62, pz=14)), (78, '!lr', dict(py=-10, lean=20, clean=-4, hlean=-6, pz=34, L=(32, -20, -20, 40, 0), R=(-32, -20, -20, 40, 0))), (87, '.lr', dict(FOUR, py=-66, pz=10)), (98, '', dict(M.TU, py=50, lean=0, clean=-20, hlean=-10, L=(20, 44, 0, 40, 0), R=(-20, 44, 0, 40, 0), l=(18, 74, -10, 20, 50, 30), r=(-18, 72, -26, -20, 60, 30), pz=24)), (112, '!lr', dict(py=-62, lean=50, clean=40, hlean=0, L=(14, -40, 42, 30, 0), R=(-14, -40, 42, 30, 0), l=(26, 0, 30, 30, 10, 40), r=(-24, 0, -10, -40, 44, 40), pz=30)), (134, '.lr', dict(py=-64)), (152, '.lr', dict(FOUR, clean=0, hlean=-60)), (170, '.lr', None)], 26, 2300, (6, 25, 1150), 'both')
F.row('irsa', globals())
