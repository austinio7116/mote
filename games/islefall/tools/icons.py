# four icons, traced from solid shapes at 4 x 4 rays a dot, then 48 colours. python3 gen/icons.py [n]
import numpy as np, sys
from PIL import Image
N=240; V=lambda *a:np.array(a,float)
def nrm(v): return v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1e-9)
def dot(a,b): return (a*b).sum(-1)
def mix(a,b,t): t=np.asarray(t)[...,None] if np.ndim(t) else t; return a*(1-t)+b*t
def ss(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
G=np.random.RandomState(5).rand(256,256)
def noise(x,y):
    xi=np.floor(x).astype(int); yi=np.floor(y).astype(int); fx=x-xi; fy=y-yi; fx=fx*fx*(3-2*fx); fy=fy*fy*(3-2*fy); g=lambda i,j:G[(yi+j)&255,(xi+i)&255]
    return (g(0,0)*(1-fx)+g(1,0)*fx)*(1-fy)+(g(0,1)*(1-fx)+g(1,1)*fx)*fy
def fbm(x,y,o=5): 
    s=0;a=.5
    for i in range(o): s=s+a*noise(x*2**i+17*i,y*2**i+31*i); a*=.5
    return s/(1-.5**o)
def cam(eye,at,fov,up=V(0,1,0),roll=0):
    f=nrm(at-eye); r=nrm(np.cross(up,f)); u=np.cross(f,r); r,u=r*np.cos(roll)+u*np.sin(roll),u*np.cos(roll)-r*np.sin(roll); y,x=np.mgrid[0:N,0:N]; k=np.tan(np.radians(fov/2)); x=(x+.5-N/2)/(N/2)*k; y=-(y+.5-N/2)/(N/2)*k
    return nrm(f+x[...,None]*r+y[...,None]*u)
# --- the island seen from high up: x, z in island radii
def height(x,z):
    r=np.hypot(x*1.0,z*1.18); a=fbm(x*2.2+5,z*2.2+9); h=.62-r*.72+(a-.5)*.75; pk=np.exp(-((x+.18)**2+(z-.12)**2)*9)*.75; return h+pk*(.8+.4*fbm(x*7,z*7))
def island(x,z,L):
    e=.035; h=height(x,z); hx=(height(x+e,z)-h)/e; hz=(height(x,z+e)-h)/e; n=nrm(np.stack([-hx*.55,np.ones_like(h),-hz*.55],-1)); l=np.clip(dot(n,L),0,1)/max(L[1],.2)
    g=fbm(x*9+3,z*9+1); land=mix(V(92,116,58),V(142,146,74),ss(.35,.65,g)); land=mix(land,V(74,92,52),ss(.52,.6,fbm(x*5+40,z*5))*.8); land=mix(land,V(168,158,140),ss(.42,.62,h+(g-.5)*.2)); land=mix(land,V(238,240,240),ss(.78,.9,h+(g-.5)*.2)); land=mix(V(236,214,160),land,ss(.045,.085,h)); land=land*(.38+.72*np.clip(l,0,1.35))[...,None]
    d=np.clip(-h,0,1); sea=mix(V(92,206,200),V(26,116,152),ss(.0,.16,d)); sea=mix(sea,V(12,58,104),ss(.14,.5,d)); sea=sea+((fbm(x*16,z*24,3)-.5)*22*ss(.1,.3,d))[...,None]; foam=np.exp(-((d-.018)/.014)**2)*(.6+.4*noise(x*30,z*30)); sea=mix(sea,V(246,250,246),np.clip(foam,0,1)); return mix(sea,land,ss(-.004,.006,h))
# --- solid shapes
def cap(p,a,b,r,r2=None): pa=p-a; ba=b-a; h=np.clip(dot(pa,ba)/dot(ba,ba),0,1); return np.linalg.norm(pa-ba*h[...,None],axis=-1)-(r+( (r2 if r2 is not None else r)-r)*h)
def ell(p,c,r): q=(p-c)/r; k=np.linalg.norm(q,axis=-1); return (k-1)*min(r)
def rbox(p,c,b,r,M=None): q=p-c; q=q@M.T if M is not None else q; q=np.abs(q)-b+r; return np.linalg.norm(np.maximum(q,0),axis=-1)+np.minimum(q.max(-1),0)-r
def trace(scene,o,d,steps=90,far=30,t0=0):
    sh=d.shape[:-1]; t=np.full(sh,float(t0)); 
    for i in range(steps): r=scene(o+d*t[...,None])[0]; t=np.minimum(t+r*.85,far)
    p=o+d*t[...,None]; r,m=scene(p); hit=(r<.02)&(t<far-.1); return t,p,m,hit
def normal(scene,p,e=.004): return nrm(np.stack([scene(p+k)[0]-scene(p-k)[0] for k in(V(e,0,0),V(0,e,0),V(0,0,e))],-1))
def pick(parts): D=np.stack([a for a,_ in parts]); i=D.argmin(0); return D.min(0),np.array([m for _,m in parts])[i]
def shade(scene,p,n,d,m,cols,L,lit,amb,gloss=.15):
    c=cols[m]; k=np.clip(dot(n,L),0,1); s=np.ones(p.shape[:-1]); t=.05
    for i in range(14): r=scene(p+n*.02+L*t)[0]; s=np.minimum(s,np.clip(r*9/t,0,1)); t+=.09
    ao=np.clip(.35+scene(p+n*.12)[0]/.12*.65,0,1); up=n[...,1]*.5+.5; h=np.clip(dot(n,nrm(L-d)),0,1)**24; rim=np.clip(1+dot(n,d),0,1)**3
    return c*(k*s)[...,None]*lit+c*(ao*(.35+.65*up))[...,None]*amb+(h*s*gloss*255)[...,None]*lit+(rim*ao)[...,None]*amb*70
def out(im,name,cols=48,sharp=.35):
    im=np.clip(im,0,255); a=im.reshape(60,4,60,4,3).mean((1,3)); b=(np.roll(a,1,0)+np.roll(a,-1,0)+np.roll(a,1,1)+np.roll(a,-1,1))/4; a=np.clip(a+(a-b)*sharp,0,255); g=a.mean(-1,keepdims=True); a=np.clip(g+(a-g)*1.12,0,255); q=Image.fromarray(a.astype(np.uint8)).quantize(cols,Image.Quantize.MEDIANCUT,dither=0).convert('RGB'); q=Image.fromarray((np.asarray(q)//[8,4,8]*[8,4,8]*np.array([255/248,255/252,255/248])).astype(np.uint8)); q.save(f'icons/{name}.png')
# body in own axes: x right, y along the spine towards the head, z out of the back
HD=0
def body(p,arms,legs):
    P=[]; P.append((np.minimum(ell(p,V(0,.18,0),V(.23,.36,.15)),ell(p,V(0,-.18,0),V(.19,.26,.14))),0)); P.append((rbox(p,V(0,.14,.20),V(.17,.27,.12),.05),1)); P.append((rbox(p,V(0,.43,.20),V(.19,.065,.10),.05),2))
    for s in(-1,1): P.append((rbox(p,V(s*.115,.12,.325),V(.022,.27,.02),.01),3))
    P.append((ell(p,V(0,.70+HD*.8,.03+HD),V(.135+HD,.165+HD,.15+HD)),4)); P.append((cap(p,V(0,.5,0),V(0,.62,.02),.085),5)); P.append((rbox(p,V(0,.695,.03),V(.145,.03,.155),.02) if not HD else ell(p,V(0,.80,-.06),V(.15,.12,.15)),3))
    for a,b,c in arms: P.append((cap(p,a,b,.085,.07),0)); P.append((cap(p,b,c,.07,.052),0)); P.append((ell(p,c+(c-b)*.16,V(.062,.062,.062)),3))
    for a,b,c,e in legs: P.append((cap(p,a,b,.115,.09),6)); P.append((cap(p,b,c,.088,.062),6)); P.append((cap(p,c,e,.072,.055),3))
    return pick(P)
COL=np.array([(58,74,84),(116,104,82),(236,112,40),(38,36,40),(232,228,216),(236,112,40),(74,72,72)],float)
which=sys.argv[1:] or ['1','2','3','4']
if '1' in which:
    HD=.055                          # falling head first towards the island, seen from above and behind
    eye=V(0,4.7,-.6); d=cam(eye,V(-.02,0,.18),37,V(0,0,1),0.0); L=nrm(V(-.75,.62,.35)); xz=d[...,[0,2]]/-d[...,1:2]; bg=island(xz[...,0]*3.0-.12,xz[...,1]*3.0-.42,L)
    R=nrm(V(.46,-.42,.52)); S=nrm(np.cross(R,V(0,1,0))); S=nrm(S+V(0,.25,0)); S=nrm(S-R*np.dot(S,R)); B=np.cross(S,R); B=B if B[1]>0 else -B; M=np.stack([S,R,B])
    arms=[(V(s*.24,.40,0),V(s*.52,.30,.06),V(s*.70,.60,.10)) for s in(-1,1)]; legs=[(V(s*.10,-.32,0),V(s*.22,-.76,-.02),V(s*.36,-1.10,.22),V(s*.40,-1.26,.24)) for s in(-1,1)]
    sc=lambda p:body((p-V(-.02,1.1,0))@M.T/1.05,arms,legs); t,p,m,h=trace(sc,eye,d,80,8); n=normal(sc,p); c=shade(sc,p,n,d,m,np.array([(240,110,36),(62,70,84),(236,232,220),(34,36,46),(244,242,236),(240,110,36),(226,98,34)],float),L,V(1.30,1.22,1.05),V(.36,.42,.55)); cl=ss(.60,.80,fbm(xz[...,0]*4+13,xz[...,1]*4+8)*0); bg=mix(bg*.92,V(240,244,248),cl*.85); out(np.where(h[...,None],c,bg),'1_dive')
if '2' in which:
    HD=0                          # the island in the eye of the storm
    eye=V(0,2.35,-2.5); d=cam(eye,V(0,-.12,.02),46); L=nrm(V(-.55,.62,-.3)); t=-eye[1]/d[...,1]; p=eye+d*t[...,None]; r=np.hypot(p[...,0],p[...,2]); base=island(p[...,0]*1.12,p[...,2]*1.12,L)
    # the rough height of the island itself
    tt=np.zeros(d.shape[:-1])+1.6
    for i in range(120): q=eye+d*tt[...,None]; dy=q[...,1]-np.clip(height(q[...,0]*1.12,q[...,2]*1.12),0,2)*.42; tt=tt+np.clip(dy*.4,0,.1)
    q=eye+d*tt[...,None]; base=island(q[...,0]*1.12,q[...,2]*1.12,L)*V(1.0,1.12,.92); col=np.zeros(d.shape); al=np.zeros(d.shape[:-1])
    for s in np.linspace(1.0,6.0,260):
        q=eye+d*s; rr=np.hypot(q[...,0],q[...,2]); an=np.arctan2(q[...,2],q[...,0]); y=q[...,1]; w=an+np.log(rr+.2)*2.2; u,v=np.cos(w)*rr,np.sin(w)*rr; f=fbm(u*2.6+7+y*.8,v*2.6+y*2.4+3,5); top=.30+(rr-1)*.34+.42*(f-.5); prof=ss(.93,1.02,rr+.34*(f-.5))*(y<top)*(y>-.02); a=prof*(s<tt)*.30*ss(.30,.42,f+.12); f2=fbm(u*2.6+7+y*.8-.10,v*2.6+y*2.4+3.22,5); lit=np.clip(.42+(f-f2)*4.2+(y-top+.25)*.9,0,1); c=mix(V(20,24,44),V(172,186,214),lit**1.3); a=a*(1-al); col+=c*a[...,None]; al+=a
    im=col+base*(1-al)[...,None]*np.where(r>1.0,.5,1.12)[...,None]
    rs=np.random.RandomState(4); Y_,X_=np.mgrid[0:N,0:N]
    def bolt(x0,y0,x1,y1,w,seed):
        rs=np.random.RandomState(seed); P=[(x0,y0)]; 
        for k in range(1,8): t=k/8; P.append((x0+(x1-x0)*t+rs.uniform(-11,11),y0+(y1-y0)*t+rs.uniform(-3,3)))
        P.append((x1,y1)); D=np.full((N,N),1e9)
        for (a,b),(c,e) in zip(P,P[1:]): h=np.clip(((X_-a)*(c-a)+(Y_-b)*(e-b))/((c-a)**2+(e-b)**2),0,1); D=np.minimum(D,np.hypot(X_-a-(c-a)*h,Y_-b-(e-b)*h))
        return D
    for D,w in((bolt(200,8,178,96,3,2),3.2),(bolt(40,14,56,92,3,7),2.6),(bolt(184,62,214,104,2,5),2.0)): im=im+np.exp(-D/7)[...,None]*V(60,64,110)*(1-ss(.9,1.05,1.9-r))[...,None]; im=np.where((D<w)[...,None],V(252,250,255),im)
    out(im,'2_storm',80)
if '3' in which:                          # through a gun sight: somebody hanging under a parachute
    eye=V(0,0,-6); d=cam(eye,V(0,.0,0),40); L=nrm(V(.75,.45,-.5)); y=d[...,1]; X=d[...,0]; sky=mix(V(255,196,120),V(206,92,80),ss(-.30,.0,y)); sky=mix(sky,V(70,46,96),ss(-.02,.32,y)); f=fbm(X*7+2,y*22+4); sky=mix(sky,V(255,206,150),ss(.52,.72,f)*.6*ss(.35,-.1,y))
    def sc(p):
        q=p-V(.05,-.72,0); a=.16; q=np.stack([q[...,0]*np.cos(a)+q[...,1]*np.sin(a),q[...,1]*np.cos(a)-q[...,0]*np.sin(a),q[...,2]],-1); c=q-V(0,1.55,0); w=np.linalg.norm(c/V(1.22,.80,.95),axis=-1); an=np.arctan2(c[...,0],c[...,1]+.25); shell=np.abs(w-1+.035*np.cos(an*16))*.78-.03; shell=np.maximum(shell,-(c[...,1]-.02-.05*np.cos(an*16))); band=(np.floor((an+3.14159)/(3.14159/8)).astype(int)&1)
        b=np.stack([q[...,0],q[...,1]+.35,-q[...,2]],-1)/.62; arms=[(V(s*.22,.42,0),V(s*.34,.78,0),V(s*.22,1.10,.0)) for s in(-1,1)]; legs=[(V(s*.10,-.3,0),V(s*.16,-.68,-.16),V(s*.14,-1.05,.05),V(s*.15,-1.18,-.08)) for s in(-1,1)]; r,m=body(b,arms,legs); r=r*.62; li=np.minimum.reduce([cap(q,V(s*.14,.36,0),V(e*1.18,1.56,z*.3),.012) for s,e,z in((-1,-1,0),(-1,-.45,-1),(1,.45,-1),(1,1,0))]); r2=np.where(shell<r,shell,r); m2=np.where(shell<r,7+band,m); return np.where(li<r2,li,r2),np.where(li<r2,3,m2)
    t,p,m,h=trace(sc,eye,d,110,12,3); n=normal(sc,p); n=np.where(dot(n,d)[...,None]>0,-n,n); C2=np.vstack([COL*.8,[(238,92,40),(240,222,190)]]); c=shade(sc,p,n,d,m,C2,L,V(1.35,1.0,.75),V(.42,.36,.55)); im=np.where(h[...,None],c,sky); y_,x_=np.mgrid[0:N,0:N]; x_=(x_+.5-N/2)/(N/2); y_=(y_+.5-N/2)/(N/2); r=np.hypot(x_,y_); ln=((np.abs(x_)<.014)&(np.abs(y_)>.16)|(np.abs(y_)<.014)&(np.abs(x_)>.16)); ln2=((np.abs(x_)<.038)&(np.abs(y_)>.60)|(np.abs(y_)<.038)&(np.abs(x_)>.60)); im=np.where((ln|ln2)[...,None],im*.12+V(14,10,18),im); im=np.where((r<.030)[...,None],V(255,60,40),im); im=im*(1-.55*ss(.60,.93,r))[...,None]; rim=mix(V(22,20,28),V(96,92,104),np.clip((-x_*.6-y_*.8)/np.maximum(r,.1),0,1)**2*np.exp(-((r-1.0)/.05)**2)); im=mix(im,rim,ss(.925,.945,r)); out(im,'3_sight')
if '4' in which:                          # the island mirrored in the glass of a helmet
    eye=V(-.2,.02,-4.4); d=cam(eye,V(.02,-.12,0),32); L=nrm(V(-.6,.65,-.55)); y=d[...,1]; sky=mix(V(236,238,232),V(70,146,196),ss(-.28,.22,y)); sky=mix(sky,V(30,84,146),ss(.1,.30,y)); sky=mix(sky,V(250,250,246),ss(.50,.66,fbm(d[...,0]*8+11,y*14+2))*.85)
    def sc(p):
        hd=ell(p,V(0,.05,0),V(.98,1.06,1.08)); hole=rbox(p,V(0,.03,-.95),V(.74,.42,.6),.30); shell=np.maximum(hd,-hole); vis=ell(p,V(0,.03,-.02),V(.90,.98,1.03)); rimd=np.maximum(np.abs(hole)-.055,np.abs(hd)-.045); chin=rbox(p,V(0,-.72,-.72),V(.34,.16,.30),.12); neck=cap(p,V(0,-1.0,.05),V(0,-1.6,.1),.62,.80); sh=ell(p,V(0,-1.95,.1),V(1.7,.75,.8)); stripe=np.where(np.abs(p[...,0])<.17,2,0); strap=np.minimum.reduce([cap(p,V(s*.62,-1.3,-.55),V(s*.50,-2.2,-.75),.10) for s in(-1,1)])
        P=[(shell,0),(vis,1),(rimd,3),(chin,4),(neck,5),(sh,6),(strap,3)]; D=np.stack([a for a,_ in P]); i=D.argmin(0); m=np.array([m for _,m in P])[i]; m=np.where((m==0)&(stripe==2),2,m); vent=(m==4)&(np.abs(np.modf((p[...,1]+3)*9)[0]-.5)<.2)&(np.abs(p[...,0])<.24); return D.min(0),np.where(vent,3,m)
    t,p,m,h=trace(sc,eye,d,120,9,2); n=normal(sc,p); C4=np.array([(206,204,194),(20,24,30),(226,92,40),(48,46,50),(122,122,118),(226,92,40),(66,84,72)],float); c=shade(sc,p,n,d,m,C4,L,V(1.15,1.08,.95),V(.38,.46,.56),.10)
    rf=d-2*dot(d,n)[...,None]*n; k=np.clip(-rf[...,1],.02,1); u=p[...,0]*1.55+.12; v=(p[...,1]-.02)*2.1; hz=.27+.03*0; persp=np.clip(hz-p[...,1],.012,2); ix=p[...,0]*.62/(persp+.16); iz=.36/(persp+.12)-1.05; sea=island(ix*1.15+.05,iz*1.0,nrm(V(-.6,.6,.2))); sk=mix(V(255,226,170),V(84,142,196),ss(0,.30,p[...,1]-hz)); sk=mix(sk,V(34,66,124),ss(.2,.5,p[...,1]-hz)); refl=np.where((p[...,1]>hz)[...,None],sk,mix(sea,V(238,222,186),ss(.10,.0,hz-p[...,1])*.8)); refl=refl*(.80+.25*np.clip(-n[...,2],0,1))[...,None]; gl=np.exp(-(((p[...,0]+.40)/.10)**2+((p[...,1]-.27)/.045)**2)); refl=mix(refl,V(255,255,250),np.clip(gl*1.3,0,1)); c=np.where((m==1)[...,None],refl,c); out(np.where(h[...,None],c,sky),'4_visor')
