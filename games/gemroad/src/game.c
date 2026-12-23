/*
 * The Gem Road (working title): a match-three journey. rules.c is the whole board, with no drawing; this file is everything you see and hear.
 */
#include "mote_api.h"
#include "mote_build.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#ifdef MOTE_HOST
#include <stdio.h>
#endif
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#include "rules.h"
#define MAP(s) 0                 /* the boards are in pack.h */
#include "levels.h"
#include "pack.h"
#include "nodes.h"
#include "route.h"
#include "words.h"
#define RGB MOTE_RGB565
#define NOINL __attribute__((noinline))
#define HOT(n) __attribute__((noinline, section(".ramtext." #n)))
#define BX 4
#define BY 22
#define C_ 15
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
#include "paint.inc"
#include "lz.inc"
#include "art.inc"
static void pic(const Cv *fb, const MoteImage *m, int fx, int fy, int w, int h, int x, int y, int k, int lit) { for (int j = 0; j < h; j++) { int Y = y + j; if (Y < 0 || Y > 127) continue; for (int i = 0; i < w; i++) { int X = x + i; if (X < 0 || X > 127) continue; uint16_t p = texel(m, fx + i, fy + j); if (!m->opaque && p == m->key) continue; if (lit) p = mix(p, 0xFFFF, lit); uint16_t *d = &fb->p[Y * 128 + X]; *d = k >= 32 ? p : mix(*d, p, k); } } }
#define INK RGB(66, 30, 60)
#define CREAM RGB(255, 244, 214)
#define GOLDC RGB(255, 208, 104)
#define PALE RGB(158, 206, 255)
static uint32_t s_let[64]; static void letters(void) { for (int c = 1; c < 64; c++) for (int j = 0; j < 6; j++) for (int i = 0; i < 4; i++) if (texel(&hudfont_img, c * 4 + i, 18 + j) != hudfont_img.key) s_let[c] |= 1u << (j * 4 + i); }
static HOT(small) void small(const Cv *fb, int x, int y, uint16_t col, const char *s) { if (y + 5 < fb->y0 || y >= fb->y1) return; for (; *s; s++, x += 4) { int c = *s - 32; if (c <= 0 || c > 63 || x < -3 || x > 127) continue; uint32_t m = s_let[c]; for (int Y = y; m; Y++, m >>= 4) { if (Y < fb->y0 || Y >= fb->y1) continue; uint16_t *d = fb->p + Y * 128 + x; for (int i = 0; i < 4; i++) if ((m >> i & 1) && (unsigned)(x + i) < 128) d[i] = col; } } }
static void shade(const Cv *fb, int x, int y, uint16_t col, const char *s) { uint16_t d = RGB(14, 10, 36); small(fb, x + 1, y, d, s); small(fb, x - 1, y, d, s); small(fb, x, y + 1, d, s); small(fb, x, y - 1, d, s); small(fb, x, y, col, s); }
static void mid(const Cv *fb, int cx, int y, uint16_t col, const char *s) { shade(fb, cx - (int)strlen(s) * 2, y, col, s); }
static void big(const Cv *fb, int font, int cx, int y, uint16_t col, const char *s) { const MoteFont *f = mote->ui_font(font); for (int k = 0; k < 5; k++) mote_ftextc(mote, fb->p, f, cx + (k == 0) - (k == 1), y + (k == 2) - (k == 3) + (k == 4) * 2, RGB(18, 10, 40), s); mote_ftextc(mote, fb->p, f, cx, y, col, s); }
static char *num(char *b, int v) { char t[8]; int n = 0; char *p = b; if (v < 0) { *p++ = '-'; v = -v; } do t[n++] = (char)('0' + v % 10); while ((v /= 10) && n < 7); while (n) *p++ = t[--n]; *p = 0; return b; }
static int para(const Cv *fb, int y, int step, uint16_t col, const char *s) { int l = 0; while (*s) { int n = 0, sp = 0; while (s[n] && n < 31) { if (s[n] == ' ') sp = n; n++; } if (s[n] && sp) n = sp; char b[34]; memcpy(b, s, (size_t)n); b[n] = 0; mid(fb, 64, y + l * step, col, b); l++; s += n; while (*s == ' ') s++; } return l; }
#include "sounds.inc"
#include "music.inc"
#include "synth.inc"
static const uint16_t COLS[NSTONE] = { RGB(255, 170, 50), RGB(230, 40, 40), RGB(190, 240, 60), RGB(80, 220, 220), RGB(70, 100, 240), RGB(80, 130, 255), RGB(190, 220, 255), RGB(255, 50, 90), RGB(110, 230, 150), RGB(255, 246, 250), RGB(250, 130, 230), RGB(255, 170, 200), RGB(50, 210, 130), RGB(250, 190, 80), RGB(235, 245, 255), RGB(140, 235, 255), RGB(255, 180, 40), RGB(190, 100, 255), RGB(50, 220, 120), RGB(255, 130, 60), RGB(80, 200, 230), RGB(110, 140, 255), RGB(250, 110, 60), RGB(255, 110, 170) };
static const uint8_t SKIN[NSTOP] = { 0, 0, 2, 1, 0, 2, 2, 1, 3, 2, 1, 1, 3, 1, 2, 3, 0, 2, 3, 1, 2 };
#define ICY(s) ((s) == 5 || (s) == 6 || (s) == 14 || (s) == 20)
/* what drifts through the air: 0 motes of light, 1 petals, 2 snow, 3 fireflies, 4 leaves, 5 rain, 6 dust */
static const uint8_t AIR[NSTOP] = { 0, 4, 6, 6, 2, 1, 3, 0, 5, 1, 6, 1, 5, 6, 3, 0, 0, 3, 5, 6, 2 };

enum { ST_TITLE, ST_STORY, ST_MAP, ST_ARRIVE, ST_STOP, ST_CARD, ST_PLAY, ST_WIN, ST_LOSE, ST_REVEAL, ST_CAB, ST_PAUSE, ST_END };
enum { PH_IDLE, PH_SWAP, PH_BACK, PH_BURST, PH_FALL, PH_SHUF, PH_READY, PH_DONE };
typedef struct { uint32_t magic; uint8_t next, tools[3], quiet, arrived, rare, fails, failon, lamp; uint16_t tips; uint8_t star[NLEVEL]; } Save;
static Save s_sv; static Game g; static Cell s_pv[BN]; static uint8_t s_et[BN], s_old[BN]; static float s_land[BN]; static uint8_t s_went[BN];
static int s_st, s_ph, s_lv, s_cur, s_held, s_a, s_b, s_ok, s_sel, s_page, s_from, s_reveal, s_after, s_qa, s_qb, s_tool, s_tray, s_got, s_psel, s_back, s_combo, s_stars, s_won, s_tip, s_auto, s_mapst, s_tolv;
static float s_time, s_t, s_pt, s_tick, s_idle, s_shake, s_say, s_rep, s_camx, s_camy, s_go, s_card, s_fallv, s_showsc; static const char *s_words; static uint32_t s_fxr = 12345;
static float rf(void) { s_fxr ^= s_fxr << 13; s_fxr ^= s_fxr >> 17; s_fxr ^= s_fxr << 5; return (float)(s_fxr & 0xFFFF) / 65535.0f; }
static int stop_of(int lv) { return lv / 10 > NSTOP - 1 ? NSTOP - 1 : lv / 10; }
static void keep(void) { mote->save(0, &s_sv, (int)sizeof s_sv); }
static int stars_all(void) { int n = 0; for (int i = 0; i < NLEVEL; i++) n += s_sv.star[i]; return n; }
static int owned(int id) { return id < NSTOP ? s_sv.next >= (id + 1) * 10 : (s_sv.rare >> (id - NSTOP)) & 1; }

/* ------------------------------------------------------------ sound, a layer at a time */
static struct { const MoteSfx *s; float v, t; } s_wait[20];
static void play(const MoteSfx *s, float v) { vo_ask(s, v, s->wave == 3 ? .94f + .12f * rf() : 1); }
static float s_crowd, s_last[NSND];      /* many powers at once: each a little quieter, and never the same sound twice in a blink */
static void sfx(int id, float v) { if (s_time - s_last[id] < .07f && s_time >= s_last[id]) return; s_last[id] = s_time; v *= .88f; v /= 1 + s_crowd * .7f; if (id >= S_ROCK) s_crowd += 1; for (int i = 0; i < 6 && SND[id][i].s; i++) { const Layer *l = &SND[id][i]; if (l->at <= 0) { play(l->s, l->v * v); continue; } for (int j = 0; j < 20; j++) if (!s_wait[j].s) { s_wait[j].s = l->s; s_wait[j].v = l->v * v; s_wait[j].t = l->at; break; } } }
static void sfx_tick(float dt) { s_crowd -= s_crowd * clampf(dt * 5, 0, 1); for (int j = 0; j < 20; j++) if (s_wait[j].s && (s_wait[j].t -= dt) <= 0) { play(s_wait[j].s, s_wait[j].v); s_wait[j].s = 0; } }

/* ------------------------------------------------------------ drawing */
static void gem(const Cv *fb, int id, int f, int set, float cx, float cy, float s, int lit) { spr(fb, set ? &sets_img : &gems_img, (f & 7) * 15, id * 15, 15, 15, cx, cy, s, s, 32, lit, 0); }
static void gem_big(const Cv *fb, int id, float f, float cx, float cy, float s, int lit, int top) { spr(fb, big_img(id), ((int)f & 7) * 56, 0, 56, 56, cx, cy, s, s, 32, lit, top); }
static void thing(const Cv *fb, int n, float cx, float cy, float s, int k) { spr(fb, &things_img, n % 6 * 15, n / 6 * 15, 15, 15, cx, cy, s, s, k, 0, 0); }
static void frame(const Cv *fb, int x, int y, int w, int h) { veil(fb, x, y, w, h, RGB(24, 12, 34), 27); for (int i = x + 1; i < x + w - 1; i++) { fb->p[y * 128 + i] = RGB(230, 180, 90); fb->p[(y + h - 1) * 128 + i] = RGB(150, 90, 44); } for (int j = y + 1; j < y + h - 1; j++) { fb->p[j * 128 + x] = RGB(230, 180, 90); fb->p[j * 128 + x + w - 1] = RGB(150, 90, 44); } }
static void land(const Cv *fb) { memcpy(fb->p + fb->y0 * 128, s_bg + fb->y0 * 128, (size_t)(fb->y1 - fb->y0) * 256); }

