"""The fighters' shared schooling: ways of striking as poses, written for the reference body with the left foot in front. A fighter takes one, gives it
its own timing, posture and what the free limbs do, and changes any key: m(key, title, way, (wind-up, active, recovery), ..., w={wind-up} h={hit} f={follow} b={back}).
Limb positions: see pose.py."""
import os, re, numpy as np
import moves as M
from pose import ARML, HANDL, THIGHL, SHINL, FOOTL
def joints(n): h = open(os.path.dirname(os.path.abspath(__file__)) + '/figs/fig_%s.h' % n).read(); return np.array([float(x) for x in re.findall(r'-?\d+\.\d+', re.search(r'_j\[29\]\[3\] = \{(.*?)\};', h, re.S)[1])]).reshape(-1, 3) * 100
def limbs(n): J = joints(n); d = lambda a, b: np.linalg.norm(J[a] - J[b]); return d(6, 7) + d(7, 8), J[0][1]      # as look_start() in the game: arm, and height of the hips
REF = limbs('ilve')
from moves import C, CR, base, put, mv, F_HOMING, F_ARMOUR, F_CHARGE, F_RING, F_FAR, F_HOPS, F_THROW, F_SUPER, F_EVADE
from pose import ARM, LEG, CH
SW = str.maketrans('LRlr', 'RLrl'); NEG = ('px', 'yaw', 'tilt', 'cyaw', 'ctilt', 'hyaw', 'htilt')
def flip(ch):
    """the same pose in a mirror"""
    o = {}
    for k, v in ch.items():
        if k == 'base': o[k] = flipb(v)
        elif k in ('L', 'R', 'Lb', 'Rb'): o[{'L': 'R', 'R': 'L', 'Lb': 'Rb', 'Rb': 'Lb'}[k]] = (None if v[0] is None else -v[0],) + tuple(v[1:])
        elif k in ('l', 'r'): v = tuple(v); o[{'l': 'r', 'r': 'l'}[k]] = (None if v[0] is None else -v[0],) + v[1:3] + tuple(None if x is None else -x for x in v[3:4]) + v[4:]
        else: o[k] = -v if k in NEG else v
    return o
def flipb(c):
    d = list(c)
    for k in NEG: d[CH[k][0]] = -c[CH[k][0]]
    for a, b, n in ((12, 17, 5), (22, 28, 6)): d[a:a + n], d[b:b + n] = c[b:b + n], c[a:a + n]; d[a] = -d[a]; d[b] = -d[b]
    for i in (25, 31): d[i] = -d[i]
    return d
