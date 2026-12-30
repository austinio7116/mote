# C: white rock and concrete. An old sea fort on a chalk island, noon light, black shadows, everything pale so that people stand out dark
exec(open('gen/people.py').read())
HZS,HZA=(226,232,232),(158,198,220); SAZ,SEL=2.45,.80
LIT=np.array([1.06,1.05,1.0]); SHADE=[.42,.48,.60]; SHADE_ADD=np.array([6,8,14.])
g=tones(norm(fbm(5,3,3)),[(176,166,112),(188,176,120),(198,186,130)],[.3,.75]); g=strokes(g,150,5,[(212,200,146),(160,152,102),(146,146,98)],(2,5)); add('G0',g)
h=tones(norm(fbm(6,13,3)),[(116,128,82),(130,140,88),(146,150,96)],[.3,.75]); h=strokes(h,170,6,[(160,162,106),(100,114,76),(176,168,112)],(2,5)); add('G1',h)
p=tones(norm(fbm(5,21,3)),[(214,206,188),(224,217,200),(232,226,210)],[.25,.7]); r=rng(22)
for i in range(30): x,y=r.randint(0,63,2); p[y,x:x+2]=C(240,236,224); p[(y+1)%64,x:x+2]=C(192,184,168)
add('G2',p); add('G3',tones(norm(fbm(3,31,2,cy=9)),[(224,214,188),(232,223,198),(238,230,208)],[.3,.75]))
add('G4',rock([(204,200,188),(216,212,200),(226,222,210),(194,190,180)],41,.6))
def slab(s,c,j): 
    i=tones(norm(fbm(4,s,3)),[tuple(np.array(c)*.95),c,tuple(np.array(c)*1.05)],[.25,.8]); 
    for q in (0,32): i[q,:]=C(*j); i[:,q]=C(*j); i[q+1,:]=i[q+1,:]*1.06; i[:,q+1]=i[:,q+1]*1.05
    return i
s=slab(51,(188,186,178),(140,138,132)); r=rng(52); x,y=8,4
for k in range(46): s[y%64,x%64]=C(130,128,122); x+=r.randint(-1,2); y+=1
add('G5',s)
f=flat((190,170,118)); 
for x in range(0,64,8): f[:,x:x+4]=C(218,198,130); f[:,x+4:x+5]=C(196,176,112); f[:,x+6:x+8]=C(158,140,100)
add('G6',strokes(f,70,61,[(232,214,148),(200,180,116)],(2,4),.6))
add('G7',strokes(tones(norm(fbm(5,71,3)),[(150,144,98),(166,156,106),(182,170,116)],[.3,.7]),120,72,[(196,184,130),(134,130,90)],(2,4)))
v=norm(fbm(4,81,2,cy=9)); add('SEA',tones(v,[(20,112,140),(28,130,154),(44,150,168),(130,204,208)],[.4,.78,.96]),shade=[.5,.62,.74])
def concrete(s,c,holes=True):                                      # poured in boards: level marks, a joint each 2 m, tie holes, rust and rain below them
    r=rng(s); i=flat(c)*(0.96+.08*norm(fbm(3,s,2)))[...,None]
    for y in range(0,64,8): i[y]*=.93; i[(y+1)%64]*=1.04; i[y:y+8]*=1+r.uniform(-.025,.025)
    i[:,0]*=.8; i[:,1]*=1.05; i[:,32]*=.84; i[:,33]*=1.05; i[0:2]*=.86
    if holes:
        for x in(8,24,40,56):
            for y in(12,52): i[y:y+2,x:x+2]=C(*c)*.55; i[y+2,x:x+2]=C(*c)*1.08
    for x,y,L in((r.randint(2,30),12,22),(r.randint(34,60),4,16),(r.randint(2,60),30,20)):
        for k in range(L): i[(y+k)%64,x:x+2]=i[(y+k)%64,x:x+2]*(1-.30*(1-k/L))+C(150,96,60)*.30*(1-k/L)
    return i
w=foot(concrete(101,(196,192,180)),.82); add('WALL',w)
def slit(b,c,dark=(24,30,38)):                                      # a wide deep opening with its own shadow inside
    i=b.copy(); i[WY0:WY1,WX0:WX1]=C(*dark); i[WY0:WY0+4,WX0:WX1]=C(*dark)*.7; i[WY0:WY1,WX1-3:WX1]=C(*c)*.72; i[WY1-2:WY1,WX0:WX1]=C(*c)*.9; i[WY0+6:WY1-2,WX0+3:WX0+11]=C(70,96,110); i[WY0+6:WY0+10,WX0+3:WX0+11]=C(130,164,176); i[WY0+6:WY1-2,WX0+13:WX0+21]=C(60,84,98); i[WY0+6:WY0+9,WX0+13:WX0+21]=C(112,148,162); return i
def wino(b,c): i=b.copy(); i[WY0-1,WX0-1:WX1+1]=C(*c)*.6; i[WY1:WY1+2,WX0-2:WX1+2]=C(*c)*1.12; i[WY1+2,WX0-2:WX1+2]=C(*c)*.6; a=hole(i); a[WY0:WY1,WX0+15:WX0+17]=1; i[WY0:WY1,WX0+15]=C(110,116,116); i[WY0:WY1,WX0+16]=C(70,76,78); return alpha(i,a)
def door(b,c,d,s): 
    i=b.copy(); i[DY0-3:DY0,DX0-3:DX1+3]=C(*c)*1.08; i[DY0-1,DX0:DX1]=C(*c)*.5; o=alpha(i.copy(),hole(i,True)); i[DY0:,DX0:DX1]=C(*d); i[DY0:DY0+3,DX0:DX1]=C(*d)*.5
    for y in(24,40,56): i[y,DX0:DX1]=C(*d)*.7; i[y+1,DX0:DX1]=C(*d)*1.2
    i[42:46,DX1-6:DX1-4]=C(220,216,200); return i,o
