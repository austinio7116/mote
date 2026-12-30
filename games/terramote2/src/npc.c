/* TerraMote — enemies, boss, drops, projectiles, spawning. */
#include "terra.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Enemy animation clips — authored in anims/<name>.anims, editable in Studio's
 * Anim tab, driven here by a MoteAnimPlayer per enemy (like the player). */
#include "crescent.h"
#include "drops.h"             /* small pictures of what lies on the ground */
#include "slime.anim.h"        /* slime_sheet · slime_idle / slime_jump */
#include "slime_blue.anim.h"
#include "slime_lava.anim.h"
#include "zombie.anim.h"       /* zombie_sheet · zombie_walk */
#include "skeleton.anim.h"     /* skeleton_sheet · skeleton_walk */
#include "eye.anim.h"          /* eye_sheet · eye_fly */
#include "bat.anim.h"          /* bat_sheet · bat_fly */
#include "hand.anim.h"         /* hand_sheet · hand_run */
#include "skull.anim.h"
#include "lump.anim.h"
#include "snake.anim.h"
#include "slime_sand.anim.h"   /* slime_sand_sheet · slime_sand_idle / _jump */
#include "hornet.anim.h"       /* hornet_sheet · hornet_fly */
#include "crawler.anim.h"      /* crawler_sheet · crawler_walk */
#include "eater.anim.h"        /* eater_sheet · eater_fly */
#include "wraith.anim.h"       /* wraith_sheet · wraith_drift */

Enemy g_en[MAX_ENEMIES];
Drop  g_drops[MAX_DROPS];
Proj  g_proj[MAX_PROJ];

typedef struct {
    const MoteImage *img;
    uint8_t fw, fh;        /* frame size */
    uint8_t hw, hh;        /* half-extent hitbox (from center) */
    int16_t hp;
    uint8_t dmg;
    uint8_t coins;
    uint8_t foot;          /* the picture ends this far below the middle; 0 = the middle is the middle */
} EnemyDef;
#define EN_TOP(d) ((d)->foot ? (d)->fh - (d)->foot : (d)->fh / 2)

static const EnemyDef k_edef[E_COUNT] = {
    /*                     fw  fh hw hh  hp  dmg coins foot */
    [E_SLIME_GREEN] = { 0, 20, 16, 6, 4, 14, 6, 1, 6 },
    [E_SLIME_BLUE]  = { 0, 20, 16, 6, 4, 26, 8, 2, 6 },
    [E_SLIME_LAVA]  = { 0, 20, 16, 6, 4, 45, 14, 3, 6 },
    [E_ZOMBIE]      = { 0, 16, 20, 4, 7, 46, 13, 3, 8 },
    [E_EYE]         = { 0, 24, 18, 6, 6, 40, 16, 3 },           /* the grave crow */
    [E_BAT]         = { 0, 20, 14, 5, 3, 16, 11, 2 },
    [E_SKELETON]    = { 0, 16, 20, 4, 7, 70, 18, 5, 8 },
    [E_HOWLER]      = { 0, 28, 46, 12, 23, 1500, 0, 40 },       /* the numbers of the demons are in boss.c */
    [E_SLIME_SAND]  = { 0, 20, 16, 6, 4, 20,  7, 2, 6 },        /* desert hopper */
    [E_HORNET]      = { 0, 20, 16, 6, 4, 18, 10, 2 },           /* fast day darter */
    [E_CRAWLER]     = { 0, 20, 14, 6, 5, 34, 12, 3, 6 },        /* cave beetle, fast walker */
    [E_EATER]       = { 0, 22, 20, 6, 5, 36, 13, 3 },           /* rib maw of the violet land */
    [E_WRAITH]      = { 0, 20, 22, 6, 7, 58, 20, 6 },           /* deep/night phantom, phases */
    [E_HERALD]      = { 0, 64, 64, 18, 22, 1300, 0, 60 },
    [E_SKULL]       = { 0, 24, 24, 6, 6, 14, 13, 1 },           /* a burning skull, flies after you */
    [E_GRASPER]     = { 0, 64, 64, 18, 26, 2000, 0, 70 },
    [E_LUMP]        = { 0, 24, 24, 7, 8, 34, 18, 2, 10 },       /* a lump of the Grasper, drags itself along */
    [E_VIPER]       = { 0, 64, 64, 16, 26, 2600, 0, 90 },
    [E_SNAKE]       = { 0, 24, 24, 7, 6, 44, 16, 2 },           /* the Viper's brood */
    [E_HAND]        = { 0, 24, 24, 7, 8, 16, 9, 1, 9 },         /* runs for the Howler */
};
static const MoteAnimSheet *edef_sheet(uint8_t kind) {
    switch (kind) {
    case E_SLIME_GREEN: return &slime_sheet;
    case E_SLIME_BLUE:  return &slime_blue_sheet;
    case E_SLIME_LAVA:  return &slime_lava_sheet;
    case E_ZOMBIE:      return &zombie_sheet;
    case E_EYE:         return &eye_sheet;
    case E_BAT:         return &bat_sheet;
    case E_SKELETON:    return &skeleton_sheet;
    case E_HAND:        return &hand_sheet;
    case E_SKULL:       return &skull_sheet;
    case E_LUMP:        return &lump_sheet;
    case E_SNAKE:       return &snake_sheet;
    case E_SLIME_SAND:  return &slime_sand_sheet;
    case E_HORNET:      return &hornet_sheet;
    case E_CRAWLER:     return &crawler_sheet;
    case E_EATER:       return &eater_sheet;
    case E_WRAITH:      return &wraith_sheet;
    }
    return &slime_sheet;
}

/* the contextually-correct clip for an enemy's current state */
static const MoteAnimClip *edef_clip(const Enemy *e) {
    switch (e->kind) {
    case E_SLIME_GREEN: return e->on_ground ? &slime_idle      : &slime_jump;
    case E_SLIME_BLUE:  return e->on_ground ? &slime_blue_idle : &slime_blue_jump;
    case E_SLIME_LAVA:  return e->on_ground ? &slime_lava_idle : &slime_lava_jump;
    case E_ZOMBIE:      return &zombie_walk;
    case E_SKELETON:    return &skeleton_walk;
    case E_EYE:         return &eye_fly;
    case E_BAT:         return &bat_fly;
    case E_HAND:        return &hand_run;
    case E_SKULL:       return &skull_fly;
    case E_LUMP:        return &lump_crawl;
    case E_SNAKE:       return &snake_fly;
    case E_SLIME_SAND:  return e->on_ground ? &slime_sand_idle : &slime_sand_jump;
    case E_HORNET:      return &hornet_fly;
    case E_CRAWLER:     return &crawler_walk;
    case E_EATER:       return &eater_fly;
    case E_WRAITH:      return &wraith_drift;
    }
    return &slime_idle;
}

/* zombies and skeletons are several people: which one goes by the slot, so a
 * linked friend sees the same crowd */
static int who_fx(const Enemy *e) {
    int i = (int)(e - g_en);
    return e->kind == E_ZOMBIE ? (i % 3) * 64 : e->kind == E_SKELETON ? (i % 2) * 64 : 0;
}

static float s_spawn_t;
static int s_boss_idx = -1;

/* co-op: enemies chase / spawn around whichever player is CLOSER (the host
 * sims for both; solo this collapses to the local player) */
