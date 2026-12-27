"""Cut stones, lit as real ones are: every stone is a solid with flat facets, and each ray of light is followed as it bends in, bounces about inside
and comes out again, once for red, once for green, once for blue (they bend by different amounts: that is a diamond's fire). The stone rocks in a small circle as ph goes 0..1.
Polished stones (domes) are shaded from their own height, with the lamps mirrored in them. Both share the same lamps, so they belong together."""
import os
import math, numpy as np
from PIL import Image
TAU = 2 * math.pi; F32 = np.float32
nrm = lambda v: v / np.linalg.norm(v, axis=-1, keepdims=True)
# ---------- outlines: how far the edge lies in every direction (its support), so a facet can be laid against it
def outline(kind, m=720):
    t = np.linspace(0, TAU, m, endpoint=False); c, s = np.cos(t), np.sin(t)
    sq = lambda a, b, p: np.stack([a * np.sign(c) * np.abs(c) ** (2 / p), b * np.sign(s) * np.abs(s) ** (2 / p)], 1)
    if kind == 'round': return sq(1, 1, 2)
    if kind == 'oval': return sq(.80, 1.02, 2)
    if kind == 'cushion': return sq(.93, .93, 3.2)
    if kind == 'marq': return np.stack([.64 * s * np.abs(s) ** .3, -1.1 * c], 1)
    if kind == 'pear': y = -c; w = np.where(y < 0, np.sin(np.clip((y + 1), 0, 1) * math.pi / 2) ** 1.15, np.sqrt(np.clip(1 - y * y, 0, 1))); return np.stack([np.sign(s) * w * .84, np.where(y < 0, y * 1.12, y * .86) + .1], 1)
    if kind == 'tri':
        Q = [(-.96, -.72), (.96, -.72), (1.0, -.50), (.12, 1.0), (-.12, 1.0), (-1.0, -.50)]
        for _ in range(2): Q = [q for i in range(6 * 2 ** _) for A, B in ((Q[i], Q[(i + 1) % len(Q)]),) for q in ((.75 * A[0] + .25 * B[0], .75 * A[1] + .25 * B[1]), (.25 * A[0] + .75 * B[0], .25 * A[1] + .75 * B[1]))]
        return np.array(Q)
    if kind == 'hex': a = (np.arange(6)) * TAU / 6; return np.stack([1.0 * np.cos(a), 1.0 * np.sin(a)], 1)
    if kind == 'step': return np.array([(.50, 1), (.80, .70), (.80, -.70), (.50, -1), (-.50, -1), (-.80, -.70), (-.80, .70), (-.50, 1)], float)
    if kind == 'square': return np.array([(.60, .90), (.90, .60), (.90, -.60), (.60, -.90), (-.60, -.90), (-.90, -.60), (-.90, .60), (-.60, .90)], float)
def support(P, az): return max(P[:, 0] * math.cos(az) + P[:, 1] * math.sin(az))
def solid(kind, n=8, rich=1, table=.58, crown=34, pav=41, off=0.):
    """the facets, as planes: normal and distance. rich 2: a full brilliant; 1: big plain facets, for a small picture"""
    P = outline(kind); Q = []; g = .035
    def ring(k, ang, up, o=0., lift=0., pull=0.):
        for i in range(k):
            az = off + (i + o) * TAU / k; h = support(P, az) - pull; a = math.radians(ang); Q.append((math.sin(a) * math.cos(az), math.sin(a) * math.sin(az), up * math.cos(a), h * math.sin(a) + (g + lift) * math.cos(a)))
    if kind in ('step', 'square'):
        for ang, lift in (((46, 0), (36, .045), (25, .115)) if rich > 1 else ((42, 0), (27, .10))): ring(8, ang, 1, lift=lift)
        for ang, lift in (((58, 0), (47, .10), (36, .26)) if rich > 1 else ((54, 0), (40, .18))): ring(8, ang, -1, lift=lift)
        for i in range(len(P)): a, b = P[i], P[(i + 1) % len(P)]; e = np.array([b[1] - a[1], a[0] - b[0]]); e /= np.linalg.norm(e); e = e if e @ (a + b) > 0 else -e; Q.append((e[0], e[1], 0, float(e @ a)))
    else:
        ring(n, crown, 1); ring(n, pav, -1)
        if rich > 1: ring(n * 2, crown + 7.5, 1, .5); ring(n, crown - 12, 1, .5, lift=.09); ring(n * 2, pav + 2.6, -1, .5)
        for i in range(72): az = i * TAU / 72; Q.append((math.cos(az), math.sin(az), 0, support(P, az)))
    ht = g + (1 - table) * math.tan(math.radians(crown if kind not in ('step', 'square') else 33)) * (.9 if kind != 'marq' else .62); Q.append((0, 0, 1, ht)); return np.array(Q, F32)
