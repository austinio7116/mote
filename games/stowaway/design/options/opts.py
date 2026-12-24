import os,sys,math,random; sys.path[:0]=[os.environ['SP']+'/opt',os.environ['SP']]
from art import *; from PIL import ImageDraw,ImageFont,ImageEnhance; from films import enc
from concurrent.futures import ProcessPoolExecutor
O=os.environ['SP']+'/opt/'; F=lambda n,b=1:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf'%('-Bold' if b else ''),n)
def re(i,a,b):
    m={tuple(int(P[x][k:k+2],16) for k in (0,2,4)):tuple(int(P[y][k:k+2],16) for k in (0,2,4)) for x,y in zip(a,b)}; o=i.copy(); p=o.load()
    for y in range(i.height):
        for x in range(i.width):
            if p[x,y][3]: p[x,y]=m.get(p[x,y][:3],p[x,y][:3])+(255,)
    return o
B['sleeper']=re(B['sleeper'],'vVuU','bBcC'); B['snap']=re(B['snap'],'vVuU','pPqQ'); B['gulp']=re(B['gulp'],'gGtT','oOyY')
B['cap']=A('''
...llll...
..lwwwwl..
.lwnnnnwl.
.lnnTTnnl.
..nnnnnn..
.yssllssy.
.nsslyssn.
.nsslyssn.
..ssssss..
..nn..nn..''')
HS=Image.open(G+'hero3.png').convert('RGBA'); GR,FO,TH=[lambda c,s=s:cell(s,(c&15)*16,(c>>4)*16) for s in ('gear','foes','live')]
def hero(r,c): return HS.crop((c*24,r*20,c*24+24,r*20+20))
BG=[]; HUE=[0]
for t,b in enumerate((3,5,6,7)):
    f=Image.open(O+f'r{t}.ppm').convert('RGB'); im=Image.new('RGB',(128,84)); k=Image.open(G+f'back{b}.png').convert('RGB').crop((40,24,168,92)); k=ImageEnhance.Brightness(ImageEnhance.Color(k).enhance(.45)).enhance(.62); im.paste(k,(0,0)); s=f.crop((64,79,112,97))
    for x in (0,48,96): im.paste(s,(x,66))
    BG.append(im)
def tex(im,x,y,w,h):      # a block of hull out of the floor strip
    k=BG[HUE[0]]; s=k.crop((0,66,96,84)); o=Image.new('RGB',(w,h))
    for b in range(0,h,18):
        q=s if b==0 else s.crop((0,9,96,18)).resize((96,9)); 
        for a in range(0,w,96): o.paste(q,(a,b)); b and o.paste(q,(a,b+9))
    im.paste(o,(x,y))
rgb=lambda c:tuple(int(P[c][k:k+2],16) for k in (0,2,4))
def D(im): return ImageDraw.Draw(im)
def S(im,i,x,y,fl=0,sy=1,a=1,rot=0):  # x middle, y foot
    if isinstance(i,str): i=B[i]
    if fl: i=i.transpose(Image.FLIP_LEFT_RIGHT)
    if sy!=1: i=i.resize((i.width,max(1,round(i.height*sy))),0)
    if rot: i=i.rotate(rot,Image.NEAREST,expand=True)
    m=i.split()[3]
    if a<1: m=m.point(lambda v:int(v*a))
    im.paste(i,(round(x-i.width/2),round(y-i.height)),m)
def H(im,x,y,t=0,st='idle',fl=0,a=1): S(im,hero(*{'idle':(0,int(t*5)%6),'run':(1,int(t*13)%12),'air':(2,0)}[st]),x,y,fl,a=a)
def glow(im,x,y,r,c,k=.35):
    p=im.load(); c=rgb(c)
    for j in range(-r,r+1):
        for i in range(-r,r+1):
            d=math.hypot(i,j)/r; X,Y=int(x)+i,int(y)+j
            if d<1 and 0<=X<128 and 0<=Y<84: q=k*(1-d)**1.3; p[X,Y]=tuple(int(u+(v-u)*q) for u,v in zip(p[X,Y],c))
def dots(im,x,y,n,r,c,seed,f):    # a burst, f 0..1
    if not 0<=f<1: return
    q=random.Random(seed); d=D(im)
    for _ in range(n):
        a=q.random()*6.283; v=q.uniform(.4,1)*r*f; X=x+math.cos(a)*v; Y=y+math.sin(a)*v+f*f*8; z=1 if f<.6 else 0; d.rectangle((X,Y,X+z,Y+z),fill=rgb(q.choice(c)))
def lerp(a,b,f): f=max(0,min(1,f)); return a+(b-a)*f
def hop(t,a,b,x0,x1,h,y=66): f=max(0,min(1,(t-a)/(b-a))); return lerp(x0,x1,f),y-h*4*f*(1-f)
F0=66
def walk(im,t,a,b,x0,x1,y=F0,fl=None):  # hero goes between a and b, else stands
    f=(t-a)/(b-a); x=lerp(x0,x1,f); H(im,x,y,t,'run' if 0<f<1 else 'idle',(x1<x0) if fl is None else fl); return x
