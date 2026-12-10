#!/usr/bin/env python3
"""We'll Be Millionaires -- authors the editable art under assets/ and the
launcher icon.png. Rerun, then `mote bake`. Our own look: no show branding."""
from PIL import Image, ImageDraw
import os
H = os.path.dirname(os.path.abspath(__file__)) + '/..'
A = H + '/assets/'
CLR = (0, 0, 0, 0)

# the pound sign: the UI font has none. Three colours side by side (6 x 9 each):
# white, gold, dark navy
P = ["..XXX.", ".X...X", ".X....", ".X....", "XXXX..", ".X....", ".X....", "XXXXXX", "......"]
cols = [(240, 240, 240), (255, 200, 60), (10, 14, 40)]
im = Image.new('RGBA', (18, 9), CLR)
for k, c in enumerate(cols):
    for y, r in enumerate(P):
        for x, ch in enumerate(r):
            if ch == 'X': im.putpixel((k * 6 + x, y), c + (255,))
im.save(A + 'pound.png')

# the top row: 50:50, ASK THE BAR (a pint), RING RODNEY (a phone), TAKE THE
# MONEY (a banknote). 14 x 11 each; row 0 ready, row 1 used (dim, crossed)
W, Hh = 14, 11
im = Image.new('RGBA', (W * 4, Hh * 2), CLR)
def icon(d, k, ox, oy, used):
    g = (lambda c: tuple(int(v * 0.35) + 20 for v in c)) if used else (lambda c: c)
    if k == 0:   # 50:50: a disc, half filled
        d.ellipse([ox + 2, oy + 1, ox + 11, oy + 10], outline=g((230, 230, 240)))
        d.pieslice([ox + 2, oy + 1, ox + 11, oy + 10], 90, 270, fill=g((230, 230, 240)))
    elif k == 1:  # a pint: amber with a white head
        d.polygon([(ox + 4, oy + 3), (ox + 10, oy + 3), (ox + 9, oy + 10), (ox + 5, oy + 10)], fill=g((225, 140, 30)))
        d.rectangle([ox + 4, oy + 1, ox + 10, oy + 3], fill=g((245, 240, 225)))
    elif k == 2:  # a handset
        c = g((120, 200, 255))
        d.rectangle([ox + 3, oy + 2, ox + 10, oy + 3], fill=c)
        d.rectangle([ox + 2, oy + 3, ox + 4, oy + 6], fill=c); d.rectangle([ox + 9, oy + 3, ox + 11, oy + 6], fill=c)
        d.rectangle([ox + 4, oy + 6, ox + 9, oy + 9], fill=c)
        d.point([(ox + 5, oy + 7), (ox + 7, oy + 7), (ox + 6, oy + 8), (ox + 8, oy + 8)], fill=g((20, 30, 60)))
    else:         # a banknote
        d.rectangle([ox + 1, oy + 2, ox + 12, oy + 9], fill=g((70, 170, 90)), outline=g((180, 240, 190)))
        d.ellipse([ox + 5, oy + 3, ox + 8, oy + 8], outline=g((230, 255, 230)))
    if used:
        d.line([(ox + 1, oy + 1), (ox + 12, oy + 10)], fill=(230, 40, 40)); d.line([(ox + 12, oy + 1), (ox + 1, oy + 10)], fill=(230, 40, 40))
d = ImageDraw.Draw(im)
for k in range(4):
    for u in range(2): icon(d, k, k * W, u * Hh, u)
im.save(A + 'lifelines.png')

# the launcher icon: a gold ring on navy, a pound sign in it, a cue ball below
im = Image.new('RGB', (60, 60), (14, 16, 52)); d = ImageDraw.Draw(im)
for r in range(30, 0, -1):
    t = r / 30; d.ellipse([30 - r, 30 - r, 30 + r, 30 + r], fill=(int(14 + 50 * (1 - t)), int(16 + 20 * (1 - t)), int(52 + 90 * (1 - t))))
d.ellipse([7, 5, 53, 51], outline=(255, 200, 60), width=3)
S = 4
for y, r in enumerate(P[:8]):
    for x, ch in enumerate(r):
        if ch == 'X': d.rectangle([18 + x * S, 12 + y * S, 18 + x * S + S - 1, 12 + y * S + S - 1], fill=(255, 215, 90))
d.ellipse([40, 42, 55, 57], fill=(245, 245, 240), outline=(120, 120, 120))
im.save(H + '/icon.png')

# SOUNDS: our own little set, SFXR recipes (edit in the Studio's Audio tab)
SFX = {
 'move':    "wave 0\nfreq 0.42 0 0 0\nduty 0.5 0\nvib 0 0\nenv 0 0.02 0 0.04\nlpf 1 0 0\nhpf 0.1 0\npha 0 0\narp 0 0\n",
 'lockin':  "wave 1\nfreq 0.22 0 -0.05 0\nduty 0.5 0\nvib 0 0\nenv 0 0.06 0.25 0.30\nlpf 0.6 0 0\nhpf 0 0\npha 0 0\narp 0 0\n",
 'right':   "wave 0\nfreq 0.38 0 0 0\nduty 0.4 0\nvib 0 0\nenv 0 0.10 0.3 0.35\nlpf 1 0 0\nhpf 0 0\npha 0 0\narp 0.35 0.45\n",
 'wrong':   "wave 1\nfreq 0.26 0 -0.25 0\nduty 0.5 0\nvib 0.2 0.3\nenv 0 0.25 0.2 0.40\nlpf 0.5 0 0\nhpf 0 0\npha 0 0\narp 0 0\n",
 'life':    "wave 3\nfreq 0.30 0 0.25 0\nduty 0.5 0\nvib 0 0\nenv 0.05 0.10 0 0.20\nlpf 0.7 0 0\nhpf 0.2 0\npha 0 0\narp 0 0\n",
 'ring':    "wave 2\nfreq 0.52 0 0 0\nduty 0.5 0\nvib 0.5 0.7\nenv 0 0.35 0 0.05\nlpf 1 0 0\nhpf 0 0\npha 0 0\narp 0 0\n",
 'win':     "wave 0\nfreq 0.34 0 0 0\nduty 0.3 0\nvib 0.1 0.4\nenv 0 0.30 0.4 0.60\nlpf 1 0 0\nhpf 0 0\npha 0 0\narp 0.55 0.30\n",
 'cash':    "wave 3\nfreq 0.70 0 -0.1 0\nduty 0.5 0\nvib 0 0\nenv 0 0.03 0.5 0.25\nlpf 1 0 0\nhpf 0.3 0\npha 0 0\narp 0.4 0.15\n",
 'tick':    "wave 0\nfreq 0.60 0 0 0\nduty 0.5 0\nvib 0 0\nenv 0 0.01 0 0.03\nlpf 1 0 0\nhpf 0.3 0\npha 0 0\narp 0 0\n",
}
for k, v in SFX.items():
    open(A + k + '.sfx', 'w').write('# Mote SFX recipe\n' + v)
print('ok')
