from title_kit import *
# ---------------------------------------------------------------- sky
SKY=ramp('070a1e','0a0f2a','0f1638','161f49','202a5a','2e366a','42427a','5a4e86','74588a')
MX,MY,MR=100,17,12
def sky(x,y):
    f=y/46*7.4+ (smooth(x,y*2.2,17,3)-.5)*1.5
    d=((x-MX)**2+(y-MY)**2)**.5
    f+=max(0,(34-d)/34)**1.5*4.2
    return st(SKY,f)
fill(np.array([[y<54 for x in range(W)] for y in range(H)]),sky)
for x,y,k in ((5,4,2),(17,9,1),(27,3,0),(38,12,1),(9,17,0),(22,20,1),(56,5,2),(63,14,0),(71,4,1),(80,9,0),(76,18,1),(121,5,1),(124,15,0),(118,28,1),(3,27,1),(31,25,0),(47,2,0),(33,16,0),(13,30,0),(86,2,1),(67,9,0)):
    px(x,y,('5a6aa0','a8b8e0','ffffff')[k])
    if k==2:
        for a,b in ((1,0),(-1,0),(0,1),(0,-1)): px(x+a,y+b,'4c5c98')
# moon: a ball, lit from the upper left, seas and craters
MO=ramp('8890a8','a8b0c0','c8ccd0','e4e4dc','f8f6e8','ffffff')
for y in range(H):
    for x in range(W):
        d=((x-MX)**2+(y-MY)**2)**.5
        if d>MR+.3: continue
        f=3.9-(x-MX+y-MY)*.085-(d/MR)**4*1.0
        for a,b,r,k in ((-4,-3,3.4,1.1),(2,-6,2.3,.8),(4,2,4.2,1.2),(-3,5,2.6,1),(7,-3,1.6,.9),(-8,1,1.5,.8),(1,9,1.5,.7)):
            q=((x-MX-a)**2+(y-MY-b)**2)**.5
            if q<r: f-=k
            elif q<r+1 and (x-MX-a)+(y-MY-b)>0: f+=.6
        px(x,y,st(MO,f))
# clouds: long banks, the side to the moon silver, the belly dark violet
CL=ramp('1c2450','2a3264','424a80','6a74a4','a4aecc','dce2ee')
for cx,cy,w,h,s in ((112,25,30,4.5,1),(82,29,18,3,2),(14,13,20,3.2,5),(40,30,24,3.5,7),(4,34,18,3,9)):
    for x in range(int(cx-w),int(cx+w)+1):
        u=(x-cx)/w; t=h*(1-u*u)**.5*(.55+.9*smooth(x,0,5,s)) if abs(u)<1 else 0
        b=h*.35*(1-u*u)
        for y in range(round(cy-t),round(cy+b)+1):
            k=(y-(cy-t))/(t+b+.01); near=max(0,1-((x-MX)**2+(y-MY)**2)**.5/52)
            f=(1-k)*2.2+near*3.2*(1 if k<.45 else .35)
            if y==round(cy-t): f+=.9+near
            if t>.7: px(x,y,st(CL,f))
# far country: two ridges and a wood
fill(mask([[(0,40),(8,36),(17,39),(26,34),(37,38),(50,36),(70,38),(88,35),(98,39),(108,34),(119,38),(127,35),(127,60),(0,60)]]),lambda x,y:hx('1c2350') if y<41 else hx('182044'))
G=lambda x: 47-3.4*np.exp(-((x-62)/40)**4)+ (1.2 if x<10 or x>119 else 0)     # height of the ground
def fir(x,b,h,c,l):
    for k in range(h):
        w=round((k%4)*.55+k*.23); 
        for i in range(-w,w+1): px(x+i,b-h+k,l if i>w-1 and k%4>1 else c)
for x,b,h in ((2,46,11),(7,47,14),(13,46,9),(18,46,12),(23,46,8),(108,45,8),(112,47,13),(117,46,9),(121,47,15),(126,47,11)): fir(x,b,h,'0c1230','26346a')
