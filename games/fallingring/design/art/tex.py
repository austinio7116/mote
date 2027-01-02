"""The surfaces of the ring, two metres square, the same at opposite edges: modelled as heights, then lit, worn and rusted.  tex.py : tex.png to look at; tex(section) -> names, pictures (float, linear), glow masks"""
import numpy as np
S = 256; ax = np.arange(S) / S * 2.; U, W = np.meshgrid(ax, ax)          # metres; W down
rng = np.random.default_rng(4)
def noise(n, seed, ny=None):
    r = np.random.default_rng(seed); ny = ny or n; g = r.random((ny, n)); x = np.arange(S) * n / S; y = np.arange(S) * ny / S; i, j = x.astype(int), y.astype(int); u, v = x - i, (y - j)[:, None]; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v)
    return (g[j % ny][:, i % n] * (1 - u) + g[j % ny][:, (i + 1) % n] * u) * (1 - v) + (g[(j + 1) % ny][:, i % n] * (1 - u) + g[(j + 1) % ny][:, (i + 1) % n] * u) * v
def fbm(n, seed, ny=None): ny = ny or n; return noise(n, seed, ny) * .5 + noise(n * 2, seed + 1, ny * 2) * .28 + noise(n * 4, seed + 2, ny * 4) * .15 + noise(n * 8, seed + 3, ny * 8) * .07
def blur(a, r):
    k = np.exp(-np.arange(-3 * r, 3 * r + 1) ** 2 / (2. * r * r)); k /= k.sum(); f = np.fft.rfft(a, axis=1); z = np.zeros(S); z[:len(k)] = k; z = np.roll(z, -3 * r); a = np.fft.irfft(f * np.fft.rfft(z), S, axis=1); return np.fft.irfft(np.fft.rfft(a, axis=0) * np.fft.rfft(z)[:, None], S, axis=0)
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def wrap(d, p=2.): return d - p * np.round(d / p)
def rect(cx, cy, hx, hy, cut=0., px=2., py=2.):      # distance to the edge, inside is positive; cut: corners cut off
    x, y = np.abs(wrap(U - cx, px)), np.abs(wrap(W - cy, py)); d = np.minimum(hx - x, hy - y); return np.minimum(d, (hx + hy - cut - x - y) * .7071) if cut else d
