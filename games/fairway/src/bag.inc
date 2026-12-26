/* The golf bag: the page of the right trigger that shows how far each club goes, and the page of the golfer where the clubs are chosen. */
#include "bagart.h"
static float s_kx[NCLUB], s_ky[NCLUB]; static uint8_t s_kn[3], s_kl[3][NCLUB];      /* the places on the screen, in three rows: woods and hybrids; irons; wedges and the putter */
static uint16_t s_kat[NBAG];
/* The pictures, unpacked, two dots a byte. They share the place of the cards of Rogue Links (s_thc), which are never on the screen with them */
#define KPIX (&s_thc[0][0])
_Static_assert(BAGRAM <= sizeof s_thc, "the bag");
static void kit_unpack(void) { if (s_kon) return; s_kon = 1; memset(s_thof, 0, sizeof s_thof); int n = 0; for (int i = 0; i < NBAG; i++) { const uint8_t *q = BAGART + BAGAT[i]; const int m = q[2] * q[3]; s_kat[i] = (uint16_t)n; unpack_tight(q + 36, s_tmp, q[2], q[3], 4); if (m < (int)sizeof s_tmp) s_tmp[m] = 0; for (int k = 0; k < m; k += 2) KPIX[n++] = (uint8_t)(s_tmp[k] | s_tmp[k + 1] << 4); } }
static int kit_row(int c) { const int k = CLUB[c].kind; return k == C_IRON ? 1 : k == C_WEDGE || k == C_PUTTER ? 2 : 0; }
static void kit_lay(int all) { static const struct { float x, y, dx, dy, most; } ROW[3] = { { 62, 21, 13, .75f, 30 }, { 19, 53, 12, .16f, 56 }, { 25, 79, 17, .16f, 50 } }; memset(s_kn, 0, sizeof s_kn);
    for (int c = 0; c < NCLUB; c++) if (all || s_bag >> c & 1) { const int r = kit_row(c); s_kl[r][s_kn[r]++] = (uint8_t)c; }
    for (int r = 0; r < 3; r++) { float d = s_kn[r] > 1 ? ROW[r].most / (s_kn[r] - 1) : 0; if (d > ROW[r].dx) d = ROW[r].dx; for (int i = 0; i < s_kn[r]; i++) { const int c = s_kl[r][i]; s_kx[c] = ROW[r].x + i * d - (c == s_kc) * 5; s_ky[c] = ROW[r].y + i * d * ROW[r].dy - (c == s_kc) * 5; } } }
static void kit_move(int all, int dx, int dy) { if (!dx && !dy) return; kit_lay(all); int r = kit_row(s_kc), i = 0; while (i < s_kn[r] - 1 && s_kl[r][i] != s_kc) i++;
    if (dx) { i += dx; while (i < 0 || i >= s_kn[r]) { r = (r + (i < 0 ? 2 : 1)) % 3; if (s_kn[r]) i = i < 0 ? s_kn[r] - 1 : 0; } } else { const int was = s_kn[r]; do r = (r + dy + 3) % 3; while (!s_kn[r]); i = was > 1 ? (i * (s_kn[r] - 1) + (was - 1) / 2) / (was - 1) : 0; } s_kc = s_kl[r][i]; sfx(S_TICK, 1); }
static int kit_count(void) { return __builtin_popcount(s_bag); }
static void kit_toggle(void) {      /* a club goes in or comes out; the putter and one wedge always stay */
    const uint32_t b = s_bag ^ B_(s_kc); if (s_kc == PUTTER || !(b & WEDGES) || __builtin_popcount(b) > 14) { s_kshut = s_time + 1.6f; sfx(S_TICK, .5f); return; } s_kshut = 0; set_bag(b); s_sv.bag = b; sfx(S_SET, 1); }
