from big import *; import clan as OLD
pine,rock,wreck=OLD.pine,OLD.rock,OLD.wreck
def hexa(a,b,r,rd=.3):                                    # six sided bar
    a=V(*a); b=V(*b); d=b-a; l=np.sqrt(d@d); u=d/l; e=np.cross(u,V(.31,.12,1) if abs(u[2])<.9 else V(0,1,0)); e/=np.sqrt(e@e); g=np.cross(u,e); D=[e*math.cos(k*1.0472)+g*math.sin(k*1.0472) for k in range(3)]
    def f(p): q=p-(a+b)/2; return np.maximum(np.max([np.abs(q@k) for k in D],0)-r,np.abs(q@u)-l/2)-0*rd
    return f
def base(r=8,lights=6):                                   # armoured landing pad, lit from inside
    P=[('dark',hexa((0,0,0),(0,2,0),r+.8)),('steel',hexa((0,1.6,0),(0,3.6,0),r-.4)),('blue',hexa((0,3.2,0),(0,4.4,0),r-2.6))]
    return P+[('rune',box((math.cos(a)*(r-.1),2.6,math.sin(a)*(r-.1)),(1.1,.55,1.1),.2)) for a in np.arange(.52,6.7,1.047)]
def yoke(P,h=11):                                         # turning mount
    A=lambda m,f:P.append((m,f)); A('dark',cyl((0,3,0),(0,h-3,0),3,.4)); [A('blue',box((q*4.6,h-1.6,0),(1.1,4.4,3.4),.5,(0,0,-q*6))) for q in (-1,1)]; [A('brass',cyl((q*5.4,h,0),(q*6.2,h,0),1.5)) for q in (-1,1)]
def bolt():                                               # railgun: two long rails, light between
    P=base(); yoke(P); A=lambda m,f:P.append((m,f)); A('steel',box((0,11.4,-3),(3.6,3.4,5.4),1)); A('cer',box((0,14,-3.4),(3.2,1.4,5.2),.5,(6,0,0)))
    for y in (-1.7,1.7): A('steel',box((0,11.6+y,10),(1.7,.95,10),.3)); 
    A('rune',box((0,11.6,9.4),(1.1,.8,9.6),.3)); [A('dark',box((0,11.6,z),(2.4,3,.8),.3)) for z in (4,9.4,14.8)]; A('brass',box((0,11.6,19.4),(2.2,2.9,1),.3)); return P
def chain():                                              # rotary plasma gun
    P=base(); yoke(P); A=lambda m,f:P.append((m,f)); A('cer',melt(1,ell((0,11.6,-2),(4.4,4,5)),box((0,11.6,0),(3.4,3.2,4),1)))
    for i in range(6): a=i*1.047+.3; x,y=math.cos(a)*2.5,math.sin(a)*2.5; A('steel' if i%2 else 'iron',cyl((x,11.8+y,2),(x,11.8+y,17),1.15,.2))
    A('dark',tor((0,11.8,8),3.7,.8)); A('brass',tor((0,11.8,15),3.6,.7)); A('viol',ell((0,11.8,17),(2.2,2.2,1.4))); A('viol',cyl((-7.6,9.6,-3),(-3.6,9.6,-3),2.6,.5)); A('steel',cyl((-8.2,9.6,-3),(-7,9.6,-3),3,.4)); return P
def mortar():                                             # missile rack
    P=base(9); A=lambda m,f:P.append((m,f)); A('dark',cyl((0,3,0),(0,8,0),3.6,.4)); R0=(-38,0,0); R1=rotm(*R0); c=V(0,13.5,0); A('cer',box(c,(7.4,5.4,7),.8,R0)); A('steel',box(c+R1@V(0,0,6.6),(7.8,5.8,.9),.4,R0)); A('steel',box(c+R1@V(0,5.4,-1),(5,.7,4),.3,R0)); A('rune',box(c+R1@V(0,6,-1),(3.4,.4,.8),.2,R0))
    for x in (-4.6,0,4.6):
        for y in (-2.5,2.5): A('dark',cyl(c+R1@V(x,y,5),c+R1@V(x,y,7.7),2.05,.2)); A('red' if (x+y)%2>1 else 'snow',cap(c+R1@V(x,y,6.6),c+R1@V(x,y,9),1.35,.35))
    return P