def text(im,x,y,s,c='Y'): D(im).text((x,y),s,fill=rgb(c),font=F(8))
gem=lambda im,x,y:S(im,cell('things3',64,8,16,8).crop((0,0,16,8)),x,y)
# ---------------- creatures
def e1(im,t):
    if t<2.4: S(im,'mimic0',84,F0); walk(im,t,.3,2.3,16,64)
    elif t<5: f=t-2.4; S(im,'mimic1',84-min(f*30,12),F0-abs(math.sin(f*7))*5); x,y=hop(t,2.4,3.1,64,40,10); H(im,x,y,t,'air' if t<3.1 else 'idle')
    else: H(im,40,F0,t); dots(im,72,58,16,22,'lsnR',1,(t-5)/.8); S(im,GR(38 if 0 else 0),72,F0); glow(im,72,60,12,'Y')
def e2(im,t):
    tex(im,0,0,128,8); x=20+88*(.5-.5*math.cos(t*.785)); i=B['welder']; S(im,i,x,22)
    D(im).line((x,8,x,9),fill=rgb('s'))
    for k in range(5):
        f=(t*1.1+k*.2)%1; sx=20+88*(.5-.5*math.cos((t-f)*.785)); D(im).rectangle((sx,22+f*42,sx+1,24+f*42),fill=rgb('YyOo'[k%4]))
        if f>.9: dots(im,sx,64,5,8,'YO',k,(f-.9)*9)
    glow(im,x,22,10,'Y',.6); H(im,64,F0,t)
def e3(im,t):
    P_=lambda t:(lerp(14,100,t/3) if t<3 else lerp(100,30,(t-3.4)/2.6) if t>3.4 else 100, F0-(18*max(0,math.sin((t-1)*3.5)) if 1<t<1.9 else 0))
    x,y=P_(t); H(im,x,y,t,'run' if t<3 or 3.4<t<6 else 'idle',3.4<t); 
    if t>1: X,Y=P_(t-1); i=hero(1,int(t*13)%12); i=re(i,'','') ; q=Image.new('RGBA',i.size,rgb('P')+(255,)); q.putalpha(i.split()[3]); S(im,q,X,Y,3.4<t-1); D(im).point([(X+1,Y-12),(X+3,Y-12)],fill=rgb('R'))
def e4(im,t):
    tex(im,0,0,128,8); S(im,'snap',80,17); L=48 if t<2.2 else lerp(48,8,(t-2.2)/1.4) if t<3.6 else 8 if t<4.4 else lerp(8,48,(t-4.4)/2)
    D(im).line((80,15,80,16+L-6),fill=rgb('r'),width=1); D(im).rectangle((79,14+L-6,81,16+L-6),fill=rgb('R'))
    if t<2.2: walk(im,t,.2,2.2,20,80)
    elif t<4.4: H(im,80,F0-(48-L),t,'air')
    else: x,y=hop(t,4.4,5,80,96,0); H(im,96,min(F0,26+(t-4.4)**2*160),t,'air' if t<4.9 else 'idle')
def e5(im,t):
    X=lerp(14,72,t/2.6); walk(im,t,.8,2.6,36,64)if t<2.6 else H(im,*hop(t,2.6,3.3,64,30,16),t,'air' if t<3.3 else 'idle')
    if t<2.8:
        for k in range(4): S(im,cell('things3',0,0,1,1),0,0); D(im).ellipse((X-5+k*2,64-2*abs(math.sin(t*20+k)),X-3+k*2,67),fill=rgb('sln'[k%3]))
    if 2.6<t<6: f=min((t-2.6)*5,1) if t<5 else 6-t; h=int(15*max(f,0)); i=B['worm'].crop((0,0,12,max(1,h))); S(im,i,70,F0+1); dots(im,70,62,14,20,'lsn',3,(t-2.6)/.7)
def e6(im,t):
    walk(im,t,.5,3,20,60); cx,cy=(lerp(110,72,t/3),40); sp=9 if t<3.6 else 9+30*min(1,(t-3.6)*2) if t<5 else 39-30*min(1,(t-5)/2)
    for k in range(16): a=t*(3+k%5)+k*1.7; S(im,'bug',cx+math.cos(a)*sp*(.4+k%4*.2),cy+math.sin(a*1.3)*sp*.8,k&1)
    if 3.4<t<3.8: D(im).arc((58,38,86,62),200,340,fill=rgb('T'),width=2)
