"""Ilve: a tall kicker in a long dark blue coat with split tails and a braid."""
from build import *
def build(ntri=1300, tex=128):
    F = Figure({'caucasian-female-young': .55, 'asian-female-young': .45, 'universal-female-young-maxmuscle-averageweight': .6, 'prop-female-young-maxmuscle-averageweight': 1}, 1.78)
    J = F.J; b = lambda B, *n: sum(B[:, BI[x]] for x in n); hip = J['pelvis'][1]; waist = hip + .13; knee = J['shinL'][1]; ank = J['footL'][1]; E = F.eye['L']; hd = J['head']; h = F.h
    arms = lambda B: b(B, 'armR', 'foreR', 'handR', 'armL', 'foreL', 'handL'); neckY = J['neck'][1]; sh = J['armL'][1]
    def hide(V, B):
        H = B[:, BI['head']] > .5; scalp = H & ((V[:, 1] > E[1] + .080) | (V[:, 2] < hd[2] - .03) & (V[:, 1] > E[1] - .01))
        return (V[:, 1] < neckY + .012) & (b(B, 'handL', 'handR') < .35) | scalp
    F.fists('fist', dens=1.6)
    F.skin('skin', hide, dens=1.5)
    for sd in 'lr':
        T = tris([f for f, g in zip(h.F, h.G) if g == 'helper-%s-eye' % sd]); V, T, B = compact(h.V, T, F.B); B[:] = 0; B[:, BI['head']] = 1; q = V[T].mean(1)[:, 2] > E[2] + .002; V, T, B = compact(V, T[q], B); V[:, 2] -= .0015; F.parts.append(Part('eye', V, T, B, dens=.3))
    def ct(V, B): return (V[:, 1] > waist - .05) & (V[:, 1] < neckY + .03) & (arms(B) < .55)
    F.shell('coat', ct, lambda V, N, B: .014 + .004 * ss(sh - .1, sh, V[:, 1]), sm=26, lip=.012)
    def sl(V, B): return (arms(B) > .30) & (b(B, 'handL', 'handR') < .45)
    F.shell('sleeve', sl, lambda V, N, B: .013 + .010 * b(B, 'foreL', 'foreR'), sm=6, lip=.012, disp=lambda V: .004 * (1 - np.abs(np.sin(V[:, 0] * 46 + V[:, 1] * 20))) ** 2)
    # stand-up collar, open in front
    P = []; c = J['neck'] + [0, .0, .012]
    for i in range(3): t = i / 2; P.append([[(.078 + .018 * t) * np.sin(a), c[1] + .012 + .085 * t - .030 * t * np.exp(-((abs(a) - np.pi) / .001) ** 2) - .045 * (1 - t) * (np.cos(a)) * .9, c[2] - .012 * t + (.080 + .020 * t) * np.cos(a)] for a in np.radians(np.linspace(24, 336, 15))])
    V, T = grid(P); F.add('collar', V, T, {'neck': .5, 'chest': .5}, two=1, dens=1.3)
    # tails of the coat: a left and a right one, split behind
    ch = []
    for s_, k in ((1, 0), (-1, 2)):
        P = []; n = 8; L = .56
        for i in range(n):
            t = i / (n - 1); row = []
            for a in np.radians(np.linspace(38, 178, 10)):
                fold = .012 * np.sin(a * 9) * t; rx, rz = .172 + .070 * t + fold, .138 + .11 * t + fold; row.append([s_ * rx * np.sin(a), waist - .005 - L * t + .16 * t * (np.cos(a) > 0) * np.cos(a), rz * np.cos(a) - .012])
            P.append(row)
        V, T = grid(P); T = T if s_ > 0 else T[:, ::-1]; q = F.add('tail', V, T, {'pelvis': 1}, two=1, dens=1.2); t = np.clip((waist - V[:, 1]) / L, 0, 1); q.B[:] = 0
        w0 = np.clip(1 - t / .28, 0, 1); w2 = np.clip((t - .35) / .5, 0, 1); q.B[:, 0] = w0; q.B[:, 21 + k + 1] = w2 * (1 - w0); q.B[:, 21 + k] = 1 - q.B[:, 0] - q.B[:, 21 + k + 1]
        p0 = np.array([s_ * .10, waist - .03, -.06]); ch.append(('pelvis', k, [p0, p0 + [s_ * .035, -L * .5, -.045], p0 + [s_ * .06, -L * .98, -.09]]))
    F.shell('trousers', lambda V, B: (V[:, 1] < waist + .01) & (V[:, 1] > knee - .16) & (arms(B) < .3), .008, sm=10, lip=.01)
    F.shell('boot', lambda V, B: V[:, 1] < knee - .02, lambda V, N, B: (lambda o: o)(np.where((V[:, 1] < .035)[:, None], np.stack([N[:, 0] * .012, -.030 - V[:, 1] * .7, N[:, 2] * .016], 1), N * (.011 + .014 * ss(knee - .10, knee - .03, V[:, 1]))[:, None])), sm=5, lip=.012, dens=1.1)
    F.shell('belt', lambda V, B: (V[:, 1] > waist - .045) & (V[:, 1] < waist + .045) & (arms(B) < .2), .024, sm=20, lip=.012, dens=1.0)
    F.shell('glove', lambda V, B: (b(B, 'foreL', 'foreR', 'handL', 'handR') > .5) & (np.minimum(np.linalg.norm(V - J['handL'], axis=1), np.linalg.norm(V - J['handR'], axis=1)) < .085) & (b(B, 'handL', 'handR') < .97), .024, sm=2, lip=.012, dens=.9)
    def hr(V, B):
        z = V[:, 2] - hd[2]; y = V[:, 1] - E[1]; x = np.abs(V[:, 0]); ear = (x > .060) & (y < .008) & (z > -.02)
        return (B[:, BI['head']] > .5) & np.where(z > .045, y > .050 + .10 * np.maximum(0, .02 - x), y > -.06 + .11 * ss(-.03, .045, z)) & ~ear
    F.shell('hair', hr, lambda V, N, B: .010 + .010 * ss(-.02, -.07, V[:, 2] - hd[2]), sm=3, src='b', lip=.008, dens=1.1)
    # the braid: from the back of the head to the small of the back
    p0 = np.array([0, E[1] + .045, hd[2] - .115]); pts = [p0 + [0, .0, .02], p0 + [0, -.01, -.035], p0 + [0, -.10, -.06], p0 + [0, -.25, -.055], p0 + [0, -.40, -.05], p0 + [0, -.54, -.05]]; P = []; m = 22
    q_ = np.array(pts)
    for i in range(m):
        t = i / (m - 1) * (len(pts) - 1); a = min(int(t), len(pts) - 2); c = q_[a] + (q_[a + 1] - q_[a]) * (t - a); u = i / (m - 1); r = (.030 + .008 * abs(np.sin(i * 1.05))) * (1 - .35 * u) if i < m - 4 else [.020, .026, .020, .003][i - m + 4]; ax = [1, 0, 0]; d = q_[min(a + 1, len(pts) - 1)] - q_[a]; d = d / np.linalg.norm(d); v = np.cross(d, ax); P.append([c + r * (np.array(ax) * np.cos(w) + v * np.sin(w)) for w in np.linspace(0, 2 * np.pi, 9)[:-1]])
    V, T = grid(P, close=True); q = F.add('braid', V, T, {'head': 1}, dens=2.0); q.T = q.T if np.einsum('ij,ij->i', normals(q.V, q.T), q.V - q.V.mean(0)).mean() > 0 else q.T[:, ::-1]; yy = p0[1] - V[:, 1]; q.B[:] = 0; knots = [-.02, .06, .21, .38, .54]; bones = [BI['head'], 25, 26, 27]
    for i in range(3): t = np.clip((yy - (knots[i + 1] - .06)) / .12, 0, 1); q.B[:, bones[i + 1]] = t; q.B[:, bones[i]] = np.where(i == 0, 1 - t, np.minimum(q.B[:, bones[i]], 1 - t)) if i else 1 - t
    q.B /= q.B.sum(1, keepdims=True); ch.append(('head', 4, [p0 + [0, -.03, -.045], p0 + [0, -.21, -.057], p0 + [0, -.38, -.05], p0 + [0, -.54, -.05]]))
    def paint(F, n, V, N, ao):
        x, y, z = V.T; c = np.zeros((len(V), 3)); g = np.zeros(len(V)); teal, dark, trim = rgb('24527e'), rgb('16304f'), rgb('cfc6ae')
        if n == 'skin':
            c[:] = rgb('d9a27e'); c = lerp(c, rgb('a5684e'), ss(.55, .2, ao) * (y < E[1] - .13)); H = z > E[2] - .06; c = lerp(c, rgb('cf7d66'), .35 * np.exp(-((np.abs(x) - .036) ** 2 + (y - E[1] + .034) ** 2) / .0003) * H)
            ey = np.exp(-(((np.abs(x) - abs(E[0])) / .022) ** 2 + ((y - E[1] - .002) / .011) ** 2)) * (z > E[2] - .03); c = lerp(c, rgb('3a1f2a'), .85 * ey)
            c[(np.abs(x) > .010) & (np.abs(x) < .052) & (np.abs(y - E[1] - .021 - .16 * (np.abs(x) - .03)) < .0048) & (z > E[2] - .03)] = rgb('20161a')
            c = lerp(c, rgb('9a5a48'), .7 * np.exp(-((x / .010) ** 2 + ((y - E[1] + .046) / .005) ** 2)) * (z > E[2])); c = lerp(c, rgb('9c3a3c'), .95 * np.exp(-((x / .021) ** 2 + ((y - E[1] + .064) / .0065) ** 2) ** 2) * (z > E[2] - .02))
            hand = np.abs(x) > .3; c[hand] = rgb('2b2430'); kn = hand & (np.minimum(np.linalg.norm(V - J['handL'], axis=1), np.linalg.norm(V - J['handR'], axis=1)) > .068) & (N[:, 1] > .15); c[kn] = rgb('5f6e7e')
        elif n == 'eye':
            i = np.argmin([np.abs(x.mean() - F.eye[s][0]) for s in 'LR']); e = F.eye['LR'[i]]; d = np.hypot(x - e[0], y - e[1]); c[:] = rgb('c9c2bc'); c[y > e[1] + .003] *= .5; c[d < .0068] = rgb('2b5b78')
        elif n in ('hair', 'braid'):
            c[:] = rgb('1c1a24'); c = lerp(c, rgb('3f4058'), .55 * ((np.sin(np.arctan2(x, z - hd[2]) * 26) > .3) if n == 'hair' else (np.sin((y + np.abs(x) * 1.0) * 105) > .3))); st = (np.abs(x - .022) < .010) & (n == 'hair'); c[st] = rgb('d9e2ea')
            if n == 'braid': c[(np.abs(p0[1] - .485 - y) < .012) | (np.abs(p0[1] - .03 - y) < .014)] = rgb('c23a48')
        elif n in ('coat', 'sleeve', 'collar', 'tail'):
            c[:] = teal; c = lerp(c, dark, ss(.7, .3, ao))
            if n == 'coat':
                f = z > 0; line = x + .05 - .28 * (y - waist); c[f & (np.abs(line) < .011)] = trim; g[f & (np.abs(line) < .011)] = 1; c[f & (np.abs(line - .045) < .007) & (np.abs((y * 16) % 1 - .5) < .22)] = rgb('d8b45a')
            if n == 'sleeve': m = np.minimum(np.linalg.norm(V - J['handL'], axis=1), np.linalg.norm(V - J['handR'], axis=1)); c[(m < .130) & (m > .098)] = trim; g[(m < .130) & (m > .098)] = 1; a = np.minimum(np.linalg.norm(V - J['armL'], axis=1), np.linalg.norm(V - J['armR'], axis=1)); 
            if n == 'collar': c[y > c_top(x, z)] = trim; g[y > c_top(x, z)] = 1
            if n == 'tail': t = (waist - y) / .56; a = np.arctan2(np.abs(x), z); edge = (a < .86) | (a > 2.98); c[edge] = trim; hem = t > .915 - .28 * np.maximum(np.cos(a), 0); c[hem] = trim; g[edge | hem] = 1; c[(a > 1.2) & (a < 1.25)] = dark
        elif n == 'trousers': c[:] = rgb('3a3648'); c[np.abs(z) < .008] = rgb('57506a')
        elif n == 'boot':
            c[:] = rgb('443d4e'); c[y > knee - .055] = rgb('b9c6cf'); c[y < .012] = rgb('121015'); toe = (z > J['toeL'][2] - .01) & (y < .07); c[toe] = rgb('aab8c2'); shin = (np.abs(np.abs(x) - (np.abs(J['shinL'][0]) + (knee - y) * .06)) < .018) & (z > J['shinL'][2] + .015) & (y > ank + .05); c[shin] = rgb('8fa2b0'); g[shin] = 1
        elif n == 'belt': c[:] = rgb('b8303c'); c[np.abs(np.abs(y - waist) - .034) < .005] = rgb('701a26')
        elif n == 'fist': c[:] = rgb('2b2430'); m = np.minimum(np.linalg.norm(V - J['handL'], axis=1), np.linalg.norm(V - J['handR'], axis=1)); c[(m > .070) & (m < .098) & (N[:, 1] > -.1)] = rgb('5f6e7e')
        elif n == 'glove': c[:] = rgb('6f8292'); m = np.minimum(np.linalg.norm(V - J['handL'], axis=1), np.linalg.norm(V - J['handR'], axis=1)); c[np.abs(m - .05) < .008] = rgb('3c4a58')
        return c, g
    def c_top(x, z): a = np.arctan2(x, z - c[2]); return c[1] + .012 + .072
    def dens(F, n, V):
        k = np.ones(len(V))
        if n == 'skin': k[(V[:, 1] > hd[1] - .05) & (V[:, 2] > E[2] - .05)] = 9.0
        if n == 'hair': k[:] = 2.2
        return k
    finish(F, 'ilve', paint, ntri, tex, ch, dens); return F
