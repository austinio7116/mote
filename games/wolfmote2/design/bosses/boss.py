"""The four bosses to choose from, as pixel pictures.   python3 boss.py ZOOM COLUMNS k:f ...  > look.png in the work folder"""
import sys, os, subprocess, numpy as np; from PIL import Image
D = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, D + '/../enemies'); import look
from look import C2, NAMES, R
E = os.path.expanduser('~/thumby-color/remaster_work/wolfmote/boss'); W, H = 208, 132
OWN = {
 0: dict(BLK='0a0b0f 171920 2a2d36 474c57', EYE='b8300a ff9a3c', TROUS='0c0c10 17181d 262830 3a3d46',  COAT='0b0c12 1a1d27 2f3542 4e5767 7f8a96', COATIN='07070a 101016 1b1b24 2c2e3b', IRON='0b0c12 181b23 2b303b 454d5a 68737f 9ca6a8', PLATE='101116 1f2128 363a43 565d67 838b90 b9beb9', WOOD='150b09 2a1710 4a2a1a 70452a', STL='121318 262930 474d57 747c84 a7aeae dfe0d6', BRS='1c0f0a 3c2412 65441c 966e2c c79f52'),
 1: dict(EYE='b8300a ff9a3c', IRON='0b0a0e 16151b 28272f 403f48 605f66 8f8d8c', PLATE='141210 2a241f 4a4037 706354 988a74 c4b696', BRS='140d0b 2c1c14 4e3320 775234 a27a50 ceab7e', GOLD='140d0b 2c1c14 4e3320 775234 a27a50', COAT='08070b 121018 201d28 343040 504b5c', SKN='17141a 332c32 57504f 82796e b0a592', WOOD='120a09 24140f 3c2418 5c3a26', STL='121318 262930 474d57 747c84 a7aeae dfe0d6'),
 2: dict(EYE='b8300a ff9a3c', COAT='17181d 2b2d31 494b46 6d6f5f 939279', COATIN='0c0c10 18191d 292b2c 3e403c', PLATE='2c2826 57504a 8c8478 bdb5a4 dfd8c6 f4efe0', SKN='1a1214 38272a 5c4544 80645e a68a7e', BRS='0e0c0c 211c1a 3b322b 5c4e3e 85745a', BELT='140b0a 2a1712 482a1c 6c432a 93643e', IRON='0c0d12 181a20 2c3038 474e58 6c747c 9ea5a6'),
 3: dict(EYE='b8300a ff9a3c', BOOT='0c0c10 1a1b20 2c2e35 43474f 666b72', FUR='0a090b 161316 262022 3b3231 584a45', BLK='07070b 14141b 25262f 3e414b', SKN='110b0c 221416 3a2120 553029 785040', RAG='1c0808 3f1011 6c1c18 9a3426 c4604a', IRON='0b0b0f 17181d 2b2e34 474c53 6d7377 a0a5a2', PLATE='151416 2b2a2b 4a4946 6f6d64 9a968a cbc6b6', BONE='1c1512 3a2e28 5e4f42 8a7862 b8a586', BRS='150d0a 33200f 573a1c 7f5a2c b08c50', BELT='130b0a 28170f 45291a 684127 906039'),
}
OWN[4] = OWN[0]
def build(): subprocess.run(['gcc', '-O3', '-ffast-math', '-fwrapv', '-march=native', '-fopenmp', '-w', D + '/body.c', '-lm', '-o', E + '/body'], check=True)
class B(C2):
    def __init__(s, k): look.OWN[90 + k] = OWN[k]; super().__init__(90 + k); n = len(s.p); h = s.p.copy(); hot = np.array([1., .36, .08]); lum = s.p.mean(1, keepdims=True); s.n0 = n; s.p = np.vstack([s.p, np.clip(s.p * .55 + hot * (lum * .55 + .10), 0, 1), np.clip(s.p * .35 + hot * (lum * .9 + .30), 0, 1)])
    def draw(s, a, S=5, **k):
        o = s.run(a, S, **k).astype(int); h, w = o.shape; b = a.reshape(h, S, w, S, 4); on = b[..., 3] > 0; g = (b[..., 1] * on).sum((1, 3)) / np.maximum(on.sum((1, 3)), 1); lv = (g > .16).astype(int) + (g > .50); t = lv.copy(); P = np.pad(lv, 1)
        nb = sum((P[1 + y:h + 1 + y, 1 + x:w + 1 + x]) for y, x in ((0, 1), (1, 0), (0, -1), (-1, 0))) / 4.; t = np.where((lv > nb + .9), lv - 1, np.where(lv < nb - .9, lv + 1, lv))
        m = np.zeros_like(o); 
        for n in ('EMBER', 'EYE'): m |= (o >= s.at[n]) & (o < s.at[n] + s.n[n])
        return np.where((o > 0) & (m == 0), o + t * s.n0, o)
