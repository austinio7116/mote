"""The Cinder Viper: a crowned serpent of the underworld with a burning hooked blade; its small winged serpents, the burning crescent and
the fire on the ground. FRAMES: first form winds 1-3, blade drawn back, the sweep, coiled, the rush; second form (its skin gone, burning
from inside) the same seven, then spitting fire, burnt out. Shaded solids (flesh.py), light from the upper left."""
from flesh import *
def lerp(a,b,t): return a+(b-a)*t
def viper(form=1,w=0,atk=0):
    c=Clay(80,76,8,6); f2=form==2; d=[0,1,-1][w%3] if not atk else 0; S,U,H=('scale','belly','skull') if not f2 else ('flay','flayb','bone')
    # the body: tail first, neck last (x,y,r)
    B=[[(60,35,.8),(61,43,2.2),(57,52,3.8),(47,57,5.0),(36,54,5.6),(34,46,5.8),(42,40,5.8),(47,32,5.4),(42,24,4.8)],
       [(50,46,.8),(57,41,2.2),(61,49,3.8),(53,57,5.0),(40,58,5.6),(31,51,5.8),(37,42,5.8),(48,36,5.4),(42,26,4.8)],
       [(59,26,.8),(54,34,2.2),(58,44,3.8),(52,54,4.8),(43,54,5.6),(38,46,5.8),(46,40,5.8),(43,31,5.4),(38,23,4.8)]][w%3]
    hx,hy=[(0,0),(1,3),(-3,-1)][w%3]
    if atk==1: B=[(60,41,.8),(61,48,2.2),(54,55,3.8),(43,56,5.0),(33,53,5.6),(36,46,5.8),(46,42,5.8),(50,33,5.4),(46,25,4.8)]; hx,hy=5,0
    if atk==2: B=[(54,27,.8),(55,36,2.2),(55,46,3.8),(49,53,4.8),(42,51,5.4),(42,43,5.8),(45,37,5.6),(41,32,5.2),(36,31,4.8)]; hx,hy=-5,9
    if atk==3: B=[(47,30,.8),(56,35,2.4),(60,45,4.2),(53,56,5.4),(38,58,5.8),(25,55,5.6),(28,47,5.4),(41,46,5.8),(45,40,5.2),(41,34,4.8)]; hx,hy=0,11
    if atk==4: B=[(58,51,.8),(55,43,2.2),(50,45,3.6),(47,53,4.8),(39,53,5.4),(37,44,5.6),(39,36,5.4),(36,31,5.0),(32,29,4.8)]; hx,hy=-9,7
    if atk==5: B=[(58,36,.8),(59,43,2.2),(55,52,3.8),(46,56,5.0),(36,53,5.6),(34,46,5.8),(43,41,5.8),(50,33,5.4),(46,25,4.8)]; hx,hy=4,1
    if atk==6: B=[(47,47,.8),(56,49,2.2),(60,55,3.6),(51,59,3.6),(38,58,4.4),(27,56,4.8),(31,49,4.8),(41,46,4.8),(43,40,4.6),(39,36,4.4)]; hx,hy=-1,14
    q=curve(B,16); n=len(q)
    # arm that holds the blade: behind the body
    sx,sy=B[-1][0]+3,B[-1][1]+4
    E,G,K={0:[((56,28),(55,18),[(55,17),(58,8),(53,2.5),(44,2.5),(37,6)]),((58,32),(59,22),[(59,21),(62,12),(58,6),(49,4),(41,6)]),((53,26),(50,16),[(50,15),(51,6),(45,1),(36,2),(30,6)])][w%3],1:((60,26),(57,15),[(57,14),(57,7),(50,3.5),(41,4),(35,9)]),2:((28,40),(18,44),[(18,45),(10,43),(5,48),(6,55),(13,60)]),
      3:((57,36),(57,26),[(57,25),(59,16),(54,10),(46,9),(40,12)]),4:((45,23),(51,18),[(51,17),(56,13),(57,7),(53,2),(45,4)]),5:((59,29),(58,19),[(58,18),(60,9),(55,3),(46,3),(39,6)]),6:((24,47),(17,54),[(17,55),(11,51),(5,53),(3,58),(7,61)])}[atk]
    def blade():
        """a broad hook of glowing iron: dark spine, white edge on the inner side, flame running off its back"""
        m=curve([(x,y,1) for x,y in K],14); N=len(m)
        if atk!=6:
            for i in range(3,N-6,7):                                          # flames stream off the outer side
                x,y,_=m[i]; u=m[i+2]; a=math.atan2(u[1]-y,u[0]-x); s=1 if (K[2][0]-K[0][0])*(K[4][1]-K[0][1])-(K[2][1]-K[0][1])*(K[4][0]-K[0][0])>0 else -1
                l=min(6,max(2,y-1)) if math.sin(a-s*1.0)<0 else 6; c.claw(x,y,a-s*2.2,l,2.0,.5*s,'flame',-.3)
        c.horn([(x,y) for x,y in K],3.0,'flame',-.25,1); c.horn([(x+.9,y+.9) for x,y in K],1.5,'flame',.35,0)
        g=K[0]; a=math.atan2(G[1]-g[1]+.01,G[0]-g[0]); c.mass([[(G[0]+math.cos(a)*3,G[1]+math.sin(a)*3,1.2),(g[0],g[1],1.3)]],'iron',shade=1)
        c.claw(g[0],g[1],a+1.7,4,1.2,.4,'iron'); c.claw(g[0],g[1],a-1.7,4,1.2,-.4,'iron')
    def bladearm(front=0):
        col=S if front else ('scale' if not f2 else 'flay')
        c.mass([[(sx,sy,3.6),(lerp(sx,E[0],.5),lerp(sy,E[1],.5),3.0),(*E,2.3)]],col); c.mass([[(*E,2.4),(lerp(E[0],G[0],.4),lerp(E[1],G[1],.4),2.8),(*G,1.8)]],col); blade()
        a=math.atan2(G[1]-E[1],G[0]-E[0]); c.mass([[(G[0],G[1],2.5)]],col,.08,shade=1)
        for k in(-1.1,-.2,.8): c.claw(G[0]+math.cos(a+k)*1.6,G[1]+math.sin(a+k)*1.6,a+k+1.4,3.2,1.0,.6)
    if atk not in(2,6): bladearm()
    # spurs along the outside of every bend, then the coils, tail to neck; each length lies over the one before
    def side(i):
        u=q[min(n-1,i+2)]; v=q[max(0,i-2)]; a=math.atan2(u[1]-v[1],u[0]-v[0]); return a
    seg=8
    for k in range(0,n-1,seg):
        p=q[k:k+seg+2]
        for i in(k+1,k+5):
            da=(side(min(n-1,i+5))-side(max(0,i-5))+math.pi)%(2*math.pi)-math.pi
            if i<n-6 and q[i][2]>1.8 and da<.45: x,y,r=q[i]; a=side(i)+1.57; c.claw(x+math.cos(a)*r*.7,y+math.sin(a)*r*.7,a+.5,r*1.15,r*.36,-.4,H,-.1)
        c.mass([p],S,.03,shade=1)
        for i in range(k,min(k+seg,n-3),3):                                    # belly plates on the inner side, each with its lit rim
            x,y,r=q[i]; 
            if r<2.4: continue
            a=side(i)-1.57; bx,by=x+math.cos(a)*r*.52,y+math.sin(a)*r*.52; t=side(i)
            c.mass([[(bx-math.cos(a)*r*.28,by-math.sin(a)*r*.28,r*.27),(bx+math.cos(a)*r*.22,by+math.sin(a)*r*.22,r*.27)]],U,.08,shade=1,keep=True)
        i=min(k+4,n-1); x,y,r=q[i]
        if r>3 and k<n-seg:                                                    # scales: one lit cluster and one dark on the back
            a=side(i)+1.57; c.mass([[(x+math.cos(a)*r*.35,y+math.sin(a)*r*.35,1.1)]],S,.32 if not f2 else .2,shade=0); 
            if f2 and k%16==0: c.horn([(x+math.cos(a)*r*.1,y+math.sin(a)*r*.1),(x+math.cos(a)*r*.6+1,y+math.sin(a)*r*.6)],1.2,'flame',.1,0)
    P=lambda L:[(x+hx,y+hy,*k) for x,y,*k in L]
    # ribs of the hood behind the head
    for x,y,a,l in((44,20,-.35,9),(44,17,-.75,10),(42,13.5,-1.05,10)): c.claw(x+hx,y+hy,a,min(l,(61.5-x-hx)/max(.3,math.cos(a))),2.2,-.35,S,.0)
    # the free arm: long, thin, open claws
    A={0:[([(38,30),(24,34),(16,43)],[(2.9,7,.4),(.9,7,-.4),(2.3,9,.4),(1.6,9,.2)]),([(38,33),(26,40),(20,51)],[(2.7,6,.5),(.7,6,-.5),(2.1,7,.5),(1.4,7,.4)]),([(35,29),(23,32),(14,37)],[(3.3,6,.4),(1.3,7,-.4),(2.7,9,.4),(2.0,9,.2)])][w%3],1:([(44,31),(30,36),(18,33)],[(3.4,7,.4),(1.6,6,-.4),(2.8,9,.4),(2.2,8,.2)]),2:([(38,37),(46,47),(52,44)],[(-.6,5,.4),(.9,5,.4),(.1,6,.3)]),
       3:([(38,42),(22,42),(13,49)],[(2.9,6,.4),(.9,5,-.4),(2.3,7,.4),(1.6,7,.2)]),4:([(33,36),(24,45),(14,46)],[(3.3,7,.4),(1.4,6,-.4),(2.8,9,.4),(2.1,8,.2)]),5:([(42,31),(30,40),(20,46)],[(3.2,7,.4),(1.2,6,-.4),(2.6,8,.4),(1.9,8,.2)]),
       6:([(41,44),(48,52),(44,60)],[(2.9,5,.4),(3.3,4,.2)])}[atk]
    (ax,ay),(ex,ey),(ux,uy)=A[0]
    c.mass([[(ax,ay,3.6),(lerp(ax,ex,.5),lerp(ay,ey,.5),3.0),(ex,ey,2.2)]],S,.04); c.claw(ex,ey,math.atan2(ey-uy,ex-ux)+.3,4,1.4,.3,H); c.mass([[(ex,ey,2.3),(lerp(ex,ux,.4),lerp(ey,uy,.4),2.7),(ux,uy,1.6)]],S,.06); hand(c,ux,uy,A[1],2.3,S,1.25)
    if f2: 
        for i in range(3): c.mass([[(lerp(ax,ex,.3+i*.2),lerp(ay,ey,.3+i*.2)-1,.8),(lerp(ax,ex,.4+i*.2),lerp(ay,ey,.4+i*.2)+1,.8)]],'flayb',.1,shade=0,keep=True)
    # the head: long wedge, crown of horns grown from it, fangs like sickles
    j={0:3,1:0,2:7,3:1,4:7,5:9,6:5}[atk]; J=lambda x,y:(x+hx+j*.10*(36-x)/10,y+hy+j*(36-x)/22)
    c.mass([[(*J(38,25),3.8),(*J(31,28.5),3.1),(*J(23,29.5),2.4),(*J(16.5,29),1.5)]],S if not f2 else 'flayb',-.02,shade=2); c.claw(*J(24,31),2.2,4,1.3,.4,H); c.claw(*J(31,31),1.9,4,1.3,.4,H)
    m=c.fill([(36+hx,21+hy),(16+hx,24+hy),J(17.5,28),J(26,28),J(35,25)],'0c0508')
    c.fill([(35+hx,22+hy),(25+hx,24+hy),J(25,27.5),J(34,25)],'6a120a',m); c.fill([(34+hx,22.5+hy),(28+hx,24+hy),J(28,26.5),J(33,25)],'dc4a0a',m)
    if atk in(4,5) or f2: c.fill([(33+hx,23+hy),(30+hx,24+hy),J(30,26),J(33,25)],'ffc244',m)
    if j>3 and atk!=5:                                                         # the split tongue
        x,y=J(27,26.5); c.horn([(x,y),(x-7,y+1),(x-11,y-.5)],1.1,'gum',.2,0); c.horn([(x-7,y+1),(x-10,y+3)],.8,'gum',.1,0)
    for x,l,r,b in((18.5,4.5,.95,.4),(23.5,2.5,.7,-.2),(28,3.5,.85,.3)): X,Y=J(x,28.3); c.claw(X,Y,-1.7,l,r,b)
    c.mass([P([(39,20,6.2),(34,17,5.6),(27,18.5,4.2),(20,21,3.0),(15.5,22.3,2.0)])],S if not f2 else 'flayb',.05,marks=P([(33,12.8,3.5,1.3,1),(23,17,3,1.1,1),(39,17,2,2.5,-1),(28,21.5,3,1.1,-1)]))
    c.mass([P([(23,17.8,1.4),(29,15.4,1.9),(35,14.8,2.1)])],S if not f2 else 'flayb',.24,shade=2)
    c.fill(P([(26,18.5),(30,16.8),(34,17.5),(31,20),(27,20)]),'0c0508'); c.fill(P([(14.5,21.5),(16.5,21),(16.5,22.5)]),'0c0508')
    for x,y,h in((28,19,'ff861c'),(29,18,'ffc244'),(30,18,'fff2b0'),(31,18,'ffc244'),(32,18,'dc4a0a'),(29,19,'dc4a0a')): c.fill(P([(x,y)])*2,h)
    c.fill(P([(30,18),(30,19)]),'2a0604')                                       # the slit
    for x,y,A_,l,r,b in((16.5,23.5,1.65,4,.9,.4),(20.5,24,1.8,8.5,1.5,.6),(25,24.3,1.6,3,.75,-.2),(29.5,24.3,1.75,5,1.0,.5)): c.claw(x+hx,y+hy,A_,l,r,b)
    for x,y,a,l,r,b in((41,15,-.55,9,2.0,-.5),(38,13.5,-.95,11,2.4,-.5),(34,12.2,-1.35,12,2.5,-.4),(30,12.8,-1.75,8,2.0,-.3),(26.5,14.5,-2.05,5,1.5,-.3)): c.claw(x+hx,y+hy,a,min(l,(y+hy-1.6)/max(.2,-math.sin(a))),r,b,H,.0)
    if f2:                                                                     # no skin left: teeth bared to the hinge, fire behind the cheek
        c.horn(P([(36,19),(38,22),(36.5,25)]),1.4,'flame',.1,1); c.horn(P([(22,19.5),(25,21)]),.8,'flame',.1,0)
    if atk in(2,6): bladearm(1)
    if atk==5:                                                                 # fire on its way out
        for x,y,a,l,r in((21,30,2.95,17,3.4),(20,32,2.6,12,2.2),(21,28,3.35,12,2.0)): c.claw(x+hx,y+hy+1,a,l,r,.5 if a<3 else -.4,'flame',-.2)
        c.claw(21+hx,31+hy,2.95,11,1.6,.4,'flame',.3,)
    return c.fit()
