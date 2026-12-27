#!/usr/bin/env python3
"""What stands on the backs, and the hooks: pixel art, every square placed by hand. props.png (3 a giant, 18 x 22), soft.png (2 a giant, 16 x 16), hook.png (iron, gold). python3 assets/pixels.py, then `mote bake`.
1 to 5 is dark to light of the thing's own colour; k is the outline."""
import numpy as np
from PIL import Image
from people import C, HERE, finish
import os
from paint import few
R = lambda t: t.strip('\n').split('\n')
CORAL = R("""
......kk..........
.....k45k...kk....
.....k43k..k45k...
..kk.k43k..k43k...
.k45kk43k..k43kkk.
.k43kk43kk.k43k45k
.k43kk4334kk43k43k
.k432kk43343k2k43k
..k433k43342kkk43k
...k4333433k.k433k
....kk343342kk332k
..kk..k3433k433kk.
.k45k.k3433332k...
.k433kk343332k....
..k4333343322k....
...kk33333322k....
.....k333322k.....
.....k33322k......
....k2332221k.....
...k222211111k....
....kkkkkkkkk.....""")
FAN = R("""
......kkkkkk......
....kk454454kk....
...k4535435354k...
..k453543453454k..
.k45345344353543k.
.k43534534354343k.
k4535345345343534k
k4353435354353433k
k4335343543534332k
k4343534543543432k
.k43353445343432k.
.k34335345433423k.
..k343344433432k..
...k3343343332k...
....k33343322k....
.....kk332kkk.....
.......k32k.......
.......k32k.......
......kk32kk......
.....k222111k.....
.....kkkkkkkk.....""")
TREE = R("""
......kkkkk.......
....kk45544kk.....
...k4555444433k...
..k455444443332k..
..k454443k44332k..
.kk44443k45443k2k.
k45k333k4554332k2k
k4543kk45544332k2k
k45443445443322k2k
k44433k443332kk22k
k34332kk3322k3322k
.k3322kk222k3222k.
..k222kkkkkk222k..
...kkkktTskkkkk...
......kkTtk.......
.......ktsk.......
.......kTsk.......
......kkTtkk......
....kkkTttskkk....
...kggGgggGggk....
....kkkkkkkkk.....""")
ROCK = R("""
.......kkkk.......
......kSSS5k......
.....kSSS55sk.....
....kSS5SSs4sk....
....kSs44s4s3k....
...kSs4k443332k...
...k44kk3433k2k...
..k444k34433k22k..
..k4433444332221k.
.k44334444332k21k.
.k4334443333kk21k.
.k43344k3332k221k.
k44334kk333k2221k.
k4333433332k22211k
k4334433322222211k
k3334333322k22111k
k3333k3222kk21111k
k233kk222222g1111k
kgGg22222gGggg11gk
.kgggkkkkkgggkkgk.
..kkk....kkkk.kk..""")
ROCKS = R("""
.....kkk..........
....kSS5k.........
...kSS5s3k..kk....
..kSs44332kkS5k...
..k544k332kSs43k..
.k4443k32kS54433k.
.k4433332k544332k.
.k443k332k44k332k.
k4433k322k43k3321k
k4333322k443332k1k
k3334322k43333221k
k333k322k33332211k
k33kk222k33k22111k
k2332222kk2k22111k
kgG22221111211gGgk
.kgggkkkkkkkkkgggk
..kkk.........kkk.""")
CRYSTAL = R("""
........kk........
.......k54k.......
......k5543k......
......k5542k......
......k5542k.kk...
......k5542kk54k..
..kk..k5542k5543k.
.k54k.k5542k5542k.
k5543kk5542k5542k.
k5542kk5542k5542k.
k5542kk5442k5542k.
k5542kk5442k5442k.
k5442kk5442k5442k.
k5442kk4442k4442k.
k4442kk4432k4432k.
k44332k4432k4432k.
k43332k4332k4332k.
k433321k332k3321k.
.k33211k321k321k..
.k222111111111k...
..kkkkkkkkkkkk....""")
ANEMONE = R("""
...kk....kk...kk..
..kaAk..kaAk.kaAk.
..kaak..kaak.kaak.
.kk.k4k..k4k..k4k.
kaAkk43k.k43k.k43k
kaak.k43kk43kk43k.
.k4k.k433k43kk43k.
.k43kkk43k43k43k..
..k43kk433k3k43k..
..k433k443k3433k..
...k43344344433k..
....kk4434443kk...
.....k443443k.....
.....k443433k.....
....kk333322kk....
...k5444443322k...
...k4444433322k...
..k544444333222k..
..k444443332221k..
..k333332222111k..
...kkkkkkkkkkkk...""")
TUBES = R("""
......kkkkk.......
.....k45543k......
.....k4kkk2k......
.....k5kek3k......
.....k44333k......
....k54k3322k.....
.kkkk543k322k.....
k4543k43k322kkkk..
k4kk2k4333k2k453k.
k5e43k433k22k4kk2k
k44k3k4333k2k5e32k
k543kk43k322k4k32k
k44k3k4333k2k4332k
k4332k433k22k4k22k
k4k22k433322k3322k
k4332k43k322k3222k
k3322k333222k2211k
k222111222111k111k
.kkkkkkkkkkkkkkkk.""")
BARREL = R("""
....kkkkkkkkkk....
..kk5544444433kk..
.k54433333333322k.
.kk443333333322kk.
.k3kkkkkkkkkkkk2k.
.k5443k443k332k2k.
.k5443k443k332k2k.
kIIIIIIIiiiiiijjjk
kiiiiiiiijjjjjjjjk
k55443k443k332k22k
k54443k443k332k22k
k54443k443k332k21k
k54433k433k322k21k
k54433k433k322k21k
kIIIIIIIiiiiiijjjk
kiiiiiiiijjjjjjjjk
.k4433k433k322k1k.
.k4433k333k322k1k.
..kkkkkkkkkkkkkk..""")
SPIRE = R("""
........kk........
.......k5k........
.......k43k.......
......k543k.......
......k4332k......
......kk333k......
.....k54kk22k.....
.....k5443kkk.....
.....k44332k......
....kkk33322k.....
....k554kk22k.....
....k54443kkkk....
...k5yyy33322k....
...k4yYy33322k....
...k4yyykk222k....
...k554443kkkk....
..k5544433322k....
..k5443kkk3322k...
..kkk3kYYk3322k...
..k54kkYekkk22k...
..k443kYek33221k..
...kkkkkkkkkkkk...""")
HUT = R("""
........kk........
.......k54k.......
....kkkk54kkkk....
..kk5554444433kk..
.k555444444433332k
k5554444yy4433332k
k5444444yY4433322k
k44kkkkkkkkkkkk32k
kkkWWWWWWWWWwwkkk.
..kWyyWWkkkkwwk...
..kWyYWkttsskwk...
..kWWWWkttEskwk...
..kwwwwkttsskwk...
.kkkkkkkkkkkkkkk..
kggGgggggGggggGgk.
.kkkkkkkkkkkkkkk..""")
LAMP = R("""
..kk..........kk..
..kWk........kWk..
...kWk......kWk...
...kWWk.kk.kWWk...
....kWkkttkkWwk...
....kWwktskkWwk...
....kWwkkkkkkWwk..
...kWwkIIIIIjkWwk.
...kWwkkkkkkkkWwk.
...kWwkeYYYyekWwk.
...kWwkyYYYYykWwk.
...kWwkyYYYYykWwk.
...kWwkeYYYyekWwk.
..kWWwkkkkkkkkWwk.
..kWwwkIIIIIjkWwwk
..kWwwkkkkkkkkWwwk
..kWwk........kWwk
.kWWwk.......kWWwk
.kWwwk.......kWwwk
kgGgggk.....kgGggk
.kkkkk.......kkkk.""")
HOOK = R("""
.....kkkkk........
....k55443k.......
...k54kkk32k......
...k4k...k3k......
...k4k...k2k......
...k53kkk32k......
....k43322k.......
..kkkk432kkkk.....
.kIIIIIIiiijjk....
..kkkk43kkkkk.....
....k543k.....k...
....k543k....k5k..
....k543k...k554k.
....k543k..k5443k.
....k543k...kk43k.
....k543k....k43k.
....k5443k..k443k.
....kk4443kk4433k.
.....k34444433kk..
......k333322k....
.......kkkkkk.....""")[::-1]      # upside down: the rope pulls from below, so the bend goes over the top
PATCH = R("""
...1111..1111...
.11222211222211.
.12232222232221.
1223432223432221
1222322222322221
1222222322222321
.12222343222343.
.12222232222232.
1223222222322221
1234322223432221
1223222222322221
1222223222222221
.12223432232221.
.12222322343221.
..112222222211..
....11111111....""")
ANY = dict(k='1c1226', t='9c6038', T='c88c50', s='643828', g='3c7c48', G='80c868', y='ffb030', Y='fff4a8', e='d87020', E='ffd860', W='fff6e4', w='c4b8d0', I='c0d0e4', i='7c8cac', j='4c5878', S='ffffff')
def art(g, ramp, w=18, h=22, flip=0, done=True, **more):
    P = {**ANY, **{str(i + 1): c for i, c in enumerate(ramp.split())}, **more}; a = np.zeros((h, w, 4), np.uint8); y0 = h - len(g)
    for y, r in enumerate(g):
        assert len(r) == w, (len(r), r)
        for x, c in enumerate(r[::-1] if flip else r):
            if c != '.': a[y0 + y, x] = C(P[c]) + (255,)
    return finish(a) if done else a
