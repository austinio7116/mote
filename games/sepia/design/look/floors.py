# Choices for the coral and for the stone floor: little solid things crowded on a tile that wraps, seen from straight above, lit from the top left.
import sys,os,math,pickle,numpy as np; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
G=112; S=4; N=G*S; TAU=2*math.pi; LT=np.array([-.48,-.62,.62]); LT/=np.linalg.norm(LT)
def hx(s): return np.array([[int(c[i:i+2],16) for i in (0,2,4)] for c in s.split()],float)
class T:
    def __init__(s,base=0): s.z=np.full((N,N),-99.); s.v=np.full((N,N),.0); s.m=np.full((N,N),base)
    def put(s,x,y,R,fn):                          # fn(dx,dy) -> inside, height, light, material
        r=int((R+1)*S); X=np.arange(int(x*S)-r,int(x*S)+r+1); Y=np.arange(int(y*S)-r,int(y*S)+r+1); dx,dy=np.meshgrid((X+.5)/S-x,(Y+.5)/S-y); k,z,v,m=fn(dx,dy); I=np.ix_(Y%N,X%N); t=k&(z>s.z[I])
        for A,b in ((s.z,z),(s.v,v),(s.m,m)): q=A[I]; b=np.broadcast_to(b,q.shape); q[t]=b[t]; A[I]=q
    def out(s,ramps,gap,shade=.0):
        z=np.where(s.z<-50,-1.5,s.z); lo=sum(np.maximum(0,np.roll(z,(d*3,d*2),(0,1))-z-d*.55)*.10 for d in (1,2,3)); v=np.clip(s.v-np.clip(lo,0,.34)-shade,0,.999)      # neighbours that stand higher throw a shadow
        o=np.zeros((G,G,3))
        for j in range(G):
            for i in range(G):
                m=s.m[j*S:j*S+S,i*S:i*S+S].ravel(); w=v[j*S:j*S+S,i*S:i*S+S].ravel(); e=s.z[j*S:j*S+S,i*S:i*S+S].ravel()<-50
                if e.sum()>8: o[j,i]=gap; continue
                q=np.bincount(m[~e]).argmax(); r=ramps[q]; a=w[(~e)&(m==q)].mean(); o[j,i]=r[int(a*len(r))]
        return o
def light(nx,ny,nz): return .32+.62*(nx*LT[0]+ny*LT[1]+nz*LT[2])
def dome(R,h,z0,m=0,sq=1.,rot=0.,pat=None):
    def f(dx,dy):
        a=dx*math.cos(rot)+dy*math.sin(rot); b=(-dx*math.sin(rot)+dy*math.cos(rot))/sq; d=(a*a+b*b)/(R*R); k=np.sqrt(np.clip(1-d,0,1)); v=light(dx/R,dy/R,k)
        v2,m2=pat(dx,dy,np.sqrt(d)) if pat else (0,m); return d<1,z0+h*k,v+v2,m2
    return f
def scatter(n,gap,seed):                          # spread evenly, wrapping
    r=np.random.RandomState(seed); P=[]
    for _ in range(n*60):
        p=r.rand(2)*G
        if all(np.hypot(*((p-q+G/2)%G-G/2))>gap for q in P): P.append(p)
        if len(P)>=n: break
    return P,r
RED=hx('4c1040 84204c c03c54 ec6860 ffa07c ffd8ac'); PNK=hx('541450 902460 cc3c78 f46c90 ffa4ac ffdcd0')
def staghorn():                                  # a thicket of branches, every tip pale
    t=T(); P,r=scatter(105,8.2,3)
    for x,y in P:
        a0=r.rand()*TAU; n=r.randint(5,7); h=r.rand()*2; mt=r.randint(2)
        for i in range(n):
            q=a0+i*TAU/n+r.normal()*.2; L=r.uniform(5.2,7.4)
            for j in range(9): u=j/8; w=q+.5*u*u*(1 if i%2 else -1); t.put(x+math.cos(w)*L*u,y+math.sin(w)*L*u,1.9,dome(1.75-.5*u,1.6,h+3.2*u*(1-.35*u),2 if u>.90 else mt))
        t.put(x,y,2.1,dome(2.0,1.8,h+1.0,mt))
    return t.out([RED,PNK,hx('d86c70 f8a08c ffc4a4 ffdcc0')],hx('641c3c')[0])
