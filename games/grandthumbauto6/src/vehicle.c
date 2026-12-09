/*
 * Grand Thumb Auto VI — cars: models, handling, 2D physics, traffic.
 *
 * Cars live on the ground plane, so they use the engine's 2D rigid-body solver
 * (mote_phys2d): world (x, z) -> body (x, y), with the tyre model (lat_damp) for
 * grip. A body's local +x is the car's nose, so body angle = pi/2 - yaw.
 */
#include "gt6.h"
#include <stdlib.h>
#include <stdio.h>
#include "car_bayside.rig.h"
#include "car_stinger.rig.h"
#include "car_gulfstream.rig.h"
#include "car_keymaster.rig.h"
#include "car_shrimper.rig.h"
#include "car_cruiser.rig.h"
#include "car_bayside_lo.rig.h"
#include "car_stinger_lo.rig.h"
#include "car_gulfstream_lo.rig.h"
#include "car_keymaster_lo.rig.h"
#include "car_shrimper_lo.rig.h"
#include "car_cruiser_lo.rig.h"
#include "car_jetski.rig.h"
#include "car_breeze.rig.h"
#include "car_breeze_lo.rig.h"
#include "car_cabbie.rig.h"
#include "car_cabbie_lo.rig.h"
#include "car_dune.rig.h"
#include "car_dune_lo.rig.h"
#include "car_surfvan.rig.h"
#include "car_surfvan_lo.rig.h"
#include "car_skipper.rig.h"
#include "car_tank.rig.h"

Car g_car[NCAR];
float g_chase_x, g_chase_z, g_chase_v;
int   g_chase_on;

static const MoteRig *const RIG[CM_COUNT] = { &car_bayside_rig, &car_stinger_rig, &car_gulfstream_rig,
                                              &car_keymaster_rig, &car_shrimper_rig, &car_cruiser_rig, &car_jetski_rig,
                                              &car_breeze_rig, &car_cabbie_rig, &car_dune_rig, &car_surfvan_rig,
                                              &car_skipper_rig, &car_tank_rig };
static const MoteRig *const RIG_LO[CM_COUNT] = { &car_bayside_lo_rig, &car_stinger_lo_rig, &car_gulfstream_lo_rig,
                                                 &car_keymaster_lo_rig, &car_shrimper_lo_rig, &car_cruiser_lo_rig, &car_jetski_rig,
                                                 &car_breeze_lo_rig, &car_cabbie_lo_rig, &car_dune_lo_rig, &car_surfvan_lo_rig,
                                                 &car_skipper_rig, &car_tank_rig };
/* accel m/s^2, top m/s, turn rad/s, grip m/s^2, mass kg, half length, half width */
typedef struct { float accel, top, turn, grip, mass, hl, hw; } Handling;
static const Handling HAND[CM_COUNT] = {
    { 17, 34, 2.2f, 22, 1500, 2.35f, 0.98f },   /* Bayside: a cruiser, soft */
    { 27, 52, 2.6f, 30, 1300, 2.22f, 1.02f },   /* Stinger: the quickest thing on the Keys */
    { 23, 46, 2.1f, 18, 1600, 2.43f, 1.00f },   /* Gulfstream: torque and a loose tail */
    { 16, 33, 1.9f, 22, 2100, 2.40f, 1.00f },   /* Keymaster SUV */
    { 15, 32, 1.9f, 20, 2000, 2.60f, 1.00f },   /* Shrimper pickup */
    { 24, 47, 2.4f, 26, 1700, 2.45f, 0.95f },   /* Cruiser */
    { 16, 24, 2.6f, 7, 380, 1.3f, 0.5f },      /* Jet ski: light, loose, skates on the water */
    { 22, 40, 2.6f, 26, 1000, 1.93f, 0.86f },  /* Breeze: small and nippy */
    { 18, 38, 2.2f, 22, 1500, 2.4f, 0.91f },   /* Cabbie */
    { 24, 42, 2.8f, 16, 800, 1.8f, 0.8f },     /* Dune buggy: light and loose */
    { 13, 30, 1.7f, 18, 2300, 2.35f, 0.95f },  /* Surfvan: a fridge on wheels */
    { 7, 40, 1.0f, 26, 1100, 4.0f, 1.0f },     /* Skipper: taxiing on the ground (flying is below) */
    { 6, 12, 1.2f, 40, 9000, 3.4f, 1.95f },    /* the tank: slow, and nothing moves it */
};
static const uint16_t PAINTS[] = {
    MOTE_RGB565(255, 92, 150), MOTE_RGB565(250, 200, 30), MOTE_RGB565(30, 190, 200), MOTE_RGB565(240, 240, 236),
    MOTE_RGB565(200, 60, 40), MOTE_RGB565(60, 110, 220), MOTE_RGB565(30, 30, 36), MOTE_RGB565(250, 140, 40),
    MOTE_RGB565(150, 220, 120), MOTE_RGB565(170, 120, 220), MOTE_RGB565(190, 190, 196), MOTE_RGB565(120, 40, 60) };

#define NSTAT 80
static MoteBody2D s_body[NCAR + NSTAT];
static MoteWorld2D s_world;
static float s_steer[NCAR];

static float yaw_of(const MoteBody2D *b) { return 1.5707963f - b->angle; }

static void car_body(int i) {
    Car *c = &g_car[i];
    const Handling *h = &HAND[c->model];
    s_body[i] = mote_body2d_box(c->x, c->z, h->hl, h->hw, 1.5707963f - c->yaw, h->mass);
    s_body[i].lat_damp = h->grip;
    s_body[i].restitution = 0.15f;
    s_body[i].friction = 0.5f;
    s_body[i].lin_damp = 0.05f;
    s_body[i].ang_damp = 2.0f;
}