def e7(im,t):
    walk(im,t,.5,2,14,34); S(im,'nurse',100,F0-abs(math.sin(t*4))*2); a=min(1,max(0,(t-2)/2)); S(im,FO(8),66,F0,1,.45 if t<2 else lerp(.45,1,a))
    if 1<t<4.2:
        for k in range(4): f=(t*1.2+k*.25)%1; S(im,cell('things3',64,16,8,8),lerp(96,68,f),56-14*math.sin(f*3.14),a=.9)
    if t>4.3: text(im,50,38,'HEALED','R')
def e8(im,t):
    x=lerp(112,10,t/7); y=26+math.sin(t*3)*2; H(im,34,F0,t); S(im,'bomber',x,y); hit=2.8
    d=D(im)
    if t>hit: d.rectangle((60,66,84,74),fill=(8,8,18)); dots(im,72,64,26,34,'lsnYo',5,(t-hit)/.9)
    if 1.9<t<hit: f=(t-1.9)/.9; S(im,cell('things3',96,0),72,lerp(34,66,f*f))
    if hit<t<hit+.15: d.ellipse((58,52,86,78),fill=rgb('Y'))
def e9(im,t):
    x=90+16*math.sin(t*1.2); wh=t>3
    if t<3: S(im,cell('live',0,0) if 0 else cell('things3',48,0),x,F0-6); S(im,'crab',x,F0); H(im,walk(im,t,.2,2,16,56) if 0 else 56,F0,t)
    else: S(im,'crab',lerp(90,140,(t-3)/2.5),F0-abs(math.sin(t*14))*2); dots(im,88,54,18,26,'cCbB',6,(t-3)/.8); H(im,56,F0,t); [gem(im,80+k*8,F0) for k in range(3) if t>3.7]
    if 2.9<t<3.2: D(im).arc((54,42,88,64),200,340,fill=rgb('T'),width=2)
def e10(im,t):
    if t<4: S(im,'sleeper',88,F0,0,1+.05*math.sin(t*2)); [text(im,72+k*5,40-k*7-(t*4)%4,'z','w') for k in range(3) if t<3.4]; H(im,walk(im,t,.3,3,14,48) if 0 else lerp(14,48,t/3),F0,t,'idle' if t>3 else 'run'); 
    else: x=lerp(88,20,(t-4)/2.4); S(im,'sleeper',x,F0-abs(math.sin(t*12))*3); H(im,lerp(48,-20,(t-4)/2),F0,t,'run',1); text(im,56,34,'!','R')
    if 3.3<t<4: text(im,40,42,'CLANG','y')
def e11(im,t):
    X=78; 
    if t<2: S(im,'gulp',X,F0); walk(im,t,.2,2,14,64)
    elif t<4.6: S(im,'gulp',X,F0,0,1.15+.08*math.sin(t*12))
    else: S(im,'gulp',X,F0,0,.8 if t<4.9 else 1); x,y=hop(t,4.6,5.8,X,112,44); tex(im,100,40,28,18); H(im,112 if t>5.5 else x,min(y,40) if t>5.2 else y,t,'air' if t<5.5 else 'idle')
def e12(im,t):
    x=lerp(110,60,t/2.5) if t<2.5 else lerp(60,110,(t-3)/2.2); i=cell('foes',14*16,0); S(im,re(i,'sln','PqQ'),x,F0,t<2.5); walk(im,t,.2,1.6,14,36)
    if t<2.8: S(im,cell('things3',64,8),52,F0)
    if t>2.6: S(im,'patch',x,F0-17)
E_=[(e1,'Mimic','A case with teeth. Beat it and','keep the gadget inside.'),(e2,'Welder','Runs along ceilings and','rains sparks.'),(e3,'Echo','Your shadow, one second behind.','Do not turn back.'),(e4,'Ceiling mouth','Lifts you by its tongue.','Hit it, or use the ride.'),(e5,'Hull worm','A bump follows you in the','floor, then bursts out.'),(e6,'Swarm','Too small to hit. A whip or','a blast scatters it.'),(e7,'Nurse','Heals what you have hurt.','Get her first.'),(e8,'Bomber','Flies over and blows holes in','the deck. Use it to dig.'),(e9,'Pot crab','Wears a pot. Break it and the','crab flees, gems stay.'),(e10,'Sleeper','Asleep until something is loud.','Then nothing stops it.'),(e11,'Gulper','Swallows you whole, spits you','up to a higher ledge.'),(e12,'Looter','Takes the thing you were about','to pick up. Chase it.')]
# ---------------- items
def i1(im,t):
    st=2<t<5; T_=t if t<2 else 2 if t<5 else t-3; S(im,FO(4+0),90,0) if 0 else None; S(im,TH(21+(int(T_*6)&1)),70+math.sin(T_*3)*14,34); f=(T_*.7)%1; S(im,cell('things3',96,0),104,20+f*44)
    if st: im.paste(ImageEnhance.Color(im).enhance(.15)); 
    walk(im,t,2.2,4.6,16,112); 
    if t<2.6: S(im,'clock',18,44)
