"""Every pose, move and number of the fight. Writes src/moves.h (poses) and src/movedata.h (rules).
Left foot in front. Turning: + to the fighter's left (the right shoulder comes forward), - brings the left shoulder forward."""
import os, sys
from pose import *
C = Clips()
BR = base(py=-10, yaw=-32, lean=4, cyaw=-6, clean=9, hyaw=0, hlean=6, L=(-6, -2, 30, 22, 40), R=(13, 0, 28, -8, 40), l=(9, 0, 22, -8, 0, 8), r=(-15, 0, -30, -52, 8, 10))
IL = base(py=-6, yaw=-44, lean=-2, cyaw=6, clean=4, hyaw=0, hlean=2, L=(0, -5, 31, 14, 30), R=(12, -6, 27, -10, 30), l=(4, 0, 20, -14, 6, 0), r=(-9, 0, -30, -62, 4, 6))
CR = base(py=-44, yaw=-28, lean=18, clean=16, hyaw=0, hlean=8, L=(-6, 4, 27, 10, 40), R=(13, 6, 24, 0, 40), l=(12, 0, 20, 2, 0, 22), r=(-13, 0, -24, -40, 38, 14))
GH = dict(yaw=-24, cyaw=-6, clean=14, lean=2, hlean=16, L=(-9, 10, 22, 6, 60), R=(9, 11, 21, 6, 60), py=-14)
GL = dict(base=CR, L=(-8, -2, 25, 30, 60), R=(9, -4, 24, 30, 60), clean=24, hlean=20)
c = C.clip
BASE = {'BR': BR, 'IL': IL}
# ---------------------------------------------------------------- standing about
c('BR_IDLE', BR, (0, '.lr', {}), (34, '.lr', dict(py=-12, clean=11, L=(-6, -4, 29), R=(13, -2, 27))), (68, '.lr', dict(base=BR)), loop=1)
c('IL_IDLE', IL, (0, '.lr', {}), (24, '.lr', dict(py=-8, clean=6, L=(0, -7, 31), R=(12, -7, 27), r=(-9, 0, -30, -62, 10))), (48, '.lr', dict(base=IL)), loop=1)
c('CROUCH', CR, (0, '.lr', {}), (30, '.lr', dict(py=-45)), (60, '.lr', dict(base=CR)), loop=1)
c('GUARD', BR, (0, '.lr', GH), (30, '.lr', dict(py=-15)), (60, '.lr', GH), loop=1)
c('GUARDLOW', CR, (0, '.lr', GL), (30, '.lr', dict(py=-45)), (60, '.lr', GL), loop=1)
c('GHIT', BR, (0, 'lr', GH), (3, '!lr', dict(lean=-10, clean=4, hlean=4, L=(-9, 8, 14), R=(9, 9, 13), pz=-7, py=-17)), (12, '.lr', dict(lean=-4)), (24, '.lr', GH))
c('GHITLOW', CR, (0, 'lr', GL), (3, '!lr', dict(pz=-8, clean=14, L=(-8, 0, 17), R=(9, -2, 16))), (22, '.lr', GL))
c('PARRY', BR, (0, 'lr', GH), (4, '!lr', dict(yaw=8, cyaw=26, clean=6, L=(24, 6, 30, 40, 80), R=(-10, 16, 34, 40, 80), pz=6)), (14, '.lr', dict(cyaw=30)), (24, '.lr', dict(base=BR)))
c('PARRIED', BR, (0, 'lr', {}), (6, '!l', dict(yaw=30, cyaw=30, lean=-12, clean=-10, hlean=-10, L=(34, 10, 10, 40), R=(-34, 22, -8, 50), pz=-8)), (26, '.lr', dict(lean=-8, clean=6, hlean=16)), (40, '.lr', dict(base=BR)))
# getting about
c('DASH', BR, (0, 'lr', dict(lean=14, py=-14)), (5, '', dict(lean=20, py=-10, pz=4, l=(9, 7, 38, -4, -10), r=(-13, 2, -36, -30, 40), L=(-4, -8, 26), R=(12, -10, 18))), (12, '.l', dict(lean=10, py=-16, l=(9, 0, 30, -4, 0), r=(-13, 4, -26, -30, 30))), (18, '.lr', dict(base=BR)))
c('HOP', BR, (0, 'lr', dict(py=-18, lean=-2)), (5, '', dict(py=-4, lean=-10, pz=-4, l=(9, 6, 14, -8, 30), r=(-13, 8, -34, -50, 20), L=(-2, -6, 34), R=(16, -8, 28))), (12, '.r', dict(py=-20, lean=6, l=(9, 2, 18, -8, 10), r=(-13, 0, -34, -52, 0))), (19, '.lr', dict(base=BR)))
RL = dict(yaw=-10, cyaw=10, lean=24, clean=8, hlean=4, py=-9)
c('RUN', BR, (0, 'l', dict(RL, l=(8, 0, 34, 0, -14), r=(-8, 34, -30, 0, 60), L=(8, -30, -22, 0, 0), R=(-8, -14, 30, 0, 0), yaw=12)), (5, 'l', dict(l=(8, 0, -4, 0, 0), r=(-8, 24, 14, 0, 20), py=-13, L=(6, -28, 6), R=(-6, -28, 4), yaw=0)),
  (10, 'r', dict(l=(8, 34, -30, 0, 60), r=(-8, 0, 34, 0, -14), L=(8, -14, 30), R=(-8, -30, -22), yaw=-12, py=-9)), (15, 'r', dict(l=(8, 24, 14, 0, 20), r=(-8, 0, -4, 0, 0), py=-13, L=(6, -28, 4), R=(-6, -28, 6), yaw=0)), (20, 'l', dict(l=(8, 0, 34, 0, -14), r=(-8, 34, -30, 0, 60), L=(8, -30, -22, 0, 0), R=(-8, -14, 30, 0, 0), yaw=12, py=-9)), loop=1)
