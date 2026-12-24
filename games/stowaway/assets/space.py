"""The worlds outside the window. Each is a real ball: its surface is worked out on the sphere, lit from one side, with weather, air round the edge, and rings that throw their shadow on it."""
import numpy as np
from scipy.ndimage import gaussian_filter as blur
C = lambda h: np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], float) / 255
K = 4; W, H = 192, 176
def nrm(v): v = np.array(v, float); return v / np.linalg.norm(v)
def ss(a, b, x): t = ((x - a) / (b - a)).clip(0, 1); return t * t * (3 - 2 * t)
def pal(t, *c): c = np.array([C(q) for q in c]); return np.stack([np.interp(t, np.linspace(0, 1, len(c)), c[:, k]) for k in range(3)], -1)
def n3(p, seed):                                                          # smooth noise in the round
    i = np.floor(p).astype(np.int64); f = p - i; f = f * f * (3 - 2 * f); o = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1):
                q = ((i[..., 0] + a) * 374761393 + (i[..., 1] + b) * 668265263 + (i[..., 2] + c) * 2147483647 + seed * 1274126177) & 0xffffffff; q = ((q ^ (q >> 13)) * 1274126177) & 0xffffffff; q = (q ^ (q >> 16)) / 4294967295.
                o = o + q * (f[..., 0] if a else 1 - f[..., 0]) * (f[..., 1] if b else 1 - f[..., 1]) * (f[..., 2] if c else 1 - f[..., 2])
    return o
def fbm(p, seed, o=5):
    r = t = 0; k = 1
    for i in range(o): r = r + k * n3(p * 2 ** i, seed + i); t += k; k *= .52
    return r / t
def ridge(p, seed, o=4):
    r = t = 0; k = 1
    for i in range(o): r = r + k * (1 - abs(2 * n3(p * 2 ** i, seed + i) - 1)); t += k; k *= .5
    return r / t
def plane(): y, x = (np.mgrid[0:H * K, 0:W * K] + .5) / K; return x, y
def sky(seed, base, clouds, at=(90, 55), thick=1.):
    """deep space: two sheets of gas with dark lanes through them, and three sizes of star"""
    x, y = plane(); p = np.stack([x / 46, y / 46, 0 * x + seed], -1); w = np.stack([fbm(p + 7, seed, 4), fbm(p + 19, seed, 4), 0 * x], -1); g = fbm(p + 2.2 * w, seed + 3, 6); g2 = fbm(p * 1.3 + 1.7 * w + 31, seed + 9, 6); lane = ridge(p * 1.2 + w * 1.5 + 50, seed + 5, 5)
    near = np.exp(-(((x - at[0]) / 95) ** 2 + ((y - at[1]) / 52) ** 2)); a = np.ones(x.shape + (3,)) * C(base); a += (ss(.46, .78, g) * (.35 + near) * thick)[..., None] * C(clouds[0]); a += (ss(.5, .8, g2) * near * thick)[..., None] * C(clouds[1]); a += (ss(.62, .84, g * .6 + g2 * .5) * near * thick)[..., None] * C(clouds[2]); a *= (1 - .6 * ss(.7, .92, lane) * near)[..., None]
    R = np.random.RandomState(seed)
    for n, r, k in ((330, .3, .5), (90, .42, .95), (13, .62, 1.5)):
        for _ in range(n):
            X, Y = R.uniform(4, 172), R.uniform(8, 114); tint = [C('ffffff'), C('b8d0ff'), C('ffe0b0'), C('ffc0a0')][R.randint(4)]; k2 = k * R.uniform(.4, 1); s = (slice(max(0, int((Y - 6) * K)), int((Y + 6) * K)), slice(max(0, int((X - 6) * K)), int((X + 6) * K))); dx, dy = x[s] - X, y[s] - Y; v = k2 * np.exp(-(dx * dx + dy * dy) / (2 * r * r))
            if r > .6: v = v + k2 * .22 * (np.exp(-abs(dy) * 4 - abs(dx) * .6) + np.exp(-abs(dx) * 4 - abs(dy) * .6)) + k2 * .12 * np.exp(-(dx * dx + dy * dy) / 7)
            a[s] += v[..., None] * tint
    return a
