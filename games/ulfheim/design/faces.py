# Portraits for the row that says who comes next: made for 24 x 20 pixels, a few big shapes each. -> assets/faces.png, src/portraits.h
import os,sys; H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H); os.chdir(H)
from big import *; from horde2 import tri; from PIL import Image; from concurrent.futures import ProcessPoolExecutor as X
def L(): P=[]; return P,lambda m,f:P.append((m,f))
def f_imp():
    P,A=L(); A('hide',ell((0,9,0),(7.4,7.4,6)))
    for q in (-1,1): P.extend(horn([(q*5,11,0),(q*8.6,14,0),(q*11.4,18.6,0)],3.2,'hide',.4)); A('dark',ell((q*3,10,4.6),(2.9,2.6,1.6))); A('lamp',ell((q*3,10,5.8),(2.2,1.9,1.2)))
    A('dark',box((0,4.6,4.6),(5,1.7,1.6),.6)); [P.extend(horn([(q*3.6,3.6,6.4),(q*4,8,7)],1.6,'bone',.3)) for q in (-1,1)]; return P
def f_brute():
    P,A=L(); A('hide',ell((0,4,-3),(12,6,5))); A('hide',ell((0,11,1),(7,7.4,6))); A('iron',cut(ell((0,13.4,.6),(7.8,6.8,6.8)),box((0,9,2),(10,3.4,9),.2))); A('brass',box((0,12.8,6.4),(6.6,.8,1),.3)); P.extend(horn([(0,19,0),(0,22,0)],1.8,'steel'))
    for q in (-1,1): A('dark',ell((q*2.9,10,5.6),(2.4,1.6,1.4))); A('glow',ell((q*2.9,10,6.6),(1.8,1.1,1))); A('red',ell((q*9.4,5,0),(3.6,4,4))); P.extend(horn([(q*9.6,8,0),(q*10.6,12,0)],1.6,'steel'))
    A('hide',box((0,4.8,4.4),(5.8,2.4,3),1.4)); A('dark',box((0,6.4,7),(4.4,.8,1),.3)); [P.extend(horn([(q*3.8,5,7.6),(q*4.8,8,8.4),(q*4.6,11.6,8)],1.9,'bone',.3)) for q in (-1,1)]; return P
def f_wagon():
    P,A=L(); 
    for q in (-1,1): A('dark',cyl((q*8.4,7,-1),(q*11.6,7,-1),7,.8)); [A('steel',box((q*10.4,7+math.sin(a)*6.8,-1+math.cos(a)*6.8),(1.5,1,1),.3,(-math.degrees(a),0,0))) for a in np.arange(.2,6.3,.9)]
    A('red',box((0,8.4,1),(8,6.4,6),1.6)); A('red',box((0,15,-2),(5.6,3,4),1.2)); A('dark',box((0,15.6,1.6),(4,1.4,1.4),.4))
    for q in (-1,1): A('brass',cyl((q*4.4,11.4,5),(q*4.4,11.4,7.6),2.8,.3)); A('lamp',ell((q*4.4,11.4,7.6),(2,2,1.2)))
    A('dark',box((0,5.4,7),(6.4,2.6,.9),.8)); A('glow',box((0,5.4,7.2),(5.4,1.6,.9),.6)); [P.extend(horn([(x,8,8.4),(x,4.6,8.7)],1.4,'bone')) for x in (-4.8,-1.6,1.6,4.8)]; return P
def f_dread():
    P,A=L(); A('iron',box((0,9,0),(8,8,6),1.2)); A('steel',box((0,15.6,.4),(9,1.8,7),.6)); [A('dark',cyl((q*4.6,16,-3),(q*5,22,-3),2.2,.4)) for q in (-1,1)]
    for q in (-1,1): A('red',box((q*9.6,10.6,0),(2.6,4,5),.8)); P.extend(horn([(q*9.6,14,0),(q*11.4,18.6,0)],1.7,'bone')); A('dark',box((q*3.4,11,6),(3,1.9,1),.5,(0,0,q*14))); A('glow',box((q*3.4,11,6.8),(2.3,1.1,.8),.4,(0,0,q*14)))
    A('dark',box((0,4.6,6),(6.8,3,1),.6)); [P.extend(horn([(x,2,7),(x,6.8,7.4)],1.5,'bone')) for x in (-5.2,-1.75,1.75,5.2)]; return P
