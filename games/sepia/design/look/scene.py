# New sea bed, rocks, water light and things. Everything tiles; everything is lit from the top left.
import numpy as np, math
from PIL import Image
TAU=2*math.pi
def hx(s): return np.array([[int(c[i:i+2],16) for i in (0,2,4)] for c in s.split()],float)
def tn(n,f,seed,fy=None):                      # smooth noise that tiles
    r=np.random.RandomState(seed); fy=fy or f; g=r.rand(fy,f); y=np.arange(n)*fy/n; x=np.arange(n)*f/n; a=y.astype(int); b=x.astype(int); u=y-a; v=x-b; u=(u*u*(3-2*u))[:,None]; v=(v*v*(3-2*v))[None]
    A,B=(a+1)%fy,(b+1)%f; return (g[a][:,b]*(1-v)+g[a][:,B]*v)*(1-u)+(g[A][:,b]*(1-v)+g[A][:,B]*v)*u
def lit(h,k=1.):                                # light on a height map
    dx=(np.roll(h,-1,1)-np.roll(h,1,1))*k; dy=(np.roll(h,-1,0)-np.roll(h,1,0))*k; n=np.sqrt(dx*dx+dy*dy+1); return (dx*.48+dy*.62+.62)/n
def ramp(v,c): i=np.clip(np.floor(v*len(c)),0,len(c)-1).astype(int); return c[i]
G=112
yy,xx=np.mgrid[0:G,0:G]
def cells(n,k,seed,relax=6,stretch=1.):
    r=np.random.RandomState(seed); P=r.rand(k,2)*n
    def near(P):
        d=np.stack([np.hypot(((xx-p[0]+n/2)%n-n/2),((yy-p[1]+n/2)%n-n/2)*stretch) for p in P]); return d
    for _ in range(relax):
        o=near(P).argmin(0)
        for i in range(k):
            m=o==i
            if m.any(): P[i]=[(p0+((c[m]-p0+n/2)%n-n/2).mean())%n for p0,c in ((P[i][0],xx),(P[i][1],yy))]
    d=near(P); s=np.sort(d,0); return P,d.argmin(0),s[0],s[1]
def sand():
    w=tn(G,4,1)*22+tn(G,7,2)*9; ph=(yy+w)*TAU/11.2; rp=np.sin(ph)+.35*np.sin(2*ph+.6)
    h=rp*.8*(.15+1.1*tn(G,5,3)); v=.5+.36*(lit(h,1.0)-.62)*1.5+(tn(G,6,4)-.5)*.22; v+=(np.random.RandomState(5).rand(G,G)-.5)*.07
    c=ramp(v,hx('c08e50 d4a462 e4bc7c f0d096 f8e0ae fff0c8')); r=np.random.RandomState(6)
    for i in range(70): x,y=r.randint(G,size=2); c[y,x]=[(255,250,226),(176,128,76),(232,140,110)][i%3]
    for i in range(7): x,y=r.randint(G,size=2); c[y,x]=c[y,(x+1)%G]=(255,244,224); c[(y+1)%G,x]=(236,190,160); c[(y+1)%G,(x+1)%G]=(168,116,80)     # little shells
    return c
def pale():
    w=tn(G,4,11)*10; ph=(yy*.8+xx+w)*TAU/11.2; ph=(yy+xx+w+3*np.sin(yy*TAU/56))*TAU/14; h=np.sin(ph)*.7*(.5+.6*tn(G,5,13)); v=.6+.4*(lit(h,1.)-.62)*1.5+(tn(G,6,14)-.5)*.2
    c=ramp(v,hx('b8b4dc ccc8ea dedcf4 eeecfa faf8ff ffffff')); r=np.random.RandomState(6)
    for i in range(50): x,y=r.randint(G,size=2); c[y,x]=[(255,255,255),(166,160,214)][i%2]
    return c
