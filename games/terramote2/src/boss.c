/* The demons. The host thinks for them; what a demon does to somebody is decided on the machine of the one it
 * happens to, from the demon's place, its side and its POSE. The pose number (0-15) is the picture shown, it goes to the
 * friend with every enemy message, and a change of pose starts what is thrown: both see the same, no messages more. */
#include "terra.h"
#include <math.h>
#include <string.h>
#define MOTE_BLIT_HFLIP MOTE_SPR_HFLIP
#include "howler.h"
#include "demon_fx.h"
#include "herald.h"
#include "grasper.h"
#include "viper.h"
#include "ground_arms.h"
#include "ground_fire.h"
#include "crescent.h"

typedef struct { const char *name, *shortname; int16_t hp; uint8_t hw, hh; const MoteImage *img; } BossDef;
static const BossDef k_boss[] = {
    { NM_HOWLER, "HOWLER", 1500, 12, 23, &howler_img },
    { NM_HERALD, "HERALD", 1150, 18, 22, &herald_img },
    { NM_GRASPER, "GRASPER", 2300, 18, 26, &grasper_img },
    { NM_VIPER, "VIPER", 2300, 16, 26, &viper_img },
};
int boss_index(uint8_t kind) { return kind == E_HOWLER ? 0 : kind == E_HERALD ? 1 : kind == E_GRASPER ? 2 : kind == E_VIPER ? 3 : -1; }
uint8_t boss_kind(int i) { static const uint8_t K[4] = { E_HOWLER, E_HERALD, E_GRASPER, E_VIPER }; return K[i & 3]; }
const char *boss_name(uint8_t kind) { int i = boss_index(kind); return i < 0 ? "" : k_boss[i].name; }
const char *boss_short(uint8_t kind) { int i = boss_index(kind); return i < 0 ? "" : k_boss[i].shortname; }

float g_shake;                           /* the picture trembles: seconds left */

/* --------------------------------------------------- what is thrown ---------- */
enum { HZ_NONE, HZ_WAVE, HZ_CHAIN, HZ_BONE, HZ_ARM, HZ_CRESC, HZ_MARK, HZ_FIRE };
typedef struct { uint8_t kind, hit; int8_t dir, back; float x, y, x0, t; } Haz;
#define MAX_HAZ 14
static Haz s_hz[MAX_HAZ];
static float s_pull_t; static int8_t s_pull_d; static float s_pull_x;       /* the hook holds me and pulls */
static Haz *haz_new(int kind, float x, float y, int dir) {
    for (int i = 0; i < MAX_HAZ; i++) if (!s_hz[i].kind) { s_hz[i] = (Haz){ (uint8_t)kind, 0, (int8_t)dir, 0, x, y, x, 0 }; return &s_hz[i]; }
    return 0;
}
void boss_reset(void) { memset(s_hz, 0, sizeof s_hz); s_pull_t = 0; g_shake = 0; }
/* the top of the ground near y at a pixel column, or -1: at most `up` above and `dn` below */
static int ground_near(int x, int y, int up, int dn) {
    if (world_solid_px(x, y - up)) return -1;
    for (int q = y - up + 1; q <= y + dn; q++) if (world_solid_px(x, q)) return world_top_px(x, q);
    return -1;
}
static int touch_me(float x, float y, float hw, float hh) { return fabsf(x - g_pl.x) < hw + 4 && fabsf(y - (g_pl.y - 8)) < hh + 7; }
static void hurt_me(int dmg, float fromx) { player_damage(dmg, (g_pl.x > fromx ? 1 : -1) * 130.0f); }

