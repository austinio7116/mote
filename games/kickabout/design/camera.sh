#!/bin/bash
# camera.sh A.so [B.so ...]: what the camera shows in the same six matches (robot with the buttons, level 3), for each build
D=$(mktemp -d); for so in "$@"; do n=$(basename $so .so); for s in 1 2 3 4 5 6; do echo "$so $s $D/$n.$s"; done; done | xargs -P 8 -L 1 bash -c 'mkdir -p $2; cd $2; nice env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy MOTE_AUTORUN=1 MOTE_DT_MS=33 FB_CAM=1 FB_NOREP=1 FB_HOME=$1 FB_AWAY=$(($1+6)) FB_BOT=1 FB_LEVEL=3 FB_SEED=$1 MOTE_REC=. MOTE_REC_N=2500 timeout 90 ~/thumby-color/mote/build_host/mote_host $0 2>/dev/null | grep ^CAM > log; rm -f *.ppm audio.raw' 
python3 - $D "$@" <<'P'
import sys,os,glob,numpy as np
d,*S=sys.argv[1:]
for so in S:
    n=os.path.basename(so)[:-3]; a=np.vstack([np.loadtxt(f,usecols=range(1,12)) for f in sorted(glob.glob(f'{d}/{n}.*/log'))]); st,o,bx,by,seen,ahead,aim,back,thr,ctl,sp=a.T
    play=st==2; us=play&(o==0); them=play&(o==1)
    print(f'{n:8s} attack: sees {np.median(ahead[us]):.0f} px ahead (worst tenth {np.percentile(ahead[us],10):.0f}), {seen[us].mean():.1f} team-mates, pass target in view {100*aim[us&(aim>=0)].mean():.0f}% | defence: {back[them].mean():.1f} of {thr[them].mean():.1f} opponents behind the ball in view, own man in view {100*ctl[them].mean():.0f}% | ball out of view {100*((bx<3)|(bx>125)|(by<14)|(by>126))[play].mean():.2f}% | camera px a picture: middle {np.median(sp[play]):.1f}, fastest 1% {np.percentile(sp[play],99):.1f}  ({us.sum()} {them.sum()})')
P
python3 ~/thumby-color/mote/games/kickabout/design/camera_smooth.py $D "$@"      # how calm it is: always look at both
rm -r $D
