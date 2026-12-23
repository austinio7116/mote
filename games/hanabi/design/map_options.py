# Three more looks for the river map (the first three, all seen from above, were turned down). Drawn on a real river: one line per stop, row lane kind edges x y.
import sys, math, random
import numpy as np
from PIL import Image
A='games/hanabi/assets/'; rows=[tuple(map(int,l.split())) for l in open(sys.argv[1])]; out=sys.argv[2]; P={(r[0],r[1]):r for r in rows}; XY={k:(r[4],r[5]) for k,r in P.items()}; XY[(-1,0)]=(64,0)
E=[((-1,0),r[:2]) for r in rows if r[0]==0]
for r in rows:
    for t in range(4):
        if (r[0]+1,t) in P and (r[0]==12 or (abs(t-r[1])<2 and r[3]>>(t-r[1]+1)&1)): E.append((r[:2],(r[0]+1,t)))
path=[(-1,0)]
while path[-1][0]<13: path.append(random.Random(5+len(path)).choice([b for a,b in E if a==path[-1]]))
load=lambda n: np.asarray(Image.open(A+n).convert('RGBA')).astype(float)
STOPS,BOAT,FONT,SPIR,LAMP,COIN=[load(n+'.png') for n in ('stops','boat','hudfont','spirits','lamp','coin')]; PL=[load(f'place{i}.png')[...,:3] for i in range(4)]
Y0,X0=np.mgrid[0:84,0:128].astype(float); BAY=np.tile(np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.,(21,32))
C=lambda *c: np.array(c,float)
def put(c,x,y,col,k=1.):
    x,y=int(round(x)),int(round(y))
    if 0<=x<128 and 0<=y<c.shape[0]: c[y,x]=c[y,x]*(1-k)+np.array(col,float)*k
def glow(c,x,y,r,col,k,sy=1.): h=c.shape[0]; yy,xx=np.mgrid[0:h,0:128]; c+=np.clip(1-np.hypot(xx-x,(yy-y)/sy)/r,0,1)[...,None]**2*np.array(col,float)*k
def grad(v,st): return np.stack([np.interp(v,[s[0] for s in st],[s[1][i] for s in st]) for i in range(3)],-1)
def ditherq(c): return np.floor(c/10+BAY[...,None])*10
def curve(a,b,n):
    (x0,y0),(x1,y1)=XY[a],XY[b]
    for i in range(n+1): u=i/n; q=u*u*(3-2*u); yield x0+(x1-x0)*q+1.6*math.sin((y0+(y1-y0)*u)*.33),y0+(y1-y0)*u
def stamp(c,s,x,y,k=1.,sc=1.,tint=None,tk=0,flip=0,rim=None):
    h,w=s.shape[:2]; H,W=max(1,int(round(h*sc))),max(1,int(round(w*sc)))
    ix=lambda j,i:(min(h-1,int((j+.5)/sc)),min(w-1,int((i+.5)/sc)))
    if rim is not None:
        for j in range(H):
            for i in range(W):
                if s[ix(j,i)][3]>127: [put(c,x+i+a,y+j+b,rim) for a,b in ((1,0),(-1,0),(0,1),(0,-1))]
    for j in range(H):
        for i in range(W):
            q=s[ix(H-1-j if flip else j,i)]
            if q[3]>127: put(c,int(x)+i,int(y)+j,q[:3] if tint is None else q[:3]*(1-tk)+np.array(tint)*tk,k)
def text(c,x,y,col,s,sh=(14,10,36)):
    for dx,dy,cc in ((1,0,sh),(-1,0,sh),(0,1,sh),(0,-1,sh),(0,0,col)):
        for n,q in enumerate(s):
            k=ord(q)-32
            if 0<k<=63:
                for j in range(6):
                    for i in range(4):
                        if FONT[18+j,k*4+i,3]>127 and 0<=y+j+dy<128 and 0<=x+n*4+i+dx<128: c[y+j+dy,x+n*4+i+dx]=cc
icon=lambda k: STOPS[:,(k-1)*17:k*17]; spirit=lambda i: SPIR[:,i*96:i*96+96]
reach=lambda cur:[b for a,b in E if a==cur]
WATER=[(0,(74,60,120)),(.25,(44,48,108)),(.6,(22,32,82)),(1,(12,18,56))]
def reflect(c,hz,y1,amp=1.4,k=.62,t=0):      # everything above the line hz, mirrored below it, broken by the ripples
    for y in range(hz,y1):
        d=y-hz; src=hz-1-int(d*1.15)
        if src<0: continue
        off=amp*math.sin(d*1.7+t)*(.4+d*.06)
        for x in range(128): X=int(min(127,max(0,x+off))); c[y,x]=c[y,x]*(1-k)+c[src,X]*k
