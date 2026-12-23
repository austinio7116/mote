"""The mountain at the start, in the story and at the end, 128 x 128 each, and the game's icon. python3 assets/mountains.py, then assets/pack.py and `mote bake`.
The lava on the title runs over this picture in the game: its course is paintings/flow.png, from gen_art.py, so the outline of the mountain must stay as it is."""
import sys
import paint
from paint import *
import realms
from realms import dab, tone, along, strands, leaves, bark, gem, smoke, lavafall, R_
from blessings import pearl, fire, water, form, cv, PE, FL, WATER
Z = 128; cos, sin = math.cos, math.sin
top = lambda x: 34 + max(0, abs(x - 64) - 13) ** .86 * 1.62 + 2.2 * sin(x * .33) + 1.2 * sin(x * .9)
def up(c, a): return np.array(Image.fromarray(a.astype(np.float32)).resize((c.w * S, c.h * S), Image.BICUBIC), float)
def stars(c, n, seed, y1=74):
    r = R_(seed)
    for _ in range(n):
        x, y = r.uniform(0, Z), r.uniform(0, y1) ; q = r.choice([.3, .4, .62], p=[.6, .3, .1]); c.ball(x, y, q, q, ramp('90a8e8', 'ffffff'))
        if q > .6: c.glow(x, y, 2.6, 'a0b8ff', .6); [dab(c, x, y, z, 2., .22, C('e8f0ff')) for z in np.arange(4) * PI / 2]
def rock(c, cols, seed, n, snow=None, light=-1, glow=None, y1=100.5):          # ridges and gullies falling from the crater, stroke by stroke
    X = np.arange(0, Z + .5, .5); P = [(x, top(x)) for x in X]; m = c.mask([(0, y1)] + P + [(Z, y1)]); c.a[m] = C(cols[0]); keep = c.a.copy(); r = R_(seed); Q = []
    for _ in range(n): x = r.uniform(-2, Z + 2); y = r.uniform(30, y1); y > top(x) - 1 and Q.append((x, y))
    Q.sort(key=lambda q: q[1])
    for x, y in Q:
        dx = x - 64; a = dx / max(8, y - 12); f = sin(a * 26 + 2.2 * sin(y * .10 + a * 5) + seed) + .5 * sin(a * 61 + y * .07); face = .50 + .26 * f + light * dx * .0042; dep = (y - top(x)) / 70; t = face - .20 * dep + r.uniform(-.12, .12); C_ = cols
        if snow and y - top(x) < snow + 6 * sin(a * 31) + 4 * f: C_ = ('5468a8', '90a8dc', 'd8e6ff', 'ffffff'); t = .46 + .34 * f + r.uniform(-.1, .1)
        if glow: t += glow * math.exp(-(dx / 26) ** 2 - ((y - 34) / 40) ** 2)
        dab(c, x, y, math.atan2(1, a * .95) + (.10 * f), r.uniform(3, 8), r.uniform(.5, 1.05), tone(C_, t), r.uniform(-.5, .5))
    c.a[~m] = keep[~m]; return m
def sea(c, cols, seed, y0=100, mirror=.5, path=None):                         # the water in front, with the mountain in it
    i0 = int(y0 * S); n = c.h * S - i0; src = c.a[max(0, i0 - n):i0][::-1]; sh = (1.6 * np.sin((c.y[i0:] - y0) * 1.5) * S).astype(int); ix = (np.arange(c.w * S)[None] + sh) % (c.w * S); c.a[i0:i0 + len(src)] = np.take_along_axis(src, np.repeat(ix[:len(src)][..., None], 3, 2), 1) * mirror + C(cols[1]) * (1 - mirror); r = R_(seed)
    for _ in range(620): x, y = r.uniform(-4, Z), r.uniform(y0 + .6, Z); q = (y - y0) / (Z - y0); f = sin(y * 2.1 + x * .13); dab(c, x, y, .02 * f, r.uniform(2, 5 + 7 * q), .32 + .3 * q, tone(cols, .50 + .30 * f + r.uniform(-.16, .16) + (path * math.exp(-((x - 64) / (4 + 13 * q)) ** 2) if path else 0)), 0, .62)
    c.stroke([(-1, y0), (Z + 1, y0)], .45, cols[-1], 0, k=.7)
