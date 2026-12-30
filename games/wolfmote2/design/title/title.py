"""The title: letters and fortress from title.c, sky painted here, all packed -> src/title.h.   python3 title.py      (forged iron is the lettering chosen; title.c can also cut the letters in stone or with fire inside)"""
import sys, os, subprocess, numpy as np; from PIL import Image
D = os.path.dirname(os.path.abspath(__file__)); T = os.path.expanduser('~/thumby-color/remaster_work/wolfmote/tmp/title')
hx = lambda s: np.array([[int(h[i:i + 2], 16) for i in (0, 2, 4)] for h in s.split()], float)
NAMES = 'STONE IRON STUD FIRE WALL ROOF LIT ROCK WOOD CHAIN'.split()
R = dict(STONE='17120f 2b221b 463829 66523b 8b7353 b39a74 d8c49c f1e4c4', IRON='0d0f14 191d26 2a313d 414b5a 5f6c7c 8795a3 b6c1c8 e4e9e6', STUD='14161c 2c313b 566171 93a0ac d5dcdc', FIRE='7a1206 b8300a e8620f ff9a2c ffd062 fff0b0',
 WALL='07090f 0e121c 171e2c 243043 36465c 50647a 7389a0', ROOF='05060b 0b0e17 141a28 202a3c 32405a', LIT='b8300a f07a1c ffc050', ROCK='04050a 090c14 10151f 19212e 263242', WOOD='0a0708 1a1210 33231a', CHAIN='06070b 11151d 242c39 414d5f')
GL = np.array((255, 96, 26.))
def build(): subprocess.run(['gcc', '-O3', '-ffast-math', '-fopenmp', '-w', D + '/title.c', '-lm', '-o', T], check=True)
def raw(st, sc, hy, S=6): return np.frombuffer(subprocess.run([T, str(st), str(sc), str(hy), str(S)], capture_output=True).stdout, np.float32).reshape(128 * S, 128 * S, 4), S
def picture(st, sc, hy, gain=1.25, glow=.55, tint=None):
    """colours and what is drawn: h x w x 3, h x w"""
    a, S = raw(st, sc, hy); b = a.reshape(128, S, 128, S, 4).transpose(0, 2, 1, 3, 4).reshape(128, 128, S * S, 4); m = np.where(b[..., 3] > 0, np.floor(b[..., 3] - 1 + 1e-4), -1).astype(int); o = np.zeros((128, 128, 3)); on = np.zeros((128, 128), bool)
    for y in range(128):
        for x in range(128):
            u, n = np.unique(m[y, x], return_counts=True); k = u[n.argmax()]
            if (m[y, x] == 3).mean() > .34: k = 3
            if k < 0: continue
            s = m[y, x] == k; v = b[y, x, s, 0].mean() * gain; h = b[y, x, s, 1].mean(); r = hx(R[NAMES[k]]); f = v * len(r) + ((x + y & 1) - .5) * .22; c = r[int(np.clip(f, 0, len(r) - 1))]; g = np.floor(h * 4) / 4 * (glow if st == 2 else glow * .45) * (k < 3); o[y, x] = np.clip(c + GL * g, 0, 255); on[y, x] = 1
    return o, on
def shadow(on, d=((1, 1), (1, 0), (0, 1), (2, 2), (2, 1), (1, 2))):
    s = np.zeros_like(on)
    for dy, dx in d: s[dy:, dx:] |= on[:128 - dy, :128 - dx]
    return s & ~on
def noise(w, h, sx, sy, seed):
    r = np.random.default_rng(seed); g = r.random((h // sy + 3, w // sx + 3)); y, x = np.mgrid[0:h, 0:w]; y = y / sy; x = x / sx; a, b = y.astype(int), x.astype(int); f, e = y - a, x - b; f = f * f * (3 - 2 * f); e = e * e * (3 - 2 * e); return (g[a, b] * (1 - e) + g[a, b + 1] * e) * (1 - f) + (g[a + 1, b] * (1 - e) + g[a + 1, b + 1] * e) * f
SKY = hx('0c0e1a 12162a 1a203a 252e4c 344062 4a587a 6a7894 98a2b0'); MOON = hx('b9b7a4 d6d2ba ece7cf')
def sky():
    """a cold night: a large moon behind the towers, torn clouds in front of it"""
    y, x = np.mgrid[0:128, 0:128]; mx, my, r = 93, 52, 17; d = np.hypot(x - mx, y - my); v = .10 + .26 * y / 128 + .52 * np.clip(1 - (d - r) / 58, 0, 1) ** 2; c = sum(noise(128, 128, a, b, k) * w for a, b, k, w in ((44, 11, 1, .5), (20, 6, 2, .3), (9, 3, 3, .2)))
    cl = np.clip((c - .46) * 5, 0, 1); lit = np.clip(1.1 - d / 75, .12, 1); v = v * (1 - cl) + (.10 + .52 * lit * (1.15 - c)) * cl; f = np.clip(v * 8 + ((x + y) % 2 - .5) * .35, 0, 7).astype(int); o = SKY[f]; m = (d < r) & (cl < .55); t = noise(128, 128, 7, 6, 9) * 1.6 + (x - mx + my - y) * -.02 + .5; o[m] = MOON[np.clip(t, 0, 2).astype(int)][m]; o[(d < r) & (cl >= .55) & (cl < .9)] = SKY[7]; return o
def pack():
    sys.path.insert(0, D + '/../pack'); import squeeze; out = ['/* made by design/title/title.py */']; P = []; N = []
    def add(name, o, on, sort=None):
        q = (o.round().astype(int)); q = (q[..., 0] >> 3) << 11 | (q[..., 1] >> 2) << 5 | q[..., 2] >> 3; u = sorted(set(q[on]), key=lambda c: (c >> 11) * 2 + (c >> 5 & 63) * 2 + (c & 31)); assert len(u) < 256, len(u); L = {c: i + 1 for i, c in enumerate(u)}; a = np.zeros(q.shape, np.uint8); a[on] = [L[c] for c in q[on]]
        N.append(name); P.append((0, 128, a.tobytes())); out.append('static const uint16_t %s_p[%d]={0,%s};' % (name, len(u) + 1, ','.join(map(str, u)))); return L
    hy = 86; o, on = picture(1, 0, hy); s = shadow(on); o[s] = (8, 6, 9); on |= s; rows = np.where(on.any(1))[0]; assert rows[-1] < 56; add('ti_let', o[:56], on[:56])
    f, m = picture(9, 1, hy, 1.4); g = sky(); g[m] = f[m]; L = add('ti_far', g, np.ones((128, 128), bool)); five = lambda C: [L[c] for c in {(int(a) >> 3) << 11 | (int(b) >> 2) << 5 | int(e) >> 3 for a, b, e in C} if c in L]
    sk = five(SKY); li = five(hx(R['LIT'])); out += ['static const uint8_t ti_sky[]={%s}, ti_lit[]={%s};' % (','.join(map(str, sk)), ','.join(map(str, li)))]
    od, b = squeeze.run(P); out.append(squeeze.odds('ti_o', od[0]))
    for n, c in zip(N, b): out.append('static const uint8_t %s[%d]={%s};' % (n, len(c), ','.join(map(str, c)))); print(n, len(c), 'bytes')
    open(D + '/../../src/title.h', 'w').write('\n'.join(out) + '\n')
if __name__ == '__main__': build(); pack()
