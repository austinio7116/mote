"""First batch in the hard style: the first twelve again. Every one is written out by itself."""
from pix import *
N={}
def w(name,o,p,r): N[name]=(o,draw(p,r))
w('WOODEN SWORD',0,'k=2c1610 d=7c4424 l=cc8c4c w=f8d8a0 m=a46838 r=e8dcb8 R=8c7858 g=80d840 G=2c7830','''
0 28 w
1 27 wlk
2 26 wllk
3>17 25 -1 wlldk
7 24 k.
12 19 k.
8 22 m
9 21 m
13 17 m
14 16 m
15 15 m
18 10 lldk
19 10 ldk
20 11 k
layer
15 4 wl
16 4 wlm
17 5 wlm
18 6 wlm
19 7 wrR
20 8 rrR
21 9 RrR
22 10 Rmd
23 11 mmd
24 12 mmd
25 13 mdk
26 14 kk
layer
11 3 g
12 3 gG
13 3 gG
14 4 gG
layer
21 7 rR
22 7 rR
23 6 lm
24 5 rR
25 4 rR
26 3 lm
27 2 lm
28 1 wlk
29 1 lmk
30 2 kk
''')
w('PURPLE GEM SWORD',5,'k=200830 d=602090 v=9838d8 l=dc80ff w=ffe0ff b=5848c0 B=281860 y=ffd048 Y=a86018 r=ff3040 R=981030 h=ffc0b0','''
0 30 w
1 28 wl
2 26 wlvd
3 24 wlbBdv
4 23 wlbBBdv
5>17 22 -1 wlbBBdv
18 10 lbBBdv
19 11 bBBdv
layer
5 19 ww
6 17 wwll
7 19 v
11 13 ww
12 11 wwll
13 13 v
mirs wl lv vd
layer
7 5 w
8 5 w
9 5 wl
10 5 wl
11 5 wlv
12 5 wlv
13 5 wllv
14 5 wllv
15 6 wllv
16 6 wllv
17 7 llv
18 0 wwwwwwlv
19 2 llllllv
20 5 vvvv
mirs wl lv vk dk
layer
17 9 yyyy
18 8 yhrrrY
19 8 yrrrRY
20 8 yrrRRY
21 9 YYYY
layer
22 7 vd
23 6 ld
24 5 vk
25 4 ld
26 3 vk
27 2 ld
28 1 yY
29 0 yhrY
30 1 YY
''')
w('FLAMING SWORD',3,'k=501010 r=c02410 o=ff7414 y=ffc824 w=fffcc0 g=f0a840 G=8c4818 h=ffe8a0 b=50a8ff B=1c3c90 n=5c2c20','''
0 30 w
1 28 wy
2 27 wyo
3 25 wwyo
4 24 wwyor
5 23 wwyyor
6>17 22 -1 wwyyor
18 10 wyyor
19 11 yor
layer
3 23 o
4 22 oy
5 21 oyy
6 21 oy
2 19 r
3 19 ro
4 18 ro
5 18 roy
6 18 roy
7 18 rooy
8 18 roy
9 18 oy
8 14 o
9 13 oy
10 13 oyy
11 13 roy
12 14 oy
13 13 oy
11 9 r
12 9 ro
13 9 roy
14 9 rooy
15 10 ooy
16 10 oy
layer
6 28 or
7 27 yoor
7 31 r
8 26 oorr
9 25 orr
9 24 yoor
12 22 or
13 21 yoorr
14 20 yoooorr
15 19 yoor
16 18 oorr
17 16 yor
18 15 yoorr
19 14 oor
layer
13 5 h
14 5 hg
15 3 h.hg
16 3 hg.hg
17 4 hgghg
18 5 hgggG
19 6 hgGG
20 7 G
mirs hg gG GG
layer
19 8 hbb
20 8 bbB
21 9 BB
layer
22 6 gn
23 6 hG
24 5 nn
25 4 hG
26 3 nn
27 2 hG
28 1 hg
29 0 hggG
30 1 GG
''')
w('GOLD AND BLUE GREAT SWORD',22,'k=0c1444 d=1838a0 l=3c80f0 L=80c8ff w=fff8c8 y=ffc838 Y=b06c18 n=582c14 g=60e890 G=188058 h=ffffff','''
0 30 h
1 28 wy
2 26 wLdY
3 24 wLllddY
4>18 23 -1 wLlldddY
19 9 LlldddY
20 10 llddY
layer
6 24 hg
7 22 hggG
8 21 ggG
9 21 GG
12 18 hg
13 16 hggG
14 15 ggG
15 15 GG
layer
9 7 w
10 7 wy
11 7 wyy
12 7 wyy
13 3 ww.wyyy
14 3 wyywyyy
15 3 wyyyyyyY
16 4 wyyyyyY
17 0 wwwwyyyyyY
18 1 yyyyyyyyY
19 4 yyyyyY
20 5 YyyyY
21 6 YyY
mirs wy yY Yn
layer
17 10 GGG
18 9 GhggG
19 8 GhgggG
20 8 GggGG
21 9 GGG
layer
23 6 lk
24 5 yY
25 4 lk
26 3 yY
27 2 lk
28 0 wyY
29 0 yyYn
30 0 .Yn
''')
w('CRESCENT DOUBLE AXE',20,'k=10142c d=3a4668 m=6c80a0 l=b4c4d8 w=ffffff v=9070e0 V=483090 r=ff4048 R=901c34 b=d08850 h=ffc0b0','''
0 21 ww
1 17 wwwwll
2 15 wwllllm
3 14 wlllmdd
4 14 wllmddd
5 13 wllmdddd
6 13 wllmddddd
7 13 wlmddddddd
8 13 wlmddddddd
9 12 wllm..dddd
10 12 wlm.....d
11 12 wl
12 12 w
mirs wl lm md dk kk
layer
0 21 ww
layer
3>27 26 -1 lvV
11 18 bbR
12 17 bbR
17 12 lmd
18 11 lmd
23 6 lmd
24 5 lmd
27 1 wlmd
28 0 wlmmd
29 0 lmmdk
30 1 mdk
layer
0 30 w
1 28 wl
2 27 wlk
3 26 lmd
4 25 lmd
5 22 wwwmd
6 21 wrrRmd
7 21 wrhRRd
8 21 lrRRRd
9 21 mRRRdk
10 22 dddk
''')
w('WOODEN PICK',83,'k=34180c d=84501c l=cc8c3c h=ffdc88 r=d83828 R=841c20 p=ff9070 s=a86830 S=5c3014','''
4>28 25 -1 hsS
29 0 hsS
30 1 SS
layer
0 18 hhhhhhh
1 14 hhhhllllllll
2 11 hhhlllllllllll
3 9 hhlllllllllllll
4 8 hlllldddddll
5 7 hlddd
6 7 dd
mirs hd ll dh
layer
1 22 hhhhhr
2 21 prrrrrR
3 21 RRRRrRRr
4 21 prrRprrR
5 22 RRprrRRR
6 21 .prRRprR
7 21 prRRprrR
8 20 prR..RRR
9 20 RR
10 19 pR
12 17 pR
13 16 rR
''')
w('PICK WITH THE BLUE CORE',98,'k=18183c d=505090 m=8890c8 l=c4ccf4 w=ffffff o=f08848 O=8c3c28 h=ffd0a0 b=2888f0 B=1040a0 c=90e0ff','''
9>27 20 -1 lmd
11 18 hoO
12 17 hoO
17 12 hoO
18 11 hoO
27 1 hoO
28 0 hooO
29 0 ooOO
30 1 OO
layer
0 29 ww
1 27 wwlm
2 26 wwlmd
3 26 wlmd
layer
1 3 wwwwwwww
2 6 lllwwwwwww
3 9 dddllwwwwww
4 13 dddlllwww
5 16 dddll
mirs wd ll dw
layer
2 20 hhhhhh
3 19 hooooooO
4 18 hocccbboO
5 18 hocwcbbbO
6 18 hoccbbbBO
7 18 hobbbbBBO
8 18 oobbbBBBO
9 19 oObbBBOO
10 20 OOOOOO
''')
w('GLOWING RING STAFF',15,'k=200830 d=641c98 v=a838e0 l=e888ff w=ffe8ff p=ff50b0 P=8c1070 y=ffe050 h=fffff0','''
15>28 14 -1 lvd
29 0 lvd
30 0 vd
layer
1 18 llllllv
2 16 lllvvvvvvvv
3 15 llvvddddddvvv
4 14 llvdkkkkkkkdvvd
5 14 lvvkkkPyPkkkdvd
6 13 llvdkkPphpPkkdvvd
7 13 lvdkkPpyhypPkkdvd
8 13 lvdkPpyhhhypPkdvd
9 13 lvdkyhhhwhhhykdvd
10 13 lvdkPpyhhhypPkdvd
11 13 lvdkkPpyhypPkkdvd
12 13 vvvdkkPphpPkkdvdd
13 14 vvdkkkPyPkkkdvd
14 14 vvvdkkkkkkkdvvd
15 15 vvvdddddddvvd
16 16 vvvvvvvvvdd
17 18 ddddddd
layer
0 11 w
1 12 wl
2 13 wll
3 13 lll
0 29 w
1 27 wl
2 27 lv
11 10 wll
12 11 vvv
15 28 vd
16 27 vvd
17 29 d
layer
18 8 w
19 8 ll
20 8 v
23 3 w
24 3 ll
25 3 v
23 9 v
24 8 vvd
18 14 v
19 13 vvd
''')
w('JEWELLED BOW',10,'k=402008 d=885010 v=d09420 l=f8cc40 w=fff8cc s=f4ecd8 y=ffc040 Y=9c5418 b=2888f0 B=1040a0 c=a0e8ff','''
3>28 9 0 s
layer
0 6 ww
1 7 wll
2 8 wvll
3 10 dvll
4 11 ddvll
5 13 ddvll
6 15 kdvl
7 16 kdvl
8 17 kdvll
9 18 kdvll
10 19 kdvl
11 19 kdvv
7 23 w
8 22 l
layer
31 6 dk
30 7 vdk
29 8 lvdk
28 10 lvd
27 11 llvd
26 13 llvd
25 15 llvd
24 16 llvd
23 17 lvvd
22 18 lvvd
21 19 lvd
20 19 lvd
22 22 v
23 23 d
layer
12 18 yyyyy
13 17 ycccbY
14 17 ycwcbbY
15 17 yccbbbY
16 17 ybbbbBY
17 17 ybbbBBY
18 17 ybbBBY
19 18 YYYYY
''')
w('WINGED LANCE',13,'k=183058 d=3868b0 m=58a8f0 l=a8e4ff w=ffffff y=ffd050 Y=a86820 r=ff3848 R=981c38 s=d8e4f8 S=88a0d0 t=506090','''
12>28 17 -1 wyY
14 15 wSt
15 14 wSt
18 11 wSt
19 10 wSt
22 7 wSt
23 6 wSt
26 3 wSt
27 2 wSt
29 1 Yk
30 0 Y
layer
0 30 w
1 28 wl
2 26 wlld
3 25 wllmd
4 24 wllmdk
5 23 wllmdk
6 22 wllmdk
7 21 wllmdk
8 20 wllmdk
9 20 lmmdk
10 20 mddk
layer
2 5 www
3 6 swwwww
4 8 swwwwwww
5 10 sswwwwwww
6 13 ssswwwww
7 5 wwww....sswww
8 7 swwwwwwwwwwww
9 10 swwwwwwwww
10 12 sswwwwww
11 15 ssss
mirs ws sS St
layer
9 19 yyy
10 18 yrrrY
11 18 yrRRY
12 18 YRRY
''')
w('MOLTEN GREATBLADE',41,'k=2c1018 r=9c1c18 R=e03c18 o=ff8418 y=ffd034 w=fffcc8 S=806c74 s=503c48 t=c0b0b0','''
0 30 w
1 28 wy
2 26 wwyo
3 24 wwyyo
4 22 wwyyoR
5 21 wwyyoRk
6 20 wwyyoRsk
7 19 wwyyosssk
8 18 wwyysSssk
9 17 wwyoSSssk
10 16 wwyooSssk
11 15 wwyyyoRsk
12 14 wwyyoyyoRk
13 13 wwyosRoysk
14 12 wwyoSSsRsk
15 11 wwyooSsssk
16 10 wwyyyoRssk
17 9 wwyyoyyoRk
18 8 wwyosRoysk
19 9 yoSSsRsk
20 10 oSssssk
21 11 Ssssk
layer
13 3 w
14 3 wy
15 4 yo
16 4 yoR
17 5 tS
18 5 tSs
19 6 tSs
20 7 tSs
21 8 SSs
22 9 Sss
23 10 Sss
24 11 Sssk
25 12 ssk
26 13 RoR
27 14 oyo
28 16 y
layer
23 6 oR
24 5 kk
25 4 oR
26 3 kk
27 2 oR
28 1 tS
29 0 tSs
30 1 sk
''')
w('MINIGUN',35,'k=181c10 d=3c4420 m=68702c l=98a044 h=dce488 K=10142c D=3a4668 M=8494ac L=c8d4e4 W=ffffff b=a05c30 B=502818 y=ffcc48 Y=a86018 r=ff4828 R=8c1818','''
5 9 LWWWWWWM
6 8 LMDDDDDDMK
7 8 LD......MK
8 8 LD......MK
9 6 hhhhhhhhhhhh
10 3 hhhhhhhhhhhhhhhhh
11 2 Lllllllllllllllllm
12 1 LMlllllllllllllllmd
13 0 LMDlmmmmmmmmmkkkmmd
14 0 MMDlmrRmmmmmmkkkmmd
15 0 MDKlmRRmmmmmmmmmmmd
16 0 DKKmddddddddddddddd
17 1 KKkkkkkkkkkkkkkkkkk
layer
9 19 LWWWLWWWWWWLW
layer
8 22 LM
8 27 LM
9 19 LLWWMWWWWMWWW
10 19 MMLLMLLLLMLLK
11 19 DKKLMKKKKMKKK
12 19 LLWLMWWWWMWWW
13 19 MMLLMLLLLMLLK
14 19 DKKLMKKKKMKKK
15 19 LMMLMMMMMMMMM
16 19 DDDMDDDDDDDDK
17 22 DK
17 27 DK
layer
15 10 hhhhhh
16 9 hllllllm
17 8 hllkkkklmd
18 7 hllkyYyYkmmd
19 7 hlmkYyYykmdd
20 7 hlmkyYyYkmdk
21 7 llmkYyYykddk
22 8 lmmkkkkddk
23 9 mmddddddk
24 10 dkkkkkk
layer
15 17 yY
16 16 yYyY
17 17 yYyY
18 18 yY
layer
18 4 bbB
19 3 bbB
20 3 bbB
21 2 bbB
22 2 bbB
23 1 bbB
24 1 BBB
''')
