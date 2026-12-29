# The special ones of the horde. Each has an outline of its own, to be told at 15 pixels.
from big import *
def paint(P,**m): return [(m.get(k,k),f) for k,f in P]
def move(P,d=(0,0,0),k=1.,yaw=0):
    R=rotm(0,yaw,0); d=V(*d); return [(m,(lambda f:lambda p:f(((p-d)@R)/k)*k)(f)) for m,f in P]
def coin(c,r=1.3,rot=(70,0,20)): R=rotm(*rot); u=R@V(0,0,.45); c=V(*c); return [('brass',cyl(c-u,c+u,r,.2))]
def shield(t=0.):                                          # behind a ship's door
    P=brute(t,'none'); A=lambda m,f:P.append((m,f)); z=13; b=math.sin(t*2*math.pi)*.5
    A('iron',box((0,13+b,z),(11,12.4,1.3),1,(-5,0,2))); A('red',box((-5,17+b,z+1),(5,7.4,1),.4,(-5,0,1))); A('rust',box((5.6,17.6+b,z+1),(4.6,6.8,1),.4,(-5,0,5))); A('iron',box((0,5.6+b,z+1.6),(10.6,3.6,1),.4,(-5,0,-2)))
    for q in (-1,1): A('dark',box((q*4.6,17+b,z+2),(2.8,1.8,.8),.5,(-5,0,q*14))); A('glow',ell((q*4.6,16.8+b,z+2.8),(1.9,1,.7)))
    for i,x in enumerate((-8,-4.8,-1.6,1.6,4.8,8)): P.extend(horn([(x,8.4+b,z+2.6),(x,12+(i%2)+b,z+3)],1.5,'bone'))
    for x in (-9,-3,3,9): P.extend(horn([(x,24+b,z-1),(x*1.05,29+b,z-1.6)],1.5,'steel'))
    for x,y in ((-9.6,23),(9.6,23),(-9.6,3.6),(9.6,3.6),(0,23.4),(0,3.4)): A('brass',ell((x,y+b,z+2),1.05))
    return P
def ironclad(t=0.):                                        # a boiler with fists: hits glance off
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)
    for q in (-1,1):
        l=max(0,s*q)*2; A('dark',cap((q*4.6,9,0),(q*6,5+l,1),3)); A('iron',box((q*6.4,2+l,1.6),(4,2,5),.9)); A('steel',box((q*6.2,6+l,3.4),(2.8,2.6,.9),.4,(-14,0,0)))
    LEG[0]=len(P)
    bd=melt(2,ell((0,17,0),(11.6,10,9.4)),box((0,11,0),(8,4,7),2)); A('iron',bd); A('steel',both(fat(bd,1),box((0,24.6,0),(14,3.4,12),.4))); A('brass',both(fat(bd,1.2),box((0,16,0),(14,.9,12),.2))); A('brass',both(fat(bd,1.2),box((0,8.6,0),(14,.8,12),.2)))
    A('dark',on_box(bd,(0,20.6,9),(6,1.5,2))); A('glow',ell((0,20.6,9.4),(4.8,.8,1.2))); A('steel',both(fat(bd,1.4),box((0,12.2,8),(5,2.4,8),.3)))
    P.extend(rivets(fat(bd,1.1),[((0,17,0),(x,y,9)) for x in (-9,-5,5,9) for y in (-4,6)],1,'brass'))
    for x in (-3,0,3): A('dark',box((x,12.2,10.4),(.6,1.8,1),.2))
    for q in (-1,1):
        A('steel',cut(ell((q*12.4,21,0),(6,5.6,6)),box((q*11,15.4,0),(8,3.6,8),.3))); P.extend(horn([(q*13.4,25,0),(q*15.6,30,0)],1.7,'bone')); A('dark',cap((q*13,18,0),(q*15,11,3-s*q*4),2.8)); A('iron',box((q*15.4,7,5-s*q*4),(3.6,4,4),1.4)); A('brass',box((q*15.4,10.6,4-s*q*4),(3.8,.9,3.8),.3))
        for i in (-1,1): P.extend(horn([(q*15.4+i*1.6,6,8.6-s*q*4),(q*15.4+i*1.6,5.4,11.6-s*q*4)],1.2,'steel'))
    P.extend(stack((-4,24,-6),(-5,34,-8),1.8)); P.extend(stack((4,24,-6),(5,32,-8),1.8)); return P
