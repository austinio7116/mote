"""Solid masses for the demons. A mass is made of round tubes along bent curves; every dot takes one of six tones from where it
faces (light from the upper left), tones are gathered into clusters, and what lies in front throws a shade on what lies behind.
No line runs round anything: the edges are the tones themselves."""
from PIL import Image
import math
import numpy as np
def ramp(s): return [tuple(int(h[i:i+2],16) for i in(0,2,4)) for h in s.split()]
R=dict(
 hide=ramp('0b060c 1a0d16 2e151f 481f28 6a332f 985843'),
 far =ramp('0a060c 150c15 23121c 351a23 4a2429 613230'),       # what lies behind: the same hide, two steps darker
 bone=ramp('2c2024 5a4438 8c7050 bea070 e6d09c fff4d0'),
 rib =ramp('1a0c12 3a1c20 6a4438 98745a c6a47c ead2a4'),
 scale=ramp('0a070d 1a131f 30222f 4c3543 72505c a57c80'),
 belly=ramp('2a0808 6a160a b03a0c ea6a18 ffa838 ffe08a'),
 flay=ramp('260806 58140a 94300e ca5a1a f08e34 ffcc70'),
 flayb=ramp('1a1214 40282a 745048 a88068 d2b090 f2dcbc'),
 flame=ramp('5a1206 9c2408 dc4a0a ff861c ffc244 fff2b0'),
 voidg=ramp('040807 0b1d17 17382a 2a5c3e 4f9058 9cd07c'),
 lite=ramp('1c1214 4c3830 88684c c49c70 ecd4a4 fffae0'),
 void=ramp('050609 0e1016 1c2029 303744 4c5866 74879a'),
 voidf=ramp('040507 0a0c11 14171f 222731 353d49 4a5563'),
 rift=ramp('08240f 0f4a1a 1c7a26 48b82c 98ec44 e8ffb0'),
 skull=ramp('16121c 3a2f34 6e5a4c a3896a d6bf94 f8ecc8'),
 skullf=ramp('100d16 28222a 4a3f3e 6e5f52 8c7a64 a8967a'),
 wing=ramp('0e0b18 231c34 40304c 634a66 8c6878 b8949a'),
 wingf=ramp('08070e 120f1c 1e1828 2e2434 40303e 54404a'),
 web =ramp('0e070e 1e0c18 361420 56202a 7a3230 a04c3c'),
 webf=ramp('0a060c 140a14 220e1a 341622 48202a 5c2c30'),
 iron=ramp('100e18 28262f 4c4a58 7c7e90 b0b4c6 eaeef8'),
 hot =ramp('3a0a08 7a1c0a b83c10 e86818 ffa838 ffe890'),
 dirt=ramp('140e10 2a1e1c 44332c 5e4a3c 7c6450 9c8266'),
 gum =ramp('18060a 340c10 5c1816 882a20 b04430 d07050'))
LX,LY,LZ=-.56,-.62,.55
def curve(p,n=10):
    """a bent curve through (x,y,r) points"""
    if len(p)==1: return [tuple(map(float,p[0]))]
    q=[p[0]]+list(p)+[p[-1]]; o=[]
    for i in range(1,len(q)-2):
        a,b,c,d=q[i-1:i+3]
        for k in range(n):
            t=k/n; o.append(tuple(.5*((2*b[j])+(c[j]-a[j])*t+(2*a[j]-5*b[j]+4*c[j]-d[j])*t*t+(3*b[j]-a[j]-3*c[j]+d[j])*t**3) for j in range(3)))
    o.append(tuple(map(float,p[-1]))); return o
