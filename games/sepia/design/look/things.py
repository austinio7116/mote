# Things on the sea bed, sea growths, and the big cuttlefish and letters of the title.
import sys,os; sys.path.insert(0,os.path.dirname(__file__))
import creat as K, numpy as np, math
from creat import hx,TAU,S,C,NF
from PIL import Image
ROSE=hx('5c2450 9c3c74 d8689c f8a4c0 ffdcE4'.lower()); PEA=hx('8c88c4 c4c4ec f0f0ff ffffff'); NAC=hx('684c84 b080b8 f0b8d8 fff0f4'); STO=hx('2c3050 444c70 667092 8c98b4 b8c4d4 e4ecf0'); MOS=hx('1c4848 2c6c5c 4c9870'); GLO=hx('c8501c ff9030 ffd060 fff8c8'); ARC=hx('241c40 3a3060 584c84 8078b0 b4b0dc'); NIG=hx('080618 100c28')
INK=hx('140c30 28185c 482c94 8058d0 c8a8ff'); MIR=hx('3c6c9c 70b4d8 b8f0f8 ffffff'); 
def pearl(f):                                      # a scallop, open, breathing, with a pearl in it
    t=f/NF*TAU; m=K.M(0); o=.5+.5*S(t)
    for g,(cy,r1) in enumerate(((-.6,1.),(1.8,.8))):
        P=[]
        for i in range(29): q=math.pi*(1.04+.92*i/28) if g==0 else math.pi*(.04+.92*i/28); w=1+.10*C(i*TAU/4); P.append((C(q)*6.7*w,cy+S(q)*(6.6+.5*o if g==0 else 5.0)*w))
        m.fin(P+[(0,2.2)],1 if g==0 else 1,z=-2+g*.2,bias=-.10+.12*g,rib=lambda x,y:.20*np.cos(np.arctan2(x,np.abs(y-1.6)+.6)*8))
    m.ell(0,.9,4.6,2.6,3,z=-1.5,h=.8,bias=.0); m.ell(0,.4,2.75,2.75,2,z=0,h=2.7,bias=.12)
    return m.out([ROSE,PEA,NAC],strong=(2,))[0]
def stone(ax,f):                                   # a boulder; it really rolls
    m=K.M(0); r=np.random.RandomState(3); q=f/NF*TAU; m.ell(0,0,7.4,7.2,1,z=0,h=6.6,bias=-.04)
    x=K.PX/7.4; y=K.PY/7.2; z=np.sqrt(np.clip(1-x*x-y*y,0,1)); c,s=math.cos(q),math.sin(q); X,Y,Z=(x*c-z*s,y,x*s+z*c) if ax else (x,y*c-z*s,y*s+z*c)
    for i in range(20):
        p=r.randn(3); p/=np.linalg.norm(p); d=X*p[0]+Y*p[1]+Z*p[2]; k=d>(.90+.07*r.rand()); 
        if i<7: m.m[k&(m.m>0)]=2
        else: m.v[k]-=.16; k2=(d>.86)&~k; m.v[k2&(i%2==0)]+=.05
    return m.out([STO,MOS])[0]
def den(f):                                        # home: a warm hollow in the rock
    t=f/NF*TAU; m=K.M(0); r=np.random.RandomState(8)
    for i in range(8): q=i/8*TAU+.35+r.rand()*.25; m.ell(C(q)*7.2,S(q)*6.9,3.0+r.rand()*1.3,2.2+r.rand()*.9,1,z=r.rand(),h=2.6,rot=q+math.pi/2)
    m.ell(0,.3,6.3,6.0,2,z=1.0,h=.2,bias=-.3); m.ell(0,1.7+.3*S(t),4.9,4.3,3,z=1.6,h=.8,bias=-.42+.05*S(t)); m.ell(0,2.4+.3*S(t),3.2,2.6,3,z=2.6,h=.8,bias=-.05+.07*S(t+1)); 
    for i in range(3): q=(1.2,3.9,5.3)[i]; m.ell(C(q)*7.6,S(q)*7.6,1.2,1.2,4,z=4,h=1,bias=.05)
    return m.out([ARC,NIG,GLO,hx('a03468 e8689c ffb4c8')])[0]
