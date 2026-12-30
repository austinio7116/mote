/* TerraMote — the trader: a woman with her goods on her back. Once a chest stands above ground she
 * comes by day, walks about near it and buys and sells for coins; at dusk she leaves.
 * Nothing of her is saved: where she lives follows from the chests. In co-op the host moves her and
 * tells the friend where she is; what each of you buys only changes your own bag. */
#include "terra.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "trader.h"

#define COMES   0.03f         /* part of the day */
#define LEAVES  0.58f
#define ROAM    5             /* tiles to each side of the chest */

static struct {
    uint8_t here, walk, toasted;
    int8_t  face;
    float   x, y, vy;         /* feet */
    float   tx, ty;           /* guest: where the host says she is */
    float   t, step, wait;
    int16_t hc, hr;           /* the chest: column, row of the ground under it */
} T;

void trader_reset(void) { memset(&T, 0, sizeof T); T.face = 1; T.hc = -1; T.wait = 1.0f; }
int  trader_here(void) { return T.here; }

/* two tiles of room, and something to stand on */
static int stand_ok(int c, int r) {
    if (c < 1 || c >= WCOLS - 1 || r < 3 || r >= WROWS - 1) return 0;
    uint8_t under = g_tiles[fg_at(c, r)].solid;
    return under && g_tiles[fg_at(c, r - 1)].solid != 1 && g_tiles[fg_at(c, r - 2)].solid != 1 && !BG_LIQ(bg_at(c, r - 1));
}
/* the chest she looks after: above ground, the one closest to where you start */
static int find_home(void) {
    int best = -1, bd = 1 << 30;
    for (int i = 0; i < MAX_CHESTS; i++) {
        const Chest *ch = &g_chests[i];
        if (ch->c < 0 || (!ch->c && !ch->r) || ch->r > world_surface_row_natural(ch->c) + 3) continue;
        int d = abs(ch->c - g_pl.spawn_c) + abs(ch->r - g_pl.spawn_r);
        if (d < bd) { bd = d; best = i; }
    }
    if (best < 0) { T.hc = -1; return 0; }
    T.hc = g_chests[best].c; T.hr = (int16_t)(g_chests[best].r + 2);
    return 1;
}
static void puff(void) {
    part_burst(T.x, T.y - 8, rgb(112, 224, 200), 10, 50);
    part_burst(T.x, T.y - 8, rgb(248, 232, 200), 8, 35);
}
static int arrive(void) {
    static const int8_t at[] = { 2, -2, 3, -1, 1, 0, 4, -3, 5, -4, -5 };
    for (int k = 0; k < (int)sizeof at; k++)
        for (int dr = 0; dr <= 4; dr++)
            for (int s = 1; s >= -1; s -= 2) {
                int c = T.hc + at[k], r = T.hr + dr * s;
                if (!stand_ok(c, r)) continue;
                T.x = c * TILE + 4.0f; T.y = r * TILE - 0.01f; T.vy = 0; T.walk = 0; T.wait = 2.0f; T.here = 1;
                puff();
                return 1;
            }
    return 0;
}
static void says_hello(void) {
    if (!T.toasted) { T.toasted = 1; ui_toast(NM_TRADER " THE TRADER IS HERE"); audio_sfx_at(SFX_COIN, 0.7f, T.x, T.y); }
}

