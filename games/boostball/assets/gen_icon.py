#!/usr/bin/env python3
"""The launcher picture, 60 x 60, no lettering: the ball coming at you out of its own flame, in the two teams' colours."""
import os, sys
import numpy as np
from PIL import Image
import gen_logo as G
HERE = os.path.dirname(os.path.abspath(__file__)); S = G.S; p = G.Pic(60, 60); H, W = p.a.shape; yy, xx = np.mgrid[0:H, 0:W] / S
side = np.clip((xx - 30 + (yy - 30) * .35) * 1.5 + .5, 0, 1)[..., None]; c = np.array([24, 70, 220]) * (1 - side) + np.array([255, 120, 20]) * side; ang = np.arctan2(yy - 30, xx - 30); ray = .5 + .5 * np.sin(ang * 14); d = np.hypot(xx - 30, yy - 30)
c = c * (.42 + .26 * ray + .42 * np.clip(1 - d / 40, 0, 1))[..., None]; p.put(np.ones((H, W)), np.clip(c / 255, 0, 1))
rg = np.random.RandomState(6); n = 26; left = np.cos(ang) + .35 * np.sin(ang) < 0      # ragged tongues all round the ball: ice on one side, fire on the other
tip = 25 + 5.5 * np.abs((ang / (2 * np.pi) * n + .10 * (d - 24)) % 1 - .5) * 2 * (.55 + .45 * np.sin(ang * 5 + 1)) + 1.5
for grow, ice, fire in ((3.2, (40, 110, 255), (232, 50, 16)), (1.2, (90, 196, 255), (255, 140, 24)), (-1.2, (226, 250, 255), (255, 232, 120))):
    p.put(np.clip((tip + grow - d) * .8, 0, 1), np.where(left[..., None], np.array(ice), np.array(fire)) / 255.)
G.ball(p, 30, 30, 22.5, (255, 190, 80))
c, a = p.out(); Image.fromarray((c * 255 + .5).astype(np.uint8)).save(os.path.join(HERE, "..", "icon.png"))
