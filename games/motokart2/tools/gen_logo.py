#!/usr/bin/env python3
"""MotoKart 2: draws the title lettering and the start numbers. Letters are shapes given here, slanted, filled in bands of colour with a dark side below.
   gen_logo.py writes design/sheets/logo.png and count.png"""
import os, sys
from PIL import Image, ImageDraw, ImageChops
A = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")); Z = 8
G = {  # width, solid shapes, holes; on a grid 12 high
 "M": (13, [[(0, 12), (0, 0), (3.6, 0), (6.5, 4.6), (9.4, 0), (13, 0), (13, 12), (9.6, 12), (9.6, 5.8), (6.5, 10), (3.4, 5.8), (3.4, 12)]], []),
 "O": (11, [[(2.4, 0), (8.6, 0), (11, 2.4), (11, 9.6), (8.6, 12), (2.4, 12), (0, 9.6), (0, 2.4)]], [[(4.4, 3.3), (6.6, 3.3), (7.5, 4.2), (7.5, 7.8), (6.6, 8.7), (4.4, 8.7), (3.5, 7.8), (3.5, 4.2)]]),
 "T": (10.4, [[(0, 0), (10.4, 0), (10.4, 3.4), (7, 3.4), (7, 12), (3.4, 12), (3.4, 3.4), (0, 3.4)]], []),
 "K": (11.4, [[(0, 0), (3.5, 0), (3.5, 4.4), (7, 0), (11.2, 0), (6.6, 5.6), (11.4, 12), (7.2, 12), (3.5, 7.4), (3.5, 12), (0, 12)]], []),
 "A": (11.6, [[(4, 0), (7.6, 0), (11.6, 12), (8, 12), (7.4, 10), (4.2, 10), (3.6, 12), (0, 12)]], [[(5.8, 4), (6.8, 7.4), (4.8, 7.4)]]),
 "R": (11, [[(0, 0), (8.4, 0), (10.6, 2.2), (10.6, 5.8), (8.8, 7.5), (11, 12), (7.2, 12), (5.4, 8), (3.5, 8), (3.5, 12), (0, 12)]], [[(3.5, 3), (6.6, 3), (7.2, 3.6), (7.2, 4.6), (6.6, 5.2), (3.5, 5.2)]]),
 "2": (10.4, [[(1.8, 0), (8.4, 0), (10.4, 2), (10.4, 5), (4.4, 8.9), (10.4, 8.9), (10.4, 12), (0, 12), (0, 8.4), (6.9, 4), (6.9, 3), (3.5, 3), (3.5, 4.2), (0, 4.2), (0, 1.8)]], []),
 "1": (6.6, [[(2.6, 0), (6.4, 0), (6.4, 12), (2.8, 12), (2.8, 4.2), (0, 4.8), (0, 1.8)]], []),
 "3": (10.4, [[(1.8, 0), (8.4, 0), (10.4, 2), (10.4, 4.7), (9.2, 6), (10.4, 7.3), (10.4, 10), (8.4, 12), (1.8, 12), (0, 10.2), (0, 7.9), (3.5, 7.9), (3.5, 9), (6.9, 9), (6.9, 7.4), (4, 7.4), (4, 4.6), (6.9, 4.6), (6.9, 3), (3.5, 3), (3.5, 4.1), (0, 4.1), (0, 1.8)]], []),
 "G": (11, [[(2.4, 0), (8.6, 0), (11, 2.4), (11, 4.2), (7.5, 4.2), (7.5, 3.3), (4.4, 3.3), (3.5, 4.2), (3.5, 7.8), (4.4, 8.7), (7.5, 8.7), (7.5, 7.9), (5.8, 7.9), (5.8, 5.4), (11, 5.4), (11, 9.6), (8.6, 12), (2.4, 12), (0, 9.6), (0, 2.4)]], []),
 "!": (4, [[(0, 0), (3.8, 0), (3.3, 7.6), (.5, 7.6)], [(.3, 9), (3.5, 9), (3.5, 12), (.3, 12)]], []) }
