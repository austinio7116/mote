#!/bin/bash
# builds the test: gen_test.sh <out>
cd "$(dirname "$0")/../../.."; I=$(find sdk engine -name '*.h' -printf '-I%h\n' | sort -u | tr '\n' ' '); gcc -O2 -w ${SAN:+-fsanitize=address,undefined -g} -DMOTE_HOST $I games/stowaway/design/gen_test.c -o "${1:-/tmp/gen_test}" -lm
