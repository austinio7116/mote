"""every stone, at play size, set in gold, tiny, and large, with the light turning.  python3 gen_stones.py
The great ones are traced (trace.py, domes.py); the ones on the board are drawn with a few bold facets (tiny.py)."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); os.chdir(os.path.dirname(os.path.abspath(__file__)))
import st; from st import *; from multiprocessing import Pool; from tiny import tiny, any_, crisp
ORD=['Amber','Garnet','Peridot','Turquoise','Lapis lazuli','Sapphire','Moonstone','Ruby','Jade','Pearl','Black opal','Rose quartz','Malachite',"Tiger's eye",'Diamond','Aquamarine','Topaz','Amethyst','Emerald','Fire opal','Labradorite','Star sapphire','Fire agate','Tourmaline']; NF=8; OUT=os.environ.get('STONES','..')
def gold(ph,q=16,w=15):
    """the setting: a gold ring, lit from the upper left, a bright spot running round it, four claws"""
    m=w*q; y,x=np.mgrid[0:m,0:m]; x=(x+.5)/q-w/2; y=(y+.5)/q-w/2; r=np.hypot(x,y); a=np.arctan2(y,x); A=np.clip((7.35-r)*q*.5+.5,0,1); h=np.clip(1-((r-6.35)/1.0)**2,0,1)**.5; s=np.sign(6.35-r)*np.sqrt(1-h*h+1e-6); l=.5+.40*(np.cos(a+2.25))*(-s)*1.1+.18*h; l=l+.75*np.exp(-((np.angle(np.exp(1j*(a-TAU*ph+2.3))))/.34)**2)*h; t=np.clip(l,0,1); c=cr([(0,(84,30,16)),(.30,(170,88,18)),(.55,(240,172,48)),(.78,(255,226,120)),(1,(255,255,236))],t); c=np.where((r<5.5)[...,None],np.array([52,18,30.]),c); c=np.where((r>7.0)[...,None],np.array([70,26,20.]),c); return Image.fromarray(np.dstack([c,A*255]).clip(0,255).astype(np.uint8),'RGBA').resize((w,w),Image.BOX)
def cell(n,r,w,ph,bez=0):
    if w>20: return any_(n,w,r,ph/NF,4,hr=.9)
    if not bez: return tiny(n,w,r,ph/NF,hr=.9)
    z=gold(ph/NF); z.alpha_composite(tiny(n,w,r,ph/NF,hr=.35,rk=.8)); d=np.asarray(z).copy()
    for a in (.785,2.356,3.927,5.498): X,Y=7+math.cos(a)*5.1,7+math.sin(a)*5.1; X,Y=int(round(X)),int(round(Y)); d[Y,X]=(255,240,170,255)
    return Image.fromarray(d)
def pal(im,n=250):
    a=np.asarray(im).copy(); m=a[...,3]>=118; flat_=Image.fromarray(a[m][:,:3].reshape(1,-1,3)); q=np.asarray(flat_.quantize(n,Image.Quantize.MEDIANCUT if n>200 else Image.Quantize.MAXCOVERAGE,3,dither=Image.Dither.NONE).convert('RGB')).reshape(-1,3); o=np.zeros_like(a); o[m]=np.column_stack([q,np.full(len(q),255)]); return Image.fromarray(o)
def one(i):
    n=ORD[i]; A=Image.new('RGBA',(15*NF,15)); B=A.copy(); C=Image.new('RGBA',(56*NF,56)); M=cell(n,5.25,11,0)
    for f in range(NF): A.paste(cell(n,7.3,15,f),(15*f,0)); B.paste(cell(n,5.2,15,f,1),(15*f,0)); C.paste(cell(n,27.3,56,f),(56*f,0))
    pal(C).save(OUT+f'/big{i:02d}.png'); return A,B,M
if __name__=='__main__':
    with Pool(10) as p: R=p.map(one,range(24),1)
    G=Image.new('RGBA',(15*NF,15*24)); H=G.copy(); T=Image.new('RGBA',(11*24,11))
    for i,(a,b,m) in enumerate(R): G.paste(a,(0,15*i)); H.paste(b,(0,15*i)); T.paste(m,(11*i,0))
    pal(G).save(OUT+'/gems.png'); pal(H).save(OUT+'/sets.png'); pal(T).save(OUT+'/mini.png')
