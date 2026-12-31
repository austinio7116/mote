/* Title, choosing, pause, moves, result, practice. */
enum { D_STAND, D_CROUCH, D_JUMP, D_GUARD, D_FIGHT, D_TAPE, DUMMIES };
static const char *const DUMMY[DUMMIES] = { "Stands", "Crouches", "Jumps", "Guards", "Fights", "Repeats" }, *const LEVEL[3] = { "Easy", "Normal", "Hard" };
typedef struct { uint8_t magic, me, foe, level; } Saved;
static void keep(void) { const Saved v = { 0x21, s_me, s_foe, s_level }; mote->save(0, &v, sizeof v); }
static void mote_seen(void) { Saved v; if (mote->load(0, &v, sizeof v) == (int)sizeof v && v.magic == 0x21 && v.me < FK_CAST && v.foe < FK_CAST && v.level < 3) { s_me = v.me; s_foe = v.foe; s_level = v.level; } }
static uint8_t s_show[2] = { WHO_SORREL, WHO_TOLLEN };      /* the two on the title */
static void begin(int mode) {      /* 0 a fight, 1 practice, 2 the computer against itself behind the title */
    if (mode == 2) { static uint8_t been; if (been) { s_show[0] = (uint8_t)(s_seed % FK_CAST); s_show[1] = (uint8_t)((s_show[0] + 1 + s_seed / 7 % (FK_CAST - 1)) % FK_CAST); } been = 1; }
    s_train = mode == 1; fk_begin(&s_g, s_me, s_foe, s_train, s_seed); memset(s_ai, 0, sizeof s_ai); for (int i = 0; i < 2; i++) { s_ai[i].rng = s_seed * 7919u + (uint32_t)i * 104729u + 1; s_ai[i].level = mode == 2 ? 2 : s_level; }
#ifdef MOTE_HOST
    if (!getenv("FK_AUTO"))
#endif
    s_auto = mode == 2; memset(&s_gauge, 0, sizeof s_gauge); s_gauge.move = -1; s_tape = 0; s_acc = 0; view_reset(&s_g); s_page = mode == 2 ? PG_TITLE : PG_FIGHT;
}
static bool tap(const MoteInput *in, int id) { return mote_just_pressed(in, id); }
static int turn(const MoteInput *in, int v, int n) { if (tap(in, MOTE_BTN_LEFT)) { sfx(SX_MOVE, .6f); return (v + n - 1) % n; } if (tap(in, MOTE_BTN_RIGHT)) { sfx(SX_MOVE, .6f); return (v + 1) % n; } return v; }
static void rows(const MoteInput *in, int n) { if (tap(in, MOTE_BTN_UP)) { s_row = (uint8_t)((s_row + n - 1) % n); sfx(SX_MOVE, .6f); } if (tap(in, MOTE_BTN_DOWN)) { s_row = (uint8_t)((s_row + 1) % n); sfx(SX_MOVE, .6f); } }
enum { P_ON, P_DUMMY, P_BOXES, P_STEP, P_TAPE, P_MOVES, P_HELP, P_LEAVE, P_ROWS };
static int pause_row(int i) { static const uint8_t F[4] = { P_ON, P_MOVES, P_HELP, P_LEAVE }; return s_train ? i : F[i]; }
/* ---- how to play ---- */
typedef struct { const char *key, *text; } Help;
static const Help HELP[] = {
    { "Left, Right", "Walk." }, { "Hold away", "Guard against standing and jumping blows." }, { "Hold Down", "Crouch. This guards against low blows." },
    { "Up", "Jump. Press it again in the air for a second jump." }, { "LB", "Dash towards the opponent. Hold away and press LB to dash back. After a fall it gets you up sooner." },
    { "A", "Light blow. Quick, but weak." }, { "B", "Heavy blow. Slower and stronger. Down, Toward and Away give other blows." }, { "RB", "Special blow. Each direction gives another one." },
    { "LB + A", "Throw. It works against a guard. Thrown yourself? Press A at once to break free." }, { "LB + RB", "Super. It needs one full block of the bar at the bottom. Fighting fills the bar." },
    { "Strings", "When a blow hits, go straight on to a stronger one: A, then B, then RB." }, { "Jump strings", "Some blows lift the opponent. Jump after them and hit again in the air." }, { "Counter", "Hit the opponent in the middle of a blow and it hurts more." },
    { "Practice", "Start: steps before a blow can hit. Hits: steps in which it hits. Rest: steps until you can move again. 60 steps are one second." }, { "+3 or -3", "You can move 3 steps before the opponent, or 3 steps after." }, { "Menu", "Pause, list of moves, this page." } };
