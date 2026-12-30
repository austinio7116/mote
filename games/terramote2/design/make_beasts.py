#!/usr/bin/env python3
"""The hand drawn creatures (design/hand/nasty.py) and the plain furniture (design/hand/j1.py) into assets/.
python3 design/make_beasts.py   after make_creatures.py and make_furniture.py"""
import os,sys
H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H+'/hand')
from pix import pal
from PIL import Image
import nasty as N
PAL=dict(slime='y=ffd040 W=fffce0 o=f89020 e=ffe060 E=fff8c0',slime_blue='c=f088f8 w=fff0ff e=ff5868 E=ffd0c0',slime_sand='e=ff9830 E=fff0a0',slime_lava='R=d83808 o=ff7810 y=ffc838 w=fff4b0',zombie='y=ffe060',skeleton='r=ff4018',
 bat='r=ff4020',crawler='r=ff5020',eye='o=ff7020',eater='v=d030c0 V=ff80e0 W=fff0ff',wraith='c=88c4d8 w=a8c8cc W=e4f4ec',hornet='r=ff3820 g=a0ff40')
SETS=dict(slime=N.LAN,slime_blue=N.CRY,slime_sand=N.SND,slime_lava=N.SLG,zombie=N.ZOM,skeleton=N.SKE,bat=N.BT,crawler=N.CRA,eye=N.CROW,eater=N.RIB,wraith=N.WRA,hornet=N.HN)
for n,L in SETS.items():
    gl={v for v in pal(PAL.get(n,'')).values()}; w,h=L[0].size; o=Image.new('RGBA',(w*len(L),h),(0,0,0,0))
    for i,m in enumerate(L): o.paste(m,(i*w,0))
    p=o.load()
    for y in range(h):
        for x in range(o.width):
            r,g,b,a=p[x,y]
            if a: p[x,y]=(r&248,(g>>3<<3)|(4 if (r,g,b) in gl else 0),b&248,255)
    o.save(H+'/../assets/'+n+'.png')
import j1,trader
for n,L in dict(trader=trader.FIG,trader_face=trader.FACE).items():      # the trader, and her portrait
    w,h=L[0].size; o=Image.new('RGBA',(w*len(L),h),(0,0,0,0))
    for i,m in enumerate(L): o.paste(m,(i*w,0))
    p=o.load()
    for y in range(h):
        for x in range(o.width): r,g,b,a=p[x,y]; p[x,y]=(r&248,g&248,b&248,a)
    o.save(H+'/../assets/'+n+'.png')
for n,m in j1.T.items():
    p=m.load()
    for y in range(m.height):
        for x in range(m.width): r,g,b,a=p[x,y]; p[x,y]=(r&248,g&248,b&248,a)
    m.save(H+'/../assets/'+n+'.png')
k=H+'/glow_keep.txt'; s=set(open(k).read().split())|{n+'.png' for n in PAL}; open(k,'w').write('\n'.join(sorted(s))+'\n')
