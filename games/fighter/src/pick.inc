/* Who fights: both busts across the tear, the whole cast below. A bust is drawn from the real body as soon as that is unpacked (0.4 s, in steps, so the page goes on). */
#include "faces.h"
static int8_t s_bustid[2] = { -1, -1 }; static uint8_t s_side, s_stage, s_pmode, s_blink, s_worn;      /* stage 0 my fighter, 1 the other, 2 the host's rows */
#define SLICE 22000
static void solo_new(int kind); static void solo_side(uint16_t *fb, int kind); static void solo_versus(uint16_t *fb); static void face14(uint16_t *fb, int no, int x0, int y0, int dark); static uint16_t bust_ground(int id) { const uint16_t c = MINE[ROSTER[id].style]; return (uint16_t)((c >> 2) & 0x39E7); }
static int who_at(int w) { return w == lk_side() ? s_me : s_foe; }
static int wear_at(int w) { return w == lk_side() ? s_dme : s_dfoe; }
static bool one_side(void) { return s_page == PG_PICK && s_pmode > 4; }      /* alone: only my fighter is chosen */
static int bust_of(int w) { return who_at(w) | wear_at(w) << 5; }
static void pick_bust(int w) { s_dress[w] = (uint8_t)wear_at(w); bust_make(w, who_at(w), bust_ground(who_at(w))); s_bustid[w] = (int8_t)bust_of(w); }
static void pick_step(void) {
    if (g_ld.w >= 0 && g_ld.id != who_at(g_ld.w)) g_ld.w = -1;      /* the choice has moved on */
    if (one_side()) s_bustid[1] = (int8_t)bust_of(1);
    if (g_ld.w < 0) { int w = s_side; if (s_bustid[w] == bust_of(w)) w = !w; if (s_bustid[w] == bust_of(w)) { load_end(); return; } if (g_fd[w].body != who_at(w)) load_begin(w, who_at(w), 0); else { load_end(); pick_bust(w); return; } }
    if (load_step(SLICE)) { const int w = g_ld.w; load_end(); pick_bust(w); }
}
static void pick_open(int mode) { s_pmode = (uint8_t)mode; s_page = PG_PICK; s_stage = 0; s_lent = 0; s_row = 0; s_side = (uint8_t)lk_side(); s_bustid[0] = s_bustid[1] = -1; s_blink = s_worn = 0; s_turn = 0; if (s_me == s_foe) { if (s_dme == s_dfoe) s_dfoe = !s_dme; s_lent = s_dme ? 1 : 2; } }
/* over the faces to the next fighter who is here; dy: the other row, the nearest one there */
static void pick_go(uint8_t *who, uint8_t *wear, int other, int otherwear, int dx, int dy) {
    const int no = ROSTER[*who].no; int to = -1; if (dx) for (int i = 1, at = no; i < 16 && to < 0; i++) { at = (at + (dx < 0 ? 15 : 1)) & 15; const int f = in_table(at, -1); if (f >= 0 && !shut(at) && pair_ok(f, other)) to = f; }
    if (dy) for (int i = 0; i < 8 && to < 0; i++) for (int k = -1; k < 2; k += 2) { const int c = (no & 7) + k * i; if (c < 0 || c > 7 || to >= 0) continue; const int f = in_table(((no & 8) ^ 8) + c, -1); if (f >= 0 && !shut(ROSTER[f].no) && pair_ok(f, other)) to = f; }
    if (to < 0) return; *who = (uint8_t)to; *wear = to == other ? !otherwear : 0; const uint8_t bit = who == &s_me ? 1 : 2; s_lent = (uint8_t)(*wear ? s_lent | bit : s_lent & ~bit);
}
static void pick_turn(const MoteInput *in) {
    const int dy = (mote_just_pressed(in, MOTE_BTN_DOWN) ? 1 : 0) - (mote_just_pressed(in, MOTE_BTN_UP) ? 1 : 0), dx = (mote_just_pressed(in, MOTE_BTN_RIGHT) ? 1 : 0) - (mote_just_pressed(in, MOTE_BTN_LEFT) ? 1 : 0); const bool ok = mote_just_pressed(in, MOTE_BTN_A), back = mote_just_pressed(in, MOTE_BTN_B) || mote_just_pressed(in, MOTE_BTN_MENU), dress = mote_just_pressed(in, MOTE_BTN_LB) || mote_just_pressed(in, MOTE_BTN_RB);
    if (s_worn) s_worn--; if (dx || dy || ok || back) s_worn = 0; s_blink++; if (dx || dy || dress) { sfx(SX_MOVE, .6f); s_blink = 0; } if (ok) sfx(SX_OK, .8f); snd_step(); const uint8_t was = s_stage; const int m0 = s_me | s_dme << 6 | LK.ready << 8;
    if (s_stage == 2) {      /* the host: where, in what light, and off */
        s_row = (uint8_t)((s_row + 3 + dy) % 3); const int by = dx ? dx : ok ? 1 : 0; if (by && !LK.ready) { if (s_row == 0) { s_placeno = (uint8_t)((s_placeno + NPLACES + by) % NPLACES); LK.tick = 9; } if (s_row == 1) { s_night ^= 1; LK.tick = 9; } }
        if (ok && s_row == 2 && LK.greeted) LK.ready = 1;      /* only B takes it back: an impatient second A does no harm */
        if (back) { if (LK.ready) LK.ready = 0; else s_stage = 0; }
    } else {
        uint8_t *who = s_stage ? &s_foe : &s_me, *wear = s_stage ? &s_dfoe : &s_dme; const int o = one_side() ? -1 : s_stage ? s_me : s_foe, ow = s_stage ? s_dme : s_dfoe; const bool set = LK.on && LK.ready;
        if ((dx || dy) && !set) pick_go(who, wear, o, ow, dx, dy); if (dress && !set && ROSTER[*who].alt) { *wear = (uint8_t)((*wear + 1) % (won(*who) ? 3 : 2)); s_lent = 0; s_worn = 70; if (*who == o && !LK.on && *wear == ow) { *(s_stage ? &s_dme : &s_dfoe) = !*wear; if (!*wear) s_lent = s_stage ? 1 : 2; } }
        if (back) { if (set) LK.ready = 0; else if (s_stage) s_stage = 0; else { if (LK.on) lk_leave(true); s_row = 0; ask(2); return; } }
        if (ok) { if (LK.on) { if (LK.host) { s_stage = 2; s_row = 2; } else if (LK.greeted) LK.ready = 1; } else if (one_side()) { solo_new(s_pmode - 4); if (s_page == PG_FIGHT) layout(0); return; } else if (!s_stage) s_stage = 1; else { keep(); s_row = 0; ask(s_pmode); if (s_page == PG_LOAD) return; layout(0); return; } }
    }
    if (s_me != s_foe && s_lent) { if (s_lent & 1) s_dme = 0; if (s_lent & 2 && !LK.on) s_dfoe = 0; s_lent = 0; }      /* the two differ again */
    if (!LK.on) s_side = s_stage; if (was != s_stage) s_blink = 0; if (LK.on && m0 != (s_me | s_dme << 6 | LK.ready << 8)) LK.tick = 9; pick_step();
}
/* two fields of colour, torn apart along a slant, with a hot edge */
static void torn(uint16_t *fb, uint16_t ca, uint16_t cb, int at, int most) {
    for (int y = 0; y < 128; y++) { const int tear = (int)(4 * sinf(y * .55f) + 3 * sinf(y * 1.31f + 1)), m = at - y * 5 / 8 + tear; for (int x = 0; x < 128; x++) {
        const int d = x - m, q = d < 0 ? -d : d; const uint16_t c = d < 0 ? ca : cb; int l = 26 - q / 4 + (((x + y * 2) >> 3 & 3) == 0 ? 3 : 0); if (l < 5) l = 5; l = l * most / 26;
        int R = (c >> 11) * l >> 5, G = (c >> 5 & 63) * l >> 5, B = (c & 31) * l >> 5; if (q < 5) { const int h = (5 - q) * 7; R += h; G += h * 2; B += h; } fb[y * 128 + x] = (uint16_t)((R > 31 ? 31 : R) << 11 | (G > 63 ? 63 : G) << 5 | (B > 31 ? 31 : B)); } }
}
static void versus(uint16_t *fb) {
    const bool t = s_next == 2; int a = s_me, b = s_foe; if (LK.on && !t) lk_sides(&a, &b); torn(fb, MINE[ROSTER[a].style], MINE[ROSTER[b].style], 104, t ? 17 : 26);
    if (s_lall) { const int n = clampi(s_ldone / (s_lall / 100 + 1), 0, 100); box(fb, 14, t ? 22 : 73, n, 1, RGB(255, 226, 130)); }      /* how far the unpacking is */
    if (t) { if (!s_turn) mid(fb, 2, mote_game_name, 56, WHITE); return; }
    shade(fb, 0, 55, 128, 17); word(fb, 2, ROSTER[a].name, 6, 22, WHITE); word(fb, 2, ROSTER[b].name, 122 - text_w(2, ROSTER[b].name), 92, WHITE); mid(fb, 1, PLACES[s_placeno]->name, 57, RGB(255, 236, 190));
    solo_versus(fb);
    if (LK.on && LK.loaded && LK.quiet > 1.5f) { mid(fb, 0, "Waiting for the other", 104, WHITE); mid(fb, 0, "MENU  leave", 115, RGB(190, 190, 205)); }
}
static void frame(uint16_t *fb, int no, uint16_t c, int part) {      /* around a face; part 1: above and left, 2: below and right, 3 all of it */
    const int x = no % 8 * 16, y = 94 + no / 8 * 16; for (int i = 0; i < 16; i++) { if (part & 1) fb[y * 128 + x + i] = fb[(y + i) * 128 + x] = c; if (part & 2) fb[(y + 15) * 128 + x + i] = fb[(y + i) * 128 + x + 15] = c; }
}
static void pick_busts(uint16_t *fb) { for (int w = 1; w >= 0; w--) if (!(w && one_side()) && (s_bustid[w] & 31) == who_at(w) && s_bustid[w] >= 0) { const uint16_t *q = (const uint16_t *)g_keys[w]; for (int y = 0; y < BUST_H; y++) for (int x = 0; x < BUST_W; x++, q++) if (*q != KEY) fb[(y + 2) * 128 + x + (w ? 64 : 0)] = *q; } }
static void star(uint16_t *fb, int x, int y, uint16_t c) { static const uint8_t S[5] = { 4, 14, 31, 14, 10 }; for (int j = 0; j < 5; j++) for (int i = 0; i < 5; i++) if (S[j] >> (4 - i) & 1) { fb[(y + j) * 128 + x + i] = c; } }
static void pick_page(uint16_t *fb) {
    static const char *const EL[16] = { "fire", "lightning", "ice", "water", "shock waves", "magnetism", "fireworks", "earth", "smoke", "thorns", "steam", "sand", "silk", "wine", "wind", "night" }; const uint16_t dim = RGB(190, 190, 205); const int mine_ = LK.on ? lk_side() : s_stage;
    torn(fb, MINE[ROSTER[who_at(0)].style], MINE[ROSTER[who_at(1)].style], 88, 22);
    pick_busts(fb);
    shade(fb, 0, 78, 128, 50); if (LK.on && LK.wins[0] + LK.wins[1]) { char t[12]; put(t, sizeof t, "%d : %d", LK.wins[0], LK.wins[1]); mid(fb, 1, t, 1, WHITE); }
    if (one_side()) solo_side(fb, s_pmode - 4);
    for (int w = 0; w < (one_side() ? 1 : 2); w++) {
        const int id = who_at(w); const char *n = ROSTER[id].name, *e = EL[ROSTER[id].style]; uint16_t c = MINE[ROSTER[id].style]; const bool here = w == mine_, set = LK.on ? here ? LK.ready : LK.oready : w < s_stage;
        if (LK.on && !LK.greeted && !here) e = "joining"; else if (set) { e = "ready"; c = RGB(140, 240, 150); } else if (LK.on && !here) { e = LK.ready ? "not ready" : "choosing"; c = LK.ready && !(s_blink >> 5 & 1) ? WHITE : dim; } else if (here && s_worn) { static const char *const O_[3] = { "outfit 1", "outfit 2", "outfit 3" }; e = O_[wear_at(w)]; c = wear_at(w) == 2 ? RGB(255, 214, 90) : WHITE; }      /* not every bust shows the difference */
        else if (here && s_stage < 2 && ROSTER[id].alt && (s_blink >> 6 & 3) == 3) { e = "LB outfit"; c = WHITE; }
        word(fb, 2, n, w ? 125 - text_w(2, n) : 3, 62, here && s_stage < 2 && !set && (s_blink >> 3 & 7) == 7 ? dim : WHITE); const int tx = w ? 125 - text_w(0, e) : 3; if (LK.on && set) { const int tw = text_w(0, e); for (int y = 78; y < 90; y++) for (int x = tx - 2; x < tx + tw + 2; x++) fb[y * 128 + x] = RGB(16, 120, 52); c = WHITE; }      /* a full green plate: seen from the corner of the eye */
        word(fb, 0, e, tx, 79, c);
    }
    if (s_stage == 2) { static const char *const A_[2] = { "Day", "Night" }; row(fb, 0, 92, PLACES[s_placeno]->name, "<>"); row(fb, 1, 104, "Light", A_[s_night]); row(fb, 2, 116, LK.ready ? "Waiting" : "Begin", LK.ready ? "B change" : "A"); return; }
    if (LK.on && !LK.host && LK.ready) { mid(fb, 1, PLACES[s_placeno]->name, 92, WHITE); mid(fb, 0, s_night ? "at night" : "by day", 105, dim); mid(fb, 0, "B  change", 117, WHITE); return; }
    for (int i = 0; i < 16; i++) { const int x0 = i % 8 * 16 + 1, y0 = 95 + i / 8 * 16; if (i == NO_VOSS && shut(i) && in_table(i, -1) >= 0) { face14(fb, i, x0, y0, 1); continue; } for (int y = 0; y < 14; y++) for (int x = 0; x < 14; x++) { const int k = FACE_[i][32 + y * 7 + (x >> 1)] >> ((x & 1) << 2) & 15; fb[(y0 + y) * 128 + x0 + x] = (uint16_t)(FACE_[i][k * 2] | FACE_[i][k * 2 + 1] << 8); } }
    const int a = ROSTER[who_at(0)].no, b = ROSTER[who_at(1)].no; for (int i = 0; i < 16; i++) if (s_rec.mark[i]) star(fb, i % 8 * 16 + 10, 95 + i / 8 * 16, s_rec.mark[i] & 2 ? RGB(150, 240, 255) : RGB(255, 206, 60));
    if (one_side()) { frame(fb, a, RGB(255, 160, 40), 3); return; } frame(fb, b, RGB(90, 210, 255), a == b ? 2 : 3); frame(fb, a, RGB(255, 160, 40), a == b ? 1 : 3);
}
