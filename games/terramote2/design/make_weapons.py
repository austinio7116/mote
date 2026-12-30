#!/usr/bin/env python3
"""TerraMote 2: the weapons and tools and the explorer, all written pixel by pixel in design/hand/ (n*.py and sharp.py = the large
32x32 pictures, h*.py = the pictures in the hand, m9.py = later changes to both, figures.py = the explorer).
Shares the pictures out over four sheets each, so that no sheet has more than 256 colours.   python3 design/make_weapons.py
STYLE: 0 swung, 1 bow, 2 staff, 3 gun. GG: the colours of a weapon that shine in the dark."""
import os,re,sys
from PIL import Image
D=os.path.dirname(os.path.abspath(__file__)); T=os.path.join(D,'..','')
sys.path.insert(0,os.path.join(D,'hand'))
from pix import *; from sharp import S; from n1 import N; from h1 import H; import figures as F
def q(im,glow=()):
    im=im.copy(); p=im.load()
    for y in range(im.height):
        for x in range(im.width):
            r,g_,b,a=p[x,y]
            if a: p[x,y]=(r,(g_&~7)|(4 if (r,g_,b) in glow else 0),b,255)
    return im
SLOT=dict(zip('lSsLHhiTtPp',[(248,216,184),(232,184,144),(184,128,104),(184,128,72),(136,88,40),(88,56,32),(232,104,88),(192,64,56),(136,40,56),(72,96,192),(40,56,128)]))
def slots(im):
    m={v:SLOT[k] for k,v in pal(F.SKIN).items()}; im=im.copy(); p=im.load()
    for y in range(im.height):
        for x in range(im.width):
            if p[x,y][3] and p[x,y][:3] in m: p[x,y]=m[p[x,y][:3]]+(255,)
    return im
