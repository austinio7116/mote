/* Trees grown by the game. plants.h has one picture of each tree; here more of the same kind are drawn, leaf by leaf, by the recipes in growth.h (the same as in design/plants.py), each with a shape of its own.
 * Which ones a hole gets, and which of them stands where, follows from the course and the spot alone: a tree looks the same from near and far and every time the hole is opened.
 * They lie where nothing else is while a hole is played: behind the look's picture in the work room, and in the rows of the map that a short hole leaves over. */
#define SROWS 96
#define LKEND (16384 + 162 * 162 + 124)
#define MOSTGROWN 31
typedef struct { Leafpic far, near; uint8_t wide, tall; } Grown;      /* its size beside that of the picture, 64 = the same */
typedef struct { uint32_t ok; int used[2]; uint8_t n, over, first[NPLANT], num[NPLANT]; uint16_t count[NPLANT]; Grown g[MOSTGROWN]; } Wood;
#define WOODS ((Wood *)(void *)(s_work + LKEND))
#define WOODOK 0x57A1D0C5u
static inline const Leafpic *leaves(const Tree *t, int near) { const int v = t->flip >> 3; if (v && WOODS->ok == WOODOK) { const Grown *g = &WOODS->g[v - 1]; return near ? &g->near : &g->far; } return near ? &PLANT[t->kind].near : &PLANT[t->kind].far; }
typedef struct { uint8_t *a; int w, h; float S; uint32_t r, q; const Sprout *k; float sx, sy, big, thin, lift, px, py, W, H; } Gw;      /* r: the numbers that shape it; q: those that lay the leaves */
static SMALL float gw_u(uint32_t *r) { *r = *r * 1664525u + 1013904223u; return (*r >> 8) * (1 / 16777216.0f); }
static SMALL float gw_n(uint32_t *r) { float a = -1.5f; for (int i = 0; i < 3; i++) a += gw_u(r); return a * 2; }
static SMALL void gw_dot(Gw *g, float x, float y, int c) { const int i = (int)floorf(x + g->px), j = (int)floorf(y + g->py); if ((unsigned)i < (unsigned)g->w && (unsigned)j < (unsigned)g->h) g->a[j * g->w + i] = g->k->map[c]; }
static SMALL int gw_near(float t, int n) { const int i = (int)floorf(t + .5f); return i < 0 ? 0 : i >= n ? n - 1 : i; }
static SMALL void gw_at(const Gw *g, float *x, float *y) { *x = g->W * .5f + (*x - g->W * .5f) * g->sx; *y = g->H - (g->H - *y) * g->sy; }
static SMALL void gw_limb(Gw *g, float x0, float y0, float x1, float y1, float w0, float w1) {
    if (g->k->type != BOUGHS) { gw_at(g, &x0, &y0); gw_at(g, &x1, &y1); } const float S = g->S; const int n = (int)(fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)) * S * 2) + 2; for (int i = 0; i < n; i++) { const float t = i / (n - 1.0f), w = (w0 + (w1 - w0) * t) * S, cx = (x0 + (x1 - x0) * t) * S, cy = (y0 + (y1 - y0) * t) * S; int m = gw_near(w, 99); if (!m) m = 1;
        for (int k = 0; k < m; k++) { const float u = m > 1 ? k / (m - 1.0f) : .5f; gw_dot(g, cx - w / 2 + k, cy, BARK0 + (u < .3f ? 2 : u < .65f ? 1 : 0)); } }
}
/* a round mass of leaves: a dark underside, then leaves laid from the shaded side to the lit one */
static SMALL void gw_clump(Gw *g, float cx, float cy, float rx, float ry) {
    const Sprout *k = g->k; const float S = g->S; const int N = k->nleaf; 
    { float lump[33]; for (int i = 0; i < 33; i++) { const float an = i * .19635f; const float q_ = 1 + .09f * sinf(an * 5 + cx * 3) + .07f * sinf(an * 9 + cy); lump[i] = q_ * q_; }
      const float du = 1 / (rx * S); for (int y = (int)((cy - ry) * S); y <= (cy + ry) * S; y++) { const float v = ((y + .5f) / S - cy) / ry, vv = v * v, av = fabsf(v) + .001f; const int J = y + (int)g->py; if ((unsigned)J >= (unsigned)g->h) continue; uint8_t *const o = g->a + J * g->w; int x = (int)((cx - rx) * S); float u = ((x + .5f) / S - cx) / rx; for (; u <= 1; x++, u += du) { const float d = u * u + vv; if (d > 1.15f) continue; float an = v / (fabsf(u) + av); an = u < 0 ? 2 - an : v < 0 ? 4 + an : an; const float l = lump[(int)(an * 8)]; const int I = x + (int)g->px; if (d < .74f * l && (unsigned)I < (unsigned)g->w) o[I] = k->map[d < .49f * l]; } } }
    struct Leaf { int8_t u, v; int16_t next; } *q = (struct Leaf *)(void *)(g->a + g->w * g->h); int n = (int)(rx * ry * S * S * 1.083f * k->dens * .01f); if (n > 1500) n = 1500; int16_t from[85]; memset(from, -1, sizeof from);
    for (int i = 0; i < n; i++) { uint32_t x; float u, v, d; do { x = g->q = g->q * 1664525u + 1013904223u; u = (int)(x >> 24) * (1 / 127.5f) - 1; v = (int)(x >> 16 & 255) * (1 / 127.5f) - 1; d = u * u + v * v; } while (d > 1); q[i].u = (int8_t)(u * 127); q[i].v = (int8_t)(v * 127); const int l = (int)((u * -.5f - v * .66f + sqrtf(1 - d) * .56f + 1) * 40); q[i].next = from[l]; from[l] = (int16_t)i; }      /* the leaves of one brightness hang on one string */
    for (int z = 0; z < 85; z++) for (int i = from[z]; i >= 0; i = q[i].next) { const float u = q[i].u / 127.0f, v = q[i].v / 127.0f, l = z / 40.0f - 1, x = (cx + u * rx) * S, y = (cy + v * ry) * S; const int t = gw_near((l + .35f) / 1.25f * (N - 1) + gw_n(&g->q) * .42f + g->lift, N); int c = t;
        if (k->odds && gw_u(&g->q) < k->odds * .01f * (.35f + fmaxf(0, l))) c = BLOOM0 + gw_near((l + .3f) * k->nbloom - .5f, k->nbloom);
        if (k->leaf == NEEDLE) for (int j = 0; j < 3; j++) gw_dot(g, x + (u > 0 ? j : -j), y + j * .6f, c);
        else if (k->leaf == FLAT) for (int j = -2; j < 3; j++) gw_dot(g, x + j, y + (j == 2 || j == -2), c);
        else { static const int8_t A[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 }, { -1, 0 }, { 0, -1 } }; for (int j = 0; j < (t < N - 1 ? 6 : 4); j++) gw_dot(g, x + A[j][0], y + A[j][1], c); if (t > 1 && gw_u(&g->q) < .5f) gw_dot(g, x + 1, y + 2, t - 2); } }
}
/* leaves that stand out from one point, as on a fan palm or a joshua tree */
static SMALL void gw_star(Gw *g, float cx, float cy, int n, float L, float more, float low) { gw_at(g, &cx, &cy); for (; n > 0; n--) { const float a = gw_u(&g->q) * 6.283f, l = L + gw_u(&g->q) * more, S = g->S; const int k = gw_near(2.1f - cosf(a) + sinf(a) * 1.25f + gw_n(&g->q) * .3f + g->lift, 5), m = (int)(l * S * 2); for (int i = 0; i < m; i++) { const float u = i / (m - 1.0f); gw_dot(g, (cx + cosf(a) * l * u) * S, (cy - sinf(a) * l * u * .93f + u * u * low) * S, k); } } }
static SMALL void gw_frond(Gw *g, float cx, float cy, float a, float L) {
    const float S = g->S, l = L * (.85f + .25f * gw_u(&g->r)), vx = cosf(a), vy = -sinf(a), lit = .5f - .35f * vx + .3f * sinf(a); const int m = (int)(l * S * 2); for (int i = 0; i < m; i++) { const float u = i / (m - 1.0f), x = cx + vx * l * u, y = cy + vy * l * u * .8f + l * .75f * u * u, w = 1.8f * powf(sinf(3.1416f * fminf(1, .12f + u * .9f)), .6f); const int n = (int)(w * S * 1.5f) + 1;
        for (int j = 0; j < n; j++) { const float v = n > 1 ? w * j / (n - 1) : 0; if (v > .4f && (int)(u * l * 3) % 3 == 2) continue; const int k = gw_near((lit - v / (w + .01f) * .35f) * 4 + .4f, 5); gw_dot(g, (x + vx * v * .4f) * S, (y + v) * S, k); if (v < w * .4f) gw_dot(g, x * S, (y - v) * S, k < 4 ? k + 1 : 4); } }
}
static SMALL void gw_branch(Gw *g, float x, float y, float a, float l, float w, int d) { const float X = x + cosf(a) * l, Y = y - sinf(a) * l; gw_limb(g, x, y, X, Y, w, w * .7f); if (!d) { if (g->k->leaf == SPIKY) gw_star(g, X, Y, 60, 2.6f, 1.2f, 0); return; } const int three = gw_u(&g->r) < .2f; for (int i = 0; i < 2 + three; i++) if (i || d < 2 || gw_u(&g->r) > .12f) gw_branch(g, X, Y, a + (i == 2 ? 0 : i ? .46f : -.5f) + (gw_u(&g->r) - .5f) * .75f, l * (.52f + .36f * gw_u(&g->r)), w * .66f, d - 1); }
static SMALL void gw_ribbed(Gw *g, float x0, float y0, float x1, float y1, float w) { gw_at(g, &x0, &y0); gw_at(g, &x1, &y1); const float S = g->S; const int n = (int)(hypotf(x1 - x0, y1 - y0) * S * 2) + 1, W = gw_near(w * S, 99); for (int i = 0; i < n; i++) { const float t = (float)i / n; for (int k = 0; k < W; k++) gw_dot(g, (x0 + (x1 - x0) * t) * S - w * S / 2 + k, (y0 + (y1 - y0) * t) * S, gw_near(3.4f - 3.2f * k / fmaxf(1, w * S - 1) - (k % 3 == 2) * 1.2f, 5)); } }
#define U(a, b) ((a) + ((b) - (a)) * gw_u(&g->r))
static SMALL void gw_shape(Gw *g) {
    const Sprout *k = g->k; const float w = k->w, h = k->h, S = g->S; g->W = w; g->H = h; const float cx = w / 2;
    if (k->type == BOUGHS) {      /* it grows: a trunk, straight or bent, alone or forked; boughs from it to all sides; and at the end of each bough a mass of leaves of its own size, laid from the lowest to the highest */
        struct { float x, y, a, b; } L[14]; struct { float x, y, a, b; } M[64]; int nl = 0, nm = 0;
        const float mid = g->W * .5f, Hh = h * g->sy, full = w * .5f * g->sx, bare = U(k->bare0, k->bare1) * .01f, base = h - Hh * bare, crown = Hh * (1 - bare), lean = U(-1, 1) * k->lean * .013f * w + k->tilt * .01f * w * U(.4f, 1.3f), bent = U(-1, 1) * w * .06f, flat = k->flat * .01f, shape = U(0, 1), side = U(-.35f, .35f);
        #define TX(y_) ({ const float u_ = (h - (y_)) / Hh; mid - lean * .5f + lean * u_ * u_ + bent * sinf(u_ * 5); })
        const int solid = k->solid && gw_u(&g->r) < k->solid * .01f; if (solid) { const float f = U(.5f, .74f); L[nl].x = TX(h - Hh * .6f); L[nl].y = base - crown * U(.42f, .54f); L[nl].a = full * f; L[nl++].b = crown * U(.36f, .47f); }
        const int n = k->lobe0 + (int)(gw_u(&g->r) * (k->lobe1 - k->lobe0 + .99f)); float s = gw_u(&g->r) < .5f ? -1 : 1; for (int i = 0; i < n; i++, s = gw_u(&g->r) < .8f ? -s : s) {
            const float v = CLAMP((i + U(.1f, .9f)) / n, 0, 1), wide = shape < .3f ? 1.12f - .75f * v : shape < .62f ? sinf(3.1416f * (.2f + .66f * v)) : .58f + .55f * v, top = i == n - 1; float a = full * U(.36f, .64f) * (.6f + .4f * wide), b = a * flat * U(.8f, 1.25f); if (a < 2.6f * k->rx * .05f) a = 2.6f * k->rx * .05f; if (b > crown * .4f) b = crown * .4f;
            const float y = base - b * .4f - (crown - b * 1.35f) * (top ? 1 : v), out = top ? U(-.25f, .25f) * full : s * (full * fminf(1, wide) * (1 + s * side) - a * .6f) * U(.45f, .95f); L[nl].x = TX(y) + out; L[nl].y = y; L[nl].a = a; L[nl++].b = b; }
        /* wood */
        const float tw = k->tw * .1f * (.55f + .5f * g->sy), up = base - crown * (solid ? .45f : .8f); for (int st = 0; st <= (k->stems && gw_u(&g->r) * 100 < k->stems); st++) for (int i = 0; i < 6 - st * 2; i++) { const float y0 = h - 1 - (h - 1 - up) * i / 6, y1 = h - 1 - (h - 1 - up) * (i + 1) / 6, d = st * (1 + i * .9f) * (lean > 0 ? -1 : 1); gw_limb(g, TX(y0) + d, y0, TX(y1) + d + (st ? .9f * (lean > 0 ? -1 : 1) : 0), y1, tw * (1 - i * .11f) * (st ? .7f : 1), tw * (1 - (i + 1) * .11f) * (st ? .7f : 1)); }
        if (k->specks) for (int i = 0; i < 50; i++) { const float y = h - 1 - gw_u(&g->q) * (h - 1 - up), x = TX(y) + (gw_u(&g->q) - .5f) * .7f; for (int j = 0; j < 3; j++) gw_dot(g, x * S + j, y * S, SPECK); }
        for (int i = solid; i < nl; i++) { const float y = fminf(h - Hh * bare * .7f, L[i].y + fabsf(L[i].x - TX(L[i].y)) * U(.45f, .9f) + 1); gw_limb(g, TX(y), y, L[i].x, L[i].y, tw * .55f, .9f); }
        /* leaves: every mass is filled with clumps so that nothing shows through it */
        const float rx = k->rx * .1f * g->big, ry = k->ry * .1f * g->big; for (int i = 0; i < nl; i++) { const float a = fmaxf(0, L[i].a - rx * .8f), b = fmaxf(0, L[i].b - ry * .8f); const int R = 1 + (int)(2 * b / (ry * 1.05f) + .5f); for (int r = 0; r < R; r++) { const float v = R > 1 ? 1 - 2.0f * r / (R - 1) : 0, hw = a * sqrtf(fmaxf(0, 1 - v * v * .8f)); const int C = 1 + (int)(2 * hw / (rx * 1.15f) + .5f); for (int c = 0; c < C && nm < 64; c++) { const float f = U(.86f, 1.18f); M[nm].x = L[i].x + (C > 1 ? hw * (2.0f * c / (C - 1) - 1) : 0) + U(-.5f, .5f); M[nm].y = L[i].y + b * v + U(-.5f, .5f); M[nm].a = rx * f; M[nm++].b = ry * f; } } }
        for (int i = 0; i < nm; i++) { int z = i; for (int j = i + 1; j < nm; j++) if (M[j].y > M[z].y) z = j; const __typeof__(M[0]) q = M[z]; M[z] = M[i]; M[i] = q; }
        for (int i = nm - 1; i >= 0; i--) for (int j = i + 1; j < nm; j++) if (M[j].a > 0) { const float u = (M[j].x - M[i].x) / M[i].a, v = (M[j].y - M[i].y) / M[i].b; if (u * u + v * v < .4f) { M[i].a = 0; break; } }      /* what another hides is not drawn */
        for (int i = 0; i < nm; i++) if (M[i].a > 0) gw_clump(g, M[i].x, M[i].y, M[i].a, M[i].b);
        for (int i = 0; i < k->stars; i++) { const int z = (int)(gw_u(&g->r) * nm); const int X = (int)((M[z].x + U(-2, 2)) * S), Y = (int)((M[z].y + U(-1.5f, 1)) * S); for (int v = -1; v < 2; v++) for (int u = -2; u < 3; u++) if (abs(u) + abs(v) < 3) gw_dot(g, X + u, Y + v, BLOOM0 + (v < 1 && abs(u) < 2)); gw_dot(g, X, Y, SPECK); }
        if (k->strands) for (int i = 0; i < 24 * nl; i++) { const int z = i % nl; const float u = gw_u(&g->q) * 2 - 1, x = L[z].x + u * L[z].a, y = L[z].y + L[z].b * .2f * (1 - fabsf(u)), len = fminf(h - 3 - y, U(.35f, .75f) * Hh * (1 - .3f * (1 - fabsf(u)))); const int c = gw_near(2.4f - u * 1.2f + gw_n(&g->q) * .8f + g->lift, 5), n = (int)(len * S); for (int q = 0; q < n; q++) if (q % 5 != 4) gw_dot(g, (x + sinf(q / S * .3f + i) * .5f) * S, y * S + q, q > n * 3 / 4 && c ? c - 1 : c); }
        #undef TX
    } else if (k->type == CONIFER) {
        gw_limb(g, cx, h - 1, cx, 4, 2, 1); const float base = h * (1 - k->trunk * .01f); const int T = k->rows + (int)U(-2.5f, 2.9f); const float full = U(.3f, 1.25f), hang = U(-.6f, 5.4f);
        for (int j = 0; j < T; j++) { const float t = j / (T - 1.0f), y = base - 1.5f - (base - 5) * t, hw = (cx - .8f) * powf(1 - t, .85f * full + .15f) * U(.8f, 1.1f) + 1.2f, dy = U(-.9f, .9f), left = gw_u(&g->r) < g->thin * .4f ? .3f : U(.75f, 1), right = gw_u(&g->r) < g->thin * .4f ? .3f : U(.75f, 1); const int n = (int)(hw * S * 15);
            for (int q = 0; q < n; q++) { float u = gw_u(&g->q) * 2 - 1; const float z = gw_u(&g->q); float x = cx + u * hw * (u < 0 ? left : right), yy = y + dy + powf(fabsf(u), 1.3f) * hang - z * (base / T) * 1.05f * (1 - fabsf(u) * .7f); const float l = .62f + g->lift * .2f - u * .34f - (1 - z) * .55f + gw_n(&g->q) * .13f; int c = gw_near(l * 4, 5); if (k->nbloom && z > .62f && u < .55f) c = BLOOM0 + (l > .55f); gw_at(g, &x, &yy); for (int d = 0; d < 3; d++) gw_dot(g, x * S + (u > 0 ? d : -d), yy * S + d * .7f, c); } }
    } else if (k->type == PALM) {
        const float lean = k->lean * U(-.2f, 1.5f), X0 = cx - lean * .7f, X1 = cx + lean * .3f, L = 11 * U(.72f, 1.04f), Y1 = L * .72f; const int m = (int)((h - Y1) * S * 1.2f), n = 7 + (int)U(0, 7); for (int q = 0; q < m; q++) { const float t = (float)q / m, W = (1.9f - .7f * t) * S; float x = X0 + (X1 - X0) * powf(t, .6f), y = h - 1 - (h - 1 - Y1) * t; const int ring = (int)y % 2; gw_at(g, &x, &y); for (int i = 0; i < gw_near(W, 9); i++) { const float u = i / fmaxf(1, W - 1); gw_dot(g, x * S - W / 2 + i, y * S, BARK0 + (ring ? u < .35f ? 2 : u < .7f ? 1 : 0 : u < .6f)); } }
        float x = X1, y = Y1; gw_at(g, &x, &y); for (int i = 0; i < 40; i++) gw_dot(g, (x + gw_n(&g->q) * .9f) * S, (y + 1.6f + gw_n(&g->q) * .5f) * S, BARK0 + (i & 1)); for (int e = 0; e < n; e++) { const int i = e & 1 ? n - 1 - e / 2 : e / 2; gw_frond(g, x, y, (i + .5f) / n * 4.273f - .5655f + U(-.12f, .12f), L); }
    } else if (k->type == FANPALM) { const float d = U(-2, 2); gw_limb(g, cx, h - 1, cx + d, 13, 2.4f, 1.7f); const float len = U(2, 6); for (int i = 0; i < 90; i++) { float x = cx + d + gw_n(&g->q) * 1.3f, y = 12 + gw_u(&g->q) * len; gw_at(g, &x, &y); for (int j = 0; j < 4; j++) gw_dot(g, x * S, y * S + j, BARK0 + (i & 1) + (x < cx + d)); } gw_star(g, cx + d, 10.4f, 62 + (int)U(0, 16), 6, 4.4f, 1.6f);
    } else if (k->type == BARE) { const int joshua = k->leaf == SPIKY; gw_branch(g, cx, h - 1, U(1.4f, 1.8f), (joshua ? 12 : 11) * U(.75f, 1.05f), 2.6f, joshua ? 2 + (gw_u(&g->r) < .4f) : 4); }
    else if (k->type == SAGUARO) { const float top = U(3, 6); gw_ribbed(g, cx, h - 1, cx, top, 3.6f); gw_ribbed(g, cx, top - .6f, cx, top, 2.4f); const int arms = (int)U(0, 4.99f); for (int i = 0; i < arms; i++) { const float e = i & 1 ? 1 : -1, out = i > 1 ? 7.6f : 5.6f, y = U(14, 23) - (i > 1) * 4, up = fmaxf(top + 1, y - U(5, 13)); for (float d = 1.2f; d < out; d += .3f) for (float v = 0; v < 2.5f; v += .3f) { float X = cx + e * d, Y = y - 1.4f + v; gw_at(g, &X, &Y); gw_dot(g, X * S, Y * S, gw_near(3.6f - 1.36f * v, 5)); } gw_ribbed(g, cx + e * out, y + .8f, cx + e * out, up, i > 1 ? 2.1f : 2.6f); } }
}
#undef U
/* from one colour a dot to rows with the empty space left out, two dots a byte. Returns what it took, 0 if there is no room */
static SMALL int gw_pack(const uint8_t *a, int w, int h, uint8_t *to, int room) {
    int n = h * 4, at = h * 2 + (h + 7) / 8 * 2; if (n > room) return 0;      /* the room is counted with four bytes a row, as it was when saved courses got their trees */
    for (int y = 0; y < h; y++, a += w) { int l = w, r = 0; for (int x = 0; x < w; x++) if (a[x]) { if (x < l) l = x; r = x + 1; } l >>= 1; r = (r + 1) >> 1; if (r < l) l = r = 0; if (n + r - l > room) return 0; n += r - l; to[y * 2] = (uint8_t)l; to[y * 2 + 1] = (uint8_t)r; if (!(y & 7)) { uint8_t *e = to + h * 2 + y / 4; e[0] = (uint8_t)at; e[1] = (uint8_t)(at >> 8); } for (int i = l; i < r; i++) to[at++] = (uint8_t)(a[i * 2] | a[i * 2 + 1] << 4); }
    return n;
}
#include "landart.inc"
/* one more tree of a kind, drawn in the free front part of the work room. 0: it did not fit */
static NOINL int grow_one(int kind, uint32_t seed, Grown *out, uint8_t *to, int room) {
    const Sprout *k = &SPROUT[SPROUTOF[kind] - 1]; Gw g_, *const g = &g_; memset(g, 0, sizeof g_); g->a = s_work; g->k = k; g->S = 3 * k->scale * .01f; g->r = mixup(seed); g->q = mixup(seed + 77);
    #define U(a, b) ((a) + ((b) - (a)) * gw_u(&g->r))
    const int fir = k->type == CONIFER, low = k->h * k->scale < 1300; const float age = gw_u(&g->r); g->sy = low ? U(.72f, 1.1f) : .58f + .54f * age; g->sx = low ? U(.8f, 1.2f) : (.62f + .34f * age) * U(.78f, 1.24f); if (fir) g->sx = (.5f + .5f * age) * U(.8f, 1.2f); g->big = U(.82f, 1.22f); g->thin = U(0, .34f); g->lift = U(-.36f, .5f);
    #undef U
    const int bw = ((int)ceilf((k->w * 1.2f + 8) * g->S) + 5) / 6 * 6, bh = ((int)ceilf(k->h * 1.13f * g->S) + 2) / 3 * 3; g->px = (bw - k->w * g->S) * .5f; g->py = bh - k->h * g->S; g->w = bw; g->h = bh; memset(s_work, 0, bw * bh); gw_shape(g); int top = 0; for (; top < bh - 3; top += 3) { int any = 0; for (int i = 0; i < bw * 3; i++) any |= s_work[top * bw + i]; if (any) break; } uint8_t *const a = s_work + top * bw; const int h = bh - top;
    const int n = gw_pack(a, bw, h, to, room); if (!n) return 0; out->near = (Leafpic){ (uint8_t)bw, (uint8_t)h, to }; to += n; room -= n;
    /* from afar it is the same tree: of every nine dots the colour that most of them have, and a trunk or branch keeps showing */
    uint8_t *const f = s_work + 36000; const int fw = bw / 3, fh = h / 3; int barks = 0; for (int i = BARK0; i < BARK0 + 3; i++) barks |= 1 << k->map[i];
    for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) { uint8_t c[16] = { 0 }; int all = 0, stem = 0; for (int i = 0; i < 9; i++) { const int v = a[(y * 3 + i / 3) * bw + x * 3 + i % 3]; if (!v) continue; c[v]++; all++; stem += barks >> v & 1; } int best = 0; if (all > 3 || (stem > 1 && y * 5 > fh * 2)) { const int want = stem * 2 >= all; for (int i = 1; i < 16; i++) if (c[i] && (int)(barks >> i & 1) == want) { const int v = c[i] * 4 + (hash2(x + i * 7, y) & 7); if (v > best >> 4) best = v << 4 | i; } } f[y * fw + x] = best & 15; }
    const int m = gw_pack(f, fw, fh, to, room); if (!m) return 0; out->far = (Leafpic){ (uint8_t)fw, (uint8_t)fh, to }; int l = 255, r = 0; for (int y = 0; y < h; y++) { const uint8_t *e = out->near.px + y * 2; if (e[0] < e[1]) { l = e[0] < l ? e[0] : l; r = e[1] > r ? e[1] : r; } } out->wide = (uint8_t)fminf(64, (r - l) * 128 / (k->w * g->S)); out->tall = (uint8_t)fminf(64, h * 64 / (k->h * g->S)); return n + m;
}
/* call it until it says 0: each call grows one tree. The kind of which most look alike gets the next one */
static NOINL int grow_step(int first) {
    Wood *const w = WOODS; if (first) { memset(w, 0, sizeof *w); art_load(); for (int i = 0; i < s_ntree; i++) { s_tree[i].flip &= 7; w->count[s_tree[i].kind]++; } }
    static const uint16_t need = 6; int best = -1, most = need; if (!w->over && w->n < MOSTGROWN) for (int k = 0; k < NPLANT; k++) if (SPROUTOF[k] && w->num[k] < (PLANT[k].far.h > 12 || !PLANT[k].near.px ? 6 : 2))      /* of a low bush three shapes will do */ { const int c = !w->num[k] && !PLANT[k].near.px && w->count[k] ? 9999 : w->count[k] / (w->num[k] + (PLANT[k].near.px != 0) + (w->count[k] == 0)); if (c >= most + (best >= 0)) { most = c; best = k; } }
    if (best >= 0) { const uint32_t seed = (H == &s_gh ? GC.seed : 5u) * 7919u + (uint32_t)s_real * (H != &s_gh) * 131u + best * 257u + w->num[best] * 65537u; const int head = (sizeof *w + 3) & ~3; Grown *const g = &w->g[w->n];
        for (int p = 0; p < 2; p++) { uint8_t *const at = p ? s_map + H->rows * 2048 : s_work + LKEND + head; const int room = (p ? (MAXROWS - H->rows) * 2048 : SROWS * 768 - LKEND - head - LANDROOM) - w->used[p], n = grow_one(best, seed, g, at + w->used[p], room); if (n) { w->used[p] += n; w->num[best]++; w->n++; w->first[w->n - 1] = (uint8_t)best; return 1; } }
        w->over = 1; }
    /* which of them stands where */
    for (int i = 0; i < s_ntree; i++) { Tree *const t = &s_tree[i]; const int n = w->num[t->kind]; if (!n) continue; const int own = PLANT[t->kind].near.px != 0; int v = (int)((hash2(t->x * 3 + 11, t->y * 5 + 7) >> 9) % (n + own)) + !own; if (v) for (int j = 0; j < w->n; j++) if (w->first[j] == t->kind && !--v) { t->flip |= (uint8_t)((j + 1) << 3); t->r = (uint8_t)((t->r * w->g[j].wide + 63) >> 6); t->top = (uint8_t)((t->top * w->g[j].tall + 32) >> 6); break; }      /* a ball flies over a small one */ } w->ok = WOODOK;
#ifdef MOTE_HOST
    if (getenv("FW_LOG")) { uint32_t z = 5381; for (int i = 0; i < s_ntree; i++) { const Tree *t = &s_tree[i]; const Leafpic *p = leaves(t, 1), *q = leaves(t, 0); z = z * 33 + t->x + t->y * 7 + t->kind + t->flip * 3; for (int y = 0; p->px && y < p->h * 2; y++) z = z * 33 + p->px[y]; for (int y = 0; q->px && y < q->h * 2; y++) z = z * 33 + q->px[y]; } fprintf(stderr, "WOOD %s %d trees %08x\n", H->name, s_ntree, (unsigned)z); }
#endif
    return 0;
}
static void grow_all(void) { for (int f = 1; grow_step(f); f = 0) { } }
