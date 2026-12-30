"""The Rift Grasper: a black, eyeless thing that hangs out of a tear in the world, all arms and a mouth down its chest; its crawling lump and
the arm that comes out of the ground. FRAMES: first form hangs in the rift 1-3, arms drawn back, the grab, the rift tears open, hands on its
edge; second form the same seven, then arms sunk into the rock, dragged back in. Shaded solids (flesh.py), light from the upper left."""
from flesh import *
def lerp(a,b,t): return a+(b-a)*t
def tear(c,cx,cy,rx,ry,seed=0,holes=1):
    """the rift: torn edges of green light round a black hole; the light is brightest at the very edge of the hole"""
    n=22; k=[1.0,1.35,.95,1.2,.9,1.45,1.0,1.15,.92,1.3,1.02]
    def ring(f,j): return [(cx+math.cos(2*math.pi*i/n)*rx*(f+(k[(i*3+seed)%11]-1)*j),cy+math.sin(2*math.pi*i/n)*ry*(f+(k[(i*3+seed)%11]-1)*j)) for i in range(n)]
    def cl(q):                                                            # pressed together towards the edge of the picture, never cut by it
        g=lambda v,m,e:m if m>=e-.1 else (m+(e-m)*(1-math.exp(-(v-m)/(e-m))) if v>m else v)
        return [(g(x,cx+rx*.8,61.6),(63-g(63-y,63-cy+ry*.8,62.4)) if y<cy else g(y,cy+ry*.8,62.6)) for x,y in q]
    for f,j,h in((1.32,1.1,'0f4a1a'),(1.2,.9,'1c7a26'),(1.1,.7,'48b82c'),(1.02,.5,'98ec44'),(.94,.35,'e8ffb0'),(.88,.3,'0c2a16'),(.78,.2,'050609')): c.fill(cl(ring(f,j)),h)
def arm(c,q,r,H,col,ph=2.7,seams=True,th=1.4):
    """shoulder, elbow, wrist, hand; a knob at the elbow, sinews that shine green in the bends"""
    (ax,ay),(ex,ey),(hx,hy)=q
    c.mass([[(ax,ay,r),(lerp(ax,ex,.5),lerp(ay,ey,.5)-.8,r*.92),(ex,ey,r*.72)]],col)
    c.mass([[(ex,ey,r*.86)]],col,.08,shade=1); c.mass([[(ex,ey,r*.70),(lerp(ex,hx,.42),lerp(ey,hy,.42),r*.86),(hx,hy,r*.52)]],col)
    if seams:
        x,y=lerp(ax,ex,.62),lerp(ay,ey,.62); c.mass([[(x,y+r*.2,.6),(lerp(ax,ex,.9),lerp(ay,ey,.9)+r*.25,.6)]],'rift',.1,shade=0,keep=True)
        c.mass([[(lerp(ex,hx,.3),lerp(ey,hy,.3)+.5,.6),(lerp(ex,hx,.62),lerp(ey,hy,.62)+.5,.6)]],'rift',0,shade=0,keep=True)
    hand(c,hx,hy,H,ph,col,th)
