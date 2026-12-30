#!/usr/bin/env python3
"""Islefall's sounds: cuts them out of recordings and writes src/clips.h (IMA ADPCM, 4 bits a sample).
Every recording is Creative Commons 0, https://freesound.org/s/NUMBER/ ; SOURCES.md names the authors. The recordings themselves are not kept here.
usage: sounds.py FOLDER-OF-RECORDINGS [FOLDER-FOR-WAVS]"""
import os, sys, wave, numpy as np
from scipy import signal as sg
HERE = os.path.dirname(os.path.abspath(__file__)); SR = 44100; SRC = sys.argv[1] if len(sys.argv) > 1 else '.'
def load(i): w = wave.open(os.path.join(SRC, '%d.wav' % i)); return np.frombuffer(w.readframes(w.getnframes()), '<i2') / 32768.
def flt(x, f, kind, o=4): return sg.sosfilt(sg.butter(o, f, kind, fs=SR, output='sos'), x)
def aw(x, win=.2):
    """loudness as the ear weighs it, of the loudest 200 ms"""
    m = max(len(x), SR // 2); F = np.fft.rfft(np.pad(x, (0, m - len(x)))); f2 = (np.fft.rfftfreq(m, 1 / SR) + 1e-3) ** 2; A = 1.26 * (12194 ** 2 * f2 * f2) / ((f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194 ** 2))
    y = np.fft.irfft(F * A, m); n = int(SR * win); return 10 * np.log10(np.convolve(y * y, np.ones(n) / n, 'valid').max() + 1e-12)
def cut(i, at, d, db, top=8000, semi=0, fade=.5, body=.55, soft=0, wall=0, lo=60, on=.18):
    """one sound: exact start, no rumble, a tail that falls to nothing, what is too low for a small speaker heard through its overtones, then set to its loudness.
    soft: seconds it takes to come in (steady sounds, cut to overlap); wall: how many dB under the peak the noise between is turned down"""
    x = load(i); k = 2 ** (semi / 12); a = int(at * SR)
    if not soft:
        s0 = max(0, a - 1800); e = np.abs(x[s0:a + 15400]); a = max(0, s0 + int(np.nonzero(e > on * e.max())[0][0]) - 90)
    x = x[a:a + int(d * k * SR) + 1].copy(); x = np.pad(x, (0, max(0, int(d * k * SR) + 1 - len(x)))); x -= x.mean()
    if semi: x = np.interp(np.arange(0, len(x) - 1, k), np.arange(len(x)), x)
    n = len(x); s = int(soft * SR) or 60; x[:s] *= np.sin(np.linspace(0, np.pi / 2, s)); m = int(soft * SR) or int(n * fade); x[-m:] *= np.cos(np.linspace(0, np.pi / 2, m)) ** (1 if soft else 2)
    x = flt(np.pad(x, (0, 400)), min(top, 10500), 'low'); low = flt(x, 170, 'low', 2); x = flt(x, lo, 'high', 2)
    if body and not soft: p = np.abs(low).max() + 1e-9; x = x + body * flt(np.tanh(low / p * 4) * p, [170, 620], 'band', 2)
    if lo > 100: x = flt(x, lo, 'high', 6)      # what a small speaker cannot give is not allowed to use up the loudness
    if wall:
        e = np.sqrt(sg.sosfiltfilt(sg.butter(2, 25, 'low', fs=SR, output='sos'), x * x).clip(1e-12)); g = (e / e.max() / 10 ** (-wall / 20)).clip(0, 1) ** 1.5; x = x * g
    x[-200:] *= np.linspace(1, 0, 200); x = x * 10 ** ((db - aw(x)) / 20); pk = np.abs(x).max()
    if pk > .95: q = min(pk / .95 * 1.1, 4.5); x = np.tanh(x / pk * q) * .95 / np.tanh(q)      # the top of a shot is rounded, not cut off
    return x
import ctypes, subprocess, tempfile
_so = os.path.join(tempfile.mkdtemp(), 'adpcm.so'); subprocess.run(['gcc', '-O2', '-shared', '-fPIC', os.path.join(HERE, 'adpcm.c'), '-o', _so], check=True); _E = ctypes.CDLL(_so).encode; _E.restype = ctypes.c_double
def adpcm(x, ix):
    x = np.pad(x, (0, len(x) & 1)).astype('f8'); out = np.zeros(len(x) // 2, 'u1'); y = np.zeros(len(x)); _E(x.ctypes.data_as(ctypes.c_void_p), len(x), int(ix), out.ctypes.data_as(ctypes.c_void_p), y.ctypes.data_as(ctypes.c_void_p)); return out, y
def G(*a, **k): return a, k      # L: the letter on the listening page, when it is not the place in the row
# id, when it is heard, the sound of before, loudness, samples a second, then the recordings: the first is in the game, the others stand beside it on the listening page.
# a recording: number, [where each take starts], seconds, and what else cut() is told
T = [
 ('YOUR WEAPONS',),
 ('PISTOL', 'Pistol shot', 'pistol', -17, 16000, [G(828786, [0], .55, fade=.8), G(377786, [10.1], .9), G(244138, [.17], .3), G(385812, [.02], .9)]),
 ('REVOLVER', 'Revolver shot', 'sniper', -15.5, 16000, [G(683175, [.05], .85), G(683186, [.03], .85), G(855652, [1.63], .8), G(645316, [0], .32)]),
 ('SMG', 'Submachine gun, one shot of many', 'smg', -19, 16000, [G(257876, [2.22, 2.54, 3.07], .26), G(515322, [0], .3, semi=3), G(855654, [0], .3, semi=2), G(163457, [0], .3, semi=3)]),
 ('RIFLE', 'Rifle, one shot of many', 'rifle', -17, 16000, [G(855841, [0, (855842, 0)], .43), G(855655, [0], .6), G(427596, [.07], .6), G(163457, [0], .5)]),
 ('BURST', 'Burst rifle, one of its three shots', 'rifle', -17.5, 16000, [G(515322, [0], .5), G(427598, [.03], .5), G(704511, [3.51], .5), G(432366, [.06], .5)]),
 ('LMG', 'Light machine gun, one shot of many', 'smg', -18, 16000, [G(865994, [0], .42, lo=250), G(668071, [.01], .36), G(183656, [3.8], .45), G(239138, [1.14], .4)]),
 ('SHOTGUN', 'Shotgun', 'shotgun', -14.5, 16000, [G(882375, [0], .95), G(569309, [.12], 1.0), G(773873, [0], .8), G(865991, [0], .6)]),
 ('SNIPER', 'Sniper rifle', 'sniper', -14, 16000, [G(514228, [.02], 1.1), G(431826, [.09], 1.4), G(686074, [.02], .75), G(876004, [.04], 1.2)]),
 ('LAUNCH', 'Grenade launcher', 'missile', -16, 16000, [G(162402, [0], .48), G(163458, [0], .4), G(834235, [1.16], .6), G(187542, [0], .9, top=4000)]),
 ('BOW', 'Crossbow', 'bow', -21, 16000, [G(384919, [.01], .35), G(163453, [.01], .19), G(394179, [.1], .18), G(249810, [1.41], .4)]),
 ('WEAPONS FAR AWAY',),
 ('FAR', 'A small weapon far away', 'pistol', -26, 11025, [G(385812, [.02, (876004, .04)], .6, top=2600, lo=240), G(438572, [11.1], 1.2, top=2600), G(876004, [.04], 1.0, top=2600)]),
 ('FARBIG', 'A shotgun or sniper rifle far away', 'sniper', -24, 5512, [G(541164, [.03], 1.4, top=2400, lo=230), G(438572, [17.62], 1.8, top=3000), G(876002, [.1], 1.8, top=3000)]),
 ('RELOADING',),
 ('MAGOUT', 'Magazine out', 'click', -25, 16000, [G(674742, [.19], .33), G(871580, [.01], .3), G(674569, [0], .4), G(725397, [2.42], .4)]),
 ('MAGIN', 'Magazine in', None, -24, 16000, [G(674742, [.84], .27), G(812532, [.82], .4), G(674748, [4.89], .36), G(725397, [2.0], .4)]),
 ('BOLT', 'Slide or bolt, ready to fire', None, -24, 16000, [G(674742, [1.1], .3), G(674569, [1.01], .4), G(677160, [2.97], .4), G(267895, [1.5], .4)]),
 ('SNBOLT', 'Bolt of the sniper rifle after a shot', None, -26, 11025, [G(802673, [.1], 1.4), G(267895, [1.04], 1.4), G(706404, [0], 1.05)]),
 ('PUMP', 'Pump of the shotgun after a shot', None, -23, 16000, [G(387190, [1.41], .52), G(755495, [2.31], .5), G(449614, [0], .46), G(99217, [.12], .8)]),
 ('SHELL', 'A shell pushed in (shotgun, launcher, revolver)', None, -26, 16000, [G(882671, [.98, 1.55], .2, on=.4), G(881371, [3.27], .25), G(693125, [.91], .28)]),
 ('CYL', 'Cylinder of the revolver', None, -26, 11025, [G(240698, [1.64], .4), G(693125, [0], .55), G(881371, [1.09], .4)]),
 ('DRY', 'Out of ammunition', 'click', -28, 22050, [G(674568, [0], .11), G(725402, [0], .22), G(842748, [0], .08)]),
 ('HITS',),
 ('BODY', 'Your shot hits somebody', 'hit', -23, 11025, [G(396345, [16.79, 8.68, 5.75], .2, wall=36), G(520943, [2.53, 5.6, 13.41], .2, wall=36), G(675928, [4.46, 8.05, 6.51], .25, wall=36)]),
 ('HEAD', 'Your shot hits a head', 'hit', -21, 16000, [G(517744, [.46], .24, lo=260), G(511194, [.05], .3), G(660769, [0], .28)]),
 ('HURT', 'You are hit', 'hit', -19, 11025, [G(675928, [6.51, 25.3], .32, wall=36, semi=-2), G(396345, [23.21], .3, wall=36), G(519262, [1.41], .4)]),
 ('GLASS', 'A shield breaks', 'glass', -23, 16000, [G(371786, [.08], .42), G(378568, [.31], .6), G(560768, [.07], .4)]),
 ('WINDOW', 'A window breaks', 'glass', -21, 11025, [G(448004, [.57], 1.0, top=5000), G(371786, [.08], 1.1), G(378568, [.31], 1.0), G(452667, [.5], 1.1)]),
 ('BWOOD', 'A bullet goes into wood', None, -26, 11025, [G(319226, [.17], .11, wall=34), G(319228, [.09], .11, wall=34), G(442536, [0], .16)]),
 ('BSTONE', 'A bullet hits stone', None, -25, 11025, [G(431019, [.04], .15, lo=230), G(476117, [2.0], .2), G(476117, [1.01], .2)]),
 ('RICO', 'A bullet springs off stone', None, -28, 16000, [G(886465, [1.19], .4), G(886465, [2.67], .45), G(148840, [0], .6)]),
 ('WHIZ', 'A bullet passes close to your head', None, -25, 16000, [G(505238, [.58], .3), G(886465, [2.07], .4), G(855248, [0], .07)]),
 ('DOWN', 'Somebody is knocked out', 'down', -21, 11025, [G(504626, [.37], .45), G(519262, [.16], .3), G(675930, [.02], .7), G(614064, [.02], .6)]),
 ('GRENADES',),
 ('PIN', 'Pin of a grenade and the throw', 'jump', -26, 11025, [G(876008, [1.07], .4), G(259553, [.16], .25), G(237047, [.24], .2)]),
 ('BOUNCE', 'The grenade bounces', 'step', -28, 11025, [G(259553, [.41], .22, lo=300, on=.45, L='b'), G(640204, [.17], .22, L='a'), G(431019, [.04], .15)]),
 ('BOOM', 'Explosion', 'boom', -12.5, 16000, [G(609587, [0], 1.4), G(703485, [12.0], 1.6), G(337298, [0], 1.7), G(609588, [0], .8)]),
 ('BOOMFAR', 'Explosion far away', 'boom', -23, 5512, [G(784660, [2.36], 1.3, top=2000, lo=230), G(417691, [.5], 2.2, top=1500), G(438693, [.21], 1.4, top=1500)]),
 ('ON FOOT',),
 ('GRASS', 'Steps on grass', 'step', -33, 11025, [G(781080, [.86, 1.16, 1.42], .22, wall=34, lo=260, L='d'), G(852318, [1.74, 6.75, 45.19], .2, wall=40, lo=260, L='a'), G(488074, [.16], .3, lo=260, L='b'), G(578453, [6.3, 28.43, 26.88], .2, wall=30, L='c')]),
 ('BOARDS', 'Steps on boards', 'step', -30, 11025, [G(735343, [2.62, 10.23, 1.17], .22, wall=36, lo=270), G(543685, [1.88, 7.85, 8.88], .22, wall=36), G(614291, [13.77, 41.8, 22.26], .22, wall=36)]),
 ('ROCK', 'Steps on rock, paths and stone floors', 'step', -31, 11025, [G(770085, [26.7, 26.38, 18.08], .2, wall=36, lo=300), G(459964, [15.03, 18.18, .32], .22, wall=36), G(565720, [4.01, 8.24, 56.47], .25, wall=34)]),
 ('WATER', 'Steps in water and swimming', 'step', -28, 11025, [G(531566, [7.32, 8.01, 5.72], .3, wall=30, lo=220), G(861369, [.13, 3.59, 5.35], .3, wall=30), G(393494, [.23], .3)]),
 ('CLOTH', 'Jump, climb over', 'jump', -31, 11025, [G(706112, [1.32], .3, wall=34), G(237047, [.24], .2, wall=30), G(706112, [2.52], .3, wall=34)]),
 ('LAND', 'You land', 'step', -23, 11025, [G(558477, [.46], .3, lo=170), G(795898, [.05], .32), G(819656, [.28], .5)]),
 ('THINGS',),
 ('CHEST', 'A chest opens', 'chest', -23, 11025, [G(271378, [2.16], .75, wall=40), G(545521, [2.26], .9), G(422975, [.27], .8), G(573654, [.2], 1.2)]),
 ('TAKEGUN', 'You pick up a weapon', 'pickup', -25, 16000, [G(677159, [.28], .3), G(725400, [1.38], .45), G(460850, [2.83], .4)]),
 ('AMMO', 'You pick up ammunition', 'pickup', -27, 11025, [G(855601, [.23], .32), G(240329, [1.87], .4, wall=32), G(522092, [0], .35)]),
 ('TAKE', 'You pick up something else', 'pickup', -27, 11025, [G(777852, [0], .22), G(723568, [.64], .25), G(706112, [2.82], .4, wall=34)]),
 ('BANDAGE', 'Medical box: tape is pulled off', None, -28, 11025, [G(800275, [.59], .22), G(267712, [.79], .45), G(536231, [.05], .6)]),
 ('HEAL', 'Medical box: done', 'heal', -27, 11025, [G(800275, [.03], .28), G(706112, [5.7], .35, wall=30), G(530484, [0], .5)]),
 ('CORK', 'Shield flask: the cork', None, -27, 11025, [G(757257, [.03], .16), G(187342, [.16], .25), G(804664, [.26], .15)]),
 ('GULP', 'Shield flask: you drink', 'heal', -28, 11025, [G(574077, [.03], .3), G(445970, [0], .5), G(667132, [1.25], .4)]),
 ('PAD', 'A launch pad throws you up', 'missile', -22, 11025, [G(540276, [.01], .5, top=3000), G(499388, [1.35], .6, top=3500), G(136462, [.05], .8), G(493161, [.01], 1.0)]),
 ('BUILDING AND CUTTING',),
 ('HAMMER', 'You build', 'build', -25, 11025, [G(394891, [1.56, 3.18, 5.0], .22), G(707864, [.26, .62], .25), G(342542, [.04, .47], .25)]),
 ('BREAK', 'A piece of a building breaks', 'chop', -21, 11025, [G(562189, [.01], .55), G(438322, [.44], .5), G(788380, [.8], .5), G(536777, [.04], .6)]),
 ('CRASH', 'A building comes down; a crate lands', 'boom', -18, 11025, [G(343164, [.97], 1.0), G(537755, [2.25], 1.2), G(577455, [.12], 1.2)]),
 ('AXE', 'You cut a tree', 'chop', -25, 11025, [G(573813, [21.97, 24.88, 51.04], .24, wall=44, lo=200), G(753925, [4.44, 3.42, 10.82], .22), G(386224, [0], .4), G(442536, [0], .2)]),
 ('TREE', 'A tree falls', 'chop', -22, 11025, [G(637910, [4.3], 1.1), G(869103, [2.7], 1.5), G(645349, [0], 1.2)]),
 ('PICK', 'You break a rock', 'chop', -26, 11025, [G(855629, [51.19, 10.31, 26.32], .26, wall=44, lo=220), G(233630, [.28], .3), G(760567, [0], .16)]),
 ('THE FLIGHT AND THE HAZE',),
 ('PLANE', 'The plane (three pieces that overlap, in changing order)', None, -30, 5512, [G(457013, [2.0, 7.3, 12.1], .95, soft=.3, top=2400, lo=260), G(440164, [5, 14, 23, 31], 1.4, soft=.4, top=3000), G(330816, [2, 6, 10, 14], 1.4, soft=.4, top=3000)]),
 ('FLAP', 'You fall: your clothes and the parachute flutter', 'wind', -30, 11025, [G(870601, [1.2, 2.24, 1.54], .29, top=3500, wall=30), G(448975, [2.02, 7.0, 12.0], .4, top=3500), G(244982, [.04], .4)]),
 ('CHUTE', 'The parachute opens', None, -21, 11025, [G(620310, [.35], .85, top=4500), G(393056, [.33], .7), G(596522, [.46], .5)]),
 ('THUNDER', 'The haze closes in or is near', 'warn', -24, 5512, [G(760214, [.6], 2.3, top=2400, fade=.7, lo=250), G(581124, [.73], 3.0, top=2500), G(264826, [8.87], 2.6, top=2500), G(572432, [2.6], 2.8, top=2500)]),
 ('THE MATCH AND THE MENUS',),
 ('WIN', 'You win', 'win', -19, 11025, [G(803823, [0], 2.2, fade=.35), G(456966, [0], 3.0), G(521639, [.02], 2.2), G(855458, [5.18], 3.2)]),
 ('LOSE', 'You are out', None, -22, 5512, [G(373935, [0], 1.45, semi=3), G(369394, [0], 1.8), G(682231, [.05], 1.8, semi=-5)]),
 ('TASK', 'A challenge is done', 'ok', -24, 11025, [G(878609, [0], .85, fade=.6), G(578853, [.18], 1.5), G(456966, [0], 1.6), G(682231, [.05], .6)]),
 ('CLICK', 'Menu: move', 'click', -36, 22050, [G(677298, [.01], .05), G(878238, [0], .1), G(220200, [0], .13)]),
 ('OK', 'Menu: choose', 'ok', -30, 16000, [G(676457, [.06], .14), G(275630, [.01], .15), G(220200, [0], .15, semi=-4)]),
 ('LOCK', 'The aim finds somebody', 'lock', -37, 22050, [G(278205, [.066], .07), G(842748, [0], .06), G(674568, [0], .1)]),
]
def takes(row, n=0): (a, k) = row[5][n]; i, at, d = a; k = {q: v for q, v in k.items() if q != 'L'}; k = {**k, 'top': min(k.get('top', 8000), row[4] * .43)}; return [cut(*(t if isinstance(t, tuple) else (i, t)), d, row[3], **k) for t in at]      # a take may come from another recording: (number, start)
def pack(x, rate):
    y = sg.resample_poly(x, rate, SR) if rate not in (11025, 5512) else sg.resample_poly(x, 1, SR // rate); y = np.round(y / np.abs(y).max() * 30500); m = min(len(y), 300); ix = min(range(0, 88, 4), key=lambda i: ((adpcm(y[:m], i)[1][:m] - y[:m]) ** 2).sum()); b, z = adpcm(y, ix); return y, b, z[:len(y)], ix
if __name__ == '__main__':
    H = ['/* GENERATED by design/sounds.py from recordings, all Creative Commons 0 (design/SOURCES.md). IMA ADPCM, low half of each byte first. */', 'typedef struct { const uint8_t *d; uint32_t n; float rate, gain; int8_t ix; } Clip;']; C = []; tot = 0; R = [r for r in T if len(r) > 1]; first = []
    for row in R:
        sz = 0; first.append(len(C)); w = []
        for q, x in enumerate(takes(row)):
            y, b, z, ix = pack(x, row[4]); pk = np.abs(x).max(); H.append('static const uint8_t %s_%d[%d]={%s};' % (row[0], q, len(b), ','.join(map(str, b)))); C.append('{%s_%d,%d,%.6ff,%.4ff,%d}' % (row[0], q, len(b) * 2, row[4] / 22050, pk * 32768 / 30500, ix)); sz += len(b); e = z - y; t = slice(int(len(y) * .75), None); w.append('%.0f/%.0f' % (10 * np.log10((e * e).mean() / (y * y).mean()), 20 * np.log10(np.sqrt((e[t] ** 2).mean()) / 32000 + 1e-9)))
            if len(sys.argv) > 2: f = wave.open(os.path.join(sys.argv[2], '%s_%d.wav' % (row[0], q)), 'wb'); f.setnchannels(1); f.setsampwidth(2); f.setframerate(row[4]); f.writeframes((z * pk).clip(-32767, 32767).astype('<i2').tobytes()); f.close()
        tot += sz; print('%-9s %d takes %6d bytes at %5d Hz; coding error, and in the tail: %s dB' % (row[0], len(w), sz, row[4], ' '.join(w)))
    H += ['static const Clip CLIP[%d]={%s};' % (len(C), ',\n'.join(C)), 'static const uint8_t FIRST[%d]={%s};      /* which clips belong to a sound */' % (len(first) + 1, ','.join(map(str, first + [len(C)])))]
    open(os.path.join(HERE, '..', 'src', 'clips.h'), 'w').write('\n'.join(H) + '\n'); open(os.path.join(HERE, '..', 'src', 'sounds.h'), 'w').write('/* GENERATED by design/sounds.py */\nenum { ' + ', '.join('SX_' + r[0] for r in R) + ', SX_N };\n'); print('all', tot, 'bytes,', len(R), 'sounds,', len(C), 'clips')
