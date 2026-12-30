"""The launcher icon, 60x60: the joker across the table lays down a rare card. No lettering.   python3 -B assets/make_icon.py -> icon.png"""
import sys,os,math
D=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[D,D+'/styles']
from kit import *
HUE=[(255,84,112),(255,104,84),(255,136,64),(255,170,56),(255,206,66),(242,232,84),(204,238,92),(156,232,104),(108,226,126),(76,220,162),(62,218,200),(64,210,232),(74,190,250),(88,166,255),(104,142,255),(126,122,255),(152,108,252),(180,100,250),(206,98,246),(230,98,236),(248,98,214),(255,96,186),(255,92,160),(255,88,134)]
def cv(bg,w=128,ht=128): return Card(bg,w=w,ht=ht)
def mix(a,b,k): return tuple(int(a[i]+(b[i]-a[i])*k/32) for i in range(3))+(255,)
def foil(im,o=0,k=14,band=None,skip=(),dark=None,box=None,edge=0,at=9):
    """the game's rainbow in broad steps; band: where the bright light stands; skip: colours that stay"""
    p=im.load(); w,ht=im.size; sk=[h(c) for c in skip]
    for y in range(ht):
        for x in range(w):
            if p[x,y][3]==0 or (box and not(box[0]<=x<box[2] and box[1]<=y<box[3])): continue
            c=p[x,y]; e=edge and min(x,y,w-1-x,ht-1-y)<edge
            if c in sk and not e: continue
            q=28 if e else (dark if dark is not None and sum(c[:3])<240 else k)
            c=mix(c,HUE[((x*2+y+o)//at*3)%24],q)
            if band is not None and 0<=x+y//2-band<6: c=mix(c,(255,255,255),12 if x+y//2-band in(0,5) else 24)
            p[x,y]=c
    return im
def put(c,im,x,y): c.im.paste(im,(x,y),im)
def glint(c,x,y,r=3,k='ffffff'):
    for i in range(-r,r+1): c.px(x+i,y,k); c.px(x,y+i,k)
    for a in(-1,1):
        for b in(-1,1): c.px(x+a,y+b,k) if r>3 else 0
def outline(im,col,n=1):
    for _ in range(n):
        q=im.copy(); p=q.load(); s=im.load(); w,ht=im.size
        for y in range(ht):
            for x in range(w):
                if s[x,y][3]==0 and any(0<=x+a<w and 0<=y+b<ht and s[x+a,y+b][3] for a,b in((1,0),(-1,0),(0,1),(0,-1))): p[x,y]=h(col)
        im=q
    return im
def layer(w=128,ht=128):
    c=Card('000000',w=w,ht=ht); c.im.paste((0,0,0,0),(0,0,w,ht)); return c
def icon():       # the joker across the table, with one lit card
    c=cv('1c1230',60,60)
    for y in range(0,60,6):
        c.R('120a22',0,y,60,1); [c.R('120a22',x,y,1,6) for x in range((y//6%2)*6,60,12)]
    N='0a0614'; l=layer(60,60); l.P(N,(30,5),(37,8),(46,4),(54,10),(57,20),(53,21),(49,15),(43,15),(41,22),(41,34),(50,40),(59,50),(59,59),(0,59),(0,50),(9,40),(18,34),(18,22),(16,15),(10,15),(6,21),(2,20),(5,10),(13,4),(22,8))
    p=l.im.copy().load()
    for y in range(1,50):
        for x in range(60):
            if p[x,y][3] and not p[x,y-1][3]: l.px(x,y,'ff3c9c' if x<30 else '28b8f0')
            if p[x,y][3] and y>4 and ((x>0 and x<30 and not p[x-1,y][3]) or (x<59 and x>=30 and not p[x+1,y][3])): l.px(x,y,'ff3c9c' if x<30 else '28b8f0')
    put(c,l.im,0,0); c.E('ffc83c',4,23,3); c.E('ffc83c',55,23,3); W_='e4d4f0'; D='8a6cb4'
    c.P(W_,(18,19),(41,19),(40,30),(36,38),(30,43),(29,43),(23,38),(19,30)); c.P(D,(18,19),(41,19),(40,23),(19,23)); c.P(D,(37,23),(41,23),(40,30),(36,38),(30,43),(34,34))
    c.P('c02848',(17,16),(42,16),(41,20),(18,20)); [c.R('ffc83c',x,17,2,2) for x in(20,25,33,38)]; c.R('ffc83c',29,17,2,2)
    for s in(0,1):
        X=lambda *q:[((59-x) if s else x,y) for x,y in q]; c.P(N,*X((19,24),(23,25),(28,29),(24,31),(20,29))); c.R('ffe03c',23 if not s else 35,27,2,2)
    c.R(N,28,30,1,5); c.R(N,31,30,1,5); c.P('c02848',(23,36),(29,38),(30,38),(36,36),(33,40),(30,41),(29,41),(26,40)); c.R(N,24,37,12,1)
    # the card he lays down
    q=Card('241c5c',w=22,ht=18); q.glyph(S13[0][:13],5,4,'ffffff'); im=foil(q.im,0,18,8,edge=2,at=7,skip=('ffffff',)); p=im.load(); p[0,0]=p[21,0]=(0,0,0,0); o=Image.new('RGBA',(24,20)); o.paste(im,(1,2)); put(c,outline(o,N),18,41)
    for m in(0,1):
        l=layer(20,18); l.P('f6efe0',(0,6),(9,3),(16,4),(18,7),(12,10),(8,17),(0,17)); l.L('b4a8c0',(10,8),(16,8)); im=outline(l.im,N); im=im.transpose(Image.FLIP_LEFT_RIGHT) if m else im; put(c,im,40 if m else 0,43)
    glint(c,38,46,2); return c.im
def save(): icon().convert('RGB').save(D+'/../icon.png')
if __name__=='__main__': save()
