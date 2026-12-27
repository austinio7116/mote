"""what is on the board besides stones, the icons, the logo, the chart, the launcher icon.  python3 gen_things.py"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); os.chdir(os.path.dirname(os.path.abspath(__file__)))
from gen_lands import *; from gen_stones import pal,ORD
import st; OUT=os.environ.get('THINGS','..'); RT='../../src/route.h' if OUT=='..' else OUT+'/route.h'; C=15; BON='/usr/share/texmf/fonts/opentype/public/tex-gyre/texgyrepagella-bold.otf'
def tile(fn,w=C,h=None):
    """fn(d,im) draws in cell units on a clear w x h tile"""
    h=h or w; im=Image.new('RGBA',(w*S,h*S),(0,0,0,0)); im2=fn(ImageDraw.Draw(im),im) or im; return im2.resize((w,h),Image.LANCZOS)
from scipy.ndimage import gaussian_filter, distance_transform_edt, map_coordinates
def grid(w,q): m=w*q; y,x=np.mgrid[0:m,0:m]; return (x+.5)/q-w/2,(y+.5)/q-w/2
LT=np.array([-.50,-.64,.58])/np.linalg.norm([-.50,-.64,.58])
def out(c,al,w,q,rim=(18,8,30),hr=.9,rk=1.): 
    from trace import picture
    return picture(np.clip(np.asarray(c,float)/255,0,1),al.astype(float),q,rim,hr,rk)
def chunk(w,q,r,seed,n=13,flat_=.62,sq=.97,rough=.10):
    """a lump of rock as a solid with random flat faces: height, normals, and what is inside it"""
    x,y=grid(w,q); rn=np.random.default_rng(seed); P=[]; m=n+8
    for i in range(n): a=(i+rn.uniform(-.28,.28))*TAU/n; e=math.radians(rn.uniform(14,30)); P.append((math.cos(a)*math.cos(e),math.sin(a)*math.cos(e),math.sin(e),r*rn.uniform(.93,1.01)*math.cos(e)*(sq if abs(math.sin(a))>.7 else 1)+r*.10*math.sin(e)))
    for i in range(6): a=(i+rn.uniform(-.3,.3))*TAU/6+.4; e=math.radians(rn.uniform(46,66)); P.append((math.cos(a)*math.cos(e),math.sin(a)*math.cos(e),math.sin(e),r*rn.uniform(.74,.82)))
    P.append((rn.uniform(-.10,.02),rn.uniform(-.12,.0),.99,r*flat_)); P=np.array(P); P[:,:3]/=np.linalg.norm(P[:,:3],axis=1,keepdims=True); Z=(P[:,3]-x[...,None]*P[:,0]-y[...,None]*P[:,1])/P[:,2]; k=Z.argmin(-1); z=Z.min(-1); N=P[k][...,:3]; return x,y,z,N,z>0,k
def grain(n,seed,c=9): r=np.random.default_rng(seed); g=r.random((c*2+2,c*2+2)); return np.asarray(Image.fromarray((g*255).astype(np.uint8)).resize((n,n),Image.BICUBIC),float)/255
def stonelit(c,N,z,x,y,r,seed,sp=.22):
    l=np.clip(N@LT,0,1); g=grain(z.shape[0],seed); t=np.clip(.10+l*.92+(g-.5)*sp,0,1); run=[(0,mix(c,(20,8,46),.80)),(.34,mix(c,(40,16,60),.42)),(.62,c),(.86,mix(c,(255,244,220),.42)),(1,mix(c,(255,252,240),.80))]; o=cr(run,t); far=np.clip((x*.5+y*.8)/r-.45,0,1); return o+np.array([50,60,110.])*far[...,None]*.5
def crack(z,x,y,P,w): 
    d=np.full(x.shape,9.)
    for (x0,y0),(x1,y1) in zip(P,P[1:]): dx,dy=x1-x0,y1-y0; t=np.clip(((x-x0)*dx+(y-y0)*dy)/(dx*dx+dy*dy),0,1); d=np.minimum(d,np.hypot(x-x0-t*dx,y-y0-t*dy))
    return np.clip((w-d)/.35,0,1)
def rock_(s,hp,w=15,q=14):
    c=ROCKS[s]; x,y,z,N,in_,k=chunk(w,q,6.75,s*17+4); o=stonelit(c,N,z,x,y,6.7,s+3)
    if hp==3:      # the hardest: banded with bright ore
        b=np.exp(-((x*.45+y*.9+1.2+np.sin(x*.9)*.5)/.55)**2)+np.exp(-((x*.45+y*.9-3.0+np.sin(x*.8+1)*.5)/.42)**2); o=lerp(o,mix(c,(255,250,224),.78),np.clip(b,0,1)*.9)
    if hp==1:
        for P,ww in (([(-1.2,-6.6),(-1.8,-2.6),(.6,-.4),(-.8,2.4),(.4,6.4)],.62),([(.6,-.4),(5.8,-1.6)],.50),([(-1.8,-2.6),(-6.2,-.8)],.46),([(-.8,2.4),(-4.6,4.6)],.40)): e=crack(z,x+.5,y+.5,P,ww); o=lerp(o,mix(c,(255,250,230),.55),e*.6); e=crack(z,x,y,P,ww); o=lerp(o,mix(c,(12,2,28),.88),e)
    return out(o,in_,w,q,mix(c,(12,4,28),.86))
ROCKS=[(170,150,136),(214,112,74),(116,122,164),(118,164,126)]
def slab(w,q,e=.55,rd=2.2): x,y=grid(w,q); h=w/2-e; qx,qy=np.abs(x)-h+rd,np.abs(y)-h+rd; d=np.hypot(np.maximum(qx,0),np.maximum(qy,0))+np.minimum(np.maximum(qx,qy),0)-rd; return x,y,-d
def tilelit(x,y,d,bev=1.7):
    m=(d>0); h=np.clip(d/bev,0,1); h=np.sqrt(np.clip(1-(1-h)**2,0,1))*bev; gy,gx=np.gradient(h); q=1/(x[0,1]-x[0,0]); N=np.stack([-gx*q,-gy*q,np.ones_like(h)],-1); N/=np.linalg.norm(N,axis=-1,keepdims=True); return m,np.clip(N@LT,0,1),N
def clay_(two,c,w=15,q=14):
    x,y,d=slab(w,q); m,l,N=tilelit(x,y,d); g=grain(w*q,41+two,4); g2=grain(w*q,51+two,12); wv=np.sin((y+x*.22)*1.9+g*7); t=np.clip(l*.80+.05+wv*.05+(g2-.5)*.16-.13*two,0,1); o=cr([(0,mix(c,(30,6,44),.8)),(.45,mix(c,(50,16,50),.36)),(.68,c),(1,mix(c,(255,240,206),.62))],t)
    if two: P=[(-6,-2),(-2.4,-1),(-.6,2.6),(3,2),(6.4,4.2)]; e=crack(x,x,y,P,.5); o=lerp(o,mix(c,(20,4,30),.8),e); P=[(-2.4,-1),(-.8,-6)]; o=lerp(o,mix(c,(20,4,30),.8),crack(x,x,y,P,.42)); P=[(3,2),(4.6,-3)]; o=lerp(o,mix(c,(20,4,30),.8),crack(x,x,y,P,.36))
    return out(o,m,w,q,mix(c,(16,4,32),.85),.4,.8)
def roots(d,im,n):
    c=(150,96,52); 
    for P in ([(0,3.4),(4,5.0),(8.4,2.8),(15,5.4)],[(2.4,15),(4.0,10),(2.6,6),(5.0,0)],[(15,11.6),(10,10.2),(6,12.4),(0,10.8)])[:3 if n>1 else 2]+(([(11.4,0),(10.2,5),(12.4,9),(11,15)],) if n>1 else ()):
        Q=[P[0]]+P+[P[-1]]; o=[]
        for i in range(1,len(Q)-2):
            for t in np.linspace(0,1,8): p0,p1,p2,p3=[np.array(q) for q in Q[i-1:i+3]]; o.append(tuple(.5*((2*p1)+(-p0+p2)*t+(2*p0-5*p1+4*p2-p3)*t*t+(-p0+3*p1-3*p2+p3)*t**3)))
        LN(d,[(a+.3,b+.7) for a,b in o],2.5,fill=(30,10,30)); LN(d,o,2.2,fill=(74,38,34)); LN(d,o,1.5,fill=c); LN(d,[(a-.2,b-.40) for a,b in o],.6,fill=(238,190,112)); 
        for j in (len(o)//3,len(o)*2//3): x,y=o[j]; PG(d,[(x-.4,y+.2),(x+.6,y-2.4),(x+2.8,y-2.2),(x+2.0,y-.2)],fill=(20,70,44)); PG(d,[(x,y-.1),(x+.9,y-2.1),(x+2.4,y-1.9),(x+1.7,y-.5)],fill=(96,200,84)); LN(d,[(x+.4,y-.4),(x+2,y-1.7)],.35,fill=(206,250,140))
def ice_(n,w=15,q=14):
    x,y,d=slab(w,q,.2,1.4); g=grain(w*q,61+n,6); g2=grain(w*q,65+n,3); wid=1.3+g*1.8+n*.7; edge_=np.clip((wid-d)*2,0,1); sh=np.clip(1-np.abs(x+y+2.6-(g2-.5)*4)/.75,0,1); s2=np.clip(1-np.abs(x+y-1.0-(g2-.5)*4)/.36,0,1)*(n>1); cr_=np.zeros_like(x)
    if n>1:
        for P in ([(-7,-1),(-2,-2),(1,1.6),(7,.4)],[(-2,-2),(-.6,-7)],[(1,1.6),(-.6,7)]): cr_=np.maximum(cr_,crack(x,x,y,P,.42))
    a=(d>0)*np.clip(edge_+sh+s2+cr_,0,1); t=np.clip(.30+.55*np.clip((-x-y)/14+.5,0,1)+(g-.5)*.8+sh*.6+cr_*.5,0,1); o=cr([(0,(74,140,214)),(.4,(142,214,246)),(.75,(222,248,255)),(1,(255,255,255))],t); return out(o,a>.45,w,q,(90,150,220),.01,.0)
def geode_(hp,w=15,q=14):
    c=(150,132,160); x,y,z,N,in_,k=chunk(w,q,6.75,77); o=stonelit(c,N,z,x,y,6.7,9)
    if hp<3:
        R=4.9 if hp==1 else 3.1; a=np.arctan2(y,x); r=np.hypot(x,y)*(1+.08*np.sin(a*5+1)+.05*np.sin(a*3)); o=lerp(o,(250,226,206),np.clip((R+.75-r)*3,0,1)); o=lerp(o,(120,60,170),np.clip((R+.1-r)*4,0,1)); i=np.floor((a/TAU+1)*11); f=(a/TAU+1)*11-i; h=np.sin(i*7.3)*.5+.5; t=np.clip(.25+.75*np.where(f<.5,.85,.25)*(.5+.5*h)+.25*np.clip(r/R,0,1),0,1); pt=np.clip((r-R*(.28+.22*h)-np.abs(f-.5)*1.1)*4,0,1)*(r<R); o=lerp(o,(34,6,66),np.clip((R-r)*4,0,1)*(1-pt)); C=cr([(0,(84,20,150)),(.45,(170,70,240)),(.8,(226,160,255)),(1,(255,246,255))],t); o=lerp(o,C,pt); o=lerp(o,(255,255,255),np.clip(1-np.hypot(x+R*.45,y+R*.5)/.6,0,1))
    else: e=np.maximum(crack(z,x,y,[(-3,-3.4),(.4,-1),(-.4,3)],.45),crack(z,x,y,[(.4,-1),(4,-2)],.36)); o=lerp(o,(50,20,70),e); o=lerp(o,(206,130,255),crack(z,x,y,[(.4,-1),(-.1,1.2)],.2))
    return out(o,in_,w,q,(40,20,54))
def clam_(op,w=15,q=14):
    x,y=grid(w,q); o=np.zeros(x.shape+(3,)); al=np.zeros(x.shape,bool); hy=2.0-(1.2 if op else 0)
    def shell(cx,cy,rx,ry,up,c):
        u=(x-cx)/rx; v=(y-cy)/ry*(-1 if up else 1); a=np.arctan2(v+.12,u); r=np.hypot(u,v); sc=1+.05*np.cos(a*9); m=(r<sc)&(v>-.06); h=np.sqrt(np.clip(1-(r/sc)**2,0,1)); rib=.5+.5*np.cos(a*18); l=np.clip(.30+.55*h*(1 if up else .62)+(-u*.24+(v if up else -v)*.30)+(rib-.5)*.26*np.clip(r*1.5,0,1),0,1); return m,cr([(0,mix(c,(70,8,70),.8)),(.4,mix(c,(120,30,90),.42)),(.7,c),(1,(255,246,244))],l)
    m,k=shell(0,2.2+op*.3,6.9,4.6,0,(240,150,176)); o[m]=k[m]; al|=m
    if op: m=(np.hypot(x/6.0,(y-1.9)/2.0)<1); o[m]=np.array([96,16,66]); al|=m; m=np.hypot(x/5.4,(y-2.5)/1.3)<1; o[m]=np.array([255,206,216.]); r=np.hypot(x,y-1.0); m=r<2.55; t=np.clip(1.05-np.hypot(x+.8,y-.2)/3.6,0,1); o[m]=cr([(0,(150,120,170)),(.5,(236,226,240)),(1,(255,255,255))],t)[m]
    m,k=shell(0,hy-(2.0 if op else -.6),6.9,5.0 if op else 7.0,1,(255,170,190)); o[m]=k[m]; al|=m; return out(o,al,w,q,(70,16,54))
def sand_(v,lava=0,w=15,q=14):
    x,y,d=slab(w,q,.35,2.0); m,l,N=tilelit(x,y,d,1.5); g=grain(w*q,71+v+lava*5,3); g2=grain(w*q,81+v,15); s=np.sin(y*1.55+np.sin(x*.50+v*1.7+.6)*1.5+(g-.5)*2.4); ridge_=np.clip(s,0,1)**.8-np.clip(-s,0,1)*.8
    if not lava: t=np.clip(.42+ridge_*.26+(l-.58)*.75+(g2-.5)*.18,0,1); o=cr([(0,(122,62,44)),(.35,(206,136,66)),(.65,(250,204,110)),(1,(255,248,206))],t); rim=(70,30,30)
    else: t=np.clip(.40+(-ridge_)*.5+(g-.5)*.5,0,1); o=cr([(0,(38,10,26)),(.42,(96,22,26)),(.60,(244,84,16)),(.82,(255,190,50)),(1,(255,250,190))],t); o=o*(.7+.5*l)[...,None]; rim=(30,6,20)
    return out(o,m,w,q,rim,.3,.7)
def boulder_(w=15,q=14):
    x,y,z,N,in_,k=chunk(w,q,6.75,12); o=stonelit((158,112,78),N,z,x,y,6.7,5); a=np.arctan2(y,x); r=np.hypot(x-.2,y-.1); R=4.5+.35*np.sin(a*4+1); h=np.sqrt(np.clip(1-(r/R)**2,0,1)); l=np.clip(.22+.55*h-(x*.5+y*.8)/R*.30+(grain(w*q,22,4)-.5)*.35,0,1); C=cr([(0,(0,56,50)),(.4,(24,146,92)),(.7,(112,226,150)),(1,(236,255,232))],l); o=lerp(o,(250,224,180),np.clip((R+.65-r)*3,0,1)); o=lerp(o,C,np.clip((R-r)*4,0,1)); o=lerp(o,(255,255,255),np.clip(1.3-np.hypot((x+1.5)/1.1,(y+1.8)/.7),0,1)); return out(o,in_,w,q,(44,18,30))
def great(k,skin,w=30,q=10):
    """the great stone's rock: more of it falls away with every blow, and light comes through the cracks"""
    c=ROCKS[skin]; x,y,z,N,in_,f=chunk(w,q,13.9,33+skin,15,.50); o=stonelit(c,N,z,x,y,13.8,3+skin,.26); a=np.arctan2(y,x); R=[4.6,6.8,8.8,10.8][k]; r=np.hypot(x,y); rn=np.random.default_rng(50+k); J=rn.uniform(.86,1.10,15); i=np.floor((a/TAU+1)*15); t=(a/TAU+1)*15-i; e=J[(i%15).astype(int)]*(1-t)+J[((i+1)%15).astype(int)]*t; r=r/e; hole=r<R; o=lerp(o,mix(c,(24,4,44),.72),np.clip((R+1.9-r)*2,0,1)); o=lerp(o,(255,196,86),np.clip((R+1.5-r)*2,0,1)); o=lerp(o,(255,250,206),np.clip((R+.8-r)*3,0,1)); rn=random.Random(8)
    for j in range(2+k*2):
        b=j*TAU/(2+k*2)+rn.uniform(-.3,.3); P=[(math.cos(b)*(R+.5),math.sin(b)*(R+.5)),(math.cos(b+.16)*(R+13)/2,math.sin(b+.16)*(R+13)/2),(math.cos(b)*13.4,math.sin(b)*13.4)]; o=lerp(o,mix(c,(12,0,26),.85),crack(z,x,y,P,.85)); o=lerp(o,(255,196,96),crack(z,x,y,P[:2],.36))
    im=out(o,in_&~hole,w,q,(20,6,30),.8); a_=np.asarray(im).copy(); h=np.asarray(Image.fromarray((hole*255).astype(np.uint8)).resize((w,w),Image.BOX)); a_[h>128]=0; return Image.fromarray(a_)
