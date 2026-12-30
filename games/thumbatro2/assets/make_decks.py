"""Writes src/decks.h: the pictures of the five card styles, 30x42 each, 16 colours to a picture (4 bits a pixel), from assets/styles/*.py.   python3 assets/make_decks.py [style ...]
 A picture's colour 0 is the paper, which the game lays itself (so that any picture can lie on the paper of a special card).
 order: jack, queen, king (hearts, spades, diamonds, clubs each), 9 jokers, 3 tarots, better hand, back, 4 aces, 4 number cards without their number. The packs of the shop are drawn by the game (src/shop.inc) with these cards in their windows"""
import os,sys,importlib
D=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,D+'/styles')
from kit import *
STYLES=['woodcut','hooded','animals','night','embroidery']
def rgb(c): r,g,b=c[:3]; return (r>>3)<<11|(g>>2)<<5|b>>3
# the four inks (hearts, spades, diamonds, clubs) for SUITS: 2 COLOURS and SUITS: 4 COLOURS; the module's INK is SUITS: STANDARD.
# four colours: the same order in every style (red, dark or pale, blue, green), measured with CIEDE2000 on the paper of the style: any two suits
# are at least 25 apart to full colour sight; to red-blind and green-blind eyes hearts and diamonds at least 34, spades and clubs at least 33 (Night sky 23)
SUITS=dict(woodcut=(['bf2a22','1a171c']*2,['bf2a22','1a171c','14549a','2a8c74']),hooded=(['c8203c','1d1a2e']*2,['c8203c','1d1a2e','2563b8','2f9a7c']),animals=(['cc3420','1c1a20']*2,['cc3420','1c1a20','2a62a0','2a957a']),
 night=(['f0566c','dfe6f6']*2,['f0566c','f2f0ea','40b0ff','7ce060']),embroidery=(['b8212f','27407c']*2,['b8212f','1a2140','2a5ac8','2f8f74']))
# the four small cards of the better-hand picture: where each sign stands, which signs, their inks in the picture, and the inks on those light cards (None: the inks of the style)
FAN=dict(woodcut=(((5,10),(10,7),(15,7),(20,10)),S5,None,None),hooded=(((4,11),(10,7),(16,7),(22,11)),S5,None,None),animals=(((4,7),(10,4),(16,4),(22,7)),S5,None,None),
 night=(((3,9),(10,5),(16,5),(22,9)),S5,['f0566c','12163a','d06a14','3a4c9c'],(['f0566c','12163a']*2,['f0566c','12163a','2a62c8','2a9a5c'])),embroidery=(((2,10),(9,6),(15,6),(21,10)),S7,None,None))
def tinted(m,n,k,im,v):
    """picture k in the inks of set v (1: two colours, 2: four): number and suit always; the large suit of an ace or number card; in four colours also the clothes that are printed in the ink of the suit"""
    im=im.copy(); p=im.load(); new=SUITS[n][v-1]
    def swap(a,b,x0=0,y0=0,x1=W,y1=H):
        a,b=h(a),h(b)
        for y in range(y0,min(y1,H)):
            for x in range(x0,min(x1,W)):
                if p[x,y]==a: p[x,y]=b
    if k<12 or k>=26:
        s=k%4 if k<12 else (k-26)%4
        if n=='animals' and k==28: swap(m.R,m.G)      # the ring on the ace of diamonds, which would be red on red
        if k<12: swap(m.INK[s],new[s],2,3,10,21)
        if k==29 and n=='woodcut': swap(m.INK[s],new[s],2,3,10,21); swap(m.INK[s],new[s],11,14,28,28)      # the bars stay black
        elif k>=26: swap(m.INK[s],new[s])
        elif v==1: pass
        elif n=='woodcut': s>1 and swap(m.R,new[s])
        elif (n,k) in(('night',6),('night',10),('animals',2)): pass      # a sun and a squirrel keep their own colour
        elif (n,k)==('night',11): swap(m.L_,'a8bcd8'); swap(m.B,'247a48')
        else:
            swap(m.INK[s],new[s],10); swap(m.INK[s],new[s],0,21)
            if (n,k)==('animals',10): swap(m.R,new[s],10,28)
    elif k==24:
        at,G,old,own=FAN[n]; old=old or m.INK; new=own[v-1] if own else new
        for i,(x,y) in enumerate(at):
            for j,r in enumerate(G[i]):
                for q,c in enumerate(r):
                    if c not in '. ' and x+q<W and p[x+q,y+j]==h(old[i]): p[x+q,y+j]=h(new[i])
    return im
