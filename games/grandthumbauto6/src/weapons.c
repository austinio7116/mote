/*
 * Grand Thumb Auto VI — guns, on foot.
 *
 * Fists, a pistol, an SMG and a shotgun, after GrandThumbAuto's. LB fires
 * (hold for the SMG); A, with no car to get into, switches weapon. A soft
 * auto-aim picks whoever's in front of you, people before cars, and turns you
 * to face them. Shots knock people flat and send everyone near running; enough
 * of them blow a car up. Gunfire near the police, hitting someone, and above
 * all shooting at a cruiser, all bring stars.
 *
 * Guns and ammo turn up on the pavements like the cash does.
 */
#include <stdio.h>
#include <stdlib.h>
#include "play.h"
#include "fx.h"
#include "shoot.sfx.h"
#include "smg.sfx.h"
#include "shotgun.sfx.h"
#include "punch.sfx.h"
#include "boom.sfx.h"

enum { W_FIST, W_PISTOL, W_SMG, W_SHOTGUN, NW };
static const char *const WNAME[NW] = { "FISTS", "PISTOL", "SMG", "SHOTGUN" };
static const float W_CD[NW]     = { 0.35f, 0.28f, 0.09f, 0.75f };
static const int   W_PELLETS[NW] = { 0, 1, 1, 5 };
static const float W_SPREAD[NW] = { 0, 0.02f, 0.07f, 0.2f };
static const float W_RANGE[NW]  = { 1.7f, 32, 26, 15 };
static const float W_DMG[NW]    = { 0, 1.0f, 0.7f, 0.8f };
static const int   W_PICKUP[NW] = { 0, 36, 90, 18 };        /* rounds in a gun you find */

int g_weapon = W_PISTOL;
uint8_t g_wown = (1 << W_FIST) | (1 << W_PISTOL);
uint16_t g_ammo[4] = { 0, 36, 0, 0 };

static float s_cd, s_aim_t, s_heat_cd, s_name_t;
static int s_tgt_kind = -1, s_tgt;          /* 0 a person, 1 a car */
static float s_tgt_x, s_tgt_z;

/* ---- effects: flashes, sparks, smoke, explosions, tracers */
enum { FX_FLASH, FX_SPARK, FX_SMOKE, FX_DUST, FX_BOOM };
#define NFX 32
static struct { int kind; float x, y, z, t, life; } s_fx[NFX];
static void add_fx(int kind, float x, float y, float z, float life) {
    int best = 0; float bt = 1e9f;
    for (int i = 0; i < NFX; i++) {
        if (s_fx[i].t <= 0) { best = i; break; }
        if (s_fx[i].t < bt) { bt = s_fx[i].t; best = i; }
    }
    s_fx[best].kind = kind; s_fx[best].x = x; s_fx[best].y = y; s_fx[best].z = z; s_fx[best].t = life; s_fx[best].life = life;
}
#define NTR 8
static struct { float x0, z0, x1, z1, y, t; } s_tr[NTR];
static void add_tracer(float x0, float z0, float x1, float z1, float y) {
    for (int i = 0; i < NTR; i++) if (s_tr[i].t <= 0) {
        s_tr[i].x0 = x0; s_tr[i].z0 = z0; s_tr[i].x1 = x1; s_tr[i].z1 = z1; s_tr[i].y = y; s_tr[i].t = 0.07f; return;
    }
}

/* ---- pickups on the pavements: a gun (with its rounds) or an ammo box */
#define NWP 3
static struct { int alive, kind; float x, z; } s_wp[NWP];

static int cop_near(float x, float z, float r) {
    for (int i = 0; i < NCAR; i++)
        if (g_car[i].alive && g_car[i].police && !g_car[i].wreck) {
            float dx = g_car[i].x - x, dz = g_car[i].z - z;
            if (dx * dx + dz * dz < r * r) return 1;
        }
    return 0;
}
/* stars from gunfire: shooting in the street brings one, hitting people two;
 * shooting at the police (and blowing them up) keeps it climbing */
static void heat_at_least(int n) { if (g_wanted < n) crime(n - g_wanted); }
static void heat_cops(void) {
    if (s_heat_cd > 0) return;
    if (g_wanted < 5) crime(1);
    s_heat_cd = 3.0f;
}

