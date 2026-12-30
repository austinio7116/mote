"""ANIMALS: block prints in black, red and gold on paper, with slate for the clubs. A different animal on every court card and joker."""
from kit import *
PA='f2e7cd'; K='1c1a20'; R='cc3420'; G='dd9f22'; B='35506e'; INK=[R,K,'b8741a',B]; WW='fffaf0'
TITLE='Animals'; PAPERS=[PA]; EDGE=None; PATTERN=2; PACK=(K,R,G)
TINT=[PA,'bcd4e6','f0b8a8',PA,'bcc4c8','eccb72',PA]; RARE=['f0c4b8','cfdcb4','bcd4e6','f0dc9c']
LOOK=dict(table='35506e',mark='3f5c7c',panel=K,sel=R,base=G,mult=R,gold='f2c04c',dim='b6c4d2',night=K,white=WW,blue='a4d4f8',red='ffac98')
def index(c,r,s): c.glyph(RANKS[r],2,3,INK[s]); c.glyph(S7[s],2,14,INK[s])
C={}
C['K',0]='''
k...k.....
k..kk..k..
kk.k..kk..
.kkk..k...
..kkk.k...
...kkkk...
....kkkk..
......kkk.
.......kk.
........kr
kk.....krr
kkkk..kkkk
.kkkkkkkkk
...kkkkkkk
....kwkkkk
....kwwkkk
.....kkkkk
.....kkkkk
.....kkkkk
......kkkk
......kwkk
......kkkk
.......kkk
.....k..kk
...kkkkk.k
..rrkkkkkk
.rrrrkkkkk
rrrrrrkkkk
rrgrrrrkkk
rrrrrrrrkk
rrrrrgrrrr
rrgrrrrrgg
rrrrrrrrgg
rrrrrgrrrr
rrgrrrrrrr
rrrrrrrrrr
rrrrrgrrrr
rrgrrrrrrr'''
C['K',1]='''
..........
......g..g
......gg.g
......gggg
.k....gggg
.kk...gggg
.kkk..kkkk
.kwkk.kkkk
.kwwkkkkkk
.kwwkkkkkk
.kkkkkkkkk
.kkkkkkkkk
kkkkkkkkkk
kkkggkkkkk
kkkkggkkkk
kkkkkkkkkk
kkwkkkkkkk
.kwwkkkkkk
.kwwwkkkkk
kkwwwwkkkk
kkkwwwwkkk
.kkkwwwkkk
kkk.wwwwkk
kkkk.wwwww
kkkkk.wwww
rkkkkk.www
rrrkkkk.ww
rrrrkkkk..
rwrrrkkkkk
rrrrrrkkkk
rrrwrrrkkk
rrrrrrrrgg
rwrrrwrrgg
rrrrrrrrrr
rrrwrrrwrr
rrrrrrrrrr
rwrrrwrrrw
rrrrrrrrrr'''
C['K',2]='''
.........r
......r.rr
......rrrr
......rrrr
.....gg..g
...gggg..g
.g.ggggggg
.ggggggggg
ggg.gggggg
.ggggkkkkk
gggkkkggkk
.ggkggggkk
gg.kggggkg
ggkkgggggg
.gkgkkgggg
ggkggkkggg
.gkggggggk
ggkkgggggk
ggggkggkkk
.gggkgggkk
ggg.kggggk
.gggkkgkkk
.gggggkggg
..gggggkkk
...ggggggg
.r.g.ggggg
rrrr..g.gg
rrrrrr..g.
rrkrrrrr..
rrrrrrrrrr
rrrrrkrrrr
rrkrrrrrgg
rrrrrrrrgg
rrrrrkrrrr
rrkrrrrrrr
rrrrrrrrrr
rrrrrkrrrr
rrkrrrrrrr'''
C['K',3]='''
w.........
ww........
ww.....g.g
www....ggg
.www...ggg
.wwwww.ggg
..wwwwwkkk
...wwwkkkk
......kkkk
kkkk.kkkkk
.kkkkkkkkk
..kkkkkkkk
.....kkkkk
.....kwkkk
.....kwwkk
.....kkkkk
.....kkkkk
.....kkkkk
.....kwwww
....kwwwww
....wwkwww
....wwwwww
....wwwwgg
.....wwgww
......wwgg
...kk..www
.kkkkkk..k
kkkkkkkkkk
bbkkkkkkkk
bbbbkkkkkk
bgbbbbkkkk
bbbbbbbbgg
bbbgbbbbgg
bbbbbbbbbb
bgbbbgbbbb
bbbbbbbbbb
bbbgbbbgbb
bbbbbbbbbb'''
C['Q',1]='''
..........
........g.
......g.gg
......gggg
.k....gggg
.kk...gggg
.kkk..kkkk
.krkkkkkkk
.krrkkkkkk
.kkkkkkkkk
.kkkkkkkkk
.kkkgggkkk
.kkggkggkk
.kkkgkgkkk
.kkkkkkkkk
wwwkkkkkrr
.kkkkkkkkr
wwwkkkkkkk
..kkkkkkkk
...kkkkkkk
.....kkkkk
....rrrrrr
....rrrrgg
....kkkkgg
...kkkkkkk
...kkkkkkk
..kkkkkkkk
..kkkkkkkk
..kkkkwkkk
.kkkkkwkkk
.kkkkkwkkk
.kkkkkwkkk
.kkkkkwkkk
.kkkkkkkkk
.kkkkkkkkk
..kkkwkwk.
..........
..........'''
C['Q',2]='''
....gg....
...grrg.gg
...grkgg.g
.gg.gg.g.r
grrg.ggg.g
grkg.grrg.
.gg..grkgg
...gg.gg..
.ggrrg....
.grrkg...r
.ggrgg...k
gg.gg...kk
grrg...kkk
grkg...kwk
.gg....kkk
.gg.....kg
grrg.g.kkg
grkggg.kkk
.ggrkg.kkk
...ggg.kkk
.gg...kkkk
grrg..kkkk
grkg.kkkkk
.gg..kkkkk
.gggkkkwkk
.grrgkwkkk
.grkgkkkkw
..gggkkwkk
....gkwkkk
.....kkkkw
.....kkkkk
......kkkk
.......kkk
.......g..
.......g..
......gg..
kkkkkkkkkk
kkkkkkkkkk'''
C['J',1]='''
..........
..........
..........
.....k....
.....kk...
.....kkk.k
.....krkkk
.....krkkk
......kkkk
......kggk
......kkkk
.k.....kww
kk......kw
kkk.....kk
.kkk..kkkk
.kkkkkkkkk
.krkkkkrkk
kkrrkkrrkk
krrrkkrrkk
krrrkkrrkk
krrkkkkrkk
krrkkkkrkk
krkk.kkrkk
kkk...kkkk
kk.....kkk
k......kkk
........kk
........gg
.......g..
..........
..........
.....g....
.g..ggg..g
ggg..g..gg
.g.......g
..........
...g......
..........'''
HELD={('K',0):'k...k.k k..kk.k kk.k..k .kkk.kk ..kkkk. ...kkk. ....kk. ....kk. ....kk. ...rrr.',
('Q',0):'....ww. ...www. ..wwkw. .wwkww. .wkwww. wwkwww. wkwww.. wkww... .kw.... k...... k......'.replace('w','g'),
('J',0):'.....kk ...kkkg ..kkggg .kkggg. .kggg.. kkgg... kgg.... kg..... k...... k...... k......',
('K',1):'....kkk ...kkkk ..kkkk. .kkkk.. .rkk... rrr.... rgr.... rrr.... .r.....'[:0] or 'kkkkkkk kwkwkwk .w.w.w. ....... .r.r.r. .rrrrr. kkrrrkk kkkkkkk .kkkkk. ..kkk..',
('Q',1):'...g... ..ggg.. ....... .kkkkk. kkkkkkk kgkkkgk kkkkkkk kkkrkkk .kkkkk. ....... .rrrrr.'[:0] or '......r .....rr rrr.rrr rkrrrrr rrrrrrr rrrrrrr .rrr.rr .....rr ......r',
('J',1):'..ggg.. .gg.... gg..... gg..... gg..... gg..... .gg.... ..ggg.. ....... ....g.. ...ggg. ....g..',
('K',2):'...g... .g.g.g. ..ggg.. ggggggg ..ggg.. .g.g.g. ...g... ...k... ...k... ...k... ...k... ...k...',
('Q',2):'..ggg.. .ggggg. ggrrrgg ggrkrgg ggrrrgg .ggggg. ..ggg.. ...g... ...g... ...g... ...g... ...g... ...g...',
('J',2):'...k... ...k... .kkkkk. kkkkkkk kkkkkkk .rrrrr. .rrrrr. .rrrrr. ..rrr.. ..rrr.. ...r...',
('K',3):'kk...kk kk...kk .kk.kk. .kkkkk. ..kkk.. ..ggg.. .g...g. .g...g. .g...g. ..ggg..',
('Q',3):'.....g. ggg.ggg gkgggg. gggggg. .ggg.gg ......g ....... .bb.bb. b..b..b ....... .bb.bb. b..b..b',
('J',3):'..bbb.. .bbbbb. bbwbbbb bbbbbwb bbbbbbb ...w... ..www.. ..www.. ..www.. ..www..'}
D=dict(k=K,r=R,g=G,w=WW,b=B)
for k,t in C.items(): check(t,10); assert len(t.strip('\n').split('\n'))==38,k
SWAN='''
.............r.r.r......
.............rrrrr......
............wwwww.......
...........wwwwwww......
..........wwwkwwwww.....
........kkkwwwwwwww.....
.......kkkkww..wwww.....
......kkkk......www.....
................www.....
...............www......
..............www.......
.............www........
............www.........
...........wwww.........
..........wwww..........
..........wwww.......ww.
..........wwwww...wwwwww
..........wwwwwwwwwwwww.
.........wwwwwwkkwwwwwww
........wwwwwwkwwkkwwww.
........wwwwwwwkwwwkkww.
.........wwwwwwwkkwwww..
..........wwwwwwwwwww...'''
COCK='''
.........GG.GG............
.........GGGGG......ggg...
........kkkkk......ggggg..
.......kkwkkkk....ggkkkgg.
......ggkkkkkk...ggkkkkkg.
.....gggkkkkkkk..gkkggkkg.
........Gkkkkkk.gkkgggkkgg
.......GGkkkkkkkgkkg..gkkg
.......GG.kkkkkkkkgg..gkkg
..........kkkkkkkkg....kkg
..........kkkkkkkkk....kk.
.........kkkkkkkkkkk...k..
.........kkkkwwwwkkkk.....
.........kkkwkkkkwkkk.....
.........kkkkwwwwkkkk.....
.........kkkwkkkkwkkk.....
..........kkkwwwwkkk......
...........kkkkkkkk.......
............kkkkkk........
.............kk.kk........
.............g...g........
.............g...g........
.............g...g........
............gg..gg........'''
SQUIRREL='''
...........rrrr...
..........rrrrrr..
.........rrrrrrrr.
.........rrr.rrrr.
...k.....rr...rrrr
..kk..........rrrr
.kkkk.........rrrr
kkwkkk.......rrrrr
kkkkkk......rrrrr.
.kkkkk.....rrrrrr.
...kkkk...rrrrrr..
..kkkkkk..rrrrr...
gk.kkkkkk.rrrrr...
ggkkwkkkk.rrrrr...
gg.kwwkkkkrrrrrr..
...kwwkkkkk.rrrr..
...kwwkkkkkkrrrrr.
...kwwkkkkkkkrrrr.
....kwkkkkkkkrrrr.
....kkkkkkkkkrrr..
...kkkkkkkkkkr....
..kkkk.kkkkkk.....'''
HERON='''
...........r......
..........rr......
......wwwwr.......
.....wwwwww.......
kkkkkwkwwwww......
..kkkkwwwwww......
.......ww.ww......
...........ww.....
...........ww.....
..........ww......
.........ww.......
........ww........
........ww........
.......wwww.......
.......wwwwwww....
.......wwwwwwwww..
.......wwwbbbwwwww
........wwwwbbbbww
........wwwwwwbbbb
.........wwwwwwbbb
..........wwwwww..
...........k.k....
...........k.k....
...........k.k....
...........k.k....
...........k.kk...
...........k..k...
...........k..k...
...........kk.k...
...........k..k...
...........k..k...'''
HEDGE='''
.......k..k..k....
.....k.k.kk.kk.k..
....kk.kkkkkkk.kk.
..k.kkkkkkkkkkkkk.
..kkkkkkwkkwkkkk.k
.kkkkwkkkkkkkkkkkk
..kkkkkkkwkkwkkkk.
.kkkwkkkkkkkkkwkkk
..kkkkkwkkwkkkkkkk
.ggkkkkkkkkkkkkkk.
.gggggkkkkwkkwkkkk
ggkgggggkkkkkkkkkk
gggggggggkkkkkkkk.
kggggggggggggggkk.
..gggggggggggggg..
....gg..gg..gg....'''
def ground(c,y,k,cut):
    c.R(k,10,y,19,40-y)
    for i in range(5): c.R(cut,11+i*4,y+3,1,2); c.R(cut,13+i*4,y+5,1,2) if i<4 else 0
