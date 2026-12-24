"""Ten new boss fights, thought out from how they are fought: python fights.py <seconds..> for stills, nothing for the films"""
from more import *
_st=stripes
def stripes(p,a,b,c,d): _st(p,int(a),int(b),int(c),int(d))
def floor(p,n): p.a[104:128]=np.array(SC[n],float)[104:128]
def whip(p,x,y,t,t0,fl=0):
    f=(t-t0)/.3
    if 0<=f<1: s=-1 if fl else 1; a=-1.9+2.3*min(1,f*2); p.cap(x+s*4,y-8,x+s*(4+13*math.cos(a)),y-8+13*math.sin(a),1,.6,'teal')
def boom(p,x,y,f,k=.7):
    if 0<=f<1.5: flash(p,x,y,f) if f<.3 else None; balls(p,x,y,f*1.2,16,int(18*k),4,.8)
def rnear(p,x,y,s=1): pass
def tag(p,s,x,y,c='Y'): im=p.im(); text(im,x,y,s,c); p.a=np.array(im,float)
def ray(p,P,c='R',w=1.5):
    for a,b in zip(P,P[1:]): p.beam(*a,*b,c,w)
def plate(p,x,y,w,h,r='steel'): p.box(int(x),int(y),int(w),int(h),r,.85,.35); p.a[int(y),max(0,int(x)):max(0,int(x+w))]=RGBA('l')
def wd(p,x,y,t,hot=0,dead=0):      # the Warden: a prison guard with one eye
    s=math.sin(t*3)*1; 
    for k in (-1,1): p.cap(x+k*9,y+14,x+k*13,y+25,5,4,'dark',band=4); plate(p,x+k*13-7,104-5,14,5)
    p.ell(x,y+2,20,17,'steel',tex='rivet'); p.box(int(x-17),int(y-3),34,5,'fire',.6,.3); stripes(p,int(x-17),int(y-3),int(x+17),int(y+1)); 
    for k in (-1,1): p.ell(x+k*21,y-6,8,8,'steel',tex='seam'); p.cap(x+k*22,y,x+k*24,y+14+s,4,5,'dark',band=4)
    p.ell(x,y-19+s,13,11,'steel'); p.box(int(x-12),int(y-22+s),20,8,'dark',.4,.1); e='red' if not dead else 'dark'; p.ell(x-5,y-18+s,3.6,3.6,e if not hot else 'eye'); hot and p.glow(x-5,y-18+s,16,'R',.8)
def n1(t):
    p=base(3); q=lambda a:-.785 if a else .785; turned=t>3.7; mir(p,20,94,-.785 if turned else 0.2); mir(p,20,28,.785); mir(p,98,28,-.785+1.57); hit=5.6<t<7
    wd(p,98+(shake(t,5.7,6.6)),74,t,1 if 1<t<2.7 or 4.6<t<5.6 else 0); ex,ey=93,56
    if 1.6<t<2.7: f=(t-1.6)/1.1; gx=lerp(80,14,f); ray(p,[(ex,ey),(gx,103)]); zap(p,gx,103,t)
    if 5.0<t<6.4: ray(p,[(ex,ey),(20,94)]); ray(p,[(20,94),(20,28),(98,28),(98,46)]); p.glow(98,46,26,'Y',.8); p.dots(98,46,24,30,'YOW',int(t*6),(t*6)%1)
    x=50 if t<2.9 else lerp(50,34,(t-2.9)/.5) if t<4.2 else lerp(34,56,(t-4.2)/.6); g=lerp(80,14,(t-1.6)/1.1) if 1.6<t<2.7 else -99; j=30*max(0,1-abs(g-x)/20)
    p.hero(x,104-j,t,'air' if j else 'run' if 2.9<t<3.4 or 4.2<t<4.8 else 'idle',2.9<t<4.2); whip(p,x,104,t,3.6,1); t>6.4 and boom(p,98,60,t-6.4); return p
def beast(p,x,y,s,r,t,run,down=0):
    y+=0 if not run else abs(math.sin(t*14))*-2; q=5 if down else 0
    for k in range(3): a=math.sin(t*14+k*2)*4*run; p.cap(x-10+k*9,y-10+q,x-11+k*10+a,y-1,3.4,2,r,dim=.15)
    p.ell(x-s*2,y-15+q,16,11,r,tex='scale'); 
    for k in range(4): p.spike(x-s*2-9+k*6,y-23+q,-1.57-s*.4,7,2.4)
    p.ell(x+s*13,y-13+q,8,8,r); p.cap(x+s*16,y-18+q,x+s*22,y-20+q,3,2,'bone'); p.cap(x+s*16,y-8+q,x+s*23,y-8+q,3,2,'bone'); eye(p,x+s*14,y-15+q,2.6,(s,0),.3 if down else 1)
