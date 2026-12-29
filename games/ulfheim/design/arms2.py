# The second half of the armoury. Same metal, same lights as clan2; an outline of its own for each.
from clan2 import *
def B(r=8): P=base(r); return P,lambda m,f:P.append((m,f))
def ring(c,r,k,m='steel',rot=(0,0,0)): return [(m,tor(c,r,k,rot))]
def flak():                                               # four long barrels, up at the sky
    P,A=B(); yoke(P); R0=(-34,0,0); R=rotm(*R0); c=V(0,12,0); A('cer',box(c,(4,3.6,5),1,R0)); A('blue',box(c+R@V(0,3.6,-1),(3,.9,3.6),.3,R0))
    for x in (-5,5):
        A('steel',box(c+R@V(x*.94,0,0),(1.9,3.2,4),.5,R0))
        for y in (-1.7,1.7): A('iron',cyl(c+R@V(x,y,3),c+R@V(x,y,18),1.1,.2)); A('brass',cyl(c+R@V(x,y,15.6),c+R@V(x,y,18.6),1.6,.2)); A('dark',cyl(c+R@V(x,y,6),c+R@V(x,y,9),1.6,.2))
    A('rune',cyl(c+R@V(0,1,5),c+R@V(0,1,6.4),2,.3)); A('red',box(c+V(0,-1,-6),(3,3.4,2),.6)); return P
def melter():                                             # stubby, wide, white hot
    P,A=B(8.6); yoke(P,11); A('blue',box((0,11.6,-2),(4.6,4.4,5),1.4)); A('cer',box((0,15.4,-2),(4,1.2,4.4),.5)); 
    for q in (-1,1): A('steel',cyl((q*2.6,11.6,3),(q*2.6,11.6,11),2.7,.4,1.5)); A('lamp',cyl((q*2.6,11.6,8),(q*2.6,11.6,11.4),1.7)); [A('dark',tor((q*2.6,11.6,z),2.6,.6)) for z in (5,7.6)]; A('glow',ell((q*2.6,11.6,12),(1.6,1.6,1.6)))
    for q in (-1,1): A('brass',cyl((q*5.6,14,-7),(q*5.6,14,1),1.8,.4)); A('glow',box((q*5.7,15.7,-3),(.6,.5,2.6),.2))
    for i in range(4): A('dark',box((0,16.8,-5+i*2.2),(3.4,.8,.5),.2))
    return P
def beamer():                                             # a long glass spine: stronger the farther it goes
    P,A=B(); yoke(P); A('steel',box((0,11.6,-4),(3,3.2,4),1)); A('rune',cyl((0,11.8,0),(0,11.8,18),1.3,.3))
    for i,z in enumerate((1.5,5.5,9.5,13.5,17.5)): r=4.6-i*.45; A('brass' if i%2 else 'cer',tor((0,11.8,z),r,.85)); A('steel',box((0,11.8-r,z),(.7,1.2,.7),.2))
    A('blue',box((0,7.4,9),(1.2,.9,9.6),.3)); A('rune',ell((0,11.8,19.6),2)); A('cer',box((0,15.6,-4.6),(2.4,1.2,3.6),.4)); return P
def quake():                                              # a mortar with four drums, on spades
    P=[]; A=lambda m,f:P.append((m,f)); A('dark',box((0,2,0),(8.4,1.8,8.4),.8)); [A('steel',box((q*8.6,1.6,z),(2.4,1.4,2),.5,(0,0,q*12))) for q in (-1,1) for z in (-6,6)]; [A('haz',box((x,3.9,7.6),(8,.7,.9),.2)) for x in (0,)]
    A('blue',cyl((0,3,0),(0,7,0),5.6,.6)); R0=(-52,0,0); R=rotm(*R0); c=V(0,9,0)
    for x in (-3,3):
        for y in (-3,3): A('steel' if x*y>0 else 'cer',cyl(c+R@V(x,y,-3),c+R@V(x,y,12),2.7,.5,1.7)); A('dark',cyl(c+R@V(x,y,8),c+R@V(x,y,12.3),1.8)); A('brass',tor(c+R@V(x,y,11.6),2.4,.6,R0))
    A('steel',box(c+R@V(0,0,4),(6.6,6.6,1),.5,R0)); A('rune',box(c+R@V(0,-6.6,4),(3,.6,.7),.2,R0)); return P
