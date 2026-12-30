"""WOODCUT: two inks. White lines cut out of a black block, red printed over; the jokers are skeletons."""
from kit import *
PA='ece1c6'; K='1a171c'; R='bf2a22'; INK=[R,K,R,K]
D=dict(p=PA,r=R,k=K)
TITLE='Woodcut'; PAPERS=[PA]; EDGE=None; PATTERN=0; PACK=(R,K,PA)
TINT=[PA,'b9cfe0','eeb4a4',PA,'b8bcb8','e6c065','ece1c6']; RARE=['ecc4bc','c8dcb8','b9cfe0','ecd898']      # paper of a plain, bonus, mult, wild, steel, coin and rare card
LOOK=dict(table='7c1f1b',mark='872822',panel=K,sel=R,base='5a4a40',mult=R,gold='ffe2a0',dim='dcae9c',night=K,white='fbf3dc',blue='a8d4f4',red='ffb09c')
def index(c,r,s): c.glyph(RANKS[r],2,3,INK[s]); c.glyph(S7[s],2,14,INK[s])
C={}
C['K',0]='''
.........p
.p...p..pp
.pp.ppp.pp
.ppppppppp
.prrprrprr
.ppppppppp
..kkkkkkkk
..pppppppp
..ppkkkppp
..pppppppk
..ppkkpppk
..pppppppk
..ppppppkk
..pppkkppp
..pkppkkkk
..pkpkpppp
..pkpkpkpk
..pkpkpkpk
...kpkpkpk
.rrkpkpkpk
rrrrkkpkpk
rrrrrkpkpk
rrkrrrkkpk
rkkrrrrkkk
rrkrrrrrkk
rrrrkrrrrk
rrrkkrrrrk
rrrrkrrrpp
rrkrrrrrkk
rkkrrrrrpp
rrkrrrrrkk
rrrrkrrrpp
rrrkkrrrkk
rrrrkrrrpp
rrkrrrrrkk
rkkrrrrrpp
rrkrrrrrkk'''
C['Q',0]='''
.........p
......p.pp
......pppp
......prpr
.....ppppp
...ppppppp
..ppkkkkkk
.ppkkppppp
.pkkpppppp
.pkppppppp
.pkppkkkpp
.pkpppkppk
.ppkpppppk
..pkpppppk
.ppkppppkk
.pkkkppppp
.pkpkkpprr
.pkpkkkppp
.ppkpkkkpp
..pkpkkkpp
..rrrkkpkp
.rrrrrkkpp
rrkrrrrkkp
rrrkrrrrrk
.rrrkrrrkp
..rrkrrrrk
..rrrkrrkp
...rrkrrrk
...rrrkrkp
...rrrkrrk
..rrrkrrkp
..rrkrrrrk
.rrrkrrrkp
.rrkrrrrrk
rrkrrrrrkp
rrkrrrrrrk
rkrrrrrrkp'''
C['J',0]='''
..........
...rrrrrrr
..rrrrrrrr
.rrkrkrkrk
.rrrrrrrrr
pppppppppp
..kkkkkkkk
..pppppppp
.pkppppppp
.pkpkkkppp
.pkppkpppk
.pkppppppk
.pkppppppk
.pkpppppkk
.ppkpppppp
..pkpppkkk
..ppkppppp
...pkkpppp
.....kkppp
...ppppkkk
..pkpkpkpk
.ppppppppp
rrrrrkkkkk
rrkrrrpppp
rrkrrrkkkk
rrkrrrpppp
rrkrrrkkkk
rrkrrrpppp
rrkrrrkkkk
rrkrrrpppp
rrkrrrkkkk
rrkrrrpppp
rrkrrrkkkk
rrkrrrpppp
rrkrrrkkkk
rrkrrrpppp
rrkrrrkkkk'''
# spades: an old king with a tall crown and a forked beard; a veiled queen; a jack in a helmet
C['K',1]='''
..p..p...p
..pp.pp.pp
..pppppppp
..pprrpprr
..pppppppp
...kkkkkkk
...ppppppp
..pppppppp
..ppkkkkpp
..pppkkppp
..pppppppk
..pppppppk
..pppppkkk
..ppkkkkpp
..pppppkkk
ppppppprrr
.ppppppppp
.pppkppppp
.pppkppppk
..ppkppppk
..pppkpppk
...ppkppkk
....ppp.kk
ppp..pp.kk
kkppp.p.kr
kkkkppp.kr
kkkkkkppkr
kkkkkkkppr
ppkkkkkkpp
ppkkkkkkpp
kkkkppkkpp
kkkkppkkpp
kkkkkkkkpp
ppkkkkkkpp
ppkkkkkkpp
kkkkppkkpp
kkkkppkkpp'''
C['Q',1]='''
.........p
.....p...p
.....pp.pp
....pppppp
...rrrrrrr
..pppppppp
.ppppppppp
.pppkkkkkk
kppkkppppp
kppkpppppp
kppkppkkkp
kppkpppkpp
kppkpppppp
kppkpppppk
kppkkppppk
kpppkppppp
kpppkkpprr
kppppkkppp
kpppppkkkk
kppppppkkk
kppppppkkk
kpppppkkkk
kpppppkkpp
kppppkkkpp
kppppkkkkk
kppppkkkkk
kpppkkkkkk
kpppkkkkpp
kppkkkkkpp
kppkkkkkkk
kppkkkkkkk
kpkkkkkkkk
kpkkkkkkpp
kpkkkkkkpp
kkkkkkkkkk
kkkkkkkkkk
kkkkkkkkkk'''
C['J',1]='''
.......rrr
.....rrrrr
....rrpppr
...ppppppr
..pppppppr
..pppppppr
..pppppppr
..kkkkkkkk
..pppppppp
..kkkkkkkk
..ppkppppp
..ppkpkkkp
..ppkppppp
..ppkpkkkp
..ppkppppk
..ppkppppk
..ppkpppkk
..pppkpppp
...ppkpprr
...pppkppp
....pppkpp
.....pppkk
......pppp
....pp.ppp
..ppppp...
.pppppp...
pppppp...p
kkkkkk..pp
ppppp..ppp
ppppp..ppp
kkkk....kp
pppp...ppp
pppp......
pppprrrrrr
kkkk......
pppp......
..........'''
# diamonds: a king in a turban with a moustache; a queen with great curls and a ruff; a jack in a broad feathered hat
C['K',2]='''
.........r
........rr
.........r
.....ppppp
...ppppkkp
..pppkkppp
.ppkkppppp
.pkppppprr
.pppppprrr
..pppppprr
...ppppppp
...kkkkkkk
..pppppppp
..pkkkkppp
.pppppppkp
.pkpkkppkp
ppkppppppk
.pkppppppk
..kppppppk
..kpppppkk
..kkppkkkk
..kpkkkkpp
..kkppppkk
...kpppppp
...kkppppp
..rrkkpppp
.rrprrkkkk
rrprprrkpp
rrrprrrrkk
rrrrrprrkp
rrprrrprrk
rprprprprr
rrprrrprrk
rrrrrprrrp
rrrprrrrrk
rrprprrprr
rrrprrprpr'''
C['Q',2]='''
.........r
........rr
.........r
.....ppppp
...pppkkkk
..ppkkpppp
.ppkpppppp
.pkppkkppp
pppkkkkkkk
pkpkpppppp
pppkpppppp
.pkpkkkppp
pppppkkppk
pkpkpppppk
pppkpppppk
.pkkpppppk
pppkkpppkk
pkpkkppppp
pppkkkpprr
.ppkkkkppp
..kkpkkkpp
..ppppppkk
.pkpkpkppp
ppppppppkp
.pkpkpkppp
...ppppppp
..rrkkkkkk
.rrrrrrrkr
rrkrrrrrkr
rrrkrrrrkr
.rrrkrrrkr
..rrrkrrkr
..rrkrrrkr
.rrkrrrrkr
rrkrrrrkrr
rkrrrrrkrr
krrrrrkrrr'''
C['J',2]='''
..........
..........
......pppp
....pppppp
...ppppppp
...prrrrrr
...rrrrrrr
pppppppppp
.ppppppppp
...kkkkkkk
..kppppppp
..kpkkkppp
..kppppppp
..kppkkppk
..kppppppk
..kppppppk
..kpppppkk
..kpkppkkk
..kkpkkkpp
...kpppppp
...kkppkkk
....kkpppp
.....kkkpk
...rrrkkkk
.rrrprrkkp
rrrprprrkp
rrprprprkp
rrrprprrkp
rrrrprrrkp
rrrrrrrrkp
krrrrrrrkp
kkrrrrrrkp
kkrrrrrkkp
kkrrrrrkpp
krrrrrkppp
krrrrrkppp
rrrrrkpppp'''
# clubs: a broad king with a bush of a beard and a fur collar; a queen in braids with a wreath; a jack with curls and a leaf in the cap
C['K',3]='''
.........k
..k..k..kk
..kk.kk.kk
..kkkkkkkk
..krrkkrrk
..kkkkkkkk
..pppppppp
.kkppppppp
.kkpkkkkpp
kkkppkkppp
kkkppppppk
kkkpppppkk
kkkkkppkkk
kkkkkkkkkk
kkkkkkkkkk
kkkkkkkrrr
kkkkkkkkkk
kkkkkkkkkk
.kkkkkkkkk
.kkkkkkkkk
..kkkkkkkk
..kkkkkkkk
....kkkkkk
kk...kkkkk
ppkk...kkk
pppkk....k
ppppkkpppp
pkppppkkpp
pppppppkpp
pppkpppkpp
kpppppkkkk
kkppppkkpp
kkkppkkkpp
kkkkkkkkkk
kkkkkkkkpp
kkkkkkkkpp
kkkkkkkkkk'''
C['Q',3]='''
.....k..k.
...kkkkkkk
..kkrkkkrk
...kkkkkkk
..kkkkkkkk
.kkkkkkkkk
.kkkkkkppp
.kkkkppppp
.kkkpppppp
.kkkppkkkp
.kkkpppkpp
.kkkpppppp
.kkkpppppk
.kkkkppppk
.kkkkppppp
.kkkkkpprr
..kkkkkppp
..ppp.kkpp
.kkkk..kpp
.kkkk.kkpp
.ppp.kkppp
kkkk.kpppp
kkkk.kppkk
kkkkkppkkk
pppkkppkkk
.rrkkpppkk
...kpppppp
...kkkkkkk
..kkrrrrrr
..kkkkkkkk
..kppppppp
.kkppkpppp
.kppkkkppp
kkppkkkppk
kpppkkkppp
kppppkpppp
kppppppppp'''
C['J',3]='''
..........
.....kkkkk
...kkkkkkk
..kkkkkkkk
..kkkkkkkk
kkkkkkkkkk
kkkkkkkkkk
..kk.ppppp
.kkkkppppp
kkkkkppppp
kkkkppkkkp
.kkkpppkpp
kkkkpppppp
kkkkkppppk
.kkkkppppp
kkkkkpprrr
kkkk.ppppp
.kk...pppp
......kppp
.......kpp
..kkkkk.kk
.kpppppk.k
kpppppppkr
kppppppkkr
kpppppkkkr
kppkppkkkr
kppkppkkkr
kppkppkkkr
kppkppkkkr
kppkppkkkk
kkkkkkkkpp
kppkkkkkpp
kppkkkkkkk
kkkppppppp
..kppppppp
..kpppkppp
..kpppkkkk'''
HELD={('K',0):'.kpk. .kpk. .kpk. .kpk. .kpk. .kpk. .kpk. .kpk. .kpk. kkkkk ..r.. ..r.. ..r.. ..k..',
('Q',0):'.rrr... rrkrr.. rkrkr.. rrkrr.. .rrr... ..k.... ..k.kk. k.kkk.. kkk.... ..k.... ..k.... ..k.... ..k....',
('J',0):'..k... .kkk.. .kkk.. kkkkk. ..k... rrk... rrrk.. rrrrk. rrk... ..k... ..k... ..k... ..k... ..k... ..k... ..k...',
('K',1):'.kkkkk. ...k... ...k... ...r... ...r... ...r... ...r... ...k... .kkkkk. .kkpkk. .kkpkk. .kkpkk. ..kpk.. ..kkk.. ...k...',
('Q',1):'..kkk.. .kk.kk. .k...k. .kk.kk. ..kkk.. ...k... ...r... ...k... ...k... ...k... ...kkk. ...k... ...kkk. ...k...',
('J',1):'...k... ..kkk.. .kkkkk. ...k... ...k... ...k... ...k... ...k... ...k... ...k... .r.k.r. .rrkrr. .rrkrr. ..rkr.. ...k...',
('K',2):'...k... kk.k.kk rrkkkrr rrrkrrr rrrkrrr rrkkkrr rr.k.rr ...k... ...k... ...k... ...k... ...k... ...k... ...k... ..kkk..',
('Q',2):'r..r..r rr.r.rr rrrrrrr krrkrrk rkrkrkr .krkrk. .rkkkr. ..rkr.. ...k... ...k... ...r... ..r.r.. ...r...',
('J',2):'..k.k.. ...k... ..kkk.. ...r... ..rrr.. .rrrrr. rrrkrrr rrkpkrr rkpppkr rrkpkrr rrrkrrr .rrrrr. ..rrr..',
('K',3):'...k... ..kkk.. ...k... ...k... ..kkk.. .kkkkk. kkkkkkk rrrrrrr pppkppp rrrrrrr kkkkkkk .kkkkk. ..kkk..',
('Q',3):'..kkk.. ..kkk.. ..kkk.. kkkkkkk kkkkkkk kkkkkkk ...k... ...k... ...k.kk kk.kkk. .kkk... ...k... ...k... ...k...',
('J',3):'.....kk ....kkr ....kr. ...kk.. ...kp.. ..kkk.. ..kkkr. .kkk..r .kkk..r kkkkk.r kpppk.r kkkkkrr .kkk...'}
for k,t in C.items(): check(t,10); assert len(t.strip('\n').split('\n'))==37,(k,len(t.strip('\n').split('\n')))
def court(r,s=0):
    c=Card(PA); index(c,r,s); c.R(K,10,2,19,38)
    if s==3:      # the clubs stand on open paper in a black frame, so that the two black suits are told apart at a glance
        c.R(PA,11,3,17,36); c.g(10,2,C[r,s],D,D,odd=1)
        for x in(10,28): c.R(K,x,2,1,38)
        if r=='J': c.g(20,2,'....rr. ..rrrr. .rrkrr. .rkrr.. rkrr... .rr....',D)
        c.g(2,24,HELD[r,s],D); return c.done()
    for y in range(4,20,3): c.R(PA,10,y,2,1); c.R(PA,27,y+1,2,1)
    for y,row in enumerate(C[r,s].strip('\n').split('\n')):       # the sky behind the figure stays black next to it
        if y<20 and row[0]!='.' : c.R(K,10,2+y,2,1); c.R(K,27,2+y,2,1)
    c.g(10,2,C[r,s],D,D,odd=1)
    if (r,s)==('J',2): c.g(20,2,'.....ppp. ...ppppp. ..ppkkpp. .ppkpppp. .pkpppp.. pppp.....',D)
    c.g(2,24 if s else 23,HELD[r,s],D); return c.done()