def on_box(f,c,h): return both(fat(f,.9),box(c,h,.3))
def digger(t=0.):                                          # a drill on tracks
    P=[]; A=lambda m,f:P.append((m,f)); a=t*2*math.pi
    for q in (-1,1):
        A('dark',melt(1,cyl((q*6,4,-10),(q*11,4,-10),4,.8),cyl((q*6,4,6),(q*11,4,6),4,.8),box((q*8.5,4,-2),(2.5,4,8),.8)))
        for z in (-10,-2,6): A('brass',cyl((q*6,4,z),(q*11.8,4,z),2,.3))
    A('red',box((0,11,-3),(8,5.4,9.4),1.6)); A('iron',both(fat(box((0,11,-3),(8,5.4,9.4),1.6),.8),box((0,11,2),(12,9,2),.4))); A('iron',cyl((0,10.6,6),(0,10.4,10),8.6,.8)); A('brass',cyl((0,10.4,9.6),(0,10.2,11.4),8,.5))
    n=5
    for i in range(n): z0=11+i*3.4; r0=7.6*(1-i/n)+.5; A('steel' if i%2==0 else 'iron',cyl((0,10.2-i*.35,z0),(0,9.9-i*.35,z0+3.6),r0,.3,0,r0-1.4))
    for k in range(3):
        pts=[(math.cos(a+k*2.1+j*.75)*(7.4*(1-j/7)+.5),10.2-j*.24+math.sin(a+k*2.1+j*.75)*(7.4*(1-j/7)+.5),11.6+j*2.4) for j in range(7)]
        A('brass',melt(.3,*[cap(pts[j],pts[j+1],1.1) for j in range(6)]))
    P.extend(crew((0,17.6,-6),1.15,1,'rust')); P.extend(stack((-5,14,-10),(-6.4,25,-12),1.7)); P.extend(stack((5,14,-10),(6.4,23,-12),1.7))
    for q in (-1,1): P.extend(horn([(q*8,13,1),(q*12,16,4),(q*12.4,20,5)],1.6,'bone'))
    return P
def mole(t=0.):                                            # the other digger: a blind beast with shovels for hands
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)
    A('wood',melt(3,ell((0,10,-4),(9,8.6,11)),ell((0,8.6,6),(6.6,6,7)))); A('rust',cut(ell((0,11.4,-4),(9.4,8.8,11)),box((0,6,-4),(14,7,16),.3)))
    for z in (-10,-4,2): P.extend(horn([(0,19.4-abs(z+4)*.2,z),(0,25-abs(z+4)*.2,z-3)],2,'steel'))
    A('skin',ell((0,8,13.4),(3,2.6,2.6))); A('skin',melt(.6,*[cap((0,8,15.6),(math.cos(i*1.05)*3,8+math.sin(i*1.05)*3,17.4),.8) for i in range(6)])); [A('brass',tor((q*4,12.6,10.6),1.9,.7,(0,q*20,0))) for q in (-1,1)]; [A('glow',ell((q*4,12.6,10.8),(1.4,1.4,.8))) for q in (-1,1)]
    for q in (-1,1):
        z=9+s*q*5; A('wood',cap((q*7,7,4),(q*11,5+2*max(0,s*q),z),3)); A('iron',box((q*12,4.6,z+2),(4,1.2,3.6),.6,(14,q*14,0)))
        for i in range(4): P.extend(horn([(q*12+(i-1.5)*2.2,4.6,z+4),(q*12.4+(i-1.5)*2.8,2,z+10)],1.4,'steel',.3))
        A('wood',cap((q*6,5,-10),(q*8,1.6,-12-4*s*q),2.6))
    return P
def glider(t=0.):                                          # an imp under stolen wings
    P=move(imp(t,1),(0,0,-1),.95); A=lambda m,f:P.append((m,f)); w=math.sin(t*2*math.pi)*7; y=21
    for q in (-1,1):
        rt=V(q*1,y,2); tip=V(q*24,y+4+w,-5); A('wood',cap(rt+V(0,0,3),tip,.9)); A('wood',cap(rt,(q*13,y+1+w*.5,-10),.7)); A('wood',cap(rt+V(q*11,1.8+w*.5,-.4),(q*20,y+2+w,-11),.7))
        A('cloth',tri(rt+V(0,0,3),tip,V(q*12,y+1+w*.5,-9.5),.55)); A('red',tri(rt+V(0,0,3),V(q*13,y+1+w*.5,-9.5),V(0,y-.6,-9),.6)); A('cloth',tri(tip,V(q*20,y+2+w,-10.6),V(q*12,y+1+w*.5,-1),.55)); P.extend(horn([tip,tip+V(q*3,1,2)],1.1,'bone'))
        A('brass',cap((q*4,14,0),(q*3,y,2),.6))
    A('iron',cyl((0,14,-13),(0,14.6,-4),2.6,.6)); A('brass',cyl((0,14,-14),(0,14,-12),3.1,.3,1.8)); A('glow',ell((0,13.8,-14.6),(2.2,2.2,2.6))); return P
