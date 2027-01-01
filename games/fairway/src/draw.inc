/* Everything seen: the course from above with its hills, the close-up of the green, the whole hole on one screen, and the words. */
#include "bits.h"
#include "men.h"
#include "hudfont.h"
#define RGB MOTE_RGB565
#include "paint.inc"
#define CL(v, a, b) ((v) < (a) ? (a) : (v) > (b) ? (b) : (v))
/* ---- hills. LOOKS: how the height of the ground is shown (pause menu, or FW_LOOK on the desk) */
enum { LK_LIGHT = 1, LK_BANDS = 2, LK_LINES = 4, LK_BEADS = 8, LK_SOFT = 16 };
static const struct { uint8_t bits; const char *name; } LOOK[] = { { LK_LIGHT, "LIGHT" }, { LK_BANDS, "BANDS" }, { LK_LINES, "LINES" }, { LK_BEADS, "ARROWS" }, { LK_LIGHT | LK_LINES, "LIGHT+LINES" }, { LK_LIGHT | LK_LINES | LK_BEADS | LK_SOFT, "SOFT" }, { LK_LIGHT | LK_BEADS, "LIGHT+ARROWS" } };
#define NLOOK 7
static uint8_t s_look = 5;
/* ---- colours: a course style in a light */
static uint16_t s_pal[256]; static uint16_t s_sea[16], s_glint, s_foam[2]; static int s_w1x, s_w1y, s_w2x, s_w2y, s_wf, s_surf, s_wild;
static uint16_t grade(float r, float g, float b) { const Light *l = &LIGHT[s_light]; float k = (r * .3f + g * .59f + b * .11f) / 185; k = CLAMP(k, 0, 1); float c[3] = { r, g, b }; for (int i = 0; i < 3; i++) { c[i] *= (l->dark[i] + (l->sun[i] - l->dark[i]) * k) / 256; c[i] = CLAMP(c[i], 0, 255); } return MOTE_RGB565((int)c[0], (int)c[1], (int)c[2]); }
static uint16_t mixed(Rgb a, Rgb b, float t) { return grade(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t); }
static void land_palette(void); static struct { int16_t x, y; } s_fall[12]; static int s_nfall;
static void colours(void) {
    const Style *st = &STYLE[s_style]; const Light *l = &LIGHT[s_light]; static const uint8_t TALL[12] = { [ROUGH] = DEEP, [FAIR] = ROUGH, [GREEN] = APRON, [SAND] = ROUGH, [DEEP] = DEEP, [TREE] = DEEP, [OUTB] = DEEP, [TEE] = ROUGH, [APRON] = ROUGH, [ROAD] = ROUGH, [ROOF] = ROUGH }; static const Rgb STONE[2][3] = { { { 142, 134, 124 }, { 172, 164, 150 }, { 204, 196, 182 } }, { { 122, 66, 54 }, { 164, 94, 72 }, { 206, 136, 104 } } };
    for (int k = 0; k < 12; k++) { if (k == WATER) continue; static const Rgb SLATE[3] = { { 72, 78, 92 }, { 102, 110, 124 }, { 140, 148, 160 } }; const Rgb *g = k == ROOF && s_style == 12 ? SLATE : k >= ROAD ? STONE[k - ROAD] : st->g[k == TREE && H->nreal ? ROUGH : k], *u = st->g[TALL[k]]; uint16_t *p = s_pal + SLOT[k]; const float sh[3] = { .58f, .65f, .73f };
        for (int i = 0; i < 3; i++) { const Rgb c = i == 0 ? g[0] : i == 1 ? g[1] : g[2]; const float w = k == SAND ? .16f : 0; p[i] = grade(c.r * (sh[i] + w) * (l->dark[0] + 256) / 512, c.g * (sh[i] + w) * (l->dark[1] + 256) / 512, c.b * (sh[i] + w * .8f + .08f) * (l->dark[2] + 256) / 512); }
        p[3] = mixed(g[0], g[0], 0); p[4] = mixed(g[0], g[1], .55f); p[5] = mixed(g[1], g[1], 0); p[6] = mixed(g[1], g[2], .5f); p[7] = mixed(g[2], g[2], 0); p[8] = mixed(u[0], u[1], .4f); p[9] = mixed(u[1], u[2], .6f); p[10] = mixed(st->earth[0], st->earth[0], 0); p[11] = mixed(st->earth[1], st->earth[1], 0);
        for (int i = 0; i < 4; i++) p[12 + i] = mixed(st->bloom[i], st->bloom[i], 0); if (k == TREE) { p[12] = mixed(st->leaf[0], st->leaf[0], 0); p[13] = mixed(st->leaf[1], st->leaf[1], 0); } if (st->mow == M_NONE && TURF(s_style) && (k == FAIR || k == GREEN || k == TEE || k == APRON)) { static const Rgb DRY_[3][4] = { { { 150, 156, 70 }, { 172, 162, 80 }, { 110, 148, 58 }, { 96, 132, 50 } }, { { 128, 152, 64 }, { 144, 156, 72 }, { 102, 140, 54 }, { 90, 128, 48 } }, { { 118, 160, 76 }, { 132, 166, 82 }, { 92, 146, 70 }, { 84, 136, 64 } } }; const Rgb *DRY = DRY_[s_style > 13 ? s_style - 13 : 0]; const int pale = k == GREEN ? 150 : k == APRON ? 70 : k == TEE ? 40 : 0; for (int i = 0; i < 4; i++) { const Rgb u_ = DRY[i], w_ = g[1]; const Rgb v_ = { (uint8_t)(u_.r + (w_.r - u_.r) * pale / 256), (uint8_t)(u_.g + (w_.g - u_.g) * pale / 256), (uint8_t)(u_.b + (w_.b - u_.b) * pale / 256) }; p[12 + i] = mixed(v_, v_, 0); } } if (TURF(s_style) && (k == FAIR || k == GREEN || k == TEE || k == APRON || k == ROUGH || k == DEEP || k == TREE || k == OUTB)) { const Rgb o_ = st->g[k == ROUGH || k == GREEN ? FAIR : ROUGH][1]; p[8] = mixed(g[1], o_, .5f); p[9] = mixed(g[1], o_, .25f); } if (k == ROOF) { p[8] = mixed((Rgb){ 226, 214, 190 }, (Rgb){ 0, 0, 0 }, 0); p[9] = mixed((Rgb){ 92, 84, 74 }, (Rgb){ 0, 0, 0 }, 0); p[10] = mixed((Rgb){ 70, 92, 112 }, (Rgb){ 0, 0, 0 }, 0); } }
    static const Rgb STONES[6] = { { 52, 44, 44 }, { 92, 80, 74 }, { 134, 118, 102 }, { 172, 154, 130 }, { 212, 194, 162 }, { 150, 116, 66 } }; for (int i = 0; i < 6; i++) { static const Rgb BASALT[6] = { { 22, 16, 22 }, { 42, 34, 40 }, { 66, 56, 62 }, { 96, 84, 88 }, { 136, 122, 122 }, { 150, 44, 16 } }; static const Rgb MORE[3][6] = { { { 30, 50, 96 }, { 60, 96, 150 }, { 104, 146, 196 }, { 160, 200, 232 }, { 226, 242, 255 }, { 90, 190, 200 } }, { { 72, 54, 56 }, { 112, 90, 84 }, { 154, 130, 112 }, { 194, 170, 142 }, { 232, 214, 184 }, { 110, 150, 70 } }, { { 84, 72, 74 }, { 130, 112, 102 }, { 172, 152, 130 }, { 208, 188, 158 }, { 244, 230, 200 }, { 132, 150, 92 } } }; const Rgb q_ = s_style > HOTSTYLE ? MORE[s_style - FROST][i] : s_style == HOTSTYLE ? BASALT[i] : STONES[i]; s_pal[SL_ROCK + i] = mixed(q_, q_, 0); }      /* bare rock: from the cracks to the lit edges, then lichen */
    const Rgb *r = st->g[ROUGH]; uint16_t *w = s_pal + 64; w[0] = mixed(r[0], r[1], .3f); w[1] = mixed(r[1], r[2], .7f); w[2] = mixed(st->earth[1], st->earth[1], 0); w[3] = mixed(st->earth[0], st->earth[1], .4f); w[4] = mixed(st->earth[0], (Rgb){ 0, 0, 0 }, .35f); w[5] = mixed(st->rock[1], st->rock[1], 0); w[6] = mixed(st->rock[0], st->rock[1], .3f); w[7] = mixed(st->rock[0], (Rgb){ 0, 0, 0 }, .25f); w[8] = mixed(st->rock[1], (Rgb){ 255, 250, 236 }, .45f); w[9] = mixed(st->rock[0], (Rgb){ 20, 20, 40 }, .6f);
    for (int i = 0; i < 16; i++) { float t = i / 15.0f; Rgb a = t < .4f ? st->sea[0] : st->sea[1], b = t < .4f ? st->sea[1] : st->sea[2]; float q = t < .4f ? t / .4f : (t - .4f) / .6f, m = l->skyk / 256.0f; Rgb z = { (uint8_t)(l->sky.r + (l->deep.r - l->sky.r) * t), (uint8_t)(l->sky.g + (l->deep.g - l->sky.g) * t), (uint8_t)(l->sky.b + (l->deep.b - l->sky.b) * t) }; s_sea[i] = RGB((int)((a.r + (b.r - a.r) * q) * (1 - m) + z.r * m), (int)((a.g + (b.g - a.g) * q) * (1 - m) + z.g * m), (int)((a.b + (b.b - a.b) * q) * (1 - m) + z.b * m)); }
    s_glint = RGB(l->glint.r, l->glint.g, l->glint.b); s_foam[0] = RGB(l->foam.r, l->foam.g, l->foam.b); s_foam[1] = RGB((l->foam.r + st->sea[0].r) / 2, (l->foam.g + st->sea[0].g) / 2, (l->foam.b + st->sea[0].b) / 2); if (s_style == HOTSTYLE) {      /* the light of the lava on everything beside it; the seams of its banks glow */
        static const uint8_t G_[] = { ROUGH, FAIR, GREEN, DEEP, TREE, OUTB, TEE, APRON }; for (int q = 0; q < 8; q++) { s_pal[SLOT[G_[q]] + 10] = RGB(170, 40, 12); s_pal[SLOT[G_[q]] + 11] = RGB(246, 108, 22); if (q == 0 || (q > 2 && q < 6)) { s_pal[SLOT[G_[q]] + 8] = grade(118, 48, 34); s_pal[SLOT[G_[q]] + 9] = grade(9, 6, 11); } if (q == 1) { s_pal[SLOT[FAIR] + 8] = grade(48, 46, 34); s_pal[SLOT[FAIR] + 9] = grade(156, 142, 54); } }
        w[4] = RGB(196, 52, 12); w[7] = RGB(120, 26, 14); w[9] = RGB(60, 14, 16); }
    if (s_style > HOTSTYLE) land_palette();
    if (s_style == REEF) { static const Rgb SA_[8] = { { 168, 140, 112 }, { 186, 158, 126 }, { 202, 174, 138 }, { 204, 172, 122 }, { 224, 194, 142 }, { 242, 218, 168 }, { 253, 234, 190 }, { 255, 246, 214 } }; for (int i = 0; i < 8; i++) s_pal[SLOT[SAND] + i] = RGB(SA_[i].r, SA_[i].g, SA_[i].b); }
    if (s_style == SKYS) { static const Rgb RO_[6] = { { 62, 58, 88 }, { 92, 80, 104 }, { 128, 108, 118 }, { 168, 142, 132 }, { 208, 182, 158 }, { 240, 220, 190 } }; for (int i = 0; i < 6; i++) s_pal[74 + i] = grade(RO_[i].r, RO_[i].g, RO_[i].b); }
    for (int i = 0; i < 32; i++) { s_pal[i] = s_sea[CLAMP(i * 11 / 16, 0, 15)]; s_pal[i + 32] = s_sea[CLAMP(i * 11 / 16 + 3, 0, 15)]; }
}
static void land_leaf(int k, int i, float *r, float *g, float *b);
static uint16_t s_leaf[2][NPLANT][16]; static float s_time_v;      /* in the light; in the shade of other trees */
static void leaf_colours(void) { for (int k = 0; k < NPLANT; k++) for (int i = 1; i < 16; i++) { const uint16_t c = PLANT[k].col[i]; float r = (c >> 11) * 8.2f, g = (c >> 5 & 63) * 4.1f, b = (c & 31) * 8.2f; if (s_style == HOTSTYLE) { const float l = r * .3f + g * .55f + b * .15f; const float m = k == PL_DEAD ? .62f : .6f, a = k == PL_DEAD ? 26 : 6; r = a + l * m; g = a * .92f + l * m * .93f; b = a * .95f + l * m * .92f; }      /* ash-grey wood, dark stone */ if (s_style > HOTSTYLE) land_leaf(k, i, &r, &g, &b); s_leaf[0][k][i] = grade(r, g, b); s_leaf[1][k][i] = grade(r * .5f, g * .56f, b * .7f + 4); } }
static void lava_step(float t); static void land_step(float t);
static void water_step(float t) { s_time_v = t; if (VOLC) lava_step(t); else if (s_hot) land_step(t); s_surf = STYLE[s_style].surf; s_wild = STYLE[s_style].cliff > 8; s_w1x = (int)(t * 4.1f); s_w1y = (int)(t * 2.3f); s_w2x = (int)(t * 3.3f); s_w2y = (int)(t * 1.9f); s_wf = (int)(t * 44); }
/* one dot of water. Slow swells lighten and darken it; where two sheets of ripples cross runs a net of light; surf rolls in with a lace of foam behind it */
static uint16_t s_frost[8]; static int s_solid;      /* water that is frozen or dried up: its colours */
static void solid_water(void) { s_solid = MG.ice || MG.dry; const Style *st = &STYLE[s_style]; for (int i = 0; i < 8; i++) { const float t = i / 7.0f; s_frost[i] = MG.ice ? mixed((Rgb){ 142, 186, 214 }, (Rgb){ 244, 252, 255 }, t) : mixed(st->earth[0], st->earth[1], t); } }
static inline uint16_t wet(int c, int x, int y) {
    if (s_solid) { const int n = s_noise[(y & 63) * 64 + (x & 63)], r = s_ripple[(y * 2 & 63) * 64 + (x + (y >> 1) & 63)], v = (n + (r >> 2) >> 6) + (r > 214 ? 3 : r < 26 ? -2 : 0) - (c & 32 ? 2 : 0) + 1; return s_frost[v < 0 ? 0 : v > 7 ? 7 : v]; }
    const int r1 = s_ripple[((y + s_w1y) & 63) * 64 + ((x + s_w1x) & 63)], r2 = s_ripple[((y - s_w2y + 31) & 63) * 64 + ((x - s_w2x + 17) & 63)], sw = s_noise[((y - (s_w1y >> 1)) & 63) * 64 + ((x + s_w2x) & 63)], band = c & 31, shade = c & 32; int net = r1 - r2; if (net < 0) net = -net;
    if (!shade) {
        if (s_surf && !(s_wild && band > 4)) { const int p = (band * 17 + s_wf + (sw >> 1)) & 255; if (band == 0) return (r1 & 255) > 90 ? s_foam[0] : s_foam[1]; if (band < 16) { const int w = 40 - band * 2; if (p < w) return s_foam[p > w - 9]; if (p < w + 74 - band * 3 && net < 15 - (band >> 1)) return s_foam[1]; } }
        else { if (band == 0) return ((s_wf >> 1) + sw + r1 & 255) < 150 ? s_foam[0] : s_foam[1]; if (band < 6) { const int p = (band * 42 + s_wf / 2 + sw) & 255; if (p < 34 - band * 3 && r1 > 96 + band * 7) return s_foam[1]; } }
    }
    int roll = 0; if (s_surf && band > 9 && !s_wild) { const int q = (x * 2 + y * 6 + sw - (s_wf >> 1)) & 127; roll = q < 7 ? -30 : q < 26 ? 16 - (q >> 1) : 0; if (q < 2 && r1 > 178 && r2 > 118) return s_foam[1]; }
    if (s_wild && !shade && band > 5) {      /* long breakers coming in: a broken white crest, foam torn off behind it, a dark wall in front */
        const int p = (band * 4 + s_wf / 5 + (sw >> 1) + (r1 >> 5)) & 127, gap = s_noise[((y >> 1) + 20 & 63) * 64 + ((x >> 1) + (s_wf >> 8) & 63)]; if (band < 27 && gap > 96) { const int w = 5 + (gap - 96 >> 4); if (p < w) return s_foam[p > w - 3]; if (p < w + 20 && net < 14 - (p - w >> 1)) return s_foam[1]; if (p > 114) roll = -34; else if (p < 40) roll = 14; }
        if (net < 6 && sw + r1 > 292 && s_noise[((y >> 3) + (y >> 6) * 9 & 63) * 64 + ((x >> 3) + (x >> 6) * 5 & 63)] > 118) return s_glint; }
    int v = roll + band * 11 + ((sw - 128) * 3 >> 2) + ((r1 - 128) >> 2) + (shade ? 56 : 0); if (net < 13 && !shade) { v -= band < 10 ? 34 : 22; if (net < 5 && sw + r1 > 312 && s_noise[((y >> 3) + (y >> 6) * 9 & 63) * 64 + ((x >> 3) + (x >> 6) * 5 & 63)] > 126) return s_glint; } v >>= 4; return s_sea[v < 0 ? 0 : v > 15 ? 15 : v];
}
#define NPAL SL_N
#define NWATER SL_WATER
#define KIND s_kind
#define PAL s_pal
#define NSH 11
#define MIDSH 5
static uint16_t s_shp[NSH][NPAL];      /* every colour from deep shade to full sun */
static uint16_t s_lin[NSH][NPAL];      /* the same a little darker: the height lines of the SOFT look, matched to the grass they cross */
/* SOFT: how much darker a height line, how much lighter the tail and the head of an arrow, in 256ths of the ground under it. The row is the kind of ground. */
typedef struct { uint8_t line, tail, head; } Mark;
static const Mark MARK[4] = { { 13, 48, 100 }, { 12, 42, 84 }, { 18, 70, 140 }, { 10, 34, 68 } };      /* rough, fairway, deep rough, green and its edge. The user's choice: arrows of strength 2, lines of strength 1 */
static const Mark *mark_of(int kind) { return &MARK[kind == FAIR || kind == TEE ? 1 : kind == DEEP ? 2 : kind == GREEN ? 3 : 0]; }
static uint16_t tone(uint16_t c, int r, int g, int b) { int R = (c >> 11) * r >> 8, G = (c >> 5 & 63) * g >> 8, B = (c & 31) * b >> 8; return (uint16_t)((R > 31 ? 31 : R) << 11 | (G > 63 ? 63 : G) << 5 | (B > 31 ? 31 : B)); }
static void hot_or_not(void); static SMALL void shades(void) { hot_or_not(); colours(); solid_water(); if (MG.grass) for (int i = 0; i < 16; i++) s_pal[SLOT[SAND] + i] = s_pal[SLOT[FAIR] + i]; leaf_colours(); for (int s = 0; s < NSH; s++) for (int i = 0; i < NPAL; i++) { int d = s - MIDSH, k = KIND[i]; if (i < NWATER) d = 0; else if (k == TREE) d = d * 2 / 3; else if (k == SAND) d /= 2; if (d < 0) s_shp[s][i] = tone(PAL[i], 256 + d * 25, 256 + d * 21, 256 + d * 11); else s_shp[s][i] = tone(PAL[i], 256 + d * 22, 256 + d * 13, 256 + d * 4); int m = i < NWATER || k == TREE || k == SAND || k == ROAD || k == ROOF || k == ROCK ? 0 : mark_of(k)->line; s_lin[s][i] = tone(s_shp[s][i], 256 - m * 5 / 4, 256 - m, 256 - m * 3 / 4); } }
typedef struct { int16_t *h; int8_t *sh; int cols, rows, step; float x0, y0, per; } Relief;      /* a node every `step` pixels: height in 1/512 yard, light -127..127 */
static int16_t s_mh[66 * 160]; static int8_t s_ms[66 * 160]; static int16_t s_ch[28 * 28]; static int8_t s_cs[28 * 28]; static Relief s_main = { s_mh, s_ms, 65, 0, 4, 0, 0, 1 }, s_near = { s_ch, s_cs, 28, 28, 6, 0, 0, 1 / 3.0f };
static SMALL void relief(Relief *r, float gain, float lo, float hi) {
    for (int j = 0; j < r->rows; j++) for (int i = 0; i < r->cols; i++) { float gx, gy, h = height(r->x0 + i * r->step * r->per, r->y0 + j * r->step * r->per, &gx, &gy), s = 0; r->h[j * r->cols + i] = (int16_t)(h * 512);
        if (LOOK[s_look].bits & LK_LIGHT) s += (gx * .75f + gy * .66f) * gain; if (LOOK[s_look].bits & LK_BANDS) s += (floorf((h - lo) / (hi - lo + .01f) * 6.99f) - 3) * 36; r->sh[j * r->cols + i] = (int8_t)CL(s, -120, 120); }
}
static int s_nearis; static float s_glo, s_ghi;      /* whose light and height s_near holds: 0 the green's, else the look's (look.inc) */
static void relief_all(void) { float lo = 99; for (int i = 0; i < H->rows * 32; i++) if (H->high[i] * .01f < lo) lo = H->high[i] * .01f; s_main.rows = H->rows * 2 + 1; relief(&s_main, 520, lo, s_hmax); s_near.x0 = H->cx; s_near.y0 = H->cy; float a = 99, b = 0; s_near.per = 1 / 3.0f; s_nearis = 0; for (int y = 6; y < 48; y += 4) for (int x = 6; x < 48; x += 4) if (kind_at(H->cx + x, H->cy + y) == GREEN) { float h = height(H->cx + x, H->cy + y, 0, 0); if (h < a) a = h; if (h > b) b = h; } s_glo = a; s_ghi = b; relief(&s_near, 1000, a, b); }
/* ---- the view */
enum { V_MAIN, V_NEAR, V_WHOLE };
static struct { uint8_t v; float x, y; int ix, iy; float k; int ox, oy; } s_view;      /* top left corner on the map (main) or on the close-up; k: yards to a pixel of the whole-hole map */
static int s_lk, s_lkx, s_lky; static inline int lk(void) { return s_view.v == V_MAIN ? s_lk : 0; }      /* the close look (look.inc) */
#define NEARV (s_view.v == V_NEAR || lk())
static void proj(float x, float y, int *px, int *py) { if (s_view.v == V_MAIN) { const int S = s_lk ? s_lk : 1; *px = (int)floorf(x * S) - s_view.ix; *py = (int)floorf(y * S) - s_view.iy; } else if (s_view.v == V_NEAR) { *px = (int)floorf((x - H->cx) * 3) - s_view.ix; *py = (int)floorf((y - H->cy) * 3) - s_view.iy; } else { *px = (int)(x / s_view.k) + s_view.ox; *py = (int)(y / s_view.k) + s_view.oy; } }
static uint8_t s_lkok;      /* for which size the look's picture is good, 0 for none */
#include "look.inc"
#define PUT(fb, x, y, c) do { if ((unsigned)(x) < 128 && (unsigned)(y) < 128) (fb)[(y) * 128 + (x)] = (c); } while (0)
static struct { int16_t x, y; } s_burst[40]; static int s_nburst;      /* where the sea bursts on the rocks, or lava leaps up */
#include "lava.inc"
static struct { int x, y; } s_seen[2]; 
#include "lands.inc"
static const int8_t DITHER[4][4] = { { -14, 2, -10, 6 }, { 10, -6, 14, -2 }, { -8, 8, -12, 4 }, { 16, 0, 12, -4 } };
static HOT(ground) void ground(uint16_t *fb, int y0, int y1, const uint8_t *map, int cols, int rows, int cx, int cy, const Relief *r, int gap) {
    const int st = r->step, W8 = cols, H8 = rows, wox = r == &s_near && lk() ? s_lkx : 0, woy = wox || (r == &s_near && lk()) ? s_lky : 0, lines = LOOK[s_look].bits & LK_LINES, fine = LOOK[s_look].bits & LK_SOFT; uint8_t up[128]; const int inv = gap ? (1 << 22) / gap : 0, soften = st == 6 ? 1 : 0; const int rec = 65536 / st;
    for (int y = y0 - 1; y < y1; y++) {
        const int wy = cy + y; if (y < y0 && !lines) continue; uint16_t *d = y < y0 ? 0 : fb + y * 128; int ry = CL(wy, 0, H8 - 1), nj = ry / st, fj = (ry - nj * st) * rec; if (nj > r->rows - 2) { nj = r->rows - 2; fj = 65536; } const int16_t *ha = r->h + nj * r->cols, *hb = ha + r->cols; const int8_t *sa = r->sh + nj * r->cols, *sb = sa + r->cols; const uint8_t *mr = map + ry * W8; const int8_t *dr = DITHER[y & 3];
        for (int x = 0; x < 128;) {
            int wx = cx + x; if ((unsigned)wx >= (unsigned)W8) { up[x] = 0; if (d) d[x] = s_pal[SLOT[OUTB] + 4]; x++; continue; }
            int ni = wx / st, f = wx - ni * st, n = st - f; if (ni > r->cols - 2) { ni = r->cols - 2; f = st; n = 128; } if (n > 128 - x) n = 128 - x; if (n > W8 - wx) n = W8 - wx;
            int h0 = ha[ni] * 256 + ((hb[ni] - ha[ni]) * (fj >> 8)), h1 = ha[ni + 1] * 256 + ((hb[ni + 1] - ha[ni + 1]) * (fj >> 8)), s0 = sa[ni] * 256 + (sb[ni] - sa[ni]) * (fj >> 8), s1 = sa[ni + 1] * 256 + (sb[ni + 1] - sa[ni + 1]) * (fj >> 8), dh = (h1 - h0) / st, ds = (s1 - s0) / st; h0 += dh * f; s0 += ds * f;
            for (int e = x + n; x < e; x++, wx++, h0 += dh, s0 += ds) {
                int b = 0; if (inv) b = (int)(((int64_t)h0 * inv) >> 30) & 255; if (d) { int c = mr[wx]; if (c < 64) { d[x] = s_hot ? special(c, wx + wox, wy + woy, y >> 6 & 1) : wet(c, wx + wox, wy + woy); up[x] = (uint8_t)b; continue; } int tr = 0, s = ((s0 >> 8) + (tr ? 0 : dr[x & 3] >> soften) + 12 * 24 + 12) / 24 - 12 + MIDSH; if (inv && c >= NWATER && !tr && (b != up[x] || (x && b != up[x - 1]))) { if (fine) { d[x] = s_lin[s < 0 ? 0 : s >= NSH ? NSH - 1 : s][c]; up[x] = (uint8_t)b; continue; } s -= st == 6 ? 2 : 3; } d[x] = s_shp[s < 0 ? 0 : s >= NSH ? NSH - 1 : s][c];  } up[x] = (uint8_t)b;
            }
        }
    }
}
static HOT(whole) void whole(uint16_t *fb, int y0, int y1) {
    const float k = s_view.k; for (int y = y0; y < y1; y++) { uint16_t *d = fb + y * 128; float wy = (y - s_view.oy + .5f) * k; for (int x = 0; x < 128; x++) { float wx = (x - s_view.ox + .5f) * k; if (wx < 8 || wy < 8 || wx >= 248 || wy >= H->rows * 8 - 8) { d[x] = RGB(18, 40, 34); continue; } int t = s_map[(int)wy * 256 + (int)wx], s = s_ms[((int)wy >> 2) * 65 + ((int)wx >> 2)]; if (s_hot && t < 64) { d[x] = special_at(t & 31, (int)(wx * 16), (int)(wy * 16), y >> 6 & 1); continue; } if (s_kind[t] == TREE) { const uint32_t h = hash2((int)(wx / 3), (int)(wy / 3)); const Style *q = &STYLE[s_style]; const int kd = (h & 7) < 6 ? grow(q->tall, q->ntall, (int)wx >> 3, (int)wy >> 3, 6, 0xF0000000u) : grow(q->small, q->nsmall, (int)wx >> 3, (int)wy >> 3, 5, 0xF0000000u); d[x] = s_leaf[0][kd][PLANT[kd].tone[(h >> 8 & 3) == 3 ? 2 : (h >> 8 & 3) ? 1 : 0]]; if (VOLC) d[x] = (h >> 10 & 7) ? s_pal[SLOT[TREE] + 3 + (h >> 8 & 3)] : (uint16_t)(d[x] >> 1 & 0x7BEF); continue; } uint16_t c = s_shp[CL((s + 12 * 24 + 12) / 24 - 12 + MIDSH, 0, NSH - 1)][t]; if (s_kind[t] == FAIR || s_kind[t] == GREEN) c = (uint16_t)(c - (c >> 3 & 0x18E3) + (RGB(230, 255, 170) >> 3 & 0x18E3)); d[x] = c; }      /* fairway and green a touch lighter */ }
    for (int i = 0; i < H->nreal; i++) { const Real *q = &H->real[i]; const uint16_t *c = s_leaf[0][plant_of(q->kind)]; const uint8_t *tn = PLANT[plant_of(q->kind)].tone; const float cx = q->x / k + s_view.ox, cy = q->y / k + s_view.oy, r = VOLC ? .55f : q->r * .5f / k + .35f; if (q->x < 8 || q->x > 247 || q->y < 8 || q->y > H->rows * 8 - 9) continue; for (int y = (int)(cy - r); y <= (int)(cy + r); y++) if (y >= y0 && y < y1) for (int x = (int)(cx - r); x <= (int)(cx + r); x++) { const float u = x + .5f - cx, v = y + .5f - cy; if ((unsigned)x < 128 && u * u + v * v <= r * r + .3f) { uint16_t e = c[tn[u + v < -.5f * r ? 2 : u + v < .5f * r ? 1 : 0]]; fb[y * 128 + x] = VOLC ? e >> 1 & 0x7BEF : e; } } }
}
static int s_kinds = -1; static void hot_or_not(void) { s_hot = s_style >= HOTSTYLE; if (s_style != s_kinds) { s_kinds = s_style; for (int i = 0; i < SL_WATER; i++) s_kind[i] = s_style == FROST && (i & 31) < ICEEND ? ICE : WATER; }
    if (VOLC) heat(); else if (s_hot) { static const char *const N_[] = { "ICY WATER", "THE DROP", "LAGOON" }; s_haz = N_[s_style - FROST]; land_ramps(); } }
