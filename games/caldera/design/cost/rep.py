import json,collections
L=[json.loads(l) for l in open('out.txt') if l[0]=='{']; G=collections.defaultdict(list)
for r in L: G[r['g'],r['v']].append(r)
for k in sorted(G):
    q=G[k]; n=sum(r['n'] for r in q); m=lambda f:sum(r[f]*r['n'] for r in q)/n
    print('%-11s voices %s  scenes %2d frames %4d | update %4d draw %4d sound %5d | worst frame %5d (%s, sound %d) | over 9.3M: %4.1f%%  over 4.6M: %4.1f%%'%(*k,len(q),n,m('upd'),m('draw'),m('snd'),*(lambda r:(r['worst'],r['c'],r['wsnd']))(max(q,key=lambda r:r['worst'])),100*m('over'),100*m('over60')))
