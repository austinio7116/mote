from gk import *
PH=0.      # 0..1: how far round the light has turned. Everything that catches light in a stone moves with it
TAU=2*math.pi
def wob(k=1.,o=0.): return k*math.sin(TAU*(PH+o))
def circ_poly(f,n=240): 
    t=np.linspace(-math.pi,math.pi,n); return t,np.array([f(a) for a in t])
def polyR(P):
    """radius of a star-shaped outline in every direction"""
    def f(a):
        c,s=math.cos(a),math.sin(a); best=0
        for i in range(len(P)):
            (x0,y0),(x1,y1)=P[i],P[(i+1)%len(P)]; dx,dy=x1-x0,y1-y0; den=c*dy-s*dx
            if abs(den)<1e-9: continue
            r=(x0*dy-y0*dx)/den; q=(x0*s-y0*c)/den
            if r>0 and -1e-6<=q<=1+1e-6: best=max(best,r)
        return best
    return circ_poly(f,360)
sup=lambda a,b,p: circ_poly(lambda t:(abs(math.cos(t)/a)**p+abs(math.sin(t)/b)**p)**(-1/p))
def dome(P,k=2):
    for _ in range(k): P=[q for i in range(len(P)) for q in ((.75*P[i][0]+.25*P[(i+1)%len(P)][0],.75*P[i][1]+.25*P[(i+1)%len(P)][1]),(.25*P[i][0]+.75*P[(i+1)%len(P)][0],.25*P[i][1]+.75*P[(i+1)%len(P)][1]))]
    return P
SHP=dict(round=sup(1,1,2),oval=sup(.82,1.02,2),wide=sup(1.05,.78,2.1),cushion=sup(.96,.96,3.4),step=polyR([(-.5,-1),(.5,-1),(.82,-.68),(.82,.68),(.5,1),(-.5,1),(-.82,.68),(-.82,-.68)]),square=polyR([(-.62,-.92),(.62,-.92),(.92,-.62),(.92,.62),(.62,.92),(-.62,.92),(-.92,.62),(-.92,-.62)]),pear=polyR([(0,-1.12)]+dome([(.12,-.9),(.5,-.35),(.86,.2),(.8,.8),(.3,1.06),(-.3,1.06),(-.8,.8),(-.86,.2),(-.5,-.35),(-.12,-.9)],2)),
 marq=polyR([(math.sin(t)*.66*(abs(math.sin(t))**.25),-math.cos(t)*1.12) for t in np.linspace(0,2*math.pi,41)[:-1]]),tri=polyR(dome([(-.95,-.72),(.95,-.72),(1.0,-.5),(.12,1.0),(-.12,1.0),(-1.0,-.5)],2)),heart=polyR(heartP),hex=polyR(reg(6,0,1.02,1.02)),free=polyR(dome([(-.6,-.95),(.35,-.9),(.98,-.35),(.85,.5),(.3,.95),(-.55,.82),(-1.,.25),(-.95,-.45)],2)),slab=polyR(dome([(-.95,-.55),(-.3,-.86),(.6,-.8),(1.0,-.2),(.86,.55),(.1,.84),(-.75,.72),(-1.02,.1)],1)))
def noise(n,cells,seed,octv=3,stretch=(1,1)):
    r=np.random.default_rng(seed); o=np.zeros((n,n)); a=1; s=0
    for k in range(octv): g=r.random((max(2,int(cells*2**k*stretch[1])+2),max(2,int(cells*2**k*stretch[0])+2))); o+=a*np.asarray(Image.fromarray((g*255).astype(np.uint8)).resize((n,n),Image.BICUBIC),float)/255; s+=a; a*=.5
    return o/s
def cr(stops,t):
    t=np.clip(t,0,1); x=[s[0] for s in stops]; return np.stack([np.interp(t,x,[s[1][c] for s in stops]) for c in range(3)],-1)
