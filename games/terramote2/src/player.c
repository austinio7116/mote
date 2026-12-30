/* TerraMote — player: physics, mining/placing/combat, inventory, crafting,
 * and the palette-swap character recolouring. */
#include "terra.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "player.anim.h"      /* player_img/_sheet + clips: player_idle/walk/jump/swing */
#include "hair.h"             /* hair_img: drawn styles, 12x10 cells */
#include "player_meta.h"      /* generated per-frame head offsets */
#include "items.h"            /* the 16x16 pictures of all items, 8 to a row */
#include "weapons_small_a.h"
#include "weapons_small_b.h"
#include "weapons_small_c.h"
/* The weapons, shared out over three sheets each so that none has more than 256 colours. big: 32x32,
 * looking right; hand: 20 wide, the slanted picture (20 tall) above the upright one (26 tall). */
#include "weapons_big_a.h"
#include "weapons_big_b.h"
#include "weapons_big_c.h"
#include "weapons_big_d.h"
#include "weapons_big_e.h"
#include "weapons_hand_e.h"
#include "weapons_hand_a.h"
#include "weapons_hand_b.h"
#include "weapons_hand_c.h"
#include "weapons_hand_d.h"
static const MoteImage *const k_big_img[5] = { &weapons_big_a_img, &weapons_big_b_img, &weapons_big_c_img, &weapons_big_d_img, &weapons_big_e_img };
static const MoteImage *const k_hand_img[5] = { &weapons_hand_a_img, &weapons_hand_b_img, &weapons_hand_c_img, &weapons_hand_d_img, &weapons_hand_e_img };
static const uint8_t k_big_at[][2] = {
#include "weapons_big_at.inc"
}, k_hand_at[][2] = {
#include "weapons_hand_at.inc"
};
#ifndef HAND_PIC
#define HAND_PIC 1
#endif
#include "bow.inc"
static const uint8_t k_hand_style[] = {
#include "weapons_style.inc"
};
#define HAS_HAND(c) (HAND_PIC && (c) >= 0 && k_hand_at[c][0] < 5)

#include "pieces_icons.h"
#include "demon_items.h"
const MoteImage *item_icon(int k, int *x, int *y) {         /* the order is the one of design/make_items.py */
    if (k >= I_RAIL_WOOD && k <= I_SLOPE_LOW) { k -= I_RAIL_WOOD; *x = k % 8 * 16; *y = k / 8 * 16; return &pieces_icons_img; }
    if (k == I_SUSPICIOUS_EYE || k == I_LENS || k >= I_HOOK_CHAIN) { *x = (k == I_LENS ? 2 : k == I_SUSPICIOUS_EYE ? 0 : k == I_HOOK_CHAIN ? 1 : k - I_BONE_HORN + 3) * 16; *y = 0; return &demon_items_img; }
    int w = 1;
    if (k >= I_PICK_WOOD && k <= I_BOW_MOLTEN) k -= I_PICK_WOOD;
    else if (k > I_CHAIN && k < I_WALL_WOOD) k -= I_CHAIN + 1 - 16;
    else { w = 0; k -= k > I_CHAIN ? 103 : k > I_BOW_MOLTEN ? 16 : 0; }
    static const MoteImage *const sheet[3] = { &weapons_small_a_img, &weapons_small_b_img, &weapons_small_c_img };
    const MoteImage *im = w ? sheet[k / 40] : &items_img;
    if (w) k %= 40;                                  /* 40 weapons to a sheet */
    *x = k % 8 * 16; *y = k / 8 * 16;
    return im;
}

Player g_pl;

/* co-op: while a menu is open the world keeps running — the player ticks with
 * physics but reads NO input (a zeroed state) so they just stand/fall */
uint8_t g_pl_freeze;
static MoteInput s_fin;                  /* new controls: the buttons as the explorer gets them */
static uint8_t s_use_fin;
static const MoteInput *pin(void) {
    static const MoteInput k_zero;
    return g_pl_freeze ? &k_zero : s_use_fin ? &s_fin : mote->input();
}
static uint8_t s_act;                    /* new controls: the tool or weapon in use, when it is not the one chosen */
uint8_t player_item(void) { return s_act && g_pl.use_t > 0 ? s_act : g_pl.inv[g_pl.hot].item; }

extern uint8_t g_ctl_old, g_build_on, g_bar_open;
void ctl_drop(void);
static uint8_t s_rb; static int8_t s_snap_f;
static int moving_(const MoteInput *in) { return mote_pressed(in, MOTE_BTN_LEFT) || mote_pressed(in, MOTE_BTN_RIGHT); }

/* reticle: the affected TILE + the precise crosshair point (drawn by ui) */
int   g_ret_c, g_ret_r;
float g_aim_x, g_aim_y;

/* Liero-style continuous aim: an angle you rotate with UP/DOWN. 0 = level in the
 * facing direction, +pi/2 = straight up, -pi/2 = straight down. Everything
 * (mining, placing, the bow, the grapple) targets along this. */
static float s_aim_ang;
#define AIM_RATE  2.7f          /* radians/sec while UP/DOWN held */
#define AIM_MAX   1.5708f       /* +/- 90 degrees */
static void aim_dir(float *dx, float *dy) {
    *dx = g_pl.facing * cosf(s_aim_ang);
    *dy = -sinf(s_aim_ang);
}

/* ---- recolourable RAM copies of the body atlas + hair sheet -------------- */
static uint16_t s_tone[2][5];            /* you, the friend: shirt light, middle, dark, skin, its shade: for arms drawn apart */
static uint16_t *s_body_px;              /* arena: player atlas copy */
static uint16_t *s_hair_px;              /* arena: hair sheet copy */
static MoteImage s_body_img, s_hair_img;
static MoteAnimPlayer s_anim;
static const MoteAnimClip *s_clip;
/* shooting and casting: the arm stays out in front, where the weapon is held */
static const MoteAnimFrame s_aim_fr[1] = { {12, 100, 0} };
static const MoteAnimClip s_aim_clip = { "aim", s_aim_fr, 1, 0, 0, 0 };
static const MoteAnimClip *use_clip(uint8_t item);
static int big_cell(uint8_t item);
static float s_drop_t;                   /* platform drop-through timer */
static float s_knock_t;                  /* knockback slide lock (NOT the long spawn i-frames) */
static float s_heal_cd;
static float s_tea_t;                 /* seconds of running tea left */
int g_dead_coins;

/* reserved palette slots as baked (must match design/make_creatures.py) */
static const uint16_t k_slot[17] = {
    LIT(MOTE_RGB565(248, 216, 184)), LIT(MOTE_RGB565(232, 184, 144)), LIT(MOTE_RGB565(184, 128, 104)),   /* skin: light, middle, shade */
    LIT(MOTE_RGB565(184, 128, 72)),  LIT(MOTE_RGB565(136, 88, 40)),   LIT(MOTE_RGB565(88, 56, 32)),      /* hair */
    LIT(MOTE_RGB565(232, 104, 88)),  LIT(MOTE_RGB565(192, 64, 56)),   LIT(MOTE_RGB565(136, 40, 56)),     /* shirt */
    LIT(MOTE_RGB565(72, 96, 192)),   LIT(MOTE_RGB565(40, 56, 128)),                                      /* trousers */
    LIT(MOTE_RGB565(224, 168, 104)), LIT(MOTE_RGB565(56, 32, 24)),    LIT(MOTE_RGB565(112, 136, 224)),   /* hair: gleam, deepest; trousers: light edge */
    LIT(MOTE_RGB565(88, 48, 48)), LIT(MOTE_RGB565(80, 24, 40)), LIT(MOTE_RGB565(24, 32, 80)),            /* the dark edge of skin, shirt, trousers */
};
#define HAIR_HELM 13                     /* hair cell 13 is the helmet */

/* character builder choices */
const uint16_t g_skin_opts[4]  = { MOTE_RGB565(232,190,150), MOTE_RGB565(200,150,110),
                                   MOTE_RGB565(150,100,70),  MOTE_RGB565(105,70,50) };
const uint16_t g_hair_opts[8]  = { MOTE_RGB565(60,40,26),  MOTE_RGB565(140,88,40),
                                   MOTE_RGB565(220,180,80), MOTE_RGB565(200,80,40),
                                   MOTE_RGB565(40,40,48),  MOTE_RGB565(200,200,210),
                                   MOTE_RGB565(90,160,90), MOTE_RGB565(150,90,190) };
const uint16_t g_cloth_opts[8] = { MOTE_RGB565(196,64,60), MOTE_RGB565(70,110,220),
                                   MOTE_RGB565(60,160,80), MOTE_RGB565(220,170,50),
                                   MOTE_RGB565(150,90,190),MOTE_RGB565(220,220,226),
                                   MOTE_RGB565(70,70,80),  MOTE_RGB565(130,90,50) };

/* one step lighter (warmer) or darker (cooler) than a chosen colour */
static uint16_t tone565(uint16_t c, int up) {
    int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
    if (up) { r += (31 - r) * 9 / 24 + 1; g += (63 - g) * 8 / 24 + 1; b += (31 - b) * 6 / 24; }
    else    { r = r * 15 / 24; g = g * 14 / 24; b = b * 17 / 24; }
    if (r > 31) r = 31; if (g > 63) g = 63; if (b > 31) b = 31;
    return LIT((uint16_t)((r << 11) | (g << 5) | b));
}

/* armor tints (helmet covers hair; mail covers shirt; greaves cover pants) */
static uint16_t armor_col(uint8_t item) {
    switch (item) {
    case I_HELM_COPPER: case I_MAIL_COPPER: case I_LEGS_COPPER: return MOTE_RGB565(198, 112, 42);
    case I_HELM_IRON:   case I_MAIL_IRON:   case I_LEGS_IRON:   return MOTE_RGB565(176, 176, 186);
    case I_HELM_GOLD:   case I_MAIL_GOLD:   case I_LEGS_GOLD:   return MOTE_RGB565(236, 196, 44);
    case I_HELM_MOLTEN: case I_MAIL_MOLTEN: case I_LEGS_MOLTEN: return MOTE_RGB565(235, 90, 30);
    case I_BONE_CLOAK: return MOTE_RGB565(206, 190, 150);
    }
    return 0;
}

/* colour remap over the baked atlas pixels, into a caller-owned buffer pair —
 * the local player and the co-op friend each keep their own recoloured copy */
static void build_palette_into(uint16_t *body_px, uint16_t *hair_px,
                               uint8_t skin_col, uint8_t hair_col,
                               uint8_t shirt_col, uint8_t pants_col,
                               const uint8_t *armor) {
    uint16_t skin  = g_skin_opts[skin_col & 3];
    uint16_t hair  = g_hair_opts[hair_col & 7];
    uint16_t shirt = g_cloth_opts[shirt_col & 7];
    uint16_t pants = g_cloth_opts[pants_col & 7];
    if (armor[0]) hair  = armor_col(armor[0]);
    if (armor[1]) shirt = armor_col(armor[1]);
    if (armor[2]) pants = armor_col(armor[2]);
    const uint16_t to[17] = { tone565(skin, 1), LIT(skin), tone565(skin, 0), tone565(hair, 1), LIT(hair), tone565(hair, 0),
                              tone565(shirt, 1), LIT(shirt), tone565(shirt, 0), LIT(pants), tone565(pants, 0),
                              tone565(tone565(hair, 1), 1), tone565(tone565(hair, 0), 0), tone565(pants, 1),
                              tone565(tone565(skin, 0), 0), tone565(tone565(shirt, 0), 0), tone565(tone565(pants, 0), 0) };
    uint16_t *tn = s_tone[body_px != s_body_px]; tn[0] = to[6]; tn[1] = to[7]; tn[2] = to[8]; tn[3] = to[1]; tn[4] = to[2];
    int n = player_img.w * player_img.h;
    for (int i = 0; i < n; i++) {
        uint16_t px = player_img.format ? mote_img_texel(&player_img, i % player_img.w, i / player_img.w)
                                        : player_img.pixels[i];
        for (int k = 0; k < 17; k++) if (px == k_slot[k]) { px = to[k]; break; }
        body_px[i] = px;
    }
    n = hair_img.w * hair_img.h;
    for (int i = 0; i < n; i++) {
        uint16_t px = hair_img.format ? mote_img_texel(&hair_img, i % hair_img.w, i / hair_img.w)
                                      : hair_img.pixels[i];
        for (int k = 0; k < 17; k++) if (px == k_slot[k]) { px = to[k]; break; }
        hair_px[i] = px;
    }
}

void player_build_palette(void) {
    build_palette_into(s_body_px, s_hair_px,
                       g_pl.skin_col, g_pl.hair_col, g_pl.shirt_col, g_pl.pants_col, g_pl.armor);
    s_body_img = (MoteImage){ s_body_px, player_img.w, player_img.h, MOTE_KEY_MAGENTA, 0 };
    s_hair_img = (MoteImage){ s_hair_px, hair_img.w, hair_img.h, MOTE_KEY_MAGENTA, 0 };
}

