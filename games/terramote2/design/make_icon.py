#!/usr/bin/env python3
"""TerraMote 2 launcher icon -> icon.png, 60x60.   python3 design/make_icon.py
One picture: the explorer swinging a pick on a turf-topped cliff, a chest and
gold in the ground below. SHOW=1..3 picks another of the three candidates."""
import os,sys,math
import numpy as np
from PIL import Image
H=os.path.dirname(os.path.abspath(__file__)); A=os.path.join(H,'..','assets')
P=lambda f:Image.open(os.path.join(A,f)).convert('RGBA')
land=np.array(P('land.png')).astype(float)
sys.path.insert(0,H); from make_weapons import strip as WB
def big(im,box,s): return im.crop(box).resize(((box[2]-box[0])*s,(box[3]-box[1])*s),0)
def sky(top,low):
    o=np.zeros((60,60,4)); o[...,3]=255
    for y in range(60): o[y,:,:3]=np.array(top)+(np.array(low)-np.array(top))*min(1,y/40)
    return Image.fromarray(o.astype(np.uint8))
def turf(c,prof,mat=0,seed=0):
    a=np.array(c).astype(float); GR=[(200,240,120),(120,204,72),(64,156,64),(40,112,56)]
    for x in range(60):
        t=prof(x); d=[4,5,5,3,3,4,6,5,3,4,5,4][x%12]
        for k in range([0,2,1,0,3,1,0,2,0,1,2,0][x%12]):
            if 0<=t-1-k<60: a[t-1-k,x,:3]=GR[0]
        for y in range(max(0,t),60):
            v=y-t; col=np.array(GR[min(3,v)]) if v<d else land[mat*64+(y+seed)%64,(x+seed)%64,:3]*1.12
            if v>=d and prof(max(0,x-1))>y: col=col*1.35
            if v>=d and prof(min(59,x+1))>y: col=col*.6
            a[y,x,:3]=np.clip(col,0,255)
    return Image.fromarray(a.astype(np.uint8))
def man(cell,s,hair=0):
    b=big(P('player.png'),(cell*12,0,cell*12+12,16),s); dy=[0,1,0,1,0,0,1,1,1][cell]
    h=big(P('hair.png'),(hair*12,0,hair*12+12,10),s); o=Image.new('RGBA',b.size,(0,0,0,0)); o.alpha_composite(b); o.alpha_composite(h,(0,0)) if dy==0 else o.paste(Image.alpha_composite(o.crop((0,dy*s,12*s,min(16*s,(10+dy)*s))),h.crop((0,0,12*s,min(16*s,(10+dy)*s)-dy*s))),(0,dy*s)); return o
def nug(c,ore,x,y,s=2,st=0):
    o=big(P('ores.png'),(st*8,ore*8,st*8+8,ore*8+8),s); c.alpha_composite(o,(x,y))
def icon(k):
    if k==1:
        c=sky((56,128,224),(176,222,248)); a=np.array(c)
        for x in range(60):                                       # one snowy mountain
            t=int(27+abs(x-44)*.75+(x*7%5)*.5)
            for y in range(t,60): a[y,x,:3]=(236,244,252) if y<34+(x%4) else ((132,172,206) if x<44+(y-16)*.2 else (100,140,184))
        c=Image.fromarray(a); c=turf(c,lambda x:42 if x<41 else 48)
        pick=WB.crop((13*32,0,14*32,32)).resize((40,40),0) if 0 else big(WB,(12*32,0,13*32,32),1)
        c.alpha_composite(man(6,2),(9,11))
        c.alpha_composite(big(WB,(14*32,0,15*32,32),1),(27,2))
        nug(c,2,38,50,1,0); nug(c,2,10,50,1,3); return c
    if k==2:
        c=sky((56,128,224),(176,222,248)); c=turf(c,lambda x:44)
        t=P('canopy.png').crop((0,0,40,28)); 
        for y in range(24,45):
            for x in range(27,34): c.putpixel((x,y),((148,104,62,255) if x<30 else (122,82,48,255) if x<32 else (90,58,34,255)))
        c.alpha_composite(t.resize((60,42),0),(0,-8)); return c
    c=Image.new('RGBA',(60,60)); a=np.array(c).astype(float); a[...,3]=255
    for y in range(60):
        for x in range(60):
            d=math.hypot(x-17,y-20)/46; L=max(.14,1.25-d*1.15); w=land[64+(y+9)%64,(x+5)%64,:3]*.5
            a[y,x,:3]=np.clip(w*L*np.array([1.25,1,.72]),0,255)
    c=Image.fromarray(a.astype(np.uint8)); f=np.array(c).astype(float)
    for y in range(60):
        for x in range(60):
            t=47+(1 if x%7<3 else 0)
            if y>=t or x>=50+(y%5==0):
                d=math.hypot(x-17,y-20)/46; L=max(.2,1.4-d*1.0); v=land[64+(y)%64,x%64,:3]*L*np.array([1.2,1,.78])*(1.45 if y==t else 1); f[y,x,:3]=np.clip(v,0,255)
    c=Image.fromarray(f.astype(np.uint8)); c.alpha_composite(man(2,2),(20,15)); c.alpha_composite(big(P('items.png'),(51,16,61,32),2),(0,8)); nug(c,2,36,46,2,0); return c
o=icon(int(os.environ.get('SHOW','1'))); o.convert('RGB').save(os.path.join(H,'..','icon.png'))
if os.environ.get('PREVIEW'):
    s=Image.new('RGB',(3*250,240)); [s.paste(icon(k).convert('RGB').resize((240,240),0),((k-1)*250,0)) for k in (1,2,3)]; s.save(os.environ['PREVIEW'])
