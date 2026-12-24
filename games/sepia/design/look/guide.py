#!/usr/bin/env python3
"""guide.py work-folder recordings: cuts the pictures of the player's guide and the gallery out of recorded levels and the drawn art, into docs/img/gallery/sepia-*.png.
recordings holds one folder of frames for each of the names in SHOT (mote_host with SEPIA_LEVEL, SEPIA_SHOW and MOTE_REC at 30 frames a second)."""
import os, sys, pickle, numpy as np
from PIL import Image
W, R = sys.argv[1:3]; H = os.path.dirname(os.path.abspath(__file__)); G = H + '/../../../../docs/img/gallery/sepia-'
SHOT = {'1': ('l5', 108), '2': ('l25', 108), '3': ('l12', 62), '4': ('l30', 247), '5': ('l36', 62), '6': ('l55', 111), 'seen': ('seen', 164), 'flash': ('l16', 15), 'home': ('l1', 300), 'map': ('map', 112), 'ahead': ('ahead', 140),
        'two-1': ('l31', 174), 'two-2': ('l36', 75), 'two-3': ('l55', 58), 'two-4': ('l56', 247)}
for n, (d, f) in SHOT.items(): Image.open(f'{R}/{d}/{f:05d}.ppm').convert('RGB').save(G + n + '.png', optimize=True)
C = pickle.load(open(W + '/creat.pkl', 'rb')); T = pickle.load(open(W + '/things.pkl', 'rb'))[0]; EE = pickle.load(open(W + '/opts.pkl', 'rb'))[1]['A']; D = pickle.load(open(W + '/scene.pkl', 'rb'))
D['coral'] = pickle.load(open(W + '/floors.pkl', 'rb'))['mix7']; D['slate'] = pickle.load(open(W + '/rocks.pkl', 'rb'))['crags2']
def crit(a, n):
    a = np.array(a)[..., :4].astype(np.uint8); a[..., 3] = (a[..., 3] > 0) * 255; ys, xs = np.where(a[..., 3] > 0); a = a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]; h, w = a.shape[:2]; s = max(h, w) + 2; o = np.zeros((s, s, 4), np.uint8); o[(s - h) // 2:(s - h) // 2 + h, (s - w) // 2:(s - w) // 2 + w] = a; Image.fromarray(o).resize((s * 3, s * 3), 0).save(G + n + '.png')
crit(EE[0][0], 'eel')
for k in ('pike', 'parrot', 'lantern', 'mimic'): crit(C[k][0][0][0], k)
crit(T['sac'][0], 'sac'); crit(T['mirror'][0], 'mirror'); crit(T['bud'][8], 'bud'); crit(T['bud'][16], 'bloom')
for k in ('sand', 'weed', 'coral', 'slate', 'pale'): Image.fromarray(D[k][:56, :56].clip(0, 255).astype(np.uint8)).save(G + k + '.png')
Image.open(H + '/../../icon.png').convert('RGB').resize((120, 120), 0).save(G + 'icon.png')
