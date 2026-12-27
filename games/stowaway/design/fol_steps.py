"""fol_steps.py WORK OUT.html : footsteps only"""
import sys,os; W=sys.argv[1]; OUT=sys.argv[2]; H=os.path.dirname(os.path.abspath(__file__)); os.environ['REC']='recipes3.txt'; import subprocess; subprocess.run([sys.executable,H+'/fol.py',W],check=True)
for n in('recipes','gains'): open(W+'/%s_all.txt'%n,'w').write(''.join(open(p).read()+'\n' for p in ((H+'/recipes%s.txt' if n=='recipes' else W+'/gains%s.txt')%k for k in('','2','3'))))
os.environ['REC']=W+'/recipes_all.txt'
from fol_page2 import *
for d in (1,4,8,10,12): S=[e[0] for e in log(d) if name(*e[1:5])=='step']; b=max(S,key=lambda t:sum(t<=x<t+10 for x in S)); g=np.diff([x for x in S if b<=x<b+10]); print('deck',d,'from %.1f'%b,len(g),'steps in 10 s, one every %.2f s'%np.median(g))
O=[('No footsteps','You hear landings, not steps.','',1),('Soft metal deck','The step you liked, without its hiss.','fa',1),('Soft metal deck, half as many','The same, on every second step.','fa',2),('Light tap, half as many','Higher and shorter.','fb',2),('Tiny tick, half as many','Barely more than a click.','fc',2),('Soft note, half as many','A quiet rounded note that fits the background.','fd',2)]
S=[e[0] for e in log(12) if name(*e[1:5])=='step']; b=max(S,key=lambda t:sum(t<=x<t+10 for x in S))-.3
J=[(o,k) for o in O for k in (0,1)]
def go(j): (n,w,f,m),k=j; return mp3(loud(play(12,b,9,0,f,m,1) if not k else play(12,b,14,0,f,m)))
with ThreadPoolExecutor(6) as X: A=list(X.map(go,J))
D=[dict(id='s%d'%i,n=o[0],d=o[1],g='F',a=A[i*2:i*2+2],o=['Just running','In play']) for i,o in enumerate(O)]
h=open(H+'/fol_page2.html').read().replace('/*DATA*/',json.dumps(D)).replace('round two','footsteps').replace('stowawayRoundTwo','stowawaySteps'); i=h.index('<p>Only'); j=h.index('<div id="l">'); h=h[:i]+'<p>No hiss, no crackle. All at the volume they will have in the game, over the real background.</p>'+h[j:]
i=h.index("const T={"); j=h.index(',root=document'); h=h[:i]+"const T={F:''}"+h[j:]; h=h.replace("el('h2','',g==='Tool'?'Your tool':g==='Check'?'Changed as you asked':g)","el('span')").replace("else if(g!=='In play')o.append(key(d.id,lab,'Choose'));","").replace("lab=d.a.length>1&&g!=='In play'?(q+1)+' '+nm:nm","lab=nm").replace("v.append(key(d.id,'None',g==='Check'?'No':'None','no'))","v.append(key('pick',d.n,'Choose','no'))").replace("for(const d of D)if(S[d.id])t+=d.n+': '+(S[d.id]==='None'?'none of them':S[d.id])+'\\n'","if(S.pick)t+='Footsteps: '+S.pick").replace('.k.no[aria-pressed=true]{background:var(--bad);border-color:var(--bad)}','')
open(OUT,'w').write(h); print(os.path.getsize(OUT)//1024,'KB')
