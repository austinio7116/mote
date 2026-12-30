"""The trader: a woman in a teal hood with a copper braid and all her goods on her back. Figure 16x16 (stand, blink, 4 steps),
portrait 32x32 (look, blink, talk), and the three things only she sells. Every pixel by hand."""
from pix import *
P=('t=0c4048 T=147078 u=20a098 U=70e0c8 s=b06848 S=e0a078 l=f8ccA0 k=241828 w=fff8e8 r=b04820 R=e87830 q=702818 '
   'y=ffd050 Y=c08028 b=4c2c1c B=885030 h=c08850 m=c03848 M=f07060 n=701838 c=e8d8b0 C=b89c70 d=786048 i=e86858 ').replace('A','a')
PACK='''
2 1 nmM
3 0 nmMMm
4 0 nnmmm
5 0 BhhhB
6 0 bBhBB
7 0 bYhyB
8 0 bBhBB
9 0 bBBBB
10 1 bbbb
'''
BODY='''
0 6 uuuu
1 5 uUUuuT
2 4 uUuuuuTT
3 4 uuTSllSs
4 4 uTRlwkSk
5 4 uTRSllSS
6 4 tTRrSiS
7 4 TuRrssS
8 5 uRruUcT
9 4 uTRruUcTt
10 4 uTrRucCTt
11 4 TurrccCdT
12 5 TyYccCdt
13 5 YYcCCddY
'''
LANT='''
layer
8 13 Y
9 13 y
10 13 w
'''
FEET=['14 6 bB..bB\n15 6 bBB.bBB','14 5 bB...bB\n15 4 bB....bBB','14 6 bBbB\n15 6 bBBB','14 6 bB..bB\n15 5 bBB.bB','14 7 bBbB\n15 7 bBBB']
def fig(n,feet,dy=0,blink=0,arm=0):
    a=draw(P,PACK+'layer\n'+BODY+(('4 8 S.S\n4 9 s\n4 10 S\n4 11 s') if blink else ''),16,16)
    o=Image.new('RGBA',(16,16),(0,0,0,0)); f=draw(P,FEET[feet],16,16); o.paste(f,(0,0),f); o.paste(a,(0,dy),a)
    for k in range(2):                                   # the near hand at the strap, swinging with the step
        o.putpixel((10+arm,9+dy+k),pal(P)['l' if k==0 else 'S']+(255,))
    return o
