/* Islefall — the island: one height table, three rings of ground, the sea, the sky, the trees. */
#include "isle.h"
const Place PLACE[NPLACE] = {
    { "CLOCKTOWER",  10, -10, 46, 0 }, { "HARBOUR ROW", -150, -140, 40, 1 }, { "MAPLE END", -170, 30, 42, 2 }, { "REDSAND", 150, -130, 40, 3 },
    { "ICE LODGE", 60, 200, 32, 4 }, { "CAMP PINE", -80, 150, 34, 5 }, { "QUARRY", 180, 10, 40, 6 }, { "BARLEY FARM", 10, -165, 38, 7 }, { "LIGHTHOUSE", 190, 130, 20, 8 },
};
float g_place_y[NPLACE];
enum { G_GRASS, G_AUTUMN, G_SAND, G_SNOW, G_ROCK, G_PATH, G_WHEAT, G_STONE };
static const uint8_t GC[8][3] = { { 118, 200, 72 }, { 206, 172, 70 }, { 244, 214, 142 }, { 240, 248, 255 }, { 158, 150, 150 }, { 214, 178, 122 }, { 246, 210, 90 }, { 186, 188, 196 } };
#define HC 8.0f
#define HN 81
static int16_t s_h[HN * HN];                      /* centimetres */
static uint8_t s_g[(HN - 1) * (HN - 1)];          /* what the ground is (3 bits), how light it lies (5) */
static uint8_t s_gone[80 * 80 / 8];               /* trees and rocks taken */
static float lat(int x, int z, uint32_t s) { return (hash32((uint32_t)x * 374761393u + (uint32_t)z * 668265263u + s) & 0xFFFF) * (1.0f / 65535.0f); }
static float noise(float x, float z, uint32_t s) {
    float fx = floorf(x), fz = floorf(z); int xi = (int)fx, zi = (int)fz; fx = x - fx; fz = z - fz; fx = fx * fx * (3 - 2 * fx); fz = fz * fz * (3 - 2 * fz);
    return lerpf(lerpf(lat(xi, zi, s), lat(xi + 1, zi, s), fx), lerpf(lat(xi, zi + 1, s), lat(xi + 1, zi + 1, s), fx), fz);
}
static float smooth(float a, float b, float v) { float t = clampf((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static float raw(float x, float z) {
    float d = sqrtf(x * x + z * z), coast = 232 + 62 * (noise(x / 95 + 4, z / 95, 3) - 0.5f) + 26 * (noise(x / 31, z / 31, 4) - 0.5f);
    float in = 1 - smooth(coast - 46, coast + 14, d);
    float h = -5 + in * 9 + in * (13 * noise(x / 70, z / 70, 5) + 5 * noise(x / 26, z / 26, 6) - 4);
    float mx = x - 95, mz = z - 95, m = 1 - clampf(sqrtf(mx * mx + mz * mz) / 95, 0, 1);              /* the one mountain */
    h += in * m * m * (62 + 26 * (noise(x / 22, z / 22, 7) - 0.4f));
    float lx = x + 75, lz = z - 60, l = 1 - clampf(sqrtf(lx * lx + lz * lz) / 44, 0, 1); h -= smooth(0, 0.8f, l) * (h + 3.2f);   /* the lake */
    float qx = x - 180, qz = z - 10, q = 1 - clampf(sqrtf(qx * qx + qz * qz) / 62, 0, 1); (void)q;
    return h;
}
static float roadd(float x, float z) {             /* how far from the nearest road between places */
    static const uint8_t R[][2] = { { 0, 1 }, { 0, 2 }, { 0, 3 }, { 0, 7 }, { 0, 6 }, { 2, 5 }, { 5, 4 }, { 1, 7 }, { 7, 3 }, { 3, 6 }, { 6, 8 }, { 1, 2 } };
    float best = 99;
    for (unsigned i = 0; i < sizeof R / sizeof R[0]; i++) {
        const Place *a = &PLACE[R[i][0]], *b = &PLACE[R[i][1]]; float ex = b->x - a->x, ez = b->z - a->z, t = clampf(((x - a->x) * ex + (z - a->z) * ez) / (ex * ex + ez * ez), 0, 1);
        float w = 14 * sinf(t * 9 + i), l = sqrtf(ex * ex + ez * ez), dx = x - a->x - ex * t + ez / l * w * sinf(t * PI), dz = z - a->z - ez * t - ex / l * w * sinf(t * PI), d = sqrtf(dx * dx + dz * dz);
        if (d < best) best = d;
    }
    return best;
}
static inline float H(int i, int j) { i = i < 0 ? 0 : i >= HN ? HN - 1 : i; j = j < 0 ? 0 : j >= HN ? HN - 1 : j; return s_h[j * HN + i] * 0.01f; }
void land_init(void) {
    for (int k = 0; k < NPLACE; k++) { float h = raw(PLACE[k].x, PLACE[k].z); if (k == 1) h = 2.0f; if (h < 2) h = 2; if (k == 6) h = fminf(h, 5); g_place_y[k] = ypos(yof(h)); }
    for (int j = 0; j < HN; j++) for (int i = 0; i < HN; i++) {
        float x = i * HC - WORLD, z = j * HC - WORLD, h = raw(x, z);
        for (int k = 0; k < NPLACE; k++) { float dx = x - PLACE[k].x, dz = z - PLACE[k].z, d = sqrtf(dx * dx + dz * dz), r = PLACE[k].r; if (d < r * 1.75f) h = lerpf(h, g_place_y[k] - 0.02f, 1 - smooth(r + 2, r * 1.75f, d)); }
        s_h[j * HN + i] = (int16_t)(clampf(h, -8, 200) * 100);
    }
    V.sun = v3_norm(v3(0.5f, 0.75f, -0.42f));
    for (int j = 0; j < HN - 1; j++) for (int i = 0; i < HN - 1; i++) {
        float x = (i + 0.5f) * HC - WORLD, z = (j + 0.5f) * HC - WORLD, h = (H(i, j) + H(i + 1, j + 1) + H(i + 1, j) + H(i, j + 1)) * 0.25f;
        Vec3 n = v3_norm(v3(H(i, j) - H(i + 1, j) + H(i, j + 1) - H(i + 1, j + 1), 2 * HC, H(i, j) - H(i, j + 1) + H(i + 1, j) - H(i + 1, j + 1)));
        float w = noise(x / 40, z / 40, 21) * 40 - 20; int t = G_GRASS;
        if (x < -95 + w && z > -70 && z < 110 + w) t = G_AUTUMN;
        if (x > 75 + w && z < -65 + w) t = G_SAND;
        if (z > 150 + w || h > 34) t = G_SNOW;
        if (h < 1.3f) t = G_SAND;
        if (n.y < 0.80f) t = G_ROCK;
        if (h > 1.0f && n.y > 0.86f && roadd(x, z) < 4.6f) t = G_PATH;
        for (int k = 0; k < NPLACE; k++) { float d = sqrtf((x - PLACE[k].x) * (x - PLACE[k].x) + (z - PLACE[k].z) * (z - PLACE[k].z)); if (d < PLACE[k].r) {
            if (k == 0 || k == 1) t = G_STONE; else if (k == 6) t = G_ROCK; else if (k == 7 && (x > PLACE[k].x + 6 || z < PLACE[k].z - 16)) t = G_WHEAT; } }
        float s = 0.60f + 0.46f * fmaxf(0, v3_dot(n, V.sun)) + 0.07f * (lat(i, j, 9) - 0.5f); int q = (int)(clampf(s, 0.35f, 1.03f) * 30); if (q > 31) q = 31;
        s_g[j * (HN - 1) + i] = (uint8_t)(t | q << 3);
    }
}
void land_match(void) { memset(s_gone, 0, sizeof s_gone); }
static uint16_t gcol(int i, int j) {
    if (i < 0 || j < 0 || i >= HN - 1 || j >= HN - 1) return RGB(40, 130, 200);
    int g = s_g[j * (HN - 1) + i], q = g >> 3; const uint8_t *c = GC[g & 7]; int r = c[0] * q / 30, gr = c[1] * q / 30, b = c[2] * (q + 3) / 33; return RGB(r > 255 ? 255 : r, gr > 255 ? 255 : gr, b > 255 ? 255 : b);
}
uint16_t land_mapcol(float x, float z) {
    int i = (int)floorf((x + WORLD) / HC), j = (int)floorf((z + WORLD) / HC);
    if (i < 0 || j < 0 || i >= HN - 1 || j >= HN - 1 || H(i, j) + H(i + 1, j + 1) < 0) return RGB(44, 128, 214);
    return gcol(i, j);
}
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
void land_view(void) {
    { float up = clampf(V.pos.y - 25, 0, 140); V.fog0 = 105 + up * 1.6f; V.fog1 = 330 + up * 4.2f; }      /* from high up you see further */
    s_f = 64.0f / V.tanh; Vec3 f = V.b.r[2]; float p = asinf(clampf(f.y, -1, 1)); s_yaw = atan2f(f.x, f.z);
    int h = (int)(64 + s_f * tanf(p)); s_hrow = h < -200 ? -200 : h > 400 ? 400 : h; g_api->set_background_cb(sky);
}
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
        if (mn < 0) { uint16_t w = mx > -1.6f ? RGB(92, 206, 236) : SEA; if (s == 1 && (hash32(i * 7 + j * 131 + (int)(g_time * 1.6f)) & 15) == 0) w = mix565(w, 0xFFFF, 7);
            w = view_fog(w, dist); add_quad(v3(x, 0, z), v3(x + cs, 0, z), v3(x + cs, 0, z + cs), v3(x, 0, z + cs), w); if (mx < -0.05f) continue; }
        uint16_t g = gcol(i + s / 2, j + s / 2);
        add_tri(v3(x, a, z), v3(x + cs, b, z), v3(x + cs, c, z + cs), view_fog(g, dist)); add_tri(v3(x, a, z), v3(x + cs, c, z + cs), v3(x, d, z + cs), view_fog(mix565(g, 0, 1), dist));
    }
}
/* ------------------------------------------------------------ shapes, face by face */
static Vec3 s_p; static float s_c, s_s, s_d;
static inline Vec3 L(float x, float y, float z) { return v3(s_p.x + x * s_c + z * s_s, s_p.y + y, s_p.z - x * s_s + z * s_c); }
static void face(Vec3 a, Vec3 b, Vec3 c, Vec3 in, uint16_t col) {
    Vec3 n = v3_norm(v3_cross(v3_sub(b, a), v3_sub(c, a))); if (v3_dot(n, v3_sub(a, in)) < 0) n = v3_scale(n, -1);
    if (v3_dot(n, v3_sub(V.pos, a)) > 0) add_tri(a, b, c, lit(col, n, s_d));
}
static void band(float y0, float y1, float r0, float r1, int n, uint16_t col) {   /* a tapering ring; r1 0 is a cone */
    Vec3 in = L(0, (y0 + y1) * 0.5f, 0);
    for (int k = 0; k < n; k++) { float a = k * 2 * PI / n, b = a + 2 * PI / n; Vec3 p = L(cosf(a) * r0, y0, sinf(a) * r0), q = L(cosf(b) * r0, y0, sinf(b) * r0);
        if (r1 <= 0) { face(p, q, L(0, y1, 0), in, col); continue; }
        Vec3 u = L(cosf(a) * r1, y1, sinf(a) * r1), v = L(cosf(b) * r1, y1, sinf(b) * r1); face(p, q, v, in, col); face(p, v, u, in, col); }
}
static void puff(float y, float r, float h, uint16_t col, int far) {               /* a round lump of leaves */
    if (far) { band(y, y + h * 0.45f, r * 0.75f, r, 4, col); band(y + h * 0.45f, y + h, r, 0, 4, col); return; }
    band(y, y + h * 0.35f, r * 0.62f, r, 6, scale565(col, 27)); band(y + h * 0.35f, y + h * 0.75f, r, r * 0.72f, 6, col); band(y + h * 0.75f, y + h, r * 0.72f, 0, 6, mix565(col, RGB(255, 255, 160), 5));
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
    float f = noise(x / 55, z / 55, 31), p = g == G_GRASS || g == G_AUTUMN ? 0.16f + smooth(0.45f, 0.7f, f) * 0.62f : g == G_SNOW ? 0.12f + smooth(0.4f, 0.7f, f) * 0.5f : g == G_SAND ? 0.13f : g == G_ROCK ? 0.2f : 0;
    if ((h >> 16 & 255) > p * 255 || H(i, j) < 0.7f || H(i + 1, j + 1) < 0.7f) return 0;
    for (int k = 0; k < NPLACE; k++) { float dx = x - PLACE[k].x, dz = z - PLACE[k].z, r = PLACE[k].r * (k == 5 ? 0.55f : k == 6 ? 0.5f : 0.95f); if (dx * dx + dz * dz < r * r) return 0; }
    uint32_t q = hash32(h); int k = q & 7;
    d->x = x; d->z = z; d->s = 0.85f + (q >> 8 & 255) / 255.0f * 0.45f; d->tint = (uint8_t)(q >> 16 & 3);
    d->kind = (uint8_t)(g == G_ROCK ? D_ROCK : g == G_SNOW ? (k < 7 ? D_PINE : D_ROCK) : g == G_SAND ? (x > 60 && z < -50 ? (k < 5 ? D_CACTUS : D_ROCK) : k < 6 ? D_PALM : D_ROCK) : z > 80 ? (k < 5 ? D_PINE : k < 7 ? D_OAK : D_BUSH) : k < 4 ? D_OAK : k < 6 ? D_BUSH : k < 7 ? D_PINE : D_ROCK);
    return 1;
}
static NOINL void deco_draw(const Deco *d, int cell, float dist) {
    static const uint16_t OAK[4] = { RGB(84, 186, 62), RGB(104, 200, 70), RGB(72, 172, 74), RGB(120, 206, 76) }, MAP[4] = { RGB(246, 142, 44), RGB(232, 92, 50), RGB(250, 180, 56), RGB(222, 70, 62) };
    int far = dist > 42, g = s_g[cell] & 7; float s = d->s, a = d->x * 3.1f; s_c = cosf(a); s_s = sinf(a); s_p = v3(d->x, land_h(d->x, d->z) - 0.1f, d->z); s_d = dist;
    uint16_t bark = RGB(150, 98, 62);
    switch (d->kind) {
    case D_OAK: { uint16_t c = g == G_AUTUMN ? MAP[d->tint] : OAK[d->tint]; band(0, 3.2f * s, 0.42f * s, 0.30f * s, far ? 3 : 5, bark); puff(2.4f * s, 2.3f * s, 3.2f * s, c, far); if (!far) { s_p.x += 0.9f * s; puff(4.2f * s, 1.5f * s, 2.0f * s, mix565(c, 0xFFFF, 3), 1); } break; }
    case D_PINE: { uint16_t c = g == G_SNOW ? RGB(226, 240, 250) : RGB(46, 150, 92), c0 = RGB(40, 132, 92); band(0, 1.6f * s, 0.35f * s, 0.3f * s, 3, bark); int n = far ? 4 : 6;
        band(1.2f * s, 4.0f * s, 2.1f * s, 0, n, c0); band(2.9f * s, 5.7f * s, 1.7f * s, 0, n, far ? c : c0); if (!far) band(4.6f * s, 7.2f * s, 1.2f * s, 0, n, c); break; }
    case D_PALM: { band(0, 4.6f * s, 0.30f * s, 0.2f * s, far ? 3 : 5, RGB(196, 150, 96)); Vec3 t = L(0, 4.6f * s, 0);
        for (int k = 0; k < (far ? 4 : 6); k++) { float b = k * (far ? 1.571f : 1.047f); Vec3 m = L(cosf(b) * 1.3f * s, 5.1f * s, sinf(b) * 1.3f * s), e = L(cosf(b) * 2.5f * s, 3.9f * s, sinf(b) * 2.5f * s), w = v3(-sinf(b + a) * 0.45f, 0, cosf(b + a) * 0.45f); (void)w;
            Vec3 l = L(cosf(b + 0.28f) * 1.4f * s, 4.9f * s, sinf(b + 0.28f) * 1.4f * s); uint16_t c = view_fog(k & 1 ? RGB(76, 184, 84) : RGB(96, 204, 88), dist); add_tri(t, m, l, c); add_tri(m, e, l, scale565(c, 28)); } break; }
    case D_BUSH: puff(0, 1.25f * s, 1.5f * s, g == G_AUTUMN ? MAP[d->tint] : OAK[d->tint], far); break;
    case D_ROCK: { uint16_t c = g == G_SAND ? RGB(222, 150, 96) : RGB(166, 170, 184); band(0, 0.9f * s, 1.5f * s, 1.2f * s, far ? 4 : 6, c); band(0.9f * s, 1.7f * s, 1.2f * s, 0, far ? 4 : 6, mix565(c, 0xFFFF, 5)); break; }
    case D_CACTUS: { uint16_t c = RGB(92, 172, 84); band(0, 2.9f * s, 0.38f * s, 0.34f * s, 5, c); band(2.9f * s, 3.2f * s, 0.34f * s, 0, 5, c); if (!far) { s_p = L(0.75f * s, 1.3f * s, 0); band(0, 1.1f * s, 0.24f * s, 0.2f * s, 4, c); band(1.1f * s, 1.3f * s, 0.2f * s, 0, 4, c); } break; }
    }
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
int deco_blocks(Vec3 o, Vec3 dir, float maxd) {    /* a trunk or a boulder in the line of fire */
    int last = -1;
    for (float t = 1; t < maxd; t += 4) { Vec3 p = v3_add(o, v3_scale(dir, t)); int i = (int)floorf((p.x + WORLD) / HC), j = (int)floorf((p.z + WORLD) / HC); if (j * 80 + i == last) continue; last = j * 80 + i;
        Deco d; if (!deco_at(i, j, &d)) continue; float R = deco_rad(d.kind) * d.s * 0.8f; if (R <= 0) continue; float tt = (d.x - o.x) * dir.x + (d.z - o.z) * dir.z; if (tt < 0.5f || tt > maxd) continue;
        float y = o.y + dir.y * tt, g = land_h(d.x, d.z); if (y > g + (d.kind == D_ROCK ? 1.6f : 5)) continue; float dx = o.x + dir.x * tt - d.x, dz = o.z + dir.z * tt - d.z; if (dx * dx + dz * dz < R * R) return 1; }
    return 0;
}
void land_draw(void) {
    int ci = (int)lroundf((V.pos.x + WORLD) / 32) * 4, cj = (int)lroundf((V.pos.z + WORLD) / 32) * 4;
    ring(ci, cj, 1, 8, 0); ring(ci, cj, 2, 20, 8); ring(ci, cj, 4, 48, 20);
    int di = (int)floorf((V.pos.x + WORLD) / HC), dj = (int)floorf((V.pos.z + WORLD) / HC);
    for (int j = dj - 17; j <= dj + 17; j++) for (int i = di - 17; i <= di + 17; i++) {
        Vec3 q = v3((i + 0.5f) * HC - WORLD - V.pos.x, 0, (j + 0.5f) * HC - WORLD - V.pos.z); float z = v3_dot(q, V.b.r[2]); if (z < -10 || q.x * q.x + q.z * q.z > 132 * 132) continue; if (fabsf(v3_dot(q, V.b.r[0])) > z * V.tanh + 14) continue;
        Deco d; if (!deco_at(i, j, &d)) continue;
        { float ex = d.x - V.pos.x, ez = d.z - V.pos.z, zz = ex * V.b.r[2].x + ez * V.b.r[2].z, xx = ex * V.b.r[0].x + ez * V.b.r[0].z, me = dist2d(ME->pos, V.pos); if (me < 9 && ((zz > -2 && zz < me - 0.3f && fabsf(xx) < 2.4f) || ex * ex + ez * ez < 3.6f * 3.6f)) continue; }      /* not between you and the camera */
        deco_draw(&d, j * 80 + i, sqrtf(q.x * q.x + q.z * q.z));
    }
}