c('SIDEIN', BR, (0, 'lr', dict(py=-18)), (6, '', dict(tilt=10, px=0, py=-14, ctilt=8, l=(4, 5, 20, -10, 10), r=(-24, 5, -26, -50, 10), L=(4, -10, 26), R=(4, -8, 26))), (16, '.lr', dict(base=BR)))
c('SIDEOUT', BR, (0, 'lr', dict(py=-18)), (6, '', dict(tilt=-10, py=-14, ctilt=-8, l=(20, 5, 20, -4, 10), r=(-8, 5, -26, -50, 10), L=(-10, -8, 28), R=(18, -12, 22))), (16, '.lr', dict(base=BR)))
c('JUMP', BR, (0, '.lr', dict(py=-26, clean=20, L=(6, -36, -12), R=(-4, -34, -14))), (5, '', dict(py=2, lean=2, clean=4, L=(4, 14, 24), R=(4, 12, 20), l=(9, 0, 6, -8, 50), r=(-11, 0, -8, -40, 50))), (16, '', dict(l=(9, 34, 14, -8, 40, 14), r=(-11, 24, -14, -30, 50, 14), clean=14, L=(6, 0, 26), R=(4, -4, 22))), (30, '.', dict(l=(9, 20, 18, -8, 20), r=(-11, 10, -20, -40, 30), L=(16, 4, 20), R=(-8, 2, 16))))
c('LAND', BR, (0, 'lr', dict(py=-34, clean=22, L=(12, -20, 20), R=(0, -20, 14))), (10, '.lr', dict(base=BR)))
# ---------------------------------------------------------------- being hit
c('H_BACK', BR, (0, 'lr', {}), (3, '!lr', dict(lean=-10, clean=-8, hlean=-42, pz=-6, L=(4, -12, 26, 30), R=(8, -14, 20, 30))), (9, 'lr', dict(lean=-6, clean=2, hlean=-22, pz=-8)), (22, '.lr', dict(base=BR)))
c('H_LEFT', BR, (0, 'lr', {}), (3, '!lr', dict(cyaw=-34, hyaw=-62, htilt=-18, clean=6, lean=-4, L=(-10, -14, 22), R=(16, -16, 8, 40))), (10, 'lr', dict(cyaw=-28, hyaw=-40, clean=16, hlean=14)), (24, '.lr', dict(base=BR)))
c('H_RIGHT', BR, (0, 'lr', {}), (3, '!lr', dict(cyaw=40, hyaw=62, htilt=18, clean=6, lean=-4, L=(14, -16, 10, 50), R=(-2, -14, 24))), (10, 'lr', dict(cyaw=30, hyaw=40, clean=16, hlean=14)), (24, '.lr', dict(base=BR)))
c('H_BODY', BR, (0, 'lr', {}), (3, '!lr', dict(lean=26, clean=38, hlean=44, pz=-15, py=-18, L=(-12, -34, 20, 40), R=(12, -34, 18, 40))), (12, 'lr', dict(lean=28, clean=42, hlean=52, py=-22, pz=-12)), (28, '.lr', dict(base=BR)))
c('H_LEG', BR, (0, 'lr', {}), (3, '!r', dict(tilt=-14, py=-24, lean=10, clean=14, hlean=20, l=(4, 0, 8, 10, 30, 30), L=(16, -20, 18, 50), R=(-12, -12, 20, 40))), (12, 'lr', dict(tilt=-8, py=-20)), (24, '.lr', dict(base=BR)))
c('H_STAGGER', BR, (0, 'lr', {}), (4, '!', dict(lean=-22, clean=-14, hlean=-48, pz=-12, L=(28, 10, 20, 50), R=(-26, 6, 12, 50), l=(9, 12, 10, -8, -10))), (14, 'l', dict(lean=10, clean=20, hlean=30, l=(12, 0, 4, 0, 0), py=-20, L=(10, -30, 24), R=(-6, -34, 18))), (28, 'lr', dict(lean=14, clean=26, hlean=34, py=-22)), (44, '.lr', dict(base=BR)))
c('CRUMPLE', BR, (0, 'lr', {}), (4, '!lr', dict(lean=20, clean=40, hlean=40, pz=-10, py=-18, L=(-12, -36, 16, 30), R=(12, -36, 14, 30))), (22, '.lr', dict(lean=16, clean=34, hlean=52, py=-30)), (40, '.', dict(py=-52, lean=6, clean=30, hlean=48, l=(12, 0, 6, 0, 50), r=(-13, 0, -34, -20, 70), L=(-6, -44, 10), R=(6, -44, 8))), (58, '!', dict(py=-82, pz=26, lean=84, clean=4, hlean=70, hyaw=30, l=(10, 6, -56, 0, 80), r=(-10, 6, -60, 0, 80), L=(22, 6, 34, 40), R=(-20, 6, 26, 40))), (64, '.', dict(py=-84)))
TU = dict(yaw=0, cyaw=0, clean=0, hyaw=0, htilt=0, tilt=0, ctilt=0)
UP = dict(TU, L=(18, -8, 22, 40), R=(-18, -4, 20, 40), l=(9, 16, 16, 0, 30, 10), r=(-9, 8, 8, 0, 40, 10))
# in the air the hips lead: going up, chest, arms and legs trail below them; coming down, they trail above
c('A_LAUNCH', BR, (0, '', dict(UP, lean=-14, clean=-20, hlean=-26)), (7, '', dict(lean=-44, clean=-34, hlean=-44, L=(30, -34, 30), R=(-34, -20, 40), l=(10, -14, 40), r=(-10, 10, 66))), (20, '', dict(yaw=14, lean=-74, clean=-38, hlean=-40, L=(44, -62, 26), R=(-50, -48, 34), l=(12, -24, 62), r=(-12, 2, 78))), (36, '', dict(yaw=22, lean=-80, clean=6, hlean=6, L=(46, 16, 26), R=(-48, 4, 34), l=(12, 24, 52), r=(-10, 40, 74))), (54, '.', dict(yaw=24, lean=-76, clean=40, hlean=34, L=(34, 66, 22), R=(-36, 54, 30), l=(12, 58, 44), r=(-10, 44, 26))), tumble=1)
c('A_HIT', BR, (0, '', dict(UP, lean=-70, clean=10, L=(30, 20, 30), R=(-30, 24, 26), l=(10, 26, 40), r=(-10, 14, 50))), (3, '!', dict(lean=-56, clean=54, hlean=46, L=(24, 34, 44), R=(-24, 28, 40), l=(10, 62, 34), r=(-10, 52, 22))), (13, '', dict(lean=-66, clean=20, hlean=10, L=(44, 8, 30), R=(-46, 20, 36), l=(14, 20, 62), r=(-12, 40, 70))), (24, '', dict(lean=-84, clean=-26, hlean=-34, L=(46, -40, 26), R=(-50, -26, 34), l=(12, -10, 58), r=(-12, 12, 74))), (38, '.', dict(lean=-78, clean=34, hlean=30, L=(34, 60, 24), R=(-36, 48, 30), l=(12, 54, 42), r=(-10, 40, 24))), tumble=1)
c('A_HITHI', BR, (0, '', dict(UP, lean=-60, clean=0, L=(30, 10, 30), R=(-30, 14, 26), l=(10, 20, 40), r=(-10, 10, 50))), (3, '!', dict(yaw=-24, lean=-84, clean=-34, hlean=-52, hyaw=-24, L=(50, 40, 20), R=(-34, -30, 40), l=(14, 30, 56), r=(-12, 4, 40))), (15, '', dict(yaw=-90, lean=-88, clean=-20, hlean=-20, L=(66, 10, 14), R=(-60, 24, 24), l=(16, -6, 66), r=(-14, 34, 48))), (34, '.', dict(yaw=-24, lean=-80, clean=30, hlean=26, L=(36, 58, 24), R=(-38, 44, 30), l=(12, 50, 46), r=(-10, 38, 24))), tumble=1)
c('A_FLIP', BR, (0, '', dict(UP, lean=10, clean=24, hlean=20, L=(24, 40, 30), R=(-24, 44, 30), l=(10, -30, 50), r=(-10, -14, 64))), (9, '', dict(lean=84, clean=40, hlean=36, L=(28, 50, 50), R=(-28, 40, 56), l=(10, 40, 80), r=(-10, 54, 90))), (20, '', dict(lean=180, clean=38, hlean=30, L=(34, 40, 60), R=(-30, 50, 50), l=(10, 60, 86), r=(-10, 44, 78))), (32, '', dict(lean=262, clean=4, hlean=-6, L=(48, 10, 24), R=(-50, 24, 30), l=(12, 16, 46), r=(-12, 34, 60))), (42, '.', dict(lean=282, clean=30, hlean=26, L=(36, 56, 24), R=(-36, 44, 30), l=(12, 50, 40), r=(-10, 36, 24))), tumble=1)
c('A_SPIN', BR, (0, '', dict(UP, lean=-24, clean=-10)), (10, '', dict(yaw=-120, lean=-52, clean=-24, hlean=-30, L=(60, 20, 20), R=(-52, -20, 40), l=(18, -14, 50), r=(-12, 24, 72))), (22, '', dict(yaw=-270, lean=-74, clean=16, hlean=10, L=(66, 8, 14), R=(-60, 20, 26), l=(20, 30, 40), r=(-16, -6, 66))), (36, '.', dict(yaw=-360, lean=-80, clean=36, hlean=30, L=(36, 60, 22), R=(-38, 46, 30), l=(12, 54, 40), r=(-10, 38, 24))), tumble=1)
c('A_BACK', BR, (0, '', dict(UP, lean=6, clean=30, hlean=6, L=(14, -6, 44), R=(-14, -10, 42), l=(10, 14, 34), r=(-10, 8, 26))), (6, '', dict(lean=-20, clean=52, hlean=44, L=(14, -4, 56), R=(-16, -8, 54), l=(10, 34, 50), r=(-10, 22, 44))), (15, '', dict(lean=-56, clean=16, hlean=-22, L=(36, 6, 44), R=(-34, -4, 46), l=(12, 22, 56), r=(-10, 34, 44))), (26, '.', dict(lean=-84, clean=14, hlean=26, L=(54, 14, 22), R=(-56, 2, 26), l=(12, 16, 44), r=(-10, 24, 34))), tumble=1)
LIE = dict(TU, py=-86, lean=-90, clean=2, hlean=4, hyaw=22, L=(36, -26, 3, 50), R=(-42, -4, 3, 50), l=(14, 0, 1, 24, 30), r=(-11, 10, 9, -10, 16, 16))
SIDE_ = dict(TU, yaw=98, py=-82, lean=-90, clean=22, hlean=14, L=(2, 34, 22, 30), R=(-2, -18, 34, 40), l=(8, 3, 6, 90, 20), r=(-3, 16, 26, 90, 20))
FACE_ = dict(TU, py=-85, clean=-2, hlean=-6, hyaw=60, L=(34, 14, 6, 50), R=(-40, -10, 6, 50), l=(13, 2, 0, 0, 70), r=(-12, 8, -4, -10, 70))
# four ways to come down. What is lowest arrives first; the rest follows with its own weight: hips, chest, head, and the heels last
c('LAND_BACK', BR, (0, '!', dict(LIE, hyaw=0, clean=16, hlean=30, py=-84, L=(44, 14, 34), R=(-48, 4, 30), l=(12, 8, 36), r=(-10, 4, 27))), (4, '', dict(clean=-4, hlean=-16, L=(50, 0, 18), R=(-54, -4, 16), l=(12, 4, 28), r=(-11, 2, 17))), (7, '', dict(py=-78, lean=-86, l=(13, 1, 15), r=(-11, 1, 5))), (10, '!', dict(py=-86, lean=-90, L=(46, -14, 3), R=(-50, -4, 3), l=(13, 0, 1), r=(-11, 0, 1))), (13, '', dict(l=(13, 2, 6), r=(-11, 3, 4), hlean=8)), (17, '!', dict(l=(13, 0, 1), r=(-11, 1, 1), hlean=2)), (34, '.', LIE), tumble=1)
c('LAND_SIDE', BR, (0, '!', dict(SIDE_, yaw=74, py=-79, clean=26, hlean=26, L=(16, 30, 30), R=(-40, 4, 34), l=(9, 8, 16), r=(-30, 12, 24))), (5, '', dict(yaw=82, py=-75, hlean=0, R=(-44, -4, 30), l=(9, 5, 10), r=(-30, 10, 26))), (11, '!', dict(yaw=104, py=-82, R=(-4, -14, 40), r=(-5, 14, 30), l=(8, 3, 6))), (15, '', dict(yaw=108, r=(-9, 15, 30), hlean=18)), (20, '!', dict(yaw=106, r=(-3, 16, 28))), (38, '.', SIDE_), tumble=1)
c('LAND_AWAY', BR, (0, '!', dict(FACE_, yaw=180, hyaw=0, hlean=-30, clean=-10, py=-80, lean=-86, L=(30, 24, 30), R=(-32, 16, 32), l=(12, 6, -30), r=(-12, 10, -40))), (5, '', dict(clean=8, hlean=6, py=-78, hyaw=30, L=(34, 20, 14), R=(-38, 10, 14), l=(12, 4, -24), r=(-12, 6, -30))), (11, '!', dict(py=-85, lean=-90, clean=-2, l=(13, 2, 0), r=(-12, 4, -6))), (15, '', dict(l=(13, 3, -5), r=(-12, 6, -2), hyaw=56)), (19, '!', dict(l=(13, 2, 0), r=(-12, 6, 0))), (36, '.', dict(FACE_, yaw=180, lean=-90)), tumble=1)
c('LAND_SLIDE', BR, (0, '!', dict(LIE, hyaw=-20, yaw=30, lean=-106, py=-68, clean=30, hlean=40, L=(50, 20, 24), R=(-44, 26, 24), l=(12, 16, 36), r=(-10, 22, 28))), (6, '', dict(lean=-101, py=-74, yaw=36, clean=20, L=(52, 28, 14), R=(-48, 26, 12), l=(12, 9, 26), r=(-10, 14, 27))), (11, '!', dict(lean=-90, py=-85, yaw=30, clean=4, hlean=-6, l=(13, 1, 3), r=(-10, 4, 10), R=(-52, 14, -10))), (15, '', dict(l=(13, 2, 7), r=(-11, 2, 4), hlean=10)), (19, '!', dict(l=(13, 0, 1), r=(-11, 2, 1), yaw=26)), (28, '', dict(yaw=20, R=(-50, 4, -14))), (44, '.', dict(LIE, yaw=16, hyaw=-24, L=(40, 26, 8), R=(-46, -14, -13), r=(-8, 14, 11, -10, 16, 16))), tumble=1)
c('DROP_FACE', BR, (0, '', dict(TU, py=-46, lean=12, clean=34, hlean=52, L=(8, -44, 12), R=(-8, -44, 12), l=(12, 0, 16, 0, 10, 20), r=(-12, 0, -6, 0, 40, 20))), (9, '', dict(py=-62, pz=10, lean=44, clean=24, hlean=40, l=(12, 2, -20, 0, 60), r=(-12, 2, -26, 0, 60), L=(24, -10, 40), R=(-24, -14, 38))), (16, '!', dict(py=-85, pz=26, lean=88, clean=-2, hlean=0, hyaw=30, l=(12, 4, -56, 0, 80), r=(-12, 6, -60, 0, 80), L=(30, 6, 30, 40), R=(-30, 2, 24, 40))), (20, '', dict(py=-83, l=(12, 8, -56), r=(-12, 10, -58))), (25, '!', dict(py=-85, l=(12, 3, -56), r=(-12, 3, -60), hyaw=56)))
c('LIE_FACE', BR, (0, '.', dict(TU, py=-85, pz=26, lean=88, clean=-2, hyaw=56, l=(12, 3, -56, 0, 80), r=(-12, 3, -60, 0, 80), L=(30, 6, 30, 40), R=(-30, 2, 24, 40))), (40, '.', dict(clean=-4)), (80, '.', dict(clean=-2)), loop=1)
c('RISE', BR, (0, '.', dict(TU, py=-86, lean=-90, hlean=-60, L=(26, -40, -10, 60), R=(-30, -30, -10, 60), l=(12, 4, 70, 0, -80), r=(-12, 6, 66, 0, -80))), (9, '', dict(py=-76, lean=-52, clean=20, hlean=-10, pz=-8, l=(12, 0, 34, 0, 0, 10), r=(-14, 10, 10, 0, 0, 10), L=(20, -46, -16), R=(-22, -46, -16))), (18, 'lr', dict(py=-54, lean=24, clean=20, hlean=16, pz=0, l=(12, 0, 22, 0, 0), r=(-14, 0, -26, -20, 40), L=(8, -30, 24, 20), R=(-6, -30, 20, 20))), (30, '.lr', dict(base=BR)))
c('RISE_SIDE', BR, (0, '.', dict(TU, yaw=92, tilt=-84, lean=4, py=-80, hlean=10, L=(0, 4, -30, 40), R=(20, -20, 0, 40), l=(4, 2, 52, 90, 20), r=(10, 6, 44, 90, 20))), (9, '', dict(yaw=58, tilt=-44, lean=26, py=-68, clean=16, L=(6, -40, -14), R=(14, -34, 16), l=(8, 0, 30, 40, 40), r=(-2, 2, 16, 30, 50))), (18, 'lr', dict(py=-52, yaw=0, tilt=-6, lean=26, clean=20, hlean=14, l=(12, 0, 20, 0, 0), r=(-14, 0, -20, -20, 40), L=(8, -30, 24, 20), R=(-6, -30, 20, 20))), (30, '.lr', dict(base=BR)))
c('RISE_AWAY', BR, (0, '.', dict(TU, yaw=180, py=-84, lean=86, hyaw=0, hlean=-10, L=(-30, -4, -16, 50), R=(30, -4, -16, 50), l=(-12, 3, 56, 180, 80), r=(12, 3, 58, 180, 80))), (9, '', dict(yaw=170, py=-66, lean=58, hlean=-10, L=(-22, -44, -20), R=(22, -44, -16), l=(-10, 2, 34, 170, 60), r=(10, 0, 12, 170, 30))), (18, 'l', dict(py=-50, yaw=70, lean=36, clean=18, hlean=0, l=(8, 0, 22, 30, 0), r=(4, 2, -10, 60, 40), L=(6, -36, 18), R=(-4, -36, 10))), (30, '.lr', dict(base=BR)))
c('RISE_FACE', BR, (0, '.', dict(TU, py=-84, pz=26, lean=86, hlean=-20, L=(28, -6, 16, 50), R=(-28, -6, 16, 50), l=(12, 3, -56, 0, 80), r=(-12, 3, -58, 0, 80))), (9, '', dict(py=-66, pz=10, lean=58, L=(20, -44, 18), R=(-20, -44, 16), l=(11, 2, -4, 0, 30), r=(-11, 2, -36, 0, 60))), (18, 'lr', dict(py=-52, pz=0, lean=28, clean=20, hlean=8, l=(12, 0, 22, 0, 0), r=(-14, 0, -26, -20, 40), L=(8, -30, 24, 20), R=(-6, -30, 20, 20))), (30, '.lr', dict(base=BR)))
c('WALL', BR, (0, '!', dict(TU, py=-4, lean=-8, clean=-22, hlean=-46, pz=-6, L=(40, 22, -4, 70), R=(-40, 26, -4, 70), l=(14, 6, 4, 0, 40), r=(-14, 4, -2, 0, 40))), (6, '.', dict(hlean=-20, clean=-10)), (22, '', dict(py=-16, lean=-2, clean=16, hlean=36, L=(24, -26, 8, 40), R=(-24, -24, 8, 40), l=(12, 0, 14, 0, 0), r=(-12, 0, 6, 0, 10))), (44, '.', dict(py=-46, lean=12, clean=34, hlean=52, L=(8, -44, 12), R=(-8, -44, 12), l=(12, 0, 16, 0, 10, 20), r=(-12, 0, -6, 0, 40, 20))))
# held and thrown
c('HELD', BR, (0, '', dict(TU, lean=-6, hlean=-10, L=(10, 4, 34, 30), R=(-10, 2, 34, 30))), (14, '.', dict(lean=-12, hlean=-30, clean=-8, l=(8, 8, 2, 0, 50), r=(-8, 6, -8, 0, 50))), (60, '.', dict(hlean=-20)), tumble=0)
c('THROWN', BR, (0, '', dict(UP, lean=-10)), (12, '', dict(lean=-80, hlean=-20, clean=-20, L=(30, 34, 0), R=(-30, 30, 0), l=(12, 20, 20), r=(-10, 14, 12))), (28, '.', dict(lean=-150, clean=10, hlean=20)), tumble=1)
# end of the round
c('KNEEL', BR, (0, '.lr', {}), (24, '.lr', dict(py=-30, clean=26, hlean=36, L=(4, -44, 8), R=(-2, -44, 8))), (50, '.', dict(py=-52, clean=24, hlean=44, l=(12, 0, 10, 0, 0), r=(-13, 0, -32, -20, 70))))
# outside a fight, for the endings: arms down, at ease
AT = base(py=-1, yaw=-8, lean=1, clean=1, hlean=2, L=(8, -49, 3, 12, 0), R=(-8, -49, 2, 12, 0), l=(10, 0, 3, 14, 0, 4), r=(-10, 0, -3, -14, 0, 4))
c('STAND', AT, (0, '.lr', {}), (45, '.lr', dict(py=-1.6, clean=-2, hlean=0)), (90, '.lr', dict(base=AT)), loop=1)
def _go(k):      # one step of a quiet walk: k 0..7, forty for a foot on the ground, 1.1 cm each
    f = lambda q: (22 - 11 * q, 0, 0) if q <= 4 else (-22 + (q - 4) * 11, (0, 7, 10, 6)[q - 4] if q > 4 else 0, 0); a, b = f(k % 8), f((k + 4) % 8); pit = lambda q: {4: 30, 5: 34, 6: 10, 7: -10, 0: -12}.get(q % 8, 0); sw = -15 * np.cos(k * np.pi / 4)
    return dict(py=-2.5 + 1.8 * np.sin(k * np.pi / 2 - np.pi / 2) , yaw=-5 * np.cos(k * np.pi / 4), cyaw=9 * np.cos(k * np.pi / 4), L=(9, -48, sw + 2, 12, 0), R=(-9, -48, -sw + 2, 12, 0), l=(8, a[1], a[0], 6, pit(k), 6), r=(-8, b[1], b[0], -6, pit(k + 4), 6))
