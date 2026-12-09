/*
 * Grand Thumb Auto VI — the people: pedestrians on the pavements, crowds on
 * the beaches, and the player on foot. All of them are billboard sprites from
 * peds.png (no triangles): the view (front, back, side) is picked from where
 * the camera is, the walk cycle from how far they've walked.
 */
#include "gt6.h"
#include <stdlib.h>
#include "peds.h"
#include "heroes.h"

#define NPED 56
#define NLOOK 12                    /* crowd looks: rows of peds.png */
/* night: the same sheets through a darkened copy of their palettes */
static uint16_t s_pal_peds[256], s_pal_heroes[256];
static MoteImage s_peds_night, s_heroes_night;
static void night_palette(const uint16_t *src, int n, uint16_t *dst) {
    for (int i = 0; i < n; i++) {
        uint16_t c = src[i];
        if (c == 0xF81F) { dst[i] = c; continue; }          /* the colour key stays the key */
        int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
        r = r * 46 / 100; g = g * 40 / 100; b = b * 66 / 100 + 2;
        if (b > 31) b = 31;
        dst[i] = (uint16_t)((r << 11) | (g << 5) | b);
    }
}
enum { PS_WALK, PS_STAND, PS_LIE, PS_FLEE, PS_DOWN, PS_FIGHT };
typedef struct {
    int   alive, look, state;
    float x, z, yaw, t, anim, vx, vz;
    uint8_t role, flash;             /* R_*: who they are; flash: frames of muzzle flash */
    float hp, cd;                    /* health; seconds to their next shot */
} Ped;
static Ped s_ped[NPED];
static uint32_t s_rng = 0x9E3779B9u;
static uint32_t rnd(void) { s_rng ^= s_rng << 13; s_rng ^= s_rng >> 17; s_rng ^= s_rng << 5; return s_rng; }
static float rndf(void) { return (rnd() & 0xFFFF) / 65535.0f; }
int g_peds_knocked;
static int s_kills[R_COUNT];

int ped_walkable(int t) {
    return t == T_WALK || t == T_PLAZA || t == T_PARK || t == T_SAND || t == T_GRASS || t == T_LOT || t == T_GOLF || t == T_DOCK;
}

void peds_init(void) {
    memset(s_ped, 0, sizeof s_ped);
    night_palette(peds_pal, (int)(sizeof peds_pal / sizeof peds_pal[0]), s_pal_peds);
    night_palette(heroes_pal, (int)(sizeof heroes_pal / sizeof heroes_pal[0]), s_pal_heroes);
    s_peds_night = peds_img; s_peds_night.palette = s_pal_peds;
    s_heroes_night = heroes_img; s_heroes_night.palette = s_pal_heroes;
}

/* a new person somewhere around (px, pz), on a pavement, square, park or beach */
static void spawn(Ped *p, float px, float pz, float rmin, float rmax) {
    for (int tries = 0; tries < 24; tries++) {
        float a = rndf() * 6.2832f, r = rmin + rndf() * (rmax - rmin);
        float x = px + sinf(a) * r, z = pz + cosf(a) * r;
        int t = tile_world(x, z);
        if (!ped_walkable(t)) continue;
        /* quieter in the suburbs and the countryside: busy downtown and on the sand */
        if ((t == T_GRASS || t == T_PARK || t == T_GOLF) && (rnd() & 3)) continue;
        memset(p, 0, sizeof *p);
        p->alive = 1; p->x = x; p->z = z;
        /* anyone but a cop; beachwear everywhere, more of it on the sand, suits downtown */
        static const uint8_t ANY[11] = { 0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11 }, BEACH[6] = { 1, 2, 3, 7, 9, 10 };
        p->look = ANY[rnd() % 11];
        if (t == T_SAND && (rnd() % 4)) p->look = BEACH[rnd() % 6];
        if (t == T_PLAZA && (rnd() % 3) == 0) p->look = 5;
        p->yaw = (rnd() & 3) * 1.5708f;
        if (t == T_SAND) {
            int k = rnd() % 10;
            p->state = k < 4 ? PS_LIE : k < 7 ? PS_STAND : PS_WALK;
        } else p->state = (rnd() % 8) ? PS_WALK : PS_STAND;
        p->t = 2 + rndf() * 6;
        return;
    }
}

/* ---- armed people: the police (by role), the army, a story's heavies.
 * They close in to shooting range, keep their distance, and fire when they
 * can see you. Cops only fight while you're wanted; after that they go home. */
