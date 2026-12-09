#!/usr/bin/env python3
"""The people of the Thumb Keys, as pixel-art billboard sprites.

  heroes.png  Dex and Roxy, 32 x 64: four views (front, back, facing left,
              facing right) x four walk frames, then a 64 x 64 cell lying down.
  peds.png    the crowd, twelve looks, 24 x 48: four views x two walk frames,
              then a 48 x 48 cell lying down.

Each figure is drawn at four times its size from smooth shapes — an oval head,
a torso tapering from shoulders to waist to hips, arms and legs as tapered
limbs on a walking skeleton — with clothes laid over the body as slightly
larger shapes. Every shape is shaded as a rounded volume lit from the upper
left (bright inside, darker toward its rim and on its right). The result is
shrunk to size, edged with a soft coloured outline and kept to 256 colours so
the sheet bakes palette-indexed (night colours come from the palette at run
time).
"""
import math, os
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
SS = 4

SKIN = {'pale': (248, 212, 186), 'fair': (240, 196, 164), 'tan': (222, 164, 122), 'olive': (204, 148, 104),
        'brown': (168, 110, 74), 'dark': (112, 72, 50)}

def tone(c, k): return tuple(max(0, min(255, int(v * k))) for v in c)

# ---------------------------------------------------------------- outfits
# the couple: grown-up, sun-kissed, lit like a poster at golden hour (rim=1)
DEX = dict(sex='m', build='athletic', skin='tan', hair='curly', hair_c=(44, 30, 24), top='tank', top_c=(242, 242, 238),
           bottom='jeans', bot_c=(58, 82, 140), shoes='sneakers', shoe_c=(248, 248, 248),
           extras=('chain', 'stubble'), rim=1)
ROXY = dict(sex='f', build='curvy', skin='olive', hair='long', hair_c=(40, 22, 20), top='crop', top_c=(250, 92, 132), bottom='hotpants',
            bot_c=(110, 152, 214), shoes='sneakers', shoe_c=(252, 252, 252), extras=('hoops', 'lips', 'bracelet'), rim=1)
CROWD = [
    dict(sex='m', skin='pale', hair='short', hair_c=(150, 110, 70), top='hawaii', top_c=(226, 60, 70), pat=(250, 236, 120),
         bottom='shorts', bot_c=(206, 186, 136), shoes='sandals', shoe_c=(120, 90, 60), extras=('sunhat', 'socks')),      # 0 tourist dad
    dict(sex='f', skin='tan', hair='long', hair_c=(238, 208, 124), top='bikini', top_c=(30, 196, 204), bottom='bikini',
         bot_c=(30, 196, 204), shoes='flipflops', shoe_c=(250, 200, 60), extras=('shades', 'lips')),                       # 1 bikini, teal
    dict(sex='f', skin='brown', hair='ponytail', hair_c=(34, 22, 20), top='bikini', top_c=(250, 214, 60), bottom='sarong',
         bot_c=(250, 120, 64), shoes='flipflops', shoe_c=(250, 250, 250), extras=('strawhat', 'lips', 'hoops')),          # 2 bikini + sarong
    dict(sex='m', skin='olive', hair='short', hair_c=(40, 28, 20), top='bare', bottom='boardshorts', bot_c=(226, 60, 60),
         pat=(250, 250, 250), shoes='flipflops', shoe_c=(60, 60, 70), extras=('towel',)),                                  # 3 swimmer + towel
    dict(sex='m', skin='dark', hair='buzz', hair_c=(22, 16, 14), top='tank', top_c=(250, 210, 60), bottom='shorts',
         bot_c=(36, 36, 46), shoes='sneakers', shoe_c=(250, 80, 60), extras=('cap',)),                                     # 4 jogger
    dict(sex='m', skin='pale', hair='short', hair_c=(70, 50, 34), top='shirt', top_c=(242, 242, 246), bottom='trousers',
         bot_c=(42, 52, 92), shoes='dress', shoe_c=(34, 26, 22), extras=('tie',)),                                         # 5 businessman
    dict(sex='f', skin='pale', hair='bun', hair_c=(236, 236, 240), top='dress', top_c=(190, 150, 230), pat=(250, 250, 250),
         bottom='dress', bot_c=(190, 150, 230), shoes='sneakers', shoe_c=(250, 250, 250), extras=('bigshades', 'lips')),  # 6 retiree
    dict(sex='m', skin='brown', hair='long', hair_c=(150, 104, 56), top='bare', bottom='boardshorts', bot_c=(30, 170, 160),
         pat=(250, 230, 120), shoes='barefoot', shoe_c=None, extras=()),                                                   # 7 surfer
    dict(sex='m', skin='brown', hair='short', hair_c=(22, 16, 14), top='uniform', top_c=(40, 62, 124), bottom='trousers',
         bot_c=(30, 40, 82), shoes='dress', shoe_c=(22, 22, 22), extras=('cap', 'badge')),                                 # 8 police
    dict(sex='f', skin='tan', hair='ponytail', hair_c=(66, 32, 26), top='crop', top_c=(130, 240, 120), bottom='hotpants',
         bot_c=(250, 250, 250), shoes='sneakers', shoe_c=(250, 250, 250), extras=('shades', 'lips', 'hoops')),            # 9 crop + hotpants
    dict(sex='f', skin='fair', hair='curly', hair_c=(176, 76, 44), top='bikini', top_c=(250, 80, 160), bottom='bikini',
         bot_c=(250, 80, 160), shoes='flipflops', shoe_c=(250, 250, 250), extras=('strawhat', 'lips')),                    # 10 bikini, pink
    dict(sex='f', skin='olive', hair='long', hair_c=(66, 42, 30), top='dress', top_c=(250, 242, 206), pat=(240, 110, 120),
         bottom='dress', bot_c=(250, 242, 206), shoes='sandals', shoe_c=(200, 150, 90), extras=('strawhat', 'lips')),     # 11 sundress
    # --- the law, and the story's cast
    dict(sex='m', skin='tan', hair='buzz', hair_c=(22, 16, 14), top='uniform', top_c=(30, 32, 40), bottom='trousers',
         bot_c=(26, 28, 34), shoes='dress', shoe_c=(18, 18, 18), extras=('helmet', 'vest')),                               # 12 SWAT
    dict(sex='m', skin='pale', hair='buzz', hair_c=(80, 60, 40), top='uniform', top_c=(96, 110, 64), bottom='trousers',
         bot_c=(86, 98, 58), shoes='dress', shoe_c=(50, 40, 30), extras=('helmet', 'vest'), helmet_c=(86, 100, 58)),       # 13 soldier
    dict(sex='m', skin='olive', hair='short', hair_c=(20, 16, 14), top='hawaii', top_c=(40, 40, 46), pat=(250, 90, 170),
         bottom='trousers', bot_c=(236, 232, 222), shoes='dress', shoe_c=(250, 250, 250), extras=('chain', 'shades')),     # 14 Lenny
    dict(sex='m', skin='fair', hair='curly', hair_c=(196, 120, 60), top='tee', top_c=(120, 140, 90), bottom='shorts',
         bot_c=(150, 130, 90), shoes='sandals', shoe_c=(110, 80, 50), extras=('foilhat', 'socks', 'beardred')),           # 15 Wes
    dict(sex='m', build='big', skin='dark', hair='buzz', hair_c=(20, 14, 12), top='shirt', top_c=(250, 150, 40),
         bottom='trousers', bot_c=(250, 150, 40), shoes='dress', shoe_c=(250, 250, 250), extras=('chain', 'bigshades')),  # 16 Big Mango
    dict(sex='m', skin='brown', hair='short', hair_c=(22, 16, 14), top='tee', top_c=(120, 220, 250), bottom='shorts',
         bot_c=(250, 250, 250), shoes='sneakers', shoe_c=(250, 60, 60), extras=('cap', 'chain'), cap_c=(250, 60, 60)),    # 17 Lil Thumb
    dict(sex='m', build='big', skin='tan', hair='short', hair_c=(236, 236, 230), top='opentee', top_c=(80, 160, 210), pat=(250, 250, 250), under=(250, 250, 244),
         bottom='shorts', bot_c=(230, 214, 170), shoes='flipflops', shoe_c=(60, 60, 70), extras=('captainhat', 'beard')),  # 18 Uncle Cooter
    dict(sex='f', skin='pale', hair='bun', hair_c=(120, 80, 50), top='uniform', top_c=(40, 62, 124), bottom='trousers',
         bot_c=(30, 40, 82), shoes='dress', shoe_c=(22, 22, 22), extras=('badge', 'lips')),                               # 19 Officer Pam
    dict(sex='m', build='big', skin='olive', hair='bald', hair_c=(60, 120, 60), top='shirt', top_c=(70, 140, 66), bottom='trousers',
         bot_c=(70, 140, 66), shoes='dress', shoe_c=(60, 110, 50), extras=('gatorhead',)),                                 # 20 the man in the alligator suit
]

