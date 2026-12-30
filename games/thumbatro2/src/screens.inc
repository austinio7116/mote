/* What is seen: the table, the scoring show, the title and the menu pages. */

/* ---- the scoring show: one card after the other, then the whole ---- */
static struct { float x, y, t; int16_t b, m; uint8_t coin, f; } s_pop[6]; static int s_popn;
static void score_step(void) {
    if (++s_evi >= s_nev) { s_evi = s_nev; s_t0 = 0; sfx(S_TOTAL, g.score >= need()); for (int i = 0; i < 6; i++) s_pop[i].t = 9; const int n = s_total < 100 ? 6 : s_total < 500 ? 12 : 20; for (int i = 0; i < n; i++) bit(24 + 74 * fx(), 60 + 10 * fx(), 90 * fx() - 45, -70 - 60 * fx(), .8f + .4f * fx(), 1, 0); return; }
    const Ev *e = &s_ev[s_evi]; s_popn = (s_popn + 1) % 6; s_pop[s_popn].f = 0;
    if (e->who >= 64) {      /* the table rule or the opponent's move doubles or halves the whole hand */
        times_half(e->coin, &s_base, &s_mult); if (e->coin == 4) s_pmult = 1; else s_pbase = 1; s_pop[s_popn].x = e->coin == 4 ? 115 : 82; s_pop[s_popn].y = 38; s_pop[s_popn].b = s_pop[s_popn].m = 0; s_pop[s_popn].coin = 0; s_pop[s_popn].f = e->coin; s_pop[s_popn].t = 0; s_evt = .5f; sfx(e->coin == 1 ? S_NO : S_MULT, s_evi); return; }
    Card *c = e->who >= 32 ? &g.jokers[e->who - 32] : e->who >= 16 ? &g.hand[e->who - 16] : &g.played[(int)e->who];
    c->x = c->tx; c->y = c->ty; c->wait = 0; c->turn = 1; c->bump = 5; if (is_rare(&c->f)) sparks(c->tx, c->ty); s_base += e->base; s_mult += e->mult; if (e->base) s_pbase = 1; if (e->mult) s_pmult = 1;
    s_pop[s_popn].x = c->tx + 15; s_pop[s_popn].y = e->who >= 16 && e->who < 32 ? HAND_Y + 14 : e->who >= 32 ? 24 : PLAY_Y + 20; s_pop[s_popn].b = e->base; s_pop[s_popn].m = e->mult; s_pop[s_popn].coin = e->coin; s_pop[s_popn].t = 0;
    s_evt = fmaxf(.17f, .30f - s_evi * .012f); sfx(e->who >= 32 ? S_JOKER : e->mult ? S_MULT : S_BASE, s_evi);
}
static void pop_draw(uint16_t *fb) {
    for (int i = 0; i < 6; i++) { if (s_pop[i].t > .55f || s_st != ST_SCORE) continue;
        if (s_pop[i].f) { const char *q = s_pop[i].f == 4 ? "x2" : s_pop[i].f == 3 ? "x1.5" : "half"; const int w = text_w(F_R, q) + 7; int x = (int)s_pop[i].x - w / 2; if (x + w > 127) x = 127 - w; const int y = (int)(s_pop[i].y - 4 * mote_clamp01(s_pop[i].t * 9)); s_pop[i].t += .02f; panel(fb, x - 1, y - 1, w + 2, 18, WHITE); panel(fb, x, y, w, 16, s_pop[i].f == 1 ? NIGHT : C(176, 110, 16)); text(fb, F_R, q, x + 4, y, WHITE); continue; }
        char b[8]; int n = (s_pop[i].b > 0) + (s_pop[i].m > 0) + s_pop[i].coin, y = (int)(s_pop[i].y - 4 * mote_clamp01(s_pop[i].t * 9)) - (n - 1) * 6; s_pop[i].t += .033f;
        for (int k = 0; k < 3; k++) { if (k == 0 ? s_pop[i].b <= 0 : k == 1 ? s_pop[i].m <= 0 : !s_pop[i].coin) continue; b[0] = '+'; num(b + 1, k == 0 ? s_pop[i].b : k == 1 ? s_pop[i].m : 1);
            int w = text_w(F_M, b) + 5 + (k == 2 ? 8 : 0), x = (int)s_pop[i].x - w / 2; if (x < 1) x = 1; if (x + w > 127) x = 127 - w;
            panel(fb, x - 1, y - 1, w + 2, 14, WHITE); panel(fb, x, y, w, 12, k == 0 ? S->base : k == 1 ? S->mult : C(176, 110, 16)); text(fb, F_M, b, x + 3, y, WHITE); if (k == 2) sign(fb, 34, 52, 7, 7, x + w - 9, y + 2, -1); y += 13; } }
}
static void bits_draw(uint16_t *fb) { for (int i = 0; i < 40; i++) { const Bit *b = &s_bit[i]; if (b->life <= 0 || b->t < 0) continue; const int x = (int)b->x, y = (int)b->y; if (b->kind == 1) { static const uint8_t F[4] = { 0, 1, 2, 1 }; sign(fb, 34 + 8 * F[(int)(b->t * 12 + i) & 3], 52, 7, 7, x - 3, y - 3, -1); } else if ((unsigned)x < 128 && (unsigned)y < 128) { fb[y * 128 + x] = b->c; if (b->t < b->life * .5f && x < 127) fb[y * 128 + x + 1] = b->c; } } }

/* ---- the panel with the score and the two boxes ---- */
static void number_box(uint16_t *fb, int x, int w, int v, uint16_t c, float pulse, int hot) {
    char b[12]; if (v < 0) cat(b, "?"); else num(b, v); const int up = (int)(pulse * 2 + .5f); if (hot) panel(fb, x - 1, 16 - up, w + 2, 18 + up * 2, GOLD); panel(fb, x, 17 - up, w, 16 + up * 2, mix(c, WHITE, (int)(pulse * 12)));
    const MoteFont *f = text_w(F_L, b) <= w - 3 ? F_L : text_w(F_R, b) <= w - 2 ? F_R : F_M; const int y = f == F_L ? 17 : f == F_R ? 18 : 19; text(fb, f, b, x + (w - text_w(f, b) + 1) / 2, y, WHITE);
}
static void score_panel(uint16_t *fb) {
    char b[28], *o; panel(fb, 65, 0, 63, 43, S->panel); if (g.duel) { o = cat(b, "You "); num(o, (int)(s_shown + .5f)); } else { o = num(b, (int)(s_shown + .5f)); o = cat(o, "/"); num(o, g.target); if (text_w(F_M, b) > 60) { o = num(b, (int)(s_shown / 1000)); o = cat(o, "k/"); o = num(o, g.target / 1000); cat(o, "k"); } }
    const int done = s_shown >= need(); text_c(fb, F_M, b, 96, 0, done ? GOLD : WHITE);
    box(fb, 68, 12, 57, 3, mix(S->panel, WHITE, 6)); box(fb, 68, 12, (int)(57 * mote_clamp01(s_shown / need())), 3, GOLD);
    const int hot = s_st == ST_SCORE && s_last + s_base * s_mult >= need(); number_box(fb, 67, 31, s_base, S->base, s_pbase, hot); number_box(fb, 105, 21, s_mult, S->mult, s_pmult, hot); sign(fb, 27, 32, 7, 9, 98, 20, WHITE);
    if (s_st != ST_OVER) { if (g.duel) { num(cat(b, "Beat "), g.opp_score); } else num(cat(b, "Round "), g.round); text_c(fb, F_M, b, 96, 32, g.duel ? RED : DIM); }
}
/* hands and discards left */
static void counts(uint16_t *fb) {
    char b[8]; panel(fb, 104, 56, 24, 30, S->panel); sign(fb, 14, 52, 9, 9, 105, 57, -1); const int hands = hands_of(g.rule) - g.hands_played; num(b, hands); text(fb, F_M, b, 116, 56, hands < 2 ? RED : WHITE);
    sign(fb, 24, 52, 9, 9, 105, 67, -1); num(b, g.discard_limit); text(fb, F_M, b, 116, 65, g.discard_limit ? WHITE : DIM);
    coin(fb, 105, 76); num(b, g.coins); text(fb, F_M, b, 115, 74, GOLD);
}
static void pile(uint16_t *fb) {
    const int n = deck_left(); if (n > 0) { back_make(); if (n > 12) lay(fb, PILE_X - 2, PILE_Y, 0, 0); lay(fb, PILE_X, PILE_Y, 0, 0); }
    char b[8]; num(b, n); const int w = text_w(F_M, b) + 2; panel(fb, PILE_X + 8 - w / 2, PILE_Y + 2, w, 13, NIGHT); text_c(fb, F_M, b, PILE_X + 8, PILE_Y + 2, n < 8 ? GOLD : WHITE);
}

