"""Nova's sound effects, made with Mote's own synth (sfxr.py is the engine's generator ported line for line).

Every event has three options. An option is either ONE recipe (it ships as assets/<event>.sfx and streams
from ~88 bytes of flash) or several recipe notes layered and mixed (it ships as assets/<event>.wav, a baked
sample). Soft and pastel: sines, bells and plucks in major keys, filtered squares at most, nothing shrill.

  python3 gen_sfx.py <outdir>     one WAV an option, plus page data (sfx.json) for the audition page
  python3 gen_sfx.py --bake       writes the picks in PICK into games/nova/assets as .sfx / .wav
"""
import sfxr, math, os, sys, wave, json

R = sfxr.RATE
def hz(f): return math.sqrt(f / 3528.0)                      # recipe base_freq for f Hz
def note(n): return 440.0 * 2 ** ((n - 69) / 12.0)          # MIDI note -> Hz
def sec(t): return math.sqrt(max(0.0, t) * 0.441)          # an envelope stage of t seconds (the synth counts t^2 * 100000 steps at 44.1 kHz)
def env(a, s, d, p=0.0): return dict(env_attack=sec(a), env_sustain=sec(s), env_decay=sec(d), env_punch=p)
def glide(octaves_per_sec):                                 # freq_ramp for a steady glide, + up / - down
    o = octaves_per_sec; v = abs(o) * math.log(2) / 441.0
    return math.copysign(v ** (1 / 3.0), o)
def rec(**kw): return sfxr.recipe(**kw)
def ren(r): return sfxr.render(r)

def mix(parts):
    """[(offset s, samples, gain)] -> samples"""
    n = max(int(o * R) + len(x) for o, x, g in parts)
    out = [0.0] * n
    for o, x, g in parts:
        k = int(o * R)
        for i, v in enumerate(x): out[k + i] += v * g
    return out
def room(x, wet=0.16, size=1.0):
    """a small soft room (Schroeder): four combs into two all-passes, under the dry sound"""
    tail = int(0.7 * R * size); y = x + [0.0] * tail
    acc = [0.0] * len(y)
    for t, fb in ((0.0297, 0.78), (0.0371, 0.76), (0.0411, 0.74), (0.0437, 0.72)):
        d = int(R * t * size); buf = [0.0] * len(y)
        for i in range(len(y)):
            buf[i] = y[i] + (buf[i - d] * fb if i >= d else 0.0)
            acc[i] += buf[i] * 0.25
    for d, g in ((int(R * 0.005), 0.7), (int(R * 0.0017), 0.7)):
        out = [0.0] * len(acc)
        for i in range(len(acc)):
            xd = acc[i - d] if i >= d else 0.0; od = out[i - d] if i >= d else 0.0
            out[i] = -g * acc[i] + xd + g * od
        acc = out
    z = [y[i] + acc[i] * wet for i in range(len(y))]
    while z and abs(z[-1]) < 1e-4: z.pop()
    return z
def norm(x, peak=0.85):
    m = max(1e-9, max(abs(v) for v in x)); return [v / m * peak for v in x]

# ---- voices (each one recipe; layered ones mix several)
def bell(n, s=0.03, d=0.5, g=1.0):
    return [v * g for v in mix([(0, ren(rec(wave=2, base_freq=hz(note(n)), **env(0, s, d, 0.1))), 1.0),
                                (0, ren(rec(wave=2, base_freq=hz(note(n + 12)), **env(0, s * 0.5, d * 0.6))), 0.35),
                                (0, ren(rec(wave=2, base_freq=hz(note(n + 19)), **env(0, 0.01, d * 0.35))), 0.15)])]
def pluck(n, d=0.3, g=1.0, bright=0.55):
    return [v * g for v in mix([(0, ren(rec(wave=2, base_freq=hz(note(n)), **env(0, 0.01, d, 0.4))), 1.0),
                                (0, ren(rec(hpf_freq=0.1, wave=0, duty=0.2, base_freq=hz(note(n)), lpf_freq=bright, lpf_ramp=-0.4, **env(0, 0.005, d * 0.4))), 0.3)])]
