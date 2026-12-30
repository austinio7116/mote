/* The coins and the packs. After a won round the coins are counted out one by one; then three packs lie on the table, each with its price. */
#define WON_AT .75f
#define WON_STEP .16f
static void coin(uint16_t *fb, int x, int y) {          /* the pale coin with the square hole that a coin card bears, 9 x 9 */
    static const char *const T[9] = { "..kkkkk..", ".kwwwwwk.", "kwwwwwyyk", "kwwkkkyyk", "kwwkkkyyk", "kwykkkyyk", "kwyyyyyyk", ".kyyyyyk.", "..kkkkk.." };
    for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) if (T[j][i] != '.') px(fb, x + i, y + j, T[j][i] == 'k' ? C(74, 30, 6) : T[j][i] == 'w' ? C(255, 250, 205) : C(255, 212, 96));
}
static void won_draw(uint16_t *fb) {
    static const char *const L[5] = { "Round won", "Unused hands", "Unused discards", "Double the target", "Coin cards" }; char b[24], *o; const int dy = (int)(90 * powf(1 - mote_clamp01(s_t0 / .25f), 2)), y = 45 + dy;
    panel(fb, 1, y - 1, 126, 84, NIGHT); panel(fb, 2, y, 124, 82, S->panel); if (g.duel) { o = cat(b, "You beat the "); cat(o, WHO_NAME[who_at(g.round)]); } else { o = cat(b, "Round "); o = num(o, g.round); cat(o, " won!"); } text_c(fb, text_w(F_R, b) > 120 ? F_M : F_R, b, 64, y + (text_w(F_R, b) > 120), GOLD);
    int row = 0, seen = 0; for (int i = 0; i < 5; i++) { const int n = pay(i); if (!n) continue; const int Y = y + 15 + row++ * 11; if (seen > s_coined || s_t0 < WON_AT - .2f) break;
        text(fb, F_M, L[i], 6, Y, WHITE); int k = s_coined - seen; if (k > n) k = n; for (int q = 0; q < k; q++) coin(fb, 113 - q * (n > 3 ? 24 / (n - 1) : 10), Y + 1); seen += n; }
    box(fb, 5, y + 70, 118, 1, S->mark); text(fb, F_M, "Your coins", 6, y + 71, DIM); num(b, g.coins + s_coined); const int w = text_w(F_M, b); coin(fb, 113, y + 72); text(fb, F_M, b, 110 - w, y + 71, GOLD);
}

