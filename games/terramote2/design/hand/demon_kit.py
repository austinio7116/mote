"""Pixel pen: flat planes from corner points set by hand, one-pixel lines, hand-written grids. No blur, no shrinking."""
from PIL import Image, ImageDraw
import math
C=dict(k='07050a',K='140c14',d='22141a',D='341c20',b='54262a',B='7c3830',r='a04c34',          # night black to dried blood
 n='3c3440',N='5c5260',a='847888',                                                          # ash, cold
 e='5a1408',E='a82808',o='f05008',O='ff9020',y='ffc848',w='fff4c0',                          # ember
 g='0c3818',G='1c7828',l='58d030',L='b8ff50',W='f0ffc8',                                     # sickly green
 t='241c1c',T='4c3c34',s='7c6650',S='b09870',i='dcc89c',I='f8ecc8',                          # bone
 c='6c7098',c2='9aa0c8')                                                                    # moon on an edge
C={k:tuple(int(v[i:i+2],16) for i in(0,2,4)) for k,v in C.items()}
class Pen:
    def __init__(s,w=64,h=64): s.w=w;s.h=h;s.im=Image.new('RGBA',(w,h),(0,0,0,0)); s.d=ImageDraw.Draw(s.im)
    def P(s,c,*p): s.d.polygon([(round(p[i]),round(p[i+1])) for i in range(0,len(p),2)],fill=C[c]+(255,))
    def L(s,c,*p): s.d.line([(round(p[i]),round(p[i+1])) for i in range(0,len(p),2)],fill=C[c]+(255,))
    def X(s,c,*p):
        for i in range(0,len(p),2):
            if 0<=round(p[i])<s.w and 0<=round(p[i+1])<s.h: s.im.putpixel((round(p[i]),round(p[i+1])),C[c]+(255,))
    def cut(s,*p): s.d.polygon([(round(p[i]),round(p[i+1])) for i in range(0,len(p),2)],fill=(0,0,0,0))
    def limb(s,pts,ws,cs):
        """pts=[(x,y)..], ws=widths, cs=(dark,mid,light): three planes, the light one on the upper left"""
        for k,(c,f0,f1) in enumerate(((cs[0],1,1),(cs[1],1,.15),(cs[2],1,-.55))):
            if c is None: continue
            A=[];B=[]
            for i,(x,y) in enumerate(pts):
                p=pts[max(0,i-1)];q=pts[min(len(pts)-1,i+1)]; dx,dy=q[0]-p[0],q[1]-p[1]; n=math.hypot(dx,dy) or 1; nx,ny=-dy/n,dx/n
                if nx+ny*1.3>0: nx,ny=-nx,-ny
                h=ws[i]/2; A.append((x+nx*h*f0,y+ny*h*f0)); B.append((x-nx*h*f1,y-ny*h*f1))
            s.d.polygon([(round(x),round(y)) for x,y in A+B[::-1]],fill=C[c]+(255,))
    def grid(s,x,y,rows,flip=0):
        for j,l in enumerate(rows.strip('\n').split('\n')):
            for i,c in enumerate(l):
                if c in ' .': continue
                px=x+(len(l)-1-i if flip else i)
                if 0<=px<s.w and 0<=y+j<s.h: s.im.putpixel((px,y+j),(0,0,0,0) if c=='_' else C[c]+(255,))
    def rim(s,cold='c',hot=None,dark='kKdDbnNtBgeT'):
        D={C[x] for x in dark}; src=s.im.copy(); p=src.load(); q=s.im.load(); A=lambda x,y: 0<=x<s.w and 0<=y<s.h and p[x,y][3]
        for y in range(s.h):
            for x in range(s.w):
                if not p[x,y][3] or p[x,y][:3] not in D: continue
                if not A(x,y-1) and (A(x+1,y) or A(x-1,y)): q[x,y]=C[cold]+(255,)
                elif not A(x-1,y) and not A(x-1,y-1) and A(x,y+1): q[x,y]=C[cold]+(255,)
                elif hot and not A(x,y+1) and A(x+1,y) and A(x-1,y): q[x,y]=C[hot]+(255,)
    def under(s,o): b=o.im.copy(); b.alpha_composite(s.im); s.im=b; s.d=ImageDraw.Draw(s.im)
    def over(s,o): s.im.alpha_composite(o.im); s.d=ImageDraw.Draw(s.im)
def lerp(a,b,t): return a+(b-a)*t
