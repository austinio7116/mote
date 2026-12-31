"""repack.py OLD_LIBPK.so FILE...   src/place_*.h packed by an older pack.inc: unpacked with the library of that time, packed with the one of today, checked"""
import sys, re, ctypes, numpy as np; from pk import *; PAL = 1920
O = ctypes.CDLL(os.path.abspath(sys.argv[1])); P = lambda a: a.ctypes.data_as(ctypes.c_void_p); a0 = a1 = 0
for f in sys.argv[2:]:
    s = open(f).read(); m = re.search(r'(_data\[)\d+(\] = \{)([0-9,]+)(\})', s); old = np.array([int(x) for x in m[3].split(',') if x], np.uint8); v = [int(x) for x in re.search(r'_glow, ([\d, ]+),', s)[1].split(',')]; skyh, wallp, atlh, atl4 = v[2], v[5], v[6], v[7]
    q = [(128 * skyh, 128, 8, 0), (128 * 12, 128, 8, 0), (128 * 128, 128, 6, 0), (128 * wallp, 128, 8, 0), (256 * atlh, 256, 8, 0)] + [(256 * atl4, 256, 4, 0)] * 2 * (atl4 > 0) + [(PAL, 6, 8, 1)]; Q = np.array(q, np.int32); n = Q[:, 0].sum(); d = np.zeros(n + 8, np.uint8)
    O.pk_dec(P(np.concatenate([old, np.zeros(16, np.uint8)])), P(Q), len(q), P(d)); at = np.cumsum([0] + [x[0] for x in q]); st = [(d[at[i]:at[i + 1]], *q[i][1:]) for i in range(len(q))]
    again = np.zeros(2 * n + 64, np.uint8); k = O.pk_enc(P(d[:n].copy()), P(Q), len(q), P(again)); assert k <= len(old) <= k + 4 and (again[:k] == old[:k]).all(), (f, 'not as it was packed', k, len(old))
    new = pack(st) + bytes(4); a0 += len(old); a1 += len(new); open(f, 'w').write(s[:m.start()] + m[1] + str(len(new)) + m[2] + ','.join(map(str, new)) + m[4] + s[m.end():]); print(os.path.basename(f), len(old), '->', len(new))
print(a0, '->', a1)