def mines():                                              # a drum of mines and a flinging arm
    P,A=B(8.4); A('blue',cyl((0,4,0),(0,12,0),5.6,.8)); A('cer',cyl((0,11.6,0),(0,13.6,0),6,.5)); 
    for i in range(6): a=i*1.047; A('dark',cyl((math.cos(a)*5.4,8,math.sin(a)*5.4),(math.cos(a)*7,8,math.sin(a)*7),2.1,.4)); A('glow',ell((math.cos(a)*7.2,8,math.sin(a)*7.2),1))
    A('steel',cap((0,13,-2),(0,22,-5),1.7)); A('steel',cap((0,22,-5),(0,22,5),1.5)); A('brass',ell((0,22,-5),2.2)); A('dark',ell((0,20.6,7.4),(3.4,2.1,3.4))); A('haz',tor((0,20.6,7.4),3.3,.7,(90,0,0))); A('glow',ell((0,22.8,7.4),(1.2,.9,1.2))); [P.extend(horn([(math.cos(a)*3,20.6,7.4+math.sin(a)*3),(math.cos(a)*5.4,20.4,7.4+math.sin(a)*5.4)],.9,'steel')) for a in (0,1.6,3.1,4.7)]; return P
def gravity():                                            # a black ball in a claw
    P,A=B(8.4); A('dark',hexa((0,3,0),(0,9,0),3.6)); A('cer',hexa((0,8.4,0),(0,10,0),5)); c=V(0,19,0); A('dark',ell(c,4.4)); A('rune',tor(c,6,.65,(66,0,16))); A('rune',tor(c,5.3,.5,(100,0,-30)))
    for a in (.5,2.6,4.7): x,z=math.cos(a),math.sin(a); A('blue',melt(.7,cap((x*4,9.6,z*4),(x*8.4,16,z*8.4),1.7,1.5),cap((x*8.4,16,z*8.4),(x*7,25,z*7),1.5,.4))); A('brass',ell((x*8.4,16,z*8.4),1.8)); A('steel',ell((x*6.9,25.4,z*6.9),1.1))
    return P
def drones():                                             # a hive, three flyers out
    P,A=B(8.4); A('blue',hexa((0,4,0),(0,18,0),5.8)); A('cer',hexa((0,17.4,0),(0,19.4,0),6.6)); A('steel',hexa((0,10.4,0),(0,11.4,0),6.4))
    for i in range(3):
        for y in (7.4,14.4): a=.52+i*1.047+.52; A('dark',box((math.cos(a)*5.4,y,math.sin(a)*5.4),(2,1.9,2),.3,(0,-math.degrees(a),0))); A('lamp',box((math.cos(a)*6.4,y-1.2,math.sin(a)*6.4),(1.3,.35,1.3),.1,(0,-math.degrees(a),0)))
    for x,y,z in ((-9,23,4),(8,27,0),(3,24.6,9)): A('cer',ell((x,y,z),(2.4,1.3,2.8))); A('glow',ell((x,y-.1,z+2.5),(1,.7,.6))); [A('blue',box((x+q*3,y+.4,z-.6),(1.9,.35,1.3),.2,(0,0,q*14))) for q in (-1,1)]; A('rune',ell((x,y,z-3),(.8,.8,1.2)))
    return P
