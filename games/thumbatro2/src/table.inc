/* The opponent's page, the page of the table rule, and the marks that both leave on the cards. */
#define THEIR_STEP .13f
static float their_time(void) { return .35f + s_ntheir * THEIR_STEP; }      /* when their cards all lie there */
static uint16_t wall(int x, int y) { return y % 6 == 4 || (x & 15) == (y / 6 % 2) * 8 ? C(18, 10, 34) : C(28, 18, 48); }
static void face_draw(uint16_t *fb, int who, int mood, int x, int y) {      /* the waiting picture, then the box that another mood changes */
    for (int k = 0; k < 2; k++) { const int m = k ? mood : 0; if (k && !mood) break; const uint8_t *q = FACES[who].mood[m].ix; const uint16_t *pal = FACES[who].mood[m].pal; const int X = x + FACES[who].mood[m].x, Y = y + FACES[who].mood[m].y, w = FACES[who].mood[m].w, h = FACES[who].mood[m].h;
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { const int v = *q++; if ((unsigned)(X + i) > 127 || (unsigned)(Y + j) > 127) continue; uint16_t *p = &fb[(Y + j) * 128 + X + i]; if (v) *p = pal[v - 1]; else if (k) *p = wall(X + i, Y + j); } }
}
/* the wall behind them, the table before them, the two scores above */
static void duel_scene(uint16_t *fb, int who, int mood, int scores) {
    table(fb); for (int y = 0; y < 76; y++) for (int x = 0; x < 128; x++) fb[y * 128 + x] = wall(x, y);
    face_draw(fb, who, mood, 16, 12); box(fb, 0, 76, 128, 1, NIGHT); box(fb, 0, 77, 128, 1, mix(S->table, 0xFFFF, 8)); if (!scores) return;
    char b[28], *o = cat(b, "You "); num(o, g.score); text(fb, F_M, b, 2, 0, C(255, 255, 255)); const int w0 = text_w(F_M, b); o = cat(b, WHO_NAME[who]); *o++ = ' '; num(o, g.opp_score); if (w0 + text_w(F_M, b) > 121) { o = cat(b, "They "); num(o, g.opp_score); }     /* long totals: no room for the name */
    text(fb, F_M, b, 126 - text_w(F_M, b), 0, C(255, 200, 60));
}
static void low_panel(uint16_t *fb) { panel(fb, 1, 78, 126, 49, NIGHT); panel(fb, 2, 79, 124, 47, S->panel); }
static void press_a(uint16_t *fb) { if (fmodf(s_t, 1.f) > .6f) return; panel(fb, 115, 63, 12, 12, GOLD); text(fb, F_M, "A", 118, 63, NIGHT); }
static void dark(uint16_t *fb, int x, int y) { for (int j = 0; j < CH; j++) { const int c = j == 0 || j == CH - 1 ? 2 : j == 1 || j == CH - 2; shade(fb, x + c, y + j, CW - 2 * c, 1, NIGHT, 17); } }
/* a small mark on a card: 0 a lock, it may not be played; 1 a pin, it has to be played */
static void card_mark(uint16_t *fb, int x, int y, int pin) {
    static const char *const T[2][11] = { { "..kkkkk..", ".kwwwwwk.", ".kwkkkwk.", ".kwk.kwk.", "kkkkkkkkk", "krrrrrrrk", "krrrkrrrk", "krrrkrrrk", "krrrrrrrk", "kkkkkkkkk", "........." }, { "...kkk...", "..krrrk..", ".krrrrrk.", ".krrwrrk.", ".krrrrrk.", "..krrrk..", "...kkk...", "...kwk...", "...kwk...", "....k....", "........." } };
    for (int j = 0; j < 11; j++) for (int i = 0; i < 9; i++) { const char q = T[pin][j][i]; if (q != '.') px(fb, x + i, y + j, q == 'k' ? NIGHT : q == 'r' ? C(222, 40, 70) : 0xFFFF); }
}
/* laid over a card of the hand that has just been drawn: dark when it adds nothing, a lock or a pin */
static void hand_marks(uint16_t *fb, const Card *c) {
    if (COMING(c)) return; const int x = (int)floorf(c->x + .5f), y = (int)floorf(c->y - c->bump + .5f);
    if (locked(c) || (!hidden(c) && c->f.kind == CK_NORMAL && !card_times(c, c->selected))) dark(fb, x, y); if (hidden(c)) { panel(fb, x + 1, y + 3, 11, 15, NIGHT); text(fb, F_R, "?", x + 3, y + 3, 0xFFFF); } if (locked(c) || must(c)) card_mark(fb, x + 2, y + 21, must(c));
}

