"""More launcher pictures for Ironstride, 60 x 60, no lettering. icon3.py OUTDIR: a sheet of 1 to 8; icon3.py use N puts one in icon.png"""
import sys, numpy as np
from icon2 import *
def noise(s, seed): r = np.random.RandomState(seed); q = N // s + 3; return nd.zoom(r.rand(q, q), s, order=3)[:N, :N].clip(0, 1)
def smoke(seed): return .5 * noise(120, seed) + .3 * noise(60, seed + 1) + .2 * noise(30, seed + 2)
def poly(im, P, c, mirror=True, cx=30.):
    """a flat facet, points in icon pixels from the middle line"""
    m = Image.new('L', (N, N)); d = ImageDraw.Draw(m)
    for f in (1, -1) if mirror else (1,): d.polygon([((cx + f * x) * K, y * K) for x, y in P], fill=255)
    a = np.array(m)[..., None] / 255.; return im * (1 - a) + np.array(c, float) * a
def glowadd(im, m, c, s, k): return im + nd.gaussian_filter(m.astype(float), s)[..., None] * np.array(c, float) * k
def mask(P, mirror=True): return poly(np.zeros((N, N, 3)), P, (1, 1, 1), mirror)[..., 0] > .5
def shrink(im): q = np.clip(im, 0, 255).reshape(60, K, 60, K, 3).mean((1, 3)); q = q + .5 * (q - nd.gaussian_filter(q, (.8, .8, 0))); return Image.fromarray(q.clip(0, 255).astype(np.uint8))
def flash(im, x, y, r, seed=1, c1=(255, 120, 20), c2=(255, 220, 90)):
    a = np.arctan2(yy - y, xx - x); d = np.hypot(xx - x, yy - y); s = 1 + .55 * np.abs(np.sin(a * 4 + seed)) ** 3 + .25 * np.abs(np.sin(a * 7 + seed * 2)); im = im + np.array(c1) * np.exp(-d / (r * 1.1))[..., None] * .9
    for q, c in ((1., c1), (.72, c2), (.42, (255, 255, 236))): k = np.clip((r * s * q - d) * 2, 0, 1)[..., None]; im = im * (1 - k) + np.array(c) * k
    return im
def p1():      # a black shape in the smoke of a burning field, only its eyes alight
    n = smoke(3); b = grad([(60, 10, 16), (190, 50, 18), (255, 150, 40), (255, 214, 110)]) * (.55 + .8 * n)[..., None]; c, m, l = draw(mech('behemoth', (0, 0), .25, 0., ('a120', 'a120'), (0, -2.7, 2.1)), E3(-3, 3, 19), (0, 7.4, 0), .70, (24, 16, 30), (0, .8, -.6), (255, 170, 80), (26, 16, 30), (255, 60, 30), (255, 60, 30), (255, 140, 50)); im = np.where(m[..., None], c * .55, b); im = glowadd(im, l, (255, 60, 20), 12, 2.2); f = np.clip((yy - 44) / 16, 0, 1) * n * 1.3; return shrink(im * (1 - f[..., None]) + np.array((255, 170, 70)) * f[..., None])
def p2():      # both guns firing at you
    b = grad([(20, 14, 40), (70, 30, 60), (150, 60, 50)]); T = mech('colossus', (0, 0), .0, 0., ('a120', 'a120'), (0, -2.2, 1.9)); c, m, l = draw(T, E3(0, 6.6, 15), (0, 7.4, 0), .74, (90, 150, 70), (0, .5, .8), (255, 214, 150), (84, 74, 110), (255, 210, 60), (255, 90, 40), (90, 60, 90)); im = np.where(m[..., None], c, b); im = glowadd(im, l, (255, 190, 60), 10, .8); return shrink(flash(flash(im, 9, 37, 8, 1), 51, 37, 8, 2.3))