def raw(k, f, S): r = subprocess.run([E + '/body', str(k), str(f), str(S)], capture_output=True); w, h = int(W * S + .5), int(H * S + .5); return np.frombuffer(r.stdout, np.float32).reshape(h, w, 4)
def tidy(o, least):
    from collections import deque; s = np.zeros(o.shape, bool); h, w = o.shape
    for y, x in zip(*np.where(o > 0)):
        if s[y, x]: continue
        q = deque([(y, x)]); s[y, x] = 1; L = []
        while q:
            a, b = q.popleft(); L.append((a, b))
            for A in (a - 1, a, a + 1):
                for C in (b - 1, b, b + 1):
                    if 0 <= A < h and 0 <= C < w and o[A, C] and not s[A, C]: s[A, C] = 1; q.append((A, C))
        if len(L) < least:
            for a, b in L: o[a, b] = 0
    return o
Q = 5      # 3 for a quick look
def frame(k, f): c = B(k); return c, tidy(c.draw(raw(k, f, Q), Q), 12)
def far(k, f, n): c = B(k); S = 4; w = round(W * n / H); r = raw(k, f, n * 4 / H); r = r[:n * 4, :w * 4] if r.shape[1] >= w * 4 else np.pad(r[:n * 4], ((0, 0), (0, w * 4 - r.shape[1]), (0, 0))); return c, tidy(c.draw(r, 4, clean=1, gap=2.), 3)
def rgb(c, o, bg=(.13, .13, .15)): p = c.p.copy(); p[0] = bg; return Image.fromarray((np.clip(p[o], 0, 1) * 255).round().astype(np.uint8))
if __name__ == '__main__':
    Q = int(os.environ.get('Q', 5)); build(); z = int(sys.argv[1]); col = int(sys.argv[2]); L = [rgb(*frame(*map(int, a.split(':')))).resize((W * z, H * z), 0) for a in sys.argv[3:]]; o = Image.new('RGB', (W * z * col, H * z * -(-len(L) // col)))
    for i, m in enumerate(L): o.paste(m, (i % col * W * z, i // col * H * z))
    o.save(E + '/look.png')
def export(k, f, path):      # for the trial game: five sizes, as in foes.h
    import struct; b = b''
    for n in (132, 66, 47, 33, 24):
        c, o = frame(k, f) if n == 132 else far(k, f, n); ys, xs = np.where(o); x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1; q = o[y0:y1, x0:x1]; col = [c.p[i] for i in np.unique(q[q > 0])]; lut = np.zeros(len(c.p), int); u = np.unique(q[q > 0]); assert len(u) < 256, len(u); lut[u] = np.arange(1, len(u) + 1)
        b += bytes([o.shape[1], o.shape[0], x0, y0, x1 - x0, y1 - y0, len(u)]) + struct.pack('<I', 0) + b''.join(struct.pack('<I', int(r[0] * 255 + .5) << 16 | int(r[1] * 255 + .5) << 8 | int(r[2] * 255 + .5)) for r in col) + lut[q].astype(np.uint8).T.tobytes()
    open(path, 'wb').write(b)
def edges(k, f):      # pixels touching the cell's left, top, right edge: must be nothing
    c, o = frame(k, f); return int((o[:, 0] > 0).sum()), int((o[0] > 0).sum()), int((o[:, -1] > 0).sum())
