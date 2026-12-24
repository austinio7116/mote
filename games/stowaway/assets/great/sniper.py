"""The sniper: a stand that stays put and a gun drawn at thirteen angles, straight up to straight down. python sniper.py A..D"""
from make import *
from solid import *
STL = ['12142a', '232a4a', '3c4a78', '6078a8', '94acd4', 'ccdcf4', 'ffffff']; GUN = ['101420', '262c3c', '465068', '7c88a0', 'c0ccdc']; CL = ['1c1010', '4c2420', '84402c', 'c07040', 'eca868']
VI = ['1c0c28', '4c1c54', '84347c', 'c464a4', 'f4a8cc']; IV = ['5c3c40', 'a87860', 'e8c898', 'fff8e0']; RE = ['5c1430', 'c82c48', 'ff7870', 'ffe08c']; ORA = ['8c3424', 'd06428', 'ffa040', 'ffe08c']; INK = ['12101c']
P = (18, 18, 0)
def rifle(q, l=15, r=1.35):      # a long rail gun: two rails, a coil at the back, a flared end
    e = 18 + l; return [(mn(rod(q, (17, 16.9, 0), (e - 1, 16.9, 0), .95), rod(q, (17, 19.3, 0), (e - 1, 19.3, 0), .95)), 'steel'), (mn(*[disc(q, (23 + k * 3, 18, 0), 2.1, .55, .2, 0) for k in range(3)]), 'gun'), (disc(q, (e - .6, 18, 0), 2.6, 1.1, .4, 0), 'steel')]
# A: a rail gun on three legs, with a telescope on top
def headA(q): return rifle(q) + [(box(q, (15, 18, 0), (5, 3.4, 3.4), 1.2), 'steel'), (box(q, (9.5, 18.4, 0), (1.6, 2.2, 2.4), .6), 'orange'), (disc(q, (16, 12.6, 0), 1.9, 4.2, .6, 0), 'gun'), (disc(q, (20.6, 12.6, 0), 2.4, .8, .3, 0), 'steel'), (ball(q, (21.4, 12.6, .8), 1.5), 'red'), (ball(q, (15, 18, 3.4), 1.5), 'orange')]
def baseA(q): return [(mn(rod(q, (14, 13, 0), (5, 23, 3), 1.7, 1.1), rod(q, (14, 13, 0), (23, 23, 3), 1.7, 1.1), rod(q, (14, 13, -2), (14, 23, -5), 1.6, 1.1)), 'gun'), (mn(box(q, (4.6, 23, 3), (2.4, .9, 2), .3), box(q, (23.4, 23, 3), (2.4, .9, 2), .3)), 'steel'), (egg(q, (14, 14, 1), (4, 2.8, 4)), 'steel'), (disc(q, (14, 16.6, 1), 2.4, .7, .3, 1), 'orange')]
# B: a living eye in a collar, on a stalk: the ship's eye, grown and bolted down
def headB(q): return [(egg(q, (17, 18, 0), (7.4, 7, 7)), 'violet'), (np.maximum(egg(q, (18.5, 18, 0), (7.6, 6, 6)), -(q[..., 0] - 19)), 'ivory'), (disc(q, (25, 18, 0), 3.7, 1.3, .6, 0), 'red'), (disc(q, (28.5, 18, 0), 2.6, 2.6, .8, 0), 'gun'), (disc(q, (31.6, 18, 0), 3.1, .8, .3, 0), 'steel'), (mn(*[rod(q, (13 - k, 12.4 + k * 1.6, 4 - k), (7 - k, 7.6 + k * 4, 4), 1.3, .3) for k in range(3)]), 'violet'), (np.maximum(np.abs(egg(q, (17, 18, 0), (8.2, 7.8, 7.8))) - .8, np.abs(q[..., 0] - 15) - 1.3), 'steel'), (egg(q, (22.5, 18, 5), (2.2, 3.2, 1.6)), 'red'), (egg(q, (22.8, 18, 6.3), (.8, 2.4, .8)), 'ink')]
def baseB(q): return [(smin(rod(q, (14, 23, 0), (13, 17, 0), 4.2, 2.6), rod(q, (13, 17, 0), (14, 12, 0), 2.6, 3), 2), 'violet'), (mn(*[rod(q, (14, 20, 1), (14 + s * d, 23.4, 3), 1.8, .6) for s in (1, -1) for d in (6, 10)]), 'violet'), (disc(q, (14, 21.4, 0), 5, 1, .4, 1), 'steel'), (mn(*[ball(q, (14 + k * 3.6, 21.3, 4.4), .8) for k in (-1, 0, 1)]), 'orange')]
# C: a robot marksman under a ragged hood, down on one knee
def headC(q): return rifle(q) + [(box(q, (13.5, 18.6, 0), (4.6, 2.5, 2.4), .8), 'gun'), (rod(q, (10, 19, 0), (6.5, 21, 0), 1.7, 2.2), 'gun'), (disc(q, (17, 14.6, 0), 1.4, 3.2, .4, 0), 'gun'), (ball(q, (20.4, 14.6, .6), 1.2), 'red'), (rod(q, (13, 21, 4), (19, 20.4, 3.4), 1.7, 1.4), 'steel')]
def baseC(q):
    hood = smin(egg(q, (10, 2.6, 0), (5.8, 5.8, 5.4)), egg(q, (6.6, 0, 0), (3, 2.2, 3)), 2); hood = cut(hood, egg(q, (14.2, 3.2, 3), (4, 3.5, 5)), .6); cloak = smin(egg(q, (9.5, 15.4, 0), (6.6, 6.8, 6)), rod(q, (8, 17, 0), (2.5, 22.5, 0), 4, 1.6), 3); cloak += .4 * sin(q[..., 0] * 1.5 + q[..., 1] * .4)
    return [(hood, 'cloth'), (cloak, 'cloth'), (egg(q, (12.2, 3.2, 0), (3.2, 3.2, 3.6)), 'ink'), (ball(q, (13.6, 3.2, 3.4), 1.5), 'red'), (mn(rod(q, (12, 18, 4), (18.5, 17.5, 4), 2.1, 1.8), rod(q, (18.5, 17.5, 4), (18.5, 22, 4), 1.7, 1.5)), 'steel'), (box(q, (19.8, 22.9, 4), (3, 1.1, 2), .4), 'steel'), (ball(q, (18.6, 17.3, 5.4), 1.4), 'orange'), (rod(q, (5.6, 8.2, 5), (13.4, 9.6, 5), 1.2), 'orange')]
