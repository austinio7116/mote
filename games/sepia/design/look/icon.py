# The launcher icon, 60 x 60. icon.py work-folder [letter]: draws every version side by side, or writes the chosen one to icon.png.
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import pickle,math,numpy as np; from multiprocessing import Pool; from PIL import Image; from scipy import ndimage as ni
import creat as K, things as T, opts as O
W=sys.argv[1]; D=pickle.load(open(W+'/scene.pkl','rb')); b=pickle.load(open(W+'/floors.pkl','rb'))['mix7'].astype(float); g=b.mean(-1,keepdims=True); D['coral']=np.roll(np.clip((g+(b-g)*1.2)*.7,0,255),(-28,-88),(0,1))      # the game's reef, deeper, as the light on the coat would bleach it, and moved so that the tubes fall on the head
N=60; Y,X=np.mgrid[0:N,0:N].astype(float); C=lambda *a:np.array(a,float)
def mixc(a,b,k): k=np.asarray(k,float)[...,None]; return a*(1-k)+b*k
def tile(n,x=X,y=Y): return D[n][np.round(y).astype(int)%112,np.round(x).astype(int)%112].astype(float)
def water(top=C(150,240,226),mid=C(26,146,176),low=C(14,48,112),rays=1.):
    u=Y/59; o=np.where((u<.5)[...,None],mixc(top,mid,np.clip(u*2,0,1)),mixc(mid,low,np.clip(u*2-1,0,1)))
    q=np.degrees(np.arctan2(X-14,Y+26)); r=sum(np.clip(np.cos((q-c)*w),0,1)**p*a for c,w,p,a in ((-12,.30,3,.35),(9,.22,4,.5),(26,.34,3,.42),(40,.28,4,.35)))
    return mixc(o,C(236,255,240),np.clip(r*(1-u*1.05)*rays,0,.7))
def ground(o,n,top,x0=0,shade=1.):                         # a bank of sea bed along the bottom, its edge catching the light
    for x in range(N):
        for y in range(int(top[x]),N):
            d=y-int(top[x]); c=tile(n,C(x+x0),C(y))*shade; c=mixc(c,C(250,255,230),.45 if d==0 else .18 if d==1 else 0); o[y,x]=mixc(c,C(8,22,72),min(.62,d*.045))
    return o
def shade(c,v):                                            # v 0..1: the coat's colour, down to blue in the dark, up to a brighter shade of itself in the light
    v=np.asarray(v,float); hi=np.clip(c*1.45+C(34,34,20),0,255); lo=mixc(C(20,14,66),c,np.clip(.10+v/.55*.90,0,1)); return np.where((v<.55)[...,None],lo,mixc(mixc(c,hi,np.clip((v-.55)/.30,0,1)),C(255,255,236),np.clip((v-.84)*2.6,0,.42)))
EYE=K.hx('8c3c10 e88c20 ffc83c fff4a8')
def beast(o,ix,coat,rim=C(210,255,246),halo=.30,eye=None,shadow=False):
    k=ix[...,0]; n=ix[...,1]; b=k>0; sh=np.roll(np.roll(b,3,0),2,1)&~b; sh[:3]=0; o[sh]=mixc(o[sh],C(6,12,54),.45 if shadow else 0)
    edge=ni.binary_dilation(b)&~b; o[edge]=mixc(o[edge],C(8,10,48),.72)
    body=k==1; o[body]=shade(coat,n/14)[body]; fin=k==2; o[fin]=shade(np.clip(coat*1.12+C(14,16,16),0,255),n/14*.95+.05)[fin]
    up=b&~np.roll(b,1,0)&(k<3); up[0]=0; o[up]=mixc(o[up],rim,halo+.12)
    if eye:                                                # the eye, drawn by hand: gold, darker above, with the cuttlefish's bent pupil and one glint
        ex,ey,r=eye; d=np.hypot(X-ex,Y-ey); o[d<r+1.7]=mixc(o[d<r+1.7],C(14,8,40),.9); o[(d>=r+1.7)&(d<r+2.8)&b]=mixc(o[(d>=r+1.7)&(d<r+2.8)&b],C(255,240,210),.35)
        g=d<r; u=np.clip((Y-ey)/r*.5+.5,0,1)[g]; o[g]=mixc(C(224,104,20),C(255,226,96),u); bx=(X-ex)/r; w=(np.abs((Y-ey)/r-.02+.24*np.cos(bx*8.2))<(.25 if r>4 else .3))&(np.abs(bx)<.80); o[w]=C(14,8,34)
        gx,gy=int(round(ex-r*.45)),int(round(ey-r*.55)); o[gy:gy+2,gx:gx+(2 if r>4 else 1)]=255; return o
    e=k==3; o[e]=np.array(EYE,float)[np.clip(n[e],0,3)]; o[k==4]=C(12,8,34); o[k==5]=C(255,255,255); return o