def _idol(n,y,k):
    import idols; from walk import turn; return turn(getattr(idols,n)(0),d=(0,-y,0))      # the great ones: a piece of the figure itself
def f_bell(): return _idol('bell',43,.5)
def f_pot(): return _idol('pot',19,.36)
def f_tower(): return _idol('tower',34,.42)
def f_jaw(): return _idol('jaw',12,.36)
PORT=dict(mole=(1,.62),bomber=(8,.62),runner=(9,.62),sneak=(1,.78),blimp=(13,.6),mech=(10,.8),shaman=(11,.8),burner=(9,.74),frosty=(9,.7),two=(14,.66),digger=(1,.66),carrier=(3,.62),magnet=(12,.56),siege=(4,.56),tusker=(5,.54),lord=(23,.6)); LONG=dict(mech='mechanic',frosty='frostback',two='twohead',lord='warlord')
def _port(n):
    import walk; return walk.turn(getattr(walk,LONG.get(n,n)+'_')(0),d=(0,-PORT[n][0],0))
def f_titan():
    P,A=L(); A('red',box((0,8,0),(9,8.4,6),1.4)); A('brass',box((0,14.4,1),(9.6,1.5,6.4),.5)); A('iron',box((0,17,0),(6,2,5),.7))
    for q in (-1,1): P.extend(horn([(q*8,13,1),(q*12.6,15,3),(q*12,22,4)],3.4,'bone',.4)); A('dark',box((q*4,10.6,6),(3.7,2.2,1),.5,(0,0,q*18))); A('lamp',box((q*4,10.6,6.9),(3,1.4,.8),.4,(0,0,q*18)))
    A('rune',ell((0,17,5),(1.6,1.5,1))); A('glow',box((0,4,6),(7.4,3,.8),.8)); A('dark',box((0,4,6.2),(7.6,.5,1),.2)); [P.extend(horn([(x,-.4,7.2),(x,4.4,7.6)],1.7,'steel')) for x in (-5.6,0,5.6)]; [P.extend(horn([(x,8,7.2),(x,3.6,7.6)],1.7,'steel')) for x in (-2.8,2.8)]; return P
def f_chomp():
    P,A=L(); A('rust',ell((0,14,-1),(8.4,6,6))); A('dark',ell((0,7,3),(7.4,6,4))); A('rust',box((0,1.6,3),(7.4,1.9,4),1.4))
    for q in (-1,1): P.extend(horn([(q*6,17,-1),(q*9,21.4,-3)],2.4,'rust',.5)); A('dark',ell((q*4.4,14.4,4),(2.8,2.4,1.4))); A('lamp',ell((q*4.4,14.4,5.2),(2.1,1.6,1)))
    [P.extend(horn([(x,11.4,6.4),(x,6,7)],1.9,'bone',.3)) for x in (-6,-2,2,6)]; [P.extend(horn([(x,2.6,6.4),(x,7.4,7)],1.7,'bone',.3)) for x in (-4,0,4)]; return P
def f_rocket():
    P,A=L(); A('steel',cap((0,8,0),(0,9,8),8.4,5)); A('red',tor((0,8.4,1),8.6,1.6)); A('brass',ell((0,9.6,12),(2.2,2.2,2)))
    for q in (-1,1): A('dark',ell((q*4,12,8),(2.6,2,1.4))); A('glow',ell((q*4,12,9.2),(2,1.4,1))); A('rust',tri((q*7,8,0),(q*12,14,0),(q*12,3,0),1))
    A('hide',ell((0,18.6,-3),(4.6,3.4,3))); [A('lamp',ell((q*1.9,18.6,0),(1.2,1,.8))) for q in (-1,1)]; [P.extend(horn([(x,4.4,8.6),(x,1.4,9)],1.4,'bone')) for x in (-3.6,0,3.6)]; return P
