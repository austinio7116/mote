/* MotoKart 2: the ground, dot by dot. The land and the road are not sent to the engine as flat triangles (as in MotoKart); they are painted here, before the
 * engine draws, into the picture and its depth buffer, so that the karts, trees and signs stand on them properly. That gives the road a surface (kerb blocks,
 * edge lines, tyre marks), the land a pattern and smooth light over the hills, and haze in the distance. Nothing is stored: every surface is made in
 * ground_make() when a circuit is chosen.
 *   ground_begin(): the corners in view, worked out once a frame (from update).   ground_paint(): a strip of the screen (from both cores). */
#ifdef MOTE_HOST
#define HOT __attribute__((noinline))
#else
#define HOT __attribute__((noinline, section(".ramtext.ground")))    /* runs from memory, not flash */
#endif
#define NEARZ 0.5f
#define DEPTHK (65535.0f * NEARZ)
#define SPLAY(c) (((uint32_t)(c) | (uint32_t)(c) << 16) & 0x07E0F81Fu)

typedef struct { uint8_t wl, hl, nlev, us[7], vs[7]; const uint8_t *lv[7], *pick; const uint32_t *pal; } Tex;   /* pick: which size to use at each distance */
enum { TX_LAND, TX_LAND2, TX_ROAD, TX_ROAD2, TX_ROAD3, TX_WALL, TX_LIQ, TX_RAIL, TX_PAD, TX_START, TX_N, TX_PAINT = TX_N, TX_MARK, TX_WASH, TX_JAM, TX_INK, TX_STAIN };   /* the last lie on what is already there: white paint, tyre marks, a wave, jam, ink, and what tyres carry out of those */
#include "spots.h"
static Tex s_tex[TX_N];
#define TEXMEM 59400                                              /* every size of every surface, one byte to a dot; each surface has its own 256 colours */
static uint8_t *s_texmem; static uint32_t (*s_texpal)[256]; static int s_texused;

typedef struct { float iz; int16_t u, v, sx, sy; uint16_t l; uint8_t fx, fy; } GV;       /* a corner on the screen: u, v in quarter dots of the surface, sx, sy in eighths of a pixel (their fine part, 2048ths, in fx, fy: without it the pattern of the road shivers as the camera creeps), l the light (0..32) in 2048ths */
typedef struct { uint32_t a : 12, b : 12, y0 : 7; uint32_t c : 12, tex : 4, lift : 4, y1 : 7; } GT;      /* y1: the last row, not the one after it */
#define GVMAX 3300
#define GTMAX 2820
static GV s_gv[GVMAX]; static GT *s_gt; static int s_ngv, s_ngt;
static uint8_t s_landl[TG * TG];                                  /* light on the land, at each corner of the grid */
static uint32_t s_haze[256]; static uint8_t s_hazek[256];         /* by distance in metres */
static uint8_t s_pickland[256], s_pickroad[256], s_pickwall[256];
static Mat3 s_cb; static Vec3 s_cp; static float s_cf;            /* camera */
static uint16_t s_hzcol;

/* ---- tileable noise ---- */
static uint32_t hash2(int x, int y, int s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 2246822519u; h = (h ^ h >> 13) * 1274126177u; return h ^ h >> 16; }
static float noise2(float x, float y, int px, int py, int s) {    /* 0..1; repeats every px, py */
    int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
#define H_(a, b) ((hash2((((a) % px) + px) % px, (((b) % py) + py) % py, s) & 1023) * (1 / 1023.0f))
    float a = H_(ix, iy), b = H_(ix + 1, iy), c = H_(ix, iy + 1), d = H_(ix + 1, iy + 1);
#undef H_
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
typedef struct { float r, g, b; } Col;
static Col col3(float r, float g, float b) { Col c = { r, g, b }; return c; }
static Col col_of(uint16_t c) { return col3((c >> 11) * 8.226f, (c >> 5 & 63) * 4.048f, (c & 31) * 8.226f); }
static Col col_mix(Col a, Col b, float t) { t = mote_clampf(t, 0, 1); return col3(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t); }
static Col col_mul(Col a, float k) { return col3(a.r * k, a.g * k, a.b * k); }
static uint16_t col_pack(Col c) { return MOTE_RGB565((int)mote_clampf(c.r + 2, 0, 255), (int)mote_clampf(c.g + 1, 0, 255), (int)mote_clampf(c.b + 2, 0, 255)); }

/* ---- the surfaces ---- */
/* While a circuit is loaded nothing is on the screen, so the lists of corners and pieces serve as a work table: a surface is drawn there in full colour with all
 * its smaller sizes, its best 256 colours are chosen, and only then is it stored. */
#define WORK ((uint16_t *)s_gv)
typedef struct { uint16_t c, n; } Hue;
#define HUES ((Hue *)s_gt)
#define NHUE 4096
static int s_workused;
static uint16_t *tex_level(Tex *t, uint32_t *at, int us, int vs) {
    int k = t->nlev++; t->us[k] = (uint8_t)us; t->vs[k] = (uint8_t)vs; if (k && us == t->us[k - 1] && vs == t->vs[k - 1]) { at[k] = at[k - 1]; return 0; }
    at[k] = (uint32_t)s_workused; s_workused += (1 << (t->wl - us)) * (1 << (t->hl - vs)); return WORK + at[k];
}
static void tex_shrink(Tex *t, uint32_t *at, int us, int vs) {    /* a smaller size, each dot the true average of what it covers */
    const uint16_t *s = WORK; if (us > t->wl) us = t->wl; if (vs > t->hl) vs = t->hl; if (!us && !vs) { int k = t->nlev++; t->us[k] = t->vs[k] = 0; at[k] = 0; return; } uint16_t *d = tex_level(t, at, us, vs); if (!d) return; int w = 1 << (t->wl - us), h = 1 << (t->hl - vs), n = 1 << (us + vs);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int r = 0, g = 0, b = 0;
        for (int j = 0; j < 1 << vs; j++) for (int i = 0; i < 1 << us; i++) { int c = s[((y << vs) + j) << t->wl | ((x << us) + i)]; r += c >> 11; g += c >> 5 & 63; b += c & 31; }
        d[y * w + x] = (uint16_t)((r + n / 2) / n << 11 | (g + n / 2) / n << 5 | (b + n / 2) / n);
    }
}
static int hue_axis(uint16_t c, int a) { return a == 0 ? (c >> 11) * 2 : a == 1 ? c >> 5 & 63 : (c & 31) * 2; }
static int hue_find(uint16_t c) { uint32_t h = (c * 40503u >> 4) & (NHUE - 1); while (HUES[h].n && HUES[h].c != c) h = (h + 1) & (NHUE - 1); return (int)h; }
static SMALL void tex_store(Tex *t, const uint32_t *at, uint32_t *pal) {
    typedef struct { uint16_t a, n; uint8_t axis; float score; } Box; static Box *bx; bx = (Box *)(WORK + s_workused + (s_workused & 1)); int nb = 1, n = 0;
    memset(HUES, 0, NHUE * sizeof(Hue)); for (int i = 0; i < s_workused; i++) { Hue *h = &HUES[hue_find(WORK[i])]; if (!h->n) { if (n >= NHUE - 400) h = &HUES[0]; else { h->c = WORK[i]; n++; } } if (h->n < 65000) h->n++; }
    n = 0; for (int i = 0; i < NHUE; i++) if (HUES[i].n) HUES[n++] = HUES[i];                                      /* a list now, cut into boxes of like colours */
#define BOX_SIZE(B) { int lo[3] = { 99, 99, 99 }, hi[3] = { 0, 0, 0 }; float cnt = 0; for (int i_ = (B)->a; i_ < (B)->a + (B)->n; i_++) { cnt += HUES[i_].n; for (int q_ = 0; q_ < 3; q_++) { int v_ = hue_axis(HUES[i_].c, q_); if (v_ < lo[q_]) lo[q_] = v_; if (v_ > hi[q_]) hi[q_] = v_; } } int d_[3] = { hi[0] - lo[0], (hi[1] - lo[1]) * 5 / 4, hi[2] - lo[2] }; (B)->axis = (uint8_t)(d_[1] >= d_[0] && d_[1] >= d_[2] ? 1 : d_[0] >= d_[2] ? 0 : 2); int m_ = d_[(B)->axis]; (B)->score = (B)->n < 2 ? 0 : (float)(m_ * m_) * sqrtf(sqrtf(cnt)); }
    bx[0].a = 0; bx[0].n = (uint16_t)n; BOX_SIZE(&bx[0])
    while (nb < 256) {
        int w = 0; for (int i = 1; i < nb; i++) if (bx[i].score > bx[w].score) w = i; if (bx[w].score <= 0) break;
        Box *b = &bx[w]; Hue *p = &HUES[b->a]; for (int gap = b->n / 2; gap; gap /= 2) for (int i = gap; i < b->n; i++) { Hue v = p[i]; int k = hue_axis(v.c, b->axis), j = i; for (; j >= gap && hue_axis(p[j - gap].c, b->axis) > k; j -= gap) p[j] = p[j - gap]; p[j] = v; }
        int mid = (hue_axis(p[0].c, b->axis) + hue_axis(p[b->n - 1].c, b->axis)) / 2, c = 1; while (c < b->n - 1 && hue_axis(p[c].c, b->axis) <= mid) c++;
        Box *q = &bx[nb++]; q->a = (uint16_t)(b->a + c); q->n = (uint16_t)(b->n - c); b->n = (uint16_t)c; BOX_SIZE(b) BOX_SIZE(q)
    }
#undef BOX_SIZE
    for (int i = 0; i < nb; i++) { uint32_t r = 0, g = 0, b = 0, k = 0; for (int j = bx[i].a; j < bx[i].a + bx[i].n; j++) { const Hue *h = &HUES[j]; k += h->n; r += (h->c >> 11) * h->n; g += (h->c >> 5 & 63) * h->n; b += (h->c & 31) * h->n; } uint16_t c = (uint16_t)((r + k / 2) / k << 11 | (g + k / 2) / k << 5 | (b + k / 2) / k); pal[i] = SPLAY(c); }
    memset(HUES, 0, NHUE * sizeof(Hue)); t->pal = pal;                                                         /* the table again, now: which of the 256 is nearest to a colour */
    if (s_texused + s_workused > TEXMEM) { mote->log("motokart2: surfaces do not fit"); s_texused = 0; } uint8_t *o = s_texmem + s_texused; s_texused += s_workused;
    for (int i = 0; i < s_workused; i++) {
        uint16_t c = WORK[i]; Hue *h = &HUES[hue_find(c)];
        if (!h->n) { int best = 1 << 30, bi = 0; for (int q = 0; q < nb; q++) { uint32_t p = pal[q]; int r = (int)(p >> 11 & 31) - (c >> 11), g = (int)(p >> 21 & 63) - (c >> 5 & 63), b = (int)(p & 31) - (c & 31), d = r * r * 4 + g * g * 2 + b * b * 3; if (d < best) { best = d; bi = q; } } h->c = c; h->n = (uint16_t)(bi + 1); }
        o[i] = (uint8_t)(h->n - 1);
    }
    for (int k = 0; k < t->nlev; k++) t->lv[k] = o + at[k];
}
static Col rgb3(const uint8_t *c) { return col3(c[0], c[1], c[2]); }
#define RGB3(c) MOTE_RGB565((c)[0], (c)[1], (c)[2])
static float sstep(float a, float b, float x) { float t = mote_clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static SMALL Col land_dot(int x, int y) {                               /* 128 x 64 dots, 12.8 x 6.4 metres */
    Col a = rgb3(g_map->landa), b = rgb3(g_map->landb); float u = x / 128.0f, v = y / 64.0f; float broad = noise2(u * 6, v * 3, 6, 3, 1), mid = noise2(u * 16, v * 8, 16, 8, 2); uint32_t h = hash2(x, y, 7), f = hash2(x >> 4, y >> 4, 11); int fx = f & 15, fy = f >> 4 & 15, sx = x & 15, sy = y & 15; Col c = col_mix(b, a, broad * 1.3f - 0.15f);
    switch (g_map->land) {
    case LD_GRASS: case LD_SWAMP: { c = col_mul(c, 1.03f + 0.11f * mid); c.r *= 1.06f; uint32_t t = hash2(x >> 1, y >> 2, 9); if ((t & 15) < 2) c = col_mul(c, (y & 3) < 2 ? 1.10f : 0.90f);
        if (g_map->land == LD_SWAMP) { float wet = sstep(.62f, .74f, noise2(u * 8, v * 4, 8, 4, 6)); return col_mix(c, col_mix(rgb3(g_map->liqa), rgb3(g_map->liqb), mid), wet * .8f); }
        if ((f >> 9 & 7) < 2 && sx == fx && sy == fy) c = f & 4096 ? col3(250, 250, 240) : col3(250, 222, 90); return c; }
    case LD_SAND: case LD_BEACH: case LD_SEABED: { float w = noise2(u * 6, v * 4, 6, 4, 3) * 7, rip = sinf(v * 6 * TPI + w + sinf(u * TPI * 2) * 1.2f); c = col_mul(col_mix(b, a, broad), 1.04f + (g_map->land == LD_BEACH ? 0.022f : 0.045f) * rip * (0.4f + broad) + 0.05f * (mid - 0.5f));
        if ((f >> 9 & 7) < 2) { int dx = sx - fx, dy = sy - fy; if (g_map->land == LD_BEACH) { if (dy == 0 && (dx == 0 || dx == 1)) c = f & 4096 ? col3(255, 250, 240) : col3(246, 172, 150); } else if (dx >= 0 && dx < 3 && dy >= 0 && dy < 2) c = col_mul(c, dy ? 0.72f : 1.12f); } return c; }
    case LD_SNOW: { c = col_mix(col3(222, 232, 250), col3(244, 249, 255), broad * 1.2f); float d = sinf((u * 3 + v * 2) * TPI + noise2(u * 4, v * 2, 4, 2, 5) * 6); c = col_mul(c, 0.975f + 0.025f * d + 0.02f * (mid - 0.5f)); c.b += 4; if ((h & 1023) < 2) c = col3(255, 255, 255); return c; }
    case LD_CINDER: { float bed = noise2(u * 10, v * 5, 10, 5, 4); c = col_mul(c, 0.92f + 0.16f * mid); if (bed > .60f) c = col_mul(c, 1.13f); else if (bed < .34f) c = col_mul(c, .86f); int dx = sx - fx, dy = sy - fy; if ((f >> 9 & 3) == 0 && dx >= 0 && dx < 3 && dy >= 0 && dy < 3) c = col_mul(c, dy == 0 ? 1.45f : dy == 2 ? .62f : 1.05f); return c; }
    case LD_CONCRETE: { int px = x & 31, py = y & 31; c = col_mul(col_mix(b, a, (hash2(x >> 5, y >> 5, 3) & 7) / 7.0f), 1.0f + .05f * (mid - .5f)); if (px == 0 || py == 0) c = col_mul(c, .82f); else if (px == 1 || py == 1) c = col_mul(c, 1.07f); return c; }
    case LD_ROCK: { float cr = fabsf(noise2(u * 8, v * 4, 8, 4, 12) - .5f); c = col_mul(c, .97f + .10f * mid); if (cr < .025f) c = col_mul(c, .80f); int dx = sx - fx, dy = sy - fy; if ((f >> 9 & 3) == 0 && dx >= 0 && dx < 4 && dy >= 0 && dy < 3) c = col_mul(c, dy == 0 ? 1.16f : dy == 2 ? .74f : 1.04f); return c; }
    case LD_MOON: { float best = 9; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int cx = ((x >> 5) + i) & 3, cy = ((y >> 5) + j) & 1; uint32_t q = hash2(cx, cy, 15); float r = 3 + (q >> 10 & 7), X = (((x >> 5) + i) * 32) + 6 + (q & 15) - x, Y = (((y >> 5) + j) * 32) + 6 + (q >> 5 & 15) - y, d = sqrtf(X * X + Y * Y) / r; if (d < best) { best = d; if (d < 1.15f) c = col_mul(c, d > .85f ? (Y > 0 ? 1.14f : .90f) : Y > 0 ? .80f : .95f); } } return col_mul(c, .98f + .05f * mid); }
    case LD_CITY: {                                               /* the street far below: a lane with its dashes, pavements, pools of lamplight */
        if (x < 60) { c = col_mul(b, .86f); if ((x == 29 || x == 30) && (y & 31) < 16) c = col3(196, 176, 150); if (x == 0 || x == 59) c = col3(150, 130, 140); } else { c = col_mul(a, 1.12f + .05f * (mid - .5f)); if (((x - 60) & 15) == 0 || (y & 15) == 0) c = col_mul(c, .86f); }
        const float dx = (x - 66) * .1f, dy = ((y & 31) - 16) * .1f, l = 1 - sqrtf(dx * dx + dy * dy) / 1.9f; return l > 0 ? col_mix(c, col3(255, 200, 120), l * .75f) : c; }
    case LD_CLOTH: { c = col_mul(col_mix(b, a, .5f + .5f * sinf(u * TPI * 4) * sinf(v * TPI * 2)), ((x ^ y) & 1) ? 1.03f : .97f); return c; }
    default: return col_mul(c, .97f + .06f * mid); }
}
#define ARENA (g_map->props >= PR_SQUARE)      /* a battle is on: a ring 24 metres wide */
static int land_kind(float x, float z) { if (!g_map->land2) return TX_LAND; if (g_map->props == PR_FARM) { const float a = x * .94f + z * .34f, b = z * .94f - x * .34f; const int i = (int)floorf(a / 34 + 100), j = (int)floorf(b / 26 + 100 + (i & 1) * .5f); return (i * 5 + j * 3) % 4 < 2 ? TX_LAND2 : TX_LAND; }      /* fields side by side */
    const float dx = x - g_map->at2[0], dz = z - g_map->at2[1], w = 5 * sinf(x * .11f) + 5 * sinf(z * .13f); return dx * dx + dz * dz < (g_map->at2[2] + w) * (g_map->at2[2] + w) ? TX_LAND2 : TX_LAND; }
