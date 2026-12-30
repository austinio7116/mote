"""EMBROIDERY: folk needlework, coloured thread on linen, every pixel a stitch."""
from kit import *
PA='efe4cb'; R='b8212f'; B='27407c'; GR='2f7048'; O='dd9a2b'; WE='e9dcbf'; INK=['b8212f','27407c','c9701a','2f7048']; WW='fffaf0'
TITLE='Embroidery'; PAPERS=[PA,WE]; EDGE=None; PATTERN=4; PACK=(B,R,O)
TINT=[PA,'c0d4e8','f0bcb0',PA,'c0c8cc','efcc78',PA]; RARE=['f0c8c0','ccdcb8','c0d4e8','f2dca4']
LOOK=dict(table='2f5a48',mark='37664f',panel='20382f',sel=B,base=B,mult=R,gold='ffc456',dim='b4ccb4',night='1c3a2e',white=WW,blue='a8d4f8',red='ffaca4')
def cloth(): c=Card(PA); c.where(lambda x,y:x%2==0 and y%2==0,WE); return c
D=dict(r=R,b=B,g=GR,o=O,w=WW,s='f3c9a0',k='2a2030',d='8a4a28',y='f2cc58',p='e08a8a')
def index(c,r,s): c.glyph(RANKS[r],2,3,INK[s]); c.glyph(S7[s],2,14,INK[s])
C={}
C['K',0]='''
o....o...o
oo..ooo.oo
oooooooooo
oroobooroo
oooooooooo
.kssssssss
.kssssssss
.ksskkssss
.kssssssss
.kkssssssr
.kkkkkkkkk
.kkkkkkrrr
..kkkkkkkk
...kkkkkkk
....kkkkkk
.rrrrkkkkk
rrrrrrkkkk
rrorrrrkko
rorobbbbbk
rrorbobobb
rrrrbbobob
ssrrbobobb
ssrrbbobob
..rrbbbbbb
..oooooooo
..rrrrrrrr
.rrrwrrrwr
.rrwwwrwww
.rrrwrrrwr
.rrrrrrrrr
.bbbbbbbbb
.bobobobob
.bbbbbbbbb
..kkk.....
.kkkk.....'''
C['K',1]='''
...b...b.b
..bbb.bbbb
..bobbbobb
..bbbbbbbb
..oooooooo
...sssssss
...sssssss
...sskksss
...sssssss
..wsssssss
..wwsswwww
.wwwwwwwrr
.wwwwwwwww
.wwwwwwwww
.wwbwwwbww
..wwwwwwww
bbbwwwwwww
bbbbwwbwww
bwbbbwwwww
wbwbbbwwww
bwbbbbbwww
bbbbbbbbww
bbwbbwbbbw
bwbwbbwbbo
bbwbbwbbbo
bbbbbbbbbo
bbwbbwbbbo
bwbwbbwbbo
bbwbbwbbbo
bbbbbbbbbo
wbwbwbwbwo
bwbwbwbwbo
wbwbwbwbwo
oooooooooo'''
C['K',2]='''
..........
.........y
...ddddddd
..dddddddd
.ddyddyddy
.ddddddddd
yyyyyyyyyy
...sssssss
...sssssss
...sskksss
...sssssss
...sssssss
.oosssssoo
.oooosoooo
.oo.ooooss
.oo...ssrr
.oo...ssss
.oo....sss
yyyyy.ooss
dddddyyoos
dydddddyoo
ddddydddyy
dyddddddyw
dd.dydddyw
dd.ddddyyw
ss.dyddyww
ss.ooooooo
...ddddyww
..ddydddyw
..dddddddy
..dydddydd
..dddddddd
..yyyyyyyy
...kkk....
..kkkk....'''
C['K',3]='''
......y..y
.....yy.yy
.g.g.yyyyy
gggggggggg
.ggrggggrg
...sssssss
...sssssss
...sskksss
...sssssss
..dsssssss
..dddsssdd
..ddddsddd
..ddddddrr
...ddddddd
....dddddd
..gggddddd
.ggggggddd
ggygggggdd
gyyygwwgyy
ggyggwwwgg
gggggwggww
ssgggwwwgg
ssgggwggww
..ggggwwgg
..dddddddy
..gggggggg
..ggyggggg
.ggyyyggyg
.gggyggyyy
.gggggggyg
.wgwgwgwgw
.gwgwgwgwg
...ddd....
...ddd....
..dddd....'''.replace('gg gyg','gggyg')
C['Q',0]='''
....r..r.r
...rrrrrrr
..oooooooo
..kkkkkkkk
.kkksssssk
.kksssssss
.kksskksss
.kkkssssss
.kkkssssrr
.kkkssssss
.kok.sssss
.kkk...sss
..ok.bbbss
.wwwwbbbbb
wwwwwrbobo
wwrwwrbbob
wwwwwrbobo
.wwwrrbbbb
.ssrrroooo
...rrrrrrr
..rrrrrrrr
..ggrrrrrr
..grrorrro
.rrrroorro
.rrooooooo
.rrrroorro
.rggrorrro
rrgrrrrrrr
oooooooooo
rwrwrwrwrw
wrwrwrwrwr
oooooooooo
rrrrrrrrrr
r.r.r.r.r.'''
C['Q',1]='''
.......b.b
....bbbbbb
..bbbwbbbb
.bbbwwwbbw
.bbbbwbbbb
bbbooooooo
bbooosssss
bboossssss
bbosskksss
bbosssssss
bbossspsrr
bbbossssss
bbbbo.ssss
bwbb...sss
bbbb.wwwss
bbb.wwbwww
.bb.wbbbww
.b.swwbwww
..ssswwwww
..ssbbbbbb
..sbbbbbbb
..bbbwbbbb
.bbbwwwbbb
.bbbbwbbbw
.bbbbbbbww
bbwbbbbbbw
bwwwbbwbbb
bbwbbwwwbb
bbbbbbwbbb
oooooooooo
bwbwbwbwbw
wbwbwbwbwb
oooooooooo
bbbbbbbbbb'''
C['Q',2]='''
...o..o..o
..oro.r.oo
.oorooroor
.yyyyyyyyy
.ddddddddd
dddddsssss
dddsssssss
ddssssssss
ddsskkssss
ddssssssss
ddsspssssr
dddsssssss
ddddd.ssss
yy.dd..sss
dd..ooowss
dd.oooowww
yy.ooyoown
dd.ooooooo
d..ooyoooy
.sssoooooo
.ssssyyyyy
...dddwwww
..ooodwrww
..ooodrrrw
.oooodwrww
.ooyodwwww
.oyyydwwgw
ooooydwggg
ooooodwwgw
oyoooddddd
oooyoooooo
yyyyyyyyyy
dododododo
yyyyyyyyyy'''.replace('n','w')
C['Q',3]='''
..........
...gg.gg.g
.rgggrgggr
rrrgrrrgrr
.rggggrggg
..yyyyyyyy
.yyyyyssss
.yyyssssss
.yysssssss
.yysskksss
.yyssssss.
.yysspssrr
.yyyssssss
.yyy.sssss
.yry...sss
.yyy.gggss
.yyygwgggg
.yygwwwggg
.rrggwgggy
.y.ggggyyy
.sssgggggy
..ssgggggg
...rrrrrrr
..gggggggg
..grgggggr
.grrrgggrr
.ggrggwggr
.ggggwwwgg
ggwgggwggg
gwwwgggggg
wwwwwwwwww
rgrgrgrgrg
wwwwwwwwww
...dd.....'''.replace('ssssss.\n','sssssss\n')
C['J',0]='''
..gggggggg
.ggggggggg
.goggoggog
gggggggggg
.ooooooooo
..ksssssss
..ksssssss
..kskkssss
..ksssssss
..kkssssrr
..kkssssss
....ssssss
.......sss
..wwwwwoos
.wwwwggwoo
wwrwwggwwo
wrrrwggoww
wwrwwggwwo
wwwwwggoww
.wwwwggwwo
.ssrrrrrrr
.ssoooooor
....bbbbbb
...bbbbbbb
...bbbbbbb
...bbbbbbb
...bbbbbb.
...oooooo.
....www...
....www...
....rrr...
....kkk...
....kkk...
..kkkkk...'''
C['J',2]='''
..........
......yyyy
....yyyyyy
...yyyyyyy
...yyyyyyy
yyyyyyyyyy
.yyyyyyyyy
...oooosss
...ossssss
...osskkss
...sssssss
...sspssss
....ssssrr
.....sssss
...rrrssss
..rrrrrrrr
.wwwrrwrrr
wwwwdwwwdr
wwwwdwwwdd
ssswdwwwww
sss.dwwoww
.ss.dddddd
....dddddd
....dydddd
....dddddd
....dddddd
....ddddd.
....ddddd.
....ddddd.
....sss...
....sss...
....sss...
....kkk...
...kkkk...'''
def pad(t):
    r=t.strip('\n').split('\n')
    for q in r: assert len(q)==10,(len(q),q,r.index(q))
    return '\n'.join(r)