static void nearest_pos(float ex, float ey, float *ox, float *oy) {
    float ax = g_pl.x, ay = g_pl.y;
    float px, py;
    if (net_peer_pos(&px, &py)) {
        float a2 = (ax - ex) * (ax - ex) + ((ay - 8) - ey) * ((ay - 8) - ey);
        float b2 = (px - ex) * (px - ex) + ((py - 8) - ey) * ((py - 8) - ey);
        if (b2 < a2) { ax = px; ay = py; }
    }
    *ox = ax; *oy = ay;
}
void npc_nearest(float ex, float ey, float *ox, float *oy) { nearest_pos(ex, ey, ox, oy); }
static void nearest_pl(float ex, float ey, float *dx, float *dy) {
    float x, y;
    nearest_pos(ex, ey, &x, &y);
    *dx = x - ex; *dy = (y - 8) - ey;
}

void npc_clear_mobs(void) {
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (g_en[i].kind && !IS_BOSS(g_en[i].kind)) g_en[i].kind = E_NONE;
}

void npc_reset(void) {
    for (int i = 0; i < MAX_ENEMIES; i++) g_en[i].kind = E_NONE;
    for (int i = 0; i < MAX_DROPS; i++) g_drops[i].item = I_NONE;
    for (int i = 0; i < MAX_PROJ; i++) g_proj[i].kind = PR_NONE;
    s_boss_idx = -1; boss_reset();
    s_spawn_t = 2.0f;
    trader_reset();
}

/* ------------------------------------------------------------------ drops ----
 * In co-op every drop is HOST-owned: the guest's spawns become requests (its
 * world-op predictions suppress them entirely — the host's echo is the truth),
 * and every host spawn replicates to the guest's mirror slot. */
uint8_t g_drop_none;                     /* host: the friend has this in their bag already */
void drops_add_v(uint8_t item, int n, float x, float y, float vx, float vy) {
    if (!item || n <= 0 || g_drop_none) return;
    if (g_take_bag) { n = inv_add(item, n); if (!n) return; }          /* building cursor: straight into the bag */
    if (net_guest()) {
        if (!g_net_nodrops || g_take_bag) net_ev_drop_req(item, n, x, y);
        return;
    }
    for (int i = 0; i < MAX_DROPS; i++) {
        if (g_drops[i].item) continue;
        g_drops[i] = (Drop){ item, (uint8_t)(n > 99 ? 99 : n), x, y, vx, vy, 0 };
        net_drop_spawned(i);
        return;
    }
}
void drops_add(uint8_t item, int n, float x, float y) {
    drops_add_v(item, n, x, y, mote_randf(-25, 25), -60.0f);
}

static void drops_tick(float dt) {
    int guest = net_guest();
    float qx = 0, qy = 0;
    int have_peer = net_peer_pos(&qx, &qy);
    for (int i = 0; i < MAX_DROPS; i++) {
        Drop *d = &g_drops[i];
        if (!d->item) continue;
        d->t += dt;
        /* magnet + collection track the NEAREST player (host arbitrates) */
        float px = g_pl.x, py = g_pl.y - 10;
        int peer_closer = 0;
        float dx = px - d->x, dy = py - d->y;
        float dist2 = dx * dx + dy * dy;
        if (have_peer) {
            float bx = qx - d->x, by = (qy - 10) - d->y;
            float b2 = bx * bx + by * by;
            if (b2 < dist2) { dx = bx; dy = by; dist2 = b2; peer_closer = 1; }
        }
        if (d->t > 1.1f && dist2 < 26 * 26) {            /* magnet (after a beat, so drops are SEEN) */
            float inv = 1.0f / sqrtf(dist2 + 1.0f);
            d->vx = dx * inv * 130.0f; d->vy = dy * inv * 130.0f;
        } else {
            d->vy += 480.0f * dt;
            if (d->vy > 220) d->vy = 220;
            if (world_solid_px((int)d->x, (int)(d->y + 4)))
                { d->vy = 0; d->vx *= 0.8f; }
            if (BG_LIQ(bg_at(px_c(d->x), (int)d->y / TILE)) >= 4) { d->vy *= 0.7f; d->vx *= 0.9f; }
        }
        float nx = d->x + d->vx * dt, ny2 = d->y + d->vy * dt;
        if (!world_solid_px((int)nx, (int)d->y)) d->x = nx;
        if (!world_solid_px((int)d->x, (int)ny2)) d->y = ny2;
        if (guest) continue;                             /* mirror only: host resolves pickups */
        if (d->t > 0.4f && dist2 < 9 * 9) {              /* collect */
            if (peer_closer) {                           /* the friend picked it up */
                net_drop_taken(i, 1);
                d->item = I_NONE;
                continue;
            }
            int left = inv_add(d->item, d->count);
            audio_sfx(d->item == I_COIN ? SFX_COIN : SFX_TICK, d->item == I_COIN ? 0.9f : 0.45f);
            if (left) d->count = (uint8_t)left;
            else { d->item = I_NONE; net_drop_taken(i, 0); }
        }
        if (d->t > 90.0f) { d->item = I_NONE; net_drop_taken(i, 0); }
    }
}

static void drops_draw(void) {
    for (int i = 0; i < MAX_DROPS; i++) {
        Drop *d = &g_drops[i];
        if (!d->item) continue;
        int ix, iy, k = d->item; const MoteImage *im;
        if (k <= I_OBSIDIAN || (k >= I_ACORN && k <= I_DEMONITE_ORE)) {      /* blocks and finds: small pictures (design/make_items.py) */
            k -= k <= I_OBSIDIAN ? I_DIRT : I_ACORN - I_OBSIDIAN;
            im = &drops_img; ix = k % 8 * 16; iy = k / 8 * 16;
        } else im = item_icon(k, &ix, &iy);
        MoteSprite spr = {
            .img = im, .x = (int16_t)(d->x - 8), .y = (int16_t)(d->y - 8),
            .fx = (uint16_t)ix, .fy = (uint16_t)iy,
            .fw = 16, .fh = 16, .layer = 8, .flags = 0,   
        };
        mote->scene2d_add(&spr);
    }
}

/* ------------------------------------------------------------- projectiles ---- */
void proj_add(uint8_t kind, float x, float y, float vx, float vy, int dmg, int hostile, uint8_t element) {
    for (int i = 0; i < MAX_PROJ; i++) {
        if (g_proj[i].kind) continue;
        g_proj[i] = (Proj){ kind, x, y, vx, vy, 0, (int16_t)dmg, (uint8_t)hostile, element, 0 };
        return;
    }
}

/* the FRIEND's arrow: flies and sparkles here, but the damage happens on the
 * shooter's own sim (melee/arrows are sender-authoritative via 'd') */
void proj_add_net(uint8_t kind, float x, float y, float vx, float vy, uint8_t element) {
    for (int i = 0; i < MAX_PROJ; i++) {
        if (g_proj[i].kind) continue;
        g_proj[i] = (Proj){ kind, x, y, vx, vy, 0, 0, 0, element, 1 };
        return;
    }
}

