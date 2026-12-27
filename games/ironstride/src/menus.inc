/* Ironstride — how the screens between missions look (part of merc.c): a mech in the hangar, or the land outside with your lance walking through it, and the words on a dark screen below. */
#include "helmets.h"
static const uint16_t COL[6] = { RGB(232, 240, 240), RGB(132, 158, 164), RGB(120, 255, 150), RGB(255, 204, 80), RGB(255, 108, 88), RGB(255, 204, 80) };
#define AMB RGB(255, 200, 60)
static int s_ptop = 128;                    /* where the words begin */
static int land(void) { return s_sc == SC_OFFER || s_sc == SC_EVENT || s_sc == SC_EVRES || s_sc == SC_WORLD || s_sc == SC_DEBRIEF || s_sc == SC_END; }
static int s_mark, s_mx, s_my;
/* the land outside: your mech on the march, the camera going along beside it, a new place for it now and then; or what the event or the contract is about */
static NOINL void land_scene(void) {
    static const float C[4][3] = { { 13, 1.6f, -19 }, { -20, 3, -7 }, { 11, 9, 21 }, { -12, 1.2f, -20 } }; float t = s_spin / 0.6f, v = 7, run = 96; int lap = (int)(t * v / run); float z = run * 0.5f - fmodf(t * v, run); const float *c = C[lap & 3];
    BayMech *mine = g_co.lance[0] < NBAY && g_co.bay[g_co.lance[0]].used ? &g_co.bay[g_co.lance[0]] : 0; static BayMech foe; int still = -1, wreck = 0, side = 0;
    if (s_sc == SC_OFFER && s_offer[s_off].type == M_BOSS) { still = BOSS[s_offer[s_off].boss & 3].chassis; side = 1; }
    if (s_sc == SC_EVENT) { if (s_ev == 2 || s_ev == 12) { still = CH_LANCER + (int)(g_co.run.seed % 3); wreck = 1; side = 1; } if (s_ev == 7 || s_ev == 0) { still = CH_LANCER; side = 1; } if (s_ev == 8) { still = CH_WARDEN; side = 1; } if (s_ev == 3 || s_ev == 14) { still = CH_VAGRANT; side = 2; } }
    if (s_sc == SC_END && !s_end_why) { still = BOSS[g_co.run.world & 3].chassis; side = 1; }
    if (still >= 0) { z = 0; static const float S[3] = { 15, 1.4f, -21 }; c = S; }
    float a = still >= 0 ? sinf(t * 0.12f) * 0.5f : 0, ca = cosf(a), sa = sinf(a); Vec3 at0 = v3(0, world_h(0, z), z), eye = v3(c[0] * ca + c[2] * sa, 0, z - c[0] * sa + c[2] * ca); eye.y = fmaxf(world_h(eye.x, eye.z) + 0.8f, at0.y + c[1] + (wreck ? 5 : 0));
    Vec3 tgt = v3_add(at0, v3(0, wreck ? 1.5f : 5.2f, 0)), fw = v3_norm(v3_sub(tgt, eye)), r = v3_norm(v3_cross(v3(0, 1, 0), fw)); Mat3 cam; cam.r[0] = r; cam.r[1] = v3_cross(fw, r); cam.r[2] = fw;
    int top = s_ptop < 40 ? 40 : s_ptop > 100 ? 100 : s_ptop; V.tanh = 0.48f * 62 / clampf(top - 14, 30, 62); cam = pitch_frame(cam, -atanf((64 - (14 + top) * 0.5f) / (64 / V.tanh)));
    V.pos = eye; V.b = cam; g_api->scene_camera(&cam, eye, 2 * atanf(V.tanh) * 180 / PI); world_view(); world_draw(); float ph = t * 3.6f;
    if (still >= 0) { bay_stock(&foe, still, 0); mech_draw_bay(&foe, side, at0, PI - 0.35f + (still >= 0 && !wreck ? sinf(t * 0.5f) * 0.15f : 0), 0, 0, wreck, -1, 0); return; }
    if (mine) mech_draw_bay(mine, 0, at0, PI, ph + 0.01f, 0, 0, -1, 0);
    for (int k = 1; k < 4; k++) if (g_co.lance[k] < NBAY && bay_ready(&g_co.bay[g_co.lance[k]])) { Vec3 p = v3(k == 2 ? 15 : -15, 0, z + 13 + (k == 3) * 14); p.y = world_h(p.x, p.z); mech_draw_bay(&g_co.bay[g_co.lance[k]], 0, p, PI, ph + k, 0, 0, -1, 0); }
}
void merc_scene(float dt) {
    (void)dt; g_indoor = 0; s_mark = 0;
    if (s_sc == SC_TITLE) { title_scene(); return; } if (land()) { land_scene(); return; }
    g_indoor = 1; static Mat3 I; I = yaw_frame(0); Vec3 keep = V.sun; V.sun = v3_norm(v3(-0.45f, 0.72f, -0.55f)); V.pos = v3(0, 2.2f, 0); V.b = I; V.tanh = 64 / 137.0f; g_api->scene_camera(&I, V.pos, 2 * atanf(V.tanh) * 180 / PI);
    if (s_sc != SC_MAP && s_view) {
        if (s_showw >= 0) { float L = weapon_len(s_showw); if (L < 0.4f) L = 0.4f; weapon_draw_at(s_showw, v3(-1.55f, 3.62f, 12), s_spin * 1.4f + 2.2f, -0.12f, 2.5f / fmaxf(L, 1.8f)); }
        else if (s_show >= 0) {
            static const float SY[NSEC] = { 0.3f, 0.25f, 0.75f, -0.75f, 0.8f, -0.8f, 0, 0 }; float t = CHASSIS[s_show].tons, tall = 9.2f + t * 0.021f, yaw = PI + (s_sc == SC_LOAD || s_sc == SC_PICKW ? 0 : s_spin); static float s_y; int hi = s_sc == SC_LOAD && s_sel < s_n ? s_tag[s_sel] : -1; Vec3 mz;
            if (hi >= 0) { float w = -SY[CHASSIS[s_show].hp[hi].sec]; s_y += (w - s_y) * 0.15f; yaw = PI + s_y; }
            mech_draw_bay(&s_shb, 0, v3(-3.07f, s_wreck ? 0.3f : 0, 30), yaw, 0, tall, 0, hi, hi >= 0 ? &mz : 0); if (hi >= 0 && mz.z > 1) { s_mark = 1; s_mx = 64 + (int)(137 * mz.x / mz.z); s_my = 64 - (int)(137 * (mz.y - 2.2f) / mz.z); }
        }
    }
    V.sun = keep;
}