def mask(text, h, wide=1.0, gap=1.0, slant=.22, W=128, H=40, x0=None, y0=4, arc=None):
    s = h / 12; tot = sum(G[c][0] * wide + gap for c in text) * s - gap * s + slant * h; x = (W - tot) / 2 if x0 is None else x0
    m = Image.new("L", (W * Z, H * Z), 0); d = ImageDraw.Draw(m)
    for c in text:
        w, sol, hol = G[c]; f = lambda P: [((x + u * wide * s + (12 - v) * s * slant) * Z, (y0 + v * s + (arc(x + u * s) if arc else 0)) * Z) for u, v in P]
        for P in sol: d.polygon(f(P), fill=255)
        for P in hol: d.polygon(f(P), fill=0)
        x += (w * wide + gap) * s
    return m.resize((W, H), Image.BOX)
def paint(o, m, bands, y0, y1, depth=2, side=(40, 14, 44), glow=None):
    W, H = m.size; p = o.load(); q = m.load(); on = lambda x, y: 0 <= x < W and 0 <= y < H and q[x, y] >= 120
    for y in range(H):
        for x in range(W):
            if not on(x, y) and any(on(x - k // 2, y - k) for k in range(1, depth + 1)): p[x, y] = side + (255,)
    for y in range(H):
        for x in range(W):
            if on(x, y): t = (y - y0) / (y1 - y0); c = bands[max(0, min(len(bands) - 1, int(t * len(bands))))]; p[x, y] = (tuple(min(255, int(v * .45 + 140)) for v in c) if not on(x, y - 1) else c) + (255,)
FIRE = [(255, 226, 92), (255, 206, 70), (255, 176, 56), (255, 142, 50), (250, 104, 48), (236, 70, 48), (214, 46, 50)]
ICE = [(236, 250, 255), (196, 236, 255), (146, 214, 255), (100, 184, 252), (70, 150, 244), (52, 116, 226)]
WHITE = [(255, 255, 255), (246, 248, 255), (232, 238, 250), (208, 218, 238), (184, 196, 224)]
# ---- the title: letters like a road sign with red sides, the two O are wheels, the 2 is a piece of the circuit
import math
K=(248,0,248)
def rect(x0,y0,x1,y1): return [(x0,y0),(x1,y0),(x1,y1),(x0,y1)]
def L(ch,w,h,s,c=None):     # outer polygons and holes; s: width of a stroke, c: cut corner
    c=s*.55 if c is None else c; b=s*.92
    if ch=='M': return [[(0,h),(0,0),(s,0),(w/2,h*.46),(w-s,0),(w,0),(w,h),(w-s,h),(w-s,h*.44),(w/2,h*.86),(s,h*.44),(s,h)]],[]
    if ch=='O': 
        i=c*.45; return [[(c,0),(w-c,0),(w,c),(w,h-c),(w-c,h),(c,h),(0,h-c),(0,c)]],[[(s+i,b),(w-s-i,b),(w-s,b+i),(w-s,h-b-i),(w-s-i,h-b),(s+i,h-b),(s,h-b-i),(s,b+i)]]
    if ch=='T': return [[(0,0),(w,0),(w,b),((w+s)/2,b),((w+s)/2,h),((w-s)/2,h),((w-s)/2,b),(0,b)]],[]
    if ch=='K': return [[(0,0),(s,0),(s,h*.36),(w-s*1.25,0),(w,0),(w,h*.02),(s*1.62,h*.47),(w,h),(w-s*1.32,h),(s,h*.66),(s,h),(0,h)]],[]
    if ch=='A': 
        t=s*.62; return [[(w/2-t,0),(w/2+t,0),(w,h),(w-s*1.06,h),(w-s*1.42,h*.78),(s*1.42,h*.78),(s*1.06,h),(0,h)]],[[(w/2,h*.24),(w/2+s*.62,h*.56),(w/2-s*.62,h*.56)]]
    if ch=='R': 
        i=c*.35; return [[(0,0),(w-c,0),(w,c),(w,h*.60-c*.7),(w-c*.8,h*.64),(w,h),(w-s*1.12,h),(w-s*1.55,h*.68),(s,h*.68),(s,h),(0,h)]],[[(s,b*.92),(w-s-i,b*.92),(w-s,b*.92+i),(w-s,h*.45-i),(w-s-i,h*.45),(s,h*.45)]]
    if ch=='2': 
        q=h/40; return [[(0,h*.34),(0,h*.20),(w*.20,0),(w*.80,0),(w,h*.17),(w,h*.42),(s*1.75,h-b),(w,h-b),(w,h),(0,h),(0,h*.80),(w-s,h*.37),(w-s,h*.25),(w-s-s*.34,b),(s*1.30,b),(s,h*.27),(s,h*.34)]],[]
def inside(P,x,y):
    r=False; j=len(P)-1
    for i in range(len(P)):
        (ax,ay),(bx,by)=P[i],P[j]
        if (ay>y)!=(by>y) and x<(bx-ax)*(y-ay)/(by-ay)+ax: r=not r
        j=i
    return r
class Glyph:
    def __init__(s,ch,x,y,w,h,st,shear=0,c=None):
        O,H=L(ch,w,h,st,c); f=lambda P:[(x+px,y+py) for px,py in P]; s.O=[f(p) for p in O]; s.H=[f(p) for p in H]; s.sh=shear; s.y1=y+h; s.y0=y; s.box=(x,y,w,h); s.ch=ch
        s.E=[(p[i],p[(i+1)%len(p)]) for p in s.O+s.H for i in range(len(p))]
        s.px={}
        for Y in range(int(y)-1,int(y+h)+2):
            off=int((s.y1-Y-1)//shear) if shear else 0
            for X in range(int(x)-1,int(x+w)+2):
                a,b=X+.5,Y+.5
                if any(inside(p,a,b) for p in s.O) and not any(inside(p,a,b) for p in s.H): s.px[(X+off,Y)]=s.near(a,b)
    def near(s,a,b):
        best=(9e9,0,0)
        for (ax,ay),(bx,by) in s.E:
            dx,dy=bx-ax,by-ay; l=math.hypot(dx,dy)
            if l<.01: continue
            t=max(0,min(1,((a-ax)*dx+(b-ay)*dy)/(l*l))); d=math.hypot(ax+t*dx-a,ay+t*dy-b); nx,ny=-(dy/l),dx/l
            # outward: away from the inside
            mx,my=ax+dx/2+nx*.05,ay+dy/2+ny*.05
            if any(inside(p,mx,my) for p in s.O) and not any(inside(p,mx,my) for p in s.H): nx,ny=-nx,-ny
            if d<best[0]-1e-6: best=(d,nx,ny)
        return best
def canvas(w=128,h=50): return Image.new('RGB',(w,h),K)
def put(im,x,y,c):
    if 0<=x<im.width and 0<=y<im.height: im.putpixel((int(x),int(y)),c)
def grow(S,ds): return {(x+a,y+b) for x,y in S for a,b in ds}
N4=[(0,0),(1,0),(-1,0),(0,1),(0,-1)]; N8=[(a,b) for a in(-1,0,1) for b in(-1,0,1)]
FACE=[(255,250,232),(255,236,190),(246,206,140)]; SIDE=[(214,52,48),(158,28,50),(104,16,50)]; RIM=(52,12,44)
def letters(im,gs,depth):
    S=set().union(*[g.px.keys() for g in gs]); T=set()
    for i in range(depth+1): T|=grow(S,[(i,i)])
    for x,y in grow(T,N4+[(1,1)]): put(im,x,y,RIM)
    for i in range(depth,0,-1):
        for g in gs:
            for (x,y),(d,nx,ny) in g.px.items(): put(im,x+i,y+i,SIDE[1] if ny>nx+.05 else SIDE[0])
    for g in gs:
        h=g.box[3]
        for (x,y),v in g.px.items():
            t=(y-g.y0)/h; put(im,x,y,FACE[0] if t<.42 else FACE[1] if t<.80 else FACE[2])
def wheel(im,cx,cy,r):
    for y in range(-r-2,r+4):
        for x in range(-r-2,r+4):
            a,b=x+.5,y+.5; d=math.hypot(a,b); ds=math.hypot(a-2,b-2)
            if d>r and ds<=r+.3: put(im,cx+x,cy+y,RIM)
            if d>r: continue
            an=math.atan2(b,a); l=(-a-b)/max(d,1)
            if d>r-3.6:
                notch=d>r-1.2 and int((an+math.pi)/(2*math.pi)*16)%2; c=(20,20,36) if notch else (96,102,132) if l>.9 and d<r-1 else (62,66,94) if l>-.2 else (38,40,62)
            elif d>r-4.8: c=(250,244,226) if l>-.6 else (190,182,196)
            else:
                k=(an/(2*math.pi)*5)%1; c=(255,214,84) if d<2.2 else (244,176,50) if k<.42 and l>0 else (206,124,44) if k<.42 else (60,24,48)
                if d<1.1: c=(255,250,214)
            put(im,cx+x,cy+y,c)
def road2(im,ox,oy):
    # the middle line of the 2: a bend over the top, a straight down, a straight along the foot
    P=[]; R=9.5; cx,cy=14,14.5
    for i in range(0,61):
        a=math.radians(188+i*(212/60)); P.append((cx+R*math.cos(a),cy+R*math.sin(a)))
    x0,y0=P[-1]; x1,y1=6.5,37.5
    for i in range(1,40): t=i/39; P.append((x0+(x1-x0)*t,y0+(y1-y0)*t))
    for i in range(1,50): P.append((x1+i*.43,y1))
    acc=[0]
    for a,b in zip(P,P[1:]): acc.append(acc[-1]+math.hypot(b[0]-a[0],b[1]-a[1]))
    W=5.6; D={}
    for y in range(-2,48):
        for x in range(-2,36):
            a,b=x+.5,y+.5; d,i=min((math.hypot(a-p[0],b-p[1]),i) for i,p in enumerate(P))
            if d<=W and not (i==0 and b>P[0][1]+1.2) and not (i==len(P)-1 and a>P[-1][0]): D[(x,y)]=(d,acc[i])
    S=set(D)
    for i in range(0,3):
        for x,y in grow(S,N4 if i else N8): put(im,ox+x+i,oy+y+i,RIM if i else RIM)
    for (x,y),(d,s) in D.items():
        q=int(s/3.7)
        if d>W-1.9: c=((236,64,56) if q%2 else (255,250,236))
        elif d<.75: c=(255,232,140) if int(s/3.2)%2==0 else (76,82,112)
        else: c=(92,98,130) if (x+y)<30 else (76,82,112)
        put(im,ox+x,oy+y,c)
def title():
    im=canvas(); wheel(im,38,11,10); wheel(im,81,11,10)
    letters(im,[Glyph('M',3,1,24,18,7),Glyph('T',50,1,19,18,7)],2)
    letters(im,[Glyph(c,x,23,w,20,7) for c,x,w in(('K',3,22),('A',26,23),('R',51,21),('T',74,19))],3)
    road2(im,95,1); o=im.crop((0,0,128,47)).convert('RGBA'); o.putdata([(0,0,0,0) if q[:3]==K else q for q in o.getdata()]); return o
def counts():                                                     # 3 2 1 GO!, 64 x 34 each
    S = Image.new("RGBA", (256, 34), (0, 0, 0, 0))
    for n, (t, b, s) in enumerate((("3", FIRE, (60, 14, 40)), ("2", FIRE, (60, 14, 40)), ("1", FIRE, (60, 14, 40)), ("GO!", [(240, 255, 170), (200, 248, 110), (146, 232, 84), (96, 210, 80), (56, 180, 82)], (12, 60, 50)))): o = Image.new("RGBA", (64, 34), (0, 0, 0, 0)); paint(o, mask(t, 28 if n < 3 else 24, 1, 1.1, .18, 64, 34, None, 2 if n < 3 else 5), b, 2, 30, 3, s); S.paste(o, (n * 64, 0))
    return S
if __name__ == "__main__": title().save(os.path.join(A, "..", "design", "sheets", "logo.png")); counts().save(os.path.join(A, "..", "design", "sheets", "count.png"))
