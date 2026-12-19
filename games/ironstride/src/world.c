/* Ironstride — the procedural planet: terrain from layered noise, flattened where there are
 * buildings; a sky with distant ranges; structures laid out by a seed. */
#include "iron.h"

const Biome BIOME[NBIOME] = {
    /* name      amp  base ridge  low            mid             high            rock            sky top        sky horizon     fog             sun             wall           roof          heat stars */
    { "DUST",    34, 260, 0.55f, {168,120,70},  {196,150,92},   {222,186,128},  {120,84,58},    {70,120,196},  {236,206,160},  {226,196,150},  {255,240,200},  {176,160,138}, {110,98,90},   0.02f, 0 },
    { "TUNDRA",  26, 300, 0.15f, {150,176,196}, {214,226,236},  {246,250,255},  {110,124,146},  {46,84,150},   {196,216,236},  {200,216,232},  {255,255,250},  {120,134,150}, {70,80,96},   -0.05f, 0 },
    { "VERDANT", 30, 240, 0.25f, {60,112,64},   {96,146,70},    {150,170,96},   {96,96,84},     {64,128,214},  {190,222,236},  {176,206,214},  {255,250,220},  {150,150,144}, {96,70,60},    0.0f,  0 },
    { "CINDER",  40, 220, 0.8f,  {52,40,44},    {80,56,52},     {120,80,60},    {34,28,34},     {60,16,20},    {226,110,50},   {150,70,44},    {255,170,90},   {96,90,96},    {50,46,54},    0.06f, 0 },
    { "LUNAR",   22, 320, 0.4f,  {96,98,108},   {132,134,144},  {176,178,188},  {70,72,84},     {2,2,8},       {12,14,26},     {40,42,56},     {255,255,255},  {150,156,170}, {84,90,110},  -0.02f, 1 },
};
Struct g_st[MAXST];
int g_nst, g_biome;
static uint32_t s_seed;
static const Biome *B = &BIOME[0];
#define MAXSITE 8
static struct { float x, z, r, h; } s_site[MAXSITE];
static int s_nsite;

static inline uint16_t rgb3(const uint8_t *c) { return RGB(c[0], c[1], c[2]); }
static float lat(int x, int z, uint32_t s) { return (hash32((uint32_t)x * 374761393u + (uint32_t)z * 668265263u + s) & 0xFFFF) * (1.0f / 65535.0f); }
static float vnoise(float x, float z, uint32_t s) {
    float fx = floorf(x), fz = floorf(z); int xi = (int)fx, zi = (int)fz;
    fx = x - fx; fz = z - fz; fx = fx * fx * (3 - 2 * fx); fz = fz * fz * (3 - 2 * fz);
    float a = lat(xi, zi, s), b = lat(xi + 1, zi, s), c = lat(xi, zi + 1, s), d = lat(xi + 1, zi + 1, s);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fz);
}
/* the ground before any building site is levelled */
static float raw_h(float x, float z) {
    float s = 1.0f / B->base;
    float n = vnoise(x * s, z * s, s_seed) + 0.42f * vnoise(x * s * 2.4f + 9.1f, z * s * 2.4f - 4.3f, s_seed + 77) + 0.17f * vnoise(x * s * 6.1f, z * s * 6.1f, s_seed + 191) + 0.07f * vnoise(x * (1.0f / 31.0f), z * (1.0f / 31.0f), s_seed + 313);
    n *= (1.0f / 1.66f);
    float r = 1 - fabsf(2 * n - 1);
    n = lerpf(n, r * r, B->ridge);
    return (n - 0.35f) * B->amp;
}
static float site_h(float x, float z, float h) {
    for (int i = 0; i < s_nsite; i++) {
        float dx = x - s_site[i].x, dz = z - s_site[i].z, d2 = dx * dx + dz * dz, r = s_site[i].r, ro = r * 1.7f;
        if (d2 >= ro * ro) continue;
        float d = sqrtf(d2), t = d <= r ? 1 : 1 - (d - r) / (ro - r);
        t = t * t * (3 - 2 * t);
        h = lerpf(h, s_site[i].h, t);
    }
    return h;
}
static float grid_h(int gx, int gz, float cs) { float x = gx * cs, z = gz * cs; return site_h(x, z, raw_h(x, z)); }

/* ------------------------------------------------------------ the two rings of ground drawn round the camera */
#define CS 12.0f
#define NG 24                 /* near: 24 x 24 cells of 12 m */
#define RT 4                  /* near cells to a far cell */
#define FS 48.0f
#define FG 22                 /* far: 22 x 22 cells of 48 m, the middle 6 x 6 left to the near ring */
static float s_nh[(NG + 1) * (NG + 1)], s_fh[(FG + 1) * (FG + 1)];
static uint16_t s_nc[NG * NG * 2], s_fc[FG * FG * 2];
static int s_ox = 1 << 30, s_oz;          /* the rings' centre, in far cells */