static SMALL Col land2_dot(int x, int y) {                              /* 64 x 64 dots, 6.4 metres */
    Col a = rgb3(g_map->landc), b = rgb3(g_map->landd); float u = x / 64.0f, v = y / 64.0f, n = noise2(u * 3, v * 3, 3, 3, 101), m = noise2(u * 9, v * 9, 9, 9, 102); uint32_t f = hash2(x >> 3, y >> 3, 103); const int sx = (x & 7) - (int)(f & 3), sy = (y & 7) - (int)(f >> 2 & 3); Col c = col_mix(b, a, n * 1.4f - .2f);
    switch (g_map->land2) {
    case 1: c = col_mul(c, 1 + .06f * (m - .5f)); if ((f >> 5 & 3) < 2) { if (sx == 1 && sy >= 0 && sy < 4) c = col_mul(a, .80f); else if ((sx == 0 && sy >= 1 && sy < 4) || (sx == 3 && sy >= 1 && sy < 4)) c = col_mul(a, 1.10f); else if (sx == 2 && sy >= 0 && sy < 4) c = col_mul(a, .92f); } return c;      /* tufts */
    case 2: { const float w = v * 5 + 1.2f * noise2(u * 4, v * 2, 4, 2, 104), s = w - floorf(w); c = col_mul(col_mix(a, b, s), 1 + .04f * (m - .5f)); if (s < .10f) c = col_mix(a, col3(255, 252, 236), .7f); else if (s > .92f) c = col_mul(b, .84f); return c; }      /* shelf over shelf, each with a pale lip */
    case 8: { const float cr = fabsf(noise2(u * 4, v * 4, 4, 4, 108) - .5f), sn = noise2(u * 3, v * 3, 3, 3, 109); if (cr < .018f) c = col_mix(c, col3(236, 248, 255), .75f); else if (cr < .032f) c = col_mul(c, .92f); if (sn > .66f) c = col_mix(c, col3(244, 249, 255), sstep(.66f, .74f, sn)); return c; }      /* lake ice: pale cracks, blown snow */
    case 9: { const int X = x & 7; c = X < 3 ? col_mul(b, .92f + .12f * m) : col_mul(a, (X == 3 || X == 7 ? .82f : 1.04f) + .10f * (m - .5f)); if (X == 5 && ((y + (int)(hash2(x >> 3, 0, 111) & 7)) & 7) < 2) c = col_mul(a, 1.22f); return c; }      /* rows of young corn, bare earth between */
    case 4: c = col_mul(c, .97f + .07f * m); if ((f >> 5 & 7) == 0 && sx >= 0 && sx < 3 && sy >= 0 && sy < 2) c = col_mul(c, sy ? .74f : 1.2f); return c;
    case 6: { const int p = x >> 4; const float g = noise2(u * 16 + p * 3, v * 3, 16, 3, 107); c = col_mul(col_mix(b, a, (hash2(p, 0, 106) & 7) / 7.0f), .94f + .12f * g); if ((x & 15) == 15) c = col_mul(c, .76f); else if ((x & 15) == 0) c = col_mul(c, 1.07f); return c; }      /* a polished table, its boards along the way */
    case 7: { c = col_mul(c, .97f + .06f * m); if (y == 0 || y == 32) c = col_mul(c, .78f); else if (y == 1 || y == 33) c = col_mul(c, 1.08f); if (x < 2 || x > 61 || y > 61) c = col_mul(a, 1.22f); { const int X = x - 20, Y = y - 14; if (X >= 0 && X < 14 && Y >= 0 && Y < 9) c = X == 0 || Y == 0 || X == 13 || Y == 8 ? col_mul(a, .7f) : (X & 3) ? col3(255, 214, 128) : col_mul(a, .8f); } return c; }      /* a flat roof with a skylight that is lit */
    case 10: { const int R_ = y >> 3, X = (x + (R_ & 1) * 8) & 63, p = X >> 4, jx = X & 15, jy = y & 7; const float t = (hash2(p, R_, 121) & 7) / 7.0f; c = col_mul(col_mix(b, a, .25f + .65f * t), .985f + .03f * m); if (jy == 7 || jx == 15) c = col_mul(b, .80f); else if (jy == 0 || jx == 0) c = col_mul(c, 1.06f); return c; }      /* large flagstones */
    case 11: { const float q = noise2(u * 5, v * 5, 5, 5, 122); c = col_mul(col_mix(b, a, sstep(.3f, .7f, q)), .98f + .05f * m); if ((f >> 5 & 7) == 0) { const float d = (sx - 2) * (sx - 2) + (sy - 2) * (sy - 2); if (d < 5) c = col_mul(c, sy < 2 ? .84f : d > 2 ? 1.10f : .95f); } return c; }      /* moon dust with small pits */
    case 5: { const int p = y >> 3; c = col_mul(col_mix(b, a, (hash2(p, 0, 105) & 7) / 7.0f), 1 + .05f * (m - .5f)); if ((y & 7) == 7) c = col_mul(c, .72f); else if ((y & 7) == 0) c = col_mul(c, 1.07f); return c; }
    default: c = col_mul(c, 1.0f + .10f * (m - .5f)); if ((f >> 5 & 7) < 2 && (sx == 0 || sx == 1) && sy == 0) c = f & 512 ? col3(250, 236, 120) : col3(250, 250, 246); return c; }
}
static int edge_plain(int m) { return m == RD_BOARDS || m == RD_WETSAND || m == RD_WATER || m == RD_MUD || m == RD_RULER || m == RD_PAGE; }      /* no painted blocks beside these */
static SMALL Col road_dot(int m, int x, int y, int hl) {                /* 128 across: 0-15 kerb, 16-111 road, 112-127 kerb; 8 dots to the metre along; it repeats every 1 << hl */
    const int H = 1 << hl, Q = H / 8; float v = (float)y / H, u = x / 128.0f; int e = x < 64 ? x : 127 - x; float br = noise2(u * 8, v * (H / 16), 8, H / 16, 21), gr = noise2(u * 48, v * (H * 3 / 8), 48, H * 3 / 8, 22); uint32_t h = hash2(x, y, 23); Col R = rgb3(g_map->roadc), c, LA = rgb3(g_map->landa);
    if (e < 16 && !edge_plain(m)) {
        int odd = y >> 4 & 1, j = y & 15; Col k = rgb3(odd ? g_map->kerba : g_map->kerbb); float s = e < 2 ? 0.80f : e < 4 ? 1.06f : e > 13 ? 0.80f : 1.0f - (e - 4) * 0.012f; if (j == 0) s *= 0.84f;
        if (g_map->props == PR_EMBER) { k = odd ? rgb3(g_map->kerba) : rgb3(g_map->kerbb); if (odd && e > 3 && e < 13) k = col_mix(k, col3(255, 214, 110), 1 - fabsf(e - 8) / 5.0f); } return col_mul(k, s);
    }
    float mm = (e - 16) / 48.0f, rut = mote_clampf(1 - fabsf(mm - 0.50f) / 0.17f, 0, 1); rut = rut * rut * (3 - 2 * rut); const int dash = hl == 6 ? (y & 31) < 14 : (y & 31) < 14;
    switch (m) {
    case RD_TARMAC: c = col_mul(R, 1.08f + 0.07f * (br - 0.5f) + 0.05f * (gr - 0.5f) - .13f * rut); if ((h & 127) == 0) c = col_mul(c, 1.14f); if (e >= 19 && e < 22) c = col_mix(c, col3(236, 238, 240), 0.88f); if (e >= 62 && dash) c = col_mix(c, col3(244, 236, 200), 0.72f); return c;
    case RD_STREET: c = col_mul(R, 1.05f + 0.06f * (br - .5f) + .04f * (gr - .5f)); if (e >= 40 && e < 42 && dash) c = col3(250, 206, 90); if (e >= 19 && e < 21) c = col3(226, 226, 236); return c;
    case RD_DUST: { c = col_mul(R, 1.18f + .06f * (br - .5f) - .16f * rut); if (rut > 0.3f && ((y + (x >> 1)) & 3) == 0) c = col_mul(c, 0.94f); float s = 1 - mm * 3.4f + (noise2(u * 16, v * Q, 16, Q, 24) - 0.5f) * 1.5f; return col_mix(c, col_mul(LA, 0.94f), s * 1.2f); }
    case RD_SNOW: { c = col_mix(col_mul(R, 1.04f), col3(196, 210, 230), 0.10f + 0.10f * br); c = col_mul(c, 1 - 0.20f * rut); float s = 1 - mm * 3.8f + (noise2(u * 16, v * Q, 16, Q, 24) - 0.5f) * 1.4f; c = col_mix(c, col_mul(LA, 0.97f), s * 1.6f); if (e >= 62 && dash) c = col_mix(c, col3(250, 210, 110), 0.65f); return c; }
    case RD_ICE: { float cr = fabsf(noise2(u * 7, v * Q, 7, Q, 25) - .5f); c = col_mix(col3(150, 198, 232), col3(198, 230, 250), br); if (cr < .03f) c = col3(232, 246, 255); if ((x + y * 2 & 63) < 6) c = col_mul(c, 1.06f); return c; }
    case RD_BOARDS: {                                             /* planks across the way, four to the metre and a half; a beam along each side */
        Col W = g_map->props == PR_PIER ? col3(178, 134, 92) : col3(150, 112, 78); if (e < 7) { c = col_mul(W, e == 0 ? .62f : e < 3 ? 1.18f : e == 6 ? .55f : .92f); if ((y & 31) == 9 && e == 3) c = col3(80, 70, 70); return c; }
        int p = y >> 2, j = y & 3; uint32_t q = hash2(p & (H / 4 - 1), 0, 61); c = col_mul(W, .955f + (q & 15) * .007f); float g = noise2(u * 14 + (q >> 5 & 31), p * 1.0f, 64, 64, 62); c = col_mul(c, .95f + .10f * g); if (q >> 12 & 1) c.b *= 1.06f; if (j == 3) c = col_mul(c, .78f); else if (j == 0) c = col_mul(c, 1.04f);
        int jo = 20 + (int)(q >> 16 & 63); if (x == jo && j != 3) c = col_mul(c, .66f); if ((e == 12 || e == 13) && j == 1) c = col_mul(c, .70f); c = col_mul(c, 1 - .10f * rut); return c; }
    case RD_CINDER: { c = col_mul(R, 1.0f + .10f * (br - .5f) + .08f * (gr - .5f) - .15f * rut); if ((h & 63) == 0) c = col_mul(c, 1.28f); if (e >= 18 && e < 21 && (y & 15) < 11) c = col_mix(c, rgb3(g_map->kerba), .85f); if (e >= 62 && dash) c = col_mix(c, col3(255, 206, 110), .8f); return c; }
    case RD_SLAB: { int px = (x + ((y >> 4 & 1) ? 12 : 0)) % 24, py = y & 15; uint32_t q = hash2((x + ((y >> 4 & 1) ? 12 : 0)) / 24, y >> 4 & (H / 16 - 1), 63); c = col_mul(R, .96f + (q & 15) * .012f + .05f * (gr - .5f)); if (px == 0 || py == 0) c = col_mul(c, .66f); else if (px == 1 || py == 1) c = col_mul(c, 1.14f); return c; }
    case RD_COBBLE: { int row = y >> 2, ox = (row & 1) ? 3 : 0, px = (x + ox) % 6, py = y & 3; uint32_t q = hash2((x + ox) / 6, row & (H / 4 - 1), 64); c = col_mul(R, .92f + (q & 15) * .013f); if (q >> 6 & 1) c.r *= 1.04f; else c.b *= 1.05f; if (px == 0 || py == 3) c = col_mul(c, .76f); else if (py == 0 && px < 5) c = col_mul(c, 1.10f); c = col_mul(c, 1 - .07f * rut);
        if (e >= 18 && e < 22) c = col_mix(c, col3(240, 240, 236), .72f); return c; }
    case RD_MUD: { float s = 1 - e / 22.0f + (noise2(u * 16, v * Q, 16, Q, 24) - .5f) * 1.3f; c = col_mul(R, 1.02f + .12f * (br - .5f) + .05f * (gr - .5f)); float d = fabsf(e - 30); c = col_mul(c, d < 6 ? .76f + d * .02f : d < 9 ? 1.12f : 1); if (d < 5 && (y & 3) == 0) c = col_mul(c, .88f); if (br > .74f) c = col_mix(c, rgb3(g_map->hz), .25f); return col_mix(c, col_mul(LA, .95f), s * 1.5f); }
    case RD_PLATE: { int px = x & 31, py = y & 15; c = col_mul(R, 1.0f + .06f * (br - .5f)); if (((x + y) & 7) == 0 && ((x >> 2 ^ y >> 2) & 1)) c = col_mul(c, 1.09f); if (px == 0 || py == 0) c = col_mul(c, .74f); else if (px == 1 || py == 1) c = col_mul(c, 1.12f); if ((px == 4 || px == 28) && (py == 3 || py == 12)) c = col_mul(c, .8f); return c; }
    case RD_WETSAND: {                                            /* firm wet sand: a shade darker than the beach, a quiet ripple, two worn tracks, a few shells, and a pale dry lip */
        const Col wet = col_mix(rgb3(g_map->landb), col3(150, 118, 92), .46f); const float wob = noise2(u * 7, v * Q / 2, 7, Q / 2, 28) * 6; const int rib = ((int)(y + wob + x * .10f) & 15); c = col_mul(wet, 1.0f + .035f * (br - .5f) + .03f * (gr - .5f)); if (rib < 2) c = col_mul(c, 1.055f); else if (rib == 2) c = col_mul(c, .95f);
        if (rut > .35f) { c = col_mul(wet, .87f); if (((y + (x >> 1)) & 3) == 0) c = col_mul(c, .93f); } if ((h & 511) == 0 && e > 24) c = h & 1024 ? col3(255, 246, 232) : col3(244, 176, 156);
        const float s = 1 - e / 15.0f + (noise2(u * 18, v * Q, 18, Q, 24) - .5f) * .9f; return s > .45f ? LA : s > .30f ? col_mul(LA, .90f) : c; }
    case RD_WATER: { c = col_mix(rgb3(g_map->liqa), rgb3(g_map->liqb), sstep(.35f, .8f, noise2(u * 14, v * Q / 2, 14, Q / 2 ? Q / 2 : 1, 27))); if (gr > .84f) c = col3(236, 248, 252); return c; }
    case RD_TURF: { c = col_mul(LA, .88f + .08f * mm + .10f * (gr - .5f)); return e >= 62 && dash ? col_mix(c, col3(250, 250, 240), .5f) : c; }
    case RD_MOON: { c = col_mul(R, .96f + .10f * (br - .5f) - .14f * rut); if (rut > .4f && (y & 3) == 0) c = col_mul(c, .88f); if (e >= 19 && e < 21 && (y & 7) < 4) c = rgb3(g_map->kerba); return c; }
    case RD_CARPET: { c = col_mul(R, ((x + y) & 1) ? 1.05f : .96f); int d = abs((x & 31) - 16) + abs((y & 31) - 16); if (d == 10 || d == 11) c = rgb3(g_map->kerba); else if (d < 4) c = col_mul(c, 1.3f); if (e >= 18 && e < 22) c = rgb3(g_map->kerba); return c; }
    case RD_RULER: {                                              /* yellow wood, a mark every metre and a long one every four, a groove down the middle */
        const Col W = col3(240, 196, 98); c = col_mul(W, .97f + .06f * noise2(u * 20, v * 2, 20, 2, 111)); if (e < 3) return col_mul(W, e == 0 ? .62f : 1.10f); if (e == 3) return col_mul(W, .84f);
        const int j = y & 31; if ((j == 0 || j == 1) && e < 40) return col3(92, 60, 48); if ((y & 7) == 0 && e < 20) return col3(120, 80, 56); if (e == 60) c = col_mul(c, .84f); else if (e == 61) c = col_mul(c, 1.07f); return c; }
    case RD_PAGE: {                                               /* a printed page: lines of words across the way, a red rule down each side */
        const Col P = col3(248, 238, 208); c = col_mul(P, 1 + .02f * (gr - .5f)); if (e < 3) return col_mul(P, e == 0 ? .70f : .90f); if (e == 13 || e == 14) return col3(226, 128, 116); if (e < 19) return c; const int r = y >> 3, j = y & 7; if (j < 2 || j > 4) return c;
        int q = 19, n = 0, w = 0; while (q <= x && n < 24) { w = 5 + (int)(hash2(n, r & (H / 8 - 1), 112) % 11); q += w; n++; } return x >= q - 2 ? c : col_mix(c, col3(74, 72, 112), j == 3 ? .40f : .28f); }
    default: return R; }
}
static SMALL Col wall_dot(int x, int y) {                               /* 64 x 64 dots, 8 x 8 metres; y runs down */
    Col W = rgb3(g_map->wallc), c = W; float u = x / 64.0f, v = y / 64.0f, a = noise2(u * 6, v * 6, 6, 6, 41), b = noise2(u * 20, v * 20, 20, 20, 42);
    switch (g_map->wall) {
    case WL_HOUSES: {                                             /* two house fronts: shop below, windows above, a tiled roof edge; the night ones are lit */
        int n = x >> 5, X = x & 31; static const uint8_t DAY[2][3] = { { 246, 196, 140 }, { 156, 204, 214 } }, EVE[2][3] = { { 150, 98, 104 }, { 104, 98, 142 } }; const uint8_t (*K)[3] = g_map->night ? EVE : DAY; c = col_mul(rgb3(K[n]), .97f + .05f * (b - .5f)); const Col roof = n ? col3(92, 104, 134) : col3(196, 88, 66), lit = g_map->night ? col3(255, 208, 110) : col3(86, 128, 160), trim = g_map->night ? col3(196, 176, 170) : col3(252, 248, 238);
        if (y < 13) { c = col_mul(roof, (y & 3) == 3 ? .74f : ((X + (y >> 2) * 3) % 6 == 0) ? .86f : 1.04f); if (y == 12) c = col_mul(roof, .5f); return c; } if (y == 13) return col_mul(c, .66f); if (X == 0) return col_mul(c, .60f); if (X == 1 || X == 31) return col_mul(c, 1.10f);
        for (int w = 0; w < 2; w++) for (int r = 0; r < 2; r++) { int wx = 5 + w * 14, wy = r ? 47 : 20; if (r && w) continue; const int ww = r ? 9 : 8, wh = r ? 17 : 13; int i = X - wx, j = y - wy; if (i >= -1 && i <= ww && j >= -1 && j <= wh && !(r && j == wh)) { if (i < 0 || i == ww || j < 0 || j == wh) return trim; if (r) return i == 1 && j == 8 ? col3(250, 220, 120) : col_mul(n ? col3(60, 112, 104) : col3(172, 62, 56), j < 6 && i > 1 && i < 7 ? .7f : 1); if (i == 4 || j == 6) return trim; return col_mul(lit, j < 4 ? 1.22f : j > 9 ? .88f : 1); } }
        { int i = X - 17, j = y - 48; if (i >= 0 && i < 12 && j >= -6 && j < 11) { if (j < -1) return (i / 2) & 1 ? trim : n ? col3(74, 150, 170) : col3(222, 84, 66); if (j == -1) return col_mul(c, .6f); if (i == 0 || i == 11 || j == 10 || j == 0) return trim; return col_mul(lit, i + j < 10 ? 1.25f : 1); } } if (y > 60) c = col_mul(c, .74f); return c; }
    case WL_TIMBER: { int p = x >> 3; c = col_mul(W, .88f + (hash2(p, 0, 43) & 7) * .03f + .05f * (b - .5f)); if ((x & 7) == 0) c = col_mul(c, .6f); if ((y & 31) < 3) c = col_mul(rgb3(g_map->wallc), 1.25f); return c; }
    case WL_BRICK: { int r = y >> 2, o = (r & 1) * 4; c = col_mul(W, .88f + (hash2((x + o) >> 3 & 7, r, 44) & 7) * .03f); if ((y & 3) == 3 || ((x + o) & 7) == 7) c = col_mix(c, col3(206, 190, 180), .32f); return c; }
    case WL_METAL: { c = col_mul(W, .97f + .07f * (a - .5f) + ((x >> 4 & 1) ? .05f : -.03f)); if ((x & 15) == 0 || (y & 31) == 0) c = col_mul(c, .64f); else if ((x & 15) == 1 || (y & 31) == 1) c = col_mul(c, 1.16f); if ((x & 15) == 4 && (y & 7) == 4) c = col_mul(c, 1.22f); return c; }
    case WL_GLASS: { c = col_mix(W, rgb3(g_map->hz), .2f + .5f * v); if ((x & 31) < 2 || (y & 31) < 2) c = col3(214, 238, 244); else if (((x + y) & 31) < 4) c = col_mul(c, 1.16f); return c; }
    case WL_BOOKS: { if ((y & 31) > 28) return (y & 31) == 29 ? col3(196, 130, 84) : col3(120, 74, 48); int q = 0, n = 0, w = 0; while (q <= x && n < 20) { w = 4 + (int)(hash2(n, y >> 5, 45) & 3); q += w; n++; } uint32_t k = hash2(n, y >> 5, 46); static const uint8_t B[6][3] = { { 166, 52, 52 }, { 48, 94, 130 }, { 62, 120, 84 }, { 206, 160, 72 }, { 110, 66, 116 }, { 224, 208, 176 } }; if ((y & 31) < (int)(k >> 8 & 5)) return col3(58, 36, 32); c = rgb3(B[k % 6]); int i = x - (q - w); if (i == 0) c = col_mul(c, 1.25f); if (i == w - 1) c = col_mul(c, .6f); if ((y & 31) == 9 || (y & 31) == 11) c = col3(236, 204, 120); return c; }
    case WL_TOWER: {                                              /* a tall building at dusk: broad windows, whole rooms lit or dark, a pale band between the floors */
        const int X = x & 31, Y = y & 31, n = x >> 5, r = y >> 5; static const uint8_t LIT[2][2] = { { 1, 0 }, { 0, 2 } }; const int L = LIT[r][n]; c = n ? W : col_mix(W, col3(64, 78, 142), .5f); if (Y > 28) return col_mul(c, Y == 29 ? 1.22f : Y == 30 ? 1.08f : .72f); if (X < 7 || X > 24 || Y < 6 || Y > 24) return c;
        if (X == 7 || X == 24 || Y == 6) return col_mul(c, .60f); if (Y == 24) return col_mul(c, 1.28f); if (X == 15 || X == 16) return L ? col3(190, 122, 84) : col_mul(c, .60f);
        if (L == 1) return Y < 11 ? col3(255, 238, 168) : Y > 20 ? col3(244, 186, 98) : col3(255, 214, 124); if (L == 2) return Y < 12 ? col3(240, 160, 96) : col3(255, 188, 108); return X + Y < 26 ? col3(112, 106, 164) : col3(66, 66, 118); }
    case WL_CONCRETE: { const int X = (x + ((y >> 5 & 1) ? 16 : 0)) & 31, Y = y & 31; c = col_mul(W, .97f + .05f * (a - .5f) + .03f * (hash2((x + ((y >> 5 & 1) ? 16 : 0)) >> 5 & 1, y >> 5, 52) & 3) - .04f); if (X == 0 || Y == 0) c = col_mul(c, .78f); else if (X == 1 || Y == 1) c = col_mul(c, 1.07f); if ((X == 6 || X == 26) && (Y == 6 || Y == 25)) c = col_mul(c, .74f); if (Y > 1 && X > 9 && X < 13 && (hash2(x >> 5, y >> 5, 53) & 1)) c = col_mul(c, .93f); return c; }      /* great cast blocks, with the holes the shutters left */
    case WL_HEDGE: { uint32_t t = hash2(x >> 1, y >> 1, 47); return col_mul(W, .74f + .4f * a + ((t & 3) == 0 ? .16f : (t & 3) == 1 ? -.12f : 0)); }
    case WL_CORN: {                                               /* tall corn, stalk beside stalk: tassels against the sky, leaves hanging to both sides, a cob on every other stalk */
        const int n = x >> 3, X = x & 7, h = 6 + (int)(hash2(n, 0, 61) & 3) * 2, k = (int)(hash2(n, 1, 61) & 15); if (y < h - 3) return col_mul(W, X == 3 || X == 4 ? 1.0f : .62f); if (y < h + 3) return X > 1 && X < 6 && ((X + y) & 1) ? col3(240, 200, 104) : col_mul(W, .74f);
        if ((n & 1) == 0 && y >= 22 + k && y < 31 + k && X >= 4 && X < 7) return X == 6 ? col3(214, 158, 60) : ((y & 1) ? col3(252, 214, 92) : col3(240, 192, 74)); if (X == 3) return col_mul(W, 1.30f); if (X == 4) return col_mul(W, 1.02f);
        const int q = (y + k * 3) & 15, d = X < 3 ? 3 - X : X - 4; if (q >= d && q < d + 3) return col_mul(W, q == d ? 1.22f : 1.0f); return col_mul(W, y > 50 ? .54f : .70f); }
    case WL_ICE: { float cr = fabsf(a - .5f); c = col_mix(W, col3(238, 248, 255), sstep(.45f, .8f, noise2(u * 5, v * 3, 5, 3, 48))); if (cr < .03f) c = col_mul(c, .8f); return c; }
    default: {                                                    /* rock: slabs in layers, lit on their upper edges, with dark cracks */
        float w = noise2(u * 4, v * 4, 4, 4, 49) * 5; int l = (int)(y + w) / 9; float yl = (y + w) - l * 9; uint32_t q = hash2(l % 7, (int)(u * 5 + (l & 1) * .5f) % 5, 50); float edge = fabsf(fmodf(u * 5 + (l & 1) * .5f, 1) - .5f); c = col_mul(W, .82f + (q & 15) * .02f + .10f * (b - .5f)); if (yl < 1.5f) c = col_mul(c, 1.22f); else if (yl > 7.6f) c = col_mul(c, .68f); if (edge > .46f) c = col_mul(c, .72f);
        if (g_map->liq == LQ_LAVA && fabsf(noise2(u * 5, v * 5, 5, 5, 51) - .5f) < .022f && a > .45f) c = col3(255, 128, 40); return c; } }
}
static Col liq_dot(int x, int y) {                                /* 64 x 64 dots, 12.8 metres each way */
    Col a = rgb3(g_map->liqa), b = rgb3(g_map->liqb); float u = x / 64.0f, v = y / 64.0f, n = noise2(u * 5, v * 5, 5, 5, 71), k = noise2(u * 10 + n * 1.5f, v * 10, 10, 10, 72);
    if (g_map->liq == LQ_LAVA) { float cr = fabsf(noise2(u * 6, v * 6, 6, 6, 73) - .5f) + .5f * fabsf(noise2(u * 12, v * 12, 12, 12, 74) - .5f); Col c = col_mix(col3(255, 206, 84), a, sstep(.02f, .13f, cr)); return col_mix(c, col3(112, 26, 20), sstep(.17f, .30f, cr)); }
    if (g_map->liq == LQ_BOG) { Col c = col_mix(a, b, sstep(.45f, .75f, n) * .6f); uint32_t f = hash2(x >> 4, y >> 4, 75); int dx = (x & 15) - 7, dy = (y & 15) - 7; if ((f & 7) == 0 && dx * dx + dy * dy < 20) c = dy < -1 ? col3(136, 178, 84) : col3(94, 142, 66); return c; }
    float cr = fabsf(noise2(u * 7, v * 7, 7, 7, 76) - .5f); Col c = col_mix(a, b, .20f + .45f * n); if (cr < .035f) c = col_mix(c, col3(226, 246, 248), .55f * (k > .4f)); return col_mul(c, .98f + .06f * (k - .5f));
}
static Col rail_dot(int x, int y) {                               /* 64 along, 16 high: the low wall or rail beside a drop, light along its top */
    Col a = rgb3(g_map->kerba), b = rgb3(g_map->kerbb); if (g_map->props == PR_PIER || g_map->road[1] == RD_BOARDS) { Col w = g_map->props == PR_PIER ? col3(244, 240, 228) : col3(150, 108, 74); if (y < 3) return y == 0 ? col_mul(w, 1.05f) : col_mul(w, y == 2 ? .7f : .95f); if ((x & 15) < 3) return col_mul(w, (x & 15) == 0 ? 1 : .8f); if (y == 8 || y == 9) return col_mul(w, y == 9 ? .74f : .92f); return g_map->props == PR_PIER ? col3(84, 128, 150) : col3(70, 54, 46); }
    Col c = (x >> 4 & 1) ? a : b; if ((x & 15) == 0) c = col_mul(c, .7f); return col_mul(c, y < 2 ? 1.2f : 1.0f - y * .022f);
}
static Col pad_dot(int x, int y) { int d = (y + abs(x - 16)) & 15; Col c = d < 8 ? col3(255, 206, 60) : col3(236, 96, 40); if (d == 0 || d == 8) c = col3(255, 246, 190); if (x < 2 || x > 29) c = col3(255, 250, 230); return c; }
static SMALL void tex_fill(int id, int wl, int hl, int kind, int mat, const uint8_t *pick, const uint8_t *US, const uint8_t *VS) {
    Tex *t = &s_tex[id]; uint32_t at[7]; t->wl = (uint8_t)wl; t->hl = (uint8_t)hl; t->pick = pick; t->nlev = 0; s_workused = 0; uint16_t *p = tex_level(t, at, 0, 0);
    for (int y = 0; y < 1 << hl; y++) for (int x = 0; x < 1 << wl; x++) p[y << wl | x] = col_pack(kind == 0 ? land_dot(x, y) : kind == 1 ? road_dot(mat, x, y, hl) : kind == 2 ? wall_dot(x, y) : kind == 3 ? liq_dot(x, y) : kind == 4 ? rail_dot(x, y) : kind == 5 ? pad_dot(x, y) : kind == 7 ? land2_dot(x, y) : ((x >> 2 ^ y >> 3) & 1) ? col3(30, 30, 36) : col3(238, 238, 242));
    for (int k = 0; k < 6; k++) tex_shrink(t, at, US[k], VS[k]);
    tex_store(t, at, s_texpal[id]);
}
static float s_rowhaze;
static SMALL void ground_make(void) {                                   /* the circuit's own surfaces, light and haze */
    if (!s_texmem) { s_texpal = mote->alloc(sizeof(uint32_t) * 256 * TX_N); if (s_texpal) s_texmem = mote->alloc(TEXMEM); if (s_texmem) { s_gt = mote->alloc(GTMAX * sizeof(GT)); if (!s_gt) s_texmem = 0; } } if (!s_texmem) { mote->log("motokart2: out of memory"); return; }
    memset(s_tex, 0, sizeof s_tex); s_texused = 0; s_ngv = s_ngt = 0; static const uint8_t EV[6] = { 1, 2, 3, 4, 5, 6 }, RU[6] = { 0, 1, 2, 2, 3, 4 }, RV[6] = { 1, 2, 3, 4, 5, 6 }, SU[6] = { 0, 0, 1, 1, 2, 3 }, SV[6] = { 0, 1, 2, 2, 3, 3 }, PDU[6] = { 0, 0, 1, 1, 2, 3 }, PDV[6] = { 0, 1, 2, 2, 3, 4 };
    tex_fill(TX_LAND, 7, 6, 0, 0, s_pickland, EV, EV); tex_fill(TX_ROAD, 7, 6, 1, g_map->road[0], s_pickroad, RU, RV); s_tex[TX_ROAD2] = s_tex[TX_ROAD3] = s_tex[TX_ROAD];
    if (g_map->road[1] != g_map->road[0]) tex_fill(TX_ROAD2, 7, 5, 1, g_map->road[1], s_pickroad, RU, RV); if (g_map->road[2] == g_map->road[1]) s_tex[TX_ROAD3] = s_tex[TX_ROAD2]; else tex_fill(TX_ROAD3, 7, 5, 1, g_map->road[2], s_pickroad, RU, RV);
    if (g_map->land2) tex_fill(TX_LAND2, 6, 6, 7, 0, s_pickland, EV, EV);
    tex_fill(TX_LIQ, 6, 6, 3, 0, s_pickland, EV, EV); tex_fill(TX_WALL, 6, 6, 2, 0, s_pickwall, EV, EV); { static const uint8_t PV_[6] = { 1, 1, 2, 3, 4, 4 }, PU[6] = { 0, 1, 2, 3, 4, 4 }; tex_fill(TX_RAIL, 6, 4, 4, 0, s_pickland, PU, PV_); } tex_fill(TX_START, 6, 4, 6, 0, s_pickroad, SU, SV); tex_fill(TX_PAD, 5, 4, 5, 0, s_pickroad, PDU, PDV);
    { static const uint8_t LD[6] = { 9, 15, 23, 34, 52, 80 }, RD[6] = { 9, 13, 19, 27, 40, 60 }; for (int z = 0; z < 256; z++) { int a = 0, b = 0; while (a < 6 && z >= LD[a]) a++; while (b < 6 && z >= RD[b]) b++; s_pickland[z] = (uint8_t)a; s_pickroad[z] = (uint8_t)b; } for (int z = 0; z < 256; z++) s_pickwall[z] = s_pickland[z / 2];      /* walls face the camera: they keep their detail twice as far */ }
    s_hzcol = g_map->props == PR_ROOF ? MOTE_RGB565(168, 104, 150) : RGB3(g_map->hz); for (int z = 0; z < 256; z++) { float h = 1 - expf(-fmaxf(0, z - 22.0f) * g_map->haze); int k = (int)(h * 32 + .5f); s_hazek[z] = (uint8_t)(32 - k); s_haze[z] = SPLAY(s_hzcol) * (uint32_t)k; }
    for (int gz = 0; gz < TG; gz++) for (int gx = 0; gx < TG; gx++) { /* light: the slope of the land against the sun */
        int l = gx ? gx - 1 : 0, r = gx < TG - 1 ? gx + 1 : gx, u = gz ? gz - 1 : 0, d = gz < TG - 1 ? gz + 1 : gz; float s = 2 * TWORLD / (TG - 1);
        Vec3 n = v3_norm(v3(-(TERR(gz * TG + r) - TERR(gz * TG + l)) / ((r - l) * s), 1, -(TERR(d * TG + gx) - TERR(u * TG + gx)) / ((d - u) * s))); float k = g_map->land == LD_SNOW ? 0.47f + 0.52f * v3_dot(n, g_sun) : 0.36f + 0.74f * v3_dot(n, g_sun);
        if (g_map->sea > -90) { float w = TERR(gz * TG + gx) - g_map->sea; if (w < 0.5f && g_map->liq != LQ_LAVA) k *= .84f; } s_landl[gz * TG + gx] = (uint8_t)(mote_clampf(k, g_map->night ? 0.55f : 0.42f, 1) * 255);
    }
}
#ifdef MOTE_HOST
static void tex_say(void) { if (getenv("MK_DBG")) fprintf(stderr, "%s: %d pieces + %d, lap %.0f m, surfaces %d of %d\n", g_map->name, g_ns, g_nall - g_ns, t_total, s_texused, TEXMEM); }
#endif
static float land_light(float x, float z) {
    float fx = mote_clampf((x + TWORLD) / (2 * TWORLD) * (TG - 1), 0, TG - 1.001f), fz = mote_clampf((z + TWORLD) / (2 * TWORLD) * (TG - 1), 0, TG - 1.001f); int i = (int)fx, j = (int)fz; fx -= i; fz -= j;
    const uint8_t *p = &s_landl[j * TG + i]; float a = p[0] + (p[1] - p[0]) * fx, b = p[TG] + (p[TG + 1] - p[TG]) * fx; return (a + (b - a) * fz) * (1 / 255.0f);
}