def icon_(k):
    def f(d,im):
        if k==0: LN(d,[(4,12.6),(9.6,5.6)],2.6,fill=R0); LN(d,[(4,12.6),(9.6,5.6)],1.6,fill=(190,120,64)); PG(d,[(5.2,3.8),(9,1),(13.8,6),(10.8,9.2)],fill=R0); PG(d,[(6.2,3.9),(9,1.9),(12.8,6),(10.7,8.1)],fill=(190,200,220)); PG(d,[(6.2,3.9),(9,1.9),(10.4,3.4),(7.8,5.6)],fill=(250,252,255))
        if k==1: E(d,7.5,7.8,5.8,fill=R0); [d.arc((3*S,3.3*S,12*S,12.3*S),a,a+130,fill=(120,230,255),width=int(1.8*S)) for a in (10,190)]; PG(d,[(12.9,9.6),(8.8,9.4),(11.6,6.2)],fill=(220,250,255)); PG(d,[(2.1,6),(6.2,6.2),(3.4,9.4)],fill=(220,250,255))
        if k==2: PG(d,[(4,5),(11,5),(12.4,12.6),(2.6,12.6)],fill=R0); PG(d,[(4.8,5.8),(10.2,5.8),(11.4,11.8),(3.6,11.8)],fill=(255,196,80)); PG(d,[(5.6,6.6),(7.4,6.6),(6.6,11),(4.6,11)],fill=(255,250,220)); d.arc((4.6*S,.8*S,10.4*S,7.4*S),180,360,fill=(200,150,80),width=int(1.1*S))
        if k==3: P=[(7.5+math.cos(-math.pi/2+i*TAU/10)*(6.6 if i%2==0 else 2.9),7.9+math.sin(-math.pi/2+i*TAU/10)*(6.6 if i%2==0 else 2.9)) for i in range(10)]; PG(d,[(7.5+(a-7.5)*1.16,7.9+(b-7.9)*1.16) for a,b in P],fill=(70,30,20)); PG(d,P,fill=(255,196,60)); PG(d,[P[0],P[1],(7.5,7.9),P[9]],fill=(255,244,170)); PG(d,[P[8],P[9],(7.5,7.9)],fill=(255,244,170))
        if k==4: P=[(7.5+math.cos(-math.pi/2+i*TAU/10)*(6.2 if i%2==0 else 2.8),7.9+math.sin(-math.pi/2+i*TAU/10)*(6.2 if i%2==0 else 2.8)) for i in range(10)]; PG(d,P,fill=(20,12,34)); PG(d,[(7.5+(a-7.5)*.76,7.9+(b-7.9)*.76) for a,b in P],fill=(74,62,100))
        if k==5: RC(d,3.4,6.4,11.6,13,fill=R0); RC(d,4.2,7.2,10.8,12.2,fill=(196,160,90)); d.arc((4.6*S,1.6*S,10.4*S,10*S),180,360,fill=(220,226,240),width=int(1.4*S)); E(d,7.5,9.3,1.1,fill=R0)
    return tile(f)
