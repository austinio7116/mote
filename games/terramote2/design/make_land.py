#!/usr/bin/env python3
"""TerraMote 2 ground textures -> assets/land.png (one 64x64 seamless picture per material, stacked).
The game samples them by world position, so the ground never shows an 8 pixel repeat.
Order (row = material): dirt stone sand snow ebon clay ash obsidian.      python3 design/make_land.py"""
import numpy as np, os
from PIL import Image
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'..','assets','land.png')
N=64
def hexr(s): return [tuple(int(h[i:i+2],16) for i in (0,2,4)) for h in s.split()]
def vor(pts,sx=1.0,sy=1.0,jit=None):
    """tileable Voronoi: nearest id, distance to nearest, distance to border, offset inside the cell"""
    Y,X=np.mgrid[0:N,0:N].astype(float)
    if jit is not None: X=X+jit[0]; Y=Y+jit[1]
    D=[];OX=[];OY=[]
    for (px,py) in pts:
        dx=(X-px+N/2)%N-N/2; dy=(Y-py+N/2)%N-N/2
        D.append(np.hypot(dx*sx,dy*sy)); OX.append(dx*sx); OY.append(dy*sy)
    D=np.array(D); o=np.argsort(D,0); a,b=o[0],o[1]
    t=lambda A,i: np.take_along_axis(np.array(A),i[None],0)[0]
    return a,t(D,a),t(D,b)-t(D,a),t(OX,a),t(OY,a)
def scatter(rng,n,mind,sx=1,sy=1):
    p=[]
    for _ in range(20000):
        q=rng.random(2)*N
        if all(np.hypot(((q[0]-r[0]+N/2)%N-N/2)*sx,((q[1]-r[1]+N/2)%N-N/2)*sy)>=mind for r in p): p.append(q)
        if len(p)>=n: break
    return p
def noise(rng,g):
    """tileable smooth noise, g = grid cells across"""
    a=rng.random((g,g)); Y,X=np.mgrid[0:N,0:N]/(N/g); xi=X.astype(int);yi=Y.astype(int);fx=X-xi;fy=Y-yi
    fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy); A=lambda i,j:a[j%g,i%g]
    return (A(xi,yi)*(1-fx)+A(xi+1,yi)*fx)*(1-fy)+(A(xi,yi+1)*(1-fx)+A(xi+1,yi+1)*fx)*fy
def paint(level,ramp):
    r=np.array(ramp); return r[np.clip(np.round(level),0,len(ramp)-1).astype(int)]
def dirt():
    r=np.random.default_rng(5); j=((noise(r,16)-.5)*4,(noise(r,16)-.5)*4)
    pts=scatter(r,70,5.5); a,d,b,ox,oy=vor(pts,1,1.15,j)
    ramp=hexr('4a2c1c 5c3823 6d442a 7d5031 8b5c39 9a6a43 a97a50')
    L=3.0+(noise(r,4)-.5)*1.6+np.array([r.normal(0,.35) for _ in pts])[a]
    L=L+np.where((oy<-1.2)&(d<4),.75,0)-np.where(b<.9,1.35,0)-np.where((oy>2.2),.45,0)
    im=paint(L,ramp)
    stones=hexr('6b5a4c 8d7a67 b09c84')
    for _ in range(17):                                    # small stones with a lit top
        x,y=r.integers(0,N,2); w=r.integers(2,4); h=2
        for v in range(h):
            for u in range(w): im[(y+v)%N,(x+u)%N]=stones[2 if v==0 and u<w-1 else 1]
        for u in range(w): im[(y+h)%N,(x+u)%N]=ramp[1]
    return im
def rocky(seed,ramp,n=34,mind=8.5,sy=1.5,crack=1.0,bev=1.0,var=.5):
    r=np.random.default_rng(seed); j=((noise(r,14)-.5)*5,(noise(r,14)-.5)*5)
    pts=scatter(r,n,mind,1,sy); a,d,b,ox,oy=vor(pts,1,sy,j)
    L=len(ramp)*.52+(noise(r,3)-.5)*1.0+np.array([r.normal(0,var) for _ in pts])[a]
    L=L+(-oy*.13-ox*.05)*bev
    # crack = dark line, with a lit lip on the block below it
    ck=b<crack; L=np.where(ck,L-2.3,L)
    lip=np.roll(ck,1,0)&~ck; L=np.where(lip,L+1.0*bev,L)
    return L,r
