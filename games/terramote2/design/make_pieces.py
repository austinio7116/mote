#!/usr/bin/env python3
"""Demonstead: the building pieces.   python3 design/make_pieces.py
Railings, stairs, curtains, bed and books, drawn dot by dot. Light from the upper left.
Writes assets/pieces_a.png (railings, stairs), pieces_b.png (curtains, bed), pieces_c.png (books)
and src/pieces_art.inc (the two arch outlines as numbers: 0 open, 1..6 tone 0..5 of the material, 7 the wall itself)."""
import os,math
from PIL import Image
H=os.path.dirname(os.path.abspath(__file__)); A=os.path.join(H,'..','assets')
def c(s): r,g,b=(int(s[i:i+2],16) for i in(0,2,4)); return (r&248,g>>3<<3,b&248,255)
WOOD={'1':'4a2c1c','2':'744828','3':'9c6c3c','4':'c48c50','5':'e8bc80'}
STONE={'A':'303242','B':'52566a','C':'6c7286','D':'82889a','E':'9ea4b4','F':'ccd2dc'}
CLOTH={'q':'481420','r':'741c28','s':'a83034','t':'d0504c','w':'f0ece0','v':'ccc0b4','x':'948894','g':'8c5814','h':'d89c24','i':'fcdc70'}
def sheet(name,w,h,cells,pal):
    P={k:c(v) for k,v in pal.items()}; im=Image.new('RGBA',(w,h),(0,0,0,0))
    for (x0,y0,g,gw) in cells:
        for y,l in enumerate(g.strip('\n').split('\n')):
            assert len(l)==gw,(name,x0,y0,y,len(l),l)
            for x,ch in enumerate(l):
                if ch!='.': im.putpixel((x0+x,y0+y),P[ch])
    im.save(os.path.join(A,name+'.png'))
# ---------------------------------------------------------------- railings
RW_L='''
.55.....
45545555
43233333
432..21.
432..43.
432..43.
432..43.
43322222'''
RW_M='''
........
55555555
33333333
.21..21.
.43..43.
.43..43.
.43..43.
22222222'''
RW_R='''
.....55.
55554554
33334323
.21..432
.43..432
.43..432
.43..432
22224332'''
RW_1='''
.55..55.
45545554
43234323
432..432
432..432
432..432
432..432
43324332'''
RW_U='''
........
.......5
......53
.....532
....532.
...5323.
..53243.
.532.43.
532.....
323.....
243.....
.43.....'''
RW_D='''
........
5.......
35......
235.....
.235....
.4235...
.43235..
.43.235.
.....235
.....423
.....432
.....43.'''
RS_L='''
FFFE....
EDDCFFFF
CCCBDDDD
EDDB.C..
EDDBEDC.
EDDBEDC.
EDDB.C..
EDDCCCCC'''
RS_M='''
........
FFFFFFFF
DDDDDDDD
.C...C..
EDC.EDC.
EDC.EDC.
.C...C..
CCCCCCCC'''
RS_R='''
....FFFE
FFFFEDDC
DDDDCCCB
.C..EDDB
EDC.EDDB
EDC.EDDB
.C..EDDB
CCCCEDDC'''
RS_1='''
..FFFE..
..EDDC..
..DCCB..
..EDDB..
..EDDB..
..EDDB..
..EDDB..
.EDDDCB.'''
RS_U='''
.......F
......FD
.....FDD
....FDDB
...FDDB.
..FDDBC.
.FDDBEDC
FDDB.DC.
DDB.....
DBC.....
BEDC....
.DC.....'''
RS_D='''
F.......
DF......
DDF.....
BDDF....
.BDDF...
.CBDDF..
EDCBDDF.
.DC.BDDF
.....BDD
.....CBD
....EDCB
.....DC.'''
# ------------------------------------------------------------------- stairs
SW_U='''
....5555
....4444
....4222
....4332
55553321
4444321.
422221..
43321...
3321....
321.....
21......
1.......'''
SW_D='''
5555....
4443....
2222....
2332....
12335555
.1234443
..122222
...12332
....1233
.....123
......12
.......1'''
SS_U='''
....FFFF
....EDDD
....EDDC
....ECCC
FFFFBBBB
EDDDEDDC
EDDCEDCA
ECCCDCA.
BBBBCA..
DDDCA...
DDCA....
DCA.....
CA......
A.......'''
SS_D='''
FFFF....
EDDC....
EDCB....
DCCB....
BBBBFFFF
CDDCEDDC
ACDCEDCB
.ACCDCCB
..ACBBBB
...ACDDD
....ACDD
.....ACD
......AC
.......A'''
a=[]
for r,S in enumerate(((RW_L,RW_M,RW_R,RW_1,RW_U,RW_D,SW_U,SW_D),(RS_L,RS_M,RS_R,RS_1,RS_U,RS_D,SS_U,SS_D))):
    for i,g in enumerate(S): a.append((i*8,r*16,g,8))
