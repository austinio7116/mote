/* Two consoles. The kit does the work (kit/fk_link.inc); here are only the pages round it. The host is the left fighter on both screens. */
#include "kit/fk_link.inc"
static FkLink s_lk; static uint8_t s_bye, s_own, s_foewas;
extern const char mote_game_version[];
static int lk_side(void) { return s_linked && !s_lk.host; }      /* which fighter is played here */
static uint16_t lk_game(void) { uint16_t h = FK_CAST; for (const char *s = mote_game_version; *s; s++) h = (uint16_t)(h * 31 + *s); return h; }      /* two versions of the game never fight each other */
static void lk_wait_page(void) { begin(2); s_page = PG_PICK; s_picking = 0; s_lk.mine[0] = s_own; s_lk.ready = 0; }
static void lk_end(const char *why) {      /* back to the title; the wire is let go a little later, so that the farewell gets through */
    if (!s_linked) return; s_linked = 0; s_bye = 12; s_me = s_own; s_foe = s_foewas; begin(2); s_row = 0; if (why) { strcpy(s_gone, why); s_page = PG_GONE; }
}
static void lk_open(void) {      /* the page of Mote on which two consoles find each other */
    static const MoteNetCfg C = { "Silkfist", 1, MOTE_NET_ALL }; if (s_bye) { s_bye = 0; mote->link_stop(); } int host = 0; if (mote->net_lobby(&C, &host) != MOTE_NET_CONNECTED) return;
    fk_link_open(&s_lk, host != 0, lk_game(), mote->link_send, mote->link_recv); s_lk.seed = s_seed; s_own = s_me; s_foewas = s_foe; s_train = 0; s_linked = 1; lk_wait_page();
}
static void lk_step(uint8_t l, uint8_t r) { fk_step(&s_g, l, r); view_step(&s_g); snd_step(); }
static void lk_update(const MoteInput *in, float dt, uint8_t b) {      /* once a picture, instead of page_keys and the steps of the game */
    const bool a = tap(in, MOTE_BTN_A), no = tap(in, MOTE_BTN_B), menu = tap(in, MOTE_BTN_MENU); const int phase = fk_link_turn(&s_lk, mote->micros() / 1000);
    if (s_lk.phase != FK_LINK_GONE && (mote->link_status() != MOTE_LINK_CONNECTED || mote->net_health() == MOTE_NET_LOST)) { lk_end("The connection was lost."); return; }
    if (phase == FK_LINK_GONE) { static const char *const WHY[5] = { 0, "The other player has left.", "The connection was lost.", "The other console has another version of the game.", "The two fights were not the same any more." }; lk_end(WHY[s_lk.why]); return; }
#ifdef MOTE_HOST
    const bool robot = getenv("FK_LINK") != 0;
#else
    const bool robot = false;
#endif
    s_acc += dt * 60; int n = (int)(s_acc + .02f); s_acc -= n; if (s_acc < 0) s_acc = 0; if (n > 4) n = 4;
    if (phase == FK_LINK_FIGHT) {
        if (s_lk.begun) { s_lk.begun = 0; s_me = fk_link_choice(&s_lk, 0)[0] % FK_CAST; s_foe = fk_link_choice(&s_lk, 1)[0] % FK_CAST; s_seed = s_lk.seed; begin(0); s_auto = 0; s_row = 0; }
        bool pause = false; if (s_lk.paused) { if (s_page == PG_FIGHT) { s_page = PG_PAUSE; s_row = 0; } const bool mine = s_lk.paused == 1 + lk_side(); if (s_page == PG_PAUSE) { rows(in, mine ? 3 : 2); const int r = mine ? s_row : s_row + 1; if (mine && (menu || no || (a && r == 0))) pause = true; else if (a && r == 1) { s_page = PG_MOVES; s_top = 0; } else if (a && r == 2) { fk_link_leave(&s_lk); lk_end(0); return; } } else if (s_page == PG_MOVES) page_keys(in); }
        else { if (s_page == PG_PAUSE || s_page == PG_MOVES) s_page = PG_FIGHT; pause = menu; }
        for (int k = fk_link_steps(&s_lk, n, s_lk.paused ? 0 : robot ? fk_mind(&s_ai[lk_side()], &s_g, lk_side()) : b, pause); k > 0; k--) { uint8_t l, r; if (fk_link_next(&s_lk, &l, &r)) lk_step(l, r); fk_link_made(&s_lk, &s_g);
#ifdef MOTE_HOST
            if (robot && (!(s_lk.f & 63) || s_g.phase == FK_OVER)) fprintf(stderr, "sum match %d step %d %08x\n", s_lk.match, s_lk.f, (unsigned)fk_sum(&s_g));
#endif
            if (s_lk.phase != FK_LINK_FIGHT) { s_page = PG_RESULT; s_row = 0; sfx(SX_WIN, .9f); s_lk.ready = 0; break; } }
        return;
    }
    if (s_page == PG_RESULT) { rows(in, 2); if (robot) { if (s_lk.now & 1) lk_wait_page(); return; } if (a && s_row == 0) { sfx(SX_OK, .8f); lk_wait_page(); } else if (a) { fk_link_leave(&s_lk); lk_end(0); } return; }
    if (!s_lk.ready) { s_own = (uint8_t)turn(in, s_own, FK_CAST); if (no || menu) { fk_link_leave(&s_lk); lk_end(0); return; } if ((a || robot) && phase == FK_LINK_PICK) { s_lk.ready = 1; sfx(SX_OK, .8f); } } else if (no) s_lk.ready = 0;
    s_lk.mine[0] = s_own; const uint8_t other = s_lk.other[0] % FK_CAST; s_me = lk_side() ? other : s_own; s_foe = lk_side() ? s_own : other; s_picking = (uint8_t)lk_side(); s_picks = (uint8_t)(s_me + 1 + s_foe * 16);
    while (n-- > 0) { lk_step(0, 0); if (s_g.phase == FK_OVER) { begin(2); s_page = PG_PICK; } }      /* the two breathe while they wait */
}
static void lk_draw(uint16_t *fb) {      /* over the page of the game */
    if (s_page == PG_PICK) { const char *t = s_lk.phase == FK_LINK_GREET ? "Waiting for the other" : s_lk.ready ? "Ready. Waiting" : "Your fighter"; box(fb, 0, 0, 128, 14, INK); mid(fb, MOTE_FONT_MED, t, 1, WHITE); if (s_lk.oready) { const int x = lk_side() ? 31 : 96; edged(fb, MOTE_FONT_MED, "Ready", x - wide(MOTE_FONT_MED, "Ready") / 2, 16, RGB(255, 226, 90), INK); } }
    else if (s_page == PG_FIGHT && fk_link_quiet(&s_lk) > 500 && s_lk.f) { shade(fb, 14, 54, 100, 17); shade(fb, 14, 54, 100, 17); mid(fb, MOTE_FONT_MED, "Waiting", 56, WHITE); }
    else if (s_page == PG_PAUSE) { const bool mine = s_lk.paused == 1 + lk_side(); const int n = mine ? 3 : 2, h = n * 13 + 18, y = 68 - h / 2; static const char *const L[3] = { "Go on", "Moves", "Leave" }; shade(fb, 0, y, 128, h); shade(fb, 0, y, 128, h); mid(fb, mine ? MOTE_FONT_READ : MOTE_FONT_MED, mine ? "Pause" : "The other has paused", y + 2, WHITE); for (int i = 0; i < n; i++) row(fb, y + 17 + i * 13, s_row == i, L[mine ? i : i + 1], 0); }
}