def sac(f):
    t=f/NF*TAU; m=K.M(0); w=.25*S(t); m.ell(0,.8,4.9+w,4.7-w,1,z=0,h=4.6,bias=.0); m.ell(-1.5,-1.0,1.3,1.0,2,z=4.4,h=.5,bias=.4,rot=-.6)
    for i in range(5): q=-math.pi/2+(i-2)*.5; m.cap((C(q)*3.4,.8+S(q)*3.6),(C(q)*5.0+.6*S(t+i),.4+S(q)*6.0),.7,.35,1,z0=1,bias=.2)
    return m.out([INK,hx('e0d0ff ffffff')])[0]
def mirror(f):
    m=K.M(math.pi/4 if f==0 else -math.pi/4); m.ell(0,0,3.6,7.8,1,z=0,h=2.6); m.ell(0,0,2.5,6.7,2,z=1.8,h=.7,bias=-.04)
    k=(m.m==2)&(np.abs(m.lx+.3)<.6); m.v[k]+=.4; k=(m.m==2)&(m.lx>1.2); m.m[k]=3
    return m.out([ROSE,MIR,NAC],strong=(2,))[0]
BGR=hx('123c34 1c6044 34904c 6cc05c b4e87c'); PET=hx('a03874 d86ca0 f4a4c4 fcd4e0 fffaf6'); COR=hx('b06018 f0a828 ffe070 fffad0'); BLU=hx('701c50 a83470 e060a0 ffa0c4')
def bud(f,w):                                      # an anemone flower from above. 0-2 shut and swelling, 3-5 open and tiring, 6 bursting open, 7 folding shut; w: sway
    m=K.M(.10*S(w*TAU/4)); t=w*TAU/4
    if f<3:
        r=(4.3,5.0,5.7)[f]; m.ell(0,.4,r,r*1.02,1,z=0,h=r*.9,pat=lambda u,v:.16*np.cos(np.arctan2(u,-v)*6)*np.clip(np.hypot(u,v)/r,0,1))
        for i in range(6): q=i/6*TAU+.5; m.cap((C(q)*(1.1+f*.35),S(q)*(1.1+f*.35)),(C(q)*.3,S(q)*.3),.75+.14*f,.5,4,z0=r*.9,bias=(-.1,.05,.2)[f])
        return m
    n=9; R={3:6.5,4:6.1,5:5.3,6:4.7,7:4.0}[f]; wd={3:1.65,4:1.6,5:1.5,6:1.35,7:1.25}[f]; cu={3:0,4:.3,5:1.3,6:1.9,7:2.6}[f]      # cu: how far the tips curl up and in
    if f>5: m.ell(0,.3,4.9,4.9,1,z=-2,h=2.6,pat=lambda u,v:.16*np.cos(np.arctan2(u,-v)*6))
    for ring in (0,1):
        for i in range(n-ring*3):
            q=(i+ring*.5)/(n-ring*3)*TAU; rr=R*(1-.34*ring)*(1+.05*S(t+i*2.1)); P=[(C(q)*rr*u,S(q)*rr*u) for u in (.18,.55,.84,1-.10*min(cu,2))]
            m.tube(P,[wd*.45,wd*.95,wd,wd*.55],2,zs=[ring,ring+.5,ring+.6+cu*.5,ring+.4+cu],bias=-.05+.07*ring+(.0 if i%2 else -.05),pat=lambda u:-.24*(1-u),flat=.7)
    m.ell(0,0,1.9 if f<6 else 1.4,1.9 if f<6 else 1.4,3,z=2.2,h=1.4)
    for i in range(6): q=i/6*TAU+.3*S(t); m.ell(C(q)*1.5,S(q)*1.5,.42,.42,3,z=3.4,h=.4,bias=.25)
    return m
