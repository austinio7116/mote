"""signs.png: the letters, suits, marks and small signs, all flat, that the game lays on cards and panels. Written into src/title.h by make_title.py"""
import os,sys
D=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,D)
from suits import *
SMALL={'A':".XX. X..X X..X XXXX XXXX X..X X..X"}
LET = {'A':".XX. X..X X..X XXXX XXXX X..X X..X",'J':"..XX ...X ...X ...X X..X XXXX .XX.",'Q':".XXX. X...X X...X X...X X.X.X X..X. .XX.X",'K':"X...X X..X. X.X.. XX... X.X.. X..X. X...X",
 '2':"XXX. ...X ...X .XX. X... X... XXXX",'3':"XXX. ...X ...X .XX. ...X ...X XXX.",'5':"XXXX X... XXX. ...X ...X X..X .XX.",'8':".XX. X..X X..X .XX. X..X X..X .XX.",'-':"... ... ... XXX ... ... ...",'1':".X XX .X .X .X .X .X",'0':".XX. X..X X..X X..X X..X X..X .XX."}
ICON_HAND='''
.........
.WWWWW...
.WWWWWCCC
.WWRWWCCC
.WRRRWCSC
.WWRWWCCC
.WWWWWCCC
....CCCCC
.........'''
ICON_BIN='''
...aaa...
..a...a.a
.a.....aa
.a....aaa
.........
aaa....a.
aa.....a.
a.a...a..
...aaa...'''
COINS=['''
..YYY..
.YyyyG.
YyYYyGG
YyYyyGG
YyyyyGG
.GyyyG.
..GGG..''','''
...YY..
..YyyG.
..YyyG.
..YyyG.
..YyyG.
..YyyG.
...GG..''','''
...Y...
...yG..
...yG..
...yG..
...yG..
...yG..
...G...''']
LOCK='''
..aaa..
.a...a.
.a...a.
AAAAAAA
AAA.AAA
AAA.AAA
AAAAAAA'''
def glyph(im,t,x,y,pal):
    p=im.load()
    for j,r in enumerate(t.split()):
        for i,c in enumerate(r):
            if c!='.': p[x+i,y+j]=pal[c]+(255,)

MARKS=dict(plus=".aaaaa. aaabaaa aaabaaa abbbbba aaabaaa aaabaaa .aaaaa.",times=".aaaaa. abaaaba aababaa aaabaaa aababaa abaaaba .aaaaa.",wild="...a... ...a... aaaaaaa .aaaaa. ..aaa.. .aa.aa. .a...a.",coin="..aaa.. .abbba. ababaaa abaaaaa ababaaa .abbba. ..aaa..",
 scissors="a.....a aa...aa .aa.aa. ..aaa.. .aa.aa. a.a.a.a aaa.aaa",up="...a... ..aaa.. .aaaaa. aaaaaaa ..aaa.. ..aaa.. ..aaa..",steel="aaaaaaa a.....a aaaaaaa a.....a a.....a .a...a. ..aaa..")
MARKS['coin']="..aaa.. .aaaaa. aaabaaa aabbbaa aaabaaa .aaaaa. ..aaa.."
MCOL=dict(plus=(40,96,196),times=(200,34,52),wild=(28,26,38),coin=(176,110,16),scissors=(255,255,255),up=(255,255,255),steel=(74,92,110))
def signs():
    im=Image.new('RGBA',(128,72)); w=((255,255,255),)*3
    for s in range(4): put(im,S13[s],s*14,0,w); put(im,S7[s],s*8,14,w); put(im,S5[s],32+s*6,14,w)
    for k,n in enumerate(RANKS): put(im,RANKS[n],k*9,22,w)
    X=dict(zero='.XXXXX. XXXXXXX XX...XX XX...XX XX...XX XX...XX XX...XX XXXXXXX .XXXXX.',one='..XXX.. .XXXX.. ...XX.. ...XX.. ...XX.. ...XX.. ...XX.. .XXXXXX .XXXXXX',plus='....... ....... ..XX... ..XX... XXXXXX. XXXXXX. ..XX... ..XX... .......',times='....... ....... XX..XX. XXXXXX. .XXXX.. .XXXX.. XXXXXX. XX..XX. .......')
    for k,n in enumerate(('zero','one','plus','times')): put(im,X[n].split(),k*9,32,w)
    for k,n in enumerate(('plus','times','wild','coin','scissors','up','steel')): glyph(im,MARKS[n],k*8,42,dict(a=MCOL[n],b=(255,250,240)))
    glyph(im,ICON_HAND,14,52,dict(W=(252,249,240),R=(214,16,66),C=(196,206,214),S=(44,62,60)))
    glyph(im,ICON_BIN,24,52,dict(a=(255,196,96)))
    for k,c in enumerate(COINS): glyph(im,c,34+k*8,52,dict(Y=(250,196,60),y=(250,196,60),G=(250,196,60)))
    small={'4':"X..X X..X X..X XXXX XXXX ...X ...X",'6':".XX. X... X... XXX. X..X X..X .XX.",'7':"XXXX XXXX ...X ..X. ..X. .X.. .X..",'9':".XX. X..X X..X .XXX ...X ...X .XX."}; small.update(LET)
    for k,n in enumerate(RANKS):
        x=k*8
        for c in n: put(im,small[c].split(),x,64,w); x+=len(small[c].split()[0])+1
    put(im,'... .X. .X. XXX XXX .X. .X.'.split(),104,64,w)
    return im
