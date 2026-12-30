#!/usr/bin/env python3
"""TerraMote 2: the furniture and the moving flames.   python3 design/make_furniture.py
Light from the upper left, warm wood with lighter edges, no black lines. Sizes and
cells are the first game's, so everything still fits the same squares."""
import os
from PIL import Image
H=os.path.dirname(os.path.abspath(__file__)); A=os.path.join(H,'..','assets')
def c(s,g=False): r,G,b=(int(s[i:i+2],16) for i in(0,2,4)); return (r&248,(G>>3<<3)|(4 if g else 0),b&248,255)
P={'1':'4a2c1c','2':'744828','3':'9c6c3c','4':'c48c50','5':'e8bc80',   # wood
   'a':'3a3c50','b':'5c6078','c':'868ca4','d':'b4bacc','e':'e8ecf4',   # iron and stone
   'g':'8c5814','h':'d89c24','i':'fcdc70',                             # gold
   'r':'701c28','s':'ac3038','t':'dc5850',                             # red
   'm':'7c3c2c','n':'a85840','o':'cc7c58','k':'2a2030'}
P={k:c(v) for k,v in P.items()}
P.update({k:c(v,True) for k,v in {'W':'fffcd0','Y':'fcd040','O':'fc9028','R':'e04c1c','E':'a02c14'}.items()})
def put(n,g,w,h):
    im=Image.new('RGBA',(w,h),(0,0,0,0)); L=g.strip('\n').split('\n'); assert len(L)==h,(n,len(L))
    for y,l in enumerate(L):
        assert len(l)==w,(n,y,len(l),l)
        for x,ch in enumerate(l):
            if ch!='.': im.putpixel((x,y),P[ch])
    im.save(os.path.join(A,n+'.png'))