hsh=lambda *a: (np.sin(sum(np.asarray(v,float)*k for v,k in zip(a,(12.9898,78.233,37.719,4.581)))+1.3)*43758.5453)%1
def field(r,shape):
    n=int(r*S*2.6)|1; yy,xx=np.mgrid[0:n,0:n]; u=(xx-n/2+.5)/(r*S); v=(yy-n/2+.5)/(r*S); th=np.arctan2(v,u); T,Rr=SHP[shape]; rr=np.hypot(u,v); return n,u,v,th,rr/np.interp(th,T,Rr)
def fin(n,col,rho,r,rim=(14,8,22),hole=0,o=.8):
    m=np.clip((1-rho)*r*S*.9+.5,0,1)
    if hole: m=m*np.clip((rho-hole)*r*S+.5,0,1)
    M=Image.fromarray((m*255).astype(np.uint8)); g=M.filter(ImageFilter.MaxFilter(2*int(max(S*o,r*S*.05))+1)); b=Image.new('RGBA',(n,n),rim+(0,)); b.putalpha(g); b.alpha_composite(Image.fromarray(np.dstack([np.clip(col,0,255),m*255]).astype(np.uint8),'RGBA')); return b
def light(n,rho,r,flat=2.4,k=.8):
    H=k*np.clip(1-np.clip(rho,0,1)**flat,0,1)**.55*r*S; gy,gx=np.gradient(H); L=np.array([-.42+wob(.34),-.62+wob(.2,.25)-.2,.66]); nz=1/np.sqrt(gx**2+gy**2+1); return np.clip((-gx*L[0]-gy*L[1]+L[2])*nz,0,1.2),nz
def cab(r,shape,tex,flat=2.4,trans=.35,gloss=1.,hole=0,rim=(14,8,22)):
    """a polished dome: tex(u,v,rho,n)->rgb, then shade, glow through the far side, window highlight"""
    n,u,v,th,rho=field(r,shape); c=tex(u,v,rho,n); q=rho if not hole else np.abs(rho-(1+hole)/2)/((1-hole)/2); d,nz=light(n,q,r*(1 if not hole else .45),flat); c=c*(.42+.72*d)[...,None]; far=np.clip((u*.5+v*.8)*np.clip(rho,0,1),0,1)*np.clip(1.12-rho,0,1)*2.2; c=c+c*far[...,None]*trans*1.6
    if hole: hl=np.exp(-((rho-(1+hole)/2+.05)/.09)**2)*np.exp(-((np.abs(np.arctan2(np.sin(th+2.15),np.cos(th+2.15))))/.55)**2)
    else: uu=u-wob(.16); vv=v+wob(.06); hl=np.clip(1.15-(((uu+.34)*.9+(vv+.44)*.5)**2/.035+((vv+.44)*.9-(uu+.34)*.5)**2/.012),0,1); hl=np.maximum(hl,.5*np.exp(-((u-.42)**2+(v-.55)**2)/.012)*trans)
    return fin(n,c+(255-c)*(hl*gloss)[...,None]*.92,rho,r,rim,hole)
