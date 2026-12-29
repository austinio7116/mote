import sys,os,pickle; sys.path.insert(0,os.path.expanduser('~/thumby-color/mote/games/ulfheim/design')); os.chdir(sys.path[0]); from arms2 import *; import numpy as np; from concurrent.futures import ProcessPoolExecutor as X
def go(j): n,k=j; s=2.5 if k=='X' else .72; return n+k,render(globals()[n](),scale=s,yaw=TURN.get(n,45),W=int(58*s),H=int(66*s),ss=3 if k=='X' else 4).crop()
if __name__=='__main__':
    p=os.environ['SP']+'/h2/a.pkl'; D=pickle.load(open(p,'rb')) if os.path.exists(p) else {}
    with X(12) as x: D.update(x.map(go,[(n,k) for k in 'XF' for n in (sys.argv[1:] or NEW)],chunksize=1))
    pickle.dump(D,open(p,'wb')); W=6*150; o=np.zeros((3*180,W,3)); o[:]=(52,68,104)
    for i,k in enumerate(NEW):
        for q,x,y in ((D[k+'X'],i%6*150+4,i//6*180+176-D[k+'X'].h),(D[k+'F'],i%6*150+116,i//6*180+2)): r=o[y:y+q.h,x:x+q.w]; a=q.a[:r.shape[0],:r.shape[1]]; r[a]=q.c[:r.shape[0],:r.shape[1]][a]
    from PIL import Image; Image.fromarray(o.clip(0,255).astype('uint8')).resize((W*2,1080),0).save(os.environ['SP']+'/h2/a.png')
