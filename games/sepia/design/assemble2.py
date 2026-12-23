#!/usr/bin/env python3
"""puts the second chapter after the first in levels/levels.txt: assemble2.py folder, with one <key>.txt from polish2 per line of names2.txt"""
import os, sys
D = os.path.dirname(os.path.abspath(__file__)); P = D + '/../levels/levels.txt'; MARK = '# ---- chapter two'
s = open(P).read().split(MARK)[0].rstrip('\n') + '\n\n' + MARK + ': also _ pale sand, ^>v< on the left a current, b garden shut, B garden open; / ` mirror shells, i ink sac, m mimic\n\n'; n = 0
for l in open(D + '/names2.txt'):
    if l.startswith('#') or not l.strip(): continue
    k, name, need, text = l.rstrip('\n').split('|'); t = open(f'{sys.argv[1]}/{k}.txt').read().split('\n'); rows = [r for r in t if len(r) == 20 and r[9:11] == '  ' and ' ' not in r[:9] + r[11:]][-8:]; skin = [r for r in t if r.startswith('skin ')][-1]
    assert len(rows) == 8, k; s += '\n'.join(['name ' + name, skin, 'need ' + need] + (['text ' + text] if text else []) + rows) + '\n\n'; n += 1
open(P, 'w').write(s); print(n, 'levels')
