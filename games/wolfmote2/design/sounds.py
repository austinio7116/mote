#!/usr/bin/env python3
"""The parts the game's sounds are layered from: writes assets/*.sfx (open them in the Studio's Audio tab to change them) and src/fire_rec.h.   python3 sounds.py
fire: design/fire_source_cc0.wav, "Fireball" by Julien Matthey, public domain (CC0), opengameart.org/content/fireball-1"""
import os, numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt, resample_poly
D = os.path.dirname(os.path.abspath(__file__)); A = D + '/../assets/'
F = ('wave', 'freq', 'duty', 'vib', 'env', 'lpf', 'hpf', 'pha', 'arp')
def sfx(name, note, wave, freq, env, lpf=(1, 0, 0), hpf=(0, 0), duty=(0, 0), vib=(0, 0), pha=(0, 0), arp=(0, 0)):
    if wave == 3 and pha == (0, 0): pha = (.0455, 0)      # without it noise buzzes at 344 a second
    v = dict(wave=(wave,), freq=freq, duty=duty, vib=vib, env=env, lpf=lpf, hpf=hpf, pha=pha, arp=arp); open(A + name + '.sfx', 'w').write('# Mote SFX recipe: %s\n' % note + ''.join('%s %s\n' % (k, ' '.join('%g' % x for x in v[k])) for k in F))
# guns
sfx('crack', 'the snap at the front of a shot', 3, (.62, 0, -.42, 0), (0, .035, .75, .15), hpf=(.10, 0))
sfx('body', 'the bark of a pistol', 3, (.30, 0, -.20, 0), (0, .10, .5, .24), lpf=(.46, -.12, .3))
sfx('boombody', 'the roar of a big gun', 3, (.235, 0, -.12, 0), (0, .17, .55, .37), lpf=(.40, -.08, .3))
sfx('punch', 'the push under a shot', 2, (.30, 0, -.44, 0), (0, .06, .4, .20), pha=(.12, 0))
sfx('echo', 'the shot coming back from the walls', 3, (.20, 0, -.05, 0), (.10, .10, 0, .44), lpf=(.27, -.04, .1))
sfx('rack', 'a slide or pump going home', 3, (.50, 0, 0, 0), (0, .02, .6, .10), lpf=(.8, 0, .55), hpf=(.24, 0))
sfx('clank', 'metal shutting', 0, (.43, 0, -.05, 0), (0, .03, .4, .15), lpf=(.62, 0, .6), duty=(.4, 0), arp=(.66, .2))
sfx('swish', 'the knife through the air', 3, (.42, 0, .16, 0), (.10, .05, 0, .16), lpf=(.55, .06, .4), hpf=(.2, 0))
# hits
sfx('smack', 'a bullet into a man', 3, (.36, 0, -.34, 0), (0, .04, .5, .16), lpf=(.44, -.2, .3))
sfx('stone', 'a bullet into stone', 3, (.72, 0, -.24, 0), (0, .015, .5, .13), lpf=(.86, -.1, .3), hpf=(.2, 0))
sfx('crash', 'wood or a pot breaking', 3, (.44, 0, -.10, 0), (0, .10, .6, .30), lpf=(.6, -.06, .4), hpf=(.08, 0), vib=(.5, .42))
sfx('grunt', 'a man hit', 1, (.262, 0, -.20, 0), (.05, .10, .3, .22), lpf=(.44, .02, .55), vib=(.12, .5))
sfx('groan', 'a man going down', 1, (.285, 0, -.17, 0), (.08, .22, .2, .42), lpf=(.42, -.05, .55), vib=(.10, .42))
sfx('lowgroan', 'one of the big ones going down', 1, (.205, 0, -.10, 0), (.08, .30, .2, .52), lpf=(.38, -.04, .5), vib=(.16, .36))
sfx('fall', 'a body reaching the floor', 3, (.20, 0, -.16, 0), (0, .06, .5, .24), lpf=(.30, -.08, .2))
sfx('shout', 'he has seen you', 1, (.29, .1, -.14, 0), (.03, .16, .35, .16), lpf=(.52, .04, .6), vib=(.08, .55), arp=(.42, -.18))
sfx('ouch', 'you are hit', 1, (.235, 0, -.15, 0), (.02, .10, .4, .24), lpf=(.46, -.03, .5), vib=(.08, .5))
# explosion
sfx('blast', 'the front of an explosion', 3, (.30, 0, -.14, 0), (0, .16, .8, .40), lpf=(.52, -.10, .25))
sfx('rumble', 'an explosion rolling away', 3, (.155, 0, -.03, 0), (.06, .34, .3, .66), lpf=(.30, -.02, .2))
# doors, steps, walls
sfx('grind', 'a heavy door going up', 3, (.17, 0, .04, 0), (.12, .40, 0, .30), lpf=(.30, .02, .45), vib=(.3, .34))
sfx('drag', 'stone sliding over stone', 3, (.145, 0, .01, 0), (.12, .72, 0, .42), lpf=(.27, 0, .4), vib=(.42, .30))
sfx('thud', 'something heavy stopping', 2, (.26, 0, -.30, 0), (0, .05, .5, .22), pha=(.14, 0))
sfx('footl', 'boot on stone', 3, (.25, 0, -.22, 0), (0, .02, .4, .10), lpf=(.36, -.1, .2))
sfx('footr', 'the other boot', 3, (.285, 0, -.24, 0), (0, .02, .4, .10), lpf=(.34, -.1, .2))
# picking up, menus: clean notes
def note(name, what, f, env, pha=None): p = 100 / (f * f + .001); sfx(name, what, 2, (f, 0, 0, 0), env, pha=((.435 * p / 1020) ** .5, 0))
note('ping1', 'a clean note', .46, (0, .04, .3, .22)); note('ping2', 'a third higher', .516, (0, .04, .3, .24)); note('ping3', 'a fifth higher', .563, (0, .05, .3, .34)); note('ping4', 'the octave', .651, (0, .05, .3, .42))
sfx('tick', 'moving in a menu', 2, (.50, 0, 0, 0), (0, .015, .3, .09), pha=(.045, 0)); sfx('nope', 'locked', 0, (.235, 0, 0, 0), (0, .08, .2, .12), lpf=(.42, 0, .3), duty=(.2, 0))
r, a = wavfile.read(D + '/fire_source_cc0.wav'); a = a.astype(float); a = a.mean(1) if a.ndim > 1 else a; R = 11025; a = resample_poly(a, R, r); n = int(.46 * R); E = np.cumsum(a * a); s = int(np.argmax(E[n:] - E[:-n])); b = a[max(0, s - int(.03 * R)):][:n]; b = sosfilt(butter(2, [90, 4400], 'band', fs=R, output='sos'), b); t = np.arange(n) / R; b *= np.minimum(1, t / .012) * np.exp(-np.maximum(0, t - .12) / .13) * np.minimum(1, (.46 - t) / .06); q = np.round(b / np.abs(b).max() * 122).astype(int)
open(D + '/../src/fire_rec.h', 'w').write('/* design/sounds.py: a real fireball (Julien Matthey, CC0), 8 bit, 11025 a second */\nstatic const int8_t fire_pcm[%d]={%s};\n' % (n, ','.join(map(str, q)))); print('fire', n, 'bytes')
