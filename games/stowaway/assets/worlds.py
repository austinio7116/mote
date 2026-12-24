"""Three hidden places in space, as height maps that are lit: the Derelict, the Comet, the Black Hole."""
import sys, numpy as np
from scipy.ndimage import gaussian_filter as blur, zoom, map_coordinates
from space import C, ss, pal, fbm, ridge, n3, sky, plane, nrm, K, W, H, rock
def shade(h, scale=1., suns=(((-.5, -.7, .6), 'ffffff', 1.),), amb=.12):      # light a height map
    gy, gx = np.gradient(h); N = np.stack([-gx * scale, -gy * scale, np.ones_like(h)], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True); o = np.full(h.shape + (3,), amb)
    for d, c, k in suns: o += ((N @ nrm(d)).clip(0) * k)[..., None] * C(c)
    ao = 1 - .55 * ss(0, 2.4, blur(h, 5) - h); return o * ao[..., None], N
def seg(x, y, a, b): d = np.array(b, float) - a; t = (((x - a[0]) * d[0] + (y - a[1]) * d[1]) / (d @ d)).clip(0, 1); return np.hypot(x - a[0] - t * d[0], y - a[1] - t * d[1]), t
def smax(a, b, k=3.): return np.logaddexp(a * k, b * k) / k
def derelict():                                                           # a hall in a ship much older than ours, marched through in the round: ribs, and something at the far end that has not quite gone out
    k = 3; Y, X = (np.mgrid[0:H * k, 0:W * k] + .5) / k; u, v = (X - 96) / 96, (84 - Y) / 96; yaw, pit, roll = .16, .10, -.05; u, v = u * np.cos(roll) - v * np.sin(roll), u * np.sin(roll) + v * np.cos(roll)
    fw = nrm((np.sin(yaw), np.sin(pit), np.cos(yaw))); rt = nrm(np.cross((0, 1, 0), fw)); up = np.cross(fw, rt); d = fw + u[..., None] * rt * .92 + v[..., None] * up * .92; d = (d / np.linalg.norm(d, axis=-1, keepdims=True)).reshape(-1, 3); o = np.array([-1.0, -1.5, 1.1]); CORE = np.array([0, .9, 31.])
    def prof(p):
        ax = abs(p[:, 0]); y = p[:, 1]; R, c = 7.2, 3.4; hi = y > 0; w = np.where(hi, R - np.hypot(ax + c, y), R - c - ax); s = np.where(hi, np.arctan2(y, ax + c) * R, y); return w, s
    P = 4.6; zz = lambda z, per, o=0: (z + o) % per - per / 2
    def sdf(p):
        w, s = prof(p); z = p[:, 2]; a = zz(z, P); k = .5 + .5 * np.cos(s * 5.6); r1 = np.hypot(w - .62, a * .8) - (.50 + .11 * k); r1 = np.minimum(r1, np.hypot(w - 1.12, a) - (.17 + .05 * np.cos(s * 11))); b = zz(z, P / 4); r2 = np.hypot(w - .16, b) - .15; q = zz(s, 1.5); r3 = np.hypot(w - .16, q) - .13; wall = w - .05 * np.cos(z * 5.5) * np.cos(s * 4.2)
        fl = p[:, 1] + 3.3 + .10 * (abs(zz(z, 1.15)) < .5) + .16 * (abs(p[:, 0]) < .8) + 9 * (p[:, 2] > 25); cb = 9.
        for x0, y0, sag, r in ((-1.1, 3.0, .9, .07), (.9, 3.2, 1.3, .055), (1.9, 2.4, .7, .06)): yy = y0 - sag * (1 - (zz(z, 2 * P) / P) ** 2); cb = np.minimum(cb, np.hypot(p[:, 0] - x0 - .12 * np.sin(z), p[:, 1] - yy) - r)
        e = p - CORE; ball = np.linalg.norm(e, axis=1) - 1.9; ring = 9.
        for R, t1, t2 in ((2.9, .5, .3), (3.7, -.7, .5)): n = nrm((np.sin(t1), np.cos(t1) * np.sin(t2), np.cos(t2))); h = e @ n; ring = np.minimum(ring, np.hypot(np.sqrt((np.sum(e * e, 1) - h * h).clip(0)) - R, h) - .16)
        S = np.stack([r1, r2, r3, wall, fl, cb, ball, ring]); return S.min(0), S.argmin(0)
    t = np.full(len(d), .2)
    for _ in range(110): t = np.minimum(t + sdf(o + d * t[:, None])[0] * .75, 60)
    p = o + d * t[:, None]; g, m = sdf(p); e = .012; N = np.stack([sdf(p + e * np.eye(3)[i])[0] - sdf(p - e * np.eye(3)[i])[0] for i in range(3)], -1); N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9; ao = np.ones(len(p)); 
    for q in (.25, .7, 1.5): ao *= (.35 + .65 * (sdf(p + N * q)[0] / q).clip(0, 1))
    w, s = prof(p); n = fbm(p * 1.1, 6, 4); base = pal((n * 1.4 - .2).clip(0, 1), '305048', '64786c', 'b0ac88'); base[m == 4] *= .7; base[m == 5] *= .5
    def lamp(at, c, k, fall): L = at - p; D = np.linalg.norm(L, axis=1); l = (np.einsum('ij,ij->i', N, L) / D).clip(0); hv = L / D[:, None] - d; hv /= np.linalg.norm(hv, axis=1, keepdims=True); sp = np.einsum('ij,ij->i', N, hv).clip(0) ** 24; f = k / (1 + (D / fall) ** 2); return ((base * l[:, None] + .5 * sp[:, None]) * f[:, None]) * C(c)
    c = base * C('28443c') * .16; c = c + lamp(CORE - (0, 0, 2.4), 'ffc868', 2.6, 14) + lamp(np.array([-3., 1.5, 1.]), '50c0a8', 1.0, 5)
    for z0, x0 in ((10, 2.8), (19, -2.8), (28, 2.6)): c = c + lamp(np.array([x0, -1.2, z0]), 'ffb850', .75, 2.6)
    c *= ao[:, None]; sx = (p[:, 0] > 0) * 7; cell = np.floor(s / .42); a = zz(p[:, 2], P); hsh = (np.sin(cell * 91.7 + np.floor(p[:, 2] / P) * 47.3 + sx) * 43758.5) % 1; f = s / .42 - cell - .5; gl = (m == 0) & (w > .95) | ((m == 0) & (abs(a) < .62) & (abs(a) > .40)); mark = np.where(hsh < .3, abs(f) < .16, np.where(hsh < .55, abs(np.hypot(f, (abs(a) - .5) * 3) - .28) < .12, np.where(hsh < .75, (abs(f) < .4) & (abs(abs(a) - .5) < .03), False))); glyph = gl & mark & (s > -2.8) & (s < 5); c[glyph] = c[glyph] + (C('ffc860') * .95) * ss(3.5, 9, t[glyph])[:, None]; c[m == 6] = C('ffc868') * ((.55 + .9 * abs(np.einsum('ij,ij->i', N, d))) * (.6 + .8 * n))[m == 6][:, None]; c[m == 7] = c[m == 7] * .4 + C('3c5048') * .3
    fog = 1 - np.exp(-(t / 30) ** 1.5); haze = C('6c8864') * .58; c = c * (1 - fog[:, None]) + haze * fog[:, None]; c = c.reshape(H * k, W * k, 3); br = (c * (c.max(-1, keepdims=True) > .85)); c += blur(br, (7, 7, 0)) * .5 + blur(br, (26, 26, 0)) * .5
    q = np.array(CORE) - o; cx, cy = 96 + (q @ rt) / (q @ fw) / .92 * 96, 84 - (q @ up) / (q @ fw) / .92 * 96; r = np.hypot(X - cx, Y - cy); ang = np.arctan2(Y - cy, X - cx); ray = fbm(np.stack([np.cos(ang) * 3, np.sin(ang) * 3, 0 * r], -1), 8, 4); c += (np.exp(-r / 26) * (.25 + .8 * ss(.35, .7, ray)))[..., None] * C('ffcc70') * .42; return zoom(c, (K / k, K / k, 1), order=1)