static void proj_tick(float dt) {
    for (int i = 0; i < MAX_PROJ; i++) {
        Proj *p = &g_proj[i];
        if (!p->kind) continue;
        p->t += dt;
        if (p->kind != PR_CRESC) p->vy += 240.0f * dt;
        p->x += p->vx * dt; p->y += p->vy * dt;
        if (p->t > (p->kind == PR_CRESC ? 0.42f : 4.0f) || world_solid_px((int)p->x, (int)p->y)) {
            if (!p->hostile && !p->net && p->kind != PR_CRESC && (mote_rand() & 1))
                drops_add(p->kind == PR_ARROW_FLAME ? I_ARROW_FLAME : I_ARROW, 1, p->x - p->vx * dt, p->y - p->vy * dt);
            part_burst(p->x, p->y, rgb(180, 170, 150), 3, 30);
            p->kind = PR_NONE;
            continue;
        }
        if (p->kind == PR_ARROW_FLAME && (mote_rand() % 3) == 0)
            part_burst(p->x, p->y, rgb(255, 150, 40), 1, 8);
        else if (p->element && (mote_rand() % 2) == 0)          /* elemental arrow trail */
            part_element(p->x, p->y, p->element, 1, 12);
        if (p->net) continue;                                   /* peer's arrow: cosmetic */
        if (p->hostile) {
            if (fabsf(p->x - g_pl.x) < 5 && fabsf(p->y - (g_pl.y - 10)) < 11) {
                player_damage(p->dmg, p->vx > 0 ? 80.0f : -80.0f);
                p->kind = PR_NONE;
            }
        } else {
            for (int e = 0; e < MAX_ENEMIES; e++) {
                Enemy *en = &g_en[e];
                if (!en->kind) continue;
                const EnemyDef *ed = &k_edef[en->kind];
                if (fabsf(p->x - en->x) < ed->hw + 2 && fabsf(p->y - en->y) < ed->hh + 2) {
                    npc_damage_at(en->x, en->y, 1, 1, p->dmg, p->vx > 0 ? 90.0f : -90.0f,
                                  p->kind == PR_ARROW_FLAME ? EL_FIRE : p->element);
                    p->kind = PR_NONE;
                    break;
                }
            }
        }
    }
}

/* projectiles draw in screen space with smooth rotation (overlay path) */
void proj_draw(uint16_t *fb);
void proj_draw(uint16_t *fb) {
    for (int i = 0; i < MAX_PROJ; i++) {
        Proj *p = &g_proj[i];
        if (!p->kind) continue;
        float ang = atan2f(p->vy, p->vx);             /* arrow art points right */
        if (p->kind == PR_CRESC) { mote->blit(fb, &crescent_img, (int)p->x - g_cam_x - 12, (int)p->y - g_cam_y - 8, ((int)(p->t * 14) & 1) * 24, 0, 24, 16, p->vx > 0 ? MOTE_SPR_HFLIP : 0, 0, MOTE_FB_H); continue; }
        int cell = p->kind == PR_ARROW_FLAME ? 8 : 7;
        mote->blit_ex(fb, g_ui_sheet, p->x - g_cam_x, p->y - g_cam_y,
                      (cell % 9) * 12, 0, 12, 12, ang, 1.0f, MOTE_BLEND_NONE, 0, MOTE_FB_H);
    }
}

/* --------------------------------------------------------------- enemies ---- */
static int en_free(void) {
    for (int i = 0; i < MAX_ENEMIES; i++) if (!g_en[i].kind) return i;
    return -1;
}
static int en_count(void) {
    int n = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) if (g_en[i].kind && !IS_BOSS(g_en[i].kind)) n++;
    return n;
}

uint16_t element_color(uint8_t el) {
    switch (el) {
    case EL_FIRE:    return rgb(255, 140, 40);
    case EL_ICE:     return rgb(140, 220, 255);
    case EL_POISON:  return rgb(120, 220, 80);
    case EL_HOLY:    return rgb(255, 240, 170);
    case EL_DEMONIC: return rgb(190, 90, 240);
    case EL_ARCANE:  return rgb(230, 120, 255);
    case EL_BLOOD:   return rgb(220, 50, 60);
    case EL_NATURE:  return rgb(110, 210, 90);
    }
    return 0;
}

