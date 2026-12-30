"""Packs the pictures in a finished header: squeeze(path, [(pattern of names, name of the odds, how to find the dots in a line)], keep=...).  The arrays hold plain dots before and packed ones after."""
import re, os, struct, subprocess, numpy as np
D = os.path.dirname(os.path.abspath(__file__))
def run(pics):
    """pics: list of (group, dots in a line, dots) -> odds of each group, packed bytes of each"""
    e = os.path.expanduser('~/thumby-color/remaster_work/wolfmote/size/pack'); os.makedirs(os.path.dirname(e), exist_ok=True); subprocess.check_call(['gcc', '-O2', '-w', D + '/pack.c', '-lm', '-o', e])
    r = subprocess.run([e], input=struct.pack('i', len(pics)) + b''.join(struct.pack('iii', g, s, len(p)) + bytes(p) for g, s, p in pics), stdout=subprocess.PIPE, check=True).stdout; G = max(p[0] for p in pics) + 1; o = [r[i * 514:i * 514 + 514] for i in range(G)]; i = G * 514; b = []
    for _ in pics: n, = struct.unpack_from('i', r, i); b.append(r[i + 4:i + 4 + n]); i += 4 + n
    return o, b
def odds(n, o): t = 256 + (1 << o[1]); return 'static const Od %s={%d,%d,{%s}};' % (n, o[0], o[1], ','.join(map(str, o[2:2 + t])))
def dark_first(s, rules):
    """puts the colours of a palette in order of brightness, colour 0 stays (or not: textures); rules: (palette name, pattern of the pictures, first colour that may move)"""
    for pal, pat, first in rules:
        m = re.search(r'(static const uint32_t %s\[\d+\]=\{)([\d,]+)\}' % pal, s); p = np.array(list(map(int, m[2].split(',')))); l = (p >> 16) * .3 + (p >> 8 & 255) * .59 + (p & 255) * .11; o = np.concatenate([np.arange(first), first + np.argsort(l[first:], kind='stable')]); inv = np.empty(len(p), int); inv[o] = np.arange(len(p)); s = s[:m.start()] + m[1] + ','.join(map(str, p[o])) + '}' + s[m.end():]
        s = re.sub(r'(static const uint8_t (?:%s)\[\d+\]=\{)([\d,]+)\}' % pat, lambda q: q[1] + ','.join(map(str, inv[np.array(list(map(int, q[2].split(','))))])) + '}', s)
    return s
def squeeze(path, groups, stride, dark=()):
    """groups: (pattern of names, name of the odds); stride: name -> dots in a line"""
    s = dark_first(open(path).read(), dark); R = re.compile(r'(static const uint8_t (\w+))\[\d+\]=\{([\d,]+)\}'); P = []; use = {}
    for m in R.finditer(s):
        for g, (pat, n) in enumerate(groups):
            if re.fullmatch(pat, m[2]): use[m[2]] = len(P); P.append((g, stride(m[2]), bytes(map(int, m[3].split(','))))); break
    o, b = run(P); s = R.sub(lambda m: '%s[%d]={%s}' % (m[1], len(b[use[m[2]]]), ','.join(map(str, b[use[m[2]]]))) if m[2] in use else m[0], s)
    s += ''.join(odds(n, o[g]) + '\n' for g, (pat, n) in enumerate(groups)); open(path, 'w').write(s); print(os.path.basename(path), len(P), 'pictures', sum(len(p[2]) for p in P), '->', sum(map(len, b)))