/* ------------------------------------------------------------ little things that fly */
static struct { float x, y, vx, vy, g, l, L; uint16_t c; uint8_t s; } P[180]; static int s_np;
static void bit(float x, float y, float vx, float vy, float gr, float l, uint16_t c, int s) { int i = s_np; s_np = (s_np + 1) % 180; P[i].x = x; P[i].y = y; P[i].vx = vx; P[i].vy = vy; P[i].g = gr; P[i].l = P[i].L = l; P[i].c = c; P[i].s = (uint8_t)s; }
static void spray(float x, float y, int n, float v, uint16_t c, float gr, float l) { for (int i = 0; i < n; i++) { float a = rf() * 6.283f, q = v * (.35f + .65f * rf()); bit(x, y, cs_(a) * q, sn(a) * q, gr, l * (.6f + .4f * rf()), mix(c, 0xFFFF, (int)(rf() * 18)), rf() < .3f); } }
static void bits_tick(float dt) { for (int i = 0; i < 180; i++) if (P[i].l > 0) { P[i].l -= dt; P[i].x += P[i].vx * dt; P[i].y += P[i].vy * dt; P[i].vy += P[i].g * dt; } }
static HOT(bits_draw) void bits_draw(const Cv *fb) { for (int i = 0; i < 180; i++) if (P[i].l > 0) { int y = (int)P[i].y, x = (int)P[i].x; if (y + 3 < fb->y0 || y - 3 >= fb->y1) continue; int k = (int)(38 * P[i].l / P[i].L) + 4; if (P[i].s == 2) { star4(fb, P[i].x, P[i].y, 3, P[i].c, k); continue; } glowp(fb, x, y, P[i].c, k); if (P[i].s) { glowp(fb, x + 1, y, P[i].c, k / 2); glowp(fb, x - 1, y, P[i].c, k / 2); glowp(fb, x, y + 1, P[i].c, k / 2); glowp(fb, x, y - 1, P[i].c, k / 2); } } }
static struct { float x, y, tx, ty, t; uint8_t id; } F[20];                     /* stones on their way up to the goals */
static struct { float x, y, t; int v; uint16_t c; } V[10]; static int s_nv;      /* numbers that float up */
static void floaty(float x, float y, int v, uint16_t c) { V[s_nv].x = x; V[s_nv].y = y; V[s_nv].t = 0; V[s_nv].v = v; V[s_nv].c = c; s_nv = (s_nv + 1) % 10; }
static struct { int16_t x, y; uint8_t k; } s_air[34]; static int s_nair, s_airk = -1;
static void air_tick(int p, float a) {      /* the weather, the same for ever: every speck has its path */
    int kind = AIR[p], n = kind == 5 ? 34 : kind == 6 ? 18 : 24; s_airk = kind; s_nair = n; for (int i = 0; i < n; i++) { float u = (float)((i * 7919) % 997) / 997.0f, w = (float)((i * 104729) % 991) / 991.0f, t = s_time, x, y, k = 0, fi = (float)i;
        switch (kind) {
        case 1: x = fmodf(u * 140 + t * (7 + w * 6) + 6 * sn(t * 1.3f + fi), 140) - 6; y = fmodf(w * 130 + t * (9 + u * 7), 132) - 2; break;
        case 2: x = fmodf(u * 140 + 5 * sn(t + fi) + t * 3, 134) - 3; y = fmodf(w * 130 + t * (8 + u * 9), 130); k = 26 * a; break;
        case 3: x = 64 + 62 * sn(t * (.11f + u * .13f) + fi * 2.1f); y = 84 + 36 * sn(t * (.17f + w * .12f) + fi * 1.3f); k = a * 20 * (.5f + .5f * sn(t * 2.2f + fi * 1.9f)); break;
        case 4: x = fmodf(u * 150 + t * (10 + w * 8) + 8 * sn(t + fi), 144) - 8; y = fmodf(w * 130 + t * (8 + u * 8), 132); k = (float)((int)(t * 4 + fi) & 1); break;
        case 5: x = fmodf(u * 150 - t * 22 + 1500, 150) - 10; y = fmodf(w * 130 + t * (130 + u * 50), 134); k = 9 * a; break;
        case 6: x = fmodf(u * 150 + t * (14 + w * 14), 140) - 5; y = 40 + w * 88 + 3 * sn(t + fi); k = 13 * a; break;
        default: x = u * 128 + 5 * sn(t * .5f + fi); y = fmodf(w * 128 - t * (3 + u * 4) + 1280, 128); k = a * 20 * (.5f + .5f * sn(t * 1.7f + fi * 2.3f)); break;
        } s_air[i].x = (int16_t)(int)x; s_air[i].y = (int16_t)(int)y; s_air[i].k = (uint8_t)(k > 0 ? k : 0); }
}
static HOT(air) void air(const Cv *fb) {
    for (int i = 0; i < s_nair; i++) { int x = s_air[i].x, y = s_air[i].y, k = s_air[i].k; if (y + 5 < fb->y0 || y - 5 >= fb->y1) continue; int in = y >= fb->y0 && y < fb->y1 && (unsigned)x < 127; uint16_t *d = &fb->p[y * 128 + x];
        switch (s_airk) {
        case 1: if (in) { d[0] = RGB(255, 190, 214); d[1] = mix(d[1], RGB(255, 220, 232), 18); } break;
        case 2: glowp(fb, x, y, 0xFFFF, k); if (i % 3 == 0) { glowp(fb, x + 1, y, 0xFFFF, 12); glowp(fb, x, y + 1, 0xFFFF, 12); } break;
        case 3: disc(fb, (float)x, (float)y, 3, RGB(240, 250, 130), k); break;
        case 4: if (in) d[0] = d[k] = i & 1 ? RGB(226, 120, 40) : RGB(240, 180, 60); break;
        case 5: for (int q = 0; q < 4; q++) glowp(fb, x - q / 2, y + q, RGB(200, 230, 240), k); break;
        case 6: glowp(fb, x, y, RGB(255, 220, 160), k); glowp(fb, x + 1, y, RGB(255, 220, 160), k * 8 / 13); break;
        default: glowp(fb, x, y, RGB(255, 240, 200), k); break;
        } }
}

