"""The five opponents, 96x64, each in three moods: waiting, pleased, beaten. Flat colour and light on the edges, as on the title page.
   python3 -B assets/portraits.py -> src/faces.h (a byte a pixel; of the second and third mood only the box that differs from the first)"""
import sys,os
D=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[D,D+'/styles']
from kit import *
from make_icon import layer,put,outline
W2,H2=96,64; N='0a0614'; GO='ffc83c'; GD='b4702a'
def rim(im,a,b,cx=48,top=0,bot=64,sides=1):
    """light on the upper edges, and on the outer ones"""
    q=im.copy(); s=im.load(); p=q.load()
    for y in range(top,bot):
        for x in range(W2):
            if s[x,y][3] and s[x,y][:3]==h(N)[:3]:
                up=y>0 and not any(s[x,k][3] for k in range(max(0,y-14),y)); o=range(0,x) if x<cx else range(x+1,W2); so=0<x<W2-1 and not any(s[k,y][3] for k in o)
                if sides==2: q_=(x+1 if x<cx else x-1); so=so or (y<54 and 0<q_<W2 and not s[q_,y][3])
                if up or so: p[x,y]=h(a if x<cx else b)
    return q
def M(*q): return [(95-x,y) for x,y in q]
def both(c,k,*q): c.P(k,*q); c.P(k,*M(*q))

def joker(e):
    """the one from the title page: two horns, a red band, a narrow mask of a face"""
    L='d8c8e8'; V='8a6cb4'; R='c02848'; c=layer(W2,H2)
    dy=1 if e==2 else 0; b=layer(W2,H2)
    hl=(47,4+dy),(36,8),(26,2),(15,7),(6,21),(2,37),(8,38),(13,29),(20,21),(30,22),(34,30),(34,40)
    if e==2: hl=(47,5),(37,9),(27,8),(15,15),(7,29),(4,46),(10,47),(15,37),(22,28),(30,26),(34,32),(34,42)
    if e==1: hl=(47,4),(36,8),(27,0),(14,3),(4,15),(0,31),(6,32),(12,24),(20,18),(30,21),(34,30),(34,40)
    both(b,N,*hl,(20,48),(7,57),(1,64),(47,64)); im=rim(b.im,'ff3c9c','28b8f0'); put(c,im,0,0)
    bx,by={0:(5,41),1:(3,35),2:(7,50)}[e]
    for x in(bx,95-bx): c.E(GO,x,by,3.4); c.L(GD,(x-1,by+3),(x+2,by+2)); c.R(N,x,by+1,1,2)
    # collar: pointed, red and dark by turns
    for i,x in enumerate((24,36,48,60,72)): c.P(R if i%2 else 'e8dcf0',(x-7,53),(x+7,53),(x,63)); 
    y=dy; c.P(L,(32,20+y),(63,20+y),(62,34+y),(57,45+y),(49,53+y),(46,53+y),(38,45+y),(33,34+y))
    c.P(V,(56,24+y),(63,20+y),(62,34+y),(57,45+y),(49,53+y),(47,53+y),(54,42+y)); c.P(V,(32,20+y),(63,20+y),(62,26+y),(33,26+y))
    c.P(R,(30,14+y),(65,14+y),(64,21+y),(31,21+y)); c.R('80183c',31,20+y,34,1); [c.R(GO,x,17+y,2,2) for x in range(34,63,6)]
    # eyes
    if e==0:
        for s in(0,1): f=M if s else (lambda *q:list(q)); c.P(N,*f((34,27),(39,28),(46,33),(45,35),(39,35),(35,33)))
        c.R('ffe03c',41,31,3,3); c.R('ffe03c',52,31,3,3)
    elif e==1:      # wide open, brows up, a grin with teeth
        for s in(0,1): f=M if s else (lambda *q:list(q)); c.P(N,*f((33,26),(38,24),(44,28),(46,33),(44,36),(38,36),(34,33)))
        c.R('ffe03c',39,29,4,4); c.R('ffe03c',53,29,4,4); c.R('fff8d0',39,29,2,2); c.R('fff8d0',53,29,2,2)
    else:           # looking down and away, brows slanting out
        for s in(0,1): f=M if s else (lambda *q:list(q)); c.P(N,*f((34,33),(38,30),(45,29),(46,33),(43,37),(36,37)))
        c.R('ffe03c',37,34,3,2); c.R('ffe03c',51,34,3,2); c.L(N,(35,29),(43,26)); c.L(N,(60,29),(52,26))
    n=1 if e==2 else 0
    c.R(N,45,33+n,1,6); c.R(N,50,33+n,1,6); c.R(N,45,39+n,6,1); c.R(L,46,33+n,3,6)
    if e==0: c.P(R,(37,41),(43,43),(52,43),(58,41),(55,45),(50,47),(45,47),(40,45)); c.L(N,(36,40),(38,42),(43,44),(52,44),(57,42),(59,40))
    elif e==1:
        c.P(R,(35,39),(41,42),(54,42),(60,39),(57,47),(51,52),(44,52),(38,47)); c.P(N,(38,42),(57,42),(54,47),(50,49),(45,49),(41,47)); c.R('f6efe0',40,43,16,2); [c.R(N,x,43,1,2) for x in range(43,56,4)]
    else: c.P(R,(40,49),(44,46),(51,46),(55,49),(51,49),(47,48),(44,49)); c.L(N,(40,49),(44,47),(51,47),(55,49)); c.R('9ae4ff',61,27,2,3); c.px(61,26,'9ae4ff')
    return c.im

