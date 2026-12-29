#!/bin/bash
# Builds Ulfheim for the Thumby Color and for the TrimUI (Hammer) zip, and copies both to /tmp and ~/thumby-color.   deliver.sh VERSION
set -e; cd ~/thumby-color/mote; V=$1
./tools/mote build games/ulfheim --device 2>&1 | grep -E "error|device module"
timeout 110 docker run --rm --user "$(id -u):$(id -g)" -v "$PWD":/src -w /src mote-trimui bash -c "./android/tools/build_modules.sh --abi linux-aarch64 --out /src/games/ulfheim/build/hammer ulfheim" 2>&1 | grep ok
Z=$(mktemp -d); cp ~/thumby-color/Mote-trimui-brick.zip $Z/; mkdir -p $Z/Mote/games; cp games/ulfheim/build/hammer/libmg_ulfheim.so $Z/Mote/games/; zip -qd $Z/Mote-trimui-brick.zip Mote/games/libmg_holdfast.so 2>/dev/null || true; (cd $Z; zip -q Mote-trimui-brick.zip Mote/games/libmg_ulfheim.so; unzip -tq Mote-trimui-brick.zip; echo games $(unzip -l Mote-trimui-brick.zip | grep -c libmg_); unzip -p Mote-trimui-brick.zip Mote/games/libmg_ulfheim.so | grep -ac "$V")
grep -ac "$V" games/ulfheim/build/Ulfheim.mote
for d in /tmp ~/thumby-color; do cp games/ulfheim/build/Ulfheim.mote $d/Ulfheim.mote; cp $Z/Mote-trimui-brick.zip $d/; done; rm -r $Z; ls -l /tmp/Ulfheim.mote /tmp/Mote-trimui-brick.zip
