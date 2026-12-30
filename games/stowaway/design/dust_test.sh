#!/bin/bash
# builds the test of the copying machine: dust_test.sh <out>      (SAN=1: with the memory checker)
G="$(cd "$(dirname "$0")/.." && pwd)"; M=${MOTE:-$HOME/thumby-color/mote}; I=$(find $M/sdk $M/engine -name '*.h' -printf '-I%h\n' | sort -u | tr '\n' ' '); gcc -O2 -w ${SAN:+-fsanitize=address,undefined -g} -DMOTE_HOST $I $G/design/dust_test.c -o "${1:-/tmp/dust_test}" -lm
