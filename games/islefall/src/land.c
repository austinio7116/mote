/* Islefall — the island: one height table, three rings of ground, the sea, the sky, the trees. */
#include "paint.h"
const Land LAND[3] = {
    { "AUTUMN HILLS", { { "CLOCKTOWER", 10, -10, 46, 0 }, { "HARBOUR ROW", -150, -140, 40, 1 }, { "MAPLE END", -170, 30, 42, 2 }, { "PEAT FARM", 150, -130, 40, 3 }, { "HIGH LODGE", 60, 200, 32, 4 }, { "CAMP PINE", -80, 150, 34, 5 }, { "QUARRY", 180, 10, 40, 6 }, { "BARLEY FARM", 10, -165, 38, 7 }, { "LIGHTHOUSE", 190, 130, 20, 8 } },
      12, { { 0, 1 }, { 0, 2 }, { 0, 3 }, { 0, 7 }, { 0, 6 }, { 2, 5 }, { 5, 4 }, { 1, 7 }, { 7, 3 }, { 3, 6 }, { 6, 8 }, { 1, 2 } } },
    { "LAMP BAY", { { "LAMP TOWN", -92, -42, 46, 12 }, { "BOATYARD", 74, -62, 40, 1 }, { "CHAPEL END", -178, 38, 42, 2 }, { "NET SHEDS", 158, -92, 38, 9 }, { "TOP LODGE", 122, 108, 32, 4 }, { "PINE CAMP", -66, 124, 34, 5 }, { "SAWMILL", 206, 22, 38, 9 }, { "WINDMILL", 34, 66, 38, 7 }, { "WEST LIGHT", -238, -46, 20, 8 } },
      10, { { 0, 2 }, { 2, 8 }, { 0, 5 }, { 5, 7 }, { 7, 1 }, { 7, 4 }, { 1, 3 }, { 3, 6 }, { 6, 4 }, { 2, 5 } } },
    { "WHITE ROCK", { { "THE FORT", 0, 166, 48, 10 }, { "HARBOUR", 104, -134, 40, 1 }, { "VILLAS", -172, 22, 42, 2 }, { "SALT PANS", 168, 92, 40, 3 }, { "RADAR HILL", -122, -118, 34, 4 }, { "BUNKERS", -112, 122, 38, 11 }, { "CHALK PIT", 100, 196, 34, 6 }, { "VINEYARD", -16, -170, 38, 7 }, { "LIGHTHOUSE", 206, -60, 20, 8 } },
      8, { { 0, 5 }, { 5, 2 }, { 2, 4 }, { 4, 7 }, { 7, 1 }, { 1, 8 }, { 0, 6 }, { 6, 3 } } },
};
int g_land; const Look *g_look = &LOOK[0]; static int s_laid = -1;
float g_place_y[NPLACE];
enum { G_GRASS, G_AUTUMN, G_SAND, G_SNOW, G_ROCK, G_PATH, G_WHEAT, G_STONE };
static const uint8_t GC[8][3] = { { 118, 200, 72 }, { 206, 172, 70 }, { 244, 214, 142 }, { 240, 248, 255 }, { 158, 150, 150 }, { 214, 178, 122 }, { 246, 210, 90 }, { 186, 188, 196 } };
#define HC 8.0f
#define HN 81
static int16_t s_h[HN * HN];                      /* centimetres */
static uint8_t s_g[(HN - 1) * (HN - 1)];          /* what the ground is (3 bits), how light it lies (5) */
static uint8_t s_lt[HN * HN];                     /* the light at each corner */
static uint8_t s_gone[80 * 80 / 8];               /* trees and rocks taken */
static float lat(int x, int z, uint32_t s) { return (hash32((uint32_t)x * 374761393u + (uint32_t)z * 668265263u + s) & 0xFFFF) * (1.0f / 65535.0f); }
static float noise(float x, float z, uint32_t s) {
    float fx = floorf(x), fz = floorf(z); int xi = (int)fx, zi = (int)fz; fx = x - fx; fz = z - fz; fx = fx * fx * (3 - 2 * fx); fz = fz * fz * (3 - 2 * fz);
    return lerpf(lerpf(lat(xi, zi, s), lat(xi + 1, zi, s), fx), lerpf(lat(xi, zi + 1, s), lat(xi + 1, zi + 1, s), fx), fz);
}
static float smooth(float a, float b, float v) { float t = clampf((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static float hill(float x, float z, float cx, float cz, float r) { x -= cx; z -= cz; return 1 - clampf(sqrtf(x * x + z * z) / r, 0, 1); }
static float raw(float x, float z) {
    float d, m; uint32_t S = (uint32_t)g_land * 40;
    if (g_land == 1) d = sqrtf(x * x * 0.68f + z * z * 1.42f); else if (g_land == 2) d = sqrtf(x * x + z * z) * 0.98f; else d = sqrtf(x * x + z * z);
    float coast = 232 + 62 * (noise(x / 95 + 4, z / 95, 3 + S) - 0.5f) + 26 * (noise(x / 31, z / 31, 4 + S) - 0.5f), in = 1 - smooth(coast - 46, coast + 14, d);
    float h = -5 + in * 9 + in * (13 * noise(x / 70, z / 70, 5 + S) + 5 * noise(x / 26, z / 26, 6 + S) - 4);
    if (g_land == 0) {
        m = hill(x, z, 95, 95, 95); h += in * m * m * (62 + 26 * (noise(x / 22, z / 22, 7) - 0.4f));              /* the one mountain */
        h -= smooth(0, 0.8f, hill(x, z, -75, 60, 44)) * (h + 3.2f);                                                /* the lake */
    } else if (g_land == 1) {
        m = hill(x, z, 128, 92, 105); h += in * m * m * (74 + 20 * (noise(x / 24, z / 24, 47) - 0.4f)); m = hill(x, z, -190, 104, 62); h += in * m * m * 40;
        float c = 4 + 20 * sinf(z / 48), w = 30 + 12 * noise(z / 30, 3, 48) - 14 * smooth(-60, 20, z), f = 1 - smooth(w * 0.5f, w * 1.25f, fabsf(x - c)); f *= 1 - smooth(8, 34, z); h -= f * (h + 4.0f);   /* the sea reaches in to the middle */
    } else {
        float lag = 1 - smooth(58, 88, sqrtf(x * x + z * z) + 16 * (noise(x / 28, z / 28, 88) - 0.5f)), gate = x > 0 ? 1 - smooth(14, 34, fabsf(z - 14 * sinf(x / 40))) : 0; h += in * 3;
        m = hill(x, z, -128, -112, 88); h += in * m * 40; m = hill(x, z, -20, 220, 80); h += in * m * 16;
        float t = h / 7.5f, k = floorf(t); h = 7.5f * (k + smooth(0.55f, 1.0f, t - k)) + 0.8f * (t - k); if (in < 0.9f) h = fminf(h, -5 + in * 14);      /* level steps with white cliffs between them */
        h -= fmaxf(lag, gate) * (h + 3.6f);                                                                         /* the lagoon and its mouth */
    }
    return h;
}
static float roadd(float x, float z) {             /* how far from the nearest road between places */
    const uint8_t (*R)[2] = LAND[g_land].road; float best = 99;
    for (int i = 0; i < LAND[g_land].nroad; i++) {
        const Place *a = &PLACE[R[i][0]], *b = &PLACE[R[i][1]]; float ex = b->x - a->x, ez = b->z - a->z, t = clampf(((x - a->x) * ex + (z - a->z) * ez) / (ex * ex + ez * ez), 0, 1);
        { float qx = x - a->x - ex * t, qz = z - a->z - ez * t, lim = best + 14; if (qx * qx + qz * qz > lim * lim) continue; }
        float w = 14 * sinf(t * 9 + i), l = sqrtf(ex * ex + ez * ez), dx = x - a->x - ex * t + ez / l * w * sinf(t * PI), dz = z - a->z - ez * t - ex / l * w * sinf(t * PI), d = sqrtf(dx * dx + dz * dz);
        if (d < best) best = d;
    }
    return best;
}
static inline float H(int i, int j) { i = i < 0 ? 0 : i >= HN ? HN - 1 : i; j = j < 0 ? 0 : j >= HN ? HN - 1 : j; return s_h[j * HN + i] * 0.01f; }
void land_level(float x0, float z0, float x1, float z1, float y) {      /* every corner of every piece of ground that this touches; the next corners out are left, so a bank of 8 m leads up or down to it */
    for (int j = (int)floorf((z0 + WORLD) / HC + 0.01f), j1 = (int)ceilf((z1 + WORLD) / HC - 0.01f); j <= j1; j++) for (int i = (int)floorf((x0 + WORLD) / HC + 0.01f), i1 = (int)ceilf((x1 + WORLD) / HC - 0.01f); i <= i1; i++) if (i >= 0 && j >= 0 && i < HN && j < HN) s_h[j * HN + i] = (int16_t)lroundf(y * 100);
}
void land_init(void) {
    for (int k = 0; k < NPLACE; k++) { float h = raw(PLACE[k].x, PLACE[k].z); if (PLACE[k].kind == 1) h = 2.0f; if (h < 2) h = 2; if (PLACE[k].kind == 6) h = fminf(h, 5); g_place_y[k] = ypos(yof(h)); }
    for (int j = 0; j < HN; j++) for (int i = 0; i < HN; i++) {
        float x = i * HC - WORLD, z = j * HC - WORLD, h = raw(x, z);
        for (int k = 0; k < NPLACE; k++) { float dx = x - PLACE[k].x, dz = z - PLACE[k].z, d = sqrtf(dx * dx + dz * dz), r = PLACE[k].r; if (d < r * 1.75f) h = lerpf(h, g_place_y[k] - 0.02f, 1 - smooth(r + 2, r * 1.75f, d)); }
        s_h[j * HN + i] = (int16_t)lroundf(clampf(h, -8, 200) * 100);
    }
    build_sites();
    V.sun = v3(cosf(SUN_EL) * sinf(SUN_AZ), sinf(SUN_EL), cosf(SUN_EL) * cosf(SUN_AZ));
    for (int j = 0; j < HN - 1; j++) for (int i = 0; i < HN - 1; i++) {
        float x = (i + 0.5f) * HC - WORLD, z = (j + 0.5f) * HC - WORLD, h = (H(i, j) + H(i + 1, j + 1) + H(i + 1, j) + H(i, j + 1)) * 0.25f;
        Vec3 n = v3_norm(v3(H(i, j) - H(i + 1, j) + H(i, j + 1) - H(i + 1, j + 1), 2 * HC, H(i, j) - H(i, j + 1) + H(i + 1, j) - H(i + 1, j + 1)));
        float w = noise(x / 40, z / 40, 21) * 40 - 20; int t = G_GRASS;
        if (g_land == 0) { if (x < -95 + w && z > -70 && z < 110 + w) t = G_AUTUMN; if (x > 75 + w && z < -65 + w) t = G_SAND; if (z > 150 + w || h > 34) t = G_SNOW; }
        else if (g_land == 1) { if (z > 40 + w || h > 15) t = G_SNOW; } else if (h > 26) t = G_ROCK;
        if (h < 1.3f) t = G_SAND;
        if (n.y < 0.80f) t = G_ROCK;
        if (h > 1.0f && n.y > 0.86f && roadd(x, z) < 4.6f) t = G_PATH;
        for (int k = 0; k < NPLACE; k++) { float d = sqrtf((x - PLACE[k].x) * (x - PLACE[k].x) + (z - PLACE[k].z) * (z - PLACE[k].z)); if (d < PLACE[k].r) {
            int q = PLACE[k].kind; if (q <= 1 || q == 10 || q == 12) t = G_STONE; else if (q == 6) t = G_ROCK; else if (q == 7 && (x > PLACE[k].x + 6 || z < PLACE[k].z - 16)) t = G_WHEAT; } }
        float s = 0.60f + 0.46f * fmaxf(0, v3_dot(n, V.sun)) + 0.07f * (lat(i, j, 9) - 0.5f); int q = (int)(clampf(s, 0.35f, 1.03f) * 30); if (q > 31) q = 31;
        s_g[j * (HN - 1) + i] = (uint8_t)(t | q << 3);
    }
}
static void land_paint_map(void) {                 /* light at the corners, and the kind of ground every 2 m */
    for (int j = 0; j < HN; j++) for (int i = 0; i < HN; i++) { float x = i * HC - WORLD, z = j * HC - WORLD; Vec3 n = v3_norm(v3(H(i - 1, j) - H(i + 1, j), 2 * HC, H(i, j - 1) - H(i, j + 1)));
        float l = sunlight(n); l *= 0.80f + 0.36f * smooth(0.25f, 0.7f, noise(x / 48, z / 48, 61)); float dip = (H(i - 1, j) + H(i + 1, j) + H(i, j - 1) + H(i, j + 1)) * 0.25f - H(i, j); l *= clampf(1 - dip * 0.12f, 0.65f, 1.15f);
        for (int k = 1; k <= 4; k++) { float d = k * 14.0f, sx = x + V.sun.x * d, sz = z + V.sun.z * d; if (land_h(sx, sz) > H(i, j) + V.sun.y * d + 1) { l *= 0.55f; break; } }      /* behind a hill */
        s_lt[j * HN + i] = (uint8_t)(clampf(l, 0, 1) * 255); }
    for (int j = 0; j < 320; j++) for (int i = 0; i < 320; i++) { float x = (i + 0.5f) * 2 - WORLD, z = (j + 0.5f) * 2 - WORLD; int ci = i >> 2, cj = j >> 2; float h = land_h(x, z); int t; uint8_t *q_ = &g_gmap[j * 160 + (i >> 1)]; if (h < -0.2f) { *q_ = (uint8_t)(i & 1 ? (*q_ & 15) | 3 << 4 : (*q_ & 0xF0) | 3); continue; }      /* under water */
        float n1 = noise(x / 23, z / 23, 71), n2 = noise(x / 40, z / 40, 21) * 40 - 20;
        Vec3 n = v3_norm(v3(H(ci, cj) - H(ci + 1, cj) + H(ci, cj + 1) - H(ci + 1, cj + 1), 2 * HC, H(ci, cj) - H(ci, cj + 1) + H(ci + 1, cj) - H(ci + 1, cj + 1)));
        t = n1 > 0.52f ? 1 : 0;
        if (g_land == 0) { if (x < -95 + n2 && z > -70 && z < 110 + n2) t = n1 > 0.38f ? 7 : 0; if (x > 75 + n2 && z < -65 + n2) t = n1 > 0.6f ? 1 : 3; if (z > 150 + n2 || h > 34) t = n1 > 0.45f ? 4 : 1; }
        else if (g_land == 1) { if (z > 40 + n2 || h > 15) t = n1 > 0.42f ? 7 : 1; if (h > 34) t = 4; } else if (h > 26) t = n1 > 0.5f ? 4 : 1;
        if (h < 1.5f + n1) t = 3; if (n.y < 0.80f) t = 4;
        if (h > 0.9f && n.y > 0.82f && roadd(x, z) < 2.6f) t = 2;
        for (int k = 0; k < NPLACE; k++) { float d = sqrtf((x - PLACE[k].x) * (x - PLACE[k].x) + (z - PLACE[k].z) * (z - PLACE[k].z)), r = PLACE[k].r; if (d < r * 0.95f) { int q = PLACE[k].kind; if (q <= 1 || q == 10 || q == 12) t = d < r * 0.5f || roadd(x, z) < 5 || n1 > 0.5f ? 5 : 2; else if (q == 6) t = n1 > 0.5f ? 4 : 2; else if (q == 7 && (x > PLACE[k].x + 6 || z < PLACE[k].z - 16)) t = 6; else if (roadd(x, z) < 6 || (n1 > 0.55f && d < r * 0.7f)) t = 2; } }
        *q_ = (uint8_t)(i & 1 ? (*q_ & 15) | t << 4 : (*q_ & 0xF0) | t); }
}
static int s_mapc;
void land_go(int k) { if (k == s_laid) return; s_laid = g_land = k; g_look = &LOOK[k]; s_mapc = 0; land_init(); land_paint_map(); }
void land_match(void) { memset(s_gone, 0, sizeof s_gone); }
static uint16_t gcol(int i, int j) {
    if (i < 0 || j < 0 || i >= HN - 1 || j >= HN - 1) return RGB(40, 130, 200);
    int g = s_g[j * (HN - 1) + i], q = g >> 3; const uint8_t *c = GC[g & 7]; int r = c[0] * q / 30, gr = c[1] * q / 30, b = c[2] * (q + 3) / 33; return RGB(r > 255 ? 255 : r, gr > 255 ? 255 : gr, b > 255 ? 255 : b);
}
uint16_t land_mapcol(float x, float z) {
    { int a = (int)floorf((x + WORLD) * 0.5f), b = (int)floorf((z + WORLD) * 0.5f); static uint16_t C[9]; if (!s_mapc) for (int k = 0; k < 9; k++) { uint32_t p = TEX[k == 8 ? TX_SEA : TX_G0 + k].lit[TEX[k == 8 ? TX_SEA : TX_G0 + k].lv[5][0] & 15 | (TEX[k == 8 ? TX_SEA : TX_G0 + k].lv[5][2] & 1) << 4]; C[k] = (uint16_t)(p | p >> 16); s_mapc = 1; } if ((unsigned)a > 319 || (unsigned)b > 319 || land_h(x, z) < 0) return C[8]; return C[g_gmap[b * 160 + (a >> 1)] >> ((a & 1) << 2) & 7]; }
    int i = (int)floorf((x + WORLD) / HC), j = (int)floorf((z + WORLD) / HC);
    if (i < 0 || j < 0 || i >= HN - 1 || j >= HN - 1 || H(i, j) + H(i + 1, j + 1) < 0) return RGB(44, 128, 214);
    return gcol(i, j);
}
float land_light(float x, float z) { int i = (int)((x + WORLD) / HC + 0.5f), j = (int)((z + WORLD) / HC + 0.5f); return s_lt[clampf(j, 0, HN - 1) > 0 ? (int)clampf(j, 0, HN - 1) * HN + (int)clampf(i, 0, HN - 1) : 0] / 255.0f; }
float land_h(float x, float z) {
    float gx = (x + WORLD) / HC, gz = (z + WORLD) / HC, fx = floorf(gx), fz = floorf(gz); int i = (int)fx, j = (int)fz; fx = gx - fx; fz = gz - fz;
    float a = H(i, j), b = H(i + 1, j), c = H(i, j + 1), d = H(i + 1, j + 1);
    return fx > fz ? a + (b - a) * fx + (d - b) * fz : a + (d - c) * fx + (c - a) * fz;
}
float land_ray(Vec3 o, Vec3 d, float maxd) {
    float t = 0, pt = 0, step = 2.5f;
    while (t < maxd) {
        t += step; if (t > maxd) t = maxd;
        Vec3 p = v3_add(o, v3_scale(d, t)); if (p.y > 95) return maxd;
        if (p.y < land_h(p.x, p.z)) { float a = pt, b = t; for (int k = 0; k < 5; k++) { float m = (a + b) * 0.5f; Vec3 q = v3_add(o, v3_scale(d, m)); if (q.y < land_h(q.x, q.z)) b = m; else a = m; } return a; }
        pt = t; step = fminf(9, step + 0.35f);
    }
    return maxd;
}
/* ------------------------------------------------------------ the view */
View V; static float s_f; static int s_hrow; static float s_yaw;
int view_project(Vec3 w, int *sx, int *sy) { Vec3 d = v3_sub(w, V.pos); float z = v3_dot(d, V.b.r[2]); if (z < 0.3f) return 0; *sx = (int)(64 + s_f * v3_dot(d, V.b.r[0]) / z); *sy = (int)(64 - s_f * v3_dot(d, V.b.r[1]) / z); return 1; }
uint16_t view_fog(uint16_t c, float dist) { if (dist <= V.fog0) return c; if (dist >= V.fog1) return V.fog; return mix565(c, V.fog, (int)(30 * (dist - V.fog0) / (V.fog1 - V.fog0))); }
int in_view(Vec3 p, float r) { Vec3 d = v3_sub(p, V.pos); float z = v3_dot(d, V.b.r[2]); if (z < -r) return 0; float m = z * V.tanh + r * 1.5f; return fabsf(v3_dot(d, V.b.r[0])) <= m && fabsf(v3_dot(d, V.b.r[1])) <= m; }
/* cartoon light: never dark, the shadow side leaning blue */
uint16_t lit(uint16_t c, Vec3 n, float dist) {
    float k = v3_dot(n, V.sun); int s = (int)(k > 0 ? 25 + 8 * k : 25 + 6 * k); if (s > 32) s = 32;
    uint16_t o = scale565(c, s); if (k < 0.1f) o = mix565(o, RGB(70, 80, 170), 4); return view_fog(o, dist);
}
#define SEA RGB(46, 150, 226)
static void sky(uint16_t *fb, int y0, int y1) {
    for (int y = y0; y < y1; y++) {
        uint16_t *row = fb + y * 128, c;
        if (y >= s_hrow) { int t = 26 - (y - s_hrow) * 2; c = mix565(SEA, V.fog, t < 0 ? 0 : t); for (int x = 0; x < 128; x++) row[x] = c; continue; }
        int t = (s_hrow - y) * 32 / 80; if (t > 32) t = 32; c = mix565(RGB(190, 230, 252), RGB(52, 142, 240), t);
        for (int x = 0; x < 128; x++) row[x] = c;
        /* fat flat-bottomed clouds that hang still in the sky */
        int e = s_hrow - y; if (e < 8 || e > 60) continue;
        for (int x = 0; x < 128; x += 2) { float az = (x - 64) / s_f + s_yaw; float cx = az * 5.5f; int k = (int)floorf(cx); float u = cx - k - 0.5f, h = 13 + lat(k, 1, 8) * 30, w = 0.24f + 0.22f * lat(k, 2, 8);
            float up = (e - h) / (5 + 7 * lat(k, 3, 8)); if (up < 0 || fabsf(u) > w) continue; float b = (1 - (u / w) * (u / w)) * (0.75f + 0.25f * sinf(u * 34 + k)); if (up < b) row[x] = row[x + 1] = up < 0.25f ? RGB(216, 234, 250) : 0xFFFF; }
    }
}
void land_view(void) { s_f = 64.0f / V.tanh; paint_begin(); }
static float hv(int i, int j, int s, int lo, int hi, int lo2, int hi2) {     /* a ring's rim lies on the next ring's coarser edge */
    if ((i == lo || i == hi) && ((j - lo2) / s & 1)) return (H(i, j - s) + H(i, j + s)) * 0.5f;
    if ((j == lo2 || j == hi2) && ((i - lo) / s & 1)) return (H(i - s, j) + H(i + s, j)) * 0.5f;
    return H(i, j);
}
static NOINL void ring(int ci, int cj, int s, int half, int hole) {
    int lo = ci - half, hi = ci + half, lo2 = cj - half, hi2 = cj + half; float cs = s * HC;
    for (int j = lo2; j < hi2; j += s) for (int i = lo; i < hi; i += s) {
        if (hole && i >= ci - hole && i < ci + hole && j >= cj - hole && j < cj + hole) continue;
        if (i < 0 || j < 0 || i + s >= HN || j + s >= HN) continue;
        float x = i * HC - WORLD, z = j * HC - WORLD, a = hv(i, j, s, lo, hi, lo2, hi2);
        Vec3 ctr = v3(x + cs * 0.5f, fmaxf(a, 0), z + cs * 0.5f); if (!in_view(ctr, cs)) continue;
        float b = hv(i + s, j, s, lo, hi, lo2, hi2), c = hv(i + s, j + s, s, lo, hi, lo2, hi2), d = hv(i, j + s, s, lo, hi, lo2, hi2), dist = v3_len(v3_sub(ctr, V.pos));
        float mn = fminf(fminf(a, b), fminf(c, d)), mx = fmaxf(fmaxf(a, b), fmaxf(c, d));
        const float U = x * 8, Vv = z * 8, cu = cs * 8;
        if (mn < 0) { float l = clampf(0.95f + a * 0.10f, 0.45f, 0.95f); PVx w[4] = { pv(v3(x, 0, z), U, Vv, l), pv(v3(x + cs, 0, z), U + cu, Vv, l), pv(v3(x + cs, 0, z + cs), U + cu, Vv + cu, l), pv(v3(x, 0, z + cs), U, Vv + cu, l) }; paint_poly(w, 4, TX_SEA, K_SEA, 0); if (mx < -0.05f) continue; }
        #define LT(I, J) (s_lt[(J) * HN + (I)] * (1 / 255.0f))
        PVx q[4] = { pv(v3(x, a, z), U, Vv, LT(i, j)), pv(v3(x + cs, b, z), U + cu, Vv, LT(i + s, j)), pv(v3(x + cs, c, z + cs), U + cu, Vv + cu, LT(i + s, j + s)), pv(v3(x, d, z + cs), U, Vv + cu, LT(i, j + s)) };
        float ex = fabsf(b - a) + fabsf(c - d), ez = fabsf(d - a) + fabsf(c - b); if (ex + ez > 1.75f * cs && dist < 150) { int al = ex > ez; const float A[4] = { a, b, c, d }; for (int k = 0; k < 4; k++) { float t = al ? (k >= 2 ? cu : 0) : (k == 1 || k == 2 ? cu : 0); q[k].u = t; q[k].v = -A[k] * 8 + 512; } PVx t1[3] = { q[0], q[1], q[2] }, t2[3] = { q[0], q[2], q[3] }; paint_poly(t1, 3, TX_CLIFF, K_TEX, 0); paint_poly(t2, 3, TX_CLIFF, K_TEX, 0); continue; }
        PVx t1[3] = { q[0], q[1], q[2] }, t2[3] = { q[0], q[2], q[3] }; paint_poly(t1, 3, 0, K_GROUND, 0); paint_poly(t2, 3, 0, K_GROUND, 0);
    }
}
/* ------------------------------------------------------------ trees and rocks: at most one to an 8 m cell */
enum { D_OAK, D_PINE, D_PALM, D_BUSH, D_ROCK, D_CACTUS };
typedef struct { float x, z, s; uint8_t kind, tint; } Deco;
int g_cdeco, g_cray, g_csee;
static int deco_at(int i, int j, Deco *d) { g_cdeco++;
    if (i < 1 || j < 1 || i >= 79 || j >= 79) return 0;
    int c = j * 80 + i; if (s_gone[c >> 3] >> (c & 7) & 1) return 0;
    uint32_t h = hash32((uint32_t)c * 2654435761u + 77); int g = s_g[c] & 7;
    float x = (i + 0.15f + (h & 255) * 0.7f / 255) * HC - WORLD, z = (j + 0.15f + (h >> 8 & 255) * 0.7f / 255) * HC - WORLD;
    if ((h >> 16 & 255) > 200) return 0;                    /* (most empty cells answered before any noise is worked out) */
    float f = noise(x / 55, z / 55, 31), p = g == G_GRASS || g == G_AUTUMN ? 0.16f + smooth(0.45f, 0.7f, f) * 0.62f : g == G_SNOW ? 0.12f + smooth(0.4f, 0.7f, f) * 0.5f : g == G_SAND ? 0.13f : g == G_ROCK ? 0.2f : 0; if (g_land == 2 && p > 0) p += 0.10f;      /* more to hide behind where it is open */
    if ((h >> 16 & 255) > p * 255 || H(i, j) < 0.7f || H(i + 1, j + 1) < 0.7f) return 0;
    for (int k = 0; k < NPLACE; k++) { float dx = x - PLACE[k].x, dz = z - PLACE[k].z, r = PLACE[k].r * (PLACE[k].kind == 5 ? 0.55f : PLACE[k].kind == 6 ? 0.5f : 0.95f); if (dx * dx + dz * dz < r * r) return 0; }
    uint32_t q = hash32(h); int k = q & 7;
    d->x = x; d->z = z; d->s = 0.85f + (q >> 8 & 255) / 255.0f * 0.45f; d->tint = (uint8_t)(q >> 16 & 3);
    d->kind = (uint8_t)(g == G_ROCK || (g_land == 2 && k == 3) ? D_ROCK : g == G_SNOW ? (k < 7 ? D_PINE : D_ROCK) : g == G_SAND ? (x > 60 && z < -50 ? (k < 5 ? D_CACTUS : D_ROCK) : k < 6 ? D_PALM : D_ROCK) : g_land == 1 ? (k < 5 ? D_PINE : k < 6 ? D_OAK : D_BUSH) : z > 80 ? (k < 5 ? D_PINE : k < 7 ? D_OAK : D_BUSH) : k < 4 ? D_OAK : k < 6 ? D_BUSH : k < 7 ? D_PINE : D_ROCK);
    return 1;
}
static NOINL void deco_draw(const Deco *d, int cell, float dist, int shadow) {
    int g = s_g[cell] & 7; float s = d->s, y = land_h(d->x, d->z); Vec3 p = v3(d->x, y - 0.12f, d->z); int ci = (int)((d->x + WORLD) / HC + 0.5f), cj = (int)((d->z + WORLD) / HC + 0.5f); float l = clampf(0.62f + 0.5f * s_lt[cj * HN + ci] / 255.0f, 0, 1), w = 0, h = 0, rs = 0; int t = 0;
    switch (d->kind) { case D_OAK: t = g == G_AUTUMN ? (d->tint & 1 ? TX_T0 : TX_T3) : d->tint == 0 ? TX_T0 : d->tint == 1 ? TX_T3 : TX_T4; w = 7.6f; h = 7.8f; rs = 2.7f; break; case D_PINE: t = TX_T1; w = 6.6f; h = 9.2f; rs = 1.9f; break; case D_PALM: case D_CACTUS: t = TX_T2; w = 5.6f; h = 6.0f; rs = 0.7f; break; case D_BUSH: t = TX_BUSH; w = 3.2f; h = 3.0f; rs = 1.1f; break;
    default: if (shadow) { rs = 1.2f; h = 1.6f; break; } { Mat3 b = yaw_frame(d->x * 3.1f); Ring r[4] = { { 0, 1.45f * s, 1.15f * s, 0, 0 }, { 0.7f * s, 1.30f * s, 1.0f * s, 0.1f, 0 }, { 1.3f * s, 0.8f * s, 0.7f * s, 0.25f, 0.1f }, { 1.6f * s, 0, 0, 0.2f, 0 } }; loft(p, &b, r, dist > 60 ? 3 : 4, dist > 40 ? 5 : 7, TX_CLIFF, 0, 64, 8, 40, 1.05f); rs = 1.2f; } }
    if (!shadow) { if (w > 0) paint_card(p, w * s, h * s, t, l); return; }
    if (dist < 70) { float c = V.sun.y < 0.12f ? 0.12f : V.sun.y, L = h * 0.62f * s * sqrtf(1 - c * c) / c; if (L > 11) L = 11; Vec3 a = v3_norm(v3(-V.sun.x, 0, -V.sun.z)), e = v3(a.z, 0, -a.x), q[8]; for (int k = 0; k < 8; k++) { float an = k * PI / 4; Vec3 o = v3_add(p, v3_add(v3_scale(a, L + cosf(an) * (rs * s + L * 0.35f)), v3_scale(e, sinf(an) * rs * s))); o.y = land_h(o.x, o.z) + 0.05f; q[k] = o; } paint_shadow(q, 8);
        if (h > 5) { Vec3 q2[4]; for (int k = 0; k < 4; k++) { Vec3 o = v3_add(p, v3_add(v3_scale(a, k == 1 || k == 2 ? L : 0), v3_scale(e, k < 2 ? -0.22f : 0.22f))); o.y = land_h(o.x, o.z) + 0.05f; q2[k] = o; } paint_shadow(q2, 4); } }
}
static float deco_rad(int kind) { return kind == D_ROCK ? 1.25f : kind == D_BUSH ? 0 : 0.45f; }
void deco_push(Vec3 *p, float r) {
    int ci = (int)floorf((p->x + WORLD) / HC), cj = (int)floorf((p->z + WORLD) / HC);
    for (int j = cj - 1; j <= cj + 1; j++) for (int i = ci - 1; i <= ci + 1; i++) { Deco d; if (!deco_at(i, j, &d)) continue; float R = deco_rad(d.kind) * d.s; if (R <= 0) continue; R += r;
        float dx = p->x - d.x, dz = p->z - d.z, q = dx * dx + dz * dz; if (q < R * R && q > 1e-5f && p->y < land_h(d.x, d.z) + 3) { q = sqrtf(q); p->x += dx / q * (R - q); p->z += dz / q * (R - q); } }
}
int deco_near(Vec3 p, float r, Vec3 *at_, int *cell, int *kind) {
    int ci = (int)floorf((p.x + WORLD) / HC), cj = (int)floorf((p.z + WORLD) / HC), got = 0; float bd = r;
    for (int j = cj - 1; j <= cj + 1; j++) for (int i = ci - 1; i <= ci + 1; i++) { Deco d; if (!deco_at(i, j, &d) || d.kind == D_BUSH) continue; float dx = d.x - p.x, dz = d.z - p.z, q = sqrtf(dx * dx + dz * dz) - deco_rad(d.kind) * d.s; if (q < bd) { bd = q; got = 1; *cell = j * 80 + i; *kind = d.kind; *at_ = v3(d.x, land_h(d.x, d.z) + 1, d.z); } }
    return got;
}
int deco_hit(int cell, int kind) {                 /* a few swings fell a tree, a rock takes longer */
    static int last = -1; static int n; if (cell != last) { last = cell; n = 0; }
    if (++n >= (kind == D_ROCK ? 6 : 4)) { s_gone[cell >> 3] |= (uint8_t)(1 << (cell & 7)); n = 0; return kind == D_ROCK ? 30 : 25; }
    return kind == D_ROCK ? 12 : 10;
}
void deco_clear(float x, float z, float r) {       /* make room for a building */
    int ci = (int)floorf((x + WORLD) / HC), cj = (int)floorf((z + WORLD) / HC); for (int j = cj - 1; j <= cj + 1; j++) for (int i = ci - 1; i <= ci + 1; i++) { Deco d; if (deco_at(i, j, &d) && fabsf(d.x - x) < r && fabsf(d.z - z) < r) { int c = j * 80 + i; s_gone[c >> 3] |= (uint8_t)(1 << (c & 7)); } }
}
void deco_room(float x0, float z0, float x1, float z1) {      /* no tree or rock in a house or against its walls */
    for (int j = (int)floorf((z0 - 3 + WORLD) / HC); j <= (int)floorf((z1 + 3 + WORLD) / HC); j++) for (int i = (int)floorf((x0 - 3 + WORLD) / HC); i <= (int)floorf((x1 + 3 + WORLD) / HC); i++) { Deco d; if (deco_at(i, j, &d) && d.x > x0 - 2.8f && d.x < x1 + 2.8f && d.z > z0 - 2.8f && d.z < z1 + 2.8f) { int c = j * 80 + i; s_gone[c >> 3] |= (uint8_t)(1 << (c & 7)); } }
}
int deco_blocks(Vec3 o, Vec3 dir, float maxd) {    /* a trunk or a boulder in the line of fire */
    int last = -1;
    for (float t = 1; t < maxd; t += 4) { Vec3 p = v3_add(o, v3_scale(dir, t)); int i = (int)floorf((p.x + WORLD) / HC), j = (int)floorf((p.z + WORLD) / HC); if (j * 80 + i == last) continue; last = j * 80 + i;
        Deco d; if (!deco_at(i, j, &d)) continue; float R = deco_rad(d.kind) * d.s * 0.8f; if (R <= 0) continue; float tt = (d.x - o.x) * dir.x + (d.z - o.z) * dir.z; if (tt < 0.5f || tt > maxd) continue;
        float y = o.y + dir.y * tt, g = land_h(d.x, d.z); if (y > g + (d.kind == D_ROCK ? 1.6f : 5)) continue; float dx = o.x + dir.x * tt - d.x, dz = o.z + dir.z * tt - d.z; if (dx * dx + dz * dz < R * R) return 1; }
    return 0;
}
/* what each island is known by, seen from far off */
static NOINL void marks_draw(void) {
    for (int k = 0; k < NPLACE; k++) { const Place *P = &PLACE[k]; float cx = cellpos(cellof(P->x)), cz = cellpos(cellof(P->z)), y = ypos(yof(g_place_y[k])); Vec3 c = v3(cx, y, cz); if (!in_view(v3_add(c, v3(0, 10, 0)), 22) || dist2d(c, V.pos) > 420) continue; Mat3 I = m3_identity();
        if (P->kind == 0 || P->kind == 12) for (int f = 0; f < 4; f++) { Mat3 F = yaw_frame(f * PI / 2); Vec3 o = v3_add(c, v3(0, 5 * STOREY - 1.6f, 0)); box(o, &F, -1.1f, 1.1f, -1.1f, 1.1f, 4.02f, 4.10f, TX_SW, 4, 1, 1.1f); box(o, &F, -0.12f, 0.12f, 0, 0.9f, 4.1f, 4.16f, TX_SW, 5, 1, 1); box(o, &F, 0, 0.62f, -0.12f, 0.12f, 4.1f, 4.16f, TX_SW, 5, 1, 1); }
        if (P->kind == 7 && g_land == 1) { Vec3 h = v3_add(c, v3(8, 3 * STOREY - 1.0f, -4.7f)); float a = g_time * 0.55f; Mat3 F = yaw_frame(PI); box(h, &F, -0.35f, 0.35f, -0.35f, 0.35f, -0.9f, 0.5f, TX_SW, 6, 0, 1); for (int s = 0; s < 4; s++) { Mat3 R = roll_frame(F, a + s * PI / 2); box(h, &R, -0.13f, 0.13f, 0, 7.4f, 0.30f, 0.42f, TX_SW, 6, 0, 1); box(h, &R, 0.13f, 1.35f, 1.3f, 7.2f, 0.34f, 0.38f, TX_SW, 4, 1, 1.05f); } }
        if (P->kind == 4 && g_land == 2) { Vec3 h = v3_add(c, v3(-2, 2 * STOREY + 0.4f, 0)); Mat3 F = yaw_frame(g_time * 0.35f), T = pitch_frame(F, 0.42f); box(h, &I, -0.5f, 0.5f, 0, 3.2f, -0.5f, 0.5f, TX_SW, 2, 0, 1); Vec3 o = v3_add(h, v3(0, 4.0f, 0)); Mat3 D; D.r[0] = T.r[0]; D.r[1] = T.r[2]; D.r[2] = v3_scale(T.r[1], -1); static const Ring DI[3] = { { 1.3f, 3.6f, 3.6f, 0, 0 }, { 0.3f, 2.0f, 2.0f, 0, 0 }, { 0, 0.2f, 0.2f, 0, 0 } }; loft(o, &D, DI, 3, 10, TX_SW, 34, 38, 10, 14, 1.1f); static const Ring DB[3] = { { 0, 0.2f, 0.2f, 0, 0 }, { 0.3f, 1.95f, 1.95f, 0, 0 }, { 1.28f, 3.5f, 3.5f, 0, 0 } }; loft(o, &D, DB, 3, 10, TX_SW, 18, 22, 2, 6, 0.9f); box(o, &T, -0.09f, 0.09f, -0.09f, 0.09f, 0.2f, 2.4f, TX_SW, 0, 0, 1); }
        if (P->kind == 8) { Vec3 h = v3_add(c, v3(0, 5 * STOREY + 0.2f, 0)); static const Ring L[4] = { { 0, 1.5f, 1.5f, 0, 0 }, { 1.7f, 1.4f, 1.4f, 0, 0 }, { 1.8f, 1.8f, 1.8f, 0, 0 }, { 3.0f, 0, 0, 0, 0 } }; int w = g_white; g_white = 1; loft(h, &I, L, 2, 8, TX_SW, 26, 30, 10, 14, 1); g_white = w; loft(h, &I, L + 2, 2, 8, TX_SW, 50, 54, 10, 14, 1); }
    }
}
void house_shadows(void); void actor_shadows(void);
void land_draw(void) {
    int ci = (int)lroundf((V.pos.x + WORLD) / 32) * 4, cj = (int)lroundf((V.pos.z + WORLD) / 32) * 4;
    ring(ci, cj, 1, 8, 0); ring(ci, cj, 2, 20, 8); ring(ci, cj, 4, 48, 20); if (fabsf(V.pos.x) > 60 || fabsf(V.pos.z) > 60) ring(ci, cj, 8, 88, 48);
    for (int k = 0; k < 4; k++) { static const int8_t Q[4][4] = { { -1, -1, 1, -5 }, { -5, -5, -1, 5 }, { -1, 1, 1, 5 }, { 1, -5, 5, 5 } }; float x0 = Q[k][0] * WORLD, z0 = Q[k][1] * WORLD, x1 = Q[k][2] * WORLD, z1 = Q[k][3] * WORLD; if (z0 > z1) { float q = z0; z0 = z1; z1 = q; }
        for (int a = 0; a < 4; a++) { float xa = lerpf(x0, x1, (a & 1) * 0.5f), xb = lerpf(x0, x1, (a & 1) * 0.5f + 0.5f), za = lerpf(z0, z1, (a >> 1) * 0.5f), zb = lerpf(z0, z1, (a >> 1) * 0.5f + 0.5f); paint_quad(v3(xa, -0.05f, za), v3(xb, -0.05f, za), v3(xb, -0.05f, zb), v3(xa, -0.05f, zb), TX_SEA, K_SEA, 0, 0, 1, 1, 0.45f, 0.45f); } }
    marks_draw(); house_shadows(); for (int pass = 0; pass < 2; pass++) {
    int di = (int)floorf((V.pos.x + WORLD) / HC), dj = (int)floorf((V.pos.z + WORLD) / HC);
    for (int j = dj - 17; j <= dj + 17; j++) for (int i = di - 17; i <= di + 17; i++) {
        Vec3 q = v3((i + 0.5f) * HC - WORLD - V.pos.x, 0, (j + 0.5f) * HC - WORLD - V.pos.z); float z = v3_dot(q, V.b.r[2]); if (z < -10 || q.x * q.x + q.z * q.z > 132 * 132) continue; if (fabsf(v3_dot(q, V.b.r[0])) > z * V.tanh + 14) continue;
        Deco d; if (!deco_at(i, j, &d)) continue;
        { float ex = d.x - V.pos.x, ez = d.z - V.pos.z, zz = ex * V.b.r[2].x + ez * V.b.r[2].z, xx = ex * V.b.r[0].x + ez * V.b.r[0].z, me = dist2d(ME->pos, V.pos); if (me < 9 && ((zz > -2 && zz < me - 0.3f && fabsf(xx) < 2.4f) || ex * ex + ez * ez < 3.6f * 3.6f)) continue; }      /* not between you and the camera */
        float dd = sqrtf(q.x * q.x + q.z * q.z); if (pass || dd < 70) deco_draw(&d, j * 80 + i, dd, !pass);
    } }
    if (V.pos.y < land_h(V.pos.x, V.pos.z) + 14) for (int j = -7; j <= 7; j++) for (int i = -7; i <= 7; i++) {      /* tufts of grass close by */
        int a = (int)floorf((V.pos.x + WORLD) / 2.4f) + i, b = (int)floorf((V.pos.z + WORLD) / 2.4f) + j; uint32_t h = hash32((uint32_t)a * 7919u + (uint32_t)b * 104729u); if ((h & 7) > 3) continue; float x = (a + (h >> 8 & 255) / 255.0f) * 2.4f - WORLD, z = (b + (h >> 16 & 255) / 255.0f) * 2.4f - WORLD; float dx = x - V.pos.x, dz = z - V.pos.z, d2 = dx * dx + dz * dz; if (d2 > 15 * 15 || d2 < 1.2f || dx * V.b.r[2].x + dz * V.b.r[2].z < 0.5f) continue;
        int gu = (int)((x + WORLD) * 0.5f), gv = (int)((z + WORLD) * 0.5f); if ((unsigned)gu > 319 || (unsigned)gv > 319) continue; int g = g_gmap[gv * 160 + (gu >> 1)] >> ((gu & 1) << 2) & 15; if (g != 0 && g != 1 && !(g == 6)) continue; float y = land_h(x, z); if (build_inside(x, z) || build_support(v3(x, y + 0.5f, z), y + 0.5f) > y - 0.4f) continue; float sz = (g == 6 ? 0.95f : 0.45f) + (h >> 24) / 255.0f * 0.4f, k = clampf((15 - sqrtf(d2)) / 4, 0, 1);
        paint_card(v3(x, y - 0.05f, z), sz * 1.25f, sz * k, TX_TUFT, clampf(0.55f + 0.5f * s_lt[(int)((z + WORLD) / HC + 0.5f) * HN + (int)((x + WORLD) / HC + 0.5f)] / 255.0f, 0, 1)); }
}