def widow(e):
    """a fan of black cards for a collar, two horns of hair, a net over one eye"""
    P1='f2dcd0'; P2='c08c9c'; R='d02048'; H_='3a1444'; H1='6a2a78'; c=layer(W2,H2)
    # the fan: seven cards round the neck
    import math
    F=[(-66,36),(-46,37),(-25,38),(25,38),(46,37),(66,36)]
    for i,(a,r) in enumerate(F):
        a=a*(1.04 if e==1 else .96 if e==2 else 1); t=math.radians(a); ux,uy=math.sin(t),-math.cos(t); vx,vy=-uy,ux; ox,oy=47.5,66
        pt=lambda u,v:(round(ox+ux*u+vx*v),round(oy+uy*u+vy*v)); q=[pt(12,-9),pt(r+19,-9),pt(r+19,9),pt(12,9)]
        l=layer(W2,H2); l.P(N,*q); l.L('c86ce0' if i<3 else 'ffb43c',q[0],q[1],q[2],q[3]); put(c,l.im,0,0)
        x,y=pt(r+11,0); sk=S7[(1,0,3,2,0,1)[i]]; c.glyph(sk,x-3,y-3,'d02048' if i in(1,3,4) else 'c8b4d8')
    # shoulders, a high dark dress with a red stone
    c.P(N,(12,64),(20,58),(36,53),(59,53),(75,58),(83,64)); c.L('c86ce0',(14,62),(21,58),(36,53)); c.L('ffb43c',(81,62),(74,58),(59,53))
    # hair: two horns
    k=2 if e==2 else 0
    hn=[(47,13),(40,11),(33,8+k),(27,1+k),(20,0+k),(13,4+2*k),(9,11+3*k),(12,10+3*k),(17,7+k),(22,8+k),(26,14),(29,21),(30,38),(36,46),(47,46)]
    if e==2: hn=[(47,13),(40,11),(34,9),(27,6),(19,8),(13,15),(11,24),(14,21),(18,16),(23,14),(27,18),(29,24),(30,38),(36,46),(47,46)]
    both(c,H_,*hn)
    for m in(0,1):
        f=M if m else (lambda *q:list(q)); c.L(H1,*f(*[(x,y+1) for x,y in hn[1:7]])); c.L(H1,*f((43,13),(37,14),(33,20),(31,30),(32,38))); c.L('a050b0' if not m else 'd08a50',*f(*hn[2:7]))
        x,y=f(hn[6])[0]; c.E(GO,x,y+2,2.6); c.px(x,y+3,N); c.px(x-1,y+1,'fff4c0')
    # face: long, with a pointed chin
    c.P(P1,(47,14),(40,16),(35,22),(34,33),(38,42),(45,50),(50,50),(57,42),(61,33),(60,22),(55,16),(48,14)); c.P(P2,(56,17),(60,22),(61,33),(57,42),(50,50),(48,50),(54,42),(57,31)); c.P(P2,(43,46),(52,46),(53,56),(42,56)); c.P('704058',(43,48),(52,48),(51,52),(48,53),(44,52)); c.P(P1,(42,46),(45,50),(50,50),(47,51),(44,50)); c.P(N,(36,56),(42,54),(53,54),(59,56),(59,64),(36,64))
    both(c,H_,(47,12),(38,14),(33,24),(36,22),(41,18),(47,17))
    # brows and eyes
    if e==0:
        c.L(N,(37,25),(41,23),(44,25)); c.L(N,(51,25),(54,23),(58,25)); 
        for x in(37,51): c.P(N,(x,28),(x+3,27),(x+7,28),(x+5,31),(x+1,31)); c.R('7cf0c0',x+3,28,2,2)
    elif e==1:
        c.L(N,(36,23),(40,20),(44,22)); c.L(N,(51,22),(55,20),(59,23))
        for x in(37,51): c.L(N,(x,29),(x+3,27),(x+7,29)); c.L(N,(x+1,30),(x+3,28),(x+6,30))
    else:
        c.L(N,(37,25),(44,22)); c.L(N,(51,22),(58,25))
        for x in(37,51): c.P(N,(x,29),(x+3,26),(x+7,28),(x+6,32),(x+1,32)); c.R('ffffff',x+2,28,4,3); c.R('2a7a6a',x+3,29,2,2)
        for x,y in((40,33),(40,35),(41,37),(54,33),(54,35)): c.R(N,x,y,1,2)
    c.L(P2,(46,31),(46,36),(49,37)); c.R(P2,46,37,3,1)
    if e==0: c.P(R,(43,42),(46,41),(47,42),(49,41),(52,42),(49,45),(46,45)); c.L('701030',(43,42),(52,42))
    elif e==1: c.P(R,(41,40),(45,41),(50,41),(54,40),(51,45),(47,46),(44,45)); c.P(N,(43,41),(52,41),(50,43),(45,43)); c.R('ffffff',45,41,6,1)
    else: c.P(R,(45,41),(50,41),(51,43),(50,46),(45,46),(44,43)); c.R('501028',46,42,4,3)
    c.glyph(['.X.','XXX','.X.'],37,37,N)
    # the net, from the hair over the right eye; beaten, it has slipped
    ny=6 if e==2 else 0; nx=3 if e==2 else 0
    for y in range(17,36):
        for x in range(47,64):
            if x-47>=(y-17)*.35 and (x+y)%4==0 or x-47>=(y-17)*.35 and (x-y)%4==0:
                X,Y=x+nx,y+ny
                if c.im.getpixel((min(X,95),Y))[3]: c.px(X,Y,H_)
    c.P(R,(52+nx,13+ny),(60+nx,9+ny),(63+nx,15+ny),(57+nx,19+ny)); c.P('80183c',(57+nx,14+ny),(63+nx,15+ny),(57+nx,19+ny)); c.R(GO,56+nx,13+ny,2,2)
    c.P(R,(45,57),(48,55),(51,57),(48,61)); c.L(GO,(44,57),(48,54),(52,57),(48,62),(44,57)); return c.im