/* Immediate-mode draw of the recoloured character (body + hair overlay) into an
 * fb at (px,py) for logical animation cell `cell` (0..PLAYER_FRAMES-1). Uses the
 * SAME packed-grid addressing (player_sheet) and per-frame head offset as
 * player_draw() — the character creator preview calls this so there is ONE
 * renderer. NB: player_img is the anim-packed atlas (a grid, e.g. 3x3), NOT a
 * flat 9x1 strip, so the cell must be resolved through the sheet, not cell*tile_w. */
void player_blit_frame(uint16_t *fb, int px, int py, int cell) {
    int cols = mote_anim_cols(&player_sheet);
    int fx = (cell % cols) * player_sheet.tile_w;
    int fy = (cell / cols) * player_sheet.tile_h;
    mote->blit(fb, &s_body_img, px, py, fx, fy,
               player_sheet.tile_w, player_sheet.tile_h, 0, 0, MOTE_FB_H);
    int hs = g_pl.armor[0] ? HAIR_HELM : g_pl.hair_style < 13 ? g_pl.hair_style : -1;
    if (hs >= 0) {
        int dx = cell < PLAYER_FRAMES ? player_head_dx[cell] : 0;
        int dy = cell < PLAYER_FRAMES ? player_head_dy[cell] : 0;
        mote->blit(fb, &s_hair_img, px + dx, py + dy,
                   hs * 12, 0, 12, 10, 0, 0, MOTE_FB_H);
    }
}

/* the same figure, z times as large */
void player_blit_big(uint16_t *fb, int px, int py, int cell, int z);
void player_blit_big(uint16_t *fb, int px, int py, int cell, int z) {
    int cols = mote_anim_cols(&player_sheet), fx = (cell % cols) * 12, fy = (cell / cols) * 16;
    int hs = g_pl.armor[0] ? HAIR_HELM : g_pl.hair_style < 13 ? g_pl.hair_style : -1;
    for (int y = 0; y < 16 * z; y++)
        for (int x = 0; x < 12 * z; x++) {
            int u = x / z, v = y / z, hu = u - player_head_dx[cell], hv = v - player_head_dy[cell];
            uint16_t p = MOTE_KEY_MAGENTA;
            if (hs >= 0 && hu >= 0 && hu < 12 && hv >= 0 && hv < 10) p = s_hair_px[hv * hair_img.w + hs * 12 + hu];
            if (p == MOTE_KEY_MAGENTA) p = s_body_px[(fy + v) * player_img.w + fx + u];
            if (p != MOTE_KEY_MAGENTA && (unsigned)(px + x) < MOTE_FB_W && (unsigned)(py + y) < MOTE_FB_H) fb[(py + y) * MOTE_FB_W + px + x] = p;
        }
}

void player_alloc(void);
void player_alloc(void) {
    s_body_px = (uint16_t *)mote->alloc(player_img.w * player_img.h * 2);
    s_hair_px = (uint16_t *)mote->alloc(hair_img.w * hair_img.h * 2);
}

/* ---- co-op friend: second recolour + its own animation player ------------- */
static uint16_t *s_body2_px, *s_hair2_px;
static MoteImage s_body2_img, s_hair2_img;
static MoteAnimPlayer s_anim2;
static const MoteAnimClip *s_clip2;
static uint8_t s_net_hair_style = 255;

void player_net_alloc(void) {
    s_body2_px = (uint16_t *)mote->alloc(player_img.w * player_img.h * 2);
    s_hair2_px = (uint16_t *)mote->alloc(hair_img.w * hair_img.h * 2);
}

void player_net_palette(const uint8_t *app) {   /* hair_style,hair_col,skin,shirt,pants,armor[3] */
    s_net_hair_style = app[5] ? HAIR_HELM : app[0] < 13 ? app[0] : 255;
    build_palette_into(s_body2_px, s_hair2_px, app[2], app[1], app[3], app[4], app + 5);
    s_body2_img = (MoteImage){ s_body2_px, player_img.w, player_img.h, MOTE_KEY_MAGENTA, 0 };
    s_hair2_img = (MoteImage){ s_hair2_px, hair_img.w, hair_img.h, MOTE_KEY_MAGENTA, 0 };
}

/* ------------------------------------------------------------- inventory ---- */
int inv_add(uint8_t item, int n) {
    if (!item) return 0;
    int stack = g_items[item].stack;
    for (int i = 0; i < INV_SLOTS && n > 0; i++)         /* top up stacks */
        if (g_pl.inv[i].item == item && g_pl.inv[i].count < stack) {
            int put = stack - g_pl.inv[i].count; if (put > n) put = n;
            g_pl.inv[i].count += put; n -= put;
        }
    for (int i = 0; i < INV_SLOTS && n > 0; i++)         /* then empty slots */
        if (!g_pl.inv[i].item || !g_pl.inv[i].count) {
            int put = n > stack ? stack : n;
            g_pl.inv[i] = (Slot){ item, (uint8_t)put }; n -= put;
        }
    return n;
}
int inv_count(uint8_t item) {
    int n = 0;
    for (int i = 0; i < INV_SLOTS; i++)
        if (g_pl.inv[i].item == item) n += g_pl.inv[i].count;
    return n;
}
void inv_take(uint8_t item, int n) {
    for (int i = INV_SLOTS - 1; i >= 0 && n > 0; i--)
        if (g_pl.inv[i].item == item) {
            int take = g_pl.inv[i].count < n ? g_pl.inv[i].count : n;
            g_pl.inv[i].count -= take; n -= take;
            if (!g_pl.inv[i].count) g_pl.inv[i].item = I_NONE;
        }
}

int stations_near(void) {
    int mask = 1 << ST_NONE;
    int pc = px_c(g_pl.x), pr = (int)(g_pl.y - 8) / TILE;
    for (int r = pr - 3; r <= pr + 3; r++)
        for (int c = pc - 4; c <= pc + 4; c++) {
            uint8_t t = fg_at(c, r);
            if (t == T_WORKBENCH) mask |= 1 << ST_WORKBENCH;
            else if (t == T_FURNACE) mask |= 1 << ST_FURNACE;
            else if (t == T_ANVIL) mask |= 1 << ST_ANVIL;
            else if (t == T_ALTAR) mask |= 1 << ST_ALTAR;
        }
    return mask;
}
/* materials: the bag, and with the new controls the chests within a few steps */
static int chest_near(const Chest *ch) {
    if (g_ctl_old || ch->c < 0) return 0;
    int dc = ch->c - px_c(g_pl.x), dr = ch->r - (int)(g_pl.y - 8) / TILE;
    return dc >= -9 && dc <= 8 && dr >= -6 && dr <= 6;
}
int mat_count(uint8_t item) {
    int n = inv_count(item);
    if (!g_ctl_old) for (int i = 0; i < MAX_CHESTS; i++) if (chest_near(&g_chests[i]))
        for (int s = 0; s < CHEST_SLOTS; s++) if (g_chests[i].s[s].item == item) n += g_chests[i].s[s].count;
    return n;
}
static void mat_take(uint8_t item, int n) {
    int b = inv_count(item); if (b > n) b = n;
    inv_take(item, b); n -= b;
    if (n > 0) for (int i = 0; i < MAX_CHESTS; i++) if (chest_near(&g_chests[i]))
        for (int s = 0; s < CHEST_SLOTS && n > 0; s++) {
            Slot *q = &g_chests[i].s[s]; if (q->item != item) continue;
            int k = q->count < n ? q->count : n;
            q->count = (uint8_t)(q->count - k); n -= k; if (!q->count) q->item = I_NONE;
            net_ev_chest(g_chests[i].c, g_chests[i].r, s, q->item, q->count);
        }
}
int craft_can(const Recipe *rc) {
    if (!((stations_near() >> rc->station) & 1)) return 0;
    for (int i = 0; i < 3; i++)
        if (rc->in[i].item && mat_count(rc->in[i].item) < rc->in[i].n) return 0;
    return 1;
}
void craft_do(const Recipe *rc) {
    for (int i = 0; i < 3; i++)
        if (rc->in[i].item) mat_take(rc->in[i].item, rc->in[i].n);
    int left = inv_add(rc->out, rc->out_n);
    if (left && !g_ctl_old) drops_add(rc->out, left, g_pl.x, g_pl.y - 12);         /* bag full: it falls at your feet */
    audio_sfx(SFX_CRAFT, 1.0f);
}
/* how many times this recipe could be made right now (limited by ingredients) */
int craft_max(const Recipe *rc) {
    if (!((stations_near() >> rc->station) & 1)) return 0;
    int m = 999;
    for (int i = 0; i < 3; i++)
        if (rc->in[i].item) {
            int c = mat_count(rc->in[i].item) / rc->in[i].n;
            if (c < m) m = c;
        }
    return m == 999 ? 0 : m;
}

/* --------------------------------------------------------------- physics ---- */
#define P_HW    3.0f          /* half width  (7px box)  */
#define P_BH    13            /* body height (feet->head) */
#define P_MOVE  56.0f
#define P_JUMP  (-172.0f)
#define P_GRAV  620.0f
#define P_FALLM 270.0f

/* grappling hook (Wormote-style pendulum, auto-reeled so it also hauls you up) */
#define GRAP_SPEED   250.0f      /* hook fly speed */
#define GRAP_RANGE   104.0f      /* max reach (13 tiles) */
static int chain_held(void) { return g_pl.inv[g_pl.hot].item == I_HOOK_CHAIN; }      /* the Howler's: reaches further, flies and pulls faster */
#define GRAP_FAR      (chain_held() ? 152.0f : GRAP_RANGE)
#define GRAP_REEL     50.0f      /* auto reel-in px/s (pull toward the anchor) */
#define GRAP_REEL_UP  90.0f      /* hold UP to climb faster */
#define GRAP_MINLEN    9.0f
#define GRAP_GRAV    340.0f      /* softened gravity while swinging */
#define GRAP_SWING   300.0f      /* LEFT/RIGHT swing accel */

static int solid_at(float x, float y) { return world_solid_px((int)x, (int)y); }

static int body_free(float x, float y) {   /* would the body fit at feet (x,y)? */
    for (int dy = 2; dy < P_BH; dy += 4) {
        if (solid_at(x - P_HW, y - dy) || solid_at(x + P_HW, y - dy)) return 0;
    }
    if (solid_at(x - P_HW, y - (P_BH - 1)) || solid_at(x + P_HW, y - (P_BH - 1))) return 0;
    return 1;
}

/* ---- stairs: the line runs from corner to corner of the tile and the higher foot stands on it, so floors
 * and flights meet without a jolt. Walking on is enough to go up or down; DOWN, then sideways, walks past the foot of
 * a flight, DOWN + A drops through it, a jump from below passes it, as with platforms. */
static uint8_t s_on_stairs;
static int s_lean;                           /* -1 past or down, 1 straight across: UP or DOWN pressed, then the thumb slid on to the side */
static void lean_tick(const MoteInput *in, float dt) {
    static float gap;
    int y = mote_pressed(in, MOTE_BTN_UP) - mote_pressed(in, MOTE_BTN_DOWN);
    if (y) { s_lean = y; gap = 0; }
    else if (mote_pressed(in, MOTE_BTN_LEFT) || mote_pressed(in, MOTE_BTN_RIGHT)) gap = 0;
    else if ((gap += dt) > 0.22f) s_lean = 0;
}
static int stairs_feet(float x, float y0, float y1, float *y) {
    float a, b; int p = world_stairs(x - P_HW + 1, y0, y1, &a), q = world_stairs(x + P_HW - 1, y0, y1, &b);
    if (p && q) *y = a < b ? a : b; else if (p) *y = a; else if (q) *y = b;
    return p | q;
}
static int floor_top(int ny) {               /* top of what the feet at height ny have landed on */
    int l = (int)(g_pl.x - P_HW + 1), r = (int)(g_pl.x + P_HW - 1), t = ny / TILE * TILE;
    int a = world_solid_px(l, ny) ? world_top_px(l, ny) : -1, b = world_solid_px(r, ny) ? world_top_px(r, ny) : -1;
    if (a < 0 && b < 0) return t;            /* platform, branch */
    return a < 0 ? b : b < 0 ? a : a < b ? a : b;
}
/* UP, then sideways, at the top of a flight with a platform or floor beyond it: straight across */
static int stairs_across(float x) {
    int yy = (int)(g_pl.y + 0.5f), r = yy / TILE, d = g_pl.facing;
    if ((yy & 7) || s_lean <= 0) return 0;
    for (int k = -1; k <= 1; k += 2) {
        int c = (int)(x + k * (P_HW - 1)) / TILE;
        if (IS_STAIR(fg_at(c, r)) && g_tiles[fg_at(c + d, r)].solid && g_tiles[fg_at(c - d, r)].solid) return 1;
    }
    return 0;
}
/* one step sideways to nx; 1 = the flight carries it, at height *y */
static int stairs_step(float nx, float dt, float *y) {
    float lim = fabsf(g_pl.vx) * dt + 0.6f, s; int d = g_pl.vx > 0 ? 1 : -1;
    if (!s_on_stairs && s_lean < 0) return 0;
    if (!stairs_feet(nx, g_pl.y - lim, g_pl.y + lim, &s)) return 0;
    if (s > g_pl.y + 0.01f || !s_on_stairs) {
        int yy = (int)(g_pl.y + 0.5f), l = (int)(nx - P_HW + 1), r = (int)(nx + P_HW - 1);
        if (s > g_pl.y + 0.01f && (world_solid_px(l, yy) || world_solid_px(r, yy))) return 0;      /* a floor still carries one foot */
        if (!s_on_stairs) {
            if (s < g_pl.y - 0.01f) {                        /* onto the first step: only when it rises ahead */
                uint8_t t = fg_at((int)(nx + d * (P_HW - 1)) / TILE, (int)(g_pl.y - 0.5f) / TILE);
                if (!IS_STAIR(t) || STAIR_UP(t) != (d > 0)) return 0;
            } else if (stairs_across(nx)) { *y = g_pl.y; return 1; }
        }
    }
    float m = nx + d * P_HW;                 /* walls beside, and the ceiling over the middle: two tiles of room are enough */
    if (solid_at(m, s - 6) || solid_at(m, s - 9) || solid_at(nx, s - (P_BH - 1))) return 0;
    *y = s;
    return 1;
}
static int stairs_land(float ny, int was_ground, int was_stairs, float *y) {
    if (was_ground && !was_stairs && stairs_across(g_pl.x)) { *y = (float)(int)(g_pl.y + 0.5f); return 2; }
    if (was_ground && !was_stairs) {         /* on a floor beside a flight: the floor decides */
        if (s_lean < 0) return 0;
        return stairs_feet(g_pl.x, g_pl.y - 0.02f, ny, y);
    }
    return stairs_feet(g_pl.x, g_pl.y - 2.0f, ny, y);
}