/* ------------------------------------------------------------ drawing */
static void bar(uint16_t *fb, int x, int y, int w, float f, uint16_t c) { f = clampf(f, 0, 1); for (int i = 0; i < w; i++) { int on = i < (int)(w * f + 0.5f); if (i % 4 == 3) continue; for (int j = 0; j < 3; j++) fb[(y + j) * 128 + x + i] = on ? (j == 0 ? mix565(c, 0xFFFF, 10) : c) : RGB(28, 44, 50); } }
static void shade(uint16_t *fb, int x, int y, int w, int h, uint16_t c, int k) { for (int j = y < 0 ? 0 : y; j < y + h && j < 128; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < 128; i++) fb[j * 128 + i] = mix565(fb[j * 128 + i], c, k); }
static void stat(uint16_t *fb, int y, const char *n, float f, uint16_t c) { hud_ink(fb, 84, y, COL[C_DIM], n, 1); bar(fb, 84, y + 6, 40, f, c); }
static NOINL void stats(uint16_t *fb) {      /* on the wall beside the mech, or the weapon */
    if (s_showw >= 0) { const WeaponDef *w = &WEAPON[s_showw]; float dps = w->dmg * w->salvo; char b[12]; shade(fb, 80, 16, 48, 44, RGB(6, 14, 18), 20);
        stat(fb, 18, "DAMAGE", dps / 26, COL[C_BAD]); stat(fb, 29, "RANGE", w->range / 640, RGB(110, 200, 255)); stat(fb, 40, "HEAT", w->heat / 0.24f, RGB(255, 160, 60)); int t = (int)(w->tons * 2 + 0.5f); fmt(b, sizeof b, t & 1 ? "%d.5 TONS" : "%d TONS", t / 2); hud_ink(fb, 84, 52, COL[C_WHITE], b, 1); return; }
    if (s_show < 0 || s_sc == SC_SALVAGE) return; const ChassisDef *c = &CHASSIS[s_show]; char b[24]; int a = 0; for (int s = 0; s < NSEC; s++) a += s_shb.armor[s]; shade(fb, 80, 16, 48, 57, RGB(6, 14, 18), 20);
    hud_ink(fb, 84, 18, AMB, CLASSN[c->cls], 1); stat(fb, 27, "SPEED", c->speed / 30, RGB(110, 200, 255)); stat(fb, 38, "ARMOUR", a / 370.0f, COL[C_GOOD]); stat(fb, 49, "COOLING", c->sinks / 19.0f, RGB(110, 230, 220)); float t = bay_tons(&s_shb); fmt(b, sizeof b, "GUNS %d/%d", (int)(t + 0.5f), (int)c->payload); hud_ink(fb, 84, 61, t > c->payload ? COL[C_BAD] : COL[C_DIM], b, 1); fmt(b, sizeof b, "WEIGHT %dT", (int)c->tons); hud_ink(fb, 84, 68, COL[C_DIM], b, 1);
}
static void frac(const BayMech *b, float *f) { const ChassisDef *c = &CHASSIS[b->chassis]; for (int s = 0; s < NSEC; s++) f[s] = b->inner[s] ? (b->armor[s] + b->inner[s]) / (float)(c->armor[s] + c->inner[s]) : -1; }
static void helmet(uint16_t *fb, int x, int y, int who) { g_api->blit(fb, &helmets_img, x, y, who * 24, 0, 24, 24, 0, 0, 128); }
static NOINL void card(uint16_t *fb, int y, int tag, int on) {      /* 27 high */
    const MoteFont *F = g_api->ui_font(MOTE_FONT_MED); char b[24]; Pilot *p = 0; Pilot hire; const BayMech *m = 0; const char *l2 = 0;
    if (s_sc == SC_LANCE) { if (tag) p = lance_pilot(tag); int k = g_co.lance[tag]; if (k < NBAY && g_co.bay[k].used) m = &g_co.bay[k]; l2 = m ? CHASSIS[m->chassis].name : "NO MECH"; }
    else if (s_sc == SC_PILOTS) p = &g_co.pilot[tag]; else { memset(&hire, 0, sizeof hire); hire.name = s_mkt.pil[tag]; hire.skill = s_mkt.pskill[tag]; p = &hire; }
    shade(fb, 2, y + 1, 26, 25, RGB(20, 40, 48), 24); if (p) helmet(fb, 3, y + 1, p->name); else if (s_sc == SC_LANCE && !tag) { for (int i = 0; i < 9; i++) for (int j = -i / 2; j <= i / 2; j++) fb[(y + 8 + i) * 128 + 15 + j] = AMB; }
    const char *who = s_sc == SC_LANCE && !tag ? "YOU" : p ? PNAME[p->name] : "NO PILOT"; mote_ftext(g_api, fb, F, who, 32, y, p || !tag ? COL[on ? C_HEAD : C_WHITE] : COL[C_DIM]);
    if (l2) { hud_ink(fb, 32, y + 13, m ? COL[C_WHITE] : COL[C_DIM], l2, 0); if (m) { int h = bay_health(m); bar(fb, 32, y + 20, 56, h / 100.0f, h > 66 ? COL[C_GOOD] : h > 35 ? COL[C_WARN] : COL[C_BAD]); float f[NSEC]; frac(m, f); hud_figure(fb, 101, y, m->chassis, f, 0); } return; }
    bar(fb, 32, y + 20, 56, p->skill / 100.0f, RGB(110, 200, 255)); if (s_sc == SC_HIRE) { char q[10]; money(q, sizeof q, 4000 + p->skill * 220); fmt(b, sizeof b, "SKILL %d", p->skill); hud_ink(fb, 32, y + 13, COL[C_DIM], b, 0); mote_ftext(g_api, fb, F, q, 122 - mote_fontw(F, q), y + 7, 4000 + p->skill * 220 > g_co.cr ? COL[C_BAD] : AMB); }
    else { fmt(b, sizeof b, p->hurt ? "HURT: OUT FOR %d" : "SKILL %d", p->hurt ? p->hurt : p->skill); hud_ink(fb, 32, y + 13, COL[p->hurt ? C_BAD : C_DIM], b, 0); fmt(b, sizeof b, "%d KILL%s", p->kills, p->kills == 1 ? "" : "S"); hud_ink(fb, 124 - hud_textw(b), y + 20, COL[C_WHITE], b, 0); }
}
static void header(uint16_t *fb, const char *title, int solid) {
    const MoteFont *F = g_api->ui_font(MOTE_FONT_MED); for (int y = 0; y < 14; y++) for (int x = 0; x < 128; x++) { int k = y == 0 ? 20 : y == 13 ? 2 : 11 - y / 2; uint16_t c = RGB(k * 7, k * 8, k * 9); if (y > 10 && y < 13 && !(((x + y) >> 2) & 1)) c = RGB(170, 120, 24); else if (y > 10 && y < 13) c = RGB(16, 16, 18); fb[y * 128 + x] = c; } (void)solid;
    mote_ftext(g_api, fb, F, title, 4, 0, RGB(10, 12, 14)); mote_ftext(g_api, fb, F, title, 3, -1, AMB);
    if (s_sc != SC_START && s_sc != SC_END) { static float cr = -1; if (cr < 0 || fabsf(cr - g_co.cr) < 40 || s_age <= 0) cr = (float)g_co.cr; else cr += (g_co.cr - cr) * 0.14f; char m[12], t[16]; money(m, sizeof m, (int32_t)cr); fmt(t, sizeof t, "CR %s", m); int w = hud_textw(t); if (3 + mote_fontw(F, title) + 6 + w < 126) hud_ink(fb, 125 - w, 3, RGB(200, 255, 210), t, 0); else if (s_view || land()) { shade(fb, 124 - w, 15, w + 4, 8, RGB(6, 14, 18), 22); hud_ink(fb, 126 - w, 16, RGB(200, 255, 210), t, 0); } }
}
static int rowh(int i) { return s_kind[i] == R_TEXT ? 10 : s_kind[i] == R_SMALL ? 8 : s_kind[i] == R_CARD ? 27 : s_kind[i] == R_BTN ? (i && s_kind[i - 1] == R_BTN ? 0 : 14) : 12; }
static NOINL void row(uint16_t *fb, int i, int y) {
    const MoteFont *F = g_api->ui_font(MOTE_FONT_MED); int on = i == s_sel && s_tag[i] >= 0, h = rowh(i), small = s_kind[i] == R_SMALL; char l[40]; strcpy(l, s_line[i]); uint16_t c = COL[s_col[i]];
    if (s_kind[i] == R_BTN) { int k = s_tag[i] - 1, x = 3 + k * 42, w = 38; static const uint8_t W[3] = { 50, 28, 40 }; x = k == 0 ? 2 : k == 1 ? 54 : 84; w = W[k]; shade(fb, x, y + 1, w, 12, on ? RGB(190, 130, 20) : RGB(30, 60, 66), on ? 26 : 20); if (on) for (int q = x; q < x + w; q++) fb[(y + 1) * 128 + q] = RGB(255, 236, 160); mote_ftextc(g_api, fb, F, x + w / 2, y + 1, on ? RGB(255, 250, 230) : c, l); return; }
    if (on) { for (int j = y; j < y + h && j < 128; j++) for (int x = 0; x < 128; x++) fb[j * 128 + x] = x < 2 ? AMB : mix565(fb[j * 128 + x], RGB(40, 150, 140), 18 - x / 9); }
    if (s_kind[i] == R_CARD) { card(fb, y, s_tag[i], on); return; }
    char *r = strchr(l, '\t'), *mid = strchr(l, '|'); if (r) *r++ = 0; if (mid) *mid++ = 0; int y1 = y + (h - 5) / 2, big = !small;
    if (big && mote_fontw(F, l) + (r ? mote_fontw(F, r) + 6 : 0) > 121) big = 0;
    if (big) mote_ftext(g_api, fb, F, l, 4, y + (h - 12) / 2 - (h == 10), c); else hud_ink(fb, 4, y1, mid ? COL[C_DIM] : c, l, 0); if (mid) hud_ink(fb, 36, y1, c, mid, 0);
    if (r) { if (!small) mote_ftext(g_api, fb, F, r, 124 - mote_fontw(F, r), y + (h - 12) / 2 - (h == 10), s_tag[i] >= 0 && s_col[i] == C_WHITE ? AMB : c); else hud_ink(fb, 124 - hud_textw(r), y1, AMB, r, 0); }
#ifdef MOTE_HOST
    if (getenv("IRON_FIT")) { int w = big ? mote_fontw(F, l) + (r ? mote_fontw(F, r) + 6 : 0) : (mid ? 32 + hud_textw(mid) : hud_textw(l)) + (r ? (small ? hud_textw(r) : mote_fontw(F, r)) + 4 : 0); if (w > 121) fprintf(stderr, "TOO WIDE %d: screen %d: %s\n", w, s_sc, s_line[i]); }
#endif
}
void merc_overlay(uint16_t *fb) {
#ifdef MOTE_HOST
    if (getenv("IRON_NOUI")) return;
#endif
    if (s_sc == SC_MAP) { map_overlay(fb); return; }
    const MoteFont *F = g_api->ui_font(MOTE_FONT_MED);
    if (s_sc == SC_TITLE) {                    /* over the picture: outlined words, the chosen one amber */
        const MoteImage *lg = logo_img(); g_api->blit(fb, lg, (128 - lg->w) / 2, 4, 0, 0, lg->w, lg->h, 0, 0, 128);
        for (int i = 0; i < s_n; i++) { int y = 113 - (s_n - 1 - i) * 13, w = mote_fontw(F, s_line[i]); if (i == s_sel) { shade(fb, 64 - w / 2 - 8, y, w + 16, 13, RGB(150, 90, 10), 20); for (int x = 64 - w / 2 - 8; x < 64 + w / 2 + 8; x++) fb[y * 128 + x] = RGB(255, 220, 130); } else shade(fb, 64 - w / 2 - 8, y, w + 16, 13, RGB(8, 12, 16), 18); mote_ftextc(g_api, fb, F, 64, y + 1, i == s_sel ? RGB(255, 246, 214) : COL[C_WHITE], s_line[i]); }
        return;
    }
    int H = 0, foot = s_foot[0] || s_note_t > 0 ? 9 : 2, cards = s_n && s_kind[0] == R_CARD; for (int i = 0; i < s_n; i++) H += rowh(i);
    int least = cards ? 14 : s_view ? (s_sc == SC_LOAD ? 76 : s_sc == SC_SALVAGE ? 62 : s_sc == SC_HQ || s_sc == SC_MARKET ? 42 : 76) : 40, top = 128 - foot - H - 3; if (top < least) top = least; if (s_showw >= 0) top = 62; s_ptop = top;
    { int in = (int)(clampf(1 - s_age / 0.16f, 0, 1) * 30); top += in; }
    if (s_view && !cards && (s_showw >= 0 || s_ptop >= 74)) stats(fb);
    if (s_mark && ((int)(s_spin * 6) & 1)) for (int a = 0; a < 4; a++) { int dx = a & 1 ? 1 : -1, dy = a & 2 ? 1 : -1; for (int k = 0; k < 3; k++) { int x = s_mx + dx * (5 - k), y = s_my + dy * 5; if (x > 0 && x < 127 && y > 14 && y < top) fb[y * 128 + x] = AMB; x = s_mx + dx * 5; y = s_my + dy * (5 - k); if (x > 0 && x < 127 && y > 14 && y < top) fb[y * 128 + x] = AMB; } }
    for (int y = top; y < 128; y++) for (int x = 0; x < 128; x++) { int e = y - top, cut = 4 - e; if (cut > 0 && (x < cut || x > 127 - cut)) continue; fb[y * 128 + x] = e == 0 || (cut > 0 && (x == cut || x == 127 - cut)) ? RGB(120, 150, 150) : e == 1 ? RGB(10, 18, 20) : mix565(fb[y * 128 + x], y & 1 ? RGB(6, 18, 22) : RGB(10, 28, 32), 29); }
    header(fb, s_title, 1);
    int area = 128 - foot - top - 2, y = 0, sy = 0; static int s_yoff; for (int i = 0; i < s_sel; i++) sy += rowh(i); int sh = s_n ? rowh(s_sel) : 0; if (s_kind[s_sel] == R_BTN) { while (s_sel > 0 && rowh(s_sel) == 0) break; sh = 14; sy = H - 14; }
    if (s_age < 0.02f || H <= area) s_yoff = 0; if (sy < s_yoff) s_yoff = sy; if (sy + sh > s_yoff + area) s_yoff = sy + sh - area; if (s_sel > 0 && s_tag[s_sel - 1] < 0 && s_yoff == sy && H > area) s_yoff = sy - rowh(s_sel - 1); if (s_yoff < 0) s_yoff = 0;
    int by = 0; for (int i = 0; i < s_n; i++) { int h = rowh(i); if (h) by = y; int q = by - s_yoff; if (q >= 0 && q + (h ? h : 14) <= area + 1) row(fb, i, top + 2 + q); y += h; }
    if (y - s_yoff > area + 1) for (int k = 0; k < 3; k++) for (int j = -(2 - k); j <= 2 - k; j++) fb[(128 - foot - 3 + k) * 128 + 122 + j] = AMB;
    if (s_yoff > 0) for (int k = 0; k < 3; k++) for (int j = -k; j <= k; j++) fb[(top + 3 + k) * 128 + 122 + j] = AMB;
    if (s_note_t > 0) { shade(fb, 0, 114, 128, 14, RGB(130, 26, 20), 29); for (int x = 0; x < 128; x++) fb[114 * 128 + x] = RGB(255, 130, 110); mote_ftextc(g_api, fb, F, 64, 115, 0xFFFF, s_note); }
    else if (s_foot[0]) hud_ink(fb, 4, 121, COL[C_DIM], s_foot, 0);
}

