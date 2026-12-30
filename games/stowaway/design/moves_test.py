"""Every move, played by script and measured: python3 design/moves_test.py"""
import subprocess,os,tempfile,re,sys
from concurrent.futures import ThreadPoolExecutor
H=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","..",".."))+"/"
def run(pos,keys,n=200,**e):
    d=tempfile.mkdtemp(); env=dict(os.environ,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',MOTE_AUTORUN='1',MOTE_DT_MS='16.667',MOTE_SHOT=d+'/o.ppm',MOTE_SHOT_FRAME=str(n),MOTE_KEYS=keys,BW_LOG='1',BW_POS=pos,BW_QUIET='1',BW_WORLD='0',BW_COURSE='1', BW_LAYOUT='0',**e)
    r=subprocess.run([H+'build_host/mote_host',H+'games/stowaway/build/Stowaway.so'],env=env,cwd=d,capture_output=True,text=True,timeout=50).stderr
    return [dict(zip(('t','x','y','vx','vy','st','gr','cr','he','co','bo','ro'),map(float,re.findall(r'-?\d+\.?\d*',l)))) for l in r.splitlines() if ' st ' in l]
T={
'tall jump':('6,10','rb:20-60',90,lambda L:f"rise {132-min(q['y'] for q in L):.1f}px of 12px tiles"),
'tap jump':('6,10','rb:20-22',90,lambda L:f"rise {132-min(q['y'] for q in L):.1f}px"),
'top speed':('2,10','right:10-50',50,lambda L:f"{max(q['vx'] for q in L):.0f}px/s; frames to 90%: {sum(1 for q in L if 1<q['vx']<83)}"),
'stop':('2,10','right:10-40',80,lambda L:f"slides {L[-1]['x']-L[40]['x']:.1f}px"),
'ledge 3 high':('15,10','right:15-75 rb:30-60',110,lambda L:f"end x{L[-1]['x']/12:.1f} y{L[-1]['y']/12:.1f} (want 8) states {sorted(set(int(q['st']) for q in L))}"),
'ladder up':('31,19','up:10-200',210,lambda L:f"end y{L[-1]['y']/12:.2f} (want 8) st{L[-1]['st']:.0f} gr{L[-1]['gr']:.0f}"),
'ladder down':('30,7','right:10-16 down:22-200',220,lambda L:f"end x{L[-1]['x']/12:.1f} y{L[-1]['y']/12:.2f} (want 20) st{L[-1]['st']:.0f}"),
'jump off ladder':('31,19','up:10-60 right:55-90 rb:60-80',62+60,lambda L:f"max x{max(q['x'] for q in L)/12:.1f} hearts{L[-1]['he']:.0f}"),
'gap of 4':('19,7','right:5-140 rb:36-60',100,lambda L:f"end x{L[-1]['x']/12:.1f} y{L[-1]['y']/12:.1f} (want 8) hearts{L[-1]['he']:.0f}"),
'crawl':('30,19','left:20-300 down:10-300',300,lambda L:f"end x{L[-1]['x']/12:.1f} (want <24) crouched frames {sum(q['cr'] for q in L):.0f}"),
'crawl, one thumb':('34,19','left:20-300',300,lambda L:f"end x{L[-1]['x']/12:.1f} (want <24) crouched frames {sum(q['cr'] for q in L):.0f}"),
'down at an edge':('19,7','right:5-34 down:70-120',130,lambda L:f"x{L[66]['x']/12:.2f} -> x{L[-1]['x']/12:.2f} y{L[-1]['y']/12:.2f} states {sorted(set(int(q['st']) for q in L))}"),
'bomb wall':('17,19','left:5-60 down:62-72 b:66-68 right:75-150 left:200-300',330,lambda L:f"end x{L[-1]['x']/12:.1f} (want <13) hearts{L[-1]['he']:.0f} bombs{L[-1]['bo']:.0f}"),
'rope up':('52,19','lb:10-12 up:40-190 rb:192-215 left:196-260',270,lambda L:f"top y{min(q['y'] for q in L)/12:.1f} end x{L[-1]['x']/12:.1f} y{L[-1]['y']/12:.1f} (want 11) ropes{L[-1]['ro']:.0f}"),
'rope down':('30,7','down:10-20 lb:14-16 right:40-46 down:60-170',200,lambda L:f"ropes{L[-1]['ro']:.0f} end x{L[-1]['x']/12:.1f} y{L[-1]['y']/12:.1f} states {sorted(set(int(q['st']) for q in L))}"),
'drop through':('35,9','down:10-30 rb:18-20',70,lambda L:f"end y{L[-1]['y']/12:.1f} (was 10)"),
'late jump (coyote)':('21,7','right:5-60 rb:24-50',60,lambda L:"; ".join(f"x{q['x']/12:.2f} gr{q['gr']:.0f} vy{q['vy']:.0f}" for q in L[21:28])),
'spikes':('22,7','right:5-20',80,lambda L:f"hearts{L[-1]['he']:.0f} (want 3)"),
}
def one(k):
    p,ks,n,f=T[k]
    try: return f'{k:20s} {f(run(p,ks,n))}'
    except Exception as e: return f'{k:20s} FAILED {e!r}'
with ThreadPoolExecutor(8) as ex: print('\n'.join(ex.map(one,T)))