#define BONE_WARN 0.75f
#define FIRE_WARN 0.8f
static float bone_y(const Haz *h) { float t = h->t - BONE_WARN, y0 = h->y - 118; if (y0 < h->x0) y0 = h->x0; return y0 + 120 * t + 420 * t * t; }
void haz_tick(float dt) {
    for (int i = 0; i < MAX_HAZ; i++) {
        Haz *h = &s_hz[i]; if (!h->kind) continue;
        h->t += dt;
        if (h->kind == HZ_WAVE) {                                  /* runs along the ground, both ways: jump over it */
            h->x += h->dir * 105.0f * dt;
            int g = ground_near((int)h->x, (int)h->y, 14, 14);
            if (g < 0 || h->t > 1.0f) { h->kind = HZ_NONE; continue; }
            h->y = g;
            if ((mote_rand() & 3) == 0) part_burst(h->x, h->y - 4, rgb(255, 150, 40), 1, 30);
            if (fabsf(h->x - g_pl.x) < 8 && g_pl.y > h->y - 9 && g_pl.y < h->y + 6) hurt_me(14, h->x - h->dir * 9);
        } else if (h->kind == HZ_BONE) {                           /* a shadow on the ground, then a bone out of the sky; whatever is overhead catches it */
            if (h->t < 0) continue;
            if (!h->hit) { h->hit = 1; h->x0 = h->y; if (world_solid_px((int)h->x, (int)h->y)) { h->kind = HZ_NONE; continue; } int q = (int)h->y; while (q < (int)h->x0 + 190 && !world_solid_px((int)h->x, q)) q++; h->y = q; }
            if (h->t > BONE_WARN) {
                float y = bone_y(h);
                if (fabsf(h->x - g_pl.x) < 9 && y > g_pl.y - 20 && y < g_pl.y + 6 && g_state == GS_PLAY) hurt_me(16, h->x);
                if (y >= h->y) { part_burst(h->x, h->y - 2, rgb(224, 208, 168), 8, 70); audio_sfx_at(SFX_DIG_STONE, 0.7f, (int)h->x, (int)h->y); h->kind = HZ_NONE; }
            }
        } else if (h->kind == HZ_ARM) {                            /* light on the ground, then an arm */
            if (h->t > 0.7f && !h->hit) { h->hit = 1; part_burst(h->x, h->y, rgb(110, 96, 100), 8, 90); audio_sfx_at(SFX_SWING, 0.8f, (int)h->x, (int)h->y); }
            if (h->t > 0.72f && h->t < 1.05f && fabsf(h->x - g_pl.x) < 10 && g_pl.y > h->y - 34 && g_pl.y < h->y + 8 && g_state == GS_PLAY) hurt_me(22, h->x);
            if (h->t > 1.3f) h->kind = HZ_NONE;
        } else if (h->kind == HZ_CRESC) {                          /* flies low and level: jump over it */
            h->x += h->dir * (70.0f + 150.0f * h->t) * dt; if ((mote_rand() & 3) == 0) part_burst(h->x, h->y, GLOW(rgb(255, 150, 40)), 1, 20);
            if (h->t > 1.05f || world_solid_px((int)h->x, (int)h->y - 6)) { part_burst(h->x, h->y, GLOW(rgb(255, 150, 40)), 6, 50); h->kind = HZ_NONE; continue; }
            if (fabsf(h->x - g_pl.x) < 10 && g_pl.y > h->y - 6 && g_pl.y < h->y + 22 && g_state == GS_PLAY) hurt_me(20, h->x - h->dir * 9);
        } else if (h->kind == HZ_MARK) { if (h->t > 2.0f) h->kind = HZ_NONE;
        } else if (h->kind == HZ_FIRE) {                           /* embers, then a fire that burns for a while */
            if (h->t > FIRE_WARN && !h->hit) { h->hit = 1; audio_sfx_at(SFX_SHOOT, 0.5f, (int)h->x, (int)h->y); }
            if (h->t > FIRE_WARN + 0.1f && h->t < 3.0f && fabsf(h->x - g_pl.x) < 9 && g_pl.y > h->y - 12 && g_pl.y < h->y + 6 && g_state == GS_PLAY) hurt_me(15, h->x);
            if (h->t > 3.2f) h->kind = HZ_NONE;
        } else {                                                   /* a hook on a chain, straight ahead: jump it, or put a block in its way */
            if (!h->back) {
                for (int k = 0; k < 4 && !h->back; k++) {
                    h->x += h->dir * 230.0f * dt / 4;
                    if (world_solid_px((int)h->x, (int)h->y)) { h->back = 1; part_burst(h->x, h->y, rgb(200, 190, 170), 6, 50); audio_sfx(SFX_DIG_STONE, 0.7f); }
                    if (fabsf(h->x - h->x0) > 104) h->back = 1;
                    if (fabsf(h->x - g_pl.x) < 6 && h->y > g_pl.y - 17 && h->y < g_pl.y + 1 && g_pl.iframes <= 0) {
                        hurt_me(8, h->x); h->back = 1; g_pl.grap = 0;
                        s_pull_t = 0.65f; s_pull_d = (int8_t)-h->dir; s_pull_x = h->x0 + h->dir * 14; g_pl.vy = -40;
                    }
                }
            } else {
                h->x -= h->dir * 190.0f * dt;
                if ((h->x - h->x0) * h->dir < 4) h->kind = HZ_NONE;
            }
        }
    }
    if (s_pull_t > 0) {
        s_pull_t -= dt; g_pl.vx = s_pull_d * 150.0f;
        if ((s_pull_x - g_pl.x) * s_pull_d < 8 || g_state != GS_PLAY) { s_pull_t = 0; g_pl.vx = 0; }
    }
    if (g_shake > 0) g_shake -= dt;
}
void haz_draw(uint16_t *fb) {
    for (int i = 0; i < MAX_HAZ; i++) {
        const Haz *h = &s_hz[i]; if (!h->kind) continue;
        int x = (int)h->x - g_cam_x, y = (int)h->y - g_cam_y;
        if (h->kind == HZ_WAVE) {
            int f = h->t < 0.08f || h->t > 0.92f ? 0 : 1 + ((int)(h->t * 14) & 1);
            mote->blit(fb, &demon_fx_img, x - 8, y - 15, f * 16, 0, 16, 16, h->dir < 0 ? MOTE_BLIT_HFLIP : 0, 0, MOTE_FB_H);
        } else if (h->kind == HZ_BONE) {
            if (h->t < 0) continue;
            int s = h->t < BONE_WARN * 0.4f ? 0 : 16; if (h->t < BONE_WARN && ((int)(h->t * 16) & 1)) s = 32;
            mote->blit(fb, &demon_fx_img, x - 8, y - 5, 80 + s, 0, 16, 8, 0, 0, MOTE_FB_H);
            if (h->t > BONE_WARN) mote->blit(fb, &demon_fx_img, x - 8, (int)bone_y(h) - g_cam_y - 22, 128 + (h->dir > 0 ? 16 : 0), 0, 16, 24, h->dir < 0 ? MOTE_BLIT_HFLIP : 0, 0, MOTE_FB_H);
        } else if (h->kind == HZ_ARM) {
            int f = h->t < 0.55f ? 0 : h->t < 0.72f ? 1 : h->t < 0.95f ? 2 : h->t < 1.12f ? 3 : 1;
            if (f || (int)(h->t * 14) % 3) mote->blit(fb, &ground_arms_img, x - 12, y - 38, f * 24, 0, 24, 40, h->dir < 0 ? MOTE_BLIT_HFLIP : 0, 0, MOTE_FB_H);
        } else if (h->kind == HZ_CRESC) {
            mote->blit(fb, &crescent_img, x - 12, y - 9, ((int)(h->t * 14) & 1) * 24, 0, 24, 16, h->dir > 0 ? MOTE_BLIT_HFLIP : 0, 0, MOTE_FB_H);
        } else if (h->kind == HZ_MARK || h->kind == HZ_FIRE) {
            int f = h->kind == HZ_MARK || h->t < FIRE_WARN || h->t > 3.0f ? 0 : 1 + (int)(h->t * 11) % 3;
            mote->blit(fb, &ground_fire_img, x - 8, y - 23 + (f ? 0 : ((int)(h->t * 9) & 1)), f * 16, 0, 16, 24, 0, 0, MOTE_FB_H);
        } else {
            int x0 = (int)h->x0 - g_cam_x, n = (x - x0) * h->dir / 4;
            for (int k = 0; k < n; k++) mote->blit(fb, &demon_fx_img, x0 + h->dir * k * 4 - 2, y - 1 + (h->back ? 0 : ((k + (int)(h->t * 30)) % 6 == 0)), 64 + (k & 1) * 5, 0, 5, 3, 0, 0, MOTE_FB_H);
            mote->blit(fb, &demon_fx_img, x - (h->dir > 0 ? 6 : 8), y - 4, 48, 0, 14, 10, h->dir > 0 ? MOTE_BLIT_HFLIP : 0, 0, MOTE_FB_H);
        }
    }
}

