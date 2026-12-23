import math,random,sys
import numpy as np
from PIL import Image,ImageDraw,ImageFilter,ImageChops,ImageFont
S=8; W=128*S
sys.path.insert(0,'.')
def grad(stops):
    y=np.linspace(0,1,W); a=np.stack([np.interp(y,[s[0] for s in stops],[s[1][c] for s in stops]) for c in range(3)],-1); return Image.fromarray(np.repeat(a[:,None],W,1).astype(np.uint8)).convert('RGBA')
def layer(): i=Image.new('RGBA',(W,W),(0,0,0,0)); return i,ImageDraw.Draw(i)
def add(im,l,k=1.):
    a=np.asarray(im.convert('RGB')).astype(float); b=np.asarray(l).astype(float); return Image.fromarray(np.clip(a+b[...,:3]*b[...,3:]/255*k,0,255).astype(np.uint8)).convert('RGBA')
def glow(im,l,r,k=1.): return add(im,l.filter(ImageFilter.GaussianBlur(r*S)),k)
mix=lambda a,b,t: tuple(int(p+(q-p)*t) for p,q in zip(a,b))
def shade(mask_fn,c,cx,cy,r,rim=(20,14,40)):
    """a lit solid: draws mask with a dark rim, a top-left light and a bounce"""
    n=int(r*2.6); m=Image.new('L',(n,n),0); mask_fn(ImageDraw.Draw(m),n/2,n/2,r); mm=np.asarray(m)/255.
    yy,xx=np.mgrid[0:n,0:n]; u=(xx-n/2)/r; v=(yy-n/2)/r; l=np.clip(.62-.42*(u*.6+v*.9),0,1.15)[...,None]; c=np.array(c,float); col=c*l+np.array([255,250,235.])*np.clip(l-.86,0,1)*1.6
    hl=np.exp(-(((u+.32)**2+(v+.42)**2)/.035))[...,None]; col=np.clip(col+hl*170,0,255); o=np.dstack([col,mm*255]).astype(np.uint8); o=Image.fromarray(o,'RGBA')
    ring=m.filter(ImageFilter.MaxFilter(2*int(S*.7)+1)); base=Image.new('RGBA',(n,n),rim+(0,)); base.putalpha(ring); base.alpha_composite(o); return base,(int(cx-n/2),int(cy-n/2))
def put(im,sp): im.alpha_composite(sp[0],(max(0,sp[1][0]),max(0,sp[1][1])))
def poly(p): return lambda d,x,y,r: d.polygon([(x+a*r,y+b*r) for a,b in p],fill=255)
def petals(n,l=.62,w=.42,o=0): 
    def f(d,x,y,r):
        for k in range(n): a=o+k*2*math.pi/n; px,py=x+math.cos(a)*r*l,y+math.sin(a)*r*l; d.ellipse((px-w*r,py-w*r,px+w*r,py+w*r),fill=255)
        d.ellipse((x-r*.4,y-r*.4,x+r*.4,y+r*.4),fill=255)
    return f
circ=lambda k=.9: (lambda d,x,y,r: d.ellipse((x-r*k,y-r*k,x+r*k,y+r*k),fill=255))
def leafm(d,x,y,r):
    P=[]; 
    for i in range(41): t=i/40; w=math.sin(math.pi*t)**.8*.52; P.append((t*2-1,w))
    P+= [(a,-b) for a,b in P[::-1]]; c=math.cos(-.8);s=math.sin(-.8); d.polygon([(x+(a*c-b*s)*r,y+(a*s+b*c)*r) for a,b in P],fill=255)
font=lambda s: ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',int(s*S))
def text(im,x,y,t,s,c=(255,250,230),a='mm',rim=(20,14,40)): ImageDraw.Draw(im).text((x*S,y*S),t,font=font(s),fill=c,anchor=a,stroke_width=int(S*.9),stroke_fill=rim)
def done(im): return im.convert('RGB').resize((128,128),Image.LANCZOS).filter(ImageFilter.UnsharpMask(.6,70,0))
def board(seed,n,cols,rows):
    r=random.Random(seed); g=[[0]*cols for _ in range(rows)]
    for y in range(rows):
        for x in range(cols):
            while 1:
                v=r.randrange(n)
                if (x>1 and g[y][x-1]==g[y][x-2]==v) or (y>1 and g[y-1][x]==g[y-2][x]==v): continue
                g[y][x]=v; break
    return g
def shade(mask_fn,c,cx,cy,r,rim=(20,14,40)):
    n=int(r*2.7); m=Image.new('L',(n,n),0); mask_fn(ImageDraw.Draw(m),n/2,n/2,r); mm=np.asarray(m)/255.; inn=np.asarray(m.filter(ImageFilter.GaussianBlur(r*.16)))/255.
    yy,xx=np.mgrid[0:n,0:n]; u=(xx-n/2)/r; v=(yy-n/2)/r; l=np.clip(.86-.34*(u*.55+v*.85),0,1.3)*(.62+.38*np.clip((inn-.5)*2.4,0,1)); l=l[...,None]; c=np.array(c,float); dark=c*np.array([.55,.45,.72]); col=dark+(c*1.06-dark)*np.clip(l*1.25-.25,0,1)+np.array([255,250,235.])*np.clip(l-.98,0,1)*1.2
    hl=np.exp(-(((u+.3)**2+(v+.4)**2)/.03))[...,None]; col=np.clip(col+hl*150,0,255); o=Image.fromarray(np.dstack([col,mm*255]).astype(np.uint8),'RGBA')
    ring=m.filter(ImageFilter.MaxFilter(2*int(min(S*.7,r*.14))+1)); base=Image.new('RGBA',(n,n),rim+(0,)); base.putalpha(ring); base.alpha_composite(o); return base,(int(cx-n/2),int(cy-n/2))