names=re.findall(r"^\s*\(?\[?\(?'([A-Z_0-9]+)'",open(T+'assets/weapon_variants.py').read(),re.M)
def cell(n): return 16+names.index(n)
C={'wooden sword':0,'iron sword':2,'purple gem sword':4,'flaming sword':5,'jewelled bow':7,'wooden pick':11,'pick with the blue core':13,'gold and blue great sword':cell('CELESTIAL_EDGE'),'crescent double axe':cell('SILVER_WARAXE'),'glowing ring staff':cell('VOID_SCEPTER'),'minigun':cell('HELL_AUTOCANNON'),'winged lance':cell('SERAPH_LANCE')}
GL={'flaming sword':'R=e03018 o=ff7c18 y=ffc030 w=fff8b0 b=58a8f8 c=e0f8ff','glowing ring staff':'W=ffffff Y=fff4a8 O=ffb0a8 M=d048d8','jewelled bow':'B=2070e0 a=80d8ff A=f8ffff','pick with the blue core':'b=2888e0 a=70d8ff A=e8ffff','gold and blue great sword':'t=48c8a8 T=c0ffe0 E=d0f898','winged lance':'A=c0f4ff a=68c8f8'}
import n2,h2,n3,h3,n4,h4,n5,h5,n6,h6,n7,h7,n8,h8,m9,bows
N={**N,**n2.N,**n3.N,**n4.N,**n5.N,**n6.N,**n7.N,**n8.N}; H={**H,**h2.H,**h3.H,**h4.H,**h5.H,**h6.H,**h7.H,**h8.H}; H.update({k:(H[k][0],v) for k,v in h3.EXTRA.items()}); N.update(m9.N); H.update(m9.H); H.update(bows.B)
STYLE={k:1 for k in ('WOOD BOW','JEWELLED BOW','MOLTEN FURY','OSSUARY BOW','MINIGUN')}; STYLE.update({k:2 for k in ('GLOWING RING STAFF','FLAMEWAND','INFERNO STAFF','SUNFIRE SCEPTER','CHAOS NOVA STAFF',*(k for k in n7.N if k!='TEMPEST COIL'))}); STYLE.update({k:3 for k in ('MINIGUN','VERDANT REPEATER','IRON ONSLAUGHT','CLOCKWORK BLASTER','VOID PISTOL','COPPERHAND REVOLVER','OBSIDIAN REPEATER','HIVE BLASTER','SCATTERGUN','ARCANE BLASTER')})
for k in ('COPPER SWORD','STEEL BROADSWORD','CRIMSON EDGE','WOOD BOW'): N[k]=(S[k]['o'],S[k]['B'])
CC={k.upper():v for k,v in C.items()}; CC['PURPLE GEM SWORD']=4; CC['MOLTEN GREATBLADE']=cell('MOLTEN_GREATBLADE')
CC.update({'COPPER SWORD':1,'GOLD SWORD':3,'WOOD BOW':6,'MOLTEN FURY':8,'WOOD AXE':9,'IRON AXE':10,'COPPER PICK':12,'GOLD PICK':14,'NIGHTMARE PICK':15}); CC.update({n:cell(n.replace(' ','_')) for n in N if n not in CC})
GG={k.upper():v for k,v in GL.items()}; GG.update({'FLAMING SWORD':'o=ff7414 y=ffc824 w=fffcc0','MOLTEN GREATBLADE':'o=ff8418 y=ffd034 w=fffcc8','GLOWING RING STAFF':'y=ffe050 h=fffff0 p=ff50b0 z=ffd040 P=c81070','JEWELLED BOW':'b=2888f0 c=a0e8ff','PICK WITH THE BLUE CORE':'b=2888f0 c=90e0ff','GOLD AND BLUE GREAT SWORD':'g=60e890','WINGED LANCE':'l=a8e4ff'})
gl=lambda n:set(pal(GG[n]).values()) if n in GG else ()
GG.update({'FLAMEWAND':'o=ff7010 y=ffc428 h=fffcd0','INFERNO STAFF':'o=ff7810 y=ffd030 h=fffce0','SUNFIRE SCEPTER':'o=ff8010 y=ffd030 h=fffff0','SUNFORK LANCE':'o=f86818 y=ffd840 h=ffffe0','SHADOW LANCE':'p=ff60e8','WAR CLEAVER':'e=ff3c30'})
GG.update({'MOLTEN PICKAXE':'o=ff6810 y=ffc028 h=fff8c0','VOID MAUL':'p=ff50c8 h=ffffff','CRYSTALBANE PICK':'p=ff4890','NIGHTMARE PICK':'y=f8f0a0 r=e83060','TWIN CLEAVER':'e=ff2020'})
GG.update({'NEBULA ROD': 'p=ff70d0 c=90f0ff', 'DOOMBRINGER WAND': 'r=d02020 o=ff8020 y=ffe040', 'SHADOWBEAM STAFF': 'p=f850f0 w=ffffff', 'RADIANT SCEPTER': 'y=ffd848 h=fff8c0', 'PRISM SCEPTER': 'r=ff4050 o=ff9830 y=fff050 g=50e860 u=40a0ff v=a058f8', 'EMBERFLAME STAFF': 'r=c03010 o=ff7818 y=ffc838 h=fffcd0', 'NIGHTSHADE WAND': 'y=ffd830 h=fffcc0', 'VORTEX WAND': 'h=80ffff', 'TEMPEST COIL': 'h=fff880 H=e8b830', 'SUNBURST SCEPTER': 'y=ffd838 o=f09018 h=fffcc8', 'CRIMSON FOCUS': 'r=e02038 h=ff98a0', 'NEBULA MORNINGSTAR': 'c=40d8f0 h=e0ffff', 'EMBERSPLITTER': 'r=c82810 o=ff7818 y=ffc830 h=fffcd8', 'IRON MORNINGSTAR': 'c=48c8e8 h=e8ffff', 'NEBULA MACE': 'p=ff58b0 h=ffc0e0 w=ffffff', 'FROST SKULL MACE': 'c=60ffff', 'CINDER MORNINGSTAR': 'o=ff6810 y=ffc030 h=fffcc8', 'CHAOS NOVA STAFF': 'p=ff70e0 h=ffd0f8 c=70e8ff', 'IRON ONSLAUGHT': 'c=50e0f0 h=e8ffff', 'VOID PISTOL': 'p=ff60f0', 'OBSIDIAN REPEATER': 'r=ff3030', 'HIVE BLASTER': 'r=d83018', 'ARCANE BLASTER': 'c=60d0ff h=f0ffff r=ff4848'})
GG.update({'CINDER HATCHET':'o=ff6c10 y=ffb820 w=fff8b0','INFERNO WARAXE':'o=f86010 y=ffb428 w=fff4b0'})
GG.update({'INFERNO BLADE':'o=ff8c18 y=ffd038 w=fffcc8','EMBER SABER':'o=ff8818 y=ffc830 w=fff8b0','VENOM BLADE':'y=f8f848','MOLTEN EDGE':'o=f04820 y=ff8c30 w=ffe078','EMBERBRAND':'o=ff8420 y=ffd048','CINDER BLADE':'o=ff8c30 y=ffd050','MOLTEN FURY':'R=e84818 o=ff8c20 y=ffd040 w=fff8c0','FROSTEDGE BLADE':'l=b8e8ff','OSSUARY BOW':'r=f02838','FROST CLEAVER':'c=a0fcf8 C=48c0d8'})
import demon_things as DT; from flesh import R as DR                 # the demons' rewards: cells 103 and 104
for n,f,col in (('RIFT PICK',DT.pick,'rift'),('SERPENT SICKLE',DT.sickle,'flame')):
    N[n]=(0,f('big')); H[n]=(f('slant'),f('upright')); CC[n]=103+(col=='flame'); GG[n]=' '.join('%s=%02x%02x%02x'%('abcdef'[i],*c) for i,c in enumerate(DR[col]) if i>1)