static const float HP0[R_COUNT] = { 1.0f, 2.5f, 4.0f, 5.0f, 2.0f, 99.0f };
static const float DMG[R_COUNT] = { 0, 6.0f, 8.0f, 10.0f, 6.0f, 0 };
static const float RATE[R_COUNT] = { 0, 1.3f, 1.0f, 0.75f, 1.4f, 0 };
static int clear_shot(float x0, float z0, float x1, float z1) {
    float dx = x1 - x0, dz = z1 - z0, d = sqrtf(dx * dx + dz * dz);
    for (float t = 2.0f; t < d - 1.5f; t += 2.0f)
        if (tile_is_plot(tile_world(x0 + dx / d * t, z0 + dz / d * t))) return 0;
    return 1;
}
static void fight(Ped *p, float fx, float fz, float dt) {
    int cop = p->role == R_COP || p->role == R_SWAT || p->role == R_SOLDIER;
    if (p->flash) p->flash--;
    float dx = fx - p->x, dz = fz - p->z, d = sqrtf(dx * dx + dz * dz) + 1e-3f;
    if (cop && g_wanted == 0) {
        /* stood down: back to walking the beat, gone once you're out of sight */
        p->role = R_CIV; p->state = PS_WALK; p->t = 4;
        return;
    }
    p->state = PS_FIGHT;
    p->yaw = atan2f(dx, dz);
    float want = p->role == R_SOLDIER ? 12.0f : 10.0f;
    if (d > want) {
        /* close in, stepping round buildings */
        float sp = p->role == R_THUG ? 4.0f : 4.6f;
        float ux = dx / d, uz = dz / d;
        for (int k = 0; k < 3; k++) {
            float a = k == 0 ? 0 : k == 1 ? 0.9f : -0.9f;
            float vx = ux * cosf(a) - uz * sinf(a), vz = ux * sinf(a) + uz * cosf(a);
            int t = tile_world(p->x + vx * 1.2f, p->z + vz * 1.2f);
            if (tile_is_plot(t) || t == T_DEEP) continue;
            p->x += vx * sp * dt; p->z += vz * sp * dt; p->anim += sp * dt;
            break;
        }
    } else if (d < want - 4) {
        p->x -= dx / d * 2.0f * dt; p->z -= dz / d * 2.0f * dt; p->anim += 2.0f * dt;
    }
    p->cd -= dt;
    if (p->cd <= 0 && d < 34 && clear_shot(p->x, p->z, fx, fz)) {
        p->cd = RATE[p->role] * (0.8f + 0.5f * rndf());
        /* hit more often up close, less at range or when you're on the move */
        float chance = 0.5f * (1.0f - d / 40.0f);
        int hit = rndf() < chance;
        p->flash = 2;
        combat_enemy_fire(p->x, p->z, fx, fz, DMG[p->role], hit);
    }
}
int peds_spawn_role(int role, float x, float z) {
    /* a free slot, or the civilian furthest away */
    int best = -1; float bd = -1;
    for (int i = 0; i < NPED; i++) {
        Ped *p = &s_ped[i];
        if (!p->alive) { best = i; break; }
        if (p->role != R_CIV) continue;
        float d = (p->x - x) * (p->x - x) + (p->z - z) * (p->z - z);
        if (d > bd) { bd = d; best = i; }
    }
    if (best < 0) return -1;
    Ped *p = &s_ped[best];
    memset(p, 0, sizeof *p);
    static const uint8_t LOOK[R_COUNT] = { 0, 8, 12, 13, 4, 14 };
    static const uint8_t THUGS[4] = { 3, 4, 7, 14 };
    p->alive = 1; p->x = x; p->z = z; p->role = (uint8_t)role;
    p->look = role == R_THUG ? THUGS[rnd() & 3] : LOOK[role];
    p->hp = HP0[role]; p->cd = 0.6f + rndf(); p->state = role == R_NPC ? PS_STAND : PS_FIGHT; p->t = 1e9f;
    return best;
}
void peds_set_look(int i, int look) { if (i >= 0 && i < NPED) s_ped[i].look = look; }
void peds_place(int i, float x, float z, float yaw) { if (i >= 0 && i < NPED) { s_ped[i].x = x; s_ped[i].z = z; s_ped[i].yaw = yaw; } }
void peds_remove(int i) { if (i >= 0 && i < NPED) s_ped[i].alive = 0; }
int peds_alive(int i) { return i >= 0 && i < NPED && s_ped[i].alive && s_ped[i].state != PS_DOWN; }
int peds_count_role(int role) {
    int n = 0;
    for (int i = 0; i < NPED; i++) if (s_ped[i].alive && s_ped[i].role == role && s_ped[i].state != PS_DOWN) n++;
    return n;
}
int peds_kills(int role) { return s_kills[role]; }
void peds_clear_role(int role) { for (int i = 0; i < NPED; i++) if (s_ped[i].role == role) s_ped[i].alive = 0; }
float peds_hostile_nearest(float x, float z) {
    float bd = 1e9f;
    for (int i = 0; i < NPED; i++) {
        Ped *p = &s_ped[i];
        if (!p->alive || p->state != PS_FIGHT) continue;
        float d = (p->x - x) * (p->x - x) + (p->z - z) * (p->z - z);
        if (d < bd) bd = d;
    }
    return sqrtf(bd);
}
int peds_hostile_target(float x, float z, float range, float *tx, float *tz) {
    int best = -1; float bd = range * range;
    for (int i = 0; i < NPED; i++) {
        Ped *p = &s_ped[i];
        if (!p->alive || p->state != PS_FIGHT) continue;
        float d = (p->x - x) * (p->x - x) + (p->z - z) * (p->z - z);
        if (d < bd && clear_shot(x, z, p->x, p->z)) { bd = d; best = i; *tx = p->x; *tz = p->z; }
    }
    return best;
}

