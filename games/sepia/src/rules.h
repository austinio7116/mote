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
enum { T_SAND, T_WEED, T_CORAL, T_SLATE, T_WALL, T_TRENCH, T_DEN };    /* the first four can be worn */
#define SKIN_NONE 7
enum { C_EEL, C_PIKE, C_PARROT, C_TURNER };        /* stares; patrols and stares; grazes coral, harmless; turns a quarter each turn */
enum { D_UP, D_RIGHT, D_DOWN, D_LEFT };
enum { A_UP, A_RIGHT, A_DOWN, A_LEFT, A_SKIN, A_FLASH, A_N };          /* A_SKIN on a matching tile is simply waiting */
#define MAXC 6
#define MAXB 4
#define NOWHERE 0xFF
typedef struct { uint8_t ter[NC]; uint8_t start, skin, pearl, nc, nb, noflash;      /* noflash: before it has been learnt */ uint8_t kind[MAXC], cpos[MAXC], cdir[MAXC], bpos[MAXB]; } Level;
typedef struct { uint8_t pos, skin, pearl, pad; uint8_t cpos[MAXC], cdir[MAXC]; uint8_t b[MAXB]; uint8_t eaten[NC / 8]; } State;    /* b: | 0x80 once it has filled a trench */
enum { R_NO, R_OK, R_WIN, R_SEEN };
/* what happened in a step, for the drawing, the sounds and the checker */
enum { E_PUSH = 1, E_FILL = 2, E_PEARL = 4, E_EAT = 8, E_TURNED = 16, E_BLOCKED = 32, E_SKIN = 64, E_FLASH = 128 };
typedef struct { uint16_t ev; uint8_t seer; } Did;
extern unsigned g_without;          /* checker only: rules switched off, to prove a level needs them */
enum { WO_FLASH = 1, WO_BODY = 2, WO_PUSH = 4, WO_FILL = 8, WO_EAT = 16, WO_WAIT = 32, WO_FLASHFISH = 64, WO_FISHSHADE = 128, WO_STONESHADE = 256, WO_FLASHEEL = 512, WO_STONESTOP = 1024 };
void rules_start(const Level *l, State *s);
int  rules_ter(const Level *l, const State *s, int c);         /* the ground as it is now */
int  rules_next(int c, int d);                                 /* the next cell that way, or -1 */
int  rules_creature(const Level *l, const State *s, int c);    /* who is there, or -1 */
int  rules_stone(const Level *l, const State *s, int c);
int  rules_seer(const Level *l, const State *s, int c);        /* who is looking at this cell, or -1 */
int  rules_step(const Level *l, State *s, int a, Did *did);
void rules_fish(const Level *l, State *s, unsigned held, int body, Did *did);  /* the creatures' half of a turn */
#endif