static uint16_t ground_col(Vec3 a, Vec3 b, Vec3 c, int cx, int cz) {
    Vec3 n = v3_norm(v3_cross(v3_sub(c, a), v3_sub(b, a)));
    if (n.y < 0) n = v3_scale(n, -1);
    float h = (a.y + b.y + c.y) * (1.0f / 3) / B->amp + 0.35f;          /* 0 low .. 1 high */
    int r, g, bl;
    const uint8_t *lo = h < 0.4f ? B->low : B->mid, *hi = h < 0.4f ? B->mid : B->high;
    float t = clampf(h < 0.4f ? h / 0.4f : (h - 0.4f) / 0.45f, 0, 1);
    r = (int)lerpf(lo[0], hi[0], t); g = (int)lerpf(lo[1], hi[1], t); bl = (int)lerpf(lo[2], hi[2], t);
    float steep = clampf((1 - n.y) * 5.0f - 0.25f, 0, 1);
    r = (int)lerpf(r, B->rock[0], steep); g = (int)lerpf(g, B->rock[1], steep); bl = (int)lerpf(bl, B->rock[2], steep);
    /* broad patches of darker ground, and streaks: bare flats should still look like somewhere */
    float cx2 = (a.x + b.x + c.x) * (1.0f / 3), cz2 = (a.z + b.z + c.z) * (1.0f / 3);
    float patch = vnoise(cx2 * (1.0f / 64.0f), cz2 * (1.0f / 64.0f), s_seed + 901) * 0.6f + vnoise(cx2 * (1.0f / 23.0f), cz2 * (1.0f / 23.0f), s_seed + 902) * 0.4f;
    patch = clampf((patch - 0.45f) * 3.2f, 0, 1) * 0.45f;
    r = (int)lerpf(r, B->rock[0], patch); g = (int)lerpf(g, B->rock[1], patch); bl = (int)lerpf(bl, B->rock[2], patch);
    float k = 0.42f + 0.66f * fmaxf(0, v3_dot(n, V.sun));
    k *= 0.88f + 0.22f * ((hash32((uint32_t)cx * 7919u + (uint32_t)cz * 104729u) & 255) / 255.0f);   /* each cell a touch different: the ground reads as moving */
    r = (int)(r * k); g = (int)(g * k); bl = (int)(bl * k);
    return RGB(r > 255 ? 255 : r, g > 255 ? 255 : g, bl > 255 ? 255 : bl);
}
static NOINL void rings_build(int ox, int oz) {
    s_ox = ox; s_oz = oz;
    int fx0 = ox - FG / 2, fz0 = oz - FG / 2;
    for (int j = 0; j <= FG; j++) for (int i = 0; i <= FG; i++) s_fh[j * (FG + 1) + i] = grid_h(fx0 + i, fz0 + j, FS);
    int nx0 = ox * RT - NG / 2, nz0 = oz * RT - NG / 2;
    for (int j = 0; j <= NG; j++) for (int i = 0; i <= NG; i++) s_nh[j * (NG + 1) + i] = grid_h(nx0 + i, nz0 + j, CS);
    /* the near ring's rim follows the far ring's edges exactly, so the two meet without a crack */
    for (int e = 0; e < 4; e++)
        for (int i = 0; i <= NG; i++) {
            int a = i / RT * RT, b2 = a + RT > NG ? NG : a + RT; float t = (i - a) / (float)RT;
            int ia, ib, ii;
            if (e == 0) { ia = a; ib = b2; ii = i; } else if (e == 1) { ia = NG * (NG + 1) + a; ib = NG * (NG + 1) + b2; ii = NG * (NG + 1) + i; }
            else if (e == 2) { ia = a * (NG + 1); ib = b2 * (NG + 1); ii = i * (NG + 1); } else { ia = a * (NG + 1) + NG; ib = b2 * (NG + 1) + NG; ii = i * (NG + 1) + NG; }
            if (i % RT) s_nh[ii] = lerpf(s_nh[ia], s_nh[ib], t);
        }
    for (int j = 0; j < NG; j++) for (int i = 0; i < NG; i++) {
        float x = (nx0 + i) * CS, z = (nz0 + j) * CS; const float *h = &s_nh[j * (NG + 1) + i];
        Vec3 a = v3(x, h[0], z), b = v3(x + CS, h[1], z), c = v3(x + CS, h[NG + 2], z + CS), d = v3(x, h[NG + 1], z + CS);
        s_nc[(j * NG + i) * 2] = ground_col(a, b, c, nx0 + i, nz0 + j); s_nc[(j * NG + i) * 2 + 1] = ground_col(a, c, d, nx0 + i + 7, nz0 + j);
    }
    for (int j = 0; j < FG; j++) for (int i = 0; i < FG; i++) {
        float x = (fx0 + i) * FS, z = (fz0 + j) * FS; const float *h = &s_fh[j * (FG + 1) + i];
        Vec3 a = v3(x, h[0], z), b = v3(x + FS, h[1], z), c = v3(x + FS, h[FG + 2], z + FS), d = v3(x, h[FG + 1], z + FS);
        s_fc[(j * FG + i) * 2] = ground_col(a, b, c, (fx0 + i) * RT, (fz0 + j) * RT); s_fc[(j * FG + i) * 2 + 1] = ground_col(a, c, d, (fx0 + i) * RT + 1, (fz0 + j) * RT);
    }
}
float world_h(float x, float z) {
    float gx = x * (1.0f / CS), gz = z * (1.0f / CS);
    float fx = floorf(gx), fz = floorf(gz); int xi = (int)fx, zi = (int)fz;
    fx = gx - fx; fz = gz - fz;
    int nx0 = s_ox * RT - NG / 2, nz0 = s_oz * RT - NG / 2, i = xi - nx0, j = zi - nz0;
    float a, b, c, d;
    if (s_ox != 1 << 30 && i >= 0 && j >= 0 && i < NG && j < NG) { const float *h = &s_nh[j * (NG + 1) + i]; a = h[0]; b = h[1]; c = h[NG + 1]; d = h[NG + 2]; }
    else { a = grid_h(xi, zi, CS); b = grid_h(xi + 1, zi, CS); c = grid_h(xi, zi + 1, CS); d = grid_h(xi + 1, zi + 1, CS); }
    /* the same split the drawn cell has: two triangles along the a-d diagonal */
    return fx > fz ? a + (b - a) * fx + (d - b) * fz : a + (d - c) * fx + (c - a) * fz;
}

