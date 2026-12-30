"""Batch 4 at the size in the hand. e(): the head stands upright in both pictures; d(): heads that lie along the shaft."""
from pix import *
import re
H={}
C={m[1]:m[2] for m in re.finditer(r"^w\('([^']+)',\d+,'([^']+)'",open(os.path.dirname(os.path.abspath(__file__))+'/n7.py').read(),re.M)}
def d(name,D,U): H[name]=(draw(C[name],D,20,20),draw(C[name],U,20,26))
def at(r,dx,dy):
    def f(m): return '%d%s %d'%(int(m[1])+dy,'>%d'%(int(m[2])+dy) if m[2] else '',int(m[3])+dx)
    return re.sub(r'^(\d+)(?:>(\d+))? (\d+)',f,r.strip('\n'),flags=re.M)
SS='%d>16 %d -1 nq\n17 2 md\nlayer\n'; SU='%d>23 9 0 nq\n24 9 md\nlayer\n'
def e(name,head,ds,us,ts=11,tu=11,xs='',xu=''): d(name,SS%(ts,19-ts)+at(head,*ds)+'\n'+xs,SU%tu+at(head,*us)+'\n'+xu)
e('NEBULA ROD','''
0 4 llll
1 3 llwmmm
2 2 lwwpppmd
3 2 llpppPmd
4 2 lpPmppPd
5 2 mmppPmdd
6 3 mpPmdd
7 4 mddd
9 0 cc
8 0 C
7 1 C
8 2 ccc
7 5 ccc
6 7 ccc
5 9 cc
4 10 cc
3 11 cc
2 11 cC
2 10 C
''',(7,1),(4,1),10,9)
d('DOOMBRINGER WAND','''
0 13 w
1 11 wll
2 9 wllm
3 8 wllm
4 8 wlm
5 7 wlmd
6 7 wllmmd
7 8 wlmmmd
8 9 lmmmd
4 6 w
5 5 w
mir wl lm md dk
layer
10>16 9 -1 nq
17 2 md
layer
2 12 rrr
3 11 royoR
4 11 oykyoR
5 11 oykyoR
6 11 royoR
7 12 RRR
''','''
0 5 w
1 3 wll
2 2 wllm
3 2 wlm
4 1 wllm
5 1 wllm
6 2 wllmd
7 2 wllmmmmm
8 4 lmmmmm
9 6 mmmm
3 0 w
flip 19 wl lm md dk
layer
10>23 9 0 nq
24 9 md
layer
1 8 rrrr
2 7 royyoR
3 7 oykkyR
4 7 oykkyR
5 7 royyoR
6 8 RRRR
''')
e('TIDE SCEPTER','''
0 4 www
1 2 wwllwllww
2 1 wldlldlldlm
3 0 wlldlldlldlmm
4 0 wlldlldlldlmm
5 1 mldlldlldmm
6 2 mldldldmm
7 3 mdldldm
8 4 gghPG
9 4 GhPPG
10 5 GG
''',(6,0),(3,0),10,11)
d('SHADOWBEAM STAFF','''
0 13 l
1 11 lmd
2 10 lmmd
3 9 lmmd
4 8 lmmdk
5 7 lmmddk
6 7 lmmdk
7 8 lmddk
8 9 ddk
5 5 l
2 8 m
mir lm md dk kk
layer
0 18 pw
1>8 17 -1 pwp
layer
9>16 10 -1 nq
9 9 PpP
17 2 md
''','''
0 6 l
1 5 lmd
2 4 lmmd
3 3 lmmmd
4 3 lmmdk
5 2 lmmmdk
6 2 lmmmdk
7 3 lmmdk
8 4 lmddk
9 6 dk
2 1 l
5 0 m
flip 19 lm md dk kk
layer
0>9 8 0 pwwp
layer
10>23 9 0 nq
10 8 PppP
24 9 md
''')
d('RADIANT SCEPTER','''
4 5 www
5 3 wwwll
6 4 wwllll
7 3 wwwllllm
8 5 wwllllm
9 7 wllm
mir ww lm md
layer
0 12 yyyyy
1 11 yh
1 16 yo
2 10 yh
2 17 yo
3 10 y
3 18 o
4 10 y
4 18 o
5 10 yy
5 17 yo
6 11 yy
6 16 oo
7 12 ooooo
2 14 w
3 13 www
4 14 w
layer
8>16 11 -1 nq
17 2 lm
''','''
3 0 ww
4 0 wwll
5 1 wwlll
6 0 wwwllll
7 2 wwllllm
8 3 wllllmm
9 6 llm
flip 19 ww lm md
layer
0 8 yyyy
1 6 yhyyyo
2 6 yy
2 12 yo
3 5 yy
3 13 oo
4 5 yy
4 13 oo
5 6 yy
5 12 oo
6 6 yyyyyooo
7 8 oooo
1 7 yyyyyy
2 9 ww
3 8 wwww
4 9 ww
layer
8>23 9 0 nq
24 9 lm
''')
e('PRISM SCEPTER','''
1 6 rrrrrr
2 7 rrrrr
3 7 ooooo
4 8 yyyy
5 8 yyyy
6 9 ggg
7 9 uuu
8 10 vv
4 0 www
layer
0 5 w
1 4 wld
2 4 wcd
3 3 wclmd
4 3 wclmd
5 2 wcllmmd
6 2 wcllmmd
7 1 wcclllmmd
8 1 wllllmmmd
9 0 ddddddddddd
10 4 nbb
''',(7,0),(4,0),11,10)
e('AMETHYST ROD','''
0 6 w
1 5 wld
2>8 5 0 wlmd
2 1 w
3 0 wlm
4 0 wllm
5 1 wllm
6 1 wllmd
7 2 wllmd
2 11 w
3 10 wlm
4 9 wlmd
5 9 wlmd
6 8 wlmd
7 8 wlmd
8 1 ssllssSSmSS
9 2 sssSSSSSk
10 3 SSSSkk
''',(7,0),(3,0))
e('EMBERFLAME STAFF','''
0 3 nnnnnnn
1 2 nbbbbbbbb
2 2 nq
2 9 q
3>11 2 0 nq
3 8 sSs
4 7 ssSSk
5 6 sroyorS
6 6 soyhyoS
7 6 soyhyoS
8 6 soyhyoS
9 6 sroyorS
10 7 sSSSk
11 8 SSk
4 5 o
10 12 y
''',(6,0),(7,0),12,11)
e('NIGHTSHADE WAND','''
0 6 w
1 5 wlm
2 5 wlm
2 0 www
3 0 wlllllmmllmw
4 2 wllyyYmmd
5 3 llyhYmm
6 3 llyYYmm
7 2 wllmmmmd
8 1 wllm
8 7 mmd
9 1 wl
9 9 md
layer
8 5 G
9 4 v
9 6 vv
10 5 vwk
10 3 vk
''',(7,0),(3,0),11,8,'11 5 gg\n10 5 gGG\n13 9 gG\n12 9 g\n','14 11 gg\n15 11 GG\n17 6 gg\n18 7 GG\n')
e('VORTEX WAND','''
0 4 wwwlll
1 2 wwllmmmmm
2 1 wlm
2 10 mmd
3 0 wlm
3 4 wlll
3 11 md
4 0 wl
4 3 wlmmm
4 8 md
4 11 md
5 0 wl
5 3 wl
5 6 h
5 8 md
5 11 md
6 0 wl
6 3 wlm
6 6 hmm
6 11 md
7 0 wl
7 4 llm
7 10 mmd
8 0 wlm
8 5 lmmmmd
9 1 wl
''',(7,0),(3,0),11,12,'10 7 wlm\n','10 4 wlm\n11 5 wllm\n12 7 wlm\n')
e('TIDECALLER WAND','''
0 4 wwwwww
1 2 wwwwwwwww
2 1 wlllwwwwwww
3 0 wllccCCdwwww
4 0 wlccCd
4 10 ww
5 0 wlcCd
5 10 w
6 0 wlcCd
7 0 wlccCd
7 11 w
8 1 wlccCdddddd
9 2 llccwcCCwCd
10 3 CCCCCCCCC
''',(7,0),(4,0),11,11,'11 7 nnb\n','11 8 nnbb\n')
d('TEMPEST COIL','''
4>16 15 -1 nq
17 2 md
layer
6>11 5 1 www
4>9 8 1 www
2>7 11 1 www
7>11 5 1 ll
5>9 8 1 ll
3>7 11 1 ll
mir ww ld md
layer
0 16 ww
1 15 wllm
2 15 llmm
3 16 md
layer
1 13 hh
2 12 h
1 11 h
0 9 hh
1 8 h
mir hh
''','''
3>23 9 0 nq
24 9 md
layer
4 6 wwwllmmd
5 7 lllmmd
6 5 wwwwllmmmd
7 6 lllmmmmd
9 4 wwwwlllmmmmd
10 5 llllmmmmmd
0 8 wwww
1 7 wllllm
2 7 llllmd
3 8 mmmd
layer
1 5 hh
2 4 h
3 3 h
2 2 h
3 1 h
1 13 hh
2 15 h
3 16 h
2 17 h
3 18 h
''')
e('SUNBURST SCEPTER','''
0 6 y
1 6 y
3 4 yyyyy
4 3 yhhhyyo
5 3 yhwhyyo
6 3 yhhhyyo
7 3 yyyyyoo
8 4 ooooo
5 0 yy
6 0 y
5 11 yo
6 12 o
1 1 y
2 2 yy
1 11 y
2 10 yo
9 10 oo
10 11 o
9 2 oo
10 1 o
10 6 o
11 6 o
''',(7,0),(3,0),11,12)
d('CRIMSON FOCUS','''
1 9 w
2 8 wl
3 8 wl
4 7 wlm
5 7 wlm
6 8 wllm
7 9 llmm
8 10 mm
4 5 w
5 6 l
mir wl lm md dk
layer
9>16 10 -1 nq
11 7 rrR
12 7 RR
17 2 md
layer
0 14 w
1 14 r
2 13 hrR
3 12 whrrR
4 11 whrrrrR
5 11 hrrrrRR
6 12 rrrRR
7 13 RRR
9 14 r
10 14 R
''','''
1 3 w
2 2 wl
3 2 wl
4 2 wlm
5 2 wlm
6 3 wlm
7 3 wllm
8 5 llmmm
9 7 lmm
4 0 w
5 1 l
flip 19 wl lm md dk
layer
10>23 9 0 nq
14 9 rR
15 9 rR
24 9 md
layer
0 9 w
1 9 rR
2 8 hrrR
3 7 whrrrR
4 6 whhrrrrR
5 6 hrrrrrRR
6 7 rrrrRR
7 8 RRRR
''')
