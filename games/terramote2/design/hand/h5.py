"""Batch 2b at the size in the hand: slanted (shaft x+y=19,20) and upright (shaft x=9,10)."""
from pix import *
import re
H={}
C={m[1]:m[2] for m in re.finditer(r"^w\('([^']+)',\d+,'([^']+)'",open(os.path.dirname(os.path.abspath(__file__))+'/n5.py').read(),re.M)}
def d(name,D,U): H[name]=(draw(C[name],D,20,20),draw(C[name],U,20,26))
d('GLACIER WARAXE','''
1 8 www
2 7 wllw
3 6 wlgmd
4 5 wlgGmd
5 5 wmGmmdd
6 5 wmmmdddd
7 5 wwwdddd
8 9 dd
mir wl lm md dk
layer
2 17 w
3 16 wl
4 15 lm
5>16 14 -1 nq
6 12 pPP
7 11 wppP
8 11 pPP
12 7 ld
17 2 ld
''','''
5 2 www
6 1 wllm
7 1 wlgmmdd
8 1 wlgGmddd
9 1 wlGGmddd
10 1 wlmmmdd
11 1 wllm
12 2 www
flip 19 wl lm md dk
layer
2 9 w
3 9 wl
4 9 lm
5>23 9 0 nq
7 8 wppP
8 8 pppP
9 8 pPPP
15 9 ld
24 9 ld
''')
d('FROSTWING CLEAVER','''
1 5 wwww
2 3 wwwwwww
3 2 wwllllwwm
4 2 wllllllllm
5 1 wllllllllmmm
6 1 wllmwllmllmd
7 1 wlm
7 5 wlm
7 9 wlm
8 1 wl
8 5 wl
8 9 wl
9 5 w
9 9 w
mir wl lm md dk
layer
2 17 w
3 16 wl
4 15 lk
5>16 14 -1 nq
6 12 hpP
7 11 hppP
8 11 pPP
11 8 md
17 2 ld
''','''
3 2 wwww
4 1 wwwwwwm
5 1 wllllllm
6 1 wllllllm
7 1 wlmwlmlm
8 1 wl
8 4 wl
8 7 lm
9 1 wl
9 4 wl
9 7 l
10 1 w
10 4 w
flip 19 wl lm md dk
layer
2 9 w
3 9 wl
4 9 lk
5>23 9 0 nq
6 8 hppP
7 8 pppP
8 8 pPPP
14 9 md
24 9 ld
''')
d('COPPER PICK','''
1 6 wwwww
2 4 wwllllmmm
3 10 mmmmm
4 13 dmm
mir wl lm md dk
layer
2 17 w
3 16 wn
4>16 15 -1 nq
4 14 slS
5 13 slS
11 8 gG
12 7 gG
14 5 gG
17 2 ld
''','''
3 5 wwllllmmmd
4 3 wwlllmmmmmmddd
5 1 wwlll
5 14 mmmdd
6 1 wl
6 17 dd
7 1 w
7 18 d
layer
1 9 w
2 9 nq
3 9 sS
4 9 lS
5 9 sS
6>23 9 0 nq
14 9 gG
15 9 gG
18 9 gG
19 9 gG
24 9 ld
''')
d('GOLD PICK','''
0 8 w
1 6 wwl
2 5 wllmmm
3 4 wlmmmmmmm
4 4 wlm
4 9 dmmmm
5 3 wl
5 12 dm
6 3 w
layer
5 15 mmd
6 15 lmmd
7 16 lmd
8 16 lmmd
9>12 17 0 lmd
13 17 ld
14 18 d
layer
6>16 13 -1 vq
2 16 wl
3 14 hpP
4 13 hppP
5 13 ppP
6 13 lm
12 7 lm
17 2 ld
''','''
2 2 w
3 2 wll
4 2 wllmmmm
5 2 wlmmmmmd
6 2 wll
7 2 wl
8 2 w
4 11 mmmmm
5 11 dmmmmmm
6 14 dmmmm
7 16 dmd
8 17 lm
9 18 l
layer
1 9 wl
2 9 lm
6>23 9 0 vq
3 8 hppP
4 8 pppP
5 8 pPPP
6 9 lm
15 9 lm
24 9 ld
''')
d('NIGHTMARE PICK','''
0 11 w
1 4 ww
1 12 l
2 5 wllmm
2 12 lm
3 8 llmmmmm
4 10 lmmmm
5 8 wwlmmm
6 7 wllm
7 6 wl
8 6 w
mir wl lm md dk
layer
7>16 12 -1 nq
2 17 w
3 15 lmd
4 13 lyyd
5 12 lyrkd
6 12 lyYd
7 12 md
10 9 lm
14 5 lm
17 2 ld
''','''
1 5 w
2 5 l
3 1 w
3 6 lm
4 1 wl
4 7 mm
4 1 wll
5 2 lllmmm
6 3 llmmmm
7 4 dmmmm
8 4 wlmmm
9 3 wll
10 3 l
11 3 w
flip 19 wl lm md dk
layer
9>23 9 0 nq
3 9 wl
4 9 lm
5 8 lyyd
6 8 yrkY
7 8 yrkY
8 8 dYYd
9 9 md
13 9 lm
18 9 lm
24 9 ld
''')
d('CRYSTALBANE PICK','''
2 8 wwww
3 4 wwwllllwlm
4 5 mmmmmddddm
5 11 dd
mir wl lm md dk
layer
6>16 13 -1 vq
2 16 wl
3 14 hpP
4 13 hppP
5 13 ppP
6 13 wm
9 10 wm
12 7 wm
17 2 ld
''','''
4 6 wl
5 4 wwll
6 3 wwllmm
7 2 wllmd
8 1 wlmd
9 1 wmd
10 1 wd
11 1 w
flip 19 wl lm md dk
layer
6>23 9 0 vq
1 9 w
2 9 wl
3 8 hppP
4 8 pppP
5 8 pPPP
7 9 wm
12 9 wm
17 9 wm
24 9 ld
''')
d('MOLTEN PICKAXE','''
1 7 wll
2 5 wllmom
3 4 wllmoymmm
4 4 wlmmohmmmd
5 4 lmmdmoyddd
6 6 mdd
6 10 ddd
layer
4 16 or
5 15 oyr
6 15 ohyr
7 16 hyr
8 16 ohyr
9 17 hyr
10 17 hyr
11 17 hyr
12 16 ohy
13 16 hy
14 15 oy
15 15 y
layer
6>16 13 -1 nq
3 16 ld
4 14 ldk
5 13 lmk
8 11 yr
17 2 ld
''','''
3 4 wll
4 2 wllmom
5 2 wlmoymd
6 2 wlmmohd
7 2 lmmdomd
8 3 mdddd
4 11 ooor
5 11 oyyyor
6 13 ohyyor
7 15 ohyr
8 16 hyr
9 16 hyr
10 16 hy
11 16 y
layer
2>23 9 0 nq
2 9 ld
3 8 lmdk
4 8 lmmk
5 8 lmdk
6 8 mddk
9 9 yr
24 9 ld
''')
d('RUBY MAUL','''
1 12 wwwww
2 11 lwwwwwd
3 10 llhhhmdd
4 10 llhhmmdd
5 10 llhmmmdd
6 10 llmmmmdd
7 11 mddddk
8 12 kkkk
layer
10>16 9 -1 nB
1 11 y
5 9 y
6 9 yg
7 9 ygg
8 9 yggG
9 10 GGG
8 16 G
2 18 y
12 7 yG
17 2 yG
''','''
2 7 wwwwww
3 6 lwwwwwwd
4 5 llhhhhmmdd
5 5 llhhhmmmdd
6 5 llhhmmmmdd
7 5 llhmmmmmdd
8 6 mddddddk
9 7 kkkkkk
layer
12>23 9 0 nB
2 5 y
3 5 y
2 14 g
3 14 g
7 4 y
8 4 yg
9 5 ygg
10 7 gggGGG
11 8 ggGG
9 13 GG
8 14 GG
7 15 G
15 9 yG
24 9 yG
''')
d('SLIME BLUDGEON','''
1 12 wwwww
2 10 wwlllllll
3 9 wlwmmmmmmm
4 9 wwlmmmmmmd
5 9 wlmmmmmmmd
6 9 wlmmmmmmdd
7 9 lmmmmmmddd
8 10 mmmmddddd
9 10 dmddkddk
10 14 d
10 17 d
11 14 k
layer
3 11 k
3 16 k
4 11 kk
4 15 kk
5 11 kw
5 15 wk
7 11 kkkkkk
8 11 kckckc
layer
10>16 9 -1 nq
9 10 ld
10 9 lm
12 7 md
17 2 ld
''','''
1 7 wwwwww
2 5 wwllllllll
3 4 wlwmmmmmmmmd
4 4 wwlmmmmmmmmd
5>7 4 0 wlmmmmmmmmdd
8 5 mmmmmddddd
9 5 dmdddkdddk
10 5 d
10 12 d
11 12 k
layer
3 6 k
3 13 k
4 6 kk
4 12 kk
5 6 kw
5 12 wk
7 6 kkkkkkkk
8 7 ckcckc
layer
10>23 9 0 nq
10 8 lmmd
11 9 ld
13 9 md
24 9 ld
''')
d('VOID MAUL','''
1 7 www
2 6 wllmd
3 5 wlmmd
4 4 wlmmd
5 4 wlmd
6 4 wmdd
7 4 wmd
5 9 p
4 10 p
mir wl lm md dk pp
layer
11>16 8 -1 nq
2 17 w
3 16 lm
4 15 md
5 11 ppp
6 10 pkkkp
7 10 pkhkp
8 10 pkkkP
9 11 PPP
10 9 lm
13 6 pP
17 2 ld
''','''
3 2 ww
4 1 wllm
5>10 1 0 wlmd
11 1 wmmd
12 2 dd
6 5 p
8 5 p
7 6 p
flip 19 wl lm md dk pp
layer
12>23 9 0 nq
1 9 w
2 9 lm
3 9 md
4 8 pppp
5 7 pkkkkp
6 7 pkhhkp
7 7 pkhhkp
8 7 PkkkkP
9 8 PPPP
11 9 lm
15 9 pP
24 9 ld
''')
d('GLACIAL MAUL','''
0 13 w
1 13 w
1 7 w
1 18 w
2 8 ww
2 12 wl
2 17 w
3 10 wwllmml
4 10 wwllmmm
5 9 wwllcmmmd
6 4 wwwwwwllccCmmmdd
7 9 llmmCmmdd
8 10 lmmmmdd
9 10 lmmdddd
10 12 md
10 17 d
11 13 d
12 13 d
13 13 k
11 18 k
layer
10>16 9 -1 nq
9 10 cC
11 8 cC
17 2 ld
''','''
0 9 wl
1 9 wl
1 4 w
2 5 w
2 9 wl
1 15 w
2 14 w
3 6 wwllmmlm
4 6 wwllmmmm
5 5 wwllccmmmd
6 1 wwwwwwllcCmmmmdddd
7 5 llmmCCmmdd
8 6 lmmmmmdd
9 6 lmmmmddd
10 5 m
10 14 d
11 4 m
11 15 k
layer
10>23 9 0 nq
10 9 cC
12 9 cC
24 9 ld
''')