def new(): paint.S = 4; return Canvas(Z, Z)
def wake():
    c = new(); c.sky((0, '0c0820'), (.3, '2c0f34'), (.55, '6e1c38'), (.74, 'c8482a'), (.80, 'ff9a4c'), (1, '400c18')); stars(c, 70, 3, 50); c.glow(64, 30, 46, 'ff5a20', .62, 38); smoke(c, [(64, 14, 13), (76, 4, 17), (92, -3, 17), (56, 24, 7), (52, 3, 12), (110, -4, 14)], ('120814', '34122a', '7a2230', 'd8502c', 'ffa050', 'ffe0a0'), 5, .95, -.25, .8); smoke(c, [(8, 70, 13), (28, 78, 11), (118, 72, 14), (100, 80, 9)], ('3a1230', '7a2238', 'c84a34', 'ffa060'), 9, .7, .5, -.4)
    m = rock(c, ('10060e', '2a121e', '53242a', '8a4034', 'd07848', 'ffc080'), 4, 4300, glow=.42); r = R_(5)
    for _ in range(46): t = r.uniform(-1, 1); H_ = r.uniform(10, 27) * (1 - .3 * abs(t)); c.stroke([(64 + t * 4, 34), (64 + t * 9, 34 - H_ * .85), (64 + t * 18, 34 - H_), (64 + t * 26, 34 - H_ * .45)], lambda q: .8 * (1 - q) + .14, ramp('fffbd0', 'ffb040', 'f04818', '8a1810'), 0, k=.9)
    c.glow(64, 33, 15, 'ffb040', .8, 8); [c.ball(64 + r.normal(0, 22), 30 - abs(r.normal(0, 16)), .4, .4, ramp('ffa040', 'fff0a0')) for _ in range(60)]; sea(c, ('14040e', '3c0e1c', '8a2a24', 'e87038', 'ffd890'), 6, path=.34); return c
def sleep():
    c = new(); c.sky((0, '040820'), (.35, '0c1c50'), (.6, '24488c'), (.79, '6a9cc8'), (1, '081838')); stars(c, 120, 4); r = R_(8); n = up(c, noise(Z, Z, 5, ((40, 1), (18, .7), (8, .4)))); c.fog('5a88e0', (np.exp(-((c.y - 26 + (c.x - 64) * .42 + 26 * (n - .5)) / 13) ** 2) * n ** 1.5 * 1.2).clip(0, .7)); c.glow(64, 32, 40, '4090ff', .5, 34); smoke(c, [(12, 66, 14), (34, 74, 10), (112, 62, 15), (92, 72, 10)], ('1c3468', '3c62a4', '80acdc', 'd8f0ff'), 6, .75, -.5, -.6)
    rock(c, ('0a1230', '1a2a58', '34508c', '6488c0', 'a8c8ec', 'ffffff'), 4, 4300, snow=15); m = c.mask([(60, 33), (68, 33), (92, 100), (36, 100)]); c.a += (blur(m.astype(float), 14) * np.interp(c.y, [33, 90], [.30, 0]))[..., None] * C('80c8ff')
    [dab(c, 64 + r.normal(0, 13), 99.4 - r.rand() * 2.4, -PI / 2 + r.uniform(-.5, .5), r.uniform(1.5, 4), .5, tone(('08162c', '1c3c50', '4c7c7c'), r.rand())) for _ in range(160)]; pearl(c, 64, 31.6, 4.4, seed=3, glow=None); c.glow(64, 31.6, 11, '90dcff', .85); [dab(c, 64, 31.6, z, 11, .34, C('e8fbff'), 0, .7) for z in np.arange(4) * PI / 2]; sea(c, ('040c24', '0c2450', '245494', '6cb4e4', 'e0f8ff'), 7, path=.42); return c
