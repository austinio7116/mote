/* Menus, cards and everything laid over the course. */
enum { T_PLAY, T_GOON, T_GOON2, T_MAKE, T_HOLES, T_CAREER, T_EVENT, T_CUP, T_BEST, T_TOUR, T_WHO, T_HELP, T_AWARDS, T_STATS };      /* the tiles of the front page; the round that is on comes above them */
static __typeof__(s_sv) s_keep;      /* the round, while a single hole is practised */
static void set_light(int d) {      /* the same hole at another time of day; kept until it is changed again */
    s_light = (s_light + d + NLIGHT) % NLIGHT; shades(); hole_paint(); find_bursts(); relief_all(); s_sv.light = s_light + 1; if (s_prac) { s_keep.light = s_sv.light; s_keep.magic = MAGIC; mote->save(0, &s_keep, sizeof s_keep); } else save();
}
static void front_on(void) { s_view.v = V_MAIN; s_view.ix = 84; s_view.iy = 0; }      /* the page over it may be another one by now */
static int run_on(void);
static void front_load(void); static void front(void) { s_state = ST_TITLE; s_golfer = s_sv.pick; front_load(); }
static void leave(void) { if (s_prac || s_ev) { s_ev = 0; static __typeof__(s_sv) now; now = s_sv; s_sv = s_keep;      /* back to the round that was on, with the best scores and settings of just now */
#define KEEP(f) memcpy(&s_sv.f, &now.f, sizeof now.f)
    KEEP(bestat); KEEP(best2); KEEP(best18); KEEP(more); KEEP(hole2); KEEP(hole3); KEEP(hole4); KEEP(light); KEEP(bestall18); KEEP(round2); KEEP(round3); KEEP(round4); KEEP(topof); KEEP(top); KEEP(toplast);
#undef KEEP
    s_sv.look = s_look; s_sv.shots = s_set ? OLDSET : 0; s_prac = 0; mote->save(0, &s_sv, sizeof s_sv); } front(); }
static void y_name(uint16_t *fb, const char *q) { char w[12]; int n = 0, y = 98; for (const char *c = q; *c; c++) if (*c == ' ') y -= 8; if (y > 90) y = 90; for (;; q++) { if (*q == ' ' || !*q) { w[n] = 0; small(fb, w, 4, y, RGB(255, 255, 255)); y += 8; n = 0; if (!*q) break; } else if (n < 11) w[n++] = *q; } }
static const char *score_name(int s, int par) { static char t[8]; if (s == 1) return "HOLE IN ONE!"; int d = s - par; if (d == -3) return "ALBATROSS!"; if (d == -2) return "EAGLE!"; if (d == -1) return "BIRDIE!"; if (d == 0) return "PAR"; if (d == 1) return "BOGEY"; if (d == 2) return "DOUBLE BOGEY"; if (d == 3) return "TRIPLE BOGEY"; t[0] = '+'; num(t + 1, d); return t; }
static const uint16_t BLUE = RGB(120, 190, 255), WARM = RGB(255, 176, 84);
#define NHELP 8
#define TOURNAME "ROGUE LINKS"      /* what the roguelike is called: a stand-in until a name is chosen */
static const char *const HELP[NHELP][8] = {
    { "THE SWING", "A STARTS IT.", "A AGAIN SETS POWER.", "A ONCE MORE AT THE", "WHITE MARK. EARLY", "GOES RIGHT, LATE", "GOES LEFT.", "" },
    { "AIMING", "LEFT, RIGHT: AIM", "UP, DOWN: CLUB", "LB: SEE THE TARGET,", "THEN A, B: ZOOM", "B: THE WHOLE HOLE", "A IN FLIGHT: FASTER", "RB: HOLE AND CLUBS" },
    { "SHAPING THE SHOT", "HOLD WHILE SWINGING:", "RIGHT CURVES RIGHT", "LEFT CURVES LEFT", "DOWN STOPS IT DEAD", "UP LETS IT RUN", "THE LONGER YOU HOLD,", "THE MORE IT DOES." },
    { "HILLS", "PLAYS SAYS HOW LONG", "THE SHOT REALLY IS.", "THE FLAG ON THE BAR", "IS THE POWER FOR IT.", "LIGHT COMES FROM", "THE TOP LEFT.", "" },
    { "WIND", "ONE OF WIND MOVES A", "FULL SHOT ABOUT", "2 YARDS. THE DOTTED", "LINE IS FOR STILL", "AIR. LOW SHOTS DRIFT", "LESS.", "" },
    { "THE GREEN", "BEADS RUN DOWNHILL.", "THE FASTER, THE", "STEEPER. ONLY TWO", "PRESSES: START AND", "POWER. TOO FAST AND", "IT JUMPS THE HOLE.", "" },
    { TOURNAME, "WIN A MATCH: PICK", "A PRIZE. LOSE ONE", "AND THE RUN IS OVER.", "RB: USE A POWER.", "EACH WORKS ONCE,", "THEN COMES BACK AT", "THE NEXT STOP." },
    { "CREDITS", "GAME: AUSTINIO7116", "", "COURSE OUTLINES:", "(C) OPENSTREETMAP", "CONTRIBUTORS, ODBL", "OPENSTREETMAP.ORG", "/COPYRIGHT" } };