void car_spawn(int i, int model, float x, float z, float yaw, int driver) {
    Car *c = &g_car[i];
    memset(c, 0, sizeof *c);
    c->alive = 1; c->model = model; c->driver = driver;
    c->x = x; c->z = z; c->yaw = yaw;
    uint32_t h = hash2((int)(x * 3), (int)(z * 7) + i);
    c->paint = PAINTS[h % 12];
    c->paint2 = (h >> 8) & 1 ? MOTE_RGB565(250, 250, 250) : MOTE_RGB565(24, 24, 28);
    if (model == CM_CRUISER) { c->paint = MOTE_RGB565(24, 24, 30); c->paint2 = MOTE_RGB565(245, 245, 245); }
    if (model == CM_CABBIE) { c->paint = MOTE_RGB565(250, 200, 30); c->paint2 = MOTE_RGB565(30, 30, 34); }
    if (model == CM_SURFVAN) c->paint2 = MOTE_RGB565(250, 248, 236);
    c->hp = model == CM_CRUISER ? 14.0f : model == CM_JETSKI ? 5.0f : model == CM_TANK ? 90.0f : model == CM_SKIPPER ? 8.0f : 10.0f;
    if (model == CM_SKIPPER) { c->paint = (h & 1) ? MOTE_RGB565(250, 250, 248) : MOTE_RGB565(250, 236, 220); c->paint2 = (h & 2) ? MOTE_RGB565(230, 60, 110) : MOTE_RGB565(40, 170, 200); }
    if (model == CM_TANK) { c->paint = MOTE_RGB565(96, 110, 64); c->paint2 = MOTE_RGB565(240, 240, 232); }
    c->ai_yaw = yaw;
    car_body(i);
}

/* ---- driving: GrandThumbAuto's model. Speed changes only along the heading,
 * the tyres own the sideways velocity, so a hard turn at speed slides. */
static void drive(int i, float thr, float brk, float steer, float dt) {
    MoteBody2D *b = &s_body[i];
    const Handling *h = &HAND[g_car[i].model];
    float c = cosf(b->angle), s = sinf(b->angle);
    float fs = b->vx * c + b->vy * s;
    float tfs = fs + (thr * h->accel - brk * h->accel * 1.8f * (fs > 0 ? 1 : -1)) * dt;
    if (brk > 0 && fs * tfs < 0) tfs = 0;                       /* brakes stop, never reverse */
    if (thr == 0 && brk == 0) tfs -= tfs * 0.35f * dt;          /* rolling drag */
    tfs = clampf(tfs, -h->top * 0.35f, h->top);
    b->vx += c * (tfs - fs); b->vy += s * (tfs - fs);
    /* steering builds while held, snaps on a reversal, relaxes on release */
    if (steer == 0) s_steer[i] -= s_steer[i] * clampf(8 * dt, 0, 1);
    else if (s_steer[i] * steer < 0) s_steer[i] = steer * 0.3f;
    else s_steer[i] = clampf(s_steer[i] + steer * 3.0f * dt, -1, 1);
    float spd = fabsf(tfs);
    float gate = clampf((spd - 0.4f) * 0.8f, 0, 1);              /* wheels need to roll to turn */
    float hi = 1.0f - 0.35f * clampf(spd / h->top, 0, 1);        /* calmer at top speed */
    float rev = tfs < 0 ? -1.0f : 1.0f;
    /* right steer turns the nose right: yaw up, body angle down */
    float target = -s_steer[i] * h->turn * gate * hi * rev;
    b->avel += (target - b->avel) * clampf(8 * dt, 0, 1);
    g_car[i].steer_vis += (s_steer[i] * 0.45f - g_car[i].steer_vis) * clampf(12 * dt, 0, 1);
}

/* ---- flying the Skipper. On the ground it taxis like a car; past take-off
 * speed with the nose pulled up it leaves the 2D physics and flies on its own
 * simple model: throttle sets the cruising speed, the bank turns it, climbing
 * costs speed and diving gains it, and too slow the nose drops. Back on the
 * ground gently and level, it lands; anything else is a crash. */
float g_fly_ud;
#define NBOOM 6
static int s_boom[NBOOM], s_nboom;
static void boom(int i) { if (s_nboom < NBOOM) s_boom[s_nboom++] = i; }
void vehicles_queue_boom(int i) { boom(i); }
int vehicles_take_boom(void) { return s_nboom > 0 ? s_boom[--s_nboom] : -1; }
float vehicles_base_y(int i) {
    Car *c = &g_car[i];
    return c->air ? c->alt : world_height(c->x, c->z) - c->sink * 1.1f;
}
static void park_body(int i) {
    MoteBody2D *b = &s_body[i];
    b->inv_mass = 0; b->x = 1e5f + i * 10; b->y = 1e5f; b->vx = b->vy = b->avel = 0;
}
static void touch_down(int i, int crashed) {
    Car *c = &g_car[i];
    c->air = 0; c->alt = 0; c->pitch = 0; c->roll = 0; c->vy = 0;
    car_body(i);
    float a = 1.5707963f - c->yaw;
    s_body[i].vx = cosf(a) * c->speed * 0.8f; s_body[i].vy = sinf(a) * c->speed * 0.8f;
    if (crashed && vehicles_damage(i, 999)) boom(i);
}
static void fly(int i, float thr, float brk, float steer, float ud, float dt) {
    Car *c = &g_car[i];
    c->thr = clampf(c->thr + (thr - brk) * 0.7f * dt, 0, 1);
    c->wheel_spin += (6 + c->thr * 40) * dt;                          /* the prop */
    if (!c->air) {
        /* taxiing: the throttle drives it; LB with the throttle closed brakes */
        drive(i, c->thr, (brk && c->thr <= 0.01f) ? 1.0f : 0.0f, steer, dt);
        MoteBody2D *b = &s_body[i];
        float fs = b->vx * cosf(b->angle) + b->vy * sinf(b->angle);
#ifdef MOTE_HOST
        { static int dbg = -1, fr; if (dbg < 0) dbg = getenv("GT6_FLYDBG") != 0;
          if (dbg && ++fr % 30 == 0) fprintf(stderr, "taxi (%.0f %.0f) v %.1f thr %.2f\n", c->x / TILE, c->z / TILE, fs, c->thr); }
#endif
        if (fs > 24.0f && ud > 0) {
            c->air = 1; c->alt = world_height(c->x, c->z) + 0.05f;
            c->pitch = 0.18f; c->roll = 0; c->speed = fs;
            park_body(i);
        }
        return;
    }
    float v = c->speed;
    c->pitch += ud * 0.85f * dt;
    if (ud == 0) c->pitch -= c->pitch * 0.5f * dt;                    /* let go and it levels out */
    if (v < 22) c->pitch -= (22 - v) * 0.05f * dt;                    /* too slow: the nose drops */
    c->pitch = clampf(c->pitch, -0.7f, 0.6f);
    c->roll += (steer * 0.8f - c->roll) * clampf(2.5f * dt, 0, 1);
    c->yaw += c->roll * 0.9f * dt;
    float target = 22 + c->thr * 38;
    v += (target - v) * 0.35f * dt - 9.8f * sinf(c->pitch) * 0.6f * dt;
    v = clampf(v, 8, 75);
    c->vy = v * sinf(c->pitch) - (v < 20 ? (20 - v) * 0.6f : 0);
    c->alt += c->vy * dt;
    c->x += sinf(c->yaw) * v * cosf(c->pitch) * dt;
    c->z += cosf(c->yaw) * v * cosf(c->pitch) * dt;
    c->x = clampf(c->x, 8, (MAPW - 2) * TILE); c->z = clampf(c->z, 8, (MAPH - 2) * TILE);
    c->speed = v;
    if (c->alt > 320) { c->alt = 320; if (c->pitch > 0) c->pitch *= 0.9f; }
    float g = world_height(c->x, c->z);
    int t = tile_world(c->x, c->z);
    if (c->alt <= g + 0.02f) {
        int water = t == T_DEEP || t == T_SHALLOW;
        int gentle = c->vy > -5.0f && fabsf(c->roll) < 0.35f && c->pitch > -0.22f;
        c->alt = g;
        if (water) { touch_down(i, 0); c->wet = 0.6f; }               /* a ditching: it sinks */
        else touch_down(i, !gentle || tile_is_plot(t));
    } else if (tile_is_plot(t) && c->alt < g + world_bld_top(t)) {
        c->alt = g; touch_down(i, 1);                                 /* flew into a building */
    }
    park_body(i);
    if (!c->air) car_body(i);
#ifdef MOTE_HOST
    { static int dbg = -1, fr; if (dbg < 0) dbg = getenv("GT6_FLYDBG") != 0;
      if (dbg && ++fr % 30 == 0) fprintf(stderr, "fly (%.0f %.0f) alt %.1f agl %.1f v %.1f pitch %.2f roll %.2f thr %.2f air %d\n",
                                         c->x / TILE, c->z / TILE, c->alt, c->alt - g, v, c->pitch, c->roll, c->thr, c->air); }
#endif
}