def saved():
    c = new(); c.sky((0, '2a6cc8'), (.35, '62a8e8'), (.62, 'b4e0f0'), (.79, 'ffeccc'), (1, '2c88b0')); r = R_(9); c.glow(22, 34, 44, 'fff4c0', .5); smoke(c, [(16, 26, 15), (36, 32, 11), (4, 34, 12)], ('88a8d0', 'c0d8f0', 'f4faff', 'ffffff'), 4, 1, -.2, -.8); smoke(c, [(104, 20, 17), (122, 28, 12), (90, 28, 9)], ('88a8d0', 'c0d8f0', 'f4faff', 'ffffff'), 5, 1, -.5, -.8); smoke(c, [(6, 84, 10), (120, 82, 11)], ('a0b8d8', 'd8e8f4', 'ffffff'), 8, .8, -.4, -.7)
    m = rock(c, ('1c3c34', '2c6048', '4c8c58', '84bc70', 'c8e898', 'fffcd0'), 4, 3600); keep = c.a.copy()
    GR = [('0c3828', '1c6a40', '46a458', '9ce078', 'f0ffa8'), ('0f4030', '248058', '60bc70', 'c0f090'), ('17452a', '4c8a3c', 'a0cc58', 'f0f8a0')]; PK = ('7a2c50', 'd86c98', 'ffb8d0', 'fff4f8')
    for y in np.arange(50, 101, 2.4):                                         # the forest, row by row down to the shore
        for x in np.arange(0, 130, 4.2):
            X, Y = x + r.uniform(-2, 2), y + r.uniform(-1, 1)
            if Y < top(X) + 9 + 5 * sin(X * .21): continue
            q = 1.7 + (Y - 48) * .034; K = PK if r.rand() < .09 and Y > 66 else GR[r.randint(3)]; leaves(c, X, Y - q * .5, q * 1.25, q, int(16 + q * 9), K, int(X * 7 + Y * 13), 1.25, .52)
    for P, w in (([(58, 48), (55, 60), (57, 72), (52, 84), (53, 100)], .95), ([(74, 52), (77, 64), (75, 78), (79, 100)], .7)): c.stroke(P, w, ramp('ffffff', 'c0ecff', 'e8fbff'), .3); p, a, d = along(P, 90); [dab(c, p[i][0] + r.uniform(-w, w), p[i][1], a[i], 3, .24, C('ffffff')) for i in range(0, 88, 3)]; c.glow(P[-1][0], 99, 4, 'ffffff', .6, 2)
    for x, y in ((40, 97), (46, 98.6), (88, 97.6), (95, 98.8), (34, 99)):      # a village on the shore
        c.shape([(x - 2.2, y), (x - 2.2, y - 2.6), (x + 2.2, y - 2.6), (x + 2.2, y)], ramp('fff8e4', 'd8c0a0'), grad=((x - 2, y), (x + 2, y))); [dab(c, x + s * .2, y - 4.6, PI / 2 + s * .85, 3.4, .75, C('d85840' if s < 0 else 'a03828')) for s in (-1, -.4, .4, 1)]; c.shape([(x - .5, y), (x - .5, y - 1.5), (x + .5, y - 1.5), (x + .5, y)], '7a4830')
    pearl(c, 64, 31.4, 4.2, seed=3, glow=None); c.glow(64, 31.4, 13, 'e0ffff', .75); [dab(c, 64, 31.4, z, 12, .32, C('ffffff'), 0, .8) for z in np.arange(8) * PI / 4]; sea(c, ('0c4a78', '1c7ca8', '48b8cc', 'a8f0e0', 'ffffff'), 8, path=.22)
    c.shape([(14, 111), (24, 111), (22, 114), (16, 114)], ramp('b06a38', '6a3820'), grad=((14, 111), (24, 114))); c.shape([(18.6, 110), (18.6, 101), (24.4, 109)], ramp('ffffff', 'e8d8c0'), grad=((18, 104), (24, 109))); c.shape([(17.8, 110), (17.8, 103), (14.4, 109)], 'f0b0a0'); [c.stroke([(x - 1.6, y - .8), (x, y), (x + 1.6, y - .8)], .26, '506078', 0) for x, y in ((40, 22), (45, 19), (84, 16), (89, 19))]; return c
