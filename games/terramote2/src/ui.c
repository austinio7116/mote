/* TerraMote — HUD, inventory/crafting UI, chest UI, title, character creator. */
#include "terra.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

#include "title_pic.h"
#include "trader_face.h"
#include "ui.h"    /* ui_img: 12px cells: hearts 0-2, slots 3-4, reticle 5, bubble 6, arrows 7-8 */

const MoteImage *g_ui_sheet = &ui_img;
Chest *g_open_chest;

extern int g_ret_c, g_ret_r;
extern float g_aim_x, g_aim_y;
extern uint8_t g_ui_fresh;
void land_strip(uint16_t *fb, int x, int y, int w, int h, int mat);
void player_blit_big(uint16_t *fb, int px, int py, int cell, int z);
static const uint8_t k_stride[6] = { 3, 4, 5, 6, 7, 8 };   /* walking, as bake packs the frames */
extern uint8_t g_old_sounds;
extern const uint16_t g_skin_opts[4], g_hair_opts[8], g_cloth_opts[8];
int npc_boss_hp(int *max);

#define ICS 16      /* items.png cell size */

static char  s_toast[48];
static float s_toast_t;
static uint8_t s_tab;          /* 0 items, 1 craft */
static int   s_cur;            /* inventory cursor 0..31, 32..34 armor */
static Slot  s_held;
static int   s_craft_cur;
static int   s_game_cur;       /* GAME tab cursor: resume / save / quit */
static uint8_t s_inv_cat;      /* ITEMS tab filter: 0 ALL + item_cat categories */
static uint8_t s_inv_on_pager; /* cursor is up on the filter pager row */
static int   s_chest_cur;      /* 0..7 chest, 8..39 inventory */
static int   s_title_cur = -1;                 /* -1: not chosen yet, starts on CONTINUE when a world is saved */
static int   s_create_cur;
static uint8_t s_create_join;   /* creator BEGIN! -> join co-op instead of a new world */
static float s_ui_t;

void ui_toast(const char *msg) {
    strncpy(s_toast, msg, sizeof(s_toast) - 1);
    s_toast[sizeof(s_toast) - 1] = 0;
    s_toast_t = 2.6f;
}

void ui_toast_drop(const char *msg) { if (!strncmp(s_toast, msg, sizeof s_toast - 1)) s_toast_t = 0; }

void ui_toast_time(float t) { s_toast_t = t; }

/* a new world: the buttons, one after the other */
static const char *k_steps[] = { "LEFT / RIGHT: WALK", "A: JUMP", "UP / DOWN: AIM", "HOLD B: USE WHAT YOU HOLD", "LB / RB: CHANGE TOOL", "MENU: BAG, CRAFTING AND MAP", "CUT A TREE WITH THE AXE", "WITH 10 WOOD, CRAFT A WORKBENCH", "A CHEST ABOVE GROUND BRINGS A TRADER" };
#define N_STEPS (int)(sizeof k_steps / sizeof *k_steps)
static int s_step = N_STEPS;
void ui_first_steps(void);
void ui_first_steps(void) { s_step = 0; }
void ui_tick(float dt) {
    s_ui_t += dt;
    int was = s_toast_t > 0;
    if (was) s_toast_t -= dt;
    if (!g_ctl_old) { if (g_state == GS_PLAY && !npc_boss_kind()) steps_tick(dt, s_toast_t <= 0); }
    else if (!was && s_step < N_STEPS && g_state == GS_PLAY) { ui_toast(k_steps[s_step++]); s_toast_t = 4.0f; }
}

/* ------------------------------------------------------------ drawing bits -- */
/* one set of colours for every screen: slate panels in a wooden frame */
#define U_BACK   rgb(34, 32, 48)
#define U_PANEL  rgb(48, 44, 66)
#define U_SLOT   rgb(58, 54, 78)
#define U_SLOTHI rgb(82, 78, 106)
#define U_SLOTLO rgb(26, 24, 38)
#define U_SEL    rgb(255, 216, 96)
#define U_SELBG  rgb(98, 82, 74)
#define U_TEXT   rgb(250, 240, 214)
#define U_DIM    rgb(172, 164, 176)
#define U_GOOD   rgb(150, 226, 122)
#define U_BAD    rgb(248, 128, 108)
#define U_WOOD1  rgb(212, 162, 98)
#define U_WOOD2  rgb(152, 104, 60)
#define U_WOOD3  rgb(92, 58, 38)

static void box(uint16_t *fb, int x, int y, int w, int h, uint16_t c) { mote->draw_rect(fb, x, y, w, h, c, 1, 0, MOTE_FB_H); }
static const MoteFont *med(void) { return mote->ui_font(MOTE_FONT_MED); }

/* a panel in a wooden frame */
static void panel(uint16_t *fb, int x, int y, int w, int h) {
    box(fb, x + 1, y, w - 2, h, U_WOOD3); box(fb, x, y + 1, w, h - 2, U_WOOD3);
    box(fb, x + 1, y + 1, w - 2, h - 2, U_WOOD2);
    box(fb, x + 1, y + 1, w - 2, 1, U_WOOD1);
    box(fb, x + 3, y + 3, w - 6, h - 6, U_BACK);
}

/* text that has to fit: the body font, or cut at the last word that fits */
static void text_fit(uint16_t *fb, int x, int y, int maxw, uint16_t col, const char *t) {
    const MoteFont *f = med();
    char b[48];
    strncpy(b, t, sizeof b - 1); b[sizeof b - 1] = 0;
    for (int n = (int)strlen(b); n > 0 && mote_fontw(f, b) > maxw; ) b[--n] = 0;
    mote->text_font(fb, f, b, x, y, col);
}
/* a name in a list row: on one line, or on two if it is long */
static void text_row(uint16_t *fb, int x, int y, int maxw, uint16_t col, const char *t) {
    const MoteFont *f = med();
    const char *sp = 0;
    if (mote_fontw(f, t) > maxw) for (const char *c = t; *c; c++) if (*c == ' ') sp = c;
    if (!sp) { text_fit(fb, x, y + 2, maxw, col, t); return; }
    char b[32]; int n = (int)(sp - t); if (n > 31) n = 31;
    memcpy(b, t, (size_t)n); b[n] = 0;
    text_fit(fb, x, y - 2, maxw, col, b);
    text_fit(fb, x, y + 6, maxw, col, sp + 1);
}
/* names as the lists show them: a few long ones in a shorter form */
static const char *item_label(int id) {
    switch (id) {
    case I_WALL_STONEBRICK: return "STONE BRICK WALL";
    case I_WALL_CLAYBRICK:  return "CLAY BRICK WALL";
    case I_EMBERSPLITTER:   return "EMBER SPLITTER";
    }
    return g_items[id].name;
}

/* small figures with a dark edge: counts on the slots, damage in the world */
static const uint32_t k_fig4[13] = {                                  /* 4 wide, 6 high */
    0x699996, 0x262227, 0x691247, 0xE12196, 0x99F111, 0xF8E196, 0x68E996, 0xF12244, 0x696996, 0x699716,   /* 0-9 */
    0x000000, 0x0A44A0, 0x04E400 };                                                                       /* blank x + */
void ui_figures(uint16_t *fb, const char *t, int x, int y, uint16_t col) {
    for (int pass = 0; pass < 2; pass++) {
        int cx = x;
        for (const char *c = t; *c; c++, cx += 5) {
            int k = *c >= '0' && *c <= '9' ? *c - '0' : *c == 'x' ? 11 : *c == '+' ? 12 : 10;
            uint32_t g = k_fig4[k];
            for (int v = 0; v < 6; v++)
                for (int u = 0; u < 4; u++) {
                    if (!((g >> (23 - (v * 4 + u))) & 1)) continue;
                    if (pass) mote->draw_pixel(fb, cx + u, y + v, col);
                    else box(fb, cx + u - 1, y + v - 1, 3, 3, rgb(24, 18, 34));
                }
        }
    }
}

static void icon(uint16_t *fb, int item, int x, int y) {
    if (!item) return;
    int ix, iy; const MoteImage *im = item_icon(item, &ix, &iy);
    mote->blit(fb, im, x, y, ix, iy, ICS, ICS, 0, 0, MOTE_FB_H);
}
/* an icon as a faint shape: what belongs in an empty slot */
static void ghost(uint16_t *fb, int item, int x, int y) {
    int ix, iy; const MoteImage *im = item_icon(item, &ix, &iy);
    for (int v = 0; v < ICS; v++) for (int u = 0; u < ICS; u++) {
        uint16_t p = mote_img_texel(im, ix + u, iy + v);
        if (p != im->key) mote->draw_pixel(fb, x + u, y + v, U_SLOTHI);
    }
}
/* slots are 16 pixels apart; the picture fills the slot */
static void slot_frame(uint16_t *fb, int x, int y, int sel) {
    box(fb, x, y, 16, 16, U_SLOTLO);
    box(fb, x, y, 15, 15, sel ? U_SELBG : U_SLOT);
    box(fb, x, y, 15, 1, U_SLOTHI);
}
static void sel_box(uint16_t *fb, int x, int y) {
    mote->draw_rect(fb, x, y, 16, 16, U_SEL, 0, 0, MOTE_FB_H);
}
static void count_draw(uint16_t *fb, int n, int x, int y) {
    char b[6]; snprintf(b, 6, "%d", n);
    ui_figures(fb, b, x + 15 - (int)strlen(b) * 5, y + 9, rgb(255, 255, 255));
}
static void slot_draw(uint16_t *fb, const Slot *s, int x, int y, int sel) {
    slot_frame(fb, x, y, sel);
    if (s->item) {
        icon(fb, s->item, x, y);
        if (s->count > 1) count_draw(fb, s->count, x, y);
    }
}

/* ------------------------------------------------------------------ HUD ----- */
static void two_lines(const char *t, char l1[48], char l2[48], int maxw) {      /* split near the middle if it is long */
    l2[0] = 0; strncpy(l1, t, 47); l1[47] = 0;
    if (mote_fontw(med(), l1) <= maxw) return;
    int n = (int)strlen(l1), best = -1;
    for (int i = 1; i < n - 1; i++)
        if (l1[i] == ' ' && (best < 0 || (i - n / 2) * (i - n / 2) < (best - n / 2) * (best - n / 2))) best = i;
    if (best > 0) { strcpy(l2, l1 + best + 1); l1[best] = 0; }
}
static void toast_draw(uint16_t *fb, int bottom) {
    if (s_toast_t <= 0 || g_asleep) return;
    const MoteFont *f = med();
    char l1[48], l2[48]; two_lines(s_toast, l1, l2, 114);
    int w = mote_fontw(f, l1), w2 = l2[0] ? mote_fontw(f, l2) : 0, h = l2[0] ? 26 : 15;
    if (w2 > w) w = w2;
    w += 12; if (w > 128) w = 128;
    int x = (MOTE_FB_W - w) / 2, y = bottom - h;
    box(fb, x + 1, y, w - 2, h, U_WOOD3); box(fb, x, y + 1, w, h - 2, U_WOOD3);
    box(fb, x + 1, y + 1, w - 2, h - 2, U_BACK);
    mote_ftextc(mote, fb, f, 64, y + 2, rgb(255, 232, 160), l1);
    if (l2[0]) mote_ftextc(mote, fb, f, 64, y + 13, rgb(255, 232, 160), l2);
}