/* walking: carry on along the pavement; at the end, turn down another way */
static void walk(Ped *p, float speed, float dt) {
    float dx = sinf(p->yaw), dz = cosf(p->yaw);
    float nx = p->x + dx * (speed * dt + 1.2f), nz = p->z + dz * (speed * dt + 1.2f);
    if (!ped_walkable(tile_world(nx, nz))) {
        /* pick a new heading: left, right, or back the way we came */
        float opts[3] = { p->yaw + 1.5708f, p->yaw - 1.5708f, p->yaw + 3.1416f };
        int first = rnd() & 1;
        for (int k = 0; k < 3; k++) {
            float y = opts[k == 0 ? first : k == 1 ? 1 - first : 2];
            if (ped_walkable(tile_world(p->x + sinf(y) * 2.0f, p->z + cosf(y) * 2.0f))) { p->yaw = y; break; }
        }
        return;
    }
    p->x += dx * speed * dt; p->z += dz * speed * dt;
    p->anim += speed * dt;
}

void peds_update(float dt, float fx, float fz) {
    g_peds_knocked = 0;
    for (int i = 0; i < NPED; i++) {
        Ped *p = &s_ped[i];
        if (!p->alive) { if ((rnd() & 7) == 0) spawn(p, fx, fz, 16, 60); continue; }
        float ddx = p->x - fx, ddz = p->z - fz;
        if (ddx * ddx + ddz * ddz > (p->role == R_CIV ? 95.0f * 95.0f : 160.0f * 160.0f)) { p->alive = 0; continue; }
        if (p->role == R_NPC) { p->anim = 0; continue; }
        /* cars: get out of the way of a fast one, get knocked flat by one that hits */
        if (p->state != PS_DOWN && p->role != R_NPC) {
            for (int c = 0; c < NCAR; c++) {
                Car *k = &g_car[c];
                if (!k->alive || k->air) continue;
                float rx = p->x - k->x, rz = p->z - k->z;
                if (rx * rx + rz * rz > 144) continue;
                float sy = sinf(k->yaw), cy = cosf(k->yaw);
                float ahead = rx * sy + rz * cy, side = rx * cy - rz * sy;
                float spd = fabsf(k->speed);
                if (spd > 3.0f && fabsf(side) < 1.3f && fabsf(ahead) < 2.7f) {
                    p->state = PS_DOWN; p->t = 12;
                    p->vx = sy * k->speed * 0.7f + (side > 0 ? cy : -cy) * 2; p->vz = cy * k->speed * 0.7f - (side > 0 ? sy : -sy) * 2;
                    if (k->driver == DRV_PLAYER) g_peds_knocked++;
                    break;
                }
                if (spd > 6.0f && ahead > 0 && ahead < 14 && fabsf(side) < 4.0f && p->state != PS_FLEE && p->state != PS_LIE) {
                    p->state = PS_FLEE; p->t = 1.6f;
                    p->yaw = k->yaw + (side > 0 ? -1.5708f : 1.5708f);
                }
            }
        }
        p->t -= dt;
        if (p->role != R_CIV && p->role != R_NPC && p->state != PS_DOWN) { fight(p, fx, fz, dt); continue; }
        switch (p->state) {
        case PS_WALK:
            walk(p, 1.3f, dt);
            if (p->t < 0) { p->t = 2 + rndf() * 8; if ((rnd() & 7) == 0) { p->state = PS_STAND; p->t = 1 + rndf() * 3; } }
            break;
        case PS_STAND:
            if (p->t < 0) { p->state = PS_WALK; p->t = 3 + rndf() * 8; p->yaw += ((rnd() & 1) ? 1 : -1) * 1.5708f; }
            break;
        case PS_FLEE:
            walk(p, 4.0f, dt);
            if (p->t < 0) { p->state = PS_WALK; p->t = 3; }
            break;
        case PS_DOWN: {
            float k = clampf(3 * dt, 0, 1);
            p->x += p->vx * dt; p->z += p->vz * dt;
            p->vx -= p->vx * k; p->vz -= p->vz * k;
            if (p->t < 0) p->alive = 0;
            break; }
        default: break;
        }
    }
}