void player_reset(int full) {
    if (full) {
        memset(&g_pl, 0, sizeof(g_pl));
        g_pl.maxhp = 100;
        g_pl.hair_col = 1; g_pl.shirt_col = 0; g_pl.pants_col = 1;
        inv_add(I_PICK_WOOD, 1);
        inv_add(I_AXE_WOOD, 1);
        inv_add(I_SWORD_WOOD, 1);
        inv_add(I_GRAPPLE, 1);
        inv_add(I_TORCH, 5);
    }
    g_pl.hp = g_pl.maxhp;
    s_aim_ang = 0.0f;
    g_pl.grap = 0;
    g_asleep = 0;
    if (!full && g_pl.at_bed == AT_BED && !bed_there()) {     /* the bed is gone: back to where the world began */
        g_pl.at_bed = 0; g_pl.spawn_c = WCOLS / 2; g_pl.spawn_r = (int16_t)(world_surface_row(WCOLS / 2) - 1);
        ui_toast("YOUR BED IS GONE");
    }
    g_pl.x = g_pl.spawn_c * TILE + 4.0f;
    g_pl.y = (g_pl.spawn_r + 1) * TILE - 0.01f;
    g_pl.vx = g_pl.vy = 0;
    g_pl.facing = 1;
    g_pl.iframes = 2.0f;
    s_tea_t = 0;
    s_knock_t = 0;                       /* spawn free to move — no leftover knockback lock */
    g_pl.use_t = 0; g_pl.mine_c = -1; g_pl.breath = 8.0f;
    s_clip = 0;
    mote_anim_play(&s_anim, &player_idle);
    player_build_palette();
}

static const MoteAnimClip *use_clip(uint8_t item) {
    int c = big_cell(item);
    return g_items[item].kind != IK_BOW ? &player_swing : c >= 0 && k_hand_style[c] == 1 ? &player_aimbow : &s_aim_clip;
}
/* packed cell of a swing: arm back, over the head, out in front; -1 = this is no swing */
static int swing_cell(uint8_t item, float use_t) {
    int k = g_items[item].kind;
    if (use_t <= 0 || !(k == IK_PICK || k == IK_AXE || k == IK_SWORD || k == IK_HAMMER)) return -1;
    float ph = 1.0f - use_t * 30.0f / g_items[item].speed;
    return ph < 0.3f ? 10 : ph < 0.55f ? 11 : 12;
}

static void set_clip(const MoteAnimClip *c) {
    if (s_clip != c) { s_clip = c; mote_anim_play(&s_anim, c); }
}

void player_damage(int dmg, float kx) {
    if (g_pl.iframes > 0 || g_state == GS_DEAD) return;
    int defense = 0;
    for (int i = 0; i < 3; i++) if (g_pl.armor[i]) defense += g_items[g_pl.armor[i]].power;
    dmg -= defense / 2;
    if (dmg < 1) dmg = 1;
    g_pl.hp -= dmg;
    g_pl.iframes = 0.9f;
    g_pl.vx = kx; g_pl.vy = -90.0f;
    if (!g_ctl_old) { g_build_on = 0; s_rb = 0; }              /* a blow ends building */
    s_knock_t = 0.45f;                    /* lock movement to the knockback slide, briefly */
    ftext_add(g_pl.x, g_pl.y - 24, dmg, rgb(255, 80, 60));
    part_burst(g_pl.x, g_pl.y - 10, rgb(200, 40, 40), 5, 60);
    audio_sfx(SFX_HURT, 1.0f);
    mote->rumble(0.5f, 120);
    if (g_pl.hp <= 0) {
        g_pl.hp = 0;
        g_state = GS_DEAD;
        /* drop half your coins where you fell */
        int coins = inv_count(I_COIN) / 2;
        g_dead_coins = coins;
        inv_take(I_COIN, coins);
        for (; coins > 0; coins -= 99) drops_add(I_COIN, coins > 99 ? 99 : coins, g_pl.x, g_pl.y - 10);
        audio_sfx(SFX_KILL, 1.0f);
    }
}

/* ------------------------------------------------------------ use / mine ---- */
/* Cast a short ray from the chest along the aim angle and pick the target tile:
 * mining/tools lock to the first solid the ray meets; block-placing lands on the
 * last air cell before that solid (so you build onto the surface you point at).
 * The crosshair (g_aim_x/y) is the target tile centre. */
/* the wall placement rule, shared by targeting and use_item */
static int wall_attach_ok(int c, int r) {
    static const int8_t nb4[4][2] = { {1,0},{-1,0},{0,1},{0,-1} };
    for (int k = 0; k < 4; k++) {
        int cc = c + nb4[k][0], rr = r + nb4[k][1];
        if (BG_WALL(bg_at(cc, rr)) || g_tiles[fg_at(cc, rr)].solid == 1) return 1;
    }
    return 0;
}
static int wall_placeable(int c, int r) {
    return g_tiles[fg_at(c, r)].solid != 1 && !BG_WALL(bg_at(c, r)) && wall_attach_ok(c, r);
}

static void pick_target(void) {
    float dx, dy; aim_dir(&dx, &dy);
    float hx = g_pl.x, hy = g_pl.y - 8.0f;
    uint8_t held = g_pl.inv[g_pl.hot].item;
    int kind = g_items[held].kind;
    int reach = (kind == IK_BLOCK || kind == IK_WALL) ? 3 : held == I_RIFT_PICK ? 9 : 5;  /* tiles */
    if (kind == IK_WALL) {
        /* back walls scan NEAR to FAR for the first cell missing one — your own
         * cell counts, and torches/lanterns/furniture don't block the ray — so
         * painting auto-hops the cursor to the next gap after every placement */
        int ac = -1, ar = -1, lc = -1000, lr = -1000;
        for (int d = 0; d <= reach * TILE; d += 3) {
            int cc = px_c(hx + dx * d), rr = (int)(hy + dy * d) / TILE;
            if (cc == lc && rr == lr) continue;
            lc = cc; lr = rr;
            if (g_tiles[fg_at(cc, rr)].solid == 1) break;     /* ray ends in rock */
            ac = cc; ar = rr;                                 /* deepest open cell */
            if (wall_placeable(cc, rr)) break;                /* first gap wins */
        }
        g_ret_c = ac >= 0 ? ac : px_c(hx);
        g_ret_r = ac >= 0 ? ar : (int)hy / TILE;
        g_aim_x = g_ret_c * TILE + TILE / 2;
        g_aim_y = g_ret_r * TILE + TILE / 2;
        return;
    }
    int hitc = -1, hitr = -1;
    int lc = px_c(hx), lr = (int)hy / TILE;
    int ac = lc, ar = lr;      /* last empty cell — seed with the chest's own cell so
                                  a blocker in the very next step (e.g. a platform you
                                  stand on) still yields the air cell above it */
    for (int d = 6; d <= reach * TILE; d += 3) {
        int cc = px_c(hx + dx * d), rr = (int)(hy + dy * d) / TILE;
        if (cc == lc && rr == lr) continue;
        lc = cc; lr = rr;
        uint8_t t = fg_at(cc, rr);
        /* the axe locks onto choppable wood (tree trunks/leaves/furniture are
         * non-solid, so a plain solid check would pass straight through them);
         * the HAMMER locks onto back walls (its whole job); BLOCKS also stop on
         * PLATFORMS, so the cursor lands on the cell just above a platform and
         * you can build/place furniture on it (platforms as floors) */
        int blocking = (kind == IK_AXE)    ? (g_tiles[t].axe || g_tiles[t].solid == 1)
                     : (kind == IK_HAMMER) ? (g_tiles[t].solid == 1 || BG_WALL(bg_at(cc, rr)))
                     : (kind == IK_BLOCK)  ? (g_tiles[t].solid != 0)
                                           : (g_tiles[t].solid == 1);
        if (blocking) { hitc = cc; hitr = rr; break; }
        ac = cc; ar = rr;                                     /* last empty cell */
    }
    if (kind == IK_BLOCK) {
        if (ac >= 0) { g_ret_c = ac; g_ret_r = ar; }
        else { g_ret_c = px_c(hx + dx * 9); g_ret_r = (int)(hy + dy * 9) / TILE; }
    } else {
        if (hitc >= 0) { g_ret_c = hitc; g_ret_r = hitr; }
        else if (ac >= 0) { g_ret_c = ac; g_ret_r = ar; }
        else { g_ret_c = px_c(hx + dx * 20); g_ret_r = (int)(hy + dy * 20) / TILE; }
    }
    g_aim_x = g_ret_c * TILE + TILE / 2;
    g_aim_y = g_ret_r * TILE + TILE / 2;
}

static int interactable(uint8_t t) {
    return t == T_DOOR_C || t == T_DOOR_O || t == T_CHEST;
}
extern Chest *g_open_chest;

void toggle_door(int c, int r) {                 /* shared with net.c: remote ops apply here */
    uint8_t t = fg_at(c, r);
    if (t != T_DOOR_C && t != T_DOOR_O) return;
    uint8_t nt = (t == T_DOOR_C) ? T_DOOR_O : T_DOOR_C;
    /* find the door's 3 cells (scan up/down) */
    int r0 = r; while (fg_at(c, r0 - 1) == t) r0--;
    /* opening is fine; closing must not crush a player (either of them) */
    if (nt == T_DOOR_C) {
        int pc = px_c(g_pl.x);
        int prf = ((int)g_pl.y - 1) / TILE, prh = ((int)g_pl.y - P_BH + 2) / TILE;
        if (pc == c && prf >= r0 && prh <= r0 + 2) return;
        float qx, qy;
        if (net_peer_pos(&qx, &qy)) {
            int qc = px_c(qx);
            int qrf = ((int)qy - 1) / TILE, qrh = ((int)qy - P_BH + 2) / TILE;
            if (qc == c && qrf >= r0 && qrh <= r0 + 2) return;
        }
    }
    for (int k = 0; k < 3; k++) world_set_fg(c, r0 + k, nt);
    audio_sfx_at(SFX_DOOR, 1.0f, c * TILE + 4, r0 * TILE + 8);
}

/* one melee swing arc, applying the weapon's element/knockback/reach + lifesteal */
/* a glowing crescent that TRACKS the blade through its arc: each swing frame we
 * lay sparks along the blade at the current sweep angle. Their velocity starts
 * tangential (following the swing), then each ELEMENT takes over: fire embers
 * rise off the blade, ice crystals glitter and settle, poison bubbles wobble
 * away, arcane curls into spirals, blood drips, leaves flutter — plain steel
 * keeps a fast silver smear. Mirrors the geometry in player_draw_swing. */
static void swing_trail(uint8_t item, const ItemDef *def) {
    if (def->kind != IK_SWORD && def->kind != IK_AXE) return;
    float dur = def->speed / 30.0f;
    if (dur <= 0.0f) return;
    float ph = 1.0f - g_pl.use_t / dur;
    if (ph < 0) ph = 0; else if (ph > 1) ph = 1;
    const WeaponFx *fx = &g_wfx[item];
    if (!fx->element) return;                 /* plain weapons swing clean */
    int mode = element_pfx(fx->element);
    uint16_t col = element_color(fx->element);
    int right = g_pl.facing > 0;
    float d0 = -2.35f, d1 = 0.45f;
    float delta = d0 + (d1 - d0) * ph;
    if (!right) delta = 3.14159f - delta;
    float sweep = (right ? 1.0f : -1.0f) * (d1 - d0) / dur;  /* rad/s of the sweep */
    float cd = cosf(delta), sd = sinf(delta);
    float hx = g_pl.x + g_pl.facing * 2.0f, hy = g_pl.y - 9.0f;
    float l0 = 0.26f, l1 = 0.46f;             /* long enough for the element to MOVE */
    for (int r = 6; r <= 22; r += 2) {
        float px = hx + cd * r, py = hy + sd * r;
        float tvx = -sd * sweep * r, tvy = cd * sweep * r;   /* tangential velocity */
        part_spark(px + mote_randf(-0.8f, 0.8f), py + mote_randf(-0.8f, 0.8f),
                   tvx * 0.5f + mote_randf(-6, 6), tvy * 0.5f + mote_randf(-6, 6),
                   mote_randf(l0, l1), col, mode);
    }
}

