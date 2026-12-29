#!/bin/bash
# How well the football flows, for some values of the knobs in play.inc.   flow.sh "LOSS=.05 CALM=.05" "LOSS=.1" ...  (each: 24 matches, about 3 s, eight at a time)
cd "$(dirname "$0")/.."; O=~/thumby-color/football_work/flow; gcc -O2 -w -Isrc design/sim.c -lm -o $O || exit 1
printf '%s\n' "$@" | xargs -P 8 -I{} sh -c 'r=$(env {} '$O' 24 ${LV:-3} ${LV:-3}); echo "{} | $(echo "$r" | sed -n "/won/s/.*goals/goals/p" | cut -c1-140) | $(echo "$r" | grep flow | cut -c9-) | $(echo "$r" | grep -oE "tackles [0-9.]+ slides [0-9.]+|corners [0-9.]+ fouls [0-9.]+|longest.*" | tr "\n" " ")"' | sort
