import sys, subprocess, os, numpy as np; from PIL import Image
D = os.path.dirname(os.path.abspath(__file__)); W = os.path.expanduser('~/thumby-color/remaster_work/wolfmote/g')
def build(): subprocess.run(['gcc', '-O3', '-ffast-math', '-march=native', '-fopenmp', '-w', D + '/guns.c', '-lm', '-o', W + '/guns'], check=True)
def raw(g, f, S=4): r = subprocess.run([W + '/guns', str(g), str(f), str(S)], capture_output=True); return np.frombuffer(r.stdout, np.float32).reshape(121 * S, 128 * S, 4), [float(x) for x in r.stderr.split()]
def tone(c): c = np.maximum(c, 0); c = c * .86; l = c.mean(-1, keepdims=True); c = np.maximum(l + (c - l) * 1.06, 0); return np.clip(c / (1 + c * .30) * 1.22, 0, 1) ** (1 / 1.30)
def small(a, S):
    h, w = a.shape[0] // S, a.shape[1] // S; b = a.reshape(h, S, w, S, 4); k = b[..., 3].mean((1, 3)); b = np.dstack([b.reshape(h * S, w * S, 4)[..., :3], b.reshape(h * S, w * S, 4)[..., 3:] > 0]).reshape(h, S, w, S, 4); k = b[..., 3].mean((1, 3)); c = (tone(b[..., :3]) * b[..., 3:]).sum((1, 3)) / np.maximum(b[..., 3].sum((1, 3)), 1)[..., None]; return c, k >= .5
def crisp(c, k, a=.55):
    p = np.pad(c, ((1, 1), (1, 1), (0, 0)), 'edge'); m = np.pad(k, 1).astype(float); w = c * 0; n = np.zeros(k.shape)
    for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)): q = m[1 + dy:m.shape[0] - 1 + dy, 1 + dx:m.shape[1] - 1 + dx]; w += p[1 + dy:p.shape[0] - 1 + dy, 1 + dx:p.shape[1] - 1 + dx] * q[..., None]; n += q
    return np.clip(c + a * (c - w / np.maximum(n, 1)[..., None]) * (n > 0)[..., None], 0, 1)
def pal(px, n):      # rare colours count for more than their number, so that a brass bead keeps its brass
    u, c = np.unique((np.asarray(px) * 63).round().astype(int), axis=0, return_counts=True); u = u / 63.; w = c ** .45; W = np.array((1, 1.5, .8)); p = [u[c.argmax()]]
    d = ((u - p[0]) ** 2 * W).sum(1)
    for _ in range(n - 1): k = (d * w).argmax(); p.append(u[k]); d = np.minimum(d, ((u - u[k]) ** 2 * W).sum(1))
    p = np.array(p)
    for _ in range(14):
        a = ((u[:, None] - p[None]) ** 2 * W).sum(2).argmin(1)
        for k in range(n):
            if (a == k).any(): p[k] = np.average(u[a == k], axis=0, weights=w[a == k])
    return p
def snap(c, p): W = np.array((1, 1.5, .8)); d = ((c[..., None, :] - p) ** 2 * W).sum(-1); return p[d.argmin(-1)]
if __name__ == '__main__':
    build(); fs = [a.split(':') for a in sys.argv[1:]]; L = []
    for g, f in fs:
        a, m = raw(g, f); c, k = small(a, 4); c = crisp(c, k); c = snap(c, pal(c[k], 32)); print(g, f, m); bg = np.array((.30, .22, .18)); im = np.where(k[..., None], c, bg); big = np.where(a[..., 3:] > 0, tone(a[..., :3]), bg)
        L.append(np.hstack([np.asarray(Image.fromarray((im * 255).astype(np.uint8)).resize((512, 484), 0)), (big * 255).astype(np.uint8)]))
    Image.fromarray(np.vstack(L)).save(W + '/look.png')