def keys(n, s=0.06, d=0.4, g=1.0):
    return [v * g for v in mix([(0, ren(rec(wave=2, base_freq=hz(note(n)), **env(0, s, d, 0.2))), 1.0),
                                (0, ren(rec(hpf_freq=0.1, wave=0, duty=0.2, base_freq=hz(note(n)), lpf_freq=0.42, lpf_resonance=0.2, **env(0, s * 0.6, d * 0.5))), 0.3)])]
def puff(dur, lpf, g=1.0, ramp=0.0, hpf=0.0):
    return [v * g for v in ren(rec(wave=3, base_freq=0.55, lpf_freq=lpf, lpf_ramp=ramp, hpf_freq=hpf, **env(0, dur, dur * 1.2)))]
def am(x, rate, depth=1.0):                                 # a flutter: the level beating rate times a second
    return [v * (1 - depth * 0.5 * (1 + math.cos(2 * math.pi * rate * i / R))) for i, v in enumerate(x)]
def bubble(f, dur=0.035, g=1.0):                            # a water bubble: a short sine gliding up
    return [v * g for v in ren(rec(wave=2, base_freq=hz(f), freq_ramp=glide(9), **env(0, dur * 0.3, dur)))]
def run(notes, step, voice, **kw): return mix([(i * step, voice(n, **kw), 1.0) for i, n in enumerate(notes)])
def chord(notes, voice, **kw): return mix([(0, voice(n, **kw), 1.0 / len(notes) ** 0.5) for n in notes])

# ---- the events: name, what it is for, and three options (kind, samples or recipe, a few words on its character)
def S(r, words): return ('sfx', r, words)          # one recipe: streams, tiny
def W(x, words): return ('wav', x, words)          # layered: a baked sample

def boing(i):                                              # the picked bounce (A), the i-th of three, a third higher each
    return ren(rec(wave=2, base_freq=hz(note(60 + 4 * i)), freq_ramp=glide(1.3), vib_strength=0.35, vib_speed=0.42, **env(0, 0.12, 0.2)))
EV = []
def ev(key, title, what, group, opts): EV.append(dict(key=key, title=title, what=what, group=group, opts=opts))

G1, G2, G3, G4, G5 = 'Moving', 'The toadstool', 'Collecting', 'Baddies and hazards', 'Big moments and menus'

