# tex.py STYLE OUTDIR: paints every surface of one look and writes tex.h (8 bit, 32 colours each, four sizes) + a sheet to look at
import sys,numpy as np
from PIL import Image,ImageDraw
ST=sys.argv[1]; OUT=sys.argv[2]; N=64
yy,xx=np.mgrid[0:N,0:N].astype(float)
def rng(s): return np.random.RandomState(s)
def noise(c,s,cy=None,n=N,m=None):                       # tiles; c cells across
    m=m or n; cy=cy or c; g=rng(s).rand(cy,c); X=np.arange(m)*c/m; Y=np.arange(n)*cy/n; xi=X.astype(int); yi=Y.astype(int); fx=X-xi; fy=(Y-yi)[:,None]; fx=fx*fx*(3-2*fx); fy=fy*fy*(3-2*fy)
    a=g[yi][:,xi]; b=g[yi][:,(xi+1)%c]; d=g[(yi+1)%cy][:,xi]; e=g[(yi+1)%cy][:,(xi+1)%c]; return a+(b-a)*fx+(d-a)*fy+(a-b-d+e)*fx*fy
def fbm(c,s,o=3,cy=None,n=N,m=None):
    cy=cy or c; r=0.; k=1.; t=0.
    for i in range(o): r=r+k*noise(c<<i,s+i*17,cy<<i,n,m); t+=k; k*=.55
    return r/t
def C(*c): return np.array(c,float)
def mix(a,b,t): t=np.clip(np.asarray(t,float),0,1)[...,None] if np.ndim(t) else t; return a+(b-a)*t
def flat(c): return np.ones((N,N,3))*C(*c)
def tones(v,cols,lim=None):                               # v 0..1 into flat steps: clean shapes, no blur
    cols=[C(*c) for c in cols]; lim=lim or [i/len(cols) for i in range(1,len(cols))]; o=np.zeros(v.shape+(3,)); o[:]=cols[0]
    for l,c in zip(lim,cols[1:]): o[v>=l]=c
    return o
def norm(v): r=np.argsort(np.argsort(v.ravel())).reshape(v.shape)/v.size; return r
def strokes(im,n,s,cols,ln=(3,6),lean=1.2):               # blades of grass: short, two tones, root dark
    r=rng(s)
    for i in range(n):
        x,y=r.randint(0,N,2); L=r.randint(*ln); d=r.uniform(-lean,lean); c=C(*cols[r.randint(len(cols))])
        for k in range(L):
            X=int(round(x+d*k/ L*2))%N; Y=(y-k)%N; im[Y,X]=c*(0.78+0.3*k/L)
    return im
def alpha(im,a): return np.dstack([im,a.astype(float)*255])
def opaque(im): return np.dstack([im,np.full((N,N),255.)])
def stones(s,rows,wmin,wmax,cols,mortar,var=.10,round_=1):      # coursed stone; each has its own tone, light on top and left, shade below
    r=rng(s); im=flat(mortar); y=0; hs=[]
    while y<N: h=rows[r.randint(len(rows))]; h=min(h,N-y); h=h if N-y-h==0 or N-y-h>=4 else N-y; hs.append((y,h)); y+=h
    for y,h in hs:
        x0=r.randint(0,N); x=0
        while x<N:
            w=r.randint(wmin,wmax+1); w=w if N-x-w==0 or N-x-w>=wmin else N-x; c=C(*cols[r.randint(len(cols))])*(1+r.uniform(-var,var))
            for j in range(h-1):
                for i in range(w-1):
                    if round_ and (i in(0,w-2)) and (j in(0,h-2)): continue
                    k=1.0
                    if j==0 or i==0: k=1.14
                    if j==h-2 or i==w-2: k=.80
                    im[y+j,(x0+x+i)%N]=c*k
            x+=w
    return im