def snake(f=0):
    """a small burning serpent on two pale wings, four beats: thick S of a body, big jaws; it flies to the left"""
    c=Clay(24,24); u=[0,5,10,5][f%4]; t=[0,1,2,1][f%4]
    c.web((14,12),[(12.5,1.2+u),(19.5,1.2+u*1.2),(22.6,8+u*1.1)],'lite',-1,clean=1)
    c.mass([[(22,17+t,.6),(19,21-t,1.7),(13.5,20.5,2.5),(12.5,16,2.9),(15.5,12,2.8),(11,10,2.8)]],'flay',.15)
    c.mass([[(9,14,1.9),(5.5,15.5,1.3),(2.6,15,.8)]],'flay',.05); c.fill([(10,11),(3,12),(4,14),(9,14)],'0c0508')
    c.mass([[(11,8.6,3.5),(7,9.4,2.6),(3.2,10.8,1.4)]],'flay',.3)
    c.fill([(5.5,9.6),(7.5,8.4),(11,6.4),(11,8.6),(8,10)],'0c0508'); c.fill([(8,9)]*2,'fff2b0'); c.fill([(9,8)]*2,'ff861c'); c.mass([[(6,7.6,.8),(11,4.8,1.2)]],'flay',.4,shade=0)
    c.claw(3.8,11.6,1.9,4.6,1.1,.6,'lite',.3); c.claw(7.6,11.8,1.6,2.6,.8,.2,'lite',.2)
    for x,y,a,l in((13,6.4,-.7,6),(10.5,5.4,-1.2,4.5)): c.claw(x,y,a,l,1.6,-.4,'lite',0)
    return c.im()