# ---------------------------------------------------------------- painter
class P:
    """draws shapes into a colour image and a part-id map at SS x the size"""
    def __init__(s, w, h):
        s.W, s.H = w * SS, h * SS
        s.unit = s.H                          # 1.0 = the figure's height
        s.cx = s.W / 2
        s.img = Image.new('RGBA', (s.W, s.H), (0, 0, 0, 0))
        s.ids = Image.new('I', (s.W, s.H), 0)
        s.d = ImageDraw.Draw(s.img); s.di = ImageDraw.Draw(s.ids)
        s.n = 0
        s.flat = set()
        s.gid = 0
    def xy(s, x, y): return (s.cx + x * s.unit, y * s.unit)
    def group(s):
        """shapes drawn until end_group() shade as one volume (no seams between them)"""
        s.n += 1; s.gid = s.n
    def end_group(s): s.gid = 0
    def _id(s, flat=False):
        if s.gid: return s.gid
        s.n += 1
        if flat: s.flat.add(s.n)
        return s.n
    def ellipse(s, x, y, rx, ry, c, flat=False):
        i = s._id(flat)
        (X, Y) = s.xy(x, y); RX, RY = rx * s.unit, ry * s.unit
        box = [X - RX, Y - RY, X + RX, Y + RY]
        s.d.ellipse(box, fill=c + (255,)); s.di.ellipse(box, fill=i)
    def poly(s, pts, c, flat=False):
        i = s._id(flat)
        P_ = [s.xy(x, y) for x, y in pts]
        s.d.polygon(P_, fill=c + (255,)); s.di.polygon(P_, fill=i)
    def limb(s, a, b, ra, rb, c, flat=False):
        """a tapered capsule from point a (radius ra) to b (radius rb)"""
        i = s._id(flat)
        (ax, ay), (bx, by) = s.xy(*a), s.xy(*b)
        RA, RB = ra * s.unit, rb * s.unit
        dx, dy = bx - ax, by - ay; L = math.hypot(dx, dy) or 1
        nx, ny = -dy / L, dx / L
        quad = [(ax + nx * RA, ay + ny * RA), (bx + nx * RB, by + ny * RB), (bx - nx * RB, by - ny * RB), (ax - nx * RA, ay - ny * RA)]
        for d in (s.d, s.di):
            f = c + (255,) if d is s.d else i
            d.polygon(quad, fill=f)
            d.ellipse([ax - RA, ay - RA, ax + RA, ay + RA], fill=f)
            d.ellipse([bx - RB, by - RB, bx + RB, by + RB], fill=f)
    def shade(s):
        """each shape as a rounded volume, lit from the upper left"""
        a = np.array(s.img).astype(float)
        ids = np.array(s.ids)
        out = a.copy()
        for i in range(1, s.n + 1):
            m = ids == i
            if not m.any(): continue
            if i in s.flat: continue
            dt = ndimage.distance_transform_edt(m)
            mx = dt.max() or 1
            ys, xs = np.where(m)
            x0, x1 = xs.min(), xs.max(); y0, y1 = ys.min(), ys.max()
            wx = max(1, x1 - x0); wy = max(1, y1 - y0)
            dn = np.sqrt(dt[m] / mx)
            dirx = (xs - x0) / wx - 0.5
            diry = (ys - y0) / wy - 0.5
            k = 0.74 + 0.34 * dn - 0.2 * dirx - 0.06 * diry
            # a soft highlight up and left of centre
            hl = np.exp(-(((xs - (x0 + wx * 0.35)) / (wx * 0.22 + 1)) ** 2 + ((ys - (y0 + wy * 0.3)) / (wy * 0.3 + 1)) ** 2))
            k = k + 0.12 * hl
            out[ys, xs, :3] = np.clip(a[ys, xs, :3] * k[:, None], 0, 255)
        return out.astype(np.uint8)

