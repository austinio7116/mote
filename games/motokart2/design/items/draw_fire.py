# flames that stand upright (three pictures, 16 x 16) and a bang (four, 24 x 24), drawn dot by dot.   draw_fire.py -> design/sheets/fire.png, bang.png
from PIL import Image
import os, math
C=dict(r='c8302c',o='f4702c',a='ffa83c',y='ffd858',w='fff8d0',k='6a5a6c',g='9a8c98',l='c8bcc0',m='8c2438')
F=['''
................
.......r........
.......rr.......
......ror.......
...r..roor......
...rr.raor..r...
..rorrraaorrr...
..roororaaoor...
..raoorayaoorr..
.rraaoayyaaoor..
.roayaayyyaaor..
.roayyywwyyaor..
.roayywwwyyaor..
..raayywwyyar...
...roaayyaor....
....rrooorr.....''','''
.........r......
........rr......
....r..ror......
....rr.roor.....
...ror.raor.....
...roorraaor.r..
..rooorayaorrr..
..raaoaayaaoor..
.rraaaayyyaaor..
.roayaayyyaaorr.
.roayyyywyyaaor.
.roayywwwwyyaor.
..raayywwwyyar..
..rraayywyyaor..
....roaayaaor...
.....rrooorr....''','''
......r.........
......rr........
.....ror...r....
.....raor..rr...
....raaor.ror...
.r..rayaorroor..
.rrroayaaoroor..
.rooaayyaaaoar..
.roaaayyyaaaar..
.roayayyyyyaaor.
.rroayywwyyyaor.
..roayywwwyyaor.
..rraayywwyaar..
...roaayyyyaor..
....rooaaaaor...
.....rroooor....''']
def grid(t):
    im=Image.new('RGBA',(16,16)); 
    for y,l in enumerate(t.strip('\n').split('\n')):
        for x,q in enumerate(l):
            if q!='.': im.putpixel((x,y),rgb(q))
    return im
def rgb(q): h=C[q]; return tuple(int(h[i:i+2],16) for i in (0,2,4))+(255,)
def bang(f):                                                      # lobes round a middle that opens: white hot, orange, then grey smoke with holes in it
    im=Image.new('RGBA',(24,24)); R=(6.5,10.5,11.3,11.6)[f]; lobes=(7,9,9,9)[f]; amp=(1.4,1.6,1.4,1.2)[f]
    for y in range(24):
        for x in range(24):
            dx,dy=x-11.5,y-11.5; d=math.hypot(dx,dy); a=math.atan2(dy,dx); e=R-amp*2*abs(math.sin(a*lobes/2+f*.7))-d
            hole=(0,0,5.5,8.0)[f]+1.3*math.sin(a*5+f)
            if e<0 or (f>1 and d<hole): continue
            q=(e,d-hole)[f>1 and d-hole<e] if f>1 else e; sh=(dx*.5+dy*.8)/12
            if f==0: c='w' if e>2 else 'y' if e>1 else 'a'
            elif f==1: c='w' if e>5.4-sh*2 else 'y' if e>3.6 else 'a' if e>2.2 else 'o' if e>1 else 'r'
            elif f==2: c='y' if q>1.9 else 'a' if q>1.2 else 'o' if q>.6 else 'r'
            else:
                if (x*3+y*5+x*y)%4==0 and q<1.1: continue
                c='l' if sh<-.18 else 'g' if sh<.25 else 'k'
            im.putpixel((x,y),rgb(c))
    return im
O=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','sheets')
A=Image.new('RGBA',(48,16)); [A.paste(grid(t),(i*16,0)) for i,t in enumerate(F)]; A.save(os.path.join(O,'fire.png'))
B=Image.new('RGBA',(96,24)); [B.paste(bang(i),(i*24,0)) for i in range(4)]; B.save(os.path.join(O,'bang.png'))
if __name__=='__main__':
    S=Image.new('RGB',(960,410),(96,90,84)); q=A.resize((480,160),0); S.paste(q,(0,0),q); q=B.resize((960,240),0); S.paste(q,(0,165),q); S.paste(A.resize((96,32),0),(500,20),A.resize((96,32),0)); S.save('/tmp/claude-1000/s/831594049805/scratchpad/fire.png')
