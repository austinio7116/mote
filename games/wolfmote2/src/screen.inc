/* The status bar, map and menus; the look of each floor; the title. */
static const struct { const Tx *a, *b, *door, *floor, *ceil; uint8_t amb[3]; } LOOK[8] = {
    { &w_brick, &w_stone, &d_wood, &f_0, &c_0, { 126, 112, 97 } },   { &w_brick, &v_brown, &d_wood, &f_0, &c_0, { 122, 107, 92 } },      /* barracks */
    { &w_stone, &w_moss, &d_wood, &f_1, &c_1, { 112, 132, 126 } },     { &w_stone, &v_moss, &d_wood, &f_1, &c_1, { 107, 128, 126 } },        /* cistern  */
    { &w_crack, &w_moss, &d_steel, &f_2, &c_2, { 140, 123, 107 } },   { &v_rubble, &w_crack, &d_steel, &f_2, &c_2, { 132, 115, 101 } },     /* ruins    */
    { &w_metal, &w_crack, &d_steel, &f_3, &c_3, { 109, 123, 148 } },  { &w_metal, &v_black, &d_steel, &f_3, &c_3, { 117, 117, 142 } } };   /* works    */
static void set_theme(int i) { if (i < 0) i = 0; if (i > 7) i = 7; tx_a = LOOK[i].a; tx_b = LOOK[i].b; tx_door = LOOK[i].door; tx_floor = LOOK[i].floor; tx_ceil = LOOK[i].ceil; tx_exit = &d_exit; tx_silver = &d_silver; tx_down = &d_down; memcpy(amb, LOOK[i].amb, 3); }
#include "title.h"
static uint8_t *ti_fg, *ti_bg;      /* the letters and the fortress behind them, opened into the room for the enemies: there are none here */
static void title_open(void) { for (int i = 0; i < ESLOT; i++) g_es[i].k = 0; ti_fg = g_eb; ti_bg = ti_fg + 128 * 56; lz(ti_fg, ti_let, 128 * 56, 128, &ti_o); lz(ti_bg, ti_far, 128 * 128, 128, &ti_o); }
static void title_draw(uint16_t *fb) {
    static uint16_t P[256]; memcpy(P, ti_far_p, sizeof ti_far_p); float t = fmodf(g_time, 11); int fl = t > 7 && t < 7.09f ? 9 : t > 7.16f && t < 7.38f ? (int)((7.38f - t) * 50) : 0;      /* far lightning, and fires that are never still */
    for (unsigned i = 0; i < sizeof ti_sky; i++) { int c = P[ti_sky[i]], a = c >> 11, b = c >> 5 & 63, d = c & 31; a += fl; b += fl * 2; d += fl; P[ti_sky[i]] = (uint16_t)((a > 31 ? 31 : a) << 11 | (b > 63 ? 63 : b) << 5 | (d > 31 ? 31 : d)); }
    for (unsigned i = 0; i < sizeof ti_lit; i++) { int k = 210 + (int)(46 * sinf(g_time * 9 + i) * sinf(g_time * 5.3f)), c = P[ti_lit[i]]; P[ti_lit[i]] = (uint16_t)(((c >> 11) * k >> 8) << 11 | ((c >> 5 & 63) * k >> 8) << 5 | (c & 31) * k >> 8); }
    for (int i = 0; i < 128 * 128; i++) fb[i] = P[ti_bg[i]]; for (int i = 0; i < 128 * 56; i++) if (ti_fg[i]) fb[i] = ti_let_p[ti_fg[i]];
}
static void title_scene(void) {
    title_open(); MW = 9; MH = 14; memset(g_wall, 1, sizeof g_wall); memset(g_block, 0, sizeof g_block); memset(g_doorid, -1, sizeof g_doorid); memset(g_pgrid, 0, sizeof g_pgrid); g_nen = g_npk = g_nsc = g_ndr = g_nco = 0; g_pw.active = 0; g_exi = -1; g_dm = 0; memset(g_pr, 0, sizeof g_pr); memset(&B, 0, sizeof B); B.i = -1;
    for (int z = 1; z < 12; z++) for (int x = 3; x < 6; x++) g_wall[z][x] = 0; set_theme(0); fx_clear(); px = 4.05f; pz = 1.3f; yaw = 0; muzzle = hurt = 0; state = ST_TITLE;
}
static float g_raise; static int g_showw = 1;
static void gun_tick_(float dt);
static void draw_prepare(float dt) {
    v_h = state == ST_PLAY || state == ST_DEAD || state == ST_WIN || state == ST_DEBRIEF ? 113 : 128; if (state != ST_PLAY) g_time += dt;
    v_dark = state == ST_DESCEND || state == ST_WIN || state == ST_TITLE || state == ST_DMLINK; if (v_dark) return;
    if (g_showw != cur_w) { g_raise = 1; g_showw = cur_w; } if (g_raise > 0) g_raise -= dt * 5.5f; if (g_raise < 0) g_raise = 0;
    for (int i = 0; i < g_nen; i++) if (!g_en[i].alive && g_en[i].deadt < 1) g_en[i].deadt += dt; for (int i = 0; i < g_nco; i++) if (g_co[i].t < 2) g_co[i].t += dt;
    gun_tick_(dt); fx_tick(dt); g_foedt = dt; view_build();
}
static void fmt(char *b, int n, const char *f, ...) { va_list a; va_start(a, f); mote_vfmt(b, n, f, a); va_end(a); }
static void shadowed(uint16_t *fb, const MoteFont *f, int cx, int y, uint16_t c, const char *s) { int w = mote_fontw(f, s), x = cx - w / 2; mote_ftext(mote, fb, f, s, x + 1, y + 1, RGB(8, 6, 8)); mote_ftext(mote, fb, f, s, x, y, c); }
static void vignette(uint16_t *fb, int h, int r0, int g0, int b0, int k) {      /* colour from the edges inwards, k 0..256 */
    for (int y = 0; y < h; y++) for (int x = 0; x < 128; x++) { int a = x < 127 - x ? x : 127 - x, b = y < h - 1 - y ? y : h - 1 - y, d = a < b ? a : b; if (d >= 22) { if (x < 64 && a >= 22 && b >= 22) x = 105; continue; } int w = (22 - d) * (22 - d) * k / 484; uint16_t *o = &fb[y * 128 + x]; int r = *o >> 11, g = *o >> 5 & 63, l = *o & 31; r += (r0 - r) * w >> 8; g += (g0 - g) * w >> 8; l += (b0 - l) * w >> 8; *o = (uint16_t)(r << 11 | g << 5 | l); }
}
static void hurt_from(uint16_t *fb, float rel, int k) {      /* a red arc on the side the shot came from; ahead is up */
    for (int i = -22; i <= 22; i++) { float a = rel + i * .028f; for (int r = 44; r < 50; r++) { int x = 64 + (int)(sinf(a) * r * 1.12f), y = v_h / 2 - (int)(cosf(a) * r); if ((unsigned)x >= 128 || y < 0 || y >= v_h) continue; int e = i < 0 ? -i : i, w = (23 - e) * k / 23; if (r == 44 || r == 49) w /= 2; fb[y * 128 + x] = addc(fb[y * 128 + x] & (w > 90 ? 0xF9CF : 0xFFFF), 0xFF2418, w); } }
}
static const char *const GUN_NM[9] = { "KNIFE", "PISTOL", "MACHINE GUN", "SHOTGUN", "TWIN SHOTGUN", "CHAIN GUN", "FLAME GUN", "CANNON", "PLASMA GUN" };
#include "guns.inc"
static void gun(uint16_t *fb) { arm(fb); }
static void gun_tick_(float dt) { gun_tick(dt); }
static void status_bar(uint16_t *fb) {
    int y = 113; pic(fb, &bar, 0, 0, y - bar.pad, 248, 248, 248, 128); char b[40]; int h = health < 0 ? 0 : health; uint16_t hc = h > 50 ? RGB(236, 240, 246) : h > 25 ? RGB(255, 200, 80) : RGB(255, 92, 72);
    pic(fb, &ic_small, 0, 4, y + 5 - ic_small.pad, 248, 248, 248, 128); mote_ftextf(mote, fb, g_fmed, 12, y + 3, hc, "%d", h); mote->draw_rect(fb, 4, 126, 28, 1, RGB(60, 20, 22), 1, 0, 128); mote->draw_rect(fb, 4, 126, (h * 28 + 99) / 100, 1, h > 50 ? RGB(80, 214, 96) : h > 25 ? RGB(240, 180, 50) : RGB(236, 60, 44), 1, 0, 128);
    int pool = WPN[cur_w].pool; if (pool < 0) mote_ftextc(mote, fb, g_fmed, 50, y + 3, RGB(150, 160, 178), "--"); else { pic(fb, &ic_small, 1 + pool, 36, y + 5 - ic_small.pad, 248, 248, 248, 128); mote_ftextf(mote, fb, g_fmed, 44, y + 3, g_am[pool] ? RGB(255, 214, 96) : RGB(255, 92, 72), "%d", g_am[pool] > 999 ? 999 : g_am[pool]); }
    pic(fb, &gbar, cur_w, 71, y + 3 - gbar.pad, 248, 248, 248, 126); (void)b;
    if (g_dm) mote_ftextfc(mote, fb, g_fmed, 111, y + 3, RGB(255, 140, 120), "%d-%d", dm_frags, dm_peer_frags);
    else { if (has_key) pic(fb, &ic_key, 0, 103, y + 3 - ic_key.pad, 248, 248, 248, 128); if (has_silver) pic(fb, &ic_key, 1, 103, y + 9 - ic_key.pad, 248, 248, 248, 128); fmt(b, sizeof b, "F%d", level + 1); mote_ftext(mote, fb, g_fmed, b, 124 - mote_fontw(g_fmed, b), y + 3, RGB(190, 204, 226)); }
}
/* the end: out on the hillside at first light, the fortress behind */
static void dawn(uint16_t *fb) {
    static const uint8_t SK[6][3] = { { 38, 44, 92 }, { 84, 70, 124 }, { 172, 100, 124 }, { 240, 146, 104 }, { 255, 204, 128 }, { 255, 226, 160 } }, HL[4][3] = { { 196, 128, 122 }, { 134, 92, 112 }, { 78, 62, 90 }, { 34, 34, 56 } };
    for (int x = 0; x < 128; x++) { int h[4]; float fx = x; h[0] = (int)(80 + 5 * sinf(fx * .055f + 1) + 2 * sinf(fx * .17f)); h[1] = (int)(89 + 5 * sinf(fx * .043f + 3.4f) + 1.6f * sinf(fx * .21f)); h[2] = (int)(97 + 6 * sinf(fx * .032f + 5.2f) + 1.4f * sinf(fx * .26f)); h[3] = (int)(113 + 5 * sinf(fx * .03f + 2.2f) + 1.2f * sinf(fx * .5f));
        static const struct { uint8_t x, w, y; } T[] = { { 8, 6, 62 }, { 14, 10, 74 }, { 24, 9, 54 }, { 33, 9, 72 }, { 42, 6, 66 } }; int cas = 200, win = 0; for (int i = 0; i < 5; i++) if (x >= T[i].x && x < T[i].x + T[i].w) { cas = T[i].y + ((x - T[i].x) % 3 == 2 ? 2 : 0); if (i == 2 && (x - T[i].x == 3 || x - T[i].x == 5)) win = 60; if (i == 0 && x == 11) win = 67; }
        for (int y = 0; y < 128; y++) { int c[3], q = y * 5 * 256 / 92, i = q >> 8; if (i > 4) { i = 4; q = 5 * 256 - 1; } q &= 255; for (int j = 0; j < 3; j++) c[j] = SK[i][j] + (((SK[i + 1][j] - SK[i][j]) * q) >> 8);
            float dx = fx - 92, dy = (y - 74) * 1.1f, d = dx * dx + dy * dy; int g = d < 100 ? 255 : (int)(9000 / (d + 60)); c[0] += g / 2; c[1] += g / 2; c[2] += g / 3; int k = y >= h[3] ? 3 : y >= h[2] || y >= cas ? 2 : y >= h[1] ? 1 : y >= h[0] ? 0 : -1; if (k >= 0) { int e = k < 3 ? (y - h[k]) * (k == 2 && y >= cas && y < h[2] ? 0 : 1) : 0; if (e < 0) e = 0; for (int j = 0; j < 3; j++) c[j] = HL[k][j] + e; if (k == 2 && win && y >= win && y < win + 3) { c[0] = 255; c[1] = 190; c[2] = 90; } }
            int b = BAY[y & 3][x & 3] >> 6; for (int j = 0; j < 3; j++) { c[j] += b & 7; if (c[j] > 255) c[j] = 255; } fb[y * 128 + x] = (uint16_t)((c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3); } }
}
#include "map.inc"
static void panel(uint16_t *fb, int x, int y, int w, int h) { mote_dim_box(fb, x, y, w, h, 4); mote->draw_rect(fb, x, y, w, 1, RGB(150, 160, 180), 1, 0, 128); mote->draw_rect(fb, x, y + h - 1, w, 1, RGB(70, 76, 90), 1, 0, 128); mote->draw_rect(fb, x, y, 1, h, RGB(110, 118, 134), 1, 0, 128); mote->draw_rect(fb, x + w - 1, y, 1, h, RGB(110, 118, 134), 1, 0, 128); }
static void g_overlay(uint16_t *fb) {
    const uint16_t white = RGB(236, 240, 246), amber = RGB(255, 214, 96), grey = RGB(168, 176, 192), red = RGB(255, 96, 76), green = RGB(130, 240, 140);
    if (g_showmap && state == ST_PLAY) { map_screen(fb); return; }
    if (state == ST_DESCEND) { int cx = 64; float p = 1.15f - g_desct; for (int i = 0; i < 9; i++) { float t = i - fmodf(p * 3, 1); if (t < 0) continue; int w = (int)(92 - t * 8), y = (int)(120 - t * 11 + t * t * .45f); int l = (int)(150 - t * 17); mote->draw_rect(fb, cx - w / 2, y, w, 2, RGB(l, l, l + 6), 1, 0, 128); mote->draw_rect(fb, cx - w / 2, y + 2, w, (int)(8 - t * .6f), RGB(l * 2 / 5, l * 2 / 5, l * 9 / 20), 1, 0, 128); } shadowed(fb, g_fmed, 64, 18, grey, "GOING DOWN TO"); char b[40]; fmt(b, sizeof b, "FLOOR %d", level + 2); shadowed(fb, g_fread, 64, 30, amber, b); return; }
    if (state == ST_TITLE) {
        title_draw(fb);
        for (int y = 44; y < 102; y++) { int e = y < 52 ? 52 - y : y > 94 ? y - 94 : 0; for (int x = 0; x < 84; x++) { int k = 5 + (x > 44 ? (x - 44) * 12 / 40 : 0) + e; if (k < 16) { uint16_t c = fb[y * 128 + x]; fb[y * 128 + x] = (uint16_t)(((c >> 11) * k >> 4) << 11 | ((c >> 5 & 63) * k >> 4) << 5 | (c & 31) * k >> 4); } } }      /* darker under the words, fading into the hall */
        mote_dim_box(fb, 0, 102, 128, 26, 5);
        static const char *const DN[4] = { "EASY", "NORMAL", "HARD", "2 PLAYERS" }; int rows = mote->abi_version >= 44 ? 4 : 3;
        for (int i = 0; i < rows; i++) { int y = 51 + i * 12 + (4 - rows) * 6, on = i == g_tsel; if (on) { mote->draw_rect(fb, 0, y, 66, 12, RGB(128, 22, 20), 1, 0, 128); mote->draw_rect(fb, 0, y, 66, 1, RGB(226, 76, 58), 1, 0, 128); mote->draw_rect(fb, 0, y + 11, 66, 1, RGB(64, 10, 14), 1, 0, 128); } mote_ftext(mote, fb, g_fmed, DN[i], 7, y + 1, RGB(8, 6, 8)); mote_ftext(mote, fb, g_fmed, DN[i], 6, y, on ? RGB(255, 240, 210) : RGB(190, 194, 206)); }
        char b[40]; if ((int)(g_time / 3) & 1) fmt(b, sizeof b, "BEST SCORE %d", best_score); else fmt(b, sizeof b, "BEST FLOOR %d", best_floor); shadowed(fb, g_fmed, 64, 103, grey, best_floor ? b : "8 FLOORS TO ESCAPE"); shadowed(fb, g_fmed, 64, 115, green, "PRESS A TO START"); return;
    }
    if (state == ST_DMLINK) {
        title_draw(fb); panel(fb, 4, 30, 120, 70); shadowed(fb, g_fread, 64, 33, red, "2 PLAYERS"); if (mote->link_status() == MOTE_LINK_CONNECTED) { shadowed(fb, g_fmed, 64, 49, green, "WAITING FOR THE"); shadowed(fb, g_fmed, 64, 61, green, "OTHER PLAYER"); } else { shadowed(fb, g_fmed, 64, 49, white, "CONNECTING TO THE"); shadowed(fb, g_fmed, 64, 61, grey, "OTHER PLAYER"); }
        for (int i = 0, n = ((int)(g_time * 3)) % 4; i < n; i++) mote->draw_rect(fb, 56 + i * 6, 77, 3, 3, amber, 1, 0, 128); shadowed(fb, g_fmed, 64, 85, grey, "PRESS B TO CANCEL"); return;
    }
    if (state == ST_WIN) { char b[40]; dawn(fb); shadowed(fb, g_fread, 64, 5, RGB(255, 246, 224), "YOU ESCAPED"); fmt(b, sizeof b, "SCORE %d", score); shadowed(fb, g_fmed, 64, 23, white, b); fmt(b, sizeof b, "BEST SCORE %d", best_score); shadowed(fb, g_fmed, 64, 35, RGB(255, 226, 190), b); shadowed(fb, g_fmed, 64, 115, amber, "PRESS B FOR MENU"); return; }
    fx_draw(fb); if (state == ST_PLAY && !(g_dm && dm_dead_t > 0)) gun(fb);
    if (hurt > 0 || state == ST_DEAD) vignette(fb, v_h, 24, 1, 1, state == ST_DEAD ? 170 : (int)(hurt * 760));
    if (g_dmgt > 0 && state == ST_PLAY) hurt_from(fb, g_dmgdir - yaw, (int)(g_dmgt * 820));
    status_bar(fb); boss_bar(fb);
    if (msg_t > 0 && state == ST_PLAY && !boss_named() && !(g_dm && (dm_end || dm_dead_t > 0))) { int w = mote_fontw(g_fmed, g_msg) + 10; int y = B.on == 1 ? 10 : 3; mote_dim_box(fb, 64 - w / 2, y, w, 14, 6); shadowed(fb, g_fmed, 64, y + 1, amber, g_msg); }
    if (state == ST_DEBRIEF) {
        panel(fb, 5, 4, 118, 106); char b[40]; fmt(b, sizeof b, "FLOOR %d COMPLETE", level + 1); shadowed(fb, g_fmed, 64, 7, green, b); mote->draw_rect(fb, 12, 21, 104, 1, RGB(70, 90, 80), 1, 0, 128);
        static const char *const N[5] = { "KILLS", "TREASURE", "SECRETS", "TIME", "SCORE" }; for (int i = 0; i < 5; i++) { int y = 24 + i * 14; mote_ftext(mote, fb, g_fmed, N[i], 11, y, grey); uint16_t c = white; if (i == 0) { fmt(b, sizeof b, "%d/%d", fl_kills, fl_kills_tot); if (fl_kills >= fl_kills_tot) c = amber; } else if (i == 1) { fmt(b, sizeof b, "%d/%d", fl_treas, fl_treas_tot); if (fl_treas >= fl_treas_tot) c = amber; } else if (i == 2) fmt(b, sizeof b, "%d", fl_secrets); else if (i == 3) fmt(b, sizeof b, "%d:%d%d", (int)(fl_time / 60), (((int)fl_time) % 60) / 10, ((int)fl_time) % 10); else fmt(b, sizeof b, "%d", score); mote_ftext(mote, fb, g_fmed, b, 117 - mote_fontw(g_fmed, b), y, c); }
        shadowed(fb, g_fmed, 64, 96, amber, level + 1 < NUM_FLOORS ? "PRESS A TO GO ON" : "PRESS A TO ESCAPE"); return;
    }
    if (g_dm && state == ST_PLAY) { char b[40]; if (dm_end) { panel(fb, 6, 30, 116, 52); shadowed(fb, g_fread, 64, 34, dm_end == 1 ? green : red, dm_end == 1 ? "YOU WIN" : dm_end == 2 ? "YOU LOSE" : "DISCONNECTED"); fmt(b, sizeof b, "YOU %d  RIVAL %d", dm_frags, dm_peer_frags); shadowed(fb, g_fmed, 64, 51, white, b); shadowed(fb, g_fmed, 64, 66, amber, "PRESS B FOR MENU"); } else if (dm_dead_t > 0) { vignette(fb, v_h, 24, 1, 1, 170); panel(fb, 18, 46, 92, 20); shadowed(fb, g_fread, 64, 49, red, "YOU DIED"); } return; }
    if (state == ST_DEAD) { char b[40]; panel(fb, 6, 22, 116, 70); shadowed(fb, g_fread, 64, 26, red, "YOU DIED"); fmt(b, sizeof b, "ON FLOOR %d", level + 1); shadowed(fb, g_fmed, 64, 45, grey, b); fmt(b, sizeof b, "SCORE %d", score); shadowed(fb, g_fmed, 64, 58, white, b); shadowed(fb, g_fmed, 64, 77, amber, "PRESS B FOR MENU"); }
}
