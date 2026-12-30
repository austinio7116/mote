"""the title picture: draws it and writes title.png here and src/title_pic.h (one byte a pixel; every moving light has its own colours)
   python3 make_title.py"""
from title_deep import *
import os
R_=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../..')
keys={}; pal=[]; idx=bytearray()
def c565(c): return (int(c[0])>>3)<<11|(int(c[1])>>2)<<5|int(c[2])>>3
allk=sorted({(int(TAG[y,x]),c565(C[y,x])) for y in range(H) for x in range(W)})
assert len(allk)<=256,len(allk)
for k in allk: keys[k]=len(pal); pal.append(k)
for y in range(H):
    for x in range(W): idx.append(keys[(int(TAG[y,x]),c565(C[y,x]))])
save(os.path.dirname(os.path.abspath(__file__))+'/title.png')
with open(R_+'/src/title_pic.h','w') as f:
    f.write('/* made by design/title/make_title.py: do not edit */\n#define TITLE_N %d\n'%len(pal))
    f.write('static const uint16_t title_pal[TITLE_N] = {%s};\n'%','.join('0x%04X'%p[1] for p in pal))
    f.write('static const uint8_t title_tag[TITLE_N] = {%s};\n'%','.join(str(p[0]) for p in pal))
    f.write('static const uint8_t title_px[128 * 128] = {\n'+''.join(','.join(map(str,idx[i:i+128]))+',\n' for i in range(0,len(idx),128))+'};\n')
print(len(pal),'colours')
