#!/usr/bin/env python3
"""puts chosen sketches together with design/names.txt into levels/levels.txt: assemble.py key=file ..."""
import sys, os
D = os.path.dirname(os.path.abspath(__file__)); pick = dict(a.split('=') for a in sys.argv[1:]); out = ['# Sepia: every level. Ground on the left (. sand, w weed, c coral, r slate, # rock, ~ trench, D den), things on the right:',
 '# @ you  * pearl  o boulder  ^>v< eel  urdl barracuda  NESW parrotfish  nesw lanternfish. Bake with design/check (see design/README.md).', '']
for l in open(D + '/names.txt'):
    if l.startswith('#') or not l.strip(): continue
    k, name, need, text = l.rstrip('\n').split('|')
    if k not in pick: print('no pick for', k); continue
    t = open(pick[k]).read().split('\n'); rows = [r for r in t if len(r) == 20 and r[9:11] == '  '][:8]; skin = [r for r in t if r.startswith('skin ')][0]
    out += ['name ' + name, skin] + (['noflash'] if k[0] in 'ab' else []) + (['need ' + need] if need else []) + (['text ' + text] if text else []) + rows + ['']
open(D + '/../levels/levels.txt', 'w').write('\n'.join(out))
