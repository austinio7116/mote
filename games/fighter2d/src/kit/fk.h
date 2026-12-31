/* The fighting kit: everything a 2D fighting game needs besides its characters.
 *
 * How to use it (see example/ for the smallest game):
 *   1. write a text file for each fighter and draw its pictures as PNG files,
 *   2. run  python3 src/kit/fkmake.py fighters src/gen   which turns them into C tables,
 *   3. #include "kit/fk.h" and "gen/all.h" in your game, call fk_begin() once and fk_step() 60 times a second.
 *
 * Units: a position or speed is a whole number, 256 = one pixel. x grows to the right, y grows DOWN and is 0 on the floor.
 * The kit never uses fractions of the machine (float), so two consoles always work out the same fight. */
#ifndef FK_H
#define FK_H
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stddef.h>
#define FK_ONE 256

/* what a player presses, one byte. The d-pad gives one direction at a time. */
enum { FK_LEFT = 1, FK_RIGHT = 2, FK_UP = 4, FK_DOWN = 8, FK_A = 16, FK_B = 32, FK_LB = 64, FK_RB = 128, FK_BUTTONS = 0xF0 };
/* directions as a move sees them */
enum { FK_ANYWAY, FK_TOWARD, FK_AWAY, FK_DOWNWARD, FK_UPWARD };

/* ---- what the text files become ---- */
/* a figure drawn live (fk_live.inc). Places move with the pose, the dots of the parts hang on places */
#define FK_LIVE_VALUES 72
#define FK_ARCS 6
typedef struct { uint8_t in, at, turn, size, from, to; int8_t share, x, y; uint8_t sx, sy; } FkPlace;      /* in another place (1 + number) at x, y in eighths, or at a point; 255: none */
typedef struct { uint8_t place; int8_t x, y, sway; } FkDot;      /* quarters of a pixel in a place (1 + number); place 0: x is a point of the pose */
typedef struct { uint8_t kind, colour, group, when, bulge, flat, seam, face; int8_t cx, cy, bias; uint8_t n, grow0, grow1; uint16_t corner, at, wide; } FkPart;      /* kind: 0 shape, 1 tube, 2 limb, 3 blade (corner: how far it bends in hundredths, and from where on it is painted). A tube with corner is a chain (length of a link in quarters, how thin between two in hundredths) */
typedef struct { uint8_t colour, r0, r1; int16_t from, to; uint8_t jag; } FkArc;      /* jag: per cent of its width that every third point stands out: torn light */
typedef struct { uint8_t w, h; const uint8_t *ink; } FkFaceArt;
typedef struct { uint8_t npoint, nnumber, nplace, npart, narc, nface, ink, facein, smear, smearat;      /* four numbers from here: how much, turn, size, flatness; and the point it goes round */
    int8_t facex, facey, shiftx, shifty; uint32_t angles; const FkPlace *place; const FkPart *part; const FkDot *dot; const uint8_t *width; const FkArc *arc; const FkFaceArt *face; const int8_t *pose; const uint8_t *tie; } FkFigure;      /* tie: the point (1 + number) that each point goes with between two poses; + 128: it turns round it and keeps its distance */
typedef struct { int8_t x, y; uint8_t w, h; } FkBox;      /* from the feet, facing right; y is negative above the floor */
typedef struct { uint32_t at; uint8_t w, h; int8_t ox, oy; uint8_t nhurt; FkBox hurt[3]; } FkPic;      /* a drawing: where it is packed, its size, its corner */
typedef struct { uint16_t pic; uint8_t time; } FkCel;      /* a drawing and how many steps it stays */
typedef struct { const FkCel *cel; uint8_t n, loop; } FkAnim;
enum { FK_FLINCH, FK_STAGGER, FK_CRUMPLE, FK_LAUNCH, FK_KNOCK, FK_PIN };      /* what a hit does: KNOCK is a launch after which nobody can be picked up again; PIN draws the other to a place in front of the attacker and keeps him there until the next hit */
enum { FK_WALL = 1, FK_FLOOR = 2, FK_FLOAT = 4 };      /* bounces once; FLOAT: pinned, hangs in the air for a while */
typedef struct { uint8_t what, stun, bounce; int16_t vx, vy; } FkReact;
enum { FK_ON_STAND, FK_ON_CROUCH, FK_ON_AIR, FK_ON_COUNTER, FK_REACTS };
enum { FK_G_STAND = 1, FK_G_CROUCH = 2, FK_G_AIR = 4 };      /* how a hit can be guarded; 0: not at all */
typedef struct { uint8_t from, to; FkBox box; uint16_t damage; uint8_t guard, strength, stop, gstun, hold; int16_t gpush; uint8_t every; FkReact on[FK_REACTS]; } FkHit;      /* hold: a throw that keeps the other this many steps. every: hits again after so many steps */
enum { FK_E_SPEED, FK_E_SHOT, FK_E_SOUND, FK_E_EFFECT, FK_E_FREEZE };
typedef struct { uint8_t step, what, n; int16_t a, b; } FkCue;      /* something that happens at a step of a move */
enum { FK_LIGHT = 1, FK_HEAVY = 2, FK_SPECIAL = 4, FK_SUPER = 8, FK_JUMP = 16, FK_DASHES = 32 };
enum { FK_S_GROUND, FK_S_AIR };
typedef struct {
    const char *name, *keys;      /* what the player sees */
    uint8_t stance, dir, buttons, motion[3], after[3];      /* how it is called; after: 1 + number of the move it follows */
    uint8_t kind, cost, land, priority, startup, active, total;
    uint8_t safe[2], armour[2], hover[2];      /* first and last step, 0 0 = never */
    uint8_t hatch[3];     /* first and last step in which a blow does not hurt but is caught, and the step where the answer begins */
    uint8_t miss[2];      /* if nothing has been hit by the first step, the move goes on at the second */
    uint8_t cancel[3];      /* into what: when it missed, hit, was guarded */
    uint8_t ncel, nhit, ncue; const FkCel *cel; const FkHit *hit; const FkCue *cue;
} FkMove;
typedef struct { const FkCel *cel; uint8_t ncel, life, hits, turn, tied; int16_t vx, vy, gravity, x, y; FkHit hit; } FkShotKind;      /* turn: at this step it turns round and flies back. tied: it hangs on its sender: it is gone when he does something else, and once it has struck it comes home */
enum { FK_A_IDLE, FK_A_WALK, FK_A_BACK, FK_A_CROUCH, FK_A_JUMP, FK_A_RISE, FK_A_FALL, FK_A_LAND, FK_A_DASH, FK_A_BACKDASH, FK_A_AIRDASH, FK_A_AIRBACK, FK_A_GUARD, FK_A_GUARDLOW, FK_A_GUARDAIR,
       FK_A_HURT, FK_A_HURTLOW, FK_A_STAGGER, FK_A_CRUMPLE, FK_A_FLY, FK_A_TUMBLE, FK_A_DOWN, FK_A_GETUP, FK_A_HELD, FK_A_INTRO, FK_A_WIN, FK_A_LOSE, FK_A_GLIDE, FK_A_SUPER, FK_ANIMS };
