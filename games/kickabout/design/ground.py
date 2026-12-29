"""Draws assets/crowd.png (64x40, people in the stand; A and B are the two teams' colours), assets/boards.png (the lit boards round the pitch) and assets/grass.png (32x32 blades)."""
from PIL import Image; import random, os, math
A = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../assets/'); random.seed(11)
C = dict(seat=(26, 32, 62), step=(58, 66, 104), a0=(150, 10, 10), a1=(230, 30, 30), b0=(10, 10, 150), b1=(30, 30, 230), s0=(150, 96, 66), s1=(236, 180, 136), h0=(38, 26, 30), h1=(120, 80, 50), w1=(226, 230, 240), w0=(150, 158, 184), d1=(86, 98, 138), y1=(236, 190, 80))
im = Image.new('RGB', (64, 40), C['seat']); P = lambda x, y, c: im.putpixel((x % 64, y % 40), C[c])
for y in range(4, 40, 5): [P(x, y, 'step') for x in range(64) if x % 2 == 0]
for r in range(8):
    for c in range(16):
        x = c * 4 + (r & 1) * 2 + random.choice((0, 0, 0, 1)); y = r * 5 + random.choice((0, 0, 0, -1))
        if random.random() < .05: continue
        k = random.choice(['a'] * 6 + ['b'] * 3 + ['w', 'w', 'd', 'y']); hi, lo = {'a': ('a1', 'a0'), 'b': ('b1', 'b0'), 'w': ('w1', 'w0'), 'd': ('d1', 'seat'), 'y': ('y1', 'h1')}[k]; f = random.choice(('s1', 's1', 's0')); h = random.choice(('h0', 'h0', 'h1'))
        P(x + 1, y, h); P(x + 2, y, h); P(x + 1, y + 1, f); P(x + 2, y + 1, 's0' if f == 's1' else 'h0')
        for i in range(4): P(x + i, y + 2, hi if i < 3 else lo); P(x + i, y + 3, hi if i in (0, 1) else lo)
        if random.random() < .16: P(x, y + 1, f); P(x, y, f) ; P(x + 3, y + 1, f); P(x + 3, y, f)
im.save(A + 'crowd.png')
G = {'A': '010101111101101', 'B': '110101110101110', 'C': '011100100100011', 'D': '110101101101110', 'E': '111100110100111', 'F': '111100110100100', 'G': '011100101101011', 'H': '101101111101101', 'I': '111010010010111', 'L': '100100100100111', 'M': '10001110111010110001', 'N': '1001110110111001', 'O': '010101101101010', 'P': '110101110100100', 'R': '110101110101101', 'S': '011100010001110', 'T': '111010010010010', 'U': '101101101101111', 'V': '101101101101010', 'W': '1000110101101010101', 'Y': '101101010010010', 'K': '101101110101101'}
FIVE = {'M': ['10001', '11011', '10101', '10001', '10001'], 'W': ['10001', '10001', '10101', '11011', '10001'], 'N': ['1001', '1101', '1011', '1001', '1001']}
ADS = [('MOTE', (24, 60, 190), (250, 250, 255)), ('STOWAWAY', (236, 110, 30), (255, 244, 220)), ('VOLLEY', (190, 220, 60), (30, 60, 30)), ('HANABI', (150, 30, 90), (255, 214, 90)), ('THUMBY COLOR', (18, 24, 44), (90, 230, 240)), ('FAIRWAY', (240, 240, 246), (20, 110, 60)), ('SEPIA', (20, 140, 150), (240, 255, 250)), ('CALDERA', (200, 40, 30), (255, 220, 120))]
o = []
for w, bg, fg in ADS:
    cols = [None] * 5
    for ch in w:
        if ch == ' ': cols += [None] * 3; continue
        g = FIVE.get(ch) or [G[ch][i * 3:i * 3 + 3] for i in range(5)]; cols += [[g[j][i] == '1' for j in range(5)] for i in range(len(g[0]))] + [None]
    cols += [None] * 4; o += [(bg, fg, c) for c in cols]
W = len(o); im = Image.new('RGB', (W, 7))
for x, (bg, fg, c) in enumerate(o):
    for y in range(7): im.putpixel((x, y), fg if c and 1 <= y <= 5 and c[y - 1] else bg)
im.save(A + 'boards.png'); print('boards', W)
g = Image.new('L', (32, 32), 128)
for i in range(190): x, y = random.randrange(32), random.randrange(32); v = random.choice((100, 156, 156)); g.putpixel((x, y), v); random.random() < .6 and g.putpixel((x, (y + 1) % 32), v)
g.convert('RGB').save(A + 'grass.png')
