"""The small pictures (16x16) of the weapons, part 3."""
from pix import *
I={}
def i(name,pal,rows,extra=''): I[name]=draw(pal+' '+extra,rows,16,16)
i('CRYSTALBANE PICK','k=1c1048 d=383898 m=4c88c8 l=80dce0 w=f4ffff p=ff4890 P=a81c60 h=ffd0e0 v=8878d0 V=5040a0 q=281c60','''
0 6 ww
1 3 wwlllm
2 1 wwllllmm
3 0 wwllmmmdd
4 3 mmdd
5 5 d
mir wl lm md dV
layer
0 13 wl
1 13 lm
6>13 8 -1 vV
9 5 wl
14 0 ml
15 0 mm
layer
2 9 hhp
3 9 hppP
4 9 pppP
5 9 pPP
''')
i('WAR CLEAVER','k=20242c d=484c58 m=787c88 l=b8c0cc w=f4f8fc b=5c3818 n=986030 y=cc9450 r=c83030 e=ff3c30 E=a01420 h=ffe0d0','''
0 11 ls
1 10 ls
2 9 rn
3 8 yb
4 7 yb
5 6 yb
6 5 yb
7 4 yb
8 3 yb
9 2 yb
10 1 rn
11 0 ls
layer
3 10 dm
4 9 dmmm
5 8 dmmmmmlw
6 7 dmmeeemlw
7 6 dmmeehermw
8 6 mmmeeeErlw
9 6 mmllEEEllw
10 6 mllllllw
11 7 llllww
12 7 llww
13 8 ww
''','s=787c88')
i('WORN LONGSWORD','k=20201c d=4c4c48 s=78786c l=b4b4a0 w=f0f0dc r=b05c34 R=6c3424 n=3c3024 b=74604c','''
0 13 ww
1 11 wlls
2 10 wlls
3 9 wlls
4 8 wlrsd
5 7 wlls
6 6 wlls
7 6 lrsd
8 7 sd
layer
5 2 wl
6 2 wls
7 3 lls
8 4 lsd
9 5 rsd
10 6 ssd
11 7 sd
12 8 d
layer
10 4 bR
11 3 bn
12 2 bR
13 1 bn
14 0 ls
15 0 sd
''')
i('EMBERBRAND','k=301418 d=74605c s=a89890 l=dcd4cc w=ffffff o=ff8420 y=ffd048 r=e83020 R=901c1c g=e8a838 G=8c4c18 h=ffeca0 n=5c2820','''
0 14 w
1 12 wll
2 10 wwlls
3 9 wllsr
4 8 wlysR
5 7 wlyos
6 6 wyyor
7 6 yoors
8 7 orr
layer
4 3 h
5 2 hg
6 2 hg
7 3 hgg
8 3 hgg
9 4 hrG
10 5 rGg
11 5 gGG
12 5 gG
13 5 gG
14 5 G
layer
11 3 oR
12 2 yr
13 1 oR
14 0 hg
15 0 gG
''')
i('MOLTEN EDGE','k=280c14 r=781020 R=b81c1c o=f04820 y=ff8c30 w=ffe078 s=6c4040 S=40242c t=a87868','''
0 14 wo
1 12 wyo
2 11 wyoR
3 10 wyoR
4 10 yyyo
5 8 wyyoo
6 7 wyyoR
7 8 yyyo
8 6 wyyoR
9 5 wyoR
10 6 yoR
layer
6 4 y
7 4 oo
8 3 so
9 0 s.sss
10 1 sssso
11 1 .tsSoo
12 2 sS.SRo
13 1 oR..S
14 0 tS
15 0 SS
''','s=8c5850 S=5c3438')
i('FROSTBITE BLADE','k=0c1450 d=1838a0 D=2860d8 l=80c8f0 c=c0f0ff w=ffffff p=c068e8 P=702898 q=f0b0ff r=f07060 R=902840 n=20304c','''
0 14 w
1 12 wc
1 14 D
2 10 wclD
3 9 wclDd
4 8 wclDd
5 7 wclDd
6 6 wclDd
7 5 wclDd
8 5 clDd
9 6 lDd
layer
4 7 w
11 8 l
layer
2 3 q
3 3 qp
4 3 qp
5 3 pp
6 0 qq.pp
7 0 qppppp
8 2 pppp
mir qp pP
layer
8 4 rr
9 4 rrR
10 4 RR
11 3 cD
12 2 cD
13 1 cD
14 0 wl
15 0 lD
''')
i('COPPER WARAXE','k=30120a d=6c2810 m=b05424 l=e88c48 w=ffe4bc o=8c5c38 O=5c3820 q=341c10 y=b88454 s=c8ccd4 S=6c7080','''
0 4 wwww
1 2 wwllll
2 2 wllmmmm
3 1 wlm..mmd
4 1 wl...mddd
5 1 l....dddd
6 6 ddd
mir wl lm md dk
layer
0 13 wl
1 12 ly
2>13 12 -1 yO
14 0 sl
15 0 mm
layer
6 8 sS
7 7 sS
12 2 sS
''')
i('RADIANT SCEPTER','k=483818 d=8890a8 m=b8c0d0 l=e0e8f0 w=ffffff y=ffd848 h=fff8c0 o=d08818 n=d8a038 b=986018 q=503008','''
0 8 yyyyy
1 7 yy...oo
2 6 yy..w..oo
3 6 y...w...o
4 6 y.wwwww.o
5 6 y...w...o
6 6 yo..w..oo
7 7 yo...oo
8 8 oooooh
layer
3 1 www
4 0 wwllll
5 1 wwlll
6 2 wwlll
7 4 wlll
mir wl lm
layer
8 7 on
9 6 nb
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''')
i('FLAMEWAND','k=1c1818 d=383438 m=686468 l=a8a4a8 w=e8e8f0 r=c82808 o=ff7010 y=ffc428 h=fffcd0 n=585058 b=3c383c q=201c20','''
0 9 o
1 8 oyo
2 8 oyyo
3 6 ooyhyoo
4 5 oyyhhyyor
5 5 oyhwwhyor
6 5 oyhwhhyor
7 5 royhhyoor
8 6 rooyoor
4 14 l
5 14 m
6 13 lm
7 13 md
3 3 l
4 3 lm
5 3 lm
6 3 lmd
7 4 mmd
8 4 mmd
9 5 mmmmmmmd
10 6 mmmddd
11 4 mdd
12 3 oy
13 2 lb
14 1 lb
15 0 md
''')
i('INFERNO STAFF','k=280808 d=701010 m=b82018 l=e84828 w=ffe8c0 o=ff7810 y=ffd030 h=fffce0 c=e8c890 C=987048 n=a04828 b=682818 q=381010','''
0 4 cc
1 5 ccC
2 6 cCll
2 2 cc
3 3 ccClll
4 5 lllllll
5 5 lkkllllmm
6 5 mmkkmmmmmm
7 5 mmmmmmwkwk
8 5 mmmkkkooyyo
9 5 mmkkyyhhhyo
10 5 mmkkkkooyyo
11 5 mmmmwkwmm
12 4 dmmmmmmmd
13 3 oyddddd
14 1 onb
15 0 yb
''')
i('PRISM SCEPTER','k=103830 d=387888 m=68b8b8 l=a8f0e8 w=ffffff c=d8fff8 r=ff4050 o=ff9830 y=fff050 g=50e860 u=40a0ff v=a058f8 n=a09848 b=686828 q=343818','''
0 9 w
1 8 wwm
2 8 wlm
3 7 wwlmrrrrr
4 7 wllmooooo
5 6 wwllmmyyyy
6 0 wwwwwwlllmgggg
7 0 wwwwwwlllmmuuu
8 5 wllllllmmvv
9 5 lllllllmmdv
10 4 ddddddddddd
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''')
i('AMETHYST ROD','k=180c28 d=502090 m=8c48d0 l=c890f8 w=fcecff s=787088 S=484058 n=8060b0 b=503878 q=281c40 o=ffa030','''
0 9 w
1 8 wlm
2 8 wlm
2 4 ww
3 4 wllwlm.ww
4 4 wlmwlmwlm
5 5 lmwlmllm
6 5 lmwlmlmm
7 6 llmlmm
8 5 sslmmmss
9 5 sSSSSSS
10 5 nS.S
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''')
i('SLIME BLUDGEON','k=0c3818 d=187030 m=30b03c l=70e850 w=ecffc0 c=f4ecd0 C=a8b078 n=88a040 b=506828 q=2c3c18','''
0 6 wwwwww
1 5 wlllllmm
2 4 wlllllllmm
3 4 llkkllkkmm
4 4 llkkkkkkmd
5 4 llllkkmmmd
6 4 lmmmmmmmmd
7 5 mkcckckcmd
8 5 mkkkkkkkmd
9 6 mmcmmcmd
10 6 mdmm.mdd
11 4 nb.d..md
12 3 nb....d
13 2 nb
14 1 nb
15 0 md
''')
i('HIVE BLASTER','k=2c1808 d=5c3810 Y=b87818 y=f8b820 h=fff088 w=ffffff c=d8e8e8 C=98b0b8 s=d8d8d0 S=908878 D=504838 r=d83018 n=b07030 b=784418 q=402008','''
0 3 ww
0 11 ww
1 2 wccw
1 9 wccw
2 3 wCcw
2 8 wcCw
3 5 wCcwCw
4 0 k.k
5 1 kkkyyqqyyqh
6 0 kkkyyyqqyyqh
7 0 krrkyyqqyyqqSSnn
8 0 krrkyyqqyyqqssnn
9 0 kkkkYYqqYYqqSSnb
10 1 kkYYYqqYYq
11 2 nbYYqqYY
12 2 nb..YYYY
13 1 nbb...bb
14 1 bb
''','k=4c2c10')
i('EMBERFLAME STAFF','k=1c100c s=a89080 S=605048 r=c03010 o=ff7818 y=ffc838 h=fffcd0 n=c08038 b=885020 q=482810 l=c89048 m=885020 d=482810','''
0 5 lllllll
1 4 lmmmmmmm
2 4 lm.....m
3 4 lm.....s
4 4 lm....sSS
5 4 lm...sooSS
6 4 lm...oyyoS
7 4 lm..oyhhyoS
8 4 lm..oyhhyoS
9 4 lm..royyorS
10 4 lm...rooS
11 4 mm....SS
12 3 nb
13 2 nb
14 1 nb
15 0 nb
3 14 o
4 9 o
''')
i('NIGHTSHADE WAND','k=0c0818 d=382070 m=6038a8 l=a080f0 w=ecdcff y=ffd830 h=fffcc0 Y=c08010 g=58a040 G=285828 v=201838 n=587048 b=385030 q=182818','''
0 8 w
1 7 wl
1 13 w
2 3 ww.wlm
2 12 wl
3 4 wllllmmlm
4 5 lllyymmm
5 5 llyhyYmm
6 6 mlyyYmd
7 5 lmmYYmmd
8 5 lm..m.mmd
9 4 lm..m...d
layer
8 1 gg
9 2 gG
10 4 GG
10 7 gG
11 4 GG
12 3 gG
13 2 gG
14 1 gG
15 0 gG
layer
10 11 vv
11 10 vwvv
12 10 vvvv
13 11 vv
10 9 g
''','v=302050')
i('IRON MORNINGSTAR','k=14101c d=34283c m=5c4c6c l=9484a8 w=dcd0ec c=48c8e8 C=206c98 h=e8ffff S=483c58 n=6c5088 b=443058 q=241830','''
0 9 cc
2 4 cc
2 13 cc
5 2 cc
6 14 cC
10 12 CC
layer
1 7 mlmmm
2 6 mllmmmd
3 5 mllmmmmmd
4 5 mlmkkkmmd
5 5 mmkhcckmd
6 5 mmkccCkmd
7 5 mmmkkkmdd
8 5 dmmmmmddd
9 6 dmmmddd
10 7 ddddd
layer
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 ln
''','d=483850')
i('NEBULA MACE','k=200838 d=5830a8 m=9068e0 l=ccb4ff w=ffffff p=ff58b0 P=b02080 h=ffc0e0 n=7c48c0 b=502c88 q=281450','''
0 9 w
1 9 l
1 4 w
2 5 ll
2 8 wlm
2 13 w
3 6 llppl
3 12 l
4 6 lppppll
5 2 wwllpphhpplmmm
6 5 lpphwhppm
7 6 pphhppPmm
8 6 lppppPm
9 5 ll.pPPmmm
10 4 l..mm...m
layer
11 9 m
12 9 m
11 3 nb
10 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''')
i('OSSUARY BOW','k=2c2820 d=6c6450 m=a89c7c l=d8d0ac w=fffcec r=f02838 R=881420 p=ffb0a8 s=c89098','''
0 2 ww
1 4 lm
2 5 lwm
3 7 ml
mirh 15 wl
layer
1>14 3 0 s
4 7 wwwll
5 6 wwwwwllm
6 6 wkkwkklm
7 6 wrkwrklm
8 6 lkkkkkmm
9 7 llkllmm
10 7 kwkwkm
''')
i('CINDER BLADE','k=1c1414 d=3c2c2c D=5c4440 l=d0c0b4 w=fff8ec r=d03828 R=7c1c20 o=ff8c30 y=ffd050 h=ff9470 n=48201c','''
0 14 w
1 11 wwwD
2 10 wDDDl
3 9 wDDDl
4 8 wDDDl
5 7 wDDoD
6 6 wDDoD
7 6 lDoD
8 7 oD
layer
4 2 r
5 1 rr
6 1 rr
7 2 rr
8 2 rrr
9 3 rrR
10 4 rRR
11 6 RRR
12 7 RRRrr
13 9 RR
layer
8 4 ooo
9 4 oyy
10 4 ooo
11 3 nR
12 2 oR
13 1 nR
14 0 yo
15 0 or
''')
i('CRIMSON EDGE','k=480c24 d=a01c3c l=f06080 w=ffe0e0 m=d03858 g=e0b058 G=7c5030 h=fff4b8 b=903038 n=401020 q=382018','''
0 14 p
1 12 plr
2 11 plm
3 10 plmr
4 9 plmr
5 8 plmr
6 7 plmr
7 6 plmr
8 5 plmr
9 5 lmr
layer
5 2 h
6 2 hg
7 2 gg
8 3 gg
9 3 ggG
10 4 gGG
11 5 GGG
12 6 GGGGg
layer
11 3 bn
12 2 bn
13 1 bn
14 0 hg
15 0 gG
''','p=ffc0c8 l=f06080 m=d03858 r=882038')
i('FROST HATCHET','k=102848 d=1c5088 m=3c90cc l=90d8f8 w=f4ffff y=e8d880 Y=988040 q=484020 b=284868','''
0 12 yY
1 11 yd
2 10 yY
3 9 yd
4 8 yY
5 7 yd
6 6 yY
7 5 yd
8 4 yY
9 3 yd
10 2 yY
11 1 yd
12 0 md
layer
0 7 w
1 7 lw
2 7 ml
3 7 m
2 13 lw
3 12 mmlw
4 10 dmmmlw
5 9 dddmmlw
6 8 dddmmmlw
7 7 dddmmmmlw
8 7 ddmmmmllw
9 7 lmmmlllw
10 7 lwlmlwlw
11 7 w.lw.w.w
12 9 l
13 9 w
''')
i('GLACIER LANCE','k=1c2840 d=48607c m=7c98b0 l=b8d0dc w=ffffff c=48a0ff C=1850c0 h=c8f0ff g=a0c868 G=587838 n=6c7488 b=484c60 q=282838','''
0 14 w
1 13 w
2 12 wl
3 11 wl
4 10 gl
5 9 wl
6 4 wwwwl
7 3 wllllm
8 3 wlcccmd
9 3 wlchcCmd
10 3 llcccCd
11 3 lmmCCmd
12 3 mmmmmd
13 2 mddd
14 1 gm
15 0 md
''')
i('SUNFIRE SCEPTER','k=381008 d=8c2c10 m=d05820 l=f89040 w=ffdca0 o=ff8010 y=ffd030 h=fffff0 r=d83010','''
0 6 wlllll
1 5 wlmmmmmm
2 4 wlm....mmm
3 3 wlm..oo..mmd
4 3 lm..oyyo..md
5 3 lm.oyhhyo.md
6 3 lm.yhhhhy.md
7 3 lm.yhhhhy.md
8 3 lm.oyhhyo.md
9 3 lm..oyyo..md
10 3 lmm..oo..mmd
11 4 lmm....mmd
12 3 lmd..mmmd
13 2 oyd
14 1 lmd
15 0 mm
''')
i('VORTEX WAND','k=180828 d=581888 m=9838d0 l=d880ff w=ffe8ff h=80ffff H=30a0c0 p=ff80f0 n=b050e0 q=581888','''
0 6 wlllll
1 5 wllllllmm
2 4 wll....lmmm
3 4 wl......mmm
4 4 ll..lll..mm
5 4 ll.llllm.mm
6 4 ll.lhhmm.mm
7 4 ll.lhhm..mm
8 4 ll.mm...mmd
9 4 lll.mmmmmd
10 4 lll..mmmd
11 4 ll
12 3 lm
13 2 wm
14 1 lm
15 0 lm
''')
i('TIDECALLER WAND','k=082040 d=1040a0 m=2080d8 l=60c8f8 w=ffffff c=40a8f0 C=1860c0 n=f0b840 b=b07820 q=603c10','''
0 7 llwwwww
1 5 llllwwwwww
2 4 wllcc..wwww
3 4 wlcCC....ww
4 3 wllcC
5 3 wllcC......w
6 3 wllcC
7 3 wllccC......w
8 3 lllccCC
9 4 llcccCCC...l
10 4 lllccccCCCcc
11 5 lllccccccC
12 4 nnbCCCCC
13 3 nb
14 2 nb
15 1 cC
''')
i('FROST SKULL MACE','k=081838 d=2050a0 m=4c90dc l=98d4ff w=f4ffff c=60ffff n=5080c0 b=305490 q=182c58','''
0 8 w.w.w
1 4 w.wwwwwwl
2 4 lwwwllllm.w
3 4 lwllllllmm
4 5 lkkllkkmm
5 5 lkckkckkm
6 5 lkkllkkmm
7 5 llllkllmm
8 6 lllllmm
9 7 kwkwkd
10 6 nwkwkw
11 5 nb
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''')
i('GILDED BLUDGEON','k=382008 d=8c5010 m=cc8818 l=f8c838 w=fff8c0 h=fffff0 r=e02840 R=801028 n=c08828 b=885818 q=483008','''
2 3 wll
3 2 wlllll
4 3 llkklmm
5 3 llkkmmm
6 4 lllmmm
7 4 lllmm
8 5 lmm
mir wl lm md kq
layer
0 14 w
1 13 wl
2 12 wl
3 11 lm
4 10 wl
5 9 rr
6 8 hrR
7 7 rrR
8 6 rrR
9 5 lm
10 4 lm
11 4 nb
12 3 nb
13 2 nb
14 1 nb
15 0 lm
''')
