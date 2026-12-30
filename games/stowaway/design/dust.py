#!/usr/bin/env python3
"""The copying machine's rooms: rooms/dust.txt (the lines that begin with ;@ ;b ;r) -> src/dust_rooms.h.
The runs of the copies are in design/dust_runs.txt, played by `dust_test record`; after any change to a room run: python3 design/dust.py; bash design/dust_test.sh OUT; OUT record > design/dust_runs.txt; python3 design/dust.py"""
import os
H = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); PLACE = 'wild flooded furnace cargo infested hulk comet hole'.split(); KIND = 'firm crumb slide lift blink'.split(); HOW = 'stand early late down ride short wait slide miss'.split()
R = []; runs = {}
for l in open(H + '/rooms/dust.txt'):
    w = l[2:].split()
    if l.startswith(';@') and '|' in l and not l.startswith(';@ name'): f = [q.strip() for q in l[2:].split('|')]; R.append(dict(n=f[0], k=sum(1 << PLACE.index(q) for q in f[1].split()), at=f[2].split(), per=f[3], edge=f[4].split(), slip=f[5], b=[], r=None))
    elif l.startswith(';b') and w[0].isdigit(): v = w[:3] + [str(KIND.index(w[3]))] + (w[4:] + w[:2])[:2] + (w[6:] + ['0'])[:1] + (w[7:] + ['0'])[:1]; R[-1]['b'].append(v if len(w) > 4 else w[:3] + [str(KIND.index(w[3]))] + w[:2] + ['0', '0'])
    elif l.startswith(';r') and w[0] in HOW: R[-1]['r'] = (HOW.index(w[0]), int(w[1]))
p = H + '/design/dust_runs.txt'
if os.path.exists(p):
    for l in open(p): a = l.split(); runs[a[0]] = a[1:] if a else []
o = '/* made by design/dust.py from rooms/dust.txt and design/dust_runs.txt: do not edit */\n'
for q in R:
    assert q['b'][0][3] == q['b'][-1][3] == '0' and len(q['b']) <= 7, q['n']; assert len(q['slip']) <= 20
    o += f"static const Block DB_{q['n']}[] = {{ " + ', '.join('{ ' + ', '.join(b) + ' }' for b in q['b']) + ' };\n'; g = runs.get(q['n'], ['0'] * 4); o += f"static const uint8_t DG_{q['n']}[] = {{ " + ','.join(g) + ' };\n'
o += f'#define NDROOM {len(R)}\nstatic const DRoom DROOM[NDROOM] = {{\n' + ''.join(f"    {{ {q['at'][0]}, {q['at'][1]}, {len(q['b'])}, {q['per']}, {q['edge'][0]}, {q['edge'][1]}, {q['k']}, \"{q['slip']}\", DB_{q['n']}, DG_{q['n']}, {len(runs.get(q['n'], '0000'))} }},      /* {i} {q['n']} */\n" for i, q in enumerate(R)) + '};\n'
o += '#ifdef MOTE_HOST\nstatic const uint8_t DSLIP[NDROOM][2] = { ' + ', '.join('{ %d, %d }' % q['r'] for q in R) + ' }; static const char *const DNAME[NDROOM] = { ' + ', '.join('"%s"' % q['n'] for q in R) + ' };      /* for design/dust_test.c */\n#endif\n'
open(H + '/src/dust_rooms.h', 'w').write(o); print(len(R), 'rooms of dust,', sum(len(v) for v in runs.values()), 'bytes of runs')