/* ---- in words ---- */
static char *card_words(char *o, int id) { const Face *f = &g.col[id]; o = cat(o, RANK_ONE[f->rank_x]); o = cat(o, " of "); return cat(o, SUIT_NAME[f->suit_y]); }
static void joker_words(char *o, int i) { char b[96]; Face f = g.jokers[i].f; describe(&f, o, b, 1); }
static void rule_short(int r, int s, char *o) {
    static const char *const N[NRULE] = { "", " count x3", "J, Q, K count x3", "2 to 6 count x4", "Flushes double", "4-card Flushes", "Small hands x2", "Kept cards count", "First hand double", "Do not repeat", "3 hands a round", "5 hands a round", "Jokers count twice" }; if (r == RL_SUITS) o = cat(o, SUIT_NAME[s & 3]); cat(o, N[r]);
}
static void rule_words(int r, int s, char *o) {
    static const char *const N[NRULE] = { "", "", "J, Q and K you play add 3 times their number. 2 to 5 add nothing.", "Cards from 2 to 6 add 4 times their number. J, Q and K add nothing.", "Every kind of Flush scores double. One Pair scores half.", "You need only 4 cards for a Straight or a Flush.",
        "A hand of 1, 2 or 3 cards scores double.", "Cards you keep add 3 times their number, played cards nothing.", "Your first hand in a round scores double, your last hand half.", "A type of hand scores x1.5 the first time each round, then half.", "You get 3 hands and 6 discards every round.", "You get 5 hands and 2 discards every round.", "Your jokers count twice. Bonuses on playing cards do not count." };
    if (r != RL_SUITS) { cat(o, N[r]); return; } o = cat(o, SUIT_NAME[s & 3]); o = cat(o, " you play add 3 times their number. "); o = cat(o, SUIT_NAME[s >> 2]); cat(o, " add nothing.");
}
static void move_short(char *o) {
    switch (g.move) { case MV_BAN: o = cat(o, SUIT_NAME[g.m1]); cat(o, " add nothing"); break; case MV_HIDE: cat(o, "2 cards face down"); break; case MV_LOCK: cat(o, "1 card is locked"); break; case MV_MUST: cat(o, "Play the pinned card"); break; case MV_SWAP: cat(o, "1 card was replaced"); break;
        case MV_SLEEP: cat(o, "1 joker does nothing"); break; case MV_FOUR: cat(o, "Play 1 to 4 cards"); break; case MV_REPEAT: cat(o, "A repeat scores half"); break; case MV_STEAL: cat(o, "You lost 1 discard"); break; }
}
static void move_words(char *t, char *o) {
    switch (g.move) {
    case MV_BAN: cat(t, "Banned suit"); o = cat(o, SUIT_NAME[g.m1]); cat(o, " add nothing to the next hand you play."); break;
    case MV_HIDE: cat(t, "Cards face down"); cat(o, "2 of your cards are now face down. You can still play them."); break;
    case MV_LOCK: cat(t, "Locked card"); o = cat(o, "You cannot play or discard your "); o = card_words(o, g.m1); cat(o, " this time."); break;
    case MV_MUST: cat(t, "Pinned card"); o = cat(o, "Your next hand must include your "); o = card_words(o, g.m1); cat(o, "."); break;
    case MV_SWAP: cat(t, "Card replaced"); o = cat(o, "Your "); o = card_words(o, g.m1); cat(o, " is gone. You get another card."); break;
    case MV_SLEEP: { char n[24]; joker_words(n, g.m1); cat(t, "Joker blocked"); o = cat(o, "Your "); o = cat(o, n); cat(o, " does nothing for your next hand."); } break;
    case MV_FOUR: cat(t, "4 cards at most"); cat(o, "You can play only 1 to 4 cards in your next hand."); break;
    case MV_REPEAT: cat(t, "No repeats"); o = cat(o, "If you play "); o = cat(o, HAND_NAMES[g.m1]); cat(o, " again now, it scores half."); break;
    case MV_STEAL: cat(t, "Discard taken"); cat(o, "You lose 1 of your discards for this round."); break;
    }
}