static void blow_up(int i) {
    Car *c = &g_car[i];
    float y = world_height(c->x, c->z);
    add_fx(FX_BOOM, c->x, y + 1.2f, c->z, 0.7f);
    add_fx(FX_SMOKE, c->x, y + 2.0f, c->z, 1.6f);
    play_sfx(&boom_sfx, 0.9f);
    if (g_api->rumble) g_api->rumble(0.8f, 300);
    peds_blast(c->x, c->z, 5.0f);
    peds_panic(c->x, c->z, 30.0f);
    if (g_onfoot) {
        float dx = g_fx - c->x, dz = g_fz - c->z, d = sqrtf(dx * dx + dz * dz);
        if (d < 7.0f) player_hurt(70.0f * (1.0f - d / 7.0f));
    }
    /* the blast catches cars parked alongside */
    for (int k = 0; k < NCAR; k++) {
        if (k == i || !g_car[k].alive || g_car[k].wreck) continue;
        float dx = g_car[k].x - c->x, dz = g_car[k].z - c->z;
        if (dx * dx + dz * dz < 4.5f * 4.5f && vehicles_damage(k, 6.0f)) blow_up(k);
    }
}

/* whoever's in front: people first (they're what you're likely aiming at) */
static void find_target(void) {
    int w = g_weapon;
    float range = W_RANGE[w] > 3 ? W_RANGE[w] : 2.5f;
    float tx, tz;
    s_tgt_kind = -1;
    int p = peds_pick(g_fx, g_fz, g_fyaw, range, 0.45f, &tx, &tz);
    if (p >= 0) { s_tgt_kind = 0; s_tgt = p; s_tgt_x = tx; s_tgt_z = tz; }
    if (w == W_FIST) return;
    int c = vehicles_pick(g_fx, g_fz, g_fyaw, range, 0.35f, g_pc);      /* not your own ride */
    if (c >= 0) {
        float dx = g_car[c].x - g_fx, dz = g_car[c].z - g_fz;
        float dp = p >= 0 ? (tx - g_fx) * (tx - g_fx) + (tz - g_fz) * (tz - g_fz) : 1e9f;
        if (dx * dx + dz * dz + 16 < dp) { s_tgt_kind = 1; s_tgt = c; s_tgt_x = g_car[c].x; s_tgt_z = g_car[c].z; }
    }
}

