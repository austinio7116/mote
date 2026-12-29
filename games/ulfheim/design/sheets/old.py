import sys,os,pickle; sys.path.insert(0,os.path.expanduser('~/thumby-color/mote/games/ulfheim/design')); os.chdir(sys.path[0]); from big import *; from concurrent.futures import ProcessPoolExecutor as X
J=dict(imp=(lambda:imp(0,0),2.4,.47),brute=(lambda:brute(0,'cleaver'),2.4,.58),wagon=(lambda:wagon(0),2.4,.54),dread=(lambda:dread(0),2,.64),titan=(lambda:titan(0),1.25,.9))
def go(j): n,k=j; f,b,s=J[n]; s=b if k=='X' else s; return n+k,render(f(),scale=s,yaw=dict(X=28,F=14,R=50,B=164)[k],W=150 if k=='X' else int(118*s),H=165 if k=='X' else int(135*s),ss=3).crop()
if __name__=='__main__':
    with X(10) as x: pickle.dump(dict(x.map(go,[(n,k) for k in 'XF' for n in J],chunksize=1)),open(os.environ['SP']+'/h2/old.pkl','wb'))
