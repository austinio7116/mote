# a picture that is the same on several islands is stored once
import re
p='game/src/looks.c'; s=open(p).read(); seen={}; n=0
for m in list(re.finditer(r'static const uint8_t (D[ABC]_\w+)(\[\d*\][^=]*=\s*\{[^}]*\});',s)):
    if m[2] in seen: s=s.replace(m[0],'#define %s %s'%(m[1],seen[m[2]]),1); n+=1
    else: seen[m[2]]=m[1]
open(p,'w').write(s); print(n,'pictures stored once')
