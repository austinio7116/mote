"""Writing down poses in plain numbers: centimetres and degrees, only what changes from the pose before."""
import numpy as np
CH = {'px': (0, 1), 'py': (1, 1), 'pz': (2, 1), 'yaw': (3, 4), 'lean': (4, 3), 'tilt': (5, 3), 'cyaw': (6, 2), 'clean': (7, 2), 'ctilt': (8, 2), 'hyaw': (9, 2), 'hlean': (10, 2), 'htilt': (11, 2)}
ARM = {'L': 12, 'R': 17}; LEG = {'l': 22, 'r': 28}
def put(c, name, v):
    """L=(x,y,z[,elbow[,twist]]) R=... hands from the shoulder; l=(x,y,z[,yaw[,pitch[,knee]]]) r=... feet over the ground"""
    if name in CH: i, s = CH[name]; c[i] = v / s
    elif name in ARM:
        for k, x in enumerate(v):
            if x is not None: c[ARM[name] + k] = x / (1, 1, 1, 3, 3)[k]
    elif name in LEG:
        for k, x in enumerate(v):
            if x is not None: c[LEG[name] + k] = x / (1.5, 1.5, 1.5, 3, 3, 3)[k]
    else: raise KeyError(name)
STAND = 99.05
def turned(c):
    """hands and feet as seen from the turned hips, so that they go round with them between two keys"""
    w = list(c); a = -np.radians(c[3] * 4)
    for i in (12, 17, 22, 28): w[i], w[i + 2] = c[i] * np.cos(a) + c[i + 2] * np.sin(a), -c[i] * np.sin(a) + c[i + 2] * np.cos(a)
    for i in (25, 31): w[i] = c[i] - c[3] * 4 / 3
    return w
def rolled(c):
    """the same for a somersault: seen from the hips as they lie"""
    y, p, r = np.radians([c[3] * 4, c[4] * 3, c[5] * 3]); Y = np.array([[np.cos(y), 0, np.sin(y)], [0, 1, 0], [-np.sin(y), 0, np.cos(y)]]); X = np.array([[1, 0, 0], [0, np.cos(p), -np.sin(p)], [0, np.sin(p), np.cos(p)]]); Z = np.array([[np.cos(r), -np.sin(r), 0], [np.sin(r), np.cos(r), 0], [0, 0, 1]]); R = (X @ Y @ Z).T; w = list(c)
    for i in (12, 17): w[i:i + 3] = R @ np.array(c[i:i + 3])
    for i in (22, 28): w[i:i + 3] = (R @ (np.array(c[i:i + 3]) * 1.5 - np.array([c[0], c[1] + STAND, c[2]])) + [0, STAND, 0]) / 1.5
    return w
import re, os
_h = open(os.path.dirname(os.path.abspath(__file__)) + '/figs/fig_ilve.h').read(); JT = np.array([float(x) for x in re.findall(r'-?\d+\.\d+', re.search(r'ilve_j\[29\]\[3\] = \{(.*?)\};', _h, re.S)[1])]).reshape(-1, 3) * 100      # the joints of the reference body, cm
PELVIS, SPINE, CHEST, NECK, HEAD, CLAVL, ARML, _, HANDL, CLAVR, ARMR, _, HANDR, THIGHL, SHINL, FOOTL, TOEL, THIGHR, SHINR, FOOTR, TOER = range(21)
def rot(y, p, r):
    y, p, r = np.radians([y, p, r]); return np.array([[np.cos(y), 0, np.sin(y)], [0, 1, 0], [-np.sin(y), 0, np.cos(y)]]) @ np.array([[1, 0, 0], [0, np.cos(p), -np.sin(p)], [0, np.sin(p), np.cos(p)]]) @ np.array([[np.cos(r), -np.sin(r), 0], [np.sin(r), np.cos(r), 0], [0, 0, 1]])
LEGLEN = np.linalg.norm(JT[SHINL] - JT[THIGHL]) + np.linalg.norm(JT[FOOTL] - JT[SHINL]); ANK = JT[FOOTL][1]; BALL = np.hypot(*(JT[TOEL] - JT[FOOTL])[[0, 2]]); LEGS = ((22, THIGHL), (28, THIGHR))
def body(c):
    """hips, both hip joints, both ankles, middle of mass (cm)"""
    pel = np.array([c[0], c[1] + JT[PELVIS][1], c[2]], float); Rp = rot(c[3] * 4, c[4] * 3, c[5] * 3); Rc = Rp @ rot(c[6] * 2, c[7] * 2, c[8] * 2); at = lambda R, a, i, j: a + R @ (JT[j] - JT[i])
    sp = at(Rp, pel, PELVIS, SPINE); ch = at(Rp, sp, SPINE, CHEST); nk = at(Rc, ch, CHEST, NECK); hip = [at(Rp, pel, PELVIS, k) for _, k in LEGS]; foot = [np.array(c[i:i + 3]) * 1.5 + [0, ANK, 0] for i, _ in LEGS]; sh = [at(Rc, ch, CHEST, k) for k in (ARML, ARMR)]; hand = [sh[k] + np.array(c[12 + 5 * k:15 + 5 * k]) for k in (0, 1)]
    for k in (0, 1):
        d = foot[k] - hip[k]; l = np.linalg.norm(d)
        if l > LEGLEN: foot[k] = hip[k] + d / l * LEGLEN
    com = .08 * (nk + [0, 14, 0]) + .27 * (pel + ch) / 2 + .22 * (ch + nk) / 2 + .055 * sum(sh[k] + (hand[k] - sh[k]) * .45 for k in (0, 1)) + sum(.10 * (hip[k] + (foot[k] - hip[k]) * .22) + .06 * (hip[k] + (foot[k] - hip[k]) * .72) for k in (0, 1)); return pel, hip, foot, com
