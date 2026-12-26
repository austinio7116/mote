/* Real holes are kept packed: outlines, heights and trees, all through one arithmetic coder whose chances learn as they go (design/pack.c is the other half, and checks that everything comes back exactly). */
typedef struct { uint16_t p; } Chance;      /* top 12 bits: the chance of a 0; bottom 4: how often it has been used, so it learns fast at first */
#define NMAPCTX 2048
static struct { const uint8_t *p; uint32_t range, code; Chance map[NMAPCTX], run[2][9], half[4], kind[13][16], num[24][40]; uint8_t a[260], b[260]; } U;
static const uint16_t RATE[16] = { 32768, 21845, 16384, 13107, 10923, 9362, 8192, 7282, 6554, 5958, 5461, 5041, 4096, 3277, 2731, 2048 };
static inline int learn(Chance *c, int bit) { const int n = c->p & 15; int p = c->p >> 4; p += bit ? -((p * RATE[n]) >> 16) : ((4096 - p) * RATE[n]) >> 16; if (p < 24) p = 24; if (p > 4072) p = 4072; c->p = (uint16_t)(p << 4 | (n < 15 ? n + 1 : 15)); return bit; }
#ifndef PACKING
static inline int u_bit(Chance *c) { const uint32_t m = (U.range >> 12) * (c->p >> 4); int b; if (U.code < m) { U.range = m; b = 0; } else { U.code -= m; U.range -= m; b = 1; } while (U.range < 1u << 24) { U.range <<= 8; U.code = U.code << 8 | *U.p++; } return learn(c, b); }
#define BIT(c, v) u_bit(c)
#else
static int u_bit(Chance *c, int v);
#define BIT(c, v) u_bit(c, v)
#endif
static void u_start(const uint8_t *p) { memset(&U, 0, sizeof U); Chance *c = U.map; for (; (uint8_t *)c < U.a; c++) c->p = 2048 << 4; U.range = 0xFFFFFFFFu; U.p = p; for (int i = 0; p && i < 4; i++) U.code = U.code << 8 | *U.p++; }
/* a whole number, small ones cheap; k: which set of chances */
static int u_num(int k, int v) { Chance *c = U.num[k]; const int s = v < 0, a = v < 0 ? -v : v; if (!BIT(c, a != 0)) return 0; int n = 0, top = 31 - __builtin_clz((unsigned)a | 1); while (n < 14 && BIT(c + 1 + n, n < top)) n++; int m = 1; for (int i = n - 1; i >= 0; i--) { const int b = i >= n - 2 ? BIT(c + 16 + (n - 1) + (i == n - 1 ? 0 : 9), a >> i & 1) : BIT(U.half, a >> i & 1); if (i < n - 2) U.half[0].p = 2048 << 4; m = m << 1 | b; } if (k >= 12) return m; const int g = BIT(U.half + 1, s); U.half[1].p = 2048 << 4; return g ? -m : m; }
/* one row of ground. Most of a row is like the dot before it; the rows above say where an edge is likely */
static void u_row(uint8_t *o, int w) {
    uint8_t *const a = U.a + 1, *const b = U.b + 1; int l = a[0], ll = l;
    #define CX(v) ((a[x] != v) | (a[x - 1] != v) << 1 | (a[x + 1] != v) << 2 | (a[x + 2] != v) << 3 | (b[x] != v) << 4 | (b[x + 1] != v) << 5 | (b[x - 1] != v) << 6 | (ll != v) << 7 | (a[x + 3] != v) << 8 | (b[x + 2] != v) << 9)
    for (int x = 0; x < w;) {
        int c = CX(l), q;
        if (!c) { int n = 1; while (x + n < w && a[x + n + 3] == l && b[x + n + 2] == l) n++; int same = 0; 
#ifdef PACKING
            while (same < n && o[x + same] == l) same++;
#endif
            const int g = 31 - __builtin_clz(n); if (!BIT(&U.run[0][g], same < n)) { memset(o + x, l, n); x += n; ll = l; continue; }
            /* something begins here, out of nothing: where */
            int at = 0; for (int i = g; i >= 0; i--) { Chance *h = U.half + 2; at = at << 1 | BIT(h, same >> i & 1); h->p = 2048 << 4; } memset(o + x, l, at); x += at; if (at) ll = l; goto fresh; }
        if (!BIT(&U.map[c], o[x] != l)) q = l;
        else { int cand[3], n = 0; if (a[x] != l) cand[n++] = a[x]; if (a[x + 1] != l && (!n || a[x + 1] != cand[0])) cand[n++] = a[x + 1]; q = -1; for (int i = 0; i < n && q < 0; i++) if (!BIT(&U.map[1024 + (i << 9) + (c >> 1 & 255) + ((n > 1) << 8)], o[x] != cand[i])) q = cand[i]; if (q < 0) { fresh: { int t = 1; for (int i = 3; i >= 0; i--) t = t << 1 | BIT(&U.kind[l][t], o[x] >> i & 1); q = t & 15; } } }
        o[x++] = (uint8_t)q; ll = l; l = q; }
    memcpy(b, a, 257); b[-1] = b[0]; memcpy(a, o, w); a[-1] = o[0]; for (int i = w; i < w + 3 && i < 259; i++) a[i] = o[w - 1];
}
/* a grid of heights: each guessed from its neighbours */
static void u_grid(int16_t *h, int w, int n, int step, int set) {
    for (int j = 0; j < n; j++) { int e = 0; for (int i = 0; i < w; i++) { int16_t *q = h + j * w + i; int g = 0, k = e;
        if (i && j) { const int W = q[-1], N = q[-w], M = q[-w - 1], E = i < w - 1 ? q[1 - w] : N; g = (3 * W + 3 * N - 3 * M + (W + E) / 2 + (N + W - M)) ; g = (g + (g < 0 ? -2 : 2)) / 5; const int r = abs(W - M) + abs(N - M) + abs(E - N); (void)r; } else if (i) g = q[-1]; else if (j) g = q[-w];
        g = (g + (g < 0 ? -(step / 2) : step / 2)) / step; const int d = u_num(set + (k > 5 ? 5 : k), q[0] / step - g); q[0] = (int16_t)((g + d) * step); const int m = abs(d); e = (e + (m ? 32 - __builtin_clz(m) : 0) + 1) / 2; } }
}
static int u_trees(Real *t, int n) { int y = 0, kd = 0; for (int i = 0; i < n; i++) { Real *q = t + i; y += u_num(12, q->y - y); int v = 1; for (int b = 7; b >= 0; b--) { v = v << 1 | BIT(U.half, q->x >> b & 1); U.half[0].p = 2048 << 4; } q->x = (uint8_t)v; q->y = (int16_t)y; int s = u_num(13, q->kind != kd); if (s) { v = 1; for (int b = 6; b >= 0; b--) v = v << 1 | BIT(&U.map[v], q->kind >> b & 1); kd = v & 127; } q->kind = (uint8_t)kd; q->h = (uint8_t)u_num(14 + (kd * 7 & 3), q->h); q->r = (uint8_t)u_num(18 + (q->h > 24) + (q->h > 14) + (q->h > 34), q->r); } return n; }
#ifndef PACKING
/* pictures of a few colours, packed by design/coder.py (tight). A hole may be in the middle of being unpacked, so what the unpacker knows is put back afterwards */
static uint8_t s_tmp[34 * 32];
static NOINL void unpack_tight(const uint8_t *p, uint8_t *o, int w, int h, int bits) {
    struct { const uint8_t *p; uint32_t range, code; Chance map[320]; } keep; memcpy(&keep, &U, sizeof keep); for (int i = 0; i < 320; i++) U.map[i].p = 2048 << 4; U.range = 0xFFFFFFFFu; U.p = p; for (int i = 0; i < 4; i++) U.code = U.code << 8 | *U.p++;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++, o++) { const int l = x ? o[-1] : 0, u = y ? o[-w] : 0, q = x && y ? o[-w - 1] : 0, k = (l == u) | (l == q) << 1 | (u == q) << 2 | (u == (y && x < w - 1 ? o[1 - w] : 0)) << 3 | (l == (x > 1 ? o[-2] : 0)) << 4;
        if (!u_bit(U.map + k)) { *o = (uint8_t)l; continue; } if (u != l && !u_bit(U.map + 32 + k)) { *o = (uint8_t)u; continue; } Chance *t = U.map + 64 + (bits == 4 ? l * 16 : 0); int n = 1; while (n < 1 << bits) n = n * 2 + u_bit(t + n); *o = (uint8_t)(n - (1 << bits)); }
    memcpy(&U, &keep, sizeof keep); }
#endif
