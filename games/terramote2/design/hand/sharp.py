"""Six weapons drawn hard and straight. A keeps to the first game's shape, B is bolder."""
from pix import *
S={}
def w(name,v,o,p,r): S.setdefault(name,{'o':o})[v]=draw(p,r)
ST='k=10142c d=3a4668 l=b4c4d8 w=ffffff '
w('IRON SWORD','A',1,ST+'m=8492a8 b=a0683c n=4c2c20 y=e8c070','''
0 30 w
1 28 wl
2 26 wllk
3 25 wllk
4>18 24 -1 wlldk
19 10 lldk
20 11 dk
layer
18 5 wl
19 6 wl
20 7 wlm
21 8 lmd
22 10 md
23 11 dk
24 12 dk
layer
22 8 b
23 7 nn
24 6 bb
25 5 nn
26 4 bb
27 3 nn
28 1 wmb
29 1 mdk
30 2 k
''')
w('IRON SWORD','B',1,ST+'m=8492a8 b=a0683c n=4c2c20 y=e8c070 Y=94602c','''
0 30 w
1 28 wl
2 26 wllk
3 24 wlllk
4 23 wllldk
5 22 wllldk
6>17 21 -1 wlllddk
18 9 wlllddk
19 9 lllddk
20 10 lddk
21 11 dk
layer
16 6 wl
17 6 wlm
18 6 wlm
19 6 wlmd
20 7 wlmd
21 8 lmdk
22 9 mddk
23 10 mddk
24 11 mddk
25 13 dk
layer
22 7 bb
23 6 nn
24 5 bb
25 4 nn
26 3 bb
27 2 nn
28 1 yY
29 0 yYY
30 1 Yn
''')
CU='k=481c1c d=9c4830 l=ec9860 w=ffe8c0 '
w('COPPER SWORD','A',64,CU+'g=8c8c78 G=4c5048 q=283028 b=885838 n=3c2018','''
1 26 wwww
2 25 wllld
3 24 wllldk
4 23 wllldkk
5>18 22 -1 wlllddk
19 9 lllddk
20 10 lddk
21 11 dk
layer
18 5 gg
19 5 gGG
20 6 gGG
21 7 gGG
22 8 gGq
23 9 GGq
24 10 GGq
25 11 Gqq
layer
23 7 bb
23 6 nn
22 7 bb
24 5 bb
25 4 nn
26 3 bb
27 2 nn
28 1 gG
29 1 Gq
''')
w('COPPER SWORD','B',64,CU+'g=60b090 G=2c6c60 q=143c3c j=b0f0d0 b=885838 n=3c2018','''
0 30 w
1 28 wl
2 26 wllk
3 24 wlllk
4 23 wllldk
5 22 wllldk
6>13 21 -1 wlllddk
14 13 wlllddk
15 13 wllddk
16 12 wllddk
17 11 wlldkk
18 10 wlldk
19 10 lldk
20 11 dk
layer
17 3 jjjj
18 4 GggggG
19 6 jgG
20 7 jgG
21 8 jgG
22 9 gGGq
23 10 gGGq
24 11 GGq
25 12 Gq
26 12 Gq
27 13 q
layer
22 7 bb
23 6 nn
24 5 bb
25 4 nn
26 3 bb
27 2 nn
28 1 jg
29 0 jgG
30 1 Gq
''')
w('STEEL BROADSWORD','A',39,ST+'m=8492a8 B=8c5c38 b=40281c r=e83038 R=80182c p=ffb0a0 g=c89850 G=704c28 h=f8dc98 q=382414','''
1 26 wwww
2 25 wllld
3 24 wllldk
4 23 wllBdk
5>16 22 -1 wllBbdk
17 10 wprRbdk
18 9 wprrRdk
19 9 prrRRk
20 10 rRRk
21 11 Rk
layer
16 5 hg
17 4 hgG
18 5 gG
19 6 gG
20 7 hg
21 8 hgG
22 9 gG
23 10 gG
24 11 gG
25 12 gG
26 11 gGq
27 11 Gq
layer
22 7 b
23 6 BB
24 5 bb
25 4 BB
26 3 bb
27 2 BB
28 1 hg
29 1 Gq
''')
w('STEEL BROADSWORD','B',39,ST+'m=8492a8 B=a06c40 b=40281c r=f03840 R=88182c p=ffc8b8 g=d8a850 G=7c5428 h=ffe8a8 q=382414','''
0 30 w
1 28 wl
2 26 wllk
3 24 wlllk
4 23 wllBdk
5 22 wllBdk
6>16 21 -1 wllBbdk
17 10 wprRbdk
18 9 wprrRdk
19 9 prrRRk
20 10 rRRk
21 11 Rk
layer
12 5 h
13 5 hg
14 5 hgg
15 5 hggG
16 2 hhhhggG
17 3 ggggggG
18 5 GggG
19 7 hgG
20 7 hgG
21 8 hgG..g
22 9 hgGgggG
23 10 gGGgGGq
24 11 GGgGGGq
25 12 gGGqqqq
26 13 gG
27 13 gq
28 14 q
layer
22 7 bb
23 6 BB
24 5 bb
25 4 BB
26 3 bb
27 2 BB
28 1 hg
29 0 hgG
30 1 Gq
''')
CR='k=480c24 d=a01c3c l=f06080 w=ffe0e0 '
w('CRIMSON EDGE','A',84,CR+'g=d8a850 G=7c5030 h=fff0b0 c=70c0d0 C=285878 b=903038 n=401020 q=382018','''
0 30 w
1 28 wl
2 26 wllk
3 25 wllk
4>18 24 -1 wlldk
19 10 lldk
20 11 dk
layer
17 5 hg
18 5 gG
19 6 hG
20 7 hcG
21 8 cCC
22 9 CGG
23 11 gG
24 12 gGq
25 13 Gq
layer
22 8 b
23 7 nn
24 6 bb
25 5 nn
26 4 bb
27 3 nn
28 2 gG
29 1 gGq
30 2 q
''')
w('CRIMSON EDGE','B',84,CR+'m=d03858 g=e0b058 G=7c5030 h=fff4b8 b=903038 n=401020 q=382018','''
0 30 w
1 28 wl
2 26 wllk
3 24 wlllk
4 23 wllldk
5 22 wllldk
6 21 wlllddk
7 20 wlllddk
8 19 wlllddk
9 18 wllldk
10 17 wlllk
11 16 wlllddk
12 15 wlllddk
13 14 wlllddk
14 13 wllldk
15 12 wlllk
16 11 wlllddk
17 10 wlllddk
18 9 wlllddk
19 9 lllddk
20 10 lddk
21 11 dk
layer
13 6 h
14 6 hg
15 6 hg
16 6 hg
17 6 hgG
18 6 hgG
19 6 hggG
20 7 hgG
21 8 hgG
22 9 gGGGG
23 10 gGGGGGG
24 11 GGGqqqq
layer
22 7 nn
23 6 bb
24 5 nn
25 4 bb
26 3 nn
27 2 bb
28 1 hg
29 0 hgG
30 1 Gq
''')
MO='k=2c1018 r=781020 R=d02c18 o=ff7c18 y=ffcc30 w=fffcc0 S=8c7c80 s=584850 t=c8bcb8 '
w('MOLTEN GREATBLADE','A',41,MO,'''
0 27 www
1 25 wyyyR
2 24 wyyyyR
3 23 wyyyyRR
4 22 wyyyyRRr
5 21 wyyyyRRRr
6>12 20 -1 wyyyyRRRr
13 13 wyyoRRRRr
14 12 wyykSkRRr
15 11 wyykSkoRr
16 10 wyykSkoRr
17 9 wyykSkoRr
18 9 yykSkoRr
19 10 kSkoRr
20 9 kSk.Rr
21 11 S.kr
19 11 SkoRr
20 11 kkRr
21 12 kr
layer
17 6 tt
18 5 tSs
19 6 tSs
20 7 tSs
21 8 SSs
22 9 Sss
23 10 Sss
24 11 Sssk
25 12 sk
layer
23 7 kk
24 6 oR
25 5 kk
26 4 oR
27 3 kk
28 2 oR
29 1 tS
30 1 sk
''')
w('MOLTEN GREATBLADE','B',41,MO,'''
0 30 t
1 28 tS
2 26 tSSk
3 24 tSSyk
4 22 tSSywsk
5 21 tSSywsk
6 20 tSSywssk
7 19 tSSywssk
8 18 tSSywsssk
9 17 tSywwossk
10 16 tywyoosk
11 15 tSSywssk
12 14 tSSywsssk
13 13 tSywwossk
14 12 tywyoosk
15 11 tSSywssk
16 10 tSSywsssk
17 9 tSSywsssk
18 8 tSSywsssk
19 9 Sywsssk
20 10 wsssk
21 11 ssk
layer
14 3 y
15 3 yo
16 4 oR
17 5 tS
18 5 tSs
19 6 tSs
20 7 tSs
21 8 tSs
22 9 SSs
23 10 Sss
24 11 Sss
25 12 ssk
26 13 kkR
27 15 oR
28 16 o
27 14 Ro
layer
23 6 RR
24 5 kk
25 4 RR
26 3 kk
27 2 RR
28 1 tS
29 0 tSs
30 1 sk
''')
WD='k=3c1c14 d=784424 l=d09450 h=f8d898 s=f4ecd8 r=b83030 R=641c28 '
w('WOOD BOW','A',6,WD+'i=d8e0e8 I=687488','''
3>28 9 0 s
layer
1 8 h
2 8 hl
3 9 dl
4 10 dll
5 12 dll
6 13 dll
7 14 dlh
8 15 dlh
9 16 dlh
10 16 dlh
11 17 dlh
12 17 dlh
13 17 dllh
14 18 IIi
15 18 IIi
16 18 IIi
17 18 IIi
18 17 hldd
19 17 hld
20 17 hld
21 16 hld
22 16 hld
23 15 hld
24 14 hld
25 13 hld
26 12 hld
27 10 hld
28 9 hl
29 8 hd
30 8 d
''')
w('WOOD BOW','B',6,WD,'''
4>27 8 0 s
layer
1 6 hh
2 7 hl
3 8 hl
4 9 ddl
5 11 ddl
6 13 ddl
7 14 kdl
8 15 kdl
9 16 kdl
10 17 kdh
11 18 kdh
12 18 krr
13 17 krrR
14 17 kRRR
15 17 krrR
16 17 kRRR
17 17 krrR
18 17 kRRR
19 18 krr
20 18 hld
21 17 hld
22 16 hld
23 15 hld
24 14 hld
25 13 hld
26 11 hll
27 9 hll
28 8 hd
29 7 hd
30 6 dd
layer
11 21 k
20 21 k
''')
