"""The bosses as pictures 176 x 176 (13 m wide and high): bosses.py WHO OUT.png [again] draws the sheet; the pictures go to ~/.cache/fallingring/foeWHO.pkl"""
import subprocess, os, sys, pickle, numpy as np; D = os.path.dirname(os.path.abspath(__file__)); C = os.path.expanduser('~/.cache/fallingring'); BIN = C + '/bosses'; S = 3; N = 176; sys.path.insert(0, D)
from foes import tone, ANG; FRAMES = [(a, 0, f) for a in ANG for f in range(4)] + [(0, 1, f) for f in range(5)] + [(0, 3, f) for f in range(4)]
def build(): subprocess.run(['gcc', '-O3', '-ffast-math', '-march=native', '-fopenmp', '-w', D + '/bosses.c', '-lm', '-o', BIN], check=True)
def one(w, a, k, f):
    q = np.frombuffer(subprocess.run([BIN, str(w), str(N * S), str(a), str(k), str(f)], capture_output=True, check=True).stdout, np.float32).reshape(N * S, N * S, 4); k = (q[..., 3:] > 0).astype(float); g = (q[..., 3:] > 1.5).astype(float); dn = lambda a: a.reshape(N, S, N, S, -1).mean((1, 3)); A = dn(k); c = dn(tone(q[..., :3]) * k) / np.maximum(A, .01); m = A; pc = np.pad(c * m, ((1, 1), (1, 1), (0, 0))); pm = np.pad(m, ((1, 1), (1, 1), (0, 0))); nb = lambda a: a[:-2, 1:-1] + a[2:, 1:-1] + a[1:-1, :-2] + a[1:-1, 2:]; av = nb(pc) / np.maximum(nb(pm), .01); c = np.clip(c + .65 * (c - av) * (nb(pm) > .5), 0, 1); return c, A[..., 0] > .5, dn(g)[..., 0] > .5
if __name__ == '__main__':
    from PIL import Image; w = int(sys.argv[1]); f = f'{C}/foe{w}.pkl'; build()
    from concurrent.futures import ThreadPoolExecutor as T
    if len(sys.argv) > 3 or not os.path.exists(f): pickle.dump(list(T(3).map(lambda q: one(w, *q), FRAMES)), open(f, 'wb'))
    r = [np.where(s[..., None], c, (.10, .11, .13)) for c, s, g in pickle.load(open(f, 'rb'))]; r += [r[0] * 0] * 3; Image.fromarray((np.vstack([np.hstack(r[i:i + 8]) for i in range(0, 32, 8)]) * 255).astype(np.uint8)).resize((1920, 960), 0).save(sys.argv[2])
