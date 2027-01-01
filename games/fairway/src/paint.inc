/* Paints a hole when it loads: its outlines (course.h) + a course style + a light -> one byte a yard, and the same three times finer round the green.
 * A byte is a colour of a ground: its number also says which ground it is, so the golf (kind_at) and the picture can never disagree. */
enum { SL_WATER = 80, SL_N = 80 + 11 * 16 };      /* 0..31 water by the distance to the shore, +32 in the shade of a bank, 64..79 the bank itself; then 16 for each ground:
    0 1 2 in the shade, 3..7 dark to bright, 8 9 blades of the taller grass beside it, 10 11 earth, 12..15 flowers and other touches */
#define SL_ROCK 234      /* rock has the six colours a path does not use */
static const uint8_t SLOT[13] = { [ROCK] = SL_ROCK - 3, [ROUGH] = 80, [FAIR] = 96, [GREEN] = 112, [SAND] = 128, [WATER] = 0, [DEEP] = 144, [TREE] = 160, [OUTB] = 176, [TEE] = 192, [APRON] = 208, [ROAD] = 224, [ROOF] = 240 };
static uint8_t *s_close, *s_work; static uint8_t s_lkok; static int s_lk, s_lkx, s_lky;
static uint8_t s_noise[64 * 64], s_ripple[64 * 64];      /* slow swellings; small ripples, twice as wide as high */
static void noise_make(void) { for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) { float v = 0; for (int o = 0; o < 2; o++) { int c = o ? 8 : 16, m = 64 / c - 1; int i = x / c, j = y / c; float u = (x % c) / (float)c, w = (y % c) / (float)c; u = u * u * (3 - 2 * u); w = w * w * (3 - 2 * w); float a = hash2((i & m) + o * 99, j & m) & 255, b = hash2((i + 1 & m) + o * 99, j & m) & 255, p = hash2((i & m) + o * 99, j + 1 & m) & 255, q = hash2((i + 1 & m) + o * 99, j + 1 & m) & 255; v += (o ? .42f : .58f) * ((a + (b - a) * u) * (1 - w) + (p + (q - p) * u) * w); } s_noise[y * 64 + x] = (uint8_t)v; v = 0; for (int o = 0; o < 2; o++) { int c = o ? 4 : 8, e = o ? 2 : 4, m = 64 / c - 1, m2 = 64 / e - 1, i = x / c, j = y / e; float u = (x % c) / (float)c, w = (y % e) / (float)e; float a = hash2((i & m) + 300 + o * 99, j & m2) & 255, b = hash2((i + 1 & m) + 300 + o * 99, j & m2) & 255, p = hash2((i & m) + 300 + o * 99, j + 1 & m2) & 255, q = hash2((i + 1 & m) + 300 + o * 99, j + 1 & m2) & 255; v += .5f * ((a + (b - a) * u) * (1 - w) + (p + (q - p) * u) * w); } s_ripple[y * 64 + x] = (uint8_t)v; } }
#define NZ(x, y) s_noise[((y) & 63) * 64 + ((x) & 63)]
#include "unpack.inc"
#include "plants.h"
#include "styles.inc"
static uint8_t s_style, s_light, s_cast;
#define CLAMP(v, a, b) ((v) < (a) ? (a) : (v) > (b) ? (b) : (v))
static const uint8_t MONTEREY[3][4] = { { PL_MLOW1, PL_MCYPRESS1, PL_MCYPRESS2, PL_MCYPRESS3 }, { PL_MLOW1, PL_MOAK1, PL_MOAK2, PL_MOAK3 }, { PL_MOAK1, PL_MPINE1, PL_MPINE2, PL_MPINE3 } };
/* one of a list: mostly the same one through a patch of wood, now and then a stranger */
static int grow(const uint8_t *l, int n, int i, int j, int size, uint32_t h) { const int u = i + (NZ(i * 9, j * 9) >> 6), v = j + (NZ(i * 9 + 30, j * 9 + 7) >> 6); const uint32_t g = (h >> 27) < 8 ? h >> 5 : hash2(u / size + n * 7, v / size + 900); return l[(g & 0xFFFF) % n]; }
#include "gen.inc"
/* ---- outlines */
static const uint16_t CROWN[4][16] = { { 0, 0, 2016, 4080, 8184, 8188, 16380, 16380, 16380, 16380, 8184, 8184, 4064, 992, 0, 0 }, { 0, 0, 2016, 4080, 16376, 16380, 16380, 16382, 16382, 16380, 16380, 8184, 4080, 1984, 768, 0 }, { 0, 0, 992, 4064, 8184, 8188, 16380, 16380, 16380, 16380, 8188, 8184, 4064, 1984, 0, 0 }, { 0, 0, 1008, 2040, 8184, 16380, 16380, 16382, 16382, 16380, 16380, 16376, 4080, 2016, 0, 0 } };
static const int8_t SPOT[4][4][3] = { { { 0, -1, 1 }, { 1, 1, 0 }, { 1, 1, 0 }, { 1, 1, 3 } }, { { 2, -2, 0 }, { 2, 2, 3 }, { 1, 0, 3 }, { -2, 0, 0 } }, { { -2, -2, 1 }, { -1, 0, 0 }, { -1, 0, 2 }, { 2, 0, 1 } }, { { 0, -1, 2 }, { 0, -2, 3 }, { 2, 2, 1 }, { -1, 1, 0 } } };      /* where in its square a tree stands, and which crown */
static void crowns_row(uint8_t *o, int y, int S, int x0, int y0, int w) {      /* the floor of a painted wood. A tree that really stands there leaves the ground as it is */
    int Y = y0 * S + y; for (int j = (Y / S - 11) >> 3; j <= (Y / S + 11) >> 3; j++) { if (j < 0 || j >= H->rows) continue; for (uint32_t b = H->wood[j]; b; b &= b - 1) { int i = __builtin_ctz(b); const int8_t *s = SPOT[j & 3][i & 3];
        if (S == 1) { int r = y - (j * 8 + 4 + s[0] - 8); if ((unsigned)r > 15) continue; int px = i * 8 + 4 + s[1] - 8; uint32_t m = CROWN[s[2]][r]; for (; m; m &= m - 1) { int x = px + __builtin_ctz(m); if ((unsigned)x < (unsigned)w) o[x] = TREE; } }
        else { float dy = (Y + .5f) / S - (j * 8 + 4 + s[0]), h = 45 - dy * dy; if (h <= 0) continue; h = sqrtf(h); int a = (int)((i * 8 + 4 + s[1] - h - x0) * S), e = (int)((i * 8 + 4 + s[1] + h - x0) * S); for (int x = a < 0 ? 0 : a; x < e && x < w; x++) o[x] = TREE; } } }
}
static NOINL void outline_rows(int y, int to) { if (!y) s_fresh = 0;      /* only which ground is where: all that the golf needs */
    static uint8_t row[256]; if (!y) u_start(H->far, 1); for (; y < to && y < H->rows * 8; y++) { if (H == &s_gh) gen_row(row, y, 1, 0, 0, 256); else u_row(row, 256); uint8_t *o = s_map + y * 256; memcpy(o, row, 256); crowns_row(o, y, 1, 0, 0, 256); for (int x = 0; x < 256; x++) o[x] = SLOT[o[x]] + (o[x] == WATER ? 20 : 5);  }
    if (y == H->rows * 8) s_fresh = H == &s_gh;
}
static void outline(void) { outline_rows(0, H->rows * 8); }
static void paint_start(void) { for (int i = 0; i < 256; i++) s_kind[i] = i < SL_WATER ? s_style == FROST && (i & 31) < ICEEND ? ICE : WATER : i < SL_N ? "\0\1\2\3\5\6\7\10\1\12\7"[(i - SL_WATER) >> 4] : OUTB; for (int i = 0; i < 6; i++) s_kind[SL_ROCK + i] = ROCK; noise_make(); }
/* ---- the picture */
static const uint8_t RANK[13] = { [ROCK] = 1, [GREEN] = 0, [APRON] = 1, [FAIR] = 1, [TEE] = 1, [ROUGH] = 2, [OUTB] = 2, [DEEP] = 3, [TREE] = 3, [ROAD] = 1, [ROOF] = 0 };
static const int8_t D4[4][4] = { { -7, 1, -5, 3 }, { 5, -3, 7, -1 }, { -4, 4, -6, 2 }, { 8, 0, 6, -2 } };
/* a tuft of grass: 0 nothing, 1 dark, 2 light, 3 bright */
static inline int tuft(int x, int y, int cw, int ch, int seed, int odds, int S) {
    static const char *const M1[2] = { "l.l", "dld" }, *const M3[5] = { "b...l..", "l.b.l.b", "dl.l.ld", ".dldld.", "..ddd.." }; int i = (x + (y / ch & 1) * (cw / 2)) / cw, j = y / ch, lx = (x + (y / ch & 1) * (cw / 2)) - i * cw, ly = y - j * ch; uint32_t h = hash2(i + seed, j); if ((int)(h & 255) > odds) return 0; const int mw = S == 1 ? 3 : 7, mh = S == 1 ? 2 : 5; lx -= (h >> 8 & 255) % (cw - mw + 1); ly -= (h >> 16 & 255) % (ch - mh + 1); if ((unsigned)lx >= (unsigned)mw || (unsigned)ly >= (unsigned)mh) return 0; char c = (S == 1 ? M1[ly] : M3[ly])[lx]; return c == 'd' ? 1 : c == 'l' ? 2 : c == 'b' ? 3 : 0;
}
static inline int bloom(int x, int y, int cw, int ch, int seed, int odds, int S) {      /* a flower: 0 nothing, 1 petal, 2 heart */
    int i = x / cw, j = y / ch; uint32_t h = hash2(i + seed, j + 77); if ((int)(h & 255) > odds) return 0; int lx = x - i * cw - (int)((h >> 8 & 255) % (cw - 2 * S + 1)) , ly = y - j * ch - (int)((h >> 16 & 255) % (ch - 2 * S + 1)); if (S == 1) return !lx && !ly ? 1 : 0; lx -= 1; ly -= 1; if (!lx && !ly) return 2; return lx * lx + ly * ly == 1 ? 1 : 0;
}
static inline int mown(int m, float x, float y, float e) { int X = (int)x, Y = (int)y; switch (m) { case M_STRIPES: return X / 12 & 1; case M_DIAGONAL: return (X + Y) / 11 & 1; case M_BANDS: return Y / 12 & 1; case M_CONTOUR: return (int)(e / 5) & 1; case M_FINE: return Y / 3 & 1; case M_FINEDIAG: return (X + Y) / 4 & 1; case M_WAVES: return (int)(x + 5 * sinf(y * .06f)) / 11 & 1; default: return 0; } }
/* one dot: ground k, nearest other ground q, d thirds of a dot away; (gx, gy) points away from it; S dots to a yard */
/* by the sea and on the heath plants grow in company: banks of gorse, heather round them in wide drifts, long grass between. How deep in a bank a place is, in yards across the hole: above GORSEUP gorse, above HEATHUP heather */
#define GORSEUP 160
#define HEATHUP 128
static int s_drifts; static void drifts(void) { const int c = s_style; s_drifts = H == &s_gh && (c == 2 || c == 11 || c == 12 || c == 14) ? 1 + (int)((H->tee[0] * 7919u + H->tee[1] * 104729u + H->pin[0][0] * 1299709u + H->pin[0][1] * 15485863u) >> 9 & 4095) : 0; }
static inline int drift(int x, int y) { const int s = s_drifts; const int a = x + (y >> 2); return (NZ(a / 2 + s, y * 3 / 7 + (s >> 6)) * 3 + NZ(a + s * 5, y + (s >> 5))) >> 2; }
/* volcanic rock, measured on the ground in 1/16 yards. In the rough lava that has set in ropes, dusted with red cinders; further out broken slabs with black gaps between them, and here and there a gap that still glows */
static int nzf(int X, int Y) { const uint8_t *a = s_noise + (Y >> 4 & 63) * 64, *b = s_noise + ((Y >> 4) + 1 & 63) * 64; const int x = X >> 4 & 63, x1 = x + 1 & 63, u = X & 15, v = Y & 15; return ((a[x] * (16 - u) + a[x1] * u) * (16 - v) + (b[x] * (16 - u) + b[x1] * u) * v) >> 4; }      /* 0..4080 */
static int basalt_h(int X, int Y, int rope) {      /* how high it stands */
    const int w = nzf(X / 2 + 300, Y / 2 + 80), a = nzf(X + (w >> 3), Y + (w >> 3)); if (rope) { const int f = (a + (w >> 1)) & 1023, q = f < 512 ? f : 1023 - f; return q + (nzf(X * 2, Y * 2) >> 3); }
    const int b = nzf(X * 2 + 500, Y * 2 + 200), l = (a >> 8) * 7 % 16, c = abs(((a + (b >> 1)) & 1023) - 512); return (c < 70 ? c * 3 : 210) + l * 12 + (b >> 4) + (nzf(X * 4, Y * 4) >> 5); }