const char *ctl_label(int *sx, int *sy);
const char *ctl_why(void);
int ctl_taken(void);
int weapon_big_draw(uint16_t *fb, uint8_t item, int x, int y);
static void big_pic(uint16_t *fb, int item, int x, int y);
static void corners(uint16_t *fb, int x0, int y0, int x1, int y1, int len, uint16_t c) {      /* marks round a box, outside it */
    for (int e = 0; e < 4; e++) {
        int cx = e & 1 ? x1 : x0, cy = e & 2 ? y1 : y0, dx = e & 1 ? -1 : 1, dy = e & 2 ? -1 : 1;
        for (int k = 0; k < len; k++) { mote->draw_pixel(fb, cx + dx * k, cy, c); mote->draw_pixel(fb, cx, cy + dy * k, c); }
        mote->draw_pixel(fb, cx + dx, cy + dy, rgb(48, 36, 48));
    }
}
static void cracks(uint16_t *fb, int c, int r) {
    if (g_pl.mine_c != c || g_pl.mine_r != r || g_pl.mine_t <= 0) return;
    int rx = c * TILE - g_cam_x, ry = r * TILE - g_cam_y, h = g_tiles[fg_at(c, r)].hardness;
    static const uint8_t CR[18][2] = { {3,3},{4,4},{4,3},{2,2},{5,5},{5,2},{2,4},{1,1},{6,5},{6,1},{1,5},{3,5},{0,1},{7,6},{6,0},{0,6},{3,6},{4,0} };
    int n = (int)(g_pl.mine_t / ((h ? h : 1) * 8.0f) * 18.0f) + 1; if (n > 18) n = 18;
    for (int k = 0; k < n; k++) {
        mote->draw_pixel(fb, rx + CR[k][0], ry + CR[k][1] + 1, rgb(236, 224, 200));
        mote->draw_pixel(fb, rx + CR[k][0], ry + CR[k][1], rgb(30, 20, 30));
    }
}
/* the new controls: the building cursor with the thing itself, or what B will do */
static void aim_draw(uint16_t *fb) {
    uint8_t held = g_pl.inv[g_pl.hot].item; int kind = g_items[held].kind;
    uint8_t what = kind == IK_BLOCK ? piece_now(held) : g_items[held].place;
    if (g_build_on) {
        int c = g_cur_c, r = g_cur_r, w = 1, h = 1, x = c * TILE - g_cam_x, y = r * TILE - g_cam_y, put = (kind == IK_BLOCK || kind == IK_WALL) && !ctl_taken(), bad = put && ctl_why();
        if (put) {
            if (kind == IK_BLOCK) world_piece_size(what, &w, &h);
            if (g_pl.mine_c < 0) land_ghost(fb, what, kind == IK_WALL, c, r, !bad);
        }
        cracks(fb, c, r);
        uint16_t col = bad ? U_BAD : put ? U_GOOD : rgb(255, 250, 214);
        corners(fb, x - 1, y - 1 - (h - 1) * 8, x + w * 8, y + 8, 3, col);
        if (w > 1 || h > 1) mote->draw_rect(fb, x, y, 8, 8, col, 0, 0, MOTE_FB_H);        /* the cursor's own tile */
        if (kind == IK_WALL || kind == IK_HAMMER) for (int k = 0; k < 8; k += 2) { mote->draw_pixel(fb, x + k, y - 1, col); mote->draw_pixel(fb, x + 7 - k, y + 8, col); mote->draw_pixel(fb, x - 1, y + 7 - k, col); mote->draw_pixel(fb, x + 8, y + k, col); }
        return;
    }
    if (g_bar_open) return;
    if (g_tgt >= 0 && g_en[g_tgt].kind) {                 /* whom the next blow or shot goes to */
        int hw, hh; npc_half(g_tgt, &hw, &hh);
        int x = (int)g_en[g_tgt].x - g_cam_x, y = (int)g_en[g_tgt].y - g_cam_y;
        corners(fb, x - hw - 2, y - hh - 2, x + hw + 1, y + hh + 1, 4, rgb(255, 96, 72));
        return;
    }
    if (g_ret_ok) {
        int x = g_ret_c * TILE - g_cam_x, y = g_ret_r * TILE - g_cam_y, w = 1, h = 1;
        if (g_ret_ok == 2) { if (kind == IK_BLOCK) world_piece_size(what, &w, &h); land_ghost(fb, what, kind == IK_WALL, g_ret_c, g_ret_r, 1); }
        cracks(fb, g_ret_c, g_ret_r);
        corners(fb, x - 1, y - 1 - (h - 1) * 8, x + w * 8, y + 8, 3, rgb(255, 250, 214));
        return;
    }
    /* nothing to mark: a few dots show where the hook or a shot would go */
    float a = player_aim(), dx = g_pl.facing * cosf(a), dy = -sinf(a);
    int hx = (int)g_pl.x - g_cam_x, hy = (int)g_pl.y - 9 - g_cam_y;
    for (int k = 0; k < 4; k++) mote->draw_pixel(fb, hx + (int)(dx * (12 + k * 5)), hy + (int)(dy * (12 + k * 5)), rgb(255, 240, 150));
}
/* building: what the buttons do, or why the thing cannot stand there */
extern uint8_t g_turns;
static void build_sign(uint16_t *fb) {
    const MoteFont *f = med(); const char *w = ctl_why();
    uint8_t held = g_pl.inv[g_pl.hot].item; int kind = g_items[held].kind, put = (kind == IK_BLOCK || kind == IK_WALL) && !ctl_taken();
    box(fb, 0, 114, MOTE_FB_W, 14, U_WOOD3); box(fb, 0, 115, MOTE_FB_W, 13, U_BACK);
    if (w) mote_ftextc(mote, fb, f, 64, 115, U_BAD, w);
    else {
        if (put) mote->text_font(fb, f, "B: PLACE", 3, 115, U_GOOD);
        if (ctl_taken()) mote->text_font(fb, f, "A: TAKE AWAY", 125 - mote_fontw(f, "A: TAKE AWAY"), 115, U_SEL);
        if (!put && !ctl_taken()) mote_ftextc(mote, fb, f, 64, 115, U_SEL, "MOVE TO A BLOCK");
    }
    if (kind == IK_BLOCK && piece_forms(held) && (w || g_turns < 6)) {   /* it can be turned: told until it has been done a few times, and when the thing cannot stand as it is */
        const char *s = "LB + LEFT/RIGHT: TURN"; int n = mote_fontw(f, s) + 8;
        box(fb, 64 - n / 2, 101, n, 13, U_WOOD3); box(fb, 65 - n / 2, 102, n - 2, 12, U_BACK);
        mote_ftextc(mote, fb, f, 64, 102, U_SEL, s);
    }
    if (g_build_on == 2) {                                /* it stays on: a small sign */
        const char *s = "RB: STOP"; int n = mote_fontw(f, s) + 6;
        box(fb, 128 - n, 30, n, 13, U_WOOD3); box(fb, 129 - n, 31, n - 1, 11, U_BACK);
        mote->text_font(fb, f, s, 131 - n, 30, U_SEL);
    }
}
/* LB held: the bar large, two rows of four */
static void bar_draw(uint16_t *fb) {
    const MoteFont *f = med();
    box(fb, 0, 0, MOTE_FB_W, 98, U_WOOD3); box(fb, 0, 0, MOTE_FB_W, 96, U_BACK); box(fb, 0, 96, MOTE_FB_W, 1, U_WOOD1);
    for (int i = 0; i < HOTBAR; i++) {
        int x = (i & 3) * 32, y = (i >> 2) * 33; const Slot *s = &g_pl.inv[i];
        big_pic(fb, s->item, x, y);
        mote->draw_rect(fb, x, y, 32, 33, U_SLOTLO, 0, 0, MOTE_FB_H);
        if (s->count > 1) { char b[6]; snprintf(b, 6, "%d", s->count); ui_figures(fb, b, x + 29 - (int)strlen(b) * 5, y + 24, rgb(255, 255, 255)); }
    }
    { int x = (g_pl.hot & 3) * 32, y = (g_pl.hot >> 2) * 33; mote->draw_rect(fb, x, y, 32, 33, U_SEL, 0, 0, MOTE_FB_H); mote->draw_rect(fb, x + 1, y + 1, 30, 31, U_SEL, 0, 0, MOTE_FB_H); }
    uint8_t it = g_pl.inv[g_pl.hot].item;
    box(fb, 0, 67, MOTE_FB_W, 14, U_PANEL);
    mote_ftextc(mote, fb, f, 64, 68, it ? U_TEXT : U_DIM, it ? item_label(it) : "EMPTY");
    int n = inv_count(I_POTION_HEAL); char b[24];
    snprintf(b, 24, n ? "B: HEAL  (%d POTIONS)" : "NO HEALING POTION", n); if (n == 1) strcpy(b, "B: HEAL  (1 POTION)");
    mote_ftextc(mote, fb, f, 64, 82, n ? U_GOOD : U_DIM, b);
}
/* in bed: the picture darkens, the night runs by */
static void sleep_draw(uint16_t *fb) {
    const MoteFont *f = med(); const char *s = bed_wait() ? "FRIEND IS STILL UP" : "A: GET UP";
    for (int i = 0; i < MOTE_FB_W * MOTE_FB_H; i++) fb[i] = (uint16_t)(((fb[i] >> 1) & 0x7BEF) + ((fb[i] >> 3) & 0x18E3));
    box(fb, 0, 114, MOTE_FB_W, 14, U_WOOD3); box(fb, 0, 115, MOTE_FB_W, 13, U_BACK);
    mote_ftextc(mote, fb, f, 64, 115, U_SEL, s);
    toast_draw(fb, 110);
}
void ui_hud(uint16_t *fb) {
    if (g_asleep) { sleep_draw(fb); return; }
    for (int i = 0; i < HOTBAR; i++) slot_draw(fb, &g_pl.inv[i], i * 16, 0, i == g_pl.hot);
    if (g_pl.hot >= 0 && g_pl.hot < HOTBAR) sel_box(fb, g_pl.hot * 16, 0);
    if (!g_ctl_old && player_item() != g_pl.inv[g_pl.hot].item)      /* the tool taken up by itself lights up */
        for (int i = 0; i < HOTBAR; i++) if (g_pl.inv[i].item == player_item()) {
            mote->draw_rect(fb, i * 16, 0, 16, 16, rgb(152, 240, 255), 0, 0, MOTE_FB_H); mote->draw_rect(fb, i * 16 + 1, 1, 14, 14, rgb(72, 168, 208), 0, 0, MOTE_FB_H);
            break;
        }
    /* hearts, five to a row */
    int hearts = g_pl.maxhp / 20;
    for (int i = 0; i < hearts; i++) {
        int cell = 2;
        if (g_pl.hp >= (i + 1) * 20) cell = 0;
        else if (g_pl.hp > i * 20) cell = 1;
        mote->blit(fb, &ui_img, 2 + (i % 5) * 11, 18 + (i / 5) * 10, cell * 12, 0, 12, 12, 0, 0, MOTE_FB_H);
    }
    if (!npc_boss_kind()) {                     /* coins; a demon is not covered by them */
        char b[10]; snprintf(b, 10, "%d", inv_count(I_COIN));
        const MoteFont *f = med();
        int w = mote_fontw(f, b);
        icon(fb, I_COIN, MOTE_FB_W - 15, 15);
        mote->text_font(fb, f, b, MOTE_FB_W - 16 - w + 1, 18, rgb(40, 28, 40));
        mote->text_font(fb, f, b, MOTE_FB_W - 16 - w, 17, rgb(255, 232, 140));
    }
    /* breath */
    if (g_pl.breath < 7.9f) {
        int nb = (int)(g_pl.breath + 0.99f), y = 19 + (hearts + 4) / 5 * 10;
        for (int i = 0; i < nb && i < 8; i++)
            mote->blit(fb, &ui_img, 2 + i * 9, y, 6 * 12, 0, 12, 12, 0, 0, MOTE_FB_H);
    }
    /* aim: dots from the hand to a small cross, corner marks round the target
     * block, and cracks that spread over it while you dig */
    if (g_state == GS_PLAY && !g_ctl_old) aim_draw(fb);
    if (g_state == GS_PLAY && g_ctl_old) {
        int hx = (int)g_pl.x - g_cam_x, hy = (int)g_pl.y - 8 - g_cam_y;
        int ax = (int)g_aim_x - g_cam_x, ay = (int)g_aim_y - g_cam_y;
        for (int k = 1; k <= 4; k++)
            mote->draw_pixel(fb, hx + (ax - hx) * k / 5, hy + (ay - hy) * k / 5, rgb(255, 240, 150));
        int rx = g_ret_c * TILE - g_cam_x, ry = g_ret_r * TILE - g_cam_y;
        if (rx > -8 && rx < 128 && ry > -8 && ry < 128) {
            if (g_pl.mine_c == g_ret_c && g_pl.mine_r == g_ret_r && g_pl.mine_t > 0) {
                const TileDef *td = &g_tiles[fg_at(g_ret_c, g_ret_r)];
                float frac = g_pl.mine_t / ((float)(td->hardness ? td->hardness : 1) * 8.0f);
                static const uint8_t CR[18][2] = { {3,3},{4,4},{4,3},{2,2},{5,5},{5,2},{2,4},{1,1},{6,5},{6,1},{1,5},{3,5},{0,1},{7,6},{6,0},{0,6},{3,6},{4,0} };
                int n = (int)(frac * 18.0f) + 1; if (n > 18) n = 18;
                for (int k = 0; k < n; k++) {
                    mote->draw_pixel(fb, rx + CR[k][0], ry + CR[k][1] + 1, rgb(236, 224, 200));
                    mote->draw_pixel(fb, rx + CR[k][0], ry + CR[k][1], rgb(30, 20, 30));
                }
            }
            for (int e = 0; e < 4; e++) {
                int cx = e & 1 ? rx + 8 : rx - 1, cy = e & 2 ? ry + 8 : ry - 1, dx = e & 1 ? -1 : 1, dy = e & 2 ? -1 : 1;
                for (int k = 0; k < 3; k++) {
                    mote->draw_pixel(fb, cx + dx * k, cy, rgb(255, 250, 214));
                    mote->draw_pixel(fb, cx, cy + dy * k, rgb(255, 250, 214));
                }
                mote->draw_pixel(fb, cx + dx, cy + dy, rgb(48, 36, 48));
            }
        }
        box(fb, ax - 1, ay, 3, 1, rgb(255, 255, 255)); box(fb, ax, ay - 1, 1, 3, rgb(255, 255, 255));
    }
    if (!g_ctl_old) {   /* what B does here */
        int tx, ty; const char *l = ctl_label(&tx, &ty);
        if (l && !trader_can_talk() && !g_build_on && !g_bar_open) {
            const MoteFont *f = med(); int w = mote_fontw(f, l) / 2 + 2;
            tx = mote_clampi(tx, w, 128 - w); if (ty < 48) ty = 48;
            box(fb, tx - w, ty - 15, w * 2, 13, U_WOOD3); box(fb, tx - w + 1, ty - 14, w * 2 - 2, 11, U_BACK);
            mote_ftextc(mote, fb, f, tx, ty - 15, U_SEL, l);
        }
    }
    {   /* the trader is waiting */
        int tx, ty;
        if (!g_build_on && !g_bar_open && trader_label_at(&tx, &ty)) {
            const MoteFont *f = med();
            int w = mote_fontw(f, "B: TRADE") / 2 + 2;
            tx = mote_clampi(tx, w, 128 - w);
            box(fb, tx - w, ty - 32, w * 2, 13, U_WOOD3); box(fb, tx - w + 1, ty - 31, w * 2 - 2, 11, U_BACK);
            mote_ftextc(mote, fb, f, tx, ty - 32, U_SEL, "B: TRADE");
        }
    }
    /* the boss */
    int bmax, bhp = npc_boss_hp(&bmax), low = 124;
    if (bhp > 0) {
        const MoteFont *f = med();
        box(fb, 8, 118, 112, 8, rgb(48, 20, 32));
        int w = (int)(110.0f * bhp / bmax); if (w < 1) w = 1;
        box(fb, 9, 119, w, 6, rgb(206, 44, 60)); box(fb, 9, 119, w, 2, rgb(250, 116, 108));
        mote_ftextc(mote, fb, f, 65, 107, rgb(48, 20, 32), boss_name(npc_boss_kind()));
        mote_ftextc(mote, fb, f, 64, 106, rgb(255, 214, 200), boss_name(npc_boss_kind()));
        low = 104;
    }
    if (g_state == GS_PLAY && g_build_on) { build_sign(fb); return; }
    toast_draw(fb, low);
    if (g_state == GS_PLAY && g_bar_open) bar_draw(fb);
}