/* ------------------------------------------------------------ the view: fog, culling, the sky */
View V;
static float s_f;                          /* pixels per unit of tangent */
static float s_pitch, s_yaw;
static int16_t s_hrow; static uint8_t s_mrow[128];
int view_project(Vec3 w, int *sx, int *sy) {
    Vec3 d = v3_sub(w, V.pos); float z = v3_dot(d, V.b.r[2]);
    if (z < 0.3f) return 0;
    *sx = (int)(64 + s_f * v3_dot(d, V.b.r[0]) / z); *sy = (int)(64 - s_f * v3_dot(d, V.b.r[1]) / z);
    return 1;
}
uint16_t view_fog(uint16_t c, float dist) {
    if (dist <= V.fog0) return c;
    if (dist >= V.fog1) return V.fog;
    return mix565(c, V.fog, (int)(32 * (dist - V.fog0) / (V.fog1 - V.fog0)));
}
static int in_view(Vec3 p, float r) {
    Vec3 d = v3_sub(p, V.pos); float z = v3_dot(d, V.b.r[2]);
    if (z < -r) return 0;
    if (fabsf(v3_dot(d, V.b.r[0])) > z * V.tanh + r * 1.5f) return 0;
    if (fabsf(v3_dot(d, V.b.r[1])) > z * V.tanh + r * 1.5f) return 0;
    return 1;
}
static void sky_bg(uint16_t *fb, int y0, int y1) {
    uint16_t top = rgb3(B->sky_top), hor = rgb3(B->sky_hor), fog = V.fog, mnt = mix565(scale565(rgb3(B->rock), 22), fog, 20);
    for (int y = y0; y < y1; y++) {
        uint16_t *row = fb + y * 128;
        if (y >= s_hrow) { for (int x = 0; x < 128; x++) row[x] = fog; continue; }
        int t = (s_hrow - y) * 32 / 90; if (t > 32) t = 32;
        uint16_t c = mix565(hor, top, t);
        if (B->stars) {
            for (int x = 0; x < 128; x++) {
                int ax = x + (int)(s_yaw * s_f), ay = y - (int)(s_pitch * s_f);
                uint32_t h = hash32((uint32_t)(ax & 1023) * 7919u + (uint32_t)(ay & 1023) * 131071u);
                row[x] = y >= s_mrow[x] ? mnt : (h & 255) < 3 ? (uint16_t)0xFFFF : c;
            }
        } else for (int x = 0; x < 128; x++) row[x] = y >= s_mrow[x] ? mnt : c;
    }
}
void world_view(void) {
    s_f = 64.0f / V.tanh;
    Vec3 f = V.b.r[2];
    s_pitch = asinf(clampf(f.y, -1, 1)); s_yaw = atan2f(f.x, f.z);
    int hr = (int)(64 + s_f * tanf(s_pitch)); s_hrow = (int16_t)(hr < -200 ? -200 : hr > 400 ? 400 : hr);
    /* far ranges along the horizon: a jagged line that slides as you turn */
    for (int x = 0; x < 128; x++) {
        float az = s_yaw + atanf((x - 64) / s_f);
        float n = vnoise(az * 5.0f, 3.7f, s_seed + 5) * 0.6f + vnoise(az * 17.0f, 1.2f, s_seed + 6) * 0.3f;
        int r = s_hrow - (int)((0.012f + 0.085f * n * (0.4f + B->ridge)) * s_f);
        s_mrow[x] = (uint8_t)(r < 0 ? 0 : r > 128 ? 128 : r);
    }
    int ox = (int)floorf(V.pos.x / FS + 0.5f), oz = (int)floorf(V.pos.z / FS + 0.5f);
    if (ox != s_ox || oz != s_oz) rings_build(ox, oz);
}
static inline void tri(Vec3 a, Vec3 b, Vec3 c, uint16_t col) { g_api->scene_add_tri(a, b, c, col, 0); }
static NOINL void ground_draw(void) {
    int nx0 = s_ox * RT - NG / 2, nz0 = s_oz * RT - NG / 2;
    for (int j = 0; j < NG; j++) for (int i = 0; i < NG; i++) {
        float x = (nx0 + i) * CS, z = (nz0 + j) * CS; const float *h = &s_nh[j * (NG + 1) + i];
        Vec3 ctr = v3(x + CS * 0.5f, h[0], z + CS * 0.5f);
        if (!in_view(ctr, CS)) continue;
        Vec3 a = v3(x, h[0], z), b = v3(x + CS, h[1], z), c = v3(x + CS, h[NG + 2], z + CS), d = v3(x, h[NG + 1], z + CS);
        float dist = v3_len(v3_sub(ctr, V.pos));
        tri(a, b, c, view_fog(s_nc[(j * NG + i) * 2], dist)); tri(a, c, d, view_fog(s_nc[(j * NG + i) * 2 + 1], dist));
    }
    int fx0 = s_ox - FG / 2, fz0 = s_oz - FG / 2, lo = FG / 2 - NG / (2 * RT), hi = FG / 2 + NG / (2 * RT);
    for (int j = 0; j < FG; j++) for (int i = 0; i < FG; i++) {
        if (i >= lo && i < hi && j >= lo && j < hi) continue;
        float x = (fx0 + i) * FS, z = (fz0 + j) * FS; const float *h = &s_fh[j * (FG + 1) + i];
        Vec3 ctr = v3(x + FS * 0.5f, h[0], z + FS * 0.5f);
        if (!in_view(ctr, FS)) continue;
        float dist = v3_len(v3_sub(ctr, V.pos));
        if (dist > V.fog1 + FS) continue;
        Vec3 a = v3(x, h[0], z), b = v3(x + FS, h[1], z), c = v3(x + FS, h[FG + 2], z + FS), d = v3(x, h[FG + 1], z + FS);
        tri(a, b, c, view_fog(s_fc[(j * FG + i) * 2], dist)); tri(a, c, d, view_fog(s_fc[(j * FG + i) * 2 + 1], dist));
    }
}