/* ---- what a card does, in words ---- */
static const char *const RANK_ONE[13] = { "Ace", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "Ten", "Jack", "Queen", "King" }, *const RANK_MANY[13] = { "Aces", "Twos", "Threes", "Fours", "Fives", "Sixes", "Sevens", "Eights", "Nines", "Tens", "Jacks", "Queens", "Kings" }, *const SUIT_NAME[4] = { "Hearts", "Spades", "Diamonds", "Clubs" };
static char *adds(char *o, int b, int m) { if (b) { o = cat(o, "+"); o = num(o, b); o = cat(o, " base"); if (m) o = cat(o, "\n"); } if (m) { o = cat(o, "+"); o = num(o, m); o = cat(o, " mult"); } return o; }
static void describe(const Face *f, char *title, char *o, int brief) {
    static const char *const JN[13] = { "", "Base Joker", "Mult Joker", "Rare Joker", "", "", "", "Face Joker", "Ace Joker", "Fibonacci", "Number Joker", "Even Joker", "Odd Joker" }, *const PER[13] = { "", "", "", "", "", "", "", "for each J, Q or K", "for each ace", "for each 2, 3, 5, 8 or K", "for each card from 2 to 10", "for each even card, Q or A", "for each odd card, J or K" }, *const SP[7] = { "", "Bonus ", "Mult ", "Rare ", "Wild ", "Steel ", "Coin " };
    const Mod *m = &f->mod; char *t = title;
    switch (f->kind) {
    case CK_NORMAL: { const int rv = rankval_x(f->rank_x); t = cat(t, SP[m->type]); cat(t, RANK_ONE[f->rank_x]);
        if (m->type == M_STEEL) { o = adds(o, rv + m->base, 0); o = cat(o, brief ? " +" : " when played,\n+"); o = num(o, m->base); cat(o, brief ? " if kept" : " base if you keep it"); }
        else if (m->type == M_WILD) { o = adds(o, rv, 0); cat(o, brief ? " any suit" : "\nCounts as any suit"); }
        else if (m->type == M_COIN) { o = adds(o, rv, 0); cat(o, brief ? " +1 coin" : ", 1 coin, and 1 extra card in your next pack"); }
        else adds(o, rv + m->base, m->mult); } break;
    case CK_JOKER: cat(t, JN[m->type]); if (m->base) { o = cat(o, "+"); o = num(o, m->base); o = cat(o, " base "); } if (m->mult) { o = cat(o, "+"); o = num(o, m->mult); o = cat(o, " mult "); } cat(o, m->once ? "for every hand" : PER[m->type]); break;
    case CK_TAROT_RANK: cat(t, "The Gambler"); o = cat(o, "Removes "); o = num(o, f->level_bonus > 2 ? 4 : 2); o = cat(o, " "); o = cat(o, RANK_MANY[f->param_rank]); cat(o, " from your deck"); break;
    case CK_TAROT_SUIT: cat(t, "The Angel"); o = cat(o, "Removes "); o = num(o, f->level_bonus > 2 ? 4 : 2); o = cat(o, " "); o = cat(o, SUIT_NAME[f->param_suit]); cat(o, " from your deck"); break;
    case CK_TAROT_UPRANK: cat(t, "The Sun"); o = cat(o, "Turns "); o = num(o, f->level_bonus); o = cat(o, " "); o = cat(o, RANK_MANY[f->param_rank]); o = cat(o, " into "); cat(o, RANK_MANY[(f->param_rank + 1) % 13]); break;
    case CK_UPGRADE: cat(t, "Better Hand"); o = cat(o, "Improves "); o = cat(o, HAND_NAMES[f->hand_type]); o = cat(o, ":\n+"); o = num(o, f->level_bonus * 10); o = cat(o, " base +"); o = num(o, f->level_bonus); cat(o, " mult"); break;
    }
}
static void name_row(uint16_t *fb, const char *s, uint16_t c, const char *lvl) { box(fb, 0, 44, 128, 12, NIGHT); const int w = text_w(F_M, s) + (lvl ? text_w(F_M, lvl) + 4 : 0); int x = 64 - w / 2; text(fb, F_M, s, x, 44, c); if (lvl) text(fb, F_M, lvl, x + text_w(F_M, s) + 4, 44, GOLD); }
static void hand_name(uint16_t *fb) { char l[8]; if (s_hand < 0) { name_row(fb, "Unknown hand", WHITE, 0); return; } int v = g.hand_lvl[s_hand]; if (v) { l[0] = '+'; num(l + 1, v); } name_row(fb, HAND_NAMES[s_hand], WHITE, v ? l : 0); }
/* Picked and pointed at are two different things. Picked: the card stands up out of the row in a gold edge, with a tick. Pointed at: it stays where it is and an arrow hangs over it, above the tick if it has one. */
static void px(uint16_t *fb, int x, int y, uint16_t c) { if ((unsigned)x < 128 && (unsigned)y < 128) fb[y * 128 + x] = c; }
static void tick(uint16_t *fb, int x, int y) {
    static const char *const T[9] = { "..kkkkk..", ".kgggggk.", "kgggggwgk", "kggggwwgk", "kgwgwwggk", "kgwwwgggk", "kggwggggk", ".kgggggk.", "..kkkkk.." };
    for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) if (T[j][i] != '.') px(fb, x + i, y + j, T[j][i] == 'k' ? NIGHT : T[j][i] == 'g' ? S->sel : 0xFFFF);
}
static void arrow(uint16_t *fb, int cx, int tip, int shaft) {      /* tip: the row of its lowest point */
    for (int j = -shaft; j < 8; j++) for (int i = 0; i < 11; i++) { int in, rim; if (j < 1) { in = j > -shaft && i >= 4 && i <= 6; rim = i >= 3 && i <= 7; } else { in = j < 7 && i >= j && i <= 10 - j; rim = i >= j - 1 && i <= 11 - j; if (j == 1 && !(i >= 1 && i <= 9)) in = 0; }
        if (in || rim) px(fb, cx - 5 + i, tip - 6 + j, in ? 0xFFFF : NIGHT); }
}
#define COMING(c) ((c)->wait > 0 || ((c)->turn < 1 && !hidden(c)))
static void hand_marks(uint16_t *fb, const Card *c);
static void marks(uint16_t *fb, const Card *c, int n, int cur) {
    for (int i = 0; i < n; i++) if (c[i].selected && c[i].wait <= 0) tick(fb, (int)floorf(c[i].x + .5f) + 1, (int)floorf(c[i].y + .5f) - 5);
    if (cur < 0 || cur >= n || COMING(&c[cur])) return;
    const int x = (int)floorf(c[cur].x + .5f), y = (int)floorf(c[cur].y + .5f), up = fmodf(s_t, .9f) < .45f; int cx = x + (c[cur].selected ? 5 : 15); if (c == g.hand && cx > 98) cx = 98;      /* clear of the counts */
    if (c[cur].selected) arrow(fb, cx, y - 6 - up, 1); else arrow(fb, cx, y - 2 - up, 2);
}
static void row_draw(uint16_t *fb, Card *c, int n, int cur) {
    for (int i = n - 1; i >= 0; i--) if (COMING(&c[i])) draw_card(fb, &c[i], 0);      /* cards still coming from the pile go below */
    for (int i = 0; i < n; i++) if (!COMING(&c[i])) { draw_card(fb, &c[i], c[i].selected); if (c == g.hand) hand_marks(fb, &c[i]); }
    marks(fb, c, n, cur);
}
static void head(uint16_t *fb, const char *s), show(uint16_t *fb, Face f, int x, int y, int hl); static Face special(int r, int s, int t, int b, int m), jester_card(int t, int rar);
#include "table.inc"
#include "shop.inc"
static void table_draw(uint16_t *fb) {
    char t[32], b[96]; table(fb); const int look = s_st == ST_JOKER, st = look ? s_from : s_st, pack = st == ST_BOOSTER || st == ST_PACK || st == ST_TAKE || st == ST_SHOP;
    if (s_st == ST_SHOP) { shop_draw(fb); return; }
    for (int i = g.njok; i < 2; i++) { const int x = 1 + i * 31; box(fb, x + 2, 1, CW - 4, 1, S->mark); box(fb, x + 2, CH, CW - 4, 1, S->mark); box(fb, x, 3, 1, CH - 4, S->mark); box(fb, x + CW - 1, 3, 1, CH - 4, S->mark); }
    if (pack) {
        /* the pack: what the card under the finger does, over the row of cards */
        const Face *f = look && s_cur < g.njok ? &g.jokers[s_cur].f : st == ST_BOOSTER && s_cur < g.nboost ? &g.booster[s_cur].f : 0;
        if (f) { describe(f, t, b, 0); if (s_notet > 0 && !look && s_more) cat(b, s_more); if (look && f->kind == CK_JOKER && s_sure) { cat(t, "Remove this joker?"); cat(b, "Press B again to remove it for good."); } name_row(fb, s_notet > 0 && !look ? s_note : t, GOLD, 0); text_wrap(fb, F_M, b, 3, 55, 124, look ? 9 : 8, WHITE); }
        if (st == ST_BOOSTER || st == ST_SHOP) { const int k = nsel(g.booster, g.nboost); panel(fb, 65, 0, 63, 43, S->panel); text_c(fb, F_M, look ? "Jokers" : PACKS[g.ptype].name, 96, 1, GOLD);
            if (look) { text_c(fb, F_M, s_sure ? "B: yes" : "B: remove", 96, 15, WHITE); text_c(fb, F_M, s_sure ? "A: no" : "A: back", 96, 28, DIM); }
            else { num(cat(num(cat(t, "Picked "), k), "/"), g.keep); text_c(fb, F_M, k ? t : g.keep == 1 ? "Pick 1 card" : "Pick up to 2", 96, 15, k ? WHITE : DIM); text_c(fb, F_M, k ? "A: take" : "Up: pick", 96, 28, k ? GOLD : WHITE); } }
    } else {
        score_panel(fb);
        if (s_notet > 0 && st == ST_PLAY) name_row(fb, s_note, GOLD, 0); else if (st == ST_SCORE || (st == ST_PLAY && nsel(g.hand, g.nhand))) hand_name(fb); else { t[0] = 0; if (st == ST_PLAY && g.duel && g.move) move_short(t); else if (st == ST_PLAY && g.rule) rule_short(g.rule, g.rsuit, t); if (t[0]) { box(fb, 0, 44, 128, 12, NIGHT); text_c(fb, F_M, t, 74, 44, WHITE); } else name_row(fb, st == ST_PLAY ? "Pick 1 to 5 cards" : "", DIM, 0); }
        if (st == ST_PLAY && !look && (g.rule || g.duel) && s_notet <= 0) rb_tag(fb, 1, 45);
        if (st == ST_PLAY && s_notet <= 0) { const int k = nsel(g.hand, g.nhand); if (k) { num(cat(num(b, k), "/"), most_cards()); text(fb, F_M, b, 126 - text_w(F_M, b), 44, k == most_cards() ? GOLD : DIM); } }
        if (look) box(fb, 0, 56, 128, 38, S->panel); else if (st != ST_WON && st != ST_OVER) { if (st != ST_SCORE) pile(fb); counts(fb); }
        if (st == ST_PLAY) {
            const Face *f = look ? &g.jokers[s_cur].f : s_cur < g.nhand ? &g.hand[s_cur].f : 0;
            if (f && (look || g.hand[s_cur].turn >= 1)) { const Card *cc = look ? 0 : &g.hand[s_cur]; describe(f, t, b, 1);
                if (cc && hidden(cc)) { b[0] = t[0] = 0; cat(t, "Face down"); cat(b, "You see it when you play it"); }
                else if (cc && f->kind == CK_NORMAL) { Face q = *f; const int k = card_times(cc, g.rule != RL_KEEP); if (g.rule == RL_JOKERS) { if (q.mod.type != M_WILD && q.mod.type != M_COIN) q.mod.type = 0; q.mod.base = q.mod.mult = 0; describe(&q, t, b, 1); } if (!k) { b[0] = 0; cat(b, g.rule == RL_KEEP ? "Adds only if you keep it" : "Adds nothing"); } else if (k > 1) { char *o = cat(b, "+"); o = num(o, k * rankval(cc) + (q.mod.type == M_STEEL ? 0 : q.mod.base)); o = cat(o, " base"); if (q.mod.mult) { o = cat(o, " +"); o = num(o, q.mod.mult); cat(o, " mult"); } } if (locked(cc)) { t[0] = 0; cat(t, "Locked card"); } if (must(cc)) { t[0] = 0; cat(t, "Pinned card"); } }
                text(fb, F_M, t, 3, 55, GOLD); char *q; int x = 3; if (!look) while ((q = strchr(b, '\n'))) *q = ' ';
                if (!look && text_w(F_M, b) > 86 && (q = strstr(b, " base"))) { *q = 0; text(fb, F_M, b, x, 63, BLUE); x += text_w(F_M, b) + 3; q += 6; } else q = b;      /* both on one line: where it is too long, the blue number says it is the base */
                text_wrap(fb, F_M, q, x, 63, look ? 122 : 125 - x, 8, WHITE); }
        }
    }
    for (int i = 0; i < g.njok; i++) { draw_card(fb, &g.jokers[i], look && i == s_cur); if (g.move == MV_SLEEP && g.m1 == i && g.jokers[i].y > 0) dark(fb, (int)(g.jokers[i].x + .5f), (int)(g.jokers[i].y - g.jokers[i].bump + .5f)); }
    for (int i = 0; i < g.nplayed; i++) draw_card(fb, &g.played[i], 0);
    if (pack) { if (st != ST_PACK || s_t0 > .75f) row_draw(fb, g.booster, g.nboost, !look && st == ST_BOOSTER ? s_cur : -1); } else row_draw(fb, g.hand, g.nhand, !look && st == ST_PLAY ? s_cur : -1);
    for (int i = 0; i < s_nout; i++) { Card c = s_out[i]; c.bump = 0; draw_card(fb, &c, 0); }
    if (st == ST_PACK && s_t0 < 1.3f) tear_draw(fb);
    if (st == ST_SCORE && s_evi >= s_nev) { const float k = mote_clamp01(.12f + s_t0 / .4f); big_num(fb, (int)(s_total * (1 - (1 - k) * (1 - k))), 64, 68); }
    pop_draw(fb);
    if (st == ST_WON) won_draw(fb);
    if (st == ST_OVER) {
        const int y = 38 - (int)(60 * powf(1 - mote_clamp01(s_t0 / .35f), 2)); panel(fb, 1, y - 1, 126, 90, NIGHT); panel(fb, 2, y, 124, 88, S->panel); box(fb, 4, y + 2, 120, 1, S->mult); box(fb, 4, y + 85, 120, 1, S->mult); text_c(fb, F_L, "Game over", 64, y + 4, WHITE);
        text_c(fb, F_M, s_cur == 1 ? "No cards left in the deck" : s_cur == 2 ? "You gave up" : s_cur == 3 ? "Your opponent won" : "No hands left", 64, y + 20, DIM); char *o = cat(b, "Round "); o = num(o, g.round); if (s_newbest & 1 && g.round > 1) cat(o, ": your best!"); text_c(fb, F_M, b, 64, y + 33, s_newbest & 1 && g.round > 1 ? GOLD : WHITE);
        if (g.best_hand) { o = cat(b, "Best hand "); num(o, g.best_hand); text_c(fb, F_M, b, 64, y + 45, s_newbest & 2 ? GOLD : WHITE); text_c(fb, F_M, HAND_NAMES[g.best_type], 64, y + 56, BLUE); }
        if (s_t0 > .7f) text_c(fb, F_M, "A: play again  B: title", 64, y + 72, DIM);
    }
    bits_draw(fb);
}

