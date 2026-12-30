/* TerraMote 2 — the sky and the far country behind the ground.
 *
 * All of it is worked out in the game from the world's seed and the place you
 * stand in: the colours follow the hour, and the mountains, hills and trees
 * change with the land (forest, snow, desert, corruption), fading from one to
 * the next as you walk. sky_prepare() runs once a frame and works out one
 * outline per screen column; sky_draw() paints a band of rows, on both cores.
 * Every pixel painted here carries the "gives its own light" mark, so the
 * darkness pass leaves the night sky alone. */
#include "terra.h"
#include <math.h>

typedef struct { int r, g, b; } C3;
#define C(r,g,b) { r, g, b }

static uint32_t ph(int x) { uint32_t h = (uint32_t)x * 2654435761u; h ^= h >> 15; h *= 2246822519u; return h ^ (h >> 13); }
static int wseed(int k) { return (int)((g_seed >> 8) & 0xFFFF) * k; }
static float fr(uint32_t h, int s) { return (float)((h >> s) & 255) / 255.0f; }
static C3 mixc(C3 a, C3 b, float t) {
    return (C3){ a.r + (int)((b.r - a.r) * t), a.g + (int)((b.g - a.g) * t), a.b + (int)((b.b - a.b) * t) };
}
static uint16_t pack(C3 c) {
    int r = c.r < 0 ? 0 : c.r > 255 ? 255 : c.r, g = c.g < 0 ? 0 : c.g > 255 ? 255 : c.g, b = c.b < 0 ? 0 : c.b > 255 ? 255 : c.b;
    return GLOW(MOTE_RGB565(r, g, b));
}
static uint16_t mix16(uint16_t a, uint16_t b, int q) {        /* q sixteenths of b over a */
    int ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31, br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
    return GLOW((uint16_t)(((ar + ((br - ar) * q >> 4)) << 11) | ((ag + ((bg - ag) * q >> 4)) << 5) | (ab + ((bb - ab) * q >> 4))));
}

/* ------------------------------------------------------------------ hours -- */
static void hours(float *day, float *dusk) {
    float t = g_time, d, u = 0;
    if (t < 0.04f)      d = 0.5f + 0.5f * (t / 0.04f);        /* dawn runs across the wrap at midnight */
    else if (t < 0.56f) d = 1.0f;
    else if (t < 0.62f) d = 1.0f - (t - 0.56f) / 0.06f;
    else if (t < 0.96f) d = 0.0f;
    else                d = 0.5f * ((t - 0.96f) / 0.04f);
    if (t > 0.52f && t < 0.66f) u = 1.0f - fabsf((t - 0.59f) / 0.07f);
    if (t > 0.955f)      u = (t - 0.955f) / 0.045f;
    else if (t < 0.045f) u = 1.0f - t / 0.045f;
    *day = d; *dusk = u < 0 ? 0 : u;
}
float sky_day(void) { float d, u; hours(&d, &u); return d; }
void sky_light(int rgb[3]) {                                  /* what falls on the ground */
    float d, u; hours(&d, &u);
    C3 c = mixc((C3)C(98, 122, 186), (C3)C(258, 256, 248), d);
    c = mixc(c, (C3)C(250, 172, 122), u * 0.62f * (0.45f + 0.55f * d));
    rgb[0] = c.r; rgb[1] = c.g; rgb[2] = c.b;
}

