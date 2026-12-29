# Sculpted solids -> clean pixels. 1 unit = 1 pixel at scale 1. x right, y up, z towards the viewer.
import numpy as np, math
from lib import hx, Cv
RAMP={k:np.array(hx(v),float) for k,v in dict(          # 8 tones each, cold purple shadows to warm lights
 iron='100c1a 1c1828 2c2838 40404e 5a5c68 7e8088 aaa8a4 e4dcc8',
 dark='0a0812 12101c 1c1a28 2a2836 3c3a48 54525e 74727a a4a09c',
 red='1c0a1a 341022 541a26 7c262a a43a2c c85a38 e6885a ffc89a',
 rust='1a0e18 30181e 4e2622 703a26 94522c b87238 d89a54 f6cc8c',
 hide='0c121c 141e24 1c2e2a 2a4230 3e5a36 58743e 7e9450 b4b478',
 belly='1a1a22 2c2e2c 464a38 646a48 868a5a a8aa74 cac892 ecE8bc',
 bone='241a24 44343a 6c5650 967e6a bca684 d8c8a0 eee4c4 fffbe8',
 brass='1e101a 3c1e20 623624 8c562a b67c30 dca644 f6d070 fff4b8',
 steel='141828 222a42 364462 50648a 7288ac 9cb0cc cadaea ffffff',
 wood='160e18 281a22 40282a 5c3c32 7a543e 9a7050 bc926a dcb890',
 cloth='160a1c 2c1026 4c1a30 742638 9c343c c04c40 dc7450 f4a474',
 blue='080a1a 10162e 1a264a 28396a 3a5088 526ea6 7e9cc8 c4dcf0',
 cer='22263e 424a6a 6a7494 98a2bc c0c8d8 dee4ea f4f6f6 ffffff',
 skin='2a141e 4a2428 703a34 985644 bc7858 d89c74 ecbe98 fce4c8',
 glow='5a0c10 8c1410 c02812 ec5018 ff8424 ffb43c ffd868 fff0a8',
 check='000000 000000 000000 000000 000000 000000 000000 000000', haz='000000 000000 000000 000000 000000 000000 000000 000000',
 rune='0c4c84 1474b0 1c9cd4 34c4f0 74e0fc acf2ff d8fcff ffffff',
 snow='344a78 4a6698 6688b4 88aace aac8e0 cce2f0 e6f4fa ffffff').items()}
EM={'glow','rune','lamp','viol','ruby'}
RAMP['stone']=np.array(hx('161a30 262c46 3a4260 545e7c 727e98 949fb4 bac4d2 e6eef6'),float); RAMP['pine']=np.array(hx('081222 0c1c30 102a3c 163a4a 204c56 306262 487c74 80a89c'),float)
RAMP['viol']=np.array(hx('3c1470 6820a4 9434d4 c050f8 dc80ff eca8ff f8d0ff fff4ff'),float); RAMP['ruby']=np.array(hx('580818 8c1024 c41c30 f43440 ff6458 ff9484 ffc8b8 fff4ec'),float); RAMP['lamp']=np.array(hx('9c4c1c c46a20 e88c2c ffac40 ffc85c ffe084 fff0ac fffcdc'),float); RAMP['ice']=np.array(hx('0c3468 145290 1c78b4 30a0d0 5cc6e8 96e4f8 ccf6ff ffffff'),float); EM_=1
MAT=list(RAMP)
def V(*a): return np.array(a,float)
def rotm(ax,ay,az):
    a,b,c=[math.radians(t) for t in (ax,ay,az)]; ca,sa,cb,sb,cc,sc=math.cos(a),math.sin(a),math.cos(b),math.sin(b),math.cos(c),math.sin(c)
    return np.array([[1,0,0],[0,ca,-sa],[0,sa,ca]])@np.array([[cb,0,sb],[0,1,0],[-sb,0,cb]])@np.array([[cc,-sc,0],[sc,cc,0],[0,0,1]])
def ell(c,r):
    c=V(*c); r=V(*r) if np.ndim(r) else V(r,r,r); m=r.min()
    def f(p): q=(p-c)/r; k=np.sqrt((q*q).sum(1)); k2=np.sqrt(((q/r)**2).sum(1))+1e-6; return np.where(k<.05,-m,k*(k-1)/k2)
    return f
def cap(a,b,r0,r1=None):
    a=V(*a); b=V(*b); r1=r0 if r1 is None else r1; d=b-a; dd=d@d
    def f(p): t=np.clip(((p-a)@d)/dd,0,1); return np.sqrt(((p-a-t[:,None]*d)**2).sum(1))-(r0+(r1-r0)*t)
    return f
def box(c,h,rd=.6,rot=(0,0,0)):
    c=V(*c); h=V(*h)-rd; R=rotm(*rot)
    def f(p): q=np.abs((p-c)@R)-h; return np.sqrt((np.maximum(q,0)**2).sum(1))+np.minimum(q.max(1),0)-rd
    return f
