/* Figures drawn live from curves: the second kind of fighter beside PNG drawings (see README.md, "figure").
 * The file holds a few hundred numbers for the figure and a short row for each pose; the picture is made on the device, so poses can flow into each other.
 * Parts are drawn from the front to the back, hidden points are never worked out. Each point finds its distance to the nearest edge, and from that how the round surface
 * faces the light: three flat tones. Only pictures come from here: fractions (float) are allowed, the fight itself never sees them. */
#define FK_LW 144
#define FK_LH 124
#define FK_LX 72      /* where the feet are */
#define FK_LY 113
#define FK_LROOM 2600      /* points of the box round the largest part */
typedef struct { float x, y; } FkP; typedef struct { float d, n; } FkNear; typedef struct { FkP o; float c, s, k; } FkSpot;
typedef struct { float v[FK_LIVE_VALUES]; uint8_t face, flags; } FkStance;
typedef struct {      /* the working room of one figure; each processor core can fill one at the same time */
    uint8_t part[FK_LW * FK_LH], col[FK_LW * FK_LH]; FkNear near[FK_LROOM]; int16_t cross[FK_LH][10]; uint8_t crosses[FK_LH]; FkP line[140], line2[140]; float wide[140], wide2[140]; FkSpot spot[16]; uint8_t group[100], seam[100]; int x0, y0, x1, y1;
    const FkFigure *fig; FkStance from, now; const FkCel *key; int16_t age; uint8_t fresh, begun; float zoom, drawn;      /* zoom: how large it is wanted, 1 = full (0 counts as 1) */
    uint8_t large, lo, hi; float ox, oy, round[100];      /* the large picture, see fk_large. line2, wide2: too large for the stack: a core of the console has 4 KB and the system has used 1.8 of them when a figure is drawn */
} FkLive;
#define FK_L1 (-.4511f)      /* where the light comes from: left, above, in front */
#define FK_L2 (-.7018f)
#define FK_L3 (.5514f)
static inline float fk_min(float a, float b) { return a < b ? a : b; }
static inline float fk_max(float a, float b) { return a > b ? a : b; }
static inline int fk_least(int a, int b) { return a < b ? a : b; }
static inline int fk_most(int a, int b) { return a > b ? a : b; }
static inline float fk_root(float x) {      /* the square root as one instruction */
#ifdef __arm__
    float r; __asm__("vsqrt.f32 %0, %1" : "=t"(r) : "t"(x)); return r;
#else
    return sqrtf(x);
#endif
}
/* a smooth line through the points; those in corner stay sharp */
static FK_HOT(fk_smooth) int fk_smooth(const FkP *P, int n, bool closed, float tens, unsigned corner, FkP *out, int most) {
    int m = 0; for (int i = 0; i < (closed ? n : n - 1); i++) {
        const int j = i + 1 < n ? i + 1 : 0; const FkP p1 = P[i], p2 = P[j], p0 = i > 0 ? P[i - 1] : closed ? P[n - 1] : p1, p3 = j + 1 < n ? P[j + 1] : closed ? P[0] : p2; FkP a = { (p2.x - p0.x) * tens, (p2.y - p0.y) * tens }, b = { (p3.x - p1.x) * tens, (p3.y - p1.y) * tens }; const FkP e = { p2.x - p1.x, p2.y - p1.y }; const float L = fk_root(e.x * e.x + e.y * e.y) * 1.2f;
        float l = fk_root(a.x * a.x + a.y * a.y); if (l > L && l > 0) { a.x *= L / l; a.y *= L / l; }
        l = fk_root(b.x * b.x + b.y * b.y); if (l > L && l > 0) { b.x *= L / l; b.y *= L / l; }
        if (corner >> i & 1) a = (FkP){ e.x * .6f, e.y * .6f };
        if (corner >> j & 1) b = (FkP){ e.x * .6f, e.y * .6f };
        const int s = !closed ? 4 : L < 5 ? 2 : L < 9 ? 3 : L < 16 ? 4 : most; const float is = 1.f / s;
        for (int k = 0; k < s; k++) { const float t = k * is, q = t * t, c = q * t, h0 = 2 * c - 3 * q + 1, h1 = c - 2 * q + t, h2 = 3 * q - 2 * c, h3 = c - q; out[m++] = (FkP){ h0 * p1.x + h1 * a.x + h2 * p2.x + h3 * b.x, h0 * p1.y + h1 * a.y + h2 * p2.y + h3 * b.y }; }
    }
    if (!closed) out[m++] = P[n - 1];
    return m;
}
typedef struct { int id, mat, x0, y0, w, h, cx, cy, flat; float R, bias; } FkJob;      /* flat: -1 = round */
static FK_HOT(fk_finish) void fk_finish(FkLive *v, const FkJob *j, bool sq) {      /* the tone of every point, then the shadow on what lies behind */
    float R = 0; if (v->large && j->flat < 0 && v->round[j->id] > 0) R = fk_max(fk_min(v->round[j->id] * v->drawn, j->R), .3f);
    else if (j->flat < 0) { for (int i = 0; i < j->w * j->h; i++) if (v->near[i].d > R && v->near[i].d < 1e8f) R = v->near[i].d; if (sq) R = fk_root(R); if (!v->large) v->round[j->id] = R / v->drawn; R = fk_max(fk_min(R, j->R), .3f); }
    const float iR = R > 0 ? 1 / R : 0;
    for (int y = 0; y < j->h; y++) { const int at = (y + j->y0) * FK_LW + j->x0; uint8_t *p = v->part + at, *c = v->col + at; const FkNear *r = v->near + y * j->w;
        for (int x = 0; x < j->w; x++) {
            const float d0 = r[x].d; if (d0 <= 0 || p[x]) continue;
            int l = 2; if (c[x]) l = 1; else if (j->flat >= 0) l = j->flat; else { const float d = sq ? fk_root(d0) : d0, q = 1 - d * iR; float t = FK_L3; if (q > 0) t = q * (sq ? r[x].n / fk_max(d, .01f) : r[x].n) + fk_root(fk_max(1 - q * q, 0)) * FK_L3; t = t * .5f + .5f + j->bias; l = t < .60f ? 1 : t > .86f ? 3 : 2; }
            p[x] = (uint8_t)j->id; c[x] = (uint8_t)(j->mat * 4 + l);
        } }
    if (j->cy) for (int y = 0; y < j->h; y++) { const FkNear *r = v->near + y * j->w; for (int x = 0; x < j->w; x++) { const float d0 = r[x].d; if (d0 <= 0) continue; const int full = (sq ? d0 > .36f : d0 > .6f) ? 1 : 0, yy = y + j->y0 + (j->cy >> 1) + (j->cy & full), xx = x + j->x0 + j->cx; for (int k = y + j->y0 + 1; k <= yy; k++) if (k < FK_LH && (unsigned)xx < FK_LW && !v->part[k * FK_LW + xx]) v->col[k * FK_LW + xx] = 1; } }
}
static void fk_grow(FkLive *v, const FkJob *j) { v->x0 = fk_least(v->x0, j->x0); v->y0 = fk_least(v->y0, j->y0); v->x1 = fk_most(v->x1, j->x0 + j->w); v->y1 = fk_most(v->y1, j->y0 + j->h); }
static bool fk_bounds(const FkLive *v, FkJob *j, int n, float more) {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (int i = 0; i < n; i++) { const FkP p = v->line[i]; x0 = fk_min(x0, p.x); y0 = fk_min(y0, p.y); x1 = fk_max(x1, p.x); y1 = fk_max(y1, p.y); }
    j->x0 = fk_most((int)(x0 - more) - 1, 0); j->y0 = fk_most((int)(y0 - more) - 1, v->lo); j->w = fk_least((int)(x1 + more) + 2, FK_LW) - j->x0; j->h = fk_least((int)(y1 + more) + 2, v->hi ? v->hi : FK_LH) - j->y0; return j->w > 0 && j->h > 0;
}
static FK_HOT(fk_fill) void fk_fill(FkLive *v, int n, const FkJob *j, bool direct) {      /* the inside of a closed line; direct: painted at once in one tone */
    const FkP *q = v->line; memset(v->crosses, 0, (unsigned)j->h); FkP a = q[n - 1];
    for (int i = 0; i < n; i++) {      /* every edge leaves its crossing in the rows it passes, sorted */
        const FkP b = q[i], lo = a.y < b.y ? a : b, hi = a.y < b.y ? b : a; const int y0 = fk_most((int)ceilf(lo.y - .5f) - j->y0, 0), y1 = fk_least((int)ceilf(hi.y - .5f) - j->y0, j->h); a = b; if (y0 >= y1) continue;
        const float k = (hi.x - lo.x) / (hi.y - lo.y); float x = lo.x + ((float)(y0 + j->y0) + .5f - lo.y) * k + .5f - j->x0;
        for (int y = y0; y < y1; y++, x += k) { int m = v->crosses[y]; if (m >= 10) continue; const int16_t u = (int16_t)fk_most((int)x, 0); int16_t *X = v->cross[y]; v->crosses[y] = (uint8_t)(m + 1); for (; m > 0 && X[m - 1] > u; m--) X[m] = X[m - 1]; X[m] = u; }
    }
    for (int y = 0; y < j->h; y++) { const int16_t *X = v->cross[y]; const int at = (y + j->y0) * FK_LW + j->x0; uint8_t *p = v->part + at, *c = v->col + at; FkNear *r = v->near + y * j->w;
        for (int i = 0; i + 1 < v->crosses[y]; i += 2) { const int s = X[i], e = fk_least(X[i + 1], j->w); if (direct) { for (int x = s; x < e; x++) if (!p[x]) { p[x] = (uint8_t)j->id; c[x] = (uint8_t)(j->mat * 4 + j->flat); } } else for (int x = s; x < e; x++) r[x].d = 1e9f; } }
}
/* where along a row lies the foot of the point on the edge between its two ends? x in [l, r) does, x behind the second end is in [e0, e1) */
static inline void fk_split(float t0, float dt, int x0, int x1, int *l, int *r) {      /* t at x is t0 + dt * (x - x0) */
    if (fabsf(dt) < 1e-6f) { const bool in = t0 >= 0 && t0 <= 1; *l = x0; *r = in ? x1 : x0; return; }
    const float k = 1 / dt; float a = -t0 * k, b = (1 - t0) * k; if (a > b) { const float c = a; a = b; b = c; }
    const float n = (float)(x1 - x0); a = a < 0 ? 0 : a > n ? n : a; b = b < -1 ? -1 : b > n ? n : b; int i = (int)a; if ((float)i < a) i++; *l = x0 + i; *r = x0 + (int)(b + 1); if (*r > x1) *r = x1; if (*r < *l) *r = *l;
}
typedef struct { float at, by; } FkSide;      /* where a line crosses the row, and how far it moves with each row */
static inline FkSide fk_side(float a, float b, float c) { if (fabsf(a) < 1e-3f) a = a < 0 ? -1e-3f : 1e-3f; const float k = -1 / a; return (FkSide){ c * k, b * k }; }      /* a x + b y + c = 0 */
static FK_HOT(fk_edges) void fk_edges(FkLive *v, int n, const FkJob *j) {      /* the nearest edge of every point that is not hidden. Only points straight inside an edge can be nearest to it, and only a corner that bends inwards can be nearest itself */
    const FkP *q = v->line; const float R = j->R + .3f, R2 = R * R; float area = 0, px = 0, py = 0; bool had = false;
    for (int i = 0; i < n; i++) { const FkP a = q[i], b = q[i + 1 < n ? i + 1 : 0]; area += a.x * b.y - b.x * a.y; }
    const float way = area > 0 ? 1 : -1; { int k = n - 1; for (int c = 0; c < n && !had; c++, k--) { const FkP a = q[k], b = q[k + 1 < n ? k + 1 : 0]; const float ex = b.x - a.x, ey = b.y - a.y, ll = ex * ex + ey * ey; if (ll > 1e-5f) { const float in = 1 / fk_root(ll); px = ex * in; py = ey * in; had = true; } } }
    for (int i = 0; i < n; i++) {
        const FkP a = q[i], b = q[i + 1 < n ? i + 1 : 0]; const float ex = b.x - a.x, ey = b.y - a.y, ll = ex * ex + ey * ey; if (ll < 1e-5f) continue;
        const float len = fk_root(ll), in = 1 / len, ux = ex * in, uy = ey * in, nx = -uy * way, ny = ux * way, bend = (px * uy - py * ux) * way, ax = a.x - .5f - j->x0, ay = a.y - .5f - j->y0, tone = -(nx * FK_L1 + ny * FK_L2);
        if (bend < -.08f) {      /* the corner before this edge bends inwards: the wedge between the two edges */
            const float mx = -py * way, my = px * way; float t = fk_min(0, fk_min(ny, my)), d = fk_max(0, fk_max(ny, my)); if (mx * nx < 0 || px * ux + py * uy < 0) { t = fk_min(t, -1); d = fk_max(d, 1); }
            const int y0 = fk_most((int)(ay + t * R - .5f), 0), y1 = fk_least((int)(ay + d * R + 1.5f), j->h); FkSide s0 = fk_side(px, py, .3f), s1 = fk_side(-ux, -uy, .3f); const bool r0 = px >= 0, r1 = ux <= 0; float dy = (float)y0 - ay; s0.at += s0.by * dy; s1.at += s1.by * dy;
            for (int y = y0; y < y1; y++, dy += 1, s0.at += s0.by, s1.at += s1.by) {
                float l = -R, r = R; if (r0) l = fk_max(l, s0.at); else r = fk_min(r, s0.at); if (r1) l = fk_max(l, s1.at); else r = fk_min(r, s1.at); if (r < l) continue;
                const int x0 = fk_most((int)(l + ax), 0), x1 = fk_least((int)(r + ax) + 1, j->w); FkNear *o = v->near + y * j->w; const uint8_t *p = v->part + (y + j->y0) * FK_LW + j->x0; const float yy = dy * dy; float dx = (float)x0 - ax;
                for (int x = x0; x < x1; x++, dx += 1) { const float dd = dx * dx + yy; if (dd < o[x].d && dd < R2 && !p[x]) { o[x].d = dd + 1e-5f; o[x].n = -(dx * FK_L1 + dy * FK_L2); } }
            }
        }
        px = ux; py = uy;
        const float t = fk_min(0, ey) + fk_min(0, ny * R), d = fk_max(0, ey) + fk_max(0, ny * R); const int y0 = fk_most((int)(ay + t - .5f), 0), y1 = fk_least((int)(ay + d + 1.5f), j->h);      /* the strip inside the edge */
        FkSide s[4] = { fk_side(ux, uy, .4f), fk_side(-ux, -uy, len + .4f), fk_side(nx, ny, .1f), fk_side(-nx, -ny, R) }; const bool left[4] = { ux >= 0, ux <= 0, nx >= 0, nx <= 0 }; const float dy = (float)y0 - ay; float row = dy * ny; for (int k = 0; k < 4; k++) s[k].at += s[k].by * dy;
        for (int y = y0; y < y1; y++, row += ny) {
            float l = -1e4f, r = 1e4f; for (int k = 0; k < 4; k++) { if (left[k]) l = fk_max(l, s[k].at); else r = fk_min(r, s[k].at); s[k].at += s[k].by; } if (r < l) continue;
            const int x0 = fk_most((int)(l + ax + 1) , 0), x1 = fk_least((int)(r + ax + 1), j->w); FkNear *o = v->near + y * j->w; const uint8_t *p = v->part + (y + j->y0) * FK_LW + j->x0; float c = ((float)x0 - ax) * nx + row;
            for (int x = x0; x < x1; x++, c += nx) { const float dd = c * c; if (dd < o[x].d && !p[x]) { o[x].d = dd + 1e-5f; o[x].n = c * tone; } }
        }
    }
}
static FK_HOT(fk_tube) void fk_tube(FkLive *v, int n, const FkJob *j) {      /* a limb, lock of hair or cloth along a line */
    const FkP *q = v->line; const float *w = v->wide;
    for (int i = 0; i + 1 < n; i++) {
        const FkP a = q[i]; const float ex = q[i + 1].x - a.x, ey = q[i + 1].y - a.y, ll = fk_max(ex * ex + ey * ey, 1e-6f), il = 1 / ll, len = fk_root(ll), in = 1 / len, ra = w[i] + .06f, dr = w[i + 1] - w[i], R = fk_max(ra, ra + dr) + .04f; const bool steep = fabsf(ey) > .3f; const float ie = steep ? 1 / ey : 0, reach = steep ? R * fabsf(ie) * len : 0, nx = -ey * in, ny = ex * in, tone = nx * FK_L1 + ny * FK_L2;
        const bool dot = ll < 1e-5f; if (dot && i) continue;      /* no length: a ball */
        const int xa = fk_most((int)(fk_min(a.x, a.x + ex) - R) - j->x0, 0), xb = fk_least((int)(fk_max(a.x, a.x + ex) + R) + 1 - j->x0, j->w), y0 = fk_most((int)(fk_min(a.y, a.y + ey) - R) - j->y0, 0), y1 = fk_least((int)(fk_max(a.y, a.y + ey) + R) + 1 - j->y0, j->h);
        for (int y = y0; y < y1; y++) {
            FkNear *o = v->near + y * j->w; const float py = (float)(y + j->y0) + .5f - a.y, off = a.x - .5f - j->x0; int x0 = xa, x1 = xb, l, e; if (steep) { const float mid = off + py * ex * ie; x0 = fk_most(x0, (int)(mid - reach)); x1 = fk_least(x1, (int)(mid + reach) + 2); }
            if (x0 >= x1) continue;
            const float px = (float)x0 - off, dt = ex * il, t0 = (px * ex + py * ey) * il; if (dot) l = e = x0; else fk_split(t0, dt, x0, x1, &l, &e);
            float c = (px + (float)(l - x0)) * nx + py * ny, rr = ra + dr * (t0 + dt * (float)(l - x0)); const float drr = dr * dt; for (int x = l; x < e; x++, c += nx, rr += drr) { const float d = rr - fabsf(c); if (d > 0 && d > o[x].d) { o[x].d = d; o[x].n = c < 0 ? -tone : tone; } }
            for (int end = 0; end < (dot ? 1 : 2); end++) {      /* the round ends */
                const float cx = end ? ex : 0, cy = py - (end ? ey : 0), r = end ? ra + dr : ra, r2 = r * r, yy = cy * cy; if (yy >= r2) continue;
                int c0, c1; if (dot) { c0 = x0; c1 = x1; } else if ((dt > 0) == (end == 1) && dt != 0) { c0 = e; c1 = x1; } else if (dt != 0) { c0 = x0; c1 = l; } else { c0 = l == e && (t0 > 1) == (end == 1) ? x0 : x1; c1 = x1; }
                float dx = (float)c0 - off - cx; for (int x = c0; x < c1; x++, dx += 1) { const float dd = dx * dx + yy; if (dd >= r2) continue; const float m = fk_root(dd), d = r - m; if (d > o[x].d) { o[x].d = d; o[x].n = (dx * FK_L1 + cy * FK_L2) / fk_max(m, .01f); } }
            }
        }
    }
}
static FkP fk_in(const FkSpot *f, float x, float y) { x *= f->k; y *= f->k; return (FkP){ f->o.x + x * f->c - y * f->s, f->o.y + x * f->s + y * f->c }; }
static void fk_spots(const FkFigure *f, const float *q, float z, FkSpot *spot) {      /* where the places are that the parts hang on */
    const float *num = q + 2 * f->npoint;
    for (int i = 0; i < f->nplace; i++) { const FkPlace *p = &f->place[i]; float a = 0; FkSpot *o = &spot[i];
        if (p->from != 255) a = atan2f(q[2 * p->to] - q[2 * p->from], q[2 * p->from + 1] - q[2 * p->to + 1]) * 57.29578f * p->share * .1f;
        if (p->turn != 255) a += num[p->turn];
        o->o = p->in ? fk_in(&spot[p->in - 1], p->x * .125f, p->y * .125f) : (FkP){ q[2 * p->at] * z, q[2 * p->at + 1] * z }; o->c = cosf(a * .0174533f); o->s = sinf(a * .0174533f); o->k = (p->size != 255 ? num[p->size] : 1) * z; }
}
static int fk_links(FkLive *v, int m, float each, float thin) {      /* a line becomes a chain or a plait: thick in the middle of every link, thin between two */
    FkP *const to = v->line2; float *const w = v->wide2; int n = 0; float at = 0; const float step = each * .5f; float next = 0; if (step < .8f) return m;
    for (int i = 0; i + 1 < m && n < 138; i++) { const FkP a = v->line[i], b = v->line[i + 1]; const float x = b.x - a.x, y = b.y - a.y, l = fk_root(x * x + y * y); if (l < .001f) continue;
        while (next <= at + l && n < 138) { const float u = (next - at) / l; to[n] = (FkP){ a.x + x * u, a.y + y * u }; w[n] = (v->wide[i] + (v->wide[i + 1] - v->wide[i]) * u) * (n & 1 ? 1 : thin); n++; next += step; } at += l; }
    if (n < 2) return m;
    memcpy(v->line, to, (unsigned)n * sizeof to[0]); memcpy(v->wide, w, (unsigned)n * sizeof w[0]); return n;
}
static FK_HOT(fk_part) void fk_part(FkLive *v, const FkPart *p, int id) {
    const FkFigure *f = v->fig; const float *q = v->now.v, *num = q + 2 * f->npoint; const int kind = p->kind == 3 ? 0 : p->kind; unsigned corner = p->corner; FkP P[20]; FkJob j = { .id = id, .mat = p->colour, .cx = p->cx, .cy = p->cy, .R = p->bulge * .1f * v->drawn, .bias = p->bias * .01f, .flat = p->flat ? p->flat : -1 }; int n = p->n, m; float big = 0; const FkDot *dot = f->dot + p->at;
    if (p->when && ((v->now.flags >> ((p->when - 1) >> 1) & 1) == ((p->when - 1) & 1))) return;
    v->group[id] = p->group; v->seam[id] = p->seam;
    for (int i = 0; i < n; i++) { const FkDot d = dot[i]; FkP o; if (!d.place) o = (FkP){ q[2 * d.x] * v->drawn, q[2 * d.x + 1] * v->drawn }; else { const FkPlace *pl = &f->place[d.place - 1]; float x = d.x * .25f, y = d.y * .25f; if (d.sway) { x += num[pl->sx] * d.sway * .1f; y += num[pl->sy] * d.sway * .1f; } o = fk_in(&v->spot[d.place - 1], x, y); } P[i] = (FkP){ o.x + v->ox + FK_LX, o.y + v->oy + FK_LY }; }
    if (p->kind == 3) {      /* a blade: its line is worked out from root and tip */
        const FkP a = P[0], t = P[1]; const float x = t.x - a.x, y = t.y - a.y, L = fk_root(x * x + y * y), w = f->width[p->wide] * .05f * (dot[0].place ? v->spot[dot[0].place - 1].k : v->drawn), i1 = L > .1f ? 1 / L : 0, ux = x * i1, uy = y * i1, b = ((int)(p->corner & 255) - 128) * .01f * L, from = (p->corner >> 8) * .01f; if (L < 2) return;
        static const float ALL[7][3] = { { 0, -.5f, 0 }, { .45f, -1, 1 }, { .8f, -.8f, .7f }, { 1, 0, 0 }, { .7f, .7f, .8f }, { .4f, .8f, 1 }, { 0, .5f, 0 } }, END[6][3] = { { 0, -.95f, .85f }, { .5f, -.7f, .5f }, { 1, 0, 0 }, { .5f, .5f, .5f }, { 0, .9f, .85f }, { .2f, 0, .85f } };      /* along, across in widths, how much of the bend */
        n = from > 0 ? 6 : 7; corner = from > 0 ? 0x35 : 8; for (int i = 0; i < n; i++) { const float *r = from > 0 ? END[i] : ALL[i], s = (from > 0 ? from + (1 - from) * r[0] : r[0]) * L, o = r[1] * w + r[2] * b; P[i] = (FkP){ a.x + ux * s - uy * o, a.y + uy * s + ux * o }; }
    }
    if (p->kind == 2) { const FkP A = P[0], B = P[1], C = P[2]; P[1] = (FkP){ (A.x + B.x) / 2, (A.y + B.y) / 2 }; P[2] = B; P[3] = (FkP){ B.x + (C.x - B.x) * .45f, B.y + (C.y - B.y) * .45f }; P[4] = C; n = 5; }
    m = fk_smooth(P, n, kind == 0, kind == 2 ? .45f : .5f, corner, v->line, v->large ? 7 : 4);
    if (kind) { const float k = dot[0].place ? v->spot[dot[0].place - 1].k : v->drawn, w0 = p->grow0 != 255 ? num[p->grow0] : 1, w1 = p->grow1 != 255 ? num[p->grow1] : 1; const uint8_t *r = f->width + p->wide;
        for (int i = 0; i < m; i++) { const float u = i * .25f; int a = i >> 2; if (a > n - 2) a = n - 2; const float t = u - a; v->wide[i] = (r[a] * (1 - t) + r[a + 1] * t) * .05f * k * (w0 + (w1 - w0) * u / (n - 1)); big = fk_max(big, v->wide[i]); }
        if (kind == 1 && p->flat && p->bias && m > 2) { FkP was = v->line[0]; for (int i = 0; i < m; i++) { const FkP a = was, b = v->line[i], c = v->line[i + 1 < m ? i + 1 : i]; const float x = c.x - a.x, y = c.y - a.y, k = p->bias * .04f * v->wide[i] / fk_max(fk_root(x * x + y * y), .01f); was = b; v->line[i] = (FkP){ b.x - y * k, b.y + x * k }; big = fk_max(big, v->wide[i]); } }      /* a strand beside the middle */
        if (kind == 1 && p->corner) m = fk_links(v, m, (p->corner & 255) * .25f * k, (p->corner >> 8) * .01f); }
    if (!fk_bounds(v, &j, m, big)) return;
    if (v->large && j.w * j.h > FK_LROOM) {      /* in slices, the lowest first: the shadow of a part falls downwards */
        const int top = j.y0, each = FK_LROOM / j.w; for (int end = top + j.h; end > top; end = j.y0) { j.y0 = fk_most(end - each, top); j.h = end - j.y0; memset(v->near, 0, (unsigned)(j.w * j.h) * sizeof v->near[0]); if (kind) fk_tube(v, m, &j); else { fk_fill(v, m, &j, false); if (j.flat < 0) fk_edges(v, m, &j); } fk_finish(v, &j, !kind); fk_grow(v, &j); } return; }
    if (j.w * j.h > FK_LROOM) { j.h = FK_LROOM / j.w; if (j.h < 1) return; }
    memset(v->near, 0, (unsigned)(j.w * j.h) * sizeof v->near[0]); if (kind) fk_tube(v, m, &j); else { fk_fill(v, m, &j, false); if (j.flat < 0) fk_edges(v, m, &j); }
    fk_finish(v, &j, !kind); fk_grow(v, &j);
}
static void fk_smear(FkLive *v, float f, const float *q) {      /* the smear of a blow: crescents, thin at the tail. f: how much of it is there, below 0: it goes round the other way. q: turn, size, flatness, centre x, y */
    const FkArc *a = v->fig->arc; const float way = f < 0 ? -1 : 1, turn = q[0] * way, big = q[1] * v->drawn, sq = q[2] * .95f; f = fabsf(f); if (f < .03f) return;
    for (int k = v->fig->narc - 1; k >= 0; k--) {
        FkJob j = { .id = 1 + k, .mat = a[k].colour, .flat = 2 }; const float to = a[k].to + turn, from = to + (a[k].from - a[k].to) * f, r0 = a[k].r0 * .25f * big, r1 = a[k].r1 * .25f * big, mid = (r0 + r1) / 2; v->group[1 + k] = 250; v->seam[1 + k] = 0;
        for (int i = 0; i < 22; i++) { const float t = i / 21.f, w = t * (1.25f - .25f * t), g = (from + (to - from) * t) * .0174533f, c = cosf(g), s = sinf(g) * sq * way, h = fk_max((r1 - r0) / 2 * w, i ? .62f : 0), x = q[3] * v->drawn + v->ox + FK_LX, y = q[4] * v->drawn + v->oy + FK_LY; const float o = h * (1 + a[k].jag * .01f * (i % 3 == 1)), n = h * (1 + a[k].jag * .006f * (i % 4 == 2)); v->line[i] = (FkP){ x + c * (mid + o), y + s * (mid + o) }; v->line[43 - i] = (FkP){ x + c * (mid - n), y + s * (mid - n) }; }
        if (fk_bounds(v, &j, 44, 0)) { fk_fill(v, 44, &j, true); fk_grow(v, &j); }
    }
}
static FK_HOT(fk_clean) void fk_clean(FkLive *v) {      /* stray points of a tone go; where a part lies over another there is a fine line */
    v->x0 = fk_most(v->x0, 1); v->y0 = fk_most(v->y0, 1); v->x1 = fk_least(v->x1, FK_LW - 1); v->y1 = fk_least(v->y1, FK_LH - 1);
    for (int y = v->y0; y < v->y1; y++) { const uint8_t *p = v->part + y * FK_LW; uint8_t *c = v->col + y * FK_LW;
        for (int x = v->x0; x < v->x1; x++) { const int i = p[x]; if (!i) continue; const uint8_t t = c[x]; if ((p[x + 1] == i && c[x + 1] == t) || (p[x + FK_LW] == i && c[x + FK_LW] == t) || (p[x - 1] == i && c[x - 1] == t) || (p[x - FK_LW] == i && c[x - FK_LW] == t)) continue;
            int l = -1; if (p[x + 1] == i) l = c[x + 1]; if (p[x - 1] == i && c[x - 1] > l) l = c[x - 1]; if (p[x + FK_LW] == i && c[x + FK_LW] > l) l = c[x + FK_LW]; if (p[x - FK_LW] == i && c[x - FK_LW] > l) l = c[x - FK_LW]; if (l >= 0) c[x] = (uint8_t)l; } }
    for (int y = v->y1 - 1; y >= v->y0; y--) { const uint8_t *p = v->part + y * FK_LW; uint8_t *c = v->col + y * FK_LW;
        for (int x = v->x1 - 1; x >= v->x0; x--) { const int i = p[x], a = p[x - FK_LW], b = p[x - 1]; if (!i || (a <= i && b <= i) || !v->seam[i]) continue; const int g = v->group[i]; if ((a > i && v->group[a] != g && v->seam[a]) || (b > i && v->group[b] != g && v->seam[b])) c[x] &= 0xFC; } }
}
static void fk_face(FkLive *v) {      /* hand-set points, only on the parts that carry the face */
    const FkFigure *f = v->fig; if (!f->nface) return;
    const FkFaceArt *a = &f->face[v->now.face]; FkSpot s = v->spot[f->facein - 1]; s.k = v->drawn; const FkP o = fk_in(&s, f->facex * .125f, f->facey * .125f); const int x0 = (int)floorf(o.x + f->shiftx * .125f * v->drawn + v->ox + FK_LX + .5f), y0 = (int)floorf(o.y + f->shifty * .125f * v->drawn + v->oy + FK_LY + .5f);
    if (v->large) {      /* twice as large, slanting edges filled in, so that no point becomes a square */
        for (int y = 0; y < a->h * 2; y++) for (int x = 0; x < a->w * 2; x++) { const int i = x >> 1, j = y >> 1, h = x & 1 ? 1 : -1, u = y & 1 ? 1 : -1;
            #define INK(i, j) ((unsigned)(i) < a->w && (unsigned)(j) < a->h ? a->ink[(j) * a->w + (i)] : 0)
            const int side = INK(i + h, j), up = INK(i, j + u), other = INK(i - h, j), down = INK(i, j - u); int k = INK(i, j); if (side == up && side != down && up != other) k = side;
            #undef INK
            const int X = x0 + x, Y = y0 + y; if (!k || (unsigned)X >= FK_LW || Y < v->lo || Y >= v->hi) continue; const int at = Y * FK_LW + X, p = v->part[at]; if (p > FK_ARCS && f->part[p - 1 - FK_ARCS].face) v->col[at] = (uint8_t)((f->ink + k - 1) * 4 + 2); }
        return; }
    for (int y = 0; y < a->h; y++) for (int x = 0; x < a->w; x++) { const int k = a->ink[y * a->w + x], X = x0 + x, Y = y0 + y; if (!k || (unsigned)X >= FK_LW || (unsigned)Y >= FK_LH) continue; const int i = Y * FK_LW + X, p = v->part[i]; if (p > FK_ARCS && f->part[p - 1 - FK_ARCS].face) v->col[i] = (uint8_t)((f->ink + k - 1) * 4 + 2); }
}
static __attribute__((noinline)) void fk_live_draw(FkLive *v) {      /* the picture of the present pose; costly, so only when the pose has changed. Two figures can be drawn at once, one on each core */
    const float z = v->zoom > 0 ? v->zoom : 1; if (!v->fig || (!v->fresh && v->drawn == z)) return;
    v->drawn = z;
    const FkFigure *f = v->fig; const float *num = v->now.v + 2 * f->npoint; memset(v->part, 0, sizeof v->part); memset(v->col, 0, sizeof v->col); v->x0 = FK_LW; v->y0 = FK_LH; v->x1 = v->y1 = 0; if (!v->large) v->hi = FK_LH;
    fk_spots(f, v->now.v, z, v->spot); for (int i = f->npart - 1; i >= 0; i--) fk_part(v, &f->part[i], i + 1 + FK_ARCS);
    if (f->narc) { const float q[5] = { num[f->smear + 1], num[f->smear + 2], num[f->smear + 3], v->now.v[2 * f->smearat], v->now.v[2 * f->smearat + 1] }; fk_smear(v, num[f->smear], q); }
    fk_clean(v); fk_face(v); v->fresh = 0;
}
static FK_HOT(fk_live_paint) void fk_live_paint(uint16_t *fb, const FkLive *v, int x, int y, int face, const uint16_t *colour) {      /* the feet at x, y */
    for (int r = v->y0; r < v->y1; r++) { const int Y = r - FK_LY + y; if ((unsigned)Y >= 128) continue; const uint8_t *p = v->part + r * FK_LW, *c = v->col + r * FK_LW; uint16_t *d = fb + Y * 128;
        if (face > 0) { const int o = x - FK_LX, a = fk_most(v->x0, -o), b = fk_least(v->x1, 128 - o); for (int i = a; i < b; i++) if (p[i]) d[i + o] = colour[c[i]]; }
        else { const int o = x - 1 + FK_LX, a = fk_most(v->x0, o - 127), b = fk_least(v->x1, o + 1); for (int i = a; i < b; i++) if (p[i]) d[o - i] = colour[c[i]]; } }
}
/* ---- poses that flow into each other ---- */
static void fk_stance(const FkFigure *f, int k, FkStance *o) {
    const int np = 2 * f->npoint, n = np + f->nnumber; const int8_t *d = f->pose + k * (n + 2); memset(o, 0, sizeof *o); for (int i = 0; i < np; i += 2) { o->v[i] = d[i] * .5f; o->v[i + 1] = d[i + 1] * .5f - 42; }
    for (int i = np; i < n; i++) o->v[i] = d[i] * (f->angles >> (i - np) & 1 ? 1.5f : .0625f);
    o->face = (uint8_t)d[n]; o->flags = (uint8_t)d[n + 1];
}
static float fk_far_apart(FkP a, FkP b) { const float x = b.x - a.x, y = b.y - a.y; return fk_root(x * x + y * y); }
static FkP fk_at(const FkStance *s, int i) { return (FkP){ s->v[2 * i], s->v[2 * i + 1] }; }
/* points on straight ways would make arms and legs shrink between two poses. So the spine turns, what hangs goes with it, and elbows and knees are worked out from the lengths */
static void fk_bones(const FkFigure *f, const FkStance *a, const FkStance *b, float t, FkStance *o) {
    FkP by[FK_LIVE_VALUES / 2]; static FkSpot sa[16], sb[16], so[16]; float turn = 0; int with = 0; if (!f->tie || t <= 0 || t >= 1) return;
    for (int i = 0; i < f->npoint; i++) { const int k = f->tie[i] & 127; by[i] = (FkP){ 0, 0 }; if (!k) continue;      /* a point is always tied to an earlier one */
        const FkP d = by[k - 1], p = fk_at(o, i); FkP n = { p.x + d.x, p.y + d.y };
        if (f->tie[i] & 128) { const FkP u = fk_at(a, k - 1), v = fk_at(a, i), w = fk_at(b, k - 1), x = fk_at(b, i), c = fk_at(o, k - 1); const float g = atan2f(v.y - u.y, v.x - u.x); float e = atan2f(x.y - w.y, x.x - w.x) - g; if (e > 3.1416f) e -= 6.2832f; if (e < -3.1416f) e += 6.2832f; if (with == f->tie[i]) { while (e - turn > 3.1416f) e -= 6.2832f; while (e - turn < -3.1416f) e += 6.2832f; } turn = e; with = f->tie[i]; /* feathers of one hand all go the same way round */ const float l = fk_far_apart(u, v) * (1 - t) + fk_far_apart(w, x) * t, h = g + e * t; n = (FkP){ c.x + cosf(h) * l, c.y + sinf(h) * l }; }
        by[i] = (FkP){ n.x - p.x, n.y - p.y }; o->v[2 * i] = n.x; o->v[2 * i + 1] = n.y; }
    fk_spots(f, a->v, 1, sa); fk_spots(f, b->v, 1, sb); fk_spots(f, o->v, 1, so);
    for (int i = 0; i < f->npart; i++) { const FkDot *d = f->dot + f->part[i].at; if (f->part[i].kind != 2 || !d[0].place || d[1].place || d[2].place) continue;
        const int k = d[0].place - 1; const float x = d[0].x * .25f, y = d[0].y * .25f; const FkP S = fk_in(&so[k], x, y), Sa = fk_in(&sa[k], x, y), Sb = fk_in(&sb[k], x, y), Eb = fk_at(b, d[1].x), Hb = fk_at(b, d[2].x), Ea = fk_at(a, d[1].x); FkP H = fk_at(o, d[2].x);
        const float l1 = fk_far_apart(Sa, Ea) * (1 - t) + fk_far_apart(Sb, Eb) * t, l2 = fk_far_apart(Ea, fk_at(a, d[2].x)) * (1 - t) + fk_far_apart(Eb, Hb) * t, all = l1 + l2; float ux = H.x - S.x, uy = H.y - S.y, D = fk_root(ux * ux + uy * uy); if (D < .01f || all < .01f) continue;
        ux /= D; uy /= D; if (D > all) { D = all; H = (FkP){ S.x + ux * D, S.y + uy * D }; o->v[2 * d[2].x] = H.x; o->v[2 * d[2].x + 1] = H.y; }
        const float side = (Hb.x - Sb.x) * (Eb.y - Sb.y) - (Hb.y - Sb.y) * (Eb.x - Sb.x) < 0 ? -1 : 1; float m = (l1 * l1 - l2 * l2 + D * D) / (2 * D); m = fk_max(-l1, fk_min(l1, m)); const float h = fk_root(fk_max(l1 * l1 - m * m, 0)) * side;
        o->v[2 * d[1].x] = S.x + ux * m - uy * h; o->v[2 * d[1].x + 1] = S.y + uy * m + ux * h; }
}
static void fk_blend(const FkFigure *f, const FkStance *a, const FkStance *b, float t, FkStance *out) {
    FkStance r; FkStance *o = &r;
    const int np = 2 * f->npoint, n = np + f->nnumber; for (int i = 0; i < n; i++) { float d = b->v[i] - a->v[i]; if (i >= np && f->angles >> (i - np) & 1) { while (d > 180) d -= 360; while (d < -180) d += 360; } o->v[i] = a->v[i] + d * t; }
    o->face = t < .5f ? a->face : b->face; o->flags = t < .5f ? a->flags : b->flags;
    fk_bones(f, a, b, t, o); *out = r;
}
/* once for each step of the fight. c, n, loop, t: the row of cels and the step in it (fk_row gives them) */
static void fk_live_step(FkLive *v, const FkFigure *f, const FkCel *c, int n, bool loop, int t) {
    int i = 0, all = 0; for (int k = 0; k < n; k++) all += c[k].time;
    if (all && loop) t %= all;
    if (t < 0) t = 0;
    while (i < n - 1 && t >= c[i].time) t -= c[i++].time;
    FkStance to; fk_stance(f, c[i].pic, &to); if (loop && n > 1) { FkStance a = to, nx; fk_stance(f, c[(i + 1) % n].pic, &nx); fk_blend(f, &a, &nx, (float)t / c[i].time, &to); }
    const FkCel *key = loop ? c : c + i; if (v->fig != f || !v->begun) { v->fig = f; v->begun = 1; v->now = v->from = to; v->key = key; v->age = 99; v->fresh = 1; return; }
    if (key != v->key) { v->key = key; v->from = v->now; v->age = 0; }
    if (v->age < 99) v->age++;
    const int k = loop ? 6 : c[i].time <= 5 ? 2 : c[i].time < 8 ? c[i].time : 8;      /* a blow is there in two steps, the rest swings in */
    if (v->age > k && !loop) return;      /* it stands still and costs nothing */
    const float u = v->age < k ? 1 - (float)v->age / k : 0; fk_blend(f, &v->from, &to, 1 - u * u, &v->now); v->fresh = 1;
}
/* ---- the large picture: a figure twice as large, for the moment of a super, a title, the winner ----
 * v shows only the rows lo to hi - 1; ox, oy move the feet away from FK_LX, FK_LY. Two of them, one the upper and one the lower half, share the work between the cores.
 * Call fk_large_begin, let it be drawn once (that measures the round parts at the usual size; do not show it), then fk_large_step once a picture. */