def croupier(e):
    """a broad man under a green eyeshade; the light comes from below it"""
    S1='e8b088'; S2='a8604c'; S3='6c3040'; G1='2cc070'; G2='0e7048'; G0='8cf0a0'; c=layer(W2,H2); dy=2 if e==2 else 0
    b=layer(W2,H2); b.P(N,(0,64),(3,54),(14,47),(32,42),(63,42),(81,47),(92,54),(95,64)); put(c,rim(b.im,'58e8a0','ffa03c'),0,0)
    W_='ece4d0'; c.P(W_,(33,45),(62,45),(58,64),(37,64)); c.P('a49cb0',(52,50),(62,45),(58,64),(52,64))
    c.P('8c1c34',(3,64),(8,55),(22,49),(37,64)); c.P('5c1230',(92,64),(87,55),(73,49),(58,64)); c.L(GO,(22,50),(36,64)); c.L(GD,(73,50),(59,64)); 
    # neck and head: square jaw, small ears
    c.P(S2,(36,40),(59,40),(60,50),(48,55),(35,50)); y=dy
    c.P(S1,(31,14+y),(36,7+y),(43,4+y),(52,4+y),(59,7+y),(64,14+y),(65,30+y),(63,41+y),(56,49+y),(39,49+y),(32,41+y),(30,30+y)); c.P(S2,(57,8+y),(64,14+y),(65,30+y),(63,41+y),(56,49+y),(50,49+y),(57,40+y),(58,28+y))
    for x,s in((26,S1),(65,S2)): c.P(s,(x,24+y),(x+4,23+y),(x+4,35+y),(x+1,33+y)); c.L(S3,(x+2,26+y),(x+2,31+y))
    c.P('fbd8ac',(38,9+y),(44,6+y),(49,6+y),(43,9+y),(39,13+y))
    # moustache, waxed: up when pleased, hanging when beaten
    n=y; c.P(S3,(44,30+n),(51,30+n),(53,35+n),(50,37+n),(45,37+n),(42,35+n)); c.P(S1,(44,29+n),(49,29+n),(50,34+n),(44,34+n)); c.R(S2,50,30+n,2,5)
    
    q={0:[(47,36),(42,37),(36,38),(30,37),(27,33),(28,30),(25,31),(23,35),(26,41),(33,44),(41,42),(47,40)],1:[(47,36),(42,37),(36,36),(31,33),(29,28),(31,26),(28,26),(25,30),(27,37),(33,42),(41,41),(47,40)],2:[(47,39),(41,38),(35,42),(32,49),(28,55),(33,55),(38,49),(42,44),(47,42)]}[e]
    both(c,'2a1020',*q); c.L('8c4c50',*[(x,y+1) for x,y in (q[1:4] if e<2 else q[1:4])]); c.L('8c4c50',(54,q[1][1]+1),(59,q[2][1]+1))
    if e==1: c.P(N,(40,42),(55,42),(53,46),(43,46)); c.R('f6efe0',42,42,12,2); c.R(GO,46,42,2,2)
    elif e==0: c.L(S3,(42,45),(53,45)); c.L(S2,(44,47),(51,47))
    else: c.P(S3,(44,48),(47,45),(49,45),(52,48))
    # the eyes glow under the shade
    if e<2:
        c.P(S3,(31,19),(64,19),(64,28),(58,30),(50,28),(45,28),(37,30),(31,28))
        for x in(35,52):
            c.P(N,(x,24),(x+8,24),(x+7,29),(x+1,29))
            if e==0: c.R('fff090',x+2,26,5,2); c.px(x+2 if x>48 else x+6,26,N); c.px(x+6 if x>48 else x+2,27,'c09040'); c.L(S2,(x,30),(x+8,30))
            else: c.L('fff090',(x+1,28),(x+3,26),(x+5,26),(x+7,28)); c.L('c09040',(x+2,28),(x+3,27),(x+5,27),(x+6,28))
        for m in(0,1):
            f=M if m else (lambda *q:list(q)); c.P('3458c8',*f((39,30),(42,33),(39,37),(36,33)))
        c.P(G2,(27,14),(47,11),(68,14),(74,22),(66,24),(48,21),(29,24),(21,22)); c.P(G1,(29,13),(47,10),(66,13),(71,20),(64,21),(48,18),(31,21),(24,20)); c.P(G0,(31,14),(46,11),(48,11),(40,15),(29,18)); c.R('183c50',30,10,36,3); [c.R(GO,x,11,2,1) for x in range(33,64,6)]
    else:       # the shade is pushed up and crooked; bare eyes and drops of sweat
        for x in(36,52): c.P('f6efe0',(x,25),(x+3,23),(x+7,25),(x+7,29),(x+4,31),(x,29)); c.R(N,x+3,26,2,3)
        c.L(S3,(35,23),(42,19)); c.L(S3,(60,23),(53,19)); c.L(S3,(35,31),(42,32)); c.L(S3,(53,32),(60,31))
        for m in(0,1):
            f=M if m else (lambda *q:list(q)); c.P('3458c8',*f((38,33),(40,33),(41,36),(39,39),(37,36)))
        c.P('183c50',(31,9),(62,16),(62,19),(31,12)); [c.R(GO,x,int(10.5+(x-31)*.22),2,1) for x in range(34,62,6)]; c.P(G2,(26,10),(48,13),(68,19),(74,30),(68,28),(48,21),(29,19),(20,15)); c.P(G1,(27,10),(48,13),(67,19),(72,27),(66,24),(48,18),(30,16),(22,14)); c.P(G0,(30,11),(45,13),(47,15),(38,14),(28,15))
        for x,yy in((33,22),(28,29),(61,35)): c.R('9ae4ff',x,yy,2,3); c.px(x,yy-1,'9ae4ff')
    # bow tie
    t=2 if e==2 else 0
    c.P('d02840',(47,53),(37,49+t),(37,58+t)); c.P('8c1c34',(48,53),(58,49-t),(58,58-t)); c.R(GO,46,52,4,4); return c.im