def frost():                                              # cryo thrower: tanks and a cold lens
    P=base(); yoke(P); A=lambda m,f:P.append((m,f)); A('steel',box((0,11.4,-1),(3.4,3.4,4.4),1)); [A('ice',cap((q*3,12,-6),(q*3,18.4,-7),2.4)) for q in (-1,1)]; [A('steel',tor((q*3,14,-6.4),2.5,.6,(82,0,0))) for q in (-1,1)]
    A('steel',cyl((0,11.6,3),(0,11.6,9),2.2,.3)); A('blue',cyl((0,11.6,8),(0,11.6,13),2.4,.3,2.2,4.6)); A('ice',ell((0,11.6,11.4),(3,3,2.4))); A('ice',OLD.crys((0,11.6,11),(0,12.6,19),1.7)); [A('ice',OLD.crys((q*1.6,11,11),(q*4.4,12,16.6),1)) for q in (-1,1)]; return P
def storm():                                              # arc pylon
    P=base(7.4); A=lambda m,f:P.append((m,f)); A('dark',hexa((0,3,0),(0,10,0),3.2)); A('steel',cyl((0,9,0),(0,25,0),1.7,.3,0,1.2)); [A('brass',tor((0,y,0),r,.85,(90,0,0))) for y,r in ((11,4.2),(14.4,3.7),(17.8,3.2),(21,2.7))]
    A('rune',ell((0,27.6,0),3)); 
    for a in (.5,2.6,4.7): x,z=math.cos(a),math.sin(a); A('blue',melt(.6,cap((x*3.4,8,z*3.4),(x*6.6,17,z*6.6),1.3,1),cap((x*6.6,17,z*6.6),(x*5.2,26,z*5.2),1,.4)))
    return P
def flame():                                              # fusion torch
    P=base(); yoke(P); A=lambda m,f:P.append((m,f)); A('red',box((0,11.4,-1),(3.6,3.6,4.6),1.2)); A('steel',box((0,14.8,-1),(2.6,.8,3.6),.3)); [A('brass',cap((q*2.7,10,-6.6),(q*2.7,16.6,-6.6),2.3)) for q in (-1,1)]; A('dark',cyl((0,11.6,3),(0,11.6,9),2.8,.3)); A('steel',cyl((0,11.6,8.4),(0,11.6,14),3,.3,2,3.7)); A('lamp',ell((0,11.6,11),(2.6,2.6,2.6))); A('glow',cap((0,11.6,12),(0,11.6,18),2,.4)); [A('glow',box((0,11.6,z),(2.95,1,.5),.2)) for z in (4.8,6.8)]; return P
def rune():                                               # ward stone, now a shield caster
    P=base(6.4); A=lambda m,f:P.append((m,f)); A('blue',cut(box((0,15,0),(3.6,11,2.6),.8),box((0,16,2.6),(1.9,8,1.2),.3))); A('rune',box((0,16,1.5),(1.8,7.8,.6),.2)); [A('dark',box((0,y,2.2),(2,.45,.5),.1)) for y in (11,14,18,21)]
    [A('steel',box((q*4.6,13,0),(.8,7.6,2.2),.4,(0,0,-q*5))) for q in (-1,1)]; A('brass',box((0,26.4,0),(2.4,.8,2),.3)); A('rune',ell((0,30,0),1.9)); A('brass',tor((0,30,0),3.5,.55,(72,0,18))); return P
