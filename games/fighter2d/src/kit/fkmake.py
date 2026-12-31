#!/usr/bin/env python3
"""fkmake.py FIGHTERS OUT [--show]    turns fighters written as text, with their drawings, into C tables.

FIGHTERS holds rules.txt and one folder for each fighter: sorrel/sorrel.txt and the PNG files it names.
OUT gets one .h for each fighter and all.h. --show prints the frame data. The words you can write are explained in README.md."""
import sys, os, re, glob, difflib
import numpy as np
import fkfigure
from PIL import Image

class Trouble(Exception): pass
FILE = ['', 0]
def stop(msg): raise Trouble('%s, line %d: %s' % (FILE[0], FILE[1], msg) if FILE[1] else '%s: %s' % (FILE[0], msg))
def warn(msg): print('  note, %s: %s' % (FILE[0], msg))
def near(word, words, what):
    """the word if it is known, else a helpful end"""
    if word in words: return word
    m = difflib.get_close_matches(word, list(words), 1, .5); stop('there is no %s "%s".%s' % (what, word, ' Did you mean "%s"?' % m[0] if m else ' Known: %s.' % ', '.join(sorted(words)[:24])))
def num(w, lo=-32000, hi=32000):
    try: v = float(w)
    except ValueError: stop('"%s" should be a number.' % w)
    if not lo <= v <= hi: stop('%s is out of range (%g to %g).' % (w, lo, hi))
    return v
def whole(w, lo=0, hi=32000):
    v = num(w, lo, hi)
    if v != int(v): stop('"%s" should be a whole number.' % w)
    return int(v)
def px(w): return int(round(num(w, -40, 40) * 256))
def span(w):
    m = re.fullmatch(r'(\d+)-(\d+)', w) or re.fullmatch(r'(\d+)()', w)
    if not m: stop('"%s" should be steps, like 3-9.' % w)
    a = int(m[1]); return a, int(m[2] or a)
def lines(path):
    for i, l in enumerate(open(path, encoding='utf-8'), 1):
        l = re.split(r'(?:^|\s)#(?:\s|$)', l.rstrip('\n'), maxsplit=1)[0]      # "# " starts a remark; #ff8800 is a colour
        if l.strip(): FILE[1] = i; yield l.split()

DIRS = {'TOWARD': 'FK_TOWARD', 'AWAY': 'FK_AWAY', 'DOWN': 'FK_DOWNWARD', 'UP': 'FK_UPWARD'}
BUTTONS = {'A': 'FK_A', 'B': 'FK_B', 'LB': 'FK_LB', 'RB': 'FK_RB'}
KINDS = {'light': 1, 'heavy': 2, 'special': 4, 'super': 8, 'jump': 16, 'dash': 32}
WHAT = {'flinch': 0, 'stagger': 1, 'crumple': 2, 'launch': 3, 'knock': 4, 'pin': 5}
GUARD = {'any': 7, 'high': 5, 'low': 2, 'none': 0, 'ground': 3}
ANIMS = 'idle walk back crouch jump rise fall land dash backdash airdash airback guard guardlow guardair hurt hurtlow stagger crumple fly tumble down getup held intro win lose glide super'.split()
INSTEAD = dict(walk='idle', back='walk', crouch='idle', jump='crouch', rise='idle', fall='rise', land='crouch', dash='walk', backdash='back', airdash='rise', airback='airdash', guard='idle', guardlow='crouch', guardair='guard', hurt='idle', hurtlow='hurt', stagger='hurt', crumple='stagger',
    fly='hurt', tumble='fly', down='tumble', getup='crouch', held='hurt', intro='idle', win='idle', lose='down', glide='fall', super='win')
RULES = dict(gravity=('px', .22), steer=('px', .06), half=('n', 128), apart=('n', 108), air_jumps=('n', 1), air_dashes=('n', 1), air_guard=('n', 1), guard_button=('n', 0), chains=('n', 1), buffer=('n', 8), dash_time=('n', 14), seconds=('n', 99), rounds=('n', 2), floor_damage=('n', 20), combo_weight=('n', 6), combo_blows=('n', 10), combo_lifts=('n', 3), shots=('n', 1), past=('n', 46), smallest=('n', 100))
STRENGTH = {'light': dict(stun=15, guard=11, push=2.2, stop=6, damage=30, up=3.4), 'heavy': dict(stun=21, guard=16, push=3.4, stop=10, damage=70, up=4.2), 'huge': dict(stun=26, guard=20, push=4.6, stop=14, damage=100, up=5.2)}
SOUNDS, EFFECTS = [], []
def index(l, w):
    if w not in l: l.append(w)
    return l.index(w)