static void melee_hit(uint8_t item, const ItemDef *def) {
    const WeaponFx *fx = &g_wfx[item];
    if (item == I_SICKLE) { float v = g_pl.facing * 190.0f; proj_add(PR_CRESC, g_pl.x + g_pl.facing * 12, g_pl.y - 9, v, 0, def->damage * 2 / 3, 0, EL_FIRE); net_ev_proj(PR_CRESC, g_pl.x + g_pl.facing * 12, g_pl.y - 9, v, 0, EL_FIRE); }
    float cx = g_pl.x + g_pl.facing * 10.0f;
    float kb = fx->knock ? (float)fx->knock : 130.0f;
    float rr = (float)fx->reach;
    int hits = npc_damage_at(cx, g_pl.y - 8.0f, 9.0f + rr, 11.0f + rr,
                             def->damage, g_pl.facing * kb, fx->element);
    if (hits && (fx->element == EL_BLOOD || fx->element == EL_DEMONIC) && g_pl.hp < g_pl.maxhp) {
        int steal = 1 + def->damage / 8;
        g_pl.hp += steal; if (g_pl.hp > g_pl.maxhp) g_pl.hp = g_pl.maxhp;
        ftext_add(g_pl.x, g_pl.y - 24, steal, rgb(80, 220, 80));   /* lifesteal */
    }
}

static void shoot_bow(uint8_t item, int fresh, float dx, float dy, int aimed) {
    const ItemDef *def = &g_items[item];
    uint8_t ammo = inv_count(I_ARROW_FLAME) ? I_ARROW_FLAME : (inv_count(I_ARROW) ? I_ARROW : I_NONE);
    if (!ammo) { if (fresh) ui_toast("NO ARROWS: CRAFT SOME"); return; }
    g_pl.use_t = def->speed / 30.0f;
    inv_take(ammo, 1);
    const WeaponFx *fx = &g_wfx[item];
    int n = fx->nshot ? fx->nshot : 1;            /* multishot */
    float base = atan2f(dy, dx);
    float spr = (float)fx->spread * 3.14159f / 180.0f;
    int admg = def->damage + g_items[ammo].damage;
    uint8_t pk = ammo == I_ARROW_FLAME ? PR_ARROW_FLAME : PR_ARROW;
    uint8_t el = ammo == I_ARROW_FLAME ? EL_FIRE : fx->element;
    for (int s = 0; s < n; s++) {
        float a = base + (n > 1 ? spr * ((float)s / (n - 1) - 0.5f) : 0.0f);
        float vx = cosf(a) * 195.0f;
        float vy = sinf(a) * 195.0f + (!aimed && fabsf(dy) < 0.02f ? -18.0f : 0.0f);
        proj_add(pk, g_pl.x + dx * 6, g_pl.y - 10, vx, vy, admg, 0, el);
        net_ev_proj(pk, g_pl.x + dx * 6, g_pl.y - 10, vx, vy, el);  /* friend sees it fly */
    }
    audio_sfx(SFX_SHOOT, 0.9f);
}
static void drink_potion(int slot) {
    Slot *held = &g_pl.inv[slot];
    if (held->item != I_POTION_HEAL || s_heal_cd > 0 || g_pl.hp >= g_pl.maxhp) return;
    g_pl.hp += g_items[I_POTION_HEAL].power;
    if (g_pl.hp > g_pl.maxhp) g_pl.hp = g_pl.maxhp;
    held->count--; if (!held->count) held->item = I_NONE;
    s_heal_cd = 3.0f;
    audio_sfx(SFX_EAT, 1.0f);
    ftext_add(g_pl.x, g_pl.y - 24, g_items[I_POTION_HEAL].power, rgb(80, 220, 80));
}
static void use_item(float dt) {
    const MoteInput *in = pin();
    Slot *held = &g_pl.inv[g_pl.hot];
    const ItemDef *def = &g_items[held->item];
    uint8_t rt = fg_at(g_ret_c, g_ret_r);

    /* interactions take priority on a fresh press */
    if (g_ctl_old && mote_just_pressed(in, MOTE_BTN_B)) {
        int ic = g_ret_c, ir = g_ret_r;
        uint8_t it = rt;
        if (!interactable(it)) {                     /* also try the cell we stand before */
            ic = px_c(g_pl.x) + g_pl.facing; ir = ((int)g_pl.y - 9) / TILE; it = fg_at(ic, ir);
        }
        if (it == T_DOOR_C || it == T_DOOR_O) { net_toggle_door(ic, ir); return; }
        if ((it == T_BED_L || it == T_BED_R) && def->kind != IK_HAMMER) { bed_use(ic, ir); return; }
        if (it == T_CHEST) {
            Chest *ch = world_chest_at(ic, ir);
            if (ch) { g_open_chest = ch; g_state = GS_CHEST; audio_sfx(SFX_DOOR, 0.7f); return; }
        }
        if (fabsf(s_aim_ang) < 0.7f && trader_can_talk()) { g_state = GS_TRADE; audio_sfx(SFX_TICK, 0.7f); return; }
    }

    if (def->kind == IK_GRAPPLE) return;    /* the grapple has its own B handling */
    if (!mote_pressed(in, MOTE_BTN_B)) { g_pl.mine_c = -1; g_pl.mine_t = 0; return; }

    switch (def->kind) {
    case IK_PICK:
    case IK_AXE: {
        if (def->kind == IK_AXE && g_pl.use_t <= 0) {    /* axes are weapons too: swing at enemies */
            melee_hit(held->item, def);
            g_pl.use_t = def->speed / 30.0f;
            audio_sfx(SFX_SWING, 0.8f);
        }
        const TileDef *td = &g_tiles[rt];
        int is_axe_tile = td->axe;
        if (rt == T_AIR || td->hardness == 0) { g_pl.mine_c = -1; break; }
        if ((def->kind == IK_AXE) != (is_axe_tile != 0)) {   /* wrong tool */
            g_pl.mine_c = -1; break;
        }
        if (def->kind == IK_PICK && td->min_power > def->power) {
            if (mote_just_pressed(in, MOTE_BTN_B)) { ui_toast("TOO HARD: YOU NEED A BETTER PICK"); audio_sfx(SFX_TICK, 0.6f); }
            g_pl.mine_c = -1; break;
        }
        if (g_pl.mine_c != g_ret_c || g_pl.mine_r != g_ret_r) {
            g_pl.mine_c = (int16_t)g_ret_c; g_pl.mine_r = (int16_t)g_ret_r; g_pl.mine_t = 0;
        }
        if (g_pl.use_t <= 0) g_pl.use_t = def->speed / 30.0f;   /* keep swinging */
        g_pl.mine_t += dt * (float)def->power;
        float need = (float)td->hardness * 8.0f;
        if (g_pl.mine_t >= need) {
            net_mine_tile(g_ret_c, g_ret_r);        /* solo/host: direct; guest: predict+send */
            g_pl.mine_t = 0;
        }
        break;
    }
    case IK_BLOCK: {
        if (!held->count) break;
        if (g_pl.use_t > 0) break;
        uint8_t place = piece_now(held->item);
        /* don't bury yourself */
        if (g_tiles[place].solid == 1 || IS_HALF(place)) {
            int pc = px_c(g_pl.x), prf = ((int)g_pl.y - 1) / TILE, prh = ((int)g_pl.y - P_BH + 2) / TILE;
            if (g_ret_c == pc && g_ret_r <= prf && g_ret_r >= prh) break;
            if (g_ret_c == pc && g_ret_r == prf + 0) break;
        }
        if (net_place_tile(g_ret_c, g_ret_r, place)) {
            held->count--;
            if (!held->count) held->item = I_NONE;
            g_pl.use_t = def->speed / 30.0f;
            audio_sfx(SFX_PLACE, 0.9f);
        }
        break;
    }
    case IK_WALL: {
        /* background walls: B paints the targeted gap (the cursor already sits
         * on the first missing cell and hops onward as you fill). Removal
         * moved to the AXE. */
        {   /* dev trace */
            static int on = -1; static float t;
            if (on < 0) on = getenv("TERRA_DBG") != 0;
            t += dt;
            if (on && t > 0.5f) {
                t = 0;
                char b[96];
                snprintf(b, sizeof b, "dbg wall ret=%d,%d place=%d cnt=%d py=%d fgS=%d fgW=%d fgE=%d bwS=%d",
                         g_ret_c, g_ret_r, wall_placeable(g_ret_c, g_ret_r),
                         held->count, (int)g_pl.y,
                         fg_at(g_ret_c, g_ret_r + 1), fg_at(g_ret_c - 1, g_ret_r),
                         fg_at(g_ret_c + 1, g_ret_r), BG_WALL(bg_at(g_ret_c, g_ret_r + 1)));
                mote->log(b);
            }
        }
        if (g_pl.use_t > 0 || !held->count) break;
        int c = g_ret_c, r = g_ret_r;
        if (!wall_placeable(c, r)) break;
        net_wall_op(c, r, def->place);
        held->count--;
        if (!held->count) held->item = I_NONE;
        g_pl.use_t = def->speed / 30.0f;
        audio_sfx(SFX_PLACE, 0.8f);
        break;
    }
    case IK_HAMMER: {
        /* the wall tool: hold B on a back wall to knock it out (with refund) */
        if (g_pl.use_t <= 0) {
            melee_hit(held->item, def);              /* a light whack, why not */
            g_pl.use_t = def->speed / 30.0f;
            audio_sfx(SFX_SWING, 0.7f);
        }
        int c = g_ret_c, r = g_ret_r;
        if (g_tiles[fg_at(c, r)].solid == 1 || !BG_WALL(bg_at(c, r))) {
            g_pl.mine_c = -1;
            break;
        }
        if (g_pl.mine_c != c || g_pl.mine_r != r) {
            g_pl.mine_c = (int16_t)c; g_pl.mine_r = (int16_t)r; g_pl.mine_t = 0;
        }
        g_pl.mine_t += dt * (float)def->power;
        if (g_pl.mine_t >= 8.0f) {                   /* soft as dirt: walls clear fast */
            net_wall_op(c, r, W_NONE);
            audio_sfx(SFX_CHOP, 0.7f);
            g_pl.mine_t = 0;
        }
        break;
    }
    case IK_SWORD:
        if (g_pl.use_t <= 0) {
            g_pl.use_t = def->speed / 30.0f;
            audio_sfx(SFX_SWING, 0.8f);
            melee_hit(held->item, def);
        }
        break;
    case IK_BOW:
        if (g_pl.use_t <= 0) {
            float dx, dy; aim_dir(&dx, &dy);              /* fire along the crosshair */
            shoot_bow(held->item, mote_just_pressed(in, MOTE_BTN_B), dx, dy, 0);
        }
        break;
    case IK_CONSUME:
        if (mote_just_pressed(in, MOTE_BTN_B)) {
            if (held->item == I_POTION_HEAL && s_heal_cd <= 0 && g_pl.hp < g_pl.maxhp) {
                drink_potion(g_pl.hot);
            } else if (held->item == I_HOME_BELL) {
                held->count--; if (!held->count) held->item = I_NONE;
                part_burst(g_pl.x, g_pl.y - 8, GLOW(rgb(255, 216, 96)), 14, 70);
                g_pl.x = g_pl.spawn_c * TILE + 4.0f; g_pl.y = (g_pl.spawn_r + 1) * TILE - 0.01f;
                for (int k = 0; k < 40 && !body_free(g_pl.x, g_pl.y); k++) g_pl.y -= TILE;   /* built over */
                g_pl.vx = g_pl.vy = 0; g_pl.iframes = 1.5f; g_pl.mine_c = -1; s_knock_t = 0;
                part_burst(g_pl.x, g_pl.y - 8, GLOW(rgb(255, 216, 96)), 14, 70);
                ui_toast(g_pl.at_bed == AT_BED ? "BACK AT YOUR BED" : "BACK WHERE YOU STARTED");
                audio_sfx(SFX_COIN, 1.0f);
            } else if (held->item == I_CAVE_CHART) {
                held->count--; if (!held->count) held->item = I_NONE;
                world_explore_round(px_c(g_pl.x), (int)g_pl.y / TILE, 44, 32);
                ui_toast("NEW PLACES ON YOUR MAP");
                audio_sfx(SFX_CRAFT, 0.9f);
            } else if (held->item == I_RUN_TEA) {
                if (s_tea_t > 0) ui_toast("YOU ALREADY RUN FAST");
                else {
                    s_tea_t = 60.0f;
                    held->count--; if (!held->count) held->item = I_NONE;
                    ui_toast("YOU RUN FASTER FOR A MINUTE");
                    audio_sfx(SFX_EAT, 1.0f);
                }
            } else if (held->item == I_LIFE_CRYSTAL) {
                if (g_pl.maxhp >= 200) ui_toast("YOU HAVE ALL 10 HEARTS");
                else {
                    g_pl.maxhp += 20; g_pl.hp = g_pl.maxhp;
                    held->count--; if (!held->count) held->item = I_NONE;
                    ui_toast("ONE MORE HEART!");
                    audio_sfx(SFX_EAT, 1.0f);
                    part_burst(g_pl.x, g_pl.y - 12, rgb(255, 80, 100), 10, 60);
                }
            } else if (held->item == I_CRACKED_IDOL || held->item == I_BONE_CROWN) {
                int crown = held->item == I_BONE_CROWN, row = (int)g_pl.y / TILE; uint8_t k = crown ? E_VIPER : E_GRASPER;
                if (crown ? row < ROW_HELL : (row <= world_surface_row(px_c(g_pl.x)) + 10 || row >= ROW_HELL)) ui_toast(crown ? "ONLY IN THE UNDERWORLD" : row >= ROW_HELL ? "GO UP: ONLY IN CAVES" : "GO DOWN: ONLY IN CAVES");
                else if (npc_boss_kind()) ui_toast("A DEMON IS HERE ALREADY");
                else {
                    held->count--; if (!held->count) held->item = I_NONE;
                    if (net_guest()) net_ev_boss_req(k); else npc_spawn_boss(k, g_pl.x, g_pl.y);
                }
            } else if (held->item == I_SUSPICIOUS_EYE || held->item == I_BONE_HORN) {
                uint8_t k = held->item == I_BONE_HORN ? E_HERALD : E_HOWLER;
                if (!IS_NIGHT()) ui_toast("ONLY AT NIGHT");
                else if (g_pl.y / TILE > world_surface_row((int)g_pl.x / TILE) + 10) ui_toast("GO UP: ONLY ABOVE THE GROUND");
                else if (npc_boss_kind()) ui_toast("IT IS HERE ALREADY");
                else {
                    held->count--; if (!held->count) held->item = I_NONE;
                    if (net_guest()) net_ev_boss_req(k);   /* the host awakens it */
                    else npc_spawn_boss(k, g_pl.x, g_pl.y);
                }
            }
        }
        break;
    }
}