def put(o,p,x,y,sh=True):
    a=p[...,3]>0; h,w=a.shape
    for g,(dx,dy) in ((1,(2,3)),(0,(0,0))):
        for j in range(h):
            for i in range(w):
                q,r=y+j+dy,x+i+dx
                if a[j,i] and 0<=q<N and 0<=r<N: o[q,r]=mixc(o[q,r],C(6,12,54),.4) if g else p[j,i,:3]
    return o
def bubbles(o,L):
    for x,y,r in L:
        d=np.hypot(X-x,Y-y); k=np.abs(d-r)<.6; o[k]=mixc(o[k],C(230,255,255),.75); q=(d<r-.5); o[q]=mixc(o[q],C(190,244,250),.25); 
        if 0<=int(y-r/2)<N: o[int(y-r/2),int(x-r/2)]=255
    return o
def two(a,b,at,soft=1.6):                                  # the coat changing: one ground's colours washing over the other's
    e=at+2.2*np.sin(Y*.42)+1.2*np.sin(Y*1.1+1); k=np.clip((X-e)/soft+.5,0,1); c=mixc(tile(a),tile(b),k); g=np.exp(-((X-e)/1.1)**2); return mixc(c,C(255,250,214),g*.62)
def pearl(scale):
    ss=4; n=int(24/scale); K.N=n; K.SS=ss; yy,xx=np.mgrid[0:n*ss,0:n*ss]; K.PX=((xx+.5)/ss-n/2)*scale; K.PY=((yy+.5)/ss-n/2)*scale; return O.pearl('G',2)
def A():                                                   # the whole cuttlefish from the title, changing coat over the reef
    o=water(); t=48+2.2*np.sin(np.arange(N)*.17+1)+1.0*np.sin(np.arange(N)*.45); o=ground(o,'sand',t); return bubbles(beast(o,T.big(3,(N,1.55,0,3)),two('coral','weed',30),eye=(14.6,26.2,3.1)),[(7,8,2.2),(13,4,1.2),(4,14,1.1)])
def B():                                                   # close up: the face, that eye, the coat turning from coral to weed behind it
    o=water(rays=1.1); return bubbles(beast(o,T.big(5,(N,.86,-17,-1.5)),two('coral','weed',39),eye=(21.5,28.4,5.6)),[(6,8,2.4),(12,3,1.3),(5,52,1.4),(10,47,2.1)])
def Cc():                                                  # the face, and the pearl it has come for
    o=water(C(150,240,226),C(30,130,186),C(18,38,110),1.1); t=48+1.6*np.sin(np.arange(N)*.2); o=ground(o,'weed',t); o=beast(o,T.big(5,(N,1.0,-9,8.5)),two('coral','sand',36)*np.where(X>36,.80,1.)[...,None],eye=(14.6,18.6,4.8)); return bubbles(put(o,pearl(.92),17,33),[(4,34,1.9),(8,40,1.1)])
V=dict(A=A,B=B,C=Cc)
def one(k): return np.clip(V[k](),0,255).astype(np.uint8)
if __name__=='__main__':
    if len(sys.argv)>2: Image.fromarray(one(sys.argv[2])).save(os.path.dirname(os.path.abspath(__file__))+'/../../icon.png'); sys.exit()
    with Pool(4) as p: R=p.map(one,V)
    o=Image.new('RGB',(3*380+20,470),(24,26,34)); from PIL import ImageDraw,ImageFont; d=ImageDraw.Draw(o); ft=ImageFont.load_default(28)
    for i,(k,a) in enumerate(zip(V,R)): im=Image.fromarray(a); o.paste(im.resize((360,360),0),(20+i*380,20)); o.paste(im,(320+i*380,396)); d.text((24+i*380,396),k,fill=(255,255,255),font=ft); d.text((130+i*380,404),'actual size:',fill=(150,156,170),font=ImageFont.load_default(18))
    o.save(W+'/icons.png')
