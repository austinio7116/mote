"""fol_page.py WORK OUT.html : the page to compare every sound of the game with two new ones"""
import sys; from fol_play import *; import json,base64,io; from PIL import Image
O=sys.argv[2]
def mp3(x,k='48k'):
    n=1500; x=x.copy(); x[-n:]*=np.linspace(1,0,n); assert abs(x).max()<=1; return base64.b64encode(subprocess.run(['ffmpeg','-v','error','-threads','1','-f','s16le','-ar',str(R),'-ac','1','-i','-','-b:a',k,'-f','mp3','-'],input=(x*32767).astype('<i2').tobytes(),capture_output=True,check=True).stdout).decode()
def pic(p): b=io.BytesIO(); Image.open(p).convert('RGB').save(b,'PNG',optimize=True); return 'data:image/png;base64,'+base64.b64encode(b.getvalue()).decode()
PL=[(1,17,'Overgrown decks','Running, jumping, a spitting creature, a crate and a coin.'),(4,19,'Flooded decks','Coins, a fuse and an explosion, falls and wings.'),(8,12,'Furnace decks','Doors, a sliding block, steam and a big creature.'),(12,34,'Infested decks','A dark deck with light gates, coins and creatures.'),(3,21,'A boss fight','Shots, roars and the boss blowing up.')]
L=recipes(); NOWP=6
def one(j):
    r,v=j; st=r['id'][0]=='s' and r['id'][1:].isdigit(); foot=st or r['id']=='step'; room='Q%s'%(r['id'][1] if st else 3)
    long_=max(1,0)*(.9 if r['grp'] not in('Moving','Menus') else .6)
    if r['id'] in('roar','surge','boom','win','big','alarm','flame','steam','pour','growl'): n,g=2,1.7
    elif foot: n,g=8,.27
    elif r['id'] in('fuse',): n,g=6,.17
    elif r['id']=='tick': n,g=4,1.
    else: n,g=3,long_
    c=['R%d'%(len(r['id'])*7+3)]
    for q in range(n): c+=((['@%g'%r['nv'],'N%d'%i][z] for i in r['now'] for z in (0,1)) if v=='A' else [room,v+r['id']]); c+=['W%g'%g]
    x=run(*c,'W.7'); l=lev(x); return mp3(x*min(10**((-19-l)/20),.9/abs(x).max()))
J=[(r,v) for r in L for v in ['A']+r['v']]
with ThreadPoolExecutor(6) as X: A={(r['id'],v):a for (r,v),a in zip(J,X.map(one,J))}; Pq={(d,k):X.submit(clip,d,t,14,k) for d,t,_,_ in PL for k in 'ABC'}
D=[]
for d,t,n,w in PL:
    xs=[Pq[d,k].result() for k in 'ABC']; al=[]
    for k,x in zip('ABC',xs): print(n,k,'loudest %.1f dB, usual %.1f dB, peak %.2f'%(lev(x),10*np.log10((aw(x)**2).mean()),abs(x).max()))
    g=[1,1.7,1.7]; al=[mp3(np.clip(x*min(q,.97/abs(x).max()),-1,1),'56k') for x,q in zip(xs,g)]; D.append(dict(id='play%d'%d,n=n,d=w,g='In play',p=pic('%s/run/%d.ppm'%(W,d)),a=al))
for r in L: D.append(dict(id=r['id'],n=r['n'],d='',g=r['grp'],a=[A[r['id'],v] for v in ['A']+r['v']]))
open(O,'w').write(open(HERE+'/fol_page.html').read().replace('/*DATA*/',json.dumps(D))); print(os.path.getsize(O)//1024,'KB',len(L),'sounds')