/* the planes stand on the apron at Thumb International; the tank waits in the
 * old army shed's clearing out in the Gatorglades. They're kept (never
 * recycled), and one that's lost (wrecked, sunk) comes back while you're away */
static const float SPECIAL[3][4] = {          /* model, tile x, tile z, yaw */
    { CM_SKIPPER, 150.5f, 26.5f, 1.5708f }, { CM_SKIPPER, 162.5f, 26.5f, 1.5708f }, { CM_TANK, 145.0f, 136.4f, -1.5708f } };
void vehicles_spawn_special(void) {
    for (int k = 0; k < 3; k++) {
        int slot = NCAR - 1 - k;
        Car *c = &g_car[slot];
        float x = SPECIAL[k][1] * TILE, z = SPECIAL[k][2] * TILE;
        int lost = !c->alive || !c->keep || c->wreck || c->sunk;
        if (!lost) continue;
        if (c->alive && c->driver == DRV_PLAYER) continue;
        /* not while you're watching the spot */
        float px = g_chase_x, pz = g_chase_z;
        if (c->alive && c->keep && (px - x) * (px - x) + (pz - z) * (pz - z) < 200.0f * 200.0f) continue;
        car_spawn(slot, (int)SPECIAL[k][0], x, z, SPECIAL[k][3], DRV_NONE);
        c->keep = 1;
    }
}

/* the tank: whatever it drives into gets crushed */
static void tank_crush(int i, float dt) {
    Car *c = &g_car[i];
    if (fabsf(c->speed) < 2.0f) return;
    float sy = sinf(c->yaw), cy = cosf(c->yaw);
    for (int k = 0; k < NCAR; k++) {
        Car *o = &g_car[k];
        if (k == i || !o->alive || o->wreck || o->air) continue;
        float rx = o->x - c->x, rz = o->z - c->z;
        float ahead = (rx * sy + rz * cy) * (c->speed > 0 ? 1 : -1), side = rx * cy - rz * sy;
        if (ahead > 0 && ahead < 5.6f && fabsf(side) < 2.6f && vehicles_damage(k, 30.0f * dt)) boom(k);
    }
}

/* ---- the police route map: steps along the streets to the player, for the
 * tiles within FLOW_R of them (255 = no way through / too far). Built with
 * forward and backward sweeps in place, so it needs no queue. */
