"""Batch 3 at the size in the hand: slanted (axis x+y=19) and upright (x=9,10)."""
from pix import *
import re
H={}
C={m[1]:m[2] for m in re.finditer(r"^w\('([^']+)',\d+,'([^']+)'",open(os.path.dirname(os.path.abspath(__file__))+'/n6.py').read(),re.M)}
def d(name,D,U): H[name]=(draw(C[name],D,20,20),draw(C[name],U,20,26))
d('VERDANT PIKE','''
0 19 w
1 17 wG
2 15 wlG
3 14 wlG
4 14 lG
5 13 lG
2 9 ww
3 8 wl
3 11 w
4 8 wl
5 9 wlm
6 10 lmm
mir wl lm md GG
layer
7>16 12 -1 nq
11 8 pb
14 5 pb
17 2 bq
''','''
0 9 wm
1 8 wlmd
2 8 wGGd
3 7 wlGGmd
4 7 wlGGmd
5 8 lGGd
6 8 lGGd
4 3 ww
5 2 wl
5 5 w
6 2 wl
7 3 wll
8 4 lllll
4 15 ll
5 14 l
5 16 md
6 16 md
7 14 mmd
8 9 GGmmmm
layer
9>23 9 0 nq
14 9 pb
18 9 pb
24 9 bq
''')
d('SUNFORK LANCE','''
0 19 w
1>5 17 -1 wl
0 13 w
1 11 wl
2 10 wl
3 9 wl
4 8 wl
5 8 wll
6 9 llm
mir wl lm
layer
5 12 hyy
6 11 hhyo
7 10 yhyyo
8 10 yyyoo
9 11 yoo
layer
10>16 9 -1 nq
12 7 wd
17 2 mk
''','''
0 9 w
1>6 9 0 wm
3 4 w
4>8 4 0 wl
9 4 wlll
10 5 llmm
3 15 w
4>8 14 0 lm
9 12 mmmd
10 11 mmmd
layer
6 8 yyy
7 7 yhhyyo
8 7 yhyyyo
9 7 yyyyoo
10 8 yyoo
layer
11>23 9 0 nq
13 9 wd
18 9 wd
24 9 mk
''')
d('SILVER PIKE','''
0 19 w
1 17 wd
2 15 wwld
3 14 wwld
4 14 wd
layer
5 13 nB
6 12 nB
layer
7>16 12 -1 pq
11 8 lm
17 2 ld
''','''
0 9 w
1 9 wd
2 8 wlmd
3 8 wlmd
4 8 wlmd
5 9 wd
layer
6 8 nnbB
7 9 nB
layer
8>23 9 0 pq
15 9 lm
24 9 ld
''')
d('GILDED SPEAR','''
0 19 w
1 17 wm
2 15 wlm
3 13 wllm
4 11 wlllm
5 10 wl
5 13 lm
6 12 lm
mir wl lm md
layer
7>16 12 -1 nq
7 11 rrR
8 10 rrR
9 11 rr
10 12 rrr
11 14 rR
12 15 r
10 10 r
11 10 rR
12 11 R
14 5 ld
17 2 md
''','''
0 9 wm
1 9 wm
2 8 wlmd
3 8 wlmd
4 7 wllmmd
5 6 wlllmmmd
6 5 wllllmmmmd
7 5 wl
7 13 md
7 8 llmm
layer
8 9 rR
9 9 rR
10 9 rrr
11 9 rRrr
12 11 rR
12 13 r
13 12 R
12 9 nq
13>23 9 0 nq
19 9 ld
24 9 md
''')
d('FROST LANCE','''
0 19 w
1 17 wm
2 15 wcm
3 14 wcm
4 14 cm
1 13 w
2 12 wc
3 11 wc
4 12 wl
mir wl lm md cm
layer
5 12 rR
6 12 RR
6 11 r
layer
7>16 12 -1 nq
8 11 sS
17 2 sS
''','''
0 9 wm
1 8 wclm
2 8 wclm
3 8 wclm
4 8 wclm
2 5 w
3 5 wc
4 5 wcl
5 6 wclcmd
2 14 m
3 13 lm
4 12 clm
5 12 lm
6 8 rrRR
7 9 rR
layer
8>23 9 0 nq
9 9 sS
24 9 sS
''')
d('GLACIER LANCE','''
0 19 w
1>4 17 -1 wm
5>9 12 -1 wlm
5 13 gG
layer
8 5 www
9 4 wllmm
10 4 whcCd
11 4 lcCCd
12 4 mmmdd
13 5 ddk
layer
13>16 5 -1 lb
14 4 nq
16 2 nq
17 2 md
''','''
0 9 w
1>6 9 0 wm
7>14 8 0 wlmd
5 9 gG
10 9 gG
layer
14 7 wwwlmm
15 6 wllllmmd
16 6 wlhccCmd
17 6 llcCCmdd
18 7 mmmddd
19 8 dddk
layer
20 9 lb
21 9 nq
22 9 lb
23 9 nq
24 9 md
''')
d('SHADOW LANCE','''
0 12 wwllllll
1 13 wllmmm
2 16 mm
mir wl lm md
layer
4 8 wwllllll
5 9 wllmmm
6 12 mm
mir wl lm md
layer
8 4 wwllllll
9 5 wllmm
mir wl lm md
layer
0 19 p
4 15 p
8 11 p
3 15 l
7 11 l
layer
10>16 9 -1 nq
13 6 pd
17 2 md
''','''
0 9 pp
1 8 llmm
2 7 lll  m
2 10 mmm
3 6 wll
3 11 mmd
4 5 wl
4 13 md
5 5 w
5 14 d
layer
6 9 pp
7 8 llmm
8 7 lllmmm
9 6 wll
9 11 mmd
10 5 wl
10 13 md
11 5 w
11 14 d
layer
12 9 pp
13 8 llmm
14 7 lllmmm
15 6 wl
15 12 md
16 6 w
16 13 d
layer
16>23 9 0 nq
20 9 pd
24 9 md
''')
d('FROSTPIERCER','''
0 19 w
1 17 wm
2 16 wm
3>7 14 -1 wlmd
5 11 ww
6 9 wwl
7 8 wl
8 7 w
mir wl lm md
layer
8>16 11 -1 nq
11 7 rrR
12 6 rRR
14 5 lm
17 2 ld
''','''
0 9 w
1 9 wm
2 9 wm
3>8 8 0 wlmd
7 6 ww
7 12 mm
8 5 wl
8 13 md
9 5 wl
9 13 md
10 5 w
10 14 d
layer
9>23 9 0 nq
14 9 rR
15 8 rrRR
16 9 RR
20 9 lm
24 9 ld
''')
d('EMERALD LANCE','''
0 16 wwww
1 14 wwlll
2 13 wlccC
3 12 wlccC
4 11 wlccC
5 11 llcC
6 12 ll
mir wl lm md cC CC
layer
5 8 g
6 8 gg
7 9 ggG
8 10 gGGG
9 10 gGGD
10 11 GGD
11 12 D
layer
9>16 10 -1 nq
11 6 gg
12 6 g
14 7 GG
17 2 gD
''','''
0 9 w
1 9 wm
2 8 wcCd
3 8 wcCd
4 7 wlcCmd
5 7 wlcCmd
6 8 lcCd
7 8 llmd
layer
5 3 g
6 3 gg
7 4 ggg
8 5 ggGGGGGGGD
7 13 GGD
6 15 GD
5 16 D
9 7 gGGGGD
layer
10>23 9 0 nq
14 7 gg
13 6 g
17 11 GG
16 12 G
24 9 gD
''')
d('FLAMEWAND','''
0 14 o
1 13 oy
2 13 oyo
3 12 oyyo
4 10 oyyhyo
5 10 oyhhyyo
6 9 royhhhyyo
7 10 royhhyyo
8 11 royyyo
layer
5 7 w
6 7 wl
7 8 wl
8 8 wlm
9 9 lmmmmm
10 10 mddd
8 17 md
7 18 d
layer
10>16 9 -1 nq
12 7 oy
17 2 ld
''','''
0 10 o
1 9 oy
2 9 oyo
3 8 oyyo
4 6 oyyhyo
5 6 oyhhyyo
6 5 royhhhyyo
7 6 royhhyyo
8 7 royyyo
layer
5 3 w
6 3 wl
7 4 wl
8 5 wl
9 6 lmmmmmdd
10 8 lmmd
8 13 md
7 14 md
6 15 d
layer
11>23 9 0 nq
14 9 oy
24 9 ld
''')
d('INFERNO STAFF','''
0 6 cc
1 7 ccc
2 9 cC
3 7 cc
3 9 lllm
4 8 llllmm
5 8 lkylllll
6 7 lmkkmmmmm
7 7 lmmmkwkwk
8 7 mmmkoyyhhyyo
9 7 mmmdkwkoyo
10 7 mmmmmmmm
11 7 mmddddd
7 17 oo
9 18 o
layer
12>16 7 -1 nq
11 7 mm
13 6 oy
17 2 oq
''','''
0 5 cc
1 6 ccc
2 8 cC
3 6 cc
3 8 lllm
4 7 llllmm
5 7 lkylllll
6 6 lmkkmmmmm
7 6 lmmmkwkwk
8 6 mmmkoyyhhyyo
9 6 mmmdkwkoyo
10 6 mmmmmmmm
11 7 mmmdddd
12 8 mmdd
7 16 oo
9 17 o
layer
13>23 9 0 nq
14 9 oy
19 9 oy
24 9 oq
''')
d('SUNFIRE SCEPTER','''
0 9 wwwlllm
1 7 wwl
1 15 mmd
2 6 wl
2 17 md
3 5 wl
3 17 md
4>7 5 0 wl
4>8 18 0 d
4>8 17 0 m
8 5 wl
9 6 wl
9 16 md
10 6 wl
10 14 wmd
layer
11>16 6 -1 lmd
16 1 lmd
17 1 md
layer
2 11 ooo
3 9 oyyyyyo
4 9 yyhhhyo
5 8 oyhhhhyyo
6 8 oyhhhhyyo
7 9 yyhhyyo
8 9 oyyyyoo
9 11 ooo
''','''
0 6 wwwllllm
1 4 wwl
1 13 mmd
2 3 wl
2 15 md
3>8 2 0 wl
3>8 16 0 md
9 3 wl
9 15 md
10 3 wll
10 14 wd
11 5 wll
12 7 wlm
13 8 wlm
14>23 9 0 lm
24 9 md
layer
2 8 oooo
3 6 oyyyyyo
4 6 yyhhhyyo
5 5 oyhhhhhyyo
6 5 oyhhhhhyyo
7 6 yyhhhyyo
8 6 oyyyyyo
9 8 oooo
''')