#include "control.inc"

/* ------------------------------------------------------------- grapple ------
 * B fires the hook along the held d-pad direction (or your facing); B again, or
 * A, detaches. While hooked the rope is a pendulum constraint (Wormote's ninja
 * rope) plus a steady auto-reel that hauls you toward the anchor, so it both
 * swings AND pulls you up to a ledge. UP climbs faster, DOWN pays out line. */
static void grapple_fire_fly(float dt) {
    const MoteInput *in = pin();
    int has = g_items[g_pl.inv[g_pl.hot].item].kind == IK_GRAPPLE;
    if (!has && g_pl.grap) g_pl.grap = 0;                  /* switched item: drop rope */

    if (has && mote_just_pressed(in, MOTE_BTN_B)) {
        if (g_pl.grap) { g_pl.grap = 0; }                  /* detach */
        else {
            float dx, dy; aim_dir(&dx, &dy);               /* fire along the crosshair */
            g_pl.grap = 1;
            g_pl.grap_x = g_pl.x + dx * 4.0f;
            g_pl.grap_y = g_pl.y - 8.0f + dy * 4.0f;
            float sp = chain_held() ? 400.0f : GRAP_SPEED; g_pl.grap_vx = dx * sp;
            g_pl.grap_vy = dy * sp;
            audio_sfx(SFX_SHOOT, 0.55f);
        }
    }

    if (g_pl.grap == 1) {                                  /* hook in flight */
        float step = fmaxf(fabsf(g_pl.grap_vx), fabsf(g_pl.grap_vy)) * dt;
        int n = (int)step + 1; if (n > 12) n = 12;
        float sx = g_pl.grap_vx * dt / n, sy = g_pl.grap_vy * dt / n;
        for (int i = 0; i < n; i++) {
            g_pl.grap_x += sx; g_pl.grap_y += sy;
            int gx = (int)g_pl.grap_x, gy = (int)g_pl.grap_y;
            if (world_solid_px(gx, gy) ||
                fg_at(gx / TILE, gy / TILE) == T_TRUNK ||    /* trees are grappleable: */
                world_branch_px(gx, gy) ||                   /* trunks, branches, */
                world_canopy_px(gx, gy)) {                   /* and crowns */
                float dx = g_pl.x - g_pl.grap_x, dy = (g_pl.y - 8.0f) - g_pl.grap_y;
                g_pl.grap = 2;
                g_pl.grap_len = sqrtf(dx * dx + dy * dy);
                if (g_pl.grap_len < GRAP_MINLEN) g_pl.grap_len = GRAP_MINLEN;
                audio_sfx(SFX_TICK, 0.5f);
                mote->rumble(0.25f, 60);
                break;
            }
        }
        float dx = g_pl.grap_x - g_pl.x, dy = g_pl.grap_y - (g_pl.y - 8.0f);
        if (dx * dx + dy * dy > GRAP_FAR * GRAP_FAR) g_pl.grap = 0;   /* missed */
    }
}

/* Swing/reel movement while hooked. Returns 1 if it owned the frame's motion. */
static uint8_t s_hooked_was;
static int grapple_move(float dt) {
    if (g_pl.grap != 2) { s_hooked_was = 0; return 0; }
    const MoteInput *in = pin();

    /* detach with a jump hop */
    if (mote_just_pressed(in, MOTE_BTN_A)) { g_pl.grap = 0; g_pl.vy -= 120.0f; return 1; }

    /* reel: auto pull-in, faster with UP, pay out with DOWN */
    float reel = GRAP_REEL;
    if (mote_pressed(in, MOTE_BTN_UP))   reel = GRAP_REEL_UP;
    if (mote_pressed(in, MOTE_BTN_DOWN)) reel = -GRAP_REEL_UP;
    if (!g_ctl_old) {                                          /* one thumb: what UP or DOWN began goes on while it swings; let go of all and the rope pulls slowly again */
        static float mode, idle;
        if (mote_pressed(in, MOTE_BTN_UP) || mote_pressed(in, MOTE_BTN_DOWN)) { mode = reel; idle = 0; }
        else if (moving_(in)) { if (mode) reel = mode; idle = 0; }
        else if (idle < 0.22f && s_hooked_was) { idle += dt; if (mode) reel = mode; } else mode = 0;
        s_hooked_was = 1;
    }
    if (chain_held()) reel *= 1.8f;
    g_pl.grap_len -= reel * dt;
    g_pl.grap_len = mote_clampf(g_pl.grap_len, GRAP_MINLEN, GRAP_FAR);

    /* swing input + softened gravity */
    if (mote_pressed(in, MOTE_BTN_LEFT))  { g_pl.vx -= GRAP_SWING * dt; g_pl.facing = -1; }
    if (mote_pressed(in, MOTE_BTN_RIGHT)) { g_pl.vx += GRAP_SWING * dt; g_pl.facing = 1; }
    g_pl.vy += GRAP_GRAV * dt;

    /* rope constraint: cancel outward velocity, spring the excess length in */
    float dx = g_pl.x - g_pl.grap_x, dy = (g_pl.y - 8.0f) - g_pl.grap_y;
    float d = sqrtf(dx * dx + dy * dy);
    if (d > g_pl.grap_len && d > 0.01f) {
        float nx = dx / d, ny = dy / d;
        float vr = g_pl.vx * nx + g_pl.vy * ny;
        if (vr > 0) { g_pl.vx -= nx * vr; g_pl.vy -= ny * vr; }
        float pull = (d - g_pl.grap_len) * 12.0f;
        if (pull > 130.0f) pull = 130.0f;
        g_pl.vx -= nx * pull; g_pl.vy -= ny * pull;
    }
    g_pl.vx *= 1.0f - mote_clampf(dt * 1.6f, 0, 1);        /* mild drag */

    /* integrate against solids (sub-stepped so we never tunnel) */
    int n = (int)(fmaxf(fabsf(g_pl.vx), fabsf(g_pl.vy)) * dt) + 1; if (n > 8) n = 8;
    for (int i = 0; i < n; i++) {
        float nx = g_pl.x + g_pl.vx * dt / n;
        float ex = nx + (g_pl.vx > 0 ? P_HW : -P_HW);
        if (!solid_at(ex, g_pl.y - 2) && !solid_at(ex, g_pl.y - 10)) g_pl.x = nx;
        else g_pl.vx = 0;
        float ny = g_pl.y + g_pl.vy * dt / n;
        if (g_pl.vy > 0) {   /* down: land on solids */
            if (!world_solid_px((int)(g_pl.x - P_HW + 1), (int)ny) &&
                !world_solid_px((int)(g_pl.x + P_HW - 1), (int)ny)) g_pl.y = ny;
            else { g_pl.vy = 0; g_pl.on_ground = 1; }
        } else {             /* up: bonk head */
            int top = (int)ny - P_BH;
            if (!solid_at(g_pl.x - P_HW + 1, top) && !solid_at(g_pl.x + P_HW - 1, top)) g_pl.y = ny;
            else g_pl.vy = 0;
        }
    }
    if (g_pl.x < P_HW) g_pl.x = P_HW;
    if (g_pl.x > WORLD_W - P_HW) g_pl.x = WORLD_W - P_HW;
    return 1;
}

/* ------------------------------------------------------------------- bed ---- */
/* B at a bed: from now on this is the place of return. At night the explorer lies down and the night goes by in a few
 * seconds; with a friend in the world only when both are in bed. Any button, a blow or an enemy close by ends the sleep. */
uint8_t g_asleep; int g_bed_c, g_bed_r;
static float s_sleep_t, s_up_x, s_up_y; static int s_sleep_hp;
int bed_use(int c, int r) {
    uint8_t t = fg_at(c, r); int bm; if (t != T_BED_L && t != T_BED_R) return 0;
    int c0 = c, r0 = r;
    while (c0 > 0 && fg_at(c0 - 1, r) == t) c0--;
    while (r0 < WROWS - 1 && fg_at(c, r0 + 1) == t) r0++;
    c0 = c - (c - c0) % 4; r0 -= (r0 - r) / 2 * 2;             /* this bed, not the next one */
    int nw = g_pl.at_bed != AT_BED || abs(g_pl.spawn_c - c0 - 1) > 3 || g_pl.spawn_r != r0;
    g_pl.at_bed = AT_BED; g_pl.spawn_c = (int16_t)(c0 + 1); g_pl.spawn_r = (int16_t)r0;
    audio_sfx(SFX_PLACE, 0.6f);
    if (!IS_NIGHT()) { ui_toast(nw ? "YOU WILL COME BACK TO THIS BED" : "SLEEP HERE AT NIGHT"); return 1; }
    if (!no_enemy_near() || npc_boss_hp(&bm)) { ui_toast("NOT WITH AN ENEMY SO CLOSE"); return 1; }
    s_up_x = g_pl.x; s_up_y = g_pl.y; s_sleep_t = 0; s_sleep_hp = g_pl.hp;
    g_asleep = t == T_BED_R ? 2 : 1; g_bed_c = c0; g_bed_r = r0 - 1;
    g_pl.x = c0 * TILE + 16; g_pl.y = (r0 + 1) * TILE - 0.01f; g_pl.vx = g_pl.vy = 0; g_pl.grap = 0; g_pl.use_t = 0; g_pl.mine_c = -1;
    ctl_drop(); g_build_on = 0;
    return 1;
}
int bed_there(void) {             /* does the bed of return still stand? */
    for (int k = -1; k <= 3; k++) { uint8_t t = fg_at(g_pl.spawn_c + k - 1, g_pl.spawn_r); if (t == T_BED_L || t == T_BED_R) return 1; }
    return 0;
}
int bed_wait(void) { float x, y; return g_asleep && net_peer_pos(&x, &y) && !net_peer_asleep(); }
static int bed_tick(float dt) {          /* 1 = asleep */
    if (!g_asleep) return 0;
    const MoteInput *in = mote->input(); int up = 0;
    s_sleep_t += dt;
    if (s_sleep_t > 0.4f && !g_pl_freeze) for (int b = 0; b <= MOTE_BTN_B; b++) up |= mote_just_pressed(in, (MoteBtnId)b);
    uint8_t t = fg_at(g_bed_c, g_bed_r);
    int day = !IS_NIGHT(), hurt = g_pl.hp < s_sleep_hp || !no_enemy_near() || (t != T_BED_L && t != T_BED_R);
    if (up || day || hurt) {
        g_asleep = 0; g_pl.x = s_up_x; g_pl.y = s_up_y; g_pl.vy = 0; if (!hurt) g_pl.vx = 0;
        ctl_drop(); memset(&s_fin, 0, sizeof s_fin);
        if (day) { ui_toast("GOOD MORNING"); audio_sfx(SFX_COIN, 0.5f); } else if (hurt) ui_toast("SOMETHING IS HERE!");
        return up;                             /* the press that ends the sleep does nothing else */
    }
    if (!net_guest() && !bed_wait() && s_sleep_t > 0.8f) {     /* the rest of the night goes by; the host keeps the clock */
        g_time += dt * 0.075f; if (g_time >= 1.0f) g_time -= 1.0f;
    }
    g_pl.vx = g_pl.vy = 0; g_pl.on_ground = 1;
    return 1;
}