def stone():
    ramp=hexr('2c2f3a 3c404d 4d525f 5d636f 6d737e 7e848d 91979d a7acb0')
    L,r=rocky(11,ramp); im=paint(L,ramp)
    return im
def ebon():
    ramp=hexr('1e1630 2e2145 3f2e5a 503c6e 614b80 755d93 8c74a6 a590bb')
    L,r=rocky(23,ramp,30,8.5,.8,1.15,1.2,.55); im=paint(L,ramp); return im
def clay():
    r=np.random.default_rng(31); Y,X=np.mgrid[0:N,0:N].astype(float)
    w=Y+3.2*np.sin(2*np.pi*X/N)+2.0*np.sin(2*np.pi*(2*X/N+.3))+(noise(r,10)-.5)*2.5
    ramp=hexr('6f3220 84402a 985034 ab6040 bb714e ca845f')
    f=(w%8); L=2.6+np.where(f<1.1,-1.5,0)+np.where((f>=1.1)&(f<2.3),1.0,0)+(noise(r,5)-.5)*1.2-np.where(f>6,.5,0)
    return paint(L,ramp)
def sand():
    r=np.random.default_rng(41); Y,X=np.mgrid[0:N,0:N].astype(float)
    w=Y+2.6*np.sin(2*np.pi*X/N+1)+1.4*np.sin(2*np.pi*3*X/N)
    ramp=hexr('a8854c bb985a cbaa69 d9bb7a e5cb8d f0dba4')
    f=w%(64/6); L=2.9+(noise(r,4)-.5)*1.0+np.where(f<1.0,-1.0,0)+np.where((f>=1.0)&(f<2.2),1.0,0)
    im=paint(L,ramp)
    for _ in range(46):
        x,y=r.integers(0,N,2); im[y,x]=ramp[1 if r.random()<.6 else 5]
    return im
def snow():
    r=np.random.default_rng(53); j=((noise(r,8)-.5)*6,(noise(r,8)-.5)*4); pts=scatter(r,26,10,1,1.6); a,d,b,ox,oy=vor(pts,1,1.7,j)
    ramp=hexr('8fa9cf a9c0df c3d5ec d8e5f5 e9f1fb f8fbff')
    L=3.3+(noise(r,4)-.5)*.9-oy*.09-np.where(oy>4.2,.8,0)-np.where(b<.8,.9,0)
    im=paint(L,ramp)
    for _ in range(14): x,y=r.integers(0,N,2); im[y,x]=ramp[5]
    return im
def ash():
    r=np.random.default_rng(61); j=((noise(r,16)-.5)*4,(noise(r,16)-.5)*4); pts=scatter(r,64,6); a,d,b,ox,oy=vor(pts,1,1.1,j)
    ramp=hexr('231c20 30272a 3d3235 4a3e40 594b4b 6a5a58')
    L=2.4+(noise(r,4)-.5)*1.3+np.array([r.normal(0,.35) for _ in pts])[a]+np.where(oy<-1.4,.7,0)-np.where(b<.8,1.2,0)
    return paint(L,ramp)
def obsidian():
    r=np.random.default_rng(71); pts=scatter(r,30,8.5); a,d,b,ox,oy=vor(pts,1,1)
    ramp=hexr('0f0c1c 191430 251d45 342a5e 493c7c 6a5aa2 a095d0')
    k=np.array([r.random()*6.283 for _ in pts])[a]
    L=2.0+1.3*np.sign(ox*np.cos(k)+oy*np.sin(k))-np.where(b<.7,1,0)+np.where((d<1.0),2.2,0)
    return paint(L,ramp)
def main():
    im=np.concatenate([np.array(f(),dtype=np.uint8) for f in (dirt,stone,sand,snow,ebon,clay,ash,obsidian)])
    # green's lowest bit is the game's "gives its own light" mark: ground never has it
    im[...,1]=(im[...,1]>>3)<<3
    Image.fromarray(im).save(OUT); return im
if __name__=='__main__':
    im=main(); prev=os.environ.get('PREVIEW')
    if prev:
        o=Image.new('RGB',(4*260,2*260))
        for i in range(8):
            t=Image.fromarray(im[i*64:i*64+64]); o.paste(t.resize((256,256),0),((i%4)*260,(i//4)*260))
        o.save(prev)
