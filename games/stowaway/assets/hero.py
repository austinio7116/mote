"""The little climber, as pixel art built from parts: a head drawn by hand for each world, a coat, and legs and arms set by joints so that every move has many steps.
Cells are 24 x 20, the feet stand on row 18, the middle is column 11. Writes hero0..3.png (one row a move, see MOVES). The scarf is not here: the game swings it."""
import math, os
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); W, H = 24, 20; sin, cos, PI = math.sin, math.cos, math.pi
C = lambda h: tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
HEAD = [("""
...hhhh..
.hHHHhhd.
.hHdHdhd.
hhHHhhhdd
.nfffffn.
.ffefeff.
..ffffg..""", dict(H='f4f8ff', h='b8c4dc', d='6c7898', n='6a3c34', f='ffd8b0', g='e0a080', e='20182c'), dict(c='3868b8', C='5c94e0', D='22427c', l='4a3048', L='6c4860', b='8c4c30', B='b87048', a='ffd8b0')),
("""
.......g.
...GGGgg.
.GGGGggg.
GGGgggggd
Gg12222g.
.g2e2e2d.
..g222g..""", dict(G='a8e060', g='64ac44', d='2c6838', **{'1': 'ffe8b8', '2': 'f4c890'}, e='30201c'), dict(c='c87830', C='f0a848', D='8c4824', l='4c3830', L='6c5040', b='5c7c38', B='84a848', a='f4c890')),
("""
....w....
...wWq...
..wWWqq..
wwwwwwwqq
.WWWWWWq.
.WeWeWWq.
..WWWWq..""", dict(w='ffffff', W='f4e8d4', q='c8b0a0', e='342838'), dict(c='e85848', C='ff8870', D='a83840', l='e8d8c4', L='fff4e4', b='4870c0', B='70a0e8', a='f4e8d4')),
("""
..oooo...
.oOOOooq.
oOcccccq.
oOcWcccq.
oocceccq.
.oocccqq.
..oooqq..""", dict(O='ffffff', o='e8dcd0', q='a08c94', c='1c4860', W='a0fff0', e='40e0d0'), dict(c='f07840', C='ffa868', D='b04c30', l='d8ccc4', L='f4ece4', b='e8a030', B='ffd060', a='f4ece4'))]
class Cell:
    def __init__(s, w): s.a = np.zeros((H, W, 4), np.uint8); s.hd, s.hp, s.p = HEAD[w]
    def dot(s, x, y, c):
        x, y = int(math.floor(x + .5)), int(math.floor(y + .5))
        if 0 <= x < W and 0 <= y < H: s.a[y, x] = C(c) + (255,)
    def limb(s, P, c, c2=None):                                            # two wide, the lit side in c2
        for (x0, y0), (x1, y1) in zip(P, P[1:]):
            n = int(max(abs(x1 - x0), abs(y1 - y0)) * 2) + 1
            for i in range(n + 1): t = i / n; x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t; s.dot(x, y, c); s.dot(x + 1, y, c2 or c)
    def leg(s, hx, hy, fx, fy, back, toe=0, bend=1.):                          # hip, foot; the knee goes forward
        p = s.p; kx, ky = (hx + fx) / 2 + bend, (hy + fy) / 2 - .3; s.limb([(hx, hy), (kx, ky), (fx, fy - 1)], p['D'] if back else p['l'], p['l'] if back else p['L']); c, d = (p['b'], p['b']) if back else (p['b'], p['B'])
        s.dot(fx, fy, c); s.dot(fx + 1, fy, c); s.dot(fx + 2, fy - toe, d); s.dot(fx, fy - 1, c); s.dot(fx + 1, fy - 1, d)
    def torso(s, x, y, h=4, lean=0.):
        p = s.p
        for j in range(h):
            o = lean * (1 - j / max(1, h - 1)); w = 5 if j < h - 1 else 6
            for i in range(w): s.dot(x - 2 + i + o, y + j, p['C'] if i > w - 3 and j < 2 else p['D'] if i == 0 or j == h - 1 else p['c'])
    def arm(s, x, y, hx, hy, back=0): p = s.p; s.limb([(x, y), (hx, hy)][:2], p['D'] if back else p['C']) if 0 else None; n = int(max(abs(hx - x), abs(hy - y)) * 2) + 1; [s.dot(x + (hx - x) * i / n, y + (hy - y) * i / n, p['D'] if back else p['C']) for i in range(n)]; s.dot(hx, hy, p['a']); s.dot(hx + 1, hy, p['a']) if not back else None
    def head(s, x, y, blink=0, tip=0):
        R = s.hd.strip('\n').split('\n')
        for j, r in enumerate(R):
            for i, c in enumerate(r):
                if c == '.': continue
                if c == 'e' and blink: c = {0: 'g', 1: '1', 2: 'q', 3: 'c'}[HEAD.index((s.hd, s.hp, s.p))]
                s.dot(x - 4 + i + (tip if j < 3 else 0), y + j, s.hp[c])