static void pick_golfer(int d) { s_sv.pick = (uint8_t)((s_sv.pick + d + NGOLFER) % NGOLFER); s_golfer = s_sv.pick; sfx(S_TICK, 1); s_sv.magic = MAGIC; mote->save(0, &s_sv, sizeof s_sv); }
static void tour_new(void); static void tour_go(void);
static void look_of(int *shape, const uint16_t **c);
#pragma GCC push_options
#pragma GCC optimize("Os")
#include "tour.inc"
#pragma GCC pop_options
/* menus are small rather than quick */
#pragma GCC push_options
#pragma GCC optimize("Os")
#include "statsdata.inc"
#include "comp.inc"
#include "awards.inc"
#include "front.inc"
#include "pages.inc"
#pragma GCC pop_options
static void menus(float dt) {
    int a = hit(MOTE_BTN_A), up = again(MOTE_BTN_UP), dn = again(MOTE_BTN_DOWN);
    if (s_state >= ST_TMAP) tour_menus(dt); else if (s_state >= ST_GAME) comp_menus(); else if (s_state == ST_TITLE || s_state >= ST_COURSE) front_menus(dt);
    else if (s_state == ST_HELP) { if (a || hit(MOTE_BTN_RIGHT)) { if (++s_page >= NHELP) { s_page = NHELP - 1; if (a) s_state = s_back; } sfx(S_TICK, 1); } if (hit(MOTE_BTN_LEFT) && s_page) { s_page--; sfx(S_TICK, 1); } if (hit(MOTE_BTN_B)) s_state = s_back; }
    else if (s_state == ST_INTRO) { if (s_tour) { if (hit(MOTE_BTN_RB) && have(I_BETTER) && R.game == G_MATCH && !s_bet && R.money >= 20) { earn(-20); s_bet = 1; sfx(S_SET, 1); } if (a) { turn_now(); if (!s_who && !s_mate) { const float x = s_vx, y = s_vy; view_goal(s_pinx, s_piny); view_snap(); s_vx = x; s_vy = y; } } return; } if (up || dn) { sfx(S_TICK, 1); set_light(up ? 1 : -1); return; } if (a || hit(MOTE_BTN_B)) { sfx(S_TICK, 1); next_shot(); float x = s_vx, y = s_vy; view_goal(s_pinx, s_piny); view_snap(); s_vx = x; s_vy = y; } }
    else if (s_state == ST_HOLED) { confetti(s_sv.st, dt); if (s_t > .5f && hit(MOTE_BTN_RB) && film_on()) { pg_open(PG_REPLAY); return; } if (s_prac) { if (hit(MOTE_BTN_DOWN) || hit(MOTE_BTN_UP)) { s_psel = (s_psel + (hit(MOTE_BTN_DOWN) ? 1 : 2)) % 3; sfx(S_TICK, 1); } if (hit(MOTE_BTN_B) || (s_t > .5f && a && s_psel == 2)) leave(); else if (s_t > .5f && a) { const int n = s_sv.hole + s_psel; start_hole(n < CRS->first + CRS->n ? n : CRS->first); } return; } if (s_t > .5f && a) { if (s_ev) { board(); s_state = ST_BOARD; s_bk = 0; s_t = 0; return; } s_state = ST_CARD; s_t = 0; s_cardlast = s_sv.hole == CRS->first + CRS->n - 1; } }
    else if (s_state == ST_CARD) { if (s_sv.course == 2 && hit(MOTE_BTN_LB)) { fv_flip(); return; } if (hit(MOTE_BTN_RB) && S.rd[S.last].holes) st_open(SP_ROUND); else if (s_t > .2f && (a || hit(MOTE_BTN_B))) { sfx(S_TICK, 1); if (s_back == ST_PAUSE) { s_state = ST_PAUSE; s_back = ST_AIM; } else if (s_cardlast) front(); else start_hole(s_sv.hole + 1); } }
    else if (s_state == ST_PAUSE) pause_menus(); else if (s_state == ST_INFO) info_menus(dt); else if (s_state == ST_CINFO) course_menus(dt);
}
static void flag(uint16_t *fb, float x, float y) {
    int px, py; proj(x, y, &px, &py); const int f = (int)(s_time * 5) % 3; if (NEARV) { for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { const int m = i * i + j * j * 2; if (m <= 6) PUT(fb, px + i, py + j, j < 0 ? RGB(8, 22, 20) : RGB(22, 44, 34)); } PUT(fb, px - 1, py + 2, RGB(236, 246, 226)); PUT(fb, px, py + 2, RGB(236, 246, 226)); PUT(fb, px + 1, py + 2, RGB(236, 246, 226));
        if (!(s_s.club == PUTTER && hypotf(s_b.x - x, s_b.y - y) < 4 && s_state == ST_FLY)) bit(fb, 4 + f, px - 1, py - 10, 9, 11, 0); } else { for (int i = 1; i < 5; i++) soft(fb, px + i, py + 1, 0); bit(fb, 4 + f, px - 1, py - 10, 9, 11, 0); }
}
static float zs(void) { return s_view.v == V_NEAR || lk() == 3 ? 1.7f : lk() ? 1.2f : .6f; }      /* how many dots a yard of height is */
/* the ball: 3 dots across on the course, 4 by the green, a dot more when it is high */
static void ball_at(uint16_t *fb, float x, float y, float z) {
    static const char *const B3[3] = { ".w.", "wws", ".s." }, *const B4[4] = { ".ww.", "wwws", "wwss", ".ss." }, *const B5[5] = { ".www.", "wwwws", "wwwws", "wwwss", ".sss." }; int px, py; proj(x, y, &px, &py); const int near = NEARV; const float up = z * zs(); const int n = (near ? 4 : 3) + (up > (near ? 9 : 5)), sx = px, sy = py; py -= (int)up; const char *const *b = n == 3 ? B3 : n == 4 ? B4 : B5;
    if (up > 1) { for (int i = -1; i <= 1; i++) { soft(fb, sx + i + 1, sy + 1, 0); soft(fb, sx + i + 1, sy + 1, 0); if (near) soft(fb, sx + i + 1, sy + 2, 0); } } else for (int i = 0; i < n; i++) { soft(fb, px - n / 2 + i + 1, py - n / 2 + n, 0); if (i) soft(fb, px - n / 2 + n, py - n / 2 + i, 0); }
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) if (b[j][i] != '.') PUT(fb, px - n / 2 + i, py - n / 2 + j, b[j][i] == 'w' ? (s_style == FROST ? (i + j < 1 + (n > 3) ? RGB(255, 206, 110) : RGB(255, 128, 16)) : WHITE) : s_style == FROST ? RGB(206, 74, 6) : RGB(176, 194, 214)); else if (n == 3) soft(fb, px - 1 + i, py - 1 + j, INK);
}
static void man_at(uint16_t *fb, int shape, int pose, int d, int bx, int by, const uint16_t *c, int k) {      /* the ball at bx, by; k: how many times the size */
    const uint8_t *q = MEN + MENAT[(shape * NPOSE + pose) * 8 + d]; const int x0 = (int8_t)q[0], y0 = (int8_t)q[1], h = q[2]; q += 3;
    for (int pass = 0; pass < 2; pass++) { const uint8_t *r = q; for (int j = 0; j < h; j++) { const int o = *r & 15, n = *r >> 4; r++; for (int i = 0; i < n; i++) { const int v = r[i >> 1] >> (i & 1 ? 4 : 0) & 15; if (!v || (!pass && v > 13)) continue; const int X = bx + (x0 + o + i) * k, Y = by + (y0 + j) * k; for (int b = 0; b < k; b++) for (int a = 0; a < k; a++) if (pass) PUT(fb, X + a, Y + b, c[v - 1]); else soft(fb, X + a + k, Y + b + k, 0); } r += (n + 1) >> 1; } } }