WF=(196,192,180); add('WIN',slit(w,WF)); add('WINO',wino(w,WF)); d,o=door(w,WF,(196,92,48),5); add('DOOR',d); add('DOORO',o)
b=concrete(111,(214,208,194),False); b[50:]=b[50:]*.0+C(74,110,122); b[49]=C(50,76,86); b=foot(b,.85); add('WALL2',b); W2=(214,208,194); add('WIN2',slit(b,W2)); add('WINO2',wino(b,W2)); d,o=door(b,W2,(60,96,108),6); add('DOOR2',d); add('DOORO2',o)
i=concrete(121,(176,176,166),False); i[40:]=C(112,138,130); i[39]=C(80,100,96); i=foot(i,.75,5); add('IN',i); add('INWIN',wino(i,(176,176,166))); _,o=door(i,(150,150,140),(0,0,0),7); add('INDOOR',o)
add('FLOOR',slab(131,(150,148,140),(110,108,102))); add('ROOF',planks([(176,92,58),(164,84,54),(186,104,68)],8,141,.62)); add('FLAT',slab(151,(204,200,188),(150,146,136)))
t=planks([(196,170,124),(184,158,114),(206,182,136)],10,161,.5,False); t[:,4:8]=C(104,112,112); t[:,8]*=.6; t[:,56:60]=C(104,112,112); t[:,60]*=.6; add('PLANK',t)
add('CLIFF',rock([(196,192,182),(212,208,198),(226,222,212),(236,232,222)],171,.6))
UM=[(34,58,40),(50,80,48),(74,104,58),(108,132,74)]
add('T0',tree('umbrella',UM,(116,88,66),1)); add('T1',tree('cypress',[(28,50,38),(42,70,48),(62,92,56),(90,118,70)],(104,80,62),2)); add('T2',tree('umbrella',UM,(116,88,66),31)); add('T3',tree('umbrella',UM,(116,88,66),9)); add('T4',tree('cypress',[(28,50,38),(42,70,48),(62,92,56),(90,118,70)],(104,80,62),17))
add('BUSH',tree('bush',[(56,74,50),(80,100,62),(110,128,80),(146,154,102)],(70,54,44),4)); add('TUFT',tree('tuft',[(200,186,130),(224,210,156),(168,158,106)],(0,0,0),5)); add('ROCK',tree('rock',[(150,150,150),(196,192,184),(222,218,208),(240,236,226)],(0,0,0),6))
add('P0',person((52,74,88),(66,62,58),(44,38,34),(206,158,124),(240,120,40),(44,54,62),(98,90,74),'armour',1))
add('P1',person((58,54,54),(52,48,48),(36,32,30),(196,148,118),(236,206,70),(60,54,52),(84,78,70),'armour',2,(120,190,210)))
add('P2',person((116,50,42),(60,56,56),(40,34,32),(176,122,92),(244,240,228),(104,46,40),(66,62,58),'hood',3))
add('P3',person((70,84,58),(74,68,56),(42,38,34),(204,160,130),(226,70,50),(74,84,62),(56,58,54),'jacket',4,(240,150,60)))
add('SW',swatches([(42,46,52),(66,74,82),(108,118,126),(158,166,172),(150,104,64),(180,134,86),(96,64,42),(44,38,34),(240,120,40),(236,206,70),(92,102,72),(62,70,52),(232,230,220),(28,30,34),(206,64,44),(90,176,206)]))
def pano(c,s,o,cy): return fbm(c,s,o,cy=cy,n=72,m=512)
Y=np.arange(72)[:,None]/71.; el=(1-Y)*np.ones((72,512)); sk=mix(C(176,214,230),C(66,140,198),np.clip(el*1.7,0,1)); sk=mix(sk,C(34,96,164),np.clip(el*1.6-.7,0,1))
cl=norm(pano(7,201,4,3)*.7+pano(24,207,3,6)*.3); den=np.clip((cl-.66-.10*el)*4.,0,1); ed=np.clip(np.roll(den,-2,0)-den,0,1); sk=sk*(1-den[...,None]*.9)+C(244,246,244)*den[...,None]*.9; sh=np.clip(den-np.roll(den,-4,0),0,1); sk-=sh[...,None]*C(56,40,24)
SKYIM=np.round(np.clip(sk,0,255)/5)*5
CONF=['#define SUN_AZ %.3ff'%SAZ,'#define SUN_EL %.3ff'%SEL,'#define HAZE_SUN MOTE_RGB565(%d,%d,%d)'%HZS,'#define HAZE_AWAY MOTE_RGB565(%d,%d,%d)'%HZA,'#define HAZE_NEAR 40.0f','#define HAZE_FAR 460.0f','#define HAZE_MOST 25','#define SH_R 14','#define SH_G 16','#define SH_B 20']

CONF+=['#define STORM_%s MOTE_RGB565(%d,%d,%d)'%((k,)+v) for k,v in zip('ABC',((88, 86, 112), (98, 96, 120), (164, 168, 184)))]

CONF+=['#define MAN_MIN 0.30f']
