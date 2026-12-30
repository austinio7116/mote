from title_house import *
# ---------------------------------------------------------------- the rock: earth, then stone, cracks lit from below
EA=ramp('120a14','1e1018','2e1820','442428','5c3430','7a4a38')
RK=ramp('08050c','100a14','1a1220','281c30','3a2a40','503c54')
GL=ramp('1c0610','3a0a14','64101a','981c18','cc3a14','f06c18','fcac30','fce470')      # firelight
T0=77                                                                                 # the rock's lower edge, about
def low(x): return T0+ (abs(x-64)/64)**2*9 + (smooth(x,0,9,21)-.5)*3
for x in range(W):
    g=round(G(x))+3
    for y in range(g,H):
        d=y-g
        f=2.6-d*.22+(smooth(x,y*1.3,5,11)-.5)*3+(.8 if rnd(x//3,y//2,12)>.86 else 0)
        c=st(EA,f) if d<9+smooth(x,1,8,13)*4 else st(RK,1.9+(smooth(x*.7,y*1.6,6,14)-.5)*3.4-(y-60)*.02)
        px(x,y,c)
for x,y in ((6,52),(10,56),(113,53),(119,57),(3,59),(124,52),(104,54),(16,53)):       # stones in the earth
    for a,b,k in ((0,0,'8a6a5c'),(1,0,'6c4c48'),(2,0,'5c3c40'),(0,1,'5c3c40'),(1,1,'442c34'),(2,1,'2e1820')): px(x+a,y+b,k)
# ---------------------------------------------------------------- the word, cut out of the rock
def R(x0,y0,x1,y1): return [(x0,y0),(x1,y0),(x1,y1),(x0,y1)]
L={ # 22 high, each with its own width
'D':([R(0,0,3,21),[(2,0),(6,0),(10,5),(10,16),(6,21),(2,21)]],[[(4,4),(5,4),(6,6),(6,15),(5,17),(4,17)]]),
'E':([R(0,0,3,21),R(0,0,9,3),R(0,9,7,12),R(0,18,9,21)],[]),
'M':([R(0,0,3,21),R(9,0,12,21),[(1,0),(4,0),(6,6),(8,0),(11,0),(11,6),(7,14),(5,14),(1,6)]],[]),
'O':([[(4,0),(6,0),(10,5),(10,16),(6,21),(4,21),(0,16),(0,5)]],[[(5,4),(6,6),(6,15),(5,17),(4,15),(4,6)]]),
'N':([R(0,0,3,21),R(7,0,10,21),[(1,0),(3,0),(9,14),(9,21),(7,20),(2,8)]],[]),
'S':([[(4,0),(9,0),(9,3),(5,3),(4,5),(4,7),(8,10),(10,13),(10,17),(6,21),(0,21),(0,18),(5,18),(6,16),(6,14),(2,11),(0,8),(0,4)]],[]),
'T':([R(0,0,10,3),R(3,0,7,21)],[]),
'A':([[(4,0),(7,0),(8,2),(11,21),(8,21),(7,16),(4,16),(3,21),(0,21),(3,2)]],[[(5,6),(6,6),(6,12),(5,12)]])}
WI={'D':11,'E':10,'M':13,'O':11,'N':11,'S':11,'T':11,'A':12}
Y0=53
m=np.zeros((H,W),bool); x=4; at=[]
for ch in 'DEMONSTEAD':
    a,h=L[ch]; wd=WI[ch]
    dy=(0,1,0,0,1,0,1,0,0,1)[len(at)]
    m|=mask([[(x+p,Y0+dy+q) for p,q in poly] for poly in a],[[(x+p,Y0+dy+q) for p,q in poly] for poly in h]); at.append((x,dy)); x+=wd+1

CH=[(at[1][0]+9,Y0+22),(at[5][0],Y0+21),(at[7][0]+9,Y0+1),(at[0][0],Y0),(at[4][0]+10,Y0+1),(at[2][0]+12,Y0+21),(at[6][0],Y0+4)]
for a,b in CH: m[b,a]=False                                                          # chips
# deep shadow round the letters, then thickness below (its under side catches the fire)
sh=np.zeros_like(m)
for a in (-2,-1,0,1,2):
    for b in (-1,0,1,2,3): sh|=np.roll(np.roll(m,a,1),b,0)
fill(sh&~m,lambda x,y:hx('0a050c'))
un=np.roll(m,1,0)&~m; un2=np.roll(m,2,0)&~m&~un
fill(un2,lambda x,y:st(GL,(1.2+(y-Y0)*.16)),6); fill(un,lambda x,y:st(GL,(1.6+(y-Y0)*.21)),6)
FA=ramp('241624','3a2838','544254','746478','9890a4','bcbccc','e0e8f0','ffffff')
FF=ramp('34101c','5c1a20','8c2c20','c04c20','ec8430','fcc058')
up,dn,lf,rt=[edge(m,*q) for q in ((0,-1),(0,1),(-1,0),(1,0))]
def face(x,y):
    h=(y-Y0)/22; n=(smooth(x,y,3,41)-.5)*1.3+(rnd(x,y,42)-.5)*.5
    f=5.2-h*3.7+n
    moon=(x/127)*.8
    if up[y,x]: f=6.6+moon-h*2.2
    elif rt[y,x]: f+=1.1+moon*.6
    elif lf[y,x]: f-=1.6
    fire=(h-.55)*7.2+n*.8
    if dn[y,x]: fire+=2.0
    if fire>.9 and not (up[y,x] and h<.6): return st(FF,fire)
    return st(FA,f)
fill(m,face)
fill(m&np.array([[y>Y0+13 for x in range(W)] for y in range(H)]),lambda x,y:tuple(C[y,x]),6)
CR=[[(0,5),(1,7),(1,8),(2,10)],[(1,14),(2,15),(4,15)],[(10,8),(10,10),(11,12)],[(9,3),(8,5),(9,7)],[(1,12),(2,13),(2,16),(3,17)],[(8,1),(7,2),(7,3)],[(5,8),(6,10),(5,12),(6,14)],[(2,6),(1,8),(2,9)],[(9,12),(9,14),(10,16)],[(1,3),(2,5),(1,7),(2,8)]]
for (x0,dy),pts in zip(at,CR):
    for (a,b),(c,d) in zip(pts,pts[1:]):
        n=max(abs(c-a),abs(d-b))
        for k in range(n+1):
            X=round(x0+a+(c-a)*k/n); Y=round(Y0+dy+b+(d-b)*k/n)
            if m[Y,X]: 
                px(X,Y,'2a1a28' if Y<Y0+12 else 'fca030',6 if Y>=Y0+12 else 0)
                if X+1<W and m[Y,X+1] and Y<Y0+12: px(X+1,Y,FA[6])