/* --------------------------------------------------------------- inventory -- */
#define BIGPIC 1
int weapon_big_draw(uint16_t *fb, uint8_t item, int x, int y);
/* what is chosen, large: weapons and tools have a picture of their own, other things show their icon twice the size */
static void big_pic(uint16_t *fb, int item, int x, int y) {
    box(fb, x, y, 32, 32, rgb(44, 48, 72));
    if (!item || weapon_big_draw(fb, (uint8_t)item, x, y)) return;
    int ix, iy; const MoteImage *im = item_icon(item, &ix, &iy);
    for (int v = 0; v < ICS; v++) for (int u = 0; u < ICS; u++) {
        uint16_t p = mote_img_texel(im, ix + u, iy + v);
        if (p != im->key) box(fb, x + u * 2, y + v * 2, 2, 2, p);
    }
}
static void inv_grid_xy(int i, int *x, int *y) {
    *x = (i % 8) * 16;
    *y = (BIGPIC ? 15 : 27) + (i / 8) * 16;
}

/* ---- menu chrome: tabs, and a line to page through the kinds of things ---- */
#define N_TABS 4
static const char *k_tab_name[N_TABS] = { "ITEMS", "CRAFT", "MAP", "GAME" };
static void draw_menu_tabs(uint16_t *fb, int sel) {
    static const uint8_t TICON[N_TABS] = { I_CHEST, I_ANVIL, 0xFF /* map */, I_DOOR };
    box(fb, 0, 0, MOTE_FB_W, 16, U_WOOD3);
    int x = 1;
    for (int t = 0; t < N_TABS; t++) {
        int on = t == sel, w = on ? 63 : 21;
        box(fb, x, on ? 0 : 2, w - 1, on ? 16 : 13, on ? U_BACK : U_WOOD2);
        box(fb, x, on ? 0 : 2, w - 1, 1, on ? U_SEL : U_WOOD1);
        if (TICON[t] == 0xFF) {                       /* a little map */
            box(fb, x + 3, 4, 14, 10, rgb(228, 204, 152));
            box(fb, x + 7, 4, 1, 10, rgb(186, 156, 108)); box(fb, x + 12, 4, 1, 10, rgb(186, 156, 108));
            box(fb, x + 4, 10, 6, 2, rgb(104, 164, 84)); box(fb, x + 13, 6, 2, 2, rgb(216, 60, 60));
        } else icon(fb, TICON[t], x + 2, 0);
        if (on) mote->text_font(fb, med(), k_tab_name[t], x + 20, 2, U_TEXT);
        x += w;
    }
}
static void draw_cat_pager_at(uint16_t *fb, const char *name, int active, int cx, int y0) {   /* name between two arrows */
    const MoteFont *f = med();
    uint16_t c = active ? U_SEL : U_DIM;
    if (active) box(fb, cx - 50 < 0 ? 0 : cx - 50, y0 + 1, cx - 50 < 0 ? cx * 2 : 100, 11, U_PANEL);
    mote_ftextc(mote, fb, f, cx, y0, active ? U_TEXT : c, name);
    for (int k = 0; k < 4; k++) {                    /* arrows left and right */
        box(fb, cx - 44 + k, y0 + 6 - k, 1, 1 + k * 2, c);
        box(fb, cx + 43 - k, y0 + 6 - k, 1, 1 + k * 2, c);
    }
}
static void draw_cat_pager(uint16_t *fb, const char *name, int active) { draw_cat_pager_at(fb, name, active, 64, 15); }

/* ---- world map: 1 tile -> 1 pixel ------------------------------------------ */
static uint16_t map_tile_color(int c, int r) {
    if ((unsigned)c >= WCOLS || (unsigned)r >= WROWS) return rgb(24, 22, 34);
    if (!world_explored(c, r))                    /* fog of war */
        return rgb(24, 22, 34);
    uint8_t t = fg_at(c, r), b = bg_at(c, r);
    if (t == T_AIR) {
        int lv = BG_LIQ(b);
        if (lv) return BG_IS_LAVA(b) ? rgb(255, 120, 30) : rgb(48, 96, 210);
        if (r < world_surface_row(c)) {                                    /* open sky */
            static const uint16_t sk[4] = { MOTE_RGB565(112, 176, 236), MOTE_RGB565(176, 208, 240), MOTE_RGB565(168, 200, 216), MOTE_RGB565(132, 96, 156) };
            return sk[world_biome(c) & 3];
        }
        if (BG_WALL(b)) return rgb(52, 40, 32);                            /* housed/walled */
        if (r >= ROW_HELL - 4) return rgb(58, 20, 14);                     /* hell air */
        return rgb(26, 22, 26);                                            /* cave air */
    }
    switch (t) {
    case T_DIRT:
        if (r <= world_surface_row(c) + 1) {                               /* turf */
            static const uint16_t tf[4] = { MOTE_RGB565(88, 180, 68), MOTE_RGB565(170, 214, 214), MOTE_RGB565(168, 178, 72), MOTE_RGB565(160, 92, 196) };
            return tf[world_biome(c) & 3];
        }
        return rgb(132, 88, 56);
    case T_GRASS:     return rgb(70, 160, 60);
    case T_STONE:     return rgb(116, 116, 126);
    case T_WOOD: case T_PLATFORM: case T_DOOR_C: case T_DOOR_O:
    case T_TABLE: case T_CHAIR: case T_WORKBENCH: case T_CHEST:
                      return rgb(168, 122, 68);
    case T_RAIL_WOOD: case T_STAIR_WOOD_U: case T_STAIR_WOOD_D: case T_HALF_WOOD_L: case T_HALF_WOOD_H:
    case T_BED_L: case T_BED_R: case T_BOOKCASE: case T_ARCH ... T_ARCH + 7: case T_FRAME_WOOD:
                      return rgb(168, 122, 68);
    case T_RAIL_STONE: case T_STAIR_STONE_U: case T_STAIR_STONE_D: case T_HALF_STONE_L: case T_HALF_STONE_H:
    case T_ARCH + 16 ... T_ARCH + 23: case T_FRAME_LEAD:
                      return rgb(130, 136, 154);
    case T_HALF_CLAY_L: case T_HALF_CLAY_H: case T_ARCH + 8 ... T_ARCH + 15: return rgb(184, 90, 58);
    case T_SLOPE ... T_SLOPE_END: return rgb(176, 64, 50);
    case T_CURT_RED ... T_CURT_RED + 3: return rgb(168, 48, 52);
    case T_CURT_GREEN ... T_CURT_GREEN + 3: return rgb(52, 124, 76);
    case T_TRUNK:     return rgb(120, 86, 50);
    case T_LEAF: case T_SAPLING: return rgb(46, 126, 50);
    case T_SAND:      return rgb(212, 192, 116);
    case T_SNOW:      return rgb(222, 232, 244);
    case T_EBON:      return rgb(104, 88, 128);
    case T_CLAY:      return rgb(180, 96, 60);
    case T_COPPER:    return rgb(198, 112, 42);
    case T_IRON:      return rgb(190, 190, 200);
    case T_GOLD:      return rgb(240, 200, 50);
    case T_DEMONITE:  return rgb(140, 90, 210);
    case T_ASH:       return rgb(70, 62, 62);
    case T_HELLSTONE: return rgb(200, 70, 40);
    case T_OBSIDIAN:  return rgb(56, 46, 86);
    case T_TORCH: case T_LANTERN: case T_FIREPLACE: return rgb(255, 200, 60);
    case T_FURNACE: case T_ANVIL: case T_CHAIN: return rgb(140, 140, 150);
    case T_ALTAR:     return rgb(170, 70, 130);
    case T_MUSH:      return rgb(94, 220, 255);
    case T_FLOWER:    return rgb(230, 120, 160);
    }
    return rgb(90, 90, 96);
}

/* craft categories — with ~150 recipes the list needs paging by type */
#define CRAFT_MAX_LIST 200
static uint8_t s_craft_cat;    /* 0 ALL, then: */
static const char *k_cat_name[9] = { "ALL", "TOOLS", "WEAPONS", "ARMOR", "FURNITURE", "BLOCKS", "OTHER", "READY", "" };
#define CAT_READY 7                    /* new controls: what can be made now */
#define CAT_HERE  8                    /* ... and what this workstation makes */
static uint8_t s_craft_st, s_ready[(CRAFT_MAX_LIST + 7) / 8];
static int item_cat(uint8_t id) {
    const ItemDef *d = &g_items[id];
    switch (d->kind) {
    case IK_PICK: case IK_AXE: case IK_HAMMER: case IK_GRAPPLE: return 1;
    case IK_WALL: return 5;   /* blocks */
    case IK_SWORD: case IK_BOW: case IK_AMMO: return 2;
    case IK_ARMOR_HEAD: case IK_ARMOR_BODY: case IK_ARMOR_LEGS: return 3;
    case IK_BLOCK:
        switch (d->place) {
        case T_TORCH: case T_WORKBENCH: case T_FURNACE: case T_ANVIL: case T_CHEST:
        case T_DOOR_C: case T_TABLE: case T_CHAIR: case T_LANTERN: case T_FIREPLACE:
        case T_CHAIN: case T_FRAME_WOOD: case T_FRAME_LEAD: case T_CURT_RED: case T_CURT_GREEN: case T_BED_L: case T_BOOKCASE: return 4;
        }
        return 5;
    }
    return 6;   /* bars, potions, materials */
}
static void ready_mark(int fresh) {     /* what can be made joins the list and stays until the page is opened again */
    if (fresh) memset(s_ready, 0, sizeof s_ready);
    for (int i = 0; i < g_nrecipes && i < CRAFT_MAX_LIST; i++) if (craft_can(&g_recipes[i])) s_ready[i >> 3] |= (uint8_t)(1 << (i & 7));
}
static void craft_page(int cat) { s_craft_cat = (uint8_t)cat; s_craft_cur = 0; ready_mark(1); }
void ui_open_craft(int station);
void ui_open_craft(int station) { s_tab = 1; s_craft_st = (uint8_t)station; craft_page(CAT_HERE); }
static void craft_turn(int d) {         /* READY, this workstation if one was opened, ALL, then the kinds */
    static const uint8_t ORD[9] = { CAT_READY, CAT_HERE, 0, 1, 2, 3, 4, 5, 6 };
    int k = 0; while (k < 8 && ORD[k] != s_craft_cat) k++;
    do k = (k + 9 + d) % 9; while (ORD[k] == CAT_HERE && !s_craft_st);
    craft_page(ORD[k]);
}
/* where a material comes from, for the craft page */
static const char *item_from(uint8_t id) {
    static const char *const AT[5] = { "MAKE BY HAND", "WORKBENCH", "FURNACE", "ANVIL", "ALTAR" };
    switch (id) {
    case I_HOOK_CHAIN: return "HOWLER"; case I_BONE_CLOAK: return "HERALD"; case I_RIFT_PICK: return "GRASPER"; case I_SICKLE: return "VIPER";
    case I_WOOD: return "CUT TREES";          case I_GEL: return "FROM SLIMES";
    case I_LENS: return NM_CROW "S";        case I_MUSHROOM: return "IN CAVES";
    case I_STONE: case I_DIRT: case I_CLAY: case I_COPPER_ORE: return "DIG FOR IT";
    case I_IRON_ORE: return "DIG IN CAVES";   case I_GOLD_ORE: return "DIG DEEP";
    case I_DEMONITE_ORE: return "DIG DEEP";   case I_HELLSTONE: case I_OBSIDIAN: case I_ASH: return "UNDERWORLD";
    case I_SAND: return "IN THE DESERT";      case I_SNOW: return "IN THE SNOW";
    case I_STINGER: return "FROM HORNETS";    case I_SOUL: return "FROM WRAITHS";
    case I_CURSED_CHUNK: return "FROM EATERS"; case I_COIN: return "FROM ENEMIES";
    }
    for (int i = 0; i < g_nrecipes; i++) if (g_recipes[i].out == id) return AT[g_recipes[i].station];
    return "DIG FOR IT";
}
static void craft_list(const Recipe **list, int *count) {
    if (s_craft_cat >= CAT_READY) {
        int m = 0, here = s_craft_cat == CAT_HERE;
        for (int pass = 0; pass < 2; pass++)                 /* at a workstation: what can be made first, then the rest */
            for (int i = 0; i < g_nrecipes && i < CRAFT_MAX_LIST; i++) {
                int can = (s_ready[i >> 3] >> (i & 7)) & 1;
                if (can == pass || (!here && pass) || (here && g_recipes[i].station != s_craft_st)) continue;
                list[m++] = &g_recipes[i];
            }
        *count = m; return;
    }
    int n = 0, near = stations_near();
    for (int i = 0; i < g_nrecipes && n < CRAFT_MAX_LIST; i++) {
        if (!((near >> g_recipes[i].station) & 1)) continue;
        if (s_craft_cat && item_cat(g_recipes[i].out) != (int)s_craft_cat) continue;
        list[n++] = &g_recipes[i];
    }
    *count = n;
}

