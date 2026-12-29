# Sculpts every creature and weapon and lays them out in assets/sprites.png + sprites.txt (name x y w h ox oy).
import os,sys; os.environ['OMP_NUM_THREADS']=os.environ['OPENBLAS_NUM_THREADS']='1'; H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H); os.chdir(H)
from clan2 import *; import arms2,fast,walk,horde,big,idols,horde2,treasure,forks,pickle,hashlib; from PIL import Image; from concurrent.futures import ProcessPoolExecutor as X
def J():
    j=[]; a=lambda k,n,ar,**kw:j.append((k,n,ar,kw)); 0
    # the horde, all walking (walk.py): eight frames for two steps, B then F then R. The giants have four: their sway is done in the game.
    W=lambda n,f,s,w,h,nt=8,yaw=(14,58,164),**kw:[a(f'{n}{d}{t}','walk.'+f,dict(t=t/nt,**kw),scale=s,W=w,H=h,yaw=yaw['FRB'.index(d)],ss=3 if w>44 else 4) for d in 'FRB' for t in range(nt)]
    for k in range(3): W(f'imp{k}','imp_',.47,24,30,k=k)
    for i,w in enumerate(('cleaver','mace','gun')): W(f'brute{i}','brute_',.58,40,44,yaw=(14,50,164),wp=w)
    for n,f in (('chomp','chomper'),('rocket','rocketeer'),('glider','glider'),('shield','shield'),('clad','ironclad'),('drum','drummer')): q=horde2.ALL[f][1]; W(n,n+'_',q,int(76*q),int(78*q))
    W('wagon','wagon_',.54,44,44,4); W('dread','dread_',.64,56,62,yaw=(14,44,164)); W('titan','titan_',.9,112,132,4,(12,48,168))
    for n in ('bell','pot','tower','jaw'): W(n,n+'_',.65,80,88,4,(12,50,166))
    for n,f in (('mole','mole'),('bomber','bomber'),('runner','runner'),('sneak','sneak'),('mech','mechanic'),('shaman','shaman'),('burner','burner'),('frosty','frostback'),('two','twohead')): q=horde2.ALL[f][1]; W(n,f+'_',q,int(82*q),int(84*q))
    for n,f in (('blimp','blimp'),('digger','digger'),('magnet','magnet'),('siege','siege')): q=horde2.ALL[f][1]; W(n,f+'_',q,int(84*q),int(84*q),4)
    W('carrier','carrier_',.6,54,54,4); W('lord','warlord_',.62,64,64,8)
    W('man','man_',.6,26,32,4); W('walker','walker_',.66,40,46,4)
    a('pad0','base',{},scale=.72,W=30,H=26,yaw=14)      # the eighteen from arms2
    for n,f in (('flak','flak'),('smelt','melter'),('beamer','beamer'),('quake','quake'),('sonic','sonic'),('toxin','toxin')):
        for i in range(5): a(f'{n}{i}','arms2.'+f,{},scale=.72,W=60,H=62,yaw=i*45+(8 if i in(0,4) else 0))
    for n,f in (('miner','mines'),('grav','gravity'),('nest','drones'),('lwall','wall'),('beacon','beacon'),('salv','salvager'),('pod','barracks'),('saws','blades'),('thump','hammer'),('mind','mind'),('hole','void')): a(n+'0','arms2.'+f,{},scale=.72,W=60,H=66,yaw=arms2.TURN.get(f,14))
    for n in ('bolt','chain','mortar','frost','flame','rifle'):
        for i in range(5): a(f'{n}{i}',n,{},scale=.72,W=40,H=50,yaw=i*45+(8 if i in(0,4) else 0))
    a('storm0','storm',{},scale=.72,W=24,H=44,yaw=14); a('rune0','rune',{},scale=.66,W=20,H=38,yaw=14)
    for i in range(2): a(f'marine{i}','marine',dict(arm=('axe','gun')[i]),scale=.66,W=26,H=32,yaw=22-44*i)
    a('torch','torch',{},scale=.62,W=12,H=24); a('hall','hall',{},scale=.76,W=90,H=76,snow=.36,ss=3)
    for i in range(3): a(f'wreck{i}','wreck',{},scale=(.62,.78,.9)[i],W=36,H=34,yaw=(10,60,-40)[i],snow=.25)
    for i,(y,sc) in enumerate(((0,.62),(40,.74),(80,.54))): a(f'pine{i}','pine',{},scale=sc,W=24,H=34,yaw=y,snow=.62)
    for f in (1,2):      # what they turn into at the second upgrade
        for n in ('bolt','chain','mortar','frost','flame','rifle'):
            for i in range(1 if n+str(f)=='frost2' else 5): a(f'{n}f{f}_{i}',f'forks.{n}{f}',{},scale=.72,W=60,H=62,yaw=i*45+(8 if i in(0,4) else 0))
        a(f'stormf{f}_0',f'forks.storm{f}',{},scale=.72,W=30,H=52,yaw=14); a(f'runef{f}_0',f'forks.rune{f}',{},scale=.66,W=28,H=44,yaw=14)
    for g in (0,1): a(f'chest{g}','treasure.chest',dict(gold=g),scale=.56,W=22,H=24,yaw=24); a(f'box{g}','treasure.chest',dict(gold=g),scale=1.9,W=60,H=62,yaw=20,ss=3); a(f'boxo{g}','treasure.chest',dict(gold=g,open_=1),scale=1.9,W=60,H=74,yaw=20,ss=3)
    a('mine','treasure.mine',{},scale=.6,W=14,H=14)
    a('rock','rock',{},scale=.6,W=18,H=18,snow=.6); return j