/* ------------------------------------------------------------ the board */
static float cxof(int i) { return (float)(BX + i % BW * C_) + 7.5f; }
static float cyof(int i) { return (float)(BY + i / BW * C_) + 7.5f; }
static struct { uint8_t type, at, to, id, lvl, on; float t; } L[72]; static int s_nl;      /* powers, still shining */
static void board_bg(void) {      /* the place, dimmed, with the cells let into it */
    land_load(g.stop); s_bgfor = -1; for (int i = 0; i < 128 * 128; i++) { int y = i >> 7; uint16_t c = s_bg[i]; s_bg[i] = y < BY - 1 ? mix(c, RGB(18, 8, 30), 20) : mix(c, RGB(20, 10, 34), 9); }
    for (int i = 0; i < BN; i++) if (!g.c[i].hole) { int x0 = BX + i % BW * C_, y0 = BY + i / BW * C_, od = (i % BW + i / BW) & 1; for (int y = 0; y < C_; y++) for (int x = 0; x < C_; x++) { uint16_t *d = &s_bg[(y0 + y) * 128 + x0 + x]; *d = mix(*d, od ? RGB(46, 26, 60) : RGB(34, 18, 48), 25); } }
    for (int i = 0; i < BN; i++) if (!g.c[i].hole) { int X = i % BW, Y = i / BW, x0 = BX + X * C_, y0 = BY + Y * C_; uint16_t a = RGB(236, 184, 92), b = RGB(150, 92, 48);
        if (!Y || g.c[i - BW].hole) for (int x = 0; x < C_; x++) s_bg[(y0 - 1) * 128 + x0 + x] = a; if (Y == BH - 1 || g.c[i + BW].hole) for (int x = 0; x < C_; x++) if (y0 + C_ < 128) s_bg[(y0 + C_) * 128 + x0 + x] = b;
        if (!X || g.c[i - 1].hole) for (int y = 0; y < C_; y++) s_bg[(y0 + y) * 128 + x0 - 1] = a; if (X == BW - 1 || g.c[i + 1].hole) for (int y = 0; y < C_; y++) s_bg[(y0 + y) * 128 + x0 + C_] = b; }
}
static int id_of(int kind) { return kind == K_OPAL ? OPAL : kind >= 1 && kind <= 6 ? g.set[kind - 1] : 0; }
static HOT(stone) void stone(const Cv *fb, const Cell *c, int i, float x, float y, float sx, float sy, int lit, int top) {
    if (y + 15 < (float)fb->y0 || y - 15 > (float)fb->y1) return;
    if (c->kind == K_BOULDER) { spr(fb, &things_img, 5 * 15, 4 * 15, 15, 15, x, y, sx, sy, 32, lit, top); return; }
    int id = id_of(c->kind), w = ((int)(s_time * 12) - (i % BW + i / BW) * 2) % 64, f = w >= 0 && w < 8 ? w : 0; if (c->pw || c->kind == K_OPAL) f = ((int)(s_time * 9) + i) & 7;
    if (c->pw > 1 || c->kind == K_OPAL) disc(fb, x, y, 10, COLS[id], 11 + (int)(6 * sn(s_time * 4 + (float)i))); spr(fb, c->pw ? &sets_img : &gems_img, f * 15, id * 15, 15, 15, x, y, sx, sy, 32, lit, top);
    if (c->age) ringd(fb, x, y, 5 + (float)c->age * 1.4f, 1.3f, RGB(255, 230, 246), 12 + 5 * c->age); if (c->pw && f == 2) star4(fb, x + 3, y - 3, 3, 0xFFFF, 30);
}
static void block(const Cv *fb, const Cell *c, int i) {
    float x = cxof(i), y = cyof(i); if (y + 24 < (float)fb->y0 || y - 9 > (float)fb->y1) return; int sk = SKIN[g.stop];
    switch (c->blk) {
    case B_ROCK: thing(fb, sk * 3 + (c->hp > 3 ? 3 : c->hp) - 1, x, y, 1, 32); if (c->bury) { spr(fb, &mini_img, id_of(c->bury) * 11, 0, 11, 11, x + 2, y + 2, .8f, .8f, 32, 0, 0); if (((int)(s_time * 10) + i * 7) % 40 < 3) star4(fb, x + 1, y, 3, 0xFFFF, 28); } break;
    case B_GEODE: thing(fb, 19 + c->hp, x, y, 1, 32); break;
    case B_CLAM: thing(fb, 23 + (((int)(s_time * 2) + i) % 7 == 0 || s_land[i] > 0), x, y, 1, 32); break;
    case B_SAND: thing(fb, (g.stop == FIREOPAL ? 27 : 25) + (((int)(s_time * 3) + i) & 1), x, y, 1, 32); break;
    case B_GREAT: if ((i % BW == 0 || s_pv[i - 1].blk != B_GREAT || g.c[i - 1].blk != B_GREAT) && (i < BW || g.c[i - BW].blk != B_GREAT)) { int full = 10 + g.stop, k = 3 - g.ghp * 4 / (full + 1); if (k < 0) k = 0; float q = s_shake > 0 ? sn(s_time * 70) * 1.2f : 0; rect(fb, (int)x + 1, (int)y + 1, 13, 13, RGB(26, 10, 36)); gem_big(fb, g.stop, s_time * 8, x + 7.5f + q, y + 7.5f, .46f, 0, 0); spr(fb, &great_img, k * 30, sk * 30, 30, 30, x + 7.5f + q, y + 7.5f, 1, 1, 32, 0, 0); } break;
    }
}
static HOT(power_draw) void power_draw(const Cv *fb, int k) {
    float a = L[k].t, x = cxof(L[k].at), y = cyof(L[k].at), tx = cxof(L[k].to), ty = cyof(L[k].to); int id = L[k].id, lv = L[k].lvl; uint16_t c = id < NSTONE ? COLS[id] : RGB(255, 240, 200); if (a < 0) return;
    if (L[k].type == FX_LINK) {
        float d = id == AMBER ? 12 : id == ROSE ? 10 : 6, u = a / d; if (u > 1.7f) return;
        if (id == AMBER) { if (u > 1) return; float s = u * u * (3 - 2 * u), px = x + (tx - x) * s + 9 * sn(u * 9 + (float)k), py = y + (ty - y) * s - 16 * sn(u * 3.14f); disc(fb, px, py, 6, RGB(255, 180, 60), 22); int w = (int)(a * 2) & 1; for (int i = 1; i < 4; i++) { glowp(fb, (int)px - i, (int)py - i * w, RGB(220, 240, 255), 26); glowp(fb, (int)px + i, (int)py - i * w, RGB(220, 240, 255), 26); } rect(fb, (int)px, (int)py - 1, 1, 3, RGB(70, 30, 10)); return; }
        if (id == OPAL || id == FIREOPAL) { float v = u > 1 ? 1.7f - u : 1; static const uint16_t RB[6] = { RGB(255, 80, 110), RGB(255, 180, 60), RGB(240, 240, 90), RGB(90, 240, 150), RGB(80, 180, 255), RGB(200, 110, 255) }; float mx = (x + tx) / 2 + 9 * sn(s_time * 30 + (float)k * 2), my = (y + ty) / 2 + 9 * cs_(s_time * 27 + (float)k); uint16_t q = id == OPAL ? RB[k % 6] : RGB(255, 140, 40); beam(fb, x, y, mx, my, 2.2f, q, (int)(26 * v)); beam(fb, mx, my, tx, ty, 2.2f, q, (int)(26 * v)); return; }
        if (u > 1) return; float px = x + (tx - x) * u, py = y + (ty - y) * u - 10 * sn(u * 3.14f); disc(fb, px, py, 5, c, 26); gem(fb, id == P_PLUS ? 0 : id, 0, 0, px, py, .6f, 8); return;
    }
    if (L[k].type == FX_PAINT || L[k].type == FX_CHARGE) { float d = 6, u = a / d; if (L[k].at != L[k].to && u < 1) { float px = x + (tx - x) * u, py = y + (ty - y) * u - 12 * sn(u * 3.14f); disc(fb, px, py, 4, c, 30); } else if (a < 16) { float v = L[k].at != L[k].to ? a - d : a; ringd(fb, tx, ty, 2 + v * .9f, 2, L[k].type == FX_CHARGE ? RGB(255, 210, 110) : c, (int)(30 - v * 2.6f)); } return; }
    if (L[k].type != FX_POWER) return;
    float e = a < 16 ? 1 - a / 16 : 0, q = e * 30; int kk = (int)q; if (kk <= 0) return; float r = a * 7.2f, w = lv > 1 ? 7 : 4;
    switch (id) {
    default: beam(fb, x - fminf(r, 18), y, x + fminf(r, 18), y, 3, c, kk); beam(fb, x, y - fminf(r, 18), x, y + fminf(r, 18), 3, c, kk); break;
    case AMBER: case LAPIS: case AMETHYST: case OPAL: disc(fb, x, y, 8 + a, c, kk); ringd(fb, x, y, a * 1.4f, 2, c, kk); break;
    case GARNET: disc(fb, x, y, 20 + (float)lv * 6, c, kk); ringd(fb, x, y, fminf(a * 3.2f, 16 + (float)lv * 9), 3, RGB(255, 120, 100), kk); break;
    case PERIDOT: { float h = fminf(r * 1.4f, 128); beam(fb, x, y, x, fmaxf(y - h, (float)BY), w + 1, c, kk); beam(fb, x, y, x, fminf(y + h, 127), w, RGB(255, 190, 70), kk); break; }
    case TURQUOISE: ringd(fb, x, y, a * 1.7f, 3, c, kk); disc(fb, x, y, 12, c, kk); break;
    case STARSAPH: case SAPPHIRE: for (int i = 0; i < (lv > 1 ? 8 : 6); i++) { static const int8_t D[8][2] = { { 1, 0 }, { -1, 0 }, { 1, 1 }, { -1, 1 }, { 1, -1 }, { -1, -1 }, { 0, 1 }, { 0, -1 } }; beam(fb, x, y, x + (float)D[i][0] * r, y + (float)D[i][1] * r, 3, c, kk); } disc(fb, x, y, 12, 0xFFFF, kk); break;
    case MOONSTONE: { float u = a / 16, s = u * 2; for (int i = -1; i < 2; i += 2) { float px = x + (float)i * s * 60, py = y + 13 * sn(s * 4.7f * (float)i); if (px > -10 && px < 138) { disc(fb, px, py, 11, RGB(150, 200, 255), 24); disc(fb, px, py, 5, 0xFFFF, 32); } } break; }
    case RUBY: disc(fb, x, y, 14 + a * 1.6f, RGB(255, 70, 30), kk); disc(fb, x, y, 8 + a, RGB(255, 200, 80), kk); break;
    case JADE: { float py = fminf(y + a * a * .9f, (float)(BY + BH * C_ - 7)); gem(fb, JADE, (int)a, 1, x, py, lv > 1 ? 1.8f : 1.3f, 6); if (py > BY + BH * C_ - 9) { float v = a * 5; beam(fb, x - v, 122, x + v, 122, 5, c, kk); } break; }
    case PEARL: ringd(fb, x, y, fminf(a * 3, 8 + 15 * (float)(lv > 3 ? 3 : lv > 1 ? 2 : 1)), 3.5f, RGB(255, 220, 240), kk); ringd(fb, x, y, fminf(a * 2, 8 + 12 * (float)lv), 2, RGB(210, 230, 255), kk); break;
    case ROSE: disc(fb, x, y, 18, c, kk); spr(fb, &gems_img, 0, ROSE * 15, 15, 15, x, y, 1 + a * .12f, 1 + a * .12f, kk / 2, 10, 0); break;
    case MALACHITE: for (int i = 0; i < 2 + lv; i++) ringd(fb, x, y, a * 2.7f - (float)i * 6, 2.2f, c, kk); break;
    case TIGER: beam(fb, x - r, y, x + r, y, w + 2, RGB(255, 180, 50), kk); beam(fb, x - r, y, x + r, y, 2, 0xFFFF, kk); break;
    case DIAMOND: beam(fb, x - r, y, x + r, y, w, c, kk); beam(fb, x, y - r, x, y + r, w, c, kk); if (lv > 1) { beam(fb, x - r, y - r, x + r, y + r, 3, RGB(255, 180, 230), kk); beam(fb, x - r, y + r, x + r, y - r, 3, RGB(160, 230, 255), kk); } break;
    case AQUA: { float top = 128 - fminf(a * 7, 15 * (float)(lv + 1)); if (top - 3 > (float)fb->y1) break; uint32_t c1 = spread(scale(0xFFFF, kk)), c2 = spread(scale(RGB(50, 170, 220), kk * 2 / 3)); for (int X = 0; X < 128; X++) { int yy = (int)(top + 2.5f * sn((float)X * .19f + a * .8f)), Y = yy < BY ? BY : yy; if (Y < fb->y0) Y = fb->y0; for (uint16_t *d = fb->p + Y * 128 + X; Y < fb->y1; Y++, d += 128) *d = adds(*d, Y < yy + 2 ? c1 : c2); } break; }
    case AGATE: case TOPAZ: beam(fb, x - r, y - r, x + r, y + r, w, c, kk); beam(fb, x - r, y + r, x + r, y - r, w, c, kk); disc(fb, x, y, 14, RGB(255, 240, 160), kk); break;
    case EMERALD: for (int i = 1; i <= 2 + lv; i++) if (a > (float)i * 2.4f) { float Y = y + (float)(i * C_), v = (float)i * C_ + 6; if (Y < 128) beam(fb, x - v, Y, x + v, Y, 5, c, kk); } break;
    case FIREOPAL: disc(fb, x, y, 14, RGB(255, 130, 40), kk); break;
    case LABRADOR: if (fb->y1 <= BY || fb->y0 > BY + 101) break; for (int X = 0; X < 128; X++) { float h = 30 + 18 * sn((float)X * .07f + a * .3f) + 8 * sn((float)X * .19f - a * .4f), f = 1 - fabsf((float)X - a * 9) / 60; if (f <= 0) continue; uint16_t q2 = mix(RGB(60, 255, 170), RGB(180, 90, 255), (int)(16 + 15 * sn((float)X * .06f + a * .2f))); float up = f * (float)kk * .7f / (h * 1.8f); int Y = fb->y0 > BY ? fb->y0 : BY, Y1 = BY + (int)(h * 1.8f); if (Y1 > fb->y1) Y1 = fb->y1; for (; Y < Y1; Y++) glowp(fb, X, Y, q2, (int)(up * (float)(Y - BY))); } break;
    }
}
static float s_gx[3];
static void hud(const Cv *fb) {
    char b[12]; big(fb, MOTE_FONT_LARGE, 14, 1, g.moves <= 3 && ((int)(s_time * 4) & 1) ? RGB(255, 110, 90) : CREAM, num(b, g.moves)); small(fb, 5, 15, RGB(220, 180, 130), "MOVES");
    int n = 0; for (int k = 0; k < 3; k++) n += g.goal[k].type != 0; float w = 68.0f / (float)(n ? n : 1); for (int k = 0; k < n; k++) { const Goal *o = &g.goal[k]; float x = 30 + w * ((float)k + .5f); s_gx[k] = x; int left = o->need - o->got; static const uint8_t IC[9] = { 0, 0, 12, 0, 29, 25, 0, 24, 0 };
        if (o->type == G_STONE) spr(fb, &mini_img, g.set[o->kind - 1] * 11, 0, 11, 11, x, 7, 1, 1, 32, 0, 0); else if (o->type == G_OPAL) spr(fb, &mini_img, OPAL * 11, 0, 11, 11, x, 7, 1, 1, 32, 0, 0); else if (o->type == G_GREAT) gem_big(fb, g.stop, s_time * 8, x, 7, .24f, 0, 0); else thing(fb, o->type == G_ROCK ? SKIN[g.stop] * 3 + 1 : IC[o->type], x, 7, .8f, 32);
        if (left <= 0) { for (int i = 0; i < 3; i++) { rect(fb, (int)x - 3 + i, 15 + i, 1, 2, RGB(120, 250, 130)); } for (int i = 0; i < 4; i++) rect(fb, (int)x + i, 17 - i, 1, 2, RGB(120, 250, 130)); } else if (o->type == G_GREAT) mid(fb, (int)x, 14, RGB(255, 190, 200), num(b, g.ghp)); else mid(fb, (int)x, 14, CREAM, num(b, left)); }
    const Level *l = &LEVEL[s_lv]; num(b, (int)s_showsc); shade(fb, 125 - (int)strlen(b) * 4, 3, CREAM, b); float f = clampf(s_showsc / (float)l->s3, 0, 1); rect(fb, 99, 12, 26, 4, RGB(20, 10, 30)); rect(fb, 100, 13, (int)(24 * f), 2, RGB(255, 200, 80)); int m = 100 + (int)(24 * (float)l->s2 / (float)l->s3); fb->p[12 * 128 + m] = fb->p[15 * 128 + m] = CREAM; if (s_showsc >= (float)l->s3) star4(fb, 124, 13, 4, RGB(255, 230, 130), 30);
}
static struct { Cell c; float x, y, sx, sy; uint8_t i, lit, top, clay; } s_show[BN * 2]; static int s_nshow;
static void show(const Cell *c, int i, float ox, float oy, float sx, float sy, int lit, int top) { if (c->hole || s_nshow >= BN * 2) return; int n = s_nshow++; s_show[n].c = *c; s_show[n].i = (uint8_t)i; s_show[n].x = cxof(i) + ox; s_show[n].y = cyof(i) + oy; s_show[n].sx = sx; s_show[n].sy = sy; s_show[n].lit = (uint8_t)lit; s_show[n].top = (uint8_t)top; s_show[n].clay = 0; }
static void board_plan(void) {      /* where everything is this time: worked out once, painted by both cores */
    s_nshow = 0; int burst = s_ph == PH_BURST; float fu = s_ph == PH_FALL ? 1 - clampf(s_pt, 0, 1) : 0;
    for (int i = 0; i < BN; i++) { const Cell *c = burst && s_et[i] < 250 && s_tick < (float)s_et[i] ? &s_pv[i] : &g.c[i]; if (c->clay && !c->hole && s_nshow < BN * 2) { int n = s_nshow++; s_show[n].clay = c->clay; s_show[n].x = cxof(i); s_show[n].y = cyof(i); } }
    for (int i = 0; i < BN; i++) {
        float ox = 0, oy = 0, sx = 1, sy = 1; int lit = 0, top = 0; const Cell *c = &g.c[i];
        if (burst && s_et[i] < 250) { if (s_tick < (float)s_et[i]) { c = &s_pv[i]; if (g.burst[i] && s_tick > (float)s_et[i] - 3) lit = 14; } else if (g.burst[i] && s_tick - (float)s_et[i] < 6) { float u = (s_tick - (float)s_et[i]) / 6, s = u < .3f ? 1 + u * .8f : 1.24f * (1 - (u - .3f) / .7f); Cell q; memset(&q, 0, sizeof q); q.kind = g.was[i]; q.pw = g.waspw[i]; if (!c->kind) show(&q, i, 0, 0, s, s, (int)(26 * (1 - u) + 6), 0); } if (c->kind && g.burst[i] && s_tick >= (float)s_et[i]) { float u = clampf((s_tick - (float)s_et[i]) / 7, 0, 1); sx = sy = .4f + 1.0f * u - .4f * u * u * u; lit = (int)(30 * (1 - u)); } }
        if (s_ph == PH_FALL && (g.dx[i] || g.dy[i])) { ox = (float)g.dx[i] * C_ * fu; oy = (float)g.dy[i] * C_ * fu; if (g.dy[i] < 0 && !g.dx[i] && (i < BW || g.c[i - BW].hole)) top = BY + i / BW * C_; }
        else if (s_land[i] > 0) { float u = s_land[i] / .2f, q = sn(u * 6.28f) * .16f * u; sx = 1 + q; sy = 1 - q; oy = q * 6; }
        if ((s_ph == PH_SWAP || s_ph == PH_BACK) && (i == s_a || i == s_b)) { float u = s_ph == PH_SWAP ? s_pt : 1 - s_pt; u = u * u * (3 - 2 * u); int o = i == s_a ? s_b : s_a; ox = (cxof(o) - cxof(i)) * u; oy = (cyof(o) - cyof(i)) * u; if (i == s_a) sx = sy = 1 + .22f * sn(u * 3.14f); }
        if (s_ph == PH_SHUF) { float u = clampf(s_pt, 0, 1), q = sn(u * 3.14f); if (c->kind && !c->lock) { ox = (63.5f - cxof(i)) * q; oy = (74 - cyof(i)) * q; } if (u < .5f) c = &s_pv[i]; }
        if (s_ph == PH_IDLE) { if (s_held && i == s_cur) { sx = sy = 1.12f + .05f * sn(s_time * 9); lit = 5; } else if (s_idle > 7 && (i == s_a || i == s_b) && fmodf(s_idle, 2.4f) < .7f) { float o = sn(s_idle * 22) * 1.3f; ox = i / BW == s_a / BW && s_a / BW == s_b / BW ? o : 0; oy = ox != 0 ? 0 : o; lit = 6; } }
        if (s_st == ST_PLAY && s_ph == PH_READY) { float u = clampf(s_pt * 1.5f - (float)(i % BW + (BH - i / BW)) * .045f, 0, 1); oy = -(1 - u) * (1 - u) * 130; if (u <= 0) continue; }
        show(c, i, ox, oy, sx, sy, lit, top);
    }
}
static HOT(board_band) void board_band(const Cv *fb) {
    land(fb); air(fb); int mud = g.stop == AQUA || g.stop == JADE || g.stop == EMERALD || g.stop == PERIDOT ? 14 : 12;
    for (int n = 0; n < s_nshow; n++) { float x = s_show[n].x, y = s_show[n].y; int i = s_show[n].i; if (s_show[n].clay) { thing(fb, mud + (s_show[n].clay > 1), x, y, 1, 32); continue; } const Cell *c = &s_show[n].c; if (c->blk) { block(fb, c, i); continue; }
        if (c->kind) stone(fb, c, i, x, y, s_show[n].sx, s_show[n].sy, s_show[n].lit, s_show[n].top); if (c->lock) thing(fb, (ICY(g.stop) ? 17 : 15) + c->lock, cxof(i), cyof(i), 1, ICY(g.stop) ? 23 : 32); }
    for (int k = 0; k < 72; k++) if (L[k].on) power_draw(fb, k);
    bits_draw(fb);
}
static void board_top(const Cv *fb) {      /* and what lies over it */
    hud(fb);
    for (int k = 0; k < 20; k++) if (F[k].t > 0) { float u = 1 - F[k].t, s = u * u * (3 - 2 * u), x = F[k].x + (F[k].tx - F[k].x) * s + 14 * sn(u * 3.14f) * (k & 1 ? 1 : -1), y = F[k].y + (F[k].ty - F[k].y) * s; spr(fb, &mini_img, F[k].id * 11, 0, 11, 11, x, y, 1 - u * .3f, 1 - u * .3f, 32, 0, 0); if (rf() < .4f) bit(x, y, 0, 6, 0, .3f, COLS[F[k].id], 0); }
    for (int k = 0; k < 10; k++) if (V[k].c && V[k].t < 1) { char b[10]; mid(fb, (int)V[k].x, (int)(V[k].y - 14 * V[k].t), V[k].c, num(b, V[k].v)); }
    if (s_ph == PH_IDLE || s_ph == PH_BURST || s_ph == PH_FALL) { int x = BX + s_cur % BW * C_, y = BY + s_cur / BW * C_, o = s_held ? 0 : (int)(s_time * 3) & 1; uint16_t c = s_tool == 1 ? RGB(255, 150, 120) : s_tool == 2 ? RGB(130, 240, 255) : s_held ? RGB(255, 214, 90) : 0xFFFF; for (int k = 0; k < 5; k++) for (int q = 0; q < 2; q++) for (int h = 0; h < 2; h++) { int X = q ? x + 14 + o : x - o, Y = h ? y + 14 + o : y - o, a = X + (q ? -k : k), b = Y + (h ? -k : k); if (Y >= 0 && Y < 128 && a >= 0 && a < 128) fb->p[Y * 128 + a] = c; if (b >= 0 && b < 128 && X >= 0 && X < 128) fb->p[b * 128 + X] = c; } }
    if (s_say > 0 && s_words) { float u = s_say > 1 ? (1.3f - s_say) / .3f : 1; int y = 66 - (int)(s_say < .3f ? (.3f - s_say) * 30 : 0); (void)u; big(fb, MOTE_FONT_LARGE, 64, y, RGB(255, 224, 120), s_words); }
    if (s_tray) { frame(fb, 14, 48, 100, 44); static const char *const TN[3] = { "HAMMER", "FREE SWAP", "SHUFFLE" }, *const TW[3] = { "BREAKS ONE THING", "ANY TWO NEIGHBOURS", "MIXES THE BOARD" }; for (int k = 0; k < 3; k++) { char b[6]; int x = 34 + k * 30; if (k == s_sel) { rect(fb, x - 11, 52, 23, 24, RGB(110, 60, 80)); } thing(fb, 30 + k, (float)x, 61, 1.2f, s_sv.tools[k] ? 32 : 10); mid(fb, x, 70, s_sv.tools[k] ? CREAM : RGB(140, 120, 140), num(b, s_sv.tools[k])); } mid(fb, 64, 78, GOLDC, TN[s_sel]); mid(fb, 64, 85, PALE, TW[s_sel]); }
    if (s_tool) mid(fb, 64, 15, GOLDC, s_tool == 1 ? "HIT WHAT? B: PUT BACK" : "HOLD A AND PUSH. B: PUT BACK");
}

