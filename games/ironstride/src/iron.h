/*
 * Ironstride — a mech combat sim for the Thumby Color (Mote engine).
 * Shared types. The game is split by job:
 *   game.c    the module, the states, input
 *   world.c   the procedural planet: terrain, sky, structures
 *   mech.c    chassis and weapon tables, a mech's body, drawing, damage
 *   combat.c  shots, beams, missiles, explosions, particles
 *   ai.c      enemy and squad pilots
 *   hud.c     the cockpit and its instruments
 */
#ifndef IRON_H
#define IRON_H
#include <math.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#ifdef MOTE_HOST
#include <stdio.h>
#endif
#include "mote_api.h"
#include "mote_build.h"

/* The Thumby Color runs a game on a 4 KB stack per core, with no guard: big functions stay
 * out of line so their frames do not pile up under their callers. */
#define NOINL __attribute__((noinline))
#define PI 3.14159265f
#define RGB MOTE_RGB565

extern const MoteApi *g_api;
extern int g_ntri;
extern float g_dt;                          /* this frame's time step */                          /* triangles sent this frame (for measuring) */
/* the lowest bit of each colour says what a dot belongs to, for paint.inc: land, paving, a wall with windows, a plain wall, leaves, rock, or anything else */
enum { T_PLAIN = 0x0020, T_LAND = 0x0801, T_PAVED = 0x0821, T_WALL = 0x0021, T_PLATE = 0x0820, T_LEAF = 0x0001, T_ROCK = 0x0800 };
static inline void add_tag(Vec3 a, Vec3 b, Vec3 c, uint16_t col, int tag) { g_ntri += g_api->scene_add_tri(a, b, c, (uint16_t)((col & ~0x0821) | tag), 0); }
static inline void add_tri(Vec3 a, Vec3 b, Vec3 c, uint16_t col) { add_tag(a, b, c, col, T_PLAIN); }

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

/* ------------------------------------------------------------ the view */
typedef struct { Vec3 pos; Mat3 b; float tanh; uint16_t fog; float fog0, fog1; Vec3 sun; } View;
extern View V;
int  view_project(Vec3 w, int *sx, int *sy);       /* 1 if in front of the camera */
uint16_t view_fog(uint16_t c, float dist);

/* ------------------------------------------------------------ the world */
typedef struct {
    const char *name;
    float amp, base, ridge;                 /* hill height, hill size, 0 rolling .. 1 ridged */
    uint8_t low[3], mid[3], high[3], rock[3];
    uint8_t sky_top[3], sky_hor[3], fog[3], sunc[3];
    uint8_t wall[3], roof[3];
    float ambient;                          /* heat the place adds (+) or takes away (-), per second */
    uint8_t stars;
    float mount; uint8_t peak[3];             /* how high its mountain ranges stand, and the colour of their tops */
    float tree0, tree1;                     /* how thick the trees and rocks are in the open, and in its forests */
} Biome;
#define NBIOME 5
extern const Biome BIOME[NBIOME];
enum { ST_BLOCK, ST_TOWER, ST_HANGAR, ST_SILO, ST_WALL, ST_TURRET, ST_DISH, ST_HQ, ST_DEPOT, ST_HOUSE, ST_FACTORY, ST_NTYPE };
typedef struct {
    float x, z, w, d, h, y0;                /* centre, half sizes, height, ground height */
    uint8_t type, alive, side, style;
    float hp, cd, aim;                      /* turrets: reload and where the gun points */
} Struct;
#define MAXST 150
extern Struct g_st[MAXST];
extern int g_nst, g_biome;
void  world_gen(uint32_t seed, int biome);
int   world_site(float x, float z, float r);        /* flatten a place for buildings; returns its index */
void  world_keep(Vec3 a, Vec3 b, float r);          /* keep the mountains back from this stretch (where a mission goes) */
void  world_trample(Vec3 p, float r, float yaw, int loud);   /* a mech walking through the trees knocks them down */
void  world_town(int site, int kind, int side, uint32_t seed);
float world_h(float x, float z);
void  world_view(void);                             /* after the camera is set: caches, sun */
void  world_draw(void);
void  paint_finish(uint16_t *fb);                   /* the last of the painting, over the finished picture (paint.inc) */
void  ground_light(Vec3 p, float r, uint16_t col, float much);   /* an explosion lights the land round it, this frame */
void  ground_mark(Vec3 p, float r, int dark);
int   world_push(Vec3 *p, float r);                 /* keep a body out of the buildings */
float world_ray(Vec3 from, Vec3 dir, float maxd, int *hit_st);   /* terrain and buildings */
void  struct_damage(int i, float dmg);

