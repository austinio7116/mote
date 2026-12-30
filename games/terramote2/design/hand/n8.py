"""Batch 5 in the hard style: nine maces, one staff and nine guns. Guns lie level, muzzle to the right."""
from pix import *
N={}
SH='%d>27 %d -1 nbq\n27 3 lmd\n28 2 mdk\nlayer\n'
def w(name,o,p,r,top=None): N[name]=(o,draw(p,((SH%(top,30-top)) if top else '')+r.strip('\n')))
# all its thorns bent one way, a whirl of stars
w('NEBULA MORNINGSTAR',17,'k=100828 d=2c1870 m=5038b0 l=9880f0 w=ece4ff c=40d8f0 C=2070a8 h=e0ffff n=5c40a0 b=3c2870 q=1c1040','''
0 24 ww
1 22 wwl
2 21 wll
3 20 wll
4 20 llm
1 16 w
2 15 wl
3 15 wl
4 15 wll
5 16 wll
6 17 ll
5 11 w
6 11 wl
7 12 wll
8 13 wlll
9 14 lll
4 24 ll
4 26 lll
5 25 lllll
6 26 mmmll
7 29 ml
8 30 m
8 26 lm
9 26 lmm
10 26 mmmm
11 28 mm
12 29 mm
13 30 m
12 25 mm
13 24 mmm
14 25 mmm
15 26 mm
16 26 mm
17 26 d
14 21 mmd
15 20 mmd
16 19 mmd
17 18 mm
18 18 m
5 19 lllll
6 18 lmmmmmd
7 17 lmmcccmmd
8 17 lmchhccmd
9 17 lmchhccmd
10 17 mmccccCdd
11 17 dmmccCmdd
12 18 dmmmmdd
13 19 ddddd
''',13)
# an ember gripped by four horns
w('EMBERSPLITTER',19,'k=281008 d=6c3020 m=a85c38 l=dc9c68 w=ffe4c0 r=c82810 R=781008 o=ff7818 y=ffc830 h=fffcd8 n=b86030 b=7c3818 q=401808','''
1 18 ww
2 15 wwll
3 13 wwllm
4 12 wllm
5 11 wllm
6 11 wllm
7 11 wllm
8 11 wllmm
9 12 wllmm
10 13 wllmmm
11 14 llmmmm
12 14 lmmmm
6 7 www
7 8 wwl
8 9 wl
4 17 w
5 17 wl
6 16 wll
7 16 wlm
8 16 llmm
9 16 lmmmm
mir wl lm md dk
layer
9 21 lmd
8 22 lmd
7 23 wlm
6 24 wl
5 26 w
10 17 rrrr
11 16 royyor
12 15 royhhyor
13 15 oyhhhhyo
14 15 oyhhhyyR
15 16 oyyyyoR
16 17 oooRR
''',13)
# an iron ball with a cold eye and square blue studs
w('IRON MORNINGSTAR',79,'k=14101c d=34283c m=5c4c6c l=9484a8 w=dcd0ec c=48c8e8 C=206c98 h=e8ffff S=483c58 n=6c5088 b=443058 q=241830','''
0 20 hc
1 20 cC
2 20 lm
2 13 hc
3 13 cC
4 15 lm
5 16 m
2 28 hc
3 28 cC
4 27 m
5 26 m
8 29 hc
9 29 cC
9 28 d
8 12 hc
9 12 cC
9 14 m
15 28 hC
16 28 CC
14 27 d
17 20 hc
18 20 cC
16 20 dd
3 19 wwlll
4 17 wwllllmmm
5 16 wllllllmmmd
6 15 wllllmmmmmmdd
7 15 wlllkkkkkmmdd
8 15 llmkkchhkkmdd
9 15 llmkchhcckmdd
10 15 lmmkkccCkkddd
11 15 mmmmkkkkkdddd
12 15 mmmmmmmmddddd
13 16 dmmmmmddddk
14 17 dddddddkk
15 19 kkkkk
''',13)
# rose light in a ring of eight crystals
w('NEBULA MACE',80,'k=200838 d=5830a8 m=9068e0 l=ccb4ff w=ffffff p=ff58b0 P=b02080 h=ffc0e0 n=7c48c0 b=502c88 q=281450','''
0 21 w
1 21 w
2 20 wlm
3 20 wlm
4 19 wwlmm
2 13 w
3 13 ww
4 14 wwl
5 15 wwll
6 16 wll
2 29 w
3 28 wl
4 26 wllm
5 24 wllm
6 24 lmm
8 11 wwwwwl
9 8 wwwwwllll
10 11 llllmm
8 26 llm
9 26 wllllm
10 26 mmmd
12 24 lmd
13 25 lmmd
14 26 lmd
15 28 md
16 29 d
13 19 lllmm
14 20 llm
15 20 lmd
16 20 lmd
17 21 m
18 21 d
12 16 lll
13 15 ll
5 19 ppppp
6 18 pphhppP
7 17 pphwwhppP
8 17 phwwwwhpP
9 17 phwwwwhpP
10 17 pphwwhppP
11 17 PpphhpPPP
12 18 PppppPP
13 19 PPPPP
''',13)
# a skull of ice, a crown of shards
w('FROST SKULL MACE',92,'k=081838 d=2050a0 m=4c90dc l=98d4ff w=f4ffff c=60ffff n=5080c0 b=305490 q=182c58','''
0 17 w
1 17 wl
2 17 wll
0 21 w
1 21 wl
0 25 w
1 25 wl
2 24 wlm
4 12 w
5 11 wl
6 11 wl
7 12 wl
8 13 l
5 29 l
6 28 lm
7 28 lm
8 28 m
2 18 wwwwll
3 16 wwwwlllllm
4 15 wwwllllllllm
5 14 wwllllllllllmm
6 14 wlkkkllllkkkmm
7 14 wlkkkkllkkkkmd
8 14 wlkckkllkckkmd
9 14 llkkkllllkkkmd
10 15 lllllkkllmmmd
11 16 llllkklmmmd
12 17 llllllmmd
13 17 wkwkwkmkd
14 17 lklklkmkd
15 18 dmmmddd
''',13)
# the parade mace: gold flanges, rubies, a spike
w('GILDED BLUDGEON',93,'k=382008 d=8c5010 m=cc8818 l=f8c838 w=fff8c0 h=fffff0 r=e02840 R=801028 n=c08828 b=885818 q=483008','''
4 17 www
5 15 wwlll
6 12 wwwllllm
7 10 wwwll..llm
8 11 wwll..llm
9 12 wwllllmm
10 13 wllllmm
11 13 wlllmm
12 14 llmmm
13 15 lmm
mir wl lm md dk
layer
4 26 whm
5>14 24 -1 whlmd
3 27 whm
2 28 wl
1 30 w
15 13 wwlmmd
16 13 wllmmd
17 13 wlmmd
18 13 mmdd
7 22 rrR
8 21 rrR
11 18 rrR
12 17 rrR
20 10 wlm
''',18)
# burnt stone, fire in the cracks and on every point
w('CINDER MORNINGSTAR',119,'k=180c0c d=3c2824 m=64483c l=98745c w=ccac90 o=ff6810 y=ffc030 h=fffcc8 r=b82808 n=a05830 b=6c3818 q=381c0c','''
0 20 yo
1 20 or
2 19 lmmd
1 13 yo
2 13 oll
3 14 llm
4 15 lm
1 28 yo
2 27 lor
3 26 lmm
4 25 mm
7 11 l
8 9 yolll
9 9 ormmm
10 12 m
8 28 mddo
9 28 mdor
14 26 dd
15 27 ddr
16 28 dor
17 30 o
16 19 dmdd
17 20 dd
18 20 or
19 20 o
3 18 wlllmmm
4 16 wlmmoymmmmd
5 15 wlmmmoymmmmdd
6 15 lmmmoymmmoydd
7 15 lmmoyymmoyomd
8 14 llooyhyyoyommd
9 14 lmoymmoyhyommd
10 14 mmmmmmmoyyoddd
11 15 mmooomoymooyd
12 15 moyymmoymmddd
13 16 oymmmmoyddd
14 17 dddmmdodd
15 19 ddddk
''',13)
# a spiked iron wheel you can see through
w('IRON MORNINGSTAR_2',122,'k=181818 d=404044 m=74747c l=b0b0b8 w=f4f4f8 n=686870 b=44444c q=242428','''
0 21 w
1 21 w
2 20 wlm
1 13 w
2 13 wl
3 14 wlm
4 15 wl
1 29 w
2 28 lm
3 26 wlm
4 26 mm
8 11 ww
9 8 wwwwll
10 11 lmm
8 29 l
9 29 llm
10 29 d
14 25 mmd
15 26 mmd
16 28 dd
17 29 d
16 20 lmd
17 20 lmd
18 21 d
19 21 d
3 18 wwwwwll
4 16 wwwllllllm
5 15 wwl
5 24 lmmd
6 14 wwl
6 25 lmmd
7>11 14 0 wl
7>11 27 0 md
12 14 llm
12 25 mmdd
13 15 lmm
13 24 mmdd
14 16 mmmmmmmddd
15 18 ddddddd
layer
5>6 21 0 lm
11>13 21 0 md
9 16 lll
9 24 mmm
7 19 wwwll
8 18 wwkkklm
9 18 wlkkkmd
10 18 llkkkmd
11 19 lmmdd
''',13)
# the full moon on a chain
w('MOONSPIKE FLAIL',124,'k=18182c d=48486c m=8888b4 l=c4c4e4 w=ffffff h=f0ecd8 c=d0c8b0 C=989078 p=b888ff s=b0b0c4 S=585870 n=7060a0 b=484070 q=242040','''
0 22 w
1 22 w
2 21 wlm
1 15 w
2 15 wl
3 16 wll
4 17 ll
1 29 w
2 28 wl
3 26 wlm
4 26 lm
7 14 wwl
8 12 wwwll
9 14 llm
7 28 wl
8 28 llm
9 28 md
12 27 mm
13 27 lmd
14 29 m
15 30 d
13 20 mmmdd
14 21 lmd
15 22 m
16 22 d
3 19 wwwwwww
4 18 whhhhhhhc
5 17 whhcCchhhcc
6 17 whhCCchhhhc
7 17 hhhccchhcCcC
8 17 hhhhhhhhCCcC
9 17 hcchhhhhhccC
10 17 cCchhcChhcCC
11 17 chhhhcchcCCC
12 18 cchhhhcCCC
13 19 cccCCCC
layer
12 16 ss
13 15 s.sS
14 15 Ss
15 14 ss
16 13 s.S
17 13 SS
18 12 ws
19 11 wlm
20 9 lmmd
21 8 pppp
''',19)
# the moment of the burst: white core, its ring already in pieces
w('CHAOS NOVA STAFF',37,'k=1c0830 d=582080 m=9838c8 l=d880f8 w=fff0ff p=ff70e0 P=b02898 h=ffd0f8 c=70e8ff n=7848a0 b=4c2c70 q=281440','''
2 16 www
3 14 wwllm
4 13 wllm
5 12 wllm
6 12 wlm
7 12 wl
1 22 wwwll
2 23 wllllm
3 26 lllm
4 27 lmm
5 28 mm
10 28 lm
11 27 llm
12 27 lmd
13 26 lmmd
14 24 lmmmd
15 23 mmmd
16 23 ddd
11 12 wl
12 12 wll
13 13 wllm
14 14 llm
0 13 p
0 28 c
7 30 p
18 26 p
17 21 c
9 9 c
3 21 p
4 21 p
9 25 pp
9 15 pp
14 21 P
15 21 P
5 20 p.p
6 19 pphpp
7 18 pphwhpp
8 17 pphwwwhpP
9 17 phwwwwwhP
10 17 pphwwwhpP
11 18 pphwhpP
12 19 PppPP
13 20 P.P
''',13)
# a crossbow that grew: leaf limbs, a box of thorns
w('VERDANT REPEATER',29,'k=0c2410 d=1c5c28 m=30983c l=74dc58 w=e4ffb0 y=ffe060 s=e8f0d8 n=c08848 b=805028 q=44280f c=60e0c0','''
2 17 ww
3 17 wll
4 18 wllm
5 19 wllm
6 20 wllm
7 21 wllm
8 22 wllm
9 22 wllm
10 23 wllm
11 23 wllm
12 23 wllmd
13 23 wllmd
mirh 30 wl lm md dd
layer
5 18 s
6 18 s
7 18 s
8 17 s
9 17 s
10 17 s
11 16 s
12 16 s
13 16 s
layer
18 16 s
19 16 s
20 17 s
21 17 s
22 17 s
23 18 s
24 18 s
25 18 s
layer
4 6 y
4 9 y
4 12 y
5 6 y
5 9 y
5 12 y
6 4 wllllllllll
7 4 lmmmmmmmmmd
8 4 lmymymymymd
9 4 lmymymymymd
10 4 lmymymymymd
11 4 lmmmmmmmmmd
12 4 ddddddddddd
13 1 nnnnnnnnnnnnnnnnnnnnnnn
14 0 nbbbbbbbbbbbbbbbbbbbbbbbb
15 0 nbbbbbbbbbbbbbbbbbbbbbbbbwwww
16 0 nbbbqqqqqqqqqqbbbbbbbbbbb
17 0 nbbq
17 14 qqqqqqqqqq
18 0 nbq
19 0 bq
17 6 nbbq
18 6 nbbq
19 5 nbbq
20 5 nbbq
21 4 nbbq
22 4 bqqq
17 11 d
18 11 d
14 26 ww
16 26 ll
''')
# heavy rifle with a furnace for a muzzle
w('IRON ONSLAUGHT',30,'k=181c24 d=3c444c m=6c7880 l=a4b0b8 w=f0f8fc r=d84020 R=702010 o=f08838 c=50e0f0 C=2080a0 h=e8ffff n=b06038 b=783820 q=401c10','''
6 9 wwwwwwwww
7 8 wllllllllm
8 8 lmkkmkkmkd
9 0 ww
9 5 wwwwwwwwwwwwwwwwww
10 0 wlwwwllllllllllllllllll
11 0 wlllllllllllllllllllmmm
12 0 wlmmmmmmkkkkkmmmmmmmmmm
13 0 wlmmmmmmmmmmmmmmmmmmddd
14 0 lmdddddddddddddddddddd
15 0 lmd
16 0 md
5 22 oooooooooo
6 22 orrrrrrrrR
7 22 orkkkkkkrR
8 22 orkhhcckrR
9 22 orkhccckrR
10 22 orkccccCrR
11 22 orkccCCkrR
12 22 orkcCCCkrR
13 22 orkkkkkkrR
14 22 orrrrrrrrR
15 22 RRRRRRRRRR
16 24 dd
16 28 dd
15 6 nnb
16 5 nbbq
17 5 nbbq
18 4 nbbq
19 4 nbbq
20 3 nbbq
21 3 qqqq
15 10 m
16 10 m
17 11 mmm
15 13 m
16 13 m
15 15 wwlm
16 15 wllm
17 16 wllm
18 16 wllm
19 17 wllm
20 17 wllm
21 18 dddd
''')
# wound up with a key: one great cog, three thin barrels
w('CLOCKWORK BLASTER',31,'k=201810 d=585048 m=908878 l=c8c0a8 w=fffcec n=e8b048 b=a87028 q=583410 y=fff0a0 r=d04828','''
8>17 17 0 lmmd
7 21 wwwwwwwwwww
8 21 mmmmmmmmmmk
12 21 wwwwwwwwwww
13 21 mmmmmmmmmmk
17 21 wwwwwwwwwww
18 21 mmmmmmmmmmk
6>9 25 0 n
11>14 25 0 n
16>19 25 0 n
6>9 29 0 b
11>14 29 0 b
16>19 29 0 b
layer
9 0 nn
10 0 nbb
11 1 nb
12 2 nnnn
13 2 bbbb
14 1 nb
15 0 nbb
16 0 bb
18 4 nnb
19 3 nbbq
20 3 nbbq
21 2 nbbq
22 2 nbbq
23 1 nbbq
24 1 qqqq
layer
5 10 ynn
6 7 yn
6 10 ynnb
6 15 nb
7 7 ynnnnnnnnb
8 7 ynnnnnnnnb
9 7 ynnqqqqnnb
10 5 ynynqqqqqqnbnb
11 5 ynnqqynnqqqnbb
12 5 nnnqqnnnbqqnbb
13 5 nnnqqnnbbqqnbb
14 5 nbnnqqbbqqnbbb
15 7 nnnqqqqqnb
16 7 nnnnqqnnbb
17 7 nnnnnnnbbb
18 7 nb
18 10 nnbb
18 15 bb
19 10 nbb
11 11 r
2 17 yn
3 15 ynnnb
4 14 ynqqnb
5 15 nqqb
6 16 nbb
''')
# three rings squeeze a ball of nothing out of the barrel
w('VOID PISTOL',33,'k=0c0418 d=381858 m=6c3098 l=b060d8 w=f8d8ff p=ff60f0 P=9020a0 h=ffffff','''
7 4 w
8 4 wl
9 4 wllwwwwwwww
10 4 wlllllllllllllm
11 4 llmmkkkkmmmmmmmm
12 4 lmmkpppkmmmmppppppppp
13 4 lmmmkkkkmmmddddd
14 5 mdddddddddddd
15 6 lmmd
16 6 lmmd
17 5 lmmmd
18 5 lmmd
19 4 lmmmd
20 4 lmmd
21 3 lmmmd
22 3 ddddd
15 11 m
16 11 m
17 10 dddd
15 13 d
16 13 d
layer
8>16 16 0 wlm
17 16 ddd
6>18 19 0 wlm
19 19 ddd
4>20 22 0 wlm
21 22 ddd
layer
12 18 p
12 21 p
9 27 ppp
10 26 pkkkp
11 25 pkkkkkp
12 25 pkkhkkp
13 25 pkkkkkP
14 26 pkkkP
15 27 PPP
7 29 p
17 27 P
''')
# a six-shooter in copper
w('COPPERHAND REVOLVER',34,'k=2c1008 d=6c2c14 m=b05c2c l=ec9c58 w=ffe8c4 s=d0d4dc S=80848c D=44484c n=8c5030 b=5c3018 q=301808','''
4 2 ss
5 3 sS
6 4 sS
5 8 ssssssssss
6 7 sSSSSSSSSSD
7 5 sSS
8 4 sSSSD
9 4 sSSSD
10 4 sSSSD
11 4 sSSSD
12 4 sSSDD
13 4 SSSDD
14 5 SSDDDDDDDDDDDD
15 6 DDDDDDDDDDDD
layer
7 9 wwwwwwww
8 8 wllmllmllm
9 8 wllkmllkml
9 18 d
10 8 lllkmllkmmd
11 8 llmkmlmkmmd
12 8 lmmkdmmkddd
13 9 mmmdmmddd
14 10 dddddd
layer
4 29 w
5 28 wl
6 18 wwwwwwwwwww
7 19 llllllllllll
8 19 llllllllllll
9 19 mmmmmmmmmmmm
10 19 dddddddddddd
5 30 wl
6>10 30 0 lk
11 30 dk
12 19 sssssssS
13 19 SSSSSSSD
layer
14 2 nbb
15 2 nbbb
16 1 nbbbq
17 1 nbbq
18 0 nbbbq
19 0 nbbbq
20 0 nbbbbq
21 0 bbbbqq
22 1 qqqq
16 8 S
17 8 S
18 9 SSSS
16 12 S
17 12 S
16 10 s
17 10 S
''')
# three splinters of black glass in a bone vice
w('OBSIDIAN REPEATER',36,'k=080410 d=241838 m=4c3870 l=9880c8 w=f4e8ff e=ece0bc E=a89870 F=5c5038 r=ff3030 R=901020 u=4878e0 U=243c90 V=101c50','''
4 18 w
5 16 wwl
6 13 wwwllwwwww
7 12 wllllllllllww
8 12 mmmmdddddddddw
9 14 ddddd
8 22 w
9 20 wl
10 12 wwwwwwllllwwwwww
11 12 wlllllllllllllllwww
12 12 mmmmmmddddddddddddww
13 13 dddddddddddk
14 19 wl
15 12 wwwwwwllwwww
16 12 wllllllllllllww
17 12 mmmmddddddddddd
18 15 dddddddk
19 17 dd
layer
9 1 ww
10 0 wllm
11 0 wlmmmm
12 0 lmmddd
13 0 mmdd
14 0 mdd
15 0 dd
4 9 eee
5 7 eeeeE
6 6 eeeeeEE
7 5 eeeeeeEE
8 5 eekkkeEE
9 5 ekrrrkEE
10 5 ekrrRkEE
11 5 eekkkeEE
12 5 eeeeeEEF
13 5 eeeeEEEF
14 6 eEEEEEF
15 6 eEEEEFF
16 7 EEEEFF
17 8 FFFF
16 4 uuU
17 4 uUU
18 3 uuUV
19 3 uUUV
20 2 uuUV
21 2 uUUV
22 2 VVVV
''')
# a hornet for a gun: the sting is the barrel
w('HIVE BLASTER',76,'k=2c1808 d=5c3810 Y=b87818 y=f8b820 h=fff088 w=ffffff c=d8e8e8 C=98b0b8 s=d8d8d0 S=908878 D=504838 r=d83018 n=b07030 b=784418 q=402008','''
0 3 www
1 3 wccccw
2 4 wccCccw
3 5 wccCCcw
4 7 wcccCcw
5 8 wcccCcw
6 10 wcccCw
7 11 wcccw
8 12 ccc
0 21 wwww
1 18 wwwcccw
2 17 wccCCcw
3 16 wccCccw
4 15 wccCcw
5 15 wcCcw
6 14 wccw
7 14 wcw
layer
8 8 hhyykkhhyykk
9 6 hhyyykkhyyykkhy
10 6 hyyyykkhyyykkhyyk
11 5 hhyyyykkhyyykkyyykk
12 5 hyyyyykkhyyykkyyykk
13 5 hyyyyYkkyyyYkkyyYkk
14 5 yyyyYYkkyyYYkkyYYk
15 6 yyYYYkkyYYYkkYYY
16 7 YYYYkkYYYYkkYY
17 9 dddkkYYYkk
layer
8 2 kkkk
9 1 kddkkk
10 0 kdrrdkk
11 0 kdrrdkk
12 0 kkddkkk
13 1 kkkkk
14 2 kkk
5 0 d
6 1 d
7 2 d
5 4 d
6 4 d
7 4 d
layer
10 23 sS
11 24 sssssss
12 24 sSSSSSS
13 24 DDDDDDD
14 22 DD
9 30 yY
10>14 30 0 yY
15 30 Yd
layer
16 7 nbb
17 6 nbbq
18 6 nbbq
19 5 nbbq
20 5 nbbq
21 4 nbbq
22 4 qqqq
18 14 yyYYY
19 13 yddYddY
20 14 yYYYY
21 15 YddY
22 16 YY
''')
# blunderbuss: a brass trumpet full of nails
w('SCATTERGUN',99,'k=1c1410 d=6c4818 m=a87c30 l=e0b858 w=fff4c0 s=c8ccd0 S=80848c D=44484c n=c07840 b=844820 q=482410','''
5 29 ww
6 27 wwll
7 25 wwlllm
8 22 wwwllllm
9 11 wwwwwwwwwwwllllllmmk
10 11 lllllllllllllllmmmkk
11 11 lllllllmmmmmmmmmmdkk
12 11 mmmmmmmmmmmmmmdddkkk
13 11 ddddddddddddddddddkk
14 23 dddddddk
15 25 dddddd
16 27 dddd
17 29 dd
layer
5>17 31 0 k
6>16 30 0 k
5 30 w
layer
8>14 15 0 sS
8>14 21 0 sS
layer
4 8 s
5 8 ss
6 9 sS
7 9 sSS
8 8 sSSS
9 6 nsSSD
10 4 nnbSSSD
11 2 nnbbbbbbb
12 1 nbbbbbbbbb
13 0 nbbbbbbbbbb
14 0 nbbbbbbbbbbnnnnnnnnn
15 0 nbbbbqqbbbbbbbbbbbbq
16 0 nbbbq.nbbqqqqqqqqqq
17 0 nbbq.nbbq
18 0 nbq..nbbq
19 0 bq..nbbq
20 4 nbbq
21 4 qqq
17 10 S
18 10 S
16 12 S
17 12 S
18 11 S
''')
# a tube of blue light with long rings, red at the tip
w('ARCANE BLASTER',100,'k=140828 d=40207c m=7440c0 l=b080f0 w=f4e4ff c=60d0ff C=2068c0 h=f0ffff r=ff4848 R=981828','''
5 10 w
6 9 wl
7 8 wlm
5 17 w
6 16 wl
7 15 wlm
8 7 wwwwwwwwwwwwww
9 6 wlkkkkkkkkkkkklm
10 6 lkchhcchhcchhckm
11 6 lkccccccccccccCkm
12 6 lkcCCCCCCCCCCCkm
13 6 mmkkkkkkkkkkkkmd
14 7 dddddddddddddd
9 0 www
10 0 wlllll
11 0 wl
12 0 wl
13 0 wl
14 0 lm
15 0 mm
14 4 mm
15 2 mmm
layer
10 22 wwwwwww
11 22 lllllll
12 22 ddddddd
7>15 23 0 wm
8>14 26 0 wm
9 28 rrr
10 28 rwwr
11 28 rwwr
12 28 rrrR
13 28 RRR
layer
15 7 lmmd
16 7 lmmd
17 6 lmmd
18 6 lmmd
19 5 lmmd
20 5 lmmd
21 5 dddd
15 11 d
16 11 d
17 12 dd
15 14 d
16 14 d
15 17 wrR
16 17 rrR
17 18 rrR
18 18 rrR
19 18 wRR
''')
