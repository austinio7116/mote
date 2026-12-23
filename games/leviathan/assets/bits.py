#!/usr/bin/env python3
"""Leviathan's title letters, the boat, the chart's pictures (small versions of the giants themselves) and the launcher icon. Run giants.py and cast.py first. python3 assets/bits.py, then `mote bake`."""
import sys, math
from ink import *
import ink, village as V
from PIL import ImageDraw, ImageFilter
from paint import save, noise, HERE
from giants import turf, crown, barnacles, AUT, PINE
pic = lambda n: Image.open(os.path.join(HERE, n + '.png')).convert('RGBA')
def letters(txt, w, h, k):
    im = Image.new('L', (w * k, h * k)); d = ImageDraw.Draw(im); t = 4.5; arc = lambda cx, cy, rx, ry, a0, a1: [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / 16)), cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / 16))) for i in range(17)]
    def L(p, t=t): d.line([(x * k, y * k) for x, y in p], fill=255, width=int(t * k), joint='curve'); [d.ellipse([(x - t / 2) * k, (y - t / 2) * k, (x + t / 2) * k, (y + t / 2) * k], fill=255) for x, y in p]
    x = 5; T, B, M = 5, 23, 14
    for c in txt:
        if c == 'L': L([(x, T), (x, B), (x + 7, B)]); x += 13
        elif c == 'E': L([(x + 7, T), (x, T), (x, B), (x + 7, B)]); L([(x, M), (x + 6, M)], 3.8); x += 13
        elif c == 'V': L([(x, T), (x + 5, B), (x + 10, T)]); x += 15
        elif c == 'I': L([(x, T), (x, B)]); x += 6.6
        elif c == 'A': L([(x, B), (x + 5, T), (x + 10, B)]); L([(x + 2.4, 18), (x + 7.6, 18)], 3.4); x += 14.6
        elif c == 'T': L([(x, T), (x + 10, T)]); L([(x + 5, T), (x + 5, B)]); x += 15
        elif c == 'H': L([(x, T), (x, B)]); L([(x + 8, T), (x + 8, B)]); L([(x, M), (x + 8, M)], 3.8); x += 13.4
        elif c == 'N': L([(x, B), (x, T), (x + 8, B), (x + 8, T)]); x += 13
    print('logo width', x); return np.array(im) > 120
