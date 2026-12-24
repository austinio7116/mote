#!/usr/bin/env python3
"""The second lot of creatures, in letters, 16 x 16 cells with the feet on the bottom row: writes foes.png. Then mote bake. The colours are live.py's."""
import os
from PIL import Image
D = os.path.dirname(os.path.abspath(__file__)); exec(next(l for l in open(D + '/live.py') if l.startswith('P = dict'))); exec(next(l for l in open(D + '/live.py') if l.startswith('WARM')))
A = {}
A[0, 0] = '''
....Q..Q....
.Q..qQ.qQ.Q.
.qQPqqPqqPqQ
.PqqQqqQqqqP
pPqwwqqqwwqP
pPqkwqqqwkqP
.pPPqqqqqPPp
.o.o.oo.o.o.
o..o.oo.o..o'''
A[1, 0] = '''
..Q..Q..Q...
.qQ.qQ.qQ.Q.
.PqPqqPqqPqQ
pPqqQqqQqqqP
pPqwwqqqwwqP
pPqkwqqqwkqP
.pPPqqqqqPPp
..oo.oo.oo..
..oo.oo.oo..'''
A[8, 0] = '''
......Y.....
.....y......
....rrRR....
..rrRRRWRr..
.drRrrrRRRr.
.drrkrrkrrr.
.drrwrrwrrr.
.ddrrrrrrrd.
..ddrrrrdd..
..oo....oo..
.Oo......Oo.'''
A[9, 0] = '''
.....Y......
......y.....
....rrRR....
..rrRRRWRr..
.drRrrrRRRr.
.drrkrrkrrr.
.drrwrrwrrr.
.ddrrrrrrrd.
..ddrrrrdd..
...oo..oo...
....OooO....'''
A[10, 0] = '''
....Y..Y....
.Y..yOOy..Y.
...YYYYYY...
..OYWWWWYO..
.oOYWWWWWYO.
.oOkkWWkkYO.
.oOOkYYkOYO.
.ooOOOOOOOo.
..ooOkkOoo..
..oo....oo..
.Oo......Oo.'''
A[11, 0] = '''
..C.......C.
..cC.....Cc.
..cCCCCCCCc.
..CkyyCyykC.
.CCyykCkyyCC
..CCCCkCCCC.
...ccWWWcc..
.bbsssssss..
bBBbssssss..
bBCBb.cc.c..
.bbb.cc..cc.'''
A[12, 0] = '''
..C.......C.
..cC.....Cc.
..cCCCCCCCc.
..CkyyCyykC.
.CCyykCkyyCC
..CCCCkCCCC.
...ccWWWcc..
.bbsssssss..
bBBbssssss..
bBCBb.ccc...
.bbb...cc...'''
A[13, 0] = '''
..C.......C.
..cC.....Cc.
..cCCCCCCCc.
..CCCCCCCCC.
.CCkkkCkkkCC
..CCCCkCCCC.
...ccccccc..
..sssssssbb.
..ssssssbBBb
..cc.cc.bCBb
..cc.cc..bb.'''
A[14, 0] = '''
...llllll...
..lwwllllss.
..lssssssnl.
..lsRrssRrnT
..lssssssntT
...nssssn.tw
.lllnnnnlltw
lsslllllsstw
.nslsssllntT
..nssssssntT
..sn...sn..T
.lln...lln..'''
A[15, 0] = '''
...llllll...
..lwwllllss.
..lssssssnl.
..lsRrssRrnT
..lssssssntT
...nssssn.tw
.lllnnnnlltw
lsslllllsstw
.nslsssllntT
..nssssssntT
...snn.sn..T
..lln.lln...'''
A[14, 1] = '''
....y....Y..
..Y..llll...
...llwllss..
..lwsssssnl.
..lskkskksn.
..lssssssn..
...nssssn...
.lllnnnnll..
lsslllllsstT
.nslsssln.tw
..nsssssntww
..lln.llnttT'''
A[0, 1] = '''
....PqqqP...
..PqqQQQqqP.
.PqQQWQQQqqP
.PqQQQQQQqqP
.PqqkqqkqqqP
..PqqqqqqqP.
...q.q.q.q..
...P.q.P.q..
..P..P..P.q.
..P.P...P.P.
.....P.P....'''
A[1, 1] = '''
.y..TtttT..y
..TtTWWWTtT.
.TtWWWWWWTtT
YTtWWWWWWTtT
.TttkTTkTttT
..TtttttttT.
.y.t.T.t.T.y
...T.t.T.t..
..y..T..T.t.
..t.T.y.T.T.
.....t.y....'''
A[2, 1] = '''
.....O......
....Oy.O....
...OyyO.....
..OyYYyO.o..
..oyYWYyO...
.oyYWWWYyO..
.oykWWkWyO..
.oyYWWWYyo..
.oOyYYYyOo..
..ooOyOoo...
...o.o.o....'''
A[3, 1] = '''
...o.o.o....
..ooOyOoo...
.oOyYYYyOo..
.oyYWWWYyo..
.oykWWkWyO..
.oyYWWWYyO..
..oyYWYyO...
..OyYYyO.o..
...OyyO.....
....Oy.O....
.....O......'''
A[4, 1] = '''
.....VVV......
...VVuuuuVV...
..VuuUUuuuuV..
.VuUWUuuuuuuV.
.VuUUuuuuuuuV.
VuuukkuuukkuuV
VuuukWuuukWuuV
VuuuuuuuuuuuuV
VvuuuukkkuuuvV
vVvuuuuuuuuvVv
.vvVVVVVVVVvv.'''
A[5, 1] = '''
....VVVVVV....
..VVuuuuuuVV..
.VuuUWUuuuuuV.
VuuukkuuukkuuV
VuuukWuuukWuuV
VvuuuukkkuuuvV
vVVuuuuuuuuVVv
.vvVVVVVVVVvv.'''
A[6, 1] = '''
...VVVV...
.VVuUUuVV.
.VuUWuuuV.
VuukuukuuV
VuukuukuuV
vVuuuuuuVv
.vvVVVVvv.'''
A[7, 1] = '''
..VVVVVV..
VVuUWuuuVV
VuukuukuuV
vVuuuuuuVv
.vvVVVVvv.'''
A[8, 1] = '''
....wwwww...
..wwTTTTTww.
.wTTTTTTTTTw
.wTkkTTTkkTw
.wTkRTTTRkTw
.wTTTTTTTTTw
wwTkkkkkkkTw
wTTkwkwkwkTw
.wTTkkkkkTTw
..wTTTTTTTw.
.wTlTTlTTlw.
..w.ww.ww.w.
.....w....w.'''
A[9, 1] = '''
....lllll...
..llssssslll
.lsssssssssl
.lsssssssssl
.lCCCsssCCCl
.CcccCsCcccC
.CcCcCsCcCcC
lCccCcCcCccC
lsCCCsssCCCl
.lsssssssssl
.lslsslsslsl
..l.ll.ll.l.
.....l....l.'''
A[10, 1] = '''
....rRRRr...
..rRRWWRRRr.
.rRWWRRRRWRr
.dRRRRRRRRRd
.dddCCCCCddd
....CkCkC...
....CCCCC...
...cCkkkCc..
...cCCCCCc..'''
A[11, 1] = '''
...rRRRRRr..
.rRRWWRRRRRr
rRRWWWRRRWWR
rRRRWRRRRWWR
dRRRRRRRRRRd
dddCCCCCCddd
...CkCCkC...
..cCCkkCCc..
..cCCCCCCc..'''
A[12, 1] = '''
.....nn.....
...nssssn...
..nslwlssn..
.nslwllsssn.
.nyyyyyyyyn.
nsssnrrnsssn
nslnrRYrnssn
nsnnrRRrnnsn
.nssnrrnssn.
..nnssssnn..
...yn..ny...
...yn..ny...
...yy..yy...
....y..y....'''
A[13, 1] = '''
.....nn.....
...nssssn...
..nslwlssn..
.nslwllsssn.
.nyyyyyyyyn.
nsssnrrnsssn
nslnrRYrnssn
nsnnrRRrnnsn
.nssnrrnssn.
..nnssssnn..
..yn....ny..
.yn......ny.
.yy......yy.
..y......y..'''
A[15, 1] = '''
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
A[0, 2] = '''
.nnnnnnnnnnnnn.
nssssssssssssln
nslllllyyllllsn
nssssssyYsssssn
nnnnnnnyynnnnnn
nssssssyyssssln
nsssssssssssssn
nsssssssssssssn
nnnnnnnnnnnnnnn'''
A[1, 2] = '''
.nnnnnnnnnnnnn.
nssRRssssRRssln
nslRYlyylRYllsn
nssssssyYsssssn
nWnWnWnWnWnWnWn
ddWdddddddWdddd
.drrRRRRRRrrrd.
.ddrRRRRRRrrdd.
nWnWnWnWnWnWnWn
nssssssssssssln
nsssssssssssssn
nsssssssssssssn
nnnnnnnnnnnnnnn'''
A[2, 2] = '''
..nn......nn..
.nssn....nssn.
.nssnnnnnnssn.
.nyoyoyoyoyon.
nsssllllllsssn
nsslllwwlllssn
nssnnnnnnnnssn
nsnrRRrrRRrnsn
nssnnnnnnnnssn
.nsssssssssn..
...nnssnn.....
....nssn......
....nlln......
.....TW.......'''
A[3, 2] = '''
nnnnnnnnnnnnnn
.pPPqPPqPPPqp.
.pPqQqPPqQqPp.
pPPqqPPPPqqPPp
pPqPPPPPPPPqPp
pPPPddddddPPPp
.pPdrRRRRrdPp.
.pWdrRddRrdWp.
..pWdWddWdWp..
....d.WW.d....'''
A[4, 2] = '''
....ooOO....
...oOOYYOo..
..oOYYYYYOo.
..oWkOOWkOo.
..oOOOOOOOo.
..WdWdWdWdW.
..dddrrdddd.
..WdWdWdWdW.
..oOOOOOOOo.
...coOOOOo..
..oOOYYYOOo.
...cooooooc.
..oOOYYYOOo.
...cooooooc.
..oOOYYYOOo.'''
A[5, 2] = '''
l.l
.y.
oko'''
A[6, 2] = '''
.....wllw.....
...nnslllnn...
..nsssllllsn..
.nssrRRRRrssn.
nssssrYYrssssn
nnssssssssssnn
.nyoyoyoyoyon.
..nnnnnnnnnn..
...ns....sn...
...ns....sn...'''
A[8, 2] = '''
.nllllllllllllll
.lssssssssssssss
.nyynnyynnyynnyy
..nnnnnnnnnnnnnn'''
A[9, 2] = '''
lllllllllllllln.
ssssssssssssssl.
nnyynnyynnyynnn.
nnnnnnnnnnnnnn..'''
for c in (4, 5, 6, 7): A[c, 1] = A[c, 1].translate(str.maketrans('vVuU', WARM['slime']))      # not green: see live.py
im = Image.new('RGBA', (256, 48), (0, 0, 0, 0))
for (cx, cy), g in A.items():
    R = g.strip('\n').split('\n'); w = max(map(len, R)); assert w <= 16 and len(R) <= 16, (cx, cy, w, len(R)); c = Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    for j, r in enumerate(R):
        for i, q in enumerate(r):
            if q != '.': v = P[q]; c.putpixel(((16 - w) // 2 + i, 16 - len(R) + j), tuple(int(v[k:k + 2], 16) for k in (0, 2, 4)) + (255,))
    im.paste(c, (cx * 16, cy * 16))
    if cy == 0 and cx < 2:      # the creeper on a wall and under a roof: the same picture, turned
        for k, t in ((1, Image.ROTATE_90), (2, Image.ROTATE_180), (3, Image.ROTATE_270)): im.paste(c.transpose(t), ((k * 2 + cx) * 16, 0))
im.save(D + '/foes.png')
