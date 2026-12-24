"""Lasers, doors and explosions to choose from: python more.py <seconds> for stills, nothing for the films"""
from bosses import *
def base(n=0): return Pic(SC[n])
FL=104
SMK=np.array([(38,32,40),(66,56,62),(100,88,90),(140,128,124)],float)
def puff(p,x,y,rr,k,light=0):      # smoke: soft, lit from above, breaks up as it thins
    if rr<1 or k<=0: return
    u,v=(XX-x)/rr,(YY-y)/rr; d=u*u+v*v; n=np.sin(XX*.9+x)*np.sin(YY*.8+y)*.18; m=(d+n<1)&(BAY[YY%4,XX%4]+.47<k*1.5*(1.15-d)); i=np.clip(np.floor((.55-.5*v-.25*u+light)*3+.5+BAY[YY%4,XX%4]*.8),0,3).astype(int); c=SMK[i]; p.a[m]=(p.a*.25+c*.75)[m]
def crop(p): return p.im().crop((0,28,128,112))
def wall(p,x,y,w,h,n=0): im=p.im(); HUE[0]=n; tex(im,x,y,w,h); p.a=np.array(im,float)
def em(p,x,y,d): p.box(x-4,y-3,8,6,'steel'); p.a[y-1:y+1,x-1:x+2]=RGBA('R')
def zap(p,x,y,t,c='YOR'): p.glow(x,y,13,'O',.6); p.dots(x,y,9,15,c,int(t*10),(t*10)%1)
def l1(t):
    p=base(0); on=(t%2.4)<1.4; warn=2.1<(t%2.4); 
    for x in (56,72): em(p,x,33,1); em(p,x,102,1); on and (p.beam(x,36,x,99,'R',1.3),p.glow(x,100,12,'R',.5)) or warn and p.beam(x,36,x,99,'R',.4,.5)
    x=lerp(14,44,t/1) if t<1.5 else lerp(44,108,(t-1.45)/.8); p.hero(x,FL,t,'run' if t<1 or 1.45<t<2.2 else 'idle'); return p
def l2(t):
    p=base(2); a=math.sin(t*1.2)*.95; x0=64; p.box(56,28,16,6,'steel'); p.ell(x0,36,7,7,'steel',tex='seam'); L=(FL-40)/math.cos(a); gx,gy=x0+math.sin(a)*L,FL-1; p.cap(x0,38,x0+math.sin(a)*9,38+math.cos(a)*9,3,2,'dark'); p.beam(x0+math.sin(a)*9,38+math.cos(a)*9,gx,gy,'R',1.5); zap(p,gx,gy,t); hx=98; j=28*max(0,1-abs(gx-hx)/22); p.hero(hx,FL-j,t,'air' if j else 'idle',1); return p
def l3(t):
    p=base(3); em(p,60,90,0); p.box(94,87,5,6,'steel'); cut=t>1.7; k=1 if not cut else (int(t*8)&1)*.6; p.beam(64,90,93,90,'R',.5,.75*k if t<3 else 0); x=lerp(12,74,(t-.3)/1.8) if t<2.2 else lerp(74,18,(t-3)/1.6); p.hero(x,FL,t,'run' if .3<t<2.1 or 3<t<4.6 else 'idle',t>3)
    if cut: int(t*4)&1 and p.glow(64,60,90,'r',.35); [p.spr(cell('live',int(t*8+k)%2*16+80,16),lerp(20+k*30,x+10+k*14,(t-2)/3.4),lerp(24,82-k*8,(t-2)/2.4)) for k in range(3) if t>2]
    return p
def mir(p,x,y,a): c,s=math.cos(a)*7,math.sin(a)*7; p.cap(x-c,y-s,x+c,y+s,2.4,2.4,'steel'); p.beam(x-c,y-s,x+c,y+s,'w',.8,.9)
def l4(t):
    p=base(1); wall(p,100,28,28,30,1); em(p,8,46,0); a=-.785 if t<2 else lerp(-.785,.785,(t-2)/.4); p.beam(12,46,64,46,'T',1.2); 
    if t<2: p.beam(64,46,64,28,'T',1.2)
    elif t>2.4: p.beam(64,46,64,96,'T',1.2); p.beam(64,96,103,96,'T',1.2); zap(p,102,96,t,'TWt')
    burn=max(0,min(1,(t-2.8)/2)); [p.box(104,58+k*8,10,8,'red',.8,.3) for k in range(6) if k<6-burn*6]; mir(p,64,46,-a); mir(p,64,96,.785); p.glow(109,90,18,'O',.6*burn if burn<1 else 0)
    p.hero(lerp(14,52,t/1.6) if t<3 else 52,FL,t,'run' if t<1.6 else 'idle'); return p
