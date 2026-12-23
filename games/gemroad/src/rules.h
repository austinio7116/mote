/* The Gem Road: the whole board game, with no drawing in it. */
#ifndef RULES_H
#define RULES_H
#include <stdint.h>
#define BW 8
#define BH 7
#define BN (BW * BH)
enum { AMBER, GARNET, PERIDOT, TURQUOISE, LAPIS, SAPPHIRE, MOONSTONE, RUBY, JADE, PEARL, OPAL, ROSE, MALACHITE, TIGER, DIAMOND, AQUA, TOPAZ, AMETHYST, EMERALD, FIREOPAL, LABRADOR, STARSAPH, AGATE, TOURMALINE, NSTONE };
#define NSTOP 21
#define NLEVEL (NSTOP * 10)
#define P_PLUS 31                       /* what a set stone does before you have been to its home */
enum { K_NONE, K_OPAL = 7, K_BOULDER = 8 };      /* 1..6: one of the level's stones */
enum { B_NONE, B_ROCK, B_GEODE, B_CLAM, B_SAND, B_GREAT };
enum { G_NONE, G_STONE, G_CLAY, G_ROCK, G_BOULDER, G_SAND, G_GREAT, G_PEARL, G_OPAL };
typedef struct { uint8_t kind, pw, lock, clay, blk, hp, bury, age, hole; } Cell;
typedef struct { uint8_t type, kind; int16_t need, got; } Goal;
/* what one wave did, for the drawing: when each cell burst, and what went off */
enum { FX_POWER, FX_SETON, FX_ROCK, FX_LOCK, FX_CLAM, FX_GREAT, FX_GEODE, FX_SAND, FX_LINK, FX_MOVE, FX_REVEAL, FX_PAINT, FX_CHARGE };
typedef struct { uint8_t type, at, to, id, lvl, t; } Fx;
#define NFX 96
typedef struct {
    Cell c[BN]; uint8_t set[6], pow[6], ncol; Goal goal[3]; int16_t moves; int32_t score; uint32_t rng;
    uint8_t ghp, boul, sandhit, spread, stop, combo, waves, fireall, over;
    int8_t sa, sb;                      /* the last swap */
    uint8_t burst[BN], was[BN], waspw[BN], mark[BN]; uint8_t len;      /* burst: 1 + the moment it went; was: the stone that was there */
    Fx fx[NFX]; uint8_t nfx;
    int8_t dx[BN], dy[BN];              /* fall: where the stone in this cell came from */
    struct { uint8_t at, id, lvl, t, kind; } q[64]; uint8_t qh, qn;
} Game;
typedef struct { uint8_t ncol, moves, ghp, spread; uint8_t goal[3][3]; uint32_t s2, s3; const char *map; } Level;
extern const uint8_t SETS[NSTOP][6];
void rules_start(Game *g, const Level *l, int stop, uint32_t seed);
int rules_can(const Game *g, int a, int b);          /* would this swap do something? */
void rules_swap(Game *g, int a, int b);              /* make it; follow with rules_wave until it gives 0 */
int rules_wave(Game *g);                             /* one burst: 0 if there is nothing to burst */
int rules_fall(Game *g);                             /* everything moves one step: 0 when settled */
void rules_turn(Game *g);                            /* the end of a turn: sand creeps, pearls grow */
int rules_won(const Game *g);
int rules_hint(const Game *g, int *a, int *b);
void rules_shuffle(Game *g);
int rules_finale(Game *g);                           /* spend what moves are left: the number of stones set */
int rules_smash(Game *g, int at);                    /* the hammer */
int rules_power(const Game *g, int kind);
#endif
