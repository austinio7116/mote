"""the 21 places, painted: python3 gen_lands.py [number ...]  ->  ../landNN.png"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); os.chdir(os.path.dirname(os.path.abspath(__file__)))
from st import *; from scipy.ndimage import gaussian_filter; from multiprocessing import Pool
yy,xx=np.mgrid[0:W,0:W]; UX,UY=xx/S,yy/S
arr=lambda im: np.asarray(im.convert('RGB')).astype(float)
def img(a): return Image.fromarray(np.clip(a,0,255).astype(np.uint8)).convert('RGBA')
def bl(im,c,m): a=arr(im); return img(a+(np.asarray(c,float)-a)*np.clip(m,0,1)[...,None])
def n1(seed,cells,octv=5,k=.5):
    r=np.random.default_rng(seed); o=np.zeros(W); a=1; s=0; X=np.arange(W)/W
    for i in range(octv):
        c=int(cells*2**i)+3; g=r.random(c); t=X*(c-2); j=t.astype(int); f=t-j; f=f*f*(3-2*f); o+=a*(g[j]*(1-f)+g[j+1]*f); s+=a; a*=k
    return o/s
def nz(cx,cy,seed,octv=4):
    r=np.random.default_rng(seed); o=np.zeros((W,W)); a=1; s=0
    for k in range(octv): g=r.random((max(2,int(cy*2**k)+2),max(2,int(cx*2**k)+2))); o+=a*np.asarray(Image.fromarray((g*255).astype(np.uint8)).resize((W,W),Image.BICUBIC),float)/255; s+=a; a*=.5
    return o/s
def clouds(im,y0,y1,c,seed,k=.8,lo=.52,sq=3.2):
    q=nz(3,3*sq,seed,5); m=np.clip((q-lo)*6,0,1)*np.clip((UY-y0)/6,0,1)*np.clip((y1-UY)/8,0,1); q2=np.roll(q,-int(1.6*S),0); l=np.clip(.5+(q-q2)*7,0,1); a=arr(im); C=np.asarray(c[0],float)*(1-l[...,None])+np.asarray(c[1],float)*l[...,None]; return img(a+(C-a)*(m*k)[...,None])
def sun(im,x,y,r,c,g=1.,disc=1):
    d=np.hypot(UX-x,UY-y); a=arr(im); w=np.exp(-(d/(r*3.0))**1.1)*.58*g; a=a+np.asarray(c,float)*w[...,None]*(1-np.clip(a/255,0,1)*.72); im=img(a); return bl(im,mix(c,(255,255,255),.86),np.clip((r-d)*3,0,1)) if disc else im
def stars(im,n,seed,y1=60):
    r=random.Random(seed); d=ImageDraw.Draw(im)
    for _ in range(n): x,y=r.uniform(0,128),r.uniform(13,y1)*r.uniform(.4,1)+4; E(d,x,y,r.choice((.3,.35,.5)),fill=r.choice(((255,255,255),(200,220,255),(255,236,200))))
    return im
def ridge(im,y,amp,seed,lit,dark,cells=3,haze=None,snow=None,rough=.5,sl=.5,tex=.25,peak=0,shape=None):
    """a line of hills or mountains; lit on the left faces, with spurs running down"""
    H=n1(seed,cells,6,rough); H=1-np.abs(H*2-1)*1.6 if peak else H; H=y-(H-.5)*2*amp if not peak else y-H*amp
    if shape is not None: H=H-shape
    dep=np.maximum(0,UY-H[None,:]); w=(nz(10,6,seed+3,4)-.5); G=np.gradient(np.asarray(Image.fromarray(H.astype(np.float32)[None,:]).resize((W,1))),axis=1)[0]*S; G=np.convolve(G,np.ones(S)/S,'same'); ix=np.clip(xx+(dep*sl+w*9)*S*np.sign(w+.02)*.5,0,W-1).astype(int); l=np.clip(.5-G[ix]*.55+w*1.1,0,1); l=l*(1-tex)+tex*nz(26,20,seed+5,3); c=lerp(dark,lit,np.clip(l*1.35-.18,0,1))
    if snow: sn=np.clip((snow-dep+w*16)*.45,0,1); c=c+(lerp((132,152,204),(255,255,255),np.clip(l*1.7-.25,0,1))-c)*sn[...,None]
    if haze is not None: c=c+(np.asarray(haze,float)-c)*np.clip(dep/26,0,.62)[...,None]
    m=np.clip((UY-H[None,:])*S*.8,0,1)[...,None]; a=arr(im); return img(a+(c-a)*m),H
SNAP=[None]; LIT=[(64,40)]
def persp(cx,cy,seed,octv,y0,k=26.):
    """noise lying flat on the ground: fine far away, broad near by"""
    d=np.clip(UY-y0,0,None); z=k/(d+5.); r=np.random.default_rng(seed); o=np.zeros((W,W)); a=1; s=0; u=(UX-64)*z*cx/64; v=z*cy*4
    for _ in range(octv): g=r.random((64,64)); x=u*1.0; y=v; i=np.floor(x).astype(int); j=np.floor(y).astype(int); f=x-i; h=y-j; f=f*f*(3-2*f); h=h*h*(3-2*h); G=lambda p,q: g[p%64,q%64]; o+=a*((G(j,i)*(1-f)+G(j,i+1)*f)*(1-h)+(G(j+1,i)*(1-f)+G(j+1,i+1)*f)*h); s+=a; a*=.55; u=u*2; v=v*2
    return o/s
def ground(im,y,amp,seed,lit,dark,cells=2,tuft=None,cell=(20,34),near=1.2,shape=None):
    H=y-(n1(seed,cells,3)-.5)*2*amp; H=H-shape if shape is not None else H; hz=float(np.median(H))-2; dep=np.clip((UY-H[None,:])/48,0,1); q=persp(7.5,2.2,seed+1,3,hz); h=ndi_blur(q,5); gx=np.gradient(h,axis=1)*S; gy=np.gradient(h,axis=0)*S; sx=np.clip((LIT[0][0]-UX)/64,-1,1); l=np.clip(.56+np.tanh((gx*sx*-1.2+gy*-.55)*2.4)*.30-(dep-.35)*.30+(nz(cell[0],cell[1]*1.1,seed+2,4)-.5)*.50,0,1); deep=mix(dark,(16,10,50),.22); c=cr([(0,deep),(.38,dark),(.72,lit),(1,mix(lit,(255,250,205),.42))],l)
    band=np.exp(-((UY-H[None,:]-3)/5)**2); c=c+(np.asarray(mix(lit,(255,246,210),.5),float)-c)*(band*.42)[...,None]; m=np.clip((UY-H[None,:])*S*.8,0,1)[...,None]; a=arr(im); im=img(a+(c-a)*m); d=ImageDraw.Draw(im); r=random.Random(seed)
    if tuft:
        P=[]
        for _ in range(46):
            x0=r.uniform(-4,132); v0=H[int(np.clip(x0,0,127)*S)]+2+r.random()**.8*58
            for _ in range(r.randrange(3,9)): P.append((v0+r.gauss(0,1.2),x0+r.gauss(0,3.4)))
        for v,x in sorted(P):
            if v>127 or v<H[int(np.clip(x,0,127.9)*S)]+1.5: continue
            k=(.30+(v-hz)/44*near); cc=r.choice(tuft)
            for t in (-1,-.4,.3,1): LN(d,[(x+t*.5*k,v),(x+t*k*1.3+r.uniform(-.3,.3),v-r.uniform(1.6,2.5)*k)],max(.34,.42*k),fill=mix(cc,(10,10,50),.42) if t>0 else cc)
            if sum(cc)>470 and r.random()<.6: E(d,x,v-2.1*k,.55*k+.1,fill=mix(cc,(255,255,255),.35))
    return im,H
def water(im,y0,y1,top,bot,sx=64,gl=(255,250,220),seed=3,gk=.8,wave=1.):
    t=np.clip((UY-y0)/(y1-y0),0,1); q=nz(5,70,seed,3); q2=nz(9,46,seed+1,3); c=lerp(top,bot,t); c=c+((q-.5)*70*wave*(.4+t))[...,None]; w=5+t*20; g=np.exp(-((UX-sx)/w)**2)*np.clip((q2-.5+.10*np.exp(-((UX-sx)/w)**2))*13,0,1)*gk; c=c+(np.asarray(gl,float)-c)*g[...,None]; m=((UY>=y0)&(UY<=y1))[...,None]; a=arr(im); return img(np.where(m,c,a))
def mist(im,y,h,c,seed,k=.7): q=nz(2.5,7,seed,3); return bl(im,c,np.exp(-((UY-y)/h)**2)*np.clip(q*2.2-.55,0,1)*k)
R0=(26,18,38)
def ob(d,P,c,rim=R0,w=.8): LN(d,P+[P[0]],w,fill=rim); PG(d,P,fill=c)
def pine(d,x,y,h,c=(38,96,70),snow=None):
    l,k=mix(c,(255,255,210),.28),mix(c,(8,10,40),.45); RC(d,x-h*.035,y-h*.16,x+h*.035,y,fill=(70,44,40))
    for i in range(4): t=y-h*(.12+i*.21); w=h*(.27-.055*i); P=[(x,t-h*.33),(x-w,t),(x+w,t)]; PG(d,[(x,t-h*.35),(x-w-.4,t+.5),(x+w+.4,t+.5)],fill=mix(k,(0,0,20),.4)); PG(d,P,fill=k); PG(d,[(x,t-h*.33),(x-w,t),(x+w*.12,t-h*.03)],fill=l if i%2 else c); snow and PG(d,[(x,t-h*.33),(x-w*.62,t-h*.1),(x+w*.3,t-h*.13)],fill=snow)
def blob(d,x,y,r,c,seed=1,n=16,sq=.75):
    rn=random.Random(seed); k,l=mix(c,(10,14,50),.5),mix(c,(255,250,170),.36); Q=[(rn.gauss(0,.42)*r,rn.gauss(0,.36)*r*sq,rn.uniform(.32,.5)*r) for _ in range(n)]
    for a,b,q in Q: E(d,x+a,y+b,q+.5,fill=mix(k,(6,6,24),.45))
    for a,b,q in Q: E(d,x+a,y+b,q,fill=k)
    for a,b,q in Q: E(d,x+a-q*.16,y+b-q*.2,q*.74,fill=c)
    for a,b,q in Q[::2]: E(d,x+a-q*.34,y+b-q*.42,q*.36,fill=l)
def tree(d,x,y,h,c,seed=1,t=(86,56,46)): PG(d,[(x-h*.07,y),(x+h*.07,y),(x+h*.03,y-h*.6),(x-h*.03,y-h*.6)],fill=t); blob(d,x,y-h*.68,h*.42,c,seed)
def palm(d,x,y,h,c=(44,120,70),lean=.2,seed=0):
    P=[(x+lean*h*(t*t),y-h*t) for t in np.linspace(0,1,9)]; LN(d,P,h*.07+.7,fill=R0); LN(d,P,h*.06,fill=(132,94,66)); tx,ty=P[-1]; rn=random.Random(seed+3)
    for k in range(9):
        a=-math.pi*(k+.5)/9+rn.uniform(-.1,.1); L=h*rn.uniform(.36,.46); Q=[(tx+math.cos(a)*L*t,ty+math.sin(a)*L*t+L*.95*t*t*(.55+.45*abs(math.cos(a)))) for t in np.linspace(0,1,8)]; n=Q[::-1]; e=[(p[0],p[1]+h*.085*math.sin(math.pi*min(1,i/7+.12))) for i,p in enumerate(Q)]; PG(d,Q+e[::-1],fill=mix(c,(8,16,40),.4) if k%2 else c); LN(d,Q,.5,fill=mix(c,(255,250,170),.4))
def baobab(d,x,y,h,c=(150,92,86),leaf=(92,130,74)):
    w=h*.13; L=[(x-w*1.25,y),(x-w,y-h*.35),(x-w*.8,y-h*.72),(x+w*.8,y-h*.72),(x+w,y-h*.35),(x+w*1.25,y)]; ob(d,L,mix(c,(30,10,40),.4)); PG(d,[L[0],L[1],L[2],(x-w*.1,y-h*.72),(x+w*.05,y-h*.3),(x-w*.1,y)],fill=c); LN(d,[(x-w*.8,y),(x-w*.62,y-h*.7)],.5,fill=mix(c,(255,230,200),.5))
    for a in (-2.7,-2.3,-1.9,-1.57,-1.2,-.85,-.45): ex,ey=x+math.cos(a)*h*.34,y-h*.7+math.sin(a)*h*.24; LN(d,[(x+math.cos(a)*w*.5,y-h*.69),(ex,ey)],h*.035,fill=mix(c,(30,10,40),.4)); blob(d,ex,ey-.4,h*.1,leaf,int(a*10)+40,7,.55)
def acacia(d,x,y,h,c=(120,130,56)):
    for a in (-.3,.05,.32): LN(d,[(x,y),(x+a*h*.2,y-h*.4),(x+a*h*1.1,y-h*.8)],h*.045,fill=(74,46,40))
    for i,(a,b) in enumerate(((-.38,.8),(0,.93),(.4,.84),(-.15,.86),(.2,.9))): blob(d,x+a*h,y-b*h,h*.24,c,i+5,9,.32)
def cypress(d,x,y,h,c=(40,84,70)): PG(d,[(x,y-h),(x-h*.13,y-h*.3),(x-h*.08,y),(x+h*.08,y),(x+h*.13,y-h*.3)],fill=mix(c,(4,8,30),.5)); PG(d,[(x-.1,y-h*.97),(x-h*.11,y-h*.3),(x-h*.05,y),(x,y-h*.2)],fill=c); LN(d,[(x-h*.05,y-h*.6),(x-h*.07,y-h*.25)],.5,fill=mix(c,(255,250,180),.4))
def box(d,x0,y0,x1,y1,c,f=.55): RC(d,x0-.5,y0-.5,x1+.5,y1+.5,fill=R0); RC(d,x0,y0,x1,y1,fill=mix(c,(40,20,70),.34)); RC(d,x0,y0,x0+(x1-x0)*f,y1,fill=c)
def roof(d,x0,x1,y,h,c): ob(d,[(x0,y),((x0+x1)/2,y-h),(x1,y)],mix(c,(40,10,50),.35)); PG(d,[(x0,y),((x0+x1)/2,y-h),((x0+x1)/2+.3,y)],fill=c)
def house(d,x,y,w,h,wall=(236,222,196),rf=(196,84,60),win=(70,60,90)):
    box(d,x-w/2,y-h,x+w/2,y,wall); roof(d,x-w*.62,x+w*.62,y-h,h*.62,rf)
    for i in (-.24,.2): RC(d,x+i*w-.6,y-h*.62,x+i*w+.6,y-h*.28,fill=win)
def dome(d,x,y,r,c,onion=1.1):
    P=[(x+r*math.sin(t)*(1+.12*math.sin(t*2)),y-r*onion*(1-math.cos(t))*.62) for t in np.linspace(math.pi/2,math.pi,10)]; Q=[(x-r,y)]+[(2*x-a,b) for a,b in P]+[(x,y-r*onion*1.42)]+P[::-1]+[(x+r,y)]; ob(d,Q,mix(c,(20,10,80),.4)); PG(d,[((a-x)*.62+x-r*.26,(b-y)*.94+y) for a,b in Q],fill=c); LN(d,[(x-r*.5,y-r*.3),(x-r*.36,y-r*.8)],.7,fill=mix(c,(255,255,255),.6)); LN(d,[(x,y-r*onion*1.4),(x,y-r*onion*1.75)],.6,fill=(255,220,130))
def tower(d,x,y,w,h,c,cap): box(d,x-w/2,y-h,x+w/2,y,c); RC(d,x-w*.7,y-h*.82,x+w*.7,y-h*.77,fill=cap); dome(d,x,y-h,w*.62,cap)
def pagoda(d,x,y,h,c=(255,196,70)):
    k=mix(c,(120,30,20),.45); P=[(x-h*.42,y),(x-h*.36,y-h*.1),(x-h*.28,y-h*.13),(x-h*.24,y-h*.26),(x-h*.12,y-h*.42),(x-h*.06,y-h*.6),(x-.3,y-h),(x+.3,y-h),(x+h*.06,y-h*.6),(x+h*.12,y-h*.42),(x+h*.24,y-h*.26),(x+h*.28,y-h*.13),(x+h*.36,y-h*.1),(x+h*.42,y)]; ob(d,P,k); PG(d,[(x+(a-x)*(.94 if a<x else .1),b) for a,b in P],fill=c); LN(d,[(x-h*.17,y-h*.3),(x-h*.05,y-h*.56)],.7,fill=(255,248,200))
    for v in (.12,.27,.42): LN(d,[(x-h*(.4-v*.66),y-h*v),(x+h*(.4-v*.66),y-h*v)],.45,fill=mix(k,(60,10,10),.4))
def torii(d,x,y,h,c=(226,62,44)):
    for s in (-1,1): LN(d,[(x+s*h*.34,y),(x+s*h*.3,y-h*.85)],h*.1+.9,fill=R0); LN(d,[(x+s*h*.34,y),(x+s*h*.3,y-h*.85)],h*.1,fill=c if s<0 else mix(c,(60,0,40),.3))
    LN(d,[(x-h*.44,y-h*.64),(x+h*.44,y-h*.64)],h*.08+.4,fill=mix(c,(60,0,40),.2)); P=[(x-h*.6,y-h*1.0),(x,y-h*.9),(x+h*.6,y-h*1.0),(x+h*.56,y-h*.86),(x,y-h*.78),(x-h*.56,y-h*.86)]; ob(d,P,c); LN(d,[(x-h*.6,y-h*1.),(x,y-h*.9),(x+h*.6,y-h*1.)],h*.05+.3,fill=(50,30,46))
def church(d,x,y,h,w=(250,240,214),t=(222,170,90)):
    box(d,x-h*.26,y-h*.55,x+h*.26,y,w,.8); PG(d,[(x-h*.27,y-h*.55),(x-h*.12,y-h*.66),(x,y-h*.78),(x+h*.12,y-h*.66),(x+h*.27,y-h*.55)],fill=w); LN(d,[(x-h*.27,y-h*.55),(x-h*.12,y-h*.66),(x,y-h*.78),(x+h*.12,y-h*.66),(x+h*.27,y-h*.55)],.7,fill=t)
    for s in (-1,1): X_=x+s*h*.36; box(d,X_-h*.1,y-h*.68,X_+h*.1,y,w); RC(d,X_-h*.12,y-h*.5,X_+h*.12,y-h*.47,fill=t); E(d,X_,y-h*.6,h*.04,fill=(60,50,90)); dome(d,X_,y-h*.68,h*.11,t,.95)
    RC(d,x-h*.07,y-h*.24,x+h*.07,y,fill=(110,56,40)); E(d,x,y-h*.24,h*.07,fill=(110,56,40)); E(d,x,y-h*.46,h*.07,fill=(90,110,170)); LN(d,[(x-h*.26,y-h*.36),(x+h*.26,y-h*.36)],.6,fill=t); LN(d,[(x,y-h*.78),(x,y-h*.92)],.6,fill=t); LN(d,[(x-h*.04,y-h*.87),(x+h*.04,y-h*.87)],.5,fill=t)
def castle(d,x,y,h,c=(222,206,186),r=(170,64,60)):
    box(d,x-h*.6,y-h*.36,x+h*.6,y,c,.7)
    for dx,w,hh in ((-.55,.2,.62),(-.18,.24,.92),(.2,.2,.7),(.56,.18,.55)): box(d,x+dx*h-w*h/2,y-hh*h,x+dx*h+w*h/2,y,c); roof(d,x+dx*h-w*h*.66,x+dx*h+w*h*.66,y-hh*h,h*.32,r); RC(d,x+dx*h-.5,y-hh*h*.8,x+dx*h+.4,y-hh*h*.8+1.6,fill=(255,214,120))
def cactus(d,x,y,h,c=(70,130,80)):
    for P in ([(x,y),(x,y-h)],[(x,y-h*.4),(x-h*.24,y-h*.42),(x-h*.24,y-h*.75)],[(x,y-h*.3),(x+h*.22,y-h*.34),(x+h*.22,y-h*.62)]): LN(d,P,h*.13+.9,fill=R0); LN(d,P,h*.13,fill=mix(c,(10,20,50),.35)); LN(d,[(a-h*.025,b) for a,b in P],h*.05,fill=mix(c,(255,255,170),.25)); E(d,P[-1][0],P[-1][1],h*.065,fill=c)
def arches(d,x0,x1,y,h,c=(226,150,110),n=9):
    w=(x1-x0)/n; RC(d,x0,y-h-1.6,x1,y-h,fill=mix(c,(255,240,200),.35))
    for i in range(n+1): X_=x0+i*w; RC(d,X_-w*.12-.4,y-h,X_+w*.12+.4,y+1,fill=mix(c,(60,20,60),.45)); RC(d,X_-w*.12,y-h,X_+w*.02,y+1,fill=c)
    for i in range(n): X_=x0+(i+.5)*w; d.pieslice(((X_-w*.62)*S,(y-h-w*.1)*S,(X_+w*.62)*S,(y-h+w*1.0)*S),180,360,fill=c); d.pieslice(((X_-w*.38)*S,(y-h+w*.12)*S,(X_+w*.38)*S,(y-h+w*.88)*S),180,360,fill=mix(c,(70,30,70),.6))
    RC(d,x0,y-h-.3,x1,y-h+.5,fill=mix(c,(60,20,60),.3))
def boat(d,x,y,k,sail=(255,244,220),hull=(134,70,46)): ob(d,[(x-k,y-k*.24),(x+k,y-k*.24),(x+k*.7,y+k*.14),(x-k*.7,y+k*.14)],hull); LN(d,[(x,y-k*.2),(x,y-k*2)],.5,fill=(70,44,40)); PG(d,[(x+.4,y-k*1.95),(x+.4,y-k*.4),(x+k*.95,y-k*.45)],fill=sail); PG(d,[(x-.4,y-k*1.7),(x-.4,y-k*.4),(x-k*.7,y-k*.45)],fill=mix(sail,(90,70,140),.3))
def houseboat(d,x,y,k): ob(d,[(x-k*1.3,y-k*.2),(x+k*1.3,y-k*.2),(x+k,y+k*.2),(x-k,y+k*.2)],(110,60,40)); box(d,x-k*.9,y-k*.75,x+k*.9,y-k*.2,(214,150,88)); PG(d,[(x-k*1.1,y-k*.75),(x+k*1.1,y-k*.75),(x+k*.85,y-k*1.05),(x-k*.85,y-k*1.05)],fill=(160,60,52)); [RC(d,x+a*k-.5,y-k*.6,x+a*k+.6,y-k*.35,fill=(255,226,140)) for a in (-.6,-.2,.2,.6)]
def boulder(d,x,y,r,c,seed=1):
    rn=random.Random(seed); P=[(x+math.cos(a)*r*rn.uniform(.86,1.1),y+math.sin(a)*r*.74*rn.uniform(.86,1.08)) for a in np.linspace(0,TAU,10)[:-1]]; ob(d,P,mix(c,(16,10,50),.5)); PG(d,[(x+(a-x)*.82-r*.1,y+(b-y)*.8-r*.1) for a,b in P],fill=c); PG(d,[(x+(a-x)*.45-r*.24,y+(b-y)*.42-r*.26) for a,b in P],fill=mix(c,(255,255,230),.38))
def crystal(d,x,y,h,c,a=0.):
    ca,sa=math.cos(a),math.sin(a); f=lambda u,v:(x+(u*ca-v*sa)*h,y+(u*sa+v*ca)*h); PG(d,[f(-.2,.05),f(-.2,-.72),f(0,-1.06),f(.2,-.72),f(.2,.05)],fill=mix(c,(20,0,50),.65)); PG(d,[f(-.16,0),f(-.16,-.7),f(0,-.98),f(0,0)],fill=mix(c,(255,240,255),.42)); PG(d,[f(0,0),f(0,-.98),f(.16,-.7),f(.16,0)],fill=c); PG(d,[f(.06,0),f(.06,-.84),f(.16,-.7),f(.16,0)],fill=mix(c,(20,0,60),.35))
def headframe(d,x,y,h,c=(120,96,96)):
    for a,b in (((-.3,0),(-.07,-.9)),((.3,0),(.07,-.9)),((.62,0),(.07,-.86)),((-.2,-.34),(.2,-.34)),((-.13,-.62),(.13,-.62)),((-.26,-.05),(.2,-.34)),((-.2,-.34),(.13,-.62))): LN(d,[(x+a[0]*h,y+a[1]*h),(x+b[0]*h,y+b[1]*h)],h*.045+.4,fill=c)
    E(d,x,y-h*.92,h*.13,fill=(40,26,44)); E(d,x,y-h*.92,h*.1,fill=mix(c,(255,220,160),.4)); E(d,x,y-h*.92,h*.06,fill=(60,44,70)); box(d,x+h*.5,y-h*.26,x+h*.95,y,(150,100,80)); roof(d,x+h*.45,x+h,y-h*.26,h*.15,(120,70,66)); RC(d,x+h*.6,y-h*.18,x+h*.7,y-h*.08,fill=(255,214,120))
def windpump(d,x,y,h):
    for s in (-1,1): LN(d,[(x+s*h*.16,y),(x,y-h*.82)],.7,fill=(80,60,70))
    for v in (.2,.42,.6): LN(d,[(x-h*.16*(1-v),y-h*v),(x+h*.16*(1-v),y-h*v)],.5,fill=(80,60,70))
    for k in range(10): a=k*TAU/10; PG(d,[(x,y-h*.84),(x+math.cos(a-.17)*h*.2,y-h*.84+math.sin(a-.17)*h*.2),(x+math.cos(a+.17)*h*.2,y-h*.84+math.sin(a+.17)*h*.2)],fill=(214,206,214) if k%2 else (150,140,164))
    PG(d,[(x+h*.05,y-h*.84),(x+h*.38,y-h*.93),(x+h*.38,y-h*.76)],fill=(196,84,60))
def berg(d,x,y,w,h,seed=1):
    rn=random.Random(seed); T=[(x-w,y)]+[(x+w*t,y-h*(1-abs(t+.15)**1.4)*rn.uniform(.62,1.05)) for t in (-.72,-.45,-.2,.08,.34,.62)]+[(x+w,y)]; PG(d,T,fill=(108,168,216)); 
    for i in range(1,len(T)-1): PG(d,[T[i],T[i-1],((T[i][0]+T[i-1][0])/2+w*.1,y)],fill=(238,250,255) if i%2 else (190,226,246))
    LN(d,[(x-w,y+.4),(x+w,y+.4)],1,fill=(140,226,236))
def fall_(im,x,y0,y1,w,seed=1): q=nz(60,4,seed,3); m=np.clip((w-np.abs(UX-x-(q-.5)*1.4))*2,0,1)*((UY>y0)&(UY<y1)); im=bl(im,(236,250,255),m*(.55+.6*(q-.3))); return bl(im,(240,250,255),np.exp(-(((UX-x)/(w*2.4))**2+((UY-y1)/2.4)**2))*.85)
A_=[(14,104),(34,108),(56,104),(78,108),(100,101),(111,88),(89,86),(65,89),(42,83),(62,73)]; B_=[(128-x,y) for x,y in A_]; C_=[(64,108),(40,105),(18,97),(34,86),(58,91),(82,97),(107,92),(97,79),(73,79),(50,73)]; D_=[(128-x,y) for x,y in C_]
NODES=[A_,D_,B_,C_,A_,C_,B_,A_,D_,C_,B_,D_,A_,C_,B_,D_,A_,C_,B_,D_,A_]
def curve(P,n=14):
    Q=[P[0]]+P+[P[-1]]; o=[]
    for i in range(1,len(Q)-2):
        for k in range(n): t=k/n; p0,p1,p2,p3=[np.array(q,float) for q in Q[i-1:i+3]]; o.append(tuple(.5*((2*p1)+(-p0+p2)*t+(2*p0-5*p1+4*p2-p3)*t*t+(-p0+3*p1-3*p2+p3)*t**3)))
    return o+[P[-1]]
def trail(im,i,c,k=.7,w=1.9):
    """the road: wide near us, narrow far away, worn in the middle. Over water it is a line of stepping stones"""
    Q=curve(NODES[i]); wd=lambda y:1.0+max(0,(y-70))/38*3.1; r=random.Random(i+3)
    if i in (5,8,9):
        d=ImageDraw.Draw(im); L=[0]; T=0; o=[]
        for p,q in zip(Q,Q[1:]):
            T+=math.hypot(q[0]-p[0],(q[1]-p[1])*1.8)
            if T>=(4.4 if q[1]>84 else 3.3): T=0; o.append(q)
        for x,y in sorted(o,key=lambda p:p[1]):
            q=wd(y)*.80+.25; x+=r.uniform(-.25,.25); g=mix(c,(90,86,120),.30+r.uniform(-.08,.08)); E(d,x+.3,y+q*.42,q*1.16,q*.60,fill=mix(c,(20,40,90),.80)); E(d,x,y+q*.24,q,q*.52,fill=mix(g,(20,16,60),.55)); E(d,x,y,q,q*.52,fill=g); E(d,x-q*.16,y-q*.09,q*.74,q*.34,fill=mix(g,(255,252,232),.50))
        SNAP[0]=im.copy(); return im
    m=Image.new('L',(W,W),0); d=ImageDraw.Draw(m); [E(d,x,y,wd(y),wd(y)*.56,fill=255) for x,y in curve(NODES[i],60)]; raw=m; e=nz(34,46,i+60,2)-.5; m=np.asarray(raw.filter(ImageFilter.GaussianBlur(S*.45)),float)/255; m=np.clip((m-.5+e*.5)*3+.5,0,1); core=np.asarray(raw.filter(ImageFilter.GaussianBlur(S*1.1)),float)/255; up=np.clip(np.roll(m,int(.9*S),0)-m,0,1); lo=np.clip(np.roll(m,-int(.8*S),0)-m,0,1)
    im=bl(im,mix(c,(24,10,44),.78),up*.62); im=bl(im,mix(c,(255,255,235),.4),lo*.34); q=nz(50,84,i+80,3); t=np.clip(.10+core*.62+(q-.5)*1.0,0,1); C=cr([(0,mix(c,(70,30,50),.62)),(.45,mix(c,(120,70,60),.30)),(.8,c),(1,mix(c,(255,255,240),.5))],t); a=arr(im); im=img(a+(C-a)*(m*(.93 if i!=20 else .7))[...,None]); d=ImageDraw.Draw(im)
    for x,y in curve(NODES[i],9):
        if r.random()<.75: z=wd(y); a_=r.choice((-1,1))*r.uniform(.95,1.25); k_=.20+z*.15; X,Y=x+a_*z,y+r.uniform(-.5,.5)*z*.5; E(d,X+.1,Y+k_*.5,k_*1.2,k_*.75,fill=mix(c,(24,10,44),.7)); E(d,X,Y,k_,k_*.7,fill=mix(c,(180,170,170),.4)); E(d,X-k_*.2,Y-k_*.2,k_*.45,k_*.3,fill=mix(c,(255,255,255),.55))
    SNAP[0]=im.copy(); return im
def ndi_blur(a,px): return gaussian_filter(a,px)
def finish(im,i):
    """shadows under what stands on the ground, light along its edges, then the air: glow round what is bright, deep corners, grass right under our noses"""
    a=arr(im)
    if SNAP[0] is not None:
        b=arr(SNAP[0]); m=(np.abs(a-b).sum(-1)>10)*1.; lx=LIT[0][0]; low=np.clip((UY-66)/14,0,1); sh=np.zeros_like(m)
        for k in range(1,9): dx=(1 if lx<64 else -1)*k*.62; sh=np.maximum(sh,np.roll(np.roll(m,int(k*.42*S),0),int(dx*S),1)*(1-k*.085))
        sh=gaussian_filter(sh,S*.45)*low*(1-m); a=a*(1-(sh*.50)[...,None])+np.array([22,10,56.])*(sh*.14)[...,None]; g=1 if lx<64 else -1; rim=np.clip(m-np.roll(np.roll(m,int(.55*S),0),g*int(.55*S),1),0,1); a=a+(255-a)*(rim*.34*np.array([1.,.94,.72])[:,None,None]).transpose(1,2,0)
        dk=np.clip(m-np.roll(np.roll(m,-int(.8*S),0),-g*int(.8*S),1),0,1); a=a*(1-.28*dk[...,None])
    f=FRONT[i]
    if f:
        im=img(a); d=ImageDraw.Draw(im); r=random.Random(i*7+1); cs,h=f
        for j,(kk,yy) in enumerate(((.55,128.5),(.0,130.5))):
            for x in np.arange(-3,131,.85 if j else 1.1):
                e=(abs(x-64)/64)**2; L=(h*(.35+.9*e)*r.uniform(.6,1.25))*(1. if j else .85); w=r.uniform(-1.6,1.6)+(1 if x<64 else -1)*e*1.5; cc=mix(cs[r.randrange(len(cs))],(8,4,34),.40+.34*j*(r.random()<.8)); PG(d,[(x-.62,yy),(x+w*.45-.36,yy-L*.6),(x+w,yy-L),(x+w*.45+.34,yy-L*.6),(x+.62,yy)],fill=cc)
        a=arr(im)
    lum=a.max(-1); br=np.clip((lum-196)/59,0,1)[...,None]*a; gl=np.stack([gaussian_filter(br[...,c],S*3.2) for c in range(3)],-1); a=255-(255-a)*(1-np.clip(gl*.30,0,255)/255); g=a.mean(-1,keepdims=True); a=g+(a-g)*1.14; x=np.clip(a/255,0,1); a=255*(x+(x*x*(3-2*x)-x)*.42); r=np.hypot((UX-64)/80,(UY-54)/88); v=np.clip((r-.62)*.9,0,.42)[...,None]; a=a*(1-v)+np.array([16,8,48.])*v*.55; return img(a)
_G=lambda *c:(c,6.5)
FRONT=[((( 214,180,104),(170,150,80)),5),(((120,160,50),(170,190,70)),7),(((130,160,60),(90,110,40)),6),(((214,160,90),(180,120,70)),4),(((120,130,70),(160,160,90)),6),None,(((40,120,90),(30,90,90)),8),(((130,110,50),(90,90,50)),7),None,None,(((210,110,60),(170,80,50)),4),(((190,120,100),(150,90,90)),5),(((150,110,70),(80,120,70)),6),(((236,190,80),(200,150,60)),8),(((110,90,130),(80,70,110)),4),(((90,180,70),(50,140,70)),8),(((170,160,90),(120,130,70)),6),(((150,120,170),(110,90,140)),5),(((60,160,70),(30,120,70)),9),(((220,140,80),(180,100,70)),4),None]
SUN={0:86,1:20,2:104,3:30,6:88,7:64,8:70,9:64,13:98,16:14,17:40,19:34}
def L1():
    im=grad([(0,(112,142,206)),(.28,(246,190,190)),(.46,(255,226,178)),(1,(255,226,178))]); im=sun(im,86,50,5,(255,214,130)); im=clouds(im,10,48,((214,140,170),(255,240,214)),4,.85); im=water(im,55,86,(196,190,206),(58,112,150),86,(255,240,190),5); d=ImageDraw.Draw(im); boat(d,30,59,4); boat(d,49,57,2.4); im,H=ground(im,79,5,12,(255,232,176),(196,146,104),2,((150,150,84),(196,180,100),(110,120,74)),shape=np.clip((np.arange(W)/S-70)/58,0,1)**1.4*17+np.clip((26-np.arange(W)/S)/26,0,1)**2*8); im=trail(im,0,(255,246,212)); d=ImageDraw.Draw(im); r=random.Random(3)
    for x,y,h in ((120,66,30),(108,69,24),(127,72,34),(98,74,17),(4,76,19)): pine(d,x,y,h,(52,104,84))
    x=16; PG(d,[(x-3.4,71),(x-2,45),(x+2,45),(x+3.4,71)],fill=R0); PG(d,[(x-2.8,70.5),(x-1.6,45),(x+1.6,45),(x+2.8,70.5)],fill=(250,240,230)); [PG(d,[(x-2.8+k*.16,70.5-k*3.6),(x+2.8-k*.16,70.5-k*3.6),(x+2.6-k*.16,67-k*3.6),(x-2.6+k*.16,67-k*3.6)],fill=(220,84,74)) for k in (1,3,5)]; box(d,x-1.6,41,x+1.6,45,(255,236,150)); roof(d,x-2.4,x+2.4,41,3,(190,60,60))
    for _ in range(26): x,y=r.uniform(4,124),r.uniform(88,126); E(d,x,y+.4,.9,fill=(120,60,20)); E(d,x,y,.8,fill=(255,160,30)); E(d,x-.2,y-.25,.3,fill=(255,240,180))
    return im
def L2():
    im=grad([(0,(82,140,214)),(.4,(190,222,240)),(1,(236,238,214))]); im=clouds(im,12,44,((176,196,226),(255,255,250)),9,.95); im=sun(im,20,24,4,(255,240,170),.7,0); im,_=ridge(im,50,7,5,(142,176,190),(104,140,180),3); im,H=ridge(im,60,8,8,(150,170,86),(70,112,84),2,shape=16*np.exp(-((np.arange(W)/S-88)/20)**2)); d=ImageDraw.Draw(im); r=random.Random(5)
    for _ in range(150): x=r.uniform(0,128); y=H[int(x*S)%W]+r.uniform(3,20); blob(d,x,y,r.uniform(1.4,2.5),r.choice(((206,110,44),(226,158,54),(150,140,60),(178,70,44),(96,130,66))),r.randrange(99),5)
    castle(d,88,49,18); im,H=ground(im,78,5,14,(166,190,84),(82,122,62),2,((214,206,96),(94,140,62),(226,120,70))); im=trail(im,1,(238,214,160)); d=ImageDraw.Draw(im)
    for x,y,w in ((14,76,10),(26,74,9),(8,82,12),(34,78,8)): house(d,x,y,w,w*.72)
    for x,y,h,c in ((122,84,20,(214,120,40)),(112,78,13,(196,72,44)),(4,104,18,(226,160,50)),(126,112,20,(196,80,40))): tree(d,x,y,h,c,int(x))
    return im
def L3():
    im=grad([(0,(30,130,214)),(.4,(140,220,240)),(1,(220,244,236))]); im=sun(im,104,26,6,(255,244,180)); im=clouds(im,14,40,((200,226,240),(255,255,255)),14,.6,.56); im=water(im,50,92,(40,160,206),(36,190,190),104,seed=8); t=np.arange(W)/S; im,H=ridge(im,60,3,31,(96,84,84),(38,30,46),5,shape=34*np.clip(1-np.abs(t-44)/40,0,1)**1.25-7*np.exp(-((t-44)/5)**2),rough=.6); q=nz(4,6,77,4); im=bl(im,(196,190,196),np.exp(-((UX-46-(34-UY)*.5-(q-.5)*20)/(3+(36-UY)*.24).clip(2))**2)*((UY<35)*np.clip((UY-10)/12,0,1))*.75*np.clip(q*2-.4,0,1)); im=sun(im,44,36,2.4,(255,120,40),1.1,0); im,H=ground(im,80,4,15,(178,192,84),(96,110,52),2,((140,160,60),(80,76,60))); im=trail(im,2,(222,226,140)); d=ImageDraw.Draw(im); r=random.Random(4)
    for x,y,q in ((8,92,7),(121,80,6),(114,112,8),(30,118,6),(70,120,5),(4,70,5)): boulder(d,x,y,q,(82,72,84),int(x))
    for _ in range(40): x,y=r.uniform(3,125),r.uniform(86,126); PG(d,[(x-.9,y),(x,y-1),(x+.9,y),(x,y+1)],fill=r.choice(((190,240,60),(140,200,40),(230,255,130))))
    palm(d,118,78,21,lean=-.25); palm(d,124,80,15,lean=.1,seed=4); return im
def L4():
    im=grad([(0,(70,60,130)),(.25,(200,100,140)),(.48,(255,190,120)),(1,(255,214,140))]); im=sun(im,30,48,6,(255,190,90)); im=clouds(im,12,40,((150,70,130),(255,176,130)),22,.8); im,_=ridge(im,54,13,41,(212,130,120),(130,76,122),4,peak=1); im,H=ground(im,66,3,42,(242,190,116),(196,124,86),2); d=ImageDraw.Draw(im); T_=(34,190,196); w=(246,214,160)
    for x,y,h in ((36,68,10),(24,70,9),(122,70,11),(12,71,10),(112,68,8)): box(d,x-h*.6,y-h*.6,x+h*.6,y,(236,186,130)); dome(d,x,y-h*.6,h*.4,(236,196,150),.8)
    tower(d,62,69,4,36,w,T_); tower(d,100,69,4,36,w,T_); box(d,66,51,96,69,w,.75); box(d,73,45,89,69,(252,226,178),.75); dome(d,81,45,8.5,T_,1.25); [PG(d,[(x-1.7,69),(x-1.7,60),(x,57),(x+1.7,60),(x+1.7,69)],fill=(40,100,150)) for x in (69.5,92.5)]; PG(d,[(77,69),(77,56),(81,51),(85,56),(85,69)],fill=(30,120,160)); PG(d,[(78.6,69),(78.6,58),(81,55),(83.4,58),(83.4,69)],fill=(60,30,70)); LN(d,[(73,48),(89,48)],1,fill=T_)
    im,H=ground(im,77,4,43,(255,210,132),(206,138,90),2,((220,170,90),(150,140,90))); im=trail(im,3,(255,238,186)); d=ImageDraw.Draw(im)
    for x,y,h in ((8,86,20),(16,83,15),(118,82,17),(125,87,22),(110,79,12)): cypress(d,x,y,h)
    for i in range(4):
        x=18+i*10.5; y=119-i*.5; c=(104,54,58); E(d,x,y-4.4,2.7,1.5,fill=c); E(d,x-.3,y-6,1.5,1.2,fill=((214,60,70),(40,150,170),(236,170,50),(214,60,70))[i]); LN(d,[(x+2.2,y-4.6),(x+3.6,y-5),(x+4.2,y-7.8)],1.,fill=c); E(d,x+4.8,y-7.9,1.1,.65,fill=c); [LN(d,[(x+q,y-3.6),(x+q+.2,y)],.65,fill=c) for q in (-2,-1.1,1.1,2)]
    return im
def L5():
    im=grad([(0,(40,92,190)),(.35,(140,190,236)),(1,(214,230,240))]); im=clouds(im,12,36,((170,196,232),(255,255,255)),28,.7,.55); im,_=ridge(im,60,42,58,(164,170,206),(92,104,164),3,peak=1,snow=26,rough=.58); im,_=ridge(im,68,30,64,(188,156,138),(90,76,112),4,peak=1,snow=7,rough=.58); im=mist(im,60,5,(226,236,246),6,.6); im,H=ground(im,74,5,66,(196,176,110),(122,110,92),2,((170,180,90),(120,150,80))); d=ImageDraw.Draw(im); Q=curve([(128,82),(96,78),(70,81),(30,77),(20,92),(66,97),(116,112),(100,128)],20)
    for w,c in ((5.4,(60,60,80)),(4.6,(30,110,190)),(2.6,(70,170,226)),(.9,(200,240,250))): [LN(d,[a,b],w*(.4+(a[1]-74)/40),fill=c) for a,b in zip(Q,Q[1:])]
    im=trail(im,4,(240,220,170)); d=ImageDraw.Draw(im)
    for x,y,h in ((6,86,22),(12,84,17),(18,82,13),(122,78,17),(116,77,13)): cypress(d,x,y,h,(150,170,60))
    for x,y,k,c in ((50,120,8,(214,80,70)),(28,121,6,(240,200,120))): PG(d,[(x-k,y),(x-k*.6,y-k*.6),(x,y-k*.95),(x+k*.6,y-k*.6),(x+k,y)],fill=R0); PG(d,[(x-k*.92,y-.3),(x-k*.55,y-k*.55),(x,y-k*.86),(x+k*.55,y-k*.55),(x+k*.92,y-.3)],fill=c); PG(d,[(x,y-k*.86),(x+k*.55,y-k*.55),(x+k*.92,y-.3),(x+k*.2,y-.3)],fill=mix(c,(40,10,60),.35)); PG(d,[(x-1.2,y-.3),(x,y-k*.5),(x+1.2,y-.3)],fill=(60,30,40))
    return im
def L6():
    im=grad([(0,(60,110,200)),(.3,(170,196,236)),(.5,(250,214,210)),(1,(250,220,210))]); im,_=ridge(im,60,40,71,(200,196,226),(106,120,184),3,peak=1,snow=30,rough=.56); im,_=ridge(im,64,10,75,(110,150,130),(62,96,120),4); im=water(im,63,128,(150,184,214),(38,96,142),40,(255,236,220),9,.4,.7); a=arr(im); f=a[::-1]; k=np.clip((UY-63)/3,0,1)*np.clip((94-UY)/30,0,1)*.45; sh=int((126-128)*S); f=np.roll(f,sh,0); im=img(a*(1-k[...,None])+f*k[...,None]*[.8,.9,1.]); d=ImageDraw.Draw(im); houseboat(d,96,71,9); houseboat(d,118,74,7); r=random.Random(5)
    im=trail(im,5,(214,170,110),.95,2.3); d=ImageDraw.Draw(im)
    for _ in range(46):
        x,y=r.uniform(2,126),r.uniform(82,126); 
        if min(math.hypot(x-a,(y-b)*1.3) for a,b in curve(NODES[5]))<6: continue
        k=.6+(y-80)/40; E(d,x,y,2.3*k,1.05*k,fill=(24,84,70)); E(d,x-.2,y-.2,2*k,.85*k,fill=(70,160,90)); 
        if r.random()<.5:
            for q in (-1,1,0): E(d,x+q*.7*k,y-.9*k,.55*k,.95*k,fill=(250,130,180) if q else (255,200,224))
    tree(d,8,74,24,(214,96,50),4); tree(d,20,70,15,(226,140,60),7); return im
def L7():
    im=grad([(0,(12,16,62)),(.35,(36,60,130)),(.6,(90,130,180)),(1,(90,130,180))]); im=stars(im,90,4); im=sun(im,92,30,9,(196,220,255),1.); d=ImageDraw.Draw(im); [E(d,a,b,q,fill=(206,220,244)) for a,b,q in ((89,27,2),(95,33,1.6),(94,26,1))]; im=clouds(im,20,52,((60,80,150),(170,196,236)),33,.6,.54); im,_=ridge(im,60,12,81,(70,110,150),(34,54,110),3); im=mist(im,56,5,(150,190,226),4,.6); im,H=ridge(im,70,8,84,(60,140,120),(20,62,84),2,tex=.1); a=arr(im); q=((UY-H[None,:]*.6-UX*.08+3*np.sin(UX/14))%2.6<.8)&(UY>H[None,:]); im=bl(im,(120,196,150),q*.4); d=ImageDraw.Draw(im); x=30; E(d,x,69,9.6,2.2,fill=(120,140,190)); dome(d,x,68,8,(236,244,255),1.); RC(d,x-9,67,x+9,69,fill=(200,214,244)); im,_=ground(im,82,4,86,(52,130,106),(16,54,74),2,((90,180,130),(30,100,90))); im=trail(im,6,(176,206,226)); d=ImageDraw.Draw(im)
    for a in ((8,88,38,.25,1),(18,80,26,.3,2),(120,82,34,-.3,3),(110,76,21,-.15,4),(126,118,40,-.2,5)): palm(d,a[0],a[1],a[2],(30,110,96),a[3],a[4])
    r=random.Random(8); l,q=layer(); [E(q,r.uniform(2,126),r.uniform(70,124),.55,fill=(255,250,160,255)) for _ in range(34)]; im=glow(im,l,1.2,1.4); im.alpha_composite(l); return im
def L8():
    im=grad([(0,(96,40,96)),(.25,(220,80,90)),(.46,(255,176,96)),(1,(255,206,130))]); im=sun(im,64,44,8,(255,200,100)); im=clouds(im,12,42,((140,40,90),(255,160,110)),38,.85); 
    for i,(y,s,l,k) in enumerate(((56,91,(226,120,110),(170,80,110)),(63,95,(170,84,96),(110,50,96)),(71,99,(120,90,80),(66,40,80)))): im,_=ridge(im,y,8,s,l,k,3+i); im=mist(im,y+5,3.4,(255,206,160),s,.75)
    d=ImageDraw.Draw(im); pagoda(d,92,64,24); pagoda(d,112,67,14); pagoda(d,76,66,12); pagoda(d,22,62,13); im,_=ground(im,79,4,97,(150,130,70),(74,54,62),2,((190,150,70),(90,110,60))); im=trail(im,7,(255,208,140)); d=ImageDraw.Draw(im); pagoda(d,14,86,17,(250,240,226))
    for x,y,h,s in ((120,88,24,1),(126,118,26,2),(4,120,20,3),(106,80,13,4)): tree(d,x,y,h,(92,110,52),s)
    return im
def L9():
    im=grad([(0,(120,170,180)),(.4,(206,230,214)),(1,(206,230,214))]); im=sun(im,70,24,5,(255,255,220),.6,0)
    for y,s,l,k in ((48,101,(150,196,180),(110,160,166)),(58,104,(96,160,130),(58,112,116)),(68,107,(58,130,90),(24,72,78))): im,_=ridge(im,y,14,s,l,k,4,rough=.45); im=mist(im,y+6,4.5,(226,240,226),s,.85)
    im=fall_(im,30,40,70,1.7,4); im=water(im,71,128,(120,180,160),(26,104,96),70,(230,255,230),11,.35); im=trail(im,8,(206,190,130),.95,2.6); d=ImageDraw.Draw(im); r=random.Random(9); P=curve(NODES[8])
    for _ in range(26):
        x,y=r.uniform(0,128),r.uniform(76,127)
        if min(math.hypot(x-a,(y-b)*1.4) for a,b in P)<8: continue
        boulder(d,x,y,r.uniform(2.6,5.6),r.choice(((90,170,120),(140,160,150),(66,140,104),(170,190,160))),r.randrange(99))
    for x in (3,7,11,116,120,125): 
        h=r.uniform(40,58); LN(d,[(x,100),(x+r.uniform(-3,3),100-h)],1.7,fill=(20,60,50)); LN(d,[(x,100),(x+r.uniform(-1,1),100-h)],1.1,fill=(130,180,80)); [LN(d,[(x-.6,100-k*6),(x+.6,100-k*6)],.5,fill=(60,110,60)) for k in range(int(h/6))]; [PG(d,[(x,100-h+k*5),(x+s*6,100-h+k*5+3),(x+s*2,100-h+k*5+2.4)],fill=(70,150,80)) for k in range(5) for s in (-1,1)]
    return im
def L10():
    im=grad([(0,(130,150,220)),(.25,(246,190,214)),(.42,(255,224,214)),(1,(255,226,216))]); im=sun(im,64,46,7,(255,170,150)); im=clouds(im,12,42,((220,150,196),(255,246,240)),47,.7); im,_=ridge(im,52,5,111,(170,170,214),(136,140,200),3); im=water(im,52,128,(214,190,214),(38,120,150),64,(255,236,226),12,.8); d=ImageDraw.Draw(im); boulder(d,86,56,7,(120,96,110),3); boulder(d,104,59,4,(120,96,110),5); LN(d,[(86,51),(94,56),(103,57)],1,fill=(240,226,190)); torii(d,86,51,5); im=trail(im,9,(250,232,206),.95,2.8); d=ImageDraw.Draw(im); torii(d,24,77,24)
    for x,y in ((24,77),): [E(d,x+s*8.2,y,2.2,.7,fill=(220,244,250)) for s in (-1,1)]
    for x,y,q in ((6,112,7),(120,110,8),(118,72,5),(80,118,5)): boulder(d,x,y,q,(104,98,120),int(x)); 
    for x,y,h in ((4,107,15),(121,104,17),(118,69,11)): LN(d,[(x,y),(x+2,y-h*.5),(x-1,y-h*.8)],1.2,fill=(80,50,50)); [blob(d,x+a,y-h*b,h*.24,(44,110,84),i+3,8,.4) for i,(a,b) in enumerate(((-2,.8),(3,.62),(0,1.)))]
    r=random.Random(3); [E(d,r.uniform(0,128),r.uniform(14,126),.6,.45,fill=(255,180,206)) for _ in range(40)]; return im
def L11():
    im=grad([(0,(30,26,66)),(.3,(90,60,120)),(.48,(240,130,100)),(1,(240,130,100))]); im=clouds(im,6,50,((34,26,64),(150,96,150)),52,1.,.4,2.2); d=ImageDraw.Draw(im); l,q=layer(); r=random.Random(12)
    for x0 in (38,98):
        P=[(x0,18)]; 
        while P[-1][1]<58: P.append((P[-1][0]+r.uniform(-4,4),P[-1][1]+r.uniform(3,6)))
        LN(q,P,.8,fill=(255,250,255,255)); LN(q,[P[3],(P[3][0]+6,P[3][1]+5),(P[3][0]+8,P[3][1]+12)],.5,fill=(230,220,255,255))
    im=glow(im,l,2.4,1.6); im.alpha_composite(l); im,_=ridge(im,60,3,121,(170,70,70),(96,40,80),2,rough=.4); im,_=ground(im,68,3,122,(236,116,62),(150,54,50),2,((214,170,96),(150,110,70))); im=trail(im,10,(255,196,140)); d=ImageDraw.Draw(im); windpump(d,104,74,32); house(d,88,74,11,7,(226,200,170),(170,176,190)); r=random.Random(4)
    for x,y,w in ((14,78,8),(28,75,6),(120,88,9),(8,118,11),(84,120,8)): PG(d,[(x-w,y),(x,y-w*.8),(x+w,y)],fill=(120,70,80)); PG(d,[(x-w,y),(x,y-w*.8),(x+w*.25,y)],fill=(255,240,220)); [E(d,x+r.uniform(-w*.6,w*.5),y-r.uniform(0,w*.3),.45,fill=r.choice(((60,230,200),(255,80,140),(90,120,255),(250,220,80)))) for _ in range(6)]
    x=122; LN(d,[(x,76),(x-1,66),(x-6,58)],1.8,fill=(230,210,200)); LN(d,[(x-1,66),(x+4,56)],1.4,fill=(230,210,200)); blob(d,x-7,56,6,(116,130,90),4,10,.6); blob(d,x+4,53,6,(116,130,90),6,10,.6); return im
def L12():
    im=grad([(0,(90,60,140)),(.25,(226,100,150)),(.45,(255,180,150)),(1,(255,206,160))]); im=sun(im,60,54,8,(255,190,120)); im=clouds(im,12,46,((170,70,140),(255,176,176)),57,.75); im,_=ridge(im,62,3,131,(190,110,130),(140,80,130),3); im,_=ground(im,67,2,132,(214,130,100),(150,76,86),2,((220,170,110),(150,120,80))); d=ImageDraw.Draw(im)
    for x,y,h in ((72,68,18),(48,68,17),(82,70,24),(37,70,25)): baobab(d,x,y,h,(176,100,96))
    im=trail(im,11,(255,200,160)); d=ImageDraw.Draw(im)
    for x,y,h in ((102,80,44),(16,80,46),(122,92,60)): baobab(d,x,y,h,(186,104,92))
    for x,y in ((52,120),(80,118)): E(d,x,y,2.4,1.2,fill=(120,70,70)); LN(d,[(x+2,y-.4),(x+3.4,y-3.4)],.9,fill=(120,70,70)); LN(d,[(x-2,y),(x-4,y-3),(x-3,y-5)],.8,fill=(80,50,60)); [LN(d,[(x+q,y+.6),(x+q,y+3)],.6,fill=(110,60,66)) for q in (-1.4,1.4)]
    return im
def L13():
    im=grad([(0,(40,80,130)),(.35,(130,180,190)),(.5,(220,226,190)),(1,(220,226,190))]); im=clouds(im,10,46,((70,100,140),(236,240,226)),63,.95,.45); im,_=ridge(im,54,10,141,(110,160,140),(60,104,126),3); im,H=ridge(im,68,13,144,(60,170,120),(20,84,84),3); q=nz(4,9,146,4); m=(np.abs(np.sin((q*9+UY*.12)*3))<.24)&(UY>H[None,:]+1); im=bl(im,(130,230,180),m*.45); im=fall_(im,92,56,79,2.4,7); im=water(im,77,84,(120,200,190),(40,140,130),92,seed=5); im,_=ground(im,82,3,148,(196,140,84),(120,72,60),2,((120,180,80),(70,140,80))); im=trail(im,12,(244,204,146)); d=ImageDraw.Draw(im)
    for x,y,h in ((12,84,12),(24,82,8),(122,86,10),(4,120,13)): PG(d,[(x-h*.3,y),(x-h*.2,y-h*.6),(x-h*.04,y-h),(x+h*.1,y-h*.7),(x+h*.3,y)],fill=(96,46,44)); PG(d,[(x-h*.26,y),(x-h*.17,y-h*.6),(x-h*.04,y-h*.94),(x,y)],fill=(206,120,74))
    for x,y,h,s in ((116,80,18,2),(126,118,26,3),(34,78,12,4)): tree(d,x,y,h,(50,140,76),s)
    for x,y,q in ((20,119,5),(96,119,5),(108,117,3.4)): boulder(d,x,y,q,(40,160,110),int(x))
    return im
def L14():
    im=grad([(0,(96,150,210)),(.3,(236,220,180)),(.5,(255,214,120)),(1,(255,214,120))]); im=sun(im,98,42,7,(255,230,130)); im=clouds(im,12,38,((226,190,160),(255,250,226)),68,.6); im,_=ridge(im,56,4,151,(196,150,110),(150,104,104),3); im,_=ridge(im,62,2,153,(214,160,80),(160,104,70),2,shape=15*np.exp(-((np.arange(W)/S-26)/11)**4)+8*np.exp(-((np.arange(W)/S-46)/6)**4)); im,_=ground(im,68,3,155,(244,196,84),(176,112,48),2,((255,226,120),(214,150,60),(140,96,46)),near=1.7); im=trail(im,13,(255,236,170)); d=ImageDraw.Draw(im)
    for x,y,h in ((86,72,16),(112,82,27),(64,70,10),(8,84,20)): acacia(d,x,y,h)
    for x,y,k in ((72,71,1.),(77,71.5,.85)): c=(214,140,60); E(d,x,y-5*k,2.3*k,1.2*k,fill=c); LN(d,[(x+1.8*k,y-5.4*k),(x+3.4*k,y-11*k)],.9*k,fill=c); E(d,x+4*k,y-11*k,.9*k,.6*k,fill=c); [LN(d,[(x+q*k,y-4.5*k),(x+q*k,y)],.6*k,fill=(170,100,50)) for q in (-1.7,-1,1,1.7)]
    return im
def L15():
    im=grad([(0,(8,8,36)),(.35,(26,30,84)),(.55,(90,70,130)),(1,(90,70,130))]); q=nz(3,3,161,5); b=np.exp(-((UY-34+(UX-64)*.42)/10)**2)*np.clip(q*2-.4,0,1); im=bl(im,(150,140,220),b*.62); im=stars(im,240,6,66); im=sun(im,22,26,2.2,(236,244,255),1.,1); im,_=ridge(im,62,3,163,(70,60,110),(36,30,76),2); im,_=ground(im,68,2,165,(120,100,130),(48,40,80),2,((150,130,140),(70,60,90))); im=trail(im,14,(200,190,220)); d=ImageDraw.Draw(im); headframe(d,96,74,34,(150,120,120)); headframe(d,60,69,14,(110,90,110)); E(d,22,79,17,5,fill=(170,150,170)); E(d,22,79.6,15.6,4.3,fill=(20,16,44)); E(d,22,81,12,2.6,fill=(40,90,130)); [LN(d,[(8+i*3,78),(11+i*2.4,81)],.4,fill=(110,96,130)) for i in range(9)]; r=random.Random(5); l,q=layer()
    for _ in range(40): x,y=r.uniform(3,125),r.uniform(86,125); PG(q,[(x-.7,y),(x,y-.8),(x+.7,y),(x,y+.8)],fill=(230,244,255,255))
    im=glow(im,l,1.,1.2); im.alpha_composite(l); d=ImageDraw.Draw(im); [boulder(d,x,y,k,(96,92,130),int(x)) for x,y,k in ((6,118,7),(120,118,8),(118,92,4))]; return im
def L16():
    im=grad([(0,(30,120,220)),(.35,(150,220,244)),(1,(226,246,240))]); im=clouds(im,12,42,((190,220,240),(255,255,255)),72,.9); t=np.arange(W)/S; im,_=ridge(im,60,3,171,(120,170,180),(80,130,170),3,shape=24*np.exp(-((t-30)/9)**4)+14*np.exp(-((t-50)/9)**4)+17*np.exp(-((t-104)/11)**4)); im,_=ridge(im,66,6,174,(70,160,90),(26,96,90),3,shape=30*np.exp(-((t-78)/8.5)**4)); im=water(im,67,96,(120,214,226),(40,176,206),70,seed=14); im,_=ground(im,84,5,176,(120,190,80),(40,116,70),2,((170,220,90),(240,120,150),(255,220,90))); im=trail(im,15,(250,226,170)); d=ImageDraw.Draw(im); boat(d,50,72,3.4); [palm(d,*a) for a in ((10,92,30,(50,140,70),.2,1),(20,88,20,(50,140,70),.3,2),(120,88,28,(50,140,70),-.25,3))]; [tree(d,x,y,h,(40,140,70),s) for x,y,h,s in ((4,120,24,3),(126,118,24,5))]
    x,y=112,58; return im
def L17():
    im=grad([(0,(80,130,210)),(.3,(236,200,170)),(.48,(255,220,150)),(1,(255,220,150))]); im=sun(im,14,36,6,(255,220,130)); im=clouds(im,12,40,((214,160,160),(255,244,220)),77,.75); im,_=ridge(im,54,11,181,(176,170,150),(116,120,150),3); im,_=ridge(im,66,10,184,(130,160,80),(70,100,84),2); d=ImageDraw.Draw(im); r=random.Random(7)
    for y in (66,70,75):
        for k in range(13): x=k*10.5+r.uniform(-2,2); house(d,x,y+r.uniform(-1.5,1.5),r.uniform(7,9.5),r.uniform(5,6.6),r.choice(((255,246,226),(250,226,170),(236,214,214),(214,230,240))),r.choice(((206,96,60),(190,80,56),(220,120,70))),r.choice(((60,90,150),(150,60,50),(60,120,90))))
    im,_=ground(im,79,3,186,(190,176,120),(130,110,96),2,((150,170,80),(110,140,70)),cell=(40,60)); im=trail(im,16,(255,234,186)); d=ImageDraw.Draw(im); church(d,96,72,34); [palm(d,*a) for a in ((122,84,26,(70,130,70),-.15,3),(6,82,20,(70,130,70),.2,6))]; [tree(d,x,y,h,(110,140,60),s) for x,y,h,s in ((126,119,22,3),(4,122,18,5))]; return im
def L18():
    im=grad([(0,(50,30,110)),(.28,(150,80,180)),(.46,(255,160,190)),(1,(255,190,190))]); im=stars(im,30,9,34); im=sun(im,40,52,6,(255,180,190)); im=clouds(im,14,46,((120,60,160),(255,176,210)),82,.8); im,_=ridge(im,58,4,191,(150,100,180),(100,66,150),2); im,_=ground(im,66,3,192,(150,130,130),(84,66,120),2,((200,176,150),(120,110,140))); im=trail(im,17,(240,206,230)); d=ImageDraw.Draw(im); tree(d,100,72,26,(96,96,110),4,(110,80,96)); tree(d,16,72,17,(96,96,110),7); C=(160,80,230)
    for x,y,h,n in ((12,122,17,5),(118,121,20,6),(120,76,12,4),(6,90,11,4),(80,120,9,3)): [crystal(d,x+(k-(n-1)/2)*h*.24,y,h*(1-.14*abs(k-(n-1)/2)*1.3),mix(C,(230,120,255),.25*(k%2)),(k-(n-1)/2)*.22) for k in sorted(range(n),key=lambda q:-abs(q-(n-1)/2))]
    for x,y in ((58,71),(66,72.5)): c=(90,50,70); E(d,x,y-2.4,2,1,fill=c); LN(d,[(x+1.6,y-2.8),(x+2.8,y-4.4),(x+3.8,y-4)],.8,fill=c); [LN(d,[(x+q,y-2),(x+q,y)],.45,fill=c) for q in (-1.5,-1,1,1.5)]
    return im
def L19():
    im=grad([(0,(130,180,190)),(.4,(220,240,220)),(1,(220,240,220))]); t=np.arange(W)/S
    for y,s,l,k,a in ((52,201,(130,190,170),(86,140,150),20),(64,204,(50,160,100),(20,90,90),24),(74,207,(40,150,70),(8,70,62),18)): im,_=ridge(im,y,a,s,l,k,4,peak=1,rough=.5); im=mist(im,y+1,4,(236,250,240),s,.8)
    im=fall_(im,84,36,74,1.8,9); im=fall_(im,20,46,74,1.1,3); im,_=ground(im,80,4,209,(90,180,80),(20,90,60),2,((150,220,90),(230,90,120),(60,150,70)),near=1.5); im=trail(im,18,(226,206,150)); d=ImageDraw.Draw(im); r=random.Random(6)
    for x,y,h,s in ((8,84,24,1),(120,82,26,2),(126,120,30,3),(3,122,26,4),(104,76,14,5)): tree(d,x,y,h,(36,130,64),s)
    for x,y in ((28,120),(100,120),(70,118)): [PG(d,[(x,y),(x+math.cos(a)*7-1,y+math.sin(a)*7),(x+math.cos(a+.25)*5,y+math.sin(a+.25)*5)],fill=(60,170,80) if k%2 else (24,110,64)) for k,a in enumerate(np.linspace(-2.9,-.3,7))]
    house(d,46,74,9,5.5,(250,240,220),(190,90,60)); return im
def L20():
    im=grad([(0,(60,90,180)),(.25,(230,130,130)),(.45,(255,190,100)),(1,(255,200,120))]); im=sun(im,34,44,7,(255,210,110)); im=clouds(im,12,38,((190,90,120),(255,210,160)),87,.7); t=np.arange(W)/S; im,_=ridge(im,58,3,211,(180,110,130),(130,76,120),2,shape=22*np.clip(1-np.abs(t-100)/26,0,1)**1.1,snow=0); im,_=ridge(im,62,2,214,(226,110,70),(150,56,66),2,shape=15*np.exp(-((t-20)/12)**6)+9*np.exp(-((t-40)/8)**6)); im,_=ground(im,68,3,216,(246,170,96),(190,96,66),2,((160,150,80),(206,120,70))); d=ImageDraw.Draw(im); arches(d,48,130,72,13); im=trail(im,19,(255,226,170)); d=ImageDraw.Draw(im)
    for x,y,h in ((10,84,26),(118,90,24),(22,79,15),(125,120,28),(6,121,22)): cactus(d,x,y,h)
    for x,y in ((34,120),(92,120),(64,118)): [PG(d,[(x-.6,y),(x+math.cos(a)*6,y+math.sin(a)*6),(x+.6,y)],fill=(110,170,140) if k%2 else (60,110,110)) for k,a in enumerate(np.linspace(-2.8,-.34,7))]
    return im
def L21():
    im=grad([(0,(6,10,40)),(.4,(18,44,92)),(.55,(50,96,130)),(1,(50,96,130))]); im=stars(im,150,11,58); q=n1(221,3,4)*24; a=arr(im)
    for k,(c,o,h) in enumerate((((60,255,170),30,26),((70,200,255),42,22),((210,110,255),22,18))): b=o+(np.roll(q,k*170)-12)*1.3; r=n1(230+k,30,3); d_=b[None,:]-UY; g=np.where(d_>0,np.exp(-d_/h*(1.6-r[None,:])),np.exp(-(d_/1.6)**2))*(.35+.8*r[None,:]); a=a+np.asarray(c,float)*(g*.52)[...,None]
    im=img(a); im,_=ridge(im,60,5,223,(120,150,190),(50,76,130),3,snow=6); im=water(im,61,86,(40,110,130),(16,50,90),50,(140,255,210),15,.8); d=ImageDraw.Draw(im); berg(d,34,70,13,17,3); berg(d,74,66,8,8,5); berg(d,116,71,11,13,8); im,_=ground(im,82,4,225,(240,248,255),(130,164,214),2,((180,206,240),)); im=trail(im,20,(150,184,226),.75); d=ImageDraw.Draw(im); [pine(d,x,y,h,(40,96,100),(236,246,255)) for x,y,h in ((6,86,24),(16,83,16),(123,88,27),(127,122,30),(3,124,26),(112,83,13))]; return im
def one(i):
    SNAP[0]=None; LIT[0]=(SUN.get(i,30),40); im=globals()[f'L{i+1}'](); im=finish(im,i); im=done(im); from gen_stones import pal
    pal(im.convert('RGBA')).convert('RGB').save(os.environ.get('LANDS','..')+f'/land{i:02d}.png')
if __name__=='__main__':
    I=[int(a)-1 for a in sys.argv[1:]] or list(range(21))
    with Pool(10) as p: p.map(one,I,1)
    open('../../src/nodes.h','w').write('/* GENERATED by assets/art/gen_lands.py: where the ten levels sit in each place */\nstatic const uint8_t NODE[21][10][2] = {\n'+',\n'.join(' { '+', '.join('{ %d, %d }'%p for p in N)+' }' for N in NODES)+' };\n')
