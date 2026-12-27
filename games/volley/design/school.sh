# school.sh out [extra gcc flags]: build the school of the bosses (from the repo root)
O=$1; shift; gcc -O3 -march=native -ffast-math -w -DMOTE_HOST=1 $(for q in core math render assets input physics audio; do echo -Iengine/$q; done) -Isdk -Igames/volley/src "$@" games/volley/design/school.c -lm -o $O
