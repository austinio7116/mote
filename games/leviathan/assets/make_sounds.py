#!/usr/bin/env python3
"""Leviathan's sounds, shaped by hand in plain units and written as assets/<name>.sfx (then `mote bake`; they still open in the Studio's Audio tab).
How they are laid over each other is in src/sounds.inc. One small set of materials, used the same way everywhere:
  wood and bone: knocks    iron: hooks, anchors    skin: drums    water: anything lost to the sea    glass bells, all in D minor pentatonic: your side, choices, gifts"""
import os
HERE = os.path.dirname(os.path.abspath(__file__)); STEPS = 352800.
root = lambda v, p: (abs(v) ** (1 / p)) * (1 if v >= 0 else -1)
def make(name, wave, hz, attack=0, hold=0, fall=.1, punch=0, slide=0, bend=0, stop=0, lp=0, lpmove=0, q=0, hp=0, hpmove=0, wob=0, wobhz=0, duty=0, echo=None, jump=0, jumpat=0):
    """hz; attack/hold/fall in seconds; slide in octaves a second; stop: the pitch it may not go under; lp/hp: filters in Hz; lpmove: octaves a second; wob: vibrato depth 0..1"""
    f = lambda h: root(max(h * 100 / STEPS - .001, 0), 2); t = lambda s: root(s / 2.2676, 2)
    if echo is None: echo = .435 * STEPS / hz if wave == 2 and .435 * STEPS / hz < 511 else 2.1      # a sine is mixed with an echo of itself: this far off it neither doubles nor cancels
    ramp = root(slide * .6931 / 441, 3); lpf = root(10 * (lp / 56150.) ** 2, 3) if lp else 1
    lr = lpmove * 2 * .6931 / (352800 * .0001) if lp else 0; hr = hpmove * .6931 / (352800 * .0003)
    v = dict(wave=[wave], freq=[f(hz), f(stop) if stop else 0, ramp, bend], duty=[duty, 0], vib=[wob * 2, root(wobhz * 2 * 3.14159 / 44100 / .01, 2)] if wob else [0, 0], env=[t(attack), t(hold), punch, t(fall)], lpf=[min(lpf, 1), lr, q], hpf=[root(hp / 5615., 2), hr], pha=[root(echo / 1020, 2), 0], arp=[root(1 - ((jumpat * 44100 - 32) / 20000) ** .5, 1) if jump else 0, jump])
    open(os.path.join(HERE, name + '.sfx'), 'w').write(f'# leviathan: {name}\n' + ''.join(k + ' ' + ' '.join('%.5g' % x for x in a) + '\n' for k, a in v.items()))