def arc(p,x0,y0,x1,y1,t,c='T'):
    r=random.Random(int(t*20)); P=[(x0,y0)]+[(lerp(x0,x1,k/8),lerp(y0,y1,k/8)+r.uniform(-5,5)) for k in range(1,8)]+[(x1,y1)]; [p.beam(*a,*b,c,.8,.9) for a,b in zip(P,P[1:])]
def n2(t):
    p=base(4); f=lerp(0,1,(t-1.4)/1.0) if t<5 else lerp(1,0,(t-5.6)/1.2); f=max(0,min(1,f)); a=lerp(16,45,f*f); b=lerp(112,83,f*f); st=2.4<t<5.2; run=1 if 1.4<t<2.4 else .5 if t>5.6 else 0
    not st and arc(p,a+14,74,b-14,74,t); beast(p,a+(shake(t,.8,1.4)),104,1,'teal',t,run,st); beast(p,b-(shake(t,.8,1.4)),104,-1,'purple',t+.3,run,st)
    if 2.4<t<2.9: p.dots(64,90,30,40,'YWl',2,(t-2.4)/.5); p.glow(64,90,40,'W',.8*(1-(t-2.4)*2))
    if st: [p.a.__setitem__((slice(int(70+2*math.sin(t*6+k)),int(72+2*math.sin(t*6+k))),slice(int(x+7*math.cos(t*5+k*2.1)),int(x+2+7*math.cos(t*5+k*2.1)))),RGBA('Y')) for x in (45,83) for k in range(3)]
    j=0 if t<1.75 else 44*math.sin(min(1,(t-1.75)/1.2)*3.14) if t<2.95 else 0; x=64; p.hero(x,104-j if t<2.95 else 92-0,t,'air' if j>1 else 'idle',int((t*1.6))%2 if 3<t<5 else 0) if not 2.95<=t<5.3 else p.hero(64,84 if t<5.2 else 104,t,'idle',int(t*2.4)%2)
    [whip(p,64,84,t,k,int(k*2.4)%2) for k in (3.2,3.7,4.2,4.7)]; return p
def n3(t):
    p=base(0); fall=max(0,min(1,(t-4.6)/.7)); st=int(t/1.1)%2; f=(t%1.1)/1.1; L=[34,86]; up=[0,0]; 
    if t<4.2: up[st]=26*math.sin(min(1,f*1.6)*3.14) if f<.62 else 0
    hx,hy=60+4*math.sin(t*1.4),42; 
    if fall: hx,hy=lerp(60,98,fall),42+48*fall*fall
    for k in (0,1): kx=(L[k]+hx)/2+(-14 if k==0 else 14)*(1-fall); ky=min(66,(hy+104)/2-8)+fall*22; p.cap(hx+(-9 if k==0 else 9),hy+8,kx,ky-up[k],4.4,4,'steel',band=7,dim=.1*k); p.ell(kx,ky-up[k],5,5,'dark'); p.cap(kx,ky-up[k],L[k],98-up[k],4,3.4,'steel',band=7,dim=.1*k); plate(p,L[k]-9,99-up[k],18,5)
    p.ell(hx,hy,21,13,'steel',tex='rivet'); p.ell(hx,hy-9,12,8,'steel'); p.box(int(hx-15),int(hy-1),30,6,'dark',.4,.1); lx=hx+10*math.sin(t*2.2); p.ell(lx,hy+2,3.4,2.8,'red' if not fall else 'fire'); p.glow(lx,hy+2,12,'R',.5); [p.cap(hx+s*12,hy+11,hx+s*13,hy+18,2.6,2,'dark') for s in (-1,1)]
    if t<4.2 and .62<f<.95: g=(f-.62)/.33; [p.dots(L[st],102,14,24,'sln',st,g)]; ring_(p,L[st],104,30*g,.7*(1-g))
    if t>3: g=min(1,(t-3)/.7); p.beam(L[0],96,lerp(L[0],L[1],g),96+3*math.sin(g*3.14),'B',.9,.9); p.beam(L[0],93,lerp(L[0],L[1],g),94,'b',.8,.9)
    if 5.2<t<5.6: p.dots(98,100,30,40,'slnY',7,(t-5.2)/.4)
    x=60 if t<2.6 else lerp(60,20,(t-2.6)/.4) if t<3 else lerp(20,102,(t-3)/.7) if t<3.8 else lerp(102,56,(t-3.8)/.7) if t<4.6 else lerp(56,74,(t-5.4)/.4); p.hero(x,104,t,'run' if 2.6<t<4.5 or 5.4<t<5.8 else 'idle',2.6<t<3 or 3.8<t<4.6); [whip(p,x,104,t,k) for k in (5.9,6.4,6.9)]; [p.dots(88,92,12,18,'YOW',int(k*9),(t-k)/.4) for k in (6.,6.5,7.)]; return p
