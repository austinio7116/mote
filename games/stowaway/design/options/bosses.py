"""Six bosses made again: python bosses.py <seconds> for a still, or nothing for the film"""
from parts import *
SC=[]
for t,(b,k) in enumerate(((3,0),(4,0),(6,2),(5,1),(7,3),(8,3))):
    f=Image.open(O+f'r{k}.ppm').convert('RGB'); s=f.crop((0,100,48,118)) if 0 else BG[k].crop((0,66,128,84)); im=Image.new('RGB',(128,128)); g=Image.open(G+f'back{b}.png').convert('RGB'); g=g.resize((max(168,g.width),max(148,g.height)),0) if g.width<168 or g.height<148 else g; g=g.crop((20,20,148,148)); g=ImageEnhance.Brightness(ImageEnhance.Color(g).enhance(.4)).enhance(.55); im.paste(g,(0,0)); im.paste(s,(0,104)); im.paste(s.crop((0,9,128,15)),(0,122)); im.paste(s.crop((0,9,128,18)),(0,0)); SC.append(im)
def leg(p,x,y,fx,fy,r,ramp,up=16,dim=0): kx,ky=(x+fx)/2+(fx-x)*.25,min(y,fy)-up; p.cap(x,y,kx,ky,r,r*.8,ramp,dim=dim); p.cap(kx,ky,fx,fy,r*.8,r*.35,ramp,dim=dim)
def eye(p,x,y,r,look=(0,0),open_=1): p.ell(x,y,r,max(.8,r*open_),'eye'); open_>.4 and (p.ell(x+look[0]*r*.35,y+look[1]*r*.35,r*.42,r*.6*open_,'void'),p.a.__setitem__((min(127,max(0,int(y-r*.35))),min(127,max(0,int(x-r*.3)))),255))
def shake(t,a,b,k=2): return (k*math.sin(t*50) if a<t<b else 0)
def b1(t):      # a hill that charges
    p=Pic(SC[0]); q=shake(t,2.9,3.4); x=88 if t<1.6 else lerp(88,46,((t-1.6)/1.3)**2) if t<2.9 else 46; y=74+abs(math.sin(t*(10 if 1.6<t<2.9 else 3)))*1.5+q; f=-1; w=t*(11 if 1.6<t<2.9 else 3)
    for k in range(4): a=math.sin(w+k*1.7); leg(p,x-22+k*15,y+12,x-28+k*18+a*6,104,4,'tan',8,.25)
    p.ell(x+4,y,38,29,'green',tex='plate',dim=.22); p.ell(x+4,y+15,36,13,'purple',dim=.1)
    B=[(-20,-14),(-6,-23),(10,-25),(24,-16),(2,-9),(18,-4)]
    for k,(i,j) in enumerate(B):
        dead=k<int(max(0,t-4.4)/.7)+0; 
        if dead: p.ell(x+4+i,y+j,3,3,'green',dim=.3); p.dots(x+4+i,y+j,18,26,'OYoU',k,t-4.4-k*.7-.7)
        else: r=5+.8*math.sin(t*5+k); p.ell(x+4+i,y+j,r,r,'fire'); p.glow(x+4+i,y+j,12,'O',.35)
    for k in range(4): a=math.sin(w+k*1.7+3); leg(p,x-26+k*16,y+16,x-32+k*18+a*7,105,5,'tan',7)
    hx,hy=x-36,y+6; p.ell(hx,hy,13,12,'purple',tex='scale'); eye(p,hx-5,hy-3,3.4,(-1,.3)); 
    p.cap(hx-6,hy+5,hx-20,hy+2,5,4,'bone'); p.cap(hx-20,hy+2,hx-25,hy-15,4,1,'bone'); p.cap(hx-4,hy-9,hx-13,hy-20,3,.8,'bone')
    if 2.9<t<3.8: p.dots(12,60,40,60,'lsnt',4,(t-2.9)/.9); p.dots(20,98,20,40,'snl',5,(t-2.9)/.7)
    if t<2.2: p.hero(24,104,t,'run' if 1.4<t else 'idle',0)
    elif t<3.2: X,Y=hop(t,2.2,3.2,28,x,40,104); p.hero(X,lerp(104,y-26,(t-2.2))-24*math.sin((t-2.2)*3.1),t,'air')
    else: k=min(5,max(0,int((t-3.7)/.7))); X=x+4+B[k][0]-8; p.hero(X,y-25+abs(X-x-4)*.32,t,'run' if (t-3.7)%.7<.3 else 'idle')
    return p