def facet_(r,shape,stops,n_=8,fire=0,seed=1,inc=0,tableR=.56,tint=None):
    """a cut stone seen from above: table, star, kite and girdle facets, and the pavilion flashing through the table"""
    n,u,v,th,rho=field(r,shape); a=th/(2*math.pi)*n_+n_*2+.5; i=np.floor(a); f=a-i; t=np.abs(f-.5)*2; half=(f<.5)*1.; rt=tableR*math.cos(math.pi/n_)/np.cos((f-.5)*2*math.pi/n_); j=np.round(a)%n_; ii=i%n_
    star=rho<rt+.17*(1-t); gird=rho>.75+.25*t; az=np.where(star,(ii)*2*math.pi/n_,np.where(gird,(ii+(.22-half*.44))*2*math.pi/n_,(j-.5)*2*math.pi/n_)); h=np.where(star,hsh(ii,1,seed),np.where(gird,hsh(ii,2+half,seed),hsh(j,5,seed))); l=-(np.cos(az+wob(.75))*.5+np.sin(az+wob(.75))*.84); val=.46+.30*l+.30*(h-.5)+.13*np.sin(TAU*(h*7+PH))*(1 if PH else 0)+np.where(gird,-.10,0)
    tab=rho<rt; b=np.floor(th/(2*math.pi)*n_*2+n_*4); ring=np.where(rho<.17,0,np.where(rho<.17+.2*(1-t*.6),1,2)); hp=hsh(b%(2*n_),ring,seed+3); hp=np.where(PH>0,np.clip(hp+.42*(np.sin(TAU*(hp*5+PH))-np.sin(TAU*hp*5)),0,1),hp); az2=(b%(2*n_)+.5)*math.pi/n_; pv=.52+.24*(np.cos(az2)*.5+np.sin(az2)*.84)+.52*(hp-.5)+np.where((b+ring)%2==0,.12,-.12); val=np.where(tab,pv,val); c=cr(stops,val)
    if fire: 
        F=np.array([(255,120,120),(255,214,110),(120,255,190),(110,170,255),(220,130,255)],float); hh=(hsh(ii,ring+4,half+seed*2)+PH)%1; idx=(hh*4.99).astype(int); k=(((hsh(b,ring,seed+9)+PH)%1>1-fire)&(val>.35))*1.; c=c*(1-.55*k[...,None])+F[idx]*.55*k[...,None]
    if tint is not None: c=tint(c,u,v,rho)
    if inc: q=noise(n,5,seed+4); c=c*(1-.35*inc*np.clip((q-.55)*6,0,1))[...,None]
    edge=np.clip((rho-.955)/.045,0,1)[...,None]; c=c*(1-.45*edge); refl=(((u+.30-wob(.16))*.8+(v+.30-wob(.12))*.6)**2<.012*(1+1.5*(r>14)))&(tab)&(np.abs((v+.30)*.8-(u+.30)*.6)<.24); c=c+(255-c)*(refl*.72)[...,None]; return fin(n,c,rho,r)
def step(r,shape,stops,seed=1,inc=0,tint=None):
    n,u,v,th,rho=field(r,shape); T,Rr=SHP[shape]; k=np.floor((th+math.pi/8)/(math.pi/4))%8; band=np.floor(rho*5.2); az=k*math.pi/4; l=-(np.cos(az+wob(.8))*.5+np.sin(az+wob(.8))*.84); val=.42+.30*l*np.where(rho<.55,-1,1)+.12*wob()*np.where(band%2==0,1,-1)+.26*(hsh(k,band,seed)-.5)+np.where(band%2==0,.05,-.05); tab=rho<.40; val=np.where(tab,.60-.25*(u*.5+v*.8)+.1*(hsh(np.floor((u+v)*4),2,seed)-.5),val); c=cr(stops,val)
    if tint is not None: c=tint(c,u,v,rho)
    if inc: q=noise(n,4,seed+4,3,(2,1)); c=c*(1-.4*inc*np.clip((q-.56)*7,0,1))[...,None]
    ln=np.abs(rho*5.2-np.round(rho*5.2))<.05; c=c+(255-c)*(ln&(rho>.3)&(rho<.95))[...,None]*.16; refl=(np.abs(u*.8+v*.6+.34-wob(.5))<.07)&(rho<.62); c=c+(255-c)*(refl*.6)[...,None]; return fin(n,c,rho,r)
R5=lambda d,k,m,l,w=(255,255,255): [(0,d),(.24,k),(.5,m),(.76,l),(1,w)]
def lerp(a,b,t): return np.asarray(a,float)*(1-t[...,None])+np.asarray(b,float)*t[...,None]
def flat(c): return lambda u,v,p,n: np.ones(u.shape+(3,))*np.array(c,float)
def t_moon(u,v,p,n):
    q=noise(n,2.5,3); c=lerp((176,186,206),(232,236,244),np.clip(q*1.3-.2,0,1)); v=v-wob(.42); s=np.exp(-((v*.9+u*.35-.05)/.34)**2)*np.clip(1.1-p,0,1); c=c+(np.array([70,150,255])-c)*np.clip(s*1.0,0,.92)[...,None]; return c+np.exp(-((v*.9+u*.35-.02)/.2)**2)[...,None]*np.clip(1-p,0,1)[...,None]*np.array([90,140,150])
