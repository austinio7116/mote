"""clips.py FOLDER-WITH-THE-RECORDINGS: keeps the recordings that are in src/clips.h (they came from games/fighter, Creative Commons 0, see SOURCES.md there) and adds the layered ones below."""
import re, os, sys
H = os.path.dirname(os.path.abspath(__file__)); s = open(H + '/../src/clips.h').read()
USE = dict(HIT=['jab', 'punch'], HEAVY=['kick', 'heavy'], GUARD=['block'], SWING=['swing'], SWING_BIG=['swingbig'], WIND=['swingbig_1'], STEP=['step'], FALL=['fall'], WALL=['wall_1'], QUAKE=['quake_1'], BELL=['parry'], GRAB=['grab'], KO=['ko'], SUPER=['super'], ROUND=['round'], FIGHT=['fight'], WIN=['win'], MOVE=['move'], OK=['ok'])
data = dict(re.findall(r'static const uint8_t (\w+)\[\d*\] = (\{[^}]*\});', s)); take = dict((m[0], m[1]) for m in re.findall(r'\{ (\w+), ([^}]*) \}', s)); data = {n: v for n, v in data.items()}; take = {n: v for n, v in take.items()}; names = []; rows = []
for k, w in USE.items():
    l = [n for x in w for n in sorted(data) if n == 'clip_' + x or re.fullmatch('clip_' + x + r'_\d', n)]; assert l, w
    rows.append((k, len(names), len(l))); names += [n[5:] for n in l]
data = {n[5:]: v for n, v in data.items()}; take = {n[5:]: v for n, v in take.items()}
# new sounds, each laid over one another from several recordings: (recording, from, seconds, loudness, starts after, [top Hz, semitones])
sys.path.insert(0, H + '/../../fighter/design'); sys.dont_write_bytecode = True
import clips as F, numpy as np, scipy.signal as sg
LAYERS = [
    ('CUT', 16000, [[(719637, .03, .30, -31, 0, 6500, 3), (667271, .60, .24, -33, .02, 6000, 4), (844258, .150, .34, -37, .07, 9000, 5)], [(389590, .02, .26, -31, 0, 6500, 2), (667271, .10, .26, -34, .01, 6000, 3), (844258, .150, .30, -38, .06, 9000, 7)]]),
    ('CUT_BIG', 16000, [[(507466, .24, .46, -26, 0), (667271, .60, .46, -28, .03, 6000, 1), (844258, .150, .55, -31, .10, 9000, 2)]]),
    ('NOTE', 16000, [[(372761, .0, .75, -24, 0, 7000, 0), (374530, .0, .6, -28, .01, 7000, 12), (661854, .0, .3, -36, 0, 5000, 0)]]),
    ('STRING', 16000, [[(372813, .015, .42, -24, 0, 7500, k), (374436, .0, .38, -28, .0, 7500, k + 1), (374576, .0, .36, -30, .0, 7500, k)] for k in (0, 3, 7)]),
    ('CHAIN', 16000, [[(405417, .13, .46, -29, 0, 7500, -2)]]),
    ('STEEL', 16000, [[(278203, .0, .42, -25, 0, 6000, -5), (629999, .545, .5, -27, .015, 5000, 2)], [(278203, .0, .42, -25, 0, 6000, -7), (629999, .545, .5, -27, .015, 5000, 0)]]),
    ('WHIP', 16000, [[(529925, .10, .40, -28, 0, 7000, k), (473583, .03, .26, -30, 0, 5000, k + 2)] for k in (0, 2)]),
    ('DRILL', 16000, [[(340657, .1, .60, -26, 0, 6000, 5), (193058, .07, .17, -33, 0, 7000, 0), (193058, .07, .17, -33, .16, 7000, 2), (193058, .07, .17, -33, .32, 7000, 4)]]),
    ('TWANG', 16000, [[(718596, .01, .55, -25, 0, 7000, 5)]]),
    ('TADA', 16000, [[(265179, .72, .75, -27, 0, 7500, 0), (191490, .02, .9, -30, .47, 7500, 0)]]),
]
def layered(parts):
    x = np.zeros(0)
    for i, at, d, db, late, *more in parts: y = F.cut(i, at, d, db, *more); n = int(late * F.SR); x = np.pad(x, (0, max(0, n + len(y) - len(x)))); x[n:n + len(y)] += y
    return x * min(1, .95 / np.abs(x).max())
for k, rate, V in LAYERS:
    rows.append((k, len(names), len(V)))
    for q, v in enumerate(V):
        x = layered(v); pk = np.abs(x).max(); y = sg.resample_poly(x, rate // 25, F.SR // 25); y = np.round(y / np.abs(y).max() * 32000); m = min(len(y), 1500); ix = min(range(0, 88, 4), key=lambda j: ((F.adpcm(y[:m], j)[1][:m] - y[:m]) ** 2).sum()); b, z = F.adpcm(y, ix); n = '%s_%d' % (k.lower(), q); names.append(n); data[n] = '{%s}' % ','.join(map(str, b)); take[n] = '%d, %.6ff, %.4ff, %d' % (len(y), rate / 22050, pk * 32768 / 32000, ix)
        print('%-10s %.2f s, %5d bytes, loud %.0f, peak %.2f' % (n, len(y) / rate, len(b), F.loud(x), pk))
out = ['/* made by design/clips.py */', 'typedef struct { const uint8_t *d; uint32_t n; float rate, gain; int8_t ix; } Clip;'] + ['static const uint8_t clip_%s[] = %s;' % (n, data[n]) for n in dict.fromkeys(names)]
out += ['static const Clip TAKE[] = {'] + ['    { clip_%s, %s },' % (n, take[n]) for n in names] + ['};', 'enum { %s, SX_N };' % ', '.join('SX_' + r[0] for r in rows), 'static const struct { uint8_t at, n; } CLIPS[SX_N] = { %s };' % ', '.join('{ %d, %d }' % r[1:] for r in rows)]
open(H + '/../src/clips.h', 'w').write('\n'.join(out) + '\n'); print(len(set(names)), 'recordings,', sum(data[n].count(',') + 1 for n in set(names)), 'bytes')