/* ------------------------------------------------------------ structures */
static const float ST_HP[ST_NTYPE] = { 90, 60, 160, 50, 120, 70, 60, 260, 100 };
static uint16_t lit(uint16_t c, Vec3 n, float dist) { return view_fog(scale565(c, (int)(15 + 17 * fmaxf(0, v3_dot(n, V.sun)))), dist); }
/* a box standing square to the world; only the faces towards the camera are drawn. sides: 0 leaves the walls to the caller */
static void box(float x0, float y0, float z0, float x1, float y1, float z1, uint16_t col, uint16_t topc, float dist, int sides) {
    Vec3 p = V.pos;
    if (p.y > y1) { uint16_t c = lit(topc, v3(0, 1, 0), dist); tri(v3(x0, y1, z0), v3(x1, y1, z0), v3(x1, y1, z1), c); tri(v3(x0, y1, z0), v3(x1, y1, z1), v3(x0, y1, z1), c); }
    if (!sides) return;
    if (p.x < x0) { uint16_t c = lit(col, v3(-1, 0, 0), dist); tri(v3(x0, y0, z0), v3(x0, y0, z1), v3(x0, y1, z1), c); tri(v3(x0, y0, z0), v3(x0, y1, z1), v3(x0, y1, z0), c); }
    if (p.x > x1) { uint16_t c = lit(col, v3(1, 0, 0), dist); tri(v3(x1, y0, z0), v3(x1, y0, z1), v3(x1, y1, z1), c); tri(v3(x1, y0, z0), v3(x1, y1, z1), v3(x1, y1, z0), c); }
    if (p.z < z0) { uint16_t c = lit(col, v3(0, 0, -1), dist); tri(v3(x0, y0, z0), v3(x1, y0, z0), v3(x1, y1, z0), c); tri(v3(x0, y0, z0), v3(x1, y1, z0), v3(x0, y1, z0), c); }
    if (p.z > z1) { uint16_t c = lit(col, v3(0, 0, 1), dist); tri(v3(x0, y0, z1), v3(x1, y0, z1), v3(x1, y1, z1), c); tri(v3(x0, y0, z1), v3(x1, y1, z1), v3(x0, y1, z1), c); }
}
/* a building's walls with rows of windows: bands of wall and glass up each floor */
static NOINL void floors(const Struct *s, float y0, float y1, uint16_t wall, uint16_t glass, float dist, int nf) {
    float fh = (y1 - y0) / nf, x0 = s->x - s->w, x1 = s->x + s->w, z0 = s->z - s->d, z1 = s->z + s->d;
    for (int f = 0; f < nf; f++) {
        float a = y0 + f * fh, b = a + fh * 0.55f, c = a + fh;
        box(x0, a, z0, x1, b, z1, wall, wall, dist, 1);
        box(x0 + 0.01f, b, z0 + 0.01f, x1 - 0.01f, c - fh * 0.12f, z1 - 0.01f, glass, glass, dist, 1);
        box(x0, c - fh * 0.12f, z0, x1, c, z1, wall, wall, dist, 1);
    }
}
static NOINL void struct_draw(const Struct *s, int idx) {
    Vec3 ctr = v3(s->x, s->y0 + s->h * 0.5f, s->z);
    float rad = sqrtf(s->w * s->w + s->d * s->d) + s->h * 0.5f;
    if (!in_view(ctr, rad)) return;
    float dist = v3_len(v3_sub(ctr, V.pos));
    if (dist > V.fog1 + rad) return;
    uint16_t wall = rgb3(B->wall), roof = rgb3(B->roof);
    wall = scale565(wall, 26 + (s->style & 3) * 2);
    float x0 = s->x - s->w, x1 = s->x + s->w, z0 = s->z - s->d, z1 = s->z + s->d, y0 = s->y0 - 3.0f, y1 = s->y0 + s->h;
    if (!s->alive) {                                          /* rubble: a low broken heap */
        uint16_t r = scale565(wall, 12);
        box(x0, y0, z0, x1, s->y0 + s->h * 0.14f, z1, r, r, dist, 1);
        box(x0 + s->w * 0.3f, y0, z0 + s->d * 0.2f, x1 - s->w * 0.5f, s->y0 + s->h * 0.3f, z1 - s->d * 0.4f, r, scale565(wall, 16), dist, 1);
        return;
    }
    int near = dist < 170;
    /* windows: dark glass by day; where the sky is dark, some buildings have their lights on */
    int night = g_biome == 3 || g_biome == 4;
    uint16_t glass = night && (s->style & 4) ? RGB(240, 210, 130) : mix565(RGB(50, 70, 96), wall, 8);
    switch (s->type) {
    case ST_BLOCK: case ST_HQ: {
        int nf = (int)(s->h / 7.0f); if (nf < 1) nf = 1; if (nf > 6) nf = 6;
        if (near) { box(x0, y0, z0, x1, s->y0, z1, wall, wall, dist, 1); floors(s, s->y0, y1, wall, glass, dist, nf); box(x0, y1 - 0.1f, z0, x1, y1, z1, wall, roof, dist, 0); }
        else box(x0, y0, z0, x1, y1, z1, mix565(wall, glass, 9), roof, dist, 1);
        if (s->type == ST_HQ) {                                /* a second tier and a mast */
            box(s->x - s->w * 0.55f, y1, s->z - s->d * 0.55f, s->x + s->w * 0.55f, y1 + s->h * 0.45f, s->z + s->d * 0.55f, scale565(wall, 28), roof, dist, 1);
            box(s->x - 0.5f, y1 + s->h * 0.45f, s->z - 0.5f, s->x + 0.5f, y1 + s->h * 0.45f + 12, s->z + 0.5f, RGB(60, 60, 70), RGB(255, 60, 40), dist, 1);
        } else if (near && (s->style & 8)) box(s->x - s->w * 0.4f, y1, s->z - s->d * 0.3f, s->x + s->w * 0.1f, y1 + 2.5f, s->z + s->d * 0.3f, scale565(roof, 24), scale565(roof, 20), dist, 1);
        break; }
    case ST_TOWER:
        box(x0, y0, z0, x1, y1, z1, wall, roof, dist, 1);
        box(x0 - 2, y1, z0 - 2, x1 + 2, y1 + 4, z1 + 2, glass, roof, dist, 1);
        box(s->x - 0.3f, y1 + 4, s->z - 0.3f, s->x + 0.3f, y1 + 13, s->z + 0.3f, RGB(60, 60, 70), RGB(255, 60, 40), dist, 1);
        break;
    case ST_HANGAR: {
        box(x0, y0, z0, x1, y1 * 0.999f, z1, wall, roof, dist, 1);
        box(x0 + s->w * 0.25f, y1, z0, x1 - s->w * 0.25f, y1 + s->h * 0.25f, z1, scale565(wall, 28), roof, dist, 1);
        uint16_t door = lit(RGB(40, 44, 54), v3(0, 0, 1), dist);                         /* the doors, on the +z face */
        if (V.pos.z > z1) { tri(v3(s->x - s->w * 0.7f, s->y0, z1 + 0.15f), v3(s->x + s->w * 0.7f, s->y0, z1 + 0.15f), v3(s->x + s->w * 0.7f, y1 - s->h * 0.2f, z1 + 0.15f), door);
                            tri(v3(s->x - s->w * 0.7f, s->y0, z1 + 0.15f), v3(s->x + s->w * 0.7f, y1 - s->h * 0.2f, z1 + 0.15f), v3(s->x - s->w * 0.7f, y1 - s->h * 0.2f, z1 + 0.15f), door); }
        break; }
    case ST_SILO: {                                              /* an eight-sided tank */
        uint16_t c0 = (s->style & 1) ? RGB(200, 200, 206) : RGB(190, 120, 60);
        Vec3 top = v3(s->x, y1, s->z);
        for (int k = 0; k < 8; k++) {
            float a = k * 0.7854f, b = a + 0.7854f;
            Vec3 n = v3(cosf(a + 0.39f), 0, sinf(a + 0.39f));
            Vec3 pa = v3(s->x + cosf(a) * s->w, 0, s->z + sinf(a) * s->w), pb = v3(s->x + cosf(b) * s->w, 0, s->z + sinf(b) * s->w);
            if (v3_dot(n, v3_sub(V.pos, pa)) > 0) {
                uint16_t c = lit(c0, n, dist);
                tri(v3(pa.x, y0, pa.z), v3(pb.x, y0, pb.z), v3(pb.x, y1, pb.z), c); tri(v3(pa.x, y0, pa.z), v3(pb.x, y1, pb.z), v3(pa.x, y1, pa.z), c);
            }
            if (V.pos.y > y1) tri(top, v3(pa.x, y1, pa.z), v3(pb.x, y1, pb.z), lit(scale565(c0, 26), v3(0, 1, 0), dist));
        }
        break; }
    case ST_WALL: box(x0, y0, z0, x1, y1, z1, scale565(wall, 20), scale565(wall, 26), dist, 1); break;
    case ST_TURRET: {
        box(x0, y0, z0, x1, s->y0 + s->h * 0.6f, z1, scale565(wall, 22), roof, dist, 1);
        Mat3 m = yaw_frame(s->aim); Vec3 o = v3(s->x, s->y0 + s->h * 0.8f, s->z);
        uint16_t c = side_col(s->side);
        Vec3 p[4]; for (int k = 0; k < 4; k++) p[k] = at(o, &m, v3((k == 1 || k == 2 ? 1 : -1) * s->w * 0.7f, 0, (k >= 2 ? 1 : -1) * s->d * 0.8f));
        for (int k = 0; k < 4; k++) {
            Vec3 a = p[k], b = p[(k + 1) & 3], n = v3_norm(v3_cross(v3_sub(b, a), v3(0, 1, 0)));
            if (v3_dot(n, v3_sub(V.pos, a)) < 0) n = v3_scale(n, -1); else continue;
            (void)n;
        }
        for (int k = 0; k < 4; k++) {
            Vec3 a = p[k], b = p[(k + 1) & 3];
            Vec3 n = v3_norm(v3_cross(v3(0, 1, 0), v3_sub(b, a)));
            if (v3_dot(n, v3_sub(o, a)) > 0) n = v3_scale(n, -1);
            if (v3_dot(n, v3_sub(V.pos, a)) <= 0) continue;
            uint16_t cc = lit(c, n, dist);
            tri(v3(a.x, o.y - s->h * 0.2f, a.z), v3(b.x, o.y - s->h * 0.2f, b.z), v3(b.x, o.y + s->h * 0.2f, b.z), cc); tri(v3(a.x, o.y - s->h * 0.2f, a.z), v3(b.x, o.y + s->h * 0.2f, b.z), v3(a.x, o.y + s->h * 0.2f, a.z), cc);
        }
        if (V.pos.y > o.y) { uint16_t cc = lit(c, v3(0, 1, 0), dist); float ty = o.y + s->h * 0.2f;
            tri(v3(p[0].x, ty, p[0].z), v3(p[1].x, ty, p[1].z), v3(p[2].x, ty, p[2].z), cc); tri(v3(p[0].x, ty, p[0].z), v3(p[2].x, ty, p[2].z), v3(p[3].x, ty, p[3].z), cc); }
        Vec3 mz = at(o, &m, v3(0, 0, s->d * 2.4f));
        for (int k = -1; k <= 1; k += 2) g_api->scene_add_line(at(o, &m, v3(k * s->w * 0.3f, 0, s->d * 0.8f)), v3_add(mz, v3_scale(m.r[0], k * s->w * 0.3f)), RGB(30, 30, 36));
        break; }
    case ST_DISH: {
        box(s->x - 1.2f, y0, s->z - 1.2f, s->x + 1.2f, y1 * 0.999f, s->z + 1.2f, scale565(wall, 22), roof, dist, 1);
        Vec3 hub = v3(s->x, y1 + 1, s->z), ax = v3_norm(v3(0.5f, 0.6f, 0.62f)), u = v3_norm(v3_cross(ax, v3(0, 1, 0))), w2 = v3_cross(ax, u);
        for (int k = 0; k < 8; k++) {
            float a = k * 0.7854f, b = a + 0.7854f, r = s->w;
            Vec3 pa = v3_add(hub, v3_add(v3_scale(ax, r * 0.35f), v3_add(v3_scale(u, cosf(a) * r), v3_scale(w2, sinf(a) * r))));
            Vec3 pb = v3_add(hub, v3_add(v3_scale(ax, r * 0.35f), v3_add(v3_scale(u, cosf(b) * r), v3_scale(w2, sinf(b) * r))));
            tri(hub, pa, pb, view_fog(scale565(RGB(214, 218, 226), 20 + (k & 1) * 6 + (int)(6 * fmaxf(0, v3_dot(ax, V.sun)))), dist));
        }
        break; }
    case ST_DEPOT: {
        box(x0, y0, z0, x1, y1, z1, scale565(wall, 24), roof, dist, 1);
        static const uint16_t CC[4] = { RGB(190, 70, 50), RGB(60, 110, 170), RGB(200, 170, 60), RGB(70, 140, 90) };
        if (near) for (int k = 0; k < 3; k++) {
            float cx = x0 - 5 - (k & 1) * 3.2f, cz = z0 + 2 + k * (s->d * 2 - 4) / 3;
            box(cx - 1.5f, y0, cz, cx + 1.5f, s->y0 + 3 + ((s->style + k) & 1) * 3, cz + 6, CC[(s->style + k) & 3], scale565(CC[(s->style + k) & 3], 26), dist, 1);
        }
        break; }
    }
    (void)idx;
}
/* things strewn over the open ground, a few to a cell, the same every time you pass: rocks everywhere,
 * and what grows or stands in each kind of place */
