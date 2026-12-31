#!/usr/bin/env python3
"""The two machines the small hero gets into: writes vend.png (60 x 60, below it what is behind the front plate) and works.png (96 x 84 the machine open,
below it its front, 78 x 78). Sixteen colours each, light from above on the left, no black outlines. Then mote bake."""
import os
from PIL import Image
D = os.path.dirname(os.path.abspath(__file__))
class Pic:
    def __init__(s, w, h, pal): s.w, s.h, s.pal = w, h, pal; s.p = [['.'] * w for _ in range(h)]
    def d(s, x, y, c):
        if c != ' ' and 0 <= x < s.w and 0 <= y < s.h: s.p[y][x] = c
    def g(s, x, y): return s.p[y][x] if 0 <= x < s.w and 0 <= y < s.h else '.'
    def b(s, x, y, w, h, c):
        for j in range(h):
            for i in range(w): s.d(x + i, y + j, c)
    def art(s, x, y, t):
        for j, l in enumerate(t.strip('\n').split('\n')):
            for i, c in enumerate(l): s.d(x + i, y + j, c)
    def bevel(s, x, y, w, h, hi, mid, lo, corner=None):
        s.b(x, y, w, h, mid); s.b(x, y, w, 1, hi); s.b(x, y, 1, h, hi); s.b(x, y + h - 1, w, 1, lo); s.b(x + w - 1, y, 1, h, lo); s.d(x, y, corner or hi); s.d(x + w - 1, y, mid); s.d(x, y + h - 1, mid)
    def move(s, ramp, x, y, k):      # one pixel so many steps lighter or darker on its ramp
        c = s.g(x, y)
        if c in ramp: s.d(x, y, ramp[max(0, min(len(ramp) - 1, ramp.index(c) + k))])
    def save(s, name):
        im = Image.new('RGBA', (s.w, s.h), (0, 0, 0, 0))
        for y in range(s.h):
            for x in range(s.w):
                c = s.p[y][x]
                if c != '.': v = s.pal[c]; im.putpixel((x, y), (int(v[0:2], 16), int(v[2:4], 16), int(v[4:6], 16), 255))
        im.save(D + '/' + name); print(name, len({c for r in s.p for c in r} - {'.'}), 'colours')

# ------------------------------------------------------------------ the vending machine
V = dict(k='100c1c', a='3c1026', b='701c30', c='a82c3a', d='dc4844', e='f88468', n='262c46', s='4c587c', l='8896ba', w='dce6f8', i='141a32', j='1e2a4c', m='2e4270', y='ffc850', h='fff4c4')
R = 'abcde'; S = 'nslw'
v = Pic(60, 70, V)
v.b(0, 0, 60, 60, 'c')
# the enamel: lit along the top and the left, turning away on the right and below
v.b(1, 0, 57, 1, 'e'); v.b(0, 1, 1, 58, 'e'); v.b(1, 1, 57, 1, 'd'); v.b(1, 1, 1, 58, 'd'); v.b(2, 2, 1, 57, 'd'); v.b(58, 1, 1, 59, 'b'); v.b(59, 1, 1, 59, 'a'); v.b(57, 2, 1, 57, 'b')
for x, y in ((0, 0), (59, 0)): v.d(x, y, '.')
v.d(1, 1, 'h'); v.d(2, 0, 'h'); v.d(3, 0, 'h')
# the lit sign: a steel trim, five little pictures in front of the light
v.b(4, 2, 52, 9, 'a'); v.b(5, 3, 50, 7, 'y'); v.b(5, 3, 50, 1, 'h'); v.b(4, 10, 52, 1, 'e'); v.b(55, 3, 1, 7, 'b')
for i in range(1, 5): v.b(5 + i * 10, 3, 1, 7, 'a')
P5 = ['''
...h.
.bbh.
bcbbb
bbbbb
.bbb.''', '''
.bb..
.bb..
.bbb.
.bbbb
bb.bb''', '''
.bbb.
bcbcb
bbbbb
.bbb.
..b..''', '''
..b..
.bbb.
bbbbb
.bbb.
.b.b.''', '''
..bb.
.bb..
bbbb.
..bb.
.bb..''']
for i, t in enumerate(P5): v.art(8 + i * 10, 4, t.replace('.', ' '))
# the window: a steel frame, a lamp, dim stock at the back, two shelves
v.b(3, 11, 47, 40, 'l'); v.b(3, 11, 47, 1, 'w'); v.b(3, 11, 1, 40, 'w'); v.b(49, 12, 1, 39, 'n'); v.b(48, 12, 1, 38, 's'); v.b(4, 12, 44, 38, 'i')
for r, top in enumerate((13, 27)):
    bot = 24 if not r else 48; v.b(5, top, 43, bot - top, 'i')
    for x in range(5, 48):
        d = max(0, abs(x - 26) - 13)
        for y in range(top, bot):
            q = (y - top) * (1 if not r else .72) + d * .7
            if q < 3 or (q < 4 and (x + y) & 1): v.d(x, y, 'm')
            elif q < 8 or (q < 9.5 and (x + y) & 1): v.d(x, y, 'j')
    v.b(9, top - (0 if r else 0), 34, 1, 'w') if r else v.b(9, 12, 34, 1, 'h')
    if r: v.b(5, 27, 43, 1, 'n'); v.b(12, 27, 18, 1, 'h'); v.b(32, 27, 13, 1, 'h')