/* ------------------------------------------------------------ the map: the country from above, the places on it, the roads between */
static const char *const PIC[N_NTYPE][9] = {
    { "....#....", "..#####..", ".#..#..#.", ".#.....#.", "###.#.###", ".#.....#.", ".#..#..#.", "..#####..", "....#...." }, { "..#####..", ".#######.", ".#..#..#.", ".#..#..#.", ".###.###.", "..#####..", "..#.#.#..", ".........", "##.###.##" },
    { "..####...", ".##..##..", ".....##..", "....##...", "...##....", "...##....", ".........", "...##....", "...##...." }, { "....#....", "..#####..", ".##.#....", ".##.#....", "..#####..", "....#.##.", "....#.##.", "..#####..", "....#...." },
    { "..#...#..", ".##...##.", ".##...##.", ".#######.", "..#####..", "...###...", "...###...", "...###...", "...###..." }, { "#.......#", "##.###.##", "#########", ".#######.", ".#..#..#.", ".##.#.##.", "..#####..", "..#.#.#..", "...#.#..." } };
static uint8_t s_rel[64 * 96]; static uint32_t s_relof;
static float bump(float x, float y, uint32_t s) { int xi = (int)floorf(x), yi = (int)floorf(y); float u = x - xi, v = y - yi; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
#define HB(i, j) ((hash32((uint32_t)((xi + (i)) * 7919 + (yi + (j)) * 104729) + s) & 255) / 255.0f)
    return (HB(0, 0) * (1 - u) + HB(1, 0) * u) * (1 - v) + (HB(0, 1) * (1 - u) + HB(1, 1) * u) * v; }