static int man_pose(void) {      /* from the swing: 0 to 3 back, 4 the strike, 5 the end */
    if (s_state == ST_HOLED || s_state == ST_THOLE || s_state == ST_TCALL) return MAN_CHEER + ((int)(s_time * 5) & 1); const float g = s_golf; if (s_s.club == PUTTER) return g >= 5 ? MAN_PUTT : g >= 4 ? MAN_PUTT_THROUGH : g > .3f ? MAN_PUTT_BACK : MAN_PUTT; if (g >= 4) return g < 4.25f ? MAN_STRIKE : g < 4.6f ? MAN_THROUGH : MAN_FINISH;
    if (g > 2.1f) return MAN_TOP; if (s_state == ST_SWING && s_phase == 2) return g > .25f ? MAN_DOWN : MAN_STRIKE; if (g > .35f) return g > 1.1f ? MAN_HALF : MAN_BACK; return s_state == ST_AIM && fmodf(s_t, 3.4f) > 2.7f && (int)(s_t * 7) & 1 ? MAN_WAGGLE : MAN_ADDRESS; }
static void look_of(int *shape, const uint16_t **c) { int k = C.look % (NWEAR * NSHAPE); if (s_tour && (s_who || s_mate)) { const int me = k % NWEAR; k = (s_mate ? s_mateface[s_who] : R.foe) % (NWEAR * NSHAPE); if (k % NWEAR == me) k = (k + 3) % (NWEAR * NSHAPE); } *shape = k / NWEAR; *c = WEARC[k % NWEAR]; }
static void golfer(uint16_t *fb) { if (s_golf < 0) return; int px, py, sh; const uint16_t *c; const int d = (int)floorf(s_s.aim / .7854f + .5f) & 7, pose = man_pose(); proj(s_x, s_y, &px, &py); if (NEARV && pose < MAN_CHEER) { int fx, fy; proj(s_pinx, s_piny, &fx, &fy); const float a = d * .7854f; if (hypotf(fx - px + 5 * cosf(a), fy - 1 - py + 5 * sinf(a) + 6) < 9) return; }      /* never in front of the hole */
    look_of(&sh, &c); man_at(fb, sh, pose, d, px, py, c, 1); }
