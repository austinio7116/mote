"""fol.py WORK : sets every new sound to its level, writes WORK/gains.txt, and says what each one is like (length, height, clicks)."""
import sys,os,re,subprocess; import numpy as np; from concurrent.futures import ThreadPoolExecutor
HERE=os.path.dirname(os.path.abspath(__file__)); W=sys.argv[1]; R=22050
IDS=re.search(r'enum \{ (S_STEP.*?), NSND',open(HERE+'/../src/sounds.inc').read())[1].replace('S_','').split(', ')
REC=os.environ.get('REC','recipes.txt')
def recipes():
    o=[]
    for l in open(os.path.join(HERE,REC)):
        if l[0]=='@': a=[x.strip() for x in l[1:].split('|')]; ns,nv=a[2].split(); o.append(dict(id=a[0],n=a[1],now=[IDS.index(x) for x in ns.split('+')],nv=float(nv),lev=float(a[3]),grp=a[4],v=[]))
        elif l[1:2]==' ' and l[0] in 'BC123456': o[-1]['v'].append(l[0])
    return o
def run(*c,exe='fb'):
    import threading; p='%s/t%d_%d.raw'%(W,abs(hash(c)),threading.get_ident()); r=subprocess.run([W+'/'+exe,p,os.path.join(HERE,REC),W+'/'+os.path.basename(REC).replace('recipes','gains'),*c],capture_output=True,text=True); assert r.returncode==0 and not r.stdout,(c[:6],r.stdout,r.stderr[-600:]); x=np.fromfile(p,np.int16)/32768.; os.remove(p); return x
def aw(y): N=len(y); y=np.concatenate([y,np.zeros(R)]); Y=np.fft.rfft(y); f=np.fft.rfftfreq(len(y),1/R); f2=f*f+1e-9; A=12194**2*f2*f2/((f2+20.6**2)*np.sqrt((f2+107.7**2)*(f2+737.9**2))*(f2+12194**2))*1.26; return np.fft.irfft(Y*A,len(y))[:N]
def lev(y,ms=60): z=aw(y)**2; n=int(R*ms/1000); return 10*np.log10(np.convolve(z,np.ones(n)/n,'valid').max()+1e-12)
if __name__=='__main__':
    L=recipes(); open(W+'/'+os.path.basename(REC).replace('recipes','gains'),'w').write('')
    J=[(r,v) for r in L for v in r['v']]
    def one(j): r,v=j; return lev(np.concatenate([run('X','R%d'%s,'Q3',v+r['id'],'W1.6') for s in (1,)]))
    with ThreadPoolExecutor(6) as X: G=list(X.map(one,J)); open(W+'/'+os.path.basename(REC).replace('recipes','gains'),'w').write(''.join('%s %s %.4f\n'%(r['id'],v,10**((r['lev']-g)/20)) for (r,v),g in zip(J,G)))
    def desc(j):
        r,v=j; now=v=='A'; x=run(*(['@%g'%r['nv'],'N%d'%r['now'][0]] if now else ['R3','Q8',v+r['id']]),'W1.6'); F=np.abs(np.fft.rfft(x))**2; f=np.fft.rfftfreq(len(x),1/R); c=np.cumsum(aw(x)**2); return '%6.1f dB  peak %.2f  half its sound by %3d ms, all by %4d ms  mid %5d Hz  above 5 kHz %2d%%'%(lev(x),abs(x).max(),1000*np.searchsorted(c,c[-1]*.5)/R,1000*np.searchsorted(c,c[-1]*.98)/R,f[np.searchsorted(np.cumsum(F),F.sum()*.5)],100*F[f>5000].sum()/F.sum())
    K=[(r,v) for r in L for v in ['A']+r['v']]
    with ThreadPoolExecutor(6) as X:
        for (r,v),d in zip(K,X.map(desc,K)): print('%-7s %s %s'%(r['id'],v,d))