C={k:pad(v) for k,v in C.items()}
FID='''
.........bbbb......
........bbbbbbb.r..
........bbbbbbbr...
.......wwwwwwwww...
.......bksssss.....
.......kkssksss....
.......kksssss.....
.......kkssspr.....
........ksssss.....
.........sss.......
.....bbbbwwbbb.....
....bbbbbwwbbbb....
...bbwbbbwwbbwbb...
...bbbbdd.ddbbbb.k.
...bbbddddddddbbkk.
...bb.ddkkddddbkdd.
...ss.ddddkkkkkkdss
...sssdddddddddd.ss
....ssbdddbbddd....
.....bbbbbbbbbb....
.....oooooooooo....
.....wwwwwwwwww....
.....wwwwwwwwww....
.....wwwwwwwwww....
.....wwww..wwww....
.....wwww..wwww....
.....bbbb..bbbb....
.....bbbb..bbbb....
.....bbbb..bbbb....
.....kkkk..kkkk....
.....kkkk..kkkkk...'''
GOOSE='''
.....gggg..........
...gggggggg........
..ggggggggggr......
.ggggggggggrr......
...dssssss.........
...ddskssss........
...ddsssss.........
...ddsssrr.........
....ssss......ww...
....rrrr.....wwww..
...gggggg....wkwwoo
..gggwwggg...wwwoo.
..gggwwgggg..www...
.ggggwwggggg.ww....
.ggggwwggwwwwwww...
.gggggggwwwwwwwww..
.gg.gggwwwwwwwwww..
.ss.gggwwwbbwwwww..
.ssssswwwbbwwwwww..
..sssssswwwwwwww...
....ggggoowwwwo....
....yyyyyyy..oo....
....dddddddd.......
....dddddddd.......
....dddddddd.......
....dddd.ddd.......
....ddd..ddd.......
....www..www.......
....www..www.......
....www..www.......
....kkk..kkk.......
....kkkk.kkkk......'''
HELD={('K',0):'..o.. .ooo. ..o.. ..b.. ..b.. ..b.. ..b.. ..b.. ..b.. ..b.. ..b.. ..b.. ..b.. ..b..',('Q',0):'.r.r.r. .rrrrr. ..rrr.. .g.g.g. gg.g.gg .ggggg. ..ggg.. ...g... ..rrr.. .rrrrr. .rrrrr. ..rrr..',('J',0):'...b... ..bb... bbbbb.. obbbbbb ..bbobb ..bbbb. ...bb.. ..o.o..',
('K',1):'...o... ..ooo.. ...o... ..bbb.. .bbbbb. ooooooo bbbbbbb .bbbbb. ..bbb..',('Q',1):'.....bb ....bwb ...bwb. bb.bwb. bwbwbb. bwwwb.. .bwwb.. .bwb... ..k.... ..k....'[:0] or '..bbb.. .bwwwb. bwowowb bwwowwb bwowowb .bwwwb. ..bbb.. ...g... .g.g... ..gg.g. ...gg.. ...g...',('J',1):'...bb.. ...bbb. ...b.bb ...b..b ...b... ...b... .bbb... bbbb... bbbb... .bb....',
('K',2):'.o.o.o. .o.o.o. .ooooo. ...o... .dodod. ..ooo.. ...d... ...d... ...d... ...d... ...d... ...d...',('Q',2):'...d... .ddddd. d.....d d.....d ddddddd yoyoyoy oyoyoyo yoyoyoy .yoyoy. .ddddd.',('J',2):'..y.y.. .yyyyy. ..yyy.. .y.y.y. .yyyyy. ..yyy.. ...y... .rrrrr. ...y... ...y... ..y.y..',
('K',3):'..gggg. .gggggg .ggrggg .gggggr ..gggg. .rg.ggg ....d.. ....d.. ....d.. ....d.. ...ddd.',('Q',3):'..r.r.. .rrrrr. .rroRr. .rrrrr. ..rrr.. ...g... gg.g... .ggg.gg ...ggg. ...g... ...g...'.replace('R','o'),('J',3):'....w.. ...www. ..wwb.. ..wbww. .wwbww. .wbww.. .wbww.. wwbw... wbw.... .b..... b......'}
def court(r,s=0):
    c=cloth(); index(c,r,s); f=(r,s)
    if f in C: c.g(10,{('K',0):3,('K',2):3,('K',3):3}.get(f,4),C[f],D,D,odd=1)
    if f==('J',1): c.g(10,6,FID,D)
    if f==('J',3): c.g(10,6,GOOSE,D)
    c.g(2,24 if len(HELD[f].split())<13 else 23,HELD[f],D); return c.done()
