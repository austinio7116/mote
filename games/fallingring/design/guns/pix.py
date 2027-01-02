"""From the models (arms.c) to dots and colours"""
import os, subprocess, numpy as np; from PIL import Image
D = os.path.dirname(os.path.abspath(__file__)); B = os.path.expanduser('~/.cache/fallingring/arms')
NAMES = 'pistol cannon smg nail rail acid breaker arc disc rotary sawn spark ion plasma lance gravity sun fork'.split(); ORDER = [0, 1, 10, 11, 12, 2, 3, 4, 5, 6, 7, 8, 9, 13, 14, 15, 16, 17]      # the order in the game: the small ones first
FRAMES = [4, 5, 3, 4, 6, 4, 6, 4, 5, 4, 5, 3, 3, 4, 3, 5, 3, 4]; MAT = 'GLOVE RIB PLATE STRIPE RING SUIT SEAM STEEL DARKST BRASS COPPER BLACK YELLOW WHITE OLIVE RUST TEAL RED HOSE DARK DIAL NEEDLE GLOW CELL GEMA GEMB GEMC'.split(); GLOW, CELL, GEM = MAT.index('GLOW'), MAT.index('CELL'), MAT.index('GEMA')
def build(): os.makedirs(os.path.dirname(B), exist_ok=True); subprocess.run(['gcc', '-O3', '-ffast-math', '-march=native', '-fopenmp', '-w', D + '/arms.c', '-lm', '-o', B], check=True)
def tone(c): c = c * .80; c = c * (1 + c * .25) / (1 + c * .62); c = np.clip(c, 0, 1) ** (1 / 1.85); g = c.mean(-1, keepdims=True); c = np.clip(g + (c - g) * 1.15, 0, 1); return c * c * (3 - 2 * c) * .45 + c * .55
def raw(g, f, mode, k=4):
    n = '/dev/shm/arm_%d_%d_%d_%d.raw' % (os.getpid(), g, f, mode); p = subprocess.run([B, str(g), str(f), str(mode), str(k), n], check=True, capture_output=True, text=True).stdout.split(); a = np.fromfile(n, np.float32).reshape(128 * k, 140 * k, 4); os.remove(n); return a, (float(p[0]), float(p[1]))
def down(a, k=4):
    """-> colours, where there is something, where it glows, which crystal (0 none)"""
    h, w = a.shape[0] // k, a.shape[1] // k; m = a[..., 3].astype(int) - 1; f = lambda x: x.reshape(h, k, w, k, -1).mean((1, 3)); al = (m >= 0)[..., None].astype(float); A = f(al); c = f(tone(a[..., :3]) * al) / np.maximum(A, 1e-6); on = A[..., 0] >= .5; part = lambda q: f(q[..., None].astype(float))[..., 0]
    gem = np.stack([part(m == GEM + i) for i in range(3)], -1); which = np.where(gem.sum(-1) >= .5 * A[..., 0], gem.argmax(-1) + 1, 0) * on; hot = (part((m == GLOW) | (m == CELL)) >= .5 * A[..., 0]) & on; return c, on, hot, which