def tri(a,b,c,th):
    a,b,c=V(*a),V(*b),V(*c); n=np.cross(b-a,c-a); n/=np.sqrt(n@n)
    def e(p,q,r):
        d=q-p; m=np.cross(d,n); m/=np.sqrt(m@m); m=m if (r-p)@m<0 else -m; return lambda x:(x-p)@m
    E=[e(a,b,c),e(b,c,a),e(c,a,b)]
    return lambda x:np.maximum(np.maximum(np.maximum(E[0](x),E[1](x)),E[2](x)),np.abs((x-a)@n)-th)
def blimp(t=0.):                                           # the other flyer: a patched gasbag with a basket of bombs
    P=[]; A=lambda m,f:P.append((m,f)); y=28+math.sin(t*2*math.pi)*.8; bg=ell((0,y,0),(10.4,9.4,14)); A('cloth',bg); A('rust',both(fat(bg,.6),box((-6,y+4,6),(5,4,5),.4,(0,20,14)))); A('red',both(fat(bg,.6),box((7,y,-3),(5,5,5),.4)))
    for z in (-7,0,7): A('iron',both(fat(bg,.9),box((0,y,z),(14,14,.7),.2)))
    for q in (-1,1): A('glow',ell((q*4,y+1,12.6),(2,1.3,1.3))); A('iron',tri((q*2,y,-12),(q*10,y+5,-19),(q*3,y-4,-18),.7)); A('wood',cap((q*4,13,4),(q*6,y-6,5),.6)); A('wood',cap((q*4,13,-4),(q*6,y-6,-5),.6))
    for x in (-4.4,-1.5,1.5,4.4): P.extend(horn([(x,y-3.4,12.6),(x,y-6.4,13)],1.2,'bone'))
    A('wood',box((0,10.4,0),(5.6,3.4,7),1)); P.extend(crew((0,14,1),.95,1,'red')); 
    for z in (-3,3): A('dark',ell((0,5.6,z),2.6)); A('brass',ell((0,3.2,z),.9))
    return P
def mechanic(t=0.):                                        # goggles, a great spanner, a crane on its back
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)
    for q in (-1,1): l=max(0,s*q)*1.8; A('hide',cap((q*2.6,9,0),(q*3.6,3+l,.6),1.8)); A('dark',box((q*3.8,1.3+l,1.6),(2,1.3,3.2),.7))
    LEG[0]=len(P); A('hide',ell((0,13,0),(4.8,5.6,4.2))); A('rust',both(fat(ell((0,13,0),(4.8,5.6,4.2)),.8),box((0,11,3),(3.6,5,4),.4))); A('brass',tor((0,9.4,0),4.4,.9,(90,0,0)))
    A('hide',melt(1,ell((0,20.4,2),(4.4,3.8,4)),cap((0,19.6,5),(0,18.8,8),1.2))); 
    for q in (-1,1): A('brass',cyl((q*2.1,21,5),(q*2.2,21,7.4),2,.3,1.2)); A('rune',ell((q*2.15,21,6.6),1.35)); P.extend(horn([(q*3.6,21,1),(q*9,23.6,-1)],1.6,'hide',.3))
    A('iron',cut(ell((0,22,1.4),(4.9,4,4.6)),box((0,19,2),(7,2.6,7),.2)))
    A('iron',box((0,14.6,-6.6),(5.6,6,3),1)); A('haz',box((0,18.6,-6.6),(5.8,1.4,3.2),.3)); A('iron',cap((3,20,-7),(5,33,-6),1.5)); A('haz',cap((5,33,-6),(-7,36,4),1.4)); A('brass',ell((5,33,-6),2)); A('dark',cap((-7,36,4),(-7,29,5),.5)); P.extend(horn([(-7,29,5),(-9,26,5),(-6.6,24.6,5.6),(-5,26.6,5.6)],1.2,'steel',.6))
    A('hide',cap((4.4,16,1),(8,12,5+3.4*s),1.5)); h=V(8.4,11.4,6+3.4*s); A('hide',ell(h,1.8)); A('steel',cap(h+V(0,-4,1),h+V(1,9,-1),1.2)); A('steel',cut(ell(h+V(1.2,11.6,-1.2),(4,3.8,1.4)),box(h+V(1.6,15,-1.2),(1.5,3.2,3),.2)))
    A('hide',cap((-4.4,16,1),(-8,12,5-3.4*s),1.5)); A('brass',cyl((-8.4,11.6,5-3.4*s),(-9,10,10.6-3.4*s),1.3)); A('rune',ell((-9.1,9.6,11.6-3.4*s),(1.5,1.5,2))); return P