def fig(w, hipx=11, hipy=14., lean=0., f0=(9, 18), f1=(12, 18), h0=(8, 13), h1=(14, 13), hx=0, hy=0, blink=0, tip=0, toe0=0, toe1=0, th=4, bend=1., armtop=1, bend0=None):
    """f0, h0: the far foot and hand"""
    s = Cell(w); ty = hipy - th + 1; X = hipx + lean; s.arm(X - 1, ty + armtop, *h0, back=1); s.leg(hipx - 1, hipy, *f0, True, toe0, bend if bend0 is None else bend0); s.leg(hipx, hipy, *f1, False, toe1, bend); s.torso(hipx, ty, th, lean); s.head(X + .5 + hx, ty - 7 + hy + 1, blink, tip); s.arm(X + 1, ty + armtop, *h1); return s.a
BACK = """
..oooo...
.oOOOooq.
oOOOOoooq
oOOOoooqq
oOOooooqq
.oooooqq.
..ooqqq.."""
def saw(q): q %= 1; return q * 2 if q < .5 else 1 - E((q - .5) * 2)                # planted while the body goes by, then quickly up to the next hold
def ladder(w, q):                                                          # seen from behind: a hand and the other foot hold while the body goes up past them
    s = Cell(w); p = s.p; sway = .7 * sin(2 * PI * q); x = 11 + sway; a, b = saw(q), saw(q + .5); g = {'o': '8e98b4', 'O': 'c4d0e4', 'q': '5a6484'}
    for sx, k, hx in ((-3, a, 6), (3, b, 16)): hy = 3.5 + 8 * k; ex, ey = x + sx * 1.9, max(hy, 11) + 1.2; s.limb([(x + sx, 12.5), (ex, ey)], p['D'], p['c']); s.arm(ex, ey, hx, hy); s.dot(hx - 1 if sx > 0 else hx + 1, hy, p['a'])
    for sx, k in ((-2, b), (1.6, a)): fy = 14.2 + 4.8 * k; kx = x + sx * 1.9; s.limb([(x + sx * .8, 15), (kx, (15 + fy) / 2 - .6), (x + sx * 1.3, fy - 1)], p['l'], p['L']); s.dot(x + sx * 1.3, fy, p['b']); s.dot(x + sx * 1.3 + 1, fy, p['B']); s.dot(x + sx * 1.3, fy + 1, p['b']); s.dot(x + sx * 1.3 + 1, fy + 1, p['b'])
    s.torso(x - .5, 11, 5); s.hd = BACK if w == 3 else s.hd; R = s.hd.strip('\n').split('\n'); [s.dot(x - 4 + i, 4 + j, s.hp.get(c, s.hp.get('h', s.hp.get('g', s.hp.get('w', 'ffffff'))) if c in 'fe' else 'ffffff')) for j, r in enumerate(R) for i, c in enumerate(r) if c != '.']
    if w == 3: [s.dot(x - 2 + i, 11 + j, g['O'] if j == 0 or i == 0 and j < 3 else g['q'] if i == 4 or j == 3 else g['o']) for j in range(4) for i in range(5)]; s.dot(x - 1, 13, '40e0d0'); s.dot(x + 1, 13, 'ff7058')
    return s.a