/* the second line about a thing: what it does and which button does it. Up to four short lines that take turns. */
#define ITEM_LINES 4
static int item_lines(uint8_t id, char out[ITEM_LINES][32], uint16_t col[ITEM_LINES]) {
    const ItemDef *d = &g_items[id];
    int n = 0;
#define SAY(c, ...) do { if (n < ITEM_LINES) { snprintf(out[n], 32, __VA_ARGS__); col[n++] = (c); } } while (0)
    uint16_t plain = rgb(200, 200, 214);
    switch (d->kind) {
    case IK_SWORD: case IK_BOW: case IK_AXE: case IK_HAMMER: case IK_PICK: {
        const WeaponFx *w = &g_wfx[id];
        int r = d->speed ? 300 / d->speed : 0, melee = d->kind != IK_BOW;     /* uses a second, in tenths */
        uint16_t ec = w->element ? element_color(w->element) : U_GOOD;
        if (d->kind == IK_PICK) { SAY(plain, "HOLD B: DIG"); SAY(U_GOOD, "DIG POWER %d", d->power); if (id == I_RIFT_PICK) SAY(U_GOOD, "DIGS FROM FAR AWAY"); break; }
        if (d->kind == IK_AXE)    SAY(plain, "HOLD B: CUT A TREE");
        if (d->kind == IK_HAMMER) SAY(plain, "BREAKS BACK WALLS");
        if (w->nshot > 1) SAY(U_GOOD, "%d SHOTS, %d DAMAGE", w->nshot, d->damage);
        else              SAY(U_GOOD, "DAMAGE %d", d->damage);
        if (r % 10) SAY(U_GOOD, "%d.%d TIMES A SECOND", r / 10, r % 10); else SAY(U_GOOD, "%d TIMES A SECOND", r / 10);
        if (w->element == EL_FIRE)                               SAY(ec, "BURNS ENEMIES");
        if (w->element == EL_POISON)                             SAY(ec, "POISONS ENEMIES");
        if (w->element == EL_ICE || w->element == EL_NATURE)     SAY(ec, "SLOWS ENEMIES");
        if (w->element == EL_BLOOD && !melee)                    SAY(ec, "ENEMIES BLEED");
        if ((w->element == EL_BLOOD || w->element == EL_DEMONIC) && melee) SAY(ec, "EACH HIT HEALS YOU");
        if (id == I_SICKLE)                                      SAY(ec, "THROWS FIRE ARCS");
        if (!melee) SAY(plain, "USES UP ARROWS");
        break; }
    case IK_ARMOR_HEAD: case IK_ARMOR_BODY: case IK_ARMOR_LEGS:
        SAY(U_GOOD, "DEFENSE %d", d->power); if (id == I_BONE_CLOAK) { SAY(U_GOOD, "HOLD A IN THE AIR:"); SAY(U_GOOD, "GLIDE"); } SAY(plain, "A: TAKE IT, THEN PUT"); SAY(plain, "IT IN A SLOT BELOW"); break;
    case IK_AMMO: SAY(U_GOOD, "DAMAGE +%d", d->damage); SAY(plain, "FOR BOWS AND GUNS"); SAY(plain, "AND FOR STAFFS"); break;
    case IK_CONSUME:
        if (id == I_POTION_HEAL)          SAY(U_GOOD, "B: HEAL %d", d->power);
        else if (id == I_LIFE_CRYSTAL)    SAY(U_GOOD, "B: ONE MORE HEART");
        else if (id == I_HOME_BELL)       SAY(U_GOOD, "B: BACK TO THE START");
        else if (id == I_CAVE_CHART)      { SAY(U_GOOD, "B: MAP WHAT IS NEAR"); SAY(plain, "CAVES AND ORE, TOO"); }
        else if (id == I_RUN_TEA)         { SAY(U_GOOD, "B: RUN FASTER"); SAY(plain, "FOR ONE MINUTE"); }
        else if (id == I_SUSPICIOUS_EYE)  { SAY(U_GOOD, "B: CALL THE HOWLER"); SAY(plain, "AT NIGHT, OUTDOORS"); }
        else if (id == I_BONE_HORN)       { SAY(U_GOOD, "B: CALL THE HERALD"); SAY(plain, "AT NIGHT, OUTDOORS"); SAY(plain, "IT FLIES OFF BY DAY"); }
        else if (id == I_CRACKED_IDOL)    { SAY(U_GOOD, "B: CALL THE GRASPER"); SAY(plain, "DEEP IN A CAVE, DAY"); SAY(plain, "OR NIGHT. NOT ABOVE"); }
        else if (id == I_BONE_CROWN)      { SAY(U_GOOD, "B: CALL THE VIPER"); SAY(plain, "IN THE UNDERWORLD,"); SAY(plain, "DAY OR NIGHT"); }
        break;
    case IK_GRAPPLE: SAY(plain, "B: SHOOT THE HOOK"); SAY(plain, "UP / DOWN: CLIMB"); SAY(plain, "A: LET GO"); break;
    case IK_WALL: SAY(plain, "B: PUT IT BEHIND YOU"); break;
    case IK_BLOCK:
        SAY(plain, id == I_ACORN ? "B: PLANT IT" : "B: PLACE IT");
        switch (id) {
        case I_ACORN:     SAY(plain, "GROWS INTO A TREE"); break;
        case I_WORKBENCH: case I_FURNACE: case I_ANVIL: SAY(plain, "CRAFT MORE NEAR IT"); break;
        case I_CHEST:     SAY(plain, "B AGAIN: OPEN IT"); SAY(plain, "KEEPS 8 KINDS"); SAY(plain, "BRINGS A TRADER"); break;
        case I_DOOR:      SAY(plain, "B AGAIN: OPEN, CLOSE"); break;
        case I_PLATFORM:  SAY(plain, "DOWN + A: DROP DOWN"); break;
        case I_HELLSTONE: case I_OBSIDIAN: SAY(plain, "FOR CRAFTING, TOO"); break;
        }
        break;
    case IK_MATERIAL:
        switch (id) {
        case I_COPPER_ORE: case I_IRON_ORE: case I_GOLD_ORE: case I_DEMONITE_ORE: SAY(plain, "MELT IT AT A FURNACE"); break;
        case I_COIN: SAY(plain, "SPEND IT AT " NM_TRADER "'S"); SAY(plain, "HALF FALL DOWN"); SAY(plain, "WHEN YOU DIE"); break;
        default:     SAY(plain, "FOR CRAFTING"); break;
        }
        break;
    }
#undef SAY
    return n;
}

static int bag_room(uint8_t it) {        /* how many more of it the bag can hold */
    int n = 0, st = g_items[it].stack;
    for (int i = 0; i < INV_SLOTS; i++) n += !g_pl.inv[i].item ? st : g_pl.inv[i].item == it ? st - g_pl.inv[i].count : 0;
    return n;
}
/* the bag without the bar: stacks joined, then by kind and number */
static void bag_sort(void) {
    Slot *s = g_pl.inv;
    for (int i = HOTBAR; i < INV_SLOTS; i++) for (int j = i + 1; s[i].item && j < INV_SLOTS; j++)
        if (s[j].item == s[i].item && s[i].count < g_items[s[i].item].stack) {
            int k = g_items[s[i].item].stack - s[i].count; if (k > s[j].count) k = s[j].count;
            s[i].count = (uint8_t)(s[i].count + k); s[j].count = (uint8_t)(s[j].count - k); if (!s[j].count) s[j].item = 0;
        }
    #define KEY(q) ((q).item ? item_cat((q).item) * 100000 + (q).item * 256 - (q).count : 1 << 30)
    for (int i = HOTBAR + 1; i < INV_SLOTS; i++) { Slot t = s[i]; int j = i; while (j > HOTBAR && KEY(s[j - 1]) > KEY(t)) { s[j] = s[j - 1]; j--; } s[j] = t; }
    #undef KEY
}