def drummer(t=0.):                                         # a drum as wide as he is, beaten above his head
    P=brute(t,'none')[:]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)
    dr=((0,8.6,6),(0,10.6,16)); A('red',cyl(dr[0],dr[1],10,.6)); A('brass',cyl((0,8.7,6.6),(0,9.1,8.4),10.7,.4)); A('brass',cyl((0,10,13.4),(0,10.4,15.4),10.7,.4)); A('bone',cyl((0,10.5,15.4),(0,10.8,16.8),9.2,.5)); A('red',ell((0,10.8,16.8),(3.6,3.6,.6)))
    for i in range(8): a=i*math.pi/4+.4; A('steel',cap((math.cos(a)*10.2,8.8+math.sin(a)*10,7.6),(math.cos(a+.3)*10.2,10.4+math.sin(a+.3)*10,14.6),.6))
    for q in (-1,1):
        y=29+q*s*6; A('hide',cap((q*8.6,18,0),(q*13.6,23,3),2.6)); A('hide',cap((q*13.6,23,3),(q*12.4,y-2,6),2.4)); A('hide',ell((q*12.2,y,6.4),2.6)); A('wood',cap((q*12.4,y-1,5.6),(q*7.4,y+7,10),1)); A('bone',ell((q*7,y+7.6,10.4),(2.6,2.2,2.6)))
    P.extend(flag((-6,20,-8),17,9,'red',-1)); P.extend(flag((6,20,-8),17,9,'red',1)); return P
def bomber(t=0.):                                          # one small imp, one very large bomb
    P=imp(t,0)[:-1]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)*.6; c=V(0,27+s,0); A('dark',ell(c,9.4)); A('red',both(fat(ell(c,9.4),.5),box(c,(12,2,12),.2,(0,0,14)))); A('iron',cyl(c+V(2.6,7.6,0),c+V(3.6,11,0),3,.4)); A('wood',cap(c+V(3.6,10.6,0),c+V(6.4,14.6,1),.8)); A('glow',ell(c+V(6.8,15.2,1.2),2.2))
    for q in (-1,1): A('bone',ell(c+V(q*3,.6,8.6),(2,2.2,1.4))); A('hide',cap((q*5.6,10,1),(q*8.4,20+s,2),1.8)); A('hide',ell((q*8,20.6+s,2.6),2))
    A('bone',box(c+V(0,-3.6,8.4),(2.4,1,1.4),.4)); [P.extend(rivets(ell(c,9.6),[(c,(x,6,8))],.9,'brass')) for x in (-6,6)]; return P
def carrier(t=0.):                                         # a barrel on legs, full of imps
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)
    for q in (-1,1):
        for z,k in ((6,1),(-6,-1)): l=max(0,s*q*k)*4.4; z=z+3.4*math.cos(t*2*math.pi)*q*k; A('iron',cap((q*8,11,z),(q*12.6,12+l,z*1.3),2)); A('dark',cap((q*12.6,12+l,z*1.3),(q*13,2+l,z*1.5),1.8)); P.extend(horn([(q*13,4+l,z*1.5),(q*13.4,.2+l,z*1.6)],2.2,'steel',.6))
    LEG[0]=len(P); b=melt(2,cyl((0,7,0),(0,24,0),10.6,1),ell((0,15,0),(12.4,8,12.4))); bb=cut(b,cyl((0,20,0),(0,27,0),9,.3)); A('wood',bb)
    for y in (9,15.4,22): A('iron',cut(both(fat(b,.8),box((0,y,0),(16,1.2,16),.2)),cyl((0,20,0),(0,27,0),9,.3)))
    for q in (-1,1): A('dark',box((q*4.6,18.4,11.6),(2.6,1.7,1.6),.5,(0,0,q*12))); A('glow',ell((q*4.6,18.3,12.6),(1.8,1,1)))
    A('dark',box((0,11.8,12),(7,2.4,1.6),.6)); [P.extend(horn([(x,14,12.8),(x,11+(i%2),13.6)],1.3,'bone')) for i,x in enumerate((-5.4,-2.7,0,2.7,5.4))]
    for (x,z,k,y) in ((-4.6,2.6,0,17),(4.6,3,1,17.6),(0,-4.4,2,19)): P.extend(move([q for q in imp(t+k*.3,k)],(x,y+math.sin((t+k*.33)*6.28)*1,z),.72,(-18,18,0)[k]))
    return P
