#!/usr/bin/env python3
"""The sounds: short pieces cut out of recordings (all Creative Commons 0, https://freesound.org/s/NUMBER/, listed in SOURCES.md), levelled by loudness, written to src/clips.h as IMA ADPCM.
usage: clips.py FOLDER-WITH-THE-RECORDINGS [FOLDER-FOR-CHECK-WAVS]"""
import os, sys, wave, numpy as np
from scipy import signal as sg
SRC = sys.argv[1]; HERE = os.path.dirname(os.path.abspath(__file__)); SR = 44100
def load(i): w = wave.open(os.path.join(SRC, '%d.wav' % i)); return np.frombuffer(w.readframes(w.getnframes()), '<i2') / 32768.
def flt(x, kind, f, o): return sg.sosfilt(sg.butter(o, f, kind, fs=SR, output='sos'), x)
def loud(x):
    """as the ear weighs it, of the loudest fifth of a second"""
    m = max(len(x), SR // 2); F = np.fft.rfft(x, m); f2 = (np.fft.rfftfreq(m, 1 / SR) + 1e-3) ** 2; A = 1.26 * (12194 ** 2 * f2 * f2) / ((f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194 ** 2)); y = np.fft.irfft(F * A, m); n = SR // 5
    return 10 * np.log10(np.convolve(y * y, np.ones(n) / n, 'valid').max() + 1e-12)
def cut(i, at, d, db, top=7500, semi=0, fade=.5):
    x = load(i); k = 2 ** (semi / 12); a = max(0, int(at * SR)); x = x[a:a + int(d * k * SR) + 1].copy()
    if semi: x = np.interp(np.arange(0, len(x) - 1, k), np.arange(len(x)), x)
    n = len(x); x -= x.mean(); x[:66] *= np.linspace(0, 1, 66); m = int(n * fade); x[-m:] *= (.5 + .5 * np.cos(np.linspace(0, np.pi, m))) ** 1.5
    x = flt(flt(x, 'low', top, 4), 'high', 60, 2); low = flt(x, 'low', 170, 2); p = np.abs(low).max() + 1e-9; x = x + .6 * flt(np.tanh(low / p * 4) * p, 'band', [190, 650], 2)      # what lies too low for a small speaker is heard through its overtones
    x = x * 10 ** ((db - loud(x)) / 20); pk = np.abs(x).max()
    if pk > .95: x = np.tanh(x / pk * min(2.4, 1.2 * pk)) * .95 / np.tanh(min(2.4, 1.2 * pk))
    return x
STEP = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
def adpcm(x, ix):
    x = np.pad(x, (0, len(x) & 1)); p = 0; out = bytearray(len(x) // 2); y = np.zeros(len(x))
    for n, v in enumerate(x):
        s = STEP[ix]; d = int(v) - p; c = 0
        if d < 0: c = 8; d = -d
        e = s >> 3
        for b, h in ((4, s), (2, s >> 1), (1, s >> 2)):
            if d >= h: c |= b; d -= h; e += h
        p = max(-32768, min(32767, p - e if c & 8 else p + e)); ix = max(0, min(88, ix + (-1, -1, -1, -1, 2, 4, 6, 8)[c & 7])); out[n >> 1] |= c << 4 * (n & 1); y[n] = p
    return out, y
# the sound, its takes: (recording, from, seconds, loudness, samples a second, [top Hz, semitones])
S = [
 ('JAB', [(244513, .012, .26, -20, 16000), (380616, .150, .30, -20, 16000), (405539, .022, .32, -20, 16000)]),
 ('PUNCH', [(348243, .008, .50, -17, 16000), (517744, .462, .42, -17, 16000), (507131, .108, .24, -17, 16000)]),
 ('KICK', [(886288, 0, .62, -17, 16000), (118401, .285, .40, -17, 16000), (348243, .008, .50, -17, 16000, 6000, -4)]),
 ('HEAVY', [(886288, 0, .80, -13, 16000, 7500, -4), (577408, 0, .95, -14, 16000), (380616, .150, .42, -13, 16000, 7500, -6)]),
 ('BLOCK', [(321810, .055, .26, -20, 16000, 5000), (485279, .035, .34, -20, 16000)]),
 ('PARRY', [(844258, .150, .80, -17, 22050, 10000)]),
 ('SWING', [(719637, .03, .36, -31, 16000, 6000), (719636, .04, .40, -31, 16000, 6000), (389590, .02, .28, -31, 16000, 6000)]),
 ('SWINGBIG', [(507466, .24, .50, -26, 16000), (475135, .08, .70, -26, 11025)]),
 ('STEP', [(521590, .09, .24, -35, 16000, 5000), (521590, .69, .24, -35, 16000, 5000), (521590, 1.25, .24, -35, 16000, 5000), (521590, 1.80, .24, -35, 16000, 5000)]),
 ('SLIDE', [(667271, .10, .34, -33, 16000, 5000)]),
 ('FALL', [(346694, .47, .60, -20, 16000), (417994, .27, .85, -20, 16000)]),
 ('WALL', [(629999, .535, 1.3, -15, 16000), (668993, .330, .64, -15, 16000)]),
 ('QUAKE', [(812593, 0, 1.3, -14, 16000), (522098, 0, .95, -15, 16000)]),
 ('BURN', [(539972, 0, .70, -23, 16000, 6000), (346917, .72, .85, -23, 16000, 6000)]),
 ('ZAP', [(512471, .01, .20, -25, 22050, 9000), (189630, .008, .16, -25, 22050, 9000), (378491, .03, .16, -25, 16000)]),
 ('THUNDER', [(475094, .19, 2.4, -15, 11025), (195439, .19, 1.9, -15, 11025)]),
 ('GRAB', [(667271, .60, .50, -25, 16000, 6000)]),
 ('KO', [(329515, 0, 2.2, -12, 11025)]),
 ('SUPER', [(346917, 0, 1.45, -19, 11025)]),
 ('ROUND', [(369428, .07, 2.2, -21, 11025)]),
 ('FIGHT', [(577408, 0, 1.2, -15, 16000)]),
 ('WIN', [(871008, 0, 2.6, -20, 16000)]),
 ('GRUNT', [(547209, .01, .31, -23, 16000), (863709, .25, .50, -23, 16000), (667697, .20, .50, -23, 16000)]),
 ('GRUNT2', [(464673, 0, .35, -24, 16000), (464674, .10, .32, -24, 16000), (464675, .10, .45, -24, 16000)]),
 ('MOVE', [(840321, .008, .10, -35, 16000)]),
 ('OK', [(878238, 0, .20, -29, 16000)]),
]
if __name__ == '__main__':
    T = []; R = []; tot = 0; made = {}
    for name, V in S:
        R.append('    [SX_%s] = { %d, %d },' % (name, len(T), len(V)))
        for q, (i, at, d, db, rate, *more) in enumerate(V):
            key = (i, at, d, rate, *more)
            x = cut(i, at, d, db, *more); pk = np.abs(x).max(); y = sg.resample_poly(x, rate // 25 if rate != 22050 else 1, SR // 25 if rate != 22050 else 2); y = np.round(y / np.abs(y).max() * 32000); m = min(len(y), 1500); ix = min(range(0, 88, 4), key=lambda j: ((adpcm(y[:m], j)[1][:m] - y[:m]) ** 2).sum()); b, z = adpcm(y, ix); z = z[:len(y)]; e = z - y; t = slice(int(len(y) * .75), None); n = '%s_%d' % (name.lower(), q)
            print('%-11s %.2f s %6d Hz %6d bytes  loud %.0f peak %.2f  error %.0f dB, in the tail %.0f dB' % (n, len(y) / rate, rate, len(b), loud(x), pk, 10 * np.log10((e * e).mean() / (y * y).mean()), 20 * np.log10(np.sqrt((e[t] ** 2).mean()) / 32000 + 1e-9))); tot += len(b)
            T.append((n, bytes(b), '%.6ff' % (rate / 22050), '%.4ff' % (pk * 32768 / 32000), ix))
            if len(sys.argv) > 2: w = wave.open(os.path.join(sys.argv[2], n + '.wav'), 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate); w.writeframes((z * pk).clip(-32767, 32767).astype('<i2').tobytes()); w.close()
    from clip_pack import header; open(os.path.join(HERE, '..', 'src', 'clips.h'), 'w').write(header(T, R)); print('all', tot, 'bytes before packing')