/* ---- the frame ---- */
typedef struct { float x, y, z, u, v, l; } VV;                    /* a corner as the camera sees it */
static inline VV see(Vec3 p, float u, float v, float l) { Vec3 d = v3_sub(p, s_cp); VV r = { v3_dot(d, s_cb.r[0]), v3_dot(d, s_cb.r[1]), v3_dot(d, s_cb.r[2]), u, v, l * 32 }; return r; }
#ifdef GAPSCAN                                                    /* a test build marks what is seen from behind */
static int s_gside, s_gsrc; static int8_t s_gback[3200]; static uint8_t s_gsrcs[3200]; extern uint8_t g_ids[128 * 128]; extern int g_gap;
#define GSIDE(v) s_gside = (v)
#define GSRC(v) s_gsrc = (v)
#else
#define GSIDE(v) (void)(v)
#define GSRC(v) (void)(v)
#endif
static int gv_put(const VV *p) {
    if (s_ngv >= GVMAX) return -1;
    GV *g = &s_gv[s_ngv]; float iz = 1 / p->z; const int X = (int)mote_clampf((64 + s_cf * p->x * iz) * 2048, -8000000, 8000000), Y = (int)mote_clampf((64 - s_cf * p->y * iz) * 2048, -8000000, 8000000); g->sx = (int16_t)(X >> 8); g->fx = (uint8_t)X; g->sy = (int16_t)(Y >> 8); g->fy = (uint8_t)Y; g->iz = iz; g->u = (int16_t)mote_clampf(p->u * 4, -32000, 32000); g->v = (int16_t)mote_clampf(p->v * 4, -32000, 32000); g->l = (uint16_t)(mote_clampf(p->l, 0, 31.9f) * 2048); return s_ngv++;
}
#define GMIN(a, b) ((a) < (b) ? (a) : (b))
#define GMAX(a, b) ((a) > (b) ? (a) : (b))
static void gt_put(int a, int b, int c, int tex, int lift) {
    if (a < 0 || b < 0 || c < 0 || s_ngt >= GTMAX) return;
    const GV *A = &s_gv[a], *B = &s_gv[b], *C = &s_gv[c]; const float x0 = GMIN(A->sx, GMIN(B->sx, C->sx)) * 0.125f, x1 = GMAX(A->sx, GMAX(B->sx, C->sx)) * 0.125f + 0.125f, y0 = GMIN(A->sy, GMIN(B->sy, C->sy)) * 0.125f, y1 = GMAX(A->sy, GMAX(B->sy, C->sy)) * 0.125f + 0.125f;
    if (x1 <= 0 || x0 >= 128 || y1 <= 0 || y0 >= 128) return;
    int r0 = (int)ceilf(fmaxf(y0, 0) - 0.5f), r1 = (int)ceilf(fminf(y1, 128) - 0.5f); if (r0 < 0) r0 = 0; if (r1 <= r0) return;
    GT *t = &s_gt[s_ngt++]; t->a = (uint32_t)a; t->b = (uint32_t)b; t->c = (uint32_t)c; t->tex = (uint32_t)tex; t->lift = (uint32_t)lift; t->y0 = (uint32_t)r0; t->y1 = (uint32_t)(r1 - 1);
#ifdef GAPSCAN
    { const float o = (float)(B->sx - A->sx) * (C->sy - A->sy) - (float)(C->sx - A->sx) * (B->sy - A->sy); s_gsrcs[s_ngt - 1] = (uint8_t)s_gsrc; s_gback[s_ngt - 1] = s_gside && o * s_gside < 0; }
#endif
}
static SMALL void quad_clip(const VV *q, int tex, int lift) {           /* a four-sided piece with a corner behind the camera */
    VV o[8]; int n = 0;
    for (int i = 0; i < 4; i++) {
        const VV *p = &q[i], *r = &q[(i + 1) & 3]; int pi = p->z > NEARZ, ri = r->z > NEARZ; if (pi) o[n++] = *p;
        if (pi != ri) { if (pi) { const VV *w = p; p = r; r = w; } float t = (NEARZ - p->z) / (r->z - p->z); VV m = { p->x + (r->x - p->x) * t, p->y + (r->y - p->y) * t, NEARZ, p->u + (r->u - p->u) * t, p->v + (r->v - p->v) * t, p->l + (r->l - p->l) * t }; o[n++] = m; }
    }
    if (n < 3) return; int f = gv_put(&o[0]), b = gv_put(&o[1]); for (int i = 2; i < n; i++) { int c = gv_put(&o[i]); gt_put(f, b, c, tex, lift); b = c; }
}
static int off_side(const VV *q, int n) {                         /* all of it left, right, above, below or behind */
    const float k = 64 / s_cf * 1.01f; int m = 31; for (int i = 0; i < n; i++) { float w = q[i].z * k; m &= (q[i].x < -w) | (q[i].x > w) << 1 | (q[i].y < -w) << 2 | (q[i].y > w) << 3 | (q[i].z <= NEARZ) << 4; } return m;
}
static float det3(const VV *a, const VV *b, const VV *c) { return a->x * (b->y * c->z - b->z * c->y) - a->y * (b->x * c->z - b->z * c->x) + a->z * (b->x * c->y - b->y * c->x); }
static int s_itri;
static int same_run(const Seg *a, const Seg *b) { return a->kind == b->kind && a->mat == b->mat && a->et[0] == b->et[0] && a->et[1] == b->et[1]; }
/* ---- the road and what stands at its edges ---- */
#define LPTS 28
typedef struct { uint8_t a, b, tex; int8_t lift, side, skirt; } Strip;
typedef struct { VV v[LPTS]; int16_t id[LPTS]; int n; } Line;     /* the corners across the way at one place */
static Strip s_strip[18]; static int s_nstrip; static float s_vscale; static float s_flow;       /* s_flow: how far water and lava have moved */
static float lit(Vec3 n) { return mote_clampf(shade_k(n) - 0.05f, 0.42f, 1); }
static int lp(Line *L, Vec3 p, float u, float v, float l) { int i = L->n; if (i >= LPTS) return LPTS - 1; L->v[i] = see(p, u, v, l); L->id[i] = -1; L->n++; return i; }
static int8_t s_skirt, s_side;                                            /* which way a strip faces: 1 as it runs from left to right, -1 the other way (used by the check for gaps) */
static void sp(int a, int b, int tex, int lift) { if (s_nstrip < 18) { Strip s = { (uint8_t)a, (uint8_t)b, (uint8_t)tex, (int8_t)lift, s_side, s_skirt }; s_strip[s_nstrip++] = s; } }
#define LAMP(i) (0.52f + 0.40f * fabsf(((i) % 10) - 5) * 0.2f)      /* the light in a tunnel: brighter near each lamp */
/* corners across the way at piece i, for a stretch whose kind and edges are those of piece K; the strips between them go in s_strip */
static SMALL void line_make(Line *L, int i, const Seg *K, float cum, int far, float bank) {
    const Seg *S = &sg[i]; Vec3 C = S->c, R = S->r; const float w = S->w, vv = (g_map->props == PR_QUARRY && K->kind == K_BRIDGE ? cum * s_vscale - fmodf(s_flow * .25f * BELT * s_vscale, 64) : cum * s_vscale); const int LT = land_kind(C.x, C.z); L->n = 0; s_nstrip = 0; const int tun = K->kind == K_TUNNEL, snow = g_map->land == LD_SNOW; float l = tun ? LAMP(i) : mote_clampf(shade_k(v3_norm(v3_cross(S->f, R))) - 0.05f, 0.5f, 1);
    #define AT(d, h) v3(C.x + R.x * (d), C.y + R.y * (d) + (h), C.z + R.z * (d))
    if (ARENA) { s_side = 1; int a = -1; for (int k = 0; k <= 6; k++) { const Vec3 p = AT(w * (k / 3.0f - 1), 0); const int b = lp(L, p, p.x * 10, p.z * 10, l); if (k) sp(a, b, TX_LAND2, 0); a = b; } } else if (K->kind != K_GAP) { const int rt = K->mat == g_map->road[0] ? TX_ROAD : K->mat == g_map->road[1] ? TX_ROAD2 : TX_ROAD3, lf = far ? 4 : 2; const float kb = 0.125f * 2 * w * .72f; s_side = 1; int a = lp(L, AT(-w, 0), 0, vv, l), b = lp(L, AT(-(w - kb), 0), 16, vv, l), c = lp(L, AT(w - kb, 0), 112, vv, l), d = lp(L, AT(w, 0), 128, vv, l); sp(b, c, i <= 1 ? TX_START : rt, lf); sp(a, b, rt, lf); sp(c, d, rt, lf); } else return;
    for (int e = 0; e < 2; e++) {
        s_side = e ? 1 : -1; const float sd = e ? 1 : -1, E = w * sd; const Vec3 out = v3(R.x * sd, 0, R.z * sd); int t = tun ? E_WALL : K->et[e]; float h = (S->et[e] == K->et[e] ? S->eh[e] : K->eh[e]) * 0.2f, rc = S->reach[e] * 0.1f; const float in = lit(v3_scale(out, -1)), ou = lit(out);
        #define LND(d, hy_, q) ({ Vec3 p_ = AT(E + sd * (d), 0); p_.y = (hy_); lp(L, p_, p_.x * 10, p_.z * 10, q); })
        if (ARENA && !e) rc = fminf(rc, 4);
        const float ey = C.y + E * R.y;                                /* a skirt: where the land beside the road ends above the country round it, it is closed down to it */
        #define SKIRT(i_, p_, q_) do { if (!far) { Vec3 k_ = p_; k_.y = fminf(p_.y, terr_height(p_.x, p_.z) - .3f); const int j_ = lp(L, k_, k_.x * 10, k_.z * 10 + (p_.y - k_.y) * 10, (q_) * .8f); s_skirt = 1; sp(i_, j_, LT, 0); s_skirt = 0; } } while (0)
        if (tun) { int a = lp(L, AT(E, -.05f), vv, 0, l), b = lp(L, AT(E + sd * .3f, 4.4f), vv, -35, l * .92f), c = lp(L, AT(0, 6.4f), vv, -75, l * .8f); sp(a, b, TX_WALL, 0); sp(b, c, TX_WALL, 0); if (!far) { float g = land_light(C.x, C.z); int q = LND(-w, C.y + 8.4f, g), m = LND(1.5f, C.y + 8.4f, g), r = LND(10, terr_height(C.x + out.x * (w + 10), C.z + out.z * (w + 10)), g); sp(q, m, LT, 0); sp(m, r, LT, 0); } continue; }
        if (K->kind == K_BRIDGE) { float top = t == E_RAIL ? .55f : .02f; if (t == E_RAIL) { int a = lp(L, AT(E, 0), vv, 15, in), b = lp(L, AT(E, top), vv, 0, in); sp(a, b, TX_RAIL, 0); if (!far) { int c = lp(L, AT(E + sd * .28f, top), vv, 0, l); sp(b, c, TX_RAIL, 0); } } int c = lp(L, AT(E + sd * (far && t == E_RAIL ? 0 : .28f), top), vv, 1, ou), d = lp(L, AT(E + sd * .28f, -.9f), vv, t == E_RAIL ? 40 : 15, ou * .9f); sp(c, d, TX_RAIL, 0); continue; }
        if (t == E_NONE) { int c = lp(L, AT(E, -.12f), vv, 1, ou), d = lp(L, AT(E + sd * .05f, -fmaxf(h, 1)), vv, fmaxf(h, 1) * 8, ou * .8f); sp(c, d, TX_WALL, 0); continue; }      /* another road joins here; what of its side stays free is closed */
        if (t == E_OPEN) {
            float g1, g2; Vec3 p1 = AT(E + sd * 1.6f, 0), p2 = AT(E + sd * rc, 0); g1 = land_light(p1.x, p1.z); g2 = land_light(p2.x, p2.z); if (rc > 3) p2.y = terr_height(p2.x, p2.z) + .02f; float g0 = l * (snow ? 0.95f : 0.87f) * bank; g1 = (g1 + l) * 0.5f * bank;
            int a = lp(L, AT(E, 0), (C.x + R.x * E) * 10, (C.z + R.z * E) * 10, g0), b = lp(L, p1, p1.x * 10, p1.z * 10, g1); sp(a, b, LT, 0); if (rc <= 1.7f) p2 = p1; int c = lp(L, p2, p2.x * 10, p2.z * 10, g2); sp(b, c, LT, 0); SKIRT(c, p2, g2); continue; }
        if (t == E_WALL) {
            const int hs = g_map->wall == WL_HOUSES; float bt = hs ? .1f : .35f + h * .10f; int a = lp(L, AT(E, -.1f), vv, 0, in * bank), b = lp(L, AT(E + sd * bt, h), vv, hs ? -64 : -h * 8, in * bank * 1.05f); sp(a, b, TX_WALL, 0); if (rc < bt + .1f) rc = bt + .1f; Vec3 q = AT(E + sd * rc, 0); float ty = rc > 9 ? terr_height(q.x, q.z) + .02f : ey + h, g = land_light(q.x, q.z);
            if (!hs) { int c = LND(bt, ey + h, g * .95f), d = LND(rc, ty, g); sp(c, d, LT, 0); q.y = ty; SKIRT(d, q, g); } else { int c = lp(L, AT(E + sd * bt, h), vv, 1, ou), m = lp(L, AT(E + sd * 3, h + 2.0f), vv, 12, ou), d = lp(L, AT(E + sd * 6, h), vv, 1, in * .8f); sp(c, m, TX_WALL, 0); if (!far) { sp(m, d, TX_WALL, 0); int f = lp(L, AT(E + sd * 6, h), vv, -64, ou), g_ = lp(L, AT(E + sd * 6, -3), vv, 0, ou); sp(f, g_, TX_WALL, 0); } } continue; }
        { float x0 = .22f, fo = fminf(1.6f, rc * .5f); if (t == E_RAIL) { int a = lp(L, AT(E, 0), vv, 15, in), b = lp(L, AT(E + sd * .05f, .6f), vv, 0, in); sp(a, b, TX_RAIL, 0); if (!far) { int c = lp(L, AT(E + sd * .34f, .6f), vv, 0, l); sp(b, c, TX_RAIL, 0); } x0 = .34f; }
          int c = lp(L, AT(E + (t == E_DROP ? 0 : sd * (far ? .05f : x0)), t == E_RAIL ? .6f : 0), vv, 0, ou), d = lp(L, AT(E + sd * fo, -h), vv, h * 8, ou * .8f); sp(c, d, TX_WALL, 0); Vec3 q = AT(E + sd * rc, 0); const int sea = g_map->sea > -90 && ey - h < g_map->sea - .2f; float g = land_light(q.x, q.z), ty = rc > 9 ? terr_height(q.x, q.z) + .02f : ey - h; if (sea || rc < fo + .1f) { rc = fo; q = AT(E + sd * rc, 0); ty = ey - h; } int a = LND(fo, ey - h, g * .9f), b = LND(rc, ty, g); sp(a, b, LT, 0); q.y = ty; SKIRT(b, q, g); }
    }
}
static int line_id(Line *c, int k) { if (c->id[k] < 0) c->id[k] = (int16_t)gv_put(&c->v[k]); return c->id[k]; }
static void strips(Line *A, Line *B) {
    for (int n = 0; n < s_nstrip; n++) {
        const int p = s_strip[n].a, r = s_strip[n].b, tex = s_strip[n].tex, lift = s_strip[n].lift; if (p >= A->n || r >= A->n || p >= B->n || r >= B->n) continue; VV q[4] = { A->v[p], B->v[p], B->v[r], A->v[r] }; if (s_strip[n].skirt && fabsf(q[0].y - q[3].y) + fabsf(q[0].z - q[3].z) + fabsf(q[1].y - q[2].y) + fabsf(q[1].z - q[2].z) < .7f) continue; if (off_side(q, 4)) continue; if (tex == TX_RAIL && det3(&q[0], &q[1], &q[2]) * s_strip[n].side > 0 && det3(&q[0], &q[2], &q[3]) * s_strip[n].side > 0) continue;      /* the back of a rail: its other side stands before it */
        GSIDE(s_strip[n].side); GSRC(n + 1);
        if (tex == TX_START) { for (int k = 0; k < 4; k++) { q[k].u = k < 2 ? 0 : 64; q[k].v = k == 0 || k == 3 ? 0 : 16; } quad_clip(q, tex, lift); continue; }
        if (q[0].z > NEARZ && q[1].z > NEARZ && q[2].z > NEARZ && q[3].z > NEARZ) { int a = line_id(A, p), b = line_id(B, p), c = line_id(B, r), d = line_id(A, r); gt_put(a, b, c, tex, lift); gt_put(a, c, d, tex, lift); } else quad_clip(q, tex, lift);
    }
    GSIDE(0);
}
static void quad4(Vec3 a, Vec3 b, Vec3 c, Vec3 d, int tex, float uw, float vh, float l, int lift) { VV q[4] = { see(a, 0, vh, l), see(b, 0, 0, l), see(c, uw, 0, l), see(d, uw, vh, l) }; if (!off_side(q, 4)) quad_clip(q, tex, lift); }      /* a, d the foot; b, c the top */
static void box4(Vec3 c, Vec3 ax, Vec3 az, float y0, float y1, int tex, float sc, float top) {     /* an upright box, only the sides the camera can see; top < 0: no lid */
    for (int k = 0; k < 4; k++) { Vec3 n = k == 0 ? ax : k == 1 ? az : k == 2 ? v3_scale(ax, -1) : v3_scale(az, -1), t = k == 0 ? az : k == 1 ? v3_scale(ax, -1) : k == 2 ? v3_scale(az, -1) : ax; Vec3 m = v3_add(c, n); if (v3_dot(n, v3(s_cp.x - m.x, 0, s_cp.z - m.z)) <= 0) continue; Vec3 a = v3_sub(m, t), b = v3_add(m, t); a.y = b.y = y0; Vec3 a1 = a, b1 = b; a1.y = b1.y = y1; float L = 2 * sqrtf(t.x * t.x + t.z * t.z) * sc; quad4(a, a1, b1, b, tex, L, (y1 - y0) * sc, lit(v3_norm(n)), 0); }
    if (top >= 0 && s_cp.y > y1) { Vec3 p[4]; for (int k = 0; k < 4; k++) { p[k] = v3_add(c, v3_add(v3_scale(ax, k == 0 || k == 3 ? -1 : 1), v3_scale(az, k < 2 ? -1 : 1))); p[k].y = y1; } quad4(p[0], p[1], p[2], p[3], tex, 16, 16, top, 0); }
}
static void portal(int i, float dir) {                            /* the face of the rock round the mouth of a tunnel */
    const Seg *S = &sg[i]; Vec3 C = S->c, R = S->r; const float w = S->w; const float l = lit(v3_scale(S->f, dir)); if (v3_dot(v3_sub(s_cp, C), S->f) * dir < 0) return;
    for (int s = -1; s <= 1; s += 2) { Vec3 q = AT(s * (w + 10), 0); float ty = terr_height(q.x, q.z) - C.y, by = fminf(ty - .5f, -1.5f); quad4(AT(s * w, -1.5f), AT(s * w, 8.4f), AT(s * (w + 1.5f), 8.4f), AT(s * (w + 1.5f), -1.5f), TX_WALL, 12, 79, l, 0); quad4(AT(s * (w + 1.5f), -1.5f), AT(s * (w + 1.5f), 8.4f), v3(q.x, C.y + ty + .1f, q.z), v3(q.x, C.y + by, q.z), TX_WALL, 68, 79, l, 0); quad4(AT(s * w, 4.4f), AT(s * w, 8.4f), AT(0, 8.4f), AT(0, 6.3f), TX_WALL, w * 8, 32, l, 0); }
}
static void road_end(int i, int of, float dir) {                  /* the end of the road's body at piece i, where a gap or a bridge begins: closed down to its foot. of: the piece it belongs to */
    const Seg *S = &sg[i], *K = &sg[of]; const Vec3 C = S->c, R = S->r; if (v3_dot(v3_sub(s_cp, C), S->f) * dir < 0) return; float h[2]; for (int e = 0; e < 2; e++) { const int t = K->et[e]; const float d = (e ? 1 : -1) * (S->w + 1.2f); const Vec3 p = AT(d, 0); h[e] = K->kind == K_BRIDGE ? .9f : fmaxf(t == E_DROP || t == E_RAIL ? K->eh[e] * .2f : .5f, mote_clampf(p.y - terr_height(p.x, p.z) + .5f, 0, 40)); }
    const float o = K->kind == K_BRIDGE ? .28f : 1.6f, w = S->w; quad4(AT(-w - o, -h[0]), AT(-w - .3f, -.01f), AT(w + .3f, -.01f), AT(w + o, -h[1]), K->kind == K_BRIDGE ? TX_RAIL : TX_WALL, 2 * w * 8, fmaxf(h[0], h[1]) * 8, lit(v3_scale(S->f, dir)), 0);
}
/* how high the ground stands d metres out from the road's edge e at piece i, for a stretch like K */
static float edge_h(int i, const Seg *K, int e, float d) {
    const Seg *S = &sg[i]; const float sd = e ? 1 : -1, E = S->w * sd, ey = S->c.y + S->r.y * E, x = S->c.x + S->r.x * (E + sd * d), z = S->c.z + S->r.z * (E + sd * d), rc = S->reach[e] * .1f, h = (S->et[e] == K->et[e] ? S->eh[e] : K->eh[e]) * .2f; float ty = terr_height(x, z);
    if (K->kind == K_GAP || K->kind == K_BRIDGE || K->et[e] == E_NONE) return ty; const int t = K->et[e]; float a, b, da; if (t == E_OPEN) { a = b = ey; da = 1.6f; } else if (t == E_WALL) { da = .35f + h * .1f; a = ey; b = ey + h; if (g_map->wall == WL_HOUSES) { da = .1f; if (d > .1f) return d < 6.01f ? ey + h + 2 * (1 - fabsf(d - 3) / 3) : ty; } } else { da = fminf(1.6f, rc * .5f); a = ey; b = ey - h; }
    if (d < da) return a + (b - a) * d / da; if (rc <= 9) return d < rc + .02f ? b : ty; if (d >= rc) return ty; const Vec3 C = S->c, R = S->r, q = AT(E + sd * rc, 0); return b + (terr_height(q.x, q.z) - b) * (d - da) / (rc - da);
}
static void edge_cap(int j, const Seg *K, const Seg *N) {         /* where one kind of edge gives way to another, the step between them is closed, square to the road */
    const Seg *S = &sg[j]; const Vec3 C = S->c, R = S->r; for (int e = 0; e < 2; e++) {
        const int tk = K->kind == K_BRIDGE || K->kind == K_GAP ? E_DROP + 9 : K->et[e], tn = N->kind == K_BRIDGE || N->kind == K_GAP ? E_DROP + 9 : N->et[e]; if (tk == tn) continue; const float sd = e ? 1 : -1, E = S->w * sd, rc = fmaxf(S->reach[e] * .1f, 1.8f), D[8] = { 0, .12f, .7f, 1.6f, 3, 6, 6.05f, 14 }; float d0 = 0, k0 = 0, n0 = 0;
        for (int q = 0; q < 9; q++) { const int end = q == 8 || D[q] >= rc; const float d = end ? rc : D[q], kh = edge_h(j, K, e, d), nh = edge_h(j, N, e, d); if (q && (fabsf(kh - nh) > .12f || fabsf(k0 - n0) > .12f)) { Vec3 a = AT(E + sd * d0, 0), b = AT(E + sd * d, 0); const float hi0 = fmaxf(k0, n0), lo0 = fminf(k0, n0), hi1 = fmaxf(kh, nh), lo1 = fminf(kh, nh), ll = lit(v3_scale(S->f, v3_dot(v3_sub(s_cp, C), S->f) > 0 ? 1 : -1)); VV v[4] = { see(v3(a.x, lo0, a.z), d0 * 8, -lo0 * 8, ll), see(v3(a.x, hi0, a.z), d0 * 8, -hi0 * 8, ll), see(v3(b.x, hi1, b.z), d * 8, -hi1 * 8, ll), see(v3(b.x, lo1, b.z), d * 8, -lo1 * 8, ll) }; if (!off_side(v, 4)) quad_clip(v, TX_WALL, 0); } d0 = d; k0 = kh; n0 = nh; if (end) break; }
    }
}
static void beyond(void) {                                        /* the country past the edge of the land, out to the skyline */
    if (g_map->sea > -90 || s_cp.y < s_edgey) return; static const float D[7] = { -4, 24, 60, 130, 300, 900, 4000 }; const Vec3 F = v3_norm(v3(s_cb.r[2].x, 0, s_cb.r[2].z)), R = v3(F.z, 0, -F.x); Vec3 a0 = { 0 }, b0 = { 0 }; const float l = land_light(s_cp.x > 0 ? TWORLD : -TWORLD, s_cp.z > 0 ? TWORLD : -TWORLD);
    for (int k = 0; k < 7; k++) { const float d = D[k], wd = fmaxf(d, 0) * .80f + 10 + (s_cp.y - s_edgey) * .8f; Vec3 c = v3_add(s_cp, v3_scale(F, d)); c.y = s_edgey - .3f; const Vec3 a = v3_sub(c, v3_scale(R, wd)), b = v3_add(c, v3_scale(R, wd)); if (k) { VV q[4] = { see(a0, a0.x * 10, a0.z * 10, l), see(a, a.x * 10, a.z * 10, l), see(b, b.x * 10, b.z * 10, l), see(b0, b0.x * 10, b0.z * 10, l) }; if (!off_side(q, 4)) quad_clip(q, TX_LAND, 0); } a0 = a; b0 = b; }
}
static void lava_or_sea(void) {                                   /* the water or lava, out to the skyline, in strips square to the camera; and the lake in the crater */
    const float *p = g_map->pool; const float fl = g_map->liq == LQ_LAVA ? s_flow * .5f : s_flow; Vec3 F = v3_norm(v3(s_cb.r[2].x, 0, s_cb.r[2].z)), R = v3(F.z, 0, -F.x);
    if (g_map->sea > -90 && s_cp.y > g_map->sea) { static const float D[8] = { -2, 6, 14, 30, 60, 150, 600, 4000 }; Vec3 a0 = { 0 }, b0 = { 0 }; const float glow = g_map->liq == LQ_LAVA ? 1 : .94f; for (int k = 0; k < 8; k++) { float d = D[k], wd = fmaxf(d, 0) * .80f + 8 + (s_cp.y - g_map->sea) * .5f; Vec3 c = v3_add(s_cp, v3_scale(F, d)); c.y = g_map->sea; Vec3 a = v3_sub(c, v3_scale(R, wd)), b = v3_add(c, v3_scale(R, wd)); if (k) { VV q[4] = { see(a0, a0.x * 5 + fl, a0.z * 5 + fl * .6f, glow), see(a, a.x * 5 + fl, a.z * 5 + fl * .6f, glow), see(b, b.x * 5 + fl, b.z * 5 + fl * .6f, glow), see(b0, b0.x * 5 + fl, b0.z * 5 + fl * .6f, glow) }; if (!off_side(q, 4)) quad_clip(q, TX_LIQ, 0); } a0 = a; b0 = b; } }
    if (p[2] > 0 && s_cp.y > p[3]) for (int k = 0; k < 12; k += 2) { VV q[4]; for (int n = 0; n < 4; n++) { float a = (k + n - 1) * TPI / 12, r = n ? p[2] + 2.5f : 0; Vec3 c = v3(p[0] + cosf(a) * r, p[3], p[1] + sinf(a) * r); q[n] = see(c, c.x * 6 + fl, c.z * 6 - fl, 1); } if (!off_side(q, 4)) quad_clip(q, TX_LIQ, 0); }
}
static float wash_at(int i, float t) { if (g_map->props != PR_PIER || i >= g_ns || sg[i].mat != RD_WETSAND) return -99; float s = sinf(t * .85f + sg[i].cum * .045f); return -sg[i].w - 7 + 13 * fmaxf(0, s); }      /* how far across the road the wave has come: from the left, in metres */
static SMALL void wash_draw(int i, int j) {
    float a = wash_at(i, s_flow * .25f), b = wash_at(j, s_flow * .25f); if (a < -90 || b < -90 || sg[i].kind != K_GROUND) return; const Seg *A = &sg[i], *B = &sg[j]; const float L = 1.2f;
    #define WP(S, d) ({ Vec3 p_ = track_point((int)((S) - sg), d); float o_ = -(d) - (S)->w; if (o_ > 1.6f) { float h_ = floor_y(p_.x, p_.z, (int)((S) - sg), d, (S)->w, p_.y); p_.y = fmaxf(h_, g_map->sea); } p_.y += .04f; p_; })
    float a0 = -A->w - 9, b0 = -B->w - 9, am = -A->w - 1.6f, bm = -B->w - 1.6f; if (a > am && b > bm) { VV q[4] = { see(WP(A, a0), 0, 0, 1), see(WP(B, b0), 0, 0, 1), see(WP(B, bm), 0, 0, 1), see(WP(A, am), 0, 0, 1) }; if (!off_side(q, 4)) quad_clip(q, TX_WASH, 6); a0 = am; b0 = bm; }
    VV q[4] = { see(WP(A, a0), 0, 0, 1), see(WP(B, b0), 0, 0, 1), see(WP(B, b), 0, 0, 1), see(WP(A, a), 0, 0, 1) }; if (!off_side(q, 4)) quad_clip(q, TX_WASH, 6); VV r[4] = { see(WP(A, a - L * .4f), 0, 0, 1), see(WP(B, b - L * .4f), 0, 0, 1), see(WP(B, b), 0, 0, 1), see(WP(A, a), 0, 0, 1) }; if (!off_side(r, 4)) quad_clip(r, TX_PAINT, 8);
}
static void scene_ground(void), scene_decals(void);
static SMALL void ground_begin(const Mat3 *basis, Vec3 pos, float fov, int near_seg) {
    s_cb = *basis; s_cp = pos; s_cf = 64 / tanf(fov * (3.14159265f / 180) * 0.5f); s_ngv = s_ngt = 0; if (!s_texmem) return;
    { int turns = (int)(t_total / 8 + 0.5f); s_vscale = turns * 64 / t_total; }                                              /* the pattern meets itself at the start line */
    static Line A, B; int i = near_seg < g_ns ? near_seg : g_fork, done = 0, last = -1, lfar = 0; Seg lk = { 0 }; i = seg_go(i, -5, 0);
    for (int pass = 0; pass < 2; pass++) {
        const int all = pass ? g_nall - g_ns : g_ns; if (pass) i = g_ns; done = 0; last = -1;
        while (done < all) {
            const Seg *K = &sg[i]; Vec3 d = v3_sub(K->c, s_cp); const float z = v3_dot(d, s_cb.r[2]), x = fabsf(v3_dot(d, s_cb.r[0])); int far = z > 62, want = z < 40 ? 1 : z < 80 ? 2 : z < 130 ? 3 : 4, step = 1, j = K->next; const int end = pass ? all - done : all - done;
            while (step < want && step < end && !((K->u8 ^ sg[j].u8) & 128) && same_run(K, &sg[j]) && !(pass == 0 && j == 0) && !(j <= 2 && !pass)) { j = sg[j].next; step++; }
            if ((K->u8 & 128) && (sg[j].u8 & 128 || (pass && done + step >= all))) { done += step; i = j; last = -1; continue; }      /* the ends of the shortcut lie under the road */
            const float wide = K->w > 9 ? K->w + 3 : 0; if (z < -14 - wide || z > 230 || x > (z + 24 + wide) * 0.75f + 18 + wide) { done += step; i = j; last = -1; continue; }
            const float fade = mote_clampf(1 - (z - 24) / 50.0f, 0, 1), bank = 1 + ((i >> 1 & 1) ? 0.03f : -0.03f) * fade; const float ca = pass ? (i - g_ns) * K->len : K->cum, cb = pass ? (i - g_ns + step) * K->len : j == 0 ? t_total : sg[j].cum;
            if (last == i && lfar == far && same_run(&lk, K) && i > 2) { memcpy(&A, &B, sizeof A); } else line_make(&A, i, K, ca, far, bank); line_make(&B, j, K, cb, far, bank); strips(&A, &B); lk = *K; last = j; lfar = far;
            if (pass == 0 && !far) { if (K->kind == K_TUNNEL && sg[K->prev].kind != K_TUNNEL) portal(i, -1); if (K->kind == K_TUNNEL && sg[j].kind != K_TUNNEL) portal(j, 1); }
            if (z < 140 && K->kind != K_TUNNEL && sg[j].kind != K_TUNNEL && !same_run(K, &sg[j]) && i < g_ns == j < g_ns) edge_cap(j, K, &sg[j]);
            { const Seg *N = &sg[j]; if (K->kind != N->kind && N->kind != K_TUNNEL && K->kind != K_TUNNEL && z < 140) { if (K->kind == K_GROUND || (K->kind == K_BRIDGE && N->kind == K_GAP)) road_end(j, i, 1); if (N->kind == K_GROUND || (N->kind == K_BRIDGE && K->kind == K_GAP)) road_end(j, j, -1); } }
            if (pass && z < 80 && K->kind == K_GROUND) { if (i == g_ns) road_end(i, i, -1); if (sg[j].kind == K_GROUND && j < g_ns) road_end(j, i, 1); }
            if (K->pad && z < 60 && K->kind != K_GAP) { const Seg *N = &sg[K->next]; const float w0 = K->w * .74f, w1 = N->w * .74f; VV q[4] = { see(v3_sub(K->c, v3_scale(K->r, w0)), 0, 0, 1), see(v3_sub(N->c, v3_scale(N->r, w1)), 0, 0, 1), see(v3_add(N->c, v3_scale(N->r, w1)), 0, 0, 1), see(v3_add(K->c, v3_scale(K->r, w0)), 0, 0, 1) }; for (int k = 0; k < 4; k++) { q[k].u = k < 2 ? 0 : 32; q[k].v = (k == 0 || k == 3 ? 0 : 16) - s_flow * 6 + (i & 1) * 16; } if (!off_side(q, 4)) quad_clip(q, TX_PAD, 9); }
            if (K->kind == K_BRIDGE && z < 110) {                 /* its underside and its legs */
                const Seg *N = &sg[j]; Vec3 a = v3_sub(K->c, v3_scale(K->r, K->w + .28f)), b = v3_sub(N->c, v3_scale(N->r, N->w + .28f)), c = v3_add(N->c, v3_scale(N->r, N->w + .28f)), e = v3_add(K->c, v3_scale(K->r, K->w + .28f)); a.y -= .9f; b.y -= .9f; c.y -= .9f; e.y -= .9f; if (s_cp.y < K->c.y) quad4(a, b, c, e, TX_ROAD2, 128, 16, .45f, 0);
                if ((i % 5) < step && !far) for (int s = -1; s <= 1; s += 2) { Vec3 p = v3_add(K->c, v3_scale(K->r, s * (K->w - .1f))); float y = fmaxf(terr_height(p.x, p.z), g_map->sea) - .2f; int over = 0; for (int k = 0; k < g_ns; k += 2) if (sg[k].kind != K_BRIDGE && sg[k].kind != K_GAP && sg[k].c.y < K->c.y - 4 && flatd(sg[k].c, p) < sg[k].w + 1.2f) { over = 1; break; } if (!over && p.y - 1 > y) box4(p, v3(K->r.x * .28f, 0, K->r.z * .28f), v3(-K->r.z * .28f, 0, K->r.x * .28f), y, p.y - .5f, g_map->props == PR_PIER ? TX_RAIL : TX_WALL, 8, -1); }
            }
            if (z < 70 && K->mat == RD_WETSAND) wash_draw(i, j);
            done += step; i = j;
        }
    }
    s_itri = s_ngt; scene_ground(); static int16_t row[2][TG]; static VV rv[2][TG];                                          /* the land, two lines of corners at a time */
    static uint8_t flat[11][11]; const int table = g_map->terr == TR_DESK;      /* a level table or street: sixteen squares at a time wherever nothing breaks them up */
    if (table) for (int bz = 0; bz < 11; bz++) for (int bx = 0; bx < 11; bx++) {
        const int gx = bx * 4, gz = bz * 4, h0 = terr_q[gz * TG + gx], k0 = land_kind(terr_gpos(gx) + 2, terr_gpos(gz) + 2); int ok = 1; for (int j = 0; j <= 4 && ok; j++) for (int i = 0; i <= 4 && ok; i++) { if (terr_q[(gz + j) * TG + gx + i] != h0 || (i < 4 && j < 4 && s_hole[(gz + j) * (TG - 1) + gx + i])) ok = 0; else if (i < 4 && j < 4 && g_map->land2 && land_kind(terr_gpos(gx + i) + 2, terr_gpos(gz + j) + 2) != k0) ok = 0; }
        flat[bz][bx] = (uint8_t)ok; if (!ok) continue; const float x0 = terr_gpos(gx), x1 = terr_gpos(gx + 4), z0 = terr_gpos(gz), z1 = terr_gpos(gz + 4), y = h0 * (1 / 64.0f), l = s_landl[gz * TG + gx] * (1 / 255.0f); VV q[4] = { see(v3(x0, y, z0), x0 * 10, z0 * 10, l), see(v3(x0, y, z1), x0 * 10, z1 * 10, l), see(v3(x1, y, z1), x1 * 10, z1 * 10, l), see(v3(x1, y, z0), x1 * 10, z0 * 10, l) }; if (!off_side(q, 4)) quad_clip(q, k0, 0); }
    GSRC(0); GSIDE(1); for (int gz = 0; gz < TG; gz++) {
        int16_t *r1 = row[gz & 1], *r0 = row[(gz & 1) ^ 1]; VV *v1 = rv[gz & 1], *v0 = rv[(gz & 1) ^ 1]; float z = terr_gpos(gz);
        for (int gx = 0; gx < TG; gx++) { float x = terr_gpos(gx); v1[gx] = see(v3(x, TERR(gz * TG + gx), z), x * 10, z * 10, s_landl[gz * TG + gx] * (1 / 255.0f)); r1[gx] = -1; }
        if (gz) for (int gx = 0; gx < TG - 1; gx++) {
            int hl = s_hole[(gz - 1) * (TG - 1) + gx]; if (hl == 1 || (table && flat[(gz - 1) >> 2][gx >> 2])) continue; VV q[4] = { v0[gx], v1[gx], v1[gx + 1], v0[gx + 1] };
            { const float x = q[0].x + (q[2].x - q[0].x) * .5f, z = q[0].z + (q[2].z - q[0].z) * .5f; if (z < 48 && z > -12 && fabsf(x) < z * .8f + 14) {        /* the sides of a sunk square, where its neighbour before it or to its left stands higher or lower */
                const float X[4] = { terr_gpos(gx), terr_gpos(gx), terr_gpos(gx + 1), terr_gpos(gx + 1) }, Z[4] = { terr_gpos(gz - 1), terr_gpos(gz), terr_gpos(gz), terr_gpos(gz - 1) }; const int H[4] = { (gz - 1) * TG + gx, gz * TG + gx, gz * TG + gx + 1, (gz - 1) * TG + gx + 1 };
                for (int e = 0; e < 2; e++) { const int o = e ? (gz > 1 ? s_hole[(gz - 2) * (TG - 1) + gx] : hl) : (gx > 0 ? s_hole[(gz - 1) * (TG - 1) + gx - 1] : hl); if (o == hl || o == 1 || o == 255 || hl == 255) continue; const int a = 0, b = e ? 3 : 1; const float ta = TERR(H[a]), tb = TERR(H[b]), a0 = hl ? fminf(ta, SUNK(hl)) : ta, b0 = hl ? fminf(tb, SUNK(hl)) : tb, a1 = o ? fminf(ta, SUNK(o)) : ta, b1 = o ? fminf(tb, SUNK(o)) : tb; if (fabsf(a0 - a1) + fabsf(b0 - b1) < .1f) continue; const float ua = (e ? X[a] : Z[a]) * 8, ub = (e ? X[b] : Z[b]) * 8, l = 32 * .55f; VV w[4] = { see(v3(X[a], a0, Z[a]), ua, -a0 * 8, 0), see(v3(X[a], a1, Z[a]), ua, -a1 * 8, 0), see(v3(X[b], b1, Z[b]), ub, -b1 * 8, 0), see(v3(X[b], b0, Z[b]), ub, -b0 * 8, 0) }; for (int k = 0; k < 4; k++) w[k].l = l; if (!off_side(w, 4)) { GSIDE(0); quad_clip(w, TX_WALL, 0); GSIDE(1); } }
            } }
            if (hl && hl != 255) { const float f = SUNK(hl); const int H[4] = { (gz - 1) * TG + gx, gz * TG + gx, gz * TG + gx + 1, (gz - 1) * TG + gx + 1 }; for (int c = 0; c < 4; c++) { const float d = TERR(H[c]) - f; if (d > 0) { q[c].x -= s_cb.r[0].y * d; q[c].y -= s_cb.r[1].y * d; q[c].z -= s_cb.r[2].y * d; } } if (!off_side(q, 4)) quad_clip(q, land_kind(terr_gpos(gx) + 2, z - 2), 0); continue; }
            if (off_side(q, 4)) continue;
            if (q[0].z < 70) {                                    /* a cliff: rock in layers, not land pulled out thin */
                const float h[4] = { TERR((gz - 1) * TG + gx), TERR(gz * TG + gx), TERR(gz * TG + gx + 1), TERR((gz - 1) * TG + gx + 1) }; const float dx = fabsf(h[3] - h[0]) + fabsf(h[2] - h[1]), dz = fabsf(h[1] - h[0]) + fabsf(h[2] - h[3]);
                if (dx + dz > 13) { const float x0 = terr_gpos(gx) * 8, x1 = terr_gpos(gx + 1) * 8, z0 = terr_gpos(gz - 1) * 8, z1 = z * 8; const float u[4] = { dx > dz ? z0 : x0, dx > dz ? z1 : x0, dx > dz ? z1 : x1, dx > dz ? z0 : x1 }; for (int c = 0; c < 4; c++) { q[c].u = u[c]; q[c].v = -h[c] * 8; q[c].l = fmaxf(q[c].l, 32 * .62f); } quad_clip(q, TX_WALL, 0); continue; }
            }
            const int LT = land_kind(terr_gpos(gx) + 2, z - 2);
            if (q[0].z > NEARZ && q[1].z > NEARZ && q[2].z > NEARZ && q[3].z > NEARZ) {
                if (r0[gx] < 0) r0[gx] = (int16_t)gv_put(&q[0]); if (r1[gx] < 0) r1[gx] = (int16_t)gv_put(&q[1]); if (r1[gx + 1] < 0) r1[gx + 1] = (int16_t)gv_put(&q[2]); if (r0[gx + 1] < 0) r0[gx + 1] = (int16_t)gv_put(&q[3]);
                gt_put(r0[gx], r1[gx], r1[gx + 1], LT, 0); gt_put(r0[gx], r1[gx + 1], r0[gx + 1], LT, 0);
            } else quad_clip(q, LT, 0);
        }
    }
    GSIDE(0); beyond(); lava_or_sea(); scene_decals();
#ifdef GAPSCAN
    { extern int g_mgv, g_mgt; if (s_ngv > g_mgv) g_mgv = s_ngv; if (s_ngt > g_mgt) g_mgt = s_ngt; }
#endif
}
typedef struct { float sx, sy, iz, u, v, l; } PV;
static HOT void ground_paint(uint16_t *fb, int ya, int yb) {
    uint16_t *dep = (uint16_t *)mote->depth_buffer(); if (!dep) return;
    for (int n = 0; n < s_ngt; n++) {
        const GT *t = &s_gt[n]; const int ty0 = t->y0, ty1 = t->y1 + 1; if (ty1 <= ya || ty0 >= yb) continue;
        PV P[3]; { const uint16_t id[3] = { t->a, t->b, t->c }; for (int e = 0; e < 3; e++) { const GV *g = &s_gv[id[e]]; P[e].sx = (g->sx * 256 + g->fx) * (1 / 2048.0f); P[e].sy = (g->sy * 256 + g->fy) * (1 / 2048.0f); P[e].iz = g->iz; P[e].u = g->u * .25f * g->iz; P[e].v = g->v * .25f * g->iz; P[e].l = g->l * (1 / 2048.0f) * g->iz; } } const PV *a = &P[0], *b = &P[1], *c = &P[2], *w;
        if (b->sy < a->sy) { w = a; a = b; b = w; } if (c->sy < a->sy) { w = a; a = c; c = w; } if (c->sy < b->sy) { w = b; b = c; c = w; }
        const float x1 = b->sx - a->sx, y1 = b->sy - a->sy, x2 = c->sx - a->sx, y2 = c->sy - a->sy, det = x1 * y2 - x2 * y1; if (det > -1e-3f && det < 1e-3f) continue; const float k = 1 / det;
#define PLANE(f) const float f##1 = b->f - a->f, f##2 = c->f - a->f, f##x = (f##1 * y2 - f##2 * y1) * k, f##y = (f##2 * x1 - f##1 * x2) * k;
        PLANE(iz) PLANE(u) PLANE(v) PLANE(l)
#undef PLANE
        const float sl = x2 / y2, s1 = y1 > 1e-6f ? x1 / y1 : 0, s2 = c->sy - b->sy > 1e-6f ? (c->sx - b->sx) / (c->sy - b->sy) : 0; const int leftlong = det > 0 ? 0 : 1;
        const int over = t->tex >= TX_PAINT; const Tex *tx = &s_tex[over ? 0 : t->tex]; const int mirror = t->tex == TX_LIQ && g_map->props == PR_MARSH; const float dk = DEPTHK * (1 + t->lift * 0.004f);      /* still water leaves the depth open: what is drawn upside down below it shows in it */ const int wl = tx->wl, um = (1 << wl) - 1, vm = (1 << tx->hl) - 1; const uint32_t *pal = tx->pal;
        int y = ty0 < ya ? ya : ty0, ye = ty1 > yb ? yb : ty1;
        for (; y < ye; y++) {
            const float yc = y + 0.5f; if (yc < a->sy || yc >= c->sy) continue; const float dy = yc - a->sy, xl = a->sx + dy * sl, xs = yc < b->sy ? a->sx + dy * s1 : b->sx + (yc - b->sy) * s2; float lo = leftlong ? xl : xs, hi = leftlong ? xs : xl; if (lo > hi) { float q = lo; lo = hi; hi = q; }
            if (hi <= 0 || lo >= 128) continue; int x = lo <= 0 ? 0 : (int)(lo + 0.5f), xe = hi >= 128 ? 128 : (int)(hi + 0.5f); if (x >= xe) continue;
            const float dx = x + 0.5f - a->sx; float iz = a->iz + izx * dx + izy * dy, u = a->u + ux * dx + uy * dy, v = a->v + vx * dx + vy * dy, l = a->l + lx * dx + ly * dy; uint16_t *row = fb + y * 128, *dr = dep + y * 128;
            if (t->tex == TX_JAM || t->tex == TX_INK) {           /* a spill: a small picture laid on the road, partly see-through */
                const uint8_t *pic = t->tex == TX_JAM ? SPOT_JAM : SPOT_INK, *K = t->tex == TX_JAM ? SPOT_K_JAM : SPOT_K_INK; const uint16_t *C = t->tex == TX_JAM ? t->lift == 12 ? SPOT_C_JAMR : SPOT_C_JAM : SPOT_C_INK;
                for (; x < xe; x++, iz += izx, u += ux, v += vx) {
                    if ((int)(iz * dk) <= dr[x]) continue; const float z = 1 / iz; const int lv = z < 9 ? 0 : z < 19 ? 1 : 2, W = 48 >> lv; int tu = (int)(u * z) >> lv, tv = (int)(v * z) >> lv; tu = tu < 0 ? 0 : tu >= W ? W - 1 : tu; tv = tv < 0 ? 0 : tv >= W ? W - 1 : tv;
                    const int q = tv * W + tu, c = pic[(lv == 0 ? 0 : lv == 1 ? 1152 : 1440) + (q >> 1)] >> (q & 1) * 4 & 15; const uint32_t k = K[c]; if (!k) continue; const uint32_t p = (SPLAY(row[x]) * (32 - k) + SPLAY(C[c]) * k) >> 5 & 0x07E0F81Fu; row[x] = (uint16_t)(p | p >> 16);
                }
                continue;
            }
            if (over) {
                const int k = (int)(a->l / a->iz); for (; x < xe; x++, iz += izx) { const int d = (int)(iz * dk); if (d <= dr[x]) continue; uint32_t p = SPLAY(row[x]); if (t->tex == TX_MARK) p = p * (uint32_t)k >> 5 & 0x07E0F81Fu; else if (t->tex == TX_WASH) p = (p * 13 + SPLAY(MOTE_RGB565(92, 196, 208)) * 19) >> 5 & 0x07E0F81Fu; else if (t->tex == TX_STAIN) p = (p * (uint32_t)(32 - k) + (a->u > 0 ? SPLAY(MOTE_RGB565(34, 36, 98)) : SPLAY(MOTE_RGB565(158, 14, 46))) * (uint32_t)k) >> 5 & 0x07E0F81Fu; else p = (p + SPLAY(0xEF7D)) >> 1 & 0x07E0F81Fu; row[x] = (uint16_t)(p | p >> 16); }
                continue;
            }
            for (; x < xe; x++, iz += izx, u += ux, v += vx, l += lx) {
                const int d = (int)(iz * dk); if (d <= dr[x]) continue; dr[x] = (uint16_t)(mirror ? 1 : d > 65535 ? 65535 : d);
                const float z = 1 / iz; int zi = (int)z; if (zi > 255) zi = 255; const int lev = tx->pick[zi], us = tx->us[lev], tu = ((int)(u * z + 131072.0f) & um) >> us, tv = ((int)(v * z + 131072.0f) & vm) >> tx->vs[lev];
                uint32_t p = pal[tx->lv[lev][tv << (wl - us) | tu]]; const int hk = s_hazek[zi]; int li = (int)(l * z); li = (li > 32 ? 32 : li < 0 ? 0 : li) * hk >> 5; p = (p * (uint32_t)li + s_haze[zi]) >> 5 & 0x07E0F81Fu; row[x] = (uint16_t)(p | p >> 16);
#ifdef GAPSCAN
                if (s_gback[n] && g_gap) row[x] = 0xF81F; g_ids[y * 128 + x] = (uint8_t)(t->tex + 1 + 16 * GMIN(s_gsrcs[n], 15));
#endif
            }
        }
    }
}