static NOINL void decor_draw(void) {
    int cx0 = (int)floorf(V.pos.x / CS), cz0 = (int)floorf(V.pos.z / CS);
    uint16_t rock = rgb3(B->rock);
    for (int j = -11; j <= 11; j++) for (int i = -11; i <= 11; i++) {
        int cx = cx0 + i, cz = cz0 + j;
        uint32_t h = hash32((uint32_t)cx * 73856093u ^ (uint32_t)cz * 19349663u ^ s_seed);
        if ((h & 7) > 2) continue;
        float x = (cx + ((h >> 3) & 255) / 255.0f) * CS, z = (cz + ((h >> 11) & 255) / 255.0f) * CS;
        Vec3 d = v3(x - V.pos.x, 0, z - V.pos.z); float zc = v3_dot(d, V.b.r[2]);
        if (zc < 2 || fabsf(v3_dot(d, V.b.r[0])) > zc * V.tanh + 5) continue;
        float dist = sqrtf(d.x * d.x + d.z * d.z);
        if (dist > 135) continue;
        int site = 0; for (int k = 0; k < s_nsite; k++) { float sx = x - s_site[k].x, sz = z - s_site[k].z; if (sx * sx + sz * sz < s_site[k].r * s_site[k].r * 1.3f) site = 1; }
        if (site) continue;
        float y = world_h(x, z) - 0.3f, sz = 0.9f + ((h >> 19) & 15) * 0.16f, a0 = (h >> 23) * 0.1f;
        int kind = (h >> 28) & 3;                         /* 0, 1 a rock; 2, 3 the place's own */
        float tall = sz * 1.1f; uint16_t c0 = rock, c1 = scale565(rock, 22);
        if (kind >= 2) {
            if (g_biome == 2) { tall = sz * 4.5f; sz *= 1.1f; c0 = RGB(44, 96, 52); c1 = RGB(30, 70, 44); }                 /* a conifer */
            else if (g_biome == 1) { tall = sz * 3.4f; sz *= 0.6f; c0 = RGB(200, 232, 250); c1 = RGB(140, 180, 220); }     /* an ice shard */
            else if (g_biome == 3) { tall = sz * 3.8f; sz *= 0.55f; c0 = RGB(40, 30, 36); c1 = RGB(24, 18, 24); }          /* a basalt spire */
            else if (g_biome == 0) { tall = sz * 0.8f; sz *= 1.3f; c0 = RGB(120, 128, 70); c1 = RGB(92, 100, 56); }        /* dry scrub */
        }
        Vec3 top = v3(x + sz * 0.2f, y + tall, z), p[3];
        for (int k = 0; k < 3; k++) p[k] = v3(x + cosf(a0 + k * 2.094f) * sz, y, z + sinf(a0 + k * 2.094f) * sz);
        for (int k = 0; k < 3; k++) tri(p[k], p[(k + 1) % 3], top, view_fog(k == 0 ? c0 : k == 1 ? c1 : mix565(c0, c1, 16), dist));
    }
}
void world_draw(void) {
    ground_draw();
    decor_draw();
    for (int i = 0; i < g_nst; i++) struct_draw(&g_st[i], i);
}
int world_push(Vec3 *p, float r) {
    int hit = 0;
    for (int i = 0; i < g_nst; i++) {
        const Struct *s = &g_st[i];
        if (!s->alive && s->type != ST_HQ) continue;          /* rubble can be walked over */
        float dx = p->x - s->x, dz = p->z - s->z, ex = s->w + r, ez = s->d + r;
        if (fabsf(dx) >= ex || fabsf(dz) >= ez) continue;
        float px = ex - fabsf(dx), pz = ez - fabsf(dz);
        if (px < pz) p->x += dx > 0 ? px : -px; else p->z += dz > 0 ? pz : -pz;
        hit = 1;
    }
    return hit;
}
float world_ray(Vec3 from, Vec3 dir, float maxd, int *hit_st) {
    float best = maxd; int bi = -1;
    for (int i = 0; i < g_nst; i++) {
        const Struct *s = &g_st[i];
        if (!s->alive) continue;
        float lo[3] = { s->x - s->w, s->y0 - 3, s->z - s->d }, hi[3] = { s->x + s->w, s->y0 + s->h, s->z + s->d };
        float o[3] = { from.x, from.y, from.z }, d[3] = { dir.x, dir.y, dir.z }, t0 = 0, t1 = best; int ok = 1;
        for (int k = 0; k < 3 && ok; k++) {
            if (fabsf(d[k]) < 1e-6f) { if (o[k] < lo[k] || o[k] > hi[k]) ok = 0; continue; }
            float a = (lo[k] - o[k]) / d[k], b = (hi[k] - o[k]) / d[k]; if (a > b) { float t = a; a = b; b = t; }
            if (a > t0) t0 = a; if (b < t1) t1 = b; if (t0 > t1) ok = 0;
        }
        if (ok && t0 < best) { best = t0; bi = i; }
    }
    /* the ground: step along until under it, then close in */
    float step = 8, t = 0, pt = 0;
    while (t < best) {
        t += step; if (t > best) t = best;
        Vec3 p = v3_add(from, v3_scale(dir, t));
        if (p.y < world_h(p.x, p.z)) {
            float a = pt, b = t;
            for (int k = 0; k < 6; k++) { float m = (a + b) * 0.5f; Vec3 q = v3_add(from, v3_scale(dir, m)); if (q.y < world_h(q.x, q.z)) b = m; else a = m; }
            best = a; bi = -1; break;
        }
        pt = t; if (t > 120) step = 16;
    }
    if (hit_st) *hit_st = bi;
    return best;
}
void struct_damage(int i, float dmg) {
    Struct *s = &g_st[i];
    if (!s->alive) return;
    s->hp -= dmg;
    if (s->hp <= 0) {
        s->alive = 0;
        Vec3 c = v3(s->x, s->y0 + s->h * 0.5f, s->z);
        fx_boom(c, fmaxf(s->w, s->h * 0.5f) * 1.3f); fx_boom(v3(s->x + s->w * 0.5f, s->y0 + 3, s->z - s->d * 0.4f), s->w);
        sfx_at(SX_BIGBOOM, c, 1.0f);
    }
}