CRATE = R("""
..................
..................
.kkkkkkkkkkkkkkkk.
k5555555555555554k
k5444444444444443k
kkkkkkkkkkkkkkkkkk
k54k332332332k443k
k54kk32332332k443k
k54k4k3233k4k3443k
k54k34k23k43k2443k
k54k334kk433k2443k
k54k2334433kk3443k
k54k3334433k33443k
k54k334kk433k2443k
k54k34k33k43k2443k
k54k4k3233k4k3443k
k54kk32332332k443k
kkkkkkkkkkkkkkkkkk
k5444444444444432k
k4333333333333322k
.kkkkkkkkkkkkkkkk.""")
CASK = R("""
....kkkkkkkkkk....
..kk3333333333kk..
.k322222222222223k
.k322111111111223k
.kk3322222222233kk
.k5kkkkkkkkkkkk32k
k55443k4433k33322k
kSSSSSkSSSSkSssssk
kkkkkkkkkkkkkkkkkk
k554433k443k33221k
k554433k443k33221k
k554433k443k33221k
k554433k443k33221k
k554433k443k33221k
k554433k443k33221k
kSSSSSSkSSSkSssssk
kkkkkkkkkkkkkkkkkk
.k55443k443k3322k.
.k55443k443k3322k.
..kk44433332222k..
....kkkkkkkkkkk...""")
GUN = R("""
..................
..................
..................
..................
...........kkkkk..
........kkk54443k.
.....kkk5554443kkk
...kk555554443k11k
..k55544444333k11k
.kk5444443333kk11k
k5k44443333322kkkk
k4k443333222kk....
kk.k3322kkkkbbk...
....kkkkBBBBBbbk..
..kBBBBBBBBBBbbbk.
..kBbkkkBBBkkkbbk.
..kbkSsskbkSsskbk.
...kksddskksddskk.
...kksddskksddskk.
....kkssk..kssk...
......kk....kk....""")
ICE, DEEP = '34507c 5c84b0 88b4d8 b8e0f4 f0fcff', '10486c 1c7c9c 38b0bc 7ce4d8 dcfff4'; STONE = '383850 54566c 787a8c a0a2ac c8ccd0'
PROPS = [[art(CORAL, '681c40 982c54 cc486c f47c8c ffc0b0'), art(CORAL, '683010 98501c cc7c2c f0ac48 ffe090', flip=1), art(FAN, '3c1c6c 5c3098 8450c4 ac7ce8 dcb8ff')],
         [art(TREE, '6c2018 a03c1c d4642c f49840 ffd078'), art(TREE, '64400c 987018 ccA028 f0cc48 fff498', flip=1), art(TREE, '5c1430 902438 c84044 f07458 ffb888')],
         [art(ROCK, STONE, s='c4d8f0'), art(ROCKS, STONE, s='c4d8f0'), art(CRYSTAL, ICE)],
         [art(ANEMONE, '241c68 3c349c 6058cc 9088f0 c8c4ff', a='38c0d0', A='c0fff0'), art(ANEMONE, '501458 84288c b84cb4 e480d4 ffc0f0', flip=1, a='f0a040', A='fff0a0'), art(CRYSTAL, DEEP, flip=1)],
         [art(TUBES, '483c54 6c5c70 988894 c4b4b4 f0e4d8'), art(TUBES, '58302c 845040 b47c5c dcac80 ffdcb0', flip=1), art(BARREL, '4c2420 6c3828 98583c c08050 e4b078')],
         [art(SPIRE, '782c50 a44468 d06c84 f0a0a0 ffd8c8'), art(HUT, '64201c 943028 c84c30 f07c44 ffbc78'), art(LAMP, STONE)],
         [art(CRATE, '54301c 80502c b07840 d8a058 f8d090'), art(CASK, '4c2420 6c3828 98583c c08050 e4b078', S='c0c8dc', s='7880a0'), art(GUN, '101428 283050 485880 7c90b8 c8d8f0', B='b07840', b='70442c', S='c0c8dc', s='7880a0', d='404868')]]
