"""The players: a jointed figure in metres (x to its right, y up, z towards the net), posed stroke by stroke, lit and turned into small pixel pictures of 16 numbers (0 is nothing).
  players.py sheet OUT.png        every picture, both sides, two bodies, at six times the size
  players.py bake                 -> src/people.h
Numbers: 1-3 skin, 4-5 hair, 6-8 shirt, 9-10 shorts, 11 shoes and socks, 12 racket, 13 strings, 14 band or cap, 15 trim."""
import sys, os, math, numpy as np
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__)); N = 72; SS = 5; FX, FY = 36, 54      # the feet stand here
V = lambda *a: np.array(a, float); SKIN, HAIR, SHIRT, SHORT, SHOE, RACK, STR, BAND, TRIM = 1, 4, 6, 9, 11, 12, 13, 14, 15; LEVELS = {1: 3, 4: 2, 6: 3, 9: 2, 11: 1, 14: 1, 15: 1}
C, S = .893, .45; LIGHT = V(-.55, .72, -.42); LIGHT /= np.linalg.norm(LIGHT)
def ry(p, a): a = math.radians(a); return V(p[0] * math.cos(a) + p[2] * math.sin(a), p[1], -p[0] * math.sin(a) + p[2] * math.cos(a))
def ik(a, b, l1, l2, hint):      # the joint between two bones; b may move closer
    d = b - a; L = np.linalg.norm(d); m = (l1 + l2) * .995
    if L > m: b = a + d / L * m; d = b - a; L = m
    u = d / max(L, 1e-6); x = (l1 * l1 - l2 * l2 + L * L) / (2 * max(L, 1e-6)); h = math.sqrt(max(0, l1 * l1 - x * x)); q = hint - u * (hint @ u); n = np.linalg.norm(q); return a + u * x + (q / n if n > 1e-6 else V(0, -1, 0)) * h, b
# a pose: pelvis, hip turn, chest turn, lean forward, lean aside, right hand, left hand (None: on the grip), right foot, left foot, where the racket points
def P(pel, hy, cy, ln, sd, rh, lh, rf, lf, rk, look=0, head=None): return dict(pel=V(*pel), hy=hy, cy=cy, ln=ln, sd=sd, rh=V(*rh), lh=None if lh is None else V(*lh), rf=V(*rf), lf=V(*lf), rk=V(*rk), look=look)
def run(ph, d, back=0):      # ph 0..1, d: which way it runs, in degrees from the net
    q = []; w = 2 * math.pi * ph; stride = .56 if not back else .32
    for s, o in ((1, 0), (-1, math.pi)):      # a foot stays down half the time, then the knee comes through high
        a = w + o; f = math.sin(a) * stride * (1 if not back else -1); up = max(0, math.cos(a)); q.append(ry(V(s * .08, up ** 1.4 * (.40 if not back else .18) + (.10 * max(0, -math.sin(a)) if not back else 0), f + (.10 * up if not back else 0)), d))
    b = .88 + .05 * abs(math.cos(w)); cy = d * .6 + 9 * math.sin(w); ln = ry(V(0, 0, 1), d); return P((ln[0] * .05, b, ln[2] * .05), d, cy, 16 * ln[2] + 4, 15 * ln[0], ry(V(.36, 1.06 + .08 * math.sin(w), .22 - .16 * math.sin(w)), cy), ry(V(-.34, 1.1 + .1 * math.sin(w), .2 + .28 * math.sin(w)), cy), q[0], q[1], ry(V(-.2, .85, .5), cy), d * .2)
POSE = {}
def add(n, *ps): POSE[n] = list(ps)
add('ready', P((0, .86, 0), 0, 0, 20, 0, (.16, 1.02, .42), None, (.38, 0, 0), (-.38, 0, 0), (-.25, .62, .74)), P((0, .8, 0), 0, 0, 24, 0, (.16, .96, .42), None, (.42, 0, 0), (-.42, 0, 0), (-.25, .62, .74)))
add('runr', *[run(i / 6, 84) for i in range(6)]); add('runl', *[run(i / 6, -84) for i in range(6)]); add('runf', *[run(i / 6, 0) for i in range(6)]); add('runb', *[run(i / 4, 0, 1) for i in range(4)])
add('fore', P((0, .88, 0), 45, 78, 8, 0, (.55, 1.32, -.2), (.62, 1.36, .32), (.36, 0, -.25), (-.3, 0, .1), (.05, .95, -.2)), P((.04, .84, -.04), 50, 100, 8, 0, (.42, 1.22, -.72), (.72, 1.2, .3), (.4, 0, -.3), (-.28, 0, .16), (.2, .55, -.8)), P((.06, .82, .02), 35, 65, 8, 6, (.62, .78, -.42), (.55, 1.22, .55), (.42, 0, -.3), (-.26, 0, .2), (.35, -.35, -.85)),
    P((.06, .9, .1), 5, 10, 6, 6, (.58, .9, .42), (-.1, 1.2, .42), (.4, 0, -.28), (-.24, 0, .24), (.96, .1, .2)), P((.03, .95, .12), -15, -30, 4, 0, (.1, 1.42, .62), (-.28, 1.3, .3), (.38, .05, -.2), (-.24, 0, .24), (-.45, .8, .35)), P((0, .95, .12), -25, -62, 4, 0, (-.36, 1.52, .22), (-.42, 1.22, .22), (.34, .06, -.08), (-.26, 0, .22), (-.35, -.15, -.9)))
