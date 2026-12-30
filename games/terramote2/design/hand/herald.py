"""The Bone Herald: a horned dragon skull on a spine, carried by torn wings, and the burning skulls it spits. FRAMES: first form beats
its wings 1-3, head drawn back, dive, jaw in the ground, scream; second form the same seven, then spitting, falling to pieces.
Shaded solids (flesh.py), light from the upper left."""
from flesh import *
def lerp(a,b,t): return a+(b-a)*t
def herald(form=1,w=0,atk=0):
    c=Clay(80,72,8,4); f2=form==2
    # wings: up, level, down; torn skin between long finger bones
    T=[[(48,1),(57,1),(62,8),(60,20)],[(61,9),(62,21),(60,32),(53,38)],[(60,27),(61,40),(55,51),(46,53)]][w%3]
    F=[[(27,1),(17,1),(8,5),(8,16)],[(11,4),(2,10),(1,20),(7,28)],[(6,25),(4,35),(7,45),(15,48)]][w%3]
    sp=[[(42,32),(50,36),(54,44),(52,52),(45,57),(37,60)],[(42,30),(50,33),(53,41),(48,49),(39,53),(30,55)],[(42,28),(51,30),(55,37),(51,45),(42,47),(33,44)]][w%3]; hx,hy,j=0,[2,0,-2][w%3],[3,5,7][w%3]
    if atk==1: T=[(50,1),(60,3),(62,15),(57,26)]; F=[(24,1),(13,1),(6,8),(7,18)]; hx,hy,j=5,-1,7; sp=[(47,28),(55,32),(56,41),(50,49),(42,54),(35,59)]
    if atk==2: T=[(60,2),(62,10),(61,19),(56,26)]; F=[(36,1),(27,1),(20,5),(18,12)]; hx,hy,j=-3,10,2; sp=[(39,37),(46,31),(51,33),(53,41),(53,50),(55,58)]
    if atk==3: T=[(60,6),(62,17),(61,29),(55,37)]; F=[(16,8),(7,11),(4,20),(7,29)]; hx,hy,j=-2,17,0; sp=[(40,43),(49,38),(53,31),(54,22),(49,15),(42,12)]
    if atk==4: T=[(51,1),(61,4),(62,17),(57,29)]; F=[(13,1),(3,4),(1,15),(5,25)]; hx,hy,j=4,0,10
    if atk==5: T=[(56,3),(62,13),(61,25),(54,35)]; F=[(12,2),(3,7),(1,17),(6,26)]; hx,hy,j=-2,1,9
    if atk==6: T=[(60,30),(62,40),(57,50),(49,50)]; F=[(7,26),(1,34),(3,44),(11,47)]; hx,hy,j=-2,4,11; sp=[(41,34),(48,39),(47,47),(53,52),(58,56),(61,61)]
    wy=max(0,hy)*.6
    c.web((25+hx*.5,24+wy),F,'wingf',clean=1); 
    if atk or w%3!=2: c.web((41+hx*.5,23+wy),T,'wing',clean=1)
    # the spine: bones like beads, each with its two horns, shrinking to a barb
    q=curve([(x,y,1) for x,y in sp],30); o=[q[0]]; r=4.3
    for p in q:
        if math.hypot(p[0]-o[-1][0],p[1]-o[-1][1])>=max(3.2,r*1.3): o.append(p); r*=.92
    n=len(o); 
    for i in range(n-1,-1,-1):
        x,y,_=o[i]; u=o[min(n-1,i+1)]; v=o[max(0,i-1)]; a=math.atan2(u[1]-v[1],u[0]-v[0]); r=lerp(4.0,1.5,i/n)
        if atk==6 and i>n//2: x+=(i%3-1)*2; y+=(i%2)*2-1                       # the string of bones comes apart
        if i==n-1: c.claw(x,y,a,min(7,max(3,62-x if math.cos(a)>.5 else 7)),2.0,.4,'skull'); continue
        if i<n-2:
            c.claw(x+math.cos(a-1.5)*r*.5,y+math.sin(a-1.5)*r*.5,a-1.05,r*2.2,r*.5,-.5,'skull',-.1)                 # one spur on the back
            if i<4: c.claw(x+math.cos(a+1.5)*r*.5,y+math.sin(a+1.5)*r*.5,a+1.1,r*(2.9-i*.35),r*.45,.7,'skullf',-.05)       # ribs only at the top
        if f2 and i%2==0 and i<n-2: c.mass([[(x,y,r*.75)]],'hot',.15,shade=0)
        c.mass([[(x,y,r)]],'skull' if i<n*.7 else 'skullf',.02,shade=1)
    if not atk and w%3==2: c.web((41,22),T,'wing',clean=1)                       # the down stroke passes in front of the spine
    P=lambda L:[(x+hx,y+hy,*k) for x,y,*k in L]
    # far horn, hinge of the jaw, lower jaw: hangs by j
    c.horn(P([(27,15),(25,9.5),(27.5,4.5),(32,3.5)]),2.4,'skullf')
    J=lambda x,y:(x+hx+j*.12*(30-x)/10,y+hy+j*(34-x)/26)
    c.mass([[(*J(34,29),3.4),(*J(28,33),3.2),(*J(18,35),2.7),(*J(9,34.5),2.0)]],'skullf',.18,marks=[(*J(24,34),4,1.2,1)])
    c.claw(*J(11,36),2.3,min(6,60-J(11,36)[1]),1.7,.4,'skullf',.1); c.claw(*J(20,37),2.0,min(5,60-J(20,37)[1]),1.4,.3,'skullf',.1)
    # the throat between them
    m=c.fill([(31+hx,24+hy),(12+hx,27+hy),J(10,33),J(22,33),J(30,30)],'0a070e')
    if f2 or atk==4 or atk==5:
        k=j*.5; c.fill([(29+hx,26+hy),(17+hx,28+hy),J(17,31),J(28,30)],'5a1408',m); c.fill([(28+hx,26+hy),(20+hx,28+hy),J(21,30.5),J(27,30)],'c03a08',m)
        if f2: c.fill([(27+hx,27+hy),(23+hx,28+hy),J(23,29.5),J(26,29.5)],'ff9a28',m)
    for x,l,r,b in((9.5,3,.7,.2),(14.5,8.5,1.4,.75),(19.5,3,.7,-.4),(24.5,5.5,1.05,.7),(28.5,2.5,.7,.3)): X,Y=J(x,33.5); c.claw(X,Y,-1.57-b*.45,l,r,-b,'bone')
    # the skull: long snout, deep holes, a crest of plates
    c.mass([P([(35,20,6.8),(28,19,6.6),(21,21.5,4.6),(13,24,3.4),(6.5,25.5,2.5)]),P([(34,25,5),(38,27,3.4)]),P([(27,24,3.4),(18,26,2.4)])],'skull',.02,
        marks=P([(30,13.5,4,1.5,1),(20,18.5,4,1.2,1),(24,24.5,4,1.2,-1),(38,17,2,3,-1),(15,24.5,3,1,-1)]))
    c.mass([P([(20,19.4,1.8),(26,15.6,2.3),(32,15.4,2.3)])],'skull',.2,shade=2)                      # the brow
    e=c.fill(P([(23,21),(27,18),(33,18),(34,22),(29,25),(25,24)]),'09060c')
    c.fill(P([(6,24),(9,23),(10,25),(7,26)]),'0c0810'); c.fill(P([(36,23),(39,22),(39,26),(37,27)]),'120c14')
    for x,y,h in((27,21,'ff9a28'),(28,21,'ffe080'),(29,20,'ffe080'),(28,22,'e85008'),(29,21,'ff9a28'),(30,20,'e85008'),(30,21,'a02c08')): c.fill(P([(x,y)])*2,h)
    if f2: c.fill(P([(26,22),(30,23),(32,20),(31,19),(29,22)]),'a02c08',e)
    # upper teeth, the two fangs largest
    for x,y,l,r,b in((27,28,3,.8,-.4),(22.3,28.3,7,1.25,.75),(18.3,28,2.5,.7,-.3),(12.4,27.6,10,1.7,.8),(8,26.8,3.5,.85,.5)): c.claw(x+hx,y+hy,1.57+b*.4,l if atk!=3 else min(l,61-y-hy),r,b,'bone')
    # horns: the great near one swept back, a row of small ones over the brow
    c.horn(P([(36,15),(42,9),(49,8),(55,12)]) if atk!=3 else P([(36,15),(41,8),(47,6),(53,8)]),3.6,'skull'); c.claw(38+hx,25+hy,.35,8,2.2,-.5,'skull')
    for x,y,a,l in((22,16.5,-2.0,4),(27,13.6,-1.8,5),(32,13.2,-1.5,5)): c.claw(x+hx,y+hy,a,l,1.4,-.3,'skull')
    if f2:                                                                     # split: fire through the crack and out behind the crest
        for a in(((33,14),(32,17)),((35,18),(37,20)),((22,19),(19,22)),((19,22),(17,22))): c.mass([P([(*a[0],.7),(*a[1],.7)])],'hot',.35,shade=0,keep=True)
        for x,y,l,k in((36,13,9,-1.25),(40,15,7,-.8),(30,12,7,-1.6)):
            if atk!=6: c.claw(x+hx,y+hy,k,min(l,y+hy-1),2.0,-.5,'hot',-.15)
    if atk==3:                                                                 # clods where the jaw went in
        mound(c,1,38,63)
        for x,y,a in((3,52,-2.2),(17,51,-1.8),(33,54,-1.0)): c.claw(x,y,a,3,1.2,.2,'dirt')
    if atk==6:
        for x,y,a in((44,4,.4),(9,16,2.2),(20,6,-1.0),(56,24,.2)): c.claw(x,y,a,4,1.2,.4,'skull')
    return c.fit()