FIG=[fig(0,0),fig(1,0,blink=1),fig(2,1,arm=1),fig(3,2,dy=-0,arm=0),fig(4,3,arm=-1),fig(5,4,arm=0)]
# ---- portrait
HEAD='''
0 11 UUUUUUU
1 9 UUUuuuuuuu
2 7 UUUuuuuuuuuuu
3 6 UUuuuuuuuuuuuuT
4 5 UUuuuuuuuuuuuuuuT
5 4 UUuuuuuuTTTTTTuuuT
6 4 UuuuuuTTttttttTTuuT
7 3 UUuuuuTtRRRRRRrtTuuT
8 3 UuuuuTtRRRRRRRRrrtTuT
9 3 UuuuuTtRRrrRRRllSrtTuT
10 3 UuuuTtRRrllllllllSrtTuT
11 2 UUuuuTtRrlllllllllSrtTuT
12 2 UuuuuTtRllllllllllSrtTuT
13 2 UuuuuTtRllllllllllSstTuT
14 2 UuuuuTtrllllllllllSstTuT
15 2 UuuuuTtrllllllllllSstTuT
16 2 UuuuuTtrllllllllllSstTT
17 2 UuuuuTtrSllllllllSsstTT
18 2 UuuuuuTtrSllllllllSstTT
19 2 TuuuuuTtrSSlllllSSsttT
20 2 TuuuuuuTtsSSllllSSstT
21 3 TuuuuuuTtssSSSSSsstTT
22 3 TTuuuuuuTTtssssstTTuu
23 2 uuTTuuuuuuTTttttTTuuuu
24 1 uUUuuTTuuuuuuuTTTuuuuuT
25 0 uUUuuuuuTTTuuuTuuuuuuuuT
26 0 UUuuuuuuuuTYYyTuuuuuuuuuT
27 0 UuuuuuuuuuTYyYTuuuuuuuuuTT
28 0 uuuuuuuuuuTTYTTuuuuuuuuuTT
29 0 uuuuuuuuuuuTTTuuuuuuuuuuTTt
30 0 uuuuuuuuuuuuTuuuuuuuuuuTTTt
31 0 TuuuuuuuuuuuTuuuuuuuuuuTTTt
layer
12 11 rrr
11 13 r
12 17 rrr
13 11 kkk
14 10 kwkkw
15 11 wkkw
13 17 kkkk
14 17 wkkw
15 17 wkkw
14 14 l
15 14 S
16 15 lS
17 14 Sls
18 14 ssS
17 10 ii
18 10 iS
17 19 ii
layer
22 20 RR
23 19 RRRr
24 19 rRRq
25 20 RRrq
26 19 RRrq
27 19 rRRq
28 20 RRrq
29 19 RRrq
30 19 rRRq
31 20 yyY
'''
BACK='''
6 25 nmmmMM
7 24 nmmMMMMm
8 24 nmMMnnMm
9 24 nmMnmmnm
10 24 nmMnmMnm
11 24 nmmMnnmm
12 25 nmmmmmn
13 25 bBBBBBb
14 25 BhhhhBb
15 25 BhYYhBb
16 25 BhyYhBb
17 25 BhhhhBb
18 25 BhhhBBb
19 24 bBhhhBBb
20 24 bBBBBBBb
21 24 bbbbbbbb
22 24 BhhhhBBb
23 25 hhhhBBb
24 25 hhhBBBb
25 26 hhBBBb
26 26 hhBBBb
27 26 hBBBBb
28 27 BBBBb
29 27 BBBbb
30 28 BBbb
31 28 Bbbb
'''
MOUTH='19 14 rrrr\n18 18 r\n18 13 r\n20 14 ssss'
TALK='19 14 kkkk\n18 18 r\n18 13 r\n20 14 kiik\n21 15 ss'
LID='14 10 lssss\n15 10 lrrrl\n13 11 SSS\n13 17 SSSS\n14 17 ssss\n15 17 rrrr\n16 11 l'
def face(x): return draw(P,BACK+'layer\n'+HEAD+'layer\n'+x,32,32)
FACE=[face(MOUTH),face(MOUTH+'\n'+LID),face(TALK)]
# ---- the three things only she sells
IP='1=74440c 2=ac7414 3=e0a824 4=fcd850 5=fffcd0 b=4c2c1c B=885030 h=c08850 k=241828 c=e8d8b0 C=b89c70 d=886840 w=fff8e8 r=c83838 g=2c8040 G=60c060 e=b0f090 t=0c4048 T=20a098 U=70e0c8 o=e87830 '
BELL=draw(IP,'''
0 6 rrr
1 5 r...r
2 6 rrr
3 6 345
4 5 45432
5 4 4544332
6 4 4543332
7 4 4543332
8 4 4543332
9 3 454433321
10 3 454433321
11 2 45443333221
12 1 5555444333221
13 1 2222222222111
14 6 kBh
15 7 k
''',16,16)
CHART=draw(IP,'''
1 1 cccc
2 0 cddCcc....ccc
3 0 cCcwwccccccwCcc
4 1 Ccwwwwwwwwwwwcc
5 1 CwkkkwwwwwwwwwC
6 1 CwwwkkwwwwrwrwC
7 1 CwwwwkkkwwwrwwC
8 1 CwggwwwkwwrwrwC
9 1 CwgGgwwkkkkwwwC
10 1 CwwggwwwwkkwwwC
11 1 CwwwwwwwwwwwwwC
12 1 cCwwwwwwwwwcCcc
13 1 cccCCCCCCCCcddc
14 2 cc.........ccc
''',16,16)
TEA=draw(IP,'''
0 6 w
1 5 w...w
2 6 w...w
3 7 w.w
4 5 w...w
6 2 eeeeeeeee
7 1 UgGGGGGGGgT
8 1 UUgggggggTTTTT
9 1 UTTTTTTTTTt..Tt
10 1 UTTTwwTTTTt..Tt
11 1 UTTTTwwTTTtTTTt
12 2 UTTwwTTTTtttt
13 2 UTTTTTTTtt
14 3 TTTTTTtt
15 4 tttttt
''',16,16)
