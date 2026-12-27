/* Ironstride: the picture, dot by dot. Everything is sent to the engine as plain triangles; once a strip of the screen is drawn, paint_strip goes over it, works
 * out from the depth of each dot which place in the world it shows, and paints that place: the land (colour blended smoothly between the corners of the cells, a
 * pattern at two sizes, shadows, footprints and burns, the light of explosions), walls with their windows, leaves, rock; then smoke, fire and beams over it all.
 * What a dot belongs to is told by the lowest bit of its red, green and blue (T_ in iron.h: add_tri sets them).
 * Each core paints the strips it has drawn: the sky, which the engine asks for before each strip, comes first for one and is the sign that the last one is finished. */
#ifdef MOTE_HOST
#define HOT __attribute__((noinline))
#else
#define HOT __attribute__((noinline, section(".ramtext.paint")))      /* runs from memory, not flash */
#endif
#include "ground.h"
#include "fx.h"
#include "cloud.h"
#define TAG 0x0821
static uint8_t s_gt[64 * 64];                                    /* this world's pattern: 0..31 how bright, 25 as it is; 63 glows */
#include "hangar.h"
static uint8_t s_fxt[12 * 1024], s_cloud[64 * 64];               /* fire and smoke: how bright (high four bits) and how solid */
#define WEAR 128
static uint8_t s_wear[WEAR * WEAR];                              /* a metre to a dot round the camera, wrapping: how dark the ground is trodden or burnt */
enum { C_BOX, C_TREE, C_MECH, C_FIRE };
typedef struct { float x, z, w, d, l; uint8_t kind; uint16_t col; } Cast;   /* what throws a shadow (l: how long), or a light on the ground */
#define NCAST 200
#define NMOVE 40
static Cast s_cast[NCAST]; static int s_ncast, s_nstill;         /* still things first, then what moves */
static uint8_t s_cl[NG * NG][4], s_cm[NG * NG][3];               /* which of them reach each near cell */
static float s_shx, s_shz, s_shk; static int s_recast;           /* which way shadows fall, and how far for each metre of height */
static void ground_begin(void) {
    for (int i = 0; i < 64 * 64; i++) { int g = mote_img_texel(&ground_img, g_biome * 64 + (i & 63), i >> 6) >> 5 & 63; s_gt[i] = (uint8_t)(g >= 62 ? 63 : g * 25 / 43 > 31 ? 31 : g * 25 / 43); }
    for (int i = 0; i < 12 * 1024; i++) { int t = mote_img_texel(&fx_img, i & 31, i >> 5); s_fxt[i] = (uint8_t)((t >> 12) << 4 | (t >> 7 & 15)); }
    for (int i = 0; i < 4096; i++) s_cloud[i] = (uint8_t)(mote_img_texel(&cloud_img, i & 63, i >> 6) & 31);
    memset(s_wear, 0, sizeof s_wear); float l = sqrtf(V.sun.x * V.sun.x + V.sun.z * V.sun.z); s_shx = -V.sun.x / l; s_shz = -V.sun.z / l; s_shk = l / V.sun.y; s_ncast = s_nstill = 0; s_recast = 1;
}
void ground_mark(Vec3 p, float r, int dark) {                    /* a round mark: a footprint, a burn */
    int x0 = (int)floorf(p.x - r), x1 = (int)ceilf(p.x + r), z0 = (int)floorf(p.z - r), z1 = (int)ceilf(p.z + r);
    for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) {
        float dx = x + 0.5f - p.x, dz = z + 0.5f - p.z, d = (dx * dx + dz * dz) / (r * r); if (d > 1.15f) continue;
        int k = (int)(dark * (d > 0.5f ? (1.15f - d) * 1.5f : 1)); uint8_t *w = &s_wear[(z & (WEAR - 1)) * WEAR + (x & (WEAR - 1))]; if (*w < k) *w = (uint8_t)k;
    }
}
static NOINL void cast_put(const Cast *c, int moving) {          /* note it in every cell it can reach */
    if (s_ncast >= (moving ? NCAST : NCAST - NMOVE)) return;
    int id = s_ncast + 1; float r = c->kind == C_BOX ? 0 : c->w, ex = s_shx * c->l, ez = s_shz * c->l, bx = c->kind == C_BOX ? c->w : r, bz = c->kind == C_BOX ? c->d : r;
    int nx0 = s_ox * RT - NG / 2, nz0 = s_oz * RT - NG / 2, hit = 0;
    int i0 = (int)floorf((c->x - bx + fminf(0, ex)) / CS) - nx0, i1 = (int)floorf((c->x + bx + fmaxf(0, ex)) / CS) - nx0, j0 = (int)floorf((c->z - bz + fminf(0, ez)) / CS) - nz0, j1 = (int)floorf((c->z + bz + fmaxf(0, ez)) / CS) - nz0;
    for (int j = j0 < 0 ? 0 : j0; j <= j1 && j < NG; j++) for (int i = i0 < 0 ? 0 : i0; i <= i1 && i < NG; i++) {
        if (c->kind != C_FIRE) { float mx = (nx0 + i + 0.5f) * CS - c->x, mz = (nz0 + j + 0.5f) * CS - c->z, across = fabsf(mx * s_shz - mz * s_shx); if (across > fabsf(bx * s_shz) + fabsf(bz * s_shx) + CS * 0.71f) continue; }
        uint8_t *q = moving ? s_cm[j * NG + i] : s_cl[j * NG + i]; int n = moving ? 3 : 4; for (int k = 0; k < n; k++) if (!q[k]) { q[k] = (uint8_t)id; hit = 1; break; }
    }
    if (hit) s_cast[s_ncast++] = *c;
}
/* a mech's shadow, from its feet (left) to its head: 16 steps along, 16 across */
static const uint16_t MECH_SH[16] = { 0x1C38, 0x1C38, 0x0C30, 0x0C30, 0x0E70, 0x0E70, 0x0FF0, 0x07E0, 0x6FF6, 0x7FFE, 0x7FFE, 0x7FFE, 0x3FFC, 0x0FF0, 0x03C0, 0x03C0 };
static int cast_hit(const Cast *c, float x, float z) {
    float dx = x - c->x, dz = z - c->z;
    if (c->kind == C_BOX) {                                      /* is there a height at which the way to the sun goes through the box? */
        float t0 = 0, t1 = c->l;
        if (s_shx > 0.01f || s_shx < -0.01f) { float a = (dx - c->w) / s_shx, b = (dx + c->w) / s_shx; if (a > b) { float t = a; a = b; b = t; } if (a > t0) t0 = a; if (b < t1) t1 = b; } else if (fabsf(dx) > c->w) return 0;
        if (s_shz > 0.01f || s_shz < -0.01f) { float a = (dz - c->d) / s_shz, b = (dz + c->d) / s_shz; if (a > b) { float t = a; a = b; b = t; } if (a > t0) t0 = a; if (b < t1) t1 = b; } else if (fabsf(dz) > c->d) return 0;
        return t0 < t1;
    }
    float along = dx * s_shx + dz * s_shz, ac = dx * s_shz - dz * s_shx;
    if (c->kind == C_TREE) { if (along < -1 || along > c->l) return 0; return fabsf(ac) < (along < c->l * 0.22f ? 0.5f : c->w * (1.05f - along / c->l) * 1.25f); }
    if (along < 0) return dx * dx + dz * dz < c->w * c->w * 0.35f;
    if (along >= c->l) return 0; int a = (int)(along * 16 / c->l), b = (int)((ac / c->w + 1) * 8); return b >= 0 && b < 16 && (MECH_SH[a] >> b & 1);
}
#define SPLAY(c) (((c) | (uint32_t)(c) << 16) & 0x07E0F81Fu)      /* the three colours apart, so that one sum does all */
#define M3 0x07E0F81Fu
static inline uint32_t mix3(uint32_t a, uint32_t b, uint32_t t) { return (a * (32 - t) + b * t) >> 5 & M3; }
static inline uint32_t add3(uint32_t a, uint32_t b, uint32_t t) {        /* light on top of light: each colour stops at full */
    uint32_t s = a + ((b * t) >> 5 & M3), m1 = s & 0x10020u, m2 = s & 0x08000000u; return (s | (m1 - (m1 >> 5)) | (m2 - (m2 >> 6))) & M3;
}
#define DK (65535.0f * 0.4f)
static uint8_t s_wf[64], s_wc[64], s_ww[64], s_fk[80]; static uint32_t s_fogc, s_glass[4];
static uint32_t s_glassk; static float s_pt[2];                                             /* how far the clouds have drifted */