def relief(m,q,bev,run,line=.52):
    """letters standing up from the page in gold: m the mask at q times size"""
    d=distance_transform_edt(m>.5)/q; h=np.clip(d/bev,0,1); h=gaussian_filter(np.sqrt(np.clip(1-(1-h)**2,0,1))*bev,q*.10); gy,gx=np.gradient(h); N=np.stack([-gx*q,-gy*q,np.full_like(h,.62)],-1); N/=np.linalg.norm(N,axis=-1,keepdims=True); l=np.clip(N@LT,0,1); return cr(run,np.clip(l*.95+.02,0,1))
GOLD=[(0,(110,36,10)),(.28,(196,102,20)),(.52,(250,184,52)),(.74,(255,232,130)),(1,(255,255,240))]
def logo_():
    q=12; im=Image.new('RGBA',(120*q,40*q),(0,0,0,0)); m=Image.new('L',im.size,0); d=ImageDraw.Draw(m); d.text((60*q,7.2*q),'THE',font=ImageFont.truetype(BON,int(12.5*q)),fill=255,anchor='mm',stroke_width=int(q*.25)); d.text((60*q,25.4*q),'GEM ROAD',font=ImageFont.truetype(BON,int(20.6*q)),fill=255,anchor='mm',stroke_width=int(q*.45)); M=np.asarray(m)/255.; c=relief(M,q,1.5,GOLD)
    y=np.mgrid[0:im.height,0:im.width][0]/q; v=np.where(y>14,(y-17)/16,(y-3)/9); c=c*(1.10-.26*np.clip(v,0,1))[...,None]; g=lambda k: np.asarray(m.filter(ImageFilter.MaxFilter(2*int(k*q)+1)),float)/255; o1=g(.55); o2=np.maximum(g(1.15),np.roll(g(1.0),int(1.3*q),0)); A=np.maximum(o2,o1); C=np.zeros(M.shape+(3,))+np.array([40,8,44.]); C=lerp(C,(150,52,24),np.clip(o1-np.roll(o1,-int(.2*q),0)*0,0,1)); C=lerp(C,c,M); return Image.fromarray(np.dstack([C,A*255]).clip(0,255).astype(np.uint8),'RGBA').resize((120,40),Image.LANCZOS)
