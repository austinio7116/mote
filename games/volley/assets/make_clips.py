#!/usr/bin/env python3
"""Volley's recorded sounds: cuts them out of the recordings, cleans, trims and levels them, and writes assets/<name>.wav (8 bit), which `mote bake` turns into headers.
Every recording is Creative Commons 0 (free for any use, no credit needed), from freesound.org; kept in a folder of their own, not here:
  serves1 662265, serves3 662266   bounceD 788264, bounceF 394355
  ohA 619007 (mrrap4food)   oohB 324890   oohC 264499   volleycrowd 490341
usage: make_clips.py FOLDER"""
import os, sys, wave
import numpy as np
SRC = sys.argv[1]; HERE = os.path.dirname(os.path.abspath(__file__)); SR = 44100
def load(f):
    w = wave.open(os.path.join(SRC, f + '.wav')); return np.frombuffer(w.readframes(w.getnframes()), np.int16) / 32768.
def band(x, lo, hi, soft=.15):
    """keeps lo..hi Hz, with gentle edges"""
    F = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR) + 1e-9; g = 1 / (1 + (lo / f) ** 6) * 1 / (1 + (f / hi) ** 8); return np.fft.irfft(F * g, len(x))
def clip(name, src, at, secs, lo=110, hi=9000, rate=22050, lead=.002, fade=.55, level=1, body=0):
    """at: where the sound begins; fade: from which part of its length it dies away; body: more of what lies under 700 Hz"""
    x = load(src); a = int((at - .06) * SR); x = band(x[max(0, a):a + int((secs + .2) * SR)], lo, hi)
    if body: x = x + body * band(x, 90, 700)
    e = np.abs(x[:int(.16 * SR)]); s = int(np.nonzero(e > .16 * e.max())[0][0]) if secs < .6 else int(.06 * SR); s = max(0, s - int(lead * SR)); x = x[s:s + int(secs * SR)].copy()
    n = len(x); k = int(lead * SR); x[:k] *= np.linspace(0, 1, k); t = np.linspace(0, 1, n); x *= np.where(t < fade, 1, .5 + .5 * np.cos(np.pi * np.clip((t - fade) / (1 - fade), 0, 1)))
    x = np.interp(np.arange(0, n, SR / rate), np.arange(n), band(x, 1, rate * .45)); x = np.tanh(x / np.abs(x).max() * 1.25) / np.tanh(1.25) * level
    q = np.clip(np.round(x * 126), -127, 127); w = wave.open(os.path.join(HERE, name + '.wav'), 'wb'); w.setnchannels(1); w.setsampwidth(1); w.setframerate(rate); w.writeframes((q + 128).astype(np.uint8).tobytes()); w.close()
    print('%-9s %.2f s  %5d bytes' % (name, len(q) / rate, len(q)))
def even(names, rms=.2):
    """all to the same loudness, as in the page the sounds were chosen from"""
    X = []
    for n in names: w = wave.open(os.path.join(HERE, n + '.wav')); X.append(np.frombuffer(w.readframes(w.getnframes()), np.uint8).astype(float) / 128 - 1)
    G = [rms / np.sqrt((x[:1300] ** 2).mean()) for x in X]; k = min(1, min(.98 / (np.abs(x).max() * g) for x, g in zip(X, G)))
    for n, x, g in zip(names, X, G): w = wave.open(os.path.join(HERE, n + '.wav'), 'wb'); w.setnchannels(1); w.setsampwidth(1); w.setframerate(22050); w.writeframes(np.clip(np.round(x * g * k * 127) + 128, 1, 255).astype(np.uint8).tobytes()); w.close()
    print(names[0][:-1], 'levelled to', round(rms * k, 3))
# racket on ball: numbers 11 to 16 of the page (design/sound_chooser.py)
for i, (f, t) in enumerate((('serves1', .913), ('serves1', 2.604), ('serves1', 1.681), ('serves1', 4.53), ('serves1', 3.657), ('serves3', .105))): clip('hit%d' % (i + 1), f, t, .13, fade=.3, body=.3)
# ball on the ground: B2 and B3
clip('hard1', 'bounceF', 3.05, .09, fade=.4); clip('hard2', 'bounceD', .64, .09, fade=.4)
even(['hit%d' % i for i in range(1, 7)]); even(['hard1', 'hard2'])
# the crowd
clip('ohh1', 'ohA', .34, 2.1, lo=140, hi=4500, rate=11025, lead=.05, fade=.55); clip('ohh2', 'oohB', 1.05, 2.4, lo=140, hi=4500, rate=11025, lead=.12, fade=.6)
clip('claps', 'volleycrowd', 20.6, 3.6, lo=200, hi=5000, rate=11025, lead=.08, fade=.98)
clip('yeah', 'oohC', 2.25, 1.8, lo=160, hi=4800, rate=11025, lead=.06, fade=.5)
def murmur(name='crowdlow', src='~/thumby-color/ambience_work/dl/850562.wav', at=18.0, secs=6.2):
    """the stands between points: an audience before a play (freesound 850562, CC0), low and even, 11025 a second. The game melts its end into its beginning"""
    w = wave.open(os.path.expanduser(src)); x = np.frombuffer(w.readframes(w.getnframes()), np.int16) / 32768.; r = w.getframerate(); x = x[int(at * r):int((at + secs) * r)]
    F = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / r) + 1e-9; x = np.fft.irfft(F / (1 + (150 / f) ** 6) / (1 + (f / 2600) ** 6), len(x))
    n = int(r * .8); e = np.sqrt(np.convolve(np.pad(x ** 2, n // 2, 'reflect'), np.ones(n) / n, 'same')[n // 2:n // 2 + len(x)]); x = x / e; x = np.interp(np.arange(0, len(x), r / 11025), np.arange(len(x)), x); x = np.tanh(x * .30) * .98
    q = np.clip(np.round(x * 127), -127, 127); w = wave.open(os.path.join(HERE, name + '.wav'), 'wb'); w.setnchannels(1); w.setsampwidth(1); w.setframerate(11025); w.writeframes((q + 128).astype(np.uint8).tobytes()); w.close(); print(name, len(q), 'bytes, loudness', round(float(np.sqrt((q / 127) ** 2).mean()), 3))
if __name__ == '__main__' and len(sys.argv) > 2 and sys.argv[2] == 'murmur': murmur()
