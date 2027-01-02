# the lettering of the title screen: title.py OUT.h
import sys
import numpy as np, math
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage as nd
S=8; W=128; 
def gl(ch,w,h,t,u,c):           # letter as polygons: (1, pts) adds, (0, pts) cuts
    q=lambda x0,y0,x1,y1:(1,[(x0,y0),(x1,y0),(x1,y1),(x0,y1)]); cut=lambda *p:(0,list(p)); m=h*.5
    tl=cut((-1,-1),(c,-1),(c,0),(0,c),(-1,c)); tr=cut((w+1,-1),(w-c,-1),(w-c,0),(w,c),(w+1,c)); bl=cut((-1,h+1),(c,h+1),(c,h),(0,h-c),(-1,h-c)); br=cut((w+1,h+1),(w-c,h+1),(w-c,h),(w,h-c),(w+1,h-c))
    if ch=='T': return [q(0,0,w,u),q((w-t)/2,0,(w+t)/2,h),tl,tr]
    if ch=='H': return [q(0,0,t,h),q(w-t,0,w,h),q(0,m-u/2,w,m+u/2),tl,br]
    if ch=='E': return [q(0,0,t,h),q(0,0,w,u),q(0,m-u/2,w*.86,m+u/2),q(0,h-u,w,h),tl,bl]
    if ch=='F': return [q(0,0,t,h),q(0,0,w,u),q(0,m-u*.4,w*.86,m+u*.6),tl]
    if ch=='L': return [q(0,0,t,h),q(0,h-u,w,h),bl]
    if ch=='I': return [q(0,0,t,h)]
    if ch=='N': return [q(0,0,t,h),q(w-t,0,w,h),(1,[(0,0),(t*1.15,0),(w,h),(w-t*1.15,h)]),tl,br]
    if ch=='A': return [q(0,0,w,h),(0,[(t,u),(w-t,u),(w-t,h*.52),(t,h*.52)]),(0,[(t,h*.52+u*.9),(w-t,h*.52+u*.9),(w-t,h+1),(t,h+1)]),cut((-1,-1),(c*1.6,-1),(c*1.6,0),(0,c*1.6),(-1,c*1.6)),tr]
    if ch=='G': return [q(0,0,w,h),(0,[(t,u),(w+1,u),(w+1,m-u*.1),(w*.52,m-u*.1),(w*.52,m+u*.8),(w-t,m+u*.8),(w-t,h-u),(t,h-u)]),tl,bl,br]
    if ch=='R': return [q(0,0,t,h),q(0,0,w,h*.6),(0,[(t,u),(w-t,u),(w-t,h*.6-u),(t,h*.6-u)]),(1,[(w*.36,h*.58),(w*.36+t*1.1,h*.58),(w,h),(w-t*1.25,h)]),tl,tr,cut((w+1,h*.6+.1),(w-c*.7,h*.6+.1),(w,h*.6-c*.7),(w+1,h*.6-c*.7))]
def mask(items,warp=lambda x,y:(x,y),stencil=0):     # items: text,x,y,w,h,t,u,c,gap,tiltfn -> coverage and letter number
    cov=np.zeros((W,W)); num=np.zeros((W,W),int); k=0
    for s,x,y,w,h,t,u,c,gap,fn in items:
        for ch in s:
            lw=t if ch=='I' else w; im=Image.new('L',(W*S,W*S)); d=ImageDraw.Draw(im); ang,dy=fn(k) if fn else (0,0); ca,sa=math.cos(ang),math.sin(ang)
            def pt(p):
                X,Y=p[0]-lw/2,p[1]-h/2; X,Y=X*ca-Y*sa+lw/2+x,X*sa+Y*ca+h/2+y+dy; X,Y=warp(X,Y); return X*S,Y*S
            for a,pts in gl(ch,lw,h,t,u,c): d.polygon([pt(p) for p in pts],fill=255*a)
            if stencil: 
                sx=lw/2; d.polygon([pt(p) for p in ((sx-stencil/2,-1),(sx+stencil/2,-1),(sx+stencil/2,h+1),(sx-stencil/2,h+1))],fill=0) if ch in 'AGR' else d.polygon([pt(p) for p in ((-1,h*.5-stencil/2),(lw+1,h*.5-stencil/2),(lw+1,h*.5+stencil/2),(-1,h*.5+stencil/2))],fill=0) if ch in 'IL' else None
            a=np.array(im).reshape(W,S,W,S).mean((1,3))/255; num[a>=.5]=k+1; cov=np.maximum(cov,a); k+=1; x+=lw+gap
    return cov>=.5,num
