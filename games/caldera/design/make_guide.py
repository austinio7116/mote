"""Writes docs/caldera-guide.html and takes its pictures from the game. Words and numbers come from src/words.h, so the guide says what the game says.
   ./tools/mote build games/caldera && python3 games/caldera/design/make_guide.py [text]      (text: only the page, no new pictures)"""
import os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
R = os.path.abspath(os.path.join(os.path.dirname(__file__), '../../..')); G = R + '/games/caldera'; OUT = R + '/docs/img/gallery/caldera-'
W = open(G + '/src/words.h').read(); T = open(G + '/src/tables.h').read(); VER = re.search(r'MOTE_GAME_VERSION\("([^"]+)"', open(G + '/src/game.c').read())[1]
def say(t):      # the game's capitals as sentences
    t = '. '.join(p[:1] + p[1:].lower() for p in t.split('. ')); t = re.sub(r': (\w)', lambda q: ': ' + q[1], t)
    for a, b in ((' b ', ' B '), (' b.', ' B.'), ('press up', 'press UP'), ('press down', 'press DOWN'), ("'", '’')): t = t.replace(a, b)
    return re.sub(r'^Press b$', 'Press B', re.sub(r'^Press up', 'Press UP', t))
def name(t): return t[:1] + t[1:].lower().replace("'", '’')
def part(a, b): i = W.index(a); return W[i:W.index(b, i)]
TRIAL = re.findall(r'\{ "([^"]+)", "([^"]+)" \}', part('TRIAL[]', 'enum { M_PEARLS')); CHARM = re.findall(r'\{ C_(\w+), (\d), "([^"]+)", "([^"]+)", "([^"]+)" \}', part('CHARM[NCHARM]', 'enum { P_SEA'))
PEARL = re.findall(r'\{ "([^"]+)", "([^"]+)", "([^"]*)" \}', part('PEARL[NPEARL] =', 'enum { CU_NONE')); CURSE = re.findall(r'\{ "([^"]+)", "([^"]+)" \}', part('CURSE[NCURSE] =', 'enum { GF_'))
MEET = [(m[0], m[1], re.findall(r'\{ "([^"]+)", EV_\w+, \d+ \}', m[2])) for m in re.findall(r'\{ "([^"]+)", "([^"]+)", \{ (.*?) \} \}', part('MEET[NMEET]', 'GUARD[5]'), re.S)]
assert (len(TRIAL), len(CHARM), len(PEARL), len(CURSE), len(MEET)) == (9, 36, 5, 6, 8), (len(TRIAL), len(CHARM), len(PEARL), len(CURSE), len(MEET))
ROOMS = [g for g in re.findall(r'\}, (G_\w+) \}', T)]; assert len(ROOMS) == 45, len(ROOMS)
IDS = re.search(r'enum \{ (G_COOL.*?) \}', T)[1].split(', ')
KIND = {'SAFE': 'Safety', 'POWER': 'Power', 'AIM': 'Control', 'LUCK': 'Riches'}
def room(g, r): return next(((q, k) for q in list(range(r, 5)) + list(range(r)) for k in range(8) if ROOMS[q * 9 + k] == g))
SHOTS = {'title': (80, {}), 'doors': (80, dict(REALM=2, SHOW=7)), 'blessing': (80, dict(REALM=1, SHOW=6, OFFER=19)), 'market': (80, dict(REALM=2, SHOW=8, SHARDS=90)), 'meeting': (80, dict(REALM=1, SHOW=9, MEET=2, SHARDS=45)),
    'roots': (150, dict(REALM=0, ROOM=0, AUTO=4)), 'forge': (170, dict(REALM=1, ROOM=2, AUTO=5)), 'glass': (170, dict(REALM=2, ROOM=1, AUTO=3)), 'ash': (170, dict(REALM=3, ROOM=2, AUTO=3)), 'crown': (170, dict(REALM=4, ROOM=1, AUTO=3)),
    'salamander': (230, dict(REALM=0, ROOM=8, AUTO=1, LAPSE=0)), 'smith': (230, dict(REALM=1, ROOM=8, AUTO=4, LAPSE=0)), 'queen': (230, dict(REALM=2, ROOM=8, AUTO=4, LAPSE=0)), 'moth': (230, dict(REALM=3, ROOM=8, AUTO=4, LAPSE=0)), 'heart': (230, dict(REALM=4, ROOM=8, AUTO=4, LAPSE=0))}