static int basalt(int k, int X, int Y, int S, int di) {
    const int b = SLOT[k], x = X * 16 / S, y = Y * 16 / S, rope = k == ROUGH, o = S == 1 ? 16 : 9, a = basalt_h(x, y, rope), rel = a - basalt_h(x - o, y - o, rope) + di * 3, big = nzf(x / 3 + 90, y / 3 + 600); int t = 4 + (big > 2300) + (rel > 170 ? 2 : rel > 60 ? 1 : rel < -170 ? -3 : rel < -60 ? -1 : 0);
    if (rope) { const int red = nzf(x / 2 + 700, y / 2) + di * 40; if (red > 2600 && t > 3 && t < 6) return b + 8; return b + (t < 1 ? 1 : t); }
    const int w = nzf(x / 2 + 300, y / 2 + 80), q = nzf(x + (w >> 3), y + (w >> 3)), c = abs(((q + (nzf(x * 2 + 500, y * 2 + 200) >> 1)) & 1023) - 512); if (c < 30) return nzf(x / 3 + 900, y / 3 + 400) > 2650 ? b + (c < 14 ? 11 : 10) : b + 9; if (c < 56 && rel < 0) t = 0; return b + (t < 0 ? 9 : t); }
/* moss that has grown over the ash: soft cushions of green and old gold, thin at the edge, with the black ground showing through */
static int moss(int k, int q, float e, int X, int Y, int S, int di, uint32_t h) {
    const int b = SLOT[k], x = X * 16 / S, y = Y * 16 / S, a = nzf(x * 2, y * 2) + (nzf(x * 5 + 90, y * 5) >> 1), o = S == 1 ? 16 : 8, rel = a - nzf(x * 2 - o * 2, y * 2 - o * 2) - (nzf(x * 5 + 90 - o * 5, y * 5 - o * 5) >> 1), fine = k == GREEN || k == TEE || k == APRON;
    if (!fine && q != GREEN && q != APRON && q != TEE && q != SAND) { const float v = e / S + (a - 3000) * .0022f + di * .1f; if (v < .6f) return SLOT[ROUGH] + ((h & 3) ? 3 : 8); if (v < 1.6f) return b + 3; }
    /* mown all the same: bands the mower has pressed into it, lighter and darker, their edges a little uneven where the moss is thick */
    const int way = H == &s_gh && H->mow >= 0 ? H->mow >> 8 : 0; const float ma = (H->mow >= 0 ? H->mow & 255 : 45) * .0174533f, mc = cosf(ma), ms = sinf(ma), u = x * .0625f + (a - 3000) * .00035f, v = y * .0625f, wide = fine ? 2.5f : way == 1 ? 6 : 7.5f;
    const int m = (way == 3 && !fine ? (int)(e / S / 5) : (int)floorf((u * mc + v * ms) / wide)) & 1; int t = 5 + (rel > 260 ? 1 : rel < -260 ? -1 : 0); if (fine) return b + (k == GREEN ? 5 + m : k == TEE ? 5 + m - ((h & 7) == 0) : t);
    const int g = nzf(x / 2 + 200, y / 2 + 90) + (nzf(x + 60, y + 400) >> 1) + di * 36; if (g > (m ? 3500 : 4250)) return b + (rel < -200 ? 5 : rel > 330 ? 7 : S > 1 && (h & 7) == 0 ? 6 : 9); t += m ? 1 : -1; if (g < 2100) t--; if (!m && a < 1800 && nzf(x + 800, y) > 2400) return b + 8; return b + (t < 2 ? 2 : t); }
