"""What belongs to the Herald, the Grasper and the Viper besides themselves: falling bones, the calling things, the rewards.
A weapon is drawn once, along its handle: u from the grip to the head, v across; small, large, in the hand slanted and upright."""
from PIL import Image
from flesh import *
import howler
def frame(kind):
    """canvas, place of (u,v), scale"""
    g,(w,h),k,up=dict(small=((2.5,13.5),(16,16),.70,0),big=((5.5,26.5),(32,32),1.45,0),slant=((3,16),(20,20),.88,0),upright=((9,22),(20,26),.88,1))[kind]
    c=Clay(w,h)
    P=(lambda u,v:(g[0]+v*k,g[1]-u*k)) if up else (lambda u,v:(g[0]+(u+v)*.7071*k,g[1]-(u-v)*.7071*k))
    return c,P,k
def pick(kind):
    c,P,k=frame(kind); H=lambda L,r,col,l=0,sh=0: c.horn([P(*q) for q in L],r*k,col,l,sh)
    c.mass([[(*P(-3,0),1.25*k),(*P(8,.5),1.1*k),(*P(19,0),1.4*k)]],'dirt',.15,shade=0)
    H([(18,-1),(19.5,-5),(16.5,-9.2),(12.5,-10.8)],2.1,'void',.42); H([(18,1),(19.5,5),(16.5,9.2),(12.5,10.8)],2.1,'void',.30)
    H([(16.8,-2),(17.6,-5),(15,-8)],.9,'rift',.35); H([(16.8,2),(17.6,5),(15,8)],.9,'rift',.25)
    c.mass([[(*P(18.5,0),2.3*k)]],'rift',.25,shade=0)
    c.claw(*P(20,0),(-1.57 if kind=='upright' else -.785),3.2*k,1.2*k,.2,'bone',.1)
    return c.im()
def sickle(kind):
    c,P,k=frame(kind); q=.88 if kind=='big' else 1; P0=P; P=lambda u,v:P0(u*q,v*q); H=lambda L,r,col,l=0,sh=0: c.horn([P(*z) for z in L],r*k*q,col,l,sh)
    c.mass([[(*P(-3,0),1.2*k),(*P(4,-.4),1.05*k),(*P(11,0),1.35*k)]],'scale',.22,shade=0)
    up=-1.57 if kind=='upright' else -.785
    for u,v,a in((15.5,-6.6,-1.0),(20.2,-3.6,-.35),(21.8,1.6,.35)): c.claw(*P(u,v),up+a,3*k*q,1.1*k,.3,'flame',-.2)
    H([(9.5,-1),(14,-4.6),(19,-2.8),(20.6,2),(18,6.6),(13,8.6)],3.7,'flame',-.25)
    H([(10.5,-.6),(14.2,-2.6),(17.4,-1.2),(18.4,2),(16.4,6),(12.6,8.4)],1.9,'flame',.4)
    c.mass([[(*P(9.4,-2.6),1.4*k),(*P(9.8,2.4),1.3*k)]],'bone',.12,shade=0); c.claw(*P(9.8,2.4),up+2.2,3.2*k,1.1*k,.4,'bone',.1)
    return c.im()
PICK_BIG='pick'; SICKLE_BIG='sickle'
def small(n): return globals()[n]('small')
def horn_item():
    c=Clay(16,16); c.horn([(12.4,4.4),(12,8.6),(8.8,11.8),(4.6,11.4),(2,7.4)],3.1,'bone',.05,0)
    c.mass([[(9.6,4,1.3),(12.4,3,1.6),(14.4,3.4,1.0)]],'bone',.25,shade=0); c.fill([(10.4,3.2),(12.4,2.4),(13.8,3),(12,4)],'2a0c10')
    c.fill([(10.4,8),(13.6,9.6),(13,10.8),(9.8,9.2)],'6a160a'); c.fill([(6,9.6),(7.4,9.8),(6.6,13),(5.4,12.6)],'6a160a'); c.fill([(11,8.2),(12,8.7)],'c83418'); c.fill([(6.2,10),(6.2,11)],'c83418'); return c.im()
def cloak_item():
    c=Clay(16,16); c.mass([[(8,5,3.2),(8,9,4.6),(8,11.6,5.2)]],'wing',.1,shade=0)
    c.fill([(2,15),(3.5,12.5),(5,15)],'000000') if 0 else None
    for x,y in((3.6,12.6),(8,13.2),(12.3,12.6)): c.claw(x,y,1.57,2.6,1.6,.2,'wing',.0)
    c.mass([[(5,4,.8),(4.6,8,.8),(4,12,.6)],[(8.4,5,.8),(8.6,9,.8),(8.4,13,.6)],[(11.4,4,.8),(12,8,.7),(12.4,11.5,.6)]],'wing',.5,shade=0)
    c.horn([(8,5.4),(4.6,5),(2.4,2.2)],1.7,'bone',.15,0); c.horn([(8,5.4),(11.4,5),(13.6,2.2)],1.7,'bone',.05,0); c.mass([[(8,5.4,1.7)]],'bone',.2,shade=0); return c.im()