SQ, SAW, SINE, NOISE = 0, 1, 2, 3
if __name__ == '__main__':
    # glass and bone, for the player's side
    make('bell', SINE, 587.33, .002, .01, .42)                          # D5; the others are the same bell at other pitches
    make('ting', SINE, 587.33 * 2.76, .001, 0, .07)                     # the edge of the bell
    make('peg', SINE, 587.33, .001, .008, .07)                          # a short wooden note, for choosing
    make('tick', NOISE, 2600, 0, .002, .016, lp=4200, hp=900)
    # wood, stone, bodies
    make('knock', SINE, 520, 0, .008, .055, slide=-9, stop=240)
    make('thump', SINE, 300, 0, .02, .13, slide=-9, stop=95, hp=240)
    make('smack', NOISE, 5200, 0, .008, .05, lp=2600, hp=350, punch=.4)
    make('crack', NOISE, 3000, 0, .012, .11, lp=3400, lpmove=-9, hp=500, punch=.5)
    make('rubble', NOISE, 90, 0, .06, .2, lp=2600, hp=500, wob=.5, wobhz=23)
    # iron
    make('iron', SINE, 830, .001, .01, .34)
    make('iron2', SINE, 830 * 1.51, .001, .004, .2)
    make('chain', NOISE, 420, 0, .05, .09, lp=5200, q=.6, hp=1500, wob=.6, wobhz=31)
    # drum
    make('skin', SINE, 360, 0, .03, .2, slide=-5, stop=150, hp=200)
    # air
    make('swish', NOISE, 7000, .05, .02, .11, lp=1500, lpmove=6, q=.5, hp=500)
    make('gust', NOISE, 7000, .14, .1, .4, lp=1100, lpmove=1.6, q=.6, hp=350)
    # water
    make('splash', NOISE, 6500, .004, .04, .34, lp=4800, lpmove=-5, hp=420, punch=.5)
    make('plop', SINE, 330, .002, .02, .1, slide=9, hp=150)
    make('drip', SINE, 700, .001, .012, .05, slide=10)
    make('surf', NOISE, 6500, .35, .25, .85, lp=1000, lpmove=1.3, q=.2, hp=260)
    # rope and timber under strain: a slow row of clicks through a hollow body, tightening
    make('creak', SAW, 46, .02, .2, .08, slide=1.6, lp=1250, q=.75, hp=420)
    # leaves
    make('rustle', NOISE, 700, .02, .05, .12, lp=6000, hp=1800, wob=.6, wobhz=26)
    make('sprout', SINE, 294, .01, .06, .1, slide=6, hp=120)
    # a voice that hums
    make('hum', SAW, 440, .06, .2, .34, lp=900, q=.1, hp=200, wob=.012, wobhz=5.5)
    # powder
    make('fuse', NOISE, 9000, .02, .1, .05, hp=3000)
    make('blast', NOISE, 1500, 0, .07, .5, lp=3000, lpmove=-4.5, hp=90, punch=.6, slide=-1.5)
    make('boom', SINE, 210, 0, .06, .4, slide=-3, stop=60, hp=120)
    # the drowned: low, rough and wet
    make('snarl', SAW, 105, .02, .1, .16, slide=-1.2, lp=1500, q=.5, hp=260, wob=.18, wobhz=34)
    make('claw', NOISE, 5200, .006, .02, .08, lp=5200, lpmove=-10, hp=1100)
    make('spit', NOISE, 4200, .004, .03, .14, lp=3600, lpmove=-8, q=.5, hp=600)
    make('gulp', SINE, 420, .004, .04, .07, slide=-7, stop=170, hp=180)
    make('gnash', NOISE, 260, 0, .012, .04, lp=2400, q=.5, hp=600)
    make('groan', SAW, 230, .02, .1, .3, slide=-2.4, lp=1100, q=.3, hp=260, wob=.03, wobhz=9)
    # the giants
    make('whale', SAW, 233, .12, .5, .7, slide=.45, lp=900, q=.4, hp=240, wob=.012, wobhz=4)
    make('whale2', SINE, 466, .2, .4, .8, slide=.45, wob=.012, wobhz=4, hp=300)
    make('stag', SAW, 175, .05, .4, .4, slide=.5, lp=1300, q=.45, hp=300, wob=.05, wobhz=27)
    make('stone', SAW, 58, .06, .5, .5, slide=-.25, lp=800, q=.6, hp=300)
    make('manta', SINE, 880, .12, .3, .6, slide=-.9, wob=.02, wobhz=7, hp=300)
    make('clack', SQ, 300, 0, .008, .05, lp=2200, q=.6, hp=500, slide=-6)
    make('land', SAW, 87, .3, .9, .9, slide=.12, lp=700, q=.35, hp=220, wob=.01, wobhz=3)
    make('quake', NOISE, 420, .1, .4, .8, lp=520, hp=110)
    # what a giant's back does under your feet
    make('heave', SAW, 38, .25, .45, .45, slide=.5, lp=620, lpmove=.8, q=.55, hp=170, wob=.05, wobhz=11)      # a hull-sized body leaning over
    make('slither', NOISE, 3000, .12, .3, .3, lp=1300, lpmove=1.2, hp=500, wob=.5, wobhz=17)                  # everything loose sliding across it
    make('throb', SINE, 150, 0, .05, .2, slide=-3, stop=62, hp=90)
    make('ripple', NOISE, 5200, .1, .1, .3, lp=900, lpmove=3, q=.6, hp=300)
    make('breath', NOISE, 5000, .3, .15, .7, lp=1500, lpmove=-2, hp=600)                                       # a blowhole, a sigh
    # the drowned and their leaders
    make('toll', SINE, 146.83, .002, .06, 1.5); make('toll2', SINE, 146.83 * 2.4, .001, .02, .7); make('toll3', SINE, 146.83 * 4.1, .001, 0, .25)      # a great cracked bell: its parts do not quite agree
    make('pipe', SINE, 698.46, .05, .16, .2, wob=.03, wobhz=8, hp=250, echo=0)
    make('blade', NOISE, 8800, .01, .03, .2, lp=5600, lpmove=-3, q=.75, hp=1900)
    make('rattle', NOISE, 640, 0, .1, .12, lp=3000, q=.6, hp=800, wob=.6, wobhz=19)
    make('snap', NOISE, 1800, 0, .006, .045, lp=2600, q=.7, hp=600, punch=.6)
    make('netting', NOISE, 6800, .07, .05, .14, lp=2300, lpmove=2, hp=700, wob=.4, wobhz=29)
    make('whistle', SINE, 1500, .02, .3, .05, slide=-2.6, stop=420, hp=200)                                    # something falling
    make('bellow', SAW, 92, .06, .22, .4, slide=-.7, lp=1000, lpmove=-1, q=.5, hp=220, wob=.09, wobhz=21)
    # the sea when nothing else is happening
    make('lap', NOISE, 5600, .55, .1, .9, lp=760, lpmove=.5, hp=240)
