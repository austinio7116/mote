from title_word import *
# ---------------------------------------------------------------- the deep: a hall of fire under the word
CX,CY=64,99
def roof(x): return 80+ (abs(x-64)/64)**2.4*17 + (smooth(x,3,6,51)-.5)*4
cave=np.array([[y>roof(x) for x in range(W)] for y in range(H)])
def glow(x,y):
    d=((x-CX)**2*.5+(y-CY)**2*1.0)**.5
    return 8.7-d*.222
def far(x,y):
    f=glow(x,y)+(smooth(x*.8,y*1.1,7,52)-.5)*1.3
    return st(GL,f)
fill(cave,far,7)
# far pillars, dark red against the light
for a,w,t in ((30,3,1),(98,3,4)):
    for y in range(78,128):
        q=w*(.55+((y-98)/16)**2*.55)+(smooth(y,t,4,53)-.5)*1.4
        for x in range(round(a-q),round(a+q)+1):
            if cave[y,x]:
                f=glow(x,y)-2.9+(1.4 if (abs(x-round(a+(q if a<64 else -q)))<1) else 0); px(x,y,st(GL,min(f,3.6)),7)
# hanging stone under the word, near: dark with a burning edge on the side to the light
def spike(x,y0,l,w):
    for k in range(l):
        q=w*(1-k/l)**.8
        for i in range(round(x-q),round(x+q)+1):
            s=(i-x)/(q+.01); f=1.2+(.9 if (k+i)%5==0 else 0)
            c=st(RK,f)
            if (x<64 and i==round(x+q)) or (x>=64 and i==round(x-q)): c=st(GL,glow(i,y0+k)+.6)
            px(i,y0+k,c,7 if c in GL else 0)
for x,l,w in ((8,16,4),(19,13,3.4),(27,8,2),(36,7,2),(45,4,1.4),(83,5,1.6),(92,8,2.2),(101,9,2.4),(110,14,3.6),(121,17,4.4)): spike(x,round(roof(x))-1,l,w)
# ---------------------------------------------------------------- the demon: drawn by hand, left half, mirrored
# . fire   1 black  2 dark  3 plane  4 plane to the light  r/R rim  b c d eye  t fang  T fang shade
DEMON="""
.............R...................
............Rr...................
...........R2r...................
...........R22...................
..........R322...................
..........R3221..................
..........R32221.................
..........R332221................
..........r3322221...............
...........r3322221..............
...........r23332221......rrRRRRR
............r2233322211..r3333333
.............r22233332221r2333322
..............rr2222333322r222211
................rr11222233r2221r1
..................rrr1122r1211r2r
................R....rrr1111112r1
...............Rr.......r1111111r
...............r3r......r11111111
............RRrr32rRRr...r1111111
..........RR444r2144433r.r1111111
.........R4433321333322r2rr111111
.......RR44332213222211132r111111
.....RR443332111122211112r1111111
....R4433322111111211111121111111
...R44333211121111122111112111111
..R443332211111111112221111111112
..R433322111111111111122221111121
..R433221111111111111111122222211
..R332211111111111111111111111111
..R332211111111111111111111111111
"""
FACE="""
222222...
344433rr.
2334444rr
r23344432
1bb233443
2bcdb2332
12bcddb12
412bbbc11
3321122.1
2222211.1
r23332221
.r1234432
.r3221222
.rt1t1T11
..T1t1t1T
..r1x1xx1
..rtxt1x1
...r1T1t1
....r2322
.....rr11
"""
DM=ramp('060308','10060c','1e0a12','34101a','541820','7c2424')
K={'1':DM[0],'2':DM[2],'3':DM[3],'4':DM[4],'r':GL[4],'R':GL[6],'b':hx('c8300c'),'c':hx('fca020'),'d':hx('fff4b0'),'t':hx('f8e8c0'),'T':hx('a87850'),'x':hx('5c1410')}
def half(g,x0,y0):
    for j,l in enumerate(g.strip('\n').split('\n')):
        for i,ch in enumerate(l):
            if ch=='.': continue
            t=8 if ch in 'bcd' else 7 if ch in 'rR' else 0
            for x in (x0+i,127-x0-i): px(x,y0+j,K[ch],t)
half(DEMON,31,79)
for y in range(93,112):                                          # neck behind the face
    for x in range(59,69): px(x,y,DM[0])
half(FACE,55,89)
# ---------------------------------------------------------------- near rock at both sides, hot on its inner edge, and the ledge the menu lies on
def side(y): return 9+ ((y-77)/36)**1.5*13 + (smooth(y,1,5,71)-.5)*6
for y in range(80,H):
    for s in (0,1):
        w=round(side(y)+s*2)
        for i in range(w+1):
            x=i if not s else W-1-i
            f=1.6+(smooth(x,y,5,72)-.5)*3.2; c=st(RK,f); t=0
            if i>=w-1: c=st(GL,glow(x,y)+1.6-(w-i)*1.1); t=7
            elif i==w-2: c=st(RK,4.6)
            px(x,y,c,t)
LEDGE=[111+round((smooth(x,0,7,81)-.5)*3+abs(x-64)/64*-1.5) for x in range(W)]
for x in range(W):
    for y in range(LEDGE[x],H):
        d=y-LEDGE[x]; f=2.2-d*.12+(smooth(x,y*1.6,5,82)-.5)*3
        c=st(RK,f); t=0
        if d==0: c=st(GL,glow(x,y-2)-.6); t=7
        elif d==1: c=st(GL,glow(x,y)-3.4) if glow(x,y)>4.4 else st(RK,3.6)
        px(x,y,c,t)
for s in (-1,1):                                                 # the hands come over the ledge
    for k,(a,l) in enumerate(((23,5),(26,6),(29,6),(32,5))):
        X=64+s*a; b=LEDGE[X]-1
        for j in range(-3,l-2):
            px(X,b+j,DM[4] if j<0 else DM[3]); px(X+1,b+j,DM[2]); px(X-1,b+j,st(GL,4.6-abs(a)*.03) if j<1 and s>0 else DM[3]); 
            if s<0: px(X+1,b+j,st(GL,4.6) if j<1 else DM[2])
        px(X,b-4,st(GL,5)); px(X+1,b-4,st(GL,3.4))
        for j in range(3): px(X+(0 if j else 0),b+l-2+j,('f4e0b8','c8a478','806050')[j])
