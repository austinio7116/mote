# Boss designs: walking scrap idols, fat and top heavy. Four to choose from. All about 86 tall.
from big import *
def L(): P=[]; return P,lambda m,f:P.append((m,f))
def feet(P,s,w=11,z=6,m=('iron','red')):
    for q in (-1,1):
        l=max(0,s*q)*3; P+=[(m[0],box((q*w,3.6+l,z),(8.6,3.6,10),1.4)),(m[1],box((q*w,7+l,z-1),(7,1.4,7),.6)),('dark',cap((q*w,8+l,0),(q*w*.8,18,0),5.4))]
        for i in (-1,0,1): P+=horn([(q*w+i*5.4,3+l,z+9),(q*w+i*5.8,1.6+l,z+14.4)],2.4,'steel',.6)
def fangs(P,y,z,xs,up=1,r=2.2,h=6,mat='bone',bow=0):
    for i,x in enumerate(xs): zz=z-bow*x*x; P+=horn([(x,y,zz),(x*1.02,y+up*(h+(i*5%3)),zz+.6)],r,mat,.3)
def eyes(P,y,z,x,w=3.6,h=2.2,tilt=16):
    for q in (-1,1): P+=[('dark',box((q*x,y,z),(w+1.3,h+1.1,1.6),.7,(0,0,q*tilt))),('glow',box((q*x,y,z+1.3),(w,h,1.2),.8,(0,0,q*tilt))),('iron',box((q*x,y+h+1.8,z+1.2),(w+2,1.3,2.4),.5,(16,0,q*(tilt+5))))]
def bigun(P,a,b,r,mat='iron',hot=True):
    a=V(*a); b=V(*b); u=(b-a)/np.sqrt((b-a)@(b-a)); P+=[(mat,cyl(a,b,r,.6)),('brass',cyl(a+(b-a)*.35,a+(b-a)*.35+u*2.4,r*1.16,.4)),('dark',cyl(b-u*1,b+u*3.4,r*1.28,.6,r*.72)),(('glow' if hot else 'dark'),ell(b-u*.4,r*.74))]
def saw(P,c,r,yaw=0):
    c=V(*c); P+=[('steel',cyl(c+V(-.9,0,0),c+V(.9,0,0),r,.3)),('brass',cyl(c+V(-1.8,0,0),c+V(1.8,0,0),r*.34,.3))]
    for a in np.arange(0,6.2,.628): P+=horn([c+V(0,math.cos(a)*r*.92,math.sin(a)*r*.92),c+V(0,math.cos(a+.25)*r*1.34,math.sin(a+.25)*r*1.34)],1.7,'steel',.3)
def skirt(P,y0,y1,r0,r1,n=11,seed=3,h=1.):               # a bell of hanging sheets, no two alike
    r=np.random.RandomState(seed); mats=['red','iron','rust','red','check','iron','red','rust','haz']; P.append(('iron',cyl((0,y0+3,0),(0,y1,0),r0*.94,1,0,r1*.94)))
    for i in range(n):
        a=i*2*math.pi/n+.28; m=(r0+r1)/2; tilt=math.degrees(math.atan2(r0-r1,y1-y0)); y=(y0+y1)/2; P+=plate((math.sin(a)*m,y+r.uniform(-1.6,1.6),math.cos(a)*m),(m*math.pi/n*1.06,(y1-y0)/2*h+r.uniform(0,2.4),1),(-tilt,math.degrees(a),r.uniform(-5,5)),mats[(i*4+seed)%9],'brass',1.05,n=2)
def head(P,y,z,s=1.,horns=1):                             # iron, all brow and jaw
    A=lambda m,f:P.append((m,f)); A('iron',melt(3*s,box((0,y,z),(12*s,7.4*s,9.6*s),3*s),ell((0,y+6*s,z-1),(11*s,6*s,9*s)))); P+=plate((-5.6*s,y+8.6*s,z+5*s),(5.4*s,4.6*s,.9),(-50,0,8),'red','brass',1,n=2); A('dark',box((0,y-4*s,z+9*s),(10.4*s,3.6*s,2.4*s),1)); A('glow',box((0,y-4.6*s,z+9.6*s),(8.8*s,1.6*s,2*s),.7)); eyes(P,y+2*s,z+9.6*s,5.8*s,3.4*s,1.9*s)
    jw=box((0,y-9.6*s,z+8*s),(14*s,4*s,7*s),1.5); A('red',jw); P+=plate((5.4*s,y-9.8*s,z+15.2*s),(5*s,2.9*s,.7),(0,0,-6),'iron','brass',.9); fangs(P,y-6.6*s,z+13.4*s,[k*s for k in (-11,-6.6,-2.2,2.2,6.6,11)],1,2.1*s,5*s); fangs(P,y-1*s,z+11*s,[k*s for k in (-8.6,-4.3,0,4.3,8.6)],-1,1.8*s,4.4*s,'steel')
    for q in (-1,1):
        P+=horn([(q*12.8*s,y-10*s,z+13*s),(q*19*s,y-6*s,z+17*s),(q*19.4*s,y+4*s,z+17*s)],3*s,'bone',.4)
        if horns: P+=horn([(q*10*s,y+7*s,z),(q*18*s,y+10*s,z+1),(q*21*s,y+18*s,z+3)],3.6*s,'bone',.4); A('brass',tor((q*12.6*s,y+8*s,z+.4),3.6*s,.9,(0,0,q*62)))