/* the nearest enemy a box touches, or -1 */
int npc_near_box(float x, float y, float hw, float hh) {
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *e = &g_en[i]; if (!e->kind || (IS_BOSS(e->kind) && (e->hp <= 0 || boss_buried(e)))) continue;
        const EnemyDef *d = &k_edef[e->kind];
        float dx = fabsf(x - e->x), dy = fabsf(y - e->y);
        if (dx > hw + d->hw || dy > hh + d->hh) continue;
        if (dx + dy < bd) { bd = dx + dy; best = i; }
    }
    return best;
}
/* the nearest enemy within range of a direction (cosine of the half angle) with no block between, or -1 */
int npc_in_sight(float x, float y, float ux, float uy, float range, float cosmin) {
    int best = -1; float bd = range * 2;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *e = &g_en[i]; if (!e->kind || (IS_BOSS(e->kind) && (e->hp <= 0 || boss_buried(e)))) continue;
        float dx = e->x - x, dy = e->y - y, d = sqrtf(dx * dx + dy * dy);
        float al = dx * ux + dy * uy, q = d + (d - al) * 0.8f;     /* the direction held counts for more */
        if (d >= range || q >= bd || d < 1 || al < cosmin * d) continue;
        int n = (int)(d / 4), k;
        for (k = 1; k < n; k++) if (world_solid_px((int)(x + dx * k / n), (int)(y + dy * k / n))) break;
        if (k < n) continue;
        bd = q; best = i;
    }
    return best;
}
void npc_half(int i, int *hw, int *hh) { *hw = k_edef[g_en[i].kind].fw / 2; *hh = k_edef[g_en[i].kind].fh / 2; }
int npc_damage_at(float x, float y, float hw, float hh, int dmg, float kx, uint8_t element) {
    if (net_guest()) {
        /* enemies live on the host: flash the hit locally, send the strike up */
        int hits = 0;
        for (int i = 0; i < MAX_ENEMIES; i++) {
            Enemy *e = &g_en[i];
            if (!e->kind) continue;
            const EnemyDef *d = &k_edef[e->kind];
            if (fabsf(x - e->x) > hw + d->hw || fabsf(y - e->y) > hh + d->hh || (IS_BOSS(e->kind) && (e->hp <= 0 || boss_buried(e)))) continue;
            e->hurt_t = 0.15f;
            ftext_add(e->x, e->y - d->hh - 6, dmg, rgb(255, 200, 90));   /* optimistic number */
            if (element) part_element(e->x, e->y - 2, element, 6, 55);
            hits++;
        }
        net_ev_dmg(x, y, hw, hh, dmg, kx, element);
        return hits;
    }
    int hits = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g_en[i];
        if (!e->kind) continue;
        const EnemyDef *d = &k_edef[e->kind];
        if (fabsf(x - e->x) > hw + d->hw || fabsf(y - e->y) > hh + d->hh || (IS_BOSS(e->kind) && (e->hp <= 0 || boss_buried(e)))) continue;
        e->hp -= dmg;
        e->hurt_t = 0.15f;
        ftext_add(e->x, e->y - d->hh - 6, dmg, rgb(255, 200, 90));
        if (!IS_BOSS(e->kind)) { e->vx = kx; e->vy = -70.0f; }
        /* on-hit elemental status + a flare that BEHAVES like the element */
        if (element) part_element(e->x, e->y - 2, element, 6, 55);
        switch (element) {
        case EL_FIRE:   e->dot_t = 3.0f; e->dot_dps = 5 + dmg / 4; e->status_el = EL_FIRE;   break;
        case EL_POISON: e->dot_t = 5.0f; e->dot_dps = 3 + dmg / 6; e->status_el = EL_POISON; break;
        case EL_BLOOD:  e->dot_t = 2.5f; e->dot_dps = 4 + dmg / 5; e->status_el = EL_BLOOD;  break;
        case EL_ICE:    e->slow_t = 2.5f; e->status_el = EL_ICE;    break;
        case EL_NATURE: e->slow_t = 1.5f; e->status_el = EL_NATURE; break;
        default: break;
        }
        hits++;
        if (IS_BOSS(e->kind)) {
            if (e->hp <= 0) { boss_die(e); npc_roar(1.0f); }
            else if (!e->phase && e->hp < boss_maxhp(e->kind) * 45 / 100) { e->phase = 1; e->plan = 0; boss_torn(e); npc_roar(1.0f); g_shake = 0.4f; part_burst(e->x, e->y, GLOW(rgb(255, 150, 40)), 20, 110); }
            continue;
        }
        if (e->hp <= 0) {
            const EnemyDef *ed = d;
            part_burst(e->x, e->y, enemy_blood(e->kind), 14, 80);
            audio_sfx(SFX_KILL, 0.9f);
            switch (e->kind) {
            case E_SLIME_GREEN: drops_add(I_GEL, 1 + (mote_rand() % 2), e->x, e->y); break;
            case E_SLIME_BLUE:  drops_add(I_GEL, 1 + (mote_rand() % 3), e->x, e->y); break;
            case E_SLIME_LAVA:  drops_add(I_GEL, 2, e->x, e->y); break;
            case E_ZOMBIE: if ((mote_rand() % 5) == 0) drops_add(I_LENS, 1, e->x, e->y); break;
            case E_EYE:    drops_add(I_LENS, 1 + (mote_rand() % 2), e->x, e->y); break;
            case E_SKELETON: if ((mote_rand() % 4) == 0) drops_add(I_POTION_HEAL, 1, e->x, e->y); break;
            /* the new enemies each pay out a THEMED haul worth seeking, not the
             * basic gel/lens of the starter mobs */
            case E_SLIME_SAND:                                  /* desert: gel + sand + a little copper */
                drops_add(I_GEL, 2 + (mote_rand() % 3), e->x, e->y);
                drops_add(I_SAND, 1 + (mote_rand() % 2), e->x, e->y);
                if ((mote_rand() % 5) == 0) drops_add(I_COPPER_ORE, 1, e->x, e->y);
                break;
            case E_HORNET:                                      /* fast pest: stingers + arrows + heals */
                drops_add(I_STINGER, 1 + (mote_rand() % 2), e->x, e->y);   /* -> Venom Blade / Hive Blaster */
                drops_add(I_ARROW, 2 + (mote_rand() % 4), e->x, e->y);
                if ((mote_rand() % 2) == 0) drops_add(I_POTION_HEAL, 1, e->x, e->y);
                break;
            case E_CRAWLER:                                     /* cave beetle: a mining supplement */
                if ((mote_rand() % 3) == 0) drops_add(I_IRON_ORE, 1 + (mote_rand() % 2), e->x, e->y);
                if ((mote_rand() % 6) == 0) drops_add(I_GOLD_ORE, 1, e->x, e->y);
                if ((mote_rand() % 3) == 0) drops_add(I_GEL, 1, e->x, e->y);
                break;
            case E_EATER:                                       /* corruption guardian: cursed chunks + demonite */
                drops_add(I_LENS, 1 + (mote_rand() % 2), e->x, e->y);
                if ((mote_rand() % 5) < 3) drops_add(I_CURSED_CHUNK, 1 + (mote_rand() % 2), e->x, e->y); /* -> Crimson/Void */
                if ((mote_rand() % 2) == 0) drops_add(I_DEMONITE_ORE, 1 + (mote_rand() % 2), e->x, e->y);
                break;
            case E_WRAITH:                                      /* deep prize: souls, gold, rare life crystal */
                drops_add(I_SOUL, 1, e->x, e->y);                            /* -> Shadowbeam / Ossuary / Shadow Lance */
                if ((mote_rand() % 3) == 0) drops_add(I_SOUL, 1, e->x, e->y);
                drops_add(I_GOLD_ORE, 1 + (mote_rand() % 3), e->x, e->y);
                if ((mote_rand() % 2) == 0) drops_add(I_POTION_HEAL, 1, e->x, e->y);
                if ((mote_rand() % 5) == 0) drops_add(I_GOLD_BAR, 1, e->x, e->y);
                if ((mote_rand() % 16) == 0) drops_add(I_LIFE_CRYSTAL, 1, e->x, e->y);
                break;
            case E_HAND: if ((mote_rand() % 3) == 0) drops_add(I_POTION_HEAL, 1, e->x, e->y); break;
            }
            if (ed->coins) drops_add(I_COIN, ed->coins + (int)(mote_rand() % (ed->coins + 1)), e->x, e->y - 4);
            if (!IS_BOSS(e->kind) && (mote_rand() % 18) == 0) drops_add(I_POTION_HEAL, 1, e->x, e->y);
            e->kind = E_NONE;
        }
    }
    return hits;
}

/* grounded walker physics shared by slimes/zombies/skeletons */
static void walker_phys(Enemy *e, const EnemyDef *d, float dt) {
    e->vy += 620.0f * dt;
    if (e->vy > 260) e->vy = 260;
    if (BG_LIQ(bg_at(px_c(e->x), (int)e->y / TILE)) >= 4 && e->kind != E_SLIME_LAVA) e->vy *= 0.92f;
    float nx = e->x + e->vx * dt * (e->slow_t > 0 ? 0.45f : 1.0f);   /* ice/nature slow */
    float edge = nx + (e->vx > 0 ? d->hw : -d->hw);
    if (!world_solid_px((int)edge, (int)(e->y + d->hh - 2)) &&
        !world_solid_px((int)edge, (int)(e->y - d->hh + 2)))
        e->x = nx;
    else if (e->on_ground) {
        /* try a step-up, else jump/turn */
        if (!world_solid_px((int)edge, (int)(e->y - d->hh - 6)) &&
            (e->kind == E_ZOMBIE || e->kind == E_SKELETON))
            e->vy = -175.0f;
        else e->vx = 0;
    }
    float ny = e->y + e->vy * dt;
    e->on_ground = 0;
    if (e->vy >= 0) {
        if (world_solid_px((int)(e->x - d->hw + 1), (int)(ny + d->hh)) ||
            world_solid_px((int)(e->x + d->hw - 1), (int)(ny + d->hh))) {
            int fy = (int)(ny + d->hh), a = (int)(e->x - d->hw + 1), b = (int)(e->x + d->hw - 1);
            a = world_solid_px(a, fy) ? world_top_px(a, fy) : fy; b = world_solid_px(b, fy) ? world_top_px(b, fy) : fy;
            ny = (float)(a < b ? a : b) - d->hh;
            e->vy = 0; e->on_ground = 1;
        }
    } else {
        if (world_solid_px((int)(e->x - d->hw + 1), (int)(ny - d->hh)) ||
            world_solid_px((int)(e->x + d->hw - 1), (int)(ny - d->hh))) {
            e->vy = 0; ny = e->y;
        }
    }
    e->y = ny;
}

static void en_spawn(uint8_t kind, float x, float y) {
    int i = en_free();
    if (i < 0) return;
    g_en[i] = (Enemy){ 0 };
    g_en[i].kind = kind;
    g_en[i].x = x; g_en[i].y = y;
    g_en[i].hp = k_edef[kind].hp;
    g_en[i].facing = x > g_pl.x ? -1 : 1;
    g_en[i].t = mote_randf(0, 1.0f);
    mote_anim_play(&g_en[i].anim, edef_clip(&g_en[i]));
}

