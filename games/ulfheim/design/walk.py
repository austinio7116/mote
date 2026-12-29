# How they walk. The sculptures stand still in horde.py, horde2.py, big.py and idols.py; here they get strides, weight and swing.
# t goes 0..1 over two steps. A foot is planted for half of it and is pushed back, then it swings forward in the air.
from idols import *; import horde,horde2,big; from horde import *; from horde2 import tri,move,shield as _sh
TAU=2*math.pi
def turn(P,rot=(0,0,0),d=(0,0,0),piv=(0,0,0)):
    R=rotm(*rot); d=V(*d); piv=V(*piv); return [(m,(lambda f:lambda p:f((p-piv-d)@R+piv))(f)) for m,f in P]
def foot(q,t,S,lift): a=TAU*(t+(.5 if q>0 else 0)); return S*math.cos(a),lift*max(0,-math.sin(a))
def legs(t,hip,ft,S,lift,r,mat='hide',bob=0,shoe=None,knee=1.6):
    P=[]
    for q in (-1,1):
        z,l=foot(q,t,S,lift); h=V(q*hip[0],hip[1]+bob,0); f=V(q*ft[0],ft[1]+l,z); k=(h+f)/2+V(q*.4,.4,knee+l*.5); P+=[(mat,cap(h,k,r,r*.92)),(mat,cap(k,f,r*.92,r*.8))]; P+=shoe(q,l,z,k) if shoe else []
    return P
def sway(t,bob,roll,twist=0): a=TAU*t; return bob*abs(math.sin(a)),(0,twist*math.cos(a),roll*math.sin(a))
def body(P,t,bob,roll,twist=0,pitch=0,piv=(0,6,0)): b,r=sway(t,bob,roll,twist); return turn(P,(pitch,r[1],r[2]),(0,b,0),piv)
def cut_legs(f,*a,**k): horde.LEG[0]=0; P=f(*a,**k); return P[horde.LEG[0]:]
def boots(q,l,z,k): return [('dark',box((q*5.2,1.4+l,z+1.6),(2.5,1.4,3.8),.9)),('rust',cap(k,(q*5,2.6+l,z),2.2,2.5)),('iron',ell(k+V(0,0,1.8),(1.9,1.8,1)))]
def brute_(t=0.,wp='cleaver'): b,_=sway(t,1.6,6); return legs(t,(3.6,9),(5,3.4),4.4,3.6,2.6,bob=b,shoe=boots)+body(cut_legs(brute,t,wp),t,1.6,6,9)
def shield_(t=0.): b,_=sway(t,1.3,4); return legs(t,(3.6,9),(5,3.4),3.6,3,2.6,bob=b,shoe=boots)+body(cut_legs(_sh,t),t,1.3,4,5)
def drum_(t=0.): b,_=sway(t,1.4,6); return legs(t,(3.6,9),(5,3.4),3.6,3,2.6,bob=b,shoe=boots)+body(cut_legs(horde2.drummer,t),t,1.4,6,4)
def clad_(t=0.):
    b,_=sway(t,1.3,6); sh=lambda q,l,z,k:[('iron',box((q*6.4,2+l,z+1.6),(4,2,5),.9)),('steel',box(k+V(q*.4,-.6,2.6),(2.8,2.8,.9),.4,(-14,0,0)))]
    return legs(t,(4.6,9),(6,4.4),4,3.4,3,'dark',b,sh)+body(cut_legs(horde2.ironclad,t),t,1.3,6,8)
def imp_(t=0.,k=0):                                        # bounds along, blade up and down
    a=TAU*t; b=3.4*abs(math.sin(a)); P=[]
    for q in (-1,1): z,l=foot(q,t,4.4,3.4); P+=[('hide',cap((q*3.4,6+b,0),(q*4,1.4+l+b*.3,z),2.1,1.8)),('hide',ell((q*4.1,1.2+l+b*.3,z+1.4),(1.8,1.1,2.4)))]
    return P+turn(cut_legs(imp,t,k),(-5+7*math.cos(2*a),10*math.cos(a),9*math.sin(a)),(0,b,0),(0,4,0))
