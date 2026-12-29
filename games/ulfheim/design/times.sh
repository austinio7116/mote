# times.sh name:ENV,ENV ... : whole runs side by side, lengths of rounds
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy MOTE_AUTORUN=1 MOTE_DT_MS=16.667 HF_BOT=1 HF_TIMES=1 HF_SAFE=1 HF_QUICK=${Q:-20} HF_LOG=1; R=~/thumby-color/mote
for a in "$@"; do IFS=: read n e <<< "$a"; mkdir -p $SP/t/$n; (cd $SP/t/$n; env ${e//,/ } MOTE_SHOT=$SP/t/$n.ppm MOTE_SHOT_FRAME=400000 timeout 85 $R/build_host/mote_host $R/games/ulfheim/build/Ulfheim.so >$SP/t/$n.log 2>&1) & done; wait 2>/dev/null
for a in "$@"; do n=${a%%:*}; echo "== $n $(grep -oE '^pieces [0-9]+' $SP/t/$n.log | tail -1)"; grep "^TIME" $SP/t/$n.log | awk '{gsub(",","");printf "w%s %ss r%s h%s|",$3,$5,$NF,$(NF-2)}'; echo; done