/* ------------------------------------------------------------------ lands -- */
/* forest, snow, desert, corruption */
static const C3 k_top[4]  = { C(48,112,220),  C(92,140,210),  C(52,122,212),  C(62,44,104) };
static const C3 k_sky[4]  = { C(108,172,240), C(160,196,234), C(136,190,222), C(118,76,136) };
static const C3 k_low[4]  = { C(168,216,246), C(220,234,248), C(250,220,166), C(176,116,160) };
static const C3 k_far[4]  = { C(96,142,180),  C(142,170,208), C(214,152,110), C(98,72,122) };
static const C3 k_farD[4] = { C(66,110,152),  C(104,134,182), C(178,112,88),  C(70,48,96) };
static const C3 k_mid[4]  = { C(66,130,120),  C(110,150,176), C(222,170,104), C(80,54,98) };
static const C3 k_near[4] = { C(62,138,70),   C(206,222,238), C(236,196,120), C(84,56,96) };
static const C3 k_nrD[4]  = { C(30,88,58),    C(140,168,204), C(196,144,88),  C(46,28,62) };
static const C3 k_tree[4] = { C(34,102,60),   C(52,96,104),   C(98,130,72),   C(36,20,52) };
static const float k_steep[4] = { 0.62f, 0.86f, 0.80f, 1.75f };
static const float k_tall[4]  = { 1.0f, 1.35f, 1.0f, 1.25f };
static const float k_cap[4]   = { 0.16f, 0.62f, 0.0f, 0.0f };
static const float k_flat[4]  = { 0, 0, 1, 0 };

static float s_w[4];                                          /* how much of each land */
static float blend4(const float v[4]) { return v[0] * s_w[0] + v[1] * s_w[1] + v[2] * s_w[2] + v[3] * s_w[3]; }
static C3 blendc(const C3 v[4]) {
    float r = 0, g = 0, b = 0;
    for (int i = 0; i < 4; i++) { r += v[i].r * s_w[i]; g += v[i].g * s_w[i]; b += v[i].b * s_w[i]; }
    return (C3){ (int)r, (int)g, (int)b };
}

/* ------------------------------------------------------- worked out per frame */
#define W MOTE_FB_W
static uint8_t  s_vis;                                        /* any sky on the screen */
static int16_t  s_ground[W];                                  /* first ground row, world pixels */
static int      s_hb;                                         /* horizon, screen row */
static uint16_t s_sky[MOTE_FB_H];
typedef struct { int16_t top[W], sum[W], peak[W]; uint8_t flat[W]; } Range;   /* summit column and row per column */
static Range s_rng[2];
static uint16_t s_rl[2], s_rd[2], s_snow[2], s_snowd[2];
static float s_capk;
static int16_t s_mid[W], s_near[W];
static uint16_t s_midc[2], s_nearc[4], s_treec[3], s_mist;
static int s_lit_left;
typedef struct { int16_t x, y; uint8_t kind, h; } Tree;
static Tree s_tree[20]; static int s_ntree;
#define NCL 6
#define CLW 58
typedef struct { int16_t x, y; uint8_t w, up[CLW]; } Cloud;
static Cloud s_cl[NCL];
static uint16_t s_cc[3];
static int s_sx, s_sy, s_night;
static uint16_t s_disc[3], s_halo;

static float smooth_noise(float x, int seed) {
    int xi = (int)floorf(x); float f = x - xi; f = f * f * (3 - 2 * f);
    float a = fr(ph(xi * 2 + seed), 0), b = fr(ph((xi + 1) * 2 + seed), 0);
    return a + (b - a) * f;
}

/* one range of mountains: a row of separate peaks, each with its own height and
 * slopes. The higher outline wins, and remembers which peak it belongs to. */