/* ---- the lower half of the page: what they do to you ---- */
static void move_draw(uint16_t *fb) {
    char t[32], b[96]; t[0] = b[0] = 0; move_words(t, b); low_panel(fb); const int x = 5, y = 81;
    switch (g.move) {
    case MV_BAN: show(fb, mk_normal(0, g.m1), x, y, 0); dark(fb, x, y); break;
    case MV_HIDE: back_make(); lay(fb, x, y, 0, 0); break;
    case MV_LOCK: show(fb, g.col[g.m1], x, y, 0); dark(fb, x, y); card_mark(fb, x + 2, y + 27, 0); break;
    case MV_MUST: show(fb, g.col[g.m1], x, y, 0); card_mark(fb, x + 2, y + 27, 1); break;
    case MV_SWAP: show(fb, g.col[g.m1], x, y, 0); for (int i = 0; i < 26; i++) for (int k = 0; k < 3; k++) { px(fb, x + 1 + i + k, y + 6 + i * 30 / 26, C(222, 40, 70)); px(fb, x + 28 - i - k, y + 6 + i * 30 / 26, C(222, 40, 70)); } break;
    case MV_SLEEP: show(fb, g.jokers[g.m1].f, x, y, 0); dark(fb, x, y); break;
    case MV_FOUR: case MV_REPEAT: panel(fb, x, y, CW, CH, NIGHT); text_c(fb, F_L, g.move == MV_FOUR ? "4" : "1/2", x + 15, y + 12, GOLD); break;
    default: panel(fb, x, y, CW, CH, NIGHT); sign(fb, 24, 52, 9, 9, x + 11, y + 8, -1); text_c(fb, F_L, "-1", x + 15, y + 20, GOLD); break;
    }
    text(fb, F_M, t, 39, 79, GOLD); text_wrap(fb, F_M, b, 39, 89, 87, 9, WHITE);
}
static void duel_draw(uint16_t *fb) {
    const int who = who_at(g.round), mood = s_phase == DP_MOVE || s_phase == DP_LOST ? 1 : s_phase == DP_BEATEN ? 2 : 0; char b[128], *o; duel_scene(fb, who, mood, s_phase != DP_INTRO);
    if (s_phase == DP_INTRO) {
        o = cat(b, "Round "); num(o, g.round); text_c(fb, F_M, b, 64, 0, C(255, 255, 255)); low_panel(fb); o = cat(b, "The "); cat(o, WHO_NAME[who]); text_c(fb, F_R, b, 64, 79, GOLD);
        const int nh = hands_of(g.rule); o = cat(b, "Your "); o = num(o, nh); o = cat(o, " hands together must beat their "); o = num(o, nh); o = cat(o, ". Each of theirs gets +"); o = num(o, g.opp_mult); cat(o, " mult."); text_wrap(fb, F_M, b, 5, 94, 120, 10, WHITE); if (s_t0 > .4f) press_a(fb);
    } else if (s_phase == DP_HAND) {
        const int off = (128 - ((s_ntheir - 1) * 20 + CW)) / 2; for (int i = 0; i < s_ntheir; i++) { const float k = mote_clamp01((s_t0 - .1f - i * THEIR_STEP) / .22f); if (k <= 0) continue; show(fb, s_their[i].f, off + i * 20, 68 - (int)(26 * (1 - k) * (1 - k)), 0); }
        if (s_t0 > their_time()) { o = cat(b, HAND_NAMES[g.opp_hand]); o = cat(o, ": "); o = num(o, g.opp_last); box(fb, 0, 113, 128, 14, NIGHT); text_c(fb, F_M, b, 64, 114, GOLD); }
    } else if (s_phase == DP_MOVE) { move_draw(fb); if (s_t0 > .3f) press_a(fb); }
    else { low_panel(fb); const int won = s_phase == DP_BEATEN; if (won) cat(b, "You win!"); else { o = cat(b, "The "); o = cat(o, WHO_NAME[who]); cat(o, " wins"); } text_c(fb, F_R, b, 64, 81, won ? GOLD : WHITE);
        o = cat(b, "You: "); o = num(o, g.score); cat(o, " points"); text_c(fb, F_M, b, 64, 98, WHITE); o = cat(b, WHO_NAME[who]); o = cat(o, ": "); o = num(o, g.opp_score); cat(o, " points"); text_c(fb, F_M, b, 64, 110, DIM); if (s_t0 > .5f) press_a(fb); }
}

