"""The name on the title page -> assets/wordmark.png: slanted block letters, gold, with a deep edge.   wordmark.py WORD NAME"""
import sys, os; from PIL import Image, ImageDraw, ImageFont, ImageChops
A = os.path.dirname(os.path.abspath(__file__)) + '/../assets/'; W, NAME = sys.argv[1:3] if len(sys.argv) > 2 else ('KICKABOUT', 'wordmark'); K = 8; f = ImageFont.truetype(os.path.expanduser('~/thumby-color/CueVR/assets/ball-fonts/Bungee-Regular.ttf'), 20 * K)
b = f.getbbox(W); m = Image.new('L', (b[2] - b[0] + 60 * K, 24 * K), 0); ImageDraw.Draw(m).text((30 * K - b[0], 3 * K - b[1]), W, font=f, fill=255); CUT = float(os.environ.get('CUT', 4.6)); d_ = ImageDraw.Draw(m)
for i, c in enumerate(W):      # a K needs open notches, or it reads like an H when it is this small
    if c == 'K':
        x0 = 30 * K + f.getlength(W[:i]) - b[0]; g = f.getbbox('K'); l, r, t, u = x0 + g[0], x0 + g[2], 3 * K + g[1] - b[1], 3 * K + g[3] - b[1]; w_, h_ = r - l, u - t; c_ = l + w_ * .60
        d_.polygon([(c_ - CUT * K / 2, t - 2), (c_ + CUT * K / 2, t - 2), (l + w_ * .44, t + h_ * .42)], fill=0); d_.polygon([(c_ - CUT * K / 2, u + 2), (c_ + CUT * K / 2, u + 2), (l + w_ * .44, u - h_ * .42)], fill=0); d_.polygon([(r + 2, t + h_ * .26), (r + 2, u - h_ * .26), (l + w_ * .74, t + h_ * .5)], fill=0)
m = m.transform(m.size, Image.AFFINE, (1, .22, -.22 * 12 * K, 0, 1, 0), Image.BICUBIC); m = m.crop(m.getbbox()); w = min(118, round(m.width / K)); m = m.resize((w, 16), Image.LANCZOS).point(lambda v: 255 if v > 118 else 0)
S = (w + 6, 23); pad = Image.new('L', S, 0); pad.paste(m, (3, 1)); g = lambda dx, dy: ImageChops.offset(pad, dx, dy); edge = pad
for dx in (-1, 0, 1):
    for dy in (-1, 0, 1, 2, 3): edge = ImageChops.lighter(edge, g(dx, dy))
low = ImageChops.lighter(edge, ImageChops.offset(edge, 0, 1)); o = Image.new('RGBA', S, (0, 0, 0, 0)); q = o.load(); P, E, L = pad.load(), edge.load(), low.load(); R = [(255, 255, 236), (255, 250, 200), (255, 238, 140), (255, 226, 92), (255, 212, 64), (255, 194, 48), (250, 164, 40), (240, 128, 40)]
for y in range(S[1]):
    for x in range(S[0]):
        if P[x, y]: q[x, y] = R[min(7, (y - 1) // 2)] + (255,) if P[x, max(0, y - 1)] or y < 3 else (255, 255, 255, 255)
        elif E[x, y]: q[x, y] = (150, 30, 70, 255) if y < S[1] - 3 and P[x, max(0, y - 1)] else (96, 18, 62, 255)
        elif L[x, y]: q[x, y] = (30, 10, 46, 255)
o.save(A + NAME + '.png'); print(S)
