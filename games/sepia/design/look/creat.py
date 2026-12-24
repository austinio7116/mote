# New creatures for Sepia: little solid models seen from above, lit from the top left whichever way they face.
import numpy as np, math, sys
from PIL import Image
N=24; SS=4; ND=8; NF=8
def hx(s): return [tuple(int(c[i:i+2],16) for i in (0,2,4)) for c in s.split()]
LT=np.array([-.48,-.62,.62]); LT/=np.linalg.norm(LT)
yy,xx=np.mgrid[0:N*SS,0:N*SS]; PX=(xx+.5)/SS-N/2; PY=(yy+.5)/SS-N/2
class M:
    def __init__(s,ang):
        s.ca,s.sa=math.cos(ang),math.sin(ang); s.z=np.full(PX.shape,-99.); s.v=np.zeros(PX.shape); s.m=np.zeros(PX.shape,int)
        s.lx=PX*s.ca+PY*s.sa; s.ly=-PX*s.sa+PY*s.ca      # picture point in the creature's frame (it faces up, -y)
    def _put(s,mask,z,nx,ny,nz,mat,pat=None,bias=0):
        wx=nx*s.ca-ny*s.sa; wy=nx*s.sa+ny*s.ca; v=wx*LT[0]+wy*LT[1]+nz*LT[2]; v=.30+.62*v+bias
        if pat is not None: v=v+pat
        t=mask&(z>s.z); s.z[t]=z[t]; s.v[t]=v[t]; s.m[t]=mat if np.isscalar(mat) else mat[t]
    def ell(s,x,y,rx,ry,mat,z=0,h=None,rot=0,pat=None,bias=0):
        h=h or min(rx,ry); c,q=math.cos(rot),math.sin(rot); u=(s.lx-x)*c+(s.ly-y)*q; w=-(s.lx-x)*q+(s.ly-y)*c
        a=u/rx; b=w/ry; d=a*a+b*b; k=np.sqrt(np.clip(1-d,0,1)); nx,ny=a*c-b*q,a*q+b*c
        s._put(d<=1,z+h*k,nx,ny,k,mat(u,w) if callable(mat) else mat,pat(u,w) if pat else None,bias)
    def cap(s,p,q,r0,r1,mat,z0=0,z1=None,pat=None,bias=0,flat=1):
        z1=z0 if z1 is None else z1; dx,dy=q[0]-p[0],q[1]-p[1]; l=dx*dx+dy*dy or 1e-6
        t=np.clip(((s.lx-p[0])*dx+(s.ly-p[1])*dy)/l,0,1); r=r0+(r1-r0)*t; ax=(s.lx-p[0]-t*dx)/r; ay=(s.ly-p[1]-t*dy)/r; d=ax*ax+ay*ay; k=np.sqrt(np.clip(1-d,0,1))
        s._put(d<=1,z0+(z1-z0)*t+r*k*flat,ax,ay,k,mat,pat(t) if pat else None,bias)
    def tube(s,pts,rs,mat,z=0,pat=None,bias=0,zs=None,flat=1):
        n=len(pts)
        for i in range(n-1):
            m=mat(i/(n-1)) if callable(mat) else mat
            s.cap(pts[i],pts[i+1],rs[i],rs[i+1],m,(zs[i] if zs else z),(zs[i+1] if zs else z),bias=bias+(pat(i/(n-1)) if pat else 0),flat=flat)
    def fin(s,poly,mat,z=-1,bias=0,rib=None):            # a flat fin
        from PIL import ImageDraw
        c,q=s.ca,s.sa; P=[((x*c-y*q+N/2)*SS,(x*q+y*c+N/2)*SS) for x,y in poly]; im=Image.new('1',(N*SS,N*SS)); ImageDraw.Draw(im).polygon(P,fill=1); k=np.array(im); o=np.zeros(PX.shape)
        s._put(k,o+z,o,o,o+1,mat,rib(s.lx,s.ly) if rib else None,bias)
    def out(s,ramps,strong=()):                               # to whole pixels: the commonest stuff in each, its average light
        im=np.zeros((N,N,4),np.uint8); idx=np.zeros((N,N,2),int)
        for j in range(N):
            for i in range(N):
                m=s.m[j*SS:j*SS+SS,i*SS:i*SS+SS]; c=np.bincount(m.ravel(),minlength=len(ramps)+1).astype(float)
                if c[0]>9: continue
                c[0]=0
                for q in strong: c[q]*=2.6
                k=int(c.argmax()); r=ramps[k-1]; v=s.v[j*SS:j*SS+SS,i*SS:i*SS+SS][m==k].mean(); n=int(np.clip(math.floor(v*len(r)),0,len(r)-1)); im[j,i]=r[n]+(255,); idx[j,i]=(k,n)
        return im,idx