ST='c4d4ec'; ST2='6c7c9c'
def thick(c,k,*q):
    for i in range(len(q)-1):
        (a,b),(d,e)=q[i],q[i+1]; n=max(abs(d-a),abs(e-b),1)
        for t in range(n+1): c.R(k,round(a+(d-a)*t/n),round(b+(e-b)*t/n),2,2)
PUP='''....rrr.....bbb....
..rrrrrr...bbbbbb..
.rrrRrrrr.bbbBbbbb.
.rr..rrrrrbbbbb.bb.
.y...rrryyybbb...y.
yyy...wwwwwwd...yyy
.y....wkkwkkd....y.
......wwwwwwd......
......wwRRwd.......
.......wwwd........
....yrRyrybBby.....
...rrrryrybbbbb....
..rrrrrrrbbbbbbb...
.rrr.rrrrbbbb.bbb..
rrr..RrrrbbbB..bbb.
ww...RrrrbbbB...ww.
ww...yyyyyyyy...ww.
.....rrrrbbbb......
.....rrr..bbb......
....rrr....bbb.....
....rrr....bbb.....
...yyyy....yyyy....
...yyy......yyy....'''
def ppal(): return {'r':'f04058','b':'5c88ff','y':GO,'w':'f0e4d0','k':N,'d':'c0a8b0','F':'f6f0e4','R':'a01c38','B':'2c4498'}
def puppeteer(e):
    """the one above, who pulls the strings"""
    S1='dccccc'; S2='9c7c94'; S3='4c2c58'; c=layer(W2,H2); dy={0:0,1:-1,2:2}[e]
    # a great bent back; elbows higher than the shoulders, like a spider
    b=layer(W2,H2); el=[(4,24),(2,18),(5,30)][e]
    for m in(0,1):
        f=M if m else (lambda *q:list(q)); ex,ey=el
        b.P(N,*f((47,14),(36,17),(26,15),(ex+9,ey-9),(ex+2,ey-7),(ex-3,ey),(ex+2,ey+9),(ex+9,ey+13),(ex+14,ey+9),(ex+11,ey+2),(24,27),(30,36),(33,64),(47,64)))
    put(c,rim(b.im,'b070ff','ff9048',sides=2),0,0)
    for m in(0,1):
        f=M if m else (lambda *q:list(q)); c.L('2c1c4c',*f((26,19),(32,28),(36,44))); c.L('2c1c4c',*f((el[0]+6,el[1]-4),(16,el[1]-5)))
    c.P('24123c',(38,30),(47,38),(57,30),(60,64),(35,64)); c.P(N,(42,34),(53,34),(54,64),(41,64))
    # collar
    c.P('701c40',(34,20+dy),(39,33+dy),(47,40+dy),(43,30+dy)); c.P('3c1030',(61,20+dy),(56,33+dy),(48,40+dy),(52,30+dy)); c.L('e0506c',(34,20+dy),(39,33+dy),(47,40+dy))
    # lank hair, then the long face, half in the dark
    y=dy
    c.P('342048',(37,6+y),(35,18+y),(37,30+y),(40,24+y),(40,8+y)); c.P('1c1030',(58,6+y),(60,18+y),(58,30+y),(55,24+y),(55,8+y)); c.L('8c60c0',(37,7+y),(35,18+y),(37,29+y))
    c.P(S1,(39,6+y),(48,6+y),(48,36+y),(45,36+y),(41,28+y),(39,18+y)); c.P(S3,(48,6+y),(56,6+y),(56,18+y),(54,28+y),(50,36+y),(48,36+y)); c.P(S2,(39,18+y),(43,21+y),(43,30+y),(41,28+y)); c.P(S2,(39,7+y),(48,7+y),(48,11+y),(39,11+y))
    c.L('74488c',(56,12+y),(56,19+y),(54,28+y),(51,35+y))
    # the hat: a wide flat brim, the crown goes out of the picture
    c.P(N,(26,6+y),(36,8+y),(47,9+y),(59,8+y),(70,6+y),(68,3+y),(57,3+y),(57,0),(38,0),(38,3+y),(28,3+y)); c.L('b070ff',(26,5+y),(28,3+y),(37,3+y)); c.L('ff9048',(70,5+y),(68,3+y),(58,3+y)); c.R('701c40',38,max(0,1+y),20,2)
    # eyes: deep holes; the one in the dark burns
    if e==0: c.P(N,(40,14),(46,16),(46,19),(42,19),(40,17)); c.P(N,(50,16),(55,14),(55,17),(53,19),(50,19)); c.R('f8f4d0',43,17,2,1); c.R('ff5030',51,17,2,1)
    elif e==1: c.P(N,(40,11),(46,14),(46,18),(42,18),(40,16)); c.P(N,(50,14),(55,11),(55,16),(53,18),(50,18)); c.R('f8f4d0',42,15,3,2); c.R(N,43,15,1,1); c.R('ff5030',51,15,3,2); c.px(52,15,'ffe080')
    else: c.P(N,(40,19),(43,16),(46,17),(46,22),(41,22)); c.P(N,(55,19),(52,16),(50,17),(50,22),(54,22)); c.R('f8f4d0',42,19,3,3); c.px(43,20,N); c.R('ff5030',51,19,2,2)
    c.P(S1,(46,16+y),(49,16+y),(50,24+y),(47,27+y),(45,24+y)); c.P(S3,(48,16+y),(50,24+y),(47,27+y),(48,22+y)); c.L(N,(46,27+y),(49,26+y))
    if e==0: c.L(N,(42,29),(46,31),(51,31),(54,28)); c.L('8c4058',(44,32),(50,32))
    elif e==1: c.P(N,(40,25),(46,29),(50,29),(55,25),(53,31),(49,33),(45,33),(42,30)); c.L('f6efe0',(42,28),(46,30),(50,30),(53,28)); [c.px(x,29+(1 if 45<x<51 else 0),N) for x in(44,47,50)]
    else: c.L(N,(42,33),(45,31),(50,31),(53,33)); c.L(S2,(43,34),(46,33))
    # the hands: long fingers, a string from each tip
    tips=[]
    for m in(0,1):
        X=lambda x:(95-x-(1 if 1 else 0)) if m else x
        hx,hy=[(20,28),(19,23),(20,33)][e]; k1,k2=(S1,S2) if not m else (S2,S3)
        F=[((-7,1),(-11,5),(-9,10)),((-4,3),(-5,9),(-2,16)),((0,4),(1,10),(5,17)),((4,3),(7,8),(11,14)),((6,-2),(12,-2),(16,4))]
        for i,q in enumerate(F):
            if e==1: q=(q[0],(q[1][0]*1.1,q[1][1]-(3 if i%2 else 0)),(q[2][0]*1.15,q[2][1]-(5 if i%2 else 0)))
            if e==2: q=(q[0],(q[1][0],q[1][1]-2),(q[2][0]*.8,q[2][1]-(8 if i in(1,3) else 5)))
            pts=[(round(X(hx+a)),round(hy+bb)) for a,bb in q]; thick(c,N,*[(a-1,bb) for a,bb in pts]); thick(c,N,*[(a+1,bb) for a,bb in pts]); thick(c,k2,*pts); c.L(k1,*pts); a,bb=pts[1]; c.R(S1 if not m else S2,a,bb,2,2); a,bb=pts[2]; c.R(S3 if not m else N,a,bb+1,2,2); tips.append((a+(m==0),bb+3))
        q=[(X(hx+a),hy+bb) for a,bb in((-8,-3),(-3,-7),(4,-7),(8,-2),(6,4),(0,6),(-6,4))]; c.P(k2,*q); c.P(k1,*[(X(hx+a),hy+bb) for a,bb in((-8,-3),(-3,-7),(2,-7),(2,0),(-4,3),(-7,2))])
        for a in(-5,-1,3): c.px(X(hx+a),hy+2,S3)
        c.P('701c40' if not m else '3c1030',*[(X(hx+a),hy+bb) for a,bb in((-7,-8),(5,-9),(7,-6),(-8,-4))])
    # the small jester, in the light; the robe behind it is black
    c.P(N,(36,41),(59,41),(61,64),(34,64)); CW_=lambda x,y,g,k:(c.R(N,x-1,y-1,8,10),c.R('fff8ec',x,y,6,8),c.g(x+1,y+2,g,{'r':'d02040','k':N}))
    HEART='rr.rr\nrrrrr\n.rrr.\n..r..'; SPADE='..k..\n.kkk.\nkkkkk\n..k..'
    if e==0:
        for i,t in((4,(43,46)),(3,(39,55)),(9,(52,46)),(8,(56,55))): c.L(ST,tips[i],t)
        for i,t in((2,(41,61)),(7,(54,61))): c.L(ST2,tips[i],t)
        c.g(38,41,PUP,ppal()); CW_(33,54,HEART,0); CW_(57,54,SPADE,1); c.R('f0e4d0',38,58,2,2); c.R('f0e4d0',56,58,2,2)
    elif e==1:
        D_='''....rrr.....bbb....
..rrrrrr...bbbbbb..
.rrrRrrrr.bbbBbbbb.
.y...rrryyybbb...y.
yyy...wwwwwwd...yyy
ww....wkkwkkd....ww
ww....wwwwwwd....ww
rrr...wkkkkwd...bbb
.rrr...wRRwd...bbb.
..rrr.yrRyrbBy.bbb.
...rrrrryrybbbbbb..
....rrrryrybbbbb...
......rrrrbbbb.....
......RrrrbbbB.....
......yyyyyyyy.....
.....rrrrrbbbbb....
...rrrrr...bbbbb...
.rrrrr.......bbbbb.
yyrr...........bbyy
yyy.............yyy
.y...............y.'''
        for i,t in((4,(43,44)),(3,(38,48)),(9,(52,44)),(8,(57,48))): c.L(ST,tips[i],t)
        for i,t in((2,(39,60)),(7,(56,60))): c.L(ST2,tips[i],t)
        c.g(38,42,D_,ppal())
        for x,yy,g,k in((25,49,HEART,0),(65,48,SPADE,1)): CW_(x,yy,g,k)
    else:       # it hangs head down in one loose knot
        U='''.......yy.yy.......
.......rr.bb.......
......rrr.bbb......
.....rrrr.bbbb.....
.....rrrrrbbbb.....
......yyyyyyy......
.ww..RrrrbbbB..ww..
.wrr.rrrrbbbb.bbw..
..rrrrrryrybbbbb...
...rrrryrybbbb.....
.......wwwd........
......wwRRwd.......
......wkwkwwd......
......wwwwwwd......
....rrrryyybbbb....
..rrrrrr...bbbbbb..
..rr..........bb...
..y............y...'''
        c.g(38,46,U,ppal())
        for m in(0,1):      # the strings run to one knot at the feet; some have snapped
            X=lambda x:95-x if m else x
            k=5*m; a,b_=tips[k+4]; c.L(ST,(a,b_),(X(39),45),(X(42),47),(X(45),45))       # slack: each hangs in a bow before it reaches the feet
            a,b_=tips[k+2]; c.L(ST2,(a,b_),(a+(1 if not m else -1),b_+5),(X(33),54),(X(37),53))
            t=tips[k+1]; c.L(ST2,t,(t[0]+(1 if not m else -1),t[1]+4),(t[0],t[1]+8)); t=tips[k]; c.L(ST2,t,(t[0],t[1]+5))
        c.R(ST,45,44,5,3); c.L('5c6c94',(45,46),(47,44)); c.L('5c6c94',(48,46),(49,45)); c.L(ST,(46,43),(44,41),(46,40),(47,43)); c.L(ST,(48,43),(51,41),(52,43),(49,45))      # the feet bound together
        c.L(ST,(38,53),(43,55),(52,54),(57,52)); c.L(ST,(57,52),(60,54),(59,58),(56,57))      # once round the body, and a loose loop
        c.L(ST,(38,53),(35,55),(35,60),(37,63))
    return c.im

