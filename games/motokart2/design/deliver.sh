#!/bin/bash
# Builds MotoKart 2 for the Thumby Color and for the TrimUI (Hammer) zip, and copies both to /tmp and ~/thumby-color.   deliver.sh
set -e; cd ~/thumby-color/mote; G=games/motokart2; rm -f $G/build/MotoKart2.mote; rm -rf $G/build/hammer
./tools/mote build $G --device 2>&1 | grep -E "error|device module"
timeout 110 docker run --rm --user "$(id -u):$(id -g)" -v "$PWD":/src -w /src mote-trimui bash -c "./android/tools/build_modules.sh --abi linux-aarch64 --out /src/$G/build/hammer motokart2" 2>&1 | grep ok
Z=$(mktemp -d); cp ~/thumby-color/Mote-trimui-brick.zip $Z/; mkdir -p $Z/Mote/games; cp $G/build/hammer/libmg_motokart2.so $Z/Mote/games/; (cd $Z; zip -q Mote-trimui-brick.zip Mote/games/libmg_motokart2.so; unzip -tq Mote-trimui-brick.zip; echo games $(unzip -l Mote-trimui-brick.zip | grep -c libmg_))
for d in /tmp ~/thumby-color; do cp $G/build/MotoKart2.mote $d/MotoKart2.mote; cp $Z/Mote-trimui-brick.zip $d/; done; rm -r $Z; ls -l /tmp/MotoKart2.mote /tmp/Mote-trimui-brick.zip
