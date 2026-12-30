#!/usr/bin/env python3
"""TerraMote 2: title lettering, hearts and small signs, launcher icon.   python3 design/make_ui.py
The title picture is made by design/title/make_title.py."""
import os,math
import numpy as np
from PIL import Image
H=os.path.dirname(os.path.abspath(__file__)); G=os.path.join(H,'..'); A=os.path.join(G,'assets')
def hx(s): return np.array([int(s[i:i+2],16) for i in (0,2,4)],float)
LAND=np.array(Image.open(A+'/land.png').convert('RGB')).astype(float)
F={'T':'#####|#####|.##..|.##..|.##..|.##..','E':'#####|##...|####.|##...|##...|#####','R':'####.|##.##|##.##|####.|##.##|##.##','A':'.###.|##.##|##.##|#####|##.##|##.##',
   'M':'#...#|##.##|#####|#.#.#|#...#|#...#','O':'.###.|##.##|##.##|##.##|##.##|.###.','2':'####.|...##|..##.|.##..|##...|#####'}
F['D']='####.|##.##|##.##|##.##|##.##|####.'; F['N']='##..#|###.#|#####|#.###|#..##|#...#'; F['S']='.####|##...|####.|.####|...##|####.'
F['T']='#####|#####|..#..|..#..|..#..|..#..'
F['M']='##.##|#####|#####|#.#.#|#...#|#...#'
def mask(word,ux,uy,gap,wide=None):
    cols=[]
    for ch in word:
        g=F[ch].split('|'); m=np.array([[c=='#' for c in r] for r in g]); m=np.kron(m,np.ones((uy,ux),bool)); cols+=[m,np.zeros((m.shape[0],gap),bool)]
    return np.concatenate(cols[:-1],1)
def edges(m):
    p=np.pad(m,1); return p[:-2,1:-1],p[2:,1:-1],p[1:-1,:-2],p[1:-1,2:]    # up down left right
def carve(m,seed):
    """worn corners, like the ground in the game"""
    m=m.copy(); u,d,l,r=edges(m); c=m&((~u&~l)|(~u&~r)|(~d&~l)|(~d&~r)); m[c]=False; return m
def letters(word,ux,uy,gap,mat,seed,grass=True,gold=False):
    m=carve(mask(word,ux,uy,gap),seed); h,w=m.shape; P=5; o=np.zeros((h+P+4,w+4,4)); rg=np.random.default_rng(seed)
    u,d,l,r=edges(m); tex=np.tile(LAND[mat*64:mat*64+64],(2,4,1))
    dep=np.full(m.shape,99)
    for x in range(w):
        k=99
        for y in range(h):
            if not m[y,x]: k=99; continue
            k=0 if k==99 else k+1; dep[y,x]=k
    GR=[hx('c8f078'),hx('78cc48'),hx('409c40'),hx('287038')]
    GO=[hx('fff8c0'),hx('fcd850'),hx('e8a828'),hx('b87418')]
    for y in range(h):
        for x in range(w):
            if not m[y,x]: continue
            if gold:
                t=y/h; c=GO[min(3,int(t*3.2+rg.random()*.3))]*(1.0)
                if not u[y,x]: c=hx('fffce0')
                if not l[y,x]: c=c*1.08
                if not r[y,x] or not d[y,x]: c=hx('8c5010')
            else:
                c=tex[(y+7)%64,(x*1+3)%64]*1.18+8
                if not l[y,x]: c=c*1.3+12
                if not r[y,x]: c=c*.62
                if not d[y,x]: c=c*.55
                elif y+1<h and m[y+1,x] and not d[y+1,x]: c=c*.8
                if not u[y,x] and not grass: c=c*1.5+20
                if grass and dep[y,x]<h:
                    gd=[3,4,3,2,3,3,5,4,2,3,4,3][x%12]
                    if y<uy*2+1 and dep[y,x]<gd: c=GR[min(3,dep[y,x])]
            o[y+P,x+1,:3]=np.clip(c,0,255); o[y+P,x+1,3]=255
    if grass:   # blades on the top edge
        for x in range(w):
            if m[0,x] or m[1,x]:
                y0=0 if m[0,x] else 1; b=[0,1,2,0,1,0,3,1,0,0,2,1,0,1,0,0,2,0][(x*7+seed)%18]
                for k in range(b): o[P+y0-1-k,x+1,:3]=GR[0 if k==b-1 else 1]; o[P+y0-1-k,x+1,3]=255
    # a soft dark rim and a drop below, so it reads on sky and leaves alike
    a=o[...,3]>0; H_,W_=a.shape; p=np.pad(a,2)
    rim=np.zeros_like(a)
    for dy,dx in ((0,1),(0,-1),(1,0),(-1,0),(1,1),(1,-1),(2,0),(2,1)): rim|=p[2-dy:H_+2-dy,2-dx:W_+2-dx]
    rim&=~a; o[rim,:3]=hx('28203c') if not gold else hx('3c2028'); o[rim,3]=255
    return o
