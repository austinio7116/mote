/* Hanabi (working title): the rules of a firework duel, with no drawing and no engine, so the game and the test players share them. */
#ifndef HANABI_RULES_H
#define HANABI_RULES_H
#include <stdint.h>
#define BEATS 8
#define RACK 3
#define HANDMAX 8
#define POWDER 4                     /* powder and cards a round */
#define DRAW 6
#define RACKTOP 90                   /* the most a shell can gain on the rack */
#define DECKMAX 60
#define UPG 128                      /* in a deck, a card number with this bit is polished */
enum { RED, GOLD, BLUE, PLAIN };                                  /* PLAIN never matches */
enum { S_BASIC, S_CHAIN, S_WILLOW, S_SMOKE, S_FINALE, S_MIRROR, S_COLOUR, NSTYLE };
enum { COMMON, UNCOMMON, RARE };
enum { K_SHELL, K_LASTING };                                      /* a lasting card is set once and holds for the whole duel */
/* what is special about a shell */
enum { X_NONE, X_RUN, X_NIGHT, X_SLEEP, X_ECHO, X_THIEF, X_GLASS, X_TAIL, X_VENT, X_HEAL, X_DRAW, X_LAST, X_VEIL, X_KNOT, X_PIERCE, X_END, X_TWIN, X_WALL, X_LEECH,
       X_RELAY, X_WHEEL, X_FILL, X_NEST, X_STRETCH, X_FOGLAMP, X_FALL, X_FOXFIRE, X_COUNT, X_GRAND, X_THRIFT, X_PARRY, X_MOCK, X_RETURN, X_ANSWER, X_SAME, X_RAINBOW, X_POWDER, X_PHOENIX,
       X_KALEI, X_SUNS, X_FIRED, X_SHOOT, X_HEART, X_SATURN, X_EGGS, X_FALLS, X_SNAKE, X_TWICE, X_SPLIT, X_OPPOSE, X_GLITTER };
/* lasting effects */
enum { P_CORD, P_RAIN, P_FAN, P_STOKE, P_FOX, P_STORE, P_LAMPS, P_MOUNT, P_WIND, P_WATER, P_HANDS, P_NOTE, P_DANCE, P_FUSE, P_AFTER, P_SOOT, P_OWL, P_HOARD, P_HALL, P_PAINT, P_DYE, P_STORM };      /* a lasting card's n */
enum { L_CORD = 1 << P_CORD, L_RAIN = 1 << P_RAIN, L_FAN = 1 << P_FAN, L_STOKE = 1 << P_STOKE, L_FOX = 1 << P_FOX, L_STORE = 1 << P_STORE, L_LAMPS = 1 << P_LAMPS, L_MOUNT = 1 << P_MOUNT, L_WIND = 1 << P_WIND, L_WATER = 1 << P_WATER, L_HANDS = 1 << P_HANDS, L_NOTE = 1 << P_NOTE,
       L_DANCE = 1 << P_DANCE, L_FUSE = 1 << P_FUSE, L_AFTER = 1 << P_AFTER, L_SOOT = 1 << P_SOOT, L_OWL = 1 << P_OWL, L_HOARD = 1 << P_HOARD, L_HALL = 1 << P_HALL, L_PAINT = 1 << P_PAINT, L_DYE = 1 << P_DYE, L_STORM = 1 << P_STORM };
#define LBIT(c) (1u << (c)->n)
/* charms: kept for the whole journey */
enum { M_CRANE, M_FUNNEL, M_WHISTLE, M_THREAD, M_TEA, M_UMBRELLA, M_SHELF, M_CHIME, M_REDINK, M_GOLDINK, M_BLUEINK, M_CAT, M_POT, M_STARMAP, M_MATCHBOX, M_DRUM, NCHARM };
#define CH(set, m) (((set) >> (m)) & 1u)
typedef struct { const char *name; uint8_t style, kind, cost, col, bright, hang, smoke, x, n; } Card;
enum { C_PEONY, C_COMET, C_CROWN, C_MEND, C_MATCH, C_CRACKER, C_RUNNER, C_CORD, C_LASTPOP, C_WILLOW, C_WEEP, C_RAIN, C_BROCADE, C_EGGS, C_NIGHT, C_FAN, C_VEIL,
       C_SLEEPER, C_GREAT, C_STOKE, C_BANK, C_ECHO, C_THIEF, C_GLASS, C_FOX,
       C_WALL, C_KNOT, C_WISTERIA, C_LIGHT, C_GUN, C_ENDING, C_TWIN, C_MOONF, C_STORE, C_LAMPS, C_MOUNT, C_WIND, C_WATER, C_HANDS, C_NOTE,
       C_SPARKLER, C_RELAY, C_WHEEL, C_DANCE, C_FUSE, C_STRING, C_DANDY, C_HONEY, C_FLIES, C_BREATH, C_CASCADE, C_AFTER,
       C_FOGLAMP, C_FOXFIRE, C_SOOT, C_FALL, C_OWL, C_MUM, C_THRIFT, C_COUNT, C_GRAND, C_KING, C_HOARD,
       C_STROBE, C_GLITTER, C_MOCK, C_HALL, C_RETURN, C_OPERA, C_TIDE, C_PARADE, C_RAINBOW, C_PAINT, C_DYE,
       C_SCREEN, C_BOAT, C_CROWD, C_STORM, C_PHOENIX, C_SPARROW,
       C_CROSS, C_KALEI, C_PALM, C_SATURN, C_BUTTER, C_FALLS, C_HEART, C_SHOOT, C_SUNS, C_SNAKES, NCARD };
