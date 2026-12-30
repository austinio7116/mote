"""Batch 1a at the size in the hand, drawn by hand: D slanted 20x20 (axis x+y=19), U upright 20x26."""
from pix import *
H={}
def d(name,p,D,U=None): H[name]=(draw(p,D,20,20), draw(p,U,20,26) if U else None)
d('COPPER SWORD','k=481c1c d=9c4830 l=ec9860 w=ffe8c0 g=60b090 G=2c6c60 q=143c3c j=b0f0d0 b=885838 n=3c2018','''
0 19 w
1 17 wl
2 15 wlld
3>11 14 -1 wlldk
12 6 ldk
layer
9 1 jjjj
10 2 ggggG
11 4 jgG
12 5 jgG
13 6 gGG
14 7 GGG
15 8 GG
16 9 Gq
17 9 q
layer
14 4 bb
15 3 nn
16 2 bb
17 1 nn
18 0 jg
19 0 gG
''','''
0 8 w
1 8 wd
2>15 7 0 wldk
layer
16 4 jgggGGGG
17 3 jggGggGGGq
18 2 jgG......GGq
19 1 jg..........Gq
layer
18 8 bn
19 8 nb
20 8 bn
21 8 nb
22 8 bn
23 8 nb
24 7 jggG
25 8 GG
''')
d('GOLD SWORD','k=481808 o=a05418 Y=d08c28 y=f8c840 w=fffcc0 r=d83020 R=801420 n=5c2c18 b=b06830','''
0 19 w
1 17 wy
2 15 wyrY
3>12 14 -1 wyrYo
layer
7 3 w
8 2 wyy
9 1 wyyy
10 3 yyY
11 4 yyY
12 5 yrr
mirs wy yY Yo rR
layer
13 5 yrR
14 4 bn
15 3 nb
16 2 bn
17 0 w.y
18 0 yyY
19 1 oo
''','''
0 9 w
1 8 wyo
2>16 8 0 wrY
2>16 7 0 w
2>16 8 0 yrYo
layer
14 2 w
15 2 yyy
16 2 yyyyyyyy
17 2 yYYYYyrr
18 2 yYY
19 2 Y
mirv 9 wy yY Yo rR
layer
16 11 .
18 8 yrY
19 8 bn
20 8 nb
21 8 bn
22 8 nb
23 7 y.yY
24 7 yyYY
25 7 oooo
''')
d('IRON LONGBLADE','k=10142c d=3a4668 m=7088b0 l=b4c8e0 w=ffffff r=f03038 R=981830 p=ff9898 n=481020','''
0 19 w
1>10 17 -1 wm
layer
10 7 prR
11 6 prrR
12 5 prrRn
13 5 rrRn
14 5 rRn
layer
9 3 w
10 4 l
11 5 m
14 8 m
15 9 m
16 10 d
layer
15 3 kd
16 2 mk
17 1 kd
18 0 wm
19 0 l
''','''
0 9 w
1>14 9 0 wm
layer
14 9 pR
15 8 prrR
16 8 prrR
17 8 prrR
18 8 prrR
19 9 rR
16 5 wll
17 6 l
16 12 mmd
17 13 d
layer
20 9 kd
21 9 mk
22 9 kd
23 9 mk
24 9 wm
25 9 l
''')
d('ROSE REAVER','k=581050 d=a82890 m=f050c0 l=ff9ce0 w=fff0ff y=ffe868 Y=c09028 h=fffcd0 n=6c2860 p=c070c0','''
0 18 ww
1 16 wllm
2 14 wlllmd
3 12 wwllmmd
4 11 wllmmdk
5 10 wllmdk
6 10 wlmdk
7 9 wlmdk
8 9 wlmd
9 8 wlmd
10 7 wlmd
11 7 lmd
12 7 md
layer
7 3 h
8 2 hy
9 2 hyY
10 2 hyyY
11 3 hyyY
12 4 yyyY
13 5 yyYY
mirs hy yY Yn
layer
14 4 pn
15 3 np
16 2 pn
17 1 np
18 0 wm
19 0 m
''','''
0 11 w
1 10 wm
2 9 wlmd
3 8 wllmd
4 8 wllmd
5 7 wllmmd
6 7 wllmmd
7 7 wllmdk
8 7 wllmdk
9 7 wllmd
10 7 wlmdk
11>16 7 0 wlmd
layer
13 2 h
14 2 hy
15 2 hyy
16 3 hyyy
17 4 hyyyyy
18 6 yYYY
mirv 9 hy yY Yn
layer
17 9 yY
19 8 pn
20 8 np
21 8 pn
22 8 np
23 8 pn
24 7 wlmd
25 8 md
''')
d('BRONZE EDGE','k=2c1410 d=6c3820 D=8c4c28 l=d08850 w=ffdcac n=3c2018 b=885030 h=fff4d8','''
0 19 w
1 17 wl
2 15 wllD
3>11 14 -1 wllDk
layer
7 4 w
8 3 wll
9 2 wllll
10 3 lllll
11 4 llllD
12 5 lllDD
13 6 llDDD
14 7 lDDDDk
15 8 DDDDk
16 9 DDk
17 10 k
10 4 h
12 7 h
14 9 h
layer
14 4 bbn
15 3 nn
16 2 bbn
layer
15 0 w
16 0 wl
17 0 lbn
18 1 lD
19 2 Dk
''','''
0 9 w
1 8 wlk
2 7 wllDk
3>14 7 0 wllDk
layer
14 3 wwwwwwwwwwwww
15 3 lllllllDDDDDk
16 3 lhlllhlDDhDDk
17 3 DDDDDDDDDDDDk
layer
18 8 bbn
19 8 nnn
20 8 bbn
21 8 nnn
22 8 bbn
23 5 wwwllDDDk
24 5 lllDDDDDk
''')
d('EMERALD SABER','k=102838 m=7890a8 l=c8d8e4 w=ffffff t=30b0b0 T=186078 c=a0f0e8 g=38a848 G=185030 h=b0f090 r=a02838 R=581428 s=c8c8b8 S=605c58','''
1 17 www
2 14 wwwlm
3 12 wwllm
4 11 wwlm
5 10 wwlm
6 9 ctTk
7 8 ctTk
8 8 ctTk
9 7 ctTk
10 7 hgGk
11 6 hgGk
12 6 hgGk
13 6 gGk
layer
9 3 ss
10 3 sS
11 4 ss
12 5 ss
13 6 ss
14 7 ss
15 8 sS
16 7 sS
17 5 ssS
18 2 sssS
layer
14 4 rR
15 3 rR
16 2 rR
17 1 rR
18 0 ssS
19 1 S
''','''
0 11 w
1 9 wwm
2 8 wwlm
3 7 wwlm
4 7 wllm
5 6 wllm
6 6 wllm
7 6 ctTk
8 6 ctTk
9 6 ctTk
10 6 ctTk
11 6 ctTk
12 7 ctTk
13 7 hgGk
14 7 hgGk
15 7 hgGk
16 8 hgGk
layer
17 4 sssssssss
18 4 S.......ssS
19 8 rR...ss
20 8 rR....s
21 8 rR....s
22 8 rR...sS
23 8 rR..ss
24 8 ssssS
25 8 SS
''')
d('STEEL BROADSWORD','k=10142c d=3a4668 l=b4c4d8 w=ffffff B=a06c40 b=40281c r=f03840 R=88182c p=ffc8b8 g=d8a850 G=7c5428 h=ffe8a8 q=382414','''
0 19 w
1 17 wl
2 15 wllk
3>9 14 -1 wlBdk
10 7 prBdk
11 6 prRdk
12 6 rRk
layer
6 4 h
7 4 hg
8 3 hgG
9 1 hhhgG
10 2 gggG
11 4 hgG
12 5 hgG
13 6 gGG
14 7 gGGGGG
15 8 GGGGq
16 8 GgGq
17 9 G.q
layer
14 4 Bb
15 3 bB
16 2 Bb
17 1 bB
18 0 hg
19 0 gG
''','''
0 9 w
1 8 wdk
2>14 8 0 wBdk
2>14 7 0 wlBdk
2 7 .wdk.
15 7 lprdk
16 7 lrRdk
17 8 rRk
layer
14 1 h
15 2 hg....
16 1 hhggg
17 3 gggggggGGGGGG
18 3 GgG.GGGG.GGq
19 2 g............q
14 17 g
15 15 gG
16 13 gGGGG
layer
19 8 Bb
20 8 bB
21 8 Bb
22 8 bB
23 8 Bb
24 7 hggG
25 7 GGGq
''')
d('FROST CLEAVER','k=182030 d=48546c s=74849c l=a4b4c4 w=ffffff c=a0fcf8 C=48c0d8 B=2070a0 r=f03848 R=88182c p=ffd0d0','''
0 17 www
1 15 wccCC
2 14 wlcCCB
3 13 wllsCBk
4>11 12 -1 wllssdk
12 6 ssddk
layer
7 2 p
8 2 pr
9 2 prr
10 3 rRl
11 4 lls
12 5 prR
13 5 rrR
14 6 RRk
12 7 sddk
13 8 ddk
14 9 dkr
15 10 rrR
16 11 rRR
17 13 R
layer
14 4 sd
15 3 kk
16 2 sd
17 0 w.k
18 0 lk
19 1 .
19 0 k
''','''
0 9 w
1 8 wcC
2 7 wccCB
3 6 wlcCCBk
4 6 wllCBdk
5>15 6 0 wllsddk
layer
12 2 p
13 2 pr
14 2 prr
15 3 rRll
16 5 lllpprRddk
17 6 lsprrRdk
18 8 rRRk
12 16 r
13 15 rR
14 14 rrR
15 13 dRR
layer
19 9 sd
20 9 kk
21 9 sd
22 9 kk
23 9 sd
24 7 wl..dk
25 7 l....k
''')
d('VENOM BLADE','k=083028 t=30d088 g=18905c G=0c5040 y=f8f848 Y=90b820 w=e8ffb0 o=f08838 O=8c3c18 h=ffd090 f=ffffff n=582818','''
0 19 y
1 17 tgY
2 16 tGyY
3 16 tGyY
4 15 tgGyY
5 13 ttgGyY
6 11 ttgGyY
7 10 tgGyY
8 9 tGyY
9 9 tGyY
10 8 tgGyY
11 6 ttGyY
12 6 tGyY
13 7 yY
layer
9 3 hh
10 2 hooo
11 1 hoOoo
12 1 oO.ooo
13 1 oO..oO
14 1 f
14 7 OO
15 8 OOO
16 9 oO
17 8 oO
18 5 fooO
layer
14 4 on
15 3 no
16 2 on
17 1 no
18 0 ho
19 0 oO
''','''
0 9 y
1 9 gy
2 8 tGyY
3 8 tGyY
4 7 tgGyY
5 7 tGyY
6 6 tgGyY
7 6 tGyY
8 6 tgGyY
9 7 tGyY
10 7 tgGyY
11 8 tGyY
12 8 tgGyY
13 7 tgGyY
14 7 tGyY
15 6 tgGyY
16 6 tGyY
layer
16 3 hho
17 2 hoooooooooOO
18 1 hoO...oooO..OOO
19 1 oO..........OOO
20 1 oO...........OO
21 1 f............f
17 14 O
layer
19 8 on
20 8 no
21 8 on
22 8 no
23 8 on
24 7 hooO
25 7 OOOO
''')
d('INFERNO BLADE','r=b81c10 R=e84010 o=ff8c18 y=ffd038 w=fffcc8 g=f0a830 G=8c4818 h=ffe8a0 n=5c2420','''
0 19 y
1 17 oy
2 16 oy
3 14 oyw
4 13 oyw
5 11 Royyw
6 10 Royyw
7 8 Rooyyw
8 7 Rooyyyw
9 7 Rooyyyw
10 7 Rooyyy
11 7 Rooyy
12 7 Roo
mir yy oR Rr ww
layer
3 9 R
4 8 Ro
5 8 oo
6 8 Ro
mir oR Rr
layer
7 4 h
8 3 hg
9 3 hg
10 3 hgg
11 4 hgg
12 5 hggG
13 6 gG
mirs hg gG
layer
14 4 gn
15 3 nn
16 2 gn
17 1 nn
18 0 hg
19 0 gG
''','''
0 9 y
1 9 yo
2 8 owo
3 8 ywo
4 7 oywyR
5 7 oywyR
6 6 RoywyoR
7 5 RoyywyyoR
8 5 RoyywyyoR
9 4 RooyywyyooR
10 4 RooyywyyooR
11 4 RoooyyyooRr
12 5 RooooooRr
13 6 RoooRRr
14 7 RRRR
layer
5 4 R
6 4 o
7 4 o
8 3 R
4 14 R
5 14 o
6 13 oR
7 14 R
8 14 r
layer
13 3 h
14 3 hg
15 3 hgg
16 4 hggg
17 5 hgggg
18 7 GGG
mirv 9 hg gG
layer
19 8 gn
20 8 nn
21 8 gn
22 8 nn
23 8 gn
24 7 hggG
25 8 GG
''')
d('EMBER SABER','k=2c1010 r=8c1c10 R=d04010 o=ff8818 y=ffc830 w=fff8b0 n=4c1c14','''
0 19 w
1 17 wy
2 15 wyoR
3 14 wyyoR
4 12 wyo.oR
5 11 wo..oR
6>10 10 -1 wo..oR
11 6 wo.oR
12 6 yooR
13 7 oR
layer
9 3 w
10 3 yo
11 4 yo
12 4 yoo
13 5 oR
14 6 oRo
15 7 RR
16 8 RyR
14 9 R
layer
14 4 on
15 3 nn
16 2 on
17 1 nn
18 0 wo
19 0 o
''','''
0 9 w
1 8 wy
2 7 wyoR
3 6 wyyooR
4>14 6 0 wo..oR
15 6 wyooRR
layer
14 3 w
15 3 yo
16 3 oyyyooooRRr
17 5 ooooRRRR
18 5 y..RR..r
15 13 oR
14 14 o
layer
19 8 on
20 8 nn
21 8 on
22 8 nn
23 8 on
24 7 wyoR
25 8 oR
''')
d('CRIMSON EDGE','k=480c24 d=a01c3c l=f06080 w=ffe0e0 g=e0b058 G=7c5030 h=fff4b8 b=903038 n=401020','''
0 19 w
1 17 wl
2 15 wlld
3 14 wlldk
4 13 wlldk
5 12 wlldk
6 11 wldk
7 10 wlldk
8 9 wlldk
9 8 wldk
10 7 wlldk
11 6 wlldk
12 6 ldk
layer
7 4 h
8 4 hg
9 4 hg
10 4 hg
11 4 hgg
12 4 hgG
13 5 gGG
14 6 gGGGG
15 8 GGGGG
layer
14 4 nb
15 3 bn
16 2 nb
17 1 bn
18 0 hg
19 0 gG
''','''
0 9 w
1 8 wdk
2 7 wldk
3 7 wldk
4 7 wldk
5 7 wldk
6 7 wlk
7 7 wldk
8 7 wldk
9 7 wldk
10 7 wldk
11 7 wlk
12>16 7 0 wldk
layer
12 3 h
13 3 hg
14 3 hg
15 4 hg
16 4 hggg
17 5 hggggGGGG
18 7 gGGGG
16 11 gGGG
15 13 gG
14 14 gG
13 14 gG
12 15 G
layer
19 8 nb
20 8 bn
21 8 nb
22 8 bn
23 8 nb
24 7 hggG
25 8 GG
''')