def grasper(form=1,w=0,atk=0):
    c=Clay(); f2=form==2; V='voidg' if f2 else 'void'; d=[0,1,-1][w%3] if not atk else 0; cx,cy=48,31
    if atk==3:                                                            # a tear opens: light, black, one set of nails
        tear(c,45,31,8 if not f2 else 10,15 if not f2 else 18,1)
        for q in([(45,14),(42,8),(44,3)],[(45,48),(48,55),(46,61)],[(37,30),(29,28),(23,31),(17,29)],[(53,33),(58,36),(61,34)]): c.horn(q,1.2,'rift',-.1)
        for y,a in((27,3.0),(31,2.9),(35,3.2)): c.claw(39,y,a,6,1.4,.4)
        return c.im()
    R=(11,21) if not f2 else (17,26); tear(c,48 if not f2 else 44,31,R[0]-(3 if atk==6 else 0),R[1]-(6 if atk==6 else 0),w)
    for q in([(49,9),(46,5),(48,2)],[(50,54),(53,58),(52,61)]): c.horn(q,1.4,'rift',.1)
    if atk==4:                                                            # hands on the edge, the head still in the dark
        c.mass([[(50,28,7),(49,38,6)]],'voidf',-.35); 
        for x,y,h in((45,27,'98ec44'),(50,26,'98ec44'),(46,27,'e8ffb0'),(51,27,'48b82c')): c.fill([(x,y)]*2,h)
        for i,(x,l) in enumerate(((43,5),(46,8),(49,6),(52,4))): c.claw(x,33,1.6,l,1.0,(-.2,.2,-.1,.2)[i])
        arm(c,[(52,20),(57,12),(54,10)],3.2,[(-2.5,6,.4),(-1.8,5,-.3),(2.6,6,.4)],'voidf',seams=False)
        arm(c,[(46,24),(34,14),(31,20)],4.2,[(3.0,8,.5),(1.3,8,-.4),(2.5,9,.4),(1.9,9,.2)],V); arm(c,[(47,42),(36,52),(31,46)],4.2,[(3.4,8,.5),(-1.6,6,-.4),(2.8,8,.4),(-2.3,7,.3)],V)
        return c.im()
    # arms behind the head: they come round it from all sides of the hole
    arm(c,[(53,17),(57,9),(55,6)] if atk!=6 else [(53,24),(58,16),(56,10)],3.0,[(-.5,4,.4),(-2.8,5,-.4),(-1.8,3,.2)],'voidf',2.2,False,1.1)
    arm(c,[(53,45),(57,52),(56,56)],3.2,[(.3,4,.4),(2.8,5,-.4),(1.6,4,.2)],'voidf',2.2,False,1.1)
    A={0:[([(48,14),(36,5),(24,6)],[(3.4,8,.4),(2.0,6,.4),(2.8,8,.3)]),([(48,14),(37,7),(28,3.5)],[(2.9,7,-.4),(-2.7,5,.4),(2.3,7,.3)]),([(48,14),(34,4),(23,10)],[(3.1,7,.4),(1.4,6,-.4),(2.3,8,.3)])][w%3],1:([(50,15),(45,6),(36,5.5)],[(3.5,7,.4),(2.0,5,.4),(2.9,8,.3)]),2:([(48,15),(33,6),(19,8)],[(3.4,8,.4),(2.0,6,.4),(2.7,9,.3)]),
       5:([(48,15),(37,5),(27,9)],[(2.9,7,.4),(1.5,6,-.4),(2.2,8,.3)]),6:([(50,19),(38,11),(24,7)],[(-2.8,7,.4),(2.8,7,.4),(3.2,8,.3)])}[atk]
    arm(c,A[0],3.2,A[1],'voidf',2.2,True,1.2)
    M={0:[([(46,21),(25,13),(11,23)],[(3.1,7,.5),(1.0,8,-.4),(2.4,9,.4),(1.7,9,.2)]),([(46,21),(26,17),(15,10)],[(-2.7,8,.5),(1.7,6,-.4),(3.3,10,.4),(2.6,8,.2)]),([(46,21),(22,14),(14,32)],[(2.8,7,.6),(.5,6,-.6),(2.2,8,.6),(1.5,8,.5)])][w%3],1:([(49,20),(36,11),(20,13)],[(3.4,9,.5),(1.2,8,-.4),(2.8,11,.4),(2.0,10,.3)]),
       2:([(44,22),(19,16),(10,33)],[(2.7,7,.4),(.7,7,-.4),(2.1,9,.4),(1.5,10,-.2)]),5:([(45,20),(18,17),(10,45)],[(2.6,6,.3),(.7,6,-.4),(1.7,5,.2)]),6:([(49,24),(33,18),(17,20)],[(3.4,8,.4),(1.7,7,-.4),(-2.8,9,.3),(2.7,9,.3)])}[atk]
    arm(c,M[0],4.6,M[1],V,2.9,True,1.6)
    if f2:
        E={0:[(48,44),(38,57),(27,58+d*.5)],1:[(48,44),(42,56),(32,58)],2:[(48,44),(35,57),(23,59)],5:[(47,46),(40,52),(38,58)],6:[(48,43),(37,54),(26,57)]}[atk]
        arm(c,E,3.0,[(3.5,7,.4),(2.6,3,.3),(2.95,8,.3)] if atk!=5 else [(2.4,3,.3)],'voidf',2.1,True,1.1)
    if f2 and atk not in(5,): arm(c,[(46,40),(28,34),(13+d,40-d*3)] if atk!=1 else [(47,40),(34,36),(22,34)],3.3,[(3.4,6,.4),(1.5,6,-.4),(2.8,7,.3),(2.1,7,.2)],V,2.2,True,1.2)
    # the head is one great blind maw, thrust out of the hole on a thick neck
    lx={0:[0,-3,2][w%3],1:2,2:-5,5:0,6:3}[atk]; ly={0:[0,2,-2][w%3],1:-1,2:2,5:1,6:-1}[atk]; o={0:[0,3,-4][w%3],1:-3,2:3,5:4,6:1}[atk]; P=lambda q:[(x+lx,y+ly,*k) for x,y,*k in q]; L=lambda q:[(x+lx,y+ly+o*(50-x)/22,*k) for x,y,*k in q]
    for x,y,a,l in((49,17,-1.0,8),(44,14,-1.35,9),(38,13.5,-1.7,8)): c.claw(x+lx,y+ly,a,l,2.3,-.45,V,.05)
    c.mass([L([(50,38,7),(42,44,5.2),(33,46,3.6),(26,44,2.4)])],'voidf',.12,shade=2)
    for x,l in((40,5),(32,4)): X,Y=L([(x,48)])[0]; c.claw(X,Y,1.9,l,1.6,.4,'voidf',.1)
    m=c.fill(P([(46,26),(24,28)])+L([(25,42),(35,44),(46,40)]),'040508')
    c.fill(P([(46,28),(35,30)])+L([(35,40),(46,38)]),'0b3a16',m); c.fill(P([(46,29),(39,31)])+L([(40,38),(46,37)]),'1c7a26',m)
    if f2 or atk in(2,5): c.fill(P([(46,31),(42,32)])+L([(42,36.5),(46,36)]),'98ec44',m)
    for x,l,r,b in((40.5,5,.8,.5),): X,Y=L([(x,43)])[0]; c.claw(X,Y,-1.57-b*.5,l,r,b)
    c.mass([P([(51,28,8.5),(44,22,8.2),(35,21,6.6),(27,23.5,4.2),(22.5,25.5,2.4)])],V,.03,marks=P([(36,15.8,4.5,1.4,1),(46,15.5,2.5,1.4,1),(27,20.5,2.5,1.1,1),(42,21,4,1.5,-1),(32,24.5,3,1.2,-1),(50,24,2,3,-1)]))
    for x,y,A,l,r,b in((44.5,29,1.35,3.5,.7,-.4),(39.5,28.4,1.75,7,1.25,.6),(35.3,27.6,1.5,3,.7,-.3),(30.5,27.4,1.85,10,1.6,.7),(26.6,27.4,1.6,3,.7,.3),(23.6,26.6,2.1,5.5,1.0,.6)): c.claw(x+lx,y+ly,A,l,r,b)
    for x,y,A,l,r,b in((25.5,43,-1.95,7,1.25,-.6),(33.5,45.3,-1.45,8,1.35,.6),(29.4,45,-1.7,3,.7,-.3),(39,44,-1.25,4,.9,.5)): X,Y=L([(x,y)])[0]; c.claw(X,Y,A,l,r,b)
    # where eyes should be: three gashes torn across the brow, light under them
    for q in([(37,14.6),(33.5,18),(31.5,23)],[(41.5,14.6),(38.5,18.5),(37,24)],[(45.5,15.5),(43.5,19.5),(42.5,23)]): 0 if f2 else (c.horn([(x+lx+.8,y+ly) for x,y in q],1.3,V,-.6,0),c.horn([(x+lx,y+ly) for x,y in q],.55,'rift',.12,0))
    for q in([(49,24),(51,29),(49,34)],[(47,41),(43,45)]): c.mass([[(x+lx,y+ly,.75) for x,y in q]],'rift',.05,shade=0,keep=True)
    if f2:                                                                    # the skull is torn wide open: light bursts out between broken edges
        for x,y,a,l in((41,17,-1.75,13),(45.5,17,-1.3,15),(37.5,18,-2.15,10)): c.claw(x+lx,y+ly,a,min(l,(y+ly-1.5)/max(.2,-math.sin(a))),3.0,.4,'rift',0)
        c.fill(P([(33,15),(37,17),(39,13),(43,16),(47,12),(50,16),(48,21),(44,25),(41,27),(39,23),(36,21)]),'0a2a14')
        c.fill(P([(35,16.5),(38,18),(40,15),(43,18),(47,14),(48,18),(46,21),(42,25),(40,21),(37,20)]),'48b82c'); c.fill(P([(38,19),(41,17),(43,19),(46,17),(45,20),(42,23),(41,20)]),'e8ffb0')
        for x,y,a,l in((33.5,17,-.5,4.5),(36.5,22,-.75,4),(49.5,19,-2.7,4.5),(46,24.5,-2.2,4),(50,15.5,2.8,3.5)): c.claw(x+lx,y+ly,a,l,1.5,.5,'bone',.1)
    # the lower arm, in front
    if atk!=5:
        N={0:[([(48,47),(33,55),(18,52)],[(3.6,8,.4),(1.4,6,-.4),(3.0,9,.3),(2.2,7,.3)]),([(48,47),(32,57),(19,57)],[(3.7,8,.6),(1.9,4,-.4),(3.2,9,.5)]),([(48,47),(34,55),(17,45)],[(-2.6,8,.4),(2.0,8,-.4),(3.4,10,.3),(2.7,9,.3)])][w%3],1:([(50,46),(39,54),(24,53)],[(-2.7,8,.4),(1.8,6,-.4),(3.3,10,.3),(2.6,7,.3)]),2:([(47,47),(30,56),(17,55)],[(3.6,8,.4),(1.7,5,-.3),(3.1,9,.3)]),6:([(50,44),(37,50),(23,47)],[(3.7,8,.4),(2.0,8,-.4),(3.1,9,.3)])}[atk]
        arm(c,N[0],4.0,N[1],V,2.6,True,1.4)
    else:                                                                      # its hands go into the rock through tears of their own
        arm(c,[(48,47),(36,48),(28,56)],3.9,[(2.4,4,.3),(1.0,4,-.4)],V,2.5,True,1.3); yy,xx=np.mgrid[0:64,0:64]
        for x,y,r in((11,52,9),(28,59,8)):
            for a,h in((1.15,'0f4a1a'),(.95,'48b82c'),(.75,'e8ffb0'),(.58,'050609')):
                for v,u in zip(*np.nonzero((((xx-x)/(r*a))**2+((yy-y)/(3.2*a))**2<1)&((yy>=y)|(np.abs(xx-x)>r*.35)))): c.rgb[v,u]=(*ramp(h)[0],255)
            if x<20: c.rgb[y+4:,:x+8]=0
        for x,y in((4,47),(17,48),(22,54),(35,53)): c.claw(x,y,-1.6,4,.9,.2,'rift',.1)
    if atk==6:
        for x,y,a in((8,12,3.4),(6,34,3.1),(12,54,2.8),(26,58,2.4)): c.claw(x,y,a,4,1.1,.3,'rift',.1)
    return c.im()