# ---------- the lamps
LAMPS = [((-.50, -.62, .60), .34, 3.6), ((.70, -.42, .57), .20, 2.4), ((.30, .75, .58), .22, 1.5), ((-.80, .42, .42), .18, 1.8), ((.10, -.95, .25), .22, 1.6), ((.92, .30, .2), .20, 1.4)]
def sky(d, amb=.16):
    """how much light comes from direction d (up is towards the eye, y runs down the picture)"""
    x, y, z = d[..., 0], d[..., 1], d[..., 2]; e = amb + .30 * np.clip(.35 - y * .7 - x * .35, 0, 1)
    for v, w, k in LAMPS: q = d @ np.asarray(nrm(np.array(v)), F32); e = e + k * np.clip((q - math.cos(w * 1.3)) / (math.cos(w * .8) - math.cos(w * 1.3)), 0, 1)
    e = e + .9 * (np.sin(np.arctan2(y, x) * 7 + .6) > .25) * np.clip(1 - np.abs(z - .38) * 4, 0, 1); return e * np.where(z > .95, .35, 1)      # a broken ring of small lights for the glitter; the eye itself is dark
def fresnel(ci, n1, n2):
    s2 = (n1 / n2) ** 2 * (1 - ci * ci); ct = np.sqrt(np.clip(1 - s2, 0, 1)); a = (n1 * ci - n2 * ct) / (n1 * ci + n2 * ct + 1e-9); b = (n1 * ct - n2 * ci) / (n1 * ct + n2 * ci + 1e-9); return np.where(s2 >= 1, 1., (a * a + b * b) / 2)
def rot(tx, ty): ca, sa, cb, sb = math.cos(tx), math.sin(tx), math.cos(ty), math.sin(ty); return np.array([[cb, 0, sb], [0, 1, 0], [-sb, 0, cb]]) @ np.array([[1, 0, 0], [0, ca, -sa], [0, sa, ca]])
def cut(kind, colour, px, r, ph=0., n=8, rich=2, ior=1.72, disp=.02, ss=4, tilt=.13, depth=1., bounce=8, fill=.06, foil=.92, auto=.62, **k):
    """a picture px across of the stone, r its radius in pixels. colour: what is left of white light after crossing the stone (r, g, b, 0..1). Gives colour (linear light) and how much of each pixel is stone"""
    Q = solid(kind, n, rich, **k); R = rot(tilt * math.sin(TAU * ph) + .05, tilt * math.cos(TAU * ph)).astype(F32); N = Q[:, :3] @ R.T; N /= np.linalg.norm(Q[:, :3], axis=1, keepdims=True); D = Q[:, 3] / np.linalg.norm(Q[:, :3], axis=1)
    m = px * ss; y, x = np.mgrid[0:m, 0:m]; x = ((x + .5) / ss - px / 2) / r; y = ((y + .5) / ss - px / 2) / r; o = np.stack([x, y, np.full_like(x, 4)], -1).reshape(-1, 3).astype(F32); v = np.array([0, 0, -1], F32)
    dn = N @ v; w = D[None] - o @ N.T; flat = np.abs(dn) < 1e-5; t = w / np.where(flat, 1, dn); tin = np.where((dn < 0) & ~flat, t, np.where(flat & (w < 0), 1e9, -1e9)); tout = np.where((dn > 0) & ~flat, t, 1e9); i0 = tin.argmax(1); a = tin.max(1); hit = a < tout.min(1); I = np.where(hit)[0]; out = np.zeros((len(o), 3)); al = np.zeros(len(o)); al[I] = 1; nz = np.zeros(len(o)); face = np.full(len(o), -1)
    p0 = o[I] + v * a[I, None]; n0 = N[i0[I]]; face[I] = i0[I]; ci = -(n0 @ v); rf = v + 2 * ci[:, None] * n0; F = fresnel(ci, 1, ior); surf = F * np.clip(sky(rf) - .35, 0, None) * 1.9; q0z = Q[:, 2]; absb = -np.log(np.clip(np.asarray(colour, float), .002, 1)) * depth
    for c in range(3):
        nn = ior + (c - 1) * disp; e = 1 / nn; d = e * v + (e * ci - np.sqrt(1 - e * e * (1 - ci * ci)))[:, None] * n0; d = d.astype(F32); p = p0 + d * 1e-4; th = 1 - F; L = np.zeros(len(I)); acc = np.zeros(len(I))
        for b in range(bounce):
            dn = d @ N.T; w = D[None] - p @ N.T; t = np.where(dn > 1e-5, w / np.where(dn > 1e-5, dn, 1), 1e9); j = t.argmin(1); tt = np.clip(t[np.arange(len(j)), j], 0, 9); p = p + d * tt[:, None]; L = L + tt; q = N[j]; co = (d * q).sum(1); f = fresnel(co, nn, 1); f = np.where(q0z[j] < -.05, np.maximum(f, foil), f); s = nn; ct = np.sqrt(np.clip(1 - s * s * (1 - co * co), 0, 1)); ex = s * d + (ct - s * co)[:, None] * q
            acc += th * (1 - f) * np.exp(-absb[c] * L) * np.where(f < 1, sky(ex), 0); th = th * f; d = d - 2 * co[:, None] * q; d = nrm(d).astype(F32); p = p + d * 1e-4
        acc += th * np.exp(-absb[c] * np.minimum(L, 5)) * .30; out[I, c] = acc + surf + fill * np.asarray(colour)[c] ** .7
    lum = (out[I] @ np.array([.35, .45, .20])); out *= auto / (lum.mean() + 1e-6)      # every stone equally bright, whatever its colour lets through
    return out.reshape(m, m, 3), al.reshape(m, m), face.reshape(m, m)