S=math.sin; C=math.cos; TAU=2*math.pi
GREY=[(v,)*3 for v in (72,96,120,142,164,186,208,228,244)]; FINR=[(v,v,v+1) for v in (150,176,200,222,242,250)]
EYE=hx('b8742c f2c24c ffeaa0'); PUP=hx('14102a 14102a')
def cuttle(a,f):
    t=f/NF*TAU; m=M(a)
    # the skirt: a thin fin all round the mantle with a wave running down it
    n=44; pts=[]
    for i in range(n+1):
        q=-.80*math.pi+1.60*math.pi*i/n; d=abs(q); w=1.9+.95*S(4.6*d-t); rx,ry=4.0+w,6.2+w*.7; pts.append((S(q)*rx*(1-.10*max(0,C(q))),2.4+C(q)*ry))
    m.fin(pts,2,z=-1.5,bias=-.12,rib=lambda x,y:.16*np.sin(np.arctan2(np.abs(x),y-2.4)*4.6-t+.8))
    for k,(sx,ln,sp) in enumerate([(-2.5,4.6,-.9),(2.5,4.6,.9),(-1.5,5.6,-.45),(1.5,5.6,.45),(-.5,5.0,-.1),(.5,5.0,.1)]):   # arms, drifting
        P=[];
        for j in range(5): u=j/4; P.append((sx*.8+sp*u*1.6+.8*u*S(t+k*1.1+u*2.2),-5.4-ln*u*(.92+.08*S(t+k))))
        m.tube(P,[1.0,.85,.7,.55,.42],1,z=-.4,bias=-.16 if k in(0,1) else .08 if k in(4,5) else -.04)
    m.ell(0,-4.1,3.0,2.7,1,z=.4,h=2.2)
    m.ell(0,2.4,4.0,6.2,1,z=.6,h=3.4,pat=lambda u,w:-.10*np.exp(-(u/.7)**2)*(w>-4)*0+.05*np.cos(w*1.5)*np.exp(-(u/2.2)**2))
    for q in (-1,1): m.ell(q*2.75,-4.5,1.35,1.3,3,z=2.2,h=1.2,bias=.12); m.ell(q*3.0,-4.7,.62,.85,4,z=3.6,h=.4)
    return m.out([GREY,FINR,EYE,PUP],strong=(3,4))
EELR=hx('5c2a14 98501c d88a28 f8c03c ffe884 fff8c8'); EELS=hx('341420 4c2018 6c3418 8a4a1c'); HOLE=hx('0a0818 141026 241c3c'); RUB=hx('1c1834 2e2850 463e72 62589a 8880bc'); MAW=hx('5a1024 b02c44 f07880'); TOO=hx('fff8e8 ffffff')
def noisepat(seed):
    r=np.random.RandomState(seed); return r.rand(40,2)