/* ------------------------------------------------------------ playing: what happens when */
static void say(const char *w) { s_words = w; s_say = 1.3f; }
static void fly(int i, int id) { for (int k = 0; k < 3; k++) if (g.goal[k].type == G_STONE && g.set[g.goal[k].kind - 1] == id) for (int f = 0; f < 20; f++) if (F[f].t <= 0) { F[f].x = cxof(i); F[f].y = cyof(i); F[f].tx = s_gx[k]; F[f].ty = 7; F[f].t = 1; F[f].id = (uint8_t)id; return; } }
static void event(const Fx *f) {
    float x = cxof(f->at), y = cyof(f->at); static const uint8_t SN[NSTONE] = { S_LINK, S_BURST, S_BEAM, S_LUCK, S_LINK, S_BEAM, S_SKY, S_FIRE, S_ROCK, S_CLAM, S_MAKEOPAL, S_LINK, S_BURST, S_BEAM, S_BEAM, S_SEA, S_BEAM, S_GEODE, S_BEAM, S_FIRE, S_SKY, S_BEAM, S_BEAM, S_BEAM };
    switch (f->type) {
    case FX_POWER: { int id = f->id < NSTONE ? f->id : TOPAZ; sfx(f->id == P_PLUS ? S_BURST : SN[id], f->id == P_PLUS ? .6f : 1); spray(x, y, 14, 70, COLS[id], 30, .7f); if (f->lvl > 1) s_shake = .25f; mote->rumble(f->lvl > 1 ? .5f : .3f, 70); if (id == RUBY || id == FIREOPAL) spray(x, y, 14, 40, RGB(255, 150, 40), -60, .8f); if (id == PERIDOT) for (int i = 0; i < 16; i++) bit(x + rf() * 8 - 4, y, rf() * 30 - 15, -60 - rf() * 90, 120, .9f, rf() < .5f ? COLS[PERIDOT] : RGB(255, 170, 60), 1); break; }
    case FX_SETON: sfx(f->lvl == 9 ? S_MAKEOPAL : S_SETON, 1); spray(x, y, 10, 40, RGB(255, 220, 120), 0, .6f); bit(x, y, 0, 0, 0, .5f, 0xFFFF, 2); break;
    case FX_ROCK: sfx(S_ROCK, f->to ? .6f : .9f); for (int i = 0; i < (f->to ? 4 : 10); i++) bit(x, y, rf() * 80 - 40, -20 - rf() * 50, 190, .6f, RGB(170, 140, 120), 1); break;
    case FX_LOCK: sfx(ICY(g.stop) ? S_ICE : S_SAND, .8f); spray(x, y, 7, 40, ICY(g.stop) ? RGB(210, 240, 255) : RGB(150, 110, 60), 90, .5f); break;
    case FX_CLAM: sfx(S_CLAM, 1); s_land[f->at] = .5f; spray(x, y, 6, 30, RGB(255, 236, 246), -20, .7f); for (int k = 0; k < 3; k++) if (g.goal[k].type == G_PEARL) for (int q = 0; q < 20; q++) if (F[q].t <= 0) { F[q].x = x; F[q].y = y; F[q].tx = s_gx[k]; F[q].ty = 7; F[q].t = 1; F[q].id = PEARL; break; } break;
    case FX_GREAT: sfx(S_GREAT, 1); s_shake = .3f; mote->rumble(.6f, 90); spray(x, y, 9, 60, COLS[g.stop], 60, .7f); if (!f->to) { spray(cxof(27) + 7, cyof(27), 60, 110, COLS[g.stop], 20, 1.4f); sfx(S_REVEAL, 1); say("IT'S FREE!"); } break;
    case FX_GEODE: sfx(S_GEODE, 1); spray(x, y, f->to ? 5 : 16, 50, RGB(190, 110, 250), 60, .7f); break;
    case FX_SAND: sfx(S_SAND, f->id ? .5f : .8f); for (int i = 0; i < 8; i++) bit(cxof(f->to), cyof(f->to), rf() * 50 - 25, -rf() * 30, 80, .6f, g.stop == FIREOPAL ? RGB(255, 140, 40) : RGB(240, 200, 120), 0); break;
    case FX_LINK: if (f->id == FIREOPAL) sfx(S_FIRE, .35f); break;
    case FX_MOVE: floaty(x, y - 6, f->lvl, RGB(110, 240, 240)); say("EXTRA MOVE"); break;
    case FX_CHARGE: sfx(S_LUCK, .5f); break;
    }
}
static void add_live(const Fx *f, float delay) { int k = s_nl; s_nl = (s_nl + 1) % 72; L[k].type = f->type; L[k].at = f->at; L[k].to = f->to; L[k].id = f->id; L[k].lvl = f->lvl; L[k].on = 1; L[k].t = -delay; }
static void show_fx(void) {
    memset(s_et, 255, BN); for (int i = 0; i < BN; i++) if (g.burst[i] && g.burst[i] != 255) s_et[i] = (uint8_t)(g.burst[i] - 1);
    int gt = -1; for (int k = 0; k < g.nfx; k++) { const Fx *f = &g.fx[k]; int at = f->type == FX_PAINT || f->type == FX_CHARGE ? f->to : f->at, late = (f->type == FX_PAINT || f->type == FX_CHARGE) && f->at != f->to ? 6 : 0; if (f->type == FX_ROCK || f->type == FX_LOCK || f->type == FX_GEODE || f->type == FX_SAND || f->type == FX_PAINT || f->type == FX_CHARGE) s_et[at] = (uint8_t)(f->t + late); if (f->type == FX_GREAT && !f->to) gt = f->t; if (f->type == FX_POWER || f->type == FX_LINK || f->type == FX_PAINT || f->type == FX_CHARGE) add_live(f, (float)f->t); }
    if (gt >= 0) for (int i = 0; i < BN; i++) if (s_pv[i].blk == B_GREAT) s_et[i] = (uint8_t)gt;
    s_tick = 0; s_ph = PH_BURST; memset(s_old, 0, BN);
}
static void burst_events(float t0, float t1) {
    for (int k = 0; k < g.nfx; k++) { const Fx *f = &g.fx[k]; if ((float)f->t >= t0 && (float)f->t < t1) event(f); }
    int n = 0, last = 0; for (int i = 0; i < BN; i++) if (g.burst[i] && g.burst[i] != 255 && (float)(g.burst[i] - 1) >= t0 && (float)(g.burst[i] - 1) < t1) { int id = id_of(g.was[i]); spray(cxof(i), cyof(i), 5, 46, COLS[id], 50, .55f); if (rf() < .3f) bit(cxof(i), cyof(i), 0, 0, 0, .35f, 0xFFFF, 2); fly(i, id); n++; last = i; }
    if (n) { int c = g.combo + (int)(t1 / 4) - 1; sfx(S_M0 + (c > 7 ? 7 : c < 0 ? 0 : c), 1); if (n >= 3) floaty(cxof(last), cyof(last), n * 10 * g.combo, RGB(255, 244, 200)); }
}
static int next_wave(void) { if (!rules_wave(&g)) return 0; s_combo = g.combo; show_fx(); return 1; }
static void to_ready(void);
static void end_level(int won) {
    s_won = won; s_ph = PH_DONE; s_pt = 0;
#ifdef MOTE_HOST
    if (s_auto) fprintf(stderr, "level %d.%d %s, score %d, two stars %d, three %d\n", s_lv / 10 + 1, s_lv % 10 + 1, won ? "won" : "lost", (int)g.score, (int)LEVEL[s_lv].s2, (int)LEVEL[s_lv].s3);
#endif
}
static void settle(void) {      /* nothing left to burst and nothing left to fall */
    if (g.waves >= 7) say("DAZZLING!"); else if (g.waves >= 5) say("BRILLIANT!"); else if (g.waves >= 3) say("LOVELY!");
    if (g.over || rules_won(&g)) { memcpy(s_pv, g.c, sizeof s_pv); if (!g.over) { say("ALL FOUND!"); sfx(S_GOAL, 1); } if (rules_finale(&g)) { show_fx(); return; } end_level(1); return; }
    memcpy(s_pv, g.c, sizeof s_pv); if (!s_tolv) rules_turn(&g); s_tolv = 0; for (int k = 0; k < g.nfx; k++) event(&g.fx[k]); g.nfx = 0;
    if (g.moves <= 0) { end_level(0); return; }
    s_ph = PH_IDLE; s_idle = 0; int a, b; if (!rules_hint(&g, &a, &b)) { memcpy(s_pv, g.c, sizeof s_pv); rules_shuffle(&g); s_ph = PH_SHUF; s_pt = 0; say("SHUFFLE"); sfx(S_SEA, .7f); } else { s_a = a; s_b = b; }
}
static void try_swap(int a, int b) { s_a = a; s_b = b; s_held = 0; s_qa = -1; int free_ = s_tool == 2 && g.c[a].kind && g.c[b].kind && !g.c[a].blk && !g.c[b].blk && !g.c[a].lock && !g.c[b].lock; s_ok = free_ ? 2 : rules_can(&g, a, b); s_ph = PH_SWAP; s_pt = 0; sfx(S_SWAP, 1); if (free_) { s_sv.tools[1]--; s_tool = 0; keep(); } }
static void level_start(int lv) {
    uint32_t seed = (uint32_t)(mote->micros() ^ (uint64_t)(lv * 7919)) + 1u;
#ifdef MOTE_HOST
    if (getenv("GEM_SEED")) seed = (uint32_t)atoi(getenv("GEM_SEED"));
#endif
    s_lv = lv; int st = lv / 10; Level lev = LEVEL[lv]; char board[57]; board_of(lv, board); lev.map = board; rules_start(&g, &lev, st, seed); if (s_sv.failon == lv && s_sv.fails >= 3) g.moves += 3; s_st = ST_PLAY; s_ph = PH_READY; s_pt = 0; s_cur = 27; if (g.c[27].hole) s_cur = 28; s_held = s_tool = s_tray = s_tolv = 0; s_qa = -1; s_showsc = 0; s_say = 0; memset(L, 0, sizeof L); memset(F, 0, sizeof F); memset(V, 0, sizeof V); memset(s_land, 0, sizeof s_land); memcpy(s_pv, g.c, sizeof s_pv); board_bg();
}
static void go_stop(int st) { s_from = st; s_st = ST_STOP; s_t = 0; land_load(st); int n = s_sv.next - st * 10; s_sel = n > 9 ? 9 : n < 0 ? 0 : n; music_place(st); }
static void card(int lv) { s_lv = lv; s_st = ST_CARD; s_t = 0; char m[57]; board_of(lv, m); land_load(lv / 10); s_tip = -1; static const char *const HAS[NTIP] = { 0, 0, "rRQbBhH", "cCx", "s", "g", "lLx", "j", "o", "hH", "G", 0 }; for (int k = 0; k < NTIP && s_tip < 0; k++) { if (s_sv.tips >> k & 1) continue; int y = k == T_SWAP ? 1 : k == T_FOUR ? lv >= 1 : k == T_TOOLS ? lv >= 5 : 0; if (HAS[k]) for (const char *q = HAS[k]; *q; q++) if (strchr(m, *q)) y = 1; if (k == T_OPAL && lv >= 4) y = 1; if (k == T_BOULDER) for (int i = 0; i < 3; i++) y |= LEVEL[lv].goal[i][0] == G_BOULDER; if (y) s_tip = k; } if (s_tip >= 0) { s_sv.tips |= (uint16_t)(1 << s_tip); } }
static void reveal(int id, int after) { s_reveal = id; s_after = after; s_st = ST_REVEAL; s_t = 0; sfx(S_REVEAL, 1); }
static void go_map(int travel) { s_st = ST_MAP; s_t = 0; s_mapst = stop_of(s_sv.next); s_go = -1; if (travel && s_mapst > 0) { s_mapst--; s_go = 0; sfx(S_TRAVEL, 1); } s_camx = (float)STOPXY[s_mapst][0]; s_camy = (float)STOPXY[s_mapst][1]; }
static void won(void) {
    s_st = ST_WIN; s_t = 0; const Level *l = &LEVEL[s_lv]; s_stars = g.score >= (int32_t)l->s3 ? 3 : g.score >= (int32_t)l->s2 ? 2 : 1; s_got = -1; int was = s_sv.star[s_lv]; if (s_stars > was) s_sv.star[s_lv] = (uint8_t)s_stars; if (s_stars == 3 && was < 3) { s_got = s_lv % 3; if (s_sv.tools[s_got] < 9) s_sv.tools[s_got]++; }
    if (s_lv == s_sv.next && s_sv.next < NLEVEL) { s_sv.next++; s_page = 1; } else s_page = 0; s_sv.fails = 0; keep(); land_load(s_lv / 10); sfx(S_WIN, 1);
}
static void after_win(void) {
    int n = stars_all(); for (int k = 0; k < 3; k++) if (n >= 150 * (k + 1) && !(s_sv.rare >> k & 1)) { s_sv.rare |= (uint8_t)(1 << k); keep(); reveal(NSTOP + k, s_page && s_lv % 10 == 9 ? 2 : 0); return; }
    if (s_page && s_lv % 10 == 9) { reveal(s_lv / 10, 1); return; } go_stop(s_lv / 10);
}
static void play_update(const MoteInput *in, float dt) {
    s_showsc += ((float)g.score - s_showsc) * clampf(dt * 6, 0, 1); if (s_showsc > (float)g.score - 1) s_showsc = (float)g.score; if (s_say > 0) s_say -= dt; if (s_shake > 0) s_shake -= dt; for (int i = 0; i < BN; i++) if (s_land[i] > 0) s_land[i] -= dt; for (int k = 0; k < 20; k++) if (F[k].t > 0) F[k].t -= dt * 1.7f; for (int k = 0; k < 10; k++) if (V[k].c) V[k].t += dt * 1.2f;
    float sp = g.over && mote_pressed(in, MOTE_BTN_A) ? 3 : 1; for (int k = 0; k < 72; k++) if (L[k].on && (L[k].t += dt * 30 * sp) > 24) L[k].on = 0;
    if (s_tray) { if (mote_just_pressed(in, MOTE_BTN_LEFT)) { s_sel = (s_sel + 2) % 3; sfx(S_MOVE, 1); } if (mote_just_pressed(in, MOTE_BTN_RIGHT)) { s_sel = (s_sel + 1) % 3; sfx(S_MOVE, 1); } if (mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_RB)) s_tray = 0; else if (mote_just_pressed(in, MOTE_BTN_A)) { if (!s_sv.tools[s_sel]) sfx(S_NO, 1); else { s_tray = 0; if (s_sel == 2) { s_sv.tools[2]--; keep(); memcpy(s_pv, g.c, sizeof s_pv); rules_shuffle(&g); s_ph = PH_SHUF; s_pt = 0; sfx(S_SEA, .7f); } else { s_tool = s_sel + 1; sfx(S_OK, 1); } } } return; }
    if (mote_just_pressed(in, MOTE_BTN_MENU) && s_ph != PH_READY) { s_back = s_st; s_st = ST_PAUSE; s_psel = 0; sfx(S_OK, 1); return; }
    int d = -1; static const uint8_t DB[4] = { MOTE_BTN_LEFT, MOTE_BTN_RIGHT, MOTE_BTN_UP, MOTE_BTN_DOWN }; int any = 0; for (int k = 0; k < 4; k++) { if (mote_just_pressed(in, DB[k])) { d = k; s_rep = .26f; } else if (mote_pressed(in, DB[k])) { any = 1; if (d < 0 && s_rep <= 0 && !s_held) { d = k; s_rep = .09f; } } } if (any) s_rep -= dt;
    int busy = s_ph != PH_IDLE, canq = !g.over && s_ph != PH_DONE && s_ph != PH_READY && s_ph != PH_SHUF;
    if (canq) {
        if (mote_just_pressed(in, MOTE_BTN_B)) { s_held = 0; s_tool = 0; s_qa = -1; }
        if (mote_just_pressed(in, MOTE_BTN_RB) && !busy) { s_tray = 1; s_sel = 0; s_held = 0; sfx(S_OK, 1); return; }
        if (mote_just_pressed(in, MOTE_BTN_A)) { if (s_tool == 1) { if (!busy) { memcpy(s_pv, g.c, sizeof s_pv); if (rules_smash(&g, s_cur)) { s_sv.tools[0]--; keep(); s_tool = 0; s_tolv = 1; show_fx(); return; } sfx(S_NO, 1); } } else { s_held = !s_held; if (s_held) sfx(S_PICK, 1); } }
        if (d >= 0) { s_idle = 0; int x = s_cur % BW + (d == 1) - (d == 0), y = s_cur / BW + (d == 3) - (d == 2); if (x >= 0 && y >= 0 && x < BW && y < BH) { int n = y * BW + x; if (s_held) { if (busy) { s_qa = s_cur; s_qb = n; s_held = 0; } else { int o = s_cur; s_cur = n; try_swap(o, n); return; } } else { s_cur = n; sfx(S_MOVE, 1); } } }
    }
    switch (s_ph) {
    case PH_READY: s_pt += dt; if (s_pt > 1.15f) { s_ph = PH_IDLE; s_idle = 0; int a, b; if (rules_hint(&g, &a, &b)) { s_a = a; s_b = b; } } break;
    case PH_IDLE: s_idle += dt; if (s_qa >= 0) { int a = s_qa, b = s_qb; s_qa = -1; if (rules_can(&g, a, b)) { s_cur = b; try_swap(a, b); } } else if (s_auto && s_idle > (s_auto > 1 ? .3f : .05f)) { int a, b; if (rules_hint(&g, &a, &b)) { s_cur = b; try_swap(a, b); } } break;
    case PH_SWAP: s_pt += dt / .15f; if (s_pt >= 1) { if (!s_ok) { s_ph = PH_BACK; s_pt = 0; sfx(S_NO, 1); break; } memcpy(s_pv, g.c, sizeof s_pv); Cell *p = &s_pv[s_a], *q = &s_pv[s_b]; uint8_t k = p->kind, w = p->pw, ag = p->age; p->kind = q->kind; p->pw = q->pw; p->age = q->age; q->kind = k; q->pw = w; q->age = ag; rules_swap(&g, s_a, s_b); if (s_ok == 2) g.moves++; if (!next_wave()) { s_tolv = s_ok == 2; settle(); } } break;
    case PH_BACK: s_pt += dt / .15f; if (s_pt >= 1) { s_ph = PH_IDLE; s_idle = 0; rules_hint(&g, &s_a, &s_b); } break;
    case PH_BURST: { float t0 = s_tick; s_tick += dt * 30 * sp; burst_events(t0, s_tick); if (s_tick > (float)g.len + 6) { s_ph = PH_FALL; s_pt = 1; s_fallv = 7; memset(s_went, 0, BN); } break; }
    case PH_FALL: s_pt += dt * s_fallv * sp; if (s_pt >= 1) { memcpy(s_went, g.dy, BN); if (rules_fall(&g)) { int n = 0; for (int i = 0; i < BN; i++) { if (s_went[i] && !g.dy[i] && !g.dx[i] && g.c[i].kind) { s_land[i] = .2f; n++; } if (g.burst[i] == 255) { g.burst[i] = 0; sfx(S_LUCK, 1); spray(cxof(i), cyof(i) + 4, 20, 70, COLS[JADE], 0, .8f); } } if (n) sfx(S_LAND, 1); s_pt = s_pt - 1 > .5f ? .5f : s_pt - 1; s_fallv = s_fallv < 19 ? s_fallv + 3 : 19; } else { for (int i = 0; i < BN; i++) if (s_went[i] && g.c[i].kind) s_land[i] = .2f; memcpy(s_pv, g.c, sizeof s_pv); if (!next_wave()) settle(); } } break;
    case PH_SHUF: s_pt += dt * 1.3f; if (s_pt >= 1) { s_ph = PH_IDLE; s_idle = 0; rules_hint(&g, &s_a, &s_b); } break;
    case PH_DONE: s_pt += dt; if (s_pt > (s_won ? .9f : .6f)) { if (s_won) won(); else { s_st = ST_LOSE; s_t = 0; s_psel = 0; if (s_sv.failon != s_lv) { s_sv.failon = (uint8_t)s_lv; s_sv.fails = 0; } s_sv.fails++; s_got = -1; if (s_sv.fails == 2 && s_sv.tools[0] < 9) { s_sv.tools[0]++; s_got = 0; } keep(); sfx(S_LOSE, 1); } } break;
    }
}

