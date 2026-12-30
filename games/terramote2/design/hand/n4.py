"""Batch 2a in the hard style: axes. Shafts run x+y=30..32, so 'mir' lays a blade over to the other side and 'move' puts it there."""
from pix import *
N={}
def w(name,o,p,r): N[name]=(o,draw(p,r))
# one plain wedge of wood, straight edge, square butt behind
w('WOOD AXE',106,'k=3c1c0c d=70381c m=a05c2c l=cc8840 w=f0c070 b=5c4028 B=38261a r=c8b088 R=8c7450','''
1 16 w
2 15 wll
3 14 wlll
4 13 wllmm
5 12 wllmmm
6 11 wllmmmm
7 10 wllmmmmm
8 9 wllmmmdmmm
9 8 wllmmmdmmmm
10 7 wllmmmdmmmmm
11 6 wllmmmdmmmmmd
12 6 wlmmmdmddddd
13 13 dmddd
14 14 ddd
move
layer
8 15 wl
9 14 wllm
10 13 wllmmd
11 14 lmmdd
12 15 mmdk
13 16 ddk
14 17 kk
layer
7 23 lm
8 22 lmd
9>27 21 -1 lmd
28 3 mdk
11 19 rrR
13 17 rrR
16 14 rrR
''')
# bearded axe: the edge runs far down past the neck
w('IRON AXE',108,'k=24242c d=4c5058 m=7c848c l=b4bcc0 w=f4f8f4 b=5c3018 n=905428 y=c88844 r=b04028','''
3 13 wwwl
4 11 wwwlll
5 9 wwwlllmm
6 8 wwllmmmmm
7 7 wwllmmmmddd
8 6 wwllmmmmddddd
9 5 wwllmmmmddddddd
10 5 wllmmmmdddddddd
11 4 wwllmmmdddddddd
12 4 wllmmmddddddddd
13 3 wwllmmd
13 13 dddd
14 3 wllmm
15 3 wll
16 3 wl
17 3 w
move
layer
9 16 wl
10 15 wlmd
11 15 lmmdd
12 16 mmdk
13 17 ddk
layer
7 23 yn
8 22 ynb
9>27 21 -1 ynb
28 3 ddk
27 3 llmd
11 19 lmd
12 18 mdk
14 16 lmd
''')
# fishtail blades: hollow edges between long points, bone white
w('TWIN CLEAVER',9,'k=2c2c28 d=5c6054 m=98a088 l=d0d8bc w=fcfff0 p=a06878 P=683c50 q=3c2030 r=c02840 R=701020 h=fffce8 c=e0d4a8 C=a08c60 e=ff2020 K=281818','''
0 17 w
1 16 wl
2 15 wllm
3 15 wlmm
4 14 wllmm
5 14 wlmmd
6 14 wlmmd
7 13 wlmmdd
8 12 wlmmmdd
9 9 wwwllmmmdd
10 7 wwlllmmmmddd
11 6 wllmmmmmdddd
12 5 wllmmmddddddd
13 7 mdddddd
13 14 ddd
mir ww lm md dk
layer
8 22 wlk
9 21 lmd
10 20 lmd
7 23 wl
6 24 wl
5 25 w
11>27 19 -1 pPq
28 2 mdk
27 3 lmd
14 16 rrR
11 19 rrR
12 18 rRR
layer
7 16 hhhhh
8 14 hhhhcccc
9 13 hhhccccccC
10 13 hKKccccKKC
11 13 hKeKccKeKC
12 13 ccKKcKKKCC
13 14 cccKcccC
14 15 CcccCC
15 15 hKhKhK
16 15 cKcKcK
17 16 CCCC
''')
# long blade tied to the shaft at both ends, daylight between
w('STEEL BARDICHE',18,'k=242838 d=485468 m=7888a0 l=b0c0d0 w=f8f4ff p=b468f8 P=7030c8 q=381478 o=ff9030 O=b04818 y=ffe088 r=e83838','''
1 19 wwwl
2 16 wwwlllm
3 14 wwllllmmd
4 12 wwllllmmd
5 11 wwlllmmd
6 10 wwlllmmd
7 9 wwlllmmd
8 8 wwlllmmdd
9 7 wwlllmmdddd
10 6 wwlllmmd
10 14 ddddd
11 5 wwlllmmd
11 15 ddddd
12 5 wlllmmd
13 4 wwllmmd
14 4 wlllmd
15 4 wllmmd
16 4 wllmmmd
17 5 wllmmmddd
18 7 lmmmddd
19 9 ddd
move
layer
4 26 r
5 25 yr
6 24 lyO
7 23 lmk
8 22 lmk
9 21 yoO
10 20 yoO
11 19 yoO
12>27 18 -1 pPq
18 12 yoO
19 11 yoO
28 2 yoO
27 3 yoO
''')
# a scythe: one long blade sweeping round, cutting on the inside
w('GILDED REAPER',21,'k=401838 d=8c3478 m=cc60b8 l=f49ce4 w=fff0ff g=f8c840 G=b87820 q=684010 h=fff4b0 s=b8b8c8 S=78788c T=404050','''
2 14 lm
3 15 lmmd
4 17 lmmmmmddd
5 19 lmmmmmmmdd
6 21 llllmmmmdd
7 22 wwwllmmmd
8 23 wwllmmdd
9 24 wwllmmd
10 25 wllmmdk
11 26 wlmmd
12 26 wllmdk
13 26 wllmdk
14 26 wllmdk
15 26 wllmdk
16 26 wllmd
17 25 wllmmd
18 25 wllmdk
19 24 wllmmd
20 24 wllmdk
21 23 wllmdk
22 22 wllmmdk
23 21 wllmmdk
24 20 wllmmdk
25 19 wllmmdk
26 18 wllmdk
27 17 wllddk
28 16 wldk
29 15 wd
layer
8 22 hgG
9 21 hgG
10 20 hgG
11 19 sST
12 18 hgG
13>27 17 -1 sST
20 10 hgG
23 7 hgG
26 4 hgG
27 3 hgG
28 2 gGq
''')
# dark double fan, the plain big crescents
w('IRON BATTLEAXE',59,'k=181828 d=343850 m=586078 l=98a0b4 w=f0f4f8 p=6c5090 P=443060 q=241838','''
2 14 wwww
3 12 wwwlld
4 10 wwwlllm
5 9 wwlllmmd
6 8 wwllmmddd
7 8 wllmmdddd
8 8 wllmmddddd
9 7 wwlmmddddddd
10 7 wlmmdddddddd
11 7 wlmddddddddd
12 7 wl
12 13 dddd
13 14 ddd
mir wl lm md dk
layer
4 27 w
5 26 wl
6 25 wl
7 24 wlk
8 23 lmk
9 21 lmdk
10>27 20 -1 pPq
11 19 lmk
12 18 lmk
14 16 lmk
27 3 lmk
28 2 wmk
''')

