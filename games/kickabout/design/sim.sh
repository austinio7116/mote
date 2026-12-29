#!/bin/bash
# sim.sh ARGS...: builds and runs design/sim.c. Without arguments: the usual questions, side by side.
cd "$(dirname "$0")/.."; O=~/thumby-color/football_work/sim; gcc -O2 -w -Isrc design/sim.c -lm -o $O || exit 1; [ $# -gt 0 ] && exec $O "$@"
q() { echo "== $1"; shift; $O "$@"; }; export -f q; export O
printf '%s\n' "even_level_3 60 3 3" "even_level_5 60 5 5" "even_level_1 60 1 1" "level_4_v_3 60 4 3" "level_5_v_1 60 5 1" "quality_8_v_4 60 3 3 8 4" "433_v_442 60 3 3 6 6 1 0" "352_v_442 60 3 3 6 6 2 0" | xargs -P 6 -L1 bash -c 'x=$('"$O"' "${@:1}"); echo "== $0"; echo "$x"'
