"""Big creatures out of parts that move: every part is a shaded solid in one of the game's colour ramps, lit from the upper left and dithered. numpy, 128 x 128."""
import numpy as np, math
from opts import *
def RGBA(c): return np.array(rgb(c),float)
RAMP={k:np.array([rgb(c) for c in v],float) for k,v in dict(teal='kgGtT',red='kdrRO',fire='droOY',purple='kpPqQ',steel='knslw',dark='kknsl',green='kvVuU',tan='kbBcC',bone='bBcCY',void='kkpPq',eye='BcCYW').items()}
BAY=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16-.47
YY,XX=np.mgrid[0:128,0:128]
class Pic:
    def __init__(s,im): s.a=np.array(im.convert('RGB'),float); s.lit=1
    def im(s): return Image.fromarray(np.clip(s.a,0,255).astype('uint8'))
    def solid(s,m,l,ramp,flash=0):
        r=RAMP[ramp]; n=len(r); i=np.clip(np.floor(l*(n-1)+.5+BAY[YY%4,XX%4]*.9),0,n-1).astype(int); c=r[i]
        if flash: c=c+(255-c)*flash
        s.a[m]=c[m]
    def ell(s,x,y,rx,ry,ramp,rot=0,tex=None,flash=0,dim=0):
        if rx<.5 or ry<.5: return
        c,q=math.cos(rot),math.sin(rot); u=((XX-x)*c+(YY-y)*q)/rx; v=(-(XX-x)*q+(YY-y)*c)/ry; d=u*u+v*v; m=d<=1; nz=np.sqrt(np.clip(1-d,0,1)); nx=u*c-v*q; ny=u*q+v*c; l=.42*nz-.42*nx*.7-.55*ny+.38
        if tex=='plate': l=l-.35*(np.abs(((u+2)*3)%1-.5)<.1)-.0*v
        elif tex=='scale': l=l+.22*(((np.floor(u*rx/4+.5*(np.floor(v*ry/3)%2))*4-u*rx)**2+(np.floor(v*ry/3)*3-v*ry)**2<3)*1.)-.1
        elif tex=='ring': l=l-.3*((np.sqrt(d)*4)%1<.25)
        elif tex=='seam': l=l-.4*((np.abs(v)<1.2/ry)|(np.abs(u)<1.2/rx))
        elif tex=='rivet': l=l+.5*(((np.floor(u*rx)%9==4)&(np.floor(v*ry)%9==4))*1.)
        s.solid(m,np.clip(l-dim,0,1),ramp,flash)
    def cap(s,x0,y0,x1,y1,r0,r1,ramp,flash=0,dim=0,band=0):
        dx,dy=x1-x0,y1-y0; L=dx*dx+dy*dy+1e-6; t=np.clip(((XX-x0)*dx+(YY-y0)*dy)/L,0,1); px,py=XX-x0-dx*t,YY-y0-dy*t; r=r0+(r1-r0)*t; d=np.sqrt(px*px+py*py); m=d<=r; nz=np.sqrt(np.clip(1-(d/np.maximum(r,.1))**2,0,1)); l=.42*nz-(.42*px*.7+.55*py)/np.maximum(r,.1)+.38
        if band: l=l-.35*((t*math.sqrt(L)/band)%1<.2)
        s.solid(m,np.clip(l-dim,0,1),ramp,flash)
    def poly(s,pts,ramp,l0=.7,l1=.3):
        i=Image.new('L',(128,128),0); ImageDraw.Draw(i).polygon(pts,fill=1); m=np.array(i)>0; ys=[p[1] for p in pts]; s.solid(m,np.clip(l0+(l1-l0)*(YY-min(ys))/(max(ys)-min(ys)+1),0,1),ramp)
    def box(s,x,y,w,h,ramp,l0=.8,l1=.35): s.poly([(int(x),int(y)),(int(x+w-1),int(y)),(int(x+w-1),int(y+h-1)),(int(x),int(y+h-1))],ramp,l0,l1)
    def spike(s,x,y,a,n,w,ramp='bone'): c,q=math.cos(a),math.sin(a); s.poly([(x-q*w,y+c*w),(x+c*n,y+q*n),(x+q*w,y-c*w)],ramp,.95,.4)
    def glow(s,x,y,r,c,k=.5): d=np.sqrt((XX-x)**2+(YY-y)**2)/r; f=(k*np.clip(1-d,0,1)**1.4)[...,None]; s.a=s.a+(RGBA(c)-s.a)*f
    def beam(s,x0,y0,x1,y1,c='R',w=1.2,k=1):
        dx,dy=x1-x0,y1-y0; L=dx*dx+dy*dy+1e-6; t=np.clip(((XX-x0)*dx+(YY-y0)*dy)/L,0,1); d=np.hypot(XX-x0-dx*t,YY-y0-dy*t); f=(np.clip(1-d/(w*5),0,1)**2*.55*k)[...,None]; s.a=s.a+(RGBA(c)-s.a)*f; m=d<=w; s.a[m]=s.a[m]*(1-k)+RGBA(c)*k; m=d<=w*.45; s.a[m]=s.a[m]*(1-k)+255*k
    def dark(s,k,lamps):
        f=np.zeros((128,128)); 
        for x,y,r in lamps: f=np.maximum(f,np.clip(1.25-np.hypot(XX-x,YY-y)/r*1.25,0,1))
        q=np.floor(np.clip(f+BAY[YY%4,XX%4]*.18,0,1)*5)/5; s.a*=(k+(1-k)*q)[...,None]
    def dots(s,x,y,n,r,c,seed,f):
        if not 0<=f<1: return
        q=random.Random(seed)
        for _ in range(n):
            a=q.random()*6.283; v=q.uniform(.4,1)*r*f; X=int(x+math.cos(a)*v); Y=int(y+math.sin(a)*v+f*f*12); z=2 if f<.6 else 1; s.a[max(0,Y):max(0,Y+z),max(0,X):max(0,X+z)]=RGBA(q.choice(c))
    def spr(s,i,x,y,fl=0):
        im=s.im(); S(im,i,x,y,fl); s.a=np.array(im,float)
    def hero(s,x,y,t,st='idle',fl=0): im=s.im(); H(im,x,y,t,st,fl); s.a=np.array(im,float)