def n4(t):
    p=base(5); br=t>6.3; r=random.Random(3); 
    if not br: p.ell(64,38,24,21,'dark',dim=.1); 
    y=38+math.sin(t*2)*1.5+(0 if not br else min(1,(t-6.3)/.5)**2*54); p.ell(64,y,16,12,'purple',tex='ring'); [p.ell(64+k*6,y-6+abs(k)*1.5,6,6,'purple',tex='ring',dim=-.05) for k in (-2,-1,0,1,2)]; eye(p,64,y+4,5,(math.sin(t),.6),1 if not br else .3); [p.cap(64+k*5,y+9,64+k*7+3*math.sin(t*3+k),y+21,1.8,.7,'purple') for k in (-2,-1,0,1,2)]
    if not br: d=np.hypot((XX-64)/25,(YY-38)/22); m=(d<1.03)&(d>.93); p.a[m]=p.a[m]*.3+RGBA('T')*.7; m=(d<.9)&(d>.8)&(XX<56)&(YY<34); p.a[m]=p.a[m]*.4+RGBA('W')*.6; p.box(40,14,48,6,'steel'); 
    cr=lambda x,y:(p.box(int(x-5),int(y-5),11,11,'tan',.9,.4),p.glow(x,y,13,'Q',.6))
    if t>4.0 and not br: [p.beam(64+a,38+b,64+c,38+d,'W',.5,.9) for a,b,c,d in ((0,18,-8,6),(-8,6,-16,8),(-8,6,-2,-8))+(((-2,-8),(8,-14)) and ((-2,-8,8,-14),(0,18,10,10)) if t>5.6 else ())]
    hx=34
    def throw(t0,sx,back):
        f=t-t0
        if 0<f<.9: cr(sx,lerp(98,60,f/.9)+math.sin(f*20))
        elif .9<f<1.4: g=(f-.9)/.5; cr(lerp(sx,hx+12,g),lerp(60,96,g))
        elif back and 1.4<f<1.9: g=(f-1.4)/.5; cr(lerp(hx+12,60,g),lerp(96,46,g))
        elif 1.9<f<2.3 and back: p.dots(60,48,24,30,'cBTW',4,(f-1.9)/.4)
        elif not back and 1.4<f<1.8: p.dots(hx+14,100,20,26,'cBbC',4,(f-1.4)/.4)
    throw(.2,100,0); throw(2.1,96,1); throw(3.9,20 if 0 else 104,1); p.hero(hx-(10 if 1.2<t<1.8 else 0),104,t,'idle'); [whip(p,hx,104,t,k) for k in (3.4,5.2)]
    br and t<7 and p.dots(64,40,50,60,'TWt',5,(t-6.3)/.7); return p
def n5(t):
    p=base(2); push=t<2.6; pull=3.2<t<5.6; x=100+(shake(t,5.7,6.4)); [p.spike(q,103,-1.57,9,2.6,'steel') for q in (4,10,16)]
    p.box(int(x-20),96,40,8,'dark',.6,.2); [p.ell(x-16+k*8,100,3.6,3.6,'steel') for k in range(5)]; p.ell(x,84,18,13,'fire',tex='rivet'); p.box(int(x-15),80,18,7,'dark',.4,.1); p.ell(x-8+3*math.sin(t*2),83,2.8,2.8,'red'); c='T' if push else 'R'
    for s in (-1,1): p.cap(x-8,70+s*0,x-14,58+s*11,6,6,'red'); p.cap(x-14,58+s*11,x-26,58+s*11,6,6,'red'); p.cap(x-26,58+s*11,x-31,58+s*11,6,6,'steel')
    if push or pull:
        p.glow(x-34,58,22,c,.5)
        for k in range(5): g=(t*1.4+k/5)%1; g=g if push else 1-g; R=14+g*70; A=.75; [p.a.__setitem__((min(127,max(0,int(58+math.sin(a)*R*.7))),min(127,max(0,int(x-30-math.cos(a)*R)))),p.a[min(127,max(0,int(58+math.sin(a)*R*.7))),min(127,max(0,int(x-30-math.cos(a)*R)))]*.3+RGBA(c)*.7) for a in np.linspace(-A,A,int(R*1.6))]
    hx=lerp(56,32,t/2.4) if push else lerp(32,50,(t-3.2)/1.8) if t<5 else 50 if t<5.6 else lerp(50,74,(t-6)/.5); p.hero(hx,104,t,'run' if t<5.6 or 6<t<6.5 else 'idle',0 if push or t>5.6 else 1)
    if 4<t<5.6: g=max(0,(t-4.4)/1.2); p.spr(cell('things3',96,0),lerp(44,x-28,g**1.6),lerp(104,64,g**1.6))
    if pull: [gem(None,0,0) if 0 else p.ell(lerp(20+k*16,x-32,min(1,max(0,(t-3.4-k*.2)))**2),lerp(100,58,min(1,max(0,t-3.4-k*.2))**2),2.4,2.4,'teal') for k in range(3)]
    t>5.6 and boom(p,x-28,60,t-5.6,.9); [whip(p,hx,104,t,k) for k in (6.6,7.1)]; return p