def cyl(a,b,r,rd=.3,hole=0,r1=None):
    a=V(*a); b=V(*b); d=b-a; l=np.sqrt(d@d); u=d/l; r1=r if r1 is None else r1
    def f(p):
        t=(p-a)@u; w=np.sqrt(np.maximum(((p-a)**2).sum(1)-t*t,0)); rr=r+(r1-r)*np.clip(t/l,0,1); x=w-rr+rd
        if hole: x=np.maximum(x,hole-w+rd)
        y=np.abs(t-l/2)-l/2+rd; return np.minimum(np.maximum(x,y),0)+np.sqrt(np.maximum(x,0)**2+np.maximum(y,0)**2)-rd
    return f
def tor(c,R0,r,rot=(0,0,0)):                            # ring lying in x,y
    c=V(*c); R=rotm(*rot)
    def f(p): q=(p-c)@R; return np.hypot(np.hypot(q[:,0],q[:,1])-R0,q[:,2])-r
    return f
def cut(f,g): return lambda p:np.maximum(f(p),-g(p))
def both(f,g): return lambda p:np.maximum(f(p),g(p))
def fat(f,k): return lambda p:f(p)-k
def melt(k,*fs):
    def f(p):
        d=fs[0](p)
        for g in fs[1:]: e=g(p); h=np.clip(.5+.5*(e-d)/k,0,1); d=e*(1-h)+d*h-k*h*(1-h)
        return d
    return f
def horn(pts,r,mat,tip=.15):                              # curved tusk or spike through points
    n=len(pts)-1; return [(mat,melt(.4,*[cap(pts[i],pts[i+1],r*(1-i/n)+tip*i/n,r*(1-(i+1)/n)+tip*(i+1)/n) for i in range(n)]))]
def on(f,o,d):                                            # where a line from o along d leaves the solid
    o=V(*o); d=V(*d); d=d/np.sqrt(d@d); t=np.linspace(0,60,1200); v=f(o+t[:,None]*d); i=np.where(v<0)[0]; return o+t[i[-1] if len(i) else 0]*d
def rivets(f,L,r=.75,mat='iron'): return [(mat,ell(on(f,o,d),r)) for o,d in L]
def plate(c,h,rot,mat,rv='brass',r=.8,rd=.35,n=2):          # a sheet of scrap, bolted on: rivets along the top and bottom
    R=rotm(*rot); P=[(mat,box(c,h,rd,rot))]
    if rv:
        for i in range(n):
            for sy in (-1,1): x=(h[0]-1.5)*(2*i/(n-1)-1 if n>1 else 0); P.append((rv,ell(V(*c)+R@V(x,sy*(h[1]-1.4),h[2]),r)))
    return P
def noise3(p,s,seed):
    q=p/s; i=np.floor(q).astype(int); f=q-i; f=f*f*(3-2*f); o=0
    for k in range(8):
        a=np.array([k&1,k>>1&1,k>>2&1]); j=(i+a)@np.array([157,113,71])+seed*31; h=np.modf(np.abs(np.sin(j*12.9898)*43758.5453))[0]; o=o+h*np.prod(np.where(a,f,1-f),1)
    return o
