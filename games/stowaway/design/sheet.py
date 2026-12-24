#!/usr/bin/env python3
"""The four worlds side by side, from the running game: python3 design/sheet.py out.png"""
import glob, os, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from PIL import Image, ImageDraw, ImageFont
R = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..')) + '/'; G = R + 'games/stowaway/'
SHOTS = [('17,10', 'right:5-60 rb:14-40', 50), ('37,19', 'right:5-60 a:32-34', 40), ('52,19', 'lb:14-16 up:40-90', 78), ('20,19', 'left:5-46 b:14-16', 129)]
NAME = [('A  THE OLD HOUSE', 'A thimble-sized climber in a big house at night.', 'Thread for ropes, firecrackers for bombs, buttons for money. The cat hunts you if you linger.'), ('B  THE GREAT TREE', 'Inside a giant hollow tree that is slowly dying.', 'Vines for ropes, puffballs for bombs, amber for money. Frost creeps up after you.'), ('C  THE PAPER THEATRE', 'Inside a pop-up book of card and torn paper.', 'Ribbon for ropes, ink bottles for bombs, gold stars for money. Spilt ink floods the page.'), ('D  THE SEED SHIP', 'A lost greenhouse ship, overgrown and still flying.', 'Cable for ropes, fuel cells for bombs, seeds for money. The air runs out, room by room.')]
def shot(a):
    w, (pos, keys, n) = a; d = tempfile.mkdtemp(); subprocess.run([R + 'build_host/mote_host', G + 'build/Stowaway.so'], env=dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MOTE_AUTORUN='1', MOTE_DT_MS='16.667', MOTE_SHOT=d + '/o.ppm', MOTE_SHOT_FRAME=str(n), MOTE_KEYS=keys, BW_POS=pos, BW_QUIET='1', BW_WORLD=str(w)), cwd=d, capture_output=True); return Image.open(d + '/o.ppm').convert('RGB').resize((384, 384), 0)
with ThreadPoolExecutor(8) as ex: P = list(ex.map(shot, [(w, s) for w in range(4) for s in SHOTS]))
F = lambda s, b=1: ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf' % ('-Bold' if b else ''), s); LW = 330; o = Image.new('RGB', (LW + 4 * 394, 4 * 400 + 10), (24, 20, 34)); d = ImageDraw.Draw(o)
def wrap(s, f, w):
    L = ['']
    for q in s.split(): L = L[:-1] + [(L[-1] + ' ' + q).strip()] if d.textlength(L[-1] + ' ' + q, f) < w else L + [q]
    return L
for w in range(4):
    y = 10 + w * 400; d.text((14, y + 4), NAME[w][0], (255, 226, 140), F(22)); Y = y + 42
    for s in NAME[w][1:]:
        for l in wrap(s, F(16, 0), LW - 30): d.text((14, Y), l, (220, 214, 234), F(16, 0)); Y += 21
        Y += 8
    a = Image.open(G + 'assets/hero%d.png' % w)
    for i, (r, c) in enumerate(((0, 0), (1, 1), (4, 1), (9, 2))): q = a.crop((c * 24, r * 20, c * 24 + 24, r * 20 + 20)).resize((72, 60), 0); o.paste(q, (8 + i * 76, y + 226), q)
    a = Image.open(G + 'assets/things%d.png' % w)
    for i, c in enumerate((8, 12, 3, 6, 15)): q = a.crop((c * 16, 0, c * 16 + 16, 16)).resize((48, 48), 0); o.paste(q, (14 + i * 60, y + 312), q)
    for i in range(4): o.paste(P[w * 4 + i], (LW + i * 394, y))
o.save(sys.argv[1]); print(o.size)
