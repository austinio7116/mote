# Choices for the stone ground as natural sea-floor rock: a height map that wraps, lit from the top left with real shadows, then brought down to pixels and few colours.
# rocks.py work-folder: writes rocks.pkl (name -> 112 x 112 picture) and rocks.png.
import sys,os,math,pickle,numpy as np; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from scipy import ndimage as ni
from floors import G,S,N,TAU,LT,hx,scatter
Yg,Xg=np.mgrid[0:N,0:N]/S
def blur(a,s): return ni.gaussian_filter(a,s*S,mode='wrap')
def noise(f,seed):                                         # smooth, wraps, 0..1, evenly spread
    a=blur(np.random.RandomState(seed).randn(N,N),f/2.6); r=np.argsort(np.argsort(a.ravel())); return (r/r.size).reshape(N,N)
def warp(k,f,seed): return (noise(f,seed)-.5)*2*k,(noise(f,seed+1)-.5)*2*k
def stones(P,r,lo,hi,h=(.55,.8),flat=3.0,w=(1.3,8),seed=1,sq=(.68,1.)):       # worn, lopsided stones resting on one another; gives height, which stone, and how far out on it
    z=np.full((N,N),-9.); own=np.full((N,N),-1); far=np.ones((N,N)); wx,wy=warp(w[0],w[1],seed)
    for n,(x,y) in enumerate(P):
        R=r.uniform(lo,hi); a=r.rand()*TAU; s=r.uniform(*sq); dx=(Xg+wx-x+G/2)%G-G/2; dy=(Yg+wy-y+G/2)%G-G/2; u=dx*math.cos(a)+dy*math.sin(a); v=(-dx*math.sin(a)+dy*math.cos(a))/s
        q=np.arctan2(v,u); e=R*(1+.08*np.sin(2*q+a*3)+.06*np.sin(3*q+a*5)); d=np.hypot(u,v)/e; tilt=(u*r.normal()+v*r.normal())*.07; k=d<1
        t=np.where(k,R*r.uniform(*h)*np.clip(1-d**flat,0,1)**.5+tilt+R*.10,-9.); m=t>z; z[m]=t[m]; own[m]=n; far[m]=d[m]
    return z,own,far
def lit(z,sharp=.35,k=1.,amb=.15):
    h=blur(z,sharp); gx=(np.roll(h,-1,1)-np.roll(h,1,1))*S/2*k; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*S/2*k; n=1/np.sqrt(gx*gx+gy*gy+1); v=amb+.72*np.clip((-gx*LT[0]-gy*LT[1]+LT[2])*n,0,1)
    sh=np.zeros((N,N))
    for d in range(1,9): c=np.roll(h,(int(d*.62*S*.8),int(d*.48*S*.8)),(0,1))-h-d*.62; sh=np.maximum(sh,np.clip(c*.7,0,1))      # shadow thrown down and to the right
    return v-.34*sh-.16*np.clip((blur(z,1.6)-h)*.55,0,1)
def down(v,m,ramps,clean=True):                            # to pixels: the commonest material, the mean light, then stray single pixels tidied away
    v=v.reshape(G,S,G,S).mean((1,3)); M=m.reshape(G,S,G,S).transpose(0,2,1,3).reshape(G,G,-1); mm=np.array([[np.bincount(M[j,i]).argmax() for i in range(G)] for j in range(G)]); o=np.zeros((G,G,3)); L=np.zeros((G,G),int)
    for q,r in enumerate(ramps): k=mm==q; L[k]=np.clip(v[k]*len(r),0,len(r)-1).astype(int)
    if clean:
        nb=np.stack([np.roll(L,d,a) for a in (0,1) for d in (1,-1)]); al=(nb!=L).all(0); L=np.where(al,np.median(nb,0).astype(int),L)
    for q,r in enumerate(ramps): k=mm==q; o[k]=r[np.minimum(L[k],len(r)-1)]
    return o
