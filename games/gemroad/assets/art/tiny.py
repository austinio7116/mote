"""The stones as they are on the board, 15 pixels across: the same cuts as the great ones but only a few bold facets, each in one clear shade of the stone's own run of colour, so every kind is told apart at a glance."""
from domes import *
KIND = {n: CUTS[n]['kind'] for n in CUTS}
def facets(name, px, r, ph=0., ss=12, hr=1.0, rk=1., only=0):
    kind = KIND[name]; P = outline(kind); m = px * ss; y, x = np.mgrid[0:m, 0:m]; u = ((x + .5) / ss - px / 2) / r; v = ((y + .5) / ss - px / 2) / r; a = np.arctan2(v, u); run = RUN[name]
    n = {'step': 8, 'square': 8, 'hex': 6, 'tri': 6, 'marq': 6, 'pear': 6, 'cushion': 8, 'oval': 8, 'round': 8}[kind]; off = {'hex': 0., 'step': 0, 'square': 0, 'round': 0, 'oval': 0, 'cushion': 0, 'tri': math.pi / 6, 'pear': math.pi / 6, 'marq': 0.}[kind]
    if kind == 'step': N = [(1, 0), (0, 1), (-1, 0), (0, -1)] + [nrm(np.array([p, q])) for p in (1, -1) for q in (1, -1)]; N = np.array(N, float); h = np.array([support(P, math.atan2(b, a_)) for a_, b in N])
    elif kind == 'square': N = np.array([(math.cos(i * TAU / 8), math.sin(i * TAU / 8)) for i in range(8)]); h = np.array([support(P, i * TAU / 8) for i in range(8)])
    elif kind == 'hex': N = np.array([(math.cos((i + .5) * TAU / 6), math.sin((i + .5) * TAU / 6)) for i in range(6)]); h = np.array([support(P, (i + .5) * TAU / 6) for i in range(6)])
    else: M = np.array([(math.cos(i * TAU / 96), math.sin(i * TAU / 96)) for i in range(96)]); H = np.array([support(P, i * TAU / 96) for i in range(96)]); N = np.array([(math.cos(off + i * TAU / n), math.sin(off + i * TAU / n)) for i in range(n)]); h = np.array([support(P, off + i * TAU / n) for i in range(n)])
    D = h[None, None] - (u[..., None] * N[:, 0] + v[..., None] * N[:, 1]); inside = (D.min(-1) > 0) if kind in ('step', 'square', 'hex') else ((np.stack([H[i] - (u * M[i, 0] + v * M[i, 1]) for i in range(96)], -1)).min(-1) > 0); al = inside.astype(float)
    k = (D / h[None, None]).argmin(-1); dep = (D / h[None, None]).min(-1); L = (math.cos(-2.2), math.sin(-2.2)); lit = N[k, 0] * L[0] + N[k, 1] * L[1]; tw = math.sin(TAU * ph)
    t = .44 + .30 * lit + .06 * np.where(k % 2 == 0, 1, -1); t = np.where(lit < -.75, t + .16, t)                    # the crown, facet by facet; light comes through on the far side
    tb = {'step': .40, 'square': .40, 'marq': .46}.get(kind, .40); tab = dep > tb; g = (u * .5 + v * .8); T = .50 + .36 * g + .10 * np.where(k % 2 == 0, 1, -1); T = np.where(dep > .74, .60 + .1 * tw, T); t = np.where(tab, T, t)
    if kind in ('step', 'square'): t = np.where((dep > tb) & (dep < tb + .22), .30 - .20 * lit, t)
    ln = (np.abs(dep - tb) < .045); t = np.where(ln, t + .16, t); sw = np.clip(1 - np.abs((u + v) * .7 - (ph * 4.4 - 2.2)) / .20, 0, 1) * (ph > 0); t = t + sw * .5; t = np.clip(t, .06, .86); t = np.round(t * 9) / 9
    if only: return t
    hl = np.clip(1.2 - ((u + .36) ** 2 + (v + .44) ** 2) / .032, 0, 1); hl2 = np.clip(1.1 - ((u - .34) ** 2 + (v - .46) ** 2) / .016, 0, 1) * .55; c = ramp(run, t); c = c + (1 - c) * np.maximum(hl, hl2)[..., None]
    if name == 'Diamond':      # white table, and round it eight facets by turns white, ice and deep blue, with a flash of fire that wanders
        W = np.array([[255, 255, 255], [96, 132, 206], [226, 240, 255], [150, 184, 236], [186, 212, 250], [58, 84, 164], [120, 156, 222], [206, 226, 252]]) / 255.; c = W[k % 8]; b = np.clip((lit + 1) / 2, 0, 1)[..., None]; c = c * (.74 + .34 * b); T_ = np.where((g > .06)[..., None], np.array([176, 206, 246]) / 255., np.array([244, 250, 255]) / 255.); tb2 = dep > .56; k2 = np.floor((a / TAU + 1) * 8).astype(int) % 8; I = np.array([[250, 253, 255], [120, 160, 228], [255, 255, 255], [92, 128, 206], [214, 232, 255], [112, 146, 216], [170, 204, 250], [226, 240, 255]]) / 255.; c = np.where((dep > .30)[..., None], I[k2], c); c = np.where(tb2[..., None], T_, c); tab = dep > .30; f = np.zeros_like(c); q = int(ph * 8) % 8; f[(k == q) & ~tab] = np.array([.30, .05, -.22]); f[(k == (q + 3) % 8) & ~tab] = np.array([-.10, .16, .12]); c = np.clip(c + f + sw[..., None] * .4, 0, 1); c = c + (1 - c) * hl[..., None]
    return picture(c, al, ss, tuple(int(q * .55) for q in run[0]), hr, rk)