# butcher's slab: square, a hole in the corner, a bite in the front
w('WAR CLEAVER',63,'k=20242c d=484c58 m=787c88 l=b8c0cc w=f4f8fc b=5c3818 n=986030 y=cc9450 r=c83030 e=ff3c30 E=a01420 h=ffe0d0','''
1 14 ww
2 13 wwl
3 12 wwlm
4 11 wwlmm
5 10 wwlmmm
6 7 www
6 11 lmmmmm
7 6 wwllllmmmmmmdd
8 5 wwlllmmmmmmmdd
9 4 wwllllmmmmmmmdd
10 3 wwlllllmmmmmmddd
11 3 wwllllmmmmmmdddd
12 3 wwlllmmmmmmdddd
13 4 wwlmmmmmmdd.dd
14 5 wwmmmmmdd
15 6 mmmmmdd
16 7 mmmdd
17 8 mdd
18 9 d
move
layer
8 22 llk
9 21 lmk
10 20 lmk
11 19 lmk
12 18 rmk
13 17 lmk
14 16 lmk
15>27 15 -1 ynb
27 3 lmk
28 2 lmk
24 6 rkk
layer
17 21 kkkk
18 20 keeeEk
19 19 kehheeEk
20 19 keheeEEk
21 20 keeEEk
22 21 kkkk
''')
# two hooked moons on a spear
w('COPPER WARAXE',69,'k=30120a d=6c2810 m=b05424 l=e88c48 w=ffe4bc o=8c5c38 O=5c3820 q=341c10 y=b88454 s=c8ccd4 S=6c7080','''
3 11 wwwww
4 9 wwwllllll
5 8 wwllllmm
5 16 ml
6 8 wllmmm
7 8 wllmmm
7 14 d
8 8 wllmmmmd
9 8 wlmmmdddd
10 8 wl
10 12 mddddddd
11 8 wl
11 13 dddddd
12 9 wm
12 15 ddd
13 16 d
mir wl lm md dk
layer
3 28 w
4 26 wlm
5 25 wlmd
6 24 wlmd
7 23 wlmd
8 22 lmdk
9 21 lmdk
10 20 sSS
11>27 19 -1 yOq
12 18 sSS
14 16 sSS
18 12 sSS
22 8 sSS
27 3 lmd
28 2 mdk
''')
# three shards of ice for an edge
w('FROST HATCHET',85,'k=102848 d=1c5088 m=3c90cc l=90d8f8 w=f4ffff y=e8d880 Y=988040 q=484020 b=284868','''
8 27 lw
9 25 llww
10 23 mmllww
11 21 ddmmmllw
12 20 dddmmmmllw
13 19 ddddmmmmllw
14 18 dddddmmmmllw
15 18 dddddmmmmllw
16 17 dddddmmmmmllw
17 17 mddddmmmmmllw
18 17 llmmmmmmmllw
19 18 lllllllmllw
20 22 llmllw
21 23 llww
22 24 ww
layer
18 16 wl
19 16 wl
20 16 wl
21 17 l
22 17 l
23 17 w
20>23 19 0 wl
24 20 l
25 20 l
26 20 w
21 22 l
22 22 l
23 22 w
layer
7 15 w
8 15 wl
9 15 wlm
10 15 wlmm
11 16 lmd
12 16 mdd
13 17 dk
layer
8 22 wmd
9>27 21 -1 yYq
11 19 lmd
12 18 lmd
15 15 lmd
17 13 bbk
19 11 bbk
21 9 bbk
27 3 lmd
28 2 mdk
''')
# the head burns: four tongues all blown one way, coal at the neck
w('CINDER HATCHET',104,'k=30080c d=801008 m=d02810 o=ff6c10 y=ffb820 w=fff8b0 b=7c3018 n=b85020 q=481408 l=e88038','''
1 19 wy
1 12 wy
2 17 wyo
2 11 wyo
3 15 wyyoo
3 10 wyoo
4 6 wy
4 10 wyooyyoom
5 5 wyo
5 9 wyoooooomm
6 5 wyyowyooooommmd
7 6 wyyyooooommmdd
8 7 wyyoooommmddd
9 6 wyyooooommmddd
10 2 wy
10 6 wyoooommmddddd
11 2 wyyowyooommmddddd
12 3 wyyyooommmddddd
13 4 wyyoommmddddd
14 6 yyoom
14 14 dddd
15 8 yy
15 15 dd
move
layer
9 17 w
10 16 wyo
11 16 yoom
12 16 oomd
13 17 mdd
layer
8 22 lnq
9>27 21 -1 lnq
10 20 dkk
11 19 mdk
12 18 mdk
14 16 dkk
24 6 oqq
27 3 yom
28 2 omd
''')
# black iron, edges like a saw, white hot
w('INFERNO WARAXE',107,'k=1c1418 d=382c34 m=60505c l=8c7c80 r=a82010 o=f86010 y=ffb428 w=fff4b0 b=74302c n=a85038 q=401c20','''
1 12 w
1 17 wy
2 12 wy
2 16 wyo
3 12 wyoyyor
4 9 w
4 11 wyoorrm
5 9 wyyorrmmd
6 9 wyorrmmmd
7 6 wwyoorrmmmmdd
8 7 wyorrmmmmddd
9 8 yorrmmmddddk
10 8 yormmmdddddk
11 7 wyormmddddkk
12 6 wyorrmdddddkk
13 6 yorr
13 14 dddk
14 15 dk
mir wy yo or rr ml ld dd kk
layer
5 26 w
6 24 wyo
7 23 wor
8 22 mrk
9 21 mdk
10>27 20 -1 nbq
11 19 lmk
12 18 lmk
14 16 lmk
17 13 ork
20 10 ork
27 3 yor
28 2 ork
''')