def ramp(stops, t):
    x = np.linspace(0, 1, len(stops)); return np.stack([np.interp(t, x, [q[c] for q in stops]) for c in range(3)], -1) / 255
def melon(run, t, rho):
    """a slice of watermelon tourmaline: pink within, a pale line, green without"""
    c = ramp(run, t); g = ramp(((0, 44, 40), (0, 120, 66), (24, 196, 96), (130, 246, 150), (240, 255, 236)), t); k = np.clip((rho - .74) / .05, 0, 1)[..., None]; w = np.exp(-((rho - .73) / .05) ** 2)[..., None]; c = c * (1 - k) + g * k; return c + (1 - c) * w * .45
def film(L, al, stops, keep=.25, lo=4, hi=97.5, bend=1., more=None):
    """light to colour: how bright each spot is, against the rest of the stone, chooses a colour from the stone's run, deep shade to white; keep: how much of the traced colour itself stays (a diamond's fire)"""
    L = np.asarray(L); v = np.log(np.clip(L @ np.array([.4, .4, .2]), 1e-3, None)); q = v[al > 0]; a, b = np.percentile(q, lo), np.percentile(q, hi); t = np.clip((v - a) / (b - a + 1e-6), 0, 1) ** bend; t = t if more is None else more(t); c = melon(stops, t, RHO[0]) if RHO else ramp(stops, t)
    if keep: g = L.mean(-1, keepdims=True) + 1e-4; tint = np.clip(L / g, .2, 2.4); c = c * (1 - keep) + np.clip(c * tint, 0, 1.1) * keep
    return np.clip(c, 0, 1)