def disc(cx, cy, r, px=2., py=2.): return r - np.hypot(wrap(U - cx, px), wrap(W - cy, py))
class T:
    def __init__(s, col): s.h = np.zeros((S, S)); s.a = np.ones((S, S, 3)) * np.array(col); s.sp = np.full((S, S), .25); s.e = np.zeros((S, S, 3)); s.r = np.ones((S, S))
    def on(s, d, up, bevel=.015, col=None, sp=None):      # a piece laid on (up > 0) or cut in (up < 0)
        k = np.clip(d / bevel, 0, 1); s.h = s.h + up * k; m = (d > 0)[..., None]
        if col is not None: s.a = np.where(m, np.array(col), s.a)
        if sp is not None: s.sp = np.where(d > 0, sp, s.sp)
    def tint(s, d, k): s.a = np.where((d > 0)[..., None], s.a * np.array(k), s.a)
    def bolts(s, pts, r=.032, col=None, up=.02, px=2., py=2.):
        for x, y in pts: d = disc(x, y, r, px, py); q = np.clip(d / r, 0, 1); s.h += up * np.sqrt(q); s.r = np.where((d < 0) & (d > -.014), .5, s.r); s.sp = np.where(d > 0, .9, s.sp); s.a = np.where((d > 0)[..., None], s.a * 1.25 if col is None else np.array(col), s.a)
    def pipe(s, c, r, up, vert=False, col=None, every=0):
        d = wrap((U if vert else W) - c); q = 1 - (d / r) ** 2; m = q > 0; s.h = np.where(m, np.maximum(s.h, up + r * np.sqrt(np.maximum(q, 0))), s.h); s.r *= 1 - .6 * np.exp(-np.maximum(np.abs(d) - r, 0) / .05) * ~m
        if col is not None: s.a = np.where(m[..., None], np.array(col), s.a); s.sp = np.where(m, .7, s.sp)
        if every: t = np.abs(wrap((W if vert else U) - .3, every)) < .05; s.h += m * t * .02; s.a = np.where((m & t)[..., None], s.a * 1.5, s.a)
    def glow(s, d, col): m = np.clip(d / .012, 0, 1)[..., None]; s.e = s.e * (1 - m) + np.array(col) * m; s.halo(d, col)
    def halo(s, d, col, k=.22, r=.10): s.e += np.array(col) * (k * np.exp(-np.maximum(-d, 0) / r) * (d <= 0))[..., None]
    def done(s, sec, rust=.6, seed=1, drip=True, wear=.8):
        h = s.h + .004 * fbm(24, seed + 50); dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * S / 4; dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * S / 4; n = np.dstack([-dx, -dy, np.ones((S, S))]); n /= np.linalg.norm(n, axis=-1, keepdims=True)
        conv = (h - blur(h, 5)) / .02; cav = np.clip(-conv, 0, 1.5); edge = np.clip(conv, 0, 1); ao = np.clip(1 - np.clip(blur(h, 9) - h, 0, 1) * 9, .28, 1)
        a = s.a * s.r[..., None]; a = a * (.72 + .56 * fbm(6, seed))[..., None]; a = a * (1 + wear * (edge * ss(.35, .6, fbm(18, seed + 9)))[..., None] * 1.2)
        rc = np.array(RUST[sec]); m = fbm(3, seed + 20) * .55 + fbm(10, seed + 30, 2) * .45 if drip else fbm(4, seed + 20); m = ss(.50, .68, m + .10 * cav + .05 * edge) * rust; g = rc * (.45 + 1.1 * noise(64, seed + 40))[..., None]; a = a * (1 - m[..., None]) + g * m[..., None]; a = a * (1 - .5 * np.clip(cav, 0, 1))[..., None]
        L = np.array([-.42, -.62, .66]); L /= np.linalg.norm(L); d = np.clip((n * L).sum(-1), 0, 1); H = L + np.array([0, 0, 1]); H /= np.linalg.norm(H); sp = np.clip((n * H).sum(-1), 0, 1) ** 24 * s.sp * (1 - .8 * m)
        scr = (noise(128, seed + 60, 8) > .93) & (noise(8, seed + 61) > .5); a = np.where(scr[..., None], a * 1.35, a)
        return a * ((.34 + .92 * d) * ao)[..., None] + (sp * .32)[..., None], s.e
RUST = [(.34, .135, .05), (.27, .15, .10), (.30, .19, .075)]
def blocks(t, su, sw, off, seed, gap=.020, k=(.78, .44), cut=0., bolt=True, lift=.02):      # plates in rows, every second row moved by half a plate
    n, m = int(round(2 / su)), int(round(2 / sw)); r = np.random.default_rng(seed)
    for j in range(m):
        for i in range(n):
            cx, cy = (i + .5 + (off if j & 1 else 0)) * su, (j + .5) * sw; d = rect(cx, cy, su / 2 - gap, sw / 2 - gap, cut); t.on(d, lift, .018); t.tint(d, k[0] + k[1] * r.random()); t.sp = np.where(d > 0, .15 + .25 * r.random(), t.sp)
            if bolt: t.bolts([(cx + a * (su / 2 - .11), cy + b * (sw / 2 - .11)) for a in (-1, 1) for b in (-1, 1)], .026)
    return t
def slots(t, cx, cy, hx, hy, n, up=-.05, vert=False):
    d = rect(cx, cy, hx, hy); t.on(d, up, .012); t.tint(d, .35)
    for i in range(n): p = (i + .5) / n * 2 - 1; b = rect(cx + (p * hx if vert else 0), cy + (0 if vert else p * hy), (hx / n * .55) if vert else hx, hy if vert else hy / n * .55); t.on(b, .045, .02); t.tint(b, 2.3)