def comet():                                                              # a cave of ice, open to the sky where the tail streams away
    x, y = plane(); s = sky(61, '040a20', ('14406c', '2c7ca8', '9cc8e0'), (120, 50), 1.1); sx, sy = 128, 44
    ax, ay = x - sx, y - sy; t = -(ax * .86 - ay * .5); v = ax * .5 + ay * .86                                        # the tail: away from the sun, in streamers
    st = fbm(np.stack([t / 60, v / (5 + t.clip(0) * .12), 0 * x], -1), 9, 5); s += (np.exp(-(v / (9 + t.clip(0) * .34)) ** 2) * ss(-6, 14, t) * np.exp(-t.clip(0) / 90) * (.25 + 1.2 * ss(.35, .75, st)))[..., None] * C('8cd8ff') * .75
    r = np.hypot(ax, ay); s += (np.exp(-(r / 5) ** 2) * 1.8 + np.exp(-r / 16) * .7)[..., None] * C('fff4d8')
    for d in (0, 90): k = np.deg2rad(d + 20); s += (np.exp(-abs(ax * np.sin(k) - ay * np.cos(k)) * 1.5) * np.exp(-abs(ax * np.cos(k) + ay * np.sin(k)) / 14))[..., None] * C('ffffff') * .6
    for i in range(16): q = np.random.RandomState(i); rock(s, q.uniform(50, 178), q.uniform(24, 100), q.uniform(.6, 2.6), i + 60, ('0c1830', '3c6488', 'a0d0e8', 'ffffff'))
    # facets
    R = np.random.RandomState(12); P = np.stack([R.uniform(-20, W + 20, 150), R.uniform(-20, H + 20, 150)], 1); w1 = 5 * (fbm(np.stack([x / 18, y / 18, 0 * x], -1), 5, 3) - .5); D = np.stack([np.hypot(x + w1 - a, (y + w1 - b) * .72) for a, b in P]); o = np.argsort(D, 0)[:2]; near = o[0]; e = np.take_along_axis(D, o[1:2], 0)[0] - np.take_along_axis(D, o[:1], 0)[0]; del D
    T = R.uniform(-1, 1, (150, 2)); px, py = P[near, 0], P[near, 1]; tilt = T[near, 0] * (x - px) + T[near, 1] * (y - py); n = fbm(np.stack([x / 9, y / 26, near * .7], -1), 21, 4)
    ex, ey = (x - 106) / 62, (y - 58) / 41; rad = np.hypot(ex, ey) + .26 * (fbm(np.stack([x / 24, y / 24, 0 * x + 2], -1), 31, 4) - .5) + .1 * T[near, 0]; wall = ss(.985, 1.0, rad); thick = ss(1, 1.9, rad)
    lum = .42 + .3 * T[near, 1] + .016 * tilt + .5 * (n - .5); glow = np.exp(-(rad - 1).clip(0) * 2.4); ice = pal((lum * .5 + .5 * glow - .05).clip(0, 1), '0a1838', '14386c', '2a6ca0', '62b4d4', 'c4f0fc'); ice *= (.42 + .8 * glow)[..., None]; ice += ((1 - ss(.0, .8, e)) * (.05 + .7 * glow) * ss(.3, .6, fbm(np.stack([x / 11, y / 11, 0 * x + 8], -1), 41, 3)))[..., None] * C('b0ecff') * .55; ice += (np.exp(-((rad - 1.02) / .022) ** 2) * .55)[..., None] * C('e8fcff')
    # something caught in it, long ago: a long body, seen dimly through the ice
    par = np.linspace(0, 1, 70); bx, by = 20 + 150 * par, 141 + 13 * np.sin(par * 7.4 + .4) - 10 * par; bw = .8 + 8.5 * par ** .7 * (1 - .32 * np.exp(-((par - .86) / .05) ** 2)) * (1 - ss(.95, 1.04, par) * .5); dist = np.min(np.stack([np.hypot(x - X, y - Y) - w for X, Y, w in zip(bx, by, bw)]), 0)
    for q in range(10, 58, 7):
        for sd in (-1, 1): X, Y, w = bx[q], by[q], bw[q]; f, tt = seg(x, y, (X, Y + sd * w * .7), (X - 7, Y + sd * (w + 9 + 3 * np.sin(q)))); dist = np.minimum(dist, f - 1.9 * (1 - tt * .85))
    m = (1 - ss(-1.6, 2.4, dist)) * (.62 + .3 * n); rib = .5 + .5 * np.cos((x - .4 * y) * .8); ice = ice * (1 - m[..., None]) + (C('0a1a38') + C('1c4470') * ((.25 + .35 * rib) * ss(0, 6, -dist))[..., None]) * m[..., None]
    for X, Y, r in ((165, 134, 1.4), (160, 131.5, .8)): ice += (np.exp(-(((x - X) ** 2 + (y - Y) ** 2) / r ** 2)) * .9)[..., None] * C('ffb070') + (np.exp(-np.hypot(x - X, y - Y) / 5) * .22)[..., None] * C('ff8040')
    a = s * (1 - wall[..., None]) + ice * wall[..., None]
    for i in range(20):                                                   # icicles round the mouth
        q = np.random.RandomState(i + 90); X = 52 + i * 5.6 + q.uniform(-2, 2); top = 58 - 41 * np.sqrt(max(0, 1 - ((X - 106) / 62) ** 2)) - 5; L = q.uniform(5, 13) + 17 * q.rand() ** 3; t = ((y - top) / L); w = (1.1 + L * .085) * (1 - t).clip(0) ** 1.1; m = (abs(x - X) < w) & (t > 0) & (t < 1); z = (x - X) / np.maximum(w, .01); a[m] = (pal(((1 - abs(z + .35)) * .9).clip(0, 1), '1c5088', '58acd0', 'e8fcff')[m]) * .9
    return a