def n6(t):
    p=base(0); p.box(0,34,128,4,'steel'); [p.ell((k*12-t*0)%132,40,2.4,2.4,'dark') for k in range(11)]; got=t>2.6; lost=t>5
    x,y=92,72+2*math.sin(t*2.4); 
    if lost: y=min(94,72+(t-5)**2*60)
    def saw(X,Y): p.ell(X,Y,9,9,'steel',rot=t*9,tex='seam'); [p.spike(X+8*math.cos(t*9+k*.785),Y+8*math.sin(t*9+k*.785),t*9+k*.785+.8,4,1.6,'steel') for k in range(8)]; p.ell(X,Y,3,3,'fire')
    def gun(X,Y): p.cap(X+6,Y,X-12,Y,4.4,3.4,'dark',band=5); p.ell(X+5,Y,5.4,5.4,'steel'); p.ell(X-13,Y,2,2,'red')
    b=lambda t0,sp=26:128-(t-t0)*sp
    if t<2.2: X=b(0)+0; saw(max(92,X),46)
    if got and t<7.9: a=x-17 if t<3.2 or t>4.4 else lerp(x-17,x-60,math.sin((t-3.2)/1.2*3.14)); Y=y+4 if not lost else 95; p.cap(x-8,y+2,a,Y,3,3,'steel',band=5); saw(a,Y)
    g=b(2.9); 
    if 2.9<t<4.6: gun(g,46)
    elif 4.6<t<5.2: f=(t-4.6)/.6; gun(lerp(84,60,f),lerp(46,100,f*f)); 
    p.ell(x,y,15,14,'steel',tex='seam'); p.ell(x,y,8,8,'dark'); eye(p,x,y,5,(-1,.4),1 if not lost else .3); 
    if not lost: [p.cap(x+k*6,y-13,x+k*9,y-24,1.6,1.2,'steel') for k in (-1,1)]; p.glow(x,y+16,12,'T',.5)
    hx=44 if t<4 else lerp(44,70,(t-4)/.4) if t<5.2 else 70; j=30*math.sin((t-4)/.9*3.14) if 4<t<4.9 else 26*math.sin((t-3.3)/.7*3.14) if 3.3<t<4 else 0; p.hero(hx,104-max(0,j),t,'air' if j>1 else 'idle'); whip(p,hx,104-max(0,j),t,4.35); [whip(p,hx,104,t,k) for k in (5.7,6.2,6.7)]; [p.dots(84,92,12,18,'YOW',int(k*7),(t-k)/.4) for k in (5.8,6.3,6.8)]
    4.55<t<5 and p.dots(80,48,14,20,'YOW',1,(t-4.55)/.45); return p
def shade(p,x,y,t,st,fl):
    im=Image.new('RGBA',(128,128),(0,0,0,0)); q=Pic(Image.new('RGB',(128,128),(255,0,255))); q.hero(x,y,t,st,fl); m=~((q.a[...,0]>250)&(q.a[...,1]<5)&(q.a[...,2]>250)); p.glow(x,y-7,16,'R',.6); l=q.a.mean(2)/255; p.a[m]=(RAMP['void'][0]*(1-l[...,None])+RGBA('R')*l[...,None]*1.1)[m]