static void range_make(Range *g, float cam, float par, float pitch, float hmin, float hmax, int seed, int base, float steep, float tall, float flat) {
    float x0 = cam * par;
    int i0 = (int)floorf(x0 / pitch) - 2, n = (int)(W / pitch) + 5;
    for (int x = 0; x < W; x++) { g->top[x] = 999; g->sum[x] = 0; g->peak[x] = 999; g->flat[x] = 0; }
    for (int k = 0; k < n; k++) {
        uint32_t h = ph((i0 + k) * 7 + seed);
        float px = (i0 + k + 0.2f + 0.6f * fr(h, 0)) * pitch - x0;
        float ht = (hmin + (hmax - hmin) * fr(h, 8)) * tall;
        float sl = steep * (0.75f + 0.5f * fr(h, 16)), sr = steep * (0.75f + 0.5f * fr(h, 23));
        float cut = ht * (1.0f - flat * (0.30f + 0.25f * fr(h, 5)));       /* desert: tops sliced flat */
        int xa = (int)(px - ht / sl) - 1, xb = (int)(px + ht / sr) + 1;
        if (xa < 0) xa = 0; if (xb > W - 1) xb = W - 1;
        for (int x = xa; x <= xb; x++) {
            float d = x - px, y = ht - (d < 0 ? -d * sl : d * sr);
            uint32_t j = ph((int)floorf((x + x0) / 3.0f) + seed * 3);       /* small broken steps on the outline */
            y += (float)(j & 3) * 0.6f - 0.9f;
            int fl = 0;
            if (y > cut) { y = cut; fl = 1; }
            else if (flat > 0.5f) y = cut - (cut - y) * 2.6f;               /* and steep below the edge */
            int t = base - (int)y;
            if (y > 0 && t < g->top[x]) { g->top[x] = (int16_t)t; g->sum[x] = (int16_t)px; g->peak[x] = (int16_t)(base - ht); g->flat[x] = (uint8_t)fl; }
        }
    }
}

