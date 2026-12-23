from kit import *
RUBY,AMB,SAPH,EMER,DIA,AMET=(255,40,74),(255,176,30),(40,104,255),(20,204,104),(190,236,255),(190,64,250); GC=[RUBY,AMB,SAPH,EMER,DIA,AMET]
reg=lambda n,o=0,sx=1,sy=1:[(math.cos(o+i*2*math.pi/n)*sx,math.sin(o+i*2*math.pi/n)*sy) for i in range(n)]
def dens(P,k=2): return [((1-t)*P[i][0]+t*P[(i+1)%len(P)][0],(1-t)*P[i][1]+t*P[(i+1)%len(P)][1]) for i in range(len(P)) for t in np.arange(k)/k]
heartP=[(16*math.sin(t)**3/17,-(13*math.cos(t)-5*math.cos(2*t)-2*math.cos(3*t)-math.cos(4*t))/17) for t in np.linspace(0,2*math.pi,15)[:-1]]
SH=[reg(8,.39),[(-.5,-.98),(.5,-.98),(.92,-.5),(.92,.5),(.5,.98),(-.5,.98),(-.92,.5),(-.92,-.5)],[(0,-1.1),(.42,-.5),(.78,.1),(.74,.55),(.38,.95),(-.38,.95),(-.74,.55),(-.78,.1),(-.42,-.5)],[(-.95,-.68),(-.6,-.95),(.6,-.95),(.95,-.68),(.95,.68),(.6,.95),(-.6,.95),(-.95,.68)],reg(4,-1.57,1.0,1.08),[(-.8,-.62),(.8,-.62),(1.05,-.18),(0,1.05),(-1.05,-.18)]]
def ramp(c,t):
    """t -1..1: deep shadow, colour, light, white"""
    if t<0: return mix(c,mix(c,(24,0,70),.78),-t)
    return mix(c,(255,255,255),t)
def spark(im,x,y,r,c=(255,255,255),k=1.):
    l,d=layer()
    for a,q in ((0,1),(math.pi/2,1),(math.pi/4,.45),(-math.pi/4,.45)):
        for s in (1,-1): PG(d,[(x+s*math.cos(a)*r*q,y+s*math.sin(a)*r*q),(x-math.sin(a)*r*.09,y+math.cos(a)*r*.09),(x+math.sin(a)*r*.09,y-math.cos(a)*r*.09)],fill=c+(255,))
    im=glow(im,l,r*.12,k); im.alpha_composite(l); return im