#define FLOW_R 40
#define FLOW_N (FLOW_R * 2 + 1)
static uint8_t s_flow[FLOW_N * FLOW_N];
static int s_fcx, s_fcz, s_flow_ok;
static int drivable_for_cops(int t) { return t == T_ROAD || t == T_BRIDGE || t == T_WALK || t == T_PLAZA || t == T_LOT; }
void vehicles_flow_update(float px, float pz) {
    s_fcx = (int)(px / TILE); s_fcz = (int)(pz / TILE);
    memset(s_flow, 255, sizeof s_flow);
    int seeded = 0;
    for (int dz = -2; dz <= 2; dz++)
        for (int dx = -2; dx <= 2; dx++)
            if (drivable_for_cops(tile_at(s_fcx + dx, s_fcz + dz))) { s_flow[(FLOW_R + dz) * FLOW_N + FLOW_R + dx] = 0; seeded = 1; }
    s_flow_ok = seeded;
    if (!seeded) return;
    static uint8_t pass[(FLOW_N * FLOW_N + 7) / 8];         /* one bit per tile */
    memset(pass, 0, sizeof pass);
    for (int z = 0; z < FLOW_N; z++)
        for (int x = 0; x < FLOW_N; x++)
            if (drivable_for_cops(tile_at(s_fcx - FLOW_R + x, s_fcz - FLOW_R + z))) { int k = z * FLOW_N + x; pass[k >> 3] |= (uint8_t)(1 << (k & 7)); }
#define PASS(k) (pass[(k) >> 3] & (1 << ((k) & 7)))
    for (int it = 0; it < 12; it++) {
        int changed = 0;
        for (int z = 0; z < FLOW_N; z++)
            for (int x = 0; x < FLOW_N; x++) {
                int k = z * FLOW_N + x;
                if (!PASS(k)) continue;
                int d = s_flow[k];
                if (x > 0 && s_flow[k - 1] + 1 < d) d = s_flow[k - 1] + 1;
                if (z > 0 && s_flow[k - FLOW_N] + 1 < d) d = s_flow[k - FLOW_N] + 1;
                if (d < s_flow[k]) { s_flow[k] = (uint8_t)d; changed = 1; }
            }
        for (int z = FLOW_N - 1; z >= 0; z--)
            for (int x = FLOW_N - 1; x >= 0; x--) {
                int k = z * FLOW_N + x;
                if (!PASS(k)) continue;
                int d = s_flow[k];
                if (x < FLOW_N - 1 && s_flow[k + 1] + 1 < d) d = s_flow[k + 1] + 1;
                if (z < FLOW_N - 1 && s_flow[k + FLOW_N] + 1 < d) d = s_flow[k + FLOW_N] + 1;
                if (d < s_flow[k]) { s_flow[k] = (uint8_t)d; changed = 1; }
            }
        if (!changed) break;
    }
}
static int flow_at(int tx, int tz) {
    int x = tx - s_fcx + FLOW_R, z = tz - s_fcz + FLOW_R;
    if (!s_flow_ok || x < 0 || z < 0 || x >= FLOW_N || z >= FLOW_N) return 255;
    return s_flow[z * FLOW_N + x];
}
/* a few steps downhill on the route map from a tile: where to aim */
static int flow_target(float x, float z, float *ox, float *oz) {
    int tx = (int)(x / TILE), tz = (int)(z / TILE);
    int d = flow_at(tx, tz);
    if (d == 255) {
        /* just off the map's streets: try the neighbours */
        static const int NX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, NZ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
        for (int k = 0; k < 8 && d == 255; k++) { int dd = flow_at(tx + NX[k], tz + NZ[k]); if (dd < 255) { tx += NX[k]; tz += NZ[k]; d = dd; } }
        if (d == 255) return 0;
    }
    for (int step = 0; step < 4 && d > 0; step++) {
        static const int NX[4] = { 1, -1, 0, 0 }, NZ[4] = { 0, 0, 1, -1 };
        int bk = -1, bd = d;
        for (int k = 0; k < 4; k++) { int dd = flow_at(tx + NX[k], tz + NZ[k]); if (dd < bd) { bd = dd; bk = k; } }
        if (bk < 0) break;
        tx += NX[bk]; tz += NZ[bk]; d = bd;
    }
    *ox = (tx + 0.5f) * TILE; *oz = (tz + 0.5f) * TILE;
    return 1;
}

/* ---- traffic: probe headings around the current one and steer toward the
 * longest run of road, holding the right-hand side of it */
static float road_run(float x, float z, float dx, float dz, float cap) {
    float s;
    for (s = 1.0f; s <= cap; s += 1.0f) {
        int t = tile_world(x + dx * s, z + dz * s);
        if (t != T_ROAD && t != T_BRIDGE) break;
    }
    return s - 1.0f;
}
static void traffic_ai(int i, float dt) {
    Car *c = &g_car[i];
    MoteBody2D *b = &s_body[i];
    float yaw = yaw_of(b);
    float best = -1, besty = yaw;
    for (int k = -4; k <= 4; k++) {
        float y = yaw + k * 0.18f;
        float run = road_run(b->x, b->y, sinf(y), cosf(y), 26.0f) - fabsf((float)k) * 0.6f;
        if (run > best) { best = run; besty = y; }
    }
    int here = tile_world(b->x, b->y);
    if (here != T_ROAD && here != T_BRIDGE) {
        /* off the road: head for the nearest road tile */
        int tx = (int)(b->x / TILE), tz = (int)(b->y / TILE), found = 0;
        for (int r = 1; r < 12 && !found; r++)
            for (int dz = -r; dz <= r && !found; dz++)
                for (int dx = -r; dx <= r; dx++) {
                    if (abs(dx) != r && abs(dz) != r) continue;
                    int t = tile_at(tx + dx, tz + dz);
                    if (t == T_ROAD) {
                        besty = atan2f((tx + dx + 0.5f) * TILE - b->x, (tz + dz + 0.5f) * TILE - b->y);
                        best = 5; found = 1; break;
                    }
                }
    } else if (best < 6) {                                       /* dead end: turn round */
        for (int k = 5; k <= 12; k++) {
            for (int sgn = -1; sgn <= 1; sgn += 2) {
                float y = yaw + sgn * k * 0.26f;
                float run = road_run(b->x, b->y, sinf(y), cosf(y), 24.0f);
                if (run > best) { best = run; besty = y; }
            }
        }
    }
    /* police on a chase: of the open roads, take the one that leads towards you;
     * close in, cut straight at you */
    float chase_d = 1e9f;
    if (c->police && g_chase_on) {
        float tx = g_chase_x - b->x, tz = g_chase_z - b->y;
        chase_d = sqrtf(tx * tx + tz * tz);
        float ty = atan2f(tx, tz);
        float fx2, fz2;
        if (chase_d < 22.0f) { besty = ty; best = 30; }
        else if (flow_target(b->x, b->y, &fx2, &fz2)) { besty = atan2f(fx2 - b->x, fz2 - b->y); best = 20; }
        else {
            float bs = -1e9f;
            for (int k = -8; k <= 8; k++) {
                float y = yaw + k * 0.39f;
                float run = road_run(b->x, b->y, sinf(y), cosf(y), 20.0f);
                if (run < 4) continue;
                float sc = run * 0.5f - fabsf(wrap_pi(y - ty)) * 9.0f;
                if (sc > bs) { bs = sc; besty = y; best = run; }
            }
        }
    }
    /* keep right: nudge the target toward the road's right-hand edge */
    float rx = cosf(besty), rz = -sinf(besty);
    float rr = road_run(b->x, b->y, rx, rz, 6.0f), rl = road_run(b->x, b->y, -rx, -rz, 6.0f);
    /* hold the right-hand lane: about 2 m in from the right edge, never closer */
    float off = (rr - rl) * 0.5f - 1.6f;
    if (rr < 2.0f) off = rr - 2.6f;
    besty += clampf(off * 0.08f, -0.25f, 0.25f) * -1.0f;
    /* on a bridge, steer by the deck itself: a point ahead in the right-hand lane */
    float btx, btz;
    if (world_bridge_target(b->x, b->y, yaw, 10.0f, &btx, &btz)) {
        besty = atan2f(btx - b->x, btz - b->y);
        best = 30;
    }
    c->ai_yaw += wrap_pi(besty - c->ai_yaw) * clampf(4 * dt, 0, 1);
    float err = wrap_pi(c->ai_yaw - yaw);
    float steer = clampf(err * 2.5f, -1, 1);
    float want = best < 10 ? 7.0f : 14.0f;
    /* close in, then brake and pull up alongside: match your speed, stop if you stop */
    if (c->police && g_chase_on) want = chase_d < 24.0f ? clampf((chase_d - 4.5f) * 1.6f, 0, 24) + g_chase_v : (best < 10 ? 13.0f : 30.0f);
    float fs = b->vx * cosf(b->angle) + b->vy * sinf(b->angle);
    /* don't run into the car in front */
    for (int j = 0; j < NCAR; j++) {
        if (j == i || !g_car[j].alive) continue;
        float dx = s_body[j].x - b->x, dz = s_body[j].y - b->y;
        float ahead = dx * sinf(yaw) + dz * cosf(yaw), side = dx * cosf(yaw) - dz * sinf(yaw);
        /* queue only behind cars going our way; oncoming ones pass in their own lane */
        float same = cosf(yaw_of(&s_body[j]) - yaw);
        if (same > 0.3f && ahead > 0 && ahead < 9 + fs * 0.6f && fabsf(side) < 2.2f && !(c->police && g_chase_on)) want = 0;
    }
#ifdef MOTE_HOST
    if (getenv("GT6_AIDBG") && i == atoi(getenv("GT6_AIDBG"))) {
        static int fr; if (++fr % 30 == 0) {
            int blk = -1;
            for (int j = 0; j < NCAR; j++) {
                if (j == i || !g_car[j].alive) continue;
                float dx = s_body[j].x - b->x, dz = s_body[j].y - b->y;
                float ahead = dx * sinf(yaw) + dz * cosf(yaw), side = dx * cosf(yaw) - dz * sinf(yaw);
                if (cosf(yaw_of(&s_body[j]) - yaw) > 0.3f && ahead > 0 && ahead < 9 + fs * 0.6f && fabsf(side) < 2.2f) blk = j;
            }
            fprintf(stderr, "AI%d pos (%.1f %.1f) best %.1f yaw %.2f besty %.2f want %.1f fs %.1f blk %d (%s)\n", i, b->x / TILE, b->y / TILE, best, yaw, besty, want, fs, blk,
                    blk >= 0 ? (g_car[blk].driver == DRV_AI ? "ai" : "other") : ""), (void)0;
        }
    }
#endif
    /* stuck against something (a wall, a parked car): back off with opposite lock */
    if (c->ai_state == 1) {
        c->ai_t -= dt;
        drive(i, -0.8f, 0, -steer, dt);
        if (c->ai_t <= 0) c->ai_state = 0;
        return;
    }
    if (want > 1 && fabsf(fs) < 0.6f) c->ai_t += dt; else c->ai_t = 0;
    if (c->ai_t > 1.0f) { c->ai_state = 1; c->ai_t = 1.4f; return; }
    drive(i, fs < want ? (c->police && g_chase_on ? 1.0f : 0.7f) : 0.0f, fs > want + 2 ? 0.6f : 0.0f, steer, dt);
}