def i2(im,t):
    tex(im,84,34,44,32); d=D(im); d.ellipse((38,48,44,66),outline=rgb('T'),width=2); d.ellipse((104,16,110,34),outline=rgb('O'),width=2); glow(im,41,57,10,'T'); glow(im,107,25,10,'O')
    if t<2.5: walk(im,t,.5,2.5,12,40)
    else: H(im,lerp(108,92,(t-2.5)/1),34,t,'run' if t<3.5 else 'idle',1)
def i3(im,t):
    if t<1.5: H(im,40,F0,t)
    else: H(im,40,F0,t,a=.45+.2*(int(t*12)&1)); glow(im,40,58,14,'T',.4); walk(im,t,1.5,3.2,40,14)
    S(im,FO(14+(int(t*8)&1)),lerp(112,52,(t-1)/2.6),F0,1); S(im,'holo',40,F0+1) if t>1.5 else None
def i4(im,t):
    tex(im,60,30,68,28); 
    if t<1.4: H(im,30,F0,t)
    else:
        x=lerp(30,120,(t-1.8)/3); i=hero(1,int(t*13)%12) if 1.8<t<4.8 else hero(0,0); i=i.resize((12,10),0); S(im,i,x,F0)
        dots(im,30,58,12,14,'qQp',2,(t-1.4)/.6)
    S(im,'shrink',30,46) if t<1.4 else None