#define HELPS (int)(sizeof HELP / sizeof HELP[0])
static int flow(uint16_t *fb, const char *s, int x, int y, int w, uint16_t c) {      /* words in lines of width w; gives the y below. fb 0: only counts */
    char t[40]; int n = 0, end = 0; for (;;) { t[n] = 0; const bool stop = !*s; if (stop || *s == ' ') { if (wide(MOTE_FONT_MED, t) > w && end) { char r[40]; strcpy(r, t + end + 1); t[end] = 0; if (fb && y > -12 && y < 128) word(fb, MOTE_FONT_MED, t, x, y, c); y += 11; strcpy(t, r); n = (int)strlen(t); } end = n; if (stop) { if (fb && y > -12 && y < 128) word(fb, MOTE_FONT_MED, t, x, y, c); return y + 11; } } t[n++] = *s++; if (n > 38) n = 38; }
}
static int help_at(uint16_t *fb, int y) { for (int i = 0; i < HELPS; i++) { if (fb && y > 6 && y < 128) word(fb, MOTE_FONT_MED, HELP[i].key, 4, y, RGB(255, 226, 90)); y = flow(fb, HELP[i].text, 4, y + 11, 116, WHITE) + 4; } return y; }
static int s_roll;
/* ---- the moves in the order a player wants them ---- */
static int order(const FkChar *c, uint8_t *o) {
    int n = 0; for (int p = 0; p < 12; p++) for (int i = 0; i < c->nmove; i++) { const FkMove *m = &c->move[i]; if (m->after[0] || (p & 1) != (m->dir || m->motion[0])) continue; const bool air = m->stance == FK_S_AIR, grab = m->nhit && m->hit[0].hold && (m->buttons & FK_LB); const int q = m->kind & FK_SUPER ? 5 : grab ? 4 : air ? 3 : m->kind & FK_SPECIAL ? 2 : m->kind & FK_HEAVY ? 1 : 0; if (q != p >> 1) continue;
        o[n++] = (uint8_t)i; for (int k = i, more = 1; more;) { more = 0; for (int j = 0; j < c->nmove; j++) if (c->move[j].after[0] == k + 1) { o[n++] = (uint8_t)j; k = j; more = 1; break; } } }
    return n;
}
static void keys_of(const FkChar *c, int i, char *t) {      /* what to press, in words */
    const FkMove *m = &c->move[i]; static const char *const D[5] = { "", "Toward", "Away", "Down", "Up" }; t[0] = 0; if (m->stance == FK_S_AIR) strcpy(t, "In the air: ");
    int run[4], n = 0; for (int k = i; n < 4; k = c->move[k].after[0] - 1) { run[n++] = k; if (!c->move[k].after[0]) break; }
    while (n--) { const FkMove *q = &c->move[run[n]]; for (int k = 0; k < 3 && q->motion[k]; k++) { strcat(t, D[q->motion[k]]); strcat(t, ", "); } if (!q->motion[0] && q->dir) { strcat(t, D[q->dir]); strcat(t, " + "); }
        bool two = false; static const struct { uint8_t b; const char *s; } B[4] = { { FK_LB, "LB" }, { FK_A, "A" }, { FK_B, "B" }, { FK_RB, "RB" } }; for (int k = 0; k < 4; k++) if (q->buttons & B[k].b) { if (two) strcat(t, " + "); strcat(t, B[k].s); two = true; } if (n) strcat(t, ", "); }
}
static void page_keys(const MoteInput *in) {
    const bool a = tap(in, MOTE_BTN_A), b = tap(in, MOTE_BTN_B), menu = tap(in, MOTE_BTN_MENU);
    switch (s_page) {
    case PG_TITLE: rows(in, 5); if (s_row == 2 && a) { sfx(SX_OK, .8f); lk_open(); } else if (s_row == 4 && a) { s_page = PG_HELP; s_back = PG_TITLE; s_roll = 0; sfx(SX_OK, .8f); } else if (s_row == 3) { const uint8_t l = (uint8_t)turn(in, s_level, 3); if (l != s_level) { s_level = l; keep(); } } else if (a) { sfx(SX_OK, .8f); s_train = s_row == 1; s_page = PG_PICK; s_picking = 0; } break;
    case PG_PICK: { uint8_t *w = s_picking ? &s_foe : &s_me; const uint8_t was = *w; *w = (uint8_t)turn(in, *w, FK_CAST); (void)was; if (a) { sfx(SX_OK, .8f); if (s_picking) { keep(); begin(s_train); } else s_picking = 1; } if (b) { if (s_picking) s_picking = 0; else { s_page = PG_TITLE; } } break; }
    case PG_FIGHT: if (menu) { s_page = PG_PAUSE; s_row = 0; sfx(SX_MOVE, .6f); } break;
    case PG_PAUSE: { rows(in, s_train ? P_ROWS : 4); const int r = pause_row(s_row); if (r == P_DUMMY) s_dummy = (uint8_t)turn(in, s_dummy, DUMMIES); if (r == P_BOXES && (a || tap(in, MOTE_BTN_LEFT) || tap(in, MOTE_BTN_RIGHT))) s_boxes ^= 1;
        if (menu || b || (a && r == P_ON)) s_page = PG_FIGHT; else if (a && r == P_STEP) s_page = PG_STEP; else if (a && r == P_TAPE) { s_tape = 1; s_tapen = 0; s_page = PG_FIGHT; } else if (a && r == P_MOVES) { s_page = PG_MOVES; s_top = 0; } else if (a && r == P_HELP) { s_page = PG_HELP; s_back = PG_PAUSE; s_roll = 0; } else if (a && r == P_LEAVE) { begin(2); s_row = 0; } break; }
    case PG_STEP: if (a || (mote_pressed(in, MOTE_BTN_A) && in->hold_ms[MOTE_BTN_A] > 400 && (in->hold_ms[MOTE_BTN_A] / 16) % 8 == 0)) one_step(0); if (tap(in, MOTE_BTN_LB)) s_boxes ^= 1; if (b || menu) s_page = PG_FIGHT; break;      /* A: one step; held: slow motion */
    case PG_MOVES: { const int n = fk_cast[lk_side() ? s_foe : s_me]->nmove; if (tap(in, MOTE_BTN_DOWN) && s_top + 4 < n) s_top++; if (tap(in, MOTE_BTN_UP) && s_top) s_top--; if (a || b || menu) s_page = PG_PAUSE; break; }
    case PG_HELP: { const int end = help_at(0, 20) - 122; if (mote_pressed(in, MOTE_BTN_DOWN)) s_roll += 2; if (mote_pressed(in, MOTE_BTN_UP)) s_roll -= 2; s_roll = fk_clamp(s_roll, 0, end); if (a || b || menu) { s_page = s_back; sfx(SX_MOVE, .6f); } break; }
    case PG_RESULT: rows(in, 3); if (a) { sfx(SX_OK, .8f); if (s_row == 0) begin(0); else if (s_row == 1) { s_train = 0; s_page = PG_PICK; s_picking = 0; } else { begin(2); s_row = 0; } } else if (b || menu) { begin(2); s_row = 0; } break;
    case PG_GONE: if (a || b || menu) { s_page = PG_TITLE; s_row = 0; } break;
    default: break; }
}
static void row(uint16_t *fb, int y, bool on, const char *l, const char *v) { const uint16_t c = on ? RGB(255, 226, 90) : RGB(206, 210, 224); if (on) { box(fb, 6, y, 116, 11, RGB(60, 66, 110)); } word(fb, MOTE_FONT_MED, l, 11, y, c); if (v) word(fb, MOTE_FONT_MED, v, 117 - wide(MOTE_FONT_MED, v), y, on ? WHITE : c); }
static void practice(uint16_t *fb) {      /* the numbers of the last blow */
    if (s_gauge.move < 0) return;
    const FkMove *m = &fk_char(&s_g.f[0])->move[s_gauge.move]; char t[48], *e; strcpy(t, "Start "); e = number(t + 6, m->startup); strcpy(e, "  hits "); e = number(e + 7, m->active); strcpy(e, "  rest "); number(e + 7, m->total - m->startup - m->active);
    if (m->hatch[2]) { strcpy(t, "Catches from "); e = number(t + 13, m->hatch[0]); strcpy(e, " to "); number(e + 4, m->hatch[1]); }      /* what counts here is when it catches */
    edged(fb, MOTE_FONT_MED, m->name, 3, 19, WHITE, INK); edged(fb, MOTE_FONT_MED, t, 3, 30, RGB(190, 220, 255), INK);
    if (s_gauge.damage) { e = number(t, s_gauge.damage); strcpy(e, " damage"); if (s_gauge.hits > 1) { strcpy(e, " damage, "); e = number(e + 9, s_gauge.hits); strcpy(e, " hits"); } edged(fb, MOTE_FONT_MED, t, 3, 41, RGB(255, 226, 90), INK);
        if (!s_gauge.open) { if (s_gauge.ahead >= 0) { t[0] = '+'; number(t + 1, s_gauge.ahead); } else number(t, s_gauge.ahead); edged(fb, MOTE_FONT_MED, t, 125 - wide(MOTE_FONT_MED, t), 41, s_gauge.ahead >= 0 ? RGB(130, 240, 150) : RGB(255, 140, 130), INK); } }
}
static void page_draw(uint16_t *fb) {
    char t[32];
    if (s_page == PG_PICK) {
        split(fb, s_me, s_foe);
        for (int w = 0; w < 2; w++) { const int who = w ? s_foe : s_me, x = w ? 96 : 31; const FkChar *c = fk_cast[who]; const FkAnim *i = &c->anim[FK_A_IDLE]; const uint16_t *col = c->colour[w && s_me == s_foe]; if (c->figure) fk_live_paint(fb, s_live[w], x, 91, w ? -1 : 1, col); else fk_draw(fb, c, fk_cel_at(i->cel, i->n, true, s_g.t), x, 91, w ? -1 : 1, col); }
        box(fb, 0, 102, 128, 26, INK); for (int w = 0; w < 2; w++) { const char *n = fk_cast[w ? s_foe : s_me]->name; edged(fb, MOTE_FONT_READ, n, (w ? 94 : 32) - wide(MOTE_FONT_READ, n) / 2, 88, s_picking == w ? RGB(255, 226, 90) : WHITE, INK); }
        for (int i = 0; i < HEADS; i++) { const int x = 2 + i * 21, on = i == (s_picking ? s_foe : s_me); box(fb, x - 1, 103, 21, 24, on ? RGB(255, 226, 90) : i == s_me && s_picking ? WHITE : RGB(24, 44, 78)); box(fb, x, 104, 19, 22, i < FK_CAST ? THEME[i].ground : RGB(58, 84, 126));
            const uint16_t *h = HEAD[i]; for (int v = 0; v < HEAD_H; v++) for (int u = 0; u < 19; u++) if (h[v * HEAD_W + u]) fb[(104 + v) * 128 + x + u] = h[v * HEAD_W + u]; }
        if (s_linked) lk_draw(fb); else mid(fb, MOTE_FONT_MED, s_picking ? "Your opponent" : "Your fighter", 2, WHITE); return;
    }
    if (s_page == PG_TITLE) { split(fb, s_show[0], s_show[1]); for (int w = 0; w < 2 && s_big.kind == BIG_TITLE && s_big.stage == 3; w++) for (int y = 0; y < 75; y++) { const int slide = (int)((1 - ease(s_big.t / 12)) * 80), c = (2208 - y * 5) / 32; big_row(fb + y * 128, y, w ? c + 3 : 0, w ? 128 : c - 1, w, slide, fk_cast[s_show[w]]->colour[0]); } letter_mid(fb, L_TITLE, 56); shade(fb, 0, 75, 128, 53); shade(fb, 0, 75, 128, 53); row(fb, 76, s_row == 0, "Fight", 0); row(fb, 86, s_row == 1, "Practice", 0); row(fb, 96, s_row == 2, "Two players", 0); row(fb, 106, s_row == 3, "Computer", LEVEL[s_level]); row(fb, 116, s_row == 4, "How to play", 0); return; }
    if (s_page == PG_GONE) { split(fb, s_show[0], s_show[1]); shade(fb, 0, 0, 128, 128); shade(fb, 0, 0, 128, 128); mid(fb, MOTE_FONT_READ, "Two players", 30, WHITE); flow(fb, s_gone, 8, 52, 112, WHITE); mid(fb, MOTE_FONT_MED, "Press A", 104, RGB(255, 226, 90)); return; }
    if (s_page == PG_HELP) { for (int i = 0; i < 128 * 128; i++) fb[i] = RGB(24, 44, 78); help_at(fb, 20 - s_roll); box(fb, 0, 0, 128, 17, RGB(39, 160, 176)); mid(fb, MOTE_FONT_READ, "How to play", 1, WHITE); const int all = help_at(0, 20) - 16; box(fb, 125, 18 + s_roll * 108 / all, 2, 108 * 108 / all, WHITE); return; }
    if (s_page == PG_RESULT && s_g.winner < 2) { const int w = s_g.f[s_g.winner].who; s_burst = 1; burst(fb, w, 64, 40); s_burst = 0; if (s_big.kind == BIG_RESULT && s_big.stage == 3) for (int y = 0; y < 90; y++) big_row(fb + y * 128, y, 0, 128, false, 0, fk_cast[w]->colour[s_g.winner && s_g.f[0].who == w]); }
    else if (s_big.kind == BIG_SUPER && s_big.stage > 1) memcpy(fb, s_snap, 128 * 128 * 2);
    else { fight_draw(fb, &s_g); big_store(fb); }
    if (s_boxes && s_train && s_page != PG_TITLE) fk_show_boxes(fb, &s_g, &s_cam, FLOOR);
    if (s_g.freeze) cut_in(fb, &s_g);
    if (s_page != PG_RESULT || s_g.winner == 2) hud(fb, &s_g);
    if (s_train && s_page != PG_PAUSE && s_page != PG_MOVES) practice(fb);
    if (s_tape == 1) mid(fb, MOTE_FONT_MED, "Recording opponent", 22, RGB(255, 130, 130));
    if (s_page == PG_STEP) { shade(fb, 0, 116, 128, 12); word(fb, MOTE_FONT_MED, "A step  LB boxes  B end", 4, 116, WHITE); }
    if (s_linked) lk_draw(fb); else if (s_page == PG_PAUSE) {
        const int n = s_train ? P_ROWS : 4, g = s_train ? 12 : 13, h = n * g + 18, y = 68 - h / 2; static const char *const L[P_ROWS] = { "Go on", "Opponent", "Show boxes", "One step at a time", "Record opponent", "Moves", "How to play", "Leave" }; shade(fb, 0, y, 128, h); shade(fb, 0, y, 128, h); mid(fb, MOTE_FONT_READ, "Pause", y + 2, WHITE);
        for (int i = 0; i < n; i++) { const int r = pause_row(i); row(fb, y + 17 + i * g, s_row == i, L[r], r == P_DUMMY ? DUMMY[s_dummy] : r == P_BOXES ? s_boxes ? "On" : "Off" : 0); }
    }
    if (s_page == PG_MOVES) {
        const FkChar *c = fk_cast[lk_side() ? s_foe : s_me]; uint8_t o[64]; order(c, o); shade(fb, 0, 0, 128, 128); shade(fb, 0, 0, 128, 128); mid(fb, MOTE_FONT_READ, c->name, 1, WHITE);
        for (int i = 0; i < 4; i++) { const int k = s_top + i, y = 17 + i * 27; if (k >= c->nmove) break; char keys[64]; keys_of(c, o[k], keys); word(fb, MOTE_FONT_MED, c->move[o[k]].name, 4, y, RGB(255, 226, 90)); word(fb, MOTE_FONT_MED, keys, 4, y + 12, WHITE); }
        box(fb, 125, 17 + s_top * 90 / c->nmove, 2, 4 * 108 / c->nmove, WHITE);
    }
    if (s_page == PG_RESULT) { shade(fb, 0, 90, 128, 38); shade(fb, 0, 90, 128, 38); if (s_g.winner == 2) letter_mid(fb, L_DRAW, 70); else letter_two(fb, L_NAME + s_g.f[s_g.winner].who, L_WINS, 74); if (s_linked) { row(fb, 94, s_row == 0, "Fight again", 0); row(fb, 108, s_row == 1, "Leave", 0); return; } row(fb, 91, s_row == 0, "Fight again", 0); row(fb, 103, s_row == 1, "Choose fighters", 0); row(fb, 115, s_row == 2, "Title page", 0); }
}
