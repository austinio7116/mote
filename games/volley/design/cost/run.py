# run.py elf warm-frames measured-frames dt K=V...   : instructions per frame, by function, of the real Cortex-M33 code
import sys,struct,bisect,collections
from unicorn import *; from unicorn.arm_const import *
from elftools.elf.elffile import ELFFile
elf,warm,meas,dt=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]); E=ELFFile(open(elf,'rb')); u=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS); u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M33)
u.mem_map(0x10000000,0x400000); u.mem_map(0x20000000,0x200000); u.mem_map(0x30000000,0x40000)
for s in E.iter_segments():
    if s['p_type']=='PT_LOAD' and s['p_filesz']: u.mem_write(s['p_vaddr'],s.data())
sy={s.name:s['st_value'] for s in E.get_section_by_name('.symtab').iter_symbols()}; F=sorted((s['st_value']&~1,s.name,s['st_size']) for s in E.get_section_by_name('.symtab').iter_symbols() if s['st_info']['type']=='STT_FUNC'); FA=[f[0] for f in F]
u.reg_write(UC_ARM_REG_CPACR if hasattr(sys.modules['unicorn.arm_const'],'UC_ARM_REG_CPACR') else UC_ARM_REG_C1_C0_2,0xf00000)
try: u.reg_write(UC_ARM_REG_FPEXC,0x40000000)
except Exception: pass
STOP=0x103ffff0
cnt=collections.Counter(); cache={}; fl=collections.Counter()
def ni(a,n):
    b=bytes(u.mem_read(a,n)); i=c=0
    while i<n: h=b[i]|b[i+1]<<8; i+=4 if h>>11 in(29,30,31) else 2; c+=1
    return c
def blk(uc,a,n,_):
    k=(a,n); v=cache.get(k)
    if v is None: v=cache[k]=(F[bisect.bisect_right(FA,a)-1][1],ni(a,n))
    cnt[v[0]]+=v[1]
def call(f,*r,s0=None):
    u.reg_write(UC_ARM_REG_SP,0x3003ff00); u.reg_write(UC_ARM_REG_LR,STOP|1)
    for i,v in enumerate(r): u.reg_write(UC_ARM_REG_R0+i,v&0xffffffff)
    try: u.emu_start(sy[f]|1,STOP)
    except UcError as e:
        pc=u.reg_read(UC_ARM_REG_PC); lr=u.reg_read(UC_ARM_REG_LR); w=lambda a:F[bisect.bisect_right(FA,a)-1][1]; print(f,e,'pc',hex(pc),w(pc),'lr',hex(lr),w(lr),[hex(u.reg_read(UC_ARM_REG_R0+i)) for i in range(8)]); sys.exit()
import json
g,clip,nm='volley',sys.argv[5],'x'; c=dict(name=clip,frames=meas,env=dict(a.split('=') for a in sys.argv[6:]))
K=['up','down','left','right','a','b','lb','rb','menu']; P=[]
for w in c.get('keys','').split(): k,t=w.split(':'); a,_,b=t.partition('-'); P.append((K.index(k),int(a),int(b or a)))
p=0x30000000
for k,v in c.get('env',{}).items(): u.mem_write(p,k.encode()+b'\0'); a=p; p+=len(k)+1; u.mem_write(p,v.encode()+b'\0'); b=p; p+=len(v)+1; call('set_env',a,b)
import ctypes,os,numpy as np
from unicorn.unicorn_py3.unicorn import uclib
L=ctypes.CDLL(os.path.abspath('cb.so')); im=(ctypes.c_uint8*0x400000).in_dll(L,'img')
for q in E.iter_segments():
    if q['p_type']=='PT_LOAD' and 0x10000000<=q['p_vaddr']<0x10400000: dd=q.data(); ctypes.memmove(ctypes.addressof(im)+q['p_vaddr']-0x10000000,dd,len(dd))
T_=ctypes.c_uint64.in_dll(L,'total'); hh=ctypes.c_size_t(); f_=uclib.uc_hook_add; f_.argtypes=None; rc=f_(u._uch,ctypes.byref(hh),ctypes.c_int(UC_HOOK_BLOCK),ctypes.cast(L.cb,ctypes.c_void_p),None,ctypes.c_uint64(1),ctypes.c_uint64(0)); assert rc==0
fb=struct.unpack('<I',struct.pack('<f',dt))[0]; call('h_init'); 'VOLLEY_BOSS' in c['env'] and call('h_boss'); ns=int(22050*dt); H=[]; tot=collections.Counter()
for i in range(min(meas,c['frames'])):
    call('h_keys',sum(1<<k for k,a,b in P if a<=i<=b),33); r=[]
    for f,a in (('h_update',fb),('h_draw',0),('h_sound',ns)):
        b0=T_.value; call(f,a); r.append(T_.value-b0)
    if i>2: H.append(r)
ac=np.frombuffer((ctypes.c_uint64*0x200000).in_dll(L,'acc'),np.uint64)
for q in np.nonzero(ac)[0]: tot['fn',F[bisect.bisect_right(FA,0x10000000+int(q)*2)-1][1]]+=int(ac[q])
n=len(H); A=[sum(q[j] for q in H)/n/1e3 for j in range(3)]; S=[sum(q) for q in H]; w=max(range(n),key=lambda i:S[i])
print(json.dumps(dict(g=g,c=clip,v=nm,n=n,upd=A[0],draw=A[1],snd=A[2],worst=max(S)/1e3,wsnd=H[w][2]/1e3,maxsnd=max(q[2] for q in H)/1e3,over=sum(x>9.3e6 for x in S)/n,over60=sum(x>4.6e6 for x in S)/n,top=['%s:%s %d'%(k[0],k[1],v/n/1e3) for k,v in tot.most_common(5)])))
R=lambda n:struct.unpack('<i',bytes(u.mem_read(sy[n],4)))[0]
print({k:R(k) for k in ('s_state','s_bot','s_rally','s_help','s_calls') if k in sy}); print('worst update %.0fk draw %.0fk'%(max(q[0] for q in H)/1e3,max(q[1] for q in H)/1e3))
