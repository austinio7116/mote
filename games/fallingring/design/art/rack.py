"""The crew store: the dead lie on shelves, strapped down and numbered. Two to a tile of two metres, in the colours of the grown sections; goes over ALT while the last fight lasts.  rack.py [OUT.png]"""
import sys, os, re, numpy as np; D = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, D); from tex import *; from PIL import Image
DIG = ['757', '262', '717', '717', '571', '747', '447', '711', '757', '757']      # only lines on a plate, too small to read
def body(t, cy, flip, seed, cloth, bare):
    r = np.random.default_rng(seed); x = (2 - U if flip else U) - .16; y = W - cy; X = [0, .05, .14, .24, .30, .40, .62, .86, 1.0, 1.25, 1.5, 1.58, 1.66, 1.70]; Y = [.03, .125, .145, .09, .15, .20, .185, .165, .175, .13, .095, .10, .12, .02]
    hw = np.interp(x, X, Y, 0, 0); base = .30; c = base - hw; d = np.where(hw > 0, hw - np.abs(y - c), -1); q = np.clip(1 - ((y - c) / np.maximum(hw, .01)) ** 2, 0, 1); fold = .010 * np.sin(x * 46 + 9 * y + 3 * noise(6, seed)) * (x > .28) + .012 * noise(20, seed + 1); m = (d > 0) & (x > 0) & (x < 1.7)
    t.h = np.where(m, -.05 + .17 * np.sqrt(q) * np.clip(hw / .15, .5, 1.2) + fold, t.h); col = np.where((x < .255)[..., None], np.array(bare), np.array(cloth) * (.62 + .75 * noise(9, seed + 2))[..., None]); stain = ss(.56, .74, fbm(4, seed + 6)) * (x > .3); col = col * (1 - .75 * stain[..., None]) + np.array((.16, .045, .03)) * stain[..., None] * .75
    eye = np.hypot(x - .115, (y - c) + .012) < .030; col = np.where(eye[..., None], .03, col); t.a = np.where(m[..., None], col, t.a); t.sp = np.where(m, .2, t.sp); t.r = np.where(m, 1., t.r)
    for s in (.52, 1.02, 1.46): k = m & (np.abs(x - s) < .030); t.h = np.where(k, t.h + .028, t.h); t.a = np.where(k[..., None], np.array((.10, .075, .05)), t.a)
def rack():
    t = T((.15, .165, .135)); cloth = (.50, .47, .37)
    for j, (flip, seed, bare) in enumerate(((0, 5, (.36, .30, .22)), (1, 9, (.28, .33, .22)))):
        cy = j + .47; d = rect(1, cy, .955, .385, .04); t.on(d, -.12, .03); t.tint(d, .34); body(t, cy, flip, seed, cloth, bare)
        e = rect(1, j + .93, 2, .055); t.on(e, .05, .015, (.34, .31, .21)); [t.on(rect(p, cy, .035, .47), .05, .015, (.25, .24, .18)) for p in (.02, 1.98)]; t.bolts([(p, j + .93) for p in (.10, .9, 1.1, 1.9)], .020)
        px = 1.52 if not flip else .48; n = rect(px, j + .915, .20, .085, .02); t.on(n, .03, .01, (.72, .62, .24)); [t.tint(rect(px + k * .085, j + .915, .024, .052), .10) for k in (-1.3, -.4, .5, 1.3)]; gx = .34 if not flip else 1.66; t.glow(rect(gx, j + .925, .045, .026), (.28, 1.5, .10)) if j else None
    return t.done(2, .35, 777)
if __name__ == '__main__':
    a, e = rack(); a = a * 1.35; src = open(D + '/../../src/pics.h').read(); g = lambda n: np.array([int(v) for v in re.search(n + r'\[\d+\] = \{([^}]*)\}', src).group(1).split(',') if v.strip()]); p = g('PAL_2'); P = np.stack([p >> 16 & 255, p >> 8 & 255, p & 255], 1) / 255.; c, h = down(a * 1.05 + e), down(e); ix = []; show = None
    for m in range(4):
        k = crisp(tone(c), .5 if m == 0 else .25).reshape(-1, 3); hot = (h.max(-1) > .30).reshape(-1); w = np.array((.9, 1.2, .7)); q = ((k[:, None] - P[None, :224]) ** 2 * w).sum(-1).argmin(1); q2 = ((k[:, None] - P[None, 224:]) ** 2 * w).sum(-1).argmin(1) + 224; i = np.where(hot, q2, q); ix.append(i)
        if m == 0: show = P[i].reshape(64, 64, 3)
        s = c.shape[0] // 2; c = c.reshape(s, 2, s, 2, 3).mean((1, 3)); h = h.reshape(s, 2, s, 2, 3).mean((1, 3))
    v = np.concatenate(ix); open(D + '/../../src/rack.h', 'w').write('/* made by design/art/rack.py */\nstatic const uint8_t TEXR[%d] = {\n' % len(v) + '\n'.join(','.join(map(str, v[i:i + 40])) + ',' for i in range(0, len(v), 40)) + '\n};\n')
    if len(sys.argv) > 1: Image.fromarray((np.hstack([np.tile(show, (2, 2, 1)), np.tile(crisp(tone(down(a * 1.05 + e))), (2, 2, 1))]) * 255).astype(np.uint8)).resize((1024, 512), 0).save(sys.argv[1])
    print(len(v))
