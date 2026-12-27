"""Polished stones: a smooth dome with the lamps of trace.py mirrored in it, light soaking through to the far side, and each stone's inner life (textures from st.py) lying under the surface, so it shifts as the stone rocks."""
import numpy as np, math, st
from trace import *
from st import SHP, lerp, noise, cr
def t_opal(base, seed=5, n_=44):
    """opal: patches of pure colour, each lit from its own side, with soft edges and fine grain"""
    def f(u, v, p, n):
        r = np.random.default_rng(seed); P = r.uniform(-1.15, 1.15, (n_, 2)); C = np.array([(255, 36, 84), (255, 128, 20), (255, 226, 50), (30, 240, 120), (20, 226, 236), (40, 100, 255), (190, 60, 255)], float)[(np.arange(n_) * 3 + r.integers(0, 3, n_)) % 7]; A = r.uniform(0, math.pi, n_); w = noise(n, 4, 77) - .5; D = np.stack([((u + w * .3 - a) * np.cos(t) + (v - b) * np.sin(t)) ** 2 * 1. + .40 * ((v + w * .3 - b) * np.cos(t) - (u - a) * np.sin(t)) ** 2 for (a, b), t in zip(P, A)]); o = np.argsort(D, 0)[:2]; d0, d1 = (np.sqrt(np.take_along_axis(D, o[i:i + 1], 0)[0]) for i in (0, 1)); e = np.clip((d1 - d0) * 14 + .15, 0, 1); lit = .62 + .38 * np.sin(TAU * (np.arange(n_) * .381 + st.PH)); k = np.clip(lit[o[0]] * 1.15, 0, 1) * e; return np.asarray(base, float) * (1 - k[..., None]) + C[o[0]] * k[..., None]
    return f
def t_jade(u, v, p, n): q = noise(n, 2.4, 12); z = noise(n, 6, 13); c = lerp((14, 128, 78), (96, 222, 146), np.clip(q * 1.9 - .45, 0, 1)); return lerp(c, (216, 252, 214), np.clip((z - .58) * 3, 0, .65))
def t_mala(u, v, p, n): w = noise(n, 2.6, 31); d = np.minimum(np.hypot(u - .30, v + .22), np.hypot(u + .62, v - .62) + .1) + (w - .5) * .30; f = 21 if n > 200 else 13; b = .5 + .5 * np.sin(d * f); return cr([(0, (0, 62, 52)), (.35, (0, 128, 82)), (.7, (34, 200, 122)), (1, (156, 246, 178))], b * .82 + .18 * np.sin(d * f * 2.7) ** 2)
def t_tiger(u, v, p, n):
    w = noise(n, 2.4, 7, 2); f = 15 if n > 200 else 9; x = (u * .35 + v * .95) + (w - .5) * .42; b = .5 + .5 * np.sin(x * f + noise(n, 4, 8) * 3); g = noise(n, 9, 9, 2, (.25, 2.2)); c = cr([(0, (70, 22, 4)), (.35, (156, 74, 8)), (.65, (236, 150, 26)), (1, (255, 222, 104))], b * .66 + g * .38 - .04); y = u * .95 - v * .3 + (w - .5) * .3 - st.wob(.45); s = np.exp(-(y / .17) ** 2); return c * (.80 + .2 * np.clip(1 - np.abs(y), 0, 1))[..., None] + s[..., None] * np.array([190, 160, 90])
def t_lapis(u, v, p, n): q = noise(n, 3, 21); g = noise(n, 15, 22, 1); c = lerp((8, 18, 128), (36, 84, 236), np.clip(q * 1.8 - .4, 0, 1)); return lerp(c, (255, 222, 96), np.clip((g - .74) * 16, 0, 1))
def t_turq(u, v, p, n): q = noise(n, 2.6, 41); a = np.abs(noise(n, 2.8, 42, 2) - .5); c = lerp((14, 176, 196), (112, 244, 230), np.clip(q * 1.7 - .35, 0, 1)); return lerp(c, (92, 54, 30), np.clip(1 - a / (.02 if n > 200 else .03), 0, 1) * .85)
def t_moon(u, v, p, n): q = noise(n, 2.2, 3); c = lerp((156, 176, 220), (236, 242, 255), np.clip(q * 1.3 - .2, 0, 1)); v = v - st.wob(.36); y = v * .9 + u * .35 - .05; s = np.exp(-(y / .36) ** 2) * np.clip(1.15 - p, 0, 1); c = c + (np.array([40, 130, 255]) - c) * np.clip(s, 0, .92)[..., None]; return c + np.exp(-(y / .15) ** 2)[..., None] * np.clip(1.1 - p, 0, 1)[..., None] * np.array([150, 180, 160])
BUG = [1]      # an insect inside; on the board it would only be a smudge, so there it is a spark of gold leaf and a bubble
def t_amber(u, v, p, n):
    q = noise(n, 2.6, 61); c = cr([(0, (196, 70, 0)), (.5, (255, 150, 14)), (1, (255, 226, 90))], q * 1.4 - .25 + v * .28); b = noise(n, 11, 63, 1); c = lerp(c, (255, 246, 190), np.clip((b - .80) * 14, 0, .8)); x, y = u - .06, v - .10; bug = (np.hypot(x / .12, y / .19) < 1) | (np.hypot(x / .085, (y + .25) / .085) < 1)
    for s in (-1, 1):
        for k, w in ((-.10, -.7), (.02, .15), (.13, .8)): bug |= (np.abs((y - k) - (x * s) * w) < .024) & (np.abs(x) < .36) & (x * s > 0)
    if not BUG[0]: return lerp(lerp(c, (255, 240, 150), np.clip(1.3 - np.hypot((u + .10) / .30, (v - .34) / .20), 0, 1) * .8), (150, 48, 0), np.clip(1.2 - np.hypot((u - .30) / .2, (v - .16) / .3), 0, 1) * .5)
    wing = (np.hypot((np.abs(x) - .17) / .15, (y - .06) / .09) < 1); c = lerp(c, (255, 236, 170), wing * .45); return lerp(c, (70, 24, 6), bug * .9)
