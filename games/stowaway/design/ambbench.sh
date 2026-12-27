#!/bin/bash
cd "$(dirname "$0")/../../.."; I=$(find sdk engine -name '*.h' -printf '-I%h\n' | sort -u | tr '\n' ' '); gcc -O2 -w ${SAN:+-fsanitize=address,undefined -g} -DMOTE_HOST $I -Igames/stowaway/src games/stowaway/design/ambbench.c -o "$1" -lm