/* ------------------------------------------------------------ making a world */
void world_gen(uint32_t seed, int biome) {
    s_seed = seed; g_biome = biome % NBIOME; B = &BIOME[g_biome];
    s_nsite = 0; g_nst = 0; s_ox = 1 << 30;
    V.fog = rgb3(B->fog); V.fog0 = 230; V.fog1 = 500;
    V.sun = v3_norm(v3(0.42f, 0.62f, -0.6f));
    g_api->set_background_cb(sky_bg);
    g_api->scene_set_sun(V.sun);
}
int world_site(float x, float z, float r) {
    if (s_nsite >= MAXSITE) return -1;
    float h = raw_h(x, z); if (h < -B->amp * 0.2f) h = -B->amp * 0.2f;
    s_site[s_nsite].x = x; s_site[s_nsite].z = z; s_site[s_nsite].r = r; s_site[s_nsite].h = h;
    s_ox = 1 << 30;
    return s_nsite++;
}
static int add(int type, float x, float z, float w, float d, float h, int side, uint32_t r) {
    if (g_nst >= MAXST) return -1;
    Struct *s = &g_st[g_nst];
    memset(s, 0, sizeof *s);
    s->type = (uint8_t)type; s->x = x; s->z = z; s->w = w; s->d = d; s->h = h; s->side = (uint8_t)side; s->alive = 1; s->style = (uint8_t)(r >> 8);
    s->y0 = site_h(x, z, raw_h(x, z)); s->hp = ST_HP[type] * (0.7f + w * d * h / 4000.0f);
    if (type == ST_TURRET) s->hp = ST_HP[type];
    return g_nst++;
}
/* kind: 0 an outpost, 1 a town, 2 a military base, 3 a works */
void world_town(int site, int kind, int side, uint32_t seed) {
    if (site < 0) return;
    float cx = s_site[site].x, cz = s_site[site].z, R = s_site[site].r;
    uint32_t r = hash32(seed * 2654435761u + 17);
#define NEXT() (r = hash32(r + 0x9E3779B9u))
#define FR() ((NEXT() & 0xFFFF) / 65535.0f)
    if (kind == 1) {                                             /* blocks on a street grid, taller towards the middle */
        float pitch = 44;
        int n = (int)(R / pitch);
        for (int j = -n; j <= n; j++) for (int i = -n; i <= n; i++) {
            float x = cx + i * pitch, z = cz + j * pitch, d = sqrtf((float)(i * i + j * j)) * pitch;
            if (d > R - 14 || FR() < 0.22f) continue;
            float tall = 10 + (1 - d / R) * 34 * (0.5f + FR());
            add(FR() < 0.12f ? ST_TOWER : ST_BLOCK, x + (FR() - 0.5f) * 6, z + (FR() - 0.5f) * 6, FR() < 0.12f ? 5 : 9 + FR() * 6, 9 + FR() * 6, tall, side, NEXT());
        }
    } else if (kind == 2) {                                      /* a walled base: HQ, hangars, tanks, turrets at the corners */
        float w = R * 0.62f;
        for (int k = 0; k < 4; k++) {
            float a = k * 1.5708f, wx = cx + cosf(a) * w, wz = cz + sinf(a) * w;
            if (k == 0) { add(ST_WALL, wx, wz - w * 0.62f, 2, w * 0.36f, 7, side, NEXT()); add(ST_WALL, wx, wz + w * 0.62f, 2, w * 0.36f, 7, side, NEXT()); }   /* a gate in the east wall */
            else add(ST_WALL, wx, wz, (k & 1) ? w : 2, (k & 1) ? 2 : w, 7, side, NEXT());
            float tx = cx + ((k == 0 || k == 3) ? 1 : -1) * (w + 2), tz = cz + (k < 2 ? 1 : -1) * (w + 2);
            add(ST_TURRET, tx, tz, 3.5f, 3.5f, 9, side, NEXT());
        }
        add(ST_HQ, cx - w * 0.4f, cz, 13, 13, 16, side, NEXT());
        add(ST_HANGAR, cx + w * 0.25f, cz - w * 0.5f, 16, 12, 13, side, NEXT()); add(ST_HANGAR, cx + w * 0.25f, cz + w * 0.5f, 16, 12, 13, side, NEXT());
        add(ST_SILO, cx - w * 0.55f, cz - w * 0.6f, 6, 6, 11, side, NEXT()); add(ST_SILO, cx - w * 0.25f, cz - w * 0.6f, 6, 6, 11, side, NEXT());
        add(ST_DISH, cx - w * 0.5f, cz + w * 0.6f, 7, 7, 9, side, NEXT());
    } else if (kind == 3) {                                      /* a works: depots, tanks, a tower */
        for (int k = 0; k < 9; k++) {
            float a = k * 0.7f + FR(), d = R * (0.2f + 0.6f * FR()), x = cx + cosf(a * 2.4f) * d, z = cz + sinf(a * 2.4f) * d;
            int t = k % 3 == 0 ? ST_SILO : k % 3 == 1 ? ST_DEPOT : ST_BLOCK;
            add(t, x, z, t == ST_SILO ? 7 : 12 + FR() * 5, t == ST_SILO ? 7 : 9 + FR() * 4, t == ST_BLOCK ? 14 + FR() * 10 : 9 + FR() * 4, side, NEXT());
        }
        add(ST_TOWER, cx, cz, 4, 4, 34, side, NEXT());
    } else {                                                     /* an outpost */
        add(ST_TOWER, cx, cz, 4, 4, 22, side, NEXT());
        add(ST_BLOCK, cx + 26, cz + 6, 9, 8, 9, side, NEXT()); add(ST_DEPOT, cx - 24, cz - 14, 11, 8, 7, side, NEXT());
        add(ST_TURRET, cx + 8, cz - 34, 3.5f, 3.5f, 9, side, NEXT()); add(ST_TURRET, cx - 12, cz + 36, 3.5f, 3.5f, 9, side, NEXT());
    }
    /* no two buildings on top of each other */
    for (int i = 0; i < g_nst; i++) for (int j = i + 1; j < g_nst; j++) {
        Struct *a = &g_st[i], *b = &g_st[j];
        if (a->type == ST_WALL || b->type == ST_WALL) continue;
        if (fabsf(a->x - b->x) < a->w + b->w + 2 && fabsf(a->z - b->z) < a->d + b->d + 2) { g_st[j] = g_st[--g_nst]; j--; }
    }
#undef NEXT
#undef FR
}