void npc_spawn_at(uint8_t kind, float x, float y) { en_spawn(kind, x, y); }
void npc_roar(float gain) { audio_sfx(SFX_ROAR, gain); if (gain > 0.9f) mote->rumble(0.6f, 250); }
int npc_boss_hp(int *max);
void npc_spawn_boss(uint8_t kind, float x, float y) {
    if (s_boss_idx >= 0 && IS_BOSS(g_en[s_boss_idx].kind)) return;            /* one at a time */
    int i = en_free(); char b[48];
    if (i < 0) for (i = 0; i < MAX_ENEMIES; i++) if (!IS_BOSS(g_en[i].kind)) { g_en[i].kind = E_NONE; break; }
    en_spawn(kind, x, y);
    for (int k = 0; k < MAX_ENEMIES; k++) if (IS_BOSS(g_en[k].kind)) s_boss_idx = k;
    if (s_boss_idx < 0) return;
    g_en[s_boss_idx].hp = (int16_t)boss_maxhp(kind); boss_begin(&g_en[s_boss_idx], x, y);
    snprintf(b, 48, "THE %s IS COMING!", boss_name(kind)); ui_toast(b); ui_toast_time(1.4f);
    npc_roar(1.0f); mote->rumble(0.8f, 400);
    net_ev_boss_state(boss_index(kind) << 4);
}
uint8_t npc_boss_kind(void) { return s_boss_idx >= 0 && IS_BOSS(g_en[s_boss_idx].kind) ? g_en[s_boss_idx].kind : 0; }
int npc_boss_hp(int *max) {
    uint8_t k = npc_boss_kind(); *max = boss_maxhp(k);
    return k ? g_en[s_boss_idx].hp : 0;
}
const char *boss_leave_text(int i) {
    static const char *const T[4] = { "IT IS DAY: THE HOWLER SINKS AWAY", "IT IS DAY: THE HERALD FLIES OFF", "TOO HIGH: THE GRASPER'S RIFT CLOSES", "TOO HIGH: THE VIPER TURNS BACK" };
    return T[i & 3];
}
void npc_boss_leaves(Enemy *e) {                    /* the day drives it off, or you have left its realm */
    ui_toast(boss_leave_text(boss_index(e->kind)));
    net_ev_boss_state(boss_index(e->kind) << 4 | 2); e->kind = E_NONE; s_boss_idx = -1;
}
void npc_boss_dead(Enemy *e) {
    int b = boss_index(e->kind); char t[48]; float x = e->x, y = e->y;
    for (int k = 0; k < 4; k++) part_burst(x + (k - 2) * 7, y + (k & 1) * 14 - 6, k & 1 ? rgb(255, 150, 40) : rgb(120, 40, 40), 12, 120);
    float px, py; nearest_pos(x, y, &px, &py); py -= 10;          /* rock between it and you (they fly through walls): the reward falls beside you */
    int shut = 0; for (int k = -2; k <= 16; k++) { float q = k < 0 ? 0 : k / 16.0f, w = k < 0 ? k * 20 + 30 : 0; shut |= world_solid_px((int)(x + w + (px - x) * q), (int)(y - 6 + (py - y + 6) * q)); }
    if (shut) { x = px; y = py; }
    for (int need = 6, i = 0; i < MAX_DROPS; i++) if (!g_drops[i].item) need--; else if (i >= MAX_DROPS - need) { g_drops[i].item = I_NONE; net_drop_taken(i, 0); }   /* always room for it */
    if (b == 0) {
        drops_add(I_DEMONITE_ORE, 28 + (mote_rand() % 8), x, y); drops_add(I_LENS, 3, x - 10, y); drops_add(I_POTION_HEAL, 3, x + 10, y);
        if (!(g_boss_down & 1) || (mote_rand() & 3) == 0) drops_add(I_HOOK_CHAIN, 1, x, y - 6);
    }
    if (b > 0) {
        static const uint8_t R[4] = { 0, I_BONE_CLOAK, I_RIFT_PICK, I_SICKLE }, M[4] = { 0, I_SOUL, I_DEMONITE_BAR, I_HELL_BAR }, MN[4] = { 0, 6, 14, 14 };
        drops_add(M[b], MN[b], x, y); drops_add(I_POTION_HEAL, 3, x + 10, y); if (b == 1) drops_add(I_GOLD_BAR, 10, x - 10, y);
        if (!(g_boss_down & (1 << b)) || (mote_rand() & 3) == 0) drops_add(R[b], 1, x, y - 6);
    }
    drops_add(I_LIFE_CRYSTAL, 1, x, y - 10); drops_add(I_COIN, 40 + (mote_rand() % 41), x, y - 4);
    g_boss_down |= (uint8_t)(1 << b);
    snprintf(t, 48, "YOU BEAT THE %s!", boss_name(e->kind)); ui_toast(t); npc_roar(1.0f); g_shake = 0.5f;
    net_ev_boss_state(b << 4 | 1);
    for (int i = 0; i < MAX_ENEMIES; i++) if (IS_HELPER(g_en[i].kind)) { part_burst(g_en[i].x, g_en[i].y, rgb(120, 40, 40), 10, 70); g_en[i].kind = E_NONE; }
    e->kind = E_NONE; s_boss_idx = -1;
}

/* A spawn cell is SHELTERED (no enemy spawns there) when the player has made it
 * safe — the reward for building. Two ways, TORCHES EXCLUDED:
 *  - a player-built BACK WALL behind the cell (wood / brick / glass). Natural
 *    cave walls (dirt/stone/ash/... incl. the below-surface backfill) do NOT
 *    count, or every underground pocket would be safe and caves would go quiet.
 *  - a LANTERN or FIREPLACE within a few tiles: a deliberate hearth, unlike the
 *    cheap-and-everywhere torch. */
#define SHELTER_R 6
static int shelter_wall(uint8_t w) {
    return w == W_WOOD || w == W_GLASS || w == W_CLAYBRICK || w == W_STONEBRICK;
}
static int spawn_sheltered(int c, int r) {
    if (shelter_wall(BG_WALL(bg_at(c, r)))) return 1;
    for (int dr = -SHELTER_R; dr <= SHELTER_R; dr++)
        for (int dc = -SHELTER_R; dc <= SHELTER_R; dc++) {
            uint8_t t = fg_at(c + dc, r + dr);
            if (t == T_LANTERN || t == T_FIREPLACE) return 1;
        }
    return 0;
}

static int en_flyer(uint8_t k) {
    return k == E_EYE || k == E_BAT || k == E_HORNET || k == E_EATER || k == E_WRAITH;
}

/* TERRA_MOBS=<kind>: dev/test — spawn one enemy of that E_* id beside the
 * player each call (0 lines up one of the five new kinds). */
void npc_dev_spawn(int kind);
void npc_dev_spawn(int kind) {
    if (kind >= 100 && kind < 104) {                             /* the boss, already badly hurt */
        npc_spawn_boss(boss_kind(kind - 100), g_pl.x, g_pl.y);
        for (int i = 0; i < MAX_ENEMIES; i++) if (IS_BOSS(g_en[i].kind)) { g_en[i].hp = (int16_t)(boss_maxhp(g_en[i].kind) / 3); g_en[i].phase = 1; }
        return;
    }
    if (IS_BOSS(kind)) { npc_spawn_boss((uint8_t)kind, g_pl.x, g_pl.y); return; }
    if (kind > 0 && kind < E_COUNT) { en_spawn((uint8_t)kind, g_pl.x + 44, g_pl.y - 20); return; }
    static const uint8_t row[] = { E_SLIME_SAND, E_HORNET, E_CRAWLER, E_EATER, E_WRAITH };
    for (int i = 0; i < 5; i++) en_spawn(row[i], g_pl.x + 36 + i * 26, g_pl.y - 22);
}

