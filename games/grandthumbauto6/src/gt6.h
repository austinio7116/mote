/*
 * Grand Thumb Auto VI — shared declarations.
 *
 * Source files:
 *   game.c     module entry, game loop, camera, HUD
 *   world.c    the Thumb Keys map, ground, sea + sky, buildings, palms
 *   vehicle.c  cars: models, handling, physics, traffic
 * Each baked asset header is included by exactly one .c file.
 */
#ifndef GT6_H
#define GT6_H

/* our rigs have at most 8 parts (cars); the SDK sizes its on-stack pose buffer by
 * this, and the device runs game code on a 4 KB stack */
#define MOTE_RIG_MAX_PARTS 8
#include "mote_api.h"
#include "mote_build.h"
#include "mote_anim3d.h"
#include <math.h>
#include <string.h>
#include <stdint.h>

extern const MoteApi *g_api;     /* set in game.c's init */

/* ---- world -------------------------------------------------------------- */
#define TILE 4.0f
#define MAPW 384
#define MAPH 384
enum { T_DEEP, T_SHALLOW, T_SAND, T_GRASS, T_ROAD, T_WALK, T_BRIDGE, T_DOCK, T_MANGROVE, T_PLAZA,
       T_FOREST, T_FIELD, T_GROVE, T_MARSH, T_RUNWAY, T_PARK, T_GOLF, T_LOT,
       T_HOUSE, T_SHOP, T_HOTEL, T_GAS, T_POLICE, T_SHACK, T_MOTEL, T_SAFE, T_TOWER, T_WAREHOUSE, T_MANSION, T_STORE,
       T_HANGAR, T_TERMINAL, T_CTOWER, T_COUNT };

int   tile_at(int tx, int tz);
int   tile_world(float x, float z);
int   tile_is_land(int t);
int   tile_is_plot(int t);
int   tile_drivable(int t);           /* road, bridge, walk, plaza, sand, grass, dock */

typedef struct {
    int16_t tx, tz;                  /* plot corner, tiles */
    uint8_t w, h, type, rot;         /* rot: which side faces the street (0 +z, 1 +x, 2 -z, 3 -x) */
} Building;
#define MAXBLD 1400
extern Building g_bld[MAXBLD];
/* device test switch (DOWN cycles): 1 no shadows, 2 no road paint, 3 no sprites,
 * 4 no per-building light, 5 no colour grade, 6 no traffic */
extern int g_test;
extern int g_nbld;

void  world_init(void);
void  world_draw(Vec3 cam, Vec3 fwd);
void  world_sky_set(float yaw, float pitch);
void  world_bg(uint16_t *fb, int y0, int y1);
const char *world_place_name(float x, float z);
float world_height(float x, float z);     /* ground / deck height at a point */
int   world_bridge_target(float x, float z, float yaw, float ahead, float *tx, float *tz);
void  world_set_light(Vec3 dir);          /* the key light, for hand-shaded ground */
void  world_set_tod(float tod);           /* time of day 0..1: day, sunset, night */
float world_night(void);
float world_gold(void);                  /* golden hour, 0..1 */                  /* 0 day .. 1 night */
void  world_glow(Vec3 p, int cell, float size);
/* a ground shadow: a half-transparent dark octagon spanning the two semi-axes */
void  world_shadow(Vec3 c, Vec3 ax, Vec3 az);
void  world_light_pool(Vec3 c, Vec3 along, float len, float wid, int cell);
int   world_mile_marker(float x);
/* a lit block (five faces) for distant things: centre of its base, basis, half sizes */
void  world_bld_front(int i, float *x, float *z);
float world_bld_top(int t);            /* a building plot's rough height */
uint16_t world_tile_rgb(int t);
void  world_block(Vec3 c, Mat3 m, float hx, float hz, float h, uint16_t col);
/* a splash or burst of glows at a point */
void  world_splash(Vec3 p, float t);
int   vehicles_spawn_parked(float px, float pz, float rmin, float rmax);
int   vehicles_count(int driver);
int   vehicles_spawn_police(float px, float pz, int unit);   /* 1 cruiser, 2 SWAT, 3 army */
int   vehicles_police_count(void);
/* rebuild the police's route map round the player (every half second or so) */
void  vehicles_flow_update(float px, float pz);

/* ---- people ------------------------------------------------------------- */
void  peds_init(void);
void  peds_update(float dt, float fx, float fz);
void  peds_draw(Vec3 cam, Vec3 fwd);
/* lying/pose: 0 walking, 1 sunbathing, 2 knocked flat, 3 running, 4 aiming (heroes only) */
enum { POSE_WALK, POSE_SUNBATHE, POSE_DOWN, POSE_RUN, POSE_AIM };
void  peds_draw_one(int look, float x, float z, float yaw, float anim, int lying, Vec3 cam);
int   peds_pick(float x, float z, float yaw, float range, float cone, float *tx, float *tz);
int   peds_hit_on_ray(float x, float z, float dx, float dz, float range, float *at);
void  peds_shot(int i, float dx, float dz);
void  peds_panic(float x, float z, float r);
void  peds_blast(float x, float z, float r);
/* armed people: R_COP/R_SWAT/R_SOLDIER fight while you're wanted, R_THUG always, R_NPC
 * is someone in a story who just stands there (and can't be hurt) */