add('back', P((0, .88, 0), -45, -68, 8, 0, (-.42, 1.18, -.02), None, (.28, 0, .14), (-.36, 0, -.22), (-.2, .9, -.35)), P((-.04, .84, -.04), -50, -98, 8, 0, (-.42, 1.08, -.55), None, (.26, 0, .18), (-.4, 0, -.28), (-.25, .4, -.85)), P((-.06, .82, .02), -40, -78, 8, -6, (-.52, .76, -.32), None, (.24, 0, .2), (-.42, 0, -.28), (-.4, -.35, -.8)),
    P((-.06, .9, .1), -12, -22, 6, -6, (-.44, .9, .42), None, (.22, 0, .24), (-.4, 0, -.28), (-.96, .08, .22)), P((-.02, .95, .12), 10, 22, 4, 0, (.02, 1.4, .58), None, (.22, 0, .24), (-.36, .05, -.2), (.45, .8, .35)), P((0, .95, .12), 22, 52, 4, 0, (.36, 1.5, .18), None, (.24, 0, .22), (-.32, .06, -.1), (.35, -.1, -.9)))
add('slice', P((-.02, .88, 0), -45, -80, 8, 0, (-.36, 1.5, -.2), (-.42, 1.62, -.42), (.26, 0, .2), (-.38, 0, -.24), (-.15, .75, -.6)), P((-.05, .84, .1), -30, -48, 12, -6, (-.46, .86, .4), (-.32, 1.2, -.42), (.18, 0, .32), (-.4, 0, -.3), (-.88, .42, .2)), P((-.02, .86, .14), -15, -20, 14, 0, (.12, .9, .7), (-.42, 1.22, -.5), (.18, 0, .32), (-.38, 0, -.3), (.35, .5, .78)))
add('reachr', P((.22, .68, .05), 25, 40, 16, 22, (.92, .82, .3), (-.42, 1.2, -.1), (.82, 0, .1), (-.5, .02, -.12), (.94, .3, .12)), P((.2, .72, .08), 5, 5, 14, 14, (.62, 1.12, .52), (-.4, 1.15, .1), (.8, 0, .1), (-.42, .04, -.1), (.2, .9, .3)))
add('reachl', P((-.22, .68, .05), -25, -50, 16, -22, (-.86, .82, .3), (.25, 1.2, -.42), (.5, .02, -.12), (-.82, 0, .1), (-.94, .3, .12)), P((-.2, .72, .08), -10, -15, 14, -14, (-.4, 1.1, .55), (.32, 1.15, -.3), (.42, .04, -.1), (-.8, 0, .1), (-.1, .9, .3)))
add('serve', P((0, .92, 0), 60, 66, 6, 0, (.24, 1.08, .4), (.1, 1.12, .46), (.24, 0, -.28), (-.12, 0, .22), (-.05, .4, .9)), P((.02, .9, 0), 65, 78, 0, 0, (.42, .95, -.3), (-.02, 1.66, .5), (.24, 0, -.28), (-.12, 0, .22), (.35, -.5, -.75)), P((.04, .8, .06), 65, 88, -10, 0, (.5, 1.52, -.42), (-.02, 2.05, .4), (.22, 0, -.22), (-.12, 0, .22), (.05, .97, .1)), P((.04, .9, .1), 45, 50, -4, 0, (.42, 1.66, -.22), (-.12, 1.6, .5), (.22, 0, -.12), (-.12, .02, .2), (-.1, -.95, -.25)),
    P((.02, 1.08, .2), 10, 8, 2, -10, (.22, 2.14, .3), (-.28, 1.2, .34), (.16, .16, -.1), (-.14, .14, .1), (.02, .97, .22)), P((0, .96, .3), -10, -32, 24, 0, (-.02, 1.08, .92), (-.3, 1.05, .4), (.18, .3, -.35), (-.1, 0, .32), (-.35, -.35, .85)), P((0, .88, .32), -20, -48, 26, 0, (-.42, .82, .5), (-.32, 1.0, .5), (.2, .12, .05), (-.12, 0, .36), (-.45, -.55, -.5)))
def between(a, b, t):      # a pose part of the way from one to the next
    o = {}
    for k in a: o[k] = (a[k] if a[k] is None or b[k] is None else a[k] + (b[k] - a[k]) * t) if k not in ('look', 'head') else a[k]
    if a['lh'] is None and b['lh'] is not None or b['lh'] is None: o['lh'] = a['lh'] if t < .5 else b['lh']
    r = o['rk']; o['rk'] = r / max(np.linalg.norm(r), .2); return o