def pairs(w, known):
    """stun 14 push 2 ... -> dict"""
    d = {}; i = 0
    while i < len(w): near(w[i], known, 'word'); (stop('"%s" needs a number after it.' % w[i]) if i + 1 >= len(w) else None); d[w[i]] = num(w[i + 1]); i += 2
    return d
def read_rules(path):
    r = {k: v for k, (_, v) in RULES.items()}; FILE[:] = ['rules.txt', 0]
    if os.path.exists(path):
        for w in lines(path):
            if w[0] in STRENGTH: STRENGTH[w[0]].update(pairs(w[1:], STRENGTH['light'])); continue
            near(w[0], RULES, 'rule'); (stop('"%s" needs one number.' % w[0]) if len(w) != 2 else None); r[w[0]] = num(w[1])
    return r

class Hit:
    def __init__(s, box): s.box, s.steps, s.strength, s.damage, s.guard, s.stop, s.hold, s.every, s.on = box, None, None, None, 'any', None, 0, 0, {}; s.line = FILE[1]
def react(w, h):
    """launch 1.2 -5.6 stun 20 wall"""
    r = dict(what='flinch', stun=None, vx=None, vy=None, bounce=0); i = 0
    if w and w[0] in WHAT: r['what'] = w[0]; i = 1
    elif w and w[0].isalpha() and w[0] not in ('stun', 'push', 'wall', 'floor'): near(w[0], WHAT, 'kind of hit')
    if r['what'] in ('launch', 'knock', 'pin'):
        if len(w) < i + 2: stop('"%s" needs two numbers: sideways and up, like  launch 1.2 -5.6' % r['what'])
        far = 90 if r['what'] == 'pin' else 12; r['vx'], r['vy'] = num(w[i], -far, far), num(w[i + 1], -far, far); i += 2      # pin: a place in pixels before the feet of the attacker
        if r['vy'] > 0 and r['what'] == 'launch': warn('line %d: a launch with a number above 0 goes down; up is negative.' % FILE[1])
    while i < len(w):
        if w[i] == 'wall': r['bounce'] |= 1; i += 1
        elif w[i] == 'floor': r['bounce'] |= 2; i += 1
        elif w[i] in ('stun', 'push'):
            if i + 1 >= len(w): stop('"%s" needs a number.' % w[i])
            r['stun' if w[i] == 'stun' else 'vx'] = num(w[i + 1]); i += 2
        else: near(w[i], ('stun', 'push', 'wall', 'floor'), 'word')
    return r

