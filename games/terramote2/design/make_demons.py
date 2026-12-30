#!/usr/bin/env python3
"""The demons, their helpers and what they throw (design/hand/howler.py and the like) into assets/.   python3 design/make_demons.py, before clear_marks.py"""
import os,sys
H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H+'/hand')
from PIL import Image
import howler,herald,grasper,viper,demon_things as DT
from demon_kit import C
from flesh import R
HX=lambda s:{tuple(int(h[i:i+2],16) for i in(0,2,4)) for h in s.split()}
GL=set(R['bone'][4:])|set(R['hot'][2:])|HX('9c240a ee5a0c ffc040 ffe080 c03008 b83408 f86c10 ffd060')|{C[x] for x in 'eEoOywiIcGlLW'}|{(0xf0,0x50,0x08),(0xff,0x90,0x20),(0xff,0xd0,0x60),(0xa8,0x28,0x08),(0xff,0xfc,0xec)}
def strip(n,L,row=0):
    w,h=L[0].size; row=row or len(L); o=Image.new('RGBA',(w*row,h*((len(L)+row-1)//row)),(0,0,0,0))
    for i,m in enumerate(L): o.paste(m,(i%row*w,i//row*h))
    p=o.load()
    for y in range(o.height):
        for x in range(o.width):
            r,g,b,a=p[x,y]
            if a: p[x,y]=(r&248,(g>>3<<3)|(4 if (r,g,b) in GL else 0),b&248,255)
    o.save(H+'/../assets/'+n+'.png')
GL|=HX(' '.join('%02x%02x%02x'%tuple(c) if not isinstance(c,str) else c for n in('rift','flame') for c in R[n][2:]))|HX('0f4a1a 1c7a26 48b82c 98ec44 e8ffb0 ff861c ff5a10 fff2b0 ffc244 ffe080')
S=dict(howler=(howler.FRAMES,8),hand=(howler.HANDS,0),demon_fx=(DT.FX,0),demon_items=([howler.CANDLE,howler.CHAIN,howler.EYE,DT.HORN,DT.CLOAK,DT.IDOL,DT.small(DT.PICK_BIG),DT.CROWN,DT.small(DT.SICKLE_BIG)],9),
    herald=(herald.FRAMES,8),grasper=(grasper.FRAMES,8),viper=(viper.FRAMES,8),skull=(herald.SKULLS,0),lump=(grasper.LUMPS,0),snake=(viper.SNAKES,0),ground_arms=(grasper.ARMS,0),crescent=(viper.CRESCENT,0),ground_fire=(viper.FLAMES,0))
if __name__=='__main__':
    for n,(L,r) in S.items(): strip(n,L,r)
    k=H+'/glow_keep.txt'; s=set(open(k).read().split())|{n+'.png' for n in S}; open(k,'w').write('\n'.join(sorted(s))+'\n')