def f_glider():
    P,A=L(); 
    for q in (-1,1): A('red',tri((0,20,-2),(q*12,17,-2),(q*9,8,-2),.9)); A('wood',cap((0,20,-1),(q*12,17,-1),1)); A('cloth',tri((0,20,-2.4),(q*9,8,-2.4),(0,8,-2.4),.8))
    A('hide',ell((0,8,3),(5.8,5.4,5))); A('brass',cut(ell((0,9.4,3),(6.4,5.4,5.8)),box((0,5.4,4),(9,3.4,9),.2)))
    for q in (-1,1): A('dark',ell((q*2.6,7.2,7.2),(2.3,1.9,1.1))); A('lamp',ell((q*2.6,7.2,8),(1.7,1.3,.8))); P.extend(horn([(q*3,2.4,7),(q*3.6,5.6,8)],1.4,'bone',.3))
    return P
def f_drum():
    P,A=L(); A('red',cyl((0,9,-4),(0,9,4),9.4,.8)); A('brass',tor((0,9,4),9.2,1.3)); A('bone',cyl((0,9,3),(0,9,5),8.2,.4)); 
    for q in (-1,1): A('dark',ell((q*3.4,11,5),(2.5,2.1,.8))); A('red',ell((q*3.4,11,5.6),(1.6,1.3,.8))); A('wood',cap((q*11,20,7),(q*4,16,7.4),1.1)); A('snow',ell((q*3.4,15.8,8),(2.2,2,2)))
    A('dark',box((0,5,5),(4.4,1.2,.9),.5)); return P
def f_shield():
    P,A=L(); A('hide',ell((0,14,-4),(9,7,4))); A('iron',box((0,9,0),(10.6,9,1.4),1)); A('red',box((-5,11,1),(4.6,6,1),.4)); A('rust',box((5,11,1),(4.6,6,1),.4))
    for q in (-1,1): A('dark',box((q*4.8,12.4,2),(3.4,2,1),.5,(0,0,q*14))); A('glow',box((q*4.8,12.4,2.8),(2.5,1.1,.7),.4,(0,0,q*14))); A('brass',ell((q*9,16.4,1.8),1.3)); A('brass',ell((q*9,1.8,1.8),1.3))
    [P.extend(horn([(x,2,2.4),(x,7.4,3)],1.8,'bone',.4)) for x in (-6,-2,2,6)]; [P.extend(horn([(x,17,0),(x,21,0)],1.7,'steel')) for x in (-7,0,7)]; return P
def f_clad():
    P,A=L(); b=ell((0,8,0),(11,10.6,8)); A('steel',b); A('brass',both(fat(b,.9),box((0,7,0),(14,1.1,12),.2))); A('dark',box((0,11,7),(7.4,2,2),.6)); A('glow',box((0,11,8.4),(6,1.1,1),.5)); A('dark',box((0,2.6,8),(5,2.6,1),.4)); [A('steel',box((x,2.6,9),(.7,2.6,.6),.2)) for x in (-3,0,3)]
    [A('brass',ell((x,15,5.6),1.1)) for x in (-5,0,5)]; [A('dark',cyl((q*5,15,-4),(q*6,21.4,-4),1.9,.4)) for q in (-1,1)]; return P
# signs for the finds
def g_power(): P,A=L(); [ (A('brass',cyl((x,1,z),(x,11,z),3.1,.6)),A('steel',cap((x,11.4,z),(x,15.4,z),3,1))) for x,z in ((-7,0),(0,2),(7,0))]; return P
def g_haste(): P,A=L(); A('lamp',tri((3,20,0),(-7,8,0),(2,9,0),1.6)); A('lamp',tri((-3,-.4,0),(7,12,0),(-2,11,0),1.6)); return P
def g_reach(): P,A=L(); A('steel',tor((0,10,0),7.6,1.5)); A('rune',ell((0,10,1),(2.6,2.6,2))); [A('rune',box((q*7.8,10,1.6),(3,.8,.8),.2)) for q in (-1,1)]; [A('rune',box((0,10+q*7.4,1.6),(.8,3,.8),.2)) for q in (-1,1)]; return P
def g_peak(): P,A=L(); A('stone',cyl((-1,0,0),(-1,15,0),10.4,.4,0,2)); A('snow',cyl((-1,8.6,.4),(-1,16,.4),6,.4,0,1.6)); A('steel',cap((0,14,2),(0,21,2),.7)); A('red',box((3.4,18.6,2),(3,2,.6),.3)); return P
def g_lone():
    P,A=L(); A('cer',ell((0,10,0),(7.4,7,6))); A('cer',cap((0,7,4),(0,4.6,10),3.6,2.2)); A('dark',ell((0,5.6,12),(1.7,1.3,1)))
    for q in (-1,1): P.extend(horn([(q*4.6,14,-1),(q*7,20.6,-2)],3,'cer',.4)); A('rune',ell((q*3.2,11,5.6),(1.6,1.2,.9)))
    return P