/* respawn a traffic car somewhere on the road, out of sight of the player */
static int find_road_spot(float px, float pz, float rmin, float rmax, float *ox, float *oz, float *oyaw, uint32_t seed) {
    for (int tries = 0; tries < 40; tries++) {
        uint32_t h = hash2((int)seed + tries * 31, tries * 17 + 3);
        float a = (h & 1023) / 1023.0f * 6.2832f;
        float r = rmin + ((h >> 10) & 1023) / 1023.0f * (rmax - rmin);
        float x = px + sinf(a) * r, z = pz + cosf(a) * r;
        int t = tile_world(x, z);
        if (t != T_ROAD && t != T_BRIDGE) continue;
        /* face along the road: the longest run of the 8 directions */
        float best = -1, by = 0;
        for (int k = 0; k < 8; k++) {
            float y = k * 0.785f;
            float run = road_run(x, z, sinf(y), cosf(y), 30.0f);
            if (run > best) { best = run; by = y; }
        }
        x = floorf(x / TILE) * TILE + TILE * 0.5f; z = floorf(z / TILE) * TILE + TILE * 0.5f;
        *ox = x; *oz = z; *oyaw = by;
        return 1;
    }
    return 0;
}

/* which way does the road run here? (the longest of eight directions) */
float vehicles_road_heading(float x, float z) {
    float best = -1, by = 0;
    for (int k = 0; k < 8; k++) {
        float y = k * 0.785f;
        float run = road_run(x, z, sinf(y), cosf(y), 30.0f);
        if (run > best) { best = run; by = y; }
    }
    return by;
}

static uint32_t s_seed = 12345;
void vehicles_init(void) {
    memset(g_car, 0, sizeof g_car);
    s_world.gx = s_world.gy = 0;
    s_world.iterations = 6;
}

int vehicles_spawn_traffic(float px, float pz, float rmin, float rmax) {
    for (int i = 1; i < NCAR - 3; i++) {
        if (g_car[i].alive) continue;
        float x, z, y;
        s_seed = s_seed * 1103515245u + 12345u;
        if (!find_road_spot(px, pz, rmin, rmax, &x, &z, &y, s_seed)) return 0;
        int model = vehicles_civilian_model(s_seed >> 16);
        if (vehicles_police_count() == 0 && ((s_seed >> 20) % 9) == 0) {   /* a patrol car now and then */
            car_spawn(i, CM_CRUISER, x, z, y, DRV_AI); g_car[i].police = 1; return 1;
        }
        car_spawn(i, model, x, z, y, DRV_AI);
        return 1;
    }
    return 0;
}

