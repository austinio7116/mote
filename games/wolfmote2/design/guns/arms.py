"""The arm check: every frame with the middle line of each arm over it and the bend at the wrist in degrees.   python3 arms.py OUT.png g g ..."""
from pix import *; from PIL import ImageDraw, ImageFont; build(); ONLY = None; F = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 18); N = {0: 14, 1: 14, 2: 15, 3: 17, 4: 20, 5: 16, 6: 13, 7: 18, 8: 18}; C = 5; Z = 3; rows = []; TAB = {}
if ':' in sys.argv[2]: ONLY = [int(x) for x in sys.argv[2].split(':')[1].split(',')]; sys.argv[2] = sys.argv[2].split(':')[0]
for g in map(int, sys.argv[2:]):
    p, I, M = convert(g, N[g], 4, ONLY)
    if ONLY is None: np.savez_compressed(W + '/g%d.npz' % g, p=p, I=np.array(I), m=np.array([m[:3] for m in M]))
    p[0] = (.22, .19, .17); T = []
    for f, (i, m) in enumerate(zip(I, M)):
        im = Image.fromarray((p[i[8:]] * 255).astype(np.uint8)).resize((128 * Z, 113 * Z), 0); o = Image.new('RGB', (128 * Z + 6, 113 * Z + 30), (20, 20, 24)); o.paste(im, (0, 26)); d = ImageDraw.Draw(o); a = m[3:]; t = 'frame %d   ' % f
        for k in range(len(a) // 7): b, *q = a[k * 7:k * 7 + 7]; pt = [(q[j] * Z, 26 + (q[j + 1]) * Z) for j in (0, 2, 4)]; d.line(pt[:2], fill=(255, 60, 60) if k == 0 else (80, 230, 255), width=3); d.line(pt[1:], fill=(255, 220, 60), width=3); t += '%s %.0f   ' % ('right' if k == 0 else 'left', b); T.append((f, k, b))
        d.rectangle((0, 0, 128 * Z + 6, 25), fill=(20, 20, 24)); d.text((4, 3), t, font=F, fill=(255, 220, 120)); rows.append(o)
    TAB[g] = T
    while len(rows) % C: rows.append(Image.new('RGB', rows[0].size, (20, 20, 24)))
    print('gun', g, 'largest bend: right %.0f, left %.0f' % (max(b for f, k, b in T if k == 0), max([b for f, k, b in T if k == 1] + [0])))
import json; json.dump(TAB, open(W + '/angles.json', 'w'))
w, h = rows[0].size; o = Image.new('RGB', (w * C, h * (len(rows) // C))); [o.paste(r, (i % C * w, i // C * h)) for i, r in enumerate(rows)]; o.save(sys.argv[1])
