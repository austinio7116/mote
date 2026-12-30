import sys, os, subprocess, numpy as np; D = os.path.dirname(os.path.abspath(__file__)); from PIL import Image
E = os.path.expanduser('~/thumby-color/remaster_work/wolfmote/e'); CW = CH = 112; R = lambda s: np.array([[int(h[i:i + 2], 16) for i in (0, 2, 4)] for h in s.split()], float) / 255
NAMES = 'COAT COATIN TROUS BOOT BELT IRON PLATE BRS SKN WOOD STL RAG FUR EMBER EYE BLK BONE HOOD BLOOD GOLD'.split()
BASE = dict(COAT='12151f 1f2636 2f3a52 465670 6c7f92', COATIN='100f1c 1c1d33 2c3150 434d72', TROUS='1a1418 2f252a 4a3b3e 6d5b58', BOOT='0e0c12 1d1a22 332c33 5a4d4e 8d7d76', BELT='1a1012 321d19 543222 7e5133 ac7b4c', IRON='101218 1d212a 303742 4c5663 77848e b3bec0', PLATE='1b1c24 343843 565d69 838c96 b7bfc0 eeefe4',
 BRS='2f1812 63391a 9c6a28 d3a045 f8dc8c', SKN='3a1a1e 6e3a33 a66450 d09674 efc49c', WOOD='26110d 48231a 74402a a4683c', STL='15171f 2c313c 4b5462 7d8894 bcc5c7 f5f3e6', RAG='22090d 4a1115 7c1f1e ab3a2c d06446', FUR='1a1210 35251e 584031 82644a b1946e', EMBER='6a1006 b8300a f07018 ffb53c ffeca0', EYE='ff3a1c ffb070', BLK='07070b 14141b 25262f 3e414b', BONE='38302c 675a4d 998a72 cabd9d', HOOD='0f1712 1c2a20 2e4231 486248 71896a', BLOOD='2a0406 58090b 8c1412', GOLD='38200c 75490f b8801d ecbb42 fff0a4')
