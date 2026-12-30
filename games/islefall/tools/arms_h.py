# arms_h.py: gen/arms.py -> game/src/arms.h (sheets with four sizes, colours, slabs, places)
import sys; sys.path.insert(0,'gen')
from arms import *
import arms
SHEET=[[('rifle',0,0),('shotgun',0,24),('crossbow',0,44)],[('launcher',0,0),('sniper',0,24),('barrel',0,48)],[('burst',0,0),('lmg',0,28)],[('smg',0,0),('bowicon',0,28)],[('pistol',0,0),('pick',36,0),('revolver',0,28),('butt',40,30),('silencer',0,52)],
       [('cratef',0,0),('padtop',32,0),('chestf',0,32),('shield',32,32)],[('medkit',0,0),('ammo',28,0),('grenade',0,20),('mats',20,20)],[('skin',0,0),('wing',40,0)]]+([] if not hasattr(arms,'EXTRA') else arms.EXTRA)
PALOF=lambda k:0 if k<5 else 1
arts={}; meta={}
for n,f in list(G.items())+list(IT.items()):
    r=f(); arts[n]=r[0] if isinstance(r,tuple) else r; meta[n]=r if isinstance(r,tuple) else None
lvl=[]                                                  # sheets as big pictures, then every size of them
for sh in SHEET:
    rgb=np.zeros((64*S,64*S,3)); a=np.zeros((64*S,64*S))
    for n,x,y in sh:
        A=arts[n]; h,w=A.a.shape; h=min(h,64*S-y*S); w=min(w,64*S-x*S); rgb[y*S:y*S+h,x*S:x*S+w]=A.rgb[:h,:w]; a[y*S:y*S+h,x*S:x*S+w]=A.a[:h,:w]
    t=Art(64,64); t.rgb=rgb; t.a=a; lvl.append([t.out(k,thr) for k,thr in((1,.42),(2,.36),(4,.30),(8,.28))])
out=['/* made by gen/arms_h.py from gen/arms.py */']; pals=[]
for p in range(2):
    ks=[k for k in range(len(SHEET)) if PALOF(k)==p]; pal,ix=bake([l for k in ks for l in lvl[k]],31,((184,44,38),(150,34,32),(214,70,56),(236,232,220)) if p else ()); pals.append(pal)
    for i,k in enumerate(ks):
        d=np.concatenate([ix[i*4+j].ravel() for j in range(4)]); out.append('static const uint8_t ISH%d[5440] = {%s};'%(k,','.join(map(str,d))))
c565=lambda c:(int(c[0])>>3)<<11|(int(c[1])>>2)<<5|int(c[2])>>3
out.append('static const uint16_t IPAL[2][32] = {%s};'%','.join('{0,%s}'%','.join(str(c565(c)) for c in p) for p in pals))
out.append('#define NISH %d\nstatic const uint8_t *const ISH[NISH] = {%s}; static const uint8_t ISHP[NISH] = {%s};'%(len(SHEET),','.join('ISH%d'%k for k in range(len(SHEET))),','.join(str(PALOF(k)) for k in range(len(SHEET)))))
where={n:(k,x,y) for k,sh in enumerate(SHEET) for n,x,y in sh}
def fit(A,x0,y0,x1,y1):                                 # a rectangle, its top and bottom laid along the picture
    a=A.a>0; X=np.arange(int(x0*S)+2,int(x1*S)-2,4); ya,yb=int(y0*S),int(y1*S); T=[];B=[];XX=[]
    for x in X:
        c=np.nonzero(a[ya:yb,x])[0]
        if len(c): T.append(ya+c[0]); B.append(ya+c[-1]+1); XX.append(x)
    def ln(v): p=np.polyfit(XX,v,1); r=np.abs(np.polyval(p,XX)-v); ok=r<=np.percentile(r,75); p=np.polyfit(np.array(XX)[ok],np.array(v)[ok],1); return [np.polyval(p,q*S)/S for q in(x0,x1)]
    t,b=ln(T),ln(B); return [(x0,max(t[0],y0-.3)),(x1,max(t[1],y0-.3)),(x1,min(b[1],y1+.3)),(x0,min(b[0],y1+.3))]
SL=[];MD=[]
GR=dict(body=0,mag=1,pump=2,stock=3,thin=3)
def slab(n,q,w,g,full=0):
    k,X,Y=where[n]; v=[]
    for x,y in q: v+=[max(0,min(255,round((X+x)*4))),max(0,min(255,round((Y+y)*4)))]
    SL.append('{{%s},%d,%d}'%(','.join(map(str,v)),round(w*8),g|{0:0,1:16,2:32,3:64,4:128}[full]))
def model(n,cm,grip,muz,left,items,bow=0):
    i0=len(SL)
    for it in items: slab(*it)
    k,X,Y=where[n]; MD.append('{%d,%d,%d,%d,%d,%d,%.4ff,%.2ff,%.2ff,%.2ff,%.2ff,%.2ff,%.2ff}'%(i0,len(SL)-i0,k,X,Y,arts[n].w|0,cm/100,X+grip[0],Y+grip[1],X+muz[0],Y+muz[1],X+left[0],Y+left[1]))
