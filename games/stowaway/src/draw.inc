/* The picture: back, ground, things, hero, dust, and the little row of numbers. */
#include "hudfont.h"
#include "hero_pack.h"
#include "ter1.h"
#include "ter3.h"
#include "ter5.h"
#include "ter4.h"
#include "live.h"
#include "gear.h"
#include "vend.h"
#include "works.h"
#include "glider.h"
#include "foes.h"
#include "ter0.h"
#include "ter2.h"
#include "things0.h"
#include "things1.h"
#include "things2.h"
#include "boss.h"
#include "big6.h"
typedef struct { uint16_t o; uint8_t w, h, ax, ay; } Runs;      /* a picture made of runs of one colour */
#include "giant.h"
#include "arms.h"
#include "big8.h"
#include "big9.h"
#include "big10.h"
#include "great_meta.h"
static const uint16_t *big_pal(int k); static int big_paln(int k); static void great_front(uint16_t *fb);
#include "logo.h"
#include "things3.h"
static const MoteImage *const TER[6] = { &ter0_img, &ter1_img, &ter2_img, &ter3_img, &ter4_img, &ter5_img }, *const THING[4] = { &things0_img, &things1_img, &things2_img, &things3_img };
#include "pics.inc"
#define SCENE (s_homely ? 5 : s_theme >= NTHEME ? SKIN : s_lay && s_world == 3 ? 4 : s_world)      /* behind the hull of the ship is somewhere else altogether */
#define OUTSIDE (s_homely ? 9 : s_theme >= NTHEME ? SKIN : SCENE == 3 && !s_course && s_theme ? 4 + s_theme : SCENE)      /* another world outside the window of each kind of deck */
static const char *const PLACE[4] = { "THE COMET", "THE DERELICT", "THE BLACK HOLE", "THE SEED SHIP" };
static const uint16_t SCARF[4][2] = { { RGB(240, 72, 72), RGB(168, 32, 60) }, { RGB(255, 216, 88), RGB(208, 136, 40) }, { RGB(255, 212, 80), RGB(216, 144, 48) }, { RGB(80, 240, 216), RGB(40, 152, 168) } };
static const uint16_t TOOL[4][3] = { { RGB(240, 248, 255), RGB(152, 168, 192), RGB(255, 255, 255) }, { RGB(255, 208, 136), RGB(168, 112, 72), RGB(200, 248, 120) }, { RGB(255, 208, 72), RGB(232, 88, 72), RGB(255, 255, 255) }, { RGB(200, 216, 248), RGB(84, 96, 140), RGB(128, 255, 232) } };
static uint16_t s_pals[4 * 256 + 4 * 64]; static uint16_t *const s_pal[8] = { s_pals, s_pals + 256, s_pals + 512, s_pals + 768, s_pals + 1024, s_pals + 1088, s_pals + 1152, s_pals + 1216 }; static int s_palw = -1; static int s_cx, s_cy;      /* the colours are kept in memory: looking them up in flash is slow */
#define P(n) { n##_pal, sizeof n##_pal }
static const struct { const uint16_t *p; uint16_t n; } PAL[4][10] = { { { 0, 0 }, { 0, 0 }, { 0, 0 }, P(hero3) }, { P(ter0), P(ter1), P(ter2), P(ter3), P(ter4), P(ter5) }, { P(things0), P(things1), P(things2), P(things3) }, { P(back0), P(back1), P(back2), P(back3), P(back4), P(back5), P(back6), P(back7), P(back8), P(back9) } };
static const uint8_t TINT[5][3] = { { 27, 35, 27 }, { 21, 34, 37 }, { 44, 27, 20 }, { 38, 34, 25 }, { 35, 23, 39 } };      /* each kind of deck has its light */
static int sunk(void); static uint16_t grey(uint16_t c);
static void load_pal(void) {
    int now = s_world * 2 + s_lay + s_theme * 16 + (s_course ? 256 : 0) + s_homely * 512 + sunk() * 1024 + (is_boss(s_deck) ? (s_boss.kind + 1) * 2048 : 0); if (s_palw == now) return; s_palw = now; _Static_assert(sizeof live_pal <= 128 && sizeof gear_pal <= 128 && sizeof boss_pal <= 128 && sizeof foes_pal <= 128, "small art has 64 colours at most"); memcpy(s_pal[4], live_pal, sizeof live_pal); memcpy(s_pal[5], gear_pal, sizeof gear_pal); memcpy(s_pal[6], big_pal(is_boss(s_deck) ? s_boss.kind : SWALLOW), big_paln(is_boss(s_deck) ? s_boss.kind : SWALLOW)); memcpy(s_pal[7], foes_pal, sizeof foes_pal);
    for (int k = 0; k < 4; k++) { int w = k == 3 ? OUTSIDE : k == 1 ? SCENE : k == 2 ? SKIN : s_world; memcpy(s_pal[k], PAL[k][w].p, PAL[k][w].n); if (k != 1 || s_homely || s_lay || s_course || SCENE != 3) continue; for (int i = 0; i < PAL[k][w].n / 2; i++) { uint16_t c = s_pal[k][i]; if (c == 0xF81F || c == 0x07E0) continue; const uint8_t *q = TINT[s_theme]; int r = (c >> 11) * q[0] >> 5, g = (c >> 5 & 63) * q[1] >> 5, b = (c & 31) * q[2] >> 5; s_pal[k][i] = (uint16_t)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b)); } }
    if (sunk()) for (int i = 0; i < 256; i++) if (s_pal[3][i] != 0xF81F) s_pal[3][i] = grey(s_pal[3][i]);
}
/* the painting behind the five kinds of deck is greyer and darker than the hull in front of it, so that you see what is hull (his choice, F of six).
 * BW_LOOK=1: nowhere, 2: everywhere, to compare */