sheet('pieces_a',64,32,a,{**WOOD,**STONE})
# ----------------------------------------------------------------- curtains
C_PLAIN='''
sttrsstr
sttrsstr
sttrsstr
sttrsstr
sttrsstr
sttrsstr
sttrsstr
sttrsstr'''
C_NARROW='''
sttrsstr
sttrsstr
sttrssr.
sttrssr.
sttrsr..
sttrsr..
sttrr...
sttrr...'''
C_TIE='''
strr....
iihg....
hhgg....
strr....
sttrr...
sttrsr..
sttrssr.
sttrssr.'''
C_HEM='''
sttrssr.
sttrssr.
sttrssr.
sttrssr.
sttrssr.
sttrssr.
hihghhg.
rrq.rrq.'''
C_DRAWN='''
sttrsrstsrssttrs
sttrsrstsrssttrs
sttrsrstsrssttrs
sttrsrstsrssttrs
sttrsrstsrssttrs
sttrsrstsrssttrs
sttrsrstsrssttrs
sttrsrstsrssttrs'''
C_DHEM='''
sttrsrstsrssttrs
sttrsrstsrssttrs
sttrsrstsrssttrs
sttrsrstsrssttrs
sttrsrstsrssttrs
sttrsrstsrssttrs
hiighghihghiighg
rrrqrqrrqrrrrqrr'''
D_L='''
tttttttt
sttsssss
strsttts
strrssst
strhrrrr
strghhrr
sr..gghh
hg....gg'''
D_LM='''
tttttttt
ssssssss
rsttttss
srsssssr
rrrrrrrh
hrrrrhhg
ghhhhgg.
.gggg...'''
D_R='''
tttttttt
sssssstr
sttttstr
tsssrstr
rrrrhstr
rrhhgstr
hhgg..sr
gg....hg'''
D_1='''
tttttttt
strssstr
strttstr
strssstr
strrrstr
strhhstr
sr.gg.sr
hg....hg'''
b=[(i*8,0,g,8) for i,g in enumerate((C_PLAIN,C_NARROW,C_TIE,C_HEM,D_L,D_LM,D_R,D_1))]+[(0,8,C_DRAWN,16),(16,8,C_DHEM,16)]
# ---------------------------------------------------------------------- bed
BED_L='''
.55.............................
5443............................
.43.............................
.43..wwwwwww....................
.43.wwwwwwwwv................55.
.43.wwwwwwwwvx..ttwwttttww..5443
.43.vwwwwwwvvwwtsswwsssswwt..43.
.43.xvvvvvvxwwwsssvwssssvwst.43.
.43wwwwwwwwwwwvsssvwssssvwsss43.
.43vwwwwwwwwwwvsssvwssssvwsss43.
.43vvvvvvvvvvwvsssvvssssvvssr43.
.43xvxxvxxvxxvxrrrxvrrrrxvrrr43.
.4455555555555555555555555555443
.4333333333333333333333333333332
.432222222222222222222222222243.
.32..........................32.'''
def mirror(g,swap=()):
    o=[]
    for l in g.strip('\n').split('\n'):
        l=l[::-1]
        for p,q in swap: l=l.replace(p,q)
        o.append(l)
    return '\n'.join(o)
BED_R='''
.............................55.
............................5443
.............................43.
....................wwwwwww..43.
.55................wwwwwwwwv.43.
5443..wwttttwwtt..xwwwwwwwwv.43.
.43..twwsssswwsssswwwwwwwwvv.43.
.43.tsvwssssvwsssswwxvvvvvvx.43.
.43tssvwssssvwssssvwwwwwwwwwv43.
.43sssvwssssvwssssvwwwwwwwwwv43.
.43sssvvssssvvssssvwvvvvvvvvv43.
.43rrrxvrrrrxvrrrrxvxxvxxvxxv43.
.4555555555555555555555555555543
.4333333333333333333333333333332
.432222222222222222222222222243.
.32..........................32.'''
b+=[(0,16,BED_L,32),(32,16,BED_R,32)]
# somebody is in it: this lies over the bed's rows 3..11, head side left
IN_L='''
..............ttttttt...........
............wtsssssssttt........
...........wwtssssssssssttttt...
...........wwsssssssssssssssst..
..........wwwsssssssssssssssssr.
.........wwwvsswwssssswwssssssr.'''
b+=[(32,8,IN_L.replace('\n.........www','\n.........www'),32)]
sheet('pieces_b',64,32,b,{**WOOD,**CLOTH})
# -------------------------------------------------------------------- books: each one chosen by hand.
# (kind, height, width, spine marks). kinds: two or three tones; marks: rows from the top with the light tone
BK={'0':'2a1a18','r':'742028','s':'a83838','M':'245438','N':'44885c','Y':'2c4478','Z':'5078b0','g':'8c5c18','h':'cc9430','i':'f4d478','v':'b8a88c','w':'ecdcb8','p':'50305c','P':'805090','2':'744828','3':'a06c3c'}
KIND={'red':'sr','green':'NM','blue':'ZY','gold':'hg','cream':'wv','violet':'Pp','brown':'32'}
def book(k,h,w,marks=()):
    """columns of one book, bottom at row 5"""
    lt,dk=KIND[k]; cols=[]
    for x in range(w):
        col=['0']*6
        for y in range(6-h,6):
            ch=lt if x<max(1,w-1) else dk
            if y-(6-h) in marks: ch='i' if k!='cream' else 'r'
            if w==1 and y-(6-h) not in marks: ch=lt if y<6-h+1 else dk
            col[y]=ch
        cols.append(col)
    return cols