static void cover_find(void);
void sky_prepare(void) {
    float day, dusk; hours(&day, &dusk);
    s_night = IS_NIGHT();
    int hrow = WROWS;
    for (int c = 0; c < WCOLS; c++) { int s = world_surface_row_natural(c); if (s < hrow) hrow = s; }
    s_hb = (int)((hrow * TILE - g_cam_y) * 0.25f) + 66;
    s_vis = 0;
    for (int x = 0; x < W; x++) {
        s_ground[x] = (int16_t)((world_surface_row_natural((x + g_cam_x) / TILE) + 1) * TILE);
        if (s_ground[x] > g_cam_y) s_vis = 1;
    }
    if (!s_vis) return;
    cover_find();
    /* which land: a soft count of the columns around the middle of the screen */
    for (int i = 0; i < 4; i++) s_w[i] = 0;
    int cc = (g_cam_x + W / 2);
    float tot = 0;
    for (int k = -12; k <= 12; k++) {
        float w = 13.0f - (k < 0 ? -k : k);
        int c = mote_clampi((cc + k * 12) / TILE, 0, WCOLS - 1);
        s_w[world_biome(c) & 3] += w; tot += w;
    }
    for (int i = 0; i < 4; i++) s_w[i] /= tot;

    /* light of the hour on the far country */
    C3 nt = C(12, 16, 44), nl = C(38, 52, 96);
    C3 top = mixc(nt, blendc(k_top), day), mid = mixc((C3)C(20, 28, 66), blendc(k_sky), day), low = mixc(nl, blendc(k_low), day);
    top = mixc(top, (C3)C(92, 58, 128), dusk * 0.75f);
    low = mixc(low, (C3)C(255, 150, 92), dusk * 0.85f);
    mid = mixc(mid, (C3)C(204, 100, 118), dusk * 0.80f);
    for (int y = 0; y < MOTE_FB_H; y++) {
        float t = 1.0f - (float)(s_hb - y) / 78.0f; t = t < 0 ? 0 : t > 1 ? 1 : t;
        s_sky[y] = pack(t < 0.55f ? mixc(top, mid, t / 0.55f) : mixc(mid, low, (t - 0.55f) / 0.45f));
    }
    /* everything further off takes on the colour of the sky near the horizon */
    C3 nightc = C(16, 24, 54), hz = low;
    #define SHADE(c, haze) mixc(mixc(mixc(nightc, c, 0.16f + 0.84f * day), (C3)C(150, 74, 84), dusk * 0.35f), hz, haze)
    C3 fa = blendc(k_far), fd = blendc(k_farD), nr = blendc(k_near), nd = blendc(k_nrD), md = blendc(k_mid), tr = blendc(k_tree);
    s_rl[0] = pack(SHADE(fa, 0.52f)); s_rd[0] = pack(SHADE(fd, 0.46f));
    s_rl[1] = pack(SHADE(fa, 0.24f)); s_rd[1] = pack(SHADE(fd, 0.18f));
    C3 sn = C(240, 246, 255), ss = C(172, 194, 230);
    s_snow[0] = pack(SHADE(sn, 0.30f)); s_snowd[0] = pack(SHADE(ss, 0.36f));
    s_snow[1] = pack(SHADE(sn, 0.08f)); s_snowd[1] = pack(SHADE(ss, 0.12f));
    s_midc[0] = pack(SHADE(md, 0.20f)); s_midc[1] = pack(SHADE(mixc(md, tr, 0.35f), 0.12f));
    s_nearc[0] = pack(SHADE(mixc(nr, (C3)C(255, 250, 190), 0.22f), 0.0f));
    s_nearc[1] = pack(SHADE(nr, 0.02f));
    s_nearc[2] = pack(SHADE(mixc(nr, nd, 0.5f), 0.02f));
    s_nearc[3] = pack(SHADE(nd, 0.02f));
    s_treec[0] = pack(SHADE(mixc(tr, nr, 0.35f), 0.04f)); s_treec[1] = pack(SHADE(tr, 0.04f)); s_treec[2] = pack(SHADE(mixc(sn, nr, 0.2f), 0.02f));
    s_mist = pack(mixc(hz, (C3)C(255, 255, 255), 0.25f * day));

    float steep = blend4(k_steep), tall = blend4(k_tall), flat = blend4(k_flat);
    s_capk = blend4(k_cap);
    range_make(&s_rng[0], (float)g_cam_x, 0.08f, 66.0f, 30.0f, 50.0f, 4241 + wseed(5), s_hb + 1, steep, tall, flat);
    range_make(&s_rng[1], (float)g_cam_x, 0.13f, 52.0f, 16.0f, 33.0f, 977 + wseed(7), s_hb + 2, steep * 0.95f, tall, flat);

    /* the wooded ridge in the middle distance, then the near hills */
    for (int x = 0; x < W; x++) {
        float q = g_cam_x * 0.20f + x, m = smooth_noise(q * 0.022f, 311 + wseed(11)) * 13.0f;
        int cell = (int)floorf(q / 4.0f); float f = (q / 4.0f - cell) * 2 - 1;
        float tooth = (1.0f - fabsf(f)) * (2.0f + 3.0f * fr(ph(cell + 51), 0));
        float round_ = sqrtf(1.0f - f * f) * (1.6f + 2.0f * fr(ph(cell + 51), 0));
        s_mid[x] = (int16_t)(s_hb + 3 - m - (round_ * s_w[0] + tooth * s_w[1] + tooth * 0.7f * s_w[3]));
        float n = g_cam_x * 0.32f + x;
        float dn = smooth_noise(n * 0.030f, 977 + wseed(3)) * 14.0f;
        s_near[x] = (int16_t)(s_hb + 11 - dn);
    }
    /* single trees standing on the near hills */
    s_ntree = 0;
    float n0 = g_cam_x * 0.32f; int i0 = (int)floorf(n0 / 13.0f) - 1;
    for (int k = 0; k < 13 && s_ntree < 20; k++) {
        uint32_t h = ph((i0 + k) * 5 + 63 + wseed(13));
        int x = (int)((i0 + k) * 13 + (h & 7) - n0);
        int kind = 0; float best = 0;
        for (int i = 0; i < 4; i++) if (s_w[i] > best) { best = s_w[i]; kind = i; }
        int odds = kind == 2 ? 3 : 6;                          /* the desert has few */
        if ((int)((h >> 5) & 7) >= odds || x < 0 || x >= W) continue;
        int th = (int)((6 + (int)((h >> 9) & 3)) * (best * 2 - 1.0f) + 0.5f);
        if (th < 3) continue;
        s_tree[s_ntree++] = (Tree){ (int16_t)x, (int16_t)(s_near[x] + 1), (uint8_t)kind, (uint8_t)th };
    }
    /* clouds: heaps of round puffs on a flat base, drifting slowly */
    for (int k = 0; k < NCL; k++) {
        uint32_t h = ph(k * 191 + 7);
        Cloud *q = &s_cl[k];
        int span = W + 100; float speed = 1.0f + ((h >> 4) & 3) * 0.2f;
        int sx = (int)(((h % 997) + (int)(g_time * 850.0f * speed) - g_cam_x / (5 + (int)((h >> 6) & 3))) % span);
        if (sx < 0) sx += span;
        int w = 26 + (int)((h >> 14) & 31); if (w > CLW) w = CLW;
        q->x = (int16_t)(sx - 62); q->w = (uint8_t)w;
        q->y = (int16_t)(24 + (int)((h >> 20) % 22));
        for (int x = 0; x < w; x++) q->up[x] = 0;
        int np = 4 + (w > 40);
        for (int p = 0; p < np; p++) {
            uint32_t g = ph(k * 331 + p * 61 + 11);
            float mid = 1.0f - fabsf((p + 0.5f) / np * 2 - 1);
            float r = (3.2f + 5.0f * mid + 1.6f * fr(g, 3)) * (w > 40 ? 1.12f : 0.92f);
            float cx = r + (w - 2 * r) * (np > 1 ? (float)p / (np - 1) : 0.5f);
            for (int x = (int)(cx - r); x <= (int)(cx + r); x++) {
                if (x < 0 || x >= w) continue;
                float d = r * r - (x - cx) * (x - cx);
                if (d > 0) { int u = (int)(sqrtf(d) * 0.95f + mid * 1.5f); if (u > q->up[x]) q->up[x] = (uint8_t)u; }
            }
        }
    }
    C3 c0 = mixc((C3)C(70, 84, 132), (C3)C(255, 255, 255), day), c1 = mixc((C3)C(48, 60, 104), (C3)C(226, 236, 248), day), c2 = mixc((C3)C(34, 44, 84), (C3)C(182, 204, 232), day);
    c0 = mixc(c0, (C3)C(255, 206, 150), dusk * 0.8f); c1 = mixc(c1, (C3)C(236, 142, 124), dusk * 0.75f); c2 = mixc(c2, (C3)C(146, 86, 124), dusk * 0.75f);
    if (s_w[3] > 0) { c0 = mixc(c0, (C3)C(150, 110, 160), s_w[3] * 0.75f * (0.3f + 0.7f * day)); c1 = mixc(c1, (C3)C(112, 78, 130), s_w[3] * 0.75f * (0.3f + 0.7f * day)); c2 = mixc(c2, (C3)C(82, 54, 104), s_w[3] * 0.75f * (0.3f + 0.7f * day)); }
    s_cc[0] = pack(c0); s_cc[1] = pack(c1); s_cc[2] = pack(c2);

    float t = g_time, p = (t < 0.60f) ? (t / 0.60f) : ((t - 0.60f) / 0.40f);
    s_sx = (int)(p * (W + 40)) - 20;
    s_sy = 46 - (int)(sinf(p * 3.14159f) * 24.0f);           /* its arc stays below the hotbar */
    if (t < 0.60f) {
        C3 s0 = mixc((C3)C(255, 250, 206), (C3)C(255, 214, 128), dusk), s1 = mixc((C3)C(255, 226, 110), (C3)C(255, 140, 70), dusk);
        s_disc[0] = pack(s0); s_disc[1] = pack(s1); s_halo = pack(mixc((C3)C(255, 244, 200), (C3)C(255, 170, 100), dusk));
    } else {
        s_disc[0] = pack((C3)C(236, 240, 252)); s_disc[1] = pack((C3)C(196, 204, 228)); s_disc[2] = pack((C3)C(158, 168, 200));
        s_halo = pack((C3)C(150, 170, 226));
    }
    s_lit_left = 1;
}