def stock(x, y, t): v.art(x, y, t)
BOX, CAN, JAR = '''
jjjjj
jmmmj
jiiij
jmmmj
jjjjj''', '''
mm
mj
ij
mj
mj
jj''', '''
 mm 
jmmj
mjjj
mjij
jjjj'''
for x, y, t in ((6, 19, BOX), (29, 18, CAN), (31, 18, CAN), (44, 19, JAR), (6, 43, JAR), (11, 42, CAN), (28, 43, BOX), (28, 38, BOX), (45, 42, CAN), (28, 34, '\n jmj'), (6, 38, '\n mm\njmmj')): stock(x, y, t)
for y in (24, 48):
    v.b(4, y, 44, 1, 'w'); v.b(4, y + 1, 44, 1, 'l'); v.b(4, y + 2, 44, 1, 's' if y == 24 else 's'); 
    if y == 24: v.b(4, 27, 8, 1, 'n'); v.b(30, 27, 2, 1, 'n'); v.b(45, 27, 3, 1, 'n')
    for c in (21, 39): v.b(c - 4, y + 1, 9, 2, 'y'); v.b(c - 4, y + 1, 9, 1, 'h'); v.b(c - 3, y + 2, 3, 1, 'a'); v.b(c + 1, y + 2, 2, 1, 'a'); v.b(c - 6, y, 13, 1, 'l'); v.d(c - 7, y - 1, 'l'); v.d(c - 7, y - 2, 's'); v.d(c + 7, y - 1, 'l'); v.d(c + 7, y - 2, 's')      # the wire that pushes it out
    for x in (6, 30, 46): v.d(x, y + 1, 's')
v.b(4, 12, 1, 38, 's')
# the panel on the right: screen, keys, where the gems go in
v.b(50, 12, 8, 38, 'b'); v.b(51, 12, 6, 7, 'n'); v.b(51, 12, 6, 1, 'k'); v.b(51, 18, 6, 1, 'l'); v.b(52, 13, 4, 5, 'k')
v.b(51, 20, 7, 11, 's'); v.b(51, 20, 7, 1, 'l'); v.b(51, 20, 1, 11, 'l'); v.b(51, 30, 7, 1, 'n'); v.b(57, 21, 1, 10, 'n')
for j in range(3):
    for i in range(2): v.b(52 + i * 3, 21 + j * 3, 2, 2, 'w' if (i, j) != (1, 2) else 'e'); v.b(52 + i * 3, 22 + j * 3, 2, 1, 'l' if (i, j) != (1, 2) else 'c')