def eel(a,f):
    t=f/NF*TAU; m=M(a); r=np.random.RandomState(4)
    for i in range(12):                                     # rubble round its hole
        q=i/12*TAU+.2; d=5.4+r.rand()*.9; m.ell(C(q)*d,3.2+S(q)*d*.86,1.5+r.rand()*.8,1.4+r.rand()*.7,1,z=-3.2,h=1.4,rot=r.rand()*3)
    m.ell(0,3.2,5.3,4.7,2,z=-3.4,h=.5,bias=-.35)
    sw=S(t)*.9; P=[(-1.8,5.6),(1.9+sw*.2,3.4),(1.6+sw*.5,.4),(-.4+sw*.8,-2.4),(sw*.9,-5.2)]
    from numpy import interp
    q=np.linspace(0,1,15); s_=np.linspace(0,1,5); # smooth the bend
    X=np.array([p[0] for p in P]); Y=np.array([p[1] for p in P]);
    def bez(k):
        X_=np.interp(k,s_,X); Y_=np.interp(k,s_,Y); return X_,Y_
    pts=[tuple(np.mean([bez(np.clip(k+o,0,1)) for o in (-.1,0,.1)],0)) for k in q]
    m.tube(pts,[2.5+.5*S(k*3) for k in q],3,zs=[-2+3.4*k for k in q])
    hx_,hy=pts[-1]; gp=.12+.55*max(0,S(t*1+.6))
    m.ell(hx_,hy-.4,2.8,2.9,3,z=2.0,h=2.2)
    for g in (-1,1): m.cap((hx_+g*1.2,hy-2.0),(hx_+g*(.35+gp*.8),hy-5.4),1.5,.8,3,z0=2.2,z1=1.9)      # the two jaws
    m.cap((hx_,hy-2.4),(hx_,hy-4.6),.9*gp+.35,.6*gp+.3,5,z0=1.6,z1=1.5,bias=.1)
    for i in range(17):                                      # leopard spots, riding on the body
        k=r.rand(); b=pts[int(k*14)]; g=(r.rand()-.5)*4.2; x,y=b[0]+g,b[1]; d=(m.lx-x)**2+(m.ly-y)**2<(.55+.35*r.rand())**2; d&=(m.m==3); m.m[d]=4
    for g in (-1,1): m.ell(hx_+g*1.9,hy-1.5,.75,.75,7,z=4.2,h=.8); m.ell(hx_+g*1.5,hy-1.0,.45,.45,6,z=5.4,h=.2,bias=.5)
    return m.out([RUB,HOLE,EELR,EELS,MAW,TOO,PUP],strong=(6,7))
PBK=hx('0e1a3a 1a3462 2a5890 5490c0 9cd0e8 f0ffff'); PST=hx('142850 1e3e70 2c5890 3c74a8'); PFN=hx('1a3258 2c5484 5488b0'); REDE=hx('ff5040 ffd060'); 
def pike(a,f):
    t=f/NF*TAU; m=M(a); q=np.linspace(0,1,19)
    def sp(k): return S(t-k*4.6)*(.15+1.9*k*k), -8.6+17.6*k
    P=[sp(k) for k in q]
    def rad(k): return np.interp(k,[0,.05,.22,.42,.7,.9,1],[.7,1.0,2.0,2.8,2.4,1.2,.8])
    for g in (-1,1):
        x,y=sp(.33); fl=.5*S(t+g); m.fin([(x+g*1.4,y),(x+g*(4.9+fl),y+2.8),(x+g*4.0,y+4.2),(x+g*1.4,y+2.4)],3,z=-1,bias=.05)
        x,y=sp(.66); m.fin([(x+g*1.4,y),(x+g*3.6,y+2.2),(x+g*1.2,y+1.9)],3,z=-1)
        x,y=sp(1.); vx=S(t-5.0)*.8; m.fin([(x,y-1),(x+vx+g*2.9,y+3.0),(x+vx+g*1.7,y+3.0),(x+vx*.4,y+1.1)],3,z=.2,bias=.12)
    m.tube(P,[rad(k) for k in q],1,z=0,bias=.05)
    cx=np.interp(m.ly,[p[1] for p in P],[p[0] for p in P]); u=m.lx-cx; k=(m.ly+8.6)/17.6
    bar=(m.m==1); m.v[bar]-=(.10*np.cos(k*TAU*4.5)*(k>.2))[bar]; bar&=(np.abs(u)<.6)&(k>.2)&(k<.95); m.v[bar]-=.16
    x,y=sp(.17)
    for g in (-1,1): m.ell(x+g*1.45,y,.8,.9,4,z=2.4,h=.6,bias=-.1)
    return m.out([PBK,PST,PFN,REDE,PUP],strong=(4,5))