def launcher():
    im=Image.open('../land06.png').convert('RGB'); w=Image.open('../world.png').convert('RGB').crop((500,60,620,180)).resize((480,480),0).convert('RGBA'); w=img(arr(w)*.62+np.array([10,6,40])); n=480; k=n/60; d=ImageDraw.Draw(w); Q=[(6,50),(16,42),(28,46),(40,50),(54,44)]
    for i,(x,y) in enumerate(curve(Q,8)): i%3<2 and d.ellipse(((x-1)*k,(y-1)*k,(x+1)*k,(y+1)*k),fill=(255,236,170))
    from tiny import any_
    def g(n_,x,y,r,ph=0): z=any_(n_,int(r*2.4)*8,r*8,ph,2,hr=5.); w.alpha_composite(z,(int(x*k-z.width/2),int(y*k-z.height/2)))
    l=Image.new('RGBA',w.size,(0,0,0,0)); q=ImageDraw.Draw(l); q.ellipse((8*k,2*k,52*k,46*k),fill=(255,230,150,255)); w2=add(w,l.filter(ImageFilter.GaussianBlur(5*k)),.75); w.paste(w2)
    g('Ruby',15,33,10,.1); g('Emerald',45,33,10.5,.1); g('Diamond',30,21,17); g("Tiger's eye",30,46,10,.1); g('Moonstone',10,49,6.5); g('Amethyst',50,49,7)
    for x,y,r in ((23,12,8),(48,27,5)): d=ImageDraw.Draw(w); [d.polygon([((x+math.cos(a)*r)*k,(y+math.sin(a)*r)*k),((x-math.sin(a)*.7)*k,(y+math.cos(a)*.7)*k),((x+math.sin(a)*.7)*k,(y-math.cos(a)*.7)*k)],fill=(255,255,255)) for a in (0,1.571,3.1416,4.712)]
    return w.convert('RGB').resize((60,60),Image.LANCZOS)
