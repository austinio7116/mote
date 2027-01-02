# light paths through each stone, worked out beforehand: per texel how far the room behind is shifted, how much of it comes through, coloured light from inside, white glint
import numpy as np, os, sys; from concurrent.futures import ProcessPoolExecutor as PP
W,H,SS=48,80,4; PIT=.2; ETA=1/1.5
def norm(a): return a/np.linalg.norm(a,axis=-1,keepdims=True)
def pt(r,hi,lo,sh,sl,rot=0,tilt=(0,0),pos=(0,0,0),flat=None,jit=0,seed=1):
    rg=np.random.default_rng(seed); N=[];D=[]
    def f(n,d): n=np.array(n,float); l=np.linalg.norm(n); N.append(n/l); D.append(d/l)
    for i in range(6):
        a=i*np.pi/3+rot; c,s=np.cos(a),np.sin(a); j=1+jit*(i%2*2-1); f((c,s,0),r*(1+.06*(i%2)))
        f((c*sh,s*sh,r),r*hi*j/1*1.0); 
        if flat is None: f((c*sl,s*sl,-r),r*lo*(2-j))
    if flat is not None: f((0,0,-1),flat)
    N=np.array(N);D=np.array(D); tx,ty=tilt
    Rx=np.array([[1,0,0],[0,np.cos(tx),-np.sin(tx)],[0,np.sin(tx),np.cos(tx)]]); Ry=np.array([[np.cos(ty),0,np.sin(ty)],[0,1,0],[-np.sin(ty),0,np.cos(ty)]]); N=N@(Rx@Ry).T; return N,D+N@np.array(pos)
def cut():
    N=[];D=[]
    def f(x,y,z,d): l=(x*x+y*y+z*z)**.5; N.append((x/l,y/l,z/l)); D.append(d/l)
    f(0,0,1,.17)
    for i in range(8):
        a=i*np.pi/4; c,s=np.cos(a),np.sin(a); e=a+np.pi/8; f(c,s,0,.285); f(c*.75,s*.75,.66,.262); f(np.cos(e)*.5,np.sin(e)*.5,.86,.245); f(c*.8,s*.8,-.6,.215)
    return np.array(N),np.array(D)
def shape(k):
    if k in(1,2): return [pt(.185,.47,.45,.24,.30,jit=.06)],np.pi*2/3
    if k==3: return [cut()],np.pi/4
    B=[pt(.15,.47,.4,.2,.5)]
    for i in range(3):
        a=i*2*np.pi/3+.5; t=.42; h=[.30,.30,.30][i]; n=np.array([np.cos(a),np.sin(a)]); B.append(pt(.09,h,.3,.13,.3,rot=a,tilt=(-t*n[1],t*n[0]),pos=(n[0]*.11,n[1]*.11,-.17)))
    return B,np.pi*2/3
def env(d): # lamps round the stone, in the viewer's frame: x right, y away, z up
    def box(c,w,k): c=np.array(c,float); c/=np.linalg.norm(c); return k*np.clip((d@c-np.cos(w))/(1-np.cos(w))*2.2,0,1)
    return .10+.20*(d[...,2]+1)/2+box((-.6,-.7,.75),.55,1.5)+box((.9,-.2,.25),.30,1.2)+box((.3,.5,.9),.45,1.0)+box((-.8,.5,-.1),.28,.8)+box((.1,-.5,-.9),.5,.35)
