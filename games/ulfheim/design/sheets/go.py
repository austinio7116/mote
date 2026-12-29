import sys,os,pickle; sys.path.insert(0,os.path.expanduser('~/thumby-color/mote/games/ulfheim/design')); os.chdir(sys.path[0]); from horde2 import *; from concurrent.futures import ProcessPoolExecutor as X
def go(j): n,k=j; f,sc=ALL[n]; big=k=='X'; s=2.4 if big else sc; return n+k,render(f(0. if big else .2),scale=s,yaw={'X':28,'F':14,'R':58,'B':164}[k],W=int(62*s),H=int(66*s),ss=3 if big else 4)
if __name__=='__main__':
    want=sys.argv[1:] or list(ALL)
    try: D=pickle.load(open(os.environ['SP']+'/h2/d.pkl','rb'))
    except Exception: D={}
    with X(11) as x: D.update(x.map(go,[(n,k) for k in 'XFRB' for n in want],chunksize=1))
    pickle.dump(D,open(os.environ['SP']+'/h2/d.pkl','wb')); W=4*154; n=list(ALL); o=np.zeros((3*184,W,3)); o[:]=(52,68,104)
    for i,k in enumerate(n):
        x0,y0=i%4*154,i//4*184
        for key,ox,oy in ((k+'X',0,0),(k+'F',2,146),(k+'R',50,146),(k+'B',98,146)):
            c=D[key]; h=min(c.h,o.shape[0]-(y0+oy)); a=c.a[:h]; q=o[y0+oy:y0+oy+h,x0+ox:x0+ox+c.w]; a=a[:,:q.shape[1]]; q[a]=c.c[:h][:,:q.shape[1]][a]
    from PIL import Image; Image.fromarray(o.clip(0,255).astype('uint8')).resize((W*2,3*368),0).save(os.environ['SP']+'/h2/s.png')