ev('jump', 'Jump', 'Every jump, so it must stay pleasant heard a hundred times.', G1, [
    S(rec(wave=2, base_freq=hz(300), freq_ramp=glide(2.7), **env(0, 0.06, 0.12)), 'a soft sine swoop up'),
    S(rec(hpf_freq=0.1, wave=0, duty=0.1, base_freq=hz(260), freq_ramp=glide(2.3), lpf_freq=0.6, lpf_resonance=0.3, **env(0, 0.05, 0.13)), 'a rounder, filtered square swoop, a touch of classic platformer'),
    W(room(mix([(0, ren(rec(wave=2, base_freq=hz(280), freq_ramp=glide(2.7), **env(0, 0.05, 0.12))), 1.0), (0.05, bell(91, 0.0, 0.16), 0.25)]), 0.1), 'the swoop with a tiny bell on top'),
])
ev('flap', 'Pom flaps', 'The extra lift in the air: Pom beating little wings. Round two.', G1, [
    W(mix([(0, puff(0.03, 0.62, 1.0, 0.3, 0.25), 0.9), (0.075, puff(0.03, 0.66, 1.0, 0.3, 0.25), 0.8)]), 'two airy fwips, brighter than before'),
    W(run([84, 86, 88], 0.045, pluck, d=0.1), 'a quick pip-pip-pip up'),
    W(am(puff(0.16, 0.6, 1.0, 0.0, 0.2), 28, 0.9), 'a real flutter: air beating fast'),
    W(am(ren(rec(wave=2, base_freq=hz(620), freq_ramp=glide(3), **env(0, 0.1, 0.08))), 24, 0.7), 'a rising note that flutters'),
    W(room(mix([(0, am(puff(0.14, 0.6, 1.0, 0.0, 0.2), 28, 0.9), 0.8), (0.04, bell(96, 0.0, 0.2), 0.3)]), 0.1), 'the flutter with a little bell'),
])
ev('land', 'Land', 'Feet back on the grass. Round two, kept higher so the small speaker plays it.', G1, [
    W(mix([(0, ren(rec(wave=2, base_freq=hz(420), freq_ramp=glide(-5), **env(0, 0.01, 0.05, 0.5))), 1.0), (0, puff(0.008, 0.7), 0.35)]), 'a soft pat'),
    S(rec(wave=3, base_freq=0.6, lpf_freq=0.65, hpf_freq=0.3, **env(0, 0.01, 0.05)), 'a light brush of grass'),
    W(pluck(67, d=0.12), 'a tiny low pluck: pom'),
    W(mix([(0, puff(0.02, 0.6, 1.0, -0.4), 0.7), (0, ren(rec(wave=2, base_freq=hz(520), freq_ramp=glide(-6), **env(0, 0.01, 0.06, 0.4))), 0.8)]), 'a squishy puff'),
    S(rec(wave=2, base_freq=hz(650), freq_ramp=glide(-7), **env(0, 0.005, 0.05, 0.6)), 'a light wooden tok'),
])
ev('splash', 'Into the pond', 'Stepping into the water: Nova wades, so it is gentle, not a dive. Round two.', G1, [
    W(mix([(0, puff(0.06, 0.7, 1.0, -0.35, 0.15), 0.8)] + [(0.03 + t, bubble(f), 0.4) for t, f in ((0.0, 520), (0.05, 700), (0.08, 610), (0.13, 840), (0.17, 760), (0.22, 980))]), 'a sploosh with a stream of bubbles'),
    W(mix([(0, ren(rec(wave=3, base_freq=0.5, lpf_freq=0.5, lpf_resonance=0.6, hpf_freq=0.15, **env(0.05, 0.04, 0.12))), 1.0), (0.2, ren(rec(wave=3, base_freq=0.5, lpf_freq=0.45, lpf_resonance=0.6, hpf_freq=0.15, **env(0.05, 0.03, 0.12))), 0.7)]), 'slosh, slosh: wading'),
    W(room(mix([(0, ren(rec(wave=2, base_freq=hz(1000), freq_ramp=glide(-10), **env(0, 0.01, 0.07, 0.3))), 1.0), (0.09, pluck(96, d=0.1), 0.3), (0.14, pluck(100, d=0.1), 0.25), (0.2, pluck(93, d=0.1), 0.2)]), 0.12), 'a plop and three droplets'),
    W(mix([(t, bubble(f, 0.04), 0.8) for t, f in ((0, 450), (0.06, 560), (0.1, 500), (0.15, 680), (0.21, 820))]), 'just bubbles, rising'),
    W(room(mix([(0, puff(0.05, 0.8, 1.0, -0.3, 0.35), 0.7), (0.03, run([91, 95, 98], 0.04, bell, s=0.0, d=0.2), 0.3)]), 0.14), 'a bright splash with a sprinkle of bells'),
])
ev('bounce', 'Toadstool bounce', 'The fly agaric springs you up. Plays three times, a little higher each bounce (heard here as 1, 2, 3).', G2, [
    W(mix([(i * 0.45, boing(i), 1.0) for i in range(3)]), 'a classic sprung boing'),
    W(mix([(i * 0.45, ren(rec(hpf_freq=0.1, wave=0, duty=0.15, base_freq=hz(note(55 + 4 * i)), freq_ramp=glide(1.6), vib_strength=0.25, vib_speed=0.5, lpf_freq=0.5, lpf_resonance=0.4, **env(0, 0.1, 0.22))), 1.0) for i in range(3)]), 'a rubbery bwoing, rounder and lower'),
    W(mix([(i * 0.45, run([60 + 5 * i, 67 + 5 * i], 0.05, pluck, d=0.22), 1.0) for i in range(3)]), 'a springy two-note pluck, climbing'),
])
ev('launch', 'Launch', 'The third bounce: away into space with the sparkle trail.', G2, [
    W(room(mix([(0, puff(0.5, 0.25, 1.0, 0.3), 0.7), (0.12, run([72, 76, 79, 84, 88, 91], 0.06, bell, s=0.0, d=0.35), 0.5)]), 0.2, 1.2), 'a rising whoosh with a run of bells'),
    W(room(mix([(0, ren(rec(wave=2, base_freq=hz(220), freq_ramp=glide(0.78), vib_strength=0.06, vib_speed=0.4, **env(0.05, 0.45, 0.3))), 0.9), (0.2, run([84, 88, 91, 96], 0.07, bell, s=0.0, d=0.3), 0.35)]), 0.2, 1.2), 'a long glide up, sparkling at the top'),
    W(room(run([60, 64, 67, 72, 76, 79, 84, 88], 0.045, pluck, d=0.4), 0.22, 1.2), 'a harp sweep up'),
])
ev('arrive', 'Arrive on a planet', 'Touching down on the next planet.', G2, [
    W(room(run([79, 84], 0.1, bell, s=0.03, d=0.6), 0.2), 'a soft two-note chime'),
    W(room(mix([(0, chord([67, 72, 76], pluck, d=0.5), 1.0), (0, puff(0.03, 0.3), 0.3)]), 0.18), 'a plucked chord and a landing brush'),
    W(room(mix([(0, run([72, 79, 84], 0.07, keys, s=0.03, d=0.4), 1.0)]), 0.2), 'three warm notes, settling'),
])
ev('coin', 'Coin', 'The most-heard sound in the game.', G3, [
    S(rec(hpf_freq=0.1, wave=0, duty=0.15, base_freq=hz(note(83)), arp_speed=0.6, arp_mod=0.53, lpf_freq=0.75, **env(0, 0.05, 0.22)), 'two bright notes in one ping, the classic shape'),
    W(room(mix([(0, bell(88, 0.0, 0.3), 1.0), (0.05, bell(95, 0.0, 0.35), 0.8)]), 0.12), 'a glassy two-bell ding'),
    S(rec(wave=2, base_freq=hz(note(88)), arp_speed=0.65, arp_mod=0.6, **env(0, 0.04, 0.26, 0.3)), 'a pure sine ting, gentler'),
])
ev('coins_out', 'Coins thrown out', 'A knocked-out baddie throws its coins.', G3, [
    W(room(mix([(i * 0.05, bell(88 + 3 * (i % 2), 0.0, 0.18), 0.6) for i in range(4)]), 0.12), 'a little shower of tinkles'),
    S(rec(wave=2, base_freq=hz(note(84)), freq_ramp=glide(0.4), vib_strength=0.5, vib_speed=0.8, **env(0, 0.12, 0.15)), 'a fizzy sparkle'),
    W(room(run([84, 88, 91], 0.04, pluck, d=0.15), 0.12), 'three quick plucked pings'),
])
ev('heart', 'A heart back', 'Every 50 coins.', G3, [
    W(room(run([72, 76, 79, 84], 0.08, bell, s=0.04, d=0.5), 0.22), 'four rising bells'),
    W(room(chord([65, 69, 72, 77], keys, s=0.2, d=0.7), 0.24), 'a warm held chord'),
    W(room(mix([(0, run([79, 83, 86, 91, 95], 0.04, bell, s=0.0, d=0.3), 0.8), (0.12, chord([67, 71, 74], keys, s=0.15, d=0.6), 0.6)]), 0.22), 'a sparkle run onto a chord'),
])
ev('bop', 'Bop a baddie', 'Landing on a head: the knockout.', G4, [
    S(rec(wave=2, base_freq=hz(500), freq_ramp=glide(-6.4), **env(0, 0.03, 0.12, 0.6)), 'a squishy boop'),
    W(mix([(0, puff(0.02, 0.55), 0.7), (0, ren(rec(wave=2, base_freq=hz(700), freq_ramp=glide(4.9), **env(0, 0.02, 0.08, 0.4))), 1.0), (0.07, puff(0.1, 0.3, 1.0, -0.2), 0.5)]), 'a pop and a puff of smoke'),
    W(mix([(0, ren(rec(wave=2, base_freq=hz(180), freq_ramp=glide(-3.6), **env(0, 0.02, 0.1, 0.6))), 1.0), (0.03, ren(rec(wave=2, base_freq=hz(900), freq_ramp=glide(6.4), **env(0, 0.03, 0.08))), 0.5)]), 'a thump and a startled squeak'),
])
ev('hurt', 'Ouch', 'Nova is hit and loses a heart.', G4, [
    S(rec(hpf_freq=0.1, wave=0, duty=0.2, base_freq=hz(330), freq_ramp=glide(-3.6), lpf_freq=0.45, lpf_resonance=0.3, **env(0, 0.08, 0.15, 0.3)), 'a soft filtered oof, dropping'),
    W(room(run([67, 62], 0.12, keys, s=0.06, d=0.3), 0.15), 'two notes down, a little sad'),
    S(rec(wave=2, base_freq=hz(520), freq_ramp=glide(-2.5), vib_strength=0.4, vib_speed=0.6, **env(0, 0.12, 0.18)), 'a wobble down'),
])
ev('fail', 'From the top', 'Out of hearts: the planet starts again.', G4, [
    W(room(run([76, 72, 67, 60], 0.14, bell, s=0.05, d=0.6), 0.25, 1.2), 'four bells falling'),
    W(room(mix([(0, run([69, 65, 62], 0.18, keys, s=0.1, d=0.4), 1.0), (0.54, chord([57, 60, 64], keys, s=0.3, d=0.8), 0.9)]), 0.25, 1.2), 'a gentle minor fall onto a soft chord'),
    S(rec(wave=2, base_freq=hz(700), freq_ramp=glide(-1.5), vib_strength=0.1, vib_speed=0.45, **env(0, 0.4, 0.4)), 'a slide-whistle down'),
])
ev('alert', 'Clunk spots you', 'Just before it charges.', G4, [
    W(mix([(0, ren(rec(wave=2, base_freq=hz(note(84)), **env(0, 0.03, 0.05))), 1.0), (0.08, ren(rec(wave=2, base_freq=hz(note(91)), **env(0, 0.04, 0.08))), 1.0)]), 'a quick "!" double blip'),
    S(rec(hpf_freq=0.1, wave=1, base_freq=hz(110), freq_ramp=glide(0.26), vib_strength=0.3, vib_speed=0.55, lpf_freq=0.4, lpf_resonance=0.4, **env(0, 0.2, 0.15)), 'a low grumbling revv'),
    S(rec(wave=2, base_freq=hz(300), freq_ramp=glide(4.9), vib_strength=0.2, vib_speed=0.6, **env(0, 0.05, 0.1)), 'a startled boing up'),
])
ev('snap', 'Snapper snaps', 'The lunge of the plant.', G4, [
    W(mix([(0, puff(0.012, 0.8), 1.0), (0.005, ren(rec(wave=2, base_freq=hz(160), freq_ramp=glide(-3.6), **env(0, 0.02, 0.08, 0.6))), 0.8)]), 'a sharp click and a thud'),
    S(rec(hpf_freq=0.1, wave=0, duty=0.15, base_freq=hz(300), freq_ramp=glide(-10), lpf_freq=0.5, **env(0, 0.01, 0.06, 0.8)), 'a woody snap'),
    W(mix([(0, puff(0.01, 0.75), 1.0), (0.08, puff(0.01, 0.7), 0.9)]), 'a double clack of jaws'),
])
ev('popup', 'Pop pops up', 'The mole-ish Pop out of its hole.', G4, [
    S(rec(wave=2, base_freq=hz(300), freq_ramp=glide(8.1), **env(0, 0.02, 0.05, 0.4)), 'a quick pop up'),
    W(mix([(0, puff(0.015, 0.7), 0.8), (0, ren(rec(wave=2, base_freq=hz(600), freq_ramp=glide(3.6), **env(0, 0.015, 0.05))), 0.8)]), 'a cork pop'),
    S(rec(wave=2, base_freq=hz(800), freq_ramp=glide(2.5), **env(0, 0.02, 0.07, 0.2)), 'a bubbly blip'),
])
ev('sprinkler', 'Sprinkler', 'The spout that throws you high.', G4, [
    S(rec(wave=3, base_freq=0.6, lpf_freq=0.5, lpf_ramp=0.25, hpf_freq=0.15, **env(0.02, 0.2, 0.2)), 'a spray of water, rising'),
    W(mix([(0, puff(0.25, 0.45, 1.0, 0.2, 0.1), 0.7), (0, ren(rec(wave=2, base_freq=hz(250), freq_ramp=glide(1.6), **env(0.02, 0.15, 0.15))), 0.6)]), 'a gush and a rising note'),
    S(rec(wave=3, base_freq=0.75, lpf_freq=0.7, hpf_freq=0.3, **env(0.01, 0.15, 0.25)), 'a fizzy hiss'),
])
ev('acorn', 'Acorn lands', 'An acorn drops from the tree.', G4, [
    S(rec(wave=2, base_freq=hz(520), freq_ramp=glide(-3.6), **env(0, 0.01, 0.07, 0.6)), 'a wooden tok'),
    W(mix([(0, ren(rec(wave=2, base_freq=hz(480), freq_ramp=glide(-3.6), **env(0, 0.01, 0.06, 0.6))), 1.0), (0.14, ren(rec(wave=2, base_freq=hz(560), freq_ramp=glide(-3.6), **env(0, 0.01, 0.04, 0.6))), 0.5)]), 'a tok and a little bounce'),
    W(mix([(0, ren(rec(wave=2, base_freq=hz(130), freq_ramp=glide(-1.6), **env(0, 0.02, 0.1, 0.5))), 1.0), (0, puff(0.015, 0.4), 0.4)]), 'a dull knock'),
])
ev('clear', 'World complete', 'The prize at the end of a world.', G5, [
    W(room(mix([(0, run([60, 64, 67, 72], 0.1, bell, s=0.04, d=0.5), 0.8), (0.4, chord([72, 76, 79, 84], bell, s=0.3, d=1.2), 1.0), (0.4, run([84, 88, 91, 96, 100], 0.06, bell, s=0.0, d=0.6), 0.35)]), 0.28, 1.3), 'bells: a run up and a shining chord'),
    W(room(mix([(0, run([67, 72, 76, 79], 0.09, keys, s=0.05, d=0.3), 1.0), (0.36, chord([65, 69, 72, 77], keys, s=0.25, d=0.5), 1.1), (0.75, chord([72, 76, 79, 84], keys, s=0.6, d=1.0), 1.2)]), 0.26, 1.3), 'warm keys climbing to a big held chord'),
    W(room(mix([(0, run([60, 64, 67, 72, 76, 79, 84], 0.05, pluck, d=0.5), 0.8), (0.4, chord([60, 67, 72, 76], keys, s=0.6, d=1.0), 1.0), (0.4, run([88, 91, 96], 0.1, bell, s=0.0, d=0.8), 0.35)]), 0.28, 1.3), 'a harp sweep onto a chord with bells'),
])
ev('menu', 'Menu move', 'Moving between choices on a menu.', G5, [
    S(rec(wave=2, base_freq=hz(note(84)), **env(0, 0.01, 0.05)), 'a soft tick'),
    S(rec(hpf_freq=0.1, wave=0, duty=0.15, base_freq=hz(note(79)), lpf_freq=0.55, **env(0, 0.005, 0.07, 0.3)), 'a little plucked blip'),
    S(rec(wave=2, base_freq=hz(900), freq_ramp=glide(-3.6), **env(0, 0.005, 0.04, 0.6)), 'a wood-block tick'),
])
ev('confirm', 'Menu confirm', 'Choosing something.', G5, [
    W(run([79, 84], 0.06, pluck, d=0.2), 'two notes up'),
    W(room(chord([72, 76, 79], pluck, d=0.35), 0.15), 'a plucked chord'),
    W(room(bell(84, 0.04, 0.45), 0.15), 'one clear bell'),
])