def crescent(f=0):
    """the sweep lets go of the blade's fire: a sickle that flies low, bend first (left)"""
    c=Clay(24,16); k=f%2
    for x,y,a,l,r in((9,3,-.15+k*.2,12,1.9),(9,8,.1-k*.15,13-k*2,2.2),(9,12.5,.2-k*.2,11,1.8)): c.claw(x,y,a,l,r,.4*(1 if k else -1),'flame',-.35)
    c.mass([[(9.5,1.6,.8),(5,4,2.0),(3.6,8,2.5),(5,12,2.0),(9.5,14.4,.8)]],'flame',-.12,shade=0); c.mass([[(6.5,3.6,.7),(4,7,1.1),(4,9.5,1.1),(6.5,12.6,.7)]],'flame',.45,shade=0); return c.im()
def flame(f=0):
    """fire left on the ground: 0 embers that are about to flare (the warning), 1-3 the fire"""
    c=Clay(16,24)
    if f==0:
        c.mass([[(4,22.5,1.5),(8,22,1.8),(12,22.5,1.5)]],'flame',-.35,shade=0); 
        for x,y,l in((5,21,3),(10.5,20.5,4)): c.claw(x,y,-1.5,l,.9,.3,'flame',0)
        return c.im()
    T=[((4,-1.75,11),(8,-1.45,18),(12,-1.4,12)),((4,-1.5,14),(8,-1.7,15),(12,-1.6,9)),((4,-1.8,8),(8,-1.35,20),(12,-1.7,14))][f-1]; b=[.5,-.5,.35][f-1]
    for i in(0,2,1): x,a,l=T[i]; c.claw(x,22,a,l,3.0 if i!=1 else 3.6,b*(1 if i else -1),'flame',-.32,)
    for x,a,l in T: c.claw(x,22.5,a,l*.55,1.7,b,'flame',.0)
    c.claw(8,23,-1.5,T[1][2]*.35,1.3,b,'flame',.4); c.mass([[(2.5,23,1.2),(8,22.6,1.4),(13.5,23,1.2)]],'flame',-.1,shade=0); return c.im()
L=viper
FRAMES=[L(1,0),L(1,1),L(1,2),L(1,0,1),L(1,0,2),L(1,0,3),L(1,0,4),L(2,0),L(2,1),L(2,2),L(2,0,1),L(2,0,2),L(2,0,3),L(2,0,4),L(2,0,5),L(2,0,6)]
SNAKES=[snake(i) for i in range(4)]
CRESCENT=[crescent(0),crescent(1)]
FLAMES=[flame(i) for i in range(4)]
