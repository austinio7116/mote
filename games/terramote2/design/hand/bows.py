"""The bows as they are held at arm's length. No string here: the game draws it (straight, or bent to the near hand) between the two tips.
level: grip (12,10), tips (8,2) and (8,18). aimed 45 degrees up: grip (12,7), tips (4,4) and (15,15).
FAR/NEAR: the two arms for each aim, 'v u tones' in the explorer's 12x16 frame (u to the right, v down, may lie outside it).
FAR lies behind the body and holds the grip; NEAR lies in front and holds the string.  i T t = shirt light, middle, dark; S s = skin."""
from pix import *
B={}
def b(k,p,l,a): B[k]=(draw(p,l,20,20),draw(p,a,20,26))
b('WOOD BOW','k=3c1c14 d=784424 l=d09450 h=f8d898 r=b83030 R=641c28','''
2 8 hl
3 9 hl
4 10 ld
5 11 ld
6 11 ld
7 12 rr
8 12 RR
9 12 rr
10 12 RR
11 12 rr
12 12 RR
13 12 rr
14 11 ld
15 11 ld
16 10 ld
17 9 ld
18 8 ld
''','''
4 4 h
3 5 hhlll
4 8 ddll
5 10 drr
6 11 Rrr
mir hl ld rR RR dd
''')
b('JEWELLED BOW','k=402008 d=885010 v=d09420 l=f8cc40 w=fff8cc y=ffc040 Y=9c5418 b=2888f0 B=1040a0 c=a0e8ff','''
2 8 wl
3 9 lv
4 10 lv
5 11 lvd
5 14 w
6 11 lvvl
7 12 lvd
13 12 vvd
14 11 lvdd
15 11 vd
15 14 d
16 10 vd
17 9 vd
18 8 ld
layer
8 12 yyyyY
9 12 ycccbY
10 12 ycbbbY
11 12 ybbBBY
12 12 YYYYY
''','''
4 4 w
3 5 wlllv
4 8 dvll
5 10 dvl
mir wl lv vd dd
layer
3 12 yyyyY
4 12 ycccY
5 12 ycbbY
6 12 ybbBY
7 12 YYYYY
''')
b('MOLTEN FURY','k=1c0c14 s=584048 S=34202c t=9c8084 r=b82018 R=e84818 o=ff8c20 y=ffd040 w=fff8c0','''
2 8 yo
3 9 ts
4 10 tsS
5 11 osS
6 11 ysS
7 12 osS
8 12 wyoR
9 12 wwyoR
10 12 wwyyoR
11 12 wyyoR
12 12 yoRr
13 12 osS
14 11 ysS
15 11 osS
16 10 sS
17 9 sS
18 8 oR
''','''
4 4 y
3 5 ttsos
4 8 Ssso
5 10 Sys
mir ts sS oR yo SS
layer
1 17 R
2 15 oRR
3 14 yyoR
4 13 wyyo
5 12 wwwyo
6 12 wwyo
7 12 wyo
''')
b('OSSUARY BOW','k=2c2820 d=6c6450 m=a89c7c l=d8d0ac w=fffcec r=f02838','''
2 8 ww
3 9 lm
4 10 wlm
5 11 lm
13 12 lm
14 11 wlm
15 11 lm
16 10 wm
17 9 lm
18 8 ww
layer
6 12 wwwll
7 12 wwllllm
8 12 wkkwkkm
9 12 lkrlkrm
10 12 lllkllm
11 13 lllllm
12 13 kwkwk
''','''
4 4 w
3 5 wlllm
4 8 dmlw
5 10 dml
mir wl lm md dd
layer
1 13 wwll
2 12 wwllllm
3 12 wkkwkkm
4 12 lkrlkrm
5 12 lllkllm
6 13 lllllm
7 13 kwkwk
''')
STRING={'WOOD BOW':'f4ecd8','JEWELLED BOW':'f4ecd8','MOLTEN FURY':'ff9828','OSSUARY BOW':'d898a0'}
# aim:      down,  45 down, level, 45 up, up
GRIP=[(11,13),(14,12),(15,7),(14,2),(11,-3)]
FAR=['''
8 8 TT
9 9 TTt
10 10 Tt
11 10 Tt
12 10 SS
13 10 SS
''','''
8 8 TTt
9 9 TTt
10 10 TTt
11 12 SS
12 13 SS
''','''
7 8 TTTTTT
8 8 tttttt
7 14 SS
8 14 ss
''','''
6 8 TTt
5 9 TTt
4 10 TTt
3 12 SS
2 13 SS
''','''
6 8 TTt
5 9 TTt
4 10 Tt
3 10 Tt
2 10 Tt
1 10 Tt
0 10 Tt
-1 10 Tt
-2 10 SS
-3 10 SS
''']
NEAR=['''
7 4 iiTTTTSS
8 4 tttt
''','''
7 3 iiT
8 4 iiTTTTSS
9 5 tttt
''','''
6 3 ii
7 2 iiTTTTSS
8 3 tttt
''','''
9 3 tTt
8 3 iiTTt
7 5 iiTTt
6 8 TTSS
''','''
8 4 iiTTt
7 6 iiTTt
6 9 iTt
5 10 TTt
4 10 TSS
3 11 SS
''']