put('tiles_table','''
555555555555555555555555
444344444443444444434443
222222222222222222222221
.4322222222222222222231.
.43.432...........22131.
.43..432.........213.31.
.43...43.........31..31.
.43....4........31...31.
.43..................31.
.43..................31.
.43..................31.
.4344444444444444444431.
.4322222222222222222231.
.43..................31.
.43..................31.
.332................221.''',24,16)
put('tiles_chair','''
.5......
.45.....
.43.....
.45443..
.43.31..
.45443..
.43.31..
.43.....
.43tttt.
.4ssssss
.4333332
.4322221
.43...31
.434443.
.43...31
.32...21''',8,16)
put('tiles_chest','''
................
................
................
..555555555555..
.4i4444444444i3.
4hi3333333333hg2
4hi3333iih333hg2
3hi2222iWg222hg1
gggggghiihgggggg
4hi4444ghg444hg2
4hi3333gg3333hg2
4hi3333333333hg2
3hi2222222222hg1
3hi3333333333hg1
2hg2222222222hg1
1gg1111111111gg1''',16,16)
put('tiles_anvil','''
.eeeeeeeeeeeee..
ddddddddddddddee
.cccccccccccccb.
...bbbccccbb....
.....bccbb......
.....bccbb......
...ddccccbbb....
..dccccccbbbba..''',16,8)
put('tiles_furnace','''
........dddddd..........
......ddcccccccc........
....ddccbccccbccbb......
...dccbccccbccccbbb.....
..dcbcc.kkkkkk.cbcbb....
..dccckkkkkkkkkkccbb....
.dcbckkkkkkkkkkkkbcbb...
.dccckkkkEEEEkkkkccbb...
.dcbckkkEEEEEEkkkbcbb...
.dccckkEERRRREEkkccbb...
.dcbckkERROORREkkbcbb...
.dcccbbbbbbbbbbbbccbb...
.dccbcccbcccbcccbccbb...
dccccccccccccccccccccb..
dcbcccbcccbcccbcccbccbb.
bbbbbbbbbbbbbbbbbbbbbbba'''.replace('cc.kkkkkk.cb','cckkkkkkkkcb'),24,16)
put('tiles_fireplace','''
555555555555555555555555
444444444444444444444443
.2222222222222222222221.
..onnmonnmonnmonnmonnm..
..mmmmmmmmmmmmmmmmmmmm..
..nmon.kkkkkkkkkk.nmon..
..mmmmkkkkkkkkkkkkmmmm..
..onnmkkkkkkkkkkkkonnm..
..mmmmkkkkkkkkkkkkmmmm..
..nmonkkkkkkkkkkkknmon..
..mmmmkkkEEEEEEkkkmmmm..
..onnmkkERRRRRREkkonnm..
..mmmmk4333443332kmmmm..
..nmonk2211222111knmon..
.oooooooooooooooooooooo.
nnnmnnnmnnnmnnnmnnnmnnnm'''.replace('mon.kkkkkkkkkk.nm','monkkkkkkkkkkkknm'),24,16)
put('tiles_door_c','''
...cb...
...43...
...43...
...43...
..c43b..
...43...
...43...
...43...
...43...
...43...
...43...
...43i..
...43h..
...43g..
...43...
...43...
...43...
..c43b..
...43...
...43...
...43...
...43...
...43...
...21...''',8,24)
put('tiles_door_o','''
55555554
43333332
43444532
43433532
43433532
43433532
43433532
43555532
43333332
4333333c
43444532
434335i2
434335h2
434335g2
43433532
43555532
43333332
4333333c
43444532
43433532
43433532
43555532
43333332
22222221''',8,24)
put('tiles_platform','''
55555555555555555555555555555555
34444443344444444444444444444443
22222222222222222222222222222221
.221.221.2221...........1222122.
..21.21...221...........122..21.
...2.2.....21...........12......
................................
................................'''.replace('122122.','1221221'[:7]).replace('1222122.','1222.21.'),32,8)
put('tiles_lantern','''
...dc...
....d...
...dc...
....d...
..dccb..
.dccccb.
.bbbbba.
..dYYb..
.dYWWOb.
.dYWWOb.
.dYWYOb.
.dYYOOb.
.dOYYOb.
.bbbbba.
..cccb..
........''',8,16)
put('tiles_chain','''
...de...
..d..b..
..d..b..
...cb...
...de...
...c....
...cb...
...cb...''',8,8)
put('tiles_beam','''
55555554
33333332
.433331.
..4331..
..4331..
..4331..
..4331..
..4331..
..4331..
..4321..
..4331..
..4331..
..4331..
..4231..
..4331..
..4331..
..4331..
..4331..
..4231..
..4331..
..4331..
.543332.
44333322
22222221''',8,24)
# flames: 4 frames, first the torch, then the hearth
FL=['''
...O....
...YO...
..OYYO..
..OWWO..
..RYOR..''','''
....O...
...OY...
..OYYO..
..YWWO..
..ROYR..''','''
...O....
..OY.O..
..OYYO..
..OWWY..
..RYOR..''','''
........
...OO...
..OYYO..
..OWWO..
..ROYR..''']
HE=['''
.....O......
.O...YO.....
.YO.OYO..O..
OYYOYYYOOYO.
OYWYYWWYYYYO
RYWWWWWWWYOR
.ROYYYYYYOR.''','''
......O.....
..O..OY...O.
.OY..YYO.OY.
.YYOOYYYOYYO
OYWYYWWYYWYO
RYWWWWWWWWYR
.ROYYYYYYOR.''','''
....O.......
.O.OY....O..
.YOOYYO.OY..
OYYYYYYOYYO.
OYWWYWWYYWYO
RYWWWWWWWWOR
.ROYYYYYYOR.''','''
............
..O...O.....
.OYO.OY..OO.
OYYYOYYOOYYO
OYWYYWWYYWYO
RYWWWWWWWWYR
.ROYYYYYYOR.''']
im=Image.new('RGBA',(48,16),(0,0,0,0))
for n,(fs,oy) in enumerate(((FL,0),(HE,8))):
    for k,g in enumerate(fs):
        for y,l in enumerate(g.strip('\n').split('\n')):
            for x,ch in enumerate(l):
                if ch!='.': im.putpixel((k*12+x,oy+y),P[ch])
im.save(os.path.join(A,'flames.png'))
im=Image.new('RGBA',(8,8),(0,0,0,0))   # the stick; the flame above it moves
for y,l in enumerate(['........','........','........','..RRRR..','..E54E..','...43...','...43...','...32...']):
    for x,ch in enumerate(l):
        if ch!='.': im.putpixel((x,y),P[ch])
im.save(os.path.join(A,'tiles_torch.png'))
keep=os.path.join(H,'glow_keep.txt'); old=set(open(keep).read().split()); open(keep,'w').write('\n'.join(sorted(old|{'flames.png','tiles_furnace.png','tiles_fireplace.png','tiles_lantern.png','tiles_chest.png'}))+'\n')