# ---- every way: limb, wind-up, hit, follow, back, feet that stand, feet from the hit on
W = {}
def way(n, limb, wind, hit, follow=None, back=None, feet='lr', hf=None, tw=.52, over=0, ground=0): W[n] = dict(limb=limb, k=[wind, hit, follow or {}, back], feet=feet, hf=feet if hf is None else hf, tw=tw, over=over)
RR = (-13, 0, -28, -16, 38); LF = (9, 0, 38)
way('jab', 'L', dict(cyaw=4, L=(-2, -3, 20), lean=0), dict(yaw=-46, cyaw=-22, lean=10, clean=6, L=(-5, 5, 58, 30, 80), R=(13, 2, 18), pz=8, hyaw=0))
way('palm', 'L', dict(cyaw=8, L=(-4, -8, 16, 30, -20), lean=0), dict(yaw=-48, cyaw=-24, lean=8, clean=4, L=(-4, 8, 57, 10, -70), R=(10, -6, 14), pz=8))
way('cross', 'R', dict(yaw=-40, cyaw=-16, R=(6, 0, 6, 20), L=(-6, 4, 28)), dict(yaw=14, cyaw=26, lean=12, clean=8, R=(6, 4, 60, 30, 80), L=(-10, 2, 14), pz=13, r=RR, hyaw=0), dict(cyaw=30))
way('palmR', 'R', dict(yaw=-42, cyaw=-18, R=(4, -10, 4, 30, -20), L=(-8, 0, 26)), dict(yaw=16, cyaw=24, lean=10, clean=6, R=(4, 8, 58, 10, -70), L=(-12, -14, 6), pz=13, r=RR), dict(cyaw=28))
way('hookL', 'L', dict(yaw=10, cyaw=26, L=(-26, -10, -6, 50), py=-18), dict(yaw=-50, cyaw=-34, L=(12, -4, 48, 70, 60), lean=12, py=-18, pz=14, R=(12, 0, 16)), dict(cyaw=-46, L=(28, -6, 36)))
way('hookR', 'R', dict(yaw=-52, cyaw=-36, R=(-28, 12, -12, 60, 20), lean=-4, py=-10), dict(yaw=30, cyaw=36, lean=16, clean=12, R=(18, 0, 50, 70, 70), L=(-12, -8, 4), pz=20, py=-20, r=(-13, 0, -24, 0, 52), hlean=8), dict(cyaw=50, R=(36, -10, 36)))
way('ribR', 'R', dict(yaw=-54, cyaw=-20, py=-22, R=(-18, -30, -10, 40, 10), clean=16, tilt=-8), dict(yaw=22, cyaw=26, py=-24, lean=16, clean=18, R=(12, -28, 46, 50, 40), L=(-8, 8, 20), pz=20, l=(9, 0, 34), r=(-13, 0, -26, -10, 46)), dict(cyaw=36, R=(22, -26, 40)), feet='r', hf='lr')
way('ribL', 'L', dict(yaw=12, cyaw=22, py=-22, L=(22, -30, -4, 40, 10), clean=14, tilt=8), dict(yaw=-46, cyaw=-28, py=-24, lean=14, clean=18, L=(-8, -26, 48, 50, 40), R=(10, 6, 20), pz=16, l=(9, 0, 32, -24, 24)), dict(cyaw=-38, L=(-18, -24, 42)))
way('upL', 'L', dict(yaw=16, cyaw=30, py=-34, L=(10, -46, 6, 20, 0), lean=12, clean=22), dict(yaw=-48, cyaw=-30, py=0, lean=-6, clean=-12, hlean=-10, L=(-12, 30, 38, 10, -40), R=(12, -4, 10), pz=14, l=(9, 0, 30, -20, 30)), dict(L=(-18, 44, 18), clean=-18))
way('upR', 'R', dict(yaw=-52, cyaw=-22, py=-44, lean=20, clean=24, R=(-14, -52, -6, 20, 0), L=(-8, 4, 26)), dict(yaw=28, cyaw=22, py=5, lean=-4, clean=-14, hlean=-20, R=(12, 40, 32, 0, -60), L=(-16, -26, -4), pz=20, l=(9, 0, 30, -8, 14), r=(-13, 0, -14, -10, 56)), dict(R=(12, 58, 8), clean=-24, py=8), feet='r', hf='lr')
way('over', 'R', dict(yaw=-52, cyaw=-34, lean=-12, clean=-10, R=(-14, 38, -10, 40, 40), L=(-4, 8, 40), pz=-8, py=-4), dict(yaw=26, cyaw=28, lean=28, clean=26, hlean=18, R=(16, -14, 50, 40, 60), L=(-6, -8, 4), pz=22, py=-26, r=(-13, 0, -26, -10, 50)), dict(R=(22, -40, 36), clean=34, cyaw=36))
way('chop', 'R', dict(yaw=-46, cyaw=-30, lean=-6, R=(22, 34, 2, 50, 0), L=(-6, 0, 36), py=-4), dict(yaw=18, cyaw=30, lean=16, clean=14, R=(-2, -4, 56, 20, 0), L=(-14, -18, -6), pz=18, py=-18, r=RR), dict(R=(-26, -26, 40), cyaw=40))
way('chopL', 'L', dict(yaw=8, cyaw=30, L=(26, 26, 6, 50, 0), lean=-4), dict(yaw=-54, cyaw=-32, L=(2, -2, 56, 20, 0), lean=12, clean=10, pz=14, R=(12, -14, 4)), dict(L=(24, -22, 38), cyaw=-42))
way('backL', 'L', dict(yaw=10, cyaw=30, L=(-30, 6, 6, 60, 60), lean=-2), dict(yaw=-60, cyaw=-34, L=(26, 4, 50, 80, -40), R=(10, -6, 10), lean=4, pz=10), dict(cyaw=-46, L=(40, 0, 34)), dict(L=(10, -8, 34)))
way('hammer', 'R', dict(yaw=-50, cyaw=-30, py=4, lean=-12, clean=-14, R=(-14, 50, -14, 30), L=(-6, 0, 34)), dict(yaw=20, cyaw=20, py=-44, lean=30, clean=36, hlean=10, R=(8, -40, 44, 20), L=(-10, -6, -4), pz=18, l=(12, 0, 34, 4, 0, 16), r=(-14, 0, -26, -20, 58)), dict(py=-48, R=(8, -50, 36)), feet='r', hf='lr', tw=.58)
way('twohammer', 'both', dict(yaw=-10, cyaw=0, py=4, lean=-10, clean=-26, hlean=0, L=(10, 48, -8, 40), R=(-10, 50, -8, 40)), dict(yaw=-4, cyaw=0, py=-42, clean=40, lean=26, hlean=22, L=(4, -30, 48, 30), R=(-4, -30, 48, 30), l=(13, 0, 34, 4, 0, 16), r=(-14, 0, -24, -20, 46, 10), pz=20), dict(py=-46, L=(5, -46, 38), R=(-5, -46, 38)), feet='r', hf='lr', tw=.6)
way('straight', 'R', dict(yaw=-64, cyaw=-40, lean=-10, clean=-4, py=-20, R=(-26, 4, -34, 50, 20), L=(-4, 4, 42), pz=-10, r=(-15, 0, -32, -70, 0)), dict(yaw=30, cyaw=34, lean=20, clean=12, hlean=10, py=-22, pz=30, R=(10, 0, 60, 60, 80), L=(-14, -6, -6), l=(9, 0, 44, 0, 0), r=(-13, 0, -26, -6, 52)), dict(cyaw=46, R=(26, -2, 52)), tw=.6, feet='r', hf='lr')
way('lunge', 'R', dict(yaw=-70, cyaw=-34, py=-40, lean=24, clean=12, R=(-20, -26, -30, 40), L=(-6, 0, 38), l=(9, 0, 40)), dict(yaw=36, cyaw=30, py=-30, lean=26, clean=10, hlean=0, R=(10, -16, 62, 40, 80), L=(-16, -10, -16), pz=40, l=(9, 0, 60), r=(-13, 0, -14, -4, 56)), dict(cyaw=36, pz=44), tw=.6, feet='r', hf='l')
way('push', 'both', dict(yaw=-16, cyaw=0, py=-30, lean=4, clean=14, L=(4, -14, 14, 30, -60), R=(-4, -14, 14, 30, -60), pz=-8), dict(yaw=-10, cyaw=0, py=-22, lean=16, clean=8, L=(-2, 4, 58, 20, -80), R=(2, 4, 58, 20, -80), pz=26, l=(11, 0, 42, 0, 0, 8), r=(-13, 0, -24, -30, 48), hlean=-4), dict(pz=28), feet='r', hf='lr', tw=.6)
way('clap', 'both', dict(yaw=-10, cyaw=0, py=-6, lean=-8, clean=-12, L=(56, 6, 6, 40, 0), R=(-56, 6, 6, 40, 0)), dict(yaw=-10, lean=14, clean=12, py=-20, L=(-10, 6, 52, 60, 0), R=(10, 6, 52, 60, 0), pz=20, l=(12, 0, 36), r=(-14, 0, -24, -30, 40)), dict(L=(-4, 0, 48), R=(4, 0, 48)), feet='r', hf='lr')
way('spearL', 'L', dict(yaw=-10, cyaw=14, L=(-4, 4, 10, 40, -30), lean=-2), dict(yaw=-64, cyaw=-24, lean=14, clean=2, L=(-4, 6, 62, 0, -50), pz=16, l=(6, 0, 38)), dict(pz=18), feet='r', hf='lr')
way('spearR', 'R', dict(yaw=-60, cyaw=-24, R=(2, 2, -6, 40, -30), lean=-4), dict(yaw=36, cyaw=20, lean=20, clean=0, R=(4, 6, 62, 0, -50), L=(-20, -20, -20), pz=24, l=(6, 0, 42), r=(-9, 0, -26, 0, 50)), dict(pz=26), feet='r', hf='l')
way('elbowR', 'R', dict(yaw=-50, R=(-4, 0, 0, 60, 20), py=-14), dict(yaw=30, cyaw=20, R=(18, 2, 24, 90, 60), lean=14, clean=6, py=-18, pz=28, l=(4, 0, 38), r=(-9, 0, -18, -20, 46), L=(-6, -14, 8)), feet='r', hf='l')
way('elbowL', 'L', dict(yaw=14, cyaw=20, L=(-20, 2, 10, 80, 20), py=-14), dict(yaw=-62, cyaw=-24, L=(-14, 6, 26, 90, 60), lean=8, clean=4, py=-18, pz=28, l=(6, 0, 42, -30), r=(-11, 0, -18, -60, 30), R=(8, -14, 8)), feet='r', hf='l')
way('elbowup', 'R', dict(yaw=-46, cyaw=-10, py=-30, clean=18, R=(-6, -30, 8, 40, 0)), dict(yaw=26, cyaw=24, py=0, clean=-14, lean=-4, R=(8, 34, 14, 40, -30), L=(-10, -20, 10), pz=18, hlean=-8, r=(-12, 0, -20, -10, 50)), dict(R=(6, 40, 4)), feet='l', hf='lr')
way('shoulder', 'body', dict(yaw=-60, cyaw=-10, lean=10, py=-34, R=(0, -20, 6), L=(-10, -10, 16, 60), pz=-12), dict(yaw=-78, cyaw=-12, lean=30, tilt=-10, py=-26, pz=40, L=(-20, -20, 6, 80), R=(12, -14, 18), l=(9, 0, 56, -30), r=(-13, 0, -14, -40, 60), hlean=14), dict(pz=46), tw=.55, feet='r', hf='l')
way('head', 'body', dict(yaw=-10, cyaw=0, lean=-10, clean=-22, hlean=-30, L=(14, -10, 16, 50), R=(-14, -10, 16, 50), py=-8, pz=-6), dict(yaw=-6, lean=22, clean=30, hlean=26, py=-20, pz=26, L=(20, -22, -8, 50), R=(-20, -22, -8, 50), l=(10, 0, 40), r=(-13, 0, -20, -30, 48)), dict(clean=34), feet='r', hf='lr')
way('belly', 'body', dict(yaw=-8, cyaw=0, lean=10, clean=20, py=-30, pz=-14, L=(24, -20, 10, 50), R=(-24, -20, 10, 50)), dict(yaw=-6, lean=-12, clean=-10, py=-12, pz=44, L=(40, -10, -14, 50), R=(-40, -10, -14, 50), l=(14, 0, 54), r=(-16, 0, -4, -30, 40)), dict(pz=46), feet='r', hf='l')
way('kneeR', 'r', dict(yaw=-16, r=(-11, 30, -14, 0, 60, 14), py=-10, L=(-8, 10, 36), R=(8, 10, 36)), dict(yaw=26, r=(-6, 62, 22, 0, 60, 6), pz=22, py=2, lean=-10, clean=20, L=(-6, -18, 20), R=(6, -18, 20)), feet='l')
way('kneeL', 'l', dict(yaw=-30, l=(8, 26, 14, 0, 60, 14), py=-10, L=(-6, 10, 34), R=(8, 8, 32)), dict(yaw=-56, l=(4, 62, 38, -20, 60, 6), pz=16, py=2, lean=-14, clean=18, L=(-4, -18, 18), R=(8, -16, 16)), feet='r')
way('frontR', 'r', dict(yaw=-14, r=(-11, 50, 6, 0, 10, 14), lean=-4, clean=10, py=-6), dict(yaw=24, r=(-2, 96, 88, 0, -10, 8), lean=-24, clean=22, pz=12, py=-3, L=(4, -18, 26), R=(4, -30, -8)), dict(r=(-2, 92, 90)), dict(r=(-8, 46, 20, 0, 20, 14), lean=-4), feet='l')
way('pushL', 'l', dict(yaw=-30, l=(4, 56, 20, 0, 10, 14), lean=-6, clean=8, py=-5), dict(yaw=-52, l=(0, 88, 92, -10, -10, 6), lean=-22, clean=18, pz=8, py=-3, L=(6, -16, 24), R=(8, -10, 18)), dict(l=(0, 84, 92)), dict(l=(6, 40, 30, -6, 10, 10), lean=-6), feet='r')
way('sideL', 'l', dict(yaw=-80, l=(2, 70, 10, -50, 20, 30), tilt=-10, lean=0), dict(M.SIDE), dict(pz=16), dict(l=(2, 60, 20, -40, 20, 20), tilt=-10), feet='r')
way('highR', 'r', dict(yaw=0, r=(-16, 80, -2, 10, 50, 50), lean=-10), dict(M.K_HIGH), dict(yaw=72, r=(26, 146, 64, 80)), dict(yaw=30, r=(4, 60, 26, 30, 30, 20), lean=-6, tilt=4), feet='l')
way('midR', 'r', dict(yaw=0, r=(-22, 60, -6, 10, 50, 50), lean=-6), dict(M.K_HIGH, r=(6, 104, 84, 60, 20, 50), lean=-22), dict(yaw=72, r=(28, 100, 66, 80)), dict(yaw=30, r=(4, 50, 26, 30, 30, 20), lean=-4), feet='l')
way('lowR', 'r', dict(yaw=-10, r=(-20, 14, -14, -10, 30, 20)), dict(yaw=40, r=(4, 28, 74, 50, 30, 30), lean=-14, clean=16, pz=4, L=(4, -8, 28), R=(-20, -26, -4)), dict(r=(22, 26, 62, 70)), feet='l')
way('lowL', 'l', dict(yaw=-20, l=(16, 16, 16, 10, 20, 20), py=-10), dict(yaw=-60, l=(-6, 22, 78, 10, 10, 10), lean=-14, clean=14, pz=2, L=(10, -16, 20), R=(4, 0, 26)), dict(l=(-18, 20, 70, 0)), feet='r')
way('sweep', 'r', dict(yaw=-50, py=-26, r=(-22, 8, -30, -40, 30), clean=14), dict(yaw=30, py=-34, r=(-2, 14, 74, 40, 30, 10), lean=-8, clean=24, pz=6, L=(-6, -14, 28), R=(-14, -20, -8)), dict(r=(18, 14, 64, 60)), dict(r=(-10, 16, 16, 10, 30), py=-26), feet='l')
way('stomp', 'r', dict(yaw=-10, r=(-9, 66, 10, 0, 0, 20), lean=-8, py=-4, R=(6, -10, 10)), dict(yaw=10, r=(-4, 22, 70, 0, -10, 8), lean=18, clean=20, pz=26, py=-26, l=(9, 0, 10), L=(-6, -4, 30), R=(8, -22, 0)), dict(r=(-4, 0, 66, 0, 0), py=-30), dict(r=(-10, 16, 22, -10, 20), py=-14, lean=8), feet='l')
way('axeL', 'l', dict(yaw=-10, l=(2, 170, 40, 0, 40, 0), r=(-9, 0, -20, -60, 0), lean=-26, py=0), dict(yaw=-20, l=(2, 30, 74, 0, 20, 0), lean=14, clean=24, py=-16, pz=24, hlean=16, L=(16, -10, 10), R=(-6, -20, -8)), dict(l=(4, 0, 60, 0, 0), py=-24), dict(l=(6, 16, 40, -6, 0, 8), py=-13, lean=0, clean=10), feet='r', hf='r', tw=.64)
way('axeR', 'r', dict(yaw=10, r=(-2, 168, 44, 0, 40, 0), l=(6, 0, 10, 30, 0), lean=-26, py=0), dict(yaw=20, r=(-2, 34, 76, 0, 20, 0), lean=12, clean=22, py=-14, pz=22, hlean=14, L=(-10, -14, 6), R=(-16, -10, -6)), dict(r=(-4, 0, 62, 0, 0), py=-24), dict(r=(-9, 18, 14, -10, 10, 10), py=-13, lean=0, clean=10), feet='l', hf='l', tw=.64)
way('hookk', 'r', dict(yaw=-30, lean=-26, r=(-10, 90, 10, -20, 30, 30), py=-6), dict(yaw=10, lean=-46, r=(-34, 156, 66, -40, 20, 40), clean=20, L=(10, -20, 20), R=(-14, -20, 6)), dict(r=(20, 158, 76, 10)), dict(r=(-4, 60, 20, 0, 30, 10), lean=-10), feet='l')
way('riseR', 'r', dict(yaw=-10, py=-22, lean=4, clean=14, r=(-13, 0, -34, -10, 50)), dict(yaw=16, py=2, lean=-34, r=(-2, 150, 62, 0, -10, 0), clean=16, hlean=4, pz=8, L=(14, -24, 6), R=(-16, -30, -10)), dict(r=(-2, 162, 40), lean=-38), dict(r=(-6, 50, 26, 0, 20, 10), lean=-4), feet='l')
way('riseL', 'l', dict(yaw=-30, py=-24, lean=6, clean=14, l=(9, 0, 28, -20, 30)), dict(yaw=-44, py=2, lean=-34, l=(2, 150, 64, -10, -10, 0), clean=16, hlean=4, pz=8, L=(16, -30, -10), R=(-14, -24, 6)), dict(l=(2, 162, 42), lean=-38), dict(l=(6, 50, 30, 0, 20, 10), lean=-4), feet='r')
way('dropkick', 'both', dict(M.TU, py=0, lean=-20, l=(9, 60, 24, 0, -20, 20), r=(-9, 56, 20, 0, -20, 20), clean=30, L=(16, -6, 26), R=(-16, -6, 26)), dict(lean=-64, l=(9, 104, 88, 0, -20), r=(-9, 104, 88, 0, -20), pz=10, py=4, clean=10, hlean=10, L=(30, -6, 0), R=(-30, -6, 0)), dict(lean=-70), dict(py=-50, lean=-20, l=(12, 4, 20), r=(-12, 4, -10), clean=20), feet='', hf='', tw=.64)
way('hophammer', 'both', dict(py=4, clean=-20, hlean=0, L=(6, 44, 0, 40), R=(-6, 46, -2, 40), l=(9, 40, 6, 0, 50, 10), r=(-11, 34, -16, 0, 60, 10)), dict(py=-26, clean=40, lean=24, hlean=24, L=(4, -20, 46, 30), R=(-4, -20, 48, 30), l=(9, 0, 30), r=(-13, 0, -24, -20, 40), pz=20), dict(L=(6, -44, 34), R=(-6, -44, 36)), feet='', hf='lr', tw=.62)
way('hoppalm', 'R', dict(py=6, clean=-10, R=(-6, 44, 0, 40), L=(0, 0, 30), l=(6, 40, 14, 0, 40, 10), r=(-9, 30, -20, 0, 60)), dict(py=-22, clean=34, lean=20, yaw=20, R=(6, -20, 50, 40), L=(-6, -14, -10), l=(6, 0, 30), r=(-9, 0, -24, -20, 40), pz=14), feet='', hf='lr', tw=.58)
way('hopslam', 'both', dict(py=8, clean=-28, lean=-10, hlean=-6, L=(4, 50, -12, 30), R=(-4, 52, -12, 30), l=(9, 50, -6, 0, 60, 10), r=(-11, 48, -24, 0, 70, 10)), dict(py=-52, clean=46, lean=34, hlean=30, L=(4, -44, 38, 30), R=(-4, -44, 38, 30), l=(16, 0, 22, 10, 0, 30), r=(-18, 0, -14, -20, 40, 30), pz=6), dict(py=-56), feet='', hf='lr', tw=.67)
way('hopstomp', 'both', dict(M.TU, py=14, lean=6, clean=24, L=(30, 30, 0, 40), R=(-30, 30, 0, 40), l=(9, 60, 14, 0, 0, 16), r=(-9, 60, 6, 0, 0, 16)), dict(py=-40, lean=14, clean=26, hlean=10, L=(40, -20, 0, 40), R=(-40, -20, 0, 40), l=(14, 0, 34, 10, 0, 26), r=(-14, 0, 14, -20, 0, 26), pz=16), dict(py=-46), feet='', hf='lr', tw=.6)
way('hopknee', 'r', dict(yaw=-20, py=-20, r=(-8, 20, 0, 0, 40), l=(6, 0, 0)), dict(yaw=10, py=26, lean=-24, r=(-4, 96, 36, 0, 60, 0), l=(6, 70, 20, 0, 60, 0), pz=26, clean=26, L=(-4, 10, 34), R=(4, 10, 34)), dict(py=20), dict(py=-26, lean=10, l=(6, 0, 22), r=(-9, 0, -26, -40, 20)), feet='', hf='', tw=.5)
way('hopkick', 'r', dict(yaw=-20, py=6, l=(6, 60, 14, 0, 40, 14), r=(-9, 40, -10, 0, 50, 10), lean=-6), dict(yaw=20, py=16, lean=-34, r=(-2, 118, 90, 0, -10, 0), l=(6, 50, 6, 0, 60, 20), clean=24, pz=14, L=(16, -6, 20), R=(-18, -10, -6)), dict(r=(-2, 108, 90)), dict(py=-30, lean=8, r=(-10, 0, -20, -40, 20), l=(8, 0, 22)), feet='', hf='', tw=.5)
way('flyside', 'l', dict(yaw=-70, py=-30, l=(6, 30, 20, -40, 20, 30), r=(-6, 0, -26, -70, 30), L=(0, -20, 20)), dict(M.SIDE, tilt=-62, py=26, pz=24, l=(0, 128, 108, -80, 0, 0), r=(-8, 80, -8, -60, 60, 30)), dict(pz=28), dict(yaw=-60, py=-34, tilt=-6, l=(6, 0, 26, -14, 0), r=(-9, 0, -26, -60, 20)), feet='', hf='', tw=.5)
way('slide', 'l', dict(yaw=-40, py=-50, l=(6, 10, 30, 0, 0, 10), lean=-20), dict(yaw=-70, py=-78, lean=-40, l=(4, 8, 96, -30, -20, 0), r=(-10, 10, 10, -40, 30, 40), clean=30, L=(0, -10, 20), R=(-16, -36, -20)), dict(pz=6), dict(py=-54, lean=10, l=(12, 0, 24), r=(-13, 0, -24, -40, 38)), feet='', hf='')
way('dive', 'body', dict(M.TU, py=-30, lean=40, L=(10, -10, 30), R=(-10, -10, 30), l=(9, 10, 10, 0, 40), r=(-9, 0, -30, 0, 60)), dict(py=-30, lean=74, hlean=30, pz=34, L=(12, 20, 40, 40), R=(-12, 20, 40, 40), l=(9, 22, -60, 0, 80), r=(-9, 14, -66, 0, 80)), dict(py=-56, lean=80), dict(py=-54, lean=24, l=(12, 0, 22), r=(-14, 0, -26, -20, 40)), feet='', hf='', tw=.5)
way('flipkick', 'r', dict(yaw=-10, py=-48, lean=16, clean=20, r=(-9, 0, -30, 0, 50), L=(6, -30, 10), R=(-6, -30, -10)), dict(yaw=10, py=10, lean=-52, r=(-2, 168, 40, 0, 40, 0), l=(6, 20, 8, 0, 60, 10), clean=-14, hlean=-10, L=(30, -10, -10), R=(-30, -10, -10), pz=6), dict(py=30, lean=-130, r=(-4, 176, -20, 0, 50), l=(6, 70, 20, 0, 60, 20)), dict(py=10, lean=-300, r=(-9, 30, -10, 0, 40, 10), l=(6, 20, 12, 0, 30, 10), clean=20), feet='', over=1)
RL = M.RL
way('lariat', 'R', dict(RL, yaw=-30, cyaw=-20, R=(-34, 0, -10, 80)), dict(yaw=30, cyaw=30, R=(-24, 4, 46, 90), lean=8, pz=20, L=(-6, -14, -8), l=(9, 0, 30), r=(-13, 0, -20, -10, 50)), dict(R=(4, 2, 54), cyaw=46), feet='', hf='l')
way('runelbow', 'R', dict(yaw=-50, R=(-4, 0, 0, 60), lean=10), dict(yaw=36, cyaw=20, R=(18, 4, 24, 90, 60), lean=16, pz=26, py=-14, l=(4, 0, 34), r=(-9, 0, -18, -10, 50)), feet='', hf='l')
way('runkick', 'r', dict(yaw=-10, r=(-9, 60, 10, 0, 0, 14), lean=0, l=(9, 0, 10)), dict(yaw=20, r=(-2, 110, 92, 0, -20), lean=-26, clean=24, pz=24, py=0, L=(20, -8, 16), R=(-10, -24, -10)), dict(r=(-2, 104, 94)), feet='', hf='l')
way('lowjab', 'L', dict(base=CR, cyaw=6, L=(-2, 2, 18)), dict(yaw=-46, cyaw=-20, L=(-4, 0, 58, 30, 80), pz=8))
way('lowswipe', 'R', dict(base=CR, yaw=-46, cyaw=-20, R=(-24, -26, 0, 50, 0)), dict(yaw=20, cyaw=28, clean=26, R=(6, -46, 46, 20, 0), L=(-10, -4, 10), pz=12), dict(R=(26, -44, 36), cyaw=40))
way('reach', 'both', dict(yaw=-10, cyaw=0, L=(30, 0, 20, 40), R=(-30, 0, 20, 40), lean=-4, py=-8), dict(lean=16, clean=10, L=(10, 2, 52, 30, 0), R=(-10, 2, 52, 30, 0), pz=22, py=-18, l=(11, 0, 40), r=(-13, 0, -24, -30, 44)), dict(L=(0, 0, 44), R=(0, 0, 44)), feet='r', hf='lr')
# ---- whole turns: (strike at step, end after it, turns, keys)
TK = M.TK; SP = {}
SP['turnfist'] = ('R', 16, 23, -1, [(0, 'lr', {}), (4, '.lr', dict(yaw=-22, cyaw=12, py=-14, clean=8, Lb=(10, -2, 24), Rb=(0, -4, 22))), (9, 'l', dict(TK, yaw=-132, cyaw=-6, py=-12, l=(4, 0, 10, -120, 24), r=(4, 5, 16, -150, 20))), (16, '!lr', dict(yaw=-240, cyaw=-22, py=-10, lean=0, ctilt=-6, l=(6, 0, 0, -190, 30), r=(-4, 0, 32, -240, 0), Rb=(-58, 4, 10, 20, 40), Lb=(18, -10, 14))), (21, 'r', dict(yaw=-300, cyaw=-26, Rb=(-50, -4, -10, 20, 40), l=(10, 5, -8, -280, 30), r=(-4, 0, 30, -290, 10))), (29, 'lr', dict(yaw=-396, cyaw=-6, py=-16, clean=12, ctilt=0, l=(6, 0, 22, -372, 0), r=(-10, 0, -24, -420, 20), Rb=(-16, -14, 12), Lb=(6, -8, 26)))])
SP['turnhammer'] = ('R', 22, 31, -1, [(0, 'lr', {}), (6, '.lr', dict(yaw=-4, cyaw=16, py=-22, lean=10, clean=14, Lb=(14, 0, 26), Rb=(-4, -20, 18))), (14, 'l', dict(yaw=-136, cyaw=-4, py=-18, lean=8, clean=10, l=(8, 0, 14, -124, 24), r=(6, 6, 24, -150, 10), Rb=(8, -10, 26, 40, 40), Lb=(-4, -6, 24))), (22, '!lr', dict(yaw=-238, cyaw=-26, py=-22, lean=6, ctilt=-8, l=(10, 0, 0, -190, 36), r=(-4, 0, 42, -240, 0, 10), Rb=(-58, 6, 12, 20, 40), Lb=(20, -16, 10))), (28, 'r', dict(yaw=-292, cyaw=-34, py=-26, lean=10, clean=14, Rb=(-50, -24, -12, 20, 40), l=(14, 4, -14, -270, 30), r=(-4, 0, 40, -284, 20))), (39, 'lr', dict(yaw=-396, cyaw=-10, py=-26, lean=14, clean=20, ctilt=0, l=(11, 0, 26, -372, 0, 10), r=(-15, 0, -26, -410, 20, 10), Rb=(-20, -26, 8), Lb=(4, -8, 26))), (46, 'lr', dict(yaw=-398, py=-14, clean=8))])
SP['backkick'] = ('l', 19, 25, 1, [(0, 'lr', {}), (5, 'r', dict(TK, yaw=36, py=-13, lean=4, r=(2, 0, 14, 60, 0, 10), l=(4, 3, 18, 40, 30, 10))), (12, 'r', dict(yaw=138, py=-9, lean=16, clean=10, r=(8, 0, 28, 150, 20, 10), l=(2, 44, 18, 150, 30, 20))), (19, '!r', dict(yaw=196, py=-3, lean=56, clean=-14, l=(2, 108, 100, 190, -20, 0), r=(6, 0, 24, 190, 10, 6), Lb=(16, -16, 22), Rb=(-24, -10, 6))), (22, '.r', dict(l=(2, 106, 102), yaw=200)), (30, 'r', dict(TK, yaw=268, lean=18, clean=6, l=(8, 34, 34, 270, 10, 10), r=(6, 0, 18, 262, 20))), (37, 'lr', dict(yaw=326, py=-18, lean=8, l=(5, 0, 24, 342, 0), r=(-8, 0, -24, 300, 10)))])
SP['turnsweep'] = ('r', 18, 28, 1, [(0, 'lr', {}), (7, '.lr', dict(yaw=-66, py=-46, clean=24, lean=10, r=(-20, 0, -34, -60, 30), Lb=(12, -10, 22), Rb=(-16, -14, 6))), (18, '!l', dict(yaw=54, cyaw=-14, py=-58, lean=-6, clean=26, r=(-8, 6, 84, 62, 20, 0), l=(8, 0, 4, 60, 34, 30), Lb=(20, -38, 0, 20), Rb=(-20, -22, 4))), (24, 'l', dict(yaw=132, py=-58, lean=6, r=(70, 6, 30, 150, 20, 0), l=(8, 0, 4, 124, 40, 30))), (33, '', dict(yaw=250, cyaw=0, py=-42, lean=16, clean=20, r=(4, 4, -32, 262, 20, 10), l=(8, 0, 14, 262, 20, 20), Lb=(-4, -10, 24), Rb=(6, -10, 24))), (40, 'lr', dict(yaw=336, py=-24, lean=10, l=(10, 0, 22, 352, 0), r=(-14, 0, -28, 310, 14)))])
SP['heel'] = ('r', 22, 31, -1, [(0, 'lr', {}), (5, '.lr', dict(yaw=-16, cyaw=14, py=-16, lean=8, clean=10, Lb=(12, -2, 24), Rb=(-12, -10, 12))), (11, 'l', dict(TK, yaw=-120, cyaw=-10, py=-14, lean=6, l=(4, 0, 12, -110, 20), r=(-8, 6, -10, -140, 40, 10))), (16, 'l', dict(yaw=-196, py=-6, tilt=12, l=(4, 0, 12, -170, 20), r=(-10, 56, -4, -210, 30, 20), Rb=(-6, -8, 22))), (22, '!l', dict(yaw=-262, cyaw=8, py=-1, tilt=42, ctilt=-14, r=(4, 128, 86, -295, 10, 0), l=(4, 0, 12, -215, 14), Lb=(32, 6, 8), Rb=(-24, -24, -12))), (29, 'l', dict(yaw=-318, py=-4, tilt=26, r=(48, 92, 34, -340, 10), l=(4, 0, 12, -280, 14))), (37, 'lr', dict(yaw=-380, py=-22, tilt=0, ctilt=0, lean=12, clean=14, r=(-12, 0, -26, -414, 20, 10), l=(6, 0, 16, -360, 0, 10), Lb=(14, -12, 22), Rb=(-18, -6, 12))), (44, 'lr', dict(yaw=-412, py=-12, lean=4, clean=6, Lb=(4, -8, 28), Rb=(6, -8, 24)))])
SP['whirl'] = ('R', 18, 27, -1, [(0, 'lr', {}), (6, '.lr', dict(yaw=-10, cyaw=20, py=-20, clean=10, Lb=(30, -10, 10), Rb=(-6, -16, 24))), (12, 'l', dict(yaw=-130, cyaw=-4, py=-14, clean=4, lean=2, l=(6, 0, 10, -120, 20), r=(2, 5, 18, -150, 14), Rb=(-46, -4, 10, 10, 0), Lb=(46, -4, 10, 10, 0))), (18, '!lr', dict(yaw=-244, cyaw=-14, py=-12, l=(6, 0, 0, -196, 30), r=(-4, 0, 30, -244, 0), Rb=(-60, 2, 6, 10, 0), Lb=(58, 2, 0, 10, 0))), (24, 'r', dict(yaw=-330, py=-12, l=(12, 5, 8, -310, 20), r=(-4, 0, 24, -300, 10), Rb=(-56, 0, 0), Lb=(56, 0, 0))), (35, 'lr', dict(yaw=-402, cyaw=0, py=-16, clean=10, l=(7, 0, 20, -374, 0), r=(-12, 0, -24, -412, 16), Rb=(-20, -10, 16), Lb=(16, -8, 22)))])
SP['cart'] = ('r', 20, 26, 1, [(0, 'lr', {}), (7, '.lr', dict(yaw=-50, py=-26, clean=16, Lb=(16, 20, 20), Rb=(-16, 26, 8))), (14, '', dict(yaw=40, py=-20, tilt=64, ctilt=20, lean=10, l=(10, 6, 24, 30, 20), r=(-10, 74, -16, 0, 20, 10), Lb=(46, 4, 20, 10), Rb=(-10, 40, 24, 10))), (20, '!', dict(yaw=96, py=-14, tilt=112, ctilt=16, l=(6, 84, -34, 60, 20, 10), r=(-6, 132, 74, 60, 10, 0), Lb=(38, 32, 10, 10), Rb=(12, 54, 10, 10))), (27, '', dict(yaw=170, py=-22, tilt=60, ctilt=0, r=(10, 20, 44, 190, 10, 10), l=(4, 100, 0, 150, 20, 10), Lb=(30, 26, 10), Rb=(-20, 30, 10))), (33, 'r', dict(yaw=250, py=-28, tilt=14, lean=12, clean=14, r=(6, 0, 28, 262, 10, 10), l=(8, 24, 4, 280, 20, 14), Lb=(20, -6, 20), Rb=(-14, -10, 14))), (40, 'lr', dict(yaw=320, py=-20, tilt=0, l=(8, 0, 24, 346, 0), r=(-10, 0, -26, 300, 10)))])
SP['twoturn'] = ('R', 26, 27, -2, [(0, 'lr', {}), (5, '.lr', dict(yaw=-10, cyaw=16, py=-14, Lb=(16, -10, 20), Rb=(-6, -16, 22))), (10, 'l', dict(TK, yaw=-130, cyaw=0, py=-8, l=(4, 0, 6, -140, 20), r=(4, 4, 12, -160, 14))), (17, 'l', dict(yaw=-306, py=-4, l=(3, 0, 6, -310, 20), r=(-4, 6, -10, -320, 14), Lb=(30, -4, 14), Rb=(-30, -4, 14))), (26, '!lr', dict(yaw=-536, cyaw=-16, py=-8, l=(6, 0, 0, -540, 26), r=(-4, 0, 30, -590, 0), Rb=(-58, 6, 8, 10, 0), Lb=(56, 0, 0, 10, 0))), (32, 'r', dict(yaw=-640, l=(12, 4, 8, -660, 20), r=(-4, 0, 20, -650, 10), Rb=(-46, 0, 2), Lb=(44, 0, 4))), (42, 'lr', dict(yaw=-748, cyaw=0, py=-12, l=(6, 0, 16, -734, 0), r=(-9, 0, -18, -768, 10), Rb=(-18, -10, 14), Lb=(16, -10, 18)))])
KEYN = {'T': 'TH', 'SU': 'SU'}
def redress(fig, h0, h1, smin, hue, sat=1, val=1, *more):
    """the second dress: the colours of the body with the one strong colour (hue h0..h1, at least smin % full) turned to another hue; skin, hair and the plain cloth stay"""
    import colorsys, re, os
    for d in ('figs/', '../src/'):
        f = os.path.join(os.path.dirname(os.path.abspath(__file__)), d, 'fig_%s.h' % fig)
        if os.path.exists(f): break
    a = list(map(int, re.search(fig + r'_p\[192\] = \{([^}]*)\}', open(f).read())[1].split(',')))
    for i in range(0, 192, 3):
        h, s, v = colorsys.rgb_to_hsv(*[x / 255 for x in a[i:i + 3]])
        for a0, a1, m0, hu, sa, va in ((h0, h1, smin, hue, sat, val),) + more:      # more: further colours, six numbers each
            if a0 <= h * 360 <= a1 and s * 100 >= m0: a[i:i + 3] = [int(round(255 * x)) for x in colorsys.hsv_to_rgb(hu / 360, min(1, s * sa), min(1, v * va))]; break
    return a