def b2(t):      # the lamp is the only light, and it burns
    p=Pic(SC[1]); x=84+10*math.sin(t*.8); y=58+6*math.sin(t*1.3); rush=2.8<t<4.0
    if rush: x=lerp(96,34,((t-2.8)/1.0)); y=lerp(56,76,(t-2.8)/.7)
    elif t>=4: x=lerp(34,86,(t-4)/2); 
    op=.2+.15*math.sin(t*3) if not rush else 1; fire=5<t<7.3; tail=math.sin(t*5)*7
    p.poly([(x+34,y),(x+58,y-16+tail),(x+52,y+tail*.4),(x+58,y+15+tail)],'teal',.75,.2); p.poly([(x,y-22),(x+14,y-38),(x+30,y-34),(x+26,y-14)],'teal',.9,.35)
    p.ell(x+12,y,32,24,'teal',tex='scale'); p.ell(x-4,y+13+op*9,25,9,'dark'); p.ell(x-10,y+8+op*3,19,4+op*11,'red',dim=.25)
    for k in range(8): X=x-28+k*5.4; p.spike(X,y+4-op*2+(k%2),1.5,6+op*3,1.6,'steel'); p.spike(X+2,y+13+op*13,-1.5,6+op*3,1.6,'steel')
    p.ell(x-6,y-5,24,11,'teal',rot=-.1); eye(p,x-9,y-10,6,(-1,.5)); p.poly([(x+6,y+10),(x+30,y+30+tail*.5),(x+22,y+10)],'teal',.9,.3)
    a=1.2+math.sin(t*1.7)*.25; lx,ly=x-36,y-22+math.sin(t*2)*4; p.cap(x+2,y-22,x-16,y-40,2,1.4,'teal'); p.cap(x-16,y-40,lx,ly,1.4,1,'teal'); p.ell(lx,ly,5,5,'eye'); hx=22 if t<2.7 else 60 if t<4.6 else 30; HX=22 if t<2.6 else lerp(22,72,(t-2.7)/.9) if t<4.4 else lerp(72,30,(t-4.6)/1.2)
    p.dark(.1,[(lx,ly,58 if not fire else 44),(HX,96,20)]); eye(p,x-9,y-10,3,(-1,.5),.8) if not fire else 0; p.glow(lx,ly,22,'Y',.6)
    if fire: f=(t-5)/2.3; gx=lerp(118,8,f); p.beam(lx,ly,gx,104,'y',2); p.glow(gx,103,20,'Y',.8); p.dots(gx,102,12,18,'YOo',int(t*9),(t*9)%1); HX=lerp(30,30,f)
    st='air' if 2.7<t<3.6 or (fire and abs(lerp(118,8,(t-5)/2.3)-HX)<22) else 'run' if 4.6<t<5 else 'idle'; p.hero(HX,104-(34*math.sin((t-2.7)/.9*3.14) if 2.7<t<3.6 else 26*max(0,1-abs(lerp(118,8,(t-5)/2.3)-HX)/22) if fire else 0),t,st,t>4.6); return p
def claw(p,x0,y0,x,y,op,hot=0): 
    p.cap(x0,y0,(x0+x)/2+(8 if x0>64 else -8),(y0+y)/2-6,4,4,'steel',band=6); p.cap((x0+x)/2+(8 if x0>64 else -8),(y0+y)/2-6,x,y,4,3.4,'steel',band=6); p.ell(x,y,7,7,'steel',tex='seam',flash=hot); 
    for s in (-1,1): p.cap(x+s*5,y+4,x+s*(9+op*4),y+11,2.6,2,'steel'); p.cap(x+s*(9+op*4),y+11,x+s*(3+op*5),y+19,2,1,'steel')
