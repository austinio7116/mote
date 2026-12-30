#!/bin/bash
# Builds Grimhold 3D (was WolfMote 2; folder and library keep the name wolfmote2, so that saves on the TrimUI stay) for the Thumby Color and for the TrimUI (Hammer) zip, and copies both to /tmp and ~/thumby-color.   deliver.sh
set -e; cd ~/thumby-color/mote; G=games/wolfmote2; rm -f $G/build/*.mote; rm -rf $G/build/hammer
./tools/mote build $G --device 2>&1 | grep -E "error|device module"
timeout 110 docker run --rm --user "$(id -u):$(id -g)" -v "$PWD":/src -w /src mote-trimui bash -c "./android/tools/build_modules.sh --abi linux-aarch64 --out /src/$G/build/hammer wolfmote2" 2>&1 | grep ok
Z=$(mktemp -d); cp ~/thumby-color/Mote-trimui-brick.zip $Z/; mkdir -p $Z/Mote/games; cp $G/build/hammer/libmg_wolfmote2.so $Z/Mote/games/; (cd $Z; zip -q Mote-trimui-brick.zip Mote/games/libmg_wolfmote2.so; unzip -tq Mote-trimui-brick.zip; echo games $(unzip -l Mote-trimui-brick.zip | grep -c libmg_))
for d in /tmp ~/thumby-color; do cp $G/build/Grimhold3D.mote $d/Grimhold3D.mote; rm -f $d/WolfMote2.mote; cp $Z/Mote-trimui-brick.zip $d/; done; rm -r $Z; if [ -d /tmp/new-games ]; then cp $G/build/Grimhold3D.mote /tmp/new-games/; rm -f /tmp/new-games/WolfMote2.mote; fi; ls -l /tmp/Grimhold3D.mote /tmp/Mote-trimui-brick.zip
