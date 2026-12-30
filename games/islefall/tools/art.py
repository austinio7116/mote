# the logo and the four small pictures of the places (needs f/pl_0..2.png)
import numpy as np
from PIL import Image,ImageDraw,ImageFont,ImageFilter
K=4; W,H=124*K,34*K; f=ImageFont.truetype('/usr/share/fonts/truetype/lato/Lato-Black.ttf',27*K)
T='ISLEFALL'; w=[f.getlength(c) for c in T]; gap=.6*K; tot=sum(w)+gap*7; sx=(W-3*K)/tot
m=Image.new('L',(int(tot)+4,H),0); d=ImageDraw.Draw(m); x=0
for c,a in zip(T,w): d.text((x,1*K),c,font=f,fill=255); x+=a+gap
m=m.resize((int((tot+4)*sx),H),Image.LANCZOS); M=np.zeros((H,W)); a=np.asarray(m)/255.; b=np.argwhere(a>.5); y0,y1=b[:,0].min(),b[:,0].max()+1; a=a[y0:y1]; hh=a.shape[0]; oy=3*K; M[oy:oy+hh,K:K+a.shape[1]]=a[:,:W-K]
down=lambda q:q.reshape(34,K,124,K).mean((1,3)); face=down(M)>.5
im=np.zeros((34,124,3)); al=np.zeros((34,124),bool)
for k in range(4,0,-1):
    s=np.zeros_like(face); s[k:,:]=face[:-k,:]; im[s]=[(38,42,62),(38,42,62),(70,78,108),(70,78,108)][k-1] if k<5 else 0; al|=s
Y=np.mgrid[0:34,0:124][0]; t=np.clip((Y-3)/(hh/K),0,1); r=np.random.RandomState(3); tone=np.where((t<.42)[...,None],[250,246,232],np.where((t<.72)[...,None],[226,214,192],[196,176,158])); up=face&~np.roll(face,1,0); im[face]=tone[face]; im[up]=[255,255,250]; lo=face&~np.roll(face,-1,0); im[lo]=[150,128,120]; al|=face
Image.fromarray(np.dstack([im,al*255.]).astype(np.uint8)).save('game/assets/logo_a.png')
P=[Image.open(f'f/pl_{k}.png').convert('RGB').crop((8,26,120,111)).resize((29,22),Image.LANCZOS) for k in range(3)]; S=Image.new('RGB',(116,22))
for k in range(3): S.paste(P[k],(k*29,0))
q=np.zeros((22,29,3),np.uint8); A=[np.asarray(p) for p in P]
for y in range(22):
    for x in range(29): q[y,x]=A[min(2,max(0,int((x+(y-11)*.45)//9.7)))][y,x]
S.paste(Image.fromarray(q),(87,0)); S.save('game/assets/places.png')