void ui_inventory(uint16_t *fb) {
    const MoteInput *in = mote->input();
    const MoteFont *f = med();
    int no_input = g_ui_fresh;
    if (g_ui_fresh && g_ctl_old && s_craft_cat >= CAT_READY) s_craft_cat = 0;
    if (g_ui_fresh && !g_ctl_old && s_craft_cat != CAT_HERE) { s_craft_st = 0; if (s_tab == 1) craft_page(CAT_READY); }
    box(fb, 0, 0, MOTE_FB_W, MOTE_FB_H, U_BACK);
    /* icon tabs — opened with MENU; LB/RB switch tab; MENU closes back to play */
    draw_menu_tabs(fb, s_tab);
    if (!no_input) {
        if (mote_just_pressed(in, MOTE_BTN_LB)) { s_tab = (uint8_t)((s_tab + N_TABS - 1) % N_TABS); audio_sfx(SFX_TICK, 0.5f); }
        if (mote_just_pressed(in, MOTE_BTN_RB)) { s_tab = (uint8_t)((s_tab + 1) % N_TABS); audio_sfx(SFX_TICK, 0.5f); }
        if (!g_ctl_old && s_tab == 1 && (mote_just_pressed(in, MOTE_BTN_LB) || mote_just_pressed(in, MOTE_BTN_RB))) craft_page(CAT_READY);
        if (mote_just_pressed(in, MOTE_BTN_MENU)) {
            if (s_held.item) { inv_add(s_held.item, s_held.count); s_held = (Slot){ 0, 0 }; }
            g_state = GS_PLAY;
            return;
        }
    }

    if (s_tab == 0) {
        /* 8x4 grid + 3 armor slots */
        /* category pager (UP from the top row reaches it; LEFT/RIGHT cycles) */
        if (BIGPIC) draw_cat_pager_at(fb, k_cat_name[s_inv_cat], s_inv_on_pager, 46, 78); else draw_cat_pager(fb, k_cat_name[s_inv_cat], s_inv_on_pager);
        for (int i = 0; i < INV_SLOTS; i++) {
            int x, y; inv_grid_xy(i, &x, &y);
            uint8_t it = g_pl.inv[i].item;
            int match = !s_inv_cat || (it && item_cat(it) == (int)s_inv_cat);
            if (match) slot_draw(fb, &g_pl.inv[i], x, y, s_cur == i && !s_inv_on_pager);
            else { box(fb, x, y, 16, 16, U_SLOTLO); box(fb, x, y, 15, 15, rgb(38, 36, 52)); }   /* not of this kind */
        }
        /* what you wear, and a place to throw things away */
        const int arow_y = BIGPIC ? 92 : 93;
        static const uint8_t want[3] = { I_HELM_IRON, I_MAIL_IRON, I_LEGS_IRON };
        for (int a = 0; a < 4; a++) {
            int x = a * 16 + (a == 3 ? 4 : 0);
            Slot as = { a < 3 ? g_pl.armor[a] : 0, a < 3 && g_pl.armor[a] ? 1 : 0 };
            slot_draw(fb, &as, x, arow_y, s_cur == INV_SLOTS + a && !s_inv_on_pager);
            if (a < 3 && !as.item) ghost(fb, want[a], x, arow_y);
            if (a == 3)                                       /* an arrow down to the ground */
                for (int k = 0; k < 4; k++) { box(fb, x + 7, arow_y + 2 + k, 2, 2, U_BAD); box(fb, x + 4 + k, arow_y + 6 + k, 8 - k * 2, 1, U_BAD); }
            if (a == 3) box(fb, x + 3, arow_y + 12, 10, 1, U_BAD);
        }
        {   /* defence, all told */
            int def = 0;
            for (int a = 0; a < 3; a++) if (g_pl.armor[a]) def += g_items[g_pl.armor[a]].power;
            char b[16]; snprintf(b, 16, "%d", def);
            if (BIGPIC) {                                     /* a small shield and the number */
                box(fb, 71, 95, 7, 5, U_DIM); box(fb, 72, 100, 5, 2, U_DIM); box(fb, 73, 102, 3, 1, U_DIM); box(fb, 74, 103, 1, 1, U_DIM);
                mote->text_font(fb, f, b, 80, 94, U_TEXT);
            } else {
            mote->text_font(fb, f, "ARMOR", 74, 95, U_DIM);
            mote->text_font(fb, f, b, 126 - mote_fontw(f, b), 95, U_TEXT); }
        }
        int cx, cy;
        if (s_cur < INV_SLOTS) inv_grid_xy(s_cur, &cx, &cy);
        else { int a = s_cur - INV_SLOTS; cx = a * 16 + (a == 3 ? 4 : 0); cy = arow_y; }
        if (!s_inv_on_pager) sel_box(fb, cx, cy);
        /* what the cursor is on: name, then what it does */
        uint8_t hov = s_cur < INV_SLOTS ? g_pl.inv[s_cur].item
                    : s_cur < INV_SLOTS + 3 ? g_pl.armor[s_cur - INV_SLOTS] : 0;
        if (s_held.item) hov = s_held.item;
        if (BIGPIC) big_pic(fb, hov, 96, 78); else box(fb, 0, 110, MOTE_FB_W, 1, U_WOOD2);
        if (s_inv_on_pager && !g_ctl_old) { mote_ftextc(mote, fb, f, 64, 109, U_SEL, "A: SORT YOUR BAG"); mote_ftextc(mote, fb, f, 64, 118, U_DIM, "LEFT / RIGHT: CHOOSE"); }
        else if (s_inv_on_pager) mote_ftextc(mote, fb, f, 64, 113, U_DIM, "LEFT / RIGHT: CHOOSE");
        else if (s_cur == INV_SLOTS + 3) {
            text_fit(fb, 2, s_held.item ? 113 : 109, 124, U_BAD, s_held.item ? "A: THROW IT AWAY" : "PICK SOMETHING UP,");
            if (!s_held.item) text_fit(fb, 2, 118, 124, U_BAD, "THEN A HERE TO DROP");
        } else if (hov) {
            static uint8_t was; static float since;           /* the lines take turns, from the first one */
            if (was != hov || no_input) { was = hov; since = s_ui_t; }
            char st[ITEM_LINES][32]; uint16_t c2[ITEM_LINES];
            int n = item_lines(hov, st, c2), k = n ? (int)((s_ui_t - since) / 1.8f) % n : 0;
            text_fit(fb, 1, n ? 109 : 113, 127, U_TEXT, item_label(hov));
            if (n) text_fit(fb, 2, 118, 116, c2[k], st[k]);
            if (n > 1) for (int i = 0; i < n; i++) box(fb, 124, 126 - (n - 1 - i) * 4, 2, 2, i == k ? U_SEL : rgb(96, 90, 120));
        } else if (s_cur >= INV_SLOTS) {
            static const char *alab[3] = { "HELMET GOES HERE", "ARMOR GOES HERE", "LEGGINGS GO HERE" };
            text_fit(fb, 2, 113, 124, U_DIM, alab[s_cur - INV_SLOTS]);
        }
        if (s_held.item) {                                   /* the thing you carry rides on the cursor */
            int hx = cx + 6 > 112 ? 112 : cx + 6, hy = cy + 6;
            icon(fb, s_held.item, hx, hy);
            if (s_held.count > 1) count_draw(fb, s_held.count, hx, hy);
        }

        /* navigation */
        if (no_input) return;
        if (s_inv_on_pager) {
            if (mote_just_pressed(in, MOTE_BTN_LEFT))  { s_inv_cat = (uint8_t)((s_inv_cat + 6) % 7); audio_sfx(SFX_TICK, 0.5f); }
            if (mote_just_pressed(in, MOTE_BTN_RIGHT)) { s_inv_cat = (uint8_t)((s_inv_cat + 1) % 7); audio_sfx(SFX_TICK, 0.5f); }
            if (!g_ctl_old && mote_just_pressed(in, MOTE_BTN_A)) { bag_sort(); audio_sfx(SFX_CRAFT, 0.5f); return; }
            if (mote_just_pressed(in, MOTE_BTN_UP) || mote_just_pressed(in, MOTE_BTN_A)) { s_inv_on_pager = 0; if (s_cur >= INV_SLOTS) s_cur = INV_SLOTS - 8 + (s_cur - INV_SLOTS) * 2; }
            else if (mote_just_pressed(in, MOTE_BTN_DOWN)) { s_inv_on_pager = 0; if (s_cur < INV_SLOTS) { int a = s_cur % 8 / 2; s_cur = (uint8_t)(INV_SLOTS + a); } }
            if (mote_just_pressed(in, MOTE_BTN_B)) g_state = GS_PLAY;
            return;
        }
        int col = s_cur < INV_SLOTS ? s_cur % 8 : (s_cur - INV_SLOTS) * 2 + 1;
        int row = s_cur < INV_SLOTS ? s_cur / 8 : 4;
        if (mote_just_pressed(in, MOTE_BTN_LEFT))  col--;
        if (mote_just_pressed(in, MOTE_BTN_RIGHT)) col++;
        if (mote_just_pressed(in, MOTE_BTN_UP))    row--;
        if (mote_just_pressed(in, MOTE_BTN_DOWN))  row++;
        if ((s_cur < INV_SLOTS && row == 4) || (s_cur >= INV_SLOTS && row == 3)) { s_inv_on_pager = 1; audio_sfx(SFX_TICK, 0.5f); return; }   /* the line of kinds lies between */
        if (row < 0) row = 4;
        if (row > 4) row = 0;
        if (row == 4) { int a = col / 2; if (a < 0) a = 3; if (a > 3) a = 0; s_cur = INV_SLOTS + a; }   /* helm/mail/legs/drop */
        else { if (col < 0) col = 7; if (col > 7) col = 0; s_cur = row * 8 + col; }

        if (mote_just_pressed(in, MOTE_BTN_A)) {
            audio_sfx(SFX_TICK, 0.6f);
            if (s_cur < INV_SLOTS) {
                Slot *sl = &g_pl.inv[s_cur];
                if (!s_held.item) { s_held = *sl; *sl = (Slot){ 0, 0 }; }
                else if (sl->item == s_held.item && sl->count < g_items[sl->item].stack) {
                    int put = g_items[sl->item].stack - sl->count;
                    if (put > s_held.count) put = s_held.count;
                    sl->count += put; s_held.count -= put;
                    if (!s_held.count) s_held.item = 0;
                } else { Slot t = *sl; *sl = s_held; s_held = t; }
            } else if (s_cur == INV_SLOTS + 3) {
                /* drop slot: throw the held stack to the ground at your feet */
                if (s_held.item) {
                    drops_add(s_held.item, s_held.count, g_pl.x + g_pl.facing * 8.0f, g_pl.y - 12.0f);
                    s_held = (Slot){ 0, 0 };
                    audio_sfx(SFX_PLACE, 0.7f);
                }
            } else {
                int a = s_cur - INV_SLOTS;
                int want = a == 0 ? IK_ARMOR_HEAD : a == 1 ? IK_ARMOR_BODY : IK_ARMOR_LEGS;
                if (!s_held.item && g_pl.armor[a]) { s_held = (Slot){ g_pl.armor[a], 1 }; g_pl.armor[a] = 0; player_build_palette(); }
                else if (s_held.item && g_items[s_held.item].kind == want) {
                    uint8_t old = g_pl.armor[a];
                    g_pl.armor[a] = s_held.item;
                    s_held = old ? (Slot){ old, 1 } : (Slot){ 0, 0 };
                    player_build_palette();
                    audio_sfx(SFX_CRAFT, 0.8f);
                }
            }
        }
        /* B drops the held stack back */
        if (mote_just_pressed(in, MOTE_BTN_B) && s_held.item) {
            inv_add(s_held.item, s_held.count); s_held = (Slot){ 0, 0 };
        } else if (mote_just_pressed(in, MOTE_BTN_B)) {
            g_state = GS_PLAY;
        }
    } else if (s_tab == 1) {
        /* craft tab: category pager on top, then the filtered list */
        const Recipe *list[CRAFT_MAX_LIST]; int n;
        craft_list(list, &n);
        static const char *STQ[5] = { "BY HAND", "WORKBENCH", "FURNACE", "ANVIL", "ALTAR" };
        draw_cat_pager(fb, s_craft_cat == CAT_HERE ? STQ[s_craft_st] : k_cat_name[s_craft_cat], 0);
        if (!n && s_craft_cat == CAT_READY) {
            mote_ftextc(mote, fb, f, 64, 40, U_TEXT, "NOTHING YOU CAN MAKE"); mote_ftextc(mote, fb, f, 64, 51, U_TEXT, "RIGHT NOW");
            mote_ftextc(mote, fb, f, 64, 72, U_DIM, "LEFT / RIGHT: SEE"); mote_ftextc(mote, fb, f, 64, 83, U_DIM, "WHAT IT TAKES");
        } else if (!n) {
            mote_ftextc(mote, fb, f, 64, 40, U_TEXT, "NOTHING TO MAKE HERE");
            mote_ftextc(mote, fb, f, 64, 58, U_DIM, "STAND CLOSE TO A"); mote_ftextc(mote, fb, f, 64, 69, U_DIM, "WORKBENCH, FURNACE"); mote_ftextc(mote, fb, f, 64, 80, U_DIM, "OR ANVIL FOR MORE");
        }
        if (s_craft_cur >= n) s_craft_cur = n ? n - 1 : 0;
        int first = s_craft_cur > 1 ? s_craft_cur - 1 : 0;
        if (first > n - 3) first = n > 3 ? n - 3 : 0;
        for (int k = 0; k < 3 && first + k < n; k++) {
            const Recipe *rc = list[first + k];
            int y = 28 + k * 17, on = first + k == s_craft_cur, can = craft_can(rc), cmax = craft_max(rc);
            box(fb, 0, y, BIGPIC ? 91 : MOTE_FB_W, 16, on ? U_PANEL : U_BACK);
            slot_frame(fb, 0, y, on); icon(fb, rc->out, 0, y);
            if (on) sel_box(fb, 0, y);
            if (rc->out_n > 1) count_draw(fb, rc->out_n, 0, y);
            char cb[10]; cb[0] = 0;
            if (cmax > 0) snprintf(cb, 10, "x%d", cmax);
            int cw = cb[0] ? mote_fontw(f, cb) : 0;
            if (BIGPIC) cw = 0;                    /* how many can be made stands at the bottom */
            text_row(fb, 18, y, BIGPIC ? 76 : 126 - 19 - cw - 3, can ? U_TEXT : U_DIM, item_label(rc->out));
            if (cw) mote->text_font(fb, f, cb, 127 - cw, y + 2, U_GOOD);
        }
        if (n) {                                   /* what it takes: have / need */
            const Recipe *rc = list[s_craft_cur];
            static const char *STN[5] = { "BY HAND", "WORKBENCH", "FURNACE", "ANVIL", "ALTAR" };
            box(fb, 0, 80, MOTE_FB_W, 1, U_WOOD2);
            if (BIGPIC) big_pic(fb, rc->out, 96, 37);   /* large, beside the list */
            int y = 81;
            for (int i = 0; i < 3 && rc->in[i].item; i++, y += 11) {
                int have = mat_count(rc->in[i].item), need = rc->in[i].n;
                char b[16]; snprintf(b, 16, "%d/%d", have > 999 ? 999 : have, need);
                uint16_t c = have >= need ? U_GOOD : U_BAD;
                int w = mote_fontw(f, b);
                mote->text_font(fb, f, b, 40 - w, y, c);
                if (!g_ctl_old && have < need && fmodf(s_ui_t, 3.2f) > 1.6f) text_fit(fb, 44, y, 84, U_SEL, item_from(rc->in[i].item));
                else text_fit(fb, 44, y, 84, have >= need ? U_TEXT : U_DIM, item_label(rc->in[i].item));
            }
            if (y < 114) {                             /* what it does, the lines taking turns as on the bag page */
                static uint8_t was; static float since;
                if (was != rc->out || no_input) { was = rc->out; since = s_ui_t; }
                char st[ITEM_LINES][32]; uint16_t c2[ITEM_LINES];
                int m = item_lines(rc->out, st, c2), k = m ? (int)((s_ui_t - since) / 1.8f) % m : 0;
                if (m) text_fit(fb, 3, 103, 116, c2[k], st[k]);
                if (m > 1) for (int i = 0; i < m; i++) box(fb, 124, 111 - (m - 1 - i) * 4, 2, 2, i == k ? U_SEL : rgb(96, 90, 120));
            }
            box(fb, 0, 115, MOTE_FB_W, 13, U_PANEL);
            const char *at = STN[rc->station <= 4 ? rc->station : 0];
            if (BIGPIC && craft_can(rc)) {         /* the station gives way to the number */
                char q[16]; snprintf(q, 16, "A: MAKE x%d", craft_max(rc));
                if (3 + mote_fontw(f, q) + 6 > 125 - mote_fontw(f, at)) at = "BENCH";
            }
            mote->text_font(fb, f, at, 125 - mote_fontw(f, at), 115, U_DIM);
            if (craft_can(rc)) { char mk[16]; if (BIGPIC && craft_max(rc) > 1) snprintf(mk, 16, "A: MAKE x%d", craft_max(rc)); else strcpy(mk, "A: MAKE");
                mote->text_font(fb, f, mk, 3, 115, U_SEL); }
        }
        if (no_input) return;
        if (!g_ctl_old) {
            if (mote_just_pressed(in, MOTE_BTN_LEFT))  { craft_turn(-1); audio_sfx(SFX_TICK, 0.5f); return; }
            if (mote_just_pressed(in, MOTE_BTN_RIGHT)) { craft_turn(1); audio_sfx(SFX_TICK, 0.5f); return; }
        } else {
        if (mote_just_pressed(in, MOTE_BTN_LEFT))  { s_craft_cat = (uint8_t)((s_craft_cat + 6) % 7); s_craft_cur = 0; audio_sfx(SFX_TICK, 0.5f); }
        if (mote_just_pressed(in, MOTE_BTN_RIGHT)) { s_craft_cat = (uint8_t)((s_craft_cat + 1) % 7); s_craft_cur = 0; audio_sfx(SFX_TICK, 0.5f); }
        }
        {   /* hold UP or DOWN to run through the list */
            static float next;
            int up = mote_just_pressed(in, MOTE_BTN_UP), dn = mote_just_pressed(in, MOTE_BTN_DOWN);
            if (up || dn) next = s_ui_t + 0.40f;
            else if ((mote_pressed(in, MOTE_BTN_UP) || mote_pressed(in, MOTE_BTN_DOWN)) && s_ui_t >= next) {
                next = s_ui_t + 0.09f;
                up = mote_pressed(in, MOTE_BTN_UP); dn = !up;
            }
            if (up && s_craft_cur > 0) s_craft_cur--;
            if (dn && s_craft_cur < n - 1) s_craft_cur++;
        }
        static float a_next; static const Recipe *a_rc;         /* A held: the same thing again and again, but never a second tool */
        int a = mote_just_pressed(in, MOTE_BTN_A);
        if (a && n) { a_next = s_ui_t + 0.45f; a_rc = list[s_craft_cur]; }
        else if (!g_ctl_old && n && mote_pressed(in, MOTE_BTN_A) && s_ui_t >= a_next && a_rc == list[s_craft_cur] && g_items[a_rc->out].stack > 1 && craft_can(a_rc) && bag_room(a_rc->out) >= a_rc->out_n) { a = 1; a_next = s_ui_t + 0.12f; }
        if (a && n) {
            const Recipe *rc = list[s_craft_cur];
            if (craft_can(rc)) {
                craft_do(rc); ui_toast(g_items[rc->out].name);
                if (s_craft_cat >= CAT_READY) {                 /* newly possible things join; the cursor stays on its thing */
                    ready_mark(0); craft_list(list, &n);
                    for (int i = 0; i < n; i++) if (list[i] == rc) s_craft_cur = i;
                }
            }
            else audio_sfx(SFX_TICK, 0.4f);
        }
        if (mote_just_pressed(in, MOTE_BTN_B)) g_state = GS_PLAY;
    } else if (s_tab == 2) {
        /* MAP tab — the whole world at 1px per tile, scrollable with the d-pad.
         * A recenters on the player; the player blinks as a white/red marker. */
        static int16_t mx = -1, my;
        const int view_h = MOTE_FB_H - 16;               /* below the tab bar */
        if (mx < 0 || mote_just_pressed(in, MOTE_BTN_A)) {
            mx = (int16_t)(px_c(g_pl.x) - MOTE_FB_W / 2);
            my = (int16_t)((int)g_pl.y / TILE - view_h / 2);
        }
        if (!no_input) {
            int sp = 3;                                   /* scroll px (tiles) per frame */
            if (mote_pressed(in, MOTE_BTN_LEFT))  mx = (int16_t)(mx - sp);
            if (mote_pressed(in, MOTE_BTN_RIGHT)) mx = (int16_t)(mx + sp);
            if (mote_pressed(in, MOTE_BTN_UP))    my = (int16_t)(my - sp);
            if (mote_pressed(in, MOTE_BTN_DOWN))  my = (int16_t)(my + sp);
        }
        if (mx > WCOLS - MOTE_FB_W) mx = WCOLS - MOTE_FB_W;
        if (my > WROWS - view_h) my = WROWS - view_h;
        if (mx < 0) mx = 0;
        if (my < 0) my = 0;
        for (int y = 0; y < view_h; y++) {
            uint16_t *row = fb + (y + 16) * MOTE_FB_W;
            int r = my + y;
            for (int x = 0; x < MOTE_FB_W; x++)
                row[x] = map_tile_color(mx + x, r);
        }
        /* you: a white marker with a red heart, pointing at the spot */
        int pxs = px_c(g_pl.x) - mx, pys = (int)g_pl.y / TILE - my + 16;
        if (pys > 22) {
            for (int k = 0; k < 4; k++) box(fb, pxs - k, pys - 2 - k, 1 + k * 2, 1, rgb(255, 255, 255));
            box(fb, pxs - 3, pys - 8, 7, 3, rgb(255, 255, 255)); box(fb, pxs - 2, pys - 9, 5, 1, rgb(255, 255, 255));
            box(fb, pxs - 1, pys - 7, 3, 3, rgb(224, 52, 60));
        } else box(fb, pxs - 1, pys - 1, 3, 3, rgb(224, 52, 60));
        {
            int w = mote_fontw(f, "A: FIND ME") + 6;
            box(fb, MOTE_FB_W - w, MOTE_FB_H - 13, w, 13, U_BACK);
            mote->text_font(fb, f, "A: FIND ME", MOTE_FB_W - w + 3, MOTE_FB_H - 13, U_TEXT);
        }
        if (!no_input && mote_just_pressed(in, MOTE_BTN_B)) g_state = GS_PLAY;
    } else {
        /* GAME tab — resume / autosave option / save / save + quit */
        static const char *GR[6] = { "KEEP PLAYING", "AUTOSAVE", "SOUND", "CONTROLS", "SAVE WORLD", "SAVE AND QUIT" };
        static const char *AS[4] = { "OFF", "1 MIN", "2 MIN", "5 MIN" };
        for (int r = 0; r < 6; r++) {
            int y = 17 + r * 14, on = r == s_game_cur;
            box(fb, 4, y, MOTE_FB_W - 8, 13, on ? U_SELBG : U_PANEL);
            if (on) mote->draw_rect(fb, 4, y, MOTE_FB_W - 8, 13, U_SEL, 0, 0, MOTE_FB_H);
            mote->text_font(fb, f, GR[r], 10, y + 1, on ? U_TEXT : U_DIM);
            if (r >= 1 && r <= 3) {
                const char *v = r == 1 ? AS[g_autosave_opt & 3] : (r == 2 ? g_old_sounds : g_ctl_old) ? "OLD" : "NEW";
                int w = mote_fontw(f, v);
                mote_ftextc(mote, fb, f, 97, y + 1, on ? U_SEL : U_DIM, v);
                if (on) for (int k = 0; k < 3; k++) {
                    box(fb, 97 - w / 2 - 6 + k, y + 6 - k, 1, 1 + k * 2, U_SEL);
                    box(fb, 97 + w / 2 + 6 - k, y + 6 - k, 1, 1 + k * 2, U_SEL);
                }
            }
        }
        if (!g_ctl_old) {                          /* the next step, always */
            char l1[48], l2[48]; two_lines(steps_now(), l1, l2, 124);
            box(fb, 0, 102, MOTE_FB_W, 26, U_PANEL); box(fb, 0, 102, MOTE_FB_W, 1, U_WOOD2);
            mote_ftextc(mote, fb, f, 64, l2[0] ? 104 : 109, U_SEL, l1); if (l2[0]) mote_ftextc(mote, fb, f, 64, 115, U_SEL, l2);
        }
        if (no_input) return;
        if (mote_just_pressed(in, MOTE_BTN_UP))   { s_game_cur = (s_game_cur + 5) % 6; audio_sfx(SFX_TICK, 0.4f); }
        if (mote_just_pressed(in, MOTE_BTN_DOWN)) { s_game_cur = (s_game_cur + 1) % 6; audio_sfx(SFX_TICK, 0.4f); }
        if (s_game_cur >= 1 && s_game_cur <= 3) {
            int d = 0;
            if (mote_just_pressed(in, MOTE_BTN_LEFT))  d = -1;
            if (mote_just_pressed(in, MOTE_BTN_RIGHT) || mote_just_pressed(in, MOTE_BTN_A)) d = 1;
            if (d && s_game_cur == 1) {            /* rides the world save */
                g_autosave_opt = (uint8_t)((g_autosave_opt + 4 + d) & 3);
                audio_sfx(SFX_TICK, 0.5f);
            } else if (d && s_game_cur == 3) {
                g_ctl_old ^= 1; ctl_drop(); g_build_on = 0;
                mote->kv_save("controls", &g_ctl_old, 1);
                audio_sfx(SFX_TICK, 0.7f);
            } else if (d) {                        /* kept for the whole game */
                g_old_sounds ^= 1;
                mote->kv_save("sounds", &g_old_sounds, 1);
                audio_sfx(SFX_DIG_STONE, 0.8f);
            }
        }
        if (mote_just_pressed(in, MOTE_BTN_B)) g_state = GS_PLAY;
        if (mote_just_pressed(in, MOTE_BTN_A) && !(s_game_cur >= 1 && s_game_cur <= 3)) {
            if (s_game_cur == 0) g_state = GS_PLAY;
            else if (s_game_cur == 4) {
                if (net_guest()) { save_player_coop(); ui_toast("YOUR EXPLORER IS SAVED"); }
                else game_save_start(0);                 /* incremental: no hitch, no link silence */
                g_state = GS_PLAY;
            } else {
                if (net_guest()) { save_player_coop(); net_stop(1); mote->exit_to_launcher(); }
                else game_save_start(1);          /* quits when the last step lands */
                g_state = GS_PLAY;
            }
        }
    }
}