#include "landground.inc"
static SMALL int dot(int k, int q, int d, float gx, float gy, int X, int Y, int S) {
    const Style *st = &STYLE[s_style]; const float e = d / 3.0f, side = (gx + gy) * .707f; const int di = D4[Y & 3][X & 3], n = NZ(X / S, Y / S), n2 = NZ(X * 2 / S + 31, Y * 2 / S + 17); const uint32_t h = hash2(X, Y); const int b = SLOT[k]; int t;
    if (k == WATER) {      /* the bank or cliff: seen in full where the land is above on the screen, a rim of rock at the sides, nothing where the water washes up */
        if (q == SAND && (H->nreal || s_style == REEF)) { const int wash = (int)(S == 1 ? e : e * .5f); return wash > 31 ? 31 : wash; }      /* a beach runs down into the sea: no bank, no rocks */
        const int cl = s_style != REEF ? st->cliff : q == ROCK ? 6 : 0;      /* in the lagoon only rock stands in a cliff: everything else is beach */
        if (s_style == SKYS) return 20;      /* the rock below the edge: cliffs() */
        const float up = gy > 0 ? gy : 0, wob = (NZ(X * 3 / S, Y * 2 / S + 40) - 128) * .012f, bank = ((cl ? cl * (.22f + .78f * up) * (gy < -.5f ? .4f : 1) : up > .35f ? 1.4f : 0) * (1 + wob * .6f)) * S;
        const int stony = q == ROCK; if (bank > 0 && e <= bank) { if (!stony && e < .9f * S && up > .3f) return 64 + (h & 1); if (!cl) { int r = (int)(hash2(X / (S * 2), 3) & 255); return 64 + (r < st->rocks ? 5 + (e > bank * .6f) : e > bank * .7f ? 4 : (h & 3) ? 3 : 2); }
            if (st->cliff > 8 && !stony) {      /* grass hanging over, then lit earth with cracks, then black rock where the sea reaches */
                const float at = e / bank; const int hang = NZ(X * 14 / S, Y / S + 90), v = NZ(X * 9 / S, Y * 2 / S) + (NZ(X * 15 / S + 9, Y * 7 / S) >> 1) + di * 3 + (side < 0 ? 26 : -22); if (at < .16f + hang * .0022f) return 64 + ((h & 7) < 3 ? 0 : at < .16f ? 1 : 0);
                if (at < .72f + (hang - 128) * .001f) return 64 + (v > 226 ? 8 : v > 178 ? 2 : v > 128 ? 3 : 4); return 64 + (v > 226 ? 5 : v > 178 ? 6 : v > 120 ? 7 : 9); }
            const int c = NZ(X * 7 / S, Y * 3 / S) + (NZ(X * 13 / S + 9, Y * 9 / S) >> 1), f = c + (int)((side < 0 ? 40 : -30) - e * 34 / bank) + di * 3; return 64 + (f > 206 ? 8 : f > 176 ? 5 : f > 138 ? 6 : f > 100 ? 7 : 9); }
        const int out = d > 50 ? (d - 50) * 2 : 0;      /* further out than d can tell (75) there is only open sea */
        if (s_style == SKYS) ; else if (st->cliff > 8) {      /* ledges of black rock well out from the shore, wet pools between them, a ring of foam round each */
            const float far = (e - bank) / S; const int patch = NZ(X / S * 3 / 2 + 50, Y / S * 3 / 2 + 9), r = ((NZ(X * 3 / S + 13, Y * 5 / S + 7) * 3 + NZ(X * 8 / S, Y * 11 / S)) >> 2) + ((patch - 128) >> 1), need = (stony ? 134 : 158) + (int)(far * 4.6f) + out; if (d < 75 && far < 17 && r > need - 9) { if (r > need) return 64 + (r > need + 30 ? (side < 0 ? 5 : 6) : r > need + 12 ? 6 : r > need + 4 ? 7 : 9); return 0; } }
        else if (cl) { const int r = NZ(X * 5 / S + 13, Y * 5 / S + 7) + (NZ(X * 11 / S, Y * 11 / S) >> 2); const float far = e / S; if (d < 75 && far < 13 && r > 214 + out + (int)far * 2) return 64 + (r > 236 + (int)far * 2 ? (side < 0 ? 8 : 5) : r > 222 + (int)far * 2 ? 6 : 7); }
        int band = (int)(S == 1 ? e - bank : (e - bank) * .5f); if (band < 0) band = 0; if (s_style == REEF) { if (!cl) return band > 31 ? 31 : band; band += S == 1 ? 4 : 6; return (band > 31 ? 31 : band) + (e < bank + 4 * S ? 32 : 0); } return (band > 31 ? 31 : band) + (up > .25f && e < bank + (cl ? 4 : 5) * S ? 32 : 0); }
    if (k == SAND) {
        const int shore = s_style == REEF && q == WATER; if (shore) { const float v = e / S + (n2 - 128) * .008f + di * .05f; if (v < 1.9f) return b + (v < .5f ? 3 : v < 1.2f ? 4 : 5); if (v > 3.1f && v < 3.5f && (h & 3)) return b + 5; return b + (v > 3.5f && n + di * 6 > 150 ? 7 : 6); }      /* a beach: wet where the water has just been, a line left by the tide, then dry and pale */
        const int dune = (s_style == 13 || s_style == 15 || s_style == REEF) && (q == DEEP || q == ROAD || q == ROCK || (s_style == REEF && q == FAIR)), off_ = q == FAIR ? SLOT[FAIR] : SLOT[DEEP];      /* a dune has no lip: it thins out into the long grass */
        if (dune && s_style == REEF) { const float v = e / S + (n2 - 128) * .016f + (NZ(X * 5 / S + 70, Y * 5 / S) - 128) * .012f; if (v < .5f) return off_ + ((h & 3) ? 5 : 6); if (v < 1.1f) return b + 4; return b + (n + di * 6 > 150 ? 7 : 6); }      /* grass in tongues over the edge of the beach */
        if (dune && e < 4.5f * S) { const float v = e / (4.5f * S) + (n2 - 128) * .004f + di * .05f; if (v < .16f) return off_ + ((h & 3) ? 5 : 6); if (v < .42f) return (h & 1) ? off_ + 6 : b + (s_style == REEF ? 5 : 3); }
        const float sh = (1.0f + 3.1f * side) * S * (.8f + n2 / 640.0f) * (s_style == 12 || s_style == 14 ? 1.5f : 1); if (!dune && side > -.1f && e < (S == 1 ? 1.2f : 2.6f)) return b + (e < (S == 1 ? .8f : 1.7f) ? ((h & 3) == 0 ? 9 : 8) : (h & 1) ? 10 : 11); if (!dune && S == 3 && side > -.1f && e < 4.5f && NZ(X * 3, 9) > 150) return b + ((h & 1) ? 8 : 10);
        if (!dune && side > 0 && e < sh) return b + (e < sh * .45f ? 0 : e < sh * .75f + di * .08f * S ? 1 : 2); if (!dune && side < -.15f && e < 1.1f * S) return b + 7;
        if ((s_style == 13 || s_style == 15) && e > 7 * S) { const int m = NZ(X * 3 / S / 2 + 11, Y * 3 / S / 2 + 5) + (n2 >> 1) + di * 5; if (m > 262) return SLOT[DEEP] + (m > 300 ? ((h & 3) ? 4 : 3) : (h & 1) ? 5 : 6); if (m > 250) return b + 3; }      /* dunes: marram and low scrub in drifts, well away from the edges, so never in a bunker */
        float f = 5.4f - side * 2.4f * (1 - e / (8.0f * S)) + (n - 128) * .006f; if (e > 8 * S) f = 5.2f + (n - 128) * .008f; t = (int)(f + di * .055f + .5f); if (st->rake && s_style != REEF && e > 2.4f * S) { int g = (int)(e + (n2 - 128) * .05f * S + 400) % (S == 1 ? 3 : 5); if (!g) t -= S == 1 ? 1 : 2; else if (S == 3 && g == 1 && (h & 1)) t += 1; } return b + (t < 3 ? 3 : t > 7 ? 7 : t);
    }
    if (k == ROAD) { t = 5 + (n + di * 4 > 160 ? 1 : n + di * 4 < 90 ? -1 : 0); if (e <= 1.0f * S) t = side > .1f ? 3 : (h & 3) ? 4 : 9; else if ((h & 31) == 0) t = 7; return b + t; }
    if (k == ROCK) {      /* bare rock: broken blocks lit from the upper left, dark cracks between them, wet and black at the sea, and grass creeping in from the land side */
        const int gr = NZ(X * 5 / S + 21, Y * 5 / S + 3); if (q != WATER && q != SAND && q != ROCK) { if (gr + (int)(h & 31) > 96 + (int)(e * 20 / S)) return dot(DEEP, DEEP, 99, 0, 0, X, Y, S); } else if (gr > 206) return dot(DEEP, DEEP, 99, 0, 0, X, Y, S);
        #define RK(x, y) (NZ((x) * 3 / S + 5, (y) * 4 / S) + (NZ((x) * 6 / S, (y) * 8 / S + 40) >> 1))
        const int a = RK(X, Y), rel = a - RK(X - S, Y - S), crack = abs(((a + 512) % 58) - 29); int v = 2 + (rel > 13 ? 2 : rel > 1 ? 1 : rel < -20 ? -2 : rel < -9 ? -1 : 0) + (di > 4 && rel > -4);
        #undef RK
        if (crack < 3 && rel < 6) v = v > 1 ? 1 : 0; if (q == WATER && e < 2.6f * S) v -= s_style == REEF ? e < .9f * S : e < 1.2f * S ? 2 : 1; if (s_style == REEF && v < 1 && crack > 1) v = 1; if (v == 2 && n > 172) return SL_ROCK + 5; return SL_ROCK + (v < 0 ? 0 : v > 4 ? 4 : v); }
    if (k == ROOF) {      /* a house: the wall that faces us, then the roof in rows of tiles, bright towards the sun */
        if (gy < -.45f && e < 2.6f * S) { if (e < .5f * S) return b + 9; const int w = X / S % 5; return b + (w == 2 && e > .9f * S && e < 2.0f * S ? 10 : 8); }
        t = 5 + (side > .2f ? 1 : side < -.2f ? -1 : 0) + ((h & 15) == 0); if ((Y / S + (int)(NZ(X / S * 3, 11) >> 7)) % 2) t -= 1; if (e < 1.0f * S && gy > .3f) t = 7; return b + (t < 3 ? 3 : t > 7 ? 7 : t); }
    /* grass */
    if (q == WATER && s_style == SKYS && e <= 1.2f * S) return b + ((h & 3) ? 7 : 6);
    if (q == WATER && e <= 1.2f * S) { if (gy < -.2f) return b + ((h & 3) ? 7 : 6); return b + ((h & 7) < 3 ? 10 : 11); }
    if (q == SAND && k == DEEP && (s_style == 13 || s_style == 15)) { if (e < 3.5f * S && e / (3.5f * S) + (n2 - 128) * .005f + di * .06f < .2f) return SLOT[SAND] + ((h & 1) ? 3 : 4); }
    else if (q == SAND && e <= 1.3f * S) return b + (side < 0 ? ((h & 7) ? 7 : 6) : ((h & 3) ? 6 : 4));
    if (TURF(s_style) && RANK[q] != RANK[k] && q != WATER && q != SAND && q != ROOF && q != ROAD && q != ROCK) {      /* natural turf (the courses painted from photographs) has no edge: each kind of grass runs into the next through two colours between them */
        const float wide = k == GREEN || q == GREEN ? 1.6f : k == TEE || q == TEE ? 1.2f : s_style == 13 ? 2.6f : 6.5f, v = e / (S * wide) + (n2 - 128) * .0035f + (n - 128) * .002f + di * .035f; const int mb = SLOT[(q == DEEP || q == TREE) && k == ROUGH ? DEEP : k];
        if (!(k == OUTB && e <= S)) { if (v < .22f) return mb + 8; if (v < .62f) return mb == b ? b + 9 : (h & 1) ? mb + 8 : b + 5; } }
    else if (RANK[q] > RANK[k] && !(q == TREE && H->nreal) && q != WATER && q != SAND && q != ROOF && q != ROAD) { if (e <= 1.1f * S && (NZ(X * 5, Y * 5) + (int)(h & 63)) > (S == 1 ? 150 : 120) + (int)(e * 40 / S)) return b + ((h & 3) == 0 ? 9 : 8); if (side > .1f && e <= 1.9f * S) return b + 3; }
    if (s_style == 4 && (k == ROUGH || k == DEEP || k == TREE)) {      /* the desert is sand; its rust, gold and grey-green are low brush, thick in drifts and thin between them */
        const int m = NZ(X * 3 / S / 4 + 70, Y * 3 / S / 4 + 20), thick = CLAMP((m - 116) * 3 + (k == ROUGH ? 0 : 40), 10, 200), u = S == 1 ? tuft(X, Y, 4, 3, 9, thick, 1) : tuft(X, Y, 9, 6, 9, thick, 3), c = NZ(X / S + 11, Y / S + 95) + di * 2;
        if (u) return b + (c > 118 ? 11 + u : c > 84 ? u == 1 ? 3 : 14 : u == 1 ? 3 : 15); return b + 5 + (n + di * 5 > 170 ? 1 : n + di * 5 < 84 ? -1 : 0) + ((h & 31) == 0); }
    if (s_drifts && (k == ROUGH || k == DEEP) && RANK[q] <= RANK[k]) { const int m = drift(X / S, Y / S) + di * 2 - (k == ROUGH ? 14 : 0);
        if (m > HEATHUP - 12) { const int bank = m > GORSEUP - 6, thick = CLAMP((m - HEATHUP + 16) * 7, 30, 225), u = S == 1 ? tuft(X, Y, 4, 3, 9, thick, 1) : tuft(X, Y, 8, 5, 9, thick, 3); if (bank) return b + (u ? u == 1 ? 3 : 8 : 9); if (u) return b + (u == 1 ? 3 : (h & 7) == 0 ? 7 : 14); if (m > HEATHUP + (int)(h & 15) - 4) return b + ((h & 48) ? 4 : 3); } }
    if (s_style == HOTSTYLE && (k == ROUGH || k == DEEP || k == TREE || k == OUTB)) return basalt(k, X, Y, S, di); if (s_style == HOTSTYLE && (k == FAIR || k == GREEN || k == TEE || k == APRON)) return moss(k, q, e, X, Y, S, di, h);
    if (s_style > HOTSTYLE) { const int g_ = land_ground(k, q, e, X, Y, S, di, h); if (g_ >= 0) return g_; }
    switch (k) {
    case FAIR: case TEE: case APRON: case GREEN: { const int m = k == FAIR ? st->mow : k == TEE ? M_STRIPES : k == GREEN ? st->mowgreen : M_NONE; float wob = S == 3 ? ((h & 3) - 1.5f) * .3f : 0;
        if (st->mow == M_NONE) {      /* natural turf: wide drifts of dry gold and of deeper green that run into each other, and no lines */
            const int wx = X / S + (NZ(Y / S + 7, X / S + 33) >> 4), wy = Y / S + (NZ(X / S + 50, Y / S + 3) >> 4), a = NZ(wx / 2 + 90, wy / 2) * 2 + NZ(wx, wy) + n + di * 11, quiet = k == GREEN ? 60 : 0; if (a > 640 + quiet) return b + ((h & 3) ? 13 : 12); if (a > 565 + quiet) return b + ((h & 7) ? 12 : 6); if (a < 300 - quiet) return b + ((h & 3) ? 14 : 15); if (a < 380 - quiet) return b + ((h & 1) ? 14 : 5); return b + ((h & 31) == 0 ? 6 : (h & 31) == 1 ? 4 : 5); }
        if (k == FAIR && H->nreal && (H != &s_gh || H->mow >= 0)) {      /* as it really is mown there: stripes 2.7 yards wide on a slant, and a fainter set across them. A generated course has its own way, see mow_of() */
            const int made_ = H == &s_gh, way = made_ ? H->mow >> 8 : 0; const float wide = way == 1 ? 4.5f : way == 2 ? 7.8f : 2.7f, ma = (made_ ? H->mow & 255 : H->mow) * .0174533f, mc = cosf(ma), ms = sinf(ma), u = (X + .5f) / S, v = (Y + .5f) / S; const int a = (way == 3 ? (int)(e / S / 4.5f) : (int)floorf((u * mc + v * ms) / wide)) & 1, c = way || (int)floorf((u * ms - v * mc) / 2.7f) & 1;
            t = a ? 6 : way == 2 ? 4 : 5; if (!c && ((X + Y) & 1)) t--; if (n > 190 + di * 3) t = 5; if (e <= 1.6f * S) t = 5; return b + t; }
        t = mown(m, (float)X / S + wob, (float)Y / S + wob, e / S) ? 4 : 6; if (m == M_NONE) t = 5; if (k == FAIR && n > 176 + di * 3) t = t == 4 ? 5 : t; if (k != GREEN && (h & 255) < (S == 3 ? 10 : 5)) t += t < 6 ? 1 : -1; if (k == FAIR && S == 3 && (h >> 8 & 255) < 8) t = 3; return b + t; }
    case ROUGH: case OUTB: { if (k == OUTB && q != OUTB && !(q == ROAD && s_style == 12) && e <= S * 1.0f && ((X + Y) / S & 7) < 2) return b + 12; const int semi = !TURF(s_style) && (q == FAIR || q == APRON || q == TEE || q == GREEN) && e < 4.2f * S; if (semi) { t = 6 - (e > (2.6f + di * .12f) * S); if ((h & 15) == 0) t = 7; return b + t; } t = 5 + (n + di * 5 > 170 ? 1 : n + di * 5 < 84 ? -1 : 0); int u = S == 1 ? tuft(X, Y, 6, 4, 3, 150 + n / 4, 1) : tuft(X, Y, 14, 9, 3, 150 + n / 4, 3); if (u) t = u == 1 ? 3 : u == 2 ? 6 : 7; else if (st->bloomrough) { u = S == 1 ? bloom(X, Y, 11, 9, 5, st->bloomrough, 1) : bloom(X, Y, 20, 16, 5, st->bloomrough, 3); if (u) return b + 11 + u; } return b + t; }
    case DEEP: { t = 4 + (n + di * 5 > 150); int u = S == 1 ? tuft(X, Y, 4, 3, 9, 215, 1) : tuft(X, Y, 10, 7, 9, 215, 3); if (u) t = u == 1 ? 3 : u == 2 ? 6 : 7; if (n2 > 138 && st->bloomdeep) { int p = S == 1 ? bloom(X, Y, 5, 4, 21, st->bloomdeep, 1) : bloom(X, Y, 11, 9, 21, st->bloomdeep, 3); if (p) return b + 12 + (n > 128 ? 2 : 0) + p - 1; } return b + t; }
    default: { t = 4 + (n + di * 6 > 140); int u = S == 1 ? tuft(X, Y, 5, 4, 14, 90, 1) : tuft(X, Y, 13, 9, 14, 90, 3); if (u) t = u + 3; else if (!H->nreal && (h & 255) < st->litter) t = 12 + (h >> 9 & 1); return b + t; } }
}
static int wood_at(int i, int j) { return i >= 0 && j >= 0 && i < 32 && j < H->rows && H->wood[j] >> i & 1; }
static int room(int x, int y, float a, float b) { for (int q = s_ntree - 1; q >= 0; q--) { const float u = (s_tree[q].x - x) / a, v = (s_tree[q].y - y) / b; if (u * u + v * v < 1) return 0; } return 1; }
#include "growth.h"
/* what stands where. Tall trees first, with room between them so that trunks and branches show; then smaller ones; then bushes along the edges;
 * last the loose plants in the deep rough and by the sea, which do not stop a ball */
