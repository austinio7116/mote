/*
 * Sepia — a puzzle about being seen. You are a cuttlefish: wear the ground you are on, or be out of sight.
 *   rules.c/.h   the rules on their own (the level checker in design/ is built from the same file)
 *   levels.h     generated from levels/levels.txt once every level has been solved
 *   game.c       everything you see and hear
 */
#include "mote_api.h"
#include "mote_build.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
MOTE_GAME_MODULE();
#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif
#ifdef MOTE_HOST
#include <stdio.h>
#endif
#include "rules.h"
#include "levels.h"
#include "grounds.h"
#include "caustic.h"
#include "cuttle.h"
#include "eel.h"
#include "pike.h"
#include "parrot.h"
#include "lantern.h"
#include "stone.h"
#include "pearl.h"
#include "den.h"
#include "big.h"
#include "logo.h"
#include "hudfont.h"
#define NOINL __attribute__((noinline))
#define PI 3.14159265f
#define RGB MOTE_RGB565
#define CS 14                       /* a cell, in pixels */
#define FW (GW * CS)
#define FH (GH * CS)
#define OX 1
static uint16_t s_field[FW * FH];    /* the sea bed of this level, drawn once and touched up when it changes */
static float s_time;
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float ease(float t) { return t * t * (3 - 2 * t); }
static inline uint16_t mix(uint16_t a, uint16_t b, int t) { uint32_t x = (a | (uint32_t)a << 16) & 0x07E0F81Fu, y = (b | (uint32_t)b << 16) & 0x07E0F81Fu; x = (x + (((y - x) * (uint32_t)t) >> 5)) & 0x07E0F81Fu; return (uint16_t)(x | x >> 16); }      /* t 0..32 */
static inline uint16_t mul(uint16_t c, int r, int g, int b) { int R = (c >> 11) * r >> 5, G = ((c >> 5) & 63) * g >> 5, B = (c & 31) * b >> 5; return (uint16_t)((R > 31 ? 31 : R) << 11 | (G > 63 ? 63 : G) << 5 | (B > 31 ? 31 : B)); }
static inline uint16_t texel(const MoteImage *m, int x, int y) { int i = y * m->w + x; if (!m->format) return m->pixels[i]; if (m->format == 2) return m->palette[m->indices[i]]; return m->palette[(m->indices[i >> 1] >> ((i & 1) ? 0 : 4)) & 15]; }
#define LIGHT(x, y) s_light[(((y) & 63) << 6) | ((x) & 63)]
static inline int hash2(int x, int y) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (int)((h ^ (h >> 16)) & 0xFF); }
#include "sounds.inc"
/* ------------------------------------------------------------ words */
static void small(uint16_t *fb, int x, int y, int col, const char *s) { for (; *s; s++, x += 4) { int c = *s; if (c >= 'a' && c <= 'z') c -= 32; if (c > 32 && c <= 95 && x > -4 && x < 128 && y >= 0 && y <= 122) mote->blit(fb, &hudfont_img, x, y, (c - 32) * 4, col * 6, 4, 6, 0, 0, 128); } }
static void big_text(uint16_t *fb, int font, int cx, int y, uint16_t col, const char *s) { const MoteFont *f = mote->ui_font(font); for (int k = 0; k < 4; k++) mote_ftextc(mote, fb, f, cx + (k == 0) - (k == 1), y + (k == 2) + (k == 3) * 2, RGB(14, 16, 44), s); mote_ftextc(mote, fb, f, cx, y, col, s); }
static char *num(char *b, int v) { char t[8]; int n = 0; if (v < 0) v = 0; do t[n++] = (char)('0' + v % 10); while ((v /= 10) && n < 7); char *p = b; while (n) *p++ = t[--n]; *p = 0; return b; }
static void dim(uint16_t *fb, int x, int y, int w, int h, int k) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) if (i >= 0 && j >= 0 && i < 128 && j < 128) fb[j * 128 + i] = mix(fb[j * 128 + i], RGB(10, 14, 40), k); }
/* ------------------------------------------------------------ what is kept */
#define MAGIC 0x53455032u
static struct { uint32_t magic; uint8_t done[48], best[48]; uint8_t at, seenend; } s_sv;      /* done: 1 home, 2 with the pearl; best: fewest turns with the pearl */
static void save(void) { s_sv.magic = MAGIC; if (mote->save) mote->save(0, &s_sv, sizeof s_sv); }
/* ------------------------------------------------------------ the level in hand */
enum { ST_TITLE, ST_MAP, ST_CARD, ST_PLAY, ST_HOME, ST_END };
static int s_st, s_lv; static float s_tt;
static Level L; static State S, P; static State s_undo[300]; static int s_nun, s_turns; static Did s_did;
static float s_mv;                  /* the turn being shown, 1 to 0 */
static int s_face, s_oldface, s_oldskin, s_queue, s_caught, s_pause, s_psel, s_show, s_shown; static float s_skt, s_fl, s_ct, s_bump, s_hold; static int s_bumpd;
#define PER 5                       /* levels to a chapter */
#define NCH ((NLEVEL + PER - 1) / PER)
static const char *const CHAP[6] = { "THE TIDE POOL", "THE KELP FOREST", "THE SIGNAL", "THE HUNGRY REEF", "THE FALLEN STONES", "THE DARK WATER" };
static const uint8_t TINT[6][3] = { { 33, 33, 32 }, { 28, 33, 30 }, { 32, 30, 34 }, { 34, 32, 31 }, { 27, 30, 33 }, { 21, 24, 32 } };
static int chap(void) { return s_lv / PER; }
static void parse(int n) {
    const LevelDef *d = &LEVELS[n]; memset(&L, 0, sizeof L); L.skin = d->skin; L.noflash = d->noflash; L.start = L.pearl = NOWHERE;
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) { int c = y * GW + x; char a = d->map[y * 20 + x], b = d->map[y * 20 + 11 + x]; static const char T[] = ".wcr#~D", K[] = "^>v<urdlNESWnesw"; const char *q = strchr(T, a); L.ter[c] = (uint8_t)(q ? q - T : T_WALL);
        if (b == '@') L.start = (uint8_t)c; else if (b == '*') L.pearl = (uint8_t)c; else if (b == 'D') L.ter[c] = T_DEN; else if (b == 'o') { if (L.nb < MAXB) L.bpos[L.nb++] = (uint8_t)c; } else if (b != '-' && b != '#' && (q = strchr(K, b)) && L.nc < MAXC) { L.kind[L.nc] = (uint8_t)((q - K) / 4); L.cdir[L.nc] = (uint8_t)((q - K) & 3); L.cpos[L.nc++] = (uint8_t)c; } }
}
/* ------------------------------------------------------------ painting the sea bed: soft edges, lit from the top left */
static int cell_at(int x, int y) { return (y < 0 ? 0 : y >= FH ? GH - 1 : y / CS) * GW + (x < 0 ? 0 : x >= FW ? GW - 1 : x / CS); }
static uint8_t s_gmap[FW * FH], s_light[64 * 64];      /* whose ground each pixel is; the light webs, 0..31 */
static inline int ground_at(int x, int y) { return s_gmap[y * FW + x]; }
static int find_ground(int x, int y) {      /* the cell this pixel belongs to, its edge wandering a little */
    int jx = (int)lroundf(1.2f * sinf(y * 0.47f + x * 0.11f) + 0.6f * sinf(y * 1.1f - x * 0.23f)), jy = (int)lroundf(1.2f * sinf(x * 0.43f - y * 0.09f + 2) + 0.6f * sinf(x * 1.2f + y * 0.21f)); return rules_ter(&L, &S, cell_at(x + jx, y + jy));
}
static inline uint16_t swatch(int t, int x, int y) { return texel(&grounds_img, t * 56 + (x + 5600) % 56, (y + 5600) % 56); }
static NOINL void paint(int x0, int y0, int x1, int y1) {
    const uint8_t *tn = TINT[chap() % 6]; if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > FW) x1 = FW; if (y1 > FH) y1 = FH; for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) s_gmap[y * FW + x] = (uint8_t)find_ground(x, y);
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) { int t = ground_at(x, y); uint16_t c;
        if (t == T_DEN) t = T_WALL;
        if (t == T_WALL) { c = swatch(4, x, y); int dn = 0; for (int k = 1; k <= 4 && !dn; k++) { int u = y + k < FH ? ground_at(x, y + k) : T_WALL; if (u != T_WALL && u != T_DEN) dn = k; } int up = y > 0 ? ground_at(x, y - 1) : T_WALL, lf = x > 0 ? ground_at(x - 1, y) : T_WALL;
            if (!dn) { int cc = cell_at(x, y), hh = hash2(cc * 7 + s_lv, 91); if (hh < 58) for (int k = 0; k < 6; k++) { int gx = cc % GW * CS + 3 + hash2(cc, k * 3 + 1) % 8 - x, gy = cc / GW * CS + 3 + hash2(cc, k * 3 + 2) % 7 - y, q = gx * gx + gy * gy; static const uint16_t G[4] = { RGB(92, 160, 148), RGB(190, 96, 148), RGB(214, 158, 100), RGB(120, 110, 190) }; if (q < 3) { c = gx + gy > 0 ? mix(G[hh & 3], 0xFFFF, 6) : gx + gy < -1 ? mul(G[hh & 3], 20, 20, 24) : G[hh & 3]; break; } } }      /* small growths, here and there */
            if (dn) c = mix(mul(c, 20, 20, 24), RGB(18, 16, 44), dn < 3 ? 14 : 6); else if ((up != T_WALL && up != T_DEN) || (lf != T_WALL && lf != T_DEN)) c = mix(c, RGB(176, 150, 206), 20); }
        else if (t == T_TRENCH) { int up = 0, ed = 9; for (int k = 1; k <= 5 && !up; k++) if (y - k >= 0 && ground_at(x, y - k) != T_TRENCH) up = k; for (int k = 1; k <= 2 && ed == 9; k++) if ((y + k < FH && ground_at(x, y + k) != T_TRENCH) || (x + k < FW && ground_at(x + k, y) != T_TRENCH) || (x >= k && ground_at(x - k, y) != T_TRENCH) || (y >= k && ground_at(x, y - k) != T_TRENCH)) ed = k;      /* a hole: a pale lip, a lit wall going down, then deep blue with sparks in it */
            int h = hash2(x, y); c = mix(RGB(0, 22, 64), RGB(0, 60, 128), (y % CS) * 2); if (h > 247) c = RGB(90, 220, 240); if (up > 1) c = mix(RGB(70, 120, 170), c, up * 6); if (ed == 1) c = RGB(196, 226, 232); }
        else { c = swatch(t, x, y); int sh = 0; for (int k = 1; k <= 5 && !sh; k++) { int u = y - k >= 0 ? ground_at(x, y - k) : T_WALL; if (u == T_WALL || u == T_DEN) sh = 17 - k * 3; } if (!sh) { int u = x > 1 ? ground_at(x - 2, y) : T_WALL; if (u == T_WALL || u == T_DEN) sh = 8; } if (sh) c = mix(c, RGB(20, 22, 66), sh);
            if ((x + 1 < FW && ground_at(x + 1, y) != t) || (y + 1 < FH && ground_at(x, y + 1) != t)) c = mix(c, RGB(24, 30, 70), 8); { int gx = (x + 2) % CS, gy = (y + 2) % CS; if ((gx == 1 || gx == 2) && (gy == 1 || gy == 2)) c = mix(c, RGB(24, 30, 70), 13); } }
        s_field[y * FW + x] = mul(c, tn[0], tn[1], tn[2]); }
}
static void paint_cell(int c) { int x = c % GW * CS, y = c / GW * CS; paint(x - 8, y - 8, x + CS + 8, y + CS + 8); }
/* the bed with light moving over it, and the weed leaning in the swell */
static NOINL void bed(uint16_t *fb) {
    static uint8_t weed[NC]; for (int c = 0; c < NC; c++) { int t = rules_ter(&L, &S, c); weed[c] = t == T_WEED ? 1 : t >= T_WALL ? 2 : 0; } int a0 = (int)(s_time * 5), a1 = (int)(s_time * 3), b0 = (int)(s_time * -4), b1 = (int)(s_time * 4); int deep = chap() >= 5;
    for (int y = 0; y < FH; y++) { uint16_t *d = fb + y * 128; const uint16_t *s = s_field + y * FW; int lean = (int)lroundf(1.3f * sinf(s_time * 1.7f + y * 0.42f)); const uint8_t *w = weed + y / CS * GW;
        for (int x = 0; x < FW; x++) { int i = x % CS; uint16_t c = w[x / CS] == 1 && i > 2 && i < CS - 3 ? s[x + lean] : s[x]; int k = LIGHT((x + a0), (y + a1)), q = LIGHT((x * 3 / 4 + b0), (y + b1 + 17)); if (q < k) k = q; if (deep) k >>= 1; if (w[x / CS] == 2) k = k * 3 >> 3; d[x + OX] = k > 2 ? mix(c, RGB(226, 255, 244), k >> 1) : c; }
        d[0] = d[1]; d[127] = d[126]; }
}
/* ------------------------------------------------------------ sprites: all drawn facing up, turned as they are drawn */
enum { M_PLAIN, M_SHADE, M_GHOST, M_SKIN };
static int s_wear, s_was, s_hid; static float s_weart, s_glow;       /* what the cuttlefish wears, and how far a change has spread */
static const uint8_t *s_tint;
#define HERE 3.0f
static float s_here; static int s_lit;       /* a new level opens with you flashing from colour to colour, so you know where you are; it stops when you move */
static uint16_t here_col(void) { static const uint8_t C[4][3] = { { 255, 90, 170 }, { 255, 226, 70 }, { 70, 240, 255 }, { 255, 255, 255 } }; float t = s_here * 3.4f; int i = (int)t & 3, j = (i + 1) & 3; float f = clampf((t - floorf(t)) * 3 - 1, 0, 1); return RGB((int)lerpf(C[i][0], C[j][0], f), (int)lerpf(C[i][1], C[j][1], f), (int)lerpf(C[i][2], C[j][2], f)); }
static uint16_t dress(uint16_t c, int x, int y, float dx, float dy) {        /* a grey is only light and dark: the pattern goes under it */
    int r = c >> 11, g = (c >> 5) & 63, b = c & 31; if (r != b || abs((g >> 1) - r) > 1) return c; int t = s_wear; if (s_weart < 1) { float q = sqrtf(dx * dx + dy * dy) + (hash2(x, y) & 3) * 0.7f; if (q > s_weart * 13) t = s_was; else if (q > s_weart * 13 - 1.6f) return RGB(255, 255, 240); }
    uint16_t p = t <= T_SLATE ? swatch(t, x, y) : RGB(236, 226, 236); int k = 32 + (r - 22) * 14 / 10; p = s_tint ? mul(p, k * s_tint[0] >> 5, k * s_tint[1] >> 5, k * s_tint[2] >> 5) : mul(p, k, k, k); if (s_glow > 0) { int h = ((int)(s_time * 60) + (int)(dy * 3)) & 15; p = mix(p, h < 5 ? RGB(255, 120, 200) : h < 10 ? RGB(120, 255, 240) : 0xFFFF, (int)(s_glow * 30)); } return p;
}
static NOINL void spr(uint16_t *fb, const MoteImage *m, int fr, int w, int h, float cx, float cy, float ang, float sc, int mode) {
    float s = sinf(ang), c = cosf(ang), inv = 1 / sc; int R = (int)((w > h ? w : h) * 0.71f * sc) + 1, X = (int)floorf(cx), Y = (int)floorf(cy);
    for (int y = Y - R; y <= Y + R; y++) { if (y < 0 || y >= FH) continue; for (int x = X - R; x <= X + R; x++) { if (x < 0 || x > 127) continue; float dx = (x + 0.5f - cx) * inv, dy = (y + 0.5f - cy) * inv; int u = (int)floorf(dx * c + dy * s + w * 0.5f), v = (int)floorf(-dx * s + dy * c + h * 0.5f); if (u < 0 || v < 0 || u >= w || v >= h) continue;
            uint16_t p = texel(m, fr * w + u, v); if (!m->opaque && p == m->key) continue; uint16_t *d = &fb[y * 128 + x]; if (mode == M_SKIN) { int e = 0; static const int8_t O[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; for (int k = 0; k < 4 && !e; k++) { int a = u + O[k][0], b = v + O[k][1]; e = a < 0 || b < 0 || a >= w || b >= h || texel(m, fr * w + a, b) == m->key; } uint16_t q = dress(p, x - OX, y, dx, dy); if (e) q = s_hid ? mix(q, RGB(255, 255, 236), 12 + (int)(5 * sinf(s_time * 3))) : mix(q, RGB(14, 14, 44), 20); if (s_lit) q = mix(q, e ? RGB(255, 255, 255) : here_col(), s_lit); *d = q; }
            else if (mode == M_SHADE) *d = mix(*d, RGB(16, 18, 56), 13); else if (mode == M_GHOST) *d = mix(*d, p, 12); else *d = p; } }
}
static void cell_xy(int c, float *x, float *y) { *x = OX + (c % GW) * CS + CS * 0.5f; *y = (c / GW) * CS + CS * 0.5f; }
static float turn(float a, float b, float t) { float d = b - a; while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI; return a + d * t; }
typedef struct { float x, y, vx, vy, t, max; uint16_t c; uint8_t kind; } Bit; static Bit s_bit[48]; static int s_nbit;      /* 0 a speck, 1 a bubble, 2 a ring */
static void bit(int kind, float x, float y, float vx, float vy, float t, uint16_t c) { Bit *b = &s_bit[s_nbit]; s_nbit = (s_nbit + 1) % 48; b->x = x; b->y = y; b->vx = vx; b->vy = vy; b->t = b->max = t; b->c = c; b->kind = (uint8_t)kind; }
static uint32_t s_rn = 77; static float rf(void) { s_rn ^= s_rn << 13; s_rn ^= s_rn >> 17; s_rn ^= s_rn << 5; return (s_rn & 0xFFFF) / 65535.0f; }
static void burst(int c, uint16_t col, int n) { float x, y; cell_xy(c, &x, &y); for (int i = 0; i < n; i++) bit(0, x + rf() * 8 - 4, y + rf() * 8 - 4, rf() * 30 - 15, rf() * 30 - 15, 0.4f + rf() * 0.4f, col); }
static void bits(uint16_t *fb, float dt) {
    for (int i = 0; i < 48; i++) { Bit *b = &s_bit[i]; if (b->t <= 0) continue; b->t -= dt; b->x += b->vx * dt; b->y += b->vy * dt; b->vx *= 0.94f; if (b->kind != 1) b->vy *= 0.94f; int x = (int)b->x, y = (int)b->y; float u = 1 - b->t / b->max;
        if (b->kind == 2) { float r = 3 + u * 16; for (int k = 0; k < 40; k++) { int px = (int)(b->x + cosf(k * 0.157f) * r), py = (int)(b->y + sinf(k * 0.157f) * r); if (px >= 0 && py >= 0 && px < 128 && py < FH) fb[py * 128 + px] = mix(fb[py * 128 + px], b->c, (int)(26 * (1 - u))); } continue; }
        if (x < 0 || y < 0 || x > 126 || y > FH - 2) continue; if (b->kind == 1) { fb[y * 128 + x] = mix(fb[y * 128 + x], RGB(220, 250, 255), 20); if (b->max > 1.6f) { fb[y * 128 + x + 1] = mix(fb[y * 128 + x + 1], RGB(200, 240, 255), 10); fb[(y + 1) * 128 + x] = mix(fb[(y + 1) * 128 + x], RGB(200, 240, 255), 10); } } else { fb[y * 128 + x] = b->c; if (u < 0.5f) fb[y * 128 + x + 1] = b->c; } }
}
/* ------------------------------------------------------------ who is looking where */
static NOINL void beam(uint16_t *fb, const State *s, int i, uint16_t col, int k0, float grow) {
    int d = s->cdir[i], c = s->cpos[i], n = 0; float x, y; cell_xy(c, &x, &y); for (int q = rules_next(c, d); q >= 0; q = rules_next(q, d)) { int t = L.ter[q]; if (t == T_WALL || t == T_DEN || rules_stone(&L, s, q) >= 0 || rules_creature(&L, s, q) >= 0) break; n++; }
    int len = (int)(n * CS * grow), dx = d == 1 ? 1 : d == 3 ? -1 : 0, dy = d == 2 ? 1 : d == 0 ? -1 : 0; for (int a = 0; a < len; a++) { int run = (a + 1400 - (int)(s_time * 22)) % 14, k = k0 + (run < 2 ? 7 : run < 4 ? 3 : 0); for (int w = -5; w <= 4; w++) { int e = w < 0 ? -1 - w : w; int px = (int)x + dx * (a + 7) + (dy ? w : 0) - (dx < 0), py = (int)y + dy * (a + 7) + (dx ? w : 0) - (dy < 0); if (px < 0 || py < 0 || px > 127 || py >= FH) continue; int v = e >= 4 ? k / 3 : e == 3 ? k * 2 / 3 : k; if (e >= 4 && run < 7) v += 4; fb[py * 128 + px] = mix(fb[py * 128 + px], col, v > 28 ? 28 : v); } }
}
static const MoteImage *const FISH[4] = { &eel_img, &pike_img, &parrot_img, &lantern_img };
static NOINL void sea(uint16_t *fb, float dt) {
    bed(fb); float t = 1 - s_mv, e = ease(t), x, y, u, v; int fr = (int)(s_time * 6) & 3;
    if (chap() >= 5) { cell_xy(P.pos, &u, &v); cell_xy(S.pos, &x, &y); x = lerpf(u, x, e); y = lerpf(v, y, e); for (int j = 0; j < FH; j += 1) for (int i = 0; i < 128; i++) { int dx = i - (int)x, dy = j - (int)y, r = dx * dx + dy * dy; if (r > 1500) { int k = (r - 1500) / 260; fb[j * 128 + i] = mix(fb[j * 128 + i], RGB(6, 10, 44), k > 12 ? 12 : k); } } }
    for (int c = 0; c < NC; c++) if (L.ter[c] == T_DEN) { cell_xy(c, &x, &y); spr(fb, &den_img, (int)(s_time * 3) & 1, 18, 18, x, y, 0, 1, M_PLAIN); }
    int ahead = s_st == ST_PLAY && !s_pause && !s_show && mote_pressed(mote->input(), MOTE_BTN_RB) && s_mv <= 0;
    if (ahead) { State n = S; Did d; memset(&d, 0, sizeof d); rules_fish(&L, &n, 0, 1, &d); for (int i = 0; i < L.nc; i++) { if (L.kind[i] != C_PARROT) beam(fb, &n, i, RGB(150, 120, 255), 12, 1); cell_xy(n.cpos[i], &x, &y); spr(fb, FISH[L.kind[i]], fr, 20, L.kind[i] == C_PIKE ? 24 : 20, x, y, n.cdir[i] * PI / 2, 1, M_GHOST); } }
    else for (int i = 0; i < L.nc; i++) if (L.kind[i] != C_PARROT) { int hot = s_caught && s_did.seer == i, moved = S.cpos[i] != P.cpos[i] || S.cdir[i] != P.cdir[i]; beam(fb, &S, i, hot ? RGB(255, 70, 70) : RGB(255, 244, 150), hot ? 16 + (int)(6 * sinf(s_time * 24)) : 11, moved ? e : 1); }
    if (L.pearl != NOWHERE && !S.pearl) { cell_xy(L.pearl, &x, &y); spr(fb, &pearl_img, 0, 14, 14, x + 1, y + 2, 0, 1, M_SHADE); spr(fb, &pearl_img, (int)(s_time * 2.5f) & 3, 14, 14, x, y, 0, 1, M_PLAIN); }
    for (int i = 0; i < L.nb; i++) { int b = S.b[i], a = P.b[i]; if ((b & 0x80) && (t >= 1 || a == b)) continue; cell_xy(a & 0x7F, &u, &v); cell_xy(b & 0x7F, &x, &y); x = lerpf(u, x, e); y = lerpf(v, y, e); float sc = (b & 0x80) ? 1 - 0.3f * t : 1; spr(fb, &stone_img, 0, 18, 18, x + 1, y + 2, 0, sc, M_SHADE); spr(fb, &stone_img, 0, 18, 18, x, y, 0, sc, M_PLAIN); }
    /* you: a shadow, a skin, two eyes */
    { cell_xy(P.pos, &u, &v); cell_xy(S.pos, &x, &y); x = lerpf(u, x, e); y = lerpf(v, y, e); if (s_bump > 0) { float q = sinf(s_bump / 0.14f * PI) * 2; x += (s_bumpd == 1) * q - (s_bumpd == 3) * q; y += (s_bumpd == 2) * q - (s_bumpd == 0) * q; } float a = turn(s_oldface * PI / 2, s_face * PI / 2, clampf(t * 1.8f, 0, 1)), sc = 1; int st = 0; if (s_st == ST_HOME) { sc = clampf(1 - s_tt * 2.2f, 0, 1); }
      int lies = rules_ter(&L, &S, S.pos) == S.skin && s_mv <= 0 && s_skt >= 1; s_hid = lies; s_tint = TINT[chap() % 6]; s_wear = S.skin; s_was = s_oldskin; s_weart = s_skt; s_glow = clampf(s_fl * 2, 0, 1); st = s_mv > 0 ? (int)(s_time * 14) & 3 : (int)(s_time * 3.5f) & 3; if (sc > 0.05f) { if (!lies) spr(fb, &cuttle_img, st, 20, 20, x + 1, y + 2, a, sc, M_SHADE); else spr(fb, &cuttle_img, st, 20, 20, x + 0.6f, y + 1, a, sc, M_SHADE); s_lit = s_here > 0 ? (int)(26 * clampf(s_here * 3, 0, 1)) : 0; spr(fb, &cuttle_img, st, 20, 20, x, y, a, sc, M_SKIN); s_lit = 0; } s_tint = 0; }
    for (int i = 0; i < L.nc; i++) { int k = L.kind[i], h = k == C_PIKE ? 24 : 20; cell_xy(P.cpos[i], &u, &v); cell_xy(S.cpos[i], &x, &y); x = lerpf(u, x, e); y = lerpf(v, y, e); float a = turn(P.cdir[i] * PI / 2, S.cdir[i] * PI / 2 + 0.001f, e); if (k != C_EEL) spr(fb, FISH[k], fr, 20, h, x + 1.5f, y + 3, a, 1, M_SHADE); spr(fb, FISH[k], (fr + i) & 3, 20, h, x, y, a, 1, M_PLAIN);
        if (s_caught && s_did.seer == i) { int by = (int)y - 16 - (int)(2 * fabsf(sinf(s_time * 12))); if (by < 0) by = (int)y + 9; dim(fb, (int)x - 2, by, 5, 9, 26); for (int q = 1; q < 8; q++) if (q != 5) for (int p = -1; p < 1; p++) if (by + q < 128) fb[(by + q) * 128 + (int)x + p + 1] = RGB(255, 90, 80); } }
    if (s_fl > 0.1f) { cell_xy(S.pos, &x, &y); float r = (0.45f - s_fl) * 420; for (int d = 0; d < 4; d++) { int n = 0; for (int q = rules_next(S.pos, d); q >= 0; q = rules_next(q, d)) { int tt = L.ter[q]; if (tt == T_WALL || tt == T_DEN || rules_stone(&L, &S, q) >= 0) break; n++; if (rules_creature(&L, &S, q) >= 0) break; } int len = n * CS; for (int a = 6; a < len && a < r; a++) if (r - a < 34) { int px = (int)x + (d == 1 ? a : d == 3 ? -a : 0), py = (int)y + (d == 2 ? a : d == 0 ? -a : 0), k = 30 - (int)(r - a) * 26 / 34; for (int w = -2; w <= 2; w++) { int qx = px + (d & 1 ? 0 : w), qy = py + (d & 1 ? w : 0); if (qx >= 0 && qy >= 0 && qx < 128 && qy < FH) fb[qy * 128 + qx] = mix(fb[qy * 128 + qx], a & 4 ? RGB(150, 255, 244) : RGB(255, 170, 226), abs(w) == 2 ? k / 2 : k); } } } }
    if (s_here > 0) { cell_xy(S.pos, &x, &y); float f = fmodf(HERE - s_here, 1.0f), r = 30 - 18 * clampf(f * 1.5f, 0, 1); int k = (int)(28 * clampf(s_here * 3, 0, 1) * clampf((1 - f) * 3, 0, 1)); uint16_t c = here_col(); for (int j = (int)(y - r) - 2; j <= (int)(y + r) + 2; j++) for (int i = (int)(x - r) - 2; i <= (int)(x + r) + 2; i++) { if (i < 0 || j < 0 || i > 127 || j >= FH) continue; float q = fabsf(sqrtf((i - x) * (i - x) + (j - y) * (j - y)) - r); if (q < 1.1f) fb[j * 128 + i] = mix(fb[j * 128 + i], c, k); else if (q < 2.1f) fb[j * 128 + i] = mix(fb[j * 128 + i], RGB(14, 14, 44), k / 2); } }      /* rings closing in on you */
    if (rf() < dt * 1.3f) bit(1, rf() * 128, FH - 2, 0, -8 - rf() * 8, 1 + rf() * 1.6f, 0); bits(fb, dt);
}
/* ------------------------------------------------------------ the strip at the bottom */
static void disc_skin(uint16_t *fb, int cx, int cy, int r, int t) { for (int y = -r - 1; y <= r + 1; y++) for (int x = -r - 1; x <= r + 1; x++) { int d = x * x + y * y; if (cx + x < 0 || cy + y < 0 || cx + x > 127 || cy + y > 127) continue; if (d <= r * r) fb[(cy + y) * 128 + cx + x] = t <= T_SLATE ? swatch(t, x + 20, y + 20) : RGB(236, 226, 236); else if (d <= (r + 1) * (r + 1) + 1) fb[(cy + y) * 128 + cx + x] = RGB(250, 240, 214); } }
static NOINL void strip(uint16_t *fb) {
    for (int y = FH; y < 128; y++) for (int x = 0; x < 128; x++) fb[y * 128 + x] = y == FH ? RGB(96, 84, 150) : mix(RGB(30, 28, 70), RGB(14, 14, 44), (y - FH) * 2); char b[24], n[8]; disc_skin(fb, 8, 120, 5, S.skin);
    small(fb, 17, 114, 3, LEVELS[s_lv].name); strcpy(b, "TURN "); strcat(b, num(n, s_turns)); small(fb, 17, 121, 4, b); if (S.pearl) { fb[117 * 128 + 122] = 0xFFFF; for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) if (x * x + y * y < 6) fb[(116 + y) * 128 + 122 + x] = x + y < -1 ? 0xFFFF : RGB(206, 214, 246); } else if (L.pearl != NOWHERE) for (int k = 0; k < 12; k++) fb[(116 + (int)lroundf(2 * sinf(k * 0.5236f))) * 128 + 122 + (int)lroundf(2 * cosf(k * 0.5236f))] = RGB(110, 104, 160);
    if (!L.noflash) small(fb, 72, 121, 1, "B FLASH"); if (s_nun) small(fb, 104, 121, 4, "LB<");
}
/* ------------------------------------------------------------ playing */
static void level_begin(int n) { s_lv = n; s_sv.at = (uint8_t)n; parse(n); rules_start(&L, &S); P = S; s_nun = 0; s_turns = 0; s_mv = 0; s_skt = 1; s_fl = 0; s_caught = 0; s_ct = 0; s_queue = -1; s_pause = 0; s_show = 0; s_bump = 0; s_oldskin = S.skin; s_face = 0; for (int d = 0; d < 4; d++) { int q = rules_next(S.pos, d); if (q >= 0 && L.ter[q] < T_WALL) { s_face = d; break; } } s_oldface = s_face; s_here = HERE; memset(s_bit, 0, sizeof s_bit); paint(0, 0, FW, FH); }
static int s_unsaved;
static void repaint_from(const State *a, const State *b) { for (int c = 0; c < NC; c++) if (rules_ter(&L, a, c) != rules_ter(&L, b, c)) paint_cell(c); }
static void back(void) { if (!s_nun) return; State o = S; S = s_undo[--s_nun]; if (s_turns) s_turns--; P = S; s_mv = 0; s_skt = 1; s_caught = 0; s_fl = 0; repaint_from(&o, &S); }
static void act(int a) {
    State n = S; int r = rules_step(&L, &n, a, &s_did); if (r == R_NO) { if (a < 4) { s_oldface = s_face = a; s_bump = 0.14f; s_bumpd = a; sfx(S_BUMP, 0.5f); } return; }
    if (s_nun == 300) { memmove(s_undo, s_undo + 1, sizeof(State) * 299); s_nun--; } s_undo[s_nun++] = S; P = S; S = n; s_turns++; if (s_here > 0.3f) s_here = 0.3f; s_mv = 1; s_oldface = s_face; if (a < 4) { s_face = a; sfx(S_SWIM, 0.35f); }
    if (s_did.ev & E_SKIN) { s_oldskin = P.skin; s_skt = 0; sfx(S_SKIN, 0.7f); } if (s_did.ev & E_FLASH) { s_fl = 0.45f; sfx(S_FLASH, 0.7f); float x, y; cell_xy(S.pos, &x, &y); bit(2, x, y, 0, 0, 0.4f, 0xFFFF); }
    if (s_did.ev & E_PUSH) sfx(S_PUSH, 0.7f); if (s_did.ev & E_PEARL) { sfx(S_PEARL, 0.8f); burst(S.pos, RGB(255, 236, 250), 14); } if (s_did.ev & E_EAT) sfx(S_MUNCH, 0.6f);
    if (r == R_WIN) { s_st = ST_HOME; s_tt = 0; sfx(S_HOME, 0.9f); int f = 1 | (S.pearl ? 2 : 0); if (!s_show) s_sv.done[s_lv] |= f; s_unsaved = !s_show; if (!s_show && S.pearl && (!s_sv.best[s_lv] || s_turns < s_sv.best[s_lv])) s_sv.best[s_lv] = (uint8_t)(s_turns > 250 ? 250 : s_turns); }
    else if (r == R_SEEN) { s_caught = 1; s_ct = 0; }
}
static int open_level(int n) { if (n < PER) return 1; int c = n / PER, k = 0; for (int i = (c - 1) * PER; i < c * PER; i++) k += s_sv.done[i] & 1; return k >= 3; }      /* three of a chapter open the next */
static void play(const MoteInput *in, float dt) {
    if (s_here > 0) s_here -= dt;
    if (s_bump > 0) s_bump -= dt; if (s_fl > 0) s_fl -= dt; if (s_skt < 1) s_skt = fminf(1, s_skt + dt * 3.4f);
    if (s_mv > 0) { float o = s_mv; s_mv -= dt / (s_did.ev & E_FLASH ? 0.34f : 0.15f); if (s_mv <= 0) { s_mv = 0; repaint_from(&P, &S); if (s_did.ev & E_EAT) for (int c = 0; c < NC; c++) if (rules_ter(&L, &P, c) == T_CORAL && rules_ter(&L, &S, c) == T_SAND) burst(c, RGB(250, 120, 130), 8); if (s_did.ev & E_FILL) { sfx(S_DROP, 0.8f); for (int i = 0; i < L.nb; i++) if (S.b[i] != P.b[i]) burst(S.b[i] & 0x7F, RGB(150, 170, 220), 12); } if (s_caught) sfx(S_SEEN, 0.8f); P = S; s_oldface = s_face; } (void)o; }
    if (s_caught) { if (s_mv <= 0) { s_ct += dt; if (s_ct > 0.75f) { back(); s_queue = -1; } } return; }
    if (s_show) { if (mote_just_pressed(in, MOTE_BTN_A) || mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_MENU)) { level_begin(s_lv); return; } s_hold += dt; const char *w = s_sv.done[s_lv] & 2 || !LEVELS[s_lv].way[0] ? LEVELS[s_lv].pearlway : LEVELS[s_lv].way; if (s_mv <= 0 && s_hold > 0.36f && w[s_shown]) { s_hold = 0; act((int)(strchr("urdlAB", w[s_shown++]) - "urdlAB")); if (s_st == ST_HOME) {
#ifdef MOTE_HOST
            if (getenv("SEPIA_SHOW")) fprintf(stderr, "SEPIA_HOME level %d turns %d pearl %d par %d\n", s_lv + 1, s_turns, S.pearl, (int)strlen(w));
#endif
            s_st = ST_PLAY; level_begin(s_lv); } } return; }
    if (mote_just_pressed(in, MOTE_BTN_MENU)) { s_pause = 1; s_psel = 0; sfx(S_PICK, 0.6f); return; }
    static const uint8_t K[6] = { MOTE_BTN_UP, MOTE_BTN_RIGHT, MOTE_BTN_DOWN, MOTE_BTN_LEFT, MOTE_BTN_A, MOTE_BTN_B }; for (int k = 0; k < 6; k++) if (mote_just_pressed(in, K[k])) { s_queue = k; s_hold = 0; }
    static float un; if (mote_pressed(in, MOTE_BTN_LB)) { if (mote_just_pressed(in, MOTE_BTN_LB)) un = 0; un -= dt; if (un <= 0 && s_mv <= 0 && s_nun) { back(); sfx(S_UNDO, 0.5f); un = mote_just_pressed(in, MOTE_BTN_LB) ? 0.32f : 0.11f; } s_queue = -1; return; }
    if (s_mv > 0) return; if (s_queue >= 0) { int a = s_queue; s_queue = -1; act(a); return; }
    int h = -1; for (int k = 0; k < 4; k++) if (mote_pressed(in, K[k])) h = k; if (h >= 0) { s_hold += dt; if (s_hold > 0.20f) { State n = S; Did d; int r = rules_step(&L, &n, h, &d); if (r == R_OK && !(d.ev & (E_PUSH | E_PEARL))) act(h); else if (r == R_WIN) act(h); } }      /* holding a direction keeps you swimming, but never into someone's sight */
}
static void pause_menu(const MoteInput *in) {
    int n = 4; if (mote_just_pressed(in, MOTE_BTN_DOWN)) { s_psel = (s_psel + 1) % n; sfx(S_PICK, 0.5f); } if (mote_just_pressed(in, MOTE_BTN_UP)) { s_psel = (s_psel + n - 1) % n; sfx(S_PICK, 0.5f); } if (mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_MENU)) { s_pause = 0; return; }
    if (mote_just_pressed(in, MOTE_BTN_A)) { s_pause = 0; sfx(S_PICK, 0.7f); if (s_psel == 1) level_begin(s_lv); else if (s_psel == 2) { level_begin(s_lv); s_show = 1; s_shown = 0; s_hold = -0.4f; } else if (s_psel == 3) { s_st = ST_MAP; s_tt = 0; } }
}
/* ------------------------------------------------------------ the map: six waters, going down */
static int s_cur; static float s_scroll;
#define BAND 74
static void node_xy(int i, float *x, float *y) { int c = i / PER, k = i % PER; *x = 16 + (c & 1 ? PER - 1 - k : k) * 24; *y = c * BAND + 44 + 9 * sinf(k * 1.5f + c * 2.1f); }
static void map_update(const MoteInput *in, float dt) {
    int o = s_cur, c = o / PER, back_ = c & 1; if (mote_just_pressed(in, MOTE_BTN_RIGHT)) s_cur += back_ ? -1 : 1; if (mote_just_pressed(in, MOTE_BTN_LEFT)) s_cur += back_ ? 1 : -1; if (mote_just_pressed(in, MOTE_BTN_DOWN)) s_cur = (c + 1) * PER + PER - 1 - o % PER; if (mote_just_pressed(in, MOTE_BTN_UP)) s_cur = (c - 1) * PER + PER - 1 - o % PER;
    if (s_cur < 0 || s_cur >= NLEVEL || !open_level(s_cur)) { if (s_cur != o) sfx(S_BUMP, 0.5f); s_cur = o; } if (s_cur != o) sfx(S_SWIM, 0.5f); float x, y; node_xy(s_cur, &x, &y); s_scroll = lerpf(s_scroll, clampf(y - 64, 0, NCH * BAND + 14 - 128), fminf(1, 7 * dt));
    if (mote_just_pressed(in, MOTE_BTN_A) && s_tt > 0.2f) { sfx(S_SKIN, 0.7f); level_begin(s_cur); s_st = ST_CARD; s_tt = 0; save(); } if (mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_MENU)) { s_st = ST_TITLE; s_tt = 0; }
}
static NOINL void map_draw(uint16_t *fb) {
    static const uint16_t W[7] = { RGB(120, 220, 214), RGB(58, 168, 160), RGB(70, 104, 178), RGB(66, 78, 160), RGB(44, 56, 126), RGB(22, 26, 78), RGB(8, 10, 40) }; int sy = (int)s_scroll; char b[12];
    for (int y = 0; y < 128; y++) { int w = y + sy, c = w / BAND; if (c > 5) c = 5; uint16_t k = mix(W[c], W[c + 1], (w - c * BAND) * 32 / BAND > 32 ? 32 : (w - c * BAND) * 32 / BAND); for (int x = 0; x < 128; x++) { int q = LIGHT((x + (int)(s_time * 4)), (w + (int)(s_time * 3))); int r = 7 - w / 44; fb[y * 128 + x] = r > 0 && q > 6 ? mix(k, 0xFFFF, q * r / 26) : k; } }
    for (int c = 0; c < NCH; c++) { int y0 = c * BAND - sy; if (y0 > 128 || y0 < -BAND) continue; static const uint8_t G[6] = { T_SAND, T_WEED, T_SAND, T_CORAL, T_SLATE, T_SLATE }; for (int x = 0; x < 128; x++) { int h = 60 + (int)(5 * sinf(x * 0.07f + c * 2) + 3 * sinf(x * 0.19f + c)); for (int y = h; y < BAND; y++) { int py = y0 + y; if (py < 0 || py > 127) continue; uint16_t q = swatch(G[c], x, y); fb[py * 128 + x] = mix(y == h ? mix(q, 0xFFFF, 10) : q, W[c + 1], 8 + (y - h)); } } small(fb, 64 - (int)strlen(CHAP[c]) * 2 + 1, y0 + 7, 5, CHAP[c]); small(fb, 64 - (int)strlen(CHAP[c]) * 2, y0 + 6, 3, CHAP[c]); }
    float x, y, u, v; for (int i = 0; i + 1 < NLEVEL; i++) { node_xy(i, &x, &y); node_xy(i + 1, &u, &v); int on = open_level(i + 1); for (int k = 1; k < 8; k++) { int px = (int)lerpf(x, u, k / 8.0f), py = (int)(lerpf(y, v, k / 8.0f)) - sy; if (py >= 0 && py < 128) fb[py * 128 + px] = on ? RGB(255, 246, 206) : mix(fb[py * 128 + px], RGB(10, 14, 50), 14); } }
    for (int i = 0; i < NLEVEL; i++) { node_xy(i, &x, &y); int cx = (int)x, cy = (int)y - sy; if (cy < -8 || cy > 136) continue; int f = s_sv.done[i], op = open_level(i), par = f & 2 && s_sv.best[i] && s_sv.best[i] <= strlen(LEVELS[i].pearlway); uint16_t rim = par ? RGB(255, 206, 80) : op ? RGB(250, 240, 214) : RGB(70, 80, 130), in = f & 1 ? RGB(255, 150, 104) : op ? RGB(40, 60, 120) : RGB(24, 32, 80);
        for (int q = -6; q <= 6; q++) for (int p = -6; p <= 6; p++) { int d = p * p + q * q; if (d > 40 || cy + q < 0 || cy + q > 127 || cx + p < 0 || cx + p > 127) continue; fb[(cy + q) * 128 + cx + p] = d > 26 ? rim : (f & 1) && p + q < -3 ? RGB(255, 206, 150) : in; } if (f & 2) { for (int q = -2; q <= 2; q++) for (int p = -2; p <= 2; p++) if (p * p + q * q < 6 && cy + q >= 0 && cy + q < 128) fb[(cy + q) * 128 + cx + p] = p + q < -1 ? 0xFFFF : RGB(216, 222, 250); } else if (op) { num(b, i + 1); if (cy - 2 >= 0) small(fb, cx - (int)strlen(b) * 2 + 1, cy - 2, 3, b); } }
    node_xy(s_cur, &x, &y); s_wear = (int)(s_time * 0.7f) & 3; s_was = (s_wear + 3) & 3; s_weart = clampf(fmodf(s_time * 0.7f, 1) * 2.5f, 0, 1); s_glow = 0; s_hid = 0; float cy = y - sy - 13 + sinf(s_time * 3); if (cy < 111) { spr(fb, &cuttle_img, (int)(s_time * 6) & 3, 20, 20, x + 1, cy + 2, PI, 1, M_SHADE); spr(fb, &cuttle_img, (int)(s_time * 6) & 3, 20, 20, x, cy, PI, 1, M_SKIN); }
    dim(fb, 0, 119, 128, 9, 22); small(fb, 3, 121, 3, LEVELS[s_cur].name); int p = 0; for (int i = 0; i < NLEVEL; i++) p += (s_sv.done[i] >> 1) & 1; strcpy(b, "PEARLS "); num(b + 7, p); small(fb, 126 - (int)strlen(b) * 4, 121, 1, b);
}
/* ------------------------------------------------------------ title, cards, the way home */
static void dressed(uint16_t *fb, const MoteImage *m, int x0, int y0, int part, int split, float ph) {      /* a grey picture wearing the grounds; split: how many letters */
    for (int y = 0; y < m->h; y++) for (int x = 0; x < m->w; x++) { uint16_t p = texel(m, x, y); if (p == m->key && !m->opaque) continue; int X = x0 + x, Y = y0 + y; if (X < 0 || Y < 0 || X > 127 || Y > 127) continue; float t = ph + (split ? (x * split / m->w) * 0.8f : 0); int w = (int)t; s_wear = (w + part) & 3; s_was = (w + part + 3) & 3; s_weart = 1; float q = (t - w) * 3; if (q < 1) { float d = split ? y / 34.0f : (float)x / m->w; d += (hash2(x, y) & 15) / 120.0f; if (d > q * 1.15f) s_wear = s_was; } s_glow = 0; fb[Y * 128 + X] = dress(p, x, y, 0, 0); }
}
static NOINL void title(uint16_t *fb) {
    int a = (int)(s_time * 5), b = (int)(s_time * 3); for (int y = 0; y < 128; y++) { int hz = 92 + 0; for (int x = 0; x < 128; x++) { int k = LIGHT((x + a), (y + b)), q = LIGHT((x * 3 / 4 - b), (y - a + 640)); if (q < k) k = q; int h = hz + (int)(4 * sinf(x * 0.05f + 1) + 2 * sinf(x * 0.13f)); uint16_t c; if (y < h) { c = mix(RGB(112, 214, 214), RGB(26, 72, 140), y * 32 / 100 > 32 ? 32 : y * 32 / 100); int ray = (int)(x + y * 0.5f + s_time * 3) % 46; if (ray < 9) c = mix(c, RGB(220, 255, 240), (9 - ray) * (100 - y) / 130 > 0 ? (9 - ray) * (100 - y) / 130 : 0); } else { int t = x < 40 + 6 * sinf(y * 0.4f) ? T_CORAL : x < 88 + 5 * sinf(y * 0.5f + 1) ? T_SAND : T_WEED; c = swatch(t, x, y); if (k > 2) c = mix(c, RGB(230, 255, 244), k >> 1); if (y - h < 2) c = mix(c, 0xFFFF, 8); c = mix(c, RGB(20, 40, 100), 7); } fb[y * 128 + x] = c; } }
    dressed(fb, &big_img, 20, 44 + (int)lroundf(2.4f * sinf(s_time * 1.3f)), 1, 0, s_time * 0.42f); dressed(fb, &logo_img, 8, 6, 0, 5, s_time * 0.3f); if (rf() < 0.05f) bit(1, 18 + rf() * 16, 78, 0, -14, 2.2f, 0); bits(fb, 0.033f);
    if (fmodf(s_tt, 1.1f) < 0.8f) big_text(fb, MOTE_FONT_MED, 64, 108, RGB(255, 246, 214), "PRESS A");
}
static int wrap(uint16_t *fb, const char *s, int y, int draw) {      /* the teaching text, small letters, up to 28 to a line */
    int lines = 0; while (*s) { int n = 0, sp = 0; while (s[n] && n < 28) { if (s[n] == ' ') sp = n; n++; } if (s[n] && sp) n = sp; char b[32]; memcpy(b, s, (size_t)n); b[n] = 0; if (draw) { small(fb, 64 - n * 2 + 1, y + lines * 8 + 1, 5, b); small(fb, 64 - n * 2, y + lines * 8, 3, b); } s += n; while (*s == ' ') s++; lines++; } return lines;
}
static void card(uint16_t *fb) {
    const LevelDef *d = &LEVELS[s_lv]; int n = d->text[0] ? wrap(fb, d->text, 0, 0) : 0, h = 34 + n * 8 + (n ? 6 : 0), y = 56 - h / 2, first = s_lv % PER == 0; if (first) { h += 9; y -= 4; } int k = (int)(clampf(s_tt * 5, 0, 1) * 27); dim(fb, 0, y, 128, h, k); if (s_tt < 0.15f) return; for (int x = 0; x < 128; x++) { fb[y * 128 + x] = RGB(150, 130, 206); fb[(y + h - 1) * 128 + x] = RGB(150, 130, 206); }
    y += 5; if (first) { small(fb, 64 - (int)strlen(CHAP[chap() % 6]) * 2, y, 1, CHAP[chap() % 6]); y += 9; } big_text(fb, MOTE_FONT_MED, 64, y, RGB(255, 236, 190), d->name); y += 16; if (n) { wrap(fb, d->text, y, 1); y += n * 8 + 4; } small(fb, 64 - 14, y, 4, "A: BEGIN");
}
static void home_card(uint16_t *fb) {
    if (s_tt < 0.7f) return; dim(fb, 0, 26, 128, 62, (int)(clampf((s_tt - 0.7f) * 5, 0, 1) * 27)); if (s_tt < 0.95f) return; char b[40], n[8]; int par = (int)strlen(LEVELS[s_lv].pearlway); big_text(fb, MOTE_FONT_LARGE, 64, 31, RGB(255, 206, 110), "HOME"); strcpy(b, "IN "); strcat(b, num(n, s_turns)); strcat(b, " TURNS"); small(fb, 64 - (int)strlen(b) * 2, 50, 3, b);
    if (S.pearl) { if (s_turns <= par) strcpy(b, "WITH THE PEARL. NONE SHORTER!"); else { strcpy(b, "WITH THE PEARL. SHORTEST: "); strcat(b, num(n, par)); } small(fb, 64 - (int)strlen(b) * 2, 60, s_turns <= par ? 1 : 4, b); } else small(fb, 64 - 48, 60, 4, "THE PEARL IS STILL THERE"); small(fb, 64 - 58, 76, 4, "A: ON   B: AGAIN   MENU: MAP");
}
static NOINL void ending(uint16_t *fb) {
    int p = 0; for (int i = 0; i < NLEVEL; i++) p += (s_sv.done[i] >> 1) & 1; for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { int k = LIGHT((x + (int)(s_time * 4)), (y + (int)(s_time * 3))); uint16_t c = swatch(4, x, y); int dx = x - 64, dy = y - 70, r = dx * dx + dy * dy; c = r < 2600 ? mix(RGB(255, 190, 110), RGB(70, 30, 70), r * 32 / 2600) : mix(c, RGB(8, 8, 36), 12); if (k > 6 && r < 2600) c = mix(c, RGB(255, 240, 200), k >> 2); fb[y * 128 + x] = c; }
    for (int i = 0; i < 9; i++) { float a = i * 0.698f + s_time * 0.25f, r = 26 + 5 * sinf(s_time + i); s_wear = i & 3; s_weart = 1; s_glow = 0; s_hid = 0; spr(fb, &cuttle_img, ((int)(s_time * 6) + i) & 3, 20, 20, 64 + cosf(a) * r, 70 + sinf(a) * r * 0.8f, a + PI, 0.55f, M_SKIN); } s_wear = (int)(s_time * 0.5f) & 3; s_was = (s_wear + 3) & 3; s_weart = clampf(fmodf(s_time * 0.5f, 1) * 3, 0, 1); spr(fb, &cuttle_img, (int)(s_time * 4) & 3, 20, 20, 64, 70, sinf(s_time * 0.5f) * 0.4f, 1.3f, M_SKIN);
    big_text(fb, MOTE_FONT_LARGE, 64, 5, RGB(255, 226, 150), "HOME AT LAST"); char b[40], n[8]; strcpy(b, num(n, p)); strcat(b, " OF "); strcat(b, num(n, NLEVEL)); strcat(b, " PEARLS"); small(fb, 64 - (int)strlen(b) * 2, 112, 3, b); small(fb, 64 - (p >= NLEVEL ? 44 : 58), 120, p >= NLEVEL ? 1 : 4, p >= NLEVEL ? "EVERY PEARL IN THE SEA" : "THE REST ARE STILL DOWN THERE");
}
/* ------------------------------------------------------------ */
static void g_init(void) {
    for (int i = 0; i < 64 * 64; i++) s_light[i] = (uint8_t)(texel(&caustic_img, i & 63, i >> 6) >> 11);
    if (!mote->load || mote->load(0, &s_sv, sizeof s_sv) < (int)sizeof s_sv || s_sv.magic != MAGIC) memset(&s_sv, 0, sizeof s_sv); s_cur = s_sv.at < NLEVEL && open_level(s_sv.at) ? s_sv.at : 0; s_st = ST_TITLE; level_begin(s_cur);
#ifdef MOTE_HOST
    if (getenv("SEPIA_CHECK")) { int bad = 0; for (int i = 0; i < NLEVEL; i++) for (int w = 0; w < 2; w++) { parse(i); State s; Did d; rules_start(&L, &s); const char *p = w ? LEVELS[i].pearlway : LEVELS[i].way; int r = R_OK; for (; *p && r == R_OK; p++) r = rules_step(&L, &s, (int)(strchr("urdlAB", *p) - "urdlAB"), &d); if (r != R_WIN || *p || (w && !s.pearl)) { bad++; fprintf(stderr, "level %d way %d fails\n", i + 1, w); } } fprintf(stderr, "SEPIA_CHECK %d levels, %d bad\n", NLEVEL, bad); level_begin(s_cur); }
    if (getenv("SEPIA_OPEN")) for (int i = 0; i < NLEVEL; i++) s_sv.done[i] = (uint8_t)(1 | (i % 3 ? 2 : 0)); if (getenv("SEPIA_LEVEL")) { s_cur = atoi(getenv("SEPIA_LEVEL")) - 1; level_begin(s_cur); s_st = getenv("SEPIA_CARD") ? ST_CARD : ST_PLAY; if (getenv("SEPIA_SHOW")) { s_show = 1; s_shown = 0; if (atoi(getenv("SEPIA_SHOW")) == 2) s_sv.done[s_cur] |= 2; } } if (getenv("SEPIA_MAP")) { s_cur = atoi(getenv("SEPIA_MAP")) - 1; s_st = ST_MAP; } if (getenv("SEPIA_END")) s_st = ST_END;
#endif
}
static void g_update(float dt) { sfx_tick(dt);
    if (dt > 0.05f) dt = 0.05f; s_time += dt; s_tt += dt; const MoteInput *in = mote->input(); int A = mote_just_pressed(in, MOTE_BTN_A), B = mote_just_pressed(in, MOTE_BTN_B);
    switch (s_st) {
    case ST_TITLE: if (A && s_tt > 0.3f) { sfx(S_SKIN, 0.8f); s_st = ST_MAP; s_tt = 0; float x, y; node_xy(s_cur, &x, &y); s_scroll = clampf(y - 64, 0, NCH * BAND + 14 - 128); } break;
    case ST_MAP: map_update(in, dt); break;
    case ST_CARD: if (A && s_tt > 0.3f) { s_st = ST_PLAY; sfx(S_PICK, 0.6f); } if (B) { s_st = ST_MAP; s_tt = 0; } break;
    case ST_PLAY: if (s_pause) pause_menu(in); else play(in, dt); break;
    case ST_HOME: if (s_mv > 0) s_mv = fmaxf(0, s_mv - dt / 0.15f); if (s_tt > 1.0f) { if (s_unsaved) { s_unsaved = 0; save(); } if (B) { level_begin(s_lv); s_st = ST_PLAY; } else if (A || mote_just_pressed(in, MOTE_BTN_MENU)) { int all = 1; for (int i = 0; i < NLEVEL; i++) all &= s_sv.done[i]; if (all && !s_sv.seenend) { s_sv.seenend = 1; save(); s_st = ST_END; s_tt = 0; break; } int n = s_lv + 1; if (A && n < NLEVEL && open_level(n)) { s_cur = n; level_begin(n); s_st = ST_CARD; } else s_st = ST_MAP; s_tt = 0; } } break;
    case ST_END: if (A && s_tt > 1) { s_st = ST_MAP; s_tt = 0; } break; }
}
static void g_overlay(uint16_t *fb) {
    if (s_st == ST_TITLE) { title(fb); return; } if (s_st == ST_MAP) { map_draw(fb); return; } if (s_st == ST_END) { ending(fb); return; }
    sea(fb, 0.033f); strip(fb); if (s_st == ST_CARD) card(fb); if (s_st == ST_HOME) home_card(fb); if (s_show) { dim(fb, 0, 0, 128, 9, 18); small(fb, 64 - 44, 2, 1, "ONE WAY HOME. A: STOP"); }
    if (s_pause) { static const char *const M[4] = { "BACK TO IT", "START AGAIN", "SHOW ME", "THE MAP" }; dim(fb, 14, 18, 100, 76, 28); for (int i = 0; i < 4; i++) big_text(fb, MOTE_FONT_MED, 64, 24 + i * 17, i == s_psel ? RGB(255, 206, 110) : RGB(200, 200, 230), M[i]); }
}
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .overlay = g_overlay, .config = { .max_points = 4 } };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Sepia", "austinio7116");
MOTE_GAME_VERSION("0.1.2");