def bell(t=0.):                                            # A: a great bell of scrap with a cannon through its belly
    P,A=L(); s=math.sin(t*2*math.pi); feet(P,s,12,9); LEG[0]=len(P); skirt(P,8,44,29,19); A('brass',cyl((0,43,0),(0,45.6,0),20.6,.6)); bigun(P,(0,30,16),(0,28,37),6.6); [A('haz',box((q*9.4,30,24),(1.6,8,2),.5)) for q in (-1,1)]
    A('iron',melt(4,cyl((0,44,-1),(0,56,-1),18,3),ell((0,56,-2),(17,7,14)))); head(P,64,7,.98)
    for q in (-1,1): A('dark',ell((q*20,51,0),7)); A('red' if q>0 else 'rust',cut(ell((q*23,54,0),(9.6,8.6,10)),box((q*21,46,0),(14,5,14),.4))); P.extend(horn([(q*26,61,0),(q*30,69,0)],2.6,'steel'))
    n=len(P); A('iron',cap((-25,49,2),(-31,37,9),4)); A('brass',ell((-31,36,9),4.8)); P.extend(claw((-31,30,14),1.3,(.1,-.6,.8))); swing(P,n,-1,t,(-23,52,0),36); n=len(P); A('iron',cap((25,49,2),(31,40,6),4)); bigun(P,(31,38,2),(32,36,27),4.6,'dark'); swing(P,n,1,t,(23,52,0),28); P.extend(stack((-9,58,-12),(-13,88,-15),3.2)); P.extend(stack((8,58,-12),(11,82,-15),3.4)); P.extend(flag((0,70,-10),24,15,'red',1)); P.extend(crew((-13,47,16),.95,-1,'red')); return P
def pot(t=0.):                                             # B: a boiler gone to fat; the mouth is in the belly
    P,A=L(); s=math.sin(t*2*math.pi); feet(P,s,12,6,('iron','rust')); LEG[0]=len(P); b=ell((0,37,0),(27,25,23)); A('rust',b); [A('iron',both(fat(b,1.2),box((0,y,0),(40,1.5,40),.2))) for y in (24,54)]; [A('iron',both(fat(b,1.1),box((x,37,0),(1.6,40,40),.2,(0,0,0)))) for x in (-19,19)]
    m=ell((0,33,20),(17,10.6,9)); A('dark',m); A('glow',ell((0,31,20.6),(14.4,7.4,7.6))); A('red',both(fat(ell((0,33,18),(20,13.4,8)),0),lambda p:-ell((0,33,22),(17,10.6,14))(p))); xs=(-13,-7.8,-2.6,2.6,7.8,13); fangs(P,23.5,29,xs,1,2.7,7.6,'bone',.036); fangs(P,43,28.6,(-10.4,-5.2,0,5.2,10.4),-1,2.5,7,'steel',.036)
    P.extend(rivets(fat(b,1),[((0,24,0),(math.sin(a),0,math.cos(a))) for a in np.arange(-1.5,1.6,.35)]+[((0,54,0),(math.sin(a),0,math.cos(a))) for a in np.arange(-1.5,1.6,.45)],1.3,'brass'))
    A('check',cyl((0,59,-1),(0,62,-1),14,.6)); head(P,71,3,.7)
    for q in (-1,1): A('dark',ell((q*25,45,0),6.4)); P.extend(plate((q*29,50,1),(7.4,1.1,8.6),(0,0,-q*26),'red' if q<0 else 'haz','brass',1)); 
    n=len(P); A('iron',cap((-28,43,2),(-35,33,11),4)); A('dark',box((-35,32,15),(2.6,3,7),.8)); saw(P,(-35,30,25),8.6); swing(P,n,-1,t,(-25,46,0),36); n=len(P); A('iron',cap((28,43,2),(34,35,6),4)); A('iron',box((34,33,11),(5.6,5.6,6),1.2))
    for dx,dy in ((-2.7,2.4),(2.7,2.4),(-2.7,-2.6),(2.7,-2.6)): A('dark',cyl((34+dx,33+dy,16),(34+dx,32.4+dy,28),2.2,.3,1.2)); A('brass',cyl((34+dx,32.8+dy,24),(34+dx,32.6+dy,26),2.7,.3))
    swing(P,n,1,t,(25,46,0),28)
    for x,h in ((-15,84),(-7,90),(14,80)): P.extend(stack((x*.8,52,-14),(x,h,-19),3))
    P.extend(flag((18,56,-8),24,14,'red',1)); return P
