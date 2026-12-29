"""The launcher icon: a football on grass. Traced at 16 times the size and brought down to 60x60.   icon_ball.py OUT.png [variant]"""
import sys, itertools, numpy as np
from PIL import Image, ImageDraw, ImageFilter
V = int(sys.argv[2]) if len(sys.argv) > 2 else 0
S = 16; N = 60 * S; rng = np.random.default_rng(7)
yy, xx = np.mgrid[0:N, 0:N] / S + .5 / S
nrm = lambda v: v / np.linalg.norm(v, axis=-1, keepdims=True)
lerp = lambda a, b, t: a + (b - a) * t
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
col = lambda h: np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)]) / 255.
SKY = [(col('1d6fd0'), col('a9e2ff')), (col('0a1238'), col('2f63b8')), (col('17602a'), col('5fc04a'))][V]
R = 21.5; CX, CY = 30., 28.5; HOR = 33.
im = lerp(SKY[0], SKY[1], ss(0, HOR, yy)[..., None])
# the ground behind, out of focus, with mown stripes
g = np.clip((yy - HOR) / (60 - HOR), 0, 1); z = 1 / (g + .12); band = ss(-.9, .9, np.sin(z * 1.5 + 1.0))
gr = lerp(col('2f9a35'), col('5cc443'), band[..., None]) * lerp(1.0, .72, g)[..., None]
im = lerp(im, gr, ss(-.6, .6, yy - HOR)[..., None])
if V == 1:      # floodlights
    for x, y in ((7, 8), (53, 8)): d = np.hypot(xx - x, yy - y); im += (np.exp(-(d / 2.2) ** 2) * 1.2 + np.exp(-d / 6) * .55)[..., None] * col('fff6d8')
else: d = np.hypot(xx - 6, yy - 4); im += (np.exp(-d / 16) * .40)[..., None] * col('fff3b0')
# shadow of the ball on the grass
sh = np.exp(-(((xx - CX - 5) / 21) ** 2 + ((yy - CY - R + 1) / 5.5) ** 2) ** 1.3); im *= (1 - .72 * sh)[..., None]
# the ball: 12 black pentagons, 20 white hexagons
p = (1 + 5 ** .5) / 2; ico = nrm(np.array([q for a in (-1, 1) for b in (-p, p) for q in ((0, a, b), (a, b, 0), (b, 0, a))], float))
hexc = nrm(np.array([ico[i] + ico[j] + ico[k] for i, j, k in itertools.combinations(range(12), 3) if min(ico[i] @ ico[j], ico[j] @ ico[k], ico[i] @ ico[k]) > .4]))
def rot(ax, a): c, s = np.cos(a), np.sin(a); return {'x': np.array([[1, 0, 0], [0, c, -s], [0, s, c]]), 'y': np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]]), 'z': np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])}[ax]
q0 = ico[0]; b1 = nrm(np.cross(q0, [0.3, 1, .2])); B0 = np.stack([b1, np.cross(q0, b1), q0]); M = rot('y', -.24) @ rot('x', .30) @ rot('z', .33) @ B0
ico, hexc = ico @ M.T, hexc @ M.T
u, v = (xx - CX) / R, (CY - yy) / R; r2 = u * u + v * v; on = r2 < 1; n = np.stack([u, v, np.sqrt(np.clip(1 - r2, 0, 1))], -1)
h5, h6 = 1.0, 1.0243      # how far the two kinds of panel stand from the middle, so that all edges are equal
d5 = n @ ico.T; d6 = n @ hexc.T
cosm = float(np.max(hexc @ ico[0])); e = nrm(np.array([ico[0], hexc[np.argmax(hexc @ ico[0])]]))
# plane heights of a true truncated icosahedron: pentagon 2.32744, hexagon 2.26728 (edge 1)
A = np.concatenate([d5 / 2.32744, d6 / 2.26728], -1); o = np.sort(A, -1); gap = o[..., -1] - o[..., -2]; pent = A.argmax(-1) < 12
seam = 1 - ss(.004, .017, gap); puff = ss(0, .075, gap)
L = nrm(np.array([-.55, .72, .62])); dif = np.clip(n @ L, 0, 1); wrap = np.clip((n @ L + .35) / 1.35, 0, 1)
H = nrm(L + np.array([0, 0, 1.])); spec = np.clip(n @ H, 0, 1)
base = np.where(pent[..., None], col('15171f'), col('ffffff'))
light = (.40 + .72 * wrap ** 1.15) * (.86 + .14 * puff)
ball = base * light[..., None] * lerp(col('c3cdea'), col('fffdf6'), np.clip(wrap * 1.25, 0, 1)[..., None])
ball += (np.clip(-n[..., 1] - .15, 0, 1) ** 1.3 * .30 * np.where(pent, .35, 1))[..., None] * col('58c83c')      # green light from the grass
rim = (1 - n[..., 2]) ** 3; ball += (rim * np.clip(n[..., 1], 0, 1) * .30)[..., None] * SKY[1]
ball *= (1 - seam * np.where(pent, .3, .62))[..., None]
ball += (spec ** 70 * .75 + spec ** 14 * np.where(pent, .22, .06))[..., None]
ball *= (1 - .38 * ss(.62, 1.0, -n[..., 1]))[..., None]
a = ss(0, 1, (1 - np.sqrt(r2)) * R * 1.6 + .2)[..., None]; im = lerp(im, np.clip(ball, 0, 1.15), a * on[..., None])
pic = Image.fromarray((np.clip(im, 0, 1) * 255).astype('uint8'))
# blades of grass, back to front, the nearest ones over the foot of the ball
d = ImageDraw.Draw(pic)
def blade(x, y, h, w, lean, c0, c1):
    P = [(x + lean * t * t, y - h * t, w * (1 - t) ** .7) for t in np.linspace(0, 1, 9)]
    for (xa, ya, wa), (xb, yb, wb), t in zip(P, P[1:], np.linspace(0, 1, 8)): d.polygon([((xa - wa) * S, ya * S), ((xa + wa) * S, ya * S), ((xb + wb) * S, yb * S), ((xb - wb) * S, yb * S)], fill=tuple(int(255 * k) for k in np.clip(lerp(c0, c1, t), 0, 1)))
for row in range(7):
    t = row / 6; y = lerp(49.5, 63, t); step = lerp(1.5, 3.0, t); x = -2 + rng.random() * step
    while x < 62:
        h = lerp(5.5, 11.5, t) * (.65 + .6 * rng.random()); under = np.exp(-(((x - CX - 4) / 17) ** 2 + ((y - 50) / 6.5) ** 2)); lit = (.80 + .40 * rng.random()) * (1 - .58 * under)
        side = abs(x - CX) / R; hh = h * (1.0 if side > .8 or t > .5 else .75)
        blade(x, y, hh, lerp(.60, 1.15, t), (rng.random() - .42) * h * .75, col('14551f') * lit, lerp(col('58c23a'), col('b8ee5a'), rng.random() * .75) * lit); x += step * (.7 + .6 * rng.random())
out = pic.resize((60, 60), Image.LANCZOS).filter(ImageFilter.UnsharpMask(.6, 28, 0)); out.save(sys.argv[1])