def coral():                                    # round heads crowded together: rosettes, brains and polyps, never paving
    c=np.zeros((G,G,3)); c[:]=(74,16,48); c[tn(G,20,24)>.55]=(94,22,56); r=np.random.RandomState(22); P=[]
    for R in (5.6,4.9,4.2,3.5,2.9,2.3,1.8):
        for _ in range(900):
            x,y=r.rand(2)*G
            if all(math.hypot((x-q[0]+G/2)%G-G/2,(y-q[1]+G/2)%G-G/2)>(R+q[2])*.90 for q in P): P.append((x,y,R))
    P.sort(key=lambda q:q[1]); pal=[hx('6c1438 a42448 d43c58 f4646c ff9088 ffc4b0'),hx('741848 ac2464 dc4080 f86c9c ff9cbc ffd0dc'),hx('74202c b03c30 e06038 f88c4c ffb870 ffe0a8')]
    for i,(x,y,R) in enumerate(P):
        dx=(xx-x+G/2)%G-G/2; dy=(yy-y+G/2)%G-G/2; an=np.arctan2(dy,dx); d=np.hypot(dx,dy)/(R*(1+.07*np.sin(an*(5+i%3)+i))); m=d<1; sh=(np.hypot(dx-1,dy-1.6)<R+.3)&~m; c[sh]=c[sh]*.55
        k=np.sqrt(np.clip(1-d*d,0,1)); v=(dx/R*-.48+dy/R*-.62)*.42+k*.40+.24
        if R>3.3: v=v+[np.sin(an*8)*.13*(d>.25)-.22*(d<.22),np.sin(d*R*2.1+1.6*np.sin(an*3+i))*.13,-.2*(((xx+2*yy)%4==0)&((yy+i)%2==0))][i%3]
        else: v=v-.25*(d<.3)
        c[m]=ramp(v,pal[(i*7+i//3)%3])[m]
    return c
def slate():
    P,o,a,b=cells(G,88,31,stretch=1.25); r=np.random.RandomState(32); e=np.clip((b-a)/4.6,0,1); h=np.sqrt(np.clip(1-(1-e)**2,0,1))*2.8+tn(G,14,33)*1.2; tone=r.uniform(-.09,.11,88)[o]
    v=lit(h,.6)*.95-.03+tone-(e<.14)*.45; c=ramp(v,hx('1e2448 343e6c 4a5888 6276a6 84a0c6 b4d0e4')); c[e<.12]=(22,22,56)
    al=tn(G,9,35)+.2*tn(G,28,36); m=(al>.86)&(e>.2); c[m]=c[m]*.55+np.array((40,120,110))*.45; return c
def weedbed():                                  # the ground between the blades, and what the skin wears
    c=np.zeros((G,G,3)); c[:]=(12,58,56); c[tn(G,16,41)>.55]=(16,70,62); r=np.random.RandomState(42); pal=hx('0e4c44 14684c 208848 3cac4c 80d058 d0f080')
    B=[(r.randint(G),r.randint(G),r.randint(5,10),r.uniform(-1.6,1.6),r.rand()) for _ in range(900)]; B.sort(key=lambda b:b[1])
    for x,y,l,q,t in B:
        for k in range(l):
            u=k/(l-1); i=min(5,int(u*3.6+t*2.1)); c[(y-k)%G,int(round(x+q*u*u))%G]=pal[i]
    return c
def rock():                                     # the reef top: soft folds of old stone, dark, with a little life in it
    n=tn(G,4,52); h=(1-np.abs(tn(G,7,53)*2-1))*6*(.5+n)+(1-np.abs(tn(G,14,54)*2-1))*2.6+tn(G,28,55)*1.2; v=lit(h,.45)*.72+n*.22-.06
    c=ramp(v,hx('15132f 1c1a40 252350 2f2d62 3c3a76 4c4a8c')); m=(tn(G,12,56)>.80)&(v>.35); c[m]=c[m]*.7+np.array((44,104,120))*.3
    r=np.random.RandomState(57)
    for i in range(46): x,y=r.randint(G,size=2); c[y,x]=[(92,80,150),(60,120,140),(120,80,140)][i%3]
    return c
def cliff():
    s=tn(G,28,61,7)*.6+tn(G,56,62,14)*.4; return ramp(s*.9,hx('0e0c28 17143a 221d4c 302860'))
# sunlight through moving water: rays bent by the waves and gathered where they fall
def caustics(n=96,F=24):
    r=np.random.RandomState(9); W=[]
    for i in range(16):
        k=r.uniform(2.6,8.4); q=r.uniform(0,TAU); kx,ky=round(k*math.cos(q)),round(k*math.sin(q))
        if kx==ky==0: kx=2
        W.append((kx,ky,r.choice([1,1,2,-1]),r.uniform(0,TAU),1/math.hypot(kx,ky)**1.35))
    q=3; m=n*q; y,x=np.mgrid[0:m,0:m]/q; out=[]
    for f in range(F):
        gx=gy=0
        for kx,ky,w,p,a in W: s=np.cos((kx*x+ky*y)*TAU/n+w*f/F*TAU+p)*a; gx=gx+s*kx; gy=gy+s*ky
        dx,dy=gx*2.5,gy*2.5; X=((x+dx)*1).ravel()%n; Y=((y+dy)*1).ravel()%n; xi,yi=np.floor(X).astype(int),np.floor(Y).astype(int); u,v=X-xi,Y-yi; H=np.zeros(n*n)
        for a,b,w in((0,0,(1-u)*(1-v)),(1,0,u*(1-v)),(0,1,(1-u)*v),(1,1,u*v)): np.add.at(H,((yi+b)%n)*n+(xi+a)%n,w)
        out.append(H.reshape(n,n)/(q*q))
    o=np.array(out); return np.clip(((o-1.0)/2.6),0,1)**.8*15
if __name__=='__main__':
    import sys,pickle; D=dict(sand=sand(),weed=weedbed(),coral=coral(),slate=slate(),rock=rock(),pale=pale(),cliff=cliff(),ca=caustics()); pickle.dump(D,open(sys.argv[1]+'/scene.pkl','wb'))
    o=Image.new('RGB',(G*4*3,G*2*3)); 
    for i,k in enumerate(('sand','weed','coral','slate','rock','pale','cliff')): o.paste(Image.fromarray(np.clip(D[k],0,255).astype(np.uint8)).resize((G*3,G*3),0),(i%4*G*3,i//4*G*3))
    c=Image.fromarray(np.uint8(D['ca'][0]*17)).resize((G*3,G*3),0).convert('RGB'); o.paste(c,(3*G*3,G*3)); o.save(sys.argv[1]+'/scene.png'); print(D['ca'].mean(),(D['ca']>3).mean())