static void swingbar(uint16_t *fb, int y) {
    const int X0 = 24, U = 84, putt = s_s.club == PUTTER, on = s_state == ST_SWING; box(fb, 6, y - 1, 114, 8, INK); box(fb, 7, y, 112, 6, RGB(46, 66, 92)); if (!putt) { box(fb, X0 + U, y, 9, 6, RGB(150, 52, 52)); } else box(fb, X0 + U, y, 11, 6, RGB(60, 82, 110));
    int fillto = on ? (s_phase == 2 ? (int)(X0 + s_power * U) : s_phase == 0 ? (int)(X0 + s_bar * U) : 0) : 0; for (int x = X0; x < fillto && x < 119; x++) for (int j = 1; j < 5; j++) fb[(y + j) * 128 + x] = x > X0 + U ? RGB(255, 110, 80) : RGB(84 + (x - X0), 190, 120 - (x - X0) / 2);
    for (int q = 1; q <= 4; q++) box(fb, X0 + U * q / 4, y, 1, q & 1 ? 2 : 6, RGB(150, 170, 190)); if (!putt) { float z = fair_zone(on && s_phase == 2 ? s_power : 1); int w = (int)(z * U + .5f); box(fb, X0 - w, y - 1, w * 2 + 1, 8, WHITE); } else box(fb, X0, y, 1, 6, WHITE);
    const float need = s_need / chip_k(); if (need < 1.09f) { int fx = X0 + (int)(need * U + .5f); box(fb, fx, y - 1, 1, 8, GOLD); for (int j = 0; j < 3; j++) box(fb, fx + 1, y - 3 + j, 4 - (j > 1) - (j < 1), 1, RGB(236, 64, 56)); box(fb, fx, y - 3, 1, 2, WHITE); }
    if (on) { if (s_phase == 2) box(fb, X0 + (int)(s_power * U), y - 1, 1, 8, WHITE); bit(fb, 15, X0 + (int)floorf(s_bar * U + .5f) - 2, y - 2, 5, 9, 0); }
}
static void lie_words(char *o) { char *p = add(o, ground_name(s_lie)); if (s_s.club != PUTTER) { if (s_fwd > .035f) p = add(p, "  UPHILL"); else if (s_fwd < -.035f) p = add(p, "  DOWNHILL"); if (s_side > .035f) p = add(p, "  BENDS LEFT"); else if (s_side < -.035f) p = add(p, "  BENDS RIGHT"); } }
static const char *spin_word(float sx, float sy) { static const char *const W[3][3] = { { "DRAW+BACK", "BACKSPIN", "FADE+BACK" }, { "DRAW", "", "FADE" }, { "DRAW+TOP", "TOPSPIN", "FADE+TOP" } }; return W[(sy > .1f) - (sy < -.1f) + 1][sx > .1f ? 0 : sx < -.1f ? 2 : 1]; }
static SMALL void hud(uint16_t *fb) {
    char t[40], *p; const int putt = s_s.club == PUTTER; veil(fb, 0, 101, 128, 27); const int chip = s_s.club == s_low && s_s.putt; if (!putt || s_lie != GREEN) big(fb, chip ? "CHIP" : CLUB[s_s.club].name, 3, 100, WHITE, MOTE_FONT_MED);
    if (putt) { if (s_lie == GREEN) big(fb, "PUTT", 3, 100, WHITE, MOTE_FONT_MED); p = add(t, s_state == ST_SWING ? "" : "BAR "); p = num(p, s_state == ST_SWING ? (int)(PUTTFT[s_s.putt] * (s_bar > 0 ? s_bar : 0) + .5f) : PUTTFT[s_s.putt]); add(p, " FT"); } else { p = num(chip && s_state != ST_SWING ? add(t, "BAR ") : t, (int)(shown_yards() * chip_k() * chip_more(chip_k() * .6f) * (s_state == ST_SWING ? (s_phase == 2 ? s_power : s_bar) : 1) + .5f)); add(p, " Y"); }
    big(fb, t, 125 - big_w(t, MOTE_FONT_MED), 100, GOLD, MOTE_FONT_MED);
    if (putt) { int in = (int)(s_pdh * 36 + (s_pdh < 0 ? -.5f : .5f)); p = add(t, "FLAG "); p = num(p, (int)(s_pdist * 3 + .5f)); p = add(p, " FT"); if (in) { p = add(p, in > 0 ? "   UP " : "   DOWN "); p = num(p, abs(in)); p = add(p, " IN"); } else add(p, "   LEVEL"); small(fb, t, 4, 111, in > 1 ? WARM : in < -1 ? BLUE : PALE); }
    else { lie_words(t); small(fb, t, 4, 111, s_lie == FAIR || s_lie == TEE || s_lie == GREEN ? PALE : WARM); if (s_state == ST_SWING && (s_s.sx || s_s.sy)) { const char *w = spin_word(s_s.sx, s_s.sy); const int n = small_w(w), x = 122 - (n > 21 ? n : 21), most = (int)(fmaxf(fabsf(s_s.sx), fabsf(s_s.sy)) * 10.5f + .5f); veil(fb, x - 3, 84, 128 - x + 3, 16); veil(fb, x - 3, 84, 128 - x + 3, 16); small(fb, w, x, 87, GOLD); box(fb, x, 95, 21, 3, RGB(46, 66, 92)); box(fb, x, 95, most, 3, GOLD); } }
    if (!putt && s_lhit && !(s_tour && s_arm & (M_FIRE | M_GHOST | M_CANNON))) { const char *w = s_lhit == 2 ? "TREE IN THE WAY" : "BRANCHES"; const int x = 64 - small_w(w) / 2; veil(fb, x - 3, 91, small_w(w) + 6, 9); small(fb, w, x, 93, s_lhit == 2 ? RGB(255, 120, 90) : RGB(255, 236, 30)); }
    swingbar(fb, 120);
    if (s_lie != GREEN && s_state != ST_FLY) {      /* the flag: how far, and what the hill makes of it */
        p = add(t, "PIN "); num(p, (int)(s_pdist + .5f)); int w = big_w(t, MOTE_FONT_MED), pl = (int)(s_need * shown_yards() * chip_more(s_need) + .5f), d = pl - (int)(s_pdist + .5f); char u[24]; p = add(u, "PLAYS "); if (s_need > 3.9f) add(p, "FAR"); else num(p, pl); int w2 = small_w(u); veil(fb, 1, 1, (w > w2 ? w : w2) + 6, 20); big(fb, t, 4, 0, WHITE, MOTE_FONT_MED); small(fb, u, 4, 13, d > 1 ? WARM : d < -1 ? BLUE : PALE); }
    if (!(putt && s_lie == GREEN)) { veil(fb, 100, 1, 27, 20); if (s_wind.n) arrow(fb, 102, 3, s_wind.dir); num(t, s_wind.n); big(fb, t, 116, 1, s_wind.n > 5 ? WARM : WHITE, MOTE_FONT_MED); small(fb, "WIND", 107, 14, PALE); }
}
static SMALL void aim_line(uint16_t *fb) {
    int px, py; if (s_s.club == PUTTER) { float sn = sinf(s_s.aim), cs = cosf(s_s.aim); for (float d = 1.2f; d < PUTTFT[s_s.putt] / 3.0f; d += 1.3f) { proj(s_x + sn * d, s_y - cs * d, &px, &py); PUT(fb, px, py, WHITE); PUT(fb, px + 1, py + 1, INK); } return; }
    int run = (int)(s_time * 6) % 3; for (int i = 0; i < s_nline; i++) { proj(s_line[i].x / 8.0f, s_line[i].y / 8.0f, &px, &py); if (s_line[i].see && s_view.v != V_WHOLE) { const uint16_t c = s_line[i].see == 2 ? RGB(255, 70, 50) : RGB(255, 236, 30); for (int q = 0; q < 4; q++) { PUT(fb, px + (q & 1) + 1, py + (q >> 1) + 1, INK); } if (i < s_nsolid) { for (int q = 0; q < 4; q++) PUT(fb, px + (q & 1), py + (q >> 1), c); } else PUT(fb, px, py, c); } else if (i < s_nsolid) { PUT(fb, px + 1, py + 1, INK); PUT(fb, px, py, i % 3 == run ? GOLD : WHITE); if (s_view.v != V_WHOLE) PUT(fb, px + 1, py, WHITE); } else soft(fb, px, py, WHITE); }
    proj(s_lx, s_ly, &px, &py); int r = s_view.v == V_MAIN ? 5 : 3; mote->draw_circle(fb, px + 1, py + 1, r, INK, 0, 0, 128); mote->draw_circle(fb, px, py, r, s_lhit == 2 ? RGB(255, 120, 90) : GOLD, 0, 0, 128); if (s_view.v == V_MAIN) mote->draw_circle(fb, px, py, r + 1, s_lhit == 2 ? RGB(255, 120, 90) : GOLD, 0, 0, 128);
    if (s_look_on || s_mapped) { char t[24], *p = num(t, (int)(s_ldist + .5f)); int dh = (int)floorf((height(s_lx, s_ly, 0, 0) - height(s_x, s_y, 0, 0)) + .5f); p = add(p, "Y"); if (dh) { p = add(p, dh > 0 ? " UP " : " DOWN "); num(p, abs(dh)); } int w = small_w(t); if (px > 0 && px < 128 && py > 0 && py < 120) small(fb, t, CL(px - w / 2, 2, 126 - w), py > 112 ? py - 14 : py + 8, GOLD); }
}
static void pin_pointer(uint16_t *fb) { if (s_view.v != V_MAIN || (s_tour && have(I_BLIND) && !s_who)) return; int px, py; proj(s_pinx, s_piny, &px, &py); if (px > 2 && px < 122 && py > 6 && py < 100) return; int x = CL(px, 8, 119), y = CL(py, 26, 94); bit(fb, 14, x - 4, y - 4 + ((int)(s_time * 3) & 1), 8, 7, py < 0 ? MOTE_SPR_VFLIP : 0); }
static void csmall(uint16_t *fb, const char *s, int x, int y, uint16_t c) { small(fb, s, x - small_w(s) / 2, y, c); }
static void card(uint16_t *fb) {
    veil(fb, 0, 0, 128, 128); veil(fb, 0, 0, 128, 128); char t[24], *p; int par, tot = total(&par); head_(fb, s_cardlast ? "ROUND OVER" : "SCORECARD");
    for (int k = 0; k < 2; k++) {      /* a nine to a row: hole, par, score, and what they come to */
        const int y = 19 + k * 33; int pt = 0, st = 0; box(fb, 2, y - 2, 124, 9, RGB(26, 44, 62)); small(fb, "HOLE", 4, y, PALE); small(fb, "PAR", 4, y + 10, PALE); small(fb, "SCORE", 4, y + 20, GOLD); csmall(fb, k ? "IN" : "OUT", 120, y, PALE);
        for (int i = 0; i < 9; i++) { const int x = 30 + i * 19 / 2, g = CRS->first + k * 9 + i, s = *card_at(g); int d = hole_par(g); pt += d; num(t, k * 9 + i + 1); csmall(fb, t, x, y, g == s_sv.hole ? GOLD : PALE); num(t, d); csmall(fb, t, x, y + 10, PALE); if (!s) continue; d = s - d; st += s; if (d < 0) box(fb, x - 4, y + 18, 9, 9, RGB(120, 92, 20)); num(t, s); csmall(fb, t, x, y + 20, d > 0 ? WARM : WHITE); }
        num(t, pt); csmall(fb, t, 120, y + 10, PALE); if (st) { num(t, st); csmall(fb, t, 120, y + 20, WHITE); } }
    p = add(t, "TOTAL "); p = num(p, tot); p = add(p, "  "); par_txt(p, tot - par); mid(fb, t, 86, WHITE, MOTE_FONT_MED); if (s_cardlast && s_newbest) mid(fb, "BEST ROUND YET!", 101, GOLD, MOTE_FONT_MED); else if (*best_round(s_sv.course)) { p = add(t, "BEST ROUND "); num(p, *best_round(s_sv.course)); mid(fb, t, 101, PALE, MOTE_FONT_MED); }
    if (s_sv.course == 2 && s_state == ST_CARD) smid(fb, fv_word(1), 64, 112, fv_at() < 0 ? GOLD : PALE);
    smid(fb, s_state == ST_INFO ? "RB: MORE     B: BACK" : "A: GO ON    RB: STATISTICS", 64, 119, PALE);
}
#pragma GCC push_options
#pragma GCC optimize("Os")
#include "tourdraw.inc"
#pragma GCC pop_options
#pragma GCC push_options
#pragma GCC optimize("Os")
#include "statsdraw.inc"
#include "compdraw.inc"
#include "pagesdraw.inc"
#include "bag.inc"
#pragma GCC pop_options
static void overlay(uint16_t *fb); static void g_overlay(uint16_t *fb) { overlay(fb); aw_banner(fb); }
static void streamers(uint16_t *fb, int strokes) {      /* paper falling down the whole screen for a score under par, the more the better the score */
    static const uint16_t C[5] = { GOLD, WHITE, RGB(255, 92, 92), RGB(96, 208, 255), RGB(140, 236, 110) }; const int d = strokes - H->par, n = d >= 0 ? 0 : strokes == 1 ? 90 : d < -1 ? 50 : 26;
    for (int i = 0; i < n; i++) { const uint32_t r = mixup((uint32_t)i * 7919u + 3); const float v = 46 + (r & 31), y = s_t * v - (r >> 5 & 127) * (strokes == 1 ? 1.3f : .8f); if (y < 0 || y > 127) continue; const int x = (int)((r >> 12 & 127) + 4 * sinf(s_t * 3 + (r >> 19 & 7))), flat = (int)(s_t * 7 + (r >> 22)) & 1; const uint16_t c = C[r >> 24 & 255 ? (r >> 24) % 5 : 0];
        for (int j = 0; j < 2 - flat; j++) for (int k = 0; k < 2 + flat; k++) if ((unsigned)(x + k) < 128 && (int)y + j < 128) PUT(fb, x + k, (int)y + j, c); }
}
static SMALL void overlay(uint16_t *fb) { if (s_state == ST_LOAD) { load_draw(fb); return; } if (s_ld.lies) spray(fb); char t[40], *p; int px, py;
    if (s_state >= ST_TMAP && s_state < ST_TPLACE) { tour_pages(fb); return; } if (s_state >= ST_GAME && s_state < ST_TMAP) { comp_draw(fb); return; } if (PAGE(s_state)) { front_draw(fb); return; }
    if (s_state == ST_HELP) { veil(fb, 0, 0, 128, 128); veil(fb, 0, 0, 128, 128); mid(fb, HELP[s_page][0], 3, GOLD, MOTE_FONT_READ); for (int i = 1; i < 8; i++) mid(fb, HELP[s_page][i], 9 + i * 13, WHITE, MOTE_FONT_MED); p = num(t, s_page + 1); p = add(p, "/"); p = num(p, NHELP); add(p, "   A: NEXT"); smid(fb, t, 64, 119, PALE); return; }
    if (s_state == ST_CARD) { card(fb); return; } if (s_state == ST_INFO) { info_draw(fb); return; } if (s_state == ST_CINFO) { course_page(fb); return; }
    int whole_v = s_view.v == V_WHOLE;
    if (whole_v) {
        if (s_state == ST_INTRO) { box(fb, 0, 0, s_view.ox, 128, RGB(18, 40, 34)); } if (s_state != ST_INTRO) aim_line(fb); proj(s_pinx, s_piny, &px, &py); if ((int)(s_time * 4) & 1 || s_state != ST_INTRO) bit(fb, 4, px - 1, py - 10, 9, 11, 0); proj(s_x, s_y, &px, &py); bit(fb, 0, px - 2, py - 2, 5, 5, 0);
        if (s_state == ST_INTRO && s_tour) tour_intro(fb); else if (s_state == ST_INTRO) { p = add(t, "HOLE "); num(p, hole_no(s_sv.hole)); big(fb, t, 4, 4, GOLD, MOTE_FONT_MED); p = add(t, "PAR "); num(p, H->par); big(fb, t, 4, 17, WHITE, MOTE_FONT_MED); float len = 0, lx = s_x, ly = s_y; for (int i = 0; i < H->nroute; i++) if (hypotf(H->route[i][0] - s_x, H->route[i][1] - s_y) > 60) { len += hypotf(H->route[i][0] - lx, H->route[i][1] - ly); lx = H->route[i][0]; ly = H->route[i][1]; } len += hypotf(s_pinx - lx, s_piny - ly); if (H->par == 3) len = hypotf(s_x - s_pinx, s_y - s_piny); p = num(t, (int)(len + .5f)); add(p, "Y"); big(fb, t, 4, 30, WHITE, MOTE_FONT_MED); if (s_wind.n) arrow(fb, 4, 47, s_wind.dir); num(t, s_wind.n); big(fb, t, 19, 46, WHITE, MOTE_FONT_MED); small(fb, "WIND", 30, 50, PALE);
            if (s_prac) { small(fb, "PRACTICE", 4, 68, PALE); } else { int par, tot = total(&par); if (par) { p = add(t, "SO FAR "); par_txt(p, tot - par); small(fb, t, 4, 68, PALE); } } if (*best_at(s_sv.hole)) { p = add(t, "BEST "); num(p, *best_at(s_sv.hole)); small(fb, t, 4, 75, PALE); } if (s_sv.hole >= 12) { { const char *cn = CRS->name; char w[24]; int m = 0; for (; cn[m] && cn[m] != ' '; m++) w[m] = cn[m]; w[m] = 0; if (s_sv.course == 1 || !cn[m]) small(fb, cn, 4, 86, WHITE); else { small(fb, w, 4, 82, WHITE); small(fb, cn + m + 1, 4, 89, WHITE); } } small(fb, s_sv.fwd ? "FRONT TEES" : "BACK TEES", 4, 96, PALE); } else { const char *q = H->name; y_name(fb, q); } for (int i = 0; i < 3; i++) for (int x = 2 - i; x <= 2 + i; x++) { PUT(fb, 4 + x, 107 + i, GOLD); PUT(fb, 4 + x, 113 - i, GOLD); } small(fb, LIGHT[s_light].name, 12, 107, GOLD); small(fb, WHO[s_golfer], 4, 61, WHITE); small(fb, "A: PLAY", 4, 119, (int)(s_time * 2) & 1 ? GOLD : WHITE); }
        else { small(fb, s_look_on ? "A: CLOSER" : "B: BACK", 3, 119, PALE); if (s_wind.n) arrow(fb, 114, 3, s_wind.dir); } return; }
    if (NEARV || (LOOK[s_look].bits & LK_BEADS && (s_state == ST_AIM || s_state == ST_SWING || s_state == ST_PAUSE))) beads(fb, s_time, s_state == ST_FLY || s_state == ST_AFTER || s_state == ST_HOLED ? 128 : 102);
    if (s_state == ST_AIM || s_state == ST_SWING || (s_state == ST_PAUSE)) aim_line(fb);
    if (s_tour) { tour_things(fb); if (s_state == ST_AIM || s_state == ST_SWING) foresight(fb); } if (s_state == ST_HOLED || s_state == ST_TCALL ? s_sv.st <= H->par : s_state == ST_THOLE ? s_result > 0 : s_state != ST_TPLACE) golfer(fb); const int moving = s_state == ST_FLY || s_state == ST_AFTER; float bx = moving ? s_b.x : s_x, by = moving ? s_b.y : s_y, bz = moving ? s_b.z - height(bx, by, 0, 0) : 0; if (bz < 0) bz = 0;
    if (!s_tour || !have(I_BLIND) || s_who || s_lie == GREEN) flag(fb, s_pinx, s_piny); if (s_tour && moving) more_balls(fb); if (moving) for (int i = 0; i < 14 && i < s_ntrail; i++) { proj(s_trail[i].x, s_trail[i].y, &px, &py); py -= (int)(s_trail[i].z * zs()); if (s_tour && s_b.mag) break; soft(fb, px, py, s_style == FROST ? RGB(255, 150, 40) : WHITE); if (s_style == FROST) soft(fb, px, py, RGB(255, 150, 40)); } if (moving && s_tour && s_b.mag) magic_tail(fb);
    if (s_state != ST_HOLED && s_state != ST_THOLE && s_state != ST_TCALL && !(moving && (s_b.st == B_IN || s_b.st == B_WET))) { if (s_state == ST_AIM && s_t < 1.5f && fmodf(s_t, .5f) < .3f) { proj(bx, by, &px, &py); mote->draw_circle(fb, px, py, 4 + (int)(fmodf(s_t, .5f) * 14), WHITE, 0, 0, 128); } ball_at(fb, bx, by, bz); if (moving && s_tour && s_b.mag) { proj(bx, by, &px, &py); magic_ball(fb, px, py - (int)(bz * zs())); } }
    if (s_tour || s_hot) { static float was; const float d = s_time - was; was = s_time; fx_draw(fb, d < 0 || d > .1f ? .016f : d); }
    for (int i = 0; i < 64; i++) if (s_bits[i].t > 0) { proj(s_bits[i].x, s_bits[i].y, &px, &py); py -= (int)(s_bits[i].z * (NEARV ? 2 : 1)); PUT(fb, px, py, s_bits[i].c); PUT(fb, px + 1, py, s_bits[i].c); }
    if (s_state == ST_AIM || s_state == ST_SWING || s_state == ST_PAUSE) { pin_pointer(fb); hud(fb); if (s_tee && s_t < 4 && s_state == ST_AIM && !s_look_on && !(s_tour && !s_cm)) { veil(fb, 95, 23, 33, 9); small(fb, "RB: INFO", 97, 25, PALE); } if (s_look_on) { veil(fb, 24, 90, 80, 9); smid(fb, s_zl > 0 ? "B: FURTHER OUT" : "A: CLOSER  B: ALL", 64, 92, GOLD); } }
    if (moving) { pin_pointer(fb); if (!(s_tour && (s_mate || (s_who && small_w(s_foename) > 66)))) { int d = (int)(hypotf(s_b.x - s_x, s_b.y - s_y) * (s_s.club == PUTTER ? 3 : 1) + .5f); p = num(t, d); add(p, s_s.club == PUTTER ? " FT" : " Y"); big(fb, t, 124 - big_w(t, MOTE_FONT_MED), 114, WHITE, MOTE_FONT_MED); } if (s_s.club != PUTTER && s_view.v == V_MAIN) { if (s_wind.n) arrow(fb, 3, 113, s_wind.dir); num(t, s_wind.n); big(fb, t, 17, 114, WHITE, MOTE_FONT_MED); } }
    if (s_tour) tour_over(fb); if (s_sayt > 0 && s_state != ST_HOLED && s_state != ST_THOLE && s_state != ST_TCALL) { int w = big_w(s_say, MOTE_FONT_MED); fits(s_say, w); proj(bx, by, &px, &py); int y = s_state == ST_AIM ? 26 : s_tour ? py < 48 || bolt_on() ? 84 : 23 : py < 34 ? 84 : 8; veil(fb, 60 - w / 2, y - 1, w + 8, 15); mid(fb, s_say, y, s_sayc, MOTE_FONT_MED); }
    if (s_state == ST_HOLED || s_state == ST_TCALL) { int s = s_state == ST_TCALL ? s_sd[0].st : s_prac ? s_sv.st < H->par * 2 + 2 ? s_sv.st : H->par * 2 + 2 : *card_at(s_sv.hole); const char *w = s >= H->par * 2 + 2 && s_state == ST_HOLED ? "PICKED UP" : score_name(s, H->par); veil(fb, 0, 30, 128, 46); streamers(fb, s); mid(fb, w, 34, s <= H->par ? GOLD : WHITE, MOTE_FONT_LARGE); p = num(t, s); p = add(p, s == 1 ? " STROKE, PAR " : " STROKES, PAR "); num(p, H->par); smid(fb, t, 64, 55, WHITE); if (s_t > .5f) smid(fb, s_prac && s_state == ST_HOLED ? "RB: REPLAY" : "A: GO ON   RB: REPLAY", 64, 66, PALE); st_hole_line(fb, 78);
        if (s_prac && s_state == ST_HOLED && s_t > .5f) { static const char *const M[3] = { "PLAY IT AGAIN", "NEXT HOLE", "LEAVE" }; veil(fb, 22, 90, 84, 36); veil(fb, 22, 90, 84, 36); for (int i = 0; i < 3; i++) { if (i == s_psel) box(fb, 24, 92 + i * 11, 80, 10, RGB(34, 66, 90)); smid(fb, M[i], 64, 95 + i * 11, i == s_psel ? GOLD : WHITE); } } }
    if (s_state == ST_PAUSE) pause_draw(fb);
}
