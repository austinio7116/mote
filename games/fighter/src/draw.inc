/* The picture: backdrop and floor in single pixels, the fighters in two by two samples a pixel, light effects on top.
 * draw_prepare() runs once a frame; draw_strip() for eight rows at a time, on both cores at once. */
#define SS 2
#define NV_MAX 1900      /* corners of one fighter */
#define NF_MAX 1300
#define STRIPS 16
typedef struct { int16_t x, y; uint16_t z; uint8_t l, r, u, v; } SV;      /* sixteenths of a pixel; near = large z; light and edge light; place in the picture */
typedef struct { uint16_t id; uint8_t a, b, ma, mb, sa, sb; } Seen;      /* a face and the strips it, its mirror picture and its shadow touch (a > b: none) */
typedef struct { int16_t x, y; } SH;
typedef struct { const uint8_t *px; const uint16_t *pal; } Pic8;
static struct { Vec3 pos, F, R; float yaw, f, hz; } cam;
static struct {      /* how things look now; the game changes these */
    Vec3 key, back; float amb, kstr, rimk; uint16_t dim, flash; uint16_t flashc; float mirror, head;
} lk;
typedef struct { Body b; uint16_t (*ramp)[64]; uint32_t rim[32]; Vec3 fxdir; float fxk; float fxr, fxg, fxb; float white; uint8_t show; float tintr, tintg, tintb, tint, made[3]; uint8_t who; } Actor;
static Actor act[2];
static SV *g_sv[2]; static SH *g_sh[2];
typedef struct { uint16_t *bin[3]; uint16_t at[3][STRIPS + 1]; const uint8_t *tex; const uint16_t *f; } Draw;      /* bins: 0 bodies, 1 mirror, 2 shadow */
static Draw g_d[2]; static const int BIN_CAP[3] = { 2800, 1800, 1700 };
typedef struct { uint16_t col[16][256], z[16][256]; uint16_t mc[8][128], mz[8][128]; uint8_t sh[8][128]; uint16_t zmax[8], zmin[8]; } Work;
/* what the bodies hide, in the mirror's depth room once the mirror is painted: 1024 dots hidden altogether, 1024 with a body at their first sample; 255 or 0 */
#define HIDDEN(k) ((uint8_t *)(k)->mz)
#define BODY(k) ((uint8_t *)(k)->mz + 1024)
static Work *g_work; static volatile uint8_t g_busy;
static int16_t g_wtop[128], g_wbot[128]; static uint16_t g_wu[128]; static uint8_t g_wsh[128];

/* arena pictures (arena.h) */
static uint32_t g_panx[256];      /* the backdrop's colours, spread out for mixing */
static uint16_t g_flx[64];
#define SPREAD(c) (((c) | (uint32_t)(c) << 16) & 0x07E0F81Fu)
#define FOLD(e) ((uint16_t)(((e) & 0xF81F) | ((e) >> 16 & 0x07E0)))
static inline uint32_t addsat(uint32_t a, uint32_t b) { a += b; const uint32_t m = a & 0x08010020u; return (a | (m - (m >> 5))) & 0x07E0F81Fu; }
static inline uint32_t scale32(uint32_t e, uint32_t k) { return ((e & 0x07E0F81Fu) * k >> 5) & 0x07E0F81Fu; }      /* k 0..32 */

static void cam_set(Vec3 pos, float yaw, float f, float hz) { cam.pos = pos; cam.yaw = yaw; cam.f = f; cam.hz = hz; cam.F = v3(sinf(yaw), 0, cosf(yaw)); cam.R = v3(-cam.F.z, 0, cam.F.x); }
static bool project(Vec3 p, float *x, float *y, float *z) { const Vec3 d = v3_sub(p, cam.pos); const float zz = d.x * cam.F.x + d.z * cam.F.z; *z = zz; if (zz < .3f) return false; const float k = cam.f / zz; *x = 64 + (d.x * cam.R.x + d.z * cam.R.z) * k; *y = cam.hz - d.y * k; return true; }
#define ZK 52000.0f      /* z = ZK / metres (from .8 m) */

