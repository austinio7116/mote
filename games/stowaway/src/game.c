#ifdef MOTE_HOST
#define _GNU_SOURCE
#endif
/*
 * Stowaway: the movement test for a roguelike platformer. One practice course, four worlds to see it in.
 * move.inc is the hero, things.inc all that can be thrown, blown up or trodden on, draw.inc the picture; this file ties them together.
 * Everything moves in steps of 1/120 s whatever the picture does, so a jump is always the same jump.
 */
#include "mote_api.h"
#include "mote_build.h"
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <math.h>
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#ifdef MOTE_HOST
#include <stdio.h>
#endif
#include "course.h"
#ifdef MOTE_MODULE_BUILD
int *__errno(void) { static int e; return &e; }      /* the library keeps a kilobyte of its state in memory only so that sinf() has somewhere to put an error */
#endif
#define MW 66
#define MH 60
#define HOT(n) __attribute__((noinline, section(".ramtext." #n)))
#define HOT_(n) HOT(n)
#define NOINL __attribute__((noinline))
#define RGB MOTE_RGB565
#define T 12
#define STEP0 (1.f / 120)
static float s_clock = STEP0;      /* a creature of the first decks lives by a slightly slower clock: things_step() */
#define STEP s_clock
enum { FREE, HANG, MANTLE, CLIMB, ZIP, OUT, CLING, ENTER, TURNED };
enum { NONE, POT, COIN, BIG, BOMB, WALKER, HANGER, MOREB, MORER, KEG, BLOCK, SHOT, GLOB, EGG, TURRET, CRUSHER, JET, SPRING, FAN, GEAR, MEDKIT, PET, CORE, HUSK, CASE, ALARM, VAT, WARE, BOLT, FROST, HOOK, SAW, SWAPB, RELIC, SEALED, GATE, FORGE, RING, GATEL, SWEEP, TRIP, BEAM, MIRROR, SNIPER, FIELD, PAD, LIGHT, CARD, TERM, BUG, POD, RAIL, LUNG, LADLE, CRANE, RAFT, MOVER, FROZEN, LEAPER, SPITTER, FLYER, CHARGER, FISH, CREEPER, BURSTER, THIEF, GUARD, JELLY, EMBER, SPLIT, BLOB, SHADE, PUFF, PUPPET, MIMIC, WELDER, ECHOER, MOUTH, GRUB, SWARM, BOMBER, THREAD, SINK, SKIP, SIDER, ICEW, SUIT, TRADER, BOSS };
enum { G_BLAST, G_FROST, G_HOOK, G_HAMMER, G_JET, G_BUB, G_SPRING, G_GRIP, G_HEAT, G_MAG, G_STICK, G_SCAN, G_SWAP, G_SCAT, G_SAW, G_WARP, G_GLIDE, G_DRONE, G_SPIKE, G_LUCK, G_BIGB, G_PHOENIX, G_KICK, G_HEAVY, G_MAGB, G_SHRINK, G_LAMP, G_RINGS, G_BELT, G_ICEB, G_SPARK, G_CLOCK, G_PUMP, G_RAY, G_COLLAR, G_OVER, NGEAR, W_BOMB = 40, W_ROPE, W_MED };
enum { SEC_KEY, SEC_LENS, SEC_HEART, SEC_EYE, SEC_STAR, NSEC };      /* the hidden way: what you carry for it */
enum { WILD, FLOODED, FURNACE, CARGO, INFESTED, NTHEME, HULK = NTHEME, COMET, HOLE, NPLACE }; static int s_theme;      /* five kinds of deck, and three worlds that are hidden */
#define SKIN (s_theme == HULK ? 1 : s_theme == COMET ? 0 : s_theme == HOLE ? 2 : 3)      /* which of the four sets of pictures */
static int s_flip;      /* the black hole: 1 while it is upside down. There the second layer of the route finder is this same deck turned over */
#define TWO (s_theme == HOLE)
#define LAY (TWO ? s_flip : s_lay)
static int light_deck(void); static float airy(void);      /* the deck where things weigh little */
#define SLOW (s_theme == HULK ? .55f : airy())
static float s_turnt, s_calm; static int s_ringoff;      /* the picture is still turning; nothing can hurt for a moment after; still inside the ring */
#define FOE(k) ((k) == WALKER || (k) == HANGER || (k) >= LEAPER)
typedef struct { float x, y, vx, vy, px, py, t, anim, stride, squash, coyote, want, still, look, cool, strike, throwing, hurt, safe, drop, mx0, my0, mx1, my1, rx; int8_t face, h, state, hearts, ground, crouch, rising, struck, rope, turning, quick, wet; int16_t carry; } Hero;
typedef struct { uint8_t kind, state, lay; int8_t dir; float x, y, vx, vy, t; } Item;
typedef struct { float x, top, len, full, y; uint8_t on, flying, lay; } Rope;
typedef struct { float x, y, vx, vy, t, t0; uint16_t c; uint8_t kind, r; } Bit;      /* 0 a speck, 1 smoke, 2 a ring, 3 a chip of ground */
#define NITEM 240
#define NROPE 16
#define NBIT 180
static char s_maps[2][MH][MW]; static int s_lay;
#define s_map (s_maps[s_lay])
 static Hero h; static struct { Item item[NITEM]; Bit bit[NBIT]; } s_stuff; static Rope s_rope[NROPE]; static int s_bitn;
#define s_item s_stuff.item
#define s_bit s_stuff.bit
#define s_world 3      /* the seed ship is where the hero comes from */
static int s_ambset, s_layout, s_menu, s_row, s_bombs, s_ropes, s_coins, s_won, s_deck, s_course; static uint32_t s_seedrun = 1; static float s_iris = 1; static uint8_t s_go;      /* what waits behind the closing of the eye: 1 the other layer, 2 the next deck, 3 a new run */
 static float s_time, s_acc, s_freeze, s_shake, s_camx, s_camy, s_lookx, s_looky, s_banner, s_doorx, s_doory, s_exitx, s_exity; static uint32_t s_seed = 77;