def plates():                                    # table coral: round plates one over another, ribbed, with a pale growing edge
    t=T(); P,r=scatter(170,6.3,5)
    for x,y in P:
        R=r.uniform(5.2,7.8); h=r.rand()*5; ph=r.rand()*TAU; mt=r.randint(2)
        def f(dx,dy,R=R,h=h,ph=ph,mt=mt):
            d=np.hypot(dx,dy); q=np.arctan2(dy,dx); e=R*(1+.07*np.sin(q*5+ph)+.04*np.sin(q*9+ph*2)); u=d/e; nx,ny=dx/R*.5,dy/R*.5; v=light(nx,ny,np.sqrt(1-np.clip(nx*nx+ny*ny,0,1)))-.10+.13*np.cos(q*13+ph)*np.clip(u*1.4-.2,0,1)+.08*np.cos(d*2.2)
            return u<1,h+.5*u,np.where(u>.86,v+.22,v),np.where(u>.86,2,mt)
        t.put(x,y,R*1.15,f)
    return t.out([RED,PNK,hx('b84060 f07c78 ffb494 ffe4c4')],hx('641c3c')[0])
def stars():                                     # star coral: round cups crowded together, each with its little star
    t=T(); P,r=scatter(520,4.1,7)
    for x,y in P:
        R=r.uniform(2.9,3.4); ph=r.rand()*TAU; h=r.rand()*.9; mt=r.randint(2)
        def pat(dx,dy,u,ph=ph,mt=mt): q=np.arctan2(dy,dx); s=(u<.52+.16*np.cos(q*6+ph)); return np.where(u<.20,-.5,np.where(s,.16,.02)),np.where(u<.20,mt,np.where(s,2,mt))
        t.put(x,y,R,dome(R,2.,h,pat=pat))
    return t.out([RED,PNK,hx('d8704c f49c64 ffc484 ffe4b0')],hx('641c3c')[0])
def fingers():                                   # finger coral: a crowd of rounded tips, some tall and some low
    t=T(); P,r=scatter(760,2.9,9)
    for x,y in P: R=r.uniform(2.0,3.0); h=r.rand()*3.4; t.put(x,y,R,dome(R,2.6,h,m=(0 if h<1.6 else 1 if h<2.7 else 2)))
    return t.out([RED,PNK,hx('d85464 f4807c ffac94 ffd8bc')],hx('641c3c')[0])
def roses():                                     # lettuce coral: thin ruffled leaves curling round one another
    t=T(); P,r=scatter(84,10.2,11)
    for x,y in P:
        ph=r.rand()*TAU; mt=r.randint(2); h=r.rand()*2; R0=r.uniform(6.6,8.2)
        for k in range(4):
            R=R0*(1-.24*k)
            def f(dx,dy,R=R,k=k,ph=ph+k*1.9,mt=mt,h=h):
                d=np.hypot(dx,dy); q=np.arctan2(dy,dx); e=R*(1+.10*np.sin(q*5+ph)+.05*np.sin(q*8-ph)); u=d/e; v=light(-dx/R*.75,-dy/R*.75,.66)-.30+.42*np.clip(u-.45,0,1)*1.4; return u<1,h+k*1.6+.9*u,np.where(u>.80,v+.20,v),np.where(u>.80,2,mt)
            t.put(x,y,R*1.2,f)
    return t.out([RED,PNK,hx('b83c5c e46c74 fc9c8c ffc8ac')],hx('641c3c')[0])