# the strokes, from few drawn poses to many: (place in the list of poses). For all: 0-3 the racket goes back, 4-5 it swings, 6 the ball, 7-10 it follows through and comes back to ready
def full(n, at): q = POSE[n]; POSE[n] = [q[int(a)] if a == int(a) else between(q[int(a)], q[int(a) + 1], a - int(a)) for a in at]
RD = POSE['ready'][0]
for n in ('fore', 'back'): POSE[n] = [RD] + POSE[n] + [RD]; full(n, (.5, 1, 1.5, 2, 3, 3.55, 4, 4.45, 5, 6, 6.5))
POSE['slice'] = [RD, POSE['slice'][0], POSE['slice'][1], POSE['slice'][2], RD]; full('slice', (.4, .7, 1, 1.05, 1.35, 1.7, 2, 2.4, 3, 3.3, 3.6))
# the lob: down under the ball with an open face, then up and up
add('lobf', RD, P((.04, .8, 0), 40, 70, 14, 4, (.52, .82, -.4), (.5, 1.2, .4), (.42, 0, -.25), (-.3, 0, .12), (.35, -.3, -.8)), P((.06, .74, .06), 25, 35, 14, 8, (.6, .58, .15), (.2, 1.2, .5), (.44, 0, -.25), (-.28, 0, .2), (.75, -.3, .3)), P((.05, .84, .12), 5, 5, 4, 4, (.46, 1.05, .6), (-.2, 1.3, .45), (.4, 0, -.2), (-.26, 0, .24), (.5, .35, .7)), P((.02, .97, .1), -5, -10, -8, 0, (.24, 1.95, .5), (-.35, 1.25, .35), (.32, .05, -.1), (-.24, 0, .22), (.05, 1, .15)), RD); full('lobf', (.4, .7, 1, 1.1, 1.5, 2, 2.6, 3.2, 3.7, 4, 4.5))
add('lobb', RD, P((-.04, .8, 0), -42, -80, 14, -4, (-.46, .82, -.3), None, (.26, 0, .16), (-.42, 0, -.25), (-.35, -.3, -.8)), P((-.06, .74, .06), -28, -45, 14, -8, (-.55, .58, .2), None, (.24, 0, .22), (-.44, 0, -.25), (-.75, -.3, .3)), P((-.05, .84, .12), -8, -10, 4, -4, (-.36, 1.05, .6), None, (.24, 0, .24), (-.4, 0, -.2), (-.45, .4, .7)), P((-.02, .97, .1), 5, 15, -8, 0, (-.05, 1.92, .48), None, (.24, 0, .22), (-.32, .05, -.1), (.05, 1, .15)), RD); full('lobb', (.4, .7, 1, 1.1, 1.5, 2, 2.6, 3.2, 3.7, 4, 4.5))
# the volley: no swing, a step in and a short punch
add('volf', RD, P((.04, .84, .02), 22, 40, 12, 4, (.5, 1.3, .22), (.1, 1.3, .5), (.36, 0, -.1), (-.32, 0, .12), (.4, .85, -.15)), P((.1, .8, .16), 12, 16, 16, 8, (.58, 1.14, .66), (-.2, 1.15, .4), (.34, 0, -.2), (-.12, 0, .44), (.62, .7, .25)), P((.1, .82, .2), 4, 2, 16, 4, (.42, 1.0, .78), (-.28, 1.1, .36), (.34, 0, -.2), (-.12, 0, .44), (.4, .72, .5)), RD); full('volf', (.4, .7, 1, 1, 1.4, 1.75, 2, 2.4, 3, 3.3, 3.7))
add('volb', RD, P((-.04, .84, .02), -24, -46, 12, -4, (-.34, 1.3, .3), (-.3, 1.42, .1), (.32, 0, .12), (-.36, 0, -.1), (-.45, .85, -.1)), P((-.1, .8, .16), -14, -22, 16, -8, (-.46, 1.14, .68), (-.4, 1.2, -.3), (.12, 0, .44), (-.34, 0, -.2), (-.66, .7, .2)), P((-.1, .82, .2), -4, -6, 16, -4, (-.3, 1.0, .78), (-.42, 1.15, -.4), (.12, 0, .44), (-.34, 0, -.2), (-.35, .75, .5)), RD); full('volb', (.4, .7, 1, 1, 1.4, 1.75, 2, 2.4, 3, 3.3, 3.7))
# the stretch: a long last step, the ball, a slide down on it with the other foot dragging and a hand near the ground, and up again
for n, k in (('reachr', 1), ('reachl', -1)):
    m = lambda x, y, z: (k * x, y, z); h = lambda l: [(k * a, y, z) for a, y, z in l]; F = k > 0; rk = lambda *v: v
    foot = lambda near, far: (near, far) if F else (far, near)      # the leading foot is the right one going right
    step = P(m(.10, .80, .02), k * 40, k * 66, 14, k * 14, m(.62, .95, -.42) if F else (-.5, .95, -.32), m(-.42, 1.2, .1) if F else (.2, 1.25, -.3), *foot(m(.66, .10, .06), m(-.42, .02, -.1)), m(.5, .15, -.8))
    low = P(m(.24, .64, .05), k * 28, k * 40, 18, k * 26, m(.93, .74, .02) if F else (-.84, .74, .06), m(-.42, 1.14, -.12) if F else (.3, 1.18, -.42), *foot(m(.88, 0, .1), m(-.52, .03, -.12)), m(.9, .02, -.4))
    hit = P(m(.26, .60, .06), k * 24, k * 30, 18, k * 27, m(.98, .78, .32) if F else (-.90, .78, .32), m(-.42, 1.12, -.16) if F else (.3, 1.14, -.45), *foot(m(.94, 0, .1), m(-.60, .03, -.14)), m(.94, .32, .14))
    slid = P(m(.24, .50, .06), k * 14, k * 6, 20, k * 24, m(.72, 1.12, .55) if F else (-.52, 1.1, .55), m(-.36, .62, .05) if F else (.42, .66, -.05), *foot(m(1.0, 0, .12), m(-.74, .03, -.2)), m(.3, .9, .3))
    up = P(m(.16, .66, .06), k * 8, 0, 20, k * 10, m(.4, 1.02, .5) if F else (-.1, 1.0, .5), m(-.3, .95, .25) if F else (.4, .95, .2), *foot(m(.74, 0, .1), m(-.46, .05, -.12)), (-.1, .85, .5))
    POSE[n] = [step, between(step, low, .6), low, hit, between(hit, slid, .5), slid, between(slid, slid, 0), up, between(up, RD, .55)]; POSE[n][6] = dict(slid, pel=slid['pel'] + V(-k * .03, .03, 0))
    add('turn' + ('r' if F else 'l'), P(m(-.16, .74, 0), k * 20, k * 10, 18, k * -20, m(.12, .98, .4) if F else (.0, .98, .42), None if F else (.4, 1.0, .2), *foot(m(.30, 0, .04), m(-.66, 0, .02)), (-.2, .7, .6)))      # stopping on the outer foot to go back the other way