static void fk_large_begin(FkLive *v, const FkChar *c, int anim) { const FkAnim *a = &c->anim[anim]; memset(v, 0, sizeof *v); v->fig = c->figure; v->key = a->cel; fk_stance(v->fig, a->cel[a->n - 1].pic, &v->now); v->fresh = 1; }
static float fk_spring(float t, float slow) { return t <= 0 ? 0 : 1 - expf(-t / (5 * slow)) * cosf(t * .36f / slow); }      /* past the goal, back, and still */
/* t: steps since the figure came; it goes from the first pose of the row into the last one. Hair and cloth come after */
static void fk_large_step(FkLive *v, const FkChar *c, int anim, int t, float zoom, float ox, float oy, int lo, int hi) {
    if (v->large && t > 60) return;
    const FkAnim *a = &c->anim[anim]; const FkFigure *f = v->fig; FkStance p, q, s; fk_stance(f, a->cel[0].pic, &p); fk_stance(f, a->cel[a->n - 1].pic, &q); fk_blend(f, &p, &q, fk_spring((float)t, 1), &v->now); fk_blend(f, &p, &q, fk_spring((float)t - 2, 2), &s);
    const int np = 2 * f->npoint; for (int i = 0; i < f->nplace; i++) for (int k = 0; k < 2; k++) { const int n = k ? f->place[i].sy : f->place[i].sx; if (n < f->nnumber) v->now.v[np + n] = s.v[np + n]; }
    v->now.face = q.face; v->now.flags = q.flags; v->large = 1; v->lo = (uint8_t)lo; v->hi = (uint8_t)hi; v->ox = ox; v->oy = oy; v->zoom = zoom; v->fresh = 1;
}
