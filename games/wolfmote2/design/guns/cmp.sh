# bash cmp.sh OUT g:f,f g:f,f ... : a few frames of several guns on one picture
o=$1; shift; W=~/thumby-color/remaster_work/wolfmote; i=0; for a in "$@"; do python3 arms.py $W/g/_$i.png $a; i=$((i+1)); done; python3 - $o $i <<'P'
import sys,os; from PIL import Image; W=os.path.expanduser('~/thumby-color/remaster_work/wolfmote/g/'); L=[Image.open(W+'_%d.png'%k).copy() for k in range(int(sys.argv[2]))]; o=Image.new('RGB',(max(i.width for i in L),sum(i.height for i in L))); y=0
for i in L: o.paste(i,(0,y)); y+=i.height
o.save(sys.argv[1])
P
rm -f $W/g/_*.png
