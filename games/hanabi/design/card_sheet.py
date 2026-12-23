# every card, grouped by rarity and drawn as in the game: python3 design/card_sheet.py out.png <folder of icon options>
import sys, os, re, subprocess, tempfile; from PIL import Image, ImageDraw, ImageFont
H = os.path.dirname(os.path.abspath(__file__)); G = os.path.join(H, '..'); big = Image.open(G + '/assets/bigcards.png').convert('RGB'); g = open(G + '/src/game.c').read()
src = '#include <stdio.h>\n#include "rules.h"\nint main(void){for(int i=0;i<NCARD;i++)printf("%d|%s|%d|%d|%d|%d|%d\\n",i,CARDS[i].name,RARITY[i],CARDS[i].style,CARDS[i].kind==K_SHELL,CARDS[i].bright,CARDS[i].cost);}'
d = tempfile.mkdtemp(); open(d + '/a.c', 'w').write(src); subprocess.check_call(['gcc', '-w', '-DDESIGN', '-I' + G + '/src', d + '/a.c', G + '/src/rules.c', '-lm', '-o', d + '/a']); C = [l.split('|') for l in subprocess.check_output([d + '/a'], text=True).split('\n') if l]
ids = re.findall(r'C_[A-Z0-9]+', re.sub(r'/\*.*?\*/', '', re.search(r'enum\s*\{\s*(C_PEONY.*?)\}', open(G + '/src/rules.h').read(), re.S)[1], flags=re.S)); T = dict(re.findall(r'\[(C_\w+)\] = "([^"]*)"', g))
ST = ['ANY DECK', 'CHAIN', 'WILLOW', 'SMOKE', 'FINALE', 'MIRROR', 'COLOUR']; EC = [(196, 180, 150), (240, 84, 84), (250, 190, 70), (180, 146, 240), (255, 134, 60), (76, 200, 196), (240, 120, 210)]; RC = [(176, 176, 190), (64, 160, 255), (255, 190, 32)]; RP = [(236, 232, 226), (200, 228, 255), (255, 232, 160)]
F = lambda n, b=1: ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf' % ('-Bold' if b else ''), n); CW, CH, N = 236, 330, 7; W = N * CW + 40
g3 = [sorted([c for c in C if int(c[2]) == r], key=lambda c: (int(c[3]), int(c[0]))) for r in range(3)]; H_ = 90 + sum(64 + -(-len(q) // N) * CH for q in g3) + 420; o = Image.new('RGB', (W, H_), (18, 12, 38)); D = ImageDraw.Draw(o); y = 20
D.text((24, y), 'HANABI: ALL %d CARDS' % len(C), font=F(38), fill=(255, 226, 150)); y += 70
def wrap(t, f, w):
    L = ['']
    for q in t.split(): L = L[:-1] + [(L[-1] + ' ' + q).strip()] if D.textlength(L[-1] + ' ' + q, font=f) < w else L + [q]
    return L
for r, q in enumerate(g3):
    D.text((24, y + 10), ('COMMON', 'UNCOMMON', 'RARE')[r] + '  (%d)' % len(q), font=F(28), fill=RC[r]); y += 64
    for k, c in enumerate(q):
        i = int(c[0]); x = 24 + k % N * CW; z = y + k // N * CH; D.rectangle((x, z, x + 219, z + 316), fill=RC[r]); D.rectangle((x + 5, z + 5, x + 214, z + 311), fill=RP[r]); a = big.crop((i % 5 * 36, i // 5 * 32, i % 5 * 36 + 36, i // 5 * 32 + 32)).resize((210, 187), 0); o.paste(a, (x + 5, z + 5)); D.rectangle((x + 5, z + 189, x + 214, z + 193), fill=RC[r])
        D.text((x + 110, z + 208), c[1], font=F(15), fill=(40, 14, 36), anchor='mm'); D.text((x + 110, z + 226), ST[int(c[3])] + ('   LIGHT ' + c[5] if c[4] == '1' else '   LASTS') + '   COST ' + c[6], font=F(11), fill=tuple(int(v * .55) for v in EC[int(c[3])]), anchor='mm')
        for m, l in enumerate(wrap(T.get(ids[i], ''), F(11, 0), 200)[:5]): D.text((x + 110, z + 244 + m * 14), l, font=F(11, 0), fill=(40, 14, 36), anchor='mm')
    y += -(-len(q) // N) * CH
if len(sys.argv) > 2:
    D.text((24, y + 10), 'ICON OPTIONS  (big, and at the real size)', font=F(28), fill=(255, 226, 150)); y += 60
    for k, (n, p) in enumerate([('NOW', G + '/icon.png')] + [(q.upper(), sys.argv[2] + '/icon_%s.png' % q) for q in 'abcd']): i = Image.open(p).convert('RGB'); o.paste(i.resize((240, 240), 0), (24 + k * 325, y)); o.paste(i, (24 + k * 325 + 250, y)); D.text((24 + k * 325, y + 262), n, font=F(26), fill=(255, 255, 255), anchor='lm')
o.save(sys.argv[1]); print(o.size, [len(q) for q in g3], [i for i in ids if i not in T and i != 'C_PEONY'][:9])