# shadows lean to plum, light to warm cream: brown enough never to be sand, dark enough in the cracks never to be coral
RUS=hx('46202c 602e30 843e34 a8583c cc8050 e8ac74 f8d8a8'); COC=hx('3c2428 523430 6c4840 885e4a ae8464 d0ac86 ecd4b0'); BUF=hx('30202e 58403a 846450 ac8a6a ccb08a e4d0ac f8ecd0'); PLU=hx('40202c 542c3c 703c48 8a5054 b0786c d4a48c f0d0b0')
SPO=hx('5c2028 8c3428 bc5030 dc7844 f0a470'); CRE=hx('5c4848 a08878 dcc8ac fff4dc'); MAU=hx('341c40 543058 7c4c74 a47494')
def bed(seed,ramp_gap=0): r=np.random.RandomState(seed); P,_=scatter(520,3.4,seed); return stones(P,r,2.0,2.9,seed=seed,w=(.5,4))
def boulders():                                            # A: worn boulders of every size, russet and brown, shingle between
    P,r=scatter(84,8.6,61); P=P[::-1]; z,o,f=stones(P,r,5.4,9.6,h=(.42,.7),seed=61); b,bo,_=bed(62); k=z<-5; h=np.where(k,b-3.2,z+(noise(5,63)-.5)*.9); c=r.choice([0,0,1,2],len(P)); m=np.where(k,1,c[o]); v=lit(h); return down(np.where(k,v*.86,v)+(noise(9,64)-.5)*.10,m,[RUS,COC,BUF])
def ledges():                                              # B: a shelf of layered rock worn into steps
    a=noise(34,71)*.72+noise(13,72)*.28; q=a*8; s=np.floor(q); u=q-s; h=(s+np.clip((u-.0)/.16,0,1)*.9+u*.10)*1.7+(noise(4,73)-.5)*.7; v=lit(h,.3,1.,.10); m=np.where((s.astype(int)%3)==1,1,0); lip=(u<.30)&(u>.13); return down(v+.10*lip+(noise(7,74)-.5)*.10,m,[RUS,COC])
def pillows():                                             # C: pillow lava: fat lobes squeezed out over one another, their skins wrinkled
    P,r=scatter(96,8.0,81); z,o,f=stones(P,r,6.4,9.4,h=(.5,.7),flat=2.2,w=(1.2,9),seed=81,sq=(.6,.9)); wr=np.cos(f*14+4*noise(9,83)*3)*.34*(f>.25)*(f<.95); v=lit(z+wr); return down(v-.03,np.where(o<0,1,r.choice([0,0,1],len(P))[o]),[RUS,PLU])
def crags():                                               # F: broken crags: sharp faces, each leaning its own way, with deep clefts; no wide face so pale that it could be sand
    P,r=scatter(74,8.6,121); P=np.array(P); wx,wy=warp(1.2,6,122); dx=(Xg+wx-P[:,0,None,None]+G/2)%G-G/2; dy=(Yg+wy-P[:,1,None,None]+G/2)%G-G/2; H=r.uniform(0,3,len(P))[:,None,None]-np.hypot(dx,dy)*r.uniform(.45,.7,len(P))[:,None,None]+dx*r.normal(0,.28,len(P))[:,None,None]+dy*r.normal(0,.28,len(P))[:,None,None]
    q=np.sort(H,0); o=H.argmax(0); h=q[-1]*1.15; e=q[-1]-q[-2]; big=noise(28,123); cl=np.clip(1-e/.7,0,1)*(big<.55); h=h-2.2*cl+(noise(4,124)-.5)*.5; v=lit(h,.28,1.); v=v-np.clip(blur(v,2.2)-.55,0,1)*.9; return down(v+.03,r.choice([0,0,0,1],len(P))[o],[hx('2a1630 4c2434 7c3a34 a8583c cc8050 e8ac74 f8d8a8'),hx('24182c 40282e 62403a 885e4a ae8464 d0ac86 ecd4b0')])
def banded():                                              # D: boulders of banded stone, cream lines winding through russet
    P,r=scatter(62,10.2,101); z,o,f=stones(P,r,7.4,10.6,h=(.42,.65),seed=101); b,bo,_=bed(102); k=z<-5; h=np.where(k,b-3.2,z); a=r.rand(len(P))*TAU; sp=r.uniform(.95,1.25,len(P)); t=(Xg*0); P=np.array(P); dx=(Xg-P[o,0]+G/2)%G-G/2; dy=(Yg-P[o,1]+G/2)%G-G/2; wx,_=warp(3.4,9,103)
    w=(dx*np.cos(a[o])+dy*np.sin(a[o])+wx+.045*(dx*-np.sin(a[o])+dy*np.cos(a[o]))**2)*sp[o]; c=np.cos(w)+.5*np.cos(w*.43+a[o]); m=np.where(k,1,np.where(c>.95,2,np.where(c<-.75,1,0))); v=lit(h); return down(np.where(k,v*.86,v),m,[RUS,PLU,BUF])
