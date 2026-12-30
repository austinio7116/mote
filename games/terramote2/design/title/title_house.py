from title_sky import *
GY=47
RO=ramp('1c0c20','3a1226','60182a','8c2430','b83c38','dc6a4c','f0a078')       # tiles
SM=ramp('d8c8dc')                                                            # moon edge on tiles
SN=ramp('14121e','241f30','383348','504c64','6e6c88','9496b0','c4cce0')       # stone
WD=ramp('1c0e14','341a1a','542c20','7c4426','a46630','cc9048','ecc070')       # timber
WN=ramp('a83c14','e07420','fca838','ffd468','fff4b4')                         # lit glass
def tiles(m,f0,right=0,tilt=0):
    """rows of tiles; right: the plane turned to the moon"""
    def fn(x,y):
        r=(y+int(x*tilt))%3; o=((y+int(x*tilt))//3)%2*2; f=f0+(.9 if r==0 else 0 if r==1 else -1)
        if (x+o)%4==0 and r: f-=.8
        return st(RO,f+(rnd(x//4,y//3,4)-.5)*.9)
    fill(m,fn)
def stone(x0,y0,x1,y1,f0):
    for y in range(y0,y1+1):
        for x in range(x0,x1+1):
            j=(y-y0)//3; o=j%2*3; r=(y-y0)%3; q=(x+o)%6
            f=f0+(rnd((x+o)//6,j,7)-.5)*1.5+(.7 if r==0 and q else 0)-(1.5 if r==2 or q==0 else 0)
            u=(x-x0)/max(1,x1-x0); f+= -0.9+1.5*u
            px(x,y,st(SN,f))
        px(x1,y,SN[5] if (y-y0)%3<2 else SN[3])
def timber(x0,y0,x1,y1,f0):
    for y in range(y0,y1+1):
        for x in range(x0,x1+1):
            f=f0+(-1.1 if (y-y0)%3==2 else .3 if (y-y0)%3==0 else 0)+(rnd(x//5,(y-y0)//3,9)-.5)*.8+(x-x0)/max(1,x1-x0)*.8-.4
            px(x,y,st(WD,f))
def beam(pts,c='cc9048',s='341a1a'):
    for (x0,y0),(x1,y1) in pts:
        n=max(abs(x1-x0),abs(y1-y0),1)
        for k in range(n+1): px(x0+(x1-x0)*k/n,y0+(y1-y0)*k/n,c)
def win(x,y,w,h,tag,arch=0,br=0,bars=1):
    """a lit window: brightest low in the middle where the lamp stands, frame, sill, a bar"""
    for j in range(h):
        for i in range(w):
            if arch and j==0 and i in(0,w-1) and w>2: continue
            d=((i-(w-1)/2)**2/(w*.5)**2+(j-h*.62)**2/(h*.62)**2)**.5
            px(x+i,y+j,st(WN,3.9+br-d*2.3),tag)
    if bars and w>=3:
        for j in range(h): px(x+w//2,y+j,'7c3818')
        if w>=5: 
            for i in range(w): px(x+i,y+h//2-1,'7c3818')
    for i in range(-1,w+1): px(x+i,y+h,'ecc070' if i<w else 'a46630')
def gable(ax,ay,x0,x1,ey,wall,th=3):
    """end wall under two slopes; ax,ay the tip; x0,x1,ey the eaves"""
    h=ey-ay
    for y in range(ay,ey+1):
        a=ax-(ax-x0)*(y-ay)/h; b=ax+(x1-ax)*(y-ay)/h
        for x in range(round(a),round(b)+1):
            inn=min(x-a,b-x)
            if inn>th and y>ay+th: 
                f=wall+(-1.1 if y%3==2 else .3 if y%3==0 else 0); px(x,y,st(WD,f-(1.4 if inn<th+1.3 else 0)))
            else:
                L=x<ax; e=x-a if L else b-x
                f=(2.5 if L else 3.7)+(.8 if (y+int(e))%3==0 else -.6 if (y+int(e))%3==2 else 0)
                if e<1: f=3.6 if L else 0
                c=st(RO,f)
                if not L and e<1: c=hx('e8b8b4') if y%4 else hx('d07868')
                px(x,y,c)
    for x in range(round(ax-(ax-x0))+1,x1): 
        pass
def chimney(x,y0,y1,w=4):
    BR=ramp('2a1018','4a1c20','702c28','98443a','c87058')
    for y in range(y0,y1+1):
        for i in range(w):
            f=1.6+(-1 if y%2 and (i+y//2)%3==0 else 0)+(i==w-1)*1.8+(rnd(x+i,y,5)-.5)*.8+(-.8 if i==0 else 0); px(x+i,y,st(BR,f))
    for i in range(-1,w+1): px(x+i,y0,SN[5] if i<w else SN[6]); px(x+i,y0+1,SN[2])
# ---- glass house, far left
for y in range(35,GY):
    for x in range(16,31):
        t=30+abs(x-23)*.85
        if y<t+2: continue
        f=1.6+smooth(x,y,4,31)*2.2; c=st(ramp('16302c','24504a','3c7c58','74a860','ccd078'),f+(1 if y>42 else 0)); px(x,y,c,5)
for x in range(16,31):                                            # its thin roof
    t=round(30+abs(x-23)*.85); px(x,t,RO[5] if x>=23 else RO[4]); px(x,t+1,RO[2])
for x in (16,20,23,27): beam([((x,round(32+abs(x-23)*.85)),(x,GY))],'c4cce0' if x==16 else '9496b0')
beam([((16,40),(30,40))],'6e6c88')
for a,b,c in ((21,44,'2c6834'),(22,42,'58a044'),(24,43,'3c8038'),(25,42,'88c050'),(21,43,'58a044'),(25,44,'2c6834'),(22,43,'88c050'),(24,44,'58a044'),(24,41,'3c8038')): px(a,b,c)
# ---- long wing
timber(66,36,91,GY,2.4)
tiles(mask([[(63,36),(66,26),(92,26),(94,36)]]),3.0)
for x in range(66,92): px(x,25,'e8a898' if x>74 else RO[5]); 
for x in range(65,93): px(x,37,WD[0])
chimney(66,13,27,4)
for cx in (77,):                                                # dormers
    for y in range(29,36):
        for x in range(cx-3,cx+4): px(x,y,st(WD,2.2+(x-cx)*.15-(y%3==2)))
    win(cx-1,30,3,4,2)
    for k in range(6):
        px(cx-5+k,30-k,RO[4]); px(cx+5-k,30-k,'e8b0a0'); px(cx-5+k,31-k,RO[2]); px(cx+5-k,31-k,RO[3])
        for x in range(cx-4+k,cx+5-k): 
            if 30-k>=25 and k<5: px(x,29-k if k else 30,RO[2 if x<cx else 3]) if 29-k<28 else 0
for x,w,t in ((69,3,1),(75,3,4),(81,4,2)): win(x,40,w,5,t)
for x in (67,73,79,86): beam([((x,38),(x,GY))],WD[5]); 
# ---- end gable, against the moon
chimney(98,16,31,4)
stone(87,33,100,GY,2.7)
gable(93,20,83,104,33,2.6)
win(91,27,5,5,3,1); win(90,38,3,6,1,1); win(95,38,3,6,4,1)
# ---- hall
timber(45,32,66,GY,2.6)
gable(55,17,41,70,32,2.9)
win(52,23,7,7,2,1,.3)
for x in (46,51,57,63): beam([((x,34),(x,GY))],WD[5]); 
for x in (47,53,59): win(x,37,4,8,(1,4,2)[x%3],1,.4,1)
# balcony across the hall
for x in range(43,69): px(x,33,WD[6]); px(x,34,WD[2]); px(x,35,WD[0])
for x in range(43,69):
    px(x,30,WD[5])
    if x%2: px(x,31,WD[4]); px(x,32,WD[3])
# ---- tower
stone(30,18,43,GY,2.7)
for y in range(16,25):                                            # the wide lantern room
    for x in range(28,46): px(x,y,st(WD,2.6-(y%3==2)))
for x in (30,35,40): win(x,17,4,6,(1,2,4)[x%3],1,.8,0)
for x in (28,29,34,39,44): beam([((x,16),(x,24))],WD[5] if x>28 else WD[3])
beam([((45,16),(45,24))],'c4cce0')
for x in range(27,47): px(x,25,SN[5] if x>30 else SN[4]); px(x,26,SN[2])
for i in range(3): px(28+i,27+i,SN[3]); px(45-i,27+i,SN[4])
tiles(mask([[(24,16),(36,0),(37,0),(49,16)]]),2.3)
for y in range(1,17):                                             # the plane turned to the moon, its edge
    w=round((16-0)*0+y*.78); x1=37+w
    for x in range(37+round(y*.18),x1): 
        r=y%3; px(x,y,st(RO,3.9+(.9 if r==0 else -.8 if r==2 else 0)-(.6 if (x+y//3*2)%4==0 and r else 0)))
    px(x1,y,'f0c0b8' if y%3 else 'd88878')
for x in range(24,50): px(x,17,RO[0])
px(36,0,SN[6]); px(36,1,SN[5])
win(35,30,3,5,3,1); win(35,39,3,5,1,1)
for y in range(27,48):                                            # shadow of the tower on the hall's side
    pass
# ground: a lit rim of grass, warm where windows stand
GR=ramp('0c1c20','16302a','245038','3c7844','70a850','b8d870')
warm=[(36,2),(48,1.6),(54,1.6),(60,1.6),(70,1),(76,1),(82,1.2),(91,1),(96,1),(22,1.5)]
for x in range(W):
    g=round(G(x)); 
    w=max([max(0,1-abs(x-a)/(b+1.6)) for a,b in warm]) if 14<x<104 else 0
    for k in range(4):
        f=3.1-k*1.0+(rnd(x,k,2)-.5)*1.2+(.8 if x>100 else 0)
        c=st(GR,f)
        if w>.34 and k<3: c=st(ramp('4c3a18','7c5a20','b88830','f0c850','fff0a0'),w*3.6-k*.9)
        px(x,g+k,c,1 if w>.34 and k<3 else 0)
    if rnd(x,9,1)>.55: px(x,g-1,st(GR,3.2+(x>100)) if w<.34 else 'd8c050')
# steps to the door between the hall and the wing
