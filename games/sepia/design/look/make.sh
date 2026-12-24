#!/bin/bash
# make.sh [work folder]: draws every picture of the game and writes src/look.h (about a minute). The letters choose the eel, the pearl, the home and the coral from opts.py.
cd "$(dirname "$0")/../.."; W=${1:-/tmp/sepia-look}; mkdir -p "$W"
python3 design/look/creat.py "$W" & python3 design/look/scene.py "$W" & python3 design/look/things.py "$W" & python3 design/look/dive.py "$W" & wait
python3 design/look/opts.py "$W"; python3 design/look/floors.py "$W"; python3 design/look/rocks.py "$W"; python3 design/look/pack.py "$W" ${SEL:-AGMB} ${CORAL:-mix7} ${STONE:-crags2}      # CORAL: mix1 to mix7, from floors.py; STONE: from rocks.py
