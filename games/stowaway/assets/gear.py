#!/usr/bin/env python3
"""Gadgets, the trader, cases, the vat, in letters, 16 x 16 cells with the foot on the bottom row: writes gear.png. Then mote bake. The colours are live.py's."""
import os, re
from PIL import Image
D = os.path.dirname(os.path.abspath(__file__)); exec(next(l for l in open(D + '/live.py') if l.startswith('P = dict')))
A = {}
A[0, 0] = '''
.lll.........
lwlllllllls..
lsssrRssssslT
lssdrrssssslT
.nsssssnnnn..
..nsln.......
..ssln.......
..ssn........'''
A[1, 0] = '''
..tTt........
.tTwTt.......
lltTtlllll.w.
lssttsssslsTw
lsssssssslsTw
.nnssnnnnn.w.
..nsln.......
..ssln.......
..ssn........'''
A[2, 0] = '''
.........w.w
........w.lw
.......ln..l
llllll.lwlll
lsyyssl.nlw.
lsooslln....
.nnssnn.....
..slsn......
..ssn.......'''
A[3, 0] = '''
.nlllllls..
.lwwwllssn.
.lllsssssn.
.nsssssnnn.
....cB.....
....cB.....
....CB.....
....cB.....
....cB.....
....CB.....
....bb.....'''
A[4, 0] = '''
..l......l..
.lwl.nn.lwl.
.lsslssslss.
.lrRslrsrRs.
.lrrssssrrs.
.lssllllsss.
.lsssnnssss.
.nssn..nssn.
..ss....ss..
.nOOn..nOOn.
..yy....yy..
..Y......Y..'''
A[5, 0] = '''
...TTTTT...
..T.....t..
.T.ww....t.
T.w.......t
T....yy...t
T...yOOy..t
T....yy...t
T.........t
.t.......t.
..t.....t..
...ttttt...'''
A[6, 0] = '''
RR....RR...
rRR...rRR..
rrR...rrR..
rrrRR.rrrRR
drrrr.drrrr
nnnnn.nnnnn
.lsl...lsl.
lsl...lsl..
.lsl...lsl.
wlls..wlls.'''
A[7, 0] = '''
..u.u.u....
.uUuUuUu...
.uUuUuUu.u.
.uuuuuuuuUu
.VuUUUUuuu.
.VuUwUwuu..
.VuuUUUuu..
..VuuuuV...
..lsssln...
..lllls....'''
A[8, 0] = '''
...oOOo...
..oOYYOo..
..oYnnYo..
..oOnnOo..
.ooOOOOoo.
oOooyyooOo
oo.oOOo.oo
r..oOOo..r
...oOOo...
...oooo...
...o..o...
..rr..rr..'''
A[9, 0] = '''
www....www
lls....lls
rRd....rRd
rRd....rRd
rRd....rRd
rRRd..rRRd
.rRRrrRRd.
..rRRRRd..
...dddd...'''
A[10, 0] = '''
.....yY..
....c....
..qqqq...
.qQQqqp..
qQwQqqqp.
qQQqqqqp.
qqqqqqpp.
.qqqqpp..
P.Pppp.P.
.P.P..P..'''
A[11, 0] = '''
.llllllll..
lnnnnnnnns.
lngggggTns.
lnggtgggns.
lngtTtggns.
lnggtgggns.
lngggggyns.
lnnnnnnnns.
lsrsusssss.
.ssssssss..'''
A[12, 0] = '''
....ss....
...s..s...
wwwwwwwwwl
wwrrwrrwwl
wrRrrrrrwl
wrrrrrrrwl
wwrrrrrwwl
wwwrrrwwwl
wwwwrwwwwl
llllllllls'''
PET = '''
.t......t.
.tt....tt.
..tTTTTt..
.tTTTTTTt.
.TnnTTnnT.
.TnwTTnwT.
.tTTQQTTt.
.tTTTTTTt.
..ttTTtt..
..G.GG.G..'''
A[13, 0] = PET; A[14, 0] = PET.replace('TnnTTnnT', 'TTTTTTTT').replace('TnwTTnwT', 'TnnTTnnT').replace('G.GG.G', '.GG.GG')
TR = '''
.....PPPP.......
....PqqqqP......
...PqPPPPqP.....
...PPnnnnPP.....
...PnynnynP.....
...PnnyynnP.....
...pPnnnnPp.....
..pPqPPPPqPp....
..PqqPyyPqqP.cC.
.pPqPPyyPPqPpc..
.pPPqPPPPqPPp...
.pPPqPPPPqPPp...
.pPPPqPPqPPPp...
..pPPPPPPPPp....
..pPPPPPPPPp....
..pppppppppp....'''
A[0, 1] = TR; A[1, 1] = TR.replace('nynnyn', 'nRnnRn').replace('nnyynn', 'nnRRnn').replace('qqP.cC.', 'qqPslll').replace('qPpc..', 'qPps..')
CASE = '''
.llllllllll.
lwllllllllls
lsssyyyysssn
lssyYyyyossn
lnnnyyyynnnn
lsssnyynsssn
lsssnnnnsssn
lssssssssssn
.nnnnnnnnnn.'''
A[2, 1] = CASE; A[3, 1] = CASE.translate(str.maketrans('yYolws', 'rRdqQP')).replace('n', 'p')
A[4, 1] = '''
..nssssssssssn..
..slllllllllls..
..sGGGGGGGGGGs..
..sGtTtgggtGGs..
..sGTwTggtTtGs..
..sGtTtttTwTGs..
..sGgttTttTtGs..
..sGggTwTgggGs..
..sGgttTtgggGs..
..sGGGGGGGGGGs..
..slllllllllls..
.nsssrRssyyssn..
.nsssddssyyssn..
nnsssssssssssnn.
nnnnnnnnnnnnnnn.'''
A[5, 1] = A[4, 1].replace('T', 'g').replace('t', 'g').replace('w', 'g').replace('G', 'g').replace('rR', 'nn')
A[6, 1] = '''
.TTTTt
TwwwwT
.TTTTt'''
A[7, 1] = '''
..w...
.TwT..
wwwwwT
.TwT..
..w...'''
A[8, 1] = '''
.w.w
w.lw
ln..
lwll
.nlw'''
A[9, 1] = '''
llllllllllll
wllllllllllw
.nssssssssn.
..n......n..
..s......s..
..n......n..'''