static struct { int8_t mx, my; uint8_t jump, up; } in;
static float rnd(float a, float b) { s_seed = s_seed * 1664525u + 1013904223u; return a + (b - a) * (float)(s_seed >> 8 & 0xffff) * (1 / 65536.f); }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float toward(float v, float to, float by) { return v < to ? fminf(v + by, to) : fmaxf(v - by, to); }
static int cellof(float v) { return (int)floorf(v * (1.f / T)); }
static char at(int x, int y) { return (unsigned)x < MW && (unsigned)y < MH ? s_map[y][x] : '#'; }
static int s_small, s_ductok;      /* the hero is half as tall; and at this moment it is the hero who asks */
static int solid(int x, int y) { char c = at(x, y); return c == '#' || (c >= 'a' && !(c == 'd' && s_ductok)); }      /* g glass, c a floor that gives way, k a crate, d a duct */
static int thin(int x, int y) { char c = at(x, y); return c == '=' || (c == 'H' && at(x, y - 1) != 'H' && at(x, y - 1) != '#'); }      /* the top rung bears you too */
static int hits(float x0, float y0, float x1, float y1) { int a = cellof(x0), b = cellof(x1 - .01f), c = cellof(y0), d = cellof(y1 - .01f); for (int y = c; y <= d; y++) for (int x = a; x <= b; x++) if (solid(x, y)) return 1; return 0; }
#include "sounds.inc"
static NOINL Bit *bit(int kind, float x, float y, float vx, float vy, float t, uint16_t c, int r) { Bit *b = &s_bit[s_bitn = (s_bitn + 1) % NBIT]; *b = (Bit){ x, y, vx, vy, t, t, c, (uint8_t)kind, (uint8_t)r }; return b; }
static const uint16_t DUST[4] = { RGB(216, 196, 188), RGB(196, 190, 130), RGB(255, 248, 232), RGB(168, 184, 224) };
static void dust(float x, float y, int n, float spread, float up) { for (int i = 0; i < n; i++) { float d = rnd(-1, 1); bit(1, x + d * 4, y - 1, d * spread, -rnd(.2f, 1) * up, rnd(.18f, .42f), DUST[SKIN], rnd(0, 1) < .4f ? 2 : 1); } }
static int s_dug, s_dug0x, s_dug0y, s_dug1x, s_dug1y;      /* 1: the whole map is new; 2: something has changed in these squares */
static int doorway(int x, int y);
static struct { float t; int gems, deck; uint8_t beaten, blows, here, saved, deck_ok, core; } s_log, s_prev;      /* what happened on this deck, and on the one before it, told on the walk between */
static float s_walk;      /* seconds on the walk between decks */
#define HEART_UP 1.25f      /* when the heart leaves the one you saved, and when it reaches you */
#define HEART_IN 2.35f
static int s_ready;      /* the next deck is made, and waits for you to have read that */
static uint32_t s_been[2][16];      /* what the map knows: squares of 4 x 4 that have been on the screen */
static int s_build, s_live;      /* the next deck is being made, for how many frames */
static uint8_t s_dark[MH * 2][MW * 2];      /* how deep in the rock; the deck builder borrows it for its spare copies */
static void dug(int x, int y) { if (s_dug == 1) return; if (!s_dug) { s_dug = 2; s_dug0x = s_dug1x = x; s_dug0y = s_dug1y = y; } if (x < s_dug0x) s_dug0x = x; if (x > s_dug1x) s_dug1x = x; if (y < s_dug0y) s_dug0y = y; if (y > s_dug1y) s_dug1y = y; }
#include "flow.inc"
static int s_branch, s_x2; static int area_of(int deck); static int is_boss(int deck); static int boss_of(int deck); enum { HORN, LANTERN, LOADER, WORM, QUEEN, SWALLOW, NBOSS }; static int s_secret, s_side, s_deep, s_found;      /* what is carried of the hidden way; in a hidden world till the next arena; past the Queen by the other door */
#define SEC(k) (s_secret >> (k) & 1)
#include "level.inc"
/* a way through must always stay usable. steel(): the floor of a hatch or of the exit, which nothing breaks; doorway(): the squares in front of it, where nothing may come to rest */
static int by_door(int x, int y, int side, int up) { if (s_flip) y = s_lh - 1 - y; for (int i = 0; i < s_ndoor; i++) if (abs(s_door[i].x - x) <= side && (up ? s_door[i].y - y >= 0 && s_door[i].y - y <= up : s_door[i].y + 1 == y)) return 1; int ex = (int)s_exitx / T, ey = (int)(s_exity - 1) / T; if (!s_lay && s_x2 && abs(s_x2 - x) <= side && (up ? ey - y >= 0 && ey - y <= up : ey + 1 == y)) return 1; return !s_lay && abs(ex - x) <= side && (up ? ey - y >= 0 && ey - y <= up : ey + 1 == y); }
static int fielded(int x, int y); static int steel(int x, int y) { char c = at(x, y); if (TWO && is_boss(s_deck) && !s_course) return c == '#' || c == '='; if (y == 6 && is_boss(s_deck) && !s_course && boss_of(s_deck) == WORM) return 1; if (!s_lay && in_den(x, y)) return 1; return (c == '#' || c == '=' || c == 'H') && (by_door(x, y, 1, 0) || fielded(x, y)); }
static int doorway(int x, int y) { return by_door(x, y, 0, 1); }
#define HALF 3.5f
static int room(float x, float y, float tall) { return !hits(x - HALF, y - tall, x + HALF, y); }
static void leave(int go); static void turn_over(int show); static int walk_x(float d); static Item *put(int kind, float x, float y);
#include "movers.inc"
static void dust_step(void), dust_pilot(void); static void dust_sign(int asked); static int block_under(float x, float y0, float y1, float *top), fire_begin(void), fire_at(void);      /* dust.inc */
#include "things.inc"
static void turn_over(int show); static void ring_step(void); static int slick(void);
#include "move.inc"
#include "turn.inc"
#include "tools.inc"
#include "den.inc"
static void scarf_reset(void);
#pragma GCC push_options
#pragma GCC optimize("Os")      /* titles and menus: small rather than quick */
#include "front.inc"
#pragma GCC pop_options
#include "breach.inc"
#pragma GCC push_options
#pragma GCC optimize("Os")
#include "dust.inc"
#pragma GCC pop_options
enum { M_BACK, M_HAVE, M_MAP, M_KEYS, M_AMB, M_NEW, M_AGAIN, NMENU }; static int s_maplay, s_havepage;
#include "draw.inc"
#include "laser_draw.inc"
#include "more_draw.inc"
#include "find_draw.inc"
#include "zone_draw.inc"
#include "den_draw.inc"
#ifdef MOTE_HOST
#include "stage.inc"
#include "robot.inc"
#endif
static void furnish(int l, char c, int x, int y) {
    float X = x * T + 6, Y = y * T + T; int k = c == 'o' ? COIN : c == 'O' ? BIG : c == 'p' ? POT : c == 'w' ? WALKER : c == 'h' ? HANGER : c == 'b' ? MOREB : c == 'r' ? MORER : c == 'x' ? KEG : c == 'e' ? EGG : c == 't' || c == 'T' ? TURRET : c == 'X' ? CRUSHER : c == 'j' ? SPRING : c == 'f' ? JET : c == 'u' ? FAN : c == 'L' ? LEAPER : c == 'S' ? SPITTER : c == 'F' ? FLYER : c == 'C' ? CHARGER : c == 'i' ? FISH : c == 'K' ? CASE : c == 'A' ? ALARM : c == 'P' ? PET : c == 'G' ? VAT : c == 'M' ? TRADER : c == '$' ? WARE : c == 'B' ? BOSS : c == 'q' ? CREEPER : c == 'y' ? BURSTER : c == 'Y' ? THIEF : c == 'V' ? GUARD : c == 'J' ? JELLY : c == 'm' ? EMBER : c == 'Q' ? SPLIT : c == 'U' ? SHADE : c == 'W' ? PUFF : c == 'v' ? PUPPET : c == 'R' ? RELIC : c == 'Z' ? SEALED : c == 'a' ? GATE : c == 'z' ? FORGE : c == '4' ? MIMIC : c == '5' ? WELDER : c == '6' ? ECHOER : c == '7' ? MOUTH : c == '8' ? GRUB : c == '9' ? SWARM : c == '0' ? BOMBER : c == 1 ? THREAD : c == 2 ? SINK : c == 3 ? SKIP : c == 4 ? SIDER : c == Z_POD ? POD : c == Z_ICEW ? ICEW : c == Z_RAIL ? RAIL : c == Z_LUNG ? LUNG : c == Z_LADLE ? LADLE : c == Z_CRANE ? CRANE : c == Z_RAFT ? RAFT : c == '!' ? GATEL : c == '%' ? SWEEP : c == '+' ? TRIP : c == '<' || c == '>' ? SNIPER : c == '{' || c == '}' ? BEAM : c == '/' || c == '`' || c == ',' || c == '\'' ? MIRROR : c == ':' || c == '"' ? FIELD : c == ']' ? PAD : c == '[' ? LIGHT : c == 'I' ? TERM : c == '\\' ? BUG : c == '2' || c == '3' ? GEAR : c == 'N' ? s_deck > 7 ? GUARD : WALKER : 0; if (c == 'l' && s_nlamp < NLAMP) { s_lamp[s_nlamp].x = (int16_t)X; s_lamp[s_nlamp].y = (int16_t)Y; s_lamp[s_nlamp++].lay = (uint8_t)l; }
    if (!k || (TWO && !s_course && (k == KEG || k == BURSTER))) return; Item *m = put(k, X, k == COIN ? Y - 2 : k == HANGER ? Y - 1 : Y); if (!m) return; m->lay = (uint8_t)l; if (k == CRUSHER) m->vx = m->y; if (k == TURRET) { m->dir = c == 't' ? 1 : -1; m->y -= 6; } if (k == FLYER) m->y -= 4; if (k == PUPPET) m->y -= 1; if (k == SWARM) { m->y -= 14; m->dir = 16; } if (k == BOMBER) m->y += 4; if (k == JET) m->t = rnd(0, 2.6f); if (k == KEG || k == EGG) m->t = 0; if (k >= WALKER && k != FLYER) m->t += .5f; if (k >= GATEL && k <= SNIPER) { m->t = k == GATEL ? rnd(0, 2.4f) : k == SWEEP ? rnd(0, 5) : 0; m->dir = c == '<' || c == '}' ? -1 : 1; m->state = c == '`' || c == ','; if (k == MIRROR) m->dir = c == ',' || c == '\''; }      /* a mirror with dir 1 is bolted fast */ gear_furnish(m); find_furnish(m, c); if (c == 'N') { s_find.foe = (int16_t)(m - s_item); s_find.kind2 = (uint8_t)k; s_find.card = 1; s_find.cx2 = m->x; s_find.cy = m->y; } if (k == POD) { m->vx = 0; m->vy = 4; } if (k == RAIL) { m->x -= 6; m->y -= T; m->state = (uint8_t)((x * 7 + y * 3) % 5); m->t = 0; m->vy = -1; } if (k >= LUNG && k <= RAFT) zone_furnish(m, x, y); if (k == BOSS) boss_begin(m);
}
static void blasts_clear(void) { memset(s_blast, 0, sizeof s_blast); }
static void arrive(void) { h.state = FREE; s_jet = 1; h.vx = h.vy = h.want = h.look = 0; h.crouch = 0; h.h = 13; h.rope = -1; h.ground = 1; h.coyote = .09f; h.px = h.x; h.py = h.y; h.safe = .8f; s_outt = OUT_T; memset(s_bit, 0, sizeof s_bit); blasts_clear(); s_dug = 1; s_shake = s_freeze = 0; scarf_reset(); s_lookx = h.face * 13; s_looky = 0; s_camx = h.x + s_lookx; s_camy = h.y - 14; }
/* everything on a new deck. The hero keeps hearts, bombs, ropes and coins */
static void deck_done(void);
static NOINL void deck(void) {
    s_flip = s_ringoff = 0; s_turnt = s_calm = 0;
    memset(s_item, 0, sizeof s_item); s_gold = 0; memset(s_rope, 0, sizeof s_rope); EV_CLEAR(); s_nlamp = 0; s_nden = 0; s_lay = 0; memset(s_been, 0, sizeof s_been); s_offer = 0; s_won = 0; h.carry = -1; h.face = 1;
    if (s_course) { memset(s_liq, 0, sizeof s_liq); s_theme = 0; memset(s_maps, '#', sizeof s_maps); s_ndoor = 0; s_lw = CW; s_lh = CH; for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) { char c = COURSE[y][x]; s_maps[0][y][x] = c == '#' || c == '=' || c == 'H' || c == '^' ? c : '.'; if (c == 'D') { s_doorx = x * T + 6; s_doory = y * T + T; } if (c == 'E') { s_exitx = x * T + 6; s_exity = y * T + T; } furnish(0, c, x, y); } }
    else if (s_live) { h.crouch = 0; h.h = 13; h.hurt = h.strike = h.throwing = h.squash = 0; h.turning = 0; scarf_reset(); make_begin(s_seedrun, s_deck); s_build = 1; s_iris = 0; return; } else make_deck(s_seedrun, s_deck);
    deck_done();
}
static NOINL void deck_done(void) {
    EV_CLEAR(); zone_begin(); s_build = 0; if (!s_ready) run_keep(); s_ready = 0; if (!s_course) {
#ifdef MOTE_HOST
        if (getenv("BW_STAGE")) stage(getenv("BW_STAGE"));
#endif
        for (int l = 0; l < 2; l++) for (int y = 0; y < s_lh; y++) for (int x = 0; x < s_lw; x++) { char c = s_mark[l][y][x]; if (!c) continue; int Y = y;
            if (c == 'p' || c == 'w' || c == 'b' || c == 'r' || c == 'O' || c == 'l' || c == 'x' || c == 'e' || c == 'K' || c == 'A' || c == 'P' || c == 'y' || c == 'Y' || c == 'V' || c == 'Q' || c == 'W' || c == '4' || c == '8') { while (Y < s_lh - 1 && !g_foot(l, x, Y)) Y++; char q = g_at(l, x, Y); if (q == '^' || q == '#') continue; } if (c == 'h') { while (Y > 1 && g_open(l, x, Y - 1)) Y--; if (y - Y > 3) continue; }
            if ((c == 'w' || c == 'h') && !l && abs(x * T - (int)s_doorx) < 84 && abs(y * T - (int)s_doory) < 60) continue; furnish(l, c, x, Y); } }
    dust_begin(); movers_begin(); core_place(); more_reset();
#ifdef MOTE_HOST
    if (getenv("BW_WHERE") && s_nook.kind) fprintf(stderr, "WHERE %d at %d,%d of deck %d\n", 200 + s_nook.kind, DENX - s_nook.dir, s_nook.Y + 6, s_deck);
    if (getenv("BW_WHERE")) for (int k = 0; k < NITEM; k++) { const Item *m = &s_item[k]; if (m->kind >= POD && m->kind < MOVER) fprintf(stderr, "WHERE %d at %d,%d of deck %d\n", m->kind, cellof(m->x), cellof(m->y - 1), s_deck); }
#endif
   trail_reset(); s_small = 0; breach_reset(); memset(&s_log, 0, sizeof s_log); s_log.t = s_runt; s_log.gems = s_coins; s_log.deck = s_deck; for (int i = 0; i < NITEM; i++) s_log.here |= s_item[i].kind == PET;
    h.x = s_doorx; h.y = s_doory; arrive(); s_banner = 2.2f; den_begin(); if (light_deck()) sfx(S_WEIGHT, 1);
#ifdef MOTE_HOST
    if (getenv("BW_DGO") && s_dust.what) { float X, Y; lamp_at(&X, &Y); h.x = h.px = X + (s_dust.mir ? -1 : 1) * atof(getenv("BW_DGO")); h.y = h.py = Y + LENS; h.face = s_dust.mir ? -1 : 1; arrive(); scarf_reset(); s_banner = 0; }      /* start so far before the machine */
#endif
#ifdef MOTE_HOST
    /* BW_POS=x,y,layer: start there and not at the door */
    { int x, y, l = 0; if (getenv("BW_POS") && s_deck == (getenv("BW_DECK") ? atoi(getenv("BW_DECK")) : 0) && sscanf(getenv("BW_POS"), "%d,%d,%d", &x, &y, &l) >= 2) { s_lay = l; h.x = x * T + 6; h.y = y * T + T; arrive(); scarf_reset(); if (getenv("BW_QUIET")) s_banner = 0; } }
    if (getenv("BW_HOLD") && h.carry < 0) { Item *m = put(atoi(getenv("BW_HOLD")) ? BOMB : POT, h.x, h.y); if (m) { m->t = 9; h.carry = (int16_t)(m - s_item); } }      /* BW_HOLD=0 a pot, 1 a bomb in the hands */
#endif
}
static NOINL void restart(void) { memset(&h, 0, sizeof h); h.hearts = 4; s_bombs = 4; s_ropes = 4; s_coins = 0; s_deck = 0; s_branch = 0; s_secret = s_side = s_deep = 0; gear_reset(); if (s_course) s_bombs = s_ropes = 8; deck(); }
static void leave(int go) { if (!s_go) s_go = (uint8_t)go; }
static void eye(float dt) {      /* closes on the hero, and opens again somewhere else */
    if (s_go) { if ((s_iris -= dt * 3.6f) <= 0) { s_iris = 0; int g = s_go; s_go = 0; if (g == 1) { s_lay ^= 1; if (h.carry >= 0) s_item[h.carry].lay = (uint8_t)s_lay; arrive(); } if (g == 2) { s_prev = s_log; s_prev.deck_ok = 1; s_prev.t = s_runt - s_log.t; s_prev.gems = s_coins - s_log.gems; s_deck++; if (is_boss(s_deck)) s_side = 0; if (SEC(SEC_HEART) && h.hearts + s_gift < 7) h.hearts++; note(); deck(); } if (g == 3) { s_seedrun = s_seedrun * 1664525u + (uint32_t)(s_time * 977) + 7u; restart(); } if (g == 4) restart(); if (g == 5) run_over(s_homely); } } else if (s_iris < 1) s_iris = fminf(1, s_iris + dt * 3);
}
static void g_init(void) {
    from_begin(); sines(); uint8_t b[3]; s_layout = 1; if (mote->load(0, b, 3) == 3 && (b[0] & 0xFE) == 0xBA) { s_layout = b[2] & 1; s_ambset = (b[2] >> 1) % 3; if (b[0] == 0xBB && b[1] < 20) s_reach = b[1]; }      /* A jumps unless you say otherwise */ s_seedrun = (uint32_t)mote->micros() | 1;
#ifdef MOTE_HOST
    s_seedrun = getenv("BW_SEED") ? (uint32_t)atoi(getenv("BW_SEED")) : 1; s_course = getenv("BW_COURSE") != 0; if (getenv("BW_LAYOUT")) s_layout = atoi(getenv("BW_LAYOUT")) & 1;
#endif
    book_load(); restart(); s_live = 1; to_title(); pic_memory(); if (s_nslot) pic(OUTSIDE);
#ifdef MOTE_HOST
    if (!getenv("BW_TITLE") && (getenv("BW_SEED") || getenv("BW_STAGE") || getenv("BW_COURSE") || getenv("BW_DECK") || getenv("BW_AUTO"))) { s_live = 0; run_new(); s_live = 1; if (getenv("BW_COURSE")) { s_course = 1; restart(); } }
#endif
#ifdef MOTE_HOST
    if (!getenv("BW_AUTO") || getenv("MOTE_REC"))      /* a recording mixes on the game's thread, so the look-ahead robot can have sound */
#endif
    sound_start();
#ifdef MOTE_HOST
    if (getenv("BW_BRANCH")) s_branch = atoi(getenv("BW_BRANCH")); if (getenv("BW_SIDE")) s_side = 1; if (getenv("BW_DEEP")) s_deep = 1; if (getenv("BW_DECK")) { s_deck = atoi(getenv("BW_DECK")); deck(); } if (getenv("BW_BACK") && s_ndoor) { int d = atoi(getenv("BW_BACK")) % s_ndoor; h.x = s_door[d].x * T + 6; h.y = s_door[d].y * T + T; s_lay = 1; arrive(); } if (getenv("BW_MENU")) { s_menu = 1; s_row = atoi(getenv("BW_MENU")); } if (getenv("BW_QUIET")) s_banner = 0; if (getenv("BW_GEAR")) for (const char *q = getenv("BW_GEAR"); *q; q++) { if (*q >= '0' && *q <= '9') s_secret |= 1 << (*q - '0'); else wear(*q < 'a' ? *q - 'A' + 26 : *q - 'a'); } if (getenv("BW_HEARTS")) h.hearts = (int8_t)atoi(getenv("BW_HEARTS")); if (getenv("BW_COINS")) s_coins = atoi(getenv("BW_COINS"));
#endif
}
static void keep(void) { uint8_t b[3] = { 0xBB, s_reach, (uint8_t)(s_layout | s_ambset << 1) }; mote->save(0, b, 3); }
static const uint8_t KEY[2][4] = { { MOTE_BTN_RB, MOTE_BTN_LB, MOTE_BTN_A, MOTE_BTN_B }, { MOTE_BTN_A, MOTE_BTN_LB, MOTE_BTN_B, MOTE_BTN_RB } };      /* jump, rope, strike, bomb */
static NOINL void menu(const MoteInput *i) {
    if (mote_just_pressed(i, MOTE_BTN_UP)) { s_row = (s_row + NMENU - 1) % NMENU; sfx(S_MOVE, 1); } if (mote_just_pressed(i, MOTE_BTN_DOWN)) { s_row = (s_row + 1) % NMENU; sfx(S_MOVE, 1); }
    int d = mote_just_pressed(i, MOTE_BTN_RIGHT) - mote_just_pressed(i, MOTE_BTN_LEFT), a = mote_just_pressed(i, MOTE_BTN_A);
    if (s_row == M_MAP && (d || a)) { s_maplay ^= 1; sfx(S_MOVE, 1); } if (s_row == M_HAVE && (d || a)) { s_havepage += d < 0 ? -1 : 1; sfx(S_MOVE, 1); } if (s_row == M_KEYS && (d || a)) { s_layout ^= 1; sfx(S_MOVE, 1); keep(); } if (s_row == M_AMB && (d || a)) { s_ambset = (s_ambset + (d < 0 ? 2 : 1)) % 3; sfx(S_MOVE, 1); keep(); }
    if (a && (s_row == M_NEW || s_row == M_AGAIN)) { s_menu = 0; if (s_row == M_NEW && !s_course) { h.hearts = 0; s_by = -1; run_over(0); } else to_title(); return; }
    if ((s_row == M_BACK && a) || mote_just_pressed(i, MOTE_BTN_MENU) || mote_just_pressed(i, MOTE_BTN_B)) { s_menu = 0; in.jump = 0; h.want = 0; }
}
#ifdef MOTE_HOST
static void robot(void) {      /* BW_AUTO: runs to the right, for films and long tests */
    static int hold, dir = 1; in.mx = (int8_t)dir; in.my = 0; if (hold > 0) hold--; int fy = cellof(h.y - 6), ahead = cellof(h.x + dir * 13), under = cellof(h.y + 3); int foe = 0;
    for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if ((m->kind == WALKER || m->kind == HANGER || m->kind == POT) && fabsf(m->y - h.y) < 14 && (m->x - h.x) * dir > 0 && (m->x - h.x) * dir < 21) foe = 1; }
    if (foe && h.strike <= 0 && h.state == FREE) use_hand(); int gap = !solid(cellof(h.x + dir * 7), under) && !thin(cellof(h.x + dir * 7), under);
    int tall = 1; for (int k = 0; k < 5; k++) tall &= solid(ahead, fy - k); if (tall && on_thin()) { in.my = 1; h.want = .1f; hold = 10; in.jump = 1; return; }
    if (h.state == FREE && h.ground && hold <= 0 && (solid(ahead, fy) || at(ahead, fy) == '^' || gap)) { h.want = .1f; hold = 22; } if (h.state == HANG) in.my = -1; in.jump = hold > 2; if (cellof(h.x) >= MW - 5) dir = -1; if (cellof(h.x) < 38 && cellof(h.y) > 17) dir = 1;
}
#endif
#ifdef MOTE_HOST
#include "ahead.inc"
static void fight_log(void) { static int n, last = -1, hearts = -1, st = -1; if (!getenv("BW_FIGHT") || s_sim || !is_boss(s_deck) || !s_boss.m || s_build) return; n++; if (hearts >= 0 && h.hearts < hearts) fprintf(stderr, "%6d HURT in state %d at %.0f,%.0f by %d\n", n, s_boss.m->state, h.x, h.y, s_by); hearts = h.hearts; if (s_boss.hp != last || n % 60 == 0 || st != s_boss.m->state) { st = s_boss.m->state; last = s_boss.hp; fprintf(stderr, "%6d %s hp %d state %d at %.0f,%.0f hero %.0f,%.0f hearts %d\n", n, BNAME[s_boss.kind], s_boss.hp, s_boss.m->state, s_boss.m->x, s_boss.m->y, h.x, h.y, h.hearts); } if (s_boss.hp <= 0) { static int q; if (q++ == 95) { fprintf(stderr, "%6d WON hearts %d\n", n, h.hearts); exit(0); } } if (h.state == OUT) { static int q; if (q++ == 60) { fprintf(stderr, "%6d LOST hp %d\n", n, s_boss.hp); exit(0); } } }
#endif
static int make_ready(void) { if (s_deck >= LAST) { if (s_build > 45) { home(); return 1; } return 0; } static int ok; if (s_build == 2) ok = 0; s_due = (uint32_t)mote->micros() + 5000; s_slice = 1; while (!ok && !late()) ok = make_step(s_deck); s_slice = 0; return ok && s_build > 45; }
/* a run by script does not wait to be told to go on */
static int told_enough(void) {
#ifdef MOTE_HOST
    static int a = -1; if (a < 0) a = getenv("BW_AUTO") || getenv("BW_DECK") || getenv("BW_STAGE") || getenv("BW_SKIP") || getenv("BW_SUM"); if (a) return s_build > (getenv("BW_TELL") ? atoi(getenv("BW_TELL")) : 0);
#endif
    return 0;
}
/* which background the sound side is to play, and how loud: softer in the menu, when you are lost and when the hull is open */
static void amb_where(void) {
    int w = s_scene != PLAY || s_build ? A_WALK : s_homely ? A_HOME : boss_on() ? A_BOSS : is_boss(s_deck) && !s_course ? A_WALK : s_lay && s_theme < NTHEME ? A_BEHIND : s_theme; float v = s_ambset == 2 ? 0 : s_ambset ? 110 : 255;
    if (s_scene == PLAY && !s_build) { if (h.state == OUT) v *= .4f; else if ((timed() && s_left <= 0)) v *= .4f; } if (s_menu) v *= s_row == M_AMB ? 1 : .5f; s_ambwant = (uint8_t)w; s_ambvol = (uint8_t)v;
#ifdef MOTE_HOST
    { static int a = -1, b = -1; if (getenv("BW_AMB") && (a != w || b != (int)v)) fprintf(stderr, "background %d at %d, deck %d time %.1f\n", a = w, b = (int)v, s_deck, s_time); }      /* BW_AMB=1: say what is played */
#endif
}
/* which backdrops may be wanted soon, the likeliest first: they are unpacked while this one is still seen, so nobody ever waits for one */
static NOINL void pics_soon(void) {
#ifdef MOTE_HOST
    if (s_sim) return;      /* the robot's look ahead */
#endif
    int8_t w[4]; int n = 0, d = s_deck + 1, title = skin_of((int)((s_seedrun >> 7) % NTHEME)); w[n++] = (int8_t)OUTSIDE;
    if (s_scene == TITLE || s_scene == BOOK || s_scene == CUT) { w[n++] = (int8_t)(s_canon ? s_canpic : 3); w[n++] = 3; }
    else if (s_scene == OVER) { w[n++] = 3; w[n++] = (int8_t)title; }
    else if (s_build) { if (s_deck >= LAST) w[n++] = 9; else if (s_theme < NTHEME) w[n++] = 4; }
    else { int next = skin_of(theme_of(d, is_boss(d) ? 0 : s_side)); if (s_won || s_go == 2) w[n++] = (int8_t)next; if (s_menu) w[n++] = (int8_t)title; if (s_theme < NTHEME && !s_homely) w[n++] = 4; if (n < 4) w[n++] = (int8_t)next; }
    pic_ahead(w, n, s_build && !s_ready ? 4000 : s_go || s_won || s_build || s_scene != PLAY ? 5000 : 2000);
}
static void g_play(float dt) {
#ifdef MOTE_HOST
    { static int a3 = -1; if (a3 < 0) a3 = getenv("BW_AUTO") && atoi(getenv("BW_AUTO")) == 3; s_aut3 = a3; if (a3 && !s_sim) ahead(dt); if (a3 && s_homely && s_scene != PLAY && !s_sim) { static int n; if (++n == 260) exit(0); } }
    /* BW_DIE=n: the run ends n frames in; and every change of scene is said */
    if (getenv("BW_DIE")) { static int n, was = -1; n++; if (n == atoi(getenv("BW_DIE"))) { h.hearts = 0; h.state = OUT; h.t = 0; } if (was != s_scene) { fprintf(stderr, "scene %d at frame %d, runs %d\n", s_scene, n, s_book.runs); was = s_scene; } }
#endif
    const MoteInput *i = mote->input(); if (dt > .05f) dt = .05f; s_time += dt; sfx_tick(dt); amb_where(); if (s_build) { s_iris = fminf(1, s_iris + dt * 5); h.vx = 88; h.state = FREE; h.ground = 1; h.stride += 88 * dt; h.anim += dt; breeze(dt, 88); if (s_build == 1) s_walk = 0; float was = s_walk; s_walk += dt; if (s_prev.deck_ok && s_prev.saved) { if (was < HEART_UP && s_walk >= HEART_UP) sfx(S_CROAK, .5f), sfx(S_COIN, 1); if (s_prev.saved == 2 && was < HEART_IN && s_walk >= HEART_IN) gift(), sfx(S_BIG, 1); }
        ++s_build; if (!s_ready) { if (!make_ready()) return; s_ready = 1; if (s_deck < LAST) run_keep(); }      /* the run is kept now, so it may be switched off while you read */
        if (s_ready && !(mote_just_pressed(i, MOTE_BTN_A) || mote_just_pressed(i, MOTE_BTN_B) || told_enough())) return; gift(); s_iris = 0; if (s_deck >= LAST) { s_build = s_ready = 0; h.x = s_doorx; h.y = s_doory; arrive(); s_banner = 0; h.safe = 1e9f; } else deck_done(); return; } if (s_scene != PLAY) { front(i, dt); return; } if (!s_menu) eye(dt); if (s_scene != PLAY || s_build) return;      /* the eye shut on this run or this deck: nothing more happens in it, or a fallen hero asks for the end twice and the next run gets it */
    if (s_menu) { menu(i); return; } if (mote_just_pressed(i, MOTE_BTN_MENU)) { s_menu = 1; s_row = 0; s_maplay = s_lay; sfx(S_CHOOSE, 1); return; }
    s_toldt -= dt; const uint8_t *k = KEY[s_layout]; static int8_t lastx; if (mote_just_pressed(i, MOTE_BTN_LEFT)) lastx = -1; if (mote_just_pressed(i, MOTE_BTN_RIGHT)) lastx = 1; in.mx = (int8_t)(mote_pressed(i, MOTE_BTN_RIGHT) - mote_pressed(i, MOTE_BTN_LEFT)); if (!in.mx && mote_pressed(i, MOTE_BTN_LEFT)) in.mx = lastx;      /* both held: the one pressed last */
    in.my = (int8_t)(mote_pressed(i, MOTE_BTN_DOWN) - mote_pressed(i, MOTE_BTN_UP)); in.jump = mote_pressed(i, k[0]); in.up = mote_just_pressed(i, MOTE_BTN_UP); s_uptap -= dt; for (int q = 0; q < 4; q++) if (mote_just_pressed(i, k[q])) { s_uptap = 0; tool_now(1); } if (fire_keys(i)) goto played; if (in.up && up_twice()) in.up = 0; tool_held(mote_pressed(i, MOTE_BTN_UP), dt);
    if (mote_just_pressed(i, k[0])) h.want = .12f; if (h.state != OUT && h.hurt <= 0) { if (mote_just_pressed(i, k[1])) use_rope(); if (mote_just_pressed(i, k[2])) use_hand(); if (mote_just_pressed(i, k[3])) use_bomb(); }
    played:;
#ifdef MOTE_HOST
    /* BW_KILL=n: struck down n frames in, with BW_END=0..11 for the way it goes */
    if (getenv("BW_KILL") && !s_build && s_scene == PLAY) { static int n; if (++n == atoi(getenv("BW_KILL"))) { h.hearts = 1; h.safe = 0; hero_hurt(h.x + 4, 1); } }
    /* BW_SLAY=n: the great one of this deck is beaten n frames in, to see and to count how it goes */
    if (getenv("BW_SLAY") && !s_build && s_scene == PLAY && boss_on()) { static int n; if (++n == atoi(getenv("BW_SLAY"))) { s_boss.hp = 0; s_boss.die = 2.2f; } }
    /* BW_SUM: what is on this deck, as one number, to compare a run gone on with against the one that was left */
    if (getenv("BW_SUM") && !s_build && !s_go && s_scene == PLAY) { static int said = -1; if (said != s_deck) { said = s_deck; uint32_t c = 5381; for (int i = 0; i < NITEM; i++) if (s_item[i].kind) c = c * 33 + (uint32_t)(s_item[i].kind * 7919 + s_item[i].lay * 31 + (s_item[i].kind == WARE ? s_item[i].dir * 101 + (int)s_item[i].vx : 0)); uint32_t e = 5381, f = 5381; for (int i = 0; i < (int)sizeof s_maps; i++) e = e * 33 + ((const uint8_t *)s_maps)[i]; for (int i = 0; i < (int)sizeof s_before; i++) f = f * 33 + s_before[i]; fprintf(stderr, "sum deck %d things %08x map %08x lately %08x pool %x have %x hearts %d gems %d seed %u branch %d wanted %d pets %d cases %d machine %d room %d holds %d %d lens %d\n", s_deck, (unsigned)c, (unsigned)e, (unsigned)f, (unsigned)s_pool, (unsigned)s_have, h.hearts, s_coins, (unsigned)s_seedrun, s_branch, s_wanted, s_petsnow, s_casesnow, s_dust.what, s_dust.room, s_dust.prize, s_dust.gear, s_dust.mir); } }
    /* BW_SKIP=0|1: from deck to deck to the very end, by the first way out or the second */
    if (getenv("BW_SKIP")) { static int w; int busy = 0; if (getenv("BW_HIDDEN") && !s_go && !s_won) { static int wait; for (int i = 0; i < NITEM; i++) { int k = s_item[i].kind; if (k == RELIC || (k == SEALED && SEC(SEC_KEY)) || k == GATE || (k == FORGE && !s_item[i].state && SEC(SEC_LENS) && s_secret & 12)) { busy = 1; if (++wait % 30) break; h.safe = 9; h.state = FREE; h.ground = 1; h.vx = h.vy = 0; s_lay = s_item[i].lay; h.x = s_item[i].x; h.y = s_item[i].y; fprintf(stderr, "hidden deck %d kind %d what %d\n", s_deck, k, s_item[i].dir); if (k >= GATE) { in.up = 1; hero_step(); in.up = 0; } break; } } }      /* BW_HIDDEN: and by the hidden way */
        if (!busy && ++w % 40 == 0 && !s_go && !s_won) { fprintf(stderr, "skip deck %d theme %d boss %d hearts %d pool %x\n", s_deck, s_theme, is_boss(s_deck) ? s_boss.kind : -1, h.hearts, s_book.pool); if (s_deck >= LAST) { if (!getenv("BW_STAY")) leave(5); } else { s_boss.hp = 0; h.state = FREE; h.x = s_x2 && atoi(getenv("BW_SKIP")) ? s_x2 * T + 6 : s_exitx; h.y = s_exity; h.ground = 1; h.vx = h.vy = 0; h.safe = 9; s_lay = 0; s_pet = 1; in.up = 1; hero_step(); in.up = 0; } } }
    static int aut = -1, f1; f1 = 1; if (aut < 0) aut = getenv("BW_AUTO") ? atoi(getenv("BW_AUTO")) : 0; stage_light(); stage_crack(); if (aut == 1) robot();
#endif
    if (s_deck >= LAST && !s_course && (mote_just_pressed(i, MOTE_BTN_B) || s_runt < 0) && s_banner <= 0) leave(5);
    if (s_turnt > 0) s_turnt -= dt; s_banner -= dt; if (s_shake > 0) s_shake -= dt; if (s_freeze > 0) s_freeze -= dt; else if (!s_go) { s_acc += dt; while (s_acc >= STEP0) { s_acc -= STEP0; h.px = h.x; h.py = h.y;
#ifdef MOTE_HOST
            if (aut == 2) bot_play(); if (aut == 3) { ahead_play(f1); f1 = 0; }
#endif
            hero_step(); more_step(); if (!world_waits()) { things_step(); finds_step(); breach_step(); } in.up = 0; } if (still_now()) s_lag += dt * .9f; bits_step(still_now() ? dt * .1f : dt); scarf_step(dt); }
#ifdef MOTE_HOST
    if (aut == 3) ahead_tick(); fight_log();
#endif
    camera(dt); for (int y = cellof(s_camy - 50) >> 2; y <= cellof(s_camy + 50) >> 2; y++) for (int x = cellof(s_camx - 50) >> 2; x <= cellof(s_camx + 50) >> 2; x++) if (x >= 0 && (unsigned)y < 16) s_been[s_lay][s_flip ? ((s_lh - 1 >> 2) - y) & 15 : y] |= 1u << x; if (!s_menu && s_scene == PLAY) s_runt += dt; if (h.state == OUT && (s_still > 1.9f || h.t > 5 || (s_still > .5f && (mote_just_pressed(i, MOTE_BTN_A) || mote_just_pressed(i, MOTE_BTN_B))))) { if (s_course) leave(4); else leave(5); } 
#ifdef MOTE_HOST
    if (getenv("BW_SCENE") && !s_sim) { static int n; if (n++ % 6 == 0) { fprintf(stderr, "SC %d d%d h%d su0 o%d", n - 1, s_deck, h.hearts, h.state == OUT); for (int i = 0; i < NITEM; i++) { const Item *m = &s_item[i]; if (m->lay != s_lay || fabsf(m->x - s_camx) > 60 || fabsf(m->y - s_camy) > 60) continue; if (m->kind >= THREAD && m->kind <= SIDER) fprintf(stderr, " %c%d", "TNKF"[m->kind - THREAD], m->state & 15); else if (m->kind == TURRET || m->kind == POT) fputs(m->kind == POT ? " p" : " g", stderr); } fputs("\n", stderr); } }      /* for choosing scenes */
    if (getenv("BW_LOG") && !s_sim) fprintf(stderr, "%.2f x %.1f y %.1f vx %.0f vy %.0f st %d gr %d cr %d hearts %d coins %d bombs %d ropes %d deck %d lay %d flip %d\n", s_time, h.x, h.y, h.vx, h.vy, h.state, h.ground, h.crouch, h.hearts, s_coins, s_bombs, s_ropes, s_deck, s_lay, s_flip);
    if (getenv("BW_HOLD") && !s_sim) for (int i = 0; i < NITEM; i++) if ((s_item[i].kind == POT || s_item[i].kind == BOMB) && s_item[i].state == 1) fprintf(stderr, "HELD %.1f %.1f %.0f %.0f from %.1f %.1f\n", s_item[i].x, s_item[i].y, s_item[i].vx, s_item[i].vy, h.x, h.y);
#endif
}
static void g_update(float dt) { g_play(dt); pics_soon(); }
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .overlay = g_overlay, .config = { .max_points = 4 } };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Stowaway", "austinio7116");
MOTE_GAME_VERSION("0.9.2");