class Fighter:
    def __init__(s, id, name, stance, free=None, mir=False, add=None):
        """free: what limbs do that do not strike: L=, R= (while the other hand strikes), kick=dict(both, while a foot strikes); add: numbers added to posture in every blow"""
        a, l = limbs(name); s.ka, s.kl = a / REF[0], l / REF[1]      # reach is written for the reference body and grows with the real limb
        s.force = 1.0; s.id, s.mir, s.free, s.addn = id, mir, free or {}, add or {}; s.base = stance; s.B = flipb(stance) if mir else stance; M.BASE[id] = s.B; s.n = 0
    def _clip(s, name, keys, **k):
        if s.mir: keys = [(t, how.translate(SW), flip(ch)) for t, how, ch in keys]
        return C.clip(name, s.B, *keys, **k)
    def pose(s, name, *keys, **k): s._clip(s.id + '_' + name, [(a, b, dict(base=s.base) if c is None else c) for a, b, c in keys], **k); return s.id + '_' + name
    def _style(s, q, limb, spin=0):
        q = dict(q)
        if not spin:
            if limb == 'L' and 'R' in s.free: q['R'] = s.free['R']
            if limb == 'R' and 'L' in s.free: q['L'] = s.free['L']
            if limb in 'lr' and 'kick' in s.free: q.update(s.free['kick'])
        for k, v in s.addn.items():
            if k in q: q[k] = q[k] + v
        return q
    def m(s, key, title, how, t, ht, dmg, reach, react, adv=(0, -8), pw=0, push=20, fwd=(0, 0, 0), flags=0, width=360, lift=0, w=None, h=None, f=None, b=None, tw=None, limb=None, keys=None, feet=None):
        """one move: how is a name of W or SP, or None with keys= ready written"""
        dmg = max(3, int(round(dmg * s.force))); ref = reach; S, A, R = t; name = '%s_%s' % (s.id, key.replace(' ', '')); end = S + A + R
        if how in SP and keys is None:
            lb, s0, e0, turns, K = SP[how]; ks = []; lb = limb or lb
            for tt, hw, ch in K: t_ = round(tt * S / s0) if tt <= s0 else round(S + (tt - s0) * (A + R) / e0); ch = s._style(ch, lb, 1); ch.update((h or {}) if '!' in hw else {}); ks.append((t_, hw, ch))
            q = list(s.base); ww = 360 * turns; ks.append((end, '.lr', dict(base=q, yaw=q[3] * 4 + ww, l=(None, None, None, q[25] * 3 + ww), r=(None, None, None, q[31] * 3 + ww))))
            if abs(turns) == 2:      # the numbers reach only 508 degrees: begin a whole turn earlier
                o = -180 * turns; ks[0] = (0, 'lr', dict(yaw=q[3] * 4, l=(None, None, None, q[25] * 3), r=(None, None, None, q[31] * 3))); ks = [(a_, b_, dict(c_, **{k: (v + o if k == 'yaw' else tuple(v[:3]) + (v[3] + o,) + tuple(v[4:])) for k, v in c_.items() if k == 'yaw' or k in 'lr' and len(v) > 3})) for a_, b_, c_ in ks]
            s._clip(name, ks, tumble=2, lead=3)
        elif keys is not None: lb = limb; s._clip(name, [(a, b_, dict(base=s.base) if c is None else c) for a, b_, c in keys], tumble=2, lead=3 if S >= 16 else 2)
        else:
            T = W[how]; lb = limb or T['limb']; ph = [s._style(q, lb) if q is not None else None for q in T['k']]
            for i, x in enumerate((w, h, f, b)):
                if x: ph[i] = dict(ph[i] or {}, **x)
            fe = feet or T['feet']; ks = [(0, 'lr' if fe == 'lr' else fe, {}), (tw or max(3, int(S * T['tw'])), '.' + fe, ph[0]), (S, '!' + T['hf'], ph[1]), (S + A + 1, '.' + T['hf'], ph[2])]
            if ph[3] is not None: ks.append((S + A + int(R * .45), '' + T['hf'], ph[3]))
            e = dict(base=s.base)
            if T['over']: e['lean'] = s.base[4] * 3 - 360
            ks.append((end, '.lr', e)); s._clip(name, ks, tumble=3 if T['over'] else 2, lead=4 if S >= 19 else 3 if S >= 16 else 2)
        if s.mir and lb in 'LRlr' and len(lb) == 1: lb = lb.translate(SW)
        if not flags & (F_FAR | F_RING): reach = int(round(ref * (s.kl if lb in 'lr' else s.ka) / 10)) * 10
        mv(s.id, key, title, name, S, A, R, ht, dmg, reach, react, adv[0], adv[1], lb, pw, push, fwd, flags, width, lift); M.MV[-1]['ref'] = ref; s.n += 1
    def throw(s, title, keys, dmg=32, reach=1050, push=30):
        s._clip(s.id + '_TH', [(a, b, dict(base=s.base) if c is None else c) for a, b, c in keys], tumble=2, lead=3); mv(s.id, 'T', title, s.id + '_TH', 12, 2, 24, 'U', int(round(dmg * s.force)), reach, 'SLAM', 0, 0, 'both', 1, push, (0, 12, 260), F_THROW, 500)
    def hold(s, key, title, keys, S=16, kind=1, ht='M', dmg=22, reach=1000, fwd=None, push=30, flags=0, pw=2, A=3, R=20):
        """a grip like the throw, at the end of a string or by itself. The clip runs on from the grip: 44 the other hits the floor (or flies), 78 the end. kind: 0 over the hip, 1 lifted and driven down, 2 hurled away"""
        n = s.id + '_' + key.replace(' ', ''); s._clip(n, [(a, b, dict(base=s.base) if c is None else c) for a, b, c in keys], tumble=2, lead=3); mv(s.id, key, title, n, S, A, R, ht, int(round(dmg * s.force)), reach, 'KNOCK' if kind == 2 else 'SLAM', 0, -12, 'both', pw, push, fwd or (2, S, 260), F_THROW | flags, 460, kind); s.n += 1
    def super(s, title, keys, at, reach=2500, fwd=(0, 0, 0), limb='both', width=800, a=16):
        s._clip(s.id + '_SU', [(a_, b, dict(base=s.base) if c is None else c) for a_, b, c in keys], tumble=2, lead=3); mv(s.id, 'SU', title, s.id + '_SU', at, a, 40, 'M', 70, reach, 'LAUNCH', 0, -20, limb, 3, 10, fwd, F_SUPER, width)

    def row(s, fig, G):
        """the line for the table of fighters, from the names at the top of the file"""
        if 'TUNE' in G:      # from the balance search: heavy and light blows in thousandths; steps added after a guard, to the wind-up of heavy blows, after a hit
            hv, li, bl, wi, ad = G['TUNE']; assert not wi
            for q in M.MV:
                if q['who'] != s.id or q['flags'] & F_SUPER: continue
                q['dmg'] = max(3, (q['dmg'] * (hv if q['power'] else li) + 500) // 1000)
                if not q['flags'] & F_THROW: q['blk'] += bl; q['adv'] += ad
        S = G['SUPER']; n = len(S['steps']); VC = dict(BACK='H_BACK', LEFT='H_LEFT', RIGHT='H_RIGHT', BODY='H_BODY', STAGGER='H_STAGGER', LAUNCH='A_LAUNCH', SLAM='A_LAUNCH'); hits = [(q[0], q[1], q[2], q[4] if len(q) > 4 else VC[q[2]], q[3] if len(q) > 3 else 90 if i == n - 1 else dict(LAUNCH=50, SLAM=90).get(q[2], 0)) for i, q in enumerate(S['steps'])]      # a step: when, damage, what it does, height the other hangs at (cm), its clip
        mine = [k for (w, k) in M.MI if w == s.id]; ends = [k for k in mine if not any(k + ' ' + b in mine for b in 'ABR') and k[0] not in '2TSDUZ']; N = sorted((k for k in ends if k[0] in 'ABR'), key=lambda k: -len(k)); F_ = [k[2:] for k in ends if k[0] == 'F']; K_ = [k[2:] for k in ends if k[0] == 'K']; j = lambda q: q.replace(' ', '')
        A = [k for k in N if k[0] == 'A']; B = [k for k in N if k[0] == 'B' and len(k) > 1]; ai = [A[0], (B or A[1:])[0], (A[1:] or B)[0], max(F_, key=len), max(K_, key=len), min(K_, key=len)]
        c = G['CLIPS_FOR']; cut = lambda q: q[3:]; e = G['ELEMENT']; M.fighter(s.id, fig, G['NAME'], G.get('STYLE', 0 if e[0] > e[2] else 1), hits, S['dist'], [j(q) for q in ai], idle=cut(c['idle']), intro=cut(c['intro']), win=cut(c['win']), hp=G['HEALTH'], walkf=round(G['WALK'][0] / .26), walkb=round(G['WALK'][1] / .21)); M.WHO[s.id]['walk'] = cut(c['walkf']); M.WHO[s.id].update({q: cut(c[q]) for q in ('lose', 'crouch', 'guard', 'low') if q in c}); M.WHO[s.id]['show'] = G.get('SHOW', 'fire' if e[0] > e[2] else 'arc'); M.WHO[s.id]['alt'] = redress(fig, *G['ALT']) if 'ALT' in G else None