static int sunk(void) {
#ifdef MOTE_HOST
    static int n = -1; if (n < 0) n = getenv("BW_LOOK") ? atoi(getenv("BW_LOOK")) : 0; if (n) return n == 2;
#endif
    return s_scene == PLAY && !s_lay && !s_homely && !s_course && s_theme < NTHEME;
}
static NOINL uint16_t grey(uint16_t c) { float r = (c >> 11) / 31.f, g = (c >> 5 & 63) / 63.f, b = (c & 31) / 31.f, l = .3f * r + .59f * g + .11f * b; r = (l + (r - l) * .35f) * .62f; g = (l + (g - l) * .35f) * .62f; b = (l + (b - l) * .35f) * .68f; return (uint16_t)((int)(r * 31 + .5f) << 11 | (int)(g * 63 + .5f) << 5 | (int)(b * 31 + .5f)); }
static inline uint16_t blend(uint16_t d, uint16_t c, int k) { uint32_t a = (d | (uint32_t)d << 16) & 0x07E0F81Fu, b = (c | (uint32_t)c << 16) & 0x07E0F81Fu; a = (a + (((b - a) * (uint32_t)k) >> 5)) & 0x07E0F81Fu; return (uint16_t)(a | a >> 16); }
/* the painting without its fine dots: 17 x 12 of its colours, and everything between them mixed */
static NOINL void back_soft(uint16_t *fb, int ox, int oy) {
    const uint8_t (*c)[17] = PIC_SOFT[OUTSIDE]; const uint16_t *p = s_pal[3]; uint16_t row[17]; for (int y = 0; y < 128; y++) { int Y = s_flip ? 175 - y - oy : y + oy, j = Y >> 4, v = (Y & 15) * 2, k = j < 11 ? j + 1 : 11; for (int i = 0; i < 17; i++) row[i] = blend(p[c[j][i]], p[c[k][i]], v); uint16_t *d = fb + y * 128; int i = ox / 12, f = ox % 12; for (int x = 0; x < 128; x++) { d[x] = blend(row[i], row[i + 1], f * 8 / 3); if (++f == 12) { f = 0; i++; } } }
}
static HOT(back) void back(uint16_t *fb, int ox, int oy) {
    const uint8_t *all = pic(OUTSIDE); if (!all) { back_soft(fb, ox, oy); return; } for (int y = 0; y < 128; y++) { uint16_t *d = fb + y * 128; int o = (s_flip ? 175 - y - oy : y + oy) * 192 + ox; const uint8_t *s = all + o; const uint16_t *p = s_pal[3]; for (int x = 0; x < 128; x += 4, s += 4, d += 4) { d[0] = p[s[0]]; d[1] = p[s[1]]; d[2] = p[s[2]]; d[3] = p[s[3]]; } }
}
/* a piece of the ground picture; with an edge picture over it when ex >= 0 */
static HOT(piece) void piece(uint16_t *fb, int x, int y, int sx, int sy, int ex, int ey, int half) {
    const uint8_t *q = TER[SCENE]->indices; const uint16_t *p = s_pal[1]; int x0 = x < 0 ? -x : 0, x1 = x + 6 > 128 ? 128 - x : 6, y0 = y < 0 ? -y : 0, y1 = y + 6 > 128 ? 128 - y : 6;
    for (int j = y0; j < y1; j++) { uint16_t *d = fb + (y + j) * 128 + x; const uint8_t *s = q + (sy + j) * 96 + sx; if (ex < 0) { if (half) for (int i = x0; i < x1; i++) d[i] = blend(p[s[i]], p[s[i + 48]], half); else for (int i = x0; i < x1; i++) d[i] = p[s[i]]; continue; } const uint8_t *e = q + (ey + j) * 96 + ex; for (int i = x0; i < x1; i++) { uint16_t c = p[e[i]]; if (c == 0xF81F) c = p[s[i]]; else if (c == 0x07E0) continue; d[i] = c; } }
}
/* how far inside the rock each quarter tile is: the light goes in a little way and fades. Worked out again only when the ground changes */
static int rock(int x, int y) { char c = at(x, y); return c == '#' || c == 'w'; }
static int dark(int x, int y) { return (unsigned)x < MW * 2 && (unsigned)y < MH * 2 ? s_dark[y][x] : 32; }
static NOINL void darken(void) {
    int x0 = s_dug == 1 ? 0 : s_dug0x * 2 - 5, y0 = s_dug == 1 ? 0 : s_dug0y * 2 - 5, x1 = s_dug == 1 ? s_lw * 2 : s_dug1x * 2 + 7, y1 = s_dug == 1 ? s_lh * 2 : s_dug1y * 2 + 7; s_dug = 0; if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > MW * 2) x1 = MW * 2; if (y1 > MH * 2) y1 = MH * 2;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) { if (!rock(x >> 1, y >> 1)) { s_dark[y][x] = 0; continue; } int best = 99; for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) { int d = i * i + j * j; if (d < best && d <= 20 && !rock((x + i + 2) / 2 - 1, (y + j + 2) / 2 - 1)) best = d; } s_dark[y][x] = (uint8_t)(best <= 4 ? 0 : best <= 8 ? 9 : best <= 10 ? 16 : best <= 16 ? 24 : 32); }
}
static HOT(trim) void trim(uint16_t *fb, int x, int y, int sx, int sy, int w) { const uint8_t *q = TER[SCENE]->indices; const uint16_t *p = s_pal[1]; for (int j = 0; j < 8; j++) { if ((unsigned)(y + j) >= 128) continue; for (int i = 0; i < w; i++) { uint16_t c = p[q[(sy + j) * 96 + sx + i]]; if (c != 0xF81F && (unsigned)(x + i) < 128) fb[(y + j) * 128 + x + i] = c; } } }
static HOT(ground) void ground(uint16_t *fb) {
    int x0 = s_cx / T, y0 = s_cy / T; for (int ty = y0; ty <= y0 + 11; ty++) for (int tx = x0; tx <= x0 + 11; tx++) {
        int X = tx * T - s_cx, Y = ty * T - s_cy, me = rock(tx, ty), n = rock(tx, ty - 1), s = rock(tx, ty + 1), v = (tx * 7 + ty * 13) % 5;
        if (!me) { if (s && at(tx, ty) != '^' && v < 3) trim(fb, X, Y + 4, (tx & 1) * 12, 54, 12); if (n && v > 1 && at(tx, ty) != 'H') trim(fb, X, Y, 24 + (tx & 1) * 12, 54, 12); continue; }
        int w = rock(tx - 1, ty), e = rock(tx + 1, ty), nw = rock(tx - 1, ty - 1), ne = rock(tx + 1, ty - 1), sw = rock(tx - 1, ty + 1), se = rock(tx + 1, ty + 1);
        for (int k = 0; k < 4; k++) { int r = k & 1, b = k >> 1, H = r ? e : w, V = b ? s : n, D = b ? (r ? se : sw) : (r ? ne : nw), px = tx * T + r * 6, py = ty * T + b * 6, ex = -1, ey = 0; if (!H && !V) { ex = 60 + k * 6; ey = 48; } else if (!V) { ex = (b ? 24 : 0) + px % 24; ey = 48; } else if (!H) { ex = r ? 54 : 48; ey = 48 + py % 24; } else if (!D) { ex = 60 + k * 6; ey = 54; }
            int dk = dark(tx * 2 + r, ty * 2 + b);
            piece(fb, X + r * 6, Y + b * 6, px % 48 + (dk == 32 ? 48 : 0), py % 48, ex, ey, dk == 32 ? 0 : dk); }
    }
}
/* part of a picture, seen from either side; tall: 256 is its true height, and the feet stay where they are. lit 1: all white */
static int s_vf;      /* upside down */
static HOT(spr) void spr(uint16_t *fb, const MoteImage *m, const uint16_t *p, int sx, int sy, int w, int hh, int x, int y, int flip, int tall, int lit) {
    int out = hh * tall >> 8, step = tall == 256 ? 256 : (hh << 8) / (out ? out : 1); y += hh - out;
    for (int j = 0; j < out; j++) { int Y = y + j; if ((unsigned)Y >= 128) continue; int o = (sy + (s_vf ? hh - 1 - (j * step >> 8) : j * step >> 8)) * m->w + sx; const uint8_t *s = m->indices; uint16_t *d = fb + Y * 128; for (int i = 0; i < w; i++) { int X = x + i, u = o + (flip ? w - 1 - i : i); if ((unsigned)X >= 128) continue; uint16_t c = p[m->format == 2 ? s[u] : u & 1 ? s[u >> 1] & 15 : s[u >> 1] >> 4]; if (c != 0xF81F) d[X] = lit ? 0xFFFF : c; } }
}
/* the hero's sheet is packed: see assets/pack_hero.py. Drawn as spr() draws a cell of 24 x 20 */
static inline int hero_at(int cell, int row, int a, int b) { int k = row * HERO_COLS + cell; a -= HERO_CELL[k].x; b -= HERO_CELL[k].y; int w = HERO_CELL[k].w; return (unsigned)a < (unsigned)w && (unsigned)b < HERO_CELL[k].h ? HERO_PIX[HERO_CELL[k].o + b * w + a] : HERO_KEY; }
static void hero_spr(uint16_t *fb, const uint16_t *p, int cell, int row, int x, int y, int flip, int tall, int lit) {
    int out = 20 * tall >> 8, step = tall == 256 ? 256 : (20 << 8) / (out ? out : 1); y += 20 - out;
    for (int j = 0; j < out; j++) { int Y = y + j; if ((unsigned)Y >= 128) continue; int b = s_vf ? 19 - (j * step >> 8) : j * step >> 8; for (int i = 0; i < 24; i++) { int X = x + i; if ((unsigned)X >= 128) continue; int q = hero_at(cell, row, flip ? 23 - i : i, b); if (q != HERO_KEY) fb[Y * 128 + X] = lit ? 0xFFFF : p[q]; } }
}
static void thing(uint16_t *fb, int cx, int cy, int x, int y, int flip) { spr(fb, THING[SKIN], s_pal[2], cx * 16, cy * 16, 16, 16, x - s_cx, y - s_cy, flip, 256, 0); }
static HOT(glow) void glow(uint16_t *fb, int cx, int cy, int r, uint16_t c, int k) { int rr = r * r; for (int y = -r; y <= r; y++) { int Y = cy + y; if ((unsigned)Y >= 128) continue; for (int x = -r; x <= r; x++) { int X = cx + x, d = x * x + y * y; if (d >= rr || (unsigned)X >= 128) continue; int q = (rr - d) * k / rr * 4 + ((X ^ Y) & 1) * 2 + (Y & 1); q >>= 2; if (q > 0) fb[Y * 128 + X] = blend(fb[Y * 128 + X], c, q); } } }
static HOT(disc) void disc(uint16_t *fb, int cx, int cy, int r, uint16_t c, int k) { int rr = r * r + r; for (int y = -r; y <= r; y++) { int Y = cy + y; if ((unsigned)Y >= 128) continue; for (int x = -r; x <= r; x++) { int X = cx + x; if (x * x + y * y > rr || (unsigned)X >= 128) continue; fb[Y * 128 + X] = k >= 32 ? c : blend(fb[Y * 128 + X], c, k); } } }
/* a burst: torn at the rim, white hot, then yellow, orange, red, and burning out from the middle; age 0 to 1 */
static HOT(fire) void fire(uint16_t *fb, int cx, int cy, int R, float age, float p) {
    static const uint16_t C[5] = { RGB(84, 36, 52), RGB(200, 52, 40), RGB(255, 136, 40), RGB(255, 222, 96), RGB(255, 255, 236) }; float grow = age < .3f ? .45f + age * 1.9f : 1.02f, ir = 1.f / (R * grow), hole = age > .3f ? (age - .3f) * 2.1f : 0;
    for (int y = -R - 3; y <= R + 3; y++) { int Y = cy + y; if ((unsigned)Y >= 128) continue; float wy = fsin(y * .47f + p) * .55f; for (int x = -R - 3; x <= R + 3; x++) { int X = cx + x; if ((unsigned)X >= 128) continue; float d = sqrtf((float)(x * x + y * y)) * ir; if (d > 1.3f) continue;
        float n = fsin(x * .52f - p * 1.7f + wy) * fsin(y * .43f + p + x * .16f) + .8f * fsin(x * .83f - p + y * .13f) * fsin(y * .9f + x * .21f + p * 2.3f), v = 1.18f - d * d * .95f + n * .25f - age * .75f - (d < 1 ? hole * (1 - d) * 1.5f : 0); if (v <= .1f) continue; int i = v > .92f ? 4 : v > .7f ? 3 : v > .47f ? 2 : v > .26f ? 1 : 0; uint16_t *q = &fb[Y * 128 + X]; *q = i ? C[i] : blend(*q, C[0], 20); } }
}
static HOT(puff) void puff(uint16_t *fb, int cx, int cy, int r, uint16_t c, int k) { int rr = r * r + r; for (int y = -r; y <= r; y++) { int Y = cy + y; if ((unsigned)Y >= 128) continue; for (int x = -r; x <= r; x++) { int X = cx + x; if (x * x + y * y > rr || (unsigned)X >= 128) continue; uint16_t *q = &fb[Y * 128 + X]; *q = blend(*q, x + y > r / 2 ? blend(c, RGB(60, 40, 64), 14) : c, k); } } }      /* smoke, lit from the upper left */
static inline void dot(uint16_t *fb, int x, int y, uint16_t c) { if ((unsigned)x < 128 && (unsigned)y < 128) fb[y * 128 + x] = c; }
#include "blast.inc"
static void crack_draw(uint16_t *fb, int tx, int ty, int X, int Y); static void find_draw(uint16_t *fb, const Item *m, int X, int Y); static void bolt_draw(uint16_t *fb, const Item *m); static void fields_draw(uint16_t *fb); static void card_worn(uint16_t *fb); static void find_hud(uint16_t *fb); static void night(uint16_t *fb, float hx, float hy); static void laser_draw(uint16_t *fb, Item *m); static void lasers_front(uint16_t *fb); static void glass_door(uint16_t *fb, int tx, int ty, int X, int Y); static void zone_front(uint16_t *fb), slag_draw(uint16_t *fb, int tx, int ty, int X, int Y);
static void rod(uint16_t *fb, float x0, float y0, float x1, float y1, uint16_t c) { float n = fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)); int k = (int)n + 1; for (int i = 0; i <= k; i++) dot(fb, (int)floorf(x0 + (x1 - x0) * i / k + .5f), (int)floorf(y0 + (y1 - y0) * i / k + .5f), c); }
static uint32_t s_gl[64]; static uint8_t s_edge[64][8]; static int s_glok;
static uint16_t texel(const MoteImage *m, int x, int y) { int i = y * m->w + x; return m->format == 0 ? m->pixels[i] : m->palette[m->format == 2 ? m->indices[i] : i & 1 ? m->indices[i >> 1] & 15 : m->indices[i >> 1] >> 4]; }
static void letters(void) { s_glok = 1; for (int c = 0; c < 64; c++) for (int j = 0; j < 6; j++) for (int i = 0; i < 4; i++) if (texel(&hudfont_img, c * 4 + i, 18 + j) != hudfont_img.key) { s_gl[c] |= 1u << (j * 4 + i); s_edge[c][j + 1] |= (uint8_t)(1 << i | 4 << i); s_edge[c][j] |= (uint8_t)(2 << i); s_edge[c][j + 2] |= (uint8_t)(2 << i); } }
#ifdef MOTE_HOST
static void wide(int x, const char *s) { static int on = -1; if (on < 0) on = getenv("BW_WIDE") != 0; const int e = x + (int)strlen(s) * 4 - 1; if (on && *s && (x < 1 || e > 127)) fprintf(stderr, "WIDE %d to %d: %s\n", x, e, s); }
#else
#define wide(x, s)
#endif
static void say(uint16_t *fb, int x, int y, uint16_t col, const char *s) { wide(x, s); if (!s_glok) letters(); for (int pass = 0; pass < 2; pass++) { int X = x; for (const char *q = s; *q; q++, X += 4) { int c = *q - 32; if (c <= 0 || c > 63) continue; if (!pass) { for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (s_edge[c][j] >> i & 1) dot(fb, X - 1 + i, y - 1 + j, RGB(20, 14, 32)); } else for (int j = 0; j < 6; j++) for (int i = 0; i < 4; i++) if (s_gl[c] >> (j * 4 + i) & 1) dot(fb, X + i, y + j, col); } } }
static void mid(uint16_t *fb, int y, uint16_t col, const char *s) { say(fb, 64 - (int)strlen(s) * 2, y, col, s); }
static char *num(char *b, int v) { char t[12]; int n = 0; char *p = b; do t[n++] = (char)('0' + v % 10); while (v /= 10); while (n) *p++ = t[--n]; *p = 0; return b; }
/* the eye runs ahead of the hero, up and down only when it must */
static NOINL void camera(float dt) {
    float a = h.state == FREE ? s_acc * 120 : s_acc * 120, x = h.px + (h.x - h.px) * a, y = h.py + (h.y - h.py) * a; h.mx1 = x; h.my1 = y; float lx = h.face * 13 + h.vx * .16f, ly = h.look > .35f ? in.my * 40 : h.state == FREE && h.vy > 120 ? (h.vy - 120) * .22f : 0;
    if (boss_on() && s_boss.m && s_boss.kind != WORM && s_boss.kind != SWALLOW) lx = clampf(((s_boss.kind == QUEEN && s_boss.m->state != 5 ? s_lw * T * .5f : s_boss.m->x) - x) * .5f, -44, 44);      /* the great one is kept in the picture */
    if (s_dust.what && s_dust.on > 0 && !s_lay) { float X, Y; lamp_at(&X, &Y); int d = s_dust.mir ? -1 : 1; if (s_dust.state == DS_SHOW) { lx = X + d * 47 - x; ly = Y - 13 - (y - 14); } else if (s_dust.state == DS_ON && !s_dust.lit && (h.x - X) * d > 0 && (h.x - X) * d < 60 && fabsf(h.vx) < 20) { lx = d * 50; if (DROOMH > 100) ly = -20; } }      /* the light is seen, and the copy in it */
    s_lookx += (lx - s_lookx) * (1 - expf(-dt * 3.2f)); s_looky += (ly - s_looky) * (1 - expf(-dt * (ly != 0 && h.look <= .35f ? 7 : 4))); s_camx += (x + s_lookx - s_camx) * (1 - expf(-dt * 9)); float ty = y - 14 + s_looky + (boss_on() && s_boss.kind == WORM ? 24 : 0), d = ty - s_camy, k = h.ground || h.state != FREE ? 6.5f : fabsf(d) > 20 ? 7 : 2.2f; s_camy += d * (1 - expf(-dt * k)); s_camx = clampf(s_camx, 64, s_lw * T - 64); s_camy = clampf(s_camy, 64, s_lh * T - 64);
}
static int pose(int *cell) {      /* which row of the picture, and which step of it */
    *cell = 0; if (h.state == OUT) { if (h.quick) { float t = s_still; *cell = h.quick < 2 ? (h.vy < 0 ? 0 : 1) : t < .3f ? 2 : t < .38f ? 3 : t < .46f ? 4 : t < .95f ? 5 : t < 1.02f ? 7 : t < 1.1f ? 3 : t < 1.32f ? 2 : t < 1.38f ? 8 : t < 1.46f ? 2 : 8; return 17; } *cell = (8 - (int)(h.t * 17) % 8) & 7; return 15; } if (s_overs > 0 && h.hurt <= 0 && !h.ground) { *cell = (int)((.2f - s_overs) * 40) & 7; return 15; } if (h.hurt > 0) return 12; if (h.state == HANG && h.t < 0) { *cell = (int)(clampf(-h.t / .2f, 0, .999f) * 7); return 8; } if (h.state == HANG) { *cell = (int)(h.anim * 5) % 6; return 7; } if (h.state == MANTLE) { *cell = (int)(clampf(h.t, 0, .999f) * 7); if (h.quick) *cell = 3 + (int)(clampf(h.t, 0, .999f) * 4); return 8; }
    if (h.strike > 0) { *cell = (int)((.26f - h.strike) / .26f * 5); if (*cell > 4) *cell = 4; return 10; } if (h.throwing > 0) { *cell = (int)((.24f - h.throwing) / .24f * 4); if (*cell > 3) *cell = 3; return 11; } if (h.state == ZIP) { *cell = 1; return 3; }
    if (h.state == CLING) { *cell = (int)(h.stride / 2) & 7; return 19; } if (h.state == CLIMB) { *cell = (int)(h.stride / 2) & 7; return h.rope >= 0 ? 18 : 9; } if (h.crouch) { *cell = fabsf(h.vx) > 6 ? 1 + (int)(h.stride / 2.6f) % 6 : 0; return 6; }
    if (!h.ground && h.coyote < .05f) { if (h.vy < -150) return 3; if (h.vy < -60) { *cell = 1; return 3; } if (h.vy < 20) { *cell = 2; return 3; } *cell = h.vy < 90 ? 0 : (int)(h.anim * 12) % 2 + 1; return 4; }
    if (h.turning) return 2; if (fabsf(h.vx) > 14) { *cell = (int)(h.stride / 2.6f) % 12; return 1; } if (h.squash > .09f) { *cell = h.squash > .16f ? 0 : 1; return 5; } if (in.my < 0 && h.look > .1f) return 13; if (fmodf(h.anim, 3.1f) < .12f) return 14; *cell = (int)(h.anim * 5) % 6; return 0;
}
static void gear_cell(uint16_t *fb, int c, int x, int y, int flip, int lit);
#include "ends_draw.inc"
static void crust_draw(uint16_t *fb), spark_draw(uint16_t *fb), pump_draw(uint16_t *fb), collar_draw(uint16_t *fb), still_draw(uint16_t *fb, int hx, int hy); static void worn(uint16_t *fb, int hx, int hy, int flip); static void gear_hud(uint16_t *fb);
/* the pry bar: a red grip, a steel bar lit along its upper side, and a claw bent back at the end; (c, s) is the way it points */
static NOINL void pry_bar(uint16_t *fb, float px, float py, float c, float s, int f) {
    for (float r = 3; r <= 15; r += .5f) for (int w = -1; w <= 1; w++) { const float o = w * .8f; if (r > 14 && w > 0) continue; uint16_t k = r < 6.5f ? (w < 0 ? RGB(255, 112, 144) : w ? RGB(112, 28, 52) : RGB(200, 48, 72)) : w < 0 ? RGB(232, 244, 255) : w ? RGB(92, 108, 152) : RGB(152, 172, 216); dot(fb, (int)floorf(px + c * r - s * o * f + .5f), (int)floorf(py + s * r + c * o * f + .5f), k); }
    for (int q = 0; q < 7; q++) { const float z = q * .4f, r = 15 - z * z * .2f, o = -(.8f + z); dot(fb, (int)floorf(px + c * r - s * o * f + .5f), (int)floorf(py + s * r + c * o * f + .5f), q > 4 ? RGB(232, 244, 255) : RGB(152, 172, 216)); }
}
static int glide_draw(uint16_t *fb, int hx, int hy, int flip, int front);
/* turned over: the rows about him are changed round, he is drawn as ever, and they are changed back */
static NOINL void rows_round(uint16_t *fb, int hx, int hy) { int a = hx - 26 < 0 ? 0 : hx - 26, b = hx + 26 > 128 ? 128 : hx + 26; if (a < b) for (int k = 0; k < 30; k++) { int y = hy - 7 - k, z = hy - 6 + k; if (y < 0 || z > 127) continue; uint16_t *p = fb + y * 128, *q = fb + z * 128; for (int x = a; x < b; x++) { uint16_t t = p[x]; p[x] = q[x]; q[x] = t; } } }
static NOINL void hero1(uint16_t *fb, int hx, int hy); static void hero(uint16_t *fb, int hx, int hy) {
    if (h.state != TURNED) { hero1(fb, hx, hy); return; } int g = h.ground; float vy = h.vy, c = h.coyote; h.ground = (uint8_t)s_overg; h.vy = -vy; h.coyote = 0; h.state = FREE; rows_round(fb, hx, hy); hero1(fb, hx, hy); rows_round(fb, hx, hy); h.state = TURNED; h.ground = g; h.vy = vy; h.coyote = c;
}
static NOINL void hero1(uint16_t *fb, int hx, int hy) {
    if (h.state == ENTER) { hero_door(fb, hx, hy); return; } if (h.state == OUT && h.t > 0 && s_scene == PLAY && s_end != E_THROWN && s_end != E_KNEES && s_end != E_SHOCK && s_end != E_BLAST && s_end != E_GAS && ends_draw(fb, hx, hy)) return; if (h.safe > 0 && h.state != OUT && s_outt <= 0 && ((int)(h.safe * 14) & 1) && h.hurt <= 0) return; int cell, row = pose(&cell), flip = h.face < 0, tall = 256 - (int)(h.squash * 256); if (s_small) { hero_fx(fb, row, cell, hx, hy, .5f, .5f, 0, 0, 0, 0, 0, 32, 128); return; } int low = h.state == MANTLE || h.state == HANG || h.state == CLING;
    float dx = hx - h.mx1, dy = hy - h.my1; for (int i = NSC - 1; i > 0; i--) { float q = (float)i / NSC; rod(fb, s_sc[i - 1].x + dx, s_sc[i - 1].y + dy, s_sc[i].x + dx, s_sc[i].y + dy, SCARF[s_world][0]); rod(fb, s_sc[i - 1].x + dx, s_sc[i - 1].y + dy + 1, s_sc[i].x + dx, s_sc[i].y + dy + (q < .8f ? 1 : 0), SCARF[s_world][1]); }
    if (h.state == OUT && h.t > 0 && s_scene == PLAY && ends_draw(fb, hx, hy)) return; if (s_outt > 0 && h.state == FREE && !s_build) { float k = clampf(s_outt / OUT_T, 0, 1), z = 1 - .25f * k; hero_fx(fb, row, cell, hx, hy - 2 * k, z, z, 0, 0, RGB(220, 255, 246), (int)(26 * k), 0, 32, 128); if (s_pet) worn(fb, hx, hy, flip); return; }
    if (h.state == CLING && have(G_MAGB)) { hero_wall(fb, hx, hy); return; }
    if (h.strike > 0) {      /* the tool, and the light it leaves in the air */
        float t = 1 - h.strike / .26f, e = t < .06f ? 0 : clampf((t - .06f) / .54f, 0, 1); e = e * (2 - e); float a = -3.5f + 3.9f * e, px = hx + h.face * 2, py = hy - 8; if (t > .06f && t < .85f) for (int i = 0; i < 26; i++) { float b = a - i * .09f, k = 1 - i / 26.f; if (b < -3.6f) break; for (int r = 9; r < 15; r++) { if (r < 14 - 4 * k) continue; int X = (int)(px + h.face * cosf(b) * r), Y = (int)(py + sinf(b) * r); if ((unsigned)X < 128 && (unsigned)Y < 128) fb[Y * 128 + X] = blend(fb[Y * 128 + X], TOOL[s_world][2], (int)(24 * k * (t < .6f ? 1 : (.85f - t) * 4))); } }
        pry_bar(fb, px, py, h.face * cosf(a), sinf(a), h.face); }
    const int gl = glide_draw(fb, hx, hy, flip, 0); worn(fb, hx, hy, flip);
    if (gl) glide_draw(fb, hx, hy, flip, 1); else hero_spr(fb, s_pal[0], cell, row, hx - (flip ? 12 : 11), hy - 19 + (low && row == 7 ? 0 : 0), flip, tall, h.hurt > .24f);
    if (h.carry >= 0) { Item *m = &s_item[h.carry]; if (m->kind == KEG) spr(fb, &live_img, s_pal[4], 32, 0, 16, 16, hx + h.face * 6 - 8, hy - 17, flip, 256, 0); else spr(fb, THING[SKIN], s_pal[2], (m->kind == POT ? 3 : 6) * 16, 0, 16, 16, hx + h.face * 6 - 8, hy - 17 - (fabsf(h.vx) > 14 ? (int)(h.stride / 7.8f) & 1 : 0), flip, 256, 0); }
}
#include "wet_draw.inc"
/* a cell of the sheet of moving things */
static int s_golden; static const uint16_t *gilt(void) {      /* the same picture in gold */
    static uint16_t P[64]; static int ok; if (!ok) { ok = 1; static const uint16_t G[5] = { RGB(92, 48, 20), RGB(176, 104, 24), RGB(240, 176, 48), RGB(255, 224, 112), RGB(255, 250, 214) }; for (int c = 0; c < 64; c++) { const uint16_t q = s_pal[4][c]; const float l = ((q >> 11) * .3f / 31 + (q >> 5 & 63) * .59f / 63 + (q & 31) * .11f / 31) * 4; const int i = l > 3.9f ? 3 : (int)l; P[c] = q == 0xF81F ? q : l < .35f ? RGB(40, 20, 16) : blend(G[i], G[i + 1], (int)((l - i) * 32)); } } return P; }