def skin_of(o): return SKIN[o['skin']]
def has(o, e): return e in o.get('extras', ())

# ---------------------------------------------------------------- the figure
MODE = 'walk'            # 'walk', 'run' (a sprint cycle) or 'aim' (standing, gun held out)

def figure_hi(o, view, phase, w, h):
    """view 0 front, 1 back, 2 side (facing left); phase 0..1 through the walk"""
    run, aim = MODE == 'run', MODE == 'aim'
    if aim: phase = 0.0
    p = P(w, h)
    f = o['sex'] == 'f'
    sk = skin_of(o)
    side = view == 2
    s = math.sin(phase * 2 * math.pi)
    c2 = math.cos(phase * 2 * math.pi)
    # proportions (1.0 = height)
    sh_w = 0.098 if f else 0.112
    waist_w = 0.058 if f else 0.074
    hip_w = 0.094 if f else 0.084
    if o.get('build') == 'athletic': sh_w, waist_w, hip_w = 0.116, 0.076, 0.084
    if o.get('build') == 'curvy': sh_w, waist_w, hip_w = 0.094, 0.052, 0.1
    if o.get('build') == 'big': sh_w, waist_w, hip_w = 0.122, 0.112, 0.1
    if side: sh_w, waist_w, hip_w = 0.058 + (0.008 if o.get('build') == 'athletic' else 0), 0.05 if f else 0.056, 0.066 if f else 0.06
    y_sh, y_waist, y_hip, y_crotch = 0.205, 0.38 if f else 0.4, 0.48, 0.53
    y_knee, y_ankle = 0.735, 0.935
    # ---- legs (far one first)
    bot = o['bottom']; bc = o['bot_c']
    def leg(sign, far):
        if side:
            a = (0.72 if run else 0.0 if aim else 0.42) * s * sign       # thigh swing
            bend = max(0.0, (1.15 if run else 0.7) * math.sin(phase * 2 * math.pi + (0 if sign > 0 else math.pi) + 1.2))
            if aim: a, bend = 0.12 * sign, 0.0                           # a planted stance
            hip = (0.0, y_hip + 0.02)
            knee = (hip[0] - math.sin(a) * (y_knee - y_hip), hip[1] + math.cos(a) * (y_knee - y_hip))
            a2 = a - bend
            ank = (knee[0] - math.sin(a2) * (y_ankle - y_knee), knee[1] + math.cos(a2) * (y_ankle - y_knee))
        else:
            x = sign * (0.04 if f else 0.046)
            lift = max(0.0, (0.11 if run else 0.0 if aim else 0.05) * s * sign)   # the leg coming forward lifts its foot
            spread = 0.008 * abs(s)
            hip = (x, y_hip + 0.02)
            knee = (x + sign * spread * 0.5, y_knee - lift * 0.4)
            ank = (x + sign * spread, y_ankle - lift)
        dk = 0.85 if far else 1.0
        thigh_r, knee_r, ank_r = (0.043 if f else 0.044), 0.03, (0.019 if f else 0.022)
        long_cover = bot in ('jeans', 'trousers')
        legc = tone(bc if long_cover else sk, dk)
        p.limb(hip, knee, thigh_r, knee_r, legc)
        p.limb(knee, ank, knee_r, ank_r, legc)
        if has(o, 'socks'): p.limb((knee[0] * 0.3 + ank[0] * 0.7, knee[1] * 0.3 + ank[1] * 0.7), ank, ank_r + 0.004, ank_r + 0.004, tone((250, 250, 250), dk))
        # clothes on the thigh
        cover = {'shorts': 0.4, 'boardshorts': 0.55, 'hotpants': 0.1, 'skirt': 0.5}.get(bot)
        if cover is not None:
            e = (hip[0] + (knee[0] - hip[0]) * cover, hip[1] + (knee[1] - hip[1]) * cover)
            p.limb(hip, e, thigh_r + 0.008, thigh_r + 0.006, tone(bc, dk))
        # feet
        fx = ank[0] - (0.03 if side else 0.0); fy = ank[1] + 0.03
        sc = o.get('shoe_c')
        if o['shoes'] == 'barefoot': p.ellipse(fx, fy, 0.035 if side else 0.022, 0.014, tone(sk, dk * 0.95))
        elif o['shoes'] == 'flipflops':
            p.ellipse(fx, fy, 0.036 if side else 0.023, 0.013, tone(sk, dk * 0.95))
            p.ellipse(fx, fy + 0.012, 0.038 if side else 0.025, 0.006, tone(sc, dk), flat=True)
        elif o['shoes'] == 'sandals':
            p.ellipse(fx, fy, 0.036 if side else 0.024, 0.015, tone(sk, dk * 0.95))
            p.ellipse(fx, fy + 0.01, 0.038 if side else 0.026, 0.007, tone(sc, dk))
        else:
            p.ellipse(fx, fy, 0.042 if side else 0.027, 0.02 if o['shoes'] == 'sneakers' else 0.016, tone(sc, dk))
    # ---- arms
    tc = o.get('top_c')
    sleeve = {'tee': 0.45, 'opentee': 0.5, 'hawaii': 0.5, 'shirt': 1.0, 'uniform': 1.0, 'polo': 0.45}.get(o['top'])
    def arm(sign, far):
        dk = 0.85 if far else 1.0
        gun = None
        if aim and side:
            # both arms out in front at shoulder height, the gun at the hands
            sh = (0.0, y_sh + 0.02)
            el = (-0.1, y_sh + 0.05 + (0.01 if far else 0.0))
            wr = (-0.18, y_sh + 0.045 + (0.01 if far else 0.0))
            if not far: gun = (wr[0] - 0.025, wr[1] - 0.014)
        elif aim:
            # the gun arm points at the viewer (front) or away (back): foreshortened
            x = sign * (sh_w - 0.01)
            sh = (x, y_sh + 0.02)
            if sign < 0:
                el = (x * 0.55, y_sh + 0.1); wr = (x * 0.12, y_sh + 0.11)
                if view == 0: gun = (wr[0], wr[1] - 0.005)
                else: wr = el
            else:
                el = (x + sign * 0.012, y_sh + 0.16); wr = (x + sign * 0.008, y_sh + 0.3)
        elif side:
            a = (0.8 if run else 0.45) * s * sign                  # opposite the leg on the same side
            sh = (0.0, y_sh + 0.02)
            el = (sh[0] - math.sin(a) * 0.15, sh[1] + math.cos(a) * 0.15)
            if run: a2 = a + 1.55                                  # running: elbows at a right angle, pumping
            else: a2 = a + 0.3 + 0.3 * max(0.0, s * sign)          # the elbow bends forward, more on the forward swing
            wr = (el[0] - math.sin(a2) * 0.13, el[1] + math.cos(a2) * 0.13)
        elif run:
            # from the front or back: elbows out a little, hands pumping up to the chest
            x = sign * (sh_w - 0.01)
            up_ = max(0.0, s * sign)
            sh = (x, y_sh + 0.02)
            el = (x + sign * 0.03, y_sh + 0.14 - up_ * 0.02)
            wr = (x + sign * 0.012, y_sh + 0.25 - up_ * 0.09)
        else:
            x = sign * (sh_w - 0.01)
            sw = 0.02 * s * sign
            sh = (x, y_sh + 0.02)
            el = (x + sign * 0.012, y_sh + 0.16 - abs(sw) * 0.3)
            wr = (x + sign * 0.008 - sw * 0.4, y_sh + 0.3 - abs(sw))
        ur, er, wrr = (0.026 if f else 0.031), (0.02 if f else 0.024), 0.016
        if o.get('build') == 'athletic': ur, er, wrr = 0.034, 0.026, 0.017
        p.limb(sh, el, ur, er, tone(sk, dk))
        p.limb(el, wr, er, wrr, tone(sk, dk))
        p.ellipse(wr[0], wr[1] + 0.014, 0.017, 0.022, tone(sk, dk * 0.97))
        if sleeve:
            if sleeve >= 1.0:
                p.limb(sh, el, ur + 0.006, er + 0.005, tone(tc, dk)); p.limb(el, wr, er + 0.005, wrr + 0.005, tone(tc, dk))
            else:
                e = (sh[0] + (el[0] - sh[0]) * sleeve * 1.6, sh[1] + (el[1] - sh[1]) * sleeve * 1.6)
                p.limb(sh, e, ur + 0.008, ur + 0.006, tone(tc, dk))
        if has(o, 'bracelet') and sign > 0: p.ellipse(wr[0], wr[1] - 0.01, 0.017, 0.006, (250, 210, 80), flat=True)
        if gun:
            gc = (30, 30, 36)
            if side: p.poly([(gun[0] - 0.045, gun[1] - 0.014), (gun[0] + 0.03, gun[1] - 0.014), (gun[0] + 0.03, gun[1] + 0.034), (gun[0] + 0.008, gun[1] + 0.036), (gun[0] + 0.004, gun[1] + 0.008), (gun[0] - 0.045, gun[1] + 0.008)], gc)
            else: p.ellipse(gun[0], gun[1], 0.022, 0.02, gc)
    # back hair (long) behind everything
    hc = o['hair_c']
    hy = 0.09
    if o['hair'] == 'long' and view != 1:
        if side: p.poly([(0.0, 0.04), (0.06, 0.06), (0.07, 0.26), (0.0, 0.27), (-0.02, 0.12)], hc)
        else: p.poly([(-0.075, 0.06), (0.075, 0.06), (0.088, 0.29 if view == 1 else 0.25), (-0.088, 0.29 if view == 1 else 0.25)], hc)
    # far limbs
    if side: leg(-1, True); arm(1, True)
    # torso: shoulders -> waist -> hips, as skin, then the clothes over it
    torso = [(-sh_w, y_sh), (sh_w, y_sh), (waist_w, y_waist), (hip_w, y_hip), (hip_w * 0.85, y_crotch), (-hip_w * 0.85, y_crotch), (-hip_w, y_hip), (-waist_w, y_waist)]
    if side: torso = [(x + (0.012 if y < 0.3 and f else 0.0), y) for x, y in torso]
    if not side: leg(-1, False); leg(1, False)
    else: leg(1, False)
    p.poly(torso, sk)
    if f and o['top'] in ('bikini', 'bare', 'crop') and not side:
        pass
    top = o['top']
    def band(y0, y1, c, widen=0.008):
        pts = []
        for (x, y) in torso:
            yy = min(max(y, y0), y1)
            pts.append((x * 1.0 + (widen if x > 0 else -widen), yy))
        p.poly(pts, c)
    if top in ('tee', 'hawaii', 'shirt', 'uniform', 'polo', 'tank'):
        band(y_sh - 0.005, y_hip + 0.01, tc)
        if top == 'tank' and not side:
            p.poly([(-sh_w - 0.01, y_sh - 0.01), (-sh_w * 0.45, y_sh - 0.01), (-sh_w * 0.55, y_sh + 0.06), (-sh_w - 0.005, y_sh + 0.08)], sk)
            p.poly([(sh_w + 0.01, y_sh - 0.01), (sh_w * 0.45, y_sh - 0.01), (sh_w * 0.55, y_sh + 0.06), (sh_w + 0.005, y_sh + 0.08)], sk)
    elif top == 'opentee':
        band(y_sh - 0.005, y_hip + 0.01, tc)
        if view == 0: p.poly([(-0.04, y_sh), (0.04, y_sh), (0.036, y_hip + 0.01), (-0.036, y_hip + 0.01)], o['under'])
        if side: p.poly([(-0.04, y_sh), (-0.015, y_sh), (-0.02, y_hip), (-0.045, y_hip)], o['under'])
    elif top == 'crop':
        band(y_sh - 0.005, y_sh + 0.13, tc)
    elif top == 'bikini':
        if view == 0:
            for sx in (-1, 1): p.ellipse(sx * 0.03, y_sh + 0.075, 0.032, 0.026, tc)
            p.limb((-0.03, y_sh + 0.06), (0.03, y_sh + 0.06), 0.006, 0.006, tc, flat=True)
        elif view == 1: band(y_sh + 0.06, y_sh + 0.085, tc, 0.006)
        else: p.ellipse(-0.035 if not f else -0.04, y_sh + 0.075, 0.024, 0.026, tc)
    elif top == 'dress':
        band(y_sh + 0.01, y_hip, tc)
    # bottoms over the hips
    if bot in ('jeans', 'trousers', 'shorts', 'boardshorts', 'hotpants'):
        band(y_hip - 0.04, y_crotch + 0.01, bc)
        if bot in ('jeans', 'trousers'): band(y_hip - 0.04, y_hip - 0.028, (70, 50, 38), 0.009)
    elif bot == 'bikini':
        band(y_hip - 0.01, y_crotch + 0.005, bc, 0.004)
    elif bot in ('sarong', 'dress', 'skirt'):
        hem = 0.78 if bot == 'dress' else 0.82
        flare = 0.12 if not side else 0.08
        p.poly([(-hip_w - 0.008, y_hip - 0.05 if bot != 'dress' else y_waist), (hip_w + 0.008, y_hip - 0.05 if bot != 'dress' else y_waist),
                (flare, hem), (-flare, hem)], bc)
    # patterns
    if 'pat' in o and top in ('hawaii', 'opentee', 'dress'):
        import random
        r = random.Random(7)
        for k in range(9):
            px_ = r.uniform(-sh_w * 0.8, sh_w * 0.8); py_ = r.uniform(y_sh + 0.02, y_hip - 0.02)
            if top == 'opentee' and view == 0 and abs(px_) < 0.05: continue
            p.ellipse(px_, py_, 0.012, 0.012, o['pat'], flat=True)
    if 'pat' in o and bot == 'boardshorts':
        for sx in (-1, 1): p.limb((sx * 0.06, y_hip), (sx * 0.06, y_crotch + 0.08), 0.006, 0.006, o['pat'], flat=True)
    if has(o, 'tie') and view == 0: p.poly([(-0.012, y_sh + 0.005), (0.012, y_sh + 0.005), (0.016, y_sh + 0.17), (0.0, y_sh + 0.19), (-0.016, y_sh + 0.17)], (200, 40, 60))
    if has(o, 'badge') and view == 0: p.ellipse(-0.05, y_sh + 0.06, 0.012, 0.014, (250, 210, 70), flat=True)
    if has(o, 'towel'):
        p.poly([(-sh_w - 0.005, y_sh - 0.01), (-sh_w + 0.045, y_sh - 0.01), (-sh_w + 0.04, y_sh + 0.2), (-sh_w, y_sh + 0.2)], (250, 250, 250))
        for yy in (0.06, 0.13): p.limb((-sh_w, y_sh + yy), (-sh_w + 0.04, y_sh + yy), 0.006, 0.006, (60, 160, 230), flat=True)
    if has(o, 'chain') and view == 0:
        for k in range(7):
            a = math.pi * (0.15 + 0.7 * k / 6)
            p.ellipse(math.cos(a) * 0.03, y_sh + 0.01 + math.sin(a) * 0.03, 0.005, 0.005, (250, 214, 90), flat=True)
    # near arms
    if not side: arm(-1, False); arm(1, False)
    else: arm(-1, False)
    # neck and head
    p.limb((0.0, 0.15), (0.0, y_sh + 0.01), 0.022 if f else 0.028, 0.026 if f else 0.032, tone(sk, 0.94))
    hx = -0.01 if side else 0.0
    p.ellipse(hx, hy, 0.064 if side else 0.063, 0.08, sk)
    if side: p.ellipse(hx - 0.05, hy + 0.012, 0.012, 0.016, tone(sk, 0.9))              # the nose
    ink = (36, 26, 32)
    if view == 0:
        ey = hy + 0.005
        if has(o, 'shades') or has(o, 'bigshades'):
            rr = 0.024 if has(o, 'bigshades') else 0.02
            for sx in (-1, 1): p.ellipse(sx * 0.024, ey, rr, rr * 0.75, (24, 20, 30), flat=True)
            p.limb((-0.02, ey), (0.02, ey), 0.004, 0.004, (24, 20, 30), flat=True)
            p.ellipse(-0.03, ey - 0.006, 0.006, 0.004, (170, 170, 210), flat=True)
        else:
            for sx in (-1, 1):
                p.ellipse(sx * 0.022, ey, 0.012, 0.009, (250, 250, 250), flat=True)
                p.ellipse(sx * 0.022 + 0.002, ey, 0.008, 0.009, (70, 50, 40), flat=True)
                p.ellipse(sx * 0.022 + 0.002, ey, 0.004, 0.005, ink, flat=True)
            for sx in (-1, 1): p.limb((sx * 0.012, ey - 0.02 - (0.002 if f else 0)), (sx * 0.035, ey - 0.018), 0.004 if f else 0.006, 0.003 if f else 0.005, tone(hc, 0.8), flat=True)
        p.ellipse(0.0, hy + 0.028, 0.009, 0.012, tone(sk, 0.86))                          # nose
        if has(o, 'lips'): p.ellipse(0.0, hy + 0.05, 0.016, 0.008, (210, 70, 96), flat=True)
        else: p.limb((-0.012, hy + 0.05), (0.012, hy + 0.05), 0.003, 0.003, tone(sk, 0.62), flat=True)
        if f:
            for sx in (-1, 1): p.ellipse(sx * 0.034, hy + 0.03, 0.01, 0.006, tone((250, 140, 140), 1.0), flat=True)
        if has(o, 'stubble'): p.poly([(-0.045, hy + 0.035), (0.045, hy + 0.035), (0.03, hy + 0.07), (-0.03, hy + 0.07)], tone(sk, 0.82), flat=True)
        if has(o, 'hoops'):
            for sx in (-1, 1): p.ellipse(sx * 0.058, hy + 0.035, 0.008, 0.01, (250, 210, 80), flat=True)
    elif side:
        ey = hy + 0.005
        if has(o, 'shades') or has(o, 'bigshades'): p.limb((-0.05, ey), (-0.02, ey), 0.009, 0.008, (24, 20, 30), flat=True)
        else: p.ellipse(-0.036, ey, 0.006, 0.007, ink, flat=True)
        if has(o, 'lips'): p.ellipse(-0.05, hy + 0.05, 0.008, 0.006, (210, 70, 96), flat=True)
        if has(o, 'hoops'): p.ellipse(0.01, hy + 0.035, 0.007, 0.01, (250, 210, 80), flat=True)
    # hair on top
    st = o['hair']
    if view == 1 and st != 'bald':
        # from behind: the whole hairstyle is one shape over the head and the
        # back of the neck (long hair falling to the shoulder blades)
        p.group()
        p.ellipse(hx, hy - 0.004, 0.066, 0.082, hc)
        if st == 'curly':
            for k in range(11):
                a = math.pi * (0.95 + 1.1 * k / 10)
                p.ellipse(hx + math.cos(a) * 0.052, hy - 0.006 + math.sin(a) * 0.06, 0.026, 0.024, hc)
        if st == 'long':
            p.poly([(hx - 0.068, hy), (hx + 0.068, hy), (hx + 0.09, 0.27), (hx + 0.06, 0.3), (hx - 0.06, 0.3), (hx - 0.09, 0.27)], hc)
        if st in ('short', 'curly'):
            p.poly([(hx - 0.056, hy), (hx + 0.056, hy), (hx + 0.04, hy + 0.07), (hx - 0.04, hy + 0.07)], hc)
        if st == 'ponytail': p.limb((0, hy), (0, hy + 0.16), 0.022, 0.012, hc)
        if st == 'bun': p.ellipse(hx, hy - 0.08, 0.032, 0.028, hc)
        p.end_group()
    elif st == 'curly':
        for k in range(9):
            a = math.pi * (1.05 + 0.9 * k / 8)
            p.ellipse(hx + math.cos(a) * 0.05, hy - 0.01 + math.sin(a) * 0.055, 0.024, 0.022, hc)
    elif st in ('short', 'buzz'):
        p.poly([(hx - 0.058, hy + (0.0 if st == 'short' else -0.02)), (hx - 0.05, hy - 0.06), (hx, hy - 0.078), (hx + 0.05, hy - 0.06), (hx + 0.058, hy + (0.0 if st == 'short' else -0.02))], hc)
        if side: p.poly([(hx + 0.01, hy - 0.06), (hx + 0.058, hy - 0.03), (hx + 0.06, hy + 0.04), (hx + 0.02, hy + 0.02)], hc)
    elif st in ('long', 'ponytail', 'bun'):
        p.poly([(hx - 0.062, hy + 0.03), (hx - 0.055, hy - 0.055), (hx, hy - 0.082), (hx + 0.055, hy - 0.055), (hx + 0.062, hy + 0.03), (hx + 0.03, hy - 0.035), (hx - 0.03, hy - 0.035)], hc)
        if side: p.poly([(hx + 0.0, hy - 0.07), (hx + 0.064, hy - 0.03), (hx + 0.07, hy + 0.06), (hx + 0.01, hy + 0.0)], hc)
        if st == 'bun': p.ellipse(hx + (0.03 if side else 0), hy - 0.085, 0.03, 0.026, hc)
        if st == 'ponytail' and side: p.limb((hx + 0.05, hy - 0.03), (hx + 0.1, hy + 0.12), 0.018, 0.01, hc)
    if has(o, 'shadesup') and view != 1: p.limb((hx - 0.04, hy - 0.05), (hx + 0.04, hy - 0.05), 0.008, 0.008, (24, 20, 30), flat=True)
    # hats
    if has(o, 'sunhat') or has(o, 'strawhat'):
        hcol = (250, 250, 236) if has(o, 'sunhat') else (236, 206, 130)
        p.ellipse(hx, hy - 0.05, 0.11, 0.02, hcol)
        p.ellipse(hx, hy - 0.07, 0.06, 0.035, hcol)
        p.limb((hx - 0.058, hy - 0.052), (hx + 0.058, hy - 0.052), 0.006, 0.006, (60, 120, 200) if has(o, 'sunhat') else (220, 90, 90), flat=True)
    if has(o, 'beard') or has(o, 'beardred'):
        bcol = (240, 240, 236) if has(o, 'beard') else (196, 120, 60)
        if view != 1: p.poly([(hx - 0.05, hy + 0.02), (hx + 0.05, hy + 0.02), (hx + 0.04, hy + 0.085), (hx, hy + 0.1), (hx - 0.04, hy + 0.085)] if not side else
                             [(hx - 0.06, hy + 0.02), (hx + 0.01, hy + 0.03), (hx - 0.01, hy + 0.09), (hx - 0.05, hy + 0.08)], bcol)
    if has(o, 'vest'):
        vc = tone(o['top_c'], 0.7)
        p.poly([(-sh_w * 0.85, y_sh + 0.03), (sh_w * 0.85, y_sh + 0.03), (sh_w * 0.8, y_waist + 0.02), (-sh_w * 0.8, y_waist + 0.02)], vc)
        if view != 2: p.limb((-0.04, y_sh + 0.09), (0.04, y_sh + 0.09), 0.006, 0.006, (230, 230, 230), flat=True)
    if has(o, 'helmet'):
        hcl = o.get('helmet_c', (24, 26, 32))
        p.ellipse(hx, hy - 0.035, 0.07, 0.06, hcl)
        if view == 0: p.limb((hx - 0.05, hy - 0.005), (hx + 0.05, hy - 0.005), 0.012, 0.012, (20, 20, 24), flat=True)
    if has(o, 'gatorhead'):
        g = (70, 140, 66); gd = (46, 100, 44)
        p.ellipse(hx, hy - 0.005, 0.075, 0.085, g)
        if view == 0:
            p.ellipse(hx, hy + 0.045, 0.05, 0.035, gd)
            for sx in (-1, 1): p.ellipse(hx + sx * 0.03, hy - 0.05, 0.016, 0.016, (250, 240, 120), flat=True)
            for k in range(5): p.poly([(hx - 0.04 + k * 0.02, hy + 0.03), (hx - 0.03 + k * 0.02, hy + 0.03), (hx - 0.035 + k * 0.02, hy + 0.045)], (250, 250, 250), flat=True)
        elif side:
            p.poly([(hx - 0.02, hy - 0.01), (hx - 0.13, hy + 0.01), (hx - 0.13, hy + 0.04), (hx - 0.02, hy + 0.06)], g)
            for k in range(4): p.poly([(hx - 0.12 + k * 0.025, hy + 0.035), (hx - 0.11 + k * 0.025, hy + 0.035), (hx - 0.115 + k * 0.025, hy + 0.05)], (250, 250, 250), flat=True)
            p.ellipse(hx - 0.02, hy - 0.05, 0.014, 0.014, (250, 240, 120), flat=True)
        else:
            for k in range(3): p.poly([(hx - 0.02, hy - 0.06 + k * 0.05), (hx + 0.02, hy - 0.06 + k * 0.05), (hx, hy - 0.09 + k * 0.05)], gd)
    if has(o, 'foilhat'):
        # tinfoil, crinkled over the whole crown, a little peak on top
        p.ellipse(hx, hy - 0.03, 0.072, 0.062, (206, 210, 222))
        p.poly([(hx - 0.03, hy - 0.08), (hx + 0.03, hy - 0.08), (hx + 0.004, hy - 0.098)], (236, 238, 246))
        for k in range(4): p.limb((hx - 0.05 + k * 0.03, hy - 0.06), (hx - 0.035 + k * 0.03, hy - 0.01), 0.005, 0.005, (250, 250, 255) if k % 2 else (150, 156, 172), flat=True)
    if has(o, 'captainhat'):
        p.ellipse(hx, hy - 0.06, 0.068, 0.035, (250, 250, 248))
        p.limb((hx - 0.06, hy - 0.035), (hx + 0.06, hy - 0.035), 0.012, 0.012, (20, 20, 30))
        if view == 0: p.ellipse(hx, hy - 0.06, 0.012, 0.01, (250, 210, 70), flat=True)
    if has(o, 'cap'):
        cc = o.get('cap_c') or (o['top_c'] if o['top'] == 'uniform' else (30, 40, 90))
        p.ellipse(hx, hy - 0.045, 0.06, 0.04, cc)
        if view == 0: p.ellipse(hx, hy - 0.03, 0.05, 0.012, tone(cc, 0.7))
        elif side: p.limb((hx - 0.04, hy - 0.035), (hx - 0.1, hy - 0.03), 0.01, 0.008, tone(cc, 0.75))
    return p.shade()

