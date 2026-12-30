"""Batch 1b at the size in the hand. Level weapons: first picture level, second aimed 45 degrees up."""
from pix import *
H={}
def d(name,p,D,U=None): H[name]=(draw(p,D,20,20), draw(p,U,20,26) if U else None)
d('WORN LONGSWORD','k=20201c d=4c4c48 s=78786c l=b4b4a0 w=f0f0dc r=b05c34 R=6c3424 n=3c3024 b=74604c','''
1 16 w
2 15 wlk
3 14 wldk
4>11 13 -1 wlddk
4 16 ..
5 15 .k
8 9 ..
9 8 ...w
6 14 k.
9 8 .w
12 6 lddk
13 7 dk
5 13 rR
10 8 rR
layer
7 3 w
8 3 ws
9 3 ws
10 4 ss
11 4 sr
12 5 rR
13 6 sd
14 7 sd
15 8 dk
layer
14 4 bn
15 3 nn
16 2 bb
17 1 nn
18 0 ls
19 0 dk
''','''
2 7 w
3 7 wl.d
4 7 wldk
5>16 7 0 wldk
5 9 ..
6 9 ..
10 7 ..w
11 7 ..w
12 7 .w
14 9 ..
8 8 rR
14 8 rR
layer
14 3 w
15 3 ws
16 4 wsss
17 5 ssrRdkk
18 7 sddk
layer
19 8 bn
20 8 nn
21 8 bb
22 8 nn
23 8 bn
24 7 lsdk
25 8 dk
''')
d('EMBERBRAND','k=301418 d=74605c s=a89890 l=dcd4cc w=ffffff o=ff8420 y=ffd048 r=e83020 R=901c1c g=e8a838 G=8c4c18 h=ffeca0 n=5c2820','''
2 17 w
3 15 wl
4 14 wlk
5 12 wlsk
6 11 wlsk
7 10 wlsk
8 9 wosk
9 8 wyosk
10 7 wyork
11 6 yyork
12 6 orRk
13 7 Rk
layer
6 4 h
7 4 hg
8 4 hg
9 4 hg
10 4 hgg
11 4 hgr
12 5 grR
13 6 rRG
14 7 gG
15 7 gG
16 7 gG
17 7 gG
18 7 G
layer
14 4 gn
15 3 nn
16 2 gn
17 1 nn
18 0 hg
19 0 gG
''','''
3 9 w
4 8 wk
5 8 wsk
6 7 wlsk
7 7 wlsk
8 7 wlsk
9 7 wlsk
10 7 wlsk
11 7 wosk
12 7 wosk
13 7 york
14 7 york
15 7 yyrk
16 7 york
layer
12 3 h
13 3 hg
14 3 hg
15 4 hg
16 4 hgg
17 5 hgorrRggGG
18 7 ggGGGGGGG
19 13 GG
20 14 GG
21 15 G
layer
19 8 gn
20 8 nn
21 8 gn
22 8 nn
23 8 gn
24 7 hggG
25 8 GG
''')
d('MOLTEN EDGE','k=280c14 r=781020 R=b81c1c o=f04820 y=ff8c30 w=ffe078 s=6c4040 S=40242c t=a87868','''
0 19 w
1 17 wy
2 15 wyo
3 14 wyoR
4 12 wyyoR
5 11 wyyyoR
6 13 yoR
7 11 wyoR
8 9 wyyoR
9 7 wyyoR
10 6 wyyyyoR
11 9 yoR
12 7 yoR
13 7 oR
layer
8 3 w
9 3 yo
10 4 yo
11 5 oR
11 0 tss
12 1 tsss
13 4 sSS
14 5 sSRoo
15 7 SRRRo
16 7 S
17 7 S
18 6 S
13 5 sS
layer
14 4 so
15 3 oR
16 2 ss
17 1 oR
18 0 ts
19 0 sS
''','''
0 11 w
1 10 wy
2 9 wyo
3 8 wyoR
4 8 wyoR
5 7 wyoR
6 7 wyyyoR
7 9 wyoR
8 8 wyoR
9 7 wyoR
10 6 wyoR
11 6 wyyyoR
12 9 wyoR
13 8 wyoR
14 8 wyoR
15 7 wyoR
16 7 yoR
layer
13 3 w
14 3 yo
15 4 yo
16 4 yoR
13 15 o
14 14 oR
15 13 oR
16 11 oRR
17 3 tssssSSSSSS
18 1 tsss..SS..SSS
layer
19 8 oR
20 8 ss
21 8 oR
22 8 ss
23 8 oR
24 7 tsS
25 8 S
''')
d('FROSTBITE BLADE','k=0c1450 d=1838a0 D=2860d8 l=80c8f0 c=c0f0ff w=ffffff p=c068e8 P=702898 q=f0b0ff r=f07060 R=902840 n=20304c','''
0 19 w
1 17 wc
2 15 wDdl
3>11 14 -1 wDddl
12 6 Dddl
7 8 ww
8 8 cl
11 12 cll
10 12 ll
layer
5 3 q
6 3 qp
7 3 qp
8 4 pP
9 4 pP
10 0 qqpP
11 2 qpppP
12 4 pP
mirs qp pp PP
layer
11 5 qrr
12 5 rrR
13 5 rRR
layer
14 4 lD
15 3 nn
16 2 lD
17 1 nn
18 0 wc
19 0 l
''','''
0 9 w
1 8 wdl
2>16 8 0 wDl
2>16 7 0 w
2>16 8 0 Ddl
layer
12 5 w
13 5 cl
14 6 l
11 12 w
12 11 cl
13 11 l
layer
11 2 q
12 2 qp
13 3 qp
14 4 qp
15 4 qpp
16 0 qqqpppp
17 2 ppppp
mirv 9 qp pP
layer
16 8 qrR
17 7 qrrrR
18 8 rRR
19 8 lD
20 8 nn
21 8 lD
22 8 nn
23 8 lD
24 7 wccl
25 8 ll
''')
d('CINDER BLADE','k=1c1414 d=3c2c2c D=5c4440 l=d0c0b4 w=fff8ec r=d03828 R=7c1c20 o=ff8c30 y=ffd050 h=ff9470 n=48201c','''
0 19 w
1 17 wl
2 15 wDdl
3>7 14 -1 wDddl
8 9 woRdl
9 8 wo..l
10 7 w...l
11 6 wo.dl
12 6 oddl
layer
4 6 h
5 5 hr
6 4 hr
7 3 hrR
8 3 hrR
9 3 hrR
10 3 hrrR
11 4 rrrR
12 5 rrr
mirs hr rR Rn
layer
11 5 oy
12 5 oyo
13 5 ooR
14 6 R
layer
14 4 rn
15 3 nn
16 2 rn
17 1 nn
18 0 yo
19 0 oR
''','''
0 9 w
1 8 wdl
2>10 7 0 wDddl
11 7 woRdl
12 7 wo.Rl
13 7 w..dl
14 7 w...l
15 7 wo.dl
16 7 loodl
layer
11 4 h
12 3 hr
13 2 hr
14 2 hrR
15 2 hrR
16 3 hrrR
17 4 hrrrr
18 6 rrr
mirv 9 hr rR Rn
layer
16 8 oyo
17 7 oyyoR
18 8 ooR
layer
19 8 rn
20 8 nn
21 8 rn
22 8 nn
23 8 rn
24 7 yooR
25 8 RR
''')
d('VERDANT EDGE','k=0c3020 d=145c30 D=209040 g=58c850 l=c0f8c0 w=ffffff y=f0c848 Y=94661c h=fff0a0 r=e84830 n=2c5028 b=88a848','''
0 19 w
1 17 wl
2 16 wdl
3 14 wDdl
4 13 wDdl
5 11 wgDdl
6 10 wgDddl
7 9 wgDddl
8 8 wgDddl
9 8 wgDdl
10 7 wDdl
11 6 wDdl
12 6 lDl
layer
6 3 h
7 2 hy
8 2 hyY
9 2 hyyY
10 3 yYyy
11 3 yyyY
12 5 yrr
mirs hy yY Yn
layer
12 5 yrr
13 5 yrR
14 6 Y
layer
14 4 bn
15 3 nb
16 2 bn
17 1 nb
18 0 yy
19 0 yY
'''.replace('rR','rr'),'''
0 9 w
1 8 wdl
2 8 wdl
3 7 wDddl
4 7 wDddl
5 6 wgDdddl
6 6 wgDdddl
7 6 wgDdddl
8 6 wgDdddl
9 6 wgDdddl
10 7 wDddl
11 7 wDddl
12 7 wDddl
13 8 wdl
14 8 wdl
15 8 wdl
16 8 wdl
layer
14 1 hh
15 1 hyyy
16 2 hyyyYy
17 3 yYYYyy
18 5 yy
mirv 9 hy yY Yn
layer
17 8 yrY
18 8 YrY
19 8 bn
20 8 nb
21 8 bn
22 8 nb
23 8 bn
24 7 hyyY
25 8 YY
''')
d('FROSTEDGE BLADE','k=101c60 d=2840a8 D=3c70e0 m=70b0ff l=b8e8ff w=ffffff n=283468 s=8088b8 S=505890','''
8>18 10 -1 sS
9 9 lD
10 8 lD
13 5 lD
14 4 lD
17 1 lD
18 0 lD
19 0 d
layer
0 19 w
1 17 wl
2 15 wlmD
3 14 wlmDd
4 13 wlmDd
5 12 wmmDd
6 12 mmDd
7 11 lmDd
layer
2 8 www
3 9 mllm
4 11 Dm
5 6 www
6 7 mllmm
7 9 Dmmm
mirs wm lD mD Dd
''','''
9>24 8 0 sS
11 8 lD
12 8 lD
16 8 lD
17 8 lD
22 8 lD
23 8 lD
25 8 dd
layer
0 9 w
1 8 wmD
2 7 wlmDd
3 6 wllmDDd
4 6 wllmDDd
5 6 wllmDDd
6 7 lmmDd
7 7 wmmDd
8 8 lmD
layer
4 2 w
5 2 wl
6 3 wl
7 4 wm
8 5 wm
9 6 mm
8 2 w
9 2 wl
10 3 wlm
11 5 mm
12 7 m
mirv 9 wm lD mD
''')
d('COPPER FANG','k=30100c d=702c1c m=b04c28 l=e88848 w=ffd098 r=902820 R=501418 g=c8a868 G=705030 h=fff0c0','''
1 10 wwwww
2 8 wwwllllmm
3 7 wwllmmmmddd
4 7 wllmmd
4 16 dkk
5 6 wwlmdk
5 18 k
6 6 wllmk
7 6 wllmdk
8 6 wllmdk
9 6 wllmmdk
10 6 wllmmdk
11 7 llmmddk
12 8 lmmddk
13 9 mddk
layer
10 4 hg
11 5 hg
12 6 gg
13 7 gG
14 8 GG
13 6 r
14 5 rR
15 4 hR
16 3 rR
17 2 hR
18 2 GG
''','''
2 9 wwwww
3 7 wwwllllmm
4 6 wwllmmmmddd
5 6 wllmmd
5 15 dk
6 5 wwlmdk
6 16 k
7 5 wllmk
8 5 wllmk
9 5 wllmk
10 5 wllmdk
11 5 wllmdk
12 5 wllmdk
13 5 wllmmdk
14 5 wllmmddk
15 5 wllmmmddk
16 6 llmmmddk
17 5 hggggggGG
18 6 gggGGGG
19 8 rR
20 8 hR
21 8 rR
22 8 rR
23 8 rR
24 7 hgGG
''')
def bow(name,p,L,A): H[name]=(draw(p,L,20,20),draw(p,A,20,26))
bow('WOOD BOW','k=3c1c14 d=784424 l=d09450 h=f8d898 s=f4ecd8 r=b83030 R=641c28','''
2>17 6 0 s
layer
0 4 hh
1 5 hl
2 6 ddl
3 8 ddl
4 10 dl
5 11 dl
6 11 kdh
mirh 19 lh dl hl
layer
7 11 rrR
8 11 RRR
9 11 rrR
10 11 RRR
11 11 rrR
12 11 RRR
''','''
4>9 4 1 s
mir ss
layer
2 2 h
3 3 h
2 3 hl
1 5 hhhh
2 5 dll
1 9 ll
2 8 dddl
3 11 dl
mir hl ld dk
layer
3 12 rR
4 12 rrR
5 13 rrR
6 14 rrR
7 15 R
''')
bow('MOLTEN FURY','k=1c0c14 s=584048 S=34202c t=9c8084 r=b82018 R=e84818 o=ff8c20 y=ffd040 w=fff8c0','''
2>17 5 0 o
layer
0 3 w.y
1 4 yot
2 6 ttS
3 8 tsS
4 9 yoS
5 10 tsS
6 11 tsS
7 11 yoS
mirh 19 ts
layer
7 13 R
8 11 wyoR
9 11 wwyyoR
10 11 wwyyoR
11 11 wyoR
''','''
4>9 4 1 o
mir oo
layer
2 1 w
2 3 yo
3 3 o
1 5 ttyo
2 5 sst
1 9 ts
2 8 SSyo
3 11 oS
mir tS st SS yo oR
layer
2 15 R
3 12 wyoR
4 12 wwyoR
5 12 wwwyoR
6 13 wwyo
7 14 yoR
4 18 o
''')
bow('OSSUARY BOW','k=2c2820 d=6c6450 m=a89c7c l=d8d0ac w=fffcec r=f02838 s=c89098','''
2>17 5 0 s
layer
0 3 ww
1 3 wlw
2 5 mll
3 7 mll
4 8 dwl
5 9 mll
6 10 dll
mirh 19 lm ml dd
layer
4 12 w
6 10 wwwll
7 10 wlllllm
8 10 lkkllkm
9 10 lkrlkrm
10 10 llllllm
11 11 lmkmmm
12 11 mllllm
13 11 kmkmk
''','''
4>9 4 1 s
mir ss
layer
2 1 w
2 3 wl
3 2 wl
1 5 wwll
2 5 lmm
1 9 lm
2 8 mmll
3 10 mm
mir wl lm md
layer
1 12 wwl
2 11 wllll
3 11 lkkllkk
4 11 lkrllkrm
5 12 lllkllm
6 13 lllllm
7 13 kmkmkm
''')
EXTRA={}
EXTRA['JEWELLED BOW']=draw('k=402008 d=885010 v=d09420 l=f8cc40 w=fff8cc s=f4ecd8 y=ffc040 Y=9c5418 b=2888f0 B=1040a0 c=a0e8ff','''
4 4 s
5 5 s
6 6 s
7 7 s
8 8 s
9 9 s
mir ss
layer
2 1 w
3 2 wl
1 3 w
2 3 ll
1 5 lll
0 7 llllv
1 8 dddvvl
2 12 dv
0 13 w
mir ld wl vd dk
layer
1 15 y
2 14 ycY
3 13 ycwbY
4 12 yccbbBY
5 13 ybbBY
6 14 yBY
7 15 Y
''',20,26)
EXTRA['MINIGUN']=draw('k=181c10 d=3c4420 m=68702c l=98a044 h=dce488 K=10142c D=3a4668 M=8494ac L=c8d4e4 W=ffffff b=a05c30 B=502818 y=ffcc48 Y=a86018 r=ff4828','''
0 16 WLK
1 15 WLKW
2 14 WLKWLK
3 13 WLKWLK
4 12 WLKWLK
5 11 WLKWLK
6 10 WLKWLK
1 14 M
2 15 M
3 16 M
4 17 M
layer
4 10 h
5 9 hhl
6 8 hllkm
7 7 hllkkmd
8 6 hlllkmmd
9 5 hllmmmmd
10 4 hllmmmdd
11 3 hlrmmmdd
12 2 Llrmmmdd
13 1 LMkmmmdd
14 1 LDkkmdd
15 1 DDKkdd
16 2 KKk
layer
4 5 WW
5 4 LMWL
6 3 LM..L
7 3 M
8 4 M
layer
9 11 hhh
10 10 hkkkm
11 10 lkyYkd
12 10 lkYykd
13 10 mmkkdd
14 11 mddk
8 14 yY
9 14 Yy
layer
14 6 bB
15 7 bB
16 8 bB
17 9 bB
18 9 BB
''',20,26)
EXTRA['GLOWING RING STAFF']=draw('k=200830 d=641c98 v=a838e0 l=e888ff w=ffe8ff P=c81070 y=ffd040 h=fffff0','''
12>24 8 0 lvd
25 9 v
layer
1 7 llllv
2 6 lvvvvvd
3 5 lvdkkkdvd
4 4 lvdkPyPkdvd
5 4 lvkPyhyPkvd
6 4 lvkyhhhykvd
7 4 lvkPyhyPkvd
8 4 vvdkPyPkdvd
9 5 vvdkkkdvd
10 6 vvvvvvd
11 7 ddddd
0 9 w
1 3 w
2 4 l
1 15 w
2 14 v
10 4 l
11 3 v
13 6 w
14 6 ll
15 7 v
16 12 l
17 11 vd
18 11 d
20 6 w
21 6 ll
22 7 v
''',20,26)