c('STROLL', AT, *[(k * 10, '.', _go(k)) for k in range(9)], loop=1)
SI = base(py=-86, pz=-14, yaw=0, lean=-14, clean=34, hlean=12, L=(-2, -22, 36, 30, 0), R=(3, -24, 34, 30, 0), l=(11, 0, 38, 8, 0, 10), r=(-11, 0, 30, -8, 0, 10))
c('SIT', SI, (0, '.lr', {}), (60, '.lr', dict(clean=31, hlean=16)), (120, '.lr', dict(base=SI)), loop=1)
c('BR_WIN', BR, (0, '.lr', {}), (18, '.lr', dict(yaw=-10, cyaw=0, py=-14, clean=20, hlean=20, L=(10, -40, 8, 40), R=(-10, -40, 8, 40), l=(16, 0, 8, 10, 0), r=(-18, 0, -8, -20, 0))), (34, '!lr', dict(py=-2, lean=-4, clean=-14, hlean=-26, L=(34, 2, 16, 70, 20), R=(-34, 2, 16, 70, 20))), (70, '.lr', dict(hlean=-14, clean=-10)), (100, '.lr', dict(clean=-4, hlean=6, py=-3, L=(26, -34, 6, 50), R=(-26, -34, 6, 50))))
c('IL_WIN', IL, (0, '.lr', {}), (20, '.lr', dict(yaw=-70, cyaw=10, py=-2, hyaw=0, L=(8, -46, 4), R=(-4, -46, 0), l=(4, 0, 10, -30, 0), r=(-6, 0, -12, -80, 0))), (44, '.lr', dict(R=(6, 8, 20, 40, 60), hyaw=-20, hlean=-6)), (60, '!lr', dict(R=(-34, 12, 10, 60, 60), hyaw=-40)), (100, '.lr', dict(R=(-14, -44, 0, 20, 20), hyaw=-10, hlean=-4)))
c('BR_INTRO', BR, (0, '.lr', dict(yaw=0, py=-3, clean=16, hlean=26, L=(-8, -26, 22, 40), R=(8, -26, 24, 40))), (24, '!lr', dict(R=(12, -22, 24), L=(-10, -22, 22), hlean=0, clean=6)), (40, '.lr', dict(R=(16, -20, 22))), (64, '.lr', dict(base=BR)))
c('IL_INTRO', IL, (0, '.lr', dict(yaw=-80, py=-1, hyaw=-40, L=(8, -48, 2), R=(-2, -46, -4), l=(2, 0, 8, -40, 0), r=(-4, 0, -8, -80, 0))), (20, '', dict(hyaw=0, l=(4, 60, 50, 0, 20), yaw=-60, lean=-14, L=(10, -30, 20), R=(0, -30, -10))), (32, '!r', dict(l=(4, 150, 60, 0, -10), lean=-34, tilt=10)), (48, 'r', dict(l=(4, 60, 40, 0, 20), lean=-10)), (64, '.lr', dict(base=IL)))

# ---------------------------------------------------------------- moves
REACT = 'NONE BACK LEFT RIGHT BODY LEG STAGGER CRUMPLE LAUNCH KNOCK SPIN SLAM'.split()
HT = {'H': 0, 'M': 1, 'L': 2, 'U': 3}
LIMB = {'L': 0, 'R': 1, 'l': 2, 'r': 3, 'both': 4, 'body': 5}
MV = []; MI = {}
F_HOMING, F_ARMOUR, F_CHARGE, F_AIR, F_RING, F_FAR, F_HOPS, F_THROW, F_SUPER, F_EVADE = [1 << i for i in range(10)]
def mv(who, key, title, clip, s, a, r, ht, dmg, reach, react, adv, blk, limb, power=0, push=20, fwd=(0, 0, 0), flags=0, width=360, lift=0, cancel=0):
    """key: the buttons; adv / blk: sixtieths the attacker is free before the other, on a hit / a block; fwd: from, to, millimetres"""
    MI[(who, key)] = len(MV); MV.append(dict(who=who, key=key, title=title, clip=C.names.index(clip), s=s, a=a, r=r, ht=HT[ht], dmg=dmg, reach=reach, react=REACT.index(react), adv=adv, blk=blk, limb=LIMB[limb], power=power, push=push, f0=fwd[0], f1=fwd[1], fd=fwd[2], flags=flags, width=width, lift=lift, cancel=cancel or (s + a + 3)))
def att(name, who, s, a, r, wind, hit, follow=None, back=None, feet='lr', wf=None, start=None, tw=None, hf=None, tumble=0, turn=0, over=0):
    """wind up, snap, follow through, come back. feet: which stand all along; hf: which stand from the hit on"""
    B = BASE[who]; hf = feet if hf is None else hf; k = [(0, 'lr' if feet == 'lr' else feet, start or {})]; k.append((tw or max(3, int(s * .52)), '.' + (wf if wf is not None else feet), wind)); k.append((s, '!' + hf, hit)); k.append((s + a + 1, '.' + hf, follow or {}))
    if back is not None: k.append((s + a + int(r * .45), '' + hf, back))
    e = dict(base=B)      # turn / over: it ends a whole turn on, or a whole somersault back, and does not unwind
    if turn: q = list(B); e = dict(base=q, yaw=q[3] * 4 + 360, l=(None, None, None, q[25] * 3 + 360), r=(None, None, None, q[31] * 3 + 360))
    if over: e['lean'] = B[4] * 3 - 360
    k.append((s + a + r, '.lr', e)); C.clip(name, B, *k, tumble=3 if over else 2, lead=4 if s >= 19 else 3 if s >= 16 else 2)
