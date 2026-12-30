"""The same weapons drawn again by hand at the size they have in the hand: D slanted (20x20), U upright (20x26). Bows, guns and staffs: one picture, as aimed level."""
from pix import *
H={}
def d(name,p,D,U=None): H[name]=(draw(p,D,20,20), draw(p,U,20,26) if U else None)
d('WOODEN SWORD','k=2c1610 d=7c4424 l=cc8c4c w=f8d8a0 r=e8dcb8 R=8c7858 g=80d840 G=2c7830','''
0 17 w
1 17 wk
2>11 15 -1 wldk
12 6 ldk
layer
5 2 g
6 2 gG
7 2 G
8 3 wd
9 3 wld
10 4 wrR
11 5 rrR
12 6 Rrd
13 8 ldk
14 9 ldk
15 10 kk
layer
13 5 rR
14 4 ld
15 3 rR
16 2 ld
17 1 rR
18 0 ldk
19 0 dk
''','''
0 7 w
1 7 wk
2>15 7 0 wlk
layer
13 1 g
14 1 gG
15 1 .G
16 3 wwwrrlllkk
17 2 wllrRrRdddk
18 3 ddkRrkkkk
layer
19 8 rR
20 8 ld
21 8 rR
22 8 ld
23 8 rR
24 7 wldk
25 7 dkkk
''')
IR='k=10142c d=3a4668 l=b4c4d8 w=ffffff m=8492a8 b=a0683c n=4c2c20 y=e8c070 '
d('IRON SWORD',IR,'''
0 19 w
1 17 wl
2 15 wlld
3>12 14 -1 wlldk
11 6 lldk
12 6 ldk
13 7 dk
layer
9 3 w
10 3 wl
11 3 wlm
12 4 wlm
13 5 lmd
14 6 mdk
15 7 ddk
16 9 kk
layer
13 4 bb
14 3 nn
15 2 bb
16 1 nn
17 0 yy
18 0 yb
''','''
0 8 w
1 8 wd
2>16 7 0 wldk
layer
16 3 wwwllmddkkk
17 3 mllllmdddkk
18 5 mddddkk
layer
19 8 bn
20 8 nb
21 8 bn
22 8 nb
23 8 bn
24 7 yybb
25 7 bbn
''')
d('PURPLE GEM SWORD','k=200830 d=602090 v=9838d8 l=dc80ff w=ffe0ff b=5848c0 B=281860 y=ffd048 Y=a86018 r=ff3040 R=981030','''
0 19 w
1 17 wv
2 15 wBdv
3>11 14 -1 wBBv
layer
4 11 ww
5 12 l
8 7 ww
9 8 l
mirs wl lv
layer
4 3 w
5 3 w
6 3 wl
7 3 wl
8 3 wlv
9 4 wlv
10 4 lvv
11 0 wwwlv
12 2 llvv
mirs wl lv vk
layer
11 5 yyy
12 5 yrrY
13 5 yrRY
14 6 YYY
layer
15 3 vd
16 2 ld
17 1 vd
18 0 yY
19 0 Y
''','''
0 9 w
1 8 wv
2>16 8 0 wBv
layer
6 6 ww
7 7 l
11 6 ww
12 7 l
mirv 9 wl lv
layer
11 3 w
12 3 wl
13 3 wl
14 4 wl
15 4 wllv
16 5 lllv
17 6 lv
18 3 .wllv
19 3 wll
20 3 w
mirv 9 wl lv vd
layer
16 8 yyy
17 7 yrrRY
18 7 yrRRY
19 8 YYY
layer
20 8 vd
21 8 ld
22 8 vd
23 8 ld
24 8 yY
25 8 YY
''')
d('FLAMING SWORD','r=c02410 o=ff7414 y=ffc824 w=fffcc0 g=f0a840 G=8c4818 h=ffe8a0 b=50a8ff B=1c3c90 n=5c2c20 R=701410','''
0 19 w
1 17 wy
2 16 wyo
3 15 wyor
4>11 13 -1 wwyo
layer
1 13 o
2 13 oy
3 12 roy
4 12 oy
4 9 o
5 8 roy
6 8 oyy
7 9 oy
7 5 r
8 5 ro
9 5 royy
10 6 oy
mirs ry oo yo
layer
6 17 r
10 13 r
14 9 r
layer
8 2 h
9 2 hg
10 1 h.hg
11 2 gghg
12 3 ghgG
mirs hg gG GG
layer
11 6 bb
12 5 bbB
13 6 BB
14 4 gn
15 3 hn
16 2 gn
17 1 hG
18 0 hgG
19 0 GG
''','''
0 9 w
1 8 wy
2 8 wyo
3>15 8 0 wyo
layer
3 6 o
4 6 oy
5 6 oy
6 7 y
7 4 r
8 5 o
9 5 oyy
10 6 oy
11 7 y
12 5 o
13 6 oy
14 7 y
2 12 o
3 11 oo
4 11 or
5 11 o
7 13 r
8 12 o
9 11 yo
10 11 or
12 12 r
13 11 oo
14 11 o
layer
14 3 h
15 3 hg
16 2 h.hgg
17 3 hggg
18 4 gGG
mirv 9 hg gG GG
layer
16 8 bbB
17 8 bbB
18 8 BBB
19 8 gn
20 8 hn
21 8 gn
22 8 hn
23 8 gn
24 7 hggG
25 7 GGGG
''')
d('GOLD AND BLUE GREAT SWORD','k=0c1444 d=1838a0 l=3c80f0 L=80c8ff w=fff8c8 y=ffc838 Y=b06c18 n=582c14 g=60e890 G=188058 h=ffffff','''
0 19 w
1 17 wy
2 15 wldY
3 14 wlldY
4>12 13 -1 wlddY
5 13 gg
6 12 gG
9 9 gg
10 8 gG
layer
5 4 w
6 4 wy
7 4 wyy
8 1 w.wyyy
9 1 wywyyY
10 1 wyyyyY
11 0 wwyyyyY
12 2 yyyyY
mirs wy yY Yn
layer
11 5 ggG
12 5 gggG
13 5 GggG
14 6 GG
15 3 lk
16 2 yY
17 1 lk
18 0 yY
19 0 Y
''','''
0 9 w
1 8 wY
2>16 7 0 wldY
5 8 gg
6 8 gG
11 8 gg
12 8 gG
layer
11 4 w
12 4 wy
13 5 wy
14 2 ww.wyy
15 3 wywyy
16 3 wyyyyy
17 1 wwyyyyyY
18 3 yyyyyY
19 5 yYYY
mirv 9 wy yY Yn
layer
16 8 ggG
17 7 gggGG
18 8 gGG
19 9 G
20 8 lk
21 8 yY
22 8 lk
23 8 yY
24 7 wyYn
25 8 YY
''')
d('CRESCENT DOUBLE AXE','k=10142c d=3a4668 m=6c80a0 l=b4c4d8 w=ffffff v=9070e0 V=483090 r=ff4048 R=901c34 b=d08850','''
0 13 w
1 10 wwww
2 8 wwlll
3 8 wllddd
4 7 wlldddd
5 7 wlddddd
6 7 wlddddd
7 7 wl..dd
8 6 wl
9 6 w
mirs wl lm dk
layer
2>18 16 -1 vV
7 11 bR
8 10 bR
12 6 ld
17 1 ld
18 0 lld
19 0 dd
layer
0 19 w
1 17 wl
2 16 ld
3 13 wwm
4 13 rrRd
5 13 rRRd
6 14 ddk
''','''
0 9 w
1 9 w
2 8 wl
layer
2 5 w
3 4 ww
4 3 wll
5 3 wlld
6 2 wlldddd
7 2 wllddddd
8 2 wlldddd
9 3 wlld
10 3 wll
11 4 ww
12 5 w
mirv 9 wl lm dk
layer
3>24 9 0 vV
3 8 wlm
4 8 lmd
5 8 wmd
6 7 wrrRd
7 7 lrRRd
8 8 mdk
11 9 bR
12 9 bR
16 9 ld
17 9 ld
24 8 lldd
25 8 dddk
''')
d('WOODEN PICK','k=34180c d=84501c l=cc8c3c h=ffdc88 r=d83828 R=841c20 p=ff9070 s=a86830 S=5c3014','''
4>18 14 -1 hS
19 0 S
layer
0 10 hhhhhh
1 7 hhhlllllll
2 5 hhlllllll
3 4 hllddd
4 4 dd
mirs hd ll dh
layer
1 14 prr
2 13 prRrR
3 13 RrrRr
4 13 prRrR
5 14 rrRR
6 12 rR
7 11 pR
9 9 rR
''','''
4>25 9 0 hS
layer
0 6 hhhh
1 4 hhllll
2 3 hlllll
3 2 hlldd
4 1 hdd
5 1 d
mirv 9 hl ll dd
layer
0 8 prR
1 7 prrRR
2 7 RRrrR
3 7 prRRr
4 7 rrrRR
5 8 RRk
7 9 rR
8 9 pR
10 9 rR
''')
d('PICK WITH THE BLUE CORE','d=505090 m=8890c8 l=c4ccf4 w=ffffff o=f08848 O=8c3c28 h=ffd0a0 b=2888f0 B=1040a0 c=90e0ff','''
6>17 12 -1 ld
9 9 oO
10 8 oO
13 5 oO
17 0 hoO
18 0 ooO
19 0 OO
layer
0 18 ww
1 17 wd
layer
0 1 wwwww
1 4 llwwwww
2 8 dllwww
3 11 dd
mirs wd ll dw
layer
1 13 hhhh
2 12 hcbbo
3 12 hwcbbO
4 12 hcbbBO
5 12 obbBBO
6 13 oOOO
''','''
7>22 9 0 ld
11 9 oO
12 9 oO
17 9 oO
23 8 hoO
24 8 ooO
25 8 OOO
layer
0 9 w
1 9 l
layer
2 6 w
3 4 wwl
4 3 wwld
5 2 wwd
6 1 wd
7 0 wd
8 0 w
mirv 9 wl ld dd
layer
1 8 hhh
2 7 hcbbO
3 6 hcwbbBO
4 6 hcbbbBO
5 6 hbbbBBO
6 7 obBBO
7 8 OOO
''')
d('WINGED LANCE','k=183058 d=3868b0 m=58a8f0 l=a8e4ff w=ffffff y=ffd050 Y=a86820 r=ff3848 R=981c38 s=d8e4f8 S=88a0d0','''
7>18 11 -1 wY
10 8 wS
11 7 wS
14 4 wS
15 3 wS
19 0 Y
layer
0 19 w
1 17 wl
2 15 wlld
3>6 14 -1 wlmd
layer
1 3 www
2 4 swwwww
3 6 swwwwww
4 9 sswww
5 4 wwww.sww
6 6 swwwwww
7 8 sswww
mirs ws sS
layer
6 10 yyy
7 10 yrRY
8 10 yRRY
9 11 YY
''','''
12>25 8 0 wY
14 8 wS
15 8 wS
18 8 wS
19 8 wS
22 8 wS
layer
0 8 w
1 7 wl
2>8 6 0 wlmd
layer
4 0 w
5 0 www
6 0 swwwww
7 2 swwwww
8 0 ww.swww
9 1 swwwwww
10 3 sswww
mirv 8 ws sS
layer
9 7 yyy
10 6 yrrRY
11 7 yRY
12 8 Y
''')
d('MOLTEN GREATBLADE','k=2c1018 r=9c1c18 R=e03c18 o=ff8418 y=ffd034 w=fffcc8 S=806c74 s=503c48 t=c0b0b0','''
0 19 w
1 17 wy
2 15 wyyo
3 14 wyyoR
4 13 wyyRs
5 12 wyoSsk
6 11 wyySsk
7 10 wyyyRk
8 9 wyyRyRk
9 8 wyoSsRk
10 7 wyySssk
11 6 wyyyRsk
12 6 yyRyRk
13 7 oSsRk
layer
7 1 w
8 2 yo
9 2 oR
10 3 tS
11 3 tSs
12 4 tSs
13 5 SSs
14 6 Sss
15 7 sskR
16 9 Ro
17 11 oy
layer
14 4 oR
15 3 kk
16 2 oR
17 1 kk
18 0 tS
19 0 Ss
''','''
0 9 w
1 8 wyo
2 7 wyyR
3 7 wyyRk
4 7 wyosk
5 7 wySsk
6 7 wyyRk
7 7 wyoyk
8 7 wySRk
9 7 wySsk
10 7 wyosk
11 7 wyyRk
12 7 wyoyk
13 7 wySRk
14 7 wySsk
15 7 wyosk
layer
14 1 w
15 1 yo
16 2 oRtSSSSssRo
17 4 tSSSSssk
18 6 Sssk
14 14 y
15 13 oy
layer
19 8 oR
20 8 kk
21 8 oR
22 8 kk
23 8 oR
24 7 tSsk
25 8 ss
''')
d('GLOWING RING STAFF','k=200830 d=641c98 v=a838e0 l=e888ff w=ffe8ff P=c81070 y=ffd040 h=fffff0','''
10>18 8 -1 lv
19 0 v
layer
0 10 llllv
1 9 lvvvvvd
2 8 lvdkkkdvd
3 7 lvdkPyPkdvd
4 7 lvkPyhyPkvd
5 7 lvkyhhhykvd
6 7 lvkPyhyPkvd
7 7 vvdkPyPkdvd
8 8 vvdkkkdvd
9 9 vvvvvvd
10 10 ddddd
layer
0 6 w
1 7 l
0 19 w
1 18 l
1 17 l
10 16 d
11 17 d
12 4 w
13 4 l
15 5 vd
16 1 w
17 1 l
''')
d('JEWELLED BOW','k=402008 d=885010 v=d09420 l=f8cc40 w=fff8cc s=f4ecd8 y=ffc040 Y=9c5418 b=2888f0 B=1040a0 c=a0e8ff','''
2>17 6 0 s
layer
0 4 ww
1 5 vll
2 7 vll
3 9 vll
4 10 dvl
5 11 dvl
6 12 dvv
4 14 w
5 14 l
19 4 vd
18 5 vvl
17 7 vvl
16 9 vvd
15 10 dvd
14 11 dvd
13 12 dvd
14 14 d
15 14 d
layer
7 11 yyyyY
8 11 ycbbY
9 11 ywcbBY
10 11 yccbBY
11 11 ybbBBY
12 11 YYYYY
''')
d('MINIGUN','k=181c10 d=3c4420 m=68702c l=98a044 h=dce488 K=10142c D=3a4668 M=8494ac L=c8d4e4 W=ffffff b=a05c30 B=502818 y=ffcc48 Y=a86018 r=ff4828','''
3 5 WWWWM
4 5 L...M
5 5 L...M
6 2 hhhhhhhhhh
7 1 Mllllllllll
8 0 MDlrllkkllm
9 0 DKmmmmmmmmm
10 0 KKddddddddd
layer
5 13 M
5 17 M
6 12 WMWWWMWW
7 12 KDKKKDKK
8 12 WMWWWMWW
9 12 KDKKKDKK
10 12 MDMMMDMK
layer
9 6 hhhh
10 5 hkkkkm
11 4 hlkyYkm
12 4 llkYykd
13 4 lmkkkkd
14 5 mmdddk
15 6 kkkk
9 10 yY
10 11 y
layer
11 2 bB
12 1 bB
13 1 bB
14 0 bB
''')
