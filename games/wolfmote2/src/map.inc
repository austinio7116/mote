/* The map page: a plan of the floor inked on worn paper, growing as you explore. */
#define SEENC(x, z) ((x) >= 0 && (z) >= 0 && (x) < MW && (z) < MH && g_seen[z][x])
static int map_open(int x, int z) { return SEENC(x, z) && (g_wall[z][x] == 0 || g_wall[z][x] == 3); }
static int mh(int x, int y) { unsigned n = (unsigned)x * 374761393u + (unsigned)y * 668265263u; n = (n ^ n >> 13) * 1274126177u; return (int)((n ^ n >> 16) & 255); }
static inline uint16_t rgbk(int r, int g, int b, int k) { r = r * k >> 8; g = g * k >> 8; b = b * k >> 8; return RGB(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b); }
static void px_(uint16_t *fb, int x, int y, uint16_t c) { if ((unsigned)x < 128 && (unsigned)y < 128) fb[y * 128 + x] = c; }
static int door_kind(int x, int z) { int id = g_doorid[z][x]; return id < 0 ? 0 : g_dr[id].isexit ? 1 : g_dr[id].issilver ? 2 : 0; }
static void map_words(uint16_t *fb, uint16_t head, uint16_t name, uint16_t help, int in) {
    int y0 = in ? 2 : 0, y1 = in ? 114 : 116;
    if (g_dm) mote_ftextf(mote, fb, g_fmed, 2 + in, y0, head, "YOU %d  RIVAL %d", dm_frags, dm_peer_frags); const char *n = g_dm ? "" : GUN_NM[cur_w]; if (!g_dm) { char t[24]; fmt(t, sizeof t, "FLOOR %d", level + 1); if (mote_fontw(g_fmed, t) + mote_fontw(g_fmed, n) > 118 - 2 * in) fmt(t, sizeof t, "F%d", level + 1); mote_ftext(mote, fb, g_fmed, t, 2 + in, y0, head); } mote_ftext(mote, fb, g_fmed, n, 126 - in - mote_fontw(g_fmed, n), y0, name);
    mote_ftext(mote, fb, g_fmed, "<", 1 + in, y1, help); pic(fb, &gbar, cur_w, 9 + in, y1 + 1 - gbar.pad, 248, 248, 248, 128); mote_ftext(mote, fb, g_fmed, ">", 38 + in, y1, help); mote_ftext(mote, fb, g_fmed, "MENU: CLOSE", 126 - in - mote_fontw(g_fmed, "MENU: CLOSE"), y1, help);
}
static const uint8_t KEYPIC[5] = { 0x0C, 0x12, 0x0C, 0x04, 0x0C };
static void map_me(uint16_t *fb, float x, float y, uint16_t c, uint16_t edge) {      /* an arrowhead: you, and where you look */
    float s = sinf(yaw), k = cosf(yaw); for (int e = 1; e >= 0; e--) for (int j = -6; j <= 6; j++) for (int i = -6; i <= 6; i++) { float f = i * s - j * k, r = fabsf(i * k + j * s), g = e ? 1.1f : 0; if (f > -2.8f - g && f < 4.2f + g * 1.4f && r < (4.2f - f) * .50f + g && !(f < -1.2f - g && r < .9f - g)) px_(fb, (int)(x + i), (int)(y + j), e ? edge : c); }
}
static int soft(int x, int y, int s) { int X = x >> s, Y = y >> s, m = (1 << s) - 1, a = x & m, b = y & m; return ((mh(X, Y) * (m + 1 - a) + mh(X + 1, Y) * a) * (m + 1 - b) + (mh(X, Y + 1) * (m + 1 - a) + mh(X + 1, Y + 1) * a) * b) >> (2 * s); }
static void map_paper(uint16_t *fb) {
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { int n = soft(x, y, 5) / 2 + soft(x + 77, y + 31, 4) / 3 + soft(x + 9, y + 91, 2) / 9; int k = 214 + n / 5; int e = x < 127 - x ? x : 127 - x, f = y < 127 - y ? y : 127 - y; if (f < e) e = f; e -= soft(x, y, 3) / 90; if (e < 0) { fb[y * 128 + x] = RGB(22, 15, 12); continue; } if (e < 9) k -= (9 - e) * (9 - e) * 5 / 4; if (x == 63 || y == 63) k -= 10; if (x == 64 || y == 64) k += 9; fb[y * 128 + x] = rgbk(222, 190, 138, k); }
}
static void map_screen(uint16_t *fb) {
    const uint16_t ink = RGB(58, 34, 22), ink2 = RGB(118, 82, 54), redk = RGB(178, 34, 26), med = RGB(0, 112, 48); const int oy = 12 + (26 - MH) * 2;
    map_paper(fb); const int ox = (32 - MW) * 2;
    #define INK(X, Y, a) do { int i_ = (Y) * 128 + (X); int R = fb[i_] >> 11, G = fb[i_] >> 5 & 63, B = fb[i_] & 31; fb[i_] = (uint16_t)((R + ((7 - R) * (a) >> 4)) << 11 | (G + ((8 - G) * (a) >> 4)) << 5 | (B + ((3 - B) * (a) >> 4))); } while (0)
    for (int cz = 0; cz < MH; cz++) for (int cx = 0; cx < MW; cx++) {
        if (!g_seen[cz][cx]) continue; int X = ox + cx * 4, Y = oy + (MH - 1 - cz) * 4;
        if (map_open(cx, cz)) {      /* a floor is a little paler; dots where it goes on, not yet seen */
            if (g_wall[cz][cx]) continue; int no[4] = { !SEENC(cx - 1, cz), !SEENC(cx + 1, cz), !SEENC(cx, cz + 1), !SEENC(cx, cz - 1) };
            for (int b = 0; b < 4; b++) for (int a = 0; a < 4; a++) { int x = X + a, y = Y + b, k = y * 128 + x; fb[k] = (uint16_t)(fb[k] + ((fb[k] >> 11) < 30 ? 0x0800 : 0) + ((fb[k] >> 5 & 63) < 61 ? 0x0040 : 0)); if (((x + y) & 1) && ((a == 0 && no[0]) || (a == 3 && no[1]) || (b == 0 && no[2]) || (b == 3 && no[3]))) INK(x, y, 6); }
            continue; }
        /* a wall: a line of ink along the open side, short strokes behind it */
        int near[9], any = 0; for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) any |= near[(j + 1) * 3 + i + 1] = (i || j) && map_open(cx + i, cz - j); if (!any) continue;
        for (int b = 0; b < 4; b++) for (int a = 0; a < 4; a++) { int x = X + a, y = Y + b, d = 99; for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) if (near[(j + 1) * 3 + i + 1]) { int ddx = i < 0 ? a : i > 0 ? 3 - a : 0, ddy = j < 0 ? b : j > 0 ? 3 - b : 0, m = ddx > ddy ? ddx : ddy; if (m < d) d = m; }
            if (d == 0) INK(x, y, 15); else if (d < 4 && (x + y) % 3 == 0 && (mh(x, y) & 7)) INK(x, y, 8 - d * 2 + 1); } }
    for (int i = 0; i < g_ndr; i++) { int x = g_dr[i].ix, z = g_dr[i].iz; if (!SEENC(x, z)) continue; int X = ox + x * 4, Y = oy + (MH - 1 - z) * 4, k = door_kind(x, z), ax = door_axis(x, z); if (k == 1) { for (int j = 0; j < 4; j++) for (int q = 0; q < 4; q++) px_(fb, X + q, Y + j, (ax ? j : q) & 1 ? RGB(28, 96, 44) : RGB(110, 190, 108)); continue; } for (int q = -0; q < 4; q++) for (int j = 1; j < 3; j++) px_(fb, X + (ax ? q : j), Y + (ax ? j : q), k == 2 ? (q == 0 || q == 3 ? RGB(60, 78, 120) : RGB(160, 182, 214)) : (q == 0 || q == 3 ? ink : RGB(168, 92, 40))); }
    for (int i = 0; i < g_nsc; i++) { int t = g_sc[i].type, X = (int)g_sc[i].x, Z = (int)g_sc[i].z; if (!g_seen[Z][X]) continue; int x = ox + X * 4 + 1, y = oy + (MH - 1 - Z) * 4 + 1; if (t == SC_PILLAR || t == SC_PILLAR2 || t == SC_KNIGHT) { px_(fb, x, y, ink2); px_(fb, x + 1, y, ink2); px_(fb, x, y + 1, ink2); px_(fb, x + 1, y + 1, ink2); } else if (t == SC_CRATES || t == SC_BARREL || t == SC_WBARREL) { px_(fb, x, y, ink2); px_(fb, x + 1, y + 1, ink2); } }
    for (int i = 0; i < g_npk; i++) { Pickup *p = &g_pk[i]; int X = (int)p->x, Z = (int)p->z; if (p->taken || !g_seen[Z][X]) continue; int x = ox + X * 4, y = oy + (MH - 1 - Z) * 4;
        if (p->type == PK_KEY || p->type == PK_KEY2) { uint16_t c = p->type == PK_KEY ? RGB(196, 122, 0) : RGB(72, 96, 150); static const char K[5][8] = { " ##    ", "#  ####", "#  # ##", " ##    " }; for (int j = 0; j < 4; j++) for (int q = 0; q < 7; q++) if (K[j][q] == '#') px_(fb, x - 1 + q, y + j, c); continue; }
        if (p->type == PK_TREAS) { px_(fb, x + 1, y + 1, RGB(210, 140, 10)); px_(fb, x + 2, y + 1, RGB(240, 180, 40)); px_(fb, x + 1, y + 2, RGB(170, 104, 0)); px_(fb, x + 2, y + 2, RGB(210, 140, 10)); } else if (p->type == PK_HEALTH || p->type == PK_HEALTH2) { px_(fb, x + 1, y, med); px_(fb, x, y + 1, med); px_(fb, x + 1, y + 1, med); px_(fb, x + 2, y + 1, med); px_(fb, x + 1, y + 2, med); } else { px_(fb, x + 1, y + 1, RGB(40, 70, 120)); px_(fb, x + 2, y + 1, RGB(40, 70, 120)); px_(fb, x + 1, y + 2, RGB(40, 70, 120)); px_(fb, x + 2, y + 2, RGB(40, 70, 120)); } }
    for (int i = 0; i < g_nen; i++) { Enemy *e = &g_en[i]; int X = (int)e->x, Z = (int)e->z; if (e->type != EN_BOSS || !e->alive || !SEENC(X, Z)) continue; static const char S[7][8] = { " ##### ", "#######", "#  #  #", "#  #  #", "### ###", " ##### ", " # # # " }; for (int j = 0; j < 7; j++) for (int q = 0; q < 7; q++) if (S[j][q] == '#') px_(fb, ox + X * 4 - 1 + q, oy + (MH - 1 - Z) * 4 - 1 + j, ink); }      /* the boss, once its room is known */
    if (g_dm && rp_hp > 0) map_me(fb, ox + rp_x * 4, oy + (MH - rp_z) * 4, RGB(30, 50, 110), RGB(222, 190, 138));
    map_me(fb, ox + px * 4, oy + (MH - pz) * 4, redk, RGB(240, 214, 164)); map_words(fb, redk, ink, RGB(92, 58, 36), 3);
}