/* ---- the pages behind RB: the move, the rule, what comes next ---- */
enum { RP_MOVE, RP_RULE, RP_NEXT, RP_WHO };
static int s_rpage;
static int rule_pages(int *p) {                         /* which pages there are now; in the shop everything is about the round to come */
    const int r = g.round + (g.shop != 0), starts = g.shop && r % 3 == 1; int n = 0;
    if (!g.shop && g.duel && g.move) p[n++] = RP_MOVE;
    if (starts) p[n++] = RP_NEXT; else if (g.rule) p[n++] = RP_RULE;
    if (g.shop || !g.duel) p[n++] = RP_WHO;
    if (!starts) p[n++] = RP_NEXT;
    return n;
}
static void rules_open(void) { s_from = s_st; s_rpage = 0; if (g.shop && (g.round + 1) % 3) { } else if (g.shop) { int p[4]; const int n = rule_pages(p); for (int i = 0; i < n; i++) if (p[i] == RP_WHO) s_rpage = i; } s_st = ST_RULE; sfx(S_MOVE, 0); }
static void rules_keys(void) {
    int p[4]; const int n = rule_pages(p), d = side(MOTE_BTN_LEFT, MOTE_BTN_RIGHT);
    if (d) { s_rpage = (s_rpage + d + n) % n; sfx(S_MOVE, 0); }
    if (hit(MOTE_BTN_A) || hit(MOTE_BTN_B) || hit(MOTE_BTN_MENU) || hit(MOTE_BTN_LB) || hit(MOTE_BTN_RB)) { s_rpage = 0; s_st = s_from; sfx(S_MOVE, 0); }
}
static void rule_card(uint16_t *fb, int r, int su, int from) {      /* the name, the rounds, cards as an example, one sentence */
    static const uint8_t EX[NRULE][5] = { { 0 }, { 0x60, 0xC0, 0x80, 0xB0, 0x40 }, { 0x02, 0x21, 0x73, 0xA0, 0xC1 }, { 0x10, 0x31, 0x52, 0x73, 0xB0 }, { 0x10, 0x40, 0x70, 0x90, 0xC0 }, { 0x43, 0x50, 0x61, 0x72, 0xB3 }, { 0x81, 0x80, 0x83 }, { 0xB0, 0xB1, 0x92, 0xC3, 0x01 }, { 0x91, 0xA0, 0xB2, 0xC3, 0x00 }, { 0x30, 0x32, 0x81, 0x83, 0xC0 } };      /* rank and suit */
    char b[128], *o; b[0] = 0; rule_short(r, su, b); text_c(fb, F_M, b, 64, 18, GOLD); o = cat(b, "Rounds "); o = num(o, from); o = cat(o, " to "); num(o, from + 2); text_c(fb, F_M, b, 64, 29, DIM);
    const int was = g.rule, wass = g.rsuit, mv = g.move; g.rule = r; g.rsuit = su; g.move = MV_NONE;
    if (r == RL_THREE || r == RL_FIVE) for (int k = 0; k < 2; k++) { const int x = k ? 67 : 25; panel(fb, x, 46, 36, 34, S->panel); sign(fb, k ? 24 : 14, 52, 9, 9, x + 14, 49, -1); num(b, k ? discards_of(r) : hands_of(r)); text_c(fb, F_L, b, x + 18, 61, WHITE); text_c(fb, F_M, k ? "discards" : "hands", x + 18, 82, GOLD); }
    else if (r == RL_JOKERS) { const Face f[3] = { jester_card(M_EVEN, 0), jester_card(M_FACE, 1), special(6, 3, M_BASE, 9, 0) }; for (int i = 0; i < 3; i++) { const int x = 7 + i * 42; show(fb, f[i], x, 42, 0); text_c(fb, F_M, i < 2 ? "x2" : "+7", x + 15, 85, i < 2 ? GOLD : DIM); } }
    else { const int n = r == RL_SMALL ? 3 : 5, per = r == RL_SUITS || r == RL_COURT || r == RL_LOW || r == RL_KEEP, x0 = (128 - (n * 25 + 5)) / 2 + (n == 5); int free = 0; while (free == (su & 3) || free == su >> 2) free++; const int suit[5] = { su & 3, su & 3, su >> 2, su >> 2, free };
        for (int i = 0; i < n; i++) { const Card c = mk_card(mk_normal(EX[r][i] >> 4, r == RL_SUITS ? suit[i] : EX[r][i] & 15)); const int t = card_times(&c, r != RL_KEEP || i < 2), x = x0 + i * 25; show(fb, c.f, x, 42, 0); if ((per && !t) || (r == RL_FOUR && i == 4)) dark(fb, x, 42);
            if (per) { b[0] = '+'; num(b + 1, t * rankval(&c)); text_c(fb, F_M, b, x + 13, 85, t > 1 ? GOLD : t ? WHITE : DIM); } }
        if (!per) text_c(fb, F_M, r == RL_FLUSH ? "Flush: x2" : r == RL_FOUR ? "Straight with 4 cards" : r == RL_SMALL ? "Three of a Kind: x2" : r == RL_FIRST ? "First hand: x2" : "Two Pair: x1.5, then half", 64, 85, GOLD); }
    g.rule = was; g.rsuit = wass; g.move = mv; b[0] = 0; rule_words(r, su, b); text_wrap(fb, F_M, b, 4, 97, 122, 10, WHITE);
}
static void rules_draw(uint16_t *fb) {
    int p[4]; const int n = rule_pages(p), k = p[s_rpage % n], r = g.round + (g.shop != 0), cyc = (r - 1) / 3 * 3 + 1, starts = g.shop && r % 3 == 1; char b[128], *o;
    if (k == RP_MOVE) { duel_scene(fb, who_at(g.round), 1, 0); move_draw(fb); }
    else if (k == RP_WHO) { const int d = (r + 2) / 3 * 3, w = who_at(d); duel_scene(fb, w, 0, 0); low_panel(fb); o = cat(b, "Round "); o = num(o, d); o = cat(o, ": the "); cat(o, WHO_NAME[w]); text_c(fb, F_M, b, 64, 80, GOLD); o = cat(b, "In round "); o = num(o, d); o = cat(o, " you play against the "); o = cat(o, WHO_NAME[w]); cat(o, ". The higher total wins."); text_wrap(fb, F_M, b, 5, 93, 120, 10, WHITE); }
    else { head(fb, k == RP_NEXT ? "Next rule" : "Table rule"); if (k == RP_NEXT) rule_card(fb, g.next_rule, g.next_suit, starts ? cyc : cyc + 3); else rule_card(fb, g.rule, g.rsuit, cyc); }
    if (n > 1) { o = num(b, s_rpage % n + 1); o = cat(o, "/"); num(o, n); text(fb, F_M, b, 126 - text_w(F_M, b), 0, DIM); }
}
/* a small tag with the name of the button */
static void rb_tag(uint16_t *fb, int x, int y) { panel(fb, x, y, 18, 11, GOLD); text(fb, F_M, "RB", x + 2, y - 1, NIGHT); }
/* the line at the top of the shop: who or what comes next, and in turn the name of the rule */
static void next_line(uint16_t *fb) {
    char b[40], *o; const int r = g.round + 1, rule = r % 3 == 1, at = rule ? r : (r + 2) / 3 * 3, k = (int)(s_t0 / 1.6f) % (2 + rule); b[0] = 0;
    if (k == 0) { o = cat(b, "In round "); o = num(o, at); cat(o, ":"); } else if (!rule) { o = cat(b, "The "); cat(o, WHO_NAME[who_at(at)]); } else if (k == 1) cat(b, "New rule"); else rule_short(g.next_rule, g.next_suit, b);
    rb_tag(fb, 1, 1); text(fb, F_M, b, 22, 0, GOLD);
}
