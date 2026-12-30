"""Hand drawn pixel grids. A row is 'y x chars'. 'a>b x dx chars' repeats a plain run before it is worked over by hand.
'layer' starts a new layer; 'mir ab cd' lays the current layer's reflection across the weapon's axis, tone a becoming b."""
from PIL import Image, ImageDraw
import os
H=os.path.dirname(os.path.abspath(__file__)); M='/home/maustin/thumby-color/mote/games/'
def pal(s):
    d={}
    for t in s.split():
        k,v=t.split('='); d[k]=tuple(int(v[i:i+2],16) for i in (0,2,4))
    return d
def draw(p,rows,w=32,h=32,shift=(0,0)):
    P=pal(p); g={}; lay={}
    for ln in rows.strip('\n').split('\n'):
        ln=ln.split('#')[0].strip()
        if not ln: continue
        t=ln.split()
        if t[0]=='layer': lay={}; continue
        if t[0] in ('mir','mirs'):   # mirs: about the sword axis x+y=30
            q=w-1 if t[0]=='mir' else w-2
            m=dict((a[0],a[1]) for a in t[1:]); 
            for (x,y),c in list(lay.items()):
                if c!='.' and x+y<=q: g[(q-y,q-x)]=m.get(c,c)
            continue
        if t[0] in ('move','moves'):  # as mir/mirs, but the layer itself goes away: for a head on the lower right only (use it first)
            q=w-1 if t[0]=='move' else w-2; m=dict((a[0],a[1]) for a in t[1:]); it=list(lay.items())
            for k,c in it: g.pop(k,None)
            for (x,y),c in it: g[(q-y,q-x)]=m.get(c,c)
            continue
        if t[0]=='mirh':              # upside down: y becomes t[1]-y (level bows)
            c0=int(t[1]); m=dict((a[0],a[1]) for a in t[2:])
            for (x,y),c in list(lay.items()): g[(x,c0-y)]=m.get(c,c)
            continue
        if t[0]=='flip':              # left and right: x becomes t[1]-x
            c0=int(t[1]); m=dict((a[0],a[1]) for a in t[2:])
            for (x,y),c in list(lay.items()): g[(c0-x,y)]=m.get(c,c)
            continue
        if t[0]=='mirv':              # about the upright line x = t[1]
            c0=int(t[1]); m=dict((a[0],a[1]) for a in t[2:])
            for (x,y),c in list(lay.items()):
                if x<c0: g[(2*c0-x,y)]=m.get(c,c)
            continue
        if '>' in t[0]:
            a,b=map(int,t[0].split('>')); x=int(t[1]); dx=int(t[2]); s=t[3]
            its=[(y,x+(y-a)*dx,s) for y in range(a,b+1)]
        else: its=[(int(t[0]),int(t[1]),' '.join(t[2:]))]
        for y,x,s in its:
            for i,c in enumerate(s):
                if c==' ': continue
                if c=='.': g.pop((x+i,y),None); lay.pop((x+i,y),None); continue
                
                if c not in P: print('no colour',repr(c),'in',ln,'|',p[:40]); continue
                g[(x+i,y)]=c; lay[(x+i,y)]=c
    im=Image.new('RGBA',(w,h),(0,0,0,0)); sx,sy=shift
    for (x,y),c in g.items():
        x+=sx; y+=sy
        if 0<=x<w and 0<=y<h: im.putpixel((x,y),P[c]+(255,))
        else: print('outside',x,y,c,p[:30])
    return im
def orig(i):
    im=Image.open(M+'terramote/art_sources/weapons_big_tools.png').convert('RGBA')
    return im.crop(((i%12)*32,(i//12)*32,(i%12)*32+32,(i//12)*32+32))
def big(im,s,bg): 
    o=Image.new('RGB',(im.width*s,im.height*s),bg); c=im.resize((im.width*s,im.height*s),0); o.paste(c,(0,0),c); return o