v.art(51, 32, '''
yyyyyyy
yhhhhya
yhkkkya
yhkkkya
yhkkkya
ybkkkya
yyyyyya
aaaaaaa''')
v.art(51, 41, '''
eddddb
dcccca
dckkca
dkkkka
dbbbba
baaaaa''')
v.d(54, 48, 'l'); v.d(55, 48, 's')
# below: the plate that drops, embossed, with the tray the goods fall in
v.b(2, 50, 48, 1, 'b'); v.b(0, 51, 13, 9, 'c'); v.b(13, 51, 37, 9, 'c'); v.b(13, 51, 37, 1, 'e'); v.b(13, 51, 1, 9, 'd'); v.b(13, 59, 37, 1, 'a'); v.b(49, 52, 1, 8, 'a')
v.b(19, 53, 25, 5, 'a'); v.b(20, 54, 23, 3, 'k'); v.b(20, 54, 23, 1, 'n'); v.b(19, 57, 25, 1, 'e'); v.b(43, 53, 1, 4, 'd'); v.b(22, 55, 19, 1, 's'); v.b(22, 56, 19, 1, 'n'); v.b(23, 55, 6, 1, 'l')
for x in (15, 46): v.d(x, 53, 'e'); v.d(x + 1, 54, 'a'); v.d(x, 57, 'e'); v.d(x + 1, 58, 'a')
v.b(50, 51, 8, 9, 'b'); v.b(51, 52, 6, 1, 'a'); v.b(51, 54, 6, 1, 'a'); v.b(51, 56, 6, 1, 'a'); v.b(51, 53, 6, 1, 'c'); v.b(51, 55, 6, 1, 'c'); v.b(51, 57, 6, 1, 'c')
v.b(50, 59, 9, 1, 'a'); v.b(0, 59, 1, 1, 'b')
# where he gets in: a frame round the flap (the flap itself is drawn by the game)
v.b(0, 51, 13, 1, 'l'); v.d(0, 51, 'w'); v.d(1, 51, 'w'); v.b(12, 51, 1, 9, 'n'); v.b(0, 52, 12, 8, 'k')
# years of use: chipped paint on the corners, scratches, rust that has run
for x, y, c in ((0, 14, 'l'), (0, 15, 's'), (0, 16, 's'), (1, 15, 'a'), (0, 33, 's'), (58, 5, 's'), (59, 5, 'l'), (59, 6, 's'), (58, 6, 'n'), (41, 0, 's'), (42, 0, 'l'), (43, 0, 's'), (42, 1, 'a'), (16, 0, 's'), (59, 44, 's'), (59, 45, 'l'), (58, 45, 'n'),
                (1, 44, 'b'), (1, 45, 'b'), (2, 46, 'b'), (2, 47, 'c'), (1, 27, 'e'), (2, 26, 'e'), (2, 40, 'c'), (1, 41, 'c'), (56, 44, 'b'), (57, 32, 'b'), (31, 52, 'd'), (32, 52, 'd'), (45, 51, 'c'), (26, 51, 's'), (27, 51, 'l'), (27, 52, 'a')): v.d(x, y, c)
# behind the plate: the bottom of the machine
v.b(2, 60, 47, 9, 'k'); v.b(2, 60, 47, 1, 'n'); v.b(2, 61, 47, 6, 'i')
for x in range(5, 48, 9): v.b(x, 61, 2, 7, 'n'); v.b(x, 61, 1, 7, 's'); v.d(x, 62, 'l')
v.b(2, 68, 47, 1, 's'); v.b(8, 63, 38, 1, 'a'); v.b(8, 62, 38, 1, 'c'); v.b(14, 66, 8, 1, 'j'); v.b(33, 65, 9, 1, 'j'); v.art(27, 64, '\n ys\nyys\nybs')
v.save('vend.png')

