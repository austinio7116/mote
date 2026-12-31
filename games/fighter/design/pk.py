import ctypes, numpy as np, os, re, lzma, zlib
import subprocess
HERE = os.path.dirname(os.path.abspath(__file__)); SRC = HERE + '/../src/'; FIGS = HERE + '/figs/'; LIB = HERE + '/../build/libpk.so'; os.makedirs(HERE + '/../build', exist_ok=True)
if not os.path.exists(LIB) or os.path.getmtime(LIB) < max(os.path.getmtime(HERE + '/pk.c'), os.path.getmtime(SRC + 'pack.inc')): subprocess.run(['gcc', '-O2', '-shared', '-fPIC', '-w', HERE + '/pk.c', '-o', LIB, '-lm'], check=True)
L = ctypes.CDLL(LIB)
def pack(streams, check=True):
    """streams: (bytes array, width, bits, kind)"""
    b = np.concatenate([np.asarray(s[0], np.uint8).ravel() for s in streams]); q = np.array([[np.size(s[0]), *s[1:]] for s in streams], np.int32); o = np.zeros(len(b) * 2 + 64, np.uint8); P = lambda a: a.ctypes.data_as(ctypes.c_void_p); n = L.pk_enc(P(b), P(q), len(streams), P(o)); o = np.concatenate([o[:n], np.zeros(4, np.uint8)])
    if check: d = np.zeros_like(b); L.pk_dec(P(o), P(q), len(streams), P(d)); assert (d == b).all(), 'not the same'
    return o[:n].tobytes()
def arr(f, name): m = re.search(r'\b%s\[[^=]*= *\{(.*?)\};' % name, open(FIGS + f).read(), re.S); return np.array([int(x) for x in re.findall(r'-?\d+', m[1])])
def z(a, t=np.uint8): b = np.asarray(a).astype(t).tobytes(); return len(lzma.compress(b, format=lzma.FORMAT_RAW, filters=[{'id': lzma.FILTER_LZMA2, 'preset': 9 | lzma.PRESET_EXTREME, 'lc': 3, 'lp': 0, 'pb': 0}]))
