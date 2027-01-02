/* ---------------- the crystals ---------------- what you build with hangs as light in a cut stone (the stones of the Mote picker)
 * A sight line enters the stone, is bent (1.52), passes the sheets of dust that hold the picture, and is thrown back or let out at up to three more faces; what it meets outside is a dark room with a window and two lamps.
 * Used only while no level is being painted: all of it lies in the memory of the painted pieces. */
enum { CR_W = 128, CR_H = 128, CR_ART = 60, CR_GEMS = 3 };
typedef struct { uint16_t px[CR_ART * CR_ART]; uint8_t sheet[CR_ART * CR_ART]; float tint[3]; int cut, key; uint32_t stamp; } CrGem;
typedef struct { float x, y, size, yaw, pitch, light; int gem; } CrDraw;
#define CR_RAM HOT
#define SHEETS 7
#define NPL_MAX 44
typedef struct { float x, y, z, d; } Pl;
typedef struct { int n; Pl p[NPL_MAX]; float art, r; float z0, z1, scale; } Cut;
static Cut *s_cut;
static CrGem *s_gem; static uint32_t s_clock;
enum { EM = 64 }; static uint8_t (*s_env)[4];          /* octahedral map of the room, square roots of light */
static float s_lin5[32], s_lin6[64];
typedef struct { const CrGem *g; const Cut *c; int x0, x1, y0, y1; float m[9], ox, oy, oz, sx, sy, k, light, tr, tg, tb; float dn[NPL_MAX], nv[NPL_MAX][3]; } Inst;
static Inst *s_in; static float (*s_back)[CR_W][3]; static uint8_t s_backin[2]; static int s_nin; static float s_wallglow[3], s_wallx, s_walls;