static void spawn_try(void) {
    /* the night RAMPS: dusk starts gentle (cap 3), deep night packs up to 8 */
    int cap = 3;                                   /* day: a sparse world */
    if (IS_NIGHT()) {
        float np = (g_time - 0.60f) / 0.40f;
        cap = 2 + (int)(np * 4.0f + 0.5f);         /* dusk 2 -> deep night 6 */
        if (cap > 6) cap = 6;
    }
    if (en_count() >= cap) return;
    /* co-op: half the spawns happen around the friend instead */
    float ax = g_pl.x, ay = g_pl.y;
    int peer_anchor = 0;
    {
        float px, py;
        if (net_peer_pos(&px, &py) && (mote_rand() & 1)) { ax = px; ay = py; peer_anchor = 1; }
    }
    int side = (mote_rand() & 1) ? 1 : -1;
    int pc = px_c(ax);
    int c = pc + side * (18 + (int)(mote_rand() % 8));
    if ((unsigned)c >= WCOLS - 2 || c < 2) return;
    int pr = (int)ay / TILE;
    int r = pr + (int)(mote_rand() % 13) - 6;
    if ((unsigned)r >= WROWS - 3) return;
    /* find a free 2-tall air spot near, with ground below (fliers skip the
     * floor requirement) */
    int ok = 0, air_ok = 0;
    for (int k = 0; k < 8; k++, r++) {
        if ((unsigned)r >= WROWS - 3) break;
        if (fg_at(c, r) == T_AIR && fg_at(c, r - 1) == T_AIR) {
            air_ok = 1;
            if (g_tiles[fg_at(c, r + 1)].solid == 1) { ok = 1; break; }
        }
    }
    if (!ok && !air_ok) return;
    if (spawn_sheltered(c, r)) return;      /* base walls / a lantern or fire keep it out */
    float x = c * TILE + 4.0f, y = r * TILE + 4.0f;
    int depth = r;
    int bio = world_biome(c);            /* 0 forest · 1 snow · 2 desert · 3 corruption */
    uint8_t kind = 0;
    int night = IS_NIGHT();
    if (depth >= ROW_HELL - 6) {
        kind = E_SLIME_LAVA;
    } else if (depth > 150) {
        /* deep dark: wraiths haunt it, cave crawlers scuttle, old mix remains */
        int roll = mote_rand() % 6;
        kind = roll == 0 ? E_WRAITH : roll == 1 ? E_CRAWLER : roll == 2 ? E_BAT
             : (mote_rand() & 1) ? E_SKELETON : E_SLIME_BLUE;
        if (bio == 3 && (mote_rand() % 3) == 0) kind = E_EATER;   /* corruption caves */
    } else if (depth > ROW_DIRT_END) {
        /* shallow caves: crawlers join the bats + blue slimes */
        int roll = mote_rand() % 4;
        kind = roll == 0 ? E_CRAWLER : roll == 1 ? E_BAT : E_SLIME_BLUE;
        if (bio == 3 && (mote_rand() % 3) == 0) kind = E_EATER;
    } else {
        /* surface-ish */
        if (BG_LIQ(bg_at(c, r)) >= 4) return;
        if (bio == 3) {                                  /* corruption: eaters roam */
            kind = (mote_rand() & 1) ? E_EATER : (night ? E_ZOMBIE : E_SLIME_BLUE);
        } else if (bio == 2) {                           /* desert: sand slimes */
            kind = (night && (mote_rand() % 3) == 0) ? E_EYE : E_SLIME_SAND;
        } else if (night) {
            kind = (mote_rand() % 3 == 0) ? E_EYE : E_ZOMBIE;
        } else if (bio == 0 && (mote_rand() % 4) == 0) {
            kind = E_HORNET;                             /* forest day: hornets buzz out */
        } else {
            kind = (mote_rand() % 4 == 0) ? E_SLIME_BLUE : E_SLIME_GREEN;
        }
        /* day surface slimes only in the open (light window covers OUR camera
         * only, so skip for friend-anchored + desert/corruption/hornet spawns) */
        if (!night && bio == 0 && kind != E_HORNET && !peer_anchor && fx_light_at(c, r) < 6)
            kind = E_BAT;
    }
    if (!ok && !en_flyer(kind)) return;   /* walkers need a floor; flyers/wraith don't */
    if (en_flyer(kind)) y -= 8;
    en_spawn(kind, x, y);
}

/* ---- guest side: enemies are PUPPETS driven by the host's 'E' snapshots ----
 * We smooth toward the reported positions, run animation locally, and decide
 * our own contact damage (victim-authoritative, matching the link convention). */
static float   s_ptx[MAX_ENEMIES], s_pty[MAX_ENEMIES];
static uint8_t s_seen[MAX_ENEMIES];

void npc_net_snapshot_begin(void) { memset(s_seen, 0, sizeof s_seen); }

void npc_net_apply(int idx, uint8_t kind, float x, float y, int hp, uint8_t flags) {
    if ((unsigned)idx >= MAX_ENEMIES || !kind || kind >= E_COUNT) return;
    Enemy *e = &g_en[idx];
    s_seen[idx] = 1;
    if (e->kind != kind) {
        memset(e, 0, sizeof *e);
        e->kind = kind;
        e->x = x; e->y = y;
        mote_anim_play(&e->anim, edef_clip(e));
        if (IS_BOSS(kind)) { s_boss_idx = idx; e->hidden = 1; }            /* boss hp bar */
    }
    s_ptx[idx] = x; s_pty[idx] = y;
    if (fabsf(x - e->x) > 48 || fabsf(y - e->y) > 48) { e->x = x; e->y = y; }
    e->hp = (int16_t)hp;
    e->facing = (flags & 1) ? -1 : 1;
    e->on_ground = (uint8_t)((flags >> 1) & 1);
    e->phase = (uint8_t)((flags >> 2) & 1);
    if (IS_BOSS(kind)) { e->hidden = e->on_ground; e->pose = flags >> 4; }
    if ((flags & 8) && e->hurt_t <= 0) e->hurt_t = 0.12f;
}

void npc_net_snapshot_end(void) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g_en[i];
        if (!e->kind || s_seen[i]) continue;
        /* gone on the host — a kill if it happened in our view */
        if (fabsf(e->x - g_pl.x) < 100 && fabsf(e->y - g_pl.y) < 100) {
            part_burst(e->x, e->y, enemy_blood(e->kind), 14, 80);
            audio_sfx(SFX_KILL, 0.7f);
        }
        if (IS_BOSS(e->kind)) s_boss_idx = -1;
        e->kind = E_NONE;
    }
}

static void npc_guest_tick(float dt) {
    haz_tick(dt);
    drops_tick(dt);                    /* mirror physics; the host resolves pickups */
    proj_tick(dt);                     /* own arrows: hits go up as 'd' events */
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g_en[i];
        if (!e->kind) continue;
        const EnemyDef *d = &k_edef[e->kind];
        if (e->hurt_t > 0) e->hurt_t -= dt;
        float k = mote_clampf(dt * 10.0f, 0, 1);
        e->x += (s_ptx[i] - e->x) * k;
        e->y += (s_pty[i] - e->y) * k;
        if (IS_BOSS(e->kind)) { boss_vis(e, 1, dt); if (e->kind == E_HOWLER && e->vis < 60 && (mote_rand() & 1)) part_burst(e->x + mote_randf(-16, 16), e->y + d->hh, rgb(60, 44, 66), 2, 45); boss_show(e, dt); continue; }
        const MoteAnimClip *clip = edef_clip(e);
        if (e->anim.clip != clip) mote_anim_play(&e->anim, clip);
        mote_anim_tick(&e->anim, dt);
        /* contact damage: OUR device decides when WE get hit */
        if ((e->kind != E_HAND || e->phase) && fabsf(e->x - g_pl.x) < d->hw + 4 && fabsf(e->y - (g_pl.y - 8)) < d->hh + 7)
            player_damage(d->dmg, (g_pl.x > e->x ? 1 : -1) * 120.0f);
    }
}

