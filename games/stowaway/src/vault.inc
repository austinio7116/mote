/* What is hidden on one deck: a wall that sounds hollow, a vault for the red card, four lights that play a tune, a golden beetle, a door on a clock.
 * All but the beetle are rooms of their own, drawn in rooms/card.txt, hollow.txt, lights.txt and race.txt, and the deck is only good when they can be reached.
 *  f  the curtain of a force field (tile)   w  the thin hull in front of a hollow (tile)
 * : a door for the red card  " a door on a clock  ] its plate  [ one of the four lights  I a terminal  N the creature with the card  \ the beetle  2 a gadget  3 the flashlight  # hull that is left alone (marks) */
enum { F_HOLLOW, F_CARD, F_LIGHTS, F_BUG, F_RACE, NFIND };
#define RACE_T 5.f
static struct { uint8_t what, hx, hy, blows, card, won, played, at, tune[4]; int8_t hs, side[2]; uint8_t hw, hh, dx[3], dy[3], dark, low, read, sx, sy, kind, kind2; int16_t foe; float cx, cx2, cy, race, clock, bclock; } s_find;
/* what: a bit for each. hx hy hs hw: the thin wall, and the room behind it. card: 1 a creature has it, 2 it lies about, 3 you have it, 4 used. dx dy: the two doors and the plate. sx sy: the first of the lights, kind: what they give, + 1. foe, kind2, cx2, cy: who has the card and where it was last. bclock, cx: the beetle */
static int s_denw;      /* which of the three places for the small hero is on this deck: 0 none */
static int s_findw;      /* what this deck shall have: one or two, and never the same as the last */
static int den_of(int deck); static void finds_choose(int deck) { s_findw = 0; s_denw = den_of(deck); if (deck >= 16) return; int want = 1 + (!s_denw && deck > 0 && (s_ship >> (deck & 15) & 3) != 0); for (int i = 0; i < NFIND && want; i++) { int k = (int)((s_ship >> 7) % NFIND + (uint32_t)(deck * 2 + i * 3)) % NFIND; if (!deck && (k == F_CARD || k == F_RACE)) continue; s_findw |= 1 << k; want--; } }
/* a letter of such a room is put down */
static void find_stamp(char c, int x, int y, int mir, char below) {
    if (c == ':' || c == '"') { s_find.side[c == '"'] = mir ? -1 : 1; s_find.what |= (uint8_t)(1 << (c == '"' ? F_RACE : F_CARD)); s_find.dx[c == '"'] = (uint8_t)x; s_find.dy[c == '"'] = (uint8_t)y; } if (c == ']') { s_find.dx[2] = (uint8_t)x; s_find.dy[2] = (uint8_t)y; }
    if (c == 'T' && below != 'T') { s_find.what |= 1 << F_HOLLOW; s_find.hx = (uint8_t)x; s_find.hy = (uint8_t)y; s_find.hs = mir ? -1 : 1; s_find.hw = s_find.hh = 3; }
    if (c == '[') { if (!(s_find.what >> F_LIGHTS & 1) || x < s_find.sx) s_find.sx = (uint8_t)x; s_find.sy = (uint8_t)y; s_find.what |= 1 << F_LIGHTS; }
}
/* The places only the small hero gets into: den.inc. One a ship; it is a room with a closed box in it, and x0 to y1 is that box */
enum { DEN_NONE, DEN_NEST, DEN_VEND, DEN_WORKS };
static struct { uint8_t kind, x0, y0, x1, y1, X, Y, room, mir, open, in, done, got, left, mood; int8_t dir, on, was, gear[4]; float front, t, noise, run, mx, my, ex, ey, cool, hatch; } s_nook;      /* dir: which way it goes in. gear: what stands in the machine, -1 gone. got: which of them he carries, from 1 */
static int s_gold, s_beast;      /* the golden beast out of the nest: it is with him; and for how many decks more */
static int in_den(int x, int y) { return s_nook.kind && x >= s_nook.x0 && x <= s_nook.x1 && y >= s_nook.y0 && y <= s_nook.y1; }
#define DENX (s_nook.dir > 0 ? s_nook.x0 : s_nook.x1)
/* can all of it be got to? (after reach) */
static int dust_seen(void); static int finds_seen(void) {
#define SEEN(x, y) BIT(s_seen, (y) * MW + (x))
    if (!dust_seen() || (s_nook.kind && !SEEN(DENX - s_nook.dir, s_nook.Y + 6))) return 0; int w = s_find.what; if (w >> F_HOLLOW & 1 && !SEEN(s_find.hx - s_find.hs, s_find.hy)) return 0; for (int k = 0; k < 2; k++) if (w >> (k ? F_RACE : F_CARD) & 1 && !SEEN(s_find.dx[k] - s_find.side[k], s_find.dy[k])) return 0; if (w >> F_RACE & 1 && !SEEN(s_find.dx[2], s_find.dy[2])) return 0;
    if (w >> F_LIGHTS & 1) for (int i = 0; i < 4; i++) if (!SEEN(s_find.sx + i * 2, s_find.sy)) return 0; return 1;
}
