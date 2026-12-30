#!/usr/bin/env python3
"""TerraMote 2 small ground art -> assets/ores.png (8 stamps x 5 ores) and assets/bark.png (3 trunks).   python3 design/make_bits.py"""
import numpy as np, os
from PIL import Image
HERE=os.path.dirname(os.path.abspath(__file__)); A=os.path.join(HERE,'..','assets')
def h(s): return tuple(int(s[i:i+2],16) for i in (0,2,4))
def lit(c): return (c[0]&~7,(c[1]>>3)<<3,c[2]&~7)
def glow(c): return (c[0]&~7,((c[1]>>3)<<3)|4,c[2]&~7)          # odd green step = gives its own light
# lumps: . clear, d dark rim below, m body, l lit, s spark
LUMP=[["lsm","mmd",".d."],["ls","md"],[".ls","lmm","mmd",".d."],["sl.","lmm",".md"],["l","m"],["lsl","mmm","dmd"],["ls.","mml",".dd"]]
LAY=[[(0,0,0),(4,1,1),(1,4,2),(5,5,1)],[(1,0,1),(5,0,2),(0,4,3),(4,5,0)],[(0,1,2),(4,0,4),(4,4,5),(1,6,4)],
     [(1,1,5),(5,3,1),(0,5,1),(4,6,1)],[(3,0,0),(0,3,1),(4,4,2),(1,6,4)],[(0,0,6),(5,1,3),(2,4,0),(6,6,4)],
     [(2,1,2),(6,0,4),(0,5,6),(5,5,0)],[(0,2,3),(4,0,6),(4,5,5),(1,6,1)]]
ORE=[{'d':h('6b2c14'),'m':h('c06428'),'l':h('ec9448'),'s':h('ffd090')},      # copper
     {'d':h('54423c'),'m':h('b0947e'),'l':h('dcc8b0'),'s':h('fff4e4')},      # iron: warm pale metal, away from the grey rock
     {'d':h('7a4c0c'),'m':h('dc9c1c'),'l':h('fcd444'),'s':h('fff8b0')},      # gold
     {'d':h('2c1450'),'m':h('7440c0'),'l':h('a874f4'),'s':h('e4c8ff')},      # demonite
     None]
im=Image.new('RGBA',(64,40),(0,0,0,0)); px=im.load()
for o in range(4):
    for s in range(8):
        for (x,y,k) in LAY[s]:
            for v,row in enumerate(LUMP[k]):
                for u,ch in enumerate(row):
                    if ch!='.' and x+u<8 and y+v<8: px[s*8+x+u,o*8+y+v]=lit(ORE[o][ch])+(255,)
# hellstone: glowing cracks in the ash
r=np.random.default_rng(3)
for s in range(8):
    y=float(r.integers(1,7)); pts=[]
    for x in range(8):
        pts.append((x,int(round(np.clip(y,0,7))))); y+=r.choice([-1,-1,0,1,1])
    x=float(r.integers(2,6)); q=[(int(np.clip(round(x+k*r.choice([0,.5])),0,7)),k) for k in range(r.integers(4,8))]
    P=set(pts)|set(q)
    for (x,y) in P:
        for dx,dy in ((0,1),(1,0),(0,-1),(-1,0)):
            u,v=x+dx,y+dy
            if 0<=u<8 and 0<=v<8 and (u,v) not in P and px[s*8+u,32+v][3]==0: px[s*8+u,32+v]=lit(h('6c2018'))+(255,)
    for (x,y) in P: px[s*8+x,32+y]=glow(h('ffb038') if r.random()<.3 else h('f0641c'))+(255,)
im.save(A+'/ores.png')
# trunks: 6 px of bark lit from the left, 32 rows that repeat, then the 8 rows of root
W=[h(x) for x in ('3c2418','5a3a22','7a5230','94683e','b08450')]
D=[h(x) for x in ('2a1c34','40304c','58446a','6e5a80','8a769a')]
b=Image.new('RGBA',(24,40),(0,0,0,0)); q=b.load(); r=np.random.default_rng(8)
for t,ramp in enumerate((W,W,D)):
    base=[1,3,3,2,2,1,0,0]
    g=[int(r.integers(0,32)) for _ in range(7)]
    for y in range(40):
        yy=min(y,31)
        for u in range(1,7):
            L=[3,4,3,2,2,1][u-1]
            # long bark grooves, broken now and then, and a knot
            for k,(cu,ln) in enumerate(((2,9),(4,12),(3,7),(5,10))):
                if u==cu and (yy-g[k])%32<ln: L-=1
            if (yy-g[5])%32==0 and u in (2,3): L+=1
            q[t*8+u,y]=lit(ramp[max(0,min(4,L))])+(255,)
    if t<2:
        ky=[9,22][t]; q[t*8+4,ky]=lit(ramp[0])+(255,); q[t*8+3,ky]=lit(ramp[1])+(255,); q[t*8+4,ky-1]=lit(ramp[1])+(255,); q[t*8+4,ky+1]=lit(ramp[3])+(255,)
    for y,(l,rr) in ((37,(1,6)),(38,(0,7)),(39,(0,7))):
        q[t*8+l,y]=lit(ramp[3 if y<39 else 2])+(255,); q[t*8+rr,y]=lit(ramp[0])+(255,)
    q[t*8+3,39]=lit(ramp[1])+(255,); q[t*8+5,38]=lit(ramp[0])+(255,)
b.save(A+'/bark.png')