extern const Card CARDS[NCARD]; extern const uint8_t RARITY[NCARD];
typedef struct { int8_t bright; uint8_t col, smoke; } Foe;        /* one beat of the rival's show */
typedef struct { int8_t card; int8_t bonus; int8_t rack; } Shell;              /* card -1: nothing here */
typedef struct { Foe foe[BEATS]; Shell sky[BEATS]; unsigned lasting, charms; int foe_hp, grow, kind, round, spare; uint8_t over[BEATS], haze[BEATS], paint[3], link, wait, fired; } Show;      /* grow: what RISING SHOW has added; kind: whose show it is. What the last round left behind: light still hanging, smoke, what each colour has gained, the length of the chain */
typedef struct { int dealt, lost, heal, draw, stolen, powder, killbeat; uint8_t mine[BEATS], smoke[BEATS], hit[BEATS], take[BEATS]; int8_t copy; uint8_t over[BEATS], haze[BEATS], paint[3], link, fired;
    uint8_t gain[BEATS], from[BEATS], until[BEATS]; } Result;      /* only for the eye: how much a shell has gained from what went before, from which beats (a bit each), and the last beat it hangs */
void show_run(const Show *s, Result *r);                          /* exactly what will happen: used for the preview and for the real thing */
void show_next(Show *s, const Result *r);                         /* carry over what this round leaves behind */
int rack_gain(int card, int light, unsigned lasting);             /* what a round on the rack adds to a shell now this bright */
int rack_guard(int card);                                        /* how much a shell on the rack takes off every rival shell (Show.wait is the sum) */
/* who flies over the town: eight small ones and three elites on each level, and eight great spirits, one of which waits at the end of a level */
#define LEVELS 3
#define NSMALL 8                     /* a level */
#define NELITE 3
#define ELITE0 (LEVELS * NSMALL)
#define BOSS0 (ELITE0 + LEVELS * NELITE)
#define NBOSS 8
#define NFOE (BOSS0 + NBOSS)
enum { W_ANY, W_EARLY, W_LATE, W_OTHER, W_AIM };                  /* on which beats it lights: anywhere, the first four, the last four, every other, where you lit last */
typedef struct { const char *name, *hint; uint8_t hp, n, power, smoke;      /* n shells a round, power in per cent */
    uint8_t when, armor, cap, dodge, regen, shield, grow, thorn, dim, brief, fewer, slow, rage, swarm, copy, soak, big, feed, purse, fog; } FoeKind;
extern const FoeKind FOES[NFOE];
int up_value(int card);                                          /* what polishing adds to a shell's light */
int up_cost(int code);                                           /* what a card costs, polished or not */
void foe_plan(int kind, int depth, int round, const Result *last, uint32_t *rng, int hp, int full, Foe out[BEATS]);
int foe_after(int kind, int hp, int full, const Result *r);      /* its health once a show is over */
int foe_hp(int kind, int depth);
extern int g_tune[4];
uint32_t rnd(uint32_t *s);
/* a level of the river: ROWS stops of up to LANES branches; edge bits 0..2 lead to the lane one left, the same, one right */
#define ROWS 11
#define LANES 4
enum { N_NONE, N_DUEL, N_ELITE, N_SHOP, N_EVENT, N_REST, N_CHEST, N_BOSS, NNODE };
typedef struct { uint8_t kind[ROWS][LANES], edge[ROWS][LANES], foe[ROWS][LANES]; } River;
void river_make(uint32_t seed, int level, River *r);
int boss_of(uint32_t seed, int level);                            /* never the same one twice on a journey */
int card_roll(uint32_t *g, int depth, int rare, int style);      /* a card to offer: rare 1 is always a rare one; style 0 is any */
int offer_make(uint32_t *g, int depth, int rare, const int *deck, int nd, int *out, int n);      /* n different cards; the first leans to what the deck already does. rare: 0 by chance, 1 all rare, -1 a market: a common, an uncommon, one by chance, a rare */
int depth_of(int level, int row);                                /* 0..17: how hard a stop is */
#endif