/* ---- the wrapper of a pack, 38 x 58: crimped ends, a pattern and a window of its own for every kind; through the window looks a card of the chosen style ---- */
#define PW 38
#define PH 58
static int in_window(int p, int dx, int dy, int e) {    /* e: how much larger than the hole */
    const int ax = abs(dx), ay = abs(dy);
    switch (p) {
    case PK_PLAIN: return ax <= 11 + e && ay <= 16 + e && ax + ay <= 25 + e;
    case PK_FOOLS: return dx * dx + dy * dy <= (13 + e) * (13 + e) + 6;
    case PK_FOUNDRY: return ax <= 12 + e && ay + ax / 2 <= 16 + e;
    case PK_WORKSHOP: return ax <= 11 + e && dy <= 15 + e && (dy > -5 || dx * dx + (dy + 5) * (dy + 5) <= (11 + e) * (11 + e) + 4);
    case PK_DIP: return dx * dx + dy * dy <= (12 + e) * (12 + e) + 6;
    default: return ax * 3 + ay * 2 <= 39 + e * 3;
    }
}
static uint16_t wrap_px(int p, int i, int j) {
    const int night = S->night == S->paper[0] || (S - DECK) == 3, m = (int)(S - DECK), t = (int)(s_t * 10);
    switch (p) {
    case PK_PLAIN: return (i / 3) & 1 ? WHITE : S->sel;
    case PK_FOOLS: { const int a = (i + j + 3) / 7, b = (i - j + 73) / 7; return (a + b) & 1 ? S->mult : C(250, 196, 60); }
    case PK_FOUNDRY: { if ((i == 3 || i == 34) && j % 9 == 4) return NIGHT; return METAL[night][0][metal_step(m, i, j) + ((i + j / 2 + t) % 70 < 5 ? 1 : 0)]; }
    case PK_WORKSHOP: return !(i % 6) || !(j % 6) ? BLUE : mix(NIGHT, C(40, 90, 190), 14);
    case PK_DIP: { const int u = i % 10, v = (j + (i / 10 & 1) * 5) % 10, d = (u - 5) * (u - 5) + (v - 5) * (v - 5); return d <= 7 ? C(255, 240, 190) : C(52, 150, 92); }
    default: return mix(NIGHT, HUE[(unsigned)((i * 2 + j + t * 2) / 7 * 3) % 24], (i * 2 + j + t * 2) / 7 & 1 ? 26 : 20);
    }
}
/* the card in the window */
static void wrap_card(int p) {
    Face f; memset(&f, 0, sizeof f);
    switch (p) {
    case PK_PLAIN: f.kind = CK_NORMAL; f.rank_x = 12; f.suit_y = 0; break;
    case PK_FOOLS: f.kind = CK_JOKER; f.mod.type = M_MULT; break;
    case PK_FOUNDRY: f.kind = CK_NORMAL; f.rank_x = 11; f.suit_y = 3; f.mod.type = M_STEEL; break;
    case PK_WORKSHOP: f.kind = CK_TAROT_UPRANK; f.level_bonus = 2; f.param_rank = 6; break;
    case PK_DIP: back_make(); return;
    default: f.kind = CK_JOKER; f.mod.type = M_FACE; f.rarity = 2; break;
    }
    compose(&f, 20);
}
static void wrap_draw(uint16_t *fb, int p, int x, int y, int fy, int fh) {      /* rows fy .. fy + fh of it */
    static const char *const Q[13] = { "..kkkkkk..", ".kwwwwwwk.", "kwwwwwwwwk", "kwwkkkkwwk", "kwwk..kwwk", ".kk..kwwwk", "....kwwwk.", "...kwwwk..", "...kwwk...", "...kkkk...", "...kwwk...", "...kwwk...", "...kkkk..." };
    wrap_card(p); const uint16_t end = p == PK_VAULT ? C(255, 206, 84) : p == PK_FOUNDRY ? C(120, 138, 160) : p == PK_WORKSHOP ? BLUE : p == PK_DIP ? C(255, 240, 190) : p == PK_FOOLS ? S->mult : S->sel, end2 = mix(end, NIGHT, 11);
    for (int j = fy; j < fy + fh; j++) for (int i = 0; i < PW; i++) {
        if ((j == 0 || j == PH - 1) && i % 4 > 1) continue; uint16_t c;
        const int dx = i - 19, dy = j - 29;
        if (j < 6 || j >= PH - 6) c = (i >> 1) & 1 ? end : end2; else if (j == 6 || j == PH - 7) c = NIGHT;
        else if (in_window(p, dx, dy, 0)) { const uint16_t q = i >= 4 && i < 34 ? s_cb[(j - 8) * CW + i - 4] : KEY; c = q == KEY ? S->paper[0] : q; if (p == PK_DIP && i >= 14 && i < 24 && j >= 23 && j < 36 && Q[j - 23][i - 14] != '.') c = Q[j - 23][i - 14] == 'k' ? NIGHT : 0xFFFF; }
        else if (in_window(p, dx, dy, 1)) c = NIGHT; else if (in_window(p, dx, dy, 3)) c = p == PK_VAULT ? C(255, 206, 84) : 0xFFFF; else if (in_window(p, dx, dy, 4)) c = NIGHT; else c = wrap_px(p, i, j);
        if ((i == 0 || i == PW - 1) && c != NIGHT) c = mix(c, NIGHT, 20);
        px(fb, x + i, y + j - fy, c);
    }
}
static void tear_draw(uint16_t *fb) {                   /* it drops in, its top is torn off, the cards come out */
    const float in = mote_clamp01(s_t0 / .3f), out = mote_clamp01((s_t0 - .95f) / .3f); const int y = (int)(-60 + (46 + 60) * (1 - (1 - in) * (1 - in) * (1 - in)) + out * out * 90); wrap_draw(fb, g.ptype, 45, y + 7, 7, PH - 7);
    const float k = mote_clamp01((s_t0 - .55f) / .4f); if (k < 1) wrap_draw(fb, g.ptype, 45 + (int)(k * 46), y - (int)(k * k * 50), 0, 7);
    if (s_t0 < 1) text_c(fb, F_R, PACKS[g.ptype].name, 64, 108, GOLD);
}