def l5(t):
    p=base(4); x=lerp(112,12,(t-.6)/4.6); g=60 if t<4 else 60
    for y in range(34,102,9): 
        if not 82<y<104: p.beam(x,y,x+0.1,y,'Q',2,1)
    p.beam(x,32,x,78,'Q',1.6); em(p,int(x),31,0); hx=lerp(20,46,t/1.5); low=abs(x-hx)<12; im=p.im(); i=hero(7,0) if 0 else hero(0,0); i=i.resize((24,14),0) if low else i; S(im,i,hx,FL); p.a=np.array(im,float); p.glow(x,79,12,'Q',.6); return p
def l6(t):
    p=base(5); wall(p,92,58,36,46,3); c=t%3.2; hx=lerp(18,64,t/1.6) if t<1.7 else lerp(64,30,(t-2)/1); y=56; tx,ty=(hx,FL-7) if c<1.7 else (64,FL-7) if t<3.2 else (30,FL-7); p.cap(108,y,102,y-10,5,6,'dark'); p.ell(100,y-12,7,6,'steel',tex='seam'); p.ell(95,y-11,3,3,'fire'); p.cap(100,y-8,88,y-6,2,1.5,'steel')
    if c<2: p.beam(88,y-6,tx,ty,'R',.35,.7)
    elif c<2.5: L=1.6; X=88+(tx-88)*L; Y=y-6+(ty-y+6)*L; Y=min(Y,FL); X=88+(tx-88)*(FL-y+6)/(ty-y+6); p.beam(88,y-6,X,FL,'R',2.4*(1-(c-2)/.6)+.3); zap(p,X,FL-1,t)
    p.hero(hx,FL,t,'run' if t<1.6 or 2<t<3 else 'idle',2<t); return p
def l7(t):
    p=base(0); wall(p,96,28,32,76,0); k=t%2; p.hero(24,FL,t); p.box(27,95,9,3,'steel'); pts=[(36,96),(95,62),(60,41),(26,61)] 
    if k<.5: [p.beam(*pts[j],*pts[j+1],'T',1.4*(1-k*1.6)+.2) for j in range(3)]; [p.glow(*q,12,'T',.7) for q in pts[1:]]
    if t%4<2.1: p.spr(cell('live',80+16*(int(t*8)%2),16),28,68) if t%2<.05 or t<2 and k<.05 or k>1.2 else None
    k<.6 and p.dots(26,60,20,22,'QqW',3,k/.6); k>1.2 and p.beam(36,96,pts[1][0],pts[1][1],'T',.3,.3); return p
def l8(t):
    p=base(2); x=64+20*math.cos(t*1.6) ; f=min(1,max(0,t-3.9)); cut=min(1,t/3.6)
    if f>0: p.a[104:128,44:84]=RGBA('k')*.6; im=p.im(); s=SC[2].crop((44,104,84,122)); im.paste(s,(44,int(104+f*f*40))); p.a=np.array(im,float)
    gx=lerp(44,84,cut) if t<3.6 else 84; p.ell(gx,44,10,5,'steel',tex='rivet'); p.box(int(gx-14),39,28,2,'dark'); p.ell(gx,48,3,3,'fire'); 
    if t<3.7: p.beam(gx,50,gx,FL,'O',1.3); zap(p,gx,FL,t); [p.glow(q,FL,6,'O',.7) for q in range(44,int(gx),6)]
    p.hero(24 if f<=0 else 24,FL,t); f>0 and p.dots(64,106,24,34,'sln',2,f/.9); return p