def finish(hi, w, h):
    """shrink to size and keep the solid pixels"""
    a = hi.astype(float).reshape(h, SS, w, SS, 4)
    cov = a[..., 3].mean(axis=(1, 3)) / 255.0
    rgb = (a[..., :3] * a[..., 3:4] / 255.0).sum(axis=(1, 3)) / np.maximum(1e-6, a[..., 3].sum(axis=(1, 3))[..., None] / 255.0)
    solid = cov > 0.4
    out = np.zeros((h, w, 4), np.uint8)
    out[..., :3] = np.clip(rgb, 0, 255).astype(np.uint8); out[..., 3] = np.where(solid, 255, 0)
    # no outline: the rim light separates them from the background
    return out

def rim_light(hi, strength):
    """golden-hour poster light: a warm orange edge on the left and along the top
    of the silhouette, violet in the shadow down the right"""
    a = hi[..., 3] > 0
    out = hi.astype(float)
    R = 2 * SS
    near_l = np.zeros_like(a); near_r = np.zeros_like(a); near_t = np.zeros_like(a)
    for k in range(1, R + 1):
        near_l |= a & ~np.roll(a, k, axis=1)
        near_r |= a & ~np.roll(a, -k, axis=1)
        near_t |= a & ~np.roll(a, k, axis=0)
    warm = np.array([255, 178, 112], float); vio = np.array([96, 56, 150], float)
    wm = (near_l | near_t) & ~near_r
    out[wm, :3] = out[wm, :3] * (1 - 0.45 * strength) + warm * 0.45 * strength
    out[near_r, :3] = out[near_r, :3] * (1 - 0.38 * strength) + vio * 0.38 * strength
    # and the whole figure takes a touch of the sunset
    out[a, 0] = np.clip(out[a, 0] * (1 + 0.06 * strength), 0, 255)
    out[a, 2] = np.clip(out[a, 2] * (1 + 0.04 * strength), 0, 255)
    return out.astype(np.uint8)