def grille(t, cx, cy, hx, hy, step): d = rect(cx, cy, hx, hy); g = np.minimum(np.abs(wrap(U, step)), np.abs(wrap(W, step))) - .011; t.on(np.minimum(d, g), -.06, .010); t.tint(np.minimum(d, g), .16)
def stripes(t, d, c, p=.5): m = (wrap(U + W, p) > 0); t.a = np.where((d > 0)[..., None], np.where(m[..., None], np.array(c), np.array((.045, .042, .04))), t.a)
def flesh(t, sec, seed, lo, hi, glow=None):      # what grows over the hull
    f = fbm(3, seed); v = np.abs(fbm(5, seed + 7) - .5); m = ss(lo, hi, f); t.h = t.h * (1 - m) + m * (.07 + .05 * np.sqrt(np.clip(v * 6, 0, 1)) + .03 * noise(18, seed + 3)); c = np.array((.20, .082, .078)) * (.6 + .8 * noise(20, seed + 5))[..., None]; c = np.where((v < .022)[..., None], c * .4, c); t.a = t.a * (1 - m[..., None]) + c * m[..., None]; t.sp = t.sp * (1 - m) + 1.1 * m; t.r = t.r * (1 - m) + m
    if glow:
        for x, y, r in glow: d = disc(x, y, r); t.h += .06 * np.sqrt(np.clip(d / r, 0, 1)); k = np.clip(d / r, 0, 1); t.e = np.where((d > 0)[..., None], np.array((.42, 1.5, .08)) * (.35 + 1.1 * k ** .7)[..., None], t.e); t.halo(d, (.3, 1.2, .06), .16, .07)
