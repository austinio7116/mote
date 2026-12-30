/*
 * Sepia — a puzzle about being seen. You are a cuttlefish: wear the ground you are on, or be out of sight.
 *   rules.c/.h   the rules on their own (the level checker in design/ is built from the same file)
 *   levels.h     generated from levels/levels.txt once every level has been solved
 *   game.c       play, sound, the strip at the bottom and the cards
 *   ground.inc, look.inc, scenes.inc   the sea bed and everything on it; the title; the map and the endings
 *   look.h       every picture, drawn by the scripts in design/look (bash design/look/make.sh)
 */
#include "mote_api.h"
#include "mote_build.h"
#include <math.h>
/* a quick sine, good to a thousandth: nothing here needs better, and the library's is slow on the Thumby Color */
static inline float qsin(float x) { x *= 0.15915494f; x -= (float)(int)x; if (x < 0) x += 1; x = x < 0.5f ? x * 2 : 1 - x * 2; float a = x < 0 ? -x : x, y = 4 * x * (1 - a), b = y < 0 ? -y : y; return y * (0.775f + 0.225f * b); }
#define sinf qsin
#define cosf(a) qsin((a) + 1.5707963f)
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
#ifdef MOTE_HOST
#define FILM (getenv("SEPIA_FILM") != 0)   /* no banner over the shown answer, for the demo video */
#define PACE (FILM && atoi(getenv("SEPIA_FILM")) > 1 ? 0.24f : 0.36f)      /* 2: a little quicker */
#else
#define FILM 0
#define PACE 0.36f
#endif
#include "rules.h"
#include "levels.h"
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
#define LIGHT(x, y) 0
static inline int hash2(int x, int y) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (int)((h ^ (h >> 16)) & 0xFF); }
#include "sounds.inc"
/* ------------------------------------------------------------ words */
static void small(uint16_t *fb, int x, int y, int col, const char *s) { for (; *s; s++, x += 4) { int c = *s; if (c >= 'a' && c <= 'z') c -= 32; if (c > 32 && c <= 95 && x > -4 && x < 128 && y >= 0 && y <= 122) mote->blit(fb, &hudfont_img, x, y, (c - 32) * 4, col * 6, 4, 6, 0, 0, 128); } }
static void big_text(uint16_t *fb, int font, int cx, int y, uint16_t col, const char *s) { const MoteFont *f = mote->ui_font(font); for (int k = 0; k < 4; k++) mote_ftextc(mote, fb, f, cx + (k == 0) - (k == 1), y + (k == 2) + (k == 3) * 2, RGB(14, 16, 44), s); mote_ftextc(mote, fb, f, cx, y, col, s); }
static char *num(char *b, int v) { char t[8]; int n = 0; if (v < 0) v = 0; do t[n++] = (char)('0' + v % 10); while ((v /= 10) && n < 7); char *p = b; while (n) *p++ = t[--n]; *p = 0; return b; }
static void dim(uint16_t *fb, int x, int y, int w, int h, int k) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) if (i >= 0 && j >= 0 && i < 128 && j < 128) fb[j * 128 + i] = mix(fb[j * 128 + i], RGB(10, 14, 40), k); }
/* ------------------------------------------------------------ what is kept */
#define MAGIC 0x53455034u
#define MAGIC2 0x53455033u          /* 0.2 to 0.4: room for 64 levels */
#define MAGIC1 0x53455032u          /* 0.1: room for 48 levels */
static struct { uint32_t magic; uint8_t done[128], best[128]; uint8_t at, seenend; } s_sv;      /* done: 1 home, 2 with the pearl; best: fewest turns with the pearl */
static void load(void) {
    struct { uint32_t magic; uint8_t done[48], best[48]; uint8_t at, seenend; } o; struct { uint32_t magic; uint8_t done[64], best[64]; uint8_t at, seenend; } o2; memset(&s_sv, 0, sizeof s_sv); if (!mote->load) return; if (mote->load(0, &s_sv, sizeof s_sv) >= (int)sizeof s_sv && s_sv.magic == MAGIC) return; memset(&s_sv, 0, sizeof s_sv);
    if (mote->load(0, &o2, sizeof o2) >= (int)sizeof o2 && o2.magic == MAGIC2) { memcpy(s_sv.done, o2.done, 60); memcpy(s_sv.best, o2.best, 60); s_sv.at = o2.at; s_sv.seenend = o2.seenend; return; }      /* and one from before the third */
    if (mote->load(0, &o, sizeof o) >= (int)sizeof o && o.magic == MAGIC1) { memcpy(s_sv.done, o.done, 30); memcpy(s_sv.best, o.best, 30); s_sv.at = o.at; s_sv.seenend = o.seenend; }      /* a game from before the second chapter carries on */
}
static int pearls(int from, int n) { int k = 0; while (n--) k += s_sv.done[from++] >> 1 & 1; return k; }
static void save(void) { s_sv.magic = MAGIC; if (mote->save) mote->save(0, &s_sv, sizeof s_sv); }
/* ------------------------------------------------------------ the level in hand */
enum { ST_TITLE, ST_MAP, ST_CARD, ST_PLAY, ST_HOME, ST_END };
static int s_st, s_lv; static float s_tt;
static Level L; static State S, P; static State s_undo[300]; static int s_nun, s_turns; static Did s_did;
static float s_mv;                  /* the turn being shown, 1 to 0 */
static int s_face, s_oldface, s_oldskin, s_queue, s_caught, s_pause, s_psel, s_show, s_shown; static float s_skt, s_fl, s_ct, s_bump, s_hold; static int s_bumpd;
#define PER 5                       /* levels to a chapter */
#define CHL 30                      /* levels on a map, in six waters: the first two chapters are a map each, the third is two */
#define CH3 60                      /* where the third chapter starts */
#define NCH 6
static const char *const CHAP[24] = { "THE TIDE POOL", "THE KELP FOREST", "THE SIGNAL", "THE HUNGRY REEF", "THE FALLEN STONES", "THE DARK WATER",
    "THE PALE SANDS", "THE INK BEDS", "THE MILL RACE", "THE BREATHING GARDEN", "THE HALL OF SHELLS", "THE MIMIC",
    "THE SHALLOWS", "THE EDDIES", "THE WHITE BANK", "THE INKWELLS", "THE WILD GARDEN", "THE CROOKED SHELLS",
    "THE COPYCATS", "THE GRAZING GROUNDS", "THE LAMP FIELD", "THE BROKEN REEF", "THE UNDERTOW", "THE LAST DEEP" };
static const uint8_t TINT[24][3] = { { 33, 33, 32 }, { 28, 33, 30 }, { 32, 30, 34 }, { 34, 32, 31 }, { 27, 30, 33 }, { 21, 24, 32 }, { 33, 32, 34 }, { 28, 28, 35 }, { 27, 33, 34 }, { 34, 34, 28 }, { 33, 28, 35 }, { 28, 29, 36 },
    { 34, 34, 31 }, { 32, 33, 35 }, { 34, 32, 33 }, { 29, 30, 34 }, { 34, 33, 30 }, { 34, 30, 33 }, { 30, 31, 35 }, { 34, 32, 30 }, { 28, 27, 33 }, { 32, 31, 32 }, { 31, 31, 36 }, { 29, 27, 35 } };
static int chap(void) { return s_lv / PER; }
static const uint8_t TUNE[24] = { M_TIDE, M_DRIFT, M_WHALES, M_REEF, M_TIDE, M_WHALES,    M_REEF, M_WHALES, M_TIDE, M_DRIFT, M_REEF, M_DRIFT,
    M_REEF, M_TIDE, M_REEF, M_WHALES, M_DRIFT, M_TIDE, M_DRIFT, M_REEF, M_WHALES, M_TIDE, M_DRIFT, M_WHALES };      /* each water has its music */