def wall():                                               # two posts, a sheet of light between
    P=[]; A=lambda m,f:P.append((m,f))
    for q in (-1,1): A('dark',box((q*11,1.4,0),(3.8,1.4,4.6),.6)); A('blue',box((q*11,10,0),(2.2,9,2.8),.7)); A('cer',box((q*11.6,17,0),(2.7,3.4,3.4),.8)); A('rune',box((q*8.7,10,0),(.5,8,1.2),.2)); A('brass',box((q*11,20.8,0),(1.8,.7,2.2),.3)); A('steel',cap((q*13,2,-3),(q*12,12,-2),1))
    sh=box((0,10.6,0),(8.6,8.4,.35),.1); 
    for i in range(-3,4):
        for j in range(3): sh=cut(sh,cyl((i*2.9+(j%2)*1.45,4.4+j*5,-3),(i*2.9+(j%2)*1.45,4.4+j*5,3),1.25,.1))
    A('rune',sh); return P
def beacon():                                             # calls something down from above
    P,A=B(7.4); A('steel',cyl((0,3,0),(0,14,0),1.8,.4)); [A('blue',cap((math.cos(a)*6.4,3.6,math.sin(a)*6.4),(0,13,0),1)) for a in (.5,2.6,4.7)]; A('cer',cut(ell((0,20,0),(9,6,9)),ell((0,24,1.2),(8.6,6.4,8.6)))); A('dark',cap((0,16,0),(0,25,1),.8)); A('red',ell((0,26.4,1),1.7)); A('rune',tor((0,20.4,0),8.4,.6,(90,0,0)))
    A('lamp',cyl((0,28,1),(0,40,1),.7,.2)); A('lamp',ell((0,41,1),(1.2,2.4,1.2))); return P
def sonic():                                              # two great horns
    P,A=B(8.4); yoke(P,10); A('blue',box((0,11.6,-3),(4.6,3.8,3.4),1))
    for q in (-1,1): A('brass',cyl((q*4.4,12,-1),(q*6,12.6,11),2,.4,1,6)); A('dark',cyl((q*5.7,12.5,9.6),(q*6.04,12.62,11.3),5,.2)); A('rune',tor((q*5.9,12.6,11.2),3.3,.6,(0,q*7,0))); A('rune',ell((q*6,12.6,10.8),1.4)); A('steel',tor((q*6,12.6,11.4),5.9,.7,(0,q*7,0)))
    A('cer',box((0,16.4,-3),(3.6,1.3,3),.4)); return P
def salvager():                                           # a claw crane over a hopper of scrap and gold
    P=[]; A=lambda m,f:P.append((m,f)); A('dark',box((0,1.4,0),(9,1.4,7.4),.7)); hp=cut(box((-1,7,1),(7.4,5,6),.8),box((-1,10.6,1),(6,4,4.8),.3)); A('blue',hp); A('haz',both(fat(hp,.5),box((-1,4,1),(10,1.1,9),.1))); r=np.random.RandomState(5)
    for i in range(12): A(('brass','brass','steel','rust')[i%4],(ell if i%3 else lambda c,k:box(c,(1.7,.8,1.5),.3,(20*i,31*i,0)))((r.uniform(-6,4),10.4+r.uniform(0,2),r.uniform(-2.6,4.6)),1.7))
    A('steel',cyl((7,2,-4),(7,12,-4),2.4,.4)); A('cer',box((7,13,-4),(2.8,2.4,2.8),.7)); A('steel',cap((7,14,-4),(9,26,-3),1.5)); A('steel',cap((9,26,-3),(-1,27,2),1.3)); A('brass',ell((9,26,-3),2)); A('dark',cap((-1,27,2),(-1,21.6,2),.5)); P.extend(claw((-1,21,2),.42,(0,-1,.1),('steel','haz','steel'))); A('rune',box((7,13,-1),(1.7,.9,.5),.2)); return P
