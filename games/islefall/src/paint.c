#include "paint.h"
#ifdef MOTE_HOST
#define HOT __attribute__((noinline))
#else
#define HOT __attribute__((noinline, section(".ramtext.paint")))
#endif
#define NEARZ 0.22f
#define DEPTHK (65535.0f * NEARZ)
#define SPLAY(c) (((uint32_t)(c) | (uint32_t)(c) << 16) & 0x07E0F81Fu)
#define M_ 0x07E0F81Fu
typedef struct { float iz; int16_t u, v, sx, sy; uint16_t l, pad; } GV;     /* u, v in quarter dots; sx, sy in sixteenths of a pixel; light 0..32 in 2048ths */
typedef struct { uint16_t a, b, c; uint8_t tex, kl; } GT;                    /* kl: kind, lift */
#define GVMAX 5400
#define GTMAX 2700
static uint32_t (*s_mask)[128][4]; static GV *s_v; static GT *s_t; static int s_nv, s_nt; int g_pt, g_pv; uint8_t *g_gmap;      /* in the loaded memory */
void paint_init(void) { s_v = g_api->alloc(GVMAX * sizeof *s_v); s_t = g_api->alloc(GTMAX * sizeof *s_t); g_gmap = g_api->alloc(320 * 160); s_mask = g_api->alloc(2 * 128 * 4 * 4); }
Mat3 P_b; Vec3 P_c; static float s_f;
static uint8_t s_hs[256], s_hk[256], s_lw[256], s_lg[256]; static uint32_t s_hz[33];     /* haze by distance; which size of picture; haze colour across the screen */
static int s_hrow; static float s_az;
                                          /* what already lies in shadow, for each frame half */