def trace(k,B,th):
    c,s=np.cos(th),np.sin(th); R=np.array([[c,-s,0],[s,c,0],[0,0,1]]); B=[(N@R.T,D) for N,D in B]; w,h=W*SS,H*SS
    u=((np.arange(w)+.5)/w-.5)*.6; v=(.5-(np.arange(h)+.5)/h); U,V=np.meshgrid(u,v); U=U.ravel();V=V.ravel()
    d=np.array([0,np.cos(PIT),-np.sin(PIT)]); up=np.array([0,np.sin(PIT),np.cos(PIT)]); O=U[:,None]*np.array([1,0,0])+V[:,None]*up-2*d
    n=len(U); bt=np.full(n,1e9); bb=np.full(n,-1); bf=np.zeros(n,int)
    for q,(N,D) in enumerate(B):
        a=N@d; e=D-O@N.T; t=e/np.where(abs(a)<1e-9,1e-9,a); I=np.where(a<0,t,-1e9); X=np.where(a>0,t,1e9); i=I.max(1); x=X.min(1); flat=(abs(a)<1e-9)&(e<0); ok=(i<x)&(i<bt)&~flat.any(1); bt[ok]=i[ok]; bb[ok]=q; bf[ok]=I.argmax(1)[ok]
    out=np.zeros((n,6)) # inside, through, shift, length, colour light, white
    for q,(N,D) in enumerate(B):
        J=np.where(bb==q)[0]
        if not len(J): continue
        m=N[bf[J]]; P=O[J]+d*bt[J][:,None]; ci=-(m@d); r=ETA*d+(ETA*ci-np.sqrt(1-ETA**2*(1-ci**2)))[:,None]*m; rf=d+2*ci[:,None]*m; F=.04+.96*(1-ci)**5; ev=env(rf); white=F*ev*1.2+.30*np.clip(ev-1.1,0,1)
        left=1-F; ln=np.zeros(len(J)); thr=np.zeros(len(J)); sh=np.zeros(len(J)); lw=np.zeros(len(J)); col=np.zeros(len(J)); fr=bf[J].copy()
        for go in range(7):
            a=r@N.T; e=D-P@N.T; t=np.where(a>1e-6,e/np.where(a>1e-6,a,1),1e9); t[np.arange(len(J)),fr]=1e9; f=t.argmin(1); tt=np.clip(t.min(1),0,2); P=P+r*tt[:,None]; ln+=tt; g=N[f]; co=(g*r).sum(1); k2=1-2.25*(1-co**2); tir=k2<=0; ct=np.sqrt(np.clip(k2,0,1)); Rf=np.where(tir,1,.04+.96*(1-ct)**5); z=norm(1.5*r+(ct-1.5*co)[:,None]*g); ah=z@d; through=(~tir)&(ah>.35); wt=left*(1-Rf)
            thr+=np.where(through,wt,0); sh+=np.where(through,wt*(z@up)/np.maximum(ah,.35),0); lw+=np.where(through,wt*ln,0); at=np.exp(-ln*.5); col+=np.where(~tir,wt*env(z)*at*np.where(through,.45,1.),0); left=left*Rf; r=r-2*co[:,None]*g; fr=f
        col+=left*.35; out[J]=np.stack([np.ones(len(J)),thr,sh,lw,col,white],1)
    o=out.reshape(H,SS,W,SS,6).mean((1,3)); return o
def one(a): k,i,nf=a; B,per=shape(k); return trace(k,B,per*(i+.5)/nf)
NF=24
if __name__=='__main__':
    with PP(12) as p: A=np.array(list(p.map(one,[(1,i,NF) for i in range(NF)])))
    ins=A[...,0]>.5; c=np.maximum(A[...,0],1e-6); T=A[...,1]/c; S=A[...,2]/np.maximum(A[...,1],1e-6); C=A[...,4]/c; C=np.interp(C,np.concatenate([[0],np.percentile(C[ins],[5,30,60,85,97,100])]),[0,.12,.28,.48,.72,.95,1]); Wh=A[...,5]/c
    f=lambda a,k,m: np.clip(np.round(a*k),0,m).astype(int); q=((np.clip(np.round(S*12),-16,15).astype(int)&31)<<11|f(T,15,15)<<7|f(C,15,15)<<3|f(Wh,9,7)).transpose(0,2,1); ins=ins.transpose(0,2,1); D=[]; at=[]; top=[]
    for k in range(NF):
        for x in range(W):
            y=np.where(ins[k,x])[0]; at.append(len(D)); top.append(y[0] if len(y) else 0)
            if len(y): assert len(y)==y[-1]-y[0]+1; D+=list(q[k,x,y[0]:y[-1]+1])
    wide=ins.any(2).sum(1); assert abs(np.diff(np.append(wide,wide[0]))).max()<=3,wide # no step of the turn sticks out
    at.append(len(D)); assert len(D)<65536
    w=lambda n,t,a: f'static const {t} {n}[{len(a)}] = {{'+','.join(map(str,a))+'};\n'
    o='/* baked by design/bakegem.py: the light paths through the crystal. 5 bits how far the room behind is shifted, 4 how much comes through, 4 light from inside, 3 white glint; by columns, only what lies inside */\nenum { GVW = 48, GVH = 80, GVF = 24 };\n'+w('GVAT','uint16_t',at)+w('GVTOP','uint8_t',top)+w('GV','uint16_t',D)
    open(os.path.dirname(os.path.abspath(__file__))+'/../src/gemlight.h','w').write(o); print(len(D)*2+len(at)*2+len(top),'bytes')