static NOINL void relief(uint32_t s) { for (int y = 0; y < 96; y++) for (int x = 0; x < 64; x++) { float h = bump(x / 15.0f, y / 15.0f, s) * 0.6f + bump(x / 6.0f, y / 6.0f, s + 9) * 0.28f + bump(x / 2.6f, y / 2.6f, s + 31) * 0.12f; s_rel[y * 64 + x] = (uint8_t)(h * 255); } s_relof = s; }
static void pic(uint16_t *fb, int x, int y, int ty, uint16_t c) { for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) if (PIC[ty][j][i] == '#') { int Y = y - 4 + j; if (Y >= MAPTOP && Y < MAPBOT) fb[Y * 128 + x - 4 + i] = c; } }
static void dot(uint16_t *fb, int x, int y, uint16_t c) { if ((unsigned)x < 128 && y >= MAPTOP && y < MAPBOT) fb[y * 128 + x] = c; }
static NOINL void map_overlay(uint16_t *fb) {
    Run *r = &g_co.run; static const uint16_t NC[N_NTYPE] = { RGB(232, 236, 244), RGB(255, 110, 84), RGB(120, 220, 255), RGB(255, 208, 70), RGB(120, 255, 146), RGB(255, 70, 60) };
    const Biome *B = &BIOME[r->order[r->world & 3] % NBIOME]; uint32_t want_s = hash32(r->seed + r->world * 77u) | 1; if (s_relof != want_s) relief(want_s); s_view = 0;
    int cols[MAP_W], n = run_next(cols); if (s_mapsel >= n) s_mapsel = 0; int us = (int)(g_api->micros() / 1000), blink = (us / 250) & 1;
    { int focus = r->row == 255 ? 0 : r->pending ? r->row : r->row + 1; if (focus > MAP_ROWS - 1) focus = MAP_ROWS - 1; float maxs = (MAP_ROWS - 1) * ROWH - (MAPBOT - MAPTOP - 22), base = focus * ROWH - 30; s_peek = clampf(s_peek, -base, maxs - base); float want = clampf(base + s_peek, 0, maxs); s_scroll += (want - s_scroll) * 0.2f; if (fabsf(want - s_scroll) < 0.5f) s_scroll = want; }
    uint16_t pal[24]; for (int k = 0; k < 24; k++) { const uint8_t *a = k < 12 ? B->low : B->mid, *b = k < 12 ? B->mid : B->high; int t = k < 12 ? k * 2 : (k - 12) * 2; float lit = 0.40f + 0.012f * k; pal[k] = (uint16_t)RGB((int)((a[0] + (b[0] - a[0]) * t / 24) * lit), (int)((a[1] + (b[1] - a[1]) * t / 24) * lit), (int)((a[2] + (b[2] - a[2]) * t / 24) * lit)); }
    for (int y = MAPTOP; y < MAPBOT; y++) { int v = (y - (int)s_scroll + 2048), v2 = (v >> 1) % 96, up = (v2 + 95) % 96; for (int x = 0; x < 128; x++) { int i = x >> 1, h = s_rel[v2 * 64 + i], h0 = s_rel[up * 64 + (i ? i - 1 : 0)], k = (h - 60) * 24 / 150; if (k < 0) k = 0; if (k > 23) k = 23; uint16_t c = pal[k]; int d = h - h0; if (d > 3) c = scale565(c, 26); else if (d < -3) c = mix565(c, RGB(255, 246, 220), 4); if ((h / 24) != (h0 / 24)) c = scale565(c, 27); if ((x & 31) == 0 || (v & 31) == 0) c = mix565(c, RGB(140, 190, 190), 3); fb[y * 128 + x] = c; } }
    /* the roads: dotted; the one you took solid, and those open to you marching */
    for (int row = 0; row < MAP_ROWS - 1; row++) for (int c = 0; c < r->n[row]; c++) for (int j = 0; j < r->n[row + 1]; j++) {
        if (!(r->node[row][c].links >> j & 1)) continue; int x0, y0, x1, y1; node_xy(row, c, &x0, &y0); node_xy(row + 1, j, &x1, &y1); int trod = r->path[row] == c && r->path[row + 1] == j, open = r->row == row && r->col == c && !r->pending; y0 -= 6; y1 += 6; float L = sqrtf((float)((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0))); int m = (int)(L + 0.5f);
        for (int k = 0; k <= m; k++) { int x = x0 + (x1 - x0) * k / m, y = y0 + (y1 - y0) * k / m; int on = trod || (open ? ((k * 2 - us / 60) & 7) < 4 : (k & 3) < 2); if (!on) continue; dot(fb, x + 1, y + 1, RGB(10, 12, 14)); dot(fb, x, y, trod ? AMB : open ? RGB(255, 246, 214) : RGB(150, 156, 150)); }
    }
    for (int row = 0; row < MAP_ROWS; row++) for (int c = 0; c < r->n[row]; c++) {
        int x, y; node_xy(row, c, &x, &y); int ty = r->node[row][c].type; if (y < MAPTOP - 8 || y > MAPBOT + 8) continue;
        int done = r->path[row] == c && (row < r->row || (row == r->row && !r->pending)), here = row == r->row && c == r->col && r->row != 255, can = 0, sel = 0; for (int k = 0; k < n; k++) if ((r->row == 255 ? 0 : r->row + 1) == row && cols[k] == c) { can = 1; sel = k == s_mapsel; }
        int past = r->row != 255 && row <= r->row && !here && !done, chosen = (sel && !r->pending) || (here && r->pending); uint16_t col = past ? RGB(96, 100, 100) : NC[ty], plate = done && !here ? RGB(96, 74, 22) : chosen ? RGB(84, 66, 20) : past ? RGB(30, 32, 34) : RGB(16, 22, 28);
        for (int j = -7; j <= 7; j++) for (int i = -7; i <= 7; i++) { int q = abs(i) + abs(j), e = q > 10 || abs(i) > 6 + 1 || abs(j) > 6 + 1; if (e) continue; int rim = q == 10 || abs(i) == 7 || abs(j) == 7; dot(fb, x + i, y + j, rim ? (chosen ? (blink ? AMB : RGB(255, 246, 214)) : can ? RGB(255, 246, 214) : RGB(6, 8, 10)) : abs(i) == 6 || abs(j) == 6 || q == 9 ? scale565(col, 18) : plate); }
        pic(fb, x, y, ty, done && !here ? scale565(col, 22) : col);
        if (here && !r->pending) for (int k = 0; k < 4; k++) for (int j = -k; j <= k; j++) { int Y = y - 9 - k - ((us / 200) & 1); dot(fb, x + j, Y, k == 3 || abs(j) == k ? RGB(20, 14, 4) : AMB); }
        if (chosen) {
            char d[40], e[40]; if (ty == N_CONTRACT || ty == N_ELITE) { Contract cc; run_contract(row, c, &cc); char p[10]; money(p, sizeof p, cc.pay); fmt(d, sizeof d, "%s", MISSION_NAME[cc.type]); fmt(e, sizeof e, "%s, LEVEL %d, PAYS %s", ty == N_ELITE ? "ELITE" : "CONTRACT", cc.diff, p); }
            else if (ty == N_BOSS) { fmt(d, sizeof d, "%s", BOSS[r->world & 3].name); fmt(e, sizeof e, "BEAT IT TO LEAVE THIS WORLD"); } else if (ty == N_EVENT) { fmt(d, sizeof d, "UNKNOWN"); fmt(e, sizeof e, "SOMETHING ON THE ROAD"); }
            else if (ty == N_MARKET) { fmt(d, sizeof d, "MARKET"); fmt(e, sizeof e, "BUY, SELL, HIRE PILOTS"); } else { fmt(d, sizeof d, "WORKSHOP"); fmt(e, sizeof e, "FREE REPAIRS FOR EVERY MECH"); }
            g_api->draw_rect(fb, 0, MAPBOT, 128, 128 - MAPBOT, RGB(8, 22, 26), 1, 0, 128); for (int q = 0; q < 128; q++) fb[MAPBOT * 128 + q] = RGB(120, 150, 150); mote_ftextc(g_api, fb, g_api->ui_font(MOTE_FONT_MED), 64, MAPBOT + 1, NC[ty], d); hud_ink(fb, 64 - hud_textw(e) / 2, 121, COL[C_WHITE], e, 0);
        }
    }
    char t[32]; fmt(t, sizeof t, "%d. %s", r->world + 1, B->name); header(fb, t, 1);
    { int fit = 0, all = 0; for (int i = 0; i < NBAY; i++) if (g_co.bay[i].used) { all++; fit += bay_ready(&g_co.bay[i]); } shade(fb, 0, 14, 128, 8, RGB(8, 16, 20), 26); fmt(t, sizeof t, "MECHS %d/%d", fit, all); hud_ink(fb, 3, 15, COL[fit < all ? C_WARN : C_DIM], t, 0); hud_ink(fb, 125 - hud_textw("B COMPANY  LB KEY"), 15, COL[C_DIM], "B COMPANY  LB KEY", 0); }
    if (s_key) { shade(fb, 8, 26, 112, 80, RGB(6, 18, 22), 30); g_api->draw_rect(fb, 8, 26, 112, 80, RGB(120, 150, 150), 0, 0, 128); static const char *const KN[N_NTYPE] = { "CONTRACT", "HARDER, PAYS MORE", "SOMETHING UNKNOWN", "MARKET", "FREE REPAIRS", "THE WARLORD" }; for (int k = 0; k < N_NTYPE; k++) { int y = 35 + k * 12; pic(fb, 19, y, k, NC[k]); hud_ink(fb, 30, y - 2, COL[C_WHITE], KN[k], 0); } }
}
