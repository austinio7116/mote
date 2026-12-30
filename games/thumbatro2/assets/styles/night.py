"""NIGHT SKY: gold on night blue, bold flat shapes. The courts are lights of the sky: sun, moon, star; ringed planet, night, comet; eclipse, dawn, lantern; storm, rain, stargazer."""
from kit import *
N='12163a'; G='e6b650'; W='fff3cc'; R='f0566c'; B='3a4c9c'; L_='6fb4f0'; O='f59a3c'; V='8a5cc8'; INK=[R,'dfe6f6',O,L_]
PA=N; TITLE='Night sky'; PAPERS=[N]; EDGE=G; PATTERN=3; PACK=('3a4c9c',G,N)
TINT=[N,'1c3c78','5a1c40',N,'3c4660','5c4414',N]; RARE=['3c1c50','1c3c5c','1c4848','4a3418']
LOOK=dict(table='4a2050',mark='552a5c',panel=N,sel=B,base=B,mult='d23c58',gold='ffd878',dim='c8a4cc',night='0a0c22',white=W,blue='9cd0ff',red='ffa0ac')
D=dict(g=G,n=N,w=W,r=R,b=B,l=L_,o=O,v=V,d=INK[1])
def index(c,r,s): c.glyph(RANKS[r],2,3,INK[s]); c.glyph(S7[s],2,14,INK[s])
C={}
C['K',1]='''
..........
...g..g..g
...gg.gg.g
...ggggggg
...grggrgg
...ggggggg
....vvvvvv
...vvvvvvv
..vvvvvvvv
..vvnnnvvv
..vvwwnvvv
..vvwwnvvv
g.vvvvvvvn
gggvvvvvnn
dggggvvvvv
.ddggggggg
...dddgggg
..vvvddddd
..vvvvnnnn
...vvvvvvv
....vvvvvv
......vvvv
..........
....dddddd
..dddddddd
.dddbddddg
.ddbbbdddg
ddddbddddg
dddddddbdg
dddbdddbbg
ddbbbddbdg
dddbdddddg
dddddddbdg
dddddddddg'''
C['K',2]='''
....o....o
.o..oo..oo
.oo.oo..oo
..ooooo.oo
...ooooooo
oo.ooooooo
.ooooonnnn
..ooonnnnn
.ooonnnnnn
ooonnnnnnn
.oonnwwwnn
oonnnnwwnn
.oonnnnnnn
.oonnnnnnn
oonnnnnnnn
.oonnwnnnn
.ooonwwnnw
ooooonwwww
...ooonnnn
..ooooonnn
.ooo.ooooo
.o..oo.ooo
....o..o.o
.........o
...bbbbb..
.bbbbbbbbo
bbbbobbbbo
bbbbbbbbbo
bbobbbobbo
bbbbbbbbbo
bbbbobbbbo
bobbbbbobo
bbbbbbbbbo
bbbbobbbbo'''
C['K',3]='''
.....g...g
.....gg.gg
.....ggggg
....llllll
.llllwwwll
llwwllwwww
lwwwwwwwww
lwwwwwwwww
llwwwwwwww
.lwnnnnwww
..wwwnnnww
..wwwnnwww
.wwwwwwwww
wwwwwwwnnw
wwwwwwwwww
.wwwwnnnnn
wwwwwwnnnn
wwlwwwwwww
.wllwwwwww
.wwlwwlwww
..wwwwlwww
..lwwwllww
...lwwwlww
.....wwwww
.bbb..lwww
bbbbbb..ww
bbgbbbbb.w
bbbbbgbbbb
bgbbbbbbbg
bbbbgbbbbg
bbbbbbbgbg
bbgbbbbbbg
bbbbbgbbbg
bbbbbbbbbg'''
C['Q',1]='''
.........g
...g.....g
...gg...gg
....ggggww
..vvvgggww
.vvvvvvggg
.vvvvvvvvv
vvwvvddddd
vvvvdddddd
vvvddddddd
vvvdnnnddd
vwvddnnddd
vvvddddddd
vvvddddddn
vvvrddddrr
vvvvdddddr
vvvvvddddd
vvwv..dddd
vvvvv..ddd
vvvvgggggg
vwv.vvvgvg
vvv.vvvvgv
vvv..vvvvv
.vvv..gggg
.vv..vvvvv
.v..vvvwvv
....vvvvvv
...vvwvvvw
...vvvvvvv
..vvvvvvvv
..vvvwvvwv
.vvvvvvvvv
.vvwvvvvvw
vvvvvvvvvv'''
C['Q',2]='''
.........o
..o......o
..oo..o.oo
...oo.oooo
o..ooooooo
ooooogggoo
.ooooggggg
..oogggggg
oooggwwwww
.ooggwwwww
..ogwwwwww
.oggwnnwww
oogwnwwnww
ooggwwwwww
.oggwwwwwn
.ooggwwwrr
oo.ggwwwwr
.o..gwwwww
.....wwwww
.......www
...rrroooo
..rrrrrooo
..rrrrrrrr
.ww.rrrrrr
.ww..ooooo
...rrrrrrr
..rrrrrrrr
lllllrrrrr
wwllllllrr
llllwwwlll
lllllllwww
wwwlllllll
llllwwwlll
llllllllww'''
C['Q',3]='''
......g..g
......gg.g
....lggggg
..lllllwww
.lllwwwwww
llwwwwwwww
lwwwwwwwww
llwwwddddd
.lllwddddd
lllwdddddd
llwwdnnndd
lwwddddddd
llwwdddddd
.llwdddddn
llwwrdddrr
lwww.ddddr
.lwww.dddd
..lll..ddd
..l...wwdd
.l..llllww
...lllllll
.dd.llllll
.dd..wwwww
....llllll
...llwllll
...lwwllll
..llwwllwl
..lllllwwl
.lllllllww
.lwllllllw
.wwllwllll
lwwlwwlllw
llllwwllww
llllllllww'''
for k in C: check(C[k],10); assert len(C[k].strip().split('\n'))==34,(k,len(C[k].strip().split('\n')))
STAR='...g... ...g... ggggggg .ggggg. ..ggg.. .gg.gg. .g...g.'
HELD={('J',0):(STAR+' ....... ...w... ....... ...w...',2,25),
('K',1):('...g... ..ggg.. .vvvvv. vvvvvvv gvvvvvg dgggggd .vvvvv. ..vvv.. ...g... ...g... ...g... ..ggg..',2,25),('Q',1):('..ggg.. .g...g. .ggggg. .gwwwg. gwwowwg gwooowg gwooowg gwwowwg .ggggg. ...g... ..ggg..',2,25),('J',1):('.....ww ....www ...www. ..ww... .dd.... .dd.... dd..... d...... d......',2,25),
('K',2):('..ooo.. .onnno. onnnnno onnnnno onnnnno .onnno. ..ooo.. ...o... ...o... ...o... ...o... ..ooo..',2,25),('Q',2):('...o... .o.o.o. ..ggg.. o.ggg.o ggggggg lllllll ....... lll.lll ....... .lllll.',2,25),('J',2):('...g... ...g... .g...g. ..www.. g.www.g ..www.. .g...g. ...g... ...g...',2,25),
('K',3):('....gg. ...gg.. ..gg... .gggggg gggggg. ...gg.. ..gg... .gg.... .g..... g......',2,25),('Q',3):('...l... ...l... ..lll.. ..lll.. .lllll. .lwlll. .lwlll. .llwll. ..lll..',2,25),('J',3):('...g... ..g.g.. .g...g. g..g..g ggggggg g..g..g .g...g. ..g.g.. ...g...',2,25)}
def court(r,s=0):
    c=Card(N,G)
    if (r,s) in C: c.g(9,3,C[r,s],D,D,odd=1)
    if (r,s)==('K',0):      # as approved: the sun
        c.g(9,2,'''
.........g
.g.......g
..g...g..g
..gg..g..g
...gg.gg.g
....g.gg.g
.....ggggg
.gg.gggggg
..ggggnngg
...ggggggn
...ggnnngn
.ggggggggn
...ggggggn
...ggggggn
.ggggggnnn
.g.ggggggg
...gggnnnn
..g.gggggg
.g.g.ggggg
...g.g.ggg
..g.g..g.g
....g.g..g
......g..g''',dict(g=G,n=N),dict(g=G,n=N),odd=1)
        c.P(R,(9,39),(14,26),(22,26),(27,39))
        for x in(12,15,18,21,24): c.L(G,(x,38),(x,34 if x!=18 else 28))
        c.L(G,(6,24),(6,38)); c.g(4,22,'..g.. .ggg. ggngg .ggg. ..g..',dict(g=G,n=R))
    if (r,s)==('Q',0):      # as approved: a face in the horns of the moon
        c.where(lambda x,y:(x-18)**2+(y-13)**2<=98 and (x-18)**2+(y-9.5)**2>60 and 9<x<27,W)
        c.g(13,6,'''
...g.
..ggg
.nnnn
nnwww
nwwww
nwnnw
nwwww
nwwww
nwwrr
nnwww
.nnww
..nww
..nww'''.replace('n','b'),dict(g=G,n=N,w=W,r=R,b=B),dict(g=G,n=N,w=W,r=R,b=B))
        c.P(R,(16,24),(20,24),(27,39),(9,39))
        for x,y in((18,29),(15,34),(21,34),(18,38)): c.g(x-1,y-1,'.g. ggg .g.',dict(g=G))
        c.g(3,23,'..w.. ..w.. wwwww .www. .w.w.',dict(w=W)); c.L(G,(5,29),(5,38))
    if (r,s)==('J',0):      # the star walks: five long points, red boots
        c.g(9,3,'''
.........g
.........g
........gg
........gg
........gg
.......ggg
.......ggg
gggggggggg
.ggggggggg
..gggggggg
...ggnnngg
....gnwngg
....gnnngg
....gggggg
....ggrggn
...ggggggg
...ggggggn
...ggggggg
..gggggggg
..gggggggg
..ggggg.gg
.ggggg...g
.gggg.....
.ggg......
.rrr......
.rrr......
rrrr......
..........
.bbbbbbbbb
bbbbbbbbbb
bbbwbbbbbb
bbbbbbbwbb
bbbbbbbbbb
bwbbbwbbbb''',D,D,odd=1)
    if (r,s)==('J',1):      # the comet dives, its tail behind
        c.g(9,2,'''
...............ddd.
.............ddddd.
...........dddwdd..
....d....dddwwdd...
...dd..dddwwddd....
...d.ddddwwwdd..dd.
..dddddwwwwdd.ddd..
..ddddwwwwwdddddd..
.ddddwwwwwwdddwdd..
.dddwwwwwwwwwwdd...
.ddwwwwwwwwwwdd....
.ddwwwwwwwwwdddd...
ddwwwnnwwwnnwddddd.
ddwwwnnwwwnnwwwdd..
ddwwwwwwwwwwwwdd...
ddwwrwwwwwwwrwdd...
.dwwrwwnnnwwrwd....
.ddwwwwrrrwwwdd....
..ddwwwwwwwwdd.....
...dddwwwwddd......
.....dddddd........''',D)
        for y,w in((27,8),(30,14),(33,19),(36,19)):
            c.R(V,18-w//2,y,w+w%2,2)
        for x,y in((12,33),(17,30),(23,36),(15,37),(20,33)): c.px(x,y,G)
    if (r,s)==('J',2):      # the lamplighter: a cloak full of stars, the evening star in the lamp on the staff
        c.g(9,3,'''
...............g...
..............ggg..
.............ggggg.
............gwwwwwg
...oooo.....gwwowwg
..oooooo....gwooowg
.oooooooo...gwooowg
.oggggggo...gwwowwg
ooooooooooo.gwwwwwg
..bwwwwwb....ggggg.
..bwwwwwb.....ggg..
..bnwwwnb......o...
..bnwwwnb......o...
..brwwwrb......o...
..bbwnwbb......o...
...bwwwb.......o...
..ggggggg......o...
.rrrrrrrrr....www..
.rrrrrrrrrrrrrwww..
rrrgrrrrrrrrrrwww..
rrgggrrrrrrrr..o...
rrrgrrrrgrr....o...
rrrrrrrgggr....o...
rrrrrrrrgrr....o...
rrrgrrrrrrr....o...
rrgggrrrrrr....o...
rrrgrrrgrrr....o...
rrrrrrgggrr....o...
rrrrrrrgrrr....o...
rrrrrrrrrrr....o...
...bb.bb.......o...
...bb.bb.......o...
..ooo.ooo......o...''',D)
    if (r,s)==('J',3):      # the stargazer and the telescope
        c.g(9,3,'''
...............g...
..............ggg..
...g...........g...
..ggg..............
...g........gg.....
..........ggggg....
....llllgggggbg....
...lllllllggbb.....
..llllllllgg.......
..lllllllll........
.gggggggggg........
...bwwwnwgg........
..bbwwnnggg........
..bbwwwwgg.........
...bwwwwww.........
...bbwwwrr.........
.....wwww..........
...lllllll.........
..lllllllll........
.lllllllllll.......
.llllglllllll......
.lllllll.lllww.....
.lllglll..ll.g.....
.lllllll.....gg....
.lllglll....g.g....
.lllllll....g..g...
.ggggggg...g...g...
.lllllll...g....g..
.bbbbbbb...g....g..
.bbb.bbb..g.....g..
.bbb.bbb..g......g.
.bbb.bbb..g......g.
.ggg.ggg.g........g
.gggggggg.........g''',D)
    index(c,r,s)
    if (r,s) in HELD: t,x,y=HELD[r,s]; c.g(x,y,t,D)
    return c.done()
def number(r,s):
    c=Card(N,G); index(c,r,s); k=INK[s]
    if r!='A': c.glyph(S13[s],12,19,k); c.g(25,3,'.g. ggg .g.',D); return c.done()
    for x,y,w,q in((18,4,1,8),(18,31,1,8)): c.R(G,x,y,w,q)       # the ace shines
    for m in(0,1):
        for a,b in(((13,6),(15,12)),((13,36),(15,31))): c.L(G,*[(36-x if m else x,y) for x,y in(a,b)])
    for x,y in((26,7),(10,35),(26,35)): c.R(W,x-1,y,3,1); c.R(W,x,y-1,1,3)
    c.glyph(S13[s],12,15,k); return c.done()
def star5(c,x,y,q): c.g(x,y,'..q.. ..q.. qqqqq .qqq. .q.q.',dict(q=q))
def joker(k):
    c=Card(N,G)
    if k=='base':           # the moon jester sits on a pile of blue blocks
        c.g(3,3,'''
....rrrr................
..rrrrrrrr..............
.rrr.rrrrrr.............
.rr..rrrrrrr............
.gg..wwwwwww............
....wwwwww...g..........
...wwwwww...ggg.........
...wwnnw.....g..........
...wwwnw................
..wwwwwwww..............
..wwwwwwwww.......g.....
..wwrwwww........ggg....
...wwwwrr.........g.....
...wwwwww....w..........
....wwwwwwwwww..........
.....wwwwwwww...........
.......wwww.............''',D)
        for x,y,q in((3,33,L_),(12,33,B),(21,33,L_),(7,27,B),(16,27,L_),(11,21,B)): c.R(q,x,y,8,5) if x<21 else c.R(q,x,y,6,5)
        for x,y in((6,35),(15,35),(23,35),(10,29),(19,29),(14,23)): c.g(x,y-1,'.w. www .w.',D)
    if k=='mult':           # two comets cross under the jester
        for m in(0,1):
            q=[G,L_][m]
            for i in range(16):
                for u in(0,1,2): x=5+i+u; c.px(29-x if m else x,20+i,q)
            c.g(20 if not m else 2,31,'...w... ...w... wwwwwww .wwwww. ..www.. .ww.ww. .w...w.',D)
        c.R(G,11,19,8,2); c.g(3,3,'''
....rrrr....
..rrrrrrrr..
.rrrrrrrrrrr
rrr.rrrrrrrr
rr...rrrrrrr
gg...ggggggg
gg...wwwwwww
.....wwwwwww
.....wnnwwww
.....wnnwwww
.....wwwwwww
.....rwwwwww
.....rrwwwnn
......wwwwww
.......wwwww
......wwwwww
........gggg'''.replace('.gg.gg\n','.gg.gg\n'),D,dict(D,r=L_))
        c.g(13,18,'rrrr .rr.',D)
    if k=='rare':           # the ringed planet, each ring another colour
        c.E(V,14.5,17,8.6); 
        for q,a in((R,12.4),(O,11.2),(G,10),(L_,8.8)):
            for t in range(200):
                z=t*math.pi/200; x=14.5+a*math.cos(z); y=19.5+a*.42*math.sin(z); c.px(round(x),round(y),q); c.px(round(x),round(y)+1 if a>9 else round(y),q)
        c.R(W,9,13,3,3); c.R(W,17,13,3,3); c.R(N,10,14,2,2); c.R(N,18,14,2,2); c.R(N,13,18,4,1)
        c.g(5,3,'...rrr.... ..rrrrrrr. .rrrrrrrrr .rr.rrrrrr rr...rrrrr gg...ggggg gg...ggggg',D,dict(D,r=L_)); 
        c.g(4,31,'..w.. ..w.. wwwww ..w.. ..w..',D); c.g(20,31,'r...r .r.r. ..r.. .r.r. r...r',D); star5(c,12,33,G)
    if k=='ace':            # a compass draws the A among the stars
        for m in(0,1):
            for i in range(27):
                x=12.6-i*.33; 
                for u in(0,1,2): X=round(x)+u; c.px(29-X if m else X,8+i,G)
        c.R(G,8,24,14,3); c.g(5,1,'''
....rrr...
..rrrrrrrr
.rrr.rrrrr
.rr..rrrrr
.gg..ggggg
.....wwwww
.....wnnww
.....wwwww
.....wwrrr
......wwww''',D,dict(D,r=L_))
        for x,y in((1,33),(22,33)): c.g(x,y,'...w... ..www.. wwwwwww ..www.. ...w...'if 0 else '..w... ..w... wwwwww .wwww. ..ww.. .w..w.',D)
        c.g(11,29,'.rr..rr. rrrrrrrr rrrrrrrr .rrrrrr. ..rrrr.. ...rr...',D)
    if k=='odd':            # one, three and five stars, joined by lines
        c.L(B,(6,14),(14,9)); c.L(B,(14,9),(23,15)); c.L(B,(5,34),(10,25)); c.L(B,(10,25),(16,33)); c.L(B,(16,33),(21,24)); c.L(B,(21,24),(25,34))
        for x,y,q in((14,9,G),(6,14,G),(23,15,G),(5,34,R),(10,25,R),(16,33,R),(21,24,R),(25,34,R)): c.g(x-3,y-3,'...q... ...q... qqqqqqq .qqqqq. ..qqq.. .qq.qq. .q...q.',dict(q=q))
        c.g(1,2,'....... ',D); star5(c,24,3,W)
    if k=='even':           # the twins
        def twin(x,q,fl): c.g(x,4,'''
....qqq.....
..qqqqqqq...
.qqq.qqqqq..
.qq..qqqqqq.
.gg..gggggg.
.....wwwwww.
.....wnwwnw.
.....wwwwww.
.....wwwrrw.
......wwww..
.....ggggg..
....qqqqqqq.
...qqqqqqqqq
..qqqqqqqqqw
..qq.qqgqqqw
..qq.qqqqq..
..ww.gggggg.
.....qqqqqq.
....qqqqgqq.
....qqgqqqq.
....qqqqqqq.
....qqqq.qqq
....www..www
....gggg.ggg''',dict(D,q=q),flip=fl)
        twin(2,R,0); twin(16,L_,1); 
        for x in(2,9,16,23): c.g(x,32,'..w.. ..w.. wwwww .www. .w.w.',D)
        c.R(N,3,33,1,1) if 0 else None
    if k=='number':         # nine moons, from two to ten: waxing, full, waning
        M=dict(c='..bbw.. .bbbww. bbbbbww bbbbbww bbbbbww .bbbww. ..bbw..',h='..bww.. .bbwww. bbbwwww bbbwwww bbbwwww .bbwww. ..bww..',g='..www.. .bwwww. bbwwwww bbwwwww bbwwwww .bwwww. ..www..',f='..www.. .wwwww. wwwwwww wwwwwww wwwwwww .wwwww. ..www..',F='..ggg.. .ggggg. gnggngg ggggggg grrrrrg .ggggg. ..ggg..'.replace('gnggngg','gngggng').replace('grrrrrg','ggrrrgg'))
        for i,q in enumerate('chgfFfghc'): c.g(2+i%3*9 if 0 else 3+i%3*9-(i%3>1),4+i//3*9,M[q],D,flip=i>4)
        word(c,'2-10',7,32,G)
    if k=='face':           # half sun, half moon, one crown
        c.g(1,4,'''
......g...g...
...g..gg..gggg
...gg.gggggggg
....gggggggggg
.g..gggggggggg
.gggrrrrrrrrrr
..gggggggggggg
...ggggggggggg
ggggnnnnnngggg
.gggnnnnnngggg
..gggnwwnggggg
..gggnnnngggnn
ggggggggggggnn
.gggrrgggggggn
..ggrrggggggnn
..gggggggggggg
gggggggggnnnnn
.ggggggggrrrrr
...ggggggrrrrr
..gggggggggggg
..ggg.gggggggg
..gg..gggggggg
..g..gggg..ggg
.....ggg...ggg
.....gg....ggg
.....g......gg
............gg''',D,dict(D,g=L_,r=W,w=W)); star5(c,3,33,G); star5(c,22,33,L_)
    if k=='fib':            # the spiral of the stars
        for m,q in((0,G),(1,L_)):
            t=0
            while t<5.9:
                a=2+1.85*t; w=2.2 if t<4.6 else 2.2-(t-4.6)*1.1; x,y=14.5+a*math.cos(t+m*math.pi),16+a*math.sin(t+m*math.pi)
                c.where(lambda i,j:(i-x)**2+(j-y)**2<=w*w and 2<=i<28 and 2<=j<31,q)
                t+=.12
        c.E(W,14.5,16,2.6)
        for i,(q,k2) in enumerate(zip('2358',(R,G,L_,O))): c.glyph(D47[q],4+i*6,32,k2)
    return c.done()
def tarot(k):
    c=Card(B,G)
    if k=='gambler':        # the hat with the moon in it
        c.g(3,3,'''
......nnnnnn
.....nnnnnnn
.....nnnwwnn
.....nnwwnnn
.....nnnwwnn
.....rrrrrrr
.nnnnnnnnnnn
nnnnnnnnnnnn
....wwwwwwww
....wnnnwwww
....wwnnwwww
....wwwwwwww
....wwgggggg
...ggggwwwww
....wwwwwwww
.....wwwwwww''',D,D)
        c.where(lambda x,y:3<=x<27 and y in(5,6,7) and x>14 and c.p[x,y]==h(W),N)
        for x,y,q in((4,19,R),(11,20,N),(18,19,R)): c.R(N,x-1,y-1,9,11); c.R(W,x,y,7,10); c.glyph(S5[0 if q==R else 1],x+1,y+3,q)
    if k=='angel':
        c.g(3,3,'''
.......ggggg
......gg....
.......ggggg
............
........oooo
.......ooooo
w......owwww
ww.....ownnw
www....owwww
wwww...owwrr
wwwww...wwww
wwwwww...www
nwwwwwwrrrrr
wnwwwwrrrrrr
wwnwwwrrrrrg
.wwnwwwrrrrg
nwwwnwwrrrrg
.nwwwnwrrrrg
..nwwwrrrrrg
...nwrrrrrrg
....rrrrrrrg
...rrrrrrrrg
..rrrrrrrrrg
..gggggggggg
....ww..ww..
....ww..ww..''',D,D)
    if k=='sun':
        for i in range(16):
            t=i*math.pi/8; a=15 if i%2 else 13
            for z in range(18,a*2): x,y=round(14.5+z/2*math.cos(t)),round(16.5+z/2*math.sin(t)); c.px(x,y,O if i%2 else G); c.px(x+(1 if abs(math.sin(t))>.7 else 0),y+(1 if abs(math.sin(t))<=.7 else 0),O if i%2 else G)
        c.E(G,14.5,16,9); c.g(8,11,'nnnn... .nwn... .nnn... ....... rr....n rr.nnnn ....nnn ....rrr',D,D)
    c.where(lambda x,y:y>=31 or y==0,N); c.R(G,1,30,28,1); c.edge=G; return c.done()
def upgrade():
    c=Card('1f6a74',G)
    for i,(x,y) in enumerate(((2,7),(9,3),(15,3),(21,7))): c.R('1f6a74',x-1,y-1,8,15); c.R(W,x,y,7,15); c.glyph(S5[i],x+1,y+2,[R,N,'d06a14',B][i])
    c.g(5,13,'''
....www..www........
....www..www........
....www..www........
....www..www..ww....
.ww.www..www.www....
.wwwwww..wwwwwww....
..wwwwwwwwwwwwww....
..wwwwwwwwwwwwww....
...wwwwwwwwwwww.....
....wwwwwwwwww......
....gggggggggg......
...rrrrrrrrrrrr.....
..rrrgrrrgrrrgrr....
..rrrrrrrrrrrrrr....
..rrgrrrgrrrgrrr....
..rrrrrrrrrrrrrr....
..rrrrrrrrrrrrrr....''',D)
    c.where(lambda x,y:y>=31,N); c.R(G,1,30,28,1); return c.done()
def back():
    c=Card(B,G); c.R(N,2,2,26,38); c.R(B,4,4,22,34); c.E(N,14.5,20.5,9.6); c.E(G,14.5,20.5,7.6); c.where(lambda x,y:(x-17.8)**2+(y-19)**2<=34,N)
    c.g(16,17,'...w... ...w... wwwwwww .wwwww. ..www.. .ww.ww. .w...w.' if 0 else '..w.. ..w.. wwwww .www. .w.w.',D)
    for x,y in((5,5),(20,5),(5,32),(20,32)): star5(c,x,y,G)
    for x,y in((13,6),(13,33)): c.g(x,y,'.gg. gggg .gg.',D)
    return c.done()
if __name__=='__main__': import night; look(night,sys.argv[1])
