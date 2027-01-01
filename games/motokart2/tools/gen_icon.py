#!/usr/bin/env python3
"""MotoKart 2: the launcher icon, 60 x 60. The game's red kart (assets/kart.obj) seen from in front, on a bend with red and white kerbs. No lettering."""
import os, math
import numpy as np
from PIL import Image
G = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")); N = 60; S = 6; W = N * S
RED = dict(hull=(232, 44, 40), accent=(255, 208, 60), trim=(255, 208, 60), suit=(240, 240, 250), helmet=(255, 208, 60))
def model():
    V = []; F = []; mats = {}; part = m = None; piv = {}
    for l in open(G + "/assets/kart.mtl"):
        t = l.split()
        if t and t[0] == "newmtl": c = t[1]
        elif t and t[0] == "Kd": mats[c] = np.array([float(x) for x in t[1:]]) * 255
    for l in open(G + "/assets/kart.obj"):
        t = l.split()
        if not t: continue
        if t[0] == "v": V.append([float(x) for x in t[1:]])
        elif t[0] == "o": part = t[1]
        elif t[0] == "usemtl": m = t[1]
        elif t[0] == "f": F.append((part, m, [int(x.split("/")[0]) - 1 for x in t[1:]]))
    return np.array(V), F, mats
def ground(d):                                                     # what a ray that goes down meets: colour
    x, z = d; r = math.hypot(x + 5.2, z - 1.0); k = r - 6.35; a = math.atan2(z - 1.0, x + 5.2) * 6.35
    if abs(k) < 1.35: c = (92, 96, 112) if (int(a * 7) + int(k * 9)) % 5 else (98, 102, 119); return c
    if 1.35 <= abs(k) < 1.75: return (246, 246, 250) if int(math.floor(a / .55)) & 1 else (232, 52, 46)
    return (92, 190, 74) if (int(math.floor(x * 1.2)) + int(math.floor(z * 1.2))) & 1 else (84, 180, 68)
def main():
    V, F, mats = model(); eye = np.array([1.08, .68, 1.5]); at = np.array([.0, .285, .0]); f = at - eye; f /= np.linalg.norm(f); r = np.cross(f, [0, 1, 0]); r /= np.linalg.norm(r); u = np.cross(r, f); foc = 3.05; im = np.zeros((W, W, 3)); zb = np.full((W, W), 1e9); L = np.array([.35, .8, .5]); L /= np.linalg.norm(L)
    for y in range(W):
        for x in range(W):
            d = f * foc + r * (2 * (x + .5) / W - 1) + u * (1 - 2 * (y + .5) / W)
            if d[1] > -.10 * np.linalg.norm(d): t = y / W; im[y, x] = np.array((70, 150, 240)) * (1 - t * 2.2) + np.array((190, 226, 255)) * t * 2.2; h = 60 + 5 * math.sin(x * .02) - 0; continue
            k = -eye[1] / d[1]; p = eye + d * k; c = np.array(ground((p[0], p[2])), float); s = max(0, 1 - ((p[0] + .10) / .50) ** 2 - ((p[2] + .02) / .66) ** 2); im[y, x] = c * (1 - .62 * min(1, s * 2.2))
    for part, m, q in F:
        P = V[q]; n = np.cross(P[1] - P[0], P[2] - P[0]); l = np.linalg.norm(n)
        if l < 1e-9: continue
        n /= l; k = .52 + .60 * max(0, n @ L); base = mats[m]; e = (P - eye); Z = e @ f; X = (e @ r / Z * foc + 1) * W / 2; Y = (1 - e @ u / Z * foc) * W / 2
        col = TINT(part, m, base) * k; x0, x1 = max(0, int(X.min())), min(W - 1, int(X.max()) + 1); y0, y1 = max(0, int(Y.min())), min(W - 1, int(Y.max()) + 1); D = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0])
        if abs(D) < 1e-9: continue
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + .5, np.arange(y0, y1 + 1) + .5); b = ((gx - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (gy - Y[0])) / D; c = ((X[1] - X[0]) * (gy - Y[0]) - (gx - X[0]) * (Y[1] - Y[0])) / D; a = 1 - b - c; z = 1 / (a / Z[0] + b / Z[1] + c / Z[2]); sl = (slice(y0, y1 + 1), slice(x0, x1 + 1)); on = (a >= -1e-6) & (b >= -1e-6) & (c >= -1e-6) & (z < zb[sl]); zb[sl][on] = z[on]; im[sl][on] = np.minimum(255, col)
    Image.fromarray(np.clip(im, 0, 255).astype(np.uint8)).resize((N, N), Image.BOX).save(G + "/icon.png")
def TINT(part, m, base):
    t = RED.get(part) or (RED.get(m)); return base if t is None or m in ("dark", "seat", "metal", "tire", "wall", "hub", "glove", "visor") else base / 255 * np.array(t, float) * 1.18
main()
