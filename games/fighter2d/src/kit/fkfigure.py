"""Reads a figure that is drawn live: parts made of curves, and poses. The words are explained in README.md, "figure"."""
import re
KIND = dict(shape=0, tube=1, limb=2, blade=3)
class Figure:
    def __init__(s, path, lines, stop, near, num):
        s.points, s.numbers, s.angles, s.default, s.flags, s.places, s.colour, s.dots, s.widths, s.parts, s.arcs, s.faces, s.inks, s.groups, s.poses = [], [], set(), {}, [], [], {}, [], [], [], [], {}, {}, [], {}; s.scale = 1.; s.facespec = None; s.facegroups = []; s.smear = None; s.tie = {}
        s.stop, s.near, s.num = stop, near, num; face = None; q = lambda v, k, lo=-128, hi=127, what='number': s.byte(v * k, lo, hi, what)
        number = lambda w: s.numbers.index(near(w, s.numbers, 'number')); point = lambda w: s.points.index(near(w, s.points, 'point')); place = lambda w: [p['name'] for p in s.places].index(near(w, [p['name'] for p in s.places], 'place')); colour = lambda w: list(s.colour).index(near(w, s.colour, 'colour')) + 1
        for w in lines(path):
            k, a = w[0], w[1:]
            if face is not None:
                if k != 'row': face = None
                else: s.faces[face].append(a[0]); continue
            if k == 'scale': s.scale = num(a[0], .2, 4)
            elif k == 'points': s.points += a
            elif k in ('angles', 'numbers'):      # name value name value
                for n, v in zip(a[::2], a[1::2]):
                    s.numbers.append(n); s.default[n] = num(v)
                    if k == 'angles': s.angles.add(n)
            elif k == 'flags': s.flags += a
            elif k == 'colour':
                if len(a) != 5: stop('a colour needs a name and four tones: line, shadow, middle, light')
                s.colour[a[0]] = [int(c[1:], 16) for c in a[1:]]
            elif k == 'ink': s.inks[a[0]] = int(a[1][1:], 16)
            elif k == 'place':
                p = dict(name=a[0], inn=0, at=0, turn=255, size=255, a=255, b=255, share=0, x=0, y=0, sx=0, sy=0); i = 1
                while i < len(a):
                    t = near(a[i], ('at', 'in', 'turn', 'size', 'along', 'share', 'sway'), 'word')
                    if t == 'at': p['at'] = point(a[i + 1]); i += 2
                    elif t == 'in': p['inn'] = place(a[i + 1]) + 1; p['x'] = q(num(a[i + 2]) * s.scale, 8); p['y'] = q(num(a[i + 3]) * s.scale, 8); i += 4
                    elif t == 'along': p['a'], p['b'] = point(a[i + 1]), point(a[i + 2]); p['share'] = 10; i += 3
                    elif t == 'share': p['share'] = round(num(a[i + 1], 0, 1) * 10); i += 2
                    elif t == 'sway': p['sx'], p['sy'] = number(a[i + 1]), number(a[i + 2]); i += 3
                    else: p[t] = number(a[i + 1]); i += 2
                s.places.append(p)
            elif k in KIND:      # shape COLOUR GROUP options : dots
                if ':' not in a: stop('write the dots of a part after a colon, like  shape skin face bulge 6 : HEAD:0,-7 HEAD:5,-4')
                c = a.index(':'); o, d = a[2:c], a[c + 1:]; p = dict(kind=KIND[k], colour=colour(a[0]), group=s.group(a[1]), when=0, bulge=5., flat=0, seam=1, cx=0, cy=0, bias=0, corner=0, g0=255, g1=255, at=len(s.dots), n=len(d), wide=len(s.widths), widths=[], name=a[1]); i = 0
                while i < len(o):
                    t = near(o[i], ('bulge', 'flat', 'noline', 'cast', 'bias', 'bend', 'from', 'links', 'thin', 'across', 'corners', 'widths', 'grow', 'when', 'unless'), 'word')
                    if t == 'noline': p['seam'] = 0; i += 1
                    elif t == 'cast': p['cx'], p['cy'] = int(num(o[i + 1])), int(num(o[i + 2]) * 2); i += 3
                    elif t in ('bend', 'from', 'thin'): p[t] = num(o[i + 1], -1, 1); i += 2
                    elif t == 'across': p['bias'] = num(o[i + 1], -5, 5) * .25; i += 2      # a flat line beside the line of the dots, so many of its own half widths away: strands of hair
                    elif t == 'links': p[t] = num(o[i + 1], 1, 60); i += 2
                    elif t == 'corners': p['corner'] = sum(1 << int(x) for x in o[i + 1].split(',')); i += 2
                    elif t == 'widths': p['widths'] = [num(x, 0, 14) for x in o[i + 1].split(',')]; i += 2
                    elif t == 'grow': p['g0'], p['g1'] = number(o[i + 1]), number(o[i + 2]); i += 3
                    elif t in ('when', 'unless'): p['when'] = 1 + 2 * s.flags.index(near(o[i + 1], s.flags, 'flag')) + (t == 'unless'); i += 2
                    else: p[t] = num(o[i + 1]); i += 2
                for x in d:
                    if x[0] == '.': s.dots.append((0, point(x[1:]), 0, 0)); continue
                    m = re.fullmatch(r'(\w+):(-?[\d.]+),(-?[\d.]+)(?:~(-?[\d.]+))?', x)
                    if not m: stop('"%s" is not a dot. Write  PLACE:x,y  or  PLACE:x,y~sway  or  .point' % x)
                    s.dots.append((place(m[1]) + 1, q(float(m[2]) * s.scale, 4), q(float(m[3]) * s.scale, 4), q(float(m[4] or 0), 10)))
                if k == 'limb' and (len(d) != 3 or len(p['widths']) != 5): stop('a limb needs three dots (shoulder, elbow, hand) and five widths.')
                if k == 'blade':      # a feather, a leaf, a sword: root and tip, half its width; bend: to the side; from .66: only its outer part
                    if len(d) != 2 or len(p['widths']) != 1: stop('a blade needs two dots (root and tip) and one width.')
                    p['corner'] = (round(p.get('bend', 0) * 100) + 128) | round(p.get('from', 0) * 100) << 8
                if k == 'tube' and 'links' in p: p['corner'] = round(p['links'] * s.scale * 4) | round(p.get('thin', .5) * 100) << 8      # a chain or a plait: thick and thin by turns
                if k == 'tube' and len(p['widths']) != len(d): stop('a tube needs as many widths as dots.')
                if len(d) > (16 if k == 'shape' else 9): stop('too many dots in one part.')
                s.widths += [q(v * s.scale, 20, 0, 255) for v in p['widths']]; s.parts.append(p)
            elif k == 'arc': s.arcs.append((colour(a[0]), *[q(num(v) * s.scale, 4, 0, 255) for v in a[1:3]], int(num(a[3])), int(num(a[4])), int(num(a[5], 0, 200)) if len(a) > 5 else 0))
            elif k == 'smear':      # smear POINT NUMBER: the point it goes round, and the first of four numbers that follow one another: how much, turn, size, flatness
                s.smear = (number(a[1]), point(a[0]))
                if s.smear[0] + 4 > len(s.numbers) or s.numbers[s.smear[0] + 1] not in s.angles: stop('after the number "%s" three more must follow: an angle (turn), a number (size) and a number (flatness).' % a[1])
            elif k in ('spine', 'hangs'):      # spine hip chest head: each turns round the one before.   hangs chest scarf1 scarf2: they go with the chest
                for i, w2 in enumerate(a[1:]):
                    x, y = point(w2), point(a[i] if k == 'spine' else a[0])
                    if y >= x: stop('"%s" must come after "%s" in the line "points".' % (s.points[x], s.points[y]))
                    s.tie[x] = y + 1 + (128 if k == 'spine' else 0)
            elif k == 'faces': s.facespec = (place(a[0]) + 1, *[q(num(v) * s.scale, 8) for v in a[1:5]]); s.facegroups = a[5:]
            elif k == 'face': face = a[0]; s.faces[face] = []
            elif k == 'pose': s.poses[a[0]] = s.pose(a[1:], point)
            else: near(k, 'scale points angles numbers flags colour ink place shape tube limb blade arc smear spine hangs faces face row pose'.split(), 'word')
        if len(s.colour) + len(s.inks) > 31: stop('%d colours; 31 are possible, the inks of the faces included.' % (len(s.colour) + len(s.inks)))
        if 2 * len(s.points) + len(s.numbers) > 72: stop('too many points and numbers in a pose.')
        if len(s.parts) > 90 or len(s.places) > 16 or len(s.arcs) > 6: stop('at most 90 parts, 16 places and 6 arcs.')
    def byte(s, v, lo, hi, what):
        v = round(v)
        if not lo <= v <= hi: s.stop('this %s is too large for the file (%g of %d).' % (what, v, hi))
        return v
    def group(s, g):
        if g not in s.groups: s.groups.append(g)
        return s.groups.index(g)
    def pose(s, a, point):
        """face, flags, then  point x,y  and  number v"""
        P, N, face, flags = [None] * len(s.points), dict(s.default), 0, 0; i = 0
        while i < len(a):
            if a[i] in s.faces: face = list(s.faces).index(a[i]); i += 1
            elif a[i] in s.flags: flags |= 1 << s.flags.index(a[i]); i += 1
            elif a[i] in s.default: N[a[i]] = s.num(a[i + 1]); i += 2
            else: j = point(a[i]); x, y = a[i + 1].split(','); P[j] = (float(x), float(y)); i += 2
        for n, p in zip(s.points, P):
            if p is None: s.stop('the pose does not say where the point "%s" is.' % n)
        o = []
        for x, y in P: o += [s.byte(x * s.scale * 2, -128, 127, 'point'), s.byte((y * s.scale + 42) * 2, -128, 127, 'point')]
        for n in s.numbers: o.append(s.byte(((N[n] + 180) % 360 - 180) / 1.5 if n in s.angles else N[n] * 16, -128, 127, 'number'))
        return o + [face, flags]
    def table(s): return [0, 0, 0] + [c for m in s.colour.values() for c in m] + [c for m in s.inks.values() for c in [m] * 4]
    def boxes(s, n):
        """hurt boxes when none are written: round the points of the pose, in two halves"""
        d = s.poses[n]; X = [v / 2 for v in d[0:2 * len(s.points):2]]; Y = [v / 2 - 42 for v in d[1:2 * len(s.points):2]]; x0, x1, y0 = min(X), max(X), min(Y) - 6; m = sorted(X)[len(X) // 2]; w = min(x1 - x0, 26); l = int(max(x0, m - w / 2)); h = max(int(-y0), 4); return [[l, int(y0), int(w), h // 2], [l, int(y0) + h // 2, int(w), h - h // 2]]
    def c(s, k, used):
        b = lambda v: '{%s}' % ','.join(str(int(x)) for x in v); o = []; f = s.facespec or (0,) * 5; keys = list(s.inks)
        o.append('static const FkPlace %s_place[] = {%s};' % (k, ','.join(b((p['inn'], p['at'], p['turn'], p['size'], p['a'], p['b'], p['share'], p['x'], p['y'], p['sx'], p['sy'])) for p in s.places))); o.append('static const FkDot %s_dot[] = {%s};' % (k, ','.join(b(d) for d in s.dots))); o.append('static const uint8_t %s_width[] = %s;' % (k, b(s.widths or [0])))
        o.append('static const FkPart %s_part[] = {%s};' % (k, ',\n  '.join(b((p['kind'], p['colour'], p['group'], p['when'], s.byte(p['bulge'] * s.scale * 10, 0, 255, 'bulge'), p['flat'], p['seam'], p['name'] in s.facegroups, p['cx'], p['cy'], round(p['bias'] * 100), p['n'], p['g0'], p['g1'], p['corner'], p['at'], p['wide'])) for p in s.parts)))
        if s.arcs: o.append('static const FkArc %s_arc[] = {%s};' % (k, ','.join(b(a) for a in s.arcs)))
        o.append('static const uint8_t %s_tie[] = %s;' % (k, b(s.tie.get(i, 0) for i in range(len(s.points))))); cells = 0
        for i, r in enumerate(s.faces.values()): w = max(map(len, r)); cells += w * len(r); o.append('static const uint8_t %s_face%d[] = %s;' % (k, i, b(keys.index(c) + 1 if c in keys else 0 for l in r for c in l.ljust(w, '.'))))
        if s.faces: o.append('static const FkFaceArt %s_faces[] = {%s};' % (k, ','.join('{%d,%d,%s_face%d}' % (max(map(len, r)), len(r), k, i) for i, r in enumerate(s.faces.values()))))
        o.append('static const int8_t %s_pose[] = {\n%s};' % (k, '\n'.join(','.join(map(str, s.poses[n])) + ',' for n in used))); row = 2 * len(s.points) + len(s.numbers) + 2
        s.size = len(s.places) * 11 + len(s.dots) * 4 + len(s.widths) + len(s.parts) * 20 + len(s.arcs) * 10 + cells + len(s.faces) * 8 + row * len(used) + 60
        o.append('static const FkFigure %s_figure = { %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %du, %s_place, %s_part, %s_dot, %s_width, %s, %s, %s_pose, %s_tie };' % (k, len(s.points), len(s.numbers), len(s.places), len(s.parts), len(s.arcs), len(s.faces), len(s.colour) + 1, f[0], *(s.smear or (0, 0)), *f[1:], sum(1 << i for i, n in enumerate(s.numbers) if n in s.angles), k, k, k, k, k + '_arc' if s.arcs else 0, k + '_faces' if s.faces else 0, k, k)); return '\n'.join(o)
