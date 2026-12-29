from horde import *
def crew(c,s=1.,arm=1,hat=None):                          # a brute leaning out, waist up
    x,y,z=c; P=[('hide',melt(1*s,ell((x,y,z),(3.6*s,3.2*s,3*s)),ell((x,y+3.8*s,z+1.4*s),(2.7*s,2.4*s,2.6*s)))),('iron',box((x,y+2*s,z+3.2*s),(2.7*s,1.1*s,1.7*s),.4))]
    for q in (-1,1): P+=[('glow',ell((x+q*1.15*s,y+4.3*s,z+3.6*s),(.8*s,.55*s,.6*s)))]+horn([(x+q*2*s,y+2*s,z+4.6*s),(x+q*2.5*s,y+4*s,z+5*s)],.8*s,'bone',.2)
    P+=[('hide',cap((x+arm*3*s,y+1*s,z),(x+arm*6*s,y+5*s,z+1.5*s),1.4*s)),('hide',cap((x-arm*3*s,y+1*s,z),(x-arm*4.4*s,y-2.4*s,z+3*s),1.4*s))]
    if hat: P+=[(hat,cut(ell((x,y+4.6*s,z+1*s),(3.2*s,2.8*s,3*s)),box((x,y+2.4*s,z+1.4*s),(5*s,2*s,5*s),.1)))]+horn([(x,y+7*s,z),(x,y+10*s,z)],1*s,'steel')
    return P
def claw(c,s,d,mats=('iron','haz','steel'),spread=1.):     # three great fingers reaching along d
    c=V(*c); d=V(*d); d/=np.sqrt(d@d); u=np.cross(d,V(1,0,.2)); u/=np.sqrt(u@u); w=np.cross(d,u); P=[(mats[0],ell(c,3.6*s)),('brass',tor(c+d*1.6*s,3.4*s,.8*s,(90,0,0)))]
    for a in (0,2.2,4.1):
        o=u*math.cos(a)+w*math.sin(a); p0=c+o*2.4*s; p1=c+o*6.6*s*spread+d*4*s; p2=c+o*5.8*s*spread+d*9.4*s; p3=c+o*2*s*spread+d*13.4*s
        P+=[(mats[1],cap(p0,p1,1.9*s,2.1*s)),('brass',ell(p1,2.2*s)),(mats[2],melt(.5,cap(p1,p2,1.9*s,1.6*s),cap(p2,p3,1.6*s,.3)))]
    return P
def stack(a,b,r,fire=True):
    a=V(*a); b=V(*b); d=(b-a)/np.sqrt((b-a)@(b-a)); P=[('dark',cyl(a,b,r,.4)),('rust',cyl(a+(b-a)*.42,a+(b-a)*.42+d*r*1.3,r*1.25,.3)),('iron',cyl(b-d*r*.9,b+d*r*.9,r*1.32,.3,r*.8))]
    return P+([('glow',ell(b+d*r*.1,r*.85))] if fire else [('dark',ell(b,r*.8))])
def flag(p,h,w,mat='red',s=1):                            # a ragged banner with a row of fangs
    x,y,z=p; f=box((x+s*(w/2+.4),y+h-w*.42,z),(w/2,w*.4,.5),.2,(0,0,-5*s))
    for i in range(4): f=cut(f,cap((x+s*(w+.8),y+h-w*.8+i*w*.24,z),(x+s*(w*.78),y+h-w*.76+i*w*.24,z),.9,.1))
    P=[('wood',cap((x,y,z),(x,y+h+2,z),.9)),(mat,f)]+horn([(x,y+h+1,z),(x,y+h+5,z)],1.2,'steel')
    for i in range(3): P+=horn([(x+s*(2.4+i*w*.24),y+h-w*.28,z+.5),(x+s*(2.6+i*w*.24),y+h-w*.62,z+.8)],1,'bone',.2)
    return P
