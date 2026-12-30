"""Flat pixel drawing for the card styles: hand placed grids and hard-edged shapes, no blending, no shading."""
import sys,math
from PIL import Image, ImageDraw
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/..')
from suits import RANKS,S7,S5,S13
W,H=30,42
def h(c): return tuple(int(c[i:i+2],16) for i in(0,2,4))+(255,)
class Card:
    def __init__(s,paper,edge=None,w=W,ht=H):
        s.w,s.h=w,ht; s.im=Image.new('RGBA',(w,ht),h(paper)); s.d=ImageDraw.Draw(s.im); s.p=s.im.load(); s.edge=edge
    def px(s,x,y,c):
        if 0<=x<s.w and 0<=y<s.h and c: s.p[x,y]=h(c)
    def g(s,x,y,t,pal,mir=None,odd=0,flip=0,clip=None):
        """grid; mir: palette of the mirrored right half; odd: the middle column is shared"""
        R=t.strip('\n').split('\n') if '\n' in t else t.split(); n=max(len(r) for r in R)
        for j,r in enumerate(R):
            for i,c in enumerate(r):
                if c in '. ': continue
                X=x+(n-1-i if flip else i)
                if clip is None or clip(X,y+j): s.px(X,y+j,pal.get(c))
                if mir is not None:
                    X=x+2*n-1-odd-i
                    if clip is None or clip(X,y+j): s.px(X,y+j,mir.get(c))
    def P(s,c,*pts): s.d.polygon([tuple(p) for p in pts],fill=h(c))
    def R(s,c,x,y,w,ht): s.d.rectangle((x,y,x+w-1,y+ht-1),fill=h(c))
    def L(s,c,*pts,w=1): s.d.line([tuple(p) for p in pts],fill=h(c),width=w)
    def E(s,c,x,y,rx,ry=None,out=None):
        ry=rx if ry is None else ry
        for j in range(s.h):
            for i in range(s.w):
                q=((i-x)/rx)**2+((j-y)/ry)**2
                if q<=1 and (out is None or ((i-x)/(rx-out))**2+((j-y)/(ry-out))**2>1): s.px(i,j,c)
    def where(s,f,c,on=None):
        o=h(on) if on else None
        for j in range(s.h):
            for i in range(s.w):
                if f(i,j) and (o is None or s.p[i,j]==o): s.px(i,j,c)
    def glyph(s,G,x,y,c,flip=0):
        for j,r in enumerate(G[::-1] if flip else G):
            for i,q in enumerate(r):
                if q not in '. ': s.px(x+i,y+j,c)
    def done(s,r=2):
        if s.edge:
            s.R(s.edge,0,0,s.w,1); s.R(s.edge,0,s.h-1,s.w,1); s.R(s.edge,0,0,1,s.h); s.R(s.edge,s.w-1,0,1,s.h)
        for a in range(r):
            for b in range(r-a):
                for x,y in((a,b),(s.w-1-a,b),(a,s.h-1-b),(s.w-1-a,s.h-1-b)): s.p[x,y]=(0,0,0,0)
        if s.edge and r==2:
            for x,y in((1,1),(s.w-2,1),(1,s.h-2),(s.w-2,s.h-2)): s.px(x,y,s.edge)
        return s.im
def sheet(ims,f,z=8,cols=7,bg=(60,62,60)):
    w,hh=max(i.width for i in ims)*z+10,max(i.height for i in ims)*z+10; o=Image.new('RGB',(cols*w,-(-len(ims)//cols)*hh),bg)
    for k,i in enumerate(ims): j=i.resize((i.width*z,i.height*z),0); o.paste(j,(k%cols*w+5,k//cols*hh+5),j)
    o.save(f)
NAMES=['base','mult','rare','ace','odd','even','number','face','fib']; TAROTS=['gambler','angel','sun']
D47={k:v.split() for k,v in {'2':'.XX. X..X ...X ..X. .X.. X... XXXX','3':'XXX. ...X ...X .XX. ...X ...X XXX.','5':'XXXX X... XXX. ...X ...X X..X .XX.','8':'.XX. X..X X..X .XX. X..X X..X .XX.','1':'.X. XX. .X. .X. .X. .X. XXX','0':'.XX. X..X X..X X..X X..X X..X .XX.','-':'... ... ... XXX ... ... ...','J':'..XX ...X ...X ...X ...X X..X .XX.','Q':'.XX. X..X X..X X..X X..X X.X. .X.X','K':'X..X X..X X.X. XX.. X.X. X..X X..X','4':'X..X X..X X..X XXXX ...X ...X ...X'}.items()}
D47[' ']=['.']*7; D47['6']='.XX. X... X... XXX. X..X X..X .XX.'.split()
def word(c,s,x,y,k,gap=1):
    for q in s: c.glyph(D47[q],x,y,k); x+=len(D47[q][0])+gap
    return x
PIP={1:[(2,2)],2:[(0,0),(4,4)],3:[(0,0),(2,2),(4,4)],4:[(0,0),(4,0),(0,4),(4,4)],5:[(0,0),(4,0),(2,2),(0,4),(4,4)],6:[(0,0),(4,0),(0,2),(4,2),(0,4),(4,4)]}
def die(c,n,x,y,face,pip,z=1):
    """a flat die: 7x7 with 1 pixel pips, or 10x10 with 2 pixel pips"""
    w=7 if z==1 else 10; c.R(face,x+1,y,w-2,w); c.R(face,x,y+1,w,w-2)
    for a,b in PIP[n]: c.R(pip,x+1+a*(6 if z==2 else 4)//4,y+1+b*(6 if z==2 else 4)//4,z,z)
def check(t,n):
    for r in t.strip('\n').split('\n'): assert len(r)==n,(len(r),n,r)
def look(m,f,z=6):
    """every picture of one style on one sheet"""
    I=[m.court(r,s) for s in range(4) for r in 'KQJ']+[m.joker(n) for n in NAMES]+[m.tarot(n) for n in TAROTS]+[m.upgrade(),m.back()]+[m.number('A',s) for s in range(4)]+[m.number('7',s) for s in range(4)]
    sheet(I,f,z,9)