def t_tiger(u,v,p,n):
    w=noise(n,3,7,2); x=(u*.35+v*.95)+(w-.5)*.42; b=.5+.5*np.sin(x*17+noise(n,4,8)*3); f=noise(n,9,9,2,(.25,2.2)); c=cr([(0,(56,24,8)),(.35,(124,62,14)),(.65,(206,130,30)),(1,(252,200,84))],b*.62+f*.4-.05); y=u*.95-v*.3+(w-.5)*.35-wob(.5); s=np.exp(-(y/.15)**2); return c*(.72+.2*np.clip(1-np.abs(y),0,1))[...,None]+s[...,None]*np.array([170,140,70])
def t_jade(u,v,p,n): q=noise(n,3,12); z=noise(n,7,13); c=lerp((36,132,84),(128,206,150),np.clip(q*1.8-.45,0,1)); return lerp(c,(214,238,214),np.clip((z-.62)*3.2,0,.6))
def t_opal(base):
    def f(u,v,p,n):
        r=np.random.default_rng(5); P=r.uniform(-1.1,1.1,(46,2)); C=np.array([(255,60,90),(255,150,40),(250,230,70),(60,230,120),(30,220,220),(50,110,255),(180,70,255)],float)[r.integers(0,7,46)]; A=r.uniform(0,3.14,46); D=np.stack([((u-a)*np.cos(t)+(v-b)*np.sin(t))**2+.45*((v-b)*np.cos(t)-(u-a)*np.sin(t))**2 for (a,b),t in zip(P,A)]); o=np.argsort(D,0)[:2]; d0=np.sqrt(np.take_along_axis(D,o[:1],0)[0]); d1=np.sqrt(np.take_along_axis(D,o[1:2],0)[0]); e=np.clip((d1-d0)*26,0,1); pv_=r.uniform(.62,1,46); pv_=np.clip(pv_*(1+.42*np.sin(TAU*(np.arange(46)*.37+PH))*(PH>0)),.25,1); k=pv_[o[0]]*e; return np.asarray(base,float)*(1-k[...,None])+C[o[0]]*k[...,None]
    return f
def t_star(c,l):
    def f(u,v,p,n):
        o=lerp(c,l,np.clip(.75-p,0,1)); x,y=u+.05-wob(.24),v+.08-wob(.18,.25)+.18; s=0
        for k in range(3): a=k*math.pi/3+.26; s=s+np.exp(-((x*math.sin(a)-y*math.cos(a))/(.045))**2)*np.clip(1-np.hypot(x,y)*.95,0,1)
        return o+(255-o)*np.clip(s*.95+np.exp(-(x*x+y*y)/.012),0,1)[...,None]
    return f
def t_lapis(u,v,p,n): q=noise(n,4,21); g=noise(n,17,22,1); w=noise(n,5,24); c=lerp((16,30,120),(44,80,206),np.clip(q*1.7-.4,0,1)); c=lerp(c,(170,186,226),np.clip((w-.66)*4,0,.6)); return lerp(c,(255,214,100),np.clip((g-.76)*14,0,1))
def t_mala(u,v,p,n): fr=1. if n>200 else .5; w=noise(n,3,31); d=np.hypot(u-.35,v+.25)+(w-.5)*.35; d2=np.hypot(u+.65,v-.6)+(w-.5)*.3; d=np.minimum(d,d2+.12); b=.5+.5*np.sin(d*26*fr); return cr([(0,(4,66,48)),(.35,(12,120,76)),(.7,(44,180,112)),(1,(140,232,170))],b*.75+.25*np.sin(d*61*fr)**2)
def t_turq(u,v,p,n): q=noise(n,3,41); a=np.abs(noise(n,3.2,42,2)-.5); a2=np.abs(noise(n,5,43,2)-.52); c=lerp((40,176,190),(110,226,216),np.clip(q*1.6-.3,0,1)); return lerp(c,(60,40,30),np.clip(1-a/.022,0,1)*.9+np.clip(1-a2/.012,0,1)*.0)
def t_lab(u,v,p,n): q=noise(n,3,51,2,(.8,1.8)); f=np.clip(q*2.6-.85,0,1); h=np.clip(u*.4+v*.5+.5+(q-.5)*.6+wob(.45),0,1); c=cr([(0,(20,90,220)),(.4,(30,180,240)),(.62,(60,220,170)),(.8,(250,210,70)),(1,(255,130,50))],h); st=.86+.14*np.sin((u*.5+v)*46); return (np.array([64,72,84.])*(1-f[...,None])+c*f[...,None])*st[...,None]
def t_amber(u,v,p,n):
    q=noise(n,3,61); c=cr([(0,(170,70,8)),(.5,(240,140,20)),(1,(255,206,80))],q*1.5-.3+(v*.25)); b=noise(n,11,63,1); c=lerp(c,(255,240,180),np.clip((b-.82)*14,0,.8)); x,y=(u-.08)*1.0,(v-.05); bug=(np.hypot(x/.10,y/.17)<1)|(np.hypot(x/.075,(y+.23)/.08)<1); 
    for s in (-1,1):
        for k in (-.1,.02,.14): bug|=(np.abs((y-k)-s*x*.55*(1 if k<.1 else -.6)*-s*s)<.022)&(np.abs(x)<.32)&(x*s>0)
    return lerp(c,(60,24,10),bug*.88)
