from sculpt import *
LEG=[0]                                                    # where the legs end in the list of parts: walk.py makes its own
def swing(P,i,q,t,piv,deg=16):                             # everything from part i on is an arm: it swings from the shoulder, against the leg on its side
    R=rotm(-deg*q*math.cos(t*2*math.pi),0,q*13*abs(math.sin(t*2*math.pi))); piv=V(*piv); P[i:]=[(m,(lambda f:lambda p:f((p-piv)@R+piv))(f)) for m,f in P[i:]]
def mir(f): return lambda p:f(p*V(-1,1,1))
def stomper(t=0.,open_=1.):
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi); 
    for sx in (-1,1):                                      # legs
        lift=max(0,s*sx)*3; k=lift
        A('iron',cap((sx*10,20,0),(sx*13,12+k,2),4.2)); A('dark',cap((sx*13,12+k,2),(sx*13,5+k,0),3.2)); A('brass',cyl((sx*9.4,13+k,2.4),(sx*16.6,13+k,2.4),2.2))
        A('red',box((sx*13,10+k,5.4),(4.4,4.6,1),.5,(-14,0,0))); A('iron',box((sx*13.4,2.6+k,3),(6.4,2.6,8),1.2)); A('rust',box((sx*13.4,4.8+k,3),(5.2,1.4,5),.6))
        for i in (-1,0,1): P.extend(horn([(sx*13.4+i*4,2.6+k,10),(sx*13.4+i*4.3,2+k,13),(sx*13.4+i*4.4,.4+k,15)],1.6,'bone'))
    LEG[0]=len(P)
    bd=melt(3,ell((0,36,0),(19,17,14.5)),box((0,30,0),(17,10,11),4)); mouth=ell((0,29.5,17),(13.5,8.5,9)); body=cut(bd,mouth); A('iron',body)
    A('glow',ell((0,28,4),(12.5,7,6))); A('iron',box((0,19,0),(12,4,9),1.5)); A('dark',box((0,18,4),(8,3,7),1))
    pl=lambda k,bx:both(fat(bd,k),bx)                       # armour laid over the body
    A('red',cut(pl(1.3,box((-13,41,6),(7.5,8.5,14),1,(0,0,8))),mouth)); A('rust',cut(pl(1.1,box((13.5,44,4),(6,6,14),1,(0,0,-14))),mouth)); A('iron',pl(1.8,box((0,52,2),(4.4,6,14),1)))
    A('dark',cut(pl(1.2,box((15,33,2),(5,6,12),1)),mouth))
    P.extend(rivets(fat(bd,1.2),[((0,36,0),d) for d in ((-12,8,12),(-16,3,9),(-7,14,10),(-17,10,4),(11,13,10),(17,8,7),(15,14,4),(17,-3,8),(18,-6,5),(18,2,5))],.95,'brass'))
    for sx in (-1,1):                                      # brow, eye pits
        A('dark',ell((sx*6.6,40.5,12.4),(4.2,2.8,2.6))); A('glow',ell((sx*6.4,40,14.2),(2.1,1.15,1.3))); A('iron',box((sx*7,43.6,13.6),(6,1.7,2.8),.6,(16,0,sx*20)))
    A('iron',box((0,40.5,15),(1.8,5,1.6),.7,(-10,0,0)))
    j=-2.4*open_                                           # the jaw, a great scoop on two hinges
    jaw=cut(box((0,20+j,11),(17,5.4,9),2.6),box((0,24.5+j,9),(13,4.6,7.6),1.6)); A('red',jaw); A('iron',box((0,16.6+j,19.4),(11,1.5,1.2),.5)); A('rust',box((-9,20+j,19.6),(3.4,3,1),.4,(0,0,6)))
    P.extend(rivets(jaw,[((0,20+j,8),(x,0,20)) for x in (-1,5.5,11,16)],.9,'brass'))
    for i,x in enumerate((-11,-7,-2.6,2.4,6.8,11)): P.extend(horn([(x,24+j,17.6-abs(x)*.10),(x*.99,27+j,18.4-abs(x)*.1),(x*.97,29.6+j+(i%3),18-abs(x)*.1)],1.75,'bone'))
    for i,x in enumerate((-9.4,-4.9,0,4.7,9.4)): P.extend(horn([(x,38,14.6-abs(x)*.22),(x,35,15.4-abs(x)*.22),(x,32.8-(i%2)*1.4,15.2-abs(x)*.22)],1.7,'steel'))
    for sx in (-1,1):
        A('brass',cyl((sx*15.5,25,7),(sx*20,25,7),3.4)); P.extend(horn([(sx*15.5,22+j,15),(sx*21,24+j,20),(sx*23,31+j,21),(sx*20,38+j,19.5)],3.1,'bone',.4)); A('brass',tor((sx*19.3,23.4+j,18.4),2.6,.8,(50,sx*60,0)))
    for x,y,l in ((-9,-9,20),(-2.5,-12,24),(5,-10,18)):      # chimneys
        a=(x,46,y); b=(x*1.25,46+l,y-3); A('dark',cyl(a,b,2.5,.4)); A('rust',cyl((b[0],b[1]-1,b[2]),(b[0]*1.02,b[1]+2.2,b[2]),3.3,.4,2)); A('glow',ell((b[0],b[1]+.6,b[2]),1.9)); A('brass',cyl((x*1.1,53,y-1),(x*1.12,55,y-1.3),3.1,.3))
    for sx in (-1,1):                                      # shoulders
        A('dark',ell((sx*21,40,0),7)); sh=cut(ell((sx*23,42,0),(9.5,9,9.5)),box((sx*21,33,0),(14,6,14),.5)); A('red' if sx<0 else 'rust',sh); A('iron',cut(ell((sx*23,41.6,0),(10.4,5,10.4)),box((sx*21,34.6,0),(14,5,14),.5)))
        for q in ((sx*24,50,3),(sx*29,47,1)): P.extend(horn([(q[0],q[1]-3,q[2]),(q[0]+sx*1.6,q[1]+2,q[2]),(q[0]+sx*2.4,q[1]+6,q[2]-1)],2.1,'steel'))
    # left arm: saw
    n=len(P)
    A('iron',cap((-24,38,1),(-29,27,4),3.4)); A('brass',ell((-29.5,26,4),3.6)); A('steel',cap((-26,36,5),(-31,26,8),1.2)); A('iron',cap((-29.5,25,5),(-28,16,12),3.6,4.4)); A('red',box((-28,18,11),(4,4.6,4),1,(-40,0,0)))
    c=V(-27.5,12,17); A('steel',cyl(c-V(1.1,0,0),c+V(1.1,0,0),8.2,.3)); A('dark',cyl(c-V(1.8,0,0),c+V(2.2,0,0),4.2,.3)); A('brass',cyl(c-V(2.4,0,0),c+V(2.8,0,0),1.8,.3))
    for i in range(12): a=i*math.pi/6+t*.52; d=V(0,math.cos(a),math.sin(a)); e=V(0,math.cos(a+.24),math.sin(a+.24)); A('steel',cap(c+d*7.6,c+e*10.6,1.1,.3))
    swing(P,n,-1,t,(-23,40,0))
    # right arm: cannon
    n=len(P)
    A('iron',cap((24,38,1),(30,29,1),3.6)); A('brass',ell((30.4,28,1),4)); A('iron',cyl((30.4,27,-4),(29.6,24,15),5,.8)); A('red',cyl((30.4,26.4,1),(30.1,25.4,7),6,.6)); A('brass',cyl((29.9,24.6,11.6),(29.8,24.2,13.6),5.8,.4)); A('iron',cyl((29.7,24,14),(29.4,23.2,20),5.6,.5,3.6)); A('dark',cyl((29.7,24,14),(29.6,23.6,17),3.7)); A('brass',cap((25.6,25,-3),(25.4,22,9),1.1))
    swing(P,n,1,t,(23,40,0))
    # a shield they took, and a chain of skulls
    sh=on(fat(bd,1.3),(0,38,0),(-13,4,12)); u=V(-.66,.2,.72); A('blue',cyl(sh,sh+u*1.5,4.4,.4)); A('brass',tor(sh+u*1.2,4.3,.7,(-10,-42,0))); A('steel',ell(sh+u*1.8,1.5))
    for i,x in enumerate((-6,0,6)): A('bone',ell((x,15.6-(i%2),12.6),(2,2.2,2))); A('dark',ell((x-.8,15.8-(i%2),14.4),.7)); A('dark',ell((x+.8,15.8-(i%2),14.4),.7))
    return P