/* ------------------------------------------------------------------ tick ---- */
void player_tick(float dt) {
    if (bed_tick(dt)) return;
    uint8_t bar_was[HOTBAR];
    int isnew = !g_ctl_old && !g_pl_freeze;
    s_use_fin = (uint8_t)isnew;
    if (isnew) ctl_buttons(); else if (!g_ctl_old) ctl_drop();
    for (int i = 0; i < HOTBAR; i++) bar_was[i] = g_pl.inv[i].item;
    s_clock += dt; if (s_why_t > 0) s_why_t -= g_dt;
    const MoteInput *in = pin();
    if (dt > 0.05f) dt = 0.05f;
    if (g_pl.iframes > 0) g_pl.iframes -= dt;
    if (s_knock_t > 0) s_knock_t -= dt;
    if (g_pl.use_t > 0) {
        g_pl.use_t -= dt;
        uint8_t sw = player_item();                      /* blade trail every swing frame */
        if (sw) swing_trail(sw, &g_items[sw]);
    }
    if (s_heal_cd > 0) s_heal_cd -= dt;
    if (s_tea_t > 0) { s_tea_t -= dt; if (s_tea_t <= 0) ui_toast("THE TEA WEARS OFF"); }
    if (s_drop_t > 0) s_drop_t -= dt;
    lean_tick(in, dt);

    /* hotbar select: LB steps left, RB steps right (fast item switching) */
    int hstep = mote_just_pressed(in, MOTE_BTN_RB) - mote_just_pressed(in, MOTE_BTN_LB);
    if (hstep) {
        g_pl.hot = (uint8_t)((g_pl.hot + hstep + HOTBAR) % HOTBAR);
        audio_sfx(SFX_TICK, 0.5f);
        g_pl.mine_c = -1; g_pl.mine_t = 0;
    }

    /* liquid state at chest height */
    uint8_t bmid = bg_at(px_c(g_pl.x), ((int)g_pl.y - 8) / TILE);
    uint8_t bhead = bg_at(px_c(g_pl.x), ((int)g_pl.y - P_BH + 3) / TILE);
    int liq = BG_LIQ(bmid) >= 4;
    int head_under = BG_LIQ(bhead) >= 5;
    g_pl.in_liquid = (uint8_t)liq;
    if (liq && BG_IS_LAVA(bmid)) player_damage(20, -g_pl.facing * 60.0f);

    /* breath */
    if (head_under && !BG_IS_LAVA(bhead)) {
        g_pl.breath -= dt;
        if (g_pl.breath <= 0) { g_pl.breath = 0.6f; player_damage(8, 0); }
    } else g_pl.breath = 8.0f;

    /* grappling hook: fire/detach + advance the hook in flight (owns B) */
    grapple_fire_fly(dt);

    /* Liero-style aim: UP/DOWN rotate the crosshair up/down; it persists. While
     * hooked the rope claims UP/DOWN (reel), so aim only rotates when free. */
    int hooked = grapple_move(dt);
    if (!hooked) {
        if (!g_ctl_old) aim_new(dt); else {
        if (mote_pressed(in, MOTE_BTN_UP))   s_aim_ang += AIM_RATE * dt;
        if (mote_pressed(in, MOTE_BTN_DOWN)) s_aim_ang -= AIM_RATE * dt;
        s_aim_ang = mote_clampf(s_aim_ang, -AIM_MAX, AIM_MAX);
        }
    } else if (!g_ctl_old) { s_ax = g_pl.facing; s_ay = 0; s_snap = 0; }
    if (!g_ctl_old && !g_build_on && !g_pl_freeze) doors_tick();

  if (!hooked) {
    /* walk + face with LEFT/RIGHT (aim is on UP/DOWN, so you can move and aim at once) */
    float move = (liq ? P_MOVE * 0.6f : P_MOVE) * (s_tea_t > 0 ? 1.4f : 1.0f);
    float want = 0;
    if (mote_pressed(in, MOTE_BTN_LEFT))  { want = -move; g_pl.facing = -1; }
    if (mote_pressed(in, MOTE_BTN_RIGHT)) { want = move;  g_pl.facing = 1; }
    if (!g_ctl_old && !want && s_nudge && g_pl.on_ground && fabsf(s_nudge - g_pl.x) > 0.6f) want = s_nudge > g_pl.x ? 24.0f : -24.0f;
    /* knockback decays into control */
    if (s_knock_t > 0) want = g_pl.vx;   /* knockback slide — NOT during spawn i-frames */
    g_pl.vx = want;
    if (g_pl.vx != 0) {
        float nx = g_pl.x + g_pl.vx * dt;
        float edge = nx + (g_pl.vx > 0 ? P_HW : -P_HW), st;
        if (!g_ctl_old && s_edge && g_pl.on_ground && s_knock_t <= 0 && px_c(edge) == s_edge_c) g_pl.vx = 0;      /* not on yet */
        else if (g_pl.on_ground && s_drop_t <= 0 && stairs_step(nx, dt, &st)) {
            g_pl.x = nx; g_pl.y = st;
        } else if (!solid_at(edge, g_pl.y - 2) && !solid_at(edge, g_pl.y - 6) && !solid_at(edge, g_pl.y - 10) &&
            !solid_at(edge, g_pl.y - (P_BH - 2))) {
            g_pl.x = nx;
        } else {
            /* auto step-up single tiles */
            float sy = g_pl.y - TILE / 2;                      /* a half block first */
            if (!body_free(nx, sy) || solid_at(edge, sy - 2)) sy = g_pl.y - TILE;
            if (g_pl.on_ground && !s_no_step && body_free(nx, sy) &&
                !solid_at(nx + (g_pl.vx > 0 ? P_HW : -P_HW), sy - 2)) {
                g_pl.x = nx; g_pl.y = sy;
            }
        }
        if (g_pl.x < P_HW) g_pl.x = P_HW;
        if (g_pl.x > WORLD_W - P_HW) g_pl.x = WORLD_W - P_HW;
    }

    /* jump / swim */
    if (liq) {
        g_pl.vy += P_GRAV * 0.30f * dt;
        if (mote_pressed(in, MOTE_BTN_A)) g_pl.vy -= P_GRAV * 0.75f * dt;
        if (g_pl.vy > 70) g_pl.vy = 70;
        if (g_pl.vy < -80) g_pl.vy = -80;
    } else {
        if (g_pl.on_ground && mote_just_pressed(in, MOTE_BTN_A)) {
            if (mote_pressed(in, MOTE_BTN_DOWN) && s_drop_t <= 0) {
                /* drop through a platform or a tree branch if we stand on one */
                int r = (int)g_pl.y / TILE;
                if (g_tiles[fg_at(px_c(g_pl.x), r)].solid == 2 ||
                    world_branch_px((int)g_pl.x, (int)g_pl.y + 2) ||
                    world_canopy_px((int)g_pl.x, (int)g_pl.y + 3) || s_on_stairs) s_drop_t = 0.22f;
                else { g_pl.vy = P_JUMP; audio_sfx(SFX_JUMP, 0.35f); }
            } else { g_pl.vy = P_JUMP; audio_sfx(SFX_JUMP, 0.35f); }
        }
        g_pl.vy += P_GRAV * dt;
        if (g_pl.vy > P_FALLM) g_pl.vy = P_FALLM;
        if (g_pl.armor[1] == I_BONE_CLOAK && g_pl.vy > 38 && mote_pressed(in, MOTE_BTN_A)) g_pl.vy = 38;      /* the cloak spreads: gliding */
    }

    float ny = g_pl.y + g_pl.vy * dt;
    int was_falling = g_pl.vy > 140.0f, was_ground = g_pl.on_ground, was_stairs = s_on_stairs;
    g_pl.on_ground = 0; s_on_stairs = 0;
    if (g_pl.vy >= 0) {
        int hit = 0;
        if (s_drop_t <= 0) {
            hit = world_stand_px((int)(g_pl.x - P_HW + 1), (int)ny, g_pl.vy, g_pl.y) ||
                  world_stand_px((int)(g_pl.x + P_HW - 1), (int)ny, g_pl.vy, g_pl.y);
        } else {
            hit = world_solid_px((int)(g_pl.x - P_HW + 1), (int)ny) ||
                  world_solid_px((int)(g_pl.x + P_HW - 1), (int)ny);
        }
        float st = 0; int on_st = s_drop_t <= 0 && stairs_land(ny, was_ground, was_stairs, &st);
        if (was_stairs && !on_st && !hit && s_drop_t <= 0) {      /* off the lowest step: the floor is a hair lower */
            for (int k = 1; k < 4 && !hit; k++)
                if (world_solid_px((int)(g_pl.x - P_HW + 1), (int)ny + k) || world_solid_px((int)(g_pl.x + P_HW - 1), (int)ny + k)) { ny += k; hit = 1; }
        }
        if (on_st || hit) {
            /* fall damage */
            if (was_falling && g_pl.vy >= P_FALLM - 1.0f && !liq) {
                int d = (int)((g_pl.vy - 180.0f) * 0.25f);
                if (d > 0) player_damage(d, 0);
            }
            if (hit) ny = (float)floor_top((int)ny);
            if (on_st && (!hit || st < ny)) { ny = st; s_on_stairs = on_st == 1; }
            g_pl.vy = 0; g_pl.on_ground = 1;
        }
    } else {
        int top = (int)ny - P_BH;
        if (solid_at(g_pl.x - P_HW + 1, top) || solid_at(g_pl.x + P_HW - 1, top)) {
            int lx = (int)(g_pl.x - P_HW + 1), rx = (int)(g_pl.x + P_HW - 1), a = world_solid_px(lx, top) ? world_low_px(lx, top) : 0, b = world_solid_px(rx, top) ? world_low_px(rx, top) : 0;
            ny = (float)((a > b ? a : b) + P_BH);
            if (was_stairs && ny > g_pl.y) { ny = g_pl.y; g_pl.on_ground = 1; s_on_stairs = 1; }     /* low ceiling over a flight: stay on the step */
            g_pl.vy = 0;
        }
    }
    g_pl.y = ny;
  } /* end !hooked */

    if (g_ctl_old) { pick_target(); use_item(dt); }
    else {
        if (s_snap && g_pl.use_t > 0) g_pl.facing = s_snap_f;      /* keeps facing what it strikes at */
        if (g_build_on) { g_tgt = -1; s_near_t = 0; s_no_step = 0; s_edge = 0; build_tick(dt); }
        else if (!g_pl_freeze) use_new(dt);
        if (s_snap) s_snap_f = g_pl.facing;
        if (g_pl.use_t <= 0) s_act = 0;
        bar_refill(bar_was);
        if (moving_(pin())) g_deeds |= DEED_WALK;
        if (g_pl.vy < -100) g_deeds |= DEED_JUMP;
    }

    /* animation */
    int moving = mote_pressed(in, MOTE_BTN_LEFT) || mote_pressed(in, MOTE_BTN_RIGHT);
    if (g_pl.use_t > 0 && g_items[player_item()].kind != IK_BLOCK) {
        set_clip(use_clip(player_item()));
    } else if (!g_pl.on_ground && !liq) set_clip(g_pl.vy > 60.0f ? &player_fall : &player_jump);
    else if (moving) set_clip(&player_walk);
    else set_clip(&player_idle);
    mote_anim_tick(&s_anim, dt);
}

/* ------------------------------------------------------------------ draw ---- */
/* while the player cannot be hurt they are drawn half see-through, steadily,
 * by player_draw_ghost() at the start of the overlay */
static MoteSprite s_ghost[2];
static int s_nghost;
static void put_sprite(const MoteSprite *s) {
    if (g_pl.iframes > 0) { if (s_nghost < 2) s_ghost[s_nghost++] = *s; }
    else mote->scene2d_add(s);
}
void player_draw_ghost(uint16_t *fb) {
    for (int i = 0; i < s_nghost; i++) {
        const MoteSprite *s = &s_ghost[i];
        for (int v = 0; v < s->fh; v++) {
            int y = s->y - g_cam_y + v; if ((unsigned)y >= MOTE_FB_H) continue;
            for (int u = 0; u < s->fw; u++) {
                int x = s->x - g_cam_x + u; if ((unsigned)x >= MOTE_FB_W) continue;
                uint16_t c = mote_img_texel(s->img, s->fx + (s->flags & MOTE_SPR_HFLIP ? s->fw - 1 - u : u), s->fy + v);
                if (c == 0xF81F) continue;
                uint16_t *p = fb + y * MOTE_FB_W + x;
                *p = LIT((uint16_t)(((*p & 0xE79C) >> 2) + ((c & 0xF7DE) >> 1) + ((c & 0xE79C) >> 2)));
            }
        }
    }
    s_nghost = 0;
}

