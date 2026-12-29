#!/bin/bash
# shots.sh OUT.png "frames" [scale]: pictures of a match at those frames, side by side (FB_* settings from the environment)
cd ~/thumby-color/mote; D=$(mktemp -d); . ~/thumby-color/gemroad_work/env.sh >/dev/null; L=$(echo $2 | tr ' ' '\n' | sort -n | tail -1)
(cd $D; SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy MOTE_AUTORUN=1 MOTE_DT_MS=33 MOTE_REC=. MOTE_REC_N=$((L+1)) timeout 100 ~/thumby-color/mote/build_host/mote_host ~/thumby-color/mote/games/kickabout/build/Kickabout.so > log 2>&1)
$PY - "$D" "$1" "${3:-3}" $2 <<'P'
import sys,glob; from PIL import Image; d,o,k,*f=sys.argv[1:]; k=int(k); F=sorted(glob.glob(d+'/*.ppm')); L=[Image.open(F[int(i)]).resize((128*k,128*k),0) for i in f if int(i)<len(F)]; n=min(4,len(L)); im=Image.new('RGB',(n*(128*k+6),-(-len(L)//n)*(128*k+6))); [im.paste(p,(i%n*(128*k+6),i//n*(128*k+6))) for i,p in enumerate(L)]; im.save(o); print(len(F),im.size)
P
