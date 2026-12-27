/* Small tools: letters, boxes, numbers, and the unpacker of the pictures (the other half is tight() in fairway/design/coder.py). */
#include "hudfont.h"
#define C(r, g, b) MOTE_RGB565(r, g, b)
#define WHITE C(246, 248, 252)
#define INK C(14, 22, 38)
#define PALE C(168, 190, 214)
#define GOLD C(255, 214, 96)
#define WARM C(255, 140, 90)
#define LEAF C(140, 226, 120)
#define PUT(fb, x, y, c) do { if ((unsigned)(x) < 128 && (unsigned)(y) < 128) (fb)[(y) * 128 + (x)] = (c); } while (0)
static uint16_t mix(uint16_t a, uint16_t c, float t) { int r = (a >> 11) + (int)(((c >> 11) - (a >> 11)) * t), g = (a >> 5 & 63) + (int)(((c >> 5 & 63) - (a >> 5 & 63)) * t), l = (a & 31) + (int)(((c & 31) - (a & 31)) * t); return (uint16_t)(r << 11 | g << 5 | l); }
static inline uint16_t half(uint16_t a, uint16_t b_) { return (uint16_t)(((a & 0xF7DE) >> 1) + ((b_ & 0xF7DE) >> 1)); }
static void box(uint16_t *fb, int x, int y, int w, int h, uint16_t c) { mote->draw_rect(fb, x, y, w, h, c, 1, 0, 128); }
static void veil(uint16_t *fb, int x, int y, int w, int h) { for (int j = y < 0 ? 0 : y; j < y + h && j < 128; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < 128; i++) { uint16_t c = fb[j * 128 + i]; fb[j * 128 + i] = half((c & 0xF7DE) >> 1, C(10, 20, 38)); } }
static void dark(uint16_t *fb, int x, int y, int w, int h) { veil(fb, x, y, w, h); veil(fb, x, y, w, h); }
static void frame(uint16_t *fb, int x, int y, int w, int h, uint16_t c) { box(fb, x, y, w, 1, c); box(fb, x, y + h - 1, w, 1, c); box(fb, x, y, 1, h, c); box(fb, x + w - 1, y, 1, h, c); }
static uint8_t s_gl[64][6], s_glw[64];
static void letters(void) { for (int c = 0; c < 64; c++) { int w = 0; for (int j = 0; j < 6; j++) { s_gl[c][j] = 0; for (int i = 0; i < 4; i++) if (mote_img_texel(&hudfont_img, c * 4 + i, 18 + j) != hudfont_img.key) { s_gl[c][j] |= 1 << i; if (i + 1 > w) w = i + 1; } } s_glw[c] = c ? w : 2; } static const uint8_t DOLLAR[6] = { 2, 7, 3, 6, 7, 2 }; memcpy(s_gl[4], DOLLAR, 6); s_glw[4] = 3; }
static int small_w(const char *s) { int w = 0; for (; *s; s++) w += s_glw[(*s - 32) & 63] + 1; return w ? w - 1 : 0; }
static int small(uint16_t *fb, const char *s, int x, int y, uint16_t c) { for (; *s; s++) { int g = (*s - 32) & 63; for (int j = 0; j < 6; j++) for (int i = 0; i < 4; i++) if (s_gl[g][j] >> i & 1) { PUT(fb, x + i + 1, y + j + 1, INK); PUT(fb, x + i, y + j, c); } x += s_glw[g] + 1; } return x; }
static void fits(const char *s, int w) { (void)s; (void)w; if (w > 126) LOGF("WIDE %d %s\n", w, s); }
static void smid(uint16_t *fb, const char *s, int x, int y, uint16_t c) { int w = small_w(s); fits(s, w); small(fb, s, x - w / 2, y, c); }
static void sright(uint16_t *fb, const char *s, int x, int y, uint16_t c) { small(fb, s, x - small_w(s), y, c); }
static int big_w(const char *s, int f) { const MoteFont *F = mote->ui_font(f); int w = 0; for (; *s; s++) w += F->glyphs[*s - F->first].adv; return w; }
static int big(uint16_t *fb, const char *s, int x, int y, uint16_t c, int f) { const MoteFont *F = mote->ui_font(f); mote->text_font(fb, F, s, x + 1, y + 1, INK); return mote->text_font(fb, F, s, x, y, c); }
static void mid(uint16_t *fb, const char *s, int y, uint16_t c, int f) { int w = big_w(s, f); fits(s, w); big(fb, s, 64 - w / 2, y, c, f); }
static char *add(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *num(char *p, int v) { char t[12]; int n = 0; if (v < 0) { *p++ = '-'; v = -v; } do t[n++] = (char)('0' + v % 10); while (v /= 10); while (n) *p++ = t[--n]; *p = 0; return p; }
static uint32_t mixup(uint32_t h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ h >> 16; }
static struct { const uint8_t *p; uint32_t range, code; } U; static uint16_t u_l[32], u_u[32], u_t[256];
static const uint16_t RATE_[16] = { 32768, 21845, 16384, 13107, 10923, 9362, 8192, 7282, 6554, 5958, 5461, 5041, 4096, 3277, 2731, 2048 };
static inline int u_bit(uint16_t *c) {
    const uint32_t m = (U.range >> 12) * (*c >> 4); int b_; if (U.code < m) { U.range = m; b_ = 0; } else { U.code -= m; U.range -= m; b_ = 1; } while (U.range < 1u << 24) { U.range <<= 8; U.code = U.code << 8 | *U.p++; }
    const int n = *c & 15; int p = *c >> 4; p += b_ ? -((p * RATE_[n]) >> 16) : ((4096 - p) * RATE_[n]) >> 16; if (p < 24) p = 24; if (p > 4072) p = 4072; *c = (uint16_t)(p << 4 | (n < 15 ? n + 1 : 15)); return b_; }
static NOINL void unpack_tight(const uint8_t *p, uint8_t *o, int w, int h, int bits) {
    U.p = p; U.range = 0xFFFFFFFFu; U.code = 0; for (int i = 0; i < 4; i++) U.code = U.code << 8 | *U.p++; for (int i = 0; i < 32; i++) u_l[i] = u_u[i] = 2048 << 4; for (int i = 0; i < 256; i++) u_t[i] = 2048 << 4;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        uint8_t *a = o + y * w + x; const int l = x ? a[-1] : 0, u = y ? a[-w] : 0, q = x && y ? a[-w - 1] : 0, k = (l == u) | (l == q) << 1 | (u == q) << 2 | (u == (y && x + 1 < w ? a[1 - w] : 0)) << 3 | (l == (x > 1 ? a[-2] : 0)) << 4;
        if (!u_bit(&u_l[k])) { *a = (uint8_t)l; continue; } if (u != l && !u_bit(&u_u[k])) { *a = (uint8_t)u; continue; }
        int n = 1; const int g = bits == 4 ? l * 16 : 0; for (int b_ = 0; b_ < bits; b_++) n = n * 2 + u_bit(&u_t[g + n]); *a = (uint8_t)(n - (1 << bits)); } }
