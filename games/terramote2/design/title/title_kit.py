"""kit for the title picture: whole pixels, colour ramps with hue shift, light decides the step"""
import numpy as np
from PIL import Image,ImageDraw
W,H=128,128
def hx(s): return tuple(int(s[i:i+2],16) for i in (0,2,4))
def ramp(*a): return [hx(s) for s in a]
C=np.zeros((H,W,3),np.uint8); TAG=np.zeros((H,W),np.uint8)       # TAG: 0 still, 1.. moving lights
def px(x,y,c,tag=0):
    x=int(x);y=int(y)
    if 0<=x<W and 0<=y<H: C[y,x]=hx(c) if isinstance(c,str) else c; TAG[y,x]=tag
def mask(polys,holes=()):
    m=Image.new('1',(W,H)); d=ImageDraw.Draw(m)
    for p in polys: d.polygon([tuple(q) for q in p],fill=1,outline=1)
    for p in holes: d.polygon([tuple(q) for q in p],fill=0,outline=0)
    return np.array(m)
def rnd(x,y,s=0):
    n=(x*374761393+y*668265263+s*982451653)&0xffffffff; n=(n^(n>>13))*1274126177&0xffffffff; return ((n^(n>>16))&0xffff)/65535
def smooth(x,y,k,s=0):
    fx,fy=x/k,y/k; i,j=int(np.floor(fx)),int(np.floor(fy)); u,v=fx-i,fy-j; u=u*u*(3-2*u); v=v*v*(3-2*v)
    return (rnd(i,j,s)*(1-u)+rnd(i+1,j,s)*u)*(1-v)+(rnd(i,j+1,s)*(1-u)+rnd(i+1,j+1,s)*u)*v
def st(r,f): return r[max(0,min(len(r)-1,int(f)))]
def fill(m,fn,tag=0):
    for y,x in zip(*np.nonzero(m)):
        c=fn(x,y)
        if c is not None: px(x,y,c,tag)
def edge(m,dx,dy):
    p=np.pad(m,1); return m & ~p[1+dy:H+1+dy,1+dx:W+1+dx]
def save(f,s=1): Image.fromarray(C).resize((W*s,H*s),0).save(f)
