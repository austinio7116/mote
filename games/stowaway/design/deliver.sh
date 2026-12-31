#!/bin/bash
# Builds Stowaway for the Thumby Color and for the TrimUI (Hammer) zip, and copies both to /tmp and ~/thumby-color.   deliver.sh VERSION [open]
# open: every deck can be chosen on the SHORTCUT page from the start. For the user's own device only, NEVER for a release (the page says TEST BUILD)
set -e; cd ~/thumby-color/mote; V=$1; F=games/stowaway/cflags; rm -f $F; if [ "$2" = open ]; then trap "rm -f $F" EXIT; echo -DALL_OPEN > $F; fi
./tools/mote build games/stowaway --device 2>&1 | grep -E "error|device module"
timeout 110 docker run --rm --user "$(id -u):$(id -g)" -v "$PWD":/src -w /src mote-trimui bash -c "./android/tools/build_modules.sh --abi linux-aarch64 --out /src/games/stowaway/build/hammer stowaway" 2>&1 | grep ok
Z=$(mktemp -d); cp ~/thumby-color/Mote-trimui-brick.zip $Z/; mkdir -p $Z/Mote/games; cp games/stowaway/build/hammer/libmg_stowaway.so $Z/Mote/games/; (cd $Z; zip -q Mote-trimui-brick.zip Mote/games/libmg_stowaway.so; unzip -tq Mote-trimui-brick.zip; echo games $(unzip -l Mote-trimui-brick.zip | grep -c libmg_); unzip -p Mote-trimui-brick.zip Mote/games/libmg_stowaway.so | grep -ac "$V")
grep -ac "$V" games/stowaway/build/Stowaway.mote
echo open in: $(grep -ac 'ALL DECKS OPEN' games/stowaway/build/Stowaway.mote) $(grep -ac 'ALL DECKS OPEN' games/stowaway/build/hammer/libmg_stowaway.so)
for d in /tmp ~/thumby-color; do cp games/stowaway/build/Stowaway.mote $d/Stowaway.mote; cp $Z/Mote-trimui-brick.zip $d/; done; rm -r $Z; ls -l /tmp/Stowaway.mote /tmp/Mote-trimui-brick.zip
