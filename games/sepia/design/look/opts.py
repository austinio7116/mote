# Second round: several answers each for the eel, the pearl, the home and the coral.
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import creat as K, scene as Z, numpy as np, math
from creat import hx,TAU,S,C,NF,PUP
from scipy import ndimage as ni
DK=hx('0a0818 141026 221a3a'); RK=hx('1a1630 2a2448 403864 5c5286 8278ac')
def eel(kind,a,f):
    t=f/NF*TAU; m=K.M(a); r=np.random.RandomState(4)
    for i in range(7): q=math.radians(-8+i*32.5); m.ell(C(q)*5.3,4.2+S(q)*4.3,1.9+r.rand()*.7,1.6+r.rand()*.6,1,z=-3.4,h=1.6,rot=q)       # stones round the back of the hole only
    m.ell(0,4.0,5.0,4.3,2,z=-3.3,h=.3,bias=-.4)
    sw=S(t)*1.5; q=np.linspace(0,1,17); P=[(sw*k*k-1.1*S(t+1.4)*S(k*math.pi),5.6-13.6*k) for k in q]; br=.22*S(t*2)
    R=np.interp(q,[0,.25,.5,.64,.76,.9,1],[2.5,3.05,2.95+br*.6,3.5+br,3.6,2.7,1.6]); m.tube(P,list(R),3,zs=[-2.4+3.6*k for k in q],bias=.04)
    cx=np.interp(-m.ly,[-p[1] for p in P],[p[0] for p in P]); u=m.lx-cx; k=(5.6-m.ly)/13.6; b=m.m==3
    if kind=='A': j=b&(np.abs(u)<.62)&(k<.74); m.m[j]=4                                      # gold, one dark line down its back
    if kind=='B': j=b&(((k*6.2+.25*np.abs(u)/2)%1)<.42)&(k<.93); m.m[j]=4                    # banded
    if kind=='C': j=b&((np.abs(u)<.65)&(k<.66)|(k>.86)); m.m[j]=4                             # blue ribbon, yellow nose and crest
    if kind=='D':
        for i in range(13): kk=.10+.80*(i/12); x=np.interp(kk,q,[p[0] for p in P])+(-1,1,0)[i%3]*1.35; y=5.6-13.6*kk; j=b&(np.hypot(m.lx-x,(m.ly-y))<(1.0 if kk<.6 else .62)); m.m[j]=4
    hxx,hy=np.interp(.77,q,[p[0] for p in P]),5.6-13.6*.77
    for g in (-1,1): m.ell(hxx+g*2.5,hy+.1,1.1,1.25,5,z=4.4,h=.9,bias=.35); m.ell(hxx+g*1.75,hy-.3,.85,.95,6,z=5.6,h=.2)
    pal=dict(A=(hx('7a3c10 b86a18 f0a828 ffd454 fff0a0'),hx('4c2010 6c3414')),B=(hx('8c8494 c0bcc8 e8e4ec ffffff ffffff'),hx('2a1024 481c34 6c2c44')),C=(hx('101c74 1c3cb4 2c70f0 58b0ff b8e8ff'),hx('c08010 ffc828 fff08c')),D=(hx('8c7458 c8b088 f0e0b8 fff8e0 ffffff'),hx('1c1024 301c34')))[kind]
    return m.out([RK,DK,pal[0],pal[1],hx('ff9c30 ffe470') if kind in 'BD' else hx('ffffff ffffff'),PUP],strong=(5,6))[0]
NV=hx('0c1838 182c5c 28508c 4488bc'); TQ=hx('0c5c8c 1494bc 30d0e0 90f8f0 e8ffff'); PE=hx('a0a4d4 d4d8f4 f8f8ff ffffff'); 
# the shell in the game, pixel by pixel: ten across in a square of fourteen, so you always see what ground it lies on
FAN="""
...LLLL...
.LLRLLRLL.
LLRLLLLRLM
LRLLRRLLRM
LLRLRRLRMP
LLRLRRLRMP
.LRLRRLRP.
.LRkkkkRP.
..kDDDDk..
..PkDDkP..
...PPPP...""".split()
def shell(empty=False,r=0):                      # the pearl: round, its middle two below the middle of the picture; the game paints the light on it
    C_=dict(L='e4bcff',M='b47cf0',D='7038ac',P='8c48c8',k='1c0c38',R='9258cc')
    F=FAN; im=np.zeros((24,24,4),np.uint8); y0,x0=12-len(F)//2,12-len(F[0])//2
    for y,l in enumerate(F):
        for x,c in enumerate(l):
            if c!='.': im[y0+y,x0+x]=hx(C_[c])[0]+(255,)
    if not empty:
        for y in range(24):
            for x in range(24):
                d=math.hypot(x-11.5,y-13.5)
                if d<r: im[y,x]=(236,236,250,255)
                elif d<r+.75 and im[y,x,3]: im[y,x]=hx('3c1c68')[0]+(255,)
    return im
