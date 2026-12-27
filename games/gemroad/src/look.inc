/* The furnishings: lettering, panels of velvet and gold, pages of the notebook, medals, buttons. Nothing here runs from RAM: it is only used for what lies over a picture. */
#include "letters.h"
#define DARK RGB(20, 8, 30)
#define PLUM RGB(84, 26, 74)
#define NIGHT RGB(30, 10, 42)
#define SEPIA RGB(86, 42, 34)
static int wide(const Face *f, const char *s) { int w = 0; for (; *s; s++) w += f->adv[(uint8_t)*s - f->from]; return w; }
/* metal: the letters shine at the top and go deep at the foot. edge: how strong the dark line round them is, 0..32 */
static void letter(const Cv *fb, const Face *f, int x, int y, uint16_t col, int metal, int edge, const char *s) {
#ifdef MOTE_HOST
    if (getenv("GEM_FIT") && (x < 0 || x + wide(f, s) > 128 || y + f->h > 131)) fprintf(stderr, "DOES NOT FIT: x %d..%d y %d..%d \"%s\"\n", x, x + wide(f, s), y, y + f->h, s);
#endif
    int h = f->h; uint16_t rows[20]; for (int j = 0; j < h; j++) rows[j] = !metal ? col : j * 2 < h ? mix(col, 0xFFFF, (h - j * 2) * 22 / h) : mix(col, RGB(190, 84, 30), (j * 2 - h) * 24 / h);
    for (int pass = 0; pass < 2; pass++) { int X = x; for (const char *p = s; *p; p++) { int c = (uint8_t)*p - f->from; if (c < 0 || c >= f->n) continue; int w = f->w[c]; const uint8_t *a = f->px + f->at[c]; int gx = X + f->x[c];
        for (int j = 0; j < h; j++) { int Y = y + j; if (Y < fb->y0 || Y >= fb->y1) { a += w; continue; } uint16_t *d = fb->p + Y * 128 + gx; for (int i = 0; i < w; i++, a++) { if ((unsigned)(gx + i) > 127) continue; if (!pass) { int e = (*a >> 4) * edge / 15; if (e) d[i] = mix(d[i], DARK, e); } else { int t = (*a & 15) * 32 / 15; if (t) d[i] = mix(d[i], rows[j], t); } } }
        X += f->adv[c]; } }
}
static void say_at(const Cv *fb, int x, int y, uint16_t col, const char *s) { letter(fb, &BODY, x, y, col, 0, 30, s); }
static void mid(const Cv *fb, int cx, int y, uint16_t col, const char *s) { say_at(fb, cx - wide(&BODY, s) / 2, y, col, s); }
static void ink(const Cv *fb, int cx, int y, uint16_t col, const char *s) { letter(fb, &BODY, cx - wide(&BODY, s) / 2, y, col, 0, 0, s); }
static void big(const Cv *fb, int cx, int y, uint16_t col, const char *s) { letter(fb, &HEAD, cx - wide(&HEAD, s) / 2, y, col, 1, 32, s); }
static char *num(char *b, int v) { char t[8]; int n = 0; char *p = b; if (v < 0) { *p++ = '-'; v = -v; } do t[n++] = (char)('0' + v % 10); while ((v /= 10) && n < 7); while (n) *p++ = t[--n]; *p = 0; return b; }
/* lines as wide as they may be; fb may be 0, only to count them */
static int para(const Cv *fb, int cx, int most, int y, int step, uint16_t col, int inked, const char *s) {
    int l = 0; while (*s) { int n = 0, sp = 0, w = 0; while (s[n]) { if (s[n] == ' ') sp = n; w += BODY.adv[(uint8_t)s[n] - 32]; if (w > most) break; n++; } if (s[n] && sp) n = sp; char b[48]; if (n > 47) n = 47; memcpy(b, s, (size_t)n); b[n] = 0; if (fb) { if (inked) ink(fb, cx, y + l * step, col, b); else mid(fb, cx, y + l * step, col, b); } l++; s += n; while (*s == ' ') s++; } return l;
}
/* "A: begin" with the button drawn as a button; both kinds may stand in one line */
static void hint(const Cv *fb, int cx, int y, uint16_t col, int inked, const char *s) {
    int w = 0; for (const char *p = s; *p; p++) { if ((*p == 'A' || *p == 'B') && p[1] == ':') { w += 13; p += 2; } else w += BODY.adv[(uint8_t)*p - 32]; }
    int x = cx - w / 2; char b[2] = { 0, 0 }; for (const char *p = s; *p; p++) { if ((*p == 'A' || *p == 'B') && p[1] == ':') { spr(fb, &mini_img, (*p == 'A' ? 24 : 25) * 11, 0, 11, 11, (float)x + 5.5f, (float)y + 5.5f, 1, 1, 32, 0, 0); x += 13; p += 2; } else { b[0] = *p; letter(fb, &BODY, x, y, col, 0, inked ? 0 : 30, b); x += BODY.adv[(uint8_t)*p - 32]; } }
}
/* pieces of ui.png */
static void ui(const Cv *fb, int fx, int fy, int w, int h, float cx, float cy, float s, int k) { if (s_game > 4) spr(fb, &ui_img, fx, fy, w, h, cx, cy, s, s, k, 0, 0); }
#define STAR_(fb, f, x, y, s) ui(fb, ((f) & 7) * 28, 0, 28, 28, x, y, s, 32)
#define NOSTAR_(fb, x, y, s) ui(fb, 0, 28, 28, 28, x, y, s, 32)
#define MEDAL_(fb, x, y, s) ui(fb, 28, 28, 27, 27, x, y, s, 32)
#define COIN_(fb, on, x, y, s) ui(fb, (on) ? 56 : 76, 28, 19, 19, x, y, s, 32)
#define TOOL_(fb, n, x, y, s, k) ui(fb, 96 + (n) * 22, 28, 21, 21, x, y, s, k)
static inline void px(const Cv *fb, int x, int y, uint16_t c) { if ((unsigned)x < 128 && y >= fb->y0 && y < fb->y1) fb->p[y * 128 + x] = c; }
/* a moulding of gold round a box: a dark line, a bright edge, a deep edge, a dark line; darker on the sides away from the light; a stud at each corner */
static void mould(const Cv *fb, int x, int y, int w, int h) {
    static const uint16_t LIT[4] = { RGB(58, 22, 20), RGB(255, 236, 160), RGB(214, 142, 50), RGB(70, 28, 26) }, DIM[4] = { RGB(58, 22, 20), RGB(222, 156, 62), RGB(134, 72, 28), RGB(48, 16, 26) };
    for (int k = 0; k < 4; k++) { for (int i = x + k; i < x + w - k; i++) { px(fb, i, y + k, LIT[k]); px(fb, i, y + h - 1 - k, DIM[k == 1 ? 2 : k == 2 ? 1 : k]); } for (int j = y + k; j < y + h - k; j++) { px(fb, x + k, j, LIT[k]); px(fb, x + w - 1 - k, j, DIM[k == 1 ? 2 : k == 2 ? 1 : k]); } }
    for (int q = 0; q < 4; q++) { int X = q & 1 ? x + w - 5 : x, Y = q & 2 ? y + h - 5 : y; static const char S[26] = "DGGGDGWLOGGLOODGOODDDGDDD"; for (int k = 0; k < 25; k++) { char c = S[k]; px(fb, X + k % 5, Y + k / 5, c == 'W' ? 0xFFFF : c == 'L' ? RGB(255, 236, 160) : c == 'G' ? RGB(236, 172, 72) : c == 'O' ? RGB(176, 100, 38) : RGB(62, 24, 24)); } }
}
static void velvet(const Cv *fb, int x, int y, int w, int h, uint16_t a, uint16_t b, int k) { for (int j = 0; j < h; j++) veil(fb, x, y + j, w, 1, mix(a, b, j * 32 / h), k); }
static void frame(const Cv *fb, int x, int y, int w, int h) { veil(fb, x + 2, y + h, w - 2, 2, DARK, 14); velvet(fb, x + 3, y + 3, w - 6, h - 6, PLUM, NIGHT, 30); mould(fb, x, y, w, h); }
/* a dark place let into a panel */
static void slot(const Cv *fb, int x, int y, int w, int h) { veil(fb, x, y, w, h, RGB(16, 4, 26), 18); rect(fb, x, y, w, 1, RGB(20, 6, 26)); rect(fb, x, y + h, w, 1, RGB(140, 62, 106)); }
/* a page of the notebook: old paper, a little uneven, darker at the edges */
static void page(const Cv *fb, int y, int h) {
    for (int j = 0; j < h; j++) { int Y = y + j; if (Y < fb->y0 || Y >= fb->y1) continue; uint16_t *d = fb->p + Y * 128; for (int x = 0; x < 128; x++) { uint32_t n = (uint32_t)x * 374761393u + (uint32_t)j * 668265263u; n = (n ^ n >> 13) * 1274126177u; int e = x < 127 - x ? x : 127 - x, r = (int)(1.7f + sn((float)x * .23f) + .7f * sn((float)x * .71f)); if (j < r) { d[x] = mix(d[x], DARK, 12); continue; } int t = (int)(n >> 29) + ((x >> 4 ^ j >> 3) & 1); if (e < 8) t += (8 - e) * 2; if (j < r + 4) t += (r + 4 - j) * 2; if (j > h - 6) t += (j - h + 6) * 2; if (t > 26) t = 26; d[x] = j == r ? RGB(255, 252, 232) : mix(RGB(250, 232, 190), RGB(168, 104, 62), t); } }
}
/* a polished button of stone in a gold rim, any size: the levels on their road */
static void orb(const Cv *fb, float x, float y, float r, uint16_t c, int on) {
    int R = (int)r + 2; for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { int X = (int)x + i, Y = (int)y + j; if ((unsigned)X > 127 || Y < fb->y0 || Y >= fb->y1) continue; float dx = (float)X + .5f - x, dy = ((float)Y + .5f - y) * 1.12f, d = sqrtf(dx * dx + dy * dy); uint16_t *p = &fb->p[Y * 128 + X];
        float sh = sqrtf((dx - 1) * (dx - 1) + (dy - 2) * (dy - 2)); if (d > r + .5f) { if (sh < r + .5f) *p = mix(*p, DARK, 15); continue; } float l = -(dx * .55f + dy * .8f) / r; uint16_t q;
        if (d > r - .5f) q = RGB(50, 20, 32); else if (d > r - 1.9f) q = on ? (l > .2f ? RGB(255, 240, 170) : l > -.35f ? RGB(232, 164, 62) : RGB(160, 88, 34)) : l > .2f ? RGB(206, 208, 226) : l > -.35f ? RGB(140, 142, 168) : RGB(88, 86, 116);
        else { uint16_t b = on ? c : RGB(92, 90, 122); q = l > .25f ? mix(b, 0xFFFF, (int)clampf((l - .25f) * 34, 0, 22)) : mix(b, RGB(30, 6, 50), (int)clampf((.25f - l) * 20, 0, 24)); } *p = d > r - .1f ? mix(*p, q, 22) : q; }
}
static void pointer(const Cv *fb, int x, int y) { static const uint8_t W[6] = { 9, 9, 7, 5, 3, 1 }; for (int j = 0; j < 6; j++) { const int w = W[j]; for (int i = -(w / 2); i <= w / 2; i++) { int e = j == 0 || i == -w / 2 || i == w / 2; px(fb, x + i, y + j, e ? RGB(70, 26, 24) : j == 1 ? RGB(255, 250, 214) : i < 0 ? RGB(255, 220, 110) : RGB(222, 146, 50)); } } }
/* a line of a menu */
static void choice(const Cv *fb, int cx, int y, int on, const char *s) { if (on) { int w = wide(&HEAD, s) / 2 + 6; velvet(fb, cx - w, y + 2, w * 2, 15, RGB(190, 60, 110), RGB(110, 26, 84), 26); rect(fb, cx - w, y + 1, w * 2, 1, RGB(255, 206, 110)); rect(fb, cx - w, y + 17, w * 2, 1, RGB(176, 100, 38)); } big(fb, cx, y, on ? RGB(255, 220, 110) : RGB(214, 186, 206), s); }
static uint8_t s_cloud[52 * 26]; static void cloud_init(void) { static const int8_t B[7][3] = { { 11, 15, 8 }, { 19, 11, 10 }, { 29, 10, 10 }, { 38, 14, 9 }, { 25, 17, 10 }, { 34, 18, 8 }, { 15, 18, 8 } }; for (int j = 0; j < 26; j++) for (int i = 0; i < 52; i++) { float a = 0; for (int q = 0; q < 7; q++) { float x = (float)(i - B[q][0]), y = (float)(j - B[q][1]) * 1.35f, r = (float)B[q][2], f = 1 - (x * x + y * y) / (r * r); if (f > 0) a += f * f * 1.1f; } s_cloud[j * 52 + i] = (uint8_t)(clampf(a, 0, 1) * 32); } }
static void cloud(const Cv *fb, int x, int y) { for (int p = 0; p < 2; p++) for (int j = 0; j < 26; j++) for (int i = 0; i < 52; i++) { int a = s_cloud[j * 52 + i], X = x + i + (p ? 0 : 7), Y = y + j + (p ? 0 : 17); if (!a || (unsigned)X > 127 || Y < fb->y0 || Y >= fb->y1) continue; uint16_t *d = &fb->p[Y * 128 + X]; *d = p ? mix(*d, j > 17 ? RGB(206, 220, 244) : 0xFFFF, a * 21 >> 5) : mix(*d, RGB(8, 20, 54), a * 9 >> 5); } }