def runner(t=0.):                                          # off with the gold
    P=paint(imp(t,0)[:-1],iron='brass'); A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)*.7; sk=melt(2,ell((-1,22+s,-6),(10,9.4,8.6)),ell((2,31+s,-5),(4,3.4,4))); A('wood',sk); A('red',tor((1.6,29+s,-5.2),3.4,1,(80,0,-10))); A('cloth',both(fat(sk,.5),box((-6,20+s,1),(3.4,3,5),.3,(0,0,12))))
    for i,(x,y,z) in enumerate(((0,34,-5),(3.6,34.4,-4),(2,36,-6),(5.4,32.6,-3),(-1.4,33,-3),(7,29,-1),(-9,28,-2),(10,15,2),(-11,12,3))): P.extend(coin((x,y+s,z),1.9,(60+i*23,i*31,20)))
    A('rune',ell((3.4,35.6+s,-2.4),(1.6,2,1.6))); [A('hide',cap((q*5.6,10,1),(q*7,16+s,-1),1.8)) for q in (-1,1)]; return P
ALL=dict(shield=(shield,.6),ironclad=(ironclad,.6),digger=(digger,.56),mole=(mole,.6),glider=(glider,.56),blimp=(blimp,.56),mechanic=(mechanic,.56),drummer=(drummer,.6),bomber=(bomber,.52),carrier=(carrier,.6),runner=(runner,.52))
def chomper(t=0.):                                         # a hound that is all jaw, bounding
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi); y=1.5*abs(s)
    for q in (-1,1):
        for z,k in ((3,1),(-10,-1)): A('rust',melt(1,cap((q*5,10+y,z),(q*7.4,6+y*.6,z+3*s*k),2.2),cap((q*7.4,6+y*.6,z+3*s*k),(q*7,1.6,z+6*s*k),1.7))); A('dark',box((q*7,1.2,z+1.4+6*s*k),(1.9,1.1,2.8),.6))
    LEG[0]=len(P)
    A('rust',melt(3,ell((0,11+y,-7),(5.4,5,8)),ell((0,13+y,2),(7,6.4,7)))); A('rust',melt(1,ell((0,16.6+y,8),(6.6,3.4,8)),ell((0,18+y,2),(5,3,4)))); A('dark',ell((0,11+y,9),(5.4,4.4,6))); A('rust',box((0,6.4+y,9),(6,1.8,7),1.4)); A('glow',ell((0,11+y,5),(3.6,2.6,2)))
    for i in range(5):
        a=(i-2)*.55; P.extend(horn([(math.sin(a)*6,14.4+y,8+math.cos(a)*7),(math.sin(a)*6.2,9.8+y,8.6+math.cos(a)*7.4)],1.5,'bone')); P.extend(horn([(math.sin(a+.25)*5.6,7.6+y,8+math.cos(a+.25)*7),(math.sin(a+.25)*5.8,11.4+y,8.6+math.cos(a+.25)*7.2)],1.3,'bone'))
    for q in (-1,1):
        A('dark',ell((q*4,19.4+y,9.6),(2,1.4,1.8))); A('glow',ell((q*4.2,19.6+y,10.6),(1.5,1,1.2)))
    for z in (4,0,-4,-8,-12): P.extend(horn([(0,18.6-abs(z-2)*.4+y,z),(0,24.5-abs(z-2)*.4+y,z-3.4)],1.7,'steel'))
    A('iron',both(fat(ell((0,13+y,2),(7,6.4,7)),.9),box((0,13+y,-1.4),(9,9,1.2),.2))); P.extend(horn([(0,12+y,-14),(0,15+y,-19),(0,19+y,-21)],1.8,'rust')); return P
def tusker(t=0.):                                          # a shaggy beast with a gun tower on its back
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)
    A('wood',melt(4,ell((0,19,-3),(11,10,15)),ell((0,20,10),(8,8,7)))); [A('wood',cap((x,14,z),(x*1.12,8.6,z),2.2,.8)) for x in (-9,9) for z in (-13,-9,-5,-1,3)]
    for q in (-1,1):
        for z,k in ((6,1),(-11,-1)): A('wood',cap((q*6.4,13,z),(q*7,3+3*max(0,s*q*k),z+5*math.cos(t*2*math.pi)*q*k),3.9)); A('iron',cyl((q*7,.6+3*max(0,s*q*k),z+5*math.cos(t*2*math.pi)*q*k),(q*7,3.4+3*max(0,s*q*k),z+5*math.cos(t*2*math.pi)*q*k),4.3,.5))
        P.extend(horn([(q*4.4,15,15),(q*8,10,21),(q*9,11,27),(q*7.6,16.4,30)],2.4,'bone',.4)); A('glow',ell((q*4.6,22,15.8),(1.3,1,1))); A('brass',tor((q*7.6,11.4,20.6),2.4,.7,(40,0,0)))
        A('cloth',ell((q*9,20,9),(1.6,5,4)))
    A('iron',box((0,23.4,15.4),(5,4,1.6),.8,(-18,0,0))); A('wood',melt(.8,cap((0,16,16),(0,9,19),2.6,2.2),cap((0,9,19),(0,4,17+s),2.2,1.6)))
    A('red',box((0,28.6,-4),(10.6,.9,11),.4)); A('cloth',box((-11.4,22,-4),(.7,6.4,7),.3)); A('cloth',box((11.4,22,-4),(.7,6.4,7),.3)); tw=cut(box((0,34,-4),(7.4,5,7),.6),box((0,37,-4),(5.8,5,5.4),.3)); A('wood',tw); [A('rust',box((x,34.6,3.2),(1.6,4,.7),.3,(0,0,x))) for x in (-4.6,0,4.6)]
    P.extend(crew((0,38,-4),1.1,1,'red')); A('iron',cyl((0,39.6,0),(0,39,12),1.9,.3,1)); P.extend(flag((-6,38,-9),13,9,'red',-1)); return P
