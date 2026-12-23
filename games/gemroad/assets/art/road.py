from st import *
import world as Wd
base=np.asarray(Image.open('world.png').convert('RGB')).copy(); MW,MH=Wd.MW,Wd.MH
STOP=[('Amber','BALTIC COAST',20.4,54.9,0,0),('Garnet','BOHEMIA',13.9,50.5,-9,5),('Peridot','ZABARGAD',36.2,23.6,0,0),('Turquoise','NISHAPUR',58.8,36.2,0,0),('Lapis lazuli','BADAKHSHAN',70.8,36.3,0,-3),('Sapphire','KASHMIR',76.2,33.4,8,6),('Moonstone','CEYLON',80.4,7,0,3),('Ruby','MOGOK',96.5,22.9,-2,6),('Jade','HPAKAN',96.3,25.6,4,-8),('Pearl','ISE BAY',136.8,34.3,0,0),('Black opal','LIGHTNING RIDGE',148,-29.4,0,0),('Rose quartz','MADAGASCAR',46.9,-19.8,0,0),('Malachite','KATANGA',26.5,-10.8,0,0),("Tiger's eye",'GRIQUALAND',22.6,-28.6,-6,1),('Diamond','KIMBERLEY',24.8,-28.7,7,-4),('Aquamarine','MINAS GERAIS',-42.2,-18.4,3,-4),('Topaz','OURO PRETO',-43.5,-20.4,-6,7),('Amethyst','ARTIGAS',-56.5,-30.4,0,2),('Emerald','MUZO',-74.1,5.6,0,0),('Fire opal','QUERETARO',-100.2,20.6,0,0),('Labradorite','LABRADOR',-61.7,56.6,0,0)]
XY=[]
for n,p,lo,la,dx,dy in STOP: x,y=Wd.xy(lo,la); XY.append((x+dx,y+dy))
def leg(a,b,k):
    (x0,y0),(x1,y1)=a,b; L=math.hypot(x1-x0,y1-y0); mx,my=(x0+x1)/2,(y0+y1)/2; q=min(38,L*.2)*(1 if k%2 else -1); c=(mx-(y1-y0)/L*q,my+(x1-x0)/L*q); n=max(4,int(L)); return [((1-t)**2*x0+2*t*(1-t)*c[0]+t*t*x1,(1-t)**2*y0+2*t*(1-t)*c[1]+t*t*y1) for t in np.linspace(0,1,n)]
def bend(k): return {9:0,10:1}.get(k,k)
LEGS=[leg(XY[i],XY[i+1],bend(i)) for i in range(len(XY)-1)]
def pix(a,x,y,c):
    if 0<=x<a.shape[1] and 0<=y<a.shape[0]: a[y,x]=c
SHIP=["...w....","...ww...","..www.w.","..wwwww.",".wwwwww.","...k....","bbbbbbb.",".bbbbb.."]
WH=[".....t.t","......t.",".nnn..n.","nnnnnnn.","nknnnn..",".www...."]
def spr(a,S_,x,y,m,fl=0):
    for j,l in enumerate(S_):
        for i,ch in enumerate(l[::-1] if fl else l):
            if ch!='.': pix(a,x+i,y+j,m[ch])
CS=dict(w=(255,250,236),k=(70,40,30),b=(140,76,44)); CW=dict(n=(52,84,140),t=(80,120,176),w=(170,210,230),k=(255,255,255))
def deco(a):
    for (lo,la),f in (((-32,32),0),((-142,14),1),((84,-18),0),((-20,-36),1),((172,12),0)): x,y=Wd.xy(lo,la); spr(a,SHIP,int(x),int(y),CS,f)
    for (lo,la),f in (((-34,54),0),((-112,-32),1),((70,-40),0),((166,-46+4),1),((-6,-18),1)): x,y=Wd.xy(lo,la); spr(a,WH,int(x),int(y),CW,f)
    cx,cy=[int(q) for q in Wd.xy(-133,-22)]; R_=21
    for y in range(-R_-6,R_+7):
        for x in range(-R_-6,R_+7):
            r=math.hypot(x,y); 
            if abs(r-R_*.72)<.6: pix(a,cx+x,cy+y,(96,160,204))
            for k in range(8):
                L=R_ if k%2==0 else R_*.62; t=k*math.pi/4; u=x*math.sin(t)-y*math.cos(t); v=x*math.cos(t)+y*math.sin(t); w=(L-u)*.2 if u>L*.18 else u*.95
                if 0<=u<=L and abs(v)<=w: pix(a,cx+x,cy+y,((255,236,190) if v<0 else (196,120,60)) if k%2==0 else ((180,214,232) if v<0 else (70,120,170)))
    for i,l in enumerate(("#..#","##.#","#.##","#..#")):
        for j,ch in enumerate(l):
            if ch=='#': pix(a,cx-2+j,cy-R_-7+i,(255,236,190))
    return a