# ------------------------------------------------------------------ the machine with the lever
W = dict(k='0e0f1e', n='1c2238', o='2e3a5a', s='485c84', l='7890b8', w='bcd0ec', W='f4faff', a='3a1c22', b='743c28', c='b87038', d='f0b864', y='f4c438', r='c83c44', R='5c1a30', g='48e4b4', G='17665c')
Z = 'knoslwW'; C = 'abcd'
m = Pic(96, 162, W)
def rivet(p, x, y, hi='w', lo='n'): p.d(x, y, hi); p.d(x + 1, y + 1, lo); p.d(x + 1, y, 'l'); p.d(x, y + 1, 's')
def pipe(p, x, y, n, vert, ramp):      # five wide
    for i in range(n):
        for j, c in enumerate(ramp): p.d(*((x + j, y + i) if vert else (x + i, y + j)), c)
def joint(p, x, y, vert, ramp):
    for i in range(3):
        for j in range(-1, len(ramp) + 1): c = ramp[max(0, min(len(ramp) - 1, j))]; k = C if c in C else Z; q = k[max(0, min(len(k) - 1, k.index(c) + (1 if i == 0 else -1 if i == 2 else 0)))]; p.d(*((x + j, y + i) if vert else (x + i, y + j)), q)
COP, STL = 'bcdcba'[0:6], 'swlson'
# the housing
m.b(0, 0, 96, 84, 'o'); m.b(0, 0, 96, 1, 'w'); m.b(0, 1, 96, 1, 'l'); m.b(0, 0, 1, 72, 'l'); m.b(1, 2, 1, 70, 's'); m.b(94, 1, 1, 83, 'n'); m.b(95, 1, 1, 83, 'k'); m.d(0, 0, 'W'); m.d(1, 0, 'W')
m.b(2, 5, 92, 1, 'n'); m.b(2, 6, 92, 1, 's')
for x in range(5, 92, 10): rivet(m, x, 2)
for y in range(12, 62, 12): rivet(m, 4, y); rivet(m, 88, y)
m.b(8, 8, 1, 54, 'n'); m.b(9, 8, 1, 54, 's')
# inside: ribbed plates going back into the dark, pipes, a warm light by the lever
m.b(11, 11, 74, 73, 'k')
for y in range(12, 84):
    for x in range(12, 84):
        c = 'n' if (x - 12) % 18 not in (0, 17) else 'k'
        if (y - 12) % 24 == 0: c = 'k'
        if (y - 12) % 24 == 1 and (x - 12) % 18 not in (0, 17): c = 'o'
        if (x - 12) % 18 == 1 and (y - 12) % 24: c = 'o' if y < 50 else 'n'
        if y > 73: c = 'k' if c == 'n' else 'n' if c == 'o' else c
        m.d(x, y, c)
for y in range(12, 84, 24):
    for x in range(12, 84, 18): m.d(x + 3, y + 3, 's'); m.d(x + 14, y + 3, 's'); m.d(x + 3, y + 21 if y + 21 < 84 else 83, 'o')
