"""fol_bake.py WORK : the sounds that were chosen (recipes.txt, recipes2.txt, recipes3.txt, recipes4.txt, their levels in WORK/gains*.txt) -> src/foley_notes.h"""
import sys,os,re; H=os.path.dirname(os.path.abspath(__file__)); W=sys.argv[1]
PICK=dict(step='3 1 fa',jump='2 4 jump',leap='2 4 jump 1.15',land='4 2 land4',thud='1 B fall',ledge='2 2',line='2 1',pick='1 C',rope='2 1',hook='2 1',swing='2 1 tool',hit='2 1',stomp='2 2',clink='1 B',hurt='2 1',crate='1 B',glass='1 B',boom='1 B',fuse='2 1',tick='1 B',flame='1 C',bolt='2 2',beam='1 C',steam='1 C',shock='1 B',scrape='1 B',latch='1 C',crack='1 B',splash='2 1',drop='2 1',pour='2 1',gulp='1 C',warn='1 B',croak='2 2',coo='2 1 friend',flap='2 1',cloth='2 3',growl='2 1',roar='2 1',alarm='1 C',surge='1 B',coin='1 C',big='1 B',win='2 2',move='1 C',choose='1 C',no='1 C')
def rd(n):
    R={}; G={}; nm=''
    for l in open(H+'/recipes%s.txt'%n):
        if l[0]=='@': nm=l[1:].split('|')[0].strip()
        elif l[1:2]==' ' and l[0]!='#': R[nm,l[0]]=l[2:].strip()
    for l in open(W+'/gains%s.txt'%n): a,v,g=l.split(); G[a,v]=float(g)
    return R,G
S={'1':rd(''),'2':rd('2'),'3':rd('3'),'4':rd('4')}; f=lambda x:('%.5g'%float(x)+('' if '.' in '%.5g'%float(x) or 'e' in '%.5g'%float(x) else '.'))+'f'; o=[]; t=[]
MAT=dict(hull='HULL_',thin='THIN_',glass='GLASS_',wood='WOOD_',stone='STONE_',skin='SKIN_',bell='BELL_',warm='WARM_')
for k,p in PICK.items():
    a=p.split(); src=S[a[0]]; nm=a[2] if len(a)>2 else k; m=float(a[3]) if len(a)>3 else 1; L=[]
    for q in src[0][nm,a[1]].split(' ; '):
        c,*x=q.split()
        if c=='H': d=dict(kind='K_BODY',at=x[0],f0=x[1],mat=MAT[x[2]],dec=x[3],amp=x[4])
        elif c=='N': d=dict(kind='K_AIR',at=x[0],f0=x[1],f1=x[2],q=x[3],atk=x[4],dec=x[5],amp=x[6]); d.update({'grain':x[7]} if len(x)>7 else {})
        elif c=='G': d=dict(kind='K_GLIDE',at=x[0],f0=x[1],f1=x[2],dec=x[3],amp=x[4],atk='.012' if float(x[3])>.19 else '.002'); d.update({'q':x[5]} if len(x)>5 else {})
        elif c=='V': d=dict(kind='K_VOICE',at=x[0],f0=x[1],f1=x[2],mat='aou'.index(x[3]),atk=x[4],dec=x[5],amp=x[6]); d.update({'q':x[7]} if len(x)>7 else {})
        elif c=='P': d=dict(kind='K_DROPS',at=x[0],f0=x[1],f1=x[2],grain=x[3],atk=x[4],dec=x[5],amp=x[6])
        elif c=='Y': d=dict(kind='K_BEAST',at=x[0],f0=x[1],f1=x[2],mat=dict(r='B_ROAR',g='B_GROWL',c='B_CREAK',h='B_HISS')[x[3][0]],atk=x[4],dec=x[5],amp=x[6],grain=x[7],q=x[8])
        L.append('{ '+', '.join('.%s = %s'%(u,v if u in('kind','mat') else f(v)) for u,v in d.items())+' }')
    if k=='crate': k='break'
    o.append('static const Stk F_%s[] = { %s };'%(k,', '.join(L))); t.append('    [S_%s] = { F_%s, %d, %s, %s },'%(k.upper(),k,len(L),f(src[1][nm,a[1]]*m),'.004f' if a[1]=='C' else '.06f'))
open(H+'/../src/foley_notes.h','w').write('/* made by design/fol_bake.py from the sounds chosen in design/recipes*.txt: do not edit */\n'+'\n'.join(o)+'\nstatic const struct { const Stk *k; uint8_t n; float gain, vary; } FOL[NSND] = {\n'+'\n'.join(t)+'\n};\n'); print(len(t),'sounds')
