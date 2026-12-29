# Drawing kit for the tower defence pictures: everything is made at true size, 1 pixel = 1 pixel.
import numpy as np, math
from PIL import Image
def hx(s): return [tuple(int(c[i:i+2],16) for i in (0,2,4)) for c in s.split()]
R=dict(
 gold=hx('4a2a24 8a5228 cc8a34 ffc85c fff0b0'), wood=hx('2a1c28 4a2e32 704640 9c6a4c c89868'),
 steel=hx('20263e 3e4a6a 6a7c9c a8bcd0 eaf6ff'), rune=hx('123c66 1c74a8 3cc4ec a0f0ff f4ffff'),
 red=hx('3c1428 74202e b43a38 e86a48 ffb080'), iron=hx('14101a 2a222e 463842 6c5258 9c7c78'),
 rust=hx('2a1418 54241e 8c4024 c46a34 f0a860'), hide=hx('18241e 2c4632 4a6c40 789452 b0c078'),
 bone=hx('3a3038 6c5c58 a89878 dccca0 fff8dc'), fire=hx('8c1418 e03020 ff7a28 ffc850 fff8c0'),
 stone=hx('242840 3e4662 606c8a 8c9cb4 c4d4e0'), dead=hx('101420 222a3a 3c4858 64747e 98a8a8'),
 snow=hx('4a6492 7694bc a4c0da d0e4f0 ffffff'), coal=hx('0c0a12 1a1620 2c2630 443a44 645660'))
L=np.array([-.5,-.68,.54]); L=L/np.linalg.norm(L)
class Cv:
    def __init__(s,w,h): s.w,s.h=w,h; s.c=np.zeros((h,w,3)); s.a=np.zeros((h,w),bool); s.g=np.zeros((h,w),bool)
    def put(s,m,col,sep=True):
        if sep:                                       # a dark seam under each new part, so parts read apart without outlines
            d=np.zeros_like(m); d[1:]|=m[:-1]; d[:,1:]|=m[:,:-1]; d&=~m&s.a; s.c[d]*=.62
        s.c[m]=col[m]; s.a|=m; s.g&=~m
    def _sh(s,m,n,ramp,bias=0,sep=True):
        r=np.array(R[ramp] if isinstance(ramp,str) else ramp,float); v=n@L
        i=np.clip(np.floor((v*.62+.36+bias)*len(r)),0,len(r)-1).astype(int); s.put(m,r[i],sep)
    def E(s,cx,cy,rx,ry,ramp,bias=0,sep=True):
        y,x=np.mgrid[0:s.h,0:s.w]; u=(x+.5-cx)/rx; v=(y+.5-cy)/ry; q=u*u+v*v; m=q<=1
        s._sh(m,np.dstack([u,v,np.sqrt(np.clip(1-q,0,1))]),ramp,bias,sep)
    def C(s,x0,y0,x1,y1,r0,ramp,r1=None,bias=0,sep=True):
        r1=r0 if r1 is None else r1; y,x=np.mgrid[0:s.h,0:s.w]; x=x+.5; y=y+.5; dx,dy=x1-x0,y1-y0; l=dx*dx+dy*dy or 1
        t=np.clip(((x-x0)*dx+(y-y0)*dy)/l,0,1); r=r0+(r1-r0)*t; u=(x-x0-t*dx)/r; v=(y-y0-t*dy)/r; q=u*u+v*v
        s._sh(q<=1,np.dstack([u,v,np.sqrt(np.clip(1-q,0,1))]),ramp,bias,sep)
    def B(s,x,y,w,h,ramp,k=2,sep=True):                # plate: lit top and left, dark bottom and right
        r=R[ramp] if isinstance(ramp,str) else ramp; m=np.zeros_like(s.a); m[max(y,0):y+h,max(x,0):x+w]=1; c=np.zeros_like(s.c); c[:]=r[k]
        c[y+h-1,:]=r[max(k-1,0)]; c[:,x+w-1]=r[max(k-1,0)]; c[max(y,0),x:x+w]=r[min(k+1,4)]; c[y+1:y+h-1,max(x,0)]=r[min(k+1,4)] if w>3 else r[k]; s.put(m,c,sep)
    def poly(s,pts,col,sep=True):
        from PIL import ImageDraw
        im=Image.new('1',(s.w,s.h)); ImageDraw.Draw(im).polygon(pts,fill=1); m=np.array(im); c=np.zeros_like(s.c); c[:]=col; s.put(m,c,sep); return m
    def px(s,x,y,col,glow=False):
        if 0<=x<s.w and 0<=y<s.h: s.c[y,x]=col; s.a[y,x]=1; s.g[y,x]=glow
    def line(s,x0,y0,x1,y1,col,glow=False):
        n=int(max(abs(x1-x0),abs(y1-y0))) or 1
        for i in range(n+1): s.px(round(x0+(x1-x0)*i/n),round(y0+(y1-y0)*i/n),col,glow)
    def txt(s,x,y,t,key,glow=''):                      # hand-placed pixels
        for j,l in enumerate(t.strip('\n').split('\n')):
            for i,ch in enumerate(l):
                if ch in key: s.px(x+i,y+j,key[ch],ch in glow)
    def flip(s):
        o=Cv(s.w,s.h); o.c=s.c[:,::-1].copy(); o.a=s.a[:,::-1].copy(); o.g=s.g[:,::-1].copy(); return o
    def crop(s):
        ys,xs=np.where(s.a); o=Cv(1,1); y0,y1,x0,x1=ys.min(),ys.max()+1,xs.min(),xs.max()+1
        o.c=s.c[y0:y1,x0:x1].copy(); o.a=s.a[y0:y1,x0:x1].copy(); o.g=s.g[y0:y1,x0:x1].copy(); o.h,o.w=o.a.shape; return o
