#!/bin/bash
# makes every picture and model again
cd "$(dirname "$0")"; P=~/miniconda3/bin/python3; export OPENBLAS_NUM_THREADS=4
for n in brack ilve; do $P build.py $n || exit 1; done; $P place.py; $P moves.py