/* ------------------------------------------------------------ mechs */
enum { S_HEAD, S_CT, S_LT, S_RT, S_LA, S_RA, S_LL, S_RL, NSEC };
enum { WC_ENERGY, WC_BALLISTIC, WC_MISSILE };
enum { K_BEAM, K_PULSE, K_BOLT, K_MG, K_SHELL, K_SLUG, K_ROCKET, K_SRM, K_LRM, K_FLAME };
enum { W_SLAS, W_MLAS, W_LLAS, W_PULSE, W_ION, W_FLAMER, W_MG, W_AC_L, W_AC_M, W_AC_H, W_GAUSS, W_ROCKET, W_SRM4, W_SRM6, W_LRM10, W_LRM20, NWEAPON };
typedef struct {
    const char *name, *tag;                 /* full name; four letters for the cockpit */
    uint8_t cls, kind, salvo;               /* shots per trigger pull */
    float dmg, heat, reload, range, speed;  /* damage per shot; range in metres; shot speed (0: instant) */
    float tons; int16_t ammo;               /* rounds per ton of ammunition (0: needs none) */
    uint16_t col; int price;
} WeaponDef;
extern const WeaponDef WEAPON[NWEAPON];
typedef struct { uint8_t sec, cls; } Hardpoint;         /* where a weapon sits, and what kind it takes */
#define MAXWP 8
typedef struct {
    const char *name; uint8_t mesh, cls;    /* 0 light 1 medium 2 heavy 3 assault */
    float tons, speed, turn, twist, twist_rate;          /* top speed m/s; leg turn rad/s; twist limit, rate */
    uint8_t armor[NSEC], inner[NSEC];
    uint8_t sinks, nhp; Hardpoint hp[MAXWP];
    int price; float payload;               /* tons of weapons it can carry */
} ChassisDef;
enum { CH_KESTREL, CH_JACKAL, CH_LANCER, CH_VAGRANT, CH_WARDEN, CH_RAVAGER, CH_COLOSSUS, CH_BEHEMOTH, CH_RHINO, CH_MULE, NCHASSIS };
#define NMECHCH 8                           /* the first eight walk; the rest are vehicles */
extern const ChassisDef CHASSIS[NCHASSIS];
typedef struct { uint8_t type, sec, group, burst; int16_t ammo; float cd, bt, kick; } Weapon;      /* kick: how far the shot has thrown it back */
typedef struct {
    uint8_t alive, side, chassis, id;
    Vec3 pos; float yaw, twist, pitch;      /* legs' heading; torso relative to legs; aim up/down */
    float thr, speed, phase, hip;           /* throttle wanted -0.4..1; ground speed; walk cycle; hip height now */
    float armor[NSEC], inner[NSEC];
    float heat, sinks, shut;                /* heat 0..1.3; cooling per second; shut down for this long */
    Weapon wp[MAXWP]; uint8_t nwp, group;
    float flash, dying, shake;              /* just hit; falling (0..1), then a wreck */
    int8_t target; uint8_t sel;             /* who it is fighting (-1 none) */
    /* the pilot (ai.c) */
    uint8_t ai, order; float ai_t, strafe; Vec3 goal; float skill;
    int8_t raid;                            /* AI_RAID: the structure it is out to destroy */
    uint8_t bay, boss;                      /* the company's mech this is (255 none); a mission's marked target */
    float scale;                            /* bosses stand larger (0 or 1: as built) */
    float stuck, unstick;                   /* pressing on and getting nowhere; backing round it */
    Vec3 aim;                               /* the point its guns are laid on */
    float kick[2], land, pace; uint8_t fall, nohead;   /* recoil in each arm; a foot just down; stepping round on the spot; which way it falls; its top blown off */
    uint8_t step_l;                         /* which foot came down last (for the sound) */
} Mech;
#define MAXMECH 12
extern Mech g_mech[MAXMECH];
#define PLAYER (&g_mech[0])
void  mech_spawn(int i, int chassis, int side, Vec3 pos, float yaw);
void  mech_arm(Mech *m, int slot, int type, int group);
void  mech_stock(Mech *m, int variant);
void  mech_move(Mech *m, float turn, float dt);
void  mech_frames(const Mech *m, Vec3 *hip, Mat3 *legs, Vec3 *torso_o, Mat3 *torso, Mat3 *arms);
Vec3  mech_eye(const Mech *m, Mat3 *cam);
Vec3  mech_muzzle(const Mech *m, int wp);
Vec3  mech_centre(const Mech *m);
float mech_height(const Mech *m);
float mech_radius(const Mech *m);
void  mech_draw(const Mech *m);
void  mech_hit(Mech *m, Vec3 point, float dmg, int from);
int   mech_ray(const Mech *m, Vec3 from, Vec3 dir, float maxd, float *t);
int   mech_has(const Mech *m, int sec);
int   mech_vehicle(const Mech *m);
void  mech_draw_at(int chassis, int side, Vec3 pos, float yaw, float phase, const uint8_t *wp);     /* a chassis on show, with these weapons (0: as the works send it out) */
void  chunks_reset(void); void chunks_update(float dt); void chunks_draw(void);     /* pieces shot off */
float mech_health(const Mech *m);               /* 0..1 over all sections */
uint16_t side_col(int side);