def dread(t=0.):                                           # a walking boiler with a face; about 40 tall
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)
    for q in (-1,1):
        l=max(0,s*q)*2.6; A('dark',cap((q*7,15,0),(q*9.4,9+l,2),3.2)); A('steel',cap((q*5.4,14,3),(q*7,6+l,5),1.1)); A('brass',cyl((q*5.6,9+l,1.6),(q*12.6,9+l,1.6),1.9))
        P.extend(plate((q*9.4,7.4+l,5),(3.6,3.8,.8),(-16,q*10,q*5),'red' if q<0 else 'haz',None)); A('iron',box((q*9.8,2+l,2.6),(5,2,6.6),.9)); A('rust',box((q*9.8,3.8+l,1),(3.6,1,3.6),.4))
        for i in (-1,1): P.extend(horn([(q*9.8+i*3,2+l,8),(q*9.8+i*3.2,.8+l,11.6)],1.6,'steel',.4))
    LEG[0]=len(P); A('dark',box((0,16,0),(8,3,7),1)); A('iron',box((0,28,0),(11.6,11.4,9.6),2.4))
    # crooked sheets all over it
    P.extend(plate((-6.4,33.4,9.6),(5.6,6,.8),(-4,-6,5),'red',n=3)); P.extend(plate((6.6,34,9.6),(5.4,5.2,.8),(-4,7,-7),'rust',n=2)); P.extend(plate((-11.8,27,1),(.8,9,7.4),(0,0,-3),'rust',None)); P.extend(plate((11.8,28,1),(.8,8.6,7),(0,0,4),'red',None))
    A('check',box((0,39.4,0),(11,1.5,9.4),.4,(0,0,-2))); P.extend(plate((1,41.6,0),(8.6,1.2,7.6),(0,0,3),'iron',None)); P.extend(rivets(box((0,28,0),(12.8,11.4,9.6),2.4),[((0,y,z),(q,0,0)) for q in (-1,1) for y in (22,33) for z in (-4,5)],.9,'brass'))
    # visor with a pair of eyes behind bars
    A('dark',box((0,33,9.8),(7.4,2.3,1.6),.6,(0,0,-2))); [A('glow',ell((q*3.4,33,11),(1.9,1.2,1.1))) for q in (-1,1)]; P.extend(plate((0,36.4,10.8),(8.4,1.5,1.7),(18,0,-3),'iron','brass',.7,n=4)); A('iron',box((0,33,11.4),(.9,2.6,.7),.3)); [A('iron',box((q*7.6,32,10.6),(1,3,1),.4)) for q in (-1,1)]
    # jaw bolted across the belly
    A('dark',box((0,26,9.6),(8.4,3.2,1.8),1)); A('glow',box((0,26,9.4),(7,1.6,1.7),.8)); n=len(P); jw=box((0,20.6,10.6),(10.6,3.6,3.6),1); A('red',jw); P.extend(plate((-4.6,20.2,14.2),(3.6,2.6,.6),(0,0,-6),'iron','brass',.7)); P.extend(rivets(jw,[((0,20.6,10),(x,0,20)) for x in (3,8,13)],.9,'brass'))
    for i,x in enumerate((-8.4,-5,-1.6,1.8,5.2,8.6)): P.extend(horn([(x,23.4,13),(x*1.01,27+(i*7%3)*.8,13.4)],1.7,'bone'))
    P[n:]=[(m,(lambda f:lambda p:f(p+V(0,1.3-1.7*math.cos(t*4*math.pi),0)))(f)) for m,f in P[n:]]      # it champs
    for i,x in enumerate((-6.4,-3,.4,3.8,7)): P.extend(horn([(x,29.4,10.8),(x,26.4-(i%2),12)],1.5,'steel'))
    for q in (-1,1): A('brass',cyl((q*9.8,21,10.4),(q*12.8,21,10.4),2.4)); P.extend(horn([(q*10.4,20,14),(q*14.6,22,17),(q*15.4,27.6,17)],2.2,'bone',.3))
    P.extend(stack((-6,36,-8),(-8.4,52,-10),2)); P.extend(stack((-1,36,-8.6),(-1.6,56,-11),2.1)); P.extend(stack((6,36,-8),(9,49,-10),2.3)); A('rust',cyl((-10,28,-11),(10,28,-11),4,1))
    for q in (-1,1): P.extend(horn([(q*8,42,3),(q*11.6,46,4),(q*12,51,5)],2,'bone',.3))
    # arms
    for q in (-1,1): A('dark',ell((q*14,32,1),4.8)); A('red' if q>0 else 'iron',cut(ell((q*15.6,33.6,1),(6,5.6,6.4)),box((q*14,27.8,1),(9,4,9),.3))); P.extend(horn([(q*17,38,1),(q*19.4,43,1)],1.7,'steel')); P.extend(plate((q*16.4,35.4,6),(4.4,4,.8),(-24,q*22,-q*14),'rust' if q>0 else 'red','brass',.9))
    n=len(P); A('iron',cap((-16,31,2),(-20,22,5),2.8)); A('brass',ell((-20.4,21,5.4),3)); A('steel',cap((-17,30,5),(-21.6,22,8),1)); A('rust',cyl((-20.6,20.6,5.6),(-20.8,15.6,11),3.6,.5)); P.extend(claw((-20.8,14.6,12),.86,(.12,-.55,.8)))
    swing(P,n,-1,t,(-14,33,1),32); n=len(P); A('iron',cap((16,31,2),(20.4,24,4),2.8)); A('brass',ell((20.8,23.4,4),3.2)); A('iron',box((21,22.6,8),(3.6,3.8,6),1)); A('haz',box((21,22.6,10),(4,4.2,1.6),.4))
    for dx,dy in ((-1.7,1.6),(1.7,1.6),(0,-1.4)): A('dark',cyl((21+dx,22.6+dy,13),(21+dx,22+dy,21.6),1.4,.3,.6))
    swing(P,n,1,t,(14,33,1),28); P.extend(flag((9,40,-6),17,10,'red',1)); return P
