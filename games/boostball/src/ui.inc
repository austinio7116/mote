/* Boostball: the look of every screen: slanted plates, the name and the big words, all with soft edges. Included by game.c. */
#include "logo.h"
#include "logo_a.h"
#include "words.h"
#include "words_a.h"
#define C_WHITE MOTE_RGB565(244, 247, 252)
#define C_AMBER MOTE_RGB565(255, 206, 84)
#define C_DIM   MOTE_RGB565(158, 174, 212)
#define C_GOOD  MOTE_RGB565(124, 238, 140)
#define C_BAD   MOTE_RGB565(255, 128, 104)
static uint16_t mix565(uint16_t a, uint16_t b, int t256) {
    int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31; int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)(((ar + (((br - ar) * t256) >> 8)) << 11) | ((ag + (((bg - ag) * t256) >> 8)) << 5) | (ab + (((bb - ab) * t256) >> 8)));
}
/* a picture with soft edges; al 0..256 */
static void art(uint16_t *fb, const MoteImage *im, const MoteImage *a, int sx, int sy, int w, int h, int x, int y, int al) {
    for (int j = 0; j < h; j++) { if (y + j < 0 || y + j > 127) continue; for (int i = 0; i < w; i++) { if (x + i < 0 || x + i > 127) continue; const int k = mote_img_texel(a, sx + i, sy + j) >> 7 & 15; if (!k) continue; uint16_t *o = fb + (y + j) * 128 + x + i; *o = mix565(*o, mote_img_texel(im, sx + i, sy + j), k * al * 17 / 255 * 256 / 256); } }
}
/* the same, any size, about its middle */
static void art_big(uint16_t *fb, const MoteImage *im, const MoteImage *a, int sx, int sy, int w, int h, float cx, float cy, float sc) {
    const float k = 1 / sc; const int x0 = (int)(cx - w * sc * .5f), y0 = (int)(cy - h * sc * .5f), W = (int)(w * sc), H = (int)(h * sc);
    for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) { const int x = x0 + i, y = y0 + j; if ((x | y) & ~127) continue; const int u = sx + (int)((i + .5f) * k), v = sy + (int)((j + .5f) * k), q = mote_img_texel(a, u, v) >> 7 & 15; if (q) fb[y * 128 + x] = mix565(fb[y * 128 + x], mote_img_texel(im, u, v), q * 256 / 15); }
}
/* a slanted plate, colour running from c0 to c1, soft at both ends; al 0..256 */
static void plate(uint16_t *fb, int x, int y, int w, int h, int slant, uint16_t c0, uint16_t c1, int al) {
    for (int j = 0; j < h; j++) {
        if (y + j < 0 || y + j > 127) continue; const int off = slant * (h - 1 - j) * 16 / (h > 1 ? h - 1 : 1), x0 = x + (off >> 4), fr = off & 15;
        for (int i = 0; i <= w; i++) { const int q = x0 + i; if (q < 0 || q > 127) continue; int a = al; if (i == 0) a = al * (16 - fr) >> 4; if (i == w) a = al * fr >> 4; if (!a) continue; uint16_t c = c0 == c1 ? c0 : mix565(c0, c1, i * 256 / w); if (j == 0) c = mix565(c, 0xFFFF, 60); if (j == h - 1) c = mix565(c, 0, 50); fb[(y + j) * 128 + q] = mix565(fb[(y + j) * 128 + q], c, a); }
    }
}
static void shade_rect(uint16_t *fb, int x, int y, int w, int h, int keep256) { for (int j = y < 0 ? 0 : y; j < y + h && j < 128; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < 128; i++) fb[j * 128 + i] = mix565(MOTE_RGB565(8, 12, 32), fb[j * 128 + i], keep256); }
#define P_DARK MOTE_RGB565(12, 18, 46), MOTE_RGB565(20, 30, 70)
#define P_SEL  MOTE_RGB565(255, 104, 20), MOTE_RGB565(255, 176, 40)
static void words_c(uint16_t *fb, const MoteFont *f, int x, int y, uint16_t col, const char *t) { mote_ftextc(mote, fb, f, x + 1, y + 1, MOTE_RGB565(8, 10, 26), t); mote_ftextc(mote, fb, f, x, y, col, t); }

/* one menu list: label on the left, optional value centred at vx */
static void menu_rows(uint16_t *fb, int y0, int step, int n, int scroll, int vis, const char *const *labels, const char *const *vals, int vx) {
    for (int r = scroll; r < n && r < scroll + vis; r++) {
        const int y = y0 + (r - scroll) * step, sel = r == g_sel; plate(fb, sel ? 3 : 5, y - 1, sel ? 118 : 114, step - 1, 3, sel ? MOTE_RGB565(255, 104, 20) : MOTE_RGB565(12, 18, 46), sel ? MOTE_RGB565(255, 168, 36) : MOTE_RGB565(20, 30, 70), sel ? 256 : 184);
        const int ty = y - 1 + (step - 1 - 11) / 2;
        if (vals && vals[r]) { mote_ftext(mote, fb, g_fmed, labels[r], 10, ty, sel ? 0xFFFF : C_DIM); mote_ftextc(mote, fb, g_fmed, vx, ty, sel ? 0xFFFF : C_WHITE, vals[r]); if (sel) for (int k = 0; k < 4; k++) for (int s = -1; s <= 1; s += 2) mote->draw_line(fb, vx + s * (31 - k) - (s < 0), y + (step - 3) / 2 - k, vx + s * (31 - k) - (s < 0), y + (step - 3) / 2 + k, 0xFFFF, 0, 128); }
        else mote_ftextc(mote, fb, g_fmed, 64, ty, sel ? 0xFFFF : C_WHITE, labels[r]);
    }
    if (n > vis) { const int h = step * vis - 2, k = h * vis / n; shade_rect(fb, 125, y0 - 1, 2, h, 90); mote->draw_rect(fb, 125, y0 - 1 + (h - k) * scroll / (n - vis), 2, k, C_AMBER, 1, 0, 128); }
}
static void screen_title(uint16_t *fb, const char *t) { plate(fb, -4, 2, 112, 17, 5, MOTE_RGB565(20, 60, 190), MOTE_RGB565(60, 150, 255), 236); plate(fb, 105, 2, 30, 17, 5, MOTE_RGB565(255, 104, 20), MOTE_RGB565(255, 176, 40), 236); mote_ftext(mote, fb, g_fbig, t, 7, 3, MOTE_RGB565(8, 20, 70)); mote_ftext(mote, fb, g_fbig, t, 6, 2, 0xFFFF); }