def section(s):
    wall, deck, trim, haz, pipe = [((.235, .185, .155), (.175, .155, .145), (.30, .215, .165), (.74, .42, .05), (.33, .17, .09)), ((.46, .50, .50), (.30, .33, .34), (.20, .235, .26), (.58, .09, .06), (.40, .09, .07)), ((.235, .265, .20), (.215, .215, .195), (.30, .28, .20), (.66, .48, .07), (.26, .20, .13))][s]; lamp = [(3.2, 1.9, .75), (3.0, .42, .25), (2.7, 2.3, 1.0)][s]; o = {}; dark = (.05, .05, .055)
    t = T(wall)                                                                                       # low: the heavy foot of a wall
    if s == 1: blocks(t, 2, 1, 0, 11, cut=.16, bolt=False); t.on(rect(.5, .5, .30, .30, .1), -.03, .02); t.tint(rect(.5, .5, .30, .30, .1), .55); t.on(rect(.5, .5, .2, .2, .06), .04, .02); slots(t, 1.5, .5, .32, .26, 5); t.pipe(1.0, .05, .01, False, pipe, 1.); t.bolts([(.14, .14), (1.86, .14), (.14, .86), (1.86, .86), (.14, 1.14), (1.86, 1.14), (.14, 1.86), (1.86, 1.86)], .03); t.on(rect(1, 1.5, .72, .30, .12), .018, .02); t.tint(rect(1, 1.5, .72, .30, .12), 1.15)
    else: blocks(t, 1, 2 / 3, .5, 11 + s); d = rect(1, 1.78, 2, .2); t.on(d, .05, .03, trim); t.bolts([(x, 1.78) for x in (.25, .75, 1.25, 1.75)], .035)
    if s == 2: flesh(t, s, 31, .56, .64, [(1.38, .9, .085), (1.55, 1.05, .05), (.3, 1.5, .06)])
    o['low'] = t.done(s, [.75, .3, .55][s], 100 + s)
    t = T(wall)                                                                                       # high
    if s == 1: blocks(t, 1, 2, 0, 12, cut=.2, bolt=False); [(t.on(rect(x, .55, .22, .30, .08), -.035, .02), t.tint(rect(x, .55, .22, .30, .08), .5)) for x in (.5, 1.5)]; [t.on(rect(x + q, .55 + r, .07, .11, .03), .035, .015) for x in (.5, 1.5) for q in (-.1, .1) for r in (-.14, .14)]; t.on(rect(1, 1.35, 2, .035), -.04, .01); t.bolts([(x, y) for x in (.14, .86, 1.14, 1.86) for y in (.14, 1.86)], .028)
    else: blocks(t, 2 / 3, 1, .5, 14 + s, k=(.62, .6)); slots(t, 1.0, 1.5, .24, .34, 7) if s == 0 else grille(t, 1.0, 1.5, .24, .34, .1)
    if s == 2: flesh(t, s, 47, .60, .68, [(.45, .55, .07)])
    o['high'] = t.done(s, [.8, .25, .6][s], 110 + s)
    t = T(np.array(wall) * .8)                                                                       # alt: pipes and cables over a dark recess
    blocks(t, 2, 2, 0, 15, bolt=False); d = rect(1, 1, .84, .84, .2); t.on(d, -.07, .03); t.tint(d, .45); [t.pipe(x, r, .0, True, c, e) for x, r, c, e in ((.42, .12, pipe, .9), (.74, .055, dark, 0), (.92, .055, haz, .7), (1.22, .16, np.array(trim) * .9, 1.2), (1.56, .07, pipe, .6))]; [t.on(rect(1, y, .9, .07, .03), .05, .02, trim) for y in (.45, 1.5)]; t.bolts([(x, y) for x in (.16, .58, 1.06, 1.42, 1.84) for y in (.45, 1.5)], .03)
    if s == 2: flesh(t, s, 61, .50, .60, [(1.0, 1.0, .10), (1.22, .85, .06), (.8, .82, .045)])
    o['alt'] = t.done(s, [.6, .35, .5][s], 120 + s)
    t = T(deck); blocks(t, 1, 1, 0 if s == 1 else .5, 16 + s, k=(.75, .5)); d = rect(1.5 if s else .5, .5, .34, .34); t.on(d, -.02, .01); g = np.minimum(d, .024 - np.abs(np.abs(wrap(U - W, .2)) - .05)); t.on(g, .03, .01); t.tint(g, 1.5)
    o['deck'] = t.done(s, [.7, .35, .55][s], 130 + s, False)
    t = T(np.array(deck) * 1.15); blocks(t, 2, 1, 0, 17, bolt=False); grille(t, 1, .5, .86, .36, .125); grille(t, 1, 1.5, .86, .36, .125); t.bolts([(x, y) for x in (.06, 1.94) for y in (.2, .8, 1.2, 1.8)], .03)
    o['grate'] = t.done(s, [.6, .3, .5][s], 140 + s, False)
    t = T(np.array(wall) * .62); blocks(t, 2, 1, .5, 18 + s, k=(.7, .5)); t.on(rect(1, 1, .16, 2), .07, .04, trim); t.bolts([(1 + a * .09, y) for a in (-1, 1) for y in (.25, .75, 1.25, 1.75)], .028)
    if s == 2: flesh(t, s, 75, .58, .66)
    o['ceil'] = t.done(s, [.6, .3, .5][s], 150 + s, False)
    t = T(trim)                                                                                       # trim: beams, the faces of steps, frames; every half metre a lip
    for i in range(4): y = i * .5; d = rect(1, y + .25, 2, .235, 0, 2, 2); t.on(d, .03, .02); e = rect(1, y + .045, 2, .035); t.on(e, .03, .012); t.tint(e, 1.9 if s != 1 else 2.6); b = rect(1, y + .30, .80, .10, .05); t.on(b, -.03, .012); t.tint(b, .5)
    t.bolts([(x, y * .5 + .30) for x in (.09, 1.0, 1.91) for y in range(4)], .026); o['trim'] = t.done(s, [.7, .3, .5][s], 160 + s)
    t = T(deck); d = rect(1, 1, 2, .99); stripes(t, d, haz); t.on(rect(1, 1, 2, .94), .01, .02); t.a = np.where((fbm(14, 5 + s) > .66)[..., None], np.array(deck) * .9, t.a); o['haz'] = t.done(s, .45, 170 + s, False, 1.2)
    t = T(trim); blocks(t, 2, 2, 0, 20, bolt=False)                                                    # a lamp in the wall
    if s == 1: [(t.on(rect(x, 1, .13, .80, .05), -.05, .02, dark), t.glow(rect(x, 1, .075, .74, .04), lamp)) for x in (.5, 1.5)]
    else: [(t.on(rect(1, y, .74, .17, .06), .05, .03, dark), t.glow(rect(1, y, .66, .095, .05), lamp), [t.on(rect(1 + q * .33, y, .016, .17), .05, .01, trim) for q in (-1, 0, 1)]) for y in (.5, 1.5)]
    if s == 2: pass
    o['lamp'] = t.done(s, .4, 180 + s); 
    t = T(np.array(trim) * 1.1); d = rect(1, 1, .985, .985); t.on(d, .03, .03); [(t.on(rect(x, 1, .44, .90, .18), .05, .035, wall if s else (.42, .24, .05)), t.on(rect(x, .62, .28, .2, .07), -.04, .02), t.on(rect(x, 1.42, .28, .26, .07), -.04, .02)) for x in (.5, 1.5)]; t.on(rect(1, 1, .014, .96), -.09, .01); stripes(t, rect(1, 1.0, .9, .085), haz, .3); t.bolts([(x, y) for x in (.08, 1.92) for y in (.15, .55, 1.0, 1.45, 1.85)], .035); t.glow(rect(1, .22, .16, .03), lamp); o['door'] = t.done(s, .5, 190 + s)
    t = T(np.array(pipe) * .9 if s != 1 else (.55, .57, .56)); d = rect(1, 1, .96, .96, .1); t.on(d, .05, .05); [t.on(rect(1, y, .96, .05), .035, .02, trim) for y in (.55, 1.45)]; [t.on(rect(x, 1, .05, .96), .035, .02, trim) for x in (.45, 1.55)]; c = rect(1, 1, .36, .30, .08); t.on(c, -.03, .02); stripes(t, rect(1, 1.18, .34, .06), haz, .2); t.bolts([(x, y) for x in (.45, 1.55) for y in (.12, .55, 1.0, 1.45, 1.88)], .03); [t.on(rect(1, .86 + i * .07, .22, .018), .012, .01, (.7, .65, .55)) for i in range(2)]; o['box'] = t.done(s, [.6, .25, .6][s], 200 + s)
    t = T(dark if s < 2 else (.30, .1, .13))                                                           # a screen, a reactor core, a wall of flesh
    if s < 2: blocks(t, 2, 2, 0, 21, bolt=False); d = rect(1, 1, .86, .80, .2); t.on(d, -.06, .03); [t.glow(rect(1, 1 + y, .70, .035, .03), np.array(lamp) * (.35 + .65 * np.exp(-y * y * 5)) if s == 0 else np.array((.35, 1.6, 1.9)) * (.35 + .65 * np.exp(-y * y * 5))) for y in np.arange(-.6, .61, .15)]; [t.on(rect(x, 1, .05, .82), .11, .02, trim) for x in (.5, 1, 1.5)]
    else: flesh(t, s, 91, .1, .2, [(.5, .6, .14), (.72, .85, .08), (.35, .9, .06), (1.5, 1.45, .16), (1.3, 1.2, .07), (1.72, 1.2, .08), (1.45, .35, .09)])
    o['core'] = t.done(s, 0, 210 + s); return o