def t_pearl(u, v, p, n): h = np.clip(np.hypot(u - st.wob(.18), v), 0, 1); a = np.arctan2(v, u) + TAU * st.PH; c = lerp((255, 250, 244), (222, 196, 226), h ** 2); return c + np.exp(-((p - .74) / .16) ** 2)[..., None] * np.stack([44 * np.cos(a), 20 * np.cos(a + 2.1), 50 * np.cos(a + 4.)], -1)
def t_rose(u, v, p, n): q = noise(n, 2.4, 71); a = np.abs(noise(n, 2.6, 72, 2) - .5); c = lerp((250, 96, 152), (255, 190, 214), np.clip(q * 1.7 - .35, 0, 1)); return lerp(c, (255, 240, 248), np.clip(1 - a / .03, 0, 1) * .55)
def t_agate(u, v, p, n): w = noise(n, 2.6, 91); d = np.hypot(u * 1.05 - .1, v + .06) + (w - .5) * .30; h = np.clip(np.sin(d * 7 - st.PH * TAU) * .5 + .5, 0, 1); c = cr([(0, (150, 20, 16)), (.16, (226, 62, 20)), (.3, (255, 206, 120)), (.38, (255, 120, 40)), (.55, (190, 30, 26)), (.63, (255, 226, 150)), (.72, (240, 90, 30)), (.88, (150, 20, 30)), (1, (255, 180, 110))], d); return lerp(c, (120, 255, 140), h * np.clip((w - .55) * 5, 0, .55))
def t_lab(u, v, p, n): q = noise(n, 2.4, 51, 2, (.8, 1.8)); f = np.clip(q * 3 - .75, 0, 1); h = np.clip(u * .4 + v * .5 + .5 + (q - .5) * .6 + st.wob(.38), 0, 1); c = cr([(0, (30, 60, 255)), (.35, (10, 170, 255)), (.6, (40, 250, 180)), (.8, (255, 220, 60)), (1, (255, 110, 40))], h); return np.array([58, 70, 96.]) * (1 - f[..., None]) + c * f[..., None]
def t_star(c, l):
    def f(u, v, p, n):
        o = lerp(c, l, np.clip(.85 - p, 0, 1)); x, y = u + .03 - st.wob(.2), v + .04 - st.wob(.16, .25); s = 0; w = .034 if n > 200 else .06
        for k in range(3): a = k * math.pi / 3 + .26; s = s + np.exp(-((x * math.sin(a) - y * math.cos(a)) / w) ** 2) * np.clip(1.05 - np.hypot(x, y), 0, 1)
        return o + (255 - o) * np.clip(s * .95 + np.exp(-(x * x + y * y) / .012), 0, 1)[..., None]
    return f