static int s_gap;

/* ---- trees and plants, seen from the side: the top moves most in the wind. Those standing in front of the golfer or the ball let them show through */
static const uint16_t s_char[16] = { 0, RGB(30, 24, 26), RGB(46, 36, 34), RGB(30, 24, 26), RGB(62, 48, 42), RGB(38, 30, 30), RGB(54, 42, 38), RGB(30, 24, 26), RGB(76, 58, 48), RGB(46, 36, 34), RGB(38, 30, 30), RGB(62, 48, 42), RGB(30, 24, 26), RGB(54, 42, 38), RGB(46, 36, 34), RGB(38, 30, 30) };      /* what a fire leaves */
static uint16_t *s_strip;      /* four small faces for the front page */
static float s_gust;
static inline int stiff(int k) { return k == PL_SAGUARO || k == PL_ORGANPIPE || k == PL_CHOLLA || k == PL_BARREL || k == PL_PRICKLYPEAR || k == PL_AGAVE || k == PL_JOSHUA || (k >= PL_BOULDERS && k <= PL_REDROCKS); }      /* what no wind moves */
static HOT(trees) void trees(uint16_t *fb, int y0, int y1) {
    const int green = s_view.v == V_NEAR, S = green ? 3 : lk() ? lk() : 1, near = S > 1, m = S == 2 ? 3 : 2, ox = green ? H->cx * 3 + s_view.ix : s_view.ix, oy = green ? H->cy * 3 + s_view.iy : s_view.iy; for (int i = 0; i < s_ntree; i++) { const Tree *t = &s_tree[i]; const int fy = t->y * S - oy; if (fy <= y0) continue; if (fy - 54 * S >= y1) break; const Leafpic *f = leaves(t, near); if (!f->px) continue; const int w0 = f->w, w = w0 * 2 / m, h = f->h * 2 / m, px = t->x * S - ox - w / 2, py = fy - h; if (py >= y1 || px >= 132 || px + w < -4) continue;
        const uint16_t *lit = t->flip & 6 ? s_char : s_leaf[0][t->kind], *dim = t->flip & 6 ? s_char : s_leaf[t->deep][t->kind]; const int thin = (fy > s_seen[0].y && py < s_seen[0].y + 12 && px < s_seen[0].x + 14 && px + w > s_seen[0].x - 14) || (fy > s_seen[1].y && py < s_seen[1].y + 12 && px < s_seen[1].x + 14 && px + w > s_seen[1].x - 14), half_ = h * 7 / 16; const float sway = stiff(t->kind) ? 0 : s_gust * h / 30.0f * sinf(s_time_v * 1.9f + t->x * .045f + t->y * .02f) / (float)(h * h);
        const int gone = t->flip & 2 ? h * 5 / 8 : t->flip & 4 ? h - 1 - h / 8 : 0; for (int r = py + gone < y0 ? y0 - py : gone; r < h && py + r < y1; r++) { const int y = py + r, up = h - r, X = px + (int)(sway * (up * up) + 64.5f) - 64; int ea, eb; const uint8_t *q = leafrow(f, r * m >> 1, &ea, &eb); uint16_t *d = fb + y * 128; const uint16_t *c0 = r > half_ ? dim : lit, *c1 = r > half_ + 3 * S ? dim : lit; const int turned = t->flip & 1, from = (turned ? w0 - eb * 2 : ea * 2) * 2 / m, to = ((turned ? w0 - ea * 2 : eb * 2) * 2 + m - 1) / m; int x = X + from < 0 ? -X : from, e = X + to > 128 ? 128 - X : to;
            for (; x < e; x++) { const int j0 = x * m >> 1, j = turned ? w0 - 1 - j0 : j0; if (m == 3 && (j < ea * 2 || j >= eb * 2)) continue; const int c = q[j >> 1] >> ((j & 1) * 4) & 15; if (!c) continue; if (thin && ((X + x + y) & 1)) { int u = X + x - s_seen[0].x, v = y - s_seen[0].y, u2 = X + x - s_seen[1].x, v2 = y - s_seen[1].y; if (u * u + v * v < 150 || u2 * u2 + v2 * v2 < 150) continue; } d[X + x] = ((x + r) & 1 ? c0 : c1)[c]; } } }
}
static void sky_view(void) { const int f1 = 110, f2 = 190; const int x = s_lvz ? s_lvx + (s_view.ix * s_lvm >> 8) : 0, y = s_lvz ? s_lvy + (s_view.iy * s_lvm >> 8) : 0; s_sky1x = x * f1 / 256 - 6000; s_sky1y = y * f1 / 256 - 6000; s_sky2x = x * f2 / 256 - 6000; s_sky2y = y * f2 / 256 - 6000; }
static void find_sea(void); static void find_peaks(void); static void peaks(uint16_t *fb, int y0, int y1); static SMALL void find_falls(void) { s_nfall = 0; if (s_style == REEF) find_sea(); if (s_style != SKYS) return; find_peaks(); for (int t = 0; t < 4000 && s_nfall < 10; t++) { const uint32_t h = hash2(t + H->tee[0], 3); const int x = 6 + h % 244, y = 6 + (h >> 9) % (H->rows * 8 - 40), o = y * 256; if (s_kind[s_map[o + x]] == WATER || s_kind[s_map[o + x]] == FAIR) continue; int ok = 1; for (int j = 1; j < 30 && ok; j += 3) for (int i = -3; i < 4; i += 3) ok &= s_kind[s_map[o + j * 256 + x + i]] == WATER || s_kind[s_map[o + j * 256 + x + i]] == ROCK; if (!ok || s_kind[s_map[o + 256 + x]] != WATER) continue; for (int q = 0; q < s_nfall && ok; q++) { const int a = s_fall[q].x - x, b = s_fall[q].y - y; ok = a * a + b * b > 34 * 34; } if (ok) { s_fall[s_nfall].x = (int16_t)x; s_fall[s_nfall++].y = (int16_t)y; } } }
static void course(uint16_t *fb, int y0, int y1) {
    if (s_hot) { const int g = s_view.v == V_NEAR; lava_view(g ? 3 : s_view.v == V_WHOLE ? 0 : lk() ? lk() : 1, g ? H->cx : 0, g ? H->cy : 0); if (s_style == SKYS) sky_view(); }
    if (lk()) ground(fb, y0, y1, LKMAP, LKW, LKW, s_view.ix - s_lkx, s_view.iy - s_lky, &s_near, LOOK[s_look].bits & LK_LINES ? 768 : 0); else if (s_view.v == V_MAIN) ground(fb, y0, y1, s_map, 256, H->rows * 8, s_view.ix, s_view.iy, &s_main, LOOK[s_look].bits & LK_LINES ? 768 : 0); else if (s_view.v == V_NEAR) ground(fb, y0, y1, s_close, CLOSE, CLOSE, s_view.ix, s_view.iy, &s_near, LOOK[s_look].bits & LK_LINES ? 128 : 0); else whole(fb, y0, y1);
    if (s_style == SKYS) islets(fb, y0, y1); else if (s_style == REEF) sea_life(fb, y0, y1);
    if (s_view.v != V_WHOLE) trees(fb, y0, y1);
    if (s_style == SKYS) peaks(fb, y0, y1);
}
/* ---- small things */
static uint16_t half(uint16_t a, uint16_t b) { return (uint16_t)(((a & 0xF7DE) >> 1) + ((b & 0xF7DE) >> 1)); }
static void soft(uint16_t *fb, int x, int y, uint16_t c) { if ((unsigned)x < 128 && (unsigned)y < 128) fb[y * 128 + x] = half(fb[y * 128 + x], c); }
static void bit(uint16_t *fb, int n, int x, int y, int w, int h, int fl) { mote->blit(fb, &bits_img, x, y, n * 16, 0, w, h, fl, 0, 128); }
static void box(uint16_t *fb, int x, int y, int w, int h, uint16_t c) { mote->draw_rect(fb, x, y, w, h, c, 1, 0, 128); }
static void veil(uint16_t *fb, int x, int y, int w, int h) { for (int j = y < 0 ? 0 : y; j < y + h && j < 128; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < 128; i++) { uint16_t c = fb[j * 128 + i]; fb[j * 128 + i] = half((c & 0xF7DE) >> 1, RGB(10, 24, 40)); } }
static uint8_t s_gl[96][6], s_glw[96];
static void letters(void) { for (int c = 0; c < 64; c++) { int w = 0; for (int j = 0; j < 6; j++) for (int i = 0; i < 4; i++) if (mote_img_texel(&hudfont_img, c * 4 + i, 18 + j) != hudfont_img.key) { s_gl[c][j] |= 1 << i; if (i + 1 > w) w = i + 1; } s_glw[c] = c ? w : 2; } }
static int small_w(const char *s) { int w = 0; for (; *s; s++) w += s_glw[(*s - 32) & 63] + 1; return w ? w - 1 : 0; }
static int small(uint16_t *fb, const char *s, int x, int y, uint16_t c) { for (; *s; s++) { int g = (*s - 32) & 63; for (int j = 0; j < 6; j++) for (int i = 0; i < 4; i++) if (s_gl[g][j] >> i & 1) { PUT(fb, x + i + 1, y + j + 1, RGB(14, 26, 40)); PUT(fb, x + i, y + j, c); } x += s_glw[g] + 1; } return x; }
static int big_w(const char *s, int f) { const MoteFont *F = mote->ui_font(f); int w = 0; for (; *s; s++) w += F->glyphs[*s - F->first].adv; return w; }
static int big(uint16_t *fb, const char *s, int x, int y, uint16_t c, int f) { const MoteFont *F = mote->ui_font(f); mote->text_font(fb, F, s, x + 1, y + 1, RGB(14, 26, 40)); return mote->text_font(fb, F, s, x, y, c); }
/* waves bursting on the rocks: a white plume thrown up, falling back as mist. The places are found once, when the hole is painted */
static SMALL void find_bursts(void) {
    find_falls(); s_nburst = 0; if (s_hot) { for (int j = 4; j < H->rows * 8 - 4 && s_nburst < 26; j += 3) for (int i = 6; i < 250 && s_nburst < 26; i += 5) { const int c = s_map[j * 256 + i]; if (c > 63 || (c & 31) < 5) continue; int ok = 1; for (int q = 0; q < s_nburst && ok; q++) { const int a = s_burst[q].x - i, b = s_burst[q].y - j; ok = a * a + b * b > 26 * 26; } if (ok) { s_burst[s_nburst].x = (int16_t)i; s_burst[s_nburst++].y = (int16_t)j; } } s_nlava = s_nburst; for (int t = 0; t < 500 && s_nburst < 40; t++) { const uint32_t h = hash2(t + H->tee[0], H->pin[0][1]); const int i = 14 + h % 228, j = 14 + (h >> 9) % (H->rows * 8 - 28), k = s_kind[s_map[j * 256 + i]]; int ok = k == DEEP || k == ROCK || (k == TREE && (h >> 28) < 3); for (int q = 0; q < s_nburst && ok; q++) { const int a = s_burst[q].x - i, b = s_burst[q].y - j; ok = a * a + b * b > (q < s_nlava ? 16 * 16 : 48 * 48); } if (ok) { s_burst[s_nburst].x = (int16_t)i; s_burst[s_nburst++].y = (int16_t)j; } } return; } if (STYLE[s_style].cliff <= 8) return;
    for (int j = 3; j < H->rows * 8 - 3 && s_nburst < 40; j += 3) for (int i = 3; i < 253 && s_nburst < 40; i += 2) { const int c = s_map[j * 256 + i]; if (c < 69 || c > 73 || (s_map[j * 256 + i + 3] > 3 && s_map[j * 256 + i - 3] > 3)) continue; int ok = 1; for (int q = 0; q < s_nburst && ok; q++) { const int a = s_burst[q].x - i, b = s_burst[q].y - j; ok = a * a + b * b > 21 * 21; } if (ok) { s_burst[s_nburst].x = (int16_t)i; s_burst[s_nburst++].y = (int16_t)j; } }
}
static SMALL void spray(uint16_t *fb) {
    if (VOLC) { fountains(fb); return; } if (s_hot) { land_life(fb); return; } if (!s_wild || s_view.v == V_WHOLE) return; const int S = s_view.v == V_NEAR ? 3 : lk() ? lk() : 1, gx_ = s_view.v == V_NEAR ? H->cx : 0, gy_ = s_view.v == V_NEAR ? H->cy : 0;
    for (int q = 0; q < s_nburst; q++) { const uint32_t h = hash2(q + 60, 5); const float per = 3.4f + (h & 255) * .012f, at = s_time_v + (h >> 8 & 255) * .03f; const int n = (int)(at / per); const float t = at - n * per, life = 1.5f; if (t > life) continue; const uint32_t g = hash2(q, n); if ((g & 3) == 0) continue;
        const int cx = (s_burst[q].x - gx_) * S - s_view.ix, cy = (s_burst[q].y - gy_) * S - s_view.iy; if (cx < -30 || cx > 158 || cy < -10 || cy > 160) continue; const float big = (.7f + (g >> 2 & 63) / 90.0f) * S;
        const int rx = (int)((4 + 9 * t) * big), ry = (int)((2 + 4 * t) * big); for (int v = -ry; v <= ry; v++) for (int u = -rx; u <= rx; u++) if (u * u * ry * ry + v * v * rx * rx < rx * rx * ry * ry && (hash2(cx + s_view.ix + u, cy + s_view.iy + v + n) & 255) < (life - t) * 190) { if (t < .55f && u * u * ry * ry + v * v * rx * rx < rx * rx * ry * ry / 3) PUT(fb, cx + u, cy + v - (int)(5 * t * big), s_foam[((u + v) & 3) == 0]); else soft(fb, cx + u, cy + v - (int)(5 * t * big), s_foam[0]); }
        for (int k = 0; k < 80; k++) { const uint32_t r = hash2(k + q * 50, n); const float vx = ((int)(r & 255) - 128) * .075f, up = 8 + (r >> 8 & 255) * .10f - fabsf(vx) * .8f, z = (up * t - 15 * t * t) * big; if (z < -1) continue; const int x = cx + (int)(vx * t * big), y = cy - (int)z; if (t < .75f || (k & 1)) PUT(fb, x, y, s_foam[k % 5 == 0]); else soft(fb, x, y, s_foam[0]); if (S > 1 || (t < .7f && k % 2 == 0)) soft(fb, x + 1, y, s_foam[0]); } }
}
#ifdef MOTE_HOST
static void fits(const char *s, int w) { if (w > 126 && getenv("FW_WIDTHS")) fprintf(stderr, "TOO WIDE %d: %s\n", w, s); }
#else
#define fits(s, w)
#endif
static void mid(uint16_t *fb, const char *s, int y, uint16_t c, int f) { int w = big_w(s, f); fits(s, w); big(fb, s, 64 - w / 2, y, c, f); }
static void smid(uint16_t *fb, const char *s, int x, int y, uint16_t c) { int w = small_w(s); fits(s, w); small(fb, s, x - w / 2, y, c); }
static char *add(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *num(char *p, int v) { char t[12]; int n = 0; if (v < 0) { *p++ = '-'; v = -v; } do t[n++] = '0' + v % 10; while (v /= 10); while (n) *p++ = t[--n]; *p = 0; return p; }
static char *par_txt(char *p, int d) { if (!d) return add(p, "E"); if (d > 0) *p++ = '+'; return num(p, d); }
#define WHITE RGB(255, 255, 255)
#define GOLD RGB(255, 214, 72)
#define PALE RGB(190, 210, 224)
#define INK RGB(14, 26, 40)
static void arrow(uint16_t *fb, int x, int y, int dir) { static const uint8_t F[8][2] = { { 9, 0 }, { 10, 0 }, { 16, 0 }, { 10, MOTE_SPR_VFLIP }, { 9, MOTE_SPR_VFLIP }, { 10, MOTE_SPR_HFLIP | MOTE_SPR_VFLIP }, { 16, MOTE_SPR_HFLIP }, { 10, MOTE_SPR_HFLIP } }; bit(fb, F[dir][0], x, y, 11, 11, F[dir][1]); }
static void lift(uint16_t *fb, int x, int y, int m) { if ((unsigned)x < 128 && (unsigned)y < 128) fb[y * 128 + x] = tone(fb[y * 128 + x], 256 + m, 256 + m * 3 / 4, 256 + m / 2); }      /* the ground's colour, a little lighter: light and shadow stay in it */
/* beads that run downhill: the steeper, the longer and the brighter. In the close-up always, on the course only with that look */
static SMALL void beads(uint16_t *fb, float t, int bottom) {
    const int green = s_view.v == V_NEAR, near = NEARV, gap = near ? 13 : 16; const float yd = green ? 1 / 3.0f : lk() ? 1.0f / lk() : 1; const int x0 = -(s_view.ix % gap) - gap, y0 = -(s_view.iy % gap) - gap;      /* every bead belongs to a spot on the ground, one row more all round, so that scrolling only carries them along */
    for (int py = y0; py < bottom + gap; py += gap) for (int px = x0; px < 128 + gap; px += gap) { const int phase = ((px + s_view.ix) * 7 + (py + s_view.iy) * 5) & 15; float wx = (green ? H->cx : 0) + (px + s_view.ix) * yd, wy = (green ? H->cy : 0) + (py + s_view.iy) * yd; if (wx < 9 || wy < 9) continue; int k = kind_at(wx, wy); if (near ? k != GREEN : k == WATER || k == TREE || k == OUTB || (k == SAND && LOOK[s_look].bits & LK_SOFT)) continue; float gx, gy; height(wx, wy, &gx, &gy); float s = sqrtf(gx * gx + gy * gy); if (s < (near ? .006f : .065f)) continue;
        float ux = -gx / s, uy = -gy / s, L = near ? 2 + s * 130 : 3 + s * 28; if (L > 9) L = 9; uint16_t c = near ? RGB(255, 255, 220) : WHITE;
        if (near) { float q = t * (.5f + s * 9) + phase / 16.0f; q -= floorf(q); int n = 1 + (int)(s * 60); if (n > 5) n = 5; for (int i = 0; i <= n; i++) { float d = q * 13 - 6 - i; int X = px + (int)(ux * d + 64.5f) - 64, Y = py + (int)(uy * d + 64.5f) - 64; if (Y < bottom) { if (i == 0) PUT(fb, X, Y, c); else soft(fb, X, Y, c); } } }
        else if (LOOK[s_look].bits & LK_SOFT) {      /* small, fine, in the colour of the grass, drifting downhill */
            const Mark *m = mark_of(k); float q = t * (.35f + s * 1.6f) + phase / 16.0f; q -= floorf(q); int n = 2 + (int)(s * 14), X, Y; if (n > 5) n = 5; float d = q * 7 - 3 + n * .5f; for (int i = 0; i <= n; i++) { X = px + (int)(ux * (d - i) + 64.5f) - 64; Y = py + (int)(uy * (d - i) + 64.5f) - 64; if (Y < bottom) lift(fb, X, Y, i ? m->tail : m->head); }
            for (int e = -1; e <= 1; e += 2) { X = px + (int)(ux * (d - 1.2f) - uy * e * 1.2f + 64.5f) - 64; Y = py + (int)(uy * (d - 1.2f) + ux * e * 1.2f + 64.5f) - 64; if (Y < bottom) lift(fb, X, Y, (m->head + m->tail) / 2); }
        }
        else { float hx = px + ux * L * .5f, hy = py + uy * L * .5f; for (int i = 0; i < (int)L; i++) soft(fb, (int)(hx - ux * i), (int)(hy - uy * i), c); PUT(fb, (int)hx, (int)hy, c); for (int i = 1; i < 3; i++) { PUT(fb, (int)(hx - ux * i - uy * i), (int)(hy - uy * i + ux * i), c); PUT(fb, (int)(hx - ux * i + uy * i), (int)(hy - uy * i - ux * i), c); } }
    }
}
