"""Takes older pictures of docs/stowaway-guide.html from the game, and makes the one-file copy. The words are written by hand in the page itself: plain English, and every caption says what its picture shows.
   ./tools/mote build games/stowaway && python3 games/stowaway/design/make_guide.py text one.html      (one.html: a copy with every picture inside it, to pass round)"""
import base64, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
R = os.path.abspath(os.path.join(os.path.dirname(__file__), '../../..')); G = R + '/games/stowaway'; OUT = R + '/docs/img/gallery/stowaway-'
ST = G + '/design/stages/'
Q = dict(BW_QUIET='1')
SHOTS = {'foes2': (76, 'right:30-60', dict(BW_STAGE=ST + 'foes2.txt', BW_COINS='30')), 'title': (60, '', dict(BW_TITLE='1')), 'deck': (540, '', dict(BW_SEED='4', BW_AUTO='2')), 'pool': (150, 'right:20-130', dict(BW_STAGE=ST + 'pool.txt')), 'trader': (190, 'right:20-190', dict(BW_STAGE=ST + 'gear.txt', BW_COINS='60')), 'vat': (145, 'right:20-125', dict(BW_STAGE=ST + 'gear.txt')), 'home': (640, 'right:100-180', dict(BW_SEED='9', BW_DECK='16')),
    'horn': (420, 'right:100-104 left:105-110', dict(BW_SEED='9', BW_DECK='3', BW_GEAR='f')), 'lantern': (290, '', dict(BW_SEED='9', BW_DECK='7')), 'loader': (330, '', dict(BW_SEED='9', BW_DECK='7', BW_BRANCH='1')), 'worm': (430, 'right:100-122', dict(BW_SEED='5', BW_DECK='11', BW_GEAR='f')), 'queen': (420, 'right:80-172', dict(BW_SEED='9', BW_DECK='15', BW_GEAR='f'))}
def shoot(a):
    n, (f, k, e) = a; d = tempfile.mkdtemp(); env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MOTE_AUTORUN='1', MOTE_DT_MS='16.667', MOTE_SHOT=d + '/a.ppm', MOTE_SHOT_FRAME=str(f), MOTE_KEYS=k, **Q, **e)
    subprocess.run([R + '/build_host/mote_host', G + '/build/Stowaway.so'], cwd=d, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=50); Image.open(d + '/a.ppm').save(OUT + n + '.png', optimize=True)
def cell(name, sheet, x, y, w=16, h=16): im = Image.open(f'{G}/assets/{sheet}.png').convert('RGBA').crop((x, y, x + w, y + h)); im.crop(im.getbbox()).save(f'{R}/docs/img/guide/stowaway-{name}.png', optimize=True)
if 'text' not in sys.argv:
    os.makedirs(R + '/docs/img/guide', exist_ok=True)
    with ThreadPoolExecutor(8) as ex: list(ex.map(shoot, SHOTS.items()))
    Image.open(G + '/icon.png').save(OUT + 'icon.png')
    for i in range(23): cell('g%d' % i, 'gear', i * 16 if i < 12 else (i - 12) * 16, 0 if i < 12 else 32)
    for n, k in (('creeper', 0), ('burster', 8), ('thief', 11), ('guard', 14), ('jelly', 16), ('ember', 18), ('slime', 20), ('shade', 24), ('puff', 26), ('puppet', 28)): cell(n, 'foes', k % 16 * 16, k // 16 * 16)
    for n, x, y in (('pet', 208, 0), ('med', 192, 0), ('trader', 0, 16), ('case', 32, 16), ('alarm', 48, 16), ('vat', 64, 16)): cell(n, 'gear', x, y)
    for n, x, y in (('leaper', 0, 16), ('spitter', 48, 16), ('flyer', 80, 16), ('charger', 128, 16), ('fish', 192, 16), ('keg', 32, 0), ('egg', 224, 0), ('turret', 96, 0), ('crusher', 128, 0), ('jet', 144, 0), ('spring', 160, 0), ('fan', 192, 0)): cell(n, 'live', x, y)
    for n, x in (('walker', 128), ('hanger', 192)): cell(n, 'things3', x, 0)
html = open(R + '/docs/stowaway-guide.html').read()
for o in sys.argv[1:]:
    if o.endswith('.html'): open(o, 'w').write(re.sub(r'src="(img/[^"]+)"', lambda m: 'src="data:image/png;base64,' + base64.b64encode(open(R + '/docs/' + m[1], 'rb').read()).decode() + '"', html))