/* ---- the title, "Your deal": the name in neon, the joker across the table, your thumbs on the cards ---- */
static int s_run_there;
static void title_open(void) { s_run_there = run_there(); s_row = s_run_there ? 0 : 1; go(ST_TITLE); }
static const char *const TITLE[4] = { "Continue", "New game", "How to play", "Options" };
static void title_keys(void) {
    int d = side(MOTE_BTN_LEFT, MOTE_BTN_RIGHT); if (!d) d = side(MOTE_BTN_UP, MOTE_BTN_DOWN); if (d) { do s_row = (s_row + d + 4) & 3; while (!s_row && !s_run_there); sfx(S_MOVE, 0); }
    if (!hit(MOTE_BTN_A) || s_t0 < .2f) return; sfx(S_OK, 0);
    if (s_row == 0) { if (!run_load()) { s_run_there = 0; s_row = 1; } } else if (s_row == 1) game_new(); else { s_back = ST_TITLE; s_page = 0; go(s_row == 2 ? ST_HELP : ST_OPT); s_row = s_row == 2 ? 2 : 0; }
}
static unsigned title_hash(unsigned v) { v = (v ^ 0x9E37u) * 2654435761u; v ^= v >> 15; v *= 2246822519u; return v ^ v >> 13; }
/* 0 dark .. 2 full: the letters strike one after the other when the page opens; later, seldom, one of them drops out for a moment */
static int neon_lit(int i) {
    const float u = s_t0 - .25f - .1f * (float)(title_hash((unsigned)i) % 9u); if (u < 0) return 0;
    if (u < .42f) { static const uint8_t F[7] = { 2, 0, 1, 0, 2, 0, 1 }; return F[(int)(u / .06f) % 7]; }
    const int n = (int)(s_t0 / 9); const unsigned r = title_hash((unsigned)n + 77); const float v = s_t0 - 9 * n - 2 - (float)(r >> 8 & 3);
    if (n && (int)(r % 10u) == i && v > 0 && v < .3f) { static const uint8_t F[5] = { 0, 1, 2, 0, 1 }; return F[(int)(v / .06f) % 5]; }
    return 2;
}
/* the made card, turned by three slips of whole pixels: nothing is lost and nothing blurred. t = -tan(a / 2), s = sin(a), both in 1024ths */
static void lay_turned(uint16_t *fb, int cx, int cy, int t, int s) {
#define SLIP(k, v) (((k) * (2 * (v) + 1) + 1024) >> 11)      /* k * (v + 1/2), rounded */
    for (int j = -1; j <= CH; j++) for (int i = -1; i <= CW; i++) {
        const int rim = i < 0 || j < 0 || i == CW || j == CH; if (rim && (i < 2 || i > CW - 3) && (j < 2 || j > CH - 3)) continue;
        const uint16_t c = rim ? C(10, 6, 20) : s_cb[j * CW + i]; if (c == KEY) continue;
        int x = i - CW / 2, y = j - CH / 2; x += SLIP(t, y); y += SLIP(s, x); x += SLIP(t, y); x += cx; y += cy; if ((unsigned)x < 128 && (unsigned)y < 128) fb[y * 128 + x] = c;
    }
#undef SLIP
}
static void title_draw(uint16_t *fb) {
    /* the wall and the table; the third and fourth colour are the light of the sign on the bricks */
    int lit[10], pink = 0, blue = 0; for (int i = 0; i < 10; i++) { lit[i] = neon_lit(i); if (i < 5) pink += lit[i]; else blue += lit[i]; }
    uint16_t pal[15]; memcpy(pal, pic_scene_pal, sizeof pal); pal[2] = mix(pal[0], pal[2], pink * 32 / 10); pal[3] = mix(pal[0], pal[3], blue * 32 / 10);
    const uint8_t *q = pic_scene_ix; for (uint16_t *p = fb; p < fb + 128 * 128; p += 2, q++) { p[0] = pal[(*q & 15) - 1]; p[1] = pal[(*q >> 4) - 1]; }
    for (int i = 0; i < 10; i++) { const uint16_t glow = i < 5 ? C(255, 60, 156) : i < 9 ? C(40, 184, 240) : C(255, 200, 60), core = i < 5 ? C(255, 232, 244) : i < 9 ? C(232, 252, 255) : C(255, 246, 214), off = C(74, 60, 92); const int k = lit[i];
        for (int y = 0; y < 16; y++) for (int x = 0; x < 12; x++) { const int a = y * 120 + i * 12 + x, v = pic_neon_ix[a >> 1] >> (a & 1 ? 4 : 0) & 15; if (!v || (v == 2 && !k)) continue; uint16_t *p = &fb[(y + 2) * 128 + 4 + i * 12 + x]; *p = v == 1 ? k == 2 ? core : k ? glow : off : k == 2 ? glow : mix(*p, glow, 12); } }
    /* the eyes: now and then a blink, a look to the side or down at the card */
    { const float u = fmodf(s_t0, 3.7f); const unsigned r = title_hash((unsigned)(s_t0 / 3.7f) + 5) % 10u; const int on = u > 1.2f; int dx = 0, dy = 0, shut = r < 4 && u > 1.2f && u < 1.32f; if (on && u < 2.3f) { if (r == 4 || r == 5) dx = -2; else if (r == 6) dx = 2; else if (r == 7) dy = 1; }
      if (!shut) for (int e = 0; e < 2; e++) box(fb, (e ? 70 : 57) + dx, 64 + dy, 2, 3 - dy, C(255, 224, 60)); }
    /* the hand: a card from each of four styles; the rare one in the middle belongs to the chosen style */
    { static const struct { uint8_t deck, rank, suit, x, y; int16_t t, s; } H[4] = { { 0, 11, 0, 24, 118, 218, -416 }, { 2, 12, 1, 43, 109, 108, -213 }, { 4, 11, 2, 86, 109, -108, 213 }, { 1, 12, 2, 105, 118, -218, 416 } }; const Deck *own = S; Face f; memset(&f, 0, sizeof f); f.kind = CK_NORMAL;
      for (int i = 0; i < 4; i++) { S = &DECK[H[i].deck]; f.rank_x = H[i].rank; f.suit_y = H[i].suit; f.mod.type = M_NONE; compose(&f, 0); lay_turned(fb, H[i].x, H[i].y, H[i].t, H[i].s); }
      S = own; f.rank_x = 11; f.suit_y = 0; f.mod.type = M_RARE; compose(&f, 20); lay(fb, 49, 83 - (int)floorf(1.5f * sinf(s_t * 1.6f) + .5f), 1, 0); }
    for (int m = 0; m < 2; m++) for (int y = 0; y < 29; y++) for (int x = 0; x < 54; x++) { const uint16_t c = pic_at(&pic_thumb, x, y); const int X = m ? 130 - x : x - 3; if (c != KEY && (unsigned)X < 128) fb[(99 + y) * 128 + X] = c; }
    const char *s = TITLE[s_row]; const int w = text_w(F_R, s), n = (int)(fmodf(s_t, 1.2f) < .6f); const uint16_t gold = C(255, 200, 60); text_c(fb, F_R, s, 64, 18, C(255, 246, 224)); text(fb, F_R, "<", 64 - w / 2 - 12 - n, 18, gold); text(fb, F_R, ">", 64 + w / 2 + 6 + n, 18, gold);
}