/* corners of a fighter: bones, light, place on the screen, shadow. A place is moved once, whatever number of corners stand there */
static HOT void skin(int w, const float (*M)[12], const float (*N)[6]) {
    const Actor *A = &act[w]; const Fig *f = A->b.f; const FigPlace *v = f->p; const int8_t (*nn)[3] = (const int8_t (*)[3])f->n; SV *o = g_sv[w]; SH *sh = g_sh[w]; const float fo = cam.f * 16, hz = cam.hz * 16; const float ka = lk.amb * 255, kk = lk.kstr * 255, kr = lk.rimk * 255, kf = A->fxk * 255, kh = lk.head * 255;      /* faces are never left in the dark */
    const float sy = cam.pos.y * fo; const float lx = M[NBONE][0], lz = M[NBONE][1];
    for (int i = f->np; i--; v++) {
        const float *a = M[v->a], *b = M[v->b]; const float s = v->w * (1e-4f / 255), t = (255 - v->w) * (1e-4f / 255); const float px = v->p[0], py = v->p[1], pz = v->p[2]; int c = v->n;
        const float x = s * (a[0] * px + a[1] * py + a[2] * pz + a[3] * 10000) + t * (b[0] * px + b[1] * py + b[2] * pz + b[3] * 10000);      /* across, up (from the ground), ahead */
        float y = s * (a[4] * px + a[5] * py + a[6] * pz + a[7] * 10000) + t * (b[4] * px + b[5] * py + b[6] * pz + b[7] * 10000); if (y < 0 && !A->b.own && (!A->b.raw || v->a >= B_X)) y = 0;      /* cloth lies flat on the floor, nothing goes through it */
        const float z = s * (a[8] * px + a[9] * py + a[10] * pz + a[11] * 10000) + t * (b[8] * px + b[9] * py + b[10] * pz + b[11] * 10000);
        if (z < .3f) { for (; c--; o++, sh++, nn++) { o->z = 0; sh->x = 32767; } continue; }
        const float iz = 1 / z, k = fo * iz; float X = 1024 + x * k, Y = hz + sy * iz - y * k; if (X > 32000) X = 32000; if (X < -32000) X = -32000; if (Y > 32000) Y = 32000; if (Y < -32000) Y = -32000; const float zq = ZK * iz; const int16_t ox = (int16_t)X, oy = (int16_t)Y; const uint16_t oz = zq > 65535 ? 65535 : (uint16_t)zq;
        /* shadow on the ground, away from the key light */
        SH d; const float X2 = x + lx * y, Z2 = z + lz * y; if (Z2 < .3f) { d.x = 32767; d.y = 0; } else { const float k2 = cam.f * 16 / Z2; float A2 = 1024 + X2 * k2, B2 = hz + sy / Z2; if (A2 > 32000 || A2 < -32000) A2 = 32000; if (B2 > 32000) B2 = 32000; d.x = (int16_t)A2; d.y = (int16_t)B2; }
        const int bn = v->w > 127 ? v->a : v->b; const float *n = N[bn], *e = M[NBONE + 1 + bn];
        for (; c--; o++, sh++, nn++) {
            const float nx = (*nn)[0], ny = (*nn)[1], nz = (*nn)[2]; o->x = ox; o->y = oy; o->z = oz; *sh = d; const float key = n[0] * nx + n[1] * ny + n[2] * nz, view = n[3] * nx + n[4] * ny + n[5] * nz;
            float l = ka + (key > 0 ? key * kk : key * ka * .55f); if (view > 0 && bn == B_HEAD) l += view * kh; if (l > 255) l = 255; if (l < 0) l = 0; o->l = (uint8_t)l;
            const float rd = e[0] * nx + e[1] * ny + e[2] * nz; float g = view > 0 ? 1 - view : 1; g *= g; g = rd > -.15f ? g * (rd + .15f) * kr : 0; if (bn > B_TOER && A->who == 15) g *= .3f; if (kf > 0) { const float fd = e[3] * nx + e[4] * ny + e[5] * nz; if (fd > 0) g += fd * kf; } if (g > 255) g = 255; o->r = (uint8_t)g;
        }
    }
}
static float (*g_Mw[2])[12], (*g_Nw[2])[6];      /* working room for skin(), one a fighter: both cores work at once */
static void skin_setup(int w) {
    float (*M)[12] = g_Mw[w], (*NN)[6] = g_Nw[w]; const Body *b = &act[w].b; const Vec3 L = lk.key, V = v3_scale(cam.F, -1); const Vec3 rx = v3_add(v3_scale(cam.R, lk.back.x), v3_add(v3(0, lk.back.y, 0), v3_scale(cam.F, -lk.back.z))); const Vec3 fx = act[w].fxdir; const float in = 1 / 120.0f;
    for (int i = 0; i < NBONE; i++) {
        const Bone *m = &b->m[i]; float *a = M[i], *n = NN[i], *e = M[NBONE + 1 + i]; const Vec3 *ax[3] = { &m->x, &m->y, &m->z }; const Vec3 t = v3_sub(m->t, cam.pos);
        for (int k = 0; k < 3; k++) { a[k] = v3_dot(*ax[k], cam.R); a[4 + k] = ax[k]->y; a[8 + k] = v3_dot(*ax[k], cam.F); n[k] = v3_dot(*ax[k], L) * in; n[3 + k] = v3_dot(*ax[k], V) * in; e[k] = v3_dot(*ax[k], rx) * in; e[3 + k] = v3_dot(*ax[k], fx) * in; }
        a[3] = v3_dot(t, cam.R); a[7] = m->t.y; a[11] = v3_dot(t, cam.F);
    }
    const float ky = L.y > .3f ? L.y : .3f; M[NBONE][0] = -v3_dot(L, cam.R) / ky; M[NBONE][1] = -v3_dot(L, cam.F) / ky; M[NBONE][2] = M[NBONE][3] = 0;
    skin(w, (const float (*)[12])M, (const float (*)[6])NN);
}
static bool g_mirror, g_shadow;
#define LOHI(lo, hi, p, q, r) int lo = p < q ? p : q, hi = p > q ? p : q; if (r < lo) lo = r; if (r > hi) hi = r
#define SPAN(e0, e1, lo, hi) if (hi >= 0 && lo < 2048) { e0 = lo < 0 ? 0 : lo >> 7; e1 = hi > 2047 ? 15 : hi >> 7; for (int s = e0; s <= e1; s++) cnt[s]++; }
/* which faces are seen, and in which strips */
static HOT void face_scan(int w, Seen *seen) {
    Draw *D = &g_d[w]; const uint16_t *q = D->f; const SV *S = g_sv[w]; const SH *H = g_sh[w]; const Fig *f = act[w].b.f; const int ns = f->nsolid, nf = f->nf; Seen *o = seen; uint16_t c3[3][STRIPS]; memset(c3, 0, sizeof c3);
    const int g = (int)(2 * cam.pos.y * cam.f * 16 / ZK * 4096), h2 = (int)(cam.hz * 32); const bool mir = g_mirror, sha = g_shadow;
    for (int i = 0; i < nf; i++, q += 3) {
        const SV *a = S + q[0], *b = S + q[1], *c = S + q[2]; if (!a->z || !b->z || !c->z) continue; Seen e; e.a = e.ma = e.sa = 1; e.b = e.mb = e.sb = 0; uint16_t *cnt;
        if (sha) { const SH *d = H + q[0], *m = H + q[1], *n = H + q[2]; if (d->x < 31999 && m->x < 31999 && n->x < 31999 && (m->x - d->x) * (n->y - d->y) - (m->y - d->y) * (n->x - d->x) < -40) { LOHI(y0, y1, d->y, m->y, n->y); cnt = c3[2]; SPAN(e.sa, e.sb, y0, y1) } }
        const int ar = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x); e.id = (uint16_t)(i | (ar < 0 ? 0 : 0x2000));
        if (ar < 0 || (ar > 0 && i >= ns)) {
            LOHI(x0, x1, a->x, b->x, c->x); if (x1 >= 0 && x0 < 2048) {
                LOHI(y0, y1, a->y, b->y, c->y); cnt = c3[0]; SPAN(e.a, e.b, y0, y1)
                if (mir) { const int ya = h2 + (a->z * g >> 12) - a->y, yb = h2 + (b->z * g >> 12) - b->y, yc = h2 + (c->z * g >> 12) - c->y; LOHI(m0, m1, ya, yb, yc); cnt = c3[1]; SPAN(e.ma, e.mb, m0, m1) }      /* upside down in the wet floor: y' = 2 * (ground line at that depth) - y */
            }
        }
        if (e.a <= e.b || e.sa <= e.sb || e.ma <= e.mb) *o++ = e;
    }
    uint16_t at[3][STRIPS];
    for (int k = 0; k < 3; k++) { int t = 0; for (int s = 0; s < STRIPS; s++) { at[k][s] = D->at[k][s] = t; t += c3[k][s]; if (t > BIN_CAP[k]) t = BIN_CAP[k]; } D->at[k][STRIPS] = t; }
    uint16_t *B0 = D->bin[0], *B1 = D->bin[1], *B2 = D->bin[2];
    for (const Seen *e = seen; e < o; e++) {
        for (int s = e->a; s <= e->b; s++) if (at[0][s] < D->at[0][s + 1]) B0[at[0][s]++] = e->id;
        for (int s = e->ma; s <= e->mb; s++) if (at[1][s] < D->at[1][s + 1]) B1[at[1][s]++] = e->id;
        for (int s = e->sa; s <= e->sb; s++) if (at[2][s] < D->at[2][s + 1]) B2[at[2][s]++] = e->id & 0x1FFF;
    }
}
/* The preparation for a picture: four jobs that do not need each other, shared by the two cores; whoever is free takes the next one, then both wait until all is ready.
 * The list of seen faces is only needed while they are sorted; it lies in the painting room of the core that sorts. */