pipe(m, 13, 12, 60, 1, 'abcba'[0:4]); joint(m, 13, 24, 1, 'abcb'); joint(m, 13, 50, 1, 'abcb')
for i in range(40): m.d(20 + i, 15 + (3 if 8 < i < 30 else 1 if i > 3 else 0), 'k'); m.d(20 + i, 14 + (3 if 8 < i < 30 else 1 if i > 3 else 0), 'R')
m.b(12, 11, 72, 1, 'k'); m.b(12, 82, 72, 2, 'o'); m.b(12, 82, 72, 1, 's')
for x in range(13, 84, 4): m.d(x, 83, 'k')
# the ledge with the lever on it, on two brackets
m.b(58, 24, 26, 1, 'W'); m.b(58, 25, 26, 1, 'l'); m.b(58, 26, 26, 2, 's'); m.b(58, 28, 26, 1, 'n')
for x in range(59, 84, 4): m.b(x, 26, 2, 1, 'n')
for i in range(6): m.d(82 - i, 34 - i, 'l'); m.d(83 - i, 34 - i, 's')
m.b(66, 13, 17, 7, 'n'); m.b(66, 13, 17, 1, 'o')
m.b(68, 14, 13, 1, 's')
m.b(66, 16, 17, 1, 'o')
# the way in, a duct with a green light round it
m.b(0, 64, 12, 7, 'o'); m.b(0, 63, 12, 1, 'n'); m.b(0, 71, 12, 13, 'k'); m.b(0, 71, 12, 1, 'g'); m.b(0, 70, 12, 1, 'l'); m.b(11, 71, 1, 13, 'G'); m.b(0, 72, 11, 1, 'G'); m.b(0, 73, 11, 1, 'n')
m.b(3, 64, 6, 5, 'n'); m.b(3, 68, 6, 1, 'l'); m.b(4, 65, 4, 3, 'k')
# its front, below
F = 84; f = lambda x, y: (x, F + y)
def fb(x, y, w, h, c): m.b(x, F + y, w, h, c)
def fd(x, y, c): m.d(x, F + y, c)
fb(0, 0, 78, 78, 's'); 
def plate(x, y, w, h):
    fb(x, y, w, h, 's'); fb(x, y, w, 1, 'w'); fb(x, y, 1, h, 'l'); fb(x + 1, y + 1, w - 2, 1, 'l'); fb(x, y + h - 1, w, 1, 'n'); fb(x + w - 1, y + 1, 1, h - 1, 'n'); fb(x + 1, y + h - 2, w - 2, 1, 'o'); fb(x + w - 2, y + 2, 1, h - 3, 'o')
    for a, b in ((x + 3, y + 3), (x + w - 5, y + 3), (x + 3, y + h - 5), (x + w - 5, y + h - 5)): rivet(m, a, F + b)
plate(0, 0, 33, 40); plate(33, 0, 45, 40); plate(0, 40, 31, 32); plate(31, 40, 47, 32)
for y in range(78):      # the light fails towards the floor and away from the lamp
    for x in range(78):
        if m.g(x, F + y) != 's': continue
        q = y % 40 / (40 if y < 40 else 32) * 1.1 + (x / 78) * .35
        if q > 1.3: fd(x, y, 'o')
# a round window, brass, with bolts: the wheel behind it is drawn by the game
cx, cy = 54, 20
for y in range(-17, 18):
    for x in range(-17, 18):
        q = (x * x + y * y) ** .5
        if q > 17.3: continue
        t = (x + y) / (q + .01)      # -1.4 lit .. 1.4 dark
        if q > 16.2: c = 'n' if t > -.4 else 'o'
        elif q > 14.6: c = 'd' if t < -.7 else 'c' if t < .5 else 'b'
        elif q > 12.4: c = 'c' if t < -.9 else 'b' if t < .6 else 'a'
        elif q > 11.4: c = 'a' if t < .3 else 'd' if t > 1 else 'c'
        else: c = 'k' if q > 9.8 and t < 0 else 'n'
        fd(cx + x, cy + y, c)
import math
for i in range(8):
    x, y = cx + round(14 * math.cos(i * math.pi / 4 + .39)), cy + round(14 * math.sin(i * math.pi / 4 + .39)); fd(x, y, 'W' if i in (3, 4, 5) else 'd'); fd(x + 1, y + 1, 'a')
# the gauge
gx, gy = 16, 18
for y in range(-10, 11):
    for x in range(-10, 11):
        q = (x * x + y * y) ** .5
        if q > 10.4: continue
        t = (x + y) / (q + .01)
        if q > 9.3: c = 'n' if t > 0 else 'o'
        elif q > 7.6: c = 'W' if t < -1 else 'w' if t < -.2 else 'l' if t < .8 else 'o'
        elif q > 6.6: c = 'n' if t < .4 else 's'
        else:
            c = 'W' if y < 4 else 'w'
            if q > 4.8 and x > 0 and y < 3: a = math.atan2(y, x); c = 'r' if a > -.8 else 'y'
        fd(gx + x, gy + y, c)
