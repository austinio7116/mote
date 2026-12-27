#!/usr/bin/env python3
"""Volley's sounds, in plain units, written as assets/<name>.sfx (then `mote bake`; they open in the Studio's Audio tab). How they are laid over each other is in src/sounds.inc.
Racket on ball, the ball on the ground and the crowd are recordings (assets/make_clips.py); these are the rest: shoes, net, air for the tricks, small clear notes for good news. Nothing that repeats has a note in it."""
import os
HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets'); STEPS = 352800.
root = lambda v, p: (abs(v) ** (1 / p)) * (1 if v >= 0 else -1)
def make(name, wave, hz, attack=0, hold=0, fall=.1, punch=0, slide=0, bend=0, stop=0, lp=0, lpmove=0, q=0, hp=0, hpmove=0, wob=0, wobhz=0, duty=0, echo=None, jump=0, jumpat=0):
    """hz; attack/hold/fall in seconds; slide in octaves a second; stop: the pitch it may not go under; lp/hp: filters in Hz; lpmove: octaves a second; wob: vibrato depth 0..1"""
    f = lambda h: root(max(h * 100 / STEPS - .001, 0), 2); t = lambda s: root(s / 2.2676, 2)
    if echo is None: echo = .435 * STEPS / hz if wave == 2 and .435 * STEPS / hz < 511 else 2.1      # a sine is mixed with an echo of itself: this far off it neither doubles nor cancels
    ramp = root(slide * .6931 / 441, 3); lpf = root(10 * (lp / 56150.) ** 2, 3) if lp else 1
    lr = lpmove * 2 * .6931 / (352800 * .0001) if lp else 0; hr = hpmove * .6931 / (352800 * .0003)
    v = dict(wave=[wave], freq=[f(hz), f(stop) if stop else 0, ramp, bend], duty=[duty, 0], vib=[wob * 2, root(wobhz * 2 * 3.14159 / 44100 / .01, 2)] if wob else [0, 0], env=[t(attack), t(hold), punch, t(fall)], lpf=[min(lpf, 1), lr, q], hpf=[root(hp / 5615., 2), hr], pha=[root(echo / 1020, 2), 0], arp=[root(1 - ((jumpat * 44100 - 32) / 20000) ** .5, 1) if jump else 0, jump])
    open(os.path.join(HERE, name + '.sfx'), 'w').write(f'# volley: {name}\n' + ''.join(k + ' ' + ' '.join('%.5g' % x for x in a) + '\n' for k, a in v.items()))
SQ, SAW, SINE, NOISE = 0, 1, 2, 3
if __name__ == '__main__':
    # strings and frame
    make('whoosh', NOISE, 7000, .05, .015, .10, lp=1500, lpmove=7, q=.4, hp=500)
    # the ball on the ground
    make('puff', NOISE, 5000, .002, .012, .075, lp=1300, hp=260)
    make('grit', NOISE, 8000, .004, .02, .06, hp=3000)
    # shoes
    make('step', NOISE, 2400, .002, .004, .028, lp=900, hp=180)
    make('skid', NOISE, 6500, .03, .10, .2, lp=3300, lpmove=-2, hp=900)
    # net
    make('tape', NOISE, 330, 0, .012, .07, lp=2000, q=.4, hp=260)
    make('mesh', NOISE, 700, .01, .05, .16, lp=3000, hp=900, wob=.5, wobhz=24)
    # people
    make('murmur', NOISE, 5000, .9, .5, 1.1, lp=560, q=.35, hp=190)
    # the world between points
    make('bird', SINE, 2500, .006, .02, .05, slide=9)
    make('cricket', SQ, 3600, .01, .05, .03, lp=5200, hp=2600, wob=.25, wobhz=38)
    make('breeze', NOISE, 6000, .7, .4, 1.1, lp=700, lpmove=.8, q=.4, hp=240)
    # tricks
    make('charge', SAW, 190, .05, .10, .16, slide=5, lp=1500, lpmove=4, q=.4, hp=240)
    make('boing', SINE, 300, .002, .05, .20, slide=3.5, hp=150, wob=.10, wobhz=17)
    make('splash', NOISE, 6500, .004, .04, .28, lp=4600, lpmove=-6, hp=420, punch=.5)
    make('flutter', NOISE, 1200, .02, .10, .16, lp=2300, q=.3, hp=500, wob=.7, wobhz=14)
    make('blast', NOISE, 1600, 0, .05, .34, lp=2800, lpmove=-6, hp=100, punch=.6, slide=-1.5)
    make('bonk', SINE, 330, 0, .02, .16, slide=-2.5, stop=190, hp=140)
    make('frost', SINE, 1900, .002, .01, .20, slide=-.8)
    make('caw', SAW, 760, .01, .05, .08, slide=-3, lp=3000, q=.4, hp=700, wob=.12, wobhz=42)
    # good news, and pages
    make('note', SINE, 523.25, .002, .02, .26)                                              # C5; the others are the same at other pitches
    make('spark', SINE, 523.25 * 3, .001, .002, .09)
    make('peg', SINE, 640, .001, .005, .045, slide=-2)
    make('card', NOISE, 5200, .004, .010, .045, lp=3800, hp=1300)
    make('coin', SINE, 1560, 0, .012, .12, jump=.42, jumpat=.045)
    make('beat', SINE, 190, .002, .025, .10, slide=-4, stop=80, hp=110)
    make('flat', SINE, 294, .004, .05, .20, slide=-1.4, stop=180)
