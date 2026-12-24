# film.py spec.json out.mp4: cuts recorded clips together, with their sound, on the Thumby Color photo. Run from the repo root.
# A clip is <dir>/<name>.mkv (128 x 128, 30 a second, lossless) and <dir>/<name>/audio.raw, as MOTE_REC writes them.
# spec: {"dir":.., "screen":384|512, "size":[w,h] or null, "mb": size in millions of bytes or null, "crf":18, "cuts":[[name, from, to, "title", "words"], ..]}
import sys,os,json,subprocess,numpy as np
from PIL import Image,ImageDraw,ImageFont
sys.path.insert(0,'tools'); import mote_demo as M
s=json.load(open(sys.argv[1])); D=s['dir']; out=sys.argv[2]; W=out+'.work'; os.makedirs(W,exist_ok=True); S=s['screen']; SPF=735; FADE=5
dev=Image.open(M.DEVICE).convert('RGBA'); dw=int(S/M.SCR_S+.5); dh=round(dev.height*dw/dev.width); dev=dev.resize((dw,dh),Image.LANCZOS)
w,h=s.get('size') or ((int(dw*1.04)+1)&~1,(int(dh*1.03)+1)&~1); talk=h-dh>100 and not s.get('bare'); ox=(w-dw)//2; oy=(4 if talk else (h-dh)//2)
ox-=(ox+round(M.SCR_X*dw))%16; oy-=(oy+round(M.SCR_Y*dw))%16      # the screen starts on the video's 16-pixel grid: with a 512 screen every game pixel is one 4 x 4 block, colour included, so it stays a sharp square
if oy<0: oy+=16
sx,sy=ox+round(M.SCR_X*dw),oy+round(M.SCR_Y*dw); base=Image.new('RGB',(w,h),M.BG); base.paste(dev,(ox,oy),dev); print('canvas',w,h,'screen',S,'at',sx,sy)
font=lambda n,b=1: ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf'%('-Bold' if b else ''),n)
def page(t,q):                                                                      # the photo with a title and a line under it
    im=base.copy(); d=ImageDraw.Draw(im); top=oy+dh
    if talk and (t or q):
        for txt,f,y,c in ((t,font(34),top+8,(255,214,120)),(q,font(27,0),top+56,(226,232,244))):
            n=d.textlength(txt,font=f); assert n<w-40,(n,txt); d.text(((w-n)/2,y),txt,font=f,fill=c)
    return im
au=[]; seg=[]; n=0; last=None; bgs=[]
for i,(k,a,b,*t) in enumerate(s['cuts']):
    q=np.fromfile(f'{D}/{k}/audio.raw',np.int16); q=np.pad(q,(0,max(0,b*SPF-len(q))))[a*SPF:b*SPF].astype(float); r=np.linspace(0,1,FADE*SPF//2)
    joined=i and s['cuts'][i-1][0]==k and s['cuts'][i-1][2]==a; on=i+1<len(s['cuts']) and s['cuts'][i+1][0]==k and s['cuts'][i+1][1]==b      # one clip going on under a new line of words: no fade
    if not joined: q[:len(r)]*=r
    if not on: q[-len(r):]*=r[::-1]
    au.append(q); seg.append((k,a,b,joined,on)); t=tuple((t+['',''])[:2])
    if t!=last: bgs.append([t,0]); last=t
    bgs[-1][1]+=b-a; n+=b-a
np.concatenate(au).clip(-32768,32767).astype(np.int16).tofile(W+'/a.raw')
def yuv(a):                                                                         # HD colours (bt709, 16 to 235), as numbers
    a=a.astype(np.float32); r,g,b=a[...,0],a[...,1],a[...,2]; y=.2126*r+.7152*g+.0722*b
    return 16+y*(219/255),128+(b-y)/1.8556*(224/255),128+(r-y)/1.5748*(224/255)
q8=lambda a: np.clip(a+.5,0,255).astype(np.uint8)
def ground(t):                                                                      # a page as the encoder wants it: Y, then U and V at half size
    y,u,v=yuv(np.asarray(page(*t))); h2=lambda c: q8(c.reshape(h//2,2,w//2,2).mean((1,3))); return np.concatenate([q8(y).ravel(),h2(u).ravel(),h2(v).ravel()])
K=S//128; assert K%2==0 and sx%2==0 and sy%2==0
def put(buf,x):                                                                     # the game's picture, each pixel K x K, straight into the page
    y,u,v=yuv(np.frombuffer(x,np.uint8).reshape(128,128,3)); big=lambda c,k: np.repeat(np.repeat(q8(c),k,0),k,1)
    buf[:w*h].reshape(h,w)[sy:sy+S,sx:sx+S]=big(y,K); n1=w*h; n2=n1//4
    for c,o in ((u,n1),(v,n1+n2)): buf[o:o+n2].reshape(h//2,w//2)[sy//2:(sy+S)//2,sx//2:(sx+S)//2]=big(c,K//2)
def frames(p):
    left=[m for _,m in bgs]; at=0; buf=ground(bgs[0][0])
    for k,a,b,joined,on in seg:
        r=subprocess.Popen(['ffmpeg','-v','error','-ss','%.4f'%max(0,(a-.5)/30),'-i',f'{D}/{k}.mkv','-frames:v',str(b-a),'-vsync','0','-f','rawvideo','-pix_fmt','rgb24','-'],stdout=subprocess.PIPE); got=0; x=bytes(49152)
        for i in range(b-a):
            y=r.stdout.read(49152)
            if len(y)==49152: x=y; got+=1
            g=min(1 if joined else (i+1)/FADE,1 if on else (b-a-i)/FADE,1); put(buf,x if g>=1 else (np.frombuffer(x,np.uint8)*g).astype(np.uint8).tobytes()); p.stdin.write(buf.data); left[at]-=1
            if not left[at] and at+1<len(bgs): at+=1; buf=ground(bgs[at][0])
        r.stdout.close(); r.wait()
        if got<b-a: print('SHORT',k,a,b,got)
    p.stdin.close()
T=n/30; print('%.1f s, %d cuts'%(T,len(seg)))
src=['-f','rawvideo','-pix_fmt','yuv420p','-s',f'{w}x{h}','-r','30','-i','-']
v=['-map','0:v','-c:v','libx264','-x264-params','deblock=0:no-deblock=1:keyint=300:aq-mode=1:psy=0','-r','30','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-color_range','tv']; snd=['-f','s16le','-ar','22050','-ac','1','-i',W+'/a.raw']; ae=['-map','1:a','-c:a','aac','-b:a','128k','-ar','44100','-movflags','+faststart',out]
def run(extra,tail):
    p=subprocess.Popen(['ffmpeg','-y','-v','error',*src,*extra,*v,*tail],stdin=subprocess.PIPE); frames(p); assert p.wait()==0
if s.get('mb'):
    kb=int(s['mb']*8000/T-128-6); print('picture',kb,'kb/s'); x=['-preset','slow','-b:v',f'{kb}k','-passlogfile',W+'/p']
    run([],[*x,'-pass','1','-an','-f','null','-']); run(snd,[*x,'-pass','2',*ae])
else: run(snd,['-preset','medium','-crf',str(s.get('crf',18)),*ae])
print(out,os.path.getsize(out)/1e6,'MB')
