/* MotoKart 2: the sky and the far country, painted once into a strip that goes all the way round (sky_make, when a circuit is chosen) and shown by the way the
 * camera looks. One byte a dot: 0..31 how much cloud over the sky's own colour at that height; above that a colour of the country's palette. */
#define SKW 720                                                   /* half a degree a dot, as on the screen */
#define SKH 56
/* It is painted dot by dot in the ground's list of corners (idle while a circuit loads), then kept as stretches of one colour: a third of the room, every dot the same. */
#define SKRUNS 7000                                               /* the fullest sky, the Great Library's, has 6484 */
static uint8_t *s_sky, *s_skrun; static uint16_t s_skat[SKH + 1]; static uint16_t s_skpal[256], s_skrow[SKH][32]; static int s_skx[128]; static float s_skh;
#define FAR_LIT 32                                                /* materials: 16 steps of haze each, 0 nearest the ground */
#define FAR_DIM 48
#define SNOW_LIT 64
#define SNOW_DIM 80
#define NEAR_LIT 96
#define NEAR_DIM 112
enum { CL_HEAPS, CL_STREAKS, CL_STARS, CL_SMOKE, CL_NONE }; enum { FR_PEAKS, FR_MESAS, FR_SNOW, FR_ISLES, FR_CONES, FR_CITY, FR_FOREST, FR_CRATERS, FR_NONE, FR_SHELVES, FR_WORKS };
static uint32_t s_skr; static float srnd(void) { s_skr = s_skr * 1664525u + 1013904223u; return (s_skr >> 8 & 0xFFFF) * (1 / 65536.0f); }
static void sky_dot(int x, int h, uint8_t c) { if (h >= 0 && h < SKH) s_sky[(SKH - 1 - h) * SKW + ((x % SKW) + SKW) % SKW] = c; }     /* h: height over the skyline */
static uint8_t sky_mat(int m, int h, int top) { int s = h * 15 / (top > 0 ? top : 1); return (uint8_t)(m + (s > 15 ? 15 : s)); }
static void sky_pal(int m, Col c, Col hz, float a, float b) { for (int i = 0; i < 16; i++) s_skpal[m + i] = col_pack(col_mix(c, hz, a + (b - a) * i / 15.0f)); }
static void peak(int cx, int h, int w, int seed, int snow) {      /* a mountain: a lit side and a shaded side meeting in a crooked ridge */
    for (int y = 0; y < h; y++) {
        float t = 1 - (float)y / h; float n = noise2(y * 0.23f, seed, 64, 512, 31) - 0.5f, n2 = noise2(y * 0.5f, seed + 9, 64, 512, 32) - 0.5f; int l = cx - (int)(w * t * (0.92f + 0.3f * n)) , r = cx + (int)(w * t * (0.95f + 0.3f * n2)), m = cx + (int)((n * 0.55f + 0.12f) * w * t);
        for (int x = l; x <= r; x++) {
            int lit = x < m; float sp = noise2(x * 0.35f, seed + 3, 512, 512, 33); int spur = lit ? (x - l) < (m - l) * 0.45f * sp : (x - m) < (r - m) * 0.4f * sp;      /* smaller spurs catch or lose the light */
            lit ^= spur && y < h * 0.7f; int sn = snow && y > h * (0.60f - 0.02f * snow) + 5 * (sp - 0.5f) + ((x & 3) == 1);
            sky_dot(x, y, sky_mat(sn ? lit ? SNOW_LIT : SNOW_DIM : lit ? FAR_LIT : FAR_DIM, y, 26));
        }
    }
}
static void mesa(int cx, int h, int w, int seed) {                /* a table mountain: a cliff in layers over a skirt of fallen rock */
    int sk = h * 2 / 5;
    for (int y = 0; y < h; y++) {
        int e = y < sk ? (sk - y) * 3 / 2 : 0; int l = cx - w - e + (int)(noise2(y * 0.4f, seed, 64, 512, 34) * 3), r = cx + w + e - (int)(noise2(y * 0.4f, seed + 5, 64, 512, 35) * 3);
        for (int x = l; x <= r; x++) {
            int lit = x < cx + w / 3 + (int)(4 * noise2(y * 0.3f, seed + 7, 64, 512, 36)); int groove = y >= sk && noise2(x * 0.45f, seed + 2, 512, 512, 37) > 0.68f; if (groove) lit = 0;
            int layer = y >= sk && ((y - sk) % 5 == 4 || y == h - 1); sky_dot(x, y, sky_mat(layer ? lit ? SNOW_LIT : SNOW_DIM : lit ? FAR_LIT : FAR_DIM, y, 26));
        }
    }
}
static void cloud(int cx, int base, int w, int hgt) {             /* round heaps on a flat base, lit from above */
    static int8_t top[200], low[200]; if (w > 98) w = 98; memset(top, 0, sizeof top); int n = 3 + w / 7;
    for (int k = 0; k < n; k++) {
        float u = (k + 0.5f) / n * 2 - 1; int px = (int)(u * w * 0.82f) + w, r = (int)(hgt * (1 - u * u * 0.75f) * (0.55f + 0.45f * srnd())); if (r < 2) r = 2;
        for (int x = -r * 5 / 4; x <= r * 5 / 4; x++) { int q = px + x; if (q < 0 || q >= 200) continue; float a = 1 - x * x / (r * r * 1.5625f); int h = a > 0 ? (int)(r * sqrtf(a) + 0.5f) : 0; if (h > top[q]) top[q] = (int8_t)h; }
    }
    for (int x = 0; x < 200; x++) low[x] = top[x];
    for (int x = 0; x < 2 * w && x < 200; x++) for (int y = 0; y < top[x]; y++) { int edge = top[x] - y, a = edge <= 2 ? 31 : edge <= 5 ? 28 : y < 2 ? 17 : 23; if (y * 3 < low[x]) a -= 3; sky_dot(cx - w + x, base + y, (uint8_t)a); }
}
static void streak(int cx, int y, int w, int a) { for (int j = 0; j < 2; j++) for (int x = -w; x <= w; x++) { float t = 1 - fabsf((float)x / w); int k = (int)(a * fminf(1, t * 2.2f)); if (j) k = k * (x > -w / 3 && x < w / 2) / 2; if (k > 0) sky_dot(cx + x, y + j, (uint8_t)k); } }
static void city(int cx, int h, int w, int seed) { for (int y = 0; y < h; y++) for (int x = cx - w; x <= cx + w; x++) { int d = x - cx + w, on = d % 3 == 1 && y % 3 == 1 && y < h - 2 && y > 3 && (hash2(d / 3, y / 3, seed) & 3) < (uint32_t)(g_map->night ? 2 : 1); sky_dot(x, y, sky_mat(on ? SNOW_LIT : d < w ? FAR_LIT : FAR_DIM, on ? 0 : y, 30)); } if (h > 20) for (int y = h; y < h + 5; y++) sky_dot(cx, y, sky_mat(FAR_DIM, y, 30)); }
static void isle(int cx, int h, int w, int seed) { for (int x = -w; x <= w; x++) { float t = 1 - fabsf((float)x / w); int H = (int)(h * powf(t, .55f) * (.72f + .5f * noise2(x * .16f, seed, 64, 512, 81))); int nxh = (int)(h * powf(fmaxf(0, 1 - fabsf((float)(x + 2) / w)), .55f) * (.72f + .5f * noise2((x + 2) * .16f, seed, 64, 512, 81))); for (int y = 0; y < H; y++) sky_dot(cx + x, y, y < 1 ? sky_mat(SNOW_LIT, 0, 16) : sky_mat(nxh <= H - 1 ? NEAR_LIT : NEAR_DIM, y, 16)); } }
static void fold(float n, int seed, int lo, int hi, int lit, int dim, float tuft) {      /* one line of low hills or trees all the way round */
    for (int x = 0; x < SKW; x++) { float a = x * (1.0f / SKW), f = noise2(a * n, seed, (int)n, 512, 51), g = noise2(a * n + .05f, seed, (int)n, 512, 51); int h = lo + (int)((hi - lo) * f + tuft * noise2(a * 120, seed, 120, 512, 42)); for (int y = 0; y < h; y++) sky_dot(x, y, sky_mat(tuft > 0 ? noise2(a * 180, y * .6f, 180, 64, 43) > .45f + (h - y < 2 ? -.3f : 0) ? lit : dim : g > f ? lit : dim, y, hi)); }
}
static SMALL void sky_make(void) {
    typedef char corners_hold_the_sky[sizeof s_gv >= SKW * SKH ? 1 : -1]; (void)sizeof(corners_hold_the_sky); s_sky = (uint8_t *)s_gv; s_ngv = s_ngt = 0; if (!s_skrun) s_skrun = mote->alloc(SKRUNS * 2); if (!s_skrun) { mote->log("motokart2: no room for the sky"); return; }
    const Map *m = g_map; memset(s_sky, 0, SKW * SKH); s_skr = 0x51u + (uint32_t)(m - MAPS) * 977u; Col top = rgb3(m->sky), hz = rgb3(m->hz), cl = m->night && m->cloud != CL_SMOKE ? col3(250, 246, 255) : m->cloud == CL_SMOKE ? col_mix(rgb3(m->farc[1]), col3(24, 18, 26), .3f) : m->cloud == CL_STREAKS ? col_mix(col3(255, 255, 255), hz, .2f) : col3(255, 255, 255);
    for (int y = 0; y < SKH; y++) { float t = 1 - (float)(SKH - 1 - y) / (SKH - 1); Col c = col_mix(top, hz, powf(t, 1.5f)); for (int a = 0; a < 32; a++) s_skrow[y][a] = col_pack(col_mix(c, cl, a / 31.0f)); }
    if (m->cloud == CL_HEAPS) for (int k = 0; k < 9; k++) cloud(k * 80 + (int)(srnd() * 34), 26 + (int)(srnd() * 14), 18 + (int)(srnd() * 22), 5 + (int)(srnd() * 5));
    else if (m->cloud == CL_STREAKS) for (int k = 0; k < 11; k++) streak((int)(srnd() * SKW), 24 + (int)(srnd() * 25), 22 + (int)(srnd() * 46), 12 + (int)(srnd() * 13));
    else if (m->cloud == CL_STARS) for (int k = 0; k < 190; k++) { int x = (int)(srnd() * SKW), y = 12 + (int)(srnd() * 44); uint8_t b = (uint8_t)(12 + srnd() * srnd() * 19); sky_dot(x, y, b); if (b > 26) { sky_dot(x + 1, y, 12); sky_dot(x - 1, y, 12); sky_dot(x, y + 1, 12); sky_dot(x, y - 1, 12); } }
    else if (m->cloud == CL_SMOKE) for (int k = 0; k < 13; k++) { int cx = k * 56 + (int)(srnd() * 30), w = 34 + (int)(srnd() * 40), y0 = 26 + (int)(srnd() * 22); for (int y = -7; y <= 7; y++) for (int x = -w; x <= w; x++) { float u = (float)x / w, v = y / 7.0f, d = 1 - u * u - v * v; d *= .6f + .8f * noise2(x * .07f + 40, y * .22f + 40, 512, 64, 90 + k); if (d > .12f) { int a = (int)(fminf(1, d * 1.5f) * 22), p = s_sky[(SKH - 1 - (y0 + y < 0 ? 0 : y0 + y > SKH - 1 ? SKH - 1 : y0 + y)) * SKW + ((cx + x) % SKW + SKW) % SKW]; if (a > p) sky_dot(cx + x, y0 + y, (uint8_t)a); } } }
    if (m->props == PR_MOON) for (int y = -9; y <= 9; y++) for (int x = -9; x <= 9; x++) if (x * x + y * y <= 85) sky_dot(300 + x, 34 + y, (uint8_t)(x * 2 + y > 7 ? 5 : noise2(x * .3f + 9, y * .3f + 9, 64, 64, 95) > .5f ? 25 : 15));
    if (m->props == PR_LANTERN || m->props == PR_RIDGE) for (int y = -6; y <= 6; y++) for (int x = -6; x <= 6; x++) if (x * x + y * y <= 38 && (m->props == PR_RIDGE ? 0 : (x - 3) * (x - 3) + (y - 2) * (y - 2) > 24)) sky_dot(250 + x, 40 + y, 31);
    sky_pal(FAR_LIT, rgb3(m->farc[0]), hz, .58f, .14f); sky_pal(FAR_DIM, rgb3(m->farc[1]), hz, .58f, .13f); sky_pal(SNOW_LIT, rgb3(m->farc[2]), hz, m->night ? .10f : .4f, 0); sky_pal(SNOW_DIM, col_mix(rgb3(m->farc[2]), rgb3(m->farc[1]), .5f), hz, .4f, .04f); sky_pal(NEAR_LIT, rgb3(m->farc[3]), hz, .44f, .18f); sky_pal(NEAR_DIM, rgb3(m->farc[4]), hz, .44f, .18f);
    switch (m->far) {
    case FR_PEAKS: for (int k = 0; k < 17; k++) { int h = 9 + (int)(srnd() * srnd() * 22); peak(k * 43 + (int)(srnd() * 22), h, (int)(h * (1.3f + srnd() * 0.5f)), k * 7 + 40, h > 16); } fold(9, 1, 3, 9, NEAR_LIT, NEAR_DIM, 2.4f); break;
    case FR_MESAS: for (int k = 0; k < 15; k++) { int h = 8 + (int)(srnd() * 17); if (srnd() < 0.7f) mesa(k * 48 + (int)(srnd() * 26), h, 5 + (int)(srnd() * 17), k * 11 + 60); else peak(k * 48 + (int)(srnd() * 26), h, h * 3 / 2, k * 7 + 90, 0); } fold(10, 2, 2, 8, NEAR_LIT, NEAR_DIM, 0); break;
    case FR_SNOW: for (int k = 0; k < 16; k++) { int h = 12 + (int)(srnd() * 25); peak(k * 45 + (int)(srnd() * 22), h, (int)(h * (0.95f + srnd() * 0.45f)), k * 7 + 140, 8); } fold(12, 3, 2, 9, NEAR_LIT, NEAR_DIM, 0); break;
    case FR_ISLES: for (int k = 0; k < 6; k++) { int cx = k * 120 + (int)(srnd() * 60); isle(cx, 5 + (int)(srnd() * 9), 22 + (int)(srnd() * 26), k * 5 + 3); if (srnd() < .6f) isle(cx + 34, 3 + (int)(srnd() * 4), 14, k * 5 + 5); } break;
    case FR_CONES: for (int k = 0; k < 6; k++) { int cx = k * 120 + (int)(srnd() * 50), h = 12 + (int)(srnd() * 16), w = (int)(h * 1.9f), c = 3 + h / 8; for (int x = -w; x <= w; x++) { float t = 1 - fabsf((float)x / w); int H = (int)(h * t * t * .55f + h * t * .6f); if (abs(x) < c) H = (int)(h * .93f) - (abs(x) < c - 1); for (int y = 0; y < H; y++) { int fl = abs(x + (int)(3 * sinf(y * .35f + k))) < 1 && y > h / 3 && (k & 1); sky_dot(cx + x, y, sky_mat(fl || (abs(x) < c - 1 && y >= H - 1) ? SNOW_LIT : x < -1 ? FAR_LIT : FAR_DIM, fl ? 9 : y, 26)); } } } break;
    case FR_CITY: for (int k = 0; k < 46; k++) city(k * 16 + (int)(srnd() * 9), 7 + (int)(srnd() * srnd() * 26), 3 + (int)(srnd() * 5), k * 3 + 7); fold(20, 4, 3, 7, NEAR_LIT, NEAR_DIM, 0); break;
    case FR_FOREST: fold(14, 5, 8, 17, FAR_LIT, FAR_DIM, 3); fold(18, 6, 4, 10, NEAR_LIT, NEAR_DIM, 3.5f); break;
    case FR_CRATERS: for (int k = 0; k < 10; k++) { int cx = k * 72 + (int)(srnd() * 30), h = 4 + (int)(srnd() * 9), w = 18 + (int)(srnd() * 24); for (int x = -w; x <= w; x++) { float t = (float)abs(x) / w; int H = (int)(h * (t < .45f ? .8f - .1f * (x & 1) : 1.35f * (1 - t) / .55f)); if (H > h) H = h; for (int y = 0; y < H; y++) sky_dot(cx + x, y, sky_mat(x < 0 ? FAR_LIT : FAR_DIM, y, 14)); } } fold(16, 7, 1, 4, NEAR_LIT, NEAR_DIM, 0); break;
    case FR_SHELVES: for (int k = 0; k < 10; k++) for (int y = 0; y < 44; y++) for (int x = 0; x < 66; x++) { int s = y % 11, b = x / 3; sky_dot(k * 72 + x, y, sky_mat(x < 2 || x > 63 || s == 0 ? FAR_LIT : s > 8 - (int)(hash2(b, y / 11, k) & 1) * 2 ? FAR_DIM : (hash2(b, y / 11, k + 40) & 3) == 0 ? SNOW_LIT : (hash2(b, y / 11, k + 40) & 3) == 1 ? NEAR_LIT : (hash2(b, y / 11, k + 40) & 3) == 2 ? FAR_LIT : NEAR_DIM, 6, 14)); } break;
    case FR_WORKS: for (int k = 0; k < 12; k++) for (int y = 0; y < 46; y++) { const int R = 11 + (int)(hash2(k, 1, 91) % 11), cy = 14 + (int)(hash2(k, 2, 91) % 16), n = R / 2 + 3; for (int x = -R - 3; x <= R + 3; x++) {      /* cogs behind cogs on the far wall */
        const float dx = x + .5f, dy = y - cy + .5f, d = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx) * n / TPI; if (d > R + ((a - floorf(a)) < .5f ? 3 : 0)) continue; const float q = atan2f(dy, dx) * 5 / TPI; if (d > R * .36f && d < R * .74f && q - floorf(q) > .22f) continue;
        sky_dot(k * 60 + x + 720, y, sky_mat(d < 2.2f ? SNOW_LIT : (k & 1) ? (dy > 0 ? NEAR_LIT : NEAR_DIM) : (dy > 0 ? FAR_LIT : FAR_DIM), 6, 14)); } } break;
    default: break; }
    int n = 0; for (int y = 0; y < SKH; y++) {                    /* pairs of length and colour */
        const uint8_t *s = s_sky + y * SKW; s_skat[y] = (uint16_t)n; for (int x = 0; x < SKW;) { int l = 1; while (l < 255 && x + l < SKW && s[x + l] == s[x]) l++; if (n < SKRUNS - (SKH - y) * 3) { s_skrun[n * 2] = (uint8_t)l; s_skrun[n * 2 + 1] = s[x]; n++; } else s_skrun[n * 2 - 2] = (uint8_t)(s_skrun[n * 2 - 2] + l > 255 ? 255 : s_skrun[n * 2 - 2] + l); x += l; }
    } s_skat[SKH] = (uint16_t)n; s_sky = 0;
}
static void sky_begin(void) {                                     /* where the camera looks: from update, after ground_begin */
    float yaw = atan2f(s_cb.r[2].x, s_cb.r[2].z); for (int x = 0; x < 128; x++) { float a = yaw + atanf((x - 63.5f) / s_cf); int i = (int)(a * (SKW / TPI) + SKW * 4 + 0.5f); s_skx[x] = i % SKW; }
    s_skh = 64 + s_cf * s_cb.r[2].y / fmaxf(0.2f, sqrtf(s_cb.r[2].x * s_cb.r[2].x + s_cb.r[2].z * s_cb.r[2].z));      /* the row of the skyline */
}
static HOT void sky_paint(uint16_t *fb, int ya, int yb) {
    const int hr = (int)(s_skh + 0.5f);
    for (int y = ya; y < yb; y++) {
        uint16_t *row = fb + y * 128; int h = hr - 1 - y;          /* over the skyline */
        if (h < 0) h = 0;                                          /* below it (hidden by the land, but for a dot or two) */
        int r = SKH - 1 - (h < SKH ? h : SKH - 1); const uint16_t *g = s_skrow[r];
        const uint8_t *q = s_skrun + s_skat[r] * 2, *const e = s_skrun + s_skat[r + 1] * 2 - 2; int end = q[0], was = 0; uint16_t c = q[1] < 32 ? g[q[1]] : s_skpal[q[1]];
        for (int x = 0; x < 128; x++) { const int at = s_skx[x]; if (at < was) { q = s_skrun + s_skat[r] * 2; end = q[0]; c = q[1] < 32 ? g[q[1]] : s_skpal[q[1]]; } was = at; if (at >= end) { while (at >= end && q < e) { q += 2; end += q[0]; } c = q[1] < 32 ? g[q[1]] : s_skpal[q[1]]; } row[x] = c; }
    }
}
