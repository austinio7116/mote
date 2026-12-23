"""what is on the board besides stones, the icons, the logo, the chart, the launcher icon.  python3 gen_things.py"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); os.chdir(os.path.dirname(os.path.abspath(__file__)))
from gen_lands import *; from gen_stones import pal,ORD
import st; C=15; BON='/usr/share/texmf/fonts/opentype/public/tex-gyre/texgyrepagella-bold.otf'
def tile(fn,w=C,h=None):
    """fn(d,im) draws in cell units on a clear w x h tile"""
    h=h or w; im=Image.new('RGBA',(w*S,h*S),(0,0,0,0)); im2=fn(ImageDraw.Draw(im),im) or im; return im2.resize((w,h),Image.LANCZOS)
def rockp(n,seed,c,r=6.7,sq=.96,cx=7.5,cy=7.5):
    rn=random.Random(seed); P=[(cx+math.cos(a)*r*rn.uniform(.92,1.06),cy+math.sin(a)*r*sq*rn.uniform(.92,1.06)) for a in np.linspace(0,TAU,n+1)[:-1]]; return P
def rock(d,im,seed,c,hp):
    P=rockp(9,seed,c); rn=random.Random(seed+9); PG(d,[(7.5+(a-7.5)*1.08,7.6+(b-7.5)*1.08) for a,b in P],fill=mix(c,(10,4,24),.8)); m=(6.4,6.2)
    for i in range(9): a,b=P[i],P[(i+1)%9]; t=math.atan2((a[1]+b[1])/2-7.5,(a[0]+b[0])/2-7.5); l=.5-.5*(math.cos(t)*.5+math.sin(t)*.84); q=mix(mix(c,(16,8,40),.52),mix(c,(255,246,224),.42),l); PG(d,[a,b,(m[0]+(b[0]-m[0])*.52,m[1]+(b[1]-m[1])*.52),(m[0]+(a[0]-m[0])*.52,m[1]+(a[1]-m[1])*.52)],fill=q)
    PG(d,[(m[0]+(a-m[0])*.54,m[1]+(b-m[1])*.54) for a,b in P],fill=mix(c,(255,246,224),.3)); PG(d,[(m[0]+(a-m[0])*.3-.5,m[1]+(b-m[1])*.3-.5) for a,b in P],fill=mix(c,(255,250,236),.5))
    k=mix(c,(10,4,24),.82)
    if hp>=2: [LN(d,[(x,y),(x+1.6,y+.3)],.7,fill=mix(c,(255,255,255),.62)) for x,y in ((3.6,4.6),(8.6,9.8))]
    if hp==3: LN(d,[(2.4,9.6),(5,12.4),(10,12.6),(12.8,9)],1.,fill=mix(c,(240,250,255),.55)); LN(d,[(3,4.4),(6,2.3),(10.4,2.7)],.8,fill=(255,255,255))
    if hp==1: LN(d,[(7,1.6),(6,5),(8.4,7.4),(6.8,10),(8,13.4)],.8,fill=k); LN(d,[(8.4,7.4),(12.6,6.6)],.7,fill=k); LN(d,[(6,5),(2.4,6.6)],.6,fill=k)
ROCKS=[(150,132,122),(196,104,72),(104,108,140),(112,150,120)]
def clay(d,im,two,c):
    q=nz(1.2,1.2,31+two,3)[:C*S*3:3,:C*S*3:3]; u=np.mgrid[0:C*S,0:C*S]/S; e=np.minimum(np.minimum(u[1],C-u[1]),np.minimum(u[0],C-u[0])); m=(e>.45)&(np.minimum(u[1],C-u[1])+np.minimum(u[0],C-u[0])>2.6); l=np.clip(q*1.6-.25,0,1); col=lerp(mix(c,(20,8,30),.45),c,l); w=((u[0]*1.+u[1]*.4+q*5)%4<.7); col=col*(1-.18*w[...,None]); b=(e<1.9)[...,None]; col=np.where(b&((u[0]<2)|(u[1]<2))[...,None],col*.6+np.array([255,236,200])*.4,np.where(b,col*.62,col)); return Image.fromarray(np.dstack([col,m*255]).clip(0,255).astype(np.uint8),'RGBA')
def roots(d,im,n):
    c=(134,88,52); rn=random.Random(5+n)
    for P in ([(0,3.4),(4,5.4),(8,3.4),(15,6)],[(2.6,15),(4.4,10),(3,6),(5.4,0)],[(15,11),(10,9.6),(6,12),(0,10.4)])[:3 if n>1 else 2]+(([(11,0),(9.4,5),(12,9),(10.6,15)],) if n>1 else ()):
        Q=[P[0]]+P+[P[-1]]; o=[]
        for i in range(1,len(Q)-2):
            for t in np.linspace(0,1,8): p0,p1,p2,p3=[np.array(q) for q in Q[i-1:i+3]]; o.append(tuple(.5*((2*p1)+(-p0+p2)*t+(2*p0-5*p1+4*p2-p3)*t*t+(-p0+3*p1-3*p2+p3)*t**3)))
        LN(d,o,2.3,fill=(40,20,26)); LN(d,o,1.4,fill=c); LN(d,[(a-.2,b-.35) for a,b in o],.5,fill=mix(c,(255,230,170),.5)); x,y=o[len(o)//2]; PG(d,[(x,y),(x+1.8,y-1.9),(x+2.4,y-.1)],fill=(96,170,70))
def ice(d,im,n):
    u=np.mgrid[0:C*S,0:C*S]/S; e=np.minimum(np.minimum(u[1],C-u[1]),np.minimum(u[0],C-u[0])); q=nz(2,2,50+n,3)[:C*S*4:4,:C*S*4:4]; by=((u[0]+u[1]).astype(int)%2==0); m=(e<.7+q*1.3+n*.6)&(e>.2); st_=(np.abs((u[1]+u[0]-11-(q-.5)*5))<.8)|(np.abs(u[1]-u[0]*.6-7)<.45)*(n>1); col=lerp((130,200,240),(244,254,255),np.clip(q*2.2-.6+(e<1.2)*.5,0,1)); return Image.fromarray(np.dstack([col,(m|st_)*255]).clip(0,255).astype(np.uint8),'RGBA')
def geode(d,im,hp):
    rock(d,im,21,(150,120,150),2)
    if hp<3: P=rockp(9,8,0,4.6 if hp==1 else 3.1); PG(d,P,fill=(46,14,70)); rn=random.Random(3); [PG(d,[(7.5+math.cos(a)*r*1.,7.5+math.sin(a)*r),(7.5+math.cos(a+.28)*r*.45,7.5+math.sin(a+.28)*r*.45),(7.5+math.cos(a-.28)*r*.45,7.5+math.sin(a-.28)*r*.45)],fill=((190,110,250),(130,60,210),(240,190,255))[i%3]) for r in ((4.3,) if hp==1 else (2.8,)) for i,a in enumerate(np.linspace(0,TAU,10)[:-1])]
    else: LN(d,[(5,5),(8,7),(7,10)],.6,fill=(60,36,70))
def clam(d,im,op):
    c,k=(236,170,190),(130,60,100); y=6.2-op*2.4
    d.pieslice((.6*S,(4.6)*S,14.4*S,14.4*S),0,180,fill=R0); d.pieslice((1.3*S,5.0*S,13.7*S,13.6*S),0,180,fill=mix(c,k,.4)); [LN(d,[(7.5+a*1.2,13),(7.5+a*3.1,9.5)],.6,fill=k) for a in (-1.6,-.8,0,.8,1.6)]
    if op: E(d,7.5,8.6,6.2,1.9,fill=(90,30,70)); E(d,7.5,8.9,5.2,1.2,fill=(255,214,226)); E(d,7.5,7.7,2.5,fill=R0); E(d,7.5,7.6,2.1,fill=(246,240,246)); E(d,6.9,6.9,.8,fill=(255,255,255))
    top=y+3.2; P=[(7.5+math.cos(a)*6.9,top+math.sin(a)*(6.1 if not op else 5.2)) for a in np.linspace(math.pi,TAU,15)]; PG(d,[(a+(a-7.5)*.08,b+(b-top)*.1+.4) for a,b in P],fill=R0); PG(d,P,fill=c); [LN(d,[(7.5,top-.2),P[i]],.6,fill=mix(c,k,.55)) for i in (2,4,6,8,10,12)]; LN(d,[(7.5+math.cos(a)*5.4,top+math.sin(a)*4.4) for a in np.linspace(math.pi*1.12,math.pi*1.5,6)],.8,fill=(255,236,242))
def sand(d,im,v,lava=0):
    u=np.mgrid[0:C*S,0:C*S]/S; q=nz(1.4,2,70+v+lava*9,3)[:C*S*3:3,:C*S*3:3]; t=np.sin((u[0]*1.15+np.sin(u[1]*.62+v*1.6)*1.3+q*3)); col=lerp((176,112,56),(255,220,136),np.clip(.55+t*.35+(q-.5),0,1)) if not lava else lerp((90,20,26),(255,190,60),np.clip(.4+t*.5+(q-.5)*2,0,1)); e=np.minimum(np.minimum(u[1],C-u[1]),np.minimum(u[0],C-u[0])); col=np.where((e<.9)[...,None],col*.62,col); return Image.fromarray(np.dstack([col,(np.hypot(np.maximum(0,2.2-u[1])+np.maximum(0,u[1]-C+2.2),np.maximum(0,2.2-u[0])+np.maximum(0,u[0]-C+2.2))<2.3)*255]).clip(0,255).astype(np.uint8),'RGBA')
def boulder_(d,im):
    c=(96,176,122); P=rockp(8,12,0,6.8); PG(d,[(7.5+(a-7.5)*1.1,7.6+(b-7.5)*1.1) for a,b in P],fill=R0); PG(d,P,fill=(120,84,60)); PG(d,[(6.8+(a-7.5)*.86,6.8+(b-7.5)*.86) for a,b in P],fill=(168,122,84)); Q=[(3.6,8),(5,3.6),(9.6,2.9),(12,6.4),(9.6,11),(5.6,11.4)]; PG(d,Q,fill=mix(c,(4,40,40),.45)); PG(d,[(7.2+(a-7.5)*.86,7.0+(b-7.2)*.86) for a,b in Q],fill=c); PG(d,[(5.4,6.8),(6.4,4.6),(9,4.4),(8,6.6)],fill=(206,250,214)); LN(d,[(6,9.6),(9.4,8.6),(10.6,6.4)],.7,fill=(150,226,170))
def great(k,skin):
    c=ROCKS[skin]; im=Image.new('RGBA',(30*S,30*S),(0,0,0,0)); d=ImageDraw.Draw(im); P=rockp(13,33+skin,0,13.8,.97,15,15); PG(d,[(15+(a-15)*1.05,15.2+(b-15)*1.05) for a,b in P],fill=R0)
    for i in range(13): a,b=P[i],P[(i+1)%13]; t=math.atan2((a[1]+b[1])/2-15,(a[0]+b[0])/2-15); l=.5-.5*(math.cos(t)*.5+math.sin(t)*.84); PG(d,[a,b,(15+(b[0]-15)*.6,15+(b[1]-15)*.6),(15+(a[0]-15)*.6,15+(a[1]-15)*.6)],fill=mix(mix(c,(16,8,40),.55),mix(c,(255,246,224),.4),l))
    PG(d,[(15+(a-15)*.62,15+(b-15)*.62) for a,b in P],fill=mix(c,(16,8,40),.25)); o=[4.2,6.4,8.4,10.4][k]; Q=rockp(10,50+k,0,o,1.,15,15); PG(d,[(15+(a-15)*1.12,15+(b-15)*1.12) for a,b in Q],fill=(255,226,150)); rn=random.Random(8)
    for j in range(k*3): a=rn.uniform(0,TAU); LN(d,[(15+math.cos(a)*o,15+math.sin(a)*o),(15+math.cos(a+.16)*(o+13)/2,15+math.sin(a+.16)*(o+13)/2),(15+math.cos(a)*12.6,15+math.sin(a)*12.6)],.8,fill=(30,12,34))
    h=Image.new('L',im.size,0); PG(ImageDraw.Draw(h),Q,fill=255); im.putalpha(ImageChops.subtract(im.getchannel('A'),h)); return im.resize((30,30),Image.LANCZOS)
def icon_(k):
    def f(d,im):
        if k==0: LN(d,[(4,12.6),(9.6,5.6)],2.6,fill=R0); LN(d,[(4,12.6),(9.6,5.6)],1.6,fill=(190,120,64)); PG(d,[(5.2,3.8),(9,1),(13.8,6),(10.8,9.2)],fill=R0); PG(d,[(6.2,3.9),(9,1.9),(12.8,6),(10.7,8.1)],fill=(190,200,220)); PG(d,[(6.2,3.9),(9,1.9),(10.4,3.4),(7.8,5.6)],fill=(250,252,255))
        if k==1: E(d,7.5,7.8,5.8,fill=R0); [d.arc((3*S,3.3*S,12*S,12.3*S),a,a+130,fill=(120,230,255),width=int(1.8*S)) for a in (10,190)]; PG(d,[(12.9,9.6),(8.8,9.4),(11.6,6.2)],fill=(220,250,255)); PG(d,[(2.1,6),(6.2,6.2),(3.4,9.4)],fill=(220,250,255))
        if k==2: PG(d,[(4,5),(11,5),(12.4,12.6),(2.6,12.6)],fill=R0); PG(d,[(4.8,5.8),(10.2,5.8),(11.4,11.8),(3.6,11.8)],fill=(255,196,80)); PG(d,[(5.6,6.6),(7.4,6.6),(6.6,11),(4.6,11)],fill=(255,250,220)); d.arc((4.6*S,.8*S,10.4*S,7.4*S),180,360,fill=(200,150,80),width=int(1.1*S))
        if k==3: P=[(7.5+math.cos(-math.pi/2+i*TAU/10)*(6.6 if i%2==0 else 2.9),7.9+math.sin(-math.pi/2+i*TAU/10)*(6.6 if i%2==0 else 2.9)) for i in range(10)]; PG(d,[(7.5+(a-7.5)*1.16,7.9+(b-7.9)*1.16) for a,b in P],fill=(70,30,20)); PG(d,P,fill=(255,196,60)); PG(d,[P[0],P[1],(7.5,7.9),P[9]],fill=(255,244,170)); PG(d,[P[8],P[9],(7.5,7.9)],fill=(255,244,170))
        if k==4: P=[(7.5+math.cos(-math.pi/2+i*TAU/10)*(6.2 if i%2==0 else 2.8),7.9+math.sin(-math.pi/2+i*TAU/10)*(6.2 if i%2==0 else 2.8)) for i in range(10)]; PG(d,P,fill=(20,12,34)); PG(d,[(7.5+(a-7.5)*.76,7.9+(b-7.9)*.76) for a,b in P],fill=(74,62,100))
        if k==5: RC(d,3.4,6.4,11.6,13,fill=R0); RC(d,4.2,7.2,10.8,12.2,fill=(196,160,90)); d.arc((4.6*S,1.6*S,10.4*S,10*S),180,360,fill=(220,226,240),width=int(1.4*S)); E(d,7.5,9.3,1.1,fill=R0)
    return tile(f)
def logo_():
    F=['/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf']; im=Image.new('RGBA',(120*S,40*S),(0,0,0,0)); f1=ImageFont.truetype(BON if os.path.exists(BON) else F[0],int(13*S)); f2=ImageFont.truetype(BON if os.path.exists(BON) else F[0],int(29*S))
    for t,f,y,x in (('THE',f1,6.5,60),('GEM ROAD',ImageFont.truetype(BON if os.path.exists(BON) else F[0],int(19.6*S)),25,60)):
        m=Image.new('L',im.size,0); ImageDraw.Draw(m).text((x*S,y*S),t,font=f,fill=255,anchor='mm',stroke_width=int(S*.35)); big=m.filter(ImageFilter.MaxFilter(2*int(1.2*S)+1)); 
        for k,c in ((ImageChops.offset(big,0,int(1.5*S)),(40,10,40)),(big,(84,28,40))): l=Image.new('RGBA',im.size,c+(0,)); l.putalpha(k); im.alpha_composite(l)
        ys=np.mgrid[0:im.height,0:im.width]; v=(ys[0]/S-(y-8 if y>10 else y-5))/(16 if y>10 else 9); c=cr([(0,(255,252,220)),(.42,(255,214,110)),(.5,(196,110,40)),(.56,(255,196,90)),(1,(255,240,180))],v); l=Image.fromarray(np.dstack([c,np.asarray(m)]).astype(np.uint8),'RGBA'); im.alpha_composite(l); e=ImageChops.subtract(m,ImageChops.offset(m,int(.5*S),int(.6*S))); l=Image.new('RGBA',im.size,(255,255,240,0)); l.putalpha(e); im.alpha_composite(l)
    return im.resize((120,40),Image.LANCZOS)
def launcher():
    im=Image.open('../land06.png').convert('RGB'); w=Image.open('../world.png').convert('RGB').crop((500,60,620,180)).resize((480,480),0).convert('RGBA'); w=img(arr(w)*.62+np.array([10,6,40])); n=480; k=n/60; d=ImageDraw.Draw(w); Q=[(6,50),(16,42),(28,46),(40,50),(54,44)]
    for i,(x,y) in enumerate(curve(Q,8)): i%3<2 and d.ellipse(((x-1)*k,(y-1)*k,(x+1)*k,(y+1)*k),fill=(255,236,170))
    def g(n_,x,y,r,ph=0):
        st.PH=ph; s=ST[n_][1](r*k/S,0); z=Image.new('RGBA',w.size,(0,0,0,0)); z.paste(s,(int(x*k-s.width/2),int(y*k-s.height/2))); w.alpha_composite(z); st.PH=0
    l=Image.new('RGBA',w.size,(0,0,0,0)); q=ImageDraw.Draw(l); q.ellipse((8*k,2*k,52*k,46*k),fill=(255,230,150,255)); w2=add(w,l.filter(ImageFilter.GaussianBlur(5*k)),.75); w.paste(w2)
    g('Ruby',15,33,10,.1); g('Emerald',45,33,10.5,.1); g('Diamond',30,21,17); g("Tiger's eye",30,46,10,.1); g('Moonstone',10,49,6.5); g('Amethyst',50,49,7)
    for x,y,r in ((23,12,8),(48,27,5)): d=ImageDraw.Draw(w); [d.polygon([((x+math.cos(a)*r)*k,(y+math.sin(a)*r)*k),((x-math.sin(a)*.7)*k,(y+math.cos(a)*.7)*k),((x+math.sin(a)*.7)*k,(y-math.cos(a)*.7)*k)],fill=(255,255,255)) for a in (0,1.571,3.1416,4.712)]
    return w.convert('RGB').resize((60,60),Image.LANCZOS)
if __name__=='__main__':
    T=[tile(lambda d,im,h=h,s=s: rock(d,im,s*7+h,ROCKS[s],h)) for s in range(4) for h in (1,2,3)]                              # 0-11: four rocks, three strengths
    T+=[tile(lambda d,im,t=t,c=c: clay(d,im,t,c)) for c in ((190,120,84),(120,140,120)) for t in (0,1)]                       # 12-15 clay, deep clay; silt
    T+=[tile(lambda d,im,n=n: roots(d,im,n)) for n in (1,2)]+[tile(lambda d,im,n=n: ice(d,im,n)) for n in (1,2)]             # 16-19
    T+=[tile(lambda d,im,h=h: geode(d,im,h)) for h in (1,2,3)]+[tile(lambda d,im,o=o: clam(d,im,o)) for o in (0,1)]          # 20-24
    T+=[tile(lambda d,im,v=v: sand(d,im,v)) for v in (0,1)]+[tile(lambda d,im,v=v: sand(d,im,v,1)) for v in (0,1)]+[tile(boulder_)]+[icon_(k) for k in range(6)]      # 25-28 sand, embers; 29 boulder; 30-35 hammer swap lamp star nostar lock
    A=Image.new('RGBA',(C*6,C*6)); [A.paste(t,(i%6*C,i//6*C)) for i,t in enumerate(T)]; pal(A).save('../things.png'); G=Image.new('RGBA',(120,120)); [G.paste(great(k,s),(30*k,30*s)) for k in range(4) for s in range(4)]; pal(G).save('../great.png'); pal(logo_()).save('../logo.png')
    import road; road.base.shape; w=Image.fromarray(road.base); w.save('../world.png'); open('../../src/route.h','w').write('/* GENERATED by assets/art/gen_things.py from road.py: where every stop is on the chart, and the way between them */\nstatic const int16_t STOPXY[21][2] = { '+', '.join('{ %d, %d }'%(round(x),round(y)) for x,y in road.XY)+' };\n')
    leg=[]; at=[0]
    for L in road.LEGS: P=[L[j] for j in range(0,len(L),2)]; leg+=P; at.append(len(leg))
    open('../../src/route.h','a').write('static const uint16_t LEGAT[21] = { '+', '.join(map(str,at))+' };\nstatic const int16_t LEG[%d][2] = { '%len(leg)+', '.join('{ %d, %d }'%(round(x),round(y)) for x,y in leg)+' };\n')
    s=Image.fromarray(road.base).resize((128,59),Image.LANCZOS).filter(ImageFilter.UnsharpMask(.7,120,0)); pal(s.convert('RGBA')).convert('RGB').save('../mapsmall.png'); launcher().save('../../icon.png')