def number(r,s):
    c=cloth(); index(c,r,s); k=INK[s]
    if r!='A':
        c.glyph(S13[s],12,19,k); G=S13[s]
        for j in range(13):
            for i in range(13):
                if 1<j<11 and 0<i<12 and G[j][i]!='.' and (i+j)%4==0 and (i-j)%4==0 and all(0<=j+v<13 and 0<=i+u<13 and G[j+v][i+u]!='.' for u,v in((1,0),(-1,0),(0,1),(0,-1))): c.px(12+i,19+j,PA)
        return c.done()
    q={0:'g',1:'o',2:'b',3:'r'}[s]; e=dict(D,a=k,q=D[q])       # the ace in a wreath
    for y,fl in((2,0),(32,1)):
        t='...aa.aa.... ..aaaaaaa.q. q..aaoaa.qqq qq.aaaaaqqq. .qqqaaa.qq.. ..qqqqqqq... ....qq......'.split(); t=t[::-1] if fl else t; c.g(13,y,' '.join(t),e)
    c.glyph(S13[s],12,14,k); c.R(PA,17,17,3,1) if 0 else None; c.g(17,18,'.w. www .w.',D)
    for m in(0,1):
        for y in(12,17,22,27): c.g(26 if m else 9,y,'q.. qq. .qq',e,flip=m) if 0 else None
    return c.done()