def bones(e):
    """the oldest one: a bare skull under a cap with three horns, embers in the sockets"""
    B1='f0e4c4'; B2='b89c84'; B3='70506c'; R='c42038'; R2='70143c'; I='4c2c80'; I2='2c1858'; c=layer(W2,H2)
    # ragged cape
    b=layer(W2,H2); b.P(N,(0,64),(8,54),(26,47),(69,47),(87,54),(95,64)); put(c,rim(b.im,'ff5038','68c8ff'),0,0)
    y={0:0,1:-1,2:1}[e]
    # cap: a middle horn that falls forward, two at the sides
    if e==0: s=((32,22),(29,12),(20,8),(11,13),(6,25),(10,26),(16,19),(22,20),(28,28)); mid=((36,16),(39,5),(48,0),(58,3),(62,10),(58,11),(53,8),(50,10),(59,16)); be=((7,28),(88,28),(61,13))
    elif e==1: s=((32,20),(28,8),(18,2),(9,4),(2,14),(6,16),(13,11),(20,14),(28,26)); mid=((36,14),(40,3),(50,0),(60,2),(65,7),(61,9),(54,7),(51,9),(59,14)); be=((3,18),(92,18),(65,10))
    else: s=((32,24),(28,18),(20,18),(13,26),(12,39),(16,40),(18,32),(23,27),(28,32)); mid=((36,18),(37,9),(46,5),(57,8),(66,17),(63,20),(56,14),(50,14),(59,18)); be=((14,42),(81,42),(66,22))
    c.P(R,*s); c.P(I,*M(*s)); 
    for m in(0,1):
        f=M if m else (lambda *q:list(q)); q=f(*s); c.L('ff5038' if not m else '68c8ff',*q[1:5]); c.L(R2 if not m else I2,*q[5:9])
    c.P(R,*mid[:3],(47,mid[2][1]),(47,17)); c.P(I,mid[2],*mid[3:8],(48,16)); c.L('ff5038',*mid[:3]); c.L('68c8ff',*mid[2:5])
    for x,yy in be: c.E(GO,x,yy,2.6); c.px(x,yy+1,N); c.px(x-1,yy-1,'fff4c0')
    # the skull
    c.P(B1,(31,20+y),(37,15+y),(58,15+y),(64,20+y),(66,29+y),(63,37+y),(58,40+y),(56,46+y),(39,46+y),(37,40+y),(32,37+y),(29,29+y)); c.P(B2,(58,15+y),(64,20+y),(66,29+y),(63,37+y),(58,40+y),(56,46+y),(50,46+y),(55,38+y),(59,30+y),(58,20+y))
    c.P(R,(30,20+y),(35,13+y),(47,13+y),(47,22+y),(36,18+y)); c.P(I,(65,20+y),(60,13+y),(48,13+y),(48,22+y),(59,18+y)); c.L(GO,(30,21+y),(36,18+y),(47,22+y),(59,18+y),(65,21+y))
    c.L(B3,(38,21+y),(40,24+y),(38,27+y)) 
    # sockets
    if e<2:
        for m in(0,1):
            f=M if m else (lambda *q:list(q)); c.P(N,*f((34,27+y),(39,25+y) if e else (39,26+y),(45,30+y),(45,34+y),(40,37+y),(35,35+y),(33,31+y)))
        r=2 if e else 1; 
        for x in(41,54): c.R('ff7838',x-r+1,31+y-r+1,2*r,2*r); c.R('ffe890',x,31+y,2 if e else 1,2 if e else 1)
        if e==0: c.L(B3,(33,25),(39,24),(45,28)); c.L(B3,(62,25),(56,24),(50,28))
    else:
        for m in(0,1):
            f=M if m else (lambda *q:list(q)); c.P(N,*f((33,33+y),(36,28+y),(42,26+y),(45,29+y),(45,35+y),(40,38+y),(35,36+y)))
        for x in(39,55): c.R('a03c30',x,34+y,2,1)
        c.L(B3,(48,19+y),(46,22+y),(49,24+y),(47,27+y)); c.L(B3,(49,24+y),(52,25+y))
    c.P(N,(47,35+y),(45,39+y),(47,40+y),(48,38+y),(50,40+y),(51,39+y),(49,35+y))
    # teeth and jaw
    j={0:0,1:4,2:8}[e]; jy=46+y+j
    if j: c.P(N,(39,45+y),(56,45+y),(57,jy+2),(38,jy+2))
    c.P(B1,(36,jy-3),(38,jy-1),(57,jy-1),(59,jy-3),(58,jy+5),(53,jy+9),(42,jy+9),(37,jy+5)) if j==0 else c.P(B1,(36,jy-5),(39,jy),(56,jy),(59,jy-5),(58,jy+4),(53,jy+8),(42,jy+8),(37,jy+4))
    c.P(B2,(52,jy),(57,jy-1),(58,jy+4),(53,jy+8),(48,jy+8))
    c.R(N,39,44+y,18,1) if j==0 else 0
    for x in range(40,56,3): c.R(B1 if x<51 else B2,x,42+y,2,4); c.R(N,x+2,43+y,1,3); c.R(B1 if x<51 else B2,x,jy-2 if j else jy-1,2,3); c.R(N,x+2,jy-1 if j else jy-1,1,3)
    if j==0: c.R(N,39,45,18,1)
    # ruff
    for i,x in enumerate((20,32,44,56,68,80)): 
        k=61-abs(x-50)//8; c.P(('e8dcf0','9484b4')[i%2],(x-8,55+abs(x-50)//7),(x+8,55+abs(x-50)//7),(x,64)) if not(e==2 and 40<x<60) else 0
    return c.im
