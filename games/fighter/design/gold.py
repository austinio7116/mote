"""The third outfit, the reward for the road: every cloth that changes with the second outfit goes over one row of colours by its brightness; skin, hair and plain cloth stay. Brass gold for all but those who wear yellow or orange already (OWN)."""
import os
SCHEME = {'gold': ((0, (24, 12, 6)), (.35, (112, 62, 14)), (.70, (208, 142, 34)), (.90, (246, 200, 84)), (1, (255, 232, 160))),
          'night': ((0, (8, 5, 20)), (.35, (44, 26, 96)), (.70, (98, 62, 190)), (1, (190, 160, 255))),
          'white': ((0, (34, 32, 52)), (.40, (132, 130, 160)), (.75, (236, 232, 226)), (1, (255, 244, 200)))}
OWN = {'harl': 'night', 'orem': 'night', 'irsa': 'night', 'tormo': 'white', 'vesh': 'white'}      # gold runs into Tormo's skin, and Vesh is a thing of smoke
def gold(fig, pal, alt):
    S = SCHEME[os.environ.get('GOLD') or OWN.get(fig, 'gold')]; out = list(pal)
    for i in range(0, 192, 3):
        if sum(abs(pal[i + k] - alt[i + k]) for k in range(3)) <= 8: continue
        t = max(max(pal[i:i + 3]), max(alt[i:i + 3])) / 255
        for (a, ca), (b, cb) in zip(S, S[1:]):
            if a <= t <= b: out[i:i + 3] = [round(x + (y - x) * (t - a) / (b - a)) for x, y in zip(ca, cb)]; break
    return out