def p3():      # the foot comes down
    b = disc(grad([(60, 130, 200), (140, 200, 232), (240, 226, 190)]), 48, 10, 5, (255, 250, 220), (60, 50, 20)); c, m, l = draw(mech('behemoth', (0, 0), .75, 0., ('a120', 'a120'), (0, -2.7, 2.1)), E3(-4.6, .7, 9.4), (-1.1, 5.0, 0), 1.12, (236, 120, 30), (-.5, .7, .7), (255, 244, 220), (100, 104, 140), (90, 240, 255), (255, 80, 40), (60, 70, 90)); g = yy > 53 + 1.2 * noise(40, 4); b[g] = (150, 104, 62); im = np.where(m[..., None], c, b); im = glowadd(im, l, (60, 220, 255), 8, .6); n = smoke(9); d = np.clip((yy - 47) / 10, 0, 1) * np.clip(n * 1.9 - .45, 0, 1); return shrink(im * (1 - d[..., None]) + np.array((236, 206, 160)) * d[..., None])
def p4():      # a duel: a beam across the night
    b = grad([(8, 10, 36), (30, 26, 84), (120, 50, 120)]); c1, m1, l1 = draw(mech('warden', (.0, .0), .5, .0, ('ac60', 'ac60')), E3(-19, 4.5, 5), (0, 5.4, 3.4), .62, (70, 150, 255), (-.6, .7, .5), (230, 236, 255), (80, 80, 140), (140, 255, 255), (255, 90, 40), (60, 90, 160)); im = np.where(m1[..., None], c1, b); im = glowadd(im, l1, (90, 220, 255), 8, .6); g = yy > 54; im[g & ~m1] = (22, 14, 44)
    x0, y0, x1, y1 = 27.5, 24.5, -2, 28; t = ((yy - y0) - (y1 - y0) / (x1 - x0) * (xx - x0)); on = xx < x0; im = im + np.where(on, np.exp(-np.abs(t) / 2.6), 0)[..., None] * np.array((255, 40, 60)); im[on & (np.abs(t) < 1.1)] = (255, 236, 236); return shrink(flash(im, x0 - .5, y0, 4, 1, (255, 40, 60), (255, 170, 170)))
def shade3(c): c = np.array(c, float); return c * .42, c * .68, c, np.minimum(255, c * 1.25 + 26)
def head(im, C, eye, dark=(30, 32, 44)):
    """a mech's armoured head from the front, in flat facets"""
    d, m, l, h = shade3(C)
    for P, c in (([(0, 47), (15, 46), (20, 60), (0, 60)], dark), ([(17, 24), (26, 27), (27, 46), (20, 53), (15, 46)], d), ([(26, 27), (30, 30), (30, 44), (27, 46)], np.array(dark) * 1.5), ([(0, 5), (9, 6), (20, 15), (22, 26), (0, 26)], l), ([(9, 6), (20, 15), (22, 26), (15, 26)], m), ([(0, 3), (3, 4), (4.5, 24), (0, 24)], h), ([(0, 25), (22, 25), (20, 36), (0, 36)], dark), ([(0, 35), (6, 35), (8, 53), (0, 55)], l), ([(6, 35), (20, 34), (19, 44), (12, 54), (8, 53)], m), ([(12, 40), (19, 36), (19, 44), (12, 54)], d), ([(0, 24), (23, 22), (24, 26.5), (0, 28.5)], h), ([(0, 27), (23.5, 25), (24, 26.5), (0, 28.5)], m)): im = poly(im, P, c)
    for i in range(3): im = poly(im, [(0, 42 + i * 3.6), (5.2, 42 + i * 3.6), (5.4, 43.8 + i * 3.6), (0, 43.8 + i * 3.6)], dark)
    E = [(3, 30), (18.5, 28), (17.5, 33), (5, 34)]; k = mask(E); im = poly(im, E, eye); im = poly(im, [(5, 31), (17, 29.4), (16.6, 31), (6, 32.6)], (255, 255, 240)); return glowadd(im, k, eye, 16, .9)
