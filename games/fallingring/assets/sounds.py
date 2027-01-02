#!/usr/bin/env python3
"""The Falling Ring's sounds, cut from real recordings. All Creative Commons 0 (free for any use), https://freesound.org/s/NUMBER/ ; the recordings are kept in a folder of their own.
sounds.py FOLDER            writes src/clips.h from the picks (IMA ADPCM)
sounds.py FOLDER page OUT   the listening page: every choice, as it sounds in the hall"""
import os, sys, wave, subprocess, base64, json, numpy as np
from scipy import signal as sg
SRC = sys.argv[1]; HERE = os.path.dirname(os.path.abspath(__file__)); SR = 44100
def load(i): w = wave.open(os.path.join(SRC, '%d.wav' % i)); return np.frombuffer(w.readframes(w.getnframes()), '<i2') / 32768.
def lp(x, f, o=4): return sg.sosfilt(sg.butter(o, f, 'low', fs=SR, output='sos'), x)
def hp(x, f, o=2): return sg.sosfilt(sg.butter(o, f, 'high', fs=SR, output='sos'), x)
def bp(x, a, b): return sg.sosfilt(sg.butter(2, [a, b], 'band', fs=SR, output='sos'), x)
def aw(x):
    m = max(len(x), SR // 2); F = np.fft.rfft(np.pad(x, (0, m - len(x)))); f2 = (np.fft.rfftfreq(m, 1 / SR) + 1e-3) ** 2; A = 1.26 * (12194 ** 2 * f2 * f2) / ((f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194 ** 2)); y = np.fft.irfft(F * A, m); n = SR // 5; return 10 * np.log10(np.convolve(y * y, np.ones(n) / n, 'valid').max() + 1e-12)
def quiet(x, n=1024):      # the recording's hiss, learnt from its quietest moments, taken out of the rest
    f, t, Z = sg.stft(x, SR, nperseg=n, noverlap=n * 3 // 4); M = np.abs(Z); e = M[20:].sum(0); ok = e > e.max() * 1e-5; q = np.where(ok & (e <= np.percentile(e[ok], 20)))[0]; N = M[:, q].mean(1)[:, None]; G = np.clip((M - 2.6 * N) / (M + 1e-9), .03, 1); G = (G + np.roll(G, 1, 1) + np.roll(G, -1, 1)) / 3; return sg.istft(Z * G, SR, nperseg=n, noverlap=n * 3 // 4)[1]
def cut(i, at, d, db, top=8000, semi=0, fade=.45, low=45, body=.55, clean=0):
    x = quiet(load(i)) if clean else load(i); k = 2 ** (semi / 12); a = max(0, int((at - .004) * SR)); x = x[a:a + int(d * k * SR) + 1].copy()
    if semi: x = np.interp(np.arange(0, len(x) - 1, k), np.arange(len(x)), x)
    n = len(x); x -= x.mean(); x[:88] *= np.linspace(0, 1, 88); m = int(n * fade); x[-m:] *= (.5 + .5 * np.cos(np.linspace(0, np.pi, m))) ** 1.5
    x = hp(lp(np.pad(x, (0, 1000)), min(top, 10500)), low); lo = lp(x, 170, 2); p = np.abs(lo).max() + 1e-9; x = x + body * bp(np.tanh(lo / p * 4) * p, 170, 620); x = x * 10 ** ((db - aw(x)) / 20); pk = np.abs(x).max()      # what lies too low for a small speaker is heard through its overtones
    return x if pk < .95 else np.tanh(x / pk * 1.6) * .95 / np.tanh(1.6)
# moment: [what, how it is played on the page, loudness, {letter: (recording, name, [(from, seconds)...], more)}, pick]. Nobody has chosen among these yet
S = {
 'nail': ['Nail gun: one shot', 'walk', -19, {
   'A': (362329, 'nail gun, round and heavy', [(0, .36)], {}), 'B': (131304, 'air nailer', [(.22, .5)], {}), 'C': (233634, 'nail going in, sharp', [(.21, .4)], {})}, 'A'],
 'rail': ['Rail gun: one shot', 'slow', -14, {
   'A': (155790, 'a ship rail gun', [(0, 1.5)], {}), 'B': (162260, 'rail gun, very loud', [(.01, 1.7)], {}), 'C': (341666, 'a great electric discharge', [(0, 1.4)], {})}, 'B'],
 'acid': ['Acid thrower: one shot', 'slow', -19, {
   'A': (445109, 'thick splat', [(0, .4)], {}), 'B': (447929, 'wet and slippery', [(.1, .6)], {}), 'C': (433839, 'slime', [(.12, .45)], {})}, 'A'],
 'burst': ['Acid lands and eats', 'slow', -20, {
   'A': (202094, 'acid bubbling', [(.18, .9)], {}), 'B': (436791, 'short sizzle', [(0, .55)], {}), 'C': (234124, 'long sizzle', [(.04, .9)], {'top': 6000})}, 'B'],
 'ping': ['A nail hits metal', 'walk', -29, {
   'A': (267893, 'bullet on metal', [(.24, .5)], {}), 'B': (812592, 'a clang', [(.16, .33)], {}), 'C': (220179, 'a light ting', [(0, .4)], {})}, 'A'],
 'step': ['Your boots on the deck', 'walk', -30, {
   'A': (834029, 'boots on metal', [(.03, .38), (.6, .38), (1.11, .38), (2.19, .38), (3.27, .38)], {}), 'B': (786977, 'on a grating', [(2.68, .4), (4.28, .4), (5.35, .4), (6.47, .4)], {}), 'C': (778437, 'light boot on hollow metal', [(.31, .38)], {})}, 'A'],
 'saw': ['The breacher swings the saw', 'slow', -17, {
   'A': (267636, 'saw cutting', [(.3, .8)], {}), 'B': (707512, 'circular saw', [(.3, .8)], {}), 'C': (705205, 'short saw', [(0, .4)], {})}, 'A'],
 'rough': ['The breacher has seen you', 'one', -19, {
   'A': (752374, 'a growl', [(0, 1.2)], {}), 'B': (262431, 'a deep growl', [(.48, 1.2)], {'semi': 4, 'body': 3, 'low': 90})}, 'A'],
 'legs': ['The spindle walking', 'flick', -31, {
   'A': (337865, 'metal click', [(.01, .2)], {}), 'B': (478196, 'sharper click', [(.02, .2)], {})}, 'B'],
 'bolt': ['The spindle shoots', 'slow', -20, {
   'A': (581176, 'plasma blast', [(0, .55)], {}), 'B': (567308, 'plasma cannon', [(0, 1.1)], {'body': 2, 'low': 80})}, 'A'],
 'bulk': ['The hulk has seen you', 'one', -18, {
   'A': (435149, 'a deep groan', [(.14, 1.9)], {'semi': 2, 'body': 1.5}), 'B': (344903, 'deep growl', [(.22, 1.7)], {'semi': 6, 'body': 3, 'low': 90}), 'C': (262430, 'grunt', [(.1, .65)], {'clean': 1})}, 'A'],
 'lob': ['The hulk fires', 'slow', -18, {
   'A': (441373, 'heavy gun', [(0, .48)], {}), 'B': (151713, 'pipe cannon', [(.05, .55)], {})}, 'B'],
 'fall': ['One of them falls', 'slow', -19, {
   'A': (703248, 'metal coming down', [(.02, 1.5)], {}), 'B': (589621, 'a robot falls over', [(.01, 1.8)], {}), 'C': (685521, 'robot falling', [(1.12, 1.2)], {})}, 'A'],
 'pain': ['You are hit', 'slow', -19, {
   'A': (413186, 'short', [(0, .4)], {}), 'B': (464486, 'harder', [(.09, .5)], {}), 'C': (790832, 'quick', [(.13, .5)], {})}, 'B'],
 'swap': ['Another gun', 'slow', -26, {
   'A': (528544, 'round into the chamber', [(.2, .48)], {}), 'B': (645778, 'arming', [(.22, .8)], {})}, 'A'],
 'break': ['Breaker: one shot', 'slow', -14, {
   'A': (427595, 'a shotgun', [(.045, .85)], {}), 'B': (163455, 'shorter shotgun', [(0, .6)], {}), 'C': (418435, 'shotgun, a shell falls', [(.18, .8)], {})}, 'A'],
 'arc': ['Arc lamp: lightning', 'walk', -22, {
   'A': (853286, 'a great spark', [(.02, .35), (.35, .35)], {}), 'B': (536741, 'a zap', [(.02, .35)], {}), 'C': (582631, 'long crackle', [(.09, .32), (.24, .32)], {})}, 'C'],
 'stone': ['You take a crystal', 'slow', -20, {
   'A': (148103, 'crystal, struck softly', [(0, 1.5)], {}), 'B': (573157, 'two wine glasses', [(0, 1.5)], {}), 'C': (178178, 'a deep glass', [(0, 1.5)], {}), 'D': (614832, 'a small crystal bell', [(0, .9)], {})}, 'D'],
 'med': ['You take medicine', 'slow', -22, {
   'A': (531499, 'a bag opens', [(0, .6)], {}), 'B': (530485, 'another bag', [(0, .6)], {}), 'C': (252256, 'velcro', [(.03, .5)], {})}, 'C'],
 'lift': ['The lift opens', 'one', -18, {
   'A': (161228, 'a large lift door', [(0, 3)], {}), 'B': (425090, 'a door under pressure', [(0, 1.4)], {}), 'C': (432495, 'lift door', [(1.58, 1.6)], {})}, 'B'],
 'hum': ['The station, all the time', 'loop', -36, {
   'A': (452999, 'a dark drone', [(8, 7)], {'body': 2.5, 'top': 3000}), 'B': (453460, 'pumps and hums', [(20, 7)], {'body': 2.5, 'top': 3000}), 'C': (883450, 'lava', [(8, 7)], {'body': 2, 'top': 3000})}, 'B'],
}
for v in S.values():
    for k in [k for k, c in v[3].items() if c[2] == [(0, 0)]]: del v[3][k]
def clips(m, k): _, _, db, C, _ = S[m]; i, _, T, more = C[k]; more = dict(more, fade=.002) if m == 'hum' else more; return [cut(i, a, d, db, **more) for a, d in T]
def play(how, c, seed=3):
    R = np.random.default_rng(seed); gap = dict(walk=.52, flick=.0, turn=.42, one=0, slow=.85, loop=0)[how]; x = np.zeros(int(SR * 6.5)); n = dict(walk=9, flick=9, turn=6, one=1, slow=5, loop=1)[how]; t = .1; last = -1
    if how == 'loop': y = c[0]; m = SR // 2; out = np.tile(np.concatenate([y[m:-m], y[-m:] * np.sqrt(np.linspace(1, 0, m)) + y[:m] * np.sqrt(np.linspace(0, 1, m))]), 4)[:len(x)]; return out
    for j in range(n):
        q = int(R.integers(len(c)));
        if q == last: q = (q + 1) % len(c)
        last = q; y = c[q] * R.uniform(.8, 1); s = R.uniform(.96, 1.04); y = np.interp(np.arange(0, len(y) - 1, s), np.arange(len(y)), y); a = int(t * SR); e = min(len(x), a + len(y)); x[a:e] += y[:e - a]; t += gap if gap else R.choice([.09, .14, .3, 1.1])
        if t > 5.5: break
    return x
def hall(x, wet): x = sg.resample_poly(x, 1, 2); r = subprocess.run([os.path.join(HERE, '..', 'build', 'hall')], input=(x * 32767).astype('<f4').tobytes(), capture_output=True).stdout; y = np.frombuffer(r, '<f4') / 32767; return x + y * wet
def mp3(y): r = subprocess.run(['ffmpeg', '-v', 'error', '-f', 's16le', '-ar', '22050', '-ac', '1', '-i', '-', '-b:a', '80k', '-f', 'mp3', '-'], input=(np.clip(y, -1, 1) * 32767).astype('<i2').tobytes(), capture_output=True).stdout; return base64.b64encode(r).decode()
WET = dict(hum=0)
if __name__ == '__main__' and len(sys.argv) > 2:
    from concurrent.futures import ThreadPoolExecutor
    def one(a): m, k = a; c = clips(m, k); return a, mp3(hall(play(S[m][1], c) * (2.2 if m == 'hum' else 1), WET.get(m, .3))) if c else ''
    with ThreadPoolExecutor(8) as P: D = dict(P.map(one, [(m, k) for m in S for k in S[m][3]]))
    old = {f[:-4]: mp3(np.frombuffer(open(os.path.join(sys.argv[4], f), 'rb').read(), '<i2') / 32768.) for f in os.listdir(sys.argv[4]) if f.endswith('.raw')} if len(sys.argv) > 4 else {}
    h = ['<!DOCTYPE html><meta charset=utf-8><title>The Falling Ring sounds</title><style>body{font:16px/1.5 sans-serif;background:#0c191d;color:#e4f2ef;max-width:820px;margin:30px auto;padding:0 16px}h2{font-size:18px;margin:26px 0 6px;color:#7fd8d8}.r{display:flex;gap:10px;align-items:center;padding:5px 8px;border-radius:6px}.r:hover{background:#15282e}audio{height:32px;width:260px}label{flex:1}.p{color:#8fe0a0}.o{color:#8a9c9c}textarea{width:100%;height:90px;background:#15282e;color:#fff;border:0;padding:10px}button{font-size:16px;padding:8px 16px;margin:12px 0}</style><h1>After Hours: choose the sounds</h1><p>All of these are real recordings, heard in a tiled hall as the game will play them. My pick is ticked and is what goes into the game unless you choose another. Headphones or a small speaker both tell you something.</p>']
    for n, (m, v) in enumerate(S.items(), 1):
        h.append('<h2>%d. %s</h2>' % (n, v[0]))
        for k, c in v[3].items(): h.append('<div class=r><label><input type=radio name=%s value=%d%s %s> %d%s. %s %s</label>%s</div>' % (m, n, k, 'checked' if k == v[4] else '', n, k, c[1], '<span class=p>my pick</span>' if k == v[4] else '', '<audio controls preload=none src="data:audio/mpeg;base64,%s"></audio>' % D[m, k] if D[m, k] else ''))
        h.append('<div class=r><label><input type=radio name=%s value=%dX> none of these, look for others</label></div>' % (m, n))
        if m in old: h.append('<div class="r o"><label>the old one</label><audio controls preload=none src="data:audio/mpeg;base64,%s"></audio></div>' % old[m])
    h.append('<button onclick="t.value=[...document.querySelectorAll(\'input:checked\')].map(i=>i.value).join(\' \');t.select();document.execCommand(\'copy\')">Copy my choices</button><textarea id=t></textarea>'); open(sys.argv[3], 'w').write('\n'.join(h)); print('page', os.path.getsize(sys.argv[3]))
STEP = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
def adpcm(x, ix, p=0):
    x = np.pad(x, (0, len(x) & 1)); out = bytearray(len(x) // 2); err = 0.
    for n, v in enumerate(x):
        s = STEP[ix]; d = int(v) - p; c = 0
        if d < 0: c = 8; d = -d
        e = s >> 3
        for b, h in ((4, s), (2, s >> 1), (1, s >> 2)):
            if d >= h: c |= b; d -= h; e += h
        p = max(-32768, min(32767, p - e if c & 8 else p + e)); ix = max(0, min(88, ix + (-1, -1, -1, -1, 2, 4, 6, 8)[c & 7])); out[n >> 1] |= c << 4 * (n & 1); err += (p - v) ** 2
    return out, err, p, ix
if __name__ == '__main__' and len(sys.argv) == 2:
    H = ['/* written by assets/sounds.py from recordings (Creative Commons 0, freesound.org; their numbers are in that script). IMA ADPCM, low half of each byte first */', 'typedef struct { const uint8_t *d; uint32_t n; float rate, gain; int16_t p; int8_t ix; } Clip;']; T = []; tot = 0
    for m, v in S.items():
        rate = 11025 if m in ('hum', 'bulk', 'rough') else 22050; L = []
        for q, x in enumerate(clips(m, v[4])):
            if m == 'hum': n = SR // 2; x = np.concatenate([x[n:-n], x[-n:] * np.sqrt(np.linspace(1, 0, n)) + x[:n] * np.sqrt(np.linspace(0, 1, n))])
            y = sg.resample_poly(np.concatenate([x] * 3) if m == 'hum' else x, 1, SR // rate); y = y[len(y) // 3:2 * len(y) // 3] if m == 'hum' else y
            pk = np.abs(y).max(); y = np.round(y / pk * 32000); ix0, p0 = min(range(0, 88, 4), key=lambda i: adpcm(y[:1200], i)[1]), 0
            if m == 'hum': _, _, p0, ix0 = adpcm(y, ix0)      # goes round without a seam
            b, err, _, _ = adpcm(y, ix0, p0); tot += len(b); H.append('static const uint8_t %s%d_d[%d] = {%s};' % (m, q, len(b), ','.join(map(str, b)))); L.append('{ %s%d_d, %d, %.5ff, %.5ff, %d, %d }' % (m, q, len(b) * 2, rate / 22050, pk * 32768 / 32000, p0, ix0)); print('%-7s %.2f s %6d bytes, error %.0f dB' % (m, len(y) / rate, len(b), 10 * np.log10(err / (y ** 2).sum())))
        T.append('static const Clip c_%s[%d] = { %s };' % (m, len(L), ', '.join(L))); T.append('enum { N_%s = %d };' % (m.upper(), len(L)))
    open(os.path.join(HERE, '..', 'src', 'clips.h'), 'w').write('\n'.join(H + T) + '\n'); print('all', tot, 'bytes')
