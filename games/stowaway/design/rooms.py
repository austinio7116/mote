#!/usr/bin/env python3
"""Packs rooms/*.txt into src/rooms.h, and says what is wrong with any that is not well formed.
A room is 10 x 8 squares (big ones 20 x 8, 10 x 16 or 20 x 16; those behind the hull any size), with an empty line between rooms; a line starting with ; is a remark.
# hull  = thin platform  H ladder  ^ spikes  . nothing      1 hull, 2 platform, 3 spikes: only sometimes there
o coin  O great treasure  p pot  b bombs  r ropes  ? one of those or nothing      w walker  h hanger  m perhaps a walker      l lamp      _ sunken floor  v spikes in it (only where the hull below is whole)      D where you come in  E the way down  @ a hatch      n spikes that hang * a ring that turns the place over (hole only)
- the lane of a slider, 5 or more: the top of the platform runs along the top of these squares. | the lane of a lift, 3 or more, in the middle of a hole 3 wide; both want two open squares above
( and ) two rings that are one place: each on a floor, hull on one side of it and open floor on the other
lasers: ! a gate and % a sweeper, both under a ceiling   + the middle of a trip wire   < > a sniper   { } a lamp, / ` a mirror that turns, , ' one that does not, ; the thick glass door it melts
d a hole only the small hero fits through
secrets: S hull that is never cut, f over : a door for the red card, f over " a door on a clock, ] its plate, [ four lights, T a thin wall, Y a gadget"""
import os, sys, collections
H = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); KIND = ['start', 'exit', 'side', 'drop', 'land', 'shaft', 'pocket', 'big', 'hall', 'hulk', 'ice', 'hole', 'card', 'hollow', 'lights', 'race', 'back', 'shop', 'vat', 'seal', 'gate', 'relic', 'forge', 'boss', 'dust', 'lung', 'ladle', 'crane', 'tide', 'nest', 'vend', 'works']; OK = set('d0STf:"][Y()!%+<>{}/`;,\'#=H^.123oOpbr?whmlDE@_vM$GB~&gkcxXjNZazRqQVwyUWn*-|')
def load():
    out = []; bad = []; seen = {}
    for k in KIND:
        cur = []; n = 0
        for no, line in enumerate(open(f'{H}/rooms/{k}.txt').read().split('\n') + [''], 1):
            line = line.rstrip()
            if line.startswith(';'): continue
            if line: cur.append(line); continue
            if not cur: continue
            n += 1; w, h = len(cur[0]), len(cur); where = f'{k} {n} (line {no - h})'
            if any(len(r) != w for r in cur): bad.append(f'{where}: rows of {[len(r) for r in cur]}'); cur = []; continue
            if k not in ('back', 'shop', 'vat', 'seal', 'gate', 'relic', 'forge', 'boss') and (w % 10 or h % 8 or (w * h == 80) == (k in ('big', 'hall')) and k not in ('card', 'hollow', 'lights', 'race', 'dust', 'lung', 'ladle', 'crane', 'tide', 'nest', 'vend', 'works')): bad.append(f'{where}: is {w} x {h}')
            if set(''.join(cur)) - OK: bad.append(f'{where}: {set("".join(cur)) - OK}')
            s = '/'.join(cur); m = '/'.join(r[::-1] for r in cur)
            for q in (s, m):
                if q in seen and k not in ('boss', 'dust'): bad.append(f'{where}: the same as {seen[q]}'); break
            seen[s] = where; out.append((k, n, cur)); cur = []
    return out, bad
def mv(r): t = ''.join(r); return (64 if set(t) & set('!%+<>') else 0) + (128 if '{' in t else 0) + ''.join(r).count('(') * 16 + sum(len(__import__('re').findall('-+', q)) for q in r) + sum(len(__import__('re').findall('[|]+', ''.join(q[i] for q in r))) for i in range(len(r[0])))      # sliders and lifts in it
if __name__ == '__main__':
    R, bad = load(); print('\n'.join(bad)); at = 0; c = collections.Counter(k for k, _, _ in R); data = ''.join(''.join(r) for _, _, r in R)
    o = f'/* made by design/rooms.py from rooms/*.txt */\n#define NROOM {len(R)}\nenum {{ ' + ', '.join('K_' + {'ice': 'COMET'}.get(k, k.upper()) for k in KIND) + ' };\ntypedef struct { uint16_t at; uint8_t w, h, kind, mv; } Room;\nstatic const uint16_t K_AT[%d] = { ' % (len(KIND) + 1)
    s = 0
    for k in KIND: o += f'{s}, '; s += c[k]
    o += f'{s} }};\nstatic const Room ROOM[NROOM] = {{\n'
    for k, n, r in R: o += f'    {{ {at}, {len(r[0])}, {len(r)}, {KIND.index(k)}, {mv(r)} }},      /* {k} {n} */\n'; at += len(r) * len(r[0])
    assert at < 65536, at
    key = ''.join(sorted(set(data))); assert len(key) <= 64, len(key)      # six bits a square, four squares in three bytes
    B = bytearray(); D = data + key[0] * (-len(data) % 4)
    for i in range(0, len(D), 4): a, b, c_, d = (key.index(q) for q in D[i:i + 4]); v = a | b << 6 | c_ << 12 | d << 18; B += bytes((v & 255, v >> 8 & 255, v >> 16))
    o += '};\nstatic const char ROOM_KEY[] = "' + key.replace('\\', '\\\\').replace('"', '\\"') + '";\nstatic const uint8_t ROOM_BITS[] = {\n' + ''.join('    ' + ','.join(map(str, B[i:i + 40])) + ',\n' for i in range(0, len(B), 40)) + '};\n/* one square of all the rooms */\nstatic inline char room_sq(int i) { const uint8_t *b = ROOM_BITS + (i >> 2) * 3; return ROOM_KEY[((uint32_t)(b[0] | b[1] << 8 | b[2] << 16) >> (i & 3) * 6) & 63]; }\n'; open(f'{H}/src/rooms.h', 'w').write(o); print(len(R), 'rooms:', dict(c), at, 'squares,', len(key), 'signs'); sys.exit(bool(bad))
