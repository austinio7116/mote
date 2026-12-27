#!/bin/bash
# shots.sh game.so outdir : a picture of every screen of the Gem Road
SO=$1; O=$2; mkdir -p $O; export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy MOTE_AUTORUN=1 MOTE_DT_MS=33 OMP_NUM_THREADS=1; H=$(cd $(dirname $0)/../../..; pwd)/build_host/mote_host
s() { local n=$1 f=$2; shift 2; local d=$(mktemp -d); ( cd $d; env GEM_SEED=5 "$@" MOTE_SHOT=$O/$n.ppm MOTE_SHOT_FRAME=$f timeout 60 $H $SO >/dev/null 2>&1 ); rm -rf $d; }
N="GEM_NEXT=125"
s 00title 60 & s 01story 40 GEM_GO=story GEM_N=0 & s 02story 40 GEM_GO=story GEM_N=1 & s 03story 40 GEM_GO=story GEM_N=2 & s 04map 40 $N GEM_GO=map & s 05arrive 60 $N GEM_GO=arrive GEM_N=6 & s 06stop 40 $N GEM_GO=stop GEM_N=6 & s 07card 40 $N GEM_GO=card GEM_N=65 & wait
s 08play 70 $N GEM_GO=play GEM_N=2 & s 09play 70 $N GEM_GO=play GEM_N=35 & s 10play 70 $N GEM_GO=play GEM_N=57 & s 11play 70 $N GEM_GO=play GEM_N=68 & s 12play 70 $N GEM_GO=play GEM_N=93 & s 13play 70 $N GEM_GO=play GEM_N=119 & s 14play 70 $N GEM_GO=play GEM_N=146 & s 15play 70 $N GEM_GO=play GEM_N=199 & wait
s 16win 80 $N GEM_GO=win GEM_N=33 & s 17lose 60 $N GEM_GO=lose GEM_N=33 & s 18reveal 70 $N GEM_GO=reveal GEM_N=7 & s 19cab 30 $N GEM_GO=cab GEM_N=3 & s 20end 60 GEM_NEXT=210 GEM_GO=end & s 21pause 90 $N GEM_GO=play GEM_N=12 MOTE_KEYS="menu:75-77" & s 22tray 90 $N GEM_GO=play GEM_N=12 MOTE_KEYS="rb:75-77" & s 23map 30 GEM_NEXT=35 GEM_GO=map & wait