def width(s,w,t,gap): return sum((t if c=='I' else w) for c in s)+gap*(len(s)-1)
def sh(m,dx,dy): return np.roll(np.roll(m,dy,0),dx,1)
rng=np.random.default_rng(5); NO=rng.random((W,W)); NB=nd.gaussian_filter(rng.random((W,W)),1.6); NB=(NB-NB.min())/(NB.max()-NB.min()); ST=nd.gaussian_filter(rng.random((W,W)),(.3,3)); ST=(ST-ST.min())/(ST.max()-ST.min())
def lerp(a,b,t): return np.array(a)*(1-t)[...,None]+np.array(b)*t[...,None]
def ground(o,m,r=2,drop=3,dark=.0):      # black round the letters, solid thickness below
    for i in range(1,drop+1): o[sh(m,0,i)]=o[sh(m,0,i)]*.0+np.array((18,10,10))
    full=m.copy()
    for i in range(1,drop+1): full|=sh(m,0,i)
    e=nd.binary_dilation(full,iterations=r)&~full; o[e]=(6,3,5)
    g=nd.gaussian_filter((nd.binary_dilation(full,iterations=3)).astype(float),3); return o*(1-.55*g*(~nd.binary_dilation(full,iterations=r)))[...,None]
def rows(m,y0,y1): Y=np.arange(W)[:,None]*np.ones((1,W)); return np.clip((Y-y0)/(y1-y0),0,1)
def steel(o,m,y0,y1,tint=(1,1,1),hot=0):
    t=rows(m,y0,y1); base=lerp((206,204,200),(104,98,98),t)*np.array(tint); base*=(.78+.34*ST)[...,None]
    Q=np.clip((NB+.25*(NO-.5)+.18*(t-.5)-.62)*5,0,1)[...,None]; base=base*(1-.5*Q)+np.array((104,50,24))*.5*Q
    top=m&~sh(m,0,1); bot=m&~sh(m,0,-1); lef=m&~sh(m,1,0); rig=m&~sh(m,-1,0)
    base[rig]*=.62; base[lef]=base[lef]*.6+np.array((255,196,128))*.45; base[bot]*=.5; base[top]=np.array((255,246,226)); o[m]=np.clip(base,0,255)[m]
def molten(o,m,y0,y1):
    t=np.clip(rows(m,y0,y1)+(NB-.5)*.5,0,1); K=[(0,(70,40,44)),(.25,(120,40,28)),(.5,(226,84,22)),(.75,(255,176,50)),(1,(255,246,190))]; c=np.zeros((W,W,3))
    for (a,p),(b,q) in zip(K,K[1:]): s=(t>=a)&(t<=b); c[s]=lerp(p,q,(t-a)/(b-a))[s]
    top=m&~sh(m,0,1); c[top]=c[top]*.4+np.array((255,214,170))*.6; rig=m&~sh(m,-1,0); c[rig]*=.72; o[m]=np.clip(c,0,255)[m]
def glowup(o,m,col,r,k): g=nd.gaussian_filter(m.astype(float),r)*k; return np.clip(o+g[...,None]*np.array(col),0,255)
def two(y=5,hF=21,hR=31,italic=0,st=0,fn=None,gap=2.2):
    w=14.6; wf=width('FALLING',w,5.4,gap); wr=width('RING',30,10,3.4); it=(lambda X,Y:(X+(y+hF+hR/2-Y)*italic,Y)) if italic else (lambda X,Y:(X,Y))
    F=[('THE',64-width('THE',7,2.4,2)/2,y,7,8,2.4,2,1.2,2,None)]; A=[('FALLING',64-wf/2,y+11,w,hF,5.4,5,3,gap,fn)]; B=[('RING',64-wr/2,y+11+hF+4,30,hR,10,8,5,3.4,None)]
    return [mask(x,it,st if i else 0) for i,x in enumerate((F,A,B))],(y+11,y+11+hF,y+15+hF,y+15+hF+hR)
def save(n,o):
    o=np.clip(o,0,255).astype(np.uint8); o=(o>>3<<3)|(o>>5); Image.fromarray(o).save('opt/%s.png'%n)

def edge(o,m,r=1,dim=.45,rad=2.2):
    g=nd.gaussian_filter(nd.binary_dilation(m,iterations=r+1).astype(float),rad); o=o*(1-dim*g)[...,None]; e=(nd.binary_dilation(m,np.ones((3,3)),iterations=r)|sh(nd.binary_dilation(m,iterations=r),0,1))&~m; o[e]=(8,4,6); return o