def small(a, ss): m = a.shape[0] // ss; return a.reshape(m, ss, m, ss, *a.shape[2:]).mean((1, 3))
def picture(c, al, ss, rim=(20, 8, 30), hr=1.0, rk=1.):
    """the finished picture from colours at full size, with a thin line of the stone's deepest shade about it; hr the line's width in pixels"""
    from PIL import ImageFilter; E_ = os.environ.get('EDGE', 'none')      # dark, soft or none: how the edge of a stone is drawn
    if E_ == 'none': rk = 0.
    if E_ == 'soft': rim = tuple(min(255, v * 2.4 + 26) for v in rim); hr *= .55
    A = small(al, ss); C = small(c * al[..., None], ss) / np.maximum(A, 1e-6)[..., None]; w = max(1, int(round(ss * hr))); g = np.asarray(Image.fromarray((al * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(2 * w + 1)), float) / 255; H = small(g, ss) * rk; o = C * A[..., None] + np.asarray(rim, float) / 255 * (1 - A[..., None]); return Image.fromarray(np.dstack([np.clip(o * 255, 0, 255), np.clip(np.maximum(H, A) * 255, 0, 255)]).astype(np.uint8), 'RGBA')
RUN = dict(Diamond=((30, 40, 104), (104, 138, 204), (206, 228, 250), (244, 250, 255), (255, 255, 255)), Ruby=((62, 0, 36), (152, 0, 42), (232, 12, 58), (255, 74, 98), (255, 236, 232)), Sapphire=((6, 4, 70), (16, 28, 150), (28, 80, 238), (92, 164, 255), (236, 246, 255)),
 Emerald=((0, 40, 44), (0, 98, 66), (8, 178, 94), (84, 238, 146), (236, 255, 232)), Amethyst=((36, 0, 84), (92, 16, 164), (162, 58, 240), (216, 146, 255), (254, 238, 255)), Topaz=((112, 22, 4), (204, 78, 4), (255, 154, 18), (255, 214, 92), (255, 252, 226)),
 Aquamarine=((8, 62, 112), (28, 132, 180), (84, 206, 234), (176, 246, 252), (255, 255, 255)), Peridot=((26, 62, 8), (84, 136, 4), (164, 220, 18), (222, 252, 96), (254, 255, 220)), Garnet=((42, 0, 20), (112, 4, 18), (190, 22, 26), (250, 84, 56), (255, 226, 204)), Tourmaline=((72, 0, 60), (170, 20, 96), (246, 70, 140), (255, 156, 190), (255, 240, 244)))
RHO = []
def edge(kind, px, r, ss):
    P = outline(kind); m = px * ss; y, x = np.mgrid[0:m, 0:m]; u = ((x + .5) / ss - px / 2) / r; v = ((y + .5) / ss - px / 2) / r; return np.max([(u * math.cos(a) + v * math.sin(a)) / support(P, a) for a in np.linspace(0, TAU, 64, endpoint=False)], 0)
def stone(name, px, r, ph=0., ss=4, more=None, **k):
    RHO[:] = [edge('step', px, r, ss)] if name == 'Tourmaline' else []; K = dict(CUTS[name]); K.update(k); bend = K.pop('bend', .74 if px > 24 else .56); hr = K.pop('hr', 1.0); rk = K.pop('rk', 1.); L, al, _ = cut(px=px, r=r, ph=ph, ss=ss, **K); s = RUN[name]; keep = .55 if name == 'Diamond' else .12; return picture(film(L, al, s, keep, bend=bend, more=more), al, ss, tuple(int(v * .45) for v in s[0]), hr, rk)
CUTS = dict(
 Diamond=dict(kind='round', colour=(.93, .96, .99), ior=2.2, disp=.05, n=8, fill=.10),
 Ruby=dict(kind='cushion', colour=(.97, .05, .16), ior=1.77, n=8),
 Sapphire=dict(kind='oval', colour=(.07, .22, .97), ior=1.77, n=8),
 Emerald=dict(kind='step', colour=(.04, .84, .36), ior=1.68),
 Amethyst=dict(kind='pear', colour=(.62, .17, .97), ior=1.68, n=8),
 Topaz=dict(kind='marq', colour=(1., .55, .07), ior=1.72, n=8),
 Aquamarine=dict(kind='square', colour=(.34, .88, .96), ior=1.68),
 Peridot=dict(kind='tri', colour=(.62, .92, .08), ior=1.72, n=6),
 Garnet=dict(kind='hex', colour=(.86, .07, .05), ior=1.78, n=6),
 Tourmaline=dict(kind='step', colour=(.95, .30, .62), ior=1.68))
if __name__ == '__main__':
    import sys, time; from multiprocessing import Pool
    def job(a): n, px, r, ph, ss, rich = a; return stone(n, px, r, ph, ss, rich=rich)
    J = [(n, 56, 25, 0, 3, 2) for n in CUTS] + [(n, 56, 25, .4, 3, 2) for n in CUTS] + [(n, 15, 6.7, 0, 8, 1) for n in CUTS] + [(n, 15, 6.7, 0, 8, 2) for n in CUTS]; t = time.time()
    import functools
    with Pool(10) as p: R = p.map(job, J, 1)
    print(time.time() - t); O = Image.new('RGB', (10 * 170, 700), (40, 26, 54))
    for i, im in enumerate(R): k = 3 if im.width > 20 else 11; z = im.resize((im.width * k, im.width * k), 0); O.paste(z, (i % 10 * 170, i // 10 * 175), z)
    O.save(sys.argv[1])
