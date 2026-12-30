"""The small pictures (16x16) of the weapons, part 2."""
from pix import *
I={}
def i(name,pal,rows,extra=''): I[name]=draw(pal+' '+extra,rows,16,16)
i('CRESCENT DOUBLE AXE','k=10142c d=3a4668 m=6c80a0 l=b4c4d8 w=ffffff v=9070e0 V=483090 r=ff4048 R=901c34 b=d08850 h=ffc0b0','''
0 6 wwww
1 4 wwllm
2 3 wllmmd
3 3 wlmmddd
4 2 wllmmddd
5 2 wlmmddd
6 2 wlmdd
7 2 wlm
8 3 wl
mir wl lm md dk
layer
8>13 7 -1 vV
0 14 w
1 13 wl
2 12 wm
14 0 lm
15 0 md
layer
3 9 rrr
4 8 rhrrR
5 8 rrrrR
6 8 rrrR
7 8 RRR
''')
i('GILDED REAPER','k=401838 d=8c3478 m=cc60b8 l=f49ce4 w=fff0ff g=f8c840 G=b87820 q=684010 h=fff4b0 s=b8b8c8 S=78788c T=404050','''
0 5 ll
1 6 lllmm
2 8 llmmm
3 10 lmmd
4 11 lmmd
5 11 llmd
6 12 lmd
7 12 lmd
8 12 lmd
9 11 llmd
10 11 lmd
11 10 lmd
12 9 lmd
13 7 llm
14 6 ll
layer
4 10 hg
5 9 sS
6 8 sS
7 7 gG
8 6 sS
9 5 sS
10 4 gG
11 3 sS
12 2 sS
13 1 gG
14 0 hg
15 0 gG
''')
i('GOLD AND BLUE GREAT SWORD','k=0c1444 d=1838a0 l=3c80f0 L=80c8ff w=fff8c8 y=ffc838 Y=b06c18 n=582c14 g=60e890 G=188058 h=ffffff','''
0 13 hy
1>7 11 -1 Lllld
2 12 y
1 14 Y
2 12 gd
3 11 gg
5 9 gG
6 9 ld
7 5 Lld
layer
4 4 y
5 3 yy
6 3 yyy
7 0 wyyyy
8 1 yyyy
9 2 yyy
mir yY wy
layer
7 5 gg
8 5 wggG
9 5 gggG
10 6 GG
11 3 lk
12 2 ld
13 1 yY
14 0 wyY
15 0 yY
''')
i('TIDE SCEPTER','k=082840 d=105880 m=2090c0 l=60d8f0 w=f0ffff h=ffffff P=c0b8d8 g=a0f060 G=409030 n=a8a8c0 b=686888 q=383850','''
0 7 www
0 11 ww
1 5 wlldllll
1 13 lw
2 4 wlldlldlldlm
3 4 lldlldlldllm
4 4 ldlldlldlldm
5 5 dllldldlldm
6 6 dlldldldm
7 7 dlldldm
8 8 dldlm
9 8 gwwg
10 7 ggwwPG
11 7 GPwG
12 4 nb
11 5 nb
13 3 nb
14 2 nb
15 1 mm
''','d=1878a8')
i('SUNFORK LANCE','k=401808 d=8c4010 m=d07818 l=f8b030 w=fff0b0 o=f86818 y=ffd840 h=ffffe0 n=a86028 b=703818 q=381808','''
0 14 w
1 13 wl
2 12 lm
3 11 lm
1 9 w
2 8 wl
3 7 wl
4 7 ll
5 7 l
6 14 m
5 13 lm
7 12 lm
6 13 l
8 11 mm
layer
4 9 yyhh
5 8 yhhyyo
6 8 yhyyoo
7 8 yyyoo
8 8 yooo
9 8 oo
layer
9 6 nb
10 5 lm
11 4 nb
12 3 nb
13 2 lm
14 1 nb
15 0 md
''')
i('SILVER PIKE','k=20242c d=505868 m=8890a0 l=c4ccd8 w=ffffff n=e0a050 b=a86830 B=603818 p=605878 P=403c58 q=242038','''
0 14 ww
1 13 wwl
2 12 wwlm
3 11 wwlm
4 11 wlm
5 10 lm
6 8 nnB
7 8 bB
8 7 pP
9 6 pP
10 5 lm
11 4 pP
12 3 pP
13 2 pP
14 1 lm
15 0 md
''')
i('NEBULA ROD','k=140828 d=382090 m=6444d4 l=a898ff w=f4f4ff p=ff70d0 P=b83890 c=90f0ff C=3088c0 n=6858b8 b=402c88 q=201050','''
0 7 llll
1 5 lwllmmm
2 4 lwlmmpmmd
3 4 llppppmmd
4 4 lmpppmmdd
5 4 mmmmpppmd
6 4 mppppmmdd
7 5 mmmmmdd
8 6 dmddd
layer
1 13 c
2 13 cc
3 14 c
4 13 cc
5 12 cc
6 11 cc
7 9 cc
8 6 cccc
9 3 cccc
8 2 c
7 2 C
layer
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''')
i('BRONZE EDGE','k=2c1410 d=6c3820 D=8c4c28 l=d08850 w=ffdcac n=3c2018 b=885030 h=fff4d8','''
0 13 ww
1 11 wlld
2>6 10 -1 wlDld
7 5 wlDld
8 6 lDd
layer
5 3 wl
6 2 wllD
7 3 llD
8 4 lhD
9 5 lDd
10 6 lDd
11 7 DDhd
12 8 Ddd
13 9 d
layer
10 4 bn
11 3 bn
12 1 wl
13 0 wlD
14 1 lDd
15 2 Dd
''')
i('VERDANT REPEATER','k=0c2410 d=1c5c28 m=30983c l=74dc58 w=e4ffb0 y=ffe060 s=e8f0d8 n=c08848 b=805028 q=44280f c=60e0c0','''
0 9 w
1 9 lm
2 10 lm
3 11 lm
4 12 lm
5 12 lm
6 12 llm
7 12 wllm
8 12 lmm
9 12 lm
10 12 md
11 11 md
12 10 md
13 9 md
layer
2 9 s
3 8 s
4 8 s
10 8 s
11 8 s
12 9 s
layer
1 2 y.y.y
2 1 lllllll
3 1 lymymym
4 1 mymymyd
5 1 mmmmmdd
layer
6 0 nnnnnnnnnnnn
7 0 nbbbbbbbbbbb
8 0 bqqqqqqqqq
9 2 bbq
10 1 nbb
11 1 bbq
''')
i('IRON ONSLAUGHT','k=181c24 d=3c444c m=6c7880 l=a4b0b8 w=f0f8fc r=d84020 R=702010 o=f08838 c=50e0f0 C=2080a0 h=e8ffff n=b06038 b=783820 q=401c10','''
2 3 wwwww
3 3 md..md
4 0 wwwwwwwwww
5 0 wllkkklllw
6 0 lllllllllm
7 0 mmmmmmmmmm
8 3 mm.m..mm
9 2 nb..m.lmd
10 2 nb..m..lm
11 1 nbq....lmd
12 1 bbq
layer
2 10 oooooo
3 10 oRRRRr
4 10 oRhccr
5 10 oRhccr
6 10 oRccCr
7 10 oRcCCr
8 10 orrrrr
''')
i('CLOCKWORK BLASTER','k=201810 d=585048 m=908878 l=c8c0a8 w=fffcec n=e8b048 b=a87028 q=583410 y=fff0a0 r=d04828','''
1 7 nn
2 6 nqqn
2 3 n
3 4 nnnnn
3 1 n
4 3 nnnnnnb
4 0 ynb
5 1 nnbqqbnn
6 1 nnqyrqnn
7 1 nnqrrqnb
8 1 nnbqqbnb
9 0 nnnnnnbb
10 1 bnnbnbb
11 0 nnb..b
12 0 nb
13 0 nbb
layer
3 9 mwwwwww
4 9 md.n.n
5 9 lwwwwww
6 9 md.n.n
7 9 lwwwwww
8 9 md.n.n
9 9 mwwwwww
10 9 dd.b.b
''')
i('EMERALD SABER','k=102838 m=7890a8 l=c8d8e4 w=ffffff t=30b0b0 T=186078 c=a0f0e8 g=38a848 G=185030 h=b0f090 r=a02838 R=581428 s=a8a898 S=605c58','''
0 13 www
1 11 wwwll
2 9 wwwllm
3 8 wwllm
4 7 cwllm
5 6 ccctT
6 5 hcttT
7 5 httT
8 5 ggT
9 5 gG
layer
6 2 sw
7 3 sw
8 4 s
9 4 ws
10 5 ss
11 6 ss
12 8 s
13 8 s
14 6 ss
15 2 sssS
layer
11 3 rR
10 4 rR
12 2 rR
13 1 rR
14 0 ws
15 0 sSss
''')
i('VOID PISTOL','k=0c0418 d=381858 m=6c3098 l=b060d8 w=f8d8ff p=ff60f0 P=9020a0','''
2 3 lw
2 10 l
3 1 wllllllllllll
4 0 lmmmkkkmmmmmmwp
5 0 lmmkPpPkmddddwp
6 0 dmmkpwpkd
7 1 mmkPpPkd
8 1 lmdkkkd
9 1 lmd..k
10 0 lmmdkk
11 0 lmmd
12 0 lmd
13 0 ddd
''')
i('COPPERHAND REVOLVER','k=2c1008 d=6c2c14 m=b05c2c l=ec9c58 w=ffe8c4 s=d0d4dc S=80848c D=44484c n=8c5030 b=5c3018 q=301808','''
2 0 ss
3 1 ss
2 4 sssss
3 4 SSSSwllllll
4 1 SSlldlldlllllm
5 1 SDlldlldmmmmmm
6 1 SSlldlldmddddd
7 0 nSlldlldSssss
8 0 nnDddmddSSSS
9 0 nnbSSSSS
10 0 nbbS..S
11 0 nbbSSS
12 0 nbb
13 0 bbq
''')
i('MINIGUN','k=181c10 d=3c4420 m=68702c l=98a044 h=dce488 K=20283c M=8494ac W=ffffff b=a05c30 B=502818 y=ffcc48 Y=a86018 r=ff4828 R=8c1818 G=c07028 g=ffb060','''
1 3 kkkk
2 2 k....k
3 1 hhhhhmd
4 0 hlllllmdWWgWWWgW
5 0 lrrlllmdMMGMMMGM
6 0 lrRlllmdKKGKKKGK
7 0 llllllmdWWgWWWgW
8 0 llllmmmdMMGMMMGM
9 0 mmmmmmddKKGKKKGK
10 0 yYyYmmddWWgWWWgW
11 0 yYyYyYd.MMGMMMGM
12 1 bB.yY
13 0 bbB..yY
14 0 bB
''')
i('OBSIDIAN REPEATER','k=080410 d=241838 m=4c3870 l=9880c8 w=f4e8ff e=ece0bc E=a89870 F=5c5038 r=ff3030 R=901020 u=4878e0 U=243c90 V=101c50','''
0 9 w
1 8 ll
2 4 eeee.wl
3 3 eeeeEEwll
4 3 eeeeEEmwlll
5 0 l.ekkkkEddmlll
6 0 lmekrrkEwwwwwwl
7 1 mekrRkEmmmmllww
8 1 deekkEEdddddmm
9 1 deeeEEFwwwllll
10 3 eEEEFdmmmmmm
11 2 uueEF..ll
12 1 uuU....d
13 1 uUV
14 0 uUV
15 0 UV
''')
i('CHAOS NOVA STAFF','k=1c0830 d=582080 m=9838c8 l=d880f8 w=fff0ff p=ff70e0 P=b02898 h=ffd0f8 c=70e8ff n=7848a0 b=4c2c70 q=281440','''
0 6 wl
1 4 wlm
2 3 wl
3 3 lm
4 3 lm
0 12 lm
1 13 lmd
2 14 ld
3 14 md
4 14 d
8 4 md
9 5 md
10 6 lmm
10 11 mm
9 13 md
8 14 md
0 9 c
11 13 c
5 1 c
layer
1 9 p
2 9 p
3 8 php
4 7 phwhp
5 5 pphwwwhppP
6 7 phwhp
7 8 php
8 9 p
9 9 P
layer
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''')
i('DOOMBRINGER WAND','k=180410 d=481040 m=8c2c70 l=d068a8 w=ffd8f0 r=d02020 R=801018 o=ff8020 y=ffe040 n=703058 b=481c40 q=240c20','''
0 7 w
1 5 wl
2 5 ll
3 1 w.wll
4 2 llllm
5 4 lmm
6 5 lmm
7 6 mmm
8 6 mmmmm
9 7 mmmmmmm
10 9 mmdmmm
7 14 w
8 13 ll
9 13 ll
11 10 d.lm
12 10 l..l
layer
1 9 rrrr
2 8 roooor
3 8 oyyyyo
4 8 oykkyo
5 8 oykkyo
6 8 royyor
7 9 RrrR
layer
9 6 nb
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 ld
''')
i('STEEL BROADSWORD','k=10142c d=3a4668 l=b4c4d8 w=ffffff m=8492a8 B=a06c40 b=40281c r=f03840 R=88182c p=ffc8b8 g=d8a850 G=7c5428 h=ffe8a8 q=382414','''
0 13 ww
1 11 wllm
2 10 wlkld
3 9 wlkld
4 8 wlkld
5 7 wlkld
6 6 wlkld
7 6 lkld
8 7 ld
layer
4 3 h
5 1 h.hg
6 1 hggg
7 2 gggg
8 3 ggg
9 4 gG
mir hg gG
layer
7 6 rR
8 5 prR
9 5 rrR
10 5 RR
11 3 Bb
12 2 Bb
13 1 Bb
14 0 hgG
15 0 gG
''')
i('FROST CLEAVER','k=182030 d=48546c s=74849c l=a4b4c4 w=ffffff c=a0fcf8 C=48c0d8 B=2070a0 r=f03848 R=88182c p=ffd0d0','''
0 11 cccc
1 10 cccCB
2 9 ccCCBB
3 8 wllssd
4 7 wllksd
5 6 wllssd
6 5 wllksd
7 5 llssd
8 5 lssd
9 6 sd
layer
5 2 p
6 2 rr
7 2 rR
8 3 rs
9 4 rrs
10 4 rRss
11 7 sR
12 8 rR
13 9 rrr
layer
11 3 sd
12 2 sd
13 1 sd
14 0 ls
15 0 sd
''')
i('MOLTEN GREATBLADE','k=2c1018 r=9c1c18 R=e03c18 o=ff8418 y=ffd034 w=fffcc8 S=806c74 s=503c48 t=c0b0b0','''
0 14 w
1 10 y.wys
2 11 yosk
3 9 wyoss
4 8 wyyRsk
5 7 wyosss
6 6 wyyoRs
7 5 wyyoss
8 5 yyoRs
9 6 oRs
10 7 R
layer
6 1 yo
7 1 oo
8 2 tS
9 3 tS
10 4 tS
11 5 tS
12 6 So
13 7 oo
14 8 oR
layer
11 3 oR
12 2 tR
13 1 oR
14 0 tS
15 0 SS
''')
i('VENOM BLADE','k=083028 t=30d088 g=18905c G=0c5040 y=f8f848 Y=90b820 w=e8ffb0 o=f08838 O=8c3c18 h=ffd090 f=ffffff n=582818','''
0 14 t
1 12 ttg
2 11 tgyy
3 11 tgy
4 9 ttgyY
5 7 ttgyy
6 6 tggy
7 6 tgyy
8 5 tggy
9 5 tgyY
layer
7 1 ooo
8 0 oooooo
9 0 oO.ooo
10 0 f..oooO
11 5 oOOOO
12 3 oO..OO
13 2 oO..oO
14 1 oO.foO
15 0 oO
''')
i('GILDED SPEAR','k=402008 d=905010 m=d89018 l=ffd048 w=fff8c8 r=e83038 R=901428 n=c08040 b=885024 q=48280c','''
0 14 w
1 12 wlm
2 10 wllmm
3 8 wlllmm
4 6 wwlllmmm
5 9 llmmm
6 9 lmmm
7 10 lmm
8 11 mm
9 11 md
10 11 m
layer
6 8 rr
7 7 rrrR
8 7 rR.r
9 8 rr
10 9 rR
11 10 rr
12 11 R
11 7 r
12 8 R
layer
8 6 nb
9 5 nb
10 4 nb
11 3 nb
12 2 nb
13 1 nb
14 0 nb
15 0 l
''')
i('INFERNO BLADE','k=3c1010 r=b81c10 R=e84010 o=ff8c18 y=ffd038 w=fffcc8 g=f0a830 G=8c4818 h=ffe8a0 n=5c2420','''
0 14 w
1 12 yy
2 11 wyo
3 9 owyoR
3 6 o
4 6 oooyyyoR
5 6 oyyyyyoRr
6 5 oyywyyyoR
7 5 Royyyyyoo
8 6 RoyyyoRR
9 7 RoooR.r
10 8 RrR
layer
5 1 h
6 1 hg
7 2 hg
8 2 hgG
9 3 hgG
10 4 ggG
11 5 gGG
12 6 GgggG
layer
12 2 nG
13 1 nG
11 3 nG
14 0 hg
15 0 gG
''')
i('EMBER SABER','k=2c1010 r=8c1c10 R=d04010 o=ff8818 y=ffc830 w=fff8b0 n=4c1c14','''
0 14 w
1 12 wyo
2 10 wyyoo
3 9 wyo.oR
4 8 wyo.oR
5 7 wyo.oR
6 6 wyo.oR
7 5 wyo.oR
8 5 yo.oR
9 5 yooR
layer
6 2 o
7 1 o.o
8 2 ooy
9 1 oooR
10 3 oRRR
11 6 RRoo
12 6 oR
13 7 o
layer
11 3 nr
12 2 nr
13 1 nr
14 0 yo
15 0 oR
''','n=a83818')
i('FROST LANCE','k=0c3040 d=1c6880 m=38a8b8 l=80e8e0 w=f4ffff c=c0fff8 r=e02840 R=881028 h=ffb0b0 n=a85c30 b=703818 q=3c1c10 s=dce4f0 S=8890a8','''
0 6 w
1 6 wl
2 6 wll
3 7 wll
4 7 lll
0 14 w
1 12 wlm
2 11 wlm
3 10 llm
4 9 llm
5 12 wll
6 11 lmmlw
7 11 mml
layer
5 8 hrrR
6 8 rrR
7 7 sS
8 6 nb
9 5 nb
10 4 sS
11 3 nb
12 2 nb
13 1 nb
14 0 sS
15 0 S
''')
i('SHADOWBEAM STAFF','k=08040c d=241430 m=483058 l=9070a8 w=ffffff p=f850f0 P=8820a0 n=884880 b=582858 q=2c1430','''
0 14 pw
1 13 pwp
2 12 pwp
3 11 pwp
4 10 pwp
5 9 pwp
6 8 pwp
7 7 pwp
8 6 pwp
9 6 wP
layer
0 7 l
1 6 lmm
2 4 l.mmm
3 5 mmmm
4 5 mmdd
5 6 mdd
6 6 md
5 13 lm
6 12 lmm
7 10 mmmd
8 9 mmmd
9 9 mdd
10 11 d
layer
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''','m=684c80 d=443058')
i('IRON BATTLEAXE','k=181828 d=343850 m=586078 l=98a0b4 w=f0f4f8 p=6c5090 P=443060 q=241838','''
0 5 wwww
1 3 wwlll
2 2 wwllmm
3 2 wllmmmd
4 2 wlmmmddd
5 2 wlmmddd
6 1 wlmmddd
7 1 wlm.dd
8 1 wl
mir wl lm md dk
layer
0 13 wl
1 12 wm
2 11 lm
3>13 11 -1 pP
14 0 pP
15 0 lm
''','k=2c3450 d=505c78 m=8490ac l=c4d0e4 w=ffffff')
