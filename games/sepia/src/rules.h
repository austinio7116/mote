/*
 * Sepia — the rules, and nothing else: no drawing, no engine. The game and the level checker in design/ are
 * built from this same file, so a level the checker can finish is a level the game can finish.
 */
#ifndef RULES_H
#define RULES_H
#include <stdint.h>
#include <string.h>
#define GW 9
#define GH 8
#define NC (GW * GH)
enum { T_SAND, T_WEED, T_CORAL, T_SLATE, T_WALL, T_TRENCH, T_DEN,     /* the first four can be worn */
       T_PALE,                      /* a patch of it takes the colour of the first coat to touch it, and keeps it */
       T_CUR,                       /* and the three after it: a current going up, right, down, left. Nothing to wear there */
       T_BUD = 12, T_BLOOM };       /* the breathing garden: weed that opens into coral and closes again; the second starts open */
#define SKIN_NONE 15
enum { C_EEL, C_PIKE, C_PARROT, C_TURNER, C_MIMIC };        /* stares; patrols and stares; grazes coral, harmless; turns a quarter each turn; swims whichever way you do */
enum { B_STONE, B_RISE, B_FALL };                  /* a boulder; a mirror shell leaning like / ; one leaning like \ */
enum { D_UP, D_RIGHT, D_DOWN, D_LEFT };
enum { A_UP, A_RIGHT, A_DOWN, A_LEFT, A_SKIN, A_FLASH, A_N };          /* A_SKIN on a matching tile is simply waiting */
#define MAXC 6
#define MAXB 4
#define MAXI 3
#define MAXP 6                      /* patches of pale sand */
#define NOWHERE 0xFF
#define INK_NEW 6                   /* an ink sac: 0 whole, then counts down; a cloud while it is over 1 */
#define BREATH 3                    /* turns between one breath of the garden and the next */
typedef struct { uint8_t ter[NC]; uint8_t start, skin, pearl, nc, nb, noflash;      /* noflash: before it has been learnt */ uint8_t kind[MAXC], cpos[MAXC], cdir[MAXC], bpos[MAXB], bkind[MAXB]; uint8_t ni, np, garden, ipos[MAXI], patch[NC]; } Level;      /* patch: which piece of pale sand a cell is part of */
typedef struct { uint8_t pos, skin, pearl, clock; uint8_t cpos[MAXC], cdir[MAXC]; uint8_t b[MAXB]; uint8_t eaten[NC / 8]; uint8_t ink[MAXI], dye[MAXP], pad[10]; } State;    /* b: | 0x80 once it has filled a trench */
enum { R_NO, R_OK, R_WIN, R_SEEN };
/* what happened in a step, for the drawing, the sounds and the checker */
enum { E_PUSH = 1, E_FILL = 2, E_PEARL = 4, E_EAT = 8, E_TURNED = 16, E_BLOCKED = 32, E_SKIN = 64, E_FLASH = 128, E_DYE = 256, E_INK = 512, E_DRIFT = 1024, E_BREATH = 2048, E_MIMIC = 4096, E_CARRY = 8192 };
typedef struct { uint16_t ev; uint8_t seer, mid; } Did;      /* mid: where you were before a current took you */
extern unsigned g_without;          /* checker only: rules switched off, to prove a level needs them */
enum { WO_FLASH = 1, WO_BODY = 2, WO_PUSH = 4, WO_FILL = 8, WO_EAT = 16, WO_WAIT = 32, WO_FLASHFISH = 64, WO_FISHSHADE = 128, WO_STONESHADE = 256, WO_FLASHEEL = 512, WO_STONESTOP = 1024,
       WO_PALE = 1 << 11, WO_INK = 1 << 12, WO_DRIFT = 1 << 13, WO_CARRY = 1 << 14, WO_BREATH = 1 << 15, WO_MIRROR = 1 << 16, WO_MIMIC = 1 << 17, WO_MIMICSHADE = 1 << 18, WO_FLASHBEND = 1 << 19 };
int  rules_parse(Level *l, const char *map, int skin);      /* rows of ground, two spaces, things; no gaps between rows */
void rules_patches(Level *l);       /* works out the pieces of pale sand */
void rules_start(const Level *l, State *s);
int  rules_ter(const Level *l, const State *s, int c);         /* the ground as it is now */
int  rules_next(int c, int d);                                 /* the next cell that way, or -1 */
int  rules_creature(const Level *l, const State *s, int c);    /* who is there, or -1 */
int  rules_stone(const Level *l, const State *s, int c);
int  rules_inked(const Level *l, const State *s, int c);
int  rules_opaque(const Level *l, const State *s, int c);      /* does a look stop here */
int  rules_look(const Level *l, const State *s, int c, int *d);/* one cell on along a look, bending at a mirror; -1 at the edge */
int  rules_seer(const Level *l, const State *s, int c);        /* who is looking at this cell, or -1 */
int  rules_step(const Level *l, State *s, int a, Did *did);
void rules_fish(const Level *l, State *s, unsigned held, int body, Did *did);  /* the creatures' half of a turn */
int  rules_sea(const Level *l, State *s, Did *did);            /* then the water's: currents, ink, the garden */
#endif
