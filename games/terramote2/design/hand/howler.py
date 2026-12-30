"""The Gaunt Howler, the hand it calls up, the bursting ground, its hook and chain; FRAMES: first form walk 1-3, claws raised, claws down,
crouched, leap; second form the same seven, then chains raised, chain thrown. All masses are shaded solids (flesh.py)."""
from flesh import *
def fiend(form=1,w=0,atk=0):
    c=Clay(); f2=form==2; d=[0,1,-1][w%3] if not atk else 0; ox,oy={3:(1,9),4:(0,0),5:(1,3),6:(-1,2)}.get(atk,(0,0)); G=lambda q:[(x+ox,y+oy) for x,y in q]
    # wings: folded skin, hooked fingers
    U=[[(57,1),(62,11),(60,23),(53,30)],[(60,6),(62,17),(60,28),(53,35)],[(61,17),(62,29),(57,40),(51,40)]][w%3]
    V=[[(7,1),(1,9),(3,19),(10,24)],[(3,6),(1,15),(4,24),(11,28)],[(1,18),(1,28),(6,34),(12,32)]][w%3]
    if atk==1: U=[(54,1),(61,3),(62,14),(54,26)]; V=[(17,2),(10,1),(2,8),(2,20),(9,27)]
    if atk==2: U=[(62,10),(62,22),(60,34),(53,36)]; V=[(20,1),(13,3),(12,12),(17,20)]
    if atk==3: U=[(58,4),(61,12),(60,22),(54,28)]; V=[(7,3),(2,10),(3,19),(10,24)]
    if atk==4: U=[(56,1),(62,5),(62,18),(54,27)]; V=[(12,1),(3,2),(1,14),(8,22)]
    if atk in(3,5,6): U=[(min(62,x+ox),max(1,y+oy//2)) for x,y in U]; V=[(max(1,x+ox),max(1,y+oy//2)) for x,y in V]
    c.web((22+ox,18+oy*.7),V,'webf'); c.web((44+ox,17+oy*.7),U,'web')
    # far leg and near leg: thigh, bent hock, splayed foot
    def leg(q,col,dirs,k=1.):
        (ax,ay),(kx,ky),(hx,hy),(fx,fy)=G(q); fy=min(fy,62)
        c.mass([[(ax,ay,4.6*k),((ax+kx)/2,(ay+ky)/2,4.7*k),(kx,ky,3.0*k)]],col)
        c.mass([[(kx,ky,2.9*k),(hx,hy,2.1*k)],[(hx,hy,2.1*k),(fx,fy-2,1.9*k)]],col)
        hand(c,fx,fy-2,dirs,2.2*k,col,1.25)
    F,N=[([(33,45),(35,51),(30,57),(32,62)],[(41,45),(46,50),(43,57),(46,62)]),([(33,45),(39,51),(41,57),(46,61)],[(41,45),(43,51),(36,57),(37,62)]),([(33,45),(33,52),(27,56),(25,62)],[(41,45),(48,49),(49,56),(54,61)])][w%3] if not atk else {
       1:([(32,45),(34,51),(28,57),(28,62)],[(41,45),(47,50),(44,57),(49,62)]),2:([(32,45),(33,52),(26,57),(24,62)],[(41,45),(49,49),(51,56),(55,62)]),3:([(33,43),(40,45),(36,50),(37,53)],[(41,43),(50,42),(46,49),(50,53)]),
       4:([(32,45),(42,50),(48,55),(53,57)],[(39,44),(48,45),(52,51),(55,51)]),5:([(34,45),(36,51),(30,56),(30,59)],[(41,45),(49,48),(49,55),(53,59)]),6:([(32,45),(32,51),(24,56),(23,60)],[(40,45),(49,48),(51,55),(55,60)])}[atk]
    ft=[(2.85,6,.4),(.3,5,-.4),(2.4,5,.3)] if atk!=4 else [(.2,6,.4),(1.0,6,.5),(1.8,4,.4)]
    leg(F,'far',[(a,l-1,b) for a,l,b in ft],.9); leg(N,'hide',ft)
    # far arm
    A,H={0:([(19,18),(9,31+d),(11,44.5+d*2)],[(2.75,8,.5),(.75,7,-.5),(2.2,10,.4),(1.5,10,-.3)]),1:([(19,20),(9,26),(9,17)],[(-2.75,7,-.4),(-.5,6,.4),(-2.1,10,-.3),(-1.4,11,.3)]),
       2:([(20,20),(9,29),(11,44)],[(2.7,7,.5),(.8,7,-.5),(2.1,10,.4),(1.5,9,-.3)]),3:([(19,18),(8,27),(9,42)],[(2.8,7,.5),(.6,6,-.5),(2.2,8,.4),(1.5,8,-.3)]),
       4:([(19,18),(10,21),(11,34)],[(2.9,7,.5),(1.0,8,-.4),(2.3,9,.4),(1.7,10,.3)]),5:([(19,18),(8,28),(13,41)],[(2.6,7,.5),(.6,6,-.5),(2.0,9,.4),(1.4,8,-.3)]),
       6:([(19,18),(10,21),(9,12)],[(-2.75,6,-.4),(-.6,6,.4),(-2.1,8,-.3),(-1.4,8,.3)])}[atk]
    (ax,ay),(ex,ey),(hx,hy)=G(A)
    c.mass([[(ax,ay,4.6),(lerp(ax,ex,.6),lerp(ay,ey,.5),3.8),(ex,ey,3.0)]],'far'); c.mass([[(ex,ey,3.0),(lerp(ex,hx,.45),lerp(ey,hy,.45),3.3),(hx,hy,2.1)]],'far'); hand(c,hx,hy+(1 if hy>ey else -1),H,2.8,'far')
    # spines along the hump, then the trunk over their roots
    for x,y,l,a in((51,14,7,-1.1),(46.5,11,9,-1.35),(41,8.5,8,-1.5),(26,11,6,-1.9)): c.claw(x+ox,y+oy,a,l,2.5,-.35,lift=-.2)
    m=lambda q:[(x+ox,y+oy,*r) for x,y,*r in q]
    c.mass([m([(27,18,9),(35,16.5,11),(43,19.5,10)]),m([(44,23,8.5),(43,31,7),(39,40,5.6),(37,47,5)]),m([(30,26,9),(33,36,6),(36,45,4.6)])],'hide',
        marks=m([(36,8,3,1.5,1),(43,11,2.6,1.6,1),(48,15,1.6,2.2,1),(39,13,4,1.5,-1),(46,20,2.6,1.4,-1),(31,12,2.5,1.4,-1),(41,17,2.2,1.3,-1),(47,26,1.5,3,-1)]))
    # starved belly: the hollow, then ribs that curve round it, each with its own light and shade
    ho=c.fill(G([(35,24),(44,22),(48,27),(46,35),(42,42),(38,45),(35,43),(34,33)]),'0a060b')
    if f2:                                                    # torn open: fire behind broken ribs
        for q,h in(([(35,25),(43,23),(46,29),(43,38),(38,43),(35,36)],'5a1408'),([(37,27),(43,26),(44,31),(41,37),(38,39),(36,33)],'b83408'),([(38,29),(42,28),(42,33),(40,36),(38,35)],'f86c10'),([(39,30),(41,30),(41,33),(39,34)],'ffd060')): c.fill(G(q),h,ho)
        for x,y,a,l,r in((47,23,2.9,6,1.4),(48,28,2.8,5,1.4),(46,34,2.9,5,1.3),(43,40,3.2,5,1.2),(34,27,-.1,3,1.1),(34,33,.2,4,1.1),(35,40,-.3,3,1.0)): c.claw(x+ox,y+oy,a,l,r,.5 if a>1 else -.5,'rib')
        c.mass([m([(44,20,1.3),(49,24,1.5),(48,33,1.4),(43,42,1.3)])],'gum',.1,shade=1)
    else:
        for a,b,y,r in((34,47,25,1.25),(35,47,29.5,1.3),(35.5,45.5,34,1.2),(36,43.5,38.2,1.1),(36.5,41.5,42,1.0)):
            c.mass([m([(b+.5,y-1.6,r+.35),(b-3,y+1.2,r),((a+b)/2-1,y+2.2,r),(a,y+1.2,r*.75)])],'rib',.12,shade=0,keep=True)
    # near arm: shoulder, upper arm, bone spur at the elbow, swelling forearm
    def near():
        A,H,sp={0:([(48,17),(58,32-d),(51,46-d)],[(.8,8,-.5),(2.95,9,.5),(1.4,11,-.3),(2.2,11,.4)],-.55),1:([(48,18),(57,26),(54,18)],[(-2.9,9,-.5),(-.5,7,.4),(-2.2,12,-.4),(-1.5,12,.3)],.5),
          2:([(46,20),(50,39),(31,50)],[(1.9,8,.5),(3.7,10,.5),(2.5,11,.4),(3.1,13,.3)],.2),3:([(48,17),(58,27),(53,42)],[(.7,7,-.5),(3.0,8,.5),(1.4,9,-.3),(2.2,9,.4)],-.5),
          4:([(47,18),(51,33),(37,44)],[(1.8,9,.4),(3.6,10,.5),(2.4,11,.4),(3.0,12,.3)],.1),5:([(48,17),(57,25),(52,36)],[(.9,7,-.5),(3.0,8,.5),(1.6,9,-.3),(2.4,9,.4)],-.4),
          6:([(48,17),(57,23),(56,14)],[(-2.9,8,-.5),(-.6,5,.4),(-2.2,9,-.4),(-1.5,9,.3)],.6)}[atk]
        (ax,ay),(ex,ey),(hx,hy)=G(A); c.claw(ex+.5,ey-1.5,sp,min(8,62-ex) if abs(sp)<1.2 else 8,2.7,.3)
        c.mass([[(lerp(ax,ex,.35),lerp(ay,ey,.4),4.0),(lerp(ax,ex,.8),lerp(ay,ey,.72),3.3),(ex,ey,2.9)]],'hide'); c.mass([[(ax-1,ay,5.4),(lerp(ax,ex,.25),lerp(ay,ey,.22),4.6)]],'hide',.06,marks=[(ax-2,ay-3,2.6,1.4,1)])
        lx,ly=lerp(ex,hx,.4),lerp(ey,hy,.4); c.mass([[(ex,ey,3.0),(lx,ly,3.6),(lerp(ex,hx,.8),lerp(ey,hy,.8),2.4),(hx,hy,2.0)]],'hide',.04,marks=[(lx-1,ly-2,1.3,2.6,1),(lx+1,ly+3,1.4,2.2,-1)])
        s=1.6 if hy>ey else -1.6; hand(c,hx,hy+s,H,2.9)
    if atk not in(2,4): near()
    if atk in(3,4,5,6) or f2 and not atk:                                   # chains out of the open chest
        if f2 and atk!=3 and atk!=4:
            t=w%3; K={0:[[(43,31),(50,29-t),(56,33),(57,41+t)],[(38,37),(33,47),(27,51),(26,54+t)]],5:[[(43,31),(51,33),(56,25),(56,12)],[(38,37),(43,45),(53,46),(57,34)]],6:[[(38,37),(46,45),(54,45)],[(43,29),(52,28),(57,32)]]}[atk]
            for i,q in enumerate(K): chain(c,G(q),up=atk==5)
    # the head stands off from the hump by a dark nape
    c.mass([m([(32,13,2.2),(37,19,3),(37,28,4 if atk in(2,4) else 3),(35,34 if f2 else 37,2.4 if not f2 else 1.4)])],'hide',-.75,shade=0)
    hx,hy=(0,d) if not atk else {1:(5,-3),2:(-6,1),3:(-2,1),4:(-5,-1),5:(3,-2),6:(-4,2)}[atk]; o=[0,1,-1][w%3] if not atk else {1:0,2:4,3:-1,4:3,5:0,6:4}[atk]
    hx+=ox; hy+=oy; P=lambda q:[(x+hx,y+hy+(o if y>=36 else o*.4 if y>30 else 0),*r) for x,y,*r in q]; Z=lambda q:P(q)
    hot=f2 or atk
    c.horn(P([(17,17),(13,14),(11,10),(12,6)]),3.0); c.horn(P([(30,14),(33,10),(34,5),(33,1.8)]),3.0)
    x,y=P([(19,48)])[0]; c.claw(x,y,1.95,min(9,62.5-y),2.8,-.4,lift=-.15)
    c.mass([P([(17,22,5.2),(24,18,7.2),(31,22,5.6)]),P([(15,24,4),(14,32,3),(16,40,3.2),(22,46,4),(28,42,3.6),(33,33,3.6),(33,25,4.6)])],'hide',.10,
        marks=P([(22,13,3,1.4,1),(28,14,3,1.3,-1),(34,30,1.2,4,-1)]))
    mo=c.fill(P([(14,26),(19,23),(27,23),(32,27),(32,33),(29,40),(24,44),(19,43),(15,36)]),'090409')
    c.fill(P([(18,30),(23,27),(29,30),(28,37),(23,41),(18,37)]),'4a0e0a',mo); c.fill(P([(20,32),(23,29),(27,32),(26,37),(23,39),(20,37)]),'9c240a',mo)
    c.fill(P([(21,34),(23,31),(26,34),(24,38),(22,37)]),'ee5a0c',mo)
    if hot: c.fill(P([(22,35),(23,33),(24,35),(23,37)]),'ffc040',mo)
    # gums, then teeth: curved, none like the next, black between them
    c.mass([P([(13.5,27,1.3),(18,23.6,1.4),(26,23.4,1.4),(32.5,27,1.4)])],'gum',shade=1)
    for x,y,l,r,b in((21,24.5,4,.55,.3),(14,27.5,5,.6,.2),(32,28,8,.85,-.35),(24.6,24.5,8,.95,.25),(17.4,25.5,13,1.15,.45),(28.6,25,5,.6,-.3)): c.claw(x+hx,y+hy,1.57-b*.35,l,r,b)
    c.mass([P([(15,38,1.2),(18.5,43,1.4),(24,44,1.4),(29.5,39.5,1.2)])],'gum',.05,shade=0)
    for x,y,l,r,b in((15.8,39,4,.6,.3),(29,39.5,7,.9,-.4),(25.4,43,4,.55,-.2),(21.3,43,8,1.05,.3)): x,y=P([(x,y)])[0]; c.claw(x,y,-1.57+b*.35,l,r,-b)
    # brows and eyes deep under them
    c.fill(P([(15,21),(18,19),(22,22),(19,23)]),'090409'); c.fill(P([(26,22),(29,19),(34,21),(31,23)]),'090409')
    c.mass([P([(14,19,1.6),(18,18,2.1),(22,21,1.6)])],'hide',.2,shade=1); c.mass([P([(26,21,1.6),(30,18,2.1),(34,19,1.7)])],'hide',.1,shade=1)
    for (x,y),h in(((17,21),'ff9020'),((18,21),'ffe080'),((19,22),'f05008'),((29,21),'ffe080'),((28,22),'f05008'),((30,21),'ff9020'),((31,21),'c03008')): c.fill(P([(x,y)])*2,h)
    if atk in(2,4): near()
    if f2 and atk==6: chain(c,G([(41,33),(31,40),(16,41),(4,41)]),hook=False,hot=5)
    return c.im()
def hand_run(f=0):
    """the torn-off hand: it runs on its fingers, wrist in the air, the bone sticking out"""
    c=Clay(24,24); T=f*math.pi/2
    def fin(i,x,y,ex,col):
        t=T+i*2.4; fx=ex+2*math.sin(t); fy=22-2.2*max(0,math.cos(t)); kx=(x+fx)/2+(2.2 if ex>12 else -2.2); ky=y-1.2+(fy-22)*.5
        c.mass([[(x,y,2.0),(kx,ky,1.8)]],col,shade=1); c.mass([[(kx,ky,1.7),(fx,fy-4,1.2)]],col,shade=1); c.horn([(fx,fy-5),(fx+(.8 if ex>12 else -.8),fy-3),(fx+(0 if ex>12 else .2),fy)],1.2,shade=0)
    fin(0,8,12,5,'far'); fin(2,14,13,17,'far')
    c.horn([(18,8),(20,5),(21,1.5)],1.7,shade=0); c.mass([[(11,11,4.8),(15,9.5,4.2),(18.5,7,3.1)]],'hide',.05,marks=[(10,8,2,1.2,1),(14,11,2,1.2,-1)]); c.mass([[(17,4.5,1.0),(20,6.5,1.1),(20.5,9,1.0)]],'gum',shade=0)
    mo=c.fill([(8,10),(12,8),(16,9),(15,13),(10,14)],'090409'); c.fill([(11,11),(13,10),(13,12)],'ee5a0c',mo); c.fill([(12,11)]*2,'ffc040',mo)      # the mouth in its palm
    for x,y,k in((9,10,4),(9,11,3),(11,9,5),(13,9,4),(13,10,3),(15,10,4),(10,13,4),(12,13,5),(14,12,4),(14,13,3)): c.dot(x,y,k,'bone')
    fin(1,7,13,2.5,'hide'); fin(3,11,14,10.5,'hide'); fin(4,15,12.5,20,'hide'); return c.im()
def lerp(a,b,t): return a+(b-a)*t
FRAMES=[fiend(1,0),fiend(1,1),fiend(1,2),fiend(1,0,1),fiend(1,0,2),fiend(1,0,3),fiend(1,0,4),fiend(2,0),fiend(2,1),fiend(2,2),fiend(2,0,1),fiend(2,0,2),fiend(2,0,3),fiend(2,0,4),fiend(2,0,5),fiend(2,0,6)]
HANDS=[hand_run(i) for i in range(4)]
# ---- what it throws at you: the ground bursting open (three steps), and the hook on its chain
from pix import pal as _pal
def gr(t,p,w,h):
    P=_pal(p); im=Image.new('RGBA',(w,h),(0,0,0,0))
    for y,l in enumerate(t.strip('\n').split('\n')):
        for x,c in enumerate(l):
            if c!='.' : im.putpixel((x,y),P[c]+(255,))
    return im
FP='k=0c0810 K=241820 d=443038 D=6c5058 c=9aa0c8 e=5a1408 E=a82808 o=f05008 O=ff9020 y=ffd060 i=f0e4c0 I=fffcec S=a08c64 a=847888 n=3c3440'
BURST=[gr(t,FP,16,16) for t in ("""
................
................
................
................
................
................
................
................
................
.......c........
......cDk.......
...c..dDk..c....
..cDk.oOk.cDk...
..dDKkOyokdKk...
.dKkEooOyoEKkk..
kKkEooyyOooEkKk.""","""
................
................
.........c......
........cDk.....
........dDk.....
...c...cDDk.....
...Dk..dDKk.....
...dDk.dDKk..c..
...dDk.dDKk.cDk.
...dDKkdKKkkdDk.
..kdKKodKkoOdKk.
..kdKkOKKkyodKk.
..kdKkyoKkyOKKk.
.kkKkoyOkoyooKkk
.kKkEoyyOyyOEkKk
kkEEooyyyyooEEkk""","""
.......c........
......cDk.......
..c...dDk....c..
.cDk.cDDk...cDk.
..dD.dDKk..cDk..
..dDkdDKk..dDk..
...dDkdKkkcDKk..
...dDkdKKkdDKk..
...kdKkKKodKKk..
...kdKkoKkdKk...
....kKkyokKKk...
...kkKkyOkKkk...
..kKkoooyokKKk..
..kkEEoOoooEkkk.
.kkkEEEooEEEkkkk
kkkkkEEEEEEkkkkk""")]
KP='k=100e18 d=28262f m=464450 n=6c6c7c l=9a9cae w=d4d8e4 r=5c1816 R=882a20'
HOOK=gr("""
....wlk.......
..wlnmd.......
.wlnd...ww....
wlnd.....wln..
wlm....wllnnmk
lnm....dmmddnm
lnmk.....ddmmd
.nnmd.........
..mnnmmmd.....
....ddddk.....""",KP,14,10)
LINK=gr("""
.wlln
wk..m
.nmmd""",KP,5,3)
EDGE=gr("""
.....
wllnm
.mddk""",KP,5,3)
LINKS=Image.new('RGBA',(16,16)); LINKS.paste(LINK,(0,0)); LINKS.paste(EDGE,(5,0))
FX=BURST+[HOOK,LINKS]
CANDLE=gr("""
.......o........
.......O........
......oyo.......
......OyO.......
......oIo.......
.......y........
.......k........
.....kKKDk......
.....KkKDc......
.....ddKDk.k....
....kdKDDkkK....
....dKkKDkDk....
....dKKKDkk.....
..kkKKKKDDkkk...
.SSkkKKKDkkSSi..
..kSSSSSSSiik...""",FP,16,16)
CHAIN=gr("""
..........wll...
.........wk.nm..
.........l..nd..
.........nmmd...
.......wlnd.....
.......lnd......
.....wllm.......
....wk..m.......
....l..nd.......
....nmmd....w...
...wlm.....wlm..
...lnd....wlnnd.
...lnm......lnd.
...wlnm....lnmk.
....lnnnlllnmd..
.....dmmnnmdk...""",KP,16,16)
EYE=gr("""
................
................
.....kkkkk......
...kkSSiiSkk....
..kSiiIIIiiSk...
..SiIIIIIIIiSk..
.kSIIkkkkIIiSk..
.kiIkeEEokIiSk..
.kiIkEkkokIiEk..
.kSIkeEokkIiEk..
..SiIkkkkIiSk...
..kEiIIIIiSek...
...kESiiSSe.k...
.....eeEe...k...
......E..e......
......e.........""",FP,16,16)
