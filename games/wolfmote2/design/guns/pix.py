"""From the model to pixel art: every material has its own short ramp of chosen tones, tones sit in clean patches, and a part that lies over another throws a line of shadow in the lower one's own dark tone."""
from look import *
R = lambda s: np.array([[int(h[i:i + 2], 16) for i in (0, 2, 4)] for h in s.split()], float) / 255
MATS = 'SKIN NAIL SLEEVE CUFF LEATHER STEEL BLUED BLACK BRASS WALNUT RED COPPER GLOW HOT DIAL GREEN DARK SILVER ORANGE CASE TUBE FLAME'.split()
RAMP = dict(SKIN='4a2028 7c3a34 a8583f cf7f56 eba878 ffd3a2', NAIL='a8583f eba878 ffd3a2', SLEEVE='1e2420 343c2a 505a38 717a4a 949a62', CUFF='262c22 444c32 646e42 8a9258 b0b478', LEATHER='181218 30222a 4e363a 76544e a27e68',
 STEEL='1c1e2a 3a4054 646c82 959eb0 c8d0d8 fbf9ee', SILVER='2c3040 5c667c 98a4b4 d0d8de ffffff', BLUED='10121c 1f2536 333d55 505e7c 7f90ab c6d2dc', TUBE='141724 283047 44506c 6c7c98 a2b2c4 eef2f0', CASE='1e1a26 3a3646 5c5a6c 86889a b6bac2 f2ecdc', BLACK='0c0c14 1b1c28 34384a 646c80',
 BRASS='3c1e16 74421c b0762a e0ae48 fbe08a fffbd8', COPPER='3e1618 7a3222 b85a30 e48e50 ffc88c', WALNUT='2a1014 50221a 7a3a1e a45a2a cc8442', RED='460c18 881820 c42c26 ec5c40 ffa484', GLOW='0c2c8c 1458d0 2490f4 5cc8ff a8ecff f4ffff', HOT='0a2450 1460b4 38acf0 a4ecff', DIAL='6a3c1c a86c30 d8a050', GREEN='10161e 1e2a34 32454e 4e6870 7c9a9c b8d0c8', DARK='07070c', FLAME='d8480c ff9a28 ffe070 fffbd8', ORANGE='a82410 ff5a1c ffb050')
def names():
    import re; s = open(D + '/sculpt.h').read(); i = s.index('enum'); return [x.strip() for x in s[s.index('{', i) + 1:s.index('}', i)].split(',') if x.strip()]