class Clay:
    def __init__(s,w=64,h=64,ox=0,oy=0):
        s.w=w;s.h=h;s.ox=ox;s.oy=oy; s.rgb=np.zeros((h,w,4),np.uint8); s.t=-np.ones((h,w),int); s.r=np.full((h,w),None,object)
    def mass(s,tubes,col='hide',lift=0.,marks=(),shade=2,keep=False,cut=(-.15,.20,.50,.76,.93),flat=0.):
        """tubes: lists of (x,y,r); marks: (x,y,rx,ry,step) clusters worn lighter or darker; shade: how far the shadow falls"""
        H=np.full((s.h,s.w),-9.); T=np.zeros((s.h,s.w)); yy,xx=np.mgrid[0:s.h,0:s.w]; xx=xx-s.ox; yy=yy-s.oy
        for tb in tubes:
            for x,y,r in curve(tb):
                r=max(r,.55); dx=(xx-x)/r; dy=(yy-y)/r; d=dx*dx+dy*dy; on=d<1.0
                z=np.where(on,np.sqrt(np.clip(1-d,0,1)),0); h=z*r; b=on&(h>H)
                L=(dx*LX+dy*LY)*(1-flat)+z*LZ; H[b]=h[b]; T[b]=L[b]
        M=H>-9
        t=np.zeros((s.h,s.w),int)
        for c in cut: t+=(T+lift>c)
        for m in marks:
            x,y,rx,ry,k=m; e=((xx-x)/rx)**2+((yy-y)/ry)**2<1; t[e&M]+=k
        t=np.clip(t,0,5); t=s.gather(t,M) if not keep else t
        s.put(M,t,col,shade)
        return M
    def gather(s,t,M):
        """no lone dots: one that differs from all four neighbours joins the most of them"""
        for _ in range(2):
            o=t.copy()
            for y in range(s.h):
                for x in range(s.w):
                    if not M[y,x]: continue
                    n=[t[v,u] for u,v in((x-1,y),(x+1,y),(x,y-1),(x,y+1)) if 0<=u<s.w and 0<=v<s.h and M[v,u]]
                    if len(n)>1 and t[y,x] not in n: o[y,x]=sorted(n)[len(n)//2]
            t=o
        return t
    def put(s,M,t,col,shade=2):
        if shade:
            Sh=np.zeros_like(M)
            for k in range(1,shade+1): Sh[k:,k//2:]|=M[:-k,:s.w-k//2] if k//2 else M[:-k,:]
            for y,x in zip(*np.nonzero(Sh&~M&(s.t>=0))): s.dot(x,y,max(0,s.t[y,x]-(2 if s.t[y,x]>2 else 1)),s.r[y,x])
        for y,x in zip(*np.nonzero(M)): s.dot(x,y,t[y,x],col)
    def dot(s,x,y,t,col):
        if 0<=x<s.w and 0<=y<s.h: s.t[y,x]=t; s.r[y,x]=col; s.rgb[y,x]=(*(R[col][t] if col in R else ramp(col)[0]),255)
    def poly(s,p,xy,only=None):
        im=Image.new('L',(s.w,s.h)); from PIL import ImageDraw; ImageDraw.Draw(im).polygon([(round(a)+s.ox,round(b)+s.oy) for a,b in xy],fill=255); return np.array(im)>0
    def fill(s,xy,hexcol,inside=None):
        M=s.poly(0,xy); M=M if inside is None else M&inside
        for y,x in zip(*np.nonzero(M)): s.rgb[y,x]=(*ramp(hexcol)[0],255); s.t[y,x]=-2; s.r[y,x]=None
        return M
    def horn(s,p,r,col='bone',lift=0.,shade=1):
        """a cone along a bent curve: a light side, a dark side, a bright point; three clean strips, never a chain of dots"""
        q=curve([(x,y,r*(1-i/(len(p)-1))**.8+.35) for i,(x,y) in enumerate(p)],14); n=len(q); M=np.zeros((s.h,s.w),bool); t=np.zeros((s.h,s.w),int); B=np.full((s.h,s.w),9.)
        yy,xx=np.mgrid[0:s.h,0:s.w]; xx=xx-s.ox; yy=yy-s.oy
        for i,(x,y,k) in enumerate(q):
            u=q[min(n-1,i+2)]; v=q[max(0,i-2)]; dx,dy=u[0]-v[0],u[1]-v[1]; l=math.hypot(dx,dy) or 1; nx,ny=-dy/l,dx/l
            if nx*LX+ny*LY<0: nx,ny=-nx,-ny
            k=max(k,.62); d=np.hypot(xx-x,yy-y); e=((xx-x)*nx+(yy-y)*ny)/k; on=(d<=k)&(d<B); B[on]=d[on]; M|=on
            f=i/n; hi=4 if f>.25 else 3; T=np.where(e>.25,hi+(f>.55),np.where(e>-.35,3,2 if k>.9 else 3)) if k>.8 else np.full(e.shape,hi+(f>.8)); T=T-(f<.12)
            t[on]=T[on]
        s.put(M,np.clip(t+round(lift*5),0,5),col,shade)
    def claw(s,x,y,a,l,r=1.5,bend=.5,col='bone',lift=0.):
        """a curved claw: thick root, thin point; bend turns the point"""
        m=(x+math.cos(a-bend*.6)*l*.5,y+math.sin(a-bend*.6)*l*.5); s.horn([(x,y),m,(x+math.cos(a)*l,y+math.sin(a)*l)],r,col,lift)
    def web(s,root,tips,col='web',lift=0,clean=0):
        """a wing: bent finger bones from the root, skin hung between them in folds, hem hollowed out"""
        yy,xx=np.mgrid[0:s.h,0:s.w]; xx=xx-s.ox; yy=yy-s.oy
        for (a,b) in zip(tips,tips[1:]):
            mx,my=(a[0]+b[0])/2,(a[1]+b[1])/2; hx,hy=mx+(root[0]-mx)*.28,my+(root[1]-my)*.28
            hem=[a]+[tuple((1-k)**2*a[j]+2*k*(1-k)*(hx,hy)[j]+k*k*b[j] for j in(0,1)) for k in(.2,.4,.6,.8)]+[b]
            M=s.poly(0,[root]+hem)
            a1=math.atan2(a[1]-root[1],a[0]-root[0]); a2=math.atan2(b[1]-root[1],b[0]-root[0]); da=(a2-a1+math.pi)%(2*math.pi)-math.pi
            A=((np.arctan2(yy-root[1],xx-root[0])-a1+math.pi)%(2*math.pi)-math.pi)/(da or 1); D=np.hypot(xx-root[0],yy-root[1])
            t=np.where(A<.22,1,np.where(A<.5,3,np.where(A<.78,2,1)))+(D<9)*-1; s.put(M,s.gather(np.clip(t+lift,0,5),M),col,0)
        for q in tips:
            mx,my=(root[0]+q[0])/2,(root[1]+q[1])/2; ox,oy=(my-root[1])*.18,-(mx-root[0])*.18
            if clean: s.horn([(root[0],root[1]),(mx+ox,my+oy),q],1.7,col,0)
            else: s.mass([[(root[0],root[1],1.9),(mx+ox,my+oy,1.3),(q[0],q[1],.6)]],col,.15,shade=1,keep=True)
    def fit(s,w=64,h=64):
        """cut out w x h: moved as little as possible so that nothing touches the edge (the lowest row may)"""
        y,x=np.nonzero(s.rgb[:,:,3]); a=min(max(s.ox,x.max()+2-w),x.min()-1); b=min(max(s.oy,y.max()+1-h),y.min()-1)
        if x.max()-x.min()>w-3 or y.max()-y.min()>h-2: print('too large',x.max()-x.min(),y.max()-y.min())
        return Image.fromarray(s.rgb[b:b+h,a:a+w].copy(),'RGBA')
    def im(s): return Image.fromarray(s.rgb,'RGBA')
LINK_H=(".554.","5...3",".332."),("...","445","111")                 # flat link lying, link on edge lying
LINK_V=(".5.","5.4","5.3","4.3",".3."),("51","41","41")
HOOKG=("..55...","..53...","..54...","..54..5","5.54.54",".554453",".45433.","..333..")   # a barb on the inner side
def stamp(c,x,y,g,col,flip=0,up=0):
    g=g[::-1] if up else g
    for j,l in enumerate(g):
        for i,k in enumerate(l[::-1] if flip else l):
            if k!='.': c.dot(x+i,y+j,int(k),col)
def chain(c,pts,hook=True,hot=3,up=0):
    """links of forged iron, one flat with its hole, one on edge, in turn; those near the body glow; a barbed hook at the end"""
    q=curve([(x,y,1) for x,y in pts],40); o=[q[0]]
    for p in q:
        if math.hypot(p[0]-o[-1][0],p[1]-o[-1][1])>=3.5: o.append(p)
    for k in(1,0):                                             # links on edge first, the flat ones over their ends
        for i,(x,y,_) in enumerate(o[:-1]):
            if i%2!=k: continue
            u=o[i+1]; flat=abs(u[0]-x)>=abs(u[1]-y); col='hot' if i<hot else 'iron'; g=(LINK_H if flat else LINK_V)[k]
            stamp(c,round(x-len(g[0])/2+.5),round(y-len(g)/2+.5),g,col)
    if hook: x,y,_=o[-1]; stamp(c,round(x)-3,round(y)-(7 if up else 0),HOOKG,'iron',x<o[-2][0],up)
def mound(c,x0,x1,y,col='dirt'):
    """broken ground thrown up: jagged slabs, each with a lit and a dark face"""
    n=max(3,int((x1-x0)/6)); H=[5,9,7,10,6,8,5]
    for i in range(n):
        x=x0+(x1-x0)*(i+.5)/n; h=H[i%7]*(1 if 0<i<n-1 else .6); l=(i-(n-1)/2)*.9
        a=c.poly(0,[(x-4,y),(x-2+l,y-h),(x+l,y-h+1),(x+1,y)]); b=c.poly(0,[(x+1,y),(x+l,y-h+1),(x+2+l,y-h+3),(x+5,y)])
        t=np.where(a,3,1); t[(a|b)&~np.roll(a|b,1,0)]=4; c.put(a|b,t,col,1)
def hand(c,x,y,dirs,palm=3.2,col='hide',thick=1.5):
    """palm, knuckles, fingers in two joints, then the claws: dirs = (angle,length,bend) for each finger, back to front"""
    for a,l,b in dirs:
        kx,ky=x+math.cos(a)*palm*.7,y+math.sin(a)*palm*.7; f=l*.42
        jx,jy=kx+math.cos(a-b*.7)*f,ky+math.sin(a-b*.7)*f
        c.claw(jx,jy,a+b*.25,l*.75,thick*.95,b*.8)
        c.mass([[(kx,ky,thick*.95),(jx,jy,thick*.9)]],col,.05,shade=1)
    c.mass([[(x,y,palm)]],col,shade=1)