int g_man, g_white; float g_lmin;
float sunlight(Vec3 n) { float k = v3_dot(n, V.sun); return clampf((k > 0 ? 0.30f + 0.80f * k : 0.30f + 0.22f * k) + 0.06f * n.y, 0, 1); }
static uint32_t haze_at(float az) { float d = cosf(az - SUN_AZ) * 0.5f + 0.5f; d = d * d * d; return SPLAY(mix565(HAZE_AWAY, HAZE_SUN, (int)(32 * d))); }
uint16_t paint_haze(float dist, int sx) { int z = (int)dist; (void)z; uint32_t p = s_hz[sx < 0 ? 0 : sx > 127 ? 32 : sx >> 2]; return (uint16_t)(p | p >> 16); }
static HOT void paint(uint16_t *fb, int ya, int yb);
void paint_begin(void) {
    P_b = V.b; P_c = V.pos; s_f = 64.0f / V.tanh; s_nv = s_nt = 0; Vec3 f = V.b.r[2]; s_az = atan2f(f.x, f.z); float p = asinf(clampf(f.y, -1, 1)); int h = (int)(64 + s_f * tanf(p)); s_hrow = h < -400 ? -400 : h > 500 ? 500 : h;
    float up = clampf((V.pos.y - 20) / 100, 0, 1), h0 = lerpf(HAZE_NEAR, HAZE_NEAR + 130, up), h1 = lerpf(HAZE_FAR, HAZE_FAR + 560, up); V.fog0 = h0; V.fog1 = h1; V.fog = HAZE_AWAY;
    for (int z = 0; z < 256; z++) { float d = z * 2.0f, k = clampf((d - h0) / (h1 - h0), 0, 1); k = 1 - (1 - k) * (1 - k); s_hk[z] = (uint8_t)(k * HAZE_MOST); { float e = clampf((d - lerpf(200, 380, up)) / 130, 0, 1); s_hs[z] = (uint8_t)lerpf(k * HAZE_MOST, 32, e * e * (3 - 2 * e)); } float q = z * 0.5f * 98 / s_f; s_lw[z] = q < 9 ? 0 : q < 18 ? 1 : q < 36 ? 2 : q < 80 ? 3 : 4; s_lg[z] = q < 9 ? 0 : q < 18 ? 1 : q < 36 ? 2 : q < 66 ? 3 : q < 112 ? 4 : 5; }
    for (int x = 0; x < 33; x++) s_hz[x] = haze_at(s_az + atanf((x * 4 - 64) / s_f)); memset(s_mask, 0, 2 * 128 * 4 * 4); arms_begin(s_f); g_api->set_background_cb(paint);
}
PVx pv(Vec3 w, float u, float v, float l) { Vec3 d = v3_sub(w, P_c); PVx r = { v3_dot(d, P_b.r[0]), v3_dot(d, P_b.r[1]), v3_dot(d, P_b.r[2]), u, v, l }; return r; }
static int put(const PVx *p) {
    if (s_nv >= GVMAX) return -1; GV *g = &s_v[s_nv]; float iz = 1 / p->z; g->sx = (int16_t)clampf((64 + s_f * p->x * iz) * 16, -32000, 32000); g->sy = (int16_t)clampf((64 - s_f * p->y * iz) * 16, -32000, 32000); g->iz = iz; g->u = (int16_t)clampf(p->u * 4, -32000, 32000); g->v = (int16_t)clampf(p->v * 4, -32000, 32000); g->l = (uint16_t)(clampf(p->l, 0, 1) * 32 * 2047); return s_nv++;
}
static void tri(int a, int b, int c, int tex, int kl) {
    if (a < 0 || b < 0 || c < 0 || s_nt >= GTMAX) return; const GV *A = &s_v[a], *B = &s_v[b], *C = &s_v[c];
    int x0 = A->sx, x1 = x0, y0 = A->sy, y1 = y0; if (B->sx < x0) x0 = B->sx; if (B->sx > x1) x1 = B->sx; if (C->sx < x0) x0 = C->sx; if (C->sx > x1) x1 = C->sx; if (B->sy < y0) y0 = B->sy; if (B->sy > y1) y1 = B->sy; if (C->sy < y0) y0 = C->sy; if (C->sy > y1) y1 = C->sy;
    if (x1 <= 0 || x0 >= 2048 || y1 <= 0 || y0 >= 2048 || ((y0 + 7) >> 4) == ((y1 + 7) >> 4)) return; GT *t = &s_t[s_nt++]; t->a = (uint16_t)a; t->b = (uint16_t)b; t->c = (uint16_t)c; t->tex = (uint8_t)tex; t->kl = (uint8_t)kl; g_pt = s_nt; g_pv = s_nv;
}
void paint_poly(const PVx *q, int n, int tex, int kind, int lift) {
    const float k = 1 / s_f * 64 * 1.01f; int off = 31, all = 0; for (int i = 0; i < n; i++) { const PVx *p = &q[i]; const float z = p->z, w = z * k, W = w * 12; off &= (p->x < -w) | (p->x > w) << 1 | (p->y < -w) << 2 | (p->y > w) << 3 | (z <= NEARZ) << 4; all |= z <= NEARZ || fabsf(p->x) > W || fabsf(p->y) > W; } if (off) return;
    if (!all) { const int kl = kind | lift << 4, v0 = s_nv, t0 = s_nt, a = put(&q[0]); int b = put(&q[1]); for (int i = 2; i < n; i++) { int c = put(&q[i]); tri(a, b, c, tex, kl); b = c; } if (s_nt == t0) s_nv = v0; return; }      /* nearly every one: nothing to cut */
    static PVx o[14]; int m = 0;
    for (int i = 0; i < n; i++) { const PVx *p = &q[i], *r = &q[(i + 1) % n]; int pi = p->z > NEARZ, ri = r->z > NEARZ; if (pi) o[m++] = *p; if (pi != ri) { float t = (NEARZ - p->z) / (r->z - p->z); PVx c = { p->x + (r->x - p->x) * t, p->y + (r->y - p->y) * t, NEARZ, p->u + (r->u - p->u) * t, p->v + (r->v - p->v) * t, p->l + (r->l - p->l) * t }; o[m++] = c; } }
    if (m < 3) return; int far_ = 0; for (int i = 0; i < m; i++) { float w = o[i].z * k * 12; far_ |= (o[i].x < -w) | (o[i].x > w) << 1 | (o[i].y < -w) << 2 | (o[i].y > w) << 3; }
    for (int s = 0; far_ && s < 4; s++) if (far_ >> s & 1) { static PVx t[14]; int c = 0; const float g = k * 12, sg = s & 1 ? 1 : -1;        /* cut off what lies very far beyond the screen: its corners would not fit */
        #define SD(p) ((p)->z * g - sg * (s < 2 ? (p)->x : (p)->y))
        for (int i = 0; i < m && c < 13; i++) { const PVx *p = &o[i], *r = &o[(i + 1) % m]; float dp = SD(p), dr = SD(r); if (dp >= 0) t[c++] = *p; if ((dp >= 0) != (dr >= 0)) { float f = dp / (dp - dr); PVx q_ = { p->x + (r->x - p->x) * f, p->y + (r->y - p->y) * f, p->z + (r->z - p->z) * f, p->u + (r->u - p->u) * f, p->v + (r->v - p->v) * f, p->l + (r->l - p->l) * f }; t[c++] = q_; } }
        m = c > 14 ? 14 : c; if (m < 3) return; memcpy(o, t, (size_t)m * sizeof *t); }
    const int v0 = s_nv, t0 = s_nt; int kl = kind | lift << 4, a = put(&o[0]), b = put(&o[1]); for (int i = 2; i < m; i++) { int c = put(&o[i]); tri(a, b, c, tex, kl); b = c; } if (s_nt == t0) s_nv = v0;      /* nothing of it to see: its corners are free again */
}
void paint_quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, int tex, int kind, float u0, float v0, float u1, float v1, float l0, float l1) { PVx q[4] = { pv(a, u0, v1, l0), pv(b, u1, v1, l0), pv(c, u1, v0, l1), pv(d, u0, v0, l1) }; paint_poly(q, 4, tex, kind, 0); }
void paint_card(Vec3 f, float w, float h, int tex, float l) { Vec3 r = v3_scale(P_b.r[0], w * 0.5f), u = P_b.r[2].y < -0.5f ? v3_scale(v3_norm(v3(P_b.r[1].x, P_b.r[1].y + 0.8f, P_b.r[1].z)), h) : v3(0, h, 0); paint_quad(v3_sub(f, r), v3_add(f, r), v3_add(v3_add(f, r), u), v3_add(v3_sub(f, r), u), tex, K_CUT, 0.01f, 0.01f, 63.9f, 63.9f, l, l); }
int paint_mark(void) { return s_nt; }
void paint_first(int from, int mid) { GT w[96]; int n = s_nt - mid; if (n > 96) n = 96; if (n <= 0 || mid <= from) return; memcpy(w, &s_t[mid], sizeof(GT) * n); memmove(&s_t[from + n], &s_t[from], sizeof(GT) * (mid - from)); memcpy(&s_t[from], w, sizeof(GT) * n); }
void paint_shadow(const Vec3 *p, int n) { PVx q[8]; for (int i = 0; i < n && i < 8; i++) q[i] = pv(p[i], 0, 0, 0); paint_poly(q, n, 0, K_SHADOW, 3); }
void loft(Vec3 o, const Mat3 *b, const Ring *r, int nr, int sides, int tex, float u0, float u1, float v0, float v1, float dark) {
    static PVx P[12][13]; const Vec3 vd = g_man ? v3_norm(v3_sub(P_c, o)) : v3(0, 0, 0); float y0 = r[0].y, yh = r[nr - 1].y - y0; if (nr > 12) nr = 12; if (sides > 12) sides = 12;
    static float SC[13][13][2]; static uint16_t have; if (!(have >> sides & 1)) { have |= (uint16_t)(1u << sides); for (int i = 0; i <= sides; i++) { float a = i * 2 * PI / sides; SC[sides][i][0] = sinf(a); SC[sides][i][1] = cosf(a); } }
    for (int j = 0; j < nr; j++) for (int i = 0; i <= sides; i++) { float s = SC[sides][i][0], c = SC[sides][i][1]; Vec3 p = at(o, b, v3(r[j].ox + s * r[j].rx, r[j].y, r[j].oz - c * r[j].rz));     /* starts at the back, goes round by the right */
            Vec3 n = v3_norm(v3_add(v3_scale(b->r[0], s / fmaxf(r[j].rx, 0.01f)), v3_scale(b->r[2], -c / fmaxf(r[j].rz, 0.01f)))); if (j == nr - 1 && r[j].rx < 0.03f) n = b->r[1]; float rim = 0; if (g_man) { rim = 1 - fabsf(v3_dot(n, vd)); rim = rim * rim * 1.0f; } P[j][i] = pv(p, u0 + (u1 - u0) * i / sides, v1 + (v0 - v1) * (r[j].y - y0) / yh, g_lmin + (1 - g_lmin) * sunlight(n) * dark + rim); }
    for (int j = 0; j + 1 < nr; j++) for (int i = 0; i < sides; i++) { const PVx *A = &P[j][i], *B = &P[j][i + 1], *C = &P[j + 1][i + 1], *D = &P[j + 1][i]; Vec3 a = v3(A->x, A->y, A->z), e1 = v3_sub(v3(C->x, C->y, C->z), a), e2 = v3_sub(v3(D->x, D->y, D->z), v3(B->x, B->y, B->z)); if (v3_dot(v3_cross(e1, e2), a) >= 0) continue; PVx q[4] = { *A, *B, *C, *D }; paint_poly(q, 4, tex, g_white ? K_GLOW : g_man ? K_MAN : K_CUT, 0); }
}
void box(Vec3 o, const Mat3 *b, float x0, float x1, float y0, float y1, float z0, float z1, int tex, int su, int sv, float dark) {
    static const uint8_t F[6][4] = { { 0, 2, 6, 4 }, { 1, 5, 7, 3 }, { 0, 4, 5, 1 }, { 2, 3, 7, 6 }, { 0, 1, 3, 2 }, { 4, 6, 7, 5 } }; Vec3 c[8]; for (int i = 0; i < 8; i++) c[i] = at(o, b, v3(i & 1 ? x1 : x0, i & 2 ? y1 : y0, i & 4 ? z1 : z0)); Vec3 m = at(o, b, v3((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2));
    for (int f = 0; f < 6; f++) { Vec3 n = v3_scale(b->r[f >> 1], f & 1 ? 1 : -1); if (v3_dot(n, v3_sub(P_c, c[F[f][0]])) <= 0) continue; float l = g_lmin + (1 - g_lmin) * sunlight(n) * dark; PVx q[4]; for (int k = 0; k < 4; k++) q[k] = pv(c[F[f][k]], su * 8 + 1 + (k == 1 || k == 2) * 6, sv * 8 + 1 + (k >= 2) * 6, l); paint_poly(q, 4, tex, g_white ? K_GLOW : g_man ? K_MAN : K_CUT, 0); } (void)m;
}
/* ------------------------------------------------------------ strips of the screen */
static void sky(uint16_t *fb, int ya, int yb) {
    static uint16_t col[2][128]; uint16_t *C = col[ya > 0]; for (int x = 0; x < 128; x++) C[x] = (uint16_t)((int)((s_az + atanf((x - 63.5f) / s_f)) * (512 / 6.2831853f) + 1024.0f) & 511);
    float ks = 72 / (0.95f * s_f); for (int y = ya; y < yb; y++) { uint16_t *row = fb + y * 128; int e = (int)((s_hrow - y) * ks); if (e < 0) e = 0; if (e > 71) e = 71; const uint8_t *t = SKY + (71 - e) * 512; for (int x = 0; x < 128; x++) row[x] = SKY_PAL[t[C[x]]]; }
}
static uint8_t s_tick; 
#define SPAN_HEAD const int d = (int)(iz * dk); if (d <= dr[x]) continue; const float z = 1 / iz; int zi = (int)(z * 2); if (zi > 255) zi = 255; int hi_ = (int)(z * 0.5f); if (hi_ > 255) hi_ = 255;
#define SHADE(TX, ix) { int li = (int)(l * z); li = li > 32 ? 32 : li < 0 ? 0 : li; const int hk = hk_[hi_] >> hs; uint32_t p = ((TX)->shd[ix] * (uint32_t)(32 - li) + (TX)->lit[ix] * (uint32_t)li) >> 5 & M_; p = (p * (uint32_t)(32 - hk) + s_hz[x >> 2] * (uint32_t)hk) >> 5 & M_; row[x] = (uint16_t)(p | p >> 16); }
static HOT void paint(uint16_t *fb, int ya, int yb) {
    sky(fb, ya, yb); uint16_t *dep = (uint16_t *)g_api->depth_buffer(); if (!dep) return; const int half = ya > 0, hs = 0; const uint8_t *hk_ = s_hk;
    for (int n = 0; n < s_nt; n++) {
        const GT *t = &s_t[n]; const GV *a = &s_v[t->a], *b = &s_v[t->b], *c = &s_v[t->c], *w; if (b->sy < a->sy) { w = a; a = b; b = w; } if (c->sy < a->sy) { w = a; a = c; c = w; } if (c->sy < b->sy) { w = b; b = c; c = w; }
        if (c->sy <= ya * 16 + 7 || a->sy > yb * 16 - 8) continue;
        const float ax = a->sx * .0625f, ay = a->sy * .0625f, x1 = b->sx * .0625f - ax, y1 = b->sy * .0625f - ay, x2 = c->sx * .0625f - ax, y2 = c->sy * .0625f - ay, det = x1 * y2 - x2 * y1; if (det > -1e-3f && det < 1e-3f) continue; const float k = 1 / det; const int kind = t->kl & 15;
        const float iz1 = b->iz - a->iz, iz2 = c->iz - a->iz, izx = (iz1 * y2 - iz2 * y1) * k, izy = (iz2 * x1 - iz1 * x2) * k;
#define PLANE(f, S) const float f##0 = a->f * (S) * a->iz, f##1 = b->f * (S) * b->iz - f##0, f##2 = c->f * (S) * c->iz - f##0, f##x = (f##1 * y2 - f##2 * y1) * k, f##y = (f##2 * x1 - f##1 * x2) * k;
        PLANE(u, .25f) PLANE(v, .25f) PLANE(l, (1 / 2047.0f))
        const float sl = x2 / y2, s1 = y1 > 1e-6f ? x1 / y1 : 0, s2 = y2 - y1 > 1e-6f ? (x2 - x1) / (y2 - y1) : 0; const float dk = DEPTHK * (1 + (t->kl >> 4) * 0.006f); const Tex *tx = t->tex < TX_ME ? &TEX[t->tex] : t->tex == TX_ME ? &g_metex : &g_itex[(t->tex - TX_I0) % NITEX]; const uint8_t *const lw_ = t->tex >= TX_BIG ? g_ilod[2] : t->tex >= TX_NEAR ? g_ilod[1] : t->tex > TX_ME && t->tex < TX_CARD ? g_ilod[0] : s_lw;
        int y = (int)ceilf(ay - 0.5f), ye = (int)ceilf(ay + y2 - 0.5f); if (y < ya) y = ya; if (ye > yb) ye = yb;
        for (; y < ye; y++) {
            const float dy = y + 0.5f - ay, xl = ax + dy * sl, xs = dy < y1 ? ax + dy * s1 : ax + x1 + (dy - y1) * s2; float lo = xl < xs ? xl : xs, hi = xl < xs ? xs : xl; if (hi <= 0 || lo >= 128) continue; int x = lo <= 0 ? 0 : (int)(lo + 0.5f), xe = hi >= 128 ? 128 : (int)(hi + 0.5f); if (x >= xe) continue;
            const float dx = x + 0.5f - ax; float iz = a->iz + izx * dx + izy * dy, u = u0 + ux * dx + uy * dy, v = v0 + vx * dx + vy * dy, l = l0 + lx * dx + ly * dy; uint16_t *row = fb + y * 128, *dr = dep + y * 128;
            if (kind == K_GROUND) {
                for (; x < xe; x++, iz += izx, u += ux, v += vx, l += lx) { SPAN_HEAD dr[x] = (uint16_t)(d > 65535 ? 65535 : d); int tu = (int)(u * z + 8192.0f) - 8192 + 2560, tv = (int)(v * z + 8192.0f) - 8192 + 2560; int gu = tu, gv = tv; if (zi < 150) { const uint8_t j = JIT[(tv & 63) << 6 | (tu & 63)]; gu += (j & 15) - 8; gv += (j >> 4) - 8; } gu >>= 4; gv >>= 4; if ((unsigned)gu > 319) gu = 0; if ((unsigned)gv > 319) gv = 0;
                    const Tex *g = &TEX[TX_G0 + (g_gmap[gv * 160 + (gu >> 1)] >> ((gu & 1) << 2) & 15)]; const int lv = s_lg[zi]; const uint32_t e = (tv & 63) >> lv << (6 - lv) | (tu & 63) >> lv; const uint8_t *const tp = g->lv[lv]; const int ix = (tp[e >> 1] >> ((e & 1) << 2) & 15) | (tp[(2048 >> (lv << 1)) + (e >> 3)] >> (e & 7) & 1) << 4; SHADE(g, ix) }
            } else if (kind == K_TEX && tx->pk) {      /* packed: two reads a dot */
                for (; x < xe; x++, iz += izx, u += ux, v += vx, l += lx) { SPAN_HEAD dr[x] = (uint16_t)(d > 65535 ? 65535 : d); const int lv = lw_[zi], e = ((int)(v * z + 4096.0f) & 63) >> lv << (6 - lv) | ((int)(u * z + 4096.0f) & 63) >> lv; const uint8_t *const tp = tx->lv[lv]; const int ix = (tp[e >> 1] >> ((e & 1) << 2) & 15) | (tp[(2048 >> (lv << 1)) + (e >> 3)] >> (e & 7) & 1) << 4; SHADE(tx, ix) }
            } else if (kind == K_TEX) {
                for (; x < xe; x++, iz += izx, u += ux, v += vx, l += lx) { SPAN_HEAD dr[x] = (uint16_t)(d > 65535 ? 65535 : d); const int lv = lw_[zi], e = ((int)(v * z + 4096.0f) & 63) >> lv << (6 - lv) | ((int)(u * z + 4096.0f) & 63) >> lv; const uint8_t *const tp = tx->lv[lv]; const int ix = tp[e]; SHADE(tx, ix) }
            } else if (kind == K_GLOW) { for (; x < xe; x++, iz += izx) { const int d = (int)(iz * dk); if (d <= dr[x]) continue; dr[x] = (uint16_t)(d > 65535 ? 65535 : d); row[x] = 0xFFFF; }
            } else if ((kind == K_CUT || kind == K_MAN) && tx->pk) { const int hs = kind == K_MAN;
                for (; x < xe; x++, iz += izx, u += ux, v += vx, l += lx) { SPAN_HEAD const int lv = lw_[zi], e = ((int)(v * z + 4096.0f) & 63) >> lv << (6 - lv) | ((int)(u * z + 4096.0f) & 63) >> lv; const uint8_t *const tp = tx->lv[lv]; const int ix = (tp[e >> 1] >> ((e & 1) << 2) & 15) | (tp[(2048 >> (lv << 1)) + (e >> 3)] >> (e & 7) & 1) << 4; if (!ix) continue; dr[x] = (uint16_t)(d > 65535 ? 65535 : d); SHADE(tx, ix) }
            } else if (kind == K_CUT || kind == K_MAN) { const int hs = kind == K_MAN;
                for (; x < xe; x++, iz += izx, u += ux, v += vx, l += lx) { SPAN_HEAD const int lv = lw_[zi], e = ((int)(v * z + 4096.0f) & 63) >> lv << (6 - lv) | ((int)(u * z + 4096.0f) & 63) >> lv; const uint8_t *const tp = tx->lv[lv]; const int ix = tp[e]; if (!ix) continue; dr[x] = (uint16_t)(d > 65535 ? 65535 : d); SHADE(tx, ix) }
            } else if (kind == K_SEA) {
                const uint8_t *hk_ = s_hs; const float tm = g_time; const int s0 = (int)(tm * 5), s1_ = (int)(tm * 3); for (; x < xe; x++, iz += izx, u += ux, v += vx, l += lx) { SPAN_HEAD dr[x] = (uint16_t)(d > 65535 ? 65535 : d); const int lv = s_lg[zi], tu = (int)(u * z + 8192.0f), tv = (int)(v * z + 8192.0f); const uint32_t e = ((tv + s1_) & 63) >> lv << (6 - lv) | ((tu + s0) & 63) >> lv; const uint8_t *const tp = tx->lv[lv]; const int ix = (tp[e >> 1] >> ((e & 1) << 2) & 15) | (tp[(2048 >> (lv << 1)) + (e >> 3)] >> (e & 7) & 1) << 4; SHADE(tx, ix) }
            } else if (kind == K_SHADOW) {
                uint32_t *mk = s_mask[half][y]; for (; x < xe; x++, iz += izx) { const int d = (int)(iz * dk); if (d < dr[x]) continue; uint32_t bit = 1u << (x & 31); if (mk[x >> 5] & bit) continue; mk[x >> 5] |= bit; int zi = (int)(0.5f / iz); if (zi > 255) zi = 255; const uint16_t c = row[x]; const int q = s_hk[zi]; const int r = c >> 11, g = c >> 5 & 63, bb = c & 31;
                    row[x] = (uint16_t)((r * (SH_R * (32 - q) + 32 * q) >> 10) << 11 | (g * (SH_G * (32 - q) + 32 * q) >> 10) << 5 | (bb * (SH_B * (32 - q) + 32 * q) >> 10)); }
            }
        }
    }
}