# ---- a reef: colonies of every kind growing side by side
ORA=hx('5c1c28 a03c28 d86838 f49854 ffc884 ffe8c0'); MAG=hx('48104c 7c1c70 b43890 dc64ac f49cc8 ffd4e4'); PEA=hx('643040 a05858 d08870 ecb48c fcd8b0 fff0d8'); LIL=hx('34205c 54388c 7c5cb4 a48cd4 ccbcec ece4fc')
TIP=hx('d86c70 f8a08c ffc4a4 ffe0c4'); GOLD=hx('d8704c f49c64 ffc484 ffe4b0'); DARK=hx('38102c 4c1838')
_lab=None
def lab():                                       # the winding pattern of a brain coral
    global _lab
    if _lab is None:
        from scipy import ndimage as ni; r=np.random.RandomState(6); q=r.randn(G*2,G*2); f=lambda a,w:ni.gaussian_filter(a,w,mode='wrap')
        for _ in range(50): q=np.tanh(7.*(f(q,1.3)-f(q,2.1)))
        _lab=np.kron(q,np.ones((S//2,S//2)))
    return _lab
def reef(kinds,cols,n,gap,size,seed,low=(0,1)):
    """kinds: which corals, cols: which colours, n colonies about gap apart, each about size across"""
    PAL=[RED,PNK,ORA,MAG,PEA,LIL,TIP,GOLD,DARK]; t=T(); L=lab(); P,r=scatter(430,3.9,seed+50)
    for x,y in P: R=r.uniform(1.9,2.9); t.put(x,y,R,dome(R,1.8,-6+r.rand(),m=low[r.randint(len(low))]))          # low growth fills every gap
    t.v-=.09
    P,r=scatter(n,gap,seed); bag=[]
    for x,y in P:
        if not bag: bag=list(r.permutation(kinds))
        k=bag.pop(); m=cols[r.randint(len(cols))]; Rc=size*r.uniform(.85,1.2); H=r.uniform(0,3)
        if k=='brain':
            def f(dx,dy,x=x,y=y,Rc=Rc,m=m,H=H):
                q=np.arctan2(dy,dx); e=Rc*.98*(1+.06*np.sin(q*3+x)); d=np.hypot(dx,dy)/e; kk=np.sqrt(np.clip(1-d*d,0,1)); w=L[(np.floor((y+dy)*S).astype(int))%N,(np.floor((x+dx)*S).astype(int))%N]; return d<1,H+4.5*kk,light(dx/e*.8,dy/e*.8,.35+.65*kk)-.05+.17*w,m
            t.put(x,y,Rc*1.1,f)
        elif k=='staghorn':
            a0=r.rand()*TAU; nb=r.randint(6,9)
            for i in range(nb):
                q=a0+i*TAU/nb+r.normal()*.15; l=Rc*r.uniform(.85,1.15)
                for g in (-1,1):
                    for j in range(10):
                        u=j/9; w=q+(g*.34*max(0,u-.45)/.55); t.put(x+math.cos(w)*l*u,y+math.sin(w)*l*u,1.7,dome(1.55-.55*u,1.4,H+1+3.*u*(1-.4*u),6 if u>.9 else m))
        elif k=='stars':
            for i in range(26):
                a=i*2.39996; d=Rc*.92*math.sqrt((i+.5)/26); px,py=x+math.cos(a)*d,y+math.sin(a)*d; ph=r.rand()*TAU
                def pat(dx,dy,u,m=m): return np.where(u<.34,-.42,np.where(u<.72,.13,0.)),np.where((u>=.34)&(u<.72),7,m)
                R=Rc*.235+.35; t.put(px,py,R,dome(R,1.7,H+3.2*math.sqrt(max(0,1-(d/Rc)**2)),pat=pat))
        elif k=='fingers':
            for i in range(30):
                a=i*2.39996; d=Rc*.95*math.sqrt((i+.5)/30); R=r.uniform(1.4,2.1); h=H+3.5*math.sqrt(max(0,1-(d/Rc)**2))+r.rand()*1.6; t.put(x+math.cos(a)*d,y+math.sin(a)*d,R,dome(R,2.2,h,m=m))
        elif k=='tubes':
            for i in range(7):
                a=i*TAU/6; d=0 if i==6 else Rc*.60; R=Rc*r.uniform(.27,.36); lx,ly=r.normal(size=2)*.5
                def f(dx,dy,R=R,m=m,h=H+3+r.rand()*2):
                    u=np.hypot(dx,dy)/R; nx,ny=dx/R,dy/R; return u<1,h-0*u,np.where(u<.50,.15+.25*np.clip((nx*-LT[0]+ny*-LT[1])*2,0,1),np.where(u<.80,.82,.45+.5*(nx*LT[0]+ny*LT[1]))),np.where(u<.50,8,m)
                t.put(x+math.cos(a)*d+lx,y+math.sin(a)*d+ly,R,f)
        elif k=='bubbles':
            for i in range(12):
                a=i*2.39996; d=Rc*.86*math.sqrt((i+.5)/12); R=Rc*r.uniform(.27,.36)
                def pat(dx,dy,u,R=R,m=m): return np.where(np.hypot(dx/R+.36,dy/R+.42)<.26,.5,.02),m
                t.put(x+math.cos(a)*d,y+math.sin(a)*d,R,dome(R,2.6,H+2.6*math.sqrt(max(0,1-(d/Rc)**2)),pat=pat))
        elif k=='feather':                       # a soft coral: fine plumes spreading from the middle
            for i in range(11):
                q=i*TAU/11+r.normal()*.1; l=Rc*r.uniform(.9,1.15)
                for j in range(12):
                    u=j/11; w=q+.35*u*math.sin(i*2.1); R=.75+1.15*math.sin(min(1,u*1.05)*math.pi)**.7; cx,cy=x+math.cos(w)*l*u,y+math.sin(w)*l*u
                    t.put(cx,cy,R,dome(R,.9,H+1+1.8*u*(1.2-u)+(i%2)*.5,m=m,pat=(lambda dx,dy,uu,c=math.cos(w+.9),s=math.sin(w+.9),m=m:(.10*np.cos((dx*c+dy*s)*3.4),m))))
    return t.out(PAL,hx('5c1838')[0])
ALL=['brain','staghorn','stars','fingers','tubes','bubbles','feather']
def mix1(): return reef(ALL,[0,1],44,14.2,8.4,3)                              # every kind, in the reds and pinks there were
def mix2(): return reef(ALL,[0,1,2,3,4],44,14.2,8.4,5,(0,3))                  # every kind, every warm colour
def mix3(): return reef(ALL,[0,1,2,4],26,18.8,11.2,7,(0,1))                   # the same with big colonies
def mix4(): return reef(['brain','brain','brain','staghorn','stars','tubes','fingers'],[0,1,2],44,14.2,8.6,9)       # mostly brain
def mix5(): return reef(['brain','staghorn','tubes','feather','bubbles'],[0,0,1,1,3,4],72,11.2,6.7,11,(0,3))        # small ones, crowded
def mix6(): return reef(ALL,[0,1,2,3,5],44,14.2,8.4,13,(0,3))                 # with some lilac
def mix7(): return reef(ALL,[0,1,0,1,1],44,14.2,8.4,13,(0,1))                # THE ONE IN THE GAME: the shapes of 6 in the reds and pinks of 1, so that coral is always one colour to the eye
# ---- stone
UMB=hx('38221c 583828 7c5438 a0744c c49868 e4c494'); TAU_=hx('3c2c2c 5c4640 80665a a48a78 c8b09a ecdcc4'); OCH=hx('442018 6c3420 94502c b87040 d89860 f4c890'); ASH=hx('34302c 5a544a 807a6c a8a290 ccc8b4 f0ecdc'); MOSS=hx('3c4424 5c6830 848c44 b0b064')
def cobbles():                                   # rounded stones of many browns
    t=T(); P,r=scatter(200,6.3,13)
    for x,y in P: R=r.uniform(4.0,5.6); t.put(x,y,R,dome(R,2.4,r.rand()*.8,m=r.choice([0,0,0,1,1,3]),sq=r.uniform(.72,1.),rot=r.rand()*TAU,pat=None))
    P,r=scatter(260,3.5,15)
    for x,y in P: R=r.uniform(1.3,2.2); t.put(x,y,R,dome(R,1.2,-1.,m=r.randint(4)))
    return t.out([UMB,TAU_,OCH,ASH],hx('4c3424')[0],.02)
def noise(f,seed):
    r=np.random.RandomState(seed); y,x=np.mgrid[0:N,0:N]/N*TAU; o=0
    for _ in range(14): kx,ky=r.randint(-f,f+1),r.randint(-f,f+1); o=o+np.sin(kx*x+ky*y+r.rand()*TAU)/(1+math.hypot(kx,ky)*.35)
    o-=o.min(); return o/o.max()
def columns():                                   # the tops of stone columns, six-sided, at different heights
    t=T(); r=np.random.RandomState(25); W=G/14; H=G/16
    for j in range(16):
        for i in range(14):
            x,y=(i+.5*(j%2))*W,j*H; h=r.rand()*3; mt=r.choice([0,0,1]); lv=r.uniform(-.05,.07)
            def f(dx,dy,h=h,mt=mt,lv=lv): d=np.maximum(np.abs(dx)/(W/2),(np.abs(dx)*.5/(W/2)+np.abs(dy)*.866/(W/2)*.99)); s=(dx*LT[0]+dy*LT[1])/np.maximum(np.hypot(dx,dy),.1); return d<.93,h+0*d,np.where(d>.70,.50+lv+.26*s,.54+lv),mt
            t.put(x,y,W*.7,f)
    return t.out([TAU_,ASH],hx('4c3c38')[0],.03)
def slabs():                                     # big broken slabs, rust and ochre, weed in the cracks
    t=T(); P,r=scatter(44,13.5,27); P=np.array(P); y,x=np.mgrid[0:N,0:N]/S; w=noise(7,28)*5; D=np.array([np.hypot((x+w-px+G/2)%G-G/2,(y-w-py+G/2)%G-G/2) for px,py in P]); o=np.argsort(D,0); a=np.take_along_axis(D,o[:1],0)[0]; b=np.take_along_axis(D,o[1:2],0)[0]; e=b-a; i=o[0]; dx=(x+w-P[i,0]+G/2)%G-G/2; dy=(y-w-P[i,1]+G/2)%G-G/2; dn=np.maximum(np.hypot(dx,dy),.1)
    t.z=np.where(e<.8,-1.,r.rand(len(P))[i]); t.v=np.where(e<.8,.42,np.where(e<3.2,.52+.24*(dx*LT[0]+dy*LT[1])/dn,.53+.06*(r.rand(len(P))[i]-.5)+.10*(noise(24,29)-.5))); t.m=np.where(e<.8,2,r.choice([0,0,1],len(P))[i]); return t.out([hx('58382c 744c38 8c6048 a4765a bc9074 d8b498'),hx('5c443c 78594c 8c6c5c a48470 bca08c d8c4b0'),hx('442c24 4c3428')],hx('4c3424')[0])
def paving():                                    # worn flagstones, the floor of somewhere drowned long ago
    t=T(); r=np.random.RandomState(31); U=16; Q=G/U; own=-np.ones((U,U),int); B=[]
    for j in range(U):
        for i in range(U):
            if own[j,i]>=0: continue
            w,h=[(2,2),(2,1),(1,2),(1,1),(2,2)][r.randint(5)]; w=w if own[j,(i+1)%U]<0 else 1; h=h if h==1 or all(own[(j+1)%U,(i+a)%U]<0 for a in range(w)) else 1
            for b in range(h):
                for a in range(w): own[(j+b)%U,(i+a)%U]=len(B)
            B.append((i,j,w,h))
    B=np.array(B); y,x=np.mgrid[0:N,0:N]/S; o=own[(y//Q).astype(int),(x//Q).astype(int)]; dx=(x-B[o,0]*Q)%G; dy=(y-B[o,1]*Q)%G; W,H=B[o,2]*Q,B[o,3]*Q; l,rr,u,d=dx,W-dx,dy,H-dy; e=np.minimum(np.minimum(l,rr),np.minimum(u,d)); e2=e+.6*(noise(22,32)-.5); s=np.where(e==l,-LT[0],np.where(e==rr,LT[0],np.where(e==u,-LT[1],LT[1])))*-1; s=np.where((e==l)|(e==u),.55,-.55); lv=r.uniform(-.07,.07,len(B))[o]; wear=noise(9,33)
    t.z=np.where(e2<.5,-1.,0.); t.v=np.where(e2<.5,.45,np.where(e2<1.5,.52+lv+.34*s,.52+lv+.10*(noise(28,34)-.5))); t.m=np.where(e2<.5,2,np.where((e2<2.2)&(wear>.72),3,r.choice([0,0,1],len(B))[o])); return t.out([hx('4c4036 685a4c 847462 a08e78 bca98e dccbb0'),hx('54402f 70563f 8c6e52 a88868 c4a484 e0c8a8'),hx('40302a 4c3c30'),MOSS],hx('4c3424')[0])
GREY=hx('443830 645448 84705e a48e78 c4b098 e4d4bc'); RUST=hx('4c2c20 70422c 945c3c b47c54 d0a078 ecccac')
def warmslate():                                 # the stone there was, turned to warm colours
    import scene as Z; a=Z.slate(); v=(a.sum(-1)-a.sum(-1).min())/(a.sum(-1).max()-a.sum(-1).min()); k=Z.tn(G,5,41)>.55; o=GREY[(np.clip(v,0,.999)*6).astype(int)]; o[k]=RUST[(np.clip(v,0,.999)*6).astype(int)][k]; return o
def pebbles():                                   # a shingle beach: small smooth stones
    t=T(); P,r=scatter(560,3.6,43)
    for x,y in P: R=r.uniform(2.1,3.1); t.put(x,y,R,dome(R,1.1,r.rand()*.6,m=r.choice([0,0,1,2]),sq=r.uniform(.7,1.),rot=r.rand()*TAU))
    return t.out([GREY,RUST,TAU_],hx('4c3424')[0],.05)
def boulders():                                  # big water-worn boulders with pebbles between
    t=T(); P,r=scatter(330,4.,45)
    for x,y in P: R=r.uniform(1.6,2.6); t.put(x,y,R,dome(R,1.,-4.,m=r.randint(3)))
    P,r=scatter(46,12.6,47)
    for x,y in P:
        R=r.uniform(6.4,8.2); ph=r.rand()*TAU
        def f(dx,dy,R=R,ph=ph,m=r.choice([0,0,1])): q=np.arctan2(dy,dx); e=R*(1+.07*np.sin(q*3+ph)+.04*np.sin(q*5+2*ph)); d=np.hypot(dx,dy)/e; k=np.sqrt(np.clip(1-d**2.6,0,1)); return d<1,3*k,light(dx/e*d*.95,dy/e*d*.95,.25+.75*k)-.10,m
        t.put(x,y,R*1.12,f)
    return t.out([GREY,RUST,TAU_],hx('4c3424')[0],.03)
def fossils():                                   # flat old stone with shells and ammonites in it
    t=T(); h=noise(6,51); g=noise(26,52); t.z[:]=0; t.v=.50+.10*(g-.5)+.07*(h-.5); t.m[:]=0; cr=np.abs(noise(5,53)-.5)<.006; t.v[cr]-=.22; t.v[np.roll(cr,(4,3),(0,1))&~cr]+=.12
    P,r=scatter(17,20.,55)
    for n,(x,y) in enumerate(P):
        R=r.uniform(5.,7.4); ph=r.rand()*TAU
        if n%3<2:
            def f(dx,dy,R=R,ph=ph):
                d=np.hypot(dx,dy); q=np.arctan2(dy,dx)+ph; sp=(np.log(np.maximum(d,.3)/R)/.30+q/TAU*1.0)%1; w=np.abs(sp-.5)*2; s=(dx*LT[0]+dy*LT[1])/np.maximum(d,.1); return d<R*(1-.0*q),1.+0*d,.52+.30*(1-w)*.6-.20*(w>.74)+.10*np.cos(q*17)*(w<.7)+.10*s,1
            t.put(x,y,R,f)
        else:
            def f(dx,dy,R=R*.8,ph=ph): c,s_=math.cos(ph),math.sin(ph); a=dx*c+dy*s_; b=-dx*s_+dy*c+R*.7; q=np.arctan2(a,b); d=np.hypot(a,b)/(R*1.6); return (d<1)&(np.abs(q)<.72)&(b>0),1.+0*d,.55+.17*np.cos(q*20)+.10*d-.12*(d>.93),1
            t.put(x,y,R*1.6,f)
    return t.out([GREY,hx('5c3c28 845c40 ac8060 cca888 e8ccac fce8cc')],hx('4c3424')[0],.02)
C=dict(mix1=mix1,mix2=mix2,mix3=mix3,mix4=mix4,mix5=mix5,mix6=mix6,mix7=mix7,staghorn=staghorn,stars=stars,fingers=fingers); R=dict(cobbles=cobbles,columns=columns,slabs=slabs,paving=paving,warmslate=warmslate,pebbles=pebbles,boulders=boulders,fossils=fossils)
def one(k): return (C.get(k) or R[k])()
if __name__=='__main__':
    from multiprocessing import Pool; from PIL import Image; import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
    K=list(C)+list(R)
    with Pool(12) as p: A=dict(zip(K,p.map(one,K,chunksize=1)))
    pickle.dump(A,open(sys.argv[1]+'/floors.pkl','wb')); o=Image.new('RGB',(6*306,3*306))
    for i,k in enumerate(K): o.paste(Image.fromarray(A[k].astype(np.uint8)).crop((0,0,75,75)).resize((300,300),0),(i%6*306,i//6*306))
    o.save(sys.argv[1]+'/floors.png')