def n7(t):
    p=base(1); p.a[104:128,84:104]=RGBA('k')*.6; [p.spike(q,122,-1.57,14,3,'steel') for q in (88,94,100)]; 
    im=p.im(); d=D(im); [d.point((63,y),fill=rgb('n')) for y in range(20,104,4)]; p.a=np.array(im,float); p.box(28,84,16,4,'steel')
    j=lambda a,b,h:h*math.sin((t-a)/(b-a)*3.14) if a<t<b else 0
    x=lerp(54,24,(t-.5)/1.1) if t<1.8 else lerp(24,52,(t-2)/1) if t<3.2 else lerp(52,34,(t-3.8)/.7) if t<7 else 34; h_=j(.8,1.5,26)+j(2.3,3,22)
    if t>3.7: h_=20*min(1,(t-3.7)/.4) if t<6.9 else 20
    run=.5<t<1.6 or 2<t<3 or 3.8<t<4.5; st='air' if j(.8,1.5,26)+j(2.3,3,22)>1 or 3.7<t<4.1 else 'run' if run else 'idle'; fl=.5<t<1.8 or t>3.5
    p.hero(x,104-h_,t,st,fl); X=128-x; fy=104-h_ if t<4.2 else 104-h_+min(1,((t-4.2)/.5))**2*40
    if t<4.7: shade(p,X,fy,t,st,not fl)
    if 4.6<t<5.4: p.dots(94,112,40,40,'RrQW',4,(t-4.6)/.8)
    if t>5.6: k=min(1,(t-5.6)/.8); p.glow(110,98,20*k,'R',.7); shade(p,110,104,t,'idle',1) if t>6.2 else None
    if t<3: 1.6<t<2 and p.beam(108,94,66,94,'R',.8,.8)
    return p
RP=random.Random(9); SW=[(RP.uniform(-1,1),RP.uniform(-1,1),RP.random()) for _ in range(170)]
def n8(t):
    p=base(4)
    def ball(k): a,b,c=SW[k]; q=c*6.283+t*3; r=17*math.sqrt(abs(a)); return 92+r*math.cos(q),48+r*math.sin(q)
    def fist(k): a,b,c=SW[k]; f=max(0,min(1,(t-1.8)/.35)); return lerp(92,56,min(1,(t-1.2)/.5))+a*13,lerp(38,92,f*f)+b*12
    def wave(k): a,b,c=SW[k]; X=lerp(140,-20,(t-3)/1.6)+a*16; return X,104-abs(b)*26*(1-abs(a))
    def burst(k): a,b,c=SW[k]; f=min(1,(t-5.3)/.4); q=c*6.283; return 90+math.cos(q)*f*(20+44*abs(a)),70+math.sin(q)*f*(14+34*abs(b))
    M=[(0,ball),(1.2,fist),(2.6,ball),(3.0,wave),(4.6,ball),(5.3,burst),(7.2,ball)]; i=max(j for j,(a,_) in enumerate(M) if t>=a); a,f1=M[i]; f0=M[i-1][1] if i else ball; g=min(1,(t-a)/.3)
    for k in range(170):
        x1,y1=f1(k); x0,y0=f0(k); x,y=lerp(x0,x1,g)+math.sin(t*20+k),lerp(y0,y1,g)+math.cos(t*17+k*2); X,Y=int(x),int(min(102,y))
        if k==0: 
            if 5.3<t<7.2: X,Y=(80,76); p.glow(X,Y,13,'Y',.8); p.ell(X,Y,4,4,'eye'); 
            continue
        if 0<=X<126 and 18<=Y<126: p.a[Y:Y+2,X:X+3]=RAMP['purple'][1+k%4]; (k%5==0) and p.a.__setitem__((Y,X+1),RGBA('T'))
    if 2.1<t<2.6: p.dots(56,102,24,36,'snlq',2,(t-2.1)/.5)
    if 4.8<t<5.3: q=(t-4.8)/.5; p.spr(cell('things3',96,0),lerp(48,88,q),lerp(98,66,q)-14*math.sin(q*3.14))
    5.3<t and boom(p,90,62,t-5.3,.7); hx=56 if t<1.3 else lerp(56,34,(t-1.3)/.4) if t<5.9 else lerp(34,66,(t-5.9)/.5); g=lerp(140,-20,(t-3)/1.6) if 3<t<4.6 else 999; j=44*max(0,1-abs(g-hx)/26)+(16*math.sin((t-6.2)/.7*3.14) if 6.2<t<6.9 else 0); p.hero(hx,104-j,t,'air' if j>1 else 'run' if 1.3<t<1.7 or 5.9<t<6.4 else 'idle',1.3<t<1.7); whip(p,hx,104-j,t,6.45); 6.6<t<7.1 and p.dots(80,76,26,34,'YWO',3,(t-6.6)/.5); return p