static int dark(void) { return chap() == 5 || chap() == 20; }
static void parse(int n) {
    const LevelDef *d = &LEVELS[n]; rules_parse(&L, d->map, d->skin); L.noflash = d->noflash;
}
/* ------------------------------------------------------------ painting the sea bed: soft edges, lit from the top left */
static int cell_at(int x, int y) { return (y < 0 ? 0 : y >= FH ? GH - 1 : y / CS) * GW + (x < 0 ? 0 : x >= FW ? GW - 1 : x / CS); }
static uint8_t s_gmap[FW * FH], s_light[64 * 64];      /* whose ground each pixel is; the light webs, 0..31 */
static inline int ground_at(int x, int y) { return s_gmap[y * FW + x]; }
static int8_t s_jit[FW * FH];        /* how far the edge wanders at each pixel, two to a byte: worked out once */
static void jitter(void) { for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++) {
    int jx = (int)lroundf(1.2f * sinf(y * 0.47f + x * 0.11f) + 0.6f * sinf(y * 1.1f - x * 0.23f)), jy = (int)lroundf(1.2f * sinf(x * 0.43f - y * 0.09f + 2) + 0.6f * sinf(x * 1.2f + y * 0.21f)); s_jit[y * FW + x] = (int8_t)((jx + 3) * 8 + jy + 3); } }