def figure(o, view, phase, w, h, mode='walk'):
    global MODE
    MODE = mode
    v = 2 if view == 3 else view
    hi = figure_hi(o, v, phase, w, h)
    if view == 3: hi = hi[:, ::-1].copy()
    hi = rim_light(hi, 1.0 if o.get('rim') else 0.55)
    MODE = 'walk'
    return finish(hi, w, h)

def lying(o, w, h, towel=True):
    up = figure(o, 0, 0.0, w, h)
    rot = np.rot90(up, 1)[:, ::-1]                  # w x h -> h x w, head on the right
    cell = np.zeros((h, h, 4), np.uint8)
    if towel and o['bottom'] in ('bikini', 'boardshorts', 'sarong'):
        tc = (250, 120, 60) if o['bottom'] == 'bikini' else (60, 160, 230)
        y0 = h - w - 2
        for y in range(y0 + 2, h - 1):
            for x in range(1, h - 1): cell[y, x, :3] = tc if (x // max(2, h // 12)) % 2 else (250, 250, 250); cell[y, x, 3] = 255
    sub = cell[h - w:h, 0:h]
    m = rot[..., 3] > 0
    sub[m] = rot[m]
    return cell

def quantise(sheet):
    alpha = sheet[..., 3] > 0
    q = Image.fromarray(sheet[..., :3]).quantize(colors=255, method=Image.Quantize.MEDIANCUT).convert('RGB')
    res = np.zeros_like(sheet); res[..., :3] = np.array(q); res[..., 3] = np.where(alpha, 255, 0)
    return res

def preview(sheet, path, scale=3):
    im = Image.fromarray(sheet, 'RGBA')
    big = Image.new('RGB', im.size, (150, 140, 200)); big.paste(im, (0, 0), im)
    big.resize((im.size[0] * scale, im.size[1] * scale), Image.NEAREST).save(path)

def main():
    HW, HH = 32, 64
    # per view: 4 walk frames, 4 run frames, 1 aiming; then the lying cell
    heroes = np.zeros((HH * 2, HW * 36 + HH, 4), np.uint8)
    for r, o in enumerate((DEX, ROXY)):
        for view in range(4):
            cells = [figure(o, view, fr / 4.0, HW, HH) for fr in range(4)] + \
                    [figure(o, view, fr / 4.0, HW, HH, 'run') for fr in range(4)] + [figure(o, view, 0.0, HW, HH, 'aim')]
            for k, c in enumerate(cells):
                heroes[r * HH:(r + 1) * HH, (view * 9 + k) * HW:(view * 9 + k + 1) * HW] = c
        heroes[r * HH:(r + 1) * HH, HW * 36:HW * 36 + HH] = lying(o, HW, HH)
    heroes = quantise(heroes)
    Image.fromarray(heroes, 'RGBA').save(os.path.join(HERE, 'heroes.png'))
    PW_, PH_ = 24, 48
    # columns: 8 walk cells, lying on a towel (sunbathing), lying flat (knocked down)
    peds = np.zeros((PH_ * len(CROWD), PW_ * 8 + PH_ * 2, 4), np.uint8)
    for r, o in enumerate(CROWD):
        for view in range(4):
            for fr in range(2):
                peds[r * PH_:(r + 1) * PH_, (view * 2 + fr) * PW_:(view * 2 + fr + 1) * PW_] = figure(o, view, fr * 0.5 + 0.0, PW_, PH_)
        peds[r * PH_:(r + 1) * PH_, PW_ * 8:PW_ * 8 + PH_] = lying(o, PW_, PH_)
        peds[r * PH_:(r + 1) * PH_, PW_ * 8 + PH_:PW_ * 8 + PH_ * 2] = lying(o, PW_, PH_, towel=False)
    peds = quantise(peds)
    Image.fromarray(peds, 'RGBA').save(os.path.join(HERE, 'peds.png'))
    os.makedirs('/tmp/gt6', exist_ok=True)
    preview(heroes, '/tmp/gt6/heroes_sheet.png', 3)
    preview(peds, '/tmp/gt6/peds_sheet.png', 2)
    print('heroes.png %dx%d, peds.png %dx%d' % (heroes.shape[1], heroes.shape[0], peds.shape[1], peds.shape[0]))

if __name__ == '__main__':
    main()