def court(r,s=0):
    c=Card(PA); D1=dict(D)
    if (r,s) not in(('K',2),('K',1),('Q',1),('Q',2),('J',3)): c.E({0:G,1:R,2:R,3:G}[s],19,13,9)
    if (r,s) in(('K',1),('Q',1)): c.E(R,19,13,9)
    if (r,s) in C: c.g(10,1 if r!='K' or s else 2,C[r,s],D,D,odd=1)
    if (r,s)==('Q',0):
        c.g(4,4,SWAN,D)
        for y,x0,w in((29,10,19),(33,10,19),(37,10,19)): c.R(K,x0,y,w,2)
        for x,y in((13,30),(22,29),(16,34),(25,33),(12,38),(20,37)): c.R(PA,x,y,3,1)
    if (r,s)==('J',0): c.g(3,4,COCK,dict(D,G=R)); ground(c,28,K,PA)
    if (r,s)==('J',2): c.g(10,8,SQUIRREL,dict(D,r='b8741a',g=R)); ground(c,30,K,PA)
    if (r,s)==('Q',3): 
        c.g(10,4,HERON,D)
        for y in(33,36,39): c.R(B,10,y,19,1)
    if (r,s)==('J',3):
        c.E(G,19,12,8); c.g(10,14,HEDGE,dict(D,k=B)); ground(c,30,K,PA)
    c.where(lambda x,y:x<10 and y<41,PA,None) if 0 else None
    index(c,r,s); c.g(2,24,HELD[r,s],D); return c.done()