#define FIG_W 24
#define FIG_H 26
void  mech_figure(int chassis, uint8_t *out);

/* ------------------------------------------------------------ combat */
void combat_reset(void);
void combat_fire(Mech *m, int group, int all);  /* pull the trigger on a weapon group */
void combat_update(float dt);
void combat_draw(void);
void fx_boom(Vec3 p, float size);
void fx_smoke(Vec3 p, float size, int dark);
void fx_dust(Vec3 p, float size, int n);
void fx_sparks(Vec3 p, int n, uint16_t col);
/* smoke, fire, glows and beams, for this frame (paint.inc) */
void fx_begin(void);
void fx_puff(Vec3 p, float size, int f, uint16_t dark, uint16_t light, float solid);
void fx_fire(Vec3 p, float size, int f, float solid);
void fx_glow(Vec3 p, float size, uint16_t col, float much);
void fx_beam(Vec3 a, Vec3 b, float wide, uint16_t col, float much);
extern float g_shake;                           /* the player's cockpit shaking */
void turret_fire(int st, Vec3 at_point);

/* ------------------------------------------------------------ pilots */
enum { AI_NONE, AI_HUNT, AI_GUARD, AI_FOLLOW, AI_RAID, AI_CONVOY, AI_HOLD };
int  combat_trigger(Mech *m, int i);
void ai_update(float dt);
int  mech_visible(const Mech *a, const Mech *b);

/* ------------------------------------------------------------ the cockpit */
void hud_draw(uint16_t *fb, float swx, float swy);
extern float g_hitmark, g_killmark, g_hurt, g_hurt_at, g_cabin;   /* your shot struck home; it fell; you are hit, and from where; the light of blasts in the cabin */
void hud_ink(uint16_t *fb, int x, int y, uint16_t col, const char *s, int shade);
int  hud_board(uint16_t *fb, int y, const char *s, uint16_t col);      /* words on a dark strip across the middle; returns the line below */
extern int g_hud_y;                                                    /* the next free line under the compass */
void hud_text(uint16_t *fb, int x, int y, int col, const char *s);       /* the 3x5 font: 0 green 1 amber 2 red 3 white 4 cyan 5 dim */
void hud_num(uint16_t *fb, int x, int y, int col, int v);
void hud_msg(const char *s, float t);
int  hud_textw(const char *s);