OWN = {0: dict(SKN='26181b 63403c a07060 cda084 efd4ae', COAT='121728 22304e 365078 5578a2 88a6c0'), 1: dict(IRON='170f0f 2c1d1a 4a3427 6b4f39 92754f c0a273', PLATE='151418 28272b 424345 60615d 86867a b8b49c', EYE='e02410 ffc07a'), 2: dict(SKN='33201f 5f4238 917060 bb9c83 dfc8ab', IRON='14161d 2b2d36 4a4e58 757c84 a9b0b0 dfe2d8'), 3: dict(COAT='18221d 2b3d31 456049 688a66 9ab48c', EYE='c8d820 f6ffa0', HOOD='1a221a 303e2a 51623c 798a55 acb77c'), 4: dict(IRON='10200f 1d3516 2c4c1e 3d6528 528036 72a24a', PLATE='121418 26292e 43474d 6a6f74 989c9c d2d3ca', BOOT='08080b 141418 26262c 42434a 77787c', BELT='0b0b0e 131318 1e1e24 2c2c34 3e3e46', EYE='7ce020 e8ff90', GOLD='1c3a08 3c6e10 6aa818 a8e030 ecff98')}
def build(): subprocess.run(['gcc', '-O3', '-ffast-math', '-march=native', '-fopenmp', '-w', D + '/body.c', '-lm', '-o', E + '/body'], check=True)
def raw(k, f, S=5): r = subprocess.run([E + '/body', str(k), str(f), str(S)], capture_output=True); n = int(CH * S + .5); return np.frombuffer(r.stdout, np.float32).reshape(n, n, 4), {l.split()[0]: [float(x) for x in l.split()[1:]] for l in r.stderr.decode().splitlines()}
TH = {5: (.13, .27, .46, .70), 4: (.15, .33, .58), 6: (.12, .24, .40, .62, .92), 3: (.2, .5), 2: (.95,)}
class C2:
    def __init__(s, k):
        s.k = k; s.R = {**BASE, **OWN[k]}; s.pal = [np.zeros(3)]; s.at = {}
        for n in NAMES: s.at[n] = len(s.pal); s.pal.extend(R(s.R[n]))
        s.p = np.array(s.pal); s.n = {n: len(R(s.R[n])) for n in NAMES}
    def run(s, a, S=5, clean=3, gap=1.):
        h, w = a.shape[0] // S, a.shape[1] // S; b = a.reshape(h, S, w, S, 4).transpose(0, 2, 1, 3, 4).reshape(h, w, S * S, 4); A = b[..., 3]; on = A > 0; keep = on.mean(2) >= .45; mm = np.where(on, (A - 1).astype(int), -1); dz = np.where(on, (A - 1) % 1 * 200, 0); m = np.full((h, w), -1); bc = np.zeros((h, w))
        for i, n in enumerate(NAMES): c = (mm == i).sum(2) * (1.5 if n in ('BRS', 'EYE', 'GOLD') else 1.15 if n in ('STL', 'PLATE', 'BLK') else 1.) * (1 if S == 5 else {'EMBER': 4., 'EYE': 3., 'BLK': .5}.get(n, 1.)); u = c > bc; m[u] = i; bc[u] = c[u]
        use = mm == m[..., None]; n_ = np.maximum(use.sum(2), 1); l = (b[..., 0] * use).sum(2) / n_; z = (dz * use).sum(2) / n_; m[~keep] = -1; z[~keep] = 999
        MP = np.pad(m, 1, constant_values=-1); P = np.pad(l, 1); acc = l * 2.; k = np.full(l.shape, 2.); SH = ((0, 1), (1, 0), (0, -1), (-1, 0))
        for y, x in SH: e = MP[1 + y:h + 1 + y, 1 + x:w + 1 + x] == m; acc += np.where(e, P[1 + y:h + 1 + y, 1 + x:w + 1 + x], 0) * .5; k += .5 * e
        sm = np.where(np.abs(l - acc / k) > .12, l, acc / k); T = np.zeros((h, w), int)
        for i, n in enumerate(NAMES): e = m == i; T[e] = np.searchsorted((.20, .36, .53, .70, .90) if s.k == 4 and n == 'IRON' else TH[s.n[n]], sm[e])
        for _ in range(clean):
            TP = np.pad(T, 1); nb = [(MP[1 + y:h + 1 + y, 1 + x:w + 1 + x] == m, TP[1 + y:h + 1 + y, 1 + x:w + 1 + x]) for y in (-1, 0, 1) for x in (-1, 0, 1) if y or x]; same = sum((e & (t == T)).astype(int) for e, t in nb); vote = np.array([sum((e & (t == v)).astype(int) for e, t in nb) for v in range(7)]); j = vote.argmax(0); T = np.where((same <= 1) & (vote.max(0) >= 3) & (m >= 0), j, T)
        ZP = np.pad(np.where(m >= 0, z, 999), 1, constant_values=999); near = np.zeros((h, w), bool); GL = (m == NAMES.index('EMBER')) | (m == NAMES.index('EYE'))
        for y, x in SH: near |= ZP[1 + y:h + 1 + y, 1 + x:w + 1 + x] < z - (3.0 if y < 0 or x < 0 else 4.5) * gap
        T = np.where(near & (m >= 0) & ~GL, np.maximum(np.minimum(T - 2, 1), 0), T)
        dark = (m >= 0) & ((MP[1:-1, 2:] < 0) | (MP[2:, 1:-1] < 0)); T = np.where(dark & (T > 0) & ~GL, T - 1, T)      # the side away from the light turns into its own dark
        o = np.zeros((h, w), np.uint8)
        for i, n in enumerate(NAMES): e = m == i; o[e] = s.at[n] + np.minimum(T[e], s.n[n] - 1)
        return o
from finish import finish, small
def far(k, f, n):      # drawn again for the distance, n rows high, not shrunk
    c = C2(k); r, j = raw(k, f, n * 4 / CH); return tidy(small(k, f, n, c.run(r, 4, 2 if n > 30 else 1, 1.6 if n > 30 else 2.5), j, c), 4)
def tidy(o, least):      # no stray pixels beside the figure
    s = np.zeros(o.shape, int); n = 0; h, w = o.shape
    for y, x in zip(*np.where(o)):
        if s[y, x]: continue
        n += 1; st = [(y, x)]; s[y, x] = n; q = []
        while st:
            a, b = st.pop(); q.append((a, b))
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    A, B = a + dy, b + dx
                    if 0 <= A < h and 0 <= B < w and o[A, B] and not s[A, B]: s[A, B] = n; st.append((A, B))
        if len(q) < least:
            for a, b in q: o[a, b] = 0
    return o
def frame(k, f): c = C2(k); r, j = raw(k, f); return c, tidy(finish(k, f, c.run(r), j, c), 34), j
if __name__ == '__main__':
    build(); z = int(sys.argv[1]); col = int(sys.argv[2]); L = []
    for a in sys.argv[3:]: k, f = map(int, a.split(':')); c, o, j = frame(k, f); p = c.p.copy(); p[0] = (.21, .20, .22); L.append(np.repeat(np.repeat(p[o], z, 0), z, 1))
    while len(L) % col: L.append(L[0] * 0)
    Image.fromarray((np.vstack([np.hstack(L[i:i + col]) for i in range(0, len(L), col)]) * 255).astype(np.uint8)).save(E + '/look.png')
