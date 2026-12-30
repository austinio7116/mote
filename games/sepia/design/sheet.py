#!/usr/bin/env python3
"""draws layouts as plain coloured boards to compare them quickly: sheet.py OUT.png file..."""
import sys
from PIL import Image, ImageDraw
C={'.':(222,196,140),'w':(60,140,70),'c':(214,96,110),'r':(140,140,150),'#':(34,30,60),'~':(10,14,40),'D':(20,20,20),'_':(246,246,240),'^':(90,170,220),'>':(90,170,220),'v':(90,170,220),'<':(90,170,220),'b':(120,190,90),'B':(240,150,200)}
A={'^':(0,-1),'>':(1,0),'v':(0,1),'<':(-1,0),'u':(0,-1),'r':(1,0),'d':(0,1),'l':(-1,0),'N':(0,-1),'E':(1,0),'S':(0,1),'W':(-1,0),'n':(0,-1),'e':(1,0),'s':(0,1),'w':(-1,0)}
S=20; F=sys.argv[2:]; W=min(7,len(F)); o=Image.new('RGB',(W*(9*S+10),((len(F)+W-1)//W)*(8*S+24)),(255,255,255)); d=ImageDraw.Draw(o)
for n,f in enumerate(F):
    R=[r for r in open(f).read().split('\n') if len(r)==20 and r[9:11]=='  '][-8:]; X=n%W*(9*S+10); Y=n//W*(8*S+24)+14; t=open(f).read().split('\n')[0].split(); d.text((X,Y-13),f.split('/')[-1][:-4]+' '+' '.join(t[1:3])[:14]+' '+' '.join(t[t.index('way'):][:4]),fill=(0,0,0))
    for y in range(8):
        for x in range(9):
            a,b=R[y][x],R[y][11+x]; q=(X+x*S,Y+y*S); m=(q[0]+S//2,q[1]+S//2); d.rectangle((*q,q[0]+S-1,q[1]+S-1),fill=C[a])
            if a in '^>v<': u=A[a]; d.line((m[0]-u[0]*6,m[1]-u[1]*6,m[0]+u[0]*6,m[1]+u[1]*6),fill=(255,255,255),width=2)
            if b=='D' or a=='D': d.ellipse((q[0]+3,q[1]+3,q[0]+16,q[1]+16),fill=(0,0,0),outline=(255,255,255))
            elif b=='@': d.ellipse((q[0]+3,q[1]+3,q[0]+16,q[1]+16),fill=(255,140,0),outline=(0,0,0))
            elif b=='*': d.ellipse((q[0]+6,q[1]+6,q[0]+13,q[1]+13),fill=(255,255,255),outline=(0,0,0))
            elif b=='o': d.ellipse((q[0]+2,q[1]+2,q[0]+17,q[1]+17),fill=(110,90,80),outline=(0,0,0))
            elif b in '/`': d.line((q[0]+3,q[1]+(16 if b=='/' else 3),q[0]+16,q[1]+(3 if b=='/' else 16)),fill=(255,0,255),width=4)
            elif b=='i': d.ellipse((q[0]+4,q[1]+4,q[0]+15,q[1]+15),fill=(60,20,90))
            elif b=='m': d.rectangle((q[0]+4,q[1]+4,q[0]+15,q[1]+15),fill=(150,60,200),outline=(0,0,0))
            elif b in A: k=(255,220,0) if b in '^>v<' else (240,60,30) if b in 'urdl' else (60,220,255) if b in 'NESW' else (255,255,160); u=A[b]; d.ellipse((q[0]+4,q[1]+4,q[0]+15,q[1]+15),fill=k,outline=(0,0,0)); d.line((*m,m[0]+u[0]*9,m[1]+u[1]*9),fill=(0,0,0),width=3)
o.save(sys.argv[1])