full('serve', (0, .5, 1, 1.5, 2, 2.5, 3, 3.55, 4, 4.5, 5, 5.5, 6))      # 0 at rest, 2 the throw, 4 up, 6 the racket drops, 8 the ball, 12 done
def side(ph, d):      # the side step: always facing the net
    w = 2 * math.pi * ph; sp = .30 + .15 * math.cos(w); b = .82 + .035 * math.sin(w); return P((0, b, 0), 0, d * 6, 20, d * 3, (.18, b + .16, .42), None, (sp, max(0, math.sin(w) * d) * .1, 0), (-sp, max(0, -math.sin(w) * d) * .1, 0), (-.25, .62, .74))
add('sider', *[side(i / 6, 1) for i in range(6)]); add('sidel', *[side(i / 6, -1) for i in range(6)])
add('hop', P((0, .92, 0), 0, 0, 14, 0, (.17, 1.08, .42), None, (.24, .08, 0), (-.24, .08, 0), (-.25, .62, .74)), P((0, .74, 0), 0, 0, 26, 0, (.17, .92, .44), None, (.46, 0, 0), (-.46, 0, 0), (-.25, .6, .76)))
POSE['runr'] = [run(i / 8, 84) for i in range(8)]; POSE['runl'] = [run(i / 8, -84) for i in range(8)]; POSE['runf'] = [run(i / 8, 0) for i in range(8)]; POSE['runb'] = [run(i / 6, 0, 1) for i in range(6)]
add('cheer', P((0, .8, 0), 0, 0, 14, 0, (.42, 1.0, .2), (-.3, 1.3, .42), (.36, 0, 0), (-.36, 0, .1), (.6, -.5, .5)), P((0, .92, 0), 0, 0, -4, 0, (.44, .98, .1), (-.4, 2.0, .2), (.28, 0, 0), (-.28, 0, .1), (.6, -.55, .4)), P((0, 1.02, 0), 0, 0, -8, 0, (.5, 2.05, .1), (-.5, 2.05, .1), (.22, .1, 0), (-.22, .1, 0), (.3, .9, .1)))
add('sad', P((0, .92, 0), 0, 0, 16, 0, (.34, .72, .16), (-.34, .8, .1), (.18, 0, 0), (-.18, 0, .04), (.1, -.75, .6)), P((0, .92, 0), 0, 14, 4, 0, (.3, .74, .1), (-.3, 1.0, .02), (.18, 0, 0), (-.18, 0, .04), (.1, -.9, .3)))
add('walk', *[(lambda w: P((0, .94 + .012 * math.cos(2 * w), 0), 0, 0, 4, 0, (.3, .84, .08 - .1 * math.sin(w)), (-.3, .84, .08 + .16 * math.sin(w)), (.09, max(0, math.cos(w)) * .1, math.sin(w) * .26), (-.09, max(0, -math.cos(w)) * .1, -math.sin(w) * .26), (.15, -.62, .7)))(2 * math.pi * i / 4) for i in range(4)])
# between points: walking any way, waiting, the ball before the serve
def turned(p, a):      # the same pose, facing another way
    q = dict(p); c = math.cos(math.radians(a)); q['turn'] = a; q['hy'] = p['hy'] + a; q['cy'] = p['cy'] + a; q['look'] = p['look'] + a * .65; q['sd'] = p['sd'] * c + p['ln'] * math.sin(math.radians(a)); q['ln'] = p['ln'] * c
    for k in ('pel', 'rh', 'lh', 'rf', 'lf', 'rk'): q[k] = None if p[k] is None else ry(p[k], a)
    return q
def stroll(w): sw = math.sin(w); return P((.015 * math.cos(w), .925 + .018 * math.cos(2 * w), 0), 5 * sw, -8 * sw, 4, 0, (.29, .80 + .03 * abs(sw), .06 - .20 * sw), (-.29, .80 + .05 * abs(sw), .06 + .24 * sw), (.085, max(0, math.cos(w)) * .12, sw * .31), (-.085, max(0, -math.cos(w)) * .12, -sw * .31), (.12, -.55 - .12 * sw, .72))
WALK = [stroll(2 * math.pi * i / 8) for i in range(8)]
POSE['walk'] = WALK; add('away', *[turned(p, 180) for p in WALK]); add('walkr', *[turned(p, 82) for p in WALK]); add('walkl', *[turned(p, -82) for p in WALK])
add('idle', *[P((.03 * x, .90 + .008 * y, 0), 0, 4 * x, 7, 1.5 * x, (.20, .98 + .012 * y, .34), (-.12, 1.08 + .012 * y, .42), (.2, 0, .02), (-.2, 0, -.02), (-.55, .5, .5)) for x, y in ((-1, 0), (0, 1), (1, 0), (0, -1))])
add('twirl', *[P((0, .84, 0), 0, 0, 18, 2 * math.sin(i * math.pi / 2), (.14, .98, .42), (-.1, 1.04, .5), (.33, 0, 0), (-.33, 0, 0), (-.5 * math.cos(i * math.pi / 2), .75, .45 + .25 * math.sin(i * math.pi / 2))) for i in range(4)])
add('dribble', *[P((0, .88 - .02 * k, .02), 38, 34, 20 + 4 * k, 0, (.36, .84, .1), (-.02, .98 - .13 * k, .50), (.22, 0, -.24), (-.12, 0, .20), (.35, -.45, .75), -14) for k in (0, .5, 1, .5)])
add('strings', P((0, .92, 0), 0, 6, 8, 0, (.10, .98, .34), (-.03, 1.36, .40), (.17, 0, 0), (-.17, 0, .04), (-.05, 1, .12)), P((0, .92, 0), 0, 0, 8, 0, (.10, .98, .34), (.05, 1.44, .40), (.17, 0, 0), (-.17, 0, .04), (-.05, 1, .12)))
add('wipe', P((0, .92, 0), 0, 10, 6, 0, (.32, .78, .1), (-.18, 1.60, .22), (.17, 0, 0), (-.17, 0, .04), (.2, -.75, .5)), P((0, .92, 0), 0, 4, 9, 0, (.32, .78, .1), (.06, 1.58, .26), (.17, 0, 0), (-.17, 0, .04), (.2, -.75, .5)))
add('fist', P((0, .86, 0), 0, 14, 12, 0, (.34, .86, .16), (-.26, 1.12, .34), (.24, 0, -.04), (-.24, 0, .1), (.3, -.7, .5)), P((0, .82, 0), 0, 8, 15, 0, (.34, .84, .16), (-.22, 1.34, .36), (.26, 0, -.04), (-.26, 0, .1), (.3, -.7, .5)), P((0, .85, 0), 0, 10, 12, 0, (.34, .86, .16), (-.23, 1.24, .38), (.25, 0, -.04), (-.25, 0, .1), (.3, -.7, .5)))
# the match is over: arms to the sky, then down on the knees, or bent over with the hands on them; and the handshake
add('win', P((0, .78, 0), 0, 0, 14, 0, (.36, .95, .2), (-.36, .95, .2), (.26, 0, 0), (-.26, 0, .04), (.5, -.5, .5)), P((0, 1.06, 0), 0, 0, -8, 0, (.42, 1.95, .1), (-.42, 1.95, .1), (.2, .2, -.1), (-.18, .12, -.05), (.3, .9, .1)), P((0, 1.16, 0), 0, 0, -10, 0, (.46, 2.18, .08), (-.46, 2.18, .08), (.24, .3, -.22), (-.2, .24, .05), (.25, .95, .05)), P((0, .82, 0), 0, 0, 6, 0, (.48, 1.8, .1), (-.48, 1.8, .1), (.28, 0, 0), (-.28, 0, .05), (.4, .85, .1)),
    P((0, .93, 0), 0, 5, -8, 3, (.5, 1.98, .05), (-.5, 1.96, .05), (.2, 0, 0), (-.2, 0, .04), (.3, .95, .05)), P((0, .93, 0), 0, -5, -8, -3, (.47, 2.0, .05), (-.52, 1.92, .05), (.2, 0, 0), (-.2, 0, .04), (.15, .98, .05)))
