"""Batch 5 at the size in the hand. Guns: level with the grip at (3,12), and aimed 45 degrees up with the grip at (8,14)."""
from pix import *
import re
from h7 import at,SS,SU
H={}
C={m[1]:m[2] for m in re.finditer(r"^w\('([^']+)',\d+,'([^']+)'",open(os.path.dirname(os.path.abspath(__file__))+'/n8.py').read(),re.M)}
def d(name,D,U): H[name]=(draw(C[name],D,20,20),draw(C[name],U,20,26))
g=d
def e(name,head,ds=(7,0),us=(3,0),ts=9,tu=9,xs='',xu=''): d(name,SS%(ts,19-ts)+at(head,*ds)+'\n'+xs,SU%tu+at(head,*us)+'\n'+xu)
e('NEBULA MORNINGSTAR','''
0 8 ww
1 6 wll
2 6 ll
0 3 w
1 2 wl
2 3 wl
3 0 ww
4 1 wll
5 2 ll
2 9 lll
3 9 l
3 11 ll
4 12 l
5 9 mm
6 10 mm
7 11 m
7 8 mm
8 9 mm
9 9 m
8 5 mm
9 5 m
10 4 m
3 4 lllmm
4 3 lmcccm
5 3 lchhcd
6 3 mchcCd
7 4 dCCd
''')
d('EMBERSPLITTER',SS%(11,8)+'''
0 12 w
1 9 wwl
2 8 wll
3 7 wlm
4 6 wllm
5 7 wllm
6 7 wllm
7 8 llmm
8 9 lmm
3 4 ww
4 5 l
2 12 w
3 12 wl
4 12 lm
mir wl lm md dk
layer
4 14 lm
3 15 wl
2 17 w
5 11 rrr
6 10 royyr
7 9 royhhoR
8 9 oyhhyoR
9 9 royyoR
10 10 RRRR
''',SU%10+'''
0 6 w
1 4 wwl
2 3 wll
3 2 wlm
4 2 wlm
5 2 wllm
6 3 wllmm
7 5 llmm
3 0 w
4 0 wl
2 7 w
3 7 lm
flip 19 wl lm md dk
layer
0 9 wm
1 9 wm
2 9 lm
3 8 rrrr
4 7 royyoR
5 7 oyhhyR
6 7 oyhhyR
7 7 royyoR
8 8 RRRR
''')
e('IRON MORNINGSTAR','''
0 6 hc
1 2 hc
2 2 cC
1 10 hc
2 10 cC
5 0 hC
6 0 cC
5 12 h
6 12 C
9 10 cC
10 6 cC
1 5 wwlm
2 4 wllmmm
3 3 wllllmmd
4 3 llkkkmmd
5 3 lkchckmd
6 3 mkcCCkdd
7 3 mmkkkddd
8 4 mmmddd
9 5 dddd
''')
e('NEBULA MACE','''
0 6 w
1 6 wl
2 5 wlm
0 1 w
1 2 wl
2 3 wl
0 11 w
1 10 lm
2 9 lm
4 1 wwl
5 0 wwwll
6 1 llm
4 9 llm
5 9 llmm
6 9 mmd
8 9 lm
9 10 md
10 11 d
8 5 lmm
9 6 md
10 6 md
11 6 d
8 2 lm
3 4 pphpP
4 3 pphwhpP
5 3 phwwwhP
6 3 pphwhpP
7 4 PphPP
''')
e('FROST SKULL MACE','''
0 3 w
0 6 w
0 9 w
1 3 wwlwwlm
2 2 wwllllllm
3 1 wwlllllllm
4 1 wkkkllkkkm
5 1 wkckllkckm
6 1 lkkkllkkkm
7 2 lllkklmm
8 3 llkklm
9 3 wkwkwk
10 3 lklklk
3 0 w
4 11 m
3 11 l
''')
d('GILDED BLUDGEON',SS%(11,8)+'''
1 11 ww
2 9 wwll
3 7 wwllll
4 5 wwll.lm
5 5 wl..llm
6 6 wlllmm
7 7 wllmm
8 8 llmm
9 9 mm
mir wl lm md dk
layer
2>10 15 -1 whmd
1 17 wl
0 19 w
5 12 rR
8 9 rR
''',SU%11+'''
1 6 w
2 4 wwl
3 2 wwwll
4 1 wwlllm
5 1 wl.llm
6 1 wl.llm
7 2 wlllmm
8 4 llmm
9 6 mm
flip 19 wl lm md dk
layer
0 9 wm
1 9 wm
2>10 8 0 whmd
4 9 rR
7 9 rR
''')
e('CINDER MORNINGSTAR','''
0 6 yo
0 1 yo
1 2 ll
1 11 yo
2 10 ml
5 0 yol
6 1 mm
5 11 ro
6 11 d
9 10 dr
10 11 o
10 6 or
1 5 wlmm
2 4 llmoym
3 3 llmooymd
4 3 lmoymmyd
5 3 loyhyoyd
6 3 lmyooymd
7 3 moymmoyd
8 4 mmoymd
9 5 dddd
''')
e('IRON MORNINGSTAR_2','''
0 6 w
0 1 w
1 2 wl
0 11 w
1 10 lm
4 0 w
5 0 wwl
4 12 l
5 11 md
9 10 md
10 11 d
10 6 lm
11 6 d
1 4 wwwll
2 3 wwl
2 8 lm
3 2 wl
3 9 lm
4>6 2 0 wl
4>6 9 0 md
7 2 lm
7 9 md
8 3 lm
8 8 md
9 4 mmddd
2 6 lm
4 5 wll
5 4 lwkmm
6 5 lmd
7 6 m
8 6 m
''')
e('MOONSPIKE FLAIL','''
0 6 w
0 1 w
1 2 wl
0 11 w
1 10 l
5 0 wwl
5 12 m
6 1 l
9 10 md
1 4 wwwww
2 3 whhhhhc
3 2 whcChhhhc
4 2 whhhhhcCc
5 2 whhhchhhcC
6 2 hhcChhhcC
7 2 chhhhcChC
8 3 cchhhcC
9 4 ccCCC
''',(7,0),(3,0),14,15,'''
9 10 sS
10 9 s
11 9 S
12 7 ss
13 6 sS
14 5 lmd
''','''
10 9 sS
11 9 s
12 10 S
13 9 s
14 9 sS
15 8 lmmd
''')
e('CHAOS NOVA STAFF','''
0 3 ww
1 1 wl
2 0 wl
3 0 l
0 8 wll
1 10 lm
2 11 lm
3 12 m
7 12 m
8 11 mm
9 9 mmd
10 8 dd
7 0 l
8 0 lm
9 1 lm
10 3 m
1 6 p
2 6 p
3 5 php
4 4 phwhp
5 2 pphwwwhPP
6 4 phwhP
7 5 phP
8 6 P
9 6 P
''',(7,0),(3,0),10,10)
g('VERDANT REPEATER','''
1 11 w
2 11 wl
3 12 wl
4 13 wl
5 13 wlm
6 14 wlm
7 14 wlm
mirh 16 wl lm md
layer
3 10 s
4 10 s
5 10 s
6 9 s
7 9 s
mirh 16 ss
layer
2 3 y
2 5 y
2 7 y
3 2 wllllld
4 2 lymymyd
5 2 lymymyd
6 2 lmmmmmd
7 0 nnnnnnnnnnnnnnn
8 0 nbbbbbbbbbbbbbbwwww
9 0 nbbqqqqqqqqbbb
10 0 nq
10 3 nb
11 3 nb
12 2 nb
13 2 nb
14 2 qq
''','''
2 4 ww
1 6 wwl
1 9 lll
2 7 lll
2 10 ll
3 12 ll
mir wl lm
layer
3 5 s
4 6 s
5 6 s
6 7 s
7 7 s
8 8 s
mir ss
layer
2>15 16 -1 nbq
0 19 w
1 17 ww
14 2 nbb
15 2 nbq
16 1 nq
5 7 wl
6 6 lml
7 5 lmyml
8 4 lmymml
9 3 lmymmd
10 3 mymmd
11 3 mmmd
12 4 dd
6 4 y
8 2 y
layer
13 8 nb
14 8 nb
15 9 nb
16 10 nb
17 10 qq
''')
g('IRON ONSLAUGHT','''
4 4 wwwwww
5 4 lkmkmd
6 0 wlwwwwwwwwwwww
7 0 wlllllllllllll
8 0 wmmmmmkkmmmmmm
9 0 lddddddddddddd
10 0 md
3 13 ooooooo
4 13 orrrrrR
5 13 orkkkkR
6 13 orkhckR
7 13 orkccCR
8 13 orkCCkR
9 13 orkkkkR
10 13 RRRRRRR
10 3 nb
11 3 nb
12 2 nb
13 2 nb
14 2 qq
10 6 m
11 5 m
10 9 wlm
11 9 wlm
12 10 wlm
13 10 ddd
''','''
5>13 9 -1 wllmmd
14 0 wllmd
15 0 lmd
16 0 dd
5 6 ww
6 5 wlm
7 4 wkm
8 4 l
0 14 oo
1 13 orro
2 12 orkkro
3 11 orkhckrR
4 10 orkhccckrR
5 11 rkccCkrR
6 12 rkCkrR
7 13 rkrR
8 14 rR
9 11 wl
10 12 wlm
11 13 wlm
12 14 dd
layer
13 7 nb
14 8 nb
15 9 nb
16 9 nb
17 10 qq
''')
g('CLOCKWORK BLASTER','''
3>11 12 0 lm
3 14 wwwwww
4 14 mmmmmk
6 14 wwwwww
7 14 mmmmmk
9 14 wwwwww
10 14 mmmmmk
3 17 n
4 17 b
6 17 n
7 17 b
9 17 n
10 17 b
5 0 nn
6 0 nbn
7 0 nnnn
8 0 nbb
9 0 bb
9 3 nb
10 3 nb
11 3 nb
12 2 nb
13 2 nb
14 1 qqq
layer
2 7 yn
3 5 ynnnnb
4 4 ynnqqnnb
5 4 ynqnnqnb
6 3 ynnqnbqnbb
7 3 nnnqnbqnbb
8 4 nnqnbqbb
9 4 nnnqqnbb
10 5 nnnnbb
11 7 bb
''','''
0>5 17 -1 wm
0>4 13 -1 wm
4>8 17 -1 wm
2 11 nb
2 15 nb
6 15 nb
14 1 nn
15 1 nbn
16 2 nn
13 3 nb
layer
5 8 yn
6 6 ynnnnb
7 5 ynnqqnnb
8 5 ynqnnqnb
9 4 ynnqnbqnbb
10 4 nnnqnbqnbb
11 5 nnqnbqbb
12 5 nnnqqnbb
13 6 nnnnbb
layer
13 8 nb
14 8 nb
15 9 nb
16 9 nb
17 10 qq
''')
g('VOID PISTOL','''
3 2 w
4 2 wlwwww
5 2 wllllllll
6 2 lmkppkmmmppppp
7 2 lmmkkmmmm
8 2 ddddddd
4>8 9 0 wm
2>10 11 0 wm
1>11 13 0 wm
4 16 ppp
5 15 pkkkP
6 15 pkhkP
7 15 pkkkP
8 16 PPP
9 3 lmd
10 3 lmd
11 2 lmd
12 2 lmd
13 1 lmd
14 1 ddd
9 7 m
10 6 mm
''','''
6>12 8 -1 wlmmd
13 2 lmd
7 6 w
8 6 lpp
5 12 pp
3 14 pp
4>9 8 1 wm
2>9 9 1 wm
0>9 10 1 wm
0 17 pp
1 16 pkkP
2 16 pkkP
3 17 PP
layer
12 7 lmd
13 7 lmd
14 8 lmd
15 9 lmd
16 9 lmd
17 10 ddd
''')
g('COPPERHAND REVOLVER','''
3 1 s
4 2 sS
3 5 ssssss
4 3 sSSSSSSSD
5 3 sS
6 3 sS
7 3 sS
8 3 sD
9 3 SD
10 3 SDDDDDDDD
4 5 wwwwww
5 5 wkmlkm
6 5 lkmlkd
7 5 lkmmkd
8 5 mkmdkd
9 6 dddd
2 17 w
3 11 wwwwwwww
4 11 llllllll
5 11 llllllll
6 11 mmmmmmmm
7 11 dddddddd
8 11 sssssS
2>7 18 0 lk
9 2 nb
10 2 nbb
11 2 nbb
12 1 nbbq
13 1 nbbq
14 0 nbbq
15 0 qqqq
11 6 S
12 6 SSS
11 8 S
''','''
0>6 16 -1 wlmd
0 19 k
1 18 dk
2 18 k
0 14 w
9 2 s
10 2 sS
9 4 s
11 3 sS
12 4 sSD
13 5 SDDD
7 13 S
6 14 s
5 15 s
8 12 S
5 8 ww
6 6 wwkl
7 5 wlkllm
8 4 wlkllkm
9 4 lkllkmd
10 5 llkmd
11 6 kmdD
12 7 dDD
12 10 S
13 11 S
14 10 S
layer
13 6 nbb
14 7 nbb
15 8 nbb
16 8 nbbb
17 9 nbbb
18 10 qqq
''')
g('OBSIDIAN REPEATER','''
2 12 w
3 9 wwwwwww
4 8 wllllllww
5 8 mddddddd
6 13 w
7 8 wwwwwwwwww
8 8 wlllllllllww
9 8 mmddddddddd
11 8 wwwwwwww
12 8 wllllllww
13 9 dddddd
3 5 eee
4 4 eeeE
5 3 eeeeE
6 3 ekkkE
7 3 ekrkE
8 3 ekkkE
9 3 eeeEF
10 3 eeEEF
11 4 eEEF
12 5 EFF
6 0 wl
7 0 wlm
8 0 lmd
9 0 md
11 3 u
12 2 uU
13 2 uU
14 1 uU
15 1 VV
''','''
0 19 w
1>8 17 -1 wld
0 15 w
1 14 w
2>7 12 -1 wld
5 19 w
6 17 wl
7>11 15 -1 wld
2 11 w
4 13 w
12 1 wl
13 1 wlmm
14 1 lmd
15 2 dd
7 7 eee
8 5 eeeeeE
9 4 eekkkeE
10 4 eekrkEE
11 4 eekkkEF
12 5 eeEEEF
13 6 EEFF
layer
13 9 uU
14 9 uU
15 9 uU
16 10 uU
17 10 VVV
''')
g('HIVE BLASTER','''
0 3 www
1 3 wccw
2 4 wcCw
3 5 wcCw
4 6 wccw
0 13 ww
1 11 wwcw
2 10 wcCw
3 9 wcCw
4 9 wcw
5 5 hykkhykkhy
6 4 hyykkhykkhyk
7 4 hyykkyykkyyk
8 4 yyYkkyYkkyYk
9 4 yYYkkYYkkYY
10 6 YkkYYkk
5 1 kkk
6 0 krrk
7 0 krrkk
8 0 kkkk
9 1 kk
3 0 d
4 1 d
6 16 s
7 16 sss
8 16 DDD
5 18 yy
6 18 yY
7 18 yY
8 18 yY
9 18 YY
11 3 nb
10 3 nb
12 2 nb
13 2 nb
14 2 qq
11 9 yYyY
12 9 YdYd
13 10 yY
''','''
2 1 www
3 1 wccw
4 2 wccw
5 3 wcCw
6 5 wcw
7 6 ww
0 7 ww
1 6 wccw
2 7 wcCw
3 7 wcCw
4 8 wcw
5 9 w
6>13 9 -1 hyyyYY
5 11 hykY
14 3 yYY
4 12 kk
5>9 9 1 kk
8>12 6 1 kk
11 0 d
10 1 d
12 0 kkk
13 0 krrkk
14 0 krrk
15 1 kkk
1>4 16 -1 sD
0 16 yyy
1 18 yY
2 19 Y
11 11 yY
12 11 Yd
10 12 yY
layer
13 7 nb
14 8 nb
15 9 nb
16 9 nb
17 10 qq
''')
g('SCATTERGUN','''
3 18 w
4 16 wwl
5 14 wwlll
6 8 wwwwwwwwllm
7 8 llllllllmmm
8 8 mmmmmmmmmmd
9 8 ddddddddddd
10 15 dddd
11 17 dd
3>12 19 0 k
6>9 11 0 s
3 5 s
4 6 sS
5 5 sSS
7 3 nnsSS
8 1 nnbbbbb
9 0 nbbbbbbb
10 0 nbbbbbbbbbbbbbb
11 0 nbq
12 0 nq
11 4 nb
12 3 nb
13 3 nb
14 2 qq
''','''
4>10 10 -1 wlmd
6>10 12 -1 bq
1 12 wl
2 11 wlll
3 10 wlllmm
4 10 wlllmmd
5 9 wlmmmdddd
6 14 ddddd
0>6 13 1 kk
6 8 s
7 9 s
8 10 S
10 3 nnbb
11 2 nbbbbb
12 1 nbbbbbb
13 0 nbbbq
14 0 nbbq
15 0 nbq
16 0 qq
7 4 s
8 4 sS
9 3 sSS
layer
13 7 nb
14 8 nb
15 9 nb
16 9 nb
17 10 qq
''')
g('ARCANE BLASTER','''
4 6 w
5 5 wl
4 10 w
5 9 wl
6 4 wwwwwwwww
7 3 wkkkkkkkkkm
8 3 lkhchhchcCm
9 3 lkcCCCCCCkm
10 4 ddddddddd
6 0 www
7 0 wl
8 0 wl
9 0 lm
10 0 mmmm
7 14 wwww
8 14 llll
9 14 dddd
5>11 14 0 w
5>11 16 0 w
6 18 r
7 18 wr
8 18 wr
9 18 rR
10 18 R
11 3 lm
12 3 lm
13 2 lm
14 2 dd
11 10 rR
12 10 rR
13 11 wR
''','''
4>11 9 -1 wkhcCkd
4 7 w
5 6 wl
7 3 ww
8 3 l
12 1 wlmmmm
13 0 wl
14 0 wl
15 0 lm
15 2 mm
14 3 mm
13 4 m
0>3 16 -1 wld
1>6 10 1 wm
0>5 13 1 w
0 17 rrw
1 18 rr
2 18 R
8 13 rR
9 14 rR
10 15 wR
layer
13 7 lm
14 8 lm
15 9 lm
16 9 lm
17 10 dd
''')