/* ------------------------------------------------------------------ chest --- */
static int chest_put(Slot *sl) {         /* into the chest: stack, then empty slot; how many went in */
    int n = sl->count, was = n;
    for (int i = 0; i < CHEST_SLOTS && n; i++) {
        Slot *cs = &g_open_chest->s[i];
        if (cs->item == sl->item && cs->count < 99) {
            int put = 99 - cs->count; if (put > n) put = n;
            cs->count += put; n -= put;
        }
    }
    for (int i = 0; i < CHEST_SLOTS && n; i++) {
        Slot *cs = &g_open_chest->s[i];
        if (!cs->item) { cs->item = sl->item; cs->count = (uint8_t)(n > 99 ? 99 : n); n -= cs->count; }
    }
    sl->count = (uint8_t)n;
    if (!n) sl->item = 0;
    return was - n;
}
void ui_chest(uint16_t *fb) {
    const MoteInput *in = mote->input();
    const MoteFont *f = mote->ui_font(MOTE_FONT_MED);
    if (!g_open_chest || g_open_chest->c < 0) {   /* c<0: the friend mined it under us */
        g_open_chest = 0;
        g_state = GS_PLAY;
        return;
    }
    int no_input = g_ui_fresh;
    box(fb, 0, 0, MOTE_FB_W, MOTE_FB_H, U_BACK);
    box(fb, 0, 0, MOTE_FB_W, 34, U_WOOD3); box(fb, 0, 1, MOTE_FB_W, 32, U_WOOD2); box(fb, 0, 1, MOTE_FB_W, 1, U_WOOD1);
    icon(fb, I_CHEST, 2, 0);
    {   /* the head says what LB does; dim while the bag holds nothing that lies in here */
        const char *h = g_ctl_old ? "CHEST" : "LB: ADD TO PILES"; int any = g_ctl_old;
        for (int i = HOTBAR; i < INV_SLOTS && !any; i++) for (int k = 0; k < CHEST_SLOTS; k++) any |= g_pl.inv[i].item && g_open_chest->s[k].item == g_pl.inv[i].item;
        mote->text_font(fb, f, h, 21, 3, rgb(56, 34, 30)); mote->text_font(fb, f, h, 20, 2, g_ctl_old ? U_TEXT : any ? U_SEL : rgb(206, 176, 136));
    }
    for (int i = 0; i < CHEST_SLOTS; i++) slot_draw(fb, &g_open_chest->s[i], i * 16, 16, s_chest_cur == i);
    for (int i = 0; i < INV_SLOTS; i++) slot_draw(fb, &g_pl.inv[i], (i % 8) * 16, 38 + (i / 8) * 16, s_chest_cur == CHEST_SLOTS + i);
    {
        int in_chest = s_chest_cur < CHEST_SLOTS, i = s_chest_cur - CHEST_SLOTS;
        const Slot *sl = in_chest ? &g_open_chest->s[s_chest_cur] : &g_pl.inv[i];
        if (in_chest) sel_box(fb, s_chest_cur * 16, 16); else sel_box(fb, (i % 8) * 16, 38 + (i / 8) * 16);
        if (sl->item) text_fit(fb, 1, 103, 127, U_TEXT, item_label(sl->item));
        box(fb, 0, 115, MOTE_FB_W, 13, U_PANEL);
        mote->text_font(fb, f, sl->item ? (in_chest ? "A: TAKE" : "A: PUT IN") : "", 3, 115, U_SEL);
        mote->text_font(fb, f, "B: CLOSE", 125 - mote_fontw(f, "B: CLOSE"), 115, U_DIM);
    }
    (void)in;

    if (no_input) return;
    int cur = s_chest_cur;
    int col = cur < CHEST_SLOTS ? cur : (cur - CHEST_SLOTS) % 8;
    int row = cur < CHEST_SLOTS ? 0 : 1 + (cur - CHEST_SLOTS) / 8;
    if (mote_just_pressed(in, MOTE_BTN_LEFT))  col = (col + 7) % 8;
    if (mote_just_pressed(in, MOTE_BTN_RIGHT)) col = (col + 1) % 8;
    if (mote_just_pressed(in, MOTE_BTN_UP))    row = (row + 4) % 5;
    if (mote_just_pressed(in, MOTE_BTN_DOWN))  row = (row + 1) % 5;
    s_chest_cur = row == 0 ? col : CHEST_SLOTS + (row - 1) * 8 + col;

    int away = !g_ctl_old && mote_just_pressed(in, MOTE_BTN_LB);
    if (away || mote_just_pressed(in, MOTE_BTN_A)) {
        Slot before[CHEST_SLOTS];
        memcpy(before, g_open_chest->s, sizeof before);   /* co-op: diff -> 'C' events */
        if (away) {                                       /* everything from the bag (not the bar) that lies in here already */
            int moved = 0;
            for (int i = HOTBAR; i < INV_SLOTS; i++) {
                Slot *sl = &g_pl.inv[i]; int in_it = 0;
                for (int k = 0; k < CHEST_SLOTS; k++) in_it |= sl->item && before[k].item == sl->item;
                if (in_it) moved += chest_put(sl);
            }
            audio_sfx(moved ? SFX_PLACE : SFX_TICK, 0.7f);
        } else
        if (s_chest_cur < CHEST_SLOTS) {
            Slot *sl = &g_open_chest->s[s_chest_cur];
            if (sl->item) {
                int left = inv_add(sl->item, sl->count);
                sl->count = (uint8_t)left;
                if (!left) sl->item = 0;
                audio_sfx(SFX_TICK, 0.6f);
            }
        } else {
            Slot *sl = &g_pl.inv[s_chest_cur - CHEST_SLOTS];
            if (sl->item) { chest_put(sl); audio_sfx(SFX_TICK, 0.6f); }
        }
        for (int i = 0; i < CHEST_SLOTS; i++)
            if (before[i].item != g_open_chest->s[i].item || before[i].count != g_open_chest->s[i].count)
                net_ev_chest(g_open_chest->c, g_open_chest->r, i,
                             g_open_chest->s[i].item, g_open_chest->s[i].count);
    }
    if (mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_RB)) {
        g_open_chest = 0;
        g_state = GS_PLAY;
    }
}

