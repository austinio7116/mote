import os,subprocess; from PIL import Image,ImageDraw,ImageFont
from concurrent.futures import ProcessPoolExecutor
S=os.environ['SP']+'/swr/'; F=lambda n:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',n)
def fr(n,i): return Image.open(f'{S}{n}/{i:05d}.ppm').convert('RGB')
def enc(out,w,h,frames,fps=30,crf=17):
    p=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s',f'{w}x{h}','-r',str(fps),'-i','-','-c:v','libx264','-threads','4','-crf',str(crf),'-pix_fmt','yuv420p','-movflags','+faststart',out],stdin=subprocess.PIPE)
    for a in frames: p.stdin.write(a.tobytes())
    p.stdin.close(); p.wait(); print(out,os.path.getsize(out)//1024,'kB')
def looks():
    N=[(1,'A  now'),(4,'B  brighter hull, dark edge'),(3,'C  B + dimmer backdrop'),(5,'D  contrasting backdrop'),(6,'E  B + D'),(2,'F  greyer backdrop')]
    def g():
        for k in ('look','lookf'):
            for i in range(80,330):
                o=Image.new('RGB',(3*392,2*414),(20,20,28)); d=ImageDraw.Draw(o)
                for c,(L,t) in enumerate(N): x,y=c%3*392+4,c//3*414; d.text((x+4,y+4),t,fill='white',font=F(17)); o.paste(fr(f'{k}{L}',i).resize((384,384),0),(x,y+28))
                yield o
    enc('/tmp/stowaway_1_looks.mp4',1176,828,g(),crf=24)
def changes():
    C=[('bats','Backwhip: bats behind you',84,190,1),('ladder','Climbing a ladder',4,58,1),('rope','Climbing a rope',4,78,1),('cl6,19','Climbing a wall (gecko gloves)',-118,-22,1),('die','The new death',14,140,1),('told','Stats on the walk between decks',88,150,1),('hud','What you have, down the right',60,119,1),('page','Menu: what each thing does',84,129,1)]
    def g():
        for n,t,a,b,s in C:
            z=len(os.listdir(S+n)); r=range(a%z if a<0 else a,min(z,b%z if b<0 else b))
            for i in r:
                o=Image.new('RGB',(768,812),(20,20,28)); ImageDraw.Draw(o).text((14,8),t,fill='white',font=F(25)); o.paste(fr(n,i).resize((768,768),0),(0,44)); yield o
            for _ in range(8): yield o
    enc('/tmp/stowaway_2_changes.mp4',768,812,g())
if __name__=='__main__':
    with ProcessPoolExecutor(2) as e: [f.result() for f in (e.submit(looks),)]