/* ---- menu pages ---- */
static void head(uint16_t *fb, const char *s) { table(fb); box(fb, 0, 0, 128, 17, S->panel); text_c(fb, F_R, s, 64, 1, GOLD); }
static const char *const PAUSE[7] = { "Continue", "Poker hands", "Your deck", "How to play", "Options", "Title screen", "Give up" };
#define HELPN 11
static void menu_keys(void) {
    const int d = side(MOTE_BTN_UP, MOTE_BTN_DOWN), e = side(MOTE_BTN_LEFT, MOTE_BTN_RIGHT), a = hit(MOTE_BTN_A), b = hit(MOTE_BTN_B) || hit(MOTE_BTN_MENU);
    if (s_st == ST_PAUSE) {
        if (d) { s_row = (s_row + d + 7) % 7; s_sure = 0; sfx(S_MOVE, 0); } if (b) { s_st = s_from; sfx(S_MOVE, 0); return; } if (!a) return; sfx(S_OK, 0); s_back = ST_PAUSE; s_page = 0;
        switch (s_row) { case 0: s_st = s_from; break; case 1: go(ST_HANDS); break; case 2: go(ST_DECK); break; case 3: go(ST_HELP); break; case 4: go(ST_OPT); s_row = 0; break; case 5: run_save(); title_open(); break; case 6: if (!s_sure) { s_sure = 1; break; } s_sure = 0; g.nboost = 0; over(2); break; }
        return;
    }
    if (s_st == ST_OPT) {
        if (d) { s_row = (s_row + d + 6) % 6; sfx(S_MOVE, 0); }
        if ((a && s_row < 5) || (e && s_row < 5)) { if (s_row == 0) { s_opt.style = (uint8_t)((s_opt.style + (e < 0 ? NDECK - 1 : 1)) % NDECK); S = &DECK[s_opt.style]; } else if (s_row == 1) s_suits = s_opt.suits = (uint8_t)((s_opt.suits + (e < 0 ? 2 : 1)) % 3); else if (s_row == 3) { s_opt.sound ^= 1; } else if (s_row == 2) s_faces = s_opt.faces ^= 1; else if (s_row == 4) { s_opt.sort = (uint8_t)((s_opt.sort + (e < 0 ? 2 : 1)) % 3); hand_sort(); } sound_start(); sfx(S_OK, 0); }
        if (b || (a && s_row == 5)) { opt_save(); sfx(S_MOVE, 0); s_row = s_back == ST_PAUSE ? 4 : 3; s_st = s_back; if (s_from == ST_PLAY && s_back == ST_PAUSE) row_layout(g.hand, g.nhand, s_cur); }
        return;
    }
    if (s_st == ST_HANDS) { const int q = d + e; if (q && s_page + q >= 0 && s_page + q <= 4) { s_page += q; sfx(S_MOVE, 0); } }
    if (s_st == ST_HELP) { const int q = d + e + a; if (q && s_page + q >= 0) { if (s_page + q >= HELPN) { if (a) { s_st = s_back; sfx(S_OK, 0); return; } } else { s_page += q; sfx(S_MOVE, 0); } } }
    if (b || (a && s_st != ST_HELP)) { s_st = s_back; sfx(S_MOVE, 0); }
}
static void show(uint16_t *fb, Face f, int x, int y, int hl) { compose(&f, x + y * 2); lay(fb, x, y, 1, hl); }
static Face special(int r, int s, int t, int b, int m) { Face f = mk_normal(r, s); f.mod.type = (uint8_t)t; f.mod.base = (int16_t)b; f.mod.mult = (int16_t)m; return f; }
static Face jester_card(int t, int rar) { Face f; memset(&f, 0, sizeof f); f.kind = CK_JOKER; f.rarity = (uint8_t)rar; f.mod.type = (uint8_t)t; return f; }
static Face other(int k) { Face f; memset(&f, 0, sizeof f); f.kind = (uint8_t)k; f.level_bonus = k == CK_UPGRADE ? 1 : 2; f.param_rank = 6; f.param_suit = 3; return f; }
static void help_draw(uint16_t *fb) {
    static const char *const T[HELPN] = { "The goal", "Buttons", "The table", "The score", "Special cards", "Special cards", "Coins", "Packs", "Jokers", "Table rules", "Opponents" }; char b[12], *o; head(fb, T[s_page]);
    switch (s_page) {
    case 0: show(fb, mk_normal(9, 0), 11, 18, 0); show(fb, mk_normal(10, 0), 30, 18, 0); show(fb, mk_normal(11, 0), 49, 18, 0); show(fb, mk_normal(12, 0), 68, 18, 0); show(fb, mk_normal(0, 0), 87, 18, 0); text_wrap(fb, F_M, "Score enough points to win each round. You get 4 poker hands and 4 discards. The target goes up every round.", 4, 62, 121, 11, WHITE); break;
    case 1: text_wrap(fb, F_M, "Left, Right: move\nUp: pick a card\nDown: put it back\nA: play picked cards\nB: discard picked cards\nLB: see your jokers\nRB: rules and opponent\nMenu: hands and deck", 4, 20, 122, 13, WHITE); break;
    case 2: { static const char *const W[3] = { "Hands left", "Discards left", "Cards in the deck" }; for (int i = 0; i < 3; i++) { const int y = 22 + i * 16; panel(fb, 4, y, 18, 13, S->panel); if (i < 2) sign(fb, 14 + 10 * i, 52, 9, 9, 8, y + 2, -1); else text(fb, F_M, "44", 6, y + 1, WHITE); text(fb, F_M, W[i], 28, y + 1, WHITE); }
        text_wrap(fb, F_M, "Your score is the left box (base) times the right box (mult). If the deck runs out, you lose.", 4, 76, 121, 11, WHITE); } break;
    case 3: text_wrap(fb, F_M, "Every poker hand has a base score and a multiplier (mult). Cards you play add to the base: Ace 14, King 13, Queen 12, Jack 11, others their number. Your score is base times mult.", 4, 20, 121, 11, WHITE); break;
    case 4: case 5: { const Face f[6] = { special(6, 3, M_BASE, 9, 0), special(8, 0, M_MULT, 0, 3), special(11, 1, M_WILD, 0, 0), special(4, 2, M_STEEL, 40, 0), special(12, 0, M_COIN, 0, 0), special(0, 3, M_RARE, 15, 3) }; static const char *const W[6] = { "Bonus", "Mult", "Wild", "Steel", "Coin", "Rare" };
        const int k = (s_page - 4) * 3; for (int i = 0; i < 3; i++) { const int x = 7 + i * 42; show(fb, f[k + i], x, 21, 0); text_c(fb, F_M, W[k + i], x + 15, 64, GOLD); }
        text_wrap(fb, F_M, k ? "Steel adds base while in your hand. Coin pays 1 coin when played. Rare adds base and mult." : "Bonus cards add to the base. Mult cards add to the mult. Wild cards count as any suit.", 4, 79, 121, 11, WHITE); } break;
    case 6: { static const char *const W[5] = { "Win the round", "Each unused hand", "Each unused discard", "Double the target", "Coin card played" }; static const uint8_t N[5] = { 3, 1, 1, 2, 1 }; for (int i = 0; i < 5; i++) { text(fb, F_M, W[i], 4, 19 + i * 12, WHITE); for (int k = 0; k < N[i]; k++) coin(fb, 115 - 9 * k, 20 + i * 12); }
        text_wrap(fb, F_M, "Beating an opponent pays 5, not 3. Spend coins on packs or save them.", 4, 84, 121, 11, GOLD); } break;
    case 7: show(fb, other(CK_TAROT_RANK), 2, 18, 0); show(fb, other(CK_TAROT_SUIT), 33, 18, 0); show(fb, other(CK_TAROT_UPRANK), 64, 18, 0); show(fb, other(CK_UPGRADE), 95, 18, 0); text_wrap(fb, F_M, "Buy packs after each round. These cards work at once: they change your deck or make a poker hand worth more.", 4, 62, 121, 11, WHITE); break;
    case 8: show(fb, jester_card(M_EVEN, 0), 2, 18, 0); show(fb, jester_card(M_FACE, 1), 33, 18, 0); show(fb, jester_card(M_FIB, 2), 64, 18, 0); show(fb, jester_card(M_RARE, 2), 95, 18, 0); text_wrap(fb, F_M, "Jokers help every hand you play. You can hold 2. To remove one, press LB in the shop, then B twice.", 4, 63, 121, 11, WHITE); break;
    case 9: show(fb, mk_normal(6, 0), 11, 18, 0); show(fb, mk_normal(12, 0), 38, 18, 0); show(fb, mk_normal(8, 3), 65, 18, 0); show(fb, mk_normal(11, 3), 92, 18, 0); dark(fb, 65, 18); dark(fb, 92, 18); text_wrap(fb, F_M, "From round 4 there is a table rule, and a new one every 3 rounds. Dark cards add nothing. Press RB to read the rule and the next one.", 4, 62, 121, 11, WHITE); break;
    case 10: for (int y = 17; y < 62; y++) for (int x = 0; x < 128; x++) fb[y * 128 + x] = wall(x, y); face_draw(fb, WHO_JOKER, 0, 16, 11); box(fb, 0, 0, 128, 17, S->panel); text_c(fb, F_R, T[s_page], 64, 1, GOLD); box(fb, 0, 62, 128, 66, S->table);
        text_wrap(fb, F_M, "In every third round an opponent plays before each of your hands and makes a move against you. The higher total wins.", 4, 62, 121, 11, WHITE); break;
    }
    o = num(b, s_page + 1); o = cat(o, "/"); num(o, HELPN); text(fb, F_M, b, 126 - text_w(F_M, b), 3, DIM);
}
static void menu_draw(uint16_t *fb) {
    char b[32], *o;
    if (s_st == ST_PAUSE) { head(fb, "ThumbAtro 2"); for (int i = 0; i < 7; i++) { const int y = 20 + i * 15; if (i == s_row) { panel(fb, 14, y, 100, 14, S->sel); } text_c(fb, F_M, i == 6 && s_sure ? "Really give up?" : PAUSE[i], 64, y + 1, i == s_row ? i == 6 ? GOLD : WHITE : DIM); } return; }
    if (s_st == ST_HANDS) { head(fb, "Poker hands"); for (int i = 0; i < 9; i++) { const int k = 12 - i - s_page, y = 20 + i * 12, l = g.hand_lvl[k]; if (i & 1) box(fb, 0, y, 128, 12, S->mark); text(fb, F_M, HAND_NAMES[k], 3, y, l ? GOLD : WHITE); num(b, HAND_MULT[k] + l); int x = 125 - text_w(F_M, b); text(fb, F_M, b, x, y, RED); x = 107 - 4; sign(fb, 27, 32, 7, 9, 101, y, DIM); num(b, HAND_BASE[k] + 10 * l); text(fb, F_M, b, 99 - text_w(F_M, b), y, BLUE); } const int n = (int)(fmodf(s_t, 1.f) * 2); if (s_page < 4) for (int i = 0; i < 4; i++) box(fb, 118 + i, 7 + i + n, 7 - 2 * i, 1, GOLD); else for (int i = 0; i < 4; i++) box(fb, 121 - i, 6 + i, 1 + 2 * i, 1, GOLD); return; }
    if (s_st == ST_DECK) {
        uint8_t all[4][13] = { { 0 } }, left[4][13] = { { 0 } }; int sp = 0; for (int i = 0; i < g.ncol; i++) { all[g.col[i].suit_y][g.col[i].rank_x]++; sp += g.col[i].mod.type != 0; } for (int i = g.draw_ptr; i < g.ndeck; i++) left[g.col[g.deck[i]].suit_y][g.col[g.deck[i]].rank_x]++;
        head(fb, "Your deck"); for (int r = 0; r < 13; r++) sign(fb, ((r + 0) % 13) * 9, 22, 8, 9, 11 + r * 9 - (r == 9), 21, WHITE);
        for (int s = 0; s < 4; s++) { const int y = 33 + s * 15; panel(fb, 0, y, 128, 14, S->paper[0]); sign(fb, s * 8, 14, 7, 7, 2, y + 3, INKS[s]); for (int r = 0; r < 13; r++) { if (!all[s][r]) continue; b[0] = (char)('0' + (left[s][r] > 9 ? 9 : left[s][r])); b[1] = 0; text(fb, F_M, b, 11 + r * 9 + (7 - text_w(F_M, b)) / 2 + 1, y + 1, left[s][r] ? INKS[s] : mix(S->paper[0], INKS[s], 9)); } }
        o = num(b, deck_left()); o = cat(o, " of "); o = num(o, g.ncol); cat(o, " cards left"); text_c(fb, F_M, b, 64, 96, WHITE); o = num(b, sp); cat(o, sp == 1 ? " special card" : " special cards"); text_c(fb, F_M, b, 64, 111, GOLD); return;
    }
    if (s_st == ST_OPT) { static const char *const N[6] = { "Card style", "Suits", "Number cards", "Sound", "Hand order", "Back" }, *const W[2] = { "Off", "On" }, *const F[2] = { "Big suit", "Pips" }, *const U[3] = { "Standard", "2 colours", "4 colours" }, *const Q[3] = { "As dealt", "By rank", "By suit" }; head(fb, "Options");
        for (int i = 0; i < 6; i++) { const int y = 18 + i * 11; if (i == s_row) panel(fb, 1, y, 126, 12, S->sel); text(fb, F_M, N[i], 4, y, i == s_row ? WHITE : DIM); const char *v = i == 0 ? S->name : i == 1 ? U[s_opt.suits] : i == 2 ? F[s_opt.faces] : i == 3 ? W[s_opt.sound] : i == 4 ? Q[s_opt.sort] : ""; text(fb, F_M, v, 125 - text_w(F_M, v), y, GOLD); }
        if (s_row == 1) { show(fb, mk_normal(6, 0), 2, 86, 0); show(fb, mk_normal(11, 1), 33, 86, 0); show(fb, mk_normal(10, 2), 64, 86, 0); show(fb, mk_normal(8, 3), 95, 86, 0); return; }
        show(fb, special(12, 0, M_RARE, 10, 2), 2, 86, 0); show(fb, jester_card(M_MULT, 1), 33, 86, 0); show(fb, mk_normal(6, 1), 64, 86, 0); back_make(); lay(fb, 95, 86, 0, 0); return; }
    help_draw(fb);
}
#ifdef MOTE_HOST
/* Switches for pictures and tests, on the computer only: TA_SEED, TA_GO=play|pack|over|won, TA_JOK="type,rarity,base,mult;..", TA_HAND="rank,suit,type,base,mult;..", TA_BOOST=<first kind>, TA_ROUND, TA_AUTO=1 */
static int robot_want(void) { const int nh = hands_of(g.rule); return ((g.duel ? (int)((float)g.opp_score / g.opp_turns * nh) + 1 : g.target) - g.score) / (nh - g.hands_played); }
static void robot(void) {      /* plays: the best hand it can find, the first two cards of a pack */
    static int n; if (++n % 3) return; if (s_st == ST_TITLE || s_st == ST_OVER) { if (s_t0 > .5f) { char b[60]; snprintf(b, 60, "OVER round %d best %d cards %d", g.round, g.best_hand, g.ncol); mote->log(b); game_new(); } return; }
    if (s_st == ST_RULE) { if (s_t0 > .2f) s_st = s_from; return; } if (s_st == ST_DUEL) { if (s_t0 > .6f) duel_next(); return; }
    if (s_st == ST_PLAY) { int bm = 0; const int best = my_best(&bm, 0), stay = g.move == MV_LOCK || g.move == MV_MUST ? hand_at(g.m1) : -1;
        const int want = robot_want(); if (best < want && g.discard_limit > 0) { int c = 0; for (int i = 0; i < g.nhand; i++) if (!(bm >> i & 1) && i != stay && c < 5) { g.hand[i].selected = 1; c++; } if (c) { discard(); return; } } for (int i = 0; i < g.nhand; i++) g.hand[i].selected = bm >> i & 1; play_hand(); }
    else if (s_st == ST_BOOSTER && s_t0 > .5f) { int k = 0, j = g.njok; for (int i = 0; i < g.nboost && k < g.keep; i++) { if (g.booster[i].f.kind == CK_JOKER) { if (j >= 2) { if (rnd() & 1) joker_drop(0), j--; else continue; } j++; } g.booster[i].selected = 1; k++; } if (!k) { take(1); return; } take(0); }
    else if (s_st == ST_SHOP && s_t0 > .5f) { int b = -1; for (int i = 0; i < 3; i++) if (g.offer[i] >= 0 && PACKS[g.offer[i]].price <= g.coins && (b < 0 || PACKS[g.offer[i]].price > PACKS[g.offer[b]].price)) b = i; s_cur = b < 0 ? 4 : b; shop_buy(); }
}
/* TA_AUTO=2: plays at the pace of a person, for films. It plans with robot()'s eye, then moves and picks one card at a time. */
static int slow_step(Card *c, int n, int mask) {      /* 1 while there is something left to move or to pick */
    for (int i = 0; i < n; i++) if ((mask >> i & 1) != c[i].selected) { if (s_cur != i) { s_cur += s_cur < i ? 1 : -1; sfx(S_MOVE, 0); } else { c[i].selected = mask >> i & 1; sfx(S_PICK, nsel(c, n)); } s_notet = 0; row_layout(c, n, s_cur); return 1; }
    return 0;
}
static void slow_robot(void) {
    static int n, st = -1, mask, away, rest; if (s_st != st) { st = s_st; mask = 0; rest = s_st == ST_SHOP ? 40 : s_st == ST_DUEL ? 95 : s_st == ST_RULE ? 120 : 28; } static int ph; if (s_st == ST_DUEL && ph != s_phase) { ph = s_phase; rest = 95; } if (rest > 0) { rest--; return; } if (++n % 5) return;
    if (s_st == ST_RULE) { s_st = s_from; return; } if (s_st == ST_DUEL) { if (s_phase != DP_HAND) duel_next(); return; }
    if (s_st == ST_PLAY) {
        if (!mask) { const int best = my_best(&mask, 0), stay = g.move == MV_LOCK || g.move == MV_MUST ? hand_at(g.m1) : -1;
            away = 0; if (best < robot_want() && g.discard_limit > 0) { int c = 0, m = 0; for (int i = 0; i < g.nhand; i++) if (!(mask >> i & 1) && i != stay && c < 5) { m |= 1 << i; c++; } if (m) { mask = m; away = 1; } } return; }
        if (slow_step(g.hand, g.nhand, mask)) { if (!slow_step(g.hand, 0, 0) && nsel(g.hand, g.nhand) == __builtin_popcount((unsigned)mask)) rest = 14; return; }
        mask = 0; rest = 20; if (away) discard(); else play_hand();
    } else if (s_st == ST_BOOSTER) {
        if (!mask) { int j = g.njok, k = 0; for (int i = 0; i < g.nboost && k < g.keep; i++) { if (g.booster[i].f.kind == CK_JOKER && j++ >= 2) continue; mask |= 1 << i; k++; } if (!mask) { take(1); } rest = 12; return; }
        if (slow_step(g.booster, g.nboost, mask)) { rest = 8; return; } mask = 0; take(0);
    } else if (s_st == ST_SHOP) {
        static int seen; if (seen < 3) { s_cur = seen++; sfx(S_MOVE, 0); rest = 34; return; }
        int b = -1; for (int i = 0; i < 3; i++) if (g.offer[i] >= 0 && PACKS[g.offer[i]].price <= g.coins && !(g.offer[i] == PK_FOOLS && g.njok >= 2) && (b < 0 || PACKS[g.offer[i]].price > PACKS[g.offer[b]].price)) b = i;
        const int to = b < 0 ? 4 : b; if (s_cur != to) { s_cur += s_cur < to ? 1 : -1; sfx(S_MOVE, 0); rest = 6; if (s_cur == to) rest = 26; return; } if (to == 4) seen = 0; shop_buy();
    }
}
static void hooks(void) {
    static int done; const char *e; if (done) { if ((e = getenv("TA_AUTO"))) { if (e[0] == '2') slow_robot(); else robot(); } return; } done = 1; if ((e = getenv("TA_SEED"))) s_rng = (uint32_t)atoi(e) * 2654435761u | 1; if ((e = getenv("TA_SUITS"))) s_suits = s_opt.suits = (uint8_t)atoi(e); if ((e = getenv("TA_STYLE"))) { s_opt.style = (uint8_t)atoi(e); S = &DECK[s_opt.style]; } if ((e = getenv("TA_SORT"))) s_opt.sort = (uint8_t)atoi(e); if ((e = getenv("TA_FACES"))) s_faces = s_opt.faces = (uint8_t)atoi(e); if (getenv("TA_SOUND")) s_opt.sound = (uint8_t)atoi(getenv("TA_SOUND"));
    if (!(e = getenv("TA_GO"))) return; game_new(); const char *q;
    if ((q = getenv("TA_NEXT"))) g.next_rule = atoi(q); if ((q = getenv("TA_ORDER"))) g.order = atoi(q);
    if ((q = getenv("TA_ROUND"))) { g.round = atoi(q); g.target = 300 + 500 * (g.round - 1); }
    if ((q = getenv("TA_JOK"))) while (*q && g.njok < 2) { int v[4]; for (int i = 0; i < 4; i++) { v[i] = (int)strtol(q, (char **)&q, 10); if (*q == ',') q++; } if (*q == ';') q++; Face f = jester_card(v[0], v[1]); f.mod.base = (int16_t)v[2]; f.mod.mult = (int16_t)v[3]; f.mod.once = v[0] <= M_RARE; g.jokers[g.njok++] = mk_card(f); joker_layout(); }
    if ((q = getenv("TA_HAND"))) for (int k = 0; *q && k < MAXHAND; k++) { int v[5]; for (int i = 0; i < 5; i++) { v[i] = (int)strtol(q, (char **)&q, 10); if (*q == ',') q++; } if (*q == ';') q++; Face f = special(v[0], v[1], v[2], v[3], v[4]); g.hand[k].f = f; g.col[g.hand[k].id] = f; }
    if ((q = getenv("TA_RULE"))) { g.rule = atoi(q); g.rsuit = 12; g.discard_limit = discards_of(g.rule); }
    if ((q = getenv("TA_PHASE"))) { const int f = atoi(q); g.target = 300 + 500 * (g.round - 1); g.duel = 1; duel_begin(); for (int i = 0; i < g.nhand; i++) g.hand[i].wait = 0; s_phase = 0; go(ST_DUEL); const char *m = getenv("TA_MOVE"); if (f) { do { g.opp_score = g.opp_turns = 0; g.discard_limit = 4; g.hands_played = 1; g.last_type = 11; g.move = 0; for (int i = 0; i < g.nhand; i++) g.hand[i].turn = 1; turn_begin(); } while (m && g.move != atoi(m)); s_phase = f; if (f >= DP_BEATEN) { g.score = f == DP_BEATEN ? 1460 : 910; g.opp_score = 1312; } if (f == 5) { s_phase = 0; s_notet = 0; go(ST_PLAY); } } }
    if (getenv("TA_PAGE")) { rules_open(); s_rpage = atoi(getenv("TA_PAGE")); }
    if (!strcmp(e, "pack")) { g.hands_played = 2; for (int i = 0; i < g.nhand; i++) g.hand[i].wait = 0; g.nhand = 0; g.shop = 1; g.coins = 9; g.offer[0] = g.offer[1] = g.offer[2] = -1; pack_open(getenv("TA_PACK") ? atoi(getenv("TA_PACK")) : PK_DIP); if ((q = getenv("TA_BOOST"))) { int k = atoi(q); for (int i = 0; i < g.nboost; i++, k++) { Face f = k < 6 ? special(k * 2, k & 3, k + 1, 12, k == 1 || k == 2 ? 3 : 0) : k < 15 ? jester_card((const uint8_t[]){ M_BASE, M_MULT, M_RARE, M_ACE, M_ODD, M_EVEN, M_NONFACE, M_FACE, M_FIB }[k - 6], k % 3) : other(k < 19 ? k - 13 : CK_UPGRADE); if (k >= 6 && k < 15) { f.mod.base = 8; f.mod.mult = 2; f.mod.once = k < 9; } if (k >= 15) { f.level_bonus = k & 1 ? 2 : k == 18 ? 1 : 4; f.rarity = f.level_bonus == 4 ? 2 : 0; f.param_rank = (uint8_t)(k - 6); f.hand_type = 4; } g.booster[i].f = f; } } }
    if (!strcmp(e, "over")) { g.best_hand = 812; g.best_type = 6; g.round = 4; over(0); } if (!strcmp(e, "won") || !strcmp(e, "shop")) { g.score = 660; s_shown = 660; g.hands_played = 2; g.discard_limit = 3; g.coin_cards = 1; g.coins = getenv("TA_COINS") ? atoi(getenv("TA_COINS")) : 4; g.nhand = 0; go(ST_WON); if (e[0] == 's') { shop_open(); if ((q = getenv("TA_OFFER"))) for (int i = 0; i < 3; i++) g.offer[i] = q[i] - '0'; } }
}
#endif
