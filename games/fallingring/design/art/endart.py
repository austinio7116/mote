"""The pictures of the ending: the escape ship from two sides, the planet, a strip of the Ring's plates, the nebula.  endart.py [OUT.png]; crew.py packs them behind the creatures"""
import subprocess, os, sys, pickle, numpy as np; import bosses; D = bosses.D; C = bosses.C
def fall():
    t = open(D + '/ring.c').read()      # the planet is small here: larger cracks, fewer stars
    for a, b in (("if (r > .972f) { float k = (r - .972f) * 36", "if (r > .990f) { float k = (r - .990f) * 100"), ("float n = fb(p, 5), m", "float n = fb(p, 3.2f), m"), ("v(n * .5f, 2, 0)), 9)", "v(n * .5f, 2, 0)), 5)"), ("v(n * .35f, 5, 1)), 7.5f)", "v(n * .35f, 5, 1)), 4.2f)"), ("v(1, n * .3f, 9)), 17)", "v(1, n * .3f, 9)), 9)")): assert t.count(a) == 1, a; t = t.replace(a, b)
    open(C + '/ring_e.c', 'w').write(t); subprocess.run(['gcc', '-O3', '-ffast-math', '-march=native', '-fopenmp', '-w', '-I' + D, '-I' + C, D + '/fall.c', '-lm', '-o', C + '/fall'], check=True)
def raw(m, w, h):
    q = np.frombuffer(subprocess.run([C + '/fall', str(m)], capture_output=True, check=True).stdout, np.float32).reshape(h * 4, w * 4, 4)[..., :3].copy()
    if m == 4:      # what is hot shines over what is beside it
        b = np.clip(q - 1.1, 0, 4)
        for _ in range(3):
            for ax in (0, 1): b = sum(np.roll(b, k, ax) for k in range(-10, 11)) / 21
        q += b * .9
    return q.reshape(h, 4, w, 4, 3).mean((1, 3))
def film(q): return np.clip(q * (2.51 * q + .03) / (q * (2.43 * q + .59) + .14), 0, 1) ** (1 / 2.2)
def make():
    bosses.build(); fall(); ship = [bosses.one(25, a, 0, 0) for a in (0, 30)]
    p = film(raw(4, 96, 96)); y, x = np.mgrid[:96, :96]; s = (x - 47.5) ** 2 + (y - 47.5) ** 2 < 47.4 ** 2
    g = raw(5, 128, 24); tex = np.clip(np.round(film(g[..., :1] * .95)[..., 0] * 32), 1, 32).astype(np.uint8); tex[g[..., 1] - g[..., 2] * 1.37 > .25] = 40; n = raw(6, 33, 33)[..., 0]; neb = np.clip(n / max(n.max(), 1e-3) * 39, 0, 39).astype(np.uint8) + 1; pickle.dump((ship, (p, s), tex, neb), open(C + '/ending.pkl', 'wb')); return ship, (p, s), tex, neb
if __name__ == '__main__':
    from PIL import Image; ship, (p, s), tex, neb = make(); W = np.zeros((176, 176 * 2 + 128 + 8, 3)); [W.__setitem__((slice(0, 176), slice(i * 176, i * 176 + 176)), np.where(c[1][..., None], c[0], .1)) for i, c in enumerate(ship)]; W[:96, 356:452] = np.where(s[..., None], p, 0); W[100:124, 356:484] = tex[..., None] / 40; W[130:163, 356:389] = neb[..., None] / 40; Image.fromarray((W * 255).astype(np.uint8)).resize((488 * 3, 528), 0).save(sys.argv[1])
