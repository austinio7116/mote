"""Writes src/blast.h: a lit ball, a ragged edge for smoke, the colours and where each ball of the explosion goes, all as in design/options/more.py (X6)"""
import sys, os, math; D=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,D+'/options')
import numpy as np
from more import BL, SMK, RAMP
def c565(c): r,g,b=[int(v) for v in c]; return (r>>3)<<11|(g>>2)<<5|b>>3
o='/* made by design/blast.py */\nstatic const uint8_t BALL[32][32] = {      /* how bright, 0 to 63; 255 outside it */\n'
for y in range(32):
    r=[]
    for x in range(32):
        u,v=(x-15.5)/15.5,(y-15.5)/15.5; d=u*u+v*v; r.append(255 if d>1.02 else int(max(0,min(1,.42*math.sqrt(max(0,1-d))-.294*u-.55*v+.38))*63))
    o+='    { '+', '.join(map(str,r))+' },\n'
o+='};\nstatic const int8_t RAG[16][16] = {\n'+''.join('    { '+', '.join(str(int(math.sin(x*2*math.pi*2/16+1)*math.sin(y*2*math.pi*2/16)*46+math.sin(x*2*math.pi*5/16)*math.sin(y*2*math.pi*3/16+2)*22)) for x in range(16))+' },\n' for y in range(16))+'};\n'
o+='static const uint16_t HEAT[3][5] = { '+', '.join('{ '+', '.join('0x%04X'%c565(c) for c in RAMP[k])+' }' for k in ('eye','fire','red'))+' }, SMOKE[4] = { '+', '.join('0x%04X'%c565(c) for c in SMK)+' };\n'
B=sorted(BL,key=lambda q:-q[1]); o+='static const struct { float x, y, v, s, d; } PUFFS[%d] = {      /* the furthest first: which way, how far, how big, how late */\n'%len(B)+''.join('    { %.3ff, %.3ff, %.3ff, %.3ff, %.3ff },\n'%(math.cos(a),math.sin(a),v,s,d) for a,v,s,d in B)+'};\n'
open(D+'/../src/blast.h','w').write(o)