def encode(ims,clear,ring):
    """the picture in the three sets of inks: one set of pixels, three palettes"""
    im=ims[0]; P=[i.load() for i in ims]; p=P[0]; w,ht=im.size; pal=[]; ix=[]
    go=[(x,y) for x in range(w) for y in range(ht) if x<2 or y<2 or x>w-3 or y>ht-3]; out=set()      # the paper that reaches the edge is clear; paper shut in by the drawing (a face, an eye) keeps its colour
    while go:
        x,y=go.pop()
        if (x,y) in out or not(0<=x<w and 0<=y<ht) or not(p[x,y][3]==0 or p[x,y][:3] in clear or (p[x,y][:3]==ring and (x in(0,w-1) or y in(0,ht-1) or (x in(1,w-2) and y in(1,ht-2))))): continue
        out.add((x,y)); go+=[(x+1,y),(x-1,y),(x,y+1),(x,y-1)]
    for y in range(ht):
        for x in range(w):
            c=p[x,y]; q=c[:3]
            if (x,y) in out or c[3]==0: ix.append(0); continue
            if q in clear: q=clear[0]
            v=(rgb(q),)+tuple(rgb(clear[0] if o[x,y][:3] in clear else o[x,y]) for o in P[1:])
            if v not in pal: pal.append(v)
            ix.append(pal.index(v)+1)
    assert len(pal)<=15,('too many colours',len(pal)); return ix,[[c[v] for c in pal]+[0]*(15-len(pal)) for v in range(len(ims))]
def cells(m):
    o=[m.court(r,s) for r in 'JQK' for s in range(4)]+[m.joker(n) for n in NAMES]+[m.tarot(n) for n in TAROTS]+[m.upgrade(),m.back()]+[m.number('A',s) for s in range(4)]
    for s in range(4):
        i=m.number('7',s); q=Image.new('RGBA',(8,9),h(m.PA)); i.paste(q,(2,3)); o.append(i)
    return o
def main(which):
    o=['/* GENERATED by assets/make_decks.py from assets/styles: the card pictures, 4 bits a pixel, 15 colours and the paper to a picture */','#pragma once','#include <stdint.h>']; tot=0
    def arr(t,n,v,k): o.append('static const %s %s[%d] = {'%(t,n,len(v))); o.extend('  '+','.join(('0x%02x' if t=='uint8_t' else '0x%04x')%q for q in v[i:i+k])+',' for i in range(0,len(v),k)); o.append('};')
    rows=[]
    for n in STYLES:
        if n not in which: n0=which[0]
        else: n0=n
        m=importlib.import_module(n0); clear=[h(q)[:3] for q in m.PAPERS]; ring=h(m.EDGE)[:3] if m.EDGE else None; ix=[]; pl=[[],[],[]]
        if n0==n:
            for k,im in enumerate(cells(m)):
                a,p=encode([im,tinted(m,n,k,im,1),tinted(m,n,k,im,2)],clear,ring); ix+=a
                for v in range(3): pl[v]+=p[v]
            arr('uint8_t','deck_%s_ix'%n,[ix[i]|ix[i+1]<<4 for i in range(0,len(ix),2)],42); pl=pl[0]+pl[1]+pl[2]; arr('uint16_t','deck_%s_pal'%n,pl,15); tot+=len(ix)//2+2*len(pl)
        c=lambda q:'0x%04x'%rgb(h(q)); L=lambda v:'{ '+', '.join(map(c,v))+' }'; s=m.LOOK
        rows.append('  { "%s", deck_%s_ix, deck_%s_pal, %s, %s, %s, %s, %s, %s, %d, %d },'%(m.TITLE,n0,n0,'{ '+', '.join(L(q) for q in (m.INK,)+SUITS[n0])+' }',L(m.TINT),L(m.RARE),c(m.EDGE or m.PA),c(m.PAPERS[-1]),', '.join(c(s[k]) for k in('table','mark','panel','sel','base','mult','gold','dim','night','white','blue','red')),m.PATTERN,(m.EDGE is not None)|(len(m.PAPERS)>1)*2))
    o+=['typedef struct { const char *name; const uint8_t *ix; const uint16_t *pal; uint16_t ink[3][4], paper[7], rare[4], edge, weave, table, mark, panel, sel, base, mult, gold, dim, night, white, blue, red; uint8_t pattern, flags; } Deck;','static const Deck DECK[%d] = {'%len(rows)]+rows+['};']
    open(D+'/../src/decks.h','w').write('\n'.join(o)+'\n'); print('pictures',tot,'bytes')
if __name__=='__main__': main(sys.argv[1:] or STYLES)