def lump(f=0):
    """a round lump of hide, nearly all mouth, that drags itself along on one long arm: reach, take hold, pull, let go"""
    c=Clay(24,24); el,ha,bx=[((8,6),(3.5,14),1),((8,9),(3,19),0),((9,11),(5,20),-2),((10,5),(4,9),0)][f%4]; X=15.5+bx
    for x,y,a,l in((X+3,8,-.95,7),(X-1,7,-1.6,6)): c.claw(x,y,a,l,1.9,-.4,'void',.3)
    c.mass([[(X,14,6.4)],[(X+4,18,3),(X+6,21,1.2)]],'void',.14)
    m=c.fill([(X-6,13),(X-1,11),(X+4,13),(X+3,18),(X-1,20),(X-5,18)],'040508'); c.fill([(X-4,15),(X-1,13),(X+2,15),(X,18),(X-3,17)],'48b82c',m); c.fill([(X-2,15),(X,15),(X-1,16)],'e8ffb0',m)
    for x,l,b in((X-4,4.5,.5),(X+1.8,4,-.4)): c.claw(x,12,1.57+b*.4,l,1.3,b,'lite',.2)
    c.claw(X-1.5,20.3,-1.6,4,1.3,.3,'lite',.2)
    c.mass([[(X-2,10.5,2.8),(el[0],el[1],2.2)]],'void',.3); c.mass([[(el[0],el[1],2.2),(ha[0],ha[1],1.7)]],'void',.25)
    for a in((2.7,1.2) if f%4 in(1,2) else (3.4,2.0)): c.claw(ha[0],ha[1],a,min(4,(22.5-ha[1])/max(.3,math.sin(a)) if math.sin(a)>.3 else ha[0]-.8),1.3,.4,'lite',.2)
    return c.im()