void npc_tick(float dt) {
    /* dev metrics: TERRA_DBG=1 logs boss hp + enemy count once a second */
    static float s_dbg_t; static int s_dbg_on = -1;
    if (s_dbg_on < 0) s_dbg_on = getenv("TERRA_DBG") != 0;
    if (s_dbg_on) {
        s_dbg_t += dt;
        if (s_dbg_t > 1.0f) {
            s_dbg_t = 0;
            char b[80]; int bm, bh = npc_boss_hp(&bm);
            snprintf(b, 80, "dbg t=%.2f en=%d boss=%d php=%d py=%d grap=%d rl=%d",
                     (double)g_time, en_count(), bh, g_pl.hp, (int)g_pl.y, g_pl.grap, (int)g_pl.grap_len);
            mote->log(b);
        }
    }
    if (net_guest()) { npc_guest_tick(dt); return; }
    haz_tick(dt);
    s_spawn_t -= dt * (npc_boss_kind() ? 0.2f : 1.0f);             /* a demon keeps most others away */
    if (s_spawn_t <= 0) {
        /* spawn cadence ramps through the night: 2.6s at dusk -> 1.2s deep night */
        float np = IS_NIGHT() ? (g_time - 0.60f) / 0.40f : 0.0f;
        s_spawn_t = IS_NIGHT() ? (3.4f - 1.6f * np) : 2.4f;   /* longer breathers */
        spawn_try();
    }
    drops_tick(dt);
    proj_tick(dt);

    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g_en[i];
        if (!e->kind) continue;
        const EnemyDef *d = &k_edef[e->kind];
        if (e->hurt_t > 0) e->hurt_t -= dt;
        /* elemental status: damage-over-time in discrete ticks, slow decays */
        if (e->dot_t > 0) {
            float prev = e->dot_t; e->dot_t -= dt;
            if (floorf(prev * 2.0f) != floorf(e->dot_t * 2.0f)) {   /* twice a second */
                int dd = e->dot_dps / 2; if (dd < 1) dd = 1;
                npc_damage_at(e->x, e->y, 0.1f, 0.1f, dd, 0, EL_NONE);
                part_burst(e->x, e->y, e->status_el == EL_POISON ? rgb(120, 220, 80)
                                     : e->status_el == EL_BLOOD ? rgb(200, 40, 60) : rgb(255, 140, 40), 2, 20);
                if (!e->kind) continue;                              /* died to the tick */
            }
        }
        if (e->slow_t > 0) {
            e->slow_t -= dt;
            if ((mote_rand() % 8) == 0)
                part_burst(e->x, e->y, e->status_el == EL_NATURE ? rgb(120, 220, 80) : rgb(150, 220, 255), 1, 10);
        }
        if (e->dot_t <= 0 && e->slow_t <= 0) e->status_el = EL_NONE;
        float dx, dy;
        nearest_pl(e->x, e->y, &dx, &dy);
        float dist = sqrtf(dx * dx + dy * dy) + 0.01f;

        /* despawn far away (never on screen) */
        if (!IS_BOSS(e->kind) && dist > 340.0f) { e->kind = E_NONE; continue; }

        switch (e->kind) {
        case E_SLIME_GREEN: case E_SLIME_BLUE: case E_SLIME_LAVA: case E_SLIME_SAND:
            e->t += dt;
            if (e->on_ground) {
                e->vx = 0;
                float wait = e->kind == E_SLIME_LAVA ? 1.0f : 1.5f;
                if (e->t > wait && dist < 190) {
                    e->t = 0;
                    e->facing = dx > 0 ? 1 : -1;
                    e->vx = e->facing * (35.0f + (e->kind != E_SLIME_GREEN ? 14.0f : 0));
                    e->vy = -160.0f;
                }
            }
            walker_phys(e, d, dt);
            break;
        case E_ZOMBIE: case E_SKELETON: case E_CRAWLER: {
            float sp = e->kind == E_SKELETON ? 33.0f : e->kind == E_CRAWLER ? 44.0f : 26.0f;
            e->facing = dx > 0 ? 1 : -1;
            e->vx = e->facing * sp;
            walker_phys(e, d, dt);
            e->t += dt;
            /* zombies dig in at dawn: despawn off-screen */
            if (e->kind == E_ZOMBIE && !IS_NIGHT() && dist > 150) e->kind = E_NONE;
            break;
        }
        case E_WRAITH: {
            /* phases THROUGH terrain — a slow, relentless drift straight at the
             * nearest player, ignoring walls entirely */
            float sp = 30.0f;
            e->vx += (dx / dist * sp - e->vx) * 2.0f * dt;
            e->vy += (dy / dist * sp - e->vy) * 2.0f * dt;
            e->x += e->vx * dt; e->y += e->vy * dt;
            e->facing = e->vx > 0 ? 1 : -1;
            e->t += dt;
            break;                                             /* deep-cave dweller: only the far-despawn frees it */
        }
        case E_EYE: case E_BAT: case E_HORNET: case E_EATER: {
            float sp = e->kind == E_EYE ? 55.0f : e->kind == E_HORNET ? 62.0f
                     : e->kind == E_EATER ? 46.0f : 42.0f;
            float ax = dx / dist * sp * 2.2f, ay = dy / dist * sp * 2.2f;
            if (e->kind == E_BAT || e->kind == E_EATER) {
                float j = e->kind == E_EATER ? 90.0f : 140.0f;   /* eaters weave less */
                ax += mote_randf(-j, j); ay += mote_randf(-j, j);
            } else if (e->kind == E_HORNET) {
                ay += sinf(e->t * 9.0f) * 40.0f;                 /* tight buzzing weave */
            } else {
                ay += sinf(e->t * 5.0f) * 60.0f;
            }
            e->t += dt;
            e->vx += ax * dt; e->vy += ay * dt;
            float vmax = sp + 25;
            float v = sqrtf(e->vx * e->vx + e->vy * e->vy);
            if (v > vmax) { e->vx = e->vx / v * vmax; e->vy = e->vy / v * vmax; }
            float nx = e->x + e->vx * dt, ny = e->y + e->vy * dt;
            if (world_solid_px((int)(nx + (e->vx > 0 ? d->hw : -d->hw)), (int)e->y)) e->vx = -e->vx * 0.7f;
            else e->x = nx;
            if (world_solid_px((int)e->x, (int)(ny + (e->vy > 0 ? d->hh : -d->hh)))) e->vy = -e->vy * 0.7f;
            else e->y = ny;
            e->facing = e->vx > 0 ? 1 : -1;
            /* hornets are day creatures — they flee at NIGHT; eyes/eaters flee by day */
            if ((e->kind == E_EYE || e->kind == E_EATER) && !IS_NIGHT() && dist > 150) e->kind = E_NONE;
            if (e->kind == E_HORNET && IS_NIGHT() && dist > 150) e->kind = E_NONE;
            break;
        }
        case E_HAND: {                                           /* runs at you, and springs from close by */
            e->t += dt; if (e->t > 0.6f) e->phase = 1;            /* harmless while it crawls out */
            if (!e->phase) { e->vx = 0; walker_phys(e, d, dt); break; }
            if (e->on_ground) {
                e->facing = dx > 0 ? 1 : -1; e->vx = e->facing * 58.0f;
                if (fabsf(dx) < 42 && fabsf(dx) > 12 && e->t > 1.3f) { e->t = 0; e->vy = -170; e->vx = e->facing * 95.0f; }
            }
            float v0 = e->vx; walker_phys(e, d, dt);
            if (e->on_ground && e->vx == 0 && v0 != 0) { e->vy = -190; e->vx = v0; e->on_ground = 0; e->y -= 1; }
            if (!npc_boss_kind() && !IS_NIGHT()) e->kind = E_NONE;
            break;
        }
        case E_SKULL: case E_SNAKE: {
            e->t += dt; float w = e->kind == E_SNAKE ? 6.0f : 3.0f;
            if (e->kind == E_SKULL) {                            /* turns slowly towards you; a wall or time breaks it */
                float k = dt * 1.8f; e->vx += (dx / dist * 52 - e->vx) * k; e->vy += (dy / dist * 52 - e->vy) * k; e->facing = dx > 0 ? 1 : -1;
                if (e->t > 9 || (e->t > 1.2f && world_solid_px((int)e->x, (int)e->y))) { part_burst(e->x, e->y, GLOW(rgb(255, 150, 40)), 10, 70); e->kind = E_NONE; continue; }
            } else {                                             /* past you in waves, then back */
                if (e->vx == 0 || dx * e->vx < -90 * 70) e->vx = dx > 0 ? 70 : -70;
                e->vy = dy * 0.9f + 46 * sinf(e->t * w); e->facing = e->vx > 0 ? 1 : -1;
                if (e->t > 20) { part_burst(e->x, e->y, GLOW(rgb(255, 150, 40)), 10, 70); e->kind = E_NONE; continue; }
            }
            e->x += e->vx * dt; e->y += e->vy * dt;
            break;
        }
        case E_LUMP: {                                           /* reaches, pulls, reaches: in jerks */
            e->t += dt;
            if (e->on_ground) { e->facing = dx > 0 ? 1 : -1; float c = fmodf(e->t, 0.6f); e->vx = e->facing * (c < 0.3f ? 12.0f : 74.0f); }
            float v0 = e->vx; walker_phys(e, d, dt);
            if (e->on_ground && e->vx == 0 && v0 != 0) { e->vy = -170; e->vx = v0; e->on_ground = 0; e->y -= 1; }
            break;
        }
        case E_HERALD: case E_GRASPER: case E_VIPER:
        case E_HOWLER: boss_ai(e, dt); if (!e->kind) continue; boss_vis(e, 0, dt); boss_show(e, dt); continue;
        }

        /* advance animation (switch clip when the enemy's state changes) */
        const MoteAnimClip *clip = edef_clip(e);
        if (e->anim.clip != clip) mote_anim_play(&e->anim, clip);
        mote_anim_tick(&e->anim, dt);

        /* contact damage */
        if ((e->kind != E_HAND || e->phase) && fabsf(e->x - g_pl.x) < d->hw + 4 && fabsf(e->y - (g_pl.y - 8)) < d->hh + 7) {
            player_damage(d->dmg, (g_pl.x > e->x ? 1 : -1) * 120.0f);
        }
        /* lava hurts non-lava enemies */
        if (e->kind != E_SLIME_LAVA &&
            BG_IS_LAVA(bg_at(px_c(e->x), (int)e->y / TILE)) && BG_LIQ(bg_at(px_c(e->x), (int)e->y / TILE)) >= 3) {
            npc_damage_at(e->x, e->y, 1, 1, 12, 0, EL_NONE);
        }
    }
}