#          outline   inner life              roundness, how much light soaks through, how sharp the lamps lie on it, deepest shade
DOME = {'Moonstone': ('round', t_moon, 2.2, .7, 1.0, (40, 52, 110)), "Tiger's eye": ('wide', t_tiger, 2.6, .25, 1., (48, 14, 6)), 'Jade': ('round', t_jade, 2., .6, .9, (0, 44, 44)), 'Black opal': ('oval', t_opal((16, 24, 96)), 2.8, .5, 1., (8, 8, 56)), 'Fire opal': ('free', t_opal((250, 104, 30), 9), 2.6, .7, 1., (110, 14, 10)), 'Star sapphire': ('round', t_star((26, 40, 150), (84, 124, 240)), 2.2, .35, .35, (8, 8, 70)), 'Lapis lazuli': ('cushion', t_lapis, 3.2, .15, .9, (4, 4, 64)), 'Malachite': ('oval', t_mala, 3., .2, .9, (0, 34, 40)), 'Turquoise': ('free', t_turq, 3., .2, .7, (4, 60, 90)), 'Labradorite': ('slab', t_lab, 3.6, .2, .9, (14, 14, 44)), 'Amber': ('pear', t_amber, 2.4, .9, 1., (110, 26, 0)), 'Pearl': ('round', t_pearl, 2., .4, .9, (98, 70, 120)), 'Rose quartz': ('heart', t_rose, 2.6, .8, 1., (130, 14, 74)), 'Fire agate': ('slab', t_agate, 3.2, .4, .9, (70, 0, 14))}
def dome(name, px, r, ph=0., ss=4, hr=1., rk=1.):
    kind, tex, pw, soak, gl, deep = DOME[name]; st.PH = ph; m = px * ss; y, x = np.mgrid[0:m, 0:m]; u = ((x + .5) / ss - px / 2) / r; v = ((y + .5) / ss - px / 2) / r; th = np.arctan2(v, u); T, Rr = SHP[kind]; E = np.interp(th, T, Rr); rr = np.hypot(u, v); rho = rr / E; hole = .34 if name == 'Jade' else 0
    q = rho if not hole else np.abs(rho - (1 + hole) / 2) / ((1 - hole) / 2); al = ((rho < 1) & (rho > hole)).astype(float); H = np.clip(1 - np.clip(q, 0, 1) ** pw, 0, 1) ** .5 * (.78 if not hole else .34); gy, gx = np.gradient(H, 1 / ss / r); N = np.stack([-gx, -gy, np.ones_like(H)], -1); N = nrm(N); N = N @ rot(.10 * math.sin(TAU * ph), .10 * math.cos(TAU * ph)).T; nz = np.clip(N[..., 2], 0, 1)
    lx, ly = N[..., 0], N[..., 1]; c = tex(u + lx * .10, v + ly * .10, np.clip(rho, 0, 1), m); d = np.clip(N @ np.asarray(nrm(np.array([-.45, -.62, .70]))), 0, 1); sh = .30 + .82 * d; deep = np.array(deep, float); c = deep * (1 - np.clip(sh, 0, 1))[..., None] * .9 + c * np.clip(sh, 0, 1.15)[..., None]
    far = np.clip(lx * .5 + ly * .85, 0, 1) * np.clip(1.25 - q, 0, 1); c = c + c * (far * soak * 1.7)[..., None]; R = 2 * nz[..., None] * N - np.array([0, 0, 1.]); F = .05 + .95 * (1 - nz) ** 4
    win = np.clip((R @ nrm(np.array([-.50, -.66, .56])) - .925) * 26, 0, 1); win2 = np.clip((R @ nrm(np.array([.55, .70, .46])) - .95) * 24, 0, 1) * .45; rim = np.clip(F - .10, 0, 1) * np.clip(-ly * .8 - lx * .5 + .1, 0, 1) * .9; g = np.clip(win * gl + win2 * (.4 + soak) + rim * .7, 0, 1); c = c + (255 - c) * g[..., None]; return picture(np.clip(c / 255, 0, 1), al, ss, tuple(int(k * .5) for k in deep), hr, rk)
def any_(name, px, r, ph=0., ss=4, **k):
    if name in CUTS: return stone(name, px, r, ph, ss, **k)
    k.pop('rich', 0); k.pop('bend', 0); return dome(name, px, r, ph, ss, k.get('hr', 1.), k.get('rk', 1.))
ALL = ['Amber', 'Garnet', 'Peridot', 'Turquoise', 'Lapis lazuli', 'Sapphire', 'Moonstone', 'Ruby', 'Jade', 'Pearl', 'Black opal', 'Rose quartz', 'Malachite', "Tiger's eye", 'Diamond', 'Aquamarine', 'Topaz', 'Amethyst', 'Emerald', 'Fire opal', 'Labradorite', 'Star sapphire', 'Fire agate', 'Tourmaline']
if __name__ == '__main__':
    import sys, functools; from multiprocessing import Pool
    J = [(n, 56, 25, .1, 3) for n in ALL] + [(n, 15, 6.7, .1, 8) for n in ALL]
    with Pool(10) as p: R = p.starmap(any_, J, 1)
    O = Image.new('RGB', (12 * 150, 2 * 260), (40, 26, 54))
    for i in range(24): x, y = i % 12 * 150, i // 12 * 260; a = R[i].resize((140, 140), 0) if 0 else R[i].resize((112, 112), 0); O.paste(a, (x + 10, y + 4), a); b = R[24 + i].resize((120, 120), 0); O.paste(b, (x + 10, y + 126), b)
    O.save(sys.argv[1])