/* ------------------------------------------------------------------- paint -- */
static void disc_paint(uint16_t *fb, int y0, int y1) {
    const int R = s_night ? 6 : 8, H = s_night ? 17 : 19;
    for (int y = s_sy - H; y <= s_sy + H; y++) {
        if (y < y0 || y >= y1) continue;
        uint16_t *row = fb + y * W;
        for (int x = s_sx - H; x <= s_sx + H; x++) {
            if ((unsigned)x >= W) continue;
            int dx = x - s_sx, dy = y - s_sy, d2 = dx * dx + dy * dy;
            if (d2 <= R * R - 2) {
                if (!s_night) row[x] = d2 <= (R - 2) * (R - 2) ? s_disc[0] : s_disc[1];
                else {
                    int e = (dx - 2) * (dx - 2) + (dy - 2) * (dy - 2);     /* round shading, two darker seas */
                    uint16_t c = e > 38 ? s_disc[0] : s_disc[0];
                    if (dx + dy > 5) c = s_disc[1];
                    if ((dx + 2) * (dx + 2) + (dy + 1) * (dy + 1) <= 2 || (dx - 2) * (dx - 2) + (dy - 2) * (dy - 2) <= 1 || (dx == 1 && dy == -3)) c = s_disc[2];
                    row[x] = c;
                }
            } else {
                float q = 1.0f - (sqrtf((float)d2) - R) / (H - R);
                int k = (int)(q * q * (s_night ? 6.0f : 9.0f) + 0.5f);
                if (q > 0 && k) row[x] = mix16(row[x], s_halo, k);
            }
        }
    }
}