static void den_back(uint16_t *fb), den_draw(uint16_t *fb);
static void live(uint16_t *fb, int cx, int cy, int w, int hh, int x, int y, int flip, int tall, int lit) { spr(fb, &live_img, s_golden ? gilt() : s_pal[4], cx * 16, cy * 16, w, hh, x - s_cx, y - s_cy, flip, tall, lit); s_golden = 0; }
/* scenery: k sinks it into the dark, lean bends it from the foot */
static HOT(decor) void decor(uint16_t *fb, int sx, int sy, int w, int hh, int x, int y, int k, float lean) { const uint16_t *p = s_pal[4]; for (int j = 0; j < hh; j++) { int Y = y + j - s_cy; if ((unsigned)Y >= 128) continue; int o = x - s_cx + (int)floorf(lean * (hh - j) * (hh - j) / (hh * hh) + .5f); const uint8_t *s = live_img.indices; int u = (sy + j) * 256 + sx; for (int i = 0; i < w; i++) { if ((unsigned)(o + i) >= 128) continue; uint16_t c = p[live_img.format == 2 ? s[u + i] : (u + i) & 1 ? s[(u + i) >> 1] & 15 : s[(u + i) >> 1] >> 4]; if (c != 0xF81F) fb[Y * 128 + o + i] = k ? blend(c, RGB(14, 16, 36), k) : c; } } }
static void icon(uint16_t *fb, int what, int x, int y); static char *num(char *b, int v);
#pragma GCC push_options
#pragma GCC optimize("Os")
#include "dust_draw.inc"
#pragma GCC pop_options
#include "gear_draw.inc"
/* the bare end of a loose cable: it crackles, and a few sparks drop from it and go out; f: seconds since it last did */
static NOINL void frayed(uint16_t *fb, int x, int y, float f, uint32_t q) {
    dot(fb, x, y - 1, RGB(200, 124, 64)); dot(fb, x, y, RGB(232, 168, 96)); if (f > .55f) return;
    if (f < .14f) { int k = (int)(f * 30) & 1; dot(fb, x, y, RGB(255, 255, 255)); dot(fb, x + (k ? 1 : -1), y + 1, RGB(255, 246, 190)); dot(fb, x + (k ? 2 : -2), y, RGB(255, 208, 104)); dot(fb, x + (k ? -1 : 1), y - 1, RGB(255, 208, 104)); }
    for (int i = 0; i < 4; i++) { float g = f - i * .03f, v = (float)((int)(q >> (i * 5) & 31) - 15); if (g < 0 || g > .34f + i * .05f) continue; dot(fb, x + (int)floorf(v * g * 1.6f + .5f), y + 1 + (int)(g * (g * 110 - 8 - i * 4)), g < .12f ? RGB(255, 250, 210) : g < .26f ? RGB(255, 196, 84) : RGB(208, 96, 48)); }
}
/* nothing grows or hangs where the machine throws its light */
static int in_droom(int x, int y) { if (!s_dust.what || s_lay) return 0; if (s_flip) y = s_lh - 1 - y; x -= s_dust.x; y -= s_dust.y; return x >= 0 && y >= 0 && x < DROOMW / T && y < DROOMH / T; }
static NOINL void scenery(uint16_t *fb, int front) {
    if (s_course) return; int x0 = s_cx / T - 1, y0 = s_cy / T - 3; float t = s_time; static const uint8_t GREEN[NPLACE] = { 60, 34, 6, 12, 40, 46, 0, 0 }; if (s_theme >= NTHEME) return;
    for (int ty = y0; ty <= y0 + 15; ty++) for (int tx = x0; tx <= x0 + 12; tx++) { if (at(tx, ty) != '.' || in_droom(tx, ty)) continue; uint32_t q = (uint32_t)(tx * 7919 + ty * 104729) * 2654435761u + s_seedrun; q ^= q >> 15; int r = (int)(q % 100), X = tx * T, Y = ty * T, foot = at(tx, ty + 1) == '#', roof = at(tx, ty - 1) == '#', wet = !s_lay && s_liq[ty * 3 + 2][tx * 3 + 1];
        if (!s_lay && foot && s_find.what & (1 << F_LIGHTS | 1 << F_RACE) && ((s_find.what >> F_LIGHTS & 1 && ty == s_find.sy && tx >= s_find.sx - 1 && tx <= s_find.sx + 6) || (s_find.what >> F_RACE & 1 && ty == s_find.dy[2] && abs(tx - s_find.dx[2]) < 2))) continue;      /* nothing grows over a light or a plate */
        if (!front) { if (s_homely) continue;
            if (foot && r < 5 && at(tx, ty - 1) == '.' && at(tx + 1, ty) == '.' && !wet) { decor(fb, 128, 42, 16, 22, X, Y - 10, 11, 0); float b = fmodf(t * .6f + (q >> 9 & 7), 2); if (b < 1) dot(fb, X + 5 + (int)(q & 3) - s_cx, Y + 6 - (int)(b * 13) - s_cy, RGB(168, 255, 232)); }
            else if (!foot && !roof && r < 2 && at(tx + 1, ty) == '.' && (tx & 1)) decor(fb, 64 + ((int)(t * 9 + tx) & 1) * 16, 32, 16, 16, X, Y - 2, 14, 0);
            else if (!foot && r > 95 && at(tx, ty + 2) == '#') decor(fb, (((int)(t * 1.3f + (q >> 8 & 3)) & 3) == 3 ? 48 : 32), 37, 16, 11, X - 2, Y, 8, 0);
            if (roof && r > 55 && r < 78) { int n = 8 + (int)(q >> 12 & 15); float sw = 2.4f * sinf(t * 1.1f + (q >> 6 & 31)); float d = h.x - X - 6; if (!s_lay && fabsf(d) < 9 && h.y - 14 < Y + n && h.y > Y) sw += h.vx * .05f; uint16_t c = s_lay ? RGB(116, 62, 136) : q & 1 ? RGB(56, 128, 60) : RGB(44, 52, 86); for (int j = 0; j < n; j++) { float u = (float)j / n; int XX = X + 6 + (int)(sw * u * u) - s_cx; if (!(q & 1) && !s_lay) { static const uint16_t W[3][3] = { { RGB(232, 104, 88), RGB(150, 52, 60), RGB(255, 176, 144) }, { RGB(228, 176, 72), RGB(146, 96, 48), RGB(255, 228, 144) }, { RGB(128, 156, 208), RGB(66, 80, 132), RGB(196, 220, 248) } }; const uint16_t *w = W[(q >> 14) % 3]; dot(fb, XX, Y + j - s_cy, w[j % 5 == 2 ? 2 : 0]); dot(fb, XX + 1, Y + j - s_cy, w[1]); } else dot(fb, XX, Y + j - s_cy, c); if (q & 1 && j % 3 == 1) dot(fb, XX + (j & 1 ? 1 : -1), Y + j - s_cy, RGB(108, 192, 80)); } if (!(q & 1) && !s_lay) frayed(fb, X + 6 + (int)sw - s_cx, Y + n - s_cy, fmodf(t + (q >> 4 & 63) * .37f, 2.4f + (q >> 10 & 3) * .5f), q); }
            else if (at(tx, ty - 1) == 'g' && !s_lay && r % 3 == 0 && ty > 1 && s_liq[ty * 3 - 4][tx * 3 + 1]) { int pool, n = leak_fall(tx, ty, &pool); if (n > 8) leak(fb, X + 3 + (int)(q >> 9 & 5), Y, n, q, s_liq[ty * 3 - 4][tx * 3 + 1] & LAVA, pool, 0); }      /* a tank sweats, so you know what is in it */
            else if (roof && r >= 78 && r < 90) { int pool, n = leak_fall(tx, ty, &pool), lava = s_theme == FURNACE && !s_lay; if (n > 12) leak(fb, X + 4, Y, n, q, lava, pool, !s_lay && (s_theme == FLOODED ? r < 82 : lava ? r < 81 : r < 79)); }
        } else if (foot && (s_lay || (abs(X + 6 - (int)s_doorx) > 14 && abs(X + 6 - (int)s_exitx) > 14)) && r >= 5 && r < 5 + GREEN[s_lay && s_theme < NTHEME ? INFESTED : s_theme] && !wet && !(is_boss(s_deck) && s_boss.kind == LANTERN && !s_course)) { float d = X + 6 - h.x, sw = 1.3f * sinf(t * 1.6f + tx * .9f); if (fabsf(d) < 11 && fabsf(Y + T - h.y) < 10) sw += (d < 0 ? -1 : 1) * (11 - fabsf(d)) * .55f; decor(fb, q >> 7 & 1 ? 16 : 0, 37, 16, 11, X - 2, Y + 2, 7, sw); }      /* the plants stand back a little, so that what moves among them is seen */
    }
}
#include "shine.inc"
/* a ring that turns the place over: two bright arcs run round it, and what it draws in falls towards the other floor */
static NOINL void ring(uint16_t *fb, int x, int y, int n) {
    float t = fmodf(s_time * 2.3f + n, 6.28319f); glow(fb, x, y, 19 + (int)(2 * sinf(t)), RGB(176, 112, 255), 13); for (int i = 0; i < 40; i++) { float a = i * .15708f, u = fmodf(a - t + 62.83f, 3.14159f) * .3183f; int k = (int)(u * 5); static const uint16_t C[5] = { RGB(92, 52, 160), RGB(136, 84, 220), RGB(196, 140, 255), RGB(255, 208, 128), RGB(255, 252, 232) }; float c = fcos(a), s = fsin(a); dot(fb, x + (int)floorf(7.4f * c + .5f), y + (int)floorf(7.4f * s + .5f), C[k]); dot(fb, x + (int)floorf(6.4f * c + .5f), y + (int)floorf(6.4f * s + .5f), C[k ? k - 1 : 0]); if (k > 2) dot(fb, x + (int)floorf(8.4f * c + .5f), y + (int)floorf(8.4f * s + .5f), C[k - 1]); }
    for (int i = 0; i < 4; i++) { float f = fmodf(s_time * .8f + i * .25f, 1), g = 1 - f; int X = x + (int)(5 * g * fsin(i * 2.4f + f * 3)), Y = y + 9 - (int)(20 * f); dot(fb, X, Y, f < .5f ? RGB(196, 140, 255) : RGB(255, 236, 200)); dot(fb, X, Y + 1, RGB(120, 76, 200)); }
}
/* the whole picture tips over about the row the hero is in: k from -1, as it was, to 1 */
static HOT(tumble) void tumble(uint16_t *fb, int c, float k) {
    uint16_t a[128], b[128]; float q = 1 / (fabsf(k) < .02f ? .02f : fabsf(k)); int neg = k < 0; for (int d = 0; d < 128; d++) { int s = (int)(d * q), u = neg ? c + s : c - s, v = neg ? c - s : c + s, U = c - d, V = c + d; if (U < 0 && V > 127) break; int ok = (unsigned)u < 128, ov = (unsigned)v < 128; if (ok) memcpy(a, fb + u * 128, 256); if (ov) memcpy(b, fb + v * 128, 256);
        for (int w = 0; w < 2; w++) { int Y = w ? V : U; if ((unsigned)Y >= 128) continue; if (w ? ov : ok) memcpy(fb + Y * 128, w ? b : a, 256); else for (int x = 0; x < 128; x++) { uint32_t z = scatter((uint32_t)(x * 131 + Y)); fb[Y * 128 + x] = z % 97 ? RGB(14, 6, 26) : z & 256 ? RGB(168, 140, 220) : RGB(84, 60, 140); } } }
}
/* Where things weigh little, scrap hangs in the air: it turns slowly, and whoever goes by pushes it along. A place in the picture for each, going round as the picture moves */
#define NSCRAP 13
static NOINL void scrap_draw(uint16_t *fb) {
    static struct { float x, y, vx, vy, a, w; } s_scrap[NSCRAP]; static int at_ = -1; static float then;
    static const uint8_t P[5][8] = { { 0x3C, 0x7E, 0xE7, 0xC3, 0xC3, 0xE7, 0x7E, 0x3C }, { 0x00, 0x0E, 0x0E, 0x1C, 0x38, 0x70, 0x20, 0x00 }, { 0x00, 0x00, 0x7E, 0x7E, 0x42, 0x00, 0x00, 0x00 }, { 0x00, 0x18, 0x3C, 0x3C, 0x18, 0x18, 0x18, 0x00 }, { 0x00, 0x18, 0x3C, 0x7E, 0x3C, 0x10, 0x00, 0x00 } };      /* a nut, a wrench, a clamp, a bolt, a splinter of hull */
    static const uint16_t C[3][3] = { { RGB(70, 80, 118), RGB(138, 154, 196), RGB(214, 226, 246) }, { RGB(108, 70, 44), RGB(190, 134, 76), RGB(250, 212, 142) }, { RGB(52, 92, 104), RGB(98, 158, 164), RGB(184, 236, 226) } };
    float dt = clampf(s_time - then, 0, .05f); then = s_time; if (at_ != s_deck) { at_ = s_deck; for (int i = 0; i < NSCRAP; i++) { uint32_t q = scatter((uint32_t)(i * 77 + s_deck)); s_scrap[i].x = q % 176; s_scrap[i].y = (q >> 8) % 176; s_scrap[i].vx = s_scrap[i].vy = 0; s_scrap[i].a = i; s_scrap[i].w = ((q >> 16) % 100 - 50) * .012f; } }
    for (int i = 0; i < NSCRAP; i++) {
        __typeof__(s_scrap[0]) *q = &s_scrap[i]; float X = fmodf(q->x - s_cx, 176), Y = fmodf(q->y - s_cy, 176); if (X < 0) X += 176; if (Y < 0) Y += 176; X -= 24; Y -= 24;
        float dx = X + s_cx - h.x, dy = Y + s_cy - h.y + 7, l = dx * dx + dy * dy; if (l < 260 && dt > 0) { float k = (1 - l / 260) * 7 * dt; q->vx += (h.vx * .7f - q->vx) * k; q->vy += (h.vy * .5f + dy * 2 - q->vy) * k; q->w += (h.vx * .03f - q->w) * k; }
        float slow = 1 - .5f * dt; q->vx *= slow; q->vy *= slow; q->x += (q->vx + 2.5f * sinf(i * 2.1f)) * dt; q->y += (q->vy + 3 * sinf(s_time * .5f + i)) * dt; q->a += (q->w + .15f * ((i & 1) * 2 - 1)) * dt;
        if (X < -8 || X > 134 || Y < -8 || Y > 134) continue; float c = cosf(q->a), s = sinf(q->a); const uint8_t *p = P[i % 5]; const uint16_t *m = C[i % 3];
        for (int v = -6; v <= 5; v++) for (int u = -6; u <= 5; u++) { float a = (u + .5f) * c + (v + .5f) * s, b = (v + .5f) * c - (u + .5f) * s; int px = (int)floorf(a + 4), py = (int)floorf(b + 4); if ((unsigned)px > 7 || (unsigned)py > 7 || !(p[py] >> (7 - px) & 1)) continue; float o = u + v; dot(fb, (int)X + u, (int)Y + v, m[o < -2 ? 2 : o < 2 ? 1 : 0]); }
    }
}
/* what lies about loose hangs a little above the ground there */
static int hovers(const Item *m, int i) { int k = m->kind; if (fabsf(m->vy) > 8 || !(k == POT || k == COIN || k == BIG || k == MOREB || k == MORER || k == KEG || k == GEAR || k == MEDKIT)) return 0; return 3 + (int)floorf(1.6f * sinf(s_time * 1.5f + i * 1.9f) + .5f); }
static NOINL void things_draw(uint16_t *fb) {
    for (int i = 0; i < s_nlamp; i++) { int x = s_lamp[i].x, y = s_flip ? s_lh * T - s_lamp[i].y + 16 : s_lamp[i].y; if (s_lamp[i].lay != s_lay || abs(x - s_cx - 64) > 96 || abs(y - s_cy - 64) > 96) continue; static const uint16_t L[4] = { RGB(150, 220, 255), RGB(255, 208, 110), RGB(190, 150, 255), RGB(112, 240, 224) }; s_vf = s_flip; glow(fb, x - s_cx, y - (s_flip ? 9 : 7) - s_cy, 30 + (int)(1.5f * sinf(s_time * 7 + i * 2) + sinf(s_time * 17 + i)), L[SKIN], 11); thing(fb, 2, 1, x - 8, y - 16, 0); s_vf = 0; }
    if (!s_lay && !s_homely) for (int k = 0; k < 2; k++) { int x = (int)(k ? s_doorx : s_exitx) - s_cx, y = (int)(k ? s_doory : s_exity), H = s_lh * T; if (s_flip) y = H - y; y -= s_cy; int in_ = s_flip ? y + 8 : y - 8; s_vf = s_flip; if (!k) glow(fb, x, in_, 22 + (int)(2 * sinf(s_time * 3)), RGB(128, 255, 224), 12); spr(fb, THING[SKIN], s_pal[2], 4, 16, 24, 32, x - 11, s_flip ? y : y - 32, 0, 256, 0); if (k) disc(fb, x, in_, 5, RGB(20, 24, 48), 24); s_vf = 0; }
    for (int i = 0; i < s_ndoor; i++) { int x = s_door[i].x * T + 6 - s_cx, y = s_door[i].y * T + T - s_cy; if (abs(x - 64) > 90 || abs(y - 64) > 90) continue; if (i == s_hid && !s_lay && !SEC(SEC_LENS)) continue; if (i == s_hid) for (int k = 0; k < 3; k++) { float a = s_time * 1.7f + k * 2.09f; dot(fb, x + (int)(11 * cosf(a)), y - 7 + (int)(9 * sinf(a * 1.3f)), RGB(255, 224, 120)); } glow(fb, x, y - 6, 15 + (int)(1.5f * sinf(s_time * 2.6f + i)), RGB(96, 232, 200), 10); spr(fb, THING[SKIN], s_pal[2], 146, 35, 12, 13, x - 6, y - 13, 0, 256, 0); if (h.state != ENTER && fabsf(h.x - x - s_cx) < 8 && fabsf(h.y - y - s_cy) < 4) tag(fb, x, y - 22 - (int)(1.5f * sinf(s_time * 5)), RGB(190, 255, 236), "UP"); }
    if (s_x2 && !s_lay) { int x = s_x2 * T + 6; glow(fb, x - s_cx, (int)s_exity - 8 - s_cy, 22 + (int)(2 * sinf(s_time * 3)), RGB(255, 200, 112), 12); spr(fb, THING[SKIN], s_pal[2], 4, 16, 24, 32, x - 11 - s_cx, (int)s_exity - 32 - s_cy, 0, 256, 0); }
    for (int k = 0; k < (s_homely ? 0 : s_x2 ? 2 : 1); k++) { float ex = k ? s_x2 * T + 6 : s_exitx; if (boss_on()) { for (int j = 0; j < 15; j += 3) for (int i = -6; i <= 6; i++) dot(fb, (int)ex + i - s_cx, (int)s_exity - 2 - j - s_cy, (i + j + (int)(s_time * 8)) & 3 ? RGB(255, 72, 96) : RGB(255, 168, 160)); } if (fabsf(h.x - ex) < 14 && fabsf(h.y - s_exity) < 4 && !s_won && !s_lay && !s_flip) tag(fb, (int)ex - s_cx, (int)s_exity - s_cy - 32, RGB(255, 240, 180), boss_on() ? "SEALED" : !s_x2 ? "UP" : s_deck > 4 ? k ? "UP: THE STAR DOOR" : "UP: HOME" : k ? "UP: CARGO HOLD" : "UP: FLOODED DECKS"); }
    int x0 = s_cx / T, y0 = s_cy / T; for (int ty = y0; ty <= y0 + 11; ty++) for (int tx = x0; tx <= x0 + 11; tx++) { char c = at(tx, ty); int X = tx * T - s_cx, Y = ty * T - s_cy; if (c == 'H') spr(fb, THING[SKIN], s_pal[2], 0, 0, 12, 12, X, Y, 0, 256, 0); else if (c == 'g' || c == 'k' || c == 'c') { int sh = 0; if (c == 'c') for (int e = 0; e < 48; e++) if (s_ev[e].k == E_CRUMB && (int)s_ev[e].x == tx && (int)s_ev[e].y == ty) sh = ((int)(s_time * 40) & 1) * 2 - 1; if (c == 'c') { spr(fb, &live_img, s_pal[4], 80, 0, 12, 12, X + sh, Y, 0, 256, 0); } else if (c == 'k') spr(fb, &live_img, s_pal[4], (tx * 5 + ty * 3) % 4 == 1 ? 16 : 0, 0, 12, 12, X, Y, 0, 256, 0); else { int l = at(tx - 1, ty) == 'g', r = at(tx + 1, ty) == 'g'; for (int j = 0; j < 12; j++) for (int i = 0; i < 12; i++) { if ((unsigned)(X + i) >= 128 || (unsigned)(Y + j) >= 128) continue; uint16_t *p = &fb[(Y + j) * 128 + X + i]; int rim = (j == 0 && at(tx, ty - 1) != 'g') || (j == 11 && at(tx, ty + 1) != 'g') || (i == 0 && !l) || (i == 11 && !r); *p = rim ? RGB(216, 244, 255) : blend(*p, RGB(150, 228, 236), ((i + j + tx * 5) % 12) < 2 ? 16 : 5); } } }
        else if (c == 'l') slag_draw(fb, tx, ty, X, Y); else if (c == 'w') crack_draw(fb, tx, ty, X, Y); else if (c == 's') glass_door(fb, tx, ty, X, Y);
        else if (c == 'd') { static const uint16_t D[4] = { RGB(44, 52, 86), RGB(92, 108, 152), RGB(152, 172, 216), RGB(14, 12, 30) }; for (int j = 0; j < 12; j++) for (int i = 0; i < 12; i++) dot(fb, X + i, Y + j, j < 6 ? j == 0 || j == 5 ? D[0] : j == 1 ? D[2] : (i == 2 || i == 9) && j == 3 ? D[2] : D[1] : j == 11 ? D[0] : blend(D[3], D[0], i == 0 || i == 11 ? 20 : 0)); }
        else if (c == '=') spr(fb, THING[SKIN], s_pal[2], 16 + (tx & 1) * 4, 0, 12, 4, X, Y, 0, 256, 0); else if (c == '^') spr(fb, THING[SKIN], s_pal[2], 32 + (tx & 1) * 4, 7, 12, 9, X, Y + 3, 0, 256, 0); else if (c == 'V') { s_vf = 1; spr(fb, THING[SKIN], s_pal[2], 32 + (tx & 1) * 4, 7, 12, 9, X, Y, 0, 256, 0); s_vf = 0; } else if (c == 'O') ring(fb, X + 6, Y + 6, tx); }
    for (int i = 0; i < NROPE; i++) { Rope *r = &s_rope[i]; if (!r->on || r->lay != s_lay) continue; int X = (int)r->x, a = (int)r->top, b = (int)(r->top + r->len); if (r->flying) { a = (int)r->y; b = (int)fminf(r->y + 26, h.y - 6); } for (int y = a; y < b; y++) { int s = r->flying || y > b - 14 ? (int)(1.4f * sinf(s_time * 14 + y * .3f) * (r->len < r->full || r->flying ? 1 : 0)) : 0; spr(fb, THING[SKIN], s_pal[2], 80 + 5, 16 + 4 + (y & 3), 2, 1, X - 1 + s - s_cx, y - s_cy, 0, 256, 0); } spr(fb, THING[SKIN], s_pal[2], 112, 0, 16, 8, X - 8 - s_cx, a - 5 - s_cy, 0, 256, 0); }
    for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (!m->kind || m->lay != s_lay || i == h.carry) continue; int x = (int)floorf(m->x + .5f), y = (int)floorf(m->y + .5f); if (light_deck()) y -= hovers(m, i); if (m->kind >= GATEL && m->kind <= SNIPER) { if (abs(x - s_cx - 64) < 230 && abs(y - s_cy - 64) < 250) laser_draw(fb, m); continue; } if (m->kind != BOSS && (abs(x - s_cx - 64) > (m->kind >= THREAD && m->kind <= SIDER ? 100 : 76) || abs(y - s_cy - 64) > (m->kind == THREAD ? 190 : 84))) continue; int bob = m->state ? 0 : (int)(1.4f * sinf(m->t * 4 + i));
        switch (m->kind) { case POT: thing(fb, 3, 0, x - 8, y - 16, 0); break; case COIN: { int f = (int)(m->t * 8 + i) & 7; thing(fb, f == 3 || f == 5 ? 5 : f == 4 ? 5 : 4, 0, x - 8, y - 16 + bob, f == 5); break; } case BIG: thing(fb, 15, 0, x - 8, y - 16, 0); glow(fb, x - s_cx, y - 5 - s_cy, 14, RGB(255, 240, 170), 6 + (int)(3 * sinf(s_time * 4))); break;
        case BOMB: { int z = m->t < .7f ? ((int)(m->t * 16) & 1) : 0; spr(fb, THING[SKIN], s_pal[2], 96, 0, 16, 16, x - 8 - s_cx, y - 16 - s_cy, 0, 256 + (z ? 24 : 0), z); break; } case MOREB: thing(fb, 6, 0, x - 10, y - 16, 0); thing(fb, 6, 0, x - 5, y - 16, 0); break; case MORER: thing(fb, 7, 1, x - 4, y - 9, 0); thing(fb, 7, 1, x - 1, y - 7, 0); break;
        default: gear_draw(fb, m, i, x, y); break;
        case KEG: live(fb, 2, 0, 16, 16, x - 8, y - 16, 0, 256, m->state == 3 && ((int)(m->t * 24) & 1)); break; case BLOCK: { int sh = !m->state && m->t < .12f ? ((int)(m->t * 60) & 1) : 0; if (m->dir == 'k') live(fb, 0, 0, 12, 12, x - 6, y - 12, 0, 256, 0); else for (int k = 0; k < 4; k++) if (x - 6 + (k & 1) * 6 - s_cx > -6 && x - 6 + (k & 1) * 6 - s_cx < 128 && y - 12 + (k >> 1) * 6 - s_cy > -6 && y - 12 + (k >> 1) * 6 - s_cy < 128) piece(fb, x - 6 + sh + (k & 1) * 6 - s_cx, y - 12 + (k >> 1) * 6 - s_cy, (i * 12 + (k & 1) * 6) % 48, (i * 6 + (k >> 1) * 6) % 48, 60 + k * 6, 48, 0); break; }
        case SHOT: if (m->vy || &s_item[m->state] == s_boss.m) { bolt_draw(fb, m); break; } live(fb, 15, 1, 16, 16, x - 8, y - 15, m->dir > 0, 256, 0); glow(fb, x - s_cx, y - s_cy, 8, RGB(255, 112, 112), 14); break; case GLOB: if (m->dir == 2) { int X = x - s_cx, Y = y - s_cy; for (int j = 0; j < 3; j++) { dot(fb, X, Y - j, RGB(255, 244, 192)); dot(fb, X + 1, Y - j, j ? RGB(255, 168, 72) : RGB(255, 216, 96)); } break; } live(fb, 14, 1, 16, 16, x - 8, y - 16, 0, 256, 0); break; case EGG: live(fb, m->state && ((int)(m->t * 16) & 1) ? 15 : 14, 0, 16, 16, x - 8 + (m->state ? ((int)(m->t * 30) & 1) : 0), y - 15, 0, 256, 0); break;
        case TURRET: live(fb, 6, 0, 16, 16, m->dir > 0 ? x - 6 : x - 10, y - 12, m->dir < 0, 256, 0); if (m->state == 1) glow(fb, x + m->dir * 3 - s_cx, y - s_cy, 9, RGB(255, 70, 90), 26); else if (!m->state) for (int k = 8; k < 120 && !solid(cellof(x + m->dir * k), cellof(y)); k++) if (((k + (int)(s_time * 20)) & 7) < 2) { int XX = x + m->dir * k - s_cx, YY = y - s_cy; if ((unsigned)XX < 128 && (unsigned)YY < 128) fb[YY * 128 + XX] = blend(fb[YY * 128 + XX], RGB(255, 80, 96), 13); } break;
        case CRUSHER: { int q = m->state == 1 ? ((int)(m->t * 60) & 1) * 2 - 1 : 0; for (int Y = (int)m->vx - 12; Y < y - 11; Y++) for (int k = -1; k <= 1; k++) dot(fb, x + k * 1 - s_cx, Y - s_cy, k ? RGB(44, 52, 86) : (Y & 3) < 2 ? RGB(152, 172, 216) : RGB(92, 108, 152)); if (m->state) live(fb, 8, 0, 16, 16, x - 8 + q, y - 12, 0, 256, 0); else live(fb, 7, 0, 16, 16, x - 8, y - 12, 0, 256, 0); break; }
        case JET: { live(fb, 9, 0, 16, 16, x - 6, y - 16, 0, 256, 0); float c = fmodf(m->t, 2.6f); if (m->state) { float k = c < 1.8f ? (c - 1.7f) * 10 : c > 2.45f ? (2.6f - c) * 6.6f : 1; int n = (int)(31 * k); for (int j = 0; j < n; j++) { float u = (float)j / 31, w = (1.6f + 3.6f * u) * (1.25f - u) + .8f * sinf(j * .9f - s_time * 34); int off = (int)(1.3f * sinf(j * .4f - s_time * 22)); for (int b = -(int)w; b <= (int)w; b++) dot(fb, x + off + b - s_cx, y - 3 - j - s_cy, u > .78f ? RGB(200, 52, 40) : abs(b) > w * .62f ? RGB(255, 128, 40) : u > .45f ? RGB(255, 200, 72) : RGB(255, 246, 200)); } glow(fb, x - s_cx, y - 14 - s_cy, 22, RGB(255, 150, 60), 9); } break; }
        case SPRING: live(fb, m->state ? 11 : 10, 0, 16, 16, x - 8, y - 16, 0, 256, 0); break; case FAN: live(fb, 12 + ((int)(s_time * 16) & 1), 0, 16, 16, x - 6, y - 15, 0, 256, 0); break;
        case LEAPER: s_golden = s_gold && is_pal(m); live(fb, m->state == 1 ? 1 : m->vy != 0 ? 2 : 0, 1, 16, 16, x - 8 + (m->state == 1 ? ((int)(m->t * 40) & 1) : 0), y - 16, m->dir < 0, 256, 0); break; case SPITTER: live(fb, m->state == 1 ? 4 : 3, 1, 16, 16, x - 8, y - 16, m->dir < 0, m->state == 1 ? 256 + (int)((.45f - m->t) * 90) : 256 + (int)(8 * sinf(s_time * 3 + i)), 0); break;
        case FLYER: if (!m->state || m->state == 1) live(fb, 7, 1, 16, 16, x - 8 + (m->state ? ((int)(m->t * 40) & 1) : 0), y - 16, 0, 256, 0); else live(fb, 5 + ((int)(m->t * 10) & 1), 1, 16, 16, x - 8, y - 14, m->dir < 0, 256, 0); break;
        case CHARGER: live(fb, m->state == 3 ? 10 : m->state == 1 ? 11 : 8 + ((int)(s_time * (m->state == 2 ? 18 : 5)) & 1), 1, 16, 16, x - 8, y - 16, m->dir < 0, 256, 0); break; case FISH: live(fb, 12 + ((int)(m->t * 6) & 1), 1, 16, 16, x - 8, y - 14, m->dir < 0, 256, 0); break;
        case WALKER: if (m->state && m->t < .8f) say(fb, x - 2 - s_cx, y - 17 - s_cy, RGB(255, 120, 120), "!"); thing(fb, 8 + ((int)(m->t * 9) & 3), 0, x - 8, y - 16, m->dir < 0); break; case HANGER: { int q = m->state == 1 ? ((int)(m->t * 40) & 1) * 2 - 1 : 0; thing(fb, m->state == 2 && m->vy != 0 ? 14 : 12 + ((int)(s_time * 4) & 1), 0, x - 8 + q, y - 13 - (m->state < 2 ? -1 : 0), 0); if (m->state < 2) for (int k = 0; k < 4; k++) dot(fb, x + q - s_cx, y - 11 - k - s_cy, TOOL[SKIN][1]); break; } } shine_on(fb, m, i, x, y); }
}
static NOINL void breach_hud(uint16_t *fb);
static NOINL void hud(uint16_t *fb) {
    char b[12]; if (h.hearts > 4) { spr(fb, THING[SKIN], s_pal[2], 64, 16, 8, 8, 2, 1, 0, 256, 0); say(fb, 13, 3, RGB(255, 200, 210), num(b, h.hearts)); } else for (int i = 0; i < 4; i++) { if (i < h.hearts) spr(fb, THING[SKIN], s_pal[2], 64, 16, 8, 8, 2 + i * 9, 1, 0, 256, 0); else for (int k = 0; k < 3; k++) dot(fb, 5 + i * 9 + k, 5, RGB(90, 70, 96)); }
    spr(fb, THING[SKIN], s_pal[2], 96, 16, 9, 9, 42, 1, 0, 256, 0); say(fb, 52, 3, RGB(255, 255, 255), num(b, s_bombs)); spr(fb, THING[SKIN], s_pal[2], 112, 16, 9, 9, 64, 1, 0, 256, 0); say(fb, 75, 3, RGB(255, 255, 255), num(b, s_ropes)); spr(fb, THING[SKIN], s_pal[2], 64, 8, 16, 8, 94, 2, 0, 256, 0); say(fb, 109, 3, RGB(255, 240, 180), num(b, s_coins)); breach_hud(fb); gear_hud(fb); find_hud(fb);
}
static void words(uint16_t *fb, int y, uint16_t c, const char *s) { const MoteFont *f = mote->ui_font(MOTE_FONT_MED); int w = mote_fontw(f, s); if (w > 126) wide(-1, s); for (int k = 0; k < 4; k++) mote->text_font(fb, f, s, 64 - w / 2 + (k == 0) - (k == 1), y + (k == 2) - (k == 3), RGB(20, 14, 32)); mote->text_font(fb, f, s, 64 - w / 2, y, c); }
/* the whole deck, two dots to a square */
static int been(int l, int x, int y) { return s_course || have(G_SCAN) || SEC(SEC_EYE) || (s_been[l][((s_flip ? s_lh - 1 - y : y) >> 2) & 15] >> (x >> 2) & 1); }
static NOINL void map(uint16_t *fb, int l) {
    int x0 = 64 - s_lw, y0 = 68 - s_lh; for (int y = 0; y < s_lh * 2; y++) for (int x = 0; x < s_lw * 2; x++) { int X = x0 + x, Y = y0 + y; if ((unsigned)X >= 128 || (unsigned)Y >= 128) continue; if (!been(l, x >> 1, y >> 1)) { fb[Y * 128 + X] = (x ^ y) & 3 ? RGB(6, 6, 16) : RGB(18, 18, 36); continue; } char c = s_maps[l][y >> 1][x >> 1]; uint8_t w = l ? 0 : s_liq[(y >> 1) * 3 + 2][(x >> 1) * 3 + 1]; uint16_t v = c == 'k' ? RGB(168, 116, 72) : c == 'g' ? RGB(200, 240, 255) : w & WATER ? RGB(48, 132, 216) : w ? RGB(255, 120, 40) : c == 'f' ? RGB(255, 72, 96) : c == '#' || c == 'c' || c == 'w' ? (l ? RGB(112, 60, 132) : RGB(92, 108, 156)) : c == '=' ? (y & 1 ? RGB(16, 16, 36) : RGB(200, 216, 248)) : c == 'O' ? RGB(208, 150, 255) : c == 'H' ? RGB(120, 140, 190) : c == '^' || c == 'V' ? (y & 1 ? RGB(255, 90, 110) : RGB(16, 16, 36)) : RGB(16, 16, 36); fb[Y * 128 + X] = v; }
    for (int i = 0; i < NITEM; i++) { Item *m = &s_item[i]; if (!m->kind || m->lay != l || !been(l, cellof(m->x), cellof(m->y - 3))) continue; uint16_t c = m->kind == TRADER ? RGB(240, 168, 232) : m->kind == PET ? RGB(176, 255, 236) : FOE(m->kind) ? RGB(255, 80, 100) : m->kind == BIG ? RGB(255, 255, 255) : m->kind == COIN ? RGB(110, 220, 110) : RGB(240, 180, 70); int X = x0 + (int)(m->x / 6), Y = y0 + (int)((m->y - 3) / 6); dot(fb, X, Y, c); if (m->kind == BIG) dot(fb, X + 1, Y, c); }
    for (int i = 0; i < s_ndoor; i++) if ((i != s_hid || SEC(SEC_LENS)) && been(l, s_door[i].x, s_door[i].y)) disc(fb, x0 + s_door[i].x * 2 + 1, y0 + s_door[i].y * 2, 1, RGB(96, 255, 210), 32); if (!l) { int dy = (int)(s_doory / 6) - 2, ey = (int)(s_exity / 6) - 2; if (s_flip) { dy = s_lh * 2 - 1 - dy; ey = s_lh * 2 - 1 - ey; } disc(fb, x0 + (int)(s_doorx / 6), y0 + dy, 1, RGB(255, 255, 255), 32); if (been(0, (int)s_exitx / T, s_flip ? s_lh - 1 - (int)(s_exity - 1) / T : (int)(s_exity - 1) / T)) disc(fb, x0 + (int)(s_exitx / 6), y0 + ey, 2, RGB(255, 224, 96), 32); } if (l == s_lay && ((int)(s_time * 5) & 1)) disc(fb, x0 + (int)(h.x / 6), y0 + (int)(h.y / 6) - 1, 1, RGB(255, 150, 60), 32);
}
static NOINL void panel(uint16_t *fb) {
    if (s_row == M_HAVE) { have_page(fb); return; }
    if (s_row == M_MAP) { for (int i = 0; i < 128 * 128; i++) fb[i] = RGB(6, 6, 16); map(fb, s_maplay); mid(fb, 2, RGB(255, 224, 120), s_maplay ? "< BEHIND THE HULL >" : "< THE DECK >"); return; }
    for (int y = 6; y < 122; y++) for (int x = 5; x < 123; x++) fb[y * 128 + x] = blend(fb[y * 128 + x], RGB(20, 14, 36), 26); const uint16_t on = RGB(255, 224, 120), off = RGB(190, 184, 212); static const char *const ROW[NMENU] = { "BACK TO THE GAME", "WHAT YOU HAVE", "MAP", 0, 0, "GIVE UP THIS RUN", "SAVE AND QUIT" };
    static const char *const AMBW[3] = { "< BACKGROUND SOUND: ON >", "< BACKGROUND SOUND: QUIET >", "< BACKGROUND SOUND: OFF >" }; words(fb, 8, on, PLACE[SKIN]); for (int i = 0; i < NMENU; i++) { const char *s = i == M_KEYS ? (s_layout ? "< JUMP: A >" : "< JUMP: RIGHT TRIGGER >") : i == M_AMB ? AMBW[s_ambset] : i == M_AGAIN && (s_short || s_course) ? "BACK TO THE TITLE" : ROW[i]; mid(fb, 22 + i * 8, s_row == i ? on : off, s); }
    static const char *const K[2][4] = { { "RB  JUMP", "LB  ROPE", "A   STRIKE, LIFT, THROW", "B   BOMB" }, { "A   JUMP", "LB  ROPE", "B   STRIKE, LIFT, THROW", "RB  BOMB" } }; for (int i = 0; i < 4; i++) say(fb, 11, 81 + i * 7, RGB(255, 255, 255), K[s_layout][i]); say(fb, 11, 109, RGB(255, 224, 120), "HOLD UP OR DOWN TO AIM"); say(fb, 11, 115, off, "UP  CLIMB, LOOK, GO THROUGH");
}
/* the eye closing on the hero */
static HOT(shut) void shut(uint16_t *fb, int cx, int cy, float k) { int r = (int)(k * k * 170), rr = r * r; for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { int d = (x - cx) * (x - cx) + (y - cy) * (y - cy); if (d >= rr) fb[y * 128 + x] = 0; } }
/* the light draws in round one who has fallen */
static HOT(dusk) void dusk(uint16_t *fb, int cx, int cy, float k) { int r0 = 26 * 26, r1 = 80 * 80, q = (int)(k * 24); for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { int d = (x - cx) * (x - cx) + (y - cy) * (y - cy); if (d <= r0) continue; int b = d >= r1 ? q : (d - r0) * q / (r1 - r0); if (b) fb[y * 128 + x] = blend(fb[y * 128 + x], RGB(8, 4, 20), b); } }
/* the platform of a door: bright steel, so you can see it will hold */
static void platform(uint16_t *fb, int dx, int dy) {
    if (s_flip) { int Y = (s_lh - 1 - dy) * T - 1 - s_cy; for (int k = -1; k <= 1; k++) { char c = at(dx + k, s_lh - 2 - dy); if (c != '#' && c != '=') continue; for (int i = 0; i < 12; i++) { int X = (dx + k) * T + i - s_cx; dot(fb, X, Y, RGB(224, 236, 252)); dot(fb, X, Y - 1, RGB(148, 166, 208)); dot(fb, X, Y - 2, RGB(100, 116, 164)); dot(fb, X, Y - 3, RGB(44, 52, 88)); } } return; }    for (int k = -1; k <= 1; k++) { char c = at(dx + k, dy + 1); if (c != '#' && c != '=') continue; int X = (dx + k) * T - s_cx, Y = (dy + 1) * T - s_cy, l = k == -1 || at(dx + k - 1, dy + 1) == '.', r = k == 1 || at(dx + k + 1, dy + 1) == '.'; if (X < -12 || X > 128 || Y < -12 || Y > 128) continue;
        for (int i = 0; i < 12; i++) { dot(fb, X + i, Y, RGB(224, 236, 252)); dot(fb, X + i, Y + 1, RGB(148, 166, 208)); dot(fb, X + i, Y + 2, (i + 3) % 6 == 0 ? RGB(232, 240, 255) : RGB(100, 116, 164)); dot(fb, X + i, Y + 3, RGB(44, 52, 88)); }
        if (l) for (int j = 0; j < 4; j++) dot(fb, X, Y + j, RGB(224, 236, 252)); if (r) for (int j = 0; j < 4; j++) dot(fb, X + 11, Y + j, RGB(60, 70, 112)); if (!k) for (int i = 4; i < 8; i++) dot(fb, X + i, Y + 2, RGB(110, 255, 216)); }
}
static NOINL void platforms(uint16_t *fb) { if (s_course || s_homely) return; for (int i = 0; i < s_ndoor; i++) platform(fb, s_door[i].x, s_door[i].y); if (!s_lay) platform(fb, (int)s_exitx / T, (int)(s_exity - 1) / T); if (!s_lay && s_x2) platform(fb, s_x2, (int)(s_exity - 1) / T); }
static const char *const DECKS[NPLACE] = { "OVERGROWN", "FLOODED", "FURNACE", "CARGO HOLD", "INFESTED", "THE DERELICT", "THE COMET", "THE BLACK HOLE" };
static char *clock_(char *b, uint32_t s);
/* how the last deck went; the lines come one after the other */
static NOINL void told(uint16_t *fb) {
    char b[24] = "DECK "; for (int y = 18; y < 73; y++) for (int x = 6; x < 122; x++) fb[y * 128 + x] = blend(fb[y * 128 + x], RGB(12, 10, 28), 20); num(b + 5, s_prev.deck + 1); strcat(b, " CLEAR"); words(fb, 3, RGB(255, 232, 140), b);
    static const char *const N[6] = { "TIME", "GEMS", "CREATURES BEATEN", "HITS TAKEN", "STOWAWAY", "HOT CORE" }; for (int i = 0; i < 5 + (s_prev.core > 0); i++) { if (s_walk < .25f + i * .2f) break; int y = 22 + i * 10; const char *v; uint16_t k = RGB(255, 255, 255); if (!i) v = clock_(b, (uint32_t)s_prev.t); else if (i == 1) { b[0] = s_prev.gems < 0 ? '-' : '+'; num(b + 1, abs(s_prev.gems)); v = b; k = RGB(150, 255, 170); } else if (i == 2) v = num(b, s_prev.beaten); else if (i == 5) { v = s_prev.core > 1 ? "BROUGHT: +2 HEARTS" : "LEFT BEHIND"; k = s_prev.core > 1 ? RGB(255, 200, 96) : RGB(150, 144, 176); } else if (i == 3) { v = s_prev.blows ? num(b, s_prev.blows) : "NONE!"; if (!s_prev.blows) k = RGB(255, 224, 120); } else { v = s_prev.saved == 2 ? "SAVED: +1 HEART" : s_prev.saved ? "SAVED" : s_prev.here ? "LEFT BEHIND" : "NONE HERE"; k = s_prev.saved ? RGB(255, 150, 170) : RGB(150, 144, 176); }
        say(fb, 12, y, RGB(190, 184, 212), N[i]); say(fb, 117 - (int)strlen(v) * 4, y, k, v); }
    char q[32]; if (s_deck >= LAST) strcpy(q, "NEXT: HOME"); else { strcpy(q, "NEXT: "); strcat(q, is_boss(s_deck) ? BNAME[boss_of(s_deck)] : DECKS[s_theme]); } mid(fb, 107, RGB(255, 240, 200), q); if (s_ready && fmodf(s_time, 1) < .7f) mid(fb, 117, RGB(150, 255, 220), "A: GO ON");
}
/* a heart at any size, 256 is its true one */
static NOINL void heart(uint16_t *fb, int cx, int cy, int k, int lit) { const MoteImage *m = THING[SKIN]; int n = 8 * k >> 8; if (n < 1) return; for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { uint16_t c = texel(m, 64 + i * 8 / n, 16 + j * 8 / n); if (c != 0xF81F) dot(fb, cx - n / 2 + i, cy - n / 2 + j, lit ? 0xFFFF : c); } }
/* the hearts you have; the one a stowaway gives comes out of it, goes over your head and joins them */
static NOINL void heart_given(uint16_t *fb) {
    char b[8]; float t = s_walk; int gift = s_prev.saved == 2; float since = t - HEART_IN; const int X = 96, Y = 87; int pop = gift && since >= 0 && since < .3f; if (pop) glow(fb, X, Y, 24, RGB(255, 120, 150), 22); heart(fb, X, Y, pop ? 512 - (int)(since * 850) : 256, pop && since < .07f); say(fb, X + 12, Y - 3, pop ? RGB(255, 255, 255) : RGB(255, 200, 210), num(b, h.hearts));
    if (!gift) return; if (since >= 0 && since < .6f) { float q = since / .6f; for (int i = 0; i < 12; i++) { float a = i * .5236f, r = 6 + 17 * q * (2 - q); int x = X + (int)(r * cosf(a)), y = Y + (int)(r * sinf(a)); dot(fb, x, y, i & 1 ? RGB(255, 236, 180) : RGB(255, 130, 160)); if (q < .5f) dot(fb, x + 1, y, RGB(255, 255, 255)); } say(fb, X + 11, Y - 12 - (int)(9 * q), RGB(255, 236, 140), "+1"); }
    float u = (t - HEART_UP) / (HEART_IN - HEART_UP); if (u <= 0 || u >= 1) return; float g = u < .3f ? 0 : (u - .3f) / .7f; g = g * g * (3 - 2 * g); float rise = u < .3f ? u / .3f : 1; rise = rise * (2 - rise); float x = 40 + (X - 40) * g, y = 84 - 14 * rise * (1 - g) + (Y - 84) * g - 26 * sinf(g * 3.1416f) * .55f; float k = u < .3f ? rise * 2.2f + .25f * sinf(u * 40) * (1 - u / .3f) : 2.2f - 1.2f * g;
    for (int i = 1; i < 7; i++) { float v = g - i * .045f; if (g <= 0 || v < 0) break; int tx = (int)(40 + (X - 40) * v), ty = (int)(70 + (Y - 70) * v - 14.3f * sinf(v * 3.1416f)); dot(fb, tx + ((i * 5) % 3) - 1, ty + ((i * 7) % 5) - 2, i < 3 ? RGB(255, 236, 200) : RGB(255, 120, 150)); } glow(fb, (int)x, (int)y, 15, RGB(255, 110, 140), 15); heart(fb, (int)x, (int)y, (int)(k * 256), 0);
}
/* while the next deck is made: along the walk between the two, with the next world outside */
static NOINL void between(uint16_t *fb) {
    int o = (int)(s_time * 88) % 12; back(fb, 34 + (s_build > 90 ? 30 : s_build / 3), 6); for (int y = 104; y < 128; y++) for (int x = 0; x < 128; x++) fb[y * 128 + x] = blend(fb[y * 128 + x], 0, 22);
    for (int x = -o; x < 128; x += 12) for (int j = 0; j < 5; j++) for (int i = 0; i < 12; i++) dot(fb, x + i, 98 + j, j == 0 ? RGB(168, 188, 232) : j == 4 ? RGB(28, 34, 60) : i == 0 ? RGB(28, 34, 60) : (i == 6 && j == 2) ? RGB(152, 172, 216) : RGB(72, 86, 130));
    if (s_prev.saved && s_prev.deck_ok) { float a = s_walk - HEART_UP, up = a > 0 && a < .5f ? 13 * sinf(a * 6.283f) : 4 * fabsf(sinf(s_time * 9)); gear_cell(fb, fmodf(s_time, 3) < .15f ? 14 : 13, 32, 82 - (int)up, 0, 0); }      /* the one you brought out hops along behind, and leaps when it gives you its heart */
    hero(fb, 62, 98); char b[24] = "DECK "; if (s_prev.deck_ok && s_deck) { told(fb); heart_given(fb); } else { num(b + 5, s_deck + 1); words(fb, 22, RGB(255, 240, 200), s_deck >= LAST ? "HOME" : b); if (s_deck && s_deck < LAST) mid(fb, 36, RGB(220, 214, 236), is_boss(s_deck) ? BNAME[boss_of(s_deck)] : DECKS[s_theme]); } if (!s_deck) {      /* the waking log: typed out, a line at a time */
        static const char *const L[7] = { "SLEEPER 4117, COPY ", "OTHERS: 9999, ALL ASLEEP", "SHIP MIND: REFUSES TO LAND", "TASK 1: GO DOWN TO DECK 16", "TASK 2: SWITCH THE MIND OFF", "WOKEN BY: STOWAWAYS", "TASK 3: TAKE THEM HOME" };
        int n = (int)(s_walk * 48); for (int i = 0; i < 7 && n > 0; i++) { char q[40], w[40]; strcpy(w, L[i]); if (!i) { num(w + strlen(w), s_book.runs + 1); strcat(w, ": AWAKE"); } int l = (int)strlen(w), c = n < l ? n : l; memcpy(q, w, (size_t)c); q[c] = 0; n -= l + 6; say(fb, 8, 34 + i * 7, i == 3 || i == 4 || i == 6 ? RGB(255, 224, 110) : RGB(176, 255, 224), q); } } if (s_ready && !(s_prev.deck_ok && s_deck) && fmodf(s_time, 1) < .7f) mid(fb, 117, RGB(150, 255, 220), "A: GO ON"); if (s_iris < 1) shut(fb, 62, 90, s_iris);
}
#include "breach_draw.inc"
#pragma GCC push_options
#pragma GCC optimize("Os")      /* titles and menus: small rather than quick */
#include "front_draw.inc"
#pragma GCC pop_options
static NOINL void g_overlay2(uint16_t *fb);
static void g_overlay(uint16_t *fb) { float was = s_time; if (s_scene == PLAY && !s_build) s_time -= s_lag; g_overlay2(fb); s_time = was; }      /* while time stands still the pictures hold still too */
static NOINL void g_overlay2(uint16_t *fb) {
    load_pal(); if (s_scene != PLAY) { s_cx = s_cy = 0; if (s_scene == TITLE) title_draw(fb); else if (s_scene == BOOK) book_draw(fb); else if (s_scene == CUT) cut_draw(fb); else over_draw(fb); return; } if (s_build) { between(fb); return; } if (s_dug) darken(); float qx = 0, qy = 0; if (s_shake > 0 && !s_menu) { float k = s_shake * 10; qx = sinf(s_time * 91) * k; qy = sinf(s_time * 77 + 1) * k; }
    int ix = (int)floorf(h.mx1 + .5f), iy = (int)floorf(h.my1 + .5f); s_cx = ix - (int)floorf(h.mx1 - s_camx + 64.5f + qx); s_cy = iy - (int)floorf(h.my1 - s_camy + 64.5f + qy); if (s_cx < 0) s_cx = 0; if (s_cy < 0) s_cy = 0; if (s_cx > s_lw * T - 128) s_cx = s_lw * T - 128; if (s_cy > s_lh * T - 128) s_cy = s_lh * T - 128;      /* the hero's place on the glass and the ground's are rounded together, or one shivers against the other */
    shine_from(); back(fb, s_cx * 64 / (s_lw * T - 128), s_cy * 48 / (s_lh * T - 128)); scenery(fb, 0); scenery(fb, 1); if (s_over > 0) holes_draw(fb); dust_draw(fb, 0); if (light_deck()) scrap_draw(fb); den_back(fb); things_draw(fb); if (TWO && is_boss(s_deck) && !s_course) blaze(fb); ground(fb); zone_front(fb); shine(fb); den_draw(fb); platforms(fb); great_front(fb); dust_draw(fb, 1); int turning = s_turnt > 0; if (s_outt > 0 && !s_course) door_light(fb, ix - s_cx, iy - s_cy, s_outt / OUT_T, !s_lay && fabsf(h.x - s_doorx) < 8 && fabsf(h.y - s_doory) < 3); if (!turning) hero(fb, ix - s_cx, iy - s_cy); if (!s_lay) { flow_draw(fb); crust_draw(fb); }
    card_worn(fb); fields_draw(fb); lasers_front(fb); for (int i = 0; i < NBLAST; i++) if (s_blast[i].on && s_blast[i].lay == s_lay) blast_draw(fb, &s_blast[i]);
    for (int z = 0; z < 2; z++) for (int i = 0; i < NBIT; i++) { Bit *b = &s_bit[i]; if (b->t <= 0 || (b->kind == 1) == z) continue; int x = (int)floorf(b->x) - s_cx, y = (int)floorf(b->y) - s_cy; float k = b->t / b->t0; if (b->kind == 4) { if (b->c == RGB(168, 216, 248)) { for (int e = 0; e < 5; e++) if ((unsigned)x < 128 && (unsigned)(y + e) < 128) fb[(y + e) * 128 + x] = blend(fb[(y + e) * 128 + x], b->c, 14); } else dot(fb, x, y, b->c); } else if (b->kind == 1) { int r = (int)(b->r * (.4f + .8f * k) + .5f); if (r < 1) dot(fb, x, y, b->c); else if (r < 3) disc(fb, x, y, r, b->c, (int)(26 * k) + 4); else puff(fb, x, y, r, b->c, (int)(24 * k) + 6); } else if (b->kind == 2) { fire(fb, x, y, b->r, 1 - k, b->x); } else { dot(fb, x, y, b->c); if (b->r > 1) { dot(fb, x + 1, y, b->c); dot(fb, x, y + 1, b->c); dot(fb, x + 1, y + 1, b->c); } } }
    spark_draw(fb); pump_draw(fb); collar_draw(fb); if (s_stillt > 0) { still_draw(fb, ix - s_cx, iy - s_cy); if (!turning) hero(fb, ix - s_cx, iy - s_cy); }
    if (turning) { tumble(fb, iy - s_cy - 6, -cosf((1 - s_turnt / .36f) * 3.1416f)); hero(fb, ix - s_cx, iy - s_cy); }
    night(fb, h.mx1 - s_cx, h.my1 - s_cy); if (h.state == OUT) dusk(fb, ix - s_cx, iy - 5 - s_cy, clampf(h.t * .9f, 0, 1));
    if (s_deck < LAST || s_course) { hud(fb); dust_draw(fb, 2); } else { int q = (int)(s_time / 3.5f) & 3; char w[32] = "STOWAWAYS HOME: "; num(w + 16, s_rescued); words(fb, 14, RGB(176, 255, 200), "HOME"); mid(fb, 30, RGB(255, 255, 255), q == 0 ? s_deep ? "THE STAR KEY OPENED THE WAY." : "THE SHIP HAS LANDED SAFELY." : q == 1 ? s_deep ? "EVERY WORLD IS OPEN TO YOU NOW." : w : q == 2 ? "ALL 9999 SLEEPERS ARE AWAKE." : "ONE OF THEM LOOKS LIKE YOU."); mid(fb, 119, RGB(220, 214, 236), "B: THE END"); } if (s_menu) panel(fb); else if (s_banner > 0) { char b[16] = "DECK "; num(b + 5, s_deck + 1); words(fb, 26, RGB(255, 240, 200), s_course ? "PRACTICE" : b); { mid(fb, 40, RGB(220, 214, 236), s_course ? PLACE[SKIN] : is_boss(s_deck) ? BNAME[s_boss.kind] : DECKS[s_theme]); if (!s_course && (is_boss(s_deck) || light_deck())) mid(fb, 49, RGB(150, 255, 220), light_deck() ? "LOW GRAVITY" : BJOB[s_boss.kind]); } } if (s_iris < 1) shut(fb, ix - s_cx, iy - 7 - s_cy, s_iris);
}