def pearl(kind,f):                                # the bigger ones that were not used
    t=f/NF*TAU; m=K.M(0); o=.5+.5*S(t)
    if kind in 'GHI':                                # one whole scallop: ribs spreading from a narrow hinge, a scalloped edge, two small ears
        hy=8.6; x=m.lx; y=hy-m.ly; th=np.degrees(np.arctan2(x,y)); rr=np.hypot(x,y); W=26.; n=th/W+2.5; fr=n-np.floor(n); lobe=np.sin(np.pi*np.clip(fr,0,1)); edge=(15.6+.35*S(t)-.0016*th**2*1.05)*(.885+.135*np.sqrt(lobe))
        for g in (-1,1): m.fin([(0,5.4),(g*5.0,5.0),(g*5.4,8.2),(0,9.2)],1,z=-.5,bias=-.10+(g<0)*.12)
        k=(rr<edge)&(np.abs(th)<W*2.5)&(y>0); u=rr/edge
        v=.50+.30*(lobe-.55)-.10*(x/10)+.20*(u-.6)+.07*np.cos(rr*1.75)*(u>.35); v=np.where((u>.92),v+.10,v); o1=np.zeros_like(x); z=o1+1
        t_=k&(z>m.z); m.z[t_]=1; m.v[t_]=v[t_]; m.m[t_]=1; rib=k&(np.minimum(fr,1-fr)*np.radians(W)*rr<.46)&(np.abs(th)<W*2.42)&(u>.2); m.m[rib]=5; m.v[rib]=.5
        m.ell(0,3.4,4.5,4.3,3,z=2,h=.2,bias=-.3)
        m.ell(0,3.0,3.6,3.6,4,z=2.5,h=3.6,bias=.10)
        return m.out([dict(G=hx('5c2494 8c48c8 b878ec dcacff fbe8ff'),H=hx('a45c50 dc9078 f8bc9c ffe0c4 fffaec'),I=hx('0c5470 1488a0 30bcc4 7ce8dc dcfff4'))[kind],TQ,DK,PE,dict(G=hx('341060'),H=hx('70283c'),I=hx('083048'))[kind]],strong=(4,))[0]
    if kind in 'DE':                                 # the shell everybody draws: a fan standing open behind, a bowl in front, the pearl between
        P=[(-3.2,2.6)]; n=40
        for i in range(n+1): q=math.pi*(1.04+.92*i/n); w=1+.09*abs(S((q-math.pi/2)*3.0)); P.append((C(q)*8.0*w,-.6+S(q)*(8.4+.4*o)*w))
        m.fin(P+[(3.2,2.6)],1,z=0,bias=.02,rib=lambda x,y:.30*np.cos(np.arctan2(x,5.0-y)*9.0)+.016*(-y))
        m.ell(0,1.3,7.4,4.9,3,z=1,h=.2,bias=-.4)
        P=[(-7.9,3.6)]+[(C(math.pi*(1-i/20))*7.8*(1+.05*abs(S(i*.6))),4.4+S(math.pi*(1-i/20))*4.6) for i in range(21)]+[(7.9,3.6),(4,4.6),(0,5.0),(-4,4.6)]
        m.fin(P,1,z=6,bias=.04,rib=lambda x,y:.26*np.cos(x*1.55)); m.ell(0,.9,3.9,3.9,4,z=2.5,h=3.8,bias=.12)
        return m.out([hx('3c1868 6c30a8 a05ce0 cc94ff f4d8ff') if kind=='D' else hx('7c4430 c07c4c f0b878 ffe4b4 fffbec'),TQ,DK if kind=='D' else hx('30103c 4c1c50'),PE],strong=(4,))[0]
    if kind=='F':                                    # nothing but a pearl, a big one, lying in the dark hollow it has made
        m.ell(0,.8,7.0,6.4,3,z=0,h=.4,bias=-.3); m.ell(0,-.2,5.3,5.3,4,z=1,h=5.2,bias=.06); k=(m.m==4); d=(m.lx*.6+m.ly*.8); m.m[k&(d>1.2)&(d<2.9)]=2; m.m[k&(d>=2.9)]=5
        return m.out([NV,hx('c890e0 e8b4ec ffd8f4'),DK,hx('b8bce4 dce0fc f8f8ff ffffff'),hx('5c84c8 7cb4e4 a4e0f4')])[0]
    if kind=='A':                                    # a giant clam: dark shell, bright blue lips, a pearl between them
        for g in (-1,1):
            P=[]; Q=[]
            for i in range(41): u=-1+i/20; w=S(u*math.pi*2.5+.4)*.95; P.append((u*7.9,g*(1.2+(5.6+.5*o)*math.sqrt(max(0,1-u*u))+w*.55*(1-u*u)))); Q.append((u*6.7,g*(.9+(3.9+.5*o)*math.sqrt(max(0,1-u*u))+w*.7*(1-u*u))))
            m.fin(P+[(7.9,0),(-7.9,0)],1,z=0,bias=-.2,rib=lambda x,y:.22*np.cos(x*2.1)); m.fin(Q+[(6.7,0),(-6.7,0)],2,z=1,bias=-.16,rib=lambda x,y:.34*(np.abs(y)-1.6)/3+.10*np.cos(x*2.4+t))
        m.ell(0,0,5.2,1.9+.4*o,3,z=1.5,h=.2,bias=-.5); m.ell(0,.1,3.9,3.7,3,z=1.8,h=.2,bias=-.3); m.ell(0,-.1,2.9,2.9,4,z=2,h=3,bias=.12); return m.out([NV,TQ,DK,PE],strong=(4,))[0]
    if kind=='B':                                    # an oyster, dark outside, shining inside
        for cy,sg,h in ((-1.4,-1,6.3),(2.0,1,4.9)):
            for r_,mt,z,bi in ((1.0,1,0,-.05),(.80,2,.6,-.02)):
                P=[(C(math.pi*i/26*sg)*7.6*r_*(1+.05*S(i*1.9)),cy*(.9 if mt==2 else 1)+S(math.pi*i/26*sg)*h*r_*(1+.06*S(i*2.3))) for i in range(27)]; m.fin(P,mt,z=z+(sg>0)*.1,bias=bi,rib=(lambda x,y:.18*np.sin(np.hypot(x,y)*2.2)) if mt==1 else (lambda x,y:.22*np.sin(x*.5-y*.4+t)))
        m.ell(0,.8,4.4,4.0,3,z=1.8,h=.2,bias=-.3); m.ell(0,.5,3.3,3.3,4,z=2,h=3,bias=.12); return m.out([NV,hx('5068b0 7090d0 90b4e8 b4d4f8 d8ecff'),DK,PE],strong=(4,))[0]
    for i in range(16): q=i/16*TAU+.1; l=7.2+.5*S(t+i*2.4); m.cap((C(q)*2.5,S(q)*2.5),(C(q)*l,S(q)*l),1.5,.35,1,z0=0,z1=-1,bias=-.08)       # C: a big pearl held by a black urchin
    m.ell(0,0,4.7,4.7,3,z=0,h=.6,bias=-.4); m.ell(0,-.2,4.0,4.0,4,z=1,h=4,bias=.12); return m.out([hx('140c2c 2a1c50 483480 7458b4'),TQ,DK,PE],strong=(4,))[0]