def groundarm(f=0):
    """out of a small tear in the floor: 0 light only (the warning), 1 the nails, 2 the whole arm, 3 the fist shut"""
    c=Clay(24,40); yy,xx=np.mgrid[0:40,0:24]; r=[7,9,11,11][f]
    def pool(front):
        for a,h in((1.0,'0f4a1a'),(.86,'48b82c'),(.70,'e8ffb0'),(.54,'050609')):
            for v,u in zip(*np.nonzero((((xx-11.5)/(r*a))**2+((yy-36.5)/(3.0*a))**2<1)&((yy>=37) if front else (yy>=0)))): c.rgb[v,u]=(*ramp(h)[0],255)
    pool(0)
    if f==0:
        for x,y in((7,31),(12,28),(17,32)): c.claw(x,y+2,-1.57,5,1.0,.2,'rift',.1)
        return c.im()
    if f==1: c.mass([[(12,37,3.4),(12,33,3.0)]],'void'); hand(c,12,31,[(-2.8,8,-.5),(-.4,8,.5),(-2.0,10,-.3),(-1.2,10,.3)],3.0,'void',1.4)
    if f==2:
        c.mass([[(13.5,38,4.2),(10,28,3.9),(11,21,2.6),(12,17,2.3)]],'void',marks=[(9,28,1.4,3,1)]); c.mass([[(12,33,.7),(9.5,27,.7),(11.5,21,.7)]],'rift',.1,shade=0,keep=True)
        hand(c,12,16,[(-2.8,10,-.5),(-.4,10,.5),(-2.05,13,-.3),(-1.2,14,.3)],3.2,'void',1.5)
    if f==3:
        c.mass([[(13.5,38,4.2),(14,28,3.9),(12.5,21,2.6),(12,18,2.3)]],'void',marks=[(12.5,28,1.4,3,1)]); c.mass([[(13,33,.7),(14.5,27,.7),(13,21,.7)]],'rift',.1,shade=0,keep=True)
        for x,a,b in((8,-1.4,-1.3),(16,-1.8,1.3),(10.5,-1.3,-.9),(14,-1.8,.9)): c.mass([[(12,16,1.6),(x,12,1.6)]],'void',.05); c.claw(x,11.5,a,7,1.5,-b)
        c.mass([[(12,16,3.2)]],'void',.05)
    pool(1); return c.im()
A=grasper
FRAMES=[A(1,0),A(1,1),A(1,2),A(1,0,1),A(1,0,2),A(1,0,3),A(1,0,4),A(2,0),A(2,1),A(2,2),A(2,0,1),A(2,0,2),A(2,0,3),A(2,0,4),A(2,0,5),A(2,0,6)]
LUMPS=[lump(i) for i in range(4)]
ARMS=[groundarm(i) for i in range(4)]