deco(base)
def route(a,done,part=1.):
    for ps in (0,1):
        for i,L in enumerate(LEGS):
            for j,(x,y) in enumerate(L):
                on=i<done or (i==done and j<len(L)*part)
                if j%6<3 and 5<j<len(L)-4:
                    X,Y=int(round(x)),int(round(y))
                    if ps==0: [pix(a,X+p,Y+q,(34,30,54)) for p in (-1,0,1,2) for q in (-1,0,1,2)] if on else [pix(a,X+p,Y+q,(34,30,54)) for p in (0,1) for q in (0,1)]
                    elif on: [pix(a,X+p,Y+q,(255,240,190)) for p in (0,1) for q in (0,1)]
                    else: pix(a,X,Y,(160,180,200))
    return a
_n={}
def token(n,on,r=5.0):
    k=(n,on,r)
    if k not in _n:
        w=int(r*2+7); w+=w%2==0; z=Image.new('RGBA',(w*S,w*S),(0,0,0,0)); d=ImageDraw.Draw(z); c=w/2; f=lambda R_,cc,o=0: d.ellipse(((c-R_)*S,(c-R_+o)*S,(c+R_)*S,(c+R_+o)*S),fill=cc)
        f(r+2.4,(40,22,30),.5); f(r+1.7,(180,112,40) if on else (90,90,110)); f(r+1.6,(255,218,120) if on else (150,154,176),-.35); f(r+.6,(46,24,44) if on else (54,54,76))
        if on: s=ST[n][1](r*.88,0); z.alpha_composite(s,(int(c*S-s.width/2),int(c*S-s.height/2)))
        else: d.text((c*S,c*S),'?',font=font(r*1.5),fill=(170,174,196),anchor='mm')
        _n[k]=z.resize((w,w),Image.LANCZOS)
    return _n[k]
def world_img(done,part=1.,big=None):
    a=route(base.copy(),done,part); im=Image.fromarray(a).convert('RGBA')
    for i,(n,*_) in enumerate(STOP):
        t=token(n,i<=done,6.6 if i==big else 4.7); x,y=XY[i]; im.alpha_composite(t,(int(round(x-t.width/2)),int(round(y-t.height/2))))
    return im
def up(p): return p.convert('RGB').resize((W,W),0).convert('RGBA')
def bars(im,a,b,c): 
    l,d=layer(); RC(d,0,0,128,12.6,fill=(26,16,34,236)); RC(d,0,12.6,128,13.4,fill=(214,164,80,255)); RC(d,0,113.6,128,128,fill=(26,16,34,236)); RC(d,0,112.8,128,113.6,fill=(214,164,80,255)); im.alpha_composite(l); text(im,64,6.4,a,6.3,(255,232,176)); text(im,64,121,b,6.2,c); return im
def view(k,title_,sub,col,off=(0,0),ship=.45):
    im=world_img(k,ship,k); x,y=XY[k]; x0=int(min(max(0,x-64+off[0]),MW-128)); y0=int(min(max(0,y-62+off[1]),MH-128)); v=up(im.crop((x0,y0,x0+128,y0+128))); X,Y=x-x0,y-y0; v=spark(v,X-3,Y-4,6); d=ImageDraw.Draw(v); PG(d,[(X,Y-10),(X-4,Y-16),(X+4,Y-16)],fill=(255,255,255),outline=(90,20,40)); return done_crisp(bars(v,title_,sub,col))
