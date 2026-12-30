"""Batch 3 in the hard style: nine spears and the three great fire staffs. Spear axis x+y=30 ('mirs')."""
from pix import *
N={}
def w(name,o,p,r): N[name]=(o,draw(p,r))
# a leaf for a point, two thorned shoots curling back
w('VERDANT PIKE',12,'k=0c3014 d=186c28 m=30a838 l=78e858 w=e8ffb8 G=1c8030 n=c07888 b=884858 q=4c2434 p=f0a8c0','''
1 28 wG
2 26 wlG
3 24 wllG
4 23 wllG
5 22 wllG
6 21 wllG
7 21 llG
8 21 lG
9 20 lG
10 19 lG
4 14 www
5 13 wl
5 16 w
6 13 wl
7 13 wlm
8 14 wlm
9 15 wlmm
10 17 lmm
11 18 mm
12 11 w
11 12 wl
10 13 wm
mirs wl lm md GG
layer
12>27 17 -1 nbq
11 18 mGd
12 17 mGd
17 12 pnb
20 9 pnb
23 6 pnb
28 1 bq
''')
# half a sun with three tines for rays
w('SUNFORK LANCE',24,'k=401808 d=8c4010 m=d07818 l=f8b030 w=fff0b0 o=f86818 y=ffd840 h=ffffe0 n=a86028 b=703818 q=381808','''
1 28 ww
2>8 26 -1 wlm
1 22 w
2 20 wl
3 19 wl
4 18 wl
5 17 wl
6 16 wl
7 15 wll
8 15 wllm
9 16 llmm
10 18 mm
9 13 w
10 14 wl
11 15 lm
mirs wl lm md
layer
8 19 yyy
9 17 yhhhyo
10 16 yhhhyyyo
11 16 yhhyyyyo
12 16 yhyyyyoo
13 16 yyyyyooo
14 17 oyyooo
15 19 ooo
layer
15>27 14 -1 nbq
15 14 wmd
16 13 wmd
20 9 wmd
24 5 wmd
28 1 mk
''')
# plain and long: a square needle and a bronze bar
w('SILVER PIKE',25,'k=20242c d=505868 m=8890a0 l=c4ccd8 w=ffffff n=e0a050 b=a86830 B=603818 p=605878 P=403c58 q=242038','''
1 29 w
2 27 wld
3 26 wld
4 24 wwldk
5 23 wwldk
6 22 wwldk
7 22 wld
layer
8 20 nnbB
9 19 nnbB
10 19 nbB
layer
11>27 18 -1 pPq
17 12 lmd
23 6 lmd
27 2 lmd
28 1 md
''')
# broad gold boar spear, two barbs, red ribbon in the wind
w('GILDED SPEAR',43,'k=402008 d=905010 m=d89018 l=ffd048 w=fff8c8 r=e83038 R=901428 n=c08040 b=885024 q=48280c','''
2 27 wm
3 25 wlm
4 23 wllm
5 21 wlllm
6 19 wllllm
7 17 wlllllm
8 15 wwllmllm
9 14 wl
9 19 lllm
10 20 lm
11 19 m
1 29 w
mirs wl lm md
layer
12>27 17 -1 nbq
11 18 rrR
12 17 rrR
13 16 rrR
14 15 rrR
15 17 rr
16 18 rrr
17 19 rrrr
18 21 rRr
19 22 rRr
20 22 rR
21 23 r
14 17 r
15 16 r
16 16 rR
17 17 rR
18 18 rR
19 18 rR
20 18 R
20 9 lmd
27 2 lmd
28 1 md
''')
# a six sided crystal, star of snow at its root
w('FROST LANCE',49,'k=0c3040 d=1c6880 m=38a8b8 l=80e8e0 w=f4ffff c=c0fff8 r=e02840 R=881028 h=ffb0b0 n=a85c30 b=703818 q=3c1c10 s=dce4f0 S=8890a8','''
1 29 w
2 27 wwm
3 25 wwclm
4 24 wcclm
5 23 wcclm
6 22 wcclm
7 22 wclm
8 22 lm
2 20 w
3 19 wc
4 18 wcl
5 18 wcl
6 18 wcl
7 19 wcl
8 20 cl
mirs wl lm md cm
layer
9 19 hrrR
10 18 rrrR
11 18 rrRR
layer
12>27 17 -1 nbq
12 17 sSS
15 14 sSS
23 6 sSS
27 2 sSS
28 1 SS
''')
# a jousting lance: long cone, round plate, short grip
w('GLACIER LANCE',87,'k=1c2840 d=48607c m=7c98b0 l=b8d0dc w=ffffff c=48a0ff C=1850c0 h=c8f0ff g=a0c868 G=587838 n=6c7488 b=484c60 q=282838','''
1 29 w
2 28 w
3>7 26 -1 wm
8>12 20 -1 wlm
13>16 14 -1 wwlmd
10 19 gG
13 16 gG
layer
14 9 wwwww
15 8 wllllmm
16 7 wllhhmmmd
17 7 wlhcccmmd
18 7 wlhccCmmd
19 7 llmcCCmdd
20 7 lmmmmmddd
21 8 mmmdddk
22 9 ddkkk
layer
22>27 7 -1 nbq
22 7 lmd
24 5 lmd
27 2 lmd
28 1 md
''')
# broken shadow: three barbed points hanging one behind the other
w('SHADOW LANCE',94,'k=0c0820 d=281850 m=503098 l=8c60e0 w=e0c8ff p=ff60e8 n=584880 b=3c3060 q=201838','''
1 19 wwwllllllll
2 20 wllllllmmm
3 23 dddmmm
4 26 mm
mirs wl lm md
layer
8 13 wwwllllllll
9 14 wllllllmmm
10 17 dddmm
11 19 m
mirs wl lm md
layer
14 9 wwwlllll
15 10 wlllmm
16 13 dm
1 29 p
8 22 p
14 16 p
mirs wl lm md pp dk
layer
5 24 wl
6 23 wl
11 18 wl
12 17 wl
layer
17>27 12 -1 nbq
17 12 lmd
20 9 pmd
24 5 lmd
27 2 lmd
28 1 mk
''')
# harpoon of ice: a needle with three pairs of teeth
w('FROSTPIERCER',114,'k=142850 d=3058a0 m=6898d8 l=a0d0ff w=ffffff r=f04058 R=981830 h=ffc0c0 n=a86038 b=703c20 q=3c1c10','''
1 29 w
2 27 wlm
3 26 wlm
4 24 wwlmd
5>12 23 -1 wwlmd
layer
8 19 ww
9 17 wwl
10 16 wwl
11 14 wwl
12 13 wl
13 12 w
mirs wl lm md
layer
13>27 16 -1 nbq
17 11 rrR
18 10 rhrR
19 9 rrrR
20 9 rRR
22 7 lmd
27 2 lmd
28 1 md
''')
# a great step-cut emerald held by leaves
w('EMERALD LANCE',115,'k=0c3820 d=107048 m=20b068 l=70f0a0 w=f0fff0 c=b0ffc8 C=48d888 g=b8e048 G=58901c D=2c500c n=b09038 b=745c20 q=3c3010','''
1 27 wwc
2 24 wwwwll
3 23 wllll
4 22 wlccC
5 21 wlccC
6 20 wlccC
7 19 wlccC
8 18 wlccC
9 18 llcC
10 18 lll
11 19 l
mirs wl lm md cC CC
layer
8 13 g
9 13 gg
10 13 ggG
11 14 ggG
12 15 ggG
13 16 gGG
14 16 gGGG
15 15 gGGGG
14 21 GD
13 20 GG
12 19 GG
15 21 GDD
16 20 GD
17 20 GD
15 19 GDD
16 18 GGD
17 19 D
layer
16>27 13 -1 nbq
18 7 g
19 7 ggG
20 8 gG
21 13 gG
22 12 GGG
27 2 gGD
28 1 GD
''')
# iron fork, one tall flame standing in it
w('FLAMEWAND',71,'k=1c1818 d=383438 m=686468 l=a8a4a8 w=e8e8f0 r=c82808 o=ff7010 y=ffc428 h=fffcd0 n=585058 b=3c383c q=201c20','''
0 23 o
1 22 oy
2 22 oyo
3 21 oyyo
4 20 oyyyo
5 18 o
5 20 oyhyyo
6 17 oo
6 20 oyhhyyo
7 17 oyooyhhhyyo
8 17 oyyyhhhhyyor
9 16 royyhhhhhyyor
10 16 royyhhhhyyyor
11 17 royyhhhyyor
12 18 royyyyyor
13 19 rrooorr
layer
8 13 w
9 13 wl
10 13 wlm
11 14 wlm
12 15 wlm
13 15 wlmm
14 16 lmmmmmmmm
15 16 lmmmmmddd
16 16 mmddd
13 26 md
12 28 md
11 29 md
10 30 d
layer
17>27 14 -1 nbq
17 14 lmmd
20 10 oyo
21 9 oyo
26 4 lmd
27 3 lmd
28 2 mdk
''')
# a dragon's head breathing fire
w('INFERNO STAFF',72,'k=280808 d=701010 m=b82018 l=e84828 w=ffe8c0 o=ff7810 y=ffd030 h=fffce0 c=e8c890 C=987048 n=a04828 b=682818 q=381010','''
1 9 cc
2 10 ccc
3 11 cccC
4 13 cccC
5 9 c
5 14 ccC
6 10 cc
6 14 llllm
7 11 ccC
7 14 lllllmm
8 13 llllmmmm
9 13 lkyllllmmlll
10 12 llkkylmmmmmkl
11 12 lmmmmmmmmmmmm
12 12 lmmmdkkwkwkwk
13 12 lmmdkoooyyyyoo
14 12 mmmdkoyyhhhhhhyyyo
15 12 mmmdkkoyyyhhhyyoo
16 12 mmmddkwkwkoyyyo
17 12 mmmmmmmmmmdoo
18 11 mmmmmdddddd
19 11 mmdddddd
20 11 mddd
12 27 o
13 28 oo
11 29 o
16 29 oo
17 27 y
18 25 o
19 27 o
layer
19>27 11 -1 nbq
18 11 mmm
19 9 l
20 8 lyo
21 9 yo
24 6 oyo
27 3 oyo
28 2 bq
''')
# the sun itself, caught in a golden crook
w('SUNFIRE SCEPTER',88,'k=381008 d=8c2c10 m=d05820 l=f89040 w=ffdca0 o=ff8010 y=ffd030 h=fffff0 r=d83010','''
0 17 wwwww
1 14 wwwlllllll
2 13 wwlmmmmmmmmm
3 12 wwlmd
3 23 dmmm
4 11 wwld
4 25 dmm
5 11 wlm
5 26 mmd
6 10 wlm
6 27 mmd
7>12 10 0 wlm
7>12 27 0 mmd
13 10 wlm
13 26 lmd
14 11 wlm
14 25 llmd
15 11 wlm
15 24 lmmd
16 11 wlmd
16 21 wlmmmd
17 11 lmmd
17 20 wmmdd
18 11 lmmd
layer
19>26 10 -1 lmmd
27 2 lmd
28 1 lmd
23 6 yyoo
layer
4 20 y
5 17 ooyyyoo
6 16 oyyyyyyyo
7 15 oyyhhhhyyyo
8 15 oyhhhhhhyyo
9 14 yoyhhhhhhyyoy
10 15 oyhhhhhyyyo
11 15 oyyhhhyyyoo
12 16 oyyyyyyoo
13 17 rooooor
14 20 y
''')