im=Image.new('RGBA',(105*32,32)); done=set()
for n,(o,p) in N.items(): done.add(CC[n]); im.paste(q(p,gl(n)),(CC[n]*32,0))
im.paste(q(S['IRON SWORD']['B']),(64,0)); done.add(2); assert len(done)==105
strip=im      # make_icon.py takes its pick from here
def split(tag,cells,wd,ht,count,sheets=4):
    """shares the pictures out over a few sheets so that no sheet has more than 250 colours (above 256 it would take twice the space)"""
    L=[[set(),[]] for _ in range(sheets+1)]; at={}      # the last sheet: the demons' rewards
    for k,c in sorted(cells.items(),key=lambda t:-len(set(t[1].getdata()))):
        col={v[:3] for v in c.getdata() if v[3]}; best=[L[-1]] if k>=103 else [l for l in L[:-1] if len(l[0]|col)<=250]
        l=min(best,key=lambda l:len(col-l[0])*1000+len(l[1])); at[k]=(next(i for i,m in enumerate(L) if m is l),len(l[1])); l[0]|=col; l[1].append(k)
    for a,(col,ks) in enumerate(L):
        o=Image.new('RGBA',(max(1,len(ks))*wd,ht),(0,0,0,0))
        for x,k in enumerate(ks): o.paste(cells[k],(x*wd,0))
        o.save(T+'assets/weapons_%s_%s.png'%(tag,'abcde'[a])); print(tag,'abcde'[a],len(ks),'pictures',len(col),'colours')
    f=open(T+'src/weapons_%s_at.inc'%tag,'w'); f.write('/* made by design/make_weapons.py: sheet and place of each weapon, 255 = none */\n'+','.join('{%d,%d}'%at.get(k,(255,0)) for k in range(count))+'\n')
big={}
for k in range(105):
    c=im.crop((k*32,0,k*32+32,32)); big[k]=c
split('big',big,32,32,105)
hd={}
for n,(a,b) in H.items():
    o=Image.new('RGBA',(20,46),(0,0,0,0))
    for y,p in ((0,a),(20,b)):
        if p: p=q(p,gl(n)); o.paste(p,(0,y),p)
    hd[CC[n]]=o
split('hand',hd,20,46,105)
st=[0]*105
for n,v in STYLE.items(): st[CC[n]]=v
open(T+'src/weapons_style.inc','w').write('/* made by design/make_weapons.py: 0 swung, 1 level (second picture = aimed 45 degrees up), 2 staff, 3 gun (second = aimed up, turned about the grip) */\n'+','.join(map(str,st))+'\n')
# ---- the explorer: frames in the order of anims/player.anim; bake packs them in the order in which the clips first use them
mp=dict(enumerate('stand walk1 walk3 walk4 walk6 jump swing1 swing3 hurt breathe blink walk2 walk5 fall swing2 bow'.split()))
pl=Image.new('RGBA',(192,16),(0,0,0,0))
for k,n in mp.items(): pl.paste(q(slots(F.edged(F.F[n]) if n!='bow' else F.F[n])),(k*12,0))
pl.save(T+'assets/player.png')
ha=Image.open(T+'assets/hair.png').convert('RGBA'); ha.paste(q(slots(F.HAIR)),(0,0))
ha_=ha.copy()
for k in range(14): ha_.paste(F.hair_edged(ha.crop((k*12,0,k*12+12,10))),(k*12,0))
ha_.save(T+'assets/hair.png')   # run make_creatures.py first: the edge goes on once
dy=[F.HEADDY[mp[k]] for k in (0,9,10,1,11,2,3,12,4,5,6,14,7,8,13,15)]
open(T+'src/player_meta.h','w').write('''/* made by design/make_weapons.py: where the head sits in each packed frame (the hair follows it) */
#ifndef PLAYER_META_H
#define PLAYER_META_H
#include <stdint.h>
#define PLAYER_FRAMES 16
static const int8_t player_head_dx[PLAYER_FRAMES] = { %s };
static const int8_t player_head_dy[PLAYER_FRAMES] = { %s };
#endif
'''%(', '.join('0'*16),', '.join(map(str,dy))))
# ---- bows: string colours and the two arms, for player.c
def px(g):
    o=[]
    for l in g.strip().split('\n'):
        v,u,c=l.split(); o+=['{%d,%d,%d}'%(int(u)+i,int(v),'iTtSs'.index(t)) for i,t in enumerate(c)]
    return o
f=open(T+'src/bow.inc','w'); f.write('/* made by design/make_weapons.py from design/hand/bows.py; aims: down, 45 down, level, 45 up, up */\n')
f.write('static const uint8_t k_bow_cell[4] = { %s };\nstatic const uint16_t k_bow_string[4] = { %s };\n'%(', '.join(str(CC[k]) for k in bows.B),', '.join('0x%04x'%((int(c[:2],16)>>3)<<11|(int(c[2:4],16)>>3)<<6|int(c[4:],16)>>3) for c in (bows.STRING[k] for k in bows.B))))
f.write('static const int8_t k_bow_grip[5][2] = { %s };\n'%', '.join('{%d,%d}'%g for g in bows.GRIP))
for n,L in (('far',bows.FAR),('near',bows.NEAR)):
    a=[px(g) for g in L]; f.write('static const int8_t k_arm_%s[5][%d][3] = {   /* u, v, tone; tone 9 = end */\n'%(n,max(map(len,a))+1)+',\n'.join('  {'+','.join(r+['{0,0,9}'])+'}' for r in a)+'\n};\n')
f.close()