def buds(): return [bud(f,w).out([BGR,PET,COR,BLU],strong=(3,))[0] for f in range(8) for w in range(4)]
def growth(k,f):                                   # quiet colours: these are scenery
    t=f/NF*TAU; m=K.M(0); r=np.random.RandomState(k)
    A=[hx('2a3c70 3c5c94 5884b4 88b4d4'),hx('44285c 683c7c 94589c c084b8'),hx('5c3c44 8c5c54 b88468 dcb48c'),hx('1c5458 2c7c78 4ca898 84d0b4')][k%4]; B=hx('c8a0b8 f0d4dc')
    if k==0 or k==5:                                 # a sea fan leaning in the swell
        for i in range(7):
            q=-math.pi/2+(i-3)*.30; L=5.8-abs(i-3)*.5; P=[(0,4)]
            for j in range(1,5): u=j/4; P.append((C(q)*L*u*1.2+S(t+u*1.4)*1.3*u*u,4+S(q)*L*u*1.45))
            m.tube(P,[.62,.55,.5,.45,.4],1,z=i%2*.3,pat=lambda u:.16*u)
    elif k==1:                                       # tube sponges
        for x,y,h in ((-2.6,2.6,5.2),(2.4,3.0,4.2),(0,4.0,6.6)): m.cap((x,y),(x+.3*S(t+x),y-h),1.5,1.9,1,z0=y,z1=y+2); m.ell(x+.3*S(t+x),y-h,1.2,.9,2,z=y+4,h=.1,bias=-.4)
        return m.out([A,hx('140c28 140c28')])[0]
    elif k==2:                                       # an anemone
        for i in range(12): q=i/12*TAU; l=4.9+.5*S(t+i*2); e=S(t+i*.9)*.3; m.tube([(C(q)*1.4,S(q)*1.2+.6),(C(q+e*.4)*l*.62,S(q+e*.4)*l*.5+.4),(C(q+e)*l,S(q+e)*l*.86)],[.8,.7,.55],1,z=S(q),pat=lambda u:.25*u-.05)
        m.ell(0,.6,1.7,1.4,2,z=2,h=.6,bias=-.1); return m.out([A,hx('8c5470 c88898')])[0]
    elif k==3:                                       # bulb weed
        for i in range(5): x=(i-2)*1.9; h=4+(i*7%3)*1.1; q=S(t+i*.8)*.9; m.tube([(x*.5,4.4),(x*.8+q*.4,4.4-h*.5),(x+q,4.4-h)],[.6,.55,.5],1,z=i*.2,bias=-.15); m.ell(x+q,4-h,1.25,1.35,1,z=1+i*.2,h=1.1,bias=.12)
    elif k==4:                                       # a starfish
        for i in range(5): q=-math.pi/2+i*TAU/5+.2; m.cap((0,0),(C(q)*4.3,S(q)*4.3),1.5,.7,1,bias=.05*S(t*0+i))
        m.ell(0,0,1.4,1.4,1,z=.6,h=1,bias=.1)
    return m.out([A,B])[0]