def marine(c=(0,0,0),s=1.,cl='blue',arm='axe',t=0.):      # a heavy warrior in sealed armour
    P=[]; O=V(*c); T=lambda x,y,z:O+V(x,y,z)*s; A=lambda m,f:P.append((m,f)); w=math.sin(t*6.283); ot='brass'
    for q in (-1,1):
        l=max(0,w*q)*1.7; A('dark',cap(T(q*2.4,7.4,0),T(q*2.9,4+l,.4),1.7*s)); A(cl,box(T(q*3,3.4+l,.9),(2*s,2.7*s,2.1*s),.8*s)); A('steel',box(T(q*3.1,1+l,1.3),(2.3*s,1.1*s,3*s),.7*s)); A(ot,ell(T(q*3,5.8+l,2.6),(1.3*s,1.1*s,.8*s)))
    A('dark',ell(T(0,8.4,0),(3.8*s,2*s,2.8*s))); A(cl,melt(1*s,box(T(0,12,0),(4.4*s,3.4*s,3.2*s),1.4*s),ell(T(0,13,1.4),(4*s,2.6*s,2.8*s)))); A('steel',box(T(0,10,3.2),(2.4*s,1.3*s,.8*s),.4*s)); A('rune',box(T(0,13,4.2),(1.1*s,1.1*s,.5*s),.2*s,(0,0,45))); A(ot,box(T(0,8.6,2.9),(2.8*s,.7*s,.7*s),.3*s))
    A('steel',box(T(0,14,-4),(3.9*s,3.6*s,1.8*s),.7*s)); [A('dark',cyl(T(q*2.4,16,-4.4),T(q*2.8,19.4,-5),1.2*s,.2)) for q in (-1,1)]; [A('rune',ell(T(q*2.8,19.5,-5),.9*s)) for q in (-1,1)]      # power pack
    A('snow',cut(ell(T(0,15.4,-.6),(5.2*s,1.5*s,4*s)),box(T(0,15,4),(2.4*s,3*s,2*s),.1)))               # the one scrap of fur
    A('cer',melt(.7*s,ell(T(0,18,.4),(2.5*s,2.7*s,2.8*s)),box(T(0,16.8,1.8),(1.6*s,1.5*s,1.9*s),.6*s))); A('steel',box(T(0,16.1,3.2),(1.2*s,1*s,.9*s),.3*s)); A('rune',box(T(0,18.1,2.9),(2.2*s,.62*s,.6*s),.2*s)); A(ot,box(T(0,20.4,-.2),(.5*s,1.2*s,2.8*s),.2*s))
    for q in (-1,1): sh=cut(ell(T(q*6,14.6,0),(3.5*s,3.5*s,3.7*s)),box(T(q*5,10.6,0),(6*s,2.2*s,5*s),.1));  A('cer',sh); A(ot,both(fat(sh,.35*s),box(T(q*6,13,0),(5*s,.75*s,5*s),.1)))
    A('dark',cap(T(6.4,12.4,0),T(7,9,2.4),1.4*s)); A(cl,cap(T(7,9,2.4),T(6.6,8.6,5),1.7*s))
    if arm=='axe':
        A('steel',cap(T(6.8,3,6.4),T(7.2,19,4.6),.7*s)); A('steel',box(T(7.2,18,4.7),(1.2*s,2.8*s,1.1*s),.3)); A('rune',cut(box(T(9.4,18.2,4.7),(2*s,3.2*s,.5*s),.2),ell(T(8.6,21.9,4.7),(1.9*s,2.2*s,3*s))))
        A('dark',cap(T(-6.4,12.4,0),T(-6.8,9,3),1.4*s)); A(ot,hexa(T(-6.6,9.6,4.4),T(-6.8,9.6,5.2),4.4*s)); A(cl,hexa(T(-6.6,9.6,4.6),T(-6.9,9.6,5.9),3.6*s)); A('rune',ell(T(-6.9,9.6,5.9),1.3*s))
    else:
        A('dark',cap(T(-6.4,12.4,0),T(-4.4,9,4),1.4*s)); A(cl,cap(T(-4.4,9,4),T(1,9.4,7.4),1.6*s)); A('steel',box(T(4.6,9.6,7.4),(1.5*s,1.9*s,5*s),.5*s)); A('dark',cyl(T(4.6,10,12),T(4.6,10,17),1.2*s,.2)); A('rune',ell(T(4.6,10,17),1.1*s)); A('rune',box(T(4.6,11.6,8),(.7*s,.4*s,2.6*s),.2)); A('red',box(T(4.6,6.8,7),(.9*s,1.6*s,1.3*s),.3))
    return P
def rifle():                                              # lance tower: a marksman on a gantry
    P=[('dark',hexa((0,0,0),(0,1.8,0),7.4))]; A=lambda m,f:P.append((m,f)); A('steel',hexa((0,1.4,0),(0,16,0),2.4)); [A('blue',cap((math.cos(a)*6.6,1,math.sin(a)*6.6),(math.cos(a)*2,14,math.sin(a)*2),1.1)) for a in (.5,2.6,4.7)]; [A('rune',box((0,y,2.3),(1.2,.6,.5),.2)) for y in (5,9)]
    A('blue',hexa((0,16,0),(0,18,0),8)); A('steel',hexa((0,17.6,0),(0,18.4,0),6.6)); A('cer',box((0,20.4,6.8),(5,2.4,.8),.4,(-10,0,0))); A('brass',box((0,22.4,7),(5,.5,.9),.2,(-10,0,0))); P+=marine((-2,18.4,-1.4),.62,'blue','x')[:-6]
    A('steel',cyl((2.6,27,-3),(2.6,27,20),1.3,.2)); A('dark',box((2.6,26.4,0),(1.6,1.9,4.4),.5)); A('ruby',box((2.6,28.2,6),(.6,.5,8),.2)); A('brass',cyl((2.6,27,18),(2.6,27,21),2,.3)); A('ruby',ell((2.6,27,21.6),1.5)); return P
