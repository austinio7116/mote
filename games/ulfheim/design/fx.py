# Explosions, frame by frame: lumps of fire that burst out, cool, and turn to smoke. One picture holds tones 1..15 (1-4 smoke, 5-15 heat); the game gives them colours.
# assets/fx.png is the picture (a row for each size); src/fxart.h is made from it.
import numpy as np, sys; from PIL import Image
SIZE=[(14,8,3),(26,9,11),(44,10,5),(72,12,8)]
RAMP=[(0,0,0),(34,28,44),(54,46,62),(80,70,84),(112,100,108),(88,26,30),(134,34,28),(182,50,26),(222,76,26),(246,112,30),(255,150,44),(255,186,66),(255,214,102),(255,236,152),(255,248,206),(255,255,248)]
def blast(S,N,seed):
    r=np.random.RandomState(seed); R=S/2; M=10 if S<20 else 20 if S<30 else 34 if S<50 else 60; L=[]
    for i in range(M): a=i*2.39996+r.uniform(-.3,.3); d=(i/M)**.6; L.append((np.cos(a),np.sin(a)*.86,d*.66,r.uniform(.2,.36)*(1.05-.3*d)*(1 if S<50 else .86),r.uniform(0,.34)+d*.12,r.uniform(.7,1.2)))
    r2=r.permutation(M)
    Y,X=np.mgrid[0:S,0:S]+.5; X=X-R; Y=Y-R; out=[]
    for n in range(N):
        t=n/(N-1); im=np.zeros((S,S),int)
        if n==0:      # the first instant: white, with spikes
            a=np.arctan2(Y,X); q=np.hypot(X,Y)/R; sp=.42+.34*np.abs(np.cos(a*2.5+seed))**7; im[q<sp]=13; im[q<sp*.78]=15; out.append(im); continue
        e=1-(1-t)**2.6
        for x,y,d,k,late,rise in [L[i] for i in r2]:
            h=1-t*1.5-late; g=(.55+.75*min(1,t*3))*(1 if t<.45 else 1-((t-.45)/.55)**1.5*.95); q=k*R*g
            if q<.6: continue
            cx=x*d*R*(.35+.75*e); cy=y*d*R*(.35+.75*e)-rise*t*t*R*.26; dx=(X-cx)/q; dy=(Y-cy)/q; w=dx*dx+dy*dy; m=w<1; nz=np.sqrt(np.clip(1-w,0,1)); lit=(-dx*.45-dy*.7+nz*.55)
            v=6+h*10.5+lit*2.4 if h>0 else 2.3+lit*1.7; lo,hi=(5,15) if h>0 else (1,4); im[m]=np.clip(np.rint(v),lo,hi).astype(int)[m] if np.ndim(v) else v
        out.append(im)
    return out
F=[blast(*s) for s in SIZE]; W=max(s*n for s,n,_ in SIZE); H=sum(s for s,_,_ in SIZE); sh=np.zeros((H,W),int); y=0
for (s,n,_),f in zip(SIZE,F):
    for i,g in enumerate(f): sh[y:y+s,i*s:i*s+s]=g
    y+=s
pal=np.array(RAMP,'uint8'); Image.fromarray(np.dstack([pal[sh],(sh>0).astype('uint8')*255]),'RGBA').save('assets/fx.png')
def ramp(keys):
    k=np.array(keys,float); x=np.linspace(0,len(k)-1,11); return [tuple(int(round(np.interp(q,range(len(k)),k[:,c]))) for c in range(3)) for q in x]
P={'FIRE':RAMP[5:],'VIOLET':ramp([(52,20,96),(118,36,190),(214,70,255),(255,170,255),(255,250,255)]),'ICE':ramp([(30,70,130),(60,150,220),(130,220,255),(214,246,255),(255,255,255)]),'BLUE':ramp([(24,40,130),(50,110,240),(110,200,255),(210,244,255),(255,255,255)]),'RUBY':ramp([(80,10,30),(170,16,40),(255,50,50),(255,150,120),(255,246,230)])}
SMK={'FIRE':RAMP[1:5],'VIOLET':[(40,30,70),(60,46,98),(86,70,128),(116,98,156)],'ICE':[(96,130,176),(130,168,206),(170,204,230),(214,236,248)],'BLUE':[(34,44,84),(50,66,112),(74,96,146),(108,134,180)],'RUBY':[(38,26,42),(58,40,56),(84,60,74),(116,88,98)]}
c=lambda q:'0x%04x'%((q[0]>>3)<<11|(q[1]>>2)<<5|q[2]>>3)
o='/* made by design/fx.py from the same frames as assets/fx.png */\nenum { '+', '.join('P_X_'+k for k in P)+', NFXPAL };\nstatic const uint16_t FX_PAL[NFXPAL][16] = {\n'+''.join('    { 0, '+', '.join(c(q) for q in SMK[k]+list(P[k]))+' },\n' for k in P)+'};\n'
b=[]; at=[]
for f in F:
    at.append(len(b))
    for g in f: v=g.ravel(); b+=[int(v[i]|v[i+1]<<4) for i in range(0,len(v),2)]
o+='static const struct { uint8_t size, n; uint32_t at; } FX_SET[4] = { '+', '.join('{ %d, %d, %d }'%(s,n,a) for (s,n,_),a in zip(SIZE,at))+' };\nstatic const uint8_t FX_PX[%d] = {'%len(b)+','.join(map(str,b))+'};\n'; open('src/fxart.h','w').write(o); print(len(b))