# ------------------------------------------------ the title
BW,BH,BF=104,66,16
SKN=15
def big(f,view=None):                               # view: (pixels, units in a pixel, middle x, middle y), for the icon
    n_,z_,x_,y_=view or (112,1,0,0); K.N=N=n_; s=3 if view is None else 6; K.SS=s; yy,xx=np.mgrid[0:N*s,0:N*s]; K.PX=((xx+.5)/s-N/2)*z_+x_; K.PY=((yy+.5)/s-N/2)*z_+y_; t=f/BF*TAU; m=K.M(0); EY=(-24.5,-3.0)
    Y=lambda x:-1.5+3.0*math.exp(-((x-10)/30)**2)*0+.02*x                                          # the line of its back sags a little to the tail
    # far fin
    # arms: eight, hanging forward, tips curling; two held high as cuttlefish do when they are curious
    arms=[(-30,-7,2.55,-1.5,17,2.9,-1),(-31,-3,2.85,-.9,19,3.0,-.5),(-31,1,3.1,.5,19,3.0,.5),(-30,4.5,-2.9,.7,18,2.9,1),(-28,7.5,-2.6,.8,16,2.7,1.6),(-32,-5,2.75,.9,14,2.6,2.4),(-31,3,3.05,-.9,15,2.5,2.8)]
    for i,(x,y,q,cu,L,r,z) in enumerate(arms):
        P=[(x,y)]; a=q if q>0 else q+TAU
        if q<0: a=q
        n=13
        for j in range(1,n): u=j/(n-1); w=a+cu*u*u*1.5*(1 if q>0 else -1)+.30*u*S(t-u*2.6+i*1.3); x+=C(w)*L/(n-1)*1.0; y-=S(w)*L/(n-1); P.append((x,y))
        m.tube(P,list(np.linspace(r,.55,n)),1,z=z*2-4,bias=-.10 if i<2 else 0)
    # head and body
    m.ell(-23,-.5,10.0,9.0,1,z=1,h=9)
    n=30; X=np.linspace(-14,43,n); U=np.linspace(0,1,n); R=np.interp(U,[0,.08,.3,.55,.8,.94,1],[9.5,11.6,13.6,12.6,7.8,3.4,1.6]); 
    from scipy.interpolate import PchipInterpolator as PC
    uu=np.clip((K.PX+22.5)/67.,0,1); rr=PC([0,.10,.22,.40,.60,.80,.94,1],[6.5,10.6,12.6,13.6,12.2,7.9,3.6,.8])(uu); ce=-1.5+.045*(K.PX-5); b=(K.PY-ce)/np.maximum(rr,.1); kk=np.sqrt(np.clip(1-b*b,0,1)); sl=np.gradient(rr,z_/s,axis=1)*kk; nn=np.sqrt(b*b+kk*kk+sl*sl)
    m._put((np.abs(b)<=1)&(K.PX>-22.5)&(K.PX<44.5),kk*rr*.95,-sl/nn,b/nn,kk/nn,1)
    # the skirt: a long frill low on its side, a wave always running along it
    lx=K.PX; ly=K.PY; u=np.clip((lx+17)/61.,0,1); Rr=np.interp(u,U,R); cy=-1.5+.045*(lx-5); top=cy+Rr*.36; ph=u*TAU*3.1-t; dep=(4.6+2.1*np.sin(ph))*np.clip(np.minimum(u*7,(1.02-u)*7),0,1); bot=top+Rr*.42+dep; k=(ly>top)&(ly<bot)&(lx>-17)&(lx<44.5); v=.60+.24*np.cos(ph-.9)+.10*(ly-top)/(bot-top+.01)-.30*np.exp(-(ly-top)/1.1)
    m.z[k]=30; m.m[k]=2; m.v[k]=v[k]; e=k&(ly>bot-1.0); m.v[e]=.99
    # a crease between head and mantle, and light from above through the water
    c=(m.m==1)&(np.abs((lx+14.6)-.05*(ly+1)**2*.35)<.8)&(ly>-12)&(ly<9)&(lx<-9)&(lx>-17); m.v[c]-=.22
    # the eye
    ex,ey=EY; m.ell(ex,ey,5.6,5.0,1,z=9,h=3.0,bias=.06); d=np.hypot((lx-ex)/4.3,(ly-ey-.2)/3.7); k=d<1; m.z[k]=40; m.m[k]=3; m.v[k]=.35+.5*np.clip((ly-ey)[k]/3.7,-1,1)*.5+.25*(np.cos(np.arctan2(ly-ey,lx-ex)*9)[k]>0)*.5; k=(d>.86)&(d<1.12); m.m[k]=4; m.v[k]=.1
    bl=1.0 if f not in () else .3
    w=(np.abs(ly-(ey+.1+1.25*np.cos((lx-ex)*TAU/4.5)*np.clip(1-np.abs(lx-ex)/6,0,1)))<.95)&(np.abs(lx-ex)<3.3); m.m[w]=4; m.v[w]=.1
    g=(np.hypot(lx-ex+1.6,ly-ey+2.0)<.95); m.m[g]=5; m.v[g]=.9
    sk=[(q,)*3 for q in range(10,10+16*SKN,16)][:SKN]
    G=[(q,q,q) for q in range(0,15)]; im,ix=m.out([G,G,hx('8c4818 d88c2c ffc848 fff09c'),NIG,hx('ffffff ffffff')],strong=(3,4,5)); return ix
