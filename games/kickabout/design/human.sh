#!/bin/bash
# the button robot against every level: a beginner (0.2), somebody decent (0.6), a good player (1)
cd "$(dirname "$0")/.."; O=~/thumby-color/football_work/sim; gcc -O2 -w -Isrc design/sim.c -lm -o $O || exit 1; export O
for s in 0.2 0.6 1; do for l in 1 2 3 4 5; do echo $s $l; done; done | xargs -P 8 -L1 bash -c 'echo "robot $0 against level $1: $(BOT=$0 $O 30 3 $1 | grep won)"' | sort