TK = dict(Lb=(-4, -4, 25, 30, 40), Rb=(5, -6, 25, 30, 40))      # arms close to the body: it turns faster
def spin(name, who, end, turns, *keys, lead=3):
    """a whole turn. It never stops on the way: coil the other way, step or pivot, the hips drag chest and limb round, strike in passing, a braking step takes up what is left"""
    q = list(BASE[who]); w = 360 * turns; e = dict(base=q, yaw=q[3] * 4 + w, l=(None, None, None, q[25] * 3 + w), r=(None, None, None, q[31] * 3 + w)); C.clip(name, BASE[who], *keys, (end, '.lr', e), tumble=2, lead=lead)
jab = lambda n, w, s, r, **k: att(n, w, s, 2, r, dict(cyaw=4, L=(-2, -3, 20), lean=0), dict(yaw=-46, cyaw=-22, lean=10, clean=6, L=(-5, 5, 58, 30, 80), R=(13, 2, 18), pz=8, hyaw=0), **k)
cross = lambda n, w, s, r, **k: att(n, w, s, 2, r, dict(yaw=-40, cyaw=-16, R=(6, 0, 6, 20), L=(-6, 4, 28)), dict(yaw=14, cyaw=26, lean=12, clean=8, R=(6, 4, 60, 30, 80), L=(-10, 2, 14), pz=13, r=(-13, 0, -28, -16, 38), hyaw=0), dict(cyaw=30), **k)

# ------------ Brack: fists, elbows, weight
jab('BR_A', 'BR', 10, 12); cross('BR_AA', 'BR', 11, 16)
att('BR_AAR', 'BR', 17, 3, 26, dict(yaw=-52, cyaw=-34, lean=-12, clean=-10, R=(-14, 38, -10, 40, 40), L=(-4, 8, 40), pz=-8, py=-4), dict(yaw=26, cyaw=28, lean=30, clean=26, hlean=20, R=(16, -14, 50, 40, 60), L=(-6, -8, 4), pz=22, py=-26, r=(-13, 0, -26, -10, 50)), dict(R=(22, -40, 36), clean=34, cyaw=36))
att('BR_AB', 'BR', 14, 2, 18, dict(yaw=-10, r=(-13, 30, -6, 0, 60, 10), lean=-4, py=-6, L=(-8, 6, 26), R=(10, 4, 20)), dict(yaw=22, r=(-4, 74, 28, 0, 40, 10), pz=16, lean=-14, clean=14, py=0, L=(-8, -14, 30), R=(8, -16, 26)), feet='l')
att('BR_B', 'BR', 15, 3, 19, dict(yaw=-14, r=(-11, 50, 6, 0, 10, 14), lean=-4, clean=10, py=-6), dict(yaw=24, r=(-2, 96, 88, 0, -10, 8), lean=-24, clean=22, pz=12, py=-3, L=(4, -18, 26), R=(4, -30, -8)), dict(r=(-2, 92, 90)), dict(r=(-8, 46, 20, 0, 20, 14), lean=-4), feet='l')
att('BR_BB', 'BR', 18, 3, 24, dict(yaw=-70, l=(6, 44, 6, -30, 10, 20), lean=0, py=-10), dict(yaw=-86, l=(2, 100, 92, -60, -6, 0), lean=-6, tilt=26, ctilt=-14, pz=14, py=-2, L=(4, -26, 14), R=(12, -4, 16)), dict(l=(2, 96, 94)), dict(l=(6, 40, 30, -30, 0, 10), tilt=6), feet='r')
att('BR_R', 'BR', 24, 4, 28, dict(yaw=-64, cyaw=-40, lean=-10, clean=-4, py=-20, R=(-26, 4, -34, 50, 20), L=(-4, 4, 42), pz=-10, r=(-15, 0, -32, -70, 0)), dict(yaw=30, cyaw=34, lean=20, clean=12, hlean=10, py=-22, pz=30, R=(10, 0, 60, 60, 80), L=(-14, -6, -6), l=(9, 0, 44, 0, 0), r=(-13, 0, -26, -6, 52)), dict(cyaw=46, R=(26, -2, 52)), tw=15, feet='r', hf='lr')
att('BR_FA', 'BR', 14, 3, 18, dict(yaw=-54, cyaw=-20, py=-22, R=(-18, -30, -10, 40, 10), clean=16, tilt=-8), dict(yaw=22, cyaw=26, py=-24, lean=16, clean=18, R=(12, -28, 46, 50, 40), L=(-8, 8, 20), pz=20, l=(9, 0, 34), r=(-13, 0, -26, -10, 46)), dict(cyaw=36, R=(22, -26, 40)), feet='r', hf='lr')
att('BR_FAA', 'BR', 15, 3, 24, dict(yaw=16, cyaw=30, py=-34, L=(10, -46, 6, 20, 0), lean=12, clean=22, l=(9, 0, 34)), dict(yaw=-48, cyaw=-30, py=2, lean=-6, clean=-12, hlean=-10, L=(-14, 30, 36, 10, -40), R=(12, -4, 10), pz=16, l=(9, 0, 34, -20, 30)), dict(L=(-20, 44, 18), clean=-18))
att('BR_FB', 'BR', 17, 3, 22, dict(yaw=-10, r=(-9, 66, 10, 0, 0, 20), lean=-8, py=-4, R=(6, -10, 10)), dict(yaw=10, r=(-4, 22, 70, 0, -10, 8), lean=18, clean=20, pz=26, py=-26, l=(9, 0, 10), L=(-6, -4, 30), R=(8, -22, 0)), dict(r=(-4, 0, 66, 0, 0), py=-30), feet='l')
att('BR_FR', 'BR', 20, 5, 28, dict(yaw=-60, cyaw=-10, lean=10, py=-34, R=(0, -20, 6), L=(-10, -10, 16, 60), pz=-12), dict(yaw=-78, cyaw=-12, lean=34, tilt=-10, py=-26, pz=40, L=(-20, -20, 6, 80), R=(12, -14, 18), l=(9, 0, 56, -30), r=(-13, 0, -14, -40, 60), hlean=14), dict(pz=46), tw=11, feet='r', hf='l')
att('BR_KA', 'BR', 14, 3, 20, dict(yaw=10, cyaw=30, L=(-30, 6, 6, 60, 60), lean=-2), dict(yaw=-60, cyaw=-34, L=(26, 4, 50, 80, -40), R=(10, -6, 10), lean=4, pz=10), dict(cyaw=-46, L=(40, 0, 34)), dict(L=(10, -8, 34)))
att('BR_KAR', 'BR', 19, 4, 27, dict(yaw=-50, cyaw=-40, R=(-30, 26, -14, 60, 20), lean=-8, py=-6), dict(yaw=34, cyaw=40, lean=24, clean=18, R=(20, -10, 52, 70, 70), L=(-12, -8, 0), pz=24, py=-24, r=(-13, 0, -24, 0, 54), hlean=16), dict(cyaw=54, R=(38, -26, 36)))
att('BR_KB', 'BR', 13, 3, 18, dict(yaw=-16, r=(-11, 30, -14, 0, 60, 14), py=-10, L=(-8, 10, 36), R=(8, 10, 36)), dict(yaw=26, r=(-6, 62, 22, 0, 60, 6), pz=22, py=2, lean=-10, clean=20, L=(-6, -18, 20), R=(6, -18, 20)), feet='l')
att('BR_KR', 'BR', 28, 4, 30, dict(yaw=-70, cyaw=-30, py=-42, lean=14, clean=20, R=(-20, -50, -14, 20, 0), L=(-8, 10, 24, 20, 60), pz=-10), dict(yaw=36, cyaw=22, py=6, lean=-10, clean=-14, hlean=-14, R=(12, 42, 34, 10, -60), L=(-14, -20, 0), pz=26, l=(9, 0, 30), r=(-13, 0, -14, -6, 56)), dict(R=(14, 58, 12), clean=-22), tw=18)
att('BR_DA', 'BR', 12, 2, 14, dict(base=CR, cyaw=6, L=(-2, 2, 18)), dict(yaw=-46, cyaw=-20, L=(-4, 0, 58, 30, 80), pz=8), start=dict(base=CR))
att('BR_DB', 'BR', 16, 3, 20, dict(yaw=-50, py=-26, r=(-22, 8, -30, -40, 30), clean=14), dict(yaw=30, py=-34, r=(-2, 14, 74, 40, 30, 10), lean=-8, clean=24, pz=6, L=(-6, -14, 28), R=(-14, -20, -8)), dict(r=(18, 14, 64, 60)), feet='l')
att('BR_DR', 'BR', 16, 3, 30, dict(yaw=-52, cyaw=-22, py=-46, lean=20, clean=24, R=(-14, -52, -6, 20, 0), L=(-8, 4, 26)), dict(yaw=30, cyaw=24, py=8, lean=-4, clean=-14, hlean=-20, R=(12, 44, 30, 0, -60), L=(-16, -26, -4), pz=22, l=(9, 0, 30, -8, 20), r=(-13, 0, -14, -10, 58)), dict(R=(12, 60, 8), clean=-24, py=10), feet='r', hf='lr')
att('BR_UA', 'BR', 26, 4, 20, dict(py=4, clean=-20, hlean=0, L=(6, 44, 0, 40), R=(-6, 46, -2, 40), l=(9, 40, 6, 0, 50, 10), r=(-11, 34, -16, 0, 60, 10)), dict(py=-26, clean=40, lean=24, hlean=24, L=(4, -20, 46, 30), R=(-4, -20, 48, 30), l=(9, 0, 30), r=(-13, 0, -24, -20, 40), pz=20), dict(L=(6, -44, 34), R=(-6, -44, 36)), feet='', hf='lr', tw=16)
att('BR_UB', 'BR', 22, 5, 26, dict(TU, py=0, lean=-20, l=(9, 60, 24, 0, -20, 20), r=(-9, 56, 20, 0, -20, 20), clean=30, L=(16, -6, 26), R=(-16, -6, 26)), dict(lean=-64, l=(9, 104, 88, 0, -20), r=(-9, 104, 88, 0, -20), pz=10, py=4, clean=10, hlean=10, L=(30, -6, 0), R=(-30, -6, 0)), dict(lean=-70), dict(py=-50, lean=-20, l=(12, 4, 20), r=(-12, 4, -10), clean=20), feet='', hf='', tw=14)
att('BR_UR', 'BR', 30, 5, 32, dict(py=8, clean=-28, lean=-10, hlean=-6, L=(4, 50, -12, 30), R=(-4, 52, -12, 30), l=(9, 50, -6, 0, 60, 10), r=(-11, 48, -24, 0, 70, 10)), dict(py=-52, clean=46, lean=34, hlean=30, L=(4, -44, 38, 30), R=(-4, -44, 38, 30), l=(16, 0, 22, 10, 0, 30), r=(-18, 0, -14, -20, 40, 30), pz=6), dict(py=-56), feet='', hf='lr', tw=20)
att('BR_RA', 'BR', 14, 4, 24, dict(RL, yaw=-30, cyaw=-20, R=(-34, 0, -10, 80)), dict(yaw=30, cyaw=30, R=(-24, 4, 46, 90), lean=8, pz=20, L=(-6, -14, -8), l=(9, 0, 30), r=(-13, 0, -20, -10, 50)), dict(R=(4, 2, 54), cyaw=46), feet='', hf='l')
att('BR_RB', 'BR', 16, 4, 24, dict(yaw=-10, r=(-9, 60, 10, 0, 0, 14), lean=0, l=(9, 0, 10)), dict(yaw=20, r=(-2, 110, 92, 0, -20), lean=-26, clean=24, pz=24, py=0, L=(20, -8, 16), R=(-10, -24, -10)), dict(r=(-2, 104, 94)), feet='', hf='l')
att('BR_RR', 'BR', 18, 8, 34, dict(TU, py=-30, lean=40, L=(10, -10, 30), R=(-10, -10, 30), l=(9, 10, 10, 0, 40), r=(-9, 0, -30, 0, 60)), dict(py=-30, lean=74, hlean=30, pz=34, L=(12, 20, 40, 40), R=(-12, 20, 40, 40), l=(9, 22, -60, 0, 80), r=(-9, 14, -66, 0, 80)), dict(py=-56, lean=80), dict(py=-54, lean=24, l=(12, 0, 22), r=(-14, 0, -26, -20, 40)), feet='', hf='', tw=9)
att('BR_SA', 'BR', 15, 3, 18, dict(yaw=10, cyaw=26, L=(-26, -10, -6, 50), py=-18), dict(yaw=-50, cyaw=-34, L=(12, -4, 48, 70, 60), lean=12, py=-18, pz=16, R=(12, 0, 16)), dict(cyaw=-46, L=(28, -6, 36)))
spin('BR_SB', 'BR', 46, 1, (0, 'lr', {}), (7, '.lr', dict(yaw=-66, py=-46, clean=24, lean=10, r=(-20, 0, -34, -60, 30), Lb=(12, -10, 22), Rb=(-16, -14, 6))), (18, '!l', dict(yaw=54, cyaw=-14, py=-58, lean=-6, clean=26, r=(-8, 6, 84, 62, 20, 0), l=(8, 0, 4, 60, 34, 30), Lb=(20, -38, 0, 20), Rb=(-20, -22, 4))), (24, 'l', dict(yaw=132, py=-58, lean=6, r=(70, 6, 30, 150, 20, 0), l=(8, 0, 4, 124, 40, 30))), (33, '', dict(yaw=250, cyaw=0, py=-42, lean=16, clean=20, r=(4, 4, -32, 262, 20, 10), l=(8, 0, 14, 262, 20, 20), Lb=(-4, -10, 24), Rb=(6, -10, 24))), (40, 'lr', dict(yaw=336, py=-24, lean=10, l=(10, 0, 22, 352, 0), r=(-14, 0, -28, 310, 14))))
spin('BR_SR', 'BR', 53, -1, (0, 'lr', {}), (6, '.lr', dict(yaw=-4, cyaw=16, py=-22, lean=10, clean=14, Lb=(14, 0, 26), Rb=(-4, -20, 18))), (14, 'l', dict(yaw=-136, cyaw=-4, py=-18, lean=8, clean=10, l=(8, 0, 14, -124, 24), r=(6, 6, 24, -150, 10), Rb=(8, -10, 26, 40, 40), Lb=(-4, -6, 24))), (22, '!lr', dict(yaw=-238, cyaw=-26, py=-22, lean=6, ctilt=-8, l=(10, 0, 0, -190, 36), r=(-4, 0, 42, -240, 0, 10), Rb=(-58, 6, 12, 20, 40), Lb=(20, -16, 10))),
  (28, 'r', dict(yaw=-292, cyaw=-34, py=-26, lean=10, clean=14, Rb=(-50, -24, -12, 20, 40), l=(14, 4, -14, -270, 30), r=(-4, 0, 40, -284, 20))), (39, 'lr', dict(yaw=-396, cyaw=-10, py=-26, lean=14, clean=20, ctilt=0, l=(11, 0, 26, -372, 0, 10), r=(-15, 0, -26, -410, 20, 10), Rb=(-20, -26, 8), Lb=(4, -8, 26))), (46, 'lr', dict(yaw=-398, py=-14, clean=8)))
