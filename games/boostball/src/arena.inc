/* Boostball: the arena, painted before the cars.
 *
 * Everything that never moves (sky, stands, roof, adverts, pitch, nets, glass) is drawn here, back to front, into the background of the
 * scene: the cars, the ball and the goal frames are inside the arena, so they are always in front of it. It is a small
 * textured-polygon painter with smooth (bilinear, mipmapped) textures. The pitch is different: the distance to the nearest marking is stored
 * instead of a picture of it, so lines are sharp and smooth-edged from any distance.
 *
 * arena_setup() runs once a frame after the camera is set and turns the surfaces into screen polygons;
 * arena_paint() then fills the rows it is asked for, and may run on both cores at once. */
#ifdef MOTE_HOST
#define ARENA_HOT __attribute__((noinline))
#else
#define ARENA_HOT __attribute__((noinline, section(".ramtext.arena")))      /* runs from memory, not flash */
#endif

/* a texture with its smaller copies stacked underneath it, sizes a power of two */
typedef struct { const uint8_t *px; const uint16_t *pal; uint8_t lw, lh, mips; } ATex;
enum { AP_TEX, AP_FLAT, AP_FLOOR, AP_NET, AP_ADD };
typedef struct {
    float x[7], y[7]; int8_t n; uint8_t kind; int16_t y0, y1;
    float z0, zx, zy, u0, ux, uy, v0, vx, vy;      /* 1/depth, u/depth, v/depth across the screen */
    const ATex *t; uint16_t col;
} APoly;
#define MAXAP 150
static APoly s_ap[MAXAP]; static int s_nap;
static Mat3 s_ab; static Vec3 s_ac; static float s_afoc = 91.4f;

/* put one surface on the screen; uv in metres or texels, whatever the kind reads */
static void ap_add(const Vec3 *p, const float (*uv)[2], int n, int kind, const ATex *t, uint16_t col) {
    if (s_nap >= MAXAP) return;
    float vx[8], vy[8], vz[8], vu[8], vv[8]; int m = 0;
    Vec3 e[5]; for (int i = 0; i < n; i++) { Vec3 d = v3_sub(p[i], s_ac); e[i] = v3(v3_dot(d, s_ab.r[0]), v3_dot(d, s_ab.r[1]), v3_dot(d, s_ab.r[2])); }
    const float NZ = 0.12f;
    for (int i = 0; i < n; i++) {                                           /* cut at the near plane */
        int j = (i + 1) % n; Vec3 a = e[i], b = e[j]; float au = uv[i][0], av = uv[i][1];
        if (a.z > NZ) { vx[m] = a.x; vy[m] = a.y; vz[m] = a.z; vu[m] = au; vv[m++] = av; }
        if ((a.z > NZ) != (b.z > NZ)) { float t0 = (NZ - a.z) / (b.z - a.z); vx[m] = a.x + (b.x - a.x) * t0; vy[m] = a.y + (b.y - a.y) * t0; vz[m] = NZ; vu[m] = au + (uv[j][0] - au) * t0; vv[m++] = av + (uv[j][1] - av) * t0; }
    }
    if (m < 3) return;
    APoly *q = &s_ap[s_nap]; float ylo = 1e9f, yhi = -1e9f, xlo = 1e9f, xhi = -1e9f;
    for (int i = 0; i < m; i++) { float k = s_afoc / vz[i]; q->x[i] = 64 + vx[i] * k; q->y[i] = 64 - vy[i] * k; ylo = fminf(ylo, q->y[i]); yhi = fmaxf(yhi, q->y[i]); xlo = fminf(xlo, q->x[i]); xhi = fmaxf(xhi, q->x[i]); }
    if (yhi <= 0 || ylo >= 128 || xhi <= 0 || xlo >= 128) return;
    q->n = (int8_t)m; q->kind = (uint8_t)kind; q->t = t; q->col = col; q->y0 = (int16_t)(ylo < 0 ? 0 : ylo); q->y1 = (int16_t)(yhi > 127 ? 128 : yhi + 1);
    if (kind != AP_FLAT) {
        /* the plane through the surface gives 1/depth exactly, whatever was cut off; u and v are flat across it too */
        Vec3 a = e[0], b = v3_sub(e[1], e[0]), c = v3_sub(e[n - 1], e[0]), N = v3_cross(b, c); float D = v3_dot(N, a); if (fabsf(D) < 1e-6f) return; D = 1 / D;
        float nx = N.x * D, ny = N.y * D, nz = N.z * D, k = 1 / s_afoc;        /* 1/z = nx*X + ny*Y + nz with X = (sx-64)/f, Y = (64-sy)/f */
        q->zx = nx * k; q->zy = -ny * k; q->z0 = nz + (-64 * nx + 64 * ny) * k;
        float bb = v3_dot(b, b), cc = v3_dot(c, c), bc = v3_dot(b, c), dt = 1 / (bb * cc - bc * bc);
        float du1 = uv[1][0] - uv[0][0], du2 = uv[n - 1][0] - uv[0][0], dv1 = uv[1][1] - uv[0][1], dv2 = uv[n - 1][1] - uv[0][1];
        Vec3 B = v3_scale(v3_sub(v3_scale(b, cc), v3_scale(c, bc)), dt), C = v3_scale(v3_sub(v3_scale(c, bb), v3_scale(b, bc)), dt);   /* how far along b and c a place is */
        Vec3 U = v3_add(v3_scale(B, du1), v3_scale(C, du2)), V = v3_add(v3_scale(B, dv1), v3_scale(C, dv2)); float uo = uv[0][0] - v3_dot(U, a), vo = uv[0][1] - v3_dot(V, a);
        /* u/z = U.x X + U.y Y + U.z + uo/z */
        q->ux = U.x * k + uo * q->zx; q->uy = -U.y * k + uo * q->zy; q->u0 = U.z + (-64 * U.x + 64 * U.y) * k + uo * q->z0;
        q->vx = V.x * k + vo * q->zx; q->vy = -V.y * k + vo * q->zy; q->v0 = V.z + (-64 * V.x + 64 * V.y) * k + vo * q->z0;
    }
    s_nap++;
}
static inline uint32_t ax5(uint32_t c) { return (c | c << 16) & 0x07E0F81Fu; }
static inline uint32_t amix(uint32_t a, uint32_t b, uint32_t f) { return (a + ((b - a) * f >> 5)) & 0x07E0F81Fu; }      /* f 0..32 */
static inline uint16_t a565(uint32_t c) { return (uint16_t)(c | c >> 16); }

