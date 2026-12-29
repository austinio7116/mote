# What each weapon turns into at its second upgrade: two ways each. Built on the weapons of clan2.py.
from clan2 import *
def paint(P,**m): return [(m.get(k,k),f) for k,f in P]
def L(P): return P,lambda m,f:P.append((m,f))
def bolt1():                                               # LINE SHOT: rails half as long again, coils all along
    P,A=L(bolt()); [A('steel',box((0,11.6+y,18),(1.9,1,13),.3)) for y in (-1.9,1.9)]; A('rune',box((0,11.6,18),(1.3,1,12.6),.3))
    [A('blue',tor((0,11.6,z),3.9,.9)) for z in (9,16,23,29)]; A('brass',box((0,11.6,31.4),(2.6,3.4,1),.3)); A('blue',box((0,15,-5),(2.2,2.6,4.4),.6)); return P
def bolt2():                                               # CRACKER: a short fat hammer of a gun
    P,A=L(paint(bolt()[:-6],rune='lamp')); A('iron',cyl((0,11.6,2),(0,11.6,15),4.4,.8)); A('haz',cyl((0,11.6,11.4),(0,11.6,15.6),5.6,.6)); A('dark',cyl((0,11.6,15),(0,11.6,16.6),4.2,.4,2.6)); A('lamp',ell((0,11.6,15),(2.8,2.8,1.4)))
    [A('brass',cyl((q*5,14.6,-4),(q*5,14.6,8),1.6,.3)) for q in (-1,1)]; A('iron',box((0,15.4,-3),(4,2,5),.6)); return P
def chain1():                                              # OVERHEAT: barrels red hot, fins and pipes to cool them
    P,A=L(paint(chain(),viol='lamp')); [A('glow',cyl((math.cos(i*1.047+.3)*2.6,11.8+math.sin(i*1.047+.3)*2.6,9),(math.cos(i*1.047+.3)*2.6,11.8+math.sin(i*1.047+.3)*2.6,19),1.35,.2)) for i in range(6)]
    [A('red',box((0,17+k*.3,-6+k*2.6),(4.4-k*.5,2.2,.6),.2)) for k in range(4)]; [A('dark',cyl((q*5,12,-6),(q*6.4,19,-8),1.4,.3)) for q in (-1,1)]; [A('glow',ell((q*6.4,19.2,-8),1.2)) for q in (-1,1)]; return P
def chain2():                                              # SPLASH: a globe of plasma in the muzzle
    P,A=L(chain()); A('viol',ell((0,11.8,18.4),(4.4,4.4,4.2))); [A('brass',cap((math.cos(a)*4.2,11.8+math.sin(a)*4.2,12),(math.cos(a)*4.6,11.8+math.sin(a)*4.6,20),.9,.5)) for a in (.8,2.35,3.9,5.5)]
    A('viol',cyl((3.6,9.6,-3),(7.6,9.6,-3),2.8,.5)); A('steel',cyl((7,9.6,-3),(8.4,9.6,-3),3.2,.4)); A('viol',ell((0,17,-3),(2.6,2.8,2.6))); return P
def mortar1():                                             # SWARM: two more racks of little ones
    P,A=L(mortar()); R0=(-38,0,0); R1=rotm(*R0); c=V(0,13.5,0)
    for q in (-1,1):
        k=c+R1@V(q*10.4,1.4,0); A('blue',box(k,(3.4,5,5.4),.6,R0))
        for x in (-1.6,1.6):
            for y in (-3,0,3): A('lamp',cap(k+R1@V(x,y,5),k+R1@V(x,y,7),1.15,.3))
    A('steel',box(c+R1@V(0,7,0),(9,.8,3),.3,R0)); return P
def mortar2():                                             # BIG ONE: one enormous rocket on a ramp
    P=base(9); A=lambda m,f:P.append((m,f)); A('dark',cyl((0,3,0),(0,8,0),4.4,.4)); u=V(0,.72,.69); c=V(0,12,-2); A('steel',box((0,10.5,-1),(3.4,1,9),.4,(-46,0,0))); [A('brass',box((q*3.6,11.5,0),(.8,1.8,8),.3,(-46,0,0))) for q in (-1,1)]
    o=c+V(0,2.4,-2.2); A('cer',cyl(o-u*7,o+u*8,4.6,.6)); A('red',cap(o+u*8,o+u*14.4,4.4,.7)); A('haz',cyl(o+u*3,o+u*5,4.9,.3)); A('dark',cyl(o-u*9,o-u*7,3.4,.3)); [A('red',box(o-u*6+V(math.cos(a)*5,0,0)+V(0,.69,-.72)*math.sin(a)*5,(1.6,2.6,1.6),.3,(-46,0,0))) for a in (0,1.57,3.14)]; return P
