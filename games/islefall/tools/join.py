# joins new/a|b|c/tex.h into game/src/looks.c (all data, flash only) and game/src/tex.h (names, the Look table)
import re
C=[]; T=[]; ini=[]
for l in 'abc':
    s=open(f'new/{l}/tex.h').read(); en=re.search(r'enum \{.*?\};',s).group(0); T.append(en); U=l.upper()
    body=s.split('#ifdef TEX_DATA\n')[1].split('#else')[0]; conf=dict(re.findall(r'#define (\w+) (.*)',s.split('#endif')[-1]))
    body=re.sub(r'\b([DLS])_(\w+)',lambda m:f'{m[1]}{U}_{m[2]}',body); body=body.replace('const Tex TEX[',f'static const Tex TEX_{U}[').replace('const Dye DYE[',f'static const Dye DYE_{U}[').replace('const uint8_t SKY[',f'static const uint8_t SKY_{U}[').replace('const uint16_t SKY_PAL[',f'static const uint16_t SKP_{U}[')
    if l!='a': body='\n'.join(x for x in body.split('\n') if 'JIT[4096]' not in x)
    C.append(body); g=conf; ini.append('{TEX_%s,DYE_%s,SKY_%s,SKP_%s,%s}'%(U,U,U,U,','.join(g[k] for k in 'SUN_AZ SUN_EL HAZE_NEAR HAZE_FAR MAN_MIN HAZE_SUN HAZE_AWAY HAZE_MOST SH_R SH_G SH_B STORM_A STORM_B STORM_C'.split())))
assert T[0]==T[1]==T[2]
N='TEX DYE SKY SKY_PAL SUN_AZ SUN_EL HAZE_NEAR HAZE_FAR MAN_MIN HAZE_SUN HAZE_AWAY HAZE_MOST SH_R SH_G SH_B STORM_A STORM_B STORM_C'.split()
open('game/src/looks.c','w').write('/* made by gen/join.py: the pictures of the three islands. They stay in flash; nothing here is copied into memory. */\n#include "paint.h"\n#undef TEX\n#undef SKY\n#undef SKY_PAL\n'+'\n'.join(C)+'\nconst Look LOOK[3]={'+',\n'.join(ini)+'};\n')
F=dict(TEX='tex',SKY='sky',SKY_PAL='pal')
open('game/src/tex.h','w').write('/* made by gen/join.py */\n'+T[0]+'''
typedef struct { const Tex *tex; const Dye *dye; const uint8_t *sky; const uint16_t *pal; float sun_az, sun_el, haze_near, haze_far, man_min; uint16_t haze_sun, haze_away; uint8_t haze_most, sh_r, sh_g, sh_b; uint16_t storm_a, storm_b, storm_c; } Look;
extern const Look LOOK[3]; extern const Look *g_look; extern const uint8_t JIT[4096];
'''+''.join('#define %s (g_look->%s)\n'%(n,F.get(n,n.lower())) for n in N))
import runpy; runpy.run_path('gen/once.py')
import runpy as r_; r_.run_path('gen/pack.py')