def rocketeer(t=0.):                                       # it was going to happen to somebody
    P=[]; A=lambda m,f:P.append((m,f)); w=math.sin(t*2*math.pi)*.8; y=8+w
    A('red',cyl((0,y,-12),(0,y,8),5,.6)); A('steel',cyl((0,y,8),(0,y,17),5,.5,0,.8)); A('brass',cyl((0,y,6.6),(0,y,8.6),5.6,.3)); A('check',cyl((0,y,-9),(0,y,-6),5.3,.2)); A('iron',cyl((0,y,-15),(0,y,-11.6),3.6,.3,2)); A('glow',ell((0,y,-17),(3.4,3.4,5))); A('lamp',ell((0,y,-16),(2,2,4)))
    for q in (-1,1): A('rust',tri((q*4.4,y,-3),(q*4.4,y,-12),(q*12,y+1,-14),.7)); A('glow',ell((q*2.7,y+3,11.4),(1.4,1.2,1.4)))
    A('rust',tri((0,y+4,-4),(0,y+4,-12),(0,y+12,-14),.7)); P.extend(move(imp(.25,1),(0,y+2.6,-1),.9))
    for x in (-2,0,2): P.extend(horn([(x*1.1,y-2.4,13),(x,y-5,15.6)],1,'bone'))
    return P
def shaman(t=0.):                                          # bones, smoke and a staff that glows
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)
    A('cloth',cut(melt(2,cyl((0,1,0),(0,15,0),7.6,1,0,4.6),ell((0,15,0),(5.6,4.6,4.8))),box((0,2,8),(2,6,4),.5))); [A('rust',box((x,4.4+(i%2),5.8-abs(x)*.35),(1.5,4,.8),.3,(-14,x*6,0))) for i,x in enumerate((-5.4,-2.8,2.8,5.4))]
    A('hide',melt(1,ell((0,20.4,3),(4,3.8,4)),cap((0,19.6,6),(0,18.6,8),1.2))); A('bone',cut(ell((0,22.6,2.4),(5,4.4,5)),box((0,18.6,3),(7,2.6,8),.2)))
    for q in (-1,1): A('rune',ell((q*1.9,20.8,6.6),(1.2,.9,.9))); P.extend(horn([(q*4,24,2),(q*9,28,1),(q*9.6,34,3)],2,'bone',.3)); A('dark',ell((q*1.9,23.4,6.8),(1.2,1.1,.8)))
    for i,x in enumerate((-4,-1.4,1.4,4)): A('bone',ell((x,14.4-(i in(1,2))*1.2,5),(1.4,1.5,1.2)))
    A('hide',cap((-5,16,1),(-9.4,18,5),1.7)); st=V(-10,18+s*3,5.6); A('wood',cap(st+V(0,-17,0),st+V(0,14,0),1.1)); A('bone',ell(st+V(0,16,0),(3.4,3.2,3))); [A('dark',ell(st+V(x,16.2,2.8),(1,1,.6))) for x in (-1.2,1.2)]; A('rune',ell(st+V(0,21.6,0),(2.6,3.6,2.6))); [P.extend(horn([st+V(q*2.6,17,0),st+V(q*5.4,20,0),st+V(q*4.6,24,0)],1.1,'bone')) for q in (-1,1)]
    A('hide',cap((5,16,1),(9.6,14-3*s,6),1.7)); A('rune',ell((10.4,15.6-3*s,8),(1.9,1.9,1.9))); return P