/* ---- the pitch -------------------------------------------------------- */
#define FG_W 61      /* a quarter of the pitch, four dots a metre: low byte how far to a marking, high byte how brightly lit */
#define FG_H 99
#define FZ   100     /* rows of the colour table: half a metre each, end to end */
static uint16_t s_fl[FZ][32];      /* the grass colour by place along the pitch and by brightness */
static const uint16_t *s_fgrid; static uint32_t s_fline;
static const uint8_t BAY[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
static ARENA_HOT void floor_row(uint16_t *o, int x0, int x1, int y, const APoly *q) {
    float iz = q->z0 + q->zy * (y + .5f); if (iz < 1e-4f) return;                       /* the camera never leans, so a row is all at one depth */
    float z = 1 / iz, u = (q->u0 + q->uy * (y + .5f) + q->ux * (x0 + .5f)) * z, v = (q->v0 + q->vy * (y + .5f) + q->vx * (x0 + .5f)) * z, du = q->ux * z, dv = q->vx * z;
    /* how much ground one dot covers, across and in depth */
    float across = fabsf(du) + fabsf(dv), deep = z * z * fabsf(q->zy) * .9f, fw = across > deep ? across : deep; if (fw < .03f) fw = .03f;
    const int full = fw <= .24f ? 32 : (int)(.24f / fw * 32), k = (int)(32 * 4 / (fw * 64) * 16);     /* marking strength; stored distances are 1/64 m */
    const int edge = 128 * 1 + (int)(fw * 32);
    int U = (int)(u * 4 * 256), V = (int)(v * 4 * 256), dU = (int)(du * 4 * 256), dV = (int)(dv * 4 * 256); const uint8_t *by = BAY[y & 3]; const uint32_t ln = s_fline;
    for (int x = x0; x < x1; x++, U += dU, V += dV) {
        int a = U < 0 ? -U : U, b = V < 0 ? -V : V; int i = a >> 8, j = b >> 8; if (i > FG_W - 2) { i = FG_W - 2; a = i << 8; } if (j > FG_H - 2) { j = FG_H - 2; b = j << 8; }
        uint32_t f = a & 255, g = b & 255; const uint16_t *p = s_fgrid + j * FG_W + i;
#define FX(c) (((c) & 255u) | ((c) & 0xff00u) << 8)
        uint32_t w3 = f * g >> 8, w1 = f - w3, w2 = g - w3, w0 = 256 - f - g + w3, s = (FX((uint32_t)p[0]) * w0 + FX((uint32_t)p[1]) * w1 + FX((uint32_t)p[FG_W]) * w2 + FX((uint32_t)p[FG_W + 1]) * w3) >> 8;
        int d = s & 255, l = s >> 16 & 255, zi = (V + 25 * 1024) >> 9; if ((unsigned)zi >= FZ) zi = zi < 0 ? 0 : FZ - 1;
        int lv = (l * 2 + by[x & 3]) >> 4; uint32_t c = s_fl[zi][lv > 31 ? 31 : lv];
        int cv = (edge - d) * k >> 6; if (cv > 0) c = a565(amix(ax5(c), ln, cv > full ? full : cv));
        o[x] = (uint16_t)c;
    }
}
/* ---- everything else --------------------------------------------------- */
static ARENA_HOT void tex_row(uint16_t *o, int x0, int x1, int y, const APoly *q) {
    const ATex *t = q->t; const int W = 1 << t->lw; const float fx = x0 + .5f, fy = y + .5f; float iz = q->z0 + q->zy * fy + q->zx * fx, uz = q->u0 + q->uy * fy + q->ux * fx, vz = q->v0 + q->vy * fy + q->vx * fx;
    float z = 1 / (iz > 2e-3f ? iz : 2e-3f), u = uz * z, v = vz * z; const int kind = q->kind; const uint16_t *pal = t->pal;
    for (int x = x0; x < x1;) {
        int n = x1 - x > 16 ? 16 : x1 - x; float z1, u1, v1; iz += q->zx * n; uz += q->ux * n; vz += q->vx * n; z1 = 1 / (iz > 2e-3f ? iz : 2e-3f); u1 = uz * z1; v1 = vz * z1;
        /* which smaller copy: by how many of its dots one dot of the screen covers */
        float r = 1.0f / n, du = (u1 - u) * r, dv = (v1 - v) * r, a = fabsf(du) + fabsf(dv), b = fabsf(q->vy - v * q->zy) * z + fabsf(q->uy - u * q->zy) * z; if (b > a) a = b;
        int m = 0; while (a > 1.7f && m < t->mips - 1) { a *= .5f; m++; }
        const int w = W >> m, h = (1 << t->lh) >> m, oy = (2 << t->lh) - (2 * h); const float s = 65536.0f / (1 << m); const uint8_t *base = t->px + (oy << t->lw);
        int U = (int)clampf(u * s, -1e9f, 1e9f) - 32768, V = (int)clampf(v * s, -1e9f, 1e9f) - 32768; const int dU = (int)clampf(du * s, -6e7f, 6e7f), dV = (int)clampf(dv * s, -6e7f, 6e7f), mw = w - 1, mh = h - 1;
        for (int e = x + n; x < e; x++, U += dU, V += dV) {
            int i = U >> 16, j = V >> 16; uint32_t f = (U >> 11) & 31, g = (V >> 11) & 31; const uint8_t *p = base + ((j & mh) << t->lw), *p2 = base + (((j + 1) & mh) << t->lw); int i1 = (i + 1) & mw; i &= mw;
            uint32_t c = amix(amix(ax5(pal[p[i]]), ax5(pal[p[i1]]), f), amix(ax5(pal[p2[i]]), ax5(pal[p2[i1]]), f), g);
            if (kind == AP_TEX) o[x] = a565(c);
            else if (kind == AP_ADD) { uint32_t d = ax5(o[x]) + c, ov = d & 0x08010020u; d |= ov - (ov >> 5) ; o[x] = a565(d & 0x07E0F81Fu); }
            else o[x] = a565(amix(ax5(o[x]), ax5(q->col), c & 31));                       /* a net: the picture says how much of a dot is string */
        }
        u = u1; v = v1; z = z1;
    }
}
/* one strip of the screen */
static ARENA_HOT void arena_paint(uint16_t *fb, int y0, int y1) {
    for (int k = 0; k < s_nap; k++) {
        const APoly *q = &s_ap[k]; int a = q->y0 > y0 ? q->y0 : y0, b = q->y1 < y1 ? q->y1 : y1;
        for (int y = a; y < b; y++) {
            float yc = y + .5f, l = 1e9f, r = -1e9f;
            for (int i = 0; i < q->n; i++) { int j = i + 1 == q->n ? 0 : i + 1; float p = q->y[i], s = q->y[j]; if ((p <= yc) == (s <= yc)) continue; float x = q->x[i] + (q->x[j] - q->x[i]) * (yc - p) / (s - p); if (x < l) l = x; if (x > r) r = x; }
            if (r <= 0 || l >= 128 || l > r) continue; int x0 = l <= 0 ? 0 : (int)(l + .5f), x1 = r >= 128 ? 128 : (int)(r + .5f); if (x0 >= x1) continue; uint16_t *o = fb + y * 128;
            if (q->kind == AP_FLAT) { for (int x = x0; x < x1; x++) o[x] = q->col; } else if (q->kind == AP_FLOOR) floor_row(o, x0, x1, y, q); else tex_row(o, x0, x1, y, q);
        }
    }
}