def number(r,s):
    c=Card(PA); index(c,r,s); k=INK[s]
    if r!='A': c.glyph(S13[s],12,19,k); return c.done()
    c.R(k,11,2,17,38); c.E(G if s!=2 else R,19,20.5,8.2); a={0:PA,1:K,2:PA,3:PA}[s]; c.glyph(S13[s],13,14,a)       # the big ace on the disc, a track of paws above and below
    for x,y in((12,4),(20,6),(12,31),(20,33)): c.g(x,y,PAW,dict(g=PA))
    return c.done()
PAW='..g.g.. ..g.g.. g.....g g.ggg.g ..ggg.. .ggggg. .gg.gg.'
HARE='''
....kkk..kkk.....
....kkkk.kkkk....
....kkkk.kkkk....
.....kkkkkkkk....
.....kkkkkkkk....
......kkkkkkk....
......kkkkkkk....
....kkkkkkkk.....
..kkkkkkkkkk.....
.kkkkkkkkkkk.....
.kkkwwkkkkkk.....
kkkkwwkkkkkk.....
kkkkkkkkkkkkk....
.kkkkkkkkkkkkk...
...kkkkkkkkkkkk..
....kkkkkkkkkkkk.
....kkkkwwwwkkkk.
....kkkwkkkkwkkkk
....kkkwkkkkkwkkk
....kkkkkkkkkwkkk
...kkkkkkkkkkwkkk
...kkkkkkkkkwkkkk
..kkkkkkkwwwkkkkk
.kkkkkkkkkkkkkkk.'''
LEAF='...g... ..ggg.. .ggggg. .ggkgg. .ggkgg. ..gkg.. ...k...'
def joker(k):
    if k=='mult':
        c=Card(PA)
        for x,y,q in((12,2,G),(7,9,R),(1,16,K)):
            for u,v in((1,0),(-1,0),(0,-1),(0,1)): c.g(x+u,y+v,HARE,dict(k=PA,w=PA))
            c.g(x,y,HARE,dict(k=q,w=PA))
        return c.done()
    if k=='ace':
        c=Card(R)
        c.g(2,3,'''
..........kkkk............
.........kkkkkk...........
.......gkkkwkkk...........
.....gggkkkkkkkk..........
.......ggkkkkkkkk.........
..........kkkkkkkk........
.........wwwkkkkkkk.......
........wwwwwkkkkkkk......
........wwwwwwkkwwkkk.....
........wwwwwwkwwwwkkk....
........wwwwwwkkwwwwkkk...
.........wwwwwwkkwwwwkkk..
..........wwwwwwkkkwwkkk..
...........wwwwwwkkkkkkkk.
............wwwwwkkkkkkkk.
.............wkkkk..kkkkkk
.............k..k....kkkkk
.............k..k.....kkkk
.............k..k......kkk
............kkk.kkk.....kk''',D)
        c.R(PA,2,8,11,14); c.glyph(RANKS['A'],4,10,R); c.R(K,2,23,26,2); c.P(K,(2,25),(8,25),(2,28))
        for x,y in((3,29),(12,26),(20,28)): c.R(K,x+3,24,1,y-24); c.g(x,y,LEAF,dict(g=G,k=K))
        for x,y in((9,34),(17,34)): c.R(K,x+2,25,1,y-25); c.g(x,y,'..w.. .www. .www. ..w..',D)
        return c.done()
    if k=='face':
        c=Card(K); c.g(2,7,'''
..g..........
.ggg.......g.
.g........gg.
.gg......gg..
..ggg..ggg...
....gggg...ww
.......ggggww
rrrr.....grww
rrrrrrrr..www
rrrrrrrrrrrww
rrrgggggrrrww
.rrgwwwggrrrw
.rggwkkwgrrrw
.rggwkkwgrrrw
.rrgwwwggrrrw
.rrrgggggrrrw
..rrrrrrrrrww
..rrrrrrrrwww
....rrrrrrwww
...ggrrrrrrww
..ggggggrrrrw
..gggggggrrrw
..ggkkggggrrw
..gggkkgggg.w
...gggkkggg.w
....gggggg..w
.....gggg....
......gg.....''',dict(D,w=PA),dict(D,w=PA)); return c.done()
    if k=='base':       # a bee fills the comb
        c=Card(PA)
        def hexa(x,y,q,z): c.g(x,y,'..aaaa.. .aaaaaa. aaabbaaa aabbbbaa aabbbbaa aaabbaaa .aaaaaa. ..aaaa..',dict(a=q,b=z))
        for x,y,q in((2,22,1),(11,22,1),(20,22,0),(6,29,1),(15,29,1),(2,36-3+3,0)):
            if y<34: hexa(x,y,G if q else K,R if q else K)
        c.R(PA,0,0,1,1); hexa(-3,29,G,G); hexa(24,29,G,R)
        c.where(lambda x,y:y>37 or x<1 or x>28,PA)
        c.g(3,3,'''
....k.......
.....k......
......k...kk
.......kkkkk
.wwww....kkk
wwwwwww..kkk
wwwwwwwwkkkk
kwwwwwwwkkkk
kkwwwwwwkggg
.kkkwwwkkggg
...kkk.kkkkk
.......kkkkk
.......ggggg
.......ggggg
........kkkk
........kkkk
.........ggg
..........gg
...........k'''.replace('wwww....kkk','wwww....kkk'),dict(D,w='f0a890'),dict(D,w='f0a890')); return c.done()
    if k=='rare':       # the firebird
        c=Card(K); c.g(2,3,'''
..........g.g
...........gg
r..........gg
rr........ggg
grr.......gkg
rgrr......ggg
rrgrr......gw
.rrgrr.....gg
grrrgrr...rrr
.grrrgrr.rrrr
r.grrrgrrrrrg
rr.grrrgrrrgr
.rr.grrrrrgrr
..rr.grrrrrrg
...rr.grrrrgr
....rr.rrrgrr
.....r..rrrrg
........rrrgr
.........rrrr
..........rrr
.........grrr
........ggrgr
.......gg.r.r
..gg..gg.rr.r
.g..g.g..r..g
.g.gg.g.gr.gr
..g..gg.g..g.
.....g.gg.gr.
..gg.g.g..g..
.g.gg.gg.gg.g
.g.g..g..g..g
..gg.gg.gg.gg
.....g..g..gg
.........g..g''',D,D); return c.done()
    if k=='odd':        # ladybirds with one, three and five spots
        c=Card(PA)
        LB='''
...k.....k...
....k...k....
.....kkk.....
....kkkkk....
...rrrkrrr...
k.rrrrkrrrr.k
.krrrrkrrrrk.
..rrrrkrrrr..
kkrrrrkrrrrkk
..rrrrkrrrr..
..rrrrkrrrr..
.k.rrrkrrr.k.
k...rrkrr...k'''
        for x,y,q,n in((2,2,R,1),(14,13,G,3),(2,25,R,5)):
            c.g(x,y,LB,dict(k=K,r=q))
            for a,b in {1:[(3,7)],3:[(3,5),(8,8),(4,10)],5:[(3,5),(8,5),(2,8),(9,8),(4,10)]}[n]: c.R(K,x+a,y+b,2,2)
        LF='.....bbbb ..bbbbbbb .bbbbbwbb bbbbbwbbb bbbbwbbb. bbbwbbb.. .bbbbb... .b....... b........'; c.g(17,2,LF,dict(b=B,w=PA)); c.g(17,29,LF,dict(b=B,w=PA)); return c.done()
    if k=='even':       # two carp, two bands and four
        c=Card(B); F='''
.......ffff.......
.....ffffffff.....
...ffffffffffff...
..ffffffffffffff..
.fffwwffffffffffff
ffffkwffffffffffff
ffffffffffffffffff
.fffffffffffffffff
..ffffffffffffffff
....ffffffffffff..
......ffffff......'''
        for x,y,q,fl,n in((5,5,PA,0,2),(3,25,G,1,4)):
            c.g(x,y,F,dict(f=q,w=K,k=K),flip=fl); T_='ff....ff .ff..fff ..ffffff ...fffff ...fffff ..ffffff .ff..fff ff....ff'
            c.g(x+15 if not fl else x-1,y+1,'...fff .fffff ffffff fff... ff.... fff... ffffff .fffff ...fff',dict(f=q),flip=fl)
            for i in range(n):
                X=x+8+i*(3 if n==2 else 2) if not fl else x+9-i*2
                c.where(lambda a,b:a==X and y+1<=b<=y+9,R,q); c.where(lambda a,b:a==X+1 and y+1<=b<=y+9 and n==2,R,q)
        for y in(2,20,39):
            for x in range(3,27,8): c.g(x,y-1,'..ww.. ww..ww',dict(w='7f98b4')) if y!=39 else 0
        return c.done()
    if k=='number':     # a caterpillar of nine rings, two to ten
        c=Card(PA)      # a snake in long bends, nine bands on it for two to ten
        P=[(6,y) for y in range(6,10)]
        for x0,x1,y,side in((10,20,14,1),(20,9,23,-1),(9,19,32,0)):
            if not P[4:]: P+=[(6+4*math.sin(t*math.pi/12),10+4*(1-math.cos(t*math.pi/12))) for t in range(1,7)]
            st=1 if x1>x0 else -1; P+=[(x,y) for x in range(x0+st,x1+st,st)]
            if side: P+=[(x1+side*4.5*math.sin(t*math.pi/12),y+4.5*(1-math.cos(t*math.pi/12))) for t in range(1,13)]
        n=len(P)
        for i,(x,y) in enumerate(P): c.E(R,x,y,2.7)
        for b in range(9):
            for i in range(9+b*(n-13)//8,9+b*(n-13)//8+3): x,y=P[i]; c.where(lambda a,e:(a-x)**2+(e-y)**2<=7.3 and abs((a-x)*(P[i+1][0]-x)+(e-y)*(P[i+1][1]-y))<=.6*math.hypot(P[i+1][0]-x,P[i+1][1]-y),G if b%2 else K)
        for x,q in((21,2.3),(22,2),(23,1.7),(24,1.3),(25,1),(26,.8),(27,.6)): c.E(R,x,32+(x-21)//2,q)
        c.g(3,2,'..kkk.. .kkkkk. kkkkkkk kgkkkgk kgkkkgk .kkkkk. ..kkk..',D)
        word(c,'2-10',11,2,K); return c.done()
    if k=='fib':        # a snail: the shell is the spiral
        c=Card(PA); 
        c.E(G,17,17,11.2); 
        T=0
        while T<5.6*math.pi:
            q=.9*math.exp(.128*T); x=17+q*math.cos(T); y=17+q*math.sin(T)
            for u in(0,1):
                for v in(0,1): c.px(int(x+u),int(y+v),K) if q<10.8 else None
            T+=.04
        c.g(1,17,'''
.k..k.......................
.k..k.......................
.kk.kk......................
..kkkk......................
.kkkkkk.....................
.kwkkkk.....................
.kkkkkkk....................
..kkkkkk....................
...kkkkkk...................
....kkkkkkk...........kkkk..
....kkkkkkkkkkkkkkkkkkkkkkk.
.....kkkkkkkkkkkkkkkkkkkkkkk''',dict(D,w=PA)); c.R(R,2,31,26,8); [c.glyph(D47[q],5+i*5+i//2,31,PA) for i,q in enumerate('2358')]; return c.done()
def tarot(k):
    c=Card(G); D2=dict(D,g=G); c.R(K,2,31,26,8)
    if k=='gambler':    # a raccoon in a hat
        c.g(3,3,'''
......rrrrrr
.....rrrrrrr
.....rrrrrrr
.....kkkkkkk
.kkkkkkkkkkk
kkkkkkkkkkkk
..kk........
.kwwk.kkkkkk
.kwwkkkkkkkk
.kkkkwwwwkkk
..kwwwwwwwkk
..kwkkkkwwkk
.kwkkkwwkwwk
.kwkkkwkkwww
.kwwkkkkwwww
..kwwkkwwwww
...kwwwwwkkk
....kwwwwkkk
.....kkwwwkk
.......kkkkk''',D2,D2)
        for x,y,q in((5,21,R),(12,22,K),(19,21,R)): c.R(K,x-1,y-1,8,10); c.R(WW,x,y,6,9); c.glyph(S5[0 if q==R else 1],x,y+2,q)
        c.R(G,2,30,26,1)
    if k=='angel':      # a dove, wings raised
        c.g(3,3,'''
.........rrr
........r...
.........rrr
w...........
ww..........
www.......ww
wwww.....www
kwwww....wkw
wkwwww...www
wwkwwww...wg
.wwkwwww..ww
wwwwkwwwwwww
kwwwwkwwwwww
.kwwwwkwwwww
..kwwwwkwwww
.wwkwwwwwwww
..wwwwwwwwww
....wwwwwwww
.......wwwww
........wwww
........wwkw
.......wwkww
......wwkwwk
......wkwwkw
......kwwkww'''.replace('wg','wR'),dict(D2,R=R),dict(D2,R=R)); c.R(G,2,30,26,1)
    if k=='sun':        # a crow before the sun
        c.E(R,14.5,16,11.4)
        for a in range(12):
            t=a*math.pi/6; 
            for z in(13,14,15): c.px(round(14.5+z*math.cos(t)),round(16+z*math.sin(t)),R) if round(16+z*math.sin(t))<30 else 0
        c.g(5,8,'''
......kkkk..........
.....kkkkkk.........
...kkkgkkkkk........
.kkkkkkkkkkkk.......
......kkkkkkkkk.....
......kkkkkkkkkkk...
......kkkwkkkkkkkk..
.......kkkwwkkkkkkk.
.......kkkkkwwkkkkkk
........kkkkkkkkkkkk
.........kkkkkkk.kkk
...........kkk....kk
...........k.k......
...........k.k......
...kkkkkkkkkkkkkkkk.''',D)
    return c.done()
def upgrade():          # a bear's paw holds the cards
    c=Card(B); c.R(K,2,31,26,8)
    for i,(x,y) in enumerate(((3,6),(9,3),(15,3),(21,6))): c.R(B,x-1,y-1,8,15); c.R(WW,x,y,7 if x<21 else 6,15); c.glyph(S5[i],x+1,y+1,INK[i])
    c.g(3,14,'''
..w.....w.....w.....w...
.ww....ww.....ww....ww..
.kkk..kkkk...kkkk..kkk..
kkkkk.kkkk...kkkk.kkkkk.
kkkkk.kkkkk.kkkkk.kkkkk.
.kkkk.kkkkk.kkkkk.kkkk..
..kkk..kkk...kkk..kkk...
....kkkkkkkkkkkkkkk.....
...kkkkkkrrrrrkkkkkk....
..kkkkkrrrrrrrrrkkkkk...
..kkkkkrrrrrrrrrkkkkk...
..kkkkkkrrrkrrrkkkkkk...
...kkkkkkkkkkkkkkkkk....
....kkkkkkkkkkkkkkk.....
....kkkkkkkkkkkkkkk.....
....kkkkkkkkkkkkkkk.....
....kkkkkkkkkkkkkkk.....''',D); return c.done()
def back():             # hares running round a disc, nothing small
    c=Card(PA); c.R(K,2,2,26,38); c.R(G,4,4,22,1); c.R(G,4,37,22,1); c.R(G,4,4,1,34); c.R(G,25,4,1,34)
    c.E(R,14.5,20.5,7.6); c.g(9,14,'''
.....kk..kk.
.....kk.kk..
......kkkk..
.....kkkkk..
...kkkkkk...
..kkwkkkk...
..kkkkkkkk..
....kkkkkkk.
....kkkkkkk.
...kkkkkkkkk
..kkkkkkkkkk''',dict(D,w=R))
    for x,y in((7,6),(16,6),(7,30),(16,30)): c.g(x,y,PAW,D)
    return c.done()
if __name__=='__main__': import animals; look(animals,sys.argv[1])