add('kneel', P((0, .62, .02), 0, 0, 4, 0, (.42, 1.2, .2), (-.42, 1.2, .2), (.2, .03, -.42), (-.2, .03, -.42), (.5, -.3, .5)), P((0, .47, .02), 0, 0, -16, 0, (.44, 1.52, .02), (-.44, 1.52, .02), (.2, .06, -.42), (-.2, .06, -.42), (.3, .9, 0)), P((0, .47, .02), 0, 0, -20, 0, (.42, 1.56, .0), (-.46, 1.5, .0), (.2, .06, -.42), (-.2, .06, -.42), (.2, .95, 0)))
add('slump', P((0, .84, -.06), 0, 0, 40, 0, (.22, .66, .24), (-.22, .66, .24), (.24, 0, 0), (-.24, 0, 0), (.5, -.55, .4)), P((0, .82, -.06), 0, 0, 46, 0, (.22, .64, .26), (-.22, .64, .26), (.24, 0, 0), (-.24, 0, 0), (.5, -.55, .4)))
add('shake', P((0, .92, 0), 0, -14, 8, 0, (.32, .82, .05), (-.10, 1.12, .52), (.14, 0, -.12), (-.14, 0, .14), (.25, -.75, .4)), P((0, .92, 0), 0, -14, 9, 0, (.32, .82, .05), (-.10, 1.02, .52), (.14, 0, -.12), (-.14, 0, .14), (.25, -.75, .4)))
# the smash: back under it with the free arm pointing, up off the ground, the legs change over in the air
add('smash', RD, P((.02, .86, -.02), 60, 70, -2, 0, (.42, 1.45, -.3), (-.05, 1.75, .45), (.3, 0, -.3), (-.16, 0, .22), (.05, .95, -.3)), P((.03, .80, 0), 62, 80, -8, 0, (.48, 1.55, -.38), (-.05, 2.0, .38), (.3, 0, -.3), (-.16, 0, .22), (.0, .95, -.2)), P((.03, 1.05, .05), 42, 46, -6, 0, (.42, 1.86, -.16), (-.12, 1.7, .45), (.2, .32, -.3), (-.14, .14, .1), (-.1, -.9, -.4)), P((.02, 1.22, .12), 8, 6, 2, -9, (.22, 2.32, .32), (-.28, 1.38, .34), (.18, .42, .12), (-.16, .22, -.24), (.02, .97, .22)),
    P((.0, 1.06, .24), -14, -32, 22, 0, (.0, 1.3, .92), (-.3, 1.16, .4), (.18, .18, .26), (-.14, .12, -.34), (-.35, -.4, .85)), P((0, .82, .28), -20, -48, 26, 0, (-.40, .84, .52), (-.32, 1.0, .5), (.2, 0, .38), (-.14, .04, -.2), (-.45, -.55, -.5)), RD); full('smash', (.4, .8, 1.2, 1.7, 2, 2.4, 3, 3.5, 4, 4.45, 5, 5.5, 6, 6.6))
for n, l in POSE.items():      # what hangs loose is a little late: a tail of hair, the hem of a skirt
    ring = n in ('runr', 'runl', 'runf', 'runb', 'walk', 'away', 'walkr', 'walkl', 'sider', 'sidel', 'idle', 'twirl')
    for i, p in enumerate(l):
        o = l[i - 1] if i or ring else p; q = dict(p); a = math.radians(p.get('turn', 0)); q['loose'] = V(*np.clip([-(p['cy'] - o['cy']) * .0045 * math.cos(a) - p['pel'][0] * .5, -(p['pel'][1] - o['pel'][1]) * 1.2, (p['cy'] - o['cy']) * .0045 * math.sin(a)], -.12, .12))
        if n[:3] == 'run' and n != 'runb': d = {'runr': 84, 'runl': -84, 'runf': 0}[n]; q['loose'] = q['loose'] + ry(V(0, .10, -.13), d)
        l[i] = q