WARM=hx('8c2c14 d86420 ffa838 ffdc74 fffbd8'); CLAY=hx('4c1c1c 7c3424 b05434 dc8050 f8b484 ffe0bc'); 
CAVE=hx('1e1c44 32306a 4c488c 6e68b0 9c96d4 d0ccf2'); 
def home(kind,f):
    t=f/NF*TAU; m=K.M(0); fl=.05*S(t)
    if kind in 'KLM':                                # a hole in the reef seen from straight above: broken rock round it, walls going down in ledges into the dark, open to every side
        x,y=m.lx,m.ly; th=np.arctan2(y,x); rr=np.hypot(x,y); Rh=7.6*(1+.05*np.sin(2*th+.7)+.05*np.sin(5*th+2.1)+.045*np.sin(8*th)); Ro=9.9*(1+.03*np.sin(3*th+1.2)+.04*np.sin(7*th+.4)+.03*np.sin(12*th))
        q=np.random.RandomState(21); no=ni.gaussian_filter(q.randn(*x.shape),4.2); no/=no.std(); n2=ni.gaussian_filter(q.randn(*x.shape),1.8); n2/=n2.std()
        o=np.clip((Ro-rr)/np.maximum(Ro-Rh,.1),0,1); h=2.6*np.sin(np.clip(o,0,1)*math.pi*.62)+.45*no*np.clip(o*2,0,1)+.22*n2                             # the rock swells up to the edge
        dp=np.clip((Rh-rr)/Rh,0,1); st=lambda a,w:1/(1+np.exp(-(dp-a-.03*no)/w)); h=h-3.0*st(.05,.018)-3.0*st(.24,.022)-3.4*st(.42,.025)                      # and falls away in three steps
        gy,gx=np.gradient(h,1/K.SS); l=np.sqrt(gx*gx+gy*gy+1.2); v=.34+.66*(gx*.48+gy*.62+.62)/l; cr=np.abs(((th+.25*np.sin(rr*.9))*7/TAU)%1-.5); ck=(cr<.045)&(rr>Rh+.3)&(o>.12); v[ck]-=.22
        dark=.30*st(.04,.02)+.32*st(.24,.03)+.30*st(.42,.03); v=v*(1-dark)+.02; k=rr<Ro; m.m[k]=1; m.z[k]=0; m.v[k]=v[k]; deep=st(.42,.02)>.5; m.m[deep]=2; m.v[deep]=(.10+.5*np.clip((x+y)/9,0,1))[deep]
        if kind=='L':
            for i,(X,Y) in enumerate(((-3,-1),(1,-3),(2,1),(-1,2),(0,0),(-3,1),(3,-1))): g=.5+.5*S(t+i*1.9); k=(np.floor(x)==X)&(np.floor(y)==Y); m.m[k]=4; m.v[k]=.02+.9*g
        if kind=='M':
            for i,(X,Y,w) in enumerate(((-4,-1,2),(1,2,2))):
                if f==(2,6)[i]: continue
                for g in (0,w): k=(np.floor(x)==X+g)&((np.floor(y)==Y)|((i==0)&(np.floor(y)==Y-1))); m.m[k]=5; m.v[k]=.8 if i==0 else .3
        return m.out([hx('0a0a22 16163a 262652 3c3a74 5a5698 807cc0 aca8dc d4d2f2'),hx('04041a 080a26 0e1434'),DK,hx('0c4860 1c9ca8 58e8d8 d8fff0'),hx('ffd45c fff4b8')],strong=(4,5))[0]
    if kind in 'HIJ':                                # a cave mouth in the reef: the reef's rock leaning over a dark hollow, sand running in
        r=np.random.RandomState(12)
        for x,y,w,h,z in ((-8.6,4.2,3.2,4.6,1),(-8.0,-1.2,3.7,4.1,2),(-4.6,-5.6,4.5,3.7,3),(1.0,-7.0,5.0,3.6,4),(6.0,-4.6,4.3,4.0,3),(8.6,.2,3.3,4.2,2),(9.0,5.0,2.8,3.8,1),(-2.0,-3.9,3.6,2.2,5),(4.0,-3.2,3.2,2.0,5)): m.ell(x,y,w,h,1,z=z,h=min(w,h)*.9,rot=r.uniform(-.25,.25),bias=.0)
        for x,y in ((-6.6,-3.6),(3.6,-6.4),(8.2,2.6),(-8.8,2.2)): k=(m.m==1)&(np.abs((m.lx-x)*.8+(m.ly-y)*.5)<.38)&(np.hypot(m.lx-x,m.ly-y)<2.2); m.v[k]-=.2
        mouth=[(-6.8,8.0),(-6.6,3.4),(-5.7,-.4),(-4.1,-3.2),(-2.6,-2.8),(-1.0,-4.6),(1.4,-4.0),(2.8,-4.4),(4.7,-2.4),(5.8,.4),(6.6,3.8),(6.8,8.0)]
        m.fin(mouth,2,z=9,bias=0); k=(m.m==2)&(m.z>8.5); m.v[k]=(.10+.05*(m.ly+3)+.05*np.exp(-(m.lx/4.)**2))[k]
        for x,y,h in ((-3.3,-3.4,2.3),(.2,-4.5,2.0),(3.4,-3.8,2.8)): m.cap((x,y),(x+.15,y+h),.95,.25,1,z0=10,bias=-.12)      # points of rock hanging in the opening
        m.fin([(-6.9,9.0),(-6.4,7.6),(-3.6,6.9),(-1.0,5.6),(2.4,5.2),(4.6,6.6),(6.6,7.2),(7.4,8.8),(5.4,9.4),(3.4,10.8),(.6,10.4),(-1.8,11.2),(-4.2,10.0)],3,z=11,bias=0); k=(m.m==3)&(m.z>10.5); m.v[k]=(.10+.145*(m.ly-5.0)+.10*np.sin(m.ly*2.2+m.lx*.9)-.012*np.abs(m.lx))[k]      # sand, dark where it goes in
        if kind=='I':
            for i,(x,y) in enumerate(((-3.6,2.2),(-1.2,.6),(1.6,1.8),(3.8,3.2),(.2,3.6),(-2.2,4.3),(2.6,-.2))): g=.5+.5*S(t+i*1.9); m.ell(x,y,.62,.62,4,z=12,h=.3,bias=-.55+.75*g)      # living lights, far in
        if kind=='J':
            for i,(x,y,w) in enumerate(((-4.,2.,1.),(2.,.0,.8))):
                if f==(2,6)[i]: continue                                                                   # somebody is in: two pairs of eyes, blinking
                for g in (0,1): k=(np.abs(m.lx-(math.floor(x)+.5+g*(3 if i==0 else 2)))<.5)&(np.abs(m.ly-(math.floor(y)+(1. if i==0 else .5)))<(1.0 if i==0 else .5)); m.m[k]=5; m.z[k]=12; m.v[k]=(.8 if i==0 else .3)
        return m.out([CAVE,hx('06061a 0a0c2a 10183e 183058'),hx('30305c 6c6070 b49468 e4c07c f8e0a4'),hx('0c4860 1c9ca8 58e8d8 d8fff0'),hx('ffd45c fff4b8')],strong=(4,5))[0]
    if kind=='A':                                    # a sunken jar on its side, somebody's light on inside
        m.ell(0,-3.6,8.6,7.0,1,z=0,h=6.5); k=(m.m==1)&(np.abs(m.ly+8.3-.05*m.lx**2)<.6); m.v[k]-=.2; k=(m.m==1)&(np.abs(m.ly+6.6-.05*m.lx**2)<.5); m.m[k]=5
        for g in (-1,1): m.tube([(g*7.0,-2.5),(g*9.6,-1.4),(g*9.8,1.8),(g*7.6,3.8)],[1.1,1.0,1.0,1.1],1,z=3,bias=.06)
        m.ell(0,3.2,8.6,6.8,1,z=5,h=2.2,bias=.14); m.ell(0,3.4,6.6,5.0,2,z=8,h=.2,bias=-.3); m.ell(0,4.4,5.7,3.9,3,z=9,h=.4,bias=-.42+fl); m.ell(0,5.2,4.2,2.7,3,z=10,h=.4,bias=-.18+fl); m.ell(0,5.8,2.5,1.5,3,z=11,h=.4,bias=.1+fl)
        return m.out([CLAY,DK,WARM,DK,hx('d8a860 ffe4a0')])[0]
    if kind=='B':                                    # a cave: an arch of rock over a warm floor
        r=np.random.RandomState(3)
        for i in range(9): q=math.pi*(1.0+i/8); m.ell(C(q)*8.0,2.6+S(q)*8.8,3.1+r.rand(),2.9+r.rand()*.6,1,z=r.rand()*2,h=3,rot=r.rand()*3,bias=.06)
        for g in (-1,1): m.ell(g*8.6,6.4,2.9,2.8,1,z=2,h=2.6)
        P=[(C(math.pi*(1+i/20))*6.4,3.6+S(math.pi*(1+i/20))*8.0) for i in range(21)]+[(7.0,9.4),(-7.0,9.4)]; m.fin(P,2,z=6,bias=-.4)
        for w,h,bi in ((5.4,6.6,-.5),(4.3,5.2,-.32),(3.1,3.7,-.14),(1.9,2.3,.05)): m.fin([(C(math.pi*(1+i/20))*w,4.6+S(math.pi*(1+i/20))*h) for i in range(21)]+[(w+.4,9.2),(-w-.4,9.2)],3,z=7+bi,bias=bi+fl)
        for x,y,s in ((-7.4,-3.0,.8),(6.6,-4.4,.8),(-1.5,-7.6,.9)): 
            for d in (-1,0,1): m.tube([(x,y),(x+d*1.3+.4*S(t+d),y-2.2*s)],[.6,.4],4,z=9,bias=.2)
        return m.out([hx('2a2244 443a6c 665a98 9488c4 ccc4ec'),DK,WARM,hx('1c7c6c 38bc84 90f0a0')])[0]
    if kind=='C':                                    # a great spiral shell
        n=60; pts=[]; 
        for i in range(n): u=i/(n-1); q=-5.6+u*8.2; rr=.9*math.exp(u*2.0); pts.append((2.0+C(q)*rr,-1.6+S(q)*rr,.7+u*u*4.0))
        for i in range(n-1): x,y,w=pts[i]; m.ell(x,y,w,w,1 if (i//4)%2 else 4,z=i*.05,h=w)
        x,y,w=pts[-1]; x,y=-1.8,5.0; m.ell(x,y,7.2,5.4,1,z=6,h=2,bias=.12); m.ell(x,y+.4,5.8,4.0,2,z=9,h=.2,bias=-.3); m.ell(x,y+1.0,4.9,3.1,3,z=10,h=.3,bias=-.36+fl); m.ell(x,y+1.6,3.2,1.9,3,z=11,h=.3,bias=-.02+fl)
        return m.out([hx('6c4454 a47474 d8a898 f8d8c0 fff8ec'),DK,WARM,hx('58304c 84485c b46870 dc9488')])[0]
    if kind=='E':                                    # a great jar standing in the silt, its side broken in, a light on inside
        m.ell(0,9.3,8.4,1.9,6,z=-1,h=1.2,bias=-.05); Y=np.linspace(-9.6,9.4,60); R=np.interp(Y,[-9.6,-8.6,-7.4,-5.4,-2.6,.8,4.4,7.4,9.4],[4.3,4.4,2.9,3.2,6.6,8.3,7.4,5.0,3.6]); y=m.ly; rr=np.interp(y,Y,R); k=(y>-9.6)&(y<9.4)&(np.abs(m.lx)<rr); nx=m.lx/rr; nz=np.sqrt(np.clip(1-nx*nx,0,1)); ny=-np.interp(y,Y,np.gradient(R,Y))*.75; l=np.sqrt(nx*nx+nz*nz+ny*ny)
        m.tube([(3.0,-7.6),(6.6,-7.8),(8.8,-4.8),(7.6,-1.0)],[1.0,.95,.95,1.0],1,z=0,bias=.04)
        m._put(k,3+rr*nz,nx/l,ny/l,nz/l,1); bd=k&(np.abs(y+7.0-.03*m.lx**2)<.5); m.m[bd]=5; m.ell(0,-9.3,3.2,.8,2,z=20,h=.1,bias=-.3)
        hole=[(-5.0,1.6),(-3.6,-.6),(-2.2,-.4),(-.6,-3.2),(1.0,-1.6),(2.6,-2.4),(3.4,.2),(5.4,1.0),(4.6,3.8),(4.8,5.6),(2.0,7.2),(-1.6,6.9),(-3.8,5.8),(-4.2,3.8)]
        sc=lambda u,dy=0:[(x*u+.05,(yy_-2.6)*u+2.6+dy) for x,yy_ in hole]
        m.fin(sc(1.0),2,z=21,bias=-.35); m.fin(sc(.84,.3),3,z=22,bias=-.5+fl); m.fin(sc(.66,.7),3,z=23,bias=-.30+fl); m.fin(sc(.44,1.1),3,z=24,bias=-.08+fl); m.fin(sc(.22,1.4),3,z=25,bias=.1+fl)
        return m.out([CLAY,DK,WARM,DK,hx('3c1420 5c2030'),hx('1c1a40 2c2a58 403c74')])[0]
    if kind=='F':                                    # an old diver's helmet, a light in its window
        m.ell(0,7.0,9.2,3.6,1,z=0,h=2.6,bias=-.06)
        for g in (-3,-1,1,3): m.ell(g*2.2,7.9,.85,.85,4,z=4,h=.8,bias=.2)
        m.ell(0,-1.2,8.6,8.4,1,z=2,h=8,bias=.0); k=(m.m==1)&(np.abs(m.lx)<.5)&(m.ly<-5.0)&(m.z>2); m.v[k]-=.16
        for g in (-1,1): m.ell(g*8.4,-.6,2.1,3.0,1,z=4,h=1.8,bias=.08); m.ell(g*8.7,-.6,1.2,1.9,2,z=6.2,h=.2,bias=-.2)
        m.ell(0,-9.0,2.0,1.5,1,z=9,h=1.2,bias=.12)
        m.ell(0,.2,6.0,5.8,1,z=9,h=1.5,bias=.16); m.ell(0,.2,4.7,4.5,2,z=11.4,h=.2,bias=-.35); m.ell(0,.7,4.2,3.9,3,z=12,h=.3,bias=-.32+fl); m.ell(0,1.4,2.8,2.4,3,z=12.6,h=.3,bias=0+fl)
        for q in (.6,2.2,3.8,5.4): m.ell(C(q)*5.4,.2+S(q)*5.2,.7,.7,4,z=13,h=.6,bias=.25)
        for g in (-1.6,1.6): m.cap((g,-3.6),(g,4.0),.42,.42,1,z0=14,bias=-.02)
        return m.out([hx('3c2018 744020 b87830 e8b450 fff09c'),DK,WARM,hx('a87830 fff4c0')])[0]
    if kind=='G':                                    # a low hollow under an overhang, weed hanging across it
        r=np.random.RandomState(7); m.ell(0,1.5,11.0,8.6,1,z=0,h=4.5,bias=-.02)
        for x,y,w,h in ((-6.5,-3.2,4.6,4.0),(.5,-5.0,5.6,4.3),(6.8,-2.8,4.3,4.2),(-9.4,3.4,2.7,4.6),(9.3,3.8,2.8,4.4)): m.ell(x,y,w,h,1,z=3+r.rand(),h=3.2,bias=.02)
        for w,h,b,y in ((7.8,5.9,-.5,4.4),(6.6,4.6,-.34,5.2),(4.9,3.2,-.14,6.0),(3.0,1.9,.06,6.6)): m.ell(0,y,w,h,3 if b>-.5 else 2,z=8+b*2,h=.2,bias=b+fl)
        for i,x in enumerate((-6.6,-4.2,-1.4,1.6,4.4,6.6)): h=(4.2,6.6,3.2,3.8,6.0,3.6)[i]; w=.7*S(t+i*1.1); m.tube([(x,-1.6+abs(x)*.14),(x+w*.4,-1+h*.5),(x+w,-1.2+h)],[1.0,.85,.5],4,z=12,bias=.06)
        return m.out([hx('201c40 383260 585088 8078b0 b0a8d8'),DK,WARM,hx('145048 24845c 54bc68 a8e880')])[0]
    for i in range(26):                              # D: a nest ringed with soft arms, eggs shining in it
        q=i/26*TAU; w=.35*S(t+q*3); l=10.2+.6*S(t+i*2.1); m.tube([(C(q)*6,S(q)*5.6),(C(q+w*.4)*8.2,S(q+w*.4)*7.8),(C(q+w)*l,S(q+w)*l)],[1.5,1.3,1.0],1,z=2+S(q),pat=lambda u:.34*u-.12)
    m.ell(0,0,6.9,6.5,2,z=4,h=.2,bias=-.3); m.ell(0,.6,5.9,5.2,3,z=5,h=.3,bias=-.44+fl)
    for i,(x,y) in enumerate(((-2.6,.2),(2.5,-.2),(0,2.9),(0,-1.9),(-2.9,3.0),(3.0,2.7))): m.ell(x,y,1.75,1.75,3,z=6+i*.1,h=1.7,bias=.06+.06*S(t+i))
    return m.out([hx('3c1c70 6434a8 9c60dc d49cff ffe0ff'),DK,WARM])[0]
G=112; yy,xx=np.mgrid[0:G,0:G]; ramp=Z.ramp; tn=Z.tn; lit=Z.lit; H=Z.hx
RED=H('4c1030 84203c bc3448 e85458 ff8878 ffc4a8'); PNK=H('541040 8c205c c43874 f0609c ff98bc ffd4e0')
def coral(kind):
    if kind=='A':                                    # staghorn: branches with pale tips
        r=np.random.RandomState(5); z=np.full((G,G),-9.); c=np.zeros((G,G,3)); c[:]=(84,20,54); c[tn(G,16,3)>.6]=(108,28,62)
        def seg(x0,y0,x1,y1,r0,r1,z0,z1,p,tip):
            X=(xx-(x0+x1)/2+G/2)%G-G/2+(x0+x1)/2; Y=(yy-(y0+y1)/2+G/2)%G-G/2+(y0+y1)/2; dx,dy=x1-x0,y1-y0; t=np.clip(((X-x0)*dx+(Y-y0)*dy)/(dx*dx+dy*dy+1e-6),0,1); R=r0+(r1-r0)*t; ax,ay=(X-x0-t*dx)/R,(Y-y0-t*dy)/R; d=ax*ax+ay*ay; k=np.sqrt(np.clip(1-d,0,1)); h=z0+(z1-z0)*t+k*R; m=(d<=1)&(h>z)
            v=-.48*ax*.75-.62*ay*.75+k*.42+.12+(t*.34 if tip else 0)+(z0+z1)*.022; c[m]=ramp(v,p)[m]; z[m]=h[m]
        cand=[(x*9.34+r.uniform(-2,2)+(y%2)*4.7,y*8.62+r.uniform(-2,2)) for y in range(13) for x in range(12)]
        for i,(x,y) in enumerate(cand):
            p=(RED,PNK)[(i*5+i//8)%2]; b=r.uniform(0,TAU)
            for j in range(5):
                q=b+j*TAU/5+r.uniform(-.3,.3); l=r.uniform(3.6,5.2); x1,y1=x+C(q)*l,y+S(q)*l*.85-1; seg(x,y,x1,y1,1.9,1.5,0,2,p,0)
                for g in (-1,1): w=q+g*r.uniform(.35,.7); l2=r.uniform(2.6,4.0); seg(x1,y1,x1+C(w)*l2,y1+S(w)*l2*.85-1,1.45,.95,2,4,p,1)
        return c
    if kind=='B':                                    # brain coral: one winding pattern over soft mounds
        r=np.random.RandomState(6); q=r.randn(G,G); f=lambda s:ni.gaussian_filter(q,s,mode='wrap')
        for _ in range(60): q=np.tanh(3.2*(f(1.15)-f(1.85))*2.2+.0)
        b=tn(G,5,7)*9+tn(G,9,8)*3
        v=lit(q*1.25+b*.55,.8)*.82+q*.13+.02; c=ramp(v,RED); m=tn(G,6,9)>.56; c[m]=ramp(v,PNK)[m]; return c
    if kind=='C':                                    # soft clumps of small polyps, each a dot with a dark mouth
        P,o,a,b=Z.cells(G,430,8,relax=3); r=np.random.RandomState(9); tone=r.uniform(-.07,.08,430)[o]; big=tn(G,6,10)*13; k=np.clip(1-a/3.2,0,1); v=lit(np.sqrt(k)*1.9+big*.6,.75)*.80+tone+.05-(a<.85)*.30-(b-a<.75)*.28; g=(tn(G,5,12)[P[:,1].astype(int)%G,P[:,0].astype(int)%G]>.52)[o]; c=ramp(v,RED); c[g]=ramp(v,PNK)[g]; return c
    r=np.random.RandomState(14); c=np.zeros((G,G,3)); c[:]=(70,14,46); L=[]                                # D: table coral, plates one over another with pale growing edges
    for _ in range(5000):
        x,y=r.rand(2)*G; R=r.uniform(5.5,9.5)
        if all(math.hypot((x-p[0]+G/2)%G-G/2,((y-p[1]+G/2)%G-G/2)*1.15)>(R+p[2])*.62 for p in L): L.append((x,y,R))
    L.sort(key=lambda p:p[1])
    for i,(x,y,R) in enumerate(L):
        dx=(xx-x+G/2)%G-G/2; dy=((yy-y+G/2)%G-G/2)*1.2; an=np.arctan2(dy,dx); e=R*(1+.10*np.sin(an*5+i)+.06*np.sin(an*9+i*2)); d=np.hypot(dx,dy)/e; sh=(np.hypot(dx-.6,dy-2.6)/e<1)&(d>=1); c[sh]*=.6; m=d<1
        v=.36+.13*np.cos(an*round(R*2.0))*(d>.25)+.20*d-.16*(dy/R)-.08*(dx/R); v[(d>.84)&(dy<R*.75)]+=.24; v[d<.2]-=.16; c[m]=ramp(v,(RED,PNK)[i%2])[m]
    return c
if __name__=='__main__':
    from PIL import Image; import pickle
    out=sys.argv[1]; D=pickle.load(open(out+'/scene.pkl','rb')); from multiprocessing import Pool
    CO={k:coral(k) for k in 'ABCD'}
    EE={k:[[eel(k,d*TAU/8,f) for f in range(8)] for d in range(8)] for k in 'ABCD'}; PP={k:[pearl(k,f) for f in range(8)] for k in 'ABCDEFGHI'}; HH={k:[home(k,f) for f in range(8)] for k in 'ABCDEFGHIJKLM'}; pickle.dump((CO,EE,PP,HH),open(out+'/opts.pkl','wb'))
    def put(a,im,x,y,sh=(1,2)):
        al=im[...,3]>0; q=np.pad(al,1); q=(q[:-2,1:-1]|q[2:,1:-1]|q[1:-1,:-2]|q[1:-1,2:])&~al; s=np.zeros_like(al); s[sh[1]:,sh[0]:]=al[:-sh[1],:-sh[0]]; v=a[y:y+24,x:x+24]; v[s]*=.55; v[q]=v[q]*.28+np.array((12,12,44))*.72; v[al]=im[al][:,:3]
    Q=6; o=Image.new('RGB',(1560,1000)); GR=[D['sand'],D['weed'],CO['B'],D['slate'],D['pale']]
    for r,kk in enumerate('GHI'):
        a=np.concatenate([g[10:36,8:8+26] for g in GR],1).copy(); [put(a,PP[kk][i],i*26+1,1) for i in range(5)]; o.paste(Image.fromarray(a.astype(np.uint8)).resize((130*Q,26*Q),0),(0,r*(26*Q+4)))
    for r,kk in enumerate('KLM'):
        a=np.tile(D['rock'],(1,2,1))[20:46,:26].copy(); put(a,HH[kk][2],1,1); o.paste(Image.fromarray(a.astype(np.uint8)).resize((26*14,26*14),0),(800+r%2*370,r//2*370))
    o.paste(Image.fromarray(np.clip(CO['B'],0,255).astype(np.uint8)[:80,:]).resize((112*6,480),0),(0,500)); o.save(out+'/opts.png')