def planks(cols,w,s,gap=.55,vert=True,var=.10,nails=True):       # boards with grain, a dark joint, ends that do not line up
    r=rng(s); im=flat((0,0,0)); g=fbm(16,s,2,cy=3)
    for k in range(0,N,w):
        c=C(*cols[r.randint(len(cols))])*(1+r.uniform(-var,var)); off=r.randint(N)
        for i in range(w):
            col=(k+i)%64; line=c*(.90+.22*np.roll(g[:,col],off))[:,None]
            if i==0: line=line*1.12
            if i==w-1: line=line*gap
            im[:,col]=line
        e=r.randint(8,56)
        if w>=6: im[e,k:k+w-1]*=.6
        if nails:
            for q in (4,60): im[q,(k+w//2-1)%64]=c*.55
    return im if vert else im.transpose(1,0,2)
def frame(im,x0,x1,y0,y1,c,t=2,out=True):                 # a frame round an opening with a lit upper edge and a shadow under the sill
    c=C(*c); im[y0-t:y1+t,x0-t:x0]=c*.92; im[y0-t:y1+t,x1:x1+t]=c*.74; im[y0-t:y0,x0-t:x1+t]=c*1.05; im[y1:y1+t,x0-t-1:x1+t+1]=c*1.12
    if out: im[y1+t:y1+t+2,x0-t:x1+t]*=.62
    return im
def stain(im,s,k,cells=9,cy=2): return im*(1-k*np.clip(fbm(cells,s,2,cy=cy)-.45,0,1)*2)[...,None]*(1-.0*yy/N)[...,None]
def foot(im,k=.75,h=9): return im*np.where(yy>N-h,k+(1-k)*(N-yy)/h,1)[...,None]
WX0,WX1,WY0,WY1=16,48,20,43; DX0,DX1,DY0=20,44,16
def hole(im,door=False):
    a=np.ones((N,N))
    if door: a[DY0:,DX0:DX1]=0
    else: a[WY0:WY1,WX0:WX1]=0
    return a
def glass(im,sky,dark,lit=None,s=3):                      # panes that mirror the sky at the top; or a lamp inside
    h=WY1-WY0; g=np.zeros((h,WX1-WX0,3))
    for j in range(h):
        for i in range(WX1-WX0):
            t=(j+(i%16)*.5)/h; g[j,i]=C(*sky) if t<.38 else mix(C(*sky),C(*dark),.75) if t<.55 else C(*dark)
    if lit is not None:
        for j in range(h):
            for i in range(WX1-WX0): d=((i-15.5)/17)**2+((j-9)/15)**2; g[j,i]=C(*(lit[0] if d<.22 else lit[1] if d<.7 else lit[2]))
    im[WY0:WY1,WX0:WX1]=g; return im
def bars(im,a,c,nx=2,ny=2):
    c=C(*c); w=(WX1-WX0)/nx; h=(WY1-WY0)/ny
    for k in range(1,nx): x=int(WX0+k*w); im[WY0:WY1,x-1]=c*1.05; im[WY0:WY1,x]=c*.7; a[WY0:WY1,x-1:x+1]=1
    for k in range(1,ny): y=int(WY0+k*h); im[y,WX0:WX1]=c; a[y,WX0:WX1]=1
    return im,a
def doorleaf(im,c,s): 
    p=planks([c],6,s,.6); im[DY0:,DX0:DX1]=p[DY0:,DX0:DX1]; im[DY0:DY0+2,DX0:DX1]*=.6; im[40:42,DX1-5:DX1-3]=C(220,200,150); return im
def slates(cols,w,h,s,gap=.5,var=.12):
    r=rng(s); im=flat((0,0,0))
    for j in range(0,N,h):
        o=(j//h%2)*w//2
        for i in range(0,N,w):
            c=C(*cols[r.randint(len(cols))])*(1+r.uniform(-var,var))
            for b in range(h):
                for q in range(w): k=1.12 if b==0 else gap if b==h-1 else .84 if q==w-1 else 1.0; im[(j+b)%N,(i+o+q)%N]=c*k
    return im
def rock(cols,s,dark):                                     # beds of rock: broad bands, broken by steps, lit on top
    v=fbm(3,s,3,cy=2)*10+yy/N*7; k=np.floor(v); r=rng(s).rand(40); t=r[k.astype(int)%7]; im=tones(t,cols); e=(np.floor(np.roll(v,1,0))!=k); im[e]*=1.2; e2=(np.floor(np.roll(v,-1,0))!=k); im[e2]*=.62
    cr=fbm(9,s+5,2,cy=3); m=(np.abs(cr-.5)<.018); im[m]*=.7; return im
def tree(kind,cols,trunk,s):                               # crowns from many small leaf masses, each lit from the upper left; drawn at 4 times size and brought down
    r=rng(s); K=4; S=N*K; im=np.zeros((S,S,3)); a=np.zeros((S,S)); Y,X=np.mgrid[0:S,0:S].astype(float); cols=[C(*c) for c in cols]; trunk=C(*trunk)
    def limb(x0,y0,x1,y1,w0,w1):
        L=np.hypot(x1-x0,y1-y0); t=np.clip(((X-x0)*(x1-x0)+(Y-y0)*(y1-y0))/(L*L),0,1); d=np.hypot(X-x0-t*(x1-x0),Y-y0-t*(y1-y0)); w=w0+(w1-w0)*t; m=d<w; sd=((X-x0)*(y1-y0)-(Y-y0)*(x1-x0))/L
        im[m]=np.where((sd<-.2*w)[m][:,None],trunk*.62,np.where((sd>.35*w)[m][:,None],trunk*1.3,trunk)); a[m]=1
    def leaf(cx,cy,rx,ry,l,jag=.22):
        th=np.arctan2(Y-cy,X-cx); ph=r.rand()*6.28; q=1+jag*np.sin(th*5+ph)*np.sin(th*3+ph*2)+jag*.5*np.sin(th*11+ph*3); d=np.hypot((X-cx)/rx,(Y-cy)/ry)/q; m=d<1
        n=(-(X-cx)/rx*.55-(Y-cy)/ry*.8)*.55+l; i=np.clip((n*2.4+2.0),0,len(cols)-1).astype(int); im[m]=np.array(cols)[i[m]]; a[m]=1
    if kind=='oak':
        limb(128,256,124,120,11,7); limb(125,160,70,100,6,3); limb(126,150,190,96,6,3); limb(124,130,130,60,6,3); P=[]
        for i in range(64):
            an=r.rand()*6.28; q=np.sqrt(r.rand()); P.append((126+np.cos(an)*q*92,88+np.sin(an)*q*66))
        P.sort(key=lambda p:-p[1]+r.rand()*30)
        for x,y in P: leaf(x,y,r.uniform(16,28),r.uniform(11,18),(90-y)/120-(x-126)/300)
    elif kind=='pine':
        limb(128,256,128,20,8,3)
        for k in range(10):
            y=214-k*20.5; w=(92-k*8.6)*r.uniform(.86,1.08); sh=r.uniform(-6,6)
            for q in np.linspace(-1,1,11): leaf(128+sh+q*w*.9+r.uniform(-4,4),y+abs(q)**1.5*20+r.uniform(-2,2),8+w*.09*(1-abs(q)*.5),4+7*(1-abs(q)),.22-q*.30-abs(q)*.05+r.uniform(-.15,.15),.3)
    elif kind=='bare':
        limb(128,256,120,150,10,7)
        def br(x,y,an,L,w,d):
            x1=x+np.cos(an)*L; y1=y-np.sin(an)*L; limb(x,y,x1,y1,w,w*.6)
            if d<5:
                for s_ in(-1,1): br(x1,y1,an+s_*r.uniform(.25,.62),L*r.uniform(.66,.82),w*.62,d+1)
        br(120,152,1.6,38,7,0)
    elif kind=='umbrella':
        limb(128,256,120,112,9,6); limb(121,140,66,84,5,3); limb(121,130,186,82,5,3); P=[(128+q*104+r.uniform(-8,8),74-(1-q*q)*r.uniform(4,58)+r.uniform(-4,10)) for q in np.linspace(-1,1,86)]; P.sort(key=lambda p:-p[1])
        for x,y in P: leaf(x,y,r.uniform(15,24),r.uniform(8,13),(58-y)/60-(x-128)/360+.05)
    elif kind=='cypress':
        limb(128,256,128,200,7,6); P=[(128+r.uniform(-1,1)*min(44,(y+10)*.42)*1.0,y) for y in r.uniform(14,238,130)]; P.sort(key=lambda p:-p[1])
        for x,y in P: leaf(x,y,10,17,-(x-128)/36+.05,.2)
    elif kind=='bush':
        P=[(128+np.cos(t)*q*100,200+np.sin(t)*q*44-10) for t,q in zip(r.rand(46)*6.28,np.sqrt(r.rand(46)))]; P.sort(key=lambda p:p[1])
        for x,y in P: leaf(x,min(y,236),r.uniform(16,28),r.uniform(12,20),(190-y)/70-(x-128)/300)
    elif kind=='tuft':
        for i in range(70):
            x=128+r.normal()*40; L=r.uniform(50,190)*np.exp(-((x-128)/90)**2); d=(x-128)*.6+r.uniform(-24,24); c=cols[r.randint(len(cols))]
            for t in np.linspace(0,1,60): px=x+d*t*t; py=255-L*t; w=5*(1-t)+1.6; x0,x1=int(px-w),int(px+w)+1; Yv=int(py); im[max(Yv-2,0):Yv+3,max(x0,0):x1]=c*(.6+.5*t); a[max(Yv-2,0):Yv+3,max(x0,0):x1]=1
    elif kind=='rock':
        pts=[(40,250),(52,170),(96,112),(150,96),(196,140),(222,200),(226,250)]; I=Image.new('L',(S,S)); ImageDraw.Draw(I).polygon(pts,fill=1); m=np.array(I)>0; im[m]=cols[1]; a[m]=1
        for poly,k in(([(52,170),(96,112),(150,96),(124,160),(84,200)],3),([(150,96),(196,140),(222,200),(170,206),(124,160)],2),([(84,200),(124,160),(170,206),(160,250),(70,250)],1),([(170,206),(222,200),(226,250),(160,250)],0)): I=Image.new('L',(S,S)); ImageDraw.Draw(I).polygon(poly,fill=1); im[np.array(I)>0]=cols[min(k,len(cols)-1)]
        cr=np.kron(np.abs(fbm(6,s,2)-.5)<.025,np.ones((K,K)))>0; im[cr&m]*=.75
    A=a.reshape(N,K,N,K).sum((1,3)); I=(im*a[...,None]).reshape(N,K,N,K,3).sum((1,3))/np.maximum(A,1)[...,None]; return np.dstack([I,(A>=K*K*.5)*255.])
T=[]                                                       # name, picture, shade colours, glow mask
def add(name,im,glow=None,shade=None): im=im if im.shape[2]==4 else opaque(im); T.append((name,np.clip(im,0,255),glow,shade))
exec(open(__file__.replace('tex.py','look_%s.py'%ST)).read())
# ---------------------------------------------------------------- out
def quant(px,k):                                           # median cut on weighted colours, means kept
    u,inv,cnt=np.unique((px/4).astype(int),axis=0,return_inverse=True,return_counts=True); inv=inv.ravel(); cols=np.array([px[inv==i].mean(0) for i in range(len(u))]) if len(u)<1500 else u*4.+2; boxes=[np.arange(len(u))]
    while len(boxes)<k:
        sc=[(np.ptp(cols[b],0)*[1,1.2,.8]).max()*np.sqrt(cnt[b].sum()) if len(b)>1 else 0 for b in boxes]; i=int(np.argmax(sc))
        if sc[i]<=0: break
        b=boxes.pop(i); ax=int(np.argmax(np.ptp(cols[b],0)*[1,1.2,.8])); o=b[np.argsort(cols[b][:,ax],kind='stable')]; w=np.cumsum(cnt[o]); m=int(np.searchsorted(w,w[-1]/2)); m=min(max(m,1),len(o)-1); boxes+= [o[:m],o[m:]]
    return np.array([(cols[b]*cnt[b][:,None]).sum(0)/cnt[b].sum() for b in boxes])
def c565(c): c=np.clip(np.round(c),0,255); return (int(c[0]*31/255+.5)<<11)|(int(c[1]*63/255+.5)<<5)|int(c[2]*31/255+.5)
def splay(v): return ((v|v<<16)&0x07E0F81F)
lines=['/* made by gen/tex.py %s */'%ST]; total=0
lines.append('enum { '+', '.join('TX_'+t[0] for t in T)+', TX_COUNT };')
dye=[]; lines.append('#ifdef TEX_DATA'); ent=[]; sheet=Image.new('RGB',(66*11,66*((len(T)+10)//11)),(255,0,255))
for n,(name,im,glow,shade) in enumerate(T):
    a=im[...,3]>127; cut=not a.all(); px=im[...,:3][a]; g=np.zeros((N,N),bool) if glow is None else glow
    pal=quant(px,31-(6 if g.any() else 0)) if not g.any() else np.vstack([quant(im[...,:3][a&~g],25),quant(im[...,:3][a&g],6)]); isg=np.zeros(len(pal),bool)
    if g.any(): isg[-len(quant(im[...,:3][a&g],6)):]=1
    LV=[]; cur=im.copy(); al=a.astype(float); gg=g
    for l in range(6):
        d=((cur[...,None,:3]-pal[None,None])**2*[1,1.3,.8]).sum(-1); d=d+np.where(gg[...,None]!=isg[None,None],1e6,0); ix=d.argmin(-1)+1; ix[al<.5]=0; LV.append(ix.astype(np.uint8))
        if l==5: break
        h=cur.shape[0]//2; w=al.reshape(h,2,h,2); c=(cur[...,:3]*al[...,None]).reshape(h,2,h,2,3).sum((1,3))/np.maximum(w.sum((1,3)),1e-6)[...,None]; al=w.mean((1,3)); al=(al>(.38 if l<2 else .3)).astype(float); cur=c; gg=gg.reshape(h,2,h,2).mean((1,3))>=.5
    dat=np.concatenate([x.ravel() for x in LV]); total+=len(dat); lines.append('static const uint8_t D_%s[]={%s};'%(name,','.join(map(str,dat))))
    s_=np.array(shade or SHADE); pl=[0]*32; ps=[0]*32
    for i,c in enumerate(pal): lc=np.clip(c*LIT,0,255) if not isg[i] else c; pl[i+1]=splay(c565(lc)); ps[i+1]=splay(c565(c*s_+SHADE_ADD)) if not isg[i] else pl[i+1]
    lines.append('static const uint32_t L_%s[32]={%s},S_%s[32]={%s};'%(name,','.join(map(str,pl)),name,','.join(map(str,ps)))); total+=256
    if name[0]=='P' and name[1:].isdigit():
        m1,m2,l1,l2=DYE[int(name[1])]; b=[0,0]
        for i in range(1,len(pal)+1):
            h=LV[0]==i
            if h.sum()==0: continue
            if m1[h].mean()>.55: b[0]|=1<<i
            elif m2[h].mean()>.55: b[1]|=1<<i
        dye.append('{%du,%du,%.1ff,%.1ff}'%(b[0],b[1],l1,l2))
    ent.append('{{D_%s,D_%s+4096,D_%s+5120,D_%s+5376,D_%s+5440,D_%s+5456},L_%s,S_%s,%d}'%((name,)*8+(cut,)))
    o=np.vstack([[255,0,255],np.clip(pal*LIT,0,255)])[LV[0]]; sheet.paste(Image.fromarray(o.astype(np.uint8)),(n%11*66,n//11*66))
lines.append('const Tex TEX[TX_COUNT]={%s};'%','.join(ent)); lines.append('const Dye DYE[4]={%s};'%','.join(dye))
j=np.dstack([norm(fbm(12,91,2)),norm(fbm(12,97,2))]); jit=(j[...,0]*15.99).astype(int)|(j[...,1]*15.99).astype(int)<<4; lines.append('const uint8_t JIT[4096]={%s};'%','.join(map(str,jit.ravel())))
sk=SKYIM
def hz(az): d=(np.cos(az-SAZ)*.5+.5)**3; return C(*HZA)+(C(*HZS)-C(*HZA))*d[:,None]
_k=np.clip((np.arange(72)-52)/18.,0,1)[:,None,None]; _k=_k*_k*(3-2*_k); sk=sk*(1-_k)+hz(np.arange(512)/81.487)[None]*_k; P=Image.fromarray(np.clip(sk,0,255).astype(np.uint8)).quantize(250,method=Image.MEDIANCUT,dither=Image.Dither.NONE); pp=np.array(P.getpalette()).reshape(-1,3); ix=np.array(P)
lines.append('const uint8_t SKY[512*72]={%s};'%','.join(map(str,ix.ravel()))); lines.append('const uint16_t SKY_PAL[256]={%s};'%','.join(str(c565(c)) for c in np.vstack([pp,np.zeros((256,3))])[:256])); total+=512*72+512+4096
lines.append('#else\nextern const Tex TEX[TX_COUNT]; extern const uint8_t JIT[4096], SKY[512*72]; extern const uint16_t SKY_PAL[256];\n#endif'); lines+=CONF
open(OUT+'/tex.h','w').write('\n'.join(lines)+'\n'); sheet=sheet.resize((sheet.width*2,sheet.height*2),0); q=Image.fromarray(np.clip(sk,0,255).astype(np.uint8)).resize((1024,144),0); S=Image.new('RGB',(max(sheet.width,1024),sheet.height+150)); S.paste(sheet,(0,0)); S.paste(q,(0,sheet.height+4)); S.save(OUT+'/sheet.png'); print(ST,'surfaces',len(T),'bytes',total)