att('BR_Q1', 'BR', 20, 4, 30, dict(yaw=-70, cyaw=-34, py=-40, lean=24, clean=12, R=(-20, -26, -30, 40), L=(-6, 0, 38), l=(9, 0, 40)), dict(yaw=36, cyaw=30, py=-30, lean=26, clean=10, hlean=0, R=(10, -16, 62, 40, 80), L=(-16, -10, -16), pz=40, l=(9, 0, 60), r=(-13, 0, -14, -4, 56)), dict(cyaw=36, pz=44), tw=12, feet='r', hf='l')
att('BR_Q2', 'BR', 26, 6, 32, dict(yaw=-50, cyaw=-30, py=4, lean=-12, clean=-14, R=(-16, 50, -14, 30), L=(-6, 0, 34)), dict(yaw=20, cyaw=20, py=-58, lean=34, clean=40, hlean=10, R=(8, -54, 34, 20), L=(-10, -6, -4), pz=14, l=(14, 0, 30, 10, 0, 20), r=(-14, 0, -26, -20, 60)), dict(py=-60), tw=15)
c('BR_THROW', BR, (0, 'lr', {}), (8, '', dict(L=(6, 0, 44, 40), R=(-4, 0, 44, 40), pz=12, yaw=-10, cyaw=0)), (12, '!lr', dict(L=(-14, -14, 40, 60), R=(14, -14, 40, 60), pz=14, py=-22)), (30, '.lr', dict(py=-2, lean=-10, clean=-18, L=(-12, 24, 20, 60), R=(12, 24, 20, 60), hlean=-10)), (44, '!lr', dict(py=-40, lean=30, clean=44, hlean=30, L=(-6, -36, 44, 40), R=(6, -36, 44, 40), pz=16)), (58, '.lr', dict(py=-42)), (78, '.lr', dict(base=BR)), tumble=2, lead=3)
c('BR_SUPER', BR, (0, '.lr', {}), (20, '.lr', dict(py=-4, clean=-26, lean=-8, hlean=-30, yaw=0, cyaw=0, L=(20, 44, -10, 40), R=(-20, 46, -10, 40), l=(18, 0, 14, 10, 0), r=(-20, 0, -16, -20, 0))), (28, '!lr', dict(py=-58, clean=44, lean=36, hlean=24, L=(4, -48, 36, 30), R=(-4, -48, 36, 30), l=(20, 0, 20, 20, 0, 30), r=(-22, 0, -14, -30, 40, 30))), (74, '.lr', dict(py=-60, hlean=-4)),
  (92, '', dict(py=10, clean=-30, lean=-14, L=(6, 54, -16, 30), R=(-6, 56, -16, 30), l=(9, 40, 0, 0, 60, 10), r=(-11, 40, -20, 0, 60, 10))), (104, '.', dict(py=16, clean=-36)), (112, '!lr', dict(py=-56, clean=48, lean=38, hlean=30, pz=20, L=(4, -46, 40, 30), R=(-4, -46, 40, 30), l=(16, 0, 26, 10, 0, 30), r=(-18, 0, -14, -20, 40, 30))), (140, '.lr', dict(py=-58)), (170, '.lr', dict(base=BR)), tumble=2, lead=3)

# ------------ Ilve: long legs, turns, quick feet
jab('IL_A', 'IL', 10, 11); cross('IL_AA', 'IL', 10, 14)
K_HIGH = dict(l=(4, 0, 18, 66, 12), yaw=52, r=(6, 152, 80, 60, 20, 60), lean=-30, tilt=-16, clean=14, py=0, pz=8, L=(6, -16, 24, 20), R=(-22, -40, -10, 20), hlean=0)
att('IL_AAB', 'IL', 16, 3, 22, dict(yaw=-10, r=(-16, 76, -6, 10, 50, 50), lean=-10, L=(-4, 6, 26), R=(8, 0, 20)), K_HIGH, dict(yaw=70, r=(24, 146, 66, 80)), dict(yaw=30, r=(4, 60, 26, 30, 30, 20), lean=-6, tilt=-4), feet='l')
att('IL_AB', 'IL', 14, 2, 17, dict(yaw=-10, r=(-20, 14, -14, -10, 30, 20)), dict(yaw=40, r=(4, 28, 74, 50, 30, 30), lean=-14, clean=16, pz=4, L=(4, -8, 28), R=(-20, -26, -4)), dict(r=(22, 26, 62, 70)), feet='l')
att('IL_B', 'IL', 14, 3, 20, dict(yaw=0, r=(-16, 80, -2, 10, 50, 50), lean=-10), K_HIGH, dict(yaw=72, r=(26, 146, 64, 80)), dict(yaw=30, r=(4, 60, 26, 30, 30, 20), lean=-6, tilt=-4), feet='l')
spin('IL_BB', 'IL', 43, 1, (0, 'l', dict(yaw=40, r=(6, 24, 40, 60, 10), l=(4, 0, 18, 60))), (5, 'r', dict(TK, yaw=92, py=-13, lean=4, r=(8, 0, 30, 110, 0, 10), l=(4, 3, 10, 100, 30, 10))), (11, 'r', dict(yaw=158, py=-9, lean=16, clean=10, r=(8, 0, 28, 160, 20, 10), l=(2, 44, 18, 170, 30, 20))), (18, '!r', dict(yaw=196, py=-3, lean=56, clean=-14, l=(2, 108, 100, 190, -20, 0), r=(6, 0, 24, 190, 10, 6), Lb=(16, -16, 22), Rb=(-24, -10, 6))), (21, '.r', dict(l=(2, 106, 102), yaw=200)), (29, 'r', dict(TK, yaw=268, lean=18, clean=6, l=(8, 34, 34, 270, 10, 10), r=(6, 0, 18, 262, 20))), (36, 'lr', dict(yaw=326, py=-18, lean=8, l=(5, 0, 24, 342, 0), r=(-8, 0, -24, 300, 10))))
att('IL_BBR', 'IL', 22, 4, 26, dict(yaw=-10, l=(2, 170, 40, 0, 40, 0), r=(-9, 0, -20, -60, 0), lean=-26, py=0), dict(yaw=-20, l=(2, 30, 74, 0, 20, 0), lean=14, clean=24, py=-16, pz=24, hlean=16, L=(16, -10, 10), R=(-6, -20, -8)), dict(l=(4, 0, 60, 0, 0), py=-24), feet='r', hf='r', tw=14)
spin('IL_R', 'IL', 52, -1, (0, 'lr', {}), (5, '.lr', dict(yaw=-18, cyaw=12, py=-17, lean=8, clean=10, Lb=(12, -2, 24), Rb=(-12, -10, 12))), (11, '', dict(TK, yaw=-128, cyaw=-10, py=-12, lean=4, l=(2, 0, 14, -118, 30), r=(-6, 8, -4, -140, 40, 10))), (16, '', dict(yaw=-206, py=6, lean=0, tilt=-14, l=(2, 14, 8, -190, 55, 10), r=(-8, 62, 2, -215, 30, 20), Rb=(-6, -8, 22))),
  (18, '', dict(yaw=-232, py=14, tilt=-14, r=(-20, 96, 44, -250, 30, 20))), (22, '!', dict(yaw=-268, cyaw=10, py=15, pz=12, tilt=-24, ctilt=-8, clean=2, r=(2, 126, 108, -290, 0, 0), l=(4, 48, -14, -255, 50, 40), Lb=(34, 8, 8), Rb=(-24, -26, -14))), (25, '', dict(yaw=-290, r=(16, 124, 104, -310, 0, 0), tilt=-22)), (30, '', dict(yaw=-336, py=4, tilt=-12, r=(40, 80, 44, -350, 20), l=(6, 26, 4, -330, 30, 20))), (35, 'lr', dict(yaw=-378, py=-30, tilt=0, ctilt=0, lean=14, clean=16, r=(-13, 0, -24, -416, 20, 10), l=(8, 0, 20, -372, 0, 10), Lb=(16, -14, 22), Rb=(-20, -6, 10))), (42, 'lr', dict(yaw=-412, py=-18, lean=4, clean=8, Lb=(4, -8, 28), Rb=(6, -8, 24))))
