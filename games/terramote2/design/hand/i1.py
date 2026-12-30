"""The small pictures (16x16) of the weapons and tools for the bars and lists. Each is drawn for this size: a large head on a
short handle, so that the shape says at once which one it is. The colours are the ones of the large picture. Part 1."""
from pix import *
I={}
def i(name,pal,rows,extra=''): I[name]=draw(pal+' '+extra,rows,16,16)
i('WOODEN PICK','k=34180c d=84501c l=cc8c3c h=ffdc88 r=d83828 R=841c20 p=ff9070 s=a86830 S=5c3014','''
1 5 hhhhh
2 3 hhlllll
3 2 hhld
4 2 ld
mir hl ld dk
layer
6>14 8 -1 hld
6>13 7 -1 .
14 1 hd.
layer
1 10 pr
2 10 rprr
3 9 pRprr
4 9 rrRRr
5 10 rrRR
6 10 R
''')
i('COPPER PICK','k=30120a d=6c2810 m=b05424 l=e88c48 w=ffe0b0 n=a87040 b=704424 q=402414 g=40a070 G=1c6848 s=c8ccd4 S=6c7080','''
1 5 www
2 3 wwllll
3 2 wllmmm
4 1 wlmd
5 1 ld
mir wl lm md dk
layer
5>14 9 -1 nb
9 5 gG
10 4 gG
11 3 gG
14 0 ll
13 1 lm
layer
1 11 w
2 10 slm
3 8 wsllS
4 9 sllS
5 10 SS
''')
i('PICK WITH THE BLUE CORE','k=18183c d=505878 m=8c98b8 l=c8d4ec w=ffffff o=c07840 O=6c3820 h=f0b070 b=2888f0 B=1040a0 c=90e0ff','''
5>14 9 -1 oO
layer
1 5 wwwwlll
2 3 wwlllll
3 2 wllmmmm
4 2 lm
mir wl lm md dk
layer
2 10 ccb
3 10 cbB
4 10 bBB
layer
13 1 hO
14 0 hO
''')
i('GOLD PICK','k=402008 d=8c5010 m=d89820 l=ffd850 w=fffcd0 p=c868f8 P=7828b8 h=f8d8ff v=8850a8 V=583078 q=301848','''
0 4 w
1 3 wl
2 2 wll
3 1 wlllmm
4 1 wlmmmmmm
5 1 wld
6 1 ld
7 2 d
3 12 lm
4 12 llm
5 12 dlm
6 13 lm
7 13 lm
8 13 lm
9 12 lmd
10 12 md
11 12 d
layer
5>13 9 -1 vV
2 11 w
2 9 pp
3 9 hpP
4 9 pPP
14 0 wlm
15 0 md
''')
i('NIGHTMARE PICK','k=140820 d=40186c m=7830b8 l=c070f8 w=fce0ff y=f8f0a0 Y=c89040 n=685078 b=403050 q=201428 r=e83060','''
0 9 l
1 9 lm
2 9 mm
1 1 wl
2 1 wlm
3 3 llmmm
0 13 l
1 13 l
2 12 lm
5 1 wllmmm
6 1 l
3 12 mm
4 13 ml
5 13 mmw
7 13 mm
8 14 ml
9 14 l
8 11 mm
9 11 dm
10 12 m
11 12 l
12 13 w
9 9 m
10 8 dm
11 8 m
12 8 l
layer
8>14 6 -1 nb
7 7 nb
14 0 mn
15 0 m
layer
3 8 dmmmd
4 7 dYyyYd
5 7 mywryd
6 7 dYrkYd
7 8 dYYdd
8 9 dd
''')
i('WOOD AXE','k=3c1c0c d=70381c m=a05c2c l=cc8840 w=f0c070 b=5c4028 B=38261a r=c8b088 R=8c7450','''
0 14 n
1>14 13 -1 lb
14 0 bB
15 0 B
layer
1 7 ll
2 6 llm
3 6 lmmd
4 7 mmd
4 12 mlw
5 11 mmmlw
6 10 dmmml
7 9 ddmmmlw
8 9 dmmmlw
9 9 dmmlw
10 9 dmlw
11 9 mlw
12 9 lw
''','n=cc8840 l=cc8840 b=8c5428 B=583018')
i('IRON AXE','k=24242c d=4c5058 m=7c848c l=b4bcc0 w=f4f8f4 b=5c3018 n=905428 y=c88844 r=b04028','''
0 13 yn
1>13 13 -1 yn
14 0 lm
15 0 d
layer
1 8 wl
2 7 wlmd
3 8 mdd
3 13 lw
4 12 dmlw
5 10 dddmlw
6 10 dddmlw
7 9 dddmmlw
8 9 ddmmmlw
9 9 dmmmlww
10 7 lmmmllww
11 7 wlllwww
12 8 wwww
''')
i('WOODEN SWORD','k=2c1610 d=7c4424 l=cc8c4c w=f8d8a0 m=a46838 r=e8dcb8 R=8c7858 g=80d840 G=2c7830','''
0 13 wl
1 12 wld
2>8 11 -1 wmd
layer
9 5 lm
10 4 lm
11 3 rR
12 2 rR
13 1 lm
14 0 lmd
15 0 dd
layer
4 1 gg
5 1 gG
6 2 ld
7 3 ld
8 4 ld
9 6 md
10 7 md
11 8 ld
12 9 d
''')
i('COPPER SWORD','k=481c1c d=9c4830 l=ec9860 w=ffe8c0 g=60b090 G=2c6c60 q=143c3c j=b0f0d0 b=885838 n=3c2018','''
0 13 ww
1 11 wlld
2 9 wlllm
3 8 wlllmd
4 7 wllmmd
5 6 wllmmd
6 6 llmmd
7 6 lmmd
8 7 md
layer
5 2 jjg
6 3 jgg
7 4 gg
mir jg gG
layer
8 5 gG
9 5 gG
10 4 bn
11 3 bn
12 2 bn
13 1 gG
14 0 jgG
15 0 gG
''','w=ffd8b0 l=f09c60 m=cc6c38 d=7c3420 ')
i('IRON SWORD','k=10142c d=3a4668 l=b4c4d8 w=ffffff m=8492a8 b=a0683c n=4c2c20 y=e8c070 Y=94602c','''
0 13 ww
1>7 12 -1 wld
1>8 13 -1 l
1>8 14 -1 d
8 5 wld
layer
6 3 wl
7 3 wlm
8 4 lm
9 5 lm
10 6 mdd
11 7 md
layer
11 3 bn
12 2 bn
13 1 bn
10 4 bn
14 0 yY
15 0 Y
''')
i('GOLD SWORD','k=481808 o=a05418 Y=d08c28 y=f8c840 w=fffcc0 r=d83020 R=801420 n=5c2c18 b=b06830','''
0 13 ww
1 12 wyY
2>7 11 -1 wrY
2>7 12 -1 r
2>7 13 -1 Yo
layer
4 2 wy
5 2 wyY
6 3 wyY
7 4 wyY
8 5 yrY
mir wy yY Yo
layer
11 3 bn
12 2 bn
13 1 bn
14 0 wyo
13 0 w
15 0 yo
''')
i('PURPLE GEM SWORD','k=200830 d=602090 v=9838d8 l=dc80ff w=ffe0ff b=5848c0 B=281860 y=ffd048 Y=a86018 r=ff3040 R=981030 h=ffc0b0','''
0 14 w
1 12 wv
2>7 11 -1 wbB
1 9 wl
2 9 lv
4 6 wlv
layer
2>7 13 -1 v
5 12 l
6 13 w
8 9 vl
layer
3 3 w
4 3 l
5 3 lv
6 4 lv
7 0 wlll
8 2 lv
mir wl lv vd
layer
11 3 vd
12 2 vd
13 1 yY
14 0 yrY
15 0 Y
layer
7 5 hrr
8 4 yrrrY
9 5 rrR
10 5 YRY
''')
i('FLAMING SWORD','k=501010 r=c02410 o=ff7414 y=ffc824 w=fffcc0 g=f0a840 G=8c4818 h=ffe8a0 b=50a8ff B=1c3c90 n=5c2c20','''
0 14 w
1 9 o
1 12 yyo
2 9 o
2 11 yyyo
3 6 o
3 8 oyywyor
4 6 oyywyor
5 6 oywyoor
6 5 oywyyor
7 5 ywyooooo
8 5 wyor
5 14 r
4 13 oo
8 10 rr
9 7 r
layer
6 2 g
7 2 gg
8 0 h
9 1 gg
10 2 gG
mir gG hg
layer
8 4 bb
9 4 bB
11 3 nG
12 2 nG
13 1 nG
14 0 hg
15 0 gG
''')
i('WOOD BOW','k=3c1c14 d=784424 l=d09450 h=f8d898 s=f4ecd8 r=b83030 R=641c28','''
0 3 hl
1 4 hld
2 6 lld
3 7 lld
4 8 lld
5 9 ld
6 9 rrR
mirh 15 hl ld dk
layer
7 9 RRR
8 9 rrR
1>14 3 0 s
''')
i('JEWELLED BOW','k=402008 d=885010 v=d09420 l=f8cc40 w=fff8cc s=f4ecd8 y=ffc040 Y=9c5418 b=2888f0 B=1040a0 c=a0e8ff','''
0 2 wl
1 3 wlv
2 5 wlv
3 7 lvd
4 8 lvd
mirh 15 wl lv vd
layer
1>14 3 0 s
4 12 w
5 8 yyyyy
6 8 yccbbY
7 8 ycbbbY
8 8 ybbbBY
9 8 ybbBBY
10 8 YYYYY
''')
i('MOLTEN FURY','k=1c0c14 s=584048 S=34202c t=9c8084 r=b82018 R=e84818 o=ff8c20 y=ffd040 w=fff8c0','''
1 3 yt
2 5 tss
3 6 tsS
4 8 osS
5 9 os
0 2 yo
mirh 15 ts sS
layer
0>15 3 0 o
6 9 yoR
7 8 wwyyoRr
8 8 wwyyoRr
9 9 yoR
4 10 oR
11 10 oR
5 10 yR
10 10 yR
''')
i('IRON LONGBLADE','k=10142c d=3a4668 m=7088b0 l=b4c8e0 w=ffffff r=f03038 R=981830 p=ff9898 n=481020','''
0>8 14 -1 w
1>8 14 -1 l
1>7 13 -1 w
0 14 ww
layer
7 6 rrr
8 5 prrR
9 4 prrR
10 4 rrR
11 4 RR
layer
5 3 w
6 3 wl
7 4 lm
9 8 ml
10 9 ml
11 10 m
layer
12 3 n
12 2 ln
13 1 mn
14 0 mn
15 0 l
''')
i('ROSE REAVER','k=581050 d=a82890 m=f050c0 l=ff9ce0 w=fff0ff y=ffe868 Y=c09028 h=fffcd0 n=6c2860 p=c070c0','''
0 14 w
1 12 wll
2 10 wllm
3 9 wllmm
4 8 wllmmd
5 7 wlllmd
6 6 wllmmd
7 6 llmmd
8 7 lmd
layer
5 2 h
6 2 hy
7 2 hyy
8 3 hyy
9 4 hyY
10 5 yYY
11 6 yYYYYy
12 8 YYYY
layer
11 3 np
12 2 np
13 1 np
14 0 lm
15 0 md
''')
i('COPPER FANG','k=30100c d=702c1c m=b04c28 l=e88848 w=ffd098 r=902820 R=501418 g=c8a868 G=705030 h=fff0c0','''
0 6 wwww
1 5 wlllllw
2 4 wlllmmml
3 3 wllm...md
4 3 wllm....d
5 3 wlm
6 3 wllm
7 3 wlllm
8 4 wlllm
9 5 wlllm
10 4 gllllm
11 3 hggllm
12 3 rGggmd
13 2 rRR
14 1 rRR
15 1 gG
''')
i('TWIN CLEAVER','k=2c2c28 d=5c6054 m=98a088 l=d0d8bc w=fcfff0 p=a06878 P=683c50 q=3c2030 r=c02840 R=701020 h=fffce8 c=e0d4a8 C=a08c60 e=ff2020 K=281818','''
0 9 w
1 8 wl
2 8 lm
0 5 w
1 5 l
3 0 wwwl
4 1 wllmm
5 2 llmmm
6 3 mm
6 13 dmw
7 12 ddmw
8 12 dml
9 11 ddml
10 10 ddml
11 9 dml
12 9 dml
13 10 mw
14 10 w
3 13 c
layer
9>14 6 -1 pq
14 0 lm
15 0 m
layer
2 7 hccc
3 5 hhccccC
4 5 hccccccC
5 5 cKecKeCC
6 5 cKKcKKCC
7 6 cckkcC
8 6 cqcqc
''')
i('RUBY MAUL','k=480818 d=8c1024 m=d02038 l=f85460 h=ffa0a0 w=fff0ec g=f8c840 G=a87020 q=5c3c10 y=fff4b0 n=e8d0a0 b=a88858 B=604828','''
0 6 wwwww
1 5 hllllmm
2 4 hhllmmmm
3 4 hhhlmmmd
4 4 hhlmmmmd
5 5 lmmmmdd
6 6 mmmddd
layer
0 12 y
1 12 yg
2 12 gG
3 3 y
4 2 yg
5 3 ggG
6 4 ygG
7 5 yggGGG
8 5 gGG
9 5 nb
10 4 nb
11 3 nb
12 2 nb
13 1 nb
14 0 yg
15 0 g
''')
i('VERDANT PIKE','k=0c3014 d=186c28 m=30a838 l=78e858 w=e8ffb8 G=1c8030 n=c07888 b=884858 q=4c2434 p=f0a8c0','''
0 14 w
1 12 lw
2 11 lGw
3 10 lGmm
4 9 lGmmd
5 9 Gmmd
6 9 mmd
7 8 mmd
layer
1 6 ww
2 5 wl
2 8 w
3 5 l
4 5 lm
5 6 lm
6 7 ml
7 5 lm
8 4 w
mir wl lm md
layer
8 7 md
9 6 pb
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 pb
15 0 pb
''')
i('WINGED LANCE','k=183058 d=3868b0 m=58a8f0 l=a8e4ff w=ffffff y=ffd050 Y=a86820 r=ff3848 R=981c38 s=d8e4f8 S=88a0d0 t=506090','''
0 14 w
1 11 wwlm
2 10 wllm
3 9 wllmd
4 9 llmd
5 10 md
layer
0 1 www
1 2 wwwww
2 5 wwwww
3 1 wwwwwww
4 4 wwwww
5 2 wwwwww
6 6 www
mir ws
layer
4 8 yyy
5 7 yrry
6 7 yrRY
7 8 YY
8 6 st
9 5 yY
10 4 st
11 3 st
12 2 yY
13 1 st
14 0 yY
''')
i('FROSTEDGE BLADE','k=101c60 d=2840a8 D=3c70e0 m=70b0ff l=b8e8ff w=ffffff n=283468 s=8088b8 S=505890','''
0 14 w
1 11 wlml
2 10 wllmD
3 9 wllmmD
4 8 wllmmD
5 8 llmmDd
6 8 lmmD
7 8 mmD
layer
1 4 ww
2 5 wll
3 7 lm
4 2 wwll
5 4 llmm
6 7 l
mir wl lm mD
layer
8 6 mD
9 5 sS
10 4 sS
11 3 mD
12 2 sS
13 1 sS
14 0 mD
''')
i('GLOWING RING STAFF','k=200830 d=641c98 v=a838e0 l=e888ff w=ffe8ff p=ff50b0 P=8c1070 y=ffe050 h=fffff0','''
0 7 lvvvvv
1 6 lvkkkkvv
2 5 lvkkppkkvd
3 5 vkkpyypkkv
4 5 vkpyhhypkv
5 5 vkpyhhypkv
6 5 vkkpyypkkv
7 5 vvkkppkkvd
8 6 vvkkkkvd
9 7 dvvvvd
0 5 l
0 14 l
9 14 l
10 6 vd
layer
10 5 lvd
11 4 vd
12 3 vd
12 1 l
13 2 vd
14 1 vd
14 4 l
15 0 vd
''')
i('NEBULA MORNINGSTAR','k=100828 d=2c1870 m=5038b0 l=9880f0 w=ece4ff c=40d8f0 C=2070a8 h=e0ffff n=5c40a0 b=3c2870 q=1c1040','''
0 9 w
1 8 wl
2 8 ll
0 5 w
1 5 lm
2 6 lm
3 2 w
4 2 lll
5 4 lmm
7 3 l
8 4 lm
9 5 md
2 11 lw
1 12 w
3 11 lm
4 13 lm
5 13 mml
6 14 m
7 13 dm
8 12 dmm
9 14 m
10 10 dm
11 11 m
9 11 d
layer
3 6 lllmm
4 6 lcccmm
5 6 lchccmd
6 6 lcccCmd
7 6 mcccCd
8 7 mCCdd
9 8 ddd
layer
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 n
''')
i('STEEL BARDICHE','k=242838 d=485468 m=7888a0 l=b0c0d0 w=f8f4ff p=b468f8 P=7030c8 q=381478 o=ff9030 O=b04818 y=ffe088 r=e83838','''
0 13 r
1 12 oO
2 11 yo
3>12 10 -1 pP
3>12 12 -1 .
9 4 oO
13 0 oO
14 0 O
layer
2 14 w
3 13 lw
4 13 mlw
5 12 mmlw
6 12 mmlw
7 11 dmmlw
8 7 d
8 10 dmmlw
9 6 dddmmllw
10 6 mmmmllw
11 6 lmllwww
12 7 wwww
''')
i('EMBERSPLITTER','k=281008 d=6c3020 m=a85c38 l=dc9c68 w=ffe4c0 r=c82810 R=781008 o=ff7818 y=ffc830 h=fffcd8 n=b86030 b=7c3818 q=401808','''
0 4 www
1 3 wlll
2 2 wllm
3 2 wlm
4 2 wllm
5 3 llmmm
6 4 lmmm
0 11 w
1 10 lm
2 10 lm
9 9 mmm
10 9 lmmm
11 10 llmm
12 11 llmmd
11 14 md
10 14 ld
9 14 ld
8 14 w
4 13 lw
layer
3 7 royyr
4 6 royyyoR
5 6 oyhhyoR
6 6 oyhhyoR
7 6 royyoRR
8 7 RooRR
layer
9 6 nb
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 nb
''')
