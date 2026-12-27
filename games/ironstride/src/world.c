/* Ironstride — the procedural planet: terrain from layered noise, flattened where there are
 * buildings; a sky with distant ranges; structures laid out by a seed. */
#include "iron.h"

const Biome BIOME[NBIOME] = {
    /* name      amp  base ridge  low            mid             high            rock            sky top        sky horizon     fog             sun             wall           roof          heat stars mountains peaks trees */
    { "DUST",    50, 260, 0.55f, {168,120,70},  {196,150,92},   {222,186,128},  {120,84,58},    {70,120,196},  {236,206,160},  {226,196,150},  {255,240,200},  {176,160,138}, {110,98,90},   0.02f, 0, 190, {214,184,150}, 0.06f, 0.22f },
    { "TUNDRA",  40, 300, 0.15f, {150,176,196}, {214,226,236},  {246,250,255},  {110,124,146},  {46,84,150},   {196,216,236},  {200,216,232},  {255,255,250},  {120,134,150}, {70,80,96},   -0.05f, 0, 240, {250,252,255}, 0.08f, 0.6f },
    { "VERDANT", 46, 240, 0.25f, {60,112,64},   {96,146,70},    {150,170,96},   {96,96,84},     {64,128,214},  {190,222,236},  {176,206,214},  {255,250,220},  {150,150,144}, {96,70,60},    0.0f,  0, 210, {236,242,250}, 0.14f, 0.85f },
    { "CINDER",  58, 220, 0.8f,  {52,40,44},    {80,56,52},     {120,80,60},    {34,28,34},     {60,16,20},    {226,110,50},   {150,70,44},    {255,170,90},   {96,90,96},    {50,46,54},    0.06f, 0, 250, {56,46,50}, 0.08f, 0.32f },
    { "LUNAR",   34, 320, 0.4f,  {96,98,108},   {132,134,144},  {176,178,188},  {70,72,84},     {2,2,8},       {12,14,26},     {40,42,56},     {255,255,255},  {150,156,170}, {84,90,110},  -0.02f, 1, 140, {196,198,206}, 0.1f, 0.22f },
};
Struct g_st[MAXST];
int g_nst, g_biome;
static uint32_t s_seed;
static const Biome *B = &BIOME[0];
#define MAXSITE 8
static struct { float x, z, r, h; uint8_t kind; } s_site[MAXSITE];
static int s_nsite;

