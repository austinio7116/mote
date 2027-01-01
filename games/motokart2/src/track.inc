/* MotoKart 2: a circuit made from its short list of points (circuits.h): the road as a chain of pieces with links, a second chain for a shortcut, and the land round it.
 * One circuit at a time is in memory. */
typedef struct { int16_t x, z, y; uint8_t w, kind, s, l, lh, r, rh; } CP;        /* tenths of a metre; edge heights in fifths */
typedef struct { uint8_t m, kind, s, r, n; uint8_t du; int16_t u, x, z, y, yaw; uint16_t col; } Put;      /* a thing on the map: s in 40ths, the rest in tenths of a metre or degrees; u: hundredths of a point along the lap, or -1 */
typedef struct {
    const char *name; const CP *cp; uint8_t n, ncut; float ca, cb; uint8_t road[3], land, wall, liq, terr, cloud, far; float sea, pool[4], bank, haze, sun[3];
    uint8_t sky[3], hz[3], roadc[3], landa[3], landb[3], kerba[3], kerbb[3], wallc[3], liqa[3], liqb[3], farc[5][3]; uint8_t props, night, state;      /* state: 0 finished, 1 of MotoKart 1 (to be rebuilt), 2 rough */
    uint8_t land2; int8_t at2[3]; uint8_t landc[3], landd[3]; const Put *put; uint8_t nput; struct { int16_t u; int8_t x; uint8_t r; } ink[5];      /* a second kind of land within at2[2] metres of a place; the things that stand about */
} Map;
#include "circuits.h"
enum { K_GROUND, K_BRIDGE, K_TUNNEL, K_GAP }; enum { E_OPEN, E_WALL, E_DROP, E_RAIL, E_NONE };
enum { RD_TARMAC, RD_DUST, RD_SNOW, RD_BOARDS, RD_CINDER, RD_COBBLE, RD_ICE, RD_MUD, RD_PLATE, RD_STREET, RD_WETSAND, RD_WATER, RD_TURF, RD_MOON, RD_CARPET, RD_SLAB, RD_RULER, RD_PAGE };
enum { LD_GRASS, LD_SAND, LD_SNOW, LD_CINDER, LD_BEACH, LD_CONCRETE, LD_SWAMP, LD_ROCK, LD_MOON, LD_CLOUD, LD_SEABED, LD_CLOTH, LD_CITY };
enum { WL_ROCK, WL_HOUSES, WL_TIMBER, WL_ICE, WL_BRICK, WL_METAL, WL_GLASS, WL_BOOKS, WL_HEDGE, WL_CONCRETE, WL_TOWER, WL_CORN }; enum { LQ_SEA, LQ_LAVA, LQ_BOG, LQ_CLOUD }; enum { TR_HILLS, TR_COAST, TR_CONE, TR_FLAT, TR_DEEP, TR_DESK, TR_DAM, TR_CANYON };
/* how each surface drives: top speed, grip in a slide, dust (0 none 1 sand 2 snow 3 spray) */
static const struct { float top, grip; uint8_t dust; } SURF[18] = { { 1, 6, 0 }, { 1, 5, 1 }, { .98f, 4.4f, 2 }, { 1, 6, 0 }, { 1, 5, 0 }, { .99f, 6.4f, 0 }, { 1.03f, 2.2f, 0 }, { .92f, 4, 1 }, { 1.02f, 5.4f, 0 }, { 1, 6, 0 }, { .97f, 3.8f, 3 }, { .86f, 3.4f, 3 }, { .95f, 5, 0 }, { 1, 3.6f, 0 }, { .97f, 7, 0 }, { 1, 6, 0 }, { 1.02f, 5.4f, 0 }, { 1, 6, 0 } };
#define NMAPS ((int)(sizeof MAPS / sizeof MAPS[0]))
static const Map *g_map = &MAPS[1]; static int g_map_sel = 1;

typedef struct { Vec3 c, f, r; float w, len, cum; int16_t next, prev; uint8_t kind, mat, et[2], eh[2], reach[2], pad, u8; } Seg;     /* et, eh, reach: left, right. eh in fifths, reach in tenths: how far the land beside it may spread */
#define SMAX 372
#define SEG_M 2.15f
static Seg sg[SMAX]; static int g_ns, g_nall, g_fork = -1, g_join = -1; static float t_total;
static inline int nx(int i) { return sg[i].next; }
static inline int pv(int i) { return sg[i].prev; }
static int seg_go(int i, int n, int cut) { while (n > 0) { i = cut && i == g_fork ? g_ns : sg[i].next; n--; } while (n < 0) { i = sg[i].prev; n++; } return i; }
static int seg_back(int n) { return ((g_ns - n) % g_ns + g_ns) % g_ns; }                /* n pieces before the line */

