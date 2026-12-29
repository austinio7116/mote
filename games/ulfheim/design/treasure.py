# The treasure chests that big creatures drop, and the mines.
from big import *
def chest(gold=0,open_=0):
    P=[]; A=lambda m,f:P.append((m,f)); w,b=('red','brass') if gold else ('wood','iron')
    A(w,box((0,6,0),(10,6,7),.8)); [A(b,box((x,6,0),(1.4,6.4,7.5),.4)) for x in (-7.4,7.4)]; A(b,box((0,11.4,0),(10.6,1,7.6),.4)); A(b,box((0,.9,0),(10.6,1,7.6),.4))
    if open_:
        A('lamp',ell((0,12.4,0),(8.6,3.4,5.8))); [A('brass',cyl((x,13+h,z),(x+.8,14.2+h,z+.6),2.2,.3)) for x,z,h in ((-5,2,0),(4,3,.4),(0,-1,2),(-1.6,4,.2),(6,-1,1))]; A('ruby',ell((-3,16,1),1.9)); A('rune',ell((3.4,16,1.6),1.7))
        A(w,both(cyl((-10,14,-9),(10,14,-9),7,.6),box((0,20,-11),(12,8,4.6),.3))); [A(b,both(cyl((x-1.4,14,-9),(x+1.4,14,-9),7.6,.4),box((0,20,-11),(12,9,5),.3))) for x in (-7.4,7.4)]
    else:
        lid=lambda r,a,c:both(cyl((a,11.6,0),(c,11.6,0),r,.6),box((0,17,0),(14,5.2,12),.3)); A(w,lid(7,-10,10)); [A(b,lid(7.7,x-1.4,x+1.4)) for x in (-7.4,7.4)]
        A('brass',box((0,11.6,7.6),(2.6,3,1.2),.5)); A('rune' if gold else 'dark',ell((0,11.6,8.8),(1.1,1.4,.7)))
    if gold: [A('brass',ell((q*9.6,1,7),(1.8,1.8,1.8))) for q in (-1,1)]
    return P
def mine():
    P=[('iron',ell((0,2.4,0),(6,3.6,6))),('haz',tor((0,2,0),5.6,1.2,(90,0,0))),('glow',ell((0,6,0),(2,1.4,2)))]
    for a in np.arange(0,6.2,1.05): P+=horn([(math.cos(a)*4.4,4,math.sin(a)*4.4),(math.cos(a)*7,6.6,math.sin(a)*7)],1.2,'steel')
    return P
