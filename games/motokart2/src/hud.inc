/* MotoKart 2: words and pictures over the race, the title, the controls page and the result. */
static uint8_t s_map[40 * 40]; static float s_mapk, s_mapx, s_mapz;
static void num(char *o, int v);
#define CUPC MOTE_RGB565(255, 214, 84)
#define MAPX 86                                                   /* where the little map sits */
#define MAPY 2
static const uint16_t PAPERW = MOTE_RGB565(250, 252, 255), GOLDC = MOTE_RGB565(255, 214, 84), INK = MOTE_RGB565(14, 18, 36), PALE = MOTE_RGB565(176, 196, 226);
static void put_s(uint16_t *fb, const MoteFont *f, int x, int y, uint16_t c, const char *s) { mote_ftext(mote, fb, f, s, x + 1, y + 1, INK); mote_ftext(mote, fb, f, s, x, y + 1, INK); mote_ftext(mote, fb, f, s, x, y, c); }
static void put_o(uint16_t *fb, const MoteFont *f, int x, int y, uint16_t c, const char *s) { for (int i = 1; i < 9; i++) if (i != 4 && i != 2 && i != 6) mote_ftext(mote, fb, f, s, x + i % 3 - 1, y + i / 3 - 1, INK); mote_ftext(mote, fb, f, s, x, y, c); }      /* dark all round: readable over the chequered gantry too */
static void put_c(uint16_t *fb, const MoteFont *f, int cx, int y, uint16_t c, const char *s) { put_s(fb, f, cx - mote_fontw(f, s) / 2, y, c, s); }
static void panel(uint16_t *fb, int x, int y, int w, int h) {     /* dark glass with soft corners and a line of light along the top */
    for (int j = 0; j < h; j++) { int in = j == 0 || j == h - 1 ? 2 : j == 1 || j == h - 2 ? 1 : 0; for (int i = in; i < w - in; i++) { int X = x + i, Y = y + j; if ((unsigned)X >= 128 || (unsigned)Y >= 128) continue; uint16_t *p = &fb[Y * 128 + X]; *p = lerp565(*p, j == 0 ? MOTE_RGB565(120, 150, 210) : INK, j == 0 ? 0.55f : 0.74f); } }
}
static void button(uint16_t *fb, int *x, int y, const char *b, uint16_t c, const char *what) {       /* a button's name on its own colour, then what it does */
    int w = mote_fontw(g_fmed, b) + 4; for (int j = 0; j < 11; j++) { int in = j == 0 || j == 10; for (int i = in; i < w - in; i++) if ((unsigned)(y + j) < 128 && (unsigned)(*x + i) < 128) fb[(y + j) * 128 + *x + i] = j == 10 ? shade(c, 0.7f) : c; } mote_ftext(mote, fb, g_fmed, b, *x + 2, y, INK); *x += w + 3; put_s(fb, g_fmed, *x, y, PAPERW, what); *x += mote_fontw(g_fmed, what);
}
static const uint16_t B_A = MOTE_RGB565(110, 224, 120), B_B = MOTE_RGB565(255, 120, 104), B_S = MOTE_RGB565(140, 196, 255);
static void map_make(void) {                                      /* the shape of the circuit: a pale line with a dark edge, the shortcut darker */
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f; for (int i = 0; i < g_ns; i++) { x0 = fminf(x0, sg[i].c.x); x1 = fmaxf(x1, sg[i].c.x); z0 = fminf(z0, sg[i].c.z); z1 = fmaxf(z1, sg[i].c.z); }
    s_mapk = 33 / fmaxf(x1 - x0, z1 - z0); s_mapx = 20 - (x0 + x1) * 0.5f * s_mapk; s_mapz = 20 + (z0 + z1) * 0.5f * s_mapk; memset(s_map, 0, sizeof s_map);
    if (ARENA) { s_mapk = 19.0f / A_OUT; s_mapx = s_mapz = 20; for (int y = 0; y < 40; y++) for (int x = 0; x < 40; x++) { const float r = sqrtf((x - 19.5f) * (x - 19.5f) + (y - 19.5f) * (y - 19.5f)) / s_mapk; s_map[y * 40 + x] = (uint8_t)(r > A_OUT + .8f || r < A_IN - 1.8f ? 0 : r > A_OUT - .8f || r < A_IN ? 2 : 1); }
        for (int n = 0; n < s_nthing; n++) { Vec3 c; float r; if (solid_at(n, &c, &r) && arena_r(c) < A_OUT && arena_r(c) > 1) { const int x = (int)(c.x * s_mapk + 20), y = (int)(20 - c.z * s_mapk); s_map[y * 40 + x] = s_map[y * 40 + x + 1] = 2; if (r > 1) s_map[y * 40 + x + 40] = s_map[y * 40 + x + 41] = 2; } } return; }
    for (int pass = 0; pass < 3; pass++) for (int i = pass == 1 ? g_ns * 2 : 0; i < (pass == 1 ? g_nall : pass == 2 ? g_ns : g_nall) * 2; i++) { if (sg[i / 2].kind == K_GAP && pass) continue; Vec3 c = v3_lerp(sg[i / 2].c, sg[nx(i / 2)].c, (i & 1) * 0.5f); int x = (int)(c.x * s_mapk + s_mapx), y = (int)(s_mapz - c.z * s_mapk), r = pass ? 0 : 1; for (int b = -r; b <= r + (pass != 1); b++) for (int a = -r; a <= r + (pass != 1); a++) { int X = x + a, Y = y + b; if (X >= 0 && X < 40 && Y >= 0 && Y < 40) s_map[Y * 40 + X] = (uint8_t)(pass == 0 ? 1 : pass == 1 ? 5 : 2); } }
    { int x = (int)(sg[0].c.x * s_mapk + s_mapx), y = (int)(s_mapz - sg[0].c.z * s_mapk), up = fabsf(sg[0].f.x) > fabsf(sg[0].f.z); if (!ARENA) for (int b = 0; b <= 1; b++) for (int a = -1; a <= 2; a++) { int X = up ? x + b : x + a, Y = up ? y + a : y + b; if (X >= 0 && X < 40 && Y >= 0 && Y < 40) s_map[Y * 40 + X] = (uint8_t)(3 + ((a ^ b) & 1)); } }
}
static void map_draw(uint16_t *fb) {
    const int mir = mirrored();
    for (int y = 0; y < 40; y++) for (int x = 0; x < 40; x++) { int k = s_map[y * 40 + (mir ? 39 - x : x)]; if (!k) continue; uint16_t *p = &fb[(y + MAPY) * 128 + x + MAPX]; *p = k == 1 ? lerp565(*p, INK, 0.62f) : k == 2 ? MOTE_RGB565(226, 232, 244) : k == 3 ? PAPERW : k == 5 ? MOTE_RGB565(150, 164, 196) : INK; }
    if (chal_kind(CH_POP)) for (int i = 0; i < NBAL; i++) if (s_bal[i].on) { const Vec3 b = sg[s_bal[i].seg].c; const int x = MAPX + (int)(b.x * s_mapk + s_mapx), y = MAPY + (int)(s_mapz - b.z * s_mapk); mote->draw_rect(fb, x - 1, y - 1, 3, 3, INK, 1, 0, 128); mote->draw_rect(fb, x, y, 2, 2, MOTE_RGB565(255, 92, 84), 1, 0, 128); }
    if (battle_on() && g_batwin < 0 && ((int)(g_racetime * 6) & 1)) { const Vec3 c = cup_pos(); const int x = MAPX + (int)(c.x * s_mapk + s_mapx), y = MAPY + (int)(s_mapz - c.z * s_mapk); mote->draw_circle(fb, x, y, 4, CUPC, 1, 0, 128); }      /* the cup blinks on the map */
    for (int n = g_nk - 1; n >= 0; n--) { const int mx = (int)(kart[n].pos.x * s_mapk + s_mapx); int x = MAPX + (mirrored() ? 39 - mx : mx), y = MAPY + (int)(s_mapz - kart[n].pos.z * s_mapk); if (x < 2 || x > 124 || y < 2 || y > 60) continue; if (!n) { mote->draw_rect(fb, x - 2, y - 1, 6, 4, PAPERW, 1, 0, 128); mote->draw_rect(fb, x - 1, y - 2, 4, 6, PAPERW, 1, 0, 128); } else mote->draw_rect(fb, x - 1, y - 1, 4, 4, INK, 1, 0, 128); mote->draw_rect(fb, n ? x : x - 1, n ? y : y - 1, n ? 2 : 4, n ? 2 : 4, DR(&kart[n])->col, 1, 0, 128); }
}
static const char *ORD[9] = { "", "1ST", "2ND", "3RD", "4TH", "5TH", "6TH", "7TH", "8TH" };
static uint16_t place_col(int p) { return p == 1 ? GOLDC : p == 2 ? MOTE_RGB565(200, 226, 255) : p == 3 ? MOTE_RGB565(255, 196, 134) : PAPERW; }
static void arrows(uint16_t *fb, int cx, int y, int half, int up, uint16_t c) {                    /* a pair of small triangles: which way to press */
    for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 5; i++) for (int j = -(4 - i); j <= 4 - i; j++) { int X = up ? cx + s * half + j : cx + s * (half + i), Y = up ? y + 5 - s * (i - 2) : y + 5 + j; if ((unsigned)X < 128 && (unsigned)Y < 128) fb[Y * 128 + X] = c; }
}
static const uint16_t DC[4] = { MOTE_RGB565(130, 232, 136), MOTE_RGB565(255, 214, 84), MOTE_RGB565(255, 124, 104), MOTE_RGB565(214, 170, 255) };
static void hud_title(uint16_t *fb) {
    char tb[8], s[24]; const int blink = g_title_spin - floorf(g_title_spin) < 0.5f; for (int i = 0; i < 4; i++) mote->blit(fb, &logo_im[i], i * 32, 1, 0, 0, 32, logo_im[i].h, 0, 0, 128);
    if (g_page == PG_MENU) { static const char *const M[NMODE] = { "GRAND PRIX", "SINGLE RACE", "TIME TRIAL", "CHALLENGES", "2 PLAYERS", "BATTLE" }; panel(fb, 14, 52, 100, 75); for (int i = 0; i < NMODE; i++) { const int m = MENU[i], y = 52 + i * 10; if (m == g_mode) { mote->draw_rect(fb, 17, y + 1, 94, 11, MOTE_RGB565(58, 84, 150), 1, 0, 128); arrows(fb, 64, y, 42, 1, GOLDC); } put_c(fb, g_fmed, 64, y, m == g_mode ? PAPERW : PALE, M[m]); } int x = 45; button(fb, &x, 115, "B", B_B, "HELP"); return; }
    panel(fb, 1, 79, 126, 48);
    if (g_page == PG_CUP) {
        const int open = cup_open(g_cup), p = *trophy(g_difficulty, g_cup), mo = g_difficulty < 3 || mirror_open(); put_c(fb, g_fmed, 64, 81, open ? CUP[g_cup].col : PALE, CUP[g_cup].name); arrows(fb, 64, 81, 50 + blink, 0, GOLDC);
        if (open) { put_c(fb, g_fmed, 64, 92, DC[g_difficulty], DIFF_NAME[g_difficulty]); arrows(fb, 64, 92, 36, 1, DC[g_difficulty]); static const char *const T[4] = { "NO TROPHY YET", "GOLD TROPHY", "SILVER TROPHY", "BRONZE TROPHY" }; put_c(fb, g_fmed, 64, 103, !mo ? GOLDC : p ? place_col(p) : PALE, mo ? T[p & 3] : "GET THUNDER TROPHY"); }
        else { put_c(fb, g_fmed, 64, 92, GOLDC, "LOCKED"); put_c(fb, g_fmed, 64, 103, PALE, g_cup == 2 ? "GET ANY TROPHY" : "GET SKYLINE TROPHY"); }
        int x = 12; if (open && mo) button(fb, &x, 115, "A", B_A, "PLAY"); x = open && mo ? 76 : 44; button(fb, &x, 115, "B", B_B, "BACK"); return;
    }
    put_c(fb, g_fmed, 64, 81, PAPERW, g_map->name); arrows(fb, 64, 81, 50 + blink, 0, GOLDC);
    if (g_mode == MODE_RACE || g_mode == MODE_BATTLE) { put_c(fb, g_fmed, 64, 92, DC[g_difficulty], DIFF_NAME[g_difficulty]); arrows(fb, 64, 92, 36, 1, DC[g_difficulty]); } else if (g_mode == MODE_TWO) { put_c(fb, g_fmed, 64, 92, g_bat2 ? CUPC : g_mir2 ? DC[3] : B_S, g_bat2 ? "BATTLE" : g_mir2 ? "MIRROR RACE" : "RACE"); arrows(fb, 64, 92, 44, 1, g_mir2 ? DC[3] : B_S); } else if (g_mode == MODE_TIME) put_c(fb, g_fmed, 64, 92, B_S, "TIME TRIAL");
    if (g_mode == MODE_CHAL) { const int m = s_keep.chal[g_map_sel]; chal_goal(s); put_c(fb, g_fmed, 64, 92, B_S, s); fmt_time(tb, m ? s_keep.chtime[g_map_sel] * .01f : CH[g_map_sel].t[0]); mote_strcpy2(s, m == 1 ? "GOLD " : m == 2 ? "SILVER " : m == 3 ? "BRONZE " : "FOR GOLD ", tb); put_c(fb, g_fmed, 64, 103, m ? place_col(m) : PALE, s); }
    else if (g_map_sel > 15) { const int n = s_keep.spare >> 2; if (g_mode == MODE_TWO || !n) put_c(fb, g_fmed, 64, 103, PALE, g_mode == MODE_TWO ? "HOLD THE GOLD CUP" : "NO BATTLE WON YET"); else { num(tb, n); mote_strcpy2(s, "BATTLES WON: ", tb); put_c(fb, g_fmed, 64, 103, GOLDC, s); } }
    else if (mirrored() && !mirror_open()) put_c(fb, g_fmed, 64, 103, GOLDC, "GET THUNDER TROPHY");
    else if (g_best_lap > 0) { fmt_time(tb, g_best_lap); mote_strcpy2(s, "BEST LAP ", tb); put_c(fb, g_fmed, 64, 103, GOLDC, s); } else put_c(fb, g_fmed, 64, 103, PALE, "NO LAP TIME YET");
    int x = 12; if (!mirrored() || mirror_open()) button(fb, &x, 115, "A", B_A, "PLAY"); x = 76; button(fb, &x, 115, "B", B_B, "BACK");
}
static void num(char *o, int v) { if (v >= 10) *o++ = (char)('0' + v / 10); *o++ = (char)('0' + v % 10); *o = 0; }
static void hud_table(uint16_t *fb) {                             /* after each race of a cup: the drivers in order of their points; the points of this race are counted on */
    char s[24]; panel(fb, 3, 2, 122, 124); put_c(fb, g_fmed, 64, 4, CUP[g_cup].col, CUP[g_cup].name); strcpy(s, "AFTER RACE 1 OF 4"); s[11] = (char)('1' + g_leg); put_c(fb, g_fmed, 64, 16, PALE, s);
    for (int i = 0; i < NKART; i++) { const int d = g_order[i], y = 31 + i * 13; if (d == g_driver) mote->draw_rect(fb, 6, y - 1, 116, 13, MOTE_RGB565(58, 84, 150), 1, 0, 128); num(s, i + 1); put_s(fb, g_fmed, 9, y, place_col(i + 1), s); mote->draw_rect(fb, 20, y + 2, 6, 7, DRV[d].col, 1, 0, 128); put_s(fb, g_fmed, 30, y, d == g_driver ? PAPERW : PALE, DRV[d].name);
        if (g_gain[d]) { s[0] = '+'; num(s + 1, g_gain[d]); put_s(fb, g_fmed, 96 - mote_fontw(g_fmed, s), y, B_A, s); } int v = g_pts[d]; if (g_tablet < 40) v -= g_gain[d] - (g_tablet > 15 ? g_gain[d] * (g_tablet - 15) / 25 : 0); num(s, v); put_s(fb, g_fmed, 118 - mote_fontw(g_fmed, s), y, GOLDC, s); }
    int x = g_leg < 3 ? 27 : 32; button(fb, &x, 112, "A", B_A, g_leg < 3 ? "NEXT RACE" : "TROPHIES");
}
static void hud_podium(uint16_t *fb) {
    const int p = gp_place(); put_o(fb, g_fmed, 64 - mote_fontw(g_fmed, CUP[g_cup].name) / 2, 3, CUP[g_cup].col, CUP[g_cup].name); const char *t = p == 1 ? "YOU WIN!" : p == 2 ? "SILVER!" : p == 3 ? "BRONZE!" : "NO TROPHY"; put_o(fb, g_fbig, 64 - mote_fontw(g_fbig, t) / 2, 15, place_col(p), t);
    char s[24]; if (g_newdrv) { panel(fb, 8, 83, 112, 14); mote_strcpy2(s, "NEW DRIVER: ", DRV[g_newdrv].name); put_c(fb, g_fmed, 64, 84, B_A, s); } if (p > 3) { mote_strcpy2(s, "YOU CAME ", ORD[p]); put_o(fb, g_fmed, 64 - mote_fontw(g_fmed, s) / 2, 32, PAPERW, s); } if (g_newcup) { panel(fb, 8, 98, 112, 14); mote_strcpy2(s, CUP[g_newcup - 1].name, " OPEN"); put_c(fb, g_fmed, 64, 99, GOLDC, s); } if (g_timer > 1.5f) { int x = 32; button(fb, &x, 115, "A", B_A, "CONTINUE"); }
}
static void hud_pick(uint16_t *fb) {
    const Driver *D = &DRV[g_driver]; panel(fb, 1, 1, 126, 19); put_c(fb, g_fbig, 64, 2, D->col, D->name); arrows(fb, 64, 5, 46 + (g_title_spin - floorf(g_title_spin) < 0.5f), 0, GOLDC);
    panel(fb, 1, 77, 126, 50); const int open = drv_open(g_driver); put_c(fb, g_fmed, 64, 79, open ? PAPERW : GOLDC, open ? D->line : WINBY[g_driver - 6]);
    static const char *const W[4] = { "SPEED", "ACCEL", "GRIP", "WEIGHT" }; const float v[4] = { (D->top - 0.95f) / 0.08f, (D->pull - 0.72f) / 0.5f, (D->turn - 0.87f) / 0.25f, (D->kg - 0.45f) / 1.15f }; static const uint16_t C[4] = { MOTE_RGB565(255, 214, 84), MOTE_RGB565(255, 144, 84), MOTE_RGB565(130, 232, 136), MOTE_RGB565(120, 190, 255) };
    for (int i = 0; i < 4; i++) { const int x = 4 + (i & 1) * 62, y = 91 + (i >> 1) * 11; put_s(fb, g_fmed, x, y, PALE, W[i]); const int n = (int)(mote_clampf(v[i], 0.2f, 1) * 5 + 0.5f), bx = (i & 1) ? 105 : 41; for (int q = 0; q < 5; q++) mote->draw_rect(fb, bx + q * 4, y + 3, 3, 6, q < n ? C[i] : MOTE_RGB565(58, 66, 92), 1, 0, 128); }
    int x = 3; if (!open) { put_s(fb, g_fmed, 6, 115, PALE, "LOCKED"); x = 76; } else if (g_mode == MODE_RACE && !mirrored()) { button(fb, &x, 115, "A", B_A, "RACE"); x = 46; button(fb, &x, 115, "LB", B_S, "2P"); x = 82; } else { x = 12; button(fb, &x, 115, "A", B_A, g_mode == MODE_TWO ? "FIND" : g_mode == MODE_CHAL || g_mode == MODE_BATTLE ? "START" : "RACE"); x = 76; } button(fb, &x, 115, "B", B_B, "BACK");
}
static void hud_help(uint16_t *fb) {
    mote_dim_box(fb, 0, 0, 128, 128, 5); put_c(fb, g_fbig, 64, 1, GOLDC, "CONTROLS"); static const struct { const char *b, *t; int c; } L[] = { { "A", "ACCELERATE", 0 }, { "B", "BRAKE, REVERSE", 1 }, { "RB", "HOLD TO DRIFT", 2 }, { "LB", "USE ITEM", 2 } }; const uint16_t C[3] = { B_A, B_B, B_S };
    for (int i = 0; i < 4; i++) { int x = 3; button(fb, &x, 19 + i * 13, L[i].b, C[L[i].c], L[i].t); }
    put_s(fb, g_fmed, 3, 70, PALE, "DOWN+LB: THROW BACK"); put_s(fb, g_fmed, 3, 81, PALE, "LONGER DRIFT: BOOST"); put_s(fb, g_fmed, 3, 92, PALE, "RB IN THE AIR: TRICK"); put_s(fb, g_fmed, 3, 103, PALE, "A BEFORE GO: BOOST");
    int x = 1; button(fb, &x, 114, "B", B_B, "BACK");
}
static void hud_link(uint16_t *fb) {
    panel(fb, 6, 34, 116, 62); put_c(fb, g_fbig, 64, 37, B_S, "2 PLAYERS");
    if (mote->link_status() == MOTE_LINK_CONNECTED) put_c(fb, g_fmed, 64, 56, B_A, g_bat2 ? "STARTING BATTLE" : "STARTING RACE"); else put_c(fb, g_fmed, 64, 56, PAPERW, "FINDING PLAYER 2");
    int n = ((int)(g_title_spin * 3)) % 4; for (int i = 0; i < 3; i++) mote->draw_rect(fb, 54 + i * 8, 71, 4, 4, i < n ? GOLDC : MOTE_RGB565(70, 82, 112), 1, 0, 128); int x = 36; button(fb, &x, 81, "B", B_B, "CANCEL");
}
static void cup_icon(uint16_t *fb, int x, int y) {                /* the gold cup, 9 by 9 */
    static const char *const C[9] = { "ahhgggggb", "a.hhggb.b", "a.hhggb.b", ".ahhggbb.", "..hhggb..", "...hgb...", "....g....", "...hgb...", "..ddddd.." }; for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) { const char c = C[j][i]; if (c == '.') continue; fb[(y + j) * 128 + x + i] = c == 'h' ? MOTE_RGB565(255, 246, 180) : c == 'g' ? CUPC : c == 'a' ? MOTE_RGB565(250, 196, 60) : c == 'b' ? MOTE_RGB565(196, 116, 36) : MOTE_RGB565(120, 62, 44); }
}
static void battle_beam(uint16_t *fb) {                           /* a beam of light over the cup, seen across everything; out of sight: an arrow at the side to turn to */
    if (g_state != ST_RACE) return; const Vec3 p = cup_pos(), d = v3_sub(p, s_cp); const float z = v3_dot(d, s_cb.r[2]), x = v3_dot(d, s_cb.r[0]); const uint16_t bc = g_cupat < 0 ? CUPC : g_cupsafe > 0 ? 0xFFFF : CUPC; if (g_cupat == 0) return;
    const int sx = z > .6f ? 64 + (int)(s_cf * x / z) : 999, sy = z > .6f ? 64 - (int)(s_cf * (v3_dot(d, s_cb.r[1]) + .9f) / z) : 0; if (sx >= 3 && sx < 125) {
        const int w = (int)mote_clampf(34 / z, 1, 5); for (int y = 0; y < (sy < 128 ? sy : 128); y++) { const float a = .30f + .35f * y / (sy + 1); for (int i = -w; i <= w; i++) { const int X = sx + i; if ((unsigned)X < 128) { uint16_t *q = &fb[y * 128 + X]; *q = lerp565(*q, bc, a * (1 - .5f * abs(i) / (w + 1))); } } }
        const int ay = (int)mote_clampf(sy - 9 + 1.5f * sinf(g_racetime * 7), 44, 110); for (int j = 0; j < 6; j++) for (int i = -(5 - j) - 1; i <= (5 - j) + 1; i++) { const int X = sx + i; if ((unsigned)X < 128) fb[(ay + j) * 128 + X] = abs(i) > 5 - j || j == 0 ? INK : bc; }
    } else {
        const int right = x > 0, X0 = right ? 122 : 5, Y0 = 70; const int k = (int)(2 * fabsf(sinf(g_racetime * 5))); for (int j = -8; j <= 8; j++) for (int i = 0; i <= 9; i++) { const int e = 9 - abs(j) - i; if (e < 0) continue; const int X = right ? X0 - 7 + i + k : X0 + 7 - i - k; if ((unsigned)X < 128) fb[(Y0 + j) * 128 + X] = e == 0 || i == 0 ? INK : bc; } cup_icon(fb, right ? 103 : 16, 66);
    }
}
static void battle_hud(uint16_t *fb) {                            /* the seconds of the best three and the player's own, longest first; the cup beside whoever has it */
    char s[8]; int row = 0; battle_beam(fb); for (int p = 1; p <= g_nk; p++) for (int i = 0; i < g_nk; i++) if (kart[i].place == p && (i == 0 || row < (kart[0].place > 3 ? 2 : 3)) && row < 4) {
        const int y = 2 + row * 12, own = i == 0, has = i == g_cupat; mote->draw_rect(fb, 2, y, 58, 11, has ? MOTE_RGB565(104, 72, 30) : INK, 1, 0, 128); const int len = (int)(56 * g_hold[i] / HOLD_T); mote->draw_rect(fb, 3, y + 9, 56, 1, MOTE_RGB565(66, 76, 108), 1, 0, 128); if (len) mote->draw_rect(fb, 3, y + 9, len, 1, DR(&kart[i])->col, 1, 0, 128);
        num(s, (int)g_hold[i]); put_s(fb, g_fmed, 4, y - 1, own ? PAPERW : PALE, g_link && !own ? "P2" : own ? "YOU" : ""); if (!own && !g_link) { mote->draw_rect(fb, 5, y + 2, 7, 5, DR(&kart[i])->col, 1, 0, 128); char q[4] = { DR(&kart[i])->name[0], DR(&kart[i])->name[1], DR(&kart[i])->name[2], 0 }; put_s(fb, g_fmed, 14, y - 1, PALE, q); }
        if (has) cup_icon(fb, 62, y + 1); put_s(fb, g_fmed, 58 - mote_fontw(g_fmed, s), y - 1, has ? CUPC : PAPERW, s); row++;
    }
    if (g_state == ST_COUNT) { panel(fb, 3, 72, 122, 38); put_c(fb, g_fmed, 64, 74, PAPERW, "HOLD CUP 30 SECONDS"); put_c(fb, g_fmed, 64, 85, B_S, "TOUCH TO STEAL IT"); put_c(fb, g_fmed, 64, 96, CUPC, "ITEMS KNOCK IT LOOSE"); }
}
static void frost(uint16_t *fb, float a) {                         /* ice grows in from the edges of the screen */
    for (int y = 0; y < 128; y++) { const int f = y < 64 ? y : 127 - y; for (int x = 0; x < 128; x++) { if (f > 15 && x == 16) x = 112; const int e = x < 64 ? x : 127 - x, d = e < f ? e : f, u = e < f ? y : x, n = abs((u * 5 + (u >> 3) * 7) % 17 - 8) + abs(u % 7 - 3); const float q = (4 + n) * a - d; if (q > 0) fb[y * 128 + x] = lerp565(fb[y * 128 + x], q < 1.2f ? 0xFFFF : MOTE_RGB565(190, 232, 255), fminf(.85f, .25f + q * .09f)); } }
}
static void hud_race(uint16_t *fb) {
    Kart *k = &kart[0]; char tb[8], s[16]; const int p = k->place < 1 ? 1 : k->place > 8 ? 8 : k->place;
    if (k->ice > 0) frost(fb, fminf(1, k->ice)); static int was; static float pop; if (p != was) { was = p; pop = 0.35f; } if (pop > 0) pop -= 1 / 30.0f;
    if (battle_on()) { if (g_state != ST_FINISH) battle_hud(fb); }
    else if (chal_on()) { if (g_state != ST_FINISH) {                  /* how many of how many, and the time in the colour of the medal it would still earn */
        const int n = CH[g_map_sel].n, kd = CH[g_map_sel].kind; static const char *const W[6] = { "BALLOONS", "TRICKS", "SECONDS", "HITS", "PLACE", "CLEAN LAP" }; const uint8_t *t = CH[g_map_sel].t; const float now = g_state == ST_COUNT ? 0 : g_racetime; const int m = now < t[0] ? 0 : now < t[1] ? 1 : 2;
        int y = 1; if (kd == CH_LEAD) { put_o(fb, g_fbig, 3, 1, place_col(p), ORD[p]); y = 17; } else if (kd != CH_CLEAN) { num(s, (int)(g_chn + .001f)); char *e = s; while (*e) e++; *e++ = '/'; num(e, n); put_o(fb, g_fbig, 3, 1, PAPERW, s); put_o(fb, g_fmed, 3, 17, PALE, W[kd]); y = 28; } else { put_o(fb, g_fmed, 3, 2, PAPERW, W[kd]); y = 13; }
        fmt_time(tb, t[m] - now > 0 ? t[m] - now : 0); put_o(fb, g_fmed, 3, y, place_col(m + 1), tb); if (g_state == ST_COUNT) { static const char *const HOW[6] = { "DRIVE THROUGH THEM", "PRESS RB IN THE AIR", "HOLD RB IN BENDS", "LB THROWS A PLANE", "HOLD LB FOR FIZZ", "STAY ON THE ROAD" }; chal_goal(s); panel(fb, 3, 72, 122, 38); put_c(fb, g_fmed, 64, 74, PAPERW, s); put_c(fb, g_fmed, 64, 85, B_S, HOW[kd]); fmt_time(tb, t[0]); mote_strcpy2(s, "GOLD ", tb); put_c(fb, g_fmed, 64, 96, GOLDC, s); } } }
    else if (g_state != ST_FINISH && g_mode == MODE_TIME && !g_link) { put_o(fb, g_fbig, 3, 1, PAPERW, (fmt_time(tb, k->laptime), tb)); s[0] = 0; memcpy(s, "LAP 1/3", 8); s[4] = (char)('0' + (k->lap < LAPS ? k->lap + 1 : LAPS)); put_o(fb, g_fmed, 3, 17, PAPERW, s); if (g_best_lap > 0) { fmt_time(tb, g_best_lap); put_o(fb, g_fmed, 3, 28, GOLDC, tb); } }
    else if (g_state != ST_FINISH) { put_o(fb, g_fbig, 3, 1, pop > 0 && ((int)(pop * 16) & 1) ? PAPERW : place_col(p), ORD[p]); int x = 4 + mote_fontw(g_fbig, ORD[p]); s[0] = '/'; s[1] = (char)('0' + g_nk); s[2] = 0; put_o(fb, g_fmed, x, 5, PALE, s);
        int l = k->lap < LAPS ? k->lap + 1 : LAPS; memcpy(s, "LAP 1/3", 8); s[4] = (char)('0' + l); s[6] = (char)('0' + LAPS); put_o(fb, g_fmed, 3, 17, PAPERW, s); fmt_time(tb, k->laptime); put_o(fb, g_fmed, 3, 28, PAPERW, tb); }
    /* speed: slanted bars that grow; the last ones only light in a boost */
    float sf = mote_clampf(fabsf(k->speed) / BOOST_SPD, 0, 1); const int n = 11; int lit = (int)(sf * n + 0.4f);
    for (int i = 0; i < n; i++) { int h = 4 + i * 6 / 10; uint16_t c = i >= lit ? 0 : k->boost > 0 ? i & 1 ? MOTE_RGB565(255, 190, 70) : MOTE_RGB565(255, 150, 50) : i < 5 ? MOTE_RGB565(96, 220, 130) : i < 8 ? MOTE_RGB565(210, 226, 90) : MOTE_RGB565(255, 170, 60); for (int y = -1; y <= h; y++) for (int x = -1; x < 4; x++) { int X = 4 + i * 4 + x + (h - y) / 4, Y = 124 - h + y; uint16_t *q = &fb[Y * 128 + X]; if (y < 0 || y == h || x < 0 || x == 3) { if (*q != c || !c) *q = lerp565(*q, INK, 0.6f); } else *q = c ? c : lerp565(*q, INK, 0.72f); } }
    if (k->item != ITEM_NONE && g_state != ST_FINISH) { panel(fb, 98, 98, 28, 28); { const int j = k->shake > 0 ? ((int)(g_racetime * 30) & 1) * 2 - 1 : 0; mote->blit(fb, &items_im[k->item - 1], 100 + j, 100, 0, 0, 24, 24, 0, 0, 128); if (triple(k->item)) for (int q = 0; q < 3; q++) { mote->draw_rect(fb, 92, 101 + q * 8, 5, 6, INK, 1, 0, 128); mote->draw_rect(fb, 93, 102 + q * 8, 3, 4, 2 - q < k->left ? GOLDC : MOTE_RGB565(66, 76, 108), 1, 0, 128); }
        if (goes_back(k->item) && back_held() && g_state == ST_RACE) { panel(fb, 101, 84, 22, 13); for (int y = 0; y < 5; y++) mote->draw_rect(fb, 107 + y, 88 + y, 9 - 2 * y, 1, GOLDC, 1, 0, 128); } } if (k->shake > 0) { const int n = (int)(mote_clampf(k->shake / SHAKE_T, 0, 1) * 24); mote->draw_rect(fb, 92, 100, 4, 24, MOTE_RGB565(40, 48, 72), 1, 0, 128); mote->draw_rect(fb, 92, 124 - n, 4, n, n > 20 ? MOTE_RGB565(255, 120, 90) : GOLDC, 1, 0, 128); } }
    map_draw(fb); { const Glide *g = danger(k, 75); if (g && g->kind != ITEM_ROCKET) g = danger(k, 24); if (g && g_state == ST_RACE && ((int)(g_racetime * 8) & 1)) { panel(fb, 3, 82, 28, 28); mote->blit(fb, &items_im[g->kind - 1], 5, 84, 0, 0, 24, 24, 0, 0, 128); } }      /* something is coming at you */
    if (g_note_t > 0 && !note_waits() && g_msg_t <= 0 && g_state == ST_RACE) { const int w = mote_fontw(g_fmed, g_note); panel(fb, 60 - w / 2, 43, w + 9, 15); put_c(fb, g_fmed, 64, 45, MOTE_RGB565(255, 240, 150), g_note); }
    if (g_state == ST_COUNT || g_gomsg > 0) {                     /* 3, 2, 1, GO!: each comes in large and settles */
        int c = g_state == ST_COUNT ? 3 - g_count : 3; float t = g_state == ST_COUNT ? g_timer : 0.9f - g_gomsg, z = 1 + (c == 3 ? 0.2f : 0.5f) * mote_clampf(1 - t * 6, 0, 1); if (c >= 0 && c < 4 && (c < 3 || g_gomsg > 0.12f || ((int)(g_gomsg * 40) & 1))) mote->blit_ex(fb, &count_im[c], 64, 52, 0, 0, 64, 34, 0, z, MOTE_BLEND_NONE, 0, 128);
    }
    if (g_msg_t > 0 && g_msg_id == 1) { const int last = k->lap == LAPS - 1; put_c(fb, g_fbig, 64, 44, last ? GOLDC : PAPERW, last ? "FINAL LAP!" : "LAP 2"); fmt_time(tb, g_last_lap); put_c(fb, g_fmed, 64, 60, PAPERW, tb); if (g_newbest) put_c(fb, g_fmed, 64, 71, GOLDC, "NEW BEST LAP!"); }
}
static void hud_finish(uint16_t *fb) {
    char tb[8], s[24]; int x;
    if (battle_on()) {
        const int w = g_batwin; panel(fb, 6, 28, 116, 76); if (g_link && w < 0) put_c(fb, g_fmed, 64, 34, B_B, g_link_result == 3 ? "CONNECTION LOST" : "PLAYER 2 LEFT"); else if (w == 0) put_c(fb, g_fbig, 64, 31, GOLDC, "YOU WIN!"); else { mote_strcpy2(s, g_link ? "PLAYER 2" : DR(&kart[w])->name, " WINS"); put_c(fb, g_fbig, 64, 31, PAPERW, s); }
        for (int p = 1, y = 48; p <= g_nk && p <= 3; p++) for (int i = 0; i < g_nk; i++) if (kart[i].place == p) { put_s(fb, g_fmed, 14, y, i ? PALE : PAPERW, i ? g_link ? "PLAYER 2" : DR(&kart[i])->name : "YOU"); num(tb, (int)g_hold[i]); mote_strcpy2(s, tb, " S"); put_s(fb, g_fmed, 114 - mote_fontw(g_fmed, s), y, p == 1 ? GOLDC : PALE, s); y += 12; }
        if (g_link) { x = 40; button(fb, &x, 89, "B", B_B, "MENU"); } else { x = 12; button(fb, &x, 89, "A", B_A, "AGAIN"); x = 74; button(fb, &x, 89, "B", B_B, "BACK"); } return;
    }
    if (g_link) {
        panel(fb, 10, 30, 108, 72); const char *r = g_link_result == 1 ? "YOU WIN!" : g_link_result == 2 ? "YOU LOST" : g_link_result == 3 ? "CONNECTION LOST" : g_link_result == 4 ? "PLAYER 2 LEFT" : g_link_result == 5 ? "DEAD HEAT" : "PLAYER 2 IS"; put_c(fb, g_link_result >= 3 || !g_link_result ? g_fmed : g_fbig, 64, 33, g_link_result == 1 ? GOLDC : g_link_result ? B_B : PAPERW, r); if (!g_link_result) put_c(fb, g_fmed, 64, 44, PAPERW, "STILL RACING");
        if (g_link_myfin) { fmt_time(tb, g_my_time_ms / 1000.0f); mote_strcpy2(s, "YOUR TIME ", tb); put_c(fb, g_fmed, 64, 58, PAPERW, s); } if (g_link_peerfin) { fmt_time(tb, g_peer_time_ms / 1000.0f); mote_strcpy2(s, "PLAYER 2 ", tb); put_c(fb, g_fmed, 64, 71, PALE, s); }
        x = 40; button(fb, &x, 87, "B", B_B, "MENU"); return;
    }
    if (g_mode == MODE_CHAL) {
        panel(fb, 6, 30, 116, 72); if (g_chres) { mote->blit(fb, &medal_im[g_chres - 1], 12, 35, 0, 0, 20, 28, 0, 0, 128); put_s(fb, g_fbig, 42, 33, place_col(g_chres), g_chres == 1 ? "GOLD!" : g_chres == 2 ? "SILVER" : "BRONZE"); fmt_time(tb, g_fintime); mote_strcpy2(s, "TIME ", tb); put_s(fb, g_fmed, 42, 50, PAPERW, s); fmt_time(tb, CH[g_map_sel].t[g_chres == 1 ? 0 : g_chres - 2]); mote_strcpy2(s, g_chres == 3 ? "FOR SILVER " : "FOR GOLD ", tb); if (g_newdrv) { mote_strcpy2(s, "NEW DRIVER: ", DRV[g_newdrv].name); put_c(fb, g_fmed, 64, 68, B_A, s); } else if (g_chres > 1) put_c(fb, g_fmed, 64, 68, PALE, s); x = 32; button(fb, &x, 86, "A", B_A, "CONTINUE"); }
        else { put_c(fb, g_fbig, 64, 36, B_B, "FAILED"); put_c(fb, g_fmed, 64, 56, PAPERW, g_chwhy); x = 12; button(fb, &x, 86, "A", B_A, "AGAIN"); x = 74; button(fb, &x, 86, "B", B_B, "BACK"); } return;
    }
    if (g_mode == MODE_TIME) { panel(fb, 10, 30, 108, 72); put_c(fb, g_fbig, 64, 33, g_racebest ? GOLDC : PAPERW, g_racebest ? "NEW BEST!" : "FINISHED"); fmt_time(tb, g_best_lap); mote_strcpy2(s, "BEST LAP ", tb); put_c(fb, g_fmed, 64, 52, g_racebest ? B_A : PALE, s); fmt_time(tb, g_fintime); mote_strcpy2(s, "3 LAPS ", tb); put_c(fb, g_fmed, 64, 66, PAPERW, s); x = 32; button(fb, &x, 86, "A", B_A, "CONTINUE"); return; }
    panel(fb, 10, 30, 108, 72); mote->blit(fb, &medal_im[g_finish_place > 3 ? 3 : g_finish_place - 1], 15, 35, 0, 0, 20, 28, 0, 0, 128);
    put_s(fb, g_fbig, 42, 33, place_col(g_finish_place), g_finish_place == 1 ? "YOU WIN!" : ORD[g_finish_place]); fmt_time(tb, g_fintime); mote_strcpy2(s, "TIME ", tb); put_s(fb, g_fmed, 42, 50, PAPERW, s);
    if (g_best_lap > 0) { fmt_time(tb, g_best_lap); mote_strcpy2(s, g_racebest ? "NEW BEST LAP " : "BEST LAP ", tb); put_c(fb, g_fmed, 64, 68, g_racebest ? B_A : PALE, s); }
    x = 32; button(fb, &x, 86, "A", B_A, "CONTINUE");
}
#ifdef MOTE_HOST
static void ground_count(void) { static int v, t;  if (getenv("MK_DBG") && (s_ngv > v || s_ngt > t)) { if (s_ngv > v) v = s_ngv; if (s_ngt > t) t = s_ngt; fprintf(stderr, "ground corners %d pieces %d\n", v, t); } }
#endif
