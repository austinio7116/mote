# The two players, posed from a few joints and drawn as pixels: near.png (seen from behind) and far.png (seen from the front), 13 pictures each.
# 0 ready, 1-4 run, 5 swing back, 6 hit, 7 follow through, 8 toss, 9 reach up, 10 overhead hit, 11 cheer, 12 slump. Drawn hitting to the picture's right; the game mirrors them.
from PIL import Image, ImageDraw
import math, os
H = os.path.dirname(os.path.abspath(__file__))
# joints from the feet's middle, x right, y up, in near-player pixels: head, neck, hip, (left elbow, hand), (right elbow, hand), (left knee, foot), (right knee, foot), racket angle in degrees, racket length
P = [
 dict(hd=(0,20),nk=(0,16),hp=(0,9), la=((-4,12),(-1,11)), ra=((4,12),(5,10)), ll=((-3,5),(-4,0)), rl=((3,5),(4,0)), rk=50),
 dict(hd=(1,21),nk=(1,17),hp=(0,10),la=((-3,13),(-5,15)),ra=((4,13),(6,11)), ll=((-3,6),(-1,2)), rl=((2,5),(4,0)), rk=60),
 dict(hd=(1,20),nk=(1,16),hp=(0,9), la=((-3,12),(-4,11)),ra=((4,12),(6,11)), ll=((-1,5),(-3,1)), rl=((2,5),(1,0)), rk=55),
 dict(hd=(1,21),nk=(1,17),hp=(0,10),la=((-4,13),(-3,10)),ra=((4,13),(7,13)), ll=((-2,5),(-4,0)), rl=((3,6),(2,2)), rk=60),
 dict(hd=(1,20),nk=(1,16),hp=(0,9), la=((-3,12),(-4,12)),ra=((4,12),(6,12)), ll=((-2,5),(-1,0)), rl=((2,5),(3,1)), rk=55),
 dict(hd=(0,20),nk=(0,16),hp=(-1,9),la=((-4,13),(-7,14)),ra=((5,14),(9,14)), ll=((-4,5),(-5,0)), rl=((3,5),(5,0)), rk=65),
 dict(hd=(1,19),nk=(1,15),hp=(0,8), la=((-3,12),(-6,12)),ra=((5,12),(9,11)), ll=((-3,4),(-6,0)), rl=((4,5),(5,0)), rk=5),
 dict(hd=(0,20),nk=(0,16),hp=(0,9), la=((-4,13),(-5,10)),ra=((2,14),(-3,16)),ll=((-3,5),(-5,0)), rl=((3,5),(4,1)), rk=125),
 dict(hd=(0,20),nk=(0,16),hp=(0,9), la=((-3,19),(-3,23)),ra=((5,13),(7,10)), ll=((-2,5),(-3,0)), rl=((2,5),(3,0)), rk=-35),
 dict(hd=(-1,20),nk=(-1,16),hp=(0,9),la=((-4,18),(-5,21)),ra=((4,18),(4,21)), ll=((-3,5),(-3,0)), rl=((2,5),(4,1)), rk=200),
 dict(hd=(0,21),nk=(0,17),hp=(0,10),la=((-3,14),(-5,12)),ra=((3,20),(5,23)), ll=((-2,6),(-4,2)), rl=((2,6),(3,2)), rk=70),
 dict(hd=(0,21),nk=(0,17),hp=(0,9), la=((-4,19),(-5,23)),ra=((4,19),(5,23)), ll=((-3,5),(-4,0)), rl=((3,5),(4,0)), rk=80),
 dict(hd=(1,17),nk=(0,14),hp=(0,8), la=((-3,11),(-3,7)), ra=((3,11),(4,7)),  ll=((-2,4),(-3,0)), rl=((2,4),(3,0)), rk=-70),
]
def fig(p, near, C):
    n = 40 if near else 34; k = 1 if near else .78; im = Image.new('RGBA', (n, n)); d = ImageDraw.Draw(im); fx, fy = n // 2, n - 3
    at = lambda q: (round(fx + q[0] * k), round(fy - q[1] * k))
    def limb(a, b, c, w): d.line([at(a), at(b)], fill=c, width=w)
    def racket():
        a = math.radians(p['rk']); hx, hy = p['ra'][1]; m = (hx + math.cos(a) * 3, hy + math.sin(a) * 3); c = (hx + math.cos(a) * 7.4, hy + math.sin(a) * 7.4)
        limb(p['ra'][1], m, C['grip'], 1); x, y = at(c); r = 3 if near else 2; d.ellipse([x - r, y - r, x + r, y + r], outline=C['frame'], fill=C['string'])
    w = 3 if near else 2; back = p['rk'] == 200
    if back: racket()
    for s, c in (('ll', C['leg']), ('rl', C['leg'])):
        kn, ft = p[s]; limb((p['hp'][0] + (1 if s == 'rl' else -1) * 1.4, p['hp'][1]), kn, c, w); limb(kn, ft, C['shin'], w - 1 if near else 2); x, y = at(ft); d.rectangle([x - 1, y, x + (2 if near else 1), y + (1 if near else 0)], fill=C['shoe'])
    limb(p['nk'], p['la'][0], C['dark'], 2); limb(p['la'][0], p['la'][1], C['skin'], 2 if near else 1)
    x0, y0 = at((p['nk'][0] - 3, p['nk'][1])); x1, y1 = at((p['nk'][0] + 3, p['nk'][1])); hx, hy = at(p['hp']); hw = 2
    d.polygon([(x0, y0), (x1, y1), (hx + hw, hy), (hx - hw, hy)], fill=C['body']); d.line([(x1, y1), (hx + hw, hy)], fill=C['dark']); d.line([at(p['nk']), (hx, hy - 2)], fill=C['glow']); d.line([(hx - hw, hy), (hx + hw, hy)], fill=C['leg'])
    limb((p['nk'][0] + 2, p['nk'][1]), p['ra'][0], C['body'], 2); limb(p['ra'][0], p['ra'][1], C['skin'], 2 if near else 1)
    x, y = at(p['hd']); r = 3 if near else 2; d.ellipse([x - r, y - r, x + r, y + r], fill=C['helm']); d.line([(x - r + 1, y - r), (x + r - 2, y - r)], fill=C['lite'])
    if near: d.line([(x - 2, y + 1), (x + 2, y + 1)], fill=C['glow'])
    else: d.line([(x - 1, y), (x + 1, y)], fill=C['glow'])
    if not back: racket()
    return im