def burner(t=0.):                                          # tanks of fire on his back, the nozzle lit
    P=paint(brute(t,'none'),hide='rust',red='haz'); A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)*1.4
    for q in (-1,1): A('red',cap((q*4.8,13,-8.6),(q*4.8,27,-8.6),4)); A('brass',cyl((q*4.8,18,-8.6),(q*4.8,20,-8.6),4.5,.3)); A('glow',ell((q*4.8,24,-4.6),(1.4,2.2,1))); A('iron',cyl((q*4.8,30,-8.6),(q*4.8,33,-8.6),1.7,.3))
    A('iron',cyl((10,10,4-s),(9.6,9,17-s),2.4,.4)); A('brass',cyl((9.6,9.2,14-s),(9.6,9,16-s),3.1,.3)); A('dark',cap((6,14,-7),(10.4,8,3-s),1)); A('glow',melt(1,ell((9.6,9.4,20-s),(3,3,4)),ell((9.6,11,24-s),(2,2.4,2.6)))); A('lamp',ell((9.6,9.2,19-s),(1.8,1.8,2.6)))
    A('dark',box((0,20.4,9),(3.6,2,1.4),.6)); [A('lamp',ell((q*1.7,20.6,10.2),(1.2,1,.6))) for q in (-1,1)]; return P
def frostback(t=0.):                                       # the cold does nothing to him
    P=paint(brute(t,'mace'),hide='ice',belly='snow',red='blue',rust='stone',wood='stone',glow='rune'); A=lambda m,f:P.append((m,f))
    for x,y,z,h in ((-5,22,-4,10),(0,23,-6,14),(5,22,-4,9),(-8.6,22,-1,8),(8.6,21.4,-2,7),(0,20,-9,8)): P.append(('ice',melt(.3,cap((x,y-2,z),(x*1.2,y+h,z-4),2.4,.3))))
    A('snow',melt(1.4,ell((0,17,7.4),(3.4,2.4,1.8)),cap((0,17,8),(0,11.6,8.4),2.4,.5))); return P
def magnet(t=0.):                                          # shots bend towards it
    P=[]; A=lambda m,f:P.append((m,f)); a=t*.785
    A('iron',box((0,9,0),(8,3.6,11),1.4)); A('rust',box((0,13,-5),(6,2.6,5),1)); [P.extend(horn([(x,7,11),(x*1.1,6,15)],1.4,'steel')) for x in (-6,-2,2,6)]
    for q in (-1,1):
        for z in (-7.4,7.4): A('dark',cyl((q*8,5,z),(q*12,5,z),5,.8)); A('brass',cyl((q*8,5,z),(q*12.5,5,z),2.2,.3)); [A('steel',box((q*10,5+math.cos(a+i*math.pi/3)*5,z+math.sin(a+i*math.pi/3)*5),(1.8,.9,.9),.3,(math.degrees(a+i*math.pi/3),0,0))) for i in range(6)]
    A('dark',cyl((0,12,1),(0,18,1),3,.4)); A('brass',cyl((0,16.4,1),(0,18.4,1),4,.4)); A('red',both(tor((0,29,1),9,3.4),box((0,22.6,1),(16,7,5),.2))); 
    for q in (-1,1): A('red',cap((q*9,29,1),(q*9,34,1),3.4)); A('steel',cyl((q*9,34,1),(q*9,39.4,1),3.6,.5)); A('rune',ell((q*9,40.6,1),(1.8,1.6,1.8)))
    A('rune',melt(.2,cap((-8,41,1),(-4,43,2),.6),cap((-4,43,2),(-1,40,0),.6),cap((-1,40,0),(3,43.4,1),.6),cap((3,43.4,1),(8,41,1),.6))); P.extend(crew((0,17,-8),.9,-1,'rust')); return P
def siege(t=0.):                                           # stops, aims, and shoots at weapons
    P=[]; A=lambda m,f:P.append((m,f)); a=t*.785
    A('wood',box((0,8,-4),(5.6,2.4,13),.8)); 
    for q in (-1,1): A('rust',cyl((q*7,8,0),(q*10.4,8,0),8,.7,5.4)); A('brass',cyl((q*6.8,8,0),(q*11,8,0),2,.3)); [A('wood',cap((q*8.7,8,0),(q*8.7,8+math.cos(a+i*math.pi/3)*6.6,math.sin(a+i*math.pi/3)*6.6),.9)) for i in range(6)]; [A('steel',ell((q*8.7,8+math.cos(a+i*math.pi/5)*8,math.sin(a+i*math.pi/5)*8),1.1)) for i in range(10)]
    b0=V(0,12,-10); b1=V(0,26,15); u=(b1-b0)/np.sqrt((b1-b0)@(b1-b0)); A('iron',cyl(b0,b1,5.4,.8,0,4.6)); A('dark',cyl(b1-u*1,b1+u*3,6,.6,4)); A('glow',ell(b1+u*.6,(3,3,3))); [A('brass',cyl(b0+u*k,b0+u*(k+2),6.1,.4)) for k in (3,12,20)]
    for q in (-1,1): P.extend(horn([b1+u*2+V(q*5,0,0),b1+u*5+V(q*8,2,0),b1+u*10+V(q*6,4,0)],1.6,'bone')); A('glow',ell(b1-u*5+V(q*3.4,3.6,0),(1.6,1.2,1.4)))
    P.extend(crew((-1,14.6,-13),1.1,1,'iron')); A('dark',ell((5,12.4,-14),2.6)); return P