/* a parked car at the kerb: a road tile beside the pavement, along the road */
int vehicles_spawn_parked(float px, float pz, float rmin, float rmax) {
    for (int i = 1; i < NCAR - 3; i++) {
        if (g_car[i].alive) continue;
        for (int tries = 0; tries < 30; tries++) {
            s_seed = s_seed * 1103515245u + 12345u;
            float a = (s_seed & 1023) / 1023.0f * 6.2832f, r = rmin + ((s_seed >> 10) & 1023) / 1023.0f * (rmax - rmin);
            int tx = (int)((px + sinf(a) * r) / TILE), tz = (int)((pz + cosf(a) * r) / TILE);
            if (tile_at(tx, tz) != T_ROAD) continue;
            float yaw, ox = 0, oz = 0;
            if (tile_at(tx - 1, tz) == T_WALK && tile_at(tx, tz - 1) == T_ROAD && tile_at(tx, tz + 1) == T_ROAD) { yaw = 0; ox = -1.0f; }
            else if (tile_at(tx + 1, tz) == T_WALK && tile_at(tx, tz - 1) == T_ROAD && tile_at(tx, tz + 1) == T_ROAD) { yaw = 3.1416f; ox = 1.0f; }
            else if (tile_at(tx, tz - 1) == T_WALK && tile_at(tx - 1, tz) == T_ROAD && tile_at(tx + 1, tz) == T_ROAD) { yaw = 1.5708f; oz = -1.0f; }
            else if (tile_at(tx, tz + 1) == T_WALK && tile_at(tx - 1, tz) == T_ROAD && tile_at(tx + 1, tz) == T_ROAD) { yaw = -1.5708f; oz = 1.0f; }
            else continue;
            float x = (tx + 0.5f) * TILE + ox, z = (tz + 0.5f) * TILE + oz;
            int clash = 0;
            for (int j = 0; j < NCAR; j++)
                if (g_car[j].alive && (g_car[j].x - x) * (g_car[j].x - x) + (g_car[j].z - z) * (g_car[j].z - z) < 36) clash = 1;
            if (clash) continue;
            car_spawn(i, vehicles_civilian_model(s_seed >> 16), x, z, yaw, DRV_NONE);
            return 1;
        }
        return 0;
    }
    return 0;
}
/* unit 1: a cruiser; 2: a SWAT van (four stars); 3: an army jeep (five) */
int vehicles_spawn_police(float px, float pz, int unit) {
    for (int i = 1; i < NCAR - 3; i++) {
        if (g_car[i].alive) continue;
        float x, z, y;
        s_seed = s_seed * 1103515245u + 12345u;
        if (!find_road_spot(px, pz, 70, 110, &x, &z, &y, s_seed)) return 0;
        car_spawn(i, unit == 2 ? CM_SURFVAN : unit == 3 ? CM_KEYMASTER : CM_CRUISER, x, z, y, DRV_AI);
        Car *c = &g_car[i];
        c->police = unit;
        if (unit == 2) { c->paint = MOTE_RGB565(26, 28, 34); c->paint2 = MOTE_RGB565(26, 28, 34); c->hp = 22; }
        if (unit == 3) { c->paint = MOTE_RGB565(92, 104, 62); c->paint2 = MOTE_RGB565(70, 80, 50); c->hp = 26; }
        return 1;
    }
    return 0;
}
int vehicles_police_count(void) {
    int n = 0;
    for (int i = 0; i < NCAR; i++) if (g_car[i].alive && g_car[i].police && g_car[i].driver == DRV_AI) n++;
    return n;
}
int vehicles_count(int driver) {
    int n = 0;
    for (int i = 1; i < NCAR; i++) if (g_car[i].alive && g_car[i].driver == driver) n++;
    return n;
}

/* seats: cushion height and how far back, per model; the driver sits on the left */
static const float SEAT_Y[CM_COUNT] = { 0.42f, 0.34f, 0.42f, 0.72f, 0.68f, 0.46f, 0.6f, 0.4f, 0.44f, 0.5f, 0.9f, 0.95f, 1.75f };
static const float SEAT_Z[CM_COUNT] = { -0.35f, -0.45f, -0.3f, -0.1f, 0.0f, -0.15f, -0.2f, -0.2f, -0.15f, -0.4f, 0.9f, 1.0f, -0.4f };
Vec3 vehicles_seat(int car, int seat) {
    Car *c = &g_car[car];
    Mat3 m = basis_yaw(c->yaw);
    float side = seat == 0 ? -0.4f : 0.4f, back = 0;
    if (c->model == CM_JETSKI) { side = 0; back = seat ? -0.6f : 0.0f; }   /* one behind the other */
    if (c->model == CM_TANK) { side = seat ? 0.5f : 0.45f; back = seat ? -0.9f : 0.0f; }   /* out of the hatches */
    if (c->air) { m3_rotate_local(&m, 0, -c->pitch); m3_rotate_local(&m, 2, c->roll); }
    float gy = vehicles_base_y(car);
    float sz = SEAT_Z[c->model] + back;
    Vec3 o = v3_add(v3_add(v3_scale(m.r[0], side), v3_scale(m.r[1], SEAT_Y[c->model])), v3_scale(m.r[2], sz));
    return v3(c->x + o.x, gy + o.y, c->z + o.z);
}
int vehicles_open_top(int car) { int m = g_car[car].model; return m == CM_BAYSIDE || m == CM_JETSKI || m == CM_DUNE || m == CM_TANK; }
int vehicles_civilian_model(uint32_t r) {
    static const uint8_t CIV[9] = { CM_BAYSIDE, CM_STINGER, CM_GULFSTREAM, CM_KEYMASTER, CM_SHRIMPER, CM_BREEZE, CM_CABBIE, CM_DUNE, CM_SURFVAN };
    return CIV[r % 9];
}