def l9(t):
    p=base(3); cx,cy=64,68
    for k in range(3): a=t*.9+k*2.094; q=1; X,Y=cx+math.cos(a)*62,cy+math.sin(a)*62; L=1 if Y<FL else (FL-cy)/(Y-cy); p.beam(cx,cy,cx+math.cos(a)*62*L,cy+math.sin(a)*62*L,'R',1.4); L<1 and zap(p,cx+math.cos(a)*62*L,FL-1,t)
    p.ell(cx,cy,8,8,'steel',tex='seam'); p.ell(cx,cy,3,3,'fire'); hx=94; g=[cx+math.cos(t*.9+k*2.094)/max(.01,math.sin(t*.9+k*2.094))*(FL-cy) if math.sin(t*.9+k*2.094)>.3 else 999 for k in range(3)]; j=26*max(0,1-min(abs(q-hx) for q in g)/20); p.hero(hx,FL-j,t,'air' if j else 'idle',1); return p
L__=[(l1,'Gate','Off for a second, then on again.'),(l2,'Sweeper','Swings from the ceiling. Jump the beam.'),(l3,'Trip wire','Cross it and it calls the creatures.'),(l4,'Mirrors','Turn one, and it burns the door open.'),(l5,'Moving wall','Comes along the corridor. Get low.'),(l6,'Sniper','A red thread finds you. Then it fires.'),(l7,'Laser rifle','For you. It bounces off walls.'),(l8,'Cutter','Cuts out the floor, and it falls.'),(l9,'Spinner','Three beams on a wheel.')]
# ---------------- doors: 20 wide, 38 high, set in hull
def frame(p): wall(p,46,28,36,38,0); p.box(50,64,28,4,'steel'); p.box(50,66,3,38,'steel'); p.box(75,66,3,38,'steel'); p.a[68:104,53:75]=RGBA('k')*.7
def op(t): return min(1,max(0,(t-2)/1.1))
def lamp(p,o,x=64,y=61): c='R' if o<=0 else 'T'; p.box(x-4,y-2,8,4,'dark'); p.a[y-1:y+1,x-3:x+3]=RGBA(c); p.glow(x,y,13,c,.55)
def stripes(p,x0,y0,x1,y1): 
    m=(XX>=x0)&(XX<x1)&(YY>=y0)&(YY<y1); s=((XX+YY)//3)%2==0; p.a[m&s]=RGBA('y'); p.a[m&~s]=RGBA('n')
def clip(p,fn):      # draws only inside the doorway
    q=p.a.copy(); fn(); m=(XX>=53)&(XX<75)&(YY>=68)&(YY<104); q[m]=p.a[m]; p.a=q
def walkin(p,t): x=lerp(16,40,t/1.5) if t<3.2 else lerp(40,112,(t-3.2)/2.2); p.hero(x,FL,t,'run' if t<1.5 or 3.2<t<5.4 else 'idle')
def steam(p,o,t): 0<o<1 and [puff(p,q+math.sin(t*5+k)*3,100-k*6-o*10,5+k*1.3,.8*(1-o),.5) for q in (52,76) for k in range(3)]
def k1(t):
    p=base(0); frame(p); o=op(t); d=o*19
    def f():
        for s in (-1,1):
            y=68-d if s<0 else 86+d; p.box(53,int(y),22,18,'steel',.85,.4); stripes(p,53,int(y+(14 if s<0 else 0)),75,int(y+(18 if s<0 else 4)))
            for k in range(6): p.poly([(53+k*4,y+(18 if s<0 else 0)),(57+k*4,y+(18 if s<0 else 0)),(55+k*4,y+(21 if s<0 else -3))],'steel') if (k%2)==(s<0) else 0
        o<=0 and p.box(61,83,6,6,'red',1,.6)
    clip(p,f); lamp(p,o); steam(p,o,t); walkin(p,t); return p
def k2(t):
    p=base(1); wall(p,40,28,48,76,1); o=op(t); cx,cy=64,84; p.ell(cx,cy,23,23,'steel',tex='rivet'); d=np.hypot(XX-cx,YY-cy); m=d<18; p.a[m]=RGBA('k')*.7; q=p.a.copy(); r=18*o
    for k in range(8):
        a=k*.785+o*1.1; x,y=cx+math.cos(a)*(r+13),cy+math.sin(a)*(r+13); b=a+.5; p.poly([(cx+math.cos(a)*r,cy+math.sin(a)*r),(cx+math.cos(a-.2)*30,cy+math.sin(a-.2)*30),(cx+math.cos(a+1.1)*30,cy+math.sin(a+1.1)*30)],'steel',(.95,.5)[k%2],(.6,.2)[k%2])
    n=~(m); p.a[n]=q[n]; hub=(d<4)&(o<=0); p.a[hub]=RGBA('R'); o<=0 and p.glow(cx,cy,12,'R',.6); lamp(p,o,64,57); p.box(41,100,46,4,'steel'); walkin(p,t); return p
def k3(t):
    p=base(2); frame(p); o=op(t); d=int(o*34)
    clip(p,lambda:[p.box(53,68+k*6-d,22,6,'steel',.95,.3) for k in range(6)]+[stripes(p,53,99-d,75,104-d)]); p.box(50,58,28,10,'dark',.8,.3); p.ell(64+math.sin(o*20)*0,63,4,4,'steel',rot=o*9,tex='seam'); lamp(p,o,82,72); p.box(79,76,7,10,'dark'); p.a[80:82,81:84]=RGBA('R' if o<=0 else 'T'); walkin(p,t); return p
def k4(t):
    p=base(3); frame(p); o=op(t)
    def f():
        m=(XX>=53)&(XX<75)&(YY>=68)&(YY<104); h=((XX+(YY//4%2)*3)%6<1)|((YY+int(t*8))%4<1); n=(BAY[YY%4,XX%4]+.47)>o; g=.45+.25*np.sin(YY*.5-t*7); p.a[m&n]=(p.a+(RGBA('R')-p.a)*g[...,None])[m&n]; p.a[m&n&h]=RGBA('O')
    clip(p,f); 
    for y in range(70,104,8): p.a[y:y+3,51:53]=RGBA('R' if o<1 else 'n'); p.a[y:y+3,75:77]=RGBA('R' if o<1 else 'n')
    p.glow(64,86,34,'R',.45*(1-o)); lamp(p,o); walkin(p,t); return p
def k5(t):
    p=base(4); wall(p,38,28,52,76,3); o=op(t); a=min(1,max(0,(t-1.3)/.9))*5; cx,cy=64,84; p.ell(cx,cy,22,22,'dark'); d=np.hypot(XX-cx,YY-cy); p.a[d<18]=RGBA('k')*.7; sx=max(.14,math.cos(o*1.45)); X=cx-19*(1-sx)
    p.ell(X,cy,19*sx,19,'steel',tex='rivet'); p.ell(X,cy,13*sx,13,'steel',dim=.2)
    for k in range(4): b=a+k*.785; p.cap(X-math.cos(b)*10*sx,cy-math.sin(b)*10,X+math.cos(b)*10*sx,cy+math.sin(b)*10,1.3,1.3,'bone')
    p.ell(X,cy,3.4*sx,3.4,'red' if o<=0 else 'teal'); 
    for k in range(8): b=k*.785+.39; o<=0 and t<1.9 and p.cap(cx+math.cos(b)*18,cy+math.sin(b)*18,cx+math.cos(b)*21,cy+math.sin(b)*21,1.5,1.5,'bone')
    lamp(p,o,64,56); p.box(40,100,48,4,'steel'); walkin(p,t); return p
def k6(t):
    p=base(5); frame(p); o=op(t); d=o*11
    clip(p,lambda:[p.box(int(53-d),68,11,36,'dark',.95,.5),p.box(int(64+d),68,11,36,'dark',.95,.5),p.box(int(55-d),72,7,10,'steel',.4,.2),p.box(int(66+d),72,7,10,'steel',.4,.2)]+[p.a.__setitem__((slice(74,80),slice(max(0,int(56-d)),max(0,int(61-d)))),RGBA('O')),p.a.__setitem__((slice(74,80),slice(int(67+d),int(72+d))),RGBA('O')),p.box(int(62-d),68,2,36,'steel',1,.7),p.box(int(64+d),68,2,36,'steel',1,.7)]+([p.ell(64,90,5,5,'steel',rot=t if t>1.5 else 0,tex='seam')] if o<=0 else []))
    for y in (74,94): p.cap(46,y,51-0,y,3,2,'steel',band=2); p.cap(82,y,77,y,3,2,'steel',band=2)
    lamp(p,o); steam(p,o,t); 0<o<1 and p.glow(64,86,26,'O',.35); walkin(p,t); return p
K_=[(k1,'Blast door','Steel teeth, up and down.'),(k2,'Iris','Eight blades that turn away.'),(k3,'Shutter','Slats that roll up into the frame.'),(k4,'Force field','No steel at all. It fades out.'),(k5,'Vault','The wheel turns, bolts draw, it swings.'),(k6,'Airlock','Two lit halves, pistons and steam.')]
# ---------------- explosions: one every two seconds
R=random.Random(5); BL=[(R.uniform(0,6.283),R.uniform(.2,1),R.uniform(.6,1.2),R.uniform(0,.25)) for _ in range(26)]
def ramp(p,x,y,r,h):      # one ball of fire, h 1 white hot, 0 smoke
    if r<.8: return
    if h<.35: return puff(p,x,y,r*1.35,max(0,.35+h)*1.35)
    p.ell(x,y,r,r,'eye' if h>.85 else 'fire' if h>.55 else 'red' if h>.35 else 'dark',dim=.0 if h>.55 else .15); h>.6 and p.ell(x-r*.15,y-r*.1,r*.55,r*.55,'eye')
def balls(p,x,y,f,R_,n,rise=0,life=1):
    for a,v,s,dl in sorted(BL[:n],key=lambda q:-q[1]):
        g=(f-dl*.5)/life
        if 0<g<1: d=R_*1.4*v*(1-(1-g)**3); ramp(p,x+math.cos(a)*d,min(FL-2,y+math.sin(a)*d*.9)-rise*g*g*2,s*R_*.42*min(1,g*7)*(1-g*g*.35),1-g*1.35-v*.12)
def ring_(p,x,y,r,k,c='W'): d=np.abs(np.hypot(XX-x,YY-y)-r); m=d<1.2; p.a[m]=p.a[m]*(1-k)+RGBA(c)*k
def trails(p,x,y,f,n=9,c='YOor'):
    for k in range(n):
        a=-math.pi*(.08+.84*k/(n-1)); v=60+BL[k][1]*60
        for j in range(7): g=f-j*.025; 0<g<.95 and (p.ell(x+math.cos(a)*v*g,min(FL-1,y+math.sin(a)*v*g+110*g*g),2.4-j*.3,2.4-j*.3,'eye' if j<1 else 'fire') if j<4 and f<.75 else puff(p,x+math.cos(a)*v*g,min(FL-1,y+math.sin(a)*v*g+110*g*g),3+j*.3,.6-f*.5))
def flash(p,x,y,f): f<.09 and p.glow(x,y,90,'W',.95*(1-f/.09)) or p.glow(x,y,64,'O',.7*max(0,1-f/.5))
def now(p,x,y,f):      # what the game does today
    f<.42 and ring_(p,x,y,41*min(1,f/.42),1-f/.42); f<.3 and p.ell(x,y,20*min(1,f*8),20*min(1,f*8),'eye' if f<.12 else 'fire'); p.dots(x,y,20,46,'YO',3,f/.6); [p.ell(x+math.cos(q[0])*(10+q[1]*16*f),y+math.sin(q[0])*(10+q[1]*16*f)-9*f,max(.8,3-2.4*f),max(.8,3-2.4*f),'dark') for q in BL[:14] if f<1]
def x1(p,x,y,f): flash(p,x,y,f); balls(p,x,y,f,26,20,6,.9)
def x2(p,x,y,f): flash(p,x,y,f); f<.5 and (ring_(p,x,y,70*(f/.5)**.6,.9*(1-f/.5)),ring_(p,x,y,62*(f/.5)**.6,.5*(1-f/.5),'O')); balls(p,x,y,f*1.3,22,16,0,.8)
def x3(p,x,y,f): flash(p,x,y,f); balls(p,x,y,f*1.2,20,14,4,.8); trails(p,x,y,f)
def x4(p,x,y,f):
    if f<.22: [p.beam(x+math.cos(q[0])*40*(1-f/.22),y+math.sin(q[0])*40*(1-f/.22),x+math.cos(q[0])*48*(1-f/.22),y+math.sin(q[0])*48*(1-f/.22),'T',.6) for q in BL[:16]]; p.ell(x,y,3+f*14,3+f*14,'teal'); return
    g=f-.22; g<.08 and p.glow(x,y,90,'T',.9); 
    if g<.6: r=34*(g/.6)**.4; ring_(p,x,y,r+3,1-g/.6,'T'); [p.beam(x+math.cos(q[0])*r*.3,y+math.sin(q[0])*r*.3,x+math.cos(q[0])*(r+q[1]*16),y+math.sin(q[0])*(r+q[1]*16),'t',1.2,1-g/.6) for q in BL[:13]]; p.ell(x,y,18*(1-g/.6),18*(1-g/.6),'eye'); 
    p.dots(x,y,30,54,'TtW',4,g/.8)
def x5(p,x,y,f):
    flash(p,x,y,f); h=min(1,f*1.6); 
    if f<1.2: [ramp(p,x+math.sin(k*2+f*6)*3,y+6-k*7*h,7*(1-f*.5),1-f*1.1-k*.04) for k in range(5)]; [ramp(p,x+math.cos(k*.9)*13*h,y-34*h-abs(math.sin(k*.9))*7*h+4,9*(1.05-f*.6)*min(1,f*6),1.05-f*1.1+.1*math.sin(k)) for k in range(7)]; [ramp(p,x+s*(8+k*9)*h,FL-3,5*(1-f*.7),.9-f*1.2) for s in (-1,1) for k in range(4)]
def x6(p,x,y,f):
    f<.45 and ring_(p,x,y,78*(f/.45)**.6,.8*(1-f/.45)); [puff(p,x+math.cos(q[0])*26*q[1]*min(1,f*3),y-6+math.sin(q[0])*18*q[1]*min(1,f*3)-26*max(0,f-.15),(8+f*5)*q[2]*min(1,f*4),.95-f*.6) for q in BL if f<1.6]; balls(p,x,y,f*1.15,27,24,5,.85); trails(p,x,y,f,11); flash(p,x,y,f); p.glow(x,FL,26,'O',.6*max(0,1-f/1.7)); p.dots(x,y-10,24,40,'YOo',8,f/1.5)
def ex(fn):
    def g(t):
        c=t%2.4; p=base(0 if t<2.4 else 2 if t<4.8 else 4); x,y=70,96
        if c<.5: p.spr(cell('things3',96,0),x,FL); 
        else: 
            f=c-.5; p.a[104:113,56:84]=RGBA('k')*.7; fn(p,x,y,f); f<.3 and p.a.__iadd__(0); 
            if f<.35: p.a=np.roll(p.a,int(3*math.sin(f*60)*(1-f/.35)),0)
        p.hero(18,FL,t); return p
    return g
X_=[(ex(now),'X0  Now','What the game has today, drawn again.'),(ex(x1),'X1  Rolling fire','Balls of fire that cool to smoke.'),(ex(x2),'X2  Shock wave','Two rings run out ahead of it.'),(ex(x3),'X3  Burning pieces','Bits fly off and trail fire.'),(ex(x4),'X4  Plasma','Drawn in, then a star of light.'),(ex(x5),'X5  Tower of fire','Climbs, and runs along the floor.'),(ex(x6),'X6  All of it','Shock, fire, pieces, smoke, glow.')]
E2=[('Lasers','L',L__,3),('Doors, for the red card and the race','K',K_,3),('Explosions','X',X_,4)]
def sheet2(k,t):
    T,L,X,N=E2[k]; w=390 if N==3 else 294; s=w-6; h=round(s*84/128); RR=-(-len(X)//N); o=Image.new('RGB',(w*N+6,(46+RR*(h+54))//2*2),(20,20,28)); d=ImageDraw.Draw(o); d.text((12,8),T,fill='white',font=F(24))
    for n,(fn,nm,a) in enumerate(X): x,y=6+n%N*w,46+n//N*(h+54); o.paste(crop(fn(t)).resize((s,h),0),(x,y)); d.text((x+4,y+h+3),nm if L=='X' else f'{L}{n+1}  {nm}',fill=(255,224,130),font=F(18)); d.text((x+4,y+h+27),a,fill=(225,228,240),font=F(14 if N==3 else 13,0))
    return o
def go(a): return sheet2(*a)
if __name__=='__main__':
    with ProcessPoolExecutor(12) as e:
        if len(sys.argv)>1: [i.save(O+f'm{n}.png') for n,i in enumerate(e.map(go,[(k,float(t)) for k in range(3) for t in sys.argv[1:]]))]
        else:
            for k,nm,n in ((0,'8_lasers',150),(1,'9_doors',120),(2,'10_explosions',144)): enc(f'/tmp/stowaway_options_{nm}.mp4',*sheet2(k,0).size,e.map(go,[(k,i/20 if k<2 else i/30) for i in range(n)],chunksize=4),fps=20 if k<2 else 30,crf=21)
