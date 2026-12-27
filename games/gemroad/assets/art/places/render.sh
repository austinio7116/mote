#!/bin/bash
# places.sh size samples list1 list2 list3 : three at a time, five threads each
. ~/thumby-color/gemroad_work/env.sh; cd $G/assets/art; B=~/thumby-color/tools_blender/blender-4.5.18-linux-x64/blender; r=$1; s=$2; shift 2
for l in "$@"; do timeout 580 $B -b --factory-startup -P places/scenes.py -- $l $r $s 2>&1 | grep --line-buffered -E -A9 "^PLACE|^Error"| grep -v --line-buffered Fra: & done; wait
