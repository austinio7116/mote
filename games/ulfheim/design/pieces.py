# The pieces of land. Each is 96 x 96, roads leave through the middle of a side. Picture: assets/pieces.png, one byte a pixel: 6 bits colour, 2 bits height.
import os,sys; H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_); os.chdir(H_)
from lib import *; import re
N=96; LH=12; UP=24; NAMES='NESW'; EDGE=dict(N=(48,-3),E=(99,48),S=(48,99),W=(-3,48))
P=[]
def piece(name,roads,h2=(),h3=(),ice=(),trees=(),hall=0): P.append(dict(name=name,roads=roads,h2=h2,h3=h3,ice=ice,trees=trees,hall=hall))
# roads: side -> the points between the edge and the place where the roads meet (the last point, the same for all of them)
piece('hall',dict(S=[(48,84),(48,70),(48,58)]),h2=[(10,58,16,20),(88,30,14,18)],trees=[(84,78),(77,83),(90,86),(16,90),(8,87)],hall=1)
piece('straight',dict(N=[(48,20),(42,48)],S=[(50,78),(42,48)]),h2=[(80,46,21,40)],h3=[(84,44,14,24)],trees=[(12,28),(18,34),(10,76)])
piece('hairpin',dict(N=[(48,14),(74,24),(76,42),(48,50)],S=[(48,84),(22,74),(20,56),(48,50)]),h2=[(24,26,22,20),(74,76,20,16)],h3=[(20,24,13,11)],trees=[(88,20),(8,88)])
piece('shelf',dict(W=[(22,54),(48,62)],E=[(76,56),(48,62)]),h2=[(48,24,50,21)],h3=[(34,20,30,12)],trees=[(14,84),(22,88),(80,84)])
piece('gully',dict(W=[(18,42),(48,38)],E=[(78,42),(48,38)]),h2=[(46,82,50,17),(20,14,20,11)],trees=[(80,20),(72,16),(86,24)])
piece('north east',dict(N=[(48,24),(58,44)],E=[(76,50),(58,44)]),h2=[(24,60,24,38)],h3=[(20,64,15,24)],trees=[(80,18),(86,24),(74,82)])
piece('north east lake',dict(N=[(46,30),(40,56),(58,60)],E=[(80,54),(58,60)]),h2=[(78,22,18,18)],ice=[(46,84,30,9)],trees=[(12,30),(18,40),(10,50)])
piece('north west',dict(N=[(48,24),(38,44)],W=[(20,50),(38,44)]),h2=[(74,58,22,38)],h3=[(78,60,14,25)],trees=[(14,18),(20,24),(16,80)])
piece('north west loop',dict(N=[(50,18),(70,34),(62,62),(40,62)],W=[(16,50),(40,62)]),h2=[(24,22,20,18),(82,82,14,12)],h3=[(20,20,12,9)],trees=[(88,20),(30,88),(22,84)])
piece('south east',dict(S=[(48,76),(56,56)],E=[(78,48),(56,56)]),h2=[(30,26,31,24)],h3=[(26,22,21,13)],trees=[(80,80),(86,74),(12,78)])
piece('south east sweep',dict(S=[(46,78),(26,62),(34,34),(58,32)],E=[(80,42),(58,32)]),h2=[(74,76,20,18)],h3=[(76,76,13,11)],trees=[(10,20),(16,14),(86,16),(8,84)])
piece('south west',dict(S=[(48,76),(40,56)],W=[(18,48),(40,56)]),h2=[(66,28,30,25)],h3=[(70,24,21,14)],trees=[(14,80),(20,86),(82,80)])
piece('south west lake',dict(S=[(52,78),(66,58),(50,38)],W=[(20,44),(50,38)]),h2=[(80,20,16,16)],ice=[(26,78,18,11)],trees=[(14,20),(20,14),(88,70),(84,80)])
piece('tee north',dict(W=[(24,50),(48,52)],E=[(74,50),(48,52)],N=[(48,24),(48,52)]),h2=[(48,82,44,14),(18,20,17,14)],h3=[(48,82,30,8)],trees=[(80,20),(74,26)])
piece('tee east',dict(N=[(46,24),(44,48)],S=[(46,74),(44,48)],E=[(74,48),(44,48)]),h2=[(16,48,17,42)],h3=[(13,48,11,27)],trees=[(78,18),(84,24),(80,80)])
piece('tee south',dict(W=[(24,48),(48,50)],E=[(74,48),(48,50)],S=[(48,76),(48,50)]),h2=[(48,20,46,17)],h3=[(50,17,32,10)],trees=[(14,82),(80,84),(86,78)])
piece('tee west',dict(N=[(50,24),(52,48)],S=[(50,74),(52,48)],W=[(22,48),(52,48)]),h2=[(82,48,16,42)],h3=[(85,48,10,27)],trees=[(14,18),(20,24),(14,82)])
piece('crossroads',dict(N=[(48,24),(48,48)],E=[(74,48),(48,48)],S=[(48,74),(48,48)],W=[(22,48),(48,48)]),h2=[(18,20,18,16),(78,78,18,16)],h3=[(78,78,11,9)],trees=[(82,16),(14,80)])
piece('straight pass',dict(N=[(48,24),(54,50)],S=[(46,76),(54,50)]),h2=[(18,48,19,40),(88,24,10,16)],h3=[(15,50,12,24)],trees=[(80,72),(86,80),(78,84)])
piece('switchback',dict(W=[(14,46),(28,26),(48,46)],E=[(84,50),(70,72),(48,46)]),h2=[(74,26,22,20),(22,76,22,16)],h3=[(76,24,14,11)],trees=[(8,16),(52,88)])
piece('end north',dict(N=[(48,22),(48,44)]),h2=[(18,54,18,34),(80,54,16,34)],h3=[(16,56,11,20)],trees=[(44,80),(52,86),(58,78)])
piece('end east',dict(E=[(76,48),(54,48)]),h2=[(26,48,26,42)],h3=[(22,48,17,27)],trees=[(80,16),(86,80),(78,84)])
piece('end south',dict(S=[(48,76),(48,56)]),h2=[(48,24,46,21)],h3=[(48,20,32,12)],trees=[(12,72),(18,80),(84,76)])
piece('end west',dict(W=[(20,48),(42,48)]),h2=[(72,48,24,42)],h3=[(76,48,15,27)],trees=[(12,16),(18,80),(10,84)])
# no road: these fill a gap in the middle of the land
piece('plain high',{},h2=[(48,50,36,30)],h3=[(48,44,22,17)],trees=[(10,14),(84,86),(12,84)])
piece('plain wood',{},h2=[(22,30,18,20),(72,66,22,18)],trees=[(50,20),(57,26),(66,18),(74,26),(20,70),(28,78),(36,70),(84,38)])
piece('plain lake',{},h2=[(76,24,20,17)],h3=[(78,22,12,10)],ice=[(38,62,26,15)],trees=[(12,20),(18,28),(86,80),(78,86)])
def spr():
    from PIL import Image
    im=Image.open('../assets/sprites.png'); pal=np.array(im.getpalette(),float).reshape(-1,3); a=np.array(im); S={}
    for l in open('../assets/sprites.txt'):
        n,*v=l.split(); x,y,w,h,ox,oy=map(int,v); q=a[y:y+h,x:x+w]; S[n]=(pal[q],q>0,ox,oy)
    return S