def twohead(t=0.):                                         # argues with himself; the second head goes on alone
    P=move(brute(t,'cleaver'),(0,0,0),1.22); A=lambda m,f:P.append((m,f)); x0=-6.6; hd=[]; B=lambda m,f:hd.append((m,f)); hy=20; hz=5.4
    B('hide',melt(1.2,ell((0,hy,hz),(3.9,3.4,3.8)),ell((0,hy+1.6,hz+1.6),(3.6,1.2,2.4)),cap((0,hy-5,hz-5),(0,hy,hz-1),3)))
    for q in (-1,1): B('glow',ell((q*1.75,hy+.25,hz+3.6),(1,.7,.6))); hd.extend(horn([(q*3.2,hy-2.6,hz+4.4),(q*4.6,hy-1,hz+5.4),(q*4.3,hy+1.8,hz+5)],1.25,'bone',.25)); hd.extend(horn([(q*3,hy+2,hz),(q*5.6,hy+6,hz)],1.4,'bone'))
    B('rust',box((0,hy-3.3,hz+1.8),(4.4,1.9,3.4),.9)); P.extend(move(hd,(-9.4,5.6,1),1.2,-22)); P.extend(move(hd[1:7]+[('iron',cut(ell((0,hy+1,hz),(4.6,4.4,4.6)),box((0,hy-1.4,hz+1),(7,2.4,7),.1)))],(1.8,3.2,-.4),1.24,10)); return P
def sneak(t=0.):                                           # a painted sheet of snow with eyes
    P=[]; A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)*.8
    sh=melt(3,ell((0,9+s*.4,-2),(8.6,8.4,9)),ell((0,13+s*.4,4),(5.6,5,5)),cyl((0,1.4,-1),(0,5,-1),11,.7)); A('snow',cut(sh,ell((0,11.6,9.4),(4.4,2.6,4)))); A('dark',ell((0,11.6,5.8),(4.2,2.4,3))); [A('glow',ell((q*1.8,11.8,8.2),(1.2,.9,.9))) for q in (-1,1)]
    for x,y,z in ((-6,12,1),(5,15,-1),(0,17,-3),(7,8,3)): A('stone',both(fat(sh,.4),ell((x,y,z),(2.6,2,2.6))))
    for q in (-1,1): A('hide',cap((q*5,3,8),(q*7,2,12+5*s*q),1.7)); P.extend(horn([(q*7,2.4,12+5*s*q),(q*7.6,3.4,19+5*s*q)],1.3,'steel',.2))
    A('pine',cap((4,16,-4),(5.4,23,-5),2.4,.3)); A('pine',cap((-3,17,-5),(-4,22,-6),2,.3)); return P
def warlord(t=0.):                                         # the great one between titans: a brute in a walking throne of plate
    P=move(paint(brute(t,'cleaver'),hide='hide',rust='red'),(0,0,0),1.5); A=lambda m,f:P.append((m,f)); s=math.sin(t*2*math.pi)
    cl=box((0,20,-9),(11,16,1.4),.8,(8,0,0))
    for i in range(4): cl=cut(cl,cap((-9+i*6,1,-9),(-8+i*6,6,-9),1.8,.1))
    A('cloth',cl); [A('iron',cap((q*8,33,-6),(q*12,46,-9),1.3)) for q in (-1,1)]
    for q in (-1,1): P.extend(horn([(q*4.6,36,8),(q*10,41,8),(q*11,48,10)],2.6,'brass',.4)); A('bone',ell((q*12.2,48,-9.4),(3.2,3,3))); [A('dark',ell((q*12.2+x,48.2,-6.6),(.9,1,.6))) for x in (-1.1,1.1)]
    A('brass',cut(ell((0,33,8),(6.6,5.4,6.4)),box((0,30,9),(9,2.8,9),.2))); A('rune',ell((0,36,13),(1.8,1.8,1)))
    c=V(-15,9,7+s*2); P.extend(claw(c,.8,(.1,-.5,.8),('brass','red','steel'))); return P
ALL.update(chomper=(chomper,.58),tusker=(tusker,.66),rocketeer=(rocketeer,.54),shaman=(shaman,.58),burner=(burner,.6),frostback=(frostback,.6),magnet=(magnet,.58),siege=(siege,.62),twohead=(twohead,.62),sneak=(sneak,.56),warlord=(warlord,.62))
