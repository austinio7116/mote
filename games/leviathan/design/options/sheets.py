#!/usr/bin/env python3
"""The design options in designs.txt as two sheets: the crew and the drowned, next to what is in the game. python3 sheets.py [folder]"""
import sys, os; H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(H, '../../assets'))
import people as P
from PIL import Image, ImageDraw, ImageFont
F = lambda n: ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', n); out = sys.argv[1] if len(sys.argv) > 1 else H; O = {}
for b in open(os.path.join(H, 'designs.txt')).read().split('@')[1:]:
    L = b.rstrip('\n').split('\n'); t = L[0].split(); g = L[1:]; bad = [r for r in g if len(r) > 20]; assert len(g) <= 21 and not bad, (t[:2], len(g), bad)
    pal = dict(x.split('=') for x in t[2:] if '=' in x); miss = {c for r in g for c in r if c != '.'} - set(pal) - set(P.BASE); assert not miss, (t[:2], miss)
    n = '_' + t[0] + t[1]; w = P.A[t[0]]; P.A[n] = ({**w[0], **pal}, '\n' + '\n'.join(['.' * 20] * (21 - len(g)) + [r.ljust(20, '.') for r in g]), w[2] if '*' in t else [], []); O[t[0], t[1]] = P.finish(P.person(n, 0))
def sheet(L, name, sq):
    im = Image.new('RGB', (150 + 5 * 235, 44 + len(L) * 172), (34, 72, 108)); d = ImageDraw.Draw(im); [d.text((150 + i * 235 + 60, 8), t, (255, 255, 255), font=F(22)) for i, t in enumerate(('NOW', 'A', 'B', 'C', 'D'))]
    for r, k in enumerate(L):
        y = 44 + r * 172; d.rectangle((0, y, im.width, y + 171), fill=(34, 72, 108) if r % 2 else (42, 84, 120)); d.text((10, y + 70), k.upper(), (255, 236, 170), font=F(17))
        for i, a in enumerate([P.finish(P.person(k, 0))] + [O[k, c] for c in 'ABCD']):
            q = Image.fromarray(a, 'RGBA'); x = 150 + i * 235; b = q.resize((140, 147), 0); im.paste(b, (x, y + 12), b); d.rectangle((x + 154, y + 102, x + 195, y + 143), fill=sq); s = q.resize((60, 63), 0); im.paste(s, (x + 145, y + 78), s)
    im.save(os.path.join(out, name + '.png')); print(name, im.size)
sheet(P.CREW[1:], 'crew_options', (78, 190, 255)); sheet(P.FOE[:6], 'enemy_options', (255, 58, 62))
