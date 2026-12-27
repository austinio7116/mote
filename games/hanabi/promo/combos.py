#!/usr/bin/env python3
"""The film of the combos. combos.py rec [name ...] records the scenes into $FILM; combos.py cuts writes film_combos.json. Then, from the repo root:
python3 games/fairway/promo/film.py games/hanabi/promo/film_combos.json OUT.mp4"""
import json, os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__)) + '/'; R = os.path.abspath(H + '../../..'); F = os.environ.get('FILM', os.path.expanduser('~/thumby-color/film_hanabi')); FEED = R + '/games/stowaway/promo/feed.py'
CARD = {n[2:]: i for i, n in enumerate(re.findall(r'\bC_[A-Z]+', open(R + '/games/hanabi/src/rules.h').read().split('enum { C_PEONY')[1].split('NCARD')[0].join(['C_PEONY', ''])))}
def sky(s): return ';'.join(','.join('-1' if w == '.' else str(CARD[w.split('/')[0]]) + ('r' + w.split('/')[1] if '/' in w else '') for w in part.split()) for part in s.split(';'))
# name, rival, level, the shells (a point is an empty beat, /20 is from the rack with 20 gained, ';' the next round), more switches, title, words while they are laid, words while they burst
S = [
 ('chain', 6, 1, 'CRACKER SPARROW SPARKLER CRACKER RUNNER LASTPOP WHEEL', {}, 'CHAIN: LINKED SHELLS', 'Shells on beats next to each other are linked', 'Each one is brighter for every shell linked before it'),
 ('dance', 0, 1, 'DANCE CRACKER SPARROW RUNNER CRACKER KNOT LASTPOP', {}, 'CHAIN: DRAGON DANCE', 'A lasting card: every third linked shell is twice as bright', 'DOUBLE KNOT passes its light on to the next shell'),
 ('string', 8, 2, 'KNOT STRING . . . . . CRACKER', {}, 'CHAIN: STAR STRING', 'STAR STRING also lights every empty beat after it', 'So whatever makes it brighter counts again on every beat'),
 ('willow', 2, 1, 'RAIN WEEP DANDY HONEY . BREATH FLIES', {}, 'WILLOW: SHELLS THAT HANG', 'These shells stay in the sky for several beats', 'FIREFLIES gather light from everything still hanging'),
 ('after', 21, 3, 'AFTER . . . CRACKER . CASCADE/0 WISTERIA; DANDY HONEY FLIES COMET', {'HP': 150}, 'WILLOW: AFTERGLOW', 'What still hangs at the end is there next round', 'The next round starts under a sky that is already lit'),
 ('smoke', 3, 1, 'VEIL VEIL NIGHT FOXFIRE FOGLAMP EGGS', {}, 'SMOKE: MAKING USE OF IT', 'Smoke normally makes shells dimmer', 'NIGHT BLOOM and DRAGON EGGS get brighter from it'),
 ('owl', 23, 3, 'OWL FALL VEIL NIGHT . EGGS', {}, 'SMOKE: OWL EYES', 'A lasting card: smoke makes your shells brighter', 'NIGHTFALL fills the rest of the sky with smoke'),
 ('rack', 10, 2, 'SLEEPER/28 . BANK/24 . THRIFT . KING/60', {}, 'FINALE: SHELLS FROM THE RACK', 'Shells kept on the rack gain light every round', 'LAST COIN gains from every powder you did not spend'),
 ('ending', 14, 2, '. . CRACKER . . COMET KNOT ENDING', {}, 'FINALE: LAST LIGHT', 'Three times as bright, but only on the eighth beat', 'The light from DOUBLE KNOT is multiplied too'),
 ('grand', 16, 3, 'CRACKER SPARROW SPARKLER . DANDY . COMET GRAND', {}, 'FINALE: GRAND FINALE', 'It gains from every beat you lit before it', 'Small shells, a full sky, and one enormous burst'),
 ('mirror', 6, 1, 'GREAT/0 . ECHO . KALEI . MOCK', {}, 'MIRROR: REPEATING THE LIGHT', 'ECHO adds the light of the shell before it', 'KALEIDOSCOPE adds it twice, MOCKINGBIRD copies the brightest'),
 ('hall', 27, 2, 'HALL GREAT/0 BUTTER/0 TWIN GLASS', {}, 'MIRROR: HALL OF MIRRORS', 'A lasting card: your first shell bursts again on beat 8', 'BUTTERFLY and TWIN STARS also burst twice'),
 ('red', 7, 1, 'CRACKER PEONY HEART OPERA OPERA', {}, 'COLOUR: ALL IN RED', 'RED OPERA gains from every red beat before it', 'The red shells light up again and feed it'),
 ('colours', 15, 2, 'SPARKLER DANDY CRACKER SATURN . GLITTER RAINBOW', {}, 'COLOUR: ONE OF EACH', 'SATURN and RAINBOW want red, gold and blue', 'GLITTER adds to every shell after it'),
 ('dye', 12, 2, 'DYE PAINT DANDY SPARKLER . PARADE TIDE', {}, 'COLOUR: DYE HOUSE AND PAINTED SKY', 'With DYE HOUSE every shell counts as every colour', 'PAINTED SKY makes each colour brighter for the whole duel'),
 ('charms', 9, 2, 'PEONY COMET CROWN', {'CHARMS': 1 << 1 | 1 << 3 | 1 << 8 | 1 << 9 | 1 << 10}, 'CHARMS', 'Charms help in every duel. These add light to your shells', 'Golden embers show light that comes from charms or the rack'),
 ('final', 37, 3, 'DANDY CRACKER SPARKLER GREAT/3 COMET SUNS KING/40', {'HP': 140}, 'ALL TOGETHER', 'THOUSAND SUNS adds the light of every shell before it', 'All of them fly into it, and KING OF SHELLS ends the duel')]