def chomp_(t=0.):                                          # gallops: gathers under itself, then throws itself out long
    a=TAU*t; y=3.6*max(0,math.sin(a)); pit=-11*math.cos(a); P=turn(cut_legs(horde2.chomper,0),(pit,0,0),(0,y,2.2*math.cos(a)),(0,9,-3)); st=math.sin(a-.6)
    for q in (-1,1):
        for z0,k in ((4,1),(-10,-1)):
            z=z0+k*7*st+q*1.3; g=y+max(0,math.cos(a)*k)*2.6; hp=V(q*4.6,10.5+y-pit*.02*(z0+3),z0); f=V(q*6.6,1.6+g*.8,z); kn=(hp+f)/2+V(q*1.6,0,-2*k); P+=[('rust',cap(hp,kn,2.6,2)),('rust',cap(kn,f,2,1.5)),('dark',box(f+V(0,-.2,1.5),(1.9,1.1,2.8),.6))]
    return P
def rocket_(t=0.): a=TAU*t; w=math.sin(a); return turn(horde2.rocketeer(t),(9*math.sin(a+.9),0,7*math.cos(a)),(0,2.6*w,0),(0,8,0))+[('glow',ell((0,8+2*w,-19-2.5*(int(t*8)&1)),(2.8,2.8,4+3*(int(t*8)&1))))]
def glider_(t=0.): return turn(horde2.glider(t),(5*math.cos(TAU*t),0,0),(0,-2.4*math.sin(TAU*t),0),(0,14,0))
def wagon_(t=0.): a=TAU*t; return turn(wagon(t),(2.6*math.sin(a),0,3.4*math.cos(a)),(0,1.2*max(0,math.sin(2*a)),0),(0,3,0))
def dread_(t=0.):
    b,_=sway(t,1.6,5); P=[]
    for q in (-1,1):
        z,l=foot(q,t,5,4.2); h=V(q*7,16+b,0); k=V(q*9.4,9.6+l*.8,z*.5+3); f=V(q*9.8,4+l,z+.6)
        P+=[('dark',cap(h,k,3.2)),('dark',cap(k,f,3)),('steel',cap(h+V(-q*1.6,-1,3),f+V(-q*2.6,2,4),1.1)),('brass',cyl(k-V(3.5,0,0),k+V(3.5,0,0),1.9)),('iron',box((q*9.8,2+l,z+2.6),(5,2,6.6),.9)),('rust',box((q*9.8,3.8+l,z+1),(3.6,1,3.6),.4))]+plate(k+V(0,-1.8,3),(3.6,3.8,.8),(-16,q*10,q*5),'red' if q<0 else 'haz',None)
        for i in (-1,1): P+=horn([(q*9.8+i*3,2+l,z+8),(q*9.8+i*3.2,.8+l,z+11.6)],1.6,'steel',.4)
    return P+body(cut_legs(big.dread,t),t,1.6,5,5)
def titan_(t=0.):
    P=[]
    for q in (-1,1):
        z,l=foot(q,t,7,6); c=V(q*14.6,l,z); P+=[('dark',cap((q*13,18,0),(q*14,8+l,z+2),6)),('iron',box(c+V(0,4,5),(9.4,4,13),1.6)),('red' if q<0 else 'rust',box(c+V(0,8,4),(7.6,1.6,8),.6))]
        for i in (-1,0,1): P+=horn([c+V(i*6,3.6,16),c+V(i*6.2,2,22)],2.7,'steel',.7)
        P+=plate(c+V(0,13,12.6),(7,5,1),(-18,0,q*5),'haz' if q>0 else 'iron','brass',1,n=3)
    b,_=sway(t,1.6,0); return P+turn(cut_legs(big.titan,t),d=(0,b,0))
def idol(f,w,z0,t,m):                                      # the scrap idols: big flat feet, the hull goes up and down; the lean is done when they are drawn
    P=[]
    for q in (-1,1):
        z,l=foot(q,t,6,5.4); c=V(q*w,l,z+z0); P+=[(m[0],box(c+V(0,3.6,0),(8.6,3.6,10),1.4)),(m[1],box(c+V(0,7,-1),(7,1.4,7),.6)),('dark',cap(c+V(0,8,-3),(q*w*.8,20,0),5.4))]
        for i in (-1,0,1): P+=horn([c+V(i*5.4,3,9),c+V(i*5.8,1.6,14.4)],2.4,'steel',.6)
    b,_=sway(t,1.6,0); return P+turn(cut_legs(f,t),d=(0,b,0))