att('IL_FA', 'IL', 13, 3, 17, dict(yaw=-50, R=(-4, 0, 0, 60, 20), py=-14), dict(yaw=30, cyaw=20, R=(18, 2, 24, 90, 60), lean=14, clean=6, py=-18, pz=28, l=(4, 0, 38), r=(-9, 0, -18, -20, 46), L=(-6, -14, 8)), feet='r', hf='l')
att('IL_FAB', 'IL', 16, 3, 21, dict(yaw=10, r=(-9, 60, 4, 0, 30, 10), lean=-6), dict(yaw=20, r=(-2, 128, 84, 0, -20, 0), lean=-34, clean=20, py=2, pz=8, L=(8, -14, 22), R=(-10, -30, -8)), dict(r=(-2, 124, 86)), dict(r=(-6, 50, 26, 0, 20, 10), lean=-4), feet='l')
SIDE = dict(yaw=-92, cyaw=10, l=(0, 112, 100, -70, 0, 0), lean=-4, tilt=44, ctilt=-18, py=-1, pz=14, hyaw=0, L=(10, -30, 10), R=(4, 4, 18))
att('IL_FB', 'IL', 15, 3, 20, dict(yaw=-80, l=(2, 70, 10, -50, 20, 30), tilt=10, lean=0), SIDE, dict(pz=16), dict(l=(2, 60, 20, -40, 20, 20), tilt=10), feet='r')
att('IL_FR', 'IL', 21, 6, 28, dict(yaw=-70, py=-30, l=(6, 30, 20, -40, 20, 30), r=(-6, 0, -26, -70, 30), L=(0, -20, 20)), dict(SIDE, tilt=62, py=26, pz=24, l=(0, 128, 108, -80, 0, 0), r=(-8, 80, -8, -60, 60, 30)), dict(pz=28), dict(yaw=-60, py=-34, tilt=6, l=(6, 0, 26, -14, 0), r=(-9, 0, -26, -60, 20)), feet='', hf='', tw=10)
spin('IL_KA', 'IL', 39, -1, (0, 'lr', {}), (4, '.lr', dict(yaw=-22, cyaw=12, py=-14, clean=8, Lb=(10, -2, 24), Rb=(0, -4, 22))), (9, 'l', dict(TK, yaw=-132, cyaw=-6, py=-12, l=(4, 0, 10, -120, 24), r=(4, 5, 16, -150, 20))), (16, '!lr', dict(yaw=-240, cyaw=-22, py=-10, lean=0, ctilt=-6, l=(6, 0, 0, -190, 30), r=(-4, 0, 32, -240, 0), Rb=(-58, 4, 10, 20, 40), Lb=(18, -10, 14))), (21, 'r', dict(yaw=-300, cyaw=-26, Rb=(-50, -4, -10, 20, 40), l=(10, 5, -8, -280, 30), r=(-4, 0, 30, -290, 10))), (29, 'lr', dict(yaw=-396, cyaw=-6, py=-16, clean=12, ctilt=0, l=(6, 0, 22, -372, 0), r=(-10, 0, -24, -420, 20), Rb=(-16, -14, 12), Lb=(6, -8, 26))))
att('IL_KB', 'IL', 17, 4, 21, dict(yaw=-30, lean=-26, r=(-10, 90, 10, -20, 30, 30), py=-6), dict(yaw=10, lean=-46, r=(-34, 156, 66, -40, 20, 40), clean=20, L=(10, -20, 20), R=(-14, -20, 6)), dict(r=(20, 158, 76, 10)), dict(r=(-4, 60, 20, 0, 30, 10), lean=-10), feet='l')
att('IL_KR', 'IL', 30, 5, 26, dict(yaw=-60, py=-44, lean=20, clean=20, pz=-12, l=(6, 0, 16), r=(-9, 0, -34, -60, 40), L=(-4, -20, 20), R=(6, -26, 10), hlean=0), dict(yaw=40, py=-30, lean=30, pz=20, R=(10, 0, 60, 40, 80), L=(-14, 10, -30, 50), l=(6, 0, 46), r=(-9, 6, -50, -10, 70)), dict(pz=30), tw=22, feet='lr', hf='')
att('IL_DA', 'IL', 11, 2, 13, dict(base=CR, cyaw=6, L=(-2, 2, 18)), dict(yaw=-46, cyaw=-20, L=(-4, 4, 58, 30, 80), pz=8), start=dict(base=CR))
spin('IL_DB', 'IL', 37, 1, (0, 'lr', dict(base=CR)), (6, '.l', dict(yaw=-52, py=-52, clean=26, r=(-22, 5, -26, -40, 30), Lb=(10, -20, 20), Rb=(-14, -24, 4))), (15, '!l', dict(yaw=66, cyaw=-16, py=-61, lean=-14, clean=18, r=(-2, 7, 90, 70, 20, 0), l=(6, 0, 0, 70, 40, 30), Lb=(18, -44, -6, 20), Rb=(-22, -26, 4))), (20, 'l', dict(yaw=150, py=-60, lean=0, r=(72, 7, 24, 160, 20, 0), l=(6, 0, 0, 140, 44, 30))), (28, '', dict(TK, yaw=262, cyaw=0, py=-44, lean=14, clean=18, r=(4, 4, -30, 270, 20, 10), l=(4, 0, 12, 270, 20, 20))), (33, 'lr', dict(yaw=322, py=-24, lean=10, l=(5, 0, 20, 344, 0), r=(-10, 0, -28, 300, 10))))
att('IL_DR', 'IL', 15, 4, 32, dict(yaw=-10, py=-48, lean=16, clean=20, r=(-9, 0, -30, 0, 50), L=(6, -30, 10), R=(-6, -30, -10)), dict(yaw=10, py=10, lean=-52, r=(-2, 168, 40, 0, 40, 0), l=(6, 20, 8, 0, 60, 10), clean=-14, hlean=-10, L=(30, -10, -10), R=(-30, -10, -10), pz=6), dict(py=30, lean=-130, r=(-4, 176, -20, 0, 50), l=(6, 70, 20, 0, 60, 20)), dict(py=10, lean=-300, r=(-9, 30, -10, 0, 40, 10), l=(6, 20, 12, 0, 30, 10), clean=20), feet='', tw=8, tumble=0, over=1)
att('IL_UA', 'IL', 24, 4, 18, dict(py=6, clean=-10, R=(-6, 44, 0, 40), L=(0, 0, 30), l=(6, 40, 14, 0, 40, 10), r=(-9, 30, -20, 0, 60)), dict(py=-22, clean=34, lean=20, yaw=20, R=(6, -20, 50, 40), L=(-6, -14, -10), l=(6, 0, 30), r=(-9, 0, -24, -20, 40), pz=14), feet='', hf='lr', tw=14)
spin('IL_UB', 'IL', 48, -1, (0, '', dict(py=-18, clean=16, Lb=(12, -30, -6), Rb=(-12, -30, -8))), (6, '', dict(yaw=-90, py=4, lean=-4, clean=0, l=(4, 14, 10, -80, 50, 10), r=(-8, 10, -8, -110, 50, 10), Lb=(6, 16, 24), Rb=(-4, 12, 24))), (14, '', dict(TK, yaw=-196, py=16, tilt=-16, l=(4, 44, 4, -190, 50, 30), r=(-8, 66, 0, -210, 40, 30))),
  (22, '!', dict(yaw=-268, py=20, tilt=-56, ctilt=18, r=(6, 142, 88, -300, 20, 0), l=(6, 66, -24, -250, 60, 40), Lb=(34, 14, 4), Rb=(-22, -28, -16))), (28, '', dict(yaw=-330, py=6, tilt=-26, r=(40, 100, 40, -350, 20), l=(6, 30, 6, -330, 30, 20))), (35, 'lr', dict(yaw=-384, py=-34, tilt=0, ctilt=0, lean=14, clean=20, r=(-13, 0, -24, -416, 20, 10), l=(8, 0, 20, -374, 0, 10), Lb=(16, -16, 20), Rb=(-20, -8, 10))), (41, 'lr', dict(yaw=-410, py=-20, lean=6, clean=10, Lb=(4, -8, 28), Rb=(6, -8, 24))))