def b3(t):      # a crane that fills the hold
    p=Pic(SC[2]); x=64+14*math.sin(t*.6); y=36+math.sin(t*2); p.box(0,8,128,4,'steel'); [p.box(int(k*12-(x*1)%12),9,6,2,'fire') for k in range(12)]; p.box(int(x-14),10,28,12,'steel'); p.cap(x,18,x,y-8,5,5,'dark',band=5)
    p.ell(x,y+4,31,20,'steel',tex='rivet'); p.box(int(x-24),int(y-4),48,17,'dark',.5,.2); hit=t>5.6; c=(.5+.5*math.sin(t*9)); p.box(int(x-20),int(y-1),40,10,'red' if not hit else 'fire',.55+c*.3,.35); p.ell(x+12*math.sin(t*1.5),y+4,5,4,'eye' if not hit else 'fire'); [p.box(int(x-26+k*9),int(y+17),6,4,'fire') for k in range(6)]
    lost=t>3.9; ax=lerp(24,40,(t-.5)/.8) if t<1.5 else lerp(40,20,(t-1.5)/.9); ay=88 if .8<t<1.4 else 62; ay=lerp(62,86,(t-.4)/.5) if t<1.0 else lerp(86,48,(t-1.1)/.7); claw(p,x-26,y+4,x-50+ax*.6,ay,0 if 1<t<1.9 else 1)
    if 1<t<1.9: p.box(int(x-50+ax*.6-7),int(ay+13),14,14,'tan',.9,.4)
    elif 1.9<=t<2.5: f=(t-1.9)/.6; p.box(int(lerp(x-44,92,f)),int(lerp(60,92,f*f)),14,14,'tan',.9,.4)
    elif 2.5<=t<3.3: p.dots(98,96,26,34,'cBbC',2,(t-2.5)/.8)
    if not lost: claw(p,x+26,y+4,x+44,lerp(60,84,(t-2.9)/.6) if t<3.9 else 84,1,hot=1 if 3.6<t<3.9 and int(t*20)&1 else 0)
    else: p.cap(x+26,y+4,x+36,y+14,4,3,'steel'); p.dots(x+37,y+16,8,14,'YOo',int(t*6),(t*6)%1); f=min(1,(t-3.9)/.5); p.ell(x+44,lerp(84,99,f*f),7,6,'steel',tex='seam'); p.dots(x+44,86,30,40,'YOsl',3,(t-3.9)/.8)
    if 4.6<t<7.4: gx=lerp(10,118,(t-4.8)/2.3); w=1.8 if t>4.9 else .5; p.beam(x+12*math.sin(t*1.5),y+4,gx,104,'R',w); p.glow(gx,103,18,'O',.7); [p.glow(lerp(10,gx,k/6),105,7,'o',.6) for k in range(7)]; p.dots(gx,102,12,20,'YOR',int(t*9),(t*9)%1)
    hx=98 if t<1.8 else lerp(98,76,(t-1.9)/.5) if t<3 else lerp(76,92,(t-3)/.5); g=lerp(10,118,(t-4.8)/2.3) if t>4.8 else -99; j=26*max(0,1-abs(g-92)/22); p.hero(hx,104-j,t,'air' if j else 'run' if 1.9<t<2.4 or 3<t<3.5 else 'idle',t<3)
    if 3.4<t<3.9: im=p.im(); D(im).arc((92,74,120,100),200,340,fill=rgb('T'),width=2); p.a=np.array(im,float)
    return p
def b4(t):      # loops through the lava, and loses its rings one by one
    p=Pic(SC[3]); 
    for k in range(3): p.a[108+k*0:128]=RAMP['fire'][[2,1][0]]*.9
    ys=106+1.5*np.sin(XX[0]*.2+t*4); L_=YY>=ys; p.a[L_]=RAMP['fire'][2]; p.a[(YY>=ys)&(YY<ys+1.6)]=RGBA('Y'); p.a[(YY>=ys+6)]=RAMP['fire'][1]; keep=p.a.copy()
    path=lambda s:(64+50*math.cos(s*1.05+2.6),108-70*max(-.6,math.sin(s*1.05+2.6)*1.0)); n=13-min(4,max(0,int((t-3.2)/.8)+0)) if t>3.2 else 13; s0=t*1.25
    for k in range(n-1,0,-1):
        x,y=path(s0-k*.115); r=13-k*.55; p.ell(x,y,r,r,'fire' if k%2 else 'red',tex='seam'); 
        if y<104 and k%2==0: X,Y=path(s0-k*.115+.05); a=math.atan2(y-Y,x-X)+1.57; p.spike(x+math.cos(a)*r*.7,y+math.sin(a)*r*.7,a,8,2.4)
    x,y=path(s0); X,Y=path(s0+.08); a=math.atan2(Y-y,X-x); p.ell(x,y,16,14,'red',rot=a,tex='scale'); jx,jy=x+math.cos(a)*11,y+math.sin(a)*11; op=.5+.5*math.sin(t*4); 
    for s in (-1,1): b=a+s*(.35+op*.35); p.cap(jx-math.cos(b)*2,jy-math.sin(b)*2,jx+math.cos(b)*13,jy+math.sin(b)*13,4.5,1.6,'red'); p.spike(jx+math.cos(b)*9,jy+math.sin(b)*9,a-s*1.2,6,1.6)
    eye(p,x+math.cos(a-1.4)*7,y+math.sin(a-1.4)*7,3.6,(math.cos(a),math.sin(a)))
    p.a[YY>=ys]=keep[YY>=ys]; 
    if y<104 and op>.6: 
        for k in range(8): f=(t*3+k/8)%1; p.ell(jx+math.cos(a)*(8+f*34),jy+math.sin(a)*(8+f*34),3+f*5,3+f*5,'fire'); 
        p.glow(jx+math.cos(a)*24,jy+math.sin(a)*24,28,'O',.5)
    for k in range(4):
        f=(t-3.2-k*.8)/.8
        if 0<f<1: X,Y=path(s0-(n)*.115); p.dots(X,min(Y,100),26,34,'YOoR',k,f)
    for q in (path(s0),path(s0-1.4)):
        if abs(q[1]-108)<12: p.dots(q[0],106,14,24,'YOo',int(t*5),(t*5)%1)
    for q in (20,54,88): p.box(q,86,22,5,'steel'); p.a[86,q:q+22]=RGBA('l')
    k=int(t/2)%3; hx=[31,65,99][k]; f=(t%2)/.6; px=[99,31,65][k]; X=lerp(px,hx,f) if t>2 else hx; p.hero(X,86-(24*math.sin(f*3.14) if f<1 and t>2 else 0),t,'air' if f<1 and t>2 else 'idle'); return p