/* the shape of every plant from its picture, and which squares have a crown over them */
static NOINL void solids(void) {
    typedef char enough[NPLANT <= 96 ? 1 : -1]; (void)sizeof(enough); if (!s_prof[0][PROF]) for (int k = 0; k < NPLANT; k++) {
        const Leafpic *f = &PLANT[k].far; for (int j = 0; !f->px; j++) if (PLANT[j].far.px && SPROUTOF[j] && SPROUT[SPROUTOF[j] - 1].w == SPROUT[SPROUTOF[k] - 1].w && SPROUT[SPROUTOF[j] - 1].h == SPROUT[SPROUTOF[k] - 1].h) f = &PLANT[j].far;      /* the small trees of Monterey are like the big ones */ int most = 1, sum[PROF] = { 0 }, n[PROF] = { 0 }; for (int r = 0; r < f->h; r++) { int a = -1, z = -1, ea, eb; const uint8_t *px = leafrow(f, r, &ea, &eb); for (int x = ea * 2; x < eb * 2; x++) if (px[x >> 1] >> ((x & 1) * 4) & 15) { if (a < 0) a = x; z = x; } const int w = a < 0 ? 0 : z - a + 1, s = (f->h - 1 - r) * PROF / f->h; sum[s] += w; n[s]++; }
        for (int s = 0; s < PROF; s++) { if (n[s]) sum[s] /= n[s]; if (sum[s] > most) most = sum[s]; } int c = 0; for (int s = 0; s < PROF; s++) s_prof[k][s] = (uint8_t)(sum[s] * 32 / most); while (c < PROF - 1 && s_prof[k][c] < 13) c++; s_prof[k][PROF] = (uint8_t)(c ? c : 1); }
    memset(s_shade, 0, sizeof s_shade); s_treemax = 0; int at = 0; for (int i = 0; i < s_ntree; i++) { const Tree *t = &s_tree[i]; const int row = t->y < 0 ? 0 : t->y >> 3; while (at <= row && at <= MAXROWS) s_from[at++] = (uint16_t)i; if (!t->r) continue; if (t->top * .5f > s_treemax) s_treemax = t->top * .5f;
        const int R = t->r / 2 + 1; for (int j = (t->y - R) >> 3; j <= (t->y + R) >> 3; j++) for (int c = (t->x - R) >> 3; c <= (t->x + R) >> 3; c++) if (j >= 0 && j < MAXROWS && c >= 0 && c < 32) s_shade[j] |= 1u << c; }
    while (at <= MAXROWS) s_from[at++] = (uint16_t)s_ntree;
}
/* on the floating islands: land all round the foot of a plant, so that nothing hangs over the edge */
static SMALL int foothold(int x, int y, int w) { for (int v = -3; v <= 3; v += 3) for (int u = -w; u <= w; u += w) { const int a = x + u, b = y + v; if ((unsigned)a < 256 && b >= 0 && b < H->rows * 8 && s_kind[s_map[b * 256 + a]] == WATER) return 0; } return 1; }
static NOINL void plant_all(void) {
    drifts(); const Style *st = &STYLE[s_style]; s_ntree = 0; for (int i = 0; i < H->nreal && s_ntree < MAXTREE; i++) { const Real *q = &H->real[i]; if (s_style == SKYS && !foothold(q->x, q->y, 4)) continue; int best = 0; float bd = 1e9f; for (int c = 0; c < 4 && q->kind < 3; c++) { const Leafpic *f = &PLANT[MONTEREY[q->kind][c]].far; const float d = .6f * fabsf(f->h - q->h * 1.4f) + fabsf(f->w - q->r * 1.5f); if (d < bd) { bd = d; best = c; } }
        int deep = 0; for (int j = 0; j < H->nreal && !deep; j++) { const int a = H->real[j].x - q->x, b = H->real[j].y - q->y; deep = b > 2 && b < 12 && a > -6 && a < 6; } s_tree[s_ntree++] = (Tree){ q->x, q->y, (uint8_t)(q->kind < 3 ? MONTEREY[q->kind][best] : q->kind - 3), hash2(q->x, q->y) & 1, (uint8_t)deep, q->r, (uint8_t)(q->h * 2) }; }
    for (int pass = 0; pass < 4 - (s_drifts != 0); pass++) for (int j = 0; j < H->rows; j++) for (int i = 0; i < 32 && s_ntree < MAXTREE; i++) { const int in = wood_at(i, j); if (in != pass < 3) continue; const uint32_t h = hash2(i + 500 + pass * 77, j); int x = i * 8 + 4 + (int)(h >> 16 & 7) - 3, y = j * 8 + 5 + (int)(h >> 20 & 3) - 1, k; const int dice = h & 255, back = !wood_at(i, j - 1) || !wood_at(i, j - 2), front = !wood_at(i, j + 1), side = !wood_at(i - 1, j) || !wood_at(i + 1, j);
        if (pass == 0) { k = grow(st->tall, st->ntall, i, j, 6, h); if ((back && dice > 70) || dice > 215 || !room(x, y, PLANT[k].far.w * .4f + 11, 17)) continue; }
        else if (pass == 1) { k = grow(st->small, st->nsmall, i, j, 5, h); if (dice > (front || back || side ? 170 : 70) || !room(x, y, 15, 10)) continue; }
        else if (pass == 2) { if (!(front || side || back)) continue; k = grow(st->bush, st->nbush, i, j, 3, h); if (dice > 150 || !room(x, y, 9, 6)) continue; }
        else { const int g = s_kind[s_map[(j * 8 + 4) * 256 + i * 8 + 4]]; int odds = s_style == 4 ? (g == DEEP ? 60 : g == ROUGH ? 30 : 0) + (NZ(i * 6 + 70, j * 6 + 20) - 134) * 2 : g == DEEP ? 46 : 0; if ((g == ROUGH || g == DEEP) && s_style != SKYS) for (int q = 0; q < 4; q++) { const int u = i * 8 + 4 + (q == 0 ? 10 : q == 1 ? -10 : 0), v = j * 8 + 4 + (q == 2 ? 10 : q == 3 ? -10 : 0); if (u >= 0 && u < 256 && v >= 0 && v < H->rows * 8 && s_kind[s_map[v * 256 + u]] == WATER) odds = 120; } if (dice >= odds) continue; const int e = s_kind[s_map[(y > H->rows * 8 - 1 ? H->rows * 8 - 1 : y) * 256 + (x < 0 ? 0 : x)]]; if (e != ROUGH && e != DEEP) continue; k = grow(st->cover, st->ncover, i, j, 3, h); if (!room(x, y, s_style == 4 ? 7 : 10, s_style == 4 ? 5 : 10)) continue; }
        if (s_style == SKYS && !foothold(x, y, pass < 2 ? 4 : 6)) continue;
        s_tree[s_ntree++] = (Tree){ (int16_t)x, (int16_t)y, (uint8_t)k, h >> 24 & 1, pass < 2 && wood_at(i, j + 1) && wood_at(i, j + 2), (uint8_t)(pass < 3 ? PLANT[k].far.w * 2 / 3 : 0), (uint8_t)(PLANT[k].far.h * TREEH / 18) }; }
    if (s_drifts) for (int part = 0; part < 4; part++) for (int j = 0; j < H->rows * 2; j++) for (int i = 0; i < 43 && s_ntree < MAXTREE - 20; i++) {      /* the banks, bush against bush, ragged at the edge. A quarter of them at a time from all over the hole: if there are too many, they get thinner everywhere */
        const uint32_t h = hash2(i + 900, j); if ((int)(h >> 26 & 3) != part) continue; const int x = i * 6 + (j & 1) * 3 + (int)(h >> 16 & 3) - 1, y = j * 4 + 2 + (int)(h >> 20 & 3) - 1, m = drift(x, y) + (int)(h >> 8 & 15) - 8; if ((unsigned)x > 255 || y < 1 || y >= H->rows * 8 || wood_at(x >> 3, y >> 3)) continue;
        const int k = m > GORSEUP ? PL_GORSE : m > HEATHUP + 4 && (h & 255) < 150 ? PL_HEATHER : m < HEATHUP - 16 && (h & 255) < 46 ? PL_MARRAM : -1; if (k < 0) continue;
        int bad = 0; for (int q = 0; q < 4 && !bad; q++) { const int u = x + (q == 0 ? 6 : q == 1 ? -6 : 0), v = y + (q == 2 ? 3 : q == 3 ? -7 : 0); if (u < 0 || u > 255 || v < 0 || v >= H->rows * 8) continue; const int g = s_kind[s_map[v * 256 + u]]; bad = g != DEEP && g != ROUGH && g != TREE && g != OUTB; } if (bad) continue;      /* clear of the paths, the sand and the mown grass */
        if (!room(x, y, k == PL_GORSE ? 6.5f : k == PL_HEATHER ? 7.5f : 11, k == PL_GORSE ? 3.6f : k == PL_HEATHER ? 3.2f : 6)) continue;
        s_tree[s_ntree++] = (Tree){ (int16_t)x, (int16_t)y, (uint8_t)k, h >> 24 & 1, 0, 0, (uint8_t)(PLANT[k].far.h * TREEH / 18) }; }
    for (int i = 1; i < s_ntree; i++) { Tree t = s_tree[i]; int q = i; for (; q && s_tree[q - 1].y > t.y; q--) s_tree[q] = s_tree[q - 1]; s_tree[q] = t; }      /* those further down the screen stand in front */
    solids();
}
#include "grow.inc"
static void shade_dot(uint8_t *p) { int c = *p; if (c < 32) { *p = c + 32; return; } if (c < SL_WATER) return; if (s_kind[c] == ROCK) { *p = c == SL_ROCK + 5 ? SL_ROCK + 1 : c > SL_ROCK + 1 ? c - 2 : SL_ROCK; return; } int s = c & 15; if (s_hot && s > 11) return; *p = (c & 0xF0) + (s < 3 ? s : s < 5 ? 0 : s == 5 ? 1 : s < 8 ? 2 : s < 12 ? 0 : 1); }
/* the light of the lava lies on the ground as far as fifteen yards from it, in four rings (firelight() makes them flicker) */
static NOINL void firelit(uint8_t *map, int wide, int w, int h, int S, int x0, int y0) {      /* x0, y0: in its dots */
    static const int8_t D[12][2] = { { 16, 0 }, { 14, 8 }, { 8, 14 }, { 0, 16 }, { -8, 14 }, { -14, 8 }, { -16, 0 }, { -14, -8 }, { -8, -14 }, { 0, -16 }, { 8, -14 }, { 14, -8 } }; const int rows = H->rows * 8;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { uint8_t *p = &map[y * wide + x]; const int c = *p; if (c < SL_WATER || s_kind[c] == ROAD || s_kind[c] == ROOF) continue; const int X = (x0 + x) / S, Y = (y0 + y) / S; int e = 99; for (int r = 1; r < 16 && e > 15; r += r < 4 ? 1 : 2) for (int i = 0; i < 12; i++) { const int u = X + D[i][0] * r / 16, v = Y + D[i][1] * r / 16; if ((unsigned)u < 256 && (unsigned)v < (unsigned)rows && s_map[v * 256 + u] < 64) { e = r; break; } }
        if (e > 15) continue; const float v = e + D4[y & 3][x & 3] * .22f + (NZ((x0 + x) * 3 / S, (y0 + y) * 3 / S) - 128) * .02f; const int i = v < 3 ? 12 : v < 6 ? 13 : v < 9.5f ? 14 : v < 13.5f ? 15 : 0; if (!i) continue; if (s_kind[c] == ROCK) { if (c > SL_ROCK + 1 && c < SL_ROCK + 5) *p = SLOT[DEEP] + (i < 15 && c == SL_ROCK + 2 ? i + 1 : i); } else *p = (c & 0xF0) + i; }
}
/* the sides of the floating islands. Rock hangs straight down from the edge of the land above it: deep under the middle of an island, running out to nothing at its two ends, ragged below, and lit by which way the edge faces */
static int cl_edge(int x, float y, int reach, int *run) { if ((unsigned)x > 255) return -999; const int rows = H->rows * 8; int j = (int)y; if (j >= rows) j = rows - 1; for (int k = 0; k < reach && j >= 0; k++, j--) if (s_kind[s_map[j * 256 + x]] != WATER) { if (run) { int n = 0; while (n < 26 && j - n >= 0 && s_kind[s_map[(j - n) * 256 + x]] != WATER) n++; *run = n; } return j + 1; } return -999; }
static NOINL int cliff(float x, float y, int S) {
    const int i = (int)floorf(x - .5f), near_ = x - .5f - i < .5f ? i : i + 1; const float f = x - .5f - i; int ra = 0, rb = 0; const int a = cl_edge(i, y, 31, &ra), b = cl_edge(i + 1, y, 31, &rb); float edge, run; if (a > -999 && b > -999 && abs(a - b) < 7) { edge = a + (b - a) * f; run = ra + (rb - ra) * f; } else { const int q = near_ == i ? a : b; if (q == -999) return -1; edge = q; run = near_ == i ? ra : rb; }
    int l = 0, r = 0, el = (int)edge, er = el; for (int k = 1; k < 15; k++) { const int q = cl_edge(near_ - k, el + 5, 11, 0); if (q == -999) break; el = q; l = k; if (k == 4) break; } for (int k = 1; k < 15; k++) { const int q = cl_edge(near_ + k, er + 5, 11, 0); if (q == -999) break; er = q; r = k; if (k == 4) break; }
    int ll = l, rr = r; { int q, e = el; if (l == 4) for (int k = 5; k < 16 && (q = cl_edge(near_ - k, e + 5, 11, 0)) != -999; k++) { e = q; ll = k; } e = er; if (r == 4) for (int k = 5; k < 16 && (q = cl_edge(near_ + k, e + 5, 11, 0)) != -999; k++) { e = q; rr = k; } }
    const float in = ((ll < rr ? ll : rr) + .6f) / 15.5f, body = sqrtf(CLAMP(in, 0, 1)), teeth = nzf((int)(x * 34), 700) / 4080.0f, big = nzf((int)(x * 11) + 90, 300) / 4080.0f, fine = nzf((int)(x * 90), 90) / 4080.0f; float deep = 27 * body * (.45f + .55f * big + .5f * (teeth - .5f) + .16f * (fine - .5f)); if (deep > run * 1.5f + 2) deep = run * 1.5f + 2; if (deep > 29) deep = 29;
    const float e = y - edge; if (e > deep) return -1; if (e < 1.1f + teeth * 1.1f) return 64 + (e < .7f ? 1 : 0);
    const int X = (int)(x * 16), Y = (int)(y * 16), E = (int)(e * 16); const float v = e / deep, slope = l + r ? (er - el) / (float)(l + r) : 0;
    #define RIB(u) (nzf((u) * 3 / 2 + nzf((u) / 2 + 40, E) / 50, E / 3 + 300) + (nzf((u) * 4 + 90, E * 3 / 2 + 77) >> 1))
    const int rel = RIB(X) - RIB(X - 14), lay = (E + nzf(X / 2, 50) / 60) % 112;
    #undef RIB
    const int di = D4[(int)(y * S) & 3][(int)(x * S) & 3]; const float t = 3.1f + CLAMP(slope * 1.5f, -1.9f, 1.3f) + CLAMP(rel / 520.0f, -1.1f, 1.1f) + (lay < 14 ? .7f : lay < 30 ? -.7f : 0) - v * 1.5f + (di - 3.5f) * .05f; const int q = (int)(t + .5f); return 74 + (q < 0 ? 0 : q > 5 ? 5 : q); }