FACE='''
.......kksssss
.......kkskkss
.......kksssss
.......kksssss
.......kkssssr
.......kksssss
.........sssss'''
def joker(k):
    c=cloth()
    if k=='mult':
        c.g(1,3,'''
...rrr........
..rrrrrr......
.rrr.rrrrr....
.rr...rrrrrrrr
.oo....rrrrrrr
.oo....ooooooo
.......kksssss
r.r....kkskkss
.r.....kksssss
r.r....kksssss
.......kkssssr
.s.....kksssss
sss......sssss
bbb....ooo.sss
bbbb..oooooooo
.bbbbbbbbbbbbb
..bbbbbbbrbrbb
...bbbbbbbrbbb
......bbbrbrbb
......bbbbbbbb
......oooooooo
.....rrrrrrrrr
.....rwrwrrrwr
....rrrwrrrrrw
....rrwrwrrrwr
...rrrrrrrrrrr
...rrrrrwrwrrr
..rrrrrrrwrrrr
..rrrrrrwrwrrr
..oooooooooooo
.bbbbbbbbbbbbb
.b.b.b.b.b.b.b
.....kk.......
....kkk.......''',D,D)
    if k=='ace':
        c.g(1,3,'''
......gggg....
....gggggggg..
...ggg.ggggggg
...gg...gggggg
..oo.....ggggg
..oo...ooooooo
.......kksssss
.......kkskkss
.......kksssss
.......kksssss
.......kksssss
....wwwwwwwwww
...gwwwwwwwwww
..ggwwwwwwwwww
.gggwwwwwwwwww
.gggwwwwwwwwww
.gg.wwwwwwwwww
.gg.wwwwwwwwww
.ggswwwwwwwwww
..sswwwwwwwwww
..sswwwwwwwwww
....wwwwwwwwww
....wwwwwwwwww
....wwwwwwwwww
....wwwwwwwwww
....wwwwwwwwww
....wwwwwwwwww
....wwwwwwwwww
....wwwwwwwwww
....wwwwwwwwww
.....rrrr.....
.....oooo.....
.....rrrr.....
...kkkkkk.....''',D,D); c.where(lambda x,y:(x in(5,24) and 14<=y<=32) or (y in(14,32) and 5<=x<=24),B); c.glyph(RANKS['A'],7,16,B); c.glyph(S7[1],16,24,B)
    if k=='face':
        def doll(x,y,hat,body,trim): c.g(x,y,hat+'''
.ksss
.kskS
.ksss
.kssr
..sss
.bbbb
bbbbb
btbbt
bbtbb
btbbt
bbbbb
bbbbb
bttbt
bbbbb
.bbbb'''.replace('S','s').replace('b','q'),dict(D,q=body,t=trim),dict(D,q=body,t=trim),odd=1)
        c.g(1,4,'..ggggggg..... .ggg.gggggggg. .gg...gggggggg oo....oooooooo oo....kkssssss ......kksskkss ......kkssssss ......kkssssss ......kksssssr ......kkssssss .......kksssss',D,D)
        c.R(R,1,15,28,3)
        for x in range(1,29): c.px(x,16,O if x%3 else R)
        doll(1,20,'\no.o.o\nooooo',R,O); doll(11,20,'\n..r.r\n.oooo',B,O); doll(20,20,'\n.rrrr\nrrrrr',GR,WW)
    if k=='base':           # she carries three buckets of blue on her head-cloth and in her hands
        c.g(3,2,'''
......bbbbbb
.....bwbbwbb
.....bbbbbbb
......bbbbbb
.....yyyyyyy
...rrrrrrrrr
..rrrrrrrrrr
..rrossssoss
..rr.ssssoss'''.replace('ossssoss','kkssssss').replace('.ssssoss','kksskkss')+'''
.....kksssss
.....kksssss
.....kkssssr
......ksssss
........ssss
...yyyyyyyyy
..yyyyyyyyyy
.yyyryyyryyy
.yy.yyyyyyyy
.ss.yyryyyry
.ss.yyyyyyyy
.kk.rrrrrrrr
k..kggggggwg
bbbbgggggwww
bwbbggwgggwg
bbbbgwwwgggg
bbbbggwggwgg
bwbbggggwwwg
bbbbgggggwgg
.bb.oooooooo
...ggrgrgrgr
...gggggggggg
....kkk.....'''.replace('gggggggggg','ggggggggg'),D,D)
    if k=='rare':           # the fool on the painted horse
        c.g(2,3,'''
..............rrr.........
.............rrrrr........
.............yyyyyy.......
.............kssss........
.............ksskss.......
....r.r......kssssr.......
...rrrr.......sss.........
..bbbbrr.....oogggg.......
.bbbbbbrr...oooggggg......
bbbkbbbbrr..oosgsggg......
bbbbbbbbbrssssssgggg......
bbbbbbbbbbr.oooogggg......
.oo.bbbbbbbroooogggg......
....bbbbbbbbrrrrrrrr..oo..
.....bbwbbbbryryryryb.ooo.
.....bwwwbbbrrrrrrrrbb.ooo
.....bbwbbbbbbbbbbwbbb..oo
......bbbbwbbbobbwwwbb.ooo
......bbbwwwbooobbwbbb.oo.
.......bbbwbbbobbbbbbb.o..
.......bbbbbbbbbbbbbb.....
.......bbbb......bbbb.....
.......bbb........bbb.....
.......bbb........bbb.....
.......ooo........ooo.....
.......bbb........bbb.....
.......kkk........kkk.....
..rrrrrrrrrrrrrrrrrrrrrr..
.yyyyyyyyyyyyyyyyyyyyyyyy.
rrrr.................rrrr.'''.replace('\nrrrr.................rrrr.','\n.rr..................rr...')
,D)
        for x in range(5,25,4): c.g(x,34,'.g. ggg .g.',D) if x not in(1,) else 0
    if k=='odd':            # one strawberry, three cherries, five flowers
        c.R(R,3,20,24,1); 
        c.g(3,3,'..g.g.g.. ...ggg... .rrrrrrr. rrwrrrwrr rrrrwrrrr .rwrrrwr. ..rrwrr.. ...rrr... ....r....',D)
        c.g(15,3,'.....ggg. ...ggggg. ..gg.g... .g..g..g. g..g...g. rr.rr..rr rrrrrr.rr rrrrrrrrr .r..rr.r.'[:0] or '......ggg.. ....ggggg.. ...gg.g.... ..g..g.g... .g...g..g.. rrr.g...rrr rrrrrr..rrr rrrrrrr.rrr ...rrrr.... ....rr.....',D)
        for x,y,q in((3,23,'b'),(20,23,'b'),(11,26,'o'),(4,31,'o'),(19,31,'o')): c.g(x,y,'.qq.qq. qqqqqqq .qqwqq. qqwwwqq .qqwqq. qqqqqqq .qq.qq.',dict(D,q=D[q]))
        c.where(lambda x,y:y==20 and x%3==0 and 2<x<27,O)
    if k=='even':           # two birds on a branch, four eggs under them
        c.g(1,4,'''
........rr....
.......rr.....
......bbbb....
.....bbbbbb...
.....bbkbbboo.
.....bbbbbbo..
....bbbbbbb...
b...bbwbbbb...
bb.bbwwwbbb...
bbbbbbwbbbb...
bobbbbbbbbb...
bbobbbbbbb....
.bbobbbbb.....
..bbbbbb......
...rrrr.......
....oo........
dddddddddddddd
....d....d....'''.replace('dddddddddddddd\n','dddddddddddddd\n'),D,D)
        for i,x in enumerate((3,9,16,22)): c.g(x,26,'..ww.. .wwww. wrwwrw wwrrww wrwwrw .wwww. ..ww..'.replace('r','rg'[i&1]),D)
        c.g(2,33,'dododododododododododododo .dodododododododododododo. ..dododododododododododo.. ....dodododododododododo..',D)
    if k=='number':         # the counting sampler: ten rows of threads on a hoop
        c.E('d29a58',14.5,18,13); c.E(PA,14.5,18,11); c.R('8a4a28',12,3,6,3); c.R(O,14,2,2,4)
        word(c,'2 4',9,10,R); word(c,'6 8',9,19,B); 
        for x in range(6,24,2): c.px(x,18-0,O)
        for i in range(9): c.R([R,B,GR][i%3],3+i*3-(i>4),33+(i%2),2,5)
        c.L('9aa4b0',(20,24),(27,31)); c.L(R,(20,24),(17,27)); word(c,'10',11,33-5+0,GR) if 0 else None
    if k=='fib':            # a ram: horns of 2, 3, 5, 8 stitches
        c.g(1,4,'''
....yyyyyy....
..yyyyyyyyyy..
.yyyddddddyyyw
.yydddddddddyw
yyydd.yyyddyww
yydd.yyyyydyww
yydd.yydyydwww
yydd.yydddwwww
yydd..yyywwkww
yyydd....wwwww
.yyddd...wwwww
.yyyddddd.wwww
..yyyyyyy.wwwr
....yyyyy.wwwk
...........www
.....wwwwwwwww
...wwwwwwwwwww
..wwwbwwwbwwww
..wwbwbwbwbwww
..wwwbwwwbwwwb
...wwwwwwwwwww''',D,D)
        c.R(R,2,27,26,11); c.R(O,2,27,26,1); c.R(O,2,37,26,1); [c.glyph(D47[q],4+i*6,29,WW) for i,q in enumerate('2358')]
    return c.done()
