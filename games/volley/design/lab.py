# Which learner should the opponent have? Every one predicts each stroke before it sees it, on strokes logged from real matches (VOLLEY_LOG / sim ... 1, lines "SAW dir kind .. | 16 seen things").
# lab.py saw0.txt saw1.txt ...    prints: share guessed right, and the mean surprise in bits (1.58 = knows nothing), over strokes 1-40, 41-150, after
import sys, numpy as np
def rows(f):
    for l in open(f):
        a, z = l.split('|'); yield int(a.split()[1]), np.array([int(c) for c in z.strip()], float)
soft = lambda s: (lambda e: e / e.sum())(np.exp(s - s.max()))
class Even:
    def p(s, x): return np.ones(3) / 3
    def learn(s, x, d): pass
class Counts:                                    # how often each direction, whatever the situation
    def __init__(s): s.c = np.ones(3)
    def p(s, x): return s.c / s.c.sum()
    def learn(s, x, d): s.c = s.c * .98 + .02; s.c[d] += 1
class Table:                                     # a count for each exact situation
    def __init__(s): s.t = {}
    def p(s, x): c = s.t.get(tuple(x), np.ones(3)); return c / c.sum()
    def learn(s, x, d): c = s.t.setdefault(tuple(x), np.ones(3)); c *= .98; c[d] += 1
class Soft:                                      # one softmax layer, one step a stroke: 48 numbers
    def __init__(s, r, fade): s.w = np.zeros((16, 3)); s.r = r; s.f = fade
    def p(s, x): return soft(x @ s.w)
    def learn(s, x, d):
        g = -s.p(x); g[d] += 1; on = x > 0; s.w[on] = s.w[on] * s.f + s.r * 3 / x.sum() * g
class Net:                                       # 16-12-3, with 8 remembered strokes practised again each time
    def __init__(s, h=12, r=.1, again=8): q = np.random.default_rng(1); s.a = q.normal(0, .5, (16, h)); s.b = np.zeros((h, 3)); s.r = r; s.m = []; s.again = again; s.q = q
    def p(s, x): return soft(np.tanh(x @ s.a) @ s.b)
    def one(s, x, d): h = np.tanh(x @ s.a); g = -soft(h @ s.b); g[d] += 1; e = (s.b @ g) * (1 - h * h); s.b += s.r * np.outer(h, g); s.a += s.r * np.outer(x, e)
    def learn(s, x, d):
        s.m = (s.m + [(x, d)])[-120:]; s.one(x, d)
        for i in s.q.integers(0, len(s.m), s.again): s.one(*s.m[i])
M = {'even': Even, 'counts': Counts, 'table': Table, 'soft .30/.985': lambda: Soft(.3, .985), 'soft .15/.99': lambda: Soft(.15, .99), 'soft .10/.995': lambda: Soft(.1, .995), 'soft .05/1': lambda: Soft(.05, 1), 'net 12': Net, 'net 12 slow': lambda: Net(r=.03)}
for f in sys.argv[1:]:
    D = list(rows(f)); print(f.split('/')[-1], len(D))
    for n, m in M.items():
        hit = np.zeros((len(D), 2)); j = 0; seg = 400                     # a fresh player each 400 strokes
        for i, (d, x) in enumerate(D):
            if i % seg == 0: k = m()
            p = k.p(x); hit[i] = p.argmax() == d, -np.log2(max(p[d], 1e-4)); k.learn(x, d)
        t = np.arange(len(D)) % seg; print('  %-14s' % n, ' '.join('%3.0f%% %.2f |' % (100 * hit[(t >= a) & (t < b), 0].mean(), hit[(t >= a) & (t < b), 1].mean()) for a, b in ((0, 40), (40, 150), (150, seg))))