TEA=hx('0c4c5c 128088 20b8a8 5ce4c4 b4fce0'); PNK=hx('a02c6c e85490 ff98b8'); YEL=hx('c86c1c ffb42c ffe878'); BEAK=hx('d8c89c fff4d0')
def parrot(a,f):
    t=f/NF*TAU; m=M(a); w=S(t)
    for g in (-1,1):
        fl=S(t*1+.5)*1.1; m.fin([(g*2.8,-2.2),(g*(6.6+fl),-.6),(g*(6.9+fl),1.6),(g*(5.0+fl*.4),2.6),(g*2.8,1.2)],3,z=-1,rib=lambda x,y:.22*np.cos(y*3.2),bias=.02)
    tx=w*1.7; m.fin([(w*.7-1.1,6.6),(tx-2.9,10.4),(tx-1.0,9.7),(tx,10.3),(tx+1.0,9.7),(tx+2.9,10.4),(w*.7+1.1,6.6)],2,z=0,rib=lambda x,y:.2*np.cos((x-w)*3),bias=.0)
    q=np.linspace(0,1,13); P=[(w*1.0*k*k,-5.6+12.6*k) for k in q]; R=np.interp(q,[0,.12,.4,.75,1],[1.7,2.7,3.6,2.4,1.1]); m.tube(P,list(R),1,z=0,bias=.03)
    cx=np.interp(m.ly,[p[1] for p in P],[p[0] for p in P]); u=m.lx-cx; k=(m.ly+5.6)/12.6
    b=(m.m==1)&(np.abs(((k*3.6-np.abs(u)*.16)%1)-.5)<.17)&(k>.28); m.m[b]=2
    b=(m.m==1)&(np.abs(u)<.55)&(k>.2); m.v[b]-=.2
    b=(m.m==1)&(np.abs(k-.13)<.05)&(np.abs(u)>.8); m.m[b]=2
    m.ell(0,-7.0,1.4,1.3,4,z=.4,h=1.0,bias=.2)
    for g in (-1,1): m.ell(g*2.1,-4.3,.85,.9,5,z=2.4,h=.7,bias=.5); m.ell(g*2.3,-4.9,.7,.7,6,z=3.4,h=.2)
    return m.out([TEA,PNK,YEL,BEAK,hx('ffffff ffffff'),PUP],strong=(5,6))
VIO=hx('180a30 2c1244 4a2064 703488 a058b0 d894dc'); LUR=hx('b8ff70 f4ffb0 ffffff'); VFN=hx('2c1248 54286c 8c4494')
def lantern(a,f):
    t=f/NF*TAU; m=M(a); w=S(t)
    for g in (-1,1): m.fin([(g*3.6,1.0),(g*(7.6+.6*S(t+1)),2.6),(g*(7.0+.6*S(t+1)),4.6),(g*3.0,4.0)],2,z=-1,rib=lambda x,y:.2*np.cos(x*3.0))
    m.fin([(w*.4-1.2,7),(w*1.6-2.9,10.8),(w*1.6,9.8),(w*1.6+2.9,10.8),(w*.4+1.2,7)],2,z=0,rib=lambda x,y:.2*np.cos(x*3.0))
    m.tube([(0,0),(w*.2,4.5),(w*.7,7.6)],[4.6,3.2,1.0],1,z=0); m.ell(0,-1.2,5.3,4.7,1,z=.5,h=4)
    m.fin([(-4.8,-2.4),(-3.4,-5.4),(0,-6.6),(3.4,-5.4),(4.8,-2.4),(2.6,-3.5),(0,-3.9),(-2.6,-3.5)],3,z=5.0,bias=-.28)       # a wide mouth, full of teeth
    for i,x in enumerate((-3.0,-1.0,1.0,3.0)): y=-5.7+abs(x)*.25; m.cap((x,y),(x*.95,y+1.1),.5,.2,4,z0=6,bias=.5)
    for g in (-1,1):
        m.ell(g*2.9,-1.0,.8,.8,5,z=4.6,h=.8,bias=.15)
        for y in (.6,2.4): m.cap((g*3.9,y),(g*4.9,y+1),.55,.2,1,z0=2,bias=.2)
    P=[(0,.4),(w*.5,-3.2),(w*.9,-6.4),(w*1.2,-8.6)]; m.tube(P,[.5,.45,.42,.4],1,zs=[5,7.5,8,8],bias=.12); m.ell(w*1.2,-9.1,1.55,1.55,7,z=8.5,h=1.5,bias=.2)
    return m.out([VIO,VFN,MAW,TOO,LUR,PUP,LUR],strong=(4,5,7))
