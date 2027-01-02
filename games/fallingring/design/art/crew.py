"""The eighteen others, packed, into src/crew.h: 32 colours and up to 8 shining ones each.  crew.py [again 5,7]: draws those anew, the rest from the pictures made before"""
import numpy as np, os, pickle, struct, subprocess, sys; from PIL import Image
import foes, bosses, endart; D = os.path.dirname(os.path.abspath(__file__)); C = os.path.expanduser('~/.cache/fallingring'); IDS = range(4, 4 + len(foes.CREW) + 3)      # the last ones are the bosses, drawn by bosses.py
def quant(px, n):
    im = Image.fromarray((np.clip(px, 0, 1)[None] * 255 + .5).astype(np.uint8)); q = im.quantize(n, method=Image.Quantize.MEDIANCUT, kmeans=3, dither=Image.Dither.NONE); p = np.array((q.getpalette() + [0] * 768)[:n * 3]).reshape(n, 3); return p, np.asarray(q)[0]
def near(c, s, g, th=.07):
    """the bosses are so large that every byte counts: a dot takes the colour of the one above, before or at a slant when nobody could tell the two apart"""
    o = c.copy(); W = np.array([.55, .8, .35]); h, w = s.shape
    for x in range(w):
        for y in range(h):
            if not s[y, x]: continue
            b = th; k = None
            for Y, X in ((y - 1, x), (y, x - 1), (y - 1, x - 1), (y + 1, x - 1)):
                if 0 <= Y < h and 0 <= X and s[Y, X] and g[Y, X] == g[y, x]:
                    e = np.abs((o[Y, X] - c[y, x]) * W).sum()
                    if e < b: b = e; k = o[Y, X]
            if k is not None: o[y, x] = k
    return o
def main():
    new = list(IDS) if sys.argv[1:] == ['again'] else [int(v) for v in sys.argv[2].split(',')] if len(sys.argv) > 2 else []
    if new or not all(os.path.exists(f'{C}/foe{w}.pkl') for w in IDS): foes.build(); bosses.build()
    pics, pal, meta = [], [], []
    for w in IDS:
        f = f'{C}/foe{w}.pkl'
        if w in new or not os.path.exists(f): pickle.dump([foes.one(w, a, k, n) for a, k, n in foes.FRAMES] if w < 22 else [bosses.one(w, *q) for q in bosses.FRAMES], open(f, 'wb'))
        o = pickle.load(open(f, 'rb')); o = [(near(*q), q[1], q[2]) for q in o] if w >= 22 else o; body = np.vstack([c[s & ~g] for c, s, g in o]); hot = np.vstack([c[s & g] for c, s, g in o] + [np.ones((1, 3))]); p0, i0 = quant(body, 32); p1, i1 = quant(hot, 8); pal += [int(r) << 16 | int(g) << 8 | int(b) for r, g, b in np.vstack([p0, p1])]; a = b = 0
        for c, s, g in o:
            im = np.zeros(s.shape, np.uint8); m = s & ~g; n = m.sum(); im[m] = i0[a:a + n] + 1; a += n; m = s & g; n = m.sum(); im[m] = i1[b:b + n] + 33; b += n
            ys, xs = np.where(s); x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1; q = im[y0:y1, x0:x1].T; meta.append((x0, x1 - x0, y0, y1 - y0)); pics.append((w - 4, q.shape[1], q.size, q.tobytes()))
    # the ending: 25 the ship (two sides), 26 the planet, 27 plates and nebula, whose numbers are brightness and not colours
    ship, planet, tex, neb = pickle.load(open(C + '/ending.pkl', 'rb')) if os.path.exists(C + '/ending.pkl') and 'end' not in sys.argv else endart.make()
    def add(ims):
        g = max(p[0] for p in pics) + 1
        for im in ims: ys, xs = np.where(im); x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1; q = im[y0:y1, x0:x1].T; meta.append((x0, x1 - x0, y0, y1 - y0)); pics.append((g, q.shape[1], q.size, q.tobytes()))
        for _ in range(29 - len(ims)): meta.append((0, 1, 0, 1)); pics.append((g, 1, 1, b'\1'))
    for o, hot in ((ship, 8), ([(planet[0], planet[1], planet[1] & False)], 0)):
        o = [(near(c, s, g, .05), s, g) for c, s, g in o]; p0, i0 = quant(np.vstack([c[s & ~g] for c, s, g in o]), 32 if hot else 40); p1, i1 = quant(np.vstack([c[s & g] for c, s, g in o]), 8) if hot else (np.zeros((0, 3), int), []); pal += [int(r) << 16 | int(g) << 8 | int(b) for r, g, b in np.vstack([p0, p1])]; a = b = 0; ims = []
        for c, s, g in o: im = np.zeros(s.shape, np.uint8); m = s & ~g; n = m.sum(); im[m] = i0[a:a + n] + 1; a += n; m = s & g; n = m.sum(); im[m] = i1[b:b + n] + 33 if n else 0; b += n; ims.append(im)
        add(ims)
    pal += [0] * 40; add([tex, neb])
    subprocess.run(['gcc', '-O2', '-w', D + '/../guns/pack.c', '-lm', '-o', C + '/pack'], check=True); r = subprocess.run([C + '/pack'], input=struct.pack('i', len(pics)) + b''.join(struct.pack('3i', g, st, n) + p for g, st, n, p in pics), capture_output=True, check=True); print(r.stderr.decode().strip())
    G = len(IDS) + 3; od = r.stdout[:514 * G]; q = 514 * G; at, data = [], bytearray()
    for _ in pics: n = struct.unpack_from('i', r.stdout, q)[0]; at.append(len(data)); data += r.stdout[q + 4:q + 4 + n]; q += 4 + n
    data += bytes(4); rows = lambda v, k: ',\n'.join(','.join(map(str, v[i:i + k])) for i in range(0, len(v), k)); W = ['/* made by design/art/crew.py */']
    W.append(f'typedef struct {{ uint32_t at; uint8_t x, w, y, h; }} Cpic; enum {{ NCREW = {G} }};'); W.append(f'static const uint32_t CPAL[{G}][40] = {{\n' + ',\n'.join('{' + ','.join(map(str, pal[i * 40:i * 40 + 40])) + '}' for i in range(G)) + '};')
    W.append(f'static const Od COD[{G}] = {{\n' + ',\n'.join('{%d,%d,{%s}}' % (od[i * 514], od[i * 514 + 1], ','.join(map(str, od[i * 514 + 2:i * 514 + 514]))) for i in range(G)) + '};')
    W.append(f'static const Cpic CPIC[{G}][29] = {{\n' + ',\n'.join('{' + ','.join('{%d,%d,%d,%d,%d}' % (at[i * 29 + k], *meta[i * 29 + k]) for k in range(29)) + '}' for i in range(G)) + '};'); W.append(f'static const uint8_t CDAT[{len(data)}] = {{\n' + rows(list(data), 60) + '};'); open(D + '/../../src/crew.h', 'w').write('\n'.join(W) + '\n'); print(len(data), 'bytes; most dots in one', max(p[2] for p in pics))
if __name__ == '__main__': main()
