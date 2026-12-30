# B: the last light. Tarred timber houses with lamps in the windows, a red sky, long shadows, land already blue
exec(open('gen/people.py').read())
HZS,HZA=(252,160,100),(118,100,150); SAZ,SEL=-0.55,.24
LIT=np.array([1.60,1.10,.82]); SHADE=[.62,.60,.86]; SHADE_ADD=np.array([10,10,24.])
g=tones(norm(fbm(5,3,3)),[(74,92,70),(84,102,74),(94,112,78)],[.3,.75]); g=strokes(g,150,5,[(108,126,86),(70,88,68),(120,132,90)],(3,6)); add('G0',g)
h=tones(norm(fbm(7,13,3)),[(84,86,80),(96,96,84),(108,104,88)],[.3,.8]); h=strokes(h,170,6,[(136,122,94),(74,80,76),(120,112,92)],(3,7)); add('G1',h)
p=tones(norm(fbm(6,21,3)),[(104,92,86),(114,102,94),(122,110,100)],[.25,.75]); r=rng(22)
for i in range(30): x,y=r.randint(0,63,2); p[y,x:x+2]=C(138,126,114); p[(y+1)%64,x:x+2]=C(88,78,74)
add('G2',p); add('G3',tones(norm(fbm(3,31,2,cy=9)),[(150,132,112),(162,142,118),(172,152,126)],[.3,.75]))
add('G4',rock([(82,82,92),(94,94,102),(108,104,108),(98,92,98)],41,.6))
b=planks([(108,92,80),(98,84,74),(116,100,86)],8,51,.45,False); add('G5',b)
f=flat((92,80,66)); 
for x in range(0,64,8): f[:,x:x+3]=C(140,128,84); f[:,x+3:x+4]=C(110,98,70); f[:,x+6:x+8]=C(68,58,54)
add('G6',strokes(f,70,61,[(164,148,96),(122,112,78)],(2,4),.6))
q=tones(norm(fbm(5,71,3)),[(70,64,58),(82,74,64),(92,82,68)],[.3,.7]); r=rng(72)
for i in range(110): x,y=r.randint(0,63,2); q[y,x:x+2]=C(*[(120,92,66),(104,80,62),(60,58,56)][r.randint(3)])
add('G7',q)
v=norm(fbm(4,81,2,cy=10)); add('SEA',tones(v,[(54,62,96),(66,72,106),(92,86,116),(170,120,110)],[.42,.8,.95]),shade=[.72,.72,.8])
LAMP=[(255,232,150),(252,190,88),(222,132,58)]
w=foot(planks([(82,66,58),(74,60,54),(92,74,64)],8,101,.5)); add('WALL',w)
WF=(150,126,104)
def lamp(b,c): i=glass(b.copy(),(0,0,0),(0,0,0),LAMP); g=np.zeros((N,N),bool); g[WY0:WY1,WX0:WX1]=1; a=np.ones((N,N)); i,a=bars(i,a,(70,46,36)); w_=(WX1-WX0)//2; g[WY0:WY1,WX0+w_-1:WX0+w_+1]=0; h_=int(WY0+(WY1-WY0)/2); g[h_,WX0:WX1]=0; return frame(i,WX0,WX1,WY0,WY1,c),g
def wino(b,c): i=frame(b.copy(),WX0,WX1,WY0,WY1,c); a=hole(i); i,a=bars(i,a,c); return alpha(i,a)
def door(b,c,d,s): i=b.copy(); i[DY0-3:DY0,DX0-3:DX1+3]=C(*c); i[DY0:,DX0-3:DX0]=C(*c)*.9; i[DY0:,DX1:DX1+3]=C(*c)*.7; return doorleaf(i,d,s),alpha(i,hole(i,True))
x,gl=lamp(w,WF); add('WIN',x,gl); add('WINO',wino(w,WF)); d,o=door(w,WF,(128,58,44),5); add('DOOR',d); add('DOORO',o)
b=foot(planks([(132,62,48),(120,56,46),(142,70,52)],6,111,.6)); add('WALL2',b); WW=(196,180,160); x,gl=lamp(b,WW); add('WIN2',x,gl); add('WINO2',wino(b,WW)); d,o=door(b,WW,(66,62,70),6); add('DOOR2',d); add('DOORO2',o)
i=foot(planks([(196,140,86),(184,130,80),(206,150,94)],8,121,.7),.75,5); add('IN',i); add('INWIN',wino(i,(120,82,56))); _,o=door(i,(120,82,56),(0,0,0),7); add('INDOOR',o)
add('FLOOR',planks([(150,104,68),(138,96,64),(160,112,72)],8,131,.6)); rf=slates([(86,74,76),(76,68,74),(96,82,82)],6,6,141,.6); add('ROOF',rf); add('FLAT',planks([(92,82,80),(84,76,76)],8,151,.6))
t=planks([(180,136,92),(166,124,84),(192,148,102)],10,161,.5,False); t[:,4:8]=C(146,106,70); t[:,8]*=.6; t[:,56:60]=C(146,106,70); t[:,60]*=.6; add('PLANK',t)
add('CLIFF',rock([(80,78,92),(92,90,102),(106,102,110),(118,110,112)],171,.6))
for _k in range(len(T)):
    if T[_k][0] in('G0','G1','G2','G3','G4','G5','G6','G7'): T[_k]=(T[_k][0],np.clip(T[_k][1]*np.array([1.22,1.16,1.16]+[1]*(T[_k][1].shape[2]-3)),0,255),*T[_k][2:])