ORA=hx('742a20 b84c28 f07c34 ffb060 ffe0a0'); CRE=hx('a87c68 e4c8a0 fff4d8 ffffff')
def mimic(a,f):
    t=f/NF*TAU; m=M(a)
    for i in range(8):
        q0=math.radians(-90+[-22,22,-60,60,-100,100,-142,142][i]); P=[];ln=8.4 if i<6 else 7.4
        for j in range(9): u=j/8; q=q0+.85*u*S(t-u*3.0+i*.9); P.append((C(q)*ln*u+C(q0)*1.5,-1.6+S(q)*ln*u+S(q0)*1.5))
        m.tube(P,list(np.linspace(1.6,.42,9)),lambda u:2 if int(u*4.6)%2 else 1,z=-.6-(i%3)*.15)
    m.ell(0,2.4+.2*S(t),3.6,4.5+.25*S(t),1,z=1.4,h=3.4)
    b=(m.m==1)&(np.abs(((m.ly*.36+np.abs(m.lx)*.05)%1)-.5)<.2)&(np.abs(m.lx)<3.6)&(m.ly>-.5)&(m.z>1.4); m.m[b]=2
    m.ell(0,-2.0,2.7,2.1,1,z=2.2,h=2.0)
    for g in (-1,1): m.ell(g*2.0,-2.0,.85,.9,3,z=4.0,h=.8,bias=.3); m.ell(g*2.1,-2.9,.75,.7,4,z=5.2,h=.2)
    return m.out([ORA,CRE,hx('fff0a0 ffffff'),PUP],strong=(3,4))
ALL=dict(cuttle=cuttle,eel=eel,pike=pike,parrot=parrot,lantern=lantern,mimic=mimic)
def one(k): return k,[[ALL[k](d*TAU/ND,f) for f in range(NF)] for d in range(ND)]
def build():
    from multiprocessing import Pool
    with Pool(6) as p: return dict(p.map(one,ALL))
if __name__=='__main__':
    import pickle,os
    D=build(); pickle.dump(D,open(sys.argv[1]+'/creat.pkl','wb')); Z=6
    o=Image.new('RGB',(N*8*Z,N*6*Z)); g=Image.open(os.path.dirname(__file__)+'/../../assets/grounds.png').convert('RGB')
    for r,k in enumerate(ALL):
        bg=g.crop(((r%4)*56,0,(r%4)*56+56,24)); row=Image.new('RGB',(N*8,N))
        for x in range(0,N*8,56): row.paste(bg,(x,0))
        A=np.array(row).astype(float)
        for i in range(8):
            d,f=(0,i) if i<4 else ((i-4)*2 if i>4 else 1,2); im=D[k][d][f][0]; al=im[...,3]>0; X=A[:,i*N:i*N+N]
            sh=np.zeros_like(al); sh[2:,1:]=al[:-2,:-1]; X[sh]*=.5; X[al]=im[al][:,:3]
        o.paste(Image.fromarray(A.astype(np.uint8)).resize((N*8*Z,N*Z),0),(0,r*N*Z))
    o.save(sys.argv[1]+'/creat.png')
