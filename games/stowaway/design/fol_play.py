"""Real moments of the game (WORK/run/<deck>.log, written by a copy of the game that logs its sounds) played with the sounds of now and the new ones."""
import sys,re,collections; from fol import *
CL=dict(boss='clink',breach='crack',ends='crack',foes='warn',foes2='latch',gear='latch',great='latch',lasers='latch',live='warn',move='clink',rings='clink',secrets='latch')
D=dict(STEP='step',JUMP='jump',LEAP='leap',LAND='land',GRAB='grab',SWING='swing',HIT='hit',BREAK='crate',BOOM='boom',COIN='coin',BIG='big',HURT='hurt',ROPE='rope',HOOK='hook',FUSE='fuse',MENU='choose',STOMP='stomp',WIN='win',ROAR='roar',SURGE='surge',GULP='gulp',HISS='steam',POUR='pour',SPLASH='splash',GLASS='glass',THUD='fall',SHOT='bolt',CLICK='warn',FLAME='flame',BOING='spring',CROAK='croak',SPIT='spit',FLAP='flap',GROWL='growl',SCRAPE='scrape')
NV=dict(STEP=.5,LAND=.6,GRAB=.8)
SRC={}
def name(i,v,f,l):
    k=IDS[i]; f0=f.split('.')[0]; t=SRC.setdefault(f,open(HERE+'/../src/'+f).read().split('\n')); line=t[l-1] if l<=len(t) else ''
    if k=='CLICK': return 'clink' if f0=='foes' and 'GUARD' in line else CL.get(f0,'warn')
    if k=='SPLASH' and v<.4: return 'drop'
    if k=='HISS' and f0=='foes' and 'JELLY' in line: return 'shock'
    if k=='SHOT' and f0=='lasers': return 'beam'
    if k=='GROWL' and f0 in('gear','lasers','breach'): return 'alarm'
    if k=='GRAB' and 'h.carry =' in line: return 'pick'
    if k=='MENU' and v<=.6: return 'no'
    return D[k]
def log(d): return [(float(a[1]),int(a[2]),float(a[3]),a[4],int(a[5]),int(a[6]),int(a[7])) for a in (l.split() for l in open('%s/run/%d.log'%(W,d)) if l.startswith('SFX'))]
def clip(d,t0,L,kind,vol=1):
    E=[e for e in log(d) if t0<=e[0]<t0+L]; c=['R5']; P=None; now=t0; c+=['P%d'%E[0][5],'V%d'%E[0][6],'D9']
    for e in E:
        if e[0]>now: c.append('W%.3f'%(e[0]-now)); now=now+int((e[0]-now)*22050+31)//32*32/22050
        if (e[5],e[6])!=P: P=(e[5],e[6]); c+=['P%d'%e[5],'V%d'%e[6]]
        n=name(*e[1:5])
        if kind=='A': c+=['@%.3f'%e[2],'N%d'%e[1]]
        else:
            if kind=='B' and n=='step' and e[5]<8: n='s%d'%e[5]
            c+=['@%.3f'%(vol*e[2]/NV.get(IDS[e[1]],1)),kind+n]
    return run(*c,'W%.2f'%(t0+L-now+1))
if __name__=='__main__':
    for p in range(12): x=run('P%d'%p,'V255','D12','W12'); z=aw(x); print('background',p,'mean %.1f dB, loudest moment %.1f'%(10*np.log10((z**2).mean()+1e-12),lev(x)))
    for d in (1,2,3,4,6,7,8,10,12,14):
        E=log(d); b=max(range(0,int(E[-1][0])-13),key=lambda t:len({e[1] for e in E if t<=e[0]<t+14})); S=collections.Counter(name(*e[1:5]) for e in E if b<=e[0]<b+14); print(d,'from',b,'place',E[len(E)//2][5],dict(S))