/* ------------------------------------------------------ the Gaunt Howler ------
 * On the ground. It stalks, strikes with both claws when close, crouches and leaps on you from further off
 * (the ground bursts open to both sides where it lands), and howls for the running hands. Under half its life its chest
 * tears open: it is faster and throws a hooked chain that drags you to its claws. */
enum { S_RISE, S_WALK, S_CLAWUP, S_CLAW, S_CROUCH, S_AIR, S_LAND, S_HOWL, S_CHAINUP, S_CHAIN, S_SINK, S_DIE };
enum { H_WALK = 0, H_UP = 3, H_DOWN, H_CROUCH, H_LEAP, H_FORM2 = 7, H_CHAINUP = 14, H_CHAIN = 15 };
#define FEET(e) ((e)->y + ((e)->kind == E_HOWLER ? 23.0f : 31.0f))
static void go(Enemy *e, int st) { e->st = (uint8_t)st; e->t = 0; }
static void smoke(float x, float y, int n) { part_burst(x, y, rgb(60, 44, 66), n, 45); part_burst(x, y, rgb(168, 40, 8), n / 2, 35); }
/* a place on the ground beside somebody where it can stand; 0 = none */
static int rise_place(Enemy *e, float px, float py, int far) {
    for (int wide = 0; wide < 2; wide++) for (int k = 0; k < 24; k++) {          /* first on the same level, only then higher or lower */
        int s = (k & 1) ? -1 : 1; if (e->facing > 0) s = -s;
        int x = (int)px + s * (far + (k >> 1) * 5 - (k > 12 ? 60 : 0)); if (x < 24 || x > WCOLS * TILE - 24) continue;
        for (int dy = 0; dy < (wide ? 72 : 24); dy += 8) for (int m = -1; m <= 1; m += 2) {
            int y = (int)py - 1 + dy * m;
            if (!world_solid_px(x, y - 2) && !world_solid_px(x, y - 18) && world_solid_px(x, y + 8)) { e->x = x; e->y = world_top_px(x, y + 8) - 23.0f; return 1; }
        }
    }
    return 0;
}
static int hands(void) { int n = 0; for (int i = 0; i < MAX_ENEMIES; i++) n += g_en[i].kind == E_HAND; return n; }
static void howler_ai(Enemy *e, float dt) {
    float px, py; npc_nearest(e->x, e->y, &px, &py);
    float dx = px - e->x, ax = fabsf(dx), dy = py - FEET(e);
    int f2 = e->phase; float slow = e->slow_t > 0 ? 0.75f : 1.0f;
    e->t += dt;
    if (e->st != S_DIE && e->st != S_SINK && e->st != S_RISE && !IS_NIGHT()) { go(e, S_SINK); e->plan = 255; }
    switch (e->st) {
    case S_RISE:                                                    /* comes up out of the ground: a second to get ready */
        e->pose = e->t < 0.9f ? H_CROUCH : H_UP;
        if ((mote_rand() & 1) && e->t < 1.0f) smoke(e->x + mote_randf(-16, 16), FEET(e), 2);
        if (e->t > 1.5f) go(e, S_WALK);
        break;
    case S_WALK: {
        if (ax > 6) e->facing = dx > 0 ? 1 : -1;
        float sp = (f2 ? 42.0f : 32.0f) * slow, x0 = e->x;
        if (ax > 20) {
            float nx = e->x + e->facing * sp * dt; int g = ground_near((int)nx + e->facing * 6, (int)FEET(e), 17, 17);
            if (g >= 0) { e->x = nx; e->y += mote_clampf(g - FEET(e), -90 * dt, 160 * dt); }
        }
        if (e->x == x0 && ax > 26) e->stuck += dt; else if (e->stuck > 0) e->stuck -= dt * 0.5f;
        if (!world_solid_px((int)e->x - 6, (int)FEET(e) + 3) && !world_solid_px((int)e->x + 6, (int)FEET(e) + 3)) { e->vx = 0; e->vy = 0; go(e, S_AIR); break; }
        e->walk += sp * dt;
        { static const uint8_t W[4] = { 1, 0, 2, 0 }; e->pose = W[(int)(e->walk / 8) & 3]; }
        float wait = f2 ? 0.75f : 1.15f;
        if (ax > 250 || e->stuck > 2.6f || fabsf(dy) > 110) { e->stuck = 0; e->plan |= 128; go(e, S_SINK); break; }
        if (e->t < (f2 ? 0.5f : 0.65f)) break;
        if (ax < 38 && fabsf(dy) < 36) {      /* two blows with the claws, then something else: a leap or the howl; torn open, it springs back to throw its chain */
            int n = ++e->blows % 6;
            if (n == 3) { e->back = (uint8_t)f2; go(e, S_CROUCH); } else if (n == 0) go(e, hands() < 2 ? S_HOWL : S_CROUCH); else go(e, S_CLAWUP);
            break;
        }
        if (e->t < wait) break;
        if (e->x == x0 && ax < 26 && dy < -30) { go(e, S_CROUCH); break; }        /* somebody stands overhead */
        int k = e->plan++ % 5;                                      /* always in the same order: it can be learnt */
        if ((k == 1 || k == 4 || (fabsf(dy) > 30 && ax < 80 && k != 0)) && hands() < 2) go(e, S_HOWL);
        else if (f2 && (k == 0 || k == 3) && ax < 104 && fabsf(dy) < 14) go(e, S_CHAINUP);
        else go(e, S_CROUCH);
        break;
    }
    case S_CLAWUP: e->pose = H_UP; if (ax > 6 && e->t < 0.2f) e->facing = dx > 0 ? 1 : -1; if (e->t > (f2 ? 0.68f : 0.8f)) go(e, S_CLAW); break;
    case S_CLAW:   e->pose = H_DOWN; if (e->t > (f2 ? 0.8f : 1.0f)) go(e, S_WALK); break;        /* and then it is open for a moment */
    case S_CROUCH:
        e->pose = H_CROUCH; if (ax > 6) e->facing = dx > 0 ? 1 : -1;
        if (e->t > (f2 ? 0.5f : 0.62f)) {
            float h = mote_clampf(40.0f - (dy < 0 ? dy : 0), 40, 120), vy = sqrtf(2 * 620.0f * h), T = 2 * vy / 620.0f;
            e->vy = -vy; e->vx = (e->back ? -e->facing * 95.0f : mote_clampf(dx / T, -175, 175)) * slow; go(e, S_AIR); npc_roar(0.45f);
        }
        break;
    case S_AIR: {
        e->pose = H_LEAP; e->vy += 620.0f * dt; if (e->vy > 330) e->vy = 330;
        float nx = e->x + e->vx * dt; int sd = e->vx > 0 ? 9 : -9;
        if (e->vy > 0 && world_solid_px((int)nx + sd, (int)FEET(e) - 6) && world_solid_px((int)nx + sd, (int)FEET(e) - 20)) e->vx = 0; else e->x = nx;
        float f0 = FEET(e), f1 = f0 + e->vy * dt;
        if (e->vy > 0) for (int y = (int)f0; y <= (int)f1 + 1; y++) {
            int a = world_solid_px((int)e->x - 6, y) && !world_solid_px((int)e->x - 6, y - 5), b = world_solid_px((int)e->x + 6, y) && !world_solid_px((int)e->x + 6, y - 5);
            if (a || b) { e->y = world_top_px((int)e->x + (a ? -6 : 6), y) - 23.0f; int hard = e->t > 0.3f; e->vx = e->vy = 0; if (hard && fabsf(py - FEET(e)) > 30 && fabsf(px - e->x) < 60) e->stuck += 2.7f; go(e, hard ? S_LAND : S_WALK); return; }
        }
        e->y += e->vy * dt;
        if (e->t > 3.0f || e->y > WORLD_H - 40) { e->plan |= 128; go(e, S_SINK); e->t = 0.7f; }
        break;
    }
    case S_LAND: e->pose = H_CROUCH; if (e->t > (e->back ? 0.45f : f2 ? 0.8f : 1.05f)) { int b = e->back; e->back = 0; go(e, b && ax > 40 && ax < 118 && fabsf(dy) < 14 ? S_CHAINUP : S_WALK); } break;      /* the time to strike back */
    case S_HOWL:
        e->pose = H_UP;
        if (e->t > 0.55f && e->t - dt <= 0.55f) {
            npc_roar(1.0f);
            for (int s = -1; s <= 1; s += 2) if (hands() < 3) {
                float hx = e->x + s * 46, hy = FEET(e); if (fabsf(dy) > 30) { hx = px + s * 40; hy = py; }       /* cannot get at you: they come up where you are */
                int g = ground_near((int)hx, (int)hy, 22, 30); if (g >= 0) { npc_spawn_at(E_HAND, hx, g - 9.0f); smoke(hx, g, 10); }
            }
        }
        if (e->t > 1.1f) go(e, S_WALK);
        break;
    case S_CHAINUP: e->pose = H_CHAINUP; if (e->t < 0.3f && ax > 6) e->facing = dx > 0 ? 1 : -1; if (e->t > 0.7f) go(e, ax < 40 ? S_CLAWUP : S_CHAIN); break;     /* too near for the chain: the claws, with their own warning */
    case S_CHAIN:   e->pose = H_CHAIN; if (e->t > 0.95f) { if (ax < 44) go(e, S_CLAWUP); else go(e, S_WALK); } break;
    case S_SINK:
        e->pose = H_CROUCH; if (mote_rand() & 1) smoke(e->x + mote_randf(-16, 16), FEET(e), 2);
        if (e->t > 0.9f) {
            if (!IS_NIGHT()) { npc_boss_leaves(e); return; }
            e->plan &= 127; e->vx = e->vy = 0;
            if (rise_place(e, px, py, 62)) go(e, S_RISE); else e->t = 0.5f;
        }
        break;
    case S_DIE:
        e->pose = ((int)(e->t * 9) & 1) ? H_UP : H_CROUCH;
        if (mote_rand() % 3 == 0) { part_burst(e->x + mote_randf(-14, 14), e->y + mote_randf(-22, 22), rgb(255, 160, 50), 5, 70); g_shake = 0.1f; }
        if (e->t > 1.5f) { npc_boss_dead(e); return; }
        break;
    }
    if (f2 && e->pose < H_FORM2) e->pose += H_FORM2;
}
#include "herald.inc"
#include "grasper.inc"
#include "viper.inc"
int boss_buried(const Enemy *e) { return e->vis < 40 || (e->kind == E_GRASPER && (e->pose == P_FIVE || e->pose == P_FIVE + P_FORM2)); }      /* most of it is under the ground, or behind its rift: nothing hits it, it hits nobody */
void boss_ai(Enemy *e, float dt) { (e->kind == E_HERALD ? herald_ai : e->kind == E_GRASPER ? grasper_ai : e->kind == E_VIPER ? viper_ai : howler_ai)(e, dt); }
/* on both machines, after the thinking: a new pose starts what belongs to it; is somebody hit? */
void boss_show(Enemy *e, float dt) {
    int b = boss_index(e->kind); if (b < 0) return;
    int p = e->pose, q = p >= H_FORM2 && p < H_CHAINUP ? p - H_FORM2 : p, o = e->pose0, w = o >= H_FORM2 && o < H_CHAINUP ? o - H_FORM2 : o;
    if (e->kind != E_HOWLER) {
        int ch = p != o; if (ch) { e->pose0 = (uint8_t)p; e->pt = 0; }
        e->pt += dt; if (e->kind == E_HERALD) herald_show(e, q, ch); else if (e->kind == E_GRASPER) grasper_show(e, p, q, ch, dt); else viper_show(e, p, q, ch, dt);
        return;
    }
    if (p != o) {
        if (q == H_CROUCH && w == H_LEAP) {                          /* it has landed */
            haz_new(HZ_WAVE, e->x - 14, FEET(e), -1); haz_new(HZ_WAVE, e->x + 14, FEET(e), 1);
            part_burst(e->x - 12, FEET(e) - 2, rgb(150, 120, 100), 8, 90); part_burst(e->x + 12, FEET(e) - 2, rgb(150, 120, 100), 8, 90);
            g_shake = 0.28f; audio_sfx(SFX_DIG_STONE, 1.0f); audio_sfx(SFX_KILL, 0.6f); if (fabsf(e->x - g_pl.x) < 90) mote->rumble(0.6f, 160);
        }
        if (q == H_DOWN) audio_sfx(SFX_SWING, 1.0f);
        if (p == H_CHAIN) { haz_new(HZ_CHAIN, e->x + e->facing * 6, FEET(e) - 10, e->facing); audio_sfx(SFX_SHOOT, 0.9f); }
        e->pose0 = (uint8_t)p; e->pt = 0;
    }
    e->pt += dt;
    if (e->hp <= 0 || boss_buried(e) || g_state != GS_PLAY) return;
    if (q == H_DOWN && e->pt < 0.22f && touch_me(e->x + e->facing * 22, FEET(e) - 14, 15, 14)) hurt_me(26, e->x);      /* the claws */
    else if (q == H_LEAP && touch_me(e->x, e->y + 6, 13, 18)) hurt_me(24, e->x);
    else if (q != H_DOWN && q != H_CROUCH && touch_me(e->x, e->y + 4, 9, 18)) hurt_me(12, e->x);      /* bent down after a blow it does not hurt: whoever stands with their back to a cliff slips past */
}
void boss_draw(const Enemy *e) {
    int b = boss_index(e->kind), v = e->vis; if (b < 0 || v <= 0) return;
    int sh = (e->kind == E_HOWLER ? e->st == S_CLAWUP || e->st == S_HOWL : e->pose % 7 == P_WIND && e->pose < P_SPIT) ? ((int)(e->t * 30) & 1) : 0;                     /* it trembles before the blow */
    mote->scene2d_add(&(MoteSprite){ .img = k_boss[b].img, .x = (int16_t)(e->x - 32 + sh), .y = (int16_t)(FEET(e) + 1 - v), .fx = (uint16_t)(e->pose % 8 * 64), .fy = (uint16_t)(e->pose / 8 * 64),
        .fw = 64, .fh = (uint8_t)v, .layer = 9, .flags = e->facing < 0 ? 0 : MOTE_SPR_HFLIP });
}
const MoteImage *boss_cell(const Enemy *e, int *fx, int *fy, int *x, int *y, int *h) {
    *fx = e->pose % 8 * 64; *fy = e->pose / 8 * 64; *x = (int)e->x - 32; *y = (int)(FEET(e) + 1) - e->vis; *h = e->vis; return k_boss[boss_index(e->kind)].img;
}
/* lights for fx_light_update: 0 and 1 its maw and its back, then what is thrown; 0 = none, 1 fire, 2 a dim glow, 3 the light of a rift */
int boss_light(int k, float *x, float *y) {
    if (k >= 2) { const Haz *h = &s_hz[k - 2]; *x = h->x; *y = h->y - 5; return h->kind == HZ_WAVE || h->kind == HZ_CRESC || (h->kind == HZ_FIRE && h->t > FIRE_WARN) ? 1 : h->kind == HZ_ARM ? 3 : h->kind == HZ_MARK || h->kind == HZ_FIRE ? 2 : 0; }
    for (int i = 0; i < MAX_ENEMIES; i++) { const Enemy *e = &g_en[i]; if (!IS_BOSS(e->kind) || boss_buried(e)) continue;
        if (e->kind == E_GRASPER) { *x = e->x + (k ? -8 : 18) * e->facing; *y = e->y + (k ? -8 : 6); return 3; }
        *x = e->x + (k ? -10 : 12) * e->facing; *y = e->y + (k ? 2 : -4); return k ? 2 : 1; }
    return 0;
}
/* how much of it stands out of the ground, 0-64 */
void boss_vis(Enemy *e, int guest, float dt) {
    if (e->kind != E_HOWLER) { e->vis = 64; return; }
    if (guest) { int w = e->hidden ? 0 : 64; e->vis += (int8_t)mote_clampi(w - e->vis, -(int)(90 * dt) - 1, (int)(80 * dt) + 1); return; }
    e->vis = (int8_t)(e->st == S_RISE ? mote_clampi((int)(e->t * 72), 0, 64) : e->st == S_SINK ? mote_clampi(64 - (int)(e->t * 80), 0, 64) : e->st == S_DIE ? mote_clampi(64 - (int)((e->t - 0.7f) * 70), 4, 64) : 64);
}
void boss_begin(Enemy *e, float x, float y) {
    e->plan = 0; go(e, S_RISE); e->back = e->facing > 0;
    if (e->kind == E_HOWLER) { e->back = 0; rise_place(e, x, y, 62); }
    else if (e->kind == E_HERALD) { e->x = x + (e->back ? -120 : 120); e->y = y - 130; }
    else if (e->kind == E_GRASPER) { e->x = x + (e->back ? -36 : 36); e->y = y - 29; }
    else { e->x = x + (e->back ? -90 : 90); e->y = y + 60; }
    e->facing = e->x > x ? -1 : 1;
}
void boss_die(Enemy *e) { go(e, S_DIE); e->hp = 0; }
void boss_torn(Enemy *e) {
    if (e->kind == E_HERALD) { if (e->st == HE_HOVER || e->st == HE_STUCK) { e->blows = 1; go(e, HE_HOVER); } return; }
    if (e->kind == E_GRASPER) { if (e->st != S_RISE && e->st != S_SINK) go(e, GR_CLOSE); return; }
    if (e->kind == E_VIPER) { if (e->st == VI_SWEEP || e->st == VI_LOW) go(e, VI_FLY); return; }
    if (e->st != S_AIR && e->st != S_SINK && e->st != S_RISE) go(e, S_HOWL); }      /* the second form begins with the howl */
int  boss_dying(const Enemy *e) { return e->st == S_DIE; }
int  boss_going(const Enemy *e) { return e->st == S_SINK || (e->st == S_RISE && e->t < 0.5f); }
const BossDef *boss_def_(int i) { return &k_boss[i]; }
int boss_maxhp(uint8_t kind) { int i = boss_index(kind); return i < 0 ? 1 : k_boss[i].hp; }