ORDER = 'ready runr runl runf runb fore back slice reachr reachl serve walk lobf lobb volf volb sider sidel hop turnr turnl away walkr walkl idle twirl dribble strings wipe fist win kneel slump shake smash'.split(); LIST = [(n, i) for n in ORDER for i in range(len(POSE[n]))]
# who there is. w: how broad, hip, sh: half the width there, arm, leg: how thick, k: how tall, hd: the head, hair, skirt, slv: how far the sleeve comes down, shl: how far the shorts do
BODY = dict(man=dict(w=1., hip=.115, sh=.2, arm=.052, leg=.082, hair='short', skirt=0), woman=dict(w=.86, hip=.115, sh=.165, arm=.044, leg=.072, hair='tail', skirt=1),
    big=dict(w=1.26, hip=.135, sh=.245, arm=.07, leg=.104, hair='bald', skirt=0, k=1.06, slv=.62, shl=.62), lanky=dict(w=.88, hip=.105, sh=.19, arm=.044, leg=.068, hair='short', skirt=0, k=1.12, shl=.8), curly=dict(w=.98, hip=.115, sh=.2, arm=.05, leg=.08, hair='curly', skirt=0),
    junior=dict(w=.92, hip=.1, sh=.165, arm=.046, leg=.074, hair='mop', skirt=0, k=.86, hd=1.16, shl=.9), bun=dict(w=.88, hip=.118, sh=.175, arm=.046, leg=.078, hair='bun', skirt=0, k=1.05, slv=0, shl=.42), bob=dict(w=.9, hip=.12, sh=.165, arm=.046, leg=.074, hair='bob', skirt=1, k=.97))
def caps(po, b):      # the figure as round-ended sticks: (from, to, thick there, thick here, what)
    o = []; A = lambda m, p, q, r, r2=None: o.append((p, q, r, r if r2 is None else r2, m)); pel = po['pel']; ln, sd = math.radians(po['ln']), math.radians(po['sd']); up = V(math.sin(sd), math.cos(ln) * math.cos(sd), math.sin(ln)); up /= np.linalg.norm(up); lo = po.get('loose', V(0, 0, 0)); eh = lambda x: ry(V(x, -1, -.35), po.get('turn', 0)); sv = b.get('slv', .55); ch = pel + up * .43; nk = pel + up * .56; w = b['w']
    face = ry(V(0, 0, 1), po['cy'] * .35 + po['look']); hd = nk + up * .06 + V(0, .13, 0) + ry(V(0, 0, 1), po['cy'] * .4) * .03
    for s, f in ((1, po['rf']), (-1, po['lf'])):
        h = pel + ry(V(s * b['hip'], -.04, 0), po['hy']); kn, ft = ik(h, f + V(0, .09, 0), .46, .46, ry(V(s * .25, 0, 1), po['hy'])); mid = h + (kn - h) * .55; mid = h + (kn - h) * b.get('shl', .55); A(SHORT if not b['skirt'] else SKIN, h, mid, b['leg'] * 1.32 * (1 if not b['skirt'] else .9), b['leg'] * 1.3 if not b['skirt'] else b['leg'] * .95); A(SKIN, mid, kn, b['leg'] * .92, b['leg'] * .78); A(SKIN, kn, kn + (ft - kn) * .7, b['leg'] * .8, b['leg'] * .66); A(SHOE, kn + (ft - kn) * .72, ft, b['leg'] * .66); toe = ry(V(0, 0, 1), po['hy'] * .8); A(SHOE, ft + V(0, -.045, 0) - toe * .05, ft + V(0, -.05, 0) + toe * .15, .062)
    A(SHORT, pel + ry(V(.07, 0, 0), po['hy']), pel + ry(V(-.07, 0, 0), po['hy']), .125 * w)
    if b['skirt']:
        for q in range(8): d = ry(V(0, 0, 1), q * 45); A(SHORT, pel + d * .07, pel + d * .17 + V(0, -.2, 0) + lo * .8, .07)
    shr, shl = ch + ry(V(b['sh'], .04, 0), po['cy']), ch + ry(V(-b['sh'], .04, 0), po['cy']); A(SHIRT, pel + V(0, .06, 0), ch, .125 * w, .155 * w); A(SHIRT, shr, shl, .088 * w); A(SHIRT, (shr + shl) / 2 - up * .12, pel + up * .1, .15 * w, .12 * w); A(SKIN, ch + up * .08, nk + up * .05, .055)
    rh = po['rh']; el, rh = ik(shr, rh, .29, .28, eh(.35)); sv and A(SHIRT, shr, shr + (el - shr) * sv, b['arm'] * 1.35); A(SKIN, shr + (el - shr) * max(0, sv - .05), el, b['arm']); A(SKIN, el, rh, b['arm'] * .95, b['arm'] * .9)
    rk = po['rk'] / np.linalg.norm(po['rk']); lh = po['lh'] if po['lh'] is not None else rh + rk * .1; el2, lh = ik(shl, lh, .29, .28, eh(-.35)); sv and A(SHIRT, shl, shl + (el2 - shl) * sv, b['arm'] * 1.35); A(SKIN, shl + (el2 - shl) * max(0, sv - .05), el2, b['arm']); A(SKIN, el2, lh, b['arm'] * .95, b['arm'] * .9)
    r = .145 * b.get('hd', 1); H = b['hair']; A(SKIN, hd, hd, r); ball = lambda p, q, m=HAIR: A(m, p, p, q)
    if H == 'bald': ball(hd - V(0, .075, 0) + face * .055, r * .72); ball(hd + V(0, .062, 0) - face * .02, r * .97, BAND)      # a beard, and a cap or a bare head
    else:
        ball(hd - face * .06 + V(0, .035, 0), r * 1.02); ball(hd + V(0, .062, 0) - face * .02, r * .99, BAND); ball(hd + V(0, .088, 0) - face * .045, r * .94)
    if H == 'tail': t = hd - face * .14 + V(0, .06, 0); A(HAIR, t, t - face * .1 + V(0, -.16, 0) + lo * 1.4, .05, .032); ball(hd - face * .05 - V(0, .03, 0), r * .98)
    if H == 'curly': [ball(hd + ry(V(math.sin(a) * .105, .07 + .035 * math.cos(a * 2), -abs(math.cos(a)) * .09 - .01), po['cy'] * .35 + po['look']), .085) for a in np.linspace(-1.6, 1.6, 6)]; ball(hd + V(0, .15, 0) - face * .05, .10)
    if H == 'long': A(HAIR, hd - face * .09 + V(0, .02, 0), hd - face * .12 + V(0, -.16, 0) + lo, .10, .06)
    if H == 'mop': ball(hd + V(0, .10, 0) - face * .01, r * 1.0); ball(hd - face * .05 - V(0, .02, 0), r * 1.02)
    if H == 'bun': ball(hd + V(0, .15, 0) - face * .13, .062); ball(hd - face * .05 - V(0, .02, 0), r * .98)
    if H == 'bob': ball(hd - face * .05 - V(0, .035, 0), r * 1.12); [A(HAIR, hd + ry(V(q * .10, .02, -.02), po['cy'] * .35 + po['look']), hd + ry(V(q * .115, -.12, -.03), po['cy'] * .35 + po['look']) + lo * .6, .05, .04) for q in (-1, 1)]
    return o, rh, rk
