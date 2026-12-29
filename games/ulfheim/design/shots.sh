#!/bin/bash
# shots.sh name:frame:ENV=1,ENV=2 ... : plays in parallel with the test player and lays the pictures side by side in $SP/h/s.png
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy MOTE_AUTORUN=1 MOTE_DT_MS=16.667; R=$(cd "$(dirname "$0")/../../.." && pwd); O=$SP/h; rm -f $O/*.ppm; mkdir -p $O
for a in "$@"; do IFS=: read n f e <<< "$a"; (mkdir -p $O/$n; cd $O/$n; env HF_BOT=1 HF_LOG=1 ${e//,/ } MOTE_SHOT=$O/$n.ppm MOTE_SHOT_FRAME=$f timeout 55 $R/build_host/mote_host $R/games/ulfheim/build/Ulfheim.so > $O/$n.log 2>&1; echo "$n exit $?" >> $O/exits) & done; wait
python3 - "$@" <<'P'
from PIL import Image; import os,sys; p=os.environ['SP']+'/h/'; k=[a.split(':')[0] for a in sys.argv[1:]]; c=min(4,len(k)); o=Image.new('RGB',(c*390,(len(k)+c-1)//c*390))
for i,n in enumerate(k):
    try: o.paste(Image.open(p+n+'.ppm').resize((384,384),0),(i%c*390,i//c*390))
    except Exception as e: print('no picture',n)
o.save(p+'s.png')
P
