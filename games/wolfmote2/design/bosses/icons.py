"""Launcher icon from the bosses.   python3 icons.py        all four sketches -> design/bosses/icon_sketches.png, and the Hangman -> icon.png"""
import sys, os, numpy as np; D = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, D); import boss; from PIL import Image
# boss: frame, height of the whole figure, middle of the picture as parts of the cell
I = {0: (0, 4, 165, .445, .27), 1: (1, 3, 165, .505, .47), 2: (2, 5, 125, .455, .47), 3: (3, 0, 100, .375, .50)}
G = {0: ((26, 20, 30), (70, 30, 24)), 1: ((22, 24, 30), (74, 38, 22)), 2: ((24, 30, 32), (58, 66, 58)), 3: ((20, 24, 34), (62, 74, 88))}
def cut(k, I=I):
    a, f, n, cx, cy = I[k]; c, o = boss.far(a, f, n); h, w = o.shape; x, y = int(cx * w) - 30, int(cy * h) - 30; q = np.zeros((60, 60), int)
    for j in range(60):
        for i in range(60):
            if 0 <= y + j < h and 0 <= x + i < w: q[j, i] = o[y + j, x + i]
    return c, q
def icon(k):
    c, q = cut(k); p = np.clip(c.p[q] * 1.12, 0, 1) * 255; a0, b0 = map(np.array, G[k]); j, i = np.mgrid[0:60, 0:60]; s = np.minimum(4, (np.maximum(0, 1 - np.hypot(i - 30, j - 34) / 42) * 5).astype(int)) / 4; return Image.fromarray(np.where((q == 0)[:, :, None], a0 + (b0 - a0) * s[:, :, None], p).astype(np.uint8))
def surgeon(n, cx, cy, f=5, gain=1.35):
    """nearer to the face; the wall of the dungeon behind it, lit from its lamp; the figure a little lighter with more range, so that it stands out at the size of the menu"""
    c, q = cut(2, {2: (2, f, n, cx, cy)}); p = c.p[q]; m = p.mean(2, keepdims=True); p = np.clip((m + (p - m) * 1.25) * gain, 0, 1) ** 1.12; y = np.mgrid[0:60, 0:60][0][:, :, None]; p = p * np.clip(1.12 - np.maximum(0, y - 34) / 70, 0, 1.12) * 255
    w = np.asarray(Image.open(D + '/../art/w_moss.png').convert('RGB').resize((104, 104), 1).crop((22, 14, 82, 74))).astype(float); j, i = np.mgrid[0:60, 0:60]; g = np.clip(1.15 - np.hypot(i - 30, j - 26) / 38, .16, 1.0); g = np.round(g * 9) / 9; b = w * g[:, :, None] * (1.15, .78, .58)
    e = (q == 0) & (np.roll(q, 1, 0) + np.roll(q, -1, 0) + np.roll(q, 1, 1) + np.roll(q, -1, 1) > 0); b[e] *= .45      # its own shadow close around it
    return Image.fromarray(np.clip(np.where((q == 0)[:, :, None], b, p), 0, 255).astype(np.uint8))
if __name__ == '__main__':
    boss.build(); o = Image.new('RGB', (4 * 250, 250), (20, 20, 24)); [o.paste(icon(k).resize((240, 240), 0), (k * 250 + 5, 5)) for k in range(4)]; o.save(D + '/icon_sketches.png')
    icon(0).save(D + '/../../icon.png')      # the Hangman, as sketched, is the one chosen
    if len(sys.argv) > 1:      # tries
        T = [(125, .455, .47, 5, 1.0), (125, .455, .47, 5, 1.12), (112, .47, .49, 5, 1.1), (135, .455, .455, 5, 1.1), (118, .46, .47, 10 + 100, 1.1)]; o = Image.new('RGB', (6 * 250, 310), (20, 20, 24)); old = Image.open(D + '/../../icon.png').convert('RGB')
        for n, m in enumerate([surgeon(*t) for t in T] + [old]): o.paste(m.resize((240, 240), 0), (n * 250 + 5, 5)); o.paste(m, (n * 250 + 95, 248))
        o.save(sys.argv[1])
