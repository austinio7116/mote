"""Mends after the coordinator saw all 103. Overrides n*/h*; over(name,rows) lays rows on top of the picture that is there."""
from pix import *
import re,glob
import n1,n2,n3,n4,n5,n6,n7,n8,h1,h2,h3,h4,h5,h6,h7,h8
from h7 import SS,SU,at
D=os.path.dirname(os.path.abspath(__file__)); C={}; N={}; H={}
for i in range(1,9):
    for m in re.finditer(r"^w\('([^']+)',(\d+),'([^']+)'",open(D+'/n%d.py'%i).read(),re.M): C[m[1]]=(m[3],int(m[2]))
def big_(k,r): N[k]=(C[k][1],draw(C[k][0],r))
def hand_(k,a,b):
    o=[M.H[k] for M in (h1,h2,h3,h4,h5,h6,h7,h8) if k in M.H][-1]
    H[k]=(draw(C[k][0],a,20,20) if a else o[0],draw(C[k][0],b,20,26) if b else o[1])
def over(im,k,r):
    im=im.copy(); t=draw(C[k][0],r,*im.size); im.paste(t,(0,0),t); return im
END='27 3 lmd\n28 2 mdk\n'
k='FROSTWING CLEAVER'
big_(k,'''
1 8 wwwww
2 5 wwwwwwwww
3 4 wwwllllwwww
4 3 wwlllllllllww
5 2 wwllllllllllllw
6 2 wllllllllllllllm
7 2 wllmlllmlllmlllmd
8 2 wllmlllmlllmlllmdd
9 2 wllmlllmlllmllmmdd
10 2 wllmlllmlllmlmmddd
11 2 wllmlllmlllmlmdd
12 2 wllmlllmlllmmd
13 3 lm.llmlllmm
14 7 lmllllm
15 10 lllm
16 11 lm
mir wl lm md dk
layer
4 27 w
5 26 wl
6 25 wl
7 24 wlk
8 23 lmk
9 21 lmdk
10>27 20 -1 nbq
11 17 hppP
12 16 hhppP
13 16 hppPP
14 16 pPPP
18 12 smd
21 9 smd
'''+END)
hand_(k,'''
1 5 wwww
2 3 wwwwwww
3 2 wwllllwwm
4 1 wwlllllllm
5 1 wlllllllllmm
6 1 wlmllmllmmd
7 1 wlmllmllmd
8 1 wlmllmllmd
9 2 m.llmlm
10 5 m.lm
mir wl lm md dk
layer
2 17 w
3 16 wl
4 15 lk
5>16 14 -1 nq
6 12 hpP
7 11 hppP
8 11 pPP
11 8 md
17 2 ld
''','''
3 2 wwww
4 1 wwwwwwm
5 1 wllllllm
6 1 wllllllm
7 1 wlmllmlm
8 1 wlmllmlm
9 1 wlmllmlm
10 1 wm.lm.d
11 4 m
flip 19 wl lm md dk
layer
2 9 w
3 9 wl
4 9 lk
5>23 9 0 nq
6 8 hppP
7 8 pppP
8 8 pPPP
14 9 md
24 9 ld
''')
k='SHADOW LANCE'
big_(k,'''
0 30 w
1 28 wl
2 26 wlm
3 24 wlmm
4 22 wlmmm
5 20 wllmmm
6 19 wllmmm
7 19 wlmmm
8 18 wlmmm
9 18 wlmm
10 17 wlmm
11 17 wlm
12 17 wl
14 9 wwwllll
15 12 lmmm
mirs wl lm md
layer
1>13 29 -1 p
layer
14>27 15 -1 nbq
17 12 lmd
20 9 pmd
24 5 lmd
27 2 lmd
28 1 mk
''')
hand_(k,'''
0 18 w
1 16 wl
2 14 wlm
3 13 wlm
4 12 wlm
5 11 wlm
6 11 wl
7 11 w
9 5 wwlll
10 7 mm
mir wl lm md
layer
0>8 19 -1 p
9>16 10 -1 nq
13 6 pd
17 2 md
''','''
0 9 wm
1 9 wm
2 8 wlmd
3 8 wppd
4 7 wlppmd
5 7 wlppmd
6 6 wllppmmd
7 6 wllppmmd
8 7 wlppmd
9 8 wppd
10 9 pp
11 6 wlllmmmd
12 5 wl
12 13 md
13 5 w
13 14 d
12>23 9 0 nq
20 9 pd
24 9 md
''')
k='TEMPEST COIL'
WD='%d 20 wwwwwl\n%d 16 dddd\n%d 15 wwwwwllllllm\n%d 15 llllmmm\n%d 22 dddd\n'
big_(k,'16>27 14 -1 nbq\n'+END+'layer\n5 21 nb\n16 16 nnbb\n17 17 bb\n'+''.join(WD%(y,y,y+1,y+2,y+2) for y in (6,9,12))+'''15 20 wwwl
15 16 dddd
layer
0 20 www
1 19 wwllm
2 18 wwlllmm
3 18 wlllmmd
4 19 llmmd
5 20 mdd
layer
1 15 hh
2 14 h
3 14 hh
4 13 h
5 12 hh
1 25 hh
2 27 h
3 27 hh
4 29 h
5 29 hh
8 11 h
9 12 h
10 11 h
9 29 h
10 28 h
11 29 h
''')
def coil(dx,sh): return sh+at('''
0 3 www
1 2 wwlm
2 2 llmmd
3 3 mmd
4 4 wwwwl
4 1 ddd
5 0 wwwwllllm
6 0 llmmm
6 5 ddd
7 4 wwwwl
7 1 ddd
8 0 wwwwllllm
9 0 llmmm
9 5 ddd
10 3 wwwl
layer
0 0 h
1 0 hh
2 0 h
0 8 h
1 7 hh
2 8 h
''',dx,0)
hand_(k,coil(8,SS%(10,9)),coil(5,SU%10))
k='EMBERSPLITTER'
CORE='''layer
10 17 rrrr
11 16 royyor
12 15 royhhyor
13 15 oyhhhhyo
14 15 oyhhhyyR
15 16 oyyyyoR
16 17 oooRR
'''
big_(k,'17>27 13 -1 nbq\n'+END+'''layer
0 17 www
1 14 wwwl
2 12 wwlll
3 11 wwllm
4 10 wwllm
5 10 wlllm
6 10 wlllm
7 10 wllllm
8 10 wlllllm
9 11 wllllllm
10 12 llllllmm
11 13 lllmmmm
12 14 mmmmm
5 19 w
6 18 wl
7 18 wl
8 18 wlm
9 18 llmm
mir wl lm md dk
'''+CORE)
hand_(k,SS%(11,8)+'''
0 11 ww
1 9 wwl
2 8 wlm
3 7 wlm
4 7 wlm
5 7 wllm
6 7 wlllm
7 8 llllm
8 9 mmm
3 13 w
4 13 l
mir wl lm md dk
layer
5 11 rrr
6 10 royyr
7 9 royhhoR
8 9 oyhhyoR
9 9 royyoR
10 10 RRRR
''',None)
hand_('COPPERHAND REVOLVER',None,'''
0 15 wk
1 14 wllk
2 13 wllmk
3 12 wllmdk
4 11 wllmd
5 10 wllmd
6 9 wllmd
7 9 llmd
layer
6 8 w
7 7 wlk
8 6 wlklm
9 5 wlklmkm
10 5 lklmkmd
11 6 lmkmd
12 7 kmd
13 8 d
layer
8 2 s
9 2 ss
10 3 ss
11 4 ss
12 5 sS
13 6 SS
12 11 S
13 11 S
14 10 S
layer
14 7 nbb
15 7 nbbq
16 8 nbbq
17 8 nbbbq
18 9 qqqq
''')
hand_('VOID PISTOL',None,'''
7 7 wl
8>12 6 -1 wlmmd
13 2 lmd
10 6 pp
1>7 14 -1 dmmmd
0 15 dmmm
layer
6>9 8 1 wlm
3>8 10 1 wlm
0>6 12 1 wlm
layer
0 18 pp
1 17 pkP
2 17 PP
layer
12 7 lmd
13 7 lmd
14 8 lmd
15 9 lmd
16 9 lmd
17 10 ddd
''')
hand_('VERDANT REPEATER',None,'''
1 8 wwwwll
2 7 wl
2 11 llmm
3 13 llm
4 14 lm
mir wl lm md
layer
3 7 s
4 8 s
5 8 s
6 9 s
7 9 s
8 10 s
mir ss
layer
2>15 16 -1 nbq
0 19 w
1 17 ww
14 2 nbb
15 2 nbq
16 1 nq
6 6 wl
7 5 lml
8 4 lmyml
9 3 lmymml
10 2 lmymmd
11 2 mymmd
12 2 mmmd
13 3 dd
7 3 y
9 1 y
layer
13 8 nb
14 8 nb
15 9 nb
16 10 nb
17 10 qq
''')
COG='''
0 8 yn
1 4 y
1 7 ynnn
1 13 n
2 5 ynnnnnnn
3 5 ynnnnnnb
4 5 nnnnnnnb
5 3 ynnnnqqnnbbb
6 3 nnnnnqqnnbbb
7 5 nnnnnnbb
8 5 nnnnnbbb
9 5 nnnnbbbb
10 4 n
10 7 nbbb
10 13 b
11 8 bb
'''
k='CLOCKWORK BLASTER'
hand_(k,'''
3>11 12 0 lm
3 14 wwwwww
4 14 mmmmmk
6 14 wwwwww
7 14 mmmmmk
9 14 wwwwww
10 14 mmmmmk
3 17 n
4 17 b
6 17 n
7 17 b
9 17 n
10 17 b
5 0 nn
6 0 nbn
7 0 nnnn
8 0 nbb
9 0 bb
layer
9 3 nb
10 3 nb
11 3 nb
12 2 nb
13 2 nb
14 1 qqq
layer
'''+at(COG,0,1),'''
0>5 17 -1 wm
0>4 13 -1 wm
4>8 17 -1 wm
2 11 nb
2 15 nb
6 15 nb
14 1 nn
15 1 nbn
16 2 nn
13 3 nb
layer
'''+at(COG,0,4)+'''
layer
13 8 nb
14 8 nb
15 9 nb
16 9 nb
17 10 qq
''')
N[k]=(31,over(n8.N[k][1],k,'9>14 9 0 nnnnnn\n9 14 b\n13 14 bb\n14 13 bbb\nlayer\n10 11 qq\n11 10 qyrq\n12 10 qrbq\n13 11 qq'))
H['EMBERSPLITTER']=(H['EMBERSPLITTER'][0],over(H['EMBERSPLITTER'][1],'EMBERSPLITTER','9 9 nq'))
if __name__=='__main__':
    ks=list(dict.fromkeys([*N,*H])); o=Image.new('RGB',(1240,len(ks)*210),(230,230,230)); bg=(70,84,112); sky=(104,164,216)
    from PIL import ImageDraw
    for i,k in enumerate(ks):
        x=0
        if k in N: o.paste(big(N[k][1],6,bg),(0,i*210))
        a,b=H[k]; o.paste(big(a,8,sky),(200,i*210)); o.paste(big(b,8,sky),(370,i*210))
        o.paste(big(a,2,sky),(540,i*210)); o.paste(big(b,2,sky),(590,i*210))
    o=o.crop((0,0,640,o.height)); n=(len(ks)+1)//2*210; q=Image.new('RGB',(1290,n)); q.paste(o.crop((0,0,640,n)),(0,0)); q.paste(o.crop((0,n,640,o.height)),(650,0)); q.save('m9.png')