def n9(t):
    p=base(5); sc=t*22; p.a[104:128]=np.array(SC[5],float)[60:84]; im=p.im(); 
    tex(im,0,0,14,128); tex(im,114,0,14,128); p.a=np.array(im,float); r=0
    P=[(k,(18 if k%2 else 66)+14,20-k*30+sc) for k in range(-4,14)]
    for k,x,y in P:
        if -4<y<122: p.box(int(x),int(y),34,4,'steel')
    hop_=t*22/30; k=int(hop_); f=hop_-k; kk=k-2; sx=lambda q:(18 if q%2 else 66)+31; X=lerp(sx(kk),sx(kk+1),min(1,f*1.7)); Y0=20-kk*30+sc; Y=Y0-30*min(1,f*1.7)-10*math.sin(min(1,f*1.7)*3.14); 
    hit=3.6<t<6; d=0 if t<3.6 else 26*math.sin((t-3.6)/2.4*3.14) if hit else 0; my=100+d+3*math.sin(t*5); op=.6+.4*math.sin(t*7) if not hit else .2
    for s in (-1,1): 
        for q in (0,1): a=math.sin(t*4+q*2+s); p.cap(64+s*(26+q*10),my+20,64+s*(40+q*4+a*4),my-6-q*10,5,3.4,'green'); p.cap(64+s*(40+q*4+a*4),my-6-q*10,64+s*(34+q*8+a*6),my-24-q*12,3.4,1.2,'green'); p.spike(64+s*(34+q*8+a*6),my-24-q*12,-1.57,6,1.6)
    p.ell(64,my+16,44,24,'green',tex='scale'); p.ell(64,my+4,28,5+op*8,'red',dim=.25); p.ell(64,my+6,20,2+op*5,'dark',dim=.4); [p.spike(38+k*7.4,my+2-op*6+abs(k-3.5)*1.2,1.57,7,2.4) for k in range(8)]; [p.spike(41+k*6.6,my+12+op*5,-1.57,6,2) for k in range(8)]; [eye(p,64+k*13,my-6-op*3+abs(k)*3,4.4-abs(k)*.6,(0,-1),1 if not hit else .4) for k in (-2,-1,0,1,2)]
    if 2.7<t<3.6: q=(t-2.7)/.9; p.spr(cell('live',32,0),lerp(78,64,q),lerp(52,98,q*q))
    elif t<=2.7: kx=[(x,y) for k,x,y in P if k==3-0]; [p.spr(cell('live',32,0),x+12,y) for x,y in kx if y>0]
    3.6<t and boom(p,64,96,t-3.6,.9); p.hero(X,min(104,Y),t,'air' if f*1.7<1 else 'idle',sx(kk+1)<sx(kk)); 6.4<t and p.glow(64,12,40,'W',.5*min(1,t-6.4)); return p
def n10(t):
    p=base(3); PL=[(26,38),(102,38),(26,70),(102,70)]; out=[t>3.1,0,t>6.4,0]; n=sum(map(bool,out)); hx=lerp(64,40,t/.6) if t<1 else 0
    for k,(x,y) in enumerate(PL):
        s=1 if x<64 else -1; o=out[k]
        if not o: p.cap(x+s*4,y,64-s*20,52,2,2,'dark',band=4); p.ell(x,y,5,5,'fire'); p.glow(x,y,11,'O',.4+.2*math.sin(t*6)); 
        else: a=.6*math.sin(t*5)*max(0,1-(t-(3.1 if k==0 else 6.4))); p.cap(64-s*20,52,64-s*26+a*10,84,2,2,'dark',band=4); int(t*9)%3==0 and p.dots(64-s*26+a*10,84,6,10,'YWT',int(t*9),.4)
        p.box(int(x-6 if s>0 else x+2),y-6,5,12,'steel')
    p.ell(64,52,25,23,'steel',tex='rivet'); p.ell(64,52,19,17,'dark'); 
    for yy in range(38,68,3): m=(np.abs(YY-yy)<.6)&(np.hypot((XX-64)/18,(YY-52)/16)<1); p.a[m]=p.a[m]*.6+RGBA('r')*.4
    p.ell(64+7*math.sin(t*1.3),52+3*math.sin(t*2),9-n*1.5,9-n*1.5,'red' if n<2 else 'fire'); p.ell(64+7*math.sin(t*1.3),52+3*math.sin(t*2),4,4,'eye'); p.glow(64,52,40,'R',.3 if int(t*9)%4 or n==0 else 0)
    c=int(t/1.3); f=(t%1.3)/1.3; cols=[(14,74,100),(44,64,114),(14,64,94),(44,64,114),(14,84,114),(74,94,114),(14,34,84)][c%7]
    for x in cols: 
        if f<.4: p.beam(x,20,x,103,'R',.4,.5)
        elif f<.85: p.beam(x,20,x,103,'R',1.4); p.glow(x,103,10,'R',.5)
    K=[(0,64,0),(.5,54,0),(1.2,30,0),(1.6,26,0),(1.9,26,46),(3.1,26,46),(3.4,28,0),(3.9,24,0),(4.4,30,0),(5.2,26,0),(5.4,26,14),(6.4,26,14),(6.7,30,0),(8,54,0)]; i=max(j for j in range(len(K)) if t>=K[j][0]); a=K[i]; b=K[min(len(K)-1,i+1)]; q=(t-a[0])/max(.01,b[0]-a[0]); x=lerp(a[1],b[1],q); h_=lerp(a[2],b[2],q); hang=1.9<t<3.1 or 5.4<t<6.4
    p.hero(x+(math.sin(t*20) if hang else 0),104-h_,t,'air' if h_>1 else 'run' if a[1]!=b[1] else 'idle',1); [p.dots(26,y,20,26,'YWO',3,(t-a)/.5) for a,y in ((3.1,38),(6.4,70))]; return p
