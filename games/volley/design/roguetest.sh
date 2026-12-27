# roguetest.sh out [extra gcc flags]: build the test of whole runs (from the repo root)
O=$1; shift; gcc -O2 -w -DMOTE_HOST=1 $(for q in core math render assets input physics audio; do echo -Iengine/$q; done) -Isdk -Igames/volley/src "$@" games/volley/design/roguetest.c -lm -o $O
