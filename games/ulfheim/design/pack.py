# assets/*.png + *.txt -> src/art.h. Edit the pictures, run this, build.
import os; H=os.path.dirname(os.path.abspath(__file__)); os.chdir(H+'/..')
from PIL import Image; import numpy as np
def c565(c): r,g,b=c; return (r>>3)<<11|(g>>2)<<5|b>>3
o=['/* made by design/pack.py from assets/sprites.png and assets/pieces.png */','typedef struct { const uint8_t *px; uint8_t w, h; int8_t ox, oy; } Spr;','typedef struct { const char *name, *cell; struct { float len; int8_t x[12], y[12]; } arm[4]; } Piece;']
def arr(n,b): o.append(f'static const uint8_t {n}[{len(b)}] = {{'); b=list(map(int,b)); o.extend(','.join(map(str,b[i:i+48]))+',' for i in range(0,len(b),48)); o.append('};')
im=Image.open('assets/sprites.png'); a=np.array(im); p=(im.getpalette()+[0]*768)[:768]; o.append('static const uint16_t SPR_PAL[256] = {'+','.join(str(c565(p[i*3:i*3+3])) for i in range(256))+'};')
# Sprites are packed, half a byte a pixel. NEXT[c] lists the 14 colours that most often stand to the right of colour c; 14 says "as the one above"; 15 says the colour itself follows, in two halves.
# A sprite: for every eighth row where it begins (two bytes), then the rows: left edge, how many, the halves. Every eighth row starts without knowing the one above, so drawing can begin there.
from collections import Counter
S=[]
for l in open('assets/sprites.txt'): n,*v=l.split(); x,y,w,h,ox,oy=map(int,v); S.append((n,a[y:y+h,x:x+w],ox,oy))
def rows(s):
    for r in range(len(s)):
        z=np.flatnonzero(s[r]); yield (0,s[r][:0],None) if not len(z) else (z[0],s[r][z[0]:z[-1]+1],s[r-1][z[0]:z[-1]+1] if r%8 else np.zeros(z[-1]+1-z[0],int))
C=[Counter() for _ in range(256)]
for _ in range(2):
    K=[{int(v):i for i,(v,_) in enumerate(c.most_common(14))} for c in C]; C=[Counter() for _ in range(256)]      # second time round without those that "as above" already says
    for _,s,_,_ in S:
        for x0,r,u in rows(s):
            p=0
            for i,v in enumerate(r): v=int(v); C[p][v]+=1 if v!=u[i] else .45; p=v
T=[[int(v) for v,_ in c.most_common(14)] for c in C]; T=[t+[0]*(14-len(t)) for t in T]; K=[{v:i for i,v in reversed(list(enumerate(t)))} for t in T]
def enc(s):
    ix=[]; out=bytearray(); nb=2*((len(s)+7)//8)
    for r,(x0,q,u) in enumerate(rows(s)):
        if r%8==0: ix+=[(nb+len(out))&255,(nb+len(out))>>8]
        out+=bytes((int(x0),len(q))); h=[]; p=0
        for i,v in enumerate(q): v=int(v); h+=[K[p][v]] if v in K[p] else [14] if v==u[i] else [15,v&15,v>>4]; p=v
        if len(h)&1: h.append(0)
        out+=bytes(h[i]|h[i+1]<<4 for i in range(0,len(h),2))
    return bytes(ix)+bytes(out)
def dec(b,w,h):
    s=np.zeros((h,w),int)
    for r in range(h):
        if r%8==0: at=b[r//4]|b[r//4+1]<<8; up=np.zeros(w,int)
        x0,n=b[at],b[at+1]; at+=2; k=0; p=0; row=np.zeros(w,int); g=lambda k:b[at+(k>>1)]>>(k&1)*4&15
        for i in range(n):
            t=g(k); k+=1
            if t<14: p=T[p][t]
            elif t==14: p=up[x0+i]
            else: p=g(k)|g(k+1)<<4; k+=2
            row[x0+i]=p
        at+=(k+1)>>1; s[r]=up=row
    return s
N=[];D=[];B=[];off=0; raw=0
for n,s,ox,oy in S:
    b=enc(s); h,w=s.shape; assert (dec(b,w,h)==s).all(),n; B.append(np.frombuffer(b,'uint8')); N.append(n); D.append(f'{{ SPR_PX + {off}, {w}, {h}, {ox}, {oy} }}'); off+=len(b); raw+=s.size
print('sprites',raw,'->',off); arr('NEXT',np.array(T,"uint8")[:int(a.max())+1].ravel())
arr('SPR_PX',np.concatenate(B)); o.append('enum { '+', '.join('P_'+n for n in N)+', NSPR };'); o.append('static const Spr SPR[NSPR] = {'+', '.join(D)+'};')
im=Image.open('assets/pieces.png'); a=np.array(im); p=im.getpalette()[:192]; o.append('static const uint16_t LAND_PAL[64] = {'+','.join(str(c565(p[i*3:i*3+3])) for i in range(64))+'};'); L=open('assets/pieces.txt').read().split('\n')[:-1]; B=[];D=[]
for l in L:
    n,x,y,cell,*arms=l.split(); x=int(x); y=int(y); B.append(a[y:y+120,x:x+96].ravel()); A={}
    for q in arms: s,ln,pt=q.split(':'); pt=[t.split('/') for t in pt.split(',')]; A[s]=f'{{ {ln}f, {{{",".join(t[0] for t in pt)}}}, {{{",".join(t[1] for t in pt)}}} }}'
    D.append(f'{{ "{n.replace("_"," ")}", "{cell}", {{ {", ".join(A.get(s,"{ 0, {0}, {0} }") for s in "NESW")} }} }}')
arr('LAND_PX',np.concatenate(B)); arr('SKIRT_PX',a[-40:,:96].ravel()); o.append(f'#define NPIECE {len(L)}'); o.append('static const Piece PIECE[NPIECE] = {\n'+',\n'.join(D)+'};')
open('src/art.h','w').write('\n'.join(o)+'\n'); print('art.h',off+len(L)*11520+3840,'bytes of pictures')