static void tree_paint(uint16_t *fb, const Tree *t, int y0, int y1) {
    int h = t->h;
    #define DOT(xx, yy, c) do { int X_ = (xx), Y_ = (yy); if ((unsigned)X_ < W && Y_ >= y0 && Y_ < y1 && Y_ + g_cam_y < s_ground[X_]) fb[Y_ * W + X_] = (c); } while (0)
    if (t->kind == 0) {                                        /* round crown on a short stem */
        int r = h / 2, cy = t->y - h + r;
        for (int y = cy + 1; y <= t->y; y++) DOT(t->x, y, s_treec[1]);
        for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++)
            if (dx * dx + dy * dy <= r * r + (r > 2)) DOT(t->x + dx, cy + dy, dx + dy < -r / 2 ? s_treec[0] : s_treec[1]);
    } else if (t->kind == 1) {                                 /* fir with snow on it */
        h += 3;
        for (int k = 0; k < h; k++) {
            int w = k < h - 1 ? (k * 5 / (h * 2)) + (k % 3 == 2) : 0;
            for (int dx = -w; dx <= w; dx++) DOT(t->x + dx, t->y - h + k, (dx <= 0 && (k % 3 == 0 || k == 1)) ? s_treec[2] : s_treec[1]);
        }
    } else if (t->kind == 2) {                                 /* cactus */
        for (int k = 0; k < h; k++) { DOT(t->x, t->y - k, s_treec[0]); DOT(t->x + 1, t->y - k, s_treec[1]); }
        for (int k = 0; k < 3; k++) { DOT(t->x - 2, t->y - h / 2 - k, s_treec[0]); DOT(t->x + 3, t->y - h / 2 + 1 - k, s_treec[1]); }
        DOT(t->x - 1, t->y - h / 2, s_treec[0]); DOT(t->x + 2, t->y - h / 2 + 1, s_treec[1]);
    } else {                                                   /* bent bare spike */
        h += 4;
        for (int k = 0; k < h; k++) {
            int bx = t->x + (k * k) / (h * 2) * ((t->x & 1) ? 1 : -1);
            DOT(bx, t->y - k, s_treec[1]); if (k < h / 2) DOT(bx + 1, t->y - k, s_treec[1]);
            if (k == h / 2 || k == h * 3 / 4) { DOT(bx + 2, t->y - k - 1, s_treec[1]); DOT(bx - 1, t->y - k, s_treec[1]); DOT(bx - 2, t->y - k - 1, s_treec[1]); }
        }
    }
}