A[0, 2] = '''
.QQ.........
Q.qlllll..Q.
Qq.lsssslqQQ
.QQlssssslQ.
...nssnnn.Q.
...nsln.....
...ssln.....
...ssn......'''
A[1, 2] = '''
......lllllT
bBcllllsssss
BcCclsslllll
bBcnnnnsssss
.bb.nsl.....
....sn......'''
A[2, 2] = '''
....w..w....
..w.llll.w..
...lssssl...
.wlsslwsslw.
..lslwwlsl..
.wlslwlnslw.
..lsslnssl..
...lssssl...
..w.llll.w..
....w..w....'''
A[3, 2] = '''
...q.QQ.q...
..q.QWWQ.q..
.lllqWWqlll.
lssslqqlsssl
lsyslllsssTl
.nssssssssn.
..nnnnnnnn..
...nsln.....
...ssn......'''
A[4, 2] = '''
....YYYYY....
..OOrCCCrOO..
.OoorCCCrooO.
OoorcccccrooO
oorr.....rroo
rr.s.....s.rr
.s..s...s..s.
..s.s...s.s..
...ss...ss...
...ww...ww...'''
A[5, 2] = '''
.llll..llll.
..ww....ww..
...nllllln..
..lwllllssl.
..lsnnnnnsl.
..lsnRRwnsl.
..lsnrRRnsl.
..lssnnnssl.
...nsssssn..
....n..n....
....T..T....'''
A[6, 2] = '''
.oo....oo...
.OOo...OOo..
.OOo...OOo..
.OOooo.OOooo
.oooOOooooOO
.bbbbbbbbbbb
.w.w.w.w.w.w
.l.l.l.l.l.l'''
A[7, 2] = '''
....uu.uu...
...uUUuUUu..
...uUUUUUu..
..uu.uUu.uu.
.uUUu.V.uUUu
.uUUUuVuUUUu
..uUu.V.uUu.
...u..V..u..
......VV....
.......V....'''
A[8, 2] = '''
.......yY...
......b..Y..
.....nnn....
...nnssssn..
..nsslwlssn.
.nssllllsssn
.nssslllsssn
.nsssrRsssnn
.nssrRRrssnn
..nssrrssnn.
...nnnnnnn..'''
A[10, 2] = '''
....tTTTg....
....ttttg....
.Y..GtttG....
..y.GtttG....
....GttttG...
Yyy.GttttttG.
....GtttttttG
..y.wllllllln
.Y..nwwnnwwn.'''
A[9, 2] = '''
......Y.....
.....yYy....
..o..yYy..o.
..Oo.OyO.oO.
..OOooyooOO.
...OyOYOyO..
...oOyWyOo..
....oOyOo...
.....ooo....
....d.o.d...'''
A[0, 3] = '''
.yyyy.......
yO..Oy......
y....yYYYYYY
yO..Oy..y.yy
.yyyy...o.oo'''
A[1, 3] = '''
.yyyyyyyyyy.
yppppPPppppo
ypPPPqqPPPpo
yyyyyYYyyyyo
ypPPyknyPPpo
ypPPyknyPPpo
ypPPoyyoPPpo
yppppppppppo
.oooooooooo.'''
A[2, 3] = '''
...yyyy.....
..yTTTTy....
.yTWWttTy...
.yTWttGTy...
.yTttGGTy...
.yTtGGtTy...
..yTTTTyo...
...yyyy.Oo..
.........Oo.
..........Oo'''
A[3, 3] = '''
...ll..ss...
...lw..sl...
..nss.nss...
.nslwlssssn.
.slwrRRrssn.
.slrRYYRrsn.
.nsrYWWYrsn.
.nsrRYYRrnn.
..nsrRRrsn..
...nssssn...
....nssn....
.....nn.....'''
A[4, 3] = '''
....llwl....
..llwWWwll..
.lwWllllwsl.
.lwlTTTTlsl.
lwlTttttTlsl
lwTttkkttTsl
lwTtkkWkttsl
lslTtkkttTsl
.lslTttTTlsl
.sllsTTlssl.
..ssllllss..
....ssss....'''
A[5, 3] = '''
.....W......
....WYW.....
.YYYYyYYYY..
..YyWWWyY...
...YyWyY....
..YyY.YyY...
..Y.lw.Y....
....lw......
....lwll....
....lw......
....lwll....'''
A[6, 3] = '''
....yyyyyy....
..yyppppppyy..
.yppPPPPPPppy.
.ypPqqqqqqPpy.
ypPqQQQQQQqPpy
ypPqQWWWWQqPpy
ypPqQWWWWQqPpy
ypPqQWWWWQqPpy
ypPqQWWWWQqPpy
ypPqQQWWQQqPpy
ypPPqQQQQqPPpy
ypPPqqQQqqPPpy
yppPPqqqqPPppy
oyppPPPPPPppyo
oooyyyyyyyyooo'''
A[7, 3] = '''
.......yy.......
......yOOy......
..O...yooy...O..
..oO..OrrO..Oo..
.nnnnnnnnnnnnnn.
nsslllllllllsssn
.nssssssssssssn.
..nnsslwwlssnn..
....nslYYlsn....
....nslYYlsn....
...nssllllssn...
..nsssssssssss..
.nnnnnnnnnnnnnn.'''
A[11, 2] = '''
...nssl.....
...nsslY....
...nyyYn....
...nsssl....
...nssssl...
...nsssssl..
.nnnnnnnnnn.
.nssllllssn.
.nnnnnnnnnn.'''
A[12, 2] = '''
...drrR.....
...drrR..T..
...dwwW.....
...drrrR..T.
...drrrrR...
...ddrrrrR.T
..nnn..nnn..
..lwn.T.lwn.
..lwn..Tlwn.'''
A[13, 2] = '''
....cc....
...nccn...
...wllw...
...l..l...
..lqqqql..
.lqQQqqql.
lqQWQqqqql
lqqQqqQqql
lpqqqqqqpl
.lppppppl.
..nllllln.'''
A[14, 2] = '''
..........
nnnnnn.OY.
nssslnOYYY
nRsslnOYWY
nssslnOYYY
nnnnnn.OY.
..........
..........
..........'''
A[15, 2] = '''
..lll....qqq..
.lwwwl..qQQQq.
lw...wlqQ...Qq
l.....lq.....q
l.....lq.....q
lw...wlqQ...Qq
.lwwwl..qQQQq.
..lll....qqq..'''
A[8, 3] = '''
.RRRRRRRR.
RrWWWWrrrR
RrWkkWrrrR
RrWWWWryyR
RrrrrrrrrR
RwwwwwwwwR
.RRRRRRRR.'''
A[9, 3] = '''
nnnnnnnnnnnn
nsssssssssln
nskkkkkkkksn
nskTkTTkTksn
nskkkkkkkksn
nskTTkkTTksn
nskkkkkkkksn
nsssssssssln
nnnnnnnnnnnn
...nssssn...
..nssssssn..
.nlslslslsn.
.nnnnnnnnnn.'''
BG = '''
....yYYYy....
..yYYWYYYyo..
.yYYWYYYYYyo.
.yYYYYYYYYkYo
.oyyyyyyyyykO
..oo.oo.oo...'''
A[10, 3] = BG; A[11, 3] = BG.replace('..oo.oo.oo...', '.oo.oo.oo....')
A[15, 0] = '''
.ll.......B..
lwwl.....BB..
.ss.....BB...
.cC....lss...
.cC...lsn....
CcCCCCCCnnCC.
cccYYYYccccBB
cccYnnYccccBB
cccYYYYccccBB
BBBBBBBBBBBBb
.bBb....bBb..
.bBb....bBb..'''
A[10, 1] = '''
.......RRR.
......R...R
..........R
...RRR...R.
..R...RRR..
..R........
...RRR.....
......R....
.kk..R.....
kBCkR......
kBBk.......
kBBk.......
.kk........'''
A[11, 1] = '''
..wwT.....wwT..
..TTt.....TTt..
..llG.....llG..
..lsn.....lsn..
..lssn....lssn.
.wllsssl.wllssl
.nssssss.nsssss
WTTTTTTTTTTTTTW
.wTTtTTTtTTtTw.
..T.tT.T.tT.T..
....T....t.....'''
A[12, 1] = '''
....T...w......
...wt..T...T...
.y.y.y.w..w....
yOyOyOy..t.....
OoOoOoO.T......
OoooooOy.......
OooYYoOOo......
.oYWWYoOo......
.oYWWYoo.......
.ooYYoo........
.nnnnnn........
.nssssn........
.nnnnnn........'''
A[13, 1] = '''
.....yyy.....
......y......
...lllllll...
..lwwwwwwwl..
.lwwYYkYYwwl.
.lwYYYkYYYwn.
.lwYYYkYYYwn.
.lwkYYkrrYwn.
.lwYYYYYYYwn.
.lwwYYkYYwwn.
..nwwwwwwwn..
...nnnnnnn...
..nn.....nn..'''
A[14, 1] = '''
.....llll......
....lssssn.....
...lsTTTTsn....
bB.lTttttGn.ll.
.B.ltttttGnlwsl
.BBlttttGGnsssn
...ltttGGGn.nn.
...nsGGGGsn....
....nssssn.....
....yn..yn.....'''
A[15, 1] = '''
...........U...
..........UuU..
.........U.u.U.
...lll.....u...
.llwwwlll..u...
lssUuVssslT....
lssuVVsssst....
.nnssnnnnn.....
..nsln.........
..nsln.........
...ssn.........'''
A[12, 3] = '''
....RRRRRR....
..RRrrrrrrRR..
.Rrdd....ddrR.
.Rrd......drR.
RrYd......dYrR
Rrr........rrR
.RrY......Yrd.
.RrrR....Rrrd.
..drrYrrYrrd..
....ddyydd....
.....yOOy.....
.....OYOo.....
......oo......'''
A[13, 3] = '''
......U......
.....UuU.....
....UuuuU....
.....uVu.....
.CCCCCCCCCCC.
CccnlllllnccB
CccnlUUulnccB
CccnlUuVlnccB
CccnlllllnccB
.BBBBBBBBBBB.
.....uVu.....
....VuuuV....
.....VuV.....
......V......'''
A[14, 3] = '''
...lllllll...
..lwwllllsn..
...nssssnn...
...lYYYOol...
...lYWWYol...
...lWWWYOl...
...lWWWYOl...
...lYWWYol...
...lOYYOol...
...nnnnnnn...
..lwwllllsn..
..nsyksykyn..
...nnnnnnn...'''
im = Image.new('RGBA', (256, 64), (0, 0, 0, 0)); px = im.load()
for (cx, cy), g in A.items():
    R = g.strip('\n').split('\n'); w = max(map(len, R)); assert w <= 16 and len(R) <= 16, (cx, cy, w, len(R)); x0 = cx * 16 + (16 - w) // 2; y0 = cy * 16 + 16 - len(R)
    for j, r in enumerate(R):
        for i, c in enumerate(r):
            if c != '.': v = P[c]; px[x0 + i, y0 + j] = tuple(int(v[k:k + 2], 16) for k in (0, 2, 4)) + (255,)
im.save(D + '/gear.png')