static void fire(void) {
    int w = g_weapon;
    if (w == W_FIST) {
        s_cd = W_CD[w]; s_aim_t = 0.3f;
        play_sfx(&punch_sfx, 0.7f);
        if (s_tgt_kind == 0) {
            float dx = s_tgt_x - g_fx, dz = s_tgt_z - g_fz, d = sqrtf(dx * dx + dz * dz) + 0.01f;
            if (d < 1.9f) {
                peds_damage(s_tgt, 1.0f, dx / d * 0.6f, dz / d * 0.6f);
                add_fx(FX_DUST, s_tgt_x, world_height(s_tgt_x, s_tgt_z) + 1.1f, s_tgt_z, 0.3f);
                couple_event(EV_HIT_PED);
                if (cop_near(g_fx, g_fz, 35)) heat_at_least(1);
            }
        }
        return;
    }
    if (g_ammo[w] == 0) {
        say("OUT OF AMMO", 1.0f, MOTE_RGB565(255, 200, 120));
        s_cd = 0.4f;
        return;
    }
    g_ammo[w]--;
    s_cd = W_CD[w]; s_aim_t = 0.9f;
    play_sfx(w == W_SHOTGUN ? &shotgun_sfx : w == W_SMG ? &smg_sfx : &shoot_sfx, 0.8f);
    /* face what you're shooting at */
    if (s_tgt_kind >= 0) g_fyaw = atan2f(s_tgt_x - g_fx, s_tgt_z - g_fz);
    float gy = world_height(g_fx, g_fz) + 1.15f;
    /* the muzzle: out at the gun hand, to the right, where the camera behind can see it */
    float mx = g_fx + sinf(g_fyaw) * 0.9f + cosf(g_fyaw) * 0.3f, mz = g_fz + cosf(g_fyaw) * 0.9f - sinf(g_fyaw) * 0.3f;
    add_fx(FX_FLASH, mx, gy, mz, 0.06f);
    peds_panic(g_fx, g_fz, 22.0f);
    if (cop_near(g_fx, g_fz, 45)) heat_at_least(1);
    static uint32_t rng = 0x51A7u;
    for (int k = 0; k < W_PELLETS[w]; k++) {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        float a = g_fyaw + ((rng & 1023) / 511.5f - 1.0f) * W_SPREAD[w];
        float dx = sinf(a), dz = cosf(a), range = W_RANGE[w];
        /* walls stop it */
        float wall = range;
        for (float t = 0.5f; t < range; t += 0.5f)
            if (tile_is_plot(tile_world(g_fx + dx * t, g_fz + dz * t))) { wall = t; break; }
        float tp, tc;
        int p = peds_hit_on_ray(g_fx, g_fz, dx, dz, wall, &tp);
        int c = vehicles_hit_on_ray(g_fx, g_fz, dx, dz, wall, -1, &tc);
        float end = wall;
        if (p >= 0 && (c < 0 || tp < tc)) {
            end = tp;
            peds_damage(p, W_DMG[w] * 1.25f, dx, dz);
            add_fx(FX_DUST, g_fx + dx * tp, gy - 0.1f, g_fz + dz * tp, 0.35f);
            couple_event(EV_HIT_PED);
            heat_at_least(cop_near(g_fx, g_fz, 60) ? 2 : 1);
        } else if (c >= 0) {
            end = tc;
            add_fx(FX_SPARK, g_fx + dx * tc, gy - 0.3f, g_fz + dz * tc, 0.12f);
            if (g_car[c].police) { heat_at_least(2); heat_cops(); }
            if (g_car[c].driver == DRV_AI && !g_car[c].police) peds_panic(g_car[c].x, g_car[c].z, 8);
            int was_cop = g_car[c].police;
            if (vehicles_damage(c, W_DMG[w])) { blow_up(c); heat_at_least(2); if (was_cop) { s_heat_cd = 0; heat_cops(); } }
        } else if (wall < range) {
            add_fx(FX_SPARK, g_fx + dx * wall, gy, g_fz + dz * wall, 0.1f);
        }
        add_tracer(mx, mz, g_fx + dx * end, g_fz + dz * end, gy);
#ifdef MOTE_HOST
        if (getenv("GT6_GUNDBG")) fprintf(stderr, "shot %s at %.1f m\n", p >= 0 && (c < 0 || tp < tc) ? "PERSON" : c >= 0 ? (g_car[c].wreck ? "car BLEW UP" : "car") : wall < range ? "wall" : "nothing", end);
#endif
    }
}

void weapons_blow_up(int car) { blow_up(car); }

/* someone armed fires at you: the flash and the crack, and where it lands */
void combat_enemy_fire(float x, float z, float tx, float tz, float dmg, int hit) {
    float gy = world_height(x, z) + 1.2f;
    float dx = tx - x, dz = tz - z, d = sqrtf(dx * dx + dz * dz) + 1e-3f;
    add_fx(FX_FLASH, x + dx / d * 0.6f, gy, z + dz / d * 0.6f, 0.06f);
    float d2 = (x - g_cam.x) * (x - g_cam.x) + (z - g_cam.z) * (z - g_cam.z);
    if (d2 < 60 * 60) play_sfx(&shoot_sfx, 0.45f * (1 - sqrtf(d2) / 70));
    float mx = hit ? tx : tx + (dz / d) * 2.5f, mz = hit ? tz : tz - (dx / d) * 2.5f;
    add_tracer(x, z, mx, mz, gy);
    if (!hit) { add_fx(FX_DUST, mx, world_height(mx, mz) + 0.2f, mz, 0.25f); return; }
    if (g_onfoot) player_hurt(dmg);
    else {
        add_fx(FX_SPARK, mx, gy - 0.4f, mz, 0.12f);
        if (vehicles_damage(g_pc, dmg * 0.045f)) vehicles_queue_boom(g_pc);
    }
}
/* your partner fires: a flash at them, a tracer to the target */
void weapons_partner_shot(float x, float z, float tx, float tz) {
    float gy = world_height(x, z) + 1.2f;
    float dx = tx - x, dz = tz - z, d = sqrtf(dx * dx + dz * dz) + 1e-3f;
    add_fx(FX_FLASH, x + dx / d * 0.7f, gy, z + dz / d * 0.7f, 0.06f);
    add_tracer(x + dx / d * 0.7f, z + dz / d * 0.7f, tx, tz, gy);
    play_sfx(&shoot_sfx, 0.5f);
}