/* squares hidden behind planks and built walls: no need to paint hills there.
 * One bit per row, one word per column of squares; made before the drawing starts. */
static uint32_t s_cov[MOTE_FB_W / TILE + 2];
static int s_cx, s_cy;
static void cover_find(void) {
    s_cx = g_cam_x & 7; s_cy = g_cam_y & 7;
    int c0 = g_cam_x >> 3, r0 = g_cam_y >> 3;
    for (int i = 0; i < MOTE_FB_W / TILE + 1; i++) {
        s_cov[i] = 0;
        for (int j = 0; j < MOTE_FB_H / TILE + 1; j++) {
            int w = BG_WALL(bg_at(c0 + i, r0 + j));
            if (w == W_WOOD || w == W_CLAYBRICK || w == W_STONEBRICK || fg_at(c0 + i, r0 + j) == T_WOOD) s_cov[i] |= 1u << j;
        }
    }
}
#define HIDDEN(cb, y) if ((cb) && ((cb) >> (((y) + s_cy) >> 3) & 1)) { (y) += 7 - (((y) + s_cy) & 7); continue; }

void sky_draw(uint16_t *fb, int y0, int y1) {
    for (int y = y0; y < y1; y++) {                            /* sky, or the dark of the cave */
        uint16_t *row = fb + y * W;
        int wy = y + g_cam_y, rr = wy / TILE;
        uint16_t cave = LIT(rr >= ROW_HELL - 4 ? rgb(52, 14, 10) : rr >= ROW_DIRT_END ? rgb(14, 14, 22) : rgb(24, 18, 18));
        uint16_t sky = s_vis ? s_sky[y] : cave;
        for (int x = 0; x < W; x++) row[x] = wy < s_ground[x] ? sky : cave;
    }
    if (!s_vis) return;
    float t = g_time;
    float sf = t > 0.58f && t < 0.98f ? (t < 0.64f ? (t - 0.58f) / 0.06f : t > 0.92f ? (0.98f - t) / 0.06f : 1.0f) : 0;
    if (sf > 0) {                                              /* fixed stars, a few of them bright */
        for (int y = y0; y < y1 && y < s_hb; y++) {
            uint16_t *row = fb + y * W;
            for (int x = 0; x < W; x++) {
                if (y + g_cam_y >= s_ground[x]) continue;
                uint32_t h = ph(((y + (g_cam_y >> 4) + 400) << 12) ^ (x + (g_cam_x >> 4)));
                if ((h & 0x3FF) < 5) {
                    int k = (h >> 12) & 7;
                    row[x] = mix16(row[x], GLOW(k == 0 ? rgb(255, 236, 200) : rgb(214, 226, 255)), (int)((k < 2 ? 15 : k < 5 ? 9 : 5) * sf));
                }
            }
        }
    }
    disc_paint(fb, y0, y1);
    for (int k = 0; k < 2; k++) {                              /* the two ranges */
        const Range *g = &s_rng[k];
        for (int x = 0; x < W; x++) {
            int bot = s_ground[x] - g_cam_y; if (bot > y1) bot = y1;
            if (bot > s_near[x] + 1) bot = s_near[x] + 1;
            int top = g->top[x], a = top < y0 ? y0 : top;
            int wx = x + (int)(g_cam_x * (k ? 0.13f : 0.08f));
            float caph = s_capk * (s_hb + 4 - g->peak[x]);
            int cap = g->peak[x] + (int)caph + (int)(ph(wx / 2 + 77 * k) & 3) + ((wx >> 2) & 1) - 2;
            int dx = x - g->sum[x];
            uint32_t cb = s_cov[(x + s_cx) >> 3];
            for (int y = a; y < bot; y++) {
                HIDDEN(cb, y)
                /* the line between the sunny and the shaded face runs down from the
                 * summit in a slow zigzag, leaning to the right */
                int d = y - g->peak[x];
                int zig = ((d + 40) & 15) < 8 ? ((d + 40) & 7) : 7 - ((d + 40) & 7);
                int edge = d / 5 + (zig >> 1) - 1;
                int lit = dx < edge;
                if (!lit && dx < edge + 4 + d / 3 && ((dx - edge) + (d >> 1)) % 11 < 2 && d > 6) lit = 1;    /* a spur catching the light */
                uint16_t c = lit ? s_rl[k] : s_rd[k];
                if (s_capk > 0.03f && y < cap) c = lit ? s_snow[k] : s_snowd[k];
                if (s_w[2] > 0.5f && ((y - g->top[x]) == 3 || (y - g->top[x]) == 8)) c = s_rd[k];              /* layers of rock */
                int m = y - (s_hb - 12);
                if (m > 0) c = mix16(c, s_mist, m > 14 ? 9 : m * 9 / 14);
                fb[y * W + x] = c;
            }
        }
        if (k == 0) {                                          /* clouds pass between the ranges */
            for (int q = 0; q < NCL; q++) {
                const Cloud *cl = &s_cl[q];
                for (int i = 0; i < cl->w; i++) {
                    int x = cl->x + i; if ((unsigned)x >= W || !cl->up[i]) continue;
                    int up = cl->up[i], dn = up > 3 ? 2 : 1;
                    for (int y = cl->y - up; y <= cl->y + dn; y++) {
                        if (y < y0 || y >= y1 || y + g_cam_y >= s_ground[x]) continue;
                        int e = y - (cl->y - up);
                        int nl = i > 1 ? cl->up[i - 2] : 0;                    /* sunny on the upper left */
                        uint16_t c = y > cl->y - 1 - up / 5 ? s_cc[2] : (e < 2 + up / 3 && up >= nl) || e < 1 + up / 5 ? s_cc[0] : s_cc[1];
                        fb[y * W + x] = mix16(fb[y * W + x], c, e == 0 || y == cl->y + dn ? 8 : 14);
                    }
                }
            }
        }
    }
    for (int x = 0; x < W; x++) {                              /* the wooded ridge, then the near hills */
        int bot = s_ground[x] - g_cam_y; if (bot > y1) bot = y1;
        int a = s_mid[x] < y0 ? y0 : s_mid[x];
        uint32_t cb = s_cov[(x + s_cx) >> 3];
        for (int y = a; y < bot && y < s_near[x] + 1; y++) {
            HIDDEN(cb, y)
            int d = y - s_mid[x];
            uint16_t c = d < 2 ? s_midc[0] : s_midc[1];
            int m = y - s_mid[x] - 5; if (m > 0) c = mix16(c, s_mist, m > 8 ? 4 : m >> 1);
            fb[y * W + x] = c;
        }
        a = s_near[x] < y0 ? y0 : s_near[x];
        for (int y = a; y < bot; y++) {
            HIDDEN(cb, y)
            int d = y - s_near[x] + ((ph(((x + (int)(g_cam_x * 0.32f)) >> 2) + 5) & 1));
            fb[y * W + x] = d < 2 ? s_nearc[0] : d < 9 ? s_nearc[1] : d < 20 ? s_nearc[2] : s_nearc[3];
        }
    }
    for (int i = 0; i < s_ntree; i++) tree_paint(fb, &s_tree[i], y0, y1);
}
