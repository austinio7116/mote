"""The rock of every room, 128 x 144 each, painted from the shapes in tables.py: a height map per realm, lit from above and by the lava below.
What is open stays clear, so the realm's painting (realms.py) shows behind it and moves on its own."""
import random, sys
from paint import *
from tables import REALMS, polys
W, CH = 128, 144; BW, BH = W * S, CH * S
yy, xx = (np.mgrid[0:BH, 0:BW] + .5) / S
def up(a): return np.array(Image.fromarray(a.astype(np.float32)).resize((BW, BH), Image.BICUBIC), float)
def N(seed, *o): return noise(BW, BH, seed, [(s * S, k) for s, k in o])
def solid(q, top):
    im = Image.new('L', (BW, BH)); d = ImageDraw.Draw(im); [d.polygon([(x * S, y * S) for x, y in p], fill=255) for p in polys(q, top)]; return np.array(im) > 0
def strokes(seed, n, m, fn, w=128, h=144):                                    # draw onto a clear canvas; what was touched comes back as a mask
    c = Canvas(w, h); c.a[:] = -999; fn(c); k = c.a[..., 0] > -900; return c.a, k
def rock(r, i, q):
    m = solid(q, i == 8); sd = r * 20 + i; big = np.pad(m, 24 * S, mode='edge'); d = edt(big)[24 * S:-24 * S, 24 * S:-24 * S] / S; bev = 1 - np.exp(-d / 2.2); R = np.random.RandomState(sd + 5); glow = np.zeros((BH, BW)); lav = np.zeros((BH, BW), bool); ph = np.zeros((BH, BW)); wk = np.zeros((BH, BW), bool)
    if r == 0:                                                                # packed earth, stones and bark, with moss where it opens
        k, a, b = cells(BW, BH, 260, sd, 1, 1.25); e = (b - a) / S; n = N(sd, (12, 1), (5, .6), (2, .35)); h = 9 * bev + 2.4 * np.minimum(e, 2.2) + 3.4 * n; tone = R.rand(261)[k]; al = ramp('241a1c', '3e2c26', '5c4434', '7d6248')((.25 + .45 * tone + .5 * (n - .5)).clip(0, 1)); al *= np.where(e < .5, .5, 1)[..., None]; moss = (np.exp(-d / 3.2) + .8 * (N(sd + 1, (9, 1), (4, .7)) - .5)).clip(0, 1); al = al * (1 - moss[..., None]) + ramp('173c30', '2f7450', '7ccf86')(n)* moss[..., None]; h += moss * 2 * N(sd + 2, (1.6, 1)); rim, dark = '8ff0b0', '0c1a1c'
    elif r == 1:                                                              # riveted plates over masonry
        bx, by = 25, 17; row = (yy // by).astype(int); u = (xx + (row % 2) * bx * .5 + 3) % bx; v = yy % by; col = ((xx + (row % 2) * bx * .5 + 3) // bx).astype(int); e = np.minimum(np.minimum(u, bx - u), np.minimum(v, by - v)); t = R.rand(400)[(row * 17 + col * 5) % 400]; n = N(sd, (10, 1), (3, .7), (1.2, .4)); riv = np.maximum(0, 1.25 - np.hypot(np.minimum(u, bx - u) - 3, np.minimum(v, by - v) - 3)); h = 8 * bev + 2.2 * np.minimum(e, 1.1) + 2.6 * np.sqrt(riv) + 1.1 * n; al = ramp('26191c', '45302e', '6d4a3c', '9a6a4c')((.22 + .4 * t + .6 * (n - .45)).clip(0, 1)); rust = (N(sd + 3, (14, 1), (5, .8)) > .62) & (t > .3); al[rust] = al[rust] * .55 + C('a04a20') * .42; al *= np.where(e < .45, .45, 1)[..., None]; rim, dark = 'ffc878', '140a10'
        band = d < 3.4; al[band] = al[band] * .35 + ramp('5a3a2c', 'b07c48', 'e8bc7c')(n)[band] * .7; h += 1.5 * (d < 3.2); st = (d > 1.1) & (d < 2.3) & (((xx + yy) * .9 % 6) < 1.3); al[st] = C('f8d8a0')
    elif r == 2:                                                              # amethyst: flat facets, each at its own slant
        k, a, b = cells(BW, BH, 210, sd, 1.5, .8); e = (b - a) / S; ang = R.rand(211) * 2 * PI; sl = R.uniform(.25, 1.1, 211); h = 6 * bev + (np.cos(ang)[k] * xx + np.sin(ang)[k] * yy) * sl[k] + 1.2 * np.minimum(e, .8); t = R.rand(211)[k]; al = ramp('1c1046', '3c2484', '6a44c0', 'a884f0')((.12 + .62 * t + .3 * np.exp(-d / 5)).clip(0, 1)); al[e < .22] = al[e < .22] * .4 + C('d8c0ff') * .6; rim, dark = 'f4e4ff', '0c0626'; wk = (e < .3) & (t > .82) & (d > 2)
    elif r == 3:                                                              # burnt ground: long grain, ash lying on every ledge
        n = N(sd, (14, 1), (6, .6), (2, .3)); g = np.sin((yy * .55 + 7 * n + .22 * xx) * 2.1); k, a, b = cells(BW, BH, 150, sd, .7, 1.7); e = (b - a) / S; h = 8 * bev + 1.5 * g + 2.4 * np.minimum(e, 1.6) + 2.5 * n; al = ramp('221e28', '383240', '5a5058', '84767a')((.3 + .2 * g + .8 * (n - .5) + .25 * R.rand(151)[k]).clip(0, 1)); al *= np.where(e < .5, .5, 1)[..., None]; gy = np.gradient(np.where(m, 1., 0.), axis=0); top = blur((gy > 0).astype(float), (1.6 * S, .6 * S)) * 9; ash_ = (top * 1.4 + (N(sd + 4, (7, 1), (3, .5)) - .62) * 1.5).clip(0, 1) * m; al = al * (1 - ash_[..., None]) + C('d8ccd0') * ash_[..., None]; h += 1.6 * ash_; rim, dark = 'ffe0d8', '100c14'
    else:                                                                     # basalt columns
        w = 9.; col = (xx // w).astype(int); u = xx % w; off = R.uniform(0, 30, 40)[col]; seg = (yy + off) // 22; v = (yy + off) % 22; e = np.minimum(np.minimum(u, w - u), np.minimum(v, 22 - v)); t = R.rand(900)[(col * 31 + seg.astype(int) * 7) % 900]; n = N(sd, (9, 1), (3, .6), (1.2, .3)); f = np.abs(u / w - .5); h = 8 * bev - 5 * np.maximum(0, f - .22) * 4 + 2 * np.minimum(e, 1) + 1.6 * n + 2 * t; al = ramp('15111c', '29222e', '42343c', '685054')((.2 + .5 * t + .6 * (n - .5)).clip(0, 1)); al *= np.where(e < .5, .45, 1)[..., None]; rim, dark = 'ffb070', '0a0610'
    if r in (0, 1, 3, 4):                                                      # seams of lava in the depth of the rock
        z = N(sd + 9, (22, 1), (10, .5), (4, .18)); z2 = N(sd + 19, (22, 1), (10, .5), (4, .18)); wd = (.0125, .010, 0, .008, .017)[r]; seam = (np.abs(z - .5) < wd * (.35 + 1.3 * N(sd + 11, (12, 1)))) & (d > 2.8) & (yy > (34, 40, 0, 60, 10)[r]); seam |= (r == 4) & (np.abs(z2 - .5) < .010) & (d > 3); lav = seam; ph = z2 * 70 + yy * .6; glow = blur(seam.astype(float), 2.6 * S) * 7
    lava_up = (np.interp(yy, [0, 144], [.0, .55]) if r != 2 else np.interp(yy, [0, 144], [0, .3])); o = relief(h, al, .30, (-.42, -.78, .46), 1., (('ff6a28', 'ff7a30', 'ff70b0', 'ff7840', 'ff5a18')[r], lava_up * .42)); o *= (1 - .5 * (1 - np.exp(-np.maximum(0, d - 5) / 16)))[..., None]
    o += (glow.clip(0, 1) * 150)[..., None] * C('ff5a1c') / 255; gy, gx = np.gradient(blur(m.astype(float), 1.2 * S)); g = np.hypot(gx, gy) + 1e-9; e = m & (d < .85); lit = ((-(gx * -.3 + gy * -.95)) / g); lit = np.where(e, lit, 0); up_ = e & (lit < -.25); gl = N(sd + 77, (7, 1), (3, .6))[..., None]; o[up_] = (o * (1 - (.25 + .75 * gl)) + C(rim) * (.25 + .75 * gl))[up_]; dn = e & (lit > .35); o[dn] = o[dn] * .35 + C('ff8a40' if r != 2 else 'ff9ad0') * .6; sd_ = e & ~up_ & ~dn; o[sd_] = o[sd_] * .72 + C(rim) * .24
    c = Canvas(W, CH); c.a[:] = np.where(m[..., None], o, 0); T = np.zeros((BH, BW), bool); deco(c, r, i, q, m, d, R)
    a = down(c.a * 1., .45); cov = m.reshape(CH, S, W, S).mean((1, 3)); M = cov > .5
    E = ~M & (np.pad(M, 1)[:-2, 1:-1] | np.pad(M, 1)[2:, 1:-1] | np.pad(M, 1)[1:-1, :-2] | np.pad(M, 1)[1:-1, 2:]); K = M; sm = lambda q: q.reshape(CH, S, W, S).mean((1, 3)); ld = sm(lav.astype(float)); L = (ld > .38) & M; hot = (ld > .12) & M & ~L; a[hot] = a[hot] * .4 + C('d8481c') * .7; pn = sm(ph).astype(int)
    marks = [(L, LAVA, pn)]; wm = (sm(wk.astype(float)) > .5) & M; marks.append((wm, WINK, (np.arange(W)[None] * 7 + np.arange(CH)[:, None] * 13)))
    return a, ~K, marks
def deco(c, r, i, q, m, d, R):                                                # things that grow on, or are bolted to, the rock
    P = [p for p in ((R.uniform(3, 125), R.uniform(6, 138)) for _ in range(400)) if m[int(p[1] * S), int(p[0] * S)] and 3.2 < d[int(p[1] * S), int(p[0] * S)] < 14]
    if r == 0:
        pass
        for x, y in P[:5]: shroom(c, x, y, R.uniform(1.3, 2.4), .8)
        for x, y in P[5:16]: c.stroke([(x - 5, y + R.uniform(-3, 3)), (x, y), (x + 6, y + R.uniform(-3, 4))], lambda t: 1.5 * (1 - abs(t - .5)), ramp('2c1e1a', '6a4c38', '94785a'), .9)
    elif r == 1:
        pass
        for x, y in P[:3]: gear(c, x, y, R.uniform(4, 6.5), 9, ('1c1012', '6a4430', 'd09858', 'ffe0a8'), spokes=4)
        for x, y in P[3:6]: c.stroke([(x, y - 9), (x, y + 9)], 1.3, ramp('3a2420', 'a06c44', '3a2420'), .9); [c.stroke([(x - 2, y + z), (x + 2, y + z)], .9, ramp('c08a58', '5a3828'), .6) for z in (-5, 5)]
    elif r == 2:
        pass
        for x, y in P[:7]: crystal(c, x, y, R.uniform(6, 12), R.uniform(1.4, 2.4), ('2c1a70', '7a50d8', 'e8d0ff'), R.uniform(-3, 3), edge='ffffff')
    elif r == 3:
        for x, y in P[:9]: [c.ball(x + R.normal(0, 2.6), y + R.normal(0, 1.8), 1.3, .9, ramp('8a1c24', 'e84a34', 'ffb070')) for _ in range(7)]
    else:
        for x, y in P[:6]: c.glow(x, y, 3, 'ff6a20', .6); c.ball(x, y, 1.6, 1.2, ramp('ff6a18', 'ffd060', 'fffbe0'))
def make(r):                                                                  # one realm's nine rooms share their colours, so the game can move them all at once
    Q = [rock(r, i, REALMS[r]['rooms'][i]) for i in range(9)]; a, key = np.vstack([q[0] for q in Q]), np.vstack([q[1] for q in Q]); marks = [(np.vstack([q[2][k][0] for q in Q]), Q[0][2][k][1], np.vstack([np.broadcast_to(q[2][k][2], (CH, W)) for q in Q])) for k in range(2)]; os.makedirs(HERE + '/../paintings', exist_ok=True); indexed(a, '../paintings/realm%d' % r, 226, key, marks); return r
def pack():
    """paintings/realm*.png -> src/rooms.h: for every row, only the runs of rock that are in it"""
    H = ['/* GENERATED by assets/rooms.py from paintings/realm*.png - do not edit. Each row: how many runs, then for each: from x, how long; then the pixels of them all. */', '#pragma once', '#include <stdint.h>', 'typedef struct { const uint16_t *row; const uint8_t *px; } RoomImg;']; tot = 0
    for r in range(5):
        a = np.array(Image.open(HERE + '/../paintings/realm%d.png' % r)); v = (a[..., 0].astype(int) >> 3 << 11) | (a[..., 1].astype(int) >> 2 << 5) | (a[..., 2].astype(int) >> 3); K = a[..., 3] < 128; U = sorted(set(v[~K].tolist())); assert len(U) <= 256, len(U); ix = {c: k for k, c in enumerate(U)}; H.append('static const uint16_t k_pal%d[] = { %s };' % (r, ','.join('0x%04X' % c for c in U))); H.append('#define NPAL%d %d' % (r, len(U)))
        for i in range(9):
            B = bytearray(); row = []
            for y in range(i * CH, i * CH + CH):
                row.append(len(B)); k = np.r_[1, K[y].astype(int), 1]; st = np.where((k[1:-1] == 0) & (k[:-2] == 1))[0]; en = np.where((k[1:-1] == 0) & (k[2:] == 1))[0]; B.append(len(st)); [B.extend((s, e - s + 1)) for s, e in zip(st, en)]; [B.extend(ix[c] for c in v[y, s:e + 1].tolist()) for s, e in zip(st, en)]
            tot += len(B); H.append('static const uint16_t k_row%d%d[] = { %s };' % (r, i, ','.join(map(str, row)))); H.append('static const uint8_t k_px%d%d[] = { %s };' % (r, i, ','.join(map(str, B))))
    H.append('static const RoomImg k_room[5][9] = { ' + ', '.join('{ ' + ', '.join('{ k_row%d%d, k_px%d%d }' % (r, i, r, i) for i in range(9)) + ' }' for r in range(5)) + ' };'); H.append('static const uint16_t *const k_pal[5] = { k_pal0, k_pal1, k_pal2, k_pal3, k_pal4 }; static const uint16_t k_npal[5] = { NPAL0, NPAL1, NPAL2, NPAL3, NPAL4 };'); open(os.path.join(HERE, '..', 'src', 'rooms.h'), 'w').write('\n'.join(H) + '\n'); print('rooms', tot, 'bytes')
def walls():
    H = ['/* GENERATED by assets/rooms.py from assets/tables.py - do not edit. */', '#pragma once', '#include <stdint.h>']; K = 'bump rune foe bell block lamp gear jet cup gate loop spark imp perch spring fire weight tile lane lock seal'.split(); H.append('enum { ' + ', '.join('T_' + k.upper() for k in K) + ' };'); TR = 'cool loops order lanes lock spring chase bank weight boss'.split(); H.append('enum { ' + ', '.join('G_' + k.upper() for k in TR) + ' };')
    H += ['typedef struct { uint8_t t, x, y; int8_t a, b; } ThingDef;', 'typedef struct { const char *name; const int16_t (*seg)[4]; const ThingDef *o; uint8_t nseg, no, vx, vy, m[4], trial; } ChamberDef;      /* m: the small flippers, left x y, right x y; 0 for none */']; tab = []
    for r in range(5):
        for i, q in enumerate(REALMS[r]['rooms']):
            Q = []
            for p in polys(q, i == 8):
                for k in range(len(p)):
                    (x1, y1), (x2, y2) = p[k], p[(k + 1) % len(p)]
                    if (x1 in (0, 128) and x1 == x2) or (y1 == y2 and y1 in (0, 144)) or (x1 == x2 == 64): continue
                    Q.append(tuple(int(round(v * 8)) for v in (x1, y1, x2, y2)))
            sm = [0] * 4
            for sd, h, y in q.get('M', []): z = 2 * (sd == 'R'); sm[z:z + 2] = [128 - h if z else h, y]
            O = [tuple(o) + (0,) * (5 - len(o)) for o in q['O']]; n = '%d%d' % (r, i); H.append('static const int16_t k_seg%s[][4] = { %s };' % (n, ', '.join('{ %d, %d, %d, %d }' % s for s in Q))); H.append('static const ThingDef k_obj%s[] = { %s };' % (n, ', '.join('{ T_%s, %d, %d, %d, %d }' % ((o[0].upper(),) + o[1:]) for o in O) or '{ 0 }')); tab.append('{ "%s", k_seg%s, k_obj%s, %d, %d, %d, %d, { %d, %d, %d, %d }, G_%s }' % (q['name'], n, n, len(Q), len(O), *q['vent'], *sm, q['trial'].upper()))
    H.append('static const ChamberDef k_ch[5][9] = {\n  ' + ',\n  '.join('{ ' + ',\n    '.join(tab[i:i + 9]) + ' }' for i in range(0, 45, 9)) + ' };'); H.append('static const char *const k_realm[5] = { ' + ', '.join('"%s"' % q['name'] for q in REALMS) + ' };'); open(os.path.join(HERE, '..', 'src', 'tables.h'), 'w').write('\n'.join(H) + '\n')
if __name__ == '__main__':
    from concurrent.futures import ProcessPoolExecutor
    walls()
    with ProcessPoolExecutor(5) as ex: list(ex.map(make, [int(a) for a in sys.argv[1:]] or range(5)))
    pack()
