# clip.sh name frames ENV=...  -> name.mkv + name/audio.raw
n=$1 N=$2 F=${FILM:-/tmp/film}; shift 2; D=$F/$n; rm -rf $D; mkdir -p $D; d=$(mktemp -d /tmp/cl.XXXX); cd $d
env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy MOTE_AUTORUN=1 MOTE_DT_MS=33.333 BW_LOG=1 BW_LUCK=1 BW_LONG=28 MOTE_REC=$D MOTE_REC_N=$N "$@" timeout 90 ~/thumby-color/mote/build_host/mote_host ~/thumby-color/mote/games/stowaway/build/Stowaway.so 2>$F/$n.log >/dev/null & P=$!
python3 ~/thumby-color/mote/games/stowaway/promo/feed.py $D $F/$n.mkv $P