def brute(t=0.,wp='cleaver',seed=0):                       # hunched, long armed, iron jawed; 27 tall
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)
    for sx in (-1,1):
        l=max(0,s*sx)*1.8; A('hide',cap((sx*3.6,9,-1),(sx*5,5+l,1),2.7,2.3)); A('rust',cap((sx*5,5+l,.6),(sx*5,2.4+l,0),2.2,2.4)); A('dark',box((sx*5.2,1.4+l,1.6),(2.5,1.4,3.8),.9)); A('iron',box((sx*5,5.6+l,2.8),(1.9,1.7,.7),.4,(-12,0,0)))
    LEG[0]=len(P)
    A('hide',melt(2.2,ell((0,15,-1),(7.4,6.4,5.6)),ell((0,10.4,0),(5.4,4,4.6)),ell((-6.6,18,-1),4),ell((6.6,18,-1),4),ell((0,20,-3),(5,3.4,3.6)))); A('belly',ell((0,12,2.6),(4,3.8,2.8)))
    A('wood',tor((0,8.7,.2),4.6,1.2,(90,0,0))); A('brass',ell((0,8.6,5),(1.6,1.5,.9))); A('cloth',box((0,5.6,4.4),(2.1,2.9,.5),.3,(-8,0,0)))
    A('iron',cap((-6,18,3.6),(4,10.5,5.4),.9)); A('dark',box((-1.5,14.6,4.9),(2.2,2,.6),.3,(0,0,35)))
    hy=20; hz=5.4                                          # head pushed forward, below the shoulders
    A('hide',melt(1.2,ell((0,hy,hz),(3.9,3.4,3.8)),ell((0,hy+1.6,hz+1.6),(3.6,1.2,2.4)),ell((-4.4,hy+.4,hz-.6),(1.9,.9,.7)),ell((4.4,hy+.4,hz-.6),(1.9,.9,.7)))); A('hide',ell((0,hy-.2,hz+3.8),(1,1,.8)))
    for sx in (-1,1): A('dark',ell((sx*1.75,hy+.35,hz+3.1),(1.25,.8,.8))); A('glow',ell((sx*1.75,hy+.25,hz+3.6),(.95,.6,.6)))
    jw=box((0,hy-3.3,hz+1.8),(4.4,1.9,3.4),.9); A('iron',jw); A('brass',ell((-4.5,hy-2.6,hz+.4),1)); A('brass',ell((4.5,hy-2.6,hz+.4),1))
    for x in (-1.3,1.3): P.extend(horn([(x,hy-2,hz+4.7),(x,hy-.5,hz+4.9)],.75,'bone'))
    for sx in (-1,1): P.extend(horn([(sx*3.2,hy-2.6,hz+4.4),(sx*4.6,hy-1,hz+5.4),(sx*4.3,hy+1.8,hz+5)],1.25,'bone',.25))
    A('red',cut(ell((-8.4,19,-1),(5,4.6,5)),box((-7,13.6,0),(8,4,8),.3))); A('iron',tor((-8.4,17.9,-1),4.6,.7,(90,0,8)))
    for q in ((-8.6,23.4,0),(-11.6,21.4,0)): P.extend(horn([(q[0],q[1]-1.6,q[2]),(q[0]*1.09,q[1]+2.6,q[2])],1.2,'steel'))
    pd=ell((-8.4,19,-1),(5,4.6,5)); P.extend(plate((-9.6,20.4,3.4),(3,2.6,.6),(-24,-20,12),'rust','brass',.6)); P.extend(rivets(pd,[((-8.4,19,-1),d) for d in ((-1,.2,.6),(-.7,-.1,1),(-1,.1,-.1))],.6,'brass'))
    A('iron',cap((6,18.4,3.4),(-4,10.5,5.4),.9)); P.extend(plate((8.4,20.4,1),(2.6,.7,3),(0,0,-24),'iron','brass',.6)); [A('cloth',cap((x,22.6-abs(x)*.2,hy0),(x*1.1,21,hy0+1.6),.35)) for hy0 in (8.2,) for x in (-1.6,1.6)]
    sw=s*5                                               # arms
    A('hide',melt(1,cap((-8.6,17,0),(-11,11.5,1+sw),2.5,2.2),cap((-11,11.5,1+sw),(-10,6.8,4+sw),2.3,2.7))); A('wood',cyl((-10.8,10.4,1.8+sw),(-10.3,8,3.4+sw),2.9,.4)); A('hide',ell((-9.8,5.6,4.6+sw),2.3))
    A('hide',melt(1,cap((8.6,17.4,0),(11.6,12.6,2-sw),2.7,2.3),cap((11.6,12.6,2-sw),(10.6,10,7-sw),2.3,2.5))); A('iron',cyl((11.4,12,3.6-sw),(10.9,10.6,6-sw),3,.4)); h=V(10.4,9.6,8.4-sw); A('hide',ell(h,2.4))
    if wp=='cleaver': A('wood',cap(h+V(0,-3.4,1.2),h+V(.4,7,-.6),.85)); A('steel',cut(box(h+V(2.8,10.6,-1),(3.8,5,.7),.4,(0,0,-8)),ell(h+V(7.2,6.6,-1),2.4))); A('rust',box(h+V(.4,9.6,-.9),(1.2,4.4,1.1),.3,(0,0,-8)))
    elif wp=='mace': A('wood',cap(h+V(0,-3.4,1.2),h+V(.6,8,-.6),.9)); A('iron',ell(h+V(.8,11,-.8),3.6)); [P.extend(horn([h+V(.8,11,-.8)+2.8*V(*d),h+V(.8,11,-.8)+6*V(*d)],1.1,'steel')) for d in ((0,1,0),(1,.1,0),(-1,.1,0),(.1,-.2,1),(.7,.7,.2),(-.7,.7,.2))]
    elif wp=='gun': A('iron',cyl(h+V(0,1,-5),h+V(-.6,-.4,8),1.9,.4)); A('brass',cyl(h+V(-.4,0,5),h+V(-.5,-.3,7),2.5,.3)); A('dark',cyl(h+V(-.6,-.4,8),h+V(-.7,-.6,10.6),2.4,.3,1.2)); A('wood',box(h+V(.4,-1,-5),(1,2.2,2.6),.5))
    A('wood',box((1,17,-6.6),(4,4.4,2.4),1)); A('dark',cyl((4,17,-7),(5,26,-8),1.1)); A('rust',cyl((5,25,-8),(5.2,27,-8.2),1.7,.3,1))
    return P
