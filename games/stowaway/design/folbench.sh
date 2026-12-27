#!/bin/bash
cd "$(dirname "$0")/../../.."; I=$(find sdk engine -name '*.h' -printf '-I%h\n' | sort -u | tr '\n' ' '); gcc -O2 -ffast-math -w ${SAN:+-fsanitize=address,undefined -g} -DMOTE_HOST $I -Igames/stowaway/src games/stowaway/design/folbench.c -o "$1" -lm