def t_pearl(u,v,p,n): h=np.clip(np.hypot(u-wob(.22),v),0,1); c=lerp((255,253,248),(226,204,222),h**2)*1.14; c=c+np.exp(-((p-.72)/.13)**2)[...,None]*(np.stack([40*np.cos(np.arctan2(v,u)+TAU*PH),16*np.cos(np.arctan2(v,u)+2.1+TAU*PH),46*np.cos(np.arctan2(v,u)+4.+TAU*PH)],-1)); return c
def t_rose(u,v,p,n): q=noise(n,3,71); a=np.abs(noise(n,3,72,2)-.5); c=lerp((240,130,164),(255,206,220),np.clip(q*1.6-.3,0,1)); return lerp(c,(255,244,248),np.clip(1-a/.03,0,1)*.6)
def t_obs(u,v,p,n):
    c=np.ones(u.shape+(3,))*np.array([26,24,34.]); r=np.random.default_rng(6)
    for k in range(9): a,b=r.uniform(-.8,.8,2); q=r.uniform(.12,.26); t=np.arctan2(v-b,u-a); d=np.hypot(u-a,v-b)/(q*(.62+.38*np.abs(np.cos(t*3+k)))); c=lerp(c,(206,210,222),np.clip((1-d)*3,0,.85)*(noise(n,16,80+k,1)>.36))
    return c