struct FkFight; struct FkFighter;
typedef struct {
    const char *name; uint16_t health; int16_t walk, back, jump, jumpx, dash, airdash, glide; uint8_t weight, width, tall, low;      /* the body others push against */
    uint8_t nmove, nshot; const FkMove *move; const FkShotKind *shot; FkAnim anim[FK_ANIMS];
    uint16_t npic; const FkPic *pic; const uint8_t *bits; const uint8_t *odds; const uint16_t *colour[2]; uint8_t ncolour;
    const FkFigure *figure;      /* drawn live; 0: PNG drawings */
    void (*on_step)(struct FkFight *, int who); void (*on_hit)(struct FkFight *, int who, int move, bool guarded);      /* C for what the text cannot say; may be 0 */
} FkChar;
/* how the whole game feels: fighters/rules.txt */
typedef struct {
    int16_t gravity, steer, half, apart; uint8_t air_jumps, air_dashes, air_guard, guard_button, chains, buffer, dash_time, seconds, rounds, floor_damage, combo_weight, combo_blows, combo_lifts, shots, past, smallest;
} FkRules;

/* ---- the fight: all of it, without pointers. Copy it to keep it, compare it to test it. ---- */
enum { FK_STAND, FK_WALK, FK_BACK, FK_CROUCH, FK_JUMPING, FK_AIR, FK_LANDING, FK_DASH, FK_BACKDASH, FK_AIRDASH, FK_ATTACK, FK_GUARD, FK_GUARDLOW, FK_GUARDAIR,
       FK_HURT, FK_HURTLOW, FK_STAGGERED, FK_CRUMPLING, FK_FLYING, FK_LYING, FK_RISING, FK_HELD, FK_WON, FK_LOST };
enum { FK_MISSED, FK_HAS_HIT, FK_WAS_GUARDED };
typedef struct FkFighter {
    int32_t x, y; int16_t vx, vy, hp, meter, red;      /* red: health before the present combo */
    uint8_t who, state, t, stun, stop, move, contact, done;      /* t: steps in this state. done: which hits of the move have landed */
    int8_t face, dashdir; uint8_t jumps, dashes, combo, blows, lifts, scale, bounced, hard, safe, wasin, side, sideage, jdir;
    uint8_t press[4], trail[4], trailage[4];      /* the memory of the buttons: steps since each was pressed, the last directions and their age */
    uint32_t used[2];      /* moves that have already hit in this combo, twice */
    uint8_t wins, spare; int16_t dealt; int16_t var[4];      /* var: free for the character's own C code */
} FkFighter;
typedef struct { int32_t x, y; int16_t vx, vy; uint8_t on, owner, kind, t, left, stop; int8_t face; uint8_t spare; } FkShot;      /* spare: no byte of the state is left to chance, so that it can be compared */
#define FK_SHOTS 6
enum { FK_INTRO, FK_FIGHT, FK_KO, FK_OVER };
enum { FK_EV_HIT, FK_EV_GUARD, FK_EV_SOUND, FK_EV_EFFECT, FK_EV_LAND, FK_EV_DOWN, FK_EV_WALL, FK_EV_FREEZE, FK_EV_KO, FK_EV_DASH, FK_EV_JUMP, FK_EV_SHOTS, FK_EV_ESCAPE, FK_EV_ROUND, FK_EV_CATCH };
typedef struct { uint8_t what, who, n, power; int16_t x, y; } FkEvent;      /* for pictures and sound only */
#define FK_EVENTS 16
typedef struct FkFight {
    FkFighter f[2]; FkShot shot[FK_SHOTS]; uint32_t rng; uint16_t t, clock; uint8_t phase, round, freeze, freezer, winner, train;
    uint8_t nev; FkEvent ev[FK_EVENTS];      /* from here on: news of this step, not part of the state */
} FkFight;
#define FK_STATE_BYTES offsetof(FkFight, nev)
extern const FkChar *const fk_cast[]; extern const FkRules fk_rules;
static inline const FkChar *fk_char(const FkFighter *f) { return fk_cast[f->who]; }
static inline int fk_abs(int v) { return v < 0 ? -v : v; }
static inline int fk_clamp(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
#endif