void trader_tick(float dt) {
    T.t += dt;
    if (T.walk) T.step += dt;
    if (net_guest()) {
        float k = mote_clampf(dt * 8.0f, 0, 1);
        T.x += (T.tx - T.x) * k; T.y += (T.ty - T.y) * k;
        return;
    }
    static float look;
    int due = g_time > COMES && g_time < LEAVES;
    look -= dt;
    if (look <= 0 || look > 1.0f) {                        /* once a second: is the chest still there? */
        look = 1.0f;
        int home = find_home();
        if (T.here && !home) { puff(); T.here = 0; }
        if (!T.here && home && due && arrive()) says_hello();
    }
    if (!T.here) return;
    if (!due) { puff(); T.here = 0; T.toasted = 0; return; }

    /* fall or stand */
    T.vy += 480.0f * dt; if (T.vy > 200) T.vy = 200;
    float ny = T.y + T.vy * dt;
    if (world_stand_px((int)T.x, (int)ny, T.vy, T.y)) { ny = (float)(world_solid_px((int)T.x, (int)ny) ? world_top_px((int)T.x, (int)ny) : (int)ny / TILE * TILE) - 0.01f; T.vy = 0; }
    T.y = ny;
    int c = px_c(T.x), r = (int)(T.y + 1) / TILE;           /* r = the row she stands on */
    if (abs(r - T.hr) > 7 || abs(c - T.hc) > ROAM + 4 || g_tiles[fg_at(c, r - 1)].solid == 1) {
        T.here = 0; puff();                                /* fell down a shaft, or walled in */
        if (T.hc >= 0) arrive();
        return;
    }
    /* somebody is close: she stops and looks at them */
    float px = g_pl.x, py = g_pl.y, qx, qy;
    if (net_peer_pos(&qx, &qy) && fabsf(qx - T.x) < fabsf(px - T.x)) { px = qx; py = qy; }
    if (fabsf(px - T.x) < 26 && fabsf(py - T.y) < 20) {
        T.walk = 0; T.wait = 1.5f;
        if (fabsf(px - T.x) > 3) T.face = px > T.x ? 1 : -1;
        return;
    }
    T.wait -= dt;
    if (!T.walk) {
        if (T.wait > 0) return;
        T.walk = 1; T.step = 0; T.wait = mote_randf(1.0f, 2.8f);
        T.face = c > T.hc + 2 ? -1 : c < T.hc - 2 ? 1 : (mote_rand() & 1) ? 1 : -1;
        return;
    }
    if (T.wait <= 0) { T.walk = 0; T.wait = mote_randf(1.5f, 4.0f); return; }
    float nx = T.x + T.face * 17.0f * dt;
    int nc = px_c(nx + T.face * 4), go = 0;
    if (abs(nc - T.hc) > ROAM && (nc - T.hc) * T.face > 0) go = 0;
    else if (stand_ok(nc, r) || stand_ok(nc, r + 1)) go = 1;
    else if (stand_ok(nc, r - 1) && T.vy == 0) { go = 1; T.y -= TILE; }
    if (go) T.x = nx;
    else { T.walk = 0; T.wait = mote_randf(0.8f, 2.0f); T.face = (int8_t)-T.face; }
}

void trader_net_get(int *f, int *x, int *y) { *f = T.here | T.walk << 1 | (T.face < 0 ? 4 : 0); *x = (int)T.x; *y = (int)(T.y + 0.5f); }
void trader_net_set(int f, int x, int y) {
    int was = T.here;
    T.tx = (float)x; T.ty = (float)y - 0.01f; T.walk = (f >> 1) & 1; T.face = f & 4 ? -1 : 1; T.here = f & 1;
    if (T.here && !was) { T.x = T.tx; T.y = T.ty; puff(); says_hello(); }
    if (!T.here && was) { puff(); if (g_time > LEAVES || g_time < COMES) T.toasted = 0; }
}

void trader_draw(void) {
    if (!T.here) return;
    int f = T.walk ? 2 + ((int)(T.step * 7.0f) & 3) : fmodf(T.t, 3.1f) < 0.13f ? 1 : 0;
    MoteSprite s = {
        .img = &trader_img, .x = (int16_t)floorf(T.x - 8), .y = (int16_t)(floorf(T.y + 0.5f) - 16),
        .fx = (uint16_t)(f * 16), .fy = 0, .fw = 16, .fh = 16, .layer = 8, .flags = T.face < 0 ? MOTE_SPR_HFLIP : 0,
    };
    mote->scene2d_add(&s);
}

int trader_can_talk(void) {
    if (!T.here || g_state != GS_PLAY || ctl_here()) return 0;
    float dx = T.x - g_pl.x;
    if (fabsf(dx) > 17 || fabsf(T.y - g_pl.y) > 12 || (fabsf(dx) > 5 && dx * g_pl.facing < 0)) return 0;
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (g_en[i].kind && fabsf(g_en[i].x - g_pl.x) < 44 && fabsf(g_en[i].y - g_pl.y) < 32) return 0;
    return 1;
}
int trader_label_at(int *sx, int *sy) {
    if (!trader_can_talk()) return 0;
    *sx = (int)T.x - g_cam_x; *sy = (int)T.y - g_cam_y;
    return 1;
}