/* ---- the line through the points ---- */
static Vec3 cp_at(const CP *c) { return v3(c->x * 0.1f, c->y * 0.1f, c->z * 0.1f); }
static SMALL Vec3 herm(Vec3 a, Vec3 b, Vec3 ma, Vec3 mb, float t) { float t2 = t * t, t3 = t2 * t; return v3_add(v3_add(v3_scale(a, 2 * t3 - 3 * t2 + 1), v3_scale(b, 3 * t2 - 2 * t3)), v3_add(v3_scale(ma, t3 - 2 * t2 + t), v3_scale(mb, t3 - t2))); }
static float flatd(Vec3 a, Vec3 b) { float x = a.x - b.x, z = a.z - b.z; return sqrtf(x * x + z * z) + 1e-4f; }
/* the slope of the line at point p (a before, b after); out: leaving it, else arriving. Heights never overshoot, and a ramp keeps its slope to its lip. */
static Vec3 tang(Vec3 a, Vec3 p, Vec3 b, int ka, int kp, int out) {
    float l0 = flatd(a, p), l1 = flatd(p, b); Vec3 m = v3_scale(v3_add(v3_scale(v3_sub(p, a), l1 / l0), v3_scale(v3_sub(b, p), l0 / l1)), 1 / (l0 + l1)); float s0 = (p.y - a.y) / l0, s1 = (b.y - p.y) / l1;
    if (kp == K_GAP && ka != K_GAP) m.y = out ? s1 : fmaxf(s0 * 1.3f, 0.12f); else if (kp != K_GAP && ka == K_GAP) m.y = out ? s1 : s0; else m.y = s0 * s1 <= 0 ? 0 : 2 * s0 * s1 / (s0 + s1); return m;
}
static SMALL Vec3 main_at(float u) {
    const CP *c = g_map->cp; const int n = g_map->n; int i = (int)u; float t = u - i; i %= n; const CP *C[4] = { &c[(i + n - 1) % n], &c[i], &c[(i + 1) % n], &c[(i + 2) % n] }; Vec3 p[4]; for (int k = 0; k < 4; k++) p[k] = cp_at(C[k]);
    float l = flatd(p[1], p[2]); return herm(p[1], p[2], v3_scale(tang(p[0], p[1], p[2], C[0]->kind, C[1]->kind, 1), l), v3_scale(tang(p[1], p[2], p[3], C[1]->kind, C[2]->kind, 0), l), t);
}
static Vec3 cut_p(int i) { const int nc = g_map->ncut; return i <= 0 ? main_at(g_map->ca) : i > nc ? main_at(g_map->cb) : cp_at(&g_map->cp[g_map->n + i - 1]); }
static int cut_k(int i) { return i < 1 || i > g_map->ncut ? K_GROUND : g_map->cp[g_map->n + i - 1].kind; }
static SMALL Vec3 cut_at(float u) {
    const int nc = g_map->ncut; int i = (int)u; if (i > nc) i = nc; float t = u - i; Vec3 a = cut_p(i), b = cut_p(i + 1); float l = flatd(a, b);
    Vec3 ma = i ? tang(cut_p(i - 1), a, b, cut_k(i - 1), cut_k(i), 1) : v3_scale(v3_sub(b, a), 1 / l), mb = i < nc ? tang(a, b, cut_p(i + 2), cut_k(i), cut_k(i + 1), 0) : v3_scale(v3_sub(b, a), 1 / l); return herm(a, b, v3_scale(ma, l), v3_scale(mb, l), t);
}
static float w_of(const CP *a, const CP *b, float t) { t = t * t * (3 - 2 * t); return (a->w + (b->w - a->w) * t) * 0.1f; }
static void seg_edge(Seg *s, const CP *a, const CP *b, float t) {
    s->kind = a->kind; s->mat = g_map->road[a->s]; s->et[0] = a->l; s->et[1] = a->r;
    s->eh[0] = (uint8_t)(a->l == b->l ? a->lh + (b->lh - a->lh) * t : a->lh); s->eh[1] = (uint8_t)(a->r == b->r ? a->rh + (b->rh - a->rh) * t : a->rh);
}
static SMALL void chain(int first, int count, float span, int cut) {      /* equal steps along the line */
    float L = 0, u = 0; Vec3 (*at)(float) = cut ? cut_at : main_at; Vec3 q = at(0); const float du = 1 / 40.0f; const int n = (int)(span * 40 + 0.5f);
    for (int i = 1; i <= n; i++) { Vec3 p = at(i * du >= span ? span - 1e-4f : i * du); L += v3_len(v3_sub(p, q)); q = p; }
    const float step = L / count; q = at(0); float run = 0; int k = 0; const int nm = g_map->n;
    for (int i = 0; i <= n && k < count; i++) {
        float un = i * du >= span ? span - 1e-4f : i * du; Vec3 p = at(un); float d = v3_len(v3_sub(p, q));
        while (k < count && run + d >= k * step - 1e-5f) {
            float t = d > 1e-6f ? (k * step - run) / d : 0; Seg *s = &sg[first + k]; float v = u + (un - u) * t; int c = (int)v; if (c > (int)span) c = (int)span; float ft = v - c; memset(s, 0, sizeof *s); s->c = v3_lerp(q, p, t);
            if (!cut) { const CP *a = &g_map->cp[c % nm], *b = &g_map->cp[(c + 1) % nm]; s->w = w_of(a, b, ft); seg_edge(s, a, b, ft); }
            else { const int nc = g_map->ncut; const CP *a = &g_map->cp[nm + (c < 1 ? 0 : c > nc ? nc - 1 : c - 1)], *b = &g_map->cp[nm + (c + 1 > nc ? nc - 1 : c)]; s->w = w_of(a, b, ft); seg_edge(s, a, b, ft); }
            s->len = step; s->next = (int16_t)(first + k + 1); s->prev = (int16_t)(first + k - 1); k++;
        }
        run += d; q = p; u = un;
    }
}
static float line_len(float a, float b, int cut) { float L = 0; Vec3 (*at)(float) = cut ? cut_at : main_at; Vec3 q = at(a); const int n = 400; for (int i = 1; i <= n; i++) { Vec3 p = at(a + (b - a) * 0.9999f * i / n); L += v3_len(v3_sub(p, q)); q = p; } return L; }
#define SINK .24f
static SMALL void track_build(void) {
    const Map *m = g_map; float L = line_len(0, m->n, 0); g_ns = (int)(L / SEG_M); const int cap = SMAX - (m->ncut ? 40 : 0); if (g_ns > cap) g_ns = cap; chain(0, g_ns, m->n, 0); sg[g_ns - 1].next = 0; sg[0].prev = (int16_t)(g_ns - 1); g_nall = g_ns; g_fork = g_join = -1;
    if (m->ncut) {
        Vec3 a = main_at(m->ca), b = main_at(m->cb); float da = 1e9f, db = 1e9f; for (int i = 0; i < g_ns; i++) { Vec3 p = v3_sub(sg[i].c, a), q = v3_sub(sg[i].c, b); float x = v3_dot(p, p), y = v3_dot(q, q); if (x < da) { da = x; g_fork = i; } if (y < db) { db = y; g_join = i; } }
        int n = (int)(line_len(0, m->ncut + 1, 1) / SEG_M); if (n > SMAX - g_ns) n = SMAX - g_ns; chain(g_ns, n, m->ncut + 1, 1); g_nall = g_ns + n; sg[g_ns].prev = (int16_t)g_fork; sg[g_nall - 1].next = (int16_t)g_join;
    }
    for (int i = 0; i < g_nall; i++) { Vec3 f = v3_norm(v3_sub(sg[nx(i)].c, sg[pv(i)].c)); if (sg[i].kind == K_GAP || sg[nx(i)].kind == K_GAP) f = v3_norm(v3_sub(sg[i].c, sg[pv(i)].c)); if (sg[pv(i)].kind == K_GAP && sg[i].kind != K_GAP) f = v3_norm(v3_sub(sg[nx(i)].c, sg[i].c)); sg[i].f = f; sg[i].r = v3_norm(v3(f.z, 0, -f.x)); }
    for (int i = 0; i < g_nall; i++) {                             /* lean the road into its bends */
        float turn = 0; for (int k = -2; k <= 2; k++) { int q = seg_go(i, k, 0); Vec3 a = sg[pv(q)].r, b = sg[nx(q)].r; turn += (a.x * b.z - a.z * b.x) * 0.2f; }
        float bank = mote_clampf(turn * 3.2f, -0.28f, 0.28f) * m->bank; sg[i].len = v3_len(v3_sub(sg[nx(i)].c, sg[i].c)); sg[i].cum = bank;
    }
    for (int i = 0; i < g_nall; i++) { float b = sg[i].cum; sg[i].r = v3_add(v3_scale(sg[i].r, cosf(b)), v3(0, sinf(b), 0)); }
    for (int i = g_ns; i < g_nall; i++) {                          /* where the shortcut lies upon the road at its two ends, it follows the road just under its surface, and comes free of it past the edge */
        if (i > g_ns + 11 && i < g_nall - 12) continue; int b = -1; float bd = 1e9f; for (int k = 0; k < g_ns; k++) { const float d = flatd(sg[k].c, sg[i].c); if (d < bd && sg[k].kind != K_GAP && fabsf(sg[k].c.y - sg[i].c.y) < 3) { bd = d; b = k; } } if (b < 0) continue;
        const Seg *M = &sg[b]; const Vec3 q = v3_sub(sg[i].c, M->c); const float rx = sqrtf(M->r.x * M->r.x + M->r.z * M->r.z), l = (q.x * M->r.x + q.z * M->r.z) / rx, fw = q.x * M->f.x + q.z * M->f.z, u = mote_clampf((fabsf(l) - M->w) / (sg[i].w + 3), 0, 1), v = u * u * (3 - 2 * u); if (u >= 1) continue;
        const float y = M->c.y + l * M->r.y / rx + fw * M->f.y - SINK + (sg[i].kind == K_BRIDGE ? (SINK + .10f) * mote_clampf(fabsf(l) - M->w, 0, 1) : 0), ry = (sg[i].r.x * M->r.x + sg[i].r.z * M->r.z) * M->r.y / rx + (sg[i].r.x * M->f.x + sg[i].r.z * M->f.z) * M->f.y; sg[i].c.y = y + (sg[i].c.y - y) * v; sg[i].r.y = ry + (sg[i].r.y - ry) * v; sg[i].r = v3_norm(sg[i].r); sg[i].u8 = (uint8_t)(100 * SINK * (1 - v) * mote_clampf(M->w + 1 - fabsf(l), 0, 1)) | (fabsf(l) + sg[i].w + .3f < M->w ? 128 : 0); }      /* u8: how far it is sunk, in hundredths, for the wheels; 128: wholly under the road, not drawn */
    for (int k = 0; k < m->nput; k++) { const Put *P = &m->put[k]; const float r = P->m == TM_trunk ? 12.0f : P->m == TM_pad ? 4.0f : P->m == TM_cogfloor ? 11.0f : 0; if (r > 0) for (int i = P->m == TM_cogfloor ? 0 : g_ns; i < g_nall; i++) if (flatd(sg[i].c, v3(P->x * .1f, 0, P->z * .1f)) < r * P->s * .025f) sg[i].u8 |= 128; }      /* there the model itself is driven on: no road is drawn */
    float c = 0; for (int i = 0; i < g_ns; i++) { sg[i].cum = c; c += sg[i].len; } t_total = c;
    if (g_nall > g_ns) { float ca = sg[g_fork].cum, cb = sg[g_join].cum; for (int i = g_ns; i < g_nall; i++) sg[i].cum = ca + (cb - ca) * (i - g_ns + 0.5f) / (g_nall - g_ns); }
    for (int i = 0; i < g_nall; i++) for (int e = 0; e < 2; e++) {  /* walls rise from the ground at their ends; no edge where the shortcut joins */
        if (sg[i].et[e] == E_WALL && m->wall != WL_HOUSES) { int d = 3; for (int k = -3; k <= 3; k++) { int q = seg_go(i, k, 0); if (sg[q].et[e] != E_WALL && sg[q].kind != K_TUNNEL && abs(k) < d) d = abs(k); } sg[i].eh[e] = (uint8_t)(sg[i].eh[e] * (0.25f + 0.25f * d)); }
        Vec3 p = v3_add(sg[i].c, v3_scale(sg[i].r, (e ? 1 : -1) * (sg[i].w + 0.3f))); int a = i < g_ns ? g_ns : 0, b = i < g_ns ? g_nall : g_ns;
        for (int k = a; k < b; k++) if (fabsf(sg[k].c.y - p.y) < 2.5f && flatd(sg[k].c, p) < sg[k].w + (i < g_ns ? 0.8f : 0.2f)) { if (sg[i].et[e] != E_OPEN || i >= g_ns) sg[i].et[e] = E_NONE; break; }
        float r = 11; for (int k = 0; k < g_nall; k++) { int far = abs(k - i); if (far > g_ns / 2) far = g_ns - far; if (sg[k].kind == K_BRIDGE || sg[k].kind == K_GAP || (k < g_ns && i < g_ns && far < 14)) continue; Vec3 q = v3_sub(sg[k].c, sg[i].c); if ((q.x * sg[i].r.x + q.z * sg[i].r.z) * (e ? 1 : -1) <= 0) continue; float d = flatd(sg[k].c, sg[i].c) - sg[k].w - sg[i].w - 1.5f; if (d < r) r = d; } sg[i].reach[e] = (uint8_t)(10 * mote_clampf(r, 0.6f, 11));
    }
    for (int i = 0; i < g_nall; i++) if (sg[nx(i)].kind == K_GAP && sg[i].kind != K_GAP) for (int k = 2; k < 6; k++) sg[seg_go(i, -k, 0)].pad = 1;                   /* a boost strip before every jump */
}