for x, y in ((-6, 0), (-5, 0), (-4, -4), (0, -6), (0, -5), (-5, 3)): fd(gx + x, gy + y, 'n')
fb(gx - 2, gy + 4, 5, 1, 'l')
# copper pipes over it all, that go in below the gauge
for x in (9, 20):
    pipe(m, x, F + 30, 16, 1, 'bdca'); joint(m, x, F + 30, 1, 'bdca'); joint(m, x, F + 41, 1, 'bdca')
fb(8, 46, 6, 1, 'n'); fb(19, 46, 6, 1, 'n')
# a handwheel valve
for x, y, c in [(p, q, 'r') for p, q in ((13, 35), (14, 35), (15, 35), (16, 35), (17, 35), (18, 35))]: fd(x, y, c)
fb(13, 34, 7, 1, 'd'); fb(13, 36, 7, 1, 'a'); fb(15, 32, 3, 7, 'r'); fb(15, 32, 1, 7, 'd'); fb(17, 33, 1, 6, 'R')
# the grille, with the fire of the machine behind it
fb(35, 46, 39, 21, 'n'); fb(35, 46, 39, 1, 'o'); fb(35, 67, 39, 1, 'l'); fb(73, 47, 1, 20, 'l')
for i in range(5):
    y = 47 + i * 4; fb(36, y, 37, 2, 'k'); fb(36, y + 2, 37, 1, 'l'); fb(36, y + 2, 12, 1, 'w'); fb(36, y + 3, 37, 1, 'o')
    for x in range(36, 73):
        d = abs(x - 54) + (4 - i) * 4
        if d < 12: fd(x, y + 1, 'c' if d < 6 else 'b')
        elif d < 18: fd(x, y + 1, 'a')
# three lamps and a plate with letters worn off
fb(4, 49, 22, 9, 'n'); fb(4, 57, 22, 1, 'l'); fb(5, 50, 20, 7, 'k')
fb(6, 61, 18, 6, 'c'); fb(6, 61, 18, 1, 'd'); fb(6, 66, 18, 1, 'a'); fb(23, 62, 1, 5, 'b')
for x, w in ((8, 4), (13, 2), (16, 5)): fb(x, 63, w, 1, 'a')
for x, w in ((8, 2), (11, 6), (19, 2)): fb(x, 64 + 0, w, 1, 'b')
# the foot, striped, knocked about
fb(0, 72, 78, 6, 'n'); fb(0, 72, 78, 1, 'l')
for y in range(73, 77):
    for x in range(78): fd(x, y, ('y' if y < 76 else 'c') if ((x + y) // 4) & 1 else 'k')
fb(0, 77, 78, 1, 'n')
for x, y, c in ((11, 74, 's'), (12, 74, 'l'), (12, 75, 's'), (40, 73, 's'), (41, 73, 's'), (41, 74, 'o'), (62, 75, 's'), (63, 75, 'o'), (63, 74, 'l'), (29, 73, 'o')): fd(x, y, c)
# rust that has run, and scratches
for x, y, n in ((4, 7, 5), (29, 7, 7), (36, 9, 4), (74, 8, 9), (4, 47, 0), (72, 41, 3), (27, 42, 6), (34, 42, 3)):
    for i in range(n): fd(x, y + i, 'b' if i < n // 2 else 'o')
for x, y in ((24, 6), (25, 7), (26, 8), (70, 33), (71, 34), (72, 35), (37, 34), (38, 33)): fd(x, y, 'w'); fd(x + 1, y, 'o')
for r in m.p:
    for x in range(96): r[x] = 'k' if r[x] == '.' else r[x]      # sixteen colours and no hole, or it takes twice the room
m.save('works.png')