extern int g_wanted;
enum { R_CIV, R_COP, R_SWAT, R_SOLDIER, R_THUG, R_NPC, R_COUNT };
int   peds_spawn_role(int role, float x, float z);
int   peds_damage(int i, float dmg, float dx, float dz);   /* 1 = that put them down */
void  peds_set_look(int i, int look);
void  peds_place(int i, float x, float z, float yaw);
void  peds_remove(int i);
int   peds_alive(int i);
int   peds_count_role(int role);
int   peds_kills(int role);
void  peds_clear_role(int role);
float peds_hostile_nearest(float x, float z);
int   peds_hostile_target(float x, float z, float range, float *tx, float *tz);
/* an armed person fires at you from (x, z) (weapons.c: the flash, the sound, the hurt) */
void  combat_enemy_fire(float x, float z, float tx, float tz, float dmg, int hit);
void  peds_draw_seated(int look, Vec3 p, float yaw, Vec3 cam, int through_glass);
/* how high the camera is (0 low behind .. 1 high above): people show through
 * car glass only from low down, never poking through a roof seen from above */
extern float g_cam_tilt;
/* where someone sits in a car: seat 0 driver (left), 1 passenger */
Vec3  vehicles_seat(int car, int seat);
int   vehicles_open_top(int car);
#define LOOK_DEX  100
#define LOOK_ROXY 101
int   ped_walkable(int t);
int   peds_near(float x, float z, float r);
extern int g_peds_knocked;          /* people the player knocked down this frame */

/* static colliders near a point: building boxes + palm trunks, written into
 * out[] as MoteBody2D statics; returns how many */
int   world_statics(float x, float z, float radius, MoteBody2D *out, int max);

/* ---- vehicles ----------------------------------------------------------- */
#define NCAR 28
enum { CM_BAYSIDE, CM_STINGER, CM_GULFSTREAM, CM_KEYMASTER, CM_SHRIMPER, CM_CRUISER, CM_JETSKI,
       CM_BREEZE, CM_CABBIE, CM_DUNE, CM_SURFVAN, CM_SKIPPER, CM_TANK, CM_COUNT };
/* a random everyday car (not the police, not the jet ski) */
int   vehicles_civilian_model(uint32_t r);
enum { DRV_NONE, DRV_PLAYER, DRV_AI };
typedef struct {
    int   alive, model, driver;
    float x, z, yaw, speed;          /* speed: forward m/s (from the body) */
    float steer_vis, wheel_spin;
    uint16_t paint, paint2;
    /* traffic */
    float ai_yaw, ai_t;
    int   ai_state;
    /* water: seconds in the sea, then how far it has sunk; sunk = gone under */
    float wet, sink;
    int   sunk;
    int   police;                    /* a cruiser: chases the player while wanted */
    float hp;                        /* bullets take it down; at 0 it blows up */
    float burn;                      /* seconds of fire left on a wreck */
    int   wreck;                     /* burnt out: stays put, can't be driven */
    /* flying (the Skipper): height, climb, attitude, throttle; air = off the ground */
    float alt, vy, pitch, roll, thr;
    int   air;
    int   keep;                      /* the planes and the tank: never recycled */
    int   look;                      /* who's driving it (crowd look + 1), 0 = anyone */
} Car;
extern float g_fly_ud;                     /* UP/DOWN for the plane's pitch (game.c sets it) */
int   vehicles_take_boom(void);
void  vehicles_queue_boom(int car);    /* blow it up via the queue (your own car: game.c throws you out) */            /* a car that just blew up (crash, crushed), or -1 */
float vehicles_base_y(int car);            /* where the model stands: the ground, or in the air */
void  vehicles_spawn_special(void);        /* the planes at the airport, the tank in the swamp */
int   vehicles_pick(float x, float z, float yaw, float range, float cone, int skip);
int   vehicles_hit_on_ray(float x, float z, float dx, float dz, float range, int skip, float *at);
int   vehicles_damage(int i, float dmg);       /* 1 = that blew it up */
/* where the police are heading (the player) and whether they're after you */
extern float g_chase_x, g_chase_z, g_chase_v;
extern int   g_chase_on;
extern Car g_car[NCAR];

void  vehicles_init(void);
void  car_spawn(int i, int model, float x, float z, float yaw, int driver);
int   vehicles_spawn_traffic(float px, float pz, float rmin, float rmax);
float vehicles_road_heading(float x, float z);
void  vehicles_update(float dt, int player_car, float thr, float brk, float steer, float fx, float fz);
/* the nearest car to a point within r (any driver), or -1 */
int   vehicles_nearest(float x, float z, float r);
void  vehicles_draw(Vec3 cam, Vec3 fwd);

/* ---- helpers ------------------------------------------------------------ */
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline float wrap_pi(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
static inline uint32_t hash2(int x, int z) {
    uint32_t h = (uint32_t)x * 0x9E3779B9u ^ (uint32_t)z * 0x85EBCA77u;
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
    return h;
}
static inline Mat3 basis_yaw(float yaw) {
    Mat3 m;
    m.r[2] = v3(sinf(yaw), 0, cosf(yaw));
    m.r[1] = v3(0, 1, 0);
    m.r[0] = v3(m.r[2].z, 0, -m.r[2].x);
    return m;
}
static inline uint16_t rgb_shade(uint16_t c, float k) {
    int r = (int)(((c >> 11) & 31) * k), g = (int)(((c >> 5) & 63) * k), b = (int)((c & 31) * k);
    if (r > 31) r = 31; if (g > 63) g = 63; if (b > 31) b = 31;
    return (uint16_t)((r << 11) | (g << 5) | b);
}
static inline uint16_t rgb_mix(uint16_t a, uint16_t b, float t) {
    int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
    int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)(((ar + (int)((br - ar) * t)) << 11) | ((ag + (int)((bg - ag) * t)) << 5) | (ab + (int)((bb - ab) * t)));
}

#endif
