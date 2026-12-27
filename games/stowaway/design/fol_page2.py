"""fol_page2.py WORK OUT.html : round two, only the sounds still open. Everything is at its true loudness, over the background of the game."""
import sys,os; W=sys.argv[1]; H=os.path.dirname(os.path.abspath(__file__)); 
if not os.environ.get('REC'):
    open(W+'/recipes_all.txt','w').write(open(H+'/recipes.txt').read()+open(H+'/recipes2.txt').read()); open(W+'/gains_all.txt','w').write(open(W+'/gains.txt').read()+open(W+'/gains2.txt').read())
os.environ['REC']=W+'/recipes_all.txt'
from fol_play import *; import json,base64,io,re; from PIL import Image
UP=4.0      # everything on the page is turned up by the same amount (12 dB)
def mp3(x,k='56k'):
    n=1500; x=x.copy(); x[-n:]*=np.linspace(1,0,n); x[:n]*=np.linspace(0,1,n); assert abs(x).max()<=1,abs(x).max(); return base64.b64encode(subprocess.run(['ffmpeg','-v','error','-threads','1','-f','s16le','-ar',str(R),'-ac','1','-i','-','-b:a',k,'-f','mp3','-'],input=(x*32767).astype('<i2').tobytes(),capture_output=True,check=True).stdout).decode()
def loud(x): y=x*UP; a=abs(y); return np.where(a>.75,np.sign(y)*(.75+.24*np.tanh((a-.75)/.24)),y)
def pic(p,w=None): b=io.BytesIO(); Image.open(p).convert('RGB').save(b,'PNG',optimize=True); return 'data:image/png;base64,'+base64.b64encode(b.getvalue()).decode()
SET=dict(fall='B',pick='C',rope='1',hook='1',clink='B',crate='B',glass='B',boom='B',fuse='1',tick='B',flame='C',beam='C',steam='C',shock='B',scrape='B',latch='C',crack='B',drop='1',pour='1',gulp='C',warn='B',alarm='C',surge='B',coin='C',big='B',move='C',choose='C',no='C', jump='1',leap='1',land='1',grab='1',hit='1',stomp='1',hurt='1',splash='1',croak='1',flap='1',growl='1',roar='1',swing='1',win='1',bolt='1'); RE=dict(leap='jump',grab='ledge',swing='tool'); NOW=('spring','spit')
def play(d,t0,L,step,foot=None,nth=1,only=0):
    E=[e for e in log(d) if t0<=e[0]<t0+L]; c=['R5']; P=None; now=t0; c+=['P%d'%E[0][5],'V%d'%E[0][6],'D9']; ns=0
    for e in E:
        if e[0]>now: c.append('W%.3f'%(e[0]-now)); now=now+int((e[0]-now)*22050+31)//32*32/22050
        if (e[5],e[6])!=P: P=(e[5],e[6]); c+=['P%d'%e[5],'V%d'%e[6]]
        n=name(*e[1:5]); v=e[2]/NV.get(IDS[e[1]],1)
        if only and n!='step': continue
        if n=='step' and foot is not None:
            ns+=1
            if foot and ns%nth==0: c+=['@%.4f'%(.85+.3*(ns//nth%2)),'1'+foot]
            continue
        if n in NOW: c+=['@%.3f'%(v*.3),'N%d'%e[1]]
        elif n=='step': c+=['@%.4f'%(v*10**(step/20)),'B'+('s%d'%e[5] if e[5]<8 else 'step')]
        else: c+=['@%.3f'%v,SET[n]+RE.get(n,n)]
    return run(*c,'W%.2f'%(t0+L-now+1))
PL=[(1,17,'Overgrown decks','Running, jumping, a crate and a coin.'),(4,19,'Flooded decks','Coins, a fuse and an explosion, falls and wings.'),(8,12,'Furnace decks','Doors, a sliding block, steam and a big creature.'),(3,21,'A boss fight','Shots, roars and the boss blowing up.')]
NM=dict(jump=['Suit cloth','Puff of air','Breath','Soft note'],land=['Boot scuff','Suit settles','Scuff and cloth'],ledge=['Glove on metal','Light clink','Cloth'],line=['Rope creaks','Rope slides','Both'],hurt=['Visor and air leak','Gasp','Suit warning','Static','Visor and gasp'],hit=['Slap','Shell cracks','Squelch','Zap'],stomp=['Squash','Pop','Crunch'],bolt=['Zip','Round','Hot air'],splash=['Plunge','Big splash','Gentle','Deep bubbles'],croak=['Two croaks','Chirps','Wet pop','Rattle','Bark','Breath'],friend=['Coo','Chirp','Purr'],flap=['Leather','Insect','Soft air'],cloth=['Snap open','Silk','Heavy cloth'],growl=['Low throat','Wet snarl','Rasping breath','Clicking','Strange moan'],roar=['Huge throat','Two throats','Screech','Like a whale','Rattling'],tool=['Pry bar','Cutting beam','Old pipe','Cargo hook'],win=['Bright','Warm'],rope=['New'],hook=['New'],fuse=['New'],drop=['New'],pour=['New'])
PLACE=dict(splash=1,croak=0,friend=0,flap=1,growl=2,roar=4,hurt=2,pour=1,drop=1)
L=[r for r in recipes() if r['id'] in NM and r['v'][0]!='B' and r['v'][0]!='C']
def one(j):
    r,v=j; i=r['id']; c=['R%d'%(len(i)*7+3),'P%d'%PLACE.get(i,0),'V255','D9','W.5']; t=1.7 if i in('roar','win','splash','growl','pour') else 1.2
    if i=='fuse': 
        for q in range(12): c+=['1fuse','W.14']
    elif i in('flap',):
        for q in range(4): c+=[v+i,'W.24']
    else: c+=[v+i]
    return mp3(loud(run(*c,'W%g'%t)))
J=[(r,v) for r in L for v in r['v']]
if __name__=='__main__':
    with ThreadPoolExecutor(6) as X:
        A={(r['id'],v):a for (r,v),a in zip(J,X.map(one,J))}; Q={(d,s):X.submit(play,d,t,14,s) for d,t,_,_ in PL for s in(-8,-14)}; D=[]
        for d,t,n,w in PL:
            xs=[Q[d,s].result() for s in(-8,-14)]; print(n,*['loudest %.1f usual %.1f'%(lev(x),10*np.log10((aw(x)**2).mean())) for x in xs]); D.append(dict(id='play%d'%d,n=n,d=w,g='In play',p=pic('%s/run/%d.ppm'%(W,d)) if d!=3 else '',a=[mp3(loud(x)) for x in xs],o=['Steps quiet','Steps faint']))
    for r in L: D.append(dict(id=r['id'],n=r['n'],g=r['grp'],a=[A[r['id'],v] for v in r['v']],o=NM[r['id']],**(dict(q=[pic(W+'/../tool%d.png'%k) for k in(1,2,3,4)]) if r['id']=='tool' else {})))
    open(sys.argv[2],'w').write(open(H+'/fol_page2.html').read().replace('/*DATA*/',json.dumps(D))); print(os.path.getsize(sys.argv[2])//1024,'KB',len(L),'sounds')