# D: an armoured dome, with shutters that hold a long glass
def headD(q):
    s = np.abs(egg(q, P, (8.6, 8.6, 8.6)) + .9) - .9; s = np.where(np.abs(q[..., 1] - 18) < 2.6 + 0 * q[..., 0], np.maximum(s, -(q[..., 0] - 8) * -1), s); return rifle(q, 15) + [(cut(egg(q, P, (8.6, 8.6, 8.6)), box(q, (24, 18, 4), (8, 2.7, 9), .4), .3), 'steel'), (egg(q, (18, 18, 0), (7.4, 7, 7)), 'ink'), (mn(np.maximum(egg(q, P, (9.3, 9.3, 9.3)), np.abs(q[..., 0] - 14) - 1)), 'orange'), (egg(q, (21, 18, 6), (2.6, 2.1, 2)), 'red'), (mn(ball(q, (19, 12.6, 6.4), .8), ball(q, (19, 23.4, 6.4), .8)), 'ink')]
def baseD(q): return [(disc(q, (14, 19.4, 0), 6.4, 2.6, 1, 1), 'gun'), (disc(q, (14, 22.6, 0), 10.4, 1.4, .6, 1), 'steel'), (disc(q, (14, 20.9, 0), 8, .7, .3, 1), 'orange'), (mn(*[ball(q, (14 + k * 6, 22.5, 9.3 - abs(k) * 1.6), .8) for k in (-1, 0, 1)]), 'ink')]
KIT = dict(A=(headA, baseA), B=(headB, baseB), C=(headC, baseC), D=(headD, baseD)); RR = dict(steel=STL[:6], gun=GUN, cloth=CL, violet=VI, ivory=IV, red=RE, orange=ORA, ink=INK)
def job(a):
    k, i = a; h, b = KIT[k]
    if i == 13: return k, i, edge(tidy(render(lambda q: b(q - np.array([0, 4, 0.])), 28, 28, RR, depth=28)))
    t = (i - 6) * pi / 12; return k, i, edge(tidy(render(lambda q: h(turn(q, P, t)), 36, 36, RR, depth=36)))
if __name__ == '__main__':
    want = sys.argv[1] if len(sys.argv) > 1 else 'ABCD'
    with ProcessPoolExecutor(12) as e: out = list(e.map(job, [(k, i) for k in want for i in range(14)]))
    for k in want:
        im = Image.new('RGBA', (256, 72), (0, 0, 0, 0))
        for q, i, a in out:
            if q == k: im.paste(Image.fromarray(a), ((i % 7) * 36, (i // 7) * 36))
        a = np.array(im); on = a[..., 3] > 0; q = Image.fromarray(a[..., :3][on][None]).quantize(15, method=2, kmeans=3, dither=0).convert('RGB'); a[..., :3][on] = np.array(q)[0]; im = Image.fromarray(a); im.save(f"{os.environ.get('SP', D)}/sn_{k}.png")
