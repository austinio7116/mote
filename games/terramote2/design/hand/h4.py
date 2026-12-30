"""Batch 2a at the size in the hand: slanted (shaft x+y=19,20) and upright (shaft x=9,10)."""
from pix import *
import re
H={}
C={m[1]:m[2] for m in re.finditer(r"^w\('([^']+)',\d+,'([^']+)'",open(os.path.dirname(os.path.abspath(__file__))+'/n4.py').read(),re.M)}
def d(name,D,U): H[name]=(draw(C[name],D,20,20),draw(C[name],U,20,26))
d('WOOD AXE','''
1 9 w
2 8 wll
3 7 wlmm
4 6 wlmmd
5 5 wlmmdm
6 4 wlmmdmmdd
7 4 wmmdddddd
8 9 ddd
move
layer
5 9 wl
6 9 lmmd
7 10 mdd
8 11 dk
layer
3>16 16 -1 lm
17 2 dk
7 12 rR
9 10 rR
''','''
4 16 lw
5 14 mmlw
6 12 mmmmlw
7>10 11 0 dmmmmlw
11 12 mmmmlw
12 14 mmlw
13 16 lw
layer
7 5 wlll
8 5 lmmm
9 5 lmmd
10 5 dddk
layer
3>23 9 0 lm
24 9 dk
7 9 rR
10 9 rR
''')
d('IRON AXE','''
2 8 wwl
3 6 wwllm
4 5 wllmmd
5 4 wllmmddd
6 3 wllmmdddddd
7 3 wlmmddddddd
8 2 wllmmddddd
9 2 wlmm
10 2 wlm
11 2 wl
12 2 w
move
layer
5 9 wl
6 9 lmmd
7 10 mdd
8 11 dk
layer
3>16 16 -1 yb
17 2 lk
6 13 ld
9 10 ld
''','''
4 14 llw
5 12 mmllw
6 11 dmmmllw
7 11 ddmmllw
8 11 ddmmmllw
9 11 ddmmmllw
10 12 ddmmllw
11 14 dmllw
12 14 mmllw
13 15 mllw
14 15 mllw
15 16 llw
16 16 lw
17 16 w
layer
7 5 wllm
8 5 lmmd
9 5 mddk
layer
3>23 9 0 yb
24 9 lk
6 9 ld
10 9 ld
''')
d('TWIN CLEAVER','''
0 11 w
1 10 wl
2 10 lm
3 9 wmm
4 9 lmd
5 7 wlmmdd
6 5 wwlmmmddd
7 4 wlmmmdddd
8 5 mm
8 9 ddd
mir ww lm md dk
layer
2 17 w
3 16 wm
4>16 15 -1 pq
17 2 lk
5 14 md
7 12 rR
9 10 rR
layer
5 10 hhhc
6 9 hhcccC
7 9 heKceC
8 9 hccccC
9 10 cKcKC
''','''
3 2 w
4 2 wl
5 3 wlm
6 3 wlmm
7 4 wlmmd
8 5 wlmd
9 5 wlmd
10 4 wlmmd
11 3 wlmm
12 3 wlm
13 2 wl
14 2 w
flip 19 ww lm md dk
layer
1 9 w
2 9 wm
3>23 9 0 pq
24 9 lk
6 9 rR
9 9 rR
12 9 rR
layer
6 8 hhhc
7 7 hhcccC
8 7 heKceC
9 7 hccccC
10 8 cKcKC
''')
d('STEEL BARDICHE','''
1 12 wwl
2 10 wllm
3 8 wllmd
4 7 wllmd
5 6 wllmd
5 12 dd
6 5 wllmd
6 11 dd
7 4 wllmd
7 11 d
8 3 wllmd
9 3 wlmd
10 3 wlmd
11 3 wllmdd
12 5 lmdd
move
layer
2 17 r
3 16 yr
4 15 lk
5 14 yO
6 13 yO
7 12 yO
8>16 11 -1 pq
11 8 yO
12 7 yO
17 2 yO
''','''
2 15 lw
3 14 mlw
4 13 dmllw
5 11 dddmmllw
6 11 dddmmllw
7 13 dmmllw
8>13 14 0 dmllw
14 13 dmmllw
15 11 dddmmlw
16 11 ddmmlw
17 12 mllw
18 13 lw
layer
1 9 r
2 9 yr
3 9 lk
4 9 lk
5 9 yO
6 9 yO
7>23 9 0 pq
15 9 yO
16 9 yO
24 9 yO
''')
d('GILDED REAPER','''
1 9 lm
2 10 lmmmd
3 12 lmmmmd
4 13 wllmmd
5 15 wlmmd
6 15 wllmd
7 16 wlmd
8 16 wlmd
9 16 wlmd
10 16 wlmd
11 16 wlmd
12 15 wlmd
13 15 wlmd
14 14 wlmd
15 13 wlmd
16 12 wlmd
17 11 wld
18 10 wd
layer
5 14 hG
6 13 hG
7>16 12 -1 sT
8 11 hG
12 7 hG
14 5 hG
17 2 hG
''','''
2 4 lm
3 5 lmmmmmmmd
4 7 llllmmmmmd
5 12 wwllmmd
6 14 wllmd
7 15 wlmd
8 15 wlmd
9 15 wlmd
10 15 wlmd
11 15 wlmd
12 14 wlmd
13 14 wlmd
14 13 wlmd
15 12 wlmd
16 11 wlm
17 10 wd
layer
5 9 hG
6 9 hG
7>23 9 0 sT
8 9 hG
14 9 hG
18 9 hG
24 9 hG
''')
d('IRON BATTLEAXE','''
1 9 www
2 7 wwlmm
3 6 wllmd
4 5 wllmdd
5 5 wlmddddd
6 4 wlmmddddd
7 4 wlmddddd
8 4 wl
8 9 dd
mir wl lm md dk
layer
2 17 w
3 16 wl
4 15 lk
5 14 lk
6>16 13 -1 pq
7 12 lk
9 10 lk
17 2 wk
''','''
4 3 w
5 2 wl
6 2 wlm
7 1 wllmd
8 1 wlmmdddd
9 1 wlmmdddd
10 1 wlmmdddd
11 1 wllmd
12 2 wlm
13 2 wl
14 3 w
flip 19 wl lm md dk
layer
1 9 w
2 9 wl
3 9 lm
4 9 lk
5>23 9 0 pq
7 9 lk
11 9 lk
24 9 wk
''')
d('WAR CLEAVER','''
1 8 w
2 7 ww
3 6 wwmm
4 5 wwmmmd
5 5 wwmmmmd
6 3 wwlmmmmddd
7 2 wwlmmmmdddd
8 2 wwlmmmmddd
9 3 wwlmmmdd
10 4 wwlmmd
11 5 wwmd
12 6 md
move
layer
3 16 lk
4 15 lk
5 14 lk
6 13 lk
7 12 lk
8 11 lk
9 10 lk
10>16 9 -1 yb
17 2 lk
11 12 kk
12 11 kheEk
13 11 keeEk
14 12 kk
''','''
4>7 11 0 dmmmmlww
8 11 dmmmmww
9 11 dmmmww
10 11 dmmmmww
11>14 11 0 dmmmmlww
15 12 mmmmlww
8 12 kkk
9 12 kheEk
10 12 keeEk
11 12 kkk
layer
3>14 9 0 lk
9 9 rk
15>23 9 0 yb
24 9 lk
''')
d('COPPER WARAXE','''
1 8 www
2 5 wwwll
3 5 wlm
4 5 wlmm
5 5 wlmmdd
6 5 wl
6 8 mdddd
7 5 wl
7 9 dddd
8 10 d
mir wl lm md dk
layer
1 18 w
2 17 wl
3 16 lm
4 15 lm
5 14 md
6>16 13 -1 oq
7 12 sS
9 10 sS
17 2 ld
''','''
4 4 www
5 2 wwlm
6 2 wlm
7 2 wlmdd
8 2 wlmdddd
9 2 wlmdddd
10 2 wlmdd
11 2 wlm
12 2 wwlm
13 4 wll
flip 19 wl lm md dk
layer
0 9 w
1 9 wl
2 9 lm
3 9 lm
4 9 md
5>23 9 0 oq
6 9 sS
11 9 sS
24 9 ld
''')
d('FROST HATCHET','''
4 17 lw
5 15 mmlw
6 14 dmmmlw
7 14 ddmmlw
8 12 dddmmmlw
9 11 dddmmmmlw
10 11 ddmmmmllw
11 11 lllllllw
12 14 mllw
13 15 lw
layer
12 11 l
13 11 l
14 11 w
12 13 l
13 13 l
14 13 l
15 13 w
layer
4 9 w
5 10 wl
6 11 md
7 11 mk
layer
3 16 ld
4>16 15 -1 yq
6 13 ld
9 10 ld
12 7 bk
14 5 bk
17 2 ld
''','''
4 17 w
5 15 mlw
6 13 mmmlw
7>9 11 0 ddmmmmlw
10 11 dmmmmllw
11 11 llllmllw
12 14 lllw
13 16 lw
layer
12 12 l
13 12 l
14 12 w
13 14 l
14 14 l
15 14 l
16 14 w
layer
6 4 w
7 5 wlm
8 6 lmm
9 7 md
layer
3 9 ld
4>23 9 0 yq
6 9 ld
10 9 ld
17 9 bk
20 9 bk
24 9 ld
''')
d('CINDER HATCHET','''
1 12 wy
1 7 wy
2 10 wyo
2 6 wyo
3 6 wyowyoo
4 3 wy
4 6 wyoooom
5 3 wyyooommd
6 4 wyooommddd
7 2 wy
7 5 yooommddd
8 3 wyooommdd
9 4 wyoom
10 6 yy
move
layer
5 9 wy
6 9 yoom
7 10 omd
8 11 dk
layer
3>16 16 -1 lq
6 13 mk
8 11 mk
17 2 ym
''','''
2 12 w
2 17 w
3 12 yy
3 16 yw
4 12 ooy
4 16 oyw
5 11 mooooyy
6 11 dmooooy
7 11 dmmoooyw
8 11 dmmoooyw
9 11 dmmoooy
10 11 dmmoooyw
11 12 mmoooyw
12 13 oooy
13 13 ooyw
14 13 oy
layer
6 6 w
7 5 wyoo
8 5 yoom
9 6 mmd
layer
3>23 9 0 lq
6 9 mk
10 9 mk
24 9 ym
''')
d('INFERNO WARAXE','''
1 7 w
1 11 wy
2 7 wyyoor
3 5 wyyorrm
4 5 yorrmmd
5 4 wyorrmmmdd
6 5 yormmmddd
7 4 wyormmddd
8 3 wyorr
8 10 dd
mir wy yo or rr ml dd
layer
2 17 w
3 16 wo
4 15 or
5 14 lk
6>16 13 -1 nq
7 12 lk
9 10 lk
12 7 or
17 2 yo
''','''
3 3 w
4 3 yo
5 1 wyor
6 2 yorrm
7 2 yormmdd
8 1 wyormmdd
9 2 yormmdd
10 2 yormmd
11 1 wyorm
12 3 yor
13 3 yo
14 3 w
flip 19 wy yo or rr ml
layer
1 9 w
2 9 wo
3 9 or
4 9 lk
5>23 9 0 nq
6 9 lk
11 9 lk
16 9 or
24 9 yo
''')