def number(r,s):
    c=Card(PA); index(c,r,s); k=INK[s]
    if r!='A': c.glyph(S13[s],12,19,k); return c.done()
    c.R(K,11,2,17,38); st='..p.. .ppp. ppppp .ppp. ..p..'
    for x in(12,17,22): c.g(x,5,st,D); c.g(x,32,st,D)
    c.R(PA,13,12,13,1); c.R(PA,13,29,13,1); c.R(PA,11,14,17,14); c.glyph(S13[s],13,14 if s in(0,2) else 14,k); return c.done()
SK='''
..ppppppp
.pppppppp
ppppppppp
ppppppppp
ppkkkpppp
pkkkkkppp
pkkkkkppk
pkkkkkpkk
ppkkkppkk
.pppppppp
..ppppppp
..pkpkpkp
..pkpkpkp
...pppppp'''
SM='''
.ppppppp.
ppppppppp
pkkpppkkp
pkkkpkkkp
pkkkpkkkp
.pppkppp.
..ppppp..
..pkpkp..
..ppppp..'''
HAT2='''
...rrrr.....
..rrrrrrr...
.rrr.rrrrrr.
.rr...rrrrrr
.rr....rrrrr
ppp.....rrrr
ppp.....pppp
.p..........'''
HAT3='''
...rrrr....
..rrrrrrr.r
.rrr.rrrrrr
.rr...rrrrr
ppp....pppp
.p.........'''
def bone(c,x0,y0,x1,y1,col):
    n=max(abs(x1-x0),abs(y1-y0))
    for i in range(n+1):
        x=round(x0+(x1-x0)*i/n); y=round(y0+(y1-y0)*i/n)
        for q in range(-2,3): c.px(x,y+q,K if q in(-2,2) and 3<i<n-3 else None)
        for q in(-1,0,1): c.px(x,y+q,col)
    sx=1 if x1>x0 else -1; sy=1 if y1>y0 else -1
    for x,y in((x0,y0-sy),(x0-sx,y0+sy),(x1,y1+sy),(x1+sx,y1-sy)): c.R(col,x-1,y-1,3,3)