/* ----------------------------------------------------------------- trader --- */
void ui_trade(uint16_t *fb) {
    static uint8_t sell, was; static int cur; static float since, talk_t, next; static const char *l1, *l2;
    const MoteInput *in = mote->input();
    const MoteFont *f = med();
    int no_input = g_ui_fresh;
    if (!trader_here()) { g_state = GS_PLAY; ui_toast(NM_TRADER " GOES HOME FOR THE NIGHT"); return; }
#define TALK(a, b) do { l1 = a; l2 = b; talk_t = s_ui_t + 1.2f; } while (0)
    if (no_input) {
        sell = 0; cur = 0;
        if (g_time > 0.50f) TALK("IT GETS DARK", "SOON.");
        else if (inv_count(I_COIN) < 8) TALK("I BUY THINGS,", "TOO. LOOK!");
        else if (g_boss_down) TALK("YOU ARE FAMOUS", "NOW!");
        else TALK("HELLO! TAKE A", "LOOK AROUND.");
    }
    box(fb, 0, 0, MOTE_FB_W, MOTE_FB_H, U_BACK);
    /* she, what she says, and your coins */
    box(fb, 0, 0, MOTE_FB_W, 34, U_WOOD3); box(fb, 0, 0, 34, 34, U_WOOD2); box(fb, 1, 1, 32, 32, rgb(120, 172, 200));
    int fc = s_ui_t < talk_t ? ((int)(s_ui_t * 9) & 1) * 2 : fmodf(s_ui_t, 2.9f) < 0.13f ? 1 : 0;
    mote->blit(fb, &trader_face_img, 1, 1, fc * 32, 0, 32, 32, 0, 0, MOTE_FB_H);
    text_fit(fb, 37, 0, 91, U_TEXT, l1); text_fit(fb, 37, 10, 91, U_TEXT, l2);
    {
        char b[10]; snprintf(b, 10, "%d", inv_count(I_COIN));
        mote->text_font(fb, f, b, 113 - mote_fontw(f, b), 21, U_SEL);
        icon(fb, I_COIN, 112, 18);
        int x = 35;
        for (int t = 0; t < 2; t++) {
            const char *n = t ? "SELL" : "BUY"; int w = mote_fontw(f, n) + 3;
            box(fb, x, 22, w, 12, t == sell ? U_BACK : U_WOOD2); if (t == sell) box(fb, x, 22, w, 1, U_SEL);
            mote->text_font(fb, f, n, x + 2, 22, t == sell ? U_TEXT : U_WOOD1);
            x += w + 1;
        }
    }
    /* the list */
    const Ware *wr[16]; uint8_t sl[INV_SLOTS]; int n = 0;
    if (!sell) n = trader_wares(wr, 16);
    else for (int i = 0; i < INV_SLOTS; i++) {
        uint8_t it = g_pl.inv[i].item; int lot, seen = 0;
        for (int k = 0; k < n; k++) seen |= sl[k] == it;
        if (it && !seen && trader_worth(it, &lot)) sl[n++] = it;
    }
    if (cur >= n) cur = n ? n - 1 : 0;
    int first = cur > 1 ? cur - 1 : 0;
    if (first > n - 3) first = n > 3 ? n - 3 : 0;
    int coins = inv_count(I_COIN), can = 0; uint8_t sel = 0;
    for (int k = 0; k < 3 && first + k < n; k++) {
        int i = first + k, y = 35 + k * 17, on = i == cur, lot, price, ok; uint8_t it;
        if (sell) { it = sl[i]; price = trader_worth(it, &lot); ok = inv_count(it) >= lot; }
        else { it = wr[i]->item; lot = wr[i]->n; price = wr[i]->price; ok = coins >= price; }
        if (on) { sel = it; can = ok; }
        box(fb, 0, y, MOTE_FB_W, 16, on ? U_PANEL : U_BACK);
        slot_frame(fb, 0, y, on); icon(fb, it, 0, y);
        if (on) sel_box(fb, 0, y);
        if (lot > 1) count_draw(fb, lot, 0, y);
        char b[8]; snprintf(b, 8, "%d", price);
        int w = mote_fontw(f, b);
        icon(fb, I_COIN, 112, y);
        mote->text_font(fb, f, b, 113 - w, y + 2, ok ? U_SEL : U_BAD);
        text_row(fb, 18, y, 92 - w, ok ? U_TEXT : U_DIM, item_label(it));
    }
    if (n > 3) {                                            /* where you are in the list */
        char b[12]; snprintf(b, 12, "%d/%d", cur + 1, n);
        mote->text_font(fb, f, b, 125 - mote_fontw(f, b), 102, U_DIM);
    }
    if (!n) { mote_ftextc(mote, fb, f, 64, 48, U_TEXT, "NOTHING TO SELL"); mote_ftextc(mote, fb, f, 64, 62, U_DIM, "BRING ORE OR METAL"); }
    if (sel) {
        if (was != sel || no_input) { was = sel; since = s_ui_t; }
        char st[ITEM_LINES][32]; uint16_t c2[ITEM_LINES];
        int m = item_lines(sel, st, c2), k = m ? (int)((s_ui_t - since) / 1.8f) % m : 0;
        box(fb, 0, 87, MOTE_FB_W, 1, U_WOOD2);
        if (m) text_fit(fb, 3, 90, 116, c2[k], st[k]);
        if (m > 1) for (int i = 0; i < m; i++) box(fb, 124, 99 - (m - 1 - i) * 4, 2, 2, i == k ? U_SEL : rgb(96, 90, 120));
        char b[24]; snprintf(b, 24, "YOU HAVE %d", inv_count(sel));
        mote->text_font(fb, f, b, 3, 102, U_DIM);
    }
    box(fb, 0, 115, MOTE_FB_W, 13, U_PANEL);
    if (n) mote->text_font(fb, f, sell ? "A: SELL" : "A: BUY", 3, 115, can ? U_SEL : U_DIM);
    mote->text_font(fb, f, "B: CLOSE", 125 - mote_fontw(f, "B: CLOSE"), 115, U_DIM);
    if (no_input) return;
    if (mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_MENU)) { g_state = GS_PLAY; return; }
    if (mote_just_pressed(in, MOTE_BTN_LEFT) || mote_just_pressed(in, MOTE_BTN_RIGHT)) { sell ^= 1; cur = 0; audio_sfx(SFX_TICK, 0.5f); return; }
    int up = mote_just_pressed(in, MOTE_BTN_UP), dn = mote_just_pressed(in, MOTE_BTN_DOWN), a = mote_just_pressed(in, MOTE_BTN_A);
    static uint8_t held;                                    /* holding A never goes on to another thing, nor to a weapon */
    if (a) held = sel;
    if (up || dn || a) next = s_ui_t + 0.40f;
    else if (s_ui_t >= next) {                              /* held: again and again */
        up = mote_pressed(in, MOTE_BTN_UP); dn = mote_pressed(in, MOTE_BTN_DOWN); a = mote_pressed(in, MOTE_BTN_A) && can && sel == held && g_items[sel].stack > 1;
        next = s_ui_t + (a ? 0.14f : 0.09f);
    }
    if (up && cur > 0) { cur--; audio_sfx(SFX_TICK, 0.3f); }
    if (dn && cur < n - 1) { cur++; audio_sfx(SFX_TICK, 0.3f); }
    if (a && n && !up && !dn) {
        int e = sell ? trader_sell(sl[cur]) : trader_buy(wr[cur]);
        if (e == 0) { audio_sfx(SFX_COIN, 0.9f); if (sell) TALK("I CAN USE", "THAT."); else TALK("THANK YOU!", ""); }
        else {
            audio_sfx(SFX_TICK, 0.4f);
            if (e == 2) TALK("YOUR BAG", "IS FULL.");
            else if (sell) TALK("BRING ME A", "FEW MORE.");
            else TALK("YOU NEED", "MORE COINS.");
        }
    }
#undef TALK
}

/* ------------------------------------------------------------------ title --- */
/* The title picture. Its lights move by their colours alone: every group of lights has its own entries in the
 * colour table (tag 1-4 windows, 5 glass house, 6 the word, 7 the fire, 8 the eyes), made afresh for each picture. */