MD.append('{0}')
for n in GN:
    A,cm,grip,d=meta[n]; L=[]
    for e in d['body']: L.append((n,fit(A,*e[:4]),e[4],3 if len(e)>5 else 0))
    for e in d.get('thin',[]): L.append((n,[(e[0],e[1]),(e[2],e[1]),(e[2],e[3]),(e[0],e[3])],e[4],3))
    for q,w in d.get('quad',[]): L.append((n,q,w,0))
    for q,w in d.get('mag',[]): L.append((n,q,w,1))
    for x0,y0,x1,y1,w in d.get('pump',[]): L.append((n,[(x0,y0),(x1,y0),(x1,y1),(x0,y1)],w,2))
    for x0,y0,x1,y1,w in d.get('round',[]): L.append((n,[(x0,y0),(x1,y0),(x1,y1),(x0,y1)],w,0,4))
    model(n,cm,grip,d['muz'],d['left'],L)
r=lambda x0,y0,x1,y1:[(x0,y0),(x1,y0),(x1,y1),(x0,y1)]
def item(n,cm,L):
    A=arts[n]; model(n,cm,(A.w/2,A.h/2),(0,0),(0,0),[(n,)+t for t in L])
item('medkit',1.75,[(r(1.5,4.2,24.5,19),4.6,0),(r(8.6,1.6,17.4,5),1,0)])
item('shield',2.0,[(r(.6,.4,21.4,23.6),1.9,0,3)])
item('grenade',1.6,[(r(2.4,7,15.6,21),3.4,0,2),(r(4.2,8.6,13.8,19.6),4.8,0,2),(r(6.4,2,11.6,7.8),2,0),(r(11,2,17,13),1.1,0)])
item('padtop',2.1,[(r(.4,.4,31.6,31.6),2.2,0,2)])
item('ammo',1.75,[(r(.4,7,25.6,19.4),4.6,0),(r(2.4,.6,23.4,8),2.2,0)])
item('mats',2.0,[(r(1,.6,29,15.6),2.6,0)])
model('chestf',3.4,(16,22),(0,0),(0,0),[('chestf',r(.5,.6,31.5,21.6),9,0,1)])
model('cratef',4.4,(16,32),(0,0),(0,0),[('cratef',r(0,0,32,32),16,0,1)])
model('silencer',.62,(.6,7),(43.4,7),(0,0),[('silencer',r(.6,4.6,5.4,9.4),2,0),('silencer',r(5,1.5,43.4,12.5),4.6,0)])
model('barrel',.74,(.6,7),(45.4,7),(0,0),[('barrel',r(.6,4.2,37,9.8),2.4,0),('barrel',r(36.6,2.8,45.4,11.2),4,0)])
model('pick',2.6,(6,25),(0,0),(0,0),[('pick',[(18.6,6.6),(21.4,8.6),(6,28.4),(3,26.6)],1.2,0),('pick',r(15.8,3.4,24.4,11),2.0,0),('pick',[(2,2),(17,3.4),(18,9.6),(2,5)],1.0,0),('pick',[(22,7),(26,10),(28.6,22),(21,12)],1.0,0)])
model('butt',1.3,(23.6,5.6),(0,0),(0,0),[('butt',r(.2,1,14.6,6.6),1.6,0),('butt',r(.2,6.4,5.6,19),1.6,0),('butt',r(14,2.4,23.6,8.8),.8,0)])
out.append('typedef struct { uint8_t p[8], w, g; } Slab;      /* four corners in quarter dots; half width in eighths; group: 0 body 1 magazine 2 pump 3 stock; 16: its edges carry the whole picture */\nstatic const Slab SLAB[] = {%s};'%','.join(SL))
out.append('typedef struct { uint8_t s0, n, sh, x, y, w; float k, gx, gy, mx, my, lx, ly; } Arm;\nenum { AR_MEDKIT = 11, AR_SHIELD, AR_GRENADE, AR_PAD, AR_AMMO, AR_MATS, AR_CHEST, AR_CRATE, AR_SIL, AR_BARREL, AR_PICK, AR_BUTT, AR_N };\nstatic const Arm ARM[AR_N] = {%s};'%','.join(MD))
ic=[]                                                   # pictures of things: sheet, place, size
for n in ['pick']+['bowicon' if g=='crossbow' else g for g in GN]+['medkit','shield','grenade','padtop','ammo','mats']: k,X,Y=where[n]; ic.append('{%d,%d,%d,%d,%d}'%(k,X,Y,arts[n].w,arts[n].h))
out.append('static const struct { uint8_t sh, x, y, w, h; } IPIC[17] = {%s};'%','.join(ic))
pp=[f().out() for f in PT.values()]
for i,o in enumerate(pp):
    pal,(ix,)=bake([o],15); d=ix.reshape(-1,2); d=d[:,0]|d[:,1]<<4; out.append('static const uint8_t PPIC%d[560] = {%s};'%(i,','.join(map(str,d)))); pp[i]='{0,%s}'%','.join(str(c565(c)) for c in list(pal)+[pal[0]]*(15-len(pal)))
order=['p_mag','p_load','p_barrel','p_rounds','p_trig','p_stock','p_sil']
out.append('static const uint8_t *const PPIC[7] = {%s}; static const uint16_t PPAL[7][16] = {%s};'%(','.join('PPIC%d'%i for i in range(7)),','.join(pp)))
open('game/src/arms.h','w').write('\n'.join(out)+'\n'); print(len(SL),'slabs',len(SHEET),'sheets')
# the game keeps these at five bits a dot (3413 bytes a sheet, the way of gen/pack.py): run that step again after making new sheets