WHO=[('joker',joker),('widow',widow),('croupier',croupier),('puppeteer',puppeteer),('bones',bones)]
def emit(o):
    """every opponent, a byte a pixel: the waiting picture whole, then the boxes of the other two"""
    tot=0; rows=[]
    for n,f in WHO:
        ims=[f(e) for e in range(3)]
        def ix(im,box,pal):
            q=[]; p=im.load()
            for y in range(box[1],box[3]):
                for x in range(box[0],box[2]):
                    v=0
                    if p[x,y][3]:
                        k=(p[x,y][0]>>3)<<11|(p[x,y][1]>>2)<<5|p[x,y][2]>>3
                        if k not in pal: pal.append(k)
                        v=pal.index(k)+1
                    q.append(v)
            return q
        P=[[],[],[]]; parts=[(ix(ims[0],(0,0,W2,H2),P[0]),(0,0,W2,H2))]
        for e in(1,2):
            a,b=ims[0].load(),ims[e].load(); d=[(x,y) for y in range(H2) for x in range(W2) if a[x,y]!=b[x,y]]
            B=[min(x for x,y in d)&~1,min(y for x,y in d),(max(x for x,y in d)+2)&~1,max(y for x,y in d)+1]; parts.append((ix(ims[e],B,P[e]),B))
        assert max(map(len,P))<255
        for e in range(3): o.append('static const uint16_t face_%s_p%d[%d] = { %s };'%(n,e,len(P[e]),', '.join('0x%04x'%v for v in P[e])))
        for e,(b,B) in enumerate(parts): o.append('static const uint8_t face_%s_%d[%d] = {'%(n,e,len(b))); o+=['  '+','.join(map(str,b[i:i+64]))+',' for i in range(0,len(b),64)]; o.append('};'); tot+=len(b)
        rows.append('  { { %s } },'%(', '.join('{ face_%s_%d, face_%s_p%d, %d, %d, %d, %d }'%(n,e,n,e,B[0],B[1],B[2]-B[0],B[3]-B[1]) for e,(b,B) in enumerate(parts))))
    o+=['static const struct { struct { const uint8_t *ix; const uint16_t *pal; uint8_t x, y, w, h; } mood[3]; } FACES[%d] = {'%len(WHO)]+rows+['};']; print('faces',tot,'bytes')