def icon():                                                                   # the pearl, leaping out of the crater
    paint.S = 8; c = Canvas(60, 60); c.sky((0, '120a34'), (.35, '4a1444'), (.62, 'b43a34'), (.86, 'ff9a40'), (1, 'ffc860')); r = R_(3)
    for _ in range(26): x, y = r.uniform(0, 60), r.uniform(0, 22); c.ball(x, y, .4, .4, ramp('a0b0ff', 'ffffff'))
    c.glow(30, 42, 32, 'ff7020', .7)
    for q, n_, w0, cols in ((1., 90, 2.6, ('7c1014', 'c82c14', 'f86820')), (.86, 90, 2.3, ('e04010', 'ff8420', 'ffb838')), (.68, 80, 2., ('ff8c20', 'ffc848', 'fff0a0')), (.5, 50, 1.8, ('ffd860', 'fff4b8', 'ffffff'))):      # one crown of flame, tongues curling outward, hotter towards the middle
        for t in r.permutation(np.linspace(-1, 1, n_)):
            t = t + r.normal(0, .02); L = q * (40 - 17 * abs(t) ** 1.5) * (.70 + .30 * abs(sin(t * 8.4 + 1.2))) * r.uniform(.86, 1.04); b = 1.15 * t; x0, y0 = 30 + t * 13 * q, 49; c.stroke([(x0, y0), (x0 + sin(b) * L * .45, y0 - cos(b) * L * .5), (x0 + sin(b) * L * .75 + 2.4 * sin(t * 17), y0 - cos(b) * L * .8), (x0 + sin(b * 1.25) * L, y0 - cos(b * 1.1) * L)], lambda z: w0 * (1 - z) ** .75 + .1, tone(cols, .55 - .25 * abs(t) + r.uniform(-.2, .25)), .3)
    R1 = ('14060e', '3a141e', '743028', 'c0603c', 'ffb070'); tp = lambda x: 44 + max(0, abs(x - 30) - 13) * .92 + 1.2 * sin(x * .8); m = c.mask([(0, 60)] + [(x, tp(x)) for x in np.arange(0, 60.5, .5)] + [(60, 60)]); c.a[m] = C(R1[0]); keep = c.a.copy()
    for _ in range(620): x, y = r.uniform(0, 60), r.uniform(42, 61); y > tp(x) and dab(c, x, y, math.atan2(1, (x - 30) / 16), r.uniform(3, 7), r.uniform(.6, 1.2), tone(R1, .56 + .28 * sin((x - 30) / max(6, y - 30) * 17) - .010 * (x - 30) - .02 * (y - 44) + r.uniform(-.12, .12)))
    c.a[~m] = keep[~m]; c.ball(30, 45, 14, 3.2, ramp('ff8a28', 'ffe070', 'ffffff')); [c.stroke(P, w, ramp('fff0a0', 'ff9030', 'e04414'), .3) for P, w in (([(24, 46), (22, 52), (24, 61)], 2.1), ([(37, 46), (39, 51), (37, 56), (39, 61)], 1.6), ([(43, 46), (49, 52), (52, 61)], 1.2))]
    c.glow(30, 24, 22, 'a0e8ff', .75); r2 = R_(7); PL = ('0a2478', '2470d8', '74c8ff', 'd0f4ff', 'ffffff'); c.ball(30, 24, 14.6, 14.6, ramp(PL[1], PL[0])); Q = [(a, b) for a, b in r2.uniform(-1, 1, (2600, 2)) if a * a + b * b < .97]; Q.sort(key=lambda q: -(q[0] ** 2 + q[1] ** 2))
    for a, b in Q:                                                            # the pearl: strokes wound round it, sea in the light, rose in the turn, fire along its belly
        z = math.sqrt(max(0, 1 - a * a - b * b)); d_ = math.hypot(a, b); sw = sin(7 * math.atan2(b + .25, a + .2) * .5 + 9 * d_); l = .20 + .62 * (-.50 * a - .58 * b + .60 * z) + .09 * sw + r2.uniform(-.07, .07); K = PL
        if b > .2 and d_ > .55 and r2.rand() < (b - .2) * 2.4 * (d_ - .5) * 2.6: K = ('6a1c60', 'e05c50', 'ffa858', 'ffe8a0'); l = .10 + 1.0 * (d_ - .55) + .5 * (b - .3) + r2.uniform(-.1, .1)
        elif d_ > .72 and a > .1: K = ('2c2c98', '7c70e0', 'e0b0f8', 'ffffff'); l = .25 + .5 * (d_ - .6) + r2.uniform(-.1, .1)
        dab(c, 30 + a * 14.2, 24 + b * 14.2, math.atan2(b + .25, a + .2) + PI / 2, r2.uniform(2, 4.6) * (.5 + .5 * d_), r2.uniform(.5, 1.), tone(K, l), .25)
    c.ball(24.6, 17.6, 3.8, 2.8, ramp('ffffff', 'ffffff'), k=.95, rot=-.6); c.ball(30.4, 13.6, 1.1, .8, ramp('ffffff', 'ffffff'), k=.85)
    for i in range(26): a = r.uniform(.3, 2.84); q = r.uniform(15.4, 19); c.ball(30 + q * cos(a), 25 + q * sin(a) * .95, r.uniform(.4, 1.1), r.uniform(.4, 1.1), ramp('50b8f8', 'e8fcff', 'ffffff'))
    [c.ball(x, y, q, q, ramp('ff9030', 'fff4b0')) for x, y, q in zip(r.uniform(2, 58, 24), r.uniform(4, 42, 24), r.uniform(.4, .9, 24))]; a = c.a.clip(0, 255).reshape(60, 8, 60, 8, 3).mean((1, 3)); paint.S = 4; return (a + (a - np.dstack([blur(a[..., i], 1.) for i in range(3)])) * .7).clip(0, 255)
def main():
    Q = [f().done(.75) for f in (wake, sleep, saved)]; [indexed(a, '../paintings/' + n, 250) for a, n in zip(Q, ('wake', 'sleep', 'saved'))]; I = icon(); Image.fromarray(I.astype(np.uint8)).quantize(250, Image.MEDIANCUT, dither=0).convert('RGB').save(HERE + '/../icon.png')
    if len(sys.argv) > 1: o = Image.new('RGB', (3 * 516 + 372, 516)); [o.paste(Image.fromarray(a.clip(0, 255).astype(np.uint8)).resize((512, 512), 0), (i * 516, 0)) for i, a in enumerate(Q)]; o.paste(Image.fromarray(I.astype(np.uint8)).resize((360, 360), 0), (3 * 516, 0)); o.save(sys.argv[1])
if __name__ == '__main__': main()
