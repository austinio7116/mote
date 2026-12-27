#!/bin/bash
# Builds Ironstride for the Thumby Color and for the TrimUI (Hammer) zip, and copies both to /tmp and ~/thumby-color.   deliver.sh VERSION
set -e; cd ~/thumby-color/mote; V=$1
./tools/mote build games/ironstride --device 2>&1 | grep -E "error|device module"
timeout 110 docker run --rm --user "$(id -u):$(id -g)" -v "$PWD":/src -w /src mote-trimui bash -c "./android/tools/build_modules.sh --abi linux-aarch64 --out /src/games/ironstride/build/hammer ironstride" 2>&1 | grep ok
Z=$(mktemp -d); cp ~/thumby-color/Mote-trimui-brick.zip $Z/; mkdir -p $Z/Mote/games; cp games/ironstride/build/hammer/libmg_ironstride.so $Z/Mote/games/; (cd $Z; zip -q Mote-trimui-brick.zip Mote/games/libmg_ironstride.so; unzip -tq Mote-trimui-brick.zip; echo games $(unzip -l Mote-trimui-brick.zip | grep -c libmg_); unzip -p Mote-trimui-brick.zip Mote/games/libmg_ironstride.so | grep -ac "$V")
grep -ac "$V" games/ironstride/build/Ironstride.mote
for d in /tmp ~/thumby-color; do cp games/ironstride/build/Ironstride.mote $d/Ironstride.mote; cp $Z/Mote-trimui-brick.zip $d/; done; rm -r $Z; ls -l /tmp/Ironstride.mote /tmp/Mote-trimui-brick.zip