def frost1():                                              # DEEP FREEZE: one great spear of ice
    P,A=L(frost()); A('ice',OLD.crys((0,11.6,10),(0,13,30),2.6)); [A('ice',OLD.crys((q*2,11.6+w,10),(q*5.6,12.4+w*2.4,21),1.3)) for q,w in ((-1,1),(1,1),(-1,-1),(1,-1))]; [A('ice',OLD.crys((q*3,17,-7),(q*4.6,25,-9),1.6)) for q in (-1,1)]; return P
def frost2():                                              # BLIZZARD: a turbine that blows cold all round
    P=base(); A=lambda m,f:P.append((m,f)); A('steel',cyl((0,3,0),(0,13,0),3,.4)); A('blue',cyl((0,8,0),(0,10.4,0),5,.5)); A('ice',ell((0,17,0),(4.4,4.6,4.4)))
    for i in range(6): a=i*1.047+.2; x,z=math.cos(a),math.sin(a); A('steel',cap((x*3.4,16,z*3.4),(x*8.4,18.4,z*8.4),1.2,.8)); A('ice',ell((x*9,18.8,z*9),(2.2,2.2,2.2)))
    A('brass',tor((0,14,0),4.6,.8,(90,0,0))); A('ice',OLD.crys((0,20,0),(0,28,0),1.8)); return P
def flame1():                                              # WILDFIRE: three mouths
    P,A=L(flame())
    for q in (-1,1): A('dark',cap((q*2.4,11.6,4),(q*6.4,11.6,9),1.9)); A('steel',cyl((q*6.2,11.6,8.6),(q*8.6,11.6,14),2.4,.3,1.6,3)); A('glow',cap((q*7.6,11.6,12),(q*9.4,11.6,17),1.7,.4))
    A('red',box((0,16.6,-6),(5.6,2,1.4),.5)); return P
def flame2():                                              # MELTER: a long thin lance of white fire
    P,A=L(paint(flame(),red='cer',lamp='snow')[:-4]); A('steel',cyl((0,11.6,6),(0,11.6,20),1.8,.3)); [A('brass',tor((0,11.6,z),2.6,.7)) for z in (9,12.6,16.2)]; A('snow',cap((0,11.6,19),(0,11.6,25),1.7,.3)); A('lamp',ell((0,11.6,20.6),(2.3,2.3,1.6))); A('cer',ell((0,16.6,-3),(3.4,3.2,4))); return P
def rifle1():                                              # EXECUTIONER: two barrels, a red cloak
    P,A=L(rifle()); A('steel',cyl((2.6,30.6,-1),(2.6,30.6,20),1.3,.2)); A('ruby',ell((2.6,30.6,21.6),1.7)); A('brass',box((2.6,28.8,17),(1.2,3.4,1.2),.3)); A('red',box((-2.4,24,-6.4),(5,7.4,.9),.5,(10,0,0))); [A('steel',cap((-2+q*3,33,-2),(-2+q*5,38,-3),1.1,.3)) for q in (-1,1)]; return P
def rifle2():                                              # SPOTTER: a dish that never loses sight
    P,A=L(paint(rifle(),ruby='rune')); A('steel',cap((-6,18,-4),(-7.4,33,-5),1.1)); A('cer',cut(ell((-7.4,35,-4),(5.6,5.6,2.6)),ell((-7.4,35,-1),(5.4,5.4,3)))); A('rune',ell((-7.4,35,-1.4),(1.7,1.7,1.7))); return P
def storm1():                                              # OVERLOAD: one swollen globe
    P,A=L(paint(storm(),rune='lamp')); A('lamp',ell((0,29,0),5)); [A('iron',cap((math.cos(a)*5,25,math.sin(a)*5),(math.cos(a)*7.6,32,math.sin(a)*7.6),1.2,.4)) for a in (.5,2.6,4.7)]; A('brass',tor((0,25,0),4.2,1,(90,0,0))); return P
def storm2():                                              # LONG CHAIN: taller, with three small globes on arms
    P,A=L(storm()); A('steel',cyl((0,26,0),(0,38,0),1.3,.3)); A('rune',ell((0,39,0),2.6))
    for a in (-.3,1.8,3.9): x,z=math.cos(a),math.sin(a); A('steel',cap((0,33,0),(x*7,35,z*7),.9)); A('rune',ell((x*8,35.4,z*8),2.2))
    return P
def rune1():                                               # WAR DRUM: hammers on both sides
    P,A=L(paint(rune(),rune='lamp'))
    for q in (-1,1): A('red',cyl((q*4.4,12,0),(q*10,12,0),4.6,.6)); A('brass',tor((q*10,12,0),4.4,.8,(0,90,0))); A('bone',cyl((q*9.8,12,0),(q*10.6,12,0),4,.3))
    return P
def rune2():                                               # LONG EYE: a great lens
    P,A=L(rune()[:-3]); A('brass',tor((0,30,0),6.4,1.3)); A('rune',ell((0,30,0),(5.2,5.2,1.6))); A('snow',ell((-1.6,31.8,1.6),(1.3,1.3,.6))); A('steel',box((0,24.6,0),(2.6,1.6,2),.4)); return P