static uint16_t lit(uint16_t c, int k) {                  /* k: 256 = as drawn */
    int r = (c >> 11) * k >> 8, g = ((c >> 5) & 63) * k >> 8, b = (c & 31) * k >> 8;
    return (uint16_t)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b));
}
static void title_picture(uint16_t *fb) {
    static uint32_t n; n++;
    int k[9]; k[0] = 256;
    float t = n * (1.0f / 30.0f);
    for (int i = 1; i <= 5; i++) k[i] = 250 + (int)(9.0f * sinf(t * (1.1f + 0.37f * i) + i * 2.1f)) - (((n / 3 + i * 53) * 2654435761u >> 27) == 0 ? 46 : 0);
    float br = sinf(t * 1.05f);                           /* the fire breathes slowly, with a small flicker on top */
    int fl = (int)(((n >> 2) * 2654435761u) >> 28);
    k[6] = 240 + (int)(30 * br) + fl / 2; k[7] = 238 + (int)(24 * br) + fl;
    int e = (int)(n % 171u); k[8] = e < 2 || (e > 3 && e < 6) ? 120 : e < 4 ? 26 : 262;
    uint16_t pal[TITLE_N];
    for (int i = 0; i < TITLE_N; i++) pal[i] = lit(title_pal[i], k[title_tag[i]]);
    for (int i = 0; i < 128 * 128; i++) fb[i] = pal[title_px[i]];
    /* smoke from two chimneys, drifting towards the moon */
    static const int8_t CH_[2][2] = { { 68, 12 }, { 100, 15 } };
    for (int c = 0; c < 2; c++) for (int i = 0; i < 6; i++) {
        float a = t * 0.16f + i / 6.0f + c * 0.09f; a -= (int)a;
        int x = CH_[c][0] + (int)(a * 15 + 1.6f * sinf(a * 7 + i)), y = CH_[c][1] - (int)(a * 13), w = a < 0.12f ? 1 : a < 0.5f ? 2 : 3, al = (int)(215 * (1 - a));
        for (int q = 0; q < w; q++) for (int p = 0; p < w; p++) {
            int X = x + p, Y = y + q; if (X < 0 || X > 127 || Y < 0 || (w == 3 && p != 1 && q != 1)) continue;
            uint16_t *d = &fb[Y * 128 + X]; int r = *d >> 11, g = (*d >> 5) & 63, b = *d & 31;
            *d = (uint16_t)((r + ((25 - r) * al >> 8)) << 11 | (g + ((52 - g) * al >> 8)) << 5 | (b + ((30 - b) * al >> 8)));
        }
    }
    /* sparks: only over the fire, so they pass behind the demon */
    for (int i = 0; i < 12; i++) {
        float a = t * (0.22f + 0.03f * (i % 5)) + i * 0.137f; int turn = (int)a; a -= turn;
        int x = 30 + (int)(((uint32_t)(i * 97 + turn * 31) * 2654435761u) >> 26) + (int)(2.5f * sinf(a * 9 + i)), y = 109 - (int)(a * 31);
        if (x >= 0 && x < 128 && title_tag[title_px[y * 128 + x]] == 7) fb[y * 128 + x] = a < 0.5f ? rgb(255, 244, 176) : a < 0.8f ? rgb(255, 180, 60) : rgb(214, 74, 24);
    }
}

void ui_title(uint16_t *fb) {
    const MoteInput *in = mote->input();
    const MoteFont *f = med();
    title_picture(fb);
    int has_save = save_world_exists();
    /* NEW WORLD · CONTINUE · HOST CO-OP (both need a save) · JOIN CO-OP */
    const char *items[4];
    uint8_t ids[4];
    int n = 0;
    items[n] = "NEW WORLD"; ids[n++] = 0;
    if (has_save) {
        items[n] = "CONTINUE";   ids[n++] = 1;
        items[n] = "HOST A FRIEND"; ids[n++] = 2;
    }
    items[n] = "JOIN A FRIEND"; ids[n++] = 3;
    if (s_title_cur < 0 || s_title_cur >= n) s_title_cur = has_save ? 1 : 0;
    /* one choice at a time on the rock under the claws; any direction changes it, a dot for each */
    { const char *w = items[s_title_cur]; int hw = mote_fontw(f, w) / 2 + 9;
      mote_ftextc(mote, fb, f, 65, 116, rgb(16, 8, 14), w);
      mote_ftextc(mote, fb, f, 64, 115, rgb(255, 226, 158), w);
      static uint8_t bob; bob++; int o = (bob >> 4) & 1;
      for (int q = 0; q < 4; q++) { box(fb, 64 - hw - o + q, 119 - q, 1, 2 * q + 1, rgb(252, 160, 48)); box(fb, 64 + hw + o - q, 119 - q, 1, 2 * q + 1, rgb(252, 160, 48)); }
      for (int i = 0; i < n; i++) box(fb, 64 - n * 3 + i * 6 + 2, 126, 2, 2, i == s_title_cur ? rgb(252, 160, 48) : rgb(92, 60, 72)); }
    toast_draw(fb, 110);
    if (mote_just_pressed(in, MOTE_BTN_UP) || mote_just_pressed(in, MOTE_BTN_LEFT)) { s_title_cur = (s_title_cur + n - 1) % n; audio_sfx(SFX_TICK, 0.4f); }
    if (mote_just_pressed(in, MOTE_BTN_DOWN) || mote_just_pressed(in, MOTE_BTN_RIGHT)) { s_title_cur = (s_title_cur + 1) % n; audio_sfx(SFX_TICK, 0.4f); }
    if (mote_just_pressed(in, MOTE_BTN_A)) {
        extern int g_net_pending;
        audio_sfx(SFX_TICK, 0.7f);
        switch (ids[s_title_cur]) {
        case 0:
            player_reset(1);
            s_create_join = 0;
            g_state = GS_CREATE;
            break;
        case 1: {
            extern void game_continue(void);
            game_continue();
            break;
        }
        case 2:
            g_net_pending = 1;                   /* game.c runs the lobby from update() */
            break;
        case 3:
            if (load_player()) {                 /* bring your saved character along */
                player_build_palette();
                g_net_pending = 2;
            } else {                             /* no character yet: create one first */
                player_reset(1);
                s_create_join = 1;
                g_state = GS_CREATE;
            }
            break;
        }
    }
}

/* ------------------------------------------------------- character creator -- */
#define HAIR_STYLES 13
void ui_create(uint16_t *fb) {
    const MoteInput *in = mote->input();
    const MoteFont *f = med();
    box(fb, 0, 0, MOTE_FB_W, MOTE_FB_H, U_BACK);
    box(fb, 0, 0, MOTE_FB_W, 15, U_WOOD3); box(fb, 0, 0, MOTE_FB_W, 14, U_WOOD2); box(fb, 0, 0, MOTE_FB_W, 1, U_WOOD1);
    mote_ftextc(mote, fb, f, 65, 2, U_WOOD3, "YOUR EXPLORER");
    mote_ftextc(mote, fb, f, 64, 1, U_TEXT, "YOUR EXPLORER");

    static const char *rows[6] = { "HAIR", "COLOR", "SKIN", "SHIRT", "PANTS", "START" };
    uint8_t *vals[5] = { &g_pl.hair_style, &g_pl.hair_col, &g_pl.skin_col, &g_pl.shirt_col, &g_pl.pants_col };
    int maxs[5] = { HAIR_STYLES, 8, 4, 8, 8 };
    for (int i = 0; i < 6; i++) {
        int y = i < 5 ? 19 + i * 17 : 110, on = i == s_create_cur, w = i < 5 ? 84 : MOTE_FB_W - 4;
        box(fb, 2, y, w, 15, on ? U_SELBG : U_PANEL);
        if (on) mote->draw_rect(fb, 2, y, w, 15, U_SEL, 0, 0, MOTE_FB_H);
        if (i == 5) { mote_ftextc(mote, fb, f, 64, y + 2, on ? U_SEL : U_TEXT, !s_create_join && save_world_exists() ? "REPLACE OLD WORLD" : rows[i]); break; }
        mote->text_font(fb, f, rows[i], 6, y + 2, on ? U_TEXT : U_DIM);
        if (i == 0) {
            char b[8]; snprintf(b, 8, "%d", *vals[i] + 1);
            mote_ftextc(mote, fb, f, 68, y + 2, on ? U_SEL : U_TEXT, b);
        } else {
            uint16_t chip = i == 1 ? g_hair_opts[g_pl.hair_col & 7] : i == 2 ? g_skin_opts[g_pl.skin_col & 3] :
                            i == 3 ? g_cloth_opts[g_pl.shirt_col & 7] : g_cloth_opts[g_pl.pants_col & 7];
            box(fb, 62, y + 3, 13, 9, U_SLOTLO); box(fb, 63, y + 4, 11, 7, chip);
        }
        if (on) for (int k = 0; k < 3; k++) {
            box(fb, 55 + k, y + 7 - k, 1, 1 + k * 2, U_SEL); box(fb, 82 - k, y + 7 - k, 1, 1 + k * 2, U_SEL);
        }
    }
    /* the explorer, three times as large, walking on the spot in the open */
    panel(fb, 87, 19, 41, 85);
    for (int y = 0; y < 79; y++) {
        int t = y > 62 ? 62 : y;
        box(fb, 90, 22 + y, 35, 1, rgb(86 + t, 158 + t, 236 + t / 6));
    }
    for (int x = 0; x < 35; x++) {
        int h1 = 34 - (x > 20 ? x - 20 : 20 - x) / 2, h2 = 20 - (x > 6 ? x - 6 : 6 - x) / 3;
        box(fb, 90 + x, 88 - h1, 1, h1, rgb(126, 176, 214)); box(fb, 90 + x, 88 - h2, 1, h2, rgb(94, 168, 128));
    }
    land_strip(fb, 90, 88, 35, 13, 0);
    player_blit_big(fb, 90, 40, k_stride[(int)(s_ui_t * 9) % 6], 3);

    if (mote_just_pressed(in, MOTE_BTN_UP))   { s_create_cur = (s_create_cur + 5) % 6; audio_sfx(SFX_TICK, 0.4f); }
    if (mote_just_pressed(in, MOTE_BTN_DOWN)) { s_create_cur = (s_create_cur + 1) % 6; audio_sfx(SFX_TICK, 0.4f); }
    if (s_create_cur < 5) {
        int d = 0;
        if (mote_just_pressed(in, MOTE_BTN_LEFT)) d = -1;
        if (mote_just_pressed(in, MOTE_BTN_RIGHT)) d = 1;
        if (d) {
            int v = (*vals[s_create_cur] + maxs[s_create_cur] + d) % maxs[s_create_cur];
            *vals[s_create_cur] = (uint8_t)v;
            player_build_palette();
            audio_sfx(SFX_TICK, 0.5f);
        }
    }
    if (mote_just_pressed(in, MOTE_BTN_A) && s_create_cur == 5) {
        if (s_create_join) {
            extern int g_net_pending;
            s_create_join = 0;
            g_net_pending = 2;         /* fresh explorer, straight into the friend's world */
            g_state = GS_TITLE;        /* the title update path runs the lobby */
        } else {
            extern void game_new_world(void);
            game_new_world();
        }
    }
    if (mote_just_pressed(in, MOTE_BTN_A) && s_create_cur < 5) {
        s_create_cur++;
    }
}

/* ------------------------------------------------------------------- dead --- */
extern float g_dead_t;
void ui_dead(uint16_t *fb) {
    const MoteFont *f = med();
    int c = g_dead_coins, y = c ? 36 : 44;
    char b[24];
    panel(fb, 6, y, 116, c ? 58 : 42);
    mote_ftextc(mote, fb, f, 64, y + 6, U_BAD, "YOU DIED");
    if (c) { snprintf(b, 24, c == 1 ? "1 COIN DROPPED" : "%d COINS DROPPED", c); mote_ftextc(mote, fb, f, 64, y + 22, U_SEL, b); }
    snprintf(b, 24, "BACK IN %d", (int)g_dead_t + 1);
    mote_ftextc(mote, fb, f, 64, y + (c ? 38 : 22), U_TEXT, b);
}

/* the menu over a paused world */
void ui_pause_menu(uint16_t *fb, int cur) {
    static const char *PR[3] = { "KEEP PLAYING", "SAVE", "SAVE AND QUIT" };
    const MoteFont *f = med();
    mote_dim_box(fb, 0, 0, MOTE_FB_W, MOTE_FB_H, 8);
    panel(fb, 16, 28, 96, 72);
    mote_ftextc(mote, fb, f, 64, 33, U_SEL, "PAUSED");
    for (int r = 0; r < 3; r++) {
        if (r == cur) box(fb, 21, 48 + r * 15, 86, 14, U_SELBG);
        mote_ftextc(mote, fb, f, 64, 49 + r * 15, r == cur ? U_TEXT : U_DIM, PR[r]);
    }
}

/* a long wait: the ground is laid from left to right, the explorer walks on it */
void ui_progress(uint16_t *fb, const char *title, const char *line, float frac) {
    const MoteFont *f = med();
    static float shown;
    if (frac <= 0) shown = 0;
    if (frac > shown) shown += (frac - shown) * 0.5f + 0.004f;
    if (shown > frac) shown = frac;
    for (int y = 0; y < MOTE_FB_H; y++) box(fb, 0, y, MOTE_FB_W, 1, rgb(24 + y / 5, 28 + y / 4, 58 + y / 2));
    mote_ftextc(mote, fb, f, 64, 22, U_SEL, title);
    if (line) mote_ftextc(mote, fb, f, 64, 37, U_TEXT, line);
    int w = 30 + (int)(98.0f * shown);
    box(fb, 0, 88, MOTE_FB_W, 40, rgb(26, 24, 38));
    land_strip(fb, 0, 88, w, 40, 0);
    player_blit_big(fb, w - 26, 56, k_stride[(int)(s_ui_t * 10) % 6], 2);
    if (frac <= 0) return;                         /* waiting: no figure yet */
    char b[8]; snprintf(b, 8, "%d%%", (int)(frac * 100.0f + 0.5f));
    int bw = mote_fontw(f, b);
    mote->text_font(fb, f, b, w > 76 ? 8 : 120 - bw, 102, U_TEXT);
}
