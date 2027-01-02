#!/bin/bash
# deliver.sh : builds, puts the .mote and both Hammer zips where they belong, and says which version each one holds
cd "$(dirname "$0")/../../.." || exit 1; L=~/thumby-color/remaster_work/polish/deliver.lock; V=$(grep -o 'VERSION("[0-9.]*")' games/fallingring/src/game.c | grep -o '[0-9.]*[0-9]')
./tools/mote build games/fallingring --device 2>&1 | tail -1; git checkout -q -- tools/__pycache__
docker run --rm --user "$(id -u):$(id -g)" -v "$PWD":/src -w /src mote-trimui bash -c './android/tools/build_modules.sh --abi linux-aarch64 fallingring; $STRIP --strip-unneeded -o build_trimui/libmg_fallingring.so build_android/modules/linux-aarch64/libmg_fallingring.so' 2>&1 | tail -1
Z=~/thumby-color/remaster_work/crystal/zip; cp build_trimui/libmg_fallingring.so $Z/Mote/games/; for d in /tmp ~/thumby-color /tmp/new-games; do cp games/fallingring/build/TheFallingRing.mote $d/; done
cd $Z && flock $L bash -c 'zip -q ~/thumby-color/Mote-trimui-brick.zip Mote/games/libmg_fallingring.so && cp ~/thumby-color/Mote-trimui-brick.zip /tmp/ && timeout 100 bash ~/thumby-color/remaster_work/new_games_zip.sh | tail -1'
for z in /tmp/Mote-trimui-brick.zip /tmp/Mote-trimui-brick-new-games.zip; do echo "$z $(unzip -p $z '*libmg_fallingring.so' | strings | grep -cx "$V") of $V"; done; echo "mote $(strings /tmp/TheFallingRing.mote | grep -c "^$V") of $V, $(stat -c %s /tmp/TheFallingRing.mote) bytes"