/* asleep: the explorer's own head on the pillow, and the blanket raised over the body; (c, r) is the upper left tile of the bed */
#include "pieces_b.h"
static void draw_asleep(uint16_t *fb, const MoteImage *body, const MoteImage *hair, int hs, int c0, int r0, int right) {
    int bx = c0 * TILE - g_cam_x, by = r0 * TILE - g_cam_y;
    for (int layer = 0; layer < 2; layer++) {                  /* propped on the pillow, looking at the foot of the bed */
        if (layer && hs < 0) break;
        const MoteImage *im = layer ? hair : body;
        for (int v = 0; v < (layer ? 8 : 6); v++)
            for (int u = 0; u < 12; u++) {
                uint16_t c = mote_img_texel(im, (layer ? hs * 12 : 0) + u, v);
                if (!layer && (u == 6 || u == 7) && v == 3) c = tone565(tone565(mote_img_texel(im, 5, 2), 0), 0);   /* eyes shut */
                if (c == MOTE_KEY_MAGENTA) continue;
                int x = bx + (right ? 28 - u : 3 + u), y = by + v - 1 - layer;
                if ((unsigned)x < MOTE_FB_W && (unsigned)y < MOTE_FB_H) fb[y * MOTE_FB_W + x] = LIT(c);
            }
    }
    mote->blit(fb, &pieces_b_img, bx, by + 3, 32, 8, 32, 6, right ? MOTE_SPR_HFLIP : 0, 0, MOTE_FB_H);
}
void player_draw_asleep(uint16_t *fb) {
    if (g_asleep) draw_asleep(fb, &s_body_img, &s_hair_img, g_pl.armor[0] ? HAIR_HELM : g_pl.hair_style < 13 ? g_pl.hair_style : -1, g_bed_c, g_bed_r, g_asleep == 2);
    float x, y; int k = net_peer_asleep();                     /* asleep one lies in the middle of the bed */
    if (k && s_body2_px && net_peer_pos(&x, &y)) draw_asleep(fb, &s_body2_img, &s_hair2_img, s_net_hair_style <= HAIR_HELM ? s_net_hair_style : -1, px_c(x) - 2, ((int)y - 1) / TILE - 1, k == 2);
}

void player_draw(void) {
    s_nghost = 0;
    if (g_asleep) return;
    int cell = mote_anim_cell(&s_anim), sfx = mote_anim_fx(&s_anim, &player_sheet), sfy = mote_anim_fy(&s_anim, &player_sheet);
    int sw = swing_cell(player_item(), g_pl.use_t);
    if (sw >= 0) { cell = sw; sfx = cell % 4 * 12; sfy = cell / 4 * 16; }
    int sx = (int)g_pl.x - 6, sy = (int)g_pl.y - 16;
    uint8_t flip = g_pl.facing < 0 ? MOTE_SPR_HFLIP : 0;
    MoteSprite body = {
        .img = &s_body_img, .x = (int16_t)sx, .y = (int16_t)sy,
        .fx = (uint16_t)sfx,
        .fy = (uint16_t)sfy,
        .fw = player_sheet.tile_w, .fh = player_sheet.tile_h,
        .layer = 10, .flags = flip,
    };
    put_sprite(&body);
    int hs = g_pl.armor[0] ? HAIR_HELM : g_pl.hair_style < 13 ? g_pl.hair_style : -1;
    if (hs >= 0) {
        /* ride the measured head position of this animation frame */
        int dx = 0, dy = 0;
        if (cell < PLAYER_FRAMES) { dx = player_head_dx[cell]; dy = player_head_dy[cell]; }
        if (flip) dx = -dx;
        MoteSprite hair = {
            .img = &s_hair_img, .x = (int16_t)(sx + dx), .y = (int16_t)(sy + dy),
            .fx = (uint16_t)(hs * 12), .fy = 0, .fw = 12, .fh = 10,
            .layer = 11, .flags = flip,
        };
        put_sprite(&hair);
    }
}

/* weapons_big.png cell per item — ORDER MUST MATCH extract_sheets.py */
static int big_cell(uint8_t item) {
    switch (item) {
    case I_SWORD_WOOD: return 0;  case I_SWORD_COPPER: return 1;
    case I_SWORD_IRON: return 2;  case I_SWORD_GOLD: return 3;
    case I_SWORD_BANE: return 4;  case I_SWORD_VOLCANO: return 5;
    case I_BOW_WOOD: return 6;    case I_BOW_GOLD: return 7;
    case I_BOW_MOLTEN: return 8;  case I_AXE_WOOD: return 9;
    case I_AXE_IRON: return 10;   case I_PICK_WOOD: return 11;
    case I_PICK_COPPER: return 12; case I_PICK_IRON: return 13;
    case I_PICK_GOLD: return 14;  case I_PICK_NIGHTMARE: return 15;
    case I_RIFT_PICK: return 103; case I_SICKLE: return 104;
#include "weapon_bigcell.inc"                             /* GENERATED weapon variants (cells 16..) */
    }
    return -1;
}

/* The large picture as it is, 32x32. 0 = this thing has none. */
int weapon_big_draw(uint16_t *fb, uint8_t item, int x, int y);
int weapon_big_draw(uint16_t *fb, uint8_t item, int x, int y) {
    int c = big_cell(item);
    if (c < 0) return 0;
    mote->blit(fb, k_big_img[k_big_at[c][0]], x, y, k_big_at[c][1] * 32, 0, 32, 32, 0, 0, MOTE_FB_H);
    return 1;
}

/* A turned and shrunk weapon, four samples to a pixel: thin blades and shafts
 * stay whole at every angle instead of breaking into dots. */
static void draw_turned(uint16_t *fb, const MoteImage *im, float cx, float cy, int fx, int fy, int cs, float ang, float sc, int over) {
    float ca = cosf(ang) / sc, sa = sinf(ang) / sc, half = cs * 0.5f;
    int R = (int)(half * 1.42f * sc) + 1, x0 = (int)cx - R, x1 = (int)cx + R, y0 = (int)cy - R, y1 = (int)cy + R;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > MOTE_FB_W - 1) x1 = MOTE_FB_W - 1; if (y1 > MOTE_FB_H - 1) y1 = MOTE_FB_H - 1;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            int n = 0, r = 0, g = 0, b = 0;
            for (int k = 0; k < 4; k++) {
                float dx = x + 0.25f + (k & 1) * 0.5f - cx, dy = y + 0.25f + (k >> 1) * 0.5f - cy;
                float u = ca * dx + sa * dy + half, v = -sa * dx + ca * dy + half;
                if (u < 0 || v < 0 || u >= cs || v >= cs) continue;
                uint16_t p = mote_img_texel(im, fx + (over ? cs - 1 - (int)u : (int)u), fy + (int)v);
                if (p == im->key) continue;
                n++; r += p >> 11; g += (p >> 5) & 63; b += p & 31;
            }
            if (!n) continue;
            uint16_t *d = &fb[y * MOTE_FB_W + x];
            if (n == 1) { r = (r + (*d >> 11)) / 2; g = (g + ((*d >> 5) & 63)) / 2; b = (b + (*d & 31)) / 2; }
            else { r /= n; g /= n; b /= n; }
            *d = LIT((uint16_t)((r << 11) | (g << 5) | b));
        }
}

/* held item swing drawn in screen space, rotating around the GRIP (the art
 * points up-right at 45 deg with the handle at its lower-left; row 1 of
 * weapons_big is pre-mirrored for left-facing swings). Runs in overlay()
 * BEFORE the darkness pass. Shared by the local player and the co-op friend. */
#ifndef HAND_SC
#define HAND_SC 0.62f
#endif
/* The pictures drawn by hand at the size in the hand, laid down pixel for pixel. Eight
 * directions from two pictures: dir counts eighths of a turn clockwise from pointing right.
 * gx,gy = where on the screen the grip (3,16 of the slanted one, 9,22 of the upright one) goes. */
static void draw_hand(uint16_t *fb, int c, int dir, int gx, int gy) {
    const MoteImage *im = k_hand_img[k_hand_at[c][0]]; int slant = dir & 1, h = slant ? 20 : 26;
    int px = slant ? 3 : 9, py = slant ? 16 : 22;
    dir &= 7; c = k_hand_at[c][1];
    for (int v = 0; v < h; v++)
        for (int u = 0; u < 20; u++) {
            uint16_t p = mote_img_texel(im, c * 20 + u, (slant ? 0 : 20) + v);
            if (p == im->key) continue;
            int a = u - px, b = v - py, x, y;
            if (slant) { x = (dir == 3 || dir == 5) ? -a : a; y = (dir == 1 || dir == 3) ? -b : b; }
            else if (dir == 6) { x = a; y = b; } else if (dir == 2) { x = a; y = -b; }
            else if (dir == 0) { x = -b; y = a; } else { x = b; y = a; }
            x += gx; y += gy;
            if (x < 0 || y < 0 || x >= MOTE_FB_W || y >= MOTE_FB_H) continue;
            fb[y * MOTE_FB_W + x] = LIT(p);
        }
}
#ifndef STREAK
#define STREAK 1
#endif
/* The streak of a swing: a crescent from the last direction to this one, one hard edge, only
 * while the blade has just arrived. t = 0..1 how far this step has gone. */
static void draw_streak(uint16_t *fb, int dir, int back, int gx, int gy, float t) {
    float a1 = dir * 0.7853982f, a0 = a1 - back * 0.7853982f * (1.0f - t * 1.5f);
    int lx = -1, ly = -1;
    for (int i = 0; i <= 26; i++) {
        float q = i / 26.0f, a = a0 + (a1 - a0) * q * 0.8f, c = cosf(a), n = sinf(a);
        int th = 1 + (int)(q * 2.9f);
        for (int k = 0; k < th * 2; k++) {
            float r = 23.0f - k * 0.5f; int x = gx + (int)floorf(c * r + 0.5f), y = gy + (int)floorf(n * r + 0.5f);
            if (x < 0 || y < 0 || x >= MOTE_FB_W || y >= MOTE_FB_H) continue;
            uint16_t *p = &fb[y * MOTE_FB_W + x];           /* half see-through; each pixel once */
            if (x == lx && y == ly) continue;
            lx = x; ly = y;
            *p = LIT((uint16_t)(((*p >> 1) & 0x7BEF) + 0x7BEF));
        }
    }
}
/* is this pixel of the figure that draws a bow (cell 15) drawn? hs = the hair or helmet */
static int body_at(int u, int v, int hs) {
    if (u < 0 || v < 0 || u >= 12 || v >= 16) return 0;
    if (mote_img_texel(&player_img, 15 % 4 * 12 + u, 15 / 4 * 16 + v) != player_img.key) return 1;
    v -= player_head_dy[15];
    return hs >= 0 && v >= 0 && v < 10 && mote_img_texel(&hair_img, hs * 12 + u, v) != hair_img.key;
}
/* ---- drawing a bow: held out at arm's length, the string drawn back to the chin by the near hand.
 * u to the front, v down, in the 12x16 frame of the explorer; bx,by = its corner on the screen. */