def rope(w, q):                                                            # knees up, then the legs push: hand over hand
    k = .5 - .5 * cos(4 * PI * q); a, b = saw(q), saw(q + .5); return fig(w, 7.4, 15.4 - 1.6 * k, .5, (9, 19 - 2.4 * (1 - k)), (10, 17.6 - 2.4 * (1 - k)), (10.6, 4.5 + 7 * a), (10.6, 4.5 + 7 * b), -.2, .3, bend=1.6 + 1.5 * (1 - k), bend0=.9 + 1.5 * (1 - k), toe1=1)
def wall(w, q):                                                            # palms and soles flat on it
    a, b = saw(q), saw(q + .5); return fig(w, 9 + .3 * sin(4 * PI * q), 14.4, .4, (12, 14 + 4.6 * b), (12, 14 + 4.6 * a), (14, 4.5 + 7 * a), (14, 4.5 + 7 * b), -.3, .2, bend=-.8, bend0=-.8, toe0=1, toe1=1)
def spun(a, deg):                                                          # turned about the middle, by way of a picture eight times the size
    from PIL import Image; q = Image.new('RGBA', (32, 32)); ys, xs = np.nonzero(a[..., 3]); b = Image.fromarray(a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]); q.paste(b, (16 - b.width // 2, 16 - b.height // 2)); q = q.resize((256, 256), 0).rotate(deg, 0).crop((32, 48, 224, 208)); return np.array(q)[4::8, 4::8]
DARK = {'c': '18202c', 'W': '2c3848', 'e': '222c3a'}
def lying(w, arm=0, lit=1., up=0, legs=0):                                  # on the back, feet to the front; arm 0 to 1: it reaches for the sky
    s = Cell(w); p = s.p; Y = 16 - up; s.arm(8, Y, 4, Y + 1.6, back=1); s.limb([(12, Y), (15.5, Y - .4 - legs * 2.2), (18.4, Y + 1 - legs * 1.2)], p['D'], p['l']); s.limb([(12, Y), (15, Y - 1 - legs * 3), (18, Y + .6 - legs * 2.6)], p['l'], p['L']); [s.dot(19 + i, Y + 1 - j - legs * 2.6, p['B'] if i else p['b']) for i in range(2) for j in range(3)]
    for i in range(6): [s.dot(8 + i, Y - 1 + j, p['C'] if j == 0 else p['D'] if j == 2 else p['c']) for j in range(3)]
    R = np.rot90(np.array([list(r.ljust(9, '.')) for r in s.hd.strip('\n').split('\n')]), 1)
    for j, r in enumerate(R):
        for i, c in enumerate(r):
            if c != '.': s.dot(2 + i, Y - 5 + j, DARK[c] if lit <= 0 and c in DARK and w == 3 else s.hp[c])
    a = arm; s.arm(10, Y - 1, 11 + 3 * (1 - a) + 1.5 * a, Y - .4 - 7.6 * a) if a else s.arm(10, Y, 14, Y + 1.6); return s.a
def away(w, q):                                                            # walking off into a door, seen from behind
    s = Cell(w); p = s.p; b = abs(sin(2 * PI * q)); y = 11 - .8 * b; k = sin(2 * PI * q); g = {'o': '8e98b4', 'O': 'c4d0e4', 'q': '5a6484'}
    for sx, u in ((-1, k), (1, -k)): s.limb([(11 + sx * 3 - .5, y + .5), (11 + sx * 3.9 - .5, y + 4 - max(0, u))], p['D'], p['c']); s.dot(11 + sx * 3.9, y + 4.6 - max(0, u), p['a'])
    for sx, u in ((-1.6, -k), (1.4, k)): f = 18 - 2.4 * max(0, u); s.limb([(11 + sx - .3, y + 4), (11 + sx - .3, f - 1)], p['l'], p['L']); s.dot(11 + sx, f, p['b']); s.dot(12 + sx, f, p['B'])
    s.torso(10.7, y, 5); R = BACK.strip('\n').split('\n'); [s.dot(7 + i, y - 7 + j, s.hp.get(c, 'ffffff')) for j, r in enumerate(R) for i, c in enumerate(r) if c != '.']
    [s.dot(9 + i, y + j, g['O'] if j == 0 or i == 0 and j < 3 else g['q'] if i == 4 or j == 3 else g['o']) for j in range(4) for i in range(5)]; s.dot(10, y + 2, '40e0d0'); s.dot(12, y + 2, 'ff7058'); return s.a
def prone(w):                                                              # on the face, head to the front
    a = lying(w)[:, ::-1]; a = np.roll(a, -1, 1); b = Cell(w); b.a = a.copy(); b.a[:, 12:] = 0; R = np.rot90(np.array([list(r.ljust(9, '.')) for r in BACK.strip('\n').split('\n')]), 3)
    for i in range(12, 14): b.a[:, i] = a[:, i]
    for j, r in enumerate(R):
        for i, c in enumerate(r):
            if c != '.': b.dot(13 + i, 11 + j, b.hp.get(c, 'ffffff'))
    return b.a
BONES = ["""
......bbbbbb......
.....bWWWWWWb.....
....bWWWWWWWWb....
....bWkkWWkkWb....
....bWkkWWkkWb....
....bWWWkkWWWb....
.....bWkWkWWb.....
W.....bWWWWb.....W
WW...bbbWWbbb...WW
.WWWWWWWWWWWWWWWW.
...bbbbWWWWbbbb...
.....bWbWWbWb.....
.....bbWWWWbb.....
......bWWWWb......
.....bWWbbWWb.....
.....bWb..bWb.....
....bWb....bWb....
....bWW....bWW....""", """
.WW.bbbbbbbb...WW.
..W.bWWWWWWb...W..
..WbWWWWWWWWb.WW..
..WbWkkWWkkWb.W...
..WbWkkWWkkWb.W...
..WbWWWkkWWWbWW...
..WWbWkWkWWb.W....
...W.bWWWWb.WW....
...WWbbWWbbWW.....
....WWWWWWWW......
....bbbWWbbb......
.....bWWWWWb......
.....bbWWbb.......
......bWWWWb......
.....bWWbbWWb.....
....bWWb..bWWb....
....bWb....bWb....
...WWb......bWW..."""]
def bones(w, k):
    s = Cell(w)
    for j, r in enumerate(BONES[k].strip('\n').split('\n')):
        for i, c in enumerate(r):
            if c != '.': s.dot(2 + i, 1 + j, {'b': '203890', 'W': 'f4ffff', 'k': '101840'}[c])
    return s.a
def run(w, i, n):
    p = 2 * PI * i / n; bob = -.9 * abs(sin(p + .4)); hip = 13.6 + bob
    def foot(q): x = 4.6 * cos(q); up = max(0, -sin(q)); return 10.5 + x, 18 - 3.9 * up ** .8, up       # on the ground going back, lifted coming forward
    a, b = foot(p + PI), foot(p); A = 3.6 * cos(p); return fig(w, 11, hip, 1.2, a[:2], b[:2], (11.5 + A, hip - 1.6 - abs(A) * .25), (11.5 - A, hip - 1.4 - abs(A) * .3), .3, .2 * abs(sin(p)), toe0=1 if a[2] > .3 else 0, toe1=1 if b[2] > .3 else 0, bend=1.4)
E = lambda t: t * t * (3 - 2 * t)
def moves(w):
    M = []
    M.append([fig(w, hy=[0, 0, 0, 1, 1, 1][i], h0=(8, 13 + (i > 2)), h1=(14, 13 + (i > 2)), blink=0) for i in range(6)])                                                          # 0 stand, breathing
    M.append([run(w, i, 12) for i in range(12)])                                                                                                                                  # 1 run
    M.append([fig(w, 10, 14, -1.4, (12, 18), (15, 18), (7, 11), (6, 12), -.4, 0, toe1=1, bend=-.6), fig(w, 10, 14, -.8, (11, 18), (14, 18), (8, 12), (8, 12), 0, 0)])               # 2 turning round
    M.append([fig(w, 11, 13, .6, (8, 18), (10, 17), (9, 8), (15, 7), 0, -.4, bend=.8), fig(w, 11, 13, .5, (9, 18), (13, 15), (8, 10), (15, 8), 0, -.2, bend=1.8), fig(w, 11, 13, .2, (9, 17), (13, 15), (7, 11), (16, 10), 0, 0, bend=1.6)])    # 3 up: spring, rise, slow
    M.append([fig(w, 11, 13, 0, (8, 16), (13, 16), (6, 10), (16, 9), 0, 0, bend=1.4), fig(w, 11, 13, -.2, (8, 17), (13, 17), (6, 8), (16, 7), 0, .3, bend=1), fig(w, 11, 13, -.2, (9, 18), (12, 17), (6, 7), (16, 6), 0, .3, bend=.8)])             # 4 down
    M.append([fig(w, 11, 16, .4, (7, 18), (14, 18), (7, 15), (16, 15), .4, 0, th=3, bend=2), fig(w, 11, 15, .2, (8, 18), (13, 18), (8, 14), (15, 14), .2, 0, th=4, bend=1.4)])         # 5 landing
    M.append([fig(w, 11, 16, .6, (8, 18), (12, 18), (9, 16), (15, 16), .6, .6, th=3, bend=2.2)] + [fig(w, 11, 16, 1, (9 + 2.2 * cos(p + PI), 18 - max(0, -sin(p + PI))), (12 + 2.2 * cos(p), 18 - max(0, -sin(p))), (10, 17), (16, 17), .8, .6, th=3, bend=1.8) for p in [2 * PI * i / 6 for i in range(6)]])      # 6 low, and creeping
    M.append([fig(w, 11 - .3 * sin(p), 15, 0, (10 - .8 * sin(p), 19), (11 - 1.2 * sin(p), 19), (14, 8), (15, 9), 0, .4, bend=.4) for p in [2 * PI * i / 6 for i in range(6)]])       # 7 hanging from an edge
    P = []
    for i in range(7): t = E(i / 6); P.append(fig(w, 10 + t, 15 - t * 1, .8 * sin(t * PI), (10 - t, 19 - t), (11 + t + 2.2 * sin(t * PI), 19 - t - 3 * sin(t * PI)), (14 - t * 6, 8 + 5 * t), (15 - t, 9 + 4 * t), .5 * sin(t * PI), .4 - .4 * t, bend=.6 + 1.5 * sin(t * PI)))
    M.append(P)                                                                                                                                                                  # 8 pulling up
    M.append([ladder(w, i / 8) for i in range(8)])                                                                                                                                  # 9 up a ladder
    M.append([fig(w, 11, 14, a, (8, 18), (13 + (i > 0), 18), (7, 12), h, a * .3, 0) for i, (a, h) in enumerate([(-1, (7, 9)), (-.6, (8, 8)), (1.3, (17, 12)), (1.2, (18, 13)), (.6, (16, 13))])])        # 10 striking
    M.append([fig(w, 11, 14, a, (8, 18), (13, 18), (8, 13), h, a * .3, 0) for a, h in [(-1, (7, 8)), (.6, (15, 7)), (1.2, (17, 11)), (.5, (15, 13))]])                                      # 11 throwing
    M.append([fig(w, 10, 14, -1, (8, 17), (14, 16), (5, 10), (15, 9), -.5, 0, blink=1, bend=.6)])                                                                              # 12 hurt
    M.append([fig(w, 11, 14, -.6, h0=(8, 13), h1=(14, 13), hx=-.2, hy=-.2, tip=-1)])                                                                                            # 13 looking up
    M.append([fig(w, blink=1)])                                                                                                                                                 # 14 a blink
    a = fig(w, 11, 14.6, .2, (7, 18), (14, 17), (6, 8), (16, 8), 0, 0, blink=1, bend=1.6); M.append([spun(a, 45 * i) for i in range(8)])                                                    # 15 thrown, head over heels
    M.append([fig(w, 11, 14, .8 + .2 * sin(p), (9 + 2.4 * cos(p + PI), 18 - 1.4 * max(0, -sin(p + PI))), (12 + 2.4 * cos(p), 18 - 1.4 * max(0, -sin(p))), (15, 12), (16, 13), .3, 0, bend=1.4) for p in [2 * PI * i / 8 for i in range(8)]])   # 16 pushing
    M.append([lying(w, legs=1), lying(w, up=2, legs=.5), lying(w)] + [lying(w, arm=a) for a in (.35, .7, 1, 1, .6)] + [lying(w, lit=0)])                                                             # 17 down, a bounce, still; a hand goes up, and falls; the light goes out
    M.append([rope(w, i / 8) for i in range(8)]); M.append([wall(w, i / 8) for i in range(8)])                                                                                        # 18 up a rope, 19 up a wall
    M.append([away(w, i / 8) for i in range(8)])                                                                                                                                  # 20 away, into a door
    kn = fig(w, 10, 16.4, 0, (7, 18), (11, 18), (8, 17), (13, 16), 0, 0, blink=0, th=4, bend=2.4)
    M.append([fig(w, 10, 14, -1, (8, 18), (14, 18), (9, 13), (12, 12), -.6, .3, blink=1), fig(w, 10, 15.4, -.4, (7, 18), (13, 18), (9, 15), (12, 14), 0, .6, blink=1, bend=2.4), kn, fig(w, 10, 16.4, .8, (7, 18), (11, 18), (9, 18), (12, 18), 1.2, 1.4, blink=1, bend=2.4), spun(fig(w, 10, 16.4, .8, (7, 18), (11, 18), (9, 18), (12, 18), 1, 1, blink=1, bend=2.4), -45), prone(w)])      # 21 to the knees, and on the face
    M.append([bones(w, 0), bones(w, 1), fig(w, 11, 14, -1.2, (8, 18), (13, 18), (6, 14), (13, 14), -.8, .3, blink=1), fig(w, 11, 14, 1.2, (8, 18), (13, 18), (9, 14), (16, 14), .8, .3, blink=1), spun(fig(w, 11, 14, -1.6, (8, 18), (13, 18), (5, 13), (7, 12), -1.2, .4, blink=1), 70), fig(w, 11, 14, 0, (9, 18), (12, 18), (8, 14), (15, 3), 0, 0), fig(w, 11, 14, 0, (9, 18), (12, 18), (8, 14), (17, 5), 0, 0)])      # 22 bones, bones, dizzy, dizzy, limp, waving
    return M
if __name__ == '__main__':
    for w in range(4):
        M = moves(w); n = max(map(len, M)); a = np.zeros((len(M) * H, n * W, 4), np.uint8)
        for j, m in enumerate(M):
            for i, c in enumerate(m): a[j * H:j * H + H, i * W:i * W + W] = c
        Image.fromarray(a, 'RGBA').save(f'{HERE}/hero{w}.png')
    print('hero', a.shape, [len(m) for m in M])
