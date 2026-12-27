import sys,wave,base64,json,numpy as np
RAW,OUT,MC=sys.argv[1:4]; src=open(MC).read().split('# racket on ball')[0]; g={'__file__':MC}; sys.argv=['x',RAW]; exec(src,g); g['HERE']=OUT; clip=g['clip']
H=[('pros',4.051),('pros',7.852),('pros',11.733),('hitA',.479),('hitD',.584),('serves',61.186),('serves',.18),('serves',41.261),('serves',21.436),('serves',53.169),('serves',35.095),('serves1',.913),('serves1',2.604),('serves3',.105),('serves3',1.068),('serves3',5.742),('slices4',2.459),('slices4',3.966),('clay',119.463),('clay',31.553),('serves1',1.681),('serves1',4.53),('serves3',10.92),('serves3',14.033),('slices4',5.004),('slices4',.16),('clay',78.397),('clay',93.852),('clay',120.242),('serves',27.093),('clay',8.27),('clay',19.137),('slices4',1.392),('serves1',3.657)]
N=dict(pros='Two professionals rallying',hitA='Single hit',hitD='Single hit, second recording',serves='Big serve, outdoor court',serves1='Gentle serve',serves3='Firm serve',slices4='Slice shot',clay='Clay court match')
B=[('bounceF',2.37,'Hard court'),('bounceF',3.05,'Hard court'),('bounceD',.64,'Hard court'),('bounceC',1.71,'Hard court'),('bounceE',11.56,'Clay'),('bounceE',14.56,'Clay'),('bounceE',5.42,'Clay')]+[tuple(x) for x in json.loads(sys.stdin.read())]
used={('pros',4.051),('pros',7.852),('pros',11.733),('hitD',.584),('slices4',2.459),('slices4',.16),('serves1',.913),('serves',61.186),('serves',.18),('clay',8.27),('clay',19.137),('slices4',1.392),('serves1',3.657)}
k0={f:i for i,f in enumerate('pros hitD hitA slices4 serves1 serves3 clay serves'.split())}; H.sort(key=lambda h:k0[h[0]])
L=[]
def lev(w):
    x=np.frombuffer(wave.open(f'{OUT}/{w}.wav').readframes(10**6),np.uint8).astype(float)/128-1; e=np.sqrt((x[:1300]**2).mean()); x=x*min(.2/e,.92/np.abs(x).max()); p=f'{OUT}/{w}_l.wav'; o=wave.open(p,'wb'); o.setnchannels(1); o.setsampwidth(2); o.setframerate(22050); o.writeframes((x*32767).astype(np.int16).tobytes()); o.close(); return base64.b64encode(open(p,'rb').read()).decode()
for k,(f,t) in enumerate(H): clip('h%d'%k,f,t,.24 if f in('pros','hitA','hitD','clay') else .13,fade=.3,body=.3); L.append(dict(id=str(k+1),t='hit',n=N[f],u=(f,t) in used,a=lev('h%d'%k)))
for k,(f,t,n) in enumerate(B): clip('b%d'%k,f,t,.09,fade=.4); L.append(dict(id='B%d'%(k+1),t='bounce',n=n,u=k in(0,1,2,3,4,5,6),a=lev('b%d'%k)))
open('/tmp/volley_sounds.html','w').write(open(OUT+'/../page.html').read().replace('/*DATA*/',json.dumps(L)))