/* what a creature is made of */
uint16_t enemy_blood(uint8_t kind) {
    switch (kind) {
    case E_SLIME_GREEN: return rgb(120, 220, 88);
    case E_SLIME_BLUE:  return rgb(108, 180, 244);
    case E_SLIME_LAVA:  return GLOW(rgb(252, 150, 48));
    case E_SLIME_SAND:  return rgb(232, 204, 130);
    case E_SKELETON:    return rgb(232, 228, 214);
    case E_ZOMBIE:      return rgb(122, 168, 84);
    case E_EYE:         return rgb(84, 72, 108);
    case E_HAND: case E_HOWLER: return rgb(124, 40, 44);
    case E_HERALD: return rgb(224, 208, 168);
    case E_GRASPER: case E_LUMP: return GLOW(rgb(120, 220, 60));
    case E_SKULL: case E_VIPER: case E_SNAKE: return GLOW(rgb(255, 130, 30));
    case E_HORNET:      return rgb(244, 200, 64);
    case E_CRAWLER:     return rgb(148, 120, 160);
    case E_EATER:       return rgb(160, 96, 204);
    case E_WRAITH:      return GLOW(rgb(144, 200, 232));
    }
    return rgb(196, 44, 56);
}

/* a creature that was just hit flashes white, by day and in the dark */
void npc_draw_hits(uint16_t *fb) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g_en[i];
        if (!e->kind || e->hurt_t <= 0.03f) continue;
        const EnemyDef *d = &k_edef[e->kind];
        const MoteAnimSheet *sh = edef_sheet(e->kind);
        int left = FACES_LEFT(e->kind), flip = (e->facing < 0) != left;
        int fx = mote_anim_cell(&e->anim) * d->fw + who_fx(e), fy = 0, fw = d->fw, fh = d->fh;
        int x0 = (int16_t)(e->x - d->fw / 2), y0 = (int16_t)(e->y - EN_TOP(d)); const MoteImage *im = sh->image;
        if (IS_BOSS(e->kind)) { im = boss_cell(e, &fx, &fy, &x0, &y0, &fh); fw = 64; }
        x0 -= g_cam_x; y0 -= g_cam_y;
        for (int v = 0; v < fh; v++)
            for (int u = 0; u < fw; u++) {
                int x = x0 + u, y = y0 + v;
                if ((unsigned)x >= MOTE_FB_W || (unsigned)y >= MOTE_FB_H) continue;
                if (mote_img_texel(im, fx + (flip ? fw - 1 - u : u), fy + v) == im->key) continue;
                uint16_t p = fb[y * MOTE_FB_W + x];
                if (fw == 64) {                       /* a demon lights up in its own colours: it fills half the screen, white would hide it */
                    int r = (p >> 11) * 7 / 4 + 5, g = (p >> 5 & 63) * 7 / 4 + 7, b = (p & 31) * 7 / 4 + 3;
                    fb[y * MOTE_FB_W + x] = (uint16_t)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b)); continue;
                }
                fb[y * MOTE_FB_W + x] = (uint16_t)(0x9CD3 + ((p >> 2) & 0x39E7) + ((p >> 3) & 0x18E3));
            }
    }
}
void npc_draw(void) {
    drops_draw();                         /* item drops render with the scene */
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g_en[i];
        if (!e->kind) continue;
        if (IS_BOSS(e->kind)) { boss_draw(e); continue; }
        const EnemyDef *d = &k_edef[e->kind];
        const MoteAnimSheet *sh = edef_sheet(e->kind);
        MoteSprite s = {
            .img = sh->image,
            .x = (int16_t)(e->x - d->fw / 2),
            .y = (int16_t)(e->y - EN_TOP(d)),
            .fx = (uint16_t)(mote_anim_cell(&e->anim) * d->fw + who_fx(e)),
            .fy = 0,
            .fw = d->fw, .fh = d->fh,
            .layer = 9,
            .flags = (e->facing < 0) != FACES_LEFT(e->kind) ? MOTE_SPR_HFLIP : 0,   /* drawn facing right; the hand and the demons face left */
        };
        mote->scene2d_add(&s);
    }
}
