/* The pictures of Sky Islands and of the Crystal Lagoon, unpacked while a hole is made into the end of the room where its trees are grown; they are good for as long as those are (WOODOK) */
#include "landart.h"
typedef struct { Leafpic pic[6]; int8_t lo[8][64], hi[8][64]; uint8_t px[23296]; } Skyart;      /* lo, hi: the near and the far edge of eight small islands, in 1/50 of their half width; 127: nothing there */
typedef struct { int16_t x, y; uint8_t R, few, kind; } Colony; typedef struct { int16_t i, j; uint8_t n; Colony c[9]; } Patch; enum { NP0 = 14, NP1 = 22, REEFART = 12096 + 2 * (NP0 + NP1) * (int)sizeof(Patch) };
#define REEFBED ((Patch *)(void *)(LANDART + 12096))
#define LANDROOM (s_style == SKYS ? (int)sizeof(Skyart) : s_style == REEF ? REEFART : 0)
#define LANDART (s_work + SROWS * 768 - LANDROOM)
static SMALL void art_load(void) {
    if (s_style == REEF) {      /* coral: 48 dots, 24 and 12, two to a byte */
        uint8_t *const a = s_work, *o = LANDART; unpack_tight(LANDPIC + LANDAT[6], a, 48, 384, 4);
        for (int n = 48; ; n /= 2) { for (int i = 0; i < n * n * 8; i += 2) *o++ = (uint8_t)(a[i] | a[i + 1] << 4); if (n == 12) { memset(REEFBED, 0, REEFART - 12096); return; }
            for (int k = 0, t = 0; k < 8; k++) for (int y = 0; y < n; y += 2) for (int x = 0; x < n; x += 2) { const uint8_t *q = a + (k * n + y) * n + x; const int z = q[0] + q[1] + q[n] + q[n + 1], c = (q[0] > 0) + (q[1] > 0) + (q[n] > 0) + (q[n + 1] > 0), v = c < 2 ? 0 : (400 * c + (z - 4 * c) * 135 + 50 * c) / (100 * c); a[t++] = (uint8_t)(c < 2 ? 0 : v < 1 ? 1 : v > 7 ? 7 : v); } } }
    if (s_style != SKYS) return; Skyart *const A = (Skyart *)(void *)LANDART; uint8_t *o = A->px;
    for (int k = 0; k < 6; k++) { const int w = k < 3 ? 128 : 112, h = k < 3 ? 160 : 64; unpack_tight(LANDPIC + LANDAT[k], s_work, w, h, 4); A->pic[k] = (Leafpic){ (uint8_t)w, (uint8_t)h, o }; o += gw_pack(s_work, w, h, o, (int)(A->px + sizeof A->px - o)); }
    memset(A->lo, 127, sizeof A->lo * 2); for (int k = 0; k < 8; k++) for (int i = 0; i < 400; i++) { const uint32_t h = hash2(k, 55); const float an = i * .015708f, m = .88f + .13f * cosf(2 * an + (h & 63) * .1f) + .08f * cosf(3 * an + (h >> 6 & 63) * .1f) + .05f * cosf(5 * an + (h >> 12 & 63) * .1f) + .025f * cosf(11 * an + (h & 63) * .1f); const int c = (int)((m * cosf(an) + 1.2f) * 26.6f), v = (int)roundf(m * sinf(an) * 50); int8_t *l = &A->lo[k][c], *t = &A->hi[k][c]; if (*l == 127 || v > *l) *l = (int8_t)v; if (*t == 127 || v < *t) *t = (int8_t)v; }
}