def done_crisp(im): return im.convert('RGB').resize((128,128),Image.BOX)
def overview():
    im=world_img(14,.5); s=im.convert('RGB').resize((128,int(MH*128/MW)),Image.LANCZOS).filter(ImageFilter.UnsharpMask(.7,120,0)); r=random.Random(3); o=np.asarray(wood(r)).copy() if 0 else None
    z=Image.new('RGB',(128,128),(24,16,34)); z.paste(s,(0,15)); a=np.asarray(z).copy()
    for i,(x,y) in enumerate(XY): 
        X,Y=int(x/6),int(y/6)+15; c=(255,226,120) if i<14 else (255,255,255) if i==14 else (120,130,160)
        for q in (-1,0,1): pix(a,X+q,Y,(40,20,30)); pix(a,X,Y+q,(40,20,30))
        pix(a,X,Y,c); pix(a,X,Y-1,c) if i==14 else 0
    im=Image.fromarray(a).resize((W,W),0).convert('RGBA'); d=ImageDraw.Draw(im); RC(d,0,13.6,128,14.6,fill=(214,164,80)); RC(d,0,74,128,75,fill=(214,164,80)); text(im,64,6.6,'15 OF 21 PLACES',6.3,(255,232,176)); 
    for i in range(21): x,y=9+(i%7)*18.3,83.5+(i//7)*16.5; d=ImageDraw.Draw(im); d.rounded_rectangle(((x-7.4)*S,(y-7.2)*S,(x+7.4)*S,(y+7.2)*S),1.6*S,fill=(150,92,52)); d.rounded_rectangle(((x-6.6)*S,(y-6.4)*S,(x+6.6)*S,(y+6.4)*S),1.4*S,fill=(66,16,42)); (stone(im,STOP[i][0],x,y,5.3) if i<15 else E(d,x,y,4,fill=(44,8,28)))
    return done(im)
if __name__=='__main__':
    f=lambda s: ImageFont.truetype(FT,s); full=world_img(14,.5).convert('RGB').resize((MW*2,MH*2),0); O=Image.new('RGB',(MW*2+64,64+MH*2+40+512+60),(22,22,30)); d=ImageDraw.Draw(O); d.text((20,14),'THE GEM ROAD: the whole chart. You see one screen of it at a time, and it scrolls as you travel',font=f(26),fill=(255,240,210)); O.paste(full,(20,60)); y=60+MH*2+18
    V=[('Mogok, Burma: rubies',view(7,'THE GEM ROAD','MOGOK: RUBY',(255,150,166))),('Kimberley: diamonds',view(14,'THE GEM ROAD','KIMBERLEY: DIAMOND',(206,232,255),(6,-22))),('Muzo, Colombia: emeralds',view(18,'THE GEM ROAD','MUZO: EMERALD',(140,244,180),(10,6))),]
    for i,(t,p) in enumerate(V): O.paste(p.resize((512,512),0) if 0 else p.resize((384,384),0),(20+i*394,y)); d.text((20+i*394,y+392),t,font=f(18),fill=(210,205,225))
    p=overview()
    O.paste(p.resize((384,384),0),(20+3*394,y)); d.text((20+3*394,y+392),'Zoomed out, with your cabinet',font=f(18),fill=(210,205,225))
    O=O.crop((0,0,O.width,y+430)); O.save('/tmp/match3/world_map.png')
    Q=Image.new('RGB',(2*660+20,730),(22,22,30)); d=ImageDraw.Draw(Q)
    for i,(t,q) in enumerate((('Zoomed out: how far you are, and your cabinet',p),('On the road: Badakhshan, lapis lazuli',view(4,'THE GEM ROAD','BADAKHSHAN: LAPIS',(150,180,255),(-4,0))))): Q.paste(q.resize((640,640),0),(20+i*660,20)); d.text((20+i*660,670),t,font=f(20),fill=(210,205,225))
    Q.save('/tmp/match3/world_map_screens.png')
