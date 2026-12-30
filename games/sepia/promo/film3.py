# film3.py: chapter three, one level from each of its twelve waters, every one whole.   film3.py work-folder [out.mp4 megabytes]: records the demo film (first call), then cuts it together. Run from the repo root after `mote build games/sepia`.
import sys,os,re,glob,json,subprocess,numpy as np
from concurrent.futures import ThreadPoolExecutor
W=os.path.abspath(sys.argv[1]); DT=1000/30; SPF=22050//30; so=os.path.abspath('games/sepia/build/Sepia.so'); host=os.path.abspath('build_host/mote_host')
way=[m.groups() for m in re.finditer(r'^    \{ "([^"]*)", "[^"]*", "([^"]*)", "([^"]*)"',open('games/sepia/src/levels.h').read(),re.M)]
LV=[61,69,73,79,84,88,93,97,104,110,113,120]; C={}      # also one from every row of the pictures of sixty, six to a row
for n in LV: C['l%d'%n]=(int(140+len(way[n-1][2])*13+100),{'SEPIA_LEVEL':n,'SEPIA_SHOW':'2','SEPIA_FILM':'2','SEPIA_CARD':'1'},'a:78-79')
C['map']=(130,{'SEPIA_OPEN':'60','SEPIA_PEARLS':'1','SEPIA_MAP':'61'},'')
def rec(k):
    n,e,keys=C[k]; d=W+'/'+k; os.makedirs(d+'/kv',exist_ok=True); env=dict(os.environ,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',MOTE_AUTORUN='1',MOTE_DT_MS='%.4f'%DT,MOTE_REC=d,MOTE_REC_N=str(n),MOTE_KEYS=keys,**{a:str(b) for a,b in e.items()})
    subprocess.run([host,so],env=env,cwd=d+'/kv',stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,timeout=100); return len(glob.glob(d+'/*.ppm'))
def fr(k,i): return np.frombuffer(open(W+'/%s/%05d.ppm'%(k,i),'rb').read()[-49152:],np.uint8).reshape(128,128,3)
if len(sys.argv)<3:
    with ThreadPoolExecutor(6) as p: print(dict(zip(C,p.map(rec,C)))); sys.exit()
def home(k):                                    # when the last turn is counted
    n=C[k][0]; a=[fr(k,i)[120:127,34:52].astype(int) for i in range(n)]; return max(i for i in range(80,n) if np.abs(a[i]-a[i-1]).sum())
h={k:home(k) for k in C if k[0]=='l'}
cut=[('map',30,100)]; TX=[(0,'')]
for n in LV: TX.append((sum(b-a for _,a,b in cut),'LEVEL %d'%n)); cut.append(('l%d'%n,24,h['l%d'%n]+66))
T=sum(b-a for _,a,b in cut); print(h,'%.1f s'%(T/30))
F=6; au=[]
for k,a,b in cut:
    q=np.fromfile(W+'/'+k+'/audio.raw',np.int16); q=np.pad(q,(0,max(0,b*SPF-len(q))))[a*SPF:b*SPF].astype(float); r=np.linspace(0,1,F*SPF//2); q[:len(r)]*=r; q[-len(r):]*=r[::-1]; au.append(q)
np.concatenate(au).clip(-32768,32767).astype(np.int16).tofile(W+'/cut.raw')
raw=open(W+'/cut.rgb','wb')
for k,a,b in cut:
    for i in range(a,b):
        f=fr(k,i).astype(float); g=min((i-a)/F,(b-1-i)/F,1); raw.write((f*g).astype(np.uint8).tobytes())
raw.close(); mb=float(sys.argv[3]); kb=int(mb*8000/(T/30)-100); print('video kb/s',kb)
sys.path.insert(0,'tools'); import mote_demo
wd=next(w for w in range(1300,1500,2) if mote_demo.device_canvas(w)[3]==384); bg,x,y,S=mote_demo.device_canvas(wd); bg.save(W+'/bg.png'); print(bg.size,x,y,S)      # the screen is exactly three times its real size, so every pixel stays square
src=['-f','rawvideo','-pix_fmt','rgb24','-s','128x128','-r','30','-i',W+'/cut.rgb','-r','30','-i',W+'/bg.png']; f='[0:v]scale=%d:%d:flags=neighbor[s];[1:v][s]overlay=%d:%d'%(S,S,x,y)
E=[t for t,_ in TX[2:]]+[T]
for i,(t,w) in enumerate(TX[1:]): f+=",drawtext=fontfile=/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf:text='%s':fontsize=22:fontcolor=0xE8DCC0:x=(w-text_w)/2:y=h-27:enable='between(t,%.2f,%.2f)'"%(w,t/30,E[i]/30-.02)
f+='[v]'
v=['-map','[v]','-c:v','libx264','-preset','slow','-tune','animation','-b:v','%dk'%kb,'-pix_fmt','yuv420p','-passlogfile',W+'/pass']
subprocess.run(['ffmpeg','-y','-v','error',*src,'-filter_complex',f,*v,'-pass','1','-an','-f','null','-'],check=True)
subprocess.run(['ffmpeg','-y','-v','error',*src,'-f','s16le','-ar','22050','-ac','1','-i',W+'/cut.raw','-filter_complex',f,*v,'-map','2:a','-pass','2','-c:a','aac','-b:a','96k','-shortest','-movflags','+faststart',sys.argv[2]],check=True); print(os.path.getsize(sys.argv[2])/1e6,'MB')
