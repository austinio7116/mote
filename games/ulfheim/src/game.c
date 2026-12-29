/*
 * Ulfheim: hold a crashed warship on a frozen moon. The land grows a piece at a time; you choose which piece, and what comes with it.
 * world.inc is the land, the roads and who stands where; fight.inc creatures, weapons and wrecks (horde2.inc and arms2.inc: those that came with 0.9.0); draw.inc the picture; this file the turns of play and the buttons.
 */
#include "mote_api.h"
#include "mote_build.h"
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include <math.h>
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#ifdef MOTE_HOST
#include <stdio.h>
#include <time.h>
#endif
#define HOT(n) __attribute__((noinline, section(".ramtext." #n)))
#define HOT_(n) HOT(n)
#define NOINL __attribute__((noinline))
#define RGB MOTE_RGB565
#include "art.h"
#include "portraits.h"
#include "logo.h"      /* made by design/logo.py, choice A: ice and snow */
enum { TITLE, FIND_, CHOOSE, LANDING, CALM, WAVE, LOST, WON }; static int s_scene, s_wave, s_money, s_hearts, s_menu, s_fast, s_mapview, s_tip;
static int s_quick = 1, s_cx, s_cy, s_cv; static float s_time, s_t, s_shake, s_camx, s_camy; static uint32_t s_seed = 1;
static float rnd(float a, float b) { s_seed = s_seed * 1664525u + 1013904223u; return a + (b - a) * (float)(s_seed >> 8 & 0xffff) * (1 / 65536.f); }
static int rndi(int n) { int k = (int)rnd(0, (float)n); return k >= n ? n - 1 : k; }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
#include "sounds.inc"
#include "world.inc"
#include "fx.inc"
static void after_wave(void);
#include "fight.inc"
/* ---- what the player is doing */
static int s_way;      /* 1 or 2: the two ways of a weapon are on show */
static int s_more, s_atx, s_aty; static int s_bar, s_pick, s_panel, s_act, s_gate, s_off; static float s_rep, s_said; static char s_say[40];      /* the square under the cursor; the build bar and what is picked on it; the panel of a weapon */
static void say(const char *t) { strncpy(s_say, t, sizeof s_say - 1); s_said = 2; }
static const char *menu_(int k) { return k == 2 ? MUSIC_[s_music] : k ? "NEW RUN" : "GO ON"; }
static void new_run(void), start_wave(void), go_on(void); static int s_cont;
#include "draw.inc"
static void after_wave(void) { if (finds_make()) { s_scene = FIND_; s_t = 0; s_off = 1; return; } offers_make(); s_scene = s_nopen ? CHOOSE : CALM; if (!s_nopen) wave_plan(s_wave + 1); s_gate = s_off = 0; }
static void new_run(void) {
    s_seed = (uint32_t)mote->micros() | 1;
#ifdef MOTE_HOST
    if (getenv("HF_SEED")) s_seed = (uint32_t)atoi(getenv("HF_SEED")) * 7919u + 1;
#endif
    world_clear(); fight_clear(); memset(s_prio, 0, sizeof s_prio); s_wave = 0; s_idols = (uint8_t)rndi(24); s_money = 130; s_hearts = 20; memset(s_find, 0, sizeof s_find); s_xp = s_taken = 0; s_tough = 1; s_have = 1 << RAIL | 1 << CRYO | 1 << TORCH; s_fast = s_bar = s_panel = s_way = s_menu = 0; s_pick = 0; look_at(GW / 2 * 8 + 4, GW / 2 * 8 + 6); s_camx = s_cx * 12; s_camy = s_cv * 12; s_scene = CHOOSE; s_t = 0; s_tip = 0; offers_make(); s_gate = s_off = 0;
}
static void go_on(void) { s_seed = (uint32_t)mote->micros() | 1; world_clear(); take_up(); s_fast = s_bar = s_panel = s_way = s_menu = 0; s_pick = 0; s_tip = 9; look_at(GW / 2 * 8 + 4, GW / 2 * 8 + 6); s_t = 0; after_wave(); }
static void go_camera(float x, float y, float dt) { float k = 1 - expf(-dt * 7); s_camx += (x - s_camx) * k; s_camy += (y - s_camy) * k; }
static int stepkey(const MoteInput *i, int b) { return mote_just_pressed(i, b) || (mote_pressed(i, b) && s_rep <= 0); }
static void cursor(const MoteInput *i, float dt) {
    int l = mote_pressed(i, MOTE_BTN_LEFT), r = mote_pressed(i, MOTE_BTN_RIGHT), u = mote_pressed(i, MOTE_BTN_UP), d = mote_pressed(i, MOTE_BTN_DOWN), first = mote_just_pressed(i, MOTE_BTN_LEFT) | mote_just_pressed(i, MOTE_BTN_RIGHT) | mote_just_pressed(i, MOTE_BTN_UP) | mote_just_pressed(i, MOTE_BTN_DOWN);
    if (!(l | r | u | d)) { s_rep = 0; return; } if (first) s_rep = .24f; else if ((s_rep -= dt) > 0) return; else s_rep += .062f;
    int nx = s_cx + r - l, ny = s_cv + d - u;
#define ON(x, y) (piece_at((x) >> 3, (y) >> 3) >= 0 || seen(x, y))
    if (ON(nx, ny)) { s_cx = nx; s_cv = ny; } else if (ON(nx, s_cv)) s_cx = nx; else if (ON(s_cx, ny)) s_cv = ny; else return; s_cy = land_at(s_cx, s_cv);
    if (first) sfx(S_CLICK, .5f);
}
static void next_kind(int by) { do s_pick = (s_pick + by + NKIND) % NKIND; while (!HAS(s_pick)); sfx(S_CLICK, .7f); }
static void start_wave(void) { s_bar = s_panel = s_way = 0; s_wave++; s_scene = WAVE; s_t = 0; s_clock = 0; units_clear(); mines_lay(); wrecks_stir(); for (int g = 0; g < s_ngun; g++) s_gun[g].fresh = 0; sfx(s_wave % 10 == 0 ? S_ROAR : S_SURGE, .8f); }
static void build_keys(const MoteInput *i, float dt) {
    int a = mote_just_pressed(i, MOTE_BTN_A), b = mote_just_pressed(i, MOTE_BTN_B), l = mote_just_pressed(i, MOTE_BTN_LEFT), r = mote_just_pressed(i, MOTE_BTN_RIGHT);
    if (s_bar) {
        if (l) next_kind(-1); if (r) next_kind(1); if (b) { s_bar = 0; return; }
        if (a) { if (s_money < KIND[s_pick].cost) { say("NOT ENOUGH"); sfx(S_THUD, .5f); } else { gun_put(s_cx, s_cy, s_pick); s_money -= KIND[s_pick].cost; s_bar = 0; if (s_tip < 2) s_tip = 2; } } return;
    }
    if (s_panel) {
        Gun *g = gun_at(s_cx, s_cy); if (!g) { s_panel = s_way = 0; return; }
        if (s_way) { int c = g->lv < 2 ? up_cost(g) : 0; if (b) { s_way = 0; sfx(S_CLICK, .7f); return; } if (l || r) { s_way = 3 - s_way; sfx(S_CLICK, 1); }
            if (a) { if (s_money < c) { sfx(S_THUD, .5f); return; } s_money -= c; g->spent += c; g->lv = 2; g->fork = (uint8_t)s_way; g->pop = .3f; g->heat = 0; boosts(); s_way = s_panel = 0; sfx(S_BIG, .8f); blast(g->x, g->y - g->h * 12 - 8, 0, P_X_BLUE, 0); ring(g->x, g->y - g->h * 12 - 6, 20, RGB(255, 210, 90), .4f); for (int k = 0; k < 20; k++) bit(g->x, g->y - g->h * 12 - 8, rnd(-40, 40), rnd(-70, 0), .6f, RGB(255, 210, 90)); } return; }
        if (b) { s_panel = 0; return; } int u = mote_just_pressed(i, MOTE_BTN_UP), d = mote_just_pressed(i, MOTE_BTN_DOWN), step = PASSIVE(g->kind) ? 2 : 1; if (u && s_act > 0) { s_act -= step; sfx(S_CLICK, .7f); } if (d && s_act < 2) { s_act += step; sfx(S_CLICK, .7f); }
        if (s_act == 1 && (l || r)) { do g->prio = (uint8_t)((g->prio + (r ? 1 : NAIM - 1)) % NAIM); while (!aim_fits(g->kind, g->prio)); s_said = 0; sfx(S_CLICK, .7f); }
        if (a && s_act == 1) { s_prio[g->kind] = g->prio; for (int k = 0; k < s_ngun; k++) if (s_gun[k].kind == g->kind) s_gun[k].prio = g->prio; s_said = 1.2f; sfx(S_HOOK, .7f); }
        if (a && s_act == 0 && ((g->lv == 1 && g->kind < NFORK) || fork_due(g))) { s_way = 1; sfx(S_MENU, .7f); return; }
        if (a && s_act == 0) { int c = up_cost(g); if (g->lv >= 2) say("ALREADY BEST"); else if (s_money < c) { say("NOT ENOUGH"); sfx(S_THUD, .5f); } else { s_money -= c; g->spent += c; g->lv++; g->pop = .3f; boosts(); sfx(S_WIN, .6f); for (int k = 0; k < 14; k++) bit(g->x, g->y - g->h * 12 - 8, rnd(-30, 30), rnd(-50, 0), .5f, RGB(255, 210, 90)); } }
        if (a && s_act == 2) { if (s_scene == WAVE) say("NOT IN A WAVE"); else { s_money += back(g); gun_drop(g); s_panel = 0; sfx(S_BREAK, .6f); } } return;
    }
    cursor(i, dt);
    if (a) { if (gun_at(s_cx, s_cy)) { s_panel = 1; s_act = 0; sfx(S_MENU, .7f); } else if (can_build(s_cx, s_cy)) { s_bar = 1; sfx(S_MENU, .7f); } else { say(level_at(s_cx, s_cy) == 4 ? "THAT IS THE ROAD" : "CANNOT BUILD HERE"); sfx(S_THUD, .4f); } }
    if (b) { static int g; float bx = -1, by = 0; if (s_scene == WAVE) { Foe *f = nearest_home(); if (f) { bx = f->x; by = f->y; } } if (bx < 0 && s_nopen) { g = (g + 1) % s_nopen; int s = s_open[g].side; bx = s_open[g].x * 96 + 48 + DX[s] * 56; by = s_open[g].y * 96 + 48 + DY[s] * 56; } if (bx >= 0) { look_at((int)(bx / 12), (int)(by / 12)); sfx(S_CLICK, .7f); } }
}
static void g_update(float dt) {
    const MoteInput *i = mote->input(); if (dt > .05f) dt = .05f; s_time += dt; s_t += dt; s_said -= dt; sfx_tick(dt); cook(512); later_tick(dt); if (s_shake > 0) s_shake -= dt; int a = mote_just_pressed(i, MOTE_BTN_A);
#ifdef MOTE_HOST
    host_tests(dt);
#endif
    if (s_menu) { if (mote_just_pressed(i, MOTE_BTN_UP) || mote_just_pressed(i, MOTE_BTN_DOWN)) { s_act = (s_act + (mote_just_pressed(i, MOTE_BTN_UP) ? 2 : 1)) % 3; sfx(S_CLICK, .7f); } if (mote_just_pressed(i, MOTE_BTN_B) || mote_just_pressed(i, MOTE_BTN_MENU)) s_menu = 0; if (s_act == 2) { const int l = mote_just_pressed(i, MOTE_BTN_LEFT); if (a || l || mote_just_pressed(i, MOTE_BTN_RIGHT)) { music_turn(l ? -1 : 1); sfx(S_CLICK, .7f); } } else if (a) { s_menu = 0; if (s_act) new_run(); } picture(); return; }
    if (mote_just_pressed(i, MOTE_BTN_MENU) && s_scene > TITLE && s_scene < LOST) { s_menu = 1; s_act = 0; s_bar = s_panel = s_way = 0; sfx(S_MENU, 1); }
    s_mapview = mote_pressed(i, MOTE_BTN_LB) && s_scene != TITLE;
#ifdef MOTE_HOST
    if (getenv("HF_MAP") && s_scene == CALM && s_t < 1.6f) s_mapview = 1;
#endif
    switch (s_scene) {
    case TITLE: { if (s_cont && (mote_just_pressed(i, MOTE_BTN_UP) || mote_just_pressed(i, MOTE_BTN_DOWN))) { s_act ^= 1; sfx(S_CLICK, 1); } if (a) { if (s_cont && !s_act) go_on(); else new_run(); } go_camera(GW * 48, GW * 48 + 8, dt); break; }
    case FIND_: {      /* one of three */
        if (s_box && s_t < BOXT) { static int k; int n = (int)(s_t * 10); if (n != k && n < 8) sfx(S_THUD, .25f + .05f * (float)n); if (n != k && n == 8) { sfx(s_box == 2 ? S_BIG : S_COIN, 1); sfx(S_BREAK, .5f); mote->rumble(.5f, 160); } k = n; if (a && s_t > .3f) s_t = BOXT; break; }      /* A opens it at once */
        if (mote_just_pressed(i, MOTE_BTN_LEFT)) { s_off = (s_off + 2) % 3; sfx(S_CLICK, 1); } if (mote_just_pressed(i, MOTE_BTN_RIGHT)) { s_off = (s_off + 1) % 3; sfx(S_CLICK, 1); }
        if (a && s_t > (s_box ? BOXT + .25f : .35f)) { find_take(s_three[s_off]); boosts(); sfx(S_WIN, .8f); after_wave(); s_t = 0; keep(); } break; }
    case CHOOSE: {
        Offer *o; if (mote_just_pressed(i, MOTE_BTN_LEFT)) { s_off = (s_off + 2) % 3; s_t = 0; sfx(S_CLICK, 1); } if (mote_just_pressed(i, MOTE_BTN_RIGHT)) { s_off = (s_off + 1) % 3; s_t = 0; sfx(S_CLICK, 1); }
        if (s_nopen > 1 && (mote_just_pressed(i, MOTE_BTN_UP) || mote_just_pressed(i, MOTE_BTN_DOWN))) { s_gate = (s_gate + (mote_just_pressed(i, MOTE_BTN_DOWN) ? 1 : s_nopen - 1)) % s_nopen; s_t = 0; sfx(S_MENU, 1); }
        o = &s_offer[s_gate][s_off]; go_camera(s_open[s_gate].x * 96 + 48, s_open[s_gate].y * 96 + 40, dt); if (a && !s_mapview) { s_fall = o->piece; s_fx = s_open[s_gate].x; s_fy = s_open[s_gate].y; s_atx = s_fx; s_aty = s_fy; s_more = land_more(); s_scene = LANDING; s_t = 0; sfx(S_SURGE, .7f); } break; }
    case LANDING: {
        go_camera(s_fx * 96 + 48, s_fy * 96 + 40, dt); float t = s_t / .42f; s_lift = t < 1 ? 20 + 30 * sinf(t * 3.1416f * .5f) * (1 - t) * 1.6f - 20 * t * t : 0;
        if (t >= 1 && s_fall >= 0) { land_put(s_fx, s_fy, s_fall); s_fall = -1; s_shake = .4f; sfx(S_BOOM, 1); mote->rumble(.6f, 160); for (int k = 0; k < 70; k++) { int e = k & 3; float q = rnd(0, 96); bit(s_fx * 96 + (e == 0 ? 0 : e == 1 ? 96 : q), s_fy * 96 + (e == 2 ? 0 : e == 3 ? 96 : q), rnd(-22, 22) + (e == 0 ? -20 : e == 1 ? 20 : 0), rnd(-34, -4), rnd(.4f, 1), k % 3 ? RGB(226, 240, 252) : RGB(120, 220, 255)); }
            Offer *o = &s_offer[s_gate][s_off]; if (s_fx != s_atx || s_fy != s_aty) ; else if (o->gift >= 0) { s_have |= 1u << o->gift; s_pick = o->gift; } else s_money += o->money; }
        if (s_t > .85f && s_more > 0) { s_more--; if (more_land()) { s_t = 0; sfx(S_SURGE, .5f); } else s_more = 0; }
        else if (s_t > 1.2f) { s_fx = s_atx; s_fy = s_aty; s_scene = CALM; wave_plan(s_wave + 1); s_t = 0; look_at(s_fx * 8 + 4, s_fy * 8 + 4); for (int k = 0; k < 6 && !can_build(s_cx, s_cy); k++) { s_cv = s_fy * 8 + 4; s_cx = s_fx * 8 + 4 + (k & 1 ? 1 : -1) * (k / 2 + 1); s_cy = land_at(s_cx, s_cv); } } break; }
    case CALM: case WAVE:
        if (!s_mapview) build_keys(i, dt); go_camera(s_cx * 12 + 6, s_cv * 12 + 6 + (s_bar || s_panel ? 14 : 0), dt);
        if (mote_just_pressed(i, MOTE_BTN_RB)) { if (s_scene == CALM) { start_wave(); s_tip = 9; } else { s_fast ^= 1; sfx(S_CLICK, 1); } }
        if (s_scene == WAVE && !s_bar && !s_panel) { for (int k = 0; k < (s_fast ? 6 : 2) * s_quick && s_hearts > 0 && !wave_done(); k++) {
#ifdef MOTE_HOST
                static double sum; static long n; struct timespec a_, b_; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &a_);
#endif
                fight_step(dt * .5f);
#ifdef MOTE_HOST
                clock_gettime(CLOCK_THREAD_CPUTIME_ID, &b_); sum += (b_.tv_sec - a_.tv_sec) * 1e6 + (b_.tv_nsec - a_.tv_nsec) * 1e-3; if (++n % 4000 == 0 && getenv("HF_COST")) { fprintf(stderr, "COST wave %d guns %d: %.1f us a step\n", s_wave, s_ngun, sum / 4000); sum = 0; }
#endif
            }
            if (s_hearts <= 0) last_stand();
            if (s_hearts <= 0) { s_hearts = 0; unkeep(); s_scene = LOST; s_t = 0; s_shake = 1; sfx(S_BOOM, 1); sfx(S_ROAR, 1); }
            else if (wave_done()) { s_money += 30 + s_wave * 5; if (s_find[F_SAVE]) s_money += s_money * 15 / 100 > 90 ? 90 : s_money * 15 / 100; s_t = 0; memset(s_loot, 0, sizeof s_loot); for (int k = 0; k < s_ngun; k++) s_gun[k].out = 0; units_clear(); s_nmine = 0; sfx(S_WIN, 1); if (s_wave == LASTWAVE) s_scene = WON; else after_wave(); keep(); } }
        break;
    case LOST: case WON: if (a && s_t > 1) { if (s_scene == WON) { s_t = 0; after_wave(); } else new_run(); } break;
    }
    for (int k = 0; k < 6; k++) if (s_loot[k].on && !s_bar && !s_panel) { float t = s_loot[k].t += dt; if (t > 1.7f) { float q = fminf(1, dt * (t - 1.7f) * 3.4f); s_loot[k].x += (GW * 48 - s_loot[k].x) * q; s_loot[k].y += (GW * 48 - s_loot[k].y) * q; } else if (rndi(4) == 0) bit(s_loot[k].x + rnd(-8, 8), s_loot[k].y - rnd(0, 10), 0, rnd(-24, -8), .5f, s_loot[k].gold ? RGB(255, 210, 90) : RGB(150, 220, 255)); if (t > 3.6f) { s_loot[k].on = 0; sfx(S_COIN, .7f); } }
    if (!s_bar && !s_panel) fx_step(dt); guns_look(dt); picture();
}
static void g_init(void) { s_pantry = mote->alloc(PANTRY / 2); sines(); music_start(syn_fill); music_want = 0; world_clear(); fight_clear(); s_scene = TITLE; s_cont = kept(); s_act = 0; s_camx = s_camy = GW * 48; s_hearts = 20; picture();
#ifdef MOTE_HOST
    if (getenv("HF_COOK")) { cook_out(getenv("HF_COOK")); exit(0); }
#endif
}
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .render_band = band, .overlay = g_overlay, .config = { .max_points = 4 } };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Ulfheim", "austinio7116");
MOTE_GAME_VERSION("0.12.1");