def logo():                                                                  # worn gold, wet at the foot, with weed grown over it
    s = Form(122, 30, 0); I = s.I; m = letters('LEVIATHAN', 122, 30, ink.S); sh = np.zeros_like(m); S = ink.S
    for k in range(1, 13): sh |= np.roll(np.roll(m, k, 0), k // 2, 1)
    I.a[sh] = C('2c0c40'); I.m[sh] = 1; f = field(3, ((6, 1), (1.6, .6)))
    s.mass(m, ('7c2050', 'e0603c', 'ffb838', 'fff0a0', 'ffffff'), 2.6, f * .35, 'ff90a0', light=(-.3, -.7, .65), amb=.2, gain=.92, fall=(4, 32, .36), edge=.2)
    R = random.Random(4); top = lambda x: next((j / S for j in range(0, m.shape[0], 2) if m[j, min(m.shape[1] - 1, int(x * S))]), 99)
    for x in np.arange(4, 118, .55):
        y = top(x)
        if y < 9 and f[60, int(x * S)] > .0: s.st([(x, y - .1), (x + .3, y + 1), (x + R.uniform(-.3, .5), y + R.uniform(1.4, 4.6))], lambda t: .62 * (1 - t) + .1, ('e8ff98', '58b850', '14503c'), None, round_=.2)
    for x, y in ((7, 23), (32, 23.6), (62, 23), (85, 21), (113, 22.6)): barnacles(s, x, y, 3, 1.6, .8, int(x))
    a, m = s.out(.8); save(a, 'logo', m.astype(float), dither=False)
def boat():                                                                  # 44 x 34; the crew sit in rows 13 to 24, behind the side
    s = Form(44, 34, 0); WD = ('2c1018', '743424', 'c07038', 'f0b868', 'fff0b8'); s.st([(21, 29), (20.8, 14), (21, 1.6)], (1.1, .7), WD); s.st([(20.4, 3), (36, 21)], .3, ('d8b080', 'fff0c8')); s.st([(20.4, 3), (5, 24)], .3, ('d8b080', 'fff0c8'))
    s.mass([(19.6, 3.6), (13, 7), (7.4, 14), (5.4, 21.6), (12, 20), (19.8, 21.4)], ('6c4868', 'c8a098', 'fff0d0', 'ffffff'), 6, .5 * np.sin((s.I.x + s.I.y * .3) * 1.3), 'ffb080'); s.mass([(22.4, 4.6), (28, 9), (33.6, 20.4), (28, 19), (22.4, 20.8)], ('600c30', 'c02840', 'ff7058', 'ffc898'), 5, .4 * np.sin((s.I.x - s.I.y * .3) * 1.5), 'ffb080'); s.po([(21, .2), (28, 1.4), (25.6, 2.6), (27.6, 4.4), (21, 3.8)], ('ffd060', 'd05828'), False, ((21, 1), (27, 4)))
    s.mass([(1, 22.4), (7, 25.4), (20, 26.6), (35, 25), (42.6, 20.4), (41, 27), (35, 32.6), (22, 34.4), (9, 33), (3, 28.6)], WD, 7, -.9 * (np.abs(((s.I.y - 25 + .012 * (s.I.x - 21) ** 2) % 2.6) - 1.3) < .22), 'ff9860', fall=(24, 36, .3)); s.st([(.8, 22.2), (7, 25), (20, 26.2), (35, 24.6), (43, 20)], .85, BR_, ('fff8c0', 'ffffff')); [s.bl(u, 28.6 - .01 * (u - 21) ** 2, 1.3, 1.3, BR_) for u in (12, 21, 30)]
    s.st([(39, 23), (39, 14.4)], .6, WD); s.po([(37.2, 14.6), (41, 14.6), (40.6, 19), (37.6, 19)], ('ffffd8', 'ffa030'), False, ((38, 14), (40, 19))); s.st([(36.8, 14.4), (39, 13), (41.4, 14.4)], .5, BR_); a, m = s.out(); save(a, 'boat', m.astype(float), dither=False)
BR_ = ('401c18', '94541c', 'e0a030', 'ffe888')
# ------------------------------------------------------------------ the chart: the giants, small
def shrink(im, w, h, sharp=1.1, sat=1.18):
    q = np.array(im, float); al = q[..., 3:] / 255; f = lambda z: np.dstack([np.array(Image.fromarray(z[..., i].astype(np.float32)).resize((w, h), Image.BOX)) for i in range(z.shape[-1])]); m = f(al); a = f(q[..., :3] * al) / np.maximum(m, 1e-3); from scipy.ndimage import gaussian_filter as blur
    k = m[..., 0] > .45; w_ = blur(k.astype(float), .9)[..., None] + 1e-6; soft = np.dstack([blur(a[..., i] * k, .9) for i in range(3)]) / w_; a = a + (a - soft) * sharp; g = a.mean(-1, keepdims=True); a = g + (a - g) * sat; return ((a - 118) * 1.06 + 130).clip(0, 255), k
def foam(a, m, x0, x1, y):
    for x in range(x0, x1): q = math.sin(x * .9) + math.sin(x * .37 + 1); Y = y + (q > .6); a[Y, x] = C('f0ffff' if q > -.5 else '98d8e4'); m[Y, x] = 1; q > .9 and (a.__setitem__((Y - 1, x), C('c8f0f4')), m.__setitem__((Y - 1, x), 1)); m[Y + 1:, x] = 0
CUT = [(0, 14, 128, 92), (2, 0, 128, 92), (0, 0, 128, 92), (0, 8, 128, 104), (0, 2, 128, 98), (0, 0, 128, 96)]
EYES = [[(27, 20, 'ffb030')], [(28, 12, 'ffd050')], [(31, 17, 'd0ff50')], [(13, 22, '60fff0'), (19, 22, '60fff0')], [(13, 21, 'ffe050'), (19, 21, 'ffe050')], [(8, 21, 'ffd850'), (23, 21, 'ffd850')]]
def chart():
    big, tiny = [], []
    for i in range(6):
        im = pic(f'giant{i}').crop(CUT[i]); h = min(28, round(34 * im.height / im.width)) ; a, m = shrink(im, 34, 28 if i in (0, 1, 2) else 28); A = np.zeros((30, 34, 3)); M = np.zeros((30, 34), bool); A[:28], M[:28] = a, m
        for x, y, c in EYES[i]: A[y - 1, x - 1:x + 3] = A[y - 1, x - 1:x + 3] * .4; A[y, x:x + 2] = C(c); A[y, x + 1] = C('fffbe0')
        xs = np.nonzero(M[26])[0]; foam(A, M, max(0, xs[0] - 1), min(34, xs[-1] + 2), 27); big.append((A, M))
        if i < 5: a, m = shrink(im, 17, 14, .9, 1.25); A = np.zeros((15, 17, 3)); M = np.zeros((15, 17), bool); A[:14], M[:14] = a, m; xs = np.nonzero(M[12])[0]; [(A.__setitem__((13 + (math.sin(x) > .3), x), C('e0fcfc')), M.__setitem__((13 + (math.sin(x) > .3), x), 1)) for x in range(max(0, xs[0] - 1), min(17, xs[-1] + 2))]; tiny.append((A, M))
    sheet(big, 'signs'); sheet(tiny, 'herd')
def sheet(L, n): save(np.hstack([a for a, _ in L]), n, np.hstack([m.astype(float) for _, m in L]), dither=False)
def stops():
    def hut(s, x, y, w, roof): s.po([(x - w * .7, y - 3.4), (x + w * .7, y - 3.4), (x + w * .6, y), (x - w * .6, y)], ('fff0d0', 'b08890'), False, ((x - w, y), (x + w, y))); s.mass([(x - w, y - 3), (x - w * .6, y - 5.8), (x, y - 7), (x + w * .6, y - 5.8), (x + w, y - 3)], roof, 2.4, None, 'ffc080'); s.bl(x, y - 1.3, .8, 1.2, ('ffb030', 'fff0a0')); s.glow(x, y - 1.6, 3, 'ffa030', .5)
    out = []; s = Form(20, 18, 0); s.mass([(.6, 14), (5, 12.4), (15, 12.4), (19.4, 14), (15, 16.6), (5, 16.6)], ('3c2028', '905838', 'e0a860', 'fff0b0'), 2); s.st([(10, 13), (10, 7), (10.2, .6)], lambda t: 3 * (1 - t) + .2, ('801848', 'e06890', 'ffc0c8', 'ffffff'), round_=.8, tex=lambda t, v, w: 1 - .3 * (np.sin(t * 26 + v * 1.5) > .5)); s.bl(10, 8, .9, 1, ('ffd040', 'fffbd0')); s.glow(10, 8, 4, 'ffb040', .5); hut(s, 4.6, 13.6, 3.8, ('601420', 'd04028', 'ff9850')); hut(s, 15.4, 13.6, 3.8, ('0c3848', '208890', '80e8c8')); a, m = s.out(); foam(a, m, 1, 19, 15); out.append((a, m))
    s = Form(20, 18, 0); d = (s.I.x - 10) ** 2 / 81 + (s.I.y - 13.2) ** 2 / 13; k = d < 1; s.I.a[k] = ramp('02081c', '0c2454', '2868a0')(d.clip(0, 1))[k]; s.I.m[k] = 1; s.po([(4.6, 7), (10, 8.2), (15.6, 6.6), (13.8, 11), (6.4, 11)], ('f0b068', '60301c'), True, ((6, 7), (12, 11))); s.st([(10, 8), (10, 2), (12.6, 1.4)], .5, ('6c3c28', 'd89850')); s.bl(13, 4, 1.6, 1.9, ('ff9820', 'fff8c0')); s.glow(13, 4, 5, 'ffb040', .7); [(s.bl(u, 13.8, 1.3, .8, ('40ffe0', 'e8ffff')), s.glow(u, 13.8, 3, '30e0d0', .6)) for u in (6.6, 13)]; a, m = s.out(); out.append((a, m))
    s = Form(20, 18, 0); s.mass([(.6, 15.4), (5, 13), (14, 12.6), (19.4, 15.4), (14, 17.4), (5, 17.4)], ('806038', 'd8b468', 'fff0b0', 'ffffff'), 2.4); s.st([(7, 14), (6, 9), (7.6, 4.6)], (1, .7), ('4c2820', '9c6038', 'e0b070')); [s.st([(7.6, 4.6), (7.6 + u * .6, 4.2 + v * .3 - 1), (7.6 + u, 4.6 + v)], lambda t: 1.3 * math.sin(min(1, t + .12) * PI) ** .7 + .1, ('0c4838', '30a050', 'b0f870'), ('d0ff90', 'f0ffc0'), round_=.4) for u, v in ((-6.4, 3.4), (6.4, 3), (-5, -2.6), (5.4, -2.8), (-2, 5), (2.6, 5))]; hut(s, 14.4, 14.4, 3.6, ('5c3418', 'b87830', 'ffd078')); s.po([(7.4, 13), (11, 13), (11, 15.4), (7.4, 15.4)], ('e8a048', '7c3c20'), False, ((8, 13), (10, 16))); s.bl(9.2, 14.2, .6, .6, ('fff080', 'ffffff')); a, m = s.out(); foam(a, m, 1, 19, 16); out.append((a, m))
    s = Form(20, 18, 0); s.mass([(1, 16), (6, 14.6), (14, 14.6), (19, 16), (14, 17.6), (6, 17.6)], ('806038', 'd8b468', 'fff0b0', 'ffffff'), 2); s.po([(3, 9.4), (17, 9.4), (16.4, 15.8), (3.6, 15.8)], ('c87838', '6c3820'), False, ((4, 9), (4, 16))); s.mass([(2.6, 9.4), (3.6, 4.6), (10, 3), (16.4, 4.6), (17.4, 9.4)], ('5c2c1c', 'a86030', 'e8a858', 'ffe0a0'), 3); [s.st([(x, 4.6 - (x == 10)), (x, 15.6)], .8, BR_) for x in (5.4, 14.6)]; s.st([(2.8, 9.4), (17.2, 9.4)], 1, BR_); s.bl(10, 10, 1.7, 1.8, BR_[1:]); s.bl(10, 10.2, .5, .7, ('2c1018', '2c1018')); s.glow(10, 7, 8, 'ffd060', .4); a, m = s.out(); foam(a, m, 1, 19, 16); out.append((a, m))
    s = Form(20, 18, 0); s.st([(10, 13), (10, 1)], .7, ('14283a', '5c9c98')); s.mass([(3.6, 3), (10, 2), (16.8, 3), (17.4, 8), (15.6, 11), (13, 9.6), (10, 11.6), (7, 9.8), (4.6, 11), (3, 7)], ('0c1428', '24405c', '4c8090', 'a0e8dc'), 3); s.bl(10, 6, 2.3, 2.1, ('b0d8d0', 'ffffff')); s.st([(9, 8.2), (11, 8.2)], .9, ('b0d8d0', 'ffffff')); s.mass([(.6, 12), (5, 13.4), (15, 13.4), (19.4, 11.6), (17, 17), (4, 17)], ('060a14', '1c3848', '3c7478', '90e0d0'), 2.4); [(s.bl(x, 15, .8, .7, ('30ffb0', 'e8fff0')), s.glow(x, 15, 2.4, '20ff90', .6)) for x in (6, 10, 14)]; a, m = s.out(); foam(a, m, 1, 19, 16); out.append((a, m)); sheet(out, 'stops')
# ------------------------------------------------------------------ the launcher icon, 60 x 60
def icons():
    sky = pic('sky6'); out = []
    a = sky.crop((0, 14, 60, 74)).copy(); h = pic('giant6'); a.paste(h.crop((22, 34, 82, 94)), (0, 0), h.crop((22, 34, 82, 94))); out.append(('A', a))              # the head and the first house
    s = Form(60, 60, 0); I = s.I; n = field(31, ((15, 1), (5, .6), (1.6, .3))); BL = ('060820', '142458', '285090', '58a0c8', 'c8f4f0'); s.mass(np.ones_like(I.m, bool), BL, 40, n * 9 + 2 * s.near([(2, 12), (20, 4), (44, 5), (60, 16)], 5) + 1.6 * s.near([(4, 52), (24, 58), (46, 55)], 4), None, amb=.02); s.orb(30, 29, 24, 17, 1, ('ffffd8', 'ffdc50', 'f07010', '58101c'), lid=('0a1434', '1c3c70', '4888b0'), tilt=.1, hood=.2, brow=5, gk=.12, slit=.2); barnacles(s, 52, 50, 10, 6, 5, 2); barnacles(s, 7, 8, 8, 5, 4, 3); q, m = s.out(); c = Image.fromarray(q.astype(np.uint8)); w = pic('crewbig').crop((0, 0, 40, 42)); w = w.resize((27, 28), Image.LANCZOS); al = w.split()[3].point(lambda v: 255 * (v > 120)); c.paste(w, (17, 32), al); out.append(('B', c))      # the eye, and the harpooner before it
    a = pic('sky5').crop((34, 14, 94, 74)); im = pic('giant5').crop((14, 20, 114, 100)); im = im.resize((75, 60), Image.LANCZOS); al = im.split()[3].point(lambda v: 255 * (v > 120)); a.paste(im, (-8, 0), al); out.append(('C', a))
    a = pic('sky4').crop((34, 10, 94, 70)); im = pic('giant4').crop((34, 22, 94, 98)).resize((60, 76), 0); a.paste(im, (0, -10), im); out.append(('D', a))
    a = sky.crop((0, 20, 60, 80)); b = Image.new('RGBA', (60, 60)); im = pic('giant0'); im = im.resize((82, 66), Image.LANCZOS); al = im.split()[3].point(lambda v: 255 * (v > 120)); a.paste(im, (-16, -2), al); out.append(('E', a)); return [(n, np.array(q.convert('RGB'), float)) for n, q in out]
PICK = 'C'
def icon(): from paint import q565; Image.fromarray(q565(dict(icons())[PICK].clip(0, 255), False)).save(os.path.join(HERE, '..', 'icon.png'))
if __name__ == '__main__': logo(); boat(); chart(); stops(); icon()