def titan(t=0.):                                           # a walking junk fortress; about 96 tall
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi); r=np.random.RandomState(4)
    for q in (-1,1):
        l=max(0,s*q)*3; A('dark',cap((q*13,18,0),(q*14,8+l,2),6)); A('iron',box((q*14.6,4+l,5),(9.4,4,13),1.6)); A('red' if q<0 else 'rust',box((q*14.6,8+l,4),(7.6,1.6,8),.6)); 
        for i in (-1,0,1): P.extend(horn([(q*14.6+i*6,3.6+l,16),(q*14.6+i*6.2,2+l,22)],2.7,'steel',.7))
        P.extend(plate((q*14.6,13+l,12.6),(7,5,1),(-18,0,q*5),'haz' if q>0 else 'iron','brass',1,n=3))
    LEG[0]=len(P)
    A('iron',melt(6,box((0,30,0),(22,13,17),6),box((0,50,-1),(20,12,15),5)))
    # the skirt: hanging sheets, no two alike
    mats=['red','iron','rust','check','red','iron','rust']; 
    for i,x in enumerate(np.linspace(-20,20,6)): P.extend(plate((x,23+r.randint(-2,3),18.6-abs(x)*.12),(4.7,8.4+r.randint(-1,3),.9),(-9,x*.9,r.randint(-7,8)),mats[i],'brass',1,n=2))
    for q in (-1,1):
        for i,z in enumerate((-9,1,11)): P.extend(plate((q*23,24+r.randint(-2,2),z),(.9,9,5),(r.randint(-5,6),0,q*7),mats[(i*2+(q>0))%7],None))
    A('wood',box((0,33.6,0),(25,1.1,21),.4,(0,0,1.5))); [A('iron',cap((x,34,20.4),(x,38.6,20.4),.7)) for x in (-23,-12,12,23)]; [A('iron',cap((x,38.4,20.4),(x+q*11,38.2,20.4),.6)) for x,q in ((-23,1),(12,1))]
    # the furnace in its belly
    A('dark',cut(box((0,45,14),(11,7.6,4),3),box((0,45,18),(8.6,5.4,5),2))); A('glow',box((0,45,13.6),(8.4,5.2,1.4),1)); [A('dark',box((x,45,16),(.9,6.4,.9),.3)) for x in (-5.4,-1.8,1.8,5.4)]; A('haz',box((0,52.6,16),(11.6,1.4,2.6),.4,(0,0,-2)))
    P.extend(plate((-15.6,46,14.4),(5.4,8.4,1),(-3,-14,6),'red','brass',1,n=3)); P.extend(plate((15.6,48,14.4),(5.6,6.4,1),(-3,14,-8),'rust','brass',1,n=3)); P.extend(plate((15,39.6,15.4),(5,3.4,1),(-3,10,5),'iron','brass',.9))
    sh=V(-16.4,43,17); A('brass',box(sh,(4.6,5.2,1),.5,(0,-12,9))); A('blue',box(sh+V(0,0,.7),(3.8,4.4,1),.5,(0,-12,9))); A('rune',ell(sh+V(-.2,0,1.9),1.3))       # one of our shields
    A('wood',box((0,61.6,-2),(24,1.1,17),.4,(0,0,-1.5))); A('check',box((0,59.4,14.4),(19,1.7,1.4),.4,(0,0,-1.5)))
    # the head: an iron idol of their kind
    hy=70; hz=8; A('iron',melt(3,box((0,hy,hz),(12.4,8,10.4),3.4),ell((0,hy+7,hz-1),(11.6,6,9.6)))); P.extend(plate((-6.8,hy+8.6,hz+6),(5.6,5,.9),(-52,0,6),'red','brass',1,n=3)); P.extend(plate((6.6,hy+9,hz+5),(5.4,4.4,.9),(-56,0,-9),'rust','brass',1)); A('iron',box((0,hy+10.4,hz),(1.8,3.4,9.4),.8))
    for q in (-1,1):
        A('dark',ell((q*6,hy+2.4,hz+9.6),(4.6,3,2.4))); A('glow',ell((q*6,hy+2.1,hz+11.4),(2.9,1.7,1.4))); A('iron',box((q*6.2,hy+6,hz+10.8),(6.2,1.9,2.6),.7,(20,0,q*17)))
        A('rust',cut(ell((q*13,hy,hz),(3.4,5,5)),box((q*9,hy,hz),(3,8,8),.1))); P.extend(horn([(q*11,hy+8,hz),(q*18,hy+12,hz+1),(q*21,hy+20,hz+3),(q*18.6,hy+26,hz+5)],3.8,'bone',.4)); A('brass',tor((q*13.4,hy+9.4,hz+.4),3.5,1,(0,90,q*30)))
    A('iron',box((0,hy-.4,hz+11.4),(1.7,3.4,1.4),.6)); A('dark',box((0,hy-4.6,hz+9),(10,3.6,3),1)); A('glow',box((0,hy-5,hz+9.4),(8.6,1.4,2.8),.8))
    jw=box((0,hy-10.4,hz+8.4),(14,4.6,7),1.6); A('red',jw); P.extend(plate((-6,hy-10.6,hz+15.4),(5.4,3.4,.7),(0,0,5),'iron','brass',.9,n=3)); P.extend(rivets(jw,[((0,hy-10.4,hz+8),(x,0,20)) for x in (4,9,14)],1.1,'brass')); [A('brass',cyl((q*13,hy-9,hz+5),(q*17,hy-9,hz+5),3.2)) for q in (-1,1)]
    for i,x in enumerate((-10.6,-6.4,-2.2,2,6.2,10.4)): P.extend(horn([(x,hy-6.8,hz+13),(x,hy-2+(i*5%3),hz+13.6)],2.1,'bone'))
    for i,x in enumerate((-8.4,-4.2,0,4.2,8.4)): P.extend(horn([(x,hy-1.6,hz+11),(x,hy-5.6+(i%2),hz+12.6)],1.8,'steel'))
    for q in (-1,1): P.extend(horn([(q*12.6,hy-11,hz+13),(q*19,hy-8,hz+17.4),(q*20.4,hy+.5,hz+17.6),(q*18,hy+6,hz+16)],3.2,'bone',.4))
    P.extend(stack((-11,58,-13),(-16,96,-17),3.4)); P.extend(stack((-3,58,-14),(-5,104,-18),3.6)); P.extend(stack((9,58,-13),(12,92,-17),3.8)); P.extend(flag((20,62,-10),38,19,'red',1)); P.extend(flag((-23,62,-6),22,11,'cloth',-1))
    P.extend(crew((-20,64.4,6),1.05,-1,'red')); P.extend(crew((21,64,6),1.05,1,None)); P.extend(crew((-18,37,19),.95,-1,None)); P.extend(crew((18,36.6,19.4),.95,1,'rust'))
    for q in (-1,1): A('dark',ell((q*25,53,1),8)); P.extend(plate((q*31,57,1),(1.2,9,9),(0,0,q*38),'red' if q>0 else 'iron',None)); P.extend(plate((q*29,54,9.6),(6.4,6,1),(-8,q*12,-q*12),'rust' if q>0 else 'red','brass',1.1,n=3)); P.extend(horn([(q*31,62,2),(q*35,70,2)],2.6,'steel'))
    # left: the great claw     right: the big guns
    n=len(P); A('iron',cap((-30,49,2),(-38,34,7),4.6)); A('steel',cap((-30,46,8),(-39,33,12),1.7)); A('steel',cap((-34,50,4),(-42,36,8),1.7)); A('brass',ell((-39,32,8),5.4)); A('iron',cyl((-39,31,9),(-38,24,18),6,1)); A('haz',cyl((-38.7,28,13),(-38.4,26,15.4),6.6,.5)); P.extend(claw((-37.8,22.4,20),1.5,(.16,-.62,.76),('iron','red','steel')))
    swing(P,n,-1,t,(-28,52,0),30); n=len(P); A('iron',cap((30,49,2),(37,37,4),4.6)); A('brass',ell((38,36,4),5.4)); A('iron',box((38,34.6,11),(6.4,6.8,10),1.4)); P.extend(plate((38,35,21.4),(7.4,7.8,.8),(0,0,6),'haz',None)); P.extend(plate((44.6,35,10),(.8,5.6,7),(0,0,3),'red',None))
    for dx,dy in ((-3.4,3),(3.4,3),(-3.4,-3.4),(3.4,-3.4)): A('dark',cyl((38+dx,34.6+dy,21),(38+dx,33.6+dy,34),2.5,.4,1.3)); A('brass',cyl((38+dx,34+dy,30),(38+dx,33.8+dy,32),3,.3))
    swing(P,n,1,t,(28,52,0),22)
    for i in range(7): A('steel',ell((30-i*1.6,31-math.sin(i*.52)*4,16),(1,1.4,1.2)))
    return P
