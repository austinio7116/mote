/* Bars, words and pages. */
#define RGB(r, g, b) ((uint16_t)((r) >> 3 << 11 | (g) >> 2 << 5 | (b) >> 3))
static const uint16_t MINE[16] = { RGB(255, 140, 40), RGB(80, 210, 255), RGB(200, 240, 255), RGB(40, 180, 235), RGB(255, 215, 110), RGB(255, 80, 80), RGB(255, 175, 168), RGB(200, 162, 108), RGB(144, 137, 160), RGB(160, 195, 100), RGB(239, 204, 181), RGB(236, 202, 124), RGB(249, 169, 199), RGB(200, 49, 60), RGB(192, 239, 226), RGB(174, 121, 229) };
static const MoteFont *font_of(int z) { static const uint8_t F[3] = { MOTE_FONT_MED, MOTE_FONT_READ, MOTE_FONT_LARGE }; return mote->ui_font(F[z]); }
static int text_w(int z, const char *s) { const MoteFont *f = font_of(z); int w = 0; if (!f) return 0; for (; *s; s++) { const int i = (uint8_t)*s - f->first; if (i >= 0 && i < f->count) w += f->glyphs[i].adv; } return w; }
static void word(uint16_t *fb, int z, const char *s, int x, int y, uint16_t c) { mote->text_font(fb, font_of(z), s, x + 1, y + 1, 0x0000); mote->text_font(fb, font_of(z), s, x, y, c); }
static void mid(uint16_t *fb, int z, const char *s, int y, uint16_t c) { word(fb, z, s, 64 - text_w(z, s) / 2, y, c); }
static void box(uint16_t *fb, int x, int y, int w, int h, uint16_t c) { for (int j = y < 0 ? 0 : y; j < y + h && j < 128; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < 128; i++) fb[j * 128 + i] = c; }
static void shade(uint16_t *fb, int x, int y, int w, int h) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) fb[j * 128 + i] = (uint16_t)(fb[j * 128 + i] >> 2 & 0x39E7); }
static float s_red[2] = { HEALTH, HEALTH };
static void bars(uint16_t *fb) {
    for (int w = 0; w < 2; w++) {
        const Ftr *f = &g_sim.f[w]; const int W = 50, x = w ? 126 - W : 2; const int hp = (f->hp * W + FULL_HP(w) - 1) / FULL_HP(w), red = (int)(s_red[w] * W / FULL_HP(w)); const int c = act[w].who; const bool low = f->hp * 4 < FULL_HP(w);
        box(fb, x - 1, 2, W + 2, 7, 0x0000); for (int i = 0; i < W; i++) { const int k = w ? W - 1 - i : i; const uint16_t a = k < hp ? low ? RGB(255, 90, 50) : RGB(250, 226, 130) : k < red ? RGB(190, 30, 30) : RGB(44, 40, 52), b = k < hp ? low ? RGB(180, 40, 30) : RGB(214, 160, 60) : k < red ? RGB(130, 16, 20) : RGB(30, 28, 38); for (int j = 0; j < 5; j++) fb[(3 + j) * 128 + (w ? x + W - 1 - k : x + k)] = j < 2 ? a : b; }
        const int m = f->meter * 36 / FULL; const bool full = f->meter >= FULL; box(fb, w ? 126 - 37 : 1, 9, 38, 4, 0); for (int i = 0; i < 36; i++) box(fb, w ? 125 - i : 2 + i, 10, 1, 2, i < m ? full && ((g_tick >> 2) + i) % 9 < 3 ? WHITE : MINE[c] : RGB(36, 34, 46));
        for (int i = 0; i < g_sim.need && !g_sim.train; i++) { const int px = w ? 125 - 40 - i * 5 : 40 + i * 5; box(fb, px, 9, 4, 4, 0); box(fb, px + 1, 10, 2, 2, i < f->wins ? RGB(255, 220, 90) : RGB(70, 66, 80)); }
    }
    if (!g_sim.train) { char t[8]; put(t, sizeof t, "%d", (g_sim.clock + 59) / 60); mid(fb, 1, t, 0, g_sim.clock < 600 ? RGB(255, 100, 70) : WHITE); }
}
static uint8_t s_keys[7]; static int s_nkeys, s_keyt; static const char *s_mvname; static int s_mvt;
static void keys_note(uint8_t b, uint8_t was) { const uint8_t now = b & ~was; if (!now) return; for (int i = 0; i < 8; i++) if (now >> i & 1) { if (s_keyt > 60 || s_nkeys >= 6) s_nkeys = 0; s_keys[s_nkeys++] = i; s_keyt = 0; } }
static void arrow(uint16_t *fb, int x, int y, int d, uint16_t c) { for (int i = 0; i < 4; i++) for (int j = -i; j <= i; j++) { const int a = i - 1, X = d == 2 ? -2 + a + 0 : d == 3 ? 2 - a : j, Y = d == 0 ? -2 + a : d == 1 ? 2 - a : j; const int px = x + 4 + X, py = y + 5 + Y; if (px >= 0 && px < 128 && py >= 0 && py < 128) fb[py * 128 + px] = c; } }
static void show_keys(uint16_t *fb) {
    if (s_nkeys && s_keyt < 110) { static const char *const N[8] = { "", "", "", "", "A", "B", "LB", "RB" }; int w = 0; for (int i = 0; i < s_nkeys; i++) w += s_keys[i] < 4 ? 11 : text_w(0, N[s_keys[i]]) + 6; int x = 64 - w / 2; for (int i = 0; i < s_nkeys; i++) { const int k = s_keys[i], n = k < 4 ? 9 : text_w(0, N[k]) + 4; box(fb, x, 100, n, 11, k < 4 ? RGB(40, 42, 56) : k == 4 ? RGB(30, 110, 60) : k == 5 ? RGB(150, 40, 40) : RGB(60, 60, 110)); if (k < 4) arrow(fb, x, 100, k, WHITE); else mote->text_font(fb, font_of(0), N[k], x + 2, 100, WHITE); x += n + 2; } }
    if (s_mvname && s_mvt < 130) { char t[40]; mid(fb, 0, s_mvname, 113, RGB(255, 232, 160)); (void)t; }
}
static void words(uint16_t *fb) {
    if (s_hitt > 0 && s_hits > 1 && s_still < 4 && !(s_sayt > 0 && s_saybig == 3)) { char t[24]; put(t, sizeof t, "%d HITS", s_hits); const int x = s_hitw ? 126 - text_w(1, t) : 3; word(fb, 1, t, x, 16, MINE[act[s_hitw].who]); if (g_sim.train) { put(t, sizeof t, "%d", s_hitd); word(fb, 0, t, s_hitw ? 126 - text_w(0, t) : 3, 29, WHITE); } }
    if (s_sayt > 0 && s_say) { if (s_saybig & 1) mid(fb, 2, s_say, s_saybig == 3 ? 20 : 40, RGB(255, 236, 170)); else if (s_saybig) { shade(fb, 0, 113, 128, 13); mid(fb, 0, s_say, 114, WHITE); } else word(fb, 0, s_say, s_hitw ? 3 : 126 - text_w(0, s_say), 17, WHITE); }      /* beside the count of hits, on the other side */
    if (g_sim.phase == PH_INTRO && g_sim.round == 0) { word(fb, 0, g_fd[0].d.name, 3, 14, MINE[act[0].who]); word(fb, 0, g_fd[1].d.name, 126 - text_w(0, g_fd[1].d.name), 14, MINE[act[1].who]); }
}