GAP=[['0']*6]
def cols_of(*rows): return [[r[x] for r in rows] for x in range(len(rows[0]))]
LEAN=cols_of('00000','sr000','0sr00','0isr0','00sr0','00isr')         # a book that leans on its neighbour
LEANB=cols_of('00000','000ZY','000ZY','00ZY0','00ZY0','0ZY00')
PILE=cols_of('000000','000000','0wwwv0','NNNNNM','0hhhhg','sssssr')        # three lying flat
GLOBE=cols_of('0ZZ0','ZNNY','ZNYY','0YY0','0hg0','hhgg')
s1=[('red',6,3,(1,4)),('red',6,3,(1,4)),('green',5,2,(1,)),('cream',4,2,()),('blue',6,3,(1,)),('gold',5,2,()),LEAN,('brown',6,3,(2,)),('green',6,3,(1,4)),('violet',4,2,(1,)),('cream',5,3,(1,)),
    ('blue',5,2,(1,)),('blue',5,2,(1,)),('blue',5,2,(1,)),GAP,PILE,GAP,('red',5,2,()),('gold',6,3,()),('green',4,2,()),('brown',5,3,(1,)),('violet',6,3,(1,4)),('cream',4,2,()),('red',6,3,(2,))]
s2=[('green',6,3,(1,4)),('brown',5,2,()),('gold',4,2,()),('red',5,3,(1,)),('blue',6,2,(1,)),('blue',6,2,(1,)),('cream',5,2,()),GAP,GLOBE,GAP,('violet',6,3,(1,)),('red',4,2,()),('green',5,3,(1,)),('brown',6,3,(1,4)),
    ('cream',6,3,(1,4)),('gold',5,2,()),LEANB,('red',6,3,(1,4)),('red',6,3,(1,4)),('green',4,2,()),('blue',5,3,(1,)),('brown',4,2,()),('violet',5,2,(1,)),('gold',6,3,())]
im=Image.new('RGBA',(64,16),c(BK['0']))
for j,s in enumerate((s1,s2)):
    cc=[]
    for e in s: cc+=e if isinstance(e,list) else book(*e)
    print('books row',j,len(cc)); cc=(cc+[['0']*6]*64)[:64]
    for x,col in enumerate(cc):
        for y,ch in enumerate(col): im.putpixel((x,j*8+y),c(BK[ch]))
        im.putpixel((x,j*8+6),c('d09858')); im.putpixel((x,j*8+7),c('744828') if x%16 else c('5c381c'))
im.save(os.path.join(A,'pieces_c.png'))
# ------------------------------------------------------------------- arches
def arch(n,wood,right):
    """quarter ring round the inner lower corner of an n x n square: opening 13 (6), ring 3 (2) wide, then a joint, then the wall"""
    R,th,W=(13.2,3,18.0) if n==16 else (6.4,2,45.0)
    g=[[0]*n for _ in range(n)]
    for y in range(n):
        for x in range(n):
            dx,dy=n-x-.5,n-y-.5; d=math.hypot(dx,dy); a=math.degrees(math.atan2(dy,dx))
            if d<R: continue
            if d<R+th:
                k=int(a/W); u=5
                if d<R+1: u=3                            # the side that looks down lies in shadow
                elif d>=R+th-1 and wood: u=5
                if right and d>=R+1 and a<60: u-=1
                if not wood and k and abs(a-k*W)*math.pi/180*d<.62 and d>=R+.4: u=2          # joint between two stones
            elif d<R+th+1: u=1
            else: u=7
            g[y][x]=u
    for x,u in enumerate((5,5,5,5) if n==16 else (5,5,5)): g[n-2][x]=u-right; g[n-1][x]=2 if x<(3 if n==16 else 2) else 0   # the stone it springs from
    if right: g=[l[::-1] for l in g]
    return g
L=[]
for wood in(0,1):
    for right in(0,1):
        s=arch(8,wood,right); b=arch(16,wood,right); o=(0,8) if not right else (8,0)
        cells=[s,[l[o[0]:o[0]+8] for l in b[:8]],[l[o[1]:o[1]+8] for l in b[:8]],[l[o[0]:o[0]+8] for l in b[8:]]]
        for q in cells: L.append('    {'+','.join('0x%08x'%sum(v<<(4*i) for i,v in enumerate(row)) for row in q)+'},')
        for l in b: print(''.join('.012345m'[v] for v in l))
        for l in s: print(''.join('.012345m'[v] for v in l))
open(os.path.join(H,'..','src','pieces_art.inc'),'w').write('/* made by design/make_pieces.py: small arch, then the large one: corner, along the top, down the side; masonry left, right, wood left, right */\nstatic const uint32_t k_arch[16][8] = {\n'+'\n'.join(L)+'\n};\n')
