/* Leviathan: the whole game with no drawing. A battle is a State; everything in it is settled by these functions, so a preview is just a copy that is played on. */
#ifndef LEVI_RULES_H
#define LEVI_RULES_H
#include <stdint.h>
#define GW 8
#define GH 6
#define NCELL (GW * GH)
#define CREW 3
#define HOOK0 3
#define NHOOK 6
#define FOE0 (HOOK0 + NHOOK)
#define NFOE 10
#define NU (FOE0 + NFOE)
#ifndef TEMPER
#define TEMPER 6
#endif                       /* here the giant goes under */
enum { UP, RIGHT, DOWN, LEFT };
extern const int8_t DX[4], DY[4];
/* who */
enum { K_NONE, K_HARPOON, K_ANCHOR, K_DRUM, K_DIVER, K_GARDEN, K_SINGER, K_KITE, K_BOMB, K_HOOK, K_DROWNED, K_BRUTE, K_SPIT, K_GNAW, K_LURE, K_WARDEN,
       K_BONES, K_PUFFER, K_BOSUN, K_SHELL, K_NET, K_PIPER, K_PILE, K_HOOKMASTER, K_BELL, K_NETQUEEN, K_POWDER, K_ADMIRAL, K_FOLK, NKIND };      /* PILE: bones lying down. FOLK: people to be taken aboard; they stand where hooks are kept */
#define NCREW 8
#define IS_CREW(k) ((k) >= K_HARPOON && (k) <= K_BOMB)
#define IS_FOE(k) ((k) >= K_DROWNED && (k) < K_FOLK)
#define IS_BOSS(k) ((k) >= K_HOOKMASTER && (k) <= K_ADMIRAL)
#define WIDE(k) ((k) == K_BELL || (k) == K_NETQUEEN || (k) == K_POWDER || (k) == K_ADMIRAL)      /* hits every square it shows, not only the first with someone in it */
enum { F_MOVED = 1, F_ACTED = 2, F_OVER = 4, F_HELD = 8, F_SAFE = 16, F_TWO = 32, F_OPEN = 32, F_NET = 64, F_HIT = 128 };                       /* F_OVER: in the sea, back next round. F_HELD: does not slide this round. F_SAFE: cannot be hurt this round. F_TWO: used the second thing they can do. F_OPEN (enemies): hurt 1 more this round. F_NET: cannot walk next round. F_HIT (enemies): its shell has taken a blow this round */
/* gifts. Each of the two things they can do has two paths, and only one of the two can be taken */
enum { U_HP = 1, U_MOVE = 2, U_1A = 4, U_1B = 8, U_SOFT = 16, U_2A = 32, U_2B = 64 };
#define NGIFT 7
/* the same byte for an enemy: what is special about it */
enum { T_HEAVY = 1, T_THORNY = 2, T_BURST = 4, T_SPLIT = 8, T_QUICK = 16, T_FIERCE = 32, T_ARMOUR = 64 };
#define NTRAIT 7
/* relics: one bit each, for the whole crew and the whole journey */
enum { R_OIL, R_BONEDRUM, R_BELL, R_BOOTS, R_FEATHER, R_PEARLNET, R_FISHHOOK, R_SEED, R_THORN, R_MORTAR,
       R_CLOAK, R_SPORES, R_MOSSBAG, R_BLOOD, R_FURY, R_STEADY, R_MILK, R_LULLABY, R_GLASS, R_ROPE,
       R_GLOVES, R_FILE, R_CHARM, R_CROWBAR, R_HORN, R_TOOTH, R_HERDBELL, R_LANTERN, R_CORK, R_MIRROR,
       R_SEAGLASS, R_BAIT, R_FISH, R_LOCKET, R_OAR, R_WHET, R_SOUP, R_PURSE, R_RING, R_SPYGLASS, NRELIC };