N_=[(n1,'The Warden, robot','ATTACK  a beam that rakes the floor','KILL  turn mirrors: its beam, its back'),(n2,'The Pair, aliens','ATTACK  charge you from both sides','KILL  jump late: they hit each other'),(n3,'The Strider, robot','ATTACK  stamps; each step a shock','KILL  rope its legs and it falls'),(n4,'The Mind, alien','ATTACK  throws the room at you','KILL  whip it all back at the glass'),
 (n5,'The Magnet, robot','ATTACK  pushes you on to spikes, then pulls','KILL  let it pull in your bomb'),(n6,'The Unfinished, robot','ATTACK  each part it fits, a new weapon','KILL  knock its parts off the belt'),(n7,'The Copy, alien','ATTACK  does all you do, mirrored','KILL  walk it into its own trap'),(n8,'The Swarm, aliens','ATTACK  a fist, then a wave','KILL  scatter it, hit the bright one'),
 (n9,'The Climber, alien','ATTACK  comes up the shaft after you','KILL  drop barrels in it, reach the airlock'),(n10,'The Ship itself, robot','ATTACK  curtains of light, a new pattern each','KILL  hang on its plugs till they come out')]
def sheet3(half,t):
    o=Image.new('RGB',(1176,46+2*372),(20,20,28)); d=ImageDraw.Draw(o); d.text((12,8),'New boss fights: how each attacks, and how it is killed',fill='white',font=F(24))
    for n,(fn,N,a,b) in enumerate(N_[half*5:half*5+5]): x,y=6+n%3*390,46+n//3*372; o.paste(fn(t).im().crop((0,14,128,113)).resize((384,297),0),(x,y)); d.text((x+4,y+300),f'F{half*5+n+1}  {N}',fill=(255,224,130),font=F(18)); d.text((x+4,y+324),a,fill=(255,170,170),font=F(14,0)); d.text((x+4,y+343),b,fill=(170,255,190),font=F(14,0))
    return o
def go3(a): return sheet3(*a)
def one3(a): return N_[a[0]][0](a[1]).im().crop((0,14,128,113)).resize((192,148),0)
# ---- the doors again, one block wide, seen from the side: 12 wide, 36 high
def wframe(p): wall(p,46,28,36,38,0); 
def way(p): p.a[68:104,58:70]=RGBA('k')*.0+np.array(SC[0],float)[68:104,58:70]*.75
def cl(p,fn): q=p.a.copy(); fn(); m=(XX>=57)&(XX<71)&(YY>=66)&(YY<104); q[m]=p.a[m]; p.a=q
def sock(p): p.box(55,64,18,4,'steel'); p.box(55,104,18,3,'steel')
def e1(t):
    p=base(0); wframe(p); o=op(t); d=o*17
    def f():
        p.box(58,int(66-d),12,19,'steel',.9,.4); p.box(58,int(87+d),12,18,'steel',.7,.3); stripes(p,58,int(80-d),70,int(84-d)); stripes(p,58,int(87+d),70,int(91+d)); [p.poly([(58+k*4,(85-d) if k%2 else 85-d),(62+k*4,85-d),(60+k*4,88-d)],'steel') for k in range(3)]
    cl(p,f); sock(p); lamp(p,o,64,61); steam(p,o,t) if 0 else [puff(p,64+s*9,100-o*20,6,.8*(1-o),.5) for s in (-1,1) if 0<o<1]; walkin(p,t); return p
def e2(t):
    p=base(1); wframe(p); o=op(t); cl(p,lambda:[p.poly([(58,68+k*9-(o*(9*k+9))),(70,68+k*9-(o*(9*k+9))-0),(70,78+k*9-(o*(9*k+9))),(64,81+k*9-(o*(9*k+9))),(58,78+k*9-(o*(9*k+9)))],'steel',(.95,.65)[k%2],(.5,.25)[k%2]) for k in (3,2,1,0)]); o<=0 and [p.glow(64,73+k*9,4,'R',.6) for k in range(4)]; sock(p); lamp(p,o,64,61); walkin(p,t); return p
