"""what the screens are furnished with: gold stars that turn, medals for the chart, tools, buttons (../ui.png), and the lettering (../../src/letters.h).  python3 gen_ui.py"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); os.chdir(os.path.dirname(os.path.abspath(__file__)))
from gen_things import *; from trace import picture
OUT = os.environ.get('UI', '..'); q = 12
def star(w, r, ph, gold_=1, up=0.):
    """a five-pointed star with ten faces, turning a little from side to side"""
    x, y = grid(w, q); an = .55 * math.sin(TAU * ph); c = math.cos(an); u = x / c; v = y - r * .06; a = np.arctan2(v, u) + math.pi / 2; k = np.floor((a / TAU * 5 + .5)); f = a - k * TAU / 5; R = np.hypot(u, v); ri = .47; px, py = np.abs(np.sin(f)) * R, np.cos(f) * R; nx, ny = 1 - ri * math.cos(math.pi / 5), ri * math.sin(math.pi / 5); ln = math.hypot(nx, ny); d = (r * 1.0 * ny - (px * nx + py * ny) + 0) / ln; al = d > 0; sd = np.sign(np.sin(f)); g = k * TAU / 5 - math.pi / 2; na = g + sd * (math.pi / 2 - math.atan2(ny, nx)) ; nn = np.stack([np.cos(na) * c + .9 * math.sin(an), np.sin(na), np.full_like(x, .95)], -1); nn /= np.linalg.norm(nn, axis=-1, keepdims=True); l = np.clip(nn @ LT, 0, 1); t = np.clip(l * .95 + .06 + up, 0, 1); bev = np.clip(1 - d / (r * .085), 0, 1); t = np.clip(t + bev * .20 * (l > .5) - bev * .16 * (l <= .5), 0, 1)
    run = GOLD if gold_ else [(0, (22, 12, 42)), (.4, (54, 40, 82)), (.8, (96, 80, 130)), (1, (150, 134, 180))]; o = cr(run, t); 
    if gold_: s = np.clip(1 - np.abs(u + v * .5 - (ph * 4 - 2) * r) / (r * .16), 0, 1); o = lerp(o, (255, 255, 246), s * .75)
    return picture(np.clip(o / 255, 0, 1), al.astype(float), q, (70, 22, 14) if gold_ else (16, 8, 30), .9, 1.)
def medal(w, on=1):
    x, y = grid(w, q); r = np.hypot(x, y); R = w / 2 - .7; b = 1.35 + w * .035; h = np.clip(1 - ((r - (R - b)) / b) ** 2, 0, 1) ** .5; a = np.arctan2(y, x); s = np.sign(R - b - r) * np.sqrt(1 - h * h + 1e-6); l = np.clip(.46 + .44 * np.cos(a + 2.25) * -s + .2 * h, 0, 1); o = cr(GOLD if on else [(0, (26, 22, 44)), (.4, (74, 74, 104)), (.75, (146, 150, 180)), (1, (226, 230, 246))], l); inn = r < R - 2 * b; v = np.clip(.55 - (y / R) * .4 - r / R * .3, 0, 1); I = lerp((34, 8, 40), (110, 34, 92), v) if on else lerp((20, 18, 38), (62, 60, 92), v); o = np.where(inn[..., None], I, o); sh = np.clip(1 - np.abs(r - (R - 2 * b)) / .7, 0, 1); o = o * (1 - .55 * sh[..., None]); return picture(np.clip(o / 255, 0, 1), (r < R).astype(float), q, (24, 8, 26), .7, 1.)
def button(ch, c):
    w = 11; x, y = grid(w, q); r = np.hypot(x, y + .2); l = np.clip(.62 - (x * .35 + y * .75) / 8 - np.clip(r - 3.6, 0, 9) * .22, 0, 1); im = picture(cr([(0, mix(c, (10, 0, 30), .7)), (.45, c), (1, mix(c, (255, 255, 255), .75))], l) / 255, (r < 4.9).astype(float), q, mix(c, (10, 0, 30), .8), .8, 1.); G_ = dict(A=('.###.', '#...#', '#####', '#...#', '#...#'), B=('####.', '#...#', '####.', '#...#', '####.'))[ch]; a = np.asarray(im).copy()
    for j, row in enumerate(G_):
        for i, z in enumerate(row):
            if z == '#': a[3 + j, 3 + i, :3] = (255, 252, 240); a[4 + j, 3 + i, :3] = np.where((np.arange(3) < 0) | (j < 4 and G_[j + 1][i] == '#'), a[4 + j, 3 + i, :3], a[4 + j, 3 + i, :3] * .6)
    return Image.fromarray(a)
def tool(k, w=21):
    im = Image.new('RGBA', (w * S, w * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im); K = (30, 10, 34)
    if k == 0:
        H = [(3.4, 17.6), (12.2, 8.6)]; LN(d, H, 3.6, fill=K); LN(d, H, 2.4, fill=(150, 78, 40)); LN(d, [(3.2, 16.9), (11.6, 8.2)], .8, fill=(240, 176, 104)); P = [(6.6, 5.4), (11.4, 1.2), (19.2, 9.0), (15.0, 13.6)]; PG(d, [(12.9 + (a - 12.9) * 1.16, 7.3 + (b - 7.3) * 1.16) for a, b in P], fill=K); PG(d, P, fill=(150, 162, 200)); PG(d, [(6.6, 5.4), (11.4, 1.2), (13.3, 3.1), (8.6, 7.4)], fill=(255, 255, 255)); PG(d, [(8.6, 7.4), (13.3, 3.1), (17.2, 7.0), (12.8, 11.4)], fill=(204, 216, 240)); LN(d, [(8.0, 5.9), (11.6, 2.6)], .7, fill=(255, 255, 255)); LN(d, [(9.6, 8.2), (14, 4.2)], .4, fill=(110, 116, 156))
    if k == 1:
        for c, o, ww in ((K, 0, 4.2), ((40, 150, 226), 0, 2.8), ((150, 236, 255), -.45, 1.0)):
            for a in (200, 20): d.arc(((4.2 + o) * S, (4.2 + o) * S, (16.8 + o) * S, (16.8 + o) * S), a, a + 122, fill=c, width=int(ww * S))
        for sx in (1, -1): f = lambda a, b: (10.5 + sx * a, 10.5 + sx * b); PG(d, [f(8.9, -.6), f(1.9, -.4), f(6.4, 6.2)], fill=K); PG(d, [f(7.6, .3), f(3.5, .4), f(6.2, 4.4)], fill=(170, 240, 255))
    if k == 2:
        PG(d, [(3.2, 9.4), (10.5, 6.6), (17.8, 9.4), (16.4, 18.8), (4.6, 18.8)], fill=K); PG(d, [(4.2, 10), (10.5, 7.8), (16.8, 10), (15.6, 18), (5.4, 18)], fill=(206, 70, 90)); PG(d, [(4.2, 10), (10.5, 7.8), (10.5, 18), (5.4, 18)], fill=(240, 120, 130)); LN(d, [(5, 14), (16, 14)], 1.2, fill=(255, 206, 96))
        for x, y, r, c in ((7, 6.6, 2.6, (80, 210, 255)), (13.6, 6.2, 2.7, (120, 240, 130)), (10.3, 4.0, 2.7, (255, 214, 80))): E(d, x, y, r + .7, fill=K); E(d, x, y, r, fill=mix(c, (20, 0, 60), .25)); E(d, x - .4, y - .4, r * .66, fill=c); E(d, x - .9, y - 1.0, r * .28, fill=(255, 255, 255))
    return im.resize((w, w), Image.LANCZOS)
def sheet():
    A = Image.new('RGBA', (240, 56), (0, 0, 0, 0))
    for f in range(8): A.paste(star(28, 13.0, f / 8, 1, .17), (28 * f, 0))
    for im, x in ((star(28, 13.0, 0, 0), 0), (medal(27), 28), (medal(19), 56), (medal(19, 0), 76), (tool(0), 96), (tool(1), 118), (tool(2), 140), (button('A', (40, 170, 90)), 162), (button('B', (226, 60, 80)), 174), (star(11, 5.2, 0, 1, .26), 186), (star(11, 5.0, 0, 0), 198), (star(7, 3.6, 0, 1, .34), 210)): A.paste(im, (x, 28))
    pal(A).save(OUT + '/ui.png'); A_ = '..'
    m = Image.open(A_ + '/mini.png').convert('RGBA'); M = Image.new('RGBA', (28 * 11, 11), (0, 0, 0, 0)); M.paste(m.crop((0, 0, 264, 11)), (0, 0))      # the buttons and small stars live with the small stones: they are always at hand
    for i, im in enumerate((button('A', (40, 170, 90)), button('B', (226, 60, 80)), star(11, 5.2, 0, 1, .22), star(11, 5.2, 0, 0))): M.paste(im, (264 + 11 * i, 0))
    pal(M).save(A_ + '/mini.png'); t = Image.open(A_ + '/things.png').convert('RGBA')
    for i in (0, 1): t.paste(star(15, 7.1, 0, 1 - i, .16 * (1 - i)), ((33 + i) % 6 * 15, (33 + i) // 6 * 15))
    pal(t).save(A_ + '/things.png')
T_ = '/usr/share/texmf/fonts/opentype/public/tex-gyre/'; FONTS = [('BODY', '/usr/share/fonts/truetype/dejavu/DejaVuSerifCondensed-Bold.ttf', 8, range(32, 127), 1.45), ('HEAD', T_ + 'texgyrepagella-bold.otf', 14, range(32, 127), 1.25), ('NUM', T_ + 'texgyrepagella-bold.otf', 19, [32] + list(range(48, 58)), 1.2)]
# a few letters the machine draws badly at this size, by hand
HAND = {'c': ('0FFD', 'AF00', 'AF00', '0FFB'), ':': ('FF', '00', '00', 'FF'), '4': ('000FF', '00D3F', '0D30F', 'FFFFF', '000AF', '000AF')}
def letters():
    o = ['/* GENERATED by assets/art/gen_ui.py: the lettering. High four bits: the dark edge; low four: the letter. DejaVu Serif Condensed and TeX Gyre Pagella, both free to use. */', 'typedef struct { uint8_t h, from, n; const uint8_t *adv, *w; const int8_t *x; const uint16_t *at; const uint8_t *px; } Face;']
    for name, f, sz, cs, gain in FONTS:
        F = ImageFont.truetype(f, sz); asc, desc = F.getmetrics(); top = min(F.getbbox(chr(c))[1] for c in cs if c > 32); bot = max(F.getbbox(chr(c))[3] for c in cs if c > 32); H = bot - top + 3; adv = []; W_ = []; X = []; at = []; px = []; full = range(cs[0], cs[-1] + 1)
        for c in full:
            if c not in cs: adv.append(0); W_.append(0); X.append(0); at.append(len(px)); continue
            ch = chr(c); b = F.getbbox(ch); w = max(0, b[2] - b[0]); adv.append(int(round(F.getlength(ch)))); 
            if c == 32: W_.append(0); X.append(0); at.append(len(px)); continue
            im = Image.new('L', (w + 2, H), 0); ImageDraw.Draw(im).text((1 - b[0], 1 - top), ch, font=F, fill=255); a = np.asarray(im, float) / 255; a = np.clip((a - .24) / .56, 0, 1) if name == 'BODY' and not ch.isdigit() else np.clip(a * gain, 0, 1)
            if name == 'BODY' and ch in HAND: a[:] = 0; r0 = 4 if len(HAND[ch]) == 4 else 2; H_ = np.array([[int(q, 16) / 15 for q in r_] for r_ in HAND[ch]]); a[r0:r0 + len(H_), 1:1 + H_.shape[1]] = H_
            e = np.zeros_like(a)
            for dx, dy, k in ((1, 0, 1), (-1, 0, 1), (0, 1, 1), (0, -1, 1), (1, 1, .9), (-1, 1, .7), (1, -1, .5), (-1, -1, .5)): e = np.maximum(e, np.roll(np.roll(a, dy, 0), dx, 1) * k)
            W_.append(w + 2); X.append(b[0] - 1); at.append(len(px)); px += [int(round(p * 15)) << 4 | int(round(t * 15)) for p, t in zip(e.flat, a.flat)]
        n = name; o += ['static const uint8_t %s_adv[] = { %s };' % (n, ', '.join(map(str, adv))), 'static const uint8_t %s_w[] = { %s };' % (n, ', '.join(map(str, W_))), 'static const int8_t %s_x[] = { %s };' % (n, ', '.join(map(str, X))), 'static const uint16_t %s_at[] = { %s };' % (n, ', '.join(map(str, at))), 'static const uint8_t %s_px[] = { %s };' % (n, ','.join(map(str, px))), 'static const Face %s = { %d, %d, %d, %s_adv, %s_w, %s_x, %s_at, %s_px };' % (n, H, cs[0], len(adv), n, n, n, n, n)]; print(name, 'height', H, 'bytes', len(px))
    open(('../../src' if OUT == '..' else OUT) + '/letters.h', 'w').write('\n'.join(o) + '\n')
if __name__ == '__main__': sheet(); letters()