def bands(rho, seed): return (.35 + .65 * np.interp(rho, np.linspace(1.2, 2.5, 90), np.random.RandomState(seed).rand(90))) * ss(1.3, 1.38, rho) * (1 - ss(2.2, 2.3, rho)) * (1 - .92 * ss(1.83, 1.86, rho) * (1 - ss(1.92, 1.95, rho))) * (1 - .6 * (1 - ss(1.4, 1.5, rho)))
def ball(a, cx, cy, R, skin, sun=(-.62, -.42, .66), air='80c0ff', airk=.9, tilt=.4, ring=None, glowk=.35, night=.035):
    """skin(p, lat) gives colour, its light at night, and how much it shines"""
    x, y = plane(); u, v = (x - cx) / R, (y - cy) / R; r = np.hypot(u, v); L = nrm(sun); z = np.sqrt((1 - u * u - v * v).clip(0, 1)); m = r < 1.004; axis = nrm((np.sin(tilt), -np.cos(tilt) * .96, .28)); e1 = nrm(np.cross(axis, (0, 0, 1))); e2 = np.cross(axis, e1); air = C(air)
    side = ((u * L[0] + v * L[1]) / np.maximum(r, .01)); a += (np.exp(-(r - 1).clip(0) / .055) * ss(-.35, .9, side) * airk * .6 * (r >= 1))[..., None] * air + (np.exp(-(r - 1).clip(0) / .34) * ss(-.7, 1, side) * glowk * .5)[..., None] * air
    if ring:
        s, col = ring; det = axis[2]; zz = -(u * axis[0] + v * axis[1]) / det; rho = np.sqrt(u * u + v * v + zz * zz); d = bands(rho, s); q = np.stack([u, v, zz], -1); al = q @ L; off = np.sqrt((rho * rho - al * al).clip(0)); sh = 1 - .93 * (al < 0) * (1 - ss(.94, 1.03, off)); rc = pal(np.interp(rho, np.linspace(1.3, 2.3, 60), np.random.RandomState(s + 4).rand(60)), *col) * (sh * (.72 + .28 * ss(1, 2.2, rho)))[..., None]
        k = (d * (zz <= 0))[..., None] * .92; a[:] = a * (1 - k) + rc * k
    P = np.stack([u, v, z], -1)[m]; p = np.stack([P @ e1, P @ axis, P @ e2], -1); c, lit, shine = skin(p, p[:, 1]); nl = P @ L; day = ss(-.1, .75, nl) ** .85; q = P[:, 2]; c = c * (day * (.45 + .55 * q ** .45) + night)[:, None]
    if ring: t = -(P @ axis) / (L @ axis); h = P + t[:, None] * L; c *= (1 - .72 * (t > 0) * bands(np.linalg.norm(h, axis=1), ring[0]))[:, None]
    warm = np.exp(-(nl / .16) ** 2) * .16; c += warm[:, None] * np.array([1, .42, .25]) * c.mean(1, keepdims=True) * 3; hv = nrm(L + np.array([0, 0, 1])); c += (shine * (P @ hv).clip(0) ** 38 * .55)[:, None] * C('fff4e0'); c += ((1 - q) ** 2.6 * ss(-.2, .7, nl) * airk)[:, None] * air; c += lit * (1 - .85 * day)[:, None]; e = (1 - ss(1 - 1.2 / R / K, 1.004, r[m]))[:, None]; a[m] = a[m] * (1 - e) + c * e
    if ring: k = (d * (zz > 0))[..., None] * .92; a[:] = a * (1 - k) + rc * k
def rock(a, cx, cy, R, seed, c, sun=(-.62, -.42, .66)):                  # small moons and broken pieces, with craters or corners
    x, y = plane(); s = (slice(max(0, int((cy - R * 1.6) * K)), int((cy + R * 1.6) * K)), slice(max(0, int((cx - R * 1.6) * K)), int((cx + R * 1.6) * K))); u, v = (x[s] - cx) / R, (y[s] - cy) / R; n = np.stack([u * 1.6, v * 1.6, 0 * u + seed], -1); r = np.hypot(u, v) * (.62 + .85 * fbm(n, seed, 3)); z = np.sqrt((1 - r * r).clip(0, 1)); hgt = z + .34 * fbm(n * 2.4, seed + 2, 4); gy, gx = np.gradient(blur(hgt, 1.2)); N = np.stack([-gx * R * K, -gy * R * K, 0 * gx + 1.1], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True); l = (N @ nrm(sun)).clip(0, 1); k = (1 - ss(.93, 1.02, r))[..., None]; a[s] = a[s] * (1 - k) + pal(l ** .9, *c) * k