/* ---- the table with the packs ---- */
static void shop_keys(void) {
    if (hit(MOTE_BTN_MENU)) { open_menu(); return; }
    if (hit(MOTE_BTN_RB)) { rules_open(); return; }
    if (hit(MOTE_BTN_LB)) { if (g.njok) look_jokers(); else { sfx(S_NO, 0); note("No jokers yet", 2); } return; }
    const int d = side(MOTE_BTN_LEFT, MOTE_BTN_RIGHT); if (d) { s_cur = (s_cur + d + 5) % 5; s_notet = 0; sfx(S_MOVE, 0); }
    if (hit(MOTE_BTN_DOWN) && s_cur < 3) { s_cur = s_cur == 0 ? 3 : 4; s_notet = 0; sfx(S_MOVE, 0); } else if (hit(MOTE_BTN_UP) && s_cur >= 3) { s_cur = s_cur == 3 ? 0 : 2; s_notet = 0; sfx(S_MOVE, 0); }
    if (hit(MOTE_BTN_A) && s_t0 > .25f) shop_buy();
}
static void price_tag(uint16_t *fb, int cx, int y, int v, int on) { char b[8]; num(b, v); const int w = text_w(F_M, b) + 15, x = cx - w / 2; panel(fb, x - 1, y - 1, w + 2, 14, NIGHT); panel(fb, x, y, w, 12, on ? WHITE : S->panel); coin(fb, x + 2, y + 1); text(fb, F_M, b, x + 13, y, on ? NIGHT : DIM); }
static void shop_draw(uint16_t *fb) {
    char b[96], *o; table(fb); box(fb, 0, 0, 128, 13, S->panel); next_line(fb); num(b, g.coins); coin(fb, 117, 2); text(fb, F_M, b, 114 - text_w(F_M, b), 0, WHITE);
    for (int i = 0; i < 3; i++) { const int p = g.offer[i], x = 4 + i * 41, late = (int)(70 * powf(1 - mote_clamp01((s_t0 - i * .06f) / .25f), 2)), y = 15 + late;
        if (p < 0) { for (int k = 2; k < PW - 2; k++) if (k & 2) { px(fb, x + k, 18, S->mark); px(fb, x + k, 70, S->mark); } for (int k = 20; k < 70; k++) if (k & 2) { px(fb, x, k, S->mark); px(fb, x + PW - 1, k, S->mark); } text_c(fb, F_M, "Bought", x + 19, 38, DIM); continue; }
        wrap_draw(fb, p, x, y, 0, PH); price_tag(fb, x + 19, y + 50, PACKS[p].price, PACKS[p].price <= g.coins); }
    box(fb, 0, 78, 128, 38, NIGHT); const char *t = ""; char w[40]; b[0] = 0;
    if (s_notet > 0) t = s_note; else if (s_cur < 3) { const int p = g.offer[s_cur]; if (p >= 0) { o = cat(w, PACKS[p].name); o = cat(o, ": "); o = num(o, PACKS[p].price); cat(o, " coins"); t = w; o = num(b, pack_count(p)); cat(o, PACKS[p].what); } else { t = "Bought"; cat(b, "You already bought and opened this pack."); } }
    else if (s_cur == 3) { o = cat(w, "New packs: "); o = num(o, renew_price()); cat(o, renew_price() == 1 ? " coin" : " coins"); t = w; cat(b, "Replaces these with 3 new packs. The price then goes up by 1."); }
    else { t = "Next round"; o = cat(b, "Start round "); const int r = g.round + 1; o = num(o, r); if (r % 3 == 0) { o = cat(o, " against the "); o = cat(o, WHO_NAME[who_at(r)]); } else { o = cat(o, ". Target: "); o = num(o, g.target + target_step(r)); } cat(o, ". You keep your unspent coins."); }
    text_c(fb, F_M, t, 64, 77, GOLD); text_wrap(fb, F_M, b, 3, 87, 123, 9, WHITE);
    for (int k = 0; k < 2; k++) { const int x = k ? 65 : 0, on = s_cur == 3 + k; panel(fb, x, 116, 63, 12, on ? S->sel : S->panel); text_c(fb, F_M, k ? "Next round" : "New packs", x + 32, 116, on ? WHITE : DIM); }
    if (s_cur < 3) arrow(fb, 23 + s_cur * 41, 22 - (fmodf(s_t, .9f) < .45f), 3); bits_draw(fb);
}
