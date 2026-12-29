"""assets/men.png and men_big.png -> src/men_pack.h: every frame cut to what is drawn, one byte a pixel: part of the kit * 3 + light (0 dark, 2 bright)."""
import os; from PIL import Image; import figures as F
A = os.path.dirname(os.path.abspath(__file__)) + '/../'; ID = {F.key(p, k): i * 3 + k for i, p in enumerate(F.PART) for k in range(3)}
def near(c): return ID.get(c) if c in ID else ID[min(ID, key=lambda q: sum((a - b) ** 2 for a, b in zip(q, c)))]
def pack(name, W, H, FX, FY, o):
    s = Image.open(A + 'assets/' + name + '.png').convert('RGBA'); q = s.load(); box = []; at = []; px = []
    for n in range(s.width // W):
        for d in range(s.height // H):
            pts = [(x, y) for y in range(H) for x in range(W) if q[n * W + x, d * H + y][3] > 127]; at.append(len(px))
            if not pts: box.append((0, 0, 0, 0)); continue
            x0, x1, y0, y1 = min(p[0] for p in pts), max(p[0] for p in pts), min(p[1] for p in pts), max(p[1] for p in pts); box.append((x0 - FX, y0 - FY, x1 - x0 + 1, y1 - y0 + 1)); px += [near(q[n * W + x, d * H + y][:3]) if q[n * W + x, d * H + y][3] > 127 else 255 for y in range(y0, y1 + 1) for x in range(x0, x1 + 1)]
    o.write('static const int8_t %s_box[][4] = {%s};\nstatic const uint32_t %s_at[] = {%s};\nstatic const uint8_t %s_px[] = {%s};\n' % (name, ','.join('{%d,%d,%d,%d}' % b for b in box), name, ','.join(map(str, at)), name, ','.join(map(str, px)))); print(name, len(box), 'frames', len(px), 'bytes')
with open(A + 'src/men_pack.h', 'w') as o: o.write('/* made by design/pack_men.py from assets/men.png and men_big.png */\n'); pack('men', F.W, F.H, F.FX, F.FY, o); pack('men_big', 60, 60, 30, 53, o)