static NOINL void cliffs(uint8_t *map, int wide, int w, int h, int S, int ax, int ay) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { uint8_t *p = map + y * wide + x; if (*p >= SL_WATER) continue; const int c = cliff((ax + x + .5f) / S, (ay + y + .5f) / S, S); if (c >= 0) *p = (uint8_t)c; } }
static NOINL void shadows(uint8_t *map, int w, int h, int S, int x0, int y0) { s_lkok = 0; if (s_style == SKYS) cliffs(map, w, w, h, S, x0 * S, y0 * S); if (STYLE[s_style].surf == 2) firelit(map, w, w, h, S, x0 * S, y0 * S);      /* each plant's outline laid on the ground, away from the sun, trunk and all */
    const Light *l = &LIGHT[s_light]; const float kx = l->sx * l->len / 14.0f, ky = l->sy * l->len / 14.0f + .12f; for (int i = 0; i < s_ntree; i++) { const Tree *t = &s_tree[i]; const Leafpic *f = leaves(t, S > 1); if (!f->px) continue; const int fx = (t->x - x0) * S, fy = (t->y - y0) * S, dn = (int)(f->h * ky) + 1; if (PLANT[t->kind].far.h <= 9 || fx < -90 * S || fx > w + 30 * S || fy < -30 * S || fy > h + 4) continue;
        for (int v = 0; v <= dn; v++) { const int y = fy + v; if ((unsigned)y >= (unsigned)h) continue; const float up = v / ky; const int r = f->h - 1 - (int)up; if (r < 0) break; const int ox = fx - f->w / 2 + (int)(up * kx); int ea, eb; const uint8_t *px = leafrow(f, r, &ea, &eb); for (int q = ea * 2; q < eb * 2; q++) { const int x = t->flip & 1 ? f->w - 1 - q : q; if (px[q >> 1] >> ((q & 1) * 4) & 15 && (unsigned)(ox + x) < (unsigned)w) shade_dot(&map[y * w + ox + x]); } }
        const int rx = f->w / 4, ry = f->w / 9 + 1; for (int v = -ry; v <= ry; v++) for (int u = -rx; u <= rx; u++) if (u * u * ry * ry + v * v * rx * rx < rx * rx * ry * ry && (unsigned)(fx + u) < (unsigned)w && (unsigned)(fy + v) < (unsigned)h) shade_dot(&map[(fy + v) * w + fx + u]); }
}
#define PBAND (SROWS - 48)
static NOINL void paint_band(int top, uint8_t *out, const uint8_t *runs, int w, int h, int S, int x0, int y0, uint8_t *work) {      /* PBAND rows from top on; to be called for one band after the other, with nothing else unpacked in between */
    uint8_t *K = work, *D = K + SROWS * w, *Q = D + SROWS * w; const int M = 24, B = SROWS - 2 * M; static uint8_t row[256]; s_lkok = 0; if (!top) { drifts(); u_start(runs, S == 3 ? 2 : 1); }
    {      /* rows top-M .. top+B+M-1 sit at 0 .. SROWS-1 */
        if (top) memmove(K, K + B * w, (SROWS - B) * w); for (int r = top ? SROWS - B : 0; r < SROWS; r++) { int y = top - M + r; uint8_t *o = K + r * w; if (y < 0) continue; if (y >= h) { memcpy(o, o - w, w); continue; } if (H == &s_gh) gen_row(row, y, S, x0, y0, w); else u_row(row, w); memcpy(o, row, w); crowns_row(o, y, S, x0, y0, w); } if (!top) for (int r = M - 1; r >= 0; r--) memcpy(K + r * w, K + (r + 1) * w, w);
        memset(D, 75, SROWS * w); for (int i = 0; i < SROWS * w; i++) Q[i] = K[i];
        for (int y = 0; y < SROWS; y++) for (int x = 0; x < w; x++) { int i = y * w + x, k = K[i], d = 75, q = k;
            #define NB(c, j, s) if (c) { if (K[j] != k) { if (d > 2) { d = 2; q = K[j]; } } else if (D[j] + s < d) { d = D[j] + s; q = Q[j]; } }
            NB(x > 0, i - 1, 3) NB(y > 0, i - w, 3) NB(x > 0 && y > 0, i - w - 1, 4) NB(x < w - 1 && y > 0, i - w + 1, 4) D[i] = d; Q[i] = q; }
        for (int y = SROWS - 1; y >= 0; y--) for (int x = w - 1; x >= 0; x--) { int i = y * w + x, k = K[i], d = D[i], q = Q[i]; NB(x < w - 1, i + 1, 3) NB(y < SROWS - 1, i + w, 3) NB(x < w - 1 && y < SROWS - 1, i + w + 1, 4) NB(x > 0 && y < SROWS - 1, i + w - 1, 4) D[i] = d; Q[i] = q; }
        for (int r = M; r < M + B; r++) { int y = top + r - M; if (y >= h) break; for (int x = 0; x < w; x++) { int i = r * w + x, k = K[i], c = D[i]; float gx = 0, gy = 0; if (c < 40 || k == SAND) { const int a = 2;      /* which way the edge lies */
                #define AT(xx, yy) ({ int X_ = CLAMP(xx, 0, w - 1), j_ = (yy) * w + X_; K[j_] == k ? D[j_] : -D[j_]; })
                gx = AT(x + a, r) - AT(x - a, r); gy = AT(x, r + a) - AT(x, r - a); float l = sqrtf(gx * gx + gy * gy); if (l > .01f) { gx /= l; gy /= l; } }
            out[y * w + x] = (uint8_t)dot(k, Q[i], c, gx, gy, x + x0 * S, y + y0 * S, S); } }
    }
}
static void paint(uint8_t *out, const uint8_t *runs, int w, int h, int S, int x0, int y0, uint8_t *work) { for (int top = 0; top < h; top += PBAND) paint_band(top, out, runs, w, h, S, x0, y0, work); }
/* a dot of ground changed by magic, on both maps: 0 burnt, 1 grown into fairway */
static void magic_paint(float x, float y, int what) {
    for (int m = 0; m < 3; m++) { if ((m && !s_close) || (m == 2 && !s_lkok)) break; const int S = m == 2 ? s_lkok : m ? 3 : 1, W = m == 2 ? 162 : m ? CLOSE : 256, Hh = m == 2 ? 162 : m ? CLOSE : H->rows * 8, r = what ? (m ? S * 2 + 1 : 2) : (m ? 2 : 1), cx = (int)floorf(x * S) - (m == 2 ? s_lkx : m ? H->cx * 3 : 0), cy = (int)floorf(y * S) - (m == 2 ? s_lky : m ? H->cy * 3 : 0); uint8_t *M = m == 2 ? s_work + 16384 : m ? s_close : s_map;
        for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { const int X = cx + i, Y = cy + j; if (i * i + j * j > r * r + 1 || X < 0 || Y < 0 || X >= W || Y >= Hh) continue; uint8_t *q = &M[Y * W + X]; if (*q < SL_WATER || *q >= 224) continue; const int k = *q >> 4; if (what) { if (k != SLOT[GREEN] >> 4 && k != SLOT[OUTB] >> 4) *q = SLOT[FAIR] + 4 + ((X * 7 + Y * 3) >> 2 & 1); } else *q = (uint8_t)((k << 4) + ((X + Y) & 1 ? 10 : 0)); } }
}