/* ---- smoke, fire, glows and beams: noted down while the world moves on, drawn strip by strip */
enum { X_PUFF, X_FIRE, X_GLOW, X_BEAM };
typedef struct { int16_t x0, x1, y0, y1; uint16_t d; uint8_t kind, f, k; uint16_t c0, c1; float ax, ay, bx, by, da, db, w; } Fx;
#define NFX 150
static Fx s_fx[NFX]; static int s_nfx, s_fxarea;
void fx_begin(void) { s_nfx = 0; s_fxarea = 0; }
static Fx *fx_new(int kind, float x0, float x1, float y0, float y1) {
    if (s_nfx >= NFX || x1 < 0 || y1 < 0 || x0 > 127 || y0 > 127) return 0;
    Fx *q = &s_fx[s_nfx++]; q->kind = (uint8_t)kind; q->x0 = (int16_t)fmaxf(x0, 0); q->x1 = (int16_t)fminf(x1, 127); q->y0 = (int16_t)fmaxf(y0, 0); q->y1 = (int16_t)fminf(y1, 127); return q;
}
static int fx_at(Vec3 p, float *x, float *y, float *z) { Vec3 d = v3_sub(p, V.pos); *z = v3_dot(d, V.b.r[2]); if (*z < 0.6f) return 0; *x = 63.5f + s_f * v3_dot(d, V.b.r[0]) / *z; *y = 63.5f - s_f * v3_dot(d, V.b.r[1]) / *z; return 1; }
static void fx_ball(int kind, Vec3 p, float size, int f, uint16_t c0, uint16_t c1, float solid) {
    float x, y, z; if (!fx_at(p, &x, &y, &z)) return; float r = size * 0.5f * s_f / z; if (r < 0.6f) r = 0.6f; if (kind != X_PUFF && r > 44) r = 44;
    if (kind == X_PUFF) { solid *= clampf((z - 3) / 9, 0, 1); if (s_fxarea > 26000) return; }                  /* no blinding the pilot, and only so much smoke at once */
    int k = (int)(solid * 32); if (k <= 0) return; if (k > 32) k = 32;
    Fx *q = fx_new(kind, x - r, x + r, y - r, y + r); if (!q) return; if (kind != X_GLOW) s_fxarea += (q->x1 - q->x0 + 1) * (q->y1 - q->y0 + 1);
    const float d = DK / z; q->d = (uint16_t)(d > 65000 ? 65000 : d); q->f = (uint8_t)f; q->k = (uint8_t)k; q->ax = x; q->ay = y; q->w = r;
    int h = z > V.fog0 ? (int)(32 * clampf((z - V.fog0) / (V.fog1 - V.fog0), 0, 1)) : 0; q->c0 = kind == X_PUFF ? mix565(c0, V.fog, h) : c0; q->c1 = kind == X_PUFF ? mix565(c1, V.fog, h) : c1;
}
void fx_puff(Vec3 p, float size, int f, uint16_t dark, uint16_t light, float solid) { fx_ball(X_PUFF, p, size, 6 + (f & 3), dark, light, solid); }
void fx_fire(Vec3 p, float size, int f, float solid) { fx_ball(X_FIRE, p, size, f, 0, 0, solid); }
void fx_glow(Vec3 p, float size, uint16_t col, float much) { fx_ball(X_GLOW, p, size, 0, col, 0, much); }
void fx_beam(Vec3 a, Vec3 b, float wide, uint16_t col, float much) {
    Vec3 da = v3_sub(a, V.pos), db = v3_sub(b, V.pos); float za = v3_dot(da, V.b.r[2]), zb = v3_dot(db, V.b.r[2]); if (za < 0.7f && zb < 0.7f) return;
    if (za < 0.7f) a = v3_add(a, v3_scale(v3_sub(b, a), (0.7f - za) / (zb - za))); else if (zb < 0.7f) b = v3_add(b, v3_scale(v3_sub(a, b), (0.7f - zb) / (za - zb)));
    float x0, y0, x1, y1; fx_at(v3_add(a, v3_scale(V.b.r[2], 0.01f)), &x0, &y0, &za); fx_at(v3_add(b, v3_scale(V.b.r[2], 0.01f)), &x1, &y1, &zb);
    float r0 = clampf(wide * s_f / za, 1.1f, 7), r1 = clampf(wide * s_f / zb, 1.1f, 7), r = fmaxf(r0, r1); int k = (int)(much * 32); if (k <= 0) return;
    Fx *q = fx_new(X_BEAM, fminf(x0, x1) - r, fmaxf(x0, x1) + r, fminf(y0, y1) - r, fmaxf(y0, y1) + r); if (!q) return;
    q->ax = x0; q->ay = y0; q->bx = x1; q->by = y1; q->da = DK / za; q->db = DK / zb; q->w = r0; q->d = (uint16_t)(r1 * 256); q->c0 = col; q->k = (uint8_t)(k > 32 ? 32 : k);
}
static uint32_t s_ramp[24];                                       /* the colours of fire, from soot to white */
static HOT void fx_strip(uint16_t *fb, const uint16_t *dep, int ya, int yb) {
    for (int n = 0; n < s_nfx; n++) {
        const Fx *q = &s_fx[n]; if (q->y1 < ya || q->y0 >= yb) continue; const int y0 = q->y0 > ya ? q->y0 : ya, y1 = q->y1 < yb - 1 ? q->y1 : yb - 1;
        if (q->kind <= X_FIRE) {
            uint32_t lut[16]; if (q->kind == X_PUFF) { const uint32_t a = SPLAY(q->c0), b = SPLAY(q->c1); for (int i = 0; i < 16; i++) lut[i] = mix3(a, b, (uint32_t)(i * 2 + 1)); } else for (int i = 0; i < 16; i++) lut[i] = s_ramp[i];
            const uint8_t *T = s_fxt + q->f * 1024; const int st = (int)(32 * 65536 / (q->w * 2)), u0 = (int)((q->x0 - q->ax + q->w) * st); int v = (int)((y0 - q->ay + q->w) * st); const int soft = (q->d >> 3) + 1, si = 32768 / soft; const uint32_t k = q->k;
            for (int y = y0; y <= y1; y++, v += st) { uint16_t *row = fb + y * 128; const uint16_t *dr = dep + y * 128; const int vv = v >> 16; if (vv < 0 || vv > 31) continue; const uint8_t *t = T + vv * 32; int u = u0;
                for (int x = q->x0; x <= q->x1; x++, u += st) { const int e = q->d - dr[x]; if (e <= 0) continue; const unsigned uu = (unsigned)(u >> 16); if (uu > 31) continue; const int a = t[uu]; if (!(a & 15)) continue;
                    uint32_t o = (uint32_t)(a & 15) * k >> 4; if (e < soft) o = o * (uint32_t)(e * si >> 10) >> 5; const uint32_t c = mix3(SPLAY(row[x]), lut[a >> 4], o); row[x] = (uint16_t)(c | c >> 16); } }
        } else if (q->kind == X_GLOW) {
            const uint32_t c = SPLAY(q->c0); const float ir = 1 / (q->w * q->w), k = q->k;
            for (int y = y0; y <= y1; y++) { uint16_t *row = fb + y * 128; const uint16_t *dr = dep + y * 128; const float dy = y - q->ay, ry = 1 - dy * dy * ir; if (ry <= 0) continue;
                for (int x = q->x0; x <= q->x1; x++) { const float dx = x - q->ax, r = ry - dx * dx * ir; if (r <= 0 || dr[x] > q->d) continue; const uint32_t o = add3(SPLAY(row[x]), c, (uint32_t)(r * r * k)); row[x] = (uint16_t)(o | o >> 16); } }
        } else {
            const float dx = q->bx - q->ax, dy = q->by - q->ay, l2 = dx * dx + dy * dy + 0.01f, il = 1 / sqrtf(l2), i2 = 1 / l2, sx = dy * il, tx = dx * i2, w1 = q->d * (1 / 256.0f), R = fmaxf(q->w, w1); const uint32_t c = SPLAY(q->c0); const float k = q->k;
            for (int y = y0; y <= y1; y++) { uint16_t *row = fb + y * 128; const uint16_t *dr = dep + y * 128; const float py = y - q->ay; int xa = q->x0, xb = q->x1;
                if (sx > 0.02f || sx < -0.02f) { const float m = q->ax + py * dx / dy, h = R / fabsf(sx); if (m - h > xa) xa = (int)(m - h); if (m + h < xb) xb = (int)(m + h) + 1; }
                float s = (xa - q->ax) * sx - py * dx * il, t = (xa - q->ax) * tx + py * dy * i2;
                for (int x = xa; x <= xb; x++, s += sx, t += tx) { if (t < 0 || t > 1) continue; const float w = q->w + (w1 - q->w) * t, r = 1 - s * s / (w * w); if (r <= 0 || dr[x] > q->da + (q->db - q->da) * t) continue;
                    uint32_t o = add3(SPLAY(row[x]), c, (uint32_t)(r * k)); if (r > 0.72f) o = add3(o, M3, (uint32_t)((r - 0.72f) * 2.6f * k)); row[x] = (uint16_t)(o | o >> 16); } }
        }
    }
}
/* ---- the world */
static HOT void paint_strip(uint16_t *fb, int ya, int yb) {
    const uint16_t *dep = g_api->depth_buffer(); if (!dep) return;
    const float nx0 = (float)(s_ox * RT - NG / 2), nz0 = (float)(s_oz * RT - NG / 2), fx0 = (float)(s_ox - FG / 2), fz0 = (float)(s_oz - FG / 2), is = 1 / s_f; const uint32_t fog = s_fogc, hot = SPLAY(RGB(255, 120, 30));
    for (int y = ya; y < yb; y++) {
        const float v = (63.5f - y) * is, ax = V.b.r[2].x + V.b.r[1].x * v, ay = V.b.r[2].y + V.b.r[1].y * v, az = V.b.r[2].z + V.b.r[1].z * v, sx = V.b.r[0].x * is, sy = V.b.r[0].y * is, sz = V.b.r[0].z * is; uint16_t *row = fb + y * 128; const uint16_t *dr = dep + y * 128;
        for (int x = 0; x < 128; x++) {
            const uint32_t px = row[x], tag = px & TAG; if (tag == T_PLAIN || !dr[x]) continue;
            const float z = DK / dr[x], u = x - 63.5f, wx = V.pos.x + (ax + sx * u) * z, wz = V.pos.z + (az + sz * u) * z; const int zi = z < 252 ? (int)(z * 0.25f) : 63; uint32_t c;
            if (tag != T_LAND && tag != T_PAVED) {
                const int far = s_ww[zi]; if (!far) continue; const float wy = V.pos.y + (ay + sy * u) * z; c = SPLAY(px); int k;
                if (tag == T_LEAF || tag == T_ROCK) {
                    const float q = tag == T_LEAF ? 2.6f : 1.5f; const int g = s_gt[((int)(wy * q + wz * 1.7f) & 63) << 6 | ((int)((wx - wz * 0.6f) * q) & 63)]; k = 26 + ((g == 63 ? 0 : g - 25) * (tag == T_LEAF ? 34 : 20) * far >> 8);
                } else {
                    const float al = wx + wz; const int a = (int)((al + 8192) * 8), h = (int)((wy + 1100) * 8), g = s_gt[(h >> 1 & 63) << 6 | (a >> 1 & 63)]; k = 26 + ((g == 63 ? 0 : g - 25) * 5 * far >> 8);
                    if (tag == T_WALL) { const int col = a / 27, cu = a - col * 27, fl = h / 44, cv = h - fl * 44;                       /* a window every 3.4 m, a floor every 5.5 */
                        if (cu >= 6 && cu < 22 && cv >= 12 && cv < 32) { const uint32_t hs = (uint32_t)(col * 73856093 ^ fl * 19349663) * 2654435761u; const int lit = (hs >> 28) < s_glassk;
                            c = mix3(c, lit ? s_glass[2 + (hs >> 27 & 1)] : mix3(s_glass[0], s_glass[1], (uint32_t)((cv - 12) + (hs >> 26 & 7))), (uint32_t)far * 2 > 32 ? 32 : (uint32_t)far * 2); k = 26; }
                        else if (cv >= 9 && cv < 12) k += far >> 2; else if (cv < 2) k -= far >> 1; }                                    /* a sill, and a line between floors */
                    else { if ((a & 31) < 2 || (h & 31) < 2) k -= far >> 1; else if ((h & 31) < 4) k += far >> 3; }                        /* plates */
                }
                k = k < 4 ? 4 : k > 32 ? 32 : k; c = (c * (uint32_t)k) >> 5 & M3; c = add3(c, c, 6); row[x] = (uint16_t)(c | c >> 16); continue;
            }
            const int land = tag == T_LAND; int k = 25, near = 0, cell = 0; float gx = wx * (1 / CS) - nx0, gz = wz * (1 / CS) - nz0; const uint16_t *q; int st;
            if (gx >= 0 && gz >= 0 && gx < NG && gz < NG) { near = 1; int i = (int)gx, j = (int)gz; cell = j * NG + i; q = &s_nv[j * (NG + 1) + i]; st = NG + 1; gx -= i; gz -= j; }
            else { gx = wx * (1 / FS) - fx0; gz = wz * (1 / FS) - fz0; if (gx < 0 || gz < 0 || gx >= FG || gz >= FG) continue; int i = (int)gx, j = (int)gz; q = &s_fv[j * (FG + 1) + i]; st = FG + 1; gx -= i; gz -= j; }
            if (land) { const uint32_t a = (uint32_t)(gx * 32), b = (uint32_t)(gz * 32); c = mix3(mix3(SPLAY(q[0]), SPLAY(q[1]), a), mix3(SPLAY(q[st]), SPLAY(q[st + 1]), a), b); } else c = SPLAY(px);
            int glow = 0; const int g = s_gt[((int)(wz * 0.55f) & 63) << 6 | ((int)(wx * 0.55f) & 63)], fine = s_wf[zi];
            if (land) { if (g == 63) { glow = s_wc[zi]; k -= 8 * s_wc[zi] >> 4; } else k += (g - 25) * s_wc[zi] >> 4; }
            if (fine) { const int f = s_gt[((int)(wz * 4) & 63) << 6 | ((int)(wx * 4) & 63)]; if (!land) k += (f - 25) * fine >> 6; else if (f == 63) { k -= 8 * fine >> 4; if (glow < fine) glow = fine; } else k += (f - 25) * fine >> 4; }
            uint32_t lx = 0, lc = 0;
            if (near) {
                if (z < 62) k -= s_wear[((int)(wz + 4096) & (WEAR - 1)) * WEAR + ((int)(wx + 4096) & (WEAR - 1))];
                const uint8_t *l = s_cl[cell]; int dark = 0; for (int n = 0; n < 4 && l[n] && !dark; n++) dark = cast_hit(&s_cast[l[n] - 1], wx, wz);
                l = s_cm[cell]; for (int n = 0; n < 3 && l[n]; n++) { const Cast *p = &s_cast[l[n] - 1]; if (p->kind == C_FIRE) { const float dx = wx - p->x, dz = wz - p->z, d = 1 - (dx * dx + dz * dz) * p->l; if (d > 0) { const uint32_t s = (uint32_t)(d * d * p->d); if (s > lx) lx = s, lc = SPLAY(p->col); } } else if (!dark) dark = cast_hit(p, wx, wz); }
                if (dark) k = k * 17 >> 5;
            }
            k = k < 3 ? 3 : k > 31 ? 31 : k; c = (c * (uint32_t)k) >> 5 & M3; if (glow) c = mix3(c, hot, (uint32_t)glow * 2); if (lx) c = add3(c, lc, lx);
            if (land) { const int fi = (int)(z * (1 + u * u * is * is * 0.42f) * 0.125f); const uint32_t h = s_fk[fi > 79 ? 79 : fi]; if (h) c = mix3(c, fog, h); }
            row[x] = (uint16_t)(c | c >> 16);
        }
    }
    fx_strip(fb, dep, ya, yb);
}
static int8_t s_ly0[2] = { -1, -1 }; static int16_t s_ly1[2];
static inline int core(void) {
#if defined(MOTE_HOST) || !defined(__arm__)      /* a computer or a phone, the PC collection too, draws it all in one go */
    return 0;
#else
    return (int)(*(volatile uint32_t *)0xD0000000u & 1);
#endif
}
/* the last strips, once the picture is complete */
void paint_finish(uint16_t *fb) { for (int i = 0; i < 2; i++) if (s_ly0[i] >= 0) { paint_strip(fb, s_ly0[i], s_ly1[i]); s_ly0[i] = -1; } }
/* before a picture: what every dot will need */
static NOINL void paint_ready(void) {
    s_fogc = SPLAY(V.fog); s_pt[0] += g_dt * 0.35f; s_pt[1] += g_dt * 0.12f;
    static float made = -1; static int madeb = -1; if (made == V.fog0 && madeb == g_biome) return; made = V.fog0; madeb = g_biome;
    for (int i = 0; i < 64; i++) { float z = i * 4.0f; s_wf[i] = (uint8_t)(16 * clampf(1.15f - z / 60, 0, 1)); s_wc[i] = (uint8_t)(16 * clampf(0.35f + z / 60, 0, 1) * clampf(1.4f - z / 330, 0, 1)); s_ww[i] = (uint8_t)(16 * clampf(1.5f - z / 130, 0, 1)); }
    for (int i = 0; i < 80; i++) s_fk[i] = (uint8_t)(32 * clampf((i * 8.0f - V.fog0) / (V.fog1 - V.fog0), 0, 1));
    for (int i = 0; i < 16; i++) { float h = i / 15.0f; s_ramp[i] = SPLAY(RGB((int)(255 * clampf(0.12f + h * 2.6f, 0, 1)), (int)(255 * clampf(0.09f + h * h * 1.6f, 0, 1)), (int)(255 * clampf(0.08f + (h - 0.62f) * 2.6f, 0, 1)))); }
    const int night = g_biome >= 3; uint16_t sky = mix565(rgb3(B->sky_hor), rgb3(B->sky_top), 12); s_glassk = night ? 6 : 0;
    s_glass[0] = SPLAY(night ? RGB(18, 20, 30) : RGB(36, 48, 66)); s_glass[1] = SPLAY(night ? RGB(44, 44, 58) : mix565(RGB(60, 80, 104), sky, 22)); s_glass[2] = SPLAY(RGB(255, 206, 110)); s_glass[3] = SPLAY(RGB(214, 150, 70));
}
/* ---- the sky: its colours, the sun or a moon, clouds on a level high overhead, and ranges of hills far off */
typedef struct { uint8_t cover, thick; uint8_t lit[3], dark[3]; float size, r; uint8_t moon[3]; float maz, mel; } Sky;      /* cover: how high a cloud has to be to show (62 none) */
static const Sky SKY[NBIOME] = {
    { 34, 3, { 255, 236, 204 }, { 214, 170, 128 }, 1.7f, 11, { 226, 206, 186 }, 2.2f, 0.42f },
    { 27, 3, { 246, 250, 255 }, { 142, 164, 194 }, 1.0f, 0, { 0, 0, 0 }, 0, 0 },
    { 31, 5, { 255, 255, 255 }, { 152, 178, 208 }, 1.2f, 0, { 0, 0, 0 }, 0, 0 },
    { 25, 4, { 236, 112, 52 }, { 62, 26, 28 }, 1.1f, 0, { 0, 0, 0 }, 0, 0 },
    { 62, 0, { 0, 0, 0 }, { 0, 0, 0 }, 1, 25, { 92, 150, 214 }, 0.5f, 0.30f },
};
static uint8_t s_h1[128], s_h2[128]; static uint16_t s_c1[128], s_c2[128]; static float s_sun[3], s_moon[3];
static void ranges(void) {
    const uint16_t rock = rgb3(B->rock), mid = rgb3(B->mid), peak = rgb3(B->peak), fog = V.fog;
    for (int L = 0; L < 2; L++) { uint8_t *H = L ? s_h2 : s_h1; uint16_t *C = L ? s_c2 : s_c1; float was = 0;
        for (int x = -1; x < 128; x++) { const float az = s_yaw + atanf((x - 64) / s_f), a = L ? az * 1.3f + 4 : az;
            float n = vnoise(a * 4.0f, 3.7f, s_seed + 5) * 0.62f + vnoise(a * 11.0f, 1.2f, s_seed + 6) * 0.26f + vnoise(a * 37.0f, 7.2f, s_seed + 7) * 0.12f; n = L ? 0.012f + 0.075f * n : 0.02f + 0.17f * n * n * (0.6f + B->ridge * 0.6f);
            const float slope = n - was; was = n; if (x < 0) continue; int r = s_hrow - (int)(n * s_f); H[x] = (uint8_t)(r < 0 ? 0 : r > 128 ? 128 : r);
            uint16_t c = L ? mix565(rock, mid, 14) : mix565(rock, peak, (int)(32 * clampf((n - 0.05f) * 14, 0, 1))); const float face = slope * s_f * 1.2f * cosf(az - 0.6f);
            C[x] = mix565(scale565(c, (int)(23 + 9 * clampf(face, -1, 1))), fog, L ? 13 : 18); } }
}
static void sky_place(float az, float el, float *o) {
    Vec3 d = v3(sinf(az) * cosf(el), sinf(el), cosf(az) * cosf(el)); float z = v3_dot(d, V.b.r[2]); o[2] = z > 0.1f; if (o[2] > 0) { o[0] = 63.5f + s_f * v3_dot(d, V.b.r[0]) / z; o[1] = 63.5f - s_f * v3_dot(d, V.b.r[1]) / z; }
}
static NOINL void sky_ready(void) { ranges(); sky_place(atan2f(V.sun.x, V.sun.z), asinf(V.sun.y) * 0.62f, s_sun); const Sky *k = &SKY[g_biome]; s_moon[2] = 0; if (k->r > 0) sky_place(k->maz, k->mel, s_moon); }
static HOT void sky_strip(uint16_t *fb, int y0, int y1) {
    const Sky *K = &SKY[g_biome]; const uint32_t top = SPLAY(rgb3(B->sky_top)), hor = SPLAY(rgb3(B->sky_hor)), fog = SPLAY(V.fog), lit = SPLAY(rgb3(K->lit)), drk = SPLAY(rgb3(K->dark)), sun = SPLAY(rgb3(B->sunc)); const float is = 1 / s_f, zoom = s_f * (1 / 91.4f);
    const float mr = K->r * zoom; const uint32_t moon = SPLAY(rgb3(K->moon)); const int hazy = B->stars ? 0 : 1;
    for (int y = y0; y < y1; y++) {
        uint16_t *row = fb + y * 128; if (y >= s_hrow) { for (int x = 0; x < 128; x++) row[x] = V.fog; continue; }
        const float v = (63.5f - y) * is, dy = V.b.r[2].y + V.b.r[1].y * v; const int up = (int)((s_hrow - y) / zoom), t2 = up * 64 / 100; const uint32_t ca = mix3(hor, top, (uint32_t)(t2 > 63 ? 32 : t2 >> 1)), cb = mix3(hor, top, (uint32_t)(t2 > 63 ? 32 : (t2 + 1) >> 1));
        int cloudy = K->cover < 60 && dy > 0.035f; float cx = 0, cz = 0, ux = 0, uz = 0; int fade = 0;
        if (cloudy) { const float t = 34 * K->size / (dy + 0.05f); cx = (V.b.r[2].x + V.b.r[1].x * v) * t + V.pos.x * 0.02f + s_pt[0] + 4096; cz = (V.b.r[2].z + V.b.r[1].z * v) * t + V.pos.z * 0.02f + s_pt[1] + 4096; ux = V.b.r[0].x * is * t; uz = V.b.r[0].z * is * t; fade = (int)((dy - 0.035f) * 190); if (fade > 32) fade = 32; }
        const float sdy = y - s_sun[1], mdy = y - s_moon[1]; const int suny = s_sun[2] > 0 && hazy && fabsf(sdy) < 34, moony = s_moon[2] > 0 && fabsf(mdy) < mr;
        const int hb = s_hrow - y;
        for (int x = 0; x < 128; x++) {
            if (y >= s_h2[x]) { const int g = 32 - hb * 26 / (s_hrow - s_h2[x] + 1); const uint32_t c = mix3(SPLAY(s_c2[x]), fog, (uint32_t)(g < 0 ? 0 : g)); row[x] = (uint16_t)(c | c >> 16); continue; }
            if (y >= s_h1[x]) { const int g = 32 - hb * 34 / (s_hrow - s_h1[x] + 1); const uint32_t c = mix3(SPLAY(s_c1[x]), fog, (uint32_t)(g < 0 ? 0 : g)); row[x] = (uint16_t)(c | c >> 16); continue; }
            uint32_t c = (x ^ y) & 1 ? ca : cb;
            if (B->stars) { const uint32_t h = hash32((uint32_t)((x + (int)(s_yaw * s_f)) & 1023) * 7919u + (uint32_t)((y - (int)(s_pitch * s_f)) & 1023) * 131071u) & 1023; if (h < 9) c = h < 2 ? M3 : mix3(c, M3, 6 + h * 2); }
            if (moony) { const float dx = x - s_moon[0], r2 = (dx * dx + mdy * mdy) / (mr * mr); if (r2 < 1) { const float nz = 1 - r2 * 0.9f, l = clampf((-dx * 0.75f - mdy * 0.5f) / mr + nz * 0.42f + 0.1f, 0, 1);
                    const int m = s_cloud[((int)(mdy * 1.1f + dx * 0.4f) & 63) << 6 | ((int)(dx * 0.9f + 64) & 63)]; uint32_t s = mix3(moon, B->stars ? M3 : fog, (uint32_t)(m > 17 ? (m - 17) * 2 : 0)); c = B->stars ? (s * (uint32_t)(l * 31 + 1)) >> 5 & M3 : mix3(c, s, (uint32_t)(l * 20)); } }
            if (suny) { const float dx = x - s_sun[0], r2 = dx * dx + sdy * sdy; if (r2 < 1156) { const float g = 1 - r2 * (1 / 1156.0f); c = r2 < 22 ? M3 : add3(c, sun, (uint32_t)(g * g * g * 19)); } }
            if (cloudy) { const float u = x - 63.5f, px = cx + ux * u, pz = cz + uz * u; const int a = s_cloud[((int)pz & 63) << 6 | ((int)px & 63)] + (s_cloud[((int)(pz * 2.7f) & 63) << 6 | ((int)(px * 2.7f) & 63)] >> 1); int d = (a - K->cover) * K->thick;
                if (d > 0) { const int s = d * 3 / 4; if (d > 32) d = 32; d = d * fade >> 5; c = mix3(c, mix3(lit, drk, (uint32_t)(s > 26 ? 26 : s)), (uint32_t)(d * 29 >> 5)); } }
            row[x] = (uint16_t)(c | c >> 16);
        }
    }
}
int g_indoor;
static void sky_bg(uint16_t *fb, int y0, int y1) { if (g_indoor) { const uint8_t *s = hangar_img.indices + y0 * 128; for (uint16_t *d = fb + y0 * 128, *e = fb + y1 * 128; d < e; ) *d++ = hangar_img.palette[*s++]; return; } const int c = core(); if (s_ly0[c] >= 0) paint_strip(fb, s_ly0[c], s_ly1[c]); s_ly0[c] = (int8_t)y0; s_ly1[c] = (int16_t)y1; sky_strip(fb, y0, y1); }
/* the light of an explosion on the land round it */
void ground_light(Vec3 p, float r, uint16_t col, float much) { if (r < 1 || much <= 0) return; { Vec3 d = v3_sub(p, V.pos); float l = much * clampf(1.3f - v3_len(d) / (r * 2.2f), 0, 1); if (l > g_cabin) g_cabin = l; } Cast c = { p.x, p.z, r, 26 * clampf(much, 0, 1), 1 / (r * r), C_FIRE, col }; cast_put(&c, 1); }
