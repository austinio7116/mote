"""The human base: MakeHuman's CC0 body, shaped by its CC0 targets. Metres, Y up, facing +Z, the left side at +X.
Files are read from remaster_work/fighter/mh (see SOURCES.md)."""
import numpy as np, json, os
MH = os.path.expanduser('~/thumby-color/remaster_work/fighter/mh/')

def load_obj():
    V, F, G = [], [], []; g = ''
    for l in open(MH + 'base.obj'):
        if l.startswith('v '): V.append([float(x) for x in l.split()[1:4]])
        elif l.startswith('g '): g = l.split()[1]
        elif l.startswith('f '): F.append([int(t.split('/')[0]) - 1 for t in l.split()[1:]]); G.append(g)
    return np.array(V), F, G

def target(name):
    I, D = [], []
    for l in open(MH + 't/' + name + '.target'):
        if l[0] == '#' or not l.strip(): continue
        p = l.split(); I.append(int(p[0])); D.append([float(x) for x in p[1:4]])
    return np.array(I, int), np.array(D).reshape(-1, 3)

RIG = json.load(open(MH + 'rig.json')); WG = json.load(open(MH + 'w.json'))['weights']

class Human:
    def __init__(s, mix):
        s.V, s.F, s.G = load_obj()
        for n, w in mix.items():
            i, d = target(n)
            if len(i): s.V[i] += w * d
        s.V *= 0.1
        s.V[:, 1] -= s.V[[v for f, g in zip(s.F, s.G) if g == 'body' for v in f], 1].min()
        s.n = len(s.V)
        s.W = {k: (np.array([a for a, _ in v], int), np.array([b for _, b in v])) for k, v in WG.items()}
    def joint(s, j): return s.V[RIG['joints'][j]].mean(0)
    def head(s, b): return s.joint(RIG['bones'][b]['head'])
    def tail(s, b): return s.joint(RIG['bones'][b]['tail'])
    def w(s, b):
        o = np.zeros(s.n)
        if b in s.W: o[s.W[b][0]] = s.W[b][1]
        return o
    def kids(s, b):
        o = [b]
        for k, v in RIG['bones'].items():
            if v['parent'] == b: o += s.kids(k)
        return o
    def turn(s, bone, axis, deg):
        """turns a bone and all below it about its head"""
        p = s.head(bone); a = np.radians(deg); k = axis / np.linalg.norm(axis)
        K = np.array([[0, -k[2], k[1]], [k[2], 0, -k[0]], [-k[1], k[0], 0]]); R = np.eye(3) + np.sin(a) * K + (1 - np.cos(a)) * K @ K
        w = sum(s.w(b) for b in s.kids(bone))
        # the joint cubes of the bones below move wholly
        for b in s.kids(bone):
            for e in ('head', 'tail'):
                if b == bone and e == 'head': continue
                w[RIG['joints'][RIG['bones'][b][e]]] = 1
        w = np.clip(w, 0, 1)[:, None]
        s.V = s.V * (1 - w) + w * ((s.V - p) @ R.T + p)
    def fist(s, side, curl=1.0):
        sg = 1 if side == 'L' else -1; u = lambda a: a / np.linalg.norm(a); H = lambda b: s.head(b + '.' + side)
        across = u(H('finger5-1') - H('finger2-1')); hand = u(H('finger3-1') - H('wrist')); out = u(np.cross(across, hand)) * sg     # out: the way the palm looks
        for f in range(2, 6):
            for seg, d in ((1, 80), (2, 100), (3, 65)):
                b = 'finger%d-%d' % (f, seg)
                if seg == 1:                                             # fingers side by side first
                    fd = u(s.tail(b + '.' + side) - H(b)); k = np.cross(fd, hand); a = np.degrees(np.arcsin(min(1, np.linalg.norm(k))))
                    if a > .1: s.turn(b + '.' + side, k, a * .85)
                    ax = u(np.cross(hand, out))
                s.turn(b + '.' + side, ax, d * curl)
        # the thumb lies across the fingers
        t = 'finger1-%d'; tip = s.tail(t % 3 + '.' + side); goal = (s.tail('finger2-1.' + side) + s.tail('finger3-1.' + side)) / 2 + out * .022
        for it in range(6):
            for seg in (1, 2, 3):
                p = H(t % seg); a = u(s.tail(t % 3 + '.' + side) - p); b = u(goal - p); k = np.cross(a, b); ang = np.degrees(np.arcsin(min(1, np.linalg.norm(k))))
                if ang > .5: s.turn(t % seg + '.' + side, k, ang * .35 * curl)
