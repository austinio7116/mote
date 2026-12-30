#!/usr/bin/env python3
"""The same models from the side: puts them into design/art/guns_side.png (floor) ; the small ones of the status bar are drawn by hand in bar.py.   python3 side.py GUN ..."""
from look import *
from pix import *
#        how many units of the model a pixel is, on the floor and in the bar; how much the length is squeezed
SIZE = {0: (.62, 1, 1), 2: (.58, 1, 1), 3: (.82, 1, .75), 5: (.74, 1, 1), 6: (.72, 1, 1), 7: (.68, 1, 1), 1: (.56, 1.42, 1), 4: (.72, 1.72, .62), 8: (.74, 1.78, 1)}
build(); S = np.array(Image.open(D + '/../art/guns_side.png'))
for g in map(int, sys.argv[1:]):
    for A, u, cw, ch in ((S, SIZE[g][0], 64, 32),):
        r = subprocess.run([W + '/guns', str(g), '100', '8', str(64 * u), str(SIZE[g][2])], capture_output=True); a = np.frombuffer(r.stdout, np.float32).reshape(121 * 8, 1024, 4); k = Conv(g); k.S = 8; k.learn([k.split(a)]); o = k.run(a, 0, 2 if ch == 32 else 1); ys, xs = np.where(o); o = o[ys.min():ys.max() + 1, xs.min():xs.max() + 1]; h, w = o.shape; print(g, w, h); h = min(h, ch); w = min(w, cw); o = o[:h, :w]
        p = np.array(k.pal); q = np.zeros((ch, cw, 4), np.uint8); y0 = ch - h if ch == 32 else (ch - h) // 2; x0 = (cw - w) // 2; c = p[o] if ch == 32 else np.clip(p[o] * 1.15 + .05, 0, 1); q[y0:y0 + h, x0:x0 + w, :3] = np.round(c * 255); q[y0:y0 + h, x0:x0 + w, 3] = (o > 0) * 255; A[:, g * cw:g * cw + cw] = q
GRIP = ["dmmlld", ".zWXX.", ".zWWX.", ".zwWX.", ".zwWW.", ".zzwW.", ".bBBb.", ".qbb.."]; C = dict(d='333d55', m='505e7c', l='8494ae', z='50221a', w='7a3a1e', W='a45a2a', X='d08a48', b='b0762a', B='fbe08a', q='6a4020')
for g, x, y in ((5, 24, 23), (7, 33, 24), (8, 25, 23)):      # the front handle is on the far side of these three, in the dark: drawn by hand
    if str(g) in sys.argv[1:]:
        S[y + 1:, g * 64 + x:g * 64 + x + 6] = 0
        for j, r in enumerate(GRIP):
            for i, c in enumerate(r):
                if c != '.': S[y + j, g * 64 + x + i] = [int(C[c][k:k + 2], 16) for k in (0, 2, 4)] + [255]
Image.fromarray(S).save(D + '/../art/guns_side.png')
bg = lambda A: (A[..., :3] * (A[..., 3:] / 255.) + np.array((40, 42, 52)) * (1 - A[..., 3:] / 255.)).astype(np.uint8)
s = Image.fromarray(np.hstack([bg(S)[:, g * 64:g * 64 + 64] for g in range(9)])).resize((1728, 96), 0); o = Image.new('RGB', (1872, 290)); o.paste(s, (0, 0)); o.save(W + '/look.png')