def idol_item():
    c=Clay(16,16); c.mass([[(4,13.8,1.4),(8,13.6,1.9),(12,13.8,1.4)]],'void',.3,shade=0); c.mass([[(5.4,6.4,3),(10.6,6.4,3)],[(6,9.6,3),(10,9.6,3)]],'void',.42,shade=0)
    c.horn([(4.4,5),(2.4,3.4),(2.6,.8)],1.6,'void',.4,0); c.horn([(11.6,5),(13.6,3.4),(13.4,.8)],1.6,'void',.25,0)
    c.fill([(4,9),(12,9),(10.4,12),(5.6,12)],'040508')
    for x,l in((5.2,2.6),(7.4,1.8),(10.4,2.8)): c.claw(x,8.8,1.57,l,.8,.1,'lite',.3)
    c.fill([(4.6,6),(6.4,6.8)],'98ec44'); c.fill([(9.8,6.8),(11.6,6)],'98ec44'); c.fill([(8.4,2.6),(7.6,4.4),(8.6,5.8),(8,7.6)],'48b82c'); c.fill([(8.4,4),(8.4,5)],'e8ffb0'); return c.im()
def crown_item():
    c=Clay(16,16)
    for x,l,b in((2.8,6.6,.3),(5.4,8.6,.15),(8.2,10.2,0),(10.9,8.6,-.15),(13.4,6.6,-.3)): c.claw(x,11.4,-1.57+(x-8)*.05,l,1.5,b,'bone',.05)
    c.mass([[(2.6,12,1.8),(8,13.2,2.0),(13.4,12,1.8)]],'scale',.35,shade=0)
    for x,y in((4.6,12.6),(8,13.2),(11.4,12.6)): c.mass([[(x,y,1.05)]],'flame',.2,shade=0)
    return c.im()
def ring(r,bright):
    """where a bone will fall: a violet rim that opens on the ground"""
    im=Image.new('RGBA',(16,8),(0,0,0,0)); p=im.load()
    for y in range(8):
        for x in range(16):
            d=((x-7.5)/r)**2+((y-4)/(r*.42))**2
            if d<1: p[x,y]=(16,8,24,255) if d<.5 else ((0xe8,0xb8,0xff,255) if bright and y<4 else (0xa0,0x60,0xe8,255) if bright else (0x60,0x38,0x98,255))
    return im
def bone1():
    c=Clay(16,24); c.horn([(6,3.4),(9.6,8),(9,15),(6.6,22)],2.7,'lite',.1,0); c.mass([[(4.6,2.8,1.7)],[(8,2.4,1.5)]],'lite',.2,shade=0); c.claw(10.6,9,.5,3.6,1.2,.6,'lite',.1); return c.im()
def bone2():
    c=Clay(16,24); c.horn([(9,5),(6.6,11),(7.2,16),(9.4,22)],2.2,'lite',.1,0); c.mass([[(7.6,4,2.6)]],'lite',.15,shade=0); c.claw(5.4,3.6,3.3,3.4,1.2,.5,'lite',.2); c.claw(10,3.6,-.2,3.6,1.2,-.5,'lite',.0); return c.im()
HORN,CLOAK,IDOL,CROWN=horn_item(),cloak_item(),idol_item(),crown_item()
_f=Image.new('RGBA',(160,24),(0,0,0,0))
for i,m in enumerate(howler.FX): _f.paste(m,(i*16,0))
for i,m in enumerate((ring(4.6,0),ring(7,1),ring(7,0))): _f.paste(m,(80+16*i,0))
_f.paste(bone1(),(128,0)); _f.paste(bone2(),(144,0)); FX=[_f]
if __name__=='__main__':
    L=[HORN,CLOAK,IDOL,CROWN]+[f(k) for f in(pick,sickle) for k in('small','big','slant','upright')]
    o=Image.new('RGB',(1400,560),(52,60,96)); x=6
    for m in L[:4]: b=m.resize((m.width*8,m.height*8),0); o.paste(b,(x,6),b); o.paste(m,(x,140),m); x+=136
    b=_f.resize((160*5,24*5),0); o.paste(b,(560,6),b)
    x=6
    for m in L[4:]: b=m.resize((m.width*7,m.height*7),0); o.paste(b,(x,200),b); o.paste(m,(x,440),m); x+=b.width+8
    o.save('/tmp/claude-1000/s/831594049805/scratchpad/tm_things.png')
