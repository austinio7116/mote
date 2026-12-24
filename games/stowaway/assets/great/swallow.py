"""The Swallower: a head that opens like a trap round a small black hole of its own, and three lengths of armoured body."""
from make import *
SKIN = {'A': (['10141c', '2c3440', '5c6878', '98a4ac', 'd4d8d0', 'ffffff'], ['0c3c44', '18908c', '60f0d8', 'e0fff8']), 'B': (['04141c', '083440', '106068', '209c98', '68dcc0', 'e0fff0'], ['8c3010', 'e87820', 'ffc850', 'fff8d0']),
        'C': (['1c0810', '4c1018', '8c1c20', 'd03c28', 'f88048', 'ffd8a0'], ['204878', '40a0e0', '98e8ff', 'ffffff']), 'D': (['0c0c10', '1c2028', '343c48', '586470', '8c98a0', 'd0dce0'], ['a02c10', 'f07020', 'ffc040', 'fff4c0'])}
BONE = ['6c5048', 'b89470', 'f0dcb0', 'fffcf0']; FLE = ['2c0818', '701830', 'c03848', 'f08070']
def head(gape, shut=0):
    def f(q):
        hin = (19, 27, 0); u = turn(q, hin, -gape * .62); d = turn(q, hin, gape * .8)      # upper jaw goes up, lower jaw down
        sk = smin(egg(u, (24, 20, 0), (14, 9.5, 12)), egg(u, (43, 21.5, 0), (16, 5.6, 9)), 7); sk = smin(sk, rod(u, (52, 18, 5), (57, 20, 4), 3, 2), 3); brow = mn(rod(u, (22, 11.5, 8), (42, 16, 8), 3, 1.6), rod(u, (22, 11.5, -8), (42, 16, -8), 3, 1.6)); sk = cut(sk, box(u, (42, 31, 0), (26, 6, 20), 1), .8); sk = cut(sk, egg(u, (33, 19.5, 11), (5, 3.2, 5)), .8)
        neck = egg(q, (13, 25, 0), (13, 12, 13)); lj = smin(egg(d, (27, 32, 0), (13, 5.5, 9)), rod(d, (30, 33, 0), (53, 30.5, 0), 4.4, 2.6), 5); lj = cut(lj, box(d, (42, 25, 0), (26, 3.2, 20), 1), .8)
        plates = mn(*[np.maximum(egg(q if k < 2 else u, (6 + k * 7, 23 - k * 1.5, 0), (7.5, 14 - k * 1.4, 14.5 - k)), np.abs((q if k < 2 else u)[..., 0] - 3.5 - k * 7 + .16 * (q[..., 1] - 24)) - 2.9) for k in range(4)])
        T = []
        for k in range(7): x = 27 + k * 4.6; T.append(rod(u, (x, 25, 7.5 - k * .5), (x + 1, 25 + (7.5 if k in (1, 6) else 4.6), 8 - k * .5), 1.5, .25)); T.append(rod(d, (x + 2, 28.6, 6.6 - k * .5), (x + 3, 28.6 - (6.5 if k in (2, 5) else 4), 7 - k * .5), 1.4, .25))
        H = [rod(u, (20 - k * 6, 12 + k * 1.8, s * (3 + k)), (9 - k * 6.5, 2.5 + k * 3, s * (5 + k * 2)), 2.5, .4) for k in range(3) for s in (1, -1)]
        S = [(mn(sk, brow), 'skin'), (smin(neck, lj, 3), 'skin'), (plates - .5, 'plate'), (mn(*T), 'bone'), (mn(*H), 'bone'), (mn(*[rod(d, (24 - k * 5, 38, 4), (17 - k * 5, 44 - k, 6), 1.5, .3) for k in range(2)]), 'bone')]
        S.append((mn(*[ball(q, (4 + k * 6, 31.5 + k * .8, 12.2 - k * .4), 1.3) for k in range(3)]), 'lite')); S.append((mn(*[ball(u, (46 + k * 4, 17.6 + k * .7, 7.2 - k * .8), .9) for k in range(2)]), 'lite'))
        if shut: S.append((rod(u, (30, 19.5, 11), (36, 20.5, 10.6), 1), 'void'))
        else: S += [(egg(u, (33, 19.5, 9), (4.2, 2.9, 3)), 'lite'), (egg(u, (33.8, 19.5, 11.6), (.9, 2.6, 1)), 'void')]
        g = .5 + gape; S += [(egg(q, (24, 28, 0), (13, 3 + gape * 9, 7)), 'flesh')]
        if gape > .25: S += [(ring(q, (29, 28, 8), 5.6, 1.1), 'fire'), (ball(q, (29, 28, 8), 5), 'void')]
        return S
    return f