/* the tank's gun: a shell down the barrel to whatever it meets, and a blast there */
static void tank_fire(void) {
    Car *t = &g_car[g_pc];
    float dx = sinf(t->yaw), dz = cosf(t->yaw);
    float x0 = t->x + dx * 5.6f, z0 = t->z + dz * 5.6f, gy = world_height(t->x, t->z) + 2.0f;
    add_fx(FX_FLASH, x0, gy, z0, 0.12f);
    add_fx(FX_SMOKE, x0, gy, z0, 0.8f);
    play_sfx(&boom_sfx, 0.7f);
    if (g_api->rumble) g_api->rumble(0.6f, 150);
    float range = 70, wall = range;
    for (float s = 0.5f; s < range; s += 0.5f)
        if (tile_is_plot(tile_world(x0 + dx * s, z0 + dz * s))) { wall = s; break; }
    float tp, tc;
    int p = peds_hit_on_ray(x0, z0, dx, dz, wall, &tp);
    int c = vehicles_hit_on_ray(x0, z0, dx, dz, wall, g_pc, &tc);
    float end = wall;
    if (p >= 0 && (c < 0 || tp < tc)) end = tp; else if (c >= 0) end = tc;
    float ex = x0 + dx * end, ez = z0 + dz * end;
    add_fx(FX_BOOM, ex, world_height(ex, ez) + 1.2f, ez, 0.7f);
    add_fx(FX_SMOKE, ex, world_height(ex, ez) + 2.0f, ez, 1.6f);
    add_tracer(x0, z0, ex, ez, gy);
    peds_blast(ex, ez, 5.0f);
    if (g_onfoot && (g_fx - ex) * (g_fx - ex) + (g_fz - ez) * (g_fz - ez) < 36) player_hurt(60);
    peds_panic(ex, ez, 35.0f);
    for (int k = 0; k < NCAR; k++) {
        if (k == g_pc || !g_car[k].alive || g_car[k].wreck) continue;
        float rx = g_car[k].x - ex, rz = g_car[k].z - ez;
        if (rx * rx + rz * rz < 6.0f * 6.0f) {
            int cop = g_car[k].police;
            if (vehicles_damage(k, 40.0f)) { blow_up(k); if (cop) { s_heat_cd = 0; heat_cops(); } }
        }
    }
    heat_at_least(cop_near(t->x, t->z, 80) ? 3 : 2);
}

void weapons_next(void) {
    for (int k = 1; k <= NW; k++) {
        int w = (g_weapon + k) % NW;
        if ((g_wown >> w) & 1 && (w == W_FIST || g_ammo[w] > 0)) { g_weapon = w; break; }
    }
    s_name_t = 1.2f;
}

int weapons_pose(void) { return s_aim_t > 0 && g_weapon != W_FIST; }

