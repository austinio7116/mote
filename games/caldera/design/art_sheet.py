#!/usr/bin/env python3
"""Every picture in the game on labelled pages: python3 design/art_sheet.py OUTFOLDER"""
import os, re, sys
from PIL import Image, ImageDraw, ImageFont
G = os.path.dirname(os.path.abspath(__file__)) + '/../'; A, P = G + 'assets/', G + 'paintings/'; OUT = sys.argv[1]; os.makedirs(OUT, exist_ok=True); sys.path.insert(0, A); sys.dont_write_bytecode = True
from tables import REALMS
W = 1960; BG = (22, 20, 34)
def font(s, b=0):
    for f in ('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf' % ('-Bold' if b else ''),):
        if os.path.exists(f): return ImageFont.truetype(f, s)
    return ImageFont.load_default()
F1, F2, F3 = font(34, 1), font(22, 1), font(15)
def cell(n, w, h, i, j=0, folder=A): return Image.open(folder + n + '.png').convert('RGBA').crop((i * w, j * h, i * w + w, j * h + h))
class Page:
    def __init__(s, title, note=''): s.im = Image.new('RGB', (W, 9000), BG); s.d = ImageDraw.Draw(s.im); s.y = 24; s.d.text((30, s.y), title, fill=(255, 214, 120), font=F1); s.d.text((30, s.y + 44), note, fill=(170, 170, 200), font=F3); s.y += 78
    def head(s, t): s.y += 10; s.d.text((30, s.y), t, fill=(150, 220, 255), font=F2); s.y += 36
    def row(s, items, k, gap=14, bg=(44, 40, 60)):                            # items: (picture, label)
        x = 30; hh = 0
        for m, t in items:
            w, h = m.width * k, m.height * k; tw = max(w, int(s.d.textlength(t, font=F3)) if t else 0)
            if x + tw > W - 20: x = 30; s.y += hh + 30; hh = 0
            q = Image.new('RGB', (w, h), bg); r = m.resize((w, h), Image.NEAREST).convert('RGBA'); q.paste(r, (0, 0), r); s.im.paste(q, (x, s.y)); s.d.text((x, s.y + h + 3), t, fill=(205, 205, 220), font=F3); x += tw + gap; hh = max(hh, h)
        s.y += hh + 34
    def save(s, n): m = s.im.crop((0, 0, W, s.y + 10)); m.save(f'{OUT}/{n}.png'); print(n, m.size); return m