def seg(rx, ry, sp):
    def f(q):
        b = egg(q, (24, 20, 0), (rx, ry, ry)); P = [np.maximum(egg(q, (24, 19.4, 0), (rx + 1.4, ry + 1, ry + 1.2)), np.maximum(np.abs(q[..., 0] - 24 - k * rx * .56 + .22 * (q[..., 1] - 20)) - rx * .235, q[..., 1] - 22.5)) for k in (-1, 0, 1)]
        return [(b, 'skin'), (mn(*P), 'plate'), (mn(*[rod(q, (24 + k * rx * .56, 20 - ry * .8, 0), (24 + k * rx * .56 - 5, 20 - ry - sp + abs(k), 0), 2.3, .35) for k in (-1, 0, 1)]), 'bone'), (mn(*[ball(q, (24 + k * rx * .56, 25 - (abs(k) > 0) * .3, ry * .86), 1.25) for k in (-1, 0, 1)]), 'lite')]
    return f
def tail(q): return [(rod(q, (44, 20, 0), (16, 20, 0), 6, 1.8), 'skin'), (mn(*[np.maximum(rod(q, (45, 19.5, 0), (20, 19.6, 0), 7, 2.6), np.abs(q[..., 0] - 40 + k * 7) - 2.6) for k in range(3)]), 'plate'), (mn(rod(q, (20, 19, 0), (3, 6, 0), 2.2, .4), rod(q, (20, 21, 0), (3, 34, 0), 2.2, .4), rod(q, (18, 20, 0), (0, 20, 0), 1.8, .4), rod(q, (30, 15, 0), (22, 8, 0), 1.6, .3)), 'bone')]
CELLS = [('HEAD', head(.06), 64, 48), ('GAPE', head(.62), 64, 48), ('STUCK', head(.13, 1), 64, 48), ('BODY', seg(16, 11.5, 5), 48, 40), ('THIN', seg(12.5, 8, 4), 48, 40), ('TAIL', tail, 48, 40)]
def ramps(k): s, l = SKIN[k]; return dict(skin=s[:-1], plate=s[1:], bone=BONE, lite=l, flesh=FLE, void=['08060c'], fire=['e87820', 'ffc850', 'fff8d0'])
def one_(a): k, i = a; nm, f, w, h = CELLS[i]; R = ramps(k); return k, i, near(edge(tidy(render(f, w, h, R, depth=40))), R)
if __name__ == '__main__':
    want = sys.argv[1] if len(sys.argv) > 1 else 'ABCD'
    with ProcessPoolExecutor(12) as e: out = list(e.map(one_, [(k, i) for k in want for i in range(6)]))
    AT = [(0, 0), (64, 0), (0, 48), (64, 48), (0, 96), (48, 96)]
    for k in want:
        im = Image.new('RGBA', (128, 136), (0, 0, 0, 0))
        for q, i, a in out:
            if q == k: im.paste(Image.fromarray(a), AT[i])
        im.save(f"{os.environ.get('SP', D)}/sw_{k}.png")