typedef struct { uint16_t *fb; int bx, by, right, hs; } BowPen;
static void bow_px(const BowPen *q, int u, int v, uint16_t c, int behind) {
    if (behind && body_at(u, v, q->hs)) return;
    int x = q->bx + (q->right ? u : 11 - u), y = q->by + v;
    if (x >= 0 && y >= 0 && x < MOTE_FB_W && y < MOTE_FB_H) q->fb[y * MOTE_FB_W + x] = c;
}
static void bow_line(const BowPen *q, int u, int v, int u2, int v2, uint16_t c, int behind) {
    int du = u2 - u, dv = v2 - v, n = abs(du) > abs(dv) ? abs(du) : abs(dv);
    for (int i = 0; i <= n; i++) bow_px(q, u + (du * i * 2 + (du < 0 ? -n : n)) / (2 * n), v + (dv * i * 2 + (dv < 0 ? -n : n)) / (2 * n), c, behind);
}
/* n = aim in eighths of a turn, up positive; ph = 0 just shot .. 1 ready for the next one */
static void draw_bow(uint16_t *fb, int who, int hs, int cell, int n, int right, int bx, int by, float ph) {
    BowPen q = { fb, bx, by, right, hs };
    n = n < -2 ? -2 : n > 2 ? 2 : n;
    int gu = k_bow_grip[n + 2][0], gv = k_bow_grip[n + 2][1], slant = n & 1, behind = n > 0;
    int fu = n == 2 || n == -2 ? 0 : 1, fv = n > 0 ? -1 : n < 0 ? 1 : 0;         /* the way it points */
    uint16_t str = 0xFFFF;
    for (int i = 0; i < 4; i++) if (k_bow_cell[i] == cell) str = LIT(k_bow_string[i]);
    for (const int8_t *a = k_arm_far[n + 2][0]; a[2] != 9; a += 3) bow_px(&q, a[0], a[1], s_tone[who][a[2]], 1);
    const MoteImage *hi = k_hand_img[k_hand_at[cell][0]]; int c = k_hand_at[cell][1];
    for (int v = 0; v < 20; v++) for (int u = 0; u < 20; u++) {
        uint16_t p = mote_img_texel(hi, c * 20 + u, (slant ? 20 : 0) + v);
        if (p == hi->key) continue;
        int a = u - 12, b = v - (slant ? 7 : 10), x = a, y = b;
        if (n == -1) y = -b; else if (n == 2) { x = b; y = -a; } else if (n == -2) { x = b; y = a; }
        bow_px(&q, gu + x, gv + y, LIT(p), behind);
    }
    int t1u, t1v, t2u, t2v;                                                       /* the tips of the bow */
    if (n == 0) { t1u = t2u = -4; t1v = -8; t2v = 8; }
    else if (slant) { t1u = -8; t1v = 3 * fv; t2u = 3; t2v = -8 * fv; }
    else { t1u = -8; t2u = 8; t1v = t2v = -4 * fv; }
    int k = slant ? 4 : n ? 6 : 7, nu = gu - fu * k, nv = gv - fv * k, drawn = ph > 0.35f;
    if (drawn) {
        bow_line(&q, gu + t1u, gv + t1v, nu, nv, str, behind); bow_line(&q, gu + t2u, gv + t2v, nu, nv, str, behind);
        for (int i = 0; i <= k + 4 - slant; i++)
            bow_px(&q, nu + fu * i, nv + fv * i, i < 2 ? LIT(rgb(240, 240, 232)) : i > k + 2 - slant ? LIT(rgb(216, 228, 240)) : LIT(rgb(184, 128, 72)), 0);
    } else bow_line(&q, gu + t1u, gv + t1v, gu + t2u, gv + t2v, str, behind);
    for (const int8_t *a = k_arm_far[n + 2][0]; a[2] != 9; a += 3)                /* the fingers close over the grip */
        if (a[2] >= 3 && !(drawn && (a[0] - gu) * fv == (a[1] - gv) * fu)) bow_px(&q, a[0], a[1], s_tone[who][a[2]], 0);
    for (const int8_t *a = k_arm_near[n + 2][0]; a[2] != 9; a += 3) bow_px(&q, a[0], a[1], s_tone[who][a[2]], 0);
}
static void swing_draw_core(uint16_t *fb, int who, int hs, uint8_t item, float use_t,
                            int8_t facing, float wx, float wy, float aim) {
    const ItemDef *def = &g_items[item];
    if (!item || use_t <= 0) return;
    int kind = def->kind;
    int cell = big_cell(item);
    if (cell < 0 && kind != IK_PICK && kind != IK_AXE && kind != IK_SWORD && kind != IK_BOW && kind != IK_HAMMER) return;
    int ix, iy;
    const MoteImage *img = item_icon(item, &ix, &iy);
    if (cell >= 0) img = k_big_img[k_big_at[cell][0]];
    int right = facing > 0;
    int cs = cell >= 0 ? 32 : 16;                        /* big in-hand sheet is 32px */
    int fx = cell >= 0 ? k_big_at[cell][1] * 32 : ix;
    int fy = cell >= 0 ? 0 : iy;
    float sc = cell >= 0 ? HAND_SC : 0.9f;
    /* hand position on the body */
    float hxf = wx - g_cam_x + facing * 2.0f;
    float hyf = wy - 9.0f - g_cam_y;
    if (kind == IK_PICK || kind == IK_AXE || kind == IK_SWORD || kind == IK_HAMMER) {
        float dur = def->speed / 30.0f;
        float ph = 1.0f - (use_t / dur);                     /* 0..1 through the swing */
        if (ph < 0) ph = 0; else if (ph > 1) ph = 1;
        /* blade direction (screen-clockwise angle from +x) sweeps over the head
         * and down in front; mirrored when facing left */
        float d0 = -2.35f, d1 = 0.45f;                       /* radians */
        float delta = d0 + (d1 - d0) * ph;
        if (!right) delta = 3.14159f - delta;
        /* unrotated blade dir: right art -45deg, mirrored art -135deg */
        float ang = delta - (right ? -0.785f : -2.356f);
        {   /* the grip follows the drawn hand: behind the head, over the shoulder, out in front */
            float hx = ph < 0.3f ? 1.5f : ph < 0.55f ? 10.0f : 10.5f, hy = ph < 0.3f ? 4.0f : ph < 0.55f ? 4.5f : 10.0f;
            int r = (int)floorf(hx - 5.5f); hxf = (float)((int)wx - g_cam_x + (right ? r : -1 - r));   /* mirrored like the body */ hyf = wy - 16.0f - g_cam_y + hy;
        }
        if (HAS_HAND(cell)) {
            if (STREAK) {
                float st = (d0 + (d1 - d0) * ph) / 0.7853982f + 0.5f, fr = st - floorf(st); int n = (int)floorf(st);
                if (n > -3 && fr < 0.5f)
                    draw_streak(fb, right ? n : 4 - n, right ? 1 : -1, (int)floorf(hxf + 0.5f), (int)floorf(hyf + 0.5f), fr);
            }
            draw_hand(fb, cell, (int)floorf(delta / 0.7853982f + 0.5f) & 7, (int)floorf(hxf + 0.5f), (int)floorf(hyf + 0.5f));
            return;
        }
        /* grip in source px (rel. center): lower-left, mirrored -> lower-right */
        float gpx = (right ? -0.30f : 0.30f) * cs, gpy = 0.30f * cs;
        float ca = cosf(ang), sa = sinf(ang);
        float cx = hxf - (ca * gpx - sa * gpy) * sc;
        float cy = hyf - (sa * gpx + ca * gpy) * sc;
        draw_turned(fb, img, cx, cy, fx, fy, cs, ang, sc, cell >= 0 && !right);
    } else if (kind == IK_BOW) {
        float dx = facing * cosf(aim), dy = -sinf(aim);
        float delta = atan2f(dy, dx);
        /* bow art fires +x unrotated; mirrored row fires -x */
        float ang = right ? delta : (delta - 3.14159f);
        if (HAS_HAND(cell)) {       /* the aim to the nearest eighth of a turn, up positive */
            int n = (int)floorf(aim / 0.7853982f + 0.5f);
            if (k_hand_style[cell] == 1) {      /* a bow */
                draw_bow(fb, who, hs, cell, n, right, (int)wx - g_cam_x - 6, (int)wy - g_cam_y - 16, 1.0f - use_t * 30.0f / def->speed);
                return;
            }
            int hx = (int)wx - g_cam_x + (right ? 4 : -5), hy = (int)floorf(wy - 6.0f - g_cam_y + 0.5f);
            int staff = k_hand_style[cell] == 2;
            uint16_t keep[3];       /* the drawn hand, three pixels: put back on top of the grip it holds */
            for (int i = 0; i < 3; i++) {
                int x = hx + (i & 1) * facing, y = hy + (i >> 1);
                keep[i] = x >= 0 && y >= 0 && x < MOTE_FB_W && y < MOTE_FB_H ? fb[y * MOTE_FB_W + x] : 0;
            }
            if (staff) {
                int dir = n > 0 ? 6 : (7 - n) & 7;
                draw_hand(fb, cell, right ? dir : (12 - dir) & 7, hx, hy);
            }
            const MoteImage *hi = k_hand_img[k_hand_at[cell][0]]; int c = k_hand_at[cell][1], slant = n & 1;
            int ox = hx, oy = hy;
            if (!staff) for (int v = 0; v < 20; v++) for (int u = 0; u < 20; u++) {
                uint16_t p = mote_img_texel(hi, c * 20 + u, (slant ? 20 : 0) + v);
                if (p == hi->key) continue;
                int a = u - (slant ? 8 : 3), b = v - (slant ? 14 : 12), x = a, y = b;
                /* turned about its grip; straight up or down it lies in front, the grip towards the body */
                if (n == 2) { x = -b; y = -a; } else if (n < 0) { x = -b; y = a; }
                x = ox + (right ? x : -x); y += oy;
                if (x >= 0 && y >= 0 && x < MOTE_FB_W && y < MOTE_FB_H) fb[y * MOTE_FB_W + x] = LIT(p);
            }
            for (int i = 0; i < 3; i++) {
                int x = hx + (i & 1) * facing, y = hy + (i >> 1);
                if (x >= 0 && y >= 0 && x < MOTE_FB_W && y < MOTE_FB_H) fb[y * MOTE_FB_W + x] = keep[i];
            }
            return;
        }
        draw_turned(fb, img, hxf + facing * 4.0f, hyf - 1.0f, fx, fy, cs, ang, sc, cell >= 0 && !right);
    }
}

void player_draw_swing(uint16_t *fb);
void player_draw_swing(uint16_t *fb) {
    swing_draw_core(fb, 0, g_pl.armor[0] ? HAIR_HELM : g_pl.hair_style < 13 ? g_pl.hair_style : -1, player_item(), g_pl.use_t,
                    g_pl.facing, g_pl.x, g_pl.y, s_aim_ang);
}

/* the rope + claw, screen space (overlay, before darkness) */
static void rope_draw_core(uint16_t *fb, float px, float py, uint8_t grap, float grx, float gry) {
    if (!grap) return;
    int hx = (int)px - g_cam_x, hy = (int)py - 9 - g_cam_y;
    int gx = (int)grx - g_cam_x, gy = (int)gry - g_cam_y;
    mote->draw_line(fb, hx, hy, gx, gy, rgb(120, 92, 54), 0, MOTE_FB_H);
    mote->draw_line(fb, hx, hy - 1, gx, gy - 1, rgb(90, 66, 38), 0, MOTE_FB_H);
    /* claw */
    uint16_t iron = grap == 2 ? rgb(210, 212, 220) : rgb(180, 182, 190);
    mote->draw_rect(fb, gx - 1, gy - 1, 3, 3, iron, 1, 0, MOTE_FB_H);
    mote->draw_pixel(fb, gx - 2, gy - 2, iron);
    mote->draw_pixel(fb, gx + 2, gy - 2, iron);
}

void player_draw_rope(uint16_t *fb);
void player_draw_rope(uint16_t *fb) {
    rope_draw_core(fb, g_pl.x, g_pl.y, g_pl.grap, g_pl.grap_x, g_pl.grap_y);
}

/* ---- co-op friend rendering ------------------------------------------------ */
float player_aim(void) { return s_aim_ang; }

uint8_t player_clip_id(void) {
    if (s_clip == &player_walk) return 1;
    if (s_clip == &player_jump || s_clip == &player_fall) return 2;
    if (s_clip == &player_swing || s_clip == &s_aim_clip || s_clip == &player_aimbow) return 3;
    return 0;
}

void player_draw_net(const NetPeerDraw *v) {
    if (v->hidden || !s_body2_px) return;
    static const MoteAnimClip *k_clips[4];
    k_clips[0] = &player_idle; k_clips[1] = &player_walk;
    k_clips[2] = &player_jump; k_clips[3] = use_clip(v->item);
    const MoteAnimClip *c = k_clips[v->clip & 3];
    if (s_clip2 != c) { s_clip2 = c; mote_anim_play(&s_anim2, c); }
    mote_anim_tick(&s_anim2, g_dt);
    int cell = mote_anim_cell(&s_anim2), sfx = mote_anim_fx(&s_anim2, &player_sheet), sfy = mote_anim_fy(&s_anim2, &player_sheet);
    int sw = swing_cell(v->item, v->use_t);
    if (sw >= 0) { cell = sw; sfx = cell % 4 * 12; sfy = cell / 4 * 16; }
    int sx = (int)v->x - 6, sy = (int)v->y - 16;
    uint8_t flip = v->facing < 0 ? MOTE_SPR_HFLIP : 0;
    MoteSprite body = {
        .img = &s_body2_img, .x = (int16_t)sx, .y = (int16_t)sy,
        .fx = (uint16_t)sfx,
        .fy = (uint16_t)sfy,
        .fw = player_sheet.tile_w, .fh = player_sheet.tile_h,
        .layer = 10, .flags = flip,
    };
    mote->scene2d_add(&body);
    if (s_net_hair_style <= HAIR_HELM) {
        int dx = 0, dy = 0;
        if (cell < PLAYER_FRAMES) { dx = player_head_dx[cell]; dy = player_head_dy[cell]; }
        if (flip) dx = -dx;
        MoteSprite hair = {
            .img = &s_hair2_img, .x = (int16_t)(sx + dx), .y = (int16_t)(sy + dy),
            .fx = (uint16_t)(s_net_hair_style * 12), .fy = 0, .fw = 12, .fh = 10,
            .layer = 11, .flags = flip,
        };
        mote->scene2d_add(&hair);
    }
}

void player_draw_net_overlay(uint16_t *fb, const NetPeerDraw *v) {
    if (v->hidden) return;
    rope_draw_core(fb, v->x, v->y, v->grap, v->gx, v->gy);
    swing_draw_core(fb, 1, s_net_hair_style <= HAIR_HELM ? s_net_hair_style : -1, v->item, v->use_t, v->facing, v->x, v->y, v->aim);
}