def g_first(): P,A=L(); A('red',melt(1.5,ell((0,7,0),(6.6,6.6,5)),cyl((0,9,0),(0,20,0),5,.3,0,.5))); A('snow',ell((-2.4,8,4.6),(1.2,1.9,.6))); return P
def g_gold(): P,A=L(); [A('brass',cyl((x,y,z),(x,y+2.2,z),5.4,.4)) for x,z,n in ((-5,0,3),(5,-1,5),(0,5,2)) for y in np.arange(n)*2.9]; return P
def g_scrap(): P,A=L(); A('iron',cyl((0,10,-2),(0,10,2),7.4,.4,3)); [A('iron',box((math.cos(a)*8,10+math.sin(a)*8,0),(1.9,1.9,1.9),.3,(0,0,math.degrees(a)))) for a in np.arange(0,6.2,.785)]; A('brass',tor((0,10,2),4,.9)); return P
def g_cheap(): P,A=L(); A('steel',cap((-6,3,0),(5,14,0),2.1)); A('steel',cut(ell((6.4,15.4,0),(5,5,2.4)),box((9,18,0),(2.2,4.4,4),.2,(0,0,-45)))); A('steel',cut(ell((-7,2.6,0),(3.4,3.4,2.2)),cyl((-7,2.6,-4),(-7,2.6,4),1.3))); return P
def g_save(): P,A=L(); A('wood',box((0,6,0),(9.6,6,6),.8)); A('wood',cyl((-9.6,11.6,0),(9.6,11.6,0),5.6,.6)); [A('brass',box((x,8,.6),(1.2,9,6.2),.3)) for x in (-7,7)]; A('brass',box((0,10.6,6),(10,.9,.8),.2)); A('lamp',box((0,9.4,6.8),(2,2.4,.8),.4)); return P
def g_heart(): P,A=L(); A('red',melt(1.4,*[cap((q*4.2,13,0),(0,4,0),5,1.6) for q in (-1,1)])); A('snow',ell((-5,14.6,4.6),(1.5,1.7,.7))); return P
def g_deal():
    P,A=L(); A('bone',ell((0,11,0),(6.8,6.4,6))); A('bone',box((0,4.4,2.4),(3.8,2.8,3),1)); 
    for q in (-1,1): A('dark',ell((q*2.9,10,5),(2.3,2.2,1.4))); A('glow',ell((q*2.9,10,6),(1.3,1.2,.8))); P.extend(horn([(q*5,14,0),(q*10,16,0),(q*10.4,21,0)],2.6,'red',.4))
    [A('dark',box((x,2.6,5.4),(.45,1.6,.6),.1)) for x in (-1.6,0,1.6)]; return P