def bell_(t=0.): return idol(bell,12,9,t,('iron','red'))
def pot_(t=0.): return idol(pot,12,6,t,('iron','rust'))
def tower_(t=0.): return idol(tower,13,8,t,('iron','haz'))
def jaw_(t=0.): return idol(jaw,13,6,t,('iron','red'))
# ---- the second half of the horde
def kin(f,b=1.6,r=6,k=1.,**a):                             # those built on the brute walk like him
    def g(t=0.): d,_=sway(t,b,r); return move(legs(t,(3.6,9),(5,3.4),4.4,3.6,2.6,a.get('skin','hide'),d,boots),(0,0,0),k)+body(cut_legs(f,t),t,b*k,r,8)
    return g
burner_=kin(horde2.burner,skin='rust'); frostback_=kin(horde2.frostback,r=7,skin='ice'); twohead_=kin(horde2.twohead,k=1.22); warlord_=kin(horde2.warlord,b=1.8,r=5,k=1.5)
def mole_(t=0.): a=TAU*t; return turn(horde2.mole(t),(4*math.cos(2*a),7*math.cos(a),8*math.sin(a)),(0,1.4*abs(math.sin(a)),0),(0,3,0))
def mechanic_(t=0.):
    b,_=sway(t,1.6,7); sh=lambda q,l,z,k:[('dark',box((q*3.8,1.3+l,z+1.6),(2,1.3,3.2),.7))]; return legs(t,(2.6,9),(3.7,2.6),4,3.4,1.9,'hide',b,sh)+body(cut_legs(horde2.mechanic,t),t,1.6,7,8)
def hop(f):                                                # an imp under a load: it staggers
    def g(t=0.):
        a=TAU*t; P=[]; b=1.8*abs(math.sin(a))
        for q in (-1,1): z,l=foot(q,t,4.4,3.6); P+=[('hide',cap((q*3.4,6+b,0),(q*4,1.4+l,z),2.1,1.8)),('hide',ell((q*4.1,1.2+l,z+1.4),(1.8,1.1,2.4)))]
        return P+turn(cut_legs(f,t),(4*math.cos(2*a),0,10*math.sin(a)),(0,b,0),(0,3,0))
    return g
bomber_=hop(horde2.bomber); runner_=hop(horde2.runner)
def carrier_(t=0.): b,_=sway(t,1.6,5); n=cut_legs(horde2.carrier,t); P=horde2.carrier(t); return P[:len(P)-len(n)]+body(n,t,1.6,6,4)
def tusker_(t=0.): return turn(horde2.tusker(t),(2.4*math.cos(2*TAU*t),0,3.6*math.sin(TAU*t)),(0,.8*abs(math.sin(TAU*t)),0),(0,0,0))
def shaman_(t=0.): a=TAU*t; return turn(horde2.shaman(t),(0,9*math.cos(a),7*math.sin(a)),(0,1.4*abs(math.sin(a)),0),(0,1,0))
def sneak_(t=0.): a=TAU*t; return turn(horde2.sneak(t),(5*math.sin(2*a),8*math.cos(a),0),(0,0,1.6*math.sin(2*a)),(0,2,0))
def blimp_(t=0.): a=TAU*t; return turn(horde2.blimp(t),(4*math.sin(a),0,6*math.cos(a)),(0,1.4*math.sin(a),0),(0,28,0))
def jolt(f): return lambda t=0.: turn(f(t),(2.6*math.sin(TAU*t),0,3.2*math.cos(TAU*t)),(0,.9*max(0,math.sin(2*TAU*t)),0),(0,3,0))
digger_=jolt(horde2.digger); magnet_=jolt(horde2.magnet); siege_=jolt(horde2.siege)
# ---- ours, who leave their places
import arms2,clan2
def walker_(t=0.):
    P=[]; b,_=sway(t,1.4,4)
    for q in (-1,1):
        z,l=foot(q,t,4.4,3.8); h=V(q*5,12+b,0); k=V(q*7,7.4+l*.8,z*.5+2.6); f=V(q*7.2,2.6+l,z+.6); P+=[('dark',cap(h,k,2.7)),('blue',box((k+f)/2+V(0,.6,.4),(2.7,3.2,2.8),.9)),('steel',box((q*7.4,1.3+l,z+2.4),(3.6,1.3,5),.7)),('brass',ell(k+V(0,.4,1.8),(1.6,1.4,1)))]
    return P+body(arms2.walker()[8:],t,1.4,4,5)
def man_(t=0.): a=TAU*t; return turn(clan2.marine(arm='gun',t=t),(3,6*math.cos(a),6*math.sin(a)),(0,1.2*abs(math.sin(a)),0),(0,0,0))