def moss(c0, c1, c2, flip, bloom):                                           # a rounded patch with tufts standing in it, some in flower
    m = lambda a, b, k: ''.join('%02x' % int(p * (1 - k) + q * k) for p, q in zip(C(a), C(b))); g = [list(r.replace('3', '2').replace('4', '2')) for r in PATCH]
    for n, (x, y) in enumerate(((3, 3), (10, 2), (6, 7), (12, 7), (3, 11), (9, 12))):
        for u, v, c in ((-1, 0, '4'), (1, -1, '4'), (-1, 1, '3'), (0, 1, '4'), (1, 0, '3'), (1, 1, '3'), (-1, 2, '1'), (0, 2, '1'), (1, 2, '1')): g[y + v][x + u] = c
        if bloom and n % 2: g[y - 1][x] = g[y][x - 1] = g[y][x + 1] = g[y + 1][x] = 'F'; g[y][x] = 'y'
    return art([''.join(r) for r in g], ' '.join((c0, m(c0, c1, .5), c1, c2)), 16, 16, flip, False, F=bloom or c2)
SOFT = [('1c5a48', '4cb068', 'a8f088', 0), ('4c3018', '98702c', 'e0b050', 'ffd8f0'), ('3c5a38', '80a850', 'd8f090', 0), ('1c587c', '38a8b8', 'b0fff0', 0), ('1c5a50', '3ca088', '98f0c8', 0), ('1c6a48', '50b070', 'b8f0a0', 'fff0a0')]
def net(flip):                                                                # a fishing net on the deck: it holds feet as moss does
    g = [['.'] * 16 for _ in range(16)]
    for y in range(1, 15):
        for x in range(1, 15):
            if abs(x - 7.5) + abs(y - 7.5) > 11: continue
            if (x + y) % 4 == 0 or (x - y) % 4 == 0: g[y][x] = 'N' if (x + y) % 8 < 5 else 'n'
            elif (x + y) % 4 == 1 and (x - y) % 4 != 3: g[y][x] = 'm'
    for x, y in ((2, 4), (12, 2), (4, 13), (13, 11)): g[y][x] = g[y][x + 1] = 'F'; g[y + 1][x] = g[y + 1][x + 1] = 'f'
    return art([''.join(r) for r in g], '1c5a50 1c5a50 1c5a50 1c5a50 1c5a50', 16, 16, flip, False, N='fff0c0', n='c8b080', m='584038', F='ff7050', f='b03840')
def put(rows, n): a = np.vstack([np.hstack(r) for r in rows]); a[..., :3] = few(a[..., :3], a[..., 3] > 0, 240); Image.fromarray(a, 'RGBA').save(os.path.join(HERE, n + '.png')); print(n, a.shape, len(np.unique(a.reshape(-1, 4), axis=0)))
if __name__ == '__main__':
    put(PROPS, 'props'); put([[moss(a, b, c, 0, 0), moss(a, b, c, 1, f)] for a, b, c, f in SOFT] + [[net(0), net(1)]], 'soft')
    put([[art(HOOK, '34385c 585e88 8890b4 c0c8dc ffffff', I='c87850', i='94502c', j='602c20'), art(HOOK, '6c3410 a86018 e09c2c ffd45c fffcc0', I='c87850', i='94502c', j='602c20')]], 'hook')