/* the nearest place on the road, near piece `hint` */
static SMALL int track_near(Vec3 p, int hint, float *t_) {
    int best = hint; float bs = 1e18f, bt = 0; int q[40], n = 0, i = seg_go(hint, -3, 0); for (int k = 0; k < 15 && n < 39; k++) { q[n++] = i; if (i == g_fork) { int b = g_ns; for (int j = k + 1; j < 15 && n < 39; j++) { q[n++] = b; b = sg[b].next; } } i = sg[i].next; }
    for (int k = 0; k < n; k++) {
        const Seg *A = &sg[q[k]], *B = &sg[A->next]; float ex = B->c.x - A->c.x, ez = B->c.z - A->c.z, L2 = ex * ex + ez * ez; if (L2 < 1e-6f) continue; float t = mote_clampf(((p.x - A->c.x) * ex + (p.z - A->c.z) * ez) / L2, 0, 1), dx = p.x - A->c.x - ex * t, dz = p.z - A->c.z - ez * t, d = sqrtf(dx * dx + dz * dz), over = d - A->w; float s = d + (over > 0 ? over * 10 : 0);
        if (s < bs) { bs = s; best = q[k]; bt = t; }
    }
    *t_ = bt; return best;
}
static SMALL int track_query(Vec3 p, int hint, float *lat, float *prog, float *surfy, Vec3 *fwd, Vec3 *rgt, float *wid) {
    float t; int i = track_near(p, hint, &t), j = sg[i].next; const Seg *A = &sg[i], *B = &sg[j]; Vec3 pr = v3_lerp(A->c, B->c, t), R = v3_lerp(A->r, B->r, t); float rx = sqrtf(R.x * R.x + R.z * R.z);
    *lat = ((p.x - pr.x) * R.x + (p.z - pr.z) * R.z) / rx; *surfy = pr.y + *lat * R.y / rx + ((A->u8 & 127) * (1 - t) + (B->u8 & 127) * t) * .01f; float cj = B->cum; if (cj < A->cum) cj += t_total; float c = A->cum + (cj - A->cum) * t; if (c >= t_total) c -= t_total; *prog = c / t_total; *fwd = v3_norm(v3_lerp(A->f, B->f, t)); *rgt = v3_norm(R); *wid = A->w + (B->w - A->w) * t; return i;
}
static Vec3 track_point(int seg, float lateral) { return v3_add(sg[seg].c, v3_scale(sg[seg].r, lateral)); }