def barracks():                                           # a pod that fell from orbit, doors down, a marine out
    P=[]; A=lambda m,f:P.append((m,f)); A('dark',hexa((0,0,0),(0,1.6,0),8)); bd=cyl((0,2,-1),(0,22,-1),7.4,1.4,0,4.4); bb=cut(bd,box((0,9,8),(3.6,6.4,7),.6)); A('blue',bb); A('lamp',box((0,8.6,1),(3.4,6,.6),.2)); A('steel',box((0,1,9.6),(4,.7,5),.3,(6,0,0))); A('haz',box((0,1.5,13.6),(4,.5,1),.2,(6,0,0)))
    for a in (.7,2.44,3.84,5.58): x,z=math.cos(a),math.sin(a); A('cer',box((x*7.6,9,z*7.6-1),(1.7,8,1.3),.5,(0,90-math.degrees(a),0))); A('steel',box((x*8.4,17.4,z*8.4-1),(2,3,1),.4,(0,90-math.degrees(a),0)))
    A('brass',cyl((0,21.4,-1),(0,23,-1),5,.4)); A('red',cyl((0,22.6,-1),(0,25,-1),2.4,.4)); A('glow',ell((0,26,-1),(1.4,1.4,1.4))); P.extend(marine((0,1.6,11),.52,'blue','x')); return P
def blades():                                             # chained saws beside the road
    P,A=B(8); A('blue',box((0,9,0),(4.4,5.4,4),1)); A('cer',box((0,14.6,0),(4.8,1.4,4.4),.5)); A('glow',box((0,10,4),(2.6,.8,.5),.2)); A('brass',cyl((0,15,0),(0,18,0),2.4,.4))
    for k in range(3):
        a=k*2.094+.5; d=V(math.cos(a),0,math.sin(a)); w=V(-math.sin(a),0,math.cos(a)); A('steel',cap(V(0,17.4,0),d*15+V(0,17.4,0),1.8,1.3)); A('red',cap(d*2+V(0,18.4,0),d*8+V(0,18.4,0),1.5))
        for i in range(5): [P.extend(horn([d*(5+i*2.3)+w*q*1.2+V(0,17.4,0),d*(6.4+i*2.3)+w*q*3.4+V(0,17.4,0)],1,'steel',.2)) for q in (-1,1)]
    return P
def hammer():                                             # a piston that shakes the ground
    P=[]; A=lambda m,f:P.append((m,f)); A('dark',box((0,1.4,-3),(8,1.4,8),.7))
    for q in (-1,1): A('blue',box((q*6.4,13,-5),(1.9,12,2.4),.6)); A('brass',box((q*6.4,25.4,-5),(2.2,.8,2.8),.3)); A('rune',box((q*6.4,13,-2.5),(.6,8,.4),.1))
    A('cer',box((0,25,-4),(8.4,2.4,3.6),.8)); A('steel',cyl((0,12,-1),(0,25,-3),2,.3)); A('steel',box((0,16,1),(6.4,5,5),1)); A('iron',box((0,10.8,1.4),(7,1.6,5.6),.5)); [A('rune',box((x,16,6),(1.1,3,.5),.2,(0,0,x*6))) for x in (-3,0,3)]; [A('rune',cap((x,.8,4),(x*1.5,.7,9+abs(x)*.3),.55)) for x in (-6,-2,2,6)]; return P
def mind():                                               # a crystal eye; it turns one of them to our side
    P,A=B(7); A('blue',hexa((0,4,0),(0,9,0),4)); A('cer',cut(hexa((0,8,0),(0,20,0),4.6),cyl((0,15,-8),(0,15,8),3.8,.3))); 
    for q in (-1,1): A('cer',melt(.6,cap((q*4,18,0),(q*7,25,0),1.7,1.3),cap((q*7,25,0),(q*3.6,31,0),1.3,.4))); A('brass',ell((q*7,25,0),1.6))
    A('ice',OLD.crys((0,18,0),(0,31,0),2.6)); A('rune',ell((0,15,0),(3,3,2.4))); A('dark',ell((0,15,2.2),(1,2.2,.8))); A('brass',tor((0,15,1),4,.6)); return P
def toxin():                                              # flasks and a launcher: a cloud that stays
    P,A=B(); yoke(P); A('steel',box((0,11,-1),(3.4,3.2,4.4),.9)); 
    for x,z in ((-4,-5),(4,-5),(0,-7)): A('pine',cyl((x,9,z),(x,17,z),2.5,.7)); A('hide',ell((x,13.4,z+.6),(2.5,3,2.4))); A('brass',cyl((x,16.6,z),(x,18.4,z),1.6,.3))
    A('dark',cyl((0,12,2),(0,16,11),3.4,.4,2)); A('cer',cyl((0,13,4.4),(0,14.4,7.6),4,.4)); A('belly',ell((0,16.4,12),(2.4,2.4,2.4))); [A('belly',ell(c,r)) for c,r in (((-3,19,12),1.3),((2.4,21,13),1.6),((-.6,23.6,12),1))]; return P