/* ------------------------------------------------------------ everywhere else */
static int pressA(const MoteInput *in) { return mote_just_pressed(in, MOTE_BTN_A) || (s_auto && s_st != ST_CAB && s_st != ST_PAUSE && s_t > (s_auto > 1 ? 2.2f : 1.5f)); }
static void step(float dt) {
    if (dt > .05f) dt = .05f; const MoteInput *in = mote->input(); s_time += dt; s_t += dt; sfx_tick(dt); bits_tick(dt); s_mgo = !s_sv.quiet; int L_ = mote_just_pressed(in, MOTE_BTN_LEFT), R_ = mote_just_pressed(in, MOTE_BTN_RIGHT), U_ = mote_just_pressed(in, MOTE_BTN_UP), D_ = mote_just_pressed(in, MOTE_BTN_DOWN), B_ = mote_just_pressed(in, MOTE_BTN_B);
    switch (s_st) {
    case ST_TITLE: if (pressA(in) && s_t > .3f) { sfx(S_OK, 1); s_page = 0; if (s_sv.next == 0 && !s_sv.arrived) { s_st = ST_STORY; s_t = 0; } else go_map(0); } break;
    case ST_STORY: if (pressA(in) && s_t > .4f) { sfx(S_OK, 1); s_t = 0; if (++s_page > 2) { s_sv.arrived = 1; keep(); s_st = ST_ARRIVE; s_mapst = 0; land_load(0); music_place(0); } } break;
    case ST_MAP: {
        if (s_go >= 0) { int a = LEGAT[s_mapst], b = LEGAT[s_mapst + 1]; float p = s_go; s_go += dt * fmaxf(26, (float)(b - a) / 4.5f) * (mote_pressed(in, MOTE_BTN_A) ? 2.5f : 1); (void)p; int i = a + (int)s_go; if (i >= b - 1) { s_go = -1; s_mapst++; s_sv.arrived = (uint8_t)(s_mapst + 1); keep(); s_st = ST_ARRIVE; s_t = 0; land_load(s_mapst); music_place(s_mapst); sfx(S_GOAL, 1); break; } s_camx += ((float)LEG[i][0] - s_camx) * clampf(dt * 5, 0, 1); s_camy += ((float)LEG[i][1] - s_camy) * clampf(dt * 5, 0, 1); break; }
        int far = stop_of(s_sv.next); if ((R_ || U_) && s_mapst < far) { s_mapst++; sfx(S_MOVE, 1); } if ((L_ || D_) && s_mapst > 0) { s_mapst--; sfx(S_MOVE, 1); } s_camx += ((float)STOPXY[s_mapst][0] - s_camx) * clampf(dt * 6, 0, 1); s_camy += ((float)STOPXY[s_mapst][1] - s_camy) * clampf(dt * 6, 0, 1);
        if (pressA(in)) { sfx(S_OK, 1); go_stop(s_mapst); } else if (B_ || mote_just_pressed(in, MOTE_BTN_LB) || mote_just_pressed(in, MOTE_BTN_RB)) { sfx(S_OK, 1); s_st = ST_CAB; s_t = 0; s_sel = s_mapst; s_page = 0; } break; }
    case ST_ARRIVE: if (pressA(in) && s_t > .8f) { sfx(S_OK, 1); go_stop(s_mapst); } break;
    case ST_STOP: { int far = s_sv.next - s_from * 10; if (far > 9) far = 9; if ((R_ || U_) && s_sel < far) { s_sel++; sfx(S_MOVE, 1); } if ((L_ || D_) && s_sel > 0) { s_sel--; sfx(S_MOVE, 1); } if (pressA(in)) { sfx(S_OK, 1); card(s_from * 10 + s_sel); } else if (B_) { sfx(S_MOVE, 1); s_mapst = s_from; s_st = ST_MAP; s_go = -1; s_camx = (float)STOPXY[s_mapst][0]; s_camy = (float)STOPXY[s_mapst][1]; } break; }
    case ST_CARD: if (pressA(in) && s_t > .25f) { sfx(S_OK, 1); level_start(s_lv); } else if (B_) go_stop(s_lv / 10); break;
    case ST_PLAY: play_update(in, dt); break;
    case ST_WIN: { for (int k = 0; k < s_stars; k++) { float t = .5f + (float)k * .4f; if (s_t >= t && s_t - dt < t) { sfx(S_STAR0 + k, 1); spray(38 + (float)k * 26, 46, 26, 80, RGB(255, 210, 90), 60, .9f); mote->rumble(.3f, 50); } } if (pressA(in) && s_t > .9f) { sfx(S_OK, 1); after_win(); } break; }
    case ST_LOSE: if (U_ || D_) { s_psel ^= 1; sfx(S_MOVE, 1); } if (pressA(in) && s_t > .4f) { sfx(S_OK, 1); if (s_psel) go_stop(s_lv / 10); else level_start(s_lv); } break;
    case ST_REVEAL: if (rf() < .5f) bit(64 + (rf() - .5f) * 90, 52 + (rf() - .5f) * 70, 0, -6, 0, .8f, mix(COLS[s_reveal], 0xFFFF, 14), rf() < .25f ? 2 : 0); if (pressA(in) && s_t > 1.4f) { sfx(S_OK, 1); if (s_after == 2) reveal(s_lv / 10, 1); else if (s_after == 1) { if (s_sv.next >= NLEVEL) { s_st = ST_END; s_t = 0; } else go_map(1); } else if (s_after == 3) { s_st = ST_CAB; } else go_stop(s_lv / 10); } break;
    case ST_CAB: { int o = s_sel; if (R_) s_sel = (s_sel + 1) % 24; if (L_) s_sel = (s_sel + 23) % 24; if (D_) s_sel = (s_sel + 8) % 24; if (U_) s_sel = (s_sel + 16) % 24; if (o != s_sel) sfx(S_MOVE, 1); if (pressA(in)) { if (owned(s_sel)) reveal(s_sel, 3); else sfx(S_NO, 1); } else if (B_ || mote_just_pressed(in, MOTE_BTN_LB) || mote_just_pressed(in, MOTE_BTN_RB)) { s_st = ST_MAP; sfx(S_MOVE, 1); } break; }
    case ST_PAUSE: if (U_) { s_psel = (s_psel + 3) % 4; sfx(S_MOVE, 1); } if (D_) { s_psel = (s_psel + 1) % 4; sfx(S_MOVE, 1); } if (B_ || mote_just_pressed(in, MOTE_BTN_MENU)) s_st = ST_PLAY; else if (pressA(in)) { sfx(S_OK, 1); if (s_psel == 0) s_st = ST_PLAY; else if (s_psel == 1) { s_sv.quiet ^= 1; keep(); } else if (s_psel == 2) level_start(s_lv); else go_stop(s_lv / 10); } break;
    case ST_END: if (rf() < .4f) { float x = 14 + rf() * 100, y = 20 + rf() * 40; int c = (int)(rf() * 23.9f); spray(x, y, 14, 50, COLS[c], 30, 1.2f); if (rf() < .3f) sfx(S_M0 + (int)(rf() * 7.9f), .4f); } if (pressA(in) && s_t > 2) { s_st = ST_CAB; s_sel = 0; s_t = 0; } break;
    }
}
/* before a picture is painted: unpack what it shows, and move the weather */
static void ready(void) {
    int b = -1; switch (s_st) {
    case ST_TITLE: world_at(330 + 90 * sn(s_time * .06f), 110 + 60 * sn(s_time * .043f)); break;
    case ST_MAP: world_at(clampf(s_camx - 64, 0, world_W - 128), clampf(s_camy - 60, 0, world_H - 128)); break;
    case ST_STORY: { static const uint8_t PG[3] = { 0, 6, 16 }; int k = 100 + s_page; if (s_bgfor != k) { land_load(PG[s_page]); s_bgfor = k; for (int i = 0; i < 128 * 128; i++) s_bg[i] = mix(s_bg[i], RGB(30, 14, 34), 8); } break; }
    case ST_END: land_load(20); break; case ST_ARRIVE: air_tick(s_mapst, 1); break; case ST_STOP: air_tick(s_from, 1); b = s_from; break; case ST_CARD: case ST_WIN: air_tick(s_lv / 10, 1); b = s_lv / 10; break;
    case ST_PLAY: case ST_LOSE: case ST_PAUSE: air_tick(g.stop, .7f); b = g.stop; board_plan(); break; case ST_REVEAL: b = s_reveal; break;
    }
    if (s_st != ST_TITLE) art_game(s_st == ST_STORY || s_st == ST_MAP || s_st == ST_ARRIVE ? 1 : 9); if (b >= 0) art_big(b);
}
static void token(const Cv *fb, float x, float y, int id, int state, float s) {      /* 0 not yet, 1 been, 2 here */
    float r = 7 * s; for (int j = -(int)r - 1; j <= (int)r + 1; j++) for (int i = -(int)r - 1; i <= (int)r + 1; i++) { float d = sqrtf((float)(i * i + j * j)); int X = (int)x + i, Y = (int)y + j; if (d > r + .4f || (unsigned)X > 127 || (unsigned)Y > 127) continue; fb->p[Y * 128 + X] = d > r - .6f ? RGB(44, 22, 34) : d > r - 2 ? (state ? (i + j < 0 ? RGB(255, 226, 140) : RGB(196, 126, 50)) : RGB(130, 134, 156)) : state ? RGB(50, 26, 50) : RGB(56, 56, 80); }
    if (state) spr(fb, &mini_img, id * 11, 0, 11, 11, x + .5f, y + .5f, s * .95f, s * .95f, 32, 0, 0); else mid(fb, (int)x + 1, (int)y - 2, RGB(176, 180, 200), "?");
}
static void g_update(float dt) { step(dt); ready(); }
static NOINL void map_draw(const Cv *fb) {
    int x0 = s_wx, y0 = s_wy; 
    int far = s_go >= 0 ? LEGAT[s_mapst] + (int)s_go : LEGAT[stop_of(s_sv.next)], n = (int)(sizeof LEG / sizeof LEG[0]);
    for (int k = 0; k < n; k++) { int X = LEG[k][0] - x0, Y = LEG[k][1] - y0; if (X < 1 || Y < 1 || X > 125 || Y > 125) continue; if (k % 3 == 2) continue; if (k < far) { rect(fb, X - 1, Y, 3, 2, RGB(36, 28, 56)); } } 
    for (int k = 0; k < n; k++) { int X = LEG[k][0] - x0, Y = LEG[k][1] - y0; if (X < 1 || Y < 1 || X > 125 || Y > 125) continue; if (k < far) { if (k % 3 != 2) rect(fb, X, Y, 2, 1, (k + (int)(s_time * 10)) % 24 < 3 && s_go < 0 ? 0xFFFF : RGB(255, 232, 170)); } else if (k % 3 == 0) fb->p[Y * 128 + X] = RGB(160, 180, 205); }
    for (int k = 0; k < 5; k++) { float cx = fmodf((float)(k * 211) + s_time * (3 + (float)k), world_W + 80) - 40 - (float)x0, cy = (float)(40 + k * 61 % 280) - (float)y0; if (cx < -30 || cx > 158 || cy < -14 || cy > 142) continue; static const int8_t B[5][3] = { { -13, 1, 6 }, { -5, -2, 8 }, { 5, -1, 7 }, { 13, 2, 5 }, { 1, 3, 6 } }; for (int p = 0; p < 2; p++) for (int j = -10; j < 10; j++) for (int i = -20; i < 20; i++) { int in = 0; for (int q = 0; q < 5; q++) { int a = i - B[q][0], b = (j - B[q][1]) * 3 / 2; in |= a * a + b * b < B[q][2] * B[q][2]; } int X = (int)cx + i + (p ? 0 : 6), Y = (int)cy + j + (p ? 0 : 14); if (in && (unsigned)X < 128 && (unsigned)Y < 128) fb->p[Y * 128 + X] = mix(fb->p[Y * 128 + X], p ? 0xFFFF : RGB(10, 20, 50), p ? 13 : 6); } }
    int top = stop_of(s_sv.next); if (s_go >= 0) top = s_mapst; for (int k = 0; k < NSTOP; k++) { float X = (float)(STOPXY[k][0] - x0), Y = (float)(STOPXY[k][1] - y0); if (X < -12 || Y < -12 || X > 140 || Y > 140 || k == s_mapst) continue; token(fb, X, Y, k, k <= top, .86f); }
    if (s_go >= 0) { int i = LEGAT[s_mapst] + (int)s_go; float X = (float)(LEG[i][0] - x0), Y = (float)(LEG[i][1] - y0) + sn(s_time * 6); token(fb, (float)(STOPXY[s_mapst][0] - x0), (float)(STOPXY[s_mapst][1] - y0), s_mapst, 1, .86f); int j = i + 4 < n ? i + 4 : n - 1, l = LEG[j][0] < LEG[i][0] ? -1 : 1; for (int q = -5; q <= 5; q++) { int h = 5 - (q < 0 ? -q : q) / 2; (void)h; int xx = (int)X + q; for (int w = 0; w < 3 - (q < -3 || q > 3); w++) if ((unsigned)xx < 128 && (unsigned)((int)Y + w) < 128) fb->p[((int)Y + w) * 128 + xx] = w == 0 ? RGB(214, 130, 70) : RGB(120, 62, 40); } for (int h = 0; h < 10; h++) for (int q = 0; q <= (9 - h) * 3 / 5 + 1; q++) { int xx = (int)X + q * l, yy = (int)Y - 1 - h; if ((unsigned)xx < 128 && (unsigned)yy < 128) fb->p[yy * 128 + xx] = q ? RGB(255, 246, 226) : RGB(90, 50, 40); if (q && q < 4 && (unsigned)((int)X - q * l) < 128 && (unsigned)yy < 128 && h < 7 && q <= (7 - h) / 2) fb->p[yy * 128 + (int)X - q * l] = RGB(226, 206, 196); } return; }
    float X = (float)(STOPXY[s_mapst][0] - x0), Y = (float)(STOPXY[s_mapst][1] - y0); disc(fb, X, Y, 17, RGB(255, 220, 130), 13 + (int)(5 * sn(s_time * 3))); token(fb, X, Y, s_mapst, 1, 1.3f + .06f * sn(s_time * 3)); int ay = (int)(Y - 16 + 1.5f * sn(s_time * 5)); for (int j = 0; j < 4; j++) rect(fb, (int)X - 3 + j, ay + j, 7 - 2 * j, 1, 0xFFFF);
    veil(fb, 0, 0, 128, 12, RGB(24, 12, 34), 27); rect(fb, 0, 12, 128, 1, RGB(220, 170, 84)); veil(fb, 0, 109, 128, 19, RGB(24, 12, 34), 27); rect(fb, 0, 108, 128, 1, RGB(220, 170, 84)); char b[24], c[8]; strcpy(b, num(c, stars_all())); thing(fb, 33, 7, 6, .6f, 32); small(fb, 13, 3, CREAM, b); strcpy(b, "B: CABINET"); small(fb, 86, 3, PALE, b); mid(fb, 64, 111, GOLDC, PLACE[s_mapst].name); int d = s_sv.next - s_mapst * 10; if (d > 10) d = 10; strcpy(b, num(c, d)); strcat(b, " OF 10 DONE"); mid(fb, 64, 120, CREAM, b);
}
static NOINL void stop_draw(const Cv *fb) {
    int far = s_sv.next - s_from * 10; 
    for (int k = 0; k < 10; k++) { float x = NODE[s_from][k][0], y = NODE[s_from][k][1], s = .62f + (y - 66) * .008f; int st = k < far ? 1 : k == far ? 2 : 0, on = k == s_sel; if (st == 2) disc(fb, x, y, 13, RGB(255, 230, 140), 14 + (int)(8 * sn(s_time * 4))); float q = on ? s * 1.25f : s; float r = 7.2f * q; if (k == 9 && st) { gem_big(fb, s_from, s_time * 6, x, y - 4, .34f * (on ? 1.2f : 1), 0, 0); } else { for (int j = -(int)r - 1; j <= (int)r + 1; j++) for (int i = -(int)r - 1; i <= (int)r + 1; i++) { float d = sqrtf((float)(i * i) + (float)(j * j) * 1.5f); int X = (int)x + i, Y = (int)y + j; if (d > r || (unsigned)X > 127 || (unsigned)Y > 127) continue; uint16_t c = COLS[s_from]; fb->p[Y * 128 + X] = d > r - 1.2f ? RGB(40, 20, 34) : st ? (j < 0 ? mix(c, 0xFFFF, 14) : mix(c, 0, 4)) : j < 0 ? RGB(150, 146, 160) : RGB(110, 106, 126); } char b[4]; int n = k + 1; num(b, n); small(fb, (int)x - (n > 9 ? 4 : 1), (int)y - 2, st ? RGB(50, 20, 40) : RGB(70, 66, 90), b); }
        int z = s_sv.star[s_from * 10 + k]; for (int i = 0; i < z; i++) { int X = (int)x - 4 + i * 4, Y = (int)(y + r * .8f) + 1; rect(fb, X - 1, Y - 1, 3, 3, RGB(60, 26, 20)); rect(fb, X, Y - 1, 1, 3, RGB(255, 214, 90)); rect(fb, X - 1, Y, 3, 1, RGB(255, 214, 90)); fb->p[Y * 128 + X] = 0xFFFF; }
        if (on) { int ay = (int)(y - r - 7 + 1.5f * sn(s_time * 5)); if (k == 9 && st) ay -= 8; for (int j = 0; j < 4; j++) { rect(fb, (int)x - 4 + j, ay + j, 9 - 2 * j, 1, RGB(60, 20, 40)); } for (int j = 0; j < 3; j++) rect(fb, (int)x - 2 + j, ay + j, 5 - 2 * j, 1, 0xFFFF); } }
    mid(fb, 64, 3, GOLDC, PLACE[s_from].name); mid(fb, 64, 10, CREAM, PLACE[s_from].land); veil(fb, 0, 119, 128, 9, RGB(24, 12, 34), 22); mid(fb, 64, 121, CREAM, s_sel == 9 ? "THE GREAT STONE" : "A: PLAY   B: THE MAP");
}
static NOINL void goal_line(const Cv *fb, int y) {
    const Level *l = &LEVEL[s_lv]; int n = 0; for (int k = 0; k < 3; k++) n += l->goal[k][0] != 0; static const char *const GN[9] = { "", "", "ALL THE CLAY", "ALL THE ROCK", "BOULDERS DOWN", "ALL THE SAND", "THE GREAT STONE", "PEARLS", "BLACK OPALS" }; static const uint8_t IC[9] = { 0, 0, 12, 0, 29, 25, 0, 24, 0 }; int st = s_lv / 10; y += (3 - n) * 6;
    for (int k = 0; k < n; k++, y += 13) { int t = l->goal[k][0], q = l->goal[k][2]; char b[32], c[8]; b[0] = 0; if (t == G_STONE || t == G_BOULDER || t == G_PEARL || t == G_OPAL) { strcpy(b, num(c, q)); strcat(b, " "); } int id = t == G_STONE ? SETS[st][l->goal[k][1] - 1] : OPAL; strcat(b, t == G_STONE ? STONE[id].name : GN[t]); if (t == G_STONE || t == G_OPAL) gem(fb, id, (int)(s_time * 9), 0, 22, (float)y + 3, 1, 0); else if (t == G_GREAT) gem_big(fb, st, s_time * 8, 22, (float)y + 3, .28f, 0, 0); else thing(fb, t == G_ROCK ? SKIN[st] * 3 + 1 : IC[t], 22, (float)y + 3, 1, 32); shade(fb, 34, y, CREAM, b); }
}
static NOINL void card_draw(const Cv *fb) { frame(fb, 0, 14, 128, 104); char b[24], c[8]; strcpy(b, "LEVEL "); strcat(b, num(c, s_lv + 1)); big(fb, MOTE_FONT_MED, 64, 18, RGB(255, 226, 150), b); goal_line(fb, 36); strcpy(b, num(c, LEVEL[s_lv].moves)); strcat(b, " MOVES"); mid(fb, 64, 77, RGB(140, 230, 240), b); if (s_tip >= 0) para(fb, 87, 7, RGB(255, 214, 160), TIP[s_tip]); else { for (int k = 0; k < 3; k++) thing(fb, k < s_sv.star[s_lv] ? 33 : 34, 48 + (float)k * 16, 93, 1, 32); } mid(fb, 64, 110, PALE, "A: BEGIN"); }
static NOINL void win_draw(const Cv *fb) {
    big(fb, MOTE_FONT_LARGE, 64, 8, RGB(255, 232, 140), "WELL DONE"); for (int k = 0; k < 3; k++) { float t = s_t - .5f - (float)k * .4f, x = 38 + (float)k * 26, y = k == 1 ? 43 : 47; thing(fb, 34, x, y, 1.6f, 32); if (k < s_stars && t > 0) { float s = t < .25f ? 3.4f - t * 6.4f : 1.8f + .08f * sn(s_time * 3 + (float)k); thing(fb, 33, x, y, s, 32); } }
    char b[28], c[10]; veil(fb, 0, 66, 128, 38, RGB(24, 12, 34), 20); strcpy(b, "SCORE "); strcat(b, num(c, (int)((float)g.score * clampf(s_t / 1.4f, 0, 1)))); mid(fb, 64, 70, CREAM, b); if (s_stars < 3) { strcpy(b, "THREE STARS AT "); strcat(b, num(c, (int)LEVEL[s_lv].s3)); mid(fb, 64, 80, PALE, b); } else mid(fb, 64, 80, GOLDC, "THREE STARS!"); if (s_got >= 0 && s_t > 1.6f) { static const char *const TN[3] = { "A HAMMER FOR YOUR BAG", "A FREE SWAP FOR YOUR BAG", "A SHUFFLE FOR YOUR BAG" }; thing(fb, 30 + s_got, 10, 94, 1, 32); mid(fb, 68, 91, RGB(170, 250, 180), TN[s_got]); } bits_draw(fb); if (s_t > .9f) mid(fb, 64, 119, CREAM, "A: GO ON");
}
static NOINL void lose_draw(const Cv *fb) { board_top(fb); veil(fb, 0, 0, 128, 128, RGB(20, 8, 30), (int)(20 * clampf(s_t * 2, 0, 1))); frame(fb, 8, 26, 112, 80); big(fb, MOTE_FONT_MED, 64, 32, RGB(255, 200, 170), "OUT OF MOVES"); int y = 48; for (int k = 0; k < 3; k++) if (g.goal[k].type && g.goal[k].got < g.goal[k].need) { static const char *const GN[9] = { "", "", "CLAY LEFT: ", "ROCK LEFT: ", "BOULDERS LEFT: ", "SAND LEFT: ", "HITS LEFT: ", "PEARLS LEFT: ", "OPALS LEFT: " }; char b[32], c[8]; if (g.goal[k].type == G_STONE) { strcpy(b, STONE[g.set[g.goal[k].kind - 1]].name); strcat(b, " LEFT: "); } else strcpy(b, GN[g.goal[k].type]); strcat(b, num(c, g.goal[k].type == G_GREAT ? g.ghp : g.goal[k].need - g.goal[k].got)); mid(fb, 64, y, CREAM, b); y += 8; } if (s_got == 0) mid(fb, 64, 73, RGB(170, 250, 180), "HERE, TAKE A HAMMER (RB)"); else if (s_sv.fails >= 3) mid(fb, 64, 73, RGB(170, 250, 180), "3 MORE MOVES NEXT TIME"); static const char *const M[2] = { "TRY AGAIN", "LEAVE" }; for (int k = 0; k < 2; k++) big(fb, MOTE_FONT_MED, 64, 80 + k * 12, k == s_psel ? RGB(255, 216, 110) : RGB(150, 130, 160), M[k]); }
static void reveal_band(const Cv *fb) {
    int id = s_reveal; for (int y = fb->y0; y < fb->y1; y++) { uint16_t c = mix(RGB(30, 12, 46), RGB(8, 4, 22), y / 4); for (int x = 0; x < 128; x++) fb->p[y * 128 + x] = c; } rays(fb, 64, 44, s_time * .4f, COLS[id], 9, 84); disc(fb, 64, 44, 46, COLS[id], 14); float u = clampf(s_t / 1.1f, 0, 1), s = u < 1 ? u * (1 + .5f * sn(u * 3.14f)) : 1 + .02f * sn(s_time * 2); gem_big(fb, id, s_time * 7, 64, 44 + 2 * sn(s_time * 1.4f), s * 1.18f, (int)(24 * (1 - u)), 0); bits_draw(fb);
}
static NOINL void reveal_draw(const Cv *fb) {
    int id = s_reveal; if (s_t < 1) return;
    int f = (int)(s_time * 1.5f) & 3; star4(fb, 52 + (float)(f * 9), 28 + (float)((f * 13) % 24), 7, 0xFFFF, (int)(30 * fabsf(sn(s_time * 4.7f)))); veil(fb, 0, 77, 128, 51, RGB(16, 6, 28), 18); big(fb, MOTE_FONT_MED, 64, 1, RGB(255, 232, 170), STONE[id].name); int n = para(fb, 80, 7, CREAM, STONE[id].fact); para(fb, 83 + n * 7, 7, mix(COLS[id], 0xFFFF, 14), STONE[id].power);
}
static NOINL void cab_draw(const Cv *fb) {
    for (int y = 60; y < 128; y++) { float w = sn((float)y * .9f) * .5f + (float)(y % 5); for (int x = 0; x < 128; x += 2) fb->p[y * 128 + x] = fb->p[y * 128 + x + 1] = mix(RGB(96, 54, 34), RGB(58, 28, 22), (int)(16 + 11 * sn((float)x * .05f + w))); }
    for (int y = 0; y < 59; y++) for (int x = 0; x < 128; x++) fb->p[y * 128 + x] = texel(&mapsmall_img, x, y); rect(fb, 0, 59, 128, 1, RGB(230, 180, 90)); int far = stop_of(s_sv.next); for (int k = 0; k < NSTOP; k++) { int x = STOPXY[k][0] / 6, y = STOPXY[k][1] / 6; if (y > 57) y = 57; rect(fb, x - 1, y, 3, 1, RGB(40, 20, 30)); rect(fb, x, y - 1, 1, 3, RGB(40, 20, 30)); fb->p[y * 128 + x] = k < far ? RGB(255, 220, 110) : k == far ? ((int)(s_time * 4) & 1 ? 0xFFFF : RGB(255, 100, 120)) : RGB(140, 150, 180); if (k == s_sel) ringd(fb, (float)x, (float)y, 5 + sn(s_time * 5), 1.4f, 0xFFFF, 30); }
    for (int k = 0; k < 24; k++) { int x = 8 + k % 8 * 14, y = 63 + k / 8 * 16; rect(fb, x, y, 13, 14, RGB(176, 112, 62)); rect(fb, x + 1, y + 1, 11, 12, k == s_sel ? RGB(120, 34, 72) : RGB(66, 16, 42)); if (owned(k)) spr(fb, &mini_img, k * 11, 0, 11, 11, (float)x + 6.5f, (float)y + 7, 1, 1, 32, 0, 0); else disc(fb, (float)x + 6, (float)y + 7, 4, RGB(70, 40, 50), 14); if (k == s_sel) for (int q = 0; q < 13; q++) { fb->p[(y - 1) * 128 + x + q] = 0xFFFF; fb->p[(y + 14) * 128 + x + q] = 0xFFFF; fb->p[(y + q) * 128 + x - 1] = 0xFFFF; fb->p[(y + q) * 128 + x + 13] = 0xFFFF; } }
    int n = 0; for (int k = 0; k < 24; k++) n += owned(k); veil(fb, 0, 112, 128, 16, RGB(24, 10, 26), 24); char b[32], c[8]; if (owned(s_sel)) { mid(fb, 64, 114, GOLDC, STONE[s_sel].name); mid(fb, 64, 121, CREAM, "A: LOOK CLOSER"); } else { mid(fb, 64, 114, RGB(180, 160, 180), s_sel < NSTOP ? "NOT FOUND YET" : "A RARE STONE"); if (s_sel >= NSTOP) { strcpy(b, "NEEDS "); strcat(b, num(c, 150 * (s_sel - NSTOP + 1))); strcat(b, " STARS"); } else { strcpy(b, num(c, n)); strcat(b, " OF 24 IN THE CABINET"); } mid(fb, 64, 121, CREAM, b); }
}
static const uint8_t TITLE_[9] = { RUBY, EMERALD, SAPPHIRE, AMETHYST, TIGER, JADE, MOONSTONE, TOPAZ, OPAL };
static void g_band(uint16_t *px, int y0, int y1) {
#ifdef MOTE_HOST
    static int cut = -1; if (cut < 0) cut = getenv("GEM_STRIPS") != 0; if (cut && y1 - y0 > 16) { static const uint8_t O[8] = { 5, 0, 7, 2, 4, 1, 6, 3 }; for (int i = 0; i < 8; i++) g_band(px, O[i] * 16, O[i] * 16 + 16); return; }      /* as the Thumby Color does it: strips, in any order */
#endif
    const Cv cv = { px, y0, y1 }, *fb = &cv;
    switch (s_st) {
    case ST_PLAY: case ST_LOSE: case ST_PAUSE: board_band(fb); break;
    case ST_TITLE: world_paint(fb, 14); disc(fb, 64, 74, 56, RGB(255, 210, 130), 15); for (int p = 0; p < 2; p++) for (int k = 0; k < 9; k++) { float a = s_time * .5f + (float)k * .698f, z = sn(a); if ((z > 0) != p) continue; gem_big(fb, TITLE_[k], s_time * 7 + (float)k, 64 + 48 * cs_(a), 78 + 13 * z, .34f + .09f * z, 0, 0); }
        gem_big(fb, DIAMOND, s_time * 7, 64, 74 + 2 * sn(s_time * 1.3f), .95f, 0, 0); for (int k = 0; k < 9; k++) { float a = s_time * .5f + (float)k * .698f, z = sn(a); if (z > .25f) gem_big(fb, TITLE_[k], s_time * 7 + (float)k, 64 + 48 * cs_(a), 78 + 13 * z, .34f + .09f * z, 0, 0); } break;
    case ST_MAP: world_paint(fb, 0); break;
    case ST_STORY: land(fb); break;
    case ST_ARRIVE: case ST_STOP: case ST_CARD: land(fb); air(fb); break;
    case ST_WIN: land(fb); air(fb); rays(fb, 64, 46, s_time * .5f, RGB(255, 220, 130), 7, 70); break;
    case ST_REVEAL: reveal_band(fb); break;
    case ST_END: land(fb); bits_draw(fb); for (int k = 0; k < 24; k++) { float a = s_time * .25f + (float)k * .2618f; if (owned(k)) gem(fb, k, (int)(s_time * 9) + k, 0, 64 + 54 * cs_(a), 50 + 26 * sn(a), 1, 0); } break;
    }
}
static void g_overlay(uint16_t *px) {
    const Cv cv = { px, 0, 128 }, *fb = &cv;
    switch (s_st) {
    case ST_TITLE: { int f = (int)(s_time * .9f); star4(fb, 48 + (float)(f * 17 % 34), 58 + (float)(f * 11 % 30), 9 * fabsf(sn(s_time * 2.83f)), 0xFFFF, 32); pic(fb, &logo_img, 0, 0, 120, 40, 4, 4, 32, 0); if (((int)(s_time * 1.6f) & 3) != 3) mid(fb, 64, 117, CREAM, s_sv.next || s_sv.arrived ? "A: BACK TO THE ROAD" : "A: SET OUT"); break; }
    case ST_STORY: { if (s_page == 2) { rect(fb, 0, 8, 128, 61, RGB(230, 180, 90)); pic(fb, &mapsmall_img, 0, 0, 128, 59, 0, 9, 32, 0); } veil(fb, 0, 74, 128, 54, RGB(24, 12, 34), 24); para(fb, 79, 8, CREAM, STORY[s_page]); if (s_t > .6f) mid(fb, 64, 120, PALE, "A: GO ON"); break; }
    case ST_MAP: map_draw(fb); break;
    case ST_ARRIVE: { float u = clampf(s_t * 1.4f, 0, 1); int y = 128 - (int)(52 * (1 - (1 - u) * (1 - u))); veil(fb, 0, y, 128, 128 - y, RGB(24, 12, 34), 26); rect(fb, 0, y, 128, 1, RGB(230, 180, 90)); if (u >= 1) { big(fb, MOTE_FONT_MED, 64, y + 3, RGB(255, 226, 150), PLACE[s_mapst].name); para(fb, y + 18, 7, CREAM, PLACE[s_mapst].note); mid(fb, 64, 121, PALE, "A: GO ON"); } break; }
    case ST_STOP: stop_draw(fb); break; case ST_CARD: card_draw(fb); break; case ST_PLAY: board_top(fb); break; case ST_WIN: win_draw(fb); break; case ST_LOSE: lose_draw(fb); break; case ST_REVEAL: reveal_draw(fb); break; case ST_CAB: cab_draw(fb); break;
    case ST_PAUSE: { static const char *M[4] = { "GO ON", "", "START AGAIN", "LEAVE" }; board_top(fb); veil(fb, 0, 0, 128, 128, RGB(20, 8, 30), 24); for (int k = 0; k < 4; k++) big(fb, MOTE_FONT_MED, 64, 30 + k * 17, k == s_psel ? RGB(255, 216, 110) : RGB(180, 160, 190), k == 1 ? (s_sv.quiet ? "MUSIC: OFF" : "MUSIC: ON") : M[k]); break; }
    case ST_END: { big(fb, MOTE_FONT_MED, 64, 38, RGB(255, 232, 160), "THE CABINET"); big(fb, MOTE_FONT_MED, 64, 50, RGB(255, 232, 160), "IS FULL"); veil(fb, 0, 88, 128, 40, RGB(20, 10, 34), 22); para(fb, 92, 8, CREAM, "SHE WOULD HAVE LOOKED AT EVERY ONE, AND THEN ASKED ABOUT THE PEOPLE YOU MET."); mid(fb, 64, 120, PALE, "A: LOOK AT THEM ALL"); break; }
    }
}
static void g_init(void) {
    mote->scene_set_background(0); wave_init(); art_init(); letters(); music_init(); if (mote->load(0, &s_sv, (int)sizeof s_sv) != (int)sizeof s_sv || s_sv.magic != 0x47524F31u) { memset(&s_sv, 0, sizeof s_sv); s_sv.magic = 0x47524F31u; s_sv.tools[0] = s_sv.tools[1] = s_sv.tools[2] = 1; } s_st = ST_TITLE; s_t = 0; s_qa = -1; s_go = -1;
#ifdef MOTE_HOST
    const char *e; if ((e = getenv("GEM_NEXT"))) { s_sv.next = (uint8_t)atoi(e); s_sv.arrived = (uint8_t)(s_sv.next / 10 + 1); for (int i = 0; i < s_sv.next; i++) s_sv.star[i] = (uint8_t)(1 + (i * 7) % 3); s_sv.tips = 0xFFFF; } if ((e = getenv("GEM_AUTO"))) s_auto = atoi(e); if ((e = getenv("GEM_TIPS"))) s_sv.tips = (uint16_t)atoi(e);
    if ((e = getenv("GEM_GO"))) { int n = getenv("GEM_N") ? atoi(getenv("GEM_N")) : 0; if (!strcmp(e, "map")) go_map(n); if (!strcmp(e, "stop")) go_stop(n); if (!strcmp(e, "card")) card(n); if (!strcmp(e, "play")) level_start(n); if (!strcmp(e, "reveal")) reveal(n, 0); if (!strcmp(e, "cab")) { s_st = ST_CAB; s_sel = n; } if (!strcmp(e, "arrive")) { s_mapst = n; land_load(n); s_st = ST_ARRIVE; } if (!strcmp(e, "end")) s_st = ST_END; if (!strcmp(e, "story")) { s_st = ST_STORY; s_page = n; } if (!strcmp(e, "win")) { level_start(n); g.score = 90000; won(); } if (!strcmp(e, "lose")) { level_start(n); s_st = ST_LOSE; s_got = 0; } }
    if ((e = getenv("GEM_GHP"))) g.ghp = (uint8_t)atoi(e);
    if ((e = getenv("GEM_PUT")) && s_st == ST_PLAY) { int i, k, p; char *q = (char *)e; while (*q) { i = (int)strtol(q, &q, 10); q++; k = (int)strtol(q, &q, 10); q++; p = (int)strtol(q, &q, 10); g.c[i].kind = (uint8_t)k; g.c[i].pw = (uint8_t)p; if (*q) q++; } }
#endif
}
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .render_band = g_band, .overlay = g_overlay };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("The Gem Road", "austinio7116");
MOTE_GAME_VERSION("0.1.2");
