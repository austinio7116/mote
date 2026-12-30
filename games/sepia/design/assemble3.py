#!/usr/bin/env python3
"""puts the third chapter after the first two in levels/levels.txt: assemble3.py FOLDER, with FOLDER/pol/<key>.txt from polish2 for each line of names3.txt and FOLDER/polmeas.json (thinking moves)"""
import os, sys, json
D = os.path.dirname(os.path.abspath(__file__)); P = D + '/../levels/levels.txt'; MARK = '# ---- chapter three'; F = sys.argv[1]; M = json.load(open(F + '/polmeas.json'))
need = {}
for l in open(D + '/ideas3.txt'):
    w = l.split(); need[w[0]] = next((x[5:].replace(',', ' ') for x in w if x.startswith('need=')), '')
E = [l.rstrip('\n').split('|') for l in open(D + '/names3.txt') if l.strip() and l[0] != '#']
def hard(e): k = e[0]; return -99 if k[1] == '1' and k[0] in 'abcdefg' else 999 if k == 'l5' else 2 * M[k][0] + M[k][1] + .05 * M[k][5]
s = open(P).read().split(MARK)[0].rstrip('\n') + '\n\n' + MARK + ': easy to hard, everything from both chapters\n\n'; n = 0
for w in 'abcdefghijkl':
    for k, name, text in sorted((e for e in E if e[0][0] == w), key=hard):
        t = open(f'{F}/pol/{k}.txt').read().split('\n'); rows = [r for r in t if len(r) == 20 and r[9:11] == '  ' and ' ' not in r[:9] + r[11:]][-8:]; skin = [r for r in t if r.startswith('skin ')][-1]; assert len(rows) == 8, k
        s += '\n'.join(['name ' + name, skin] + (['need ' + need[k]] if need[k] else []) + (['text ' + text] if text else []) + rows) + '\n\n'; n += 1; print(k, name, M[k][:2], M[k][5:])
open(P, 'w').write(s); print(n, 'levels')