def b5(t):      # her legs are pillars, her eyes are lasers
    p=Pic(SC[4]); x=66+6*math.sin(t*.7); y=38+2*math.sin(t*2)+shake(t,5.6,6.2); st=int(t/.8); f=(t/.8)%1; F=[8,30,98,122]
    def fy(k): return 104-(34*math.sin(f*3.14) if st%4==k else 0)
    for k in (1,2): leg(p,x+(-14 if k<2 else 14),y+6,F[k]+(-3 if k<2 else 3),fy(k),4.5,'purple',34,.28)
    p.ell(x,y-14,24,20,'purple',tex='ring',dim=.1); 
    for k in range(5): a=t*2+k; p.ell(x-16+k*8,y-20+4*math.sin(k*2),4,4,'green'); 
    p.ell(x,y+4,27,17,'purple',tex='scale'); op=1 if t<5.4 else .12 if t<5.6 else 1
    for k,(i,j,r) in enumerate(((-17,2,3),(17,2,3),(-11,-5,3),(11,-5,3))): eye(p,x+i,y+j,r,(0,1),1)
    eye(p,x,y+4,9,(math.sin(t*1.4),.6),max(.12,min(1,(t-.6)*3)) if t<5.6 else .3)
    for s in (-1,1): p.cap(x+s*8,y+18,x+s*(5+2*math.sin(t*6)),y+28,3,1,'bone')
    for k in (0,3): leg(p,x+(-22 if k<2 else 22),y+8,F[k],fy(k),5.5,'purple',40)
    for k in range(4):
        if (st-1)%4==k and f<.6: p.dots(F[k],103,16,24,'snlq',st,f/.6)
    if 1.4<t<5.2:
        for s,i in ((-1,-17),(1,17)): gx=64+s*46*math.cos((t-1.4)*.83); w=1.3 if t>1.8 else .4; p.beam(x+i,y+2,gx,104,'Q' if s<0 else 'R',w); w>1 and (p.glow(gx,103,14,'Q',.7),p.dots(gx,102,8,14,'QqW',int(t*9),(t*9)%1))
    hx=64; g=[64+s*46*math.cos((t-1.4)*.83) for s in (-1,1)] if 1.4<t<5.2 else [999]; j=max(0,1-min(abs(q-hx) for q in g)/20)*28
    if t>5.4: Z=(t-5.4)/.5; j=46*min(1,Z)*(1-max(0,min(1,(t-6.3)/.5)))
    p.hero(hx,104-j,t,'air' if j>1 else 'idle'); 
    if 5.55<t<6.3: p.glow(x,y+4,26,'W',.6*(1-(t-5.55)/.75)); p.dots(x,y+6,26,30,'YWQ',9,(t-5.6)/.7)
    return p