/* ------------------------------------------------------------ the company (merc.c) */
#define NBAY 8
#define NPILOT 6
#define WP_NONE 255
typedef struct { uint8_t used, chassis, pilot; uint8_t armor[NSEC], inner[NSEC]; uint8_t wp[MAXWP], grp[MAXWP]; } BayMech;
typedef struct { uint8_t used, name, skill, kills, hurt; } Pilot;        /* skill 0..100; hurt: missions to sit out */
/* the campaign: four worlds, each a map of places to go, a boss at the top (run.c) */
#define MAP_ROWS 12                         /* eleven rows of places and the boss on top */
#define MAP_W 4                             /* at most four places to a row */
enum { N_CONTRACT, N_ELITE, N_EVENT, N_MARKET, N_REPAIR, N_BOSS, N_NTYPE };
typedef struct { uint8_t type, links; } MapNode;          /* links: bit j joins it to node j of the row above */
typedef struct {
    uint8_t active, world, row, col, pending;              /* row 255: at the foot of the map; pending: the place chosen is not done with yet */
    uint8_t order[4];                                      /* each world's ground */
    uint8_t n[MAP_ROWS], path[MAP_ROWS]; MapNode node[MAP_ROWS][MAP_W];
    uint16_t kills, battles; uint32_t seed;
} Run;
typedef struct {
    uint32_t magic; int32_t cr; uint16_t day; uint8_t rep, missions, cockpit, look_normal;     /* look_normal 0: up on the d-pad looks down (the default) */
    BayMech bay[NBAY]; Pilot pilot[NPILOT];
    uint8_t stock[NWEAPON];                 /* weapons in the stores */
    uint8_t lance[4];                       /* which bay mechs go out: [0] is yours (255: empty) */
    uint32_t seed;
    Run run; uint8_t best, wins;            /* the furthest any campaign has got (worlds cleared); campaigns won */
} Company;
extern Company g_co;
void  mech_draw_bay(const BayMech *b, int side, Vec3 pos, float yaw, float phase, float tall, int wreck, int hi, Vec3 *mz);
void  weapon_draw_at(int t, Vec3 pos, float yaw, float pitch, float k);
float weapon_len(int t);
void  hud_figure(uint16_t *fb, int x, int y, int chassis, const float *left, uint32_t flash);
int   merc_biome(void);                                /* the ground outside the base: the world you are on */
extern int g_indoor;                                  /* the hangar stands behind, not a sky (paint.inc) */
enum { M_STRIKE, M_RAZE, M_DEFEND, M_KILL, M_ESCORT, M_RECON, M_BOSS, M_NTYPE };
#define M_NREG 6                            /* the kinds a contract can be; a boss fight is its own */
enum { SP_NONE, SP_AMBUSH, SP_DUEL, SP_ELITE };
typedef struct { uint8_t type, biome, diff, terms, employer, world; uint32_t seed; int32_t pay; uint8_t salvage, special, boss; } Contract;
#define NSALV 10
typedef struct {
    uint8_t won, kills, bonus_done, lost_mechs; int32_t pay, bonus;
    /* the wrecks left on the field, each exactly as it fell: what every part has left, and the weapons that
     * came through (those in a part that was destroyed are gone; dam: bit per weapon in a part that was holed) */
    uint8_t nsalv; struct { uint8_t chassis, taken, dam; uint8_t armor[NSEC], inner[NSEC], wp[MAXWP]; } salv[NSALV];
} Result;
extern Result g_result;
extern Contract g_contract;
void  merc_init(void);
int   merc_update(const MoteInput *in, float dt);      /* 1: a contract was signed, go and fly it */
void  merc_scene(float dt);
void  merc_overlay(uint16_t *fb);
void  merc_debrief(void);
void  merc_title(void);
void  bay_to_mech(int bay, Mech *m);
void  mech_to_bay(const Mech *m);
int   bay_health(const BayMech *b);                    /* percent */
int   bay_repair_cost(const BayMech *b);
float bay_tons(const BayMech *b);
void  company_save(void);
int   bay_free(void);
int   bay_ready(const BayMech *b);
void  bay_stock(BayMech *b, int chassis, int variant);

/* ------------------------------------------------------------ the campaign (run.c) */
void  run_new(int start);
void  run_world(int w);
int   run_next(int *cols);                             /* the places you can go next: their columns; returns how many */
void  run_contract(int row, int col, Contract *c);
extern const char *const NODE_NAME[N_NTYPE];
typedef struct { const char *name; uint8_t chassis; float scale, armour; uint8_t site; float escort; } BossDef;
extern const BossDef BOSS[4];
int   event_pick(int row, int col);
int   event_lines(int ev, const char **title, const char *text[4], const char *opt[3]);   /* returns how many choices */
int   event_choose(int ev, int opt, char res[4][26]);  /* 1: it starts a fight (g_contract is set up) */

/* ------------------------------------------------------------ a mission (mission.c) */
void  mission_start(const Contract *c);
int   mission_update(float dt);                        /* 0 going on, 1 won, 2 lost */
void  mission_hud(uint16_t *fb);
void  mission_brief(const Contract *c, char lines[5][26]);
void  mission_draw(void);
extern Vec3 g_nav; extern int g_nav_on; extern const char *g_nav_name;
extern const char *const MISSION_NAME[M_NTYPE];
extern float g_mission_t;

/* ------------------------------------------------------------ sound */
enum { SX_LASER, SX_HLASER, SX_PULSE, SX_ION, SX_CANNON, SX_AC30, SX_GAUSS, SX_MG, SX_MISSILE, SX_LRM, SX_FLAME, SX_BOOM, SX_BIGBOOM, SX_HIT, SX_GLANCE, SX_BREAK, SX_STEP, SX_TURN, SX_FALL, SX_CRUMBLE, SX_FAR, SX_SHUTDOWN, SX_START, SX_RADIO, SX_SCAN, SX_LOCK, SX_WARN, SX_CLICK, SX_EMPTY, SX_OK, SX_COIN, SX_NO, SX_WIN, SX_LOSE, SX_N };
void sfx(int id, float vol);
void sfx_hush(int id);                          /* what is playing of it fades out */
void sfx_at(int id, Vec3 p, float vol);         /* quieter, duller and later with distance from the player */
void sfx_at2(int id, Vec3 p, float vol, float semi);
void sfx_tick(float dt);

#endif