def make(i,p,S):
    n=N+8; sd=i*13+3; HT=np.ones((N,N),int); y,x=np.mgrid[0:N,0:N]; nz=(vnoise(N,N,9,sd)-.5)*6+(vnoise(N,N,3.5,sd+1)-.5)*2.2
    for lv,B in ((2,p['h2']),(3,p['h3'])):
        for cx,cy,rx,ry in B: q=((np.abs(x-cx)/rx)**3+(np.abs(y-cy)/ry)**3)**(1/3); HT[(q-1)*min(rx,ry)+nz<0]=lv
    for cx,cy,rx,ry in p['ice']: q=((np.abs(x-cx)/rx)**2.4+(np.abs(y-cy)/ry)**2.4)**(1/2.4); HT[(q-1)*min(rx,ry)+nz<0]=0
    d=np.full((N,N),99.); arms={}
    for s,pts in p['roads'].items():
        c=spline([EDGE[s]]+pts,24); l=np.concatenate([[0],np.cumsum(np.hypot(*np.diff(c,axis=0).T))]); t=np.linspace(0,l[-1],12); arms[s]=(np.interp(t,l,c[:,0]),np.interp(t,l,c[:,1]),l[-1])
        for a,b in zip(c[:-1],c[1:]):
            v=b-a; m=v@v+1e-9; t=np.clip(((x-a[0])*v[0]+(y-a[1])*v[1])/m,0,1); d=np.minimum(d,np.hypot(x-a[0]-t*v[0],y-a[1]-t*v[1])-8)
    n2=vnoise(N,N,4,sd+5,2.2); n3=vnoise(N,N,1.6,sd+6); n1=vnoise(N,N,11,sd+7,5); edge=np.minimum(np.minimum(x,95-x),np.minimum(y,95-y)); d+=(n3-.5)*2*(edge>1); HT[(d<4)&(HT!=1)]=1
    C={0:hx('163a5c 1e5276 2a7090 4ca0b0'),1:hx('465c8a 587299 6a88ae 8aa6c8'),2:hx('7892ba 94b0d0 a8c4de c8dcee'),3:hx('a8c2de ccdff0 e0eef8 ffffff')}; T=np.zeros((N,N,3)); v=n1*.72+n2*.28
    for lv,c in C.items(): c=np.array(c,float); m=HT==lv; T[m]=c[1]; T[m&(v>.58)&(edge>5)]=c[2]*.5+c[1]*.5
    r=np.random.RandomState(sd)
    for _ in range(62):
        a,b,l=r.randint(2,86),r.randint(1,94),r.randint(2,7); lv=HT[b,a]
        if lv and (HT[b,a:a+l]==lv).all(): T[b,a:a+l]=C[lv][3]; T[b+1,a+1:a+l+1]=C[lv][0]
    rm=(d<0)&(HT==1); rc=np.array(hx('3a344e 4a4260 5a5270 6e6684'),float); T[rm]=rc[np.clip((n2*2.4+n3*1.6-.3).astype(int),0,3)][rm]; T[(d>=0)&(d<1.3)&(HT==1)]=(176,200,224); T[(d>=-1.1)&(d<0)&(HT==1)]=(52,48,76)
    sh=np.zeros((N,N),bool)
    for k in range(1,16):
        up=np.zeros_like(HT); up[k//2:,k:]=HT[:N-k//2,:N-k]; sh|=(up-HT)*LH*.9>k
    T[sh]=T[sh]*np.array([.56,.6,.76])
    for dy,dx in ((1,0),(0,1),(0,-1)):
        nb=np.pad(HT,1,constant_values=1)[1+dy:N+1+dy,1+dx:N+1+dx]; e=(nb<HT)&(HT>1); T[e]=T[e]*.35+np.array([236,248,255])*.65
    out=np.zeros((N+UP,N,3)); lab=np.full((N+UP,N),-1); fr=np.array(hx('1c1c38 2c2c50 403e68 5a5884 8480a8'),float); f=np.zeros(N); a=0
    while a<N: w=r.randint(2,6); lv=r.randint(0,4); f[a:a+w]=lv; f[a]=min(lv+1,4); a+=w
    for wx in range(N):
        for wy in range(N):
            h=HT[wy,wx]; sy=UP+wy-(h-1)*LH; 
            if sy<N+UP: out[sy,wx]=T[wy,wx]; lab[sy,wx]={0:0,1:0,2:1,3:2}[h]      # 3 is a cliff face: nothing can stand there
            fl=HT[wy+1,wx] if wy<95 else min(h,1)
            if fl<h:
                DD=(h-fl)*LH; drip=1+int(n2[wy,wx]*3.2)
                for k in range(1,DD+1):
                    if sy+k>=N+UP: break
                    q=f[(wx+wy//3)%N]+(1 if k<DD*.35 else 0)-(1 if k>DD*.75 else 0)-((k+int(n1[wy,wx]*9))%6==0); c=fr[int(np.clip(q,0,4))]
                    if k<=drip and h>0: c=np.array([[150,178,212],[112,140,182]][k==drip],float)*(1 if h>1 else .84)
                    elif k>=DD-1 and h>1: c=np.array([90,112,156],float)
                    out[sy+k,wx]=c; lab[sy+k,wx]=3
    cells=np.zeros((8,8),int)
    for j in range(8):
        for k in range(8):
            q=HT[j*12:j*12+12,k*12:k*12+12]; dd=d[j*12:j*12+12,k*12:k*12+12]; lv=np.bincount(q[2:-1,1:-1].ravel(),minlength=4).argmax()
            cells[j,k]=0 if lv==0 or (q[2:-1,1:-1]!=lv).mean()>.1 else lv
            if (dd<0).mean()>.42: cells[j,k]=4
            elif dd[3:].min()<-1.5 or (dd<0).mean()>.12: cells[j,k]=0
    for a,b in sorted(p['trees'],key=lambda t:t[1]):
        h=HT[b,a]; c,m,ox,oy=S[f'pine{(a+b)%3}']; X0,Y0=a+ox,b+UP-(h-1)*LH+oy
        for j in range(-1,3):
            for k in range(-3,7):
                if 0<=a+k<N and 0<=b+j<N and (k-2)**2/16+j*j/3<1: out[min(b+j+UP-(h-1)*LH,N+UP-1),a+k]*=.68
        for j in range(m.shape[0]):
            for k in range(m.shape[1]):
                if m[j,k] and 0<=X0+k<N and 0<=Y0+j<N+UP: out[Y0+j,X0+k]=c[j,k]; lab[Y0+j,X0+k]=max(lab[Y0+j,X0+k],0)
        cells[b//12,a//12]=0
    if p['hall']: cells[1:6,1:7]=np.where(cells[1:6,1:7]==4,4,0)
    road=np.zeros((N+UP,N),bool); road[UP:]=rm&~sh; road&=lab==0; return out,lab,road,cells,arms
def skirt():                                              # the cliff under an open southern edge
    r=np.random.RandomState(5); o=np.zeros((40,N,3)); a=np.zeros((40,N),bool); fr=np.array(hx('1c1c38 2c2c50 403e68 5a5884 8480a8'),float); x=0; n=vnoise(40,N,9,4); dl=22+(vnoise(1,N,7,8)[0]*22).astype(int)
    while x<N:
        w=r.randint(3,8); lv=r.randint(0,4)
        for i in range(x,min(N,x+w)):
            for k in range(40):
                q=lv+(i==x)+(k<8)-(k>18)-((k+int(n[k,i]*9))%7==0); c=fr[int(np.clip(q,0,4))]*max(.22,1-k/44); 
                if k<2+(i*7%3): c=np.array([126,150,188],float)
                if k<dl[i]: o[k,i]=c; a[k,i]=1
        x+=w
    return o,a
if __name__=='__main__':
    from PIL import Image
    S=spr(); R=[make(i,p,S) for i,p in enumerate(P)]; so,sa=skirt(); px=np.concatenate([o[l>=0] for o,l,_,_,_ in R]); rd=np.concatenate([o[r] for o,_,r,_,_ in R])
    def km(a,k):
        im=Image.fromarray(a[:len(a)//64*64].reshape(-1,64,3).clip(0,255).astype('uint8')); q=im.quantize(k,method=0,kmeans=2,dither=0); return np.array(q.getpalette()[:k*3],float).reshape(-1,3)
    rp=km(rd,6); gp=km(np.concatenate([px,so[sa]]),57); pal=np.concatenate([[[0,0,0]],gp,rp]); nn=lambda a,lo,hi:lo+np.argmin(((a.reshape(-1,1,3)-pal[None,lo:hi])**2).sum(2),1).reshape(a.shape[:2]); W=6*N; rows=(len(P)+5)//6; at=np.zeros((rows*(N+UP)+40,W),'uint8'); tx=[]
    for i,(o,l,r,c,arms) in enumerate(R):
        q=nn(o,1,58); q[r]=nn(o,58,64)[r]; q=np.where(l>=0,q|np.maximum(l,0)<<6,0); y,x=i//6*(N+UP),i%6*N; at[y:y+N+UP,x:x+N]=q
        tx.append(f'{P[i]["name"].replace(" ","_")} {x} {y} {"".join(str(v) for v in c.ravel())} '+' '.join(f'{s}:{L:.1f}:'+','.join(f'{a:.0f}/{b:.0f}' for a,b in zip(X_,Y_)) for s,(X_,Y_,L) in arms.items()))
    at[-40:,:N]=np.where(sa,nn(so,1,58),0)
    im=Image.fromarray(at,'P'); im.putpalette([int(v) for k in range(4) for c in pal for v in c]); im.save('../assets/pieces.png'); open('../assets/pieces.txt','w').write('\n'.join(tx)+'\n'); print(len(P),'pieces')
    v=Image.fromarray(at,'P'); v.putpalette([int(x) for k in range(4) for c in pal for x in c]); v=v.convert('RGB').crop((0,0,W,at.shape[0])); v.resize((W*3,at.shape[0]*3),0).save(os.environ['SP']+'/b/pieces.png')