def void():                                               # rare: opens a hole
    P,A=B(8.6); A('dark',hexa((0,3,0),(0,8,0),4)); c=V(0,19.4,0)
    for a0,m in ((0,'cer'),(2.094,'blue'),(4.19,'cer')): A(m,cut(tor(c,8.6,2,(0,0,0)),box(c+V(math.cos(a0+.5)*9,math.sin(a0+.5)*9,0),(2,2,4),.2,(0,0,math.degrees(a0+.5)))))
    A('brass',tor(c,6.6,.6)); A('dark',cyl(c+V(0,0,-.5),c+V(0,0,.5),6.2,.2)); 
    for k in range(3):
        for i in range(6): a=k*2.094+i*.42; r=5.6-i*.8; A('rune',ell(c+V(math.cos(a)*r,math.sin(a)*r,1),(1.05-.08*i,1.05-.08*i,.5)))
    A('glow',ell(c+V(0,0,1),(1.2,1.2,.8))); [A('steel',box((q*8,8.6,0),(1.6,5,2.4),.5,(0,0,q*16))) for q in (-1,1)]; return P
def walker():                                             # it leaves its pad and fights
    P=[]; A=lambda m,f:P.append((m,f))
    for q in (-1,1): A('dark',cap((q*5,12,0),(q*7,6,1),2.7)); A('blue',box((q*7.2,4.6,1),(2.7,3.4,3),.9)); A('steel',box((q*7.4,1.3,2.4),(3.6,1.3,5),.7)); A('brass',ell((q*7.2,8,2.8),(1.6,1.4,1)))
    A('blue',box((0,20,0),(8.6,7.4,6.4),2)); A('cer',box((0,24.4,2),(7,3.4,5.6),1.2)); A('dark',box((0,21,6.8),(4.4,3.4,1),.6)); A('cer',ell((0,21.4,7),(2,2.2,1.6))); A('rune',box((0,21.6,8.4),(1.6,.5,.5),.2)); A('brass',box((0,16.6,6.6),(5,.8,.8),.3)); A('rune',hexa((0,14.4,6.2),(0,14.4,7.2),1.6))
    for q in (-1,1): A('cer',box((q*11.6,25,0),(4,4,5),1.4)); A('brass',box((q*11.8,21.4,0),(4.2,.7,5.2),.3)); A('dark',cyl((q*4,27,-5),(q*4,32,-6),1.6,.3)); A('rune',ell((q*4,32.2,-6),1.2))
    A('dark',cap((-12,21,0),(-13,14,4),2.4)); A('steel',box((-13,12,6),(3.4,3.4,4),1)); [P.extend(horn([(-13+i*2,12+abs(i)*.4,9.6),(-13+i*2.6,10.6,15)],1.3,'steel',.3)) for i in (-1,0,1)]; A('rune',ell((-13,12,10),1.4))
    A('dark',cap((12,21,0),(13,16,3),2.4)); A('steel',box((13,14.6,5),(3,3.2,5),.8)); [A('iron',cyl((13+x,14.6+y,9),(13+x,14.6+y,18),1.05,.2)) for x,y in ((-1.4,1.2),(1.4,1.2),(0,-1.3))]; A('brass',cyl((13,14.6,15),(13,14.6,16.4),3,.3)); return P
NEW='flak melter beamer quake mines gravity drones wall beacon sonic salvager barracks blades hammer mind toxin void walker'.split()
TURN={'wall':20,'barracks':24,'hammer':28,'mind':20,'void':26,'beacon':14,'drones':20,'gravity':14,'walker':30,'salvager':24,'blades':10,'mines':34}
