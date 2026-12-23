# four candidates for the icon, 60x60: python3 design/icons.py <folder>
import os, sys, math, random; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, '..', 'assets'))
import numpy as np; from PIL import Image; import cards; from cards import ramp, C, trail; cos, sin, PI = math.cos, math.sin, math.pi
def pic(hz=44, seed=5, top=.84):
    cards.sp.W = 60; s = cards.Pic(60, 60, 'n', hz=25, seed=seed); s.q = s.k; s.hz = hz; s.Y = (np.mgrid[0:60, 0:60][0] + .5) / s.k; s.bg = ramp(*cards.SKY['n'])((s.Y / 27).clip(0, 1) ** 1.5 * top); return s
def town(s, y, R):
    for x in range(0, 60, 3): h = R.choice((2, 3, 4, 5)); s.bg[y - h:y, x:x + 3] = C('1c1030'); s.bg[y - h + 1, x + 1] = C(R.choice(('ffc860', 'ffa040', 'ffe8a0')))
def mum(s, x, y, r, cols, n=30, droop=1.8):      # rings that never overlap, so the middle stays clean
    s.glow(x, y, r, cols[0][0][1], .35); q = 1.
    for k, (c, f) in enumerate(cols):
        m = max(8, int(n * f)); lo = cols[k + 1][1] + .06 if k + 1 < len(cols) else .24
        for i in range(m): trail(s, x, y, (i + k * .5) * 2 * PI / m, r * f * (1 + .07 * (i % 2)), c, droop * f, .34, lo / f, 0, .46 if k == 0 else .3)
    s.dot(x, y, r * .1, 'ffffff')
GOLD = (('701008', 'e04820', 'ffa840', 'fff0b0'), 1), (('a03010', 'ff9030', 'ffe080'), .7), (('d06010', 'ffd060', 'ffffff'), .42)
def boat(s, x, y):
    s.st([(x - 5, y - 1.2), (x - 3, y + .6), (x + 3, y + .6), (x + 5, y - 1.2)], .9, ('200c18', '6c3020', 'c87040')); s.lamp(x + 3.4, y - 3.4, 1.3, 1.6); s.st([(x + 3.4, y - 6), (x + 3.4, y)], .2, ('501c18', 'a05030')); s.st([(x - 1.4, y), (x - 1.2, y - 2.6)], (1.5, .8), ('301848', '8050a0', 'e0a0c0')); s.st([(x - 3.2, y - 3), (x - 1.2, y - 4.4), (x + .8, y - 3)], .5, ('a06828', 'f0d080', 'fff0b0'))
def a():    # A: one great gold shell over the river, and the boat that lit it
    s = pic(43); town(s, 43, random.Random(2)); s.glow(18, 11.4, 15, 'c04020', .4); mum(s, 18, 11.8, 13.6, GOLD); o = s.done(); t = pic(60, top=0); t.bg[:] = o; t.hz = 0; boat(t, 11, 31.6); return t.done(0)
def b():    # B: a paper lantern with the show behind it
    s = pic(0, top=.35); [s.burst(x, y, r, 20, c, .6, u0=.3, w=.38, heads=.55, glow=.12) for x, y, r, c in ((7, 8, 8, cards.BLUE), (30, 10, 8.4, cards.RED), (29, 29, 6, cards.GOLD), (6, 28, 6, cards.RED))]; s.lamp(18, 18.4, 8.6, 10, g=.3); s.st([(18, 1), (18, 8)], .4, ('501c18', 'c07040')); [s.st([(18 + q, 28.6), (18 + q * 1.2, 34)], (.5, .2), ('a01828', 'ff6040', 'ffc080')) for q in (-1.4, 0, 1.4)]
    for i in range(8): u = i * PI / 4; s.li([(18 + cos(u) * 1.6, 18.4 + sin(u) * 1.6), (18 + cos(u) * 5.6, 18.4 + sin(u) * 5.6)], (.35, .95), ('c02020', 'e03020'))
    s.dot(18, 18.4, 1, 'd02820'); return s.done()
def c():    # C: one flower of light, filling the whole tile
    s = pic(0, top=.5); s.glow(18, 18, 20, 'ff3070', .55)
    for r, n, c_, w, ph in ((17.4, 14, ('701040', 'f03068', 'ffa0a8'), 1.35, 0), (13.4, 14, ('a03010', 'ff9030', 'ffe890'), 1.05, .5), (9, 10, ('1848a0', '40b8ff', 'e0ffff'), .95, 0)): cards.flower(s, 18, 18, r, n, c_, w, ph)
    [s.dot(18 + cos(i * PI / 7 + PI / 14) * 16.4, 18 + sin(i * PI / 7 + PI / 14) * 16.4, .7, 'ffe890') for i in range(14)]; s.dot(18, 18, 2.2, 'ffffff'); return s.done()
def d():    # D: three shells at once over the river
    s = pic(43); town(s, 43, random.Random(4)); s.glow(18, 10, 18, 'a050ff', .4)
    mum(s, 25.4, 8.6, 9.6, ((('700820', 'f02850', 'ff98a0', 'fff0e0'), 1), (('a04010', 'ffb040', 'fff0b0'), .55)), 24, 1.2); mum(s, 9, 11, 8.4, ((('0c2880', '3080ff', 'a0f0ff', 'ffffff'), 1), (('6030c0', 'd080ff', 'ffffff'), .55)), 22, 1); mum(s, 19.4, 19, 5.4, ((('804008', 'ffa830', 'ffe890', 'ffffff'), 1),), 16, 1); return s.done()
if __name__ == '__main__':
    d_ = sys.argv[1]
    for n, f in zip('abcd', (a, b, c, d)): Image.fromarray(f().clip(0, 255).astype(np.uint8)).save(os.path.join(d_, 'icon_%s.png' % n))
