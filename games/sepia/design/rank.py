#!/usr/bin/env python3
"""the layouts found for ideas3.txt, best first: rank.py FOLDER [key...]. Reads FOLDER/out/<key>.<seed>.txt from sketch2, writes FOLDER/rank.json"""
import sys, os, re, glob, json
F = sys.argv[1]; want = sys.argv[2:]; keys = [l.split()[0] for l in open(os.path.dirname(os.path.abspath(__file__)) + '/ideas3.txt') if l.strip()]; O = {}
for k in keys:
    if want and k not in want: continue
    L = []
    for f in glob.glob(f'{F}/out/{k}.*.txt'):
        t = open(f).read().split('\n'); m = re.match(r'score ([-\d.]+) (\w+) why(.*?) way (-?\d+) pearl (-?\d+)', t[0])
        if m: L.append((m[2] == 'ALL', float(m[1]), f, m[3].strip(), int(m[4]), int(m[5])))
    L.sort(reverse=True); O[k] = L; print(k, f'{sum(x[0] for x in L)}/{len(L)} right |', '; '.join(f"{os.path.basename(x[2])[:-4]} {x[1]:.0f} {'' if x[0] else '(' + x[3] + ')'} {x[4]}/{x[5]}" for x in L[:4]))
json.dump(O, open(F + '/rank.json', 'w'))