for i, g in enumerate(IDS[:9]): r, k = room(g, i % 5); SHOTS['trial%d' % i] = (120 if i != 4 else 85, dict(REALM=r, ROOM=k, AUTO=7))
FRONT = ['title', 'loop', 'doors', 'salamander', 'blessing', 'heart']      # the six in the gallery
def shoot(a):
    n, (f, e) = a; d = tempfile.mkdtemp(); env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MOTE_AUTORUN='1', MOTE_DT_MS='33', MOTE_SHOT=d + '/a.ppm', MOTE_SHOT_FRAME=str(f), **{'CALDERA_' + k: str(v) for k, v in e.items()})
    subprocess.run([R + '/build_host/mote_host', G + '/build/Caldera.so'], cwd=d, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=50); Image.open(d + '/a.ppm').save(OUT + n + '.png', optimize=True)
def pic(n, cap): return f'<div><img class="shot" src="img/gallery/caldera-{n}.png" alt="{cap}"><div class="shotcap">{cap}</div></div>'
def grid(k, l): return f'<div class="grid g{k}">' + ''.join(pic(*a) for a in l) + '</div>'
def table(h, rows): return '<div class="tw"><table><thead><tr>' + ''.join(f'<th>{x}</th>' for x in h) + '</tr></thead><tbody>' + '\n'.join('<tr>' + ''.join(f'<td{" class=nm" if i == NM[0] else ""}>{c}</td>' for i, c in enumerate(r)) + '</tr>' for r in rows) + '</tbody></table></div>'
NM = [0]
def cell(sheet, w, h, x, y, z): return f'<div style="width:{w * z}px;height:{h * z}px;background:url(img/guide/caldera-{sheet}.png) -{x * z}px -{y * z}px/{SIZE[sheet][0] * z}px {SIZE[sheet][1] * z}px;image-rendering:pixelated;border-radius:4px"></div>'
SIZE = {s: Image.open(f'{G}/assets/{s}.png').size for s in ('cards', 'people')}
if len(sys.argv) < 2:
    with ThreadPoolExecutor(8) as p: list(p.map(shoot, SHOTS.items()))
    for s in SIZE: Image.open(f'{G}/assets/{s}.png').save(f'{R}/docs/img/guide/caldera-{s}.png', optimize=True)
    Image.open(G + '/icon.png').save(OUT + 'icon.png')
    for i, n in enumerate(FRONT): Image.open(OUT + ('trial1' if n == 'loop' else n) + '.png').save(OUT + f'{i + 1}.png')
