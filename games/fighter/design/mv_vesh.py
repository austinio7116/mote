"""Vesh, out of the smoke. Rhythm: she never stands up; long stillness close to the ground, one hand on the floor, then one cut with the edge of the hand or a heel at ankle height, and she is somewhere else."""
from blows import *
STYLE = 8; SHOW = 'vesh'
ALT = (350, 360, 45, 44, .75, 1.0, (225, 262, 5, 352, 5.0, 1.25))
NAME, TITLE, HEIGHT, ELEMENT, WALK, HEALTH, ID = 'VESH', 'The one who left the guild', 1.72, (.30, .27, .35), (29, 27), 180, 'VE'
TUNE = (1000, 1000, 0, 0, 1)      # heavy and light blows (thousandths), after a guard, wind-up, after a hit: desk/tune10.py
BASE = base(py=-48, yaw=-36, lean=36, clean=18, cyaw=10, hlean=-32, hyaw=-10, L=(8, -40, 34, 30, 0), R=(-26, 12, -30, 50, 0), l=(16, 0, 24, 18, 0, 36), r=(-16, 0, -58, -60, 20, 6))
F = Fighter('VE', 'vesh', BASE, free=dict(R=(-26, 8, -22, 50, 0), L=(10, -36, 26, 30, 0), kick=dict(L=(20, -40, 22, 20), R=(-24, -30, 0, 30))), add=dict(py=-14, lean=8, clean=4))
F.force = .95
F.pose('IDLE', (0, '.lr', None), (24, '.lr', dict(py=-52, clean=22, px=3, R=(-28, 8, -26), L=(8, -36, 36))), (46, '.lr', dict(py=-50, px=-3, hyaw=6, cyaw=2, R=(-24, 14, -30))), (70, '.lr', dict(py=-46, clean=16, px=-2, hyaw=-14, cyaw=14, L=(10, -42, 32))), (96, '.lr', None), loop=1)
F.pose('WALK', (0, '.lr', None), (9, 'l', dict(py=-46, r=(-13, 7, -20, -50, 26, 20), pz=2, L=(6, -38, 38))), (17, '!lr', dict(py=-51, r=(-13, 0, -14, -46, 16, 26), pz=6, R=(-20, 0, -10))), (26, 'r', dict(py=-46, l=(16, 7, 34, 14, -6, 26), pz=2, R=(-26, 14, -30), L=(14, -34, 26))), (34, '!lr', dict(base=BASE, py=-51)), (40, '.lr', None), loop=1)
F.pose('WIN', (0, '.lr', None), (22, '.lr', dict(yaw=0, cyaw=0, py=-52, lean=20, clean=20, hlean=10, L=(14, -40, 26, 30), R=(-14, -40, 26, 30), l=(16, 0, 14, 16, 0, 30), r=(-17, 0, -12, -20, 20, 30))), (54, '.lr', dict(py=-40, lean=6, clean=2, hlean=-16, L=(10, 8, 24, 60), R=(-10, 8, 24, 60))), (74, '!lr', dict(hlean=-22, clean=-6, L=(26, 16, 6, 50), R=(-26, 16, 6, 50))), (100, '.lr', dict(yaw=40, py=-50, lean=30, clean=22, hyaw=-20, hlean=-10, L=(20, -30, 20, 40), R=(-24, 0, -20, 50))), (130, '.lr', dict(py=-52)))
F.pose('INTRO', (0, '.lr', dict(yaw=0, cyaw=0, py=-58, lean=34, clean=34, hlean=34, L=(4, -36, 20, 40), R=(-4, -36, 20, 40), l=(14, 0, 10, 10, 0, 30), r=(-14, 0, -20, -20, 40, 20))), (26, '.lr', dict(hlean=36)), (42, '.lr', dict(hlean=-24, clean=20)), (56, 'l', dict(yaw=-20, r=(-18, 4, -40, -40, 30, 10), L=(16, -40, 30))), (66, '!lr', dict(base=BASE, py=-54)), (80, '.lr', None))
F.pose('LOSE', (0, '.lr', None), (26, '.lr', dict(yaw=-10, py=-60, lean=26, clean=30, hlean=20, L=(10, -34, 24, 40), R=(-10, -34, 24, 40), l=(14, 0, 8, 10, 40, 24), r=(-14, 0, -24, -20, 60, 14))), (60, '.', dict(hlean=44, clean=40, L=(-10, -20, 24, 60), R=(10, -20, 24, 60))))      # pulls herself together under the hood
LOW = dict(yaw=-30, py=-68, lean=66, clean=20, hlean=-46, L=(12, -40, 30, 30, 0), R=(-18, -44, 14, 30, 0), l=(18, 0, 14, 20, 10, 40), r=(-18, 0, -54, -50, 40, 20))
F.pose('CROUCH', (0, '.lr', LOW), (30, '.lr', dict(LOW, py=-70)), (60, '.lr', LOW), loop=1)      # flat as a cat under a cart
F.pose('GUARD', (0, '.lr', dict(yaw=-20, cyaw=-6, py=-50, lean=16, clean=22, hlean=4, L=(-6, 6, 26, 60, 60), R=(8, 2, 24, 60, 60))), (60, '.lr', dict(yaw=-20, cyaw=-6, py=-51, lean=16, clean=22, hlean=4, L=(-6, 6, 26, 60, 60), R=(8, 2, 24, 60, 60))), loop=1)
F.pose('LOW', (0, '.lr', dict(LOW, lean=46, clean=30, hlean=-6, L=(-6, -4, 26, 60, 60), R=(8, -8, 24, 60, 60))), (60, '.lr', dict(LOW, py=-69, lean=46, clean=30, hlean=-6, L=(-6, -4, 26, 60, 60), R=(8, -8, 24, 60, 60))), loop=1)
CLIPS_FOR = dict(crouch='VE_CROUCH', guard='VE_GUARD', low='VE_LOW', idle='VE_IDLE', walkf='VE_WALK', walkb='VE_WALK', win='VE_WIN', intro='VE_INTRO', lose='VE_LOSE')
# ---- her own ways: everything starts from the floor and goes back to it
way('cutL', 'L', dict(yaw=0, cyaw=24, py=-28, lean=20, L=(-26, -10, 10, 60, -40), R=(-24, 10, -24)), dict(yaw=-56, cyaw=-30, py=-24, lean=16, clean=8, L=(10, 8, 58, 30, -60), R=(-30, 0, -20), pz=14, hlean=-14), dict(cyaw=-44, L=(34, 4, 44)))
way('cutR', 'R', dict(yaw=-56, cyaw=-30, py=-30, lean=22, R=(26, -8, 10, 60, -40), L=(10, -30, 24)), dict(yaw=10, cyaw=28, py=-24, lean=16, clean=8, R=(-8, 8, 60, 30, -60), L=(20, -40, 4), pz=18, r=(-13, 0, -34, -24, 40), hlean=-14), dict(cyaw=42, R=(-34, 4, 44)))
way('stabR', 'R', dict(yaw=-60, cyaw=-26, py=-44, lean=26, R=(-6, -14, -16, 40, -30), L=(12, -40, 26)), dict(yaw=34, cyaw=24, py=-34, lean=26, clean=4, hlean=-20, R=(4, 8, 64, 0, -50), L=(-24, -20, -24), pz=30, l=(10, 0, 48, 6, 0, 20), r=(-12, 0, -44, -10, 50)), dict(pz=32), feet='r', hf='l')
way('rakeup', 'R', dict(yaw=-50, cyaw=-20, py=-50, lean=30, R=(-12, -50, 6, 20, 0), L=(14, -30, 20)), dict(yaw=24, cyaw=22, py=-4, lean=-6, clean=-12, hlean=-10, R=(8, 46, 34, 10, -40), L=(-10, -30, -14), pz=18, l=(10, 0, 30, -4, 10), r=(-12, 0, -20, -10, 54)), dict(R=(2, 60, 4)), feet='r', hf='lr')
way('ankle', 'l', dict(yaw=-50, py=-46, l=(20, 8, 6, 0, 10, 20), lean=20, R=(-20, -44, 10, 20)), dict(yaw=-66, py=-54, l=(-4, 8, 90, 0, 0, 0), r=(-14, 0, -14, -70, 30, 40), lean=0, clean=26, pz=6, R=(-22, -40, -6, 20), L=(12, -30, 20)), dict(l=(-30, 8, 76, -10)), feet='r')
way('scorpion', 'r', dict(yaw=-10, py=-46, lean=44, clean=20, r=(-10, 20, -50, 0, 60), L=(12, -44, 30, 20), R=(-12, -44, 30, 20)), dict(yaw=10, py=-30, lean=88, clean=6, hlean=-30, r=(-4, 162, 46, 0, 70, 0), l=(8, 0, 22, 6, 10, 20), L=(12, -52, 20, 20), R=(-12, -52, 20, 20), pz=14), dict(r=(-4, 150, 60)), dict(r=(-10, 50, -20, 0, 50), lean=50, py=-40), feet='l')
way('through', 'body', dict(yaw=-50, py=-54, lean=46, clean=20, L=(10, -30, 20), R=(-20, 0, -30)), dict(yaw=-80, py=-50, lean=54, tilt=-6, clean=16, pz=50, hlean=-20, L=(-4, -10, 40, 60), R=(-30, 10, -30), l=(10, 0, 64, -10, 0, 20), r=(-12, 0, -30, -50, 50)), dict(pz=54), feet='r', hf='l')
m = F.m
# ---- on her place
m('A', 'Edge of the Hand', 'cutL', (9, 2, 11), 'H', 6, 1130, 'LEFT', (7, 1))
m('A A', 'Other Edge', 'cutR', (11, 3, 14), 'H', 10, 1150, 'RIGHT', (7, -2), 0, 20, (2, 11, 160))
m('A A B', 'Gone Below', 'ankle', (15, 3, 21), 'L', 14, 1300, 'LEG', (4, -12), 1, 10, (2, 14, 160))
m('A A R', 'Last Thing Seen', 'stabR', (17, 3, 25), 'M', 20, 1220, 'CRUMPLE', (0, -10), 2, 10, (3, 17, 300))
m('A B', 'Heel out of the Dark', 'pushL', (14, 3, 18), 'M', 13, 1260, 'BODY', (6, -6), 1, 30, w=dict(py=-44, lean=16), h=dict(py=-30, lean=-26, L=(20, -40, -14), R=(-24, -44, -20)))
m('B', 'Low Reaper', 'lowR', (13, 3, 17), 'L', 11, 1240, 'LEG', (4, -9), 0, 8, h=dict(py=-40, lean=-10))
m('B B', 'And Round', 'turnsweep', (17, 4, 24), 'L', 15, 1260, 'LEG', (3, -13), 1, 10, (2, 15, 160))
m('B A', 'Up the Ribs', 'rakeup', (16, 3, 22), 'M', 16, 1040, 'STAGGER', (7, -8), 1, 20, (2, 15, 310), h=dict(py=-14, R=(8, 20, 48, 20, -40)))
m('R', 'Sting', 'scorpion', (23, 4, 27), 'H', 27, 1240, 'SLAM', (0, -9), 2, 20, (8, 22, 420), F_CHARGE)
# ---- toward
m('F A', 'One Finger', 'stabR', (13, 3, 17), 'M', 13, 1200, 'BODY', (8, -3), 1, 20, (2, 13, 420), h=dict(pz=20))
m('F A A', 'Two', 'cutL', (12, 3, 18), 'H', 14, 980, 'SPIN', (0, -8), 1, 30, (2, 12, 340))
m('F B', 'Sliding In', 'slide', (17, 6, 24), 'L', 16, 1300, 'LEG', (4, -13), 1, 20, (3, 21, 760))
m('F R', 'Straight Through You', 'through', (19, 6, 27), 'M', 24, 1160, 'KNOCK', (0, -11), 2, 90, (6, 25, 1100), F_EVADE)
# ---- away: she is no longer there
m('K A', 'Was It Here', 'backL', (16, 3, 18), 'H', 15, 890, 'RIGHT', (8, -4), 1, 15, (7, 16, 650), F_EVADE, w=dict(lean=-10, clean=0, pz=-26, py=-48, L=(-30, -6, 8, 60, 60)), h=dict(py=-34, lean=20))
m('K A B', 'Or There', 'ankle', (16, 3, 21), 'L', 15, 1320, 'LEG', (4, -12), 1, 10, (3, 15, 260))
m('K B', 'Backward Glance', 'backkick', (19, 4, 22), 'M', 19, 1160, 'KNOCK', (0, -8), 1, 90)
F.hold('K R', 'No One Heard', [(0, 'lr', {}), (12, '.lr', dict(lean=10, py=-54, pz=-14, L=(24, -10, 24, 50), R=(-28, -10, 20, 50))), (24, '!lr', dict(yaw=-30, py=-30, lean=14, clean=8, pz=26, L=(-4, 14, 40, 70), R=(8, 2, 40, 70), l=(12, 0, 40))), (31, 'l', dict(yaw=-110, py=-34, lean=20, r=(0, 5, 14, -110, 20), L=(-28, 14, 24, 70), R=(-18, 4, 34, 70))), (38, 'lr', dict(yaw=-150, py=-52, lean=36, clean=30, r=(6, 0, 34, -150, 10, 20), L=(-24, 6, -10, 60), R=(-20, 10, -10, 60))), (44, '!lr', dict(yaw=-170, py=-56, lean=50, clean=40, L=(-6, -30, -34, 40), R=(-16, -30, -34, 40))), (58, '.lr', dict(py=-56)), (78, '.lr', None)], 24, 0, dmg=28, reach=1080, fwd=(12, 25, 700), flags=F_EVADE, push=40, A=4, R=26)
# ---- low: lower than low
m('D A', 'Finger on the Floor', 'lowjab', (10, 2, 12), 'M', 7, 970, 'BODY', (5, -1))
m('D B', 'Ankle', 'ankle', (14, 3, 18), 'L', 12, 1320, 'LEG', (4, -9), 0, 10)
m('D B B', 'The Other Ankle', 'turnsweep', (18, 4, 25), 'L', 15, 1260, 'KNOCK', (0, -14), 1, 20, (2, 15, 180))
m('D R', 'Smoke Rises', 'rakeup', (16, 3, 30), 'M', 20, 960, 'LAUNCH', (0, -13), 2, 8, (3, 16, 460), 0, 360, 67)
# ---- out of a jump
m('U A', 'From the Rafters', 'hoppalm', (22, 4, 21), 'M', 17, 1140, 'SLAM', (0, -4), 1, 10, (5, 20, 720), F_HOPS)
m('U B', 'Two Heels', 'hopstomp', (22, 5, 23), 'M', 18, 890, 'SLAM', (0, -5), 1, 10, (5, 22, 870), F_HOPS)
m('U R', 'Wheel of Shadow', 'flipkick', (23, 5, 28), 'M', 24, 1200, 'LAUNCH', (0, -13), 2, 8, (6, 23, 520), F_HOPS, 360, 56)
# ---- running
m('Z A', 'Cut and Past', 'cutR', (13, 4, 21), 'M', 18, 1110, 'SPIN', (0, -7), 1, 30, (0, 15, 1040))
m('Z B', 'Under the Door', 'slide', (14, 8, 26), 'L', 19, 1340, 'LEG', (4, -15), 1, 20, (0, 21, 1200))
m('Z R', 'Nothing but Smoke', 'through', (16, 8, 31), 'M', 27, 1180, 'KNOCK', (0, -14), 2, 110, (0, 24, 1300), F_EVADE)
# ---- after a side step
m('S A', 'From the Side', 'stabR', (12, 3, 17), 'M', 15, 1200, 'STAGGER', (8, -4), 1, 10, (2, 13, 320))
m('S B', 'Round the Corner', 'turnsweep', (17, 4, 23), 'L', 15, 1260, 'LEG', (4, -12), 1, 10, (2, 15, 200))
m('S R', 'Never Where You Look', 'heel', (21, 5, 26), 'M', 24, 920, 'SPIN', (0, -9), 2, 50, (4, 20, 580), F_HOMING, 1200)
# ---- 236, 214
m('236 R', 'Blind Alley', 'through', (18, 8, 29), 'M', 30, 1200, 'CRUMPLE', (0, -11), 3, 30, (4, 25, 1400), F_EVADE)
m('214 R', 'Long Gone', 'scorpion', (25, 5, 28), 'M', 27, 1260, 'LAUNCH', (0, -11), 3, 8, (10, 25, 700), F_EVADE, 360, 60, w=dict(pz=-20))
F.throw('Behind You', [(0, 'lr', {}), (8, '', dict(L=(14, 4, 40, 50), R=(-14, 0, 40, 50), py=-34, pz=12)), (12, '!lr', dict(py=-30, yaw=-30, lean=14, clean=8, L=(-6, 10, 40, 70), R=(8, 0, 40, 70), pz=24)), (20, 'l', dict(yaw=-100, py=-36, r=(4, 5, 26, -100, 20), L=(-30, 12, 24, 70), R=(-20, 2, 36, 70))), (28, '.lr', dict(yaw=-160, py=-44, r=(8, 0, 44, -160, 10, 14), l=(12, 0, 20, -110, 20, 20), lean=24, clean=20, L=(-26, 14, -8, 70), R=(-22, 6, -4, 70))), (36, '.lr', dict(py=-34, lean=10, clean=6, L=(-22, 24, -14, 70), R=(-20, 20, -10, 70))), (44, '!lr', dict(yaw=-176, py=-58, lean=50, clean=40, L=(-4, -30, -36, 40), R=(-16, -30, -36, 40))), (60, '.lr', dict(py=-56)), (78, '.lr', None)], 32)
SUPER = dict(steps=[(28, 10, 'STAGGER'), (50, 8, 'LEFT'), (66, 8, 'BODY'), (84, 10, 'RIGHT'), (112, 34, 'LAUNCH')], dist=680)
BACK_ = dict(yaw=180, pz=120, l=(-14, 0, 104, 190, 0, 20), r=(14, 0, 150, 160, 30, 10))      # on the other side of him
F.super('Nobody There', [(0, '.lr', {}), (18, '.lr', dict(yaw=0, cyaw=0, py=-60, lean=40, clean=40, hlean=30, L=(6, -36, 24, 30), R=(-6, -36, 24, 30))), (28, '!l', dict(yaw=30, cyaw=24, py=-32, lean=24, clean=6, hlean=-16, R=(4, 8, 62, 0, -50), L=(-24, -20, -20), pz=20, l=(10, 0, 40, 6, 0, 20), r=(-12, 0, -44, -10, 50))), (37, '', dict(py=-44, R=(-10, 0, 30, 50))), (43, '.lr', dict(BACK_, py=-40, cyaw=-20, lean=20, clean=10, hlean=-10, L=(20, -10, -10, 60), R=(30, 0, 0, 60))), (50, '!lr', dict(BACK_, cyaw=30, py=-26, R=(4, 14, -56, 30, -60), L=(-20, -20, 10, 40))), (56, '', dict(cyaw=36, py=-40)), (60, '.lr', dict(yaw=-90, px=62, pz=66, cyaw=10, py=-46, lean=24, clean=10, l=(48, 0, 74, -90, 0, 20), r=(100, 0, 60, -110, 20, 10), L=(-10, -20, 14, 50), R=(0, -10, -20, 50))), (66, '!lr', dict(yaw=-100, cyaw=-20, py=-34, L=(-54, 0, 6, 20, -50), R=(26, -10, 0, 50))), (72, '', dict(py=-46)), (77, '.lr', dict(yaw=90, px=-62, pz=66, cyaw=0, py=-30, lean=10, l=(-88, 0, 60, 100, 20, 10), r=(-46, 0, 74, 90, 0, 20), L=(0, -10, 0, 50), R=(10, 10, 10, 60))), (84, '!lr', dict(yaw=100, cyaw=20, py=-22, R=(54, 14, 6, 30, -60), L=(-26, -20, 0, 40))), (91, '', dict(py=-44)), (98, '.lr', dict(base=BASE, yaw=-50, cyaw=-20, px=0, pz=0, py=-60, R=(-12, -46, 6, 20, 0), L=(14, -30, 20))), (106, '.lr', dict(py=-62)), (112, '!lr', dict(yaw=24, cyaw=22, py=4, lean=-8, clean=-14, hlean=-16, R=(8, 50, 34, 10, -40), L=(-10, -30, -14), pz=26, l=(10, 0, 34, -4, 10), r=(-12, 0, -14, -10, 58))), (138, '.lr', dict(R=(2, 60, 6))), (170, '.lr', None)], 28, 2400, (8, 28, 1100), 'R')
F.row('vesh', globals())