/* ---- the land ---- */
#define TG 45
static float TWORLD = 150; static int16_t terr_q[TG * TG]; static uint8_t s_hole[(TG - 1) * (TG - 1)];      /* heights in 64ths of a metre; 1: no land is drawn, it lies under the sea; more: the road passes, the land is sunk to this height (half metres, 2 = -40), 255: a tunnel passes under it; so that nobody sees into the hill */
#define GLOW4(q) fminf(fminf((q)[0], (q)[1]), fminf((q)[TG], (q)[TG + 1]))
#define SUNK(c) (((c) - 2) * .5f - 40)
#define TERR(i) (terr_q[i] * (1 / 64.0f))
static float s_edgey;                                             /* the lowest ground along the rim of the land: beyond it the country goes on, level, to the skyline */
static float terr_hill(float x, float z) { return 6.5f * sinf(x * 0.026f + 1.7f) * cosf(z * 0.024f - 0.6f) + 3.5f * sinf((x * 0.9f + z) * 0.018f + 0.4f) + 2.5f * cosf(x * 0.05f) * sinf(z * 0.046f); }
static float terr_gpos(int g) { return -TWORLD + 2.0f * TWORLD * g / (TG - 1); }
static SMALL float terr_height(float x, float z) {
    float fx = mote_clampf((x + TWORLD) / (2 * TWORLD) * (TG - 1), 0, TG - 1.001f), fz = mote_clampf((z + TWORLD) / (2 * TWORLD) * (TG - 1), 0, TG - 1.001f); int gx = (int)fx, gz = (int)fz; float tx = fx - gx, tz = fz - gz; const int16_t *p = &terr_q[gz * TG + gx];
    float a = p[0], b = p[1], c = p[TG], d = p[TG + 1]; return (tz > tx ? a + (c - a) * tz + (d - c) * tx : a + (b - a) * tx + (d - b) * tz) * (1 / 64.0f);      /* the two triangles as they are drawn */
}
static float liquid_at(float x, float z) { const float *p = g_map->pool; if (p[2] > 0) { float dx = x - p[0], dz = z - p[1]; if (dx * dx + dz * dz < p[2] * p[2]) return p[3]; } return g_map->sea; }
static float cone_at(float x, float z) {                          /* the volcano: a bowl inside a rim, then long slopes to the shore with ribs and gullies */
    const float *p = g_map->pool; float dx = x - p[0], dz = z - p[1], r = sqrtf(dx * dx + dz * dz), a = atan2f(dz, dx), rib = sinf(a * 7 + r * 0.03f) * 0.6f + sinf(a * 13 + 1) * 0.4f; if (r < p[2]) return p[3] - 3;
    if (r < p[2] + 6) return p[3] - 3 + (r - p[2]) / 6 * 12.5f; float t = (r - p[2] - 6) / 100; float h = p[3] + 9.5f - 39 * t + 9 * t * t; return h + rib * (1 + 5 * mote_clampf(t, 0, 0.5f));
}
static float terr_side(const Seg *s, int e) { if (s->kind == K_TUNNEL) return 8.2f; int t = s->et[e]; float h = s->eh[e] * 0.2f; return t == E_WALL ? h : t == E_DROP || t == E_RAIL ? -h : 0; }
static SMALL void terrain_build(void) {
    float ext = 0, low = 1e9f; for (int i = 0; i < g_nall; i++) { ext = fmaxf(ext, fmaxf(fabsf(sg[i].c.x), fabsf(sg[i].c.z))); low = fminf(low, sg[i].c.y); } TWORLD = fmaxf(ext + (g_map->terr == TR_HILLS ? 62 : 38), 110); const int sea = g_map->sea > -90;
    for (int gz = 0; gz < TG; gz++) for (int gx = 0; gx < TG; gx++) {
        float x = terr_gpos(gx), z = terr_gpos(gz); int bi = 0; float bd = 1e18f; for (int i = 0; i < g_nall; i++) { if (sg[i].kind == K_BRIDGE || sg[i].kind == K_GAP) continue; float dx = x - sg[i].c.x, dz = z - sg[i].c.z, d = dx * dx + dz * dz; if (d < bd) { bd = d; bi = i; } }
        const Seg *S = &sg[bi]; Vec3 R = S->r; float rx = sqrtf(R.x * R.x + R.z * R.z), lat = ((x - S->c.x) * R.x + (z - S->c.z) * R.z) / rx, d = sqrtf(bd), al = fabsf(lat); int e = lat > 0; float off = terr_side(S, e), h, near, k; const float reach = S->reach[e] * 0.1f;
        near = S->c.y + mote_clampf(lat, -S->w - 11, S->w + 11) * R.y / rx + off; if (al < S->w + 1.2f && S->kind != K_TUNNEL) near = S->c.y - 0.8f + fminf(0, off); else if (off == 0) near -= 0.8f * mote_clampf((S->w + 10 - al) / 4, 0, 1); else if (S->kind != K_TUNNEL) near -= 0.5f;
        switch (g_map->terr) {
        case TR_COAST: h = off > 0 ? S->c.y + off + 1.5f + 0.35f * terr_hill(x, z) : fmaxf(S->c.y + off - (d - S->w - 8) * 0.20f, g_map->sea - 3.5f); break;
        case TR_CONE: h = cone_at(x, z); break;
        case TR_FLAT: h = low - 7; break;
        case TR_DESK: h = near = g_map->pool[3] - .8f; if (off > 0) near = S->c.y + off - .5f; break;      /* a table top */
        case TR_DEEP: h = sea ? g_map->sea - 3 : low - 14; if (sea && off == 0) h = fmaxf(h, S->c.y - (g_map->props == PR_MARSH ? (d - S->w - 1.8f) * .5f : (d - S->w - 5) * 0.16f)); break;
        case TR_DAM: { const float *p = g_map->pool, r = sqrtf((x - p[0]) * (x - p[0]) + (z - p[1]) * (z - p[1])); h = S->c.y + off + .5f * terr_hill(x, z) + mote_clampf((d - 24) * 0.16f, 0, 16); if (r < p[2] + 1) { h = p[3] - 5; if (near > p[3] - .5f) near = p[3] - .5f; } else if (z > 40) h = fmaxf(h, p[3] + 2 + .25f * (r - p[2])); if (r > p[2] && z < 30 && h > 14 && fabsf(x) < 60) h = 5; { const float a = x - 27, b = z + 47, q = sqrtf(a * a + b * b); if (q < 13) h = near = q < 9 ? -3 : -3 + (q - 9) * 1.4f; } { static const int8_t RV[5][2] = { { 27, -52 }, { 6, -66 }, { -26, -58 }, { -62, -72 }, { -127, -90 } }; float m = 99; for (int i = 0; i < 4; i++) { const float ax = RV[i][0], az = RV[i][1], ex = RV[i + 1][0] - ax, ez = RV[i + 1][1] - az, t = mote_clampf(((x - ax) * ex + (z - az) * ez) / (ex * ex + ez * ez), 0, 1), dx = x - ax - ex * t, dz = z - az - ez * t; m = fminf(m, sqrtf(dx * dx + dz * dz)); } if (m < 15 && S->kind != K_TUNNEL) { const float v = m < 7 ? -2 : -2 + (m - 7) * .8f; h = fminf(h, v); near = fminf(near, v); } } break; }      /* the lake behind the dam, the valley below it */
        case TR_CANYON: { const float w = d + 4 * sinf(x * .13f + 1) + 4 * sinf(z * .11f), hi = fmaxf(S->c.y + off, 14); h = w < 24 ? S->c.y + off + .25f * terr_hill(x, z) : w < 37 ? hi + 7 : w < 50 ? hi + 15 : hi + 21 + .3f * terr_hill(x, z); if (h > 44) h = 44 + .2f * terr_hill(x, z); break; }      /* terraces, each with a wall of rock */
        default: h = S->c.y + off + terr_hill(x, z) + mote_clampf((d - 16) * 0.11f, 0, 18); }
        if (g_map->land2 == 8) { const float a = x - g_map->at2[0], b = z - g_map->at2[1], r = sqrtf(a * a + b * b), R = g_map->at2[2] + 5; if (r < R + 14 && S->c.y < 9) { const float v = 5.6f, u = mote_clampf((r - R) / 14, 0, 1); h = v + (h - v) * u; if (al > S->w + 1.2f && r < R) near = v; } }      /* the frozen lake is level */
        if (g_map->terr == TR_HILLS && g_map->pool[2] > 0) { const float *p = g_map->pool, r = sqrtf((x - p[0]) * (x - p[0]) + (z - p[1]) * (z - p[1])), R = p[2]; if (r < R + 9) { const float u = mote_clampf((r - R + 5) / 14, 0, 1), v = p[3] - 1.6f; h = v + (h - v) * u; near = fminf(near, al < S->w + 1.2f ? near : v + (near - v) * u); } }      /* a pond, a hollow in the hills */
        const int wet = g_map->props == PR_MARSH && S->kind != K_TUNNEL; const float edge = S->w + fminf(reach, wet ? 1.5f : 10), band = wet ? 4 : g_map->terr == TR_HILLS ? 13 : 9; k = mote_clampf((edge + band - d) / band, 0, 1); k = k * k * (3 - 2 * k); if (d > edge + band) k = 0; h = near * k + h * (1 - k); for (int i = 0; i < g_nall; i++) if (sg[i].kind == K_BRIDGE && flatd(sg[i].c, v3(x, 0, z)) < sg[i].w + 2.2f * TWORLD / (TG - 1) + 1) h = fminf(h, sg[i].c.y - 2.5f);      /* nothing of the hills stands through a bridge */ for (int i = 0; i < g_ns; i++) if (sg[i].kind == K_GROUND) for (int s = -1; s <= 1; s += 2) { const Seg *Q = &sg[i], *M = &sg[seg_go(i, -s, 0)]; if (M->kind != K_TUNNEL) continue; const float a = ((x - Q->c.x) * Q->f.x + (z - Q->c.z) * Q->f.z) * s, b = (x - Q->c.x) * Q->r.x + (z - Q->c.z) * Q->r.z; const int c = b > 0; if (a > -1 && a < 14 && fabsf(b) < Q->w + 9 && Q->et[c] != E_WALL) h = fminf(h, Q->c.y - 1 - (Q->et[c] == E_OPEN ? 0 : Q->eh[c] * .1f)); }      /* no piece of the hill stands out of a tunnel's mouth */
        terr_q[gz * TG + gx] = (int16_t)(mote_clampf(h, -500, 500) * 64);
    }
    s_edgey = 1e9f; for (int i = 0; i < TG; i++) { const int e[4] = { i, (TG - 1) * TG + i, i * TG, i * TG + TG - 1 }; for (int k = 0; k < 4; k++) s_edgey = fminf(s_edgey, TERR(e[k])); } for (int i = 0; i < g_nall; i++) if (sg[i].kind != K_BRIDGE && sg[i].kind != K_GAP) s_edgey = fminf(s_edgey, sg[i].c.y - 3);      /* and never above a road */
    memset(s_hole, 0, sizeof s_hole); const float gs = (TG - 1) / (2 * TWORLD);
    if (sea) for (int z = 0; z < TG - 1; z++) for (int x = 0; x < TG - 1; x++) { const int16_t *p = &terr_q[z * TG + x]; const int l = (int)((g_map->sea - 0.35f) * 64); if (p[0] < l && p[1] < l && p[TG] < l && p[TG + 1] < l) s_hole[z * (TG - 1) + x] = 1; }
    for (int i = 0; i < g_nall; i++) { const Seg *S = &sg[i], *N = &sg[S->next]; if (S->kind == K_GAP) continue; for (int hf = 0; hf < 2; hf++) for (int k = -3; k <= 3; k++) {
        Vec3 p = v3_add(v3_lerp(S->c, N->c, hf * 0.5f), v3_scale(S->r, k / 3.0f * (S->w + (sg[seg_go(i, 3, 0)].kind == K_TUNNEL || sg[seg_go(i, -3, 0)].kind == K_TUNNEL ? 2.0f : 0.6f)))); int gx = (int)((p.x + TWORLD) * gs), gz = (int)((p.z + TWORLD) * gs); if ((unsigned)gx >= TG - 1 || (unsigned)gz >= TG - 1) continue; float h = terr_height(p.x, p.z); uint8_t *o = &s_hole[gz * (TG - 1) + gx]; const int16_t *q = &terr_q[gz * TG + gx]; if (S->kind == K_TUNNEL && h > p.y + 7.2f && GLOW4(q) > (p.y + 5) * 64) { if (!*o) *o = 255; } else if (h > p.y - 0.12f && *o != 1) { const int c = (int)mote_clampf((p.y - (S->kind == K_BRIDGE ? 2.6f : 1.1f) + 40) * 2 + 2, 2, 254); if (!*o || c < *o) *o = (uint8_t)c; } } }
}
/* what is under a kart at (x, z) beside piece i: the height; -999 where there is nothing but air, water or lava far below */
static SMALL float floor_y(float x, float z, int i, float lat, float wid, float roady) {
    const Seg *S = &sg[i]; float a = fabsf(lat) - wid; int e = lat > 0; if (g_map->props >= PR_SQUARE) return roady; if (S->kind == K_GAP) return terr_height(x, z); if (a <= 0.35f || S->kind == K_TUNNEL) return roady; int t = S->et[e]; if (S->kind == K_BRIDGE) return terr_height(x, z); if (t == E_WALL) return roady; if (t == E_DROP || t == E_RAIL) return a < S->reach[e] * 0.1f ? roady - S->eh[e] * 0.2f : terr_height(x, z);
    const float rc = fminf(S->reach[e] * 0.1f, 10); if (rc < 3) return roady; return a < 1.6f ? roady : a < rc ? roady + (terr_height(x, z) - roady) * (a - 1.6f) / (rc - 1.6f) : terr_height(x, z);
}
