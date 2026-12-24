"""What stands and walks in each world, as letter grids: things0..3.png, cells of 16 x 16, foot on the last row. In order:
0 ladder piece, 1 thin platform, 2 spikes, 3 pot, 4 coin, 5 coin turning, 6 bomb, 7 hook of a rope, 8-11 the walker, 12-14 the one that hangs, 15 great treasure; second row: 0 1 the door (32 x 32 from there), 2 lamp, 3 shard, 4 heart, 5 rope piece, 6 the bomb's sign, 7 the rope's sign"""
import os
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); C = lambda h: tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
def put(a, cx, cy, g, p, dx=None, foot=16, flip=0):
    r = g.strip('\n').split('\n'); w = max(map(len, r)); x0 = cx * 16 + ((16 - w) // 2 if dx is None else dx); y0 = cy * 16 + foot - len(r)
    for j, q in enumerate(r):
        for i, c in enumerate(q[::-1] if flip else q):
            if c not in '. ': a[y0 + j, x0 + i] = C(p[c]) + (255,)
W = []
HATCH = '''
...WwwwwW...
.WwDDDDDDwW.
WwDkkkkkkDwW
wDkkqqqqkkDw
wkkqqbbqqkkS
WDkqbBBbqkDS
wkqqBBBbqqkw
wDkqbBGBqkDS
wkkqbBBbqkkw
WDkqqbbqqkDS
wDkkqqqqkkDS
wwDkqqqqkDwS
WwwDkqqkDwwS'''
# ---------------------------------------------------------------- the old house
W.append(dict(p=dict(k='2a1a30', s='f4e8d8', S='c0a890', w='e8b070', W='ffd8a0', d='9c5c40', D='6c3c34', r='e84858', R='ff8878', m='a01c3c', y='ffd048', Y='fff0a0', o='d08020', b='4870c8', B='88b0f0', n='2c4488', g='98a8c0', G='e8f0ff', h='5c6884', e='ffffff', q='6c4470', Q='a070a0', v='e0b0e0', l='58a868', L='98e088'),
 ladder=["....sS......", "....Ss......"] * 6, plat="""
yyYYyyYYyyYYyyYY
oyyyyyyyyyyyyyyo
.oooooooooooooo.""", spike="""
..G.....G.....G.
..G.....G.....G.
..g.....g.....g.
.Gg....Gg....Gg.
.gh....gh....gh.
.gh....gh....gh.
rRRr..rRRr..rRRr
mrrm..mrrm..mrrm""", pot="""
.eGGGGGe..
gGeeeeeGgg.
gGGGGGGg.gg
gGbGbGGg..g
gGGbGbGg.gg
.gGGGGhggg.
.ghGGghh...
..hhhhh....""", coin=("""
..RRRR..
.RrrrrR.
RrmrrmrR
RrrrrrrR
RrmrrmrR
.rrrrrm.
..mmmm..""", """
...RR...
..RrrR..
..rmmr..
..rrrr..
..rmmr..
..rrrm..
...mm..."""), bomb="""
.......Y.
......y..
..rrrS...
.rRRrrr..
.rRrrrm..
.rrrrrm..
..rrmm...
...mm....""", hook="""
.GGG.
g...G
....G
...g.
..g..
..s..""", walk=["""
....nnnnn....
..nnBBbbnnn..
.nBBbbbbbbnkk
.nBbbbnbbbnek
nbbbbbnbbbnkk
nnnnnnnnnnnk.""", ("..k..k..k....", ".k...k...k...", ".k..k...k....", "..k.k..k.k..."), 1], hang=["""
...qqqq...
..qQQQQq..
.qQvQQvQq.
.qQQQQQQq.
.qeqQQeqq.
..qrqqrq..
...qQQq...""", ("""
q.q....q.q
.q.q..q.q.""", """
.qq....qq.
q..q..q..q""", """
qq......qq
..q.qq.q..""")], big="""
..YYYYYY..
.YyyyyyyY.
YyoyyyyoyY
YyyyyyyyyY
YyyyooyyyY
YyoyyyyoyY
oyyyyyyyyo
.oooooooo.""", door="""
......dddddddd......
....ddwwwwwwwwdd....
...dwwWWWWWWwwwwd...
..dwwWkkkkkkkkwwwd..
..dwWkkqqqqqqkkwwd..
.dwWkkqqqqqqqqkkwwd.
.dwWkqqqQQQQqqqkwwd.
.dwkkqqQQQQQQqqkkwd.
.dwkqqqQQyyQQqqqkwd.
.dwkqqQQyYYyQQqqkwd.
.dwkqqQQyYYyQQqqkwd.
.dwkqqQQyYYyQQqqkwd.
.dwkqqqQQyyQQqqqkwd.
.dwkkqqQQQQQQqqkkwd.
.dwwkqqqqqqqqqqkwwd.
.dwwkqqqqqqqqqqkwwd.
.dwwkqqqqqqqqqqkwwd.
ddddddddddddddddddddd""", lamp="""
...Y...
..YyY..
..yoy..
...k...
..eeS..
..eeS..
..eeS..
.eeSSs.
gggggggg
.hhhhhh.""", shard="dw\nwd"))
# ---------------------------------------------------------------- inside the great tree
W.append(dict(p=dict(k='1c1420', s='58a848', S='347838', w='a87048', W='d8a068', d='6c4438', D='442830', r='e85838', R='ffa070', m='98302c', y='ffb838', Y='ffeca0', o='c06818', b='78b858', B='b8e880', n='3c7840', g='c8a070', G='f4dcb0', h='886048', e='ffffff', q='5c3c78', Q='8c60b0', v='c8a0f0', l='70c0a8', L='b0f0d8'),
 ladder=["....s.......", "...Ss.bB....", "....s..b....", "....sS......", "..B.s.......", "..bbS......."] * 2, plat="""
.BBBbBBBBBbBBBB.
bbbbnbbbbbnbbbbb
..nn...nnn...nn.""", spike="""
...G.....G...G..
...g.....g...g..
..Gg....Gg..Gg..
..gh....gh..gh..
..gw...ggh..gw..
.gwh...gwh.ggwh.
.wdh..gwdh.gwdd.
wddDDwwddDDwddDD""", pot="""
.....h....
....hh....
..hgghgh..
.hghghghh.
hhhhhhhhhh
.WWwwwwwd.
.WwwwwwdD.
.wwwwwddD.
..wwwddD..
...wdD....""", coin=("""
...YY...
..Yyyo..
.Yyyyyo.
.YyRryo.
.yyrmyo.
.oyyyoo.
..oooo..""", """
...YY...
...Yy...
..Yyyo..
..YrRo..
..yrmo..
..oyyo..
...oo..."""), bomb="""
......Yy..
.....y....
..GGGn....
.GggGgg...
Gggggggh..
gGgggggh..
gggggghh..
.gggghh...
..hhhh....""", hook="""
.b.B.
bbBb.
.nbn.
..s..
..s..""", walk=["""
.....yYYy....
...yYyooyy...
..yYooyyooy..
..yoYyooyoy..
..yoyooyyoyb.
bbyyoyyyoybBk
nbbyyyyybbbbb""", ("nnnnnnnnnnnn.", ".nnnnnnnnnnnn", "nnnnnnnnnnnn.", ".nnnnnnnnnnnn"), 1], hang=["""
....qq....
..qqQQqq..
.qQQvvQQq.
qQvQQQQvQq
qQQQQQQQQq
.qyqQQqyq.
.qkqQQqkq.
..qqeeqq..""", ("""
.v.q..q.v.
..v....v..""", """
..vq..qv..
.v......v.""", """
v..q..q..v
.v......v.""")], big="""
....LL....
..LLllLL..
.LlLlllnl.
LlLllllnnl
LlllLllnnl
.lllllnnl.
..llnnnl..
....ll....""", door="""
.......dddddd.......
.....ddwwWWwwdd.....
....dwWWwwwwWwwd....
...dwWwddddddwwwd...
..dwWwdkkkkkkdwwwd..
..dwwdkkqqqqkkdwwd..
.dwWdkkqqqqqqkkdwwd.
.dwwdkqqyyyyqqkdwwd.
.dwwdkqyyYYyyqkdwwd.
.dwwdkqyYYYYyqkdwwd.
.dwwdkqyYYYYyqkdwwd.
.dwwdkqyYYYYyqkdwwd.
.dwwdkqyyYYyyqkdwwd.
.dwwdkqqyyyyqqkdwwd.
.dwwdkkqqqqqqkkdwwd.
dwwwwdkkkkkkkkdwwwwd
dwwbbbBdkkkkdbBbbwwwd
bBBbnbbBBbbBBbbnbBBbb""", lamp="""
..RRRR..
.RYRRrR.
RRRRYRrR
rrrrrrrm
..yYYo..
...GG...
...Gg...
...Gg...
..GGgg..""", shard="wW\ndw"))
# ---------------------------------------------------------------- the pop-up book
W.append(dict(p=dict(k='302438', s='f8f0e0', S='d0b8a0', w='e8b878', W='ffdca4', d='b07c50', D='7c5040', r='e85848', R='ff9880', m='a83840', y='ffd048', Y='fff4b0', o='e09030', b='4888c0', B='90c8e8', n='2c5888', g='c8b8b0', G='ffffff', h='98889c', e='ffffff', q='342c50', Q='584c80', v='8880b8', l='58a870', L='98d898'),
 ladder=["..GG....GG..", "..Gg....Gg..", "..GrRRRRrg..", "..Grrrrrrg.."] * 3, plat="""
GGGGGGGGGGGGGGGG
bBbbbBbbbBbbbBbb
nnnnnnnnnnnnnnnn""", spike="""
...k.....k...k..
..Www...Wwd.Wwd.
..Wwd...Wwd.Wwd.
.yyoo..rRrm.bBn.
.yYoo..rRrm.bBn.
.yYoo..rRrm.bBn.
.yYoo..rRrm.bBn.
.yYoo..rRrm.bBn.""", pot="""
G...GG...G
GG.GGGg.GG
GGGGGGGgGg
rRrrrrrrrm
rRryyyyrrm
rRryYYyrrm
rRryyyyrrm
rrrrrrrrmm
mmmmmmmmmm""", coin=("""
...Yy...
...Yy...
YYYYyyyy
.YYyyyo.
..Yyyo..
.Yyooyo.
.yo..oo.""", """
...Y....
...Yy...
..YYyy..
..YYyo..
...Yo...
..Yyoo..
..y..o.."""), bomb="""
......Y..
.....Yy..
..bbS....
.bBBbbn..
.bGGGGn..
.bRRRRn..
.bbbbbn..
..nnnn...""", hook="""
.RRr.
Rr.rr
R..r.
..r..
..G..""", walk=["""
.....qqq.....
...qqQQQqq...
..qQvQQQQQq..
.qQvQQeeQeeq.
.qQQQQekQekq.
qqQQQQQQQQQq.
qQQQQQQQQQqqq""", ("qq.qqq..qqq.q", ".qqq..qqq.qq.", "q.qqq.qq.qqq.", ".qq.qqq..qqq."), 0], hang=["""
...GGGG...
..GGGGGg..
.GGrGGrGg.
.GGGGGGGg.
.GkGGGkgg.
..GGrrgg..
...Gggg...""", ("""
GG......gg
.G..gg..g.""", """
.G......g.
GG..gg..gg""", """
..G....g..
.GG.gg.gg.""")], big="""
Y...YY...Y
YY.YYYy.Yy
YYYYYyyyyy
YrYYbByyry
YYYYnbyyyo
yyyyyyyyyo
oooooooooo""", door="""
.........G..........
........GrG.........
.......GrRrG........
......GrRrrrG.......
.....GrRrrrrrG......
....GrRrrrrrrrG.....
...GrRrrrrrrrrrG....
..GGGGGGGGGGGGGGG...
...GsssssssssssS....
...GskkkkkkkkksS....
...GskqqqqqqqksS....
...GskqqyyyqqksS....
...GskqyYYYyqksS....
...GskqyYYYyqksS....
...GskqqyyyqqksS....
...GskqqqqqqqksS....
...GskqqqqqqqksS....
GGGGGGGGGGGGGGGGGGGGG""", lamp="""
..GGGG..
.GyYYyG.
GyYYYYyG
GyYYYYyG
.GyYYyG.
..GGGG..
...SS...
...SS...
..SSSS..""", shard="Gs\nsS"))
# ---------------------------------------------------------------- the seed ship
W.append(dict(p=dict(k='101430', s='9cacd0', S='54608c', w='7888b4', W='c8d8f8', d='4c5880', D='283058', r='ff5870', R='ffa8b0', m='a82850', y='ffc048', Y='fff0b0', o='e08030', b='38c8b0', B='a0fff0', n='1c7078', g='a8b4d0', G='f0f6ff', h='606c94', e='ffffff', q='3c2c68', Q='6448a0', v='b890ff', l='50b070', L='98f098'),
 ladder=["..sS....sS..", "..sS....sS..", "..sWWWWWWS..", "..sS....sS.."] * 3, plat="""
WWWWWWWWWWWWWWWW
wbwwwbwwwbwwwbww
.D.D..D..D..D.D.""", spike="""
.B.....B.....B..
.B.....BB...B...
..B.....B...B...
..Bb...Bb...bB..
..bB...bB...Bb..
.BGb...bG...Gb..
.sGGS.sGGS.sGGS.
sSSSSsSSSSsSSSSD""", pot="""
..GGGGGG..
.GBBBBBbg.
.GBLBBBbg.
.GBlLBLbg.
.GBBllBbg.
.GbBlbbbg.
.GbbSbbbg.
gWWWWWWWgh
ghhhhhhhhh""", coin=("""
...LL...
..LLll..
.LYLLll.
.LLLLll.
.lLLlln.
..llln..
...nn...""", """
...LL...
...Ll...
..LYll..
..LLll..
..lLln..
...ln...
...nn..."""), bomb="""
...rR....
...ss....
.oyyyyo..
.yYyyyo..
.kkkkkk..
.yYyyyo..
.oyyyoo..
..oooo...""", hook="""
s...s
sS.sS
.sSs.
..b..
..B..""", walk=["""
....GGGGg....
..GGGGGGgg...
.GGGGGkkkkg..
.GGGGgkrRkg..
.gGGggkkkkg..
.hgggggggghh.
.DhhhhhhhhD..""", ("..DD....DD...", "..sD....sD...", "..Ds....Ds...", "..ss....ss..."), 0], hang=["""
....ll....
..lLLLLl..
.lLLLLLLl.
lLLrLLrLLl
lLrRrrRrLl
.lrkRRkrl.
..rrRRrr..""", ("""
l.r.rr.r.l
..l....l..""", """
.lr.rr.rl.
.l......l.""", """
..rl..lr..
...l..l...""")], big="""
...BBBB...
.BBGBBBbb.
BBGBBBBBbb
BGBBBBbBbb
BBBBBBbbbn
bBBBbbbbbn
.bbbbbbnn.
...nnnn...""", door="""
....WWWWWWWWWWWW....
..WWwwwwwwwwwwwwWW..
.WwwDDDDDDDDDDDDwwS.
.WwDkkkkkkkkkkkkDwS.
.WwDkqqqqqqqqqqkDwS.
.WwDkqqbbbbbbqqkDwS.
.WwDkqbbBBBBbbqkDwS.
.WwDkqbBBGGBBbqkDwS.
.WwDkqbBGGGGBbqkDwS.
.WwDkqbBGGGGBbqkDwS.
.WwDkqbBBGGBBbqkDwS.
.WwDkqbbBBBBbbqkDwS.
.WwDkqqbbbbbbqqkDwS.
.WwDkqqqqqqqqqqkDwS.
.WwDkkkkkkkkkkkkDwS.
.WyoyoyoyoyoyoyoywS.
WWWWWWWWWWWWWWWWWWWSS""", lamp="""
.WWWWWW.
.wBBBBS.
.wBGGBS.
.wBGGBS.
.wBBBBS.
.SSSSSS.
...sS...
...sS...
..ssSS..""", shard="sW\nSs"))
S3 = W[3]
W[0] = dict(S3, p={**S3['p'], **dict(s='c8f0ff', S='4888b8', w='78b8dc', W='e8fcff', d='3c78a8', D='1c4470', b='58acd4', B='dcf8ff', n='205488')})
W[1] = dict(S3, p={**S3['p'], **dict(s='c4c8a0', S='566854', w='90a080', W='f0ecc8', d='566854', D='24342f', b='e0a040', B='ffe8a0', n='8c5420')})
W[2] = dict(S3, p={**S3['p'], **dict(s='b0acc8', S='545070', w='8480a0', W='ffe0b0', d='545070', D='2c2844', b='e87038', B='ffd890', n='7c2c30')})
# the same in every world, so that the signs at the top of the screen are what you hold: a round bomb with its fuse lit, a length of twisted rope
BOMB = "......YW.\n.....c.Y.\n....c....\n..llss...\n.lwlsss..\n.lllsssn.\n.lsssssn.\n.ssssnnn.\n..snnnn.."
ROPE = ".CCb.....\nCCbCC....\nCbCCb....\n.CCbCC...\n.CbCCb...\n..CbCCC..\n..bCCbC..\n...CbCC..\n..C.C.C.."
HAND = dict(Y='ffd860', W='fff4c0', c='c08c58', C='ecc890', b='4c3430', l='98acd8', w='e8f4ff', s='5c6c98', n='2c3456')
HEART = "\n.rr..rr.\nrRRrrrrr\nrRrrrrrm\nrrrrrrrm\n.rrrrrm.\n..rrrm..\n...rm..."
for w, d in enumerate(W):
    a = np.zeros((48, 256, 4), np.uint8); p = d['p']; put(a, 0, 0, '\n'.join(d['ladder']), p, 0, 12); put(a, 1, 0, d['plat'], p, 0, 3); put(a, 2, 0, d['spike'], p); put(a, 3, 0, d['pot'], p); put(a, 4, 0, d['coin'][0], p); put(a, 5, 0, d['coin'][1], p); put(a, 6, 0, BOMB, HAND); put(a, 7, 0, d['hook'], p, None, 8)
    body, legs, up = d['walk']
    for i in range(4): b = body.strip('\n'); put(a, 8 + i, 0, b + '\n' + legs[i], p, None, 16)
    for i in range(3): put(a, 12 + i, 0, d['hang'][0].strip('\n') + '\n' + d['hang'][1][i].strip('\n'), p, None, 13)
    put(a, 15, 0, d['big'], p); put(a, 0, 2, d['door'], p, 5, 16); put(a, 2, 1, d['lamp'], p); put(a, 3, 1, d['shard'], p, 0, 2)
    put(a, 4, 1, HEART, dict(r='ff4860', R='ffc0c0', m='a81c48'), 0, 8); rp = ['Cc', 'cC', 'Cb', 'bC']; put(a, 5, 1, '\n'.join(rp * 3), HAND, 5, 12)
    put(a, 6, 1, BOMB, HAND, 0, 9)
    put(a, 7, 1, ROPE, HAND, 0, 9)
    put(a, 9, 2, HATCH, {**p, **dict(W='c8d8f8', w='7888b4', S='54608c', D='283058', k='140a24', q='4c2468', b='2c8c84', B='54d8b8', G='e0fff4')}, 2, 16)
    Image.fromarray(a, 'RGBA').save(f'{HERE}/things{w}.png')
o = Image.new('RGB', (256 * 6, 48 * 4 * 6), (52, 44, 70))
for w in range(4): q = Image.open(f'{HERE}/things{w}.png').resize((1536, 288), 0); o.paste(q, (0, w * 288), q)
o.save(os.environ.get('SP', '/tmp') + '/b/t.png')
