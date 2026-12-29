import sys,os,pickle; sys.path.insert(0,os.path.expanduser('~/thumby-color/mote/games/ulfheim/design')); os.chdir(sys.path[0]); from clan2 import *; from concurrent.futures import ProcessPoolExecutor as X
def go(n): return n,render(globals()[n](),scale=2.5,yaw=45 if n not in('storm','rune') else 14,W=130,H=150,ss=3).crop()
if __name__=='__main__':
    with X(4) as x: pickle.dump(dict(x.map(go,'bolt chain mortar frost flame storm rifle rune'.split(),chunksize=1)),open(os.environ['SP']+'/h2/w.pkl','wb'))