def living():                                              # E: old boulders with sea life growing on them: orange sponge, mauve crust, barnacles
    P,r=scatter(72,9.4,111); z,o,f=stones(P,r,6.2,9.8,h=(.42,.65),seed=111); b,bo,_=bed(112); k=z<-5; h=np.where(k,b-3.2,z+(noise(5,113)-.5)*.8); m=np.where(k,0,r.choice([0,1,1],len(P))[o]); kind=r.permutation(np.arange(len(P))%7)[o]; g=noise(9,114)
    mv=(kind==1)&(g+.55*(1-f)>.62)&~k; m[mv]=2; h=h+.5*blur(mv*1.,.3); so=(kind==3)&(noise(8,116)+.8*(1-f)>.80)&~k&(f<.8); m[so]=3; dots=np.cos(Xg*TAU/3)*np.cos(Yg*TAU/3); h=h+1.3*blur(so*1.,.45)-so*.55*(dots>.45)
    ba=(kind==5)&~k&(f<.8); Q,_=scatter(420,2.7,118)
    for x,y in Q:
        j,i=int(y*S)%N,int(x*S)%N
        if ba[j,i]: d=np.hypot((Xg-x+G/2)%G-G/2,(Yg-y+G/2)%G-G/2); h=np.where(d<1.3,h+1.0*np.sqrt(np.clip(1-(d/1.3)**2,0,1))-.9*(d<.45),h); m[d<1.15]=4
    v=lit(h); return down(np.where(k,v*.86,v)+.04*(m>1),m,[COC,RUS,MAU,SPO,CRE])
GREYW=hx('2a2230 463a3e 685a56 8c7c72 b0a08c d0c2a8 eee4cc'); GREYB=hx('24182c 40282e 62403a 885e4a ae8464 d0ac86 ecd4b0')
# THE ONE IN THE GAME: the crags at half the size in warm grey, with no rock repeated in the tile (crags1 to crags4 are layouts to choose from)
def wide(seed):
    D=2*G; X2=Xg*2; Y2=Yg*2; r=np.random.RandomState(seed); P=np.zeros((0,2)); n=4*74
    for _ in range(n*60):
        p=r.rand(2)*D; q=(p-P+D/2)%D-D/2
        if (np.hypot(q[:,0],q[:,1])>8.6).all(): P=np.vstack([P,p])
        if len(P)>=n: break
    n=len(P); wx,wy=warp(1.2,3,seed+1); A=r.uniform(0,3,n); B=r.uniform(.45,.7,n); C1=r.normal(0,.28,n); D1=r.normal(0,.28,n); t1=np.full((N,N),-99.); t2=t1.copy(); o=np.zeros((N,N),int)
    live=np.ones(n,bool); keep=r.rand(n)<.12
    for turn in range(4):                       # chips are taken away until the slabs meet along clean cracks, all but a few
        t1[:]=-99; t2[:]=-99
        for i in np.where(live)[0]:
            x,y=P[i]; dx=(X2+wx-x+D/2)%D-D/2; dy=(Y2+wy-y+D/2)%D-D/2; d=np.hypot(dx,dy); H=A[i]-d*B[i]+dx*C1[i]+dy*D1[i]-np.maximum(0,d-34)*.5; w=H>t1; t2=np.where(w,t1,np.maximum(t2,H)); t1=np.where(w,H,t1); o[w]=i
        ar=np.bincount(o.ravel(),minlength=n)/S/S; small=(ar<70)&~(keep&(ar>9))
        if turn<3: live&=~small
    brown=(ar<45)&(ar>8)
    f=.5; t=t1/2; e=(t1-t2)/2; big=noise(14,seed+2); cl=np.clip(1-e/(.7*f**.6),0,1)*(big<.55); h=t*1.15-2.2*f**.6*cl+(noise(4*f**.6,seed+3)-.5)*.5*f**.5; v=lit(h,.28,1.); v=v-np.clip(blur(v,1.1)-.55,0,1)*.9
    return down(v+.03,brown[o].astype(int),[GREYW,GREYB])
def crags1(): return wide(211)
def crags2(): return wide(231)
def crags3(): return wide(251)
def crags4(): return wide(261)
R=dict(boulders=boulders,ledges=ledges,pillows=pillows,banded=banded,living=living,crags=crags,crags1=crags1,crags2=crags2,crags3=crags3,crags4=crags4)
def one(k): return R[k]()
if __name__=='__main__':
    from multiprocessing import Pool; from PIL import Image
    with Pool(10) as p: A=dict(zip(R,p.map(one,R,chunksize=1)))
    pickle.dump(A,open(sys.argv[1]+'/rocks.pkl','wb')); o=Image.new('RGB',(5*510,2*510))
    for i,k in enumerate(R): o.paste(Image.fromarray(A[k].clip(0,255).astype(np.uint8)).crop((0,0,100,100)).resize((500,500),0),(i%5*510,i//5*510))
    o.save(sys.argv[1]+'/rocks.png')