def lum(c): return c @ np.array((.30, .56, .14))
class Conv:
    """thresholds are fixed for a gun from its frames at rest, so a surface keeps its tones while it moves"""
    def __init__(s, gun): s.g = gun; s.N = names(); s.t = {}; s.pal = [np.zeros(3)]; s.at = {}; s.S = 4
    def colour(s, m, fire):
        k = (m, fire)
        if k not in s.at:
            r = R(RAMP[s.N[m]]);
            if fire == 1: r = np.clip(r * (1.12, .98, .74) + (.07, .025, 0), 0, 1)
            if fire == 2: r = np.clip(r * (.62, .92, 1.06) + (0, .06, .20), 0, 1)
            s.at[k] = len(s.pal); s.pal += list(r)
        return s.at[k], len(R(RAMP[s.N[m]]))
    def split(s, a):
        S = s.S; h, w = a.shape[0] // S, a.shape[1] // S; b = a.reshape(h, S, w, S, 4).transpose(0, 2, 1, 3, 4).reshape(h, w, S * S, 4); A = b[..., 3]; on = A > 0; k = on.mean(2) >= .5; mm = np.where(on, (A - 1).astype(int), -1); dz = np.where(on, (A - 1) % 1, 9)
        best = np.full((h, w), -1); bc = np.zeros((h, w))
        for m in range(len(s.N)): c = (mm == m).sum(2) * (1.25 if s.N[m] in ('BRASS', 'STEEL', 'SILVER') else 1); u = c > bc; best[u] = m; bc[u] = c[u]
        use = mm == best[..., None]; n = np.maximum(use.sum(2), 1); c = (tone(b[..., :3]) * use[..., None]).sum(2) / n[..., None]; z = np.where(use, dz, 0).sum(2) / n * 100; best[~k] = -1; return best, c, z
    def learn(s, L):
        V = {}
        for m, c, z in L:
            for i in np.unique(m[m >= 0]): V.setdefault(i, []).append(lum(c[m == i]))
        for i, v in V.items():
            v = np.concatenate(v); n = len(R(RAMP[s.N[i]])); lo, hi = np.percentile(v, 3), np.percentile(v, 99.3); q = np.linspace(0, 1, n + 1)[1:-1]; s.t[i] = .5 * (lo + (hi - lo) * q ** 1.05) + .5 * np.quantile(v, np.array([.10, .34, .64, .86, .965, .99])[:n - 1] if n > 3 else q)
            if s.N[i] == 'RED': s.t[i] = np.array([.10, .26, .46, .72])
    def run(s, a, fire=0, clean=2):
        m, c, z = s.split(a); H, W_ = m.shape; T = np.zeros((H, W_), int); l = lum(c); sm = l.copy()
        P = np.pad(l, 1, 'edge'); MP = np.pad(m, 1, constant_values=-1); acc = l * 2; n = np.full(l.shape, 2.)      # quiet each surface a little, only inside itself
        for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)): q = MP[1 + dy:H + 1 + dy, 1 + dx:W_ + 1 + dx] == m; acc += np.where(q, P[1 + dy:H + 1 + dy, 1 + dx:W_ + 1 + dx], 0) * .5; n += q * .5
        sm = np.where(np.abs(l - acc / n) > .10, l, acc / n)
        for i in np.unique(m[m >= 0]): th = s.t.get(i); e = m == i; T[e] = 0 if th is None or not len(th) else np.searchsorted(np.sort(th), sm[e])
        for _ in range(clean):      # no lone pixels: one that no neighbour agrees with joins the tone most of them have
            MP = np.pad(m, 1, constant_values=-1); TP = np.pad(T, 1); nb = [(MP[1 + dy:H + 1 + dy, 1 + dx:W_ + 1 + dx] == m, TP[1 + dy:H + 1 + dy, 1 + dx:W_ + 1 + dx]) for dy in (-1, 0, 1) for dx in (-1, 0, 1) if dy or dx]; same = sum((q & (t == T)).astype(int) for q, t in nb); vote = np.zeros((8, H, W_))
            for q, t in nb:
                for v in range(7): vote[v] += q & (t == v)
            j = vote.argmax(0); lone = (same <= 1) & (vote.max(0) >= 3) & (m >= 0) & ~((T >= 5) & (same >= 1)); T = np.where(lone, j, T)
        ZP = np.pad(np.where(m >= 0, z, 999), 1, constant_values=999); near = np.zeros((H, W_), bool)      # the line of shadow under an edge
        for dy, dx in ((0, -1), (-1, 0), (0, 1), (1, 0)): near |= ZP[1 + dy:H + 1 + dy, 1 + dx:W_ + 1 + dx] < z - (1.5 if dy < 0 or dx < 0 else 2.4)
        near &= m != s.N.index('GLOW'); T = np.where(near & (m >= 0), np.maximum(np.minimum(T - 2, 1), 0), T)
        o = np.zeros((H, W_), np.uint8)
        for i in np.unique(m[m >= 0]):
            e = m == i
            for w in ((0,) if not fire else (0, 1)):
                f = 1 if fire and w else 0; b0, n = s.colour(i, f); sel = e if not fire else e & ((c[..., 0] > c[..., 2] * 1.0 + .0) if w else ~(c[..., 0] > c[..., 2])); o[sel] = b0 + np.minimum(T[sel], n - 1)
        if s.g == 8:
            for i in np.unique(m[m >= 0]):
                if s.N[i] in ('GLOW', 'HOT', 'DIAL', 'ORANGE', 'DARK', 'SLEEVE'): continue
                e = (m == i) & (c[..., 2] > c[..., 0] * 1.55 + .04) if s.N[i] not in ('BLUED', 'GREEN') else (m == i) & (c[..., 2] > c[..., 0] * 1.9 + .05); b0, n = s.colour(i, 2); o[e] = b0 + np.minimum(T[e], n - 1)
        return o
FIREF = {1: (9,), 4: (9,), 8: (), 0: (), 2: (9, 12), 3: (9,), 5: (10, 12, 14), 6: (10, 11, 12), 7: (9,)}
def convert(g, n, S=4, only=None):
    k = Conv(g); L = [raw(g, f, S) for f in range(n)] if only is None else [raw(g, f, S) for f in only]; base = [k.split(a) for a, _ in L[:3]]; k.learn(base); more = Conv(g); more.learn([k.split(a) for a, _ in L[3:]]) if len(L) > 3 else 0; k.t = {**more.t, **k.t}; fs = range(n) if only is None else only; I = [k.run(a, 1 if f in FIREF[g] else 0) for f, (a, _) in zip(fs, L)]; return np.array(k.pal), I, [m for _, m in L]
if __name__ == '__main__':
    build(); g = int(sys.argv[1]); fs = [int(x) for x in sys.argv[2].split(',')]; p, I, _ = convert(g, 0, 4, fs); p[0] = (.22, .19, .17); z = int(sys.argv[3]) if len(sys.argv) > 3 else 6; im = [np.repeat(np.repeat(p[i[45:]], z, 0), z, 1) for i in I]; c = 2 if len(im) > 1 else 1
    while len(im) % c: im.append(im[0] * 0)
    Image.fromarray((np.vstack([np.hstack(im[i:i + c]) for i in range(0, len(im), c)]) * 255).astype(np.uint8)).save(W + '/look.png'); print(len(p), 'colours')