def wagon(t=0.):                                           # faces +z; turned with yaw
    P=[]; A=lambda m,f:P.append((m,f))
    hull=melt(1.5,box((0,11,-3),(8,4.6,15),1.8),box((0,15,-8),(6.6,4,8),1.6)); A('iron',hull); A('red',both(fat(hull,.9),box((0,12,3),(12,8,5),.6))); A('rust',both(fat(hull,.8),box((0,14,-12),(12,8,3.4),.6))); A('dark',box((0,7.4,-3),(6,2,14),.8))
    P.extend(rivets(fat(hull,.9),[((0,11,z),(sx,.25,0)) for z in (0,3,6,-12) for sx in (-1,1)],.8,'brass'))
    for sx in (-1,1):
        for z,r in ((7,5),(-11,6.4)):
            A('dark',cyl((sx*8.4,r,z),(sx*13.4,r,z),r,1)); A('rust',cyl((sx*8,r,z),(sx*13.9,r,z),r*.55,.3)); A('brass',ell((sx*13.8,r,z),1.5))
            for i in range(8): a=i*math.pi/4+t*.785; A('steel',box((sx*10.9,r+math.cos(a)*r,z+math.sin(a)*r),(2,1,1),.3,(math.degrees(a),0,0)))
        A('dark',cyl((sx*7,14,-13),(sx*10,21,-17),1.6)); A('rust',cyl((sx*9.7,20.4,-16.7),(sx*10.5,22.4,-17.8),2.3,.3,1.4)); A('glow',ell((sx*10.2,21.6,-17.3),1.3))
    ram=cut(box((0,9.4,16),(10,6.4,6),2),ell((0,10,22.6),(8,4,7))); A('red',ram); A('glow',ell((0,10,15.8),(6.6,3,3)))
    for i,x in enumerate((-6.6,-2.2,2.2,6.6)): P.extend(horn([(x,15,20.4),(x,11.8-(i%2),21.6)],1.5,'steel')); P.extend(horn([(x+1.6,5,20.6),(x+1.6,8.2+(i%2),22)],1.5,'bone'))
    for sx in (-1,1): P.extend(horn([(sx*9,6,19),(sx*12.6,8,24),(sx*13,14,25.4),(sx*11,17,25)],2,'bone',.3)); A('dark',ell((sx*4.6,16.6,17.4),(2.4,1.4,2))); A('glow',ell((sx*4.6,16.4,18.8),(1.7,.9,1)))
    A('iron',cyl((0,17,-6),(0,21,-6),4.4,.6)); A('iron',cap((0,21,-6),(0,21.6,-5),3.6)); A('iron',cyl((-1.9,22,-6),(-1.9,23,11),1.5,.3,.8)); A('iron',cyl((1.9,22,-6),(1.9,23,11),1.5,.3,.8)); A('brass',cyl((0,22.4,1),(0,22.6,3),3.8,.4))
    A('hide',melt(1,ell((0,24,-11),(4,3.6,3.6)),ell((0,20,-12),(5,4,4)))); A('iron',box((0,21.6,-8.4),(3.6,1.6,2),.6)); [A('glow',ell((sx*1.6,24.6,-7.8),(.9,.6,.6))) for sx in (-1,1)]
    for sx in (-1,1): P.extend(horn([(sx*8,15,-4),(sx*12,20,-4)],1.5,'steel')); P.extend(horn([(sx*8,15.4,-9),(sx*12.4,21,-9)],1.5,'steel'))
    return P