class Fighter:
    def __init__(s, folder):
        s.key = os.path.basename(folder); s.folder = folder; s.path = os.path.join(folder, s.key + '.txt'); FILE[:] = [s.key + '.txt', 0]
        if not os.path.exists(s.path): stop('this file is missing. A folder "%s" needs a file "%s.txt" in it.' % (s.key, s.key))
        s.name, s.health, s.weight, s.walk, s.jump, s.dash, s.body = s.key.title(), 1000, 100, (1.4, 1.1), (5.2, 1.7), (3.6, 4.2), (18, 56, 36); s.glide = 0; s.pics, s.used = {}, []; s.figure = None; s.hurts, s.anims, s.moves, s.shots, s.dress, s.origin, s.where, s.sheet = {}, {}, {}, {}, {}, None, 'pics', {}
        s.read(s.path)
        for a in ANIMS:
            if a not in s.anims:
                if a == 'idle': FILE[1] = 0; stop('the row "anim idle ..." is missing; every other row may be left out.')
                s.anims[a] = s.anims[INSTEAD[a]]
        FILE[1] = 0; s.finish()
    def pic(s, name):
        if name not in s.pics:
            if s.figure: near(name, s.figure.poses, 'pose'); s.pics[name] = len(s.used); s.used.append(name); return s.pics[name]
            if name not in s.sheet and not os.path.exists(os.path.join(s.folder, s.where, name + '.png')): near(name, [os.path.basename(f)[:-4] for f in glob.glob(os.path.join(s.folder, s.where, '*.png'))] + list(s.sheet) or ['(no PNG files in %s)' % s.where], 'drawing')
            s.pics[name] = len(s.used); s.used.append(name)
        return s.pics[name]
    def cels(s, w):
        out = []
        for c in w:
            m = re.fullmatch(r'([\w.-]+)\*(\d+)', c)
            if not m: stop('"%s" should be a drawing and its time, like  kick1*4' % c)
            out.append((s.pic(m[1]), whole(m[2], 1, 255)))
        return out
    def read(s, path):
        cur = hit = None
        for w in lines(path):
            k, a = w[0], w[1:]; need = lambda n: stop('"%s" needs %d numbers.' % (k, n)) if len(a) != n else [num(x) for x in a]
            if k == 'fighter': s.name = ' '.join(a); cur = None
            elif k == 'include': old = list(FILE); FILE[:] = [a[0], 0]; s.read(os.path.join(s.folder, a[0])); FILE[:] = old
            elif k == 'health': s.health = need(1)[0]
            elif k == 'weight': s.weight = need(1)[0]
            elif k == 'walk': s.walk = need(2)
            elif k == 'jump': s.jump = need(2)
            elif k == 'dash': s.dash = need(2)
            elif k == 'body': s.body = need(3)
            elif k == 'glide': s.glide = need(1)[0]
            elif k == 'origin': s.origin = need(2)
            elif k == 'pics': s.where = a[0]
            elif k == 'sheet':      # sheet hero.png 64 64 idle1 idle2 - walk1: fields of a large drawing, row by row; - leaves one out
                if len(a) < 4: stop('write the file, the width and height of a field and the names, like  sheet hero.png 64 64 idle1 idle2 kick1')
                p = os.path.join(s.folder, a[0]); (stop('there is no file "%s".' % a[0]) if not os.path.exists(p) else None); im = np.array(Image.open(p).convert('RGBA')); w_, h_ = whole(a[1], 1, 4096), whole(a[2], 1, 4096); across = im.shape[1] // w_
                if len(a) - 3 > across * (im.shape[0] // h_): stop('"%s" has room for %d fields of %d x %d, but there are %d names.' % (a[0], across * (im.shape[0] // h_), w_, h_, len(a) - 3))
                for i, n in enumerate(a[3:]):
                    if n != '-': s.sheet[n] = im[i // across * h_:(i // across + 1) * h_, i % across * w_:(i % across + 1) * w_]
            elif k == 'figure': old = list(FILE); FILE[:] = [a[0], 0]; s.figure = fkfigure.Figure(os.path.join(s.folder, a[0]), lines, stop, near, num); FILE[:] = old
            elif k == 'dress':
                if len(a) != 2 or not all(re.fullmatch('#[0-9a-fA-F]{6}', c) for c in a): stop('write two colours, like  dress #ff0000 #0000ff')
                s.dress[a[0].lower()] = a[1].lower()
            elif k == 'hurt' and cur is None: s.hurts[a[0]] = [[int(round(num(x, -128, 255))) for x in b.split()] for b in ' '.join(a[1:]).split('/')]
            elif k == 'anim': near(a[0], ANIMS, 'row of drawings'); loop = a[-1] == 'loop'; s.anims[a[0]] = (s.cels(a[1:-1] if loop else a[1:]), loop); cur = None
            elif k in ('move', 'shot'):
                if not a: stop('"%s" needs a name.' % k)
                if a[0] in (s.moves if k == 'move' else s.shots): stop('there are two called "%s".' % a[0])
                cur = dict(key=a[0], title=' '.join(a[1:]).strip('"') or a[0], line=FILE[1], hits=[], cues=[], cancel={}, after=[], isshot=k == 'shot'); hit = None; (s.moves if k == 'move' else s.shots)[a[0]] = cur
            elif cur is None: near(k, 'fighter include health weight walk jump dash glide body origin pics sheet figure dress hurt anim move shot'.split(), 'word')
            elif k == 'input': cur['input'] = a
            elif k == 'frames':
                parts = [p.split() for p in ' '.join(a).split('|')]
                if cur['isshot']: cur['cels'] = s.cels(parts[0])
                else:
                    if len(parts) != 3: stop('frames need three parts with | between them: startup | active | recovery')
                    c = [s.cels(p) for p in parts]; cur['cels'] = sum(c, []); cur['parts'] = [sum(t for _, t in p) for p in c]
                    if min(cur['parts']) < 1: stop('each of the three parts needs at least one drawing.')
            elif k == 'hit':
                if len(a) < 4: stop('hit needs four numbers: left, top, width, height, seen from the feet, facing right')
                hit = Hit([whole(x, -128, 255) for x in a[:4]]); cur['hits'].append(hit)
                if len(a) > 4: near(a[4], ('steps',), 'word'); hit.steps = span(a[5])
            elif k == 'catch':      # catch 4-22 40: a blow that arrives in steps 4 to 22 is caught, and the move goes on at step 40
                if len(a) != 2: stop('catch needs the steps in which it catches, and the step where the answer begins, like  catch 4-22 40')
                cur['catch'] = (*span(a[0]), whole(a[1], 1, 250))
            elif k == 'miss':      # miss 16 100: nothing hit by step 16, so go on at step 100
                if len(a) != 2: stop('miss needs two steps: when to look, and where the move goes on, like  miss 16 100')
                cur['miss'] = (whole(a[0], 1, 250), whole(a[1], 1, 250))
            elif k in ('every', 'damage', 'strength', 'guard', 'stop', 'hold', 'ground', 'crouch', 'air', 'counter'):
                if hit is None: stop('"%s" belongs under a line "hit ...".' % k)
                if k == 'damage': hit.damage = whole(a[0], 0, 999)
                elif k == 'strength': hit.strength = near(a[0], STRENGTH, 'strength')
                elif k == 'guard': hit.guard = near(a[0], GUARD, 'way to guard')
                elif k in ('stop', 'hold', 'every'): setattr(hit, k, whole(a[0], 0, 120))
                else: hit.on[k] = react(a, hit)
            elif k == 'cancel':
                when = None
                for x in a:
                    if x.endswith(':'): when = near(x[:-1], ('hit', 'guard', 'miss'), 'moment'); cur['cancel'][when] = 0
                    elif when is None: stop('write when it can be cancelled:  cancel hit: heavy special   guard: special')
                    else: cur['cancel'][when] |= KINDS[near(x, KINDS, 'kind of move')]
            elif k == 'after': cur['after'] = a; cur['afterline'] = FILE[1]
            elif k == 'kind': cur['kind'] = near(a[0], KINDS, 'kind of move')
            elif k in ('safe', 'armour', 'hover'): cur[k] = span(a[0])
            elif k in ('cost', 'land', 'priority', 'life', 'hits', 'turn', 'tied'): cur['n' + k] = whole(a[0], 0, 300) if a or k != 'tied' else 1
            elif k in ('speed', 'from'): cur[k] = need(2)
            elif k == 'gravity': cur['gravity'] = need(1)[0]
            elif k == 'at':
                t = whole(a[0], 1, 250); near(a[1], ('speed', 'shot', 'sound', 'effect', 'freeze'), 'thing to do')
                if a[1] == 'speed': cur['cues'].append((t, 0, 0, px(a[2]), px(a[3])))
                elif a[1] == 'shot': cur['cues'].append((t, 1, a[2], FILE[1], 0))
                elif a[1] == 'sound': cur['cues'].append((t, 2, index(SOUNDS, a[2]), 0, 0))
                elif a[1] == 'effect': cur['cues'].append((t, 3, index(EFFECTS, a[2]), whole(a[3], -200, 200) if len(a) > 3 else 0, whole(a[4], -200, 200) if len(a) > 4 else 0))
                else: cur['cues'].append((t, 4, whole(a[2], 1, 120), 0, 0))
            else: near(k, 'input frames miss hit every damage strength guard stop hold ground crouch air counter cancel after kind safe armour catch hover cost land priority life hits turn tied speed from gravity at'.split(), 'word')
    def call(s, m):
        FILE[1] = m['line']; w = m.get('input'); r = dict(air=0, dir='FK_ANYWAY', buttons=[], motion=[])
        if not w: stop('move "%s" has no line "input".' % m['key'])
        d = []
        for x in w:
            if x == 'AIR': r['air'] = 1
            elif x in DIRS: d.append(DIRS[x])
            else:
                for b in x.split('+'): near(b, list(BUTTONS) + list(DIRS) + ['AIR'], 'button'); r['buttons'].append(b)
        if not r['buttons']: stop('the input of "%s" needs a button: A, B, RB, LB+A or LB+RB.' % m['key'])
        if 'A' in r['buttons'] and 'B' in r['buttons']: stop('A and B are pressed with the same thumb and cannot be asked for together.')
        if len(d) == 1: r['dir'] = d[0]
        elif len(d) > 3: stop('at most three directions one after another.')
        else: r['motion'] = d
        return r
    def finish(s):
        for m in s.moves.values():
            m['call'] = c = s.call(m); b = c['buttons']; m.setdefault('kind', 'super' if set(b) == {'LB', 'RB'} else 'special' if 'RB' in b or c['motion'] else 'heavy' if 'B' in b else 'light')
            if 'cels' not in m: stop('move "%s" has no line "frames".' % m['key'])
            st, ac, re_ = m['parts']; m['total'] = st + ac + re_
            if m['total'] > 250: stop('move "%s" lasts %d steps; 250 are possible.' % (m['key'], m['total']))
            for h in m['hits']:
                h.strength = h.strength or ('light' if m['kind'] == 'light' else 'heavy'); h.steps = h.steps or (st + 1, st + ac)
                if h.steps[1] > m['total']: FILE[1] = h.line; stop('this hit ends at step %d, the move at step %d.' % (h.steps[1], m['total']))
            if len(m['hits']) > 8: stop('at most 8 hits in one move.')
            for i, a in enumerate(m['after']): FILE[1] = m['afterline']; near(a, s.moves, 'move')
            for q in m['cues']:
                if q[1] == 1: FILE[1] = q[3]; near(q[2], s.shots, 'shot')
        # what is asked for more exactly comes first
        rank = lambda m: (not m['after'], not m['call']['motion'], -len(m['call']['buttons']), m['call']['dir'] == 'FK_ANYWAY')
        s.order = sorted(s.moves.values(), key=rank); s.number = {m['key']: i for i, m in enumerate(s.order)}; s.shotno = {k: i for i, k in enumerate(s.shots)}
        for q in s.shots.values():
            FILE[1] = q['line']
            if 'cels' not in q or len(q['hits']) != 1: stop('shot "%s" needs a line "frames" and one line "hit".' % q['key'])
            q['hits'][0].strength = q['hits'][0].strength or 'light'
        FILE[1] = 0
        seen = {}
        for m in s.order:
            k = (tuple(sorted(m['call']['buttons'])), m['call']['dir'], tuple(m['call']['motion']), m['call']['air'], tuple(m['after']))
            if k in seen: warn('"%s" and "%s" are called in the same way; only the first can be used.' % (seen[k], m['key']))
            seen[k] = m['key']
            for h in m['hits']:
                a = s.gain(m, h)
                if a[1] > 2 and m['kind'] != 'super': warn('"%s" leaves you %d steps ahead even when it is guarded: it can be repeated for ever.' % (m['key'], a[1]))
        s.load()
    def full(s, h):
        """a hit with everything that was left out"""
        g = STRENGTH[h.strength]; on = []
        for k in ('ground', 'crouch', 'air', 'counter'):
            r = h.on.get(k) or (h.on.get('ground') if k != 'air' else None)
            if r is None: r = dict(what='launch' if k == 'air' else 'flinch', stun=None, vx=1.2 if k == 'air' else None, vy=-g['up'] if k == 'air' else None, bounce=0)
            base = g['stun'] * {'stagger': 2, 'crumple': 2.2}.get(r['what'], 1) + (4 if k == 'counter' and k not in h.on else 0)
            on.append((WHAT[r['what']], int(r['stun'] if r['stun'] is not None else base), r['bounce'], int((r['vx'] if r['vx'] is not None else g['push']) * 256), int((r['vy'] or 0) * 256)))
        return dict(steps=h.steps or (1, 255), box=h.box, damage=int(h.damage if h.damage is not None else g['damage']), guard=GUARD[h.guard], strength=list(STRENGTH).index(h.strength), stop=int(0 if h.hold else h.stop if h.stop is not None else g['stop']), gstun=int(g['guard']), hold=h.hold, every=h.every, gpush=int(g['push'] * 256 * 1.1), on=on)
    def gain(s, m, h):      # steps free before the other after a hit, after a guard
        f = s.full(h); left = m['total'] - h.steps[0]; return f['on'][0][1] - left, f['gstun'] - left
    # ---- drawings
    def load(s):
        if s.figure:
            s.colours = s.figure.table()
            for n in s.used:
                if n not in s.hurts: s.hurts[n] = s.figure.boxes(n)
            return
        ims, cnt = [], {}
        for n in s.used:
            a = s.sheet[n] if n in s.sheet else np.array(Image.open(os.path.join(s.folder, s.where, n + '.png')).convert('RGBA')); H, W = a.shape[:2]; ox, oy = s.origin or (W // 2, H); m = a[..., 3] >= 128
            if not m.any(): stop('the drawing "%s" is empty.' % n)
            ys, xs = np.where(m); y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1; c = a[y0:y1, x0:x1, :3].astype(int); v = (c[..., 0] << 16 | c[..., 1] << 8 | c[..., 2]) + 1; v[~m[y0:y1, x0:x1]] = 0
            u, k = np.unique(v, return_counts=True)
            for q, z in zip(u, k): cnt[q] = cnt.get(q, 0) + z
            if v.size > 12288 or max(v.shape) > 255: stop('the drawing "%s" is too large (%d x %d points); at most 12288 points in all.' % (n, v.shape[1], v.shape[0]))
            ims.append((v, int(x0 - ox), int(y0 - oy)))
            if n not in s.hurts: s.hurts[n] = s.guess(m[y0:y1, x0:x1], int(x0 - ox), int(y0 - oy))
        cnt.pop(0, None); cols = sorted(cnt, key=lambda q: -cnt[q])
        if len(cols) > 63: stop('the drawings use %d colours; 63 are possible.' % len(cols))
        no = {q: i + 1 for i, q in enumerate(cols)}; no[0] = 0; s.colours = [q - 1 for q in cols]; s.ims = [(np.vectorize(no.get)(v), x, y) for v, x, y in ims]
    @staticmethod
    def guess(m, ox, oy):
        """hurt boxes from the shape: upper, middle, lower third, each as wide as most of its rows"""
        out = []; H = m.shape[0]
        for i in range(3 if H > 40 else 2):
            n = 3 if H > 40 else 2; a, b = H * i // n, H * (i + 1) // n; r = [np.where(q)[0] for q in m[a:b]]; r = [q for q in r if len(q)]
            if r: l, t = int(np.percentile([q[0] for q in r], 50)), int(np.percentile([q[-1] for q in r], 50)); out.append([l + ox, a + oy, max(t - l + 1, 2), b - a])
        return out
    def second(s):
        out = []
        for c in s.colours: k = '#%06x' % c; out.append(int(s.dress.get(k, k)[1:], 16))
        for k in s.dress:
            if int(k[1:], 16) not in s.colours: warn('dress: the colour %s is in no drawing.' % k)
        return out

# ---- packing: each point is guessed from its neighbours; the answers go into a stream of fine bits (binary arithmetic coding)
ODDS = 1024 + 256 + 64 + 4096
def walk(I, tell):
    h, w = I.shape; P = np.zeros((h + 1, w + 3), int); P[1:, 2:-1] = I; P = P.tolist()
    for y in range(1, h + 1):
        U, R = P[y - 1], P[y]
        for x in range(2, w + 2):
            v, l, u, ul, ur = R[x], R[x - 1], U[x], U[x - 1], U[x + 1]
            tell(l * 16 + (l == u) + 2 * (u == ul) + 4 * (u == ur) + 8 * (R[x - 2] == l), v == l)
            if v == l: continue
            if u != l:
                tell(1024 + u * 4 + (ul == l) + 2 * (ur == u), v == u)
                if v == u: continue
            if ur != l and ur != u:
                tell(1280 + ur, v == ur)
                if v == ur: continue
            n = 1
            for b in range(5, -1, -1): q = v >> b & 1; tell(1344 + l * 64 + n, q); n = n * 2 + q
def pack(ims):
    c = np.zeros((ODDS, 2))
    def count(k, b): c[k][int(b)] += 1
    for I, _, _ in ims: walk(I, count)
    odds = np.clip(np.round(256 * (c[:, 1] + .4) / (c.sum(1) + .8)), 1, 255).astype(int).tolist(); out, at = bytearray(), []
    for I, _, _ in ims:
        at.append(len(out)); z = [0, 0xFFFFFFFF]
        def put(k, b):
            lo, hi = z; mid = lo + (hi - lo >> 8) * odds[k]
            if b: hi = mid
            else: lo = mid + 1
            while not (lo ^ hi) & 0xFF000000: out.append(hi >> 24); lo = lo << 8 & 0xFFFFFFFF; hi = (hi << 8 & 0xFFFFFFFF) | 255
            z[:] = lo, hi
        walk(I, put); lo, hi = z
        for n in (1, 2, 3, 4):      # the fewest bytes that stay inside whatever follows
            sh = 32 - 8 * n; v = (lo + (1 << sh) - 1) >> sh
            if (v << sh) + (1 << sh) - 1 <= hi: out += v.to_bytes(n, 'big'); break
    return bytes(out) + b'\0\0\0\0', at, odds

# ---- C
def c_bytes(name, d): return 'static const uint8_t %s[%d] = {\n%s\n};' % (name, len(d), '\n'.join(','.join(map(str, d[i:i + 64])) + ',' for i in range(0, len(d), 64)))
def c_box(b): return '{%d,%d,%d,%d}' % tuple(b)
def c_hit(f): return '{%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,{%s}}' % (*f['steps'], c_box(f['box']), f['damage'], f['guard'], f['strength'], f['stop'], f['gstun'], f['hold'], f['gpush'], f['every'], ','.join('{%d,%d,%d,%d,%d}' % r for r in f['on']))
def rgb565(c): r, g, b = c >> 16, c >> 8 & 255, c & 255; return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3
def write(s, out):
    k = s.key; bits, at, odds = (b'', range(len(s.used)), []) if s.figure else pack(s.ims); L = ['/* made by fkmake.py from %s.txt: change that file, not this one */' % k]; add = L.append
    if s.figure: add(s.figure.c(k, s.used))
    else: add(c_bytes(k + '_bits', bits)); add(c_bytes(k + '_odds', odds))
    add('static const FkPic %s_pic[] = {' % k)
    for n, (I, x, y), a in zip(s.used, s.ims if not s.figure else [(np.zeros((0, 0)), 0, 0)] * len(s.used), at): h = s.hurts[n]; add('{%d,%d,%d,%d,%d,%d,{%s}},      /* %s */' % (a, I.shape[1], I.shape[0], x, y, len(h), ','.join(c_box(b) for b in h), n))
    add('};'); cel = lambda n, c: add('static const FkCel %s[] = { %s };' % (n, ','.join('{%d,%d}' % q for q in c)))
    for a in ANIMS:
        if not any(s.anims[a] is s.anims[b] for b in ANIMS[:ANIMS.index(a)]): cel('%s_a_%s' % (k, a), s.anims[a][0])
    first = {a: next(b for b in ANIMS if s.anims[b] is s.anims[a]) for a in ANIMS}
    for i, m in enumerate(s.order):
        cel('%s_c%d' % (k, i), m['cels'])
        if m['hits']: add('static const FkHit %s_h%d[] = { %s };' % (k, i, ',\n  '.join(c_hit(s.full(h)) for h in m['hits'])))
        if m['cues']: add('static const FkCue %s_q%d[] = { %s };' % (k, i, ','.join('{%d,%d,%d,%d,%d}' % (q[0], q[1], s.shotno[q[2]] if q[1] == 1 else q[2], 0 if q[1] == 1 else q[3], q[4]) for q in m['cues'])))
    add('static const FkMove %s_move[] = {' % k)
    for i, m in enumerate(s.order):
        c = m['call']; tri = lambda l: '{%s}' % ','.join(str(x) for x in (list(l) + [0, 0, 0])[:3]); sp = lambda n: '{%d,%d}' % m.get(n, (0, 0)); can = m['cancel']
        add('{"%s","%s",%d,%s,%s,%s,%s,%d,%d,%d,%d,%d,%d,%d,%s,%s,%s,%s,%s,{%d,%d,%d},%d,%d,%d,%s_c%d,%s,%s},' % (m['title'], ' '.join(m['input']).title().replace('Lb', 'LB').replace('Rb', 'RB').replace('+a', '+A').replace('+b', '+B'), c['air'], c['dir'], '|'.join(BUTTONS[b] for b in c['buttons']), tri(c['motion']), tri(s.number[a] + 1 for a in m['after']),
            KINDS[m['kind']], m.get('ncost', 0), m.get('nland', 6), m.get('npriority', 0), *m['parts'][:2], m['total'], sp('safe'), sp('armour'), sp('hover'), tri(m.get('catch', ())), sp('miss'), can.get('miss', 0), can.get('hit', 0), can.get('guard', 0), len(m['cels']), len(m['hits']), len(m['cues']), k, i, '%s_h%d' % (k, i) if m['hits'] else 0, '%s_q%d' % (k, i) if m['cues'] else 0))
    add('};')
    for i, q in enumerate(s.shots.values()): cel('%s_sc%d' % (k, i), q['cels'])
    if s.shots:
        add('static const FkShotKind %s_shot[] = {' % k)
        for i, q in enumerate(s.shots.values()): v, f = q.get('speed', (2, 0)), q.get('from', (12, -34)); add('{%s_sc%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s},      /* %s */' % (k, i, len(q['cels']), q.get('nlife', 90), q.get('nhits', 1), q.get('nturn', 0), q.get('ntied', 0), v[0] * 256, v[1] * 256, q.get('gravity', 0) * 256, f[0], f[1], c_hit(s.full(q['hits'][0])), q['key']))
        add('};')
    for i, c in enumerate((s.colours, s.second())): add('static const uint16_t %s_col%d[] = { 0,%s };' % (k, i, ','.join('0x%04x' % rgb565(v) for v in c)))
    p = lambda v: int(round(v * 256)); add('#ifndef %s_ON_STEP\n#define %s_ON_STEP 0\n#endif\n#ifndef %s_ON_HIT\n#define %s_ON_HIT 0\n#endif' % ((k.upper(),) * 4))
    add('static const FkChar fk_%s = { "%s", %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %s_move, %s, {' % (k, s.name, s.health, p(s.walk[0]), p(s.walk[1]), p(s.jump[0]), p(s.jump[1]), p(s.dash[0]), p(s.dash[1]), p(s.glide), s.weight, *s.body, len(s.order), len(s.shots), k, k + '_shot' if s.shots else 0))
    add(','.join('{%s_a_%s,%d,%d}' % (k, first[a], len(s.anims[a][0]), s.anims[a][1]) for a in ANIMS)); add('}, %d, %s_pic, %s, %s, { %s_col0, %s_col1 }, %d, %s, %s_ON_STEP, %s_ON_HIT };' % (len(s.used), k, 0 if s.figure else k + '_bits', 0 if s.figure else k + '_odds', k, k, len(s.colours) + 1, '&%s_figure' % k if s.figure else 0, k.upper(), k.upper()))
    open(os.path.join(out, k + '.h'), 'w').write('\n'.join(L) + '\n')
    if s.figure: print('%-10s %3d poses, %6d bytes with the figure, %2d moves' % (s.name, len(s.used), s.figure.size, len(s.order))); return
    print('%-10s %3d drawings, %6d bytes packed (%d each), %2d colours, %2d moves' % (s.name, len(s.used), len(bits) + ODDS, (len(bits)) / len(s.used), len(s.colours), len(s.order)))
def show(s):
    print('\n%s\n%-24s %-16s start act rec  dmg  hit guard' % (s.name, 'move', 'input'))
    for m in s.order:
        h = m['hits'][0] if m['hits'] else None; g = s.gain(m, h) if h else None; f = s.full(h) if h else None
        print('%-24s %-16s %4d %4d %4d %4s %5s %5s' % (m['title'], ' '.join(m['input']), *m['parts'][:2], m['parts'][2], f['damage'] if f else '', 'down' if f and f['on'][0][0] > 2 else '%+d' % g[0] if g else '', '%+d' % g[1] if g else ''))
def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    if len(a) != 2: sys.exit(__doc__)
    src, out = a; os.makedirs(out, exist_ok=True); rules = read_rules(os.path.join(src, 'rules.txt')); folders = sorted(d for d in glob.glob(os.path.join(src, '*')) if os.path.isdir(d))
    cast = os.path.join(src, 'cast.txt')      # optional: the order on the page for choosing
    if os.path.exists(cast): order = open(cast).read().split(); folders.sort(key=lambda d: order.index(os.path.basename(d)) if os.path.basename(d) in order else 99)
    if not folders: sys.exit('there is no fighter in %s' % src)
    all_ = [Fighter(d) for d in folders]
    for f in all_: FILE[:] = [f.key + '.txt', 0]; write(f, out)
    L = ['/* made by fkmake.py */', '#pragma once'] + ['#include "%s.h"' % f.key for f in all_] + ['const FkChar *const fk_cast[] = { %s };' % ', '.join('&fk_' + f.key for f in all_), 'enum { %s, FK_CAST };' % ', '.join('WHO_' + f.key.upper() for f in all_),
        'const FkRules fk_rules = { %s };' % ', '.join('.%s = %d' % (k, round(rules[k] * 256) if t == 'px' else rules[k]) for k, (t, _) in RULES.items()), 'enum { %s };' % ', '.join(['SOUND_' + x.upper() for x in SOUNDS] + ['SOUNDS']), 'enum { %s };' % ', '.join(['EFFECT_' + x.upper() for x in EFFECTS] + ['EFFECTS'])]
    names = L[-2:] + [L[-4]]; L = [x for x in L if x not in names]      # numbers of fighters, sounds and effects: for code that comes before the tables
    open(os.path.join(out, 'names.h'), 'w').write('/* made by fkmake.py */\n#pragma once\n' + '\n'.join(names) + '\n'); open(os.path.join(out, 'all.h'), 'w').write('\n'.join(L[:1] + ['#include "names.h"'] + L[1:]) + '\n')
    if '--show' in sys.argv: [show(f) for f in all_]
if __name__ == '__main__':
    try: main()
    except Trouble as e: sys.exit('fkmake: %s' % e)
