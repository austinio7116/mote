"""The small pictures (16x16) of the weapons, part 4."""
from pix import *
I={}
def i(name,pal,rows,extra=''): I[name]=draw(pal+' '+extra,rows,16,16)
i('SHADOW LANCE','k=0c0820 d=382068 m=6844b8 l=a47cf0 w=f0e0ff p=ff60e8 P=a02890 n=7868a8 b=443870 q=201838','''
0 14 w
1 12 wlm
2 11 wlpm
3 10 wlpmd
4 10 lmmd
5 9 lmdd
6 8 PpP
7 7 nbPp
8 6 nb.Pp
9 5 nb..Pp
10 4 nb..P
11 3 nb
12 2 nb
13 1 nb
14 0 nb
15 0 b
''')
i('VOID MAUL','k=10041c d=3c1470 m=7434c0 l=b878ff w=f4e0ff p=ff50c8 P=901c80 h=ffffff n=8c5cb0 b=583478 q=2c1840','''
0 5 www
1 3 wwllml
2 2 wwllmmm
3 1 wwllmmm
4 1 wllmmm
5 1 wlmmm
6 1 wlm
7 2 l
mir wl lm md
layer
0 13 wl
1 12 lm
2 11 lm
3 6 pp.p
4 7 ppppp
5 6 pkkkkkP
6 6 pkkhkkP
7 6 pkhhhkP
8 6 pkkhkkP
9 6 PkkkkkP
10 7 PPPPP
layer
10 5 pn
11 4 nb
12 3 pP
13 2 nb
14 1 nb
15 0 lm
''','n=8c5cb0 b=684488')
i('TEMPEST COIL','k=1c3070 d=284890 m=4c80d0 l=90c8f8 w=f4ffff h=fff880 H=e8b830 n=a08060 b=584030 q=242c50','''
1>14 14 -1 nb
15 0 b
layer
3 10 w
3 11 w
4 11 l
4 12 l
5 8 w
5 9 w
5 12 m
5 13 m
6 5 w
6 6 w
6 9 l
6 10 l
7 6 w
7 7 w
7 10 m
7 11 m
8 3 w
8 4 w
8 7 l
8 8 l
8 11 d
8 12 k
9 4 w
9 5 w
9 8 m
9 9 m
10 5 l
10 6 l
10 9 d
10 10 k
11 6 m
11 7 m
12 7 m
12 8 m
13 8 d
13 9 k
layer
0 15 h
0 12 h
1 13 hhh
2 14 H
4 14 h
5 15 H
1 8 h
2 7 H
9 13 H
''')
i('SCATTERGUN','k=1c1410 d=6c4818 m=a87c30 l=e0b858 w=fff4c0 s=c8ccd0 S=80848c D=44484c n=c07840 b=844820 q=482410','''
2 5 ss
3 5 ssS
4 6 sS.....wlk
5 4 SSSswlswlllk
6 2 nnnnllslllllk
7 1 nnnnbmmsmmmllk
8 0 nnnnbbmmsmmmmlk
9 0 nnbbbbbbsdmmmdk
10 0 nbbb.Sqqqddddk
11 0 nbb..S.S...ddk
12 0 nb...SS.....dk
13 0 bb
''')
i('ARCANE BLASTER','k=140828 d=40207c m=7440c0 l=b080f0 w=f4e4ff c=60d0ff C=2068c0 h=f0ffff r=ff4848 R=981828','''
2 5 w..w
3 5 lw.lw
4 2 wwwwwwwww.w
5 1 wlkkkkkkkl.wrr
6 0 wl.kchccckl.wrrr
7 0 l..kccCCCkm.lrrR
8 0 lm.kkkkkkkm.lrRR
9 0 .mmmmmmmmmm.mRR
10 2 dmmdddrRd.m
11 2 mmd..drrR
12 2 mmd...rrR
13 1 mmd....R
14 1 mdd
''')
i('CINDER HATCHET','k=30080c d=801008 m=d02810 o=ff6c10 y=ffb820 w=fff8b0 b=7c3018 n=b85020 q=481408 l=e88038','''
0 11 yo
1 10 oR
2 9 nb
3 8 nb
4 7 nb
5 6 nb
6 5 nb
7 4 nb
8 3 nb
9 2 nb
10 1 nb
11 0 ln
layer
0 7 o
1 6 oo
2 6 oom
3 7 m
3 10 dd...y
4 9 ddmm.oy
5 8 ddmmmooy
6 7 ddmmmoooy
7 6 ddmmmoooyw
8 6 dmmmoooyy
9 5 ddmmooyyoyw
10 6 mmooyw.oy
11 6 mooyy...w
12 6 ooy.oy
13 5 oyw..w
14 6 yw
''','R=d02810')
i('MOLTEN PICKAXE','k=1c1414 d=3c3434 m=686060 l=a09890 w=dcd4c4 r=b82008 o=ff6810 y=ffc028 h=fff8c0 n=8c4428 b=582818 q=2c1410','''
0 5 wwll
1 3 wwlolmm
2 2 wllyomm
3 1 wlmmhomm
4 1 lmmmmom
5 1 lmd
6 2 dd
2 9 mm
3 9 mm
layer
1 11 lm
3 11 oy
4 11 oyh
5 11 royh
6 12 oyh
7 12 oyhh
8 12 oyhh
9 12 oyh
10 12 oyh
11 11 oyh
12 11 oy
13 10 oy
11 9 o
14 10 y
layer
4 9 nn
5>13 9 -1 nb
14 0 lm
15 0 md
''')
i('INFERNO WARAXE','k=1c1418 d=382c34 m=60505c l=8c7c80 r=a82010 o=f86010 y=ffb428 w=fff4b0 b=74302c n=a85038 q=401c20','''
0 5 w..w
1 3 wyoyyo
2 2 yyorrmm
3 1 yyorrmmm
4 1 yorrmmdd
5 0 wyormmddd
6 1 yormmddd
7 1 orr.mdd
8 1 y
mir
layer
0 13 yo
1 12 yo
2 11 on
3>13 11 -1 nb
14 0 oo
15 0 or
''','d=504450 m=706068 r=c03010')
i('GLACIER WARAXE','k=2c2440 d=585078 m=9890b8 l=d0c8ec w=ffffff p=ff70e8 P=b83cb0 n=e0a0b0 b=a06078 q=583048 g=88d850 G=386830 h=e8ffb8','''
0 4 wwww
1 2 wwllll
2 2 wlhglmm
3 1 wlhgGlmm
4 1 wlgGGlmmd
5 1 wllGllmmdd
6 1 wllllmmdd
7 2 lll..ddd
mir wl lm md
layer
0 13 wl
1 12 lm
2 11 lm
9>13 6 -1 nb
14 0 lm
15 0 mm
layer
4 9 ppp
5 8 hppP
6 8 ppPP
7 7 pPP
8 7 PP
''')
i('VERDANT EDGE','k=0c3020 d=145c30 D=209040 g=58c850 l=c0f8c0 w=ffffff y=f0c848 Y=94661c h=fff0a0 r=e84830 n=2c5028 b=88a848','''
0 14 w
1 12 wlg
2 10 wwlgD
3 9 wllgdD
4 8 wllgdDd
5 7 wllgdDd
6 6 wllgdDd
7 6 wlgdDd
8 6 lgdDd
9 7 dD
layer
4 2 hy
5 2 hyy
6 2 hyyy
7 3 yyyy
8 4 yyy
9 5 yY
10 7 YY
11 7 YYYy
12 8 YYYY
13 10 Yy
layer
9 5 rr
10 5 rr
11 3 bn
12 2 bn
13 1 bn
14 0 hyY
15 0 yY
''')
i('SUNBURST SCEPTER','k=402008 d=905010 m=c88020 l=f0c050 w=fffff0 h=fffcc8 y=ffd838 o=f09018 n=b8b0b0 b=787078 q=403c48','''
0 9 y
1 4 yy
1 9 y
2 5 yy
1 13 yo
2 12 yo
3 7 yhyyo
4 6 hhhyyyo
5 6 hhhyyyo
6 2 yyy
6 6 yhyyyoo
7 6 yyyyyoo
8 7 yyyoo
6 14 oo
9 12 oo
10 13 oo
10 9 o
11 9 o
layer
9 6 nb
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 lm
15 0 lm
''')
i('FROSTPIERCER','k=142850 d=3058a0 m=6898d8 l=a0d0ff w=ffffff r=f04058 R=981830 h=ffc0c0 n=a86038 b=703c20 q=3c1c10','''
0 14 w
1 12 wl
2 11 wlm
3 10 wllm
4 9 wllm
5 7 wwllm
6 5 wwlllmd
7 4 wl.rllmd
8 3 w.rrRmmd
9 6 rRd.m
10 4 nbR.dm
11 4 nb..m
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''')
i('EMERALD LANCE','k=0c3820 d=107048 m=20b068 l=70f0a0 w=f0fff0 c=b0ffc8 C=48d888 g=b8e048 G=58901c D=2c500c n=b09038 b=745c20 q=3c3010','''
0 13 ww
1 11 wclC
2 10 wcllC
3 9 wclCCm
4 8 wclCCm
5 8 clCCm
6 8 lCCm
7 9 mm
layer
4 5 g
5 5 gG
6 5 gGG
7 6 ggGG
8 7 gGGG
9 8 GGGDD
10 8 DD
layer
9 6 nb
10 5 nb
11 4 nb
10 3 gG
11 2 gG
12 3 nb
13 2 nb
12 5 GG
14 1 nb
15 0 gG
''')
i('CRIMSON FOCUS','k=200810 d=404458 m=80889c l=c0c8d8 w=ffffff r=e02038 R=8c0c24 h=ff98a0 n=686c80 b=44485c q=242638','''
0 10 r
1 9 hr
2 8 hrrR
3 8 hrrrR
4 7 hrrrrR
5 7 rrrrRR
6 8 rrrRR
7 9 RRR
layer
1 5 w
2 4 wl
3 3 .wl
4 2 wlll
5 4 ll
6 5 llm
7 6 mlm
8 6 mmmlm
9 8 lmmmmll
10 10 mlml
11 10 l..l
12 11 l
8 14 w
layer
10 5 nb
9 6 nm
11 4 rR
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''')
i('CINDER MORNINGSTAR','k=180c0c d=3c2824 m=64483c l=98745c w=ccac90 o=ff6810 y=ffc030 h=fffcc8 r=b82808 n=a05830 b=6c3818 q=381c0c','''
0 9 y
1 9 o
1 4 oo
2 5 l
1 13 oo
3 6 llommm
4 5 lmyommmd
5 5 lmmyhommd
6 2 yol
6 5 lmoyhyyod
7 5 mmyommymd
8 5 mooymmmdd
9 6 mmyomdd
10 7 mdodd
6 13 mo
9 13 md
10 13 oo
11 9 o
12 9 y
layer
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 nb
''','m=745848 d=503428')
i('FROSTWING CLEAVER','k=182038 d=38507c m=6c8cc0 l=b0d0f4 w=ffffff p=ff60a8 P=b02868 h=ffd0e8 n=b06038 b=783c24 q=401c14 s=8088a0','''
0 3 wwwww
1 1 wwlllll
2 1 wllmlmll
3 0 wllmlmlll
4 0 wlmllmllm
5 0 wlmlmllmm
6 0 wlmlmlmm
7 1 w.lm
mir wl lm md
layer
0 13 wl
1 12 lm
2 11 lm
layer
4 9 ppp
5 8 hppP
6 8 ppPP
7 7 pPP
8 7 PP
9 5 nb
10 4 nb
11 3 nb
12 2 nb
13 1 nb
14 0 lm
15 0 mm
''')
i('IRON MORNINGSTAR_2','k=181818 d=404044 m=74747c l=b0b0b8 w=f4f4f8 n=686870 b=44444c q=242428','''
0 9 w
1 5 w.wwwww
1 12 l
2 6 wl.l.ll
3 5 wl..l..lm
4 5 wl.lkm.lm
5 2 wwwwllkkkmmmmm
6 5 wl.lkm.lm
7 5 lm..m..mm
8 6 mm.m.mm
9 5 m.mmmmm
9 12 m
10 9 d
0 4 w
0 13 l
10 13 d
layer
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''','n=84848c b=585860 d=5c5c64')
i('GLACIAL MAUL','k=142c68 d=2c60b0 m=88b8ec l=d8ecff w=ffffff c=70e8ff C=30a8e8 n=a87040 b=704424 q=402414','''
0 9 w
1 9 ww
1 4 w
2 5 ww
2 8 lwl
1 13 l
2 12 lm
3 6 wllllm
4 5 wllllmm
5 6 lllmmm
6 2 wwwlllcCmmmdd
7 5 wllcCmmmd
8 6 lllmmmd
9 6 lmmmmd
10 5 l.lmmdd
11 9 md.d
12 9 d...d
13 9 d
layer
10 5 cC
11 4 cC
12 3 nb
13 2 nb
14 1 nb
15 0 lC
''')
i('MOONSPIKE FLAIL','k=18182c d=48486c m=8888b4 l=c4c4e4 w=ffffff h=f0ecd8 c=d0c8b0 C=989078 p=b888ff s=b0b0c4 S=585870 n=7060a0 b=484070 q=242040','''
0 9 w
1 5 w..w
1 13 l
2 6 lhhhhcl
3 5 hhhhhhcc
4 5 hhcChhcc
5 3 wwhhCChhcC
6 5 hhhhhcCc
7 5 hhcChhcCll
8 5 chhhhccC
9 6 chhccC
10 7 cCC.s
11 9 s
layer
10 5 ls
11 4 Ss
12 3 pp
13 2 lb
14 1 nb
15 0 nb
''')