def paste(c,o,x,y):
    h,w=o.shape[:2]; s=c[y:y+h,x:x+w]; a=o[:s.shape[0],:s.shape[1],3]>0; s[a]=o[:s.shape[0],:s.shape[1]][a]
def logo(k):
    """0: DEMONSTEAD in the first game's lettering, until one of the new ones is chosen"""
    c=np.zeros((58,128,4))
    a=letters('DEMON',4,4,2,1,3,False); b=letters('STEAD',4,3,2,0,5,True)
    paste(c,a,(128-a.shape[1])//2,0); paste(c,b,(128-b.shape[1])//2,29); return c
def logo_old(k):
    c=np.zeros((58,128,4))
    if k==1:      # two rows of turf-topped earth, a gold 2
        a=letters('TERRA',4,4,2,0,3); b=letters('MOTE',4,3,2,1,5,grass=True); two=letters('2',4,4,0,0,2,False,True)
        paste(c,b,8,28); paste(c,two,100,26); paste(c,a,(128-a.shape[1])//2,0)
    if k==2:      # one row, small, with the 2 hanging below
        a=letters('TERRA',2,4,2,0,3); b=letters('MOTE',2,4,2,1,5); 
        paste(c,a,2,6); paste(c,b,2+a.shape[1]-2,6); two=letters('2',4,4,0,0,2,False,True); paste(c,two,54,29)
    if k==3:      # cut stone over earth
        a=letters('TERRA',4,4,2,1,3,False); b=letters('MOTE',4,3,2,0,5,True); two=letters('2',4,4,0,0,2,False,True)
        paste(c,b,8,28); paste(c,two,100,26); paste(c,a,(128-a.shape[1])//2,0)
    return c
def q565(a):
    o=np.clip(np.round(a),0,255).astype(np.uint8); o[...,0]&=0xF8; o[...,1]&=0xF8; o[...,2]&=0xF8; o[o[...,3]<128]=0; return Image.fromarray(o)
def pal(im,n):
    al=im.getchannel('A'); r=im.convert('RGB').quantize(n,method=Image.Quantize.MEDIANCUT,dither=0).convert('RGBA'); r.putalpha(al); a=np.array(r); a[a[...,3]<128]=0; a[...,:3]&=0xF8; return Image.fromarray(a)
if __name__=='__main__':
    pass
    if os.environ.get('PREVIEW'):
        o=Image.new('RGBA',(3*128*3+20,58*3),(96,168,236,255))
        for k in (1,2,3): o.alpha_composite(q565(logo(k)).resize((384,174),0),((k-1)*394,0))
        o.convert('RGB').save(os.environ['PREVIEW'])
    # hearts, breath, arrows: 12 px cells, same order as before (0-2 heart full half empty, 5 brackets, 6 bubble, 7 8 arrows)
    im=Image.new('RGBA',(108,12),(0,0,0,0)); P={'a':'5c1428','b':'a81c34','c':'e03444','d':'f86860','e':'ffc8b8','x':'3c2c44','y':'584460','w':'fff4d0','s':'7cc0f0','t':'c8ecff','u':'3c78c0','n':'98683c','m':'70462a','i':'e4ecf4','j':'9ca4b2','f':'fc9028','g':'fce060','v':'f4f0dc'}
    def g(k,rows):
        for y,l in enumerate(rows.strip('\n').split('\n')):
            for x,ch in enumerate(l):
                if ch!='.': im.putpixel((k*12+x,y),tuple(int(v)&0xF8 for v in hx(P[ch]))+(255,))
    g(0,'''
.aaa..aaa...
adeca.dcca..
aeddccccba..
addcccccba..
adccccccba..
.accccbba...
..accbba....
...abba.....
....aa......'''.replace('adeca.dcca','adecaadcca'))
    g(1,'''
.aaa..aaa...
adecaayyxa..
aeddcyyyxa..
addccyyyxa..
adcccyyyxa..
.accbyyxa...
..acbyxa....
...abxa.....
....aa......''')
    g(2,'''
.aaa..aaa...
ayyxaayyxa..
ayyyyyyyxa..
ayyyyyyyxa..
ayyyyyyyxa..
.ayyyyxxa...
..ayyxxa....
...axxa.....
....aa......''')
    g(6,'''
............
..uuuu......
.uwtssu.....
utwssssu....
utsssssu....
usssssuu....
usssstsu....
.ussssu.....
..uuuu......''')
    g(7,'''
............
............
............
............
v..........i
vvnnnnnnnnii
v..mmmmmmmmj
............'''.replace('v..........i','vv........i.').replace('vvnnnnnnnnii','.vnnnnnnnnii').replace('v..mmmmmmmmj','vv........j.'))
    g(8,'''
............
............
............
.........f..
ff.......fg.
.fnnnnnnnfgg
ff.......fg.
.........f..''')
    im.save(A+'/ui.png')
