"""every stone, at play size, set in gold, tiny, and large, with the light turning.  python3 gen_stones.py"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); os.chdir(os.path.dirname(os.path.abspath(__file__)))
import st; from st import *; from multiprocessing import Pool
ORD=['Amber','Garnet','Peridot','Turquoise','Lapis lazuli','Sapphire','Moonstone','Ruby','Jade','Pearl','Black opal','Rose quartz','Malachite',"Tiger's eye",'Diamond','Aquamarine','Topaz','Amethyst','Emerald','Fire opal','Labradorite','Star sapphire','Fire agate','Tourmaline']; NF=8
def cell(n,r,w,ph,bez=0):
    st.PH=ph/NF; z=Image.new('RGBA',(w*S,w*S),(0,0,0,0)); d=ImageDraw.Draw(z); c=w*S/2; g=ST[n][1](r,0)
    if bez:
        R_=lambda q,col,o=0: d.ellipse((c-q*S,c-q*S+o*S,c+q*S,c+q*S+o*S),fill=col)
        R_(7.45,(46,22,24,255)); R_(6.95,(176,104,30,255),.2); R_(6.75,(255,206,92,255),-.15)
        for k in range(12): a=k*TAU/12+.13; x,y=c+math.cos(a)*6.25*S,c+math.sin(a)*6.25*S; b=.5+.5*math.sin(TAU*(ph/NF)+k*2.1); d.ellipse((x-.75*S,y-.75*S,x+.75*S,y+.75*S),fill=mix((214,140,44),(255,252,214),b)+(255,))
        R_(5.5,(60,26,30,255))
    z.alpha_composite(g.crop((max(0,(g.width-w*S)//2),max(0,(g.height-w*S)//2),max(0,(g.width-w*S)//2)+min(g.width,w*S),max(0,(g.height-w*S)//2)+min(g.height,w*S))),(max(0,int(c-g.width/2)),max(0,int(c-g.height/2)))); return z.resize((w,w),Image.LANCZOS)
def pal(im,n=250):
    a=np.asarray(im).copy(); m=a[...,3]>=118; flat_=Image.fromarray(a[m][:,:3].reshape(1,-1,3)); q=np.asarray(flat_.quantize(n,Image.Quantize.MEDIANCUT if n>200 else Image.Quantize.MAXCOVERAGE,3,dither=Image.Dither.NONE).convert('RGB')).reshape(-1,3); o=np.zeros_like(a); o[m]=np.column_stack([q,np.full(len(q),255)]); return Image.fromarray(o)
def one(i):
    n=ORD[i]; A=Image.new('RGBA',(15*NF,15)); B=A.copy(); C=Image.new('RGBA',(56*NF,56)); M=cell(n,4.7,11,0)
    for f in range(NF): A.paste(cell(n,6.6,15,f),(15*f,0)); B.paste(cell(n,5.35,15,f,1),(15*f,0)); C.paste(cell(n,24.5,56,f),(56*f,0))
    pal(C).save(f'../big{i:02d}.png'); return A,B,M
if __name__=='__main__':
    with Pool(8) as p: R=p.map(one,range(24),1)
    G=Image.new('RGBA',(15*NF,15*24)); H=G.copy(); T=Image.new('RGBA',(11*24,11))
    for i,(a,b,m) in enumerate(R): G.paste(a,(0,15*i)); H.paste(b,(0,15*i)); T.paste(m,(11*i,0))
    pal(G).save('../gems.png'); pal(H).save('../sets.png'); pal(T).save('../mini.png')