def wr(path, x, rate=R):
    if rate != R: x = [0.5 * (x[i] + x[i + 1]) for i in range(0, len(x) - 1, 2)]     # 2:1 down (averaged)
    w = wave.open(path, 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
    w.writeframes(b''.join(int(max(-1, min(1, v)) * 32767).to_bytes(2, 'little', signed=True) for v in x)); w.close()
def trim(x, floor=0.012, fade=0.03):
    """cut the tail once it has fallen under floor of the peak, with a short fade so it doesn't click"""
    m = max(abs(v) for v in x); end = len(x)
    while end > 1 and abs(x[end - 1]) < floor * m: end -= 1
    x = x[:end]; nf = min(len(x), int(fade * R))
    return x[:len(x) - nf] + [v * (1 - k / nf) for k, v in enumerate(x[len(x) - nf:])]

PICK = dict(x.split() for x in 'flap C, land B, splash D, jump A, bounce A, launch A, arrive C, coin B, coins_out A, heart C, bop B, hurt C, fail B, alert A, snap A, popup A, sprinkler A, acorn C, clear B, menu A, confirm C'.split(', '))   # Mark's picks, 12-11

if __name__ == '__main__':
    HERE = os.path.dirname(os.path.abspath(__file__))
    if sys.argv[1] == '--bake':
        A = os.path.dirname(HERE)
        for e in EV:
            if e['key'] not in PICK: continue
            kind, x, words = e['opts']['ABCDE'.index(PICK[e['key']])]
            name = 'sfx_' + e['key']                     # sfx_ so no sound shares a name with a picture
            for ext in ('.sfx', '.wav'):
                p = os.path.join(A, name + ext)
                if os.path.exists(p): os.remove(p)
            if e['key'] == 'bounce':                      # three files, one a bounce, a third higher each
                for i in range(3): wr(os.path.join(A, 'sfx_bounce%d.wav' % (i + 1)), trim(norm(boing(i), 0.8)), R // 2)
                print('bounce: sfx_bounce1..3'); continue
            if kind == 'sfx': open(os.path.join(A, name + '.sfx'), 'w').write(sfxr.text(x))
            else:
                y = trim(norm(x, 0.8))
                rate = R if len(y) < R * 0.35 else R // 2          # short and sharp at full rate; long and soft at half
                wr(os.path.join(A, name + '.wav'), y, rate)
            print(name, PICK[e['key']], kind)
        sys.exit(0)
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    only = sys.argv[2:]
    page = []
    for e in EV:
        if only and e['key'] not in only: continue
        opts = []
        for j, (kind, x, words) in enumerate(e['opts']):
            samples = norm(ren(x) if kind == 'sfx' else x)
            name = '%s_%s.wav' % (e['key'], 'ABCDE'[j])
            wr(os.path.join(out, name), samples)
            nb = 40; step = max(1, len(samples) // nb)
            peaks = [round(max(abs(v) for v in samples[i * step:(i + 1) * step] or [0]), 2) for i in range(nb)]
            opts.append(dict(file=name, kind=kind, words=words, secs=round(len(samples) / R, 2), peaks=peaks))
        page.append(dict(key=e['key'], title=e['title'], what=e['what'], group=e['group'], opts=opts))
    json.dump(page, open(os.path.join(out, 'sfx.json'), 'w'), indent=1)
    print(len(page), 'events')