def small(o,m,y0,y1,top,bot):
    c=lerp(top,bot,rows(m,y0,y1)); hi=m&~sh(m,0,1); c[hi]=c[hi]*.4+np.array((255,255,255))*.6; lo=m&~sh(m,0,-1); c[lo]*=.72; o[m]=np.clip(c,0,255)[m]
PALE=((250,244,230),(190,180,170)); HOT=((255,226,120),(240,96,26))
def W_(s,w,t,g,sp): return sum(sp if c==' ' else 0 for c in s)+width(s.replace(' ',''),w,t,g)
def line(s,x,y,w,h,t,u,c,g): return mask([(s,x,y,w,h,t,u,c,g,None)])[0]
def put(o,parts): 
    M=np.zeros((W,W),bool)
    for m,y0,y1,p in parts: M|=m
    o=edge(o,M)
    for m,y0,y1,(a,b) in parts: small(o,m,y0,y1,a,b)
    return o
from PIL import ImageFont


def st(o,m,y0,y1):      # the worn steel of A, drawn for small letters: light above, dark below, a warm left edge, a few specks of rust
    t=rows(m,y0,y1); c=lerp((226,222,214),(128,120,118),t); c*=(.88+.2*ST)[...,None]; q=(NB+.3*(NO-.5)+.15*(t-.5)>.70); c[q]=c[q]*.55+np.array((118,58,28))*.45
    lef=m&~sh(m,1,0); c[lef]=c[lef]*.6+np.array((255,200,136))*.4; lo=m&~sh(m,0,-1); c[lo]*=.62; hi=m&~sh(m,0,1); c[hi]=(255,248,232); o[m]=np.clip(c,0,255)[m]
def lay(o,the,parts,drop=1):
    M=the.copy()
    for m,_,_ in parts: M|=m
    for i in range(1,drop+1): o[sh(M,0,i)&~M]=(20,10,10)
    F_=M.copy()
    for i in range(1,drop+1): F_|=sh(M,0,i)
    g=nd.gaussian_filter(nd.binary_dilation(F_,iterations=2).astype(float),2); keep=o.copy(); o=o*(1-.4*g)[...,None]; e=nd.binary_dilation(F_,np.ones((3,3)))&~M; o[e]=(8,4,6); o[the]=(255,190,110)
    for p in parts: st(o,*p)
    return o
w1,t1,g1=6,2,1.4; wf=width('FALLING',w1,t1,g1); wr=width('RING',11.4,3.8,2); cx=124-wf/2

the=line('THE',cx-width('THE',4,1.4,1.3)/2,3,4,5,1.4,1.2,.7,1.3); F=line('FALLING',cx-wf/2,11,w1,9,t1,2,1.2,g1); R=line('RING',cx-wr/2,23,11.4,12,3.8,3,2,2)
o=lay(np.full((W,W,3),200.),the,[(F,11,20),(R,23,35)]); M=the|F|R; e=(np.abs(o-np.array((8,4,6))).sum(2)<1)&~M; sh_=(np.abs(o-np.array((20,10,10))).sum(2)<1)&~M; solid=M|e|sh_; dim=np.where(solid,1,o[:,:,0]/200)
# 0 clear, 1 and 2 the scene a little and somewhat darker, 3 the edge, 4.. the steel
n=np.zeros((W,W),int); n[dim<.93]=1; n[dim<.78]=2; n[e|sh_]=3
im=Image.fromarray(np.clip(o,0,255).astype(np.uint8)[M][None]); q=im.quantize(12,method=Image.MEDIANCUT,dither=0); pal=np.array(q.getpalette()[:36]).reshape(12,3); n[M]=4+np.array(q)[0]
ys,xs=np.nonzero(n); x0,x1,y0,y1=xs.min()&~1,min(127,xs.max())|1,ys.min(),ys.max(); b=n[y0:y1+1,x0:x1+1]; d=(b[:,::2]|b[:,1::2]<<4).ravel()
c=[0x0841]+[(int(r)>>3)<<11|(int(g)>>2)<<5|int(b_)>>3 for r,g,b_ in pal]
open(sys.argv[1],'w').write('/* the name on the title screen, by design/art/title.py: four bits a pixel, 0 clear, 1 and 2 the scene darker, 3 the edge, then the steel */\nenum { TTX = %d, TTY = %d, TTW = %d, TTH = %d };\nstatic const uint16_t TTP[13] = { %s };\nstatic const uint8_t TTL[%d] = { %s };\n'%(x0,y0,x1-x0+1,y1-y0+1,', '.join(map(str,c)),len(d),','.join(map(str,d)))); print(x0,y0,b.shape,len(d))
