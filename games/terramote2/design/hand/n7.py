"""Batch 4 in the hard style: fourteen rods, wands and scepters. Each head says what the spell does."""
from pix import *
N={}
SH='''
layer
%d>27 %d -1 nbq
27 3 lmd
28 2 mdk
'''
def w(name,o,p,r,top=None): N[name]=(o,draw(p,((SH%(top,30-top)).strip()+'\nlayer\n' if top else '')+r.strip('\n')))
# a world with a ring: cosmos
w('NEBULA ROD',26,'k=140828 d=382090 m=6444d4 l=a898ff w=f4f4ff p=ff70d0 P=b83890 c=90f0ff C=3088c0 n=6858b8 b=402c88 q=201050','''
3 18 lllll
4 16 llwwllmmm
5 15 llwwllmmmmd
6 15 lwwpppppmmd
7 14 llpppppppPmdd
8 14 lllpPmmmmpPdd
9 14 lmmmmmmmppPmd
10 14 lmwmmmpppPmdd
11 14 mmmmpppPmmddd
12 15 mpppPmmwddd
13 15 dmmmmmmdddk
14 16 ddmmddddk
15 18 ddddk
layer
16 8 cccc
15 12 cccc
14 15 cccc
13 18 cccc
12 21 ccc
11 23 ccc
10 25 ccc
9 27 cc
8 28 cc
7 29 cc
6 29 cc
5 29 cc
4 28 cC
3 27 CC
4 25 CCC
15 8 CC
14 8 CC
13 9 CC
12 11 CCC
1 14 w
2 27 w
17 21 c
''',16)
# talons shut round a burning eye
w('DOOMBRINGER WAND',38,'k=180410 d=481040 m=8c2c70 l=d068a8 w=ffd8f0 r=d02020 R=801018 o=ff8020 y=ffe040 n=703058 b=481c40 q=240c20','''
1 20 w
2 17 wwl
3 15 wwll
4 14 wllm
5 13 wllm
6 13 wlm
7 12 wllm
8 12 wllmd
9 12 wllmmd
10 13 wllmmd
11 13 wllmmmd
12 14 llmmmmd
13 15 lmmmmmd
9 9 ww
10 10 wwl
11 11 wwl
3 11 w
4 11 wl
5 12 l
mir wl lm md dk
layer
5 20 rrrrr
6 19 roooooR
7 18 rooyyyooR
8 18 royykyyoR
9 18 royykyyoR
10 18 royykyyoR
11 18 rooyyyooR
12 19 RooooRR
13 20 RRRR
''',15)
# a scallop shell and its pearl
w('TIDE SCEPTER',23,'k=082840 d=105880 m=2090c0 l=60d8f0 w=f0ffff h=ffffff P=c0b8d8 g=a0f060 G=409030 n=a8a8c0 b=686888 q=383850','''
1 17 www
1 21 wwww
2 15 wwwllwwllwwww
3 14 wldlldllldlldlm
4 13 wlldlldllldlldllm
5 13 wlldlldllldlldllm
6 13 mlldlldllldlldlmm
7 14 mlldldllldldlmm
8 15 mldlldldlldmm
9 16 mldldldldmm
10 17 mdldldldm
11 18 mdldldm
12 19 mdldm
12 17 gg
12 24 gG
13 17 ggwhhhPGG
14 18 ghhhhPG
15 18 GhhPPG
16 17 GGPPG
17 17 GG
''',14)
# a shaft of light splitting a black stone
w('SHADOWBEAM STAFF',57,'k=08040c d=241430 m=483058 l=9070a8 w=ffffff p=f850f0 P=8820a0 n=884880 b=582858 q=2c1430','''
1 21 l
2 19 lmd
3 18 lmmd
4 17 lmmmd
5 16 lmmmdk
6 15 lmmmdk
7 14 lmmmddk
8 14 lmmddk
9 13 lmmmdk
10 13 lmmddk
11 14 lmddk
12 15 lddk
13 16 dk
7 10 l
8 10 md
9 11 k
2 14 l
3 14 md
mir lm md dk kk
layer
0 30 pw
1>16 29 -1 pwp
layer
16 14 Ppp
17 13 Pp
''',17)
# a halo between two white wings
w('RADIANT SCEPTER',70,'k=483818 d=8890a8 m=b8c0d0 l=e0e8f0 w=ffffff y=ffd848 h=fff8c0 o=d08818 n=d8a038 b=986018 q=503008','''
6 11 www
7 9 wwllll
8 7 wwwlllll
9 8 wwllllllm
10 6 wwwwllllllm
11 7 wwlllllllmm
12 9 wwwlllllmm
13 9 wwwllllmm
14 12 wwlllmm
15 14 llmm
mir ww lm md
layer
1 19 yyyyy
2 17 yhhyyyyyo
3 16 yhy
3 23 yoo
4 15 yhy
4 25 yo
5 15 yh
5 25 yyo
6 14 yhy
6 26 yo
7 14 yh
7 26 yo
8 14 yh
8 26 yo
9 14 yy
9 26 yo
10 15 yy
10 25 yo
11 15 yyo
11 24 yoo
12 16 yyo
12 23 yoo
13 17 yyoooooo
14 19 ooooo
layer
4 20 w
5 20 w
6 20 w
7 18 wwwww
8 17 wwwhwww
9 19 www
10 20 w
11 20 w
''',16)
# white light in, a rainbow out
w('PRISM SCEPTER',73,'k=103830 d=387888 m=68b8b8 l=a8f0e8 w=ffffff c=d8fff8 r=ff4050 o=ff9830 y=fff050 g=50e860 u=40a0ff v=a058f8 n=a09848 b=686828 q=343818','''
3 23 rrrrrrr
4 24 rrrrrrr
5 24 ooooooo
6 24 ooooooo
7 25 yyyyyy
8 25 yyyyyy
9 25 gggggg
10 26 ggggg
11 26 uuuuu
12 27 uuuu
13 27 vvvv
14 28 vvv
layer
8 8 wwwwwwww
9 7 wwwwwwwww
layer
0 20 w
1 20 wd
2 19 wld
3 19 wcmd
4 18 wclmd
5 18 wcclmd
6 17 wccllmd
7 17 wccclmdd
8 16 wccclllmdd
9 16 wcccclllmdd
10 15 wccclllllmmdd
11 15 wcccllllllmmdd
12 14 wcccllllllmmmdd
13 14 wllllllllmmmmdd
14 13 wmmmmmmmmmmmmddd
15 13 dddddddddddddddd
layer
16 15 bnnb
''',17)
# a cluster broken out of the rock
w('AMETHYST ROD',74,'k=180c28 d=502090 m=8c48d0 l=c890f8 w=fcecff s=787088 S=484058 n=8060b0 b=503878 q=281c40 o=ffa030','''
0 21 w
1 20 wlm
2 19 wllmd
3>12 19 0 wllmd
layer
4 14 w
5 13 wlm
6 12 wllmd
7 12 wllmd
8 13 wllmd
9 13 wllmd
10 14 wllmd
11 14 wllmd
12 15 wllmd
layer
5 28 w
6 27 wlm
7 26 wlmd
8 26 wlmd
9 25 wlmd
10 25 wlmd
11 24 wlmd
12 24 lmd
layer
9 23 w
10 22 wl
11 22 lm
layer
12 14 s
13 14 ssllssssSSmS
14 15 sssssSSSSSk
15 15 sSSSSSSkkk
16 15 SSSSkk
12 27 S
''',16)
# a lantern with an ember in it, swinging from a crook
w('EMBERFLAME STAFF',77,'k=1c100c s=a89080 S=605048 r=c03010 o=ff7818 y=ffc838 h=fffcd0 n=c08038 b=885020 q=482810 l=c89048 m=885020 d=482810','''
16>27 14 -1 nbq
27 3 lmd
28 2 mdk
3>15 15 0 nbq
15 15 nbb
1 17 nnnnnnnn
2 16 nbbbbbbbbb
3 16 nbq
3 24 bbq
4 25 s
layer
5 24 sss
6 23 ssSSk
7 22 sssSSSk
8 21 sssssSSSk
9 21 sroyyyorS
10 21 soyhhhyoS
11 21 soyhhhyoS
12 21 soyhhhyoS
13 21 soyyhyyoS
14 21 srooyoorS
15 21 ssssSSSSk
16 22 sSSSSSk
17 24 skk
layer
6 28 o
9 19 o
12 30 y
4 29 y
14 19 y
''')
# the flower and its two black berries
w('NIGHTSHADE WAND',78,'k=0c0818 d=382070 m=6038a8 l=a080f0 w=ecdcff y=ffd830 h=fffcc0 Y=c08010 g=58a040 G=285828 v=201838 n=587048 b=385030 q=182818','''
16>27 14 -1 nbq
27 3 gGq
28 2 Gqk
20 9 gg
19 8 g
layer
13 8 ggg
14 8 gGGGG
15 9 gGGGGG
16 12 GGGG
layer
0 21 w
1 20 wlm
2 19 wllmd
3 18 wlllmmd
4 18 wlllmmd
3 11 www
4 11 wllll
5 12 wllllm
6 13 wlllllm
7 14 wlllll
3 29 ww
4 26 wllm
5 25 wllmd
6 24 llmmd
7 23 lmmmd
5 18 lllmmmm
6 19 lymmm
7 19 yyyyy
8 16 lllyhhyyYmmd
9 17 llyhyyYYmd
10 17 wllyyYYmmd
11 16 wlllmYmmmd
12 15 wllld
12 22 lmmmd
13 15 wlld
13 23 lmmd
14 14 wll
14 24 lmmd
15 14 wl
15 26 md
16 13 w
16 27 d
layer
14 19 G
15 19 G
15 21 G
16 18 vv
17 17 vwvv
18 17 vvvk
19 18 kk
16 22 vv
17 21 vwvv
18 21 vvvk
19 22 kk
''')
# everything goes round and in
w('VORTEX WAND',89,'k=180828 d=581888 m=9838d0 l=d880ff w=ffe8ff h=80ffff H=30a0c0 p=ff80f0 n=b050e0 q=581888','''
0 17 wwwwww
1 15 wwwllllllm
2 13 wwllmmmmmmmmm
3 12 wllmm
3 23 mmmmd
4 11 wllm
4 25 mmmd
5 11 wlm
5 18 wwlll
5 26 mmd
6 10 wlm
6 16 wwllmmmmm
6 27 mmd
7 10 wlm
7 15 wllm
7 23 mmd
7 27 mmd
8 10 wlm
8 15 wlm
8 24 md
8 27 mmd
9 10 wlm
9 15 wlm
9 19 hhh
9 24 md
9 27 mmd
10 10 wlm
10 15 wlm
10 18 hwh
10 23 mmd
10 27 mmd
11 10 wlm
11 15 wllm
11 19 hhmmmd
11 27 md
12 11 wlm
12 16 wllm
12 26 mmd
13 11 wlm
13 17 lllmm
13 24 mmmd
14 11 wllm
14 18 lmmmmmmdd
15 11 wllm
15 20 mmddd
16 11 wllm
17 11 wllm
18>26 10 -1 wlmd
27 2 lmd
28 1 md
0 27 h
2 30 p
15 29 h
18 23 p
''')
# a wave about to break
w('TIDECALLER WAND',90,'k=082040 d=1040a0 m=2080d8 l=60c8f8 w=ffffff c=40a8f0 C=1860c0 n=f0b840 b=b07820 q=603c10','''
1 17 wwwwwww
2 14 wwwwwwwwwwww
3 12 wwlllwwwwwwwwww
4 11 wllllllllwwwwwww
5 11 wlllccccCCdwwwww
6 10 wllccccCCd
6 23 wwww
7 10 wllcccCCd
7 24 www
8 10 wllccCCd
8 24 ww
9 10 wllccCCd
9 25 w
10 10 wllccCCd
10 28 w
11 10 wllccCCCd
11 23 w
12 11 wllccCCCd
13 11 wllcccCCCdd
13 27 w
14 12 wllccccCCCCdddddd
15 13 wllccccccCCCCCCCdd
16 14 wllllccwwccCCwCCd
17 16 CCCCCCCCCCCCC
layer
15 11 nn
16 11 nnbb
17 11 nnbbbb
18 11 nbbb
4 29 w
0 25 w
''',18)
# a coil that throws lightning
w('TEMPEST COIL',96,'k=0c1838 d=284890 m=4c80d0 l=90c8f8 w=f4ffff h=fff880 H=e8b830 n=7888b8 b=485888 q=242c50','''
9>16 21 -1 nbq
layer
9>16 9 1 www
6>13 12 1 www
3>10 15 1 www
10>16 9 1 ll
7>13 12 1 ll
4>10 15 1 ll
11>16 9 1 mm
8>13 12 1 mm
5>10 15 1 mm
mir ww ld md
layer
1 25 www
2 24 wlllm
3 23 wlwwllm
4 23 wlwllmm
5 23 llllmmd
6 24 lmmmd
7 25 mdd
layer
3 21 hh
2 20 hh
3 18 hh
2 17 hh
1 15 hh
2 14 h
1 13 h
0 12 h
mir hh
layer
0 30 h
1 29 h
0 27 h
''',9)
# rays standing clear of the disc
w('SUNBURST SCEPTER',113,'k=402008 d=905010 m=c88020 l=f0c050 w=fffff0 h=fffcc8 y=ffd838 o=f09018 n=b8b0b0 b=787078 q=403c48','''
16>27 14 -1 nbq
27 3 lmd
28 2 mdk
layer
5 19 yyyyy
6 18 yhhhhyy
7 17 yhhwwhhyy
8 16 yhhwwwhhyyo
9 16 yhwwwhhhyyo
10 16 yhhwhhhyyyo
11 16 yyhhhhyyyoo
12 17 yyyyyyyoo
13 18 yyyyooo
14 19 ooooo
layer
0 21 y
1 21 y
2 20 yyo
3 20 yyo
8 12 yy
9 10 yyyy
10 12 oo
8 28 y
9 28 yyy
10 28 o
16 20 yoo
17 20 yoo
18 21 o
19 21 o
2 13 yy
3 13 yyy
4 14 yyo
5 15 yo
2 28 yy
3 27 yyo
4 26 yyo
5 26 yo
13 26 yo
14 26 yyo
15 27 yyo
16 28 oo
13 14 yo
14 13 yoo
''')
# a drop of blood held by silver thorns
w('CRIMSON FOCUS',116,'k=200810 d=404458 m=80889c l=c0c8d8 w=ffffff r=e02038 R=8c0c24 h=ff98a0 n=686c80 b=44485c q=242638','''
2 15 w
3 15 wl
4 14 wlm
5 14 wlm
6 13 wllm
7 13 wlm
8 13 wllm
9 13 wllm
10 14 wllm
11 14 wllmm
12 15 wllmmd
13 16 llmmd
14 17 mmd
6 10 ww
7 11 wl
10 11 ww
11 12 wl
mir wl lm md dk
layer
0 22 w
1 22 r
2 21 hrR
3 21 hrR
4 20 whrrR
5 19 whhrrrR
6 18 whhrrrrrR
7 18 whrrrrrrR
8 18 hrrrrrrRR
9 18 rrrrrrrRR
10 18 rrrrrrRRR
11 19 rrrRRRR
12 20 RRRRR
14 22 r
15 22 rR
16 22 R
19 22 r
layer
19 10 hrrR
20 9 rrRR
21 9 rRR
''',16)