def draw(po, b, k, turn):      # -> N x N of numbers. turn: seen from the front
    k = k * b.get('k', 1); o, h, rk = caps(po, b); HEAD[0] = (h, rk); n = N * SS; Z = np.full((n, n), -9.); M = np.zeros((n, n), int); Lt = np.zeros((n, n)); f = -1. if turn else 1.
    pr = lambda p: (FX * SS + p[0] * f * k * SS, FY * SS - (p[1] * C + p[2] * f * S) * k * SS, p[1] * S - p[2] * f * C); L = LIGHT
    for a, q, r0, r1, m in o:
        ln = np.linalg.norm(q - a); st = max(1, int(ln / .02))
        for i in range(st + 1):
            t = i / st; p = a + (q - a) * t; r = r0 + (r1 - r0) * t; x, y, z = pr(p); R = r * k * SS; x0, x1, y0, y1 = int(x - R), int(x + R) + 2, int(y - R), int(y + R) + 2; x0, y0 = max(0, x0), max(0, y0); yy, xx = np.mgrid[y0:min(n, y1), x0:min(n, x1)]; u, v = (xx + .5 - x) / R, (yy + .5 - y) / R; d = u * u + v * v; ok = d < 1; w = np.sqrt(np.maximum(0, 1 - d)); zz = z + w * r; s = (slice(y0, min(n, y1)), slice(x0, min(n, x1))); ok &= zz > Z[s]
            # the light, in the eye's own directions: right, up, towards us
            l = u * -.5 + -v * .62 + w * .6; Z[s] = np.where(ok, zz, Z[s]); M[s] = np.where(ok, m, M[s]); Lt[s] = np.where(ok, l, Lt[s])
    out = np.zeros((N, N), int); zo = np.full((N, N), -9.)
    for y in range(N):
        for x in range(N):
            m = M[y * SS:y * SS + SS, x * SS:x * SS + SS]; c = np.bincount(m.ravel(), minlength=16); c0 = c[0]; c[0] = 0
            if SS * SS - c0 < SS * SS * .46: continue
            c = c * np.array([1, 1.05, 1, 1, 1., 1, 1, 1, 1, 1, 1, 1.25, 1, 1, 1.5, 1]); g = int(c.argmax()); l = Lt[y * SS:y * SS + SS, x * SS:x * SS + SS][m == g].mean(); lv = LEVELS[g]; q = 0 if lv == 1 else (int(l > .3) + int(l > .68)) if lv == 3 else int(l > .52); out[y, x] = g + q; zo[y, x] = Z[y * SS:y * SS + SS, x * SS:x * SS + SS].max()
    cut = out.copy()      # where a limb passes in front of something of its own kind, the thing behind goes dark along the edge
    for y in range(1, N - 1):
        for x in range(1, N - 1):
            g = out[y, x]
            if not g or g in (HAIR, HAIR + 1): continue
            base = max(m for m in LEVELS if m <= g)
            for v, u in ((y, x - 1), (y, x + 1), (y - 1, x)):
                if out[v, u] and zo[v, u] - zo[y, x] > .13 and LEVELS[base] > 1 and base <= out[v, u] < base + LEVELS[base]: cut[y, x] = base
    out = cut
    # the racket, one dot thin
    def dot(p, c, over=0):
        x, y, z = pr(p); x, y = int(math.floor(x / SS)), int(math.floor(y / SS))
        if 0 <= x < N and 0 <= y < N and (z > zo[y, x] - .02 or not out[y, x]) and (not over or out[y, x] in (0, STR)): out[y, x] = c
    side = np.cross(rk, V(0, 0, 1) if abs(rk[2]) < .8 else V(0, 1, 0)); side /= np.linalg.norm(side); eyev = V(0, S, -C * f); flat = np.cross(rk, eyev); fl = np.linalg.norm(flat); side = side if fl < .2 else (side * .35 + flat / fl * .65 * (1 if flat @ side > 0 else -1)); side /= np.linalg.norm(side); c = h + rk * .52
    for a in np.linspace(0, 1, 24): dot(h + rk * (-.08 + a * .4), 12 if a > .35 else 11)
    for a in np.linspace(0, 2 * math.pi, 60): dot(c + rk * math.cos(a) * .19 + side * math.sin(a) * .15, RACK)
    for i in np.linspace(-.8, .8, 9):
        for j in np.linspace(-.8, .8, 9):
            if i * i + j * j < .62: dot(c + rk * i * .19 + side * j * .15, STR, 1)
    return out