def skull_fly(f=0):
    """a horned skull with fire for a neck (it flies to the left): big dark eye, few teeth; the jaw snaps, the flames beat"""
    c=Clay(24,24); k=[0,1,2,1][f%4]; j=[0,2,4,2][f%4]
    for x,y,a,l,r in((13,7,-.6-k*.12,11,3.6),(13,11,0+k*.14,10.5,4.0),(12,15,.5-k*.1,10,3.2)): c.claw(x,y,a,l,r,(.6 if f%2 else -.6),'flame',-.2)
    for x,y,a,l,r in((13,9,-.4+k*.1,7,2.2),(13,13,.2,7,2.2)): c.claw(x,y,a,l,r,.4,'flame',.35)
    c.mass([[(13,14+j*.6,2.3),(8,16.5+j,1.9),(4.5,16.3+j,1.2)]],'lite',-.1)
    c.fill([(12,13),(3.5,14),(4.5,15+j),(11,15+j)],'2a0806'); c.fill([(11,14),(7,14),(7.5,14+j),(10,14+j)],'ff861c')
    c.mass([[(12,9.3,5.2),(8,11,3.8),(4.2,12.8,2.0)]],'lite',.10)
    c.fill([(6.5,11),(8,9.5),(12.5,6.8),(13,9),(10.5,11.5)],'08050a'); c.fill([(9,10),(10,9.6)],'ff5a10'); c.fill([(10,9)]*2,'ffe080'); c.fill([(3,12),(4,11),(4.6,12)],'08050a'); c.mass([[(6.5,9.2,.8),(12,6,1.3)]],'lite',.35,shade=0)
    c.claw(4.8,14,1.9,4.2,1.1,.6,'lite',.3); c.claw(9.3,14,1.6,2.4,.8,.2,'lite',.2)
    c.horn([(14,5),(17,2.5),(20.5,3)],2.0,'lite',0); c.horn([(9.5,5.6),(8.5,3.2),(9.5,1.4)],1.5,'lite',0)
    return c.im()
A=herald
FRAMES=[A(1,0),A(1,1),A(1,2),A(1,0,1),A(1,0,2),A(1,0,3),A(1,0,4),A(2,0),A(2,1),A(2,2),A(2,0,1),A(2,0,2),A(2,0,3),A(2,0,4),A(2,0,5),A(2,0,6)]
SKULLS=[skull_fly(i) for i in range(4)]
