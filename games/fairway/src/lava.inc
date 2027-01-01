/* Lava: a liquid like the water in draw.inc, and at the same small scale, but thick and slow. Swells of hotter and cooler rock pass through it; where two sheets of ripples cross runs a net of white heat; its edge laps and glows. */
static uint16_t s_heat[32]; static int s_lva, s_lvb, s_lvc, s_lvd, s_lvf;
static void heat(void) {      /* 0..5 the skin, from its shaded side to its lit edge; 6..31 from the last red to white */
    static const struct { uint8_t at; Rgb c; } K[] = { { 0, { 16, 10, 16 } }, { 2, { 34, 24, 30 } }, { 4, { 62, 46, 48 } }, { 5, { 88, 64, 60 } }, { 6, { 96, 12, 12 } }, { 10, { 158, 26, 10 } }, { 15, { 222, 62, 10 } }, { 20, { 255, 124, 20 } }, { 24, { 255, 190, 52 } }, { 28, { 255, 236, 130 } }, { 31, { 255, 255, 232 } } };
    int k = 0; for (int i = 0; i < 32; i++) { while (i > K[k + 1].at) k++; const float t = (i - K[k].at) / (float)(K[k + 1].at - K[k].at); const Rgb a = K[k].c, b = K[k + 1].c; s_heat[i] = RGB((int)(a.r + (b.r - a.r) * t), (int)(a.g + (b.g - a.g) * t), (int)(a.b + (b.b - a.b) * t)); }
}
static int s_lvm, s_lvx, s_lvy, s_lvz;      /* it is measured on the ground, in 1/16 yards, so that it is the same lava from near and from far: how many a dot is (times 256), where the picture begins, and how near we are */
/* its light on the ground beside it, in four rings: it swells and sinks, and each swell runs outwards */
static void firelight(float t) {
    static const uint8_t K[4] = { 226, 168, 106, 52 }; static const uint8_t G_[] = { ROUGH, FAIR, GREEN, SAND, DEEP, TREE, OUTB, TEE, APRON }; for (int q = 0; q < 9; q++) { const int k = G_[q]; const Rgb g = STYLE[s_style].g[k == TREE ? ROUGH : k][1]; for (int i = 0; i < 4; i++) { const int m = (int)(K[i] * (.80f + .20f * sinf(t * 1.7f - i * 1.1f) + .08f * sinf(t * 4.3f - i))); const uint16_t a = s_pal[SLOT[k] + 5]; const int R = a >> 11, G2 = a >> 5 & 63, B = a & 31; (void)g;
            const uint16_t c = (uint16_t)((R + ((31 - R) * m >> 8)) << 11 | (G2 + ((19 - G2) * m >> 8)) << 5 | (B + ((2 - B) * m >> 8))); for (int s = 0; s < NSH; s++) { const int d = s - MIDSH; s_lin[s][SLOT[k] + 12 + i] = s_shp[s][SLOT[k] + 12 + i] = d < 0 ? tone(c, 256 + d * 14, 256 + d * 14, 256 + d * 8) : tone(c, 256 + d * 12, 256 + d * 10, 256 + d * 4); } } }
}
static void lava_step(float t) { s_lva = (int)(t * 38); s_lvb = (int)(t * 24); s_lvc = (int)(t * 30); s_lvd = (int)(t * 18); s_lvf = (int)(t * 30); firelight(t); }
static void lava_view(int S, int x, int y) { s_lvz = S; s_lvm = S ? 4096 / S : 0; s_lvx = x * 16; s_lvy = y * 16; }
static inline int nz_(const uint8_t *T, int X, int Y) { const uint8_t *a = T + (Y >> 4 & 63) * 64, *b; const int x = X >> 4 & 63; if (s_lvz < 2) return a[x]; b = T + ((Y >> 4) + 1 & 63) * 64; const int x1 = x + 1 & 63, u = X & 15, v = Y & 15, p = a[x] * (16 - u) + a[x1] * u, q = b[x] * (16 - u) + b[x1] * u; return p * (16 - v) + q * v >> 8; }
/* the glow falls off smoothly from thin seams of heat, and slow swells drag the seams out into threads that bend round each other */
static inline uint16_t lava_at(int band, int X, int Y) {
    const int w = nz_(s_noise, X - s_lvc, Y + s_lvb), r = nz_(s_ripple, X + s_lva, Y + s_lvb), a = nz_(s_noise, X + w + s_lva, Y * 2 + w * 2 + s_lvb), b = nz_(s_noise, X + (Y >> 1) - s_lvc + 336, Y * 2 + w * 2 - s_lvd + 640); int net = a - b; if (net < 0) net = -net;
    int i = s_lvz ? net < 3 ? 25 : net < 7 ? 22 : net < 44 ? 20 - (net >> 2) : 10 - (net - 44 >> 5) : 18 - (net >> 3); i += (w - 128 >> 4) + (r - 128 >> 4) + (nz_(s_noise, (X >> 2) + (s_lva >> 1), (Y >> 2) - s_lvd) - 128 >> 4);
    const int yd = s_lvz == 3 ? band * 171 >> 8 : band; i += yd < 14 ? 3 - (yd >> 1) + (yd >> 3) : -3; if (s_lvz > 1) i += 3 + (w - 128 >> 5) + (r - 128 >> 5);      /* bright shallows, deep red further out */
    const int far_ = s_lvz == 3 ? 7 : s_lvz == 2 ? 10 : 18; if (yd < far_) {      /* heavy waves that come in along the shore: a white-hot crest, broken here and there, a cooler trough before it, and a glowing slope that sinks behind */
        const int p = (yd * 15 + s_lvf + (w >> 1) + (r >> 4)) & 255, gap = nz_(s_noise, (X >> 1) + s_lvd, (Y >> 1) + 320), top = yd < 6 ? 12 : yd < 16 ? 10 : 7; i -= (i - 14) * (far_ - yd) >> 5; if (yd == 0) i = (r > 104 ? 29 : 25) - (p > 128 ? 3 : 0); else if (gap > 96 || yd < 5) { if (p < 12) { const int c = (i > 20 ? i + 5 : 15 + top) - (yd > 10 ? yd - 10 : 0); i += (c - i) * (far_ - yd > 3 ? 3 : far_ - yd) / 3; } else if (p < 84) i += (84 - p) * top >> 7; else if (p > 206) i -= p - 206 >> 3; } }
    return s_heat[i < 6 ? 6 : i > 31 ? 31 : i];
}
static inline uint16_t lava(int c, int x, int y) { return lava_at(c & 31, s_lvx + (x * s_lvm >> 8), s_lvy + (y * s_lvm >> 8)); }
/* what leaps out of it, and what rises from it. The places are those of the breakers, see find_bursts() */
static void soft(uint16_t *fb, int x, int y, uint16_t c); static void lit(uint16_t *fb, int x, int y, uint16_t c, int k); static void glow(uint16_t *fb, int cx, int cy, float r, uint16_t c, int k);
static int s_nlava;      /* the places from here on are vents in the ground */
static NOINL __attribute__((optimize("Os"))) void vent(uint16_t *fb, int cx, int cy, int S, uint32_t h) {      /* a crack that glows, and smoke that drifts away with the wind */
    const int beat = 150 + (int)(70 * sinf(s_time_v * 2 + (h & 7))); glow(fb, cx, cy, 5 * S, RGB(255, 40, 0), beat * 2 / 3); for (int i = -S; i <= S; i++) { PUT(fb, cx + i, cy + ((i + (int)(h & 1)) >> 1), s_heat[i ? 17 : 24]); }
    for (int k = 0; k < 6; k++) { const float at = s_time_v * .22f + k / 6.0f + (h & 63) / 64.0f, t = at - (int)at, r = (1 + 4.5f * t) * S, w = 6 * t * t + 1.5f * sinf(t * 5 + k); const int x = cx + (int)(w * S), y = cy - (int)((2 + 26 * t) * S), R = (int)r, on = t < .15f ? 200 : (int)(200 * (1 - t) / .85f); const uint16_t c = t < .25f ? RGB(150, 104, 88) : RGB(150, 142, 146);
        for (int v = -R; v <= R; v++) for (int u = -R; u <= R; u++) { const float q = (u * u + v * v) / (r * r + .1f); if (q < 1 && (int)(hash2(x + u + k * 9, y + v) & 255) < on * (1.2f - q)) soft(fb, x + u, y + v, u + v < 0 ? c : RGB(92, 84, 92)); } }
}
/* bubbles: gas comes up here and there. The skin rises into a dark dome, glowing round its foot and in the seams that open as it stretches; it splits, throws up a few drops and leaves a white-hot hole that closes over */
static NOINL __attribute__((optimize("Os"))) void bubbles(uint16_t *fb, int S, int gx, int gy) {
    enum { CELL = 17 }; const int x0 = (s_view.ix / S + gx) / CELL - 1, y0 = (s_view.iy / S + gy) / CELL - 1, n = 128 / S / CELL + 3, rows = H->rows * 8;
    for (int j = y0; j <= y0 + n; j++) for (int i = x0; i <= x0 + n; i++) {
        const uint32_t h = hash2(i * 7 + 3, j * 5 + 11); const float per = 3.4f + (h & 255) * .014f, at = s_time_v + (h >> 8 & 1023) * .01f; const int turn_ = (int)(at / per); const float t = at - turn_ * per; if (t > 2.5f) continue;
        const uint32_t g = hash2(i * 64 + j, turn_ + 77); if ((g & 7) < 2) continue; const int mx = i * CELL + (g >> 3 & 7) + 4, my = j * CELL + (g >> 6 & 7) + 4; if (mx < 1 || mx > 254 || my < 1 || my > rows - 2) continue; const int c = s_map[my * 256 + mx]; if (c > 63 || (c & 31) < 3) continue;
        const int cx = (mx - gx) * S - s_view.ix, cy = (my - gy) * S - s_view.iy; const float big = ((g >> 9 & 3) ? 2.0f + (g >> 11 & 15) * .06f : 3.4f + (g >> 11 & 15) * .08f) * S;
        const float up = t < 1.3f ? t / 1.3f : 1, r = big * (1 - (1 - up) * (1 - up)) + .4f, w = t - 1.3f, open = w < 0 ? 0 : w < .16f ? w / .16f : 1, shut = w < .3f ? 1 : 1 - (w - .3f) / .9f; const int R = (int)(r * 1.5f) + 1; if (shut <= 0) continue;
        for (int v = -R; v <= R; v++) for (int q = -R; q <= R; q++) {
            const int X = cx + q, Y = cy + v; if ((unsigned)X >= 128 || (unsigned)Y >= 128) continue; const float ragged = 1 + ((int)(hash2((q + 40) / S * 3 + i, (v + 40) / S * 5 + j) & 15) - 8) * .022f, d = sqrtf(q * q + v * v * 1.45f) / r * ragged; if (d > 1.5f) continue;
            if (w < 0) {      /* the dome */
                if (d > 1) { lit(fb, X, Y, RGB(255, 130, 24), (int)((1.5f - d) * 330 * up)); continue; }
                const float l = -(q + v * 1.2f) / r; int k = 9 + (int)(l * 4) + (int)(up * 3); if (d > .80f) k = 22 - (int)((1 - d) * 12) - (v < 0 ? 4 : 0); const int a = nz_(s_noise, (q * 40 / S) + i * 170, (v * 40 / S) + j * 230) - 128, seam = abs(a); if (up > .5f && d < .9f && seam < 16) k += (int)((up - .5f) * (16 - seam) * 2.2f); PUT(fb, X, Y, s_heat[k < 6 ? 6 : k > 28 ? 28 : k]); }
            else {      /* the hole it leaves: white in the middle, a torn lip round it, sinking back into the lava */
                const float hole = .35f + .65f * open; if (d < hole * shut) { lit(fb, X, Y, d < hole * shut * .6f ? RGB(255, 246, 170) : RGB(255, 170, 40), (int)(255 * shut)); } else if (d < 1.05f && w < .45f) PUT(fb, X, Y, s_heat[v > 0 ? 13 : 9]); else lit(fb, X, Y, RGB(255, 90, 10), (int)((1.5f - d) * 300 * shut)); } }
        if (w >= 0) for (int k = 0; k < 7; k++) { const uint32_t e = hash2(k + i * 9, turn_ + j); const float vx = ((int)(e & 255) - 128) * .022f, z = (4 + (e >> 8 & 127) * .035f) * w - 9 * w * w; if (z < 0) continue; const int x = cx + (int)(vx * w * big), y = cy - (int)(z * big), f = 30 - (int)(w * 15); PUT(fb, x, y, s_heat[f]); if (S > 1) { PUT(fb, x + 1, y, s_heat[f]); PUT(fb, x, y + 1, s_heat[f - 7]); PUT(fb, x + 1, y + 1, s_heat[f - 7]); } }
    }
}
static NOINL __attribute__((optimize("Os"))) void fountains(uint16_t *fb) {
    if (s_view.v == V_WHOLE) return; const int S = s_view.v == V_NEAR ? 3 : lk() ? lk() : 1, gx_ = s_view.v == V_NEAR ? H->cx : 0, gy_ = s_view.v == V_NEAR ? H->cy : 0; bubbles(fb, S, gx_, gy_);
    for (int q = 0; q < s_nburst; q++) {
        const int cx = (s_burst[q].x - gx_) * S - s_view.ix, cy = (s_burst[q].y - gy_) * S - s_view.iy; if (cx < -40 || cx > 168 || cy < -20 || cy > 190) continue; const uint32_t h = hash2(q + 60, 5);
        if (q >= s_nlava) { vent(fb, cx, cy, S, h); continue; }
        for (int k = 0; k < 7; k++) {      /* sparks carried up by the hot air */
            const float per = 2.6f + (h >> k & 7) * .3f, at = s_time_v / per + ((h >> (k * 3) & 255) / 256.0f) + k * .143f, t = at - (int)at; const uint32_t g = hash2(q * 8 + k, (int)at + 9); const int x = cx + (int)((((int)(g & 31) - 16) * .7f + sinf(s_time_v * 2.3f + k * 2 + q) * 3 * t + 8 * t * t) * S), y = cy + (int)(((int)(g >> 5 & 15) - 8) * .6f * S) - (int)(38 * t * S); const int f = (int)(256 * (1 - t) * (t < .1f ? t * 10 : 1)); lit(fb, x, y, RGB(255, 170, 60), f * 3 / 2); if (f > 90) { lit(fb, x - 1, y, RGB(255, 80, 10), f / 3); lit(fb, x + 1, y, RGB(255, 80, 10), f / 3); lit(fb, x, y + 1, RGB(255, 80, 10), f / 2); } }
        const float per = 4.2f + (h & 255) * .016f, at = s_time_v + (h >> 8 & 255) * .04f; const int n = (int)(at / per); float t = at - n * per; const uint32_t g = hash2(q, n); if ((g & 3) == 0) continue; const float big = (.30f + (g >> 2 & 63) / 230.0f) * S;
        if (t < .55f) { const float r = (1 + 6 * t) * big; glow(fb, cx, cy, r * 2.6f, RGB(255, 44, 0), (int)(260 * t)); for (int v = -(int)r; v <= r * .55f; v++) for (int u = -(int)r; u <= r; u++) if (u * u + v * v * 1.6f < r * r) PUT(fb, cx + u, cy + v, s_heat[u + v < -r * .5f ? 27 : u + v < r * .35f ? 18 : 12]); continue; }      /* a bubble swells */
        t -= .55f; if (t > 1.7f) continue; const float a = t < .15f ? 1 : 1 - (t - .15f) / 1.55f; glow(fb, cx, cy - (int)(4 * big), (10 + 8 * a) * big, RGB(255, 36, 0), (int)(150 * a));
        for (int k = 0; k < 26; k++) { const uint32_t r = hash2(k + q * 50, n); const float dl = (r >> 24) * .0022f, w = t - dl; if (w < 0) continue; const float vx = ((int)(r & 255) - 128) * .065f, up = 15 + (r >> 8 & 255) * .105f - fabsf(vx) * 1.1f, z = (up * w - 17 * w * w) * big; if (z < -1) continue; const int x = cx + (int)(vx * w * big), y = cy - (int)z, i = 30 - (int)(w * 16) - (int)(r >> 16 & 3); const uint16_t c = s_heat[i < 9 ? 9 : i]; PUT(fb, x, y, c); if (S > 1) { PUT(fb, x + 1, y, c); PUT(fb, x, y + 1, s_heat[i < 13 ? 9 : i - 4]); if (S > 2) PUT(fb, x + 1, y + 1, s_heat[i < 13 ? 9 : i - 4]); } if (z < 3 * S) lit(fb, x, cy + 1, RGB(255, 120, 20), 120); } }
}
