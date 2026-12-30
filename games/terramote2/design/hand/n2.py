"""Batch 1 again in the hard style, first half. Copper sword, steel broadsword and crimson edge are in sharp.py (B)."""
from pix import *
N={}
def w(name,o,p,r): N[name]=(o,draw(p,r))
w('GOLD SWORD',111,'k=481808 o=a05418 Y=d08c28 y=f8c840 w=fffcc0 r=d83020 R=801420 n=5c2c18 b=b06830','''
0 30 w
1 28 wy
2 26 wyyo
3 24 wyyrYo
4 23 wyyrYo
5>17 22 -1 wyyrRYo
18 9 wyyrRYo
19 10 yyRYo
20 11 yYo
layer
11 6 w
12 5 wy
13 4 wyy
14 3 wyyyy
15 4 oyyyY
16 5 ooyyY
17 7 wyyYo
18 8 wyyYo
19 9 yrrYo
20 9 yrRYo
21 11 YYo
mirs wy yY Yo ok rr RR
layer
18 9 yhY
19 9 yrrYo
20 9 yrRYo
21 10 YYo
layer
22 7 bn
23 6 nb
24 5 bn
25 4 nb
26 3 bn
27 0 w.wy
28 0 wyyY
29 1 yYYo
30 1 ooo
'''.replace('yhY','yyY'))
w('IRON LONGBLADE',2,'k=10142c d=3a4668 m=7088b0 l=b4c8e0 w=ffffff r=f03038 R=981830 p=ff9898 n=481020','''
0 30 w
1>17 28 -1 wlm
2 29 d
layer
15 5 w
16 5 wl
17 6 wlm
18 7 wlm
19 8 lm
mirs wl lm md
layer
16 13 prR
17 11 pprrR
18 10 prrrRn
19 9 prrrRn
20 8 prrrRn
21 7 prrrRn
22 7 rrrRn
23 7 rRn
24 5 kdk
25 4 mdk
26 3 kdk
27 2 mdk
28 1 wmk
29 0 wmk
30 0 lk
''')
w('ROSE REAVER',4,'k=581050 d=a82890 m=f050c0 l=ff9ce0 w=fff0ff y=ffe868 Y=c09028 h=fffcd0 n=6c2860 p=c070c0','''
0 30 w
1 29 wm
2 28 wlm
3 26 wlllm
4 24 wllllmd
5 21 wwlllmmdk
6 20 wlllmmddk
7 19 wlllmmdk
8 18 wlllmmdk
9 17 wlllmddk
10 16 wlllmdk
11 15 wlllmdk
12 14 wllmddk
13 13 wllmdk
14 12 wllmdk
15 11 wllmdk
16 10 wllmdk
17 9 wllmdk
18 9 llmdk
19 10 mdk
layer
11 6 h
12 5 hy
13 4 hyy
14 4 hyyY
15 4 hyyY
16 4 hyyyY
17 5 hyyyYY
18 5 hyyyyyY
19 6 yyyyyY
20 7 YyyyY
21 9 YY
mirs hy yY Yn
layer
18 9 hyy
19 9 yyy
20 9 yyY
layer
22 7 pn
23 6 np
24 5 pn
25 4 np
26 3 pn
27 2 np
28 1 wl
29 0 wlmd
30 1 md
''')
w('BRONZE EDGE',28,'k=2c1410 d=6c3820 D=8c4c28 l=d08850 w=ffdcac n=3c2018 b=885030 h=fff4d8','''
0 30 w
1 28 wl
2 26 wllk
3 24 wlldDk
4 23 wlldDk
5>17 22 -1 wlldDDk
18 9 lllDDDk
layer
12 8 w
13 7 wl
14 6 wlll
15 5 wlllll
16 6 lllllll
17 7 lllllDD
18 8 lllllDDD
19 9 llllDDDD
20 10 lllDDDDD
21 11 llDDDDDDk
22 12 lDDDDDdk
23 13 DDDDdk
24 14 DDdk
25 15 dk
26 15 .
layer
15 8 h
18 11 h
18 12 d
21 15 h
21 16 d
layer
21 8 bn
22 7 bbn
23 6 nnn
24 5 bbn
25 4 bbn
26 3 nnn
27 2 bbn
layer
25 0 ww
26 0 wll
27 0 wllD
28 1 llDk
29 2 lDDk
30 3 DDk
31 4 k
''')
w('EMERALD SABER',32,'k=102838 m=7890a8 l=c8d8e4 w=ffffff t=30b0b0 T=186078 c=a0f0e8 g=38a848 G=185030 h=b0f090 r=a02838 R=581428 s=a8a898 S=605c58','''
2 29 ww
3 26 wwwlm
4 24 wwwllm
5 22 wwwlllm
6 21 wwwllmk
7 19 wwwlllmk
8 18 wwlllmk
9 17 cwllmk
10 16 cctlmk
11 15 ccttTk
12 14 ccttTk
13 13 ccttTk
14 12 ccttTk
15 12 hcttTk
16 11 hhgtTk
17 11 hggGTk
18 10 hggGk
19 10 hggGk
20 10 ggGk
21 10 gGk
layer
14 5 w
15 4 wss
16 5 ssS
17 6 Sws
18 7 wsS
19 8 wsS
20 8 swS
21 9 swsS
22 10 SssS
23 11 SssS
24 12 SsS
25 13 SsS
26 13 sS
27 12 sS
28 10 ssS
29 7 sssS
30 3 ssssS
31 3 SSSS
layer
22 7 rR
23 6 rrR
24 5 rRR
25 4 rrR
26 3 rRR
27 2 rrR
28 1 wsR
29 1 sssS
30 1 SssS
31 2 .
''')
w('FROST CLEAVER',40,'k=182030 d=48546c s=74849c l=a4b4c4 w=ffffff c=a0fcf8 C=48c0d8 B=2070a0 r=f03848 R=88182c p=ffd0d0','''
0 26 wwwww
1 25 wccccC
2 24 wccccCB
3 23 wlccCCBB
4 22 wllcCCBBk
5 21 wllssCBBk
6 20 wllsssBBk
7>16 19 -1 wllsssddk
17 9 wllsssddk
18 9 llsssddk
19 10 ssddddk
20 11 dddk
layer
8 21 k
9 20 k
14 17 k
15 16 kk
layer
10 4 p
11 4 pr
12 4 prr
13 4 prrR
14 5 rrRl
15 6 RRlls
16 7 kllls
17 8 lls
18 8 lls
19 8 lss
mirs pr rR Rk ls sd dk
layer
18 9 pprR
19 9 prrRk
20 9 rrRRk
21 10 RRk
22 7 sd
23 6 kk
24 5 sd
25 4 kk
26 3 sd
27 2 kk
28 0 wls
29 0 lsk
30 0 .dk
''')
w('VENOM BLADE',42,'k=083028 t=30d088 g=18905c G=0c5040 y=f8f848 Y=90b820 w=e8ffb0 o=f08838 O=8c3c18 h=ffd090 f=ffffff n=582818','''
0 30 y
1 29 yy
2 27 tgyY
3 26 tgyY
4 25 tgGyY
5 24 tgGyyY
6 23 tgGyyY
7 21 ttgGyyY
8 19 ttggGyyY
9 18 tggGGyY
10 17 tggGyY
11 16 tggGyyY
12 16 tgGyyY
13 15 tgGyyY
14 13 ttgGyyY
15 11 ttggGyyY
16 10 tggGGyY
17 9 tggGyY
18 9 tgGyyY
19 9 ggGyY
20 10 GyyY
21 11 yY
layer
15 6 hhh
16 4 hhooo
17 3 hoooooo
18 3 hoO.ooo
19 2 hoO...oo
20 2 hoO
21 2 hO
22 2 f
23 2 f
mirs ho oO On ff
layer
18 8 hoO
19 7 hoyoO
20 7 ooyoO
21 8 oOO
22 7 on
23 6 no
24 5 on
25 4 no
26 3 on
27 2 no
28 1 ho
29 0 hooO
30 1 OO
''')
w('INFERNO BLADE',45,'k=3c1010 r=b81c10 R=e84010 o=ff8c18 y=ffd038 w=fffcc8 g=f0a830 G=8c4818 h=ffe8a0 n=5c2420','''
0 30 y
1 28 oy
2 27 oy
3 25 oyy
4 24 oyw
5 22 Royw
6 21 Royww
7 19 Rooyww
8 17 Rooyyww
9 15 Roooyyyw
10 14 Rooyyyyww
11 13 Rooyyyyyww
12 12 Rooyyyyyww
13 12 Rooyyyyw
14 11 Roooyyyyw
15 11 RRoooyyy
16 11 .RRoooy
17 12 RRooo
18 12 Roo
mirs yy oR Rr ww
layer
5 15 R
6 14 Ro
7 14 oo
8 14 Roo
9 14 ooo
10 13 R
mirs oR Rr
layer
12 7 h
13 6 hg
14 6 hg
15 6 hgG
16 6 hggG
17 7 hggG
18 7 hgggG
19 8 hgggG
20 8 ggggG
21 9 GGG
mirs hg gG Gk
layer
18 10 hhg
19 9 hyyg
20 9 gyygG
21 10 gGG
22 7 gn
23 6 nn
24 5 gn
25 4 nn
26 3 gn
27 2 nn
28 1 hg
29 0 hggG
30 1 GG
''')
w('EMBER SABER',47,'k=2c1010 r=8c1c10 R=d04010 o=ff8818 y=ffc830 w=fff8b0 n=4c1c14','''
0 30 w
1 28 wy
2 26 wyyR
3 24 wyyyyoR
4 22 wyyyyyoRr
5 21 wyyo..yoRr
6>15 20 -1 wyo....yRr
16 10 wyo...yoRr
17 9 wyyo.yooRr
18 9 yyooooRRr
19 10 oooRRr
20 11 rrrr
layer
14 6 w
15 5 wy
16 5 wyo
17 5 yoR
18 6 yoRR
19 7 oRRo
20 5 wyoRrR
21 5 oR.rRr
mirs wy yo oR Rr rk
layer
19 9 yoR
20 9 oRr
21 9 Rr
layer
22 7 or
23 6 nn
24 5 yo
25 4 nn
26 3 or
27 2 nn
28 1 wy
29 0 wyoR
30 0 oRr
''')