def t_agate(u,v,p,n): w=noise(n,3,91); d=np.hypot(u*1.05-.1,v+.06)+(w-.5)*.34; return cr([(0,(120,24,20)),(.16,(200,60,30)),(.3,(255,222,190)),(.38,(236,110,50)),(.55,(170,36,26)),(.63,(255,236,214)),(.72,(222,90,40)),(.88,(140,26,24)),(1,(250,200,160))],np.clip(d*1.02,0,1))
def melon(c,u,v,p): g=c.mean(-1,keepdims=True)/150; a=np.clip((p-.60)/.05,0,1); b=np.clip((p-.70)/.05,0,1); x=lerp((250,80,130),(250,236,226),a); return lerp(x,(40,170,80),b)*np.clip(g,.35,1.7)
ST={}
def reg_(n,sh,f): ST[n]=(sh,f)
reg_('Diamond','round',lambda r,m:facet_(r,'round',R5((30,44,86),(96,124,170),(188,210,236),(236,246,255)),8,.34,3))
reg_('Ruby','cushion',lambda r,m:facet_(r,'cushion',R5((70,0,24),(150,0,34),(226,14,56),(255,84,110),(255,226,230)),8,0,5))
reg_('Sapphire','oval',lambda r,m:facet_(r,'oval',R5((4,6,70),(14,30,140),(30,72,226),(96,150,255),(230,240,255)),8,0,2))
reg_('Emerald','step',lambda r,m:step(r,'step',R5((0,46,30),(0,96,58),(10,168,96),(92,226,150),(232,255,240)),2,.6))
reg_('Amethyst','pear',lambda r,m:facet_(r,'pear',R5((36,4,76),(88,20,150),(154,62,224),(208,142,255),(250,236,255)),8,0,4))
reg_('Topaz','marq',lambda r,m:facet_(r,'marq',R5((110,34,0),(190,80,6),(246,150,24),(255,208,96),(255,250,220)),8,0,6))
reg_('Aquamarine','square',lambda r,m:step(r,'square',R5((16,86,120),(56,150,184),(118,212,232),(190,244,250)),5))
reg_('Peridot','tri',lambda r,m:facet_(r,'tri',R5((38,70,0),(90,136,8),(156,206,28),(214,246,110),(250,255,220)),6,0,3))
reg_('Garnet','hex',lambda r,m:facet_(r,'hex',R5((36,0,8),(92,4,16),(156,18,26),(222,66,54),(255,214,200)),6,0,8))
reg_('Tourmaline','step',lambda r,m:step(r,'step',R5((30,30,30),(90,90,90),(150,150,150),(214,214,214)),7,0,melon))
reg_('Moonstone','round',lambda r,m:cab(r,'round',t_moon,2.2,.8))
reg_("Tiger's eye",'wide',lambda r,m:cab(r,'wide',t_tiger,2.6,.2))
reg_('Jade','round',lambda r,m:cab(r,'round',t_jade,2.,.5,.9,hole=.34))
reg_('Black opal','oval',lambda r,m:cab(r,'oval',t_opal((24,30,84)),2.8,.7))
reg_('Fire opal','free',lambda r,m:cab(r,'free',t_opal((236,120,60)),2.6,.6))
reg_('Star sapphire','round',lambda r,m:cab(r,'round',t_star((30,44,130),(84,116,214)),2.2,.3,.35))
reg_('Lapis lazuli','cushion',lambda r,m:cab(r,'cushion',t_lapis,3.4,.1))
reg_('Malachite','oval',lambda r,m:cab(r,'oval',t_mala,3.,.1))
reg_('Turquoise','free',lambda r,m:cab(r,'free',t_turq,3.,.1))
reg_('Labradorite','slab',lambda r,m:cab(r,'slab',t_lab,4.,.1))
reg_('Amber','pear',lambda r,m:cab(r,'pear',t_amber,2.4,.9))
reg_('Pearl','round',lambda r,m:cab(r,'round',t_pearl,2.,.3,1.))
reg_('Rose quartz','heart',lambda r,m:cab(r,'heart',t_rose,2.6,.8))
reg_('Fire agate','slab',lambda r,m:cab(r,'slab',t_agate,3.4,.3))
_c={}
def stone(im,name,x,y,r):
    k=(name,round(r,2))
    if k not in _c: _c[k]=ST[name][1](r,0)
    s=_c[k]; put(im,(s,(int(x*S-s.width/2),int(y*S-s.height/2)))); return im
def gemicon(name,r,w,bg):
    z=Image.new('RGBA',(w*S,w*S),bg+(255,)); s=ST[name][1](r,0); z.alpha_composite(s,(int(w*S/2-s.width/2),int(w*S/2-s.height/2))); return z.convert('RGB').resize((w,w),Image.LANCZOS)
if __name__=='__main__':
    f=lambda s: ImageFont.truetype(FT,s); N=list(ST); O=Image.new('RGB',(6*222+20,90+4*250),(22,22,30)); d=ImageDraw.Draw(O); d.text((20,16),'REAL STONES: big, and at the size they would be in play',font=f(28),fill=(255,240,210)); bg=(34,26,46)
    for i,n in enumerate(N):
        x=20+(i%6)*222; y=76+(i//6)*250; b=gemicon(n,17.5,42,bg); O.paste(b.resize((168,168),0),(x,y)); O.paste(gemicon(n,6.6,16,bg).resize((64,64),0),(x+104+40,y+176)); d.text((x,y+184),n.replace(' ','\n',1),font=f(18),fill=(230,222,240))
    O.save('/tmp/match3/real_stones.png')