static uint32_t hash2(uint32_t a, uint32_t b) { uint32_t h = a * 374761393u + b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static float ss_(float a, float b, float x) { x = (x - a) / (b - a); x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }
static void face_(Cut *c, float x, float y, float z, float d) { float l = 1 / sqrtf(x * x + y * y + z * z); c->p[c->n++] = (Pl){ x * l, y * l, z * l, d * l }; }

/* ---- the room: window to the left, long lamp above, warm lamp to the right, two soft lights behind ---- */
static float pane(const float *d, const float *w, const float *u, float hx, float hy) {
    float z = d[0] * w[0] + d[1] * w[1] + d[2] * w[2]; if (z < .05f) return 0;
    float v[3] = { w[1] * u[2] - w[2] * u[1], w[2] * u[0] - w[0] * u[2], w[0] * u[1] - w[1] * u[0] };
    float a = fabsf(d[0] * u[0] + d[1] * u[1] + d[2] * u[2]) / z - hx, b = fabsf(d[0] * v[0] + d[1] * v[1] + d[2] * v[2]) / z - hy;
    return 1 - ss_(-.03f, .05f, a > b ? a : b);
}
static void hall_(const float *d, float *q) {
    static const float L[5][12] = {
        { -.662f, .414f, .625f, .687f, 0, .727f, .26f, .42f, .84f, .94f, 1, 2.6f }, { .198f, .893f, .405f, .898f, 0, -.439f, .95f, .12f, 1, .96f, .90f, 1.8f },
        { .824f, -.103f, .557f, .560f, 0, -.828f, .12f, .55f, 1, .70f, .42f, 1.3f }, { -.40f, .30f, -.866f, .908f, 0, -.419f, .22f, .50f, .55f, .78f, 1, .95f },
        { .35f, -.42f, -.837f, .923f, 0, .386f, .30f, .20f, 1, .86f, .70f, .85f } };
    float up = ss_(-.4f, .95f, d[1]); q[0] = .004f + .040f * up; q[1] = .005f + .055f * up; q[2] = .009f + .085f * up;
    for (int k = 0; k < 5; k++) { float a = pane(d, L[k], L[k] + 3, L[k][6], L[k][7]) * L[k][11]; for (int c = 0; c < 3; c++) q[c] += a * L[k][8 + c]; }
}
static void cr_forget(void);
#include "stones.h"
static void *cr_end(void) { return (uint8_t *)s_env + EM * EM * sizeof *s_env; }
/* what hangs in it, 60 x 60, column after column, 0 is nothing */
static void stone_open(int p, uint8_t *o) { const int k = p - P_EMBER, w = STAT[k].w, h = STAT[k].h; memset(o, 0, CR_ART * CR_ART); uint8_t *t = o + CR_ART * CR_ART - w * h; lz(t, STDAT + STAT[k].at, w * h, h, &STOD); for (int x = 0; x < w; x++) { uint8_t *d = o + (STAT[k].x + x) * CR_ART + STAT[k].y; memmove(d, t + x * h, h); } for (int x = 0; x < CR_ART; x++) for (int y = 0; y < CR_ART; y++) if (x < STAT[k].x || x >= STAT[k].x + w || y < STAT[k].y || y >= STAT[k].y + h) o[x * CR_ART + y] = 0; }
static NOINL void cr_init(void *mem) { uint8_t *at = mem; s_gem = (void *)at; at += CR_GEMS * sizeof *s_gem; s_cut = (void *)at; at += 3 * sizeof *s_cut; s_in = (void *)at; at += CR_GEMS * sizeof *s_in; s_back = (void *)at; at += 2 * sizeof *s_back; s_env = (void *)at; s_backin[0] = s_backin[1] = 0;
    for (int i = 0; i < 32; i++) s_lin5[i] = (i / 31.f) * (i / 31.f) * (.35f + .65f * i / 31.f) ;
    for (int i = 0; i < 64; i++) s_lin6[i] = (i / 63.f) * (i / 63.f) * (.35f + .65f * i / 63.f);
    for (int j = 0; j < EM; j++) for (int i = 0; i < EM; i++) {
        float x = (i + .5f) / EM * 2 - 1, y = (j + .5f) / EM * 2 - 1, z = 1 - fabsf(x) - fabsf(y);
        if (z < 0) { float ox = x; x = (1 - fabsf(y)) * (ox < 0 ? -1 : 1); y = (1 - fabsf(ox)) * (y < 0 ? -1 : 1); }
        float l = 1 / sqrtf(x * x + y * y + z * z), d[3] = { x * l, y * l, z * l }, q[3]; hall_(d, q);
        for (int c = 0; c < 3; c++) { float v = sqrtf(q[c] / 2.6f) * 255; s_env[j * EM + i][c] = v > 255 ? 255 : (uint8_t)v; }
    }
    /* step cut: table, two rows of facets, deep back */
    Cut *c = &s_cut[0]; c->scale = 1; c->n = 0; c->art = .46f; c->r = .47f; c->z0 = .060f; c->z1 = -.060f;
    for (int i = 0; i < 8; i++) { float a = i * .785398f, x = cosf(a), y = sinf(a), s = (i & 1) ? .352f : (i & 2) ? .33f : .285f;
        face_(c, x, y, 0, s); face_(c, x, y, 1, s + .030f); face_(c, x * .55f, y * .55f, 1, s * .55f + .075f);
        face_(c, x, y, -.9f, s + .050f); face_(c, x * .42f, y * .42f, -1, s * .42f + .105f); }
    face_(c, 0, 0, 1, .105f); face_(c, 0, 0, -1, .20f);
    /* shard: upright, six long sides, a point at each end */
    c = &s_cut[1]; c->scale = .84f; c->n = 0; c->art = .43f; c->r = .44f; c->z0 = .060f; c->z1 = -.060f;
    face_(c, 0, 0, 1, .140f); face_(c, 0, 0, -1, .150f);
    for (int i = 0; i < 4; i++) { float x = i & 1 ? -1 : 1, z = i & 2 ? -1 : 1; face_(c, x * .80f, 0, z * .60f, .238f); }
    for (int i = 0; i < 8; i++) { float x = i & 1 ? -1 : 1, y = i & 2 ? -1 : 1, z = i & 4 ? -1 : 1; face_(c, x * .58f, y * .70f, z * .42f, y > 0 ? .318f : .300f); }
    for (int i = 0; i < 4; i++) { float y = i & 1 ? -1 : 1, z = i & 2 ? -1 : 1; face_(c, 0, y * .62f, z * .78f, .290f); }
    /* round cut: twelve sides, a wide table, a pointed back */
    c = &s_cut[2]; c->scale = .98f; c->n = 0; c->art = .45f; c->r = .36f; c->z0 = .060f; c->z1 = -.060f;
    for (int i = 0; i < 12; i++) { float a = (i + .5f) * .523599f, x = cosf(a), y = sinf(a);
        face_(c, x, y, 0, .335f); face_(c, x * .75f, y * .75f, 1, .335f * .75f + .050f); face_(c, x * .62f, y * .62f, -1, .335f * .62f + .055f); }
    face_(c, 0, 0, 1, .115f); face_(c, 0, 0, -1, .21f);
    cr_forget();
}
static void cr_forget(void) { for (int i = 0; i < CR_GEMS; i++) s_gem[i].key = -1; }

typedef struct { int key[6]; uint16_t px[6][225]; uint8_t a[CR_ART * CR_ART]; } Mini; static Mini *s_mini;      /* the small pictures, and room to open one */
static NOINL int cr_cache(int key, const float *tint) {
    int old = 0; for (int i = 0; i < CR_GEMS; i++) { if (s_gem[i].key == key) { s_gem[i].stamp = ++s_clock; return i; } if (s_gem[i].key < 0) s_gem[i].stamp = 0; if (s_gem[i].stamp < s_gem[old].stamp) old = i; }
    CrGem *g = &s_gem[old]; g->key = key; g->stamp = ++s_clock; g->cut = key < P_EMBER ? 0 : key < P_TWIN || key == P_VENOM || key == P_PRISM ? 1 : key < P_ARMOUR ? 2 : 0; for (int c = 0; c < 3; c++) g->tint[c] = tint[c];
    uint8_t *A = s_mini->a; stone_open(key, A); for (int i = 0; i < CR_ART * CR_ART; i++) { const int v = A[i % CR_ART * CR_ART + i / CR_ART]; const uint16_t p = STPAL[(key - P_EMBER) * 16 + v]; g->px[i] = p; const float r = s_lin5[p >> 11], gg = s_lin6[p >> 5 & 63], b = s_lin5[p & 31]; float l = r > gg ? r : gg; if (b > l) l = b;
        const float q = l <= 0 ? 1 : 1 - (.80f * sqrtf(l) + .20f * (hash2(i, 7) & 255) / 255.f); int s = (int)(q * SHEETS); if (s < 0) s = 0; if (s >= SHEETS) s = SHEETS - 1; g->sheet[i] = !v ? 255 : (uint8_t)s; }
    return old; }

#define CAM 2.6f      /* how far away the eye is, in the stones' measure */
static NOINL void cr_begin(const CrDraw *d, int n, float glow) {
    s_nin = 0; s_wallglow[0] = s_wallglow[1] = s_wallglow[2] = 0; float best = 0;
    for (int i = 0; i < n && s_nin < CR_GEMS; i++) {
        Inst *q = &s_in[s_nin]; q->g = &s_gem[d[i].gem]; q->c = &s_cut[q->g->cut]; const Cut *c = q->c; const float size = d[i].size * c->scale; float r = c->r * size * 1.16f;
        if (d[i].light > best) { best = d[i].light; for (int k = 0; k < 3; k++) s_wallglow[k] = q->g->tint[k] * glow * d[i].light; s_wallx = d[i].x; s_walls = d[i].size; }
        q->x0 = (int)(d[i].x - r); q->x1 = (int)(d[i].x + r) + 1; q->y0 = (int)(d[i].y - r); q->y1 = (int)(d[i].y + r) + 1;
        if (q->x0 < 0) q->x0 = 0; if (q->x1 > CR_W) q->x1 = CR_W; if (q->y0 < 0) q->y0 = 0; if (q->y1 > CR_H) q->y1 = CR_H; if (q->x0 >= q->x1) continue;
        float cy = cosf(d[i].yaw), sy = sinf(d[i].yaw), cp = cosf(d[i].pitch), sp = sinf(d[i].pitch);
        /* stone -> room */ float m[9] = { cy, 0, sy, sp * sy, cp, -sp * cy, -cp * sy, sp, cp * cy }; memcpy(q->m, m, sizeof m);
        /* the eye in the stone's measure */ q->ox = m[6] * CAM; q->oy = m[7] * CAM; q->oz = m[8] * CAM;
        q->sx = d[i].x - .5f; q->sy = d[i].y - .5f; q->k = 1 / (size * CAM); q->light = d[i].light; q->tr = q->g->tint[0]; q->tg = q->g->tint[1]; q->tb = q->g->tint[2];
        for (int k = 0; k < c->n; k++) { const Pl *P = &c->p[k]; for (int j = 0; j < 3; j++) q->nv[k][j] = m[j * 3] * P->x + m[j * 3 + 1] * P->y + m[j * 3 + 2] * P->z; }
        for (int k = 0; k < c->n; k++) q->dn[k] = c->p[k].d - (c->p[k].x * q->ox + c->p[k].y * q->oy + c->p[k].z * q->oz);
        s_nin++;
    }
}
static inline __attribute__((always_inline)) const uint8_t *env(const Inst *q, float x, float y, float z) {   /* a direction in the stone's measure -> the room */
    const float *m = q->m; float X = m[0] * x + m[1] * y + m[2] * z, Y = m[3] * x + m[4] * y + m[5] * z, Z = m[6] * x + m[7] * y + m[8] * z;
    float l = 1 / (fabsf(X) + fabsf(Y) + fabsf(Z)); X *= l; Y *= l;
    if (Z < 0) { float o = X; X = (1 - fabsf(Y)) * (o < 0 ? -1 : 1); Y = (1 - fabsf(o)) * (Y < 0 ? -1 : 1); }
    int i = (int)((X * .5f + .5f) * EM), j = (int)((Y * .5f + .5f) * EM); i &= EM - 1; j &= EM - 1; return s_env[j * EM + i];
}
#define EV(c, k) ((c)[k] * (c)[k] * (2.6f / 65025.f))


static const uint8_t k_bay[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
static inline __attribute__((always_inline)) uint16_t pack_(const float *o, int x, int y) {
    float t = (k_bay[y & 3][x & 3] + .5f) * (1 / 16.f); float r = o[0], g = o[1], b = o[2];
    r = sqrtf(r / (1 + .35f * r)) * 31 + t; g = sqrtf(g / (1 + .35f * g)) * 63 + t; b = sqrtf(b / (1 + .35f * b)) * 31 + t;
    int R = (int)r, G = (int)g, B = (int)b; return (uint16_t)((R > 31 ? 31 : R) << 11 | (G > 63 ? 63 : G) << 5 | (B > 31 ? 31 : B));
}
/* One sight line, all but the picture: what is mirrored off the front, what the
 * glass lets through, and where the line crosses the sheets of dust. Between two
 * lines that met the same faces everything here is as good as straight, so only
 * every fourth one is followed and the rest are filled in. */
typedef struct { float v[14]; uint32_t sig; } Ray;      /* 0-2 mirrored, 3-5 glass, 6 how much gets in, 7-8 place on the first sheet, 9-10 step to the next, 11 last sheet reached, 12-13 place half way down */
static CR_RAM void follow(const Inst *q, float px, float vy0, int in, Ray *o) {
    const Cut *c = q->c; const float *m = q->m; float vx = (px - q->sx) * q->k, vy = vy0, il = 1 / sqrtf(1 + vx * vx + vy * vy); vx *= il; vy *= il; float vz = -il;
    float rx = m[0] * vx + m[3] * vy + m[6] * vz, ry = m[1] * vx + m[4] * vy + m[7] * vz, rz = m[2] * vx + m[5] * vy + m[8] * vz; const Pl *p = c->p, *const pe = p + c->n;
    float nx = p[in].x, ny = p[in].y, nz = p[in].z, co = -(nx * rx + ny * ry + nz * rz), tn = -q->dn[in] / co, X = q->ox + rx * tn, Y = q->oy + ry * tn, Z = q->oz + rz * tn;
    float f = 1 - co, F = f * f; F = .04f + .96f * F * F * f; const uint8_t *e = env(q, rx + 2 * co * nx, ry + 2 * co * ny, rz + 2 * co * nz);
    float L = q->light, w = F * 1.5f * L; o->v[0] = EV(e, 0) * w; o->v[1] = EV(e, 1) * w; o->v[2] = EV(e, 2) * w; const float thr = (1 - F) * L; o->v[6] = thr;
    const float eta = 1 / 1.52f; float k = eta * co - sqrtf(1 - eta * eta * (1 - co * co)); rx = eta * rx + k * nx; ry = eta * ry + k * ny; rz = eta * rz + k * nz;
    float gr = 0, gg = 0, gb = 0; uint32_t sig = (uint32_t)in + 1; const Pl *from = p + in;
    for (int b = 0; b < 4; b++) {
        float T = 9, cr = 0; const Pl *ho = 0;
        for (const Pl *i = p; i < pe; i++) { float nr = i->x * rx + i->y * ry + i->z * rz; if (nr <= 1e-4f) continue; float d = i->d - (i->x * X + i->y * Y + i->z * Z); if (d < T * nr && i != from) { T = d / nr; ho = i; cr = nr; } }
        if (!ho) break; if (T < 0) T = 0; sig = sig * 53 + (uint32_t)(ho - p);
        if (b == 0) {
            if (rz < -.05f) { float iz = 1 / rz, A = CR_ART / c->art, dz = (c->z1 - c->z0) * (1.f / (SHEETS - 1)), t0 = (c->z0 - Z) * iz, dt = dz * iz;
                o->v[7] = (X + rx * t0) * A + CR_ART * .5f; o->v[8] = CR_ART * .5f - (Y + ry * t0) * A; o->v[9] = rx * dt * A; o->v[10] = -ry * dt * A; o->v[11] = (T - t0) / dt; }
            else { o->v[7] = o->v[8] = -99; o->v[9] = o->v[10] = 0; o->v[11] = -1; }
            float h = T * .62f; gr = q->tr * q->tr * h; gg = q->tg * q->tg * h; gb = q->tb * q->tb * h;
        }
        X += rx * T; Y += ry * T; Z += rz * T; nx = ho->x; ny = ho->y; nz = ho->z; from = ho;
        float s2 = 1.52f * 1.52f * (1 - cr * cr);
        if (s2 >= 1) { float u = 2 * cr; rx -= u * nx; ry -= u * ny; rz -= u * nz; continue; }       /* turned back inside */
        float kk = sqrtf(1 - s2) - 1.52f * cr, ex = 1.52f * rx + kk * nx, ey = 1.52f * ry + kk * ny, ez = 1.52f * rz + kk * nz; e = env(q, ex, ey, ez);
        const uint8_t *e1 = env(q, ex + nx * .045f, ey + ny * .045f, ez + nz * .045f), *e2 = env(q, ex - nx * .045f, ey - ny * .045f, ez - nz * .045f);    /* the colours part a little */
        gr += EV(e1, 0) * (.33f + .90f * q->tr); gg += EV(e, 1) * (.33f + .90f * q->tg); gb += EV(e2, 2) * (.33f + .90f * q->tb); sig += 7919;
        break;
    }
    o->v[3] = gr * thr; o->v[4] = gg * thr; o->v[5] = gb * thr; o->sig = sig;
}
/* the picture, and the dot of the hall behind the edge */
static inline __attribute__((always_inline)) void dust(const CrGem *g, const float *v, float *o) {
    float ux = v[7], uy = v[8]; const float dx = v[9], dy = v[10]; int last = v[11] >= SHEETS - 1 ? SHEETS - 1 : (int)floorf(v[11]); float art = 1;
    for (int s = 0; s <= last; s++, ux += dx, uy += dy) { int i = (int)ux, j = (int)uy; if (ux < 0 || uy < 0 || i >= CR_ART || j >= CR_ART) continue; i += j * CR_ART; if (g->sheet[i] != s) continue;
        uint32_t c = g->px[i]; float w = 1.55f * v[6]; o[0] += s_lin5[c >> 11] * w; o[1] += s_lin6[c >> 5 & 63] * w; o[2] += s_lin5[c & 31] * w; art = .15f; goto out; }
    if (last >= SHEETS / 2) { ux = v[7] + dx * ((SHEETS - 1) * .5f); uy = v[8] + dy * ((SHEETS - 1) * .5f); int i = (int)ux, j = (int)uy; if (ux >= 0 && uy >= 0 && i < CR_ART && j < CR_ART) { uint32_t c = g->px[j * CR_ART + i]; float w = .78f * v[6]; o[0] += s_lin5[c >> 11] * w; o[1] += s_lin6[c >> 5 & 63] * w; o[2] += s_lin5[c & 31] * w; art = .2f; } }
out: o[0] += v[0] + v[3] * art; o[1] += v[1] + v[4] * art; o[2] += v[2] + v[5] * art;
}
typedef struct { float a, b; } Ln;      /* one over the distance to a face, along a row */
/* how far inside the stone the row is at x, and which two faces say so */
static inline __attribute__((always_inline)) float depth(const Ln *l, int nf, int n, float x, int *fi, float *slope) {
    float u = 1e9f, w = 0; int i0 = 0, i1 = -1; for (int i = 0; i < nf; i++) { float f = l[i].a * x + l[i].b; if (f < u) { u = f; i0 = i; } } for (int i = nf; i < n; i++) { float f = l[i].a * x + l[i].b; if (f > w) { w = f; i1 = i; } }
    *fi = i0; *slope = l[i0].a - (i1 < 0 ? 0 : l[i1].a); return u - w;
}
static CR_RAM void gem_row(const Inst *q, uint16_t *row, int y, float (*back)[3]) {
    const Cut *c = q->c; const float *m = q->m; Ln l[NPL_MAX]; uint8_t id[NPL_MAX]; int n = 0, nf = 0; float vy = -(y - q->sy) * q->k, kx = q->k, x0 = -q->sx * kx;
    for (int pass = 0; pass < 2; pass++) { for (int i = 0; i < c->n; i++) { float dn = q->dn[i]; if ((dn < 0) == pass) continue; const float *w = q->nv[i], r = 1 / dn; l[n].a = w[0] * kx * r; l[n].b = (w[0] * x0 + w[1] * vy - w[2]) * r; id[n++] = (uint8_t)i; } if (!pass) nf = n; }
    (void)m; int fi; float sl, xl = q->x0 - 1, xr = q->x1, g;
    for (int i = 0; i < 9; i++) { g = depth(l, nf, n, xl, &fi, &sl); if (g >= -1e-4f) break; if (sl <= 0) return; xl -= g / sl; if (xl > xr) return; }
    for (int i = 0; i < 9; i++) { g = depth(l, nf, n, xr, &fi, &sl); if (g >= -1e-4f) break; if (sl >= 0) return; xr -= g / sl; if (xr < xl) return; }
    int a = (int)ceilf(xl - .5f), b = (int)floorf(xr + .5f); if (a < q->x0) a = q->x0; if (b >= q->x1) b = q->x1 - 1; if (a > b) return;
    Ray R[5]; int x = a;
    #define AT(X, r) do { float xx = (X); if (xx < xl + .02f) xx = xl + .02f; if (xx > xr - .02f) xx = xr - .02f; depth(l, nf, nf, xx, &fi, &sl); follow(q, xx, vy, id[fi], &(r)); } while (0)
    AT(x, R[0]);
    while (x <= b) { int k = b - x < 4 ? b - x : 4; if (k > 0) { if (k < 4 && k != 2) k = k == 3 ? 2 : 1; AT(x + k, R[k]);
            if (k == 4) { if (R[0].sig == R[4].sig) for (int j = 0; j < 14; j++) { float d = (R[4].v[j] - R[0].v[j]) * .25f; R[1].v[j] = R[0].v[j] + d; R[2].v[j] = R[0].v[j] + 2 * d; R[3].v[j] = R[0].v[j] + 3 * d; }
                else { AT(x + 2, R[2]); for (int h = 0; h < 4; h += 2) if (R[h].sig == R[h + 2].sig) for (int j = 0; j < 14; j++) R[h + 1].v[j] = (R[h].v[j] + R[h + 2].v[j]) * .5f; else AT(x + h + 1, R[h + 1]); } }
            else if (k == 2) { if (R[0].sig == R[2].sig) for (int j = 0; j < 14; j++) R[1].v[j] = (R[0].v[j] + R[2].v[j]) * .5f; else AT(x + 1, R[1]); } }
        int cnt = k ? k : 1;
        for (int j = 0; j < cnt; j++) { int X = x + j; float o[3] = { 0, 0, 0 }; dust(q->g, R[j].v, o); float w = 1; if (X - .5f < xl) w -= xl - (X - .5f); if (X + .5f > xr) w -= X + .5f - xr; if (w < 1) { if (w < 0) w = 0; for (int z = 0; z < 3; z++) o[z] = back[X][z] + (o[z] - back[X][z]) * w; for (int z = 0; z < 3; z++) back[X][z] = o[z]; } row[X] = pack_(o, X, y); }
        if (!k) break; x += k; R[0] = R[k]; }
}
CR_RAM static void cr_band(uint16_t *fb, int y0, int y1) {
    int me_ = 0; while (__atomic_test_and_set(&s_backin[me_], __ATOMIC_ACQUIRE)) me_ ^= 1; float (*back)[3] = s_back[me_];
    for (int y = y0; y < y1; y++) { uint16_t *row = fb + y * CR_W; float gy = (y - 50) * (1 / 62.f); gy = 1 - gy * gy;
        /* the hall: the stone's light on the wall behind it */
        for (int x = 0; x < CR_W; x++) { float gx = (x - s_wallx) * (1 / 66.f), v = gy - gx * gx; v = v > 0 ? v * v : 0; float *o = back[x]; o[0] = .0016f + s_wallglow[0] * v; o[1] = .0024f + s_wallglow[1] * v; o[2] = .0046f + s_wallglow[2] * v; row[x] = pack_(o, x, y); }
        for (int i = s_nin - 1; i >= 0; i--) { const Inst *q = &s_in[i]; if (y >= q->y0 && y < q->y1) gem_row(q, row, y, back); }
    }
    __atomic_clear(&s_backin[me_], __ATOMIC_RELEASE); }
