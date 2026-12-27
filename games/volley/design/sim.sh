# sim.sh out [extra gcc flags]: build the match simulator (run from the repo root)
O=$1; shift; gcc -O2 -ffast-math -w -DMOTE_HOST=1 $(for q in core math render assets input physics audio; do echo -Iengine/$q; done) -Isdk -Igames/volley/src "$@" games/volley/design/sim.c -lm -o $O
