/* The lesson at the start of Practice: seven steps, each waits until it has been done. MENU leaves it. Offered once, then a line in the pause menu of Practice.
 * The rules know nothing of it: the opponent's buttons are pressed here, and only his wind-up in "Step aside" is held back, so that one can see the blow come. */
enum { L_WALK = 1, L_GUARD, L_ASIDE, L_QUICK, L_STRONG, L_THROW, L_SUPER, L_END, L_ASK };
static bool s_leshold; static int32_t s_lesx, s_lesz; static uint8_t s_les, s_lesn, s_lesa, s_lesb, s_lesst; static int16_t s_lesok, s_lest;
static void les_go(int k) { s_les = (uint8_t)k; s_lesn = s_lesa = s_lesb = 0; s_lesok = s_lest = 0; ai_clear(&s_ai[1]); }
static void les_open(void) {      /* the first step: far enough apart to have to walk */
    les_go(L_WALK); s_dummy = 0; s_nkeys = 0; s_mvname = 0; for (int w = 0; w < 2; w++) { rest(&g_sim, w); g_sim.f[w].x = (w ? 1100 : -1100) * Q; g_sim.f[w].z = 0; } g_sim.dark = 0; view_reset();
}
static void les_first(int mode) { s_les = 0; if (mode == 1 && !s_solo && !s_taught) { s_taught = true; keep(); s_les = L_ASK; } }
/* the slowest straight blow of the opponent that a step aside gets out of the way of */
static void les_blow(void) {
    static const uint8_t ST[3] = { S_N, S_F, S_K }; static const char *const K[3] = { "A", "B", "R" }; int best = -1, bs = 0;
    for (int i = 0; i < 9; i++) { const int m = g_fd[1].d.button[ST[i / 3]][i % 3]; if (m < 0) continue; const Move *q = move_of(1, m); if (q->ht == H_LOW || q->ht == H_THROW || q->width >= 420 || q->reach < 1000 || q->flags & (F_SUPER | F_HOMING | F_RING | F_FAR | F_HOPS) || q->s > 30) continue; if (q->s > bs) { bs = q->s; best = i; } }
    if (best < 0) best = 0; ai_move(&s_ai[1], 1, ST[best / 3], K[best % 3], 1);
}
static uint8_t les_before(void) {      /* the opponent's buttons for this step */
    Ftr *f = &g_sim.f[0], *o = &g_sim.f[1]; Ai *a = &s_ai[1]; const int g = gap_mm(&g_sim); s_leshold = false;
    if (s_les == L_ASIDE && o->st == ST_ATTACK && o->mv >= 0 && g_sim.frz == 0) { const int s = move_of(1, o->mv)->s; if (o->t > s - 7 && o->t < s - 1 && g_tick % 10) { o->t--; s_leshold = true; s_lesx = o->x; s_lesz = o->z; } }      /* slow only once he no longer turns after the other */
    if (s_les == L_SUPER && is_free(f)) f->meter = FULL; if (g_sim.frz > 0) return 0;
    if (a->at < a->end) { const uint8_t m = a->m[a->at]; if (--a->n[a->at] == 0) a->at++; return m; } ai_clear(a);
    if (s_les < L_GUARD || s_les > L_SUPER || !is_free(o)) return 0; if (is_hurt(f) && f->st != ST_BLOCK) { s_lest = 0; return 0; }
    if (g > (s_les == L_THROW ? 760 : 900)) return B_LEFT;
    if (s_lesok || (s_les != L_GUARD && s_les != L_ASIDE)) return 0; if (++s_lest < (s_les == L_GUARD ? 60 : 80)) return 0;
    s_lest = 0; s_lesa = 0; if (s_les == L_GUARD) ai_move(a, 1, S_N, "A", 1); else les_blow(); return 0;
}
static void les_after(uint8_t p0) {      /* what has just happened: is it what was asked for? */
    const Ftr *f = &g_sim.f[0]; Ftr *o = &g_sim.f[1]; bool good = false; if (s_leshold && o->st == ST_ATTACK) { o->x = s_lesx; o->z = s_lesz; } if (s_les == L_END) { if (++s_lest > 200) s_les = 0; return; } if (s_les < L_WALK || s_les > L_SUPER) return;
    if (f->st == ST_ATTACK && s_lesst != f->nr) s_lesb = p0 & B_RB ? 2 : p0 & B_A ? 1 : 0; s_lesst = f->nr;
    if (s_lesok) { if (s_lesok > 1) s_lesok--; else if (is_free(f) && is_free(o)) les_go(s_les + 1); return; }
    for (int i = 0; i < g_sim.nev; i++) { const Event *e = &g_sim.ev[i]; const bool me = e->who == 0;
        if (s_les == L_GUARD && ((e->type == EV_BLOCK && !me) || (e->type == EV_PARRY && me))) good = ++s_lesn >= 3;
        if (s_les == L_ASIDE) { if (e->type == EV_STEP && me && o->st == ST_ATTACK) s_lesa = 1; if ((e->type == EV_HIT || e->type == EV_BLOCK || e->type == EV_PARRY)) s_lesa = 0; }
        if (e->type == EV_HIT && me) { if (s_les == L_QUICK) good = s_lesb == 1; if (s_les == L_STRONG) good = s_lesb == 2; if (s_les == L_SUPER && f->sup) s_lesa = 1; }
        if (s_les == L_THROW && e->type == EV_THROWN && me) good = true; }
    if (s_les == L_WALK) good = gap_mm(&g_sim) < 1100; if (s_les == L_ASIDE) good = s_lesa && o->st != ST_ATTACK; if (s_les == L_SUPER) good = s_lesa && is_free(f);
    if (good) { s_lesok = 55; sfx(SX_OK, .9f); }
}
static void les_over(uint16_t *fb) {
    static const char *const N[7] = { "Walk", "Guard", "Step aside", "Quick blow", "Strong blow", "Throw", "Super" }, *const T[7] = { "RIGHT: to your opponent", 0, "A blow comes: tap UP", "Press A", "Press RB", "Stand close: LB with A", "Bar is full: LB with RB" }; char t[40]; const uint16_t gold = RGB(255, 226, 130), grey = RGB(190, 190, 205);
    if (s_les == L_ASK) { shade(fb, 0, 32, 128, 64); mid(fb, 1, "LESSON", 35, WHITE); mid(fb, 0, "Seven short steps show", 52, WHITE); mid(fb, 0, "all you need to fight.", 63, WHITE); mid(fb, 0, "A  begin     B  not now", 81, gold); return; }
    shade(fb, 0, 103, 128, 25); if (s_les == L_END) { mid(fb, 0, "That is all you need.", 104, gold); mid(fb, 0, "Now practise as you like.", 115, WHITE); return; }
    put(t, sizeof t, "%d/7 %s", s_les, N[s_les - 1]); word(fb, 0, t, 3, 104, gold); word(fb, 0, "MENU", 125 - text_w(0, "MENU"), 104, grey);
    if (s_lesok) { word(fb, 0, "Well done", 3, 115, RGB(140, 240, 150)); return; }
    if (s_les == L_GUARD) { put(t, sizeof t, "Hold LB: %d of 3 blows", s_lesn); word(fb, 0, t, 3, 115, WHITE); return; }
    const Ftr *o = &g_sim.f[1]; if (s_les == L_ASIDE && !s_lesa && o->st == ST_ATTACK && o->mv >= 0 && o->t > move_of(1, o->mv)->s - 8 && o->t < move_of(1, o->mv)->s) { word(fb, 0, "Tap UP now", 3, 115, RGB(255, 150, 90)); return; }
    word(fb, 0, T[s_les - 1], 3, 115, WHITE);
}