def both(name, px, r, ph=0., k=.5, **q):
    """the bold facets, with the traced light playing in them"""
    f = facets(name, px, r, ph, 8, only=1); im = stone(name, px, r, ph, 8, rich=2, more=lambda t: np.clip(f * k + t * (1 - k), 0, 1), bend=.62, **q); return im
def crisp(im, k=.7):
    from PIL import ImageFilter
    a = np.asarray(im, float); q = np.asarray(im.filter(ImageFilter.GaussianBlur(.8)), float); o = a.copy(); w = (a[..., 3:] > 250) * 1.; o[..., :3] = np.clip(a[..., :3] + (a[..., :3] - q[..., :3]) * k * w, 0, 255); return Image.fromarray(o.astype(np.uint8), 'RGBA')
def tiny(name, px=15, r=6.75, ph=0., **k):
    if name in KIND: return facets(name, px, r, ph, **k)
    BUG[0] = 0; im = dome(name, px, r, ph, 10, k.get('hr', 1.), k.get('rk', 1.)); BUG[0] = 1; return crisp(im, .5)
if __name__ == '__main__':
    import sys, random; O = Image.new('RGB', (1500, 1000), (40, 26, 54)); from multiprocessing import Pool
    A = [any_(n, 15, 6.75, 0, 8) for n in ALL]; B = [tiny(n) for n in ALL]; M = [crisp(both(n, 15, 6.75) if n in KIND else tiny(n), .6) for n in ALL]; T = Image.open('../gems.png'); C = [T.crop((0, 15 * i, 15, 15 * i + 15)) for i in range(24)]
    for i in range(24):
        for j, q in enumerate((A, B, M)): z = q[i].resize((105, 105), 0); O.paste(z, (i % 12 * 122 + 6, i // 12 * 340 + j * 110), z)
    rn = random.Random(4)
    for j, q in enumerate((A, B, M)):
        for s, S6 in enumerate(([1, 2, 5, 16, 18, 17], [7, 8, 9, 4, 0, 11], [14, 13, 12, 10, 15, 6])):
            b = Image.new('RGB', (60, 60), (44, 28, 60)); [b.paste(z, (x * 15, y * 15), z) for x in range(4) for y in range(4) for z in (q[S6[rn.randrange(6)]],)]; O.paste(b.resize((160, 160), 0), (j * 500 + s * 164, 740))
    O.save(sys.argv[1])