/* which of the four views (front, back, facing left, facing right) shows,
 * from where the camera is */
static int view_of(float x, float z, float yaw, Vec3 cam) {
    float rel = wrap_pi(yaw - atan2f(x - cam.x, z - cam.z));
    if (fabsf(rel) < 0.785f) return 1;                      /* walking away: their back */
    if (fabsf(rel) > 2.356f) return 0;                      /* towards us: their front */
    return rel > 0 ? 3 : 2;
}

/* draw one person. Looks 0..11 are the crowd (peds.png, two walk frames);
 * 100 and 101 are Dex and Roxy (heroes.png, four walk frames). */
void peds_draw_one(int look, float x, float z, float yaw, float anim, int lying, Vec3 cam) {
    float gy = world_height(x, z);
    int night = world_night() > 0.55f;
    int hero = look >= 100;
    const MoteImage *img = hero ? (night ? &s_heroes_night : &heroes_img) : (night ? &s_peds_night : &peds_img);
    int row = hero ? look - 100 : look;
    int cw = hero ? 32 : 24, ch = hero ? 64 : 48;          /* cell size */
    if (lying == 1 || lying == 2) {
        /* lying 1: sunbathing (on a towel if they've brought one); 2: knocked flat */
        int lx = hero ? cw * 36 : cw * 8 + (lying == 2 ? ch : 0);
        g_api->scene_add_billboard(v3(x, gy + 0.95f, z), img, lx, row * ch, ch, ch, 1.9f, MOTE_BLEND_NONE);
        return;
    }
    int view = view_of(x, z, yaw, cam);
    int cell;
    if (hero) {
        /* the heroes' sheet, per view: 4 walk frames, 4 run frames, aiming */
        if (lying == POSE_AIM) cell = view * 9 + 8;
        else if (lying == POSE_RUN) cell = view * 9 + 4 + ((int)(anim * 1.6f)) % 4;
        else cell = view * 9 + ((int)(anim * 3.2f)) % 4;
    } else cell = view * 2 + ((int)(anim * 1.6f)) % 2;
    g_api->scene_add_billboard(v3(x, gy + 0.95f, z), img, cell * cw, row * ch, cw, ch, 1.9f, MOTE_BLEND_NONE);
}

/* someone sitting in a car: head and body to the waist, at a seat position.
 * Seen through the windows: the sprite's single depth sample is pulled a little
 * toward the camera (and scaled up to match), so it wins against the glass of
 * the car it's in but still hides behind anything nearer. */
void peds_draw_seated(int look, Vec3 p, float yaw, Vec3 cam, int through_glass) {
    int night = world_night() > 0.55f;
    int hero = look >= 100;
    const MoteImage *img = hero ? (night ? &s_heroes_night : &heroes_img) : (night ? &s_peds_night : &peds_img);
    int row = hero ? look - 100 : look;
    int view = view_of(p.x, p.z, yaw, cam);
    int frames = hero ? 9 : 2;
    int cw = hero ? 32 : 24, ch = hero ? 64 : 48, top = hero ? 34 : 26;
    float h = (float)top / ch * 1.9f;                        /* head and body to the waist */
    Vec3 c = v3(p.x, p.y + h * 0.5f, p.z);
    if (through_glass) {
        Vec3 d = v3_sub(cam, c);
        float l = v3_len(d);
        float k = 1.6f < l - 0.5f ? 1.6f : l - 0.5f;
        if (k > 0) { c = v3_add(c, v3_scale(d, k / l)); h *= (l - k) / l; }
    }
    g_api->scene_add_billboard(c, img, (view * frames) * cw, row * ch, cw, top, h, MOTE_BLEND_NONE);
}