def render(parts,scale=1.,yaw=0,W=64,H=64,elev=28,ss=4,wear=1.,snow=.0,line=True,pivot=0,tex=1.,base=8):
    fs=[f for _,f in parts]; mid=np.array([MAT.index(m) for m,_ in parts]); em=np.array([m in EM for m in MAT]); Ry=rotm(0,yaw,0)
    def sd(p,ids=False):
        p=p@Ry; d=np.full(len(p),1e9); w=np.zeros(len(p),int)
        for i,f in enumerate(fs):
            e=f(p)
            if ids: w=np.where(e<d,i,w)
            d=np.minimum(d,e)
        return (d,w) if ids else d
    e=math.radians(elev); fw=V(0,-math.sin(e),-math.cos(e)); up=V(0,math.cos(e),-math.sin(e)); n=W*ss; m=H*ss
    X,Y=np.meshgrid((np.arange(n)+.5)/ss-W/2,(np.arange(m)+.5)/ss); sx=X.ravel()/scale; sy=(H-2-Y.ravel())/scale-base; o=np.outer(sx,V(1,0,0))+np.outer(sy,up)-fw*150+V(0,0,0)
    t=np.full(len(o),90.); act=np.ones(len(o),bool); hit=np.zeros(len(o),bool)
    for _ in range(90):
        i=np.where(act)[0]
        if not len(i): break
        d=sd(o[i]+t[i,None]*fw); t[i]+=d*.85; h=d<.03; hit[i[h]]=1; act[i[h|(t[i]>230)]]=0
    I=np.where(hit)[0]; p=o[I]+t[I,None]*fw; d,w=sd(p,True); g=np.zeros((len(p),3)); ep=.12
    for a in ((1,-1,-1),(-1,-1,1),(-1,1,-1),(1,1,1)): a=V(*a); g+=a*sd(p+a*ep)[:,None]
    nr=g/np.sqrt((g*g).sum(1,keepdims=True)+1e-9); L=V(-.5,.72,.5); L/=np.sqrt(L@L); u=1/scale
    ao=np.zeros(len(p)); 
    for k,h in enumerate((.8,1.8,3.4,6)): h*=min(u,1.6); ao+=np.clip((h-sd(p+nr*h))/h,0,1)*(.34,.28,.22,.16)[k]
    sh=np.ones(len(p)); tt=np.full(len(p),.9)
    for _ in range(16): q=sd(p+nr*.3+L*tt[:,None]); sh=np.minimum(sh,np.clip(.5+5*q/tt,0,1)); tt+=np.clip(q,.5,5)
    h=.9*min(u,2.); edge=np.clip((sd(p-nr*h)+h)/h-.12,0,1)
    isst=1; dif=np.clip(nr@L,0,1)*sh; hv=L-fw; hv/=np.sqrt(hv@hv); spec=.8*np.clip(nr@hv,0,1)**22*sh; sky=.5+.5*nr[:,1]; rim=np.clip(nr@V(.86,.1,-.35),0,1)**1.5
    pm=p@Ry; mt=mid[w]; I_=MAT.index; q=(np.floor(pm[:,0]/2.6)+np.floor(pm[:,1]/2.6)+np.floor(pm[:,2]/2.6)).astype(int)&1; mt=np.where(mt==I_('check'),np.where(q==0,I_('dark'),I_('bone')),mt); q=np.floor((pm[:,0]+pm[:,1]+pm[:,2])/3.2).astype(int)&1; mt=np.where(mt==I_('haz'),np.where(q==0,I_('dark'),I_('brass')),mt); met=np.isin(mt,[MAT.index(k) for k in ('iron','dark','steel','brass','red','rust')])
    v=.05+.58*dif+.20*sky*(1-ao)-.20*ao+np.where(met,.34,.1)*spec+np.where(met,.30,.08)*edge*wear*(.35+.65*sh)
    v+=(noise3(pm,3.1*max(1,u*.8),3)-.5)*.13*tex*np.where(met,1,.6)+np.where(met,(noise3(pm*V(1,.3,1),1.4*max(1,u),8)>.74)*-.09*tex,0)
    v=np.where(em[mt],.30+.52*np.clip(-(nr@fw),0,1)-.25*ao,v)
    if snow: mt=np.where((nr[:,1]>.72)&(noise3(pm,5,5)<snow)&~em[mt],MAT.index('snow'),mt); v=np.where(mt==MAT.index('snow'),v+.22,v)
    # ---- to pixels: each pixel takes one material and one tone
    P=(I//n//ss)*W+(I%n)//ss; N=W*H; cnt=np.bincount(P,minlength=N); ms=np.zeros((len(MAT),N))
    for k in range(len(MAT)): ms[k]=np.bincount(P[mt==k],minlength=N)*(1.8 if em[k] else 1.35 if MAT[k] in('bone','brass','steel') else 1)
    M=ms.argmax(0); ok=mt==M[P]; c2=np.bincount(P[ok],minlength=N)+1e-9; tone=np.bincount(P[ok],v[ok],N)/c2; dep=np.bincount(P,t[I],N)/(cnt+1e-9); part=np.zeros(N,int); part[P]=w
    a=(cnt>=ss*ss*.5).reshape(H,W); tone=tone.reshape(H,W); M=M.reshape(H,W); dep=np.where(a,dep.reshape(H,W),1e3); emr=em[M]
    if line:                                              # a farther pixel beside a nearer one goes darker; the nearer lit edge goes lighter
        for dy,dx,k in ((0,1,.10),(0,-1,.13),(1,0,.06),(-1,0,.15)):
            nb=np.roll(dep,(-dy,-dx),(0,1)); jump=(dep-nb)*scale; tone=np.where(a&(jump>1.6)&(nb<900)&~emr,tone-k,tone)
            if (dy,dx) in((0,-1),(-1,0)): tone=np.where(a&(jump<-1.6)&~emr,tone+.07,tone)
        b=~np.roll(a,-1,0)|~np.roll(a,-1,1); tone=np.where(a&b&~emr,tone-.05,tone)
    q=np.clip((tone*8.6).astype(int),0,7); R8=np.stack([RAMP[k] for k in MAT]); col=R8[M,q]
    rm=(np.bincount(P,rim,N)/(cnt+1e-9)).reshape(H,W); rr=a&(rm>.42)&~emr&~np.roll(a,-1,1); col[rr]=col[rr]*.55+np.array([96,132,190])*.45
    c=Cv(W,H); c.c=col; c.a=a; c.g=a&emr; c.part=part.reshape(H,W); return c