KN, KF = 15.4, 11.6; HEAD = [0]
SKINS = ['a8683c d89868 f4c496', '8c5434 bc8050 e0a874', '5c3420 845030 a87044', 'b0785c e0ac88 f8d4b4']; HAIRS = ['201814 4c3424', '14100e 34261e', '8c5c28 d09c48', '6c2c18 a85030', '908c88 d0ccc4']
KIT = [('b0bcd0 e0e8f0 fcfcff', 'b0b8c8 e8ecf4', 'f4f4f8', '2c50a0'), ('a02c28 dc4838 f47c5c', '242838 444c60', 'f8f8f8', 'fcfcfc'), ('1c5c9c 2c88cc 64b8ec', 'c8d0d8 f4f6f8', 'fcfcfc', 'f8d848'), ('b88c18 ecc030 fce878', '20284c 38447c', 'f4f4f4', '20284c'), ('1c7858 30ac78 78d8a4', '202c34 3c4c54', 'f4f8f4', 'f0f4f0')]
def pal(sk, hr, kit, band): h = lambda s: tuple(int(s[i:i + 2], 16) for i in (0, 2, 4)); L = SKINS[sk].split() + HAIRS[hr].split() + KIT[kit][0].split() + KIT[kit][1].split() + [KIT[kit][2], '34383c', 'd8d8b0', KIT[kit][3] if band else HAIRS[hr].split()[1], KIT[kit][3]]; return [(0, 0, 0)] + [h(q) for q in L]
def job(a): b, n, i, t = a; return draw(POSE[n][i], BODY[b], KF if t else KN, t)
def tip(b, n, i, t):      # where the racket's head is, in dots from the feet
    _, h, rk = caps(POSE[n][i], BODY[b]); p = h + rk * .52; f = -1. if t else 1.; k = (KF if t else KN) * BODY[b].get('k', 1); return round(p[0] * f * k), round(-(p[1] * C + p[2] * f * S) * k)
def every():
    from concurrent.futures import ProcessPoolExecutor
    J = [(b, n, i, t) for b in BODY for t in (0, 1) for n, i in LIST]
    with ProcessPoolExecutor(12) as ex: return dict(zip(J, ex.map(job, J, chunksize=4)))
if __name__ == '__main__':
    R = every()
    if sys.argv[1] == 'sheet':      # players.py sheet OUT.png bodies poses views(0,1) scale
        bs = sys.argv[3].split(',') if len(sys.argv) > 3 else list(BODY); ps = sys.argv[4].split(',') if len(sys.argv) > 4 else ORDER; vs = [int(q) for q in sys.argv[5]] if len(sys.argv) > 5 else [0, 1]; k = int(sys.argv[6]) if len(sys.argv) > 6 else 3; rows = [(b, t, n) for n in ps for b in bs for t in vs]; cols = max(len(POSE[n]) for n in ps); w = 50; S_ = Image.new('RGB', (cols * w * k, len(rows) * 52 * k), (92, 150, 70)); PL = [pal(i % 4, (i * 3) % 5, i % 5, i & 1) for i in range(len(BODY))]
        for r_, (b, t, n) in enumerate(rows):
            for i in range(len(POSE[n])): a = R[(b, n, i, t)]; p = PL[list(BODY).index(b)]; im = Image.new('RGBA', (N, N)); im.putdata([(*p[v], 255 if v else 0) for v in a.ravel()]); im = im.crop((11, 6, 61, 58)).resize((w * k, 52 * k), 0); S_.paste(im, (i * w * k, r_ * 52 * k), im)
        S_.save(sys.argv[2])
    if sys.argv[1] == 'bake':
        from coder import tight
        at = []; box = []; data = b''; big = 0; tips = [tip(b, n, i, t) for b in BODY for t in (0, 1) for n, i in LIST]
        for b in BODY:
            for t in (0, 1):
                for n, i in LIST:
                    a = R[(b, n, i, t)]; ys, xs = np.nonzero(a); y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1; q = tight(a[y0:y1, x0:x1], 4); at.append(len(data)); box.append((x0 - FX, y0 - FY, x1 - x0, y1 - y0)); data += q; big = max(big, (x1 - x0) * (y1 - y0))
        o = ['/* The players, packed by design/players.py: [body, in the order of BODY][seen from: behind, the front][picture]. Each box is where it lies from the feet, and its size. */', 'enum { %s, NPOSE };' % ', '.join('P_%s = %d' % (n.upper(), LIST.index((n, 0))) for n in ORDER), '#define POSEMAX %d' % big, '#define NBODY %d' % len(BODY), 'static const uint32_t MANAT[NBODY][2][NPOSE] = { %s };' % ','.join(map(str, at)), 'static const int8_t MANBOX[NBODY][2][NPOSE][4] = { %s };' % ','.join(str(int(v)) for q in box for v in q), 'static const int8_t MANTIP[NBODY][2][NPOSE][2] = { %s };' % ','.join(str(v) for q in tips for v in q), 'static const uint8_t MANPIC[%d] = { %s };' % (len(data), ','.join(map(str, data)))]
        o[1] = 'enum { %s, NPOSE = %d };' % (', '.join('P_%s = %d' % (n.upper(), LIST.index((n, 0))) for n in ORDER), len(LIST)); open(os.path.join(HERE, '..', 'src', 'people.h'), 'w').write('\n'.join(o) + '\n'); print(len(LIST), 'poses', len(data), 'bytes, biggest', big)