def i5(im,t):
    k=int(t//1.6); S(im,'tooth',20,30); n=min(k,4)
    for j in range(5): D(im).rectangle((40+j*7,20,45+j*7,25),fill=rgb('R' if j<=n else 'n'))
    H(im,50,F0,t); x=80; f=t%1.6
    if f<1: S(im,cell('live',0,32) if 0 else cell('things3',128,0),lerp(124,72,f),F0)
    else: dots(im,72,60,12,18,'oOR',k,(f-1)/.6); D(im).arc((48,42,80,64),200,340,fill=rgb('T'),width=2)
    if t>6.4: S(im,cell('things3',64,16,8,8),50,44-(t-6.4)*4); text(im,58,32,'+1','R')
def i6(im,t):
    H(im,30,F0,t); S(im,'bell',30,44,rot=20*math.sin(t*14) if t%4<1 else 0); r=(t%4)*40; d=D(im)
    if r<130: d.ellipse((30-r,40-r,30+r,40+r),outline=rgb('y'))
    if t%4>1.6 and t%4<3.8: d.rectangle((88,44,111,65),outline=rgb('Y')); glow(im,100,55,16,'Y',.6); S(im,'mimic0',100,65)
def i7(im,t):
    walk(im,t,.3,1.8,14,60); S(im,'tank',62,F0) if t<1.7 else S(im,'tank',56,F0-2,a=0); s=24-int(t) if t<1.8 else 54-int(t); text(im,4,4,'0:%02d'%s,'R' if s<30 else 'y'); 
    if 1.8<t<4: text(im,28,4,'+30','T'); glow(im,60,58,16,'T',.4)
def hole(im,x,y,r,t):
    d=D(im); glow(im,x,y,int(r)+14,'t',.25)
    for k in range(9): a=k*.7; d.line((x+r*.8*math.cos(a),y+r*.8*math.sin(a),x+(r+7)*math.cos(a+.1),y+(r+7)*math.sin(a+.1)),fill=(200,225,250))
    d.ellipse((x-r,y-r,x+r,y+r),fill=(5,5,18),outline=(225,240,255)); q=random.Random(4)
    for k in range(12): a=q.random()*6.3; v=q.random()*(r-2); d.point((x+v*math.cos(a),y+v*math.sin(a)),fill=(230,230,255))
    for k in range(22): f=(t*1.2+k*.618)%1; a=k*2.4+f; v=r*.4+48*(1-f); d.line((x+v*math.cos(a),y+v*math.sin(a),x+(v+5)*math.cos(a),y+(v+5)*math.sin(a)),fill=(150,170,205))
def i8(im,t):
    if t<3: hole(im,84,34,11,t); H(im,30,F0,t)
    else: S(im,'patch',84,40); dots(im,84,34,14,20,'yYl',4,(t-3)/.7); H(im,30,F0,t)
    if 2<t<3: f=t-2; S(im,'patch',lerp(32,84,f),lerp(56,40,f),rot=f*360)
def i9(im,t):
    p=t%2.6; H(im,24,F0,t); S(im,cell('things3',128,0),98,F0) if p<1.2 else dots(im,98,60,12,18,'oOR',int(t),(p-1.2)/.6)
    if .8<p<1.7: f=1-abs(p-1.25)/.45; [D(im).point((30+k,50+3*math.sin(k*.2+t*20)),fill=rgb('T')) for k in range(int(70*f))]; [D(im).point((30+k,51+3*math.sin(k*.2+t*20)),fill=rgb('t')) for k in range(int(70*f))]
    S(im,'whip',24,42)
def i10(im,t):
    walk(im,t,.3,2.6,14,50); x=lerp(2,76,t/3); S(im,'pup',x,F0-(abs(math.sin(t*12))*2 if t<3 else 0))
    if 3<t<4.6: dots(im,82,64,10,14,'lsn',int(t*4),t*4%1)
    if t>4.6: [gem(im,84+k*9,F0-max(0,8-(t-4.6)*20)) for k in range(4)]; text(im,72,40,'!','y')
def i11(im,t):
    tex(im,0,30,30,36); x=lerp(20,110,(t-1)/4.6); y=30 if t<1 else 30+lerp(0,1,(t-1)/4.6)*0; up=t>1; Y=30 if not up else 30-10*math.sin((t-1)*1.1)+max(0,t-4.4)*24; Y=min(Y,F0); H(im,x if up else 20,Y,t,'air' if up and Y<F0 else 'idle')
    if up and Y<F0: S(im,'kite',x,Y-14)
    for k in range(5): f=(t+k*.2)%1; D(im).line((70+k*8,64-f*30,70+k*8,60-f*30),fill=(130,150,180))
def i12(im,t):
    H(im,22,F0,t); f=t%4
    if f<1: S(im,cell('things3',96,0),lerp(24,70,f),F0-24*4*f*(1-f)*.6)
    elif f<3: d=D(im); r=8+3*math.sin(t*9); glow(im,74,46,24,'q',.5); d.ellipse((74-r,46-r,74+r,46+r),fill=(10,4,26),outline=rgb('Q')); [S(im,cell('things3',128,0) if k&1 else cell('things3',48,0),74+30*(1-(f-1)/2)*math.cos(t*4+k*2),54+18*(1-(f-1)/2)*math.sin(t*4+k*2)) for k in range(3)]
    else: dots(im,74,46,24,36,'qQp',3,f-3)
I_=[(i1,'Stopwatch','A tool. Three seconds in which','only you move.'),(i2,'Two rings','A tool. Step in one,','come out of the other.'),(i3,'Decoy','A picture of you that they','go for instead.'),(i4,'Shrink potion','Half as tall. Fits in ducts','nothing else gets into.'),(i5,'Fang','Every five creatures beaten','give a heart.'),(i6,'Echo bell','Each new deck: it rings and','shows what is hidden.'),(i7,'Air tank','Thirty more seconds','on the clock.'),(i8,'Hull patch','Throw it at a breach','and it shuts.'),(i9,'Long whip','Three times as far.',''),(i10,'Robot pup','Follows you, sniffs out','buried gems and cases.'),(i11,'Kite','Rides fans, vents and even','the air of a breach.'),(i12,'Pocket black hole','A bomb that pulls everything','in, then goes off.')]
# ---------------- secrets of one deck
def crack(im,x,y): d=D(im); d.line((x,y,x+3,y+4,x+1,y+8,x+5,y+13),fill=rgb('n')); d.line((x+3,y+4,x+7,y+6),fill=rgb('n'))
def s1(im,t):
    if t<3.4: tex(im,72,0,56,66); crack(im,74,44); 
    else: d=D(im); tex(im,72,0,56,34); d.rectangle((80,34,127,65),fill=(16,14,34)); [S(im,cell('things3',64,8),88+k*12,F0) for k in range(3)]; S(im,cell('gear',32,16),116,54); glow(im,100,54,26,'y',.35); dots(im,76,52,24,30,'lsn',2,(t-3.4)/.9)
    walk(im,t,.3,2,14,60) if t<2 else walk(im,t,4,5.4,60,90); 
    if 2.2<t<2.5 or 2.8<t<3.1 or 3.3<t<3.5: D(im).arc((58,44,80,64),200,340,fill=rgb('T'),width=2)
def s2(im,t):
    d=D(im); S(im,FO(14),lerp(84,60,t/2),F0,1) if t<2 else dots(im,60,58,14,20,'sln',3,(t-2)/.7); tex(im,92,0,36,40)
    d.rectangle((92,40,99,65),fill=rgb('r' if t<5 else 'g')) if t<5 else None; S(im,'mimic0',114,F0); glow(im,114,58,14,'y')
    x=lerp(24,60,(t-2.4)/1) if t<3.4 else lerp(60,84,(t-3.4)/1.4) if t<5 else lerp(84,104,(t-5.2)/1); H(im,x,F0,t,'run' if 2.4<t<6.2 else 'idle')
    if 2<t<3.3: S(im,'key',60,F0-2)
    elif t<2: S(im,'key',lerp(84,60,t/2),F0-17)
    elif t<5: S(im,'key',x,44)
def s3(im,t):
    cols='RyTq'; seq=[2,0,3,1]; d=D(im); b=int((t-.3)/.4) if .3<t<1.9 else -1
    for k in range(4): X=38+k*20; on=(0<=b<4 and seq[b]==k) or (t>2.4 and any(2.4+j*.9<t and seq[j]==k for j in range(4))); d.rectangle((X,63,X+13,66),fill=rgb(cols[k] if on else 'n'),outline=rgb('s')); on and glow(im,X+7,58,14,cols[k],.5); S(im,'bug',X,0) if 0 else None
    x=16
    if t>2.4:
        j=min(3,int((t-2.4)/.9)); f=min(1,((t-2.4)%.9)/.5) if t<6 else 1; a=16 if j==0 else 45+seq[j-1]*20; X=lerp(a,45+seq[j]*20,f); H(im,X,64-14*math.sin(f*3.14),t,'air' if f<1 else 'idle')
    else: H(im,16,F0,t)
    if t>5.8: S(im,GR(35),108,lerp(-6,F0,(t-5.8)*2)); glow(im,108,58,16,'y',.5)
def s4(im,t):
    im.paste(ImageEnhance.Brightness(im).enhance(.12)); x=lerp(14,96,t/5); 
    for q,y in ((60,F0),(110,F0)): S(im,'mimic0' if q>100 else cell('things3',128,0),q,y,a=max(.06,1-abs(x-q)/34))
    glow(im,x+6,52,34,'y',.55); H(im,x,F0,t,'run' if t<5 else 'idle'); [D(im).point([(k,20),(k+3,20)],fill=rgb('R')) for k in (30,84,112) if abs(x-k)>30]
def s5(im,t):
    x=lerp(50,104,(t-1)/3.4); y=56+3*math.sin(t*3); glow(im,x,y-6,18,'T',.45); S(im,'ghost',x,y,a=.75); H(im,lerp(20,80,(t-1.4)/3.4),F0,t,'run' if 1.4<t<4.8 else 'idle')
    if t>5: S(im,cell('gear',32,16),104,lerp(76,F0,(t-5)/1)); dots(im,104,62,14,18,'lsn',2,(t-5)/.8)
def s6(im,t):
    S(im,'vend',84,F0); glow(im,84,56,18,'R',.2); walk(im,t,.3,1.8,20,66); 
    if 2<t<2.8: gem(im,lerp(66,82,(t-2)/.8),54); text(im,40,34,'-10','R')
    if 3<t: x,y=hop(t,3.2,3.8,84,104,8); S(im,cell('things3',96,0) if t<20 else 0,x,y); 
    if t>4.6: text(im,50,24,'KICK IT?','y')
def s7(im,t):
    X=lerp(30,140,t/3) if t<3 else lerp(140,54,(t-3)/3); fl=t>3; glow(im,X,60,14,'y',.5); S(im,'goldbug',X,F0-abs(math.sin(t*16))*2,fl); H(im,lerp(4,96,t/3.4),F0,t,'run'if t<3.4 else 'idle'); [gem(im,q,F0) for q in (60,90,112) if X>q+6 or t>3]
def s8(im,t):
    S(im,'term',92,F0); walk(im,t,.3,2.2,16,74); 
    if t>2.6:
        d=D(im); d.rectangle((6,8,121,44),fill=(10,14,30),outline=rgb('g')); L=['CREW LOG 7','THE LIFT CODE IS','UP UP DOWN B']; n=int((t-2.6)*14)
        for j,s in enumerate(L): m=max(0,n-sum(map(len,L[:j]))); text(im,10,10+j*11,s[:m],'T')
def s9(im,t):
    d=D(im); tex(im,96,0,32,38); op=2<t<6; s=int(6.9-t) if op else 0; d.rectangle((96,38,101,65),fill=rgb('r')) if not op else None; 
    S(im,'pad',24,F0+ (1 if t>1.8 else 0)); H(im,lerp(10,24,t/1.6) if t<2 else lerp(24,112,(t-2.2)/3.2),F0,t,'run' if t<5.4 else 'idle'); S(im,'mimic0',116,F0)
    if op: text(im,58,10,str(s),'R')
    for q in (54,74): S(im,cell('things3',64,0) if 0 else cell('things3',32,0) ,q,F0)
D_=[(s1,'Hollow wall','A fine crack. Three blows or','a bomb: a room behind.'),(s2,'Red card','One creature carries it.','It opens the red vault.'),(s3,'Light steps','It plays four lights. Step on','them in the same order.'),(s4,'Dark deck','No power, eyes in the dark,','better cases.'),(s5,'Crew ghost','Follow it. It stops where','something is buried.'),(s6,'Snack machine','Ten gems, a surprise.','Or give it a kick.'),(s7,'Golden beetle','Leaves a trail of gems.','Gone if you lose it.'),(s8,'Old terminal','A crew log with a hint for a','secret on this deck.'),(s9,'Race door','Step on the plate, then run:','five seconds.')]
# ---------------- secrets of a whole run
def l1(im,t):
    [S(im,'log',22+k*21,40+2*math.sin(t*2+k)) for k in range(5) if t>k*.7]; [glow(im,22+k*21,35,10,'T',.4) for k in range(5) if t>k*.7]
    if t>4: S(im,'captain',100,F0); glow(im,100,56,20,'y',.4)
    H(im,lerp(16,80,(t-4.4)/2),F0,t,'run' if 4.4<t<6.4 else 'idle')
def l2(im,t):
    im.paste((4,5,16),(0,0,128,66)); q=random.Random(3); d=D(im); [d.point((q.randrange(128)-0,q.randrange(66)),fill=(150+q.randrange(100),)*3) for _ in range(70)]
    pl=Image.open(G+'back3.png').convert('RGB').crop((84,30,150,96)); 
    x=walk(im,t,.5,5.5,14,104); D(im).ellipse((x-10,F0-18,x+10,F0+1),outline=rgb('T')); S(im,cell('gear',32,16),114,F0); glow(im,114,58,14,'y',.5)
def l3(im,t):
    S(im,'valve',36,40,rot=min(t,3)*120); S(im,'valve',64,40,rot=max(0,min(t-1.5,3))*120); S(im,'valve',92,40,rot=max(0,min(t-3,3))*120)
    for k,q in enumerate((36,64,92)): D(im).rectangle((q-3,44,q+3,47),fill=rgb('u' if t>1.5*k+2.2 else 'r'))
    H(im,(36,64,92)[min(2,int(t/1.8))],F0,t); 
    if t>5.5: glow(im,64,30,60,'O',.5); text(im,28,8,'THE HEART STARTS','y')
def l4(im,t):
    n=min(6,int(t)+1); [S(im,GR(13 if (t*3+k)%5>.4 else 14),52+k*12,F0-(4*abs(math.sin(t*5+k)))) for k in range(n)]; H(im,30,F0,t); 
    if t>5.6: text(im,30,20,'THEY SING','T'); glow(im,80,56,40,'T',.4)
def l5(im,t):
    S(im,GR(16),94,F0); walk(im,t,.3,2,16,70); 
    if 2.4<t<3.6: S(im,'log',lerp(70,90,(t-2.4)),54)
    if t>3.8: S(im,'key',lerp(90,72,(t-3.8)),50); text(im,20,20,'FOR MY BROTHER','q')
def l6(im,t):
    S(im,'cap',94,F0,1); glow(im,94,58,16,'l',.25); walk(im,t,.3,2,16,72); 
    if t>2.6: text(im,22,14,'TAKE ME WITH YOU','l')
    if t>5: text(im,22,26,'< YES    NO >','y')
L_=[(l1,"Captain's cabin",'Five crew logs through the ship','open the cabin on deck 14.'),(l2,'Outside the hull','Into a breach inside a bubble:','you live, and walk outside.'),(l3,'Three valves','One each on decks 2, 6 and 10.','The dead engine starts: a new way.'),(l4,'The choir','Save six stowaways in one run','and they open a wall by song.'),(l5,"The trader's brother",'Carry a parcel down to him.','He pays with what is not for sale.'),(l6,'Last of the crew','One frozen crewman. Wake them and','bring them home for a new ending.')]
# ---------------- platforms
def pl(im,x,y,w=30,c=None): i=plat(w); S(im,i,x,y+4)
def rail(im,pts): D(im).line(pts,fill=rgb('n'),width=1)
def p1(im,t): im.paste((10,10,24),(30,66,100,84)); x=65+22*math.sin(t*1.57); rail(im,(38,52,92,52)); pl(im,x,54); H(im,x,54,t)
def p2(im,t): tex(im,92,24,36,60); y=45-21*math.cos(t*1.57); rail(im,(70,10,70,72)); pl(im,70,y); H(im,70,y,t)
def p3(im,t):
    d=D(im); cx,cy=64,40; d.ellipse((cx-26,cy-26,cx+26,cy+26),outline=rgb('n')); d.ellipse((cx-3,cy-3,cx+3,cy+3),fill=rgb('s'))
    for k in range(4): a=t*.785+k*1.571; x,y=cx+26*math.cos(a),cy+26*math.sin(a); d.line((cx,cy,x,y),fill=rgb('n')); pl(im,x,y,20); k==0 and H(im,x,y,t)
def p4(im,t):
    d=D(im); d.rectangle((14,60,113,66),fill=rgb('n'),outline=rgb('s')); [d.line((14+((k*8+t*24)%98),61,17+((k*8+t*24)%98),64),fill=rgb('y')) for k in range(12)]; x=16+(t*24)%96; H(im,x,60,t); S(im,cell('things3',48,0),16+((t*24+48)%96),60)
def p5(im,t):
    on=1<t<3.4; y=30+(max(0,t-1.2)*12 if t<3.4 else max(0,26-(t-3.4)*8)); y=min(y,62); pl(im,64,y,28); tex(im,100,36,28,30)
    if t<1: H(im,*hop(t,.2,1,30,64,14,F0) if 0 else (lerp(48,64,t),lerp(14,30,t*t)),t,'air')
    elif on: H(im,64,y,t)
    else: x,Y=hop(t,3.4,4.1,64,110,20,36+0); H(im,x,lerp(56,36,(t-3.4)/.7)-20*math.sin(min(1,(t-3.4)/.7)*3.14),t,'air' if t<4.1 else 'idle')
def p6(im,t): a=.8*math.sin(t*1.9); x,y=64+52*math.sin(a),0+52*math.cos(a); D(im).line((64,0,x,y),fill=rgb('l')); pl(im,x,y,22); H(im,x,y,t)
def p7(im,t):
    pts=[(16,58),(52,58),(52,24),(108,24)]; rail(im,sum(pts,())); L=[36,34,56]; s=max(0,min(t-1,5))/5*126
    for k in range(3):
        if s<=L[k] or k==2: f=min(1,s/L[k]); x=lerp(pts[k][0],pts[k+1][0],f); y=lerp(pts[k][1],pts[k+1][1],f); break
        s-=L[k]
    pl(im,x,y,20); H(im,x,y,t); [gem(im,q,16) for q in (76,96) if x<q-4]
def p8(im,t):
    d=D(im); im.paste((10,10,24),(24,66,108,84)); k=int(t/1.33); 
    for j in range(3):
        on=(j-k)%3!=2; X=26+j*28; d.rectangle((X,50,X+21,52),fill=rgb('T') if on else (30,60,70)); on and glow(im,X+11,51,14,'t',.4)
    j=k%3; f=(t/1.33)%1; x=36+j*28; H(im,x if f>.35 else lerp(x-28 if j else 10,x,f/.35),50-(10*math.sin(f/.35*3.14) if f<.35 else 0),t,'air' if f<.35 else 'idle')
def p9(im,t):
    b=abs(t%2-1); im.paste((10,10,24),(30,66,100,84)); x=lerp(12,116,t/8); y=38+8*math.sin(t*2.2); d=D(im); q=re(B['bomber'],'rRyo','gtyo'); S(im,q,64+18*math.sin(t*.9),y+10); H(im,64+18*math.sin(t*.9),y,t)
P_=[(p1,'Slider','Side to side over a drop.',''),(p2,'Lift','Up and down between floors.',''),(p3,'Wheel','Four platforms round a hub.',''),(p4,'Conveyor','Carries you, crates and','creatures along.'),(p5,'Sinker','Goes down under you, comes','back when you are off.'),(p6,'Swing','On a cable. Jump at the','top of it.'),(p7,'Cart on a rail','Starts when you step on, and','goes round corners.'),(p8,'Light bridge','Two of three are there at','any moment.'),(p9,'Cargo drone','A tame flying machine.','Stand on its back.')]
SETS=[('enemies','Creatures','E',E_),('items','Things to find','I',I_),('deck_secrets','Secrets inside one deck','D',D_),('long_secrets','Secrets that take a whole run','R',L_),('platforms','Moving platforms','P',P_)]
def sheet(k,t):
    f,T,L,X=SETS[k]; R=(len(X)+2)//3; o=Image.new('RGB',(1176,46+R*316),(20,20,28)); d=ImageDraw.Draw(o); d.text((12,8),T,fill='white',font=F(24))
    for n,(fn,N,a,b) in enumerate(X):
        HUE[0]=n%4; im=BG[n%4].copy(); fn(im,t%8); x,y=6+n%3*390,46+n//3*316; o.paste(im.resize((384,252),0),(x,y)); d.text((x+4,y+255),f'{L}{n+1}  {N}',fill=(255,224,130),font=F(18)); d.text((x+4,y+278),(a+' '+b).strip()[:46],fill=(225,228,240),font=F(14,0)) if len(a+b)<44 else (d.text((x+4,y+277),a,fill=(225,228,240),font=F(14,0)),d.text((x+4,y+294),b,fill=(225,228,240),font=F(14,0)))
    return o
def film(k): enc(f'/tmp/stowaway_options_{k+1}_{SETS[k][0]}.mp4',1176,sheet(k,0).height,(sheet(k,i/20) for i in range(160)),fps=20,crf=21)
if __name__=='__main__':
    if len(sys.argv)>1: [sheet(k,float(sys.argv[1])).resize((882,(sheet(k,0).height*3)//4)).save(O+f's{k}.png') for k in range(5)]
    else:
        with ProcessPoolExecutor(5) as e: list(e.map(film,range(5)))
