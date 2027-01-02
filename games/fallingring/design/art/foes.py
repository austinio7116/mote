"""The creatures as pictures 96 x 96 at the real size (32 pixels a metre): foes.py [sheet]"""
import subprocess, os, numpy as np; D = os.path.dirname(os.path.abspath(__file__)); BIN = os.path.expanduser('~/.cache/fallingring/foes'); S = 4; N = 96
ANG = [0, 45, 90, 135, 180]; EXP = .72
CREW = 'DRAG DOOR STOKE DRIVER MITE VULT LONG GUN CHOIR SWELL HOUND HANG WEDGE TALL ROTOR SPLIT RIVET WATCH'.split()      # 4 to 21 in the game
FRAMES = [(a, 0, f) for a in ANG for f in range(4)] + [(0, 1, f) for f in range(3)] + [(0, 2, 0)] + [(0, 3, f) for f in range(5)]
def build(): subprocess.run(['gcc', '-O3', '-ffast-math', '-march=native', '-fopenmp', '-w', D + '/foes.c', '-lm', '-o', BIN], check=True)
def tone(c): l = c.mean(-1, keepdims=True); c = np.maximum(l + (c - l) * 1.1, 0) * EXP; return np.clip((c * (2.51 * c + .03)) / (c * (2.43 * c + .59) + .14), 0, 1) ** (1 / 2.05)
def one(who, ang, kind, f):
    q = np.frombuffer(subprocess.run([BIN, str(who), str(N * S), str(ang), str(kind), str(f)], capture_output=True, check=True).stdout, np.float32).reshape(N * S, N * S, 4); k = (q[..., 3:] > 0).astype(float); g = (q[..., 3:] > 1.5).astype(float); dn = lambda a: a.reshape(N, S, N, S, -1).mean((1, 3)); A = dn(k); c = dn(tone(q[..., :3]) * k) / np.maximum(A, .01); m = dn(k); pc = np.pad(c * m, ((1, 1), (1, 1), (0, 0))); pm = np.pad(m, ((1, 1), (1, 1), (0, 0))); nb = lambda a: a[:-2, 1:-1] + a[2:, 1:-1] + a[1:-1, :-2] + a[1:-1, 2:]; av = nb(pc) / np.maximum(nb(pm), .01); c = np.clip(c + .65 * (c - av) * (nb(pm) > .5), 0, 1); return c, A[..., 0] > .5, dn(g)[..., 0] > .5      # colour, solid, shining
if __name__ == '__main__':
    from PIL import Image; import sys; rows = []
    for w in range(3):
        r = []
        for c, s, g in __import__('pickle').load(open(os.path.expanduser(f'~/.cache/fallingring/foe{w}.pkl'), 'rb')): r.append(np.where(s[..., None], c, (.10, .11, .13)))
        rows.append(np.vstack([np.hstack(r[:15]), np.hstack(r[15:] + [r[0] * 0 + .1] * (30 - len(r)))[:, :96 * 15]]))
    Image.fromarray((np.vstack(rows) * 255).astype(np.uint8)).save('/tmp/claude-1000/s/831594049805/scratchpad/foes.png')