def torch():                                              # beacon
    return [('dark',hexa((0,0,0),(0,1.4,0),2.6)),('steel',cyl((0,1,0),(0,11,0),1,.2)),('blue',box((0,11.6,0),(1.8,.8,1.8),.3)),('lamp',ell((0,14.4,0),(1.8,2.6,1.8))),('blue',box((0,17.4,0),(1.8,.7,1.8),.3))]
def hall():                                               # the fallen warship, dug in and turned into a stronghold
    P=[]; A=lambda m,f:P.append((m,f))
    hull=melt(3,box((0,14,-2),(28,8,13),4),box((0,22,-4),(19,6,10),3),box((0,8,2),(33,6,11),3)); A('blue',hull)
    for q in (-1,1):                                       # swept armoured wings, engines
        A('cer',box((q*31,13,3),(9,2.2,11),.8,(0,q*18,q*-16))); A('blue',box((q*38,15,5),(3.4,9,8),1,(-14,q*14,-q*12))); A('brass',box((q*39.4,23,3.4),(1,1.2,7),.3,(-14,q*14,-q*12))); A('rune',box((q*39.6,14,11.4),(.8,5,1),.3,(-14,q*14,-q*12)))
        A('dark',cyl((q*24,19,-13),(q*24,19,-4),6,1)); A('steel',cyl((q*24,20,-15),(q*24,30,-17),4.4,.8,2.6,5.4)); A('rune',ell((q*24,30,-17),(3.4,1.4,3.4)))
        A('steel',box((q*15.4,12,12.6),(5.4,7,1.6),.6,(-8,q*8,0))); A('dark',box((q*15.4,14.6,13.6),(4,1.5,1.4),.4,(-8,q*8,0))); [A('lamp',box((q*15.4+x,14.6,14.6),(.9,.8,.7),.2)) for x in (-2.6,0,2.6)]; [A('brass',box((q*15.4,y,14),(5.2,.5,.6),.2,(-8,q*8,0))) for y in (6.4,18)]
        A('blue',box((q*10.4,9,17),(2.6,10,5),1,(-6,0,-q*7))); A('brass',box((q*10.8,18.6,17),(2.9,.9,5.4),.3,(-6,0,-q*7))); A('rune',box((q*10,8,22),(.7,6,.6),.2,(-6,0,-q*7)))
        A('dark',box((q*8,33.4,-2),(1.4,3,5),.4)); A('steel',cyl((q*14,27,2),(q*14,30.6,2),3.4,.6)); A('dark',box((q*14,32,2),(2.8,2,3.2),.8)); [A('steel',cyl((q*14+x,32,4),(q*14+x,33,14),.95,.2)) for x in (-1.4,1.4)]
    A('steel',box((0,8,14.6),(8.4,9.4,3),.8)); A('dark',box((0,7.6,17.4),(6.6,7.8,.8),.3)); A('lamp',box((0,7,18),(5,6.6,.5),.2)); A('dark',box((0,7,18.4),(.5,7,.4),.1)); [A('steel',box((0,y,18.5),(5.4,.5,.4),.1)) for y in (4,10)]
    A('cer',box((0,19.4,14),(9,2.4,5),.8,(12,0,0))); A('brass',box((0,17.4,18.6),(8.4,.6,.8),.2)); A('rune',hexa((0,20.6,17),(0,21,19.4),2))
    A('steel',box((0,29.6,-3),(10,4,7),1.6)); A('dark',box((0,31,3.4),(8,1.7,1.4),.5)); A('rune',box((0,31,4.4),(7.2,.95,.7),.3)); A('blue',box((0,34.6,-3),(8,1.6,6),.7)); A('brass',box((0,36.2,-3),(1,1,6),.3))    # bridge
    A('steel',cyl((0,36,-5),(0,50,-5),1,.2)); [A('steel',box((0,y,-5),(w,.5,.6),.2)) for y,w in ((41,4),(45,2.6))]; A('glow',ell((0,51,-5),1.5)); A('steel',ell((5,39,-6),(3,3,1.3)))
    P+=plate((-20,21.4,5),(6,3.4,.7),(-50,0,8),'red','brass',.8)+plate((21,21.6,4),(5,3,.7),(-50,0,-9),'steel','brass',.8)      # patches from the crash
    A('steel',box((0,.4,23),(9.4,1,5.4),.4,(4,0,0))); [A('haz',box((q*8.6,1,23),(1,1,5.4),.3,(4,0,0))) for q in (-1,1)]; return P