static uint8_t s_now[NC];            /* the ground of every cell, while painting */
static int find_ground(int x, int y) { int j = s_jit[y * FW + x]; return s_now[cell_at(x + (j >> 3) - 3, y + (j & 7) - 3)]; }      /* the cell this pixel belongs to, its edge wandering a little */
static float s_dt;                  /* how long the last frame took, for what only drifts about in the picture */
#include "ground.inc"
static inline uint16_t swatch(int t, int x, int y) { return tile(t == T_PALE ? 5 : t, x, y); }
static uint16_t rock_px(int x, int y);
static NOINL void paint(int x0, int y0, int x1, int y1) {
    for (int c = 0; c < NC; c++) s_now[c] = (uint8_t)rules_ter(&L, &S, c); const uint8_t *tn = TINT[chap() % 24]; if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > FW) x1 = FW; if (y1 > FH) y1 = FH; for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) s_gmap[y * FW + x] = (uint8_t)find_ground(x, y);
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) { int t = ground_at(x, y); uint16_t c;
        if (t == T_DEN) t = T_WALL;
        if (t == T_WALL) c = rock_px(x, y);
        else if (t == T_TRENCH) { int up = 0, ed = 9; for (int k = 1; k <= 5 && !up; k++) if (y - k >= 0 && ground_at(x, y - k) != T_TRENCH) up = k; for (int k = 1; k <= 2 && ed == 9; k++) if ((y + k < FH && ground_at(x, y + k) != T_TRENCH) || (x + k < FW && ground_at(x + k, y) != T_TRENCH) || (x >= k && ground_at(x - k, y) != T_TRENCH) || (y >= k && ground_at(x, y - k) != T_TRENCH)) ed = k;      /* a hole: a pale lip, a lit wall going down, then deep blue with sparks in it */
            int h = hash2(x, y); c = mix(RGB(0, 22, 64), RGB(0, 60, 128), (y % CS) * 2); if (h > 247) c = RGB(90, 220, 240); if (up > 1) c = mix(RGB(70, 120, 170), c, up * 6); if (ed == 1) c = RGB(196, 226, 232); }
        else { int run = t >= T_CUR && t < T_BUD, own = L.ter[cell_at(x, y)]; if (run) { c = mix(RGB(20, 96, 150), RGB(40, 150, 190), hash2(x >> 1, y >> 1) >> 4); t = T_CUR; } else c = swatch(t, x, y); if (own == T_PALE && t < T_WALL) c = mix(c, 0xFFFF, (x + y) % 5 == 0 ? 15 : 3); int sh = 0; for (int k = 1; k <= 5 && !sh; k++) { int u = y - k >= 0 ? ground_at(x, y - k) : T_WALL; if (u == T_WALL || u == T_DEN) sh = 17 - k * 3; } if (!sh) { int u = x > 1 ? ground_at(x - 2, y) : T_WALL; if (u == T_WALL || u == T_DEN) sh = 8; } if (sh) c = mix(c, RGB(20, 22, 66), sh);
            if (!run && ((x + 1 < FW && ground_at(x + 1, y) != t) || (y + 1 < FH && ground_at(x, y + 1) != t))) c = mix(c, RGB(24, 30, 70), 8); { int gx = (x + 2) % CS, gy = (y + 2) % CS; if ((gx == 1 || gx == 2) && (gy == 1 || gy == 2)) c = mix(c, RGB(24, 30, 70), 13); } }
        s_field[y * FW + x] = mul(c, tn[0], tn[1], tn[2]); }
}
static void paint_cells(int x0, int y0, int x1, int y1) { paint(x0 * CS - 8, y0 * CS - 8, x1 * CS + CS + 8, y1 * CS + CS + 8); }
/* running water: chevrons sliding the way it goes */
static inline uint16_t race(uint16_t c, int x, int y, int d) {
    int a = d == D_UP ? -y : d == D_DOWN ? y : d == D_LEFT ? -x : x, g = d & 1 ? y : x, b = g % CS - 7; if (b < 0) b = -b - 1;
    static int8_t w[128]; static float at = -1; if (at != s_time) { at = s_time; for (int i = 0; i < 128; i++) w[i] = (int8_t)lroundf(1.1f * sinf(i * 0.52f + s_time * 2.6f) + 0.7f * sinf(i * 1.13f - s_time * 1.9f)); }
    int run = a * 4 + b * b * 4 / 9 + w[g] * 4 - (int)(s_time * 76) + 5600, n = run / 52, q = 51 - run % 52; int gap = hash2(g >> 1, n & 63);      /* q: how far behind a crest, in quarters */
    c = mix(c, RGB(8, 44, 104), 5 + (q > 40 ? 9 : 0));
    if (q < 4) return gap > 44 ? mix(c, RGB(246, 255, 255), 29) : mix(c, RGB(130, 220, 240), 18); if (q < 9) return mix(c, RGB(150, 236, 248), 22); if (q < 26) { c = mix(c, RGB(64, 184, 224), 18 - (q - 8) * 2 / 3 * 1); if (gap > 196 && (q >> 2 & 1)) c = mix(c, 0xFFFF, 14); return c; }
    return c;
}
/* ------------------------------------------------------------ the cuttlefish's coat */
static int s_wear, s_was, s_hid; static float s_weart, s_glow;       /* what the cuttlefish wears, and how far a change has spread */
static const uint8_t *s_tint;
#define HERE 3.0f
static float s_here; static int s_lit;       /* a new level opens with you flashing from colour to colour, so you know where you are; it stops when you move */
static uint16_t here_col(void) { static const uint8_t C[4][3] = { { 255, 90, 170 }, { 255, 226, 70 }, { 70, 240, 255 }, { 255, 255, 255 } }; float t = s_here * 3.4f; int i = (int)t & 3, j = (i + 1) & 3; float f = clampf((t - floorf(t)) * 3 - 1, 0, 1); return RGB((int)lerpf(C[i][0], C[j][0], f), (int)lerpf(C[i][1], C[j][1], f), (int)lerpf(C[i][2], C[j][2], f)); }
static void cell_xy(int c, float *x, float *y) { *x = OX + (c % GW) * CS + CS * 0.5f; *y = (c / GW) * CS + CS * 0.5f; }
static float turn(float a, float b, float t) { float d = b - a; while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI; return a + d * t; }
typedef struct { float x, y, vx, vy, t, max; uint16_t c; uint8_t kind; } Bit; static Bit s_bit[160]; static int s_nbit;      /* 0 a speck, 1 a bubble, 2 a ring */
static void bit(int kind, float x, float y, float vx, float vy, float t, uint16_t c) { Bit *b = &s_bit[s_nbit]; s_nbit = (s_nbit + 1) % 160; b->x = x; b->y = y; b->vx = vx; b->vy = vy; b->t = b->max = t; b->c = c; b->kind = (uint8_t)kind; }
static uint32_t s_rn = 77; static float rf(void) { s_rn ^= s_rn << 13; s_rn ^= s_rn >> 17; s_rn ^= s_rn << 5; return (s_rn & 0xFFFF) / 65535.0f; }
static void burst(int c, uint16_t col, int n) { float x, y; cell_xy(c, &x, &y); for (int i = 0; i < n; i++) bit(0, x + rf() * 8 - 4, y + rf() * 8 - 4, rf() * 30 - 15, rf() * 30 - 15, 0.4f + rf() * 0.4f, col); }
static void bits(uint16_t *fb, float dt) {
    for (int i = 0; i < 160; i++) { Bit *b = &s_bit[i]; if (b->t <= 0) continue; b->t -= dt; b->x += b->vx * dt; b->y += b->vy * dt; b->vx *= 0.94f; if (b->kind != 1) b->vy *= 0.94f; int x = (int)b->x, y = (int)b->y; float u = 1 - b->t / b->max;
        if (b->kind >= 3) { int ink_ = b->kind == 3; float r = ink_ ? 1.5f + 6.5f * sqrtf(u) : 1.0f + 2.6f * u; int k = (int)((ink_ ? 26 : 13) * (1 - u) * (u < 0.1f ? u * 10 : 1)), R = (int)r + 1; for (int q = -R; q <= R; q++) for (int p = -R; p <= R; p++) { float d = sqrtf((float)(p * p + q * q)) / r; if (d >= 1) continue; int px = x + p, py = y + q; if (px < 0 || py < 0 || px > 127 || py >= FH) continue; fb[py * 128 + px] = mix(fb[py * 128 + px], b->c, (int)(k * (1 - d * d))); } continue; }
        if (b->kind == 2) { float r = 3 + u * 16; for (int k = 0; k < 40; k++) { int px = (int)(b->x + cosf(k * 0.157f) * r), py = (int)(b->y + sinf(k * 0.157f) * r); if (px >= 0 && py >= 0 && px < 128 && py < FH) fb[py * 128 + px] = mix(fb[py * 128 + px], b->c, (int)(26 * (1 - u))); } continue; }
        if (x < 0 || y < 0 || x > 126 || y > FH - 2) continue; if (b->kind == 1) { fb[y * 128 + x] = mix(fb[y * 128 + x], RGB(220, 250, 255), 20); if (b->max > 1.6f) { fb[y * 128 + x + 1] = mix(fb[y * 128 + x + 1], RGB(200, 240, 255), 10); fb[(y + 1) * 128 + x] = mix(fb[(y + 1) * 128 + x], RGB(200, 240, 255), 10); } } else { fb[y * 128 + x] = b->c; if (u < 0.5f) fb[y * 128 + x + 1] = b->c; } }
}
/* ------------------------------------------------------------ who is looking where */
static inline int lane(int a, int w, int k0);
#ifdef MOTE_HOST
static int s_beam = -1;
#define BEAM (s_beam < 0 ? (s_beam = getenv("SEPIA_BEAM") ? atoi(getenv("SEPIA_BEAM")) : 3) : s_beam)
#else
#define BEAM 3
#endif
/* where an eel is looking. The ground under it keeps its colours: only small bright marks, each with its shade, run away from the eel */
static NOINL void beam(uint16_t *fb, const State *s, int i, uint16_t col, int hot, float grow) {
    int d = s->cdir[i], n = 0; uint8_t at[100], way[100]; at[0] = s->cpos[i]; way[0] = (uint8_t)d; for (int q = rules_look(&L, s, at[0], &d); q >= 0 && n < 98; q = rules_look(&L, s, q, &d)) { if (rules_opaque(&L, s, q)) break; n++; at[n] = (uint8_t)q; way[n] = (uint8_t)d; }
    int len = (int)(n * CS * grow), go = (int)(s_time * (hot ? 44 : 16)); for (int a = 0; a < len; a++) { int e0 = (a + 7) / CS, o = (a + 7) % CS; d = way[e0]; float x, y; cell_xy(at[e0], &x, &y); int dx = d == 1 ? 1 : d == 3 ? -1 : 0, dy = d == 2 ? 1 : d == 0 ? -1 : 0;
        for (int w = -6; w <= 5; w++) { int e = w < 0 ? -1 - w : w; int px = (int)x + dx * o + (dy ? w : 0) - (dx < 0), py = (int)y + dy * o + (dx ? w : 0) - (dy < 0); if (px < 0 || py < 0 || px > 127 || py >= FH) continue; uint16_t *f = &fb[py * 128 + px]; const uint16_t sh = RGB(10, 12, 48);
            if (BEAM == 1) { int p = (a + 7000 - go) % 7; if (p < 2 && e == 0) *f = mix(*f, col, 30); else if ((p < 2 && e == 1) || ((p == 2 || p == 6) && e == 0)) *f = mix(*f, sh, 17); }
            else if (BEAM == 2) { int p = (a + 5600 - go * 2) % 28, k = e < 3 ? 9 : e < 4 ? 6 : e < 5 ? 3 : 0; if (k && p < 6) k += 3; if (k) *f = lift(*f, k); if (e == 5) *f = mix(*f, sh, 9); if (hot && e < 5) *f = mix(*f, col, 9); }
            else if (BEAM == 3) { static const uint8_t C[6] = { 0, 0, 1, 2, 4, 9 }; int p = (a + C[e] + 7000 - go) % 10; if (e < 5 && p == 0) *f = mix(*f, col, 32 - e * 2); else if (e < 5 && (p == 9 || p == 1)) *f = mix(*f, sh, p == 9 ? 20 - e * 2 : 9); }      /* an arc of light with its shade before and behind it, so it shows on pale ground too */
            else { int p = (a + 7000 - go) % 7; if (e == 4 && p < 4) *f = mix(*f, col, 27); else if (e == 5 && p < 4) *f = mix(*f, sh, 16); } } }
}
#define LOOKS(k) ((k) != C_PARROT && (k) != C_MIMIC)
static int s_mface, s_moldface;      /* which way the mimics last swam */
/* where you are on the screen, part way through a turn: a current is a second leg */
static void you_xy(float t, float *x, float *y) { float u, v; cell_xy(P.pos, &u, &v); cell_xy(S.pos, x, y); if (s_mv > 0 && (s_did.ev & E_DRIFT)) { float a, b; cell_xy(s_did.mid, &a, &b); if (t < 0.5f) { t = ease(t * 2); *x = lerpf(u, a, t); *y = lerpf(v, b, t); } else { t = ease(t * 2 - 1); *x = lerpf(a, *x, t); *y = lerpf(b, *y, t); } return; } t = ease(t); *x = lerpf(u, *x, t); *y = lerpf(v, *y, t); }
/* a cloud of ink: thick at first, ragged at the end, with a bubble in it for each turn it has left */
static NOINL void ink(uint16_t *fb, int i, int left, float open) {
    float cx, cy; cell_xy(L.ipos[i], &cx, &cy); float r = 22.5f * open; for (int y = (int)cy - 23; y <= (int)cy + 23; y++) { if (y < 0 || y >= FH) continue; for (int x = (int)cx - 23; x <= (int)cx + 23; x++) { if (x < 0 || x > 127) continue; float dx = fabsf(x - cx), dy = fabsf(y - cy), q = (dx > dy ? dx : dy) + 0.35f * (dx < dy ? dx : dy) * 0.5f + 1.8f * sinf(x * 0.35f + s_time * 1.3f + y * 0.22f) + 1.2f * sinf(y * 0.5f - s_time * 1.7f); if (q > r) continue; int n = LIGHT(x + (int)(s_time * 3), y - (int)(s_time * 2)), k = 30 - (4 - left) * 2; uint16_t in = n > 9 ? RGB(52, 34, 104) : n > 5 ? RGB(24, 14, 56) : RGB(8, 4, 24); if (q > r - 1.6f) { in = RGB(176, 140, 255); k = 25 - (4 - left) * 3; } else if (q > r - 3.2f) in = RGB(84, 56, 160); fb[y * 128 + x] = mix(fb[y * 128 + x], in, k); } }
    for (int k = 0; k < left; k++) { int x = (int)cx - left * 3 + 3 + k * 6, y = (int)cy - 17 < 2 ? (int)cy + 16 : (int)cy - 16; for (int q = -1; q <= 1; q++) for (int p = -1; p <= 1; p++) if (x + p >= 0 && x + p < 128 && y + q >= 0 && y + q < FH) fb[(y + q) * 128 + x + p] = p + q < 0 ? 0xFFFF : RGB(190, 170, 255); }
}
static void clouds(uint16_t *fb, const State *a, const State *b, float t) { for (int i = 0; i < L.ni; i++) { int n = b->ink[i] > 1 ? b->ink[i] - 1 : 0, o = a->ink[i] > 1; if (n) ink(fb, i, n, o ? 1 : ease(clampf(t * 1.3f, 0, 1))); else if (o && t < 1) ink(fb, i, 1, 1 - t); } }
#include "look.inc"
static void garden(uint16_t *fb, int was, int now, float t) {      /* flowers: three turns shut, three open. They really open and fold, over weed and over coral */
    if (!L.garden) return; for (int c = 0; c < NC; c++) if (L.ter[c] >= T_BUD) { float x, y; int o = L.ter[c] == T_BLOOM ? BREATH : 0, a = (was + o) % (2 * BREATH), b = (now + o) % (2 * BREATH), f = t < 0.35f ? a : b; if (a != b && t >= 0.35f && t < 0.75f) f = b == BREATH ? 6 : b == 0 ? 7 : b; cell_xy(c, &x, &y); int w = ((int)(s_time * 3) + c * 5) & 3; pic(fb, N_bud, N_budP, f * 4 + w, x + 1, y + 2, 1, Q_SHADE); pic(fb, N_bud, N_budP, f * 4 + w, x, y, 1, Q_PLAIN); }
}
static NOINL void sea(uint16_t *fb, float dt) {
    bed_new(fb); float t = 1 - s_mv, e = ease(t), x, y, u, v;
    if (dark()) { you_xy(t, &x, &y); for (int j = 0; j < FH; j += 1) for (int i = 0; i < 128; i++) { int dx = i - (int)x, dy = j - (int)y, r = dx * dx + dy * dy; if (r > 1500) { int k = (r - 1500) / 260; fb[j * 128 + i] = mix(fb[j * 128 + i], RGB(6, 10, 44), k > 12 ? 12 : k); } } }
    for (int c = 0; c < NC; c++) if (L.ter[c] == T_DEN) { cell_xy(c, &x, &y); pic(fb, N_den, N_denP, (int)(s_time * 3) & 7, x, y, 1, Q_ROCK); if (s_st == ST_HOME && s_tt > 0.2f && s_tt < 1.22f) { static const int8_t E[6][2] = { { -4, -1 }, { -4, -2 }, { -2, -1 }, { -2, -2 }, { 1, 2 }, { 3, 2 } }; for (int e = 0; e < 6; e++) { int px = (int)x + E[e][0], py = (int)y + E[e][1]; if (py >= 0) fb[py * 128 + px] = RGB(8, 10, 38); } } }
    garden(fb, P.clock, S.clock, t);
    int ahead = s_st == ST_PLAY && !s_pause && !s_show && mote_pressed(mote->input(), MOTE_BTN_RB) && s_mv <= 0;
    if (ahead) { State n = S; Did d; memset(&d, 0, sizeof d); rules_fish(&L, &n, 0, 1, &d); rules_sea(&L, &n, &d); if (n.clock / BREATH != S.clock / BREATH) for (int c = 0; c < NC; c++) if (L.ter[c] >= T_BUD) { int g = rules_ter(&L, &n, c); for (int j = 0; j < CS; j++) for (int q = 0; q < CS; q++) if ((q + j) & 1) fb[(c / GW * CS + j) * 128 + OX + c % GW * CS + q] = swatch(g, c % GW * CS + q, c / GW * CS + j); }
        if (n.pos != S.pos) { cell_xy(n.pos, &x, &y); cuttle(fb, 0, x, y, s_face * PI / 2, 1, Q_GHOST); } clouds(fb, &n, &n, 1); for (int i = 0; i < L.nc; i++) { if (LOOKS(L.kind[i])) beam(fb, &n, i, RGB(206, 190, 255), 0, 1); cell_xy(n.cpos[i], &x, &y); crit(fb, L.kind[i], i, x, y, (L.kind[i] == C_MIMIC ? s_mface : n.cdir[i]) * PI / 2, Q_GHOST); } }
    else for (int i = 0; i < L.nc; i++) if (LOOKS(L.kind[i])) { int hot = s_caught && s_did.seer == i, moved = S.cpos[i] != P.cpos[i] || S.cdir[i] != P.cdir[i]; beam(fb, &S, i, hot ? RGB(255, 84, 84) : RGB(255, 255, 244), hot, moved ? e : 1); }
    for (int i = 0; i < L.ni; i++) if (!P.ink[i] && (!S.ink[i] || t < 0.5f)) { cell_xy(L.ipos[i], &x, &y); pic(fb, N_sac, N_sacP, (int)(s_time * 6 + i * 3) & 7, x + 1, y + 2, 1, Q_SHADE); pic(fb, N_sac, N_sacP, (int)(s_time * 6 + i * 3) & 7, x, y, 1, Q_PLAIN); }
    if (!ahead) clouds(fb, &P, &S, t);
    if (L.pearl != NOWHERE && !(t < 0.6f ? P.pearl : S.pearl)) { cell_xy(L.pearl, &x, &y); pearl(fb, x, y); sheen(fb, x, y); float g = fmodf(s_time, 2.4f); if (g < 0.5f) { int n = (int)(5.5f * sinf(g * 2 * PI)); for (int q = -n; q <= n; q++) { soft(fb, (int)x - 2 + q, (int)y - 2, 0xFFFF, 30 - abs(q) * 4); soft(fb, (int)x - 2, (int)y - 2 + q, 0xFFFF, 30 - abs(q) * 4); } } }
    for (int i = 0; i < L.nb; i++) { int b = S.b[i], a = P.b[i]; if ((b & 0x80) && (t >= 1 || a == b)) continue; cell_xy(a & 0x7F, &u, &v); cell_xy(b & 0x7F, &x, &y); x = lerpf(u, x, e); y = lerpf(v, y, e); float sc = (b & 0x80) ? 1 - 0.3f * t : 1; { int k = L.bkind[i]; static uint8_t ax[MAXB]; if (fabsf(x - u) > 0.01f) ax[i] = 1; else if (fabsf(y - v) > 0.01f) ax[i] = 0; int f = k == B_FALL, sf = k ? f : ax[i] * 8 + ((int)((ax[i] ? x : y) / 5.8f + 64) & 7); const uint8_t *m = k ? N_mirror : N_stone; const uint16_t *mp = k ? N_mirrorP : N_stoneP; pic(fb, m, mp, sf, x + 2, y + 3, sc, Q_SHADE); pic(fb, m, mp, sf, x, y, sc, Q_PLAIN); if (k) { int g = (int)(s_time * 14 + i * 9) % 40; if (g < 9) { int px = (int)x - 4 + g, py = (int)y + (f ? -4 + g : 4 - g); if (px > 0 && px < 127 && py > 0 && py < FH - 1) { fb[py * 128 + px] = 0xFFFF; fb[py * 128 + px - 1] = 0xFFFF; fb[(py - 1) * 128 + px] = 0xFFFF; } } } } }
    /* you: a shadow, a skin, two eyes */
    { you_xy(t, &x, &y); if (s_bump > 0) { float q = sinf(s_bump / 0.14f * PI) * 2; x += (s_bumpd == 1) * q - (s_bumpd == 3) * q; y += (s_bumpd == 2) * q - (s_bumpd == 0) * q; } float a = turn(s_oldface * PI / 2, s_face * PI / 2, clampf(t * 1.8f, 0, 1)), sc = 1; int st = 0; s_dive.pic = 0; if (s_st == ST_HOME) { int dr = (s_did.ev & E_DRIFT) != 0; float u, v, hx, hy, q = s_tt - dr * 0.14f; cell_xy(P.pos, &x, &y); cell_xy(dr ? s_did.mid : P.pos, &u, &v); cell_xy(S.pos, &hx, &hy); if (q < 0) { x = lerpf(u, x, -q / 0.14f); y = lerpf(v, y, -q / 0.14f); } else { int k = (int)(q / 0.05f), w = fabsf(hx - u) > fabsf(hy - v) ? (hx > u ? 1 : 3) : hy > v ? 2 : 0; if (k >= DIVEN) sc = 0; else { s_dive.pic = N_dive + (w * DIVEN + k) * 576; s_dive.hx = (int)floorf(hx + 0.5f); s_dive.hy = (int)floorf(hy + 0.5f); x = hx + (w == 1 ? N_diveP[k] : w == 3 ? -N_diveP[k] : 0); y = hy + (w == 2 ? N_diveP[k] : w == 0 ? -N_diveP[k] : 0); }
        if (q > 1.32f) for (int i = 0; i < 4; i++) { int px = (int)hx - 2 + (i & 1) * 2, py = (int)hy - 4 + (i >> 1); if (q > 1.4f || i > 1) if (py >= 0) fb[py * 128 + px] = RGB(255, 244, 184); } } }
      int lies = rules_ter(&L, &S, S.pos) == S.skin && s_st != ST_HOME; s_hid = lies; s_tint = TINT[chap() % 24]; s_wear = S.skin; s_was = s_oldskin; s_weart = s_skt; s_glow = clampf(s_fl * 2, 0, 1); st = s_mv > 0 ? (int)(s_time * 22) & 7 : (int)(s_time * 6) & 7; if (sc > 0.05f) { cuttle(fb, st, x + 2, y + 2, a, sc, Q_SHADE); s_lit = s_here > 0 ? (int)(26 * clampf(s_here * 3, 0, 1)) : 0; { static float still, gap, q = -1; still = s_mv > 0 || s_skt < 1 ? 0 : still + s_dt; gap += s_dt;      /* the rings: every ten seconds, and when you rest, after four and then every six, to show where you are */
        if (q >= 0) { q += s_dt; if (q > 1.3f) q = -1; } else if (gap > 10 || (still > 4 && gap > 6)) { q = 0; gap = 0; } s_rings = q >= 0 && s_st != ST_HOME ? q / 1.3f : -1; } cuttle(fb, st, x, y, a, sc, Q_PLAIN); s_rings = -1; if (lies && s_wear == T_WEED) weeds(fb, S.pos, 14, 16); if (sc == 1) eyes(fb, s_dive.pic ? s_dive.pic : N_cuttle + (way8(a) * 8 + st) * 576, (int)floorf(x + 0.5f), (int)floorf(y + 0.5f), a, Q_PLAIN); s_lit = 0; } s_tint = 0; s_dive.pic = 0; }
    for (int i = 0; i < L.nc; i++) { int k = L.kind[i], h = k == C_PIKE ? 24 : 20; cell_xy(P.cpos[i], &u, &v); cell_xy(S.cpos[i], &x, &y); x = lerpf(u, x, e); y = lerpf(v, y, e); float a = k == C_MIMIC ? turn(s_moldface * PI / 2, s_mface * PI / 2, clampf(t * 1.8f, 0, 1)) : turn(P.cdir[i] * PI / 2, S.cdir[i] * PI / 2 + 0.001f, e); (void)h; crit(fb, k, i, x + (k == C_EEL ? 1 : 2), y + (k == C_EEL ? 2 : 4), a, Q_SHADE); crit(fb, k, i, x, y, a, Q_PLAIN);
        if (s_caught && s_did.seer == i) { int by = (int)y - 16 - (int)(2 * fabsf(sinf(s_time * 12))); if (by < 0) by = (int)y + 9; dim(fb, (int)x - 2, by, 5, 9, 26); for (int q = 1; q < 8; q++) if (q != 5) for (int p = -1; p < 1; p++) if (by + q < 128) fb[(by + q) * 128 + (int)x + p + 1] = RGB(255, 90, 80); } }
    if (s_fl > 0.1f) { cell_xy(S.pos, &x, &y); float r = (0.45f - s_fl) * 420; if (!rules_inked(&L, &S, S.pos)) for (int z = 0; z < 4; z++) { int d = z, n = 0; uint8_t at[100], way[100]; at[0] = S.pos; way[0] = (uint8_t)d; for (int q = rules_look(&L, &S, S.pos, &d); q >= 0 && n < 98; q = rules_look(&L, &S, q, &d)) { int fish = rules_creature(&L, &S, q) >= 0; if (rules_opaque(&L, &S, q) && !fish) break; n++; at[n] = (uint8_t)q; way[n] = (uint8_t)d; if (fish) break; }
        int len = n * CS; for (int a = 6; a < len && a < r; a++) if (r - a < 34) { int m = a / CS, o = a % CS; d = way[m]; cell_xy(at[m], &x, &y); int px = (int)x + (d == 1 ? o : d == 3 ? -o : 0), py = (int)y + (d == 2 ? o : d == 0 ? -o : 0), k = 30 - (int)(r - a) * 26 / 34; for (int w = -2; w <= 2; w++) { int qx = px + (d & 1 ? 0 : w), qy = py + (d & 1 ? w : 0); if (qx >= 0 && qy >= 0 && qx < 128 && qy < FH) fb[qy * 128 + qx] = mix(fb[qy * 128 + qx], a & 4 ? RGB(150, 255, 244) : RGB(255, 170, 226), abs(w) == 2 ? k / 2 : k); } } } }
    if (s_here > 0) { cell_xy(S.pos, &x, &y); float f = fmodf(HERE - s_here, 1.0f), r = 30 - 18 * clampf(f * 1.5f, 0, 1); int k = (int)(28 * clampf(s_here * 3, 0, 1) * clampf((1 - f) * 3, 0, 1)); uint16_t c = here_col(); for (int j = (int)(y - r) - 2; j <= (int)(y + r) + 2; j++) for (int i = (int)(x - r) - 2; i <= (int)(x + r) + 2; i++) { if (i < 0 || j < 0 || i > 127 || j >= FH) continue; float q = fabsf(sqrtf((i - x) * (i - x) + (j - y) * (j - y)) - r); if (q < 1.1f) fb[j * 128 + i] = mix(fb[j * 128 + i], c, k); else if (q < 2.1f) fb[j * 128 + i] = mix(fb[j * 128 + i], RGB(14, 14, 44), k / 2); } }      /* rings closing in on you */
    shoals(fb, dt); if (rf() < dt * 1.3f) bit(1, rf() * 128, FH - 2, 0, -8 - rf() * 8, 1 + rf() * 1.6f, 0); if (s_fl > 0.05f) { float gx, gy; you_xy(t, &gx, &gy); glow(fb, gx, gy, (int)(34 - s_fl * 40), RGB(190, 255, 246), (int)(s_fl * 40)); } bits(fb, dt);
}
/* ------------------------------------------------------------ the strip at the bottom */
static void disc_skin(uint16_t *fb, int cx, int cy, int r, int t) { for (int y = -r - 1; y <= r + 1; y++) for (int x = -r - 1; x <= r + 1; x++) { int d = x * x + y * y; if (cx + x < 0 || cy + y < 0 || cx + x > 127 || cy + y > 127) continue; if (d <= r * r) fb[(cy + y) * 128 + cx + x] = t <= T_SLATE ? swatch(t, x + 20, y + 20) : RGB(236, 226, 236); else if (d <= (r + 1) * (r + 1) + 1) fb[(cy + y) * 128 + cx + x] = RGB(250, 240, 214); } }
static NOINL void strip(uint16_t *fb) {
    for (int y = FH; y < 128; y++) for (int x = 0; x < 128; x++) fb[y * 128 + x] = y == FH ? RGB(96, 84, 150) : mix(RGB(30, 28, 70), RGB(14, 14, 44), (y - FH) * 2); char b[24], n[8]; disc_skin(fb, 8, 120, 5, S.skin);
    small(fb, 17, 114, 3, LEVELS[s_lv].name); strcpy(b, "TURN "); strcat(b, num(n, s_turns)); small(fb, 17, 121, 4, b); if (S.pearl) { fb[117 * 128 + 122] = 0xFFFF; for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) if (x * x + y * y < 6) fb[(116 + y) * 128 + 122 + x] = x + y < -1 ? 0xFFFF : RGB(206, 214, 246); } else if (L.pearl != NOWHERE) for (int k = 0; k < 12; k++) fb[(116 + (int)lroundf(2 * sinf(k * 0.5236f))) * 128 + 122 + (int)lroundf(2 * cosf(k * 0.5236f))] = RGB(110, 104, 160);
    if (L.garden) for (int k = 0; k < BREATH - S.clock % BREATH; k++) for (int q = 0; q < 3; q++) for (int p = 0; p < 3; p++) fb[(122 + q) * 128 + 54 + k * 5 + p] = (p == 1 || q == 1) ? RGB(255, 150, 190) : RGB(120, 60, 110);      /* turns until the garden breathes */
    if (!L.noflash) small(fb, 72, 121, 1, "B FLASH"); if (s_nun) small(fb, 104, 121, 4, "LB<");
}
/* ------------------------------------------------------------ playing */
static void level_begin(int n) { s_lv = n; s_sv.at = (uint8_t)n; parse(n); rules_start(&L, &S); P = S; s_nun = 0; s_turns = 0; s_mv = 0; s_skt = 1; s_fl = 0; s_caught = 0; s_ct = 0; s_queue = -1; s_pause = 0; s_show = 0; s_bump = 0; s_oldskin = S.skin; s_face = 0; for (int d = 0; d < 4; d++) { int q = rules_next(S.pos, d); if (q >= 0 && L.ter[q] < T_WALL) { s_face = d; break; } } s_oldface = s_face; s_mface = s_moldface = 0; s_here = HERE; memset(s_bit, 0, sizeof s_bit); paint(0, 0, FW, FH); }
static int s_unsaved, s_new3;      /* new3: this was the last pearl of the first chapter */
static void repaint_from(const State *a, const State *b) {      /* only the blocks of cells that changed: a garden is spread all over the board */
    uint8_t ch[NC]; for (int c = 0; c < NC; c++) ch[c] = rules_ter(&L, a, c) != rules_ter(&L, b, c);
    for (int c = 0; c < NC; c++) if (ch[c]) { int x0 = c % GW, y0 = c / GW, x1 = x0, y1 = y0, ok = 1; while (x1 + 1 < GW && ch[y0 * GW + x1 + 1]) x1++;
        while (ok && y1 + 1 < GH) { for (int x = x0; x <= x1; x++) if (!ch[(y1 + 1) * GW + x]) ok = 0; if (ok) y1++; }
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) ch[y * GW + x] = 0; paint_cells(x0, y0, x1, y1); }
}
static void back(void) { if (!s_nun) return; State o = S; S = s_undo[--s_nun]; if (s_turns) s_turns--; P = S; s_mv = 0; s_skt = 1; s_caught = 0; s_fl = 0; repaint_from(&o, &S); }
static void act(int a) {
    State n = S; int r = rules_step(&L, &n, a, &s_did); if (r == R_NO) { if (a < 4) { s_oldface = s_face = a; s_bump = 0.14f; s_bumpd = a; sfx(S_BUMP, 0.5f); } return; }
    if (s_nun == 300) { memmove(s_undo, s_undo + 1, sizeof(State) * 299); s_nun--; } s_undo[s_nun++] = S; P = S; S = n; s_turns++; if (s_here > 0.3f) s_here = 0.3f; s_mv = 1; s_oldface = s_face; if (a < 4) { s_face = a; sfx(S_SWIM, 0.35f); }
    if (s_did.ev & E_SKIN) { s_oldskin = P.skin; s_skt = 0; sfx(S_SKIN, 0.7f); } if (s_did.ev & E_FLASH) { s_fl = 0.45f; sfx(S_FLASH, 0.7f); float x, y; cell_xy(S.pos, &x, &y); bit(2, x, y, 0, 0, 0.4f, 0xFFFF); }
    { float x, y; cell_xy(P.pos, &x, &y); if (S.pos != P.pos) { static const int8_t V[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } }; int g = rules_ter(&L, &P, P.pos); uint16_t c = g == T_SAND ? RGB(250, 228, 176) : g == T_PALE ? 0xFFFF : g == T_WEED ? RGB(120, 220, 110) : g == T_CORAL ? RGB(255, 176, 170) : RGB(190, 214, 236); for (int i = 0; i < 9; i++) bit(4, x + rf() * 9 - 4.5f, y + rf() * 9 - 4.5f, -V[a & 3][0] * (6 + rf() * 16) + rf() * 14 - 7, -V[a & 3][1] * (6 + rf() * 16) + rf() * 14 - 7, 0.35f + rf() * 0.4f, c); if (rf() < 0.6f) bit(1, x, y, rf() * 6 - 3, -9 - rf() * 8, 1.7f, 0); }
      if (s_did.ev & E_SKIN) { cell_xy(S.pos, &x, &y); static const uint16_t G[4] = { RGB(255, 226, 160), RGB(130, 230, 110), RGB(255, 140, 150), RGB(160, 190, 240) }; for (int i = 0; i < 18; i++) { float q = i * 0.349f, v = 24 + rf() * 22; bit(0, x + cosf(q) * 5, y + sinf(q) * 5, cosf(q) * v, sinf(q) * v, 0.25f + rf() * 0.3f, G[S.skin & 3]); } bit(2, x, y, 0, 0, 0.35f, G[S.skin & 3]); }
      if (s_did.ev & E_FLASH) { cell_xy(S.pos, &x, &y); bit(2, x, y, 0, 0, 0.6f, RGB(150, 255, 244)); }
      if (s_did.ev & E_PUSH) { cell_xy(S.pos, &x, &y); for (int i = 0; i < 12; i++) bit(4, x + rf() * 12 - 6, y + 3 + rf() * 5, rf() * 34 - 17, rf() * 20 - 10, 0.4f + rf() * 0.4f, RGB(236, 220, 190)); } }
    s_moldface = s_mface; if (s_did.ev & E_MIMIC) s_mface = a; if (s_did.ev & E_INK) sfx(S_BURST, 0.8f); if (s_did.ev & (E_DRIFT | E_CARRY)) sfx(S_GUSH, 0.5f); if (s_did.ev & E_DYE) sfx(S_DYE, 0.7f);
    if (s_did.ev & E_PUSH) sfx(S_PUSH, 0.7f); if (s_did.ev & E_PEARL) { sfx(S_PEARL, 0.8f); burst(S.pos, RGB(255, 236, 250), 14); } if (s_did.ev & E_EAT) sfx(S_MUNCH, 0.6f);
    if (r == R_WIN) { s_st = ST_HOME; s_tt = 0; sfx(S_HOME, 0.9f); int f = 1 | (S.pearl ? 2 : 0), had = pearls(0, CHL); if (!s_show) s_sv.done[s_lv] |= f; s_new3 = had < CHL && pearls(0, CHL) == CHL; s_unsaved = !s_show; if (!s_show && S.pearl && (!s_sv.best[s_lv] || s_turns < s_sv.best[s_lv])) s_sv.best[s_lv] = (uint8_t)(s_turns > 250 ? 250 : s_turns); }
    else if (r == R_SEEN) { s_caught = 1; s_ct = 0; float x, y; cell_xy(S.pos, &x, &y); for (int i = 0; i < 46; i++) { float q = rf() * 6.283f, v = 8 + rf() * 40; bit(3, x + cosf(q) * 3, y + sinf(q) * 3, cosf(q) * v, sinf(q) * v, 0.55f + rf() * 0.6f, i % 3 ? RGB(22, 12, 46) : RGB(78, 48, 130)); } }
}
static int open_level(int n) { if (n < PER) return 1; int c = n / PER, k = 0; if (n >= CH3) { if (pearls(0, CHL) < CHL) return 0; if (n < CH3 + PER) return 1; }      /* the third: once every pearl of the first is found */ else if (n >= CHL) { for (int i = 0; i < CHL; i++) if (!(s_sv.done[i] & 1)) return 0; if (n < CHL + PER) return 1; }      /* the second chapter: once all of the first is done */ for (int i = (c - 1) * PER; i < c * PER; i++) k += s_sv.done[i] & 1; return k >= 3; }      /* three of a chapter open the next */
static void play(const MoteInput *in, float dt) {
    if (s_here > 0) s_here -= dt;
    if (s_bump > 0) s_bump -= dt; if (s_fl > 0) s_fl -= dt; if (s_skt < 1) s_skt = fminf(1, s_skt + dt * 3.4f);
    if (s_mv > 0) { float o = s_mv; s_mv -= dt / (s_did.ev & E_FLASH ? 0.34f : s_did.ev & E_DRIFT ? 0.27f : 0.15f); if (s_mv <= 0) { s_mv = 0; repaint_from(&P, &S); if (s_did.ev & E_EAT) for (int c = 0; c < NC; c++) if (rules_ter(&L, &P, c) == T_CORAL && rules_ter(&L, &S, c) == T_SAND) burst(c, RGB(250, 120, 130), 8); if (s_did.ev & E_BREATH) sfx(S_BREATH, 0.5f); if (s_did.ev & E_DYE) { static const uint16_t G[4] = { RGB(250, 226, 170), RGB(120, 210, 120), RGB(255, 140, 140), RGB(150, 160, 210) }; for (int c = 0; c < NC; c++) if (L.ter[c] == T_PALE && P.dye[L.patch[c]] != S.dye[L.patch[c]]) burst(c, G[S.skin & 3], 4); } if (s_did.ev & E_FILL) { sfx(S_DROP, 0.8f); for (int i = 0; i < L.nb; i++) if (S.b[i] != P.b[i]) burst(S.b[i] & 0x7F, RGB(150, 170, 220), 12); } if (s_caught) sfx(S_SEEN, 0.8f); P = S; s_oldface = s_face; } (void)o; }
    if (s_caught) { if (s_mv <= 0) { s_ct += dt; if (s_ct > 0.75f) { back(); s_queue = -1; } } return; }
    if (s_show) { if (mote_just_pressed(in, MOTE_BTN_A) || mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_MENU)) { level_begin(s_lv); return; } s_hold += dt; const char *w = s_sv.done[s_lv] & 2 || !LEVELS[s_lv].way[0] ? LEVELS[s_lv].pearlway : LEVELS[s_lv].way; if (s_mv <= 0 && s_hold > PACE && w[s_shown]) { s_hold = 0; act((int)(strchr("urdlAB", w[s_shown++]) - "urdlAB")); if (s_st == ST_HOME) {
#ifdef MOTE_HOST
            if (getenv("SEPIA_SHOW")) fprintf(stderr, "SEPIA_HOME level %d turns %d pearl %d par %d\n", s_lv + 1, s_turns, S.pearl, (int)strlen(w));
#endif
            if (!FILM) { s_st = ST_PLAY; level_begin(s_lv); } } } return; }
    if (mote_just_pressed(in, MOTE_BTN_MENU)) { s_pause = 1; s_psel = 0; sfx(S_PICK, 0.6f); return; }
    static const uint8_t K[6] = { MOTE_BTN_UP, MOTE_BTN_RIGHT, MOTE_BTN_DOWN, MOTE_BTN_LEFT, MOTE_BTN_A, MOTE_BTN_B }; for (int k = 0; k < 6; k++) if (mote_just_pressed(in, K[k])) { s_queue = k; s_hold = 0; }
    static float un; if (mote_pressed(in, MOTE_BTN_LB)) { if (mote_just_pressed(in, MOTE_BTN_LB)) un = 0; un -= dt; if (un <= 0 && s_mv <= 0 && s_nun) { back(); sfx(S_UNDO, 0.5f); un = mote_just_pressed(in, MOTE_BTN_LB) ? 0.32f : 0.11f; } s_queue = -1; return; }
    if (s_mv > 0) return; if (s_queue >= 0) { int a = s_queue; s_queue = -1; act(a); return; }
    int h = -1; for (int k = 0; k < 4; k++) if (mote_pressed(in, K[k])) h = k; if (h >= 0) { s_hold += dt; if (s_hold > 0.20f) { State n = S; Did d; int r = rules_step(&L, &n, h, &d); if (r == R_OK && !(d.ev & (E_PUSH | E_PEARL | E_DYE | E_INK | E_DRIFT))) act(h); else if (r == R_WIN) act(h); } }      /* holding a direction keeps you swimming, but never into someone's sight */
}
static void pause_menu(const MoteInput *in) {
    int n = 5; if (mote_just_pressed(in, MOTE_BTN_DOWN)) { s_psel = (s_psel + 1) % n; sfx(S_PICK, 0.5f); } if (mote_just_pressed(in, MOTE_BTN_UP)) { s_psel = (s_psel + n - 1) % n; sfx(S_PICK, 0.5f); } if (mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_MENU)) { s_pause = 0; return; }
    if (s_psel == 4) { const int l = mote_just_pressed(in, MOTE_BTN_LEFT); if (l || mote_just_pressed(in, MOTE_BTN_RIGHT) || mote_just_pressed(in, MOTE_BTN_A)) { music_turn(l ? -1 : 1); sfx(S_PICK, 0.5f); } return; }
    if (mote_just_pressed(in, MOTE_BTN_A)) { s_pause = 0; sfx(S_PICK, 0.7f); if (s_psel == 1) level_begin(s_lv); else if (s_psel == 2) { level_begin(s_lv); s_show = 1; s_shown = 0; s_hold = -0.4f; } else if (s_psel == 3) { s_st = ST_MAP; s_tt = 0; } }
}
/* ------------------------------------------------------------ the map: six waters, going down */
static int s_cur; static float s_scroll;
#define BAND 74
#define PAGE (s_cur / CHL)
#define FOOT (PAGE == 0 ? 52 : PAGE == 1 ? 34 : 14)      /* the first two maps end with the way to the next chapter */
#define DEPTH (NCH * BAND + FOOT)
static int turn_page(int d) { int g = PAGE + d; if (g < 0 || g * CHL >= NLEVEL || !open_level(g * CHL)) return 0; s_cur = g * CHL; for (int i = 0; i < CHL; i++) if (open_level(g * CHL + i) && !(s_sv.done[g * CHL + i] & 1)) { s_cur += i; break; } return 1; }      /* to the first level there still to do */
static void node_xy(int i, float *x, float *y) { i %= CHL; int c = i / PER, k = i % PER; *x = 16 + (c & 1 ? PER - 1 - k : k) * 24; *y = c * BAND + 44 + 9 * sinf(k * 1.5f + c * 2.1f); }
static void map_update(const MoteInput *in, float dt) {
    int o = s_cur, c = o / PER, back_ = (c % NCH) & 1; if (mote_just_pressed(in, MOTE_BTN_RIGHT)) s_cur += back_ ? -1 : 1; if (mote_just_pressed(in, MOTE_BTN_LEFT)) s_cur += back_ ? 1 : -1; if (mote_just_pressed(in, MOTE_BTN_DOWN)) s_cur = (c + 1) * PER + PER - 1 - o % PER; if (mote_just_pressed(in, MOTE_BTN_UP)) s_cur = (c - 1) * PER + PER - 1 - o % PER; if (s_cur / CHL > o / CHL) s_cur = (o / CHL + 1) * CHL;
    { const int d = mote_just_pressed(in, MOTE_BTN_RB) - mote_just_pressed(in, MOTE_BTN_LB); if (d) { s_cur = o; if (!turn_page(d)) sfx(S_BUMP, 0.5f); } }
    if (s_cur < 0 || s_cur >= NLEVEL || !open_level(s_cur)) { if (s_cur != o) sfx(S_BUMP, 0.5f); s_cur = o; } if (s_cur != o) sfx(S_SWIM, 0.5f); float x, y; node_xy(s_cur, &x, &y); if (s_cur / CHL != o / CHL) { s_scroll = s_cur > o ? y - 104 : y - 24; sfx(S_GUSH, 0.6f); }
    int foot = PAGE < 2 && s_cur / PER % NCH == NCH - 1; s_scroll = lerpf(s_scroll, foot ? DEPTH - 128 : clampf(y - 64, 0, NCH * BAND + 14 - 128), fminf(1, 7 * dt));
    if (mote_just_pressed(in, MOTE_BTN_A) && s_tt > 0.2f) { sfx(S_SKIN, 0.7f); level_begin(s_cur); s_st = ST_CARD; s_tt = 0; save(); } if (mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_MENU)) { s_st = ST_TITLE; s_tt = 0; }
}
#include "scenes.inc"
/* ------------------------------------------------------------ title, cards, the way home */
static int wrap_(uint16_t *fb, const char *s, int y, int draw, int most) {
    int lines = 0; while (*s) { int n = 0, sp = 0; while (s[n] && n < most) { if (s[n] == ' ') sp = n; n++; } if (s[n] && s[n] != ' ' && sp) n = sp; char b[32]; memcpy(b, s, (size_t)n); b[n] = 0; if (draw) { small(fb, 64 - n * 2 + 1, y + lines * 8 + 1, 5, b); small(fb, 64 - n * 2, y + lines * 8, 3, b); } s += n; while (*s == ' ') s++; lines++; } return lines;
}
static int wrap(uint16_t *fb, const char *s, int y, int draw) {      /* the teaching text, small letters, up to 28 to a line, the lines as even as they can be */
    int most = 28; const int n = wrap_(fb, s, 0, 0, 28); while (most > 16 && wrap_(fb, s, 0, 0, most - 1) == n) most--; return wrap_(fb, s, y, draw, most);
}
static void card(uint16_t *fb) {
    const LevelDef *d = &LEVELS[s_lv]; int n = d->text[0] ? wrap(fb, d->text, 0, 0) : 0, h = 34 + n * 8 + (n ? 6 : 0), y = 56 - h / 2, first = s_lv % PER == 0; if (first) { h += 9; y -= 4; } if (s_lv == CHL || s_lv == CH3) { h += 9; y -= 4; } int k = (int)(clampf(s_tt * 5, 0, 1) * 27); dim(fb, 0, y, 128, h, k); if (s_tt < 0.15f) return; for (int x = 0; x < 128; x++) { fb[y * 128 + x] = RGB(150, 130, 206); fb[(y + h - 1) * 128 + x] = RGB(150, 130, 206); }
    y += 5; if (s_lv == CHL || s_lv == CH3) { const char *w = s_lv == CHL ? "CHAPTER TWO" : "CHAPTER THREE"; small(fb, 64 - (int)strlen(w) * 2, y, 3, w); y += 9; } if (first) { small(fb, 64 - (int)strlen(CHAP[chap() % 24]) * 2, y, 1, CHAP[chap() % 24]); y += 9; } big_text(fb, MOTE_FONT_MED, 64, y, RGB(255, 236, 190), d->name); y += 16; if (n) { wrap(fb, d->text, y, 1); y += n * 8 + 4; } small(fb, 64 - 14, y, 4, "A: BEGIN");
}
static void home_card(uint16_t *fb) {
    if (s_tt < 1.75f) return; dim(fb, 0, 26, 128, 62, (int)(clampf((s_tt - 1.75f) * 5, 0, 1) * 27)); if (s_tt < 1.95f) return; char b[40], n[8]; int par = (int)strlen(LEVELS[s_lv].pearlway); big_text(fb, MOTE_FONT_LARGE, 64, 31, RGB(255, 206, 110), "HOME"); strcpy(b, "IN "); strcat(b, num(n, s_turns)); strcat(b, " TURNS"); small(fb, 64 - (int)strlen(b) * 2, 50, 3, b);
    if (S.pearl) { if (s_turns <= par) strcpy(b, "PEARL FOUND. FEWEST TURNS!"); else { strcpy(b, "PEARL FOUND. FEWEST TURNS: "); strcat(b, num(n, par)); } small(fb, 64 - (int)strlen(b) * 2, 60, s_turns <= par ? 1 : 4, b); } else small(fb, 64 - 50, 60, 4, "YOU LEFT THE PEARL BEHIND"); if (s_new3) small(fb, 64 - 48, 68, 1, "YOU OPENED CHAPTER THREE"); small(fb, 64 - 60, s_new3 ? 78 : 76, 4, "A: NEXT   B: AGAIN   MENU: MAP");
}
/* ------------------------------------------------------------ */
static void g_init(void) {
    jitter(); music_start();
    for (int i = 0; i < 64 * 64; i++) s_light[i] = 0;
    load(); s_cur = s_sv.at < NLEVEL && open_level(s_sv.at) ? s_sv.at : 0; s_st = ST_TITLE; level_begin(s_cur);
#ifdef MOTE_HOST
    if (getenv("SEPIA_CHECK")) { int bad = 0; for (int i = 0; i < NLEVEL; i++) for (int w = 0; w < 2; w++) { parse(i); State s; Did d; rules_start(&L, &s); const char *p = w ? LEVELS[i].pearlway : LEVELS[i].way; int r = R_OK; for (; *p && r == R_OK; p++) r = rules_step(&L, &s, (int)(strchr("urdlAB", *p) - "urdlAB"), &d); if (r != R_WIN || *p || (w && !s.pearl)) { bad++; fprintf(stderr, "level %d way %d fails\n", i + 1, w); } } fprintf(stderr, "SEPIA_CHECK %d levels, %d bad\n", NLEVEL, bad); level_begin(s_cur); }
    if (getenv("SEPIA_OPEN")) for (int i = 0; i < (atoi(getenv("SEPIA_OPEN")) > 1 ? atoi(getenv("SEPIA_OPEN")) : NLEVEL); i++) s_sv.done[i] = (uint8_t)(1 | (i % 3 || getenv("SEPIA_PEARLS") ? 2 : 0)); if (getenv("SEPIA_LEVEL")) { s_cur = atoi(getenv("SEPIA_LEVEL")) - 1; level_begin(s_cur); s_st = getenv("SEPIA_CARD") ? ST_CARD : ST_PLAY; if (getenv("SEPIA_SHOW")) { s_show = 1; s_shown = 0; if (atoi(getenv("SEPIA_SHOW")) == 2) s_sv.done[s_cur] |= 2; } } if (getenv("SEPIA_MAP")) { s_cur = atoi(getenv("SEPIA_MAP")) - 1; s_st = ST_MAP; } if (getenv("SEPIA_HOME")) { const int k = atoi(getenv("SEPIA_HOME")); s_st = ST_HOME; s_tt = 0; S.pearl = k > 1; s_turns = k > 2 ? 3 : 123; } if (getenv("SEPIA_END")) { s_st = ST_END; s_cur = (atoi(getenv("SEPIA_END")) - 1) * CHL; }
#endif
}
static void g_update(float dt) { sfx_tick(dt); music_want = (int8_t)TUNE[s_cur / PER % 24]; if (music_hush > 0 && (s_hush -= dt) <= 0) music_hush = 0;
    if (dt > 0.05f) dt = 0.05f; s_dt = dt; s_time += dt; s_tt += dt; const MoteInput *in = mote->input(); int A = mote_just_pressed(in, MOTE_BTN_A), B = mote_just_pressed(in, MOTE_BTN_B);
    switch (s_st) {
    case ST_TITLE: if (A && s_tt > 0.3f) { sfx(S_SKIN, 0.8f); s_st = ST_MAP; s_tt = 0; float x, y; node_xy(s_cur, &x, &y); s_scroll = clampf(y - 64, 0, NCH * BAND + 14 - 128); } break;
    case ST_MAP: map_update(in, dt); break;
    case ST_CARD: if (A && s_tt > 0.3f) { s_st = ST_PLAY; sfx(S_PICK, 0.6f); } if (B) { s_st = ST_MAP; s_tt = 0; } break;
    case ST_PLAY: if (s_pause) pause_menu(in); else play(in, dt); break;
    case ST_HOME: { static float was; if (was < 1.18f && s_tt >= 1.18f) { float x, y; cell_xy(S.pos, &x, &y); for (int i = 0; i < 16; i++) { float q = rf() * 6.283f, v = 5 + rf() * 15; bit(i & 1, x + cosf(q) * 3, y + sinf(q) * 3, cosf(q) * v, sinf(q) * v, 0.5f + rf() * 0.8f, i % 3 ? RGB(150, 236, 240) : RGB(255, 255, 240)); } } was = s_tt; } if (s_mv > 0) s_mv = fmaxf(0, s_mv - dt / 0.15f); if (s_tt > 1.6f) { if (s_unsaved) { s_unsaved = 0; save(); } if (B) { level_begin(s_lv); s_st = ST_PLAY; } else if (A || mote_just_pressed(in, MOTE_BTN_MENU)) { int two = s_lv < CH3 ? s_lv / CHL : 2, all = 1; for (int i = two * CHL; i < (two < 2 ? two * CHL + CHL : NLEVEL); i++) all &= s_sv.done[i]; if (all && !(s_sv.seenend >> two & 1)) { s_sv.seenend |= (uint8_t)(1 << two); s_cur = s_lv; save(); s_st = ST_END; s_tt = 0; break; } int n = s_lv + 1; if (A && n < NLEVEL && n != CHL && n != CH3 && open_level(n)) { s_cur = n; level_begin(n); s_st = ST_CARD; } else s_st = ST_MAP; s_tt = 0; } } break;
    case ST_END: if (A && s_tt > 1) { if (PAGE < 2) s_cur = PAGE * CHL + CHL - 1; s_st = ST_MAP; s_tt = 0; } break; }
}
static void g_overlay(uint16_t *fb) {
    if (s_st == ST_TITLE) { title_new(fb); return; } if (s_st == ST_MAP) { map_draw(fb); return; } if (s_st == ST_END) { ending(fb); return; }
    sea(fb, s_dt * 2); strip(fb); if (s_st == ST_CARD) card(fb); if (s_st == ST_HOME) home_card(fb); if (s_show && !FILM) { dim(fb, 0, 0, 128, 9, 18); small(fb, 64 - 54, 2, 1, "SHOWING A SOLUTION. A: STOP"); }
    if (s_pause) { const char *const M[5] = { "RESUME", "RESTART", "SOLUTION", "MAP", MUSIC_[s_music] }; dim(fb, 10, 14, 108, 90, 28); for (int i = 0; i < 5; i++) big_text(fb, MOTE_FONT_MED, 64, 20 + i * 16, i == s_psel ? RGB(255, 206, 110) : RGB(200, 200, 230), M[i]); }
}
static const MoteGameVtbl k_vtbl = { .init = g_init, .update = g_update, .overlay = g_overlay, .config = { .max_points = 4 } };
static const MoteGameVtbl *mote_game_vtbl(void) { return &k_vtbl; }
MOTE_GAME_META("Sepia", "austinio7116");
MOTE_GAME_VERSION("0.5.0");
