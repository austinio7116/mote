# The cuttlefish diving into its hole: the same animal as creat.py's, built solid, bent along a path that goes over the lip and down, seen from above.
import sys,math,pickle,numpy as np
from creat import LT,GREY,FINR,EYE,PUP
N=24; SS=6; NFR=24; DARK=17.; TAU=2*math.pi; RH=7.4
D=[-6.5,-7.4,-8.1,-8.3,-6.6,-4.2,-1.8,.4,2.4,4.4,6.4,8.2,10,11.8,13.5,15.2,17,18.8,20.6,22.5,24.5,26.6,28.8,31]      # how far along the path the middle of the body is; first it gathers itself
l_=np.linspace(-40,60,4001); ph=np.radians(90)*np.clip((l_+.5)/11.5,0,1); dl=l_[1]-l_[0]
pp=np.cumsum(np.cos(ph))*dl; zz=-np.cumsum(np.sin(ph))*dl; i0=np.searchsorted(l_,0); pp-=pp[-1]
def grid(a,b,na,nb): u,v=np.meshgrid(np.linspace(*a,na),np.linspace(*b,nb)); return u.ravel(),v.ravel()
def ell(c,r,mat,n=130):
    u,v=grid((0,TAU),(0,math.pi),n*2,n); d=np.stack([np.sin(v)*np.cos(u),np.sin(v)*np.sin(u),np.cos(v)],1); nn=d/np.array(r); nn/=np.linalg.norm(nn,axis=1)[:,None]; return np.array(c)+d*r,nn,np.full(len(u),mat)
def body(k):                                    # (side, forward, up)
    o=[]; t=k*1.25; g=np.interp(k,[0,2,3,5,7,21],[0,1,1,.1,0,0]); run=np.interp(k,[3,6],[0,1]); fl=np.interp(k,[8,12],[0,1])      # fl: fins opened wide for the way down; g: gathered; run: streamlined
    wide=1+.13*g-.05*run; long=1-.10*g+.06*run
    o.append(ell((0,-2.4,.3),(4.0*wide,6.2*long,3.4*wide),1)); o.append(ell((0,4.1,.2),(3.0,2.7,2.2),1,90))
    q,w=grid((-.80*math.pi,.80*math.pi),(0,1),420,26); a=np.abs(q); amp=.95+.55*run; wd=(1.9+amp*np.sin(4.6*a-t)+fl*(2.3+1.1*np.sin(k*1.7))*np.sin(np.clip(a,0,2.5)/2.5*math.pi)**.7)*w; s=np.sin(q)*(3.7*wide+wd)*(1-.10*np.maximum(0,np.cos(q))); b=-2.4-np.cos(q)*(5.9*long+wd*.7); h=-.4+1.1*w*np.cos(4.6*a-t)+fl*w*2.3*np.sin(3.2*a-k*1.7)*np.sign(q); sl=.55*np.sin(4.6*a-t)
    n=np.stack([sl*np.sign(q)*.6,sl*.5,np.ones_like(q)],1); n/=np.linalg.norm(n,axis=1)[:,None]; o.append((np.stack([s,b,h],1),n,np.full(len(q),2)))
    for i,(sx,ln,sp) in enumerate([(-2.5,4.6,-.9),(2.5,4.6,.9),(-1.5,5.6,-.45),(1.5,5.6,.45),(-.5,5.0,-.1),(.5,5.0,.1)]):   # arms: flung open, then swept together to a point
        u,v=grid((0,1),(0,TAU),60,24); r=np.interp(u,[0,.25,.5,.75,1],[1.,.85,.7,.55,.42]); f=(1+1.3*g)*(1-run)+(-.62)*run; ln2=ln*(1-.18*g+.16*run)
        cs=sx*.8+(sp*1.6*f if run<1 else -sx*.42)*u+(.7*(1-run)+.22)*u*np.sin(t+i*1.1+u*2.2); n=np.stack([np.cos(v),0*v,np.sin(v)],1); o.append((np.stack([cs,5.2+ln2*u,-.3+0*u],1)+n*r[:,None],n,np.full(len(u),1)))
    for e in (-1,1): o.append(ell((e*2.75,4.5,1.9),(1.35,1.3,1.2),3,50)); o.append(ell((e*3.05,4.8,2.7),(.62,.85,.55),4,30))
    return [np.concatenate([x[j] for x in o]) for j in range(3)]