def logo():                                        # the same five letters, given real thickness
    q_=np.array(Image.open(os.path.dirname(os.path.abspath(__file__))+'/../../assets/logo.png').convert('RGBA')).astype(int); a=(q_[...,3]>127)&(q_[...,:3].sum(2)>270)
    from scipy import ndimage as ni
    A=np.pad(a,4); u=np.kron(A,np.ones((4,4))); u=ni.gaussian_filter(u,3.0)>.5; d=ni.distance_transform_edt(u)/4; q=np.clip(d/4.2,0,1); h=np.sqrt(1-(1-q)**2)*4.2; h=ni.gaussian_filter(h,1.2)
    gy,gx=np.gradient(h*4); n=np.sqrt(gx*gx+gy*gy+1); v=(gx*.48*-1*-1+gy*.62+.62)/n; v=np.where(u,v,0)
    H,W=A.shape; o=np.zeros((H,W),np.uint8)
    for j in range(H):
        for i in range(W):
            k=u[j*4:j*4+4,i*4:i*4+4]
            if k.sum()>=8: o[j,i]=1+int(np.clip(v[j*4:j*4+4,i*4:i*4+4][k].mean()*.98*14+.8,0,13))
    return o
def sheets():
    return dict(pearl=[pearl(f) for f in range(8)],stone=[stone(a,f) for a in (0,1) for f in range(8)],den=[den(f) for f in range(8)],sac=[sac(f) for f in range(8)],mirror=[mirror(0),mirror(1)],bud=buds(),grow=[growth(k,f) for k in range(6) for f in range(8)])
if __name__=='__main__':
    import pickle; from multiprocessing import Pool
    T=sheets(); lg=logo()
    with Pool(12) as p: B=np.array(p.map(big,range(BF)))
    print('big',B.shape); m=(B[...,0]>0).any(0); ys,xs=np.where(m); print(xs.min(),xs.max(),ys.min(),ys.max())
    B=B[:,ys.min():ys.max()+1,xs.min():xs.max()+1]; pickle.dump((T,B,lg),open(sys.argv[1]+'/things.pkl','wb'))
    Z=5; o=np.zeros((24*3+24,24*8,3),np.uint8)+np.array((70,66,120),np.uint8)
    def put(im,x,y): a=im[...,3]>0; o[y:y+24,x:x+24][a]=im[a][:,:3]
    for i in range(3): put(T['pearl'][i*2],i*24,0); put(T['sac'][i*2],i*24+72,0)
    put(T['mirror'][0],144,0); put(T['mirror'][1],168,0)
    for i in range(4): put(T['stone'][i*2],i*24,24); put(T['den'][i*2],96+i*24,24)
    for k in range(6): put(T['grow'][k*8],k*24,48); put(T['grow'][k*8+3],k*24,72)
    a=Image.fromarray(o).resize((24*8*Z,96*Z),0)
    pal=lambda ix:np.where(ix[...,:1]==0,40,np.where(ix[...,:1]<3,ix[...,1:]*16+20,200)).repeat(3,2).astype(np.uint8)
    h,w=B.shape[1:3]; b=Image.new('RGB',(960,h*4*2+10)); [b.paste(Image.fromarray(pal(B[i*4])).resize((w*4,h*4),0),((i%2)*480,(i//2)*(h*4+8))) for i in range(4)]
    l=Image.fromarray((lg*17).astype(np.uint8)).resize((lg.shape[1]*4,lg.shape[0]*4),0).convert('RGB')
    q=Image.new('RGB',(960,a.height+b.height+l.height)); q.paste(a,(0,0)); q.paste(b,(0,a.height)); q.paste(l,(0,a.height+b.height)); q.save(sys.argv[1]+'/things.png')