att('IL_UR', 'IL', 30, 5, 28, dict(py=16, yaw=-10, l=(2, 178, 30, 0, 50), r=(-8, 60, -20, 0, 60, 20), lean=-34, clean=20, L=(26, 0, 0), R=(-24, 0, 0)), dict(py=-24, l=(2, 12, 76, 0, 10), r=(-9, 0, -26, -40, 50), lean=16, clean=28, hlean=20, pz=24, L=(30, 6, -10), R=(-26, 10, -14)), dict(l=(2, 0, 70, 0, 0), py=-32), feet='', hf='', tw=20)
att('IL_RA', 'IL', 13, 4, 22, dict(yaw=-50, R=(-4, 0, 0, 60), lean=10), dict(yaw=36, cyaw=20, R=(18, 4, 24, 90, 60), lean=16, pz=26, py=-14, l=(4, 0, 34), r=(-9, 0, -18, -10, 50)), feet='', hf='l')
att('IL_RB', 'IL', 16, 9, 24, dict(yaw=-40, py=-50, l=(6, 10, 30, 0, 0, 10), lean=-20), dict(yaw=-70, py=-78, lean=-40, l=(4, 8, 96, -30, -20, 0), r=(-10, 10, 10, -40, 30, 40), clean=30, L=(0, -10, 20), R=(-16, -36, -20)), dict(pz=6), dict(py=-54, lean=10, l=(12, 0, 24), r=(-13, 0, -24, -40, 38)), feet='', hf='')
att('IL_RR', 'IL', 18, 6, 26, dict(yaw=-20, py=-20, r=(-8, 20, 0, 0, 40), l=(6, 0, 0)), dict(yaw=10, py=26, lean=-24, r=(-4, 96, 36, 0, 60, 0), l=(6, 70, 20, 0, 60, 0), pz=26, clean=26, L=(-4, 10, 34), R=(4, 10, 34)), dict(py=20), dict(py=-26, lean=10, l=(6, 0, 22), r=(-9, 0, -26, -40, 20)), feet='', hf='', tw=9)
att('IL_SA', 'IL', 14, 3, 17, dict(yaw=10, cyaw=26, L=(-24, 0, -4, 60), py=-14), dict(yaw=-54, cyaw=-30, L=(4, 2, 54, 60, 60), lean=10, py=-14, pz=16), dict(cyaw=-40, L=(20, 0, 44)))
att('IL_SB', 'IL', 17, 3, 21, dict(yaw=0, r=(-22, 60, -6, 10, 50, 50), lean=-6), dict(K_HIGH, r=(6, 104, 84, 60, 20, 50), lean=-22), dict(yaw=72, r=(28, 100, 66, 80)), dict(yaw=30, r=(4, 50, 26, 30, 30, 20), lean=-4), feet='l')
spin('IL_SR', 'IL', 53, -1, (0, 'lr', {}), (5, '.lr', dict(yaw=-16, cyaw=14, py=-16, lean=8, clean=10, Lb=(12, -2, 24), Rb=(-12, -10, 12))), (11, 'l', dict(TK, yaw=-120, cyaw=-10, py=-14, lean=6, l=(4, 0, 12, -110, 20), r=(-8, 6, -10, -140, 40, 10))), (16, 'l', dict(yaw=-196, py=-6, tilt=-12, l=(4, 0, 12, -170, 20), r=(-10, 56, -4, -210, 30, 20), Rb=(-6, -8, 22))),
  (22, '!l', dict(yaw=-262, cyaw=8, py=-1, tilt=-42, ctilt=14, r=(4, 128, 86, -295, 10, 0), l=(4, 0, 12, -215, 14), Lb=(32, 6, 8), Rb=(-24, -24, -12))), (29, 'l', dict(yaw=-318, py=-4, tilt=-26, r=(48, 92, 34, -340, 10), l=(4, 0, 12, -280, 14))), (37, 'lr', dict(yaw=-380, py=-22, tilt=0, ctilt=0, lean=12, clean=14, r=(-12, 0, -26, -414, 20, 10), l=(6, 0, 16, -360, 0, 10), Lb=(14, -12, 22), Rb=(-18, -6, 12))), (44, 'lr', dict(yaw=-412, py=-12, lean=4, clean=6, Lb=(4, -8, 28), Rb=(6, -8, 24))))
att('IL_Q1', 'IL', 17, 4, 24, dict(yaw=-60, py=-34, l=(6, 20, 24, -30, 0, 20)), dict(SIDE, l=(0, 90, 100, -70, 0, 0), pz=20), dict(l=(0, 86, 100, -70)), feet='', hf='r')
att('IL_Q2', 'IL', 28, 5, 28, dict(yaw=-30, py=-2, r=(-9, 0, -26), l=(4, 90, 26, 0, 40, 10), lean=-10, R=(6, 48, 6, 30), L=(-6, 20, 30)), dict(yaw=0, py=-22, l=(8, 0, 40, 0, 0), lean=16, clean=26, R=(4, -20, 48, 30), L=(-14, -20, -14), pz=16, hlean=0), dict(clean=30), feet='r', hf='lr', tw=17)
c('IL_THROW', IL, (0, 'lr', {}), (8, '', dict(L=(4, 0, 46, 40), R=(-4, 0, 44, 40), pz=12, yaw=-10)), (12, '!lr', dict(L=(-8, 2, 42, 50), R=(8, 0, 40, 50), pz=14, py=-14)), (22, 'l', dict(r=(-6, 84, 34, 0, 60, 6), lean=-14, pz=20, py=-2, L=(-6, 6, 30, 50), R=(8, 4, 30, 50))), (31, '', dict(yaw=-50, r=(-14, 20, -20, -30, 30), lean=-6, clean=-16, py=2, L=(-10, 22, 30, 60), R=(8, 24, 30, 60))), (44, '!lr', dict(yaw=-20, py=-36, lean=34, clean=36, L=(-6, -34, 44, 30), R=(6, -34, 44, 30), r=(-13, 0, -30, -40, 40), l=(9, 0, 34, 0, 0), hlean=26, pz=16)), (58, '.lr', dict(py=-38)), (78, '.lr', dict(base=IL)), tumble=2, lead=3)
c('IL_SUPER', IL, (0, '.lr', {}), (18, '.lr', dict(yaw=-90, py=-2, hyaw=0, L=(4, 30, 30, 20), R=(-4, 30, 20, 20), clean=-6, hlean=-10, l=(3, 0, 8, -60, 0), r=(-4, 0, -8, -90, 0))), (28, '!lr', dict(L=(30, -20, 10, 30), R=(-30, -20, 0, 30), py=-20, clean=14, hlean=14)), (36, '.', dict(yaw=-70, py=-34, l=(6, 30, 20, -40, 20, 30))),
  (42, '!', dict(SIDE)), (48, '', dict(yaw=0, r=(-16, 80, -2, 10, 50, 50), l=(4, 0, 20, 0, 0), lean=-10, tilt=0, ctilt=0)), (54, '!', K_HIGH), (62, '', dict(yaw=130, tilt=0, r=(6, 0, 26, 130, 0), l=(2, 44, 16, 140, 30, 20), lean=10, clean=6)), (68, '!', dict(yaw=196, r=(6, 0, 22, 190), l=(2, 110, 98, 190, -20, 0), lean=54, clean=-12, pz=10)), (76, '', dict(yaw=330, r=(-9, 0, -30, 330, 40), l=(6, 0, 20, 340, 0), lean=16, py=-46, hyaw=0)), (84, '!', dict(yaw=370, py=14, lean=-52, r=(-2, 168, 40, 360, 40, 0), l=(6, 20, 8, 360, 60, 10), clean=-14, hlean=-10, L=(30, -10, -10), R=(-30, -10, -10))),
  (100, '.', dict(py=20, lean=-34, l=(2, 178, 30, 360, 50), r=(-8, 60, -20, 360, 60, 20), clean=20, L=(26, 0, 0), R=(-24, 0, 0))), (112, '!', dict(py=-26, l=(2, 4, 76, 360, 10), r=(-9, 0, -26, 320, 50), lean=16, clean=30, hlean=20, pz=24, L=(30, 6, -10), R=(-26, 10, -14))), (140, '.lr', dict(py=-34)), (170, '.lr', dict(yaw=316, l=(4, 0, 20, 346, 6), r=(-9, 0, -30, 298, 4), py=-6, lean=-2, cyaw=6, clean=4, hlean=2, pz=0, L=(0, -5, 31, 14, 30), R=(12, -6, 27, -10, 30))), tumble=2, lead=3)

B, I = 'BR', 'IL'
#   key     title                 clip      s  a  r  h  dmg reach react   adv blk limb pow push
mv(B, 'A', 'Iron Jab', 'BR_A', 10, 2, 12, 'H', 7, 1080, 'BACK', 7, 1, 'L')
mv(B, 'A A', 'Straight', 'BR_AA', 11, 2, 16, 'H', 10, 1120, 'BACK', 6, -1, 'R', fwd=(2, 11, 160))
mv(B, 'A A R', 'Down Tools', 'BR_AAR', 17, 3, 26, 'M', 20, 1150, 'CRUMPLE', 0, -10, 'R', 2, 40, (4, 17, 260))
mv(B, 'A B', 'Kneecap', 'BR_AB', 14, 2, 18, 'M', 13, 1000, 'BODY', 5, -6, 'r', 0, 25, (2, 14, 240))
mv(B, 'B', 'Boot', 'BR_B', 15, 3, 19, 'M', 15, 1300, 'BODY', 5, -7, 'r', 1, 40)
mv(B, 'B B', 'Door Breaker', 'BR_BB', 18, 3, 24, 'M', 19, 1380, 'KNOCK', 0, -9, 'l', 1, 70, (3, 18, 240))
mv(B, 'R', 'Anvil', 'BR_R', 24, 4, 28, 'M', 27, 1250, 'KNOCK', 0, -6, 'R', 2, 80, (8, 24, 340), F_CHARGE)
mv(B, 'F A', 'Rib Hook', 'BR_FA', 14, 3, 18, 'M', 14, 1080, 'BODY', 6, -3, 'R', 1, 15, (3, 14, 220))
mv(B, 'F A A', 'Lift Gate', 'BR_FAA', 15, 3, 24, 'M', 16, 1080, 'STAGGER', 9, -9, 'L', 1, 25, (3, 14, 140))
mv(B, 'F B', 'Heavy Tread', 'BR_FB', 17, 3, 22, 'L', 13, 1120, 'LEG', 3, -9, 'r', 1, 10, (3, 17, 260))
mv(B, 'F R', 'Battering Ram', 'BR_FR', 20, 5, 28, 'M', 24, 1150, 'KNOCK', 0, -11, 'body', 2, 120, (8, 24, 700))
mv(B, 'K A', 'Backhand', 'BR_KA', 14, 3, 20, 'H', 14, 1130, 'RIGHT', 7, -4, 'L', 1, 20, flags=F_HOMING, width=1100)
mv(B, 'K A R', 'Full Swing', 'BR_KAR', 19, 4, 27, 'M', 22, 1200, 'SPIN', 0, -10, 'R', 2, 50, (4, 19, 240))
mv(B, 'K B', 'Short Knee', 'BR_KB', 13, 3, 18, 'M', 15, 980, 'BODY', 8, -5, 'r', 1, 10, (2, 13, 180))
mv(B, 'K R', 'Slag Lift', 'BR_KR', 28, 4, 30, 'M', 26, 1150, 'LAUNCH', 0, -12, 'R', 2, 10, (16, 28, 300), F_ARMOUR, lift=66)
mv(B, 'D A', 'Low Jab', 'BR_DA', 12, 2, 14, 'M', 8, 1040, 'BODY', 4, -2, 'L')
mv(B, 'D B', 'Shin Cutter', 'BR_DB', 16, 3, 20, 'L', 12, 1180, 'LEG', 2, -10, 'r')
mv(B, 'D R', 'Crucible', 'BR_DR', 16, 3, 30, 'M', 21, 1200, 'LAUNCH', 0, -11, 'R', 2, 8, (3, 16, 260), lift=70)
mv(B, 'U A', 'Falling Hammer', 'BR_UA', 26, 4, 20, 'M', 18, 1050, 'SLAM', 0, -3, 'both', 1, 10, (6, 24, 500), F_HOPS)
mv(B, 'U B', 'Two Boots', 'BR_UB', 22, 5, 26, 'M', 22, 1280, 'KNOCK', 0, -12, 'both', 1, 100, (5, 22, 420), F_HOPS)
mv(B, 'U R', 'Ground Breaker', 'BR_UR', 30, 5, 32, 'M', 26, 1500, 'LAUNCH', 0, -10, 'both', 2, 10, (6, 28, 520), F_HOPS | F_RING, width=900, lift=50)
mv(B, 'Z A', 'Clothesline', 'BR_RA', 14, 4, 24, 'H', 20, 1150, 'SPIN', 0, -6, 'R', 1, 40, (0, 14, 700))
mv(B, 'Z B', 'Running Boot', 'BR_RB', 16, 4, 24, 'M', 22, 1350, 'KNOCK', 0, -8, 'r', 1, 100, (0, 16, 760))
mv(B, 'Z R', 'Derailer', 'BR_RR', 18, 8, 34, 'M', 28, 1200, 'KNOCK', 0, -16, 'body', 2, 110, (0, 24, 1200))
mv(B, 'S A', 'Blind Side', 'BR_SA', 15, 3, 18, 'M', 16, 1100, 'LEFT', 8, -4, 'L', 1, 20, (2, 15, 260))
mv(B, 'S B', 'Low Scythe', 'BR_SB', 18, 4, 24, 'L', 15, 1240, 'SLAM', 0, -14, 'r', 1, 10, width=900)
mv(B, 'S R', 'Turning Hammer', 'BR_SR', 22, 5, 26, 'M', 25, 1220, 'SPIN', 0, -9, 'R', 2, 50, (4, 22, 300), F_HOMING, 1200)
mv(B, '236 R', 'Tap Hole', 'BR_Q1', 20, 4, 30, 'M', 32, 1250, 'KNOCK', 0, -8, 'R', 3, 110, (6, 20, 900))
mv(B, '214 R', 'Fissure', 'BR_Q2', 26, 6, 32, 'L', 22, 3000, 'LAUNCH', 0, -14, 'R', 3, 10, flags=F_FAR, width=420, lift=56)
mv(B, 'T', 'Bear Hold', 'BR_THROW', 12, 2, 24, 'U', 34, 1050, 'SLAM', 0, 0, 'both', 1, 30, (0, 12, 260), F_THROW, 500)
mv(B, 'SU', 'Open the Furnace', 'BR_SUPER', 28, 4, 40, 'M', 70, 2400, 'LAUNCH', 0, -20, 'both', 3, 10, flags=F_SUPER, width=800)