S = []
def sec(i, t, lede, b): S.append((i, t, f'<section id="{i}"><h2>{t}</h2>' + (f'<p class="lede">{lede}</p>' if lede else '') + b + '</section>'))
def ul(*l): return '<ul>' + ''.join(f'<li>{x}</li>' for x in l) + '</ul>'
sec('idea', 'The idea', 'You are a small sea pearl at the bottom of a waking volcano. Climb it with flippers, room by room, before the lava does.', grid(4, [('title', 'Caldera'), ('trial1', 'Running the loop'), ('doors', 'Two ways up'), ('salamander', 'A guardian')]) + '<p>There are five realms. Each has four rooms and then a guardian. Every room is a trial of a different kind, and between rooms you choose your way up, collect blessings, spend shards and meet people. No two climbs are the same: there are 45 rooms, and mostly you get the ones you did not see last time.</p>')
sec('controls', 'Controls', '', '<div class="keys">' + ''.join(f'<span class="kb">{a}</span><span>{b}</span>' for a, b in [('◀ or LB', '<b>Left flipper.</b>'), ('▶, A or RB', '<b>Right flipper.</b>'), ('B', '<b>Push the table</b>: a small shove for a pearl that is stuck or falling badly. It needs a moment before you can do it again.'), ('▼', '<b>Let the tide in</b>, when it is full.'), ('▲', 'Only with the Bubble blessing: hold the pearl still in the air.'), ('MENU', 'Pause: look through your blessings with ◀ ▶, read how to play, or leave.')]) + '</div>')
sec('climb', 'A room', '', ul('In a new room an arrow swings. <b>Flip to let go.</b> Hit the star for a <b>skill shot</b>: it pays shards and fills much of the tide.', 'Do what the trial asks. Whatever burns <b class="orange">orange</b> is what it wants.', 'Then <b>the way up opens</b>. Get the pearl into it.', 'Miss with the flippers and you drop back a room. It costs a heart only if there is lava waiting there.', 'Finish without falling and the room is <b>clean</b>: 8 more shards, and more points.', 'Hits in quick succession make a chain, which multiplies your points.') + '<h3>The nine trials</h3>' + grid(3, [('trial%d' % i, f'<b>{name(a)}</b><br>{say(b)}') for i, (a, b) in enumerate(TRIAL)]))
S[-1] = (S[-1][0], S[-1][1], re.sub(r'alt="<b>([^<]*)</b><br>[^"]*"', r'alt="\1"', S[-1][2]))
sec('tide', 'The tide', 'Your one great weapon. The better you aim, the more often you have it.', ul('It fills when you hit something <b>straight off a flipper</b>, and from loops, skill shots and doing what the trial asks.', 'When it is full, press <b>▼</b>. The lava is pushed back and stands still for five seconds, fire in the air goes out, jammed flippers come free, and you hit guardians harder.', 'The higher the realm, the slower it fills.'))
sec('lava', 'The lava and your hearts', '', ul('The lava never stops rising. It is slowest in the first room of each realm, and faster in every realm.', 'Falling into it costs a heart and throws you back up. Lose the last one and the climb is over.', 'A new room starts with a ring of light round the pearl: <b>the sea saves you once</b>. In The Roots it waits as long as you need. After that it only lasts a while: 25 seconds in The Forge, 14, 6 and then 3 in The Crown.', 'A heart comes back when you beat a guardian, when your score passes 100,000, 200,000, 400,000 and so on, and from doors, markets and some of the people you meet.'))
D = [('doors', 'Doors'), ('blessing', 'A blessing'), ('market', 'A market'), ('meeting', 'A meeting')]
sec('ways', 'Choosing your way', 'After each room there are two doors. Each shows the trial behind it, and what it pays when you finish it.', grid(4, D) + ul('It can pay <b>a blessing</b>, <b>a rare blessing</b>, <b>a heart</b>, <b>30 shards</b>, <b>a market</b> or <b>a meeting</b>.', 'Often one door is <b>cursed</b>. That room is harder, but pays better, mostly with a rare blessing.', 'At a <b>market</b> three blessings cost about 45 to 50 shards, or 80 for a rare one. A heart costs 30.', 'You find <b>shards</b> in every room: for finishing it, for a clean room, for skill shots, and now and then for putting out fires.') + '<h3>Curses</h3>' + table(['Curse', 'What it does'], [(name(a), say(b)) for a, b in CURSE]) + '<p>A curse is gone as soon as you leave the room.</p>')
NM[0] = 1
sec('bless', 'Blessings', 'They last for the whole climb, and they work together. There are 36; the gold ones are rare.', table(['', 'Blessing', 'Kind', 'When', 'What it does'], [(cell('cards', 36, 36, 0, i * 36, 1.5), (f'<span style="color:var(--gold)">{name(n)}</span>' if r == '1' else name(n)), KIND[c], say(w), say(t)) for i, (c, r, n, w, t) in enumerate(CHARM)]))
sec('meet', 'Meetings', '', table(['', 'Who', 'What they offer'], [(cell('people', 56, 56, i * 56, 0, 1.25), name(a), '<br>'.join(say(o) for o in l[:2])) for i, (a, b, l) in enumerate(MEET)]) + '<p>You can always swim on.</p>')
NM[0] = 0
FO = [('salamander', 'Salamander', 'The Roots', 'Breathes a stream of fire that sweeps across the room. Keep the pearl out from under it.'), ('smith', 'The Smith', 'The Forge', 'Lifts his hammer and follows the pearl with it. Under it, the pearl is thrown and you lose some tide.'), ('queen', 'Queen of Glass', 'The Glass City', 'Drops three glass spears. Later there are three of her, and only one is real.'), ('moth', 'Ash Moth', 'The Ash Garden', 'Beats up a wind that carries the pearl to one side. Later it fills the air with ash, and you see only what glows.'), ('heart', 'The Heart', 'The Crown', 'Its beat throws the pearl away and costs you some tide. Later it makes the mountain rise.')]
sec('guard', 'Realms and guardians', 'A guardian waits at the top of each realm. Hit it until it turns to stone.', grid(3, [(k, f'{w}: {n}') for k, n, w, t in FO]) + table(['Realm', 'What to expect', 'Guardian', 'Its attack'], [(f'{w}', e, n, t) for (k, n, w, t), e in zip(FO, ['An easy start, and time to learn the tide', 'Wheels throw you the way they turn', 'Glass breaks. Lanterns only need a pass', 'The wind blows. Let it carry you', 'Everything at once'])]) + ul('They all throw fire too. Hit it with the pearl to put it out. If it reaches a flipper, that flipper jams for a moment.', 'Each shows what it is about to do, does it, and is then <b>tired</b>. That is when to hit: it takes more.', 'At half its strength it gets angry, and faster. The first four may then use another attack too.', 'Beating one gives you a heart, 25 shards and a rare blessing.').replace(' The first four may then use another attack too.', ''))
NM[0] = 0
sec('pearls', 'Pearls and heat', '', table(['Pearl', 'What is different', 'How to get it'], [(name(a), say(b), 'Reach ' + c[6:].title() if c else 'From the start') for a, b, c in PEARL]) + ul('The climb is saved whenever you enter a room. Leave when you like and choose CONTINUE.', 'Reach the top and the next <b>heat</b> opens, up to five: the lava is faster, guardians are tougher and the sea’s ring lasts less long. Choose it with ◀ ▶ on the title screen.'))
sec('tips', 'Tips', '', '<div class="tip"><b>Hold the pearl.</b> Keep a flipper up and let the pearl roll to a stop, then let go and aim. Shots straight off a flipper fill the tide.</div><div class="tip"><b>Keep the tide for the guardian</b>, and let it in when the guardian is tired: both make you hit harder.</div><div class="tip"><b>Count your hearts before a cursed door.</b> With three or more it is usually worth it.</div><div class="tip"><b>Look at what you have</b> before you choose a blessing. Undertow needs a tide that fills often: Spring tide and Moon pearl help. Coral wants clean rooms, Hunter wants cursed ones.</div>')
P = R + '/docs/caldera-guide.html'; t = open(P).read(); css = re.search(r'<style>.*?</style>', t, re.S)[0]
open(P, 'w').write(f'''<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Caldera — Player's Guide</title>
{css}
</head><body>
<header class="hero"><div class="wrap"><div class="hrow"><img class="hicon" src="img/gallery/caldera-icon.png" alt="Caldera icon"><div class="htext"><h1>CALDERA</h1><div class="sub">A pinball climb up a waking volcano.</div><div class="by">by austinio7116 · for the Thumby Color, made with the Mote engine</div>
<div class="badges"><span class="badge">PINBALL</span><span class="badge">5 REALMS, 45 ROOMS</span><span class="badge">9 TRIALS</span><span class="badge">5 GUARDIANS</span><span class="badge">36 BLESSINGS</span></div></div></div></div></header>
<nav class="toc"><div class="wrap">''' + ''.join(f'<a href="#{i}">{n}</a>' for i, n, b in S) + '</div></nav>\n<main class="wrap">\n' + '\n'.join(b for i, n, b in S) + f'\n<footer>Caldera {VER} · by austinio7116 · a <a href="index.html">Mote engine</a> game for the Thumby Color</footer></main></body></html>\n')
print('guide', VER, len(SHOTS), 'pictures')
