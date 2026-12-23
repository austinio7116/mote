/* The paint: everything that fills pixels. A canvas is the picture and the rows that may be touched, so the two cores can each paint their own strips.
 * These run from RAM: in flash they would fight the pictures for the cache. */
typedef struct { uint16_t *p; int y0, y1; } Cv;
#define SPREAD_ 0x07E0F81Fu
static inline uint32_t spread(uint16_t c) { return (c | (uint32_t)c << 16) & SPREAD_; }
static inline uint16_t mix(uint16_t a, uint16_t b, int t) { uint32_t x = spread(a), y = spread(b); x = (x + (((y - x) * (uint32_t)t) >> 5)) & SPREAD_; return (uint16_t)(x | x >> 16); }      /* t 0..32 */
static inline uint16_t scale(uint16_t c, int k) { return (uint16_t)(((c >> 11) * k >> 5) << 11 | (((c >> 5) & 63) * k >> 5) << 5 | ((c & 31) * k >> 5)); }      /* k 0..32 */
static inline uint16_t adds(uint16_t d, uint32_t b) { uint32_t s = spread(d) + b, m = s & 0x08010020u; if (m) { m -= m >> 5; s |= m | m >> 1; } s &= SPREAD_; return (uint16_t)(s | s >> 16); }      /* light on light: each colour stops at full */
static HOT(ramp) void ramp(uint32_t *t, uint16_t c) { for (int k = 0; k < 33; k++) t[k] = spread(scale(c, k)); }
static inline uint16_t texel(const MoteImage *m, int x, int y) { int i = y * m->w + x; if (m->format == 2) return m->palette[m->indices[i]]; return m->palette[(m->indices[i >> 1] >> ((i & 1) ? 0 : 4)) & 15]; }
static HOT(rect) void rect(const Cv *v, int x, int y, int w, int h, uint16_t c) { int x1 = x + w, y1 = y + h; if (x < 0) x = 0; if (x1 > 128) x1 = 128; if (y < v->y0) y = v->y0; if (y1 > v->y1) y1 = v->y1; for (; y < y1; y++) { uint16_t *d = v->p + y * 128; for (int i = x; i < x1; i++) d[i] = c; } }
static HOT(veil) void veil(const Cv *v, int x, int y, int w, int h, uint16_t c, int k) {
    int x1 = x + w, y1 = y + h; if (x < 0) x = 0; if (x1 > 128) x1 = 128; if (y < v->y0) y = v->y0; if (y1 > v->y1) y1 = v->y1; uint32_t b = spread(c);
    for (; y < y1; y++) { uint16_t *d = v->p + y * 128; for (int i = x; i < x1; i++) { uint32_t a = spread(d[i]); a = (a + (((b - a) * (uint32_t)k) >> 5)) & SPREAD_; d[i] = (uint16_t)(a | a >> 16); } }
}
static inline void glowp(const Cv *v, int x, int y, uint16_t c, int k) { if ((unsigned)x < 128 && y >= v->y0 && y < v->y1 && k > 0) { uint16_t *d = &v->p[y * 128 + x]; *d = adds(*d, spread(scale(c, k > 32 ? 32 : k))); } }
/* any piece of a picture, stretched about its middle. top: nothing is drawn above this line */
static HOT(spr) void spr(const Cv *v, const MoteImage *m, int fx, int fy, int w, int h, float cx, float cy, float sx, float sy, int k, int lit, int top) {
    float dw = (float)w * sx, dh = (float)h * sy; if (dw < 1 || dh < 1 || k <= 0) return; int x0 = (int)__builtin_roundf(cx - dw * .5f), y0 = (int)__builtin_roundf(cy - dh * .5f), W = (int)__builtin_roundf(dw), H = (int)__builtin_roundf(dh); if (W < 1 || H < 1) return;
    if (top < v->y0) top = v->y0; int j0 = y0 < top ? top - y0 : 0, j1 = y0 + H > v->y1 ? v->y1 - y0 : H, i0 = x0 < 0 ? -x0 : 0, i1 = x0 + W > 128 ? 128 - x0 : W; if (j0 >= j1 || i0 >= i1) return;
    int ux = (w << 16) / W, uy = (h << 16) / H, key = m->opaque ? -1 : m->key; const uint16_t *pal = m->palette;
    for (int j = j0; j < j1; j++) {
        const uint8_t *s = m->indices + (fy + ((j * uy + uy / 2) >> 16)) * m->w + fx; uint16_t *d = v->p + (y0 + j) * 128 + x0;
        if (W == w && k >= 32 && !lit) { for (int i = i0; i < i1; i++) { int p = pal[s[i]]; if (p != key) d[i] = (uint16_t)p; } continue; }
        int u = i0 * ux + ux / 2; for (int i = i0; i < i1; i++, u += ux) { int p = pal[s[u >> 16]]; if (p == key) continue; if (lit) p = mix((uint16_t)p, 0xFFFF, lit); d[i] = k >= 32 ? (uint16_t)p : mix(d[i], (uint16_t)p, k); }
    }
}
static HOT(disc) void disc(const Cv *v, float cx, float cy, float r, uint16_t c, int k) {
    int x0 = (int)cx, y0 = (int)cy, R = (int)r + 1; if (k <= 0 || y0 + R < v->y0 || y0 - R >= v->y1 || x0 + R < 0 || x0 - R > 127) return; float q = 1.0f / (r * r + .01f), fk = (float)k; uint32_t t[33]; ramp(t, c);
    int j0 = y0 - R < v->y0 ? v->y0 - y0 : -R, j1 = y0 + R >= v->y1 ? v->y1 - 1 - y0 : R;
    for (int j = j0; j <= j1; j++) { float e = 1 - (float)(j * j) * q; uint16_t *d = v->p + (y0 + j) * 128 + x0; for (int i = 0; i <= R; i++) { float f = e - (float)(i * i) * q; if (f <= 0) break; int a = (int)(fk * f * f); if (a <= 0) break; if (a > 32) a = 32; if ((unsigned)(x0 + i) < 128) d[i] = adds(d[i], t[a]); if (i && (unsigned)(x0 - i) < 128) d[-i] = adds(d[-i], t[a]); } }
}
static HOT(ringd) void ringd(const Cv *v, float cx, float cy, float r, float w, uint16_t c, int k) {
    if (r <= 0 || k <= 0) return; int R = (int)(r + w) + 1, x0 = (int)cx, y0 = (int)cy; if (y0 + R < v->y0 || y0 - R >= v->y1 || x0 + R < 0 || x0 - R > 127) return; float a = r - w; a = a > 0 ? a * a : 0; float b = (r + w) * (r + w), iw = 1 / w, fk = (float)k; uint32_t t[33]; ramp(t, c);
    int j0 = y0 - R < v->y0 ? v->y0 - y0 : -R, j1 = y0 + R >= v->y1 ? v->y1 - 1 - y0 : R;
    for (int j = j0; j <= j1; j++) { float jj = (float)(j * j); if (jj > b) continue; int i = jj < a ? (int)__builtin_sqrtf(a - jj) : 0; uint16_t *d = v->p + (y0 + j) * 128 + x0; for (; i <= R; i++) { float q = jj + (float)(i * i); if (q < a) continue; if (q > b) break; int e = (int)((1 - __builtin_fabsf(__builtin_sqrtf(q) - r) * iw) * fk); if (e <= 0) continue; if (e > 32) e = 32; if ((unsigned)(x0 + i) < 128) d[i] = adds(d[i], t[e]); if (i && (unsigned)(x0 - i) < 128) d[-i] = adds(d[-i], t[e]); } }
}
/* the steps of 0..n at which a + s * i lies between lo and hi */
static inline void within(float a, float s, float lo, float hi, int *i0, int *i1) { if (s < 1e-4f && s > -1e-4f) { if (a < lo || a > hi) *i1 = 0; return; } float p = (lo - a) / s, q = (hi - a) / s; if (p > q) { float z = p; p = q; q = z; } if (p > 1e4f || q < -1e4f) { *i1 = 0; return; } if (p > (float)*i0) *i0 = (int)p; if (q + 2 < (float)*i1) *i1 = q + 2 < 0 ? 0 : (int)(q + 2); }
static HOT(beam) void beam(const Cv *v, float x0, float y0, float x1, float y1, float w, uint16_t c, int k) {
    if (k <= 0) return; float dx = x1 - x0, dy = y1 - y0, ax = __builtin_fabsf(dx), ay = __builtin_fabsf(dy); int st = ay > ax, n = (int)(st ? ay : ax) + 1, W = (int)w + 1; if (n > 400) return; float cs = (st ? ay : ax) / (__builtin_sqrtf(dx * dx + dy * dy) + .001f), in = 1.0f / (float)n; dx *= in; dy *= in;
    int i0 = 0, i1 = n; within(x0, dx, (float)(-W - 1), (float)(128 + W), &i0, &i1); within(y0, dy, (float)(v->y0 - W - 1), (float)(v->y1 + W), &i0, &i1); if (i0 >= i1) return;
    uint32_t t[33], t2[33]; ramp(t, c); ramp(t2, mix(c, 0xFFFF, 18)); float iw = 1 / w, core = w * .3f, fk = (float)k;
    for (int i = i0; i < i1; i++) {
        float x = x0 + dx * (float)i, y = y0 + dy * (float)i; int xi = (int)__builtin_floorf(x), yi = (int)__builtin_floorf(y), at = st ? xi : yi, lo = -W, hi = W; float b = st ? (float)xi - x : (float)yi - y;
        if (st) { if (yi < v->y0 || yi >= v->y1) continue; if (at + lo < 0) lo = -at; if (at + hi > 127) hi = 127 - at; } else { if ((unsigned)xi > 127) continue; if (at + lo < v->y0) lo = v->y0 - at; if (at + hi >= v->y1) hi = v->y1 - 1 - at; }
        uint16_t *d = v->p + (st ? yi * 128 + xi + lo : (yi + lo) * 128 + xi); int step = st ? 1 : 128;
        for (int o = lo; o <= hi; o++, d += step) { float q = __builtin_fabsf(b + (float)o) * cs; if (q >= w) continue; int e = (int)((1 - q * iw) * fk); if (e <= 0) continue; if (e > 32) e = 32; *d = adds(*d, q < core ? t2[e] : t[e]); }
    }
}
static HOT(star4) void star4(const Cv *v, float x, float y, float r, uint16_t c, int k) { int X = (int)x, Y = (int)y, R = (int)r; if (Y + R < v->y0 || Y - R >= v->y1) return; for (int i = 0; i <= R; i++) { int q = (int)((float)k * (1 - (float)i / (r + 1))); glowp(v, X + i, Y, c, q); glowp(v, X - i, Y, c, q); glowp(v, X, Y + i, c, q); glowp(v, X, Y - i, c, q); } }
/* sines from a table, and the angle of a point: quick, and near enough for light */
static float s_wave[257];
static void wave_init(void) { double a = 0, b = 1; for (int i = 0; i < 257; i++) { s_wave[i] = (float)a; double t = a * 0.99969881869620425 + b * 0.024541228522912288; b = b * 0.99969881869620425 - a * 0.024541228522912288; a = t; } }
static inline float sn(float x) { x *= 40.743665431525f; float f = __builtin_floorf(x); int i = (int)f & 255; return s_wave[i] + (s_wave[i + 1] - s_wave[i]) * (x - f); }
static inline float cs_(float x) { return sn(x + 1.57079633f); }
static inline float angle(float y, float x) { float ax = __builtin_fabsf(x), ay = __builtin_fabsf(y), m = ax > ay ? ax : ay; if (m < 1e-6f) return 0; float a = (ax < ay ? ax : ay) / m, s = a * a, r = ((-.0464964749f * s + .15931422f) * s - .327622764f) * s * a + a; if (ay > ax) r = 1.57079637f - r; if (x < 0) r = 3.14159274f - r; return y < 0 ? -r : r; }
/* a wash of light behind something precious */
static HOT(rays) void rays(const Cv *v, float cx, float cy, float t, uint16_t c, int k, float r) {
    float q = 1 / (r * r), fk = (float)k; uint32_t tb[33]; ramp(tb, c);
    for (int y = v->y0 & ~1; y < v->y1; y += 2) for (int x = 0; x < 128; x += 2) { float dx = (float)x - cx, dy = (float)y - cy, d = dx * dx + dy * dy; if (d * q > 1) continue; float a = angle(dy, dx) * 6 + t, b = sn(a) + .5f * sn(a * 1.7f - t * 2.1f); if (b <= 0) continue; int e = (int)(b * fk * (1 - d * q)); if (e <= 0) continue; if (e > 32) e = 32; uint16_t *p = v->p + y * 128 + x; p[0] = adds(p[0], tb[e]); p[1] = adds(p[1], tb[e]); p[128] = adds(p[128], tb[e]); p[129] = adds(p[129], tb[e]); }
}