ME = dict(body=(232,240,248), dark=(150,172,200), leg=(40,64,120), shin=(210,160,128), shoe=(255,255,255), skin=(226,176,142), helm=(60,196,220), lite=(170,240,250), glow=(20,120,160), grip=(230,230,230), frame=(255,214,90), string=(120,110,80))
IT = dict(body=(236,92,60), dark=(160,48,44), leg=(70,34,60), shin=(190,190,204), shoe=(240,240,240), skin=(206,206,218), helm=(214,214,226), lite=(255,255,255), glow=(255,230,90), grip=(230,230,230), frame=(255,170,220), string=(110,70,100))
for name, near, C in (('near', 1, ME), ('far', 0, IT)):
    n = 40 if near else 34; s = Image.new('RGBA', (n * len(P), n))
    for i, p in enumerate(P): s.paste(fig(p, near, C), (i * n, 0))
    s.save(os.path.join(H, name + '.png'))
ic = Image.new('RGBA', (60, 60), (18, 30, 62, 255)); d = ImageDraw.Draw(ic); d.polygon([(16, 14), (44, 14), (57, 59), (3, 59)], fill=(36, 84, 140)); d.line([(16, 14), (44, 14), (57, 59), (3, 59), (16, 14)], fill=(150, 236, 250)); d.rectangle([8, 27, 52, 28], fill=(240, 240, 255))
for y in range(29, 34):
    for x in range(9, 52):
        if (x + y) % 2: ic.putpixel((x, y), (170, 190, 220, 255))
big = fig(P[6], 1, ME).resize((60, 60), 0).crop((0, 0, 60, 60)); ic.alpha_composite(big, (0, 1)); d.ellipse([44, 6, 53, 15], fill=(250, 250, 110)); ic.save(os.path.join(H, '..', 'icon.png'))