def stands(c): return [c[i + 1] * 1.5 <= 3 for i, _ in LEGS]
def straight(c, k): pel, hip, foot, com = body(c); return np.linalg.norm(np.array(c[LEGS[k][0]:LEGS[k][0] + 3]) * 1.5 + [0, ANK, 0] - hip[k]) / LEGLEN
def stretch(c, k, to=.975):
    i = LEGS[k][0]; hip = body(c)[1][k]; f = np.array(c[i:i + 3]) * 1.5 + [0, ANK, 0]; d = f - hip; l = np.linalg.norm(d); f = hip + d / l * LEGLEN * to; c[i:i + 3] = list((f - [0, ANK, 0]) / 1.5)
def balance(c, most=24):
    """moves the hips until the middle of mass is over the one foot that carries it"""
    st = stands(c)
    if sum(st) != 1: return
    k = st.index(True); i = LEGS[k][0]; x0, z0 = c[0], c[2]
    for _ in range(6):
        an = np.array([c[i], c[i + 2]]) * 1.5; a = np.radians(c[i + 3] * 3); u = np.array([np.sin(a), np.cos(a)]) * BALL; m = body(c)[3][[0, 2]]; q = np.clip((m - an) @ u / (u @ u), .15, .9); e = an + q * u - m; l = np.linalg.norm(e)
        if l < 3: break
        e *= (l - 3) / l; c[0] = np.clip(c[0] + e[0], x0 - most, x0 + most); c[2] = np.clip(c[2] + e[1], z0 - most, z0 + most)
class Clips:
    def __init__(s): s.raw, s.keys, s.clips, s.names, s.info = [], [], [], [], {}
    def clip(s, name, base, *keys, loop=0, tumble=0, lead=0):
        """keys: (time, how, {changes}) how: '' flows, '.' stops, '!' hits; with l / r: that foot stands"""
        c = list(base); out = []
        for t, how, ch in keys:
            c = list(c)
            for k, v in ch.items():
                if k == 'base': c = list(v)
            for k, v in ch.items():
                if k not in ('base', 'Lb', 'Rb'): put(c, k, v)
            for k, v in ch.items():      # hands told as the body itself sees them (x to its left, z ahead of the chest)
                if k in ('Lb', 'Rb'): a = np.radians(c[3] * 4); put(c, k[0], (v[0] * np.cos(a) + v[2] * np.sin(a), v[1], -v[0] * np.sin(a) + v[2] * np.cos(a)) + tuple(v[3:]))
            out.append((t, how, list(c)))
        s.raw.append((out, loop, tumble, lead)); s.names.append(name); return len(s.raw) - 1
    def settle(s, n, limb, reach, hops):
        """weight: a kicking leg is stretched at the hit, the hips go over the standing foot, and the whole body steps in as far as the blow has to reach (mm)"""
        K = s.raw[n][0]; hit = next((i for i, k in enumerate(K) if '!' in k[1]), None)
        if hit is None: return
        c = K[hit][2]; leg = {'l': 0, 'r': 1}.get(limb); kick = leg is not None and c[LEGS[leg][0] + 1] * 1.5 > 4 and straight(c, leg) > .52 and not stands(c)[leg]
        for i, (t, how, q) in enumerate(K):
            if 0 < i < len(K) - 1 and not hops: balance(q)
        if kick:
            stretch(c, leg)
            if hit + 1 < len(K) - 1 and '.' in K[hit + 1][1]: stretch(K[hit + 1][2], leg, .95)
        if limb in ('l', 'r') and not kick or limb == 'body' or limb == 'both': return
        pel, hip, foot, _ = body(c)
        if kick: ahead = foot[leg][2]; want = reach / 10 - 28
        else:
            h = 12 if limb == 'L' else 17; R = rot(c[3] * 4, c[4] * 3, c[5] * 3); Rc = R @ rot(c[6] * 2, c[7] * 2, c[8] * 2); sh = pel + R @ (JT[CHEST] - JT[PELVIS]) + Rc @ (JT[ARML if limb == 'L' else ARMR] - JT[CHEST]); d = np.array(c[h:h + 3]); l = np.linalg.norm(d); arm = 56.; d = d * min(1, arm / l); ahead = (sh + d)[2]; want = reach / 10 - 20
        go = np.clip(want - ahead, 0, 30)
        if go < 3: return
        end = K[-1][0]; th = K[hit][0]
        for i, (t, how, q) in enumerate(K):
            if i in (0, len(K) - 1): continue
            g = go * (min(1, t / th * 1.25) if t <= th else max(0, 1 - max(0, t - K[min(hit + 1, len(K) - 1)][0]) / (end - th) * 1.3)); q[2] += g; q[24] += g / 1.5; q[30] += g / 1.5
    def bake(s):
        s.keys, s.clips = [], []
        for name, (K, loop, tumble, lead) in zip(s.names, s.raw):
            first = len(s.keys)
            for t, how, c in K:
                w = turned(c) if tumble == 2 else rolled(c) if tumble == 3 else c; q = [max(-128, min(127, int(round(x)))) for x in w]
                if any(abs(x) > 128.5 for x in w): print('too far:', name, t, [(i, round(x)) for i, x in enumerate(w) if abs(x) > 128])
                s.keys.append((t, (1 if '.' in how else 2 if '!' in how else 0) | (4 if 'l' in how else 0) | (8 if 'r' in how else 0), q))
            s.clips.append((first, len(K), K[-1][0], loop, 1 if tumble == 3 else tumble, lead))
def base(**k):
    c = [0] * 34
    for n, v in k.items(): put(c, n, v)
    return c