PACE = .68
def rec(q):
    n, kind, level, s, more = q[:5]; d = tempfile.mkdtemp(prefix='hanabi_'); D = f'{F}/{n}'; shutil.rmtree(D, ignore_errors=True); os.makedirs(D); rounds = s.count(';') + 1
    e = dict(HANABI_FIGHT='11' if kind >= 33 else '5', HANABI_KIND=str(kind), HANABI_LEVEL=str(level), HANABI_SKY=sky(s), HANABI_PACE=str(PACE), HANABI_HP='0'); e.update({'HANABI_' + k: str(v) for k, v in more.items()})
    if n == 'front': e = {}
    N = 150 if n == 'front' else 620 * rounds
    with open(f'{F}/{n}.log', 'w') as L: p = subprocess.Popen([R + '/build_host/mote_host', R + '/games/hanabi/build/Hanabi.so'], cwd=d, env=dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MOTE_AUTORUN='1', MOTE_DT_MS='33.333', MOTE_REC=D, MOTE_REC_N=str(N), **e), stdout=L, stderr=L)
    o = subprocess.Popen([sys.executable, FEED, D, f'{F}/{n}.mkv', str(p.pid)], stdout=subprocess.PIPE, text=True); p.wait(); r = o.communicate()[0].strip(); shutil.rmtree(d, ignore_errors=True); return n, r, [l.strip() for l in open(f'{F}/{n}.log') if 'SKY' in l]
if __name__ == '__main__' and sys.argv[1] == 'rec':
    os.makedirs(F, exist_ok=True); want = sys.argv[2:]; Q = [q for q in [('front', 0, 0, '', {})] + S if not want or q[0] in want]
    with ThreadPoolExecutor(6) as ex:
        for r in ex.map(rec, Q): print(*r)
if __name__ == '__main__' and sys.argv[1] == 'cuts':
    W = [['front', 6, 126, 'HANABI: THE COMBOS', 'What happens when shells help each other']]; at = lambda n, w: [int(x) for x in re.findall(w + r' AT (\d+)', open(f'{F}/{n}.log').read())]
    for n, _, _, s, _, title, a, b in S:
        L, P = at(n, 'LIT'), at(n, 'PLAN')
        if n == 'after': W += [[n, 8, L[0], title, a], [n, L[0], P[0], title, a], [n, P[0], L[1], title, b], [n, L[1], P[1] - 2, title, b]]
        elif n == 'final': W += [[n, 8, L[0], title, a], [n, L[0], L[0] + 330, title, b]]
        else: W += [[n, 8, L[0], title, a], [n, L[0], P[0] - 2, title, b]]
    json.dump(dict(dir=F, screen=512, size=[1920, 1080], crf=int(os.environ.get('CRF', 19)), cuts=W), open(H + 'film_combos.json', 'w')); q = sum(w[2] - w[1] for w in W) / 30; print(len(W), 'cuts, %.0f s' % q)
