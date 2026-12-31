"""pack.py   writes everything the game knows of its fighters: src/moves.h (clips they share), src/movedata.h (words of the rules), src/fighters.h (one packed block for each).
More fighters: a file mv_NAME.py beside this one, which begins with `from moves import *`, writes its clips and moves under its own two letters and ends with fighter(...)."""
import glob, importlib, struct, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import moves as M
from pk import *
from mesh import MS, load, streams, unpack
CAST = 'brack ilve hesk harl naro asko mirel tormo drava bodur lin vesh irsa tumas orem voss voss2'.split()      # the order of the table; a place in it is kept in the saved choice, so never change it
OWN = 64      # clips below this number belong to all
STN = [k for k in MS for _ in range(2 if k in ('seed', 'pos', 'far') else 1)]      # the name of each stream
def main():
    for f in sorted(glob.glob(HERE + '/mv_*.py')): importlib.import_module(os.path.basename(f)[:-3])
    M.WHO = dict(sorted(M.WHO.items(), key=lambda t: CAST.index(t[1]['fig']))); M.bake(); C = M.C; tag_of = lambda n: n[:2] if n[:2] in M.WHO and n[2:3] == '_' else None
    shared = [i for i, n in enumerate(C.names) if tag_of(n) is None]; assert len(shared) <= OWN; num = {C.names[i]: k for k, i in enumerate(shared)}
    def cut(ids):
        K, L = [], []
        for i in ids: k, n, ln, loop, tum, lead = C.clips[i]; L.append((len(K), n, ln, loop, tum, lead)); K += C.keys[k:k + n]
        return K, L
    K, L = cut(shared); w = open(SRC + 'moves.h', 'w'); w.write('/* made by design/pack.py - do not edit */\nenum { %s, CLIPS };\n#define OWN %d      /* from here on a clip is a fighter\'s own */\n' % (', '.join('C_' + C.names[i] for i in shared), OWN))
    w.write('static const Key KEYS[%d] = {\n%s\n};\nstatic const Clip CLIP[%d] = { %s };\n' % (len(K), '\n'.join('{%d,%d,{%s}},' % (t, h, ','.join(map(str, q))) for t, h, q in K), len(L), ', '.join('{KEYS+%d,%d,%d,%d,%d,%d}' % c for c in L))); w.close()
    w = open(SRC + 'movedata.h', 'w'); w.write('/* made by design/pack.py - do not edit */\nenum { %s };\nenum { H_HIGH, H_MID, H_LOW, H_THROW };\nenum { %s };\nenum { LIMB_L, LIMB_R, LIMB_LL, LIMB_RL, LIMB_BOTH, LIMB_BODY };\nenum { S_N, S_F, S_K, S_D, S_RUN, S_U, S_SIDE };\n' % (', '.join('R_' + r for r in M.REACT), ', '.join('%s = %d' % (k, 1 << i) for i, k in enumerate('F_HOMING F_ARMOUR F_CHARGE F_AIR F_RING F_FAR F_HOPS F_THROW F_SUPER F_EVADE'.split())))); w.close()
    shows = sorted({F['show'] for F in M.WHO.values()}); open(SRC + 'shows.inc', 'w').write('/* made by design/pack.py - do not edit */\n' + ''.join('#include "show_%s.inc"\n' % n for n in shows) + 'static const struct { const uint8_t *tab; void (*more)(int w, int t, int n); } SHOWS[FIGHTERS] = { ' + ', '.join('{ SHOW_%s, more_%s }' % (F['show'].upper(), F['show']) for F in M.WHO.values()) + ' };\n')
    out = ['/* made by design/pack.py - do not edit. One packed block for each fighter; src/pack.inc unpacks them */', '#define FIGHTERS %d' % len(M.WHO)]; tot = 0; rows = []; lens = {}
    for tag, F in M.WHO.items():
        of = F.get('of', tag); ids = [i for i, n in enumerate(C.names) if tag_of(n) == of]; own = {C.names[i]: OWN + k for k, i in enumerate(ids)}; own.update(num); K, L = cut(ids); mine = [m for m in M.MV if m['who'] == of]; at = {m['key']: i for i, m in enumerate(mine)}; both = at; at = {k: i for k, i in at.items() if k[0] != '%'}; assert len(mine) <= 48 and OWN + len(ids) < 256
        if F['alt'] is not None and len(F['alt']) == 6: from blows import redress; F['alt'] = redress(F['fig'], *F['alt'])
        text = bytearray(); mv = b''
        def word(s): a = len(text); text.extend(s.encode() + b'\0'); return a
        for m in mine:
            nx = [both.get(m['key'] + ' ' + b, -1) for b in 'ABR'] if m['key'] not in ('T', 'SU') and m['key'][0] != '2' else [-1] * 3
            mv += struct.pack('<HH14B2b3hH3bx', word(m['title']), word(M.keys(m['key'].replace('% ', ''))), own[C.names[m['clip']]], *[m[k] for k in 's a r ht dmg react limb power push f0 f1 cancel lift adv blk fd reach width flags'.split()], *nx)
        v, f, fm = load(F['fig']); src = open(FIGS + 'fig_%s.h' % F['fig']).read(); st, order = streams(v, f, fm[2]); need = (len(np.unique(v[:, :3], axis=0)), sum(np.size(x[0]) for x, k in zip(st, STN) if k == 'uv') // 2, len(f))
        for what, n, most in zip(('places', 'corners', 'faces'), need, (900, 1900, 1300)): assert n <= most, (F['fig'], what, n, 'at most', most)      # before anything is unpacked: the buffers are just that long
        xyz, bw, nrm, uv, faces, left = unpack(st, fm[2], len(f) - fm[2]); assert left == 0
        fl = lambda n: np.round(np.array([float(x) for x in re.findall(r'-?\d+\.\d+', re.search(r'%s_%s\[\d+\]\[3\] = \{(.*?)\};' % (F['fig'], n), src, re.S)[1])]) * 10000).astype(int)
        j, e = fl('j'), fl('e'); ch = arr('fig_%s.h' % F['fig'], F['fig'] + '_c'); nch, nlit = fm[3], fm[5]; e = np.pad(e, (0, 24 - len(e))); ch = np.pad(ch, (0, 24 - len(ch))); pal = arr('fig_%s.h' % F['fig'], F['fig'] + '_p'); tex = arr('fig_%s.h' % F['fig'], F['fig'] + '_t')
        if of != tag: at.update({k[2:]: i for k, i in both.items() if k[0] == '%'})
        btn = [at.get((s + ' ' if s != 'N' else '') + b, -1) for s in M.KEYSET for b in 'ABR']; sp = [at.get(k, -1) for k in ('236 R', '214 R', 'T', 'SU')]; hits = b''.join(struct.pack('5B', t, d, M.REACT.index(r), own[c], y) for t, d, r, c, y in F['hits']); assert len(F['hits']) <= 6; hits = hits.ljust(30, b'\0'); p_ = of + '_'
        assert len(F['ai']) == 6 and all(len(s) < 5 for s in F['ai']) and len(F['name']) < 12
        for s, st_ in zip(F['ai'], ('', '', '', 'F ', 'K ', 'K ')): assert st_ + ' '.join(s) in at, (tag, 'the computer has no', st_, s)
        for what, n, most in (('places', len(xyz), 900), ('corners', len(uv), 1900), ('faces', len(f), 1300), ('keys', len(K), 270), ('letters', len(text), 1500), ('own clips', len(L), 64), ('hanging things', nch, 8), ('length of the streams and lists', sum(np.size(x[0]) for x in st) + 5 * len(L), 24000)): assert n <= most, (F['name'], what, n, 'at most', most)      # the room in src/fighter.inc
        d = struct.pack('<6H17B2H', len(xyz), len(uv), len(f), fm[2], len(K), len(text), nch, nlit, len(L), len(mine), F['style'], len(F['hits']), own[p_ + F['idle']], own[p_ + F['intro']], own[p_ + F['win']], own[p_ + F['walk']], F['walkf'], F['walkb'], F['voice'], *(own[p_ + F[q]] if F.get(q) else 0 for q in ('lose', 'crouch', 'guard', 'low')), F['hp'], F['gap'])
        d += struct.pack('<111h', *j, *e) + bytes(ch.tolist()) + struct.pack('25b', *btn, *sp) + hits + F['name'].encode().ljust(12, b'\0') + b''.join(s.encode().ljust(5, b'\0') for s in F['ai']) + bytes(pal.tolist()) + struct.pack('<14H', *[np.size(s[0]) for s in st])
        u8 = lambda b: np.frombuffer(bytes(b), np.uint8); kb = np.array([[t, h, *q] for t, h, q in K]) & 255; cl = np.array([c[1:] for c in L])
        allof = [(u8(d), 1, 8, 1)] + st + [(tex, 128, 6, 0)]; b1 = pack(allof) + bytes(4); b = b1 if of != tag else b1 + pack([(kb, 36, 8, 1), (cl, 5, 8, 1), (u8(mv), 32, 8, 1), (u8(text), 1, 7, 1)]) + bytes(4); tot += len(b)
        out.append('static const uint8_t pk_%s[%d] = {%s};' % (F['fig'], len(b), ','.join(map(str, b)))); rows.append('{ pk_%s, pk_%s + %d, %s, "%s", %d, %d }' % (F['fig'], M.WHO[of]['fig'], lens.setdefault(tag, len(b1)) if of == tag else lens[of], 'alt_' + F['fig'] if F['alt'] is not None else '0', F['name'], F['style'], CAST.index(F['fig'])))
        if F['alt'] is not None: from gold import gold; assert len(F['alt']) == 192; out.append('static const uint8_t alt_%s[384] = {%s};' % (F['fig'], ','.join(map(str, list(F['alt']) + gold(F['fig'], pal.tolist(), F['alt'])))))
        print('%-9s %2d moves %3d keys, %d places %d corners %d faces: %d bytes packed (row %d)' % (F['name'], len(mine), len(K), len(xyz), len(uv), len(f), len(b), len(d)))
    out.append('static const struct { const uint8_t *d, *mv, *alt; const char *name; uint8_t style, no; } ROSTER[FIGHTERS] = {      /* packed: body and picture; moves; second and third outfit; name; element; place in the cast */\n    %s };' % ',\n    '.join(rows)); open(SRC + 'fighters.h', 'w').write('\n'.join(out) + '\n'); print(len(shared), 'shared clips; all fighters', tot, 'bytes')
if __name__ == '__main__': main()