#define HAS(s, r) ((int)((s)->rel >> (r) & 1))
/* what the battle is about */
enum { GOAL_HOOKS, GOAL_RESCUE, GOAL_STORM, GOAL_GREAT, GOAL_AMBUSH, GOAL_BOSS, NGOAL };
typedef struct { int8_t k, x, y, hp, max, mv, d; uint8_t fl, up; } Unit;    /* d: which way it will strike, -1 not at all */
enum { G_FLAT, G_MOSS, G_BLOCK };
enum { WHALE, STAG, TORTOISE, MANTA, CRAB, LAND, BOAT, NGIANT };
enum { M_REST, M_TILT, M_WASH, M_TOSS, M_FALL, M_RIPPLE, M_CLAW, NMOVE };
enum { H_WAVE = 1, H_ROOTS = 2, H_SHELL = 4, H_WIND = 8, H_CLAW = 16 };      /* what a freed giant does for you, once a battle: bit = 1 << giant */
typedef struct {
    Unit u[NU]; uint8_t g[NCELL], bh[NCELL]; uint8_t giant, tier, tide, round, limit, temper, mv, md, mc, herd, guard, roots, pulled, sunk; int8_t sp[4], spk[4]; uint8_t nsp; int8_t over; uint32_t rng;
    uint64_t rel; uint8_t goal, boss, elite, hard, saved, lost, left, loot, once[2], cnt[2], rb, bt, nmk, nbq, mk[3], bq[6], bk[6]; int8_t src;      /* over: 1 won, -1 lost, -2 no crew left. once: relics used up this battle; cnt: how often; rb: used this round. left: how many are still to climb aboard (ambush). bt: what the boss is counting. mk: where its bombs land. bq, bk: bursts and splits still to happen. src: who is doing this, -1 nobody */
} State;
/* what happened, for the pictures. g: things with the same number happen together */
enum { E_STEP, E_HIT, E_FALL, E_DIE, E_STRIKE, E_BUMP, E_BLOCK, E_TEMPER, E_GIANT, E_SPAWN, E_NOSPAWN, E_BACK, E_WALK, E_PULL, E_FREE, E_UNDER, E_GROW, E_CALL, E_HEAL, E_HOLD, E_SAFE, E_SLEEP, E_TURN, E_SHELL, E_KIND, E_BURST, E_SAVED, E_NETTED, E_PLANT, E_RELIC };
typedef struct { uint8_t e, u, g; int8_t x0, y0, x1, y1, v; } Ev;
#define NEV 380
typedef struct { Ev e[NEV]; int n, g; } Log;
extern Log *g_log;                     /* 0: nobody is watching */
/* targets of an act: a square 0..47, a way 48..51, or 52 for right here; T_TWO added: the second thing this one can do */
#define T_TWO 64
#define NTARGET 128
#define NSTRIKE 16                    /* the most squares one blow can cross */
#define T_WAY 48
#define T_HERE 52
#define CELL(x, y) ((y) * GW + (x))
uint32_t rnd(uint32_t *s);
void crew_init(Unit *u, int kind);
typedef struct { uint8_t giant, tier, tide, goal, elite, boss, herd; uint64_t rel; } Setup;      /* boss: its kind, or 0 */
void battle_make(State *s, const Setup *b, const Unit *crew, uint32_t seed);
int  blow(const State *s, int i);                         /* how much an enemy's blow hurts */
int  walks(const State *s, int i);
int  hooks_left(const State *s);
int  foes_left(const State *s);
int  gift_open(const Unit *u, int g);                     /* can this one still take gift number g? */
int  unit_at(const State *s, int x, int y);
int  tilt_far(const State *s);
void reach(const State *s, int c, int8_t *dist);          /* dist[cell]: steps to it, -1 never */
int  path_to(const State *s, int c, int cell, uint8_t *cells);
void crew_move(State *s, int c, int cell);
int  targets(const State *s, int c, uint8_t *t);          /* what this one could act on from here */
void crew_act(State *s, int c, int t);
int  strikes(const State *s, int i, uint8_t *cells);      /* the squares an enemy's blow will cross */
int  giant_cells(const State *s, uint8_t *cells);         /* the squares the giant's move will hit, for the moves that aim */
void herd_call(State *s, int g, int way);
void round_foes(State *s);                                /* the enemies strike */
void round_giant(State *s);                               /* the giant moves, new ones climb up */
void round_next(State *s);                                /* the enemies walk and choose; the giant's next move is known */
/* the chart: one for each of three acts. Days go left to right */
#define ACTS 3
#define COLS 5
#define LANES 3
enum { N_NONE, N_GIANT, N_VILLAGE, N_SEA, N_ISLE, N_LAND, N_ELITE, N_BOSS, N_CHEST, N_AMBUSH };
#define W_GIANT(w) ((w) & 7)
#define W_GOAL(w) ((w) >> 4)
typedef struct { uint8_t kind[COLS][LANES], edge[COLS][LANES], what[COLS][LANES]; uint8_t boss; } Chart;
void chart_make(uint32_t seed, int act, Chart *c);
void stop_setup(const Chart *c, int act, int col, int lane, Setup *b);      /* giant, tier, goal, elite and boss of a stop where there is a battle */
#endif