def moon(c, seed, cr=2.6):
    def f(p, lat):
        n = fbm(p * 2.3, seed, 5); q = n3(p * cr * 2, seed + 7); q2 = n3(p * cr * 4.4, seed + 8); pit = ss(.72, .8, q) - .8 * ss(.66, .73, q) * (1 - ss(.73, .79, q)) + .6 * ss(.74, .82, q2); return pal((n * 1.5 - .3 - .3 * pit).clip(0, 1), *c), np.zeros(3), 0
    return f
def giant(c, seed, spot=None, n=5.2, storm='fff0d8'):                    # bands dragged into curls by the wind
    def f(p, lat):
        w = np.stack([fbm(p * 2.6 + 5, seed, 5), fbm(p * 2.6 + 15, seed, 5), fbm(p * 2.6 + 25, seed, 5)], -1) - .5; q = p * np.array([1.4, 6.5, 1.4]); s = 0
        if spot: d = p - nrm(spot); e = np.sqrt((d[:, 0] * 2.7) ** 2 + (d[:, 1] * 5.2) ** 2 + (d[:, 2] * 2.7) ** 2); s = 1 - ss(.55, 1, e); lat = lat + .11 * np.sin(np.arctan2(d[:, 1] * 2, d[:, 0]) * 1.) * np.exp(-((e - 1.1) / .4) ** 2)
        g = lat * n + 1.15 * w[:, 0] + .8 * (fbm(q + w * 3.4, seed + 5, 6) - .5); t = .5 + .34 * np.sin(g * 2.1) + .2 * np.sin(g * 5.3 + 1) + .85 * (fbm(q * 1.7 + w * 5, seed + 11, 5) - .5); o = pal(t.clip(0, 1), *c)
        if spot is not None: swirl = .5 + .5 * np.sin(e * 15 + np.arctan2(d[:, 1] * 2, d[:, 0]) * 2 + 5 * w[:, 1]); o = o * (1 - s[:, None]) + (C(storm) * (.62 + .38 * swirl)[:, None]) * s[:, None]
        return o, np.zeros(3), 0
    return f
def living(seed, sea, land, cloud='f4faff', wet=.52, city=None):
    def f(p, lat):
        w = np.stack([fbm(p * 1.7 + k, seed, 4) for k in (3, 13, 23)], -1) - .5; g = fbm(p * 1.55 + w * 1.5, seed + 2, 6); sh = ss(wet - .012, wet + .008, g); o = pal(ss(wet - .2, wet, g), *sea) * (1 - sh[:, None]) + pal(((g - wet) * 4.6 + .5 * (fbm(p * 8, seed + 4, 4) - .4)).clip(0, 1), *land) * sh[:, None]; ice = ss(.8, .9, abs(lat) + .22 * (g - .5)); o = o * (1 - ice[:, None]) + C('eaf6ff') * ice[:, None]
        q = p * np.array([1.8, 3.4, 1.8]); v = np.stack([fbm(q * 1.2 + k, seed + 6, 4) for k in (2, 12, 22)], -1) - .5; cl = fbm(q + v * 3.6, seed + 8, 6); k = ss(.52, .68, cl)[:, None]; shd = ss(.52, .68, fbm(q + v * 3.6 + np.array([.10, .12, 0]), seed + 8, 6))[:, None]; o = o * (1 - .42 * shd * (1 - k)); o = o * (1 - k) + C(cloud) * (.72 + .5 * (cl[:, None] - .5)) * k; return o, np.zeros(3), (1 - sh) * (1 - k[:, 0])
    return f
def molten(seed):
    def f(p, lat):
        w = np.stack([fbm(p * 2 + k, seed, 4) for k in (3, 13, 23)], -1) - .5; r = ridge(p * 2.1 + w * 1.5, seed + 3, 4); g = fbm(p * 5 + w, seed + 5, 5); sea = ss(.6, .74, fbm(p * 1.5 + w * 2, seed + 9, 5)); crack = np.maximum(ss(.75, .93, r), sea * (.45 + .8 * g)); glow = ss(.55, .9, r) * .28; o = pal((g * 1.5 - .28).clip(0, 1), '1c1016', '44242a', '7c4238', 'b8765c'); f0 = pal(crack, '300404', 'c02408', 'ff7a18', 'ffe48a') * crack[:, None]; return o * (1 - crack[:, None]) + f0 * .55, f0 * 1.05 + glow[:, None] * C('a01c08'), 0
    return f