void weapons_update(const MoteInput *in, float dt, int on_foot_controls) {
    if (s_cd > 0) s_cd -= dt;
    if (s_aim_t > 0) s_aim_t -= dt;
    if (s_heat_cd > 0) s_heat_cd -= dt;
    if (s_name_t > 0) s_name_t -= dt;
    for (int i = 0; i < NFX; i++) if (s_fx[i].t > 0) {
        s_fx[i].t -= dt;
        if (s_fx[i].kind == FX_SMOKE) s_fx[i].y += 1.6f * dt;
    }
    for (int i = 0; i < NTR; i++) if (s_tr[i].t > 0) s_tr[i].t -= dt;
    /* burning wrecks and badly shot-up cars smoke */
    static float smoke_t;
    smoke_t -= dt;
    if (smoke_t <= 0) {
        smoke_t = 0.25f;
        for (int i = 0; i < NCAR; i++) {
            Car *c = &g_car[i];
            if (!c->alive || (!(c->burn > 0) && !(c->hp < 4 && !c->wreck))) continue;
            float dx = c->x - g_fx, dz = c->z - g_fz;
            if (dx * dx + dz * dz > 60 * 60) continue;
            add_fx(FX_SMOKE, c->x + sinf(c->yaw) * 1.2f, world_height(c->x, c->z) + 1.0f, c->z + cosf(c->yaw) * 1.2f, 1.4f);
            if (c->burn > 0) add_fx(FX_FLASH, c->x, world_height(c->x, c->z) + 0.9f, c->z, 0.12f);
        }
    }
    /* pickups: spawn out of sight, collect on foot */
    float px = g_onfoot ? g_fx : g_car[g_pc].x, pz = g_onfoot ? g_fz : g_car[g_pc].z;
    for (int i = 0; i < NWP; i++) {
        if (!s_wp[i].alive) {
            uint32_t h = hash2((int)(g_time * 613) + i * 977, i * 53 + (int)px);
            if ((h & 63) != 0) continue;
            float a = (h >> 6 & 1023) / 1023.0f * 6.2832f, r = 40 + ((h >> 16) & 1023) / 1023.0f * 80;
            float x = px + sinf(a) * r, z = pz + cosf(a) * r;
            int t = tile_world(x, z);
            if (t != T_WALK && t != T_PLAZA && t != T_PARK && t != T_SAND) continue;
            s_wp[i].alive = 1; s_wp[i].x = x; s_wp[i].z = z;
            int k = (h >> 25) % 12;                 /* pistols, ammo and medkits common, the big guns rarer */
            s_wp[i].kind = k < 2 ? 0 : k < 4 ? 3 : k < 5 ? 1 : k < 6 ? 2 : k < 9 ? 4 : 5;
            continue;
        }
        float dx = s_wp[i].x - px, dz = s_wp[i].z - pz, d2 = dx * dx + dz * dz;
        if (d2 > 170.0f * 170.0f) { s_wp[i].alive = 0; continue; }
        if (g_onfoot && d2 < 1.5f * 1.5f) {
            int k = s_wp[i].kind;
            static char b[24];
            if (k == 4 || k == 5) {
                if (k == 4 ? g_hp >= 100 : g_armour >= 100) continue;          /* leave it for later */
                if (k == 4) { g_hp = g_hp + 50 > 100 ? 100 : g_hp + 50; snprintf(b, sizeof b, "HEALTH"); }
                else { g_armour = g_armour + 50 > 100 ? 100 : g_armour + 50; snprintf(b, sizeof b, "ARMOUR"); }
            } else if (k == 3) {
                /* ammo: for the gun in your hand, or the best one you've got */
                int w = g_weapon != W_FIST ? g_weapon : (g_wown & 8) ? W_SHOTGUN : (g_wown & 4) ? W_SMG : W_PISTOL;
                g_wown |= (uint8_t)(1 << w);
                g_ammo[w] += (uint16_t)(W_PICKUP[w] / 2 + 6);
                snprintf(b, sizeof b, "%s AMMO", WNAME[w]);
            } else {
                int w = k + 1;
                int had = (g_wown >> w) & 1;
                g_wown |= (uint8_t)(1 << w);
                g_ammo[w] += (uint16_t)W_PICKUP[w];
                if (!had || g_weapon == W_FIST) g_weapon = w;
                snprintf(b, sizeof b, "%s", WNAME[w]);
            }
            if (g_ammo[W_SMG] > 999) g_ammo[W_SMG] = 999;
            say(b, 1.2f, MOTE_RGB565(255, 214, 90));
            play_sfx(&punch_sfx, 0.4f);
            s_wp[i].alive = 0;
        }
    }
    if (!on_foot_controls) {
        s_tgt_kind = -1;
        if (!g_onfoot && g_car[g_pc].model == CM_TANK && s_cd <= 0 && mote_just_pressed(in, MOTE_BTN_LB)) { tank_fire(); s_cd = 1.1f; }
        return;
    }
    find_target();
    int held = mote_pressed(in, MOTE_BTN_LB);
    int auto_fire = g_weapon == W_SMG;
    if (s_cd <= 0 && (auto_fire ? held : mote_just_pressed(in, MOTE_BTN_LB))) fire();
}

