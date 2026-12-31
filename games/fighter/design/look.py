"""a picture of the low model as it will be: look.py NAME OUT"""
import sys, numpy as np; from view import *; from PIL import Image
n, out = sys.argv[1:3]; d = np.load(W + 'fig_%s.npz' % n); V, T, N, UV, im = d['V'], d['T'], d['N'], d['UV'], d['img'] / 255.
# many small faces, so that the picture shows
def fine(V, T, N, UV, k=3):
    A = V[T]; U = UV
    for _ in range(k):
        m = lambda X: np.concatenate([np.stack([X[:, 0], (X[:, 0] + X[:, 1]) / 2, (X[:, 0] + X[:, 2]) / 2], 1), np.stack([(X[:, 0] + X[:, 1]) / 2, X[:, 1], (X[:, 1] + X[:, 2]) / 2], 1), np.stack([(X[:, 0] + X[:, 2]) / 2, (X[:, 1] + X[:, 2]) / 2, X[:, 2]], 1), np.stack([(X[:, 0] + X[:, 1]) / 2, (X[:, 1] + X[:, 2]) / 2, (X[:, 0] + X[:, 2]) / 2], 1)])
        A, U, N = m(A), m(U), m(N)
    return A.reshape(-1, 3), np.arange(len(A) * 3).reshape(-1, 3), N.reshape(-1, 3), U.reshape(-1, 2)
A, t, nn, u = fine(V, T, N, UV); s = im.shape[0]; ij = np.clip((u * s).astype(int), 0, s - 1); C = im[ij[:, 1], ij[:, 0]] * 1.25
o = [view(A, t, C, yaw=a, scale=300, w=360, h=620, N=nn) for a in (0, 60, 90, 180, 270)]
e = V[:, 1].max() - .12; o.append(np.concatenate([view(A, t, C, yaw=a, at=(0, e, .05), scale=1000, w=310, h=310, N=nn) for a in (20, 75)]))
fl = V[T].reshape(-1, 3); fnn = np.repeat(np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]), 3, 0); fnn /= np.linalg.norm(fnn, axis=1, keepdims=True) + 1e-9; o.append(view(fl, np.arange(len(fl)).reshape(-1, 3), None, yaw=30, scale=300, w=360, h=620, N=fnn))
o.append(np.array(Image.fromarray(d['img']).resize((620, 620), 0))); Image.fromarray(np.concatenate(o, 1)).save(out)