static volatile uint8_t g_job, g_ready;
static void prep_open(void) { __atomic_store_n(&g_ready, 0, __ATOMIC_RELEASE); __atomic_store_n(&g_job, 0, __ATOMIC_RELEASE); }
static void fx_layout(void); static void fx_lists(void); static void look_place(void); static void look_body(int w); static void scene_prepare(void);
_Static_assert(NF_MAX * sizeof(Seen) <= sizeof(((Work *)0)->col) + sizeof(((Work *)0)->z), "room for the seen faces");
static void prep_share(Work *k) {
    if (__atomic_load_n(&g_ready, __ATOMIC_ACQUIRE) > 3) return;
    while (__atomic_load_n(&g_job, __ATOMIC_ACQUIRE) < 4) {
        const int w = __atomic_fetch_add(&g_job, 1, __ATOMIC_ACQ_REL); if (w > 3) break;
        if (w == 2) { look_place(); scene_prepare(); } else if (w == 3) { fx_layout(); fx_lists(); } else if (act[w].show) { look_body(w); skin_setup(w); face_scan(w, (Seen *)k->col); } else memset(g_d[w].at, 0, sizeof g_d[w].at);
        __atomic_fetch_add(&g_ready, 1, __ATOMIC_ACQ_REL);
    }
    while (__atomic_load_n(&g_ready, __ATOMIC_ACQUIRE) < 4) { }
}
/* a fighter's picture and faces come into memory once, before the fight */
/* Memory. What a fighter needs while he fights has its own room; what is only needed for a single picture lies in one piece behind it, and serves as working room while loading. */
static uint8_t *g_room; static uint32_t g_roomn, g_roomat;
static void *room(uint32_t n) { void *p = g_room + g_roomat; g_roomat += (n + 7) & ~7u; return p; }
#define DRAW_ROOM (2 * (((NV_MAX * sizeof(SV) + 7) & ~7u) + ((NV_MAX * sizeof(SH) + 7) & ~7u) + (2800 + 1800 + 1700) * 2 + 24 + sizeof(Work)))
static void draw_alloc(uint32_t more) {
    for (int w = 0; w < 2; w++) { Draw *D = &g_d[w]; D->tex = mote->alloc(128 * 128); D->f = mote->alloc(NF_MAX * 6); g_Mw[w] = mote->alloc((2 * NBONE + 1) * 48); g_Nw[w] = mote->alloc(NBONE * 24); act[w].ramp = mote->alloc(4096); }
    g_roomn = DRAW_ROOM + more; g_room = mote->alloc(g_roomn); g_roomat = 0;
    for (int w = 0; w < 2; w++) { Draw *D = &g_d[w]; g_sv[w] = room(NV_MAX * sizeof(SV)); g_sh[w] = room(NV_MAX * sizeof(SH)); for (int k = 0; k < 3; k++) D->bin[k] = room(BIN_CAP[k] * 2); }
    g_work = room(2 * sizeof(Work));
}