int vehicles_nearest(float x, float z, float r) {
    int best = -1; float bd = r * r;
    for (int i = 0; i < NCAR; i++) {
        Car *c = &g_car[i];
        if (!c->alive || c->sink > 0 || c->wreck) continue;
        float d = (c->x - x) * (c->x - x) + (c->z - z) * (c->z - z);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

/* ---- guns */
int vehicles_pick(float x, float z, float yaw, float range, float cone, int skip) {
    int best = -1; float bs = 1e9f;
    float fx = sinf(yaw), fz = cosf(yaw), cc = cosf(cone);
    for (int i = 0; i < NCAR; i++) {
        Car *c = &g_car[i];
        if (!c->alive || c->wreck || c->sunk || i == skip) continue;
        float dx = c->x - x, dz = c->z - z, d = sqrtf(dx * dx + dz * dz);
        if (d > range || d < 0.5f) continue;
        float k = (dx * fx + dz * fz) / d;
        if (k < cc) continue;
        float score = d * (2.0f - k) + 4.0f;         /* people first, at the same distance */
        if (score < bs) { bs = score; best = i; }
    }
    return best;
}
int vehicles_hit_on_ray(float x, float z, float dx, float dz, float range, int skip, float *at) {
    int best = -1; float bt = range;
    for (int i = 0; i < NCAR; i++) {
        Car *c = &g_car[i];
        if (!c->alive || c->sunk || i == skip) continue;
        float rx = c->x - x, rz = c->z - z, t = rx * dx + rz * dz;
        if (t < 0 || t - 1.2f > bt) continue;
        float px = rx - dx * t, pz = rz - dz * t;
        if (px * px + pz * pz < 1.1f * 1.1f) { float tt = t - 0.9f; if (tt < 0) tt = 0; if (tt < bt) { bt = tt; best = i; } }
    }
    *at = bt;
    return best;
}
int vehicles_damage(int i, float dmg) {
    Car *c = &g_car[i];
    if (!c->alive || c->wreck) return 0;
    c->hp -= dmg;
    if (c->hp > 0) return 0;
    /* boom: the driver's gone, the car's a burning shell */
    c->wreck = 1; c->burn = 7.0f; c->police = 0;
    if (c->driver == DRV_AI) c->driver = DRV_NONE;
    c->paint = MOTE_RGB565(46, 40, 44); c->paint2 = MOTE_RGB565(30, 28, 30);
    MoteBody2D *b = &s_body[i];
    b->vx *= 0.2f; b->vy *= 0.2f;
    return 1;
}

void vehicles_update(float dt, int pc, float thr, float brk, float steer, float fx, float fz) {
    for (int i = 0; i < NCAR; i++) {
        if (!g_car[i].alive) { s_body[i].inv_mass = 0; s_body[i].x = 1e5f + i * 10; s_body[i].y = 1e5f; continue; }
        if (i == pc && g_car[i].model == CM_SKIPPER) fly(i, thr, brk, steer, g_fly_ud, dt);
        else if (i == pc) { drive(i, thr, brk, steer, dt); if (g_car[i].model == CM_TANK) tank_crush(i, dt); }
        else if (g_car[i].air) fly(i, 0, 0, 0, -0.3f, dt);               /* abandoned in the air: it glides down */
        else if (g_car[i].driver == DRV_AI) traffic_ai(i, dt);
        else drive(i, 0, 0.4f, 0, dt);                           /* parked: handbrake on */
    }
    /* statics around the player (in a car or on foot) */
    float px = fx, pz = fz;
    int ns = world_statics(px, pz, 40.0f, &s_body[NCAR], NSTAT);
#ifdef MOTE_HOST
    if (getenv("GT6_PHYSDBG")) {
        static int fr; if (++fr % 60 == 0) {
            for (int k = 0; k < NCAR + ns; k++) {
                MoteBody2D *q = &s_body[k];
                float dx = q->x - s_body[0].x, dz = q->y - s_body[0].y;
                if (k != 0 && dx * dx + dz * dz < 64 && (k >= NCAR || g_car[k].alive))
                    fprintf(stderr, "near body %d %s at (%.1f %.1f) d %.1f shape %d h %.1f %.1f ang %.2f\n", k, k < NCAR ? "car" : "static",
                            q->x, q->y, sqrtf(dx * dx + dz * dz), q->shape, q->hx, q->hy, q->angle);
            }
            fprintf(stderr, "car0 (%.1f %.1f) ang %.2f v (%.1f %.1f)\n", s_body[0].x, s_body[0].y, s_body[0].angle, s_body[0].vx, s_body[0].vy);
        }
    }
#endif
    if (g_api->phys2d_step) g_api->phys2d_step(&s_world, s_body, NCAR + ns, dt);
    for (int i = 0; i < NCAR; i++) {
        Car *c = &g_car[i];
        if (!c->alive || c->air) continue;
        MoteBody2D *b = &s_body[i];
        c->x = b->x; c->z = b->y; c->yaw = yaw_of(b);
        c->speed = b->vx * cosf(b->angle) + b->vy * sinf(b->angle);
        c->wheel_spin += c->speed / 0.38f * dt;
        if (c->burn > 0) c->burn -= dt;
        /* water: drive into the sea and the car bogs down, then sinks */
        int t = tile_world(c->x, c->z);
        if (c->model == CM_JETSKI) {
            /* a jet ski lives on the water: on land it grinds to a halt */
            if (t != T_DEEP && t != T_SHALLOW && t != T_BRIDGE) { float k = clampf(5 * dt, 0, 1); b->vx *= 1 - k; b->vy *= 1 - k; b->avel *= 1 - k; }
        } else if ((t == T_DEEP || t == T_SHALLOW) && world_height(c->x, c->z) < 0.5f) {
            c->wet += dt;
            float k = clampf(2.5f * dt, 0, 1);
            b->vx *= 1 - k; b->vy *= 1 - k; b->avel *= 1 - k;
            if (c->wet > 0.5f) c->sink += dt;
            if (c->sink > 1.6f) {
                c->sunk = 1;
                if (i != pc) c->alive = 0;
            }
        } else if (c->sink == 0) c->wet = 0;
        /* traffic that falls far behind is recycled ahead, out of sight */
        if (i != pc && c->driver != DRV_PLAYER && !c->keep) {
            float dx = c->x - px, dz = c->z - pz;
            if (dx * dx + dz * dz > 150.0f * 150.0f) c->alive = 0;
        }
    }
}

void vehicles_draw(Vec3 cam, Vec3 fwd) {
    int nfull = 0;
    for (int i = 0; i < NCAR; i++) {
        Car *c = &g_car[i];
        if (!c->alive) continue;
        float dx = c->x - cam.x, dz = c->z - cam.z;
        if (dx * fwd.x + dz * fwd.z < -6) continue;
        float d2 = dx * dx + dz * dz;
        if (d2 > 110.0f * 110.0f) continue;
        /* detail: the full model for your car and the nearest couple, a coarse one
         * to 45 m, a two-box shape beyond */
        int lod = (c->driver == DRV_PLAYER || (d2 < 16.0f * 16.0f && nfull < 2)) ? 0 : d2 < 45.0f * 45.0f ? 1 : 2;
        if (lod == 0 && c->driver != DRV_PLAYER) nfull++;
        Mat3 m = basis_yaw(c->yaw);
        const Handling *h = &HAND[c->model];
        /* ride the ground: height at the centre, pitch from the front and back axles */
        float gy = vehicles_base_y(i);
        if (c->wet > 0 && c->sink < 1.2f) world_splash(v3(c->x, 0.1f, c->z), fmodf(c->wet * 1.4f, 1.0f));
        if (c->model == CM_JETSKI) {
            /* bob on the swell, and throw spray behind when moving */
            gy += 0.06f * sinf(g_api->micros() * 3e-6f + i);
            float sp = fabsf(c->speed);
            if (sp > 2) for (int k = 0; k < 3; k++) {
                float t2 = fmodf(g_api->micros() * 2e-6f + k * 0.33f, 1.0f);
                world_glow(v3(c->x - m.r[2].x * (1.6f + t2 * 3), 0.2f + t2 * 0.6f * (1 - t2) * 4, c->z - m.r[2].z * (1.6f + t2 * 3)), 6, 0.9f + sp * 0.04f);
            }
        }
        if (lod == 2 && c->model == CM_SKIPPER) {
            world_block(v3(c->x, gy + 1.2f, c->z), m, 0.6f, 3.6f, 0.5f, c->paint);
            world_block(v3(c->x + m.r[2].x * 0.9f, gy + 2.1f, c->z + m.r[2].z * 0.9f), m, 5.4f, 0.7f, 0.06f, c->paint);
            continue;
        }
        if (lod == 2) {
            uint16_t body = c->paint, glass = MOTE_RGB565(60, 70, 96);
            world_block(v3(c->x, gy + 0.25f, c->z), m, h->hw, h->hl, 0.55f, body);
            world_block(v3(c->x - m.r[2].x * 0.3f, gy + 0.8f, c->z - m.r[2].z * 0.3f), m, h->hw * 0.82f, h->hl * 0.45f, 0.42f, glass);
            continue;
        }
        float yf = world_height(c->x + m.r[2].x * 1.5f, c->z + m.r[2].z * 1.5f);
        float yb = world_height(c->x - m.r[2].x * 1.5f, c->z - m.r[2].z * 1.5f);
        if (c->air) { m3_rotate_local(&m, 0, -c->pitch); m3_rotate_local(&m, 2, c->roll); }
        else if (fabsf(yf - yb) < 1.2f) m3_rotate_local(&m, 0, -atan2f(yf - yb, 3.0f));
        if (g_test == 6 && i != 0) continue;
        if (!c->air || c->alt - world_height(c->x, c->z) < 30)
        world_shadow(v3(c->x, world_height(c->x, c->z), c->z), v3_scale(v3(m.r[0].x, 0, m.r[0].z), (c->model == CM_SKIPPER ? 2.0f : h->hw) * 1.12f), v3_scale(v3_norm(v3(m.r[2].x, 0, m.r[2].z)), h->hl * 1.04f));
        const MoteRig *rig = lod == 0 ? RIG[c->model] : RIG_LO[c->model];
        /* a driver at the wheel of traffic near you (your own car's people are the couple's) */
        if (c->driver == DRV_AI && lod <= 1 && d2 < 35.0f * 35.0f) {
            static const uint8_t DRIVERS[8] = { 0, 4, 5, 6, 9, 11, 3, 1 };
            int look = c->look ? c->look - 1 : c->police == 2 ? 12 : c->police == 3 ? 13 : c->police ? 8 : DRIVERS[hash2(i * 7, (int)c->paint) & 7];
            int through = !vehicles_open_top(i) && g_cam_tilt < 0.45f;
            if (vehicles_open_top(i) || through) peds_draw_seated(look, vehicles_seat(i, 0), c->yaw, cam, through);
        }
        MoteRigLocal loc[8];
        mote_rig_eval(rig, 0, loc);
        MoteQuat roll = mote_quat_axis(v3(1, 0, 0), c->wheel_spin);
        MoteQuat st = mote_quat_axis(v3(0, 1, 0), c->steer_vis);
        loc[4].rot = mote_quat_mul(st, roll); loc[5].rot = mote_quat_mul(st, roll);
        loc[6].rot = roll; loc[7].rot = roll;
        if (c->model == CM_SKIPPER) {
            /* the prop spins about the nose; the wheels stay put */
            loc[4].rot = mote_quat_axis(v3(0, 0, 1), c->wheel_spin);
            loc[5].rot = mote_quat_axis(v3(1, 0, 0), 0); loc[6].rot = loc[5].rot; loc[7].rot = loc[5].rot;
        }
        uint16_t pal[8] = { c->paint, c->paint, c->paint2, 0, 0, 0, 0, 0 };
        mote_rig_draw_locals_palette(g_api, rig, loc, v3(c->x, gy, c->z), m, 1.0f, pal);
        if (c->police && g_chase_on && c->driver == DRV_AI && d2 > 6.0f * 6.0f) {   /* (right by the camera the glows fill the screen) */
            /* the light bar: red and blue, flashing */
            int ph = ((int)(g_api->micros() / 150000)) & 1;
            Vec3 o = v3(c->x, gy + 1.55f, c->z);
            world_glow(v3_add(o, v3_add(v3_scale(m.r[0], 0.3f), v3_scale(m.r[2], -0.45f))), ph ? 4 : 2, ph ? 2.2f : 1.0f);
            world_glow(v3_add(o, v3_add(v3_scale(m.r[0], -0.3f), v3_scale(m.r[2], -0.45f))), ph ? 2 : 4, ph ? 1.0f : 2.2f);
        }
        if (world_night() > 0.5f) {
            /* headlights, tail lights, and the beam on the road ahead */
            Vec3 o = v3(c->x, gy, c->z);
            for (int sd = -1; sd <= 1; sd += 2) {
                Vec3 hl = v3_add(o, v3_add(v3_add(v3_scale(m.r[2], h->hl + 0.05f), v3_scale(m.r[0], sd * h->hw * 0.62f)), v3(0, 0.62f, 0)));
                Vec3 tl = v3_add(o, v3_add(v3_add(v3_scale(m.r[2], -h->hl - 0.05f), v3_scale(m.r[0], sd * h->hw * 0.62f)), v3(0, 0.68f, 0)));
                world_glow(hl, 0, 1.1f);
                world_glow(tl, 4, 0.8f);
            }
            if (dx * dx + dz * dz < 50.0f * 50.0f) {
                world_light_pool(v3_add(o, v3_add(v3_scale(m.r[2], h->hl), v3(0, 0.05f, 0))), m.r[2], 12.0f, 2.6f, 0);
                world_light_pool(v3_add(o, v3_add(v3_scale(m.r[2], -h->hl), v3(0, 0.05f, 0))), v3_scale(m.r[2], -1), 3.5f, 1.6f, 4);
            }
        }
    }
}