def chips(c,x,y0,w=8):
    y=38-2
    while y>=y0: c.R(PA,x,y,w,2); c.R(R,x+1,y,2,2); c.R(R,x+w-3,y,2,2); y-=3
def joker(k):
    c=Card(PA); c.R(K,2,2,26,38)
    if k=='mult': c.g(3,4,HAT2,D,D); c.g(6,11,SK,D,D); bone(c,6,28,23,36,PA); bone(c,23,28,6,36,R)
    if k=='ace':
        c.g(4,3,HAT3,D,D); c.g(10,9,'.pppp ppppp pkkkp kkkkp kkkkp .pppk ..ppp ..pkp',D,D)
        c.R(PA,8,18,14,20); c.glyph(RANKS['A'],9,20,R); c.glyph(S7[0],14,30,R)
        c.g(3,24,'.ppppp ppkppp pppp.. ppkppp ppppp. ppkppp .pppp.',D); c.g(21,24,'ppppp. pppkpp ..pppp pppkpp .ppppp pppkpp .pppp.',D)
        for y in(24,26,28,30): c.R(K,8,y,1,1); c.R(K,21,y,1,1)
    if k=='face':
        c.g(10,9,SM,D); c.g(4,24,SM,D); c.g(17,24,SM,D)
        c.g(10,4,'r...r...r rr.rrr.rr rrrrrrrrr rprrprrpr rrrrrrrrr',D)
        c.g(3,18,'...r.r.r... ...rrrrr... ..ppppppp.. .pppkkkppp. .ppkkkkkpp. .pkkkkkkkp.',D); c.R(PA,3,24,1,9); c.R(PA,13,24,1,9)
        c.g(16,20,'......ppp.. ....ppp.... .rrrrrrrrr. rrrrrrrrrrr',D)
        for y in(36,38): c.R(PA,4,y,22,1)
        c.g(6,35,'pkpkpkpkpkpkpkpkpk',D)
    if k=='base':           # a large skull, the points of its cap standing up, over its winnings
        c.g(3,3,'''
pp..........
prr........r
.rrrr....rrr
..rrrrrrrrrr
...rrrrrrrrr
...ppppppppp''',D,D); c.g(6,9,SK,D,D); chips(c,3,33); chips(c,11,27); chips(c,19,30)
    if k=='rare':           # the king of the skeletons, with rays behind
        for i in range(2,28):
            for j in range(2,23):
                u,v=i-14.5,j-15.5; a=math.atan2(v,u)/math.pi*12
                if u*u+v*v>120 and int(a+24.5)%2==0: c.px(i,j,PA)
        c.where(lambda x,y:(x-14.5)**2+(y-15)**2<=128,K)
        c.g(6,3,'''
r...r...
rr..rr..
rrr.rrr.
rrrrrrrr
rpprrppr
rrrrrrrr
........'''.replace('........',''),D,D)
        c.g(7,9,'''
.ppppppp
pppppppp
ppkkkppp
pkkkkkpp
pkkkkkpp
ppkkkppk
.ppppppk
..pppppp
..pkpkpk
..pkpkpk
...ppppp''',D,D)
        c.R(K,2,27,26,1); c.E(R,8,33,4.6); c.R(PA,7,30,3,7); c.R(PA,5,32,7,3)
        c.g(16,28,'pp......pp ppp....ppp .ppp..ppp. ..pppppp.. ...pppp... ...pppp... ..pppppp.. .ppp..ppp. ppp....ppp pp......pp',D)
    if k=='odd':            # three eyes, one horn, three dice
        c.g(11,2,'....rr.... ...rrrr... ...pppp... ..rrrrrr.. ..rrrrrr.. ..pppppp.. .rrrrrrrr. rrrrrrrrrr',D)
        c.g(6,10,'''
...pppppp
.pppppppk
ppppppkkk
ppppppkkk
ppkkpppkk
pkkkkpppp
pkkkkppkk
ppkkpppkk
.pppppppp
..ppppppp
..pkpkpkp
..pkpkpkp
...pppppp''',D,D)
        for i,n in enumerate((1,3,5)): die(c,n,3+i*9-(i==2),30 if i!=1 else 27,PA,K) if 0 else die(c,n,[3,11,20][i],31,[PA,R,PA][i],[K,PA,K][i])
    if k=='even':           # twins under one hat, two dice
        c.g(3,4,'''
...rrrr.....
.rrrrrrrr...
.rr...rrrrrr
ppp..rrrrrrr
ppp.rrrrrrrr
.p..pppppppp''',D,D)
        c.g(5,10,SM,D); c.g(16,10,SM,D)
        die(c,2,4,26,R,PA,2); die(c,4,16,26,PA,K,2)
    if k=='number':         # a whole skeleton dancing over a banner
        c.g(8,3,'''
rr..rrr
rrrrrrr
p..rrrr''',D,D); c.g(10,6,'''
.pppp
ppppp
pkkpp
pkkkp
pkkpk
.pppp
..pkp
..ppp
....p''',D,D,odd=1)
        c.g(3,14,'''
...........p
...pppp.pppp
..pppp.pp..p
.ppp...p.ppp
.pp....pp..p
.pp.....pppp
.ppp....p..p
..pp.....ppp
..ppp......p
...pp......p
..ppp.....pp
..pppp...ppp
..p.pp..pppp''',D,D,odd=1)
        c.R(R,2,27,26,12); c.R(PA,2,27,26,1); c.R(PA,2,38,26,1); c.glyph(RANKS['2'],4,29,PA); c.R(PA,12,33,3,2); c.glyph(RANKS['10'],16,29,PA)
    if k=='fib':            # a ram's horns: the spiral
        SP='''
..rrrrrr..
.rrrrrrrr.
rrr....rrr
rr..rr..rr
rr.rrrr.rr
rr.rr.r.rr
rr.rr...rr
rr..rrrrrr
.rr..rrrr.
.rrr......
..rrr.....'''
        c.g(3,6,SP,D); c.g(17,6,SP,D,flip=1); c.g(9,3,'....rr rrrrrr'.replace(' ','\n'),D,D)
        c.g(8,14,'''
...pppp
.pppppp
ppppppp
ppkkppp
pkkkkpp
pkkkkpk
ppkkppk
.pppppp
..ppppp
..pkpkp
...pppp''',D,D)
        c.R(PA,4,28,22,10); word(c,'2358',6,30,K,1) if 0 else [c.glyph(D47[q],5+i*5+(i>1)*0+i//2,30,[K,R][i%2]) for i,q in enumerate('2358')]
    return c.done()
def tarot(k):
    c=Card(PA); c.R(R,2,2,26,28); c.R(K,2,31,26,8)
    if k=='gambler':
        c.g(5,4,'''
....kkkkkk
...kkkkkkk
...kkkkkkk
...kkkkkkk
...ppppppp
kkkkkkkkkk
.kkkkkkkkk
...ppppppp
...pkkpppp
...ppppppk
...ppppppk
...pkkkkkk
..kkkppppp
...kpppkkk
...ppppppp
....pppppp''',D,D)
        c.g(3,20,'''
......kkkkkk
....kkkkkkkk
...kkkkkkkkp
..kkkkkkkkpk
.kkkkkkkkkkk
.kkkkkkkkkkk
kkkkkkkkkkkk
kkkkkkkkkkkk
kkkkkkkkkkkk
kkkkkkkkkkkk''',D,D)
        for i,(x,y) in enumerate(((5,22),(10,20),(15,22))): c.R(K,x-1,y-1,7,9); c.R(PA,x,y,5,7); c.R([R,K,R][i],x+1,y+2,3,3)
        c.R(R,2,30,26,1); c.R(PA,2,30,26,1)
    if k=='angel':
        c.g(3,3,'''
......pppppp
......pkkkkk
......pppppp
............
p.......kkkk
pp.....kkppp
ppp....kpppp
kppp...kpkpp
pkppp..kpppp
ppkppp.kkppp
kppkppp.kkpp
pkppkpppkkkp
ppkppkpppkkk
kppkppkppkpp
pkppkppkppkp
.pkppkppkppp
..pkppkppkpp
...pkppkpppp
....pk.ppppp
.....p.ppkpp
.......ppkpp
......pppkpp
......ppkppp
......ppkppp
.....pppkppp
.....ppkpppp''',D,D); c.R(PA,2,30,26,1)
    if k=='sun':
        for i in range(2,28):
            for j in range(2,30):
                u,v=i-14.5,j-15.5
                if u*u+v*v>66 and int((math.atan2(v,u)/math.pi+1)*8+.5)%2==0: c.px(i,j,PA)
        c.E(K,14.5,15.5,9.2); c.E(PA,14.5,15.5,8.1)
        c.g(8,10,'''
.......
.......
.kkkkk.
.......
..kkk.k
......k
......k
.....kk
.......
...kkkk
.......
....kkk''',D,D); c.R(PA,2,30,26,1)
    return c.done()
def upgrade():
    c=Card(PA); c.R(K,2,2,26,28); c.R(R,2,31,26,8)
    for x,y in((4,8),(9,5),(14,5),(19,8)): c.R(K,x-1,y-1,8,13); c.R(PA,x,y,7,12)
    for i,(x,y) in enumerate(((4,8),(9,5),(14,5),(19,8))): c.glyph(S5[i],x+1,y+2,[R,K,R,K][i])
    c.g(6,17,'''
...pp.pp.pp.pp..
...pp.pp.pp.pp..
...kk.kk.kk.kk..
...pp.pp.pp.pp..
pp.pp.pp.pp.pp..
ppkppppppppppp..
.pppkppkppkppp..
..ppkppkppkpp...
...pppppppppp...
....pkppppkp....
.....pppppp.....
.....pppppp.....
.....pppppp.....''',D)
    return c.done()
def back():
    c=Card(PA); c.R(K,2,2,26,38); 
    for j in range(5):
        for i in range(3): c.g(4+i*8,4+j*7,['..p.. .ppp. ppppp .ppp. ..p..','rr.rr rr.rr ..p.. rr.rr rr.rr'][(i+j)%2],D)
    return c.done()
if __name__=='__main__': import woodcut; look(woodcut,sys.argv[1])