if __name__=='__main__' and len(sys.argv)<2:
    o=['/* GENERATED by assets/portraits.py: the five opponents, a byte a pixel, 0 is clear */','#pragma once','#include <stdint.h>']; emit(o); open(D+'/../src/faces.h','w').write('\n'.join(o)+'\n')
if __name__=='__main__' and len(sys.argv)>1:      # a sheet to look at
    z=int(sys.argv[2]); o=Image.new('RGB',(3*(96*z+8),len(WHO)*(64*z+8)+80),(40,42,40)); only=sys.argv[3].split(',') if len(sys.argv)>3 else None; r=0
    for n,f in WHO:
        if only and n not in only: continue
        for e in range(3):
            bg=Card('1c1230',w=96,ht=64); [bg.R('120a22',0,y,96,1) for y in range(4,64,6)]; [bg.R('120a22',x,y,1,6) for y in range(4,64,6) for x in range((y//6%2)*8,96,16)]
            im=f(e); bg.im.paste(im,(0,0),im); o.paste(bg.im.resize((96*z,64*z),0),(e*(96*z+8),r*(64*z+8))); 
        r+=1
    for i,(n,f) in enumerate(WHO): im=f(0); o.paste(im,(i*104,len(WHO)*(64*z+8)+8),im)
    o.save(sys.argv[1])