def hole():                                                               # light bent round it, step by step: the disc is seen over the top and under the bottom at once
    k = 3; y, x = (np.mgrid[0:H * k, 0:W * k] + .5) / k; u, v = (x - 104) / 60, (y - 62) / 60; ro = .30; u, v = u * np.cos(ro) + v * np.sin(ro), -u * np.sin(ro) + v * np.cos(ro)
    inc = .13; cam = np.array([0, 16 * np.sin(inc), -16 * np.cos(inc)]); fw = -cam / 16; rt = np.array([1., 0, 0]); up = np.cross(fw, rt); d = fw + (u[..., None] * rt - v[..., None] * up * 1.) * .56; d /= np.linalg.norm(d, axis=-1, keepdims=True); p = np.broadcast_to(cam, d.shape).copy(); h2 = (np.cross(p, d) ** 2).sum(-1); col = np.zeros(d.shape); tr = np.ones(d.shape[:2]); live = np.ones(d.shape[:2], bool)
    for i in range(420):
        r = np.linalg.norm(p, axis=-1); live &= (r > 1.02) & (r < 30); st = (.045 * r).clip(.03, .35) * live; acc = -1.5 * h2[..., None] * p / r[..., None] ** 5; d = d + acc * st[..., None]; q = p + d * st[..., None]; cr = live & (p[..., 1] * q[..., 1] <= 0)
        if cr.any():
            f = p[cr][:, 1] / (p[cr][:, 1] - q[cr][:, 1] + 1e-9); hit = p[cr] + (q[cr] - p[cr]) * f[:, None]; R = np.hypot(hit[:, 0], hit[:, 2]); A = np.arctan2(hit[:, 2], hit[:, 0]); sw = A + 5.2 / np.sqrt(R); tx = fbm(np.stack([R * 1.9, np.cos(sw) * 1.6 * R ** .3, np.sin(sw) * 1.6 * R ** .3], -1), 5, 5); m = ss(2.5, 3.1, R) * (1 - ss(6.6, 9.4, R)); dop = 1 + .62 * np.cos(A) / np.sqrt(R / 3); em = m * (.25 + 1.5 * ss(.3, .72, tx)) * dop.clip(.2) ** 2.4 * (3.1 / R) ** 1.3; c = pal((em * .75).clip(0, 1), '4c1030', 'c03c28', 'ff9838', 'ffe4a8', 'ffffff')
            col[cr] += (em * tr[cr])[:, None] * c * 1.15; tr[cr] *= 1 - .85 * m
        p = q
    esc = np.linalg.norm(p, axis=-1) > 20; dn = d / np.linalg.norm(d, axis=-1, keepdims=True); S = sky(73, '060818', ('24184c', '5c2c5c', '2c4c80'), (70, 80), 1.2); sx = (104 + (dn @ rt) * 118) * K; sy = (62 - (dn @ up) * -118) * K; bg = np.stack([map_coordinates(S[..., c], [sy, sx], order=1, mode='mirror') for c in range(3)], -1); a = col + bg * (esc * tr)[..., None]
    a += blur(col, (9, 9, 0)) * .30 + blur(col, (34, 34, 0)) * .34; a = zoom(a, (K / k, K / k, 1), order=1); x, y = plane()
    # what is left of the ship, falling in: plates and ribs, lit only on the side of the ring
    R = np.random.RandomState(16)
    for X, Y, S_, rot, n in ((28, 34, 15, .5, 1), (166, 122, 21, -.35, 2), (40, 132, 25, .2, 3), (172, 24, 9, 1.1, 4), (100, 140, 10, .8, 5), (58, 92, 6, 1.9, 6), (150, 88, 4.5, .3, 7), (12, 82, 7, 2.4, 8), (76, 18, 4, .9, 9), (132, 158, 13, -.2, 10)):
        U, V = ((x - X) * np.cos(rot) + (y - Y) * np.sin(rot)) / S_, (-(x - X) * np.sin(rot) + (y - Y) * np.cos(rot)) / S_; j = .34 * (n3(np.stack([U * 3.1, V * 3.1, 0 * U + n], -1), n) - .5) + .14 * (n3(np.stack([U * 9, V * 9, 0 * U + n], -1), n + 5) - .5); b = np.maximum(abs(U) - .95, abs(V) - .4) + j; m = 1 - ss(-.02, .02, b)
        gr = np.minimum(abs((U * 3) % 1 - .5), abs((V * 4) % 1 - .5) * .8); hh = (gr > .06) * .5 + .8 * (-b).clip(0, .12) / .12; win = ((U * 9 % 1 > .4) & (abs(V) < .06) & (n3(np.stack([np.floor(U * 9), 0 * U, 0 * U + n], -1), n) > .5)); dx, dy = 104 - X, 62 - Y; dl = np.hypot(dx, dy); l, N = shade(blur(hh, 1.) * 3, 1.6, (((dx / dl, dy / dl, .22), 'ffa860', 1.1), ((-dx / dl, -.6, .5), '5068b0', .3)), .05); rim = np.exp(-(b / .05) ** 2) * ((((x - X) * dx + (y - Y) * dy) / dl / S_).clip(-.1, 1) + .1); c = l * C('5c6488') * .62 + rim[..., None] * C('ffc080') * .7 + win[..., None] * C('ffe0a0') * .35; a = a * (1 - m[..., None]) + c * m[..., None]
        for _ in range(5): q = R.uniform(-1, 1, 2) * S_ * 1.7; rock(a, np.clip(X + q[0], 6, 186), np.clip(Y + q[1] * .7, 6, 170), R.uniform(.5, 1.5), n + 90, ('0c0c1c', '343858', '9c7868', 'ffd0a0'))
    return a
def finish(a, k=1.35, dim=.7):
    a = 1 - np.exp(-a.clip(0) * k); a = a / (1 - np.exp(-k)); a = a.clip(0, 1).reshape(H, K, W, K, 3).mean((1, 3)); y, x = np.mgrid[0:H, 0:W]; return a * 255 * dim
WHAT = dict(back0=(comet, .66), back1=(derelict, .70), back2=(hole, .72))
def make(n): f, d = WHAT[n]; return n, finish(f(), dim=d)
if __name__ == '__main__':
    from concurrent.futures import ProcessPoolExecutor; from PIL import Image; import os
    np.random.seed(1); T = sys.argv[1:] or list(WHAT)
    with ProcessPoolExecutor(3) as ex:
        from back import keep250
        for n, a in ex.map(make, T): keep250(a, int(n[4:]))
