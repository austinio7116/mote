"""Every pairing of the 32 sides: is one strip clear of the other? Works from src/teams.h, with the same sums.   strips.py [SHEET.png]"""
import re,sys,math,os
from PIL import Image,ImageDraw,ImageFont
H=os.path.dirname(os.path.abspath(__file__)); s=open(H+'/../src/teams.h').read(); C={m[1]:tuple(map(int,m[2].split(','))) for m in re.finditer(r'#define (\w_) T_\(([\d,]+)\)',s)}
T=[]
for m in re.finditer(r'\{ "([A-Z ]+)", "([A-Z]{3})", [0-9, ]+, \{\{ (.*?) \}, \{ (.*?) \}, \{ (.*?) \}\} \}',s): T.append((m[1],m[2],[[C[x] if x in C else tuple(map(int,x[3:-1].split(','))) for x in re.findall(r'T_\([^)]*\)|[A-Z]_',m[k])] for k in (3,4,5)]))
assert len(T)==32 and all(len(k)==4 for t in T for k in t[2]); CLEAR=int(re.search(r'#define CLEAR (\d+)',s)[1])
def f(c): r,g,b=[v&~7 for v in c]; u=r-.5*(g+b); v=.866*(g-b); return .3*r+.59*g+.11*b,math.hypot(u,v),math.degrees(math.atan2(v,u))
def ap(a,b):
    A,B=f(a),f(b); d=abs(A[2]-B[2]); d=360-d if d>180 else d; return abs(A[0]-B[0])*.39+(d*.42 if A[1]>70 and B[1]>70 else abs(A[1]-B[1])*.05)
def pick(h,a):
    best=(-1,0,0)
    for i in range(3):
        for j in range(3):
            p,q=h[i],a[j]; d=ap(p[0],q[0])-(8 if p[1]==q[0] and p[1]!=p[0] else 0)
            if d>=CLEAR: return d,i,j
            best=max(best,(d,i,j))
    return best
bad=[];hs=[0]*3;aw=[0]*3
for x in T:
    for y in T:
        if x is y: continue
        d,i,j=pick(x[2],y[2]); hs[i]+=1; aw[j]+=1
        if d<CLEAR: bad.append((x[1],y[1],round(d)))
print('pairings not clear:',len(bad),bad[:20]); print('home side wears first/second/third',hs,'visitors',aw)
print('white against yellow',round(ap(C['W_'],C['Y_'])),'white against sky',round(ap(C['W_'],C['S_'])),'red against blue',round(ap(C['R_'],C['B_'])),'navy against black',round(ap(C['N_'],C['K_'])),'needed',CLEAR)
for t in T:
    for i in range(3):
        for j in range(i): 
            if ap(t[2][i][0],t[2][j][0])<25: print('two alike:',t[0],j,i)
if len(sys.argv)>1:
    im=Image.new('RGB',(4*250,8*84),(60,130,60)); d=ImageDraw.Draw(im); ft=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',13)
    for n,t in enumerate(T):
        X,Y=n%4*250+8,n//4*84+4; d.text((X,Y),t[0],(255,255,255),ft)
        for k,(a,b,c,e) in enumerate(t[2]): x=X+k*78+14; y=Y+20; d.rectangle((x-9,y,x-2,y+16),fill=b); d.rectangle((x+28,y,x+35,y+16),fill=b); d.rectangle((x,y,x+26,y+28),fill=a); d.rectangle((x,y+29,x+26,y+42),fill=c); d.rectangle((x+3,y+43,x+9,y+54),fill=e); d.rectangle((x+17,y+43,x+23,y+54),fill=e)
    im.save(sys.argv[1])