void weapons_draw(Vec3 cam) {
    (void)cam;
    for (int i = 0; i < NFX; i++) {
        if (s_fx[i].t <= 0) continue;
        float k = s_fx[i].t / s_fx[i].life;
        Vec3 p = v3(s_fx[i].x, s_fx[i].y, s_fx[i].z);
        switch (s_fx[i].kind) {
        case FX_FLASH: g_api->scene_add_billboard(p, &fx_img, 0, 16, 16, 16, 0.6f, MOTE_BLEND_ADD); break;
        case FX_SPARK: g_api->scene_add_billboard(p, &fx_img, 16, 16, 16, 16, 0.45f, MOTE_BLEND_ADD); break;
        case FX_SMOKE: g_api->scene_add_billboard(p, &fx_img, 32, 16, 16, 16, 0.8f + (1 - k) * 1.4f, MOTE_BLEND_ALPHA); break;
        case FX_DUST:  g_api->scene_add_billboard(p, &fx_img, 48, 16, 16, 16, 0.5f + (1 - k) * 0.5f, MOTE_BLEND_ALPHA); break;
        case FX_BOOM:  g_api->scene_add_billboard(p, &fx_img, k > 0.5f ? 0 : 32, 32, 32, 32, 3.2f + (1 - k) * 1.5f, MOTE_BLEND_ADD); break;
        }
    }
    /* tracers: a few hot dots along the shot */
    for (int i = 0; i < NTR; i++) {
        if (s_tr[i].t <= 0) continue;
        for (int k = 1; k <= 5; k++) {
            float t = k / 6.0f;
            g_api->scene_add_billboard(v3(s_tr[i].x0 + (s_tr[i].x1 - s_tr[i].x0) * t, s_tr[i].y, s_tr[i].z0 + (s_tr[i].z1 - s_tr[i].z0) * t),
                                       &fx_img, 16, 16, 16, 16, 0.18f, MOTE_BLEND_ADD);
        }
    }
    for (int i = 0; i < NWP; i++) {
        if (!s_wp[i].alive) continue;
        float bob = 0.55f + 0.12f * sinf(g_time * 3 + i);
        Vec3 p = v3(s_wp[i].x, world_height(s_wp[i].x, s_wp[i].z) + bob, s_wp[i].z);
        int kd = s_wp[i].kind;
        g_api->scene_add_billboard(p, &fx_img, kd < 4 ? kd * 16 : (kd - 4) * 16, kd < 4 ? 0 : 80, 16, 16, 0.75f, MOTE_BLEND_NONE);
        world_glow(v3(s_wp[i].x, world_height(s_wp[i].x, s_wp[i].z) + 0.2f, s_wp[i].z), 7, 1.2f);
    }
}

/* the weapon in hand (bottom right on foot), and brackets round your target */
void weapons_hud(uint16_t *fb) {
    int w = g_weapon;
    if (w == W_FIST) mote_ftextc(g_api, fb, g_fmed, 104, 112, MOTE_RGB565(255, 236, 214), "FISTS");
    else {
        g_api->blit(fb, &fx_img, 108, 98, (w - 1) * 16, 64, 16, 16, 0, 0, 128);
        char b[8]; snprintf(b, sizeof b, "%d", g_ammo[w]);
        mote_ftextc(g_api, fb, g_fmed, 116, 114, g_ammo[w] ? MOTE_RGB565(255, 236, 214) : MOTE_RGB565(255, 90, 90), b);
    }
    if (s_name_t > 0) mote_ftextc(g_api, fb, g_fmed, 64, 78, MOTE_RGB565(255, 214, 90), WNAME[w]);
    if (s_tgt_kind < 0) return;
    float tx = s_tgt_x, tz = s_tgt_z;
    if (s_tgt_kind == 1) { tx = g_car[s_tgt].x; tz = g_car[s_tgt].z; }
    int sx, sy;
    if (!project(v3(tx, world_height(tx, tz) + (s_tgt_kind ? 0.8f : 1.1f), tz), &sx, &sy)) return;
    uint16_t col = s_tgt_kind ? MOTE_RGB565(255, 170, 60) : MOTE_RGB565(255, 70, 90);
    int r = s_tgt_kind ? 9 : 6;
    for (int k = 0; k < 3; k++) {
        int pts[4][2] = { { sx - r + k, sy - r }, { sx + r - k, sy - r }, { sx - r + k, sy + r }, { sx + r - k, sy + r } };
        for (int j = 0; j < 4; j++) {
            int x = pts[j][0], y = pts[j][1];
            if (x >= 0 && x < 128 && y >= 0 && y < 128) fb[y * 128 + x] = col;
        }
        int vp[4][2] = { { sx - r, sy - r + k }, { sx + r, sy - r + k }, { sx - r, sy + r - k }, { sx + r, sy + r - k } };
        for (int j = 0; j < 4; j++) {
            int x = vp[j][0], y = vp[j][1];
            if (x >= 0 && x < 128 && y >= 0 && y < 128) fb[y * 128 + x] = col;
        }
    }
}