# a picture is made again only if the file it is sculpted in, or the tools, have changed
CD=os.path.expanduser('~/.cache/holdfast'); TOOLS=b''.join(open(f,'rb').read() for f in ('sculpt.py','lib.py'))
def fn(n): m,_,k=n.rpartition('.'); return getattr(globals()[m],k) if m else globals()[n]
def go(j):
    f=fn(j[1]); p=f'{CD}/'+hashlib.md5(TOOLS+b''.join(open(q,'rb').read() for q in (('walk.py','idols.py','big.py','horde.py','horde2.py','arms2.py','clan2.py') if j[1].startswith('walk.') else (sys.modules[f.__module__].__file__,)))+repr(j).encode()).hexdigest()
    if os.path.exists(p): return pickle.load(open(p,'rb'))
    r=make(j); pickle.dump(r,open(p,'wb')); return r
def make(j): k,n,ar,kw=j; c=(fast.render if n.startswith('walk.') else render)(fn(n)(**ar),**kw); ax=c.w/2; ay=c.h-2-kw['scale']*8; ys,xs=np.where(c.a); d=c.crop(); return k,d.c.astype('uint8'),d.a,int(round(xs.min()-ax)),int(round(ys.min()-ay))
if __name__=='__main__':
    os.makedirs(CD,exist_ok=True); js=J(); js.sort(key=lambda j:-j[3]['W']*j[3]['H'])
    with X(13) as x: L=list(x.map(go,js,chunksize=1))
    base=[(255,0,255)]; seen=set()
    for r in RAMP.values():
        for c in r:
            t=tuple(int(v) for v in c)
            if t not in seen and t!=(0,0,0): seen.add(t); base.append(t)
    base=base[:256]; pal=np.array(base,float); print(len(base),'colours')
    L.sort(key=lambda s:-s[1].shape[0]); W=512; x=y=hh=0; out=np.zeros((3000,W),'uint8'); T=[]
    for k,c,a,ox,oy in L:
        h,w=a.shape
        if x+w>W: x=0; y+=hh; hh=0
        q=np.argmin(((c.reshape(-1,1,3).astype(float)-pal[None,1:])**2).sum(2),1).reshape(h,w)+1; out[y:y+h,x:x+w]=np.where(a,q,0); T.append(f'{k} {x} {y} {w} {h} {ox} {oy}'); x+=w; hh=max(hh,h)
    im=Image.fromarray(out[:y+hh],'P'); im.putpalette([int(v) for c in base for v in c]+[0]*(768-3*len(base))); im.save('../assets/sprites.png',transparency=0); open('../assets/sprites.txt','w').write('\n'.join(sorted(T))+'\n'); print(len(T),'sprites',sum(int(t.split()[3])*int(t.split()[4]) for t in T),'bytes')