mv(I, 'A', 'Quick Palm', 'IL_A', 10, 2, 11, 'H', 6, 1070, 'BACK', 8, 1, 'L')
mv(I, 'A A', 'Second Palm', 'IL_AA', 10, 2, 14, 'H', 8, 1100, 'BACK', 6, 0, 'R', fwd=(2, 10, 150))
mv(I, 'A A B', 'High Sail', 'IL_AAB', 16, 3, 22, 'H', 18, 1300, 'SPIN', 0, -7, 'r', 1, 40, (3, 14, 120))
mv(I, 'A B', 'Ankle Tap', 'IL_AB', 14, 2, 17, 'L', 9, 1180, 'LEG', 3, -8, 'r')
mv(I, 'B', 'Mast Kick', 'IL_B', 14, 3, 20, 'H', 15, 1320, 'LEFT', 7, -5, 'r', 1, 25)
mv(I, 'B B', 'Turning Heel', 'IL_BB', 18, 3, 22, 'M', 17, 1350, 'BODY', 6, -7, 'l', 1, 40, (3, 17, 200))
mv(I, 'B B R', 'Falling Mast', 'IL_BBR', 22, 4, 26, 'M', 20, 1250, 'SLAM', 0, -9, 'l', 2, 20, (3, 20, 240))
mv(I, 'R', 'Storm Wheel', 'IL_R', 22, 4, 26, 'H', 25, 1350, 'SPIN', 0, -4, 'r', 2, 70, (6, 22, 300), F_CHARGE | F_HOPS)
mv(I, 'F A', 'Elbow Hook', 'IL_FA', 13, 3, 17, 'M', 13, 1040, 'BODY', 7, -3, 'R', 1, 15, (2, 13, 280))
mv(I, 'F A B', 'Bow Wave', 'IL_FAB', 16, 3, 21, 'M', 15, 1300, 'STAGGER', 8, -8, 'r', 1, 40, (3, 14, 120))
mv(I, 'F B', 'Long Spar', 'IL_FB', 15, 3, 20, 'M', 16, 1480, 'BODY', 4, -8, 'l', 1, 50, (2, 14, 180))
mv(I, 'F R', 'Lightning Lance', 'IL_FR', 21, 6, 28, 'M', 23, 1450, 'KNOCK', 0, -10, 'l', 2, 120, (8, 24, 900), F_HOPS)
mv(I, 'K A', 'Wheel Hand', 'IL_KA', 16, 3, 20, 'H', 14, 1120, 'RIGHT', 8, -3, 'R', 1, 20, flags=F_HOMING, width=1100)
mv(I, 'K B', 'Lee Kick', 'IL_KB', 17, 4, 21, 'H', 17, 1300, 'RIGHT', 8, -5, 'r', 1, 30, flags=F_HOMING | F_EVADE, width=1000)
mv(I, 'K R', 'Flicker', 'IL_KR', 30, 5, 26, 'M', 24, 1250, 'CRUMPLE', 0, -10, 'R', 2, 20, (23, 32, 1300), F_EVADE)
mv(I, 'D A', 'Low Palm', 'IL_DA', 11, 2, 13, 'M', 7, 1040, 'BODY', 5, -1, 'L')
mv(I, 'D B', 'Undertow', 'IL_DB', 15, 3, 19, 'L', 12, 1300, 'LEG', 3, -9, 'r', 0, 10, width=700)
mv(I, 'D R', 'Rising Bolt', 'IL_DR', 15, 4, 32, 'M', 16, 1060, 'LAUNCH', 0, -15, 'r', 2, 8, (3, 15, 200), F_HOPS, lift=72)
mv(I, 'U A', 'Dropping Palm', 'IL_UA', 24, 4, 18, 'M', 15, 1040, 'SLAM', 0, -2, 'R', 1, 10, (6, 22, 520), F_HOPS)
mv(I, 'U B', 'Topsail', 'IL_UB', 22, 4, 22, 'M', 20, 1320, 'SPIN', 0, -8, 'r', 1, 50, (5, 22, 420), F_HOPS)
mv(I, 'U R', 'Thunderhead', 'IL_UR', 30, 5, 28, 'M', 26, 1250, 'SLAM', 0, -8, 'l', 2, 10, (6, 28, 700), F_HOPS | F_RING, 700)
mv(I, 'Z A', 'Running Elbow', 'IL_RA', 13, 4, 22, 'M', 18, 1080, 'STAGGER', 8, -6, 'R', 1, 40, (0, 13, 700))
mv(I, 'Z B', 'Keel Slide', 'IL_RB', 16, 9, 24, 'L', 17, 1300, 'SLAM', 0, -13, 'l', 1, 20, (0, 24, 1100))
mv(I, 'Z R', 'Flying Knee', 'IL_RR', 18, 6, 26, 'M', 25, 1120, 'KNOCK', 0, -9, 'r', 2, 110, (0, 22, 1100), F_HOPS)
mv(I, 'S A', 'Side Palm', 'IL_SA', 14, 3, 17, 'M', 14, 1080, 'LEFT', 8, -3, 'L', 1, 20, (2, 14, 240))
mv(I, 'S B', 'Beam Kick', 'IL_SB', 17, 3, 21, 'M', 18, 1330, 'LEFT', 7, -6, 'r', 1, 40, width=600)
mv(I, 'S R', 'Cyclone', 'IL_SR', 22, 6, 25, 'M', 23, 1330, 'SPIN', 0, -8, 'r', 2, 60, flags=F_HOMING, width=1300)
mv(I, '236 R', 'Arc Flash', 'IL_Q1', 17, 4, 24, 'M', 28, 1450, 'KNOCK', 0, -7, 'l', 3, 120, (4, 17, 1000))
mv(I, '214 R', 'Skyfall', 'IL_Q2', 28, 5, 28, 'M', 22, 3400, 'SLAM', 0, -12, 'R', 3, 10, flags=F_FAR, width=460)
mv(I, 'T', 'Halyard', 'IL_THROW', 12, 2, 24, 'U', 32, 1050, 'SLAM', 0, 0, 'both', 1, 30, (0, 12, 260), F_THROW, 500)
mv(I, 'SU', 'Eye of the Storm', 'IL_SUPER', 28, 16, 40, 'M', 70, 2600, 'LAUNCH', 0, -20, 'l', 3, 10, (30, 42, 1500), F_SUPER, 700)
KEYSET = 'N F K D Z U S'.split()          # standing, toward, away, down, running, up, from a sidestep
WHO = {}
def fighter(tag, fig, name, style, hits, gap, ai, idle='IDLE', intro='INTRO', win='WIN', walk=None, hp=200, walkf=100, walkb=100, voice=0, show=None, alt=None):
    """one row of the table. hits: the blows of the super (time, damage, what it does, clip of the one who is hit, lifted by cm); the first is the one that has to reach.
    show: src/show_NAME.inc holds show_NAME(), what one sees during the super (its own name, unless said otherwise). alt: the second dress, for a fight against oneself: 192 numbers like the colours of the body, or six for redress() in blows.py.
    gap: how far off the other is held meanwhile (mm). ai: strings the computer uses: standing (three), toward, away (two)"""
    WHO[tag] = dict(fig=fig, name=name, style=style, hits=hits, gap=gap, ai=ai, idle=idle, intro=intro, win=win, walk=walk or idle, hp=hp, walkf=walkf, walkb=walkb, voice=voice, show=show or fig, alt=alt)
fighter('BR', 'brack', 'BRACK', 0, [(28, 24, 'STAGGER', 'H_STAGGER', 0), (60, 6, 'STAGGER', 'H_STAGGER', 0), (74, 6, 'STAGGER', 'H_STAGGER', 0), (112, 40, 'LAUNCH', 'A_LAUNCH', 0)], 1150, ['AAR', 'AB', 'BB', 'AA', 'AR', 'B'], voice=0, show='fire', alt=(0, 11.5, 70, 168, .75, 1.0))
fighter('IL', 'ilve', 'ILVE', 1, [(42, 10, 'BODY', 'H_STAGGER', 0), (54, 10, 'LEFT', 'H_LEFT', 0), (68, 12, 'BODY', 'H_BODY', 0), (84, 12, 'LAUNCH', 'A_LAUNCH', 50), (112, 32, 'SLAM', 'A_LAUNCH', 90)], 1000, ['AAB', 'AB', 'BBR', 'AB', 'B', 'A'], voice=1, show='arc', alt=(200, 215, 50, 322, .72, 1.05))
def bake():
    done = set(); LN = {v: k for k, v in LIMB.items()}
    for m in MV:
        if m['clip'] in done or m['flags'] & (F_THROW | F_SUPER | F_FAR): continue
        done.add(m['clip']); C.settle(m['clip'], LN[m['limb']], m.get('ref', m['reach']), bool(m['flags'] & F_HOPS) or m['key'][0] == 'Z')
    C.bake()
def keys(k):
    if k == 'T': return 'LB+A'
    if k == 'SU': return 'LB+RB'
    q = k.replace('236 R', 'DOWN, TOWARD, RB').replace('214 R', 'DOWN, AWAY, RB')
    if q != k: return q
    d = {'F': 'TOWARD', 'K': 'AWAY', 'D': 'DOWN', 'Z': 'RUN', 'U': 'UP', 'S': 'STEP'}; p = k.split(); out = []
    if p[0] in d: out.append(d[p[0]] + '+' + p[1].replace('R', 'RB')); p = p[2:]
    return ', '.join(out + [x.replace('R', 'RB') for x in p])
if __name__ == '__main__':
    import runpy; runpy.run_path(os.path.dirname(os.path.abspath(__file__)) + '/pack.py', run_name='__main__')
