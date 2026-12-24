# Choices for the chosen crags: smaller sizes and other colours. Not used by the game. Needs SP=work-folder; writes crags.pkl and crags.png there.
import sys,os,pickle; SP=os.environ['SP']; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np; from rocks import *
def scat(n,gap,seed):
    r=np.random.RandomState(seed); P=np.zeros((0,2))
    for _ in range(n*60):
        p=r.rand(2)*G; q=(p-P+G/2)%G-G/2
        if (np.hypot(q[:,0],q[:,1])>gap).all(): P=np.vstack([P,p])
        if len(P)>=n: break
    return P,r
def field(k=1.,cap=None):      # height and stone; k=1, cap None is the rock that was picked
    P,r=scat(int(74/k/k),8.6*k,121); n=len(P); wx,wy=warp(1.2*k**.5,6*k,122); A=r.uniform(0,3,n)*k; B=r.uniform(.45,.7,n); C1=r.normal(0,.28,n); D1=r.normal(0,.28,n); t1=np.full((N,N),-99.); t2=t1.copy(); o=np.zeros((N,N),int)
    if cap: q=np.hypot(C1,D1); f=np.minimum(1,cap*B/q); C1=C1*f; D1=D1*f
    for i,(x,y) in enumerate(P):
        dx=(Xg+wx-x+G/2)%G-G/2; dy=(Yg+wy-y+G/2)%G-G/2; H=A[i]-np.hypot(dx,dy)*B[i]+dx*C1[i]+dy*D1[i]; w=H>t1; t2=np.where(w,t1,np.maximum(t2,H)); t1=np.where(w,H,t1); o[w]=i
    return t1,t1-t2,noise(28*k,123),r.choice([0,0,0,1],n)[o]
def crag(k):
    if k=='big': t,e,big,m=field(); f=1.
    elif k in (2,3): t,e,big,m=field(); I=(np.arange(N)*k)%N; q=np.ix_(I,I); t,e,big,m=t[q]/k,e[q]/k,big[q],m[q]; f=1/k          # the very same rock, two or three times over
    else: t,e,big,m=field(k,.8); f=k
    cl=np.clip(1-e/(.7*f**.6),0,1)*(big<.55); h=t*1.15-2.2*f**.6*cl+(noise(4*f**.6,124)-.5)*.5*f**.5; v=lit(h,.28,1.); v=v-np.clip(blur(v,2.2*f)-.55,0,1)*.9; return v+.03,m
RU=[hx('2a1630 4c2434 7c3a34 a8583c cc8050 e8ac74 f8d8a8'),hx('24182c 40282e 62403a 885e4a ae8464 d0ac86 ecd4b0')]
WG=hx('2a2230 463a3e 685a56 8c7c72 b0a08c d0c2a8 eee4cc'); NG=hx('20202c 3a3a44 5c5c62 807f82 a5a4a2 c8c7c0 eaeae0'); PG=hx('383440 625e66 8c8890 b0acae cecac6 e4e0d8 f8f6ee'); DG=hx('16161e 282830 40404a 5a5a62 787878 9c9c96 c8c8bc')
COL=dict(russet=RU,warmgrey=[WG,RU[1]],grey=[NG,NG],palegrey=[PG,PG],darkgrey=[DG,DG],greyrust=[NG,RU[0]])
if __name__=='__main__':
    from multiprocessing import Pool
    K=['big',.7,2,3]
    with Pool(4) as p: V=dict(zip(K,p.map(crag,K)))
    A={'s_%s'%n:down(*V[k],RU) for n,k in zip(('big','70','half','third'),K)}
    for c in COL: A['c_'+c]=down(*V[2],COL[c])
    v,m=V[2]; A['c_greyrust']=down(v,np.where(noise(15,131)+.12*(noise(3,132)-.5)>.70,1,0),[NG,RU[0]])
    pickle.dump(A,open(SP+'/crags.pkl','wb')); from PIL import Image; o=Image.new('RGB',(5*340,2*340))
    for i,k in enumerate(A): o.paste(Image.fromarray(A[k].clip(0,255).astype(np.uint8)).resize((336,336),0),(i%5*340,i//5*340))
    o.save(SP+'/crags.png')