def ripples(c,y0,y1,seed,n,col=(170,190,240)):
    r=random.Random(seed)
    for i in range(n): y=r.randint(y0,y1-1); w=1+int((y-y0)/14*r.random()+r.random()*3); x=r.randint(0,127); [put(c,x+q,y,col,.28) for q in range(w)]
# ------------------------------------------------------------ D: from the boat. The river runs away from you to the horizon, and the next stops stand in it
def depth(r): return 1/(1+.52*max(r,-.6))
HZ=27; GR=54
def proj(wx,wy,cx,cy): s=depth((wy-cy)/30.); return 64+(wx-cx)*1.62*s,HZ+GR*s,s
def boatview(row,look=0.):
    cur=path[row+1]; cx,cy=XY[cur]; cx=cx*.55+64*.45; cy+=look*30; c=np.zeros((84,128,3)); pl=PL[min(3,max(0,row)//4)]; c[:HZ+1]=pl[84-HZ-1-6:84-6]
    r=random.Random(3+row)
    for i in range(20+row*5): put(c,r.randint(0,127),r.randint(0,14),(220,226,255),r.uniform(.4,1))
    near=[(a,b) for a,b in E if a[0]>=row-2 and a[0]<row+13]; pts={}
    for a,b in near:
        for x,y in curve(a,b,60): pts.setdefault(int(round(y)),[]).append(x)
    rs=np.random.RandomState(1); nz=rs.rand(600,64)
    for y in range(HZ,84):
        s=(y-HZ+.5)/GR; wy=cy+(1/s-1)/.52*30; iy=int(round(wy)); cen=pts.get(iy) or pts.get(iy-1) or pts.get(iy+1) or []
        far=min(1,max(0,1-s*1.5)); sea=wy>404
        for x in range(128):
            wx=(x-64)/(1.62*s)+cx; d=0 if sea else min([abs(wx-q) for q in cen] or [99]); w=9.5
            if d<w: f=1-s; col=C(26,38,92)*(1-f)+C(94,86,150)*f; col=col+(8 if ((iy+int(wx*.3))%4==0) else 0); 
            elif d<w+1.3/s**.4: col=C(120,140,150)*.5+C(20,30,50)*.5
            else:
                n=nz[int(wy/3)%600,int(wx/5)%64]; col=C(18,40,54)+n*C(10,18,18); fld=math.sin(wx*.07+wy*.03)+math.sin(wy*.05)
                if fld>.5 and row>2: col=C(36,58,92)+n*18 if int(fld*6+wy/7)%2 else C(24,44,56)
                col=col*(1-far*.6)+C(62,62,112)*far*.6
            c[y,x]=col
    # what stands up, from the far end to the near
    things=[]; q=random.Random(9)
    for wy in np.arange(cy+2,cy+330,10):
        for wx in range(-150,280,13):
            X=wx+q.uniform(-4,4); Y=wy+q.uniform(-2,2); cen=pts.get(int(round(Y)),[]); d=min([abs(X-t) for t in cen] or [99]); z=q.random()
            if Y<398 and d>14 and z<.42 and not any(abs(XY[b][0]-X)<17 and -4<XY[b][1]-Y<26 for b in reach(cur)): things.append((Y,'t' if z<.36 else 'h',X,z))
    cand=reach(cur); nx=path[row+2]
    for a in {b for _,b in near}|{a for a,_ in near}:
        if a[0]>row and a[0]<=row+6: things.append((XY[a][1],'s',XY[a][0],a))
    lit=[]
    for wy,k,wx,z in sorted(things,key=lambda t:-t[0]):
        x,y,s=proj(wx,wy,cx,cy)
        if s<=0 or x<-20 or x>148: continue
        fade=max(0,1-s*1.35)
        if k=='t':
            h=int((13+z*16)*s)+1; tone=[C(12,34,50),C(20,56,66),C(48,98,96)] if z<.30 else [C(80,34,74),C(140,60,106),C(236,140,170)]
            for j in range(h):
                w=max(0,(j*.36+(j%4)*.4) if z<.22 else math.sqrt(max(0,(h*.42)**2-(j-h*.42)**2))*.9 if j<h*.84 else .6*s)
                for i in range(-int(w),int(w)+1): col=tone[2] if i<-w*.2 and (j+i)%3==0 else tone[1] if i<=0 else tone[0]; put(c,x+i,y-h+j,col*(1-fade*.7)+C(70,66,120)*fade*.7)
        elif k=='h':
            w=max(1,int(5*s)); h=max(1,int(4*s)); [put(c,x+i,y-h-j,(110,60,84) if i<0 else (74,42,70)) for j in range(h) for i in range(-w-1+j,w+2-j)]; [put(c,x+i,y-j,(66,46,60)) for j in range(h) for i in range(-w,w+1)]; [put(c,x+i,y-j,(255,206,110)) for j in range(max(1,h-1)) for i in range(-w+1,w,2)]; lit.append((x,y,s))
        else:
            kind=P[z][2]; can=z in cand; far=z[0]-row; sc=max(.36,min(1.,s*1.5)); w=17*sc; bob=2 if z==nx else 0
            glow(c,x,y-w/2,w*1.05,(255,190,110) if can else (120,120,220),.5 if can else .22)
            stamp(c,icon(kind),x-w/2,y+1,.42 if can else .25,sc,flip=1); stamp(c,icon(kind),x-w/2,y-w-bob,1,sc,None if can else (52,52,104),0 if can else .30+.06*far,rim=(12,10,36) if sc>.5 else None)
            if z==nx:
                for a in range(-5,6): put(c,x+a,y-w-7+abs(a)*0-(5-abs(a))*0,(255,240,190),0)
                [[put(c,x+i,y-w-9+j,(255,236,170)) for i in range(-3+j,4-j)] for j in range(4)]
    for x,y,s in lit: glow(c,x,y,11*s+1,(255,150,60),.32*s)
    x,y,_=proj(*XY[cur],cx,cy-look*0) if not look else (64,99,1)
    if not look: ripples(c,70,84,row+3,26); glow(c,x+10,y-7,20,(255,170,80),.55); stamp(c,BOAT,x-13,y+1,.3,flip=1); stamp(c,BOAT,x-13,y-10)
    return c
# ------------------------------------------------------------ E: Heaven's River. The way is written in the stars that went out, over the real river
def heaven(row):
    cur=path[row+1]; cx,cy=XY[cur]; cam=cy-20; hz=64; c=ditherq(grad(Y0/84,[(0,(16,12,48)),(.45,(38,28,92)),(.76,(98,56,128)),(1,(98,56,128))])); r=np.random.RandomState(7); g=r.rand(80,40)
    def nz(y,x,s): i,j=int(y//s),int(x//s); f,h=y/s-i,x/s-j; f=f*f*(3-2*f); h=h*h*(3-2*h); G=lambda a,b:g[a%80,b%40]; return (G(i,j)*(1-h)+G(i,j+1)*h)*(1-f)+(G(i+1,j)*(1-h)+G(i+1,j+1)*h)*f
    for y in range(hz):
        for x in range(128):
            wy=y+cam*.6+40; m=64+26*math.sin(wy*.021)+10*math.sin(wy*.05); v=math.exp(-((x-m)/30)**2)*(.35+.9*nz(wy,x,13)*nz(wy+99,x,6)*1.7); v=max(0,min(1,v)); v=math.floor(v*7+BAY[y%84,x])/7; c[y,x]+=C(96,104,176)*v*.62+C(100,40,60)*max(0,v-.5)
            q=(hash((int(wy*1.0),x,5))%1000)/1000
            if q<.012+v*.03: c[y,x]=C(255,250,230) if q<.004 else C(150,160,220)
    cand=reach(cur); nx=path[row+2]; kind=P[nx][2]
    vis={k:(x,9+(y-cy)*.74) for k,(x,y) in XY.items()}
    if kind in(1,2,7): # the spirit itself, drawn in the sky in faint light
        s=spirit(5 if kind==7 else 6 if kind==1 else 1); 
        for j in range(60):
            for i in range(96):
                if s[j,i,3]>127 and 0<=j+3<hz: l=s[j,i,:3].mean()/255; put(c,16+i,j+3,C(120,150,255)*(.35+l),.30)
    for a,b in E:
        done=a in path and b in path and b[0]<=row; opt=a==cur
        (x0,y0),(x1,y1)=vis[a],vis[b]
        if max(y0,y1)<-5 or min(y0,y1)>hz+20: continue
        n=int(math.hypot(x1-x0,y1-y0)); 
        for i in range(n):
            u=i/n; x,y=x0+(x1-x0)*u,y0+(y1-y0)*u
            if y>=hz-6: continue
            if done: put(c,x,y,(255,214,120)); i%6==0 and glow(c,x,y,4,(255,170,70),.4)
            elif opt: i%4<3 and put(c,x,y,(255,240,200) if b==nx else (170,190,250),.95 if b==nx else .8)
            elif a[0]>row or a[0]==-1: i%3==0 and put(c,x,y,(130,140,220),.6)
    for k,(x,y) in vis.items():
        if k[0]<0 or y<-9 or y>hz-8: continue
        t=P[k][2]; past=k[0]<=row
        if past:
            if k in path: glow(c,x,y,9,(255,190,90),.8); [put(c,x+i,y,(255,236,170)) for i in range(-4,5)]; [put(c,x,y+i,(255,236,170)) for i in range(-4,5)]; [put(c,x+i,y+j,(255,255,240)) for i in (-1,0,1) for j in (-1,0,1)]
            else: put(c,x,y,(110,110,170)); put(c,x+1,y,(110,110,170))
            continue
        can=k in cand; far=not can
        glow(c,x,y,15,(255,196,120) if can else (90,90,200),.55 if can else .3)
        for j in range(-9,10):
            for i in range(-9,10):
                d=math.hypot(i,j)
                if d<8.7: put(c,x+i,y+j,(26,20,66) if d<7.7 else (255,226,150) if k==nx else (150,160,226) if can else (90,90,160),.92)
        stamp(c,icon(t),x-6,y-6,1,.75,None if can else (40,36,100),0 if can else .32)
    c[hz:]=grad((Y0[hz:]-hz)/20,[(0,(86,52,124)),(1,(20,18,62))]); town=PL[min(3,max(0,row)//4)]
    for y in range(8):      # the banks, and their lanterns
        for x in range(128):
            h=3+2.4*math.sin(x*.07+row)+1.6*math.sin(x*.19); 
            if 8-y<h+1: c[hz-7+y,x]=(24,18,52)
    rr=random.Random(row)
    for i in range(13): x=rr.randint(1,126); put(c,x,hz-2,(255,214,120)); put(c,x,hz-1,(240,130,60)); glow(c,x,hz-2,6,(255,150,60),.4)
    reflect(c,hz,84,1.6,.60,row); ripples(c,hz,84,row,34); glow(c,cx*.4+48,76,18,(255,170,80),.5); bx=cx*.4+38; stamp(c,BOAT,bx-13+3,79,.3,flip=1); stamp(c,BOAT,bx-10,67); return c
# ------------------------------------------------------------ F: floating lanterns. One wide dark river; the way is a string of candles, every stop a paper lantern
INK={1:['....#....','...##....','..####...','.######..','##.##.##.','##.##.##.','#########','.#######.','..#####..'],2:['#.......#','##.....##','#########','#.#####.#','#..###..#','#########','#.#.#.#.#','.#######.','..#####..'],3:['....#....','....##...','....###..','....####.','....#####','....#....','#########','.#######.','..#####..'],4:['..#####..','.##...##.','......##.','.....##..','....##...','....##...','.........','....##...','....##...'],5:['....#....','...##..#.','.#.###.#.','.#.#####.','.###.###.','.##...##.','..##.##..','#########','.#.#.#.#.'],6:['.#######.','#########','##.....##','#########','####.####','####.####','#########','#########','.........'],7:['...####..','..###....','.###.....','.###.....','.###.....','.###.....','.####...#','..######.','...####..']}
PAPER={1:((180,120,255),(108,60,190)),2:((255,96,84),(170,30,50)),3:((120,232,190),(30,130,120)),4:((130,196,255),(50,100,196)),5:((255,176,84),(210,90,40)),6:((255,226,120),(200,140,40)),7:((255,252,230),(180,170,220))}
def lantern(c,x,y,k,on,sel,k1=1.):
    a,b=[np.array(q,float) for q in PAPER[k]]; dim=1 if on else .62; glow(c,x,y-1,21 if sel else 17,a,(.62 if on else .30)); x=int(round(x)); y=int(round(y))
    for j in range(-8,8):
        w=7 if -6<j<5 else 6 if j in(-6,5) else 5 if abs(j)<8 else 4
        for i in range(-w,w+1):
            q=1-(math.hypot(i*.9,j+0.)/10)**1.5; col=b*(1-q)+a*q if q<.55 else a*(1-(q-.55)*1.5)+C(255,250,226)*(q-.55)*1.5; 
            if j in(-8,7): col=C(60,30,40)
            elif abs(i)==w: col=b*.7
            elif (j+8)%4==0: col=col*.86
            put(c,x+i,y+j,col*dim+C(20,18,60)*(1-dim))
    for j,l in enumerate(INK[k]):
        for i,q in enumerate(l):
            if q=='#': put(c,x-4+i,y-5+j,(50,16,50) if k!=1 else (34,10,60),.92)
    [put(c,x+i,y+8,(110,66,50)) for i in range(-8,9)]; [put(c,x+i,y+9,(60,34,44)) for i in range(-7,8)]
    for j in range(1,11):      # its light on the water
        w=6-j*.4+1.5*math.sin(j*2.1+x)
        for i in range(-int(w),int(w)+1): (j+i)%2 and put(c,x+i+math.sin(j*1.9)*1.4,y+9+j,a,(.6 if on else .3)*(1-j/11))
    if sel: [[put(c,x+i,y-15+j,(255,240,180)) for i in range(-3+j,4-j)] for j in range(4)]
def floating(row):
    cur=path[row+1]; cx,cy=XY[cur]; cam=cy-24; c=np.zeros((84,128,3)); r=np.random.RandomState(5); g=r.rand(200,40)
    for y in range(84):
        for x in range(128):
            wy=y+cam; v=.5+.25*math.sin(wy*.35+2.2*math.sin(x*.05+wy*.02))+.25*math.sin(wy*.13+x*.06); sea=min(1,max(0,(wy-396)/20)); base=C(18,20,64)*(1-v)+C(36,44,110)*v; q=math.floor(v*4+BAY[y,x])/4; base=C(16,18,58)*(1-q)+C(38,46,112)*q; c[y,x]=base*(1-sea)+(base+C(4,16,24))*sea
    rr=random.Random(2)
    for i in range(420):      # stars lying on the water
        x,wy=rr.randint(0,127),rr.randint(-40,470); y=wy-cam
        if 0<=y<84: k=rr.random(); put(c,x,y,(200,214,255),.35+.5*(k>.8)); k>.8 and [put(c,x+q,y,(120,140,220),.5) for q in(-1,1)]
    for x in range(18,42):      # the moon's path stays with you
        pass
    for side in (0,1):
        for y in range(84):
            wy=y+cam
            if wy>398: continue
            w=5+3*math.sin(wy*.045+side*2)+2*math.sin(wy*.13+side)
            for i in range(int(w)+3):
                X=i if not side else 127-i
                c[y,X]=C(10,20,30)+(6 if i<w-2 else 0) if i<w else C(70,80,130) if i<w+1 else c[y,X]
    q=random.Random(11)
    for wy in range(-10,398,4):
        for side in (0,1):
            z=q.random(); y=wy-cam; X=(2+z*6) if not side else 125-z*6
            if not -16<y<100: continue
            if z<.55: h=6+int(z*14); [put(c,X+math.sin(j*.3+z*9)*1.2+(j*.12)*(1 if not side else -1),y-j,(28,62,66) if j<h-3 else (170,130,90)) for j in range(h)]
            elif z>.86: 
                for a in range(-4,5):
                    for b in range(-3,4):
                        if (a/4.4)**2+(b/3.3)**2<1: put(c,X+a,y+b,(240,140,176) if (a*3+b*5)%4==0 else (170,76,124) if b<1 else (104,44,92))
    for i in range(46):
        wy=q.randint(0,390); X=q.choice((q.randint(9,24),q.randint(104,118),q.randint(9,118))); y=wy-cam
        if min(math.hypot(X-a,wy-b) for a,b in XY.values())<17 or not -4<y<88: continue
        [put(c,X+a,y+b,(40,96,92) if b<1 else (26,66,76)) for a in range(-3,4) for b in range(-1,2) if (a/3.4)**2+(b/1.7)**2<1 and not(a>0 and b==0)]
        if i%3==0: put(c,X,y-1,(255,170,200)); put(c,X-1,y-1,(236,120,170)); put(c,X+1,y-1,(236,120,170)); put(c,X,y-2,(255,220,236))
    for by in (110,230,350):      # red bridges
        y=by-cam
        if -14<y<96:
            for x in range(128):
                h=9*math.sin(math.pi*x/127); [put(c,x,y-h+j,(120,28,44) if j else (226,80,70)) for j in range(3)]; put(c,x,y-h-4,(200,60,60)); x%8==4 and [put(c,x,y-h-j,(150,40,52)) for j in range(1,5)]; [put(c,x,y-h+8+j,(120,40,70),.35) for j in range(2) if (x+j)%3]
    cand=reach(cur); nx=path[row+2]
    for a,b in E:
        if a[0]<row-3 or a[0]>row+3: continue
        done=a in path and b in path and b[0]<=row; opt=a==cur; n=max(4,int(math.hypot(XY[a][0]-XY[b][0],30)/5.4))
        for i,(x,wy) in enumerate(curve(a,b,n)):
            y=wy-cam
            if i in(0,n) or not -3<y<88: continue
            if done or (opt and b==nx): glow(c,x,y,6,(255,150,60),.6); put(c,x,y,(255,244,190)); put(c,x,y-1,(255,190,90)); put(c,x,y+1,(200,90,50)); put(c,x,y+2,(255,170,90),.4)
            elif opt: glow(c,x,y,5,(255,150,60),.3); put(c,x,y,(255,214,130)); put(c,x,y+1,(180,84,60))
            elif a[0]>row: put(c,x,y,(196,140,130),.75); put(c,x,y+1,(110,70,110),.7)
            else: put(c,x,y,(90,84,140),.6)
    for k in sorted(XY,key=lambda t:XY[t][1]):
        x,y=XY[k][0],XY[k][1]-cam
        if k[0]<0 or not -12<y<100: continue
        if k[0]<=row:
            if k!=cur and k in path: glow(c,x,y,9,(255,160,70),.5); [put(c,x+i,y+j,(255,220,140)) for i in(-1,0,1) for j in(-1,0,1)]
            continue
        lantern(c,x,y-(1 if k==nx else 0),P[k][2],k in cand,k==nx)
    y=cy-cam; glow(c,cx+10,y-4,22,(255,170,80),.6); stamp(c,BOAT,cx-13,y+4,.3,flip=1); stamp(c,BOAT,cx-13,y-8); return c
NAME={2:'GREAT RAIN DRAGON',1:'STONE TURTLE',3:'MARKET BOAT',4:'SOMETHING IN THE REEDS',5:'A QUIET BANK',6:'A SUNKEN CHEST',7:'MOON EATER'}
SAY={1:'TAKES 3 OFF EVERY HIT.',2:'STRONGER, BUT HAS A CHARM.',3:'CARDS, CHARMS, AND A BARGAIN',4:'WHO KNOWS?',5:'REST, OR POLISH A CARD',6:'A CHARM FOR YOUR JOURNEY',7:'IT HAS THE MOON.'}
def panel(v,row,pic=1):
    s=np.zeros((128,128,3)); s[:84]=v; s[84:]=(16,14,40); s[84]=(120,104,160); k=P[path[row+2]][2]
    if k in(1,2,7) and pic: stamp(s,spirit(5 if k==7 else 6 if k==1 else 1)[::2,::2],80,85)
    text(s,4,89,(255,208,104),NAME[k]); text(s,4,97,(158,206,255),f'STOP {row+2} OF 14'); text(s,4,111,(255,244,214),SAY[k]); s[121:]=(9,8,24); stamp(s,LAMP[:,:5],3,121); text(s,10,122,(255,170,100),'52/60'); stamp(s,COIN,40,119); text(s,51,122,(255,208,104),'64'); text(s,84,122,(158,206,255),'CHARMS 2'); return s
R=(1,3,5,8,11); W=134; sheet=np.full((3*W-6,5*W-6,3),60.)
for i,f in enumerate((boatview,heaven,floating)):
    for j,r in enumerate(R): sheet[i*W:i*W+128,j*W:j*W+128]=panel(f(r),r,f is not heaven)
Image.fromarray(np.clip(sheet,0,255).astype('uint8')).resize((sheet.shape[1]*3,sheet.shape[0]*3),0).save(out)
