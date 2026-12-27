# The listening page: ambience_page.py WORK OUT.html   (WORK holds ab, built by ambbench.sh, and pic/0..11.ppm, one picture of each place). The sounds come from the game's code, src/amb.inc.
import subprocess,sys,os,io,json,base64
import numpy as np; from PIL import Image
from concurrent.futures import ThreadPoolExecutor
W,O=sys.argv[1:3]; R=22050
P=[(0,'Overgrown decks','Warm chords like a garden at night, small lights ringing upwards, and a soft call among the leaves.'),(1,'Flooded decks','Slow chords over moving water, drips that answer themselves, and now and then something large singing far below.'),(3,'Cargo hold','Open, empty chords for a very big room, and long low notes as the hull settles.'),(2,'Furnace decks','A deep glow, warm air moving in and out like slow breathing, and small notes falling like embers.'),(4,'Infested decks','Strange but gentle chords, a slow soft pulse, and two creatures that call and answer.'),(5,'The Derelict','Few notes and long gaps, and a slow tune that sounds half remembered.'),(6,'The Comet','High, clear notes like glass, and wind that sings with them.'),(7,'The Black Hole','The deepest sound of all. Every far note slowly sinks away.'),(8,'Behind the hull','Still chords and a few high notes, for the sky outside.'),(9,'Boss fights','Very quiet and low, so the fight stays clear.'),(10,'Home','Morning on the planet: bright chords and small birds a long way off.'),(11,'The walk between decks, and the title','Calm chords while you read.')]
def raw(*c):
    f='%s/clip/%s.raw'%(W,abs(hash(c))); subprocess.run([W+'/ab',f,*c],check=True); x=np.fromfile(f,np.int16)/32768.; os.remove(f); return x
def mp3(x,g):
    x=x*g; n=R//2; x[:n]*=np.linspace(0,1,n); x[-2*n:]*=np.linspace(1,0,2*n); assert abs(x).max()<1,abs(x).max(); y=(x*32767).astype('<i2').tobytes()
    return base64.b64encode(subprocess.run(['ffmpeg','-v','error','-threads','1','-f','s16le','-ar',str(R),'-ac','1','-i','-','-b:a','40k','-f','mp3','-'],input=y,capture_output=True,check=True).stdout).decode()
def pic(p): b=io.BytesIO(); Image.open('%s/pic/%d.ppm'%(W,p)).convert('RGB').save(b,'PNG',optimize=True); return 'data:image/png;base64,'+base64.b64encode(b.getvalue()).decode()
def play(p,seed): 
    c=['P%d'%p,'R%d'%seed,'D12']
    for s in '0 0 1 3 0 0 0 5 6 0 1 3 9 0 0 5 7 9 9 0 0 1 3 0 0'.split(): c+=['N'+s,'W%s'%(.28 if s=='0' else .6)]
    return c+['W4']
os.makedirs(W+'/clip',exist_ok=True)
with ThreadPoolExecutor(3) as X: A={(p,m):X.submit(lambda p=p,m=m:mp3(raw('P%d'%p,'M%d'%m,'R%d'%(p+3),'D12','W20'),2.6)) for p,_,_ in P for m in (0,1,2)}; A={k:v.result() for k,v in A.items()}
D=[dict(id='play',n='In play',d='The flooded, overgrown and furnace decks with steps, jumps, strikes and coins over them, at the balance the game has.',p=pic(1),one=['On a flooded deck','On an overgrown deck','On a furnace deck'],a=[mp3(raw(*play(p,4)),1) for p in (1,0,2)])]+[dict(id='p%d'%p,n=n,d=d,p=pic(p),a=[A[p,m] for m in (0,1,2)]) for p,n,d in P]
H=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'ambience_page.html')).read()
open(O,'w').write(H.replace('/*DATA*/',json.dumps(D))); print(os.path.getsize(O)//1024,'KB')
