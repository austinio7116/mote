"""The brushes every picture in Hanabi is painted with: feathers, wings, hair, fur, flames, swirls of air, and a burning eye in its socket.
A picture that uses them has st (a stroke), po (a shape), bl (a ball), glow, raw (a stroke in its colours) and zoom (its scale)."""
import math
import numpy as np
from spirits import ramp, PI, feather
cos, sin = math.cos, math.sin
B = lambda *c: c
FIRE, BLUEFIRE = B('701028', 'e83820', 'ffa030', 'fff0a0'), B('102070', '2868e0', '70d0ff', 'f0ffff')
class Brush:
    def zoom(s): return 1, 1, 1
    def raw(s, P, w, col, edge=None, **k): s.I.stroke(P, w, col, edge, **k)
    def fe(s, x, y, a, l, w, col, bend=.12, edge=None): kx, ky, kw = s.zoom(); feather(s.I, x * kx, y * ky, a, l * kx, w * kw, ramp(*col), bend, edge and ramp(*edge))
    def wing(s, q, x, y, rows, edge=None, drop=.62):
        """rows of feathers from the shoulder, longest first: (n, first angle, last angle, length, width, colours, how far the arm carries them)"""
        for n, a0, a1, l, w, col, arm in rows:
            for i in range(n):
                k = i / max(1, n - 1); a = a0 + (a1 - a0) * k + (0 if s.u > 0 else drop * (1 - .3 * k)); r = arm * (1 - k * .85); b = a0 + (0 if s.u > 0 else drop); L = l * (.82 + .26 * sin(k * PI * .8 + .35)); s.fe(x + q * cos(b * .7) * r, y + sin(b * .7) * r, a if q > 0 else PI - a, L, w, col, .1 * q, edge)
    def slit(s, x, y, q, w, c='ffc040', k=.5, h=None, pupil='300818', socket='10061c', tilt=.34):
        """a narrow burning eye in a deep socket; q: which side of the face, so the outer corner lifts"""
        h = h or w * .42; X = lambda a: x + q * a; T = tilt * w; s.po([(X(-w * 1.25), y + h * .9 + T * .3), (X(-w * .1), y - h * 1.4), (X(w * 1.3), y - h * .9 - T), (X(w * .9), y + h * .7), (X(-w * .1), y + h * 1.6)], socket); s.glow(x, y, w * 1.25, c, k * .3)
        s.po([(X(-w * .85), y + h * .55 + T * .2), (X(0), y - h * .7), (X(w * .95), y - h * .55 - T * .7), (X(w * .5), y + h * .6), (X(-w * .1), y + h * .95)], ('ffffff', c, c), False, ((x, y - h), (x, y + h))); s.st([(X(.1), y - h * .7), (X(.1), y + h * .8)], .36, (pupil, pupil), round_=0)
    def hair(s, x, y, r, a0, a1, n, l, w, col, edge=None, sway=.2, sq=1., jit=.25):   # a mane standing out from a head
        for i in np.argsort([abs(math.sin(j * 2.7)) for j in range(n)]):
            a = a0 + (a1 - a0) * i / max(1, n - 1); L = l * (1 - jit + 2 * jit * abs(sin(i * 1.9))); X, Y = x + cos(a) * r, y + sin(a) * r * sq; s.st([(X, Y), (X + cos(a + sway) * L * .5, Y + sin(a + sway) * L * .5), (X + cos(a - sway * .5) * L, Y + sin(a - sway * .5) * L)], lambda t: w * (1 - t) ** .75 + .04, col, edge)
    def fur(s, x, y, rx, ry, n, a, l, w, col, fan=0., rot=0):                      # a coat: short hairs, lit from the upper left
        P = []
        while len(P) < n:
            u, v = s.R.uniform(-1, 1), s.R.uniform(-1, 1)
            if u * u + v * v < 1: P.append((u, v))
        P.sort(key=lambda p: -(p[0] * cos(a - rot) + p[1] * sin(a - rot))); f = ramp(*col); c, d = cos(rot), sin(rot)
        for u, v in P:
            k = min(1, max(0, .5 - .34 * u - .42 * v + s.R.uniform(-.2, .2))); m = f(np.array([max(0, k - .22), k, min(1, k + .3)])); X, Y = x + u * rx * c - v * ry * d, y + u * rx * d + v * ry * c; A = a + fan * (v if abs(cos(a - rot)) > .7 else -u) + s.R.uniform(-.2, .2)
            s.raw([(X, Y), (X + cos(A) * l, Y + sin(A) * l)], lambda t: w * (1 - t) ** .6 + .05, lambda t: np.stack([np.interp(t, [0, .5, 1], m[:, i]) for i in range(3)], -1), None, round_=.3)
    def flames(s, x, y, n, spread, h, w, col=FIRE, lean=0, up=-1, jit=.35):          # tongues of fire side by side
        for i in np.argsort([-abs(j - (n - 1) / 2) for j in range(n)]):
            k = (i - (n - 1) / 2) / max(1, (n - 1) / 2); H = h * (1 - .4 * abs(k)) * (1 - jit * abs(sin(i * 2.3 + s.u))); X = x + k * spread; b = (1 if i % 2 else -1) * w * .9; s.st([(X, y), (X + b + k * 1.2, y + up * H * .4), (X - b * .6 + lean * .6 + k * 2, y + up * H * .75), (X + lean + k * 3 + s.u * .5, y + up * H)], lambda t: w * (.75 + .5 * sin(t * PI)) * (1 - t) ** .7 + .04, col, round_=.12)
    def swirl(s, x, y, r, a0, turns, w, col, edge=None, q=1, sq=1.): s.st([(x + cos(a0 + q * t * turns * 2 * PI) * r * (1 - t * .82), y + sin(a0 + q * t * turns * 2 * PI) * r * (1 - t * .82) * sq) for t in np.linspace(0, 1, 12)], lambda t: w * (1 - t) ** .6 + .1, col, edge, round_=.3)