/* ---- what she buys and sells ---------------------------------------------------
 * Prices follow from what an explorer earns in play. tier: the best
 * pick you carry: 0 any, 1 copper, 2 iron, 3 gold or better. */
static const Ware k_wares[] = {
    { I_TORCH, 10, 8, 0 }, { I_ARROW, 20, 10, 0 }, { I_POTION_HEAL, 1, 12, 0 }, { I_ACORN, 3, 5, 0 },
    { I_RUN_TEA, 1, 15, 0 },
    { I_HOME_BELL, 1, 20, 1 }, { I_CHAIN, 5, 10, 1 }, { I_LANTERN, 1, 8, 1 },
    { I_CAVE_CHART, 1, 35, 2 }, { I_ARROW_FLAME, 20, 30, 2 },
    { I_POTION_HEAL, 5, 50, 3 }, { I_WALL_GLASS, 20, 12, 3 },
};
static int progress(void) {
    int p = 0;
    for (int i = 0; i < INV_SLOTS; i++) {
        const ItemDef *d = &g_items[g_pl.inv[i].item];
        if (g_pl.inv[i].count && d->kind == IK_PICK && d->power > p) p = d->power;
    }
    return p >= g_items[I_PICK_GOLD].power ? 3 : p >= g_items[I_PICK_IRON].power ? 2 : p >= g_items[I_PICK_COPPER].power ? 1 : 0;
}
int trader_wares(const Ware **out, int max) {
    int n = 0, p = progress();
    for (int i = 0; i < (int)(sizeof k_wares / sizeof *k_wares) && n < max; i++)
        if (k_wares[i].tier <= p) out[n++] = &k_wares[i];
    return n;
}
int trader_buy(const Ware *w) {
    if (inv_count(I_COIN) < w->price) return 1;
    inv_take(I_COIN, w->price);
    int left = inv_add(w->item, w->n);
    if (left) { inv_take(w->item, w->n - left); inv_add(I_COIN, w->price); return 2; }
    return 0;
}

/* finds and metals: `lot` of them for `coins` */
static const struct { uint8_t item, lot, coins; } k_worth[] = {
    { I_WOOD, 20, 1 }, { I_GEL, 5, 1 }, { I_LENS, 1, 2 }, { I_MUSHROOM, 1, 1 }, { I_STINGER, 1, 2 }, { I_SOUL, 1, 4 }, { I_CURSED_CHUNK, 1, 3 },
    { I_COPPER_ORE, 6, 1 }, { I_IRON_ORE, 3, 1 }, { I_GOLD_ORE, 2, 1 }, { I_DEMONITE_ORE, 1, 1 }, { I_HELLSTONE, 1, 1 }, { I_OBSIDIAN, 4, 1 },
    { I_COPPER_BAR, 1, 1 }, { I_IRON_BAR, 1, 2 }, { I_GOLD_BAR, 1, 3 }, { I_DEMONITE_BAR, 1, 5 }, { I_HELL_BAR, 1, 6 },
};
int trader_worth(uint8_t item, int *lot) {
    *lot = 1;
    for (int i = 0; i < (int)(sizeof k_worth / sizeof *k_worth); i++)
        if (k_worth[i].item == item) { *lot = k_worth[i].lot; return k_worth[i].coins; }
    int k = g_items[item].kind;                            /* a used weapon or armour: half of its metal */
    if (k != IK_SWORD && k != IK_BOW && k != IK_AXE && k != IK_ARMOR_HEAD && k != IK_ARMOR_BODY && k != IK_ARMOR_LEGS) return 0;
    for (int i = 0; i < g_nrecipes; i++) {
        if (g_recipes[i].out != item) continue;
        int v = 0;
        for (int j = 0; j < 3; j++)
            for (int q = 0; q < (int)(sizeof k_worth / sizeof *k_worth); q++)
                if (g_recipes[i].in[j].item && k_worth[q].item == g_recipes[i].in[j].item)
                    v += g_recipes[i].in[j].n * k_worth[q].coins * 10 / k_worth[q].lot;
        return v / 20;
    }
    return 0;
}
int trader_sell(uint8_t item) {
    int lot, coins = trader_worth(item, &lot);
    if (!coins || inv_count(item) < lot) return 1;
    inv_take(item, lot);
    int left = inv_add(I_COIN, coins);
    if (left) { inv_take(I_COIN, coins - left); inv_add(item, lot); return 2; }
    return 0;
}
