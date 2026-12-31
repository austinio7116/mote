/* The stowaways' copying machine. A wheel of eight crystals; what the lamp shines through one of them stands in the air as dust, for a while.
 * Two crystals so far: the last run of an earlier copy, a way of dust blocks with something at the end of it (WAY), and a firework (FIRE). Another needs a number here, a step in dust_step and a picture in dust_draw.inc.
 * WAY. What it holds is only light until every block has been stood on, in order and without leaving the light: each jump begins and ends on dust. So no gadget, rope or bomb is of any use, in the light or round it,
 * and in the light only you and the dust are real: ropes do not hold, thrown things go out, what you wear does nothing (s_inl, looked at by have()). All of it works again outside.
 * The rooms are drawn in rooms/dust.txt, the blocks and the machine with them; design/dust.py packs them (dust_rooms.h) with the run of the copy, which design/dust_test.c plays on the real moves. */
enum { D_FIRM, D_CRUMB, D_SLIDE, D_LIFT, D_BLINK };      /* a block that gives way .62 s after you step on it; that goes across; up and down; that is only there part of the time */
typedef struct { uint8_t x, y, w, kind, x2, y2, off, side; } Block;      /* in squares of the room; off: how far into its round it begins, in 1/16. side 1: it bears you when the place is turned over, and y counts in the turned room */
typedef struct { uint8_t mx, my, n, per, up, dn; uint16_t kinds; const char *slip; const Block *b; const uint8_t *run; uint16_t nrun; } DRoom;      /* the machine's square; a round of the moving blocks in 1/4 s; the edges of the light in 1/32; which kinds of deck; what the copy did wrong; where it ran, 15 times a second: x, y, picture, side */
#include "dust_rooms.h"
#define NBLOCK 7
#define ALWAYS (GB(G_PHOENIX) | GB(G_LUCK) | GB(G_LAMP) | GB(G_SCAN) | GB(G_MAG) | GB(G_BIGB))      /* these have nothing to do with where you can go */
enum { DUST_NO, WAY, FIRE }; enum { DS_IDLE, DS_ON, DS_WON, DS_LOST, DS_SHOW };
enum { P_GEAR, P_HEART, P_BUNDLE, P_GEM, P_PET, P_CARD };
#define CRUMB_T .62f      /* how long a weak one bears you, and when it is whole again */
#define CRUMB_BACK 1.9f
static struct { uint8_t what, room, mir, x, y, state, lit, prize, gear, line, told, shots, good, spent, spark, off, moves, qual[5]; uint16_t shinec; float shine, on, t, clock, ghost, bt[NBLOCK], litt[NBLOCK], say, sign, wheel, burst[5]; } s_dust;
static int s_inl, s_dustw;      /* the hero is in the light; what this deck shall have */
static int s_onb = -1;      /* the block you stand on */
#define DR (&DROOM[s_dust.room])
#define DROOMW (ROOM[K_AT[K_DUST] + s_dust.room].w * T)
#define DROOMH (ROOM[K_AT[K_DUST] + s_dust.room].h * T)
#define LENS 23      /* the lamp is this far above the floor */
static uint32_t d_hash(int n) { uint32_t q = (s_ship ^ 0x9e3779b9u) + (uint32_t)n * 2654435761u; q = (q ^ q >> 15) * 2246822519u; q = (q ^ q >> 13) * 3266489917u; return q ^ q >> 16; }
/* about one to a ship: none in a third of them, never more than two, never before the third deck, nor by a great one */
static int dust_nth(int deck) {      /* 0 none, else 1 or 2: the first or the second of this ship */
    static const uint8_t AT[10] = { 2, 4, 5, 6, 8, 9, 10, 12, 13, 14 }; int q = (int)(d_hash(1) % 100), n = q < 35 ? 0 : q < 71 ? 1 : 2, a = (int)(d_hash(2) % 10), b = (a + 3 + (int)(d_hash(3) % 5)) % 10; if (deck >= 16) return n < 2 && d_hash(4) % 100 < 45 && deck == 16 + (int)(d_hash(5) % 3) ? 2 : 0; return n > 0 && deck == AT[a] ? 1 : n > 1 && deck == AT[b] ? 2 : 0; }
/* which of the three is on this deck: the ship knows. Between the fifth and the fifteenth, and not where a copying machine is */
static int den_of(int deck) {
#ifdef MOTE_HOST
    if (getenv("BW_DEN")) return deck > 0 && deck < 16 && !is_boss(deck) ? atoi(getenv("BW_DEN")) : 0;
#endif
    static const uint8_t AT[9] = { 4, 5, 6, 8, 9, 10, 12, 13, 14 }; const uint32_t q = d_hash(90); for (int k = 0, i = (int)(q % 9); k < 9; k++, i = (i + 2) % 9) if (!dust_nth(AT[i])) return deck == AT[i] ? 1 + (int)((q >> 8) % 3) : 0; return 0; }
static void dust_choose(int deck) {
    s_dustw = dust_nth(deck) ? d_hash(40 + deck) % 3 ? WAY : FIRE : 0;
#ifdef MOTE_HOST
    if (getenv("BW_DUST") && !is_boss(deck)) s_dustw = atoi(getenv("BW_DUST"));      /* 1 a way, 2 the firework, 0 none; BW_DROOM: which room */
#endif
}
static int dust_fits(int i) {
#ifdef MOTE_HOST
    if (getenv("BW_DROOM")) return i == atoi(getenv("BW_DROOM"));
#endif
    return DROOM[i].kinds >> s_theme & 1 && (s_dustw != FIRE || ROOM[K_AT[K_DUST] + i].w >= 20); }      /* the firework needs a wide sky */
/* which of the rooms for this kind of deck: every one as often, though some are easier to place */
static int dust_pick(void) { int n = 0, k; for (int i = 0; i < NDROOM; i++) n += dust_fits(i); if (!n) return -1; k = (int)(d_hash(70 + s_plan.deck) % (uint32_t)n); for (int i = 0; i < NDROOM; i++) if (dust_fits(i) && !k--) return i; return -1; }
static void dust_stamp(int i, int mir, int X, int Y) { s_dust.what = (uint8_t)s_dustw; s_dust.room = (uint8_t)i; s_dust.mir = (uint8_t)mir; s_dust.x = (uint8_t)X; s_dust.y = (uint8_t)Y; }
/* the floor before the machine and under the first block can be got to (after reach) */
static int dust_seen(void) { if (!s_dust.what) return 1; int w = DROOMW / T; if (TWO) { int n = 0; for (int y = 0; y < DROOMH / T; y++) for (int x = 0; x < w; x++) n += s_maps[0][s_dust.y + y][s_dust.x + x] == 'O'; if (!n) return 0; } for (int k = 0; k < 2; k++) { int x = k ? DR->b[0].x : DR->mx + 2; if (s_dust.mir) x = w - 1 - x; if (!BIT(s_seen, (s_dust.y + DR->my) * MW + s_dust.x + x)) return 0; } return 1; }
