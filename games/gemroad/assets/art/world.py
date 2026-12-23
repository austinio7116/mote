"""the Gem Road chart: Natural Earth coasts, rivers and lakes (public domain) and NASA height and land colour, redrawn as pixel art.  python3 world.py geo_dir out.png"""
import sys,json,math,random
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
G=sys.argv[1] if len(sys.argv)>1 else '../geo'; MW=768; K=MW/360.; L0=-169.
mil=lambda a: 1.25*np.log(np.tan(np.pi/4+.4*np.radians(a))); RK=MW/(2*math.pi); YT=mil(79.); MH=int((YT-mil(-56.))*RK)
def xy(lo,la): return ((lo-L0)%360)*K,(YT-mil(np.clip(la,-85,85)))*RK
def build():
    Q=4; m=Image.new('L',(MW*Q,MH*Q),0); d=ImageDraw.Draw(m)
    def polys(f):
        g=f['geometry']; return [] if not g else [g['coordinates']] if g['type']=='Polygon' else g['coordinates']
    def ring(R): 
        a=np.array(R,float)[:,:2]; x=(a[:,0]-L0)*K; y=(YT-mil(np.clip(a[:,1],-85,85)))*RK; return x,y
    def fill(fn,lo,hi):
        for f in json.load(open(f'{G}/{fn}'))['features']:
            for P in polys(f):
                x,y=ring(P[0])
                if (x.max()-x.min())*(y.max()-y.min())<lo: continue
                for o in (0,MW): d.polygon([((a+o)*Q,b*Q) for a,b in zip(x,y)],fill=hi)
                if hi: 
                    for H in P[1:]:
                        u,v=ring(H)
                        for o in (0,MW): d.polygon([((a+o)*Q,b*Q) for a,b in zip(u,v)],fill=0)
    fill('land.json',1.2,255); fill('lakes.json',7,0); land=np.asarray(m.resize((MW,MH),Image.BOX))>112
    xs=((np.arange(MW)+.5)/K+L0+180)%360/360; la=np.degrees(2.5*(np.arctan(np.exp((YT-(np.arange(MH)+.5)/RK)/1.25))-math.pi/4)); 
    def samp(fn,mode,blur):
        im=Image.open(f'{G}/{fn}').convert(mode); im=im.filter(ImageFilter.GaussianBlur(blur)); a=np.asarray(im).astype(float); h,w=a.shape[:2]; return a[np.clip(((90-la)/180*h).astype(int),0,h-1)][:,np.clip((xs*w).astype(int),0,w-1)]
    topo=samp('topo.png','L',1.6); bm=samp('bm.jpg','RGB',2.2); lat=np.repeat(la[:,None],MW,1)
    r,g,b=bm[...,0],bm[...,1],bm[...,2]; br=bm.mean(-1); sand=(r-b)>48; ice=(br>168)&((r-b)<34); lush=(g>=r*.98)&(br<95)
    T=dict(ice=[(176,204,226),(214,232,244),(244,250,255)],tun=[(112,132,112),(142,160,128),(176,190,152)],taiga=[(24,84,70),(36,108,80),(62,136,92)],forest=[(22,100,52),(40,134,58),(82,168,70)],jung=[(8,86,44),(20,118,50),(52,152,54)],grass=[(110,146,52),(146,180,66),(184,208,92)],sav=[(170,144,58),(204,176,76),(228,204,108)],des=[(206,150,80),(234,186,108),(250,216,146)],red=[(176,84,48),(212,116,66),(238,156,96)]); N=list(T); pal=np.array([T[k] for k in N],float)
    B=np.full(land.shape,N.index('grass')); aL=np.abs(lat); rg=np.random.default_rng(4); W_=sum(np.asarray(Image.fromarray((rg.random((c//2,c))*255).astype(np.uint8)).resize((MW,MH),Image.BICUBIC),float)/255*a for c,a in ((18,1.),(44,.6),(110,.3)))/1.9-.5; lw=lat+W_*26; B[(r-b)>30]=N.index('sav'); B[sand&(br>112)]=N.index('des'); B[lush]=N.index('forest'); B[lush&(aL<18)]=N.index('jung'); B[(lw>52)&(br<112)]=N.index('taiga'); B[(lw>66)&~ice&(br<150)]=N.index('tun'); B[ice]=N.index('ice')
    lon=(np.arange(MW)[None]+.5)/K+L0; lon=np.repeat((lon+180)%360-180,MH,0); B[(lw<-18)&(lw>-31)&(lon>119-W_*22)&(lon<143+W_*22)&(B!=N.index('forest'))]=N.index('red')
    # smooth the kinds of country so they read as areas
    cnt=np.stack([np.asarray(Image.fromarray(((B==k)*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.5))).astype(int) for k in range(len(N))]); B=cnt.argmax(0)
    gy,gx=np.gradient(topo); sh=np.clip(-(gx*.7+gy*.9)*.16,-1.4,1.4); by=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.; D=np.tile(by,(MH//4+1,MW//4+1))[:MH,:MW]; t=np.clip(1.0+sh+(D-.5)*.75,0,2).round().astype(int); img=pal[B,t]
    # sea: depth steps out from the coast
    dist=[land]
    for k in range(9): a=dist[-1]; p=np.zeros_like(a); p[1:]|=a[:-1]; p[:-1]|=a[1:]; p[:,1:]|=a[:,:-1]; p[:,:-1]|=a[:,1:]; dist.append(a|p)
    sea=np.zeros(land.shape+(3,)); sea[:]=(16,58,116); wave=(np.sin(np.arange(MW)[None]*.11+np.sin(np.arange(MH)[:,None]*.13)*2)+np.sin(np.arange(MH)[:,None]*.09))*.25; sea[(wave+D*.6)>.62]=(20,68,128)
    sea[dist[9]&(D<.5)]=(24,84,146); sea[dist[6]]=(28,96,156); sea[dist[4]]=(38,124,178); sea[dist[2]]=(70,170,204); sea[dist[1]]=(168,226,226)
    img=np.where(land[...,None],img,sea); below=np.zeros_like(land); below[1:]=land[:-1]&~land[1:]; img[below]=(16,40,60); right=np.zeros_like(land); right[:,1:]=land[:,:-1]&~land[:,1:]; img[right&~below]=(40,92,120)
    im=Image.fromarray(img.clip(0,255).astype(np.uint8)); d=ImageDraw.Draw(im)
    for f in json.load(open(f'{G}/rivers.json'))['features']:
        p={k.lower():v for k,v in f['properties'].items()}; g=f['geometry']
        if not g or p.get('scalerank',9)>3: continue
        for R in ([g['coordinates']] if g['type']=='LineString' else g['coordinates']):
            x,y=ring(R); x=x%MW
            for a in range(len(x)-1):
                if abs(x[a]-x[a+1])<9: d.line((x[a],y[a],x[a+1],y[a+1]),fill=(56,150,206))
    A=np.asarray(im).copy(); rn=random.Random(5); land3=land.copy(); used=np.zeros_like(land)
    # stamps: peaks on the heights, trees in the woods, dunes in the sands
    def ok(x,y,w,h): return 0<=x and x+w<MW and 0<=y-h and y<MH and land[y-h:y+1,x:x+w].all() and not used[y-h:y+1,x:x+w].any()
    pk=np.argsort(-topo.ravel()); lim=np.percentile(topo[land],80); rough=np.hypot(gx,gy)
    cand=[(y,x) for y,x in zip(*np.where(land&(topo>lim*.75)&(rough>6)))]; cand.sort(key=lambda q:-topo[q]-rough[q]*3+rn.random()*20)
    for y,x in cand:
        big=topo[y,x]>lim*1.5; h=5 if big else 3; w=2*h-1; X=x-h+1; 
        if not ok(X,y,w,h): continue
        cold=lat[y,x]>58 or topo[y,x]>lim*1.25; warm=B[y,x] in (N.index('des'),N.index('sav'),N.index('red')); lt,dk=((206,150,108),(130,78,72)) if warm else ((170,160,150),(88,80,104))
        for j in range(h):
            for i in range(-(j),j+1): A[y-h+1+j,x+i]=(255,255,255) if (j<=(1 if big else 0) and cold) else lt if i<=(0 if j%2 else -1)+0 and i<1 else dk
        used[max(0,y-h):y+1,X:X+w]=True
    for _ in range(26000):
        x,y=rn.randrange(2,MW-3),rn.randrange(4,MH-2); k=N[B[y,x]]
        if k in('forest','jung','taiga') and rn.random()<(.62 if k!='taiga' else .5) and ok(x-1,y,3,3):
            c=T[k]; hi=tuple(min(255,q+34) for q in c[2]); lo=tuple(int(q*.62) for q in c[0])
            if k=='taiga': A[y-2,x]=hi; A[y-1,x-1]=c[2]; A[y-1,x]=c[1]; A[y-1,x+1]=lo; A[y,x]=lo
            else: A[y-2,x]=hi; A[y-1,x-1]=hi; A[y-1,x]=c[2]; A[y-1,x+1]=lo; A[y,x]=lo
            used[y-3:y+1,x-1:x+2]=True
        elif k in('des','red') and rn.random()<.16 and ok(x-2,y,5,2): A[y-1,x-1]=A[y-1,x]=T[k][2]; A[y,x-2]=T[k][2]; A[y,x+1]=A[y,x+2]=T[k][0]; used[y-2:y+2,x-3:x+4]=True
    for _ in range(900):
        x,y=rn.randrange(3,MW-6),rn.randrange(3,MH-3)
        if not dist[7][y-1:y+2,x-2:x+4].any(): A[y,x]=A[y,x+1]=(44,110,168); A[y-1,x+2]=(44,110,168); A[y,x+3]=(44,110,168)
    return A
if __name__=='__main__': a=build(); Image.fromarray(a).save(sys.argv[2]); print(a.shape,len({tuple(q) for q in a.reshape(-1,3)}),'colours')
