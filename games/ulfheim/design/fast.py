# sculpt.render for figures of hundreds of parts: space is cut into cells, and in each cell only the parts that can be nearest there are asked. Same picture, much sooner.
import inspect,sculpt,numpy as np; from sculpt import *
CELL=5.
class Near:
    def __init__(s,fs): s.fs=fs; s.key={}; s.M=np.zeros((0,len(fs)),bool)
    def __call__(s,p,ids=False):
        q=np.floor(p/CELL).astype(np.int64)+4096; k=(q[:,0]<<26)|(q[:,1]<<13)|q[:,2]; u,inv=np.unique(k,return_inverse=True); new=[c for c in u.tolist() if c not in s.key]
        if new:
            n=np.array(new); c=(np.stack([n>>26,n>>13&8191,n&8191],1)-4096+.5)*CELL; D=np.stack([f(c) for f in s.fs],1); R=CELL*.867*1.5; m=D<=D.min(1,keepdims=True)+2*R
            for i,x in enumerate(new): s.key[x]=len(s.M)+i
            s.M=np.concatenate([s.M,m])
        cm=s.M[np.array([s.key[x] for x in u.tolist()])]; d=np.full(len(p),1e9); w=np.zeros(len(p),int); order=np.argsort(inv,kind='stable'); st=np.searchsorted(inv[order],np.arange(len(u)+1))
        for i in np.where(cm.any(0))[0]:
            I=np.concatenate([order[st[c]:st[c+1]] for c in np.where(cm[:,i])[0]]); e=s.fs[i](p[I]); b=e<d[I]; J=I[b]; d[J]=e[b]; w[J]=i
        return (d,w) if ids else d
src=inspect.getsource(sculpt.render); a=src.index('    def sd(p,ids=False):'); b=src.index('    e=math.radians(elev)')
G=dict(vars(sculpt)); G['Near']=Near; exec(src[:a]+'    near=Near(fs)\n    def sd(p,ids=False): return near(p@Ry,ids)\n'+src[b:],G); render=G['render']
