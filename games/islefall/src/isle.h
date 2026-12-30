/*
 * Islefall — drop onto an island, loot, build, and be the last one standing. Offline, against bots.
 *   game.c   the module: menus, the match, the camera, the controls
 *   land.c   the island: ground, sea, sky, trees, places
 *   build.c  the 4 m building grid: houses and what players put up
 *   actor.c  people: moving, drawing, health
 *   fight.c  weapons, loot, shots, effects
 *   bot.c    the other players
 *   hud.c    everything on the glass
 */
#ifndef ISLE_H
#define ISLE_H
#include <math.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#ifdef MOTE_HOST
#include <stdio.h>
#endif
#include "mote_api.h"
#include "mote_build.h"
/* 4 KB of stack a core on the Thumby Color, unguarded: big functions stay out of line */
#define NOINL __attribute__((noinline))
#define PI 3.14159265f
#define RGB MOTE_RGB565
extern const MoteApi *g_api;
extern int g_ntri; extern float g_dt, g_time;
/* ------------------------------------------------------------ small maths */
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float wrap_pi(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
static inline float approach(float v, float to, float step) { return v < to ? (v + step > to ? to : v + step) : (v - step < to ? to : v - step); }
static inline uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
uint32_t rnd(void);                    /* the game's random stream */
static inline float frnd(void) { return (rnd() & 0xFFFF) / 65535.0f; }
static inline float srnd(void) { return frnd() * 2 - 1; }
static inline uint16_t mix565(uint16_t a, uint16_t b, int t) {      /* t 0..32 */
    int r = ((a >> 11) * (32 - t) + (b >> 11) * t) >> 5, g = (((a >> 5) & 63) * (32 - t) + ((b >> 5) & 63) * t) >> 5, bl = ((a & 31) * (32 - t) + (b & 31) * t) >> 5;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
static inline uint16_t scale565(uint16_t c, int k) {                /* k 0..32 */
    return (uint16_t)((((c >> 11) * k) >> 5) << 11 | ((((c >> 5) & 63) * k) >> 5) << 5 | (((c & 31) * k) >> 5));
}
/* a frame turned about the vertical: rows right / up / forward */
static inline Mat3 yaw_frame(float yaw) {
    float s = sinf(yaw), c = cosf(yaw); Mat3 m;
    m.r[0] = v3(c, 0, -s); m.r[1] = v3(0, 1, 0); m.r[2] = v3(s, 0, c); return m;
}
/* tipped about its right axis: positive looks up (forward rises) */
static inline Mat3 pitch_frame(Mat3 m, float a) {
    float s = sinf(a), c = cosf(a); Mat3 o;
    o.r[0] = m.r[0];
    o.r[1] = v3_sub(v3_scale(m.r[1], c), v3_scale(m.r[2], s));
    o.r[2] = v3_add(v3_scale(m.r[2], c), v3_scale(m.r[1], s)); return o;
}
static inline Mat3 roll_frame(Mat3 m, float a) {
    float s = sinf(a), c = cosf(a); Mat3 o;
    o.r[2] = m.r[2];
    o.r[0] = v3_add(v3_scale(m.r[0], c), v3_scale(m.r[1], s));
    o.r[1] = v3_sub(v3_scale(m.r[1], c), v3_scale(m.r[0], s)); return o;
}
static inline Vec3 at(Vec3 o, const Mat3 *m, Vec3 l) {
    return v3_add(o, v3_add(v3_scale(m->r[0], l.x), v3_add(v3_scale(m->r[1], l.y), v3_scale(m->r[2], l.z))));
}


static inline void add_tri(Vec3 a, Vec3 b, Vec3 c, uint16_t col) { g_ntri += g_api->scene_add_tri(a, b, c, col, 0); }
static inline void add_quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, uint16_t col) { add_tri(a, b, c, col); add_tri(a, c, d, col); }
static inline float dist2d(Vec3 a, Vec3 b) { float x = a.x - b.x, z = a.z - b.z; return sqrtf(x * x + z * z); }

/* ------------------------------------------------------------ the view */
typedef struct { Vec3 pos; Mat3 b; float tanh; uint16_t fog; float fog0, fog1; Vec3 sun; } View;
extern View V;
int  view_project(Vec3 w, int *sx, int *sy);
uint16_t view_fog(uint16_t c, float dist);
int  in_view(Vec3 p, float r);
uint16_t lit(uint16_t c, Vec3 n, float dist);

/* ------------------------------------------------------------ the island */
#define WORLD 320.0f                     /* it lies within +-320 m */
#define NPLACE 9
typedef struct { const char *name; int16_t x, z; uint8_t r, kind; } Place;
typedef struct { const char *name; Place p[NPLACE]; uint8_t nroad, road[12][2]; } Land;
extern const Land LAND[3]; extern int g_land;      /* three islands: 0 autumn, 1 dusk, 2 white rock */
#define PLACE (LAND[g_land].p)
void land_go(int k);                                /* lay out another island (does nothing if it is this one already) */
extern float g_place_y[NPLACE];
void  land_init(void);
void  land_level(float x0, float z0, float x1, float z1, float y);
void  land_match(void);                  /* every tree back for a new match */
void  land_view(void);
void  land_draw(void);
float land_h(float x, float z); float land_light(float x, float z);
uint16_t land_mapcol(float x, float z);  /* the colour for a map */
float land_ray(Vec3 o, Vec3 d, float maxd);
int   deco_near(Vec3 p, float r, Vec3 *at, int *cell, int *kind);   /* a tree or rock within reach */
int   deco_hit(int cell, int kind);      /* chopped: returns the materials got */
void  deco_push(Vec3 *p, float r);
void  deco_clear(float x, float z, float r); void deco_room(float x0, float z0, float x1, float z1);
int   deco_blocks(Vec3 o, Vec3 d, float maxd);

/* ------------------------------------------------------------ the building grid */
#define CELL 4.0f
#define STOREY 3.2f
enum { P_FLOOR, P_WX, P_WZ, P_RAMP };    /* a wall on the cell's low-x edge, its low-z edge; ramps climb towards var: 0 +z 1 +x 2 -z 3 -x */
enum { W_SOLID, W_DOOR, W_WINDOW, W_BROKEN };        /* a window, its glass whole or gone */
typedef struct { uint8_t cx, cz, y, kind, var, look, hp, house; uint16_t next; } Piece;   /* y in 0.4 m steps up from -4 m */
#define MAXPIECE 2100
extern Piece g_pc[MAXPIECE]; extern int g_npc;
#define NHOUSE 64
typedef struct { float x, z, w, d, y, h; uint16_t wall, roof; uint8_t floors, set; } House;
extern House g_house[NHOUSE]; extern int g_nhouse;
void  build_sites(void); void  build_match(void); int build_inside(float x, float z);
int   build_add(int kind, int cx, int cz, int y, int var, int look, int hp, int house);
int   build_can(int kind, int cx, int cz, int y);
void  build_draw(void);
void  build_ghost(int kind, int cx, int cz, int y, int var, int ok);
float build_support(Vec3 p, float feet);  /* the highest thing to stand on not above the feet; -100 none */
float build_ceiling(Vec3 p, float feet); int build_under(Vec3 p, float feet);
void  build_push(Vec3 *p, float feet, float r);
float build_ray(Vec3 o, Vec3 d, float maxd, int *piece);
void  build_damage(int i, float dmg);
int   build_vault(Vec3 p, Vec3 dir, float feet, Vec3 *to, float *over, int *piece);   /* a window (1) or a ledge (2) to climb, just ahead */
void  build_glass(Vec3 o, Vec3 d, float len);   /* break the panes a shot goes through */
void  build_smash(int piece);
void  build_update(float dt);                  /* what has lost its footing comes down */
void  build_debris(void);
static inline int cellof(float v) { return (int)floorf((v + WORLD) / CELL); }
static inline float cellpos(int c) { return c * CELL - WORLD; }
static inline float ypos(int y) { return y * 0.4f - 4.0f; }
static inline int yof(float h) { return (int)lroundf((h + 4.0f) / 0.4f); }
int   build_snap(int cx, int cz, float feet);   /* the level a new piece takes here */
float world_ray(Vec3 o, Vec3 d, float maxd, int *piece);

/* ------------------------------------------------------------ things to carry */
enum { IT_NONE, IT_PISTOL, IT_SMG, IT_RIFLE, IT_SHOTGUN, IT_SNIPER, IT_LAUNCHER, IT_REVOLVER, IT_BURST, IT_LMG, IT_CROSSBOW, IT_MEDKIT, IT_SHIELD, IT_GRENADE, IT_PAD, IT_AMMO, IT_MATS, IT_N };
#define IT_LASTGUN IT_CROSSBOW
#define IS_GUN(t) ((t) >= IT_PISTOL && (t) <= IT_LASTGUN)
typedef struct { const char *name; float dmg, rate, range, spread, reload; uint8_t mag, pellets, cost, autof; } GunDef;
extern const GunDef GUN[IT_LASTGUN + 1]; extern uint8_t g_parts;
void ev_out(int gun, float dist), ev_head(void), ev_chest(void), ev_gather(int n), ev_heal(void);      /* tasks.inc: things you did */
extern const float RARE[5]; extern const uint16_t RARECOL[5];
typedef struct { uint8_t type, rare, n; } Item;                  /* n: rounds in the magazine, or how many */
#define NSLOT 4
/* ------------------------------------------------------------ people */
#define NACT 24
#define NOUTFIT 12
typedef struct { const char *name; uint8_t cut; uint16_t coat, scarf; } Outfit;
extern const Outfit OUTFIT[NOUTFIT];
enum { A_PLANE, A_FALL, A_GLIDE, A_GROUND, A_OUT };
typedef struct {
    uint8_t st, outfit, slot, kills, place, grounded, id, swim;
    Vec3 pos, vel; float yaw, pitch;
    float hp, sh; Item inv[NSLOT]; int16_t ammo, mats;
    float cd, reload, use, swing, flash, kick, phase, run, land;   /* timers: next shot, reloading, healing, a swing, just hit, recoil; the run */
    float mt, mdur; Vec3 m0, m1; float mover;                      /* climbing: time left, how long, from, to, over what height */
    uint8_t lift;                                                  /* thrown up by a launch pad: the glider opens at the top */
    uint8_t burst; Vec3 baim;                                      /* the rest of a burst */
    int8_t target; float focus;                                    /* who it is locked on to, and how well (0..1) */
    /* a bot */
    uint8_t mode, dropat; float warn, think, skill, react, strafe, stuck, heard; Vec3 goal; int8_t foe;
} Actor;
extern Actor g_a[NACT]; typedef struct { int8_t who; float t; } Threat; extern Threat g_threat[4]; extern float g_slots;
#define ME (&g_a[0])
void actor_spawn(int i, int outfit);
void actor_move(Actor *a, Vec3 want, int jump, float dt);          /* want: the ground velocity wished for */
int  actor_vault(Actor *a);                                       /* climb whatever is ahead; 1 if it could */
void actor_draw(const Actor *a); void actor_shadows(void);
void actor_draw_at(int outfit, Vec3 pos, float yaw, float t, int item);
void actor_hurt(Actor *a, float dmg, int from, int head);
Vec3 actor_eye(const Actor *a);
Vec3 actor_chest(const Actor *a);
Vec3 actor_muzzle(const Actor *a);
int  actor_ray(const Actor *a, Vec3 o, Vec3 d, float maxd, float *t, int *head);
void item_draw(int type, Vec3 p, float yaw, float scale);
int  alive_count(void); int on_glass(const Actor *a); typedef struct { Vec3 p; float t, yaw; uint8_t outfit; } Fallen; extern Fallen g_fallen[6]; void fallen_draw(void);

/* ------------------------------------------------------------ fighting and loot */
typedef struct { Vec3 p; Item it; float age; uint8_t on; } Loot;
#define NLOOT 260
extern Loot g_loot[NLOOT];
typedef struct { Vec3 p; uint8_t open, yaw; } Chest;
#define NCHEST 72
extern Chest g_chest[NCHEST]; extern int g_nchest;
void fight_match(void);
void fight_update(float dt);
void fight_draw(void);
int  gun_fire(Actor *a, Vec3 aim);                                 /* 1 if a shot went off */
void gun_tick(Actor *a, float dt);
void actor_swing(Actor *a);
void grenade_throw(Actor *a, Vec3 at_, int aimed);
typedef struct { Vec3 p; float gy; uint8_t on; } Drop; extern Drop g_drop[2];        /* a supply crate: 1 coming down, 2 on the ground */
typedef struct { Vec3 p; float t; uint8_t on; } Pad; extern Pad g_pad[10];
void drop_send(Vec3 at_, float height);
int  pad_place(Actor *a, float ahead);
int  drop_wanted(const Actor *a, float reach, Vec3 *at_);         /* one this bot would run for */
int  item_use(Actor *a, float dt);                                 /* healing: hold; 1 while busy */
void loot_drop(Vec3 p, Item it);
Item loot_roll(int good);
int  loot_take(Actor *a, int player);                              /* walk-over pick-ups; for the player returns a loot index offered as a swap, or -1 */
void loot_swap(Actor *a, int li);
void fx_puff(Vec3 p, float size, uint16_t col, int n);
void fx_boom(Vec3 p, float size);
extern float g_shake;
int  see(const Actor *a, const Actor *b);

/* ------------------------------------------------------------ the match */
typedef struct { float x, z, r, nx, nz, nr, t; int phase, shrinking; float dps; } Zone;
extern Zone g_zone;
extern int g_alive, g_diff;
extern Vec3 g_plane, g_plane_dir;
void bots_match(void);
void bots_update(float dt);
int  zone_out(Vec3 p);

/* ------------------------------------------------------------ the glass */
extern int g_building, g_offer, g_climb, g_crossy; extern float g_hitmark; extern int g_lbheld;
void hud_draw(uint16_t *fb);
void hud_text(uint16_t *fb, int x, int y, int col, const char *s);     /* 0 green 1 amber 2 red 3 white 4 cyan 5 dim */
void hud_textc(uint16_t *fb, int cx, int y, int col, const char *s);
void hud_num(uint16_t *fb, int x, int y, int col, int v);
char *fmt_num(char *b, int v);
void hud_feed(int killer, int victim);
void hud_msg(const char *s, float t);
void hud_dmg(Vec3 p, int n, int col);
void hud_tick(float dt);
void hud_map(uint16_t *fb, int x0, int y0, int size, int full);
void hud_bigtext(uint16_t *fb, int size, int y, uint16_t col, const char *s);
const char *actor_name(int i);

#include "sounds.h"
void sfx(int id, float vol);
void sfx_at(int id, Vec3 p, float vol);
void sfx_in(int id, float vol, float semi, float wait);      /* at your ear, after a while */
void sfx_quiet(void);
int step_sound(const Actor *a);
GunDef gun_of(const Actor *a, int t);              /* a weapon as this one holds it, with the parts taken */
#endif
