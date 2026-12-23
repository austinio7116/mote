#!/usr/bin/env python3
"""Every picture in Hanabi on one labelled sheet: python3 games/hanabi/design/art_card.py out.png"""
import os, re, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
H = os.path.dirname(os.path.abspath(__file__)); A = os.path.join(H, '..', 'assets'); L = lambda n: Image.open(f'{A}/{n}.png').convert('RGBA'); W = 1580
F = lambda s: ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', s)
src = open(H + '/../src/rules.c').read(); g = open(H + '/../src/game.c').read(); order = re.findall(r'\bC_[A-Z]+\b', re.search(r'enum[^{]*\{([^}]*C_PEONY[^}]*)\}', open(H + '/../src/rules.h').read())[1]); nm = dict(re.findall(r'\[(C_\w+)\s*\]\s*=\s*\{"([^"]+)"', src)); CARD = [nm[c] for c in order if c in nm]
CHARM = re.findall(r'\{ "([^"]+)", "', g[g.index('CHARM[NCHARM][2]'):g.index('#define NMEET')]); MEET = [m.group(1) for m in re.finditer(r'\{ "([^"]+)", "', g[g.index('} MEET[NMEET]'):g.index('} MEET[NMEET]') + 9000]) if m.group(1).isupper()][:10]
o = Image.new('RGB', (W, 7000), (26, 20, 44)); d = ImageDraw.Draw(o); y = 14
def title(t): global y; d.text((16, y), t, font=F(24), fill=(255, 220, 130)); y += 38
def row(ims, names, k, cols, bg=None):
    global y; w, h = ims[0].size; cw = (W - 24) // cols
    for i, m in enumerate(ims):
        x = 12 + i % cols * cw + (cw - w * k) // 2; yy = y + i // cols * (h * k + 26)
        if bg: d.rectangle([x - 4, yy - 4, x + w * k + 3, yy + h * k + 3], fill=bg)
        q = m.resize((w * k, h * k), 0); o.paste(q, (x, yy), q); names and d.text((x + w * k // 2, yy + h * k + 12), names[i], font=F(11), fill=(225, 215, 240), anchor='mm')
    y += -(-len(ims) // cols) * (h * k + 26) + 12
cut = lambda im, w, h: [im.crop((x, yy, x + w, yy + h)) for yy in range(0, im.height, h) for x in range(0, im.width, w)]
title('THE GREAT SPIRITS, as see-through as they are in the game'); P = [L('place%d' % i) for i in range(4)]; S = []
for i, s in enumerate(cut(L('spirits'), 96, 60)):
    b = np.array(P[min(3, i // 2)], float)[2:80, 10:118, :3]; q = np.array(s, float); lum = q[..., :3].sum(-1) / 765; k = (28 / 32 * (15 + lum * 15) / 32 * (1 - np.clip(np.arange(60) - 44, 0, 99) * 3 / 60)[:, None] * (q[..., 3] > 0))[..., None]; b[4:64, 6:102] = b[4:64, 6:102] * (1 - k) + q[..., :3] * k; S.append(Image.fromarray(b.astype(np.uint8)).convert('RGBA'))
row(S, ['FOG HERON', 'RAIN DRAGON', 'MIRROR FOX', 'DRUM SPIRITS', 'THE MOUNTAIN', 'MOON EATER', 'STONE TURTLE', 'LAMP MOTHS'], 3, 4)
FO = re.findall(r'\{\s*"([^"]+)"', src[src.index('FOES['):])[:33]; title('THE SMALL SPIRITS'); row(cut(L('foes'), 48, 40)[::2][:24], FO[:24], 3, 8); title('THE ELITES'); row(cut(L('elites'), 72, 52)[::2][:9], FO[24:33], 3, 5)
title('THE 90 CARDS'); row(cut(L('bigcards'), 36, 32), CARD, 5, 8); title('THE SAME CARDS IN YOUR HAND (small size)'); row(cut(L('cards'), 22, 20), None, 3, 20)
title('WHO AND WHAT YOU MEET'); row(cut(L('meetings'), 56, 44), MEET, 5, 5); title('CHARMS'); row(cut(L('charms'), 20, 20), CHARM, 4, 16)
title('SIGNS ON THE MAP'); row(cut(L('stops'), 17, 17), ['A SPIRIT', 'AN ELITE', 'MARKET BOAT', 'IN THE REEDS', 'A QUIET BANK', 'SUNKEN CHEST', 'A GREAT SPIRIT'], 5, 14)
title('SMALL THINGS'); y0 = y; x = 24
for n, k in (('orbs', 5), ('coin', 5), ('lamp', 5), ('boat', 5), ('smoke', 4), ('crowd', 4)): m = L(n); m = m.resize((m.width * k, m.height * k), 0); n == 'crowd' and d.rectangle([x, y, x + m.width, y + m.height], fill=(96, 74, 130)); o.paste(m, (x, y), m); x += m.width + 26
y += 84; title('THE FOUR PLACES'); row(P, ['THE VILLAGE', 'THE TOWN', 'THE CASTLE', 'THE SEA'], 3, 4); title('THE MAP, THE WORKSHOP, THE ICON'); y1 = y
r = L('road').resize((512, 800), 0).crop((0, 0, 512, 512)); o.paste(r, (24, y)); o.paste(L('stall').resize((512, 512), 0), (560, y)); i = Image.open(H + '/../icon.png').convert('RGB'); o.paste(i.resize((420, 420), 0), (1100, y)); o.paste(i, (1100, y + 440)); y += 530
o.crop((0, 0, W, y)).save(sys.argv[1]); print(sys.argv[1], (W, y), len(CARD), len(CHARM), len(MEET))