def e3(t):
    p=base(2); wframe(p); o=op(t); d=int(o*36); cl(p,lambda:[p.box(59,66+k*5-d,10,5,'steel',.95,.3) for k in range(8)]+[stripes(p,59,100-d,69,104-d)]); p.box(54,56,20,11,'dark',.8,.3); p.ell(64,61,4,4,'steel',rot=o*9,tex='seam'); sock(p); lamp(p,o,79,72); walkin(p,t); return p
def e4(t):
    p=base(3); wframe(p); o=op(t)
    def f():
        m=(XX>=60)&(XX<68)&(YY>=68)&(YY<104); n=(BAY[YY%4,XX%4]+.47)>o; g=.5+.3*np.sin(YY*.6-t*9); p.a[m&n]=(p.a+(RGBA('R')-p.a)*g[...,None])[m&n]; e=m&n&((XX==60)|(XX==67)); p.a[e]=RGBA('O'); e=m&n&((YY-int(t*14))%7<1); p.a[e]=RGBA('Y')
    cl(p,f); sock(p); p.box(57,68,14,3,'dark'); p.box(57,101,14,3,'dark'); p.glow(64,86,26,'R',.5*(1-o)); lamp(p,o,64,61); walkin(p,t); return p
def e5(t):
    p=base(4); wframe(p); o=op(t); a=min(1,max(0,(t-1.3)/.9))*5; d=o*38
    cl(p,lambda:[p.box(58,int(66-d),12,39,'steel',.9,.45)]+[p.box(58,int(70+k*10-d),12,2,'dark') for k in range(4)]); 
    y=88-d; p.cap(55,y-9*abs(math.cos(a)),55,y+9*abs(math.cos(a)),1.6,1.6,'bone') if o<.6 else None; o<.6 and p.cap(55,y,60,y,1.6,2.4,'bone'); o<=0 and t<1.9 and [p.box(70,q,5,3,'bone') for q in (74,84,94)]; sock(p); lamp(p,o,64,61); walkin(p,t); return p
def e6(t):
    p=base(5); wframe(p); o=op(t); d=o*36
    cl(p,lambda:[p.box(58,int(68+d),12,36,'dark',.95,.5),p.box(60,int(72+d),8,9,'fire',.9,.6),p.box(58,int(68+d),12,2,'steel',1,.8),p.box(59,int(86+d),10,2,'steel'),p.box(59,int(92+d),10,2,'steel')]); sock(p); [p.cap(56,q,56,q+9,2.4,2.4,'steel',band=3) for q in (72,90)]; [p.cap(72,q,72,q+9,2.4,2.4,'steel',band=3) for q in (72,90)]; [puff(p,64+s*10,100-o*22,7,.9*(1-o),.5) for s in (-1,1) if 0<o<1]; lamp(p,o,64,61); walkin(p,t); return p
E_=[(e1,'Blast door','Two halves with steel teeth.'),(e2,'Blades','The iris from the side: four blades.'),(e3,'Shutter','Slats that roll up on a drum.'),(e4,'Force field','A curtain of light. It fades out.'),(e5,'Vault','Wheel turns, bolts draw, it lifts.'),(e6,'Airlock','Sinks into the floor, with steam.')]
def go4(t):
    w,s,h=390,384,252; o=Image.new('RGB',(1176,46+2*306),(20,20,28)); d=ImageDraw.Draw(o); d.text((12,8),'Doors, one block wide',fill='white',font=F(24))
    for n,(fn,nm,a) in enumerate(E_): x,y=6+n%3*w,46+n//3*306; o.paste(crop(fn(t)).resize((s,h),0),(x,y)); d.text((x+4,y+h+3),f'K{n+1}  {nm}',fill=(255,224,130),font=F(18)); d.text((x+4,y+h+27),a,fill=(225,228,240),font=F(14,0))
    return o
if __name__=='__main__':
    with ProcessPoolExecutor(12) as e:
        if len(sys.argv)>1:
            T=[float(v) for v in sys.argv[1:]]; I=list(e.map(one3,[(j,t) for j in range(10) for t in T])); W=len(T)
            for h in (0,1): 
                o=Image.new('RGB',(196*W,152*5)); [o.paste(I[(h*5+j)*W+i],(i*196,j*152)) for j in range(5) for i in range(W)]; o.save(O+f'f{h}.png')
            go4(2.5).save(O+'f2.png')
        else:
            for h,nm in ((0,'11_boss_fights_a'),(1,'12_boss_fights_b')): enc(f'/tmp/stowaway_options_{nm}.mp4',1176,790,e.map(go3,[(h,i/20) for i in range(158)],chunksize=4),fps=20,crf=21)
            enc('/tmp/stowaway_options_13_doors_narrow.mp4',1176,658,e.map(go4,[i/20 for i in range(116)],chunksize=4),fps=20,crf=21)