def foot(c): c.R(O,1,30,28,1); c.R(B,1,31,28,10)
def tarot(k):
    c=Card(R); c.where(lambda x,y:x%4==0 and y%4==0,'a01a28')
    if k=='gambler':
        c.g(3,2,'''
.....kkkkkkk
....kkkkkkkk
....kkkkgkkk
....kkkgggkk
....oooooooo
kkkkkkkkkkkk
.kkkkkkkkkkk
...kssssssss
...ksskkssss
...kssssssss
...sssskkkkk
....skkkkkss
....ssssssss
.....sssssss
...ggggggggg
..ggggoggggo
.ggggggggggg''',D,D)
        for x,y,q in((4,20,R),(11,20,B),(18,20,R)): c.R('2a2030',x-1,y-1,9,11); c.R(WW,x,y,7,10); c.glyph(S7[0 if q==R else 1],x,y+2,q)
    if k=='angel':
        c.g(3,2,'''
.......ooooo
......o.....
.......ooooo
........yyyy
.......yyyyy
......yyssss
w.....yskkss
www...ysssss
wwwww.yssssr
wbwwwwyyssss
wwbwwww..sss
wwwbwwwbbbbb
.wwwbwwbwbbb
.bwwwwbwwwbb
.wbwwwbbwbbo
..wwbwbbbboo
..wwwbbbbbbo
...wwbbwbbbb
....bbwwwbbb
....bbbwbbbw
...bbbbbbbww
...bbwbbbbbw
..bbwwwbbbbb
..bbbwbbbbbb
..oooooooooo
..bwbwbwbwbw
...bbbbbbbbb''',D,D)
    if k=='sun':
        c.g(2,2,'''
............o
............o
...o.......oo
...oo......oo
...ooo..o..oo
....ooo.ooooo
.....oooyyyyy
o.....oyyyyyy
ooo...yyyyyyy
.oooooyyyyyyy
..oooyyykkkyy
....oyyyyyyyy
...ooyyyykkyy
.ooooyyyyyyyy
ooooyyrryyyyy
...ooyrryyyyr
....oyyyyyyyy
..oooyyyyyrrr
.ooooyyyyyyrr
oo...oyyyyyyy
.....ooyyyyyy
....ooooyyyyy
...ooo.oooooo
...oo...o..oo
...o.......oo
............o''',D,D)
    foot(c); return c.done()