def gem(im,k,x,y,r,c=None,rim=(12,6,26),sd=0,soft=1.):
    """a cut stone: girdle, main facets, star facets, table; each facet flat, lit from top left, with broken light inside"""
    c=c or GC[k]; P=SH[k]; n=len(P); d=ImageDraw.Draw(im); rnd=random.Random(k*7+sd); at=lambda q,s: (x+q[0]*r*s,y+q[1]*r*s)
    o=max(.75,r*.09); PG(d,[(x+a*(r+o),y+b*(r+o)) for a,b in P],fill=rim); M=[((P[i][0]+P[(i+1)%n][0])/2*.82,(P[i][1]+P[(i+1)%n][1])/2*.82) for i in range(n)]; T=[(a*.5,b*.5-.02) for a,b in P]
    def f(Q,lift):
        cx=sum(q[0] for q in Q)/len(Q); cy=sum(q[1] for q in Q)/len(Q); m=math.hypot(cx,cy)+1e-6; l=-(cx*.5+cy*.86)/m; bounce=.35 if (cx*.5+cy*.86)/m>.75 else 0; t=(l*.62+lift+bounce+rnd.uniform(-.16,.16))*soft; PG(d,[at(q,1) for q in Q],fill=ramp(c,max(-1,min(.92,t))))
    for i in range(n): f([P[i],P[(i+1)%n],M[i]],-.12)
    for i in range(n): f([P[i],M[i],T[i],M[i-1]],.0)
    for i in range(n): f([M[i],T[i],T[(i+1)%n]],.16)
    PG(d,[at(q,1) for q in T],fill=ramp(c,.12)); PG(d,[at(T[i],1) for i in range(n//2+1)] ,fill=ramp(c,.32)); q=[at(t,1) for t in T]; PG(d,[at((T[0][0]*0-.28,-.36),1),at((.1,-.42),1),at((-.06,-.12),1),at((-.4,-.02),1)],fill=ramp(c,.86)); PG(d,[at((.1,.3),1),at((.34,.12),1),at((.26,.36),1)],fill=ramp(c,.5))
def rough(im,k,x,y,r,sd=0):
    """an uncut stone: grey-brown crust with a window of colour"""
    rn=random.Random(sd*13+k); P=[(math.cos(a)*(.86+rn.uniform(-.12,.12)),math.sin(a)*(.84+rn.uniform(-.12,.12))) for a in np.linspace(0,6.28,10)[:-1]]; c=mix((116,100,110),GC[k],.42); n=len(P); d=ImageDraw.Draw(im); PG(d,[(x+a*(r+.9),y+b*(r+.9)) for a,b in P],fill=(16,10,26)); C=(-.1,-.12)
    for i in range(n):
        a,b=P[i],P[(i+1)%n]; m=((a[0]+b[0])/2,(a[1]+b[1])/2); l=-(m[0]*.5+m[1]*.86); PG(d,[(x+q[0]*r,y+q[1]*r) for q in (a,b,(C[0]+b[0]*.35,C[1]+b[1]*.35),(C[0]+a[0]*.35,C[1]+a[1]*.35))],fill=mix(c,(255,250,240),l*.35) if l>0 else mix(c,(20,10,40),-l*.6))
    PG(d,[(x+(C[0]+a*.36)*r,y+(C[1]+b*.36)*r) for a,b in P],fill=mix(GC[k],(255,255,255),.12)); E(d,x-r*.24,y-r*.28,r*.12,fill=(255,255,255))
def cut(im,k,x,y,r):
    """a plain polished stone: smooth, few facets"""
    P=SH[k]; c=mix(GC[k],(40,20,60),.12); d=ImageDraw.Draw(im); n=len(P); PG(d,[(x+a*(r+.8),y+b*(r+.8)) for a,b in P],fill=(12,6,26)); I=[(a*.58,b*.58) for a,b in P]
    for i in range(n): a,b=P[i],P[(i+1)%n]; m=((a[0]+b[0])/2,(a[1]+b[1])/2); l=-(m[0]*.5+m[1]*.86); PG(d,[(x+q[0]*r,y+q[1]*r) for q in (a,b,I[(i+1)%n],I[i])],fill=ramp(c,l*.55))
    PG(d,[(x+a*r,y+b*r) for a,b in I],fill=ramp(c,.12)); E(d,x-r*.26,y-r*.3,r*.13,fill=ramp(c,.8))
def crystal(d,x,y,L,w,a,c,al=255):
    """a six-sided spike growing from x,y"""
    ux,uy=math.cos(a),math.sin(a); vx,vy=-uy,ux
    if vx>0: vx,vy=-vx,-vy
    p=lambda s,t:(x+ux*L*s+vx*w*t,y+uy*L*s+vy*w*t); tip=p(1,.1); sh=.74
    PG(d,[p(0,1.15),p(sh,1.15),(tip[0]+ux*.8,tip[1]+uy*.8),p(sh,-1.15),p(0,-1.15)],fill=mix(c,(10,0,40),.8)+(al,))
    PG(d,[p(0,1),p(sh,1),p(sh-.05,.38),p(0,.38)],fill=ramp(c,.42)+(al,)); PG(d,[p(0,.38),p(sh-.05,.38),p(sh-.05,-.4),p(0,-.4)],fill=ramp(c,.04)+(al,)); PG(d,[p(0,-.4),p(sh-.05,-.4),p(sh,-1),p(0,-1)],fill=ramp(c,-.5)+(al,))
    PG(d,[p(sh,1),tip,p(sh-.05,.38)],fill=ramp(c,.82)+(al,)); PG(d,[p(sh-.05,.38),tip,p(sh-.05,-.4)],fill=ramp(c,.4)+(al,)); PG(d,[p(sh-.05,-.4),tip,p(sh,-1)],fill=ramp(c,-.15)+(al,)); LN(d,[p(.08,.7),p(sh-.1,.7)],w*.16,fill=ramp(c,.9)+(al,))
def cluster(im,rnd,x,y,R,cs,n=7,up=-1.57,spread=1.1,g=.6):
    l,d=layer(); I=sorted([(abs(t),t) for t in np.linspace(-1,1,n)],reverse=True)
    for q,t in I: crystal(d,x+t*R*.5,y,R*(1.05-.5*q)*rnd.uniform(.85,1.1),R*rnd.uniform(.13,.2),up+t*spread*rnd.uniform(.8,1.1),rnd.choice(cs))
    if g: im=glow(im,l,R*.28,g)
    im.alpha_composite(l); return im
def vel(rnd,top,bot): 
    im=grad([(0,top),(1,bot)]); a=np.asarray(im).astype(float).copy(); yy,xx=np.mgrid[0:W,0:W]/S; f=np.sin(xx*.09+np.sin(yy*.05)*2.2)*np.sin(yy*.06+xx*.03)*13; a[...,:3]=np.clip(a[...,:3]*(1+f[...,None]/40),0,255); return Image.fromarray(a.astype(np.uint8),'RGBA')
def beams(im,x,y,n,c,k=.5,w=.05,o=0.,R=170): 
    l,d=layer()
    for i in range(n): a=o+i*2*math.pi/n; q=w*(1 if i%2 else .5); C=c[i%len(c)] if isinstance(c,list) else c; PG(d,[(x,y),(x+math.cos(a-q)*R,y+math.sin(a-q)*R),(x+math.cos(a+q)*R,y+math.sin(a+q)*R)],fill=C+(255,))
    return glow(im,l,1.5,k)
def dust(im,rnd,n,x0=2,x1=126,y0=2,y1=126,cs=((255,250,220),(200,230,255)),k=1.2,q=.8):
    l,d=layer()
    for i in range(n): E(d,rnd.uniform(x0,x1),rnd.uniform(y0,y1),rnd.uniform(.3,q),fill=rnd.choice(cs)+(255,))
    im=glow(im,l,1.3,k); im.alpha_composite(l); return im
def gold(im,P,w):
    d=ImageDraw.Draw(im); LN(d,P,w+1.4,fill=(50,20,30)); LN(d,P,w,fill=(190,120,40)); LN(d,[(a-.2*w,b-.24*w) for a,b in P],w*.5,fill=(255,216,110)); LN(d,[(a-.26*w,b-.3*w) for a,b in P],w*.18,fill=(255,250,210))
def sett(im,x,y,r):
    d=ImageDraw.Draw(im); 
    for a in np.arange(8)*math.pi/4+.39: E(d,x+math.cos(a)*r,y+math.sin(a)*r,r*.24,fill=(50,20,30)); E(d,x+math.cos(a)*r,y+math.sin(a)*r,r*.17,fill=(255,214,110))
    E(d,x,y,r*1.06,fill=(50,20,30)); E(d,x,y,r*.98,fill=(214,146,50)); E(d,x,y-r*.06,r*.9,fill=(255,222,120)); E(d,x,y,r*.8,fill=(60,24,40))