def imp(t=0.,k=0):                                         # one of the swarm: mostly jaw
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)
    for sx in (-1,1): A('hide',cap((sx*3.4,5,0),(sx*4,1.2+max(0,s*sx)*2.4,1),2))
    LEG[0]=len(P)
    A('hide',melt(2,ell((0,9,0),(6.4,5.6,5.6)),ell((0,13.4,1.5),(5.4,4,4.6)))); A('iron' if k!=1 else 'red',box((0,8.2,4.6),(5.8,2.6,2.4),1))
    for sx in (-1,1):
        A('glow',ell((sx*2.5,14,5.4),(1.8,1.3,1.4))); P.extend(horn([(sx*4,9.6,6.6),(sx*5.4,14,8)],1.5,'bone',.5)); P.extend(horn([(sx*4.6,16,0),(sx*9.4,18.4,-1)],1.7,'hide',.4)); A('hide',cap((sx*6,9,1),(sx*8.6,5.6+2.6*s*sx,4),1.7))
    if k==0: A('steel',box((9.4,10+2.6*s,6),(1,5.4,2),.4,(-10,0,-8)))
    elif k==1: A('rust',cut(ell((0,15.4,0),(6,4.6,5.6)),box((0,11,0),(9,3,9),.2))); P.extend(horn([(0,18,0),(0,23,0)],1.6,'steel'))
    else: A('wood',cap((8.8,1+2.6*s,5),(9.2,18+2.6*s,3.6),1)); P.extend(horn([(9.2,17+2.6*s,3.6),(9.4,23+2.6*s,3)],2,'steel'))
    return P