static int kit_pic(int c) { const int k = CLUB[c].kind; return k == C_WOOD ? c != 0 : k == C_HYBRID ? 2 : k + 1; }
static inline int kdot(const uint8_t *p, int n) { return p[n >> 1] >> (n & 1) * 4 & 15; }
static void kit_put(uint16_t *fb, int i, int x, int y, int ghost, int rim) {      /* one of the pictures; ghost: a club that stays at home; rim: a line round it */
    const uint8_t *q = BAGART + BAGAT[i], *p = KPIX + s_kat[i]; const int w = q[2], h = q[3]; for (int j = -1; j <= h + 1; j++) for (int k = -1; k <= w + 1; k++) { const int X = x + k, Y = y + j; if ((unsigned)X >= 128 || (unsigned)Y >= 108) continue;
#define DOT(a, b) ((unsigned)(a) < (unsigned)w && (unsigned)(b) < (unsigned)h && kdot(p, (b) * w + (a)))
        if (DOT(k, j)) { const int v = kdot(p, j * w + k) - 1; const uint16_t c = (uint16_t)(q[6 + v * 2] | q[7 + v * 2] << 8); fb[Y * 128 + X] = ghost ? blend(c, fb[Y * 128 + X], 19) : c; } else if (rim && (DOT(k - 1, j) || DOT(k + 1, j) || DOT(k, j - 1) || DOT(k, j + 1))) fb[Y * 128 + X] = ghost ? WHITE : GOLD; else if (i < 6 && !ghost && (DOT(k - 1, j - 1) || DOT(k - 1, j - 2) || DOT(k, j - 1))) fb[Y * 128 + X] = blend(fb[Y * 128 + X], RGB(12, 14, 30), 18); } }
static void kit_shaft(uint16_t *fb, int c) {      /* on from the neck, all at one angle, down into the bag */
    static const uint16_t C[2][3] = { { RGB(92, 96, 120), RGB(44, 46, 70), RGB(18, 18, 34) }, { RGB(150, 164, 192), RGB(88, 98, 128), RGB(34, 38, 62) } }; const uint8_t *q = BAGART + BAGAT[kit_pic(c)]; const float x0 = (int)s_kx[c] + q[4] - 65.5f; const int y0 = (int)s_ky[c] + q[5] - 66;
    const int row = kit_row(c); static const int8_t TO[3] = { -14, 10, 60 };      /* each row has a part of the bag for itself, and goes out of sight behind the wall in front of it. in: how far towards us in the opening */
    for (int t = 0; t < 100; t++) { const int X = (int)(x0 + t / 1.2f), Y = y0 + t; const float in = (Y - BAGY + (X + 1 - BAGX) * .675f) * 1.7f - TO[row]; if (in > 0 || Y > 107) break; for (int i = 0; i < 3; i++) if ((unsigned)(X + i) < 128) fb[Y * 128 + X + i] = in > -14 ? blend(C[row > 0][i], RGB(16, 18, 34), (int)(in + 14) * 2) : C[row > 0][i]; } }
static void kit_head(uint16_t *fb, int c, int sel) {
    const int i = kit_pic(c), x = (int)s_kx[c], y = (int)s_ky[c], g = !(s_bag >> c & 1), k = CLUB[c].kind; const uint8_t *q = BAGART + BAGAT[i]; kit_put(fb, i, x + q[0] - 64, y + q[1] - 64, g, sel); if (!c || c == PUTTER) return;
    const int n = (CLUB[c].tag[0] - 32) & 63, lx = x - (k == C_IRON ? 14 : k == C_WEDGE ? 10 : k == C_WOOD ? 3 : 4), ly = y - (k < C_IRON ? 2 : k == C_IRON ? 1 : -3); for (int j = 0; j < 6; j++) for (int m = 0; m < 4; m++) if (s_gl[n][j] >> m & 1) PUT(fb, lx + m, ly + j, k < C_IRON ? WHITE : RGB(20, 24, 48)); }      /* the number on it */
static void kit_sky(uint16_t *fb) {      /* the course behind, out of focus, with the sun going down */
    for (int y = 10; y < 108; y++) { const int t = y < 64 ? (y - 10) * 32 / 54 : (y - 64) * 32 / 44; const uint16_t c = y < 64 ? blend(RGB(150, 94, 44), RGB(74, 62, 36), t) : blend(RGB(104, 134, 54), RGB(50, 94, 40), t); for (int x = 0; x < 128; x++) fb[y * 128 + x] = c; }
    static const uint16_t L[4] = { RGB(255, 190, 80), RGB(255, 214, 120), RGB(236, 146, 50), RGB(58, 54, 30) }; uint32_t s = 7; for (int i = 0; i < 64; i++) { s = mixup(s + 1); const int r = i == 63 ? 9 : 3 + (s & 7), x = i == 63 ? 112 : s >> 4 & 127, y = i == 63 ? 25 : 8 + (s >> 12 & 63) * (s >> 20 & 63) / 78, a = i == 63 ? 26 : 9; const uint16_t c = i == 63 ? RGB(255, 236, 190) : L[s >> 28 & 3];
        for (int j = -r; j <= r; j++) for (int k = -r; k <= r; k++) if (k * k + j * j <= r * r + r / 2 && y + j > 9 && y + j < 64 && (unsigned)(x + k) < 128) { uint16_t *o = &fb[(y + j) * 128 + x + k]; *o = blend(*o, c, k * k + j * j > (r - 1) * (r - 1) ? a + 3 : a); } } }