def tower(t=0.):                                           # C: storeys on storeys, a gun or a face at every one
    P,A=L(); s=math.sin(t*2*math.pi); feet(P,s,13,8,('iron','haz')); LEG[0]=len(P); skirt(P,8,30,28,24,11,5); A('wood',cyl((0,30,0),(0,32.4,0),28,.5)); [A('iron',cap((math.sin(a)*26.6,32,math.cos(a)*26.6),(math.sin(a)*26.6,36.6,math.cos(a)*26.6),.8)) for a in np.arange(-1.5,1.6,.38)]
    skirt(P,32,50,20,17,9,7); A('dark',cut(box((0,41,17),(10,6.4,4),2.4),box((0,41,22),(7.6,4.4,5),1.6))); A('glow',box((0,41,17.4),(7.6,4.4,1.6),1)); fangs(P,35.6,21,(-6.4,-2.1,2.1,6.4),1,1.9,4.6); A('wood',cyl((0,50,0),(0,52,0),21.6,.5)); A('check',cyl((0,47.6,0),(0,50,0),19.4,.4))
    A('iron',melt(2,box((0,57,-2),(12,6,11),3))); head(P,67,3,.86,1); [bigun(P,(q*13,20,18),(q*14.6,19,33),3.8) for q in (-1,1)]
    for q in (-1,1): A('dark',ell((q*20,56,0),5.4)); P.extend(plate((q*24,60,0),(6,1.1,7.6),(0,0,-q*24),'red','brass',1))
    n=len(P); A('iron',cap((-21,55,1),(-32,49,6),3.6)); A('iron',cap((-32,49,6),(-34,38,13),3.2)); P.extend(claw((-34,35,15),1.15,(.05,-.7,.7),('iron','red','steel'))); swing(P,n,-1,t,(-20,57,0),36); n=len(P); A('iron',cap((21,55,1),(30,52,5),3.6)); bigun(P,(30,52,0),(31,50,26),5,'rust'); swing(P,n,1,t,(20,57,0),28)
    P.extend(crew((-19,34,17),.95,-1,'red')); P.extend(crew((18,34,18),.95,1,None)); P.extend(crew((16,53.6,13),.85,1,'rust')); P.extend(stack((-7,58,-11),(-10,91,-14),3)); P.extend(stack((6,58,-11),(8,86,-14),3.2)); P.extend(flag((-22,52,-6),30,14,'red',-1)); return P
def jaw(t=0.):                                             # D: nearly all head, and the head is nearly all jaw
    P,A=L(); s=math.sin(t*2*math.pi); feet(P,s,13,6); LEG[0]=len(P); o=s*1.4
    A('iron',melt(5,box((0,48,-2),(25,16,18),6),ell((0,62,-3),(23,11,17)))); P.extend(plate((-11,66,12),(9.6,7.6,1.1),(-46,-8,7),'red','brass',1.2,n=3)); P.extend(plate((11.6,67,11),(9,7,1.1),(-48,8,-9),'rust','brass',1.2,n=3)); A('dark',box((0,37,15),(21,8,6),2)); A('glow',box((0,36,17),(18,4.6,4.4),1.4)); eyes(P,54,17.4,12,7,3.6,15); A('iron',box((0,49,19),(3.4,6,2.6),1)); [A('dark',ell((q*1.7,45,21.4),(1.2,1.6,1))) for q in (-1,1)]
    jw=box((0,22-o,11),(28,9,15),3); A('red',jw); A('haz',box((0,14-o,24.6),(20,1.8,2.4),.6)); P.extend(plate((-13,23-o,26.4),(9.6,6,1),(0,-4,6),'iron','brass',1.2,n=3)); P.extend(plate((14,22-o,26.4),(8,5,1),(0,4,-7),'rust','brass',1.2,n=2)); fangs(P,29-o,23,(-23,-14,-4.8,4.8,14,23),1,3.9,9.4); fangs(P,43,21,(-18,-9,0,9,18),-1,3.3,7.4,'steel')
    for q in (-1,1): P.extend(horn([(q*25,20-o,20),(q*35,28-o,26),(q*34,46-o,25)],4.4,'bone',.5)); P.extend(horn([(q*20,66,-2),(q*33,71,0),(q*37,84,3)],5,'bone',.5)); A('brass',tor((q*25,68,-1),5,1.3,(0,0,q*66))); A('brass',cyl((q*26,36,-2),(q*30,36,-2),6,.8)); A('dark',cyl((q*29,36,-2),(q*31,36,-2),3,.5))
    n=len(P); A('iron',cap((-29,42,-4),(-39,32,6),3.6)); P.extend(claw((-39,28,9),1.1,(.1,-.6,.8),('iron','haz','steel'))); swing(P,n,-1,t,(-28,43,-4),36); n=len(P); A('iron',cap((29,42,-4),(38,36,3),3.6)); bigun(P,(38,35,-2),(39,33,22),4.2,'dark'); swing(P,n,1,t,(28,43,-4),28)
    A('check',cyl((0,72,-3),(0,75,-3),11,.5)); A('iron',ell((0,77,-3),(8.6,6,8.6))); bigun(P,(0,78,0),(0,80,24),4.4,'rust'); P.extend(crew((-8,76,-3),.9,-1,'red')); P.extend(stack((-14,64,-14),(-18,88,-18),3.4)); P.extend(stack((14,64,-14),(17,84,-18),3.2)); P.extend(flag((6,74,-12),19,13,'red',1)); return P