# signs for the treasures
def g_ship(): P,A=L(); A('cer',cyl((0,0,0),(0,8,0),7,.6,0,5.4)); A('steel',cap((-1,9,2),(8,17,4),2.8,2.2)); A('rune',ell((8.6,17.6,4.4),(2.4,2.4,2))); A('blue',ell((-1,9,2),(4.4,4,4))); return P
def g_mines(): P,A=L(); A('iron',ell((0,8,0),(7,7,6))); [P.extend(horn([(math.cos(a)*6,8+math.sin(a)*6,0),(math.cos(a)*10.4,8+math.sin(a)*10.4,0)],1.7,'steel',.7)) for a in np.arange(.4,6.4,.785)]; A('glow',ell((0,8,5.6),(2.8,2.8,1.4))); return P
def g_wind(): P,A=L(); [A('rune',box((0,10,0),(1,9.4,1),.4,(0,0,a))) for a in (0,60,120)]; [A('snow',ell((math.sin(a)*8.6,10+math.cos(a)*8.6,.4),(2,2,1.4))) for a in np.arange(0,6.2,1.047)]; A('snow',ell((0,10,.6),(2.6,2.6,1.4))); return P
def fl(A,x,y,k,m='glow',n='lamp'): A(m,melt(1.5*k,ell((x,y+4*k,0),(4.4*k,4.4*k,3)),cyl((x,y+5*k,0),(x+1.4*k,y+15*k,0),3.8*k,.3,0,.4))); A(n,ell((x,y+3.4*k,2.4),(2.4*k,2.8*k,1.6)))
def g_hotcold(): P,A=L(); fl(A,-5,1,1.05); [A('rune',box((5.6,9,1),(.9,6.4,.9),.3,(0,0,a))) for a in (0,60,120)]; A('snow',ell((5.6,9,1.6),(1.8,1.8,1.2))); return P
def g_kindle(): P,A=L(); fl(A,-7,1,.7); fl(A,7,1,.7); fl(A,0,2,1.1); return P
def g_boiler(): P,A=L(); [P.extend(horn([(math.cos(a)*3,10+math.sin(a)*3,-2),(math.cos(a)*(11 if i%2 else 8.4),10+math.sin(a)*(10 if i%2 else 8),-2)],3.2,'glow' if i%2 else 'lamp',.4)) for i,a in enumerate(np.arange(0,6.2,.628))]; A('iron',ell((0,10,1),(5.4,5.4,4))); A('dark',box((0,10,4.6),(3,1,.8),.3)); return P
def g_five(): P,A=L(); [A('steel',cap((x,2,0),(x,11,0),1.3)) for x in (-9,-5,-1,3)]; A('lamp',cap((8.4,1,1),(8.4,13,1),2.1)); A('glow',cap((8.4,13,1),(8.4,17.6,1),2,.6)); return P
def g_smith(): P,A=L(); A('steel',box((0,3.4,0),(8.4,2.4,4),.6)); A('steel',box((0,.6,0),(5,1.6,3.6),.5)); A('wood',cap((8,17.6,2),(-1,9.6,2),1.1)); A('iron',box((-2.6,10,2),(3.4,2.5,2.6),.6,(0,0,40))); [A('lamp',ell((x,y,3),1)) for x,y in ((-9,12),(-7,16),(5,9))]; return P
def g_supply(): P,A=L(); A('red',cut(ell((0,14,0),(10,7,6)),box((0,8,0),(12,5.4,9),.1))); A('snow',cut(ell((0,14.2,.8),(3.4,7.2,6)),box((0,8,0),(12,5.4,9),.1))); [A('dark',cap((q*8.6,13,0),(q*2,6,0),.5)) for q in (-1,1)]; A('wood',box((0,3,0),(4.6,3.6,4),.5)); A('brass',box((0,3,3.8),(4.8,.8,.6),.2)); return P
def g_hunt(): P,A=L(); A('wood',box((0,5,0),(8.4,4.6,5),.7)); A('wood',cyl((-8.4,10,0),(8.4,10,0),4.8,.6)); [A('brass',box((x,7.4,.6),(1.1,7.6,5.2),.3)) for x in (-6,6)]; A('lamp',box((0,8.6,5.6),(1.8,2.2,.8),.4)); [A('lamp',box((9.4,18,2),(w,h,.8),.3)) for w,h in ((.9,3.2),(3.2,.9))]; return P
def g_bang(): P,A=L(); [P.extend(horn([(math.cos(a)*3,10+math.sin(a)*3,0),(math.cos(a)*11.4,10+math.sin(a)*9.6,0)],3.4,'glow',.4)) for a in np.arange(.2,6.4,.785)]; A('lamp',ell((0,10,2),(5.4,5.2,3))); A('snow',ell((0,10,4.4),(2.6,2.6,1.6))); return P
def g_stand(): P,A=L(); A('blue',cut(box((0,11,0),(7.8,8,1.8),1.4),ell((0,-.6,0),(3,1,4)))); A('blue',cyl((0,-.6,0),(0,5,0),2,.4,0,7)); A('steel',tor((0,11,1.4),6,.9)); A('red',melt(1,*[cap((q*2.2,12.8,2.4),(0,8,2.4),2.5,.8) for q in (-1,1)])); return P
def g_glass(): P,A=L(); A('ruby',ell((0,11,0),(7,7.4,5))); [A('dark',cap(a,b,.6)) for a,b in (((-3,17,4),(0,12,5.4)),((0,12,5.4),(-2.4,8.6,5)),((0,12,5.4),(4.4,9.4,4.4)))]; A('snow',ell((3,15,4),(1.4,1.8,.7))); A('brass',box((0,1.6,0),(5.6,1.7,4),.5)); return P
def g_twice(): P,A=L(); [ (A('dark',cap((x,y,0),(x+10,y+4,0),2.4)),A('lamp',ell((x+11.6,y+4.6,1),(2.6,2.2,2)))) for x,y in ((-9,3),(-6,11))]; return P
def g_king(): P,A=L(); A('brass',box((0,5,0),(8,3,5),.6)); [P.extend(horn([(x,7,3),(x*1.16,17-(abs(x)>4)*1.4,3)],3,'brass',.5)) for x in (-7,0,7)]; A('ruby',ell((0,5,5.4),(1.9,1.9,1))); A('steel',cap((-11,18,6),(9,1,6),1)); return P
def g_vet(): P,A=L(); A('brass',ell((0,7,0),(6.6,6.6,2))); A('lamp',ell((0,7,1.6),(3.4,3.4,1.4))); [A('red',box((q*3.2,16.4,-1),(2.2,4.4,.7),.3,(0,0,q*16))) for q in (-1,1)]; return P
ALL='imp chomp rocket glider mole bomber runner sneak drum brute shield clad blimp mech shaman burner frosty two wagon digger carrier magnet siege dread lord bell pot tower jaw titan'.split(); SIGN='power haste reach peak lone first gold scrap cheap save heart deal ship mines wind hotcold kindle boiler five smith supply hunt bang stand glass twice king vet'.split(); FW,FH=24,20
def go(n): return render(_port(n) if n in PORT else (globals().get('f_'+n) or globals().get('g_'+n))(),scale=PORT[n][1] if n in PORT else dict(titan=.8,dread=.86,bell=.5,pot=.36,tower=.42,jaw=.36).get(n,.94),yaw=9 if n!='titan' else 4,W=FW,H=FH+2,elev=8,ss=5,base=0 if n in PORT else dict(titan=2.6,bell=0,pot=0,tower=0,jaw=0,dread=2.4,imp=1).get(n,2))
if __name__=='__main__':
    with X(12) as x: R=list(x.map(go,ALL+SIGN))
    im=Image.new('RGBA',(FW*len(R),FH)); V=[]
    for i,c in enumerate(R):
        c.c=c.c[:FH]; c.a=c.a[:FH]; im.paste(Image.fromarray(np.dstack([c.c.clip(0,255).astype('uint8'),(c.a*255).astype('uint8')]),'RGBA'),(i*FW,0)); q=c.c.clip(0,255).astype(int); v=(q[...,0]>>3)<<11|(q[...,1]>>2)<<5|q[...,2]>>3; v[v==0xf81f]=0xf81e; V.append(np.where(c.a,v,-1))
    V=np.array(V); U=np.unique(V); assert len(U)<=256,len(U); o=np.searchsorted(U,V).ravel().tolist(); print('portraits:',len(U)-1,'colours')      # 0 is nothing there; exact, no colour is changed
    im.save('../assets/faces.png'); open('../src/portraits.h','w').write(f'/* made by design/faces.py, the same as assets/faces.png */\n#define FACE_W {FW}\n#define FACE_H {FH}\nenum {{ '+', '.join(['FACE_'+n.upper() for n in ALL]+['SIGN_'+n.upper() for n in SIGN])+f' }};\nstatic const uint16_t FACE_PAL[{len(U)}] = {{0,'+','.join(map(str,U[1:]))+f'}};\nstatic const uint8_t FACE_PX[{len(o)}] = {{'+','.join(map(str,o))+'};\n')
    b=Image.new('RGB',im.size,(40,52,88)); b.paste(im,(0,0),im); b=(lambda c:([c.paste(b.crop((k*288,0,k*288+288,20)),(0,k*21)) for k in range(4)],c)[1])(Image.new('RGB',(288,84))); b.resize((b.width*5,b.height*5),0).save(os.environ.get('SP','/tmp')+'/am/f.png')