def vnoise(h,w,sc,seed,sy=None):
    r=np.random.RandomState(seed); sy=sy or sc; g=r.rand(int(h/sy)+3,int(w/sc)+3); y=np.arange(h)/sy; x=np.arange(w)/sc
    yi=y.astype(int); xi=x.astype(int); fy=(y-yi); fx=(x-xi); fy=(fy*fy*(3-2*fy))[:,None]; fx=(fx*fx*(3-2*fx))[None]
    a=g[yi][:,xi]; b=g[yi][:,xi+1]; c=g[yi+1][:,xi]; d=g[yi+1][:,xi+1]; return (a*(1-fx)+b*fx)*(1-fy)+(c*(1-fx)+d*fx)*fy
def spline(p,n=14):
    p=[p[0]]+list(p)+[p[-1]]; o=[]
    for i in range(len(p)-3):
        a,b,c,d=[np.array(q,float) for q in p[i:i+4]]
        for k in range(n): t=k/n; o.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    o.append(np.array(p[-1],float)); return np.array(o)
class World:
    LH=12
    def __init__(s,w,h,seed=1): s.w,s.h=w,h; s.H=np.ones((h,w),int); s.seed=seed; s.roads=[]; s.land=np.ones((h,w),bool); s.glowroad=0; s.sprites=[]; s.lights=[]; s.lift=np.zeros((h,w))
    def hill(s,lv,*bl):
        y,x=np.mgrid[0:s.h,0:s.w]; n=(vnoise(s.h,s.w,9,s.seed+lv*7)-.5)*7+(vnoise(s.h,s.w,3.5,s.seed+lv*9)-.5)*2.4
        for cx,cy,rx,ry in bl:
            q=((np.abs(x-cx)/rx)**2.6+(np.abs(y-cy)/ry)**2.6)**(1/2.6); s.H[(q-1)*min(rx,ry)+n<0]=lv
    def road(s,pts,wd=6.5): s.roads.append((spline(pts),wd))
    def rd(s):
        y,x=np.mgrid[0:s.h,0:s.w]; d=np.full((s.h,s.w),99.); al=np.zeros((s.h,s.w))
        for p,wd in s.roads:
            acc=0
            for a,b in zip(p[:-1],p[1:]):
                v=b-a; l=math.hypot(*v)
                if l<.01: continue
                t=np.clip(((x-a[0])*v[0]+(y-a[1])*v[1])/(l*l),0,1); q=np.hypot(x-a[0]-t*v[0],y-a[1]-t*v[1])-wd; m=q<d; d[m]=q[m]; al[m]=acc+t[m]*l; acc+=l
        return d,al
    def render(s,x0,y0,W=128,HH=128,sky=None):
        LH=s.LH; H=s.H.copy(); n1=vnoise(s.h,s.w,11,s.seed+50,5); n2=vnoise(s.h,s.w,4,s.seed+51,2.2); n3=vnoise(s.h,s.w,1.6,s.seed+52)
        d,al=s.rd(); d=d+(n3-.5)*2.2; H[(d<3)&(H!=1)]=1
        tops={0:hx('163a5c 1e5276 2a7090 4ca0b0'),1:hx('465c8a 587299 6a88ae 8aa6c8'),2:hx('7892ba 94b0d0 a8c4de c8dcee'),3:hx('a8c2de ccdff0 e0eef8 ffffff')}
        T=np.zeros((s.h,s.w,3)); v=n1*.72+n2*.28; q=np.clip(((v-.24)/.52*4).astype(int),0,3)
        for lv,c in tops.items():
            c=np.array(c,float); T[H==lv]=c[1]; T[(H==lv)&(v>.56)]=c[2]*.6+c[1]*.4
        rr=np.random.RandomState(s.seed+77)
        for _ in range(s.w*s.h//150):
            a,b,l=rr.randint(2,s.w-9),rr.randint(1,s.h-2),rr.randint(2,7); lv=H[b,a]
            if lv and (H[b,a:a+l]==lv).all():
                c=tops[lv]; T[b,a:a+l]=c[3]; T[b+1,a+1:a+l+1]=c[0]
        ice=H==0; cr=np.abs(vnoise(s.h,s.w,13,s.seed+60)-.5)<.012; T[ice&cr]=(140,214,220)
        # road: trodden slush, ruts, banks of snow
        rm=(d<0)&(H==1); rc=np.array(hx('3a344e 4a4260 5a5270 6e6684'),float); T[rm]=rc[np.clip((n2*2.4+n3*1.6-.3).astype(int),0,3)][rm]
        rut=rm&(np.abs(d+3.6)<.55)&(n2>.3); T[rut]=(44,38,60); T[(d>=0)&(d<1.3)&(H==1)]=(176,200,224); T[(d>=-1.1)&(d<0)&(H==1)]=(52,48,76)
        if s.glowroad: 
            g=rm&(np.abs(d+6)<.8)&((al%9)<5); T[g]=(120,236,255)
        # shadow thrown by higher ground, light from the upper left
        sh=np.zeros((s.h,s.w),bool)
        for k in range(1,16):
            up=np.zeros_like(H); up[k//2:,k:]=H[:s.h-k//2,:s.w-k]; sh|=(up-H)*LH*.9>k
        T[sh]=T[sh]*np.array([.56,.6,.76])
        # bright lip on the edge of high ground
        for dy,dx in ((1,0),(0,1),(0,-1)):
            nb=np.roll(H,(-dy,-dx),(0,1)); e=(nb<H)&(H>1); T[e]=np.minimum(T[e]*.35+np.array([236,248,255])*.65,255)
        base=np.zeros((s.h,s.w,3)) if 0 else T
        out=np.zeros((HH,W,3)); dep=np.full((HH,W),-999); 
        if sky is not None: out[:]=sky
        fr=np.array(hx('1c1c38 2c2c50 403e68 5a5884 8480a8'),float); r=np.random.RandomState(s.seed+4)
        fx=np.zeros(s.w); x=0
        while x<s.w:
            w=r.randint(2,6); lv=r.randint(0,4); fx[x:x+w]=lv; fx[x]=min(lv+1,4); x+=w
        for x in range(W):
            wx=x+x0
            if not 0<=wx<s.w: continue
            for wy in range(s.h):
                if not s.land[wy,wx]: continue
                h=H[wy,wx]; sy=int(round(wy-y0-h*LH-s.lift[wy,wx]))
                if 0<=sy<HH: out[sy,x]=T[wy,wx]; dep[sy,x]=wy
                fl=H[wy+1,wx] if wy+1<s.h and s.land[wy+1,wx] else -4
                if fl<h:
                    D=(h-fl)*LH; D=D if fl!=-4 or s.lift[wy,wx]==0 else int(s.under[wx]+h*LH); drip=1+int(n2[wy,wx]*3.2); edge=fl==-4
                    for k in range(1,D+1):
                        if not 0<=sy+k<HH: continue
                        i=fx[(wx+(wy//3))%s.w]; i=i+(1 if k<D*.35 else 0)-(1 if k>D*.75 else 0)
                        if (k+int(n1[wy,wx]*9))%6==0: i-=1
                        c=fr[int(np.clip(i,0,4))]
                        if k<=drip and h>0: c=np.array([[150,178,212],[112,140,182]][k==drip],float)*(1 if h>1 else .84)
                        if edge and s.lift[wy,wx]==0: c=c*max(0,1-k/34)+np.array([14,16,38])*min(1,k/34)
                        elif k>=D-1 and h>1: c=np.array([90,112,156],float)
                        out[sy+k,x]=c; dep[sy+k,x]=wy
        s.x0,s.y0=x0,y0; s.out,s.dep,s.Hr=out,dep,H; return out
    def at(s,wx,wy): 
        h=s.Hr[int(np.clip(wy,0,s.h-1)),int(np.clip(wx,0,s.w-1))]; return wx-s.x0, wy-s.y0-h*s.LH-s.lift[int(np.clip(wy,0,s.h-1)),int(np.clip(wx,0,s.w-1))]
    def spr(s,cv,wx,wy,shadow=True,lift=0,wh=None):        # stands at wx,wy (bottom middle)
        sx,sy=s.at(wx,wy); x=int(round(sx-cv.w/2)); y=int(round(sy))-cv.h+1-lift; HH,W=s.dep.shape
        if shadow:
            for j in range(-1,2):
                for i in range(-cv.w//2+1+abs(j),cv.w//2+3-abs(j)):
                    a,b=int(sx)+i+1,int(round(sy))+j
                    if 0<=a<W and 0<=b<HH and s.dep[b,a]<=wy+3: s.out[b,a]*=.62
        for j in range(cv.h):
            for i in range(cv.w):
                a,b=x+i,y+j
                if cv.a[j,i] and 0<=a<W and 0<=b<HH and s.dep[b,a]<=wy+2:
                    c=cv.c[j,i]
                    if wh is not None: c=c*(1-wh)+255*wh
                    s.out[b,a]=c
def glow(out,x,y,r,col,k=.6,steps=4,flat=1.):             # a small pool of light, in clean steps: warms the colour, never burns it out
    H,W=out.shape[:2]; yy,xx=np.mgrid[0:H,0:W]; q=1-np.hypot(xx-x,(yy-y)*flat)/r; q=(np.ceil(np.clip(q,0,1)*steps)/steps*k)[...,None]
    c=np.array(col,float); lum=out.mean(2,keepdims=True)/255; out[:]=np.minimum(250,out*(1-q*.45)+c*(.35+.65*lum)*q*.95)
F3={**{str(i):v for i,v in enumerate('757 262 717 717 551 747 747 711 757 757'.split())}}
NUM={'0':'111101101101111','1':'010110010010111','2':'111001111100111','3':'111001111001111','4':'101101111001001','5':'111100111001111','6':'111100111101111','7':'111001001001001','8':'111101111101111','9':'111101111001111','/':'001001010100100'}
def num(out,x,y,t,col=(255,246,214)):
    for ch in t:
        for i,b in enumerate(NUM[ch]):
            if b=='1':
                a,c=x+i%3,y+i//3; out[c+1,a]=(16,14,32)
        for i,b in enumerate(NUM[ch]):
            if b=='1': out[y+i//3,x+i%3]=col
        x+=4
def save(out,p,k=6): Image.fromarray(np.clip(out,0,255).astype('uint8')).resize((out.shape[1]*k,out.shape[0]*k),0).save(p)
