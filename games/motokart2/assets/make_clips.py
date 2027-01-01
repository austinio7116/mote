#!/usr/bin/env python3
"""MotoKart 2's sounds: cuts them out of real recordings, levels them, and writes src/clips.h (IMA ADPCM, 4 bits a sample).
Every recording is Creative Commons 0 (free for any use, no credit needed); design/SOURCES.md lists them. The recordings are kept in a folder of their own, not here: FOLDER/NUMBER/a.wav, 44100 Hz, one channel.
usage: make_clips.py FOLDER [FOLDER-FOR-CHECK-WAVS]"""
import os, sys, wave, numpy as np
from scipy import signal as sg
HERE = os.path.dirname(os.path.abspath(__file__)); SR = 44100; SRC = '.'
def load(i): w = wave.open(os.path.join(SRC, str(i), 'a.wav')); return np.frombuffer(w.readframes(w.getnframes()), '<i2') / 32768.
def lp(x, f, o=4): return sg.sosfiltfilt(sg.butter(o // 2 or 1, f, 'low', fs=SR, output='sos'), x)
def hp(x, f, o=2): return sg.sosfiltfilt(sg.butter(o // 2 or 1, f, 'high', fs=SR, output='sos'), x)
def bp(x, a, b): return sg.sosfilt(sg.butter(2, [a, b], 'band', fs=SR, output='sos'), x)
def aw(x, win=.2):
    """loudness as the ear weighs it, of the loudest 200 ms, through a speaker that gives nothing under 250 Hz"""
    m = max(len(x), SR // 2); F = np.fft.rfft(np.pad(x, (0, m - len(x)))); f = np.fft.rfftfreq(m, 1 / SR) + 1e-3; f2 = f ** 2; A = 1.26 * (12194 ** 2 * f2 * f2) / ((f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194 ** 2)) / np.sqrt(1 + (250 / f) ** 4)
    y = np.fft.irfft(F * A, m); n = int(SR * win); return 10 * np.log10(np.convolve(y * y, np.ones(n) / n, 'valid').max() + 1e-12)
def clean(x, over=1.6):
    """takes the steady background away: what is there in the quietest tenth of the recording is subtracted, frequency by frequency"""
    f, t, S = sg.stft(x, SR, nperseg=1024, noverlap=768); M = np.abs(S); N = np.percentile(M, 10, axis=1, keepdims=True) * over * 1.3; g = np.clip(1 - (N / (M + 1e-9)) ** 1.5, .03, 1); g = sg.medfilt2d(g, (3, 5)); return sg.istft(S * g, SR, nperseg=1024, noverlap=768)[1][:len(x)]
def cut(i, at, d, db, top=8000, semi=0, fade=.4, den=0, warm=.55, rise=.003, deep=0):
    x = load(i); x = clean(x) if den else x; k = 2 ** (semi / 12); a = max(0, int((at - .004) * SR)); x = x[a:a + int(d * k * SR) + 1].copy()
    if semi: x = np.interp(np.arange(0, len(x) - 1, k), np.arange(len(x)), x)
    n = len(x); x = hp(lp(np.pad(x, 2000), min(top, 10500)), 60); low = lp(x, 170, 2); p = np.abs(low).max() + 1e-9
    if deep: y = lp(x, 400, 2); q = np.sqrt(sg.sosfiltfilt(sg.butter(1, 12, 'low', fs=SR, output='sos'), y * y).clip(1e-9)); x = hp(x, 230, 4) + deep * hp(lp(np.tanh(y / q * 1.5) * q, 1800, 2), 260, 4); warm = 0      # nearly all of it too low for the speaker: its overtones take its place
    x = (x + warm * bp(np.tanh(low / p * 4) * p, 170, 620))[2000:2000 + n]      # what lies too low for a small speaker is heard through its overtones
    r = max(8, int(rise * SR)); x[:r] *= np.linspace(0, 1, r); m = int(n * fade); x[-m:] *= (.5 + .5 * np.cos(np.linspace(0, np.pi, m))) ** 1.5
    x = x * 10 ** ((db - aw(x)) / 20); pk = np.abs(x).max()
    if pk > .95: x = np.tanh(x / pk * 1.6) * .95 / np.tanh(1.6)
    return x
STEP = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
def adpcm(x, ix, marks=()):
    """ix: how big its first steps are. marks: samples where the player may start; returns the state it needs there"""
    x = np.pad(x, (0, len(x) & 1)); p = 0; out = bytearray(len(x) // 2); y = np.zeros(len(x)); want = set(map(int, marks)); st = {}
    for n, v in enumerate(x):
        if n in want: st[n] = (p, ix)
        s = STEP[ix]; d = int(v) - p; c = 0
        if d < 0: c = 8; d = -d
        e = s >> 3
        for b, h in ((4, s), (2, s >> 1), (1, s >> 2)):
            if d >= h: c |= b; d -= h; e += h
        p = max(-32768, min(32767, p - e if c & 8 else p + e)); ix = max(0, min(88, ix + (-1, -1, -1, -1, 2, 4, 6, 8)[c & 7])); out[n >> 1] |= c << 4 * (n & 1); y[n] = p
    return out, y, st
def pack(x, rate, marks=()):
    pk = np.abs(x).max(); y = sg.resample_poly(x, rate, SR); y = np.round(y / np.abs(y).max() * 32000); m = min(len(y), 1200); ix0 = min(range(0, 88, 4), key=lambda i: ((adpcm(y[:m], i)[1][:m] - y[:m]) ** 2).sum()); b, z, st = adpcm(y, ix0, marks); z = z[:len(y)]; return b, z / 32000 * pk, pk, ix0, st, y / 32000 * pk
# name, loudness, samples a second, least time before it is heard again, how much its pitch varies (semitones), takes: (recording, from, seconds, options)
C = [
    ('bump', -25, 16000, 0.12, 0.7, [(54850, 0.17, 0.15, {}), (54850, 1.48, 0.15, {}), (54850, 2.9, 0.15, {})]),      # Bump with another kart
    ('wall', -24, 11025, 0.25, 0.7, [(478164, 2.51, 0.38, {}), (478164, 7.82, 0.38, {})]),      # Scrape or hit a wall or a rail
    ('land', -22, 11025, 0.2, 0.7, [(740121, 0.21, 0.36, {})]),      # Landing after a jump
    ('splash', -25, 11025, 0.5, 0.7, [(390391, 15.47, 0.55, {})]),      # Driving into water
    ('trick', -29, 11025, 0.2, 0.7, [(330967, 0.4, 0.42, {'deep': 0.5})]),      # A trick in the air
    ('boost', -24, 11025, 0.25, 0.7, [(530355, 0, 0.35, {'fade': 0.5, 'deep': 0.8})]),      # A boost
    ('bigboost', -21, 5512, 0.4, 0.7, [(260555, 0.17, 0.85, {'deep': 1})]),      # A big boost
    ('skid', -23, 8000, 0.5, 0.7, [(76804, 7.51, 0.8, {})]),      # Spinning out
    ('toot', -28, 11025, 6, 0.7, [(188039, 0.01, 0.3, {})]),      # Overtaking
    ('bell', -25, 11025, 0.05, 0, [(520998, 0.06, 0.7, {})]),      # The count: 3, 2, 1
    ('horn', -22, 8000, 0.5, 0, [(131930, 0.36, 0.85, {})]),      # GO
    ('cheer', -21, 8000, 2, 0, [(511788, 0.38, 1.3, {})]),      # Finishing in the first three, or winning a battle
    ('aww', -24, 8000, 1.5, 0, [(619007, 0.36, 1.2, {})]),      # Finishing lower than third, or losing
    ('fanfare', -24, 11025, 2, 0, [(498477, 0.01, 0.75, {})]),      # The prize giving after a cup
    ('box', -27, 16000, 0.05, 0.7, [(757257, 0.02, 0.18, {})]),      # Driving through an item box
    ('jamout', -24, 11025, 0.1, 0.7, [(547446, 3.58, 0.15, {})]),      # Dropping JAM
    ('jamhit', -21, 11025, 0.1, 0.7, [(551449, 1.02, 0.24, {'deep': 0.8})]),      # Driving into JAM
    ('plane', -27, 8000, 0.1, 0.7, [(119126, 0.27, 0.5, {'top': 3600})]),      # Throwing a PAPER PLANE
    ('umbrella', -24, 11025, 0.1, 0.7, [(208890, 0.7, 0.22, {'deep': 0.6})]),      # Opening the UMBRELLA
    ('block', -21, 11025, 0.1, 0.7, [(235494, 0.79, 0.2, {'deep': 1})]),      # The UMBRELLA stops something
    ('magpie', -24, 11025, 0.3, 0.7, [(584903, 4.39, 0.36, {'den': 1})]),      # Sending the MAGPIE, or being robbed by it
    ('thunder', -22, 8000, 0.4, 0.7, [(840628, 0.66, 1.6, {})]),      # RAIN CLOUD, and lightning on Thunder Ridge
    ('shake', -30, 11025, 0.05, 0.7, [(738632, 0.28, 0.14, {}), (738632, 0.1, 0.14, {}), (738632, 0.77, 0.14, {})]),      # Shaking the can of FIZZ
    ('fizz', -25, 16000, 0.1, 0.7, [(513409, 1.47, 0.3, {})]),      # Letting go of the FIZZ
    ('cup', -24, 11025, 0.3, 0, [(443876, 0.22, 0.6, {})]),      # Battle: you take the gold cup
    ('cupdrop', -23, 11025, 0.3, 0.7, [(619960, 1.59, 0.25, {})]),      # Battle: the cup is taken from you
    ('move', -33, 16000, 0.03, 0, [(878237, 0, 0.06, {})]),      # Moving in a menu
    ('choose', -30, 16000, 0.03, 0, [(878244, 0, 0.09, {})]),      # Choosing
    ('owl', -31, 5512, 0.1, 0.7, [(377529, 0.56, 0.8, {})]),      # The Forest: an owl
    ('gull', -29, 8000, 0.1, 0.7, [(736426, 5.26, 0.65, {'den': 1})]),      # The Pier: a gull
    ('eagle', -30, 8000, 0.1, 0.7, [(675962, 10.22, 0.6, {})]),      # The Desert: an eagle
    ('drum', -25, 8000, 0.1, 0.7, [(878072, 0.03, 0.45, {'deep': 1})]),      # The Lantern road: the drum of the dragon
    ('trucks', -27, 11025, 0.1, 0.7, [(513741, 0.09, 0.5, {})]),      # The Snow and the Quarry: horn of the snow machine and of the digger
    ('lava', -31, 5512, 0.1, 0.7, [(456806, 2.02, 0.9, {'den': 1, 'deep': 1})]),      # The Ember road: the lava bubbles
    ('frog', -26, 8000, 0.1, 0.7, [(188195, 2.31, 0.62, {})]),      # The Marsh: the big frog
    ('tram', -27, 11025, 0.1, 0, [(479980, 0.28, 0.92, {})]),      # The Roofs: the bell of the tram
    ('whale', -26, 5512, 0.1, 0.7, [(684188, 1.94, 1.7, {})]),      # The Reef: the whale
    ('cow', -27, 8000, 0.1, 0.7, [(867553, 1.03, 0.8, {})]),      # The Farm: a cow
    ('clunk', -26, 11025, 0.1, 0.7, [(835550, 0.47, 0.45, {})]),      # The Clockwork: the great gears
    ('cat', -27, 8000, 0.1, 0.7, [(763906, 0.95, 0.55, {})]),      # The Library: the cat
    ('rocket', -24, 8000, 0.1, 0.7, [(857959, 0, 1.3, {})]),      # The Moon: the rocket goes up
    ('church', -31, 8000, 0.1, 0, [(219055, 0.39, 1.2, {'den': 1})]),      # The Square: a church clock strikes
    ('skate', -31, 11025, 0.1, 0.7, [(755506, 0.29, 0.36, {})]),      # The Rink: the ice
    ('whistle', -22, 8000, 1.0, 0.3, [(854370, 0.99, 0.75, {'fade': 0.5})]),      # STEAM ENGINE: its whistle
    ('chuff', -25, 5512, 0.08, 0.7, [(387871, 9.05, 0.24, {'fade': 0.6, 'deep': 0.5}), (387871, 9.92, 0.24, {'fade': 0.6, 'deep': 0.5}), (387871, 11.14, 0.24, {'fade': 0.6, 'deep': 0.5})]),      # STEAM ENGINE: one stroke of the pistons
    ('flare', -22, 5512, 0.3, 0.7, [(260554, 0.0, 0.85, {'deep': 0.8})]),      # HOT CHILLI: the flames shoot up
    ('burn', -29, 5512, 0.25, 0.7, [(395038, 10.6, 0.7, {'fade': 0.5, 'rise': 0.15, 'deep': 0.5})]),      # HOT CHILLI: the flames burn
    ('launch', -23, 8000, 0.3, 0.5, [(455547, 0.02, 0.8, {})]),      # FIREWORK ROCKET: it goes up
    ('incoming', -26, 8000, 0.5, 0.3, [(695731, 0.07, 0.6, {'fade': 0.3})]),      # FIREWORK ROCKET: it is coming at you
    ('firework', -19, 5512, 0.2, 0.5, [(376660, 0.14, 1.1, {'deep': 0.8})]),      # FIREWORK ROCKET: the bang
    ('blast', -20, 8000, 0.2, 0.7, [(560510, 2.98, 0.7, {'deep': 0.8})]),      # CHERRY BOMB: the bang
    ('fuse', -30, 11025, 0.3, 0.7, [(316682, 3.0, 0.3, {})]),      # CHERRY BOMB: thrown, its stem burning
    ('freeze', -21, 11025, 0.5, 0.4, [(685253, 0.62, 0.8, {})]),      # BIG FREEZE
    ('roll', -27, 5512, 0.3, 0.7, [(125744, 2.66, 0.55, {'fade': 0.4, 'deep': 0.6})]),      # BOWLING BALL: rolling
    ('strike', -20, 11025, 0.15, 0.7, [(870830, 2.58, 0.6, {})]),      # BOWLING BALL: it knocks a kart over
    ('airhorn', -20, 8000, 0.4, 0.3, [(414208, 0.28, 0.65, {'fade': 0.25})]),      # AIR HORN
]
# the steady ones, played in short pieces: name, loudness, samples a second, recording, from, seconds, high-pass, low-pass, search for the most even stretch up to here
B = [
    ('squeal', -28, 8000, 71739, 4, 1.3, 500, 3300, 11.5),
    ('gravel', -37, 5512, 56305, 1, 1, 250, 2100, 9),
    ('grass', -39, 5512, 776155, 22, 1, 200, 1800, 54),
    ('snow', -38, 5512, 450847, 0.2, 1, 200, 2000, 3.8),
    ('sand', -39, 5512, 199397, 0.6, 1, 200, 1700, 13),
    ('water', -36, 5512, 863058, 26, 1, 250, 2200, 43),
    ('boards', -33, 5512, 480042, 12, 1.4, 120, 2200, 0),
    ('metal', -36, 8000, 849797, 2, 1, 300, 2800, 30),
]
# the engine: a dirt bike with one cylinder; recording, from, to, slowest and fastest firing rate to look for
E = [(450034, 18.6, 22.0, 28, 48), (450034, 27.0, 30.4, 30, 44)]; ER = 8000; EDB = -28
def marks(i,a,b,lo,hi):
    """times of the firings: follow the period, each mark where the next stretch looks most like the last"""
    x=load(i)[int(a*SR):int(b*SR)]; y=sg.sosfiltfilt(sg.butter(2,[40,1500],'band',fs=SR,output='sos'),x); y=sg.resample_poly(y,1,4); sr=SR/4
    hop=.05; n=int(3.2/lo*sr); T=[];Q=[]
    for s in np.arange(0,len(y)/sr-n/sr-.02,hop):
        k=int(s*sr); z=y[k:k+n]*np.hanning(n); c=np.fft.irfft(np.abs(np.fft.rfft(z,4*n))**2); w=np.hanning(n); W=np.fft.irfft(np.abs(np.fft.rfft(w,4*n))**2); c=c/c[0]/(W/W[0]+1e-3); L=np.arange(int(sr/hi),int(sr/lo)+1); T.append(c[L])
    C=np.array(T); L=np.arange(int(sr/hi),int(sr/lo)+1)      # best path through the periods
    D=np.zeros_like(C); P=np.zeros(C.shape,int); D[0]=C[0]
    for t in range(1,len(C)):
        for j in range(len(L)):
            u,v=max(0,j-3),min(len(L),j+4); e=D[t-1,u:v]-.02*np.abs(np.arange(u,v)-j); m=e.argmax(); D[t,j]=C[t,j]+e[m]; P[t,j]=u+m
    j=D[-1].argmax(); path=[j]
    for t in range(len(C)-1,0,-1): j=P[t,j]; path.append(j)
    path=np.array(path[::-1]); per=L[path]/sr; q=C[np.arange(len(C)),path]; tt=np.arange(len(C))*hop+n/sr/2
    M=[tt[0]]; h=int(.012*sr)
    p0=int(M[0]*sr); seg=y[max(0,p0-h*3):p0+h*3]; M=[ (max(0,p0-h*3)+np.abs(seg).argmax())/sr ]
    while M[-1]<tt[-1]-.05:
        p=np.interp(M[-1],tt,per); k=int(M[-1]*sr); n2=int(p*sr*.9); A=y[max(0,k-n2//2):k+n2//2]; best=(-9,0)
        for d in range(-int(p*sr*.06)-1,int(p*sr*.06)+2):
            s=max(0,k-n2//2)+int(round(p*sr))+d; B=y[s:s+len(A)]
            if len(B)<len(A): break
            r=(A*B).sum()/np.sqrt((A*A).sum()*(B*B).sum()+1e-12)-.0004*d*d
            if r>best[0]: best=(r,d)
        M.append(M[-1]+(round(p*sr)+best[1])/sr)
    M=np.array(M); return M,1/np.diff(M),np.interp(M,tt,q)

def engine():
    """every stroke of the engine evened out, single tones lowered, and the places where strokes begin"""
    X = []; T = []; F = []; J = []; at = 0
    for i, a, b, lo, hi in E:
        x = load(i)[int(a * SR):int(b * SR)]; x = sg.sosfiltfilt(sg.butter(2, 170, 'high', fs=SR, output='sos'), x); x = sg.sosfiltfilt(sg.butter(6, ER * .46, 'low', fs=SR, output='sos'), x); M, f, q = marks(i, a, b, lo, hi); f = sg.medfilt(f, 5)
        e = np.sqrt(sg.filtfilt(*sg.butter(1, 2 / (SR / 2)), x * x).clip(1e-9)); x = x / e ** .7 * np.median(e) ** .7; X.append(x / x.std() * .16); T += list(at + M[:-1]); F += list(f); at += len(x) / SR; J.append(at)
    x = np.tanh(np.concatenate(X)); f, P = sg.welch(x, SR, nperseg=8192); L = 10 * np.log10(P + 1e-14); m = sg.medfilt(L, 61); d = np.clip(sg.medfilt(L, 5) - m - 3, 0, 14); d = np.convolve(d, np.hanning(7) / np.hanning(7).sum(), 'same'); d[f < 150] = 0; x = sg.fftconvolve(x, sg.firwin2(4097, f / (SR / 2), 10 ** (-d / 20)), 'same')
    return x * 10 ** ((EDB - aw(x)) / 20), np.array(T), np.array(F), J
def even(c):
    n, db, rate, i, a, d, h, l, to = c; x = load(i)
    if to: y = hp(lp(x, l), h, 4)[int(a * SR):int(to * SR)]; e = np.log(np.sqrt((y[:len(y) // 441 * 441].reshape(-1, 441) ** 2).mean(1)) + 1e-6); m = int(d * 100); a += min(range(0, max(1, len(e) - m), 5), key=lambda q: np.percentile(e[q:q + m], 99) - np.percentile(e[q:q + m], 3) + e[q:q + m].std()) / 100
    x = x[int(max(0, a - 1) * SR):int((a + d + 1) * SR)]; x = hp(lp(np.pad(x, 2000), l), h, 4)[2000:-2000]; o = int(min(a, 1) * SR); x = x[o:o + int(d * SR)]; e = np.sqrt(sg.sosfiltfilt(sg.butter(1, 3, 'low', fs=SR, output='sos'), x * x).clip(1e-9)); x = x * (np.median(e) / e) ** .8; x = np.tanh(x / x.std() * .5)
    return x * 10 ** ((db - aw(x)) / 20)
STEPN = 384      # a steady sound may be entered every so many samples
if __name__ == '__main__':
    SRC = sys.argv[1]; H = ['/* GENERATED by assets/make_clips.py from recordings (all Creative Commons 0, freesound.org; design/SOURCES.md). IMA ADPCM, low half of each byte first. */',
        'typedef struct { const uint8_t *d; uint32_t n; float rate, gain; int8_t ix; } Clip;', 'typedef struct { uint32_t at; int16_t p; uint8_t ix, hz; } Place;      /* a place to start: the decoder as it stands there; for the engine also its firings a second, times 5 */', 'typedef struct { Clip c; const Place *m; int n, join; } Bank;']; T = []; tot = 0
    def arr(n, b): H.append('static const uint8_t %s_d[%d] = {%s};' % (n, len(b), ','.join(map(str, b))))
    def chk(n, z, rate):
        if len(sys.argv) > 2: w = wave.open(os.path.join(sys.argv[2], n + '.wav'), 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate); w.writeframes((z * 32767).clip(-32767, 32767).astype('<i2').tobytes()); w.close()
    ids = []; tab = []; q = 0
    for n, db, rate, gap, vary, takes in C:
        tab.append('    { %d, %d, %.2ff, %.1ff },      /* %s */' % (q, len(takes), gap, vary, n)); ids.append('S_' + n.upper())
        for k, (i, at, d, o) in enumerate(takes):
            b, z, pk, ix, st, y = pack(cut(i, at, d, db, **o), rate); nm = '%s%d' % (n, k); arr(nm, b); chk(nm, z, rate); T.append('    { %s_d, %d, %.6ff, %.4ff, %d },' % (nm, len(b) * 2, rate / 22050, pk * 32768 / 32000, ix)); tot += len(b); q += 1
    print('single sounds', tot); BT = []; bid = []
    x, t, f, J = engine(); at = np.round(t * ER).astype(int); b, z, pk, ix, st, y = pack(x, ER, at); arr('engine', b); chk('engine', z, ER); tot += len(b) + 8 * len(at); join = int((t < J[0]).sum())
    H.append('static const Place engine_m[%d] = {%s};' % (len(at), ','.join('{%d,%d,%d,%d}' % (a, st[a][0], st[a][1], round(h * 5)) for a, h in zip(at, f)))); BT.append('    { { engine_d, %d, %.6ff, %.4ff, %d }, engine_m, %d, %d },' % (len(b) * 2, ER / 22050, pk * 32768 / 32000, ix, len(at), join)); bid.append('B_ENGINE')
    for c in B:
        n, db, rate = c[:3]; x = even(c); N = len(x) * rate // SR; at = np.arange(0, N - 64, STEPN); b, z, pk, ix, st, y = pack(x, rate, at); arr(n, b); chk('s_' + n, z, rate); tot += len(b) + 8 * len(at); H.append('static const Place %s_m[%d] = {%s};' % (n, len(at), ','.join('{%d,%d,%d,0}' % (a, *st[a]) for a in at)))
        BT.append('    { { %s_d, %d, %.6ff, %.4ff, %d }, %s_m, %d, 0 },' % (n, len(b) * 2, rate / 22050, pk * 32768 / 32000, ix, n, len(at))); bid.append('B_' + n.upper())
    H += ['enum { ' + ', '.join(ids) + ', S_COUNT_ };', '/* first take, how many, the least time before it is heard again, how much the pitch varies in semitones */', 'static const struct { uint8_t at, n; float gap, vary; } SND[S_COUNT_] = {'] + tab + ['};', 'static const Clip CLIP[%d] = {' % q] + T + ['};', 'enum { ' + ', '.join(bid) + ' };', 'static const Bank BANK[%d] = {' % len(BT)] + BT + ['};']
    open(os.path.join(HERE, '..', 'src', 'clips.h'), 'w').write('\n'.join(H) + '\n'); print('all', tot, 'bytes')