/* one face into a sample buffer. Coordinates in sixteenths of a sample, ys counted from the top of the buffer. */
typedef struct { int x[3], y[3], z[3], l[3], r[3], u[3], v[3]; } Tri;
static HOT void face_fill(const Tri *t, uint16_t *col, uint16_t *zb, int W, int H, const uint8_t *tex, const uint16_t *ramp, const uint32_t *rim) {      /* the picture is 128 by 128 */
    int a = 0, b = 1, c = 2; const int *Y = t->y, *X = t->x; int s;
    if (Y[a] > Y[b]) { s = a; a = b; b = s; } if (Y[b] > Y[c]) { s = b; b = c; c = s; } if (Y[a] > Y[b]) { s = a; a = b; b = s; }
    int y0 = (Y[a] + 7) >> 4, y2 = (Y[c] + 7) >> 4; if (y0 < 0) y0 = 0; if (y2 > H) y2 = H; if (y0 >= y2) return;
    const float ax = X[a], ay = Y[a], e1x = X[b] - X[a], e1y = Y[b] - Y[a], e2x = X[c] - X[a], e2y = Y[c] - Y[a]; float det = e1x * e2y - e2x * e1y; if (det > -1 && det < 1) return; const float slope = det > 420 || det < -420 ? 1 / det : 0; /* a sliver smaller than a sample takes the values of its corner: worked out from its slopes they would run wild and glitter */
#define U(q) (uint32_t)(q)
#define GRAD(q, gx, gy) { const float d1 = (float)(t->q[b] - t->q[a]), d2 = (float)(t->q[c] - t->q[a]); gx = U((int)((d1 * e2y - d2 * e1y) * k)); gy = U((int)((d2 * e1x - d1 * e2x) * k)); }
    /* Three running values only, or the processor runs out of registers: depth, light and rim in one word, both places in the picture in another (each half 8.8). They are worked out from the sample the first corner lies in. */
    const float k = slope * (16 * 256); uint32_t zx, zy, lx, ly, ux, uy, hx, hy; GRAD(z, zx, zy) GRAD(l, lx, ly) GRAD(r, hx, hy)
    const int xr = X[a] >> 4, yr = Y[a] >> 4; const uint32_t bx = U(xr * 16 + 8 - X[a]), by = U(yr * 16 + 8 - Y[a]);
#define AT(q, gx, gy) (U(t->q[a]) << 8) + U((int)(gx * bx + gy * by) >> 4)
    const uint32_t z0 = AT(z, zx, zy); uint32_t l0 = ((AT(l, lx, ly)) << 16) + (AT(r, hx, hy)) + 0x40; lx = (lx << 16) + hx; ly = (ly << 16) + hy;      /* a quarter more, so that a rim of nothing never falls below nothing */
    GRAD(v, ux, uy) GRAD(u, hx, hy) const uint32_t u0 = ((AT(v, ux, uy)) << 16) + (AT(u, hx, hy));
    ux = (ux << 16) + hx; uy = (uy << 16) + hy;
#undef AT
#undef GRAD
    /* edges in samples, and a half less a hair more, so that cutting off gives the first sample inside; 8192 keeps them above nothing */
    const float i16 = 1.0f / 16, s2 = e2x / (e2y > 0 ? e2y : 1), s1 = e1y > 0 ? e1x / e1y : 0, s3 = Y[c] > Y[b] ? (float)(X[c] - X[b]) / (Y[c] - Y[b]) : 0, up = 8192.499f; const int yb = (Y[b] + 7) >> 4; const float yy = y0 * 16 + 8;
    float ea = (ax + (yy - ay) * s2) * i16 + up, eb = (y0 < yb ? ax + (yy - ay) * s1 : X[b] + (yy - Y[b]) * s3) * i16 + up, sb = y0 < yb ? s1 : s3; const float ec = (X[b] + (yb * 16 + 8 - Y[b]) * s3) * i16 + up; const bool long_ = det > 0;      /* b lies left or right of the long edge */
    for (int y = y0; y < y2; y++, ea += s2, eb += sb) {
        if (y == yb) { eb = ec; sb = s3; }
        const int ia = (int)ea - 8192, ib = (int)eb - 8192; int x0 = long_ ? ia : ib, n = long_ ? ib : ia; if (x0 < 0) x0 = 0; if (n > W) n = W; n -= x0; if (n <= 0) continue;
        const uint32_t dx = U(x0 - xr), dy = U(y - yr); uint32_t z = z0 + zx * dx + zy * dy, l = l0 + lx * dx + ly * dy, u = u0 + ux * dx + uy * dy; uint16_t *cp = col + y * W + x0, *zp = zb + y * W + x0;
#define COLOUR(q) uint32_t q = ramp[(l >> 27) << 6 | tex[(u >> 25) << 7 | (u >> 9 & 127)]]; { const uint32_t ri = l >> 11 & 31; if (ri) q = FOLD(addsat(SPREAD(q), rim[ri])); if (!q) q = 0x0020; }
        for (; n > 0; n--, cp++, zp++, z += zx, l += lx, u += ux) {
            const int zz = (int)z >> 8; if (__builtin_expect(zz <= *zp || zz > 65535, 0)) continue; *zp = (uint16_t)zz;
            COLOUR(q) *cp = (uint16_t)q;
        }
    }
#undef COLOUR
#undef U
}
static HOT void shadow_fill(const SH *a, const SH *b, const SH *c, int top, uint8_t *m) {      /* single pixels */
    const SH *t; if (a->y > b->y) { t = a; a = b; b = t; } if (b->y > c->y) { t = b; b = c; c = t; } if (a->y > b->y) { t = a; a = b; b = t; }
    int y0 = (a->y + 7) >> 4, y2 = (c->y + 7) >> 4; if (y0 < top) y0 = top; if (y2 > top + 8) y2 = top + 8; if (y0 >= y2) return;
    const float s2 = (float)(c->x - a->x) / (c->y - a->y), s1 = b->y > a->y ? (float)(b->x - a->x) / (b->y - a->y) : 0, s3 = c->y > b->y ? (float)(c->x - b->x) / (c->y - b->y) : 0;
    for (int y = y0; y < y2; y++) { const float yy = y * 16 + 8; float xa = a->x + (yy - a->y) * s2, xb = yy < b->y ? a->x + (yy - a->y) * s1 : b->x + (yy - b->y) * s3; if (xa > xb) { const float q = xa; xa = xb; xb = q; } int x0 = (int)(xa + 8) >> 4, x1 = (int)(xb + 8) >> 4; if (xa < 0) x0 = 0; if (x1 > 128) x1 = 128; if (x0 < x1) memset(m + (y - top) * 128 + x0, 1, x1 - x0); }
}
/* shadows of herself: the shape on the screen, kept for a moment */
typedef struct { uint32_t bits[128][4]; Vec3 at; float sx, sy; int16_t dx, dy; uint8_t life, len, who, k; } Ghost;
#define GHOSTS 4
static Ghost *g_ghost; static int8_t g_cap = -1;
static HOT void ghost_take(const Work *k, int s) { Ghost *g = &g_ghost[g_cap]; for (int y = 0; y < 8; y++) { const uint16_t *z = k->z[y * 2]; for (int i = 0; i < 4; i++) { uint32_t b = 0; for (int x = 0; x < 32; x++, z += 2) b |= (uint32_t)(*z != 0) << x; g->bits[s * 8 + y][i] = b; } } }
static HOT void strip_faces(Work *k, int s, int mirror) {
    const int first = !mirror && g_cap >= 0 ? g_ghost[g_cap].who : 0;
    const int sc = mirror ? 1 : 2, top = s * 128 * sc; const int g = (int)(2 * cam.pos.y * cam.f * 16 / ZK * 4096), h2 = (int)(cam.hz * 32); Tri t;
    for (int n = 0; n < 2; n++) {
        const int w = n ^ first; const Actor *A = &act[w]; const Draw *D = &g_d[w]; const SV *S = g_sv[w]; if (n && !mirror && g_cap >= 0) ghost_take(k, s);
        for (const uint16_t *e = D->bin[mirror] + D->at[mirror][s], *end = D->bin[mirror] + D->at[mirror][s + 1]; e < end; e++) {
            const uint16_t *q = D->f + (*e & 0x1FFF) * 3; const int back = *e & 0x2000;
            for (int j = 0; j < 3; j++) { const SV *p = S + q[j]; int y = p->y; if (mirror) y = h2 + (p->z * g >> 12) - y; t.x[j] = p->x * sc; t.y[j] = y * sc - top; t.z[j] = p->z; t.l[j] = back ? p->l * 5 >> 3 : p->l; t.r[j] = back ? 0 : p->r; t.u[j] = p->u; t.v[j] = p->v; }
            face_fill(&t, mirror ? k->mc[0] : k->col[0], mirror ? k->mz[0] : k->z[0], 128 * sc, 8 * sc, D->tex, A->ramp[0], A->rim);
        }
    }
}
static HOT void strip_cover(Work *k) {      /* the bodies come first, then nothing is painted behind them */
    uint8_t *F = HIDDEN(k), *S = BODY(k); memset(F, 0, 2048);
    for (int y = 0; y < 8; y++, F += 128, S += 128) {
        const uint32_t *qa = (const uint32_t *)k->z[y * 2], *qb = (const uint32_t *)k->z[y * 2 + 1]; uint32_t hi = 0, lo = 65535;
        for (int x = 0; x < 128; x++) { const uint32_t a = qa[x], b = qb[x]; if (!(a | b)) continue; const uint32_t z = a & 0xFFFF; if (!z) continue; S[x] = 255; if (z > hi) hi = z; if (z < lo) lo = z; if (a >> 16 && b & 0xFFFF && b >> 16) F[x] = 255; }
        k->zmax[y] = (uint16_t)hi; k->zmin[y] = (uint16_t)lo;
    }
}
static HOT void strip_resolve(const Work *k, uint16_t *fb) {
    for (int y = 0; y < 8; y++, fb += 128) {
        const uint16_t *a = k->col[y * 2], *b = k->col[y * 2 + 1]; const uint32_t *qa = (const uint32_t *)k->z[y * 2], *qb = (const uint32_t *)k->z[y * 2 + 1], *ca = (const uint32_t *)a, *cb = (const uint32_t *)b;
        for (int x = 0; x < 128; x++) {
            const uint32_t za = qa[x], zb = qb[x]; if (!(za | zb)) continue; const uint32_t bg = fb[x], c0 = ca[x], c1 = cb[x]; uint32_t e = 0;
            e += SPREAD(za & 0xFFFF ? c0 & 0xFFFF : bg); e += SPREAD(za >> 16 ? c0 >> 16 : bg); e += SPREAD(zb & 0xFFFF ? c1 & 0xFFFF : bg); e += SPREAD(zb >> 16 ? c1 >> 16 : bg);      /* the fields have room for four */
            e = e >> 2 & 0x07E0F81Fu; fb[x] = FOLD(e);
        }
    }
}