def wild():
    a = sky(3, '050a1c', ('123a5c', '1c5a60', '3c5c9c'), (60, 50)); ball(a, 114, 66, 36, living(21, ('041c4c', '0c4c8c', '2aa0b4'), ('2c7c44', '5c9c48', 'b0a068', 'e8dcc0')), air='6cc4ff', tilt=.35); ball(a, 44, 36, 7.5, moon(('3c3c4c', '7c7888', 'c8c0c4', 'f0e8e0'), 5), air='c0c8e0', airk=.05, glowk=.05); ball(a, 63, 88, 3.4, moon(('4c2c2c', '8c5c4c', 'd8a888'), 9), air='e0b090', airk=.05, glowk=.05); return a
def flooded():
    a = sky(14, '040c20', ('0c3c70', '206c94', '58b0c4'), (70, 60)); ball(a, 110, 60, 27, giant(('1c5c98', '3c90c0', '78c8dc', 'd4f4f4', '58acd0', '2870b0'), 31, (-.5, .28, .82), 4.6, 'f0ffff'), air='8ce8ff', tilt=.52, ring=(12, ('34647c', '78b0c4', 'd8f4f8', '9cc8d8'))); ball(a, 36, 80, 6, moon(('2c5068', '6ca0b0', 'c8ecf0', 'ffffff'), 6), air='a0e0f0', airk=.2, glowk=.1); return a
def furnace():
    a = sky(25, '10060c', ('581818', '8c3418', 'c87030'), (120, 60), .8); ball(a, 112, 64, 38, molten(41), air='ff6c30', airk=.7, tilt=.2, glowk=.5, night=.05); R = np.random.RandomState(8)
    for i in range(20): t = i / 19; rock(a, 20 + 62 * t + R.uniform(-5, 5), 32 + 58 * t ** 1.4 + R.uniform(-8, 8), R.uniform(.9, 3.6), i, ('14080c', '4c2828', '9c6048', 'f0b080'))
    return a
def cargo():
    a = sky(36, '080a1a', ('3c2c50', '6c4048', 'a87850'), (110, 50), .8); ball(a, 104, 62, 29, giant(('6c3424', 'b0683c', 'e8b070', 'fce8c0', 'cc8850', '8c4830', 'f0cc94'), 52, (.42, -.3, .86), 6.2, 'f08c58'), air='ffd8a0', airk=.55, tilt=-.44, ring=(33, ('6c5444', 'b89470', 'f4e0b8', 'd0b088'))); ball(a, 30, 34, 5.4, moon(('4c4854', '908894', 'e0d8d0'), 12), air='d0d0e0', airk=.05, glowk=.05); ball(a, 150, 95, 3, moon(('5c4030', 'a88464', 'f0d0a0'), 13), air='e0c0a0', airk=.05, glowk=.05); return a
def infested():
    a = sky(47, '0a0618', ('3c1c60', '702c78', '3c9c74'), (100, 60)); ball(a, 116, 62, 37, giant(('28184c', '583080', '8c4ca0', '54a07c', 'a8e898', '6c3c94', '341c5c'), 63, (-.35, .3, .88), 4.2, 'c8ffa0'), air='b47cff', airk=.8, tilt=.62); ball(a, 42, 44, 10, moon(('241c34', '544468', 'a088a8', 'd8c4d4'), 15), air='b8a0d0', airk=.1, glowk=.1); R = np.random.RandomState(4)
    for i in range(16): t = i / 15; rock(a, 52 + 26 * t + R.uniform(-3, 3), 50 + 34 * t + R.uniform(-5, 5), R.uniform(.7, 2.8) * (1.2 - .5 * t), i + 30, ('140c20', '443458', '907898', 'e0c8dc'))
    return a
WORLDS = [wild, flooded, furnace, cargo, infested]
def outside(i):                                                           # finished picture, 0..255
    a = WORLDS[i](); a = 1 - np.exp(-a * 1.35); a = a / (1 - np.exp(-1.35)); return a.clip(0, 1).reshape(H, K, W, K, 3).mean((1, 3)) * 255
if __name__ == '__main__':
    import sys; from PIL import Image; from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(5) as ex: P = list(ex.map(outside, range(5)))
    o = Image.new('RGB', (160 * 4 * 2 + 8, 96 * 4 * 3 + 16)); [o.paste(Image.fromarray(p.astype(np.uint8)[12:108, 8:168]).resize((640, 384), 0), (i % 2 * 648, i // 2 * 392)) for i, p in enumerate(P)]; o.save(sys.argv[1])