if __name__=='__main__':
    T=[rock_(s,h) for s in range(4) for h in (1,2,3)]                              # 0-11: four rocks, three strengths
    T+=[clay_(t,c) for c in ((222,130,84),(120,160,132)) for t in (0,1)]                       # 12-15 clay, deep clay; silt
    T+=[tile(lambda d,im,n=n: roots(d,im,n)) for n in (1,2)]+[ice_(n) for n in (1,2)]             # 16-19
    T+=[geode_(h) for h in (1,2,3)]+[clam_(o) for o in (0,1)]          # 20-24
    T+=[sand_(v) for v in (0,1)]+[sand_(v,1) for v in (0,1)]+[boulder_()]+[icon_(k) for k in range(6)]      # 25-28 sand, embers; 29 boulder; 30-35 hammer swap lamp star nostar lock
    A=Image.new('RGBA',(C*6,C*6)); [A.paste(t,(i%6*C,i//6*C)) for i,t in enumerate(T)]; pal(A).save(OUT+'/things.png'); G=Image.new('RGBA',(120,120)); [G.paste(great(k,s),(30*k,30*s)) for k in range(4) for s in range(4)]; pal(G).save(OUT+'/great.png'); pal(logo_()).save(OUT+'/logo.png')
    if OUT=='..' and 'world' not in sys.argv: launcher().save('../../icon.png'); sys.exit()      # the chart takes a while and seldom changes:  gen_things.py world
    import road; road.base.shape; w=Image.fromarray(road.base); w.save(OUT+'/world.png'); open(RT,'w').write('/* GENERATED by assets/art/gen_things.py from road.py: where every stop is on the chart, and the way between them */\nstatic const int16_t STOPXY[21][2] = { '+', '.join('{ %d, %d }'%(round(x),round(y)) for x,y in road.XY)+' };\n')
    leg=[]; at=[0]
    for L in road.LEGS: P=[L[j] for j in range(0,len(L),2)]; leg+=P; at.append(len(leg))
    open(RT,'a').write('static const uint16_t LEGAT[21] = { '+', '.join(map(str,at))+' };\nstatic const int16_t LEG[%d][2] = { '%len(leg)+', '.join('{ %d, %d }'%(round(x),round(y)) for x,y in leg)+' };\n')
    s=Image.fromarray(road.base).resize((128,59),Image.LANCZOS).filter(ImageFilter.UnsharpMask(.7,120,0)); pal(s.convert('RGBA')).convert('RGB').save(OUT+'/mapsmall.png'); launcher().save((OUT if OUT!='..' else '../..')+'/icon.png')