def put(im,sp):
    s,(x,y)=sp; t=Image.new('RGBA',im.size,(0,0,0,0)); t.paste(s,(x,y)); im.alpha_composite(t)
def E(d,x,y,rx,ry=None,**k): ry=rx if ry is None else ry; d.ellipse(((x-rx)*S,(y-ry)*S,(x+rx)*S,(y+ry)*S),**k)
def PG(d,P,**k): d.polygon([(a*S,b*S) for a,b in P],**k)
def LN(d,P,w=1,**k): d.line([(a*S,b*S) for a,b in P],width=max(1,int(w*S)),joint='curve',**k)
def RC(d,x0,y0,x1,y1,**k): d.rectangle((x0*S,y0*S,x1*S,y1*S),**k)
FT='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def logo(im,lines,ys,size,top,bot,rim,glowc=None,font_=None):
    m=Image.new('L',(W,W),0); d=ImageDraw.Draw(m); f=ImageFont.truetype(font_ or FT,int(size*S))
    for t,y in zip(lines,ys): d.text((W/2,y*S),t,font=f,fill=255,anchor='mm',stroke_width=int(S*.25))
    big=m.filter(ImageFilter.MaxFilter(2*int(1.3*S)+1)).filter(ImageFilter.GaussianBlur(S*.15)); drop=ImageChops.offset(big,0,int(1.6*S))
    if glowc: l=Image.new('RGBA',(W,W),glowc+(0,)); l.putalpha(big); im=glow(im,l,6,.9)
    for k in (drop,big): l=Image.new('RGBA',(W,W),rim+(0,)); l.putalpha(k); im.alpha_composite(l)
    a=np.zeros((W,W,4)); 
    for y in ys: 
        h=size*S*.42; lo=max(0,int(y*S-h*1.4)); hi=int(y*S+h*1.4); t=np.clip((np.arange(lo,hi)-(y*S-h))/(2*h),0,1)[:,None]; a[lo:hi,:,:3]=(np.array(top)*(1-t)+np.array(bot)*t)[:,None]
    a[...,3]=np.asarray(m); im.alpha_composite(Image.fromarray(a.astype(np.uint8),'RGBA')); return im
def frame(im,ox,oy,C,R_,T,fill,line,ca,cb,pad=2.5,rad=4):
    l,d=layer(); d.rounded_rectangle(((ox-pad)*S,(oy-pad)*S,(ox+C*T+pad)*S,(oy+R_*T+pad)*S),rad*S,fill=fill,outline=line,width=int(S*1.1))
    for y in range(R_):
        for x in range(C): d.rounded_rectangle(((ox+x*T+.4)*S,(oy+y*T+.4)*S,(ox+x*T+T-.4)*S,(oy+y*T+T-.4)*S),2*S,fill=ca if (x+y)%2 else cb)
    im.alpha_composite(l)
def node(im,x,y,n,state,c,r=6.2):
    put(im,shade(circ(.95),c if state else (120,120,140),x*S,y*S,r*S)); text(im,x,y+.2,str(n),5.6 if n<10 else 5,(255,255,255) if state else (190,190,205))
    if state>1:
        d=ImageDraw.Draw(im)
        for k in range(3): a=[(x-5+k*5+math.cos(-1.57+i*math.pi/5)*(2.4 if i%2==0 else 1.1),y+7.6+(k==1)*1.2+math.sin(-1.57+i*math.pi/5)*(2.4 if i%2==0 else 1.1)) for i in range(10)]; PG(d,a,fill=(255,222,80) if k<state-1 else (90,84,110),outline=(60,30,40))
def sheet(title,note,shots,pieces,out,Z=5):
    H=128*Z; O=Image.new('RGB',(2*H+60,2*(H+50)+260),(22,22,30)); d=ImageDraw.Draw(O); f=lambda s: ImageFont.truetype(FT,s); d.text((20,14),title,font=f(34),fill=(255,240,210))
    for i,(n,p) in enumerate(shots): x=20+(i%2)*(H+20); y=64+(i//2)*(H+44); O.paste(p.resize((H,H),0),(x,y)); d.text((x,y+H+6),n,font=f(20),fill=(210,205,225))
    y=64+2*(H+44)+6; 
    for i,(n,p) in enumerate(pieces): x=20+i*((2*H+20)//len(pieces)); O.paste(p.resize((p.width*4,p.height*4),0),(x,y)); d.text((x,y+p.height*4+4),n,font=f(15),fill=(210,205,225))
    O.save(out)
def icon(fn,bg,w=28):
    global W; o=W; im=Image.new('RGBA',(W,W),bg+(255,)); im=fn(im,w/2,w/2) or im; return im.crop((0,0,w*S,w*S)).convert('RGB').resize((w,w),Image.LANCZOS)