static void kit_draw(uint16_t *fb, int all, int num_) {      /* all: with the picked club even if it stays at home; num_: how far it goes */
    char t[24]; kit_unpack(); kit_lay(all); for (int j = 0; j < 128; j++) if (j < 10 || j > 107) for (int i = 0; i < 128; i++) fb[j * 128 + i] = RGB(18, 34, 48); kit_sky(fb); for (int i = 6; i < NBAG; i++) { const uint8_t *q = BAGART + BAGAT[i]; kit_put(fb, i, q[0], q[1], 0, 0); }
    for (int pass = 0; pass < 2; pass++) for (int r = 0; r < 3; r++) for (int i = 0; i < s_kn[r]; i++) { const int c = s_kl[r][i]; if (!(s_bag >> c & 1)) continue; if (!pass) kit_shaft(fb, c); else if (c != s_kc) kit_head(fb, c, 0); } if (all || s_bag >> s_kc & 1) kit_head(fb, s_kc, 1);
    smid(fb, CLUB[s_kc].name, 22, 13, GOLD); if (num_) { num(t, num_); big(fb, t, 22 - big_w(t, MOTE_FONT_LARGE) / 2, 18, WHITE, MOTE_FONT_LARGE); smid(fb, s_kc == PUTTER ? "FEET" : "YARDS", 22, 33, WHITE); } }
static int kit_kc_far(void) { return s_kc == PUTTER ? PUTTFT[4] : s_nfar > s_kc ? s_far[s_kc] : 0; }
static void clubs_page(uint16_t *fb) {
    const int all = s_nfar >= PUTTER, near = all && s_pdist < s_far[s_low] * .7f, best = all && !near ? club_best() : -1; char t[40], *p; kit_draw(fb, 0, kit_kc_far()); smid(fb, "YOUR GOLF BAG", 64, 2, GOLD); p = add(t, "FLAG "); p = num(p, (int)(s_pdist + .5f)); p = add(p, " Y"); if (near) add(p, "   PLAY A CHIP"); else if (best >= 0) { p = add(p, "   BEST: "); add(p, CLUB[best].name); }
    smid(fb, t, 64, 110, s_kc == best ? GOLD : WHITE); foot(fb, club_ok(s_kc) ? "A: USE THIS CLUB  RB: MORE" : s_kc ? "ONLY NEAR THE GREEN" : "ONLY FROM A TEE"); }
static void kit_page(uint16_t *fb) {
    static const char *const HOW[5][2] = { { "POOR IN", "ROUGH" }, { "GOOD IN", "ROUGH" }, { "", "" }, { "STOPS", "SOON" }, { "", "" } }; char t[32], *p; const int in = s_bag >> s_kc & 1, n = kit_count(), shut = s_kshut > s_time, r = kit_row(s_kc); kit_draw(fb, 1, s_kc == PUTTER ? PUTTFT[4] : (int)(carry_of(s_kc) + .5f)); for (int i = 0; i < 2; i++) smid(fb, HOW[CLUB[s_kc].kind][i], 112, 93 + i * 7, PALE);
    p = add(t, "YOUR GOLF BAG: "); p = num(p, n); add(p, " OF 14"); smid(fb, t, 64, 2, GOLD);
    for (int i = 0; i < s_kn[r]; i++) { const int c = s_kl[r][i], x = 64 + (2 * i - s_kn[r] + 1) * 7; if (c == s_kc) box(fb, x - 6, 109, 13, 8, RGB(60, 92, 120)); smid(fb, CLUB[c].tag, x, 110, c == s_kc ? GOLD : s_bag >> c & 1 ? WHITE : RGB(92, 112, 132)); }
    smid(fb, shut ? s_kc == PUTTER ? "THE PUTTER STAYS IN" : in ? "KEEP AT LEAST ONE WEDGE" : "FULL: TAKE A CLUB OUT FIRST" : in ? "A: TAKE OUT     B: DONE" : "A: PUT IN     B: DONE", 64, 120, shut ? RGB(255, 150, 110) : WHITE); }