PN=[(34,44,48),(44,58,56),(58,74,64),(82,92,72)]
add('T0',tree('pine',PN,(74,56,50),1)); add('T1',tree('pine',PN,(74,56,50),22)); add('T2',tree('bare',[(80,70,64)],(84,70,68),3)); add('T3',tree('oak',[(44,46,48),(62,66,58),(84,84,64),(112,102,72)],(70,56,52),9)); add('T4',tree('bare',[(80,70,64)],(84,70,68),14))
add('BUSH',tree('bush',[(40,48,50),(56,68,60),(76,86,68),(102,102,74)],(70,54,44),4)); add('TUFT',tree('tuft',[(112,122,88),(136,140,98),(90,102,78)],(0,0,0),5)); add('ROCK',tree('rock',[(62,62,76),(88,88,98),(112,108,114),(134,126,126)],(0,0,0),6))
add('P0',person((106,116,134),(92,90,104),(44,38,40),(200,150,122),(236,196,96),(70,74,88),(118,96,74),'jacket',1))
add('P1',person((250,240,214),(122,142,186),(38,34,38),(190,146,122),(232,226,214),(74,68,80),(96,86,82),'coat',2,(255,196,96)))
add('P2',person((250,140,70),(126,146,176),(42,36,36),(176,126,100),(120,200,196),(112,68,56),(84,78,74),'hood',3))
add('P3',person((112,214,208),(118,146,190),(42,38,38),(204,160,132),(240,100,66),(92,96,92),(70,68,72),'armour',4,(255,176,80)))
add('SW',swatches([(48,48,58),(76,78,92),(122,124,138),(168,170,180),(124,84,56),(158,112,74),(92,62,46),(44,38,38),(236,196,96),(238,206,110),(96,102,82),(66,70,62),(214,208,200),(32,32,40),(190,72,52),(130,170,200)]))
def pano(c,s,o,cy): return fbm(c,s,o,cy=cy,n=72,m=512)
Y=np.arange(72)[:,None]/71.; el=(1-Y)*np.ones((72,512)); X=np.arange(512)[None]; d=np.abs((X-SAZ*81.487+256)%512-256)/256.; near=np.clip(1-d*1.5,0,1)*np.ones((72,512))
hot=mix(C(255,206,120),C(240,112,78),np.clip(el*2.8,0,1)); hot=mix(hot,C(150,70,104),np.clip(el*2.4-.7,0,1)); hot=mix(hot,C(70,54,110),np.clip(el*2.-1.0,0,1)); cold=mix(C(150,96,128),C(70,66,118),np.clip(el*2.2,0,1)); cold=mix(cold,C(34,38,84),np.clip(el*1.6-.6,0,1)); sk=mix(cold,hot,near**.8)
cl=norm(pano(5,201,4,5)*.65+pano(12,207,3,12)*.35); den=np.clip((cl-.50-.12*(el))*5,0,1); lo=np.roll(den,-2,0); under=np.clip(den-np.roll(den,-3,0),0,1); body=mix(C(86,58,100),C(52,42,84),el); sk=sk*(1-den[...,None]*.85)+body*den[...,None]*.85; sk+=under[...,None]*(C(150,60,20)*near[...,None]+C(50,20,30))
s2=((X-SAZ*81.487+256)%512-256)**2/36.+((Y*71-57))**2/36.; sk[s2<1]=C(255,244,200); k=np.clip(1-np.sqrt(s2)/5,0,1)*(s2>=1); sk+=k[...,None]**2*C(90,70,30)
SKYIM=np.round(np.clip(sk,0,255)/5)*5
CONF=['#define SUN_AZ %.3ff'%SAZ,'#define SUN_EL %.3ff'%SEL,'#define HAZE_SUN MOTE_RGB565(%d,%d,%d)'%HZS,'#define HAZE_AWAY MOTE_RGB565(%d,%d,%d)'%HZA,'#define HAZE_NEAR 20.0f','#define HAZE_FAR 760.0f','#define HAZE_MOST 23','#define SH_R 18','#define SH_G 20','#define SH_B 27']

CONF+=['#define STORM_%s MOTE_RGB565(%d,%d,%d)'%((k,)+v) for k,v in zip('ABC',((60, 40, 84), (70, 46, 92), (150, 84, 104)))]

CONF+=['#define MAN_MIN 1.00f']
