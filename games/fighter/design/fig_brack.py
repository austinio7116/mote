"""Brack: a foundry man. Broad, bare arms, dark red work jacket without sleeves, iron shoulder plate, heavy trousers and boots."""
from build import *
def build(ntri=1300, tex=128):
    def shape(h):
        pass
    F = Figure({'caucasian-male-young': .6, 'african-male-young': .4, 'universal-male-young-maxmuscle-averageweight': .75, 'universal-male-young-maxmuscle-maxweight': .3, 'prop-male-young-maxmuscle-averageweight': .5}, 1.90, shape)
    J = F.J; b = lambda B, *n: sum(B[:, BI[x]] for x in n); hip = J['pelvis'][1]; waist = hip + .12; knee = J['shinL'][1]; ank = J['footL'][1]
    armR = lambda B: b(B, 'armR', 'foreR', 'handR'); armL = lambda B: b(B, 'armL', 'foreL', 'handL'); arms = lambda B: armR(B) + armL(B)
    neckY = J['neck'][1]; sh = J['armL'][1]
    def hide(V, B):
        a = arms(B); torso = (V[:, 1] < sh + .035) & (a < .30) & (V[:, 1] > 0) & ~((V[:, 1] > neckY - .10) & (np.abs(V[:, 0]) < .055) & (V[:, 2] > 0))
        ey = F.eye['L']; scalp = (B[:, BI['head']] > .5) & (V[:, 1] > ey[1] + .085) | (B[:, BI['head']] > .5) & (V[:, 2] < J['head'][2] - .035) & (V[:, 1] > ey[1] - .0)
        return torso | (V[:, 1] < waist)& (a < .3) | scalp
    F.fists('fist', dens=1.6)
    F.skin('skin', hide, dens=1.6)
    h = F.h
    for sd in 'lr':
        T = tris([f for f, g in zip(h.F, h.G) if g == 'helper-%s-eye' % sd]); V, T, B = compact(h.V, T, F.B); B[:] = 0; B[:, BI['head']] = 1; q = V[T].mean(1)[:, 2] > F.eye['L'][2] + .002; V, T, B = compact(V, T[q], B); V[:, 2] -= .0015; F.parts.append(Part('eye', V, T, B, dens=.3))
    # jacket without sleeves, open at the throat
    def jk(V, B):
        th = np.abs(V[:, 0]); open_ = (V[:, 2] > .0) & (V[:, 1] > neckY - .16) & (th < .012 + (V[:, 1] - (neckY - .16)) * .42)
        return (V[:, 1] > waist - .06) & (V[:, 1] < neckY + .035) & (arms(B) < .42) & ~open_
    F.shell('jacket', jk, lambda V, N, B: .016 + .006 * ss(sh - .15, sh, V[:, 1]), sm=8, lip=.014)
    # skirt of the jacket
    P = []
    for k in range(6):
        y = waist + .005 - k * .042; r = []
        for j in range(25):
            a = np.radians(28 + (360 - 56) * j / 24); rx, rz = .178 + .012 * k, .135 + .012 * k; r.append([rx * np.sin(a), y, rz * np.cos(a) - .012])
        P.append(r)
    V, T = grid(P); p = F.add('skirt', V, T, {'pelvis': 1}, two=1)
    t = ss(waist, waist - .22, V[:, 1]) * .45; p.B[:, BI['pelvis']] = 1 - t; L = ss(-.06, .06, V[:, 0]); p.B[:, BI['thighL']] = t * L; p.B[:, BI['thighR']] = t * (1 - L)
    def tr(V, B): return (V[:, 1] < waist + .02) & (V[:, 1] > ank + .10) & (arms(B) < .3)
    def trd(V):
        a = np.arctan2(V[:, 2] - .0, np.abs(V[:, 0]) - .12); y = V[:, 1]
        return .006 * (1 - np.abs(np.sin(y * 38 + a * 1.5))) ** 2 * ss(knee + .10, knee - .02, y) + .005 * (1 - np.abs(np.sin(y * 24 - a * 2))) ** 2 * ss(hip - .22, hip - .05, y)
    F.shell('trousers', tr, lambda V, N, B: .022 + .020 * ss(knee + .25, knee - .1, V[:, 1]) - .012 * ss(hip - .05, hip + .06, V[:, 1]), sm=14, lip=.02, disp=trd)
    def bt(V, B): return V[:, 1] < ank + .17
    def boff(V, N, B):
        o = N * (.020 + .008 * ss(ank + .1, ank + .16, V[:, 1]))[:, None]; lo = ss(.05, .0, V[:, 1]); o[:, 1] = np.where(V[:, 1] < .03, -.026 - V[:, 1] * .7, o[:, 1]); return o
    F.shell('boot', bt, boff, sm=5, lip=.016, dens=1.0)
    def be(V, B): return (V[:, 1] > waist - .055) & (V[:, 1] < waist + .062) & (arms(B) < .2)
    F.shell('belt', be, .034, sm=20, lip=.018, dens=1.2)
    bx = np.array([[x * .038, waist + .004 + y * .036, z] for z in (.0, .022) for y in (-1, 1) for x in (-1, 1)]); z0 = F.parts[-1].V; z0 = z0[(np.abs(z0[:, 0]) < .03)][:, 2].max(); bx[:, 2] += z0 - .004
    F.add('buckle', bx, [[4, 5, 6], [5, 7, 6], [0, 4, 2], [4, 6, 2], [5, 1, 7], [1, 3, 7], [6, 7, 2], [7, 3, 2], [0, 1, 4], [1, 5, 4]], {'pelvis': .5, 'spine': .5}, dens=4)
    def wr(V, B): return (b(B, 'foreL', 'foreR') + b(B, 'handL', 'handR') > .5) & (np.minimum(np.linalg.norm(V - J['foreL'], axis=1), np.linalg.norm(V - J['foreR'], axis=1)) > .085)
    F.shell('wrap', wr, .010, sm=2, lip=.010, dens=1.1)
    # iron plate on the right shoulder: three overlapping plates
    a0 = J['armR']; d = J['foreR'] - a0; d /= np.linalg.norm(d); up = np.array([0, 1, 0]) - d * d[1]; up /= np.linalg.norm(up); fw = np.cross(up, d)
    for k in range(3):
        P = []
        for i in range(4):
            s_ = -.045 + k * .060 + i * .029; r = .098 - .006 * k + [.0, .006, .004, -.010][i]
            P.append([a0 + d * s_ + (up * np.cos(t_) + fw * np.sin(t_)) * r + np.array([0, .004, 0]) for t_ in np.radians(np.linspace(-98, 98, 11))])
        V, T = grid(P); 
        if np.cross(V[T[0][1]] - V[T[0][0]], V[T[0][2]] - V[T[0][0]]) @ (V[T[0][0]] - a0 - d * ((V[T[0][0]] - a0) @ d)) < 0: T = T[:, ::-1]
        F.add('plate', V, T, {'armR': .25 + .25 * k, 'clavR': .75 - .25 * k}, two=1, dens=1.2)
    # strap across the chest
    # hair: cropped, and a full beard
    E = F.eye['L']; top = F.top; hd = J['head']
    def hr(V, B):
        z = V[:, 2] - hd[2]; y = V[:, 1] - E[1]; line = .062 + .0 * z; front = z > .055; ear = (np.abs(V[:, 0]) > .066) & (y < .012) & (z > -.02)
        return (B[:, BI['head']] > .5) & np.where(front, y > .058, y > -.055 + .10 * ss(-.03, .055, z)) & ~ear
    F.shell('hair', hr, .011, sm=2, src='b', lip=.006, dens=1.0)
    def bd(V, B):
        z = V[:, 2] - E[2]; y = V[:, 1] - E[1]; x = np.abs(V[:, 0]); mouth = (y > -.083) & (y < -.058) & (x < .024)
        return (B[:, BI['head']] > .35) & (y < -.030 - .034 * ss(.055, .012, x)) & (y > -.150) & (z > -.085) & ~mouth & (x < .078)
    F.shell('beard', bd, lambda V, N, B: .010 + .016 * ss(E[1] - .09, E[1] - .125, V[:, 1]) * ss(.05, .0, np.abs(V[:, 0])), sm=2, src='b', lip=.008, dens=1.3)
    # two ends of the sash at the left hip: cloth that swings
    ch = []
    for k, (x, z, l) in enumerate(((.150, .10, .34), (-.05, -.155, .40))):
        n = 5; p0 = np.array([x, waist - .03, z]); out = np.array([.06, 0, .05]) if k == 0 else np.array([0, 0, -.06]); side = np.array([.6, 0, -.8]) * .034 if k == 0 else np.array([.05, 0, .008]); P = []
        for i in range(n): t = i / (n - 1); c = p0 + out * t + np.array([0, -l * t, 0]); P.append([c - side * (1 - .25 * t), c, c + side * (1 - .25 * t)])
        V, T = grid(P); q = F.add('sash', V, T, {'pelvis': 1}, two=1, dens=1.5); t = (waist - .03 - V[:, 1]) / l
        q.B[:] = 0; q.B[:, 21 + k * 2] = np.clip(1.5 - 2 * t, 0, 1); q.B[:, 22 + k * 2] = 1 - q.B[:, 21 + k * 2]; ch.append(('pelvis', k * 2, [p0, p0 + out * .5 + [0, -l * .5, 0], p0 + out + [0, -l, 0]]))
    def paint(F, n, V, N, ao):
        x, y, z = V.T; c = np.zeros((len(V), 3)); g = np.zeros(len(V)); r = np.random.RandomState(3)
        if n == 'skin':
            c[:] = rgb('b87850'); c = lerp(c, rgb('7e4530'), ss(.55, .2, ao) * (y < J['head'][1] - .03)); face = (y > J['head'][1] - .03) & (z > E[2] - .09); c = lerp(c, rgb('b4603e'), .5 * np.exp(-((np.abs(x) - .045) ** 2 + (y - E[1] + .045) ** 2) / .0006) * face)
            ey = np.exp(-(((np.abs(x) - abs(E[0])) / .024) ** 2 + ((y - E[1]) / .013) ** 2)) * (z > E[2] - .03); c = lerp(c, rgb('4a261c'), .45 * ey)
            br = ((np.abs(x) > .008) & (np.abs(x) < .056) & (np.abs(y - E[1] - .021 - .10 * (np.abs(x) - .03) * (np.abs(x) < .045)) < .0085) & (z > E[2] - .03)); c[br] = rgb('1c1210')
            c = lerp(c, rgb('6e3a2c'), .8 * np.exp(-((x / .012) ** 2 + ((y - E[1] + .052) / .006) ** 2)) * (z > E[2])); lip = np.exp(-((x / .026) ** 2 + ((y - E[1] + .071) / .008) ** 2)) * (z > E[2] - .02); c = lerp(c, rgb('a04a40'), .9 * lip)
            sc = (np.abs((x + .036) - (y - E[1]) * .25) < .0035) & (np.abs(y - E[1] + .012) < .045) & (z > E[2] - .03); c[sc] = rgb('e0a88a')
            # old burns on the arms, in long bands
            q = armL(np.zeros((len(V), NB))) if 0 else 0
        elif n == 'eye':
            i = np.argmin([np.abs(x.mean() - F.eye[s][0]) for s in 'LR']); e = F.eye['LR'[i]]; d = np.hypot(x - e[0], y - e[1] - .0005); c[:] = rgb('e2d8cc'); c[y > e[1] + .004] *= .6; c[d < .0068] = rgb('2a1a10'); return c, np.where(d < 9, 0, 0)
        elif n in ('hair', 'beard'): c[:] = rgb('2e1f1a') if n == 'hair' else rgb('6e4a34'); c = lerp(c, rgb('5a3e30') if n == 'hair' else rgb('9a6a48'), .5 * ss(.3, .9, ao)); c = lerp(c, rgb('5a3c2c'), .7 * ss(-.105, -.150, y - E[1]) * (n == 'beard')); 
        elif n in ('jacket', 'skirt'):
            c[:] = rgb('8a2a1c'); c = lerp(c, rgb('5c1812'), ss(.6, .25, ao)); d = np.abs(x + .012 - .10 * (y - waist)) ; fr = z > 0
            seam = fr & (np.abs(x) < .010); c[seam] = rgb('3a0f0c'); ed = fr & (np.abs(np.abs(x) - .034) < .006) & (n == 'jacket'); c[ed] = rgb('c98a4a'); g[ed] = 1
            yk = (np.abs(y - (sh - .085)) < .006); c[yk] = rgb('5a1711'); 
            if n == 'skirt': c[y < waist - .195] = rgb('c98a4a'); g[y < waist - .195] = 1
            st = np.abs((x * .80 + (y - (waist + .22)) * .60)) < .024; c[st & (n == 'jacket')] = rgb('3a2a22'); se = np.abs(np.abs(x * .80 + (y - (waist + .22)) * .60) - .024) < .004; c[se & (n == 'jacket')] = rgb('8a6a48')
        elif n == 'trousers':
            c[:] = rgb('4a4a52'); c = lerp(c, rgb('2a2a33'), ss(.65, .3, ao)); kn = np.exp(-(((y - knee - .01) / .075) ** 2)) * (z > .0); c = lerp(c, rgb('6b6660'), .75 * kn); c[np.abs(np.abs(y - knee - .01) - .082) + (z < 0) < .006] = rgb('23232b')
            c[(np.abs(z + .012) < .005)] = rgb('26262e')
        elif n == 'boot':
            c[:] = rgb('3b2a20'); toe = (z > J['toeL'][2] - .035) & (y < .085); c[toe] = rgb('8b8a88'); c[(y < .012)] = rgb('17120f'); c[(np.abs((y * 60) % 1 - .5) < .18) & (z > .06) & (y > .09)] = rgb('7a6248'); c[y > ank + .148] = rgb('60452f')
        elif n == 'belt': c[:] = rgb('33241b'); c[np.abs(np.abs(y - waist - .003) - .045) < .007] = rgb('7a5c3c'); a = np.arctan2(x, z); c[(np.abs((a * 5) % 1 - .5) < .16) & (np.abs(y - waist - .003) < .016)] = rgb('b9ad98')
        elif n == 'buckle': c[:] = rgb('c9b78c'); c[(np.abs(x) < .018) & (np.abs(y - waist - .004) < .016)] = rgb('4a3826')
        elif n == 'wrap':
            f = np.where(x > 0, np.linalg.norm(V - J['foreL'], axis=1), np.linalg.norm(V - J['foreR'], axis=1)); ha = np.where(x > 0, np.linalg.norm(V - J['handL'], axis=1), np.linalg.norm(V - J['handR'], axis=1)); hand = f > np.linalg.norm(J['handL'] - J['foreL']) + .005
            c[:] = rgb('b89c74'); band = np.abs((f * 38 + np.arctan2(y - J['handL'][1], z) * .22) % 1 - .5) < .14; c[band] = rgb('6e563c'); g[band & ~hand] = 1; c[hand] = rgb('3c2a22'); kn = hand & (ha > .070) & (ha < .100) & (N[:, 1] + N[:, 2] * .2 > .1); c[kn] = rgb('a89a88')
        elif n == 'fist': c[:] = rgb('9a6040'); q = N[:, 1] < -.2; c[q] = rgb('7a4630'); m = np.minimum(np.linalg.norm(V - J['handL'], axis=1), np.linalg.norm(V - J['handR'], axis=1)); c[m < .082] = rgb('b89c74'); c[(m > .082) & (m < .088)] = rgb('5a3420')
        elif n == 'plate': c[:] = rgb('6d7078'); c = lerp(c, rgb('a9adb4'), ss(.6, 1, ao) * .5); 
        elif n == 'sash': c[:] = rgb('c98a4a'); t = (waist - y); c[(t > .24) & (t < .26)] = rgb('5c1812')
        return c, g
    def dens(F, n, V):
        k = np.ones(len(V)); hd_ = V[:, 1] > J['head'][1] - .06
        if n == 'skin': k[hd_ & (V[:, 2] > E[2] - .05)] = 9.0; k[(V[:, 1] < J['foreL'][1])] = .3
        if n in ('beard', 'hair'): k[:] = 2.2
        if n == 'wrap': k[np.minimum(np.linalg.norm(V - J['handL'], axis=1), np.linalg.norm(V - J['handR'], axis=1)) < .14] = 2.0
        return k
    finish(F, 'brack', paint, ntri, tex, ch, dens); return F
