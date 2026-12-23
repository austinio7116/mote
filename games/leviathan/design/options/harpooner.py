import sys; sys.path[:0]=[__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'../../assets')]
import numpy as np, people as P
from PIL import Image, ImageDraw, ImageFont
O={}
O['A']=(dict(H='d8482c',I='ff9450',r='8c2430',T='2c9ca0',t='1c5c74',L='80e0d0',C='fff0c8',c='d0a880'),"""

....kkkkkk
...kIIHHHrk
..kIHHHHHHrk
.kIHHHHHHHHrk
.kHHrFFHHFFrk
.kHrFFFFFFfrk
.kHkFeFFeFfk
.kHkFeFFeFfk
.krHpFFFFpfk
..kHkfmmFfk
.kIHkkffkkk
.kHrkCCCCcCkk
kLIHkLTcCkTTtk
kTkHrkTTTkkTTk
kTkIHkLTTTkTtk
kFFkrkLTTTkFFk
.kkkGkBBGBBkk
...kkLTtkTttk
...kkBBkkBBkk
...kBBBkkBBBk""")
O['B']=(dict(H='302444',I='6c5488',T='50e0d0',U='fff0d8',V='c8a88c',N='8c4c34',n='5c2c2c',F='b07050',f='7c4438',R='e0503c'),"""
.....kkkk
.....kIHk
....kkGGkk
...kIIHHHHk
..kIHHHHHHHk
..kHHHHHHHHk
..kHDDDDDDdk
..kDDeDDeDdk
..kDDeDDeDdk
..kTTDDDDTdk
...kdDWWDdk
..kkkddddkkk
.kUVUUVUUVUVk
kDkVUUVUUVUkDk
kTTkNNUUNNkTTk
kDDkNNNNNnkDdk
kDDkRRGRRRkDdk
.kkkNNNRNnkkk
...kNNnRNnk
...kkBBkBBkk
...kBBBkBBBk""")
O['C']=(dict(P='2c80a0',Q='68c8d8',q='1c4c74',U='fff8ec',V='c0b4cc',R='d85040'),"""
.....kkkkk
...kkQQPPPkk
..kQPPPPPPPqk
..kPUUUUUUUqk
.kPUUVVVVVUUqk
.kUUkhhhhhkUUk
.kUkhFFFFFfkUk
.kUkFeFFeFfkVk
.kUkFeFFeFfkVk
.kUkpFFFFpfkVk
.kUUkfmmFfkUVk
..kUUUkkkUUVk
.kkkUUUUUUVkkk
kQPkQPPGPPqkPqk
kQPkQPPGPPqkPqk
kUUkQPPPPPqkUVk
kRRkPRRRRRqkRRk
.kkkQPPPPPqkkk
...kUUUUUUVk
...kkBBkBBkk
...kBBBkBBBk""")
O['D']=(dict(N='344c90',n='20285c',U='e0e4f4',V='9098b8',R='c83c48'),"""

...kkkkkkkk
..kNNNNNNNnk
kkNNNNGGNNNnkk
kGGGNNNNNNGGGk
.kkkGGGGGGkkk
..kUkkkkkkUk
..kUFeFkkkFk
..kUFeFFkFfk
..kUFFFFFpfk
.kUUkfmmFfk
.kUVkkffkkkk
.kNGkWWWWkGNk
kNNGGkWWkGGNNk
kNNkNGkWkGNkNnk
kNNkNNGRGNnkNnk
kFFkGRRRRRGkFFk
.kkkNNkkNNnkkk
..kNNnkkNNnnk
..kkkBBkBBkkk
...kBBBkBBBk""")
SP=P.A['harpooner'][2]
def make(n,act=0):
    pal,g=O[n]; r=[x.ljust(20,'.') for x in g[1:].split('\n')]; assert len(r)==21 and all(len(x)==20 for x in r),(n,len(r),[len(x) for x in r])
    P.A['_'+n]=(pal,'\n'+'\n'.join(r),P.A['harpooner'][2],[]); return P.finish(P.person('_'+n,act))
if __name__=='__main__':
    import oldharp; T={}; oldharp.put(T); P.A['_o']=T['harpooner']; L=[('OLD',P.finish(P.person('_o',0)))]+[(n,make(n)) for n in 'ABCD']
    im=Image.new('RGB',(5*250,400),(34,72,108)); d=ImageDraw.Draw(im); f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',22)
    for i,(n,a) in enumerate(L):
        x=i*250; q=Image.fromarray(a,'RGBA'); b=q.resize((220,231),0); im.paste(b,(x+15,40),b); d.text((x+15,8),n,(255,255,255),font=f); d.rectangle((x+70,315,x+111,356),fill=(78,190,255)); s=q.resize((60,63),0); im.paste(s,(x+61,291),s)
    im.save('/tmp/leviathan/options/harpooner.png')
