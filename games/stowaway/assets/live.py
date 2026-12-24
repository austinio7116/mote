#!/usr/bin/env python3
"""Everything that moves or goes off, in letters, 16 x 16 cells with the feet on the bottom row: writes live.png. Then mote bake."""
import os
from PIL import Image
P = dict(k='141428', n='2c3456', s='5c6c98', l='98acd8', w='e8f4ff', g='1c5c64', G='2c8c84', t='54d8b8', T='d0fff0', d='701c34', r='c83048', R='ff7090', o='e07828', O='ffa848', y='ffd860', Y='fff4c0', p='4c2468', P='743e88', q='b868c0', Q='f0a8e8', v='1c4a34', V='38803c', u='6cc050', U='c0f080', b='4c3430', B='8c5c3c', c='c08c58', C='ecc890', W='ffffff')
A = {}
A[0, 0] = '''
CCCCCCCCCCCC
CccccccccccB
CcBBBBBBBBcB
CcBcBBBBcBcB
CcBBcBBcBBcB
CcBBBccBBBcB
CcBBBccBBBcB
CcBBcBBcBBcB
CcBcBBBBcBcB
CcBBBBBBBBcB
CccccccccccB
BBBBBBBBBBBB'''
A[1, 0] = '''
wllllllllllw
lssssssssssn
lsnnnnnnnnsn
lsnoonnoonsn
lsnnoonnoosn
lsnnnoonnosn
lsooonooonsn
lsnooonooosn
lsnnnnnnnnsn
lsssssssssnn
lssssssssssn
nnnnnnnnnnnn'''
A[2, 0] = '''
..rRRRr..
.rRRRRrd.
.dddddddd
.rRRRrrd.
.yYyyyyo.
.kyykkyo.
.ykkyykk.
.yyyyyyo.
.rRRRrrd.
.dddddddd
.rRRrrrd.
..dddddd.'''
A[4, 0] = '''
wwwwwwwwwwww
w..W......tw
w.W......t.w
wW.........w
w..........w
w..........w
w.........Ww
w........W.w
w.......W..w
w.t........w
wt.........w
tttttttttttt'''
A[5, 0] = '''
llllllknllll
ssssnkkssssn
ssssskksssnn
nnsssnkkssnn
.nnsskknsnn.
..nnskk.nn..
...nnk...n..
....n.......'''
A[6, 0] = '''
nnss......
nssll.....
nslllls...
nsllrRlssk
nsllrdlssk
nsllllss..
nssll.....
nnss......'''
A[7, 0] = '''
nnnnnnnnnnnnnn
lllllllllllllw
lssssssssssssl
lsnnnnnnnnnnsl
lsnyynnnnyynsl
lsnkynnnnkynsl
lsnnnnnnnnnnsl
lsnnkkkkkknnsl
lssssssssssssl
yykkyykkyykkyy
ykkyykkyykkyyk
.lw.lw..lw.lw.
.l..l...l..l..'''
A[8, 0] = '''
nnnnnnnnnnnnnn
lllllllllllllw
lssssssssssssl
lsnrrnnnnrrnsl
lsnRYrnnrYRnsl
lsnrRrnnrRrnsl
lsnnnnnnnnnnsl
lsnkwkwwkwknsl
lssssssssssssl
yykkyykkyykkyy
ykkyykkyykkyyk
.lw.lw..lw.lw.
.l..l...l..l..'''
A[9, 0] = '''
.lwwwwwwwwl.
nsokokokoksn
nnnnnnnnnnnn'''
A[10, 0] = '''
...QQQQQQ...
.QQqqTTqqqQ.
QqqTqqqqqTqP
PqqqqqqqqqPP
.PPPPPPPPPP.
...pPuuPp...
...VuUuV....
..vVuUuVv...
.vVVVuVVVv..'''
A[11, 0] = '''
.QQQqTTqqQQ.
QqTqqqqqqTqP
PPPPPPPPPPPP
.vVuUUUuVvv.'''
A[12, 0] = '''
wllllllllllw
nwwwwwnsssnn
nsssssnwwwnn
nnnnnnnnnnnn'''
A[13, 0] = '''
wllllllllllw
nnsssnwwwwwn
nnwwwnsssssn
nnnnnnnnnnnn'''
A[14, 0] = '''
...qQQ...
..qQQWQ..
.PqqQQQq.
.PqtqqQq.
PqqTtqqqq
PqqtqqqTq
PPqqqqttq
pPPqqqqqP
.pPPqqPP.
g.pppppg.
GggGGggGG'''
A[15, 0] = '''
...qkQ...
..qQkWQ..
.PqqtkQq.
.PqtTtkq.
PqqTYTkqq
PqkkTtkTq
PPqqkkttq
pPPqqkqqP
.pPPqqPP.
g.pppppg.
GggGGggGG'''
A[0, 1] = '''
..........uu..
.........uUUu.
....vVVuuuYkU.
..vVVuuuuuukU.
.vVVVVuuuuuuu.
vVvvVVVuuUUUw.
vV.vVVVuVUU...
.VVvvvVV.VV...
.vVVu..Vu.Vu..'''
A[1, 1] = '''
..........uu..
..vVVuuuuuUUu.
.vVVVVuuuuYkU.
vVvvVVVuuuukU.
vVVVvvVuUUUUw.
.vVVuuVVuuVu..'''
A[2, 1] = '''
............uu.
......vVuuuUUUu
...vVVVuuuuYkU.
..vVVVVuuuuukU.
.vVVvVVuUUUUw..
vVv..vVu..Vu...
Vv..vV.....Vu..
u..vV..........
...u...........'''
A[3, 1] = '''
...QQ..QQ...
..QrrQQrrQ..
.QrdkddkdrQ.
.qRrddddrRq.
..qRRrrRRq..
...PqqqqP...
....VuV.....
...vVu......
....VuV.....
.v..vVu..v..
vVuvVuVvuVv.
.vVVvVVVVv..'''
A[4, 1] = '''
..QQQ..QQQ..
.QUUUQQUUUQ.
QrUYYUUYYUrQ
QRrUYYYYUrRQ
qRRrUUUUrRRq
.qRRRrrRRRq.
..PqqqqqqP..
...PVuuVP...
....vVu.....
.v..vVu..v..
vVuvVuVvuVv.
.vVVvVVVVv..'''
A[5, 1] = '''
Qq.........qQ
qqPq.....qPqq
.pPPqqQqqPPp.
...PqYqYqP...
...pqkqkqp...
....qRRRq....
.....w.w.....'''
A[6, 1] = '''
.....qQq.....
...PqYqYqP...
..PpqkqkqpP..
.qPPqRRRqPPq.
qqP..w.w..Pqq
Qq.........qQ'''
A[7, 1] = '''
....PpP....
...qPpPq...
..qqPpPqq..
..qPqpqPq..
..qPqqqPq..
..qpqQqpq..
...pkqkp...
....qqq....'''
A[8, 1] = '''
.......sss......
....ssllllss....
..sslwwlllllss..
.sllwllllslllsw.
.sllllssllllrRlw
nslllssllllsrklw
nsslllllllsssllw
.nssssssssssnss.
..PPq.PPq.PPq...
..pq...Pq..pP...
..P....PP...PP..'''
A[9, 1] = '''
.......sss......
....ssllllss....
..sslwwlllllss..
.sllwllllslllsw.
.sllllssllllrRlw
nslllssllllsrklw
nsslllllllsssllw
.nssssssssssnss.
..PPq.PPq.PPq...
...Pq.pq...Pq...
...PP.P....P....'''
A[10, 1] = '''
.y....y.....y...
......sss..y....
....ssllllss....
..sslwwlllllss..
.sllwllllslllss.
.sllllsslllkskl.
nslllsslllllkll.
nsslllllllkskss.
.nsssssssssnnn..
.PPqPPqqPPqPPq..'''
A[11, 1] = '''
................
......ssss......
...sslllllss....
.sslwwllllllss..
sllwllllslllllss
slllssllllllrRlw
nslllllllllsYklw
.nsssssssssssllw
..PPq.PPq.PPq.w.
.pq..Pq..pP.....'''
A[12, 1] = '''
.....ggG......
o...GGttGGg...
oO.GttttttGGg.
.OOtTttttTTkt.
oO.GTTTTTTTTw.
o...GTTTGw.w..
.....gG.......'''
A[13, 1] = '''
.....ggG......
.o..GGttGGg...
.OOGttttttGGg.
.oOtTttttTTkt.
.OOGTTTTTTTww.
.o..GTTTGr....
.....gG...ww..'''
A[14, 1] = '''
.uUu.
uUYUu
uUUuV
.uVV.'''
A[15, 1] = '''
rRYWW
.rRYW'''
A[0, 2] = '''
......u.....u...
.u...uU..u.uU...
.Uu..U..uU.U..u.
..Uu.U.uU.uU.uU.
u..U.uUu.uU.uU..
Uu.uU.Uu.U.uU..u
.Uu.U.uU.UuU..uU
..Uu.uuUuUU.uuU.
...uuVuUuVuuV...
....vVVuVVVv....
.....vVVVv......'''
A[1, 2] = '''
...Q......Q...
..QYQ....QYQ..
...Qu.....u...
....u....u....
..u.Vu..u..uu.
.uV..u.uV.uV..
..Vu.uVu.uV...
...VuVuVuV....
....vVVVv.....'''
A[2, 2] = '''
nnnnnnnnnnnn
nssssssssssn
nskkkkkkkksn
nsktttkkkksn
nskkkkkkkksn
nskttkttkksn
nskkkkkkkksn
nsktttttkksn
nssssssssssn
nsynnnnnrnsn
nnnnnnnnnnnn'''
A[3, 2] = '''
nnnnnnnnnnnn
nssssssssssn
nskkkkkkkksn
nskkkkrkkksn
nskkkrRrkksn
nskkkrRrkksn
nskkrrrrrksn
nskkkkkkkksn
nssssssssssn
nsnnyynnnnsn
nnnnnnnnnnnn'''
A[4, 2] = '''
....nnnnnnnn....
..nnkkkkkkkknn..
.nkkkssskkkkkkn.
.nkkssskkkksskn.
nkkkssskkkssskkn
nkkkksskksssskkn
nkkkkkssssskkkkn
nkkkkkkllkkkkkkn
nkkkkkkllkkkkkkn
nkkkksssssskkkkn
nkksssskksskkkkn
nkkssskkkssskkkn
.nksskkkkssskkn.
.nkkkkkkssskkkn.
..nnkkkkkkkknn..
....nnnnnnnn....'''
A[5, 2] = '''
....nnnnnnnn....
..nnkkkkkkkknn..
.nkkkkkkkssskkn.
.nksskkksssskkn.
nkkssskksssskkkn
nkkssssksskkkkkn
nkkksssssskkkkkn
nkkkkkkllkkkkkkn
nkkkkkkllkkkkkkn
nkkkkkssssssskkn
nkkkkksskssssskn
nkkkssskkkssskkn
.nkksssskkksskn.
.nkkssskkkkkkkn.
..nnkkkkkkkknn..
....nnnnnnnn....'''
A[6, 2] = '''
....llllll..
..llssssssll
..lssssssssn
.lsrRssrRsn.
.lsssnnsssn.
..nssssssn..
.y..nlln..s.
ssn.lss.nss.
.nssnnssnn..'''
A[8, 2] = '''
.nnssssssssssnn.
.nsllllllllllsn.
.nnnnnnnnnnnnnn.
..tGGGGGGGGGGt..
..tGgggggggGGt..
..tgggggggggTt..
..tggggQQgggTt..
..tgggQqqQggTt..
..tgggqkqkggTt..
..tggPqqqqggTt..
..tggPPqqPPgTt..
..tgPPqqqqPgTt..
..tgPgPqqPgPTt..
..tgggPgPqggGt..
..tggqgPggqgGt..
..tggggqgggGGt..
..tGgggggggGGt..
..tGGGGGGGGGGt..
.nnnnnnnnnnnnnn.
.nsllllllllllsn.
.nssysrssssttsn.
nnnnnnnnnnnnnnnn'''
# No creature may be green: the decks are full of plants, and a green one is lost in them. Its shape is drawn above in greens; these are the colours it gets.
WARM = eval(os.environ.get('SW_WARM', "dict(frog='doOY', slime='BoyW', glob='oOyY')"))
def warm(g, name): return g.translate(str.maketrans('vVuU', WARM[name]))
for c in (0, 1, 2): A[c, 1] = warm(A[c, 1], 'frog')
A[14, 1] = warm(A[14, 1], 'glob')
im = Image.new('RGBA', (256, 64), (0, 0, 0, 0)); px = im.load()
for (cx, cy), g in A.items():
    R = g.strip('\n').split('\n'); w = max(map(len, R)); tall = 32 if cy == 2 and len(R) > 16 else 16; assert w <= 16 and len(R) <= tall, (cx, cy, w, len(R)); x0 = cx * 16 + (0 if (cx, cy) == (6, 0) else (16 - w) // 2)
    if (cx, cy) in ((0, 0), (1, 0), (4, 0), (5, 0), (12, 0), (13, 0), (9, 0)): x0 = cx * 16
    y0 = cy * 16 + tall - len(R)
    if (cx, cy) in ((5, 0), (7, 0), (8, 0), (0, 0), (1, 0), (4, 0)): y0 = cy * 16
    for j, r in enumerate(R):
        for i, c in enumerate(r):
            if c != '.': v = P[c]; px[x0 + i, y0 + j] = tuple(int(v[k:k + 2], 16) for k in (0, 2, 4)) + (255,)
im.save(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'live.png'))