def b6(t):      # too big for the screen
    p=Pic(SC[5]); 
    if t<2.6:      # it goes by behind
        X=lerp(230,-190,t/2.6); 
        for k in range(12,-1,-1): r=25-abs(k-2)*1.5; p.ell(X+k*17,52+9*math.sin(t*3-k*.5),max(5,r),max(5,r*.95),'void',tex='scale',dim=.12); k%2 or p.spike(X+k*17,52+9*math.sin(t*3-k*.5)-r*.8,-1.2,14,4,'fire')
        s=SC[5].crop((0,104,128,128)); im=p.im(); im.paste(s,(0,104)); p=Pic(im); p.a+=shake(t,0,2.6,1); p.hero(30,104,t)
        return p
    f=min(1,(t-2.9)/.6) if t<6.4 else max(0,1-(t-6.4)/.6); f=max(0,f); op=min(1,max(0,(t-3.6)/.5)) if t<5.9 else max(0,1-(t-5.9)/.15); hx=lerp(190,92,f); hy=60
    if t>3.6 and op>.3:
        for k in range(26): q=((t*1.3+k*.618)%1); a=2.2+k*.076+math.sin(k)*.5; r=(1-q)*110; Xx,Yy=int(hx-12+math.cos(a+.9)*r),int(hy+4+math.sin(a*2.7)*r*.5); 0<=Xx<126 and 0<=Yy<128 and p.a.__setitem__((slice(Yy,Yy+1),slice(Xx,min(128,Xx+5))),RGBA('qQl'[k%3]))
    p.ell(hx+34,hy,54,50,'void',tex='scale'); p.ell(hx+4,hy+4,30,8+op*32,'red',dim=.35); p.ell(hx+14,hy+4,20,4+op*22,'dark',dim=.5)
    p.cap(hx+44,hy-30,hx-14,hy-10-op*20,17,10,'void'); p.cap(hx+44,hy+34,hx-10,hy+16+op*20,13,7,'void'); 
    for k in range(7): X=hx-18+k*9; p.spike(X,hy-3-op*20-k*1.2,1.6,8+op*5,2.8); p.spike(X+4,hy+12+op*20+k*.8,-1.6,8+op*4,2.6)
    for k in range(4): p.spike(hx+2+k*13,hy-26-op*14-k*3,-1.9,14,4,'fire')
    for k in range(3): eye(p,hx+6+k*12,hy-21-op*14-k*3,4.2-k*.6,(-1,.4)); p.glow(hx+6+k*12,hy-21-op*14-k*3,10,'y',.5)
    fed=5.6; X=lerp(24,44,(t-3.8)/1.8) if t>3.8 else 24
    if 4.6<t<fed: q=(t-4.6)/(fed-4.6); p.spr(cell('things3',96,0),lerp(X+6,hx+6,q),lerp(92,hy+12,q))
    if fed<t<6.4: q=(t-fed)/.8; p.glow(hx+16,hy+6,56,'Y',.95*(1-q)); p.dots(hx+4,hy+4,60,70,'YOoRW',5,q)
    p.hero(X,104,t,'run' if 3.8<t<5.6 else 'idle',1 if 0 else 0); p.a+=shake(t,5.6,6.2,8); return p
B_=[(b1,'The old horn','A hill that charges. Let it hit the','wall, climb on, burst the buds.'),(b2,'The lantern','Its lamp is the only light in the room,','and the lamp is a laser.'),(b3,'The loader','Fills the hold. Throws crates; tear off','its claws; it cuts the floor by laser.'),(b4,'The furnace worm','Loops out of the lava over platforms.','Each hit costs it a ring.'),(b5,'The queen','Legs like pillars. Two eye lasers cross','the floor. Strike when the eye shuts.'),(b6,'The swallower','Too big for the screen. It drinks in','the room: feed it a bomb.')]
def fr_(n,t): return B_[n][0](t).im().resize((384,384),0)
def sheet(t):
    o=Image.new('RGB',(1176,46+2*452),(20,20,28)); d=ImageDraw.Draw(o); d.text((12,8),'Bosses made again',fill='white',font=F(24))
    for n,(fn,N,a,b) in enumerate(B_): x,y=6+n%3*390,46+n//3*452; o.paste(fr_(n,t),(x,y)); d.text((x+4,y+387),f'B{n+1}  {N}',fill=(255,224,130),font=F(18)); d.text((x+4,y+410),a,fill=(225,228,240),font=F(14,0)); d.text((x+4,y+428),b,fill=(225,228,240),font=F(14,0))
    return o
if __name__=='__main__':
    if len(sys.argv)>1: 
        T=[float(v) for v in sys.argv[1:]]; o=Image.new('RGB',(200*len(T),200*6))
        for j in range(6):
            for i,t in enumerate(T): o.paste(B_[j][0](t).im().resize((196,196),0),(i*200,j*200))
        o.save(O+'bs.png')
    else:
        with ProcessPoolExecutor(10) as e: enc('/tmp/stowaway_options_7_bosses.mp4',1176,950,e.map(sheet,[i/20 for i in range(150)],chunksize=5),fps=20,crf=21)
