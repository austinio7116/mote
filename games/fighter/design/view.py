import numpy as np, ctypes, os, subprocess
D = os.path.dirname(os.path.abspath(__file__)); W = os.path.expanduser('~/thumby-color/remaster_work/fighter/tmp/'); os.makedirs(W, exist_ok=True)
if not os.path.exists(W + 'view.so') or os.path.getmtime(W + 'view.so') < os.path.getmtime(D + '/view.c'): subprocess.check_call(['gcc', '-O2', '-shared', '-fPIC', D + '/view.c', '-o', W + 'view.so', '-lm'])
L = ctypes.CDLL(W + 'view.so'); fp = lambda a: a.ctypes.data_as(ctypes.POINTER(ctypes.c_float))
def tris(F): return np.array([[f[0], f[i], f[i + 1]] for f in F for i in range(1, len(f) - 1)], np.int32)
def normals(V, T):
    n = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); N = np.zeros_like(V)
    for k in range(3): np.add.at(N, T[:, k], n)
    return N / (np.linalg.norm(N, axis=1, keepdims=True) + 1e-12)
def view(V, T, C=None, yaw=0, pitch=0, at=(0, .9, 0), scale=300, w=300, h=600, N=None):
    V = np.ascontiguousarray(V, np.float32); T = np.ascontiguousarray(T, np.int32)
    if C is None: C = np.full(V.shape, .75)
    C = np.ascontiguousarray(C, np.float32); N = np.ascontiguousarray(normals(V, T) if N is None else N, np.float32)
    a, p = np.radians(yaw), np.radians(pitch); f = np.array([-np.sin(a) * np.cos(p), -np.sin(p), -np.cos(a) * np.cos(p)]); r = np.cross(f, [0, 1, 0]); r /= np.linalg.norm(r); u = np.cross(r, f)
    cam = np.array([*r, *u, *f, *(np.array(at)), scale], np.float32); o = np.zeros((h, w, 3), np.uint8); z = np.zeros(w * h, np.float32)
    L.view(fp(V), len(V), T.ctypes.data_as(ctypes.c_void_p), len(T), fp(C), fp(N), fp(cam), w, h, o.ctypes.data_as(ctypes.c_void_p), fp(z)); return o
