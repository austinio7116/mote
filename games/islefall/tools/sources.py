# writes game/design/SOURCES.md from what sounds.py cuts now and what freesound's own pages said (snd/info)
import sys,re,os,urllib.parse; sys.path.insert(0,'game/design'); sys.argv=['x','snd/dl']
from sounds import T
U={}
for r in T:
    if len(r)<2: continue
    (i,at,d),k=r[5][0]
    for x in {t[0] if isinstance(t,tuple) else i for t in at}: U.setdefault(int(x),[]).append(r[1])
o=['# The recordings in Islefall','','All of them are Creative Commons 0 from freesound.org (free for any use, no credit needed). The licence was read on each sound\'s own page on 2026-12-30. sounds.py cuts them; the recordings themselves are not kept here.','','| number | name | by | heard as |','|---|---|---|---|']
for i in sorted(U):
    a=urllib.parse.unquote(open('snd/info/%d.txt'%i).read()).strip().split(' | '); assert a[1]=='publicdomain/zero',a
    n=re.sub(r'^Freesound - ','',' | '.join(a[2:-1])); n=re.sub(r' by %s$'%re.escape(a[-1]),'',n); o.append('| [%d](https://freesound.org/s/%d/) | %s | %s | %s |'%(i,i,n.replace('|','/'),a[-1],'; '.join(U[i])))
open('game/design/SOURCES.md','w').write('\n'.join(o)+'\n'); print(len(U),'recordings, all CC0'); print(' '.join(map(str,sorted(U))),file=open('snd/used.txt','w'))