static inline uint16_t rgb3(const uint8_t *c) { return RGB(c[0], c[1], c[2]); }
static float lat(int x, int z, uint32_t s) { return (hash32((uint32_t)x * 374761393u + (uint32_t)z * 668265263u + s) & 0xFFFF) * (1.0f / 65535.0f); }
static float vnoise(float x, float z, uint32_t s) {
    float fx = floorf(x), fz = floorf(z); int xi = (int)fx, zi = (int)fz;
    fx = x - fx; fz = z - fz; fx = fx * fx * (3 - 2 * fx); fz = fz * fz * (3 - 2 * fz);
    float a = lat(xi, zi, s), b = lat(xi + 1, zi, s), c = lat(xi, zi + 1, s), d = lat(xi + 1, zi + 1, s);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fz);
}
static void ground_begin(void);
static int s_ox = 1 << 30, s_oz;          /* the ground rings' centre, in far cells */
/* the mountain ranges: broad ridged massifs where a slow mask says so, held back from where the mission goes */
#define MAXKEEP 14
static struct { float ax, az, bx, bz, r; } s_keep[MAXKEEP];
static int s_nkeep;
void world_keep(Vec3 a, Vec3 b, float r) {
    if (s_nkeep >= MAXKEEP) return;
    s_keep[s_nkeep].ax = a.x; s_keep[s_nkeep].az = a.z; s_keep[s_nkeep].bx = b.x; s_keep[s_nkeep].bz = b.z; s_keep[s_nkeep].r = r; s_nkeep++;
    s_ox = 1 << 30;
}
static float mount_h(float x, float z) {
    float mask = clampf((vnoise(x * (1.0f / 900.0f) + 0.5f, z * (1.0f / 900.0f), s_seed + 504) - 0.24f) * 4.0f, 0, 1);
    if (mask <= 0) return 0;
    float k = 1;                                   /* how far from the nearest stretch kept clear */
    for (int i = 0; i < s_nkeep && k > 0; i++) {
        float ex = s_keep[i].bx - s_keep[i].ax, ez = s_keep[i].bz - s_keep[i].az, l2 = ex * ex + ez * ez;
        float t = l2 > 1 ? clampf(((x - s_keep[i].ax) * ex + (z - s_keep[i].az) * ez) / l2, 0, 1) : 0;
        float dx = x - s_keep[i].ax - ex * t, dz = z - s_keep[i].az - ez * t, d = sqrtf(dx * dx + dz * dz);
        float u = clampf((d - s_keep[i].r) * (1.0f / 170.0f), 0, 1);
        k = fminf(k, u * u * (3 - 2 * u));
    }
    if (k <= 0) return 0;
    float s = 1.0f / 330.0f;
    float n = vnoise(x * s + 11.3f, z * s - 5.1f, s_seed + 501) * 0.6f + vnoise(x * s * 2.2f + 2.0f, z * s * 2.2f, s_seed + 502) * 0.28f + vnoise(x * s * 5.6f, z * s * 5.6f, s_seed + 503) * 0.12f;
    float body = clampf((n - 0.38f) * 4.2f, 0, 1); body = body * body * (3 - 2 * body);       /* a broad base */
    float ridge = 1 - fabsf(2 * vnoise(x * s * 1.7f - 3.0f, z * s * 1.7f + 8.0f, s_seed + 505) - 1);   /* and sharp crests along it */
    return body * (0.62f + 0.38f * ridge * ridge) * mask * k * B->mount;
}
/* the ground before any building site is levelled */
static float raw_h(float x, float z) {
    float s = 1.0f / B->base;
    float n = vnoise(x * s, z * s, s_seed) + 0.42f * vnoise(x * s * 2.4f + 9.1f, z * s * 2.4f - 4.3f, s_seed + 77) + 0.17f * vnoise(x * s * 6.1f, z * s * 6.1f, s_seed + 191) + 0.07f * vnoise(x * (1.0f / 31.0f), z * (1.0f / 31.0f), s_seed + 313);
    n *= (1.0f / 1.66f);
    float r = 1 - fabsf(2 * n - 1);
    n = lerpf(n, r * r, B->ridge);
    return (n - 0.35f) * B->amp + mount_h(x, z);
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
#define FG 26                 /* far: 26 x 26 cells of 48 m, the middle 6 x 6 left to the near ring */
static float s_nh[(NG + 1) * (NG + 1)], s_fh[(FG + 1) * (FG + 1)];
static int s_recast;

static uint16_t ground_at(Vec3 n, float cx2, float y, float cz2) {
    float h = y / B->amp + 0.35f;          /* 0 low .. 1 high */
    int r, g, bl;
    const uint8_t *lo = h < 0.4f ? B->low : B->mid, *hi = h < 0.4f ? B->mid : B->high;
    float t = clampf(h < 0.4f ? h / 0.4f : (h - 0.4f) / 0.45f, 0, 1);
    r = (int)lerpf(lo[0], hi[0], t); g = (int)lerpf(lo[1], hi[1], t); bl = (int)lerpf(lo[2], hi[2], t);
    float steep = clampf((1 - n.y) * 5.0f - 0.25f, 0, 1);
    float bare = clampf((y - B->amp * 0.75f) * (1.0f / 45.0f), 0, 1);                 /* above the hills: bare rock */
    steep = fmaxf(steep, bare * 0.85f);
    r = (int)lerpf(r, B->rock[0], steep); g = (int)lerpf(g, B->rock[1], steep); bl = (int)lerpf(bl, B->rock[2], steep);
    float cap = clampf((y - B->amp * 0.75f - B->mount * 0.42f) * (1.0f / 22.0f), 0, 1) * (1 - 0.7f * clampf((1 - n.y) * 3.0f - 0.6f, 0, 1));   /* the tops, less on the steepest faces */
    r = (int)lerpf(r, B->peak[0], cap); g = (int)lerpf(g, B->peak[1], cap); bl = (int)lerpf(bl, B->peak[2], cap);
    /* broad patches of darker ground, and streaks: bare flats should still look like somewhere */
    float patch = vnoise(cx2 * (1.0f / 64.0f), cz2 * (1.0f / 64.0f), s_seed + 901) * 0.6f + vnoise(cx2 * (1.0f / 23.0f), cz2 * (1.0f / 23.0f), s_seed + 902) * 0.4f;
    patch = clampf((patch - 0.45f) * 3.2f, 0, 1) * 0.45f * (1 - cap);
    r = (int)lerpf(r, B->rock[0], patch); g = (int)lerpf(g, B->rock[1], patch); bl = (int)lerpf(bl, B->rock[2], patch);
    float k = 0.42f + 0.66f * fmaxf(0, v3_dot(n, V.sun));
    r = (int)(r * k); g = (int)(g * k); bl = (int)(bl * k);
    return RGB(r > 255 ? 255 : r, g > 255 ? 255 : g, bl > 255 ? 255 : bl);
}
static uint16_t s_nv[(NG + 1) * (NG + 1)], s_fv[(FG + 1) * (FG + 1)];      /* the ground's colour at each corner */
/* the corners' colours, each lit by the slope of the land round it */
static void corners(const float *h, int n, float cs, int x0, int z0, uint16_t *out) {
    for (int j = 0; j <= n; j++) for (int i = 0; i <= n; i++) {
        int a = i ? i - 1 : 0, b = i < n ? i + 1 : n, c = j ? j - 1 : 0, d = j < n ? j + 1 : n, w = n + 1;
        Vec3 v = v3_norm(v3((h[j * w + a] - h[j * w + b]) / ((b - a) * cs), 1, (h[c * w + i] - h[d * w + i]) / ((d - c) * cs)));
        out[j * w + i] = ground_at(v, (x0 + i) * cs, h[j * w + i], (z0 + j) * cs);
    }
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
    corners(s_nh, NG, CS, nx0, nz0, s_nv); corners(s_fh, FG, FS, fx0, fz0, s_fv); s_recast = 1;
}
float world_h(float x, float z) {
    float gx = x * (1.0f / CS), gz = z * (1.0f / CS);
    float fx = floorf(gx), fz = floorf(gz); int xi = (int)fx, zi = (int)fz;
    fx = gx - fx; fz = gz - fz;
    int nx0 = s_ox * RT - NG / 2, nz0 = s_oz * RT - NG / 2, i = xi - nx0, j = zi - nz0;
    float a, b, c, d;
    if (s_ox != 1 << 30 && i >= 0 && j >= 0 && i < NG && j < NG) { const float *h = &s_nh[j * (NG + 1) + i]; a = h[0]; b = h[1]; c = h[NG + 1]; d = h[NG + 2]; }
    else if (s_ox != 1 << 30) {               /* out in the far ring: its coarse ground, as drawn */
        float hx = x * (1.0f / FS), hz = z * (1.0f / FS), qx = floorf(hx), qz = floorf(hz);
        int fi = (int)qx - (s_ox - FG / 2), fj = (int)qz - (s_oz - FG / 2);
        if (fi >= 0 && fj >= 0 && fi < FG && fj < FG) {
            const float *h = &s_fh[fj * (FG + 1) + fi]; float u = hx - qx, v = hz - qz;
            return u > v ? h[0] + (h[1] - h[0]) * u + (h[FG + 2] - h[1]) * v : h[0] + (h[FG + 2] - h[FG + 1]) * u + (h[FG + 1] - h[0]) * v;
        }
        a = grid_h(xi, zi, CS); b = grid_h(xi + 1, zi, CS); c = grid_h(xi, zi + 1, CS); d = grid_h(xi + 1, zi + 1, CS);
    } else { a = grid_h(xi, zi, CS); b = grid_h(xi + 1, zi, CS); c = grid_h(xi, zi + 1, CS); d = grid_h(xi + 1, zi + 1, CS); }
    /* the same split the drawn cell has: two triangles along the a-d diagonal */
    return fx > fz ? a + (b - a) * fx + (d - b) * fz : a + (d - c) * fx + (c - a) * fz;
}

/* ------------------------------------------------------------ the view: fog, culling, the sky */
View V;
static float s_f;                          /* pixels per unit of tangent */
static float s_pitch, s_yaw;
static int16_t s_hrow;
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
static void sky_ready(void); static void paint_ready(void);
void world_view(void) {
    s_f = 64.0f / V.tanh;
    Vec3 f = V.b.r[2];
    s_pitch = asinf(clampf(f.y, -1, 1)); s_yaw = atan2f(f.x, f.z);
    int hr = (int)(64 + s_f * tanf(s_pitch)); s_hrow = (int16_t)(hr < -200 ? -200 : hr > 400 ? 400 : hr);
    int ox = (int)floorf(V.pos.x / FS + 0.5f), oz = (int)floorf(V.pos.z / FS + 0.5f);
    if (ox != s_ox || oz != s_oz) rings_build(ox, oz);
    sky_ready(); paint_ready();
}
#define tri add_tri
static NOINL void ground_draw(void) {
    int nx0 = s_ox * RT - NG / 2, nz0 = s_oz * RT - NG / 2;
    for (int j = 0; j < NG; j++) for (int i = 0; i < NG; i++) {
        float x = (nx0 + i) * CS, z = (nz0 + j) * CS; const float *h = &s_nh[j * (NG + 1) + i];
        Vec3 ctr = v3(x + CS * 0.5f, h[0], z + CS * 0.5f);
        if (!in_view(ctr, CS)) continue;
        Vec3 a = v3(x, h[0], z), b = v3(x + CS, h[1], z), c = v3(x + CS, h[NG + 2], z + CS), d = v3(x, h[NG + 1], z + CS);
        add_tag(a, b, c, 0, T_LAND); add_tag(a, c, d, 0, T_LAND);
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
        const uint16_t gc = mix565(s_fv[j * (FG + 1) + i], V.fog, 32); add_tag(a, b, c, gc, T_LAND); add_tag(a, c, d, gc, T_LAND);
    }
}

/* ------------------------------------------------------------ shapes built face by face, lit, only the faces turned to the camera */
static int s_tag = T_PLAIN;                                    /* what the faces are made of */
static Vec3 s_dp; static Mat3 s_dm; static float s_dd;          /* the piece being drawn: its foot, its frame, how far */
static inline Vec3 DL(float x, float y, float z) { return at(s_dp, &s_dm, v3(x, y, z)); }
/* a face, lit, if it faces the camera; ctr is a point inside the solid, to tell outside from in */
static void face(Vec3 a, Vec3 b, Vec3 c, Vec3 ctr, uint16_t col) {
    Vec3 n = v3_norm(v3_cross(v3_sub(b, a), v3_sub(c, a)));
    if (v3_dot(n, v3_sub(a, ctr)) < 0) n = v3_scale(n, -1);
    if (v3_dot(n, v3_sub(V.pos, a)) <= 0) return;
    add_tag(a, b, c, view_fog(scale565(col, (int)(13 + 19 * fmaxf(0, v3_dot(n, V.sun)))), s_dd), s_tag);
}
/* a cone of n sides: a ring of radius r at height y0 up to a point at y1 */
static void cone(float y0, float y1, float r, int n, uint16_t col, float rot) {
    Vec3 apex = DL(0, y1, 0), ctr = DL(0, (y0 * 2 + y1) * (1.0f / 3), 0), prev = DL(cosf(rot) * r, y0, sinf(rot) * r);
    for (int k = 1; k <= n; k++) { float a = rot + k * 6.2832f / n; Vec3 p = DL(cosf(a) * r, y0, sinf(a) * r); face(prev, p, apex, ctr, col); prev = p; }
}
/* a tapering post of n sides, r0 at the foot to r1 at the top, and its top */
static void post(float y0, float y1, float r0, float r1, int n, uint16_t col, uint16_t top, float rot) {
    Vec3 ctr = DL(0, (y0 + y1) * 0.5f, 0);
    for (int k = 0; k < n; k++) {
        float a = rot + k * 6.2832f / n, b = a + 6.2832f / n;
        Vec3 p0 = DL(cosf(a) * r0, y0, sinf(a) * r0), p1 = DL(cosf(b) * r0, y0, sinf(b) * r0), q0 = DL(cosf(a) * r1, y1, sinf(a) * r1), q1 = DL(cosf(b) * r1, y1, sinf(b) * r1);
        face(p0, p1, q1, ctr, col); face(p0, q1, q0, ctr, col);
        if (top && k >= 1 && k < n - 1) face(DL(cosf(rot) * r1, y1, sinf(rot) * r1), q0, q1, ctr, top);
    }
}
/* a lumpy round crown (an octahedron, squashed) */
static void crown(float yc, float rx, float ry, uint16_t col, float rot) {
    Vec3 c = DL(0, yc, 0), t = DL(0, yc + ry, 0), bt = DL(0, yc - ry * 0.7f, 0), e[4];
    for (int k = 0; k < 4; k++) { float a = rot + k * 1.5708f; e[k] = DL(cosf(a) * rx, yc, sinf(a) * rx); }
    for (int k = 0; k < 4; k++) { face(e[k], e[(k + 1) & 3], t, c, col); face(e[k], e[(k + 1) & 3], bt, c, scale565(col, 24)); }
}

/* a boulder, or the head of a tree: two uneven rings and a point above and below */
static void blob(Vec3 o, float rx, float ry, int n, uint16_t col, float rot, float rough) {
    Vec3 c = DL(o.x, o.y, o.z), top = DL(o.x, o.y + ry, o.z), bot = DL(o.x, o.y - ry * 0.8f, o.z), p, q, p0, q0; p = q = p0 = q0 = c; const uint16_t under = scale565(col, 23);
    for (int k = 0; k <= n; k++) { const float a = rot + (k % n) * 6.2832f / n, e = 1 + rough * sinf((k % n) * 2.4f + rot * 5), sn = sinf(a) * rx * e, cs = cosf(a) * rx * e;
        Vec3 u = DL(o.x + cs, o.y - ry * 0.25f, o.z + sn), w = DL(o.x + cs * 0.72f, o.y + ry * (0.5f + rough * 0.5f * cosf(k % n * 1.9f)), o.z + sn * 0.72f);
        if (k) { face(p, u, bot, c, under); face(p, u, w, c, col); face(p, w, q, c, col); face(q, w, top, c, col); } p = u; q = w; }
    (void)p0; (void)q0;
}

/* ------------------------------------------------------------ structures */
static const float ST_HP[ST_NTYPE] = { 90, 60, 160, 50, 120, 70, 60, 260, 100, 30, 140 };
static uint16_t lit(uint16_t c, Vec3 n, float dist) { return view_fog(scale565(c, (int)(15 + 17 * fmaxf(0, v3_dot(n, V.sun)))), dist); }
/* a box standing square to the world; only the faces towards the camera are drawn. sides: 0 leaves the walls to the caller */
static void box(float x0, float y0, float z0, float x1, float y1, float z1, uint16_t col, uint16_t topc, float dist, int sides) {
    Vec3 p = V.pos;
    if (p.y > y1) { uint16_t c = lit(topc, v3(0, 1, 0), dist); add_tag(v3(x0, y1, z0), v3(x1, y1, z0), v3(x1, y1, z1), c, T_PLATE); add_tag(v3(x0, y1, z0), v3(x1, y1, z1), v3(x0, y1, z1), c, T_PLATE); }
    if (!sides) return;
    if (p.x < x0) { uint16_t c = lit(col, v3(-1, 0, 0), dist); add_tag(v3(x0, y0, z0), v3(x0, y0, z1), v3(x0, y1, z1), c, T_PLATE); add_tag(v3(x0, y0, z0), v3(x0, y1, z1), v3(x0, y1, z0), c, T_PLATE); }
    if (p.x > x1) { uint16_t c = lit(col, v3(1, 0, 0), dist); add_tag(v3(x1, y0, z0), v3(x1, y0, z1), v3(x1, y1, z1), c, T_PLATE); add_tag(v3(x1, y0, z0), v3(x1, y1, z1), v3(x1, y1, z0), c, T_PLATE); }
    if (p.z < z0) { uint16_t c = lit(col, v3(0, 0, -1), dist); add_tag(v3(x0, y0, z0), v3(x1, y0, z0), v3(x1, y1, z0), c, T_PLATE); add_tag(v3(x0, y0, z0), v3(x1, y1, z0), v3(x0, y1, z0), c, T_PLATE); }
    if (p.z > z1) { uint16_t c = lit(col, v3(0, 0, 1), dist); add_tag(v3(x0, y0, z1), v3(x1, y0, z1), v3(x1, y1, z1), c, T_PLATE); add_tag(v3(x0, y0, z1), v3(x1, y1, z1), v3(x0, y1, z1), c, T_PLATE); }
}
/* one face of a box standing square to the world: 0 -z, 1 +z, 2 -x, 3 +x; u0..u1 the share of its width */
static void band(int face, float x0, float z0, float x1, float z1, float u0, float u1, float a, float b, uint16_t c, int tag) {
    Vec3 p0, p1;
    if (face < 2) { float z = face ? z1 : z0; p0 = v3(lerpf(x0, x1, u0), 0, z); p1 = v3(lerpf(x0, x1, u1), 0, z); }
    else { float x = face == 3 ? x1 : x0; p0 = v3(x, 0, lerpf(z0, z1, u0)); p1 = v3(x, 0, lerpf(z0, z1, u1)); }
    add_tag(v3(p0.x, a, p0.z), v3(p1.x, a, p1.z), v3(p1.x, b, p1.z), c, tag); add_tag(v3(p0.x, a, p0.z), v3(p1.x, b, p1.z), v3(p0.x, b, p0.z), c, tag);
}
/* walls from yb to yt: windows (which the painter puts in, a floor every 5.5 m) between solid corners up to the last whole floor above yf, and plain wall over that */
static NOINL void walls(float x0, float z0, float x1, float z1, float yb, float yf, float yt, uint16_t wall, float dist) {
    static const Vec3 N[4] = { { 0, 0, -1 }, { 0, 0, 1 }, { -1, 0, 0 }, { 1, 0, 0 } };
    Vec3 p = V.pos; const float top = yf + floorf((yt - yf) / 5.5f + 0.1f) * 5.5f, ym = fminf(top, yt - 0.3f), m = dist < 120 ? 0.06f : 0;
    for (int face = 0; face < 4; face++) {
        if (!(face == 0 ? p.z < z0 : face == 1 ? p.z > z1 : face == 2 ? p.x < x0 : p.x > x1)) continue;
        uint16_t c = lit(wall, N[face], dist);
        if (ym > yb) { band(face, x0, z0, x1, z1, m, 1 - m, yb, ym, c, T_WALL); if (m > 0) { const uint16_t e = scale565(c, 28); band(face, x0, z0, x1, z1, 0, m, yb, ym, e, T_PLAIN); band(face, x0, z0, x1, z1, 1 - m, 1, yb, ym, e, T_PLAIN); } }
        band(face, x0, z0, x1, z1, 0, 1, fmaxf(ym, yb), yt, mix565(c, V.fog, 3), T_PLAIN);
    }
}
/* a block with its windows, from y0 to y1; yf: where its lowest floor is */
static void block(float x0, float z0, float x1, float z1, float y0, float yf, float y1, uint16_t wall, uint16_t roof, float dist, int near) {
    (void)near; box(x0, y0, z0, x1, y1, z1, wall, roof, dist, 0); walls(x0, z0, x1, z1, y0, yf, y1, wall, dist);
    if (dist < 110) { const float o = 0.5f; uint16_t e = scale565(wall, 27); box(x0 - o, y1 - 0.2f, z0 - o, x1 + o, y1 + 0.9f, z1 + o, e, roof, dist, 1); }      /* a ledge round the roof */
}
/* a pitched roof along x (ridge at the middle in z), from wall top y to ridge y + h */
static void gable(float x0, float z0, float x1, float z1, float y, float h, uint16_t roof, uint16_t wall, float dist) {
    float zm = (z0 + z1) * 0.5f, o = 0.6f; Vec3 c = v3((x0 + x1) * 0.5f, y + h * 0.3f, zm);
    s_dd = dist;
    face(v3(x0 - o, y, z0 - o), v3(x1 + o, y, z0 - o), v3(x1 + o, y + h, zm), c, roof); face(v3(x0 - o, y, z0 - o), v3(x1 + o, y + h, zm), v3(x0 - o, y + h, zm), c, roof);
    face(v3(x0 - o, y, z1 + o), v3(x1 + o, y, z1 + o), v3(x1 + o, y + h, zm), c, scale565(roof, 28)); face(v3(x0 - o, y, z1 + o), v3(x1 + o, y + h, zm), v3(x0 - o, y + h, zm), c, scale565(roof, 28));
    face(v3(x0, y, z0), v3(x0, y, z1), v3(x0, y + h, zm), c, wall); face(v3(x1, y, z0), v3(x1, y, z1), v3(x1, y + h, zm), c, wall);
}
static NOINL void struct_draw(const Struct *s, int idx) {
    Vec3 ctr = v3(s->x, s->y0 + s->h * 0.5f, s->z);
    float rad = sqrtf(s->w * s->w + s->d * s->d) + s->h * 0.5f;
    if (!in_view(ctr, rad)) return;
    float dist = v3_len(v3_sub(ctr, V.pos));
    if (dist > V.fog1 + rad) return;
    s_dd = dist;
    uint16_t wall = rgb3(B->wall), roof = rgb3(B->roof);
    static const uint16_t TINT[4] = { RGB(255, 255, 255), RGB(236, 214, 190), RGB(196, 210, 226), RGB(214, 204, 214) };
    wall = mix565(scale565(wall, 26 + (s->style & 3) * 2), TINT[(s->style >> 4) & 3], 7);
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
    uint16_t glass = night && (s->style & 4) ? RGB(240, 210, 130) : mix565(RGB(44, 62, 88), RGB(150, 180, 210), (s->style >> 6) * 4);
    uint16_t steel = RGB(60, 62, 70);
    switch (s->type) {
    case ST_BLOCK: case ST_HQ: {
        if (s->h > 24 && (s->style & 8)) {                     /* a tower with a setback: a broad base, a slimmer shaft */
            float split = s->y0 + fmaxf(1, floorf(s->h * 0.42f / 5.5f)) * 5.5f + 0.9f, kx = s->w * 0.68f, kz = s->d * 0.68f;
            block(x0, z0, x1, z1, y0, s->y0, split, wall, roof, dist, near);
            block(s->x - kx, s->z - kz, s->x + kx, s->z + kz, split, s->y0, y1, mix565(wall, glass, 4), roof, dist, near);
            x0 = s->x - kx; x1 = s->x + kx; z0 = s->z - kz; z1 = s->z + kz;
        } else block(x0, z0, x1, z1, y0, s->y0, y1, wall, roof, dist, near);
        if (s->type == ST_HQ) {                                /* a second tier, a mast with a light */
            { float tx0 = s->x - s->w * 0.55f, tz0 = s->z - s->d * 0.55f, tx1 = s->x + s->w * 0.55f, tz1 = s->z + s->d * 0.55f, ty = y1 + s->h * 0.45f;
              block(tx0, tz0, tx1, tz1, y1, s->y0, ty, scale565(wall, 28), roof, dist, near); }
            box(s->x - 0.5f, y1 + s->h * 0.45f, s->z - 0.5f, s->x + 0.5f, y1 + s->h * 0.45f + 12, s->z + 0.5f, steel, RGB(255, 60, 40), dist, 1);
        } else if (near) {                                     /* on the roof: a plant room, a water tank or an aerial */
            float rw = (x1 - x0) * 0.5f, rd = (z1 - z0) * 0.5f, cx = (x0 + x1) * 0.5f, cz = (z0 + z1) * 0.5f;
            int r = (s->style >> 2) & 3;
            if (r == 0 || r == 3) box(cx - rw * 0.45f, y1, cz - rd * 0.2f, cx + rw * 0.1f, y1 + 2.6f, cz + rd * 0.4f, scale565(roof, 24), scale565(roof, 20), dist, 1);
            if (r == 1 || r == 3) { s_dp = v3(cx + rw * 0.45f, y1, cz - rd * 0.4f); s_dm = yaw_frame(0); post(0, 3.2f, 1.6f, 1.6f, 5, RGB(150, 120, 90), RGB(120, 96, 74), 0.3f); }
            if (r == 2) { box(cx - 0.2f, y1, cz - 0.2f, cx + 0.2f, y1 + 9, cz + 0.2f, steel, steel, dist, 1); box(cx - rw * 0.6f, y1, cz + rd * 0.3f, cx + rw * 0.6f, y1 + 1.2f, cz + rd * 0.7f, scale565(roof, 22), scale565(roof, 18), dist, 1); }
        }
        break; }
    case ST_HOUSE: {
        static const uint16_t RF[4] = { RGB(150, 64, 48), RGB(84, 90, 104), RGB(120, 92, 60), RGB(66, 96, 80) };
        uint16_t rc = RF[(s->style >> 2) & 3];
        uint16_t hw = mix565(wall, RGB(230, 220, 200), 10);
        walls(x0, z0, x1, z1, y0, s->y0, y1, hw, dist);
        gable(x0, z0, x1, z1, y1, s->h * 0.6f, rc, hw, dist);
        break; }
    case ST_FACTORY: {
        walls(x0, z0, x1, z1, y0, s->y0, y1, wall, dist);
        int nt = 3; float tw = (x1 - x0) / nt, th = 3.5f; Vec3 c = v3(s->x, y1 + th * 0.4f, s->z);
        for (int k = 0; k < nt; k++) {                          /* a sawtooth roof: north lights and slopes */
            float a = x0 + k * tw, b = a + tw;
            face(v3(a, y1, z0), v3(a, y1, z1), v3(a, y1 + th, z1), c, scale565(glass, 30)); face(v3(a, y1, z0), v3(a, y1 + th, z1), v3(a, y1 + th, z0), c, scale565(glass, 30));
            face(v3(a, y1 + th, z0), v3(a, y1 + th, z1), v3(b, y1, z1), c, roof); face(v3(a, y1 + th, z0), v3(b, y1, z1), v3(b, y1, z0), c, roof);
            face(v3(a, y1, z0), v3(a, y1 + th, z0), v3(b, y1, z0), c, wall); face(v3(a, y1, z1), v3(a, y1 + th, z1), v3(b, y1, z1), c, wall);
        }
        for (int k = 0; k < 1 + (s->style & 1); k++) { s_dp = v3(x1 - 3 - k * 6, y1, z0 + 3); s_dm = yaw_frame(0.4f); post(0, s->h * 1.3f, 1.6f, 1.1f, 5, RGB(130, 84, 70), RGB(30, 26, 26), 0); }
        break; }
    case ST_TOWER:
        box(x0, y0, z0, x1, y1, z1, wall, roof, dist, 1);
        box(x0 - 2, y1, z0 - 2, x1 + 2, y1 + 4, z1 + 2, mix565(glass, wall, 6), roof, dist, 1);
        box(x0 - 2.4f, y1 + 4, z0 - 2.4f, x1 + 2.4f, y1 + 4.6f, z1 + 2.4f, scale565(wall, 22), roof, dist, 1);
        box(s->x - 0.3f, y1 + 4.6f, s->z - 0.3f, s->x + 0.3f, y1 + 13, s->z + 0.3f, steel, RGB(255, 60, 40), dist, 1);
        break;
    case ST_HANGAR: {
        box(x0, y0, z0, x1, s->y0 + s->h * 0.6f, z1, wall, roof, dist, 1);
        /* an arched roof in four strips along the length, and its ends */
        float rh = s->h * 0.4f, ya = s->y0 + s->h * 0.6f; Vec3 c = v3(s->x, ya, s->z);
        float ax[5], ay[5];
        for (int k = 0; k <= 4; k++) { float t = 3.1416f * k / 4; ax[k] = s->x - cosf(t) * s->w; ay[k] = ya + sinf(t) * rh; }
        uint16_t rc = mix565(roof, RGB(150, 156, 160), 10);
        for (int k = 0; k < 4; k++) {
            face(v3(ax[k], ay[k], z0), v3(ax[k + 1], ay[k + 1], z0), v3(ax[k + 1], ay[k + 1], z1), c, rc); face(v3(ax[k], ay[k], z0), v3(ax[k + 1], ay[k + 1], z1), v3(ax[k], ay[k], z1), c, rc);
            face(v3(ax[k], ay[k], z0), v3(ax[k + 1], ay[k + 1], z0), v3(s->x, ya, z0), c, wall); face(v3(ax[k], ay[k], z1), v3(ax[k + 1], ay[k + 1], z1), v3(s->x, ya, z1), c, wall);
        }
        uint16_t door = lit(RGB(40, 44, 54), v3(0, 0, 1), dist);                         /* the doors, on the +z face */
        if (V.pos.z > z1) { tri(v3(s->x - s->w * 0.7f, s->y0, z1 + 0.15f), v3(s->x + s->w * 0.7f, s->y0, z1 + 0.15f), v3(s->x + s->w * 0.7f, ya + rh * 0.4f, z1 + 0.15f), door);
                            tri(v3(s->x - s->w * 0.7f, s->y0, z1 + 0.15f), v3(s->x + s->w * 0.7f, ya + rh * 0.4f, z1 + 0.15f), v3(s->x - s->w * 0.7f, ya + rh * 0.4f, z1 + 0.15f), door); }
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
        for (int k = -1; k <= 1; k += 2) { Vec3 a = at(o, &m, v3(k * s->w * 0.3f, 0, s->d * 0.8f)), b = v3_add(mz, v3_scale(m.r[0], k * s->w * 0.3f)), e = v3_scale(v3_norm(v3_cross(m.r[2], v3_sub(o, V.pos))), 0.28f); const uint16_t g = view_fog(RGB(44, 46, 54), dist);
            tri(v3_add(a, e), v3_sub(a, e), v3_sub(b, e), g); tri(v3_add(a, e), v3_sub(b, e), v3_add(b, e), g); }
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
/* ------------------------------------------------------------ trees, rocks and the like: one at most to a 12 m cell,
 * thick where a slow noise says there is forest, the same every time you pass. Each kind is a few lit faces;
 * only those turned to the camera are drawn, and far off a tree is one simple cone. */
enum { D_NONE, D_ROCK, D_SPIRE, D_PINE, D_BROAD, D_SNOWPINE, D_DEAD, D_SHARD, D_SCRUB };
typedef struct { float x, z, s, yaw; uint8_t kind; } Deco;
static int deco_at(int cx, int cz, Deco *d) {
    uint32_t h = hash32((uint32_t)cx * 73856093u ^ (uint32_t)cz * 19349663u ^ s_seed);
    float x = (cx + 0.1f + ((h >> 3) & 255) * (0.8f / 255.0f)) * CS, z = (cz + 0.1f + ((h >> 11) & 255) * (0.8f / 255.0f)) * CS;
    float forest = clampf((vnoise(x * (1.0f / 170.0f), z * (1.0f / 170.0f), s_seed + 77) - 0.48f) * 3.2f, 0, 1);
    float p = B->tree0 + forest * B->tree1;
    if (((h >> 19) & 1023) * (1.0f / 1023.0f) > p) return 0;
    for (int k = 0; k < s_nsite; k++) { float sx = x - s_site[k].x, sz = z - s_site[k].z; if (sx * sx + sz * sz < s_site[k].r * s_site[k].r * 1.4f) return 0; }
    uint32_t q = hash32(h + 99);
    int pick = q & 7, tree = forest > 0.25f || (q & 8);
    int kind;
    switch (g_biome) {
    case 2: kind = tree ? (pick < 5 ? D_PINE : D_BROAD) : (pick < 4 ? D_BROAD : pick < 6 ? D_SCRUB : D_ROCK); break;      /* verdant */
    case 1: kind = tree ? D_SNOWPINE : (pick < 3 ? D_SHARD : D_ROCK); break;                                           /* tundra */
    case 0: kind = forest > 0.25f ? (pick < 5 ? D_SPIRE : D_ROCK) : (pick < 4 ? D_SCRUB : pick < 7 ? D_ROCK : D_SPIRE); break;   /* dust */
    case 3: kind = tree ? (pick < 4 ? D_DEAD : D_SPIRE) : (pick < 5 ? D_ROCK : D_SPIRE); break;                        /* cinder */
    default: kind = pick < 6 ? D_ROCK : D_SPIRE; break;                                                                /* lunar */
    }
    d->x = x; d->z = z; d->kind = (uint8_t)kind; d->yaw = (q >> 8 & 255) * (6.283f / 255.0f);
    d->s = 0.75f + ((q >> 16) & 255) * (0.6f / 255.0f) + (kind <= D_SPIRE ? 0 : forest * 0.25f);
    return 1;
}
/* trees knocked down: which, which way, and how far over */
#define NFELL 32
static struct { int cx, cz; float t, dx, dz; } s_fell[NFELL];
static int s_nfell, s_nextfell;
static int felled(int cx, int cz) { for (int i = 0; i < s_nfell; i++) if (s_fell[i].cx == cx && s_fell[i].cz == cz) return i; return -1; }
void world_trample(Vec3 p, float r, float yaw, int loud) {
    int c0x = (int)floorf(p.x / CS), c0z = (int)floorf(p.z / CS);
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        Deco d; int cx = c0x + i, cz = c0z + j;
        if (!deco_at(cx, cz, &d) || d.kind == D_ROCK || d.kind == D_SPIRE) continue;
        float dx = d.x - p.x, dz = d.z - p.z;
        if (dx * dx + dz * dz > r * r || felled(cx, cz) >= 0) continue;
        int k = s_nextfell; s_nextfell = (s_nextfell + 1) % NFELL; if (s_nfell < NFELL) s_nfell++;
        float fx = sinf(yaw) + dx * 0.15f, fz = cosf(yaw) + dz * 0.15f, l = sqrtf(fx * fx + fz * fz) + 1e-4f;
        s_recast = 1; s_fell[k].cx = cx; s_fell[k].cz = cz; s_fell[k].t = 0; s_fell[k].dx = fx / l; s_fell[k].dz = fz / l;
        if (loud) sfx(SX_CRUMBLE, 0.3f);
    }
}
static NOINL void deco_draw_one(const Deco *d, int cx, int cz, float dist, float dt) {
    float y = world_h(d->x, d->z);
    if (y > B->amp * 0.75f + B->mount * 0.4f && d->kind != D_ROCK) return;                 /* nothing grows up on the tops */
    s_dd = dist; s_dp = v3(d->x, y - 0.2f, d->z); s_dm = yaw_frame(d->yaw);
    int fi = felled(cx, cz);
    if (fi >= 0) {                                 /* going over, and lying there */
        if (s_fell[fi].t < 1) s_fell[fi].t = fminf(1, s_fell[fi].t + dt * (0.6f + s_fell[fi].t * 2.5f));
        float a = s_fell[fi].t * 1.45f;
        Vec3 up = v3(s_fell[fi].dx * sinf(a), cosf(a), s_fell[fi].dz * sinf(a)), side = v3_norm(v3_cross(up, v3(s_fell[fi].dx, 0, s_fell[fi].dz)));
        if (v3_len2(side) < 0.5f) side = v3(1, 0, 0);
        s_dm.r[1] = up; s_dm.r[0] = side; s_dm.r[2] = v3_cross(side, up);
    }
    const float s = d->s; const int far = dist > 95, mid = dist > 50; const uint16_t rock = rgb3(B->rock), stone = mix565(rock, rgb3(B->mid), 10), bark = RGB(92, 66, 48);
    switch (d->kind) {
    case D_ROCK: s_tag = T_ROCK; if (far) cone(0, 1.5f * s, 1.7f * s, 3, stone, d->yaw); else { blob(v3(0, 0.5f * s, 0), 1.7f * s, 1.25f * s, mid ? 4 : 6, stone, d->yaw, 0.22f); if (!mid) blob(v3(1.7f * s, 0.2f * s, 0.6f * s), 0.8f * s, 0.7f * s, 4, scale565(stone, 28), d->yaw + 1, 0.2f); } break;
    case D_SPIRE: { s_tag = T_ROCK; const uint16_t c = g_biome == 3 ? RGB(52, 42, 48) : stone, t = g_biome == 3 ? RGB(74, 60, 64) : rgb3(B->mid);
        if (mid) { post(0, 7.5f * s, 1.9f * s, 0.8f * s, far ? 3 : 4, c, t, d->yaw); break; }
        post(0, 3.4f * s, 2.3f * s, 1.5f * s, 6, c, t, d->yaw); post(3.4f * s, 7.6f * s, 1.35f * s, 0.7f * s, 5, mix565(c, t, 10), t, d->yaw + 0.5f); blob(v3(2.4f * s, 0.3f * s, 0.8f * s), 0.9f * s, 0.8f * s, 4, c, d->yaw, 0.2f); break; }
    case D_SCRUB: { s_tag = T_LEAF; const uint16_t c = g_biome == 0 ? RGB(134, 138, 76) : RGB(76, 126, 60); if (mid) crown(0.7f * s, 1.9f * s, 1.0f * s, c, d->yaw); else { blob(v3(0, 0.7f * s, 0), 1.5f * s, 1.0f * s, 5, c, d->yaw, 0.2f); blob(v3(1.4f * s, 0.5f * s, 0.5f * s), 1.0f * s, 0.7f * s, 4, scale565(c, 28), d->yaw, 0.2f); } break; }
    case D_SHARD: cone(0, 6.5f * s, 1.1f * s, far ? 3 : 4, RGB(200, 232, 250), d->yaw); if (!far) { s_dm = roll_frame(s_dm, 0.35f); cone(0, 4.4f * s, 0.8f * s, 4, RGB(160, 206, 238), d->yaw + 1.0f); s_dm = roll_frame(s_dm, -0.8f); cone(0, 3.0f * s, 0.6f * s, 3, RGB(180, 220, 246), d->yaw + 2.0f); } break;
    case D_PINE: case D_SNOWPINE: {
        const int snow = d->kind == D_SNOWPINE; const uint16_t g0 = snow ? RGB(44, 82, 66) : RGB(44, 98, 50), g1 = snow ? RGB(240, 246, 252) : RGB(84, 142, 66); const float h = 12.5f * s;
        s_tag = T_LEAF; if (far) { cone(h * 0.08f, h, 2.9f * s, 3, mix565(g0, g1, 12), d->yaw); break; }
        if (mid) { cone(h * 0.14f, h * 0.66f, 3.1f * s, 5, mix565(g0, g1, 6), d->yaw); cone(h * 0.48f, h, 2.1f * s, 4, mix565(g0, g1, 18), d->yaw + 0.4f); break; }
        s_tag = T_ROCK; post(0, h * 0.24f, 0.45f * s, 0.36f * s, 4, bark, 0, d->yaw); s_tag = T_LEAF;
        for (int k = 0; k < 4; k++) { const float y0 = h * (0.15f + 0.19f * k), r = (3.3f - 0.68f * k) * s; cone(y0, k == 3 ? h : y0 + h * 0.36f, r, 7 - k, mix565(g0, g1, (snow ? 5 : 2) + k * (snow ? 8 : 6)), d->yaw + k * 0.9f); }
        break; }
    case D_BROAD: {
        const float h = 10.0f * s; const uint16_t g0 = (cx ^ cz) & 1 ? RGB(82, 136, 58) : RGB(104, 152, 64), g1 = mix565(g0, RGB(176, 200, 96), 8);
        s_tag = T_ROCK; post(0, h * 0.5f, 0.55f * s, 0.38f * s, far ? 3 : 4, bark, 0, d->yaw); s_tag = T_LEAF;
        if (far) { crown(h * 0.64f, 3.7f * s, 3.0f * s, g0, d->yaw); break; }
        if (mid) { blob(v3(0, h * 0.64f, 0), 3.7f * s, 3.0f * s, 5, g0, d->yaw, 0.12f); break; }
        blob(v3(0, h * 0.62f, 0), 3.4f * s, 2.8f * s, 6, g0, d->yaw, 0.12f); blob(v3(1.9f * s, h * 0.76f, 0.9f * s), 2.2f * s, 1.9f * s, 5, g1, d->yaw + 0.7f, 0.12f); blob(v3(-1.8f * s, h * 0.70f, -1.0f * s), 2.1f * s, 1.8f * s, 5, mix565(g0, g1, 14), d->yaw + 2, 0.12f);
        break; }
    case D_DEAD: {
        const float h = 9.0f * s; const uint16_t c = RGB(58, 48, 48);
        s_tag = T_ROCK; post(0, h, 0.55f * s, 0.12f * s, mid ? 3 : 4, c, 0, d->yaw);
        if (!far) for (int k = 0; k < (mid ? 2 : 4); k++) { const float a = k * 2.4f, y0 = h * (0.42f + 0.13f * k), l = (3.0f - 0.45f * k) * s, cs = cosf(a), sn = sinf(a);      /* bare limbs, forked */
            Vec3 e = DL(cs * l, y0 + l * 0.8f, sn * l); const uint16_t q = view_fog(scale565(c, 24 + k * 3), dist); tri(DL(0, y0 - 0.25f * s, 0), DL(0, y0 + 0.25f * s, 0), e, q); if (!mid) tri(DL(cs * l * 0.5f, y0 + l * 0.32f, sn * l * 0.5f), DL(cs * l * 0.5f, y0 + l * 0.5f, sn * l * 0.5f), DL(cosf(a + 0.7f) * l, y0 + l * 0.45f, sinf(a + 0.7f) * l), q); }
        break; }
    }
    s_tag = T_PLAIN;
}
static NOINL void decor_draw(float dt) {
    int cx0 = (int)floorf(V.pos.x / CS), cz0 = (int)floorf(V.pos.z / CS);
    for (int j = -13; j <= 13; j++) for (int i = -13; i <= 13; i++) {
        Deco d; int cx = cx0 + i, cz = cz0 + j;
        if (!deco_at(cx, cz, &d)) continue;
        Vec3 dv = v3(d.x - V.pos.x, 0, d.z - V.pos.z); float zc = v3_dot(dv, V.b.r[2]);
        if (zc < -6 || fabsf(v3_dot(dv, V.b.r[0])) > zc * V.tanh + 10) continue;
        float dist = sqrtf(dv.x * dv.x + dv.z * dv.z);
        if (dist > 158) continue;
        deco_draw_one(&d, cx, cz, dist, dt);
    }
}
/* ------------------------------------------------------------ streets, aprons and yards on the levelled sites */
static void flat_quad(float x0, float z0, float x1, float z1, float y, uint16_t col) {
    Vec3 c = v3((x0 + x1) * 0.5f, y, (z0 + z1) * 0.5f);
    float r = sqrtf((x1 - x0) * (x1 - x0) + (z1 - z0) * (z1 - z0)) * 0.5f;
    if (!in_view(c, r)) return;
    float dist = fmaxf(0, v3_len(v3_sub(c, V.pos)) - r * 0.5f);
    uint16_t k = view_fog(scale565(col, (int)(15 + 17 * V.sun.y)), dist);
    y += dist * dist * 2.0e-5f;                       /* lifted a touch more far off, clear of the ground in the coarse depth buffer */
    add_tag(v3(x0, y, z0), v3(x1, y, z0), v3(x1, y, z1), k, T_PAVED); add_tag(v3(x0, y, z0), v3(x1, y, z1), v3(x0, y, z1), k, T_PAVED);
}
/* a road that lies on the land as it falls away */
static NOINL void road(float x0, float x1, float z, float w, uint16_t col) {
    for (float x = x0; x < x1; x += 6) for (int k = -1; k <= 0; k++) { const float za = z + k * w, zb = za + w, xb = x + 6; Vec3 c = v3(x + 3, 0, za + w * 0.5f); c.y = world_h(c.x, c.z); if (!in_view(c, 8)) continue;
        const float d = v3_len(v3_sub(c, V.pos)), up = 0.32f + d * d * 2.0e-5f; if (d > 260) continue; const uint16_t q = view_fog(scale565(col, (int)(15 + 17 * V.sun.y)), d);
        Vec3 p[4] = { v3(x, 0, za), v3(xb, 0, za), v3(xb, 0, zb), v3(x, 0, zb) }; for (int i = 0; i < 4; i++) p[i].y = world_h(p[i].x, p[i].z) + up; add_tag(p[0], p[1], p[2], q, T_PAVED); add_tag(p[0], p[2], p[3], q, T_PAVED); }
}
static NOINL void sites_draw(void) {
    for (int i = 0; i < s_nsite; i++) {
        float cx = s_site[i].x, cz = s_site[i].z, R = s_site[i].r, y = s_site[i].h + 0.3f;
        float dx = cx - V.pos.x, dz = cz - V.pos.z;
        if (dx * dx + dz * dz > (V.fog1 + R) * (V.fog1 + R)) continue;
        uint16_t asphalt = g_biome == 1 ? RGB(92, 98, 110) : RGB(66, 66, 72), concrete = mix565(RGB(150, 150, 146), rgb3(B->mid), 8);
        switch (s_site[i].kind) {
        case 1: {                                   /* a town: streets between the blocks, both ways */
            float pitch = 44; int n = (int)(R / pitch);
            for (int k = -n; k < n; k++) {
                float off = (k + 0.5f) * pitch, L = sqrtf(fmaxf(0, (R - 8) * (R - 8) - off * off));
                if (L < 10) continue;
                flat_quad(cx + off - 4.5f, cz - L, cx + off + 4.5f, cz + L, y, asphalt);
                flat_quad(cx - L, cz + off - 4.5f, cx + L, cz + off + 4.5f, y + 0.02f, asphalt);
            }
            break; }
        case 2: { float w = R * 0.62f + 4; flat_quad(cx - w, cz - w, cx + w, cz + w, y, concrete); road(cx + w, cx + R * 1.6f, cz, 6, asphalt); break; }
        case 3: { float w = R * 0.74f; flat_quad(cx - w, cz - w, cx + w, cz + w, y, mix565(concrete, asphalt, 12)); break; }
        case 0: flat_quad(cx - 34, cz - 40, cx + 38, cz + 42, y, mix565(concrete, rgb3(B->mid), 14)); break;
        }
    }
}
#include "paint.inc"
/* who throws a shadow: buildings and trees when the land round you changes, mechs in every picture */
static NOINL void casts(void) {
    if (s_recast) {
        s_recast = 0; s_ncast = 0; memset(s_cl, 0, sizeof s_cl); int nx0 = s_ox * RT - NG / 2, nz0 = s_oz * RT - NG / 2;
        for (int i = 0; i < g_nst; i++) { const Struct *s = &g_st[i]; Cast c = { s->x, s->z, s->w, s->d, (s->alive ? s->h : s->h * 0.14f) * s_shk, C_BOX, 0 }; if (s->type == ST_DISH || s->type == ST_SILO) c.w *= 0.85f, c.d *= 0.85f; cast_put(&c, 0); }
        for (int j = 0; j < NG; j++) for (int i = 0; i < NG; i++) { Deco d; if (!deco_at(nx0 + i, nz0 + j, &d) || d.kind == D_ROCK || felled(nx0 + i, nz0 + j) >= 0) continue; static const float H[] = { 0, 1.5f, 7.5f, 12.5f, 12, 12.5f, 9, 6.5f, 1.6f }, W[] = { 0, 1.6f, 1.8f, 3, 3.6f, 3, 0.8f, 1.1f, 1.9f }; Cast c = { d.x, d.z, W[d.kind] * d.s, 0, H[d.kind] * d.s * s_shk, C_TREE, 0 }; cast_put(&c, 0); }
        s_nstill = s_ncast;
    }
    s_ncast = s_nstill; memset(s_cm, 0, sizeof s_cm);
    for (int i = 0; i < MAXMECH; i++) { const Mech *m = &g_mech[i]; if (!m->alive && m->dying <= 0) continue; Cast c = { m->pos.x, m->pos.z, mech_radius(m) * 1.05f, 0, (m->alive ? mech_height(m) : 3) * s_shk, C_MECH, 0 }; cast_put(&c, 1); }
}
void world_draw(void) {
    fx_begin();
    float dt = g_dt;
    casts();
    ground_draw();
    sites_draw();
    decor_draw(dt);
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
        s->alive = 0; s_recast = 1;
        Vec3 c = v3(s->x, s->y0 + s->h * 0.5f, s->z);
        fx_boom(c, fmaxf(s->w, s->h * 0.5f) * 1.3f); fx_boom(v3(s->x + s->w * 0.5f, s->y0 + 3, s->z - s->d * 0.4f), s->w);
        sfx_at(SX_BIGBOOM, c, 0.8f); sfx_at(SX_CRUMBLE, c, 1.0f);
    }
}

/* ------------------------------------------------------------ making a world */
void world_gen(uint32_t seed, int biome) {
    s_seed = seed; g_biome = biome % NBIOME; B = &BIOME[g_biome];
    s_nsite = 0; g_nst = 0; s_ox = 1 << 30; s_nkeep = 0; s_nfell = 0;
    V.fog = rgb3(B->fog); V.fog0 = 260; V.fog1 = 580;
    V.sun = v3_norm(v3(0.42f, 0.62f, -0.6f));
    g_api->set_background_cb(sky_bg);
    g_api->scene_set_sun(V.sun); ground_begin();
}
int world_site(float x, float z, float r) {
    if (s_nsite >= MAXSITE) return -1;
    float h = raw_h(x, z); if (h < -B->amp * 0.2f) h = -B->amp * 0.2f; h = floorf(h / 5.5f + 0.5f) * 5.5f;      /* whole floors: the windows are painted by height */
    world_keep(v3(x, 0, z), v3(x, 0, z), r * 1.7f + 40);
    s_site[s_nsite].x = x; s_site[s_nsite].z = z; s_site[s_nsite].r = r; s_site[s_nsite].h = h; s_site[s_nsite].kind = 255;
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
    s_site[site].kind = (uint8_t)kind;
    uint32_t r = hash32(seed * 2654435761u + 17);
#define NEXT() (r = hash32(r + 0x9E3779B9u))
#define FR() ((NEXT() & 0xFFFF) / 65535.0f)
    if (kind == 1) {                                             /* blocks on a street grid, taller towards the middle */
        float pitch = 44;
        int n = (int)(R / pitch);
        for (int j = -n; j <= n; j++) for (int i = -n; i <= n; i++) {
            float x = cx + i * pitch, z = cz + j * pitch, d = sqrtf((float)(i * i + j * j)) * pitch;
            if (d > R - 14 || FR() < 0.22f) continue;
            if (d > R * 0.58f) {                                  /* the outskirts: a pair of houses to a lot */
                for (int k = 0; k < 2; k++) { float hx = x + (k ? 9 : -9) + (FR() - 0.5f) * 3, hz = z + (FR() - 0.5f) * 10;
                    if (FR() < 0.85f) add(ST_HOUSE, hx, hz, 4.5f + FR() * 1.5f, 3.5f + FR() * 1.5f, 4 + FR() * 2.5f, side, NEXT()); }
                continue;
            }
            float tall = 12 + (1 - d / R) * 40 * (0.5f + FR());
            add(FR() < 0.1f ? ST_TOWER : ST_BLOCK, x + (FR() - 0.5f) * 6, z + (FR() - 0.5f) * 6, FR() < 0.1f ? 5 : 9 + FR() * 6, 9 + FR() * 6, tall, side, NEXT());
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
            int t = k % 3 == 0 ? ST_SILO : k % 3 == 1 ? ST_DEPOT : k < 6 ? ST_FACTORY : ST_BLOCK;
            add(t, x, z, t == ST_SILO ? 7 : t == ST_FACTORY ? 15 + FR() * 4 : 12 + FR() * 5, t == ST_SILO ? 7 : 10 + FR() * 4, t == ST_BLOCK ? 14 + FR() * 10 : t == ST_FACTORY ? 9 + FR() * 3 : 9 + FR() * 4, side, NEXT());
        }
        add(ST_TOWER, cx, cz, 4, 4, 34, side, NEXT());
    } else {                                                     /* an outpost */
        add(ST_TOWER, cx, cz, 4, 4, 22, side, NEXT());
        add(ST_BLOCK, cx + 26, cz + 6, 9, 8, 9, side, NEXT()); add(ST_DEPOT, cx - 24, cz - 14, 11, 8, 7, side, NEXT());
        add(ST_HOUSE, cx + 22, cz - 22, 5, 4, 4.5f, side, NEXT()); add(ST_HOUSE, cx - 26, cz + 18, 5, 4, 4.5f, side, NEXT());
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
#ifdef MOTE_HOST
void world_debug(void) {
    for (int zz = -400; zz <= 1200; zz += 200) {
        fprintf(stderr, "z %5d:", zz);
        for (int xx = -800; xx <= 800; xx += 100) fprintf(stderr, " %4.0f", mount_h((float)xx, (float)zz));
        fprintf(stderr, "\n");
    }
}
#endif