void peds_draw(Vec3 cam, Vec3 fwd) {
    for (int i = 0; i < NPED; i++) {
        Ped *p = &s_ped[i];
        if (!p->alive) continue;
        float dx = p->x - cam.x, dz = p->z - cam.z;
        if (dx * fwd.x + dz * fwd.z < -2) continue;
        if (dx * dx + dz * dz > 80.0f * 80.0f || dx * dx + dz * dz < 2.5f * 2.5f) continue;
        peds_draw_one(p->look, p->x, p->z, p->yaw, p->anim, p->state == PS_LIE ? 1 : p->state == PS_DOWN ? 2 : 0, cam);
    }
}

/* ---- guns: who's in your sights, being shot, everyone running for it */
int peds_pick(float x, float z, float yaw, float range, float cone, float *tx, float *tz) {
    int best = -1; float bs = 1e9f;
    float fx = sinf(yaw), fz = cosf(yaw), cc = cosf(cone);
    for (int i = 0; i < NPED; i++) {
        Ped *p = &s_ped[i];
        if (!p->alive || p->state == PS_DOWN) continue;
        float dx = p->x - x, dz = p->z - z, d = sqrtf(dx * dx + dz * dz);
        if (d > range || d < 0.3f) continue;
        float c = (dx * fx + dz * fz) / d;
        if (c < cc) continue;
        float score = d * (2.0f - c);              /* near and straight ahead wins */
        if (p->state == PS_FIGHT) score *= 0.35f;  /* anyone shooting at you comes first */
        if (score < bs) { bs = score; best = i; *tx = p->x; *tz = p->z; }
    }
    return best;
}
int peds_hit_on_ray(float x, float z, float dx, float dz, float range, float *at) {
    int best = -1; float bt = range;
    for (int i = 0; i < NPED; i++) {
        Ped *p = &s_ped[i];
        if (!p->alive || p->state == PS_DOWN) continue;
        float rx = p->x - x, rz = p->z - z, t = rx * dx + rz * dz;
        if (t < 0 || t > bt) continue;
        float px = rx - dx * t, pz = rz - dz * t;
        if (px * px + pz * pz < 0.45f * 0.45f) { bt = t; best = i; }
    }
    *at = bt;
    return best;
}
void peds_shot(int i, float dx, float dz) {
    Ped *p = &s_ped[i];
    if (p->state != PS_DOWN && p->role < R_COUNT) s_kills[p->role]++;
    p->state = PS_DOWN; p->t = 14;
    p->vx = dx * 3.0f; p->vz = dz * 3.0f;
}
int peds_damage(int i, float dmg, float dx, float dz) {
    Ped *p = &s_ped[i];
    if (!p->alive || p->state == PS_DOWN) return 0;
    if (p->role == R_NPC) return 0;                    /* the story's people don't go down */
    if (p->hp <= 0) p->hp = HP0[p->role];
    p->hp -= dmg;
    if (p->hp > 0) { if (p->role == R_CIV) { p->state = PS_FLEE; p->t = 3; } return 0; }
    peds_shot(i, dx, dz);
    return 1;
}
void peds_panic(float x, float z, float r) {
    for (int i = 0; i < NPED; i++) {
        Ped *p = &s_ped[i];
        if (!p->alive || p->state == PS_DOWN || p->role != R_CIV) continue;
        float dx = p->x - x, dz = p->z - z;
        if (dx * dx + dz * dz > r * r) continue;
        p->state = PS_FLEE; p->t = 3.0f + rndf() * 2;
        p->yaw = atan2f(dx, dz) + (rndf() - 0.5f) * 0.8f;
    }
}
void peds_blast(float x, float z, float r) {
    for (int i = 0; i < NPED; i++) {
        Ped *p = &s_ped[i];
        if (!p->alive || p->state == PS_DOWN || p->role == R_NPC) continue;
        float dx = p->x - x, dz = p->z - z, d = sqrtf(dx * dx + dz * dz) + 0.01f;
        if (d < r) peds_shot(i, dx / d * 2, dz / d * 2);
    }
}

/* the nearest standing person within r of a point (for later: talking, mugging) */
int peds_near(float x, float z, float r) {
    int best = -1; float bd = r * r;
    for (int i = 0; i < NPED; i++) {
        Ped *p = &s_ped[i];
        if (!p->alive || p->state == PS_DOWN) continue;
        float d = (p->x - x) * (p->x - x) + (p->z - z) * (p->z - z);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