def p5():      # the head, square on, in yellow
    a = np.arctan2(yy - 30, xx - 30); b = grad([(26, 40, 96), (40, 84, 160)]) * (1 + .22 * np.sign(np.sin(a * 9)))[..., None]; return shrink(head(b, (246, 176, 30), (40, 230, 255)))
def p6():      # the same head in red, half of it lost in the dark
    b = grad([(10, 10, 20), (30, 14, 26)]); im = head(b, (214, 40, 34), (255, 206, 60)); s = np.clip((xx - 29) / 9, 0, 1) * .80; k = mask([(3, 30), (18.5, 28), (17.5, 33), (5, 34)]); s = np.where(k, 0, s)[..., None]; im = im * (1 - s) + np.array((10, 10, 22)) * s; return shrink(glowadd(im, k, (255, 150, 30), 14, .9))
def p7():      # towering over a town at night, two searchlights on it
    b = grad([(10, 12, 40), (40, 30, 90), (196, 70, 90)])
    for x, s in ((3, .42), (57, -.42)): w = np.abs((xx - x) - s * (60 - yy)); b = b + (np.clip(1 - w / (1.5 + (60 - yy) * .10), 0, 1) * .55)[..., None] * np.array((190, 210, 255))
    c, m, l = draw(mech('colossus', (.0, .1), .35, .1, ('a120', 'a120'), (0, -2.2, 1.9)), E3(-7, 1.5, 21), (0, 5.4, 0), .66, (196, 206, 224), (-.5, .3, .8), (230, 236, 255), (84, 70, 130), (255, 70, 50), (255, 90, 40), (180, 80, 110)); im = np.where(m[..., None], c, b); im = glowadd(im, l, (255, 50, 30), 8, 1.); r = np.random.RandomState(5); x = 0
    while x < 60:
        w = r.randint(5, 9); h = r.randint(8, 19) if abs(x - 28) > 12 else r.randint(4, 8); im[(60 - h) * K:, x * K:(x + w) * K] = (18, 14, 40)
        for i in range(x + 1, min(60, x + w - 1), 2):
            for j in range(60 - h + 2, 59, 3):
                if r.rand() < .6: im[j * K:(j + 1) * K, i * K:(i + 1) * K] = (255, 214, 110)
        x += w
    return shrink(im)
def p8():      # head and shoulder guns close, from low down, against a big sky
    b = disc(grad([(20, 90, 110), (60, 170, 160), (250, 220, 140)]), 14, 44, 13, (255, 246, 200), (80, 60, 20)); c, m, l = draw(mech('colossus', (.0, .0), .0, -.45, ('a120', 'a120'), (0, -2.2, 1.9)), E3(-4.5, 4.6, 10.5), (.3, 8.6, .4), .78, (240, 96, 34), (-.7, .6, .5), (255, 242, 214), (84, 104, 134), (120, 250, 255), (255, 80, 40), (50, 110, 110)); return finish(b, c, m, l, .5)
P3 = [('1  Eyes in the smoke', p1), ('2  Both guns firing', p2), ('3  The foot comes down', p3), ('4  Laser at night', p4), ('5  Drawn head, yellow', p5), ('6  Drawn head, in shadow', p6), ('7  Over the town', p7), ('8  Close, from below', p8)]
if __name__ == '__main__':
    if sys.argv[1] == 'use': P3[int(sys.argv[2]) - 1][1]().save(H + '/../icon.png'); sys.exit()
    s = Image.new('RGB', (4 * 330 + 10, 2 * 294 + 6), (24, 26, 34)); d = ImageDraw.Draw(s); F = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 17)
    for i, (n, f) in enumerate(P3): im = f(); x, y = 10 + i % 4 * 330, i // 4 * 294; s.paste(im.resize((240, 240), 0), (x, y + 36)); s.paste(im, (x + 250, y + 36)); d.text((x + 2, y + 8), n, font=F, fill='white')
    s.save(sys.argv[1] + '/ironstride_icons_2.png')