def upgrade():
    c=Card(GR); c.where(lambda x,y:x%4==0 and y%4==0,'28603e')
    for i,(x,y) in enumerate(((2,7),(9,3),(15,3),(21,7))): c.R(GR,x-1,y-1,8,15); c.R(WW,x,y,7,15); c.glyph(S7[i],x,y+3,INK[i])
    c.g(5,15,'''
....sss.sss........
....sss.sss........
.ss.sss.sss.ss.....
.sssssssssssss.sss.
.sssssssssssssssss.
..sssssssssssssss..
..ssssssssssssss...
...ssssssssssss....
....ssssssssss.....
....rwrwrwrwrw.....
...rrrrrrrrrrrr....
...rryrrryrrryr....
...ryyyryyyryyy....
...rryrrryrrryr....
...rrrrrrrrrrrr....''',D); foot(c); return c.done()
def back():
    c=cloth(); f=lambda x,y:(abs((x-15)%12-6)+abs((y-21)%12-6)); q=lambda x,y:3<=x<27 and 3<=y<39
    c.where(lambda x,y:2<=x<28 and 2<=y<40,R); c.where(lambda x,y:q(x,y) and f(x,y)==5,PA); c.where(lambda x,y:q(x,y) and f(x,y)<=2,O); c.where(lambda x,y:q(x,y) and f(x,y)>=9,B); return c.done()
if __name__=='__main__': import embroidery; look(embroidery,sys.argv[1])