def frame(j):
    dr,k=j; P,n,m=body(k); l=P[:,1]+D[k]; w=(l-6)*.085*np.interp(k,[8,12],[0,1])+np.interp(k,[9,23],[0,3.4]); P[:,0],P[:,2]=P[:,0]*np.cos(w)-P[:,2]*np.sin(w),P[:,0]*np.sin(w)+P[:,2]*np.cos(w); n[:,0],n[:,2]=n[:,0]*np.cos(w)-n[:,2]*np.sin(w),n[:,0]*np.sin(w)+n[:,2]*np.cos(w); run=np.interp(k,[4,8],[0,1])*np.interp(k,[12,20],[1,.5]); s=P[:,0]+run*1.15*np.sin(l*.36-k*.95)*np.interp(P[:,1],[-10,6],[1.25,.35])    # the tail beats as it goes
    f=np.interp(l,l_,ph); y=np.interp(l,l_,pp)+P[:,2]*np.sin(f); z=np.interp(l,l_,zz)+P[:,2]*np.cos(f); n2=np.stack([n[:,0],n[:,1]*np.cos(f)+n[:,2]*np.sin(f),-n[:,1]*np.sin(f)+n[:,2]*np.cos(f)],1)
    c=1/(1-np.minimum(z,0)/62); y=y*c; s=s*c; a=dr*math.pi/2; F=np.array((math.sin(a),-math.cos(a))); R=np.array((math.cos(a),math.sin(a)))
    mid=int(round(float(np.clip(np.interp(D[k],l_,pp),-30,3)))); X=s*R[0]+(y-mid)*F[0]; Y=s*R[1]+(y-mid)*F[1]; nx=n2[:,0]*R[0]+n2[:,1]*F[0]; ny=n2[:,0]*R[1]+n2[:,1]*F[1]
    v=.30+.62*(nx*LT[0]+ny*LT[1]+n2[:,2]*LT[2]); v=np.where(m==2,v-.12+.20*np.interp(k,[8,12],[0,1]),v-.07*np.interp(k,[8,12],[0,1])*(m==1)); v=np.where(m==3,v+.12,v)-np.clip(-z/DARK,0,1)*.24
    G=N*SS; ix=np.floor((X+N/2)*SS).astype(int); iy=np.floor((Y+N/2)*SS).astype(int); q=(ix>=0)&(iy>=0)&(ix<G)&(iy<G)&(n2[:,2]>-.05)&(z>-DARK); o=np.argsort(z[q]); c_=(iy*G+ix)[q][o]
    M=np.zeros(G*G,int); V=np.zeros(G*G); Z=np.zeros(G*G); M[c_]=m[q][o]; V[c_]=v[q][o]; Z[c_]=z[q][o]; M,V,Z=[x.reshape(N,SS,N,SS).transpose(0,2,1,3).reshape(N,N,-1) for x in (M,V,Z)]
    out=np.zeros((N,N),np.uint8); base={1:(0,9),2:(9,6),3:(15,3),4:(18,2)}
    for j in range(N):
        for i in range(N):
            b=np.bincount(M[j,i],minlength=5).astype(float)
            if b[1:].sum()<SS*SS*.42: continue
            b[0]=0; b[3]*=2.6; b[4]*=2.6; t=int(b.argmax()); w=M[j,i]==t; o0,nl=base[t]; out[j,i]=(o0+1+int(np.clip(math.floor(V[j,i][w].mean()*nl),0,nl-1)))|(64 if Z[j,i][w].mean()<-1.2 else 0)
    return out,mid
if __name__=='__main__':
    from multiprocessing import Pool
    with Pool(12) as p: r=p.map(frame,[(d,k) for d in range(4) for k in range(NFR)])
    x,y=np.meshgrid(np.arange(N)-11.5,np.arange(N)-11.5); th=np.arctan2(y,x); mask=np.hypot(x,y)<7.6*(1+.05*np.sin(2*th+.7)+.05*np.sin(5*th+2.1)+.045*np.sin(8*th))      # the hole, as opts.py's home M draws it
    pickle.dump((np.array([a for a,_ in r]),[r[k][1] for k in range(NFR)],mask.astype(np.uint8)),open(sys.argv[1]+'/dive.pkl','wb'))