NAMES = ['low', 'high', 'alt', 'deck', 'grate', 'ceil', 'trim', 'haz', 'lamp', 'door', 'box', 'core']
EXP = .78
def tone(c): l = c.mean(-1, keepdims=True); c = np.maximum(l + (c - l) * 1.05, 0) * EXP; return np.clip((c * (2.51 * c + .03)) / (c * (2.43 * c + .59) + .14), 0, 1) ** (1 / 2.05)
def down(a, n=4): h, w = a.shape[:2]; return a.reshape(h // n, n, w // n, n, -1).mean((1, 3))
def crisp(c, k=.5): m = sum(np.roll(c, d, x) for d, x in ((1, 0), (-1, 0), (1, 1), (-1, 1))) / 4; return np.clip(c + k * (c - m), 0, 1)
if __name__ == '__main__':
    import sys; from PIL import Image; rows = []
    for s in range(3): o = section(s); rows.append(np.hstack([np.tile(crisp(tone(down(o[n][0] * 1.5 + o[n][1]))), (2, 2, 1))[:64 if 0 else 128, :128] for n in NAMES]))
    im = Image.fromarray((np.vstack(rows) * 255).astype(np.uint8)); im.save('/tmp/claude-1000/s/831594049805/scratchpad/tex.png'); im.resize((im.width * 5 // 4 * 1, im.height * 5 // 4), 0)