words = open(G + 'src/words.h').read(); CH = re.findall(r'\{ C_(\w+), (\d), "([^"]+)"', words); MT = re.findall(r'\{ "([^"]+)", "[^"]+", \{ \{ "', words); GD = re.findall(r'"([^"]+)"', re.search(r'GUARD\[5\] = \{([^}]+)\}', words)[1]); PN = re.findall(r'\{ "(\w+ PEARL)"', words); RN = [r['name'].title() for r in REALMS]; pages = []
p = Page('CALDERA  1 / 5   Behind the rooms, and the screens', 'Fixed in place from side to side; it only climbs with you.'); p.head('Behind each realm (128 x 320)'); p.row([(Image.open(P + 'back%d.png' % i), RN[i]) for i in range(5)], 2, 50); p.head('Screens between the rooms (128 x 128)'); p.row([(Image.open(P + n + '.png'), t) for n, t in (('gates', 'Two ways up'), ('market', 'The market'), ('altar', 'Choosing a blessing'))], 4, 40); p.head('Title and story'); p.row([(Image.open(P + n + '.png'), t) for n, t in (('wake', 'Title (the lava runs over this in the game)'), ('sleep', 'Story, and behind the menus'), ('saved', 'The ending'))], 4, 40); p.row([(Image.open(A + 'logo.png'), 'Logo'), (Image.open(G + 'icon.png').convert('RGBA'), 'Game icon')], 5); pages.append(p.save('1_backgrounds_and_screens'))
p = Page('CALDERA  2 / 5   All 45 rooms', 'The rock of every room over its background. Red and green in the source only mark running lava and blinking windows; here they have their colours.')
for r in range(5):
    p.head(RN[r]); L = []
    for i in range(9):
        b = Image.open(P + 'back%d.png' % r).convert('RGB').crop((0, 20 + i * 18, 128, 164 + i * 18)); q = Image.open(P + 'realm%d.png' % r).convert('RGBA').crop((0, i * 144, 128, i * 144 + 144)); X = q.load()
        for y in range(144):
            for x in range(128):
                c = X[x, y]
                if c[3] and c[0] >= 248 and c[1] == 0 and c[2] < 96: t = (c[2] // 8) / 11; X[x, y] = (255, int(90 + 150 * abs(1 - 2 * t)), int(20 + 90 * abs(1 - 2 * t)), 255)
                elif c[3] and c[1] >= 252 and c[0] == 0 and c[2] < 80: X[x, y] = (214, 190, 255, 255)
        b.paste(q, (0, 0), q); L.append((b, REALMS[r]['rooms'][i]['name'].title() if i < 8 else "Guardian's room"))
    p.row(L, 3, 8)
pages.append(p.save('2_all_rooms'))
p = Page('CALDERA  3 / 5   Guardians and everything in the rooms', 'No black borders on anything.'); p.head('Guardians (60 x 46)'); p.row([(cell('bosses', 60, 46, i, 0, P), GD[i].title()) for i in range(5)], 6, 10); p.head("What guardians use"); p.row([(cell('hammer', 36, 48, 0), 'Hammer'), (cell('hammer', 36, 48, 1), 'White hot'), (cell('fist', 21, 21, 0), "Smith's fist")] + [(cell('sats', 19, 19, i), t) for i, t in ((0, "Queen's shard"), (1, "Heart's stone"))] + [(cell('shots', 15, 15, i * 3), 'Shot, realm %d' % (i + 1)) for i in range(5)], 5)
p.head('Bumpers: at rest, struck'); p.row([(cell('bumps', 21, 21, i), RN[i // 2] if i % 2 == 0 else '') for i in range(10)], 6); p.head('Targets: burning, cooled, asleep'); p.row([(cell('runes', 15, 15, i), RN[i // 3] if i % 3 == 0 else '') for i in range(15)], 6, 6); p.head('Lamps: burning, cooled'); p.row([(cell('lamps', 15, 19, i), RN[i // 2] if i % 2 == 0 else '') for i in range(10)], 6); p.head('Creatures (two steps each), and the thief'); p.row([(cell('foes', 21, 19, i), RN[i // 2] if i % 2 == 0 else '') for i in range(10)] + [(cell('imp', 23, 21, i), 'Thief' if i == 0 else '') for i in range(3)], 5, 10)
p.head('Drop plates: up, down'); p.row([(cell('tiles', 15, 17, i), RN[i // 2] if i % 2 == 0 else '') for i in range(10)], 6); p.head('Trial pieces'); p.row([(cell('bells', 23, 23, i), 'Bell' if i == 0 else '') for i in range(4)] + [(cell('seals', 25, 25, i), 'Door' if i == 0 else '') for i in range(4)] + [(cell('clams', 23, 21, i), 'Clam' if i == 0 else '') for i in range(3)], 5, 8); p.row([(cell('braziers', 19, 23, i), 'Brazier' if i == 0 else '') for i in range(4)] + [(cell('springs', 23, 23, i), 'Spring' if i == 0 else '') for i in range(4)] + [(cell('weights', 25, 19, i), 'Weight' if i == 0 else '') for i in range(2)] + [(cell('cups', 21, 19, i), 'Cup' if i == 0 else '') for i in range(2)], 5, 8); p.row([(cell('blocks', 15, 15, i), 'Blocks' if i == 0 else '') for i in range(4)] + [(cell('gear', 29, 29, 0), 'Wheel'), (cell('perch', 17, 8, 0), 'Nest')] + [(cell('swirl', 23, 23, i), 'Whirlpool' if i == 0 else '') for i in range(3)] + [(cell('vent', 25, 25, i), ('Way up, shut', 'open', '')[i]) for i in range(3)], 5, 10)
p.head('Pearls, hearts, shards'); p.row([(cell('pearl', 11, 11, i), (PN[i].title() if i < 5 else 'Small pearl')) for i in range(6)] + [(cell('hearts', 9, 9, i), ('Heart', 'Empty', '')[i]) for i in range(2)] + [(cell('shards', 9, 9, i), 'Shard' if i == 0 else '') for i in range(4)], 8); pages.append(p.save('3_guardians_and_pieces'))
p = Page('CALDERA  4 / 5   All 36 blessings (36 x 36)', 'Gold names are rare.')
for g, t in (('SAFE', 'Safety'), ('POWER', 'Power'), ('AIM', 'Control'), ('LUCK', 'Riches')): p.head(t); p.row([(cell('cards', 36, 36, 0, i), c[2].title() + ('  *rare' if c[1] == '1' else '')) for i, c in enumerate(CH) if c[0] == g], 6, 16)
pages.append(p.save('4_blessings'))
p = Page('CALDERA  5 / 5   The people you meet, and the icons'); p.head('Meetings (56 x 56)'); p.row([(cell('people', 56, 56, i), MT[i].title().replace("'S", "'s")) for i in range(8)], 8, 26); T = ['Cool the fires', 'Run the loop', 'Follow the light', 'Light the lanes', 'Break the door', 'Carry water', 'Catch the thief', 'Drop the plates', 'Raise the weights', 'Guardian']; p.head('Trials on the gates (23 x 23)'); p.row([(cell('icons', 23, 23, i), T[i]) for i in range(10)], 6, 14); p.head('What a room pays'); p.row([(cell('icons', 23, 23, 10 + i), t) for i, t in enumerate(('Blessing', 'Rare blessing', 'Heart', 'Shards', 'Market', 'Meeting'))], 6, 20); p.head('Curses'); p.row([(cell('icons', 23, 23, 17 + i), t) for i, t in enumerate(('Hungry lava', 'Short arms', 'Darkness', 'Heavy air', 'Ember rain', 'Restless fire'))], 6, 20); pages.append(p.save('5_people_and_icons'))
o = Image.new('RGB', (W, sum(m.height for m in pages)), BG); y = 0
for m in pages: o.paste(m, (0, y)); y += m.height
o.save(OUT + '/0_everything_in_one.png'); print('all', o.size)
