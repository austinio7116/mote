# the pictures of an island, five bits a dot instead of eight (32 colours need no more): the low four bits of all dots of one size, then their fifth bits. Nothing is lost.
import re
p='game/src/looks.c'; s=open(p).read(); a=b=0; done=set()
D=dict(re.findall(r'#define (D[ABC]_\w+) (D[ABC]_\w+)',s))
def pack(v):
    o=[]; k=0
    for l in range(6):
        n=4096>>(2*l); q=v[k:k+n]; k+=n; o+=[q[i]&15|(q[i+1]&15)<<4 for i in range(0,n,2)]; o+=[sum((q[i+j]>>4&1)<<j for j in range(8) if i+j<n) for i in range(0,n,8)]
    return o
def un(d):      # the way paint.c reads it
    r=[]
    k=0
    for l in range(6):
        n=4096>>(2*l); r+=[(d[k+(e>>1)]>>((e&1)<<2)&15)|(d[k+(2048>>(2*l))+(e>>3)]>>(e&7)&1)<<4 for e in range(n)]; k+=(n>>1)+max(1,n>>3)
    return r
def off(l): return sum((4096>>(2*i)>>1)+max(1,4096>>(2*i)>>3) for i in range(l))
for m in list(re.finditer(r'static const uint8_t (D[ABC]_(\w+))\[\]=\{([\d,]+)\};',s)):
    if len(m[3].split(','))!=5460: continue
    v=list(map(int,m[3].split(','))); assert len(v)==5460 and max(v)<32; w=pack(v); assert un(w)==v; a+=5460; b+=len(w); done.add(m[1]); s=s.replace(m[0],'static const uint8_t %s[]={%s};'%(m[1],','.join(map(str,w))),1)
def ent(m):
    n=m[1]; r=D.get(n,n)
    if r not in done: return m[0]
    return '{{'+','.join(n+('+%d'%off(l) if l else '') for l in range(6))+'},'+m[2]+','+m[3]+',1}'
s=re.sub(r'\{\{(D[ABC]_\w+),[^}]*\},(L[ABC]_\w+,S[ABC]_\w+),(\d)\}',ent,s)
open(p,'w').write(s); print(len(done),'pictures packed',a,'->',b,'saved',a-b)
