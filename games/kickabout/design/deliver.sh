#!/bin/bash
# Builds Kickabout for the Thumby Color and for the TrimUI (Hammer) zip, and copies both to /tmp and ~/thumby-color.   deliver.sh VERSION
set -e; cd ~/thumby-color/mote; V=$1
./tools/mote build games/kickabout --device 2>&1 | grep -E "error|device module"
timeout 110 docker run --rm --user "$(id -u):$(id -g)" -v "$PWD":/src -w /src mote-trimui bash -c "./android/tools/build_modules.sh --abi linux-aarch64 --out /src/games/kickabout/build/hammer kickabout" 2>&1 | grep ok
Z=$(mktemp -d); cp ~/thumby-color/Mote-trimui-brick.zip $Z/; mkdir -p $Z/Mote/games; cp games/kickabout/build/hammer/libmg_kickabout.so $Z/Mote/games/; (cd $Z; zip -qd Mote-trimui-brick.zip Mote/games/libmg_football.so Mote/games/libmg_underdogs.so 2>/dev/null || true; zip -q Mote-trimui-brick.zip Mote/games/libmg_kickabout.so; unzip -tq Mote-trimui-brick.zip; echo games $(unzip -l Mote-trimui-brick.zip | grep -c libmg_); unzip -p Mote-trimui-brick.zip Mote/games/libmg_kickabout.so | grep -ac "$V")
grep -ac "$V" games/kickabout/build/Kickabout.mote
for d in /tmp ~/thumby-color; do cp games/kickabout/build/Kickabout.mote $d/Kickabout.mote; cp $Z/Mote-trimui-brick.zip $d/; done; rm -r $Z; ls -l /tmp/Kickabout.mote /tmp/Mote-trimui-brick.zip
